#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <map>

using namespace ancient;

namespace
{
// Sets a parameter, if it isn't already there: a preset only touches what it changes, so the host
// isn't sent hundreds of notifications for values that stay the same.
void setParam (juce::AudioProcessorValueTreeState& apvts, const juce::String& id, float value)
{
    if (auto* param = apvts.getParameter (id))
    {
        const float normalised = param->convertTo0to1 (value);
        if (std::abs (param->getValue() - normalised) > 1.0e-6f)
            param->setValueNotifyingHost (normalised);
    }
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
        // A preset with no filter has the button off and the type at Low Pass, ready for when it is turned on.
        setParam (apvts, oscId (o, "filter_on"),   s.filter != (int) FilterType::Off ? 1.0f : 0.0f);
        setParam (apvts, oscId (o, "filter_type"), (float) migrateOldFilterType (s.filter).type);
        setParam (apvts, oscId (o, "cutoff"),      s.cutoff);
        setParam (apvts, oscId (o, "resonance"),   s.resonance);
        setParam (apvts, oscId (o, "table"),       (float) s.table);
        setParam (apvts, oscId (o, "position"),    s.position);
        setParam (apvts, oscId (o, "slope"),       (float) s.slope);
        setParam (apvts, oscId (o, "keytrack"),    s.keyTrack);
        setParam (apvts, oscId (o, "drive"),       s.drive);
        setParam (apvts, oscId (o, "fm_source"),   (float) s.fmSource);
        setParam (apvts, oscId (o, "fm"),          s.fm);
        setParam (apvts, oscId (o, "ring"),        s.ring);
    }

    setParam (apvts, "amp_attack",  preset.attack);
    setParam (apvts, "amp_decay",   preset.decay);
    setParam (apvts, "amp_sustain", preset.sustain);
    setParam (apvts, "amp_release", preset.release);
    setParam (apvts, "master",      preset.master);

    for (int o = 0; o < numOscs; ++o)
        setParam (apvts, oscRouteId (o), (float) preset.routes[o]);

    // Every automation is cleared on each preset, so a preset's assignments are the only ones on it. The
    // final amount of every source on every knob is worked out first and set once, so an assigned amount
    // isn't set to 0 and then to its value.
    const auto targets = modTargets();
    std::vector<float> amounts ((size_t) numSources * targets.size(), 0.0f);

    auto assignAll = [&] (int source, const LfoAssign* assigns, int count)
    {
        for (int a = 0; a < count; ++a)
        {
            if (assigns[a].param == nullptr)
                break;
            for (size_t t = 0; t < targets.size(); ++t)
                if (targets[t].paramId == assigns[a].param)
                    amounts[(size_t) source * targets.size() + t] = assigns[a].amount;
        }
    };

    // An LFO the preset uses gets its speed and shape.
    for (int l = 0; l < numLfos; ++l)
    {
        const auto& lfo = preset.lfos[l];
        if (! lfo.used)
            continue;

        setParam (apvts, lfoShapeId (l),    (float) lfo.shape);
        setParam (apvts, lfoModeId (l),     (float) lfo.mode);
        setParam (apvts, lfoRateId (l),     lfo.rate);
        setParam (apvts, lfoDivisionId (l), (float) lfo.division);
        setParam (apvts, lfoKeyId (l),      lfo.perNote ? 1.0f : 0.0f);
        assignAll (l, lfo.assigns, 3);
    }

    // Random and ADSR sources the preset uses: their settings.
    for (int i = 0; i < numRandoms; ++i)
    {
        const auto& r = preset.randoms[i];
        if (! r.used)
            continue;

        setParam (apvts, randomRateId (i),   r.rate);
        setParam (apvts, randomSmoothId (i), r.smooth);
        setParam (apvts, randomKeyId (i),    r.perNote ? 1.0f : 0.0f);
        assignAll (randomSource (i), r.assigns, 4);
    }

    for (int i = 0; i < numAdsrs; ++i)
    {
        const auto& a = preset.adsrs[i];
        if (! a.used)
            continue;

        setParam (apvts, adsrDelayId (i),   a.delay);
        setParam (apvts, adsrAttackId (i),  a.attack);
        setParam (apvts, adsrDecayId (i),   a.decay);
        setParam (apvts, adsrSustainId (i), a.sustain);
        setParam (apvts, adsrReleaseId (i), a.release);
        assignAll (adsrSource (i), a.assigns, 4);
    }

    for (int s = 0; s < numSources; ++s)
        for (size_t t = 0; t < targets.size(); ++t)
            setParam (apvts, modId (targets[t].paramId, s), amounts[(size_t) s * targets.size() + t]);

    // A preset leaves the macros at rest, so it sounds the same whatever the last one left them at.
    for (int m = 0; m < numMacros; ++m)
        setParam (apvts, macroId (m), 0.0f);

    setParam (apvts, "voice_mode",   (float) preset.voice.mode);
    setParam (apvts, "glide",        preset.voice.glide);
    setParam (apvts, "vel_amp",      preset.voice.velAmp);
    setParam (apvts, "vel_cutoff",   preset.voice.velCutoff);

    setParam (apvts, "mpe_bend",     preset.depth.bend);
    setParam (apvts, "mpe_pressure", preset.depth.pressure);
    setParam (apvts, "mpe_slide",    preset.depth.slide);
    setParam (apvts, "mpe_morph",    preset.depth.morph);
    setParam (apvts, "pitch_lock",   preset.depth.lock);

    // The effects: each preset sets all four.
    {
        const auto& reverb = reverbPresets[preset.fx.reverb];
        setParam (apvts, "reverb_mix",     reverb.mix);
        setParam (apvts, "reverb_size",    reverb.size);
        setParam (apvts, "reverb_damping", reverb.damping);

        const auto& delay = delayPresets[preset.fx.delay];
        setParam (apvts, "delay_mix",      delay.mix);
        setParam (apvts, "delay_time",     delay.timeMs);
        setParam (apvts, "delay_sync",     (float) delay.sync);
        setParam (apvts, "delay_feedback", delay.feedback);
        setParam (apvts, "delay_tone",     delay.tone);
        setParam (apvts, "delay_mode",     (float) delay.mode);

        const auto& chorus = chorusPresets[preset.fx.chorus];
        setParam (apvts, "chorus_mix",     chorus.mix);
        setParam (apvts, "chorus_rate",    chorus.rate);
        setParam (apvts, "chorus_depth",   chorus.depth);
        setParam (apvts, "chorus_type",    (float) chorus.type);
        setParam (apvts, "chorus_feedback", chorus.feedback);

        const auto& drive = drivePresets[preset.fx.drive];
        setParam (apvts, "drive_mix",      drive.mix);
        setParam (apvts, "drive_amount",   drive.amount);
    }
}
}

