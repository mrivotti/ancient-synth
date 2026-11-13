#pragma once

#include "Parameters.h"

namespace ancient
{
// Values for one wave. Wave: 0 Saw, 1 Square, 2 Sine, 3 Triangle.
// Filter: 0 Off, 1 Low Pass, 2 High Pass, 3 Band Pass.
struct OscPreset
{
    int   wave;
    int   voices;
    float detune;
    float pitch;
    float level;
    int   filter;
    float cutoff;
    float resonance;
};

// How far each MPE input reaches for a preset (0..1, same as the mpe_* parameters).
struct MpeDepth
{
    float bend = 1.0f, pressure = 1.0f, slide = 1.0f;
};

struct Preset
{
    const char* category;   // "" for the default patch; otherwise Bass, Pad, Lead, Pluck, Other or MPE
    const char* name;
    OscPreset osc[numOscs];
    float attack, decay, sustain, release, master;
    bool mpe = false;       // true for presets built for an MPE controller
    MpeDepth depth {};
};

// The dropdown's filter: every preset, only MPE presets, or only the rest.
enum class PresetFilter { All = 0, Mpe, NonMpe };

inline bool presetMatches (const Preset& preset, PresetFilter filter) noexcept
{
    switch (filter)
    {
        case PresetFilter::Mpe:    return preset.mpe;
        case PresetFilter::NonMpe: return ! preset.mpe;
        case PresetFilter::All:
        default:                   return true;
    }
}

// Presets are grouped by category, and the dropdown lists them in this order.
inline const Preset presetList[] {
    { "", "Default",
      { { 0, 3, 10.0f,   0.0f, 0.5f, 1,  900.0f, 0.3f },
        { 1, 1,  0.0f, -12.0f, 0.3f, 0,  900.0f, 0.3f },
        { 2, 1,  0.0f,   0.0f, 0.4f, 0,  900.0f, 0.3f } },
      0.01f, 0.3f, 0.8f, 0.5f, 0.5f },

    // ---- Bass ------------------------------------------------------------------

    // Long, heavy bass: a low saw with a dark filter, a sine underneath, and a
    // slow decay and long release so notes ring out.
    { "Bass", "Deep Bass (Long)",
      { { 0, 3,  8.0f, -12.0f, 0.6f,  1, 450.0f, 0.35f },
        { 2, 1,  0.0f, -12.0f, 0.45f, 0, 900.0f, 0.3f },
        { 1, 1,  0.0f, -24.0f, 0.0f,  0, 900.0f, 0.3f } },
      0.02f, 1.5f, 0.6f, 1.8f, 0.5f },

    { "Bass", "Sub Bass",
      { { 2, 1,  0.0f, 0.0f, 0.9f, 0, 900.0f, 0.3f },
        { 0, 1,  0.0f, 0.0f, 0.0f, 0, 900.0f, 0.3f },
        { 0, 1,  0.0f, 0.0f, 0.0f, 0, 900.0f, 0.3f } },
      0.005f, 0.1f, 0.9f, 0.15f, 0.5f },

    // Two stacked detuned saws, a dark low pass with resonance for the growl.
    { "Bass", "Reese Bass",
      { { 0, 5, 30.0f, -12.0f, 0.45f, 1, 600.0f, 0.4f },
        { 0, 5, 30.0f, -12.0f, 0.45f, 1, 600.0f, 0.4f },
        { 2, 1,  0.0f, -12.0f, 0.3f,  0, 900.0f, 0.3f } },
      0.01f, 0.4f, 0.9f, 0.4f, 0.45f },

    // Short, squelchy resonant low-pass saw: the classic acid bassline.
    { "Bass", "Acid Bass",
      { { 0, 1,  0.0f, -12.0f, 0.6f, 1,  500.0f, 0.75f },
        { 1, 1,  0.0f, -12.0f, 0.3f, 1,  900.0f, 0.5f },
        { 2, 1,  0.0f, -24.0f, 0.0f, 0,  900.0f, 0.3f } },
      0.001f, 0.25f, 0.2f, 0.12f, 0.5f },

    // Square with a detuned triangle: round and rubbery, good for funk.
    { "Bass", "Rubber Bass",
      { { 1, 1,  0.0f, -12.0f, 0.5f, 1, 700.0f, 0.35f },
        { 0, 2,  6.0f, -12.0f, 0.3f, 1, 700.0f, 0.35f },
        { 2, 1,  0.0f, -12.0f, 0.3f, 0, 900.0f, 0.3f } },
      0.005f, 0.6f, 0.5f, 0.25f, 0.5f },

    // Two wide saw stacks behind a resonant band-pass: a vocal, growling bass.
    { "Bass", "Growl Bass",
      { { 0, 3, 18.0f, -12.0f, 0.45f, 3, 400.0f, 0.6f },
        { 0, 3, 18.0f, -12.0f, 0.4f,  1, 500.0f, 0.5f },
        { 2, 1,  0.0f, -24.0f, 0.3f,  0, 900.0f, 0.3f } },
      0.01f, 0.9f, 0.7f, 0.5f, 0.5f },

    // Square and sine sub with a closed filter: a hollow, round bass.
    { "Bass", "Hollow Sub",
      { { 1, 1,  0.0f, -12.0f, 0.4f, 1, 300.0f, 0.2f },
        { 2, 1,  0.0f, -12.0f, 0.6f, 0, 900.0f, 0.3f },
        { 2, 1,  0.0f,   0.0f, 0.0f, 0, 900.0f, 0.3f } },
      0.003f, 0.4f, 0.8f, 0.3f, 0.5f },

    // Punchy bass with no sustain: each note is a short, tight hit.
    { "Bass", "Pluck Bass",
      { { 0, 1,  0.0f, -12.0f, 0.7f, 1, 600.0f, 0.4f },
        { 2, 1,  0.0f, -12.0f, 0.5f, 0, 900.0f, 0.3f },
        { 2, 1,  0.0f,   0.0f, 0.0f, 0, 900.0f, 0.3f } },
      0.001f, 0.15f, 0.0f, 0.1f, 0.5f },

    // ---- Pad -------------------------------------------------------------------

    { "Pad", "Warm Pad",
      { { 3, 5, 25.0f,   0.0f, 0.5f,  1, 1800.0f, 0.15f },
        { 2, 1,  0.0f,  12.0f, 0.25f, 0, 1800.0f, 0.15f },
        { 0, 3, 20.0f, -12.0f, 0.2f,  1,  900.0f, 0.1f } },
      0.8f, 1.0f, 0.8f, 1.5f, 0.5f },

    // Breathy triangles with a sine shimmer an octave up, slow to open.
    { "Pad", "Air Pad",
      { { 3, 3, 10.0f,  0.0f, 0.5f, 0, 8000.0f, 0.1f },
        { 2, 1,  0.0f, 12.0f, 0.2f, 0, 8000.0f, 0.1f },
        { 2, 1,  0.0f,  0.0f, 0.0f, 0, 8000.0f, 0.1f } },
      1.2f, 1.5f, 0.85f, 2.5f, 0.5f },

    // Dark, detuned saws behind a low pass: moody and deep.
    { "Pad", "Dark Pad",
      { { 0, 5, 18.0f,  0.0f, 0.45f, 1, 700.0f, 0.2f },
        { 1, 3, 12.0f, -12.0f, 0.25f, 1, 700.0f, 0.2f },
        { 2, 1,  0.0f, -12.0f, 0.3f,  0, 900.0f, 0.2f } },
      1.5f, 1.5f, 0.8f, 2.0f, 0.5f },

    // Sine pad with a glassy triangle octave, high-passed for shine.
    { "Pad", "Glass Pad",
      { { 2, 3, 15.0f,  0.0f, 0.45f, 0, 8000.0f, 0.2f },
        { 3, 3, 15.0f, 12.0f, 0.3f,  2, 1500.0f, 0.2f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 8000.0f, 0.2f } },
      0.6f, 1.2f, 0.8f, 1.8f, 0.5f },

    // Seven detuned saws, slow attack: a wide string section.
    { "Pad", "String Ensemble",
      { { 0, 7, 12.0f, 0.0f, 0.4f,  1, 2500.0f, 0.1f },
        { 0, 5, 15.0f, 0.0f, 0.25f, 1, 2500.0f, 0.1f },
        { 2, 1,  0.0f, 0.0f, 0.0f,  0, 2500.0f, 0.1f } },
      0.4f, 0.8f, 0.85f, 0.9f, 0.5f },

    // ---- Lead ------------------------------------------------------------------

    { "Lead", "Saw Lead",
      { { 0, 3, 15.0f,  0.0f, 0.5f,  1, 4000.0f, 0.3f },
        { 0, 1,  0.0f, 12.0f, 0.25f, 0, 4000.0f, 0.3f },
        { 1, 1,  0.0f,  0.0f, 0.0f,  0, 4000.0f, 0.3f } },
      0.01f, 0.2f, 0.7f, 0.3f, 0.5f },

    // Seven-voice saw stack with a wide detune, an octave-up layer for sparkle.
    { "Lead", "Supersaw Lead",
      { { 0, 7, 35.0f,   0.0f, 0.45f, 1, 6000.0f, 0.2f },
        { 0, 5, 20.0f,  12.0f, 0.2f,  0, 6000.0f, 0.2f },
        { 1, 1,  0.0f,   0.0f, 0.0f,  0, 6000.0f, 0.2f } },
      0.01f, 0.25f, 0.75f, 0.35f, 0.5f },

    // A resonant band-pass square with a bright saw octave on top: vocal and nasal.
    { "Lead", "Screamer",
      { { 1, 1,  0.0f,  0.0f, 0.5f,  3, 1800.0f, 0.7f },
        { 0, 3, 15.0f, 12.0f, 0.3f,  1, 5000.0f, 0.3f },
        { 2, 1,  0.0f, 24.0f, 0.15f, 0, 5000.0f, 0.3f } },
      0.005f, 0.4f, 0.6f, 0.25f, 0.5f },

    // Slow attack so notes swell into each other, like a legato synth lead.
    { "Lead", "Legato Swell",
      { { 0, 2,  6.0f,  0.0f, 0.5f,  1, 3000.0f, 0.25f },
        { 3, 1,  0.0f, 12.0f, 0.3f,  0, 3000.0f, 0.25f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 3000.0f, 0.25f } },
      0.08f, 0.2f, 0.85f, 0.3f, 0.5f },

    // A square with a high-pass sweep feel: thin, pitchy, sci-fi.
    { "Lead", "Laser Lead",
      { { 1, 1,  0.0f,  0.0f, 0.5f, 2,  800.0f, 0.5f },
        { 0, 1,  0.0f, 12.0f, 0.3f, 0, 4000.0f, 0.3f },
        { 2, 1,  0.0f,  0.0f, 0.0f, 0,  800.0f, 0.3f } },
      0.001f, 0.8f, 0.3f, 0.4f, 0.5f },

    // Detuned saws behind a low-pass with resonance. Assign the LFO to Cutoff for a wobble.
    { "Lead", "Wobble Lead",
      { { 0, 3, 20.0f,  0.0f, 0.5f,  1, 1200.0f, 0.5f },
        { 1, 1,  0.0f, 12.0f, 0.25f, 1, 1200.0f, 0.5f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 1200.0f, 0.5f } },
      0.02f, 0.3f, 0.8f, 0.3f, 0.5f },

    // Soft, airy triangle stack that opens up. Good for melodies over pads.
    { "Lead", "Air Lead",
      { { 3, 3, 12.0f,  0.0f, 0.5f,  1, 6000.0f, 0.1f },
        { 2, 1,  0.0f, 12.0f, 0.3f,  0, 6000.0f, 0.1f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 6000.0f, 0.1f } },
      0.15f, 0.4f, 0.85f, 0.8f, 0.5f },

    // Breathy sine with a triangle octave: soft and flute-like.
    { "Lead", "Flute Lead",
      { { 2, 1,  0.0f,  0.0f, 0.6f, 0, 8000.0f, 0.1f },
        { 3, 1,  0.0f, 12.0f, 0.2f, 0, 8000.0f, 0.1f },
        { 2, 1,  0.0f,  0.0f, 0.0f, 0, 8000.0f, 0.1f } },
      0.12f, 0.3f, 0.85f, 0.3f, 0.5f },

    // Two saws with a square an octave up, the tone reset on each note: a sync-style lead.
    { "Lead", "Sync Lead",
      { { 0, 2,  4.0f,  0.0f, 0.45f, 1, 3500.0f, 0.35f },
        { 1, 1,  0.0f, 12.0f, 0.3f,  1, 3500.0f, 0.35f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 3500.0f, 0.35f } },
      0.01f, 0.3f, 0.7f, 0.3f, 0.5f },

    // ---- Pluck -----------------------------------------------------------------

    { "Pluck", "Pluck",
      { { 0, 1,  0.0f,  0.0f, 0.6f,  1, 2200.0f, 0.4f },
        { 1, 1,  0.0f, 12.0f, 0.3f,  0, 2200.0f, 0.4f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 2200.0f, 0.4f } },
      0.002f, 0.25f, 0.0f, 0.15f, 0.5f },

    { "Pluck", "Bright Pluck",
      { { 0, 1,  0.0f,  0.0f, 0.6f,  1, 3500.0f, 0.35f },
        { 1, 1,  0.0f, 12.0f, 0.25f, 1, 4000.0f, 0.3f },
        { 3, 1,  0.0f, 24.0f, 0.1f,  0, 4000.0f, 0.3f } },
      0.001f, 0.3f, 0.0f, 0.2f, 0.5f },

    // A sine with a triangle octave: the glassy tone of a kalimba.
    { "Pluck", "Kalimba",
      { { 2, 1,  0.0f, 12.0f, 0.6f,  0, 4000.0f, 0.2f },
        { 3, 1,  0.0f, 24.0f, 0.25f, 0, 4000.0f, 0.2f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 4000.0f, 0.2f } },
      0.001f, 0.6f, 0.0f, 0.5f, 0.5f },

    // Triangle plus a sine an octave up: a woody, hollow marimba.
    { "Pluck", "Marimba",
      { { 3, 1,  0.0f,  0.0f, 0.6f,  0, 4000.0f, 0.2f },
        { 2, 1,  0.0f, 12.0f, 0.3f,  0, 4000.0f, 0.2f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 4000.0f, 0.2f } },
      0.001f, 0.35f, 0.0f, 0.25f, 0.5f },

    // Short, squelchy resonant low-pass saw: the acid stab.
    { "Pluck", "Acid Pluck",
      { { 0, 1,  0.0f,   0.0f, 0.6f,  1,  800.0f, 0.75f },
        { 1, 1,  0.0f, -12.0f, 0.3f,  1, 1500.0f, 0.5f },
        { 2, 1,  0.0f,   0.0f, 0.0f,  0,  800.0f, 0.5f } },
      0.001f, 0.18f, 0.05f, 0.12f, 0.5f },

    // Band-pass saw and a square an octave up: a twangy, sitar-like buzz.
    { "Pluck", "Sitar Buzz",
      { { 0, 1,  0.0f,  0.0f, 0.55f, 3, 1200.0f, 0.6f },
        { 1, 1,  0.0f, 12.0f, 0.25f, 1, 2500.0f, 0.4f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 2500.0f, 0.4f } },
      0.001f, 0.5f, 0.3f, 0.4f, 0.5f },

    // Two detuned squares an octave apart with a sine sub: a plucked, hollow stab.
    { "Pluck", "Hollow Stab",
      { { 1, 3,  8.0f,  0.0f, 0.45f, 1, 2000.0f, 0.3f },
        { 1, 1,  0.0f, 12.0f, 0.25f, 0, 2000.0f, 0.3f },
        { 2, 1,  0.0f, -12.0f, 0.3f, 0, 2000.0f, 0.3f } },
      0.001f, 0.25f, 0.2f, 0.3f, 0.5f },

    // A saw with a slow-moving sine octave: a plucked harp string that rings.
    { "Pluck", "Harp Pluck",
      { { 0, 3,  6.0f,  0.0f, 0.45f, 1, 2500.0f, 0.15f },
        { 3, 1,  0.0f, 12.0f, 0.25f, 0, 2500.0f, 0.15f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 2500.0f, 0.15f } },
      0.001f, 0.9f, 0.0f, 0.9f, 0.5f },

    // Short, bright and dry: a pizzicato string.
    { "Pluck", "Pizzicato",
      { { 0, 1,  0.0f,  0.0f, 0.6f, 1, 1800.0f, 0.3f },
        { 1, 1,  0.0f, 12.0f, 0.2f, 1, 1800.0f, 0.3f },
        { 2, 1,  0.0f,  0.0f, 0.0f, 0, 1800.0f, 0.3f } },
      0.001f, 0.12f, 0.0f, 0.08f, 0.5f },

    // ---- Other -----------------------------------------------------------------

    // Pure sine with a high-passed triangle shimmer on top: bell-like and clear.
    { "Other", "Glass Bell",
      { { 2, 1,  0.0f, 12.0f, 0.5f,  0, 2000.0f, 0.2f },
        { 2, 1,  0.0f, 24.0f, 0.25f, 0, 2000.0f, 0.2f },
        { 3, 1,  0.0f,  0.0f, 0.15f, 2, 2000.0f, 0.2f } },
      0.001f, 1.8f, 0.0f, 2.0f, 0.5f },

    // Square and sine drawbars with a sustained, unmoving envelope.
    { "Other", "Organ",
      { { 1, 1,  0.0f,  0.0f, 0.4f,  0, 8000.0f, 0.1f },
        { 2, 1,  0.0f, 12.0f, 0.35f, 0, 8000.0f, 0.1f },
        { 2, 1,  0.0f, -12.0f, 0.3f, 0, 8000.0f, 0.1f } },
      0.005f, 0.2f, 1.0f, 0.1f, 0.5f },

    // Two detuned saws with a fast swell and a low-pass that opens: a brass hit.
    { "Other", "Brass Stab",
      { { 0, 3,  8.0f,  0.0f, 0.5f,  1, 1500.0f, 0.25f },
        { 0, 3,  8.0f, -12.0f, 0.4f, 1,  900.0f, 0.2f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0,  900.0f, 0.2f } },
      0.04f, 0.35f, 0.6f, 0.2f, 0.5f },

    // A high-passed saw stack with a long swell: a rising sweep for transitions.
    // Assign the LFO to Cutoff for an extra sweep.
    { "Other", "Riser FX",
      { { 0, 5, 40.0f,  0.0f, 0.4f, 2,  300.0f, 0.5f },
        { 3, 3, 30.0f, 12.0f, 0.3f, 2,  400.0f, 0.5f },
        { 2, 1,  0.0f,  0.0f, 0.0f, 0,  400.0f, 0.5f } },
      3.0f, 2.0f, 1.0f, 0.5f, 0.5f },

    // Slow, wide, dark drone for ambient textures.
    { "Other", "Sci-fi Drone",
      { { 3, 3, 25.0f, -12.0f, 0.5f,  1, 600.0f, 0.45f },
        { 1, 1,  0.0f, -24.0f, 0.35f, 1, 600.0f, 0.45f },
        { 2, 1,  0.0f,  12.0f, 0.2f,  0, 600.0f, 0.45f } },
      2.0f, 2.0f, 1.0f, 3.0f, 0.5f },

    // Two square waves and a tiny sine: 8-bit, no filtering.
    { "Other", "Chiptune",
      { { 1, 1,  0.0f,  0.0f, 0.5f, 0, 8000.0f, 0.1f },
        { 1, 1,  0.0f, 12.0f, 0.3f, 0, 8000.0f, 0.1f },
        { 2, 1,  0.0f,  0.0f, 0.0f, 0, 8000.0f, 0.1f } },
      0.001f, 0.1f, 0.7f, 0.05f, 0.5f },

    // ---- MPE -------------------------------------------------------------------
    // Built for an MPE controller: pressure opens the filter, slide moves the
    // resonance, and pitch bend bends each note. The depth values set how far each
    // input reaches. Filters are on so pressure and slide have something to change.

    // A bright saw stack behind a low pass: press harder to open it, slide for growl.
    { "MPE", "Expressive Lead",
      { { 0, 3, 12.0f,   0.0f, 0.5f,  1, 1200.0f, 0.35f },
        { 1, 1,  0.0f,  12.0f, 0.25f, 1, 1200.0f, 0.35f },
        { 2, 1,  0.0f,   0.0f, 0.0f,  0, 1200.0f, 0.35f } },
      0.01f, 0.2f, 0.8f, 0.3f, 0.5f,
      true, { 1.0f, 1.0f, 1.0f } },

    // Soft triangles and a detuned saw: the pad swells as you press into it.
    { "MPE", "Breathing Pad",
      { { 3, 5, 20.0f,   0.0f, 0.45f, 1,  800.0f, 0.2f },
        { 0, 3, 15.0f, -12.0f, 0.3f,  1,  600.0f, 0.2f },
        { 2, 1,  0.0f,   0.0f, 0.0f,  0,  800.0f, 0.2f } },
      1.2f, 1.5f, 0.85f, 2.0f, 0.5f,
      true, { 0.5f, 1.0f, 0.8f } },

    // A saw and a resonant square an octave down: slide the note for a squelchy growl.
    { "MPE", "Slide Bass",
      { { 0, 1,  0.0f, -12.0f, 0.6f,  1, 400.0f, 0.5f },
        { 1, 1,  0.0f, -12.0f, 0.3f,  1, 600.0f, 0.4f },
        { 2, 1,  0.0f, -24.0f, 0.0f,  0, 600.0f, 0.4f } },
      0.005f, 0.3f, 0.6f, 0.15f, 0.5f,
      true, { 0.8f, 0.8f, 1.0f } },

    // A plucked triangle with a square octave: bend notes up and down as you play.
    { "MPE", "Bend Pluck",
      { { 3, 1,  0.0f,   0.0f, 0.6f,  1, 2500.0f, 0.3f },
        { 1, 1,  0.0f,  12.0f, 0.25f, 1, 2500.0f, 0.3f },
        { 2, 1,  0.0f,   0.0f, 0.0f,  0, 2500.0f, 0.3f } },
      0.001f, 0.4f, 0.0f, 0.3f, 0.5f,
      true, { 1.0f, 0.7f, 0.6f } },

    // A sine and a band-pass triangle: a vocal lead that opens and bends with the hand.
    { "MPE", "Vox Lead",
      { { 2, 1,  0.0f,   0.0f, 0.5f,  3, 1000.0f, 0.6f },
        { 3, 1,  0.0f,  12.0f, 0.25f, 3, 1400.0f, 0.5f },
        { 2, 1,  0.0f,   0.0f, 0.0f,  0, 1400.0f, 0.5f } },
      0.05f, 0.3f, 0.85f, 0.4f, 0.5f,
      true, { 0.7f, 1.0f, 1.0f } },

    // Slow, wide sine drone with a glassy octave: slide to shift its colour.
    { "MPE", "Glass Drone",
      { { 2, 3,  8.0f,   0.0f, 0.5f,  1, 3000.0f, 0.2f },
        { 3, 1,  0.0f,  12.0f, 0.2f,  1, 3000.0f, 0.2f },
        { 2, 1,  0.0f, -12.0f, 0.2f,  1, 3000.0f, 0.2f } },
      2.0f, 2.0f, 1.0f, 3.0f, 0.5f,
      true, { 0.3f, 1.0f, 0.8f } },
};
}
