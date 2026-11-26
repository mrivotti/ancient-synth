// Offline tests. They run the real processor, no host needed.
//
//   AncientSynthTests              run every check
//   AncientSynthTests --snapshot=file.png [--tab=EFFECTS] [--preset=N] [--user=Name] [--search=text] [--skin=N]   draw the editor to a PNG
//   AncientSynthTests --dump-presets=file   write every preset's parameter values to a file, to compare versions
//   AncientSynthTests --headroom   play a six-note chord at full velocity through every preset and report which reach the clipper
//   AncientSynthTests --dump-wavs=dir   render a few presets playing short phrases to WAV files, for the website and for listening
//   AncientSynthTests --loudness   print each preset's loudness, and the master that would hit the target
//                                  (add --target=-18 to set the target, in LUFS)
//
// Build: cmake --build build --target AncientSynthTests
// Run:   build/AncientSynthTests_artefacts/AncientSynthTests
#include <JuceHeader.h>
#include <array>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>
#include "../Source/PluginProcessor.h"
#include "../Source/PresetBrowser.h"

namespace
{
constexpr double sampleRate = 48000.0;

struct Event
{
    int at;
    bool on;     // note on, note off, or (when `cc` is set) a controller
    int note;    // or the controller number
    int value = 0;   // a controller's or the wheel's value; for a note on, its velocity from 1 to 127 (0 is 0.8)
    int kind = 0;    // 0 note, 1 controller, 2 pitch wheel
    int channel = 1; // the MIDI channel, 1 to 16
};

struct Audio
{
    std::vector<float> left, right;
};

void setParam (AncientSynthProcessor& proc, const juce::String& id, float value)
{
    auto* p = proc.apvts.getParameter (id);
    p->setValueNotifyingHost (p->convertTo0to1 (value));
}

Audio render (AncientSynthProcessor& proc, int blockSize, int totalSamples, const std::vector<Event>& events)
{
    proc.prepareToPlay (sampleRate, blockSize);

    Audio out;
    out.left.reserve ((size_t) totalSamples);
    out.right.reserve ((size_t) totalSamples);
    juce::AudioBuffer<float> buffer (2, blockSize);

    for (int start = 0; start < totalSamples; start += blockSize)
    {
        const int n = std::min (blockSize, totalSamples - start);
        buffer.setSize (2, n, false, false, true);
        buffer.clear();

        juce::MidiBuffer midi;
        for (const auto& e : events)
        {
            if (e.at < start || e.at >= start + n)
                continue;

            if (e.kind == 1)      midi.addEvent (juce::MidiMessage::controllerEvent (e.channel, e.note, e.value), e.at - start);
            else if (e.kind == 2) midi.addEvent (juce::MidiMessage::pitchWheel (e.channel, e.value), e.at - start);
            else if (e.on)        midi.addEvent (juce::MidiMessage::noteOn (e.channel, e.note, e.value > 0 ? (float) e.value / 127.0f : 0.8f), e.at - start);
            else                  midi.addEvent (juce::MidiMessage::noteOff (e.channel, e.note), e.at - start);
        }

        proc.processBlock (buffer, midi);
        out.left.insert (out.left.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + n);
        out.right.insert (out.right.end(), buffer.getReadPointer (1), buffer.getReadPointer (1) + n);
    }

    return out;
}

double rmsOf (const std::vector<float>& x, size_t from, size_t to)
{
    double sum = 0.0;
    for (size_t i = from; i < to; ++i)
        sum += (double) x[i] * x[i];
    return std::sqrt (sum / (double) std::max<size_t> (1, to - from));
}

// Positive-going zero crossings per second, over a range: the pitch of a sine.
double frequencyOf (const std::vector<float>& x, size_t from, size_t to)
{
    int crossings = 0;
    for (size_t i = from + 1; i < to; ++i)
        if (x[i - 1] < 0.0f && x[i] >= 0.0f)
            ++crossings;
    return (double) crossings * sampleRate / (double) (to - from);
}

//==============================================================================
// ITU-R BS.1770 K-weighting at 48 kHz, then the loudest short-term loudness over 200 ms windows, 50 ms apart (short enough that plucks aren't judged by their silence).
struct Biquad
{
    double b0, b1, b2, a1, a2, z1 = 0.0, z2 = 0.0;

