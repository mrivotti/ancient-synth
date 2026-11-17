#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

// Built-in wavetables. Each table is a set of single-cycle frames, generated once at
// startup from harmonic spectra (no sample files). A wave's Position moves through the
// frames, so the timbre morphs as the knob turns or an MPE controller presses harder.
//
// Each frame is stored at several band-limits ("mip levels"). Level 0 keeps every
// harmonic; each level after it keeps half as many. A voice plays the level whose
// highest harmonic stays below Nyquist at its pitch, so high notes don't alias.
//
// This header has no JUCE dependency, so it can be tested on its own.
namespace ancient::wt
{
constexpr int tableSize   = 2048;   // samples per single-cycle frame
constexpr int numFrames   = 32;     // frames per table
constexpr int numLevels   = 10;     // band-limit levels, from 1024 harmonics down to 2
constexpr int numTables   = 6;

constexpr double targetRms = 0.6;   // every frame's loudness: between a saw (0.58) and a sine (0.71)
constexpr double maxPeak   = 1.6;   // the most a frame may peak, however thin its pulse

inline constexpr const char* tableNames[numTables] { "Morph", "Vowel", "Pulse", "Organ", "Fold", "Ghost" };

// Harmonics kept at a level: k < (tableSize / 2) >> level.
inline int harmonicLimit (int level) noexcept { return (tableSize / 2) >> level; }

struct Table
{
    // data[level][frame * tableSize + sample]
    std::array<std::vector<float>, numLevels> data;

    // The mip level for a note at `freqHz`: the least band-limited level whose harmonics
    // all stay below Nyquist.
    static int levelFor (double freqHz, double sampleRate) noexcept
    {
        const double maxHarmonic = (0.5 * sampleRate) / std::max (freqHz, 1.0);
        for (int l = 0; l < numLevels; ++l)
            if ((double) harmonicLimit (l) <= maxHarmonic)
                return l;
        return numLevels - 1;
    }

    // Frame pair and blend for a position in 0..1. Compute once per block.
    struct Frames
    {
        int a = 0, b = 0;
        float mix = 0.0f;
    };

    static Frames framesAt (float position) noexcept
    {
        const float p = std::clamp (position, 0.0f, 1.0f) * (float) (numFrames - 1);
        Frames f;
        f.a = std::min ((int) p, numFrames - 1);
        f.b = std::min (f.a + 1, numFrames - 1);
        f.mix = p - (float) f.a;
        return f;
    }

    // Cubic (Catmull-Rom) interpolation between y0 and y1, with ym1 before and y2 after. A frame keeps
    // hundreds of harmonics, and the top ones change fast between samples, so a straight line between
    // two samples would smear them into noise; the cubic follows them much more closely.
    static float cubic (float ym1, float y0, float y1, float y2, float t) noexcept
    {
        const float c1 = 0.5f * (y1 - ym1);
        const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
        const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
        return ((c3 * t + c2) * t + c1) * t + y0;
    }

