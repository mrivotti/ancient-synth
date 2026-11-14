#pragma once

#include <JuceHeader.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "Parameters.h"
#include "Wavetables.h"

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
};

struct SynthSettings
{
    std::array<OscSettings, numOscs> osc;
    juce::ADSR::Parameters amp;
    float masterGain = 0.5f;
};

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

inline float oscSample (Wave wave, double phase, double dt) noexcept
{
    switch (wave)
    {
        case Wave::Sine:
            return (float) std::sin (juce::MathConstants<double>::twoPi * phase);

        case Wave::Triangle:
            return (float) (2.0 * std::abs (2.0 * phase - 1.0) - 1.0);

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
            return 0.0f;  // read from a table by the voice, not from a formula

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

    void noteOn (int newNote, float velocity, uint64_t stamp, int channel)
    {
        note = newNote;
        vel = velocity;
        startStamp = stamp;
        midiChannel = channel;
        expression = {};
        bendSmoothed = 0.0;
        bendFrom = bendTarget = 0.0;
        rampPos = rampLength = 1.0;
        samplesSinceBendChange = 0.0;
        positionReady = false;
        glideSemitones = 0.0;
        held = true;
        baseFrequency = juce::MidiMessage::getMidiNoteInHertz (newNote);

        // Spread the starting phases so unison voices don't cancel at the attack.
        for (int o = 0; o < numOscs; ++o)
            for (int u = 0; u < maxUnison; ++u)
                phase[(size_t) o][(size_t) u] = std::fmod (0.618034 * u + 0.137 * o, 1.0);

        for (auto& f : filters)
            f.reset();

        env.noteOn();
    }

    // A new note takes over this voice without retriggering the envelope. The pitch
    // starts at the old note and slides to the new one over about 30 ms.
    void glideTo (int newNote, uint64_t stamp, int channel)
    {
        glideSemitones += (double) note - (double) newNote;
        glideDecay = std::exp (-1.0 / (0.03 * sampleRate));

        note = newNote;
        startStamp = stamp;
        midiChannel = channel;
        held = true;
        baseFrequency = juce::MidiMessage::getMidiNoteInHertz (newNote);
    }

    void noteOff()
    {
        held = false;
        env.noteOff();
    }

    void kill()
    {
        held = false;
        env.reset();
    }

    bool isActive() const noexcept { return env.isActive(); }
    bool isHeld() const noexcept { return held; }
    int getNote() const noexcept { return note; }
    int getMidiChannel() const noexcept { return midiChannel; }
    uint64_t getStartStamp() const noexcept { return startStamp; }

    void setExpression (const MpeExpression& e) noexcept { expression = e; }

    // Adds this voice's output into `out` (expects stereo).
    void render (juce::AudioBuffer<float>& out, int startSample, int numSamples)
    {
        if (! env.isActive())
            return;

        for (int done = 0; done < numSamples;)
        {
            const int n = std::min (maxChunkSize, numSamples - done);
            renderChunk (out, startSample + done, n);
            done += n;
        }
    }

private:
    // Pitch bend arrives as discrete updates. Each update starts a straight ramp from the
    // current pitch to the new value, lasting as long as the gap since the previous update,
    // so the pitch moves continuously and the next update picks up where the ramp is.
    void smoothBend (int n) noexcept
    {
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

            bendRamp[(size_t) i] = bendSmoothed;
        }
    }

    // Wavetable Position, moved toward its target over about 20 ms. The first call snaps to
    // the target, so a new note starts at the right frame.
    void updatePositions (int n) noexcept
    {
        const double coeff = 1.0 - std::exp (-(double) n / (0.02 * sampleRate));

        for (int o = 0; o < numOscs; ++o)
        {
            const double target = juce::jlimit (0.0, 1.0, (double) settings.osc[(size_t) o].position + expression.morph);

            if (! positionReady)
                positionSmoothed[(size_t) o] = target;
            else
                positionSmoothed[(size_t) o] += (target - positionSmoothed[(size_t) o]) * coeff;
        }

        positionReady = true;
    }

    // The glide offset, per sample, decaying toward zero.
    void updateGlide (int n) noexcept
    {
        double g = glideSemitones;
        for (int i = 0; i < n; ++i)
        {
            glideRamp[(size_t) i] = g;
            g *= glideDecay;
        }
        glideSemitones = std::abs (g) < 1.0e-4 ? 0.0 : g;
    }

    void renderChunk (juce::AudioBuffer<float>& out, int start, int n)
    {
        smoothBend (n);
        updateGlide (n);
        updatePositions (n);
        mixBuffer.clear (0, n);

        // Each filter takes the waves routed to it, summed, then filters them together.
        for (int f = 0; f < numOscs; ++f)
        {
            filterBuffer.clear (0, n);
            bool routed = false;

            for (int o = 0; o < numOscs; ++o)
            {
                const auto& os = settings.osc[(size_t) o];
                if (os.level <= 0.0f || os.route != f)
                    continue;

                renderOscillator (o, n);

                for (int ch = 0; ch < 2; ++ch)
                    filterBuffer.addFrom (ch, 0, oscBuffers[(size_t) o], ch, 0, n, os.level);
                routed = true;
            }

            if (! routed)
                continue;

            applyFilter (f, n);

            for (int ch = 0; ch < 2; ++ch)
                mixBuffer.addFrom (ch, 0, filterBuffer, ch, 0, n);
        }

        env.applyEnvelopeToBuffer (mixBuffer, 0, n);

        for (int ch = 0; ch < 2; ++ch)
            mixBuffer.applyGain (ch, 0, n, vel);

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
        // by up to an octave and moves the resonance by up to half its range.
        auto& filter = filters[(size_t) f];
        const float cutoff = os.cutoffHz * std::pow (2.0f, 2.0f * expression.pressure + expression.slide);
        const float resonance = juce::jlimit (0.0f, 1.0f, os.resonance + 0.5f * expression.slide);
        filter.setCoefficients (cutoff, qFromResonance (resonance), (float) sampleRate);

        float* left  = filterBuffer.getWritePointer (0);
        float* right = filterBuffer.getWritePointer (1);
        for (int i = 0; i < n; ++i)
        {
            left[i]  = filter.process (0, left[i],  os.filterType);
            right[i] = filter.process (1, right[i], os.filterType);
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

        // Per-sample frequency multiplier: the wave's own pitch, the smoothed bend and any glide.
        float maxMul = 1.0f;
        for (int i = 0; i < n; ++i)
        {
            freqMul[(size_t) i] = std::pow (2.0, (os.pitchSemitones + bendRamp[(size_t) i] + glideRamp[(size_t) i]) / 12.0);
            maxMul = std::max (maxMul, (float) freqMul[(size_t) i]);
        }

        // Low notes stay centred so the bass keeps its weight in mono; the stereo
        // spread fades in above roughly 110 Hz.
        const float stereoWidth = juce::jlimit (0.0f, 1.0f, (float) ((baseFrequency * freqMul[0] - 110.0) / 150.0));

        const bool useTable = os.wave == Wave::Wavetable;
        const auto& table = wt::tables()[(size_t) juce::jlimit (0, wt::numTables - 1, os.table)];
        const auto frames = wt::Table::framesAt ((float) positionSmoothed[(size_t) o]);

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
                const float s = useTable ? table.read (level, frames, ph) : oscSample (os.wave, ph, inc);
                left[i]  += s * gainL;
                right[i] += s * gainR;

                ph += inc;
                if (ph >= 1.0)
                    ph -= 1.0;
            }
        }

    }

    static constexpr double minRampSamples = 64.0;    // shortest glide between bend updates, about 1.5 ms at 44.1 kHz
    static constexpr double maxRampSamples = 4800.0;  // longest glide, about 100 ms at 48 kHz

    SynthSettings settings;
    MpeExpression expression;
    juce::ADSR env;

    double bendSmoothed = 0.0;                                // bend in use now, semitones
    double bendFrom = 0.0, bendTarget = 0.0;                  // the current ramp's start and end
    double rampPos = 0.0, rampLength = 1.0;                   // position and length of the ramp, samples
    double samplesSinceBendChange = 0.0;
    std::array<double, numOscs> positionSmoothed {};          // wavetable Position in use, 0..1
    bool positionReady = false;
    double glideSemitones = 0.0;                              // pitch still to slide from the previous note
    double glideDecay = 1.0;                                  // per-sample factor for that slide
    std::array<double, maxChunkSize> glideRamp {};            // glide offset per sample
    std::array<double, maxChunkSize> bendRamp {};             // smoothed bend per sample
    std::array<double, maxChunkSize> freqMul {};              // frequency multiplier per sample

    std::array<juce::AudioBuffer<float>, numOscs> oscBuffers;
    juce::AudioBuffer<float> mixBuffer;
    juce::AudioBuffer<float> filterBuffer;   // the waves routed to one filter, before it

    std::array<std::array<double, maxUnison>, numOscs> phase {};
    std::array<StateVariableFilter, numOscs> filters {};

    double sampleRate = 44100.0;
    double baseFrequency = 440.0;
    float vel = 0.0f;
    int note = -1;
    int midiChannel = 0;         // 0-based
    bool held = false;
    uint64_t startStamp = 0;
};
}
