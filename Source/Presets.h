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

struct Preset
{
    const char* name;
    OscPreset osc[numOscs];
    float attack, decay, sustain, release, master;
};

inline const Preset presetList[] {
    { "Default",
      { { 0, 3, 10.0f,   0.0f, 0.5f, 1,  900.0f, 0.3f },
        { 1, 1,  0.0f, -12.0f, 0.3f, 0,  900.0f, 0.3f },
        { 2, 1,  0.0f,   0.0f, 0.4f, 0,  900.0f, 0.3f } },
      0.01f, 0.3f, 0.8f, 0.5f, 0.5f },

    // Long, heavy bass: a low saw with a dark filter, a sine underneath, and a
    // slow decay and long release so notes ring out.
    { "Deep Bass (Long)",
      { { 0, 3,  8.0f, -12.0f, 0.6f, 1,  450.0f, 0.35f },
        { 2, 1,  0.0f, -12.0f, 0.45f, 0, 900.0f, 0.3f },
        { 1, 1,  0.0f, -24.0f, 0.0f,  0, 900.0f, 0.3f } },
      0.02f, 1.5f, 0.6f, 1.8f, 0.5f },

    { "Sub Bass",
      { { 2, 1,  0.0f, 0.0f, 0.9f, 0, 900.0f, 0.3f },
        { 0, 1,  0.0f, 0.0f, 0.0f, 0, 900.0f, 0.3f },
        { 0, 1,  0.0f, 0.0f, 0.0f, 0, 900.0f, 0.3f } },
      0.005f, 0.1f, 0.9f, 0.15f, 0.5f },

    // Two stacked detuned saws, a dark low pass with resonance for the growl.
    { "Reese Bass",
      { { 0, 5, 30.0f, -12.0f, 0.45f, 1, 600.0f, 0.4f },
        { 0, 5, 30.0f, -12.0f, 0.45f, 1, 600.0f, 0.4f },
        { 2, 1,  0.0f, -12.0f, 0.3f,  0, 900.0f, 0.3f } },
      0.01f, 0.4f, 0.9f, 0.4f, 0.45f },

    { "Saw Lead",
      { { 0, 3, 15.0f,  0.0f, 0.5f,  1, 4000.0f, 0.3f },
        { 0, 1,  0.0f, 12.0f, 0.25f, 0, 4000.0f, 0.3f },
        { 1, 1,  0.0f,  0.0f, 0.0f,  0, 4000.0f, 0.3f } },
      0.01f, 0.2f, 0.7f, 0.3f, 0.5f },

    { "Warm Pad",
      { { 3, 5, 25.0f,   0.0f, 0.5f,  1, 1800.0f, 0.15f },
        { 2, 1,  0.0f,  12.0f, 0.25f, 0, 1800.0f, 0.15f },
        { 0, 3, 20.0f, -12.0f, 0.2f,  1,  900.0f, 0.1f } },
      0.8f, 1.0f, 0.8f, 1.5f, 0.5f },

    { "Pluck",
      { { 0, 1,  0.0f,  0.0f, 0.6f, 1, 2200.0f, 0.4f },
        { 1, 1,  0.0f, 12.0f, 0.3f, 0, 2200.0f, 0.4f },
        { 2, 1,  0.0f,  0.0f, 0.0f, 0, 2200.0f, 0.4f } },
      0.002f, 0.25f, 0.0f, 0.15f, 0.5f },

    // ---- Leads -----------------------------------------------------------------

    // Seven-voice saw stack with a wide detune, an octave-up layer for sparkle.
    { "Supersaw Lead",
      { { 0, 7, 35.0f,   0.0f, 0.45f, 1, 6000.0f, 0.2f },
        { 0, 5, 20.0f,  12.0f, 0.2f,  0, 6000.0f, 0.2f },
        { 1, 1,  0.0f,   0.0f, 0.0f,  0, 6000.0f, 0.2f } },
      0.01f, 0.25f, 0.75f, 0.35f, 0.5f },

    // A resonant band-pass square with a bright saw octave on top: vocal and nasal.
    { "Screamer",
      { { 1, 1,  0.0f,  0.0f, 0.5f,  3, 1800.0f, 0.7f },
        { 0, 3, 15.0f, 12.0f, 0.3f,  1, 5000.0f, 0.3f },
        { 2, 1,  0.0f, 24.0f, 0.15f, 0, 5000.0f, 0.3f } },
      0.005f, 0.4f, 0.6f, 0.25f, 0.5f },

    // Slow attack so notes swell into each other, like a legato synth lead.
    { "Legato Swell",
      { { 0, 2,  6.0f,  0.0f, 0.5f,  1, 3000.0f, 0.25f },
        { 3, 1,  0.0f, 12.0f, 0.3f,  0, 3000.0f, 0.25f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 3000.0f, 0.25f } },
      0.08f, 0.2f, 0.85f, 0.3f, 0.5f },

    // A square with a high-pass sweep feel: thin, pitchy, sci-fi.
    { "Laser Lead",
      { { 1, 1,  0.0f,  0.0f, 0.5f, 2,  800.0f, 0.5f },
        { 0, 1,  0.0f, 12.0f, 0.3f, 0, 4000.0f, 0.3f },
        { 2, 1,  0.0f,  0.0f, 0.0f, 0,  800.0f, 0.3f } },
      0.001f, 0.8f, 0.3f, 0.4f, 0.5f },

    // Detuned saws behind a low-pass with resonance. Assign the LFO to Cutoff for a wobble.
    { "Wobble Lead",
      { { 0, 3, 20.0f,  0.0f, 0.5f,  1, 1200.0f, 0.5f },
        { 1, 1,  0.0f, 12.0f, 0.25f, 1, 1200.0f, 0.5f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 1200.0f, 0.5f } },
      0.02f, 0.3f, 0.8f, 0.3f, 0.5f },

    // Soft, airy triangle stack that opens up. Good for melodies over pads.
    { "Air Lead",
      { { 3, 3, 12.0f,  0.0f, 0.5f,  1, 6000.0f, 0.1f },
        { 2, 1,  0.0f, 12.0f, 0.3f,  0, 6000.0f, 0.1f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 6000.0f, 0.1f } },
      0.15f, 0.4f, 0.85f, 0.8f, 0.5f },

    // ---- Plucks ----------------------------------------------------------------

    { "Bright Pluck",
      { { 0, 1,  0.0f,  0.0f, 0.6f,  1, 3500.0f, 0.35f },
        { 1, 1,  0.0f, 12.0f, 0.25f, 1, 4000.0f, 0.3f },
        { 3, 1,  0.0f, 24.0f, 0.1f,  0, 4000.0f, 0.3f } },
      0.001f, 0.3f, 0.0f, 0.2f, 0.5f },

    // A sine with a triangle octave: the glassy tone of a kalimba.
    { "Kalimba",
      { { 2, 1,  0.0f, 12.0f, 0.6f,  0, 4000.0f, 0.2f },
        { 3, 1,  0.0f, 24.0f, 0.25f, 0, 4000.0f, 0.2f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 4000.0f, 0.2f } },
      0.001f, 0.6f, 0.0f, 0.5f, 0.5f },

    // Triangle plus a sine an octave up: a woody, hollow marimba.
    { "Marimba",
      { { 3, 1,  0.0f,  0.0f, 0.6f,  0, 4000.0f, 0.2f },
        { 2, 1,  0.0f, 12.0f, 0.3f,  0, 4000.0f, 0.2f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 4000.0f, 0.2f } },
      0.001f, 0.35f, 0.0f, 0.25f, 0.5f },

    // Short, squelchy resonant low-pass saw: the classic acid bassline stab.
    { "Acid Pluck",
      { { 0, 1,  0.0f,   0.0f, 0.6f,  1,  800.0f, 0.75f },
        { 1, 1,  0.0f, -12.0f, 0.3f,  1, 1500.0f, 0.5f },
        { 2, 1,  0.0f,   0.0f, 0.0f,  0,  800.0f, 0.5f } },
      0.001f, 0.18f, 0.05f, 0.12f, 0.5f },

    // Band-pass saw and a square an octave up: a twangy, sitar-like buzz.
    { "Sitar Buzz",
      { { 0, 1,  0.0f,  0.0f, 0.55f, 3, 1200.0f, 0.6f },
        { 1, 1,  0.0f, 12.0f, 0.25f, 1, 2500.0f, 0.4f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 2500.0f, 0.4f } },
      0.001f, 0.5f, 0.3f, 0.4f, 0.5f },

    // Pure sine with a high-passed triangle shimmer on top: bell-like and clear.
    { "Glass Bell",
      { { 2, 1,  0.0f, 12.0f, 0.5f,  0, 2000.0f, 0.2f },
        { 2, 1,  0.0f, 24.0f, 0.25f, 0, 2000.0f, 0.2f },
        { 3, 1,  0.0f,  0.0f, 0.15f, 2, 2000.0f, 0.2f } },
      0.001f, 1.8f, 0.0f, 2.0f, 0.5f },

    // Two detuned squares an octave apart with a sine sub: a plucked, hollow stab.
    { "Hollow Stab",
      { { 1, 3,  8.0f,  0.0f, 0.45f, 1, 2000.0f, 0.3f },
        { 1, 1,  0.0f, 12.0f, 0.25f, 0, 2000.0f, 0.3f },
        { 2, 1,  0.0f, -12.0f, 0.3f, 0, 2000.0f, 0.3f } },
      0.001f, 0.25f, 0.2f, 0.3f, 0.5f },
};
}
