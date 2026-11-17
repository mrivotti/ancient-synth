#pragma once

#include <JuceHeader.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include "Parameters.h"
#include "Wavetables.h"
#include "Effects.h"

namespace ancient
{
constexpr int maxChunkSize = 512;

struct OscSettings
{
    Wave wave = Wave::Saw;
    int voices = 1;               // unison voices
    float detuneCents = 0.0f;     // total spread across the unison stack
    float pitchSemitones = 0.0f;  // transposes the whole wave
    float level = 0.5f;
    int route = 0;                // which shared filter this wave feeds, 0..numOscs-1
    int table = 0;                // wavetable used when wave is Wavetable
    float position = 0.0f;        // wavetable frame, 0..1
    // The filter in this slot: slot n is filter n. Waves are routed to filters.
    FilterType filterType = FilterType::Off;
    float cutoffHz = 2500.0f;
    float resonance = 0.2f;       // 0..1, mapped to Q
    bool steep = false;           // 24 dB per octave: two filters in a row, instead of one at 12 dB
    float keyTrack = 0.0f;        // 0..1: how far the cutoff follows the note, 1 being an octave per octave
    float drive = 0.0f;           // 0..1: saturation on the way into the filter
    int fmSource = -1;            // the wave that modulates this one (FM and Ring), or -1 for none
    float fm = 0.0f;              // 0..1: how far it bends the phase
    float ring = 0.0f;            // 0..1: how far it is multiplied by the source (ring modulation)
};

struct SynthSettings
{
    std::array<OscSettings, numOscs> osc;
    juce::ADSR::Parameters amp;
    float masterGain = 0.5f;
    float velAmp = 1.0f;         // 0..1: how much velocity sets the volume. 1 is fully, 0 not at all
    float velCutoff = 0.0f;      // -1..1: how far velocity moves the filter cutoffs, up to two octaves either way
    float glideSeconds = 0.0f;   // how long a note takes to slide from the last one's pitch (mono and legato only)
};

// The volume envelope. The attack rises in a straight line. The decay and the release fall
// exponentially, losing the same fraction of what is left every second, as a plucked string or a
// struck bell does, which sounds more natural than a straight line. The times are how long the fall
// takes to cover 40 dB (down to 1%): the decay's distance to the sustain level, and the release's from wherever
// the note is, so a low sustain doesn't cut the note off, which is what JUCE's ADSR does.
class AmpEnvelope
{
public:
    void setSampleRate (double sr) noexcept { sampleRate = sr; updateCoefficients(); }

    void setParameters (const juce::ADSR::Parameters& p) noexcept
    {
        params = p;
        updateCoefficients();
    }

    void noteOn() noexcept
    {
        stage = Stage::attack;
        level = 0.0f;
    }

    // Fades the note out over a few milliseconds from wherever it is, so a voice that is taken for a
    // new note doesn't cut off with a click. The voice goes idle when the fade is done.
    void steal() noexcept
    {
        if (stage == Stage::idle)
            return;

        stage = Stage::steal;
        stealStep = level / juce::jmax (1.0f, (float) (stealSeconds * sampleRate));
    }

    // How many samples the steal fade still needs.
    int stealSamplesLeft() const noexcept
    {
        return stealStep > 0.0f ? juce::jmax (1, (int) std::ceil (level / stealStep)) : 1;
    }

    bool isStealing() const noexcept { return stage == Stage::steal; }
    float getLevel() const noexcept { return level; }

    void noteOff() noexcept
    {
        if (stage != Stage::idle)
            stage = Stage::release;
    }

    void reset() noexcept
    {
        stage = Stage::idle;
        level = 0.0f;
    }

    bool isActive() const noexcept { return stage != Stage::idle; }

    void applyEnvelopeToBuffer (juce::AudioBuffer<float>& buffer, int start, int numSamples) noexcept
    {
        for (int i = 0; i < numSamples; ++i)
        {
            advance();
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                buffer.setSample (ch, start + i, buffer.getSample (ch, start + i) * level);
        }
    }

private:
    enum class Stage { idle, attack, decay, sustain, release, steal };

    static constexpr double stealSeconds = 0.004;

    void advance() noexcept
    {
        const float dt = 1.0f / (float) sampleRate;

        switch (stage)
        {
            case Stage::attack:
                level += dt / juce::jmax (params.attack, 0.001f);
                if (level >= 1.0f)
                {
                    level = 1.0f;
                    stage = Stage::decay;
                }
                break;

            case Stage::decay:
                level = params.sustain + (level - params.sustain) * decayCoef;
                if (level - params.sustain <= 0.001f * (1.0f - params.sustain) + 1.0e-6f)   // within 60 dB of it: settled
                {
                    level = params.sustain;
                    stage = Stage::sustain;
                }
                break;

            case Stage::sustain:
                level = params.sustain;
                break;

            case Stage::release:
                level *= releaseCoef;
                if (level <= 1.0e-4f)   // 80 dB down: silent
                {
                    level = 0.0f;
                    stage = Stage::idle;
                }
                break;

            case Stage::steal:
                level -= stealStep;
                if (level <= 0.0f)
                {
                    level = 0.0f;
                    stage = Stage::idle;
                }
                break;

            case Stage::idle:
            default:
                level = 0.0f;
                break;
        }
    }