    double process (double x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

std::vector<double> kWeighted (const std::vector<float>& x)
{
    Biquad shelf { 1.53512485958697, -2.69169618940638, 1.19839281085285, -1.69065929318241, 0.73248077421585 };
    Biquad highpass { 1.0, -2.0, 1.0, -1.99004745483398, 0.99007225036621 };

    std::vector<double> y (x.size());
    for (size_t i = 0; i < x.size(); ++i)
        y[i] = highpass.process (shelf.process ((double) x[i]));
    return y;
}

// The loudest momentary loudness over the sound, in LUFS.
double maxMomentaryLufs (const Audio& a)
{
    const auto l = kWeighted (a.left);
    const auto r = kWeighted (a.right);
    const size_t hop = (size_t) (0.05 * sampleRate), window = 4 * hop;

    double best = -200.0;
    for (size_t start = 0; start + window <= l.size(); start += hop)
    {
        double sum = 0.0;
        for (size_t i = start; i < start + window; ++i)
            sum += l[i] * l[i] + r[i] * r[i];
        best = std::max (best, -0.691 + 10.0 * std::log10 (sum / (double) window + 1.0e-12));
    }
    return best;
}

//==============================================================================
// What each kind of preset is played with when its loudness is measured: its usual register and
// number of notes. Held for 5 s (the slowest attack is 3 s), then released.
std::vector<Event> loudnessEvents (const juce::String& category)
{
    std::vector<int> notes { 48, 55, 64 };
    if (category == "Bass")       notes = { 36 };
    else if (category == "Lead")  notes = { 72 };
    else if (category == "Pluck") notes = { 60, 67 };

    std::vector<Event> events;
    for (int n : notes)
    {
        events.push_back ({ 0, true, n });
        events.push_back ({ 48000 * 5, false, n });
    }
    return events;
}

constexpr int loudnessSamples = 48000 * 7;

struct Measure { double lufs, peak; };

Measure measurePreset (int preset, float master)
{
    AncientSynthProcessor proc;
    proc.loadPreset (preset);
    setParam (proc, "master", master);
    const auto audio = render (proc, 512, loudnessSamples, loudnessEvents (ancient::presetList[preset].category));

    double peak = 0.0;
    for (size_t i = 0; i < audio.left.size(); ++i)
        peak = std::max ({ peak, (double) std::abs (audio.left[i]), (double) std::abs (audio.right[i]) });
    return { maxMomentaryLufs (audio), peak };
}

int runLoudness (double target)
{
    std::printf ("target %.1f LUFS (loudest 200 ms)\n\n%-24s %7s %8s %7s %7s\n", target, "preset", "master", "LUFS", "peak", "new");

    for (int p = 0; p < ancient::numPresets; ++p)
    {
        float master = ancient::presetList[p].master;
        const auto before = measurePreset (p, master);
        Measure m = before;

        // The effects don't scale with the master, so close in on the target by steps.
        for (int i = 0; i < 6; ++i)
        {
            master = juce::jlimit (0.02f, 1.0f, master * (float) std::pow (10.0, (target - m.lufs) / 20.0));
            m = measurePreset (p, master);
        }

        std::printf ("%-24s %7.2f %8.1f %7.2f -> %5.2f  %6.1f  peak %.2f%s\n", ancient::presetList[p].name,
                     ancient::presetList[p].master, before.lufs, before.peak, master, m.lufs, m.peak,
                     (master >= 0.999f || m.peak > 0.95) ? "  <-- check" : "");
        std::printf ("MASTER|%s|%.2f\n", ancient::presetList[p].name, master);
    }
    return 0;
}

//==============================================================================
int failures = 0;

void check (bool ok, const std::string& what)
{
    std::printf ("  %s  %s\n", ok ? "ok  " : "FAIL", what.c_str());
    if (! ok)
        ++failures;
}

// Every preset: finite, not past full scale, not silent, and the same at any host buffer size.
void testPresets()
{
    std::printf ("Presets\n");

    const std::vector<Event> events {
        { 0, true, 48 }, { 0, true, 55 }, { 0, true, 64 }, { 32 * 1500, true, 52 },
        { 32 * 2200, false, 48 }, { 32 * 2200, false, 55 }, { 32 * 2200, false, 64 }, { 32 * 2400, false, 52 } };

    int bad = 0;
    for (int p = 0; p < ancient::numPresets; ++p)
    {
        AncientSynthProcessor a, b;
        a.loadPreset (p);
        b.loadPreset (p);
        const auto small = render (a, 64, 32 * 3000, events);
        const auto large = render (b, 512, 32 * 3000, events);

        double peak = 0.0, diff = 0.0;
        bool finite = true;
        for (size_t i = 0; i < small.left.size(); ++i)
        {
            for (float v : { small.left[i], small.right[i] })
            {
                finite = finite && std::isfinite (v);
                peak = std::max (peak, (double) std::abs (v));
            }
            diff = std::max (diff, (double) std::abs (small.left[i] - large.left[i]));
        }

        const double rms = rmsOf (small.left, 0, small.left.size());
        const bool ok = finite && peak <= 1.0001 && rms > 1.0e-4 && diff < 0.01;
        if (! ok)
        {
            ++bad;
            std::printf ("  FAIL  %s (finite %d, peak %.3f, rms %.5f, block-size diff %.4f)\n",
                         ancient::presetList[p].name, (int) finite, peak, rms, diff);
        }
    }
    check (bad == 0, "all " + std::to_string (ancient::numPresets) + " presets finite, within full scale, audible, and the same at 64 and 512 samples");
}

// A preset sounds the same whatever was loaded before it.
void testPresetsAreDeterministic()
{
    std::printf ("Preset state\n");

    const std::vector<Event> events { { 0, true, 52 }, { 48000, false, 52 } };
    int bad = 0;

    for (int p = 0; p < ancient::numPresets; ++p)
    {
        AncientSynthProcessor fresh, dirty;
        fresh.loadPreset (p);
        for (int d : { ancient::numPresets - 1, 52, 3 })   // a few presets with effects and sources in use
            dirty.loadPreset (d);
        dirty.loadPreset (p);

        const auto a = render (fresh, 512, 96000, events);
        const auto b = render (dirty, 512, 96000, events);

        double diff = 0.0;
        for (size_t i = 0; i < a.left.size(); ++i)
            diff = std::max (diff, (double) std::abs (a.left[i] - b.left[i]));

        if (diff > 1.0e-3)
        {
            ++bad;
            std::printf ("  FAIL  %s differs by %.4f after loading other presets first\n", ancient::presetList[p].name, diff);
        }
    }
    check (bad == 0, "every preset sounds the same whatever was loaded before it");
}

// A plain sine, so pitch and level are easy to read.
void makeSine (AncientSynthProcessor& proc)
{
    proc.loadPreset (0);
    setParam (proc, "osc1_wave", 2);
    setParam (proc, "osc1_voices", 1);
    setParam (proc, "osc1_level", 0.5f);
    setParam (proc, "master", 0.5f);
    setParam (proc, "osc2_level", 0.0f);
    setParam (proc, "osc3_level", 0.0f);
    setParam (proc, "osc1_filter_on", 0);
    setParam (proc, "amp_attack", 0.001f);
    setParam (proc, "amp_sustain", 1.0f);
    setParam (proc, "amp_release", 0.05f);
    for (const char* id : { "reverb_mix", "delay_mix", "chorus_mix", "drive_mix" })
        setParam (proc, id, 0.0f);
}

// Switching an effect off empties it: turning it back on with no notes playing is silent.
void testEffectsFlush()
{
    std::printf ("Effects\n");
    const int second = 48000;

    for (const char* effect : { "delay", "reverb" })
    {
        AncientSynthProcessor proc;
        makeSine (proc);
        const juce::String name (effect);
        setParam (proc, name + "_mix", 0.5f);
        if (name == "delay")
            setParam (proc, "delay_feedback", 0.85f);
        else
        {
            setParam (proc, "reverb_size", 1.0f);      // the longest tail
            setParam (proc, "reverb_damping", 0.0f);
        }

        // A note rings into the effect, the effect is switched off, then on again with nothing playing.
        proc.prepareToPlay (sampleRate, 512);
        juce::AudioBuffer<float> buffer (2, 512);
        auto run = [&] (int blocks, bool note)
        {
            double rms = 0.0;
            for (int b = 0; b < blocks; ++b)
            {
                juce::MidiBuffer midi;
                if (b == 0 && note)
                    midi.addEvent (juce::MidiMessage::noteOn (1, 69, 0.8f), 0);
                if (b == blocks / 4 && note)
                    midi.addEvent (juce::MidiMessage::noteOff (1, 69), 0);
                buffer.clear();
                proc.processBlock (buffer, midi);
                if (b >= blocks - 8)
                    rms = std::max (rms, (double) buffer.getRMSLevel (0, 0, 512));
            }
            return rms;
        };

        run (second / 512, true);
        setParam (proc, name + "_mix", 0.0f);
        run (10, false);
        setParam (proc, name + "_mix", 0.5f);
        const double after = run (second / 512, false);
        check (after < 1.0e-4, name.toStdString() + ": nothing old comes back when it is switched on again");
    }
}

// Level of one frequency in a signal (Goertzel), as a magnitude.
double levelAt (const std::vector<float>& x, double hz)
{
    const double w = 2.0 * juce::MathConstants<double>::pi * hz / sampleRate;
    double s1 = 0.0, s2 = 0.0;
    for (float v : x)
    {
        const double s = (double) v + 2.0 * std::cos (w) * s1 - s2;
        s2 = s1;
        s1 = s;
    }
    return std::sqrt (s1 * s1 + s2 * s2 - 2.0 * std::cos (w) * s1 * s2) * 2.0 / (double) x.size();
}

void testDrive()
{
    std::printf ("Drive\n");

    // A hard-driven 7.9 kHz sine. Its 5th harmonic (39.5 kHz) folds back to 8.5 kHz, where nothing belongs.
    const int n = 48000;
    const double f = 7900.0, alias = sampleRate - 5.0 * f;
    std::vector<float> naive ((size_t) n), adaa ((size_t) n), right ((size_t) n);
    for (int i = 0; i < n; ++i)
        naive[(size_t) i] = adaa[(size_t) i] = 0.4f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * f * i / sampleRate);

    ancient::Drive drive;
    right = adaa;
    drive.process (adaa.data(), right.data(), n, 1.0f, 1.0f);
    for (auto& v : naive)
        v = (float) std::tanh (v * 5.0 * 1.0) * 1.6f;   // the same gain and trim, without the anti-aliasing

    const double aliasNaive = levelAt (naive, alias), aliasAdaa = levelAt (adaa, alias);
    const double reduction = 20.0 * std::log10 (aliasNaive / aliasAdaa);
    check (reduction > 6.0, "anti-aliased drive: the folded-back harmonic is " + std::to_string ((int) reduction) + " dB lower than plain tanh");

    // Drive is before the master gain: the Master knob scales the driven sound without changing it.
    auto driven = [&] (float master)
    {
        AncientSynthProcessor proc;
        makeSine (proc);
        setParam (proc, "osc1_level", 1.0f);
        setParam (proc, "drive_mix", 1.0f);
        setParam (proc, "drive_amount", 1.0f);
        setParam (proc, "master", master);
        return render (proc, 512, 48000, { { 0, true, 57 } });
    };
    const auto loud = driven (0.5f), quiet = driven (0.25f);
    double maxError = 0.0;
    for (size_t i = 24000; i < 48000; ++i)
        maxError = std::max (maxError, (double) std::abs (loud.left[i] * 0.5f - quiet.left[i]));
    check (maxError < 1.0e-4, "Master scales the driven sound without changing its shape (error " + std::to_string (maxError) + ")");
}

// The worst case: every voice playing a 7-voice unison stack on all three waves, with a filter and effects.
// It must render faster than real time, with room to spare.
void testSpeed()
{
    std::printf ("Speed\n");

    AncientSynthProcessor proc;
    proc.loadPreset (0);
    for (int o = 1; o <= 3; ++o)
    {
        setParam (proc, "osc" + juce::String (o) + "_voices", 7);
        setParam (proc, "osc" + juce::String (o) + "_level", 0.3f);
        setParam (proc, "osc" + juce::String (o) + "_filter_on", 1);
        setParam (proc, "osc" + juce::String (o) + "_filter_type", 0);
    }
    for (const char* id : { "reverb_mix", "delay_mix", "chorus_mix", "drive_mix" })
        setParam (proc, id, 0.3f);

    std::vector<Event> events;
    for (int i = 0; i < ancient::numVoices; ++i)
        events.push_back ({ 0, true, 40 + 3 * i });

    const int seconds = 4;
    const auto start = juce::Time::getMillisecondCounterHiRes();
    render (proc, 256, 48000 * seconds, events);
    const double elapsed = (juce::Time::getMillisecondCounterHiRes() - start) / 1000.0;
    const double load = elapsed / seconds;

    std::printf ("  %d voices x 3 waves x 7 unison: %.0f%% of one core\n", ancient::numVoices, load * 100.0);
    check (load < 0.5, "the worst case uses under 50% of a core");
}

// The triangle is band-limited: the harmonics above Nyquist that fold back are much weaker than in a plain triangle.
void testTriangle()
{
    std::printf ("Oscillators\n");

    const int n = 96000;
    for (double f : { 3517.3, 7901.3 })
    {
        std::vector<float> plain ((size_t) n), blamp ((size_t) n);
        double phase = 0.123;
        const double dt = f / sampleRate;
        for (int i = 0; i < n; ++i)
        {
            plain[(size_t) i] = (float) (2.0 * std::abs (2.0 * phase - 1.0) - 1.0);
            blamp[(size_t) i] = ancient::oscSample (ancient::Wave::Triangle, phase, dt);
            phase += dt;
            if (phase >= 1.0)
                phase -= 1.0;
        }

        // The odd harmonics above Nyquist, where they fold back to.
        double plainEnergy = 0.0, blampEnergy = 0.0;
        for (int k = 1; k < 400; k += 2)
        {
            const double h = k * f;
            if (h <= sampleRate / 2.0)
                continue;
            const double folded = std::abs (h - std::round (h / sampleRate) * sampleRate);
            plainEnergy += std::pow (levelAt (plain, folded), 2.0);
            blampEnergy += std::pow (levelAt (blamp, folded), 2.0);
        }

        const double reduction = 10.0 * std::log10 (plainEnergy / blampEnergy);
        check (reduction > 6.0, "triangle at " + std::to_string ((int) f) + " Hz: folded-back harmonics " + std::to_string ((int) reduction) + " dB lower");
    }

    // The level of the fundamental is unchanged, so loudness doesn't shift.
    std::vector<float> wave ((size_t) 48000);
    double phase = 0.0;
    for (auto& v : wave)
    {
        v = ancient::oscSample (ancient::Wave::Triangle, phase, 440.0 / sampleRate);
        phase += 440.0 / sampleRate;
        if (phase >= 1.0)
            phase -= 1.0;
    }
    const double expected = 8.0 / (juce::MathConstants<double>::pi * juce::MathConstants<double>::pi);
    check (std::abs (levelAt (wave, 440.0) - expected) < 0.01, "triangle fundamental keeps its level (" + std::to_string (levelAt (wave, 440.0)) + ")");
}

// Wavetables: cubic interpolation follows high harmonics, and every frame is about equally loud.
void testWavetables()
{
    std::printf ("Wavetables\n");

    // A sine at harmonic 200 in the table, read between the samples. A straight line between two
    // samples shortens it badly; the cubic stays close.
    const int k = 200;
    std::vector<float> table ((size_t) ancient::wt::tableSize);
    for (int i = 0; i < ancient::wt::tableSize; ++i)
        table[(size_t) i] = (float) std::sin (2.0 * juce::MathConstants<double>::pi * k * i / ancient::wt::tableSize);

    double linearError = 0.0, cubicError = 0.0;
    int count = 0;
    for (int i = 0; i < ancient::wt::tableSize; ++i)
        for (float t : { 0.25f, 0.5f, 0.75f })
        {
            const double exact = std::sin (2.0 * juce::MathConstants<double>::pi * k * (i + t) / ancient::wt::tableSize);
            const auto at = [&] (int j) { return table[(size_t) (j & (ancient::wt::tableSize - 1))]; };
            const float linear = at (i) + (at (i + 1) - at (i)) * t;
            const float cubic = ancient::wt::Table::cubic (at (i - 1), at (i), at (i + 1), at (i + 2), t);
            linearError += std::pow (linear - exact, 2.0);
            cubicError += std::pow (cubic - exact, 2.0);
            ++count;
        }
    const double gainDb = 10.0 * std::log10 (linearError / cubicError);
    check (gainDb > 10.0, "cubic interpolation is " + std::to_string ((int) gainDb) + " dB more accurate than linear on a high harmonic");

    // Every frame of every table has about the same RMS, unless its peak had to be capped.
    const auto& tables = ancient::wt::tables();
    double lowest = 1.0e9, highest = 0.0;
    int capped = 0;
    for (int t = 0; t < ancient::wt::numTables; ++t)
        for (int f = 0; f < ancient::wt::numFrames; ++f)
        {
            const float* d = tables[(size_t) t].data[0].data() + f * ancient::wt::tableSize;
            double sum = 0.0, peak = 0.0;
            for (int n = 0; n < ancient::wt::tableSize; ++n)
            {
                sum += (double) d[n] * d[n];
                peak = std::max (peak, (double) std::abs (d[n]));
            }
            const double rms = std::sqrt (sum / ancient::wt::tableSize);
            if (peak > ancient::wt::maxPeak - 0.01)
                ++capped;
            else
            {
                lowest = std::min (lowest, rms);
                highest = std::max (highest, rms);
            }
        }
    check (highest / lowest < 1.02, "frames match in loudness (" + std::to_string (capped) + " thin ones are peak-limited)");
}

void testReverb()
{
    std::printf ("Reverb\n");

    auto impulseResponse = [] (float size, float damping, int seconds)
    {
        ancient::StereoReverb reverb;
        reverb.prepare (sampleRate);
        const int n = (int) sampleRate * seconds;
        Audio out;
        out.left.assign ((size_t) n, 0.0f);
        out.right.assign ((size_t) n, 0.0f);
        out.left[0] = out.right[0] = 1.0f;
        for (int start = 0; start < n; start += 512)
            reverb.process (out.left.data() + start, out.right.data() + start, std::min (512, n - start), 1.0f, size, damping);
        return out;
    };

    // Stable: even with the longest decay and no damping, the tail dies away and nothing blows up.
    {
        const auto ir = impulseResponse (1.0f, 0.0f, 40);
        bool finite = true;
        double peak = 0.0;
        for (size_t i = 0; i < ir.left.size(); ++i)
        {
            finite = finite && std::isfinite (ir.left[i]) && std::isfinite (ir.right[i]);
            peak = std::max (peak, (double) std::abs (ir.left[i]));
        }
        const double late = rmsOf (ir.left, ir.left.size() - 48000, ir.left.size());
        check (finite && peak < 2.0 && late < 0.001, "stable at the longest decay: peak " + std::to_string (peak).substr (0, 4) + ", level after 40 s " + std::to_string (late).substr (0, 8));
    }

    // The tail falls 60 dB in about the time Size says it does.
    for (float size : { 0.3f, 0.6f })
    {
        const auto ir = impulseResponse (size, 0.0f, 20);
        const size_t hop = (size_t) (0.05 * sampleRate);
        std::vector<double> db;
        for (size_t i = 0; i + hop <= ir.left.size(); i += hop)
        {
            const double e = rmsOf (ir.left, i, i + hop);
            db.push_back (20.0 * std::log10 (e + 1.0e-9));
        }
        const double peak = *std::max_element (db.begin(), db.end());
        size_t t1 = 0, t2 = 0;
        for (size_t i = 0; i < db.size(); ++i)
        {
            if (t1 == 0 && db[i] < peak - 5.0) t1 = i;
            if (t2 == 0 && db[i] < peak - 35.0) { t2 = i; break; }
        }
        const double measured = 2.0 * (double) (t2 - t1) * 0.05;
        const double wanted = ancient::StereoReverb::decaySeconds (size);
        check (measured > 0.65 * wanted && measured < 1.4 * wanted,
               "size " + std::to_string (size).substr (0, 3) + ": decays 60 dB in " + std::to_string (measured).substr (0, 4) + " s, wanted " + std::to_string (wanted).substr (0, 4));
    }

    // Wide: the two channels of the tail are different.
    {
        const auto ir = impulseResponse (0.5f, 0.3f, 4);
        double ll = 0.0, rr = 0.0, lr = 0.0;
        for (size_t i = 24000; i < 96000; ++i)
        {
            ll += (double) ir.left[i] * ir.left[i];
            rr += (double) ir.right[i] * ir.right[i];
            lr += (double) ir.left[i] * ir.right[i];
        }
        const double correlation = lr / std::sqrt (ll * rr);
        check (std::abs (correlation) < 0.4, "the tail is wide: left and right correlate " + std::to_string (correlation).substr (0, 5));
    }

    // The wet level is about the same at every size, so turning Size changes the room and not the volume.
    {
        double levels[3];
        int k = 0;
        for (float size : { 0.1f, 0.5f, 0.9f })
        {
            ancient::StereoReverb reverb;
            reverb.prepare (sampleRate);
            juce::Random random (7);
            const int n = 48000 * 20;
            std::vector<float> in ((size_t) n), l ((size_t) n), r ((size_t) n);
            for (int i = 0; i < n; ++i)
                in[(size_t) i] = l[(size_t) i] = r[(size_t) i] = 0.3f * (random.nextFloat() * 2.0f - 1.0f);
            for (int start = 0; start < n; start += 512)
                reverb.process (l.data() + start, r.data() + start, std::min (512, n - start), 1.0f, size, 0.3f);
            for (int i = 0; i < n; ++i)
                l[(size_t) i] -= 0.5f * in[(size_t) i];   // remove the dry part
            levels[k++] = 20.0 * std::log10 (rmsOf (l, (size_t) n / 2, (size_t) n) / rmsOf (in, (size_t) n / 2, (size_t) n));
        }
        const double spread = std::max ({ levels[0], levels[1], levels[2] }) - std::min ({ levels[0], levels[1], levels[2] });
        std::printf ("  wet level against the input: %.1f, %.1f, %.1f dB\n", levels[0], levels[1], levels[2]);
        check (spread < 3.0, "the wet level stays within 3 dB across sizes (spread " + std::to_string (spread).substr (0, 3) + " dB)");
    }
}

void testDelaySync()
{
    std::printf ("Delay sync\n");

    check (ancient::delayTimeMs (0, 333.0f, 120.0) == 333.0f, "Free: the Time knob decides");
    check (std::abs (ancient::delayTimeMs (1, 333.0f, 120.0) - 500.0f) < 0.01f, "1/4 at 120 BPM is 500 ms");
    check (std::abs (ancient::delayTimeMs (4, 333.0f, 90.0) - 500.0f) < 0.01f, "dotted 1/8 at 90 BPM is 500 ms");
    check (std::abs (ancient::delayTimeMs (5, 333.0f, 120.0) - 500.0f / 3.0f) < 0.01f, "1/8 triplet at 120 BPM is 167 ms");
    check (ancient::delayTimeMs (2, 333.0f, 40.0) <= 2000.0f, "never longer than the delay line");

    // End to end: a short note into a delay set to 1/8 (250 ms at the default 120 BPM) echoes 250 ms later.
    AncientSynthProcessor proc;
    makeSine (proc);
    setParam (proc, "amp_release", 0.001f);
    setParam (proc, "delay_mix", 0.5f);
    setParam (proc, "delay_sync", 3);
    setParam (proc, "delay_feedback", 0.0f);
    const auto a = render (proc, 512, 48000, { { 0, true, 69 }, { 4800, false, 69 } });

    const auto window = [&] (double from, double to) { return rmsOf (a.left, (size_t) (from * 48000), (size_t) (to * 48000)); };
    const double note = window (0.02, 0.09), gap = window (0.15, 0.22), echo = window (0.27, 0.34);
    check (note > 0.01 && gap < 0.001 && echo > 0.3 * note,
           "the echo arrives 250 ms after the note (note " + std::to_string (note).substr (0, 6) + ", gap " + std::to_string (gap).substr (0, 6) + ", echo " + std::to_string (echo).substr (0, 6) + ")");
}

void testModEffectsAndPingPong()
{
    std::printf ("Flanger, phaser and ping-pong delay\n");

    const double sr = 48000.0;
    const size_t n = (size_t) (4 * sr);
    const auto sine = [&] (double freq)
    {
        std::vector<float> x (n);
        for (size_t i = 0; i < n; ++i)
            x[i] = 0.5f * (float) std::sin (2.0 * juce::MathConstants<double>::pi * freq * (double) i / sr);
        return x;
    };
    const auto finite = [] (const std::vector<float>& x, float limit)
    {
        for (float v : x)
            if (! std::isfinite (v) || std::abs (v) > limit)
                return false;
        return true;
    };

    // The chorus ignores Feedback, so it sounds as it always did.
    {
        ancient::StereoChorus a, b;
        a.prepare (sr);
        b.prepare (sr);
        auto x = sine (440.0), y = x;
        auto x2 = x, y2 = x;
        a.process (x.data(), x2.data(), (int) n, 0.5f, 0.9f, 0.6f, 0, 0.0f);
        b.process (y.data(), y2.data(), (int) n, 0.5f, 0.9f, 0.6f, 0, 0.9f);
        check (x == y && x2 == y2, "the chorus type ignores Feedback");
    }

    // The flanger and phaser stay bounded at maximum feedback, even on a loud input.
    for (int type : { 1, 2 })
    {
        ancient::StereoChorus fx;
        fx.prepare (sr);
        auto l = sine (220.0), r = l;
        for (auto& v : l) v *= 2.0f;
        for (auto& v : r) v *= 2.0f;
        fx.process (l.data(), r.data(), (int) n, 1.0f, 0.2f, 1.0f, type, 0.9f);
        check (finite (l, 6.0f) && finite (r, 6.0f), std::string (type == 1 ? "flanger" : "phaser") + " stays bounded at full feedback");
    }

    // The phaser sweeps a notch through 1 kHz, so the level of a 1 kHz sine rises and falls with the sweep.
    {
        ancient::StereoChorus fx;
        fx.prepare (sr);
        auto l = sine (1000.0), r = l;
        fx.process (l.data(), r.data(), (int) n, 1.0f, 1.0f, 0.7f, 2, 0.6f);
        double lo = 1.0e9, hi = 0.0;
        for (size_t at = (size_t) sr; at + 2400 < n; at += 2400)
        {
            const double v = rmsOf (l, at, at + 2400);
            lo = std::min (lo, v);
            hi = std::max (hi, v);
        }
        check (hi > 2.0 * lo, "the phaser's notch sweeps through the sound (level " + std::to_string (lo).substr (0, 5) + " to " + std::to_string (hi).substr (0, 5) + ")");
    }

    // The flanger is a comb: with its delay swept, a steady sine is amplitude-modulated.
    {
        ancient::StereoChorus fx;
        fx.prepare (sr);
        auto l = sine (1000.0), r = l;
        fx.process (l.data(), r.data(), (int) n, 1.0f, 1.0f, 0.7f, 1, 0.5f);
        double lo = 1.0e9, hi = 0.0;
        for (size_t at = (size_t) sr; at + 2400 < n; at += 2400)
        {
            const double v = rmsOf (l, at, at + 2400);
            lo = std::min (lo, v);
            hi = std::max (hi, v);
        }
        check (hi > 2.0 * lo, "the flanger's comb sweeps through the sound (level " + std::to_string (lo).substr (0, 5) + " to " + std::to_string (hi).substr (0, 5) + ")");
    }

    // Ping-pong: a click on the left repeats first on the left, then on the right, then on the left...
    for (int pingPong = 0; pingPong < 2; ++pingPong)
    {
        ancient::StereoDelay delay;
        delay.prepare (sr);
        std::vector<float> l (n, 0.0f), r (n, 0.0f);
        l[100] = 1.0f;
        r[100] = 1.0f;
        delay.process (l.data(), r.data(), (int) n, 1.0f, 100.0f, 0.6f, 1.0f, pingPong != 0);
        const auto at = [&] (const std::vector<float>& x, int k)
        {
            const size_t c = 100 + (size_t) (k * 0.1 * sr);
            return rmsOf (x, c - 20, c + 20);
        };
        if (pingPong)
        {
            // Both inputs are summed into the left line: left echoes at 1 and 3, right at 2 and 4.
            check (at (l, 1) > 0.05 && at (r, 1) < 1.0e-4, "ping-pong: the first repeat is on the left only");
            check (at (r, 2) > 0.05 && at (l, 2) < 1.0e-4, "ping-pong: the second repeat is on the right only");
            check (at (l, 3) > 0.05 && at (r, 3) < 1.0e-4, "ping-pong: the third repeat is back on the left");
        }
        else
            check (at (l, 1) > 0.05 && at (r, 1) > 0.05 && at (l, 2) > 0.05 && at (r, 2) > 0.05,
                   "stereo delay: both sides repeat together");
    }

    // The effects page's presets set the new settings, and every factory preset returns to Chorus and Stereo.
    {
        AncientSynthProcessor proc;
        setParam (proc, "chorus_type", 2);
        setParam (proc, "delay_mode", 1);
        proc.setCurrentProgram (1);
        check (proc.apvts.getRawParameterValue ("chorus_type")->load() == 0.0f
                   && proc.apvts.getRawParameterValue ("delay_mode")->load() == 0.0f,
               "loading a preset resets the chorus type and the delay mode");
    }
}

void testAmpEnvelope()
{
    std::printf ("Amp envelope\n");

    ancient::AmpEnvelope env;
    env.setSampleRate (sampleRate);
    juce::ADSR::Parameters params;
    params.attack = 0.01f;
    params.decay = 0.5f;
    params.sustain = 0.4f;
    params.release = 0.5f;
    env.setParameters (params);

    // The envelope's level, sample by sample, by passing a buffer of ones through it.
    auto run = [&] (int samples)
    {
        juce::AudioBuffer<float> ones (1, samples);
        for (int i = 0; i < samples; ++i)
            ones.setSample (0, i, 1.0f);
        env.applyEnvelopeToBuffer (ones, 0, samples);
        return std::vector<float> (ones.getReadPointer (0), ones.getReadPointer (0) + samples);
    };

    env.noteOn();
    const auto onset = run (48000);   // attack, decay, then sustain

    // Decay: the distance to the sustain level shrinks 40 dB in about the decay time, falling fastest at the start.
    const int attackEnd = 480;
    size_t at = 0;
    for (size_t i = (size_t) attackEnd; i < onset.size(); ++i)
        if ((onset[i] - 0.4f) < 0.01f * 0.6f)
        {
            at = i;
            break;
        }
    const double decaySeconds = (double) (at - attackEnd) / sampleRate;
    check (decaySeconds > 0.4 && decaySeconds < 0.6, "decay covers 40 dB in about its time (" + std::to_string (decaySeconds).substr (0, 5) + " s for 0.5)");
    check ((onset[attackEnd + 1000] - onset[attackEnd + 2000]) > (onset[attackEnd + 20000] - onset[attackEnd + 21000]) * 3.0f,
           "decay is curved: it falls faster at first than later");
    check (std::abs (onset.back() - 0.4f) < 1.0e-4f, "it settles on the sustain level");

    // Release: 40 dB down in about the release time, from the sustain level.
    env.noteOff();
    const auto tail = run (48000);
    size_t down = 0;
    for (size_t i = 0; i < tail.size(); ++i)
        if (tail[i] < 0.4f * 0.01f)
        {
            down = i;
            break;
        }
    const double releaseSeconds = (double) down / sampleRate;
    check (releaseSeconds > 0.4 && releaseSeconds < 0.6, "release covers 40 dB in about its time (" + std::to_string (releaseSeconds).substr (0, 5) + " s for 0.5)");
    check (! env.isActive(), "the voice frees itself once the release has died away");

    // Release is gentle at the end: no step when the voice goes idle.
    double largestStep = 0.0;
    for (size_t i = 1; i < tail.size(); ++i)
        largestStep = std::max (largestStep, (double) std::abs (tail[i] - tail[i - 1]));
    check (largestStep < 0.001, "no jump anywhere in the release (largest step " + std::to_string (largestStep).substr (0, 8) + ")");
}

// A Per note LFO starts its cycle with each note; a free one is wherever it happens to be.
void testPerNoteLfo()
{
    std::printf ("LFO\n");

    // A saw LFO at 1 Hz on the level: at the start of its cycle the level is at its lowest, so the
    // note starts silent. A note struck half a second in finds a free LFO at the middle of its cycle.
    auto startLevel = [&] (int perNote, int noteAt)
    {
        AncientSynthProcessor proc;
        makeSine (proc);
        setParam (proc, "osc1_level", 0.5f);
        setParam (proc, "master", 0.5f);
        setParam (proc, "lfo_shape", 2);        // saw
        setParam (proc, "lfo_rate", 1.0f);
        setParam (proc, "lfo_key", (float) perNote);
        setParam (proc, "mod_osc1_level", 0.5f);
        const auto a = render (proc, 512, 48000, { { noteAt, true, 69 } });
        return rmsOf (a.left, (size_t) noteAt + 200, (size_t) noteAt + 1500);
    };

    const double free = startLevel (0, 24000), perNote = startLevel (1, 24000);
    check (perNote < 0.25 * free,
           "Per note: a note struck mid-cycle still starts at the beginning of the LFO (" + std::to_string (perNote).substr (0, 6) + " against " + std::to_string (free).substr (0, 6) + " free)");

    // Two notes at different times each have their own LFO, so each starts quiet.
    AncientSynthProcessor proc;
    makeSine (proc);
    setParam (proc, "osc1_level", 0.5f);
    setParam (proc, "master", 0.5f);
    setParam (proc, "lfo_shape", 2);
    setParam (proc, "lfo_rate", 1.0f);
    setParam (proc, "lfo_key", 1);
    setParam (proc, "mod_osc1_level", 0.5f);
    const auto b = render (proc, 512, 48000, { { 0, true, 57 }, { 24000, true, 69 } });
    // The second note is at 440 Hz: measure it by its frequency's level, apart from the first (at 220 Hz).
    const double second = levelAt (std::vector<float> (b.left.begin() + 24200, b.left.begin() + 25700), 440.0);
    const double later = levelAt (std::vector<float> (b.left.begin() + 36000, b.left.begin() + 37500), 440.0);
    check (second < 0.4 * later, "the second note's own LFO starts from the beginning, quiet then louder");
}

// Random sources set to Per note: every note picks its own values.
void testPerNoteRandom()
{
    std::printf ("Random\n");

    // Two notes struck together, at 220 and 440 Hz, with a slow Random on the level. Returns how much louder the
    // 440 Hz note is than the 220 Hz one. Shared, both notes follow the same value, so the ratio is the plain one.
    auto ratio = [&] (int perNote)
    {
        AncientSynthProcessor proc;
        makeSine (proc);
        setParam (proc, "osc1_level", 0.5f);
        setParam (proc, "master", 0.5f);
        setParam (proc, "rnd1_rate", 0.05f);
        setParam (proc, "rnd1_smooth", 0.0f);
        setParam (proc, ancient::randomKeyId (0), (float) perNote);
        setParam (proc, ancient::modId ("osc1_level", ancient::randomSource (0)), 0.5f);
        const auto a = render (proc, 512, 24000, { { 0, true, 57 }, { 0, true, 69 } });
        const std::vector<float> w (a.left.begin() + 8000, a.left.begin() + 20000);
        return levelAt (w, 440.0) / levelAt (w, 220.0);
    };

    const double shared = ratio (0), own = ratio (1);
    check (std::abs (own / shared - 1.0) > 0.1,
           "Per note: two notes struck together get different values (levels " + std::to_string (own).substr (0, 5) + " against " + std::to_string (shared).substr (0, 5) + " shared)");
    check (ratio (1) == own, "and a render with Per note repeats exactly");
}

// Runs the processor's audio callback on its own thread, the way a host does, and notes what it hears.
struct AudioLoop : juce::Thread
{
    explicit AudioLoop (AncientSynthProcessor& p) : juce::Thread ("audio"), proc (p) {}

