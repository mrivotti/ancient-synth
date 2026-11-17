#pragma once

#include <JuceHeader.h>
#include <array>
#include <cmath>
#include <vector>

namespace ancient
{
// A stereo delay with feedback. The feedback passes through a one-pole low pass, so the
// repeats get darker as they fade. Mix blends the delayed signal with the dry one.
class StereoDelay
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        size = (int) (2.1 * sr);  // room for the longest delay time, 2 seconds
        clear();
    }

    // Empties the delay line, so nothing old comes back when the effect is turned on again.
    void clear()
    {
        for (auto& ch : channels)
        {
            ch.buffer.assign ((size_t) size, 0.0f);
            ch.write = 0;
            ch.lowpass = 0.0f;
        }
        smoothedDelay = -1.0;  // the next block starts at its time instead of gliding from the old one
    }

    void process (float* left, float* right, int numSamples, float mix, float timeMs, float feedback, float tone)
    {
        if (size == 0)
            return;

        const double targetDelay = juce::jlimit (1.0, (double) size - 2.0, timeMs * 0.001 * sampleRate);
        if (smoothedDelay < 0.0)
            smoothedDelay = targetDelay;

        // The time glides over about 60 ms, so turning the knob bends the repeats' pitch smoothly
        // instead of jumping the read position and clicking.
        const double glide = 1.0 - std::exp (-1.0 / (0.06 * sampleRate));
        const float damping = 0.15f + 0.85f * juce::jlimit (0.0f, 1.0f, tone);  // lower tone darkens the repeats
        float* data[2] { left, right };

        for (int i = 0; i < numSamples; ++i)
        {
            smoothedDelay += (targetDelay - smoothedDelay) * glide;
            const double delaySamples = smoothedDelay;

            for (int c = 0; c < 2; ++c)
            {
                auto& ch = channels[c];
                const float in = data[c][i];

                // The delayed sample, read between the two nearest stored samples.
                double readPos = (double) ch.write - delaySamples;
                if (readPos < 0.0)
                    readPos += size;
                const int i0 = (int) readPos;
                const int i1 = (i0 + 1) % size;
                const float frac = (float) (readPos - (double) i0);
                const float wet = ch.buffer[(size_t) i0] + (ch.buffer[(size_t) i1] - ch.buffer[(size_t) i0]) * frac;

                ch.lowpass += damping * (wet - ch.lowpass);
                ch.buffer[(size_t) ch.write] = in + ch.lowpass * feedback;
                ch.write = (ch.write + 1) % size;

                data[c][i] = in * (1.0f - mix) + wet * mix;
            }
        }
    }

private:
    struct Channel
    {
        std::vector<float> buffer;
        int write = 0;
        float lowpass = 0.0f;
    };

    double sampleRate = 44100.0;
    int size = 0;
    double smoothedDelay = -1.0;   // the delay in use, in samples; negative until the first block
    Channel channels[2];
};

// A stereo chorus: two short delays, each swept by a slow sine. The two sweeps are a quarter
// cycle apart, so the left and right sides move differently and the sound widens.
class StereoChorus
{
public:
    void prepare (double sr)
    {
        sampleRate = sr;
        size = (int) (0.05 * sr);  // room for the longest sweep
        for (auto& ch : channels)
        {
            ch.buffer.assign ((size_t) size, 0.0f);
            ch.write = 0;
        }
        phase = 0.0;
    }

    void process (float* left, float* right, int numSamples, float mix, float rateHz, float depth)
    {
        if (size == 0)
            return;

        const double baseMs = 15.0;
        const double sweepMs = 0.5 + 5.0 * juce::jlimit (0.0f, 1.0f, depth);
        float* data[2] { left, right };

        for (int i = 0; i < numSamples; ++i)
        {
            phase += rateHz / sampleRate;
            if (phase >= 1.0)
                phase -= 1.0;

            for (int c = 0; c < 2; ++c)
            {
                auto& ch = channels[c];
                const double lfo = std::sin (2.0 * juce::MathConstants<double>::pi * (phase + 0.25 * c));
                const double delaySamples = (baseMs + sweepMs * lfo) * 0.001 * sampleRate;
                const float in = data[c][i];

                double readPos = (double) ch.write - delaySamples;
                if (readPos < 0.0)
                    readPos += size;
                const int i0 = (int) readPos;
                const int i1 = (i0 + 1) % size;
                const float frac = (float) (readPos - (double) i0);
                const float wet = ch.buffer[(size_t) i0] + (ch.buffer[(size_t) i1] - ch.buffer[(size_t) i0]) * frac;

                ch.buffer[(size_t) ch.write] = in;
                ch.write = (ch.write + 1) % size;

                data[c][i] = in * (1.0f - mix) + wet * mix;
            }
        }
    }

private:
    struct Channel
    {
        std::vector<float> buffer;
        int write = 0;
    };