    // The multiplier per sample that makes a fall cover 40 dB (a factor of 100) in `seconds`.
    float fallCoefficient (float seconds) const noexcept
    {
        return (float) std::exp (-4.605170 / (juce::jmax (seconds, 0.001f) * sampleRate));
    }

    void updateCoefficients() noexcept
    {
        decayCoef = fallCoefficient (params.decay);
        releaseCoef = fallCoefficient (params.release);
    }

    double sampleRate = 44100.0;
    float stealStep = 0.0f;
    float decayCoef = 0.999f, releaseCoef = 0.999f;
    juce::ADSR::Parameters params;
    Stage stage = Stage::idle;
    float level = 0.0f;
};

// The shape of one ADSR modulation source, in seconds and 0..1.
struct AdsrShape
{
    float delay = 0.0f, attack = 0.05f, decay = 0.3f, sustain = 0.6f, release = 0.5f;
};

// A modulation ADSR that belongs to one voice, so every note has its own envelope: overlapping
// or legato notes each start theirs from the beginning. The output runs 0 to 1.
class ModEnvelope
{
public:
    void trigger() noexcept { stage = Stage::delay; elapsed = 0.0f; level = 0.0f; }
    void reset() noexcept { stage = Stage::idle; level = 0.0f; }
    float value() const noexcept { return level; }

    // Moves the envelope on by `dt` seconds. `held` is whether the note, or the HOLD button, is down.
    void advance (double dt, const AdsrShape& shape, bool held) noexcept
    {
        const float step = (float) dt;

        if (held && (stage == Stage::idle || stage == Stage::release))
        {
            stage = Stage::delay;
            elapsed = 0.0f;
        }
        else if (! held && stage != Stage::idle && stage != Stage::release)
        {
            stage = Stage::release;
        }

        switch (stage)
        {
            case Stage::delay:
                elapsed += step;
                if (elapsed >= shape.delay)
                    stage = Stage::attack;
                break;

            case Stage::attack:
                level += step / juce::jmax (shape.attack, 0.001f);
                if (level >= 1.0f)
                {
                    level = 1.0f;
                    stage = Stage::decay;
                }
                break;

            case Stage::decay:
                level -= step * (1.0f - shape.sustain) / juce::jmax (shape.decay, 0.001f);
                if (level <= shape.sustain)
                {
                    level = shape.sustain;
                    stage = Stage::sustain;
                }
                break;

            case Stage::sustain:
                level = shape.sustain;
                break;

            case Stage::release:
                level -= step / juce::jmax (shape.release, 0.001f);
                if (level <= 0.0f)
                {
                    level = 0.0f;
                    stage = Stage::idle;
                }
                break;

            case Stage::idle:
            default:
                level = 0.0f;
                break;
        }
    }

private:
    enum class Stage { idle, delay, attack, decay, sustain, release };
    Stage stage = Stage::idle;
    float level = 0.0f, elapsed = 0.0f;
};

// A Random source: a new value at the start of each cycle, and a glide toward it. The shared sources run one of
// these for all voices. A source set to Per note gives every voice its own, picking from the voice's own generator.
struct RandomWalk
{
    double phase = 0.0;
    float target = 0.0f, value = 0.0f;

    // `pick` returns a value in -1..1. It is called once for each new target.
    template <typename Pick>
    void advance (double seconds, double rate, float smooth, Pick&& pick)
    {
        // Smoothing is the glide time as a fraction of the cycle, so 0 is a hard step.
        phase += rate * seconds;
        if (phase >= 1.0)
        {
            phase -= std::floor (phase);
            target = pick();
        }

        if (smooth <= 0.001f)
            value = target;
        else
            value += (target - value) * (float) (1.0 - std::exp (-seconds / ((double) smooth * 0.5 / rate)));
    }

    // Starts on a value of its own, so each note begins somewhere different.
    template <typename Pick>
    void restart (Pick&& pick)
    {
        phase = 0.0;
        target = value = pick();
    }
};

// One channel of the Noise wave: white noise, with a pink and a brown version made from it. `colour` (the
// wave's Position) fades from white, through pink, to brown. Each version is scaled to the same loudness, so the
// level doesn't change with the colour. Every note and channel has its own seed, so a render repeats exactly.
struct NoiseChannel
{
    void seed (uint32_t s) noexcept
    {
        state = s * 2654435761u | 1u;
        b0 = b1 = b2 = brown = 0.0f;
    }

    float next (float colour) noexcept
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        const float white = (float) (state >> 8) * (2.0f / 16777216.0f) - 1.0f;

        // Pink: three leaky integrators at different speeds (Paul Kellet's filter). Brown: one slow one.
        b0 = 0.99765f * b0 + white * 0.0990460f;
        b1 = 0.96300f * b1 + white * 0.2965164f;
        b2 = 0.57000f * b2 + white * 1.0526913f;
        const float pink = (b0 + b1 + b2 + white * 0.1848f) * 0.339f;
        brown = 0.995f * brown + 0.05f * white;

