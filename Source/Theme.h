#pragma once

#include <JuceHeader.h>

// Visual theme, matching ancient-fx: an old, bugged, glitching CRT terminal.
namespace ancient::theme
{
    // A skin is a complete palette. The colours below are plain variables that applySkin() overwrites,
    // so everything that reads them follows the current skin the next time it is built or painted.
    struct Skin
    {
        const char* name;
        juce::uint32 background, box, boxOutline, text;
        juce::uint32 phosphor, amber, glitch, cyan, purple, blue;   // phosphor: title, envelope, master
        juce::uint32 wave[3], filter[3], lfo[3], random[3], adsr[3], macro[4];
        juce::uint32 keyBlack, keyWhite;
        float overlay;   // strength of the scanlines and vignette, 0 for none
        int knob;        // KnobStyle
        int button;      // ButtonStyle: the on/off pads, the tabs and the drop-downs
        int font;        // FontKind
        float fontScale; // every text size is multiplied by this
        int pattern;     // PatternKind: the gradient and texture behind the window and on the panels
    };

    enum KnobStyle   { tickKnob, dialKnob, glowKnob };
    enum ButtonStyle { padButton, softButton, pillButton };
    enum FontKind    { monoFont, serifFont, sansFont };
    enum PatternKind { flatPattern, paperPattern, dunePattern, saberPattern, glassPattern, waterPattern };