    void run() override
    {
        juce::AudioBuffer<float> buffer (2, 256);
        bool first = true;
        while (! threadShouldExit())
        {
            buffer.clear();
            juce::MidiBuffer midi;
            if (first)
            {
                midi.addEvent (juce::MidiMessage::noteOn (1, 57, 0.8f), 0);
                midi.addEvent (juce::MidiMessage::noteOn (1, 64, 0.8f), 0);
                first = false;
            }
            proc.processBlock (buffer, midi);

            float peak = 0.0f;
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < buffer.getNumSamples(); ++i)
                {
                    const float v = buffer.getSample (ch, i);
                    if (! std::isfinite (v))
                        ++nonFinite;
                    peak = std::max (peak, std::abs (v));
                }
            if (peak > 1.0001f)
                ++tooLoud;
            // A block that ends in silence while the notes still sound is the fade for a load.
            bool silentTail = true;
            for (int i = buffer.getNumSamples() - 32; i < buffer.getNumSamples(); ++i)
                silentTail = silentTail && buffer.getSample (0, i) == 0.0f && buffer.getSample (1, i) == 0.0f;
            if (silentTail)
                ++silentBlocks;
            ++blocks;
            juce::Thread::sleep (5);   // 256 samples at 48 kHz
        }
    }

    AncientSynthProcessor& proc;
    std::atomic<int> blocks { 0 }, silentBlocks { 0 }, nonFinite { 0 }, tooLoud { 0 };
};

// A preset is a few hundred parameters set one after another. With the audio thread running, it must
// not hear a half-loaded preset: the output goes silent for the change, then comes back.
void testPresetLoading()
{
    std::printf ("Preset loading\n");

    // The modulation amounts are kept out of the host's automation; the real controls are not.
    {
        AncientSynthProcessor proc;
        int hidden = 0, automatable = 0;
        for (auto* parameter : proc.getParameters())
            (parameter->isAutomatable() ? automatable : hidden)++;
        check (hidden == ancient::numSources * (int) ancient::modTargets().size(), "the " + std::to_string (hidden) + " modulation amounts are not automatable (" + std::to_string (automatable) + " controls are)");
    }

    // Loading a preset that is already loaded changes nothing, so the host isn't sent a thing.
    {
        struct Counter : juce::AudioProcessorParameter::Listener
        {
            void parameterValueChanged (int, float) override { ++changes; }
            void parameterGestureChanged (int, bool) override {}
            int changes = 0;
        } counter;

        AncientSynthProcessor proc;
        proc.loadPreset (20);
        for (auto* parameter : proc.getParameters())
            parameter->addListener (&counter);
        proc.loadPreset (20);
        const int same = counter.changes;
        proc.loadPreset (21);
        check (same == 0 && counter.changes > 0, "reloading a preset sends the host no changes (" + std::to_string (counter.changes) + " for a different one)");
        for (auto* parameter : proc.getParameters())
            parameter->removeListener (&counter);
    }

    // Under a running audio thread: no timeouts, nothing odd in the output, and a silent gap for each load.
    {
        AncientSynthProcessor proc;
        proc.loadPreset (0);
        proc.prepareToPlay (sampleRate, 256);

        AudioLoop audio (proc);
        audio.startThread();
        juce::Thread::sleep (100);

        // Two presets that hold their notes, so every silence we hear is a load's, not a decayed note.
        int held[2] { 0, 0 };
        for (int p = 0; p < ancient::numPresets; ++p)
            if (juce::String (ancient::presetList[p].name) == "Organ")
                held[1] = p;

        const int silentBefore = audio.silentBlocks.load();
        const int loads = 40;
        double slowest = 0.0;
        for (int i = 0; i < loads; ++i)
        {
            const auto start = juce::Time::getMillisecondCounterHiRes();
            proc.loadPreset (held[i % 2]);
            slowest = std::max (slowest, juce::Time::getMillisecondCounterHiRes() - start);
            juce::Thread::sleep (30);
        }
        juce::Thread::sleep (50);
        audio.stopThread (2000);

        check (proc.loadTimeouts.load() == 0, "no load waited out the audio thread (slowest load " + std::to_string ((int) slowest) + " ms)");
        check (audio.nonFinite.load() == 0 && audio.tooLoud.load() == 0, "nothing odd in the output while loading (" + std::to_string (audio.blocks.load()) + " blocks)");
        check (silentBefore == 0 && audio.silentBlocks.load() >= loads * 9 / 10,
               "the output goes quiet for each load (" + std::to_string (audio.silentBlocks.load()) + " fades for " + std::to_string (loads) + " loads, none before)");
    }

    // The loaded preset is complete: loading it while audio runs sets every parameter to what loading it quietly does.
    {
        AncientSynthProcessor quiet, busy;
        quiet.loadPreset (33);

        busy.prepareToPlay (sampleRate, 256);
        AudioLoop audio (busy);
        audio.startThread();
        juce::Thread::sleep (60);
        busy.loadPreset (33);
        audio.stopThread (2000);

        int different = 0;
        const auto& p = quiet.getParameters();
        const auto& q = busy.getParameters();
        for (int i = 0; i < p.size(); ++i)
            if (std::abs (p[i]->getValue() - q[i]->getValue()) > 1.0e-6f)
                ++different;
        check (different == 0 && quiet.currentPreset.load() == busy.currentPreset.load(),
               "a preset loaded while audio runs sets every parameter (" + std::to_string (different) + " differ)");
    }
}

// The Noise wave: level, colour, stereo width, and a render that repeats.
void testNoiseWave()
{
    std::printf ("Noise wave\n");
    const int second = 48000;

    auto noiseAt = [&] (float colour, int note, int blockSize)
    {
        AncientSynthProcessor proc;
        proc.loadPreset (0);
        setParam (proc, "osc1_wave", 5);
        setParam (proc, "osc1_level", 0.5f);
        setParam (proc, "osc1_position", colour);
        setParam (proc, "osc1_filter_on", 0);
        setParam (proc, "osc2_level", 0.0f);
        setParam (proc, "osc3_level", 0.0f);
        setParam (proc, "master", 0.5f);
        setParam (proc, "amp_attack", 0.001f);
        setParam (proc, "amp_sustain", 1.0f);
        for (const char* id : { "reverb_mix", "delay_mix", "chorus_mix", "drive_mix" })
            setParam (proc, id, 0.0f);
        return render (proc, blockSize, second, { { 0, true, note } });
    };

    // Brightness: the energy in the sample-to-sample change, relative to the signal's own.
    auto brightness = [&] (const std::vector<float>& x)
    {
        double d = 0.0, e = 0.0;
        for (size_t i = 12000; i < 36000; ++i)
        {
            d += std::pow ((double) x[i] - x[i - 1], 2.0);
            e += (double) x[i] * x[i];
        }
        return std::sqrt (d / e);
    };

    const auto white = noiseAt (0.0f, 60, 512), pink = noiseAt (0.5f, 60, 512), brown = noiseAt (1.0f, 60, 512);
    const double rw = rmsOf (white.left, 12000, 36000), rp = rmsOf (pink.left, 12000, 36000), rb = rmsOf (brown.left, 12000, 36000);
    check (rw > 0.01, "noise makes sound (rms " + std::to_string (rw).substr (0, 6) + ")");
    check (brightness (white.left) > 1.5 * brightness (pink.left) && brightness (pink.left) > 1.5 * brightness (brown.left),
           "colour: white is brighter than pink, and pink brighter than brown");
    check (std::max ({ rw, rp, rb }) < 1.6 * std::min ({ rw, rp, rb }),
           "the level stays about the same across the colours (" + std::to_string (rw).substr (0, 5) + ", " + std::to_string (rp).substr (0, 5) + ", " + std::to_string (rb).substr (0, 5) + ")");

    // Left and right are different noise.
    double lr = 0.0, ll = 0.0, rr = 0.0;
    for (size_t i = 12000; i < 36000; ++i)
    {
        lr += (double) white.left[i] * white.right[i];
        ll += (double) white.left[i] * white.left[i];
        rr += (double) white.right[i] * white.right[i];
    }
    check (std::abs (lr / std::sqrt (ll * rr)) < 0.05, "the two channels are uncorrelated");

    // No pitch: the note doesn't change the sound's brightness, and a render repeats, at any block size.
    check (std::abs (brightness (noiseAt (0.0f, 36, 512).left) / brightness (white.left) - 1.0) < 0.05, "the note's pitch doesn't change the noise");
    check (noiseAt (0.3f, 60, 512).left == noiseAt (0.3f, 60, 512).left, "a render repeats exactly");
}

// Removing an assignment: a right click on a knob's chip clears it, also on the knobs a Noise wave dims.
void testRemoveAssignment()
{
    std::printf ("Removing assignments\n");

    auto clicksToClear = [&] (int wave, const char* target)
    {
        AncientSynthProcessor proc;
        proc.loadPreset (0);
        setParam (proc, "osc1_wave", (float) wave);
        const auto amountId = ancient::modId (target, 0);

        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        editor->setVisible (true);
        setParam (proc, amountId, 0.5f);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (400);   // the knobs notice the assignment on a timer

        midiLearnMenuEnabled = false;
        auto source = juce::Desktop::getInstance().getMainMouseSource();
        for (int y = 0; y < editor->getHeight(); y += 4)
            for (int x = 0; x < editor->getWidth(); x += 4)
            {
                auto* hit = editor->getComponentAt (juce::Point<int> (x, y));
                // Not the components that open a popup (the search box's copy and paste menu, the dropdowns), which would
                // block the test waiting for a click.
                if (hit == nullptr || hit == editor.get() || dynamic_cast<juce::Slider*> (hit) != nullptr
                    || dynamic_cast<juce::TextEditor*> (hit) != nullptr || dynamic_cast<juce::ComboBox*> (hit) != nullptr
                    || dynamic_cast<juce::Button*> (hit) != nullptr || dynamic_cast<juce::TreeView*> (hit) != nullptr
                    || hit->findParentComponentOfClass<juce::TextEditor>() != nullptr
                    || hit->findParentComponentOfClass<juce::TreeView>() != nullptr)
                    continue;

                const auto local = hit->getLocalPoint (editor.get(), juce::Point<int> (x, y)).toFloat();
                const juce::MouseEvent event (source, local, juce::ModifierKeys (juce::ModifierKeys::rightButtonModifier), 1.0f,
                                              0.0f, 0.0f, 0.0f, 0.0f, hit, hit, juce::Time::getCurrentTime(), local,
                                              juce::Time::getCurrentTime(), 1, false);
                hit->mouseDown (event);
                if (proc.apvts.getRawParameterValue (amountId)->load() == 0.0f)
                {
                    midiLearnMenuEnabled = true;
                    return true;
                }
            }
        midiLearnMenuEnabled = true;
        return false;
    };

    check (clicksToClear (2, "osc1_pitch"), "a right click clears an assignment on a knob of a Sine wave");
    check (clicksToClear (5, "osc1_pitch"), "and on a knob a Noise wave dims");
}

// FM: another wave bends a wave's phase, at audio rate, and adds sidebands to it.
void testFm()
{
    std::printf ("FM\n");
    const int second = 48000;

    // Wave 1 is a sine at 440 Hz, bent by wave 2: a sine an octave up (880 Hz) that is not heard (level 0).
    auto fmNote = [&] (int source, float amount, int blockSize, float modLevel = 0.0f)
    {
        AncientSynthProcessor proc;
        makeSine (proc);
        setParam (proc, "osc1_level", 0.5f);
        setParam (proc, "osc2_wave", 2);
        setParam (proc, "osc2_voices", 1);
        setParam (proc, "osc2_pitch", 12);
        setParam (proc, "osc2_level", modLevel);
        setParam (proc, "osc2_filter_on", 0);
        setParam (proc, "osc1_fm_source", (float) source);
        setParam (proc, "osc1_fm", amount);
        return render (proc, blockSize, second, { { 0, true, 69 } });
    };
    auto sideband = [&] (const Audio& a, double hz)
    {
        return levelAt (std::vector<float> (a.left.begin() + 12000, a.left.begin() + 36000), hz);
    };

    const auto plain = fmNote (0, 0.0f, 512), off = fmNote (2, 0.0f, 512), bent = fmNote (2, 0.5f, 512);
    check (plain.left == off.left, "FM at zero changes nothing");
    check (sideband (plain, 1320.0) < 0.001 && sideband (bent, 1320.0) > 0.02,
           "FM adds sidebands at the carrier plus the modulator: 1320 Hz appears (" + std::to_string (sideband (bent, 1320.0)).substr (0, 6) + ")");
    check (sideband (bent, 440.0) < 0.9 * sideband (plain, 440.0), "and the carrier itself gives some of its energy away");

    // A modulator at level 0 still bends the wave: its own level only sets what is heard.
    check (fmNote (2, 0.5f, 512, 0.0f).left != fmNote (2, 0.0f, 512, 0.0f).left, "a modulator at level 0 still modulates");
    check (sideband (fmNote (2, 0.5f, 512, 0.0f), 880.0) < 0.5 * sideband (fmNote (2, 0.5f, 512, 0.3f), 880.0),
           "and it is only heard when its level is up (880 Hz)");

    // A wave can't bend itself.
    check (fmNote (1, 0.5f, 512).left == plain.left, "a wave set to take FM from itself stays plain");


    // Aliasing: a high note (C7) at full FM. Energy that isn't on a harmonic of the note is aliasing.
    {
        auto aliasShare = [&] (float amount, int note)
        {
            AncientSynthProcessor proc;
            makeSine (proc);
            setParam (proc, "osc1_level", 0.5f);
            setParam (proc, "osc2_wave", 2);
            setParam (proc, "osc2_voices", 1);
            setParam (proc, "osc2_pitch", 0);
            setParam (proc, "osc2_level", 0.0f);
            setParam (proc, "osc2_filter_on", 0);
            setParam (proc, "osc1_fm_source", 2);
            setParam (proc, "osc1_fm", amount);
            const auto a = render (proc, 512, second, { { 0, true, note } });
            std::vector<float> w (a.left.begin() + 12000, a.left.begin() + 36000);
            const double f0 = 440.0 * std::pow (2.0, (note - 69) / 12.0);
            double total = 0.0, harmonic = 0.0;
            for (float v : w) total += (double) v * v;
            total /= (double) w.size();
            for (int h = 1; h * f0 < 23900.0; ++h)
                harmonic += 0.5 * std::pow (levelAt (w, h * f0), 2.0);
            return std::max (0.0, total - harmonic) / total;
        };
        check (aliasShare (1.0f, 84) < 0.01 && aliasShare (1.0f, 60) < 0.01,
               "full FM doesn't alias up to C6 (" + std::to_string (100.0 * aliasShare (1.0f, 84)).substr (0, 4) + "% off the harmonics; at C7 " + std::to_string (100.0 * aliasShare (1.0f, 96)).substr (0, 4) + "%)");
    }

    // The presets that use FM really do: with the source turned off, the sound changes.
    for (const char* name : { "FM Bass", "FM Bell", "Tine Keys" })
    {
        auto play = [&] (bool fmOn)
        {
            AncientSynthProcessor proc;
            for (int p = 0; p < ancient::numPresets; ++p)
                if (juce::String (ancient::presetList[p].name) == name)
                    proc.loadPreset (p);
            if (! fmOn)
                setParam (proc, "osc1_fm_source", 0);
            return render (proc, 512, second, { { 0, true, 57 } });
        };
        const auto with = play (true), without = play (false);
        double diff = 0.0, energy = 0.0;
        for (size_t i = 0; i < with.left.size(); ++i)
        {
            diff += std::pow ((double) with.left[i] - without.left[i], 2.0);
            energy += std::pow ((double) with.left[i], 2.0);
        }
        check (diff > 0.1 * energy, juce::String (name).toStdString() + " depends on its FM");
    }

    // The same at any host buffer size.
    const auto small = fmNote (2, 0.5f, 64);
    double worst = 0.0;
    for (size_t i = 0; i < small.left.size(); ++i)
        worst = std::max (worst, (double) std::abs (small.left[i] - bent.left[i]));
    check (worst < 1.0e-4, "the sound is the same at 64 and 512 samples (largest difference " + std::to_string (worst).substr (0, 8) + ")");
}

// Ring mod: a wave multiplied by another wave has the sum and the difference of their frequencies, and not the originals.
void testRingMod()
{
    std::printf ("Ring mod\n");
    const int second = 48000;

    // Wave 1 is a sine at 440 Hz. Wave 2 (not heard) is a sine at 660 Hz (+7 semitones is 1.498, near a fifth up).
    auto ringNote = [&] (int source, float amount, int blockSize, int pitch = 7)
    {
        AncientSynthProcessor proc;
        makeSine (proc);
        setParam (proc, "osc1_level", 0.5f);
        setParam (proc, "osc2_wave", 2);
        setParam (proc, "osc2_voices", 1);
        setParam (proc, "osc2_pitch", (float) pitch);
        setParam (proc, "osc2_level", 0.0f);
        setParam (proc, "osc2_filter_on", 0);
        setParam (proc, "osc1_fm_source", (float) source);
        setParam (proc, "osc1_ring", amount);
        return render (proc, blockSize, second, { { 0, true, 69 } });
    };
    auto level = [&] (const Audio& a, double hz)
    {
        return levelAt (std::vector<float> (a.left.begin() + 12000, a.left.begin() + 36000), hz);
    };

    const double mod = 440.0 * std::pow (2.0, 7.0 / 12.0);
    const auto plain = ringNote (0, 0.0f, 512), off = ringNote (2, 0.0f, 512), full = ringNote (2, 1.0f, 512);
    check (plain.left == off.left, "Ring at zero changes nothing");
    check (level (full, 440.0 + mod) > 0.05 && level (full, mod - 440.0) > 0.05,
           "at full Ring the sum and the difference appear (" + std::to_string (level (full, 440.0 + mod)).substr (0, 5) + ", " + std::to_string (level (full, mod - 440.0)).substr (0, 5) + ")");
    check (level (full, 440.0) < 0.05 * level (plain, 440.0), "and the original 440 Hz is gone");
    const auto half = ringNote (2, 0.5f, 512);
    check (level (half, 440.0) > 0.3 * level (plain, 440.0) && level (half, 440.0 + mod) > 0.02, "half Ring keeps the wave and adds the sidebands");
    check (ringNote (1, 1.0f, 512).left == plain.left, "a wave set to be ringed by itself stays plain");

    double worst = 0.0;
    const auto small = ringNote (2, 1.0f, 64);
    for (size_t i = 0; i < small.left.size(); ++i)
        worst = std::max (worst, (double) std::abs (small.left[i] - full.left[i]));
    check (worst < 1.0e-4, "the sound is the same at 64 and 512 samples");

    // The presets that use Ring depend on it.
    for (const char* name : { "Clang Bell", "Metal Lead" })
    {
        auto play = [&] (bool on)
        {
            AncientSynthProcessor proc;
            for (int p = 0; p < ancient::numPresets; ++p)
                if (juce::String (ancient::presetList[p].name) == name)
                    proc.loadPreset (p);
            if (! on)
                setParam (proc, "osc1_ring", 0.0f);
            return render (proc, 512, second, { { 0, true, 57 } });
        };
        const auto with = play (true), without = play (false);
        double diff = 0.0, energy = 0.0;
        for (size_t i = 0; i < with.left.size(); ++i)
        {
            diff += std::pow ((double) with.left[i] - without.left[i], 2.0);
            energy += std::pow ((double) with.left[i], 2.0);
        }
        check (diff > 0.1 * energy, juce::String (name).toStdString() + " depends on its Ring");
    }
}

// Filter gain compensation: a high resonance is scaled back, a low one isn't touched.
void testResonanceMakeup()
{
    std::printf ("Resonance makeup\n");

    check (ancient::resonanceMakeup (ancient::qFromResonance (0.3f)) == 1.0f, "a resonance of 0.3 is left alone");
    check (std::abs (ancient::resonanceMakeup (ancient::qFromResonance (1.0f)) - 0.7071f) < 0.001f, "at the top the filter is 3 dB quieter");
    check (ancient::resonanceMakeup (ancient::qFromResonance (0.75f)) < ancient::resonanceMakeup (ancient::qFromResonance (0.6f)), "and it grows smoothly with the resonance");
}

void testFilter()
{
    std::printf ("Filter\n");
    const int second = 48000;

    // How much a sine at `hz` comes through a low pass at 500 Hz, in dB: one stage, or two in a row.
    auto gainAt = [&] (double hz, bool two)
    {
        ancient::StateVariableFilter first, next;
        first.setCoefficients (500.0f, 0.7071f, (float) sampleRate);
        next.setCoefficients (500.0f, 0.7071f, (float) sampleRate);
        double in = 0.0, out = 0.0;
        for (int i = 0; i < second; ++i)
        {
            float x = (float) std::sin (2.0 * juce::MathConstants<double>::pi * hz * i / sampleRate);
            float y = first.process (0, x, ancient::FilterType::LowPass);
            if (two)
                y = next.process (0, y, ancient::FilterType::LowPass);
            if (i > second / 2)
            {
                in += (double) x * x;
                out += (double) y * y;
            }
        }
        return 10.0 * std::log10 (out / in);
    };
    const double one = gainAt (4000.0, false), two = gainAt (4000.0, true);
    check (std::abs (two - 2.0 * one) < 3.0 && one < -30.0, "two stages are twice as steep: " + std::to_string ((int) one) + " dB at 3 octaves up becomes " + std::to_string ((int) two) + " dB");

    // Through the synth: a saw at 220 Hz, low pass at 800 Hz. The 24 dB slope cuts the highs far more.
    auto sawHigh = [&] (int steep)
    {
        AncientSynthProcessor proc;
        proc.loadPreset (0);
        setParam (proc, "osc1_wave", 0);
        setParam (proc, "osc1_voices", 1);
        setParam (proc, "osc1_level", 0.5f);
        setParam (proc, "osc2_level", 0.0f);
        setParam (proc, "osc3_level", 0.0f);
        setParam (proc, "osc1_cutoff", 800.0f);
        setParam (proc, "osc1_resonance", 0.1f);
        setParam (proc, "osc1_slope", (float) steep);
        setParam (proc, "master", 0.5f);
        setParam (proc, "amp_attack", 0.001f);
        const auto a = render (proc, 512, second, { { 0, true, 57 } });
        const std::vector<float> tail (a.left.begin() + 24000, a.left.begin() + 40000);
        return levelAt (tail, 220.0 * 11.0);   // the 11th harmonic, about 2.4 kHz
    };
    const double high12 = sawHigh (0), high24 = sawHigh (1);
    check (high24 < 0.25 * high12, "24 dB: the 2.4 kHz of a saw is " + std::to_string ((int) (20.0 * std::log10 (high12 / high24))) + " dB lower than at 12 dB");

    // Key tracking: with it, a note two octaves above middle C opens the cutoff by two octaves, so more gets through.
    auto brightness = [&] (float track)
    {
        AncientSynthProcessor proc;
        proc.loadPreset (0);
        setParam (proc, "osc1_wave", 0);
        setParam (proc, "osc1_voices", 1);
        setParam (proc, "osc1_level", 0.5f);
        setParam (proc, "osc2_level", 0.0f);
        setParam (proc, "osc3_level", 0.0f);
        setParam (proc, "osc1_cutoff", 1000.0f);
        setParam (proc, "osc1_resonance", 0.1f);
        setParam (proc, "osc1_keytrack", track);
        setParam (proc, "master", 0.5f);
        setParam (proc, "amp_attack", 0.001f);
        const auto a = render (proc, 512, second, { { 0, true, 84 } });   // C6, 1046 Hz
        const std::vector<float> tail (a.left.begin() + 24000, a.left.begin() + 40000);
        return levelAt (tail, 3.0 * 1046.5);   // its third harmonic: a fixed cutoff of 1 kHz would cut it
    };
    const double fixedCutoff = brightness (0.0f), tracked = brightness (1.0f);
    check (tracked > 3.0 * fixedCutoff, "key tracking opens the cutoff with the note: a high note's 3rd harmonic is " + std::to_string (tracked / fixedCutoff).substr (0, 4) + " times louder");

    // And an octave up on the keyboard moves the tracked filter's response exactly one octave: the same
    // saw, an octave higher, is filtered the same way (twice the frequency, twice the cutoff).
    auto relative = [&] (int note)
    {
        AncientSynthProcessor proc;
        proc.loadPreset (0);
        setParam (proc, "osc1_wave", 0);
        setParam (proc, "osc1_voices", 1);
        setParam (proc, "osc1_level", 0.5f);
        setParam (proc, "osc2_level", 0.0f);
        setParam (proc, "osc3_level", 0.0f);
        setParam (proc, "osc1_resonance", 0.1f);
        setParam (proc, "osc1_cutoff", 1200.0f);
        setParam (proc, "osc1_keytrack", 1.0f);
        setParam (proc, "master", 0.5f);
        setParam (proc, "amp_attack", 0.001f);
        const auto a = render (proc, 512, second, { { 0, true, note } });
        return rmsOf (a.left, 24000, 40000);
    };
    const double c4 = relative (60), c5 = relative (72);
    check (std::abs (c4 - c5) / c4 < 0.08, "fully tracked, notes an octave apart are filtered alike (" + std::to_string (c4).substr (0, 6) + " and " + std::to_string (c5).substr (0, 6) + ")");

    // Drive: a clean sine through a wide open filter gains harmonics with the drive up, and none without it.
    auto thirdHarmonic = [&] (float drive)
    {
        AncientSynthProcessor proc;
        makeSine (proc);
        setParam (proc, "osc1_level", 0.5f);
        setParam (proc, "osc1_filter_on", 1);
        setParam (proc, "osc1_filter_type", 0);
        setParam (proc, "osc1_cutoff", 12000.0f);
        setParam (proc, "osc1_resonance", 0.0f);
        setParam (proc, "osc1_drive", drive);
        setParam (proc, "master", 0.5f);
        const auto a = render (proc, 512, second, { { 0, true, 57 } });
        const std::vector<float> tail (a.left.begin() + 24000, a.left.begin() + 40000);
        return 20.0 * std::log10 (levelAt (tail, 660.0) / levelAt (tail, 220.0) + 1.0e-9);
    };
    const double clean = thirdHarmonic (0.0f), driven = thirdHarmonic (1.0f);
    check (clean < -45.0 && driven > -30.0, "drive adds harmonics: the 3rd is " + std::to_string ((int) clean) + " dB without, " + std::to_string ((int) driven) + " dB with");
}

// The notes sounding after `samples`, lowest first.
std::vector<int> soundingNotes (AncientSynthProcessor& proc, int samples, const std::vector<Event>& events)
{
    render (proc, 512, samples, events);
    std::vector<int> notes;
    for (auto& f : proc.fingers)
        if (f.active.load())
            notes.push_back (f.note.load());
    std::sort (notes.begin(), notes.end());
    return notes;
}

void testVoiceModes()
{
    std::printf ("Voice modes\n");
    const int second = 48000;

    auto line = [&] (int mode, int endAt)
    {
        AncientSynthProcessor proc;
        makeSine (proc);
        setParam (proc, "voice_mode", (float) mode);
        // 60, then 64 and 67 on top of it; then they are let go from the top down.
        return soundingNotes (proc, endAt, { { 0, true, 60 }, { 4800, true, 64 }, { 9600, true, 67 },
                                             { 14400, false, 67 }, { 19200, false, 64 }, { 24000, false, 60 } });
    };

    check (line (0, 12000).size() == 3, "Poly: three notes held, three voices");
    check (line (1, 12000) == std::vector<int> { 67 }, "Mono: three notes held, one voice, the last one");
    check (line (1, 16000) == std::vector<int> { 64 }, "Mono: letting go of the top note goes back to the one before");
    check (line (1, 21000) == std::vector<int> { 60 }, "Mono: and back to the first");
    check (line (1, 26000).empty(), "Mono: nothing sounds once every key is up");

    // The pedal holds the line.
    {
        AncientSynthProcessor proc;
        makeSine (proc);
        setParam (proc, "voice_mode", 1);
        const auto a = render (proc, 512, 3 * second, { { 0, true, 69 }, { 1000, true, 64, 127, 1 }, { 2000, false, 69 }, { 2 * second, true, 64, 0, 1 } });
        check (rmsOf (a.left, second / 2, second) > 0.05 && rmsOf (a.left, 2 * second + second / 4, 3 * second) < 0.001,
               "Mono: the sustain pedal holds the note, and lifting it lets go");
    }

    // A key pressed again while the pedal is down stays held when the pedal lifts, in every mode.
    for (int mode = 0; mode < 3; ++mode)
    {
        auto pressedAgain = [&] (bool letGoAtEnd, int endAt)
        {
            AncientSynthProcessor proc;
            makeSine (proc);
            setParam (proc, "voice_mode", (float) mode);
            std::vector<Event> events { { 0, true, 64, 127, 1 }, { 1000, true, 60 }, { 2000, false, 60 },
                                        { 3000, true, 60 }, { 4000, true, 64, 0, 1 } };
            if (letGoAtEnd)
                events.push_back ({ 5000, false, 60 });
            return soundingNotes (proc, endAt, events);
        };
        const std::string name = mode == 0 ? "Poly" : mode == 1 ? "Mono" : "Legato";
        check (pressedAgain (false, 9600) == std::vector<int> { 60 }, name + ": a key pressed again under the pedal stays held when the pedal lifts");
        check (pressedAgain (true, 9600).empty(), name + ": and lets go when the key does");
    }

    // Mono starts the envelopes for every note; Legato carries on from the held one.
    auto swell = [&] (int mode, int what)
    {
        AncientSynthProcessor proc;
        makeSine (proc);
        setParam (proc, "voice_mode", (float) mode);
        setParam (proc, "amp_attack", 0.3f);
        setParam (proc, "amp_sustain", 1.0f);
        const int b = 28800;   // 0.6 s
        const auto a = render (proc, 512, 2 * second, { { 0, true, 57 }, { b, true, 69 } });
        const auto& x = a.left;
        if (what == 0)
            return rmsOf (x, (size_t) b + 480, (size_t) b + 2400) / rmsOf (x, (size_t) b - 4800, (size_t) b);
        return frequencyOf (x, (size_t) b + 24000, (size_t) b + 48000);
    };
    const double monoAfter = swell (1, 0), legatoAfter = swell (2, 0);
    check (monoAfter < 0.5 && legatoAfter > 0.9,
           "the envelope starts again in Mono (" + std::to_string (monoAfter).substr (0, 4) + " of the level) but not in Legato (" + std::to_string (legatoAfter).substr (0, 4) + ")");
    check (std::abs (swell (2, 1) - 440.0) < 8.0, "Legato: the new note plays at its own pitch (" + std::to_string (swell (2, 1)).substr (0, 5) + " Hz)");

    // Glide: the pitch slides from the old note to the new one.
    auto pitchAfter = [&] (double from, double to)
    {
        AncientSynthProcessor proc;
        makeSine (proc);
        setParam (proc, "voice_mode", 2);
        setParam (proc, "glide", 0.2f);
        setParam (proc, "amp_sustain", 1.0f);
        const int b = 28800;
        const auto a = render (proc, 512, 2 * second, { { 0, true, 57 }, { b, true, 69 } });
        return frequencyOf (a.left, (size_t) (b + from * second), (size_t) (b + to * second));
    };
    const double early = pitchAfter (0.0, 0.03), late = pitchAfter (0.4, 0.5);
    check (early > 230.0 && early < 360.0 && std::abs (late - 440.0) < 8.0,
           "Glide: the pitch starts between the notes (" + std::to_string ((int) early) + " Hz) and arrives (" + std::to_string ((int) late) + " Hz)");

    // Poly ignores Glide.
    {
        AncientSynthProcessor proc;
        makeSine (proc);
        setParam (proc, "glide", 0.5f);
        // The first note is let go before the second, so the second sounds alone.
        const auto a = render (proc, 512, second, { { 0, true, 57 }, { 9600, false, 57 }, { 12000, true, 69 } });
        check (std::abs (frequencyOf (a.left, 14400, 44000) - 440.0) < 5.0, "Poly: Glide has no effect");
    }
}

void testVelocity()
{
    std::printf ("Velocity\n");
    const int second = 48000;

    auto level = [&] (float amount, int velocity)
    {
        AncientSynthProcessor proc;
        makeSine (proc);
        setParam (proc, "vel_amp", amount);
        const auto a = render (proc, 512, second, { { 0, true, 57, velocity } });
        return rmsOf (a.left, second / 2, second);
    };
    const double soft = level (1.0f, 25), hard = level (1.0f, 127);
    check (std::abs (soft / hard - 25.0 / 127.0) < 0.02, "Velocity to Volume at 1: the volume follows velocity, as before (" + std::to_string (soft / hard).substr (0, 5) + ")");
    check (std::abs (level (0.0f, 25) / level (0.0f, 127) - 1.0) < 0.01, "at 0 every velocity is equally loud");

    auto brightness = [&] (float amount, int velocity)
    {
        AncientSynthProcessor proc;
        proc.loadPreset (0);
        setParam (proc, "osc1_wave", 0);
        setParam (proc, "osc1_voices", 1);
        setParam (proc, "osc1_level", 0.5f);
        setParam (proc, "osc2_level", 0.0f);
        setParam (proc, "osc3_level", 0.0f);
        setParam (proc, "osc1_cutoff", 1000.0f);
        setParam (proc, "osc1_resonance", 0.1f);
        setParam (proc, "vel_amp", 0.0f);
        setParam (proc, "vel_cutoff", amount);
        setParam (proc, "master", 0.5f);
        const auto a = render (proc, 512, second, { { 0, true, 57, velocity } });
        const std::vector<float> tail (a.left.begin() + 24000, a.left.begin() + 40000);
        return levelAt (tail, 220.0 * 11.0);
    };
    const double flat = brightness (0.0f, 127) / brightness (0.0f, 25);
    const double opened = brightness (1.0f, 127) / brightness (1.0f, 25);
    check (std::abs (flat - 1.0) < 0.05 && opened > 8.0,
           "Velocity to Cutoff: harder playing is " + std::to_string (opened).substr (0, 4) + " times brighter (1.0 when off)");
}

// The preset table is sound as data: names are unique, every effect index exists, and the README lists every preset.
void testPresetTable()
{
    std::printf ("Preset table\n");

    std::set<juce::String> names;
    int duplicates = 0, badEffects = 0;
    for (const auto& preset : ancient::presetList)
    {
        if (! names.insert (preset.name).second)
            ++duplicates;

        badEffects += preset.fx.reverb < 0 || preset.fx.reverb >= (int) std::size (ancient::reverbPresets)
                      || preset.fx.delay < 0 || preset.fx.delay >= (int) std::size (ancient::delayPresets)
                      || preset.fx.chorus < 0 || preset.fx.chorus >= (int) std::size (ancient::chorusPresets)
                      || preset.fx.drive < 0 || preset.fx.drive >= (int) std::size (ancient::drivePresets);
    }
    check (duplicates == 0, "every preset name is unique");
    check (badEffects == 0, "every preset's effect indexes exist");

    // The README is found from this file's own path, so this check only runs where the source tree is.
    const auto readme = juce::File (__FILE__).getParentDirectory().getParentDirectory().getChildFile ("README.md");
    if (readme.existsAsFile())
    {
        const auto text = readme.loadFileAsString();
        std::vector<std::string> missing;
        for (const auto& preset : ancient::presetList)
            if (! text.contains (juce::String (preset.name)))
                missing.push_back (preset.name);

        std::string list;
        for (const auto& m : missing)
            list += (list.empty() ? "" : ", ") + m;
        check (missing.empty(), "the README lists every preset" + (missing.empty() ? std::string() : " (missing: " + list + ")"));
    }
}

// Pitch Lock: on an MPE note, a bend inside a small zone is ignored, so a note played slightly off stays in tune.
void testPitchLock()
{
    std::printf ("Pitch Lock\n");
    const int second = 48000;

    // A note on MPE member channel 2, bent by `semitones` (the member channels' default range is 48).
    auto pitchWith = [&] (float lock, double semitones)
    {
        AncientSynthProcessor proc;
        makeSine (proc);
        setParam (proc, "mpe_mode", 1);
        setParam (proc, "pitch_lock", lock);
        setParam (proc, "amp_sustain", 1.0f);
        const int wheel = 8192 + (int) std::lround (semitones / 48.0 * 8192.0);
        const auto a = render (proc, 512, 2 * second,
                               { { 0, true, 69, 0, 0, 2 }, { 100, true, 0, wheel, 2, 2 } });
        return frequencyOf (a.left, second / 2, 2 * second - 2000);
    };

    const double a4 = 440.0;
    check (std::abs (pitchWith (0.0f, 0.3) - a4 * std::pow (2.0, 0.3 / 12.0)) < 1.5,
           "no lock: a bend of 0.3 semitones is heard (" + std::to_string (pitchWith (0.0f, 0.3)).substr (0, 5) + " Hz)");
    check (std::abs (pitchWith (1.0f, 0.3) - a4) < 1.5,
           "full lock: the same bend is inside the zone and ignored (" + std::to_string (pitchWith (1.0f, 0.3)).substr (0, 5) + " Hz)");
    check (std::abs (pitchWith (0.5f, 0.2) - a4) < 1.5,
           "half lock: its zone is a quarter of a semitone, so 0.2 is ignored");
    check (std::abs (pitchWith (1.0f, 1.5) - a4 * std::pow (2.0, 1.0 / 12.0)) < 2.0,
           "past the zone the pitch follows the bend, less the zone: 1.5 semitones plays 1.0 (" + std::to_string (pitchWith (1.0f, 1.5)).substr (0, 5) + " Hz)");
    check (std::abs (pitchWith (1.0f, -1.5) - a4 * std::pow (2.0, -1.0 / 12.0)) < 2.0, "and the same downwards");

    // Presets: the tuned instruments lock, the effects that need free pitch don't, and loading sets the value.
    auto lockOf = [&] (const char* name)
    {
        AncientSynthProcessor proc;
        for (int p = 0; p < ancient::numPresets; ++p)
            if (juce::String (ancient::presetList[p].name) == name)
                proc.loadPreset (p);
        return proc.apvts.getRawParameterValue ("pitch_lock")->load();
    };
    check (lockOf ("Electric Piano") > 0.5f && lockOf ("Marimba") > 0.5f && lockOf ("Sub Bass") > 0.5f,
           "tuned instruments (Electric Piano, Marimba, Sub Bass) load with a firm lock");
    check (lockOf ("Brass Lead") < lockOf ("Brass Section") && lockOf ("Laser Zap") == 0.0f,
           "a solo lead locks less than a section, and Laser Zap stays free");

    int unlocked = 0;
    for (const auto& preset : ancient::presetList)
        unlocked += preset.depth.lock <= 0.0f;
    check (unlocked <= 4, "only the Default patch and effects that need free pitch have no lock (" + std::to_string (unlocked) + " presets)");
}

// A new MPE note doesn't inherit the slide the previous note on its channel ended with.
void testMpeChannelReset()
{
    std::printf ("MPE channel reset\n");
    const int second = 48000;

    // Two notes on member channel 2. The first one moves Slide (CC74) up before it ends.
    auto secondNote = [&] (bool slideFirst)
    {
        AncientSynthProcessor proc;
        proc.loadPreset (1);
        setParam (proc, "mpe_mode", 1);
        setParam (proc, "mpe_slide", 1.0f);
        setParam (proc, "amp_release", 0.05f);   // so the first note is gone before the second is measured
        for (const char* id : { "reverb_mix", "delay_mix", "chorus_mix", "drive_mix" })
            setParam (proc, id, 0.0f);
        std::vector<Event> events { { 0, true, 60, 0, 0, 2 } };
        if (slideFirst)
            events.push_back ({ 100, true, 74, 127, 1, 2 });
        events.push_back ({ second / 2, false, 60, 0, 0, 2 });
        events.push_back ({ second, true, 62, 0, 0, 2 });
        const auto a = render (proc, 512, 2 * second, events);
        double sum = 0.0;
        for (int i = second + 24000; i < second + 36000; ++i)
            sum += (double) a.left[(size_t) i] * a.left[(size_t) i];
        return sum;
    };

    check (std::abs (secondNote (true) - secondNote (false)) < 1.0e-6 * secondNote (false),
           "the slide of a finished note doesn't colour the next note on its channel");
}

// The output limiter: it keeps loud chords under the ceiling without distorting them, and lets go afterwards.
void testLimiter()
{
    std::printf ("Output limiter\n");

    auto limited = [&] (std::vector<float> signal)
    {
        ancient::OutputLimiter limiter;
        limiter.prepare (sampleRate);
        std::vector<float> right = signal;
        for (size_t start = 0; start < signal.size(); start += 512)
        {
            const int n = (int) std::min<size_t> (512, signal.size() - start);
            limiter.process (signal.data() + start, right.data() + start, n);
        }
        return signal;
    };
    const int latency = (int) std::lround (0.002 * sampleRate);
    const double pi2 = 2.0 * juce::MathConstants<double>::pi;

    // Never past the ceiling, whatever comes in.
    {
        juce::Random random (3);
        std::vector<float> noise (96000);
        for (auto& v : noise)
            v = 3.0f * (random.nextFloat() * 2.0f - 1.0f);
        const auto out = limited (noise);
        float peak = 0.0f;
        for (float v : out)
            peak = std::max (peak, std::abs (v));
        check (peak <= ancient::OutputLimiter::ceiling + 1.0e-4f, "loud noise at 3x full scale never passes the ceiling (peak " + std::to_string (peak).substr (0, 5) + ")");
    }

    // Quiet signals come out untouched, just later.
    {
        std::vector<float> sine (48000);
        for (size_t i = 0; i < sine.size(); ++i)
            sine[i] = 0.5f * (float) std::sin (pi2 * 440.0 * (double) i / sampleRate);
        const auto out = limited (sine);
        double worst = 0.0;
        for (size_t i = (size_t) latency; i < sine.size(); ++i)
            worst = std::max (worst, (double) std::abs (out[i] - sine[i - (size_t) latency]));
        check (worst < 1.0e-6, "below the ceiling the signal is unchanged, " + std::to_string (latency) + " samples later");
    }

    // A sine well over the ceiling comes out as a clean sine, turned down: no harmonics, unlike a clipper.
    {
        std::vector<float> loud (96000);
        for (size_t i = 0; i < loud.size(); ++i)
            loud[i] = 1.6f * (float) std::sin (pi2 * 220.0 * (double) i / sampleRate);

        const auto out = limited (loud);
        auto clipped = loud;
        std::vector<float> clipRight = loud;
        ancient::applyOutputSafety (clipped.data(), clipRight.data(), (int) clipped.size());

        auto thirdDb = [&] (const std::vector<float>& x)
        {
            const std::vector<float> tail (x.begin() + 48000, x.begin() + 48000 + 22000);
            return 20.0 * std::log10 (levelAt (tail, 660.0) / levelAt (tail, 220.0) + 1.0e-9);
        };
        // The same sine through a plain clipper at 0.8, as the output stage used to be.
        std::vector<float> oldClip = loud;
        for (auto& v : oldClip)
        {
            const float a = std::abs (v);
            if (a > 0.8f)
                v = (v < 0.0f ? -1.0f : 1.0f) * (0.8f + 0.2f * std::tanh ((a - 0.8f) / 0.2f));
        }
        check (thirdDb (out) < thirdDb (oldClip) - 20.0,
               "a sine at 1.6x full scale: 3rd harmonic " + std::to_string ((int) thirdDb (out)) + " dB limited, " + std::to_string ((int) thirdDb (oldClip)) + " dB clipped");
    }

    // After a loud passage it lets go, so the next quiet part isn't left turned down.
    {
        std::vector<float> signal (96000);
        for (size_t i = 0; i < signal.size(); ++i)
            signal[i] = (i < 24000 ? 2.0f : 0.3f) * (float) std::sin (pi2 * 220.0 * (double) i / sampleRate);
        const auto out = limited (signal);
        const std::vector<float> tail (out.begin() + 72000, out.end() - 1000);
        const double level = levelAt (tail, 220.0);
        check (std::abs (level - 0.3) < 0.006, "it lets go afterwards: a 0.3 sine is back to " + std::to_string (level).substr (0, 5) + " within 1.0 s");
    }

    // The plugin reports the delay to the host, and a six-note chord at full velocity stays under the ceiling.
    {
        AncientSynthProcessor proc;
        proc.prepareToPlay (sampleRate, 512);
        check (proc.getLatencySamples() == latency, "the plugin reports " + std::to_string (proc.getLatencySamples()) + " samples of latency to the host");
    }

    int over = 0;
    std::string who;
    for (int p = 0; p < ancient::numPresets; ++p)
    {
        AncientSynthProcessor proc;
        proc.loadPreset (p);
        std::vector<Event> events;
        const int voicing[] { 48, 55, 60, 64, 67, 72 };
        for (int note : voicing)
        {
            events.push_back ({ 0, true, note, 127 });
            events.push_back ({ 48000 * 2, false, note });
        }
        const auto audio = render (proc, 512, 48000 * 3, events);
        float peak = 0.0f;
        for (size_t i = 0; i < audio.left.size(); ++i)
            peak = std::max ({ peak, std::abs (audio.left[i]), std::abs (audio.right[i]) });
        if (peak > ancient::OutputLimiter::ceiling + 1.0e-3f)
        {
            ++over;
            who += std::string (who.empty() ? "" : ", ") + ancient::presetList[p].name;
        }
    }
    check (over == 0, "no preset passes the ceiling with a six-note chord at full velocity" + (who.empty() ? std::string() : " (over: " + who + ")"));
}

// Saved presets: files in a folder, listed with the factory presets, loaded exactly, and findable.
void testPresetLibrary()
{
    std::printf ("Preset library\n");

    // A folder of its own, so these tests never touch the player's real presets.
    const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                            .getChildFile ("ancient-synth-test-" + juce::String::toHexString (juce::Random::getSystemRandom().nextInt()));
    folder.createDirectory();

    auto allValues = [] (AncientSynthProcessor& proc)
    {
        std::map<juce::String, float> values;
        for (auto* parameter : proc.getParameters())
            if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (parameter))
                values[p->paramID] = p->getValue();
        return values;
    };
    auto differences = [&] (AncientSynthProcessor& a, AncientSynthProcessor& b)
    {
        int n = 0;
        const auto x = allValues (a), y = allValues (b);
        for (const auto& [id, value] : x)
            if (id != "mpe_mode" && std::abs (value - y.at (id)) > 1.0e-5f)
                ++n;
        return n;
    };