    double sampleRate = 44100.0;
    int size = 0;
    double phase = 0.0;
    Channel channels[2];
};

// Drive: pushes the signal into a soft clipper, which adds warmth, then harder grit. Mix blends it
// with the dry signal. It sits before the master gain, so the Master knob sets the level and not the
// character, and the output is trimmed so louder drive doesn't just get louder.
//
// The clipper is anti-aliased: instead of tanh(x) it uses the average of tanh over the step from the
// last sample to this one (first-order antiderivative anti-aliasing), which keeps the harmonics it
// creates from folding back down as inharmonic noise. It adds no latency.
class Drive
{
public:
    void reset() noexcept { previous[0] = previous[1] = 0.0; }

    void process (float* left, float* right, int numSamples, float mix, float amount) noexcept
    {
        const double gain = 0.5 * (1.0 + 9.0 * (double) juce::jlimit (0.0f, 1.0f, amount));  // 0.5 is the reference level of the voices
        const double trim = 2.0 * 0.8;
        float* data[2] { left, right };

        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < numSamples; ++i)
            {
                const float in = data[c][i];
                const double x = (double) in * gain;
                const double shaped = clip (x, previous[c]) * trim;
                previous[c] = x;
                data[c][i] = in * (1.0f - mix) + (float) shaped * mix;
            }
    }

    // tanh averaged between the last input and this one. With F = ln(cosh), that is (F(x) - F(x1)) / (x - x1).
    static double clip (double x, double x1) noexcept
    {
        const double dx = x - x1;
        if (std::abs (dx) < 1.0e-5)
            return std::tanh (0.5 * (x + x1));
        return (logCosh (x) - logCosh (x1)) / dx;
    }

    static double logCosh (double x) noexcept
    {
        const double a = std::abs (x);
        return a + std::log1p (std::exp (-2.0 * a)) - 0.6931471805599453;
    }

private:
    double previous[2] {};
};

// A stereo reverb: a feedback delay network of eight delay lines, mixed through a Householder
// matrix so the echoes spread evenly and build into a dense, smooth tail. Each line is slowly
// modulated, which breaks up the metallic ringing a fixed network has, and darkened by a low
// pass in the loop, so the tail loses its highs first, as it does in a real room.
//
//   Size    the room: both the decay time (0.4 s to 12 s) and how long the delay lines are
//   Damping how fast the highs die away in the tail
//   Mix     wet against dry
class StereoReverb
{
public:
    static constexpr int numLines = 8;

    // The time the tail takes to fall 60 dB.
    static double decaySeconds (float size) noexcept
    {
        return 0.4 * std::pow (30.0, (double) juce::jlimit (0.0f, 1.0f, size));
    }

    void prepare (double sr)
    {
        sampleRate = sr;
        const double ratio = sr / 48000.0;

        for (int i = 0; i < numLines; ++i)
        {
            auto& line = lines[(size_t) i];
            line.base = baseDelays[i] * ratio;
            line.buffer.assign ((size_t) (line.base * maxScale + 64.0 * ratio + 8.0), 0.0f);
            line.lfoInc = lfoRates[i] / sr;
        }

        preDelay.assign ((size_t) (0.01 * sr) + 2, 0.0f);

        const int allpassLengths[2] { (int) (142 * ratio), (int) (107 * ratio) };
        for (int i = 0; i < 2; ++i)
            diffusers[i].buffer.assign ((size_t) std::max (2, allpassLengths[i]), 0.0f);

        reset();
    }

    // Empties the network, so no old tail comes back when the reverb is turned on again.
    void reset()
    {
        for (auto& line : lines)
        {
            std::fill (line.buffer.begin(), line.buffer.end(), 0.0f);
            line.write = 0;
            line.lowpass = 0.0f;
            line.lfoPhase = 0.0;
        }
        std::fill (preDelay.begin(), preDelay.end(), 0.0f);
        preWrite = 0;
        for (auto& d : diffusers)
        {
            std::fill (d.buffer.begin(), d.buffer.end(), 0.0f);
            d.write = 0;
        }
        scale = -1.0;
    }