        const float c = juce::jlimit (0.0f, 1.0f, colour);
        return c < 0.5f ? white + (pink - white) * (2.0f * c)
                        : pink + (brown * 2.035f - pink) * (2.0f * c - 1.0f);
    }

    uint32_t state = 1;
    float b0 = 0.0f, b1 = 0.0f, b2 = 0.0f, brown = 0.0f;
};

struct RandomShape { double rate = 2.0; float smooth = 0.0f; };

// Per-note expression from an MPE controller. All-zero means "no expression".
struct MpeExpression
{
    float bendSemitones = 0.0f;  // pitch bend, already scaled by the bend range
    float pressure = 0.0f;       // channel pressure, 0..1: opens the filter cutoff
    float slide = 0.0f;          // CC74, -1..1: shifts the filter resonance
    float morph = 0.0f;          // 0..1: added to every wavetable's Position
};

//==============================================================================
// Oscillator waveforms. Saw and square use PolyBLEP to reduce aliasing.
inline double polyBlep (double t, double dt) noexcept
{
    if (t < dt)
    {
        t /= dt;
        return t + t - t * t - 1.0;
    }
    if (t > 1.0 - dt)
    {
        t = (t - 1.0) / dt;
        return t * t + t + t + 1.0;
    }
    return 0.0;
}

// A triangle has no jumps, only corners: its slope flips at the top and the bottom. PolyBLAMP smooths
// each corner over two samples, the way PolyBLEP does for a jump, so the harmonics above Nyquist
// that a plain triangle makes (and that fold back as noise) are largely removed.
// t is how far the phase is past the corner; dt is the phase step per sample.
inline double polyBlamp (double t, double dt) noexcept
{
    if (t < dt)
    {
        t = t / dt - 1.0;
        return -(t * t * t) / 3.0;
    }
    if (t > 1.0 - dt)
    {
        t = (t - 1.0) / dt + 1.0;
        return (t * t * t) / 3.0;
    }
    return 0.0;
}

inline float oscSample (Wave wave, double phase, double dt) noexcept
{
    switch (wave)
    {
        case Wave::Sine:
            return (float) std::sin (juce::MathConstants<double>::twoPi * phase);

        case Wave::Triangle:
        {
            // The slope changes by +8 (per cycle) at the bottom, half a cycle on, and by -8 at the top.
            double shifted = phase + 0.5;
            if (shifted >= 1.0) shifted -= 1.0;
            return (float) (2.0 * std::abs (2.0 * phase - 1.0) - 1.0
                            + 4.0 * dt * (polyBlamp (shifted, dt) - polyBlamp (phase, dt)));
        }

        case Wave::Square:
        {
            double s = phase < 0.5 ? 1.0 : -1.0;
            s += polyBlep (phase, dt);
            double shifted = phase + 0.5;
            if (shifted >= 1.0) shifted -= 1.0;
            s -= polyBlep (shifted, dt);
            return (float) s;
        }

        case Wave::Wavetable:
        case Wave::Noise:
            return 0.0f;  // made by the voice, not from a formula

        case Wave::Saw:
        default:
            return (float) (2.0 * phase - 1.0 - polyBlep (phase, dt));
    }
}

//==============================================================================
// Topology-preserving state variable filter (Zavalishin). Stable at any Q.
struct StateVariableFilter
{
    void setCoefficients (float cutoffHz, float q, float sampleRate) noexcept
    {
        const float fc = juce::jlimit (20.0f, sampleRate * 0.49f, cutoffHz);
        g  = std::tan (juce::MathConstants<float>::pi * fc / sampleRate);
        k  = 1.0f / q;
        a1 = 1.0f / (1.0f + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    void reset() noexcept
    {
        ic1.fill (0.0f);
        ic2.fill (0.0f);
    }

    float process (int channel, float x, FilterType type) noexcept
    {
        const float v3 = x - ic2[(size_t) channel];
        const float v1 = a1 * ic1[(size_t) channel] + a2 * v3;
        const float v2 = ic2[(size_t) channel] + a2 * ic1[(size_t) channel] + a3 * v3;
        ic1[(size_t) channel] = 2.0f * v1 - ic1[(size_t) channel];
        ic2[(size_t) channel] = 2.0f * v2 - ic2[(size_t) channel];

        switch (type)
        {
            case FilterType::LowPass:  return v2;
            case FilterType::HighPass: return x - k * v1 - v2;
            case FilterType::BandPass: return v1;
            case FilterType::Off:
            default:                   return x;
        }
    }

    float g = 0.0f, k = 1.0f, a1 = 1.0f, a2 = 0.0f, a3 = 0.0f;
    std::array<float, 2> ic1 {}, ic2 {};
};

inline float qFromResonance (float r) noexcept
{
    return 0.5f + r * 11.5f; // 0.5 .. 12
}

// The resonance peak adds level at the cutoff, up to +21 dB at the top. Above a Q of 6 the filter's output is
// scaled back by the square root of how far past that it is, so a high resonance still rings but doesn't
// jump out (-3 dB at the top). Lower resonances are left alone.
inline float resonanceMakeup (float q) noexcept
{
    return q > 6.0f ? std::sqrt (6.0f / q) : 1.0f;
}

//==============================================================================
// One polyphonic voice: three waves, each with unison + detune + its own filter,
// summed and shaped by a shared amplitude envelope.
class SynthVoice
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        env.setSampleRate (sr);
        for (auto& b : oscBuffers)
            b.setSize (2, maxChunkSize);
        mixBuffer.setSize (2, maxChunkSize);
        filterBuffer.setSize (2, maxChunkSize);
        kill();
    }