    AncientSynthProcessor proc;
    proc.library.setDirectory (folder);
    check (proc.library.entries().size() == (size_t) ancient::numPresets, "an empty folder lists just the factory presets");

    // Save a sound.
    proc.loadPreset (4);
    setParam (proc, "osc1_cutoff", 1234.0f);
    setParam (proc, "master", 0.33f);
    setParam (proc, "voice_mode", 2);
    setParam (proc, "mod_osc2_pitch", 0.4f);
    juce::String error;
    check (proc.saveUserPreset ("My Sound", "Bass", error) && error.isEmpty(), "saving a sound works");
    check (proc.library.entries().size() == (size_t) ancient::numPresets + 1 && folder.getChildFile ("My Sound.ancientpreset").existsAsFile(),
           "it is a file in the folder and is listed beside the factory presets");

    const auto cur = proc.getCurrentPreset();
    check (cur.user && cur.name == "My Sound" && cur.category == "Bass", "saving makes it the current preset");

    // Load it into another copy: the same sound, whatever that one had loaded.
    {
        AncientSynthProcessor other;
        other.library.setDirectory (folder);
        other.loadPreset (50);   // something very different
        setParam (other, "mpe_mode", 0);
        const auto index = other.library.find (true, "my sound");
        check (index >= 0 && other.loadEntry (other.library.entries()[(size_t) index]), "a saved preset is found by name and loads");
        check (differences (proc, other) == 0, "every parameter is exactly as saved (" + std::to_string (differences (proc, other)) + " differ)");
        check (other.apvts.getRawParameterValue ("mpe_mode")->load() == 0.0f, "the MPE mode belongs to the controller: loading a preset leaves it");
        check (other.getCurrentPreset().user && other.getCurrentPreset().name == "My Sound", "loading makes it the current preset");
    }

