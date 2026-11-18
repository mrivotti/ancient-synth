#pragma once

#include <JuceHeader.h>
#include <array>
#include <cmath>
#include "SynthVoice.h"
#include "Theme.h"

// Visual graphs for the editor: the waveform, the filter response and the envelope.
// Each one reads the live parameter values and repaints on a timer.
namespace ancient::ui
{
inline float getParam (const juce::AudioProcessorValueTreeState& apvts, const juce::String& id)
{
    return apvts.getRawParameterValue (id)->load();
}

class GraphBase : public juce::Component, private juce::Timer
{
public:
    explicit GraphBase (juce::Colour c) : accent (c)  { startTimerHz (30); }
    ~GraphBase() override { stopTimer(); }

protected:
    void paintFrame (juce::Graphics& g) const
    {
        auto b = getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (ancient::theme::box);
        g.fillRect (b);
        g.setColour (ancient::theme::boxOutline);
        g.drawRect (b, 1.0f);
    }

    void paintLabel (juce::Graphics& g, const juce::String& text,
                     juce::Rectangle<float> where, juce::Justification just) const
    {
        g.setColour (ancient::theme::text.withAlpha (0.8f));
        g.setFont (ancient::theme::mono (11.0f, false));
        g.drawText (text, where, just, true);
    }

    juce::Colour accent;

private:
    void timerCallback() override { repaint(); }
};

//==============================================================================
// Shows one period of the wave as it will sound: the unison stack summed, with
// the detune spread and the level applied.
class WaveGraph : public GraphBase
{
public:
    // shown is the Position the oscillator is playing now, including LFO and MPE morph.
    WaveGraph (juce::AudioProcessorValueTreeState& a, int o, juce::Colour c, const std::atomic<float>& shown)
        : GraphBase (c), apvts (a), osc (o), position (shown) {}

    // The whole table, seen from the front and above: frame 0 is at the front, and each
    // later frame sits further back, up and to the right. The frame at Position is bright.
    void paintStack (juce::Graphics& g, juce::Rectangle<float> area,
                     const wt::Table& table, int current) const
    {
        constexpr int points = 160;
        const float dx     = area.getWidth()  * 0.35f / (float) (wt::numFrames - 1);
        const float dy     = area.getHeight() * 0.55f / (float) (wt::numFrames - 1);
        const float amp    = area.getHeight() * 0.22f;
        const float frameW = area.getWidth() - dx * (float) (wt::numFrames - 1);
        const auto& band   = table.data[0];  // full-band level, so the picture shows every harmonic

        // Back frames first, so the front ones cover them.
        for (int f = wt::numFrames - 1; f >= 0; --f)
        {
            const float x0   = area.getX() + dx * (float) f;
            const float base = area.getBottom() - dy * (float) f;
            const float mid  = base - amp;

            juce::Path line;
            for (int i = 0; i < points; ++i)
            {
                const float t = (float) i / (float) (points - 1);
                const int s = juce::jmin (wt::tableSize - 1, juce::roundToInt (t * (float) (wt::tableSize - 1)));
                const float px = x0 + frameW * t;
                const float py = mid - band[(size_t) (f * wt::tableSize + s)] * amp;
                if (i == 0) line.startNewSubPath (px, py);
                else        line.lineTo (px, py);
            }

            juce::Path fill (line);
            fill.lineTo (x0 + frameW, base);
            fill.lineTo (x0, base);
            fill.closeSubPath();
            g.setColour (ancient::theme::box);
            g.fillPath (fill);

            const bool lit = f == current;
            g.setColour (lit ? accent : accent.withAlpha (0.35f));
            g.strokePath (line, juce::PathStrokeType (lit ? 1.8f : 1.0f));
        }
    }