    void process (float* left, float* right, int numSamples, float mix, float size, float damping) noexcept
    {
        if (lines[0].buffer.empty())
            return;

        const double rt60 = decaySeconds (size);
        const double targetScale = 0.7 + 0.7 * (double) juce::jlimit (0.0f, 1.0f, size);
        if (scale < 0.0)
            scale = targetScale;

        // The same wet level at every size: a longer tail holds more energy, so it is turned down.
        const float wetGain = (float) (mix * wetReference / std::sqrt (rt60 + 0.5));
        const float dryGain = 1.0f - 0.5f * mix;

        // Damping sets the low pass in the loop, from 14 kHz (none) down to 1.2 kHz.
        const double cutoff = 14000.0 * std::pow (1200.0 / 14000.0, (double) juce::jlimit (0.0f, 1.0f, damping));
        const float dampCoeff = (float) (1.0 - std::exp (-2.0 * juce::MathConstants<double>::pi * cutoff / sampleRate));

        // Each line decays by the same amount per second: its gain follows from its length.
        float gains[numLines];
        for (int i = 0; i < numLines; ++i)
            gains[i] = (float) std::pow (10.0, -3.0 * (lines[(size_t) i].base * targetScale / sampleRate) / rt60);

        const double glide = 1.0 - std::exp (-1.0 / (0.1 * sampleRate));
        const double depth = 6.0 * sampleRate / 48000.0;
        const int preSize = (int) preDelay.size();
        const int preDelaySamples = std::min (preSize - 1, (int) (0.008 * sampleRate));

        for (int s = 0; s < numSamples; ++s)
        {
            scale += (targetScale - scale) * glide;

            const float dryL = left[s], dryR = right[s];

            // Input: the two channels summed, a short pre-delay, then two allpass filters to smear it.
            preDelay[(size_t) preWrite] = 0.5f * (dryL + dryR);
            float x = preDelay[(size_t) ((preWrite - preDelaySamples + preSize) % preSize)];
            preWrite = (preWrite + 1) % preSize;
            for (auto& d : diffusers)
                x = d.process (x);

            float taps[numLines];
            float sum = 0.0f;
            for (int i = 0; i < numLines; ++i)
            {
                auto& line = lines[(size_t) i];
                const int size = (int) line.buffer.size();

                line.lfoPhase += line.lfoInc;
                if (line.lfoPhase >= 1.0)
                    line.lfoPhase -= 1.0;

                const double delay = line.base * scale + depth * std::sin (2.0 * juce::MathConstants<double>::pi * line.lfoPhase);
                double readPos = (double) line.write - delay;
                while (readPos < 0.0)
                    readPos += size;
                const int i0 = (int) readPos;
                const int i1 = (i0 + 1) % size;
                const float frac = (float) (readPos - (double) i0);
                const float v = line.buffer[(size_t) i0] + (line.buffer[(size_t) i1] - line.buffer[(size_t) i0]) * frac;

                line.lowpass += dampCoeff * (v - line.lowpass);
                taps[i] = line.lowpass * gains[i];
                sum += taps[i];
            }

            // Householder mixing: each line gets its own signal minus twice the average of all of them.
            const float spread = sum * (2.0f / (float) numLines);
            float outL = 0.0f, outR = 0.0f;
            for (int i = 0; i < numLines; ++i)
            {
                auto& line = lines[(size_t) i];
                line.buffer[(size_t) line.write] = x + taps[i] - spread;
                line.write = (line.write + 1) % (int) line.buffer.size();

                outL += signsLeft[i] * taps[i];
                outR += signsRight[i] * taps[i];
            }

            left[s]  = dryL * dryGain + outL * wetGain;
            right[s] = dryR * dryGain + outR * wetGain;
        }
    }

private:
    struct Allpass
    {
        std::vector<float> buffer;
        int write = 0;

        float process (float in) noexcept
        {
            const float delayed = buffer[(size_t) write];
            const float out = -0.6f * in + delayed;
            buffer[(size_t) write] = in + 0.6f * out;
            write = (write + 1) % (int) buffer.size();
            return out;
        }
    };

    struct Line
    {
        std::vector<float> buffer;
        double base = 0.0;
        int write = 0;
        float lowpass = 0.0f;
        double lfoPhase = 0.0, lfoInc = 0.0;
    };

