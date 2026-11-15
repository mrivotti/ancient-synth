#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>

using namespace ancient;

namespace
{
void setParam (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, float value)
{
    if (auto* param = apvts.getParameter (id))
        param->setValueNotifyingHost (param->convertTo0to1 (value));
}

void applyPreset (juce::AudioProcessorValueTreeState& apvts, const ancient::Preset& preset)
{
    for (int o = 0; o < numOscs; ++o)
    {
        const auto& s = preset.osc[o];
        setParam (apvts, oscId (o, "wave"),        (float) s.wave);
        setParam (apvts, oscId (o, "voices"),      (float) s.voices);
        setParam (apvts, oscId (o, "detune"),      s.detune);
        setParam (apvts, oscId (o, "pitch"),       s.pitch);
        setParam (apvts, oscId (o, "level"),       s.level);
        setParam (apvts, oscId (o, "filter_type"), (float) s.filter);
        setParam (apvts, oscId (o, "cutoff"),      s.cutoff);
        setParam (apvts, oscId (o, "resonance"),   s.resonance);
        setParam (apvts, oscId (o, "table"),       (float) s.table);
        setParam (apvts, oscId (o, "position"),    s.position);
    }

    setParam (apvts, "amp_attack",  preset.attack);
    setParam (apvts, "amp_decay",   preset.decay);
    setParam (apvts, "amp_sustain", preset.sustain);
    setParam (apvts, "amp_release", preset.release);
    setParam (apvts, "master",      preset.master);

    for (int o = 0; o < numOscs; ++o)
        setParam (apvts, oscRouteId (o), (float) preset.routes[o]);

    // An LFO the preset uses gets its speed and shape, and its assignments reset to exactly the preset's.
    for (int l = 0; l < numLfos; ++l)
    {
        const auto& lfo = preset.lfos[l];
        if (! lfo.used)
            continue;

        setParam (apvts, lfoShapeId (l),    (float) lfo.shape);
        setParam (apvts, lfoModeId (l),     (float) lfo.mode);
        setParam (apvts, lfoRateId (l),     lfo.rate);
        setParam (apvts, lfoDivisionId (l), (float) lfo.division);

        for (const auto& target : modTargets())
            setParam (apvts, modId (target.paramId, l), 0.0f);

        for (const auto& assign : lfo.assigns)
        {
            if (assign.param == nullptr)
                break;
            setParam (apvts, modId (assign.param, l), assign.amount);
        }
    }

    setParam (apvts, "mpe_bend",     preset.depth.bend);
    setParam (apvts, "mpe_pressure", preset.depth.pressure);
    setParam (apvts, "mpe_slide",    preset.depth.slide);
    setParam (apvts, "mpe_morph",    preset.depth.morph);
}
}

AncientSynthProcessor::AncientSynthProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    // Build the wavetables now, not on the first note.
    wt::tables();
}

void AncientSynthProcessor::prepareToPlay (double sr, int /*samplesPerBlock*/)
{
    sampleRate = sr;
    for (auto& v : voices)
        v.prepare (sr);

    // 15 ms: long enough for a handoff's Note Off to arrive, short enough not to be heard.
    pendingSamples = juce::roundToInt (0.015 * sr);
    pendingNotes.clear();
    pendingNotes.reserve (32);
    eventScratch.reserve (512);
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
    readHost();
    updateLfo (numSamples);

    // Snapshot the parameters once per block; voices render from this copy.
    const auto settings = readSettings();
    for (auto& v : voices)
        v.setSettings (settings);

    mpeDepth.bend     = apvts.getRawParameterValue ("mpe_bend")->load();
    mpeDepth.pressure = apvts.getRawParameterValue ("mpe_pressure")->load();
    mpeDepth.slide    = apvts.getRawParameterValue ("mpe_slide")->load();
    mpeDepth.morph    = apvts.getRawParameterValue ("mpe_morph")->load();
    mpeForced         = apvts.getRawParameterValue ("mpe_mode")->load() >= 0.5f;

    // Copy this block's MIDI so the loop below can step through it while also
    // stopping at the moments when waiting notes start.
    eventScratch.clear();
    for (const auto metadata : midi)
        eventScratch.push_back (metadata);

    const int64_t blockStart = sampleClock;
    size_t nextEvent = 0;
    int pos = 0;

    // Render audio between MIDI events and pending-note starts so timing is sample-accurate.
    while (true)
    {
        int stop = numSamples;
        if (nextEvent < eventScratch.size())
            stop = juce::jlimit (pos, numSamples, eventScratch[nextEvent].samplePosition);

        for (const auto& p : pendingNotes)
        {
            const int64_t offset = p.due - blockStart;
            if (offset < stop)
                stop = (int) juce::jlimit ((int64_t) pos, (int64_t) numSamples, offset);
        }

        if (stop > pos)
        {
            renderVoices (buffer, pos, stop - pos);
            pos = stop;
        }

        startDuePending (blockStart + pos);

        while (nextEvent < eventScratch.size()
               && juce::jlimit (0, numSamples, eventScratch[nextEvent].samplePosition) <= pos)
        {
            handleMidi (eventScratch[nextEvent].getMessage(), blockStart + pos);
            ++nextEvent;
        }

        if (pos >= numSamples)
            break;
    }

    sampleClock += numSamples;

    buffer.applyGain (settings.masterGain);

    publishFingers();
}