    // One sample at a phase in [0, 1), from the given level and frames.
    float read (int level, const Frames& f, double phase) const noexcept
    {
        const double pos = phase * tableSize;
        const int i0 = (int) pos;
        const float t = (float) (pos - (double) i0);
        constexpr int mask = tableSize - 1;
        const int sm = (i0 - 1) & mask, s0 = i0 & mask, s1 = (i0 + 1) & mask, s2 = (i0 + 2) & mask;

        const float* d = data[(size_t) level].data();
        const float* fa = d + f.a * tableSize;
        const float a = cubic (fa[sm], fa[s0], fa[s1], fa[s2], t);

        if (f.mix <= 0.0f || f.a == f.b)
            return a;

        const float* fb = d + f.b * tableSize;
        const float b = cubic (fb[sm], fb[s0], fb[s1], fb[s2], t);
        return a + (b - a) * f.mix;
    }

};

using Complex = std::complex<double>;

// Iterative radix-2 FFT, unnormalised. Forward uses e^-i, inverse e^+i. Size must be a power of two.
inline void fft (std::vector<Complex>& a, bool inverse)
{
    const std::size_t n = a.size();

    for (std::size_t i = 1, j = 0; i < n; ++i)
    {
        std::size_t bit = n >> 1;
        for (; j & bit; bit >>= 1)
            j ^= bit;
        j ^= bit;
        if (i < j)
            std::swap (a[i], a[j]);
    }

    const double pi = 3.14159265358979323846;
    for (std::size_t len = 2; len <= n; len <<= 1)
    {
        const double ang = 2.0 * pi / (double) len * (inverse ? 1.0 : -1.0);
        const Complex wl (std::cos (ang), std::sin (ang));

        for (std::size_t i = 0; i < n; i += len)
        {
            Complex w (1.0, 0.0);
            for (std::size_t j = 0; j < len / 2; ++j)
            {
                const Complex u = a[i + j];
                const Complex v = a[i + j + len / 2] * w;
                a[i + j] = u + v;
                a[i + j + len / 2] = u - v;
                w *= wl;
            }
        }
    }
}

// A frame's spectrum: c[k] is the coefficient of e^{ik·theta} for harmonic k, with
// c[N-k] = conj(c[k]). A cosine-series term a·cos(k·theta) gives c = a/2; a sine term
// b·sin(k·theta) gives c = -i·b/2.
using Spectrum = std::vector<Complex>;

inline void addSine (Spectrum& s, int k, double b) { s[(size_t) k] += Complex (0.0, -0.5 * b); }
inline void addCos  (Spectrum& s, int k, double a) { s[(size_t) k] += Complex (0.5 * a, 0.0); }

inline double lerp (double a, double b, double t) noexcept { return a + (b - a) * t; }

// Gaussian bump centred on `centre` (in harmonics), with width sigma.
inline double bump (double k, double centre, double sigma) noexcept
{
    const double d = (k - centre) / sigma;
    return std::exp (-0.5 * d * d);
}

// Fills `s` with frame `f` of table `t`. t is 0..1 across the table.
inline void buildSpectrum (int table, int f, Spectrum& s)
{
    const double t = numFrames > 1 ? (double) f / (double) (numFrames - 1) : 0.0;
    const int half = tableSize / 2;
    std::fill (s.begin(), s.end(), Complex (0.0, 0.0));

    switch (table)
    {
        case 0:  // Morph: sine -> triangle -> saw -> square, as sine-series coefficients.
        {
            const double seg = t * 3.0;
            const int i = std::min ((int) seg, 2);
            const double u = seg - (double) i;

            auto shape = [] (int kind, int k) -> double
            {
                const bool odd = (k & 1) != 0;
                switch (kind)
                {
                    case 0:  return k == 1 ? 1.0 : 0.0;                                              // sine
                    case 1:  return odd ? ((((k - 1) / 2) & 1) ? -1.0 : 1.0) / (double) (k * k) : 0.0; // triangle
                    case 2:  return (odd ? 1.0 : -1.0) / (double) k;                                 // saw
                    default: return odd ? 1.0 / (double) k : 0.0;                                    // square
                }
            };

            for (int k = 1; k < half; ++k)
                addSine (s, k, lerp (shape (i, k), shape (i + 1, k), u));
            break;
        }

        case 1:  // Vowel: formants A, E, I, O, U, morphing between them. Frequencies in harmonics of 110 Hz.
        {
            static const double centres[5][3] { { 6.4, 11.1, 23.6 },   // A
                                                { 4.8, 16.7, 22.5 },   // E
                                                { 2.5, 20.8, 27.4 },   // I
                                                { 5.2, 7.6, 21.9 },    // O
                                                { 2.7, 7.9, 20.4 } };  // U
            static const double weights[3] { 1.0, 0.5, 0.25 };

            const double seg = t * 4.0;
            const int i = std::min ((int) seg, 3);
            const double u = seg - (double) i;

            for (int k = 1; k < half; ++k)
            {
                double b = 0.0;
                for (int j = 0; j < 3; ++j)
                    b += weights[j] * bump (k, lerp (centres[i][j], centres[i + 1][j], u), 0.9);
                addSine (s, k, b);
            }
            break;
        }

        case 2:  // Pulse: duty cycle from a square down to a thin spike, as cosine-series coefficients.
        {
            const double pi = 3.14159265358979323846;
            const double duty = 0.5 * std::pow (0.06, t);
            for (int k = 1; k < half; ++k)
                addCos (s, k, 2.0 * std::sin (pi * k * duty) / (pi * k));
            break;
        }

        case 3:  // Organ: drawbar mixes (8', 4', 2 2/3', 2', 1 3/5', 1 1/3', 1') from flute to reed.
        {
            static const int drawbarHarmonic[7] { 1, 2, 3, 4, 5, 6, 8 };
            static const double stages[4][7] {
                { 1.0, 0.5, 0.0, 0.2, 0.0, 0.0, 0.0 },   // Flute
                { 1.0, 0.9, 0.7, 0.8, 0.6, 0.5, 0.4 },   // Full
                { 0.5, 0.3, 1.0, 0.4, 0.8, 0.9, 1.0 },   // Buzz
                { 0.0, 0.2, 0.3, 1.0, 0.4, 0.2, 0.6 } }; // Reed

            const double seg = t * 3.0;
            const int i = std::min ((int) seg, 2);
            const double u = seg - (double) i;

            for (int j = 0; j < 7; ++j)
                addSine (s, drawbarHarmonic[j], lerp (stages[i][j], stages[i + 1][j], u));
            break;
        }

        case 4:  // Fold: a sine driven harder into a sine wavefolder, with a little even-harmonic bias.
        {
            const double pi = 3.14159265358979323846;
            const double g = 1.6 + 6.0 * t;
            std::vector<Complex> x ((size_t) tableSize);
            for (int n = 0; n < tableSize; ++n)
            {
                const double th = 2.0 * pi * n / tableSize;
                x[(size_t) n] = std::sin (g * std::sin (th) + 0.5 * t * std::sin (2.0 * th));
            }
            fft (x, false);
            for (int k = 1; k < half; ++k)
                s[(size_t) k] = x[(size_t) k] / (double) tableSize;
            break;
        }

        case 5:  // Ghost: random phases with a formant that sweeps up through the harmonics.
        default:
        {
            // Fixed phases, the same in every frame, so the morph stays smooth.
            std::uint32_t seed = 0x9e3779b9u;
            const double centre = 2.0 + 30.0 * t;
            for (int k = 1; k < half; ++k)
            {
                seed = seed * 1664525u + 1013904223u;
                const double phase = 2.0 * 3.14159265358979323846 * ((seed >> 8) / 16777216.0);
                const double amp = std::pow ((double) k, -0.7) * (1.0 + 3.0 * bump (k, centre, 3.0));
                s[(size_t) k] = 0.5 * amp * Complex (std::cos (phase), -std::sin (phase));
            }
            break;
        }
    }
}


// Builds every table. Called once; the result is shared by the voices and the editor.
inline const std::array<Table, numTables>& tables()
{
    static const std::array<Table, numTables> built = []
    {
        std::array<Table, numTables> out;
        Spectrum spec ((size_t) tableSize);
        std::vector<Complex> time ((size_t) tableSize);

        for (int table = 0; table < numTables; ++table)
            for (int level = 0; level < numLevels; ++level)
                out[(size_t) table].data[(size_t) level].assign ((size_t) (numFrames * tableSize), 0.0f);

        for (int table = 0; table < numTables; ++table)
        {
            for (int f = 0; f < numFrames; ++f)
            {
                buildSpectrum (table, f, spec);

                // Level 0 sets this frame's gain, and the bandlimited levels keep the same scale.
                // The gain makes every frame equally loud (the same RMS), so turning Position doesn't
                // swing the volume. A thin pulse is far peakier than a sine, so the gain is capped to
                // keep its peak from running away.
                double peak = 1.0e-12, sumSquares = 0.0;
                for (int level = 0; level < numLevels; ++level)
                {
                    const int limit = harmonicLimit (level);
                    std::fill (time.begin(), time.end(), Complex (0.0, 0.0));
                    for (int k = 1; k < limit; ++k)
                    {
                        time[(size_t) k] = spec[(size_t) k];
                        time[(size_t) (tableSize - k)] = std::conj (spec[(size_t) k]);
                    }
                    fft (time, true);

                    auto& dst = out[(size_t) table].data[(size_t) level];
                    for (int n = 0; n < tableSize; ++n)
                    {
                        const double v = time[(size_t) n].real();
                        dst[(size_t) (f * tableSize + n)] = (float) v;
                        if (level == 0)
                        {
                            peak = std::max (peak, std::abs (v));
                            sumSquares += v * v;
                        }
                    }
                }

                const double rms = std::sqrt (sumSquares / (double) tableSize) + 1.0e-12;
                const double gain = std::min (targetRms / rms, maxPeak / peak);

                // The same gain at every level.
                for (int level = 0; level < numLevels; ++level)
                {
                    auto& dst = out[(size_t) table].data[(size_t) level];
                    for (int n = 0; n < tableSize; ++n)
                        dst[(size_t) (f * tableSize + n)] = (float) (dst[(size_t) (f * tableSize + n)] * gain);
                }
            }
        }
        return out;
    }();

    return built;
}
}
