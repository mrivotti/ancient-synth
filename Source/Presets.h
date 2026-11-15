#pragma once

#include "Parameters.h"

namespace ancient
{
// Values for one wave. Wave: 0 Saw, 1 Square, 2 Sine, 3 Triangle, 4 Wavetable.
// Filter: 0 Off, 1 Low Pass, 2 High Pass, 3 Band Pass.
// Table and position only matter for the Wavetable wave: table 0 Morph, 1 Vowel,
// 2 Pulse, 3 Organ, 4 Fold, 5 Ghost; position 0..1 picks the frame.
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
    int   table = 0;
    float position = 0.0f;
};

// How far each MPE input reaches for a preset (0..1, same as the mpe_* parameters).
struct MpeDepth
{
    float bend = 1.0f, pressure = 1.0f, slide = 1.0f;
    float morph = 0.0f;     // how far pressure moves each wavetable's Position
    float lock = 0.0f;      // Pitch Lock: the dead zone that keeps a slightly off note in tune
};

// One assignment in a preset: a knob's parameter ID and the amount, -1..1.
struct LfoAssign
{
    const char* param;   // e.g. "osc1_cutoff"; nullptr ends the list
    float amount;
};

// How a preset sets one LFO. A preset that doesn't use an LFO leaves it alone.
struct LfoSetup
{
    bool used = false;
    int shape = 0;                // 0 Sine, 1 Triangle, 2 Saw, 3 Square
    int mode = 0;                 // 0 Hz, 1 Seconds, 2 Tempo
    float rate = 1.0f;            // Hz, or seconds per cycle in Seconds mode
    int division = 4;             // Tempo mode: index into the division list (4 is 1/4)
    LfoAssign assigns[3] {};
};

// How a preset sets one Random source: how often it picks a value, how much it glides, and its knobs.
struct RandomSetup
{
    bool used = false;
    float rate = 2.0f;      // Hz
    float smooth = 0.0f;    // 0 steps to each value, 1 glides slowly
    LfoAssign assigns[4] {};
};

// How a preset sets one ADSR source: its delay and shape, and its knobs. It runs while a note is held.
struct AdsrSetup
{
    bool used = false;
    float delay = 0.0f, attack = 0.05f, decay = 0.3f, sustain = 0.6f, release = 0.5f;
    LfoAssign assigns[4] {};
};