AncientSynthProcessor::AncientSynthProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    // Build the wavetables now, not on the first note.
    wt::tables();
    cacheParameters();

    for (auto* parameter : getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (parameter))
            learnable.push_back (p);
    for (auto& t : ccTarget)
        t.store (-1);
}

bool AncientSynthProcessor::isLearnableCc (int cc) noexcept
{
    if (cc < 0 || cc > 127)
        return false;
    // Bank select, mod wheel, data entry, pedal, NRPN/RPN and the channel-mode messages are the synth's own.
    return ! (cc == 0 || cc == 1 || cc == 6 || cc == 32 || cc == 38 || cc == 64 || (cc >= 98 && cc <= 101) || cc >= 120);
}

int AncientSynthProcessor::indexOfParam (const juce::String& paramId) const
{
    for (size_t i = 0; i < learnable.size(); ++i)
        if (learnable[i]->paramID == paramId)
            return (int) i;
    return -1;
}

void AncientSynthProcessor::armMidiLearn (const juce::String& paramId)
{
    learnIndex.store (paramId.isEmpty() ? -1 : indexOfParam (paramId));
    ++midiMapRevision;
}

juce::String AncientSynthProcessor::getMidiLearnTarget() const
{
    const int i = learnIndex.load();
    return i >= 0 ? learnable[(size_t) i]->paramID : juce::String();
}

int AncientSynthProcessor::getCcFor (const juce::String& paramId) const
{
    const int i = indexOfParam (paramId);
    for (int cc = 0; i >= 0 && cc < 128; ++cc)
        if (ccTarget[(size_t) cc].load() == i)
            return cc;
    return -1;
}

void AncientSynthProcessor::forgetCc (const juce::String& paramId)
{
    const int i = indexOfParam (paramId);
    for (auto& t : ccTarget)
        if (t.load() == i)
            t.store (-1);
    ++midiMapRevision;
}

// Audio thread. Returns nothing: a mapped CC moves its parameter; while learning, the first learnable CC is tied to the target.
void AncientSynthProcessor::applyMappedCc (int cc, int value)
{
    const int armed = learnIndex.load();
    if (armed >= 0)
    {
        // One CC per parameter, one parameter per CC.
        for (auto& t : ccTarget)
            if (t.load() == armed)
                t.store (-1);
        ccTarget[(size_t) cc].store (armed);
        learnIndex.store (-1);
        ++midiMapRevision;
        return;
    }

    const int i = ccTarget[(size_t) cc].load();
    if (i >= 0)
        learnable[(size_t) i]->setValueNotifyingHost ((float) value / 127.0f);
}

AncientSynthProcessor::ModulatedParam AncientSynthProcessor::makeModulated (const juce::String& paramId) const
{
    ModulatedParam m;
    m.param = apvts.getParameter (paramId) != nullptr
                  ? dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (paramId))
                  : nullptr;
    for (int s = 0; s < numSources; ++s)
        m.amounts[(size_t) s] = apvts.getRawParameterValue (modId (paramId, s));
    return m;
}

// Looks every parameter up once, so the audio thread never builds an ID string or searches by name.
void AncientSynthProcessor::cacheParameters()
{
    auto raw = [this] (const juce::String& id) { return apvts.getRawParameterValue (id); };

    for (int o = 0; o < numOscs; ++o)
    {
        auto& p = oscParams[(size_t) o];
        p.wave       = raw (oscId (o, "wave"));
        p.route      = raw (oscRouteId (o));
        p.filterType = raw (oscId (o, "filter_type"));
        p.filterOn   = raw (oscId (o, "filter_on"));
        p.table      = raw (oscId (o, "table"));
        p.slope      = raw (oscId (o, "slope"));
        p.keyTrack   = raw (oscId (o, "keytrack"));
        p.drive      = raw (oscId (o, "drive"));
        p.fmSource   = raw (oscId (o, "fm_source"));
        p.voices     = makeModulated (oscId (o, "voices"));
        p.detune     = makeModulated (oscId (o, "detune"));
        p.pitch      = makeModulated (oscId (o, "pitch"));
        p.level      = makeModulated (oscId (o, "level"));
        p.cutoff     = makeModulated (oscId (o, "cutoff"));
        p.resonance  = makeModulated (oscId (o, "resonance"));
        p.position   = makeModulated (oscId (o, "position"));
        p.fm         = makeModulated (oscId (o, "fm"));
        p.ring       = makeModulated (oscId (o, "ring"));
    }

    ampAttack   = makeModulated ("amp_attack");
    ampDecay    = makeModulated ("amp_decay");
    ampSustain  = makeModulated ("amp_sustain");
    ampRelease  = makeModulated ("amp_release");
    masterParam = makeModulated ("master");

    for (int l = 0; l < numLfos; ++l)
        lfoParams[(size_t) l] = { raw (lfoShapeId (l)), raw (lfoRateId (l)), raw (lfoModeId (l)), raw (lfoDivisionId (l)), raw (lfoKeyId (l)) };

    for (int i = 0; i < numRandoms; ++i)
        randomParams[(size_t) i] = { raw (randomRateId (i)), raw (randomSmoothId (i)), raw (randomKeyId (i)) };

    for (int m = 0; m < numMacros; ++m)
        macroParams[(size_t) m] = raw (macroId (m));

    for (int i = 0; i < numAdsrs; ++i)
        adsrParams[(size_t) i] = { raw (adsrDelayId (i)), raw (adsrAttackId (i)), raw (adsrDecayId (i)),
                                   raw (adsrSustainId (i)), raw (adsrReleaseId (i)) };

    fxParams = { raw ("drive_mix"), raw ("drive_amount"),
                 raw ("chorus_mix"), raw ("chorus_rate"), raw ("chorus_depth"), raw ("chorus_type"), raw ("chorus_feedback"),
                 raw ("delay_mix"), raw ("delay_time"), raw ("delay_sync"), raw ("delay_feedback"), raw ("delay_tone"), raw ("delay_mode"),
                 raw ("reverb_mix"), raw ("reverb_size"), raw ("reverb_damping") };

    voiceParams = { raw ("voice_mode"), raw ("glide"), raw ("vel_amp"), raw ("vel_cutoff") };
    mpeParams = { raw ("mpe_bend"), raw ("mpe_pressure"), raw ("mpe_slide"), raw ("mpe_morph"), raw ("pitch_lock"), raw ("mpe_mode") };
}

