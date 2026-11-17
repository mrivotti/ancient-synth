// Renders every preset offline through the real processor and checks the output:
// no NaN or infinity, never past full scale, not silent, and the same sound at any host buffer size.
// Build: cmake --build build --target AncientSynthTests, then run build/AncientSynthTests_artefacts/AncientSynthTests
#include <JuceHeader.h>
#include "../Source/PluginProcessor.h"

namespace
{
struct Result
{
    std::vector<float> left, right;
};

Result render (AncientSynthProcessor& proc, int preset, int blockSize, double sampleRate, int totalSamples)
{
    proc.loadPreset (preset);
    proc.prepareToPlay (sampleRate, blockSize);

    Result out;
    out.left.reserve ((size_t) totalSamples);
    out.right.reserve ((size_t) totalSamples);

    // A chord, a note that overlaps it, and a release, all on multiples of 32 samples.
    const std::vector<std::tuple<int, bool, int>> events {
        { 0, true, 48 }, { 0, true, 55 }, { 0, true, 64 }, { 32 * 1500, true, 52 },
        { 32 * 2200, false, 48 }, { 32 * 2200, false, 55 }, { 32 * 2200, false, 64 }, { 32 * 2400, false, 52 } };

    juce::AudioBuffer<float> buffer (2, blockSize);

    for (int start = 0; start < totalSamples; start += blockSize)
    {
        const int n = std::min (blockSize, totalSamples - start);
        buffer.setSize (2, n, false, false, true);
        buffer.clear();

        juce::MidiBuffer midi;
        for (const auto& [at, on, note] : events)
            if (at >= start && at < start + n)
            {
                if (on) midi.addEvent (juce::MidiMessage::noteOn (1, note, 0.8f), at - start);
                else    midi.addEvent (juce::MidiMessage::noteOff (1, note), at - start);
            }

        proc.processBlock (buffer, midi);
        out.left.insert (out.left.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + n);
        out.right.insert (out.right.end(), buffer.getReadPointer (1), buffer.getReadPointer (1) + n);
    }

    return out;
}
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    const double sampleRate = 48000.0;
    const int total = 32 * 3000;   // 2 seconds
    int failures = 0;

    std::printf ("%-28s %8s %8s %10s\n", "preset", "peak", "rms dB", "block diff");

    for (int p = 0; p < ancient::numPresets; ++p)
    {
        AncientSynthProcessor a, b;
        const auto small = render (a, p, 64, sampleRate, total);
        const auto large = render (b, p, 512, sampleRate, total);

        double peak = 0.0, sum = 0.0, diff = 0.0;
        bool finite = true;
        for (size_t i = 0; i < small.left.size(); ++i)
        {
            for (float v : { small.left[i], small.right[i] })
            {
                finite = finite && std::isfinite (v);
                peak = std::max (peak, (double) std::abs (v));
                sum += (double) v * v;
            }
            diff = std::max (diff, (double) std::abs (small.left[i] - large.left[i]));
        }

        const double rmsDb = 20.0 * std::log10 (std::sqrt (sum / (2.0 * (double) small.left.size())) + 1.0e-9);
        const bool ok = finite && peak <= 1.0001 && rmsDb > -70.0 && diff < 0.01;
        if (! ok)
            ++failures;

        std::printf ("%-28s %8.3f %8.1f %10.5f %s\n", ancient::presetList[p].name, peak, rmsDb, diff, ok ? "" : "  <-- FAIL");
    }

    std::printf ("\n%d of %d presets failed\n", failures, ancient::numPresets);
    return failures == 0 ? 0 : 1;
}