    void paint (juce::Graphics& g) override
    {
        paintFrame (g);

        const auto area   = getLocalBounds().toFloat().reduced (10.0f, 12.0f);
        const auto wave   = static_cast<Wave> (juce::roundToInt (getParam (apvts, oscId (osc, "wave"))));
        const int voices  = juce::jlimit (1, maxUnison, juce::roundToInt (getParam (apvts, oscId (osc, "voices"))));
        const float detune = getParam (apvts, oscId (osc, "detune"));
        const float level  = getParam (apvts, oscId (osc, "level"));
        const int table    = juce::jlimit (0, wt::numTables - 1, juce::roundToInt (getParam (apvts, oscId (osc, "table"))));

        constexpr int numPoints = 240;
        const float centreY = area.getCentreY();
        const float halfH   = area.getHeight() * 0.5f * 0.9f;
        const float norm    = 1.0f / std::sqrt ((float) voices);

        g.setColour (ancient::theme::boxOutline);
        g.drawHorizontalLine (juce::roundToInt (centreY), area.getX(), area.getRight());

        // A wavetable shows every frame, with the one at Position bright. Other waves are
        // computed from their formula and show one period.
        const bool useTable = wave == Wave::Wavetable;
        const bool isNoise = wave == Wave::Noise;
        const auto& wavetable = wt::tables()[(size_t) table];

        if (useTable)
        {
            const int current = juce::roundToInt (position.load() * (float) (wt::numFrames - 1));
            paintStack (g, area, wavetable, current);
        }
        else if (isNoise)
        {
            // A fixed run of noise in the colour at Position: the darker it is, the slower it wanders.
            ancient::NoiseChannel noise;
            noise.seed (7);
            for (int i = 0; i < 400; ++i)
                noise.next (position.load());   // lets the colour filters settle

            juce::Path path;
            for (int i = 0; i < numPoints; ++i)
            {
                const float y = centreY - juce::jlimit (-1.0f, 1.0f, noise.next (position.load())) * level * halfH;
                const float px = area.getX() + area.getWidth() * (float) i / (numPoints - 1);
                if (i == 0) path.startNewSubPath (px, y);
                else        path.lineTo (px, y);
            }

            g.setColour (accent);
            g.strokePath (path, juce::PathStrokeType (1.4f));
        }
        else
        {
            juce::Path path;
            for (int i = 0; i < numPoints; ++i)
            {
                const double x = (double) i / (numPoints - 1);
                float sum = 0.0f;

                for (int u = 0; u < voices; ++u)
                {
                    const float spread = voices > 1 ? 2.0f * (float) u / (float) (voices - 1) - 1.0f : 0.0f;
                    const double ratio = std::pow (2.0, spread * detune / 1200.0);
                    const double ph    = std::fmod (x * ratio + 0.618034 * u + 0.137 * osc, 1.0);
                    sum += oscSample (wave, ph, 0.01);
                }

                const float y = centreY - sum * norm * level * halfH;
                const float px = area.getX() + area.getWidth() * (float) x;
                if (i == 0) path.startNewSubPath (px, y);
                else        path.lineTo (px, y);
            }

            g.setColour (accent);
            g.strokePath (path, juce::PathStrokeType (1.6f));
        }

        static const char* names[] { "Saw", "Square", "Sine", "Triangle", "Wavetable", "Noise" };
        const int waveIndex = juce::jlimit (0, 5, (int) wave);
        const juce::String label = useTable
            ? juce::String (wt::tableNames[table]) + "  pos " + juce::String (juce::roundToInt (100.0f * position.load())) + "%"
            : isNoise ? juce::String ("Noise  colour ") + juce::String (juce::roundToInt (100.0f * position.load())) + "%"
                      : juce::String (names[waveIndex]);
        paintLabel (g, isNoise ? label
                               : label + "  " + juce::String (voices) + " voice(s)  " + juce::String (detune, 0) + " ct",
                    getLocalBounds().toFloat().removeFromTop (16.0f).reduced (8.0f, 0.0f),
                    juce::Justification::centredLeft);
    }

private:
    juce::AudioProcessorValueTreeState& apvts;
    int osc;
    const std::atomic<float>& position;
};

//==============================================================================
// Magnitude response of the wave's filter (log frequency axis, dB).
class FilterGraph : public GraphBase
{
public:
    FilterGraph (juce::AudioProcessorValueTreeState& a, int o, juce::Colour c)
        : GraphBase (c), apvts (a), osc (o) {}