    void setSettings (const SynthSettings& s)
    {
        settings = s;
        env.setParameters (settings.amp);
    }

    // `glide` makes the note slide to its pitch from where the voice was sounding, if it was.
    void noteOn (int newNote, float velocity, uint64_t stamp, int channel, bool glide = false)
    {
        const double from = glide && env.isActive() ? soundingPitch() : std::numeric_limits<double>::quiet_NaN();

        // A voice that is still sounding fades out first, then starts the new note, so taking it
        // doesn't click. The voice answers to the new note straight away.
        if (env.isActive() && env.getLevel() > 1.0e-4f)
        {
            pending = { newNote, velocity, channel, from };
            hasPending = true;
            pendingOff = false;
            note = newNote;
            midiChannel = channel;
            startStamp = stamp;
            held = true;
            env.steal();
            return;
        }

        hasPending = false;
        beginNote (newNote, velocity, stamp, channel, from);
    }

    // Legato: the voice moves on to a new note without starting its envelopes again, gliding if Glide is up.
    void legatoTo (int newNote, float velocity, uint64_t stamp, int channel)
    {
        note = newNote;
        midiChannel = channel;
        startStamp = stamp;
        held = true;

        if (hasPending)   // still waiting for a fade to finish: the waiting note changes instead
        {
            pending.note = newNote;
            pending.velocity = velocity;
            pending.channel = channel;
            return;
        }

        const double from = soundingPitch();
        vel = velocity;
        renderNote = newNote;
        baseFrequency = juce::MidiMessage::getMidiNoteInHertz (newNote);
        glideOffset = settings.glideSeconds > 0.0f ? from - (double) newNote : 0.0;
    }

    // The pitch being played now, in MIDI notes, including any glide still to go.
    double soundingPitch() const noexcept { return (double) renderNote + glideOffset; }

    void beginNote (int newNote, float velocity, uint64_t stamp, int channel,
                    double glideFrom = std::numeric_limits<double>::quiet_NaN())
    {
        for (int o = 0; o < numOscs; ++o)
            levelCurrent[(size_t) o] = settings.osc[(size_t) o].level;

        note = renderNote = newNote;
        glideOffset = (std::isnan (glideFrom) || settings.glideSeconds <= 0.0f) ? 0.0 : glideFrom - (double) newNote;
        vel = velocity;
        startStamp = stamp;
        midiChannel = channel;
        expression = {};
        bendSmoothed = 0.0;
        bendFrom = bendTarget = 0.0;
        rampPos = rampLength = 1.0;
        samplesSinceBendChange = 0.0;
        positionReady = false;
        held = true;
        baseFrequency = juce::MidiMessage::getMidiNoteInHertz (newNote);

        // Spread the starting phases so unison voices don't cancel at the attack.
        for (int o = 0; o < numOscs; ++o)
            for (int u = 0; u < maxUnison; ++u)
                phase[(size_t) o][(size_t) u] = std::fmod (0.618034 * u + 0.137 * o, 1.0);

        for (auto& f : filters)
            f.reset();
        for (auto& f : filters2)
            f.reset();
        driveState = {};

        for (auto& m : modEnvs)
            m.trigger();
        lfoPhases.fill (0.0);

        for (size_t o = 0; o < (size_t) numOscs; ++o)
        {
            for (size_t c = 0; c < 2; ++c)
                noise[o][c].seed ((uint32_t) (startStamp + 1) * 8u + (uint32_t) (o * 2 + c));
            fmPhase[o] = 0.0;
            fmNoise[o].seed ((uint32_t) (startStamp + 1) * 8u + 7u);
            fmPrevious[o] = settings.osc[o].fm;
            ringPrevious[o] = settings.osc[o].ring;
        }

        // Each note has its own generator, seeded from its number, so notes struck together pick different
        // values and a render still repeats exactly.
        rngState = (uint32_t) (0x9e3779b9u * (uint32_t) (startStamp + 1)) | 1u;
        for (auto& r : randoms)
            r.restart ([this] { return nextRandom(); });

        env.noteOn();
    }

    void noteOff()
    {
        held = false;

        // The note is still waiting for the fade. It starts and is released at once.
        if (hasPending)
            pendingOff = true;
        else
            env.noteOff();
    }

    void kill()
    {
        held = false;
        hasPending = false;
        glideOffset = 0.0;
        env.reset();
        for (auto& m : modEnvs)
            m.reset();
    }

    bool isActive() const noexcept { return env.isActive(); }
    bool isHeld() const noexcept { return held; }
    int getNote() const noexcept { return note; }
    int getMidiChannel() const noexcept { return midiChannel; }
    uint64_t getStartStamp() const noexcept { return startStamp; }