    inline const Skin skins[] =
    {
        // The original: an old, bugged, glitching CRT terminal. Every accent has the same lightness (OKLab L 0.78).
        { "CRT",
          0xff070a06, 0xff0f1810, 0xff2d4d36, 0xffc8ffd4,
          0xff51d674, 0xfff3a52a, 0xffff93a0, 0xff00cfde, 0xffc7a2ff, 0xff94b6ff,
          { 0xffff9b55, 0xffddb200, 0xffff977f },
          { 0xff26d4b4, 0xff17d1d1, 0xff87bfe5 },
          { 0xffc7a2ff, 0xffa67cf0, 0xffe2d0ff },
          { 0xffff5a5a, 0xffd13a4c, 0xffff9090 },
          { 0xff51d674, 0xff2ea35c, 0xffa6f2c0 },
          { 0xffffa63d, 0xffe8892a, 0xffffc980, 0xffd9772b },
          0xff050805, 0xff1b2a20, 1.0f,
          tickKnob, padButton, monoFont, 1.2f, flatPattern },

        // Light: aged parchment and sepia ink, with ink-blue titles and vermilion stamps. No scanlines.
        { "Paper",
          0xffefe4cc, 0xfffaf1dc, 0xff8c7a5a, 0xff2b2118,
          0xff24478a, 0xffa86a10, 0xffb8322a, 0xff1d7a84, 0xff7a4a8c, 0xff2f5aa8,
          { 0xffb8501a, 0xff8f6f00, 0xffb8322a },
          { 0xff1d7a84, 0xff2a6f9c, 0xff4a8c8c },
          { 0xff7a4a8c, 0xff5c3470, 0xff9a70a8 },
          { 0xffb8322a, 0xff8f2230, 0xffcc5a48 },
          { 0xff3f7a3a, 0xff2f5f2c, 0xff6a9a58 },
          { 0xffc26a00, 0xffa8560f, 0xffd48a30, 0xff8f4a14 },
          0xff2b2118, 0xffe6d8b8, 0.0f,
          dialKnob, softButton, serifFont, 1.25f, paperPattern },

        // Dune: a sun-baked dusk. Dark rust-brown sand, spice orange and gold, and the blue of Fremen eyes against it.
        { "Dune",
          0xff1a0f08, 0xff2b1a0e, 0xff6b4423, 0xfff2d9a8,
          0xffff9a3c, 0xffe8b04a, 0xffe0603f, 0xff4fb8ff, 0xffc79ad0, 0xff6f9fd8,
          { 0xffe8b04a, 0xffd48a3a, 0xfff0cf80 },
          { 0xff4fb8ff, 0xff2e8fd6, 0xff9ad4f2 },
          { 0xffc79ad0, 0xffa874b8, 0xffe0c4e8 },
          { 0xffe0603f, 0xffbf4528, 0xffff9a7a },
          { 0xff9cc47a, 0xff739e58, 0xffc4e0a8 },
          { 0xffff9a3c, 0xffe07a22, 0xffffc280, 0xffc9611a },
          0xff140a05, 0xff3d2614, 0.25f,
          glowKnob, softButton, sansFont, 1.15f, dunePattern },

        // Sith: near-black with a blood-red saber, ember orange, dark-side violet and cold steel.
        { "Sith",
          0xff0a0506, 0xff170a0c, 0xff5a1a1e, 0xfff0d8d8,
          0xffff2a35, 0xffff8a3a, 0xffff4a5a, 0xffb060ff, 0xff8a3aff, 0xff7a7aa0,
          { 0xffff3a3a, 0xffd82a2a, 0xffff7a6a },
          { 0xffb0b8d0, 0xff8a94b0, 0xffd8dcea },
          { 0xffb060ff, 0xff8a3aff, 0xffd09aff },
          { 0xffff2a5a, 0xffd81a48, 0xffff7a98 },
          { 0xffff8a3a, 0xffd86a22, 0xffffb078 },
          { 0xffff5a2a, 0xffd83a1a, 0xffff8a68, 0xffa82a14 },
          0xff050203, 0xff2a1014, 0.35f,
          tickKnob, padButton, monoFont, 1.2f, saberPattern },

        // Glass: frosted panes over a pale, bright ground with soft coloured light blooming behind them.
        { "Glass",
          0xffdfe9f2, 0xfff2f8fc, 0xff9db4c8, 0xff1b2a38,
          0xff1f6ae0, 0xffc2740a, 0xffd2384e, 0xff0a8a9a, 0xff7a52d8, 0xff3a63d0,
          { 0xffd2661a, 0xffb08400, 0xffd24a4a },
          { 0xff0a8a9a, 0xff1a7ab8, 0xff3a9ab0 },
          { 0xff7a52d8, 0xff5f3ac0, 0xff9a7ae8 },
          { 0xffd2384e, 0xffb02a40, 0xffe0586a },
          { 0xff1f9a55, 0xff187a42, 0xff3ab070 },
          { 0xffd27200, 0xffb05a10, 0xffe0902e, 0xff9a4a14 },
          0xff1c2832, 0xffe4eef6, 0.0f,
          dialKnob, pillButton, sansFont, 1.2f, glassPattern },

        // Water: the deep end of a sunlit sea. Dark blue-green, aqua light, coral and gold.
        { "Water",
          0xff04161f, 0xff0a2a3a, 0xff1f6a80, 0xffd8f6ff,
          0xff3ae0d0, 0xffffd479, 0xffff8a7a, 0xff5ad8ff, 0xff9a8aff, 0xff4a90ff,
          { 0xffff8a6a, 0xffffc07a, 0xffffa89a },
          { 0xff3ae0d0, 0xff1ab8c8, 0xff8af0e6 },
          { 0xff9a8aff, 0xff7a6ae0, 0xffc4baff },
          { 0xffff6a8a, 0xffd84a6a, 0xffff9ab0 },
          { 0xff5af0a0, 0xff3ac880, 0xffa0ffd0 },
          { 0xffffc05a, 0xffe8a03a, 0xffffd890, 0xffc98020 },
          0xff031018, 0xff1c4a5c, 0.0f,
          glowKnob, softButton, sansFont, 1.15f, waterPattern },
    };
    inline constexpr int numSkins = (int) (sizeof (skins) / sizeof (skins[0]));

    inline juce::Colour background, box, boxOutline, text;
    inline juce::Colour phosphor, amber, glitch, cyan, purple, blue;
    inline juce::Colour keyBlack, keyWhite;
    inline float overlayStrength = 1.0f;
    inline int currentSkin = -1;

    inline const Skin& skin() { return skins[juce::jlimit (0, numSkins - 1, currentSkin)]; }

    inline void applySkin (int index)
    {
        currentSkin = juce::jlimit (0, numSkins - 1, index);
        const auto& k = skins[currentSkin];
        background = juce::Colour (k.background);  box = juce::Colour (k.box);
        boxOutline = juce::Colour (k.boxOutline);  text = juce::Colour (k.text);
        phosphor = juce::Colour (k.phosphor);      amber = juce::Colour (k.amber);
        glitch = juce::Colour (k.glitch);          cyan = juce::Colour (k.cyan);
        purple = juce::Colour (k.purple);          blue = juce::Colour (k.blue);
        keyBlack = juce::Colour (k.keyBlack);      keyWhite = juce::Colour (k.keyWhite);
        overlayStrength = k.overlay;
    }