void AncientSynthProcessor::publishFingers()
{
    for (size_t i = 0; i < voices.size(); ++i)
    {
        const auto& v = voices[i];
        auto& f = fingers[i];

        float bend = 0.0f, pressure = 0.0f, slide = 0.0f;
        const int ch = v.getMidiChannel();
        if (mpeActive() && isMpeMember (ch))
        {
            const auto& c = mpeChannels[(size_t) ch];
            bend     = (float) (c.pitchWheel - 8192) / 8192.0f * (float) c.bendRange;
            pressure = c.pressure;
            slide    = c.slide;
        }

        f.note.store (v.getNote());
        f.bend.store (bend);
        f.pressure.store (pressure);
        f.slide.store (slide);
        f.active.store (v.isHeld());
    }

    zoneLower.store (lowerMembers());
    zoneUpper.store (upperMembers());
}

void AncientSynthProcessor::readHost()
{
    hostHasPpq = false;

    if (auto* playHead = getPlayHead())
        if (auto position = playHead->getPosition())
        {
            if (auto bpm = position->getBpm())
                if (*bpm > 0.0)
                    hostBpm = *bpm;

            if (auto ppq = position->getPpqPosition())
            {
                hostPpq = *ppq;
                hostHasPpq = true;
            }
        }
}

void AncientSynthProcessor::updateLfo (int numSamples)
{
    static const Wave shapes[] { Wave::Sine, Wave::Triangle, Wave::Saw, Wave::Square };

    const double secondsPerBlock = (double) numSamples / sampleRate;

    for (int l = 0; l < numLfos; ++l)
    {
        const int shapeIndex = juce::jlimit (0, 3, juce::roundToInt (apvts.getRawParameterValue (lfoShapeId (l))->load()));
        const float speed = apvts.getRawParameterValue (lfoRateId (l))->load();
        const int mode = juce::jlimit (0, 2, juce::roundToInt (apvts.getRawParameterValue (lfoModeId (l))->load()));

        auto& phase = lfoPhase[(size_t) l];

        if (mode == 2)
        {
            // Tempo: one cycle is a fixed number of beats. With a host position, the LFO
            // follows it, so it stays in time with the song. Without one, it runs at 120 BPM.
            const int division = juce::jlimit (0, numLfoDivisions - 1,
                                               juce::roundToInt (apvts.getRawParameterValue (lfoDivisionId (l))->load()));
            const double beatsPerCycle = lfoDivisionBeats[division];

            if (hostHasPpq)
                phase = hostPpq / beatsPerCycle;
            else
                phase += (hostBpm / 60.0) * secondsPerBlock / beatsPerCycle;
        }
        else
        {
            // Hz: the value is the frequency. Seconds: the value is the cycle length.
            const double hz = mode == 1 ? 1.0 / (double) speed : (double) speed;
            phase += hz * secondsPerBlock;
        }

        phase -= std::floor (phase);

        lfoValue[(size_t) l] = oscSample (shapes[shapeIndex], phase, 0.0);
        lfoOut[(size_t) l].store (lfoValue[(size_t) l]);
    }
}

void AncientSynthProcessor::renderVoices (juce::AudioBuffer<float>& buffer, int start, int numSamples)
{
    for (auto& v : voices)
    {
        // A held note follows its channel's expression. A released note keeps the
        // expression it had at release, because its channel may already be reused.
        if (v.isHeld())
            v.setExpression (expressionFor (v.getMidiChannel()));

        v.render (buffer, start, numSamples);
    }
}