    void setExpression (const MpeExpression& e) noexcept { expression = e; }

    // Moves this voice's modulation envelopes on by `n` samples. A gate (the HOLD button) holds an envelope too.
    void advanceMod (int n, const std::array<AdsrShape, numAdsrs>& shapes, const std::array<bool, numAdsrs>& gates) noexcept
    {
        const double dt = (double) n / sampleRate;
        for (size_t i = 0; i < (size_t) numAdsrs; ++i)
            modEnvs[i].advance (dt, shapes[i], held || gates[i]);
    }

    float getModValue (int i) const noexcept { return modEnvs[(size_t) i].value(); }

    // This voice's own LFOs, for the ones set to Per note. Each starts at the beginning of its cycle with the
    // note and moves on by `steps` (a fraction of a cycle) for each step of the audio.
    void advanceLfos (const std::array<double, numLfos>& steps) noexcept
    {
        for (size_t l = 0; l < (size_t) numLfos; ++l)
        {
            lfoPhases[l] += steps[l];
            lfoPhases[l] -= std::floor (lfoPhases[l]);
        }
    }

    // This voice's own Random sources, for the ones set to Per note.
    void advanceRandoms (double seconds, const std::array<RandomShape, numRandoms>& shapes) noexcept
    {
        for (size_t i = 0; i < (size_t) numRandoms; ++i)
            randoms[i].advance (seconds, shapes[i].rate, shapes[i].smooth, [this] { return nextRandom(); });
    }

    float getRandomValue (int i) const noexcept { return randoms[(size_t) i].value; }

    float getLfoValue (int l, Wave shape) const noexcept { return oscSample (shape, lfoPhases[(size_t) l], 0.0); }

    // The wavetable Position this voice is playing now, 0..1 before the morph is added.
    double getPosition (int o) const noexcept { return positionSmoothed[(size_t) o]; }

    // Adds this voice's output into `out` (expects stereo).
    void render (juce::AudioBuffer<float>& out, int startSample, int numSamples)
    {
        if (! env.isActive())
            return;

        for (int done = 0; done < numSamples;)
        {
            int n = std::min (maxChunkSize, numSamples - done);

            // Stop the chunk where the fade ends, so the new note starts on the right sample.
            if (hasPending)
                n = std::min (n, env.stealSamplesLeft());

            renderChunk (out, startSample + done, n);
            done += n;

            if (hasPending && ! env.isActive())
                startPending();

            if (! env.isActive())
                break;
        }
    }

private:
    void startPending()
    {
        hasPending = false;
        const auto keep = startStamp;
        beginNote (pending.note, pending.velocity, keep, pending.channel, pending.glideFrom);
        if (pendingOff)
        {
            held = false;
            env.noteOff();
        }
        pendingOff = false;
    }

    // Pitch bend arrives as discrete updates. Each update starts a straight ramp from the
    // current pitch to the new value, lasting as long as the gap since the previous update,
    // so the pitch moves continuously and the next update picks up where the ramp is.
    void smoothBend (int n) noexcept
    {
        // Glide: the time to cover 99% of the way (a fall of 40 dB), as for the envelopes.
        const double glideCoefficient = settings.glideSeconds > 0.0f
                                          ? std::exp (-4.60517 / ((double) settings.glideSeconds * sampleRate))
                                          : 0.0;
        const double target = expression.bendSemitones;

        if (std::abs (target - bendTarget) > 1.0e-9)
        {
            const double gap = juce::jlimit (minRampSamples, maxRampSamples, samplesSinceBendChange);
            bendFrom = bendSmoothed;
            bendTarget = target;
            rampLength = gap;
            rampPos = 0.0;
            samplesSinceBendChange = 0.0;
        }
        samplesSinceBendChange += n;

        for (int i = 0; i < n; ++i)
        {
            if (rampPos < rampLength)
            {
                rampPos += 1.0;
                bendSmoothed = bendFrom + (bendTarget - bendFrom) * (rampPos / rampLength);
            }
            else
            {
                bendSmoothed = bendTarget;
            }

            // The pitch the voice is gliding from moves toward the note's own, losing the same fraction each sample.
            bendRamp[(size_t) i] = bendSmoothed + glideOffset;
            glideOffset *= glideCoefficient;
        }

        if (std::abs (glideOffset) < 1.0e-6)
            glideOffset = 0.0;
    }

    // Wavetable Position, moved toward its target over about 20 ms. The first call snaps to
    // the target, so a new note starts at the right frame.
    // The Position moves toward its target over about 20 ms. It is smoothed for every sample, so the
    // wavetable changes gradually; a per-chunk step would click at each chunk boundary.
    void updatePositions (int n) noexcept
    {
        const double coeff = 1.0 - std::exp (-1.0 / (0.02 * sampleRate));

        for (int o = 0; o < numOscs; ++o)
        {
            const double target = juce::jlimit (0.0, 1.0, (double) settings.osc[(size_t) o].position + expression.morph);

            if (! positionReady)
                positionSmoothed[(size_t) o] = target;

            for (int i = 0; i < n; ++i)
            {
                positionSmoothed[(size_t) o] += (target - positionSmoothed[(size_t) o]) * coeff;
                positionRamp[(size_t) o][(size_t) i] = positionSmoothed[(size_t) o];
            }
        }

        positionReady = true;
    }