void AncientSynthProcessor::prepareToPlay (double sr, int /*samplesPerBlock*/)
{
    sampleRate = sr;
    for (auto& v : voices)
        v.prepare (sr);

    // The Random sources start from the same seed each time, so a bounce repeats exactly.
    random.setSeed (0x5eed);

    outputGate = 1.0f;
    muteRequested = false;

    // The limiter looks ahead, so the output is a couple of milliseconds late: tell the host.
    limiter.prepare (sr);
    setLatencySamples (limiter.latencySamples());

    driveFx.reset();
    chorusFx.prepare (sr);
    delayFx.prepare (sr);
    reverbFx.prepare (sr);

}

// The delay time now: the Time knob, or a note length at the host's tempo.
float AncientSynthProcessor::delayTimeNow() const
{
    return delayTimeMs (juce::roundToInt (fxParams.delaySync->load()), fxParams.delayTime->load(), hostBpm);
}

// How long the sound rings after the last note: the amp release, plus whichever effect tail is longer.
// The host uses this to keep rendering after the notes end, so delay repeats and the reverb aren't cut.
double AncientSynthProcessor::getTailLengthSeconds() const
{
    const double release = ampRelease.param->convertFrom0to1 (ampRelease.param->getValue());

    double effectTail = 0.0;

    if (fxParams.delayMix->load() > 0.0f)
    {
        // The repeats fade by the feedback each time; the tail ends when they are 60 dB down.
        const double feedback = juce::jlimit (0.0, 0.95, (double) fxParams.delayFeedback->load());
        const double repeats = feedback > 0.01 ? std::log (0.001) / std::log (feedback) : 1.0;
        effectTail = std::max (effectTail, (double) delayTimeNow() * 0.001 * (1.0 + repeats));
    }

    if (fxParams.reverbMix->load() > 0.0f)
        effectTail = std::max (effectTail, StereoReverb::decaySeconds (fxParams.reverbSize->load()) + 0.1);

    return std::min (release + effectTail, 30.0);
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
    lastBlockMs.store (juce::Time::getMillisecondCounter());
    audioThread.store (juce::Thread::getCurrentThreadId());

    // The sources and the settings are updated in short steps inside renderVoices.
    readHost();
    samplesIntoBlock = 0;

    mpeDepth.bend     = mpeParams.bend->load();
    mpeDepth.pressure = mpeParams.pressure->load();
    mpeDepth.slide    = mpeParams.slide->load();
    mpeDepth.morph    = mpeParams.morph->load();
    mpeDepth.lock     = mpeParams.lock->load();
    mpeForced         = mpeParams.mode->load() >= 0.5f;

    // Render audio up to each MIDI event so its timing is sample-accurate.
    int pos = 0;
    for (const auto metadata : midi)
    {
        const int at = juce::jlimit (pos, numSamples, metadata.samplePosition);
        if (at > pos)
        {
            renderVoices (buffer, pos, at - pos);
            pos = at;
        }
        handleMidi (metadata.getMessage());
    }

    if (pos < numSamples)
        renderVoices (buffer, pos, numSamples - pos);

    applyEffects (buffer);

    if (buffer.getNumChannels() >= 2)
    {
        limiter.process (buffer.getWritePointer (0), buffer.getWritePointer (1), numSamples);
        applyOutputSafety (buffer.getWritePointer (0), buffer.getWritePointer (1), numSamples);
    }

    // A preset or state is being loaded: fade out over a few ms, stay silent until it is done, then fade back in.
    {
        const float target = muteRequested.load (std::memory_order_acquire) ? 0.0f : 1.0f;
        if (outputGate != 1.0f || target != 1.0f)
        {
            const int ramp = std::min (numSamples, 128);
            buffer.applyGainRamp (0, ramp, outputGate, target);
            if (ramp < numSamples)
                buffer.applyGain (ramp, numSamples - ramp, target);
            outputGate = target;

            if (target == 0.0f)
                muteAcknowledged.store (true, std::memory_order_release);
        }
    }

    publishFingers();
}

