#pragma once

#include <JuceHeader.h>

// Visual theme, matching ancient-fx: an old, bugged, glitching CRT terminal.
namespace ancient::theme
{
    inline const juce::Colour background { 0xff070a06 };
    inline const juce::Colour box        { 0xff0f1810 };
    inline const juce::Colour boxOutline { 0xff2d4d36 };
    inline const juce::Colour text       { 0xffc8ffd4 };
    // Every section accent is set to the same lightness (OKLab L 0.78), so no section looks brighter than another.
    inline const juce::Colour phosphor   { 0xff51d674 }; // title, envelope, master
    inline const juce::Colour amber      { 0xfff3a52a }; // MPE finger 1
    inline const juce::Colour glitch     { 0xffff93a0 }; // MPE finger 3, title glitch
    inline const juce::Colour cyan       { 0xff00cfde }; // MPE finger 2, MPE knobs
    inline const juce::Colour purple     { 0xffc7a2ff }; // LFO 1
    inline const juce::Colour blue       { 0xff94b6ff }; // LFO 2

    // Waves are warm (amber, orange, gold); filters are cool (teal, cyan, pale aqua).
    inline juce::Colour waveColour (int wave)
    {
        const juce::Colour colours[] { juce::Colour (0xffff9b55), juce::Colour (0xffddb200), juce::Colour (0xffff977f) };
        return colours[wave % 3];
    }

    inline juce::Colour filterColour (int filter)
    {
        const juce::Colour colours[] { juce::Colour (0xff26d4b4), juce::Colour (0xff17d1d1), juce::Colour (0xff87bfe5) };
        return colours[filter % 3];
    }

    // Each LFO's accent: purple, blue and green. None of them is a wave colour.
    // LFOs, 1 to 3: tones of purple.
    inline juce::Colour lfoColour (int lfo)
    {
        const juce::Colour colours[] { juce::Colour (0xffc7a2ff), juce::Colour (0xffa67cf0), juce::Colour (0xffe2d0ff) };
        return colours[lfo % 3];
    }

    // Random sources, 1 to 3: tones of red.
    inline juce::Colour randomColour (int i)
    {
        const juce::Colour colours[] { juce::Colour (0xffff5a5a), juce::Colour (0xffd13a4c), juce::Colour (0xffff9090) };
        return colours[i % 3];
    }

    // ADSR sources, 1 to 3: tones of green.
    inline juce::Colour adsrColour (int i)
    {
        const juce::Colour colours[] { juce::Colour (0xff51d674), juce::Colour (0xff2ea35c), juce::Colour (0xffa6f2c0) };
        return colours[i % 3];
    }

    // Macros, 1 to 4: tones of orange.
    inline juce::Colour macroColour (int i)
    {
        const juce::Colour colours[] { juce::Colour (0xffffa63d), juce::Colour (0xffe8892a), juce::Colour (0xffffc980), juce::Colour (0xffd9772b) };
        return colours[i % 4];
    }

    // Every text size in the interface goes through this, so the whole UI's type can be scaled in one place.
    inline constexpr float fontScale = 1.2f;