    void renderChunk (juce::AudioBuffer<float>& out, int start, int n)
    {
        smoothBend (n);
        updatePositions (n);
        mixBuffer.clear (0, n);

        // Each wave's level moves from its last value to the new one across this chunk, so a level
        // that changes between chunks (from an LFO, say) doesn't click.
        std::array<float, numOscs> levelFrom {}, levelTo {};
        for (int o = 0; o < numOscs; ++o)
        {
            levelFrom[(size_t) o] = levelCurrent[(size_t) o];
            levelTo[(size_t) o] = settings.osc[(size_t) o].level;
            levelCurrent[(size_t) o] = levelTo[(size_t) o];
        }

        // Each filter takes the waves routed to it, summed, then filters them together.
        for (int f = 0; f < numOscs; ++f)
        {
            filterBuffer.clear (0, n);
            bool routed = false;

            for (int o = 0; o < numOscs; ++o)
            {
                const auto& os = settings.osc[(size_t) o];
                const float from = levelFrom[(size_t) o], to = levelTo[(size_t) o];
                if ((from <= 0.0f && to <= 0.0f) || os.route != f)
                    continue;

                renderOscillator (o, n);

                for (int ch = 0; ch < 2; ++ch)
                {
                    float* dest = filterBuffer.getWritePointer (ch);
                    const float* source = oscBuffers[(size_t) o].getReadPointer (ch);
                    for (int i = 0; i < n; ++i)
                        dest[i] += source[i] * (from + (to - from) * (float) (i + 1) / (float) n);
                }
                routed = true;
            }

            if (! routed)
                continue;

            applyFilter (f, n);

            for (int ch = 0; ch < 2; ++ch)
                mixBuffer.addFrom (ch, 0, filterBuffer, ch, 0, n);
        }

        env.applyEnvelopeToBuffer (mixBuffer, 0, n);

        // Velocity sets the volume as far as Vel Amp says: 1 follows it fully, 0 ignores it.
        const float velocityGain = 1.0f - settings.velAmp + settings.velAmp * vel;
        for (int ch = 0; ch < 2; ++ch)
            mixBuffer.applyGain (ch, 0, n, velocityGain);

        const int outChannels = juce::jmin (2, out.getNumChannels());
        for (int ch = 0; ch < outChannels; ++ch)
            out.addFrom (ch, start, mixBuffer, ch, 0, n);
    }

    // Filters the summed waves in filterBuffer with shared filter f.
    void applyFilter (int f, int n)
    {
        const auto& os = settings.osc[(size_t) f];
        if (os.filterType == FilterType::Off)
            return;

        // MPE: pressure opens the cutoff by up to two octaves, slide moves it up or down
        // by up to an octave and moves the resonance by up to half its range. Key tracking moves it
        // with the note, from middle C.
        auto& filter = filters[(size_t) f];
        // Key tracking moves it with the note from middle C. Velocity opens it for hard playing and closes it for
        // soft, by up to two octaves either way.
        const float octaves = 2.0f * expression.pressure + expression.slide
                              + os.keyTrack * ((float) note - 60.0f) / 12.0f
                              + settings.velCutoff * 4.0f * (vel - 0.5f);
        const float cutoff = os.cutoffHz * std::pow (2.0f, octaves);
        const float resonance = juce::jlimit (0.0f, 1.0f, os.resonance + 0.5f * expression.slide);
        const float q = qFromResonance (resonance);
        const float makeupGain = resonanceMakeup (q);

        // 24 dB is two filters in a row at the same cutoff. The first stays gentle and the second takes the
        // resonance, so the peak is the same as at 12 dB and the slope is twice as steep.
        auto& second = filters2[(size_t) f];
        if (os.steep)
        {
            filter.setCoefficients (cutoff, 0.7071f, (float) sampleRate);
            second.setCoefficients (cutoff, q, (float) sampleRate);
        }
        else
        {
            filter.setCoefficients (cutoff, q, (float) sampleRate);
        }

        // Drive: the signal is pushed into a soft clipper before the filter. The clipper is anti-aliased,
        // and its output is scaled so the level doesn't change much as the drive goes up.
        const bool driven = os.drive > 0.0f;
        const double gain = 1.0 + 5.0 * (double) os.drive;
        const double makeup = 1.0 / std::sqrt (gain);
        auto& previous = driveState[(size_t) f];

        float* data[2] { filterBuffer.getWritePointer (0), filterBuffer.getWritePointer (1) };
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
            {
                float x = data[c][i];

                if (driven)
                {
                    const double u = (double) x * gain;
                    x = (float) (Drive::clip (u, previous[(size_t) c]) * makeup);
                    previous[(size_t) c] = u;
                }

                x = filter.process (c, x, os.filterType);
                if (os.steep)
                    x = second.process (c, x, os.filterType);
                data[c][i] = x * makeupGain;
            }
    }