void AncientSynthProcessor::publishFingers()
{
    // The newest held note's Position includes MPE morph; with no note held, the knob value.
    const SynthVoice* newest = nullptr;
    for (const auto& v : voices)
        if (v.isHeld() && (newest == nullptr || v.getStartStamp() > newest->getStartStamp()))
            newest = &v;

    for (int o = 0; o < ancient::numOscs; ++o)
        displayPosition[(size_t) o].store (newest != nullptr ? (float) newest->getPosition (o)
                                                             : blockPosition[(size_t) o]);

    for (size_t i = 0; i < voices.size(); ++i)
    {
        const auto& v = voices[i];
        auto& f = fingers[i];

        float bend = 0.0f, pressure = 0.0f, slide = 0.0f;
        const int ch = v.getMidiChannel();
        if (mpeActive() && isMpeMember (ch))
        {
            const auto& c = mpeChannels[(size_t) ch];
            bend     = ancient::lockedBend ((float) (c.pitchWheel - 8192) / 8192.0f * (float) c.bendRange, mpeDepth.lock);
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
        const auto& lp = lfoParams[(size_t) l];
        const int shapeIndex = juce::jlimit (0, 3, juce::roundToInt (lp.shape->load()));
        const float speed = lp.rate->load();
        const int mode = juce::jlimit (0, 2, juce::roundToInt (lp.mode->load()));

        auto& phase = lfoPhase[(size_t) l];
        lfoShape[(size_t) l] = shapes[shapeIndex];
        lfoPerNote[(size_t) l] = lp.key->load() >= 0.5f;

        if (mode == 2)
        {
            // Tempo: one cycle is a fixed number of beats. With a host position, the LFO
            // follows it, so it stays in time with the song. Without one, it runs at 120 BPM.
            const int division = juce::jlimit (0, numLfoDivisions - 1,
                                               juce::roundToInt (lp.division->load()));
            const double beatsPerCycle = lfoDivisionBeats[division];

            lfoStep[(size_t) l] = (hostBpm / 60.0) * secondsPerBlock / beatsPerCycle;

            if (hostHasPpq)
                phase = (hostPpq + (double) samplesIntoBlock / sampleRate * hostBpm / 60.0) / beatsPerCycle;
            else
                phase += lfoStep[(size_t) l];
        }
        else
        {
            // Hz: the value is the frequency. Seconds: the value is the cycle length.
            const double hz = mode == 1 ? 1.0 / (double) speed : (double) speed;
            lfoStep[(size_t) l] = hz * secondsPerBlock;
            phase += lfoStep[(size_t) l];
        }

        phase -= std::floor (phase);

        sourceValue[(size_t) l] = oscSample (shapes[shapeIndex], phase, 0.0);
        sourceOut[(size_t) l].store (sourceValue[(size_t) l]);
    }
}

void AncientSynthProcessor::updateRandoms (int numSamples)
{
    const double secondsPerBlock = (double) numSamples / sampleRate;

    for (int i = 0; i < numRandoms; ++i)
    {
        const double rate   = randomParams[(size_t) i].rate->load();
        const float  smooth = randomParams[(size_t) i].smooth->load();

        randomShape[(size_t) i] = { rate, smooth };
        randomPerNote[(size_t) i] = randomParams[(size_t) i].key->load() >= 0.5f;

        auto& walk = randomWalk[(size_t) i];
        walk.advance (secondsPerBlock, rate, smooth, [this] { return random.nextFloat() * 2.0f - 1.0f; });
        const float value = walk.value;

        const int s = ancient::randomSource (i);
        sourceValue[(size_t) s] = value;
        sourceOut[(size_t) s].store (value);
    }
}

namespace
{
// Where an ADSR source is in its shape.
constexpr int adsrIdle = 0, adsrAttack = 1, adsrDecay = 2, adsrSustain = 3, adsrRelease = 4, adsrDelay = 5;
}

void AncientSynthProcessor::updateAdsrs (int numSamples)
{
    const double dt = (double) numSamples / sampleRate;

    // An ADSR runs while any note is held, or while its HOLD button is down.
    bool noteHeld = false;
    for (const auto& v : voices)
        noteHeld = noteHeld || v.isHeld();

    for (int i = 0; i < numAdsrs; ++i)
    {
        const auto& ap = adsrParams[(size_t) i];
        const float delay   = ap.delay->load();
        const float attack  = ap.attack->load();
        const float decay   = ap.decay->load();
        const float sustain = ap.sustain->load();
        const float release = ap.release->load();
        const bool  held    = noteHeld || adsrGate[(size_t) i].load();

        auto& stage = adsrStage[(size_t) i];
        auto& level = adsrLevel[(size_t) i];
        auto& elapsed = adsrElapsed[(size_t) i];

        // A trigger starts the delay, and the attack follows it. Letting go releases from wherever it is.
        if (held && (stage == adsrIdle || stage == adsrRelease))
        {
            stage = adsrDelay;
            elapsed = 0.0f;
        }
        else if (! held && (stage == adsrDelay || stage == adsrAttack || stage == adsrDecay || stage == adsrSustain))
        {
            stage = adsrRelease;
        }

        switch (stage)
        {
            case adsrDelay:
                elapsed += (float) dt;
                if (elapsed >= delay)
                    stage = adsrAttack;
                break;

            case adsrAttack:
                level += (float) (dt / std::max (attack, 0.001f));
                if (level >= 1.0f)
                {
                    level = 1.0f;
                    stage = adsrDecay;
                }
                break;

            case adsrDecay:
                level -= (float) (dt * (1.0f - sustain) / std::max (decay, 0.001f));
                if (level <= sustain)
                {
                    level = sustain;
                    stage = adsrSustain;
                }
                break;

            case adsrSustain:
                level = sustain;
                break;

            case adsrRelease:
                level -= (float) (dt / std::max (release, 0.001f));
                if (level <= 0.0f)
                {
                    level = 0.0f;
                    stage = adsrIdle;
                }
                break;

            default:
                level = 0.0f;
                break;
        }

        // This one only follows the notes and the HOLD button, to show on the tile when no note sounds.
        // The sound uses each voice's own envelope.
    }
}

void AncientSynthProcessor::applyEffects (juce::AudioBuffer<float>& buffer)
{
    if (buffer.getNumChannels() < 2)
        return;

    const auto& fx = fxParams;
    float* left = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (1);
    const int n = buffer.getNumSamples();

    const float chorusMix = fx.chorusMix->load();
    if (chorusMix > 0.0f)
        chorusFx.process (left, right, n, chorusMix, fx.chorusRate->load(), fx.chorusDepth->load(),
                          juce::roundToInt (fx.chorusType->load()), fx.chorusFeedback->load());

    const float delayMix = fx.delayMix->load();
    if (delayMix > 0.0f)
    {
        delayFx.process (left, right, n, delayMix, delayTimeNow(), fx.delayFeedback->load(), fx.delayTone->load(),
                       fx.delayMode->load() > 0.5f);
        delayRunning = true;
    }
    else if (delayRunning)
    {
        delayFx.clear();   // switched off: don't let old repeats come back when it is turned on again
        delayRunning = false;
    }

    const float reverbMix = fx.reverbMix->load();
    if (reverbMix > 0.0f)
    {
        reverbFx.process (left, right, n, reverbMix, fx.reverbSize->load(), fx.reverbDamping->load());
        reverbRunning = true;
    }
    else if (reverbRunning)
    {
        reverbFx.reset();
        reverbRunning = false;
    }
}

void AncientSynthProcessor::renderVoices (juce::AudioBuffer<float>& buffer, int start, int numSamples)
{
    for (int done = 0; done < numSamples;)
    {
        const int n = std::min (modStepSamples, numSamples - done);

        // The shared sources move on first: the LFOs and Random, and the ADSR that shows on the tile.
        updateLfo (n);
        updateRandoms (n);
        updateAdsrs (n);

        for (int m = 0; m < numMacros; ++m)
        {
            const size_t s = (size_t) macroSource (m);
            sourceValue[s] = macroParams[(size_t) m]->load();
            sourceOut[s].store (sourceValue[s]);
        }

        std::array<ancient::AdsrShape, numAdsrs> shapes {};
        std::array<bool, numAdsrs> gates {};
        for (int i = 0; i < numAdsrs; ++i)
        {
            const auto& ap = adsrParams[(size_t) i];
            shapes[(size_t) i] = { ap.delay->load(), ap.attack->load(), ap.decay->load(), ap.sustain->load(), ap.release->load() };
            gates[(size_t) i] = adsrGate[(size_t) i].load();
        }

        // The ADSR value to show is the newest sounding note's, or the preview when nothing sounds.
        const SynthVoice* newest = nullptr;

        for (auto& v : voices)
        {
            // A held note follows its channel's expression. A released note keeps the
            // expression it had at release, because its channel may already be reused.
            if (v.isHeld())
                v.setExpression (expressionFor (v.getMidiChannel()));

            if (! v.isActive())
                continue;

            // Each voice reads its settings with its own ADSR values, so every note has its own envelopes,
            // and with its own LFO for the LFOs set to Per note.
            v.advanceMod (n, shapes, gates);
            v.advanceLfos (lfoStep);
            v.advanceRandoms ((double) n / sampleRate, randomShape);

            auto values = sourceValue;
            for (int i = 0; i < numAdsrs; ++i)
                values[(size_t) adsrSource (i)] = v.getModValue (i);
            for (int l = 0; l < numLfos; ++l)
                if (lfoPerNote[(size_t) l])
                    values[(size_t) l] = v.getLfoValue (l, lfoShape[(size_t) l]);
            for (int r = 0; r < numRandoms; ++r)
                if (randomPerNote[(size_t) r])
                    values[(size_t) randomSource (r)] = v.getRandomValue (r);

            v.setSettings (readSettings (values));
            v.render (buffer, start + done, n);

            if (newest == nullptr || v.getStartStamp() > newest->getStartStamp())
                newest = &v;
        }

        for (int i = 0; i < numAdsrs; ++i)
        {
            const size_t s = (size_t) adsrSource (i);
            sourceValue[s] = newest != nullptr ? newest->getModValue (i) : adsrLevel[(size_t) i];
            sourceOut[s].store (sourceValue[s]);
        }

        // A Per note LFO shows the newest note's, or the free-running one when nothing sounds.
        if (newest != nullptr)
            for (int l = 0; l < numLfos; ++l)
                if (lfoPerNote[(size_t) l])
                {
                    sourceValue[(size_t) l] = newest->getLfoValue (l, lfoShape[(size_t) l]);
                    sourceOut[(size_t) l].store (sourceValue[(size_t) l]);
                }

        // A Per note Random shows the newest note's value, or the shared one when nothing sounds.
        if (newest != nullptr)
            for (int r = 0; r < numRandoms; ++r)
                if (randomPerNote[(size_t) r])
                {
                    const size_t s = (size_t) randomSource (r);
                    sourceValue[s] = newest->getRandomValue (r);
                    sourceOut[s].store (sourceValue[s]);
                }

        // The settings without a voice's own envelopes: the master gain, and the Position to show.
        const auto base = readSettings (sourceValue);
        for (int o = 0; o < numOscs; ++o)
            blockPosition[(size_t) o] = base.osc[(size_t) o].position;

        // Drive comes before the master gain, so the Master knob doesn't change how hard it clips.
        const float driveMix = fxParams.driveMix->load();
        if (driveMix > 0.0f)
            driveFx.process (buffer.getWritePointer (0) + start + done, buffer.getWritePointer (1) + start + done,
                             n, driveMix, fxParams.driveAmount->load());

        buffer.applyGainRamp (start + done, n, masterPrevious, base.masterGain);
        masterPrevious = base.masterGain;

        samplesIntoBlock += n;
        done += n;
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
    const auto& c = mpeChannels[(size_t) channel];

    if (mpeActive() && isMpeMember (channel))
    {
        e.bendSemitones = ancient::lockedBend ((float) (c.pitchWheel - 8192) / 8192.0f * (float) c.bendRange * mpeDepth.bend, mpeDepth.lock);
        e.pressure      = c.pressure * mpeDepth.pressure;
        e.slide         = c.slide * mpeDepth.slide;
        e.morph         = c.pressure * mpeDepth.morph;
        return e;
    }

    // An ordinary keyboard: the pitch wheel bends every note on its channel (2 semitones unless the
    // controller sets another range), aftertouch drives Pressure and the mod wheel drives Slide, so
    // the presets' expression settings work without an MPE controller.
    e.bendSemitones = (float) (c.pitchWheel - 8192) / 8192.0f * (float) c.standardRange;
    e.pressure      = c.pressure * mpeDepth.pressure;
    e.slide         = c.modWheel * mpeDepth.slide;
    e.morph         = c.pressure * mpeDepth.morph;
    return e;
}

// A channel that plays ordinary notes, not an MPE member channel.
bool AncientSynthProcessor::isStandardChannel (int channel) const noexcept
{
    return ! (mpeActive() && isMpeMember (channel));
}

bool AncientSynthProcessor::sameKey (const SynthVoice& v, int note, int channel) const noexcept
{
    // With MPE every note has its own channel, so the channel must match too.
    return v.getNote() == note && (! mpeActive() || v.getMidiChannel() == channel);
}

void AncientSynthProcessor::handleMidi (const juce::MidiMessage& m)
{
    const int channel = juce::jlimit (0, 15, m.getChannel() - 1);

    if (m.isNoteOn())
        noteOn (m.getNoteNumber(), m.getFloatVelocity(), channel);
    else if (m.isNoteOff())
        noteOff (m.getNoteNumber(), channel);
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        // On an MPE member channel this only silences that channel's note.
        const bool single = mpeActive() && isMpeMember (channel);
        for (size_t i = 0; i < voices.size(); ++i)
            if (! single || voices[i].getMidiChannel() == channel)
            {
                voices[i].kill();
                sustained[i] = false;
            }
        if (! single)
        {
            numHeldNotes = 0;
            numPedalReleased = 0;
            monoVoice = -1;
        }
    }
    else if (m.isPitchWheel())
    {
        mpeChannels[(size_t) channel].pitchWheel = m.getPitchWheelValue();
        if (isStandardChannel (channel))
            wheelPitch.store (juce::jlimit (-1.0f, 1.0f, (float) (m.getPitchWheelValue() - 8192) / 8192.0f));
    }
    else if (m.isChannelPressure())
    {
        mpeChannels[(size_t) channel].pressure = m.getChannelPressureValue() / 127.0f;
        if (isStandardChannel (channel))
            wheelPressure.store (m.getChannelPressureValue() / 127.0f);
    }
    else if (m.isController())
        handleController (channel, m.getControllerNumber(), m.getControllerValue());
}

void AncientSynthProcessor::handleController (int channel, int controller, int value)
{
    auto& c = mpeChannels[(size_t) channel];

    if (isLearnableCc (controller))
        applyMappedCc (controller, value);

    switch (controller)
    {
        case 101: c.rpnMsb = value; break;
        case 100: c.rpnLsb = value; break;

        case 1:
            c.modWheel = (float) value / 127.0f;
            if (isStandardChannel (channel))
                wheelMod.store (c.modWheel);
            break;

        case 64:
        {
            const bool down = value >= 64;
            if (c.sustain != down)
            {
                c.sustain = down;
                if (isStandardChannel (channel))
                    pedalDown.store (down);
                if (! down)
                    releaseSustained();
            }
            break;
        }

        case 121:  // reset all controllers
            c.pitchWheel = 8192;
            c.pressure = 0.0f;
            c.slide = 0.0f;
            c.modWheel = 0.0f;
            if (isStandardChannel (channel))
            {
                wheelPitch.store (0.0f);
                wheelMod.store (0.0f);
                wheelPressure.store (0.0f);
                pedalDown.store (false);
            }
            if (c.sustain)
            {
                c.sustain = false;
                releaseSustained();
            }
            break;

        case 74:
            c.slide = juce::jlimit (-1.0f, 1.0f, (value - 64) / 64.0f);
            break;

        case 6:  // data entry, MSB
            if (c.rpnMsb == 0 && c.rpnLsb == 0)
                c.bendRange = c.standardRange = juce::jlimit (0, 96, value);  // RPN 0: pitch bend sensitivity, semitones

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

AncientSynthProcessor::VoiceMode AncientSynthProcessor::voiceMode() const noexcept
{
    return static_cast<VoiceMode> (juce::jlimit (0, 2, juce::roundToInt (voiceParams.mode->load())));
}

// A free voice, or, if there is none, the one to steal: released ones first, then the oldest.
SynthVoice* AncientSynthProcessor::takeVoice (int, int)
{
    for (auto& v : voices)
        if (! v.isActive())
            return &v;

    auto rank = [] (const SynthVoice& v) { return std::pair<int, uint64_t> { v.isHeld() ? 1 : 0, v.getStartStamp() }; };
    SynthVoice* target = &voices[0];
    for (auto& v : voices)
        if (rank (v) < rank (*target))
            target = &v;
    return target;
}

void AncientSynthProcessor::noteOn (int note, float velocity, int channel)
{
    // Mono and Legato play ordinary channels as one line. MPE channels stay polyphonic.
    if (voiceMode() != VoiceMode::poly && isStandardChannel (channel))
    {
        monoNoteOn (note, velocity, channel);
        return;
    }

    numHeldNotes = 0;
    monoVoice = -1;

    // Retrigger a voice already playing this note.
    SynthVoice* target = nullptr;
    for (auto& v : voices)
        if (v.isHeld() && sameKey (v, note, channel))
        {
            target = &v;
            break;
        }

    if (target == nullptr)
        target = takeVoice (note, channel);

    sustained[(size_t) (target - voices.data())] = false;
    target->noteOn (note, velocity, ++stampCounter, channel);
}

void AncientSynthProcessor::monoNoteOn (int note, float velocity, int channel)
{
    // The note goes on top of the held notes. A note already held moves up to the top.
    for (int i = 0; i < numHeldNotes; ++i)
        if (heldNotes[(size_t) i].note == note)
        {
            for (int j = i; j + 1 < numHeldNotes; ++j)
                heldNotes[(size_t) j] = heldNotes[(size_t) j + 1];
            --numHeldNotes;
            break;
        }
    if (numHeldNotes == (int) heldNotes.size())
    {
        for (int j = 0; j + 1 < numHeldNotes; ++j)
            heldNotes[(size_t) j] = heldNotes[(size_t) j + 1];
        --numHeldNotes;
    }
    heldNotes[(size_t) numHeldNotes++] = { note, velocity, channel };

    // The key is down again, so a release of it that was waiting for the pedal no longer applies.
    int stillWaiting = 0;
    for (int i = 0; i < numPedalReleased; ++i)
        if (pedalReleased[(size_t) i].note != note)
            pedalReleased[(size_t) stillWaiting++] = pedalReleased[(size_t) i];
    numPedalReleased = stillWaiting;

    SynthVoice* voice = (monoVoice >= 0 && voices[(size_t) monoVoice].isActive()) ? &voices[(size_t) monoVoice] : nullptr;

    if (voice == nullptr)
    {
        voice = takeVoice (note, channel);
        monoVoice = (int) (voice - voices.data());
        sustained[(size_t) monoVoice] = false;
        voice->noteOn (note, velocity, ++stampCounter, channel);
        return;
    }

    sustained[(size_t) monoVoice] = false;

    if (voiceMode() == VoiceMode::legato && voice->isHeld())
        voice->legatoTo (note, velocity, ++stampCounter, channel);   // carries on: no new envelopes
    else
        voice->noteOn (note, velocity, ++stampCounter, channel, true);   // starts again, gliding from where it was
}

void AncientSynthProcessor::monoNoteOff (int note, int channel)
{
    const bool wasTop = numHeldNotes > 0 && heldNotes[(size_t) numHeldNotes - 1].note == note;

    int found = -1;
    for (int i = 0; i < numHeldNotes; ++i)
        if (heldNotes[(size_t) i].note == note)
            found = i;
    if (found < 0)
        return;

    for (int j = found; j + 1 < numHeldNotes; ++j)
        heldNotes[(size_t) j] = heldNotes[(size_t) j + 1];
    --numHeldNotes;

    if (monoVoice < 0 || ! voices[(size_t) monoVoice].isHeld())
        return;

    auto& voice = voices[(size_t) monoVoice];

    if (numHeldNotes == 0)
    {
        voice.noteOff();
    }
    else if (wasTop)
    {
        // Back to the note held before: with Legato it carries on, with Mono it is played again.
        const auto previous = heldNotes[(size_t) numHeldNotes - 1];
        if (voiceMode() == VoiceMode::legato)
            voice.legatoTo (previous.note, previous.velocity, ++stampCounter, previous.channel);
        else
            voice.noteOn (previous.note, previous.velocity, ++stampCounter, previous.channel, true);
    }
    juce::ignoreUnused (channel);
}

void AncientSynthProcessor::noteOff (int note, int channel)
{
    // A note of the Mono or Legato line.
    if (isStandardChannel (channel))
    {
        bool inLine = false;
        for (int i = 0; i < numHeldNotes; ++i)
            inLine = inLine || heldNotes[(size_t) i].note == note;

        if (inLine)
        {
            // With the pedal down the note keeps being held until the pedal lifts.
            if (sustainDown (channel))
            {
                if (numPedalReleased < (int) pedalReleased.size())
                    pedalReleased[(size_t) numPedalReleased++] = { note, 0.0f, channel };
            }
            else
            {
                monoNoteOff (note, channel);
            }
            return;
        }
    }

    SynthVoice* released = nullptr;
    for (auto& v : voices)
        if (v.isHeld() && sameKey (v, note, channel))
        {
            released = &v;
            break;
        }

    if (released == nullptr)
        return;

    // With the pedal down the note keeps sounding until the pedal lifts.
    if (sustainDown (channel))
        sustained[(size_t) (released - voices.data())] = true;
    else
    {
        released->noteOff();

        // The member channel is free for the next note: its pressure and slide go back to rest, so
        // they don't carry over. A controller sends them before its next note-on, so they still arrive in time.
        if (mpeActive() && isMpeMember (channel))
        {
            auto& c = mpeChannels[(size_t) channel];
            c.pressure = 0.0f;
            c.slide = 0.0f;
        }
    }
}

// Whether the sustain pedal holds notes on this channel. In an MPE zone the pedal on the zone's
// master channel holds all of its member channels too.
bool AncientSynthProcessor::sustainDown (int channel) const noexcept
{
    if (mpeChannels[(size_t) channel].sustain)
        return true;

    if (mpeActive() && isMpeMember (channel))
    {
        const int master = channel <= lowerMembers() ? 0 : 15;
        return mpeChannels[(size_t) master].sustain;
    }

    return false;
}

// Lets go of the notes the pedal was holding, on channels where it is now up.
void AncientSynthProcessor::releaseSustained()
{
    // Notes of the Mono or Legato line that were let go with the pedal down.
    for (int i = 0; i < numPedalReleased;)
    {
        if (! sustainDown (pedalReleased[(size_t) i].channel))
        {
            const auto released = pedalReleased[(size_t) i];
            for (int j = i; j + 1 < numPedalReleased; ++j)
                pedalReleased[(size_t) j] = pedalReleased[(size_t) j + 1];
            --numPedalReleased;
            monoNoteOff (released.note, released.channel);
        }
        else
        {
            ++i;
        }
    }

    for (size_t i = 0; i < voices.size(); ++i)
        if (sustained[i] && ! sustainDown (voices[i].getMidiChannel()))
        {
            sustained[i] = false;
            voices[i].noteOff();
        }
}

// A knob's normalised value with every source assigned to it added. Each source adds its
// value times its amount, and the sum is clamped to the knob's range.
float AncientSynthProcessor::modulatedNorm (const ModulatedParam& p,
                                            const std::array<float, numSources>& values) const
{
    float n = p.param->getValue();

    for (size_t s = 0; s < (size_t) numSources; ++s)
    {
        const float amount = p.amounts[s]->load();
        if (amount != 0.0f)
            n += values[s] * amount;
    }

    return juce::jlimit (0.0f, 1.0f, n);
}

// The knob's value, with the sources applied.
float AncientSynthProcessor::modded (const ModulatedParam& p, const std::array<float, numSources>& values) const
{
    return p.param->convertFrom0to1 (modulatedNorm (p, values));
}

// For the editor, on the message thread, so it can look the parameter up by name.
float AncientSynthProcessor::displayNormalised (const juce::String& paramId) const
{
    auto* param = apvts.getParameter (paramId);

    // Parameters without source amounts (the LFO rates) show their own value.
    if (apvts.getParameter (modId (paramId, 0)) == nullptr)
        return param->getValue();

    std::array<float, numSources> values {};
    for (size_t s = 0; s < values.size(); ++s)
        values[s] = sourceOut[s].load();

    return modulatedNorm (makeModulated (paramId), values);
}

SynthSettings AncientSynthProcessor::readSettings (const std::array<float, numSources>& values) const
{
    SynthSettings s;

    for (int o = 0; o < numOscs; ++o)
    {
        const auto& p = oscParams[(size_t) o];
        auto& os = s.osc[(size_t) o];
        os.wave           = static_cast<Wave> (juce::roundToInt (p.wave->load()));
        os.voices         = juce::roundToInt (modded (p.voices, values));
        os.detuneCents    = modded (p.detune, values);
        os.pitchSemitones = modded (p.pitch, values);
        os.level          = modded (p.level, values);
        os.route          = juce::jlimit (0, numOscs - 1, juce::roundToInt (p.route->load()));
        os.filterType     = p.filterOn->load() >= 0.5f ? static_cast<FilterType> (juce::roundToInt (p.filterType->load()) + 1) : FilterType::Off;
        os.cutoffHz       = modded (p.cutoff, values);
        os.resonance      = modded (p.resonance, values);
        os.table          = juce::roundToInt (p.table->load());
        os.steep          = p.slope->load() >= 0.5f;
        os.keyTrack       = p.keyTrack->load();
        os.drive          = p.drive->load();
        os.position       = modded (p.position, values);
        os.fmSource       = juce::roundToInt (p.fmSource->load()) - 1;
        os.fm             = modded (p.fm, values);
        os.ring           = modded (p.ring, values);
    }

    s.amp.attack  = modded (ampAttack, values);
    s.amp.decay   = modded (ampDecay, values);
    s.amp.sustain = modded (ampSustain, values);
    s.amp.release = modded (ampRelease, values);

    s.masterGain = modded (masterParam, values);
    s.velAmp = voiceParams.velAmp->load();
    s.velCutoff = voiceParams.velCutoff->load();
    s.glideSeconds = voiceParams.glide->load();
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

template <typename Change>
void AncientSynthProcessor::changeWhileMuted (Change&& change)
{
    // Only wait when the audio thread is running, and it is some other thread than this one. If this is
    // the audio thread (or a host that renders on the thread it calls from), nothing could answer.
    const bool audioRunning = juce::Time::getMillisecondCounter() - lastBlockMs.load() < 250;
    const bool otherThread = audioThread.load() != juce::Thread::getCurrentThreadId();

    if (audioRunning && otherThread)
    {
        muteAcknowledged.store (false);
        muteRequested.store (true, std::memory_order_release);

        const auto start = juce::Time::getMillisecondCounter();
        while (! muteAcknowledged.load (std::memory_order_acquire) && juce::Time::getMillisecondCounter() - start < 60)
            juce::Thread::sleep (1);

        if (! muteAcknowledged.load())
            ++loadTimeouts;
    }

    change();
    muteRequested.store (false, std::memory_order_release);
}

void AncientSynthProcessor::loadPreset (int index)
{
    if (index < 0 || index >= numPresets)
        return;

    changeWhileMuted ([this, index]
    {
        applyPreset (apvts, presetList[index]);
        currentPreset.store (index);

        const juce::ScopedLock lock (presetLock);
        userPresetActive = false;
    });
    ++presetRevision;
}

namespace
{
// The parameters that are not part of a sound: they describe the controller, not the patch.
bool isSystemParameter (const juce::String& id)
{
    return id == "mpe_mode";
}
}

AncientSynthProcessor::CurrentPreset AncientSynthProcessor::getCurrentPreset() const
{
    const juce::ScopedLock lock (presetLock);
    CurrentPreset current;

    if (userPresetActive)
    {
        current.user = true;
        current.name = userPresetName;
        current.category = userPresetCategory;
    }
    else
    {
        const auto& preset = presetList[juce::jlimit (0, numPresets - 1, currentPreset.load())];
        current.name = preset.name;
        current.category = preset.category;
    }
    return current;
}

std::unique_ptr<juce::XmlElement> AncientSynthProcessor::createPresetXml (const juce::String& name, const juce::String& category) const
{
    auto root = std::make_unique<juce::XmlElement> (ancient::userPresetTag);
    root->setAttribute ("version", 2);   // 2: the filter types no longer include Off (see migrateOldFilterType)
    root->setAttribute ("name", name);
    root->setAttribute ("category", category);

    for (auto* parameter : getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (parameter))
            if (! isSystemParameter (p->paramID))
            {
                auto* element = root->createNewChildElement ("PARAM");
                element->setAttribute ("id", p->paramID);
                element->setAttribute ("value", juce::String ((double) p->convertFrom0to1 (p->getValue()), 8));
            }

    return root;
}

// Sets every parameter from a preset file; one the file doesn't mention goes to its default.
void AncientSynthProcessor::applyPresetXml (const juce::XmlElement& xml)
{
    std::map<juce::String, float> saved;
    for (auto* element : xml.getChildWithTagNameIterator ("PARAM"))
        saved[element->getStringAttribute ("id")] = (float) element->getDoubleAttribute ("value");

    // Files saved before version 2 have the filter types with Off first.
    if (xml.getIntAttribute ("version", 1) < 2)
        for (int o = 0; o < numOscs; ++o)
        {
            const auto typeId = oscId (o, "filter_type"), onId = oscId (o, "filter_on");
            const auto type = saved.find (typeId);
            if (type == saved.end())
                continue;
            const auto on = saved.find (onId);
            const auto fixed = migrateOldFilterType (juce::roundToInt (type->second), on == saved.end() || on->second > 0.5f);
            saved[typeId] = (float) fixed.type;
            saved[onId] = fixed.on ? 1.0f : 0.0f;
        }

    for (auto* parameter : getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (parameter))
        {
            if (isSystemParameter (p->paramID))
                continue;

            const auto found = saved.find (p->paramID);
            const float normalised = found != saved.end() ? p->convertTo0to1 (found->second) : p->getDefaultValue();
            if (std::abs (p->getValue() - normalised) > 1.0e-6f)
                p->setValueNotifyingHost (normalised);
        }
}

bool AncientSynthProcessor::saveUserPreset (const juce::String& name, const juce::String& category, juce::String& error)
{
    const auto cleaned = ancient::PresetLibrary::cleanName (name);
    const auto xml = createPresetXml (cleaned, category);

    if (! library.writeUser (*xml, error))
        return false;

    {
        const juce::ScopedLock lock (presetLock);
        userPresetActive = true;
        userPresetName = cleaned;
        userPresetCategory = category;
    }
    ++presetRevision;
    return true;
}

bool AncientSynthProcessor::loadEntry (const ancient::PresetEntry& entry)
{
    if (! entry.user)
    {
        loadPreset (entry.factoryIndex);
        return true;
    }

    const auto xml = library.read (entry);
    if (xml == nullptr)
        return false;

    changeWhileMuted ([this, &xml, &entry]
    {
        applyPresetXml (*xml);

        const juce::ScopedLock lock (presetLock);
        userPresetActive = true;
        userPresetName = entry.name;
        userPresetCategory = entry.category;
    });
    ++presetRevision;
    return true;
}

void AncientSynthProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset.load(), nullptr);
    state.setProperty ("filterTypes", 2, nullptr);   // 2: the types no longer include Off (see migrateOldFilterType)
    {
        const juce::ScopedLock lock (presetLock);
        state.setProperty ("userPreset", userPresetActive ? userPresetName : juce::String(), nullptr);
        state.setProperty ("userCategory", userPresetActive ? userPresetCategory : juce::String(), nullptr);
    }
    {
        juce::String map;
        for (int cc = 0; cc < 128; ++cc)
        {
            const int i = ccTarget[(size_t) cc].load();
            if (i >= 0)
                map += juce::String (cc) + "=" + learnable[(size_t) i]->paramID + ";";
        }
        state.setProperty ("midiMap", map, nullptr);
    }
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void AncientSynthProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        auto state = juce::ValueTree::fromXml (*xml);

        // Sessions saved before the filters had a power button have the types with Off first.
        if ((int) state.getProperty ("filterTypes", 1) < 2)
            for (int o = 0; o < numOscs; ++o)
            {
                auto type = state.getChildWithProperty ("id", oscId (o, "filter_type"));
                if (! type.isValid())
                    continue;
                auto on = state.getChildWithProperty ("id", oscId (o, "filter_on"));
                const auto fixed = migrateOldFilterType (juce::roundToInt ((float) type.getProperty ("value")),
                                                         ! on.isValid() || (float) on.getProperty ("value") > 0.5f);
                type.setProperty ("value", fixed.type, nullptr);
                if (on.isValid())
                    on.setProperty ("value", fixed.on ? 1.0f : 0.0f, nullptr);
                else
                {
                    juce::ValueTree added ("PARAM");
                    added.setProperty ("id", oscId (o, "filter_on"), nullptr);
                    added.setProperty ("value", fixed.on ? 1.0f : 0.0f, nullptr);
                    state.appendChild (added, nullptr);
                }
            }

        changeWhileMuted ([this, &state]
        {
            apvts.replaceState (state);

            // Sessions saved before presets were stored have no index, so they open on "Default".
            const int saved = (int) state.getProperty ("preset", 0);
            currentPreset.store (juce::jlimit (0, numPresets - 1, saved));

            for (auto& t : ccTarget)
                t.store (-1);
            for (const auto& entry : juce::StringArray::fromTokens (state.getProperty ("midiMap").toString(), ";", ""))
            {
                const int cc = entry.upToFirstOccurrenceOf ("=", false, false).getIntValue();
                const int i = indexOfParam (entry.fromFirstOccurrenceOf ("=", false, false));
                if (i >= 0 && isLearnableCc (cc))
                    ccTarget[(size_t) cc].store (i);
            }
            ++midiMapRevision;

            // A saved preset that was loaded stays named (its sound is in the parameters above).
            const juce::ScopedLock lock (presetLock);
            userPresetName = state.getProperty ("userPreset").toString();
            userPresetCategory = state.getProperty ("userCategory").toString();
            userPresetActive = userPresetName.isNotEmpty();
        });
    }
}

// This creates new instances of the plugin.
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AncientSynthProcessor();
}
