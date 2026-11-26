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
        float radius;    // corner radius of the panels, 0 for square corners
        const char* typeface; // preferred typefaces, comma separated; the first one installed is used (null: the generic family)
        bool bold;       // text is bold (CRT, Paper); off for a lighter face
        float chamfer;   // size of the cut corners of the panels (top left and bottom right; negative: top right and bottom left), 0 for none
        float notch;     // radius of the concave ticket-corner notches of the panels, 0 for none
    };

    enum KnobStyle   { tickKnob, dialKnob, glowKnob, bubbleKnob, sunKnob, bladeKnob, lensKnob, gaugeKnob };
    enum ButtonStyle { padButton, softButton, pillButton, chiselButton, slashButton, glassButton, stampButton };
    enum FontKind    { monoFont, serifFont, sansFont };
    enum PatternKind { flatPattern, paperPattern, desertPattern, emberPattern, glassPattern, waterPattern };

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
          tickKnob, padButton, monoFont, 1.2f, flatPattern, 0.0f, nullptr, true, 0.0f, 0.0f },

        // Desert: carved sandstone and hammered brass under a low orange sun. Slabs with cut corners and engraved rules,
        // brass sundial knobs ringed with jewels, chiselled buttons, and an engraver's capitals.
        { "Desert",
          0xff1a0f08, 0xff2b1a0e, 0xff7a5028, 0xfff2d9a8,
          0xffff9a3c, 0xffe8b04a, 0xffe0603f, 0xff4fb8ff, 0xffc79ad0, 0xff6f9fd8,
          { 0xffe8b04a, 0xffd48a3a, 0xfff0cf80 },
          { 0xff4fb8ff, 0xff2e8fd6, 0xff9ad4f2 },
          { 0xffc79ad0, 0xffa874b8, 0xffe0c4e8 },
          { 0xffe0603f, 0xffbf4528, 0xffff9a7a },
          { 0xff9cc47a, 0xff739e58, 0xffc4e0a8 },
          { 0xffff9a3c, 0xffe07a22, 0xffffc280, 0xffc9611a },
          0xff140a05, 0xff3d2614, 0.0f,
          sunKnob, chiselButton, sansFont, 1.0f, desertPattern, 0.0f, "Copperplate,Copperplate Gothic Light,Optima,Gill Sans,Trebuchet MS", false, 10.0f, 0.0f },

        // Ember: near-black with blood red, ember orange, violet and cold steel.
        { "Ember",
          0xff0a0506, 0xff170a0c, 0xff5a1a1e, 0xfff0d8d8,
          0xffff2a35, 0xffff8a3a, 0xffff4a5a, 0xffb060ff, 0xff8a3aff, 0xff7a7aa0,
          { 0xffff3a3a, 0xffd82a2a, 0xffff7a6a },
          { 0xffb0b8d0, 0xff8a94b0, 0xffd8dcea },
          { 0xffb060ff, 0xff8a3aff, 0xffd09aff },
          { 0xffff2a5a, 0xffd81a48, 0xffff7a98 },
          { 0xffff8a3a, 0xffd86a22, 0xffffb078 },
          { 0xffff5a2a, 0xffd83a1a, 0xffff8a68, 0xffa82a14 },
          0xff050203, 0xff2a1014, 0.0f,
          bladeKnob, slashButton, sansFont, 1.3f, emberPattern, 0.0f, "DIN Condensed,Bahnschrift,Arial Narrow,Impact", true, -14.0f, 0.0f },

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
          lensKnob, glassButton, sansFont, 1.12f, glassPattern, 9.0f, "Helvetica Neue,Segoe UI,Avenir Next", false, 0.0f, 0.0f },

        // Water: a lagoon seen from just under the surface. Deep teal, with aqua light, sea-glass and a little coral and sand.
        // Beads for knobs, glossy pills for buttons, a light face, and glassy rounded panels.
        { "Water",
          0xff031a24, 0xff0b3041, 0xff2f8aa0, 0xffe3f8f8,
          0xff5eead4, 0xfff2d49b, 0xffff9e8a, 0xff7fdcff, 0xffa9a4ff, 0xff6aa8ff,
          { 0xffff9e8a, 0xfff2c27a, 0xffffb89a },
          { 0xff5eead4, 0xff39c8d8, 0xff9af2e8 },
          { 0xffa9a4ff, 0xff8a86ec, 0xffcac6ff },
          { 0xffff8aa0, 0xffe0627e, 0xffffb0c0 },
          { 0xff7af0b4, 0xff52cf92, 0xffb0ffd8 },
          { 0xfff2c27a, 0xffe0a455, 0xffffdc9e, 0xffc98a3a },
          0xff03121a, 0xff1f5668, 0.0f,
          bubbleKnob, pillButton, sansFont, 1.12f, waterPattern, 12.0f, "Avenir Next,Avenir,Segoe UI,Helvetica Neue", false, 0.0f, 0.0f },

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
          gaugeKnob, stampButton, serifFont, 1.15f, paperPattern, 0.0f, "Baskerville,Hoefler Text,Palatino,Palatino Linotype,Georgia", false, 0.0f, 7.0f },
    };
    inline constexpr int numSkins = (int) (sizeof (skins) / sizeof (skins[0]));

    inline juce::Colour background, box, boxOutline, text;
    inline juce::Colour phosphor, amber, glitch, cyan, purple, blue;
    inline juce::Colour keyBlack, keyWhite;
    inline float overlayStrength = 1.0f;
    inline int currentSkin = -1;

    inline const Skin& skin() { return skins[juce::jlimit (0, numSkins - 1, currentSkin)]; }

    // True when panels and buttons have plain square corners (the CRT, Ember, Glass and Paper skins).
    inline bool squareCorners() { return skin().radius <= 0.0f && skin().chamfer == 0.0f && skin().notch <= 0.0f; }

    // A rectangle with its top left and bottom right corners cut off, like a carved tablet.
    // A negative cut mirrors it: the top right and bottom left corners are cut instead.
    inline juce::Path chamferPath (juce::Rectangle<float> b, float cut)
    {
        const bool flipped = cut < 0.0f;
        cut = juce::jmin (std::abs (cut), b.getHeight() * 0.35f, b.getWidth() * 0.35f);
        juce::Path p;
        if (! flipped)
        {
            p.startNewSubPath (b.getX() + cut, b.getY());
            p.lineTo (b.getRight(), b.getY());
            p.lineTo (b.getRight(), b.getBottom() - cut);
            p.lineTo (b.getRight() - cut, b.getBottom());
            p.lineTo (b.getX(), b.getBottom());
            p.lineTo (b.getX(), b.getY() + cut);
        }
        else
        {
            p.startNewSubPath (b.getX(), b.getY());
            p.lineTo (b.getRight() - cut, b.getY());
            p.lineTo (b.getRight(), b.getY() + cut);
            p.lineTo (b.getRight(), b.getBottom());
            p.lineTo (b.getX() + cut, b.getBottom());
            p.lineTo (b.getX(), b.getBottom() - cut);
        }
        p.closeSubPath();
        return p;
    }

    // A parallelogram: the top edge is shifted right by `slant`, like a blade.
    inline juce::Path slantPath (juce::Rectangle<float> b, float slant)
    {
        slant = juce::jmin (slant, b.getWidth() * 0.3f);
        juce::Path p;
        p.startNewSubPath (b.getX() + slant, b.getY());
        p.lineTo (b.getRight(), b.getY());
        p.lineTo (b.getRight() - slant, b.getBottom());
        p.lineTo (b.getX(), b.getBottom());
        p.closeSubPath();
        return p;
    }

    // A ticket: a rectangle with a quarter-circle bitten out of each corner.
    inline juce::Path notchPath (juce::Rectangle<float> b, float r)
    {
        r = juce::jmin (r, b.getHeight() * 0.3f, b.getWidth() * 0.3f);
        juce::Path p;
        const float pi = juce::MathConstants<float>::pi;
        auto corner = [&] (float cx, float cy, float from, float to)
        {
            for (int i = 0; i <= 8; ++i)
            {
                const float a = from + (to - from) * (float) i / 8.0f;
                p.lineTo (cx + r * std::cos (a), cy + r * std::sin (a));
            }
        };
        p.startNewSubPath (b.getX() + r, b.getY());
        p.lineTo (b.getRight() - r, b.getY());
        corner (b.getRight(), b.getY(), pi, pi * 0.5f);
        p.lineTo (b.getRight(), b.getBottom() - r);
        corner (b.getRight(), b.getBottom(), pi * 1.5f, pi);
        p.lineTo (b.getX() + r, b.getBottom());
        corner (b.getX(), b.getBottom(), 0.0f, -pi * 0.5f);
        p.lineTo (b.getX(), b.getY() + r);
        corner (b.getX(), b.getY(), pi * 0.5f, 0.0f);
        p.closeSubPath();
        return p;
    }

    // The outline of a panel in the current skin.
    inline juce::Path panelPath (juce::Rectangle<float> b)
    {
        const auto& k = skin();
        juce::Path p;
        if (k.radius > 0.0f)
            p.addRoundedRectangle (b, juce::jmin (k.radius, b.getHeight() * 0.3f, b.getWidth() * 0.3f));
        else if (k.chamfer != 0.0f)
            p = chamferPath (b, k.chamfer);
        else if (k.notch > 0.0f)
            p = notchPath (b, k.notch);
        else
            p.addRectangle (b);
        return p;
    }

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

    // The size of all text, a user preference like the skin. It multiplies every size that goes through mono().
    inline constexpr int numFontSizes = 3;
    inline constexpr const char* fontSizeNames[numFontSizes] = { "Small", "Normal", "Large" };
    inline constexpr float fontSizeScales[numFontSizes] = { 0.88f, 1.0f, 1.15f };
    inline int fontSizeIndex = 1;
    inline bool fontSizeLoaded = false;

    inline juce::File fontSizeFile() { return skinFile().getSiblingFile ("fontsize.txt"); }

    inline void saveFontSizeChoice (int index)
    {
        const auto file = fontSizeFile();
        file.getParentDirectory().createDirectory();
        file.replaceWithText (juce::String (index));
    }

    inline void applyFontSize (int index) { fontSizeIndex = juce::jlimit (0, numFontSizes - 1, index); fontSizeLoaded = true; }

    // Applies the saved skin and font size the first time anything asks for colours or text.
    inline void ensureSkin()
    {
        if (currentSkin < 0)
            applySkin (loadSkinChoice());
        if (! fontSizeLoaded)
        {
            const auto file = fontSizeFile();
            applyFontSize (file.existsAsFile() ? file.loadFileAsString().trim().getIntValue() : 1);
        }
    }

    // Waves are warm (amber, orange, gold); filters are cool (teal, cyan, pale aqua).
    inline juce::Colour waveColour (int wave)   { return juce::Colour (skin().wave[wave % 3]); }
    inline juce::Colour filterColour (int i)    { return juce::Colour (skin().filter[i % 3]); }
    // LFOs, 1 to 3: tones of purple. Random sources: tones of red. ADSRs: tones of green. Macros, 1 to 4: tones of orange.
    inline juce::Colour lfoColour (int i)       { return juce::Colour (skin().lfo[i % 3]); }
    inline juce::Colour randomColour (int i)    { return juce::Colour (skin().random[i % 3]); }
    inline juce::Colour adsrColour (int i)      { return juce::Colour (skin().adsr[i % 3]); }
    inline juce::Colour macroColour (int i)     { return juce::Colour (skin().macro[i % 4]); }

    // A panel surface: flat on CRT; a ruled-paper gradient on Paper; a sunlit slope with sand ripples on Desert.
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
        if (! squareCorners())
            g.reduceClipRegion (panelPath (b));
        if (kind == paperPattern)
        {
            // Printed paper: a warm gradient, ruled lines, fibres in the stock, and a hairline printed border inside the edge.
            g.setGradientFill (juce::ColourGradient (base.brighter (0.05f), b.getTopLeft(),
                                                     base.interpolatedWith (juce::Colour (0xffd8c49a), 0.35f), b.getBottomRight(), false));
            g.fillRect (b);
            g.setColour (juce::Colour (0xff5a7aa8).withAlpha (0.09f));   // faint blue ruled lines
            for (float y = b.getY() + 7.0f; y < b.getBottom(); y += 9.0f)
                g.drawHorizontalLine ((int) y, b.getX(), b.getRight());

            juce::Random rnd ((int) b.getWidth() * 13 + (int) b.getHeight());
            const int fibres = juce::jmin (160, (int) (b.getWidth() * b.getHeight() / 500.0f));
            for (int i = 0; i < fibres; ++i)
            {
                const float px = b.getX() + b.getWidth() * rnd.nextFloat(), py = b.getY() + b.getHeight() * rnd.nextFloat();
                const float len = 3.0f + 7.0f * rnd.nextFloat(), ang = rnd.nextFloat() * 6.28f;
                g.setColour (((i & 1) != 0 ? juce::Colour (0xff8c6a3a) : juce::Colours::white).withAlpha (0.06f + 0.06f * rnd.nextFloat()));
                g.drawLine (px, py, px + len * std::cos (ang), py + len * std::sin (ang), 0.7f);
            }

            g.setColour (text.withAlpha (0.30f));
            g.strokePath (notchPath (b.reduced (3.5f), juce::jmax (2.0f, skin().notch - 3.0f)), juce::PathStrokeType (0.8f));
        }
        else if (kind == glassPattern)
        {
            // Frosted glass: a milky gradient, a soft sheen across the upper left, a bright rim just inside the edge
            // and a faint shadow gathering at the foot.
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.82f), b.getX(), b.getY(),
                                                     base.interpolatedWith (juce::Colour (0xffc4d8ea), 0.55f).withAlpha (0.9f), b.getX(), b.getBottom(), false));
            g.fillRect (b);
            juce::Path sheen;
            sheen.startNewSubPath (b.getX(), b.getY());
            sheen.lineTo (b.getX() + b.getWidth() * 0.75f, b.getY());
            sheen.quadraticTo (b.getX() + b.getWidth() * 0.3f, b.getY() + b.getHeight() * 0.3f, b.getX(), b.getY() + b.getHeight() * 0.65f);
            sheen.closeSubPath();
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.55f), b.getX(), b.getY(),
                                                     juce::Colours::white.withAlpha (0.0f), b.getX() + b.getWidth() * 0.6f, b.getY() + b.getHeight() * 0.6f, false));
            g.fillPath (sheen);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0x0070a0c8), b.getX(), b.getBottom() - 16.0f, juce::Colour (0x2270a0c8), b.getX(), b.getBottom(), false));
            g.fillRect (b);
            g.setColour (juce::Colours::white.withAlpha (0.95f));
            g.strokePath (panelPath (b.reduced (1.5f)), juce::PathStrokeType (1.2f));
        }
        else if (kind == waterPattern)
        {
            // Underwater glass: a slightly see-through slab, lit from above, with soft light patches inside,
            // a sheen across the top and a darker foot. The rounded shape is the skin's panel radius.
            const float r = juce::jmin (skin().radius, b.getHeight() * 0.3f, b.getWidth() * 0.3f);
            juce::Path slab;
            slab.addRoundedRectangle (b, r);
            g.reduceClipRegion (slab);

            g.setGradientFill (juce::ColourGradient (base.interpolatedWith (juce::Colour (0xff3ae0d0), 0.20f).brighter (0.05f).withAlpha (0.92f), b.getX(), b.getY(),
                                                     base.darker (0.35f).withAlpha (0.92f), b.getX(), b.getBottom(), false));
            g.fillRect (b);

            // Patches of light, placed from the panel's size so each panel has its own.
            juce::Random rnd ((int) b.getWidth() * 31 + (int) b.getHeight());
            for (int i = 0; i < 3; ++i)
            {
                const auto c = juce::Point<float> (b.getX() + b.getWidth() * rnd.nextFloat(), b.getY() + b.getHeight() * 0.6f * rnd.nextFloat());
                const float rad = juce::jmax (20.0f, b.getWidth() * (0.25f + 0.25f * rnd.nextFloat()));
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xff8af0e6).withAlpha (0.10f), c,
                                                         juce::Colour (0xff8af0e6).withAlpha (0.0f), c.translated (rad, 0.0f), true));
                g.fillRect (b);
            }

            // The sheen: a soft white wash over the top third.
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.14f), b.getX(), b.getY(),
                                                     juce::Colours::white.withAlpha (0.0f), b.getX(), b.getY() + b.getHeight() * 0.4f, false));
            g.fillRect (b);
            // The foot: the glass thickens and darkens at the bottom edge.
            g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.0f), b.getX(), b.getBottom() - 14.0f,
                                                     juce::Colours::black.withAlpha (0.26f), b.getX(), b.getBottom(), false));
            g.fillRect (b);
            // A bright edge along the top, fading out to the sides.
            {
                juce::ColourGradient edge (juce::Colour (0x00bff8f0), b.getX(), 0.0f, juce::Colour (0x00bff8f0), b.getRight(), 0.0f, false);
                edge.addColour (0.5, juce::Colour (0xffbff8f0).withAlpha (0.55f));
                g.setGradientFill (edge);
                g.fillRect (b.getX(), b.getY() + 1.0f, b.getWidth(), 1.2f);
            }
        }
        else if (kind == emberPattern)
        {
            // Obsidian: black glass with a carbon-fibre weave, a catch-light along the top, and a red light glowing
            // through from the foot.
            const auto glow = phosphor;
            g.setGradientFill (juce::ColourGradient (base.interpolatedWith (glow, 0.07f).brighter (0.1f), b.getX(), b.getY(),
                                                     base.darker (0.45f), b.getRight(), b.getBottom(), false));
            g.fillRect (b);
            g.setColour (juce::Colours::white.withAlpha (0.022f));
            for (float k = -b.getHeight(); k < b.getWidth(); k += 6.0f)
                g.drawLine (b.getX() + k, b.getY(), b.getX() + k + b.getHeight(), b.getBottom(), 1.0f);
            g.setColour (juce::Colours::black.withAlpha (0.12f));
            for (float k = 0.0f; k < b.getWidth() + b.getHeight(); k += 6.0f)
                g.drawLine (b.getX() + k, b.getY(), b.getX() + k - b.getHeight(), b.getBottom(), 1.0f);

            g.setGradientFill (juce::ColourGradient (glow.withAlpha (0.0f), b.getX(), b.getBottom() - 30.0f, glow.withAlpha (0.20f), b.getX(), b.getBottom(), false));
            g.fillRect (b);
            g.setColour (juce::Colours::white.withAlpha (0.10f));
            g.drawHorizontalLine ((int) b.getY() + 1, b.getX() + 10.0f, b.getRight());
            g.setColour (glow.withAlpha (0.30f));
            g.strokePath (panelPath (b.reduced (1.0f)), juce::PathStrokeType (1.0f));
        }
        else
        {
            // Carved sandstone: a slab with two cut corners, lit from the upper left, with grain, faint wind ripples
            // and an engraved rule set in from the edge.
            const auto slab = chamferPath (b, skin().chamfer);
            g.reduceClipRegion (slab);
            g.setGradientFill (juce::ColourGradient (base.brighter (0.14f), b.getTopLeft(), base.darker (0.32f), b.getBottomRight(), false));
            g.fillRect (b);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffb060).withAlpha (0.10f), b.getTopLeft(),
                                                     juce::Colour (0xffffb060).withAlpha (0.0f), b.getTopLeft().translated (b.getWidth() * 0.8f, b.getHeight() * 0.5f), true));
            g.fillRect (b);

            g.setColour (juce::Colour (0xffe8b04a).withAlpha (0.035f));   // wind ripples in the sand
            for (float y = b.getY() + 4.0f; y < b.getBottom() + 12.0f; y += 9.0f)
            {
                juce::Path ripple;
                ripple.startNewSubPath (b.getX(), y);
                for (float x = b.getX(); x <= b.getRight(); x += 6.0f)
                    ripple.lineTo (x, y + 2.5f * std::sin (x * 0.07f + y * 0.35f));
                g.strokePath (ripple, juce::PathStrokeType (1.0f));
            }

            // Grain: specks of pale sand and of shadow, the same every time for a given size.
            juce::Random rnd ((int) b.getWidth() * 17 + (int) b.getHeight());
            const int specks = juce::jmin (420, (int) (b.getWidth() * b.getHeight() / 90.0f));
            for (int i = 0; i < specks; ++i)
            {
                const float px = b.getX() + b.getWidth() * rnd.nextFloat(), py = b.getY() + b.getHeight() * rnd.nextFloat();
                g.setColour ((i & 1) != 0 ? juce::Colour (0xfff0cf80).withAlpha (0.05f + 0.07f * rnd.nextFloat())
                                          : juce::Colours::black.withAlpha (0.10f + 0.12f * rnd.nextFloat()));
                g.fillRect (px, py, 1.0f, 1.0f);
            }

            // The engraved rule: a dark cut with a pale lip just under it.
            const auto rule = chamferPath (b.reduced (4.0f), juce::jmax (2.0f, skin().chamfer - 3.0f));
            g.setColour (juce::Colours::black.withAlpha (0.40f));
            g.strokePath (rule, juce::PathStrokeType (1.0f));
            g.setColour (juce::Colour (0xfff0cf80).withAlpha (0.14f));
            g.strokePath (rule, juce::PathStrokeType (1.0f), juce::AffineTransform::translation (0.0f, 1.0f));
        }
        g.restoreState();
    }

    // The outline of a surface drawn by fillSurface: rounded when the skin has rounded panels.
    inline void outlineSurface (juce::Graphics& g, juce::Rectangle<float> b, float thickness = 1.0f)
    {
        if (squareCorners())
        {
            g.drawRect (b, thickness);
            return;
        }
        g.strokePath (panelPath (b.reduced (thickness * 0.5f)), juce::PathStrokeType (thickness));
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
            // Old paper: a warm pool of light darkening to sun-stained edges, mottled with age, fibres through the stock,
            // and a faint printed graph grid.
            g.setGradientFill (juce::ColourGradient (background.brighter (0.06f), b.getCentre(),
                                                     background.interpolatedWith (juce::Colour (0xffb89c68), 0.60f),
                                                     b.getTopLeft(), true));
            g.fillRect (b);
            juce::Random r (23);
            for (int i = 0; i < 14; ++i)   // stains and foxing
            {
                const auto c = juce::Point<float> (r.nextFloat() * b.getWidth(), r.nextFloat() * b.getHeight());
                const float rad = 40.0f + 120.0f * r.nextFloat();
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xff8c6a3a).withAlpha (0.07f * r.nextFloat() + 0.02f), c,
                                                         juce::Colour (0x008c6a3a), c.translated (rad, 0.0f), true));
                g.fillRect (b);
            }
            for (int i = 0; i < 700; ++i)  // fibres
            {
                const float px = r.nextFloat() * b.getWidth(), py = r.nextFloat() * b.getHeight();
                const float len = 4.0f + 12.0f * r.nextFloat(), ang = r.nextFloat() * 6.28f;
                g.setColour (((i & 1) != 0 ? juce::Colour (0xff7a5a2a) : juce::Colours::white).withAlpha (0.05f + 0.05f * r.nextFloat()));
                g.drawLine (px, py, px + len * std::cos (ang), py + len * std::sin (ang), 0.7f);
            }
            g.setColour (juce::Colour (0xff7a8aa0).withAlpha (0.08f));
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
            // Light refracted through a pane: long white bands crossing the window, and rings of light like lens flare.
            for (const float x0 : { 0.18f, 0.52f, 0.80f })
            {
                juce::Path band;
                band.addQuadrilateral (b.getWidth() * x0, 0.0f, b.getWidth() * (x0 + 0.07f), 0.0f,
                                       b.getWidth() * (x0 - 0.20f + 0.07f), b.getHeight(), b.getWidth() * (x0 - 0.20f), b.getHeight());
                g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.38f), 0.0f, 0.0f,
                                                         juce::Colours::white.withAlpha (0.0f), 0.0f, b.getHeight(), false));
                g.fillPath (band);
            }
            g.setColour (juce::Colours::white.withAlpha (0.30f));
            for (const float rr : { 0.16f, 0.24f, 0.31f })
                g.drawEllipse (juce::Rectangle<float> (b.getHeight() * rr * 2.0f, b.getHeight() * rr * 2.0f).withCentre ({ b.getWidth() * 0.9f, b.getHeight() * 0.95f }), 1.2f);
            return;
        }

        if (kind == waterPattern)
        {
            // Depth: bright turquoise at the surface sinking to near black.
            juce::ColourGradient depth (juce::Colour (0xff10667a), 0.0f, 0.0f, juce::Colour (0xff021018), 0.0f, b.getHeight(), false);
            depth.addColour (0.35, juce::Colour (0xff09404f));
            g.setGradientFill (depth);
            g.fillRect (b);

            // Shafts of sunlight slanting down from the surface, each fading out with depth.
            for (int i = 0; i < 7; ++i)
            {
                const float x0 = b.getWidth() * (0.05f + 0.15f * (float) i) + 30.0f * std::sin ((float) i * 2.3f);
                const float w0 = 20.0f + 26.0f * (float) ((i * 5) % 4);
                const float slant = b.getHeight() * 0.35f;
                juce::Path ray;
                ray.startNewSubPath (x0, 0.0f);
                ray.lineTo (x0 + w0, 0.0f);
                ray.lineTo (x0 + w0 * 2.6f - slant, b.getHeight() * 0.85f);
                ray.lineTo (x0 + w0 * 0.6f - slant, b.getHeight() * 0.85f);
                ray.closeSubPath();
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xffbff8f0).withAlpha (0.13f), 0.0f, 0.0f,
                                                         juce::Colour (0xffbff8f0).withAlpha (0.0f), 0.0f, b.getHeight() * 0.85f, false));
                g.fillPath (ray);
            }

            // The surface itself: a bright band along the very top.
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd8fffa).withAlpha (0.28f), 0.0f, 0.0f,
                                                     juce::Colour (0x00d8fffa), 0.0f, 46.0f, false));
            g.fillRect (0.0f, 0.0f, b.getWidth(), 46.0f);

            // Caustics: crossing ripple bands of light, thin and soft.
            for (int layer = 0; layer < 5; ++layer)
            {
                juce::Path band;
                const float y0 = b.getHeight() * (0.10f + 0.15f * (float) layer);
                band.startNewSubPath (0.0f, y0);
                for (float x = 0.0f; x <= b.getWidth() + 8.0f; x += 8.0f)
                    band.lineTo (x, y0 + 14.0f * std::sin (x * 0.006f * (float) (1 + layer % 3) + (float) layer * 1.7f)
                                       + 5.0f * std::sin (x * 0.021f + (float) layer));
                g.setColour (juce::Colour (0xff8af0e6).withAlpha (0.045f - 0.006f * (float) layer));
                g.strokePath (band, juce::PathStrokeType (7.0f - (float) layer));
            }

            // Bubbles, fixed so they do not shimmer on every repaint: a clear rim, a faint body and a bright speck.
            juce::Random r (11);
            for (int i = 0; i < 46; ++i)
            {
                const float d = 4.0f + 16.0f * r.nextFloat() * r.nextFloat();
                const auto c = juce::Point<float> (r.nextFloat() * b.getWidth(), r.nextFloat() * b.getHeight());
                const auto circle = juce::Rectangle<float> (d, d).withCentre (c);
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xffa8f4ff).withAlpha (0.0f), c,
                                                         juce::Colour (0xffa8f4ff).withAlpha (0.14f), c.translated (d * 0.5f, 0.0f), true));
                g.fillEllipse (circle);
                g.setColour (juce::Colour (0xffd8fffa).withAlpha (0.22f));
                g.drawEllipse (circle, 0.8f);
                g.setColour (juce::Colours::white.withAlpha (0.45f));
                g.fillEllipse (juce::Rectangle<float> (d * 0.22f, d * 0.22f).withCentre (c.translated (-d * 0.2f, -d * 0.22f)));
            }

            // Down at the bottom the light is gone.
            g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.0f), 0.0f, b.getHeight() * 0.7f,
                                                     juce::Colours::black.withAlpha (0.35f), 0.0f, b.getHeight(), false));
            g.fillRect (b);
            return;
        }

        if (kind == emberPattern)
        {
            // Black, with a red haze rising from below, long slashes of light that cut across the
            // window, and embers drifting up.
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xff030102), 0.0f, 0.0f,
                                                     juce::Colour (0xff1c0508), 0.0f, b.getHeight(), false));
            g.fillRect (b);
            const auto haze = juce::Point<float> (b.getWidth() * 0.5f, b.getHeight() * 1.05f);
            g.setGradientFill (juce::ColourGradient (phosphor.withAlpha (0.30f), haze, phosphor.withAlpha (0.0f), haze.translated (b.getWidth() * 0.7f, 0.0f), true));
            g.fillRect (b);

            for (const auto& s : { juce::Line<float> (b.getWidth() * 0.05f, b.getHeight() * 1.0f, b.getWidth() * 0.55f, 0.0f),
                                   juce::Line<float> (b.getWidth() * 0.40f, b.getHeight() * 1.0f, b.getWidth() * 1.00f, b.getHeight() * 0.1f),
                                   juce::Line<float> (b.getWidth() * 0.78f, b.getHeight() * 1.0f, b.getWidth() * 1.05f, b.getHeight() * 0.45f) })
            {
                g.setColour (phosphor.withAlpha (0.05f));
                g.drawLine (s, 14.0f);
                g.setColour (phosphor.withAlpha (0.10f));
                g.drawLine (s, 4.0f);
                g.setColour (juce::Colour (0xffff8a8a).withAlpha (0.35f));
                g.drawLine (s, 1.0f);
            }

            juce::Random r (9);
            for (int i = 0; i < 110; ++i)
            {
                const float py = b.getHeight() * (1.0f - r.nextFloat() * r.nextFloat());
                const float px = r.nextFloat() * b.getWidth();
                const float heat = (py / b.getHeight());
                const float s = 1.0f + 2.0f * r.nextFloat();
                g.setColour (juce::Colour (0xffff6a3a).withAlpha (0.15f + 0.55f * heat * r.nextFloat()));
                g.fillEllipse (px, py, s, s);
                if (i % 5 == 0)
                    g.drawLine (px, py, px + 2.0f, py + 9.0f * heat, 0.8f);
            }
            return;
        }

        // Desert: a violet dusk over a burning horizon, stars, two small moons, a low sun half-sunk behind the farthest
        // ridge, and four ridges of sand, each darker and nearer.
        juce::ColourGradient sky (juce::Colour (0xff140a1e), 0.0f, 0.0f, juce::Colour (0xff9a4416), 0.0f, b.getHeight() * 0.74f, false);
        sky.addColour (0.45, juce::Colour (0xff3a1a22));
        g.setGradientFill (sky);
        g.fillRect (b);

        juce::Random stars (5);
        for (int i = 0; i < 70; ++i)
        {
            g.setColour (juce::Colour (0xfff2d9a8).withAlpha (0.15f + 0.5f * stars.nextFloat()));
            const float s = stars.nextFloat() < 0.15f ? 2.0f : 1.0f;
            g.fillRect (stars.nextFloat() * b.getWidth(), stars.nextFloat() * b.getHeight() * 0.42f, s, s);
        }
        for (const auto& moon : { juce::Point<float> (0.955f, 0.055f), juce::Point<float> (0.925f, 0.105f) })
        {
            const float d = moon.y < 0.08f ? 26.0f : 15.0f;
            const auto c = juce::Point<float> (b.getWidth() * moon.x, b.getHeight() * moon.y);
            g.setColour (juce::Colour (0xfff6e4c0).withAlpha (0.9f));
            g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (c));
            g.setColour (juce::Colour (0xff1a0e24));   // the shadow side, near enough the sky behind it
            g.fillEllipse (juce::Rectangle<float> (d, d).withCentre (c.translated (d * 0.28f, -d * 0.12f)));
        }

        const auto sun = juce::Point<float> (b.getWidth() * 0.74f, b.getHeight() * 0.70f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff9a3c).withAlpha (0.55f), sun, juce::Colour (0x00ff7a22), sun.translated (b.getHeight() * 0.42f, 0.0f), true));
        g.fillRect (b);
        g.setColour (juce::Colour (0xffffe2a8));
        g.fillEllipse (juce::Rectangle<float> (b.getHeight() * 0.13f, b.getHeight() * 0.13f).withCentre (sun));

        const juce::uint32 ridgeTop[] = { 0xff6a3016, 0xff4a2210, 0xff331809, 0xff220f06 };
        const juce::uint32 ridgeFoot[] = { 0xff3a1a0c, 0xff2a1308, 0xff1c0d05, 0xff120803 };
        for (int layer = 0; layer < 4; ++layer)
        {
            const float base = b.getHeight() * (0.70f + 0.075f * (float) layer);
            const float amp = 30.0f - 5.0f * (float) layer;
            juce::Path ridge;
            ridge.startNewSubPath (0.0f, b.getHeight());
            for (float x = 0.0f; x <= b.getWidth() + 8.0f; x += 8.0f)
                ridge.lineTo (x, base + amp * std::sin (x * 0.0035f * (float) (layer + 1) + (float) layer * 2.0f)
                                    + 0.4f * amp * std::sin (x * 0.012f + (float) layer));
            ridge.lineTo (b.getWidth(), b.getHeight());
            ridge.closeSubPath();
            g.setGradientFill (juce::ColourGradient (juce::Colour (ridgeTop[layer]), 0.0f, base - amp,
                                                     juce::Colour (ridgeFoot[layer]), 0.0f, base + 70.0f, false));
            g.fillPath (ridge);
            g.setColour (juce::Colour (0xffff9a3c).withAlpha (0.20f - 0.04f * (float) layer));   // low sunlight on each crest
            g.strokePath (ridge, juce::PathStrokeType (1.2f));

            // Blown sand streaking off the crest, in the haze before the next ridge.
            g.setColour (juce::Colour (0xffffb060).withAlpha (0.05f));
            for (float x = 0.0f; x < b.getWidth(); x += 90.0f)
                g.drawHorizontalLine ((int) (base + amp * std::sin (x * 0.0035f * (float) (layer + 1) + (float) layer * 2.0f) + 6.0f), x, x + 60.0f);
        }
    }

    // The first of the skin's preferred typefaces that is installed, or empty to use the generic family.
    inline juce::String installedTypeface (const char* candidates)
    {
        if (candidates == nullptr)
            return {};
        static const auto installed = juce::Font::findAllTypefaceNames();
        for (const auto& name : juce::StringArray::fromTokens (candidates, ",", ""))
            if (installed.contains (name.trim(), true))
                return name.trim();
        return {};
    }

    // Every text size in the interface goes through this, so the whole UI's type can be scaled in one place.
    inline juce::Font mono (float size, bool bold = true)
    {
        const auto& k = skin();
        juce::String name = installedTypeface (k.typeface);
        if (name.isEmpty())
            name = k.font == serifFont ? juce::Font::getDefaultSerifFontName()
                 : k.font == sansFont  ? juce::Font::getDefaultSansSerifFontName()
                                       : juce::Font::getDefaultMonospacedFontName();
        return juce::Font (juce::FontOptions (name, size * k.fontScale * fontSizeScales[fontSizeIndex], bold && k.bold ? juce::Font::bold : juce::Font::plain));
    }

    // The styles that draw their whole button through drawPad and drawLamp below.
    inline bool usesPads()
    {
        const auto s = skin().button;
        return s == chiselButton || s == slashButton || s == glassButton || s == stampButton;
    }

    // The outline of a button in the current skin.
    inline juce::Path buttonPath (juce::Rectangle<float> b)
    {
        switch (skin().button)
        {
            case slashButton:  return slantPath (b, 6.0f);
            case stampButton:  return notchPath (b, 3.5f);
            case glassButton:  { juce::Path p; p.addRoundedRectangle (b, 7.0f); return p; }
            default:           return chamferPath (b, 5.0f);
        }
    }

    // A small indicator set in a button: a jewel (Desert), a red diamond (Ember), a glowing bead (Glass), an ink dot (Paper).
    inline void drawLamp (juce::Graphics& g, juce::Rectangle<float> r, bool on, juce::Colour accent)
    {
        switch (skin().button)
        {
            case slashButton:
            {
                juce::Path d;
                d.addQuadrilateral (r.getCentreX(), r.getY(), r.getRight(), r.getCentreY(), r.getCentreX(), r.getBottom(), r.getX(), r.getCentreY());
                if (on)
                {
                    g.setColour (juce::Colours::white.withAlpha (0.25f));
                    g.fillPath (d, juce::AffineTransform::scale (1.8f, 1.8f, r.getCentreX(), r.getCentreY()));
                    g.setColour (juce::Colour (0xffffe0dc));
                }
                else
                    g.setColour (juce::Colours::black.withAlpha (0.6f));
                g.fillPath (d);
                break;
            }
            case glassButton:
            {
                if (on)
                {
                    g.setColour (juce::Colours::white.withAlpha (0.35f));
                    g.fillEllipse (r.expanded (3.0f));
                }
                g.setGradientFill (juce::ColourGradient (on ? juce::Colours::white : box.brighter (0.2f), r.getX(), r.getY(),
                                                         on ? accent.brighter (0.4f) : boxOutline, r.getRight(), r.getBottom(), false));
                g.fillEllipse (r);
                g.setColour (juce::Colours::white.withAlpha (0.8f));
                g.drawEllipse (r, 1.0f);
                break;
            }
            case stampButton:
            {
                g.setColour (on ? box : text.withAlpha (0.55f));
                g.fillEllipse (r.reduced (1.0f));
                if (! on)
                {
                    g.setColour (box);
                    g.fillEllipse (r.reduced (2.6f));
                }
                break;
            }
            default:
                if (on)
                {
                    g.setColour (background.withAlpha (0.25f));
                    g.fillEllipse (r.expanded (3.0f));
                    g.setColour (juce::Colour (0xffffe9b8));
                    g.fillEllipse (r);
                    g.setColour (accent.darker (0.2f));
                    g.drawEllipse (r, 1.2f);
                }
                else
                {
                    g.setColour (juce::Colours::black.withAlpha (0.55f));
                    g.fillEllipse (r);
                    g.setColour (juce::Colour (0xfff0cf80).withAlpha (0.2f));
                    g.drawEllipse (r.translated (0.0f, 0.8f), 1.0f);
                }
                break;
        }
    }

    // The body of a button: carved stone on Desert, a dark blade on Ember, lit glass on Glass, a printed stamp on Paper.
    // On or pressed, it is lit in the accent colour.
    inline void drawPad (juce::Graphics& g, juce::Rectangle<float> b, bool on, juce::Colour accent, bool highlighted)
    {
        const auto shape = buttonPath (b);
        switch (skin().button)
        {
            case slashButton:
            {
                if (on)
                {
                    g.setColour (accent.withAlpha (0.22f));
                    g.strokePath (shape, juce::PathStrokeType (5.0f));
                }
                g.setGradientFill (juce::ColourGradient (on ? accent.brighter (0.15f) : box.brighter (highlighted ? 0.3f : 0.12f), b.getX(), b.getY(),
                                                         on ? accent.darker (0.55f) : box.darker (0.4f), b.getX(), b.getBottom(), false));
                g.fillPath (shape);
                g.saveState();
                g.reduceClipRegion (shape);
                g.setColour (accent.withAlpha (on ? 0.9f : 0.65f));     // the edge-light along the foot
                g.fillRect (b.getX(), b.getBottom() - 2.0f, b.getWidth(), 2.0f);
                g.setColour (juce::Colours::white.withAlpha (on ? 0.3f : 0.08f));
                g.fillRect (b.getX(), b.getY(), b.getWidth(), 1.0f);
                g.restoreState();
                g.setColour (on ? accent.brighter (0.7f) : boxOutline.brighter (highlighted ? 0.5f : 0.1f));
                g.strokePath (shape, juce::PathStrokeType (1.2f));
                break;
            }
            case glassButton:
            {
                g.setColour (juce::Colours::black.withAlpha (0.10f));    // a soft shadow beneath
                g.fillPath (shape, juce::AffineTransform::translation (0.0f, 1.5f));
                g.setGradientFill (juce::ColourGradient (on ? accent.brighter (0.45f) : juce::Colours::white.withAlpha (highlighted ? 1.0f : 0.92f), b.getX(), b.getY(),
                                                         on ? accent.darker (0.1f) : box.darker (0.05f), b.getX(), b.getBottom(), false));
                g.fillPath (shape);
                g.saveState();
                g.reduceClipRegion (shape);
                g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (on ? 0.5f : 0.7f), b.getX(), b.getY(),
                                                         juce::Colours::white.withAlpha (0.0f), b.getX(), b.getCentreY(), false));
                g.fillRect (b.withHeight (b.getHeight() * 0.5f));
                g.restoreState();
                g.setColour (on ? accent.darker (0.15f) : boxOutline.withAlpha (0.8f));
                g.strokePath (shape, juce::PathStrokeType (1.0f));
                g.setColour (juce::Colours::white.withAlpha (0.9f));      // the bright inner edge
                g.strokePath (buttonPath (b.reduced (1.5f)), juce::PathStrokeType (1.0f));
                break;
            }
            case stampButton:
            {
                // A rubber stamp: ruled in ink, and when on, printed solid with the rule reversed out.
                g.setColour (on ? accent.darker (0.25f) : box.brighter (highlighted ? 0.15f : 0.0f));
                g.fillPath (shape);
                g.setColour (on ? accent.darker (0.5f) : text.withAlpha (0.75f));
                g.strokePath (shape, juce::PathStrokeType (1.5f));
                g.setColour (on ? box.withAlpha (0.7f) : text.withAlpha (0.35f));
                g.strokePath (buttonPath (b.reduced (3.5f)), juce::PathStrokeType (0.9f));
                break;
            }
            default:
            {
                const auto top = on ? accent.brighter (0.3f) : box.brighter (highlighted ? 0.28f : 0.16f);
                const auto bottom = on ? accent.darker (0.35f) : box.darker (0.25f);
                g.setGradientFill (juce::ColourGradient (top, b.getX(), b.getY(), bottom, b.getX(), b.getBottom(), false));
                g.fillPath (shape);

                // A carved edge: dark across the top, a pale lip along the bottom.
                g.saveState();
                g.reduceClipRegion (shape);
                g.setColour (juce::Colours::black.withAlpha (on ? 0.18f : 0.38f));
                g.fillRect (b.getX(), b.getY(), b.getWidth(), 2.0f);
                g.setColour (juce::Colour (0xfff0cf80).withAlpha (on ? 0.35f : 0.16f));
                g.fillRect (b.getX(), b.getBottom() - 1.5f, b.getWidth(), 1.5f);
                g.restoreState();

                g.setColour (on ? accent.brighter (0.5f) : boxOutline.brighter (highlighted ? 0.5f : 0.15f));
                g.strokePath (shape, juce::PathStrokeType (1.4f));
                break;
            }
        }
    }

    // The colour of the text on a lit or unlit pad.
    inline juce::Colour padTextColour (bool on, bool highlighted)
    {
        if (skin().button == glassButton && ! on)
            return text.withAlpha (highlighted ? 1.0f : 0.8f);
        if (skin().button == stampButton && on)
            return box;
        return on ? (skin().button == glassButton ? juce::Colours::white : background) : text.withAlpha (highlighted ? 0.9f : 0.65f);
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
            if (skin().button == chiselButton)
            {
                p.startNewSubPath (r.getX() + 8.0f, r.getY());   // a cut top left corner
                p.lineTo (r.getRight(), r.getY());
                p.lineTo (r.getRight(), r.getBottom());
                p.lineTo (r.getX(), r.getBottom());
                p.lineTo (r.getX(), r.getY() + 8.0f);
                p.closeSubPath();
            }
            else if (skin().button == slashButton)
            {
                p.startNewSubPath (r.getX(), r.getBottom());   // a blade: both sides slanted
                p.lineTo (r.getX() + 9.0f, r.getY());
                p.lineTo (r.getRight(), r.getY());
                p.lineTo (r.getRight() - 9.0f, r.getBottom());
                p.closeSubPath();
            }
            else if (skin().button == stampButton)
                p.addRectangle (r);
            else
                p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), skin().button == glassButton ? 9.0f : 6.0f, skin().button == glassButton ? 9.0f : 6.0f, true, true, false, false);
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
            setColour (juce::TextButton::textColourOffId, text);   // the default is light, which vanishes on a light skin's buttons
            setColour (juce::TextButton::textColourOnId, text);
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

        // Paper and Desert: the same pad, rounded (a pill if the skin asks for one), with a round lamp. Pills also glow when on.
        void drawRoundToggle (juce::Graphics& g, juce::ToggleButton& button, bool on, bool highlighted)
        {
            const auto accent = button.findColour (juce::ToggleButton::tickColourId);
            const auto b = button.getLocalBounds().toFloat().reduced (3.0f);
            if (usesPads())
            {
                drawPad (g, b, on, accent, highlighted);
                const bool wideChisel = b.getWidth() > b.getHeight() * 1.4f;
                const auto sunLamp = juce::Rectangle<float> (10.0f, 10.0f).withCentre (
                    wideChisel ? juce::Point<float> (b.getX() + b.getHeight() * 0.5f, b.getCentreY())
                               : juce::Point<float> (b.getCentreX(), b.getY() + b.getHeight() * 0.3f));
                drawLamp (g, sunLamp, on, accent);
                g.setFont (mono (13.0f));
                g.setColour (padTextColour (on, highlighted));
                g.drawText (on ? "ON" : "OFF",
                            wideChisel ? b.withTrimmedLeft (b.getHeight()) : b.withTrimmedTop (b.getHeight() * 0.45f),
                            juce::Justification::centred, false);
                return;
            }
            const bool pill = skin().button == pillButton;
            const float r = pill ? juce::jmin (b.getWidth(), b.getHeight()) * 0.5f : 5.0f;

            if (on && pill)
                for (float grow : { 4.0f, 2.0f })
                {
                    g.setColour (accent.withAlpha (0.18f));
                    g.fillRoundedRectangle (b.expanded (grow), r + grow);
                }

            if (pill)
            {
                const auto top = on ? accent.brighter (0.35f) : box.brighter (0.25f);
                const auto bottom = on ? accent.darker (0.3f) : box.darker (0.3f);
                g.setGradientFill (juce::ColourGradient (top, b.getX(), b.getY(), bottom, b.getX(), b.getBottom(), false));
                g.fillRoundedRectangle (b, r);
                g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (on ? 0.35f : 0.16f), b.getX(), b.getY(),
                                                         juce::Colours::white.withAlpha (0.0f), b.getX(), b.getCentreY(), false));
                g.fillRoundedRectangle (b.reduced (2.0f, 1.0f).withHeight (b.getHeight() * 0.5f), r);
            }
            else
            {
                g.setColour (on ? accent : box);
                g.fillRoundedRectangle (b, r);
            }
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

            if (skin().button == pillButton)
            {
                // Glossy: lit from above, with a bright highlight over the upper half.
                g.setGradientFill (juce::ColourGradient (fill.brighter (0.25f), b.getX(), b.getY(),
                                                         fill.darker (0.25f), b.getX(), b.getBottom(), false));
                g.fillRoundedRectangle (b, r);
                g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.22f), b.getX(), b.getY(),
                                                         juce::Colours::white.withAlpha (0.0f), b.getX(), b.getCentreY(), false));
                g.fillRoundedRectangle (b.reduced (2.0f, 1.0f).withHeight (b.getHeight() * 0.5f), r);
                g.setColour (on ? text.withAlpha (0.7f) : boxOutline.brighter (highlighted ? 0.5f : 0.2f));
                g.drawRoundedRectangle (b, r, 1.2f);
                return;
            }

            if (usesPads())
            {
                drawPad (g, b, on || down, on ? findAccent (fill) : fill, highlighted);
                return;
            }

            g.setColour (fill);
            g.fillRoundedRectangle (b, r);
            g.setColour (on ? text.withAlpha (0.7f) : boxOutline.brighter (highlighted ? 0.5f : 0.2f));
            g.drawRoundedRectangle (b, r, 1.4f);
        }

        // On a chiselled button the toggled colour is a darkened accent already.
        static juce::Colour findAccent (juce::Colour fill) { return fill.brighter (0.3f); }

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
            if (usesPads())
            {
                // A slot in the same shape as the buttons: sunken on Desert and Ember, frosted on Glass, ruled on Paper.
                const auto slot = buttonPath (b);
                const bool light = skin().button == glassButton;
                g.setGradientFill (juce::ColourGradient (light ? juce::Colours::white.withAlpha (0.85f) : (skin().button == stampButton ? box_.findColour (juce::ComboBox::backgroundColourId) : juce::Colours::black.withAlpha (0.45f)),
                                                         b.getX(), b.getY(), box_.findColour (juce::ComboBox::backgroundColourId), b.getX(), b.getBottom(), false));
                g.fillPath (slot);
                g.setColour (box_.findColour (juce::ComboBox::outlineColourId));
                g.strokePath (slot, juce::PathStrokeType (1.4f));
            }
            else
            {
                g.setColour (box_.findColour (juce::ComboBox::backgroundColourId));
                g.fillRoundedRectangle (b, r);
                g.setColour (box_.findColour (juce::ComboBox::outlineColourId));
                g.drawRoundedRectangle (b, r, 1.4f);
            }

            const auto arrow = juce::Rectangle<float> (9.0f, 5.0f).withCentre ({ (float) width - 14.0f, (float) height * 0.5f });
            juce::Path chevron;
            chevron.startNewSubPath (arrow.getTopLeft());
            chevron.lineTo (arrow.getCentreX(), arrow.getBottom());
            chevron.lineTo (arrow.getTopRight());
            g.setColour (box_.findColour (juce::ComboBox::arrowColourId));
            g.strokePath (chevron, juce::PathStrokeType (1.8f));
        }

        // The pop-up's frame: the skin's own backdrop inside the callout's outline, with its arrow.
        void drawCallOutBoxBackground (juce::CallOutBox& box, juce::Graphics& g, const juce::Path& path, juce::Image&) override
        {
            {
                juce::Graphics::ScopedSaveState state (g);
                g.reduceClipRegion (path);
                paintBackdrop (g, box.getLocalBounds().toFloat());
            }
            g.setColour (boxOutline.brighter (0.2f));
            g.strokePath (path, juce::PathStrokeType (1.5f));
        }

        // The text of a dropdown, clear of the slanted or cut ends of the slot and the full height of it.
        void positionComboBoxText (juce::ComboBox& box_, juce::Label& label) override
        {
            if (skin().button == padButton)
            {
                LookAndFeel_V4::positionComboBoxText (box_, label);
                return;
            }
            label.setBounds (juce::Rectangle<int> (0, 0, box_.getWidth(), box_.getHeight()).withTrimmedLeft (14).withTrimmedRight (28));
            label.setBorderSize ({ 0, 0, 0, 0 });
            label.setFont (getComboBoxFont (box_));
        }

        juce::Font getComboBoxFont (juce::ComboBox&) override { return mono (14.0f); }
        juce::Font getPopupMenuFont() override { return mono (14.0f); }

        // The value under a knob: on skins with rounded panels, a soft dark capsule instead of a hard black box.
        void drawLabel (juce::Graphics& g, juce::Label& label) override
        {
            if (skin().button == padButton || skin().button == softButton || dynamic_cast<juce::Slider*> (label.getParentComponent()) == nullptr)
            {
                LookAndFeel_V4::drawLabel (g, label);
                return;
            }

            const auto b = label.getLocalBounds().toFloat().reduced (0.5f);
            if (skin().button != pillButton)
            {
                // The value under a knob, set into the surface in the style of the skin.
                switch (skin().button)
                {
                    case chiselButton:   // engraved into the stone: a dark recess with a pale lip below
                    {
                        const auto slot = chamferPath (b, 3.0f);
                        g.setColour (juce::Colours::black.withAlpha (0.4f));
                        g.fillPath (slot);
                        g.setColour (juce::Colour (0xfff0cf80).withAlpha (0.18f));
                        g.strokePath (slot, juce::PathStrokeType (1.0f), juce::AffineTransform::translation (0.0f, 0.8f));
                        break;
                    }
                    case slashButton:    // a black cut with a red hairline
                        g.setColour (juce::Colours::black.withAlpha (0.5f));
                        g.fillPath (slantPath (b, 4.0f));
                        g.setColour (boxOutline.withAlpha (0.8f));
                        g.fillRect (b.getX() + 2.0f, b.getBottom() - 1.0f, b.getWidth() - 4.0f, 1.0f);
                        break;
                    case glassButton:    // a frosted pill with a hairline
                        g.setColour (juce::Colours::white.withAlpha (0.55f));
                        g.fillRoundedRectangle (b, 5.0f);
                        g.setColour (boxOutline.withAlpha (0.5f));
                        g.drawRoundedRectangle (b, 5.0f, 1.0f);
                        break;
                    default:             // printed: just a rule under the figures
                        g.setColour (text.withAlpha (0.45f));
                        g.fillRect (b.getX() + 6.0f, b.getBottom() - 1.0f, b.getWidth() - 12.0f, 1.0f);
                        break;
                }
                g.setColour (label.findColour (juce::Label::textColourId));
                g.setFont (label.getFont());
                g.drawText (label.getText(), label.getLocalBounds().reduced (4, 0), juce::Justification::centred, false);
                return;
            }
            g.setColour (juce::Colours::black.withAlpha (0.28f));
            g.fillRoundedRectangle (b, b.getHeight() * 0.5f);
            g.setColour (boxOutline.withAlpha (0.35f));
            g.drawRoundedRectangle (b, b.getHeight() * 0.5f, 1.0f);
            g.setColour (label.findColour (juce::Label::textColourId));
            g.setFont (label.getFont());
            g.drawText (label.getText(), label.getLocalBounds().reduced (4, 0), juce::Justification::centred, false);
        }

        void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                               float sliderPos, float startAngle, float endAngle,
                               juce::Slider& slider) override
        {
            switch (skin().knob)
            {
                case dialKnob: drawDialKnob (g, x, y, width, height, sliderPos, startAngle, endAngle, slider); return;
                case glowKnob: drawGlowKnob (g, x, y, width, height, sliderPos, startAngle, endAngle, slider); return;
                case bladeKnob:  drawBladeKnob (g, x, y, width, height, sliderPos, startAngle, endAngle, slider); return;
                case lensKnob:   drawLensKnob (g, x, y, width, height, sliderPos, startAngle, endAngle, slider); return;
                case gaugeKnob:  drawGaugeKnob (g, x, y, width, height, sliderPos, startAngle, endAngle, slider); return;
                case sunKnob:    drawSunKnob (g, x, y, width, height, sliderPos, startAngle, endAngle, slider); return;
                case bubbleKnob: drawBubbleKnob (g, x, y, width, height, sliderPos, startAngle, endAngle, slider); return;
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

        // Desert: a thick glowing arc and a bright dot, with no cap.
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

        // Ember: a blade of light. The value is a glowing arc that thickens towards its white-hot tip, over a black
        // obsidian cap with a red rim light and a sharp pointer.
        void drawBladeKnob (juce::Graphics& g, int x, int y, int width, int height,
                            float sliderPos, float startAngle, float endAngle, juce::Slider& slider)
        {
            auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
            const auto centre = bounds.getCentre();
            const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
            const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
            const float angle = startAngle + sliderPos * (endAngle - startAngle);
            const float arcRadius = radius * 0.86f;

            juce::Path track;
            track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
            g.setColour (boxOutline.withAlpha (0.8f));
            g.strokePath (track, juce::PathStrokeType (1.5f));

            if (sliderPos > 0.003f)
            {
                // The blade: a ribbon whose width grows from a hair to a thick tip.
                juce::Path blade;
                const int steps = 40;
                for (int i = 0; i <= steps; ++i)
                {
                    const float p = (float) i / (float) steps;
                    const float a = startAngle + p * (angle - startAngle);
                    const float w = 0.6f + 3.6f * p * p;
                    const auto pt = centre.getPointOnCircumference (arcRadius + w, a);
                    i == 0 ? blade.startNewSubPath (pt) : blade.lineTo (pt);
                }
                for (int i = steps; i >= 0; --i)
                {
                    const float p = (float) i / (float) steps;
                    const float a = startAngle + p * (angle - startAngle);
                    blade.lineTo (centre.getPointOnCircumference (arcRadius - (0.6f + 3.6f * p * p), a));
                }
                blade.closeSubPath();
                g.setColour (accent.withAlpha (0.22f));
                g.strokePath (blade, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.setColour (accent);
                g.fillPath (blade);
                const auto tip = centre.getPointOnCircumference (arcRadius, angle);
                g.setColour (juce::Colours::white.withAlpha (0.5f));
                g.fillEllipse (juce::Rectangle<float> (11.0f, 11.0f).withCentre (tip));
                g.setColour (juce::Colour (0xfffff0ee));
                g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre (tip));
            }

            // The cap: black glass, a faint reflection upper left, a red rim light low right, and a needle.
            const float cap = radius * 0.6f;
            const auto capBox = juce::Rectangle<float> (cap * 2.0f, cap * 2.0f).withCentre (centre);
            g.setGradientFill (juce::ColourGradient (box.brighter (0.5f), centre.x - cap * 0.5f, centre.y - cap * 0.6f,
                                                     juce::Colours::black, centre.x + cap * 0.5f, centre.y + cap * 0.7f, true));
            g.fillEllipse (capBox);
            juce::Path rim;
            rim.addCentredArc (centre.x, centre.y, cap, cap, 0.0f, 1.2f, 2.9f, true);
            g.setColour (accent.withAlpha (0.8f));
            g.strokePath (rim, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour (boxOutline.withAlpha (0.9f));
            g.drawEllipse (capBox, 1.0f);
            g.setColour (juce::Colours::white.withAlpha (0.14f));
            g.fillEllipse (juce::Rectangle<float> (cap * 0.9f, cap * 0.4f).withCentre (centre.translated (-cap * 0.3f, -cap * 0.55f)));

            juce::Path needle;
            needle.startNewSubPath (centre.getPointOnCircumference (cap * 0.94f, angle));
            needle.lineTo (centre.getPointOnCircumference (cap * 0.3f, angle + 0.28f));
            needle.lineTo (centre.getPointOnCircumference (cap * 0.3f, angle - 0.28f));
            needle.closeSubPath();
            g.setColour (accent);
            g.fillPath (needle);
        }

        // Glass: a clear lens. A hairline track with the value drawn over it, and a glass disc that reflects the sky
        // in a bright crescent, with a fine line to show the position.
        void drawLensKnob (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle, juce::Slider& slider)
        {
            auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
            const auto centre = bounds.getCentre();
            const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
            const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
            const float angle = startAngle + sliderPos * (endAngle - startAngle);
            const float arcRadius = radius * 0.92f;
            const auto round = juce::PathStrokeType::rounded;

            juce::Path track, value;
            track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
            value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, angle, true);
            g.setColour (boxOutline.withAlpha (0.5f));
            g.strokePath (track, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved, round));
            g.setColour (accent);
            g.strokePath (value, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, round));

            const float cap = radius * 0.68f;
            const auto capBox = juce::Rectangle<float> (cap * 2.0f, cap * 2.0f).withCentre (centre);
            for (float grow : { 4.0f, 2.0f, 0.0f })   // a soft shadow under the lens
            {
                g.setColour (juce::Colours::black.withAlpha (0.05f));
                g.fillEllipse (capBox.expanded (grow).translated (0.0f, 2.5f));
            }
            g.setGradientFill (juce::ColourGradient (juce::Colours::white, centre.x, centre.y - cap,
                                                     box.interpolatedWith (accent, 0.14f).darker (0.04f), centre.x, centre.y + cap, false));
            g.fillEllipse (capBox);

            // The reflection: a bright crescent across the top of the lens.
            g.saveState();
            juce::Path lens;
            lens.addEllipse (capBox);
            g.reduceClipRegion (lens);
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.95f), centre.x, centre.y - cap,
                                                     juce::Colours::white.withAlpha (0.0f), centre.x, centre.y, false));
            g.fillEllipse (juce::Rectangle<float> (cap * 1.7f, cap * 1.1f).withCentre (centre.translated (0.0f, -cap * 0.55f)));
            g.setColour (accent.withAlpha (0.10f));   // light bent through the glass at the foot
            g.fillEllipse (juce::Rectangle<float> (cap * 1.4f, cap * 0.7f).withCentre (centre.translated (0.0f, cap * 0.75f)));
            g.restoreState();

            g.setColour (juce::Colours::white);
            g.drawEllipse (capBox.reduced (1.0f), 1.5f);
            g.setColour (boxOutline.withAlpha (0.7f));
            g.drawEllipse (capBox, 1.0f);

            g.setColour (accent.darker (0.1f));
            g.drawLine (juce::Line<float> (centre.getPointOnCircumference (cap * 0.42f, angle),
                                           centre.getPointOnCircumference (cap * 0.86f, angle)), 2.6f);
        }

        // Paper: a vintage gauge. An ivory face in an ink bezel, printed ticks with every fifth one longer, and a
        // thin needle with a tail, set on a hub.
        void drawGaugeKnob (juce::Graphics& g, int x, int y, int width, int height,
                            float sliderPos, float startAngle, float endAngle, juce::Slider& slider)
        {
            auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (3.0f);
            const auto centre = bounds.getCentre();
            const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
            const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
            const float angle = startAngle + sliderPos * (endAngle - startAngle);

            const auto outer = juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (centre);
            g.setColour (juce::Colours::black.withAlpha (0.18f));
            g.fillEllipse (outer.translated (0.0f, 1.5f));
            g.setGradientFill (juce::ColourGradient (text.brighter (0.4f), outer.getX(), outer.getY(), text.darker (0.2f), outer.getRight(), outer.getBottom(), false));
            g.fillEllipse (outer);
            const auto face = outer.reduced (radius * 0.12f);
            g.setGradientFill (juce::ColourGradient (box.brighter (0.2f), centre.x, centre.y - radius * 0.3f, box.darker (0.1f), face.getX(), face.getBottom(), true));
            g.fillEllipse (face);

            const int ticks = 21;
            for (int i = 0; i < ticks; ++i)
            {
                const float p = (float) i / (float) (ticks - 1);
                const float a = startAngle + p * (endAngle - startAngle);
                const bool major = i % 5 == 0;
                g.setColour (text.withAlpha (major ? 0.9f : 0.6f));
                g.drawLine (juce::Line<float> (centre.getPointOnCircumference (radius * (major ? 0.62f : 0.70f), a),
                                               centre.getPointOnCircumference (radius * 0.80f, a)), major ? 1.8f : 1.0f);
            }

            // The needle, with a soft shadow, and its short tail.
            const auto tip = centre.getPointOnCircumference (radius * 0.74f, angle);
            const auto tail = centre.getPointOnCircumference (radius * 0.18f, angle + juce::MathConstants<float>::pi);
            g.setColour (juce::Colours::black.withAlpha (0.22f));
            g.drawLine (juce::Line<float> (tail.translated (1.0f, 1.5f), tip.translated (1.0f, 1.5f)), 2.0f);
            g.setColour (accent);
            g.drawLine (juce::Line<float> (tail, tip), 2.0f);
            g.setColour (text);
            g.fillEllipse (juce::Rectangle<float> (radius * 0.2f, radius * 0.2f).withCentre (centre));
            g.setColour (box.brighter (0.3f));
            g.fillEllipse (juce::Rectangle<float> (radius * 0.07f, radius * 0.07f).withCentre (centre));

            // Glass over the face: a faint highlight in the upper left.
            g.setColour (juce::Colours::white.withAlpha (0.18f));
            g.fillEllipse (juce::Rectangle<float> (radius * 0.9f, radius * 0.45f).withCentre (centre.translated (-radius * 0.2f, -radius * 0.55f)));
            g.setColour (text.withAlpha (0.7f));
            g.drawEllipse (face, 0.8f);
        }

        // Desert: a brass sundial. A ring of jewels lit up to the value, and a toothed brass disc with a dark wedge
        // pointing at the position.
        void drawSunKnob (juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float startAngle, float endAngle, juce::Slider& slider)
        {
            auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
            const auto centre = bounds.getCentre();
            const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
            const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
            const float angle = startAngle + sliderPos * (endAngle - startAngle);

            // The jewels: pits in the stone, and the lit ones glowing in the accent colour.
            const int jewels = 17;
            for (int i = 0; i < jewels; ++i)
            {
                const float p = (float) i / (float) (jewels - 1);
                const auto pos = centre.getPointOnCircumference (radius * 0.9f, startAngle + p * (endAngle - startAngle));
                if (p <= sliderPos + 0.001f)
                {
                    g.setColour (accent.withAlpha (0.28f));
                    g.fillEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre (pos));
                    g.setColour (accent);
                    g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre (pos));
                    g.setColour (juce::Colours::white.withAlpha (0.55f));
                    g.fillEllipse (juce::Rectangle<float> (1.8f, 1.8f).withCentre (pos.translated (-0.7f, -0.7f)));
                }
                else
                {
                    g.setColour (juce::Colour (0xfff0cf80).withAlpha (0.18f));
                    g.fillEllipse (juce::Rectangle<float> (4.6f, 4.6f).withCentre (pos.translated (0.0f, 0.8f)));
                    g.setColour (juce::Colours::black.withAlpha (0.55f));
                    g.fillEllipse (juce::Rectangle<float> (4.6f, 4.6f).withCentre (pos));
                }
            }

            // The brass disc: a toothed rim, a lit face with an engraved ring, a rivet.
            const float cap = radius * 0.68f;
            g.setColour (juce::Colours::black.withAlpha (0.4f));
            g.fillEllipse (juce::Rectangle<float> (cap * 2.0f, cap * 2.0f).withCentre (centre.translated (0.0f, 2.5f)));

            juce::Path gear;
            gear.addStar (centre, 22, cap * 0.91f, cap, 0.0f);
            const auto brass = amber;
            g.setGradientFill (juce::ColourGradient (brass.brighter (0.6f), centre.x - cap * 0.7f, centre.y - cap * 0.8f,
                                                     brass.darker (1.0f), centre.x + cap * 0.7f, centre.y + cap * 0.9f, false));
            g.fillPath (gear);
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.strokePath (gear, juce::PathStrokeType (1.0f));

            const float face = cap * 0.74f;
            const auto faceBox = juce::Rectangle<float> (face * 2.0f, face * 2.0f).withCentre (centre);
            g.setGradientFill (juce::ColourGradient (brass.darker (0.5f), centre.x - face * 0.6f, centre.y - face * 0.7f,
                                                     brass.brighter (0.25f), centre.x + face * 0.6f, centre.y + face * 0.8f, false));
            g.fillEllipse (faceBox);
            g.setColour (juce::Colours::black.withAlpha (0.4f));
            g.drawEllipse (faceBox, 1.0f);
            g.setColour (juce::Colour (0xffffe9b8).withAlpha (0.3f));
            g.drawEllipse (faceBox.translated (0.0f, 0.8f), 1.0f);

            // The wedge: a dark needle with a bright inlay at its tip.
            juce::Path wedge;
            wedge.startNewSubPath (centre.getPointOnCircumference (face * 0.92f, angle));
            wedge.lineTo (centre.getPointOnCircumference (face * 0.34f, angle + 2.5f));
            wedge.lineTo (centre.getPointOnCircumference (face * 0.34f, angle - 2.5f));
            wedge.closeSubPath();
            g.setColour (background.withAlpha (0.9f));
            g.fillPath (wedge);
            g.setColour (accent);
            g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre (centre.getPointOnCircumference (face * 0.78f, angle)));
            g.setColour (brass.brighter (0.7f));
            g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f).withCentre (centre));
        }

        // Water: a glass bead. A fine track with the value glowing along it, and a glossy sphere with a bright
        // highlight and a dot at its rim marking the position.
        void drawBubbleKnob (juce::Graphics& g, int x, int y, int width, int height,
                             float sliderPos, float startAngle, float endAngle, juce::Slider& slider)
        {
            auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
            const auto centre = bounds.getCentre();
            const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
            const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
            const float angle = startAngle + sliderPos * (endAngle - startAngle);
            const float arcRadius = radius * 0.9f;
            const auto round = juce::PathStrokeType::rounded;

            juce::Path track, value;
            track.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, endAngle, true);
            value.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, startAngle, angle, true);
            g.setColour (boxOutline.withAlpha (0.55f));
            g.strokePath (track, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, round));
            g.setColour (accent.withAlpha (0.16f));
            g.strokePath (value, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, round));
            g.setColour (accent);
            g.strokePath (value, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, round));

            // The bead: shadow, glass body lit from the upper left, rim, highlight.
            const float cap = radius * 0.66f;
            const auto capBox = juce::Rectangle<float> (cap * 2.0f, cap * 2.0f).withCentre (centre);
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.fillEllipse (capBox.translated (0.0f, cap * 0.12f).expanded (1.0f));

            const auto glassLight = box.interpolatedWith (accent, 0.45f).brighter (0.7f);
            const auto glassDark = box.darker (0.45f);
            juce::ColourGradient body (glassLight, centre.x - cap * 0.4f, centre.y - cap * 0.5f,
                                       glassDark, centre.x + cap * 0.6f, centre.y + cap * 0.8f, true);
            body.addColour (0.55, box.interpolatedWith (accent, 0.18f));
            g.setGradientFill (body);
            g.fillEllipse (capBox);
            g.setColour (accent.withAlpha (0.55f));
            g.drawEllipse (capBox, 1.2f);

            // A lower rim of reflected light, then the main highlight.
            g.setColour (accent.withAlpha (0.18f));
            g.fillEllipse (juce::Rectangle<float> (cap * 1.1f, cap * 0.35f).withCentre (centre.translated (0.0f, cap * 0.62f)));
            g.setColour (juce::Colours::white.withAlpha (0.55f));
            g.fillEllipse (juce::Rectangle<float> (cap * 0.7f, cap * 0.36f).withCentre (centre.translated (-cap * 0.32f, -cap * 0.5f)));

            // The pointer: a bright dot near the rim.
            const auto dot = centre.getPointOnCircumference (cap * 0.7f, angle);
            g.setColour (accent.withAlpha (0.35f));
            g.fillEllipse (juce::Rectangle<float> (9.0f, 9.0f).withCentre (dot));
            g.setColour (juce::Colours::white);
            g.fillEllipse (juce::Rectangle<float> (4.5f, 4.5f).withCentre (dot));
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

    // The frame of a header chip. CRT: a square box with a double border. Paper and Desert: a rounded card with an accent rule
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
            case slashButton:
            {
                // A blade of black glass: slanted ends, a hot red edge along the foot that glows, and slash marks at the right.
                const auto blade = slantPath (b, 14.0f);
                g.setGradientFill (juce::ColourGradient (box.brighter (0.25f), b.getX(), b.getY(), box.darker (0.5f), b.getX(), b.getBottom(), false));
                g.fillPath (blade);
                g.saveState();
                g.reduceClipRegion (blade);
                g.setColour (accent.withAlpha (0.20f));
                g.fillRect (b.getX(), b.getBottom() - 9.0f, b.getWidth(), 9.0f);
                g.setColour (accent);
                g.fillRect (b.getX(), b.getBottom() - 2.5f, b.getWidth(), 2.5f);
                g.setColour (accent.withAlpha (0.5f));
                for (float x = b.getRight() - 34.0f; x < b.getRight() - 8.0f; x += 8.0f)
                    g.drawLine (x + 8.0f, b.getY() + 6.0f, x, b.getBottom() - 8.0f, 1.2f);
                g.restoreState();
                g.setColour (boxOutline.brighter (0.2f));
                g.strokePath (blade, juce::PathStrokeType (1.2f));
                break;
            }
            case glassButton:
            {
                // A frosted pane: milky, with a bright rim, a sheen across the top and a hairline of colour at the foot.
                juce::Path pane;
                pane.addRoundedRectangle (b, 9.0f);
                g.setColour (juce::Colours::black.withAlpha (0.08f));
                g.fillPath (pane, juce::AffineTransform::translation (0.0f, 2.0f));
                g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.95f), b.getX(), b.getY(), box.interpolatedWith (accent, 0.12f), b.getX(), b.getBottom(), false));
                g.fillPath (pane);
                g.saveState();
                g.reduceClipRegion (pane);
                g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.7f), b.getX(), b.getY(), juce::Colours::white.withAlpha (0.0f), b.getX(), b.getCentreY(), false));
                g.fillRect (b);
                g.setColour (accent.withAlpha (0.8f));
                g.fillRect (b.getX() + 14.0f, b.getBottom() - 2.0f, b.getWidth() - 28.0f, 2.0f);
                g.restoreState();
                g.setColour (boxOutline.withAlpha (0.8f));
                g.strokePath (pane, juce::PathStrokeType (1.0f));
                break;
            }
            case stampButton:
            {
                // A printed label: a ticket with a double ink rule, and a pair of fine rules under the title.
                const auto ticket = notchPath (b, 7.0f);
                g.setColour (box);
                g.fillPath (ticket);
                g.setColour (text.withAlpha (0.8f));
                g.strokePath (ticket, juce::PathStrokeType (1.6f));
                g.setColour (text.withAlpha (0.4f));
                g.strokePath (notchPath (b.reduced (4.0f), 4.0f), juce::PathStrokeType (0.9f));
                g.setColour (accent.withAlpha (0.8f));
                g.fillRect (b.getX() + 16.0f, b.getBottom() - 9.0f, b.getWidth() - 32.0f, 1.0f);
                g.fillRect (b.getX() + 16.0f, b.getBottom() - 7.0f, b.getWidth() - 32.0f, 0.6f);
                break;
            }
            case chiselButton:
            {
                // A carved plaque: a lit slab, a double engraved rule, and a brass strip along the foot.
                const auto slab = chamferPath (b, 10.0f);
                g.setGradientFill (juce::ColourGradient (box.brighter (0.2f), b.getTopLeft(), box.darker (0.3f), b.getBottomRight(), false));
                g.fillPath (slab);
                g.setColour (boxOutline.brighter (0.2f));
                g.strokePath (slab, juce::PathStrokeType (1.6f));
                const auto rule = chamferPath (b.reduced (4.0f), 6.0f);
                g.setColour (juce::Colours::black.withAlpha (0.4f));
                g.strokePath (rule, juce::PathStrokeType (1.0f));
                g.setColour (accent.withAlpha (0.45f));
                g.strokePath (rule, juce::PathStrokeType (1.0f), juce::AffineTransform::translation (0.0f, 1.0f));
                g.setColour (accent);
                g.fillRect (b.withTrimmedTop (b.getHeight() - 3.0f).reduced (14.0f, 0.0f));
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
                g.setGradientFill (juce::ColourGradient (box.interpolatedWith (accent, 0.22f).brighter (0.1f), b.getX(), b.getY(),
                                                         box.darker (0.3f), b.getX(), b.getBottom(), false));
                g.fillRoundedRectangle (b, r);
                g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.18f), b.getX(), b.getY(),
                                                         juce::Colours::white.withAlpha (0.0f), b.getX(), b.getCentreY(), false));
                g.fillRoundedRectangle (b.reduced (3.0f, 1.5f).withHeight (b.getHeight() * 0.5f), r);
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