    // The signal that bends wave `o`: its FM source wave, one voice, at that wave's pitch, at full size. It has
    // its own phase, so it doesn't matter whether the source wave itself is heard.
    void renderModulator (int o, int n)
    {
        const int m = settings.osc[(size_t) o].fmSource;
        const auto& ms = settings.osc[(size_t) m];
        const auto& cs = settings.osc[(size_t) o];

        // The modulator's pitch relative to this wave's: the same bend, its own transposition.
        const double relative = std::pow (2.0, (double) (ms.pitchSemitones - cs.pitchSemitones) / 12.0);
        double& ph = fmPhase[(size_t) o];

        const bool table = ms.wave == Wave::Wavetable;
        const auto& wavetable = wt::tables()[(size_t) juce::jlimit (0, wt::numTables - 1, ms.table)];
        const int level = table ? wt::Table::levelFor (baseFrequency * relative * 2.0, sampleRate) : 0;

        for (int i = 0; i < n; ++i)
        {
            const double inc = baseFrequency * relative * freqMul[(size_t) i] / sampleRate;

            if (ms.wave == Wave::Noise)
                fmSignal[(size_t) i] = juce::jlimit (-1.0f, 1.0f, fmNoise[(size_t) o].next ((float) positionRamp[(size_t) m][(size_t) i]));
            else if (table)
                fmSignal[(size_t) i] = wavetable.read (level, wt::Table::framesAt ((float) positionRamp[(size_t) m][(size_t) i]), ph);
            else
                fmSignal[(size_t) i] = oscSample (ms.wave, ph, inc);

            ph += inc;
            ph -= std::floor (ph);
        }
    }