    // What a file doesn't mention goes to its default, so older files keep working when parameters are added.
    {
        AncientSynthProcessor other;
        other.library.setDirectory (folder);
        other.loadPreset (60);
        juce::XmlElement sparse (ancient::userPresetTag);
        sparse.setAttribute ("name", "Sparse");
        sparse.setAttribute ("category", "Lead");
        sparse.createNewChildElement ("PARAM")->setAttribute ("id", "master");
        sparse.getChildElement (0)->setAttribute ("value", "0.2");
        juce::String why;
        other.library.writeUser (sparse, why);
        AncientSynthProcessor fresh;
        fresh.library.setDirectory (folder);
        other.loadEntry (other.library.entries()[(size_t) other.library.find (true, "Sparse")]);
        check (std::abs (other.apvts.getRawParameterValue ("master")->load() - 0.2f) < 1.0e-4f
                   && std::abs (other.apvts.getRawParameterValue ("osc1_cutoff")->load() - 900.0f) < 1.0f,
               "a parameter the file leaves out goes to its default (osc 1 cutoff " + std::to_string ((int) other.apvts.getRawParameterValue ("osc1_cutoff")->load()) + " Hz)");
    }

    // Saving again under the same name replaces it.
    setParam (proc, "master", 0.44f);
    proc.saveUserPreset ("my sound", "Pad", error);
    {
        int count = 0;
        for (const auto& e : proc.library.entries())
            count += e.user && e.name.equalsIgnoreCase ("My Sound");
        check (count == 1, "saving under the same name replaces the old one, not a second copy");
    }