    // The chosen skin is a user preference shared by every instance, so it lives in a small file, not in the session.
    inline juce::File skinFile()
    {
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                   .getChildFile ("Ancient Synth").getChildFile ("skin.txt");
    }

    inline int loadSkinChoice()
    {
        const auto file = skinFile();
        return file.existsAsFile() ? juce::jlimit (0, numSkins - 1, file.loadFileAsString().trim().getIntValue()) : 0;
    }

    inline void saveSkinChoice (int index)
    {
        const auto file = skinFile();
        file.getParentDirectory().createDirectory();
        file.replaceWithText (juce::String (index));
    }

    // Applies the saved skin the first time anything asks for colours.
    inline void ensureSkin()
    {
        if (currentSkin < 0)
            applySkin (loadSkinChoice());
    }

    // Waves are warm (amber, orange, gold); filters are cool (teal, cyan, pale aqua).
    inline juce::Colour waveColour (int wave)   { return juce::Colour (skin().wave[wave % 3]); }
    inline juce::Colour filterColour (int i)    { return juce::Colour (skin().filter[i % 3]); }
    // LFOs, 1 to 3: tones of purple. Random sources: tones of red. ADSRs: tones of green. Macros, 1 to 4: tones of orange.
    inline juce::Colour lfoColour (int i)       { return juce::Colour (skin().lfo[i % 3]); }
    inline juce::Colour randomColour (int i)    { return juce::Colour (skin().random[i % 3]); }
    inline juce::Colour adsrColour (int i)      { return juce::Colour (skin().adsr[i % 3]); }
    inline juce::Colour macroColour (int i)     { return juce::Colour (skin().macro[i % 4]); }

    // A panel surface: flat on CRT; a ruled-paper gradient on Paper; a sunlit slope with sand ripples on Dune.
    // `base` is the flat colour the panel would have had.
    inline void fillSurface (juce::Graphics& g, juce::Rectangle<float> b, juce::Colour base)
    {
        const int kind = skin().pattern;
        if (kind == flatPattern)
        {
            g.setColour (base);
            g.fillRect (b);
            return;
        }

        g.saveState();
        g.reduceClipRegion (b.getSmallestIntegerContainer());
        if (kind == paperPattern)
        {
            g.setGradientFill (juce::ColourGradient (base.brighter (0.05f), b.getTopLeft(),
                                                     base.interpolatedWith (juce::Colour (0xffd8c49a), 0.35f), b.getBottomRight(), false));
            g.fillRect (b);
            g.setColour (juce::Colour (0xff5a7aa8).withAlpha (0.10f));   // faint blue ruled lines
            for (float y = b.getY() + 7.0f; y < b.getBottom(); y += 9.0f)
                g.drawHorizontalLine ((int) y, b.getX(), b.getRight());
        }
        else if (kind == glassPattern)
        {
            // Frosted glass: a milky gradient, a diagonal sheen across the upper left and a bright top edge.
            g.setGradientFill (juce::ColourGradient (base.brighter (0.04f), b.getX(), b.getY(),
                                                     base.interpolatedWith (juce::Colour (0xffc4d8ea), 0.45f), b.getX(), b.getBottom(), false));
            g.fillRect (b);
            juce::Path sheen;
            sheen.addTriangle (b.getX(), b.getY(), b.getX() + b.getWidth() * 0.7f, b.getY(), b.getX(), b.getY() + b.getHeight() * 0.7f);
            g.setColour (juce::Colours::white.withAlpha (0.32f));
            g.fillPath (sheen);
            g.setColour (juce::Colours::white.withAlpha (0.9f));
            g.drawHorizontalLine ((int) b.getY(), b.getX(), b.getRight());
        }
        else if (kind == waterPattern)
        {
            // Light filters down from the top; slow ripples run across.
            g.setGradientFill (juce::ColourGradient (base.interpolatedWith (juce::Colour (0xff3ae0d0), 0.16f), b.getX(), b.getY(),
                                                     base.darker (0.3f), b.getX(), b.getBottom(), false));
            g.fillRect (b);
            g.setColour (juce::Colour (0xff8af0e6).withAlpha (0.06f));
            for (float y = b.getY() + 6.0f; y < b.getBottom() + 10.0f; y += 11.0f)
            {
                juce::Path wave;
                wave.startNewSubPath (b.getX(), y);
                for (float x = b.getX(); x <= b.getRight(); x += 5.0f)
                    wave.lineTo (x, y + 3.0f * std::sin (x * 0.05f + y * 0.2f));
                g.strokePath (wave, juce::PathStrokeType (1.2f));
            }
        }
        else if (kind == saberPattern)
        {
            // A dark panel lit from one edge by the saber colour, with fine vertical hologram lines.
            const auto glow = phosphor;
            g.setGradientFill (juce::ColourGradient (base.interpolatedWith (glow, 0.10f), b.getX(), b.getY(),
                                                     base.darker (0.2f), b.getRight(), b.getBottom(), false));
            g.fillRect (b);
            g.setColour (glow.withAlpha (0.05f));
            for (float x = b.getX() + 3.0f; x < b.getRight(); x += 5.0f)
                g.drawVerticalLine ((int) x, b.getY(), b.getBottom());
        }
        else
        {
            g.setGradientFill (juce::ColourGradient (base.brighter (0.10f), b.getTopLeft(),
                                                     base.darker (0.25f), b.getBottomLeft(), false));
            g.fillRect (b);
            g.setColour (juce::Colour (0xffe8b04a).withAlpha (0.045f));   // wind ripples in the sand
            for (float y = b.getY() + 4.0f; y < b.getBottom() + 12.0f; y += 7.0f)
            {
                juce::Path ripple;
                ripple.startNewSubPath (b.getX(), y);
                for (float x = b.getX(); x <= b.getRight(); x += 6.0f)
                    ripple.lineTo (x, y + 2.5f * std::sin (x * 0.07f + y * 0.35f));
                g.strokePath (ripple, juce::PathStrokeType (1.0f));
            }
        }
        g.restoreState();
    }