    // Lengths in samples at 48 kHz, chosen so they don't share factors and the echoes don't line up.
    static constexpr double baseDelays[numLines] { 1087, 1283, 1511, 1733, 1949, 2143, 2381, 2579 };
    static constexpr double lfoRates[numLines] { 0.31, 0.43, 0.53, 0.61, 0.71, 0.79, 0.89, 0.97 };
    static constexpr float signsLeft[numLines]  { 1, 1, -1, -1, 1, 1, -1, -1 };
    static constexpr float signsRight[numLines] { 1, -1, 1, -1, -1, 1, -1, 1 };
    static constexpr double maxScale = 1.4;
    static constexpr double wetReference = 0.9;

    double sampleRate = 48000.0;
    double scale = -1.0;   // how far the delay lines are stretched, gliding toward the Size setting
    std::array<Line, numLines> lines;
    std::array<Allpass, 2> diffusers;
    std::vector<float> preDelay;
    int preWrite = 0;
};

// The last stage: a safety clipper. Below the threshold the signal passes untouched; above it the
// curve bends smoothly toward 1, so the output never goes past full scale, however many voices stack
// or however hard a resonant filter peaks.
inline void applyOutputSafety (float* left, float* right, int numSamples) noexcept
{
    constexpr float threshold = 0.8f;
    constexpr float headroom = 1.0f - threshold;
    float* data[2] { left, right };

    for (int c = 0; c < 2; ++c)
        for (int i = 0; i < numSamples; ++i)
        {
            const float x = data[c][i];
            const float a = std::abs (x);
            if (a > threshold)
            {
                const float shaped = threshold + headroom * std::tanh ((a - threshold) / headroom);
                data[c][i] = x < 0.0f ? -shaped : shaped;
            }
        }
}

// Effect presets: each sets the effect's knobs. Their values are the knob values, 0..1 or in ms.
struct ReverbPreset
{
    const char* name;
    float mix, size, damping;
};

// How the delay time is set: Free uses the Time knob, the others are note lengths at the host's tempo.
inline constexpr int numDelaySyncs = 8;
inline const char* const delaySyncNames[numDelaySyncs] {
    "Free", "1/4", "1/4 dotted", "1/8", "1/8 dotted", "1/8 triplet", "1/16", "1/16 dotted" };
inline constexpr double delaySyncBeats[numDelaySyncs] { 0.0, 1.0, 1.5, 0.5, 0.75, 1.0 / 3.0, 0.25, 0.375 };

// The delay time in ms: the knob's value when Free, otherwise the note length at `bpm` (the most the delay line holds is 2 s).
inline float delayTimeMs (int sync, float knobMs, double bpm) noexcept
{
    if (sync <= 0 || sync >= numDelaySyncs || bpm <= 0.0)
        return knobMs;
    return (float) std::min (2000.0, 60000.0 / bpm * delaySyncBeats[sync]);
}

struct DelayPreset
{
    const char* name;
    float mix, timeMs, feedback, tone;
    int sync;   // 0 Free, otherwise an index into delaySyncNames, and timeMs is not used
};

inline const ReverbPreset reverbPresets[] {
    { "Off",           0.00f, 0.50f, 0.50f },
    { "Small Room",    0.25f, 0.25f, 0.60f },
    { "Plate",         0.30f, 0.55f, 0.30f },
    { "Hall",          0.35f, 0.80f, 0.40f },
    { "Cathedral",     0.45f, 0.95f, 0.20f },
    { "Dark Chamber",  0.40f, 0.60f, 0.90f },
};

struct ChorusPreset
{
    const char* name;
    float mix, rate, depth;
};

inline const ChorusPreset chorusPresets[] {
    { "Off",              0.00f, 0.80f, 0.50f },
    { "Subtle Ensemble",  0.35f, 0.50f, 0.30f },
    { "Classic Chorus",   0.50f, 0.90f, 0.60f },
    { "Lush Wide",        0.60f, 0.40f, 0.80f },
    { "Slow Shimmer",     0.45f, 0.15f, 0.70f },
};

struct DrivePreset
{
    const char* name;
    float mix, amount;
};

inline const DrivePreset drivePresets[] {
    { "Off",              0.00f, 0.50f },
    { "Warm Tube",        0.50f, 0.25f },
    { "Crunch",           0.70f, 0.50f },
    { "Fuzz",             0.90f, 0.85f },
    { "Tape Saturation",  0.60f, 0.40f },
};

inline const DelayPreset delayPresets[] {
    { "Off",             0.00f,   350.0f, 0.00f, 0.50f, 0 },
    { "Slapback",        0.25f,   110.0f, 0.10f, 0.70f, 0 },
    { "Dotted Eighth",   0.30f,   375.0f, 0.40f, 0.60f, 4 },   // 1/8 dotted, in time with the song
    { "Tape Echo",       0.35f,   300.0f, 0.55f, 0.35f, 0 },
    { "Long Dub",        0.40f,   620.0f, 0.70f, 0.25f, 0 },
};