    inline juce::Font mono (float size, bool bold = true)
    {
        return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(),
                                              size * fontScale,
                                              bold ? juce::Font::bold : juce::Font::plain));
    }

    // Tick-ring knobs with a block pointer, and monospace text throughout.
    class LookAndFeel : public juce::LookAndFeel_V4
    {
    public:
        LookAndFeel()
        {
            setColour (juce::ComboBox::backgroundColourId, box.brighter (0.05f));
            setColour (juce::ComboBox::textColourId, text);
            setColour (juce::ComboBox::outlineColourId, boxOutline.brighter (0.2f));
            setColour (juce::ComboBox::arrowColourId, phosphor);

            setColour (juce::PopupMenu::backgroundColourId, box);
            setColour (juce::PopupMenu::textColourId, text);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, phosphor.withAlpha (0.25f));
            setColour (juce::PopupMenu::highlightedTextColourId, text);
        }

        // On/off button, as on the ancient-fx freeze: a pad that lights up in its colour (the tick colour) when on,
        // with a status lamp and the word ON or OFF. A wide button puts the lamp beside the word, a square one above it.
        void drawToggleButton (juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool /*down*/) override
        {
            const bool on = button.getToggleState();
            const auto accent = button.findColour (juce::ToggleButton::tickColourId);
            const auto b = button.getLocalBounds().toFloat().reduced (3.0f);

            if (on)
            {
                g.setColour (accent.withAlpha (0.25f));
                g.fillRect (b.expanded (2.0f));
            }

            g.setColour (on ? accent : background);
            g.fillRect (b);
            g.setColour (on ? accent : boxOutline.brighter (highlighted ? 0.6f : 0.3f));
            g.drawRect (b, 2.0f);

            const bool wide = b.getWidth() > b.getHeight() * 1.4f;
            const auto lamp = juce::Rectangle<float> (8.0f, 8.0f).withCentre (
                wide ? juce::Point<float> (b.getX() + b.getHeight() * 0.5f, b.getCentreY())
                     : juce::Point<float> (b.getCentreX(), b.getY() + b.getHeight() * 0.3f));
            g.setColour (on ? background : boxOutline.brighter (0.4f));
            g.fillRect (lamp);

            g.setFont (mono (13.0f));
            g.setColour (on ? background : text.withAlpha (0.6f));
            g.drawText (on ? "ON" : "OFF",
                        wide ? b.withTrimmedLeft (b.getHeight()) : b.withTrimmedTop (b.getHeight() * 0.45f),
                        juce::Justification::centred, false);
        }

        juce::Font getComboBoxFont (juce::ComboBox&) override { return mono (14.0f); }
        juce::Font getPopupMenuFont() override { return mono (14.0f); }

        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                               float sliderPos, float startAngle, float endAngle,
                               juce::Slider& slider) override
        {
            auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
            const auto centre = bounds.getCentre();
            const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
            const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
            const float angle = startAngle + sliderPos * (endAngle - startAngle);

            // Ring of ticks, lit up to the current value.
            const int ticks = 28;
            for (int t = 0; t < ticks; ++t)
            {
                const float p = (float) t / (float) (ticks - 1);
                const float a = startAngle + p * (endAngle - startAngle);
                const bool lit = p <= sliderPos + 0.001f;

                g.setColour (lit ? accent : boxOutline.brighter (0.4f));
                g.drawLine (juce::Line<float> (centre.getPointOnCircumference (radius * 0.80f, a),
                                               centre.getPointOnCircumference (radius, a)),
                            lit ? 2.5f : 1.5f);
            }

            // Pixel-style pointer and centre block.
            g.setColour (accent);
            g.drawLine (juce::Line<float> (centre, centre.getPointOnCircumference (radius * 0.6f, angle)), 3.0f);
            g.fillRect (juce::Rectangle<float> (6.0f, 6.0f).withCentre (centre));
        }
    };

    // A square box with a double border and optional centred text.
    class Box : public juce::Component
    {
    public:
        Box (const juce::String& boxText, juce::Colour accentColour, float fontSize = 15.0f)
            : text_ (boxText), accent_ (accentColour), textSize (fontSize)
        {
        }

        void paint (juce::Graphics& g) override
        {
            auto b = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour (box);
            g.fillRect (b);
            g.setColour (boxOutline);
            g.drawRect (b, 1.0f);
            g.setColour (accent_.withAlpha (0.55f));
            g.drawRect (b.reduced (4.0f), 1.0f);

            if (text_.isNotEmpty())
            {
                g.setColour (accent_);
                g.setFont (mono (textSize));
                g.drawText (text_, getLocalBounds(), juce::Justification::centred);
            }
        }

    private:
        juce::String text_;
        juce::Colour accent_;
        float textSize;
    };

    // The title, with occasional glitch frames: colour split and sliced bands.
    class GlitchTitle : public juce::Component, private juce::Timer
    {
    public:
        explicit GlitchTitle (const juce::String& titleText_, float size = 28.0f)
            : titleText (titleText_), fontSize (size)
        {
            startTimerHz (18);
        }

        void paint (juce::Graphics& g) override
        {
            auto b = getLocalBounds().toFloat().reduced (1.0f);
            g.setColour (box);
            g.fillRect (b);
            g.setColour (boxOutline);
            g.drawRect (b, 1.0f);
            g.setColour (phosphor.withAlpha (0.55f));
            g.drawRect (b.reduced (4.0f), 1.0f);

            const auto area = getLocalBounds();
            g.setFont (mono (fontSize));

            g.setColour (phosphor);
            g.drawText (titleText, area, juce::Justification::centred);

            if (glitchFrames > 0)
            {
                // Colour split: red and cyan ghosts.
                g.setColour (glitch.withAlpha (0.8f));
                g.drawText (titleText, area.translated (-4, 0), juce::Justification::centred);
                g.setColour (cyan.withAlpha (0.8f));
                g.drawText (titleText, area.translated (4, 0), juce::Justification::centred);

                // Sliced bands shifted sideways.
                for (int k = 0; k < 3; ++k)
                {
                    const int bandY = random.nextInt (juce::jmax (1, area.getHeight()));
                    const int bandH = 3 + random.nextInt (6);
                    const int dx    = random.nextInt (juce::Range<int> (-16, 17));

                    g.saveState();
                    g.reduceClipRegion (juce::Rectangle<int> (area.getX(), area.getY() + bandY, area.getWidth(), bandH));
                    g.setColour (text);
                    g.drawText (titleText, area.translated (dx, 0), juce::Justification::centred);
                    g.restoreState();
                }
            }
        }

    private:
        void timerCallback() override
        {
            if (glitchFrames > 0)
                --glitchFrames;
            else if (random.nextFloat() < 0.07f)
                glitchFrames = 2 + random.nextInt (4);

            repaint();
        }

        juce::String titleText;
        float fontSize;
        int glitchFrames = 0;
        juce::Random random;
    };

    // Scanlines, a vignette and a faint flicker, drawn over everything. Ignores the mouse.
    class ScanlineOverlay : public juce::Component, private juce::Timer
    {
    public:
        ScanlineOverlay()
        {
            setInterceptsMouseClicks (false, false);
            startTimerHz (12);
        }

        void paint (juce::Graphics& g) override
        {
            const auto b = getLocalBounds();

            // Vignette: darker towards the corners.
            juce::ColourGradient vignette (juce::Colours::transparentBlack, b.getCentre().toFloat(),
                                           juce::Colours::black.withAlpha (0.55f), b.getBottomRight().toFloat(),
                                           true);
            g.setGradientFill (vignette);
            g.fillRect (b);

            // Scanlines, flickering slightly.
            g.setColour (juce::Colours::black.withAlpha (flicker));
            for (int y = 0; y < b.getHeight(); y += 3)
                g.fillRect (0, y, b.getWidth(), 1);

            // Occasional rolling bar, like a bad CRT refresh.
            if (random.nextFloat() < 0.04f)
            {
                g.setColour (phosphor.withAlpha (0.05f));
                g.fillRect (0, random.nextInt (juce::jmax (1, b.getHeight())), b.getWidth(), 8);
            }
        }

    private:
        void timerCallback() override
        {
            flicker = 0.10f + 0.07f * random.nextFloat();
            repaint();
        }

        float flicker = 0.14f;
        juce::Random random;
    };
}