    // The window behind everything.
    inline void paintBackdrop (juce::Graphics& g, juce::Rectangle<float> b)
    {
        const int kind = skin().pattern;
        if (kind == flatPattern)
        {
            g.fillAll (background);
            return;
        }

        if (kind == paperPattern)
        {
            // A warm pool of light in the middle, darkening to old, sun-stained edges, over a pale graph grid.
            g.setGradientFill (juce::ColourGradient (background.brighter (0.06f), b.getCentre(),
                                                     background.interpolatedWith (juce::Colour (0xffb89c68), 0.55f),
                                                     b.getTopLeft(), true));
            g.fillRect (b);
            g.setColour (juce::Colour (0xff7a8aa0).withAlpha (0.10f));
            for (float x = 0.0f; x < b.getWidth(); x += 24.0f)
                g.drawVerticalLine ((int) x, 0.0f, b.getHeight());
            for (float y = 0.0f; y < b.getHeight(); y += 24.0f)
                g.drawHorizontalLine ((int) y, 0.0f, b.getWidth());
            return;
        }

        if (kind == glassPattern)
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffeaf2fa), 0.0f, 0.0f,
                                                     juce::Colour (0xffc9dbee), b.getWidth(), b.getHeight(), false));
            g.fillRect (b);
            // Soft blooms of coloured light behind the panes.
            struct Bloom { float x, y, r; juce::uint32 c; };
            const Bloom blooms[] = { { 0.12f, 0.18f, 0.35f, 0xff7ab4ff }, { 0.85f, 0.10f, 0.30f, 0xffc09aff },
                                     { 0.60f, 0.55f, 0.32f, 0xff7ae0d0 }, { 0.10f, 0.85f, 0.30f, 0xffffc09a },
                                     { 0.92f, 0.88f, 0.34f, 0xff9ab4ff } };
            for (const auto& m : blooms)
            {
                const auto c = juce::Point<float> (m.x * b.getWidth(), m.y * b.getHeight());
                g.setGradientFill (juce::ColourGradient (juce::Colour (m.c).withAlpha (0.55f), c,
                                                         juce::Colour (m.c).withAlpha (0.0f), c.translated (m.r * b.getWidth(), 0.0f), true));
                g.fillRect (b);
            }
            return;
        }

        if (kind == waterPattern)
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0b4a5c), 0.0f, 0.0f,
                                                     juce::Colour (0xff020c14), 0.0f, b.getHeight(), false));
            g.fillRect (b);
            // Caustics: crossing ripple bands of light.
            for (int layer = 0; layer < 6; ++layer)
            {
                juce::Path band;
                const float y0 = b.getHeight() * (0.08f + 0.17f * (float) layer);
                band.startNewSubPath (0.0f, y0);
                for (float x = 0.0f; x <= b.getWidth() + 8.0f; x += 8.0f)
                    band.lineTo (x, y0 + 16.0f * std::sin (x * 0.006f * (float) (1 + layer % 3) + (float) layer * 1.7f)
                                       + 6.0f * std::sin (x * 0.021f + (float) layer));
                g.setColour (juce::Colour (0xff8af0e6).withAlpha (0.07f - 0.008f * (float) layer));
                g.strokePath (band, juce::PathStrokeType (10.0f - (float) layer));
            }
            // Bubbles, fixed so they do not shimmer on every repaint.
            juce::Random r (11);
            for (int i = 0; i < 40; ++i)
            {
                const float d = 4.0f + 14.0f * r.nextFloat() * r.nextFloat();
                const auto c = juce::Point<float> (r.nextFloat() * b.getWidth(), r.nextFloat() * b.getHeight());
                g.setColour (juce::Colour (0xffa8f4ff).withAlpha (0.10f));
                g.drawEllipse (juce::Rectangle<float> (d, d).withCentre (c), 1.0f);
                g.setColour (juce::Colour (0xffa8f4ff).withAlpha (0.05f));
                g.fillEllipse (juce::Rectangle<float> (d * 0.3f, d * 0.3f).withCentre (c.translated (-d * 0.2f, -d * 0.2f)));
            }
            return;
        }

        if (kind == saberPattern)
        {
            // Dark space, a saber-coloured haze rising from the bottom edge and a hex-ish grid fading out upwards.
            g.setGradientFill (juce::ColourGradient (background.darker (0.3f), 0.0f, 0.0f,
                                                     background.interpolatedWith (phosphor, 0.18f), 0.0f, b.getHeight(), false));
            g.fillRect (b);
            for (float y = 0.0f; y < b.getHeight(); y += 20.0f)
            {
                g.setColour (phosphor.withAlpha (0.10f * (y / b.getHeight())));
                g.drawHorizontalLine ((int) y, 0.0f, b.getWidth());
            }
            for (float x = 0.0f; x < b.getWidth(); x += 20.0f)
            {
                g.setGradientFill (juce::ColourGradient (phosphor.withAlpha (0.0f), x, 0.0f,
                                                         phosphor.withAlpha (0.10f), x, b.getHeight(), false));
                g.fillRect (x, 0.0f, 1.0f, b.getHeight());
            }
            // The blade: a bright core with a soft halo along the very bottom.
            for (float w : { 18.0f, 10.0f, 4.0f })
            {
                g.setColour (phosphor.withAlpha (w > 5.0f ? 0.10f : 0.55f));
                g.fillRect (0.0f, b.getHeight() - w, b.getWidth(), w);
            }
            return;
        }

        // Dune: dusk sky fading to a hot horizon, with layered ridges rolling across the bottom.
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1c1022), 0.0f, 0.0f,
                                                 juce::Colour (0xff3a1c0c), 0.0f, b.getHeight() * 0.75f, false));
        g.fillRect (b);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0x00ff9a3c), 0.0f, b.getHeight() * 0.45f,
                                                 juce::Colour (0x40ff7a22), 0.0f, b.getHeight(), false));
        g.fillRect (b);
        const juce::uint32 ridge[] = { 0xff2c1709, 0xff231207, 0xff1a0f08 };
        for (int layer = 0; layer < 3; ++layer)
        {
            const float base = b.getHeight() * (0.72f + 0.10f * (float) layer);
            const float amp = 26.0f - 6.0f * (float) layer;
            juce::Path dune;
            dune.startNewSubPath (0.0f, b.getHeight());
            for (float x = 0.0f; x <= b.getWidth() + 8.0f; x += 8.0f)
                dune.lineTo (x, base + amp * std::sin (x * 0.004f * (float) (layer + 1) + (float) layer * 2.0f)
                                    + 0.4f * amp * std::sin (x * 0.013f + (float) layer));
            dune.lineTo (b.getWidth(), b.getHeight());
            dune.closeSubPath();
            g.setColour (juce::Colour (ridge[layer]));
            g.fillPath (dune);
            g.setColour (juce::Colour (0xffff9a3c).withAlpha (0.10f));   // a rim of low sunlight on each crest
            g.strokePath (dune, juce::PathStrokeType (1.2f));
        }
    }

    // Every text size in the interface goes through this, so the whole UI's type can be scaled in one place.
    inline juce::Font mono (float size, bool bold = true)
    {
        const auto& k = skin();
        const auto name = k.font == serifFont ? juce::Font::getDefaultSerifFontName()
                        : k.font == sansFont  ? juce::Font::getDefaultSansSerifFontName()
                                              : juce::Font::getDefaultMonospacedFontName();
        return juce::Font (juce::FontOptions (name, size * k.fontScale, bold ? juce::Font::bold : juce::Font::plain));
    }

    // A folder-style tab: the selected one is filled in its colour with an accent bar on top, the others are
    // dim. The colour comes from buttonOnColourId, so each tab keeps its own hue.
    class TabButton : public juce::TextButton
    {
    public:
        TabButton() { setClickingTogglesState (false); }

        void paintButton (juce::Graphics& g, bool highlighted, bool) override
        {
            const bool on = getToggleState();
            const auto accent = findColour (juce::TextButton::buttonOnColourId).brighter (0.9f);
            auto r = getLocalBounds().toFloat().withTrimmedBottom (on ? 0.0f : 2.0f);

            juce::Path p;
            p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), 6.0f, 6.0f, true, true, false, false);
            g.setColour (on ? findColour (juce::TextButton::buttonOnColourId)
                            : ancient::theme::box.darker (0.2f).interpolatedWith (accent, highlighted ? 0.18f : 0.0f));
            g.fillPath (p);
            g.setColour (on ? accent : ancient::theme::boxOutline);
            g.strokePath (p, juce::PathStrokeType (1.0f));
            if (on)
                g.fillRect (r.getX() + 4.0f, r.getY(), r.getWidth() - 8.0f, 3.0f);

            // The selected fill is a darkened accent, so on a light skin the skin's dark text vanishes into it:
            // pick whichever of light or dark reads against the fill.
            const auto ink = ancient::theme::text;
            g.setColour (on ? findColour (juce::TextButton::buttonOnColourId).contrasting (1.0f) : ink.withAlpha (0.65f));
            g.setFont (mono (13.0f));
            g.drawText (getButtonText(), getLocalBounds().withTrimmedTop (3), juce::Justification::centred);
        }
    };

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
            if (skin().button != padButton)
            {
                drawRoundToggle (g, button, on, highlighted);
                return;
            }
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

        // Paper and Dune: the same pad, rounded (a pill if the skin asks for one), with a round lamp. Pills also glow when on.
        void drawRoundToggle (juce::Graphics& g, juce::ToggleButton& button, bool on, bool highlighted)
        {
            const auto accent = button.findColour (juce::ToggleButton::tickColourId);
            const auto b = button.getLocalBounds().toFloat().reduced (3.0f);
            const bool pill = skin().button == pillButton;
            const float r = pill ? juce::jmin (b.getWidth(), b.getHeight()) * 0.5f : 5.0f;

            if (on && pill)
                for (float grow : { 4.0f, 2.0f })
                {
                    g.setColour (accent.withAlpha (0.18f));
                    g.fillRoundedRectangle (b.expanded (grow), r + grow);
                }

            g.setColour (on ? accent : box);
            g.fillRoundedRectangle (b, r);
            g.setColour (on ? accent : boxOutline.brighter (highlighted ? 0.6f : 0.3f));
            g.drawRoundedRectangle (b, r, 1.8f);

            const bool wide = b.getWidth() > b.getHeight() * 1.4f;
            const auto lamp = juce::Rectangle<float> (9.0f, 9.0f).withCentre (
                wide ? juce::Point<float> (b.getX() + b.getHeight() * 0.5f, b.getCentreY())
                     : juce::Point<float> (b.getCentreX(), b.getY() + b.getHeight() * 0.3f));
            g.setColour (on ? background : boxOutline.brighter (0.4f));
            g.fillEllipse (lamp);

            g.setFont (mono (13.0f));
            g.setColour (on ? background : text.withAlpha (0.6f));
            g.drawText (on ? "ON" : "OFF",
                        wide ? b.withTrimmedLeft (b.getHeight()) : b.withTrimmedTop (b.getHeight() * 0.45f),
                        juce::Justification::centred, false);
        }

        // Tabs and small buttons. CRT keeps JUCE's square buttons.
        void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour& backgroundColour,
                                   bool highlighted, bool down) override
        {
            if (skin().button == padButton)
            {
                LookAndFeel_V4::drawButtonBackground (g, button, backgroundColour, highlighted, down);
                return;
            }

            const auto b = button.getLocalBounds().toFloat().reduced (0.5f);
            const float r = skin().button == pillButton ? b.getHeight() * 0.5f : 4.0f;
            const bool on = button.getToggleState();
            auto fill = backgroundColour.withMultipliedAlpha (button.isEnabled() ? 1.0f : 0.5f);
            if (down || highlighted)
                fill = fill.brighter (down ? 0.25f : 0.12f);

            g.setColour (fill);
            g.fillRoundedRectangle (b, r);
            g.setColour (on ? text.withAlpha (0.7f) : boxOutline.brighter (highlighted ? 0.5f : 0.2f));
            g.drawRoundedRectangle (b, r, 1.4f);
        }

        juce::Font getTextButtonFont (juce::TextButton& button, int height) override
        {
            return skin().button == padButton ? LookAndFeel_V4::getTextButtonFont (button, height) : mono (12.0f);
        }

        void drawComboBox (juce::Graphics& g, int width, int height, bool down, int bx, int by, int bw, int bh,
                           juce::ComboBox& box_) override
        {
            if (skin().button == padButton)
            {
                LookAndFeel_V4::drawComboBox (g, width, height, down, bx, by, bw, bh, box_);
                return;
            }

            const auto b = juce::Rectangle<float> ((float) width, (float) height).reduced (0.5f);
            const float r = skin().button == pillButton ? b.getHeight() * 0.5f : 4.0f;
            g.setColour (box_.findColour (juce::ComboBox::backgroundColourId));
            g.fillRoundedRectangle (b, r);
            g.setColour (box_.findColour (juce::ComboBox::outlineColourId));
            g.drawRoundedRectangle (b, r, 1.4f);

            const auto arrow = juce::Rectangle<float> (9.0f, 5.0f).withCentre ({ (float) width - 14.0f, (float) height * 0.5f });
            juce::Path chevron;
            chevron.startNewSubPath (arrow.getTopLeft());
            chevron.lineTo (arrow.getCentreX(), arrow.getBottom());
            chevron.lineTo (arrow.getTopRight());
            g.setColour (box_.findColour (juce::ComboBox::arrowColourId));
            g.strokePath (chevron, juce::PathStrokeType (1.8f));
        }

        juce::Font getComboBoxFont (juce::ComboBox&) override { return mono (14.0f); }
        juce::Font getPopupMenuFont() override { return mono (14.0f); }

        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                               float sliderPos, float startAngle, float endAngle,
                               juce::Slider& slider) override
        {
            switch (skin().knob)
            {
                case dialKnob: drawDialKnob (g, x, y, width, height, sliderPos, startAngle, endAngle, slider); return;
                case glowKnob: drawGlowKnob (g, x, y, width, height, sliderPos, startAngle, endAngle, slider); return;
                default:       drawTickKnob (g, x, y, width, height, sliderPos, startAngle, endAngle, slider); return;
            }
        }

        // Paper: a hardware dial. A thin track with the value drawn over it, and a round cap with a pointer line.
        void drawDialKnob (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle, juce::Slider& slider)
        {
            auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
            const auto centre = bounds.getCentre();
            const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
            const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
            const float angle = startAngle + sliderPos * (endAngle - startAngle);
            const float trackRadius = radius * 0.9f;

            juce::Path track, value;
            track.addCentredArc (centre.x, centre.y, trackRadius, trackRadius, 0.0f, startAngle, endAngle, true);
            value.addCentredArc (centre.x, centre.y, trackRadius, trackRadius, 0.0f, startAngle, angle, true);
            g.setColour (boxOutline.withAlpha (0.6f));
            g.strokePath (track, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (accent);
            g.strokePath (value, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            const float cap = radius * 0.66f;
            g.setColour (text.withAlpha (0.12f));
            g.fillEllipse (juce::Rectangle<float> (cap * 2.0f, cap * 2.0f).withCentre (centre + juce::Point<float> (0.0f, 1.5f)));
            g.setColour (box.brighter (0.25f));
            g.fillEllipse (juce::Rectangle<float> (cap * 2.0f, cap * 2.0f).withCentre (centre));
            g.setColour (boxOutline);
            g.drawEllipse (juce::Rectangle<float> (cap * 2.0f, cap * 2.0f).withCentre (centre), 1.2f);
            g.setColour (text);
            g.drawLine (juce::Line<float> (centre.getPointOnCircumference (cap * 0.25f, angle),
                                           centre.getPointOnCircumference (cap * 0.9f, angle)), 2.5f);
        }

        // Dune: a thick glowing arc and a bright dot, with no cap.
        void drawGlowKnob (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle, juce::Slider& slider)
        {
            auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (6.0f);
            const auto centre = bounds.getCentre();
            const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
            const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
            const float angle = startAngle + sliderPos * (endAngle - startAngle);
            const float arcRadius = radius * 0.82f;

            juce::Path track, value;
            track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
            value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, angle, true);
            const auto round = juce::PathStrokeType::rounded;

            g.setColour (boxOutline.withAlpha (0.7f));
            g.strokePath (track, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, round));
            for (float w : { 14.0f, 10.0f })
            {
                g.setColour (accent.withAlpha (0.12f));
                g.strokePath (value, juce::PathStrokeType (w, juce::PathStrokeType::curved, round));
            }
            g.setColour (accent);
            g.strokePath (value, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, round));

            const auto tip = centre.getPointOnCircumference (arcRadius, angle);
            g.setColour (text);
            g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre (tip));
            g.setColour (accent.withAlpha (0.9f));
            g.fillEllipse (juce::Rectangle<float> (radius * 0.3f, radius * 0.3f).withCentre (centre));
        }

        // CRT: a ring of ticks and a block pointer.
        void drawTickKnob (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle, juce::Slider& slider)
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

    // The frame of a header chip. CRT: a square box with a double border. Paper and Dune: a rounded card with an accent rule
    // along its foot.
    inline void drawHeaderFrame (juce::Graphics& g, juce::Rectangle<float> b, juce::Colour accent)
    {
        switch (skin().button)
        {
            case softButton:
            {
                g.setColour (box);
                g.fillRoundedRectangle (b, 4.0f);
                g.setColour (boxOutline);
                g.drawRoundedRectangle (b, 4.0f, 1.0f);
                g.setColour (accent.withAlpha (0.35f));
                g.drawRoundedRectangle (b.reduced (3.0f), 2.0f, 0.8f);   // a fine inner rule, like letterpress
                g.setColour (accent);
                g.fillRoundedRectangle (b.withTrimmedTop (b.getHeight() - 3.0f).reduced (6.0f, 0.0f), 1.5f);
                break;
            }
            case pillButton:
            {
                const float r = b.getHeight() * 0.5f;
                for (float grow : { 3.0f, 1.5f })
                {
                    g.setColour (accent.withAlpha (0.14f));
                    g.drawRoundedRectangle (b.expanded (grow * 0.5f), r + grow * 0.5f, grow);
                }
                g.setColour (box);
                g.fillRoundedRectangle (b, r);
                g.setColour (accent.withAlpha (0.9f));
                g.drawRoundedRectangle (b, r, 1.6f);
                break;
            }
            default:
                g.setColour (box);
                g.fillRect (b);
                g.setColour (boxOutline);
                g.drawRect (b, 1.0f);
                g.setColour (accent.withAlpha (0.55f));
                g.drawRect (b.reduced (4.0f), 1.0f);
                break;
        }
    }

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
            drawHeaderFrame (g, getLocalBounds().toFloat().reduced (1.0f), accent_);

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
            drawHeaderFrame (g, getLocalBounds().toFloat().reduced (1.0f), phosphor);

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
            const float strength = overlayStrength;
            if (strength <= 0.0f)
                return;

            // Vignette: darker towards the corners.
            juce::ColourGradient vignette (juce::Colours::transparentBlack, b.getCentre().toFloat(),
                                           juce::Colours::black.withAlpha (0.55f * strength), b.getBottomRight().toFloat(),
                                           true);
            g.setGradientFill (vignette);
            g.fillRect (b);

            // Scanlines, flickering slightly.
            g.setColour (juce::Colours::black.withAlpha (flicker * strength));
            for (int y = 0; y < b.getHeight(); y += 3)
                g.fillRect (0, y, b.getWidth(), 1);

            // Occasional rolling bar, like a bad CRT refresh.
            if (random.nextFloat() < 0.04f)
            {
                g.setColour (phosphor.withAlpha (0.05f * strength));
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