// The effects each synth preset uses, as indexes into the effect presets. 0 is Off. Every preset
// sets all four effects, so a preset sounds the same whatever was loaded before it. (-1 would leave an
// effect as the player set it, but no preset uses it.)
struct PresetEffects
{
    const char* preset;
    int reverb;
    int delay;
    int chorus;
    int drive;
};

inline const PresetEffects presetEffects[] {
    { "Default",           0, 0, 0, 0 },
    { "Deep Bass (Long)",  0, 0, 0, 1 },
    { "Sub Bass",          0, 0, 0, 0 },
    { "Reese Bass",        1, 0, 1, 2 },
    { "Acid Bass",         0, 2, 0, 2 },
    { "Rubber Bass",       0, 0, 0, 1 },
    { "Growl Bass",        1, 0, 0, 2 },
    { "Hollow Sub",        0, 0, 0, 0 },
    { "Pluck Bass",        0, 1, 0, 1 },
    { "Slide Bass",        0, 0, 0, 1 },
    { "Warm Pad",          2, 0, 2, 0 },
    { "Air Pad",           3, 0, 4, 0 },
    { "Dark Pad",          5, 0, 1, 1 },
    { "Glass Pad",         3, 2, 3, 0 },
    { "String Ensemble",   2, 0, 2, 0 },
    { "Breathing Pad",     3, 0, 1, 0 },
    { "Glass Drone",       4, 4, 4, 0 },
    { "Ribbon Strings",    2, 0, 1, 0 },
    { "Tempo Wobble Pad",  1, 2, 2, 0 },
    { "Tremolo Strings",   2, 3, 1, 0 },
    { "Slow Air",          4, 0, 4, 0 },
    { "Velvet Morph",      3, 3, 1, 0 },
    { "Moon Vowel",        3, 0, 3, 0 },
    { "Glass Tide",        4, 4, 4, 0 },
    { "Ghost Choir",       3, 3, 0, 4 },
    { "Saw Lead",          1, 0, 0, 1 },
    { "Supersaw Lead",     2, 0, 2, 0 },
    { "Screamer",          0, 1, 0, 2 },
    { "Legato Swell",      3, 0, 1, 0 },
    { "Laser Lead",        0, 3, 0, 3 },
    { "Wobble Lead",       1, 2, 0, 2 },
    { "Air Lead",          3, 3, 3, 0 },
    { "Flute Lead",        2, 0, 1, 0 },
    { "Sync Lead",         0, 1, 0, 2 },
    { "Expressive Lead",   2, 3, 1, 1 },
    { "Vox Lead",          2, 0, 1, 0 },
    { "Vibrato Lead",      1, 0, 0, 1 },
    { "Pressure Wah",      0, 2, 0, 2 },
    { "Sweep Lead",        0, 3, 0, 3 },
    { "Fold Shriek",       0, 3, 0, 3 },
    { "Pluck",             1, 0, 0, 1 },
    { "Bright Pluck",      0, 1, 0, 0 },
    { "Kalimba",           2, 2, 1, 0 },
    { "Marimba",           1, 0, 0, 0 },
    { "Acid Pluck",        0, 2, 0, 2 },
    { "Sitar Buzz",        1, 0, 2, 0 },
    { "Hollow Stab",       1, 1, 0, 1 },
    { "Harp Pluck",        2, 0, 1, 0 },
    { "Pizzicato",         1, 0, 0, 0 },
    { "Bend Pluck",        1, 1, 0, 1 },
    { "Soft Keys",         2, 0, 1, 0 },
    { "Glass Bell",        4, 2, 4, 0 },
    { "Organ",             2, 0, 0, 4 },
    { "Brass Stab",        1, 1, 0, 2 },
    { "Riser FX",          3, 4, 4, 0 },
    { "Sci-fi Drone",      5, 4, 4, 0 },
    { "Chiptune",          0, 1, 0, 0 },
    { "Candle Organ",      2, 0, 1, 0 },
    { "Vowel Storm",       4, 3, 0, 3 },
    { "Pulse Meltdown",    0, 3, 0, 3 },
};

// The effects for a synth preset, by its name. Null if the table doesn't list it.
inline const PresetEffects* presetEffectsFor (const char* name)
{
    for (const auto& entry : presetEffects)
        if (juce::String (entry.preset) == juce::String (name))
            return &entry;
    return nullptr;
}
}