    // Names: safe as file names.
    check (ancient::PresetLibrary::cleanName ("  a/b:c*d  ") == "a-b-c-d" && ancient::PresetLibrary::cleanName ("...") .isEmpty()
               && ancient::PresetLibrary::cleanName (juce::String::repeatedString ("x", 100)).length() == 64,
           "names are cleaned for the file system");
    check (! proc.saveUserPreset ("   ", "Bass", error) && error.isNotEmpty(), "an empty name is refused, with a reason");

    // Foreign and broken files are ignored, not fatal.
    folder.getChildFile ("broken.ancientpreset").replaceWithText ("this is not xml <<<");
    folder.getChildFile ("other.ancientpreset").replaceWithText ("<SomethingElse name=\"x\"/>");
    proc.library.rescan();
    check (proc.library.entries().size() == (size_t) ancient::numPresets + 2, "broken or foreign files are ignored (the list is the factory presets and the 2 saved)");

    // Rename and delete.
    {
        const auto index = proc.library.find (true, "Sparse");
        const auto entry = proc.library.entries()[(size_t) index];
        check (proc.library.rename (entry, "Renamed", error) && proc.library.find (true, "Renamed") >= 0 && proc.library.find (true, "Sparse") < 0
                   && ! folder.getChildFile ("Sparse.ancientpreset").existsAsFile(), "renaming moves the preset to its new name");
        check (! proc.library.rename (proc.library.entries()[(size_t) proc.library.find (true, "Renamed")], "my sound", error) && error.isNotEmpty(),
               "renaming onto another saved preset's name is refused");
        check (proc.library.remove (proc.library.entries()[(size_t) proc.library.find (true, "Renamed")]) && proc.library.find (true, "Renamed") < 0,
               "deleting removes the file and the entry");
    }

    // A session remembers which saved preset was loaded.
    {
        juce::MemoryBlock block;
        proc.getStateInformation (block);
        AncientSynthProcessor restored;
        restored.library.setDirectory (folder);
        restored.setStateInformation (block.getData(), (int) block.getSize());
        check (restored.getCurrentPreset().user && restored.getCurrentPreset().name.equalsIgnoreCase ("my sound"),
               "a saved session still knows which saved preset it was on");
    }

    // A folder that can't be written to is an error with a reason, not a crash.
    {
        AncientSynthProcessor other;
        const auto blocker = folder.getChildFile ("a-file");
        blocker.replaceWithText ("x");
        other.library.setDirectory (blocker);
        check (! other.saveUserPreset ("Nope", "Bass", error) && error.isNotEmpty(), "an unwritable folder is reported, not a crash");
    }

    folder.deleteRecursively();
}

// What the browser shows: search, groups in tree order, and stepping.
void testPresetBrowserModel()
{
    std::printf ("Preset browser\n");

    ancient::PresetLibrary library (juce::File {});
    auto entries = library.entries();

    auto user = [&] (const juce::String& name, const juce::String& category)
    {
        ancient::PresetEntry e;
        e.name = name;
        e.category = category;
        e.user = true;
        return e;
    };
    entries.push_back (user ("Zeta Pad", "Pad"));
    entries.push_back (user ("Alpha Bass", "Bass"));
    entries.push_back (user ("Odd One", "Weird"));

    const auto groups = ancient::PresetBrowserModel::group (entries, "");
    check (groups.front().name == "Default" && groups[1].name == "Bass" && groups.back().name == "Weird", "groups run Default, then the factory types in order, then the player's own");

    // Inside a group the factory presets come first, then the saved ones by name.
    const auto& bass = groups[1].entries;
    check (! entries[(size_t) bass.front()].user && entries[(size_t) bass.back()].user && entries[(size_t) bass.back()].name == "Alpha Bass",
           "a group lists the factory presets, then the saved ones");

    int total = 0;
    for (const auto& g : groups)
        total += (int) g.entries.size();
    check (total == (int) entries.size(), "with no search every preset is listed once");

    auto names = [&] (const juce::String& query)
    {
        juce::StringArray out;
        for (const auto& g : ancient::PresetBrowserModel::group (entries, query))
            for (int i : g.entries)
                out.add (entries[(size_t) i].name);
        return out;
    };
    check (names ("zeta").size() == 1 && names ("ZETA pad").size() == 1, "search ignores case and needs every word");
    check (names ("acid").contains ("Acid Bass") && names ("acid").contains ("Acid Pluck"), "search finds by name");
    check (names ("weird").contains ("Odd One"), "search finds by type");
    check (names ("user").size() == 3 && names ("factory").size() == (int) ancient::numPresets, "search finds saved presets by the word user, and factory ones by factory");
    check (names ("zzzz").isEmpty() && ! ancient::PresetBrowserModel::group (entries, "zzzz").size(), "a search with no match shows nothing");

    // Stepping: down through the groups in order, wrapping at the ends.
    const auto all = ancient::PresetBrowserModel::group (entries, "");
    std::vector<int> flat;
    for (const auto& g : all)
        flat.insert (flat.end(), g.entries.begin(), g.entries.end());
    check (ancient::PresetBrowserModel::step (all, flat[0], 1) == flat[1] && ancient::PresetBrowserModel::step (all, flat[1], -1) == flat[0],
           "next and previous follow the list");
    check (ancient::PresetBrowserModel::step (all, flat.back(), 1) == flat.front() && ancient::PresetBrowserModel::step (all, flat.front(), -1) == flat.back(),
           "and wrap around at the ends");
    const auto found = ancient::PresetBrowserModel::group (entries, "pad");
    check (ancient::PresetBrowserModel::step (found, flat[0], 1) == found.front().entries.front()
               && ancient::PresetBrowserModel::step (found, flat[0], -1) == found.back().entries.back(),
           "when the current preset is hidden by the search, stepping starts from an end");
    check (ancient::PresetBrowserModel::step ({}, 0, 1) == -1, "nothing to step through gives -1");
}