struct Preset
{
    const char* category;   // "" for the default patch; otherwise Bass, Pad, Lead, Pluck, Other or MPE
    const char* name;
    OscPreset osc[numOscs];
    float attack, decay, sustain, release, master;
    bool mpe = false;       // true for presets built for an MPE controller
    MpeDepth depth {};
    LfoSetup lfos[numLfos] {};
    int routes[numOscs] { 0, 1, 2 };   // the filter each wave feeds
    RandomSetup randoms[numRandoms] {};
    AdsrSetup adsrs[numAdsrs] {};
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
    // slow decay and long release so notes ring out. The envelope opens the filter on each note.
    { "Bass", "Deep Bass (Long)",
      { { 0, 3,  8.0f, -12.0f, 0.6f,  1, 450.0f, 0.35f },
        { 2, 1,  0.0f, -12.0f, 0.45f, 0, 900.0f, 0.3f },
        { 1, 1,  0.0f, -24.0f, 0.0f,  0, 900.0f, 0.3f } },
      0.02f, 1.5f, 0.6f, 1.8f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.02f, 1.5f, 0.3f, 1.8f, { { "osc1_cutoff", 0.35f } } } } },

    { "Bass", "Sub Bass",
      { { 2, 1,  0.0f, 0.0f, 0.9f, 0, 900.0f, 0.3f },
        { 0, 1,  0.0f, 0.0f, 0.0f, 0, 900.0f, 0.3f },
        { 0, 1,  0.0f, 0.0f, 0.0f, 0, 900.0f, 0.3f } },
      0.005f, 0.1f, 0.9f, 0.15f, 0.5f },

    // Two stacked detuned saws, a dark low pass with resonance for the growl.
    // A slow random detune drift makes the stacks beat and move like a real Reese.
    { "Bass", "Reese Bass",
      { { 0, 5, 30.0f, -12.0f, 0.45f, 1, 600.0f, 0.4f },
        { 0, 5, 30.0f, -12.0f, 0.45f, 1, 600.0f, 0.4f },
        { 2, 1,  0.0f, -12.0f, 0.3f,  0, 900.0f, 0.3f } },
      0.01f, 0.4f, 0.9f, 0.4f, 0.45f,
      false, {}, {}, { 0, 1, 2 },
      { { true, 0.4f, 0.7f, { { "osc1_detune", 0.25f }, { "osc2_detune", 0.25f } } } },
      {} },

    // Short, squelchy resonant low-pass saw: the classic acid bassline. Each note
    // snaps the resonance up and lets it fall away, for the squelch.
    { "Bass", "Acid Bass",
      { { 0, 1,  0.0f, -12.0f, 0.6f, 1,  500.0f, 0.75f },
        { 1, 1,  0.0f, -12.0f, 0.3f, 1,  900.0f, 0.5f },
        { 2, 1,  0.0f, -24.0f, 0.0f, 0,  900.0f, 0.3f } },
      0.001f, 0.25f, 0.2f, 0.12f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.001f, 0.25f, 0.2f, 0.12f, { { "osc1_resonance", 0.3f } } } } },

    // Square with a detuned triangle: round and rubbery, good for funk.
    { "Bass", "Rubber Bass",
      { { 1, 1,  0.0f, -12.0f, 0.5f, 1, 700.0f, 0.35f },
        { 0, 2,  6.0f, -12.0f, 0.3f, 1, 700.0f, 0.35f },
        { 2, 1,  0.0f, -12.0f, 0.3f, 0, 900.0f, 0.3f } },
      0.005f, 0.6f, 0.5f, 0.25f, 0.5f },

    // Two wide saw stacks behind a resonant band-pass: a vocal, growling bass.
    // A fast random nudge on the fold position makes the growl wobble.
    { "Bass", "Growl Bass",
      { { 4, 3, 18.0f, -12.0f, 0.45f, 3, 400.0f, 0.6f, 4, 0.35f },
        { 0, 3, 18.0f, -12.0f, 0.4f,  1, 500.0f, 0.5f },
        { 2, 1,  0.0f, -24.0f, 0.3f,  0, 900.0f, 0.3f } },
      0.01f, 0.9f, 0.7f, 0.5f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      { { true, 6.0f, 0.5f, { { "osc1_position", 0.3f } } } },
      {} },

    // Square and sine sub with a closed filter: a hollow, round bass.
    { "Bass", "Hollow Sub",
      { { 1, 1,  0.0f, -12.0f, 0.4f, 1, 300.0f, 0.2f },
        { 2, 1,  0.0f, -12.0f, 0.6f, 0, 900.0f, 0.3f },
        { 2, 1,  0.0f,   0.0f, 0.0f, 0, 900.0f, 0.3f } },
      0.003f, 0.4f, 0.8f, 0.3f, 0.5f },

    // Punchy bass with no sustain: each note is a short, tight hit. The envelope
    // opens the filter for the click.
    { "Bass", "Pluck Bass",
      { { 0, 1,  0.0f, -12.0f, 0.7f, 1, 600.0f, 0.4f },
        { 2, 1,  0.0f, -12.0f, 0.5f, 0, 900.0f, 0.3f },
        { 2, 1,  0.0f,   0.0f, 0.0f, 0, 900.0f, 0.3f } },
      0.001f, 0.15f, 0.0f, 0.1f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.001f, 0.15f, 0.0f, 0.1f, { { "osc1_cutoff", 0.4f } } } } },

    // ---- Pad -------------------------------------------------------------------

    // The filter waits 0.4 s, then opens slowly: the pad blooms after the note starts.
    { "Pad", "Warm Pad",
      { { 3, 5, 25.0f,   0.0f, 0.5f,  1, 1800.0f, 0.15f },
        { 2, 1,  0.0f,  12.0f, 0.25f, 0, 1800.0f, 0.15f },
        { 0, 3, 20.0f, -12.0f, 0.2f,  1,  900.0f, 0.1f } },
      0.8f, 1.0f, 0.8f, 1.5f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      {},
      { { true, 0.4f, 0.8f, 1.0f, 0.8f, 1.5f, { { "osc1_cutoff", 0.2f } } } } },

    // Breathy triangles with a sine shimmer an octave up, slow to open. The wavetable
    // morphs slowly after a short delay, and a slow random drift keeps it moving.
    { "Pad", "Air Pad",
      { { 4, 3, 10.0f,  0.0f, 0.5f, 0, 8000.0f, 0.1f, 5, 0.20f },
        { 2, 1,  0.0f, 12.0f, 0.2f, 0, 8000.0f, 0.1f },
        { 2, 1,  0.0f,  0.0f, 0.0f, 0, 8000.0f, 0.1f } },
      1.2f, 1.5f, 0.85f, 2.5f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      { { true, 0.15f, 0.9f, { { "osc1_cutoff", 0.15f } } } },
      { { true, 0.8f, 1.2f, 1.5f, 0.85f, 2.5f, { { "osc1_position", 0.3f } } } } },

    // Dark, detuned saws behind a low pass: moody and deep. A slow random filter drift.
    { "Pad", "Dark Pad",
      { { 0, 5, 18.0f,  0.0f, 0.45f, 1, 700.0f, 0.2f },
        { 1, 3, 12.0f, -12.0f, 0.25f, 1, 700.0f, 0.2f },
        { 2, 1,  0.0f, -12.0f, 0.3f,  0, 900.0f, 0.2f } },
      1.5f, 1.5f, 0.8f, 2.0f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      { { true, 0.2f, 0.8f, { { "osc1_cutoff", 0.15f } } } },
      {} },

    // Sine pad with a glassy triangle octave, high-passed for shine. A slow detune
    // shimmer on the sine stack.
    { "Pad", "Glass Pad",
      { { 2, 3, 15.0f,  0.0f, 0.45f, 0, 8000.0f, 0.2f },
        { 3, 3, 15.0f, 12.0f, 0.3f,  2, 1500.0f, 0.2f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 8000.0f, 0.2f } },
      0.6f, 1.2f, 0.8f, 1.8f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      { { true, 0.5f, 0.6f, { { "osc1_detune", 0.15f } } } },
      {} },

    // Seven detuned saws, slow attack: a wide string section. A delayed swell
    // opens the filter for each note.
    { "Pad", "String Ensemble",
      { { 0, 7, 12.0f, 0.0f, 0.4f,  1, 2500.0f, 0.1f },
        { 0, 5, 15.0f, 0.0f, 0.25f, 1, 2500.0f, 0.1f },
        { 2, 1,  0.0f, 0.0f, 0.0f,  0, 2500.0f, 0.1f } },
      0.4f, 0.8f, 0.85f, 0.9f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      {},
      { { true, 0.2f, 0.4f, 0.8f, 0.85f, 0.9f, { { "osc1_cutoff", 0.3f } } } } },

    // ---- Lead ------------------------------------------------------------------

    { "Lead", "Saw Lead",
      { { 0, 3, 15.0f,  0.0f, 0.5f,  1, 4000.0f, 0.3f },
        { 0, 1,  0.0f, 12.0f, 0.25f, 0, 4000.0f, 0.3f },
        { 1, 1,  0.0f,  0.0f, 0.0f,  0, 4000.0f, 0.3f } },
      0.01f, 0.2f, 0.7f, 0.3f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.01f, 0.2f, 0.7f, 0.3f, { { "osc1_cutoff", 0.3f } } } } },

    // Seven-voice saw stack with a wide detune, an octave-up layer for sparkle. The
    // detune drifts slowly, so the stack breathes.
    { "Lead", "Supersaw Lead",
      { { 0, 7, 35.0f,   0.0f, 0.45f, 1, 6000.0f, 0.2f },
        { 0, 5, 20.0f,  12.0f, 0.2f,  0, 6000.0f, 0.2f },
        { 1, 1,  0.0f,   0.0f, 0.0f,  0, 6000.0f, 0.2f } },
      0.01f, 0.25f, 0.75f, 0.35f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      { { true, 0.8f, 0.5f, { { "osc1_detune", 0.2f }, { "osc2_detune", 0.2f } } } },
      {} },

    // A resonant band-pass square with a bright saw octave on top: vocal and nasal.
    // Each note rings with a resonance spike that settles fast.
    { "Lead", "Screamer",
      { { 1, 1,  0.0f,  0.0f, 0.5f,  3, 1800.0f, 0.7f },
        { 0, 3, 15.0f, 12.0f, 0.3f,  1, 5000.0f, 0.3f },
        { 2, 1,  0.0f, 24.0f, 0.15f, 0, 5000.0f, 0.3f } },
      0.005f, 0.4f, 0.6f, 0.25f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.005f, 0.4f, 0.6f, 0.25f, { { "osc1_resonance", 0.2f } } } } },

    // Slow attack so notes swell into each other, like a legato synth lead. A short
    // delay lets the swell start just after the note.
    { "Lead", "Legato Swell",
      { { 0, 2,  6.0f,  0.0f, 0.5f,  1, 3000.0f, 0.25f },
        { 3, 1,  0.0f, 12.0f, 0.3f,  0, 3000.0f, 0.25f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 3000.0f, 0.25f } },
      0.08f, 0.2f, 0.85f, 0.3f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      {},
      { { true, 0.15f, 0.08f, 0.2f, 0.85f, 0.3f, { { "osc1_cutoff", 0.3f } } } } },

    // A square with a high-pass sweep feel: thin, pitchy, sci-fi. A fast random
    // jump on the wavefold position gives the zap.
    { "Lead", "Laser Lead",
      { { 4, 1,  0.0f,  0.0f, 0.5f, 2,  800.0f, 0.5f, 4, 0.70f },
        { 0, 1,  0.0f, 12.0f, 0.3f, 0, 4000.0f, 0.3f },
        { 2, 1,  0.0f,  0.0f, 0.0f, 0,  800.0f, 0.3f } },
      0.001f, 0.8f, 0.3f, 0.4f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      { { true, 12.0f, 0.1f, { { "osc1_position", 0.3f } } } },
      {} },

    // Detuned saws behind a low-pass with resonance. A triangle LFO on the cutoff gives the wobble.
    { "Lead", "Wobble Lead",
      { { 0, 3, 20.0f,  0.0f, 0.5f,  1, 1200.0f, 0.5f },
        { 1, 1,  0.0f, 12.0f, 0.25f, 1, 1200.0f, 0.5f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 1200.0f, 0.5f } },
      0.02f, 0.3f, 0.8f, 0.3f, 0.5f,
      false, {},
      { { true, 1, 2, 3.0f, 4, { { "osc1_cutoff", 0.5f } } } },
      { 0, 1, 2 } },

    // Soft, airy triangle stack that opens up. Good for melodies over pads.
    // A slow random drift on the cutoff keeps it alive.
    { "Lead", "Air Lead",
      { { 3, 3, 12.0f,  0.0f, 0.5f,  1, 6000.0f, 0.1f },
        { 2, 1,  0.0f, 12.0f, 0.3f,  0, 6000.0f, 0.1f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 6000.0f, 0.1f } },
      0.15f, 0.4f, 0.85f, 0.8f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      { { true, 0.3f, 0.9f, { { "osc1_cutoff", 0.1f } } } },
      {} },

    // Breathy sine with a triangle octave: soft and flute-like. The wavetable
    // position rises a little after the note starts.
    { "Lead", "Flute Lead",
      { { 4, 1,  0.0f,  0.0f, 0.6f, 0, 8000.0f, 0.1f, 3, 0.00f },
        { 3, 1,  0.0f, 12.0f, 0.2f, 0, 8000.0f, 0.1f },
        { 2, 1,  0.0f,  0.0f, 0.0f, 0, 8000.0f, 0.1f } },
      0.12f, 0.3f, 0.85f, 0.3f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      {},
      { { true, 0.1f, 0.12f, 0.3f, 0.85f, 0.3f, { { "osc1_position", 0.2f } } } } },

    // Two saws with a square an octave up, the tone reset on each note: a sync-style lead.
    // The second oscillator's cutoff sweeps on each note.
    { "Lead", "Sync Lead",
      { { 0, 2,  4.0f,  0.0f, 0.45f, 1, 3500.0f, 0.35f },
        { 1, 1,  0.0f, 12.0f, 0.3f,  1, 3500.0f, 0.35f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 3500.0f, 0.35f } },
      0.01f, 0.3f, 0.7f, 0.3f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.01f, 0.3f, 0.7f, 0.3f, { { "osc2_cutoff", 0.3f } } } } },

    // ---- Pluck -----------------------------------------------------------------

    { "Pluck", "Pluck",
      { { 0, 1,  0.0f,  0.0f, 0.6f,  1, 2200.0f, 0.4f },
        { 1, 1,  0.0f, 12.0f, 0.3f,  0, 2200.0f, 0.4f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 2200.0f, 0.4f } },
      0.002f, 0.25f, 0.0f, 0.15f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.002f, 0.25f, 0.0f, 0.15f, { { "osc1_cutoff", 0.35f } } } } },

    { "Pluck", "Bright Pluck",
      { { 0, 1,  0.0f,  0.0f, 0.6f,  1, 3500.0f, 0.35f },
        { 1, 1,  0.0f, 12.0f, 0.25f, 1, 4000.0f, 0.3f },
        { 3, 1,  0.0f, 24.0f, 0.1f,  0, 4000.0f, 0.3f } },
      0.001f, 0.3f, 0.0f, 0.2f, 0.5f },

    // A sine with a triangle octave: the glassy tone of a kalimba. A tiny random
    // level flutter gives the tone its shimmer.
    { "Pluck", "Kalimba",
      { { 2, 1,  0.0f, 12.0f, 0.6f,  0, 4000.0f, 0.2f },
        { 3, 1,  0.0f, 24.0f, 0.25f, 0, 4000.0f, 0.2f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 4000.0f, 0.2f } },
      0.001f, 0.6f, 0.0f, 0.5f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      { { true, 5.0f, 0.9f, { { "osc1_level", 0.05f } } } },
      {} },

    // Triangle plus a sine an octave up: a woody, hollow marimba.
    { "Pluck", "Marimba",
      { { 3, 1,  0.0f,  0.0f, 0.6f,  0, 4000.0f, 0.2f },
        { 2, 1,  0.0f, 12.0f, 0.3f,  0, 4000.0f, 0.2f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 4000.0f, 0.2f } },
      0.001f, 0.35f, 0.0f, 0.25f, 0.5f },

    // Short, squelchy resonant low-pass saw: the acid stab. The resonance spikes on each note.
    { "Pluck", "Acid Pluck",
      { { 0, 1,  0.0f,   0.0f, 0.6f,  1,  800.0f, 0.75f },
        { 1, 1,  0.0f, -12.0f, 0.3f,  1, 1500.0f, 0.5f },
        { 2, 1,  0.0f,   0.0f, 0.0f,  0,  800.0f, 0.5f } },
      0.001f, 0.18f, 0.05f, 0.12f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.001f, 0.18f, 0.05f, 0.12f, { { "osc1_resonance", 0.2f } } } } },

    // Band-pass saw and a square an octave up: a twangy, sitar-like buzz. A fast
    // random resonance flutter gives the buzz.
    { "Pluck", "Sitar Buzz",
      { { 0, 1,  0.0f,  0.0f, 0.55f, 3, 1200.0f, 0.6f },
        { 1, 1,  0.0f, 12.0f, 0.25f, 1, 2500.0f, 0.4f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 2500.0f, 0.4f } },
      0.001f, 0.5f, 0.3f, 0.4f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      { { true, 7.0f, 0.2f, { { "osc1_resonance", 0.1f } } } },
      {} },

    // Two detuned squares an octave apart with a sine sub: a plucked, hollow stab.
    // The wavetable morphs on each hit.
    { "Pluck", "Hollow Stab",
      { { 4, 3,  8.0f,  0.0f, 0.45f, 1, 2000.0f, 0.3f, 2, 0.40f },
        { 1, 1,  0.0f, 12.0f, 0.25f, 0, 2000.0f, 0.3f },
        { 2, 1,  0.0f, -12.0f, 0.3f, 0, 2000.0f, 0.3f } },
      0.001f, 0.25f, 0.2f, 0.3f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.001f, 0.25f, 0.2f, 0.3f, { { "osc1_position", 0.3f } } } } },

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
      0.001f, 0.12f, 0.0f, 0.08f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.001f, 0.12f, 0.0f, 0.08f, { { "osc1_cutoff", 0.2f } } } } },

    // ---- Other -----------------------------------------------------------------

    // Pure sine with a high-passed triangle shimmer on top: bell-like and clear. The
    // shimmer fades in a moment after the strike.
    { "Other", "Glass Bell",
      { { 2, 1,  0.0f, 12.0f, 0.5f,  0, 2000.0f, 0.2f },
        { 2, 1,  0.0f, 24.0f, 0.25f, 0, 2000.0f, 0.2f },
        { 3, 1,  0.0f,  0.0f, 0.15f, 2, 2000.0f, 0.2f } },
      0.001f, 1.8f, 0.0f, 2.0f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      {},
      { { true, 0.4f, 0.2f, 1.8f, 0.0f, 2.0f, { { "osc2_level", 0.25f } } } } },

    // Square and sine drawbars with a sustained, unmoving envelope. A fast random
    // flicker on the level gives it the Leslie-speaker feel.
    { "Other", "Organ",
      { { 4, 1,  0.0f,  0.0f, 0.4f,  0, 8000.0f, 0.1f, 3, 0.25f },
        { 2, 1,  0.0f, 12.0f, 0.35f, 0, 8000.0f, 0.1f },
        { 2, 1,  0.0f, -12.0f, 0.3f, 0, 8000.0f, 0.1f } },
      0.005f, 0.2f, 1.0f, 0.1f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      { { true, 6.0f, 0.1f, { { "osc1_level", 0.04f } } } },
      {} },

    // Two detuned saws with a fast swell and a low-pass that opens: a brass hit.
    { "Other", "Brass Stab",
      { { 0, 3,  8.0f,  0.0f, 0.5f,  1, 1500.0f, 0.25f },
        { 0, 3,  8.0f, -12.0f, 0.4f, 1,  900.0f, 0.2f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0,  900.0f, 0.2f } },
      0.04f, 0.35f, 0.6f, 0.2f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.04f, 0.35f, 0.6f, 0.2f, { { "osc1_cutoff", 0.4f } } } } },

    // A high-passed saw stack with a long swell: a rising sweep for transitions.
    // A triangle LFO on the cutoff adds an extra sweep, and the envelope rises
    // over three seconds.
    { "Other", "Riser FX",
      { { 4, 5, 40.0f,  0.0f, 0.4f, 2,  300.0f, 0.5f, 5, 0.00f },
        { 3, 3, 30.0f, 12.0f, 0.3f, 2,  400.0f, 0.5f },
        { 2, 1,  0.0f,  0.0f, 0.0f, 0,  400.0f, 0.5f } },
      3.0f, 2.0f, 1.0f, 0.5f, 0.5f,
      false, {}, { { true, 0, 0, 0.2f, 4, { { "osc1_position", 0.5f } } } }, { 0, 1, 2 },
      {},
      { { true, 0.0f, 3.0f, 2.0f, 1.0f, 0.5f, { { "osc1_cutoff", 0.5f } } } } },

    // Slow, wide, dark drone for ambient textures. The wavetable position drifts
    // slowly, so the drone keeps evolving.
    { "Other", "Sci-fi Drone",
      { { 4, 3, 25.0f, -12.0f, 0.5f,  1, 600.0f, 0.45f, 0, 0.60f },
        { 1, 1,  0.0f, -24.0f, 0.35f, 1, 600.0f, 0.45f },
        { 2, 1,  0.0f,  12.0f, 0.2f,  0, 600.0f, 0.45f } },
      2.0f, 2.0f, 1.0f, 3.0f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      { { true, 0.3f, 0.95f, { { "osc1_position", 0.4f } } } },
      { { true, 1.5f, 2.0f, 2.0f, 1.0f, 3.0f, { { "osc2_cutoff", 0.3f } } } } },

    // Two square waves and a tiny sine: 8-bit, no filtering. A quick random level
    // flip makes the blips.
    { "Other", "Chiptune",
      { { 1, 1,  0.0f,  0.0f, 0.5f, 0, 8000.0f, 0.1f },
        { 1, 1,  0.0f, 12.0f, 0.3f, 0, 8000.0f, 0.1f },
        { 2, 1,  0.0f,  0.0f, 0.0f, 0, 8000.0f, 0.1f } },
      0.001f, 0.1f, 0.7f, 0.05f, 0.5f,
      false, {}, {}, { 0, 1, 2 },
      { { true, 4.0f, 0.0f, { { "osc1_level", 0.2f } } } },
      {} },

    // ---- MPE -------------------------------------------------------------------
    // Built for an MPE controller. Pressure opens the filter from a dark base
    // (up to two octaves), slide moves cutoff by up to an octave and resonance,
    // and pitch bend is scaled by the bend depth. The bend depth is kept small
    // (0.1 to 0.35): the controller's bend range is up to 48 semitones, so full
    // depth bends each note by up to four octaves.

    // Saw stack behind a dark low pass. Pressure brightens it, slide adds growl.
    // The envelope opens the filter a touch on each note.
    { "MPE", "Expressive Lead",
      { { 0, 3, 10.0f,   0.0f, 0.50f, 1,  700.0f, 0.35f },
        { 1, 1,  0.0f,  12.0f, 0.20f, 1,  700.0f, 0.35f },
        { 2, 1,  0.0f,   0.0f, 0.00f, 0, 1200.0f, 0.20f } },
      0.01f, 0.25f, 0.8f, 0.3f, 0.5f,
      true, { 0.20f, 1.00f, 0.80f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.01f, 0.25f, 0.8f, 0.3f, { { "osc1_cutoff", 0.2f } } } } },

    // Soft triangles and a detuned saw. Pressure opens the pad slowly, the bend stays subtle.
    // A delayed morph after the note starts, so the pad changes as it settles.
    { "MPE", "Breathing Pad",
      { { 4, 5, 18.0f,   0.0f, 0.45f, 1,  500.0f, 0.20f, 0, 0.20f },
        { 0, 3, 14.0f, -12.0f, 0.25f, 1,  400.0f, 0.25f },
        { 2, 1,  0.0f,  12.0f, 0.12f, 1, 1200.0f, 0.10f } },
      1.2f, 1.5f, 0.85f, 2.0f, 0.5f,
      true, { 0.10f, 0.60f, 0.40f, 0.50f, 0.5f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.5f, 1.2f, 1.5f, 0.85f, 2.0f, { { "osc1_position", 0.25f } } } } },

    // Mono-style bass. Slide sweeps a resonant low pass for a squelch; a sine sub stays closed.
    // Each note sets the resonance with a quick envelope.
    { "MPE", "Slide Bass",
      { { 0, 1,  0.0f, -12.0f, 0.60f, 1, 350.0f, 0.45f },
        { 1, 1,  0.0f, -12.0f, 0.30f, 1, 350.0f, 0.45f },
        { 2, 1,  0.0f, -24.0f, 0.25f, 0, 900.0f, 0.30f } },
      0.005f, 0.25f, 0.7f, 0.12f, 0.5f,
      true, { 0.15f, 0.50f, 0.90f, 0.0f, 0.3f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.005f, 0.3f, 0.6f, 0.12f, { { "osc1_resonance", 0.2f } } } } },

    // Triangle pluck with a square octave. Bend and pressure work hardest on this one.
    // The filter snaps open on each note, then closes.
    { "MPE", "Bend Pluck",
      { { 3, 1,  0.0f,  0.0f, 0.60f, 1, 1400.0f, 0.30f },
        { 1, 1,  0.0f, 12.0f, 0.20f, 1, 2200.0f, 0.30f },
        { 2, 1,  0.0f,  0.0f, 0.00f, 0, 1200.0f, 0.30f } },
      0.001f, 0.40f, 0.0f, 0.30f, 0.5f,
      true, { 0.35f, 0.50f, 0.50f, 0.0f, 0.2f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.001f, 0.4f, 0.0f, 0.3f, { { "osc1_cutoff", 0.3f } } } } },

    // Band-pass sine and triangle, a vocal tone. Pressure moves the formant brighter.
    // A fast random shift in the vowel gives the voice some life.
    { "MPE", "Vox Lead",
      { { 4, 1,  0.0f,  0.0f, 0.50f, 3,  900.0f, 0.55f, 1, 0.00f },
        { 3, 2,  8.0f, 12.0f, 0.25f, 3, 1100.0f, 0.50f },
        { 0, 1,  0.0f, -12.0f, 0.12f, 1,  800.0f, 0.30f } },
      0.05f, 0.30f, 0.85f, 0.40f, 0.5f,
      true, { 0.12f, 0.80f, 0.70f, 0.90f, 0.6f }, {}, { 0, 1, 2 },
      { { true, 5.0f, 0.8f, { { "osc1_position", 0.15f } } } },
      {} },

    // Slow sine drone with a glassy octave. Pressure opens it; slide adds a little colour.
    // The level swells in after a one-second delay.
    { "MPE", "Glass Drone",
      { { 2, 3,  8.0f,   0.0f, 0.50f, 1, 1200.0f, 0.20f },
        { 3, 1,  0.0f,  12.0f, 0.20f, 1, 1600.0f, 0.20f },
        { 2, 1,  0.0f, -12.0f, 0.20f, 1,  900.0f, 0.20f } },
      2.0f, 2.0f, 1.0f, 3.0f, 0.5f,
      true, { 0.05f, 1.00f, 0.30f, 0.0f, 0.7f }, {}, { 0, 1, 2 },
      { { true, 0.2f, 0.9f, { { "osc2_cutoff", 0.2f } } } },
      { { true, 1.0f, 2.0f, 2.0f, 1.0f, 3.0f, { { "osc1_level", 0.2f } } } } },

    // Seven detuned saws that swell with pressure. Slide moves the resonance gently.
    { "MPE", "Ribbon Strings",
      { { 0, 7, 14.0f,   0.0f, 0.35f, 1,  600.0f, 0.15f },
        { 0, 5, 20.0f,  12.0f, 0.20f, 1,  500.0f, 0.15f },
        { 1, 1,  0.0f, -12.0f, 0.12f, 1,  400.0f, 0.20f } },
      0.5f, 0.8f, 0.9f, 1.0f, 0.5f,
      true, { 0.12f, 0.90f, 0.35f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.3f, 0.5f, 0.8f, 0.9f, 1.0f, { { "osc1_cutoff", 0.2f } } } } },

    // Sine and triangle keys with a quick decay. Pressure brightens the note as it sounds.
    { "MPE", "Soft Keys",
      { { 2, 1,  0.0f,  0.0f, 0.60f, 1,  900.0f, 0.15f },
        { 3, 1,  0.0f, 12.0f, 0.20f, 1, 1800.0f, 0.15f },
        { 2, 1,  0.0f, 24.0f, 0.08f, 0, 1800.0f, 0.15f } },
      0.002f, 0.80f, 0.35f, 0.60f, 0.5f,
      true, { 0.10f, 0.70f, 0.20f, 0.0f, 0.6f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.002f, 0.8f, 0.35f, 0.6f, { { "osc1_cutoff", 0.3f } } } } },

    // Vibrato: a sine LFO moves the saw lead's pitch a few tenths of a semitone.
    { "MPE", "Vibrato Lead",
      { { 0, 3, 10.0f,   0.0f, 0.50f, 1,  800.0f, 0.35f },
        { 1, 1,  0.0f,  12.0f, 0.20f, 1,  800.0f, 0.35f },
        { 2, 1,  0.0f,   0.0f, 0.00f, 0, 1200.0f, 0.20f } },
      0.01f, 0.25f, 0.8f, 0.3f, 0.5f,
      true, { 0.25f, 1.00f, 0.60f, 0.0f, 0.5f },
      { { true, 0, 0, 5.5f, 4, { { "osc1_pitch", 0.015f } } } },
      { 0, 1, 2 },
      {},
      { { true, 0.6f, 0.2f, 0.25f, 1.0f, 0.3f, { { "osc1_cutoff", 0.15f } } } } },

    // Tempo-synced wobble: a triangle LFO on 1/8 notes sweeps the shared filter. All three waves feed it.
    // A slow random drift moves the wavetable as well.
    { "MPE", "Tempo Wobble Pad",
      { { 3, 5, 18.0f,   0.0f, 0.45f, 1,  600.0f, 0.25f },
        { 0, 3, 14.0f, -12.0f, 0.25f, 1,  600.0f, 0.25f },
        { 2, 1,  0.0f,  12.0f, 0.12f, 1, 1200.0f, 0.10f } },
      1.2f, 1.5f, 0.85f, 2.0f, 0.5f,
      true, { 0.10f, 0.80f, 0.50f, 0.0f, 0.5f },
      { { true, 1, 2, 1.0f, 5, { { "osc1_cutoff", 0.30f } } } },
      { 0, 0, 0 },
      { { true, 0.7f, 0.6f, { { "osc1_position", 0.15f } } } },
      {} },

    // Tremolo: a sine LFO pulses the level of the second saw stack. Pressure opens the filter.
    // The strings bloom after a short delay.
    { "MPE", "Tremolo Strings",
      { { 0, 7, 14.0f,   0.0f, 0.35f, 1, 2500.0f, 0.15f },
        { 0, 5, 20.0f,  12.0f, 0.20f, 1, 2500.0f, 0.15f },
        { 1, 1,  0.0f, -12.0f, 0.12f, 1, 2500.0f, 0.20f } },
      0.5f, 0.8f, 0.9f, 1.0f, 0.5f,
      true, { 0.12f, 0.90f, 0.35f, 0.0f, 0.5f },
      { { true, 0, 0, 4.5f, 4, { { "osc2_level", 0.25f } } } },
      { 0, 1, 2 },
      {},
      { { true, 0.4f, 0.8f, 0.5f, 0.9f, 1.0f, { { "osc1_cutoff", 0.2f } } } } },

    // Wah: a slow triangle LFO on the band-pass filter that the saw and square feed. Pressure gives the bite.
    // A random resonance flutter adds a second layer of movement.
    { "MPE", "Pressure Wah",
      { { 0, 3, 12.0f,   0.0f, 0.45f, 3,  700.0f, 0.60f },
        { 1, 1,  0.0f, -12.0f, 0.30f, 3,  700.0f, 0.60f },
        { 2, 1,  0.0f,  12.0f, 0.15f, 0,  900.0f, 0.20f } },
      0.02f, 0.4f, 0.8f, 0.5f, 0.5f,
      true, { 0.15f, 1.00f, 0.70f, 0.0f, 0.3f },
      { { false, 0, 0, 1.0f, 4, {} },
        { true, 1, 1, 8.0f, 4, { { "osc2_cutoff", 0.20f } } } },
      { 1, 1, 2 },
      { { true, 3.0f, 0.5f, { { "osc1_resonance", 0.15f } } } },
      {} },

    // Sweep: the slide gesture sweeps a high-pass filter with strong resonance.
    // The envelope sweeps the cutoff open on each note.
    { "MPE", "Sweep Lead",
      { { 0, 3, 15.0f,  0.0f, 0.40f, 0,  400.0f, 0.50f },
        { 1, 1,  0.0f,  0.0f, 0.30f, 0,  400.0f, 0.50f },
        { 0, 1,  0.0f, 12.0f, 0.00f, 2,  600.0f, 0.50f } },
      0.01f, 0.3f, 0.8f, 0.3f, 0.5f,
      true, { 0.20f, 0.60f, 1.00f, 0.0f, 0.3f },
      {},
      { 2, 2, 2 },
      {},
      { { true, 0.0f, 0.01f, 0.4f, 0.5f, 0.3f, { { "osc1_cutoff", 0.5f } } } } },

    // Slow air: a sine LFO with a twelve-second cycle breathes the resonance of the high-passed triangle.
    // A random wavetable drift keeps the air moving.
    { "MPE", "Slow Air",
      { { 3, 3, 10.0f,  0.0f, 0.45f, 2, 1500.0f, 0.10f },
        { 2, 1,  0.0f, 12.0f, 0.20f, 2, 3000.0f, 0.10f },
        { 2, 1,  0.0f, 24.0f, 0.06f, 0, 6000.0f, 0.10f } },
      1.5f, 1.8f, 0.9f, 2.5f, 0.5f,
      true, { 0.08f, 1.00f, 0.40f, 0.0f, 0.6f },
      { { true, 0, 1, 12.0f, 4, { { "osc1_resonance", 0.15f } } } },
      { 0, 1, 2 },
      { { true, 0.1f, 1.0f, { { "osc1_position", 0.3f } } } },
      {} },

    // ---- Mellow MPE ------------------------------------------------------------
    // Soft, slow sounds. Pressure does the expressive work: it morphs the wavetable
    // and opens the filter a little.

    // A soft pad that brightens as you press. Pressure moves the Morph table from its
    // round frames toward the buzzy ones, while the slide draws the filter.
    // The morph arrives half a second after each note starts.
    { "MPE", "Velvet Morph",
      { { 4, 5, 12.0f,   0.0f, 0.45f, 1, 1400.0f, 0.15f, 0, 0.15f },
        { 2, 1,  0.0f,  12.0f, 0.15f, 0, 1800.0f, 0.10f },
        { 4, 1,  0.0f,   0.0f, 0.12f, 1,  900.0f, 0.20f, 1, 0.00f } },
      1.2f, 1.5f, 0.85f, 2.5f, 0.5f,
      true, { 0.10f, 0.50f, 0.35f, 0.80f, 0.6f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.5f, 1.2f, 1.5f, 0.85f, 2.5f, { { "osc1_position", 0.2f } } } } },

    // A drawbar organ that starts as a flute. Press to move from the flute stop
    // toward the full and reed mixes, like pulling more drawbars. A random flicker on
    // the level keeps the organ alive.
    { "MPE", "Candle Organ",
      { { 4, 3,  6.0f,   0.0f, 0.50f, 1, 2200.0f, 0.20f, 3, 0.05f },
        { 2, 1,  0.0f,  12.0f, 0.15f, 0,  900.0f, 0.10f },
        { 2, 1,  0.0f, -12.0f, 0.20f, 0,  900.0f, 0.10f } },
      0.25f, 1.0f, 1.0f, 1.2f, 0.5f,
      true, { 0.08f, 0.60f, 0.30f, 0.60f, 0.7f }, {}, { 0, 1, 2 },
      { { true, 4.0f, 0.2f, { { "osc1_level", 0.05f } } } },
      {} },

    // A vowel that glides from A toward U as you press, over a soft triangle octave.
    // A slow random drift moves the vowel between presses.
    { "MPE", "Moon Vowel",
      { { 4, 3,  8.0f,   0.0f, 0.50f, 1, 1600.0f, 0.25f, 1, 0.00f },
        { 3, 1,  0.0f,  12.0f, 0.12f, 0, 1600.0f, 0.10f },
        { 2, 1,  0.0f,   0.0f, 0.00f, 0, 1600.0f, 0.10f } },
      0.6f, 1.2f, 0.9f, 2.2f, 0.5f,
      true, { 0.12f, 0.70f, 0.50f, 0.90f, 0.5f }, {}, { 0, 1, 2 },
      { { true, 0.4f, 0.9f, { { "osc1_position", 0.2f } } } },
      {} },

    // A slow ambient swell. Ghost grain on top, a Morph table underneath, and the
    // slide draws the filter. The morph arrives after a slow delay.
    { "MPE", "Glass Tide",
      { { 4, 5, 14.0f,   0.0f, 0.40f, 1, 2600.0f, 0.20f, 5, 0.10f },
        { 4, 3, 10.0f,  12.0f, 0.20f, 1, 1800.0f, 0.15f, 0, 0.50f },
        { 2, 1,  0.0f,   0.0f, 0.00f, 0, 1800.0f, 0.10f } },
      1.8f, 2.0f, 0.9f, 3.0f, 0.5f,
      true, { 0.10f, 0.80f, 0.60f, 0.70f, 0.6f }, {}, { 0, 1, 2 },
      { { true, 0.15f, 0.9f, { { "osc2_cutoff", 0.15f } } } },
      { { true, 1.2f, 1.5f, 2.0f, 0.9f, 3.0f, { { "osc1_position", 0.2f } } } } },

    // ---- Crazy MPE -------------------------------------------------------------
    // Loud, unstable sounds. Bend is kept low, but pressure and slide do the damage.

    // A wavefolder lead. Pressure folds it harder, slide sweeps the resonant band-pass,
    // and a 5.5 Hz LFO wobbles the fold position. The envelope adds a quick fold snap.
    { "MPE", "Fold Shriek",
      { { 4, 3, 20.0f,   0.0f, 0.50f, 3, 1600.0f, 0.60f, 4, 0.20f },
        { 4, 1,  0.0f,  12.0f, 0.25f, 1, 3000.0f, 0.40f, 2, 0.40f },
        { 2, 1,  0.0f, -12.0f, 0.00f, 0,  900.0f, 0.10f } },
      0.005f, 0.3f, 0.75f, 0.25f, 0.45f,
      true, { 0.35f, 1.00f, 0.90f, 1.00f, 0.2f },
      { { true, 0, 0, 5.5f, 4, { { "osc1_position", 0.25f } } } },
      { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.005f, 0.3f, 0.4f, 0.25f, { { "osc2_cutoff", 0.3f } } } } },

    // Grainy ghost voices that stutter. A triangle LFO on 1/8 notes jumps the table
    // position, so each note flutters like a choir breathing in time.
    { "MPE", "Ghost Choir",
      { { 4, 5, 25.0f,   0.0f, 0.45f, 3, 1100.0f, 0.55f, 5, 0.00f },
        { 4, 1,  0.0f,  12.0f, 0.30f, 1, 2400.0f, 0.30f, 1, 0.30f },
        { 2, 1,  0.0f, -12.0f, 0.20f, 0,  900.0f, 0.10f } },
      0.2f, 0.6f, 0.7f, 1.0f, 0.45f,
      true, { 0.25f, 0.90f, 0.80f, 1.00f, 0.3f },
      { { false, 0, 0, 1.0f, 4, {} },
        { true, 1, 2, 1.0f, 5, { { "osc1_position", 0.50f } } } },
      { 0, 1, 2 },
      {},
      { { true, 0.25f, 0.05f, 0.3f, 0.5f, 1.0f, { { "osc2_cutoff", 0.25f } } } } },

    // Two vowel and fold stacks at full morph. Pressure takes the vowel from A to U
    // and the folded band-pass from calm to shrill. A random sweep on the vowel keeps
    // it restless.
    { "MPE", "Vowel Storm",
      { { 4, 5, 30.0f,   0.0f, 0.45f, 1, 2000.0f, 0.50f, 1, 0.00f },
        { 4, 3, 15.0f, -12.0f, 0.35f, 3,  900.0f, 0.70f, 4, 0.50f },
        { 2, 1,  0.0f,   0.0f, 0.00f, 0,  900.0f, 0.10f } },
      0.01f, 0.4f, 0.6f, 0.5f, 0.4f,
      true, { 0.50f, 1.00f, 1.00f, 1.00f, 0.2f }, {}, { 0, 1, 2 },
      { { true, 2.5f, 0.3f, { { "osc1_position", 0.2f } } } },
      { { true, 0.3f, 0.6f, 0.3f, 0.6f, 0.5f, { { "osc2_cutoff", 0.3f } } } } },

    // Seven detuned pulses that thin out as you press, under a sub organ that stays
    // close to full. Slide gives the thick, unstable wobble. A fast random detune
    // makes the stack chatter.
    { "MPE", "Pulse Meltdown",
      { { 4, 7, 35.0f,   0.0f, 0.35f, 1, 2800.0f, 0.30f, 2, 0.00f },
        { 4, 1,  0.0f, -12.0f, 0.35f, 0,  900.0f, 0.10f, 3, 0.80f },
        { 2, 1,  0.0f,  24.0f, 0.10f, 0,  900.0f, 0.10f } },
      0.05f, 1.2f, 0.5f, 1.5f, 0.4f,
      true, { 0.20f, 0.90f, 0.70f, 1.00f, 0.2f }, {}, { 0, 1, 2 },
      { { true, 9.0f, 0.1f, { { "osc1_detune", 0.3f } } } },
      {} },
};

inline constexpr int numPresets = (int) (sizeof (presetList) / sizeof (presetList[0]));
}