    void renderOscillator (int o, int n)
    {
        auto& buf = oscBuffers[(size_t) o];
        buf.clear (0, n);

        float* left  = buf.getWritePointer (0);
        float* right = buf.getWritePointer (1);

        const auto& os = settings.osc[(size_t) o];
        const int numUnison = juce::jlimit (1, maxUnison, os.voices);
        const float norm = 1.0f / std::sqrt ((float) numUnison);

        // Per-sample frequency multiplier: the wave's own pitch and the smoothed bend.
        float maxMul = 1.0f;
        for (int i = 0; i < n; ++i)
        {
            freqMul[(size_t) i] = std::pow (2.0, (os.pitchSemitones + bendRamp[(size_t) i]) / 12.0);
            maxMul = std::max (maxMul, (float) freqMul[(size_t) i]);
        }

        // Low notes stay centred so the bass keeps its weight in mono; the stereo
        // spread fades in above roughly 110 Hz.
        const float stereoWidth = juce::jlimit (0.0f, 1.0f, (float) ((baseFrequency * freqMul[0] - 110.0) / 150.0));

        // FM and Ring: another wave modulates this one. Its first voice runs at the modulator's own pitch, whatever its level.
        const bool valid = os.fmSource >= 0 && os.fmSource != o;
        const bool fmOn = valid && (os.fm > 0.0f || fmPrevious[(size_t) o] > 0.0f);
        const bool ringOn = valid && (os.ring > 0.0f || ringPrevious[(size_t) o] > 0.0f);
        if (fmOn || ringOn)
            renderModulator (o, n);
        const float fmFrom = fmPrevious[(size_t) o], fmTo = os.fm;
        const float ringFrom = ringPrevious[(size_t) o], ringTo = os.ring;
        fmPrevious[(size_t) o] = fmTo;
        ringPrevious[(size_t) o] = ringTo;
        // The FM amount is in cycles of phase: 1 bends the phase by up to about 1.6 cycles (a modulation index of 10).
        constexpr float fmCycles = 1.6f;

        // Noise has no pitch, unison or detune: each channel has its own noise, and Position is its colour.
        if (os.wave == Wave::Noise)
        {
            for (int i = 0; i < n; ++i)
            {
                const float colour = (float) positionRamp[(size_t) o][(size_t) i];
                left[i]  = noise[(size_t) o][0].next (colour);
                right[i] = noise[(size_t) o][1].next (colour);

                // Ring modulated noise is a metallic, pitched hiss.
                if (ringOn)
                {
                    const float amount = ringFrom + (ringTo - ringFrom) * (float) (i + 1) / (float) n;
                    const float gain = 1.0f - amount + amount * fmSignal[(size_t) i];
                    left[i] *= gain;
                    right[i] *= gain;
                }
            }
            return;
        }

        const bool useTable = os.wave == Wave::Wavetable;
        const auto& table = wt::tables()[(size_t) juce::jlimit (0, wt::numTables - 1, os.table)];


        for (int u = 0; u < numUnison; ++u)
        {
            // Unison voices are spread evenly from -detune to +detune and
            // panned from left to right, so wide stacks sound wide.
            const float spread = numUnison > 1
                                   ? 2.0f * (float) u / (float) (numUnison - 1) - 1.0f
                                   : 0.0f;
            const double ratio = std::pow (2.0, spread * os.detuneCents / 1200.0);
            const double baseInc = baseFrequency * ratio / sampleRate;

            const float angle = (spread * stereoWidth + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
            const float gainL = std::cos (angle) * norm;
            const float gainR = std::sin (angle) * norm;

            // The table level is chosen once per unison voice, for its highest frequency in this chunk.
            const int level = useTable ? wt::Table::levelFor (baseFrequency * ratio * maxMul, sampleRate) : 0;

            double& ph = phase[(size_t) o][(size_t) u];

            for (int i = 0; i < n; ++i)
            {
                const double inc = baseInc * freqMul[(size_t) i];

                // With FM the wave is read at a phase moved by the modulator.
                double readPhase = ph;
                if (fmOn)
                {
                    const float amount = fmFrom + (fmTo - fmFrom) * (float) (i + 1) / (float) n;
                    readPhase += (double) (fmSignal[(size_t) i] * amount * fmCycles);
                    readPhase -= std::floor (readPhase);
                }

                // The frames follow the Position sample by sample, so the wavetable glides.
                const float s = useTable
                                  ? table.read (level, wt::Table::framesAt ((float) positionRamp[(size_t) o][(size_t) i]), readPhase)
                                  : oscSample (os.wave, readPhase, inc);
                // Ring: the wave is multiplied by the source, mixed with the plain wave.
                float out = s;
                if (ringOn)
                {
                    const float amount = ringFrom + (ringTo - ringFrom) * (float) (i + 1) / (float) n;
                    out = s * (1.0f - amount + amount * fmSignal[(size_t) i]);
                }
                left[i]  += out * gainL;
                right[i] += out * gainR;

                ph += inc;
                if (ph >= 1.0)
                    ph -= 1.0;
            }
        }

    }

    static constexpr double minRampSamples = 64.0;    // shortest glide between bend updates, about 1.5 ms at 44.1 kHz
    static constexpr double maxRampSamples = 4800.0;  // longest glide, about 100 ms at 48 kHz

    struct PendingNote { int note = -1; float velocity = 0.0f; int channel = 0; double glideFrom = 0.0; };
    PendingNote pending;
    bool hasPending = false;   // a new note is waiting for the old one to fade out
    bool pendingOff = false;   // and was released before it could start

    std::array<ModEnvelope, numAdsrs> modEnvs;
    std::array<double, numLfos> lfoPhases {};   // where each of this voice's LFOs is in its cycle, 0..1

    std::array<RandomWalk, numRandoms> randoms;
    uint32_t rngState = 1;
    float nextRandom() noexcept   // xorshift32, -1..1
    {
        rngState ^= rngState << 13;
        rngState ^= rngState >> 17;
        rngState ^= rngState << 5;
        return (float) (rngState >> 8) * (2.0f / 16777216.0f) - 1.0f;
    }

    SynthSettings settings;
    MpeExpression expression;
    AmpEnvelope env;

    double bendSmoothed = 0.0;                                // bend in use now, semitones
    double bendFrom = 0.0, bendTarget = 0.0;                  // the current ramp's start and end
    double rampPos = 0.0, rampLength = 1.0;                   // position and length of the ramp, samples
    double samplesSinceBendChange = 0.0;
    std::array<double, numOscs> positionSmoothed {};          // wavetable Position in use, 0..1
    std::array<std::array<double, maxChunkSize>, numOscs> positionRamp {};  // the Position for each sample
    std::array<float, numOscs> levelCurrent {};  // each wave's level at the end of the last chunk
    bool positionReady = false;
    std::array<double, maxChunkSize> bendRamp {};             // smoothed bend per sample
    std::array<double, maxChunkSize> freqMul {};              // frequency multiplier per sample

    std::array<juce::AudioBuffer<float>, numOscs> oscBuffers;
    juce::AudioBuffer<float> mixBuffer;
    juce::AudioBuffer<float> filterBuffer;   // the waves routed to one filter, before it

    std::array<std::array<NoiseChannel, 2>, numOscs> noise {};
    std::array<double, numOscs> fmPhase {};          // each wave's modulator: where it is in its cycle
    std::array<NoiseChannel, numOscs> fmNoise {};    // for a Noise wave used as a modulator
    std::array<float, numOscs> fmPrevious {};        // each wave's FM amount at the end of the last chunk
    std::array<float, numOscs> ringPrevious {};      // and its Ring amount
    std::array<float, maxChunkSize> fmSignal {};     // the modulator's output for each sample of the chunk
    std::array<std::array<double, maxUnison>, numOscs> phase {};
    std::array<StateVariableFilter, numOscs> filters {};
    std::array<StateVariableFilter, numOscs> filters2 {};   // the second stage, for 24 dB
    std::array<std::array<double, 2>, numOscs> driveState {};  // the last driven input of each filter, for the anti-aliasing

    double sampleRate = 44100.0;
    double baseFrequency = 440.0;
    float vel = 0.0f;
    int note = -1;
    int renderNote = -1;         // the note whose pitch is being played; it follows `note` once a waiting note starts
    double glideOffset = 0.0;    // semitones still to slide, from the last note's pitch to this one's
    int midiChannel = 0;         // 0-based
    bool held = false;
    uint64_t startStamp = 0;
};
}