// The browser component itself: stepping loads presets through the processor, with and without a search.
void testPresetBrowserComponent()
{
    std::printf ("Preset browser component\n");

    const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                            .getChildFile ("ancient-synth-test-browser-" + juce::String::toHexString (juce::Random::getSystemRandom().nextInt()));
    AncientSynthProcessor proc;
    proc.library.setDirectory (folder);
    proc.loadPreset (0);

    PresetBrowser browser (proc);
    browser.setBounds (0, 0, 290, 900);

    int notified = 0;
    browser.onPresetLoaded = [&] { ++notified; };
    auto now = [&] { return proc.getCurrentPreset().name; };

    browser.step (1);
    check (now() == "Deep Bass (Long)" && notified == 1, "next goes down the tree: from Default to the first Bass preset, and tells the editor");
    browser.step (-1);
    check (now() == "Default", "previous goes back");
    browser.step (-1);
    check (now() == "Closed Hat", "and wraps round to the last preset");
    browser.step (1);
    check (now() == "Default", "and the other way");

    // A search narrows what next and previous go through.
    std::function<juce::TextEditor* (juce::Component&)> findEditor = [&] (juce::Component& parent) -> juce::TextEditor*
    {
        for (auto* child : parent.getChildren())
        {
            if (auto* box = dynamic_cast<juce::TextEditor*> (child))
                return box;
            if (auto* found = findEditor (*child))
                return found;
        }
        return nullptr;
    };
    auto* searchBox = findEditor (browser);
    check (searchBox != nullptr, "the browser has a search box");
    if (searchBox != nullptr)
    {
        searchBox->setText ("brass", true);
        browser.step (1);
        const auto first = now();
        browser.step (1);
        const auto second = now();
        browser.step (1);
        browser.step (1);
        check (first == "Brass Stab" && second == "Brass Section" && now() == "Brass Stab",
               "with a search, stepping goes through the matches only and wraps (" + first.toStdString() + ", " + second.toStdString() + ", ... " + now().toStdString() + ")");

        // Saved presets are stepped through too, after the factory ones in their group.
        proc.loadPreset (0);
        juce::String error;
        proc.loadPreset (60);
        proc.saveUserPreset ("Zed Brass", "Brass", error);
        browser.step (1);
        browser.step (1);
        browser.step (1);
        browser.step (1);
        check (now() == "Zed Brass" && proc.getCurrentPreset().user, "saved presets are stepped through after the factory ones in their type");

        searchBox->setText ("", true);
    }

    folder.deleteRecursively();
}

void testMidiLearn()
{
    std::printf ("MIDI learn\n");

    auto valueOf = [] (AncientSynthProcessor& proc, const char* id) { return proc.apvts.getRawParameterValue (id)->load(); };
    auto cc = [] (int at, int number, int value) { return Event { at, true, number, value, 1 }; };

    AncientSynthProcessor proc;
    proc.loadPreset (0);
    setParam (proc, "master", 0.5f);

    render (proc, 256, 2048, { cc (0, 74, 127) });
    check (std::abs (valueOf (proc, "master") - 0.5f) < 1.0e-4f, "an unmapped CC changes nothing");

    proc.armMidiLearn ("master");
    check (proc.getMidiLearnTarget() == "master", "learning is armed for the knob");
    render (proc, 256, 2048, { cc (0, 74, 20) });
    check (proc.getMidiLearnTarget().isEmpty() && proc.getCcFor ("master") == 74, "the first CC is tied to the knob");
    check (std::abs (valueOf (proc, "master") - 0.5f) < 1.0e-4f, "the learning message itself doesn't move the knob");

    render (proc, 256, 2048, { cc (0, 74, 127) });
    check (std::abs (valueOf (proc, "master") - 1.0f) < 1.0e-3f, "CC 74 at 127 sets the knob to its top");
    render (proc, 256, 2048, { cc (0, 74, 0) });
    check (valueOf (proc, "master") < 1.0e-3f, "CC 74 at 0 sets it to the bottom");

    // The mod wheel and the pedal are the synth's own and can't be learned.
    proc.armMidiLearn ("master");
    render (proc, 256, 2048, { cc (0, 1, 50), cc (100, 64, 127) });
    check (proc.getMidiLearnTarget() == "master" && proc.getCcFor ("master") == 74, "the mod wheel and pedal are not learned");

    // Learning another CC for the same knob replaces the first.
    render (proc, 256, 2048, { cc (0, 21, 64) });
    check (proc.getCcFor ("master") == 21, "a knob has one CC: the new one replaces the old");
    render (proc, 256, 2048, { cc (0, 74, 127) });
    check (valueOf (proc, "master") < 0.6f, "the old CC no longer moves it");

    // Saved with the session.
    juce::MemoryBlock state;
    proc.getStateInformation (state);
    AncientSynthProcessor other;
    other.setStateInformation (state.getData(), (int) state.getSize());
    check (other.getCcFor ("master") == 21, "the map comes back when the session is loaded");

    proc.forgetCc ("master");
    check (proc.getCcFor ("master") == -1, "a forgotten CC is unmapped");

    // But not in presets.
    check (proc.createPresetXml ("x", "")->toString().contains ("midiMap") == false, "the map is not part of a preset");
}

void testMacros()
{
    std::printf ("Macros\n");
    const int second = 48000;

    auto level = [&] (float macro, float amount)
    {
        AncientSynthProcessor proc;
        makeSine (proc);
        setParam (proc, ancient::modId ("master", ancient::macroSource (1)), amount);
        setParam (proc, ancient::macroId (1), macro);
        const auto a = render (proc, 512, second, { { 0, true, 57, 100 } });
        return rmsOf (a.left, second / 2, second);
    };

    const double rest = level (0.0f, 0.4f), full = level (1.0f, 0.4f), none = level (1.0f, 0.0f);
    check (full > rest * 1.2, "turning a macro up moves what it is assigned to (" + std::to_string (full / rest).substr (0, 4) + " times)");
    check (std::abs (none - rest) < rest * 0.01, "a macro with no assignment changes nothing");
    check (std::abs (level (0.5f, 0.4f) - rest) > 0.0 && level (0.5f, 0.4f) < full && level (0.5f, 0.4f) > rest, "half way is between");

    // A preset leaves the macros at rest.
    AncientSynthProcessor proc;
    setParam (proc, ancient::macroId (0), 0.7f);
    proc.loadPreset (3);
    check (proc.apvts.getRawParameterValue (ancient::macroId (0))->load() == 0.0f, "loading a preset puts the macros back to 0");

    // The knob is MIDI-learnable like any other.
    proc.armMidiLearn (ancient::macroId (2));
    render (proc, 256, 2048, { { 0, true, 21, 10, 1 } });
    render (proc, 256, 2048, { { 0, true, 21, 127, 1 } });
    check (proc.apvts.getRawParameterValue (ancient::macroId (2))->load() > 0.99f, "a macro can be driven from a hardware knob");
}

void testFilterPower()
{
    std::printf ("Filter power button\n");
    const int second = 48000;

    // A saw through a low pass at 300 Hz; with the button off it is the bright saw again.
    auto brightness = [&] (bool on)
    {
        AncientSynthProcessor proc;
        proc.loadPreset (0);
        setParam (proc, "osc1_wave", 0);
        setParam (proc, "osc1_voices", 1);
        setParam (proc, "osc1_level", 0.5f);
        setParam (proc, "osc2_level", 0.0f);
        setParam (proc, "osc3_level", 0.0f);
        setParam (proc, "osc1_filter_on", 1);
        setParam (proc, "osc1_filter_type", 0);
        setParam (proc, "osc1_cutoff", 300.0f);
        setParam (proc, "osc1_filter_on", on ? 1.0f : 0.0f);
        const auto a = render (proc, 512, second, { { 0, true, 57, 100 } });
        const std::vector<float> tail (a.left.begin() + 24000, a.left.begin() + 40000);
        return levelAt (tail, 220.0 * 11.0);
    };
    check (brightness (false) > 5.0 * brightness (true), "off, the filter lets the high harmonics through");

    // The type is kept when it is turned off; a preset with no filter has the button off.
    AncientSynthProcessor proc;
    setParam (proc, "osc1_filter_type", 2);
    setParam (proc, "osc1_filter_on", 0.0f);
    check (proc.apvts.getRawParameterValue ("osc1_filter_type")->load() == 2.0f, "turning it off keeps the type");

    int off = 0, wrong = 0;
    for (int i = 0; i < ancient::numPresets; ++i)
    {
        proc.loadPreset (i);
        for (int o = 0; o < ancient::numOscs; ++o)
        {
            const bool on = proc.apvts.getRawParameterValue (ancient::oscId (o, "filter_on"))->load() > 0.5f;
            const int type = juce::roundToInt (proc.apvts.getRawParameterValue (ancient::oscId (o, "filter_type"))->load());
            off += on ? 0 : 1;
            wrong += (on == (ancient::presetList[i].osc[o].filter != 0) && (! on || type + 1 == ancient::presetList[i].osc[o].filter)) ? 0 : 1;
        }
    }
    check (wrong == 0, "every preset's filters are on or off as the table says (" + std::to_string (off) + " are off)");
}

// Sessions and preset files saved before the power button have the filter types with Off first.
void testFilterTypeMigration()
{
    std::printf ("Old filter types\n");

    // Rewrites a list of PARAM elements into the old form: types with Off first (HP, Off, BP here), no power buttons.
    auto makeOld = [] (juce::XmlElement& xml)
    {
        const std::map<juce::String, int> oldTypes { { "osc1_filter_type", 2 }, { "osc2_filter_type", 0 }, { "osc3_filter_type", 3 } };
        juce::Array<juce::XmlElement*> remove;
        for (auto* e : xml.getChildIterator())
        {
            const auto id = e->getStringAttribute ("id");
            if (oldTypes.count (id) > 0)
                e->setAttribute ("value", oldTypes.at (id));
            if (id.endsWith ("_filter_on"))
                remove.add (e);
        }
        for (auto* e : remove)
            xml.removeChildElement (e, true);
    };

    auto check3 = [] (AncientSynthProcessor& proc, const std::string& what)
    {
        auto v = [&] (const char* id) { return juce::roundToInt (proc.apvts.getRawParameterValue (id)->load()); };
        check (v ("osc1_filter_on") == 1 && v ("osc1_filter_type") == 1, what + ": an old High Pass is High Pass, on");
        check (v ("osc2_filter_on") == 0, what + ": an old Off is off");
        check (v ("osc3_filter_on") == 1 && v ("osc3_filter_type") == 2, what + ": an old Band Pass is Band Pass, on");
    };

    {
        AncientSynthProcessor source;
        juce::MemoryBlock block;
        source.getStateInformation (block);
        std::unique_ptr<juce::XmlElement> xml (AncientSynthProcessor::getXmlFromBinary (block.getData(), (int) block.getSize()));
        xml->removeAttribute ("filterTypes");
        makeOld (*xml);
        juce::MemoryBlock old;
        AncientSynthProcessor::copyXmlToBinary (*xml, old);

        AncientSynthProcessor proc;
        proc.setStateInformation (old.getData(), (int) old.getSize());
        check3 (proc, "an old session");

        // Saved again, it is the new form and opens the same.
        juce::MemoryBlock again;
        proc.getStateInformation (again);
        AncientSynthProcessor next;
        next.setStateInformation (again.getData(), (int) again.getSize());
        check3 (next, "a session saved again");
    }

    {
        AncientSynthProcessor source;
        auto xml = source.createPresetXml ("x", "");
        xml->setAttribute ("version", 1);
        makeOld (*xml);

        const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ancient-synth-migration-test");
        folder.deleteRecursively();
        folder.createDirectory();
        xml->setAttribute ("name", "Old");
        xml->writeTo (folder.getChildFile ("Old.ancientpreset"));

        AncientSynthProcessor proc;
        proc.library.setDirectory (folder);
        const auto index = proc.library.find (true, "old");
        check (index >= 0 && proc.loadEntry (proc.library.entries()[(size_t) index]), "an old preset file loads");
        check3 (proc, "an old preset file");
        folder.deleteRecursively();
    }
}

// Knob values read as short text with a unit, and typed text reads back to the same value.
void testValueText()
{
    std::printf ("Value text\n");

    AncientSynthProcessor proc;
    std::string tooLong, unstable;
    for (auto* parameter : proc.getParameters())
        if (auto* p = dynamic_cast<juce::AudioParameterFloat*> (parameter))
            for (int step = 0; step <= 100; ++step)
            {
                const float position = (float) step / 100.0f;
                const auto text = parameter->getText (position, 0);
                if (text.length() > 9)
                    tooLong = (p->paramID + " " + text).toStdString();
                if (parameter->getText (parameter->getValueForText (text), 0) != text)
                    unstable = (p->paramID + " " + text).toStdString();
            }
    check (tooLong.empty(), "every knob value is short " + tooLong);
    check (unstable.empty(), "every value's text reads back to itself " + unstable);

    auto shows = [&] (const char* id, float value)
    {
        auto* p = proc.apvts.getParameter (id);
        juce::AudioProcessorParameter* base = p;
        return base->getText (p->convertTo0to1 (value), 0).toStdString();
    };
    check (shows ("osc1_cutoff", 900.0f) == "900 Hz" && shows ("osc1_cutoff", 1250.0f) == "1.25 kHz", "cutoff reads in Hz and kHz");
    check (shows ("amp_attack", 0.01f) == "10 ms" && shows ("amp_release", 1.5f) == "1.50 s", "times read in ms and s");
    check (shows ("master", 0.23f) == "23%" && shows ("osc2_pitch", -12.0f) == "-12 st", "levels in percent, pitch in semitones");
}

void testWindowResize()
{
    std::printf ("Window resize\n");

    AncientSynthProcessor proc;
    std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
    editor->setVisible (true);
    check (editor->isResizable(), "the editor can be resized");

    // The first child is the scaled canvas: it must always fill the window exactly, however big the window is.
    for (int width : { 700, 1100, 2400 })
    {
        const int height = juce::roundToInt (width * 1400.0 / 1790.0);
        editor->setSize (width, height);
        const auto canvas = editor->getChildComponent (0)->getBoundsInParent();
        check (std::abs (canvas.getWidth() - width) <= 1 && std::abs (canvas.getHeight() - height) <= 1,
               "at width " + std::to_string (width) + " the controls fill the window ("
                   + std::to_string (canvas.getWidth()) + " x " + std::to_string (canvas.getHeight()) + ")");
    }

    // Dragging a corner past the limits is held to them, with the proportions kept.
    auto* constrainer = editor->getConstrainer();
    check (constrainer != nullptr, "the editor has a constrainer");
    if (constrainer != nullptr)
    {
        auto b = juce::Rectangle<int> (0, 0, 100, 100);
        constrainer->checkBounds (b, juce::Rectangle<int> (0, 0, 1790, 1400), juce::Rectangle<int> (0, 0, 5000, 5000), false, false, false, false);
        check (b.getWidth() >= 700 && std::abs ((double) b.getWidth() / b.getHeight() - 1790.0 / 1400.0) < 0.02,
               "a window dragged too small is held at the minimum size, in proportion");
    }
}