bool AncientSynthProcessor::isMpeMember (int channel) const noexcept
{
    // Lower zone: channels 2..(1 + lower). Upper zone: channels 15 down to (15 - upper), 0-based 14..(15 - upper).
    if (channel >= 1 && channel <= lowerMembers())
        return true;

    return channel <= 14 && channel >= 15 - upperMembers();
}

ancient::MpeExpression AncientSynthProcessor::expressionFor (int channel) const
{
    ancient::MpeExpression e;

    if (! mpeActive() || ! isMpeMember (channel))
        return e;

    const auto& c = mpeChannels[(size_t) channel];
    e.bendSemitones = (float) (c.pitchWheel - 8192) / 8192.0f * (float) c.bendRange * mpeDepth.bend;
    e.pressure      = c.pressure * mpeDepth.pressure;
    e.slide         = c.slide * mpeDepth.slide;
    e.morph         = c.pressure * mpeDepth.morph;
    return e;
}

bool AncientSynthProcessor::sameKey (const SynthVoice& v, int note, int channel) const noexcept
{
    // With MPE every note has its own channel, so the channel must match too.
    return v.getNote() == note && (! mpeActive() || v.getMidiChannel() == channel);
}

void AncientSynthProcessor::handleMidi (const juce::MidiMessage& m, int64_t when)
{
    const int channel = juce::jlimit (0, 15, m.getChannel() - 1);

    if (m.isNoteOn())
        queueNote (m.getNoteNumber(), m.getFloatVelocity(), channel, when);
    else if (m.isNoteOff())
        noteOff (m.getNoteNumber(), channel);
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        // On an MPE member channel this only silences that channel's note.
        const bool single = mpeActive() && isMpeMember (channel);
        for (auto& v : voices)
            if (! single || v.getMidiChannel() == channel)
                v.kill();

        pendingNotes.erase (std::remove_if (pendingNotes.begin(), pendingNotes.end(),
                                            [single, channel] (const PendingNote& p)
                                            { return ! single || p.channel == channel; }),
                            pendingNotes.end());
    }
    else if (m.isPitchWheel())
        mpeChannels[(size_t) channel].pitchWheel = m.getPitchWheelValue();
    else if (m.isChannelPressure())
        mpeChannels[(size_t) channel].pressure = m.getChannelPressureValue() / 127.0f;
    else if (m.isController())
        handleController (channel, m.getControllerNumber(), m.getControllerValue());
}

void AncientSynthProcessor::handleController (int channel, int controller, int value)
{
    auto& c = mpeChannels[(size_t) channel];

    switch (controller)
    {
        case 101: c.rpnMsb = value; break;
        case 100: c.rpnLsb = value; break;

        case 74:
            c.slide = juce::jlimit (-1.0f, 1.0f, (value - 64) / 64.0f);
            break;

        case 6:  // data entry, MSB
            if (c.rpnMsb == 0 && c.rpnLsb == 0)
                c.bendRange = juce::jlimit (0, 96, value);  // RPN 0: pitch bend sensitivity, semitones

            // MPE Configuration Message: RPN 6 on the master channel sets the zone size.
            if (c.rpnMsb == 0 && c.rpnLsb == 6)
            {
                if (channel == 0)
                    mpeLowerMembers = juce::jlimit (0, 15, value);
                else if (channel == 15)
                    mpeUpperMembers = juce::jlimit (0, 15, value);
            }
            break;

        default:
            break;
    }
}

void AncientSynthProcessor::noteOn (int note, float velocity, int channel)
{
    // Retrigger a voice already playing this note.
    SynthVoice* target = nullptr;
    for (auto& v : voices)
        if (v.isHeld() && sameKey (v, note, channel))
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

    target->noteOn (note, velocity, ++stampCounter, channel);
}