    void paint (juce::Graphics& g) override
    {
        paintFrame (g);

        const auto area = getLocalBounds().toFloat().reduced (10.0f, 12.0f);
        const auto type = getParam (apvts, oscId (osc, "filter_on")) < 0.5f
                              ? FilterType::Off
                              : static_cast<FilterType> (juce::roundToInt (getParam (apvts, oscId (osc, "filter_type"))) + 1);
        const float cutoff = getParam (apvts, oscId (osc, "cutoff"));
        const float q      = qFromResonance (getParam (apvts, oscId (osc, "resonance")));

        constexpr float minDb = -36.0f, maxDb = 12.0f;
        auto xFor = [&] (double f) { return area.getX() + area.getWidth() * (float) (std::log (f / 20.0) / std::log (1000.0)); };
        auto yFor = [&] (double db) { return area.getY() + area.getHeight() * (float) ((maxDb - db) / (maxDb - minDb)); };

        g.setColour (ancient::theme::boxOutline);
        g.drawHorizontalLine (juce::roundToInt (yFor (0.0)), area.getX(), area.getRight());
        for (double f : { 100.0, 1000.0, 10000.0 })
            g.drawVerticalLine (juce::roundToInt (xFor (f)), area.getY(), area.getBottom());

        if (type == FilterType::Off)
        {
            paintLabel (g, "Filter off", getLocalBounds().toFloat().removeFromTop (16.0f).reduced (8.0f, 0.0f),
                        juce::Justification::centredLeft);
            return;
        }

        constexpr int numPoints = 160;
        juce::Path path;
        for (int i = 0; i < numPoints; ++i)
        {
            const double f = 20.0 * std::pow (1000.0, (double) i / (numPoints - 1));
            const double w = f / cutoff;
            const double re = 1.0 - w * w;
            const double im = w / q;
            const double den = std::sqrt (re * re + im * im) + 1e-9;

            double mag = 1.0 / den;                         // low pass
            if (type == FilterType::HighPass) mag = w * w / den;
            if (type == FilterType::BandPass) mag = (w / q) / den;

            const double db = juce::jlimit ((double) minDb, (double) maxDb, 20.0 * std::log10 (std::max (mag, 1e-6)));
            const float px = xFor (f);
            const float py = yFor (db);
            if (i == 0) path.startNewSubPath (px, py);
            else        path.lineTo (px, py);
        }

        g.setColour (accent);
        g.strokePath (path, juce::PathStrokeType (1.6f));

        g.setColour (ancient::theme::text.withAlpha (0.35f));
        g.drawVerticalLine (juce::roundToInt (xFor (cutoff)), area.getY(), area.getBottom());

        static const char* names[] { "Off", "Low Pass", "High Pass", "Band Pass" };
        const bool khz = cutoff >= 1000.0f;
        paintLabel (g, juce::String (names[(int) type]) + "  "
                           + juce::String (khz ? cutoff / 1000.0f : cutoff, 1) + (khz ? " kHz" : " Hz")
                           + "  Q " + juce::String (q, 1),
                    getLocalBounds().toFloat().removeFromTop (16.0f).reduced (8.0f, 0.0f),
                    juce::Justification::centredLeft);
    }

private:
    juce::AudioProcessorValueTreeState& apvts;
    int osc;
};

//==============================================================================
// The amplitude ADSR. Segment widths use the square root of their time so short
// attacks and releases stay visible next to long ones.
class EnvGraph : public GraphBase
{
public:
    EnvGraph (juce::AudioProcessorValueTreeState& a, juce::Colour c)
        : GraphBase (c), apvts (a) {}

    void paint (juce::Graphics& g) override
    {
        paintFrame (g);

        const auto area = getLocalBounds().toFloat().reduced (14.0f, 20.0f);
        const float a = getParam (apvts, "amp_attack");
        const float d = getParam (apvts, "amp_decay");
        const float s = getParam (apvts, "amp_sustain");
        const float r = getParam (apvts, "amp_release");

        const float wa = std::sqrt (a), wd = std::sqrt (d), wh = 0.35f, wr = std::sqrt (r);
        const float total = wa + wd + wh + wr;

        auto X = [&] (float t) { return area.getX() + area.getWidth() * (t / total); };
        auto Y = [&] (float v) { return area.getBottom() - area.getHeight() * v; };

        juce::Path shape;
        shape.startNewSubPath (X (0.0f), Y (0.0f));
        shape.lineTo (X (wa), Y (1.0f));

        // The decay and the release fall exponentially, as the amp envelope does: 40 dB (down to 1%)
        // over the segment, which is the time on its knob.
        constexpr int steps = 24;
        for (int i = 1; i <= steps; ++i)
        {
            const float u = (float) i / (float) steps;
            shape.lineTo (X (wa + wd * u), Y (s + (1.0f - s) * std::pow (0.01f, u)));
        }
        shape.lineTo (X (wa + wd), Y (s));
        shape.lineTo (X (wa + wd + wh), Y (s));
        for (int i = 1; i <= steps; ++i)
        {
            const float u = (float) i / (float) steps;
            shape.lineTo (X (wa + wd + wh + wr * u), Y (s * std::pow (0.01f, u)));
        }
        shape.lineTo (X (total), Y (0.0f));

        juce::Path fill (shape);
        fill.lineTo (X (0.0f), Y (0.0f));
        fill.closeSubPath();

        g.setColour (accent.withAlpha (0.18f));
        g.fillPath (fill);
        g.setColour (accent);
        g.strokePath (shape, juce::PathStrokeType (2.0f));

        // Stage letters across the top, one per segment.
        const float bounds[] { 0.0f, wa, wa + wd, wa + wd + wh, total };
        const char* letters[] { "A", "D", "S", "R" };
        for (int i = 0; i < 4; ++i)
            paintLabel (g, letters[i],
                        { X (bounds[i]), area.getY() - 16.0f, X (bounds[i + 1]) - X (bounds[i]), 14.0f },
                        juce::Justification::centred);
    }

private:
    juce::AudioProcessorValueTreeState& apvts;
};
}