void testStandardMidi()
{
    std::printf ("Standard MIDI\n");

    const int second = 48000;

    {   // Pitch wheel: a full bend up is two semitones.
        AncientSynthProcessor proc;
        makeSine (proc);
        const auto a = render (proc, 512, 3 * second,
                               { { 0, true, 69 }, { second, true, 0, 16383, 2 }, { 3 * second - 1, false, 69 } });
        const double before = frequencyOf (a.left, second / 4, second - second / 4);
        const double after = frequencyOf (a.left, 2 * second, 3 * second - second / 4);
        check (std::abs (before - 440.0) < 4.0, "no bend: A4 plays at 440 Hz (" + std::to_string (before) + ")");
        check (std::abs (after - 440.0 * std::pow (2.0, 2.0 / 12.0)) < 5.0, "wheel up: two semitones higher, 494 Hz (" + std::to_string (after) + ")");
    }

    {   // MPE starts in Auto: a keyboard on channel 2 is an ordinary one until a controller asks for MPE.
        auto bentPitch = [&] (bool askForMpe)
        {
            AncientSynthProcessor proc;
            makeSine (proc);
            std::vector<Event> events;
            if (askForMpe)   // the MPE Configuration Message: RPN 6 on channel 1, fifteen member channels
                events = { { 0, true, 101, 0, 1, 1 }, { 0, true, 100, 6, 1, 1 }, { 0, true, 6, 15, 1, 1 } };
            events.push_back ({ 100, true, 69, 0, 0, 2 });
            events.push_back ({ 200, true, 0, 8192 + 8192 / 24, 2, 2 });   // a 24th of the way up
            const auto a = render (proc, 512, 2 * second, events);
            return frequencyOf (a.left, second / 2, 2 * second - 2000);
        };
        const double ordinary = bentPitch (false), mpe = bentPitch (true);
        check (std::abs (ordinary - 440.0 * std::pow (2.0, (2.0 / 24.0) / 12.0)) < 1.0,
               "channel 2 without MPE: the bend range is two semitones (" + std::to_string (ordinary).substr (0, 5) + " Hz)");
        check (std::abs (mpe - 440.0 * std::pow (2.0, 2.0 / 12.0)) < 4.0,
               "after the controller asks for MPE: the range is 48 semitones (" + std::to_string (mpe).substr (0, 5) + " Hz)");
    }

    {   // Sustain pedal: the note rings after its key goes up, and stops when the pedal lifts.
        AncientSynthProcessor proc;
        makeSine (proc);
        const auto a = render (proc, 512, 3 * second,
                               { { 0, true, 69 }, { 1000, true, 64, 127, 1 }, { 2000, false, 69 }, { second * 2, true, 64, 0, 1 } });
        const double held = rmsOf (a.left, second / 2, second);
        const double lifted = rmsOf (a.left, 2 * second + second / 4, 3 * second);
        check (held > 0.05, "pedal down: the note keeps sounding after the key is released");
        check (lifted < 0.001, "pedal up: the note then releases");
    }

    {   // Without the pedal the note stops at once.
        AncientSynthProcessor proc;
        makeSine (proc);
        const auto a = render (proc, 512, 2 * second, { { 0, true, 69 }, { 2000, false, 69 } });
        check (rmsOf (a.left, second / 2, second) < 0.001, "no pedal: the note stops after the key is released");
    }

    {   // Mod wheel opens the filter on the default patch (Slide depth is on).
        AncientSynthProcessor quiet, bright;
        quiet.loadPreset (0);
        bright.loadPreset (0);
        const auto a = render (quiet, 512, second, { { 0, true, 60 } });
        const auto b = render (bright, 512, second, { { 0, true, 60 }, { 0, true, 1, 127, 1 } });
        // Brightness is the energy in the sample-to-sample change, which weights the high frequencies.
        auto brightness = [&] (const std::vector<float>& x)
        {
            double sum = 0.0;
            for (size_t i = (size_t) second / 2 + 1; i < (size_t) second; ++i)
                sum += std::pow ((double) x[i] - x[i - 1], 2.0);
            return std::sqrt (sum / (second / 2));
        };
        check (brightness (b.left) > 1.05 * brightness (a.left),
               "mod wheel: the default patch gets brighter");
    }
}
}

// Finds a button by its text anywhere in a component tree.
juce::Button* findButton (juce::Component& parent, const juce::String& text)
{
    for (auto* child : parent.getChildren())
    {
        if (auto* button = dynamic_cast<juce::Button*> (child))
            if (button->getButtonText() == text)
                return button;
        if (auto* found = findButton (*child, text))
            return found;
    }
    return nullptr;
}

int runSnapshot (const juce::File& file, const juce::String& tab, int tabPreset = 0, const juce::String& userPreset = {}, const juce::String& search = {})
{
    AncientSynthProcessor proc;

    // A folder of its own with two saved presets, so the browser shows them beside the factory ones.
    const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("ancient-synth-snapshot");
    folder.deleteRecursively();
    proc.library.setDirectory (folder);
    juce::String ignored;
    proc.loadPreset (15);
    proc.saveUserPreset ("Evening Pad", "Pad", ignored);
    proc.loadPreset (5);
    proc.saveUserPreset ("Fat Bass", "Bass", ignored);
    proc.loadPreset (12);
    proc.saveUserPreset ("My Wobble", "Bass", ignored);
    proc.loadPreset (tabPreset);
    if (userPreset.isNotEmpty())
        if (const int index = proc.library.find (true, userPreset); index >= 0)
            proc.loadEntry (proc.library.entries()[(size_t) index]);
    proc.prepareToPlay (sampleRate, 512);

    // Move the wheels and press the pedal, so the display has something to show.
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::pitchWheel (1, 12500), 0);
    midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, 90), 0);
    midi.addEvent (juce::MidiMessage::channelPressureChange (1, 40), 0);
    midi.addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), 0);
    midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.8f), 0);
    juce::AudioBuffer<float> buffer (2, 512);
    proc.processBlock (buffer, midi);

    std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
    editor->setVisible (true);

    // Type into the browser's search box, if asked to.
    if (search.isNotEmpty())
    {
        std::function<juce::TextEditor* (juce::Component&)> findEditor = [&] (juce::Component& parent) -> juce::TextEditor*
        {
            for (auto* child : parent.getChildren())
            {
                if (auto* box = dynamic_cast<juce::TextEditor*> (child))
                    return box;
                if (auto* found = findEditor (*child))
                    return found;
            }
            return nullptr;
        };
        if (auto* box = findEditor (*editor))
            box->setText (search, true);
    }

    // The tree lays itself out through the message loop, so let it run before drawing.
    juce::MessageManager::getInstance()->runDispatchLoopUntil (200);

    if (tab.isNotEmpty())
        if (auto* button = findButton (*editor, tab))
            if (button->onClick)
                button->onClick();
    juce::MessageManager::getInstance()->runDispatchLoopUntil (200);
    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);

    file.deleteFile();
    juce::FileOutputStream stream (file);
    juce::PNGImageFormat png;
    return stream.openedOk() && png.writeImageToStream (image, stream) ? 0 : 1;
}

// Writes every preset's parameter values to a file, one block per preset, so two versions of the preset
// table can be compared: restructuring it must change no value.
int runDumpPresets (const juce::File& file)
{
    juce::String out;
    for (int p = 0; p < ancient::numPresets; ++p)
    {
        AncientSynthProcessor proc;
        proc.loadPreset (p);

        std::vector<std::pair<juce::String, float>> values;
        for (auto* parameter : proc.getParameters())
            if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (parameter))
                values.emplace_back (withId->paramID, parameter->getValue());
        std::sort (values.begin(), values.end());

        out << "## " << ancient::presetList[p].name << "\n";
        for (const auto& v : values)
            out << v.first << "=" << juce::String (v.second, 5) << "\n";
    }
    return file.replaceWithText (out) ? 0 : 1;
}

// How hard each preset is driven by a dense, loud chord: how many samples reach the safety clipper's knee (0.8),
// and the peak. A preset that does this often sounds clipped when played with a full hand.
int runHeadroom (int notes, int velocity)
{
    std::printf ("%d-note chord at velocity %d\n\n%-22s %7s %14s\n", notes, velocity, "preset", "peak", "limiter down");

    int clipped = 0;
    for (int p = 0; p < ancient::numPresets; ++p)
    {
        AncientSynthProcessor proc;
        proc.loadPreset (p);

        // A voicing a hand would play: a wide chord around middle C, held for 3 seconds.
        std::vector<Event> events;
        const int voicing[] { 48, 55, 60, 64, 67, 72, 76, 79 };
        for (int i = 0; i < notes; ++i)
        {
            events.push_back ({ 0, true, voicing[i % 8], velocity });
            events.push_back ({ 48000 * 3, false, voicing[i % 8] });
        }

        proc.clearLimiterLowestGain();
        const auto audio = render (proc, 512, 48000 * 4, events);
        double peak = 0.0;
        for (size_t i = 0; i < audio.left.size(); ++i)
            for (float v : { audio.left[i], audio.right[i] })
                peak = std::max (peak, (double) std::abs (v));

        const double reductionDb = -20.0 * std::log10 (proc.limiterLowestGain());
        if (reductionDb > 0.01)
            ++clipped;
        std::printf ("%-22s %7.2f %11.1f dB%s\n", ancient::presetList[p].name, peak, reductionDb, reductionDb > 0.01 ? "  <-- limiter works" : "");
    }

    std::printf ("\n%d of %d presets need the limiter\n", clipped, ancient::numPresets);
    return 0;
}

//==============================================================================
// The website's audio examples: a few presets, each playing a short phrase of its own.
struct Showcase
{
    const char* file;
    const char* preset;
    std::vector<std::pair<int, int>> notes;   // note, length in beats; a note starts when the one before it ends
    std::vector<int> chord;                   // if set, every `notes` entry plays this chord transposed by (note - chord[0])
    double beat;                              // seconds
};

void dumpWavs (const juce::File& dir)
{
    dir.createDirectory();

    const std::vector<Showcase> showcases {
        { "sub-bass",       "Sub Bass",         { { 28, 3 }, { 28, 1 }, { 31, 2 }, { 26, 2 }, { 28, 1 }, { 24, 1 }, { 28, 5 } }, {}, 0.4 },
        { "warm-pad",       "Warm Pad",         { { 57, 4 }, { 53, 4 }, { 55, 4 }, { 52, 5 } }, { 57, 60, 64 }, 0.5 },
        { "air-lead",       "Air Lead",         { { 76, 2 }, { 74, 1 }, { 72, 1 }, { 69, 2 }, { 72, 1 }, { 74, 1 }, { 76, 3 }, { 74, 1 }, { 72, 2 }, { 69, 5 } }, {}, 0.35 },
        { "deep-space",     "Deep Space",       { { 48, 12 } }, { 48, 55, 64 }, 0.5 },
    };




    for (const auto& show : showcases)
    {
        int preset = -1;
        for (int p = 0; p < ancient::numPresets; ++p)
            if (juce::String (ancient::presetList[p].name) == show.preset)
                preset = p;
        if (preset < 0)
        {
            std::printf ("no preset called %s\n", show.preset);
            continue;
        }

        const int beat = (int) std::lround (show.beat * sampleRate);
        std::vector<Event> events;
        int at = 0;
        for (const auto& [note, beats] : show.notes)
        {
            const int length = beats * beat;
            // Release just before the next note starts, so notes don't run into each other.
            const int off = at + length - (show.chord.empty() ? beat / 8 : 0);
            if (show.chord.empty())
            {
                events.push_back ({ at, true, note, 100 });
                events.push_back ({ off, false, note });
            }
            else
                for (int n : show.chord)
                {
                    events.push_back ({ at, true, n + (note - show.chord[0]), 90 });
                    events.push_back ({ off, false, n + (note - show.chord[0]) });
                }
            at += length;
        }

        AncientSynthProcessor proc;
        proc.loadPreset (preset);
        const auto audio = render (proc, 512, at + (int) (sampleRate * 2.0), events);

        const auto file = dir.getChildFile (juce::String (show.file) + ".wav");
        file.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> writer (wav.createWriterFor (new juce::FileOutputStream (file), sampleRate, 2, 16, {}, 0));
        const float* channels[] { audio.left.data(), audio.right.data() };
        writer->writeFromFloatArrays (channels, 2, (int) audio.left.size());
        std::printf ("wrote %s.wav (%s)\n", show.file, show.preset);
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    for (int i = 1; i < argc; ++i)
        if (juce::String (argv[i]) == "--headroom")
            return runHeadroom (6, 127);

    for (int i = 1; i < argc; ++i)
        if (juce::String (argv[i]).startsWith ("--dump-wavs="))
        {
            dumpWavs (juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[i]).fromFirstOccurrenceOf ("=", false, false)));
            return 0;
        }

    for (int i = 1; i < argc; ++i)
        if (juce::String (argv[i]).startsWith ("--dump-presets="))
            return runDumpPresets (juce::File (juce::String (argv[i]).fromFirstOccurrenceOf ("=", false, false)));

    // --snapshot=file.png draws the editor; add --tab=EFFECTS to show that tab.
    juce::String tab;
    for (int i = 1; i < argc; ++i)
        if (juce::String (argv[i]).startsWith ("--tab="))
            tab = juce::String (argv[i]).fromFirstOccurrenceOf ("=", false, false);
    int presetNumber = 0, skinNumber = 0;
    juce::String userName, searchText;
    for (int i = 1; i < argc; ++i)
    {
        const juce::String arg (argv[i]);
        if (arg.startsWith ("--preset="))  presetNumber = arg.fromFirstOccurrenceOf ("=", false, false).getIntValue();
        if (arg.startsWith ("--user="))    userName = arg.fromFirstOccurrenceOf ("=", false, false);
        if (arg.startsWith ("--search="))  searchText = arg.fromFirstOccurrenceOf ("=", false, false);
        if (arg.startsWith ("--skin="))    skinNumber = arg.fromFirstOccurrenceOf ("=", false, false).getIntValue();
    }
    ancient::theme::applySkin (skinNumber);   // the tests never read the saved skin, so they are the same on every machine
    for (int i = 1; i < argc; ++i)
        if (juce::String (argv[i]).startsWith ("--snapshot="))
            return runSnapshot (juce::File (juce::String (argv[i]).fromFirstOccurrenceOf ("=", false, false)), tab, presetNumber, userName, searchText);

    double target = -18.0;
    bool loudness = false;
    for (int i = 1; i < argc; ++i)
    {
        const juce::String arg (argv[i]);
        if (arg == "--loudness")
            loudness = true;
        else if (arg.startsWith ("--target="))
            target = arg.fromFirstOccurrenceOf ("=", false, false).getDoubleValue();
    }

    if (loudness)
        return runLoudness (target);

    testPresets();
    testPresetsAreDeterministic();
    testEffectsFlush();
    testDrive();
    testSpeed();
    testTriangle();
    testWavetables();
    testReverb();
    testDelaySync();
    testModEffectsAndPingPong();
    testAmpEnvelope();
    testPerNoteLfo();
    testPerNoteRandom();
    testPresetLoading();
    testFilter();
    testResonanceMakeup();
    testNoiseWave();
    testFm();
    testRingMod();
    testRemoveAssignment();
    testValueText();
    testWindowResize();
    testMidiLearn();
    testMacros();
    testFilterPower();
    testFilterTypeMigration();
    testVoiceModes();
    testVelocity();
    testPresetTable();
    testPitchLock();
    testMpeChannelReset();
    testLimiter();
    testPresetLibrary();
    testPresetBrowserModel();
    testPresetBrowserComponent();
    testStandardMidi();

    std::printf ("\n%d check%s failed\n", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