void AncientSynthProcessor::noteOff (int note, int channel)
{
    SynthVoice* released = nullptr;
    for (auto& v : voices)
        if (v.isHeld() && sameKey (v, note, channel))
        {
            released = &v;
            break;
        }

    // Handoff: a note is waiting to start, so this voice glides to it rather than releasing.
    if (released != nullptr && ! pendingNotes.empty())
    {
        const auto next = pendingNotes.back();
        pendingNotes.pop_back();
        released->glideTo (next.note, ++stampCounter, next.channel);
        return;
    }

    if (released != nullptr)
    {
        released->noteOff();
        return;
    }

    // The key went down and up within the wait: start the note and release it straight away.
    const auto it = std::find_if (pendingNotes.begin(), pendingNotes.end(),
                                  [note, channel] (const PendingNote& p)
                                  { return p.note == note && p.channel == channel; });
    if (it != pendingNotes.end())
    {
        const auto p = *it;
        pendingNotes.erase (it);
        noteOn (p.note, p.velocity, p.channel);

        for (auto& v : voices)
            if (v.isHeld() && sameKey (v, note, channel))
                v.noteOff();
    }
}

void AncientSynthProcessor::queueNote (int note, float velocity, int channel, int64_t when)
{
    // Too many waiting notes to hold back: start this one now.
    if (pendingSamples <= 0 || pendingNotes.size() >= 32 || ! glideEnabled())
    {
        noteOn (note, velocity, channel);
        return;
    }

    pendingNotes.push_back ({ note, velocity, channel, when + pendingSamples });
}

void AncientSynthProcessor::startDuePending (int64_t now)
{
    for (size_t i = 0; i < pendingNotes.size();)
    {
        if (pendingNotes[i].due <= now)
        {
            const auto p = pendingNotes[i];
            pendingNotes.erase (pendingNotes.begin() + (std::ptrdiff_t) i);
            noteOn (p.note, p.velocity, p.channel);
        }
        else
        {
            ++i;
        }
    }
}

// A knob's normalised value with every LFO assigned to it added. Each LFO adds its
// value times its amount, and the sum is clamped to the knob's range.
float AncientSynthProcessor::modulatedNorm (const juce::String& paramId,
                                            const std::array<float, numLfos>& values) const
{
    float n = apvts.getParameter (paramId)->getValue();

    for (int l = 0; l < numLfos; ++l)
    {
        const float amount = apvts.getRawParameterValue (modId (paramId, l))->load();
        if (amount != 0.0f)
            n += values[(size_t) l] * amount;
    }

    return juce::jlimit (0.0f, 1.0f, n);
}

// The knob's value, with the LFOs applied.
float AncientSynthProcessor::modded (const juce::String& paramId) const
{
    return apvts.getParameter (paramId)->convertFrom0to1 (modulatedNorm (paramId, lfoValue));
}

float AncientSynthProcessor::displayNormalised (const juce::String& paramId) const
{
    auto* param = apvts.getParameter (paramId);

    // Parameters without LFO amounts (the LFO rates) show their own value.
    if (apvts.getParameter (modId (paramId, 0)) == nullptr)
        return param->getValue();

    std::array<float, numLfos> values {};
    for (size_t l = 0; l < values.size(); ++l)
        values[l] = lfoOut[l].load();

    return modulatedNorm (paramId, values);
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
        os.route          = juce::jlimit (0, numOscs - 1, juce::roundToInt (value (oscRouteId (o))));
        os.filterType     = static_cast<FilterType> (juce::roundToInt (value (oscId (o, "filter_type"))));
        os.cutoffHz       = modded (oscId (o, "cutoff"));
        os.resonance      = modded (oscId (o, "resonance"));
        os.table          = juce::roundToInt (value (oscId (o, "table")));
        os.position       = modded (oscId (o, "position"));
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

const juce::String AncientSynthProcessor::getProgramName (int index)
{
    if (index < 0 || index >= numPresets)
        return {};

    const auto& preset = presetList[index];
    const juce::String category (preset.category);
    return category.isEmpty() ? juce::String (preset.name)
                              : category + ": " + preset.name;
}

void AncientSynthProcessor::loadPreset (int index)
{
    if (index < 0 || index >= numPresets)
        return;

    applyPreset (apvts, presetList[index]);
    currentPreset.store (index);
}

void AncientSynthProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset.load(), nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void AncientSynthProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        const auto state = juce::ValueTree::fromXml (*xml);
        apvts.replaceState (state);

        // Sessions saved before presets were stored have no index, so they open on "Default".
        const int saved = (int) state.getProperty ("preset", 0);
        currentPreset.store (juce::jlimit (0, numPresets - 1, saved));
    }
}

// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AncientSynthProcessor();
}
