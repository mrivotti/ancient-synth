#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace ancient;

AncientSynthProcessor::AncientSynthProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

void AncientSynthProcessor::prepareToPlay (double sr, int /*samplesPerBlock*/)
{
    sampleRate = sr;
    for (auto& v : voices)
        v.prepare (sr);
}

bool AncientSynthProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void AncientSynthProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    const int numSamples = buffer.getNumSamples();

    // The LFO advances once per block; the modulated settings below use its value.
    updateLfo (numSamples);

    // Snapshot the parameters once per block; voices render from this copy.
    const auto settings = readSettings();
    for (auto& v : voices)
        v.setSettings (settings);

    int pos = 0;

    // Render audio between MIDI events so note timing is sample-accurate.
    for (const auto metadata : midi)
    {
        const int t = juce::jlimit (0, numSamples, metadata.samplePosition);
        if (t > pos)
        {
            renderVoices (buffer, pos, t - pos);
            pos = t;
        }
        handleMidi (metadata.getMessage());
    }

    if (pos < numSamples)
        renderVoices (buffer, pos, numSamples - pos);

    buffer.applyGain (settings.masterGain);
}

void AncientSynthProcessor::updateLfo (int numSamples)
{
    static const Wave shapes[] { Wave::Sine, Wave::Triangle, Wave::Saw, Wave::Square };

    const int shapeIndex = juce::jlimit (0, 3, juce::roundToInt (apvts.getRawParameterValue ("lfo_shape")->load()));
    const float rate = apvts.getRawParameterValue ("lfo_rate")->load();

    lfoValue = oscSample (shapes[shapeIndex], lfoPhase, 0.0);

    lfoPhase += rate * (double) numSamples / sampleRate;
    lfoPhase -= std::floor (lfoPhase);
}

void AncientSynthProcessor::renderVoices (juce::AudioBuffer<float>& buffer, int start, int numSamples)
{
    for (auto& v : voices)
        v.render (buffer, start, numSamples);
}

void AncientSynthProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
        noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())
        noteOff (m.getNoteNumber());
    else if (m.isAllNotesOff() || m.isAllSoundOff())
        for (auto& v : voices)
            v.kill();
}

void AncientSynthProcessor::noteOn (int note, float velocity)
{
    // Retrigger a voice already playing this note.
    SynthVoice* target = nullptr;
    for (auto& v : voices)
        if (v.isHeld() && v.getNote() == note)
        {
            target = &v;
            break;
        }

    // Otherwise take a free voice.
    if (target == nullptr)
        for (auto& v : voices)
            if (! v.isActive())
            {
                target = &v;
                break;
            }

    // Otherwise steal: prefer voices already released, then the oldest.
    if (target == nullptr)
    {
        auto rank = [] (const SynthVoice& v) { return std::pair<int, uint64_t> { v.isHeld() ? 1 : 0, v.getStartStamp() }; };
        target = &voices[0];
        for (auto& v : voices)
            if (rank (v) < rank (*target))
                target = &v;
    }

    target->noteOn (note, velocity, ++stampCounter);
}

void AncientSynthProcessor::noteOff (int note)
{
    for (auto& v : voices)
        if (v.isHeld() && v.getNote() == note)
            v.noteOff();
}

// The knob's value, with the LFO applied if the knob is assigned to it.
float AncientSynthProcessor::modded (const juce::String& paramId) const
{
    auto* param = apvts.getParameter (paramId);
    float n = param->getValue();

    const float amount = apvts.getRawParameterValue (modId (paramId))->load();
    if (amount != 0.0f)
        n = juce::jlimit (0.0f, 1.0f, n + lfoValue * amount);

    return param->convertFrom0to1 (n);
}

SynthSettings AncientSynthProcessor::readSettings() const
{
    auto value = [this] (const juce::String& id) { return apvts.getRawParameterValue (id)->load(); };

    SynthSettings s;

    for (int o = 0; o < numOscs; ++o)
    {
        auto& os = s.osc[(size_t) o];
        os.wave           = static_cast<Wave> (juce::roundToInt (value (oscId (o, "wave"))));
        os.voices         = juce::roundToInt (modded (oscId (o, "voices")));
        os.detuneCents    = modded (oscId (o, "detune"));
        os.pitchSemitones = modded (oscId (o, "pitch"));
        os.level          = modded (oscId (o, "level"));
        os.filterType     = static_cast<FilterType> (juce::roundToInt (value (oscId (o, "filter_type"))));
        os.cutoffHz       = modded (oscId (o, "cutoff"));
        os.resonance      = modded (oscId (o, "resonance"));
    }

    s.amp.attack  = modded ("amp_attack");
    s.amp.decay   = modded ("amp_decay");
    s.amp.sustain = modded ("amp_sustain");
    s.amp.release = modded ("amp_release");

    s.masterGain = modded ("master");
    return s;
}

juce::AudioProcessorEditor* AncientSynthProcessor::createEditor()
{
    return new AncientSynthEditor (*this);
}

void AncientSynthProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void AncientSynthProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AncientSynthProcessor();
}
