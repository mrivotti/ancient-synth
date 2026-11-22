#pragma once

#include "Parameters.h"

namespace ancient
{
// Values for one wave. Wave: 0 Saw, 1 Square, 2 Sine, 3 Triangle, 4 Wavetable.
// Filter: 0 Off, 1 Low Pass, 2 High Pass, 3 Band Pass.
// The last three set the filter in this slot: slope, key tracking and drive. Table and position only matter for the Wavetable wave: table 0 Morph, 1 Vowel,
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
    int   slope = 0;         // the filter's slope: 0 is 12 dB, 1 is 24 dB
    float keyTrack = 0.0f;   // 0..1: how far the filter's cutoff follows the note
    float drive = 0.0f;      // 0..1: saturation into the filter
    int   fmSource = 0;      // FM and Ring: 0 Off, or 1..3 for the wave that modulates this one
    float fm = 0.0f;         // 0..1: how far it bends the phase
    float ring = 0.0f;       // 0..1: how far it is multiplied by the source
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
    bool perNote = false;         // true: every note has its own LFO, starting from the beginning
};

// How a preset sets one Random source: how often it picks a value, how much it glides, and its knobs.
struct RandomSetup
{
    bool used = false;
    float rate = 2.0f;      // Hz
    float smooth = 0.0f;    // 0 steps to each value, 1 glides slowly
    LfoAssign assigns[4] {};
    bool perNote = false;   // true: every note has its own Random value
};

// How a preset sets one ADSR source: its delay and shape, and its knobs. It runs while a note is held.
struct AdsrSetup
{
    bool used = false;
    float delay = 0.0f, attack = 0.05f, decay = 0.3f, sustain = 0.6f, release = 0.5f;
    LfoAssign assigns[4] {};
};

// The effects a preset uses, as indexes into the effect presets in Effects.h (reverbPresets, delayPresets,
// chorusPresets, drivePresets). 0 is Off. Every preset sets all four, so it sounds the same whatever was loaded before.
struct PresetFx
{
    int reverb = 0, delay = 0, chorus = 0, drive = 0;
};

// How a preset's notes are played: 0 Poly, 1 Mono, 2 Legato; the glide in seconds (Mono and Legato); and how far
// velocity sets the volume (1 fully) and moves the filter cutoffs (-1..1).
struct VoiceSetup
{
    int mode = 0;
    float glide = 0.0f;
    float velAmp = 1.0f;
    float velCutoff = 0.0f;
};

struct Preset
{
    const char* category;   // "" for the default patch; otherwise Bass, Pad, Lead, Pluck, Other or MPE
    const char* name;
    PresetFx fx;
    OscPreset osc[numOscs];
    float attack, decay, sustain, release, master;
    MpeDepth depth {};
    LfoSetup lfos[numLfos] {};
    int routes[numOscs] { 0, 1, 2 };   // the filter each wave feeds
    RandomSetup randoms[numRandoms] {};
    AdsrSetup adsrs[numAdsrs] {};
    VoiceSetup voice {};
};

// Presets are grouped by category, and the dropdown lists them in this order.
inline const Preset presetList[] {
    // Every preset works with an MPE controller: pressure, slide and bend reach each one through
    // its MPE depths. Without a controller it plays normally.
    { "", "Default", { 0, 0, 0, 0 },
      { { 0, 3, 10.0f,   0.0f, 0.5f, 1,  900.0f, 0.3f },
        { 1, 1,  0.0f, -12.0f, 0.3f, 0,  900.0f, 0.3f },
        { 2, 1,  0.0f,   0.0f, 0.4f, 0,  900.0f, 0.3f } },
      0.01f, 0.3f, 0.8f, 0.5f, 0.23f },

    // ---- Bass ---------------------------------------------------------------

    // Long, heavy bass: a low saw with a dark filter, a sine underneath, and a
    // slow decay and long release so notes ring out. The envelope opens the filter on each note.
    { "Bass", "Deep Bass (Long)", { 0, 0, 0, 1 },
      { { 0, 3,  8.0f, -12.0f, 0.6f,  1, 450.0f, 0.35f },
        { 2, 1,  0.0f, -12.0f, 0.45f, 0, 900.0f, 0.3f },
        { 1, 1,  0.0f, -24.0f, 0.0f,  0, 900.0f, 0.3f } },
      0.02f, 1.5f, 0.6f, 1.8f, 0.45f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.02f, 1.5f, 0.3f, 1.8f, { { "osc1_cutoff", 0.35f } } } } },

    { "Bass", "Sub Bass", { 0, 0, 0, 0 },
      { { 2, 1,  0.0f, 0.0f, 0.9f, 0, 900.0f, 0.3f },
        { 0, 1,  0.0f, 0.0f, 0.0f, 0, 900.0f, 0.3f },
        { 0, 1,  0.0f, 0.0f, 0.0f, 0, 900.0f, 0.3f } },
      0.005f, 0.1f, 0.9f, 0.15f, 0.50f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.7f } },

    // Two stacked detuned saws, a dark low pass with resonance for the growl.
    // A slow random detune drift makes the stacks beat and move like a real Reese.
    { "Bass", "Reese Bass", { 1, 0, 1, 2 },
      { { 0, 5, 30.0f, -12.0f, 0.45f, 1, 600.0f, 0.4f, 0, 0.0f, 0, 0.0f, 0.3f },
        { 0, 5, 30.0f, -12.0f, 0.45f, 1, 600.0f, 0.4f, 0, 0.0f, 0, 0.0f, 0.3f },
        { 2, 1,  0.0f, -12.0f, 0.3f,  0, 900.0f, 0.3f } },
      0.01f, 0.4f, 0.9f, 0.4f, 0.27f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.4f }, {}, { 0, 1, 2 },
      { { true, 0.4f, 0.7f, { { "osc1_detune", 0.25f }, { "osc2_detune", 0.25f } } } },
      {} },

    // The classic acid bassline: a squelchy resonant 24 dB low-pass saw, played Legato with a short glide.
    // Each note snaps the resonance up and lets it fall away.
    { "Bass", "Acid Bass", { 0, 2, 0, 2 },
      { { 0, 1,  0.0f, -12.0f, 0.6f, 1,  500.0f, 0.75f, 0, 0.0f, 1 },
        { 1, 1,  0.0f, -12.0f, 0.3f, 1,  900.0f, 0.5f },
        { 2, 1,  0.0f, -24.0f, 0.0f, 0,  900.0f, 0.3f } },
      0.001f, 0.25f, 0.2f, 0.12f, 0.79f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.4f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.001f, 0.25f, 0.2f, 0.12f, { { "osc1_resonance", 0.3f } } } }, { 2, 0.07f } },

    // Square with a detuned triangle: round and rubbery, good for funk.
    { "Bass", "Rubber Bass", { 0, 0, 0, 1 },
      { { 1, 1,  0.0f, -12.0f, 0.5f, 1, 700.0f, 0.35f },
        { 0, 2,  6.0f, -12.0f, 0.3f, 1, 700.0f, 0.35f },
        { 2, 1,  0.0f, -12.0f, 0.3f, 0, 900.0f, 0.3f } },
      0.005f, 0.6f, 0.5f, 0.25f, 0.49f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f } },

    // Two wide saw stacks behind a resonant band-pass: a vocal, growling bass.
    // A fast random nudge on the fold position makes the growl wobble.
    { "Bass", "Growl Bass", { 1, 0, 0, 2 },
      { { 4, 3, 18.0f, -12.0f, 0.45f, 3, 400.0f, 0.6f, 4, 0.35f },
        { 0, 3, 18.0f, -12.0f, 0.4f,  1, 500.0f, 0.5f },
        { 2, 1,  0.0f, -24.0f, 0.3f,  0, 900.0f, 0.3f } },
      0.01f, 0.9f, 0.7f, 0.5f, 0.39f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.4f }, {}, { 0, 1, 2 },
      { { true, 6.0f, 0.5f, { { "osc1_position", 0.3f } } } },
      {} },

    // Square and sine sub with a closed filter: a hollow, round bass.
    { "Bass", "Hollow Sub", { 0, 0, 0, 0 },
      { { 1, 1,  0.0f, -12.0f, 0.4f, 1, 300.0f, 0.2f },
        { 2, 1,  0.0f, -12.0f, 0.6f, 0, 900.0f, 0.3f },
        { 2, 1,  0.0f,   0.0f, 0.0f, 0, 900.0f, 0.3f } },
      0.003f, 0.4f, 0.8f, 0.3f, 0.65f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.7f } },

    // Punchy bass with no sustain: each note is a short, tight hit. The envelope
    // opens the filter for the click.
    { "Bass", "Pluck Bass", { 0, 1, 0, 1 },
      { { 0, 1,  0.0f, -12.0f, 1.0f, 1, 600.0f, 0.4f },
        { 2, 1,  0.0f, -12.0f, 1.0f, 0, 900.0f, 0.3f },
        { 2, 1,  0.0f,   0.0f, 0.0f, 0, 900.0f, 0.3f } },
      0.001f, 0.4f, 0.0f, 0.1f, 0.98f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.6f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.001f, 0.4f, 0.0f, 0.1f, { { "osc1_cutoff", 0.4f } } } } },

    // A mono bass: Legato mode with a short glide, so notes slide into each other. Slide sweeps a
    // resonant low pass for a squelch, and a sine sub stays unfiltered. Each note sets the resonance with a quick envelope.
    { "Bass", "Slide Bass", { 0, 0, 0, 1 },
      { { 0, 1,  0.0f, -12.0f, 0.60f, 1, 350.0f, 0.45f },
        { 1, 1,  0.0f, -12.0f, 0.30f, 1, 350.0f, 0.45f },
        { 2, 1,  0.0f, -24.0f, 0.25f, 0, 900.0f, 0.30f } },
      0.005f, 0.25f, 0.7f, 0.12f, 0.41f,
      { 0.15f, 0.50f, 0.90f, 0.0f, 0.3f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.005f, 0.3f, 0.6f, 0.12f, { { "osc1_resonance", 0.2f } } } }, { 2, 0.1f } },

    // A deep 808-style sub: a sine that drops in pitch on every hit, with a little triangle for the harmonics.
    // Mono with a short glide, so a played line slides between notes. A warm drive thickens it.
    { "Bass", "808 Sub", { 0, 0, 0, 1 },
      { { 2, 1,  0.0f, -12.0f, 0.90f, 0, 900.0f, 0.2f },
        { 3, 1,  0.0f,   0.0f, 0.25f, 0, 900.0f, 0.2f },
        { 2, 1,  0.0f,   0.0f, 0.00f, 0, 900.0f, 0.2f } },
      0.001f, 1.4f, 0.35f, 0.25f, 0.46f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.001f, 0.09f, 0.0f, 0.1f, { { "osc1_pitch", 0.2f }, { "osc2_pitch", 0.2f } } } },
      { 1, 0.05f } },

    // A tight mono bass: two saws and a square behind a 24 dB low pass that follows the keyboard, with a little
    // drive. Each note opens the filter briefly. Mono, with a very short glide.
    { "Bass", "Mono Saw Bass", { 0, 0, 0, 1 },
      { { 0, 2,  8.0f, -12.0f, 0.55f, 1,  500.0f, 0.35f, 0, 0.0f, 1, 0.3f, 0.3f },
        { 1, 1,  0.0f, -12.0f, 0.30f, 0,  900.0f, 0.3f },
        { 2, 1,  0.0f, -24.0f, 0.30f, 0,  900.0f, 0.3f } },
      0.002f, 0.3f, 0.8f, 0.15f, 0.40f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f }, {}, { 0, 0, 2 },
      {},
      { { true, 0.0f, 0.002f, 0.2f, 0.1f, 0.15f, { { "osc1_cutoff", 0.3f } } } },
      { 1, 0.03f } },

    // A dub bass: a tempo-synced 1/8 triangle LFO wobbles a resonant 24 dB low pass. The LFO restarts with
    // every note, so each note wobbles the same way. A dotted echo and a small room finish it.
    { "Bass", "Dub Wobble", { 1, 2, 0, 0 },
      { { 0, 3, 12.0f, -12.0f, 0.55f, 1,  450.0f, 0.55f, 0, 0.0f, 1 },
        { 1, 1,  0.0f, -12.0f, 0.30f, 0,  900.0f, 0.3f },
        { 2, 1,  0.0f, -24.0f, 0.35f, 0,  900.0f, 0.3f } },
      0.005f, 0.4f, 0.85f, 0.2f, 0.88f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.4f },
      { { true, 1, 2, 1.0f, 5, { { "osc1_cutoff", 0.45f } }, true } },
      { 0, 0, 2 },
      {}, {}, { 1, 0.02f } },

    // A hard FM bass: a sine bent by a sine at the same pitch, with the bend dying away on every note by an envelope, so
    // each hit starts with a metallic bite and settles to a round tone. A sine an octave down adds weight. Mono.
    { "Bass", "FM Bass", { 0, 0, 0, 0 },
      { { 2, 1, 0.0f,   0.0f, 0.55f, 0, 8000.0f, 0.1f, 0, 0.0f, 0, 0.0f, 0.0f, 2, 0.12f },
        { 2, 1, 0.0f,   0.0f, 0.00f, 0, 8000.0f, 0.1f },
        { 2, 1, 0.0f, -12.0f, 0.30f, 0, 8000.0f, 0.1f } },
      0.002f, 0.4f, 0.75f, 0.12f, 0.68f,
      { 0.15f, 0.50f, 0.90f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.001f, 0.35f, 0.0f, 0.1f, { { "osc1_fm", 0.55f } } } }, { 1, 0.04f, 1.0f, 0.0f } },

    // ---- Pad ----------------------------------------------------------------

    // The filter waits 0.4 s, then opens slowly: the pad blooms after the note starts.
    { "Pad", "Warm Pad", { 2, 0, 5, 0 },
      { { 3, 5, 25.0f,   0.0f, 0.5f,  1, 1800.0f, 0.15f },
        { 2, 1,  0.0f,  12.0f, 0.25f, 0, 1800.0f, 0.15f },
        { 0, 3, 20.0f, -12.0f, 0.2f,  1,  900.0f, 0.1f } },
      0.8f, 1.0f, 0.8f, 1.5f, 0.39f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.4f, 0.8f, 1.0f, 0.8f, 1.5f, { { "osc1_cutoff", 0.2f } } } } },

    // Breathy triangles with a sine shimmer an octave up, slow to open. The wavetable
    // morphs slowly after a short delay, and a slow random drift keeps it moving.
    { "Pad", "Air Pad", { 3, 0, 4, 0 },
      { { 4, 3, 10.0f,  0.0f, 0.5f, 0, 8000.0f, 0.1f, 5, 0.20f },
        { 2, 1,  0.0f, 12.0f, 0.2f, 0, 8000.0f, 0.1f },
        { 2, 1,  0.0f,  0.0f, 0.0f, 0, 8000.0f, 0.1f } },
      1.2f, 1.5f, 0.85f, 2.5f, 0.52f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      { { true, 0.15f, 0.9f, { { "osc1_cutoff", 0.15f } } } },
      { { true, 0.8f, 1.2f, 1.5f, 0.85f, 2.5f, { { "osc1_position", 0.3f } } } } },

    // Dark, detuned saws behind a low pass: moody and deep. A slow random filter drift.
    { "Pad", "Dark Pad", { 5, 0, 1, 1 },
      { { 0, 5, 18.0f,  0.0f, 0.45f, 1, 700.0f, 0.2f },
        { 1, 3, 12.0f, -12.0f, 0.25f, 1, 700.0f, 0.2f },
        { 2, 1,  0.0f, -12.0f, 0.3f,  0, 900.0f, 0.2f } },
      1.5f, 1.5f, 0.8f, 2.0f, 0.24f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      { { true, 0.2f, 0.8f, { { "osc1_cutoff", 0.15f } } } },
      {} },

    // Sine pad with a glassy triangle octave, high-passed for shine. A slow detune
    // shimmer on the sine stack.
    { "Pad", "Glass Pad", { 3, 2, 3, 0 },
      { { 2, 3, 15.0f,  0.0f, 0.45f, 0, 8000.0f, 0.2f },
        { 3, 3, 15.0f, 12.0f, 0.3f,  2, 1500.0f, 0.2f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 8000.0f, 0.2f } },
      0.6f, 1.2f, 0.8f, 1.8f, 0.84f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      { { true, 0.5f, 0.6f, { { "osc1_detune", 0.15f } } } },
      {} },

    // Seven detuned saws, slow attack: a wide string section. A delayed swell
    // opens the filter for each note.
    { "Pad", "String Ensemble", { 2, 0, 7, 0 },
      { { 0, 7, 12.0f, 0.0f, 0.4f,  1, 2500.0f, 0.1f },
        { 0, 5, 15.0f, 0.0f, 0.25f, 1, 2500.0f, 0.1f },
        { 2, 1,  0.0f, 0.0f, 0.0f,  0, 2500.0f, 0.1f } },
      0.4f, 0.8f, 0.85f, 0.9f, 0.58f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.2f, 0.4f, 0.8f, 0.85f, 0.9f, { { "osc1_cutoff", 0.3f } } } } },

    // Soft triangles and a detuned saw. Pressure opens the pad slowly, the bend stays subtle.
    // A delayed morph after the note starts, so the pad changes as it settles.
    { "Pad", "Breathing Pad", { 3, 0, 1, 0 },
      { { 4, 5, 18.0f,   0.0f, 0.45f, 1,  500.0f, 0.20f, 0, 0.20f },
        { 0, 3, 14.0f, -12.0f, 0.25f, 1,  400.0f, 0.25f },
        { 2, 1,  0.0f,  12.0f, 0.12f, 1, 1200.0f, 0.10f } },
      1.2f, 1.5f, 0.85f, 2.0f, 0.40f,
      { 0.10f, 0.60f, 0.40f, 0.50f, 0.5f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.5f, 1.2f, 1.5f, 0.85f, 2.0f, { { "osc1_position", 0.25f } } } } },

    // Slow sine drone with a glassy octave. Pressure opens it; slide adds a little colour.
    // The level swells in after a one-second delay.
    { "Pad", "Glass Drone", { 4, 4, 4, 0 },
      { { 2, 3,  8.0f,   0.0f, 0.50f, 1, 1200.0f, 0.20f },
        { 3, 1,  0.0f,  12.0f, 0.20f, 1, 1600.0f, 0.20f },
        { 2, 1,  0.0f, -12.0f, 0.20f, 1,  900.0f, 0.20f } },
      2.0f, 2.0f, 1.0f, 3.0f, 0.38f,
      { 0.05f, 1.00f, 0.30f, 0.0f, 0.7f }, {}, { 0, 1, 2 },
      { { true, 0.2f, 0.9f, { { "osc2_cutoff", 0.2f } } } },
      { { true, 1.0f, 2.0f, 2.0f, 1.0f, 3.0f, { { "osc1_level", 0.2f } } } } },

    // Seven detuned saws that swell with pressure. Slide moves the resonance gently.
    { "Pad", "Ribbon Strings", { 2, 0, 1, 0 },
      { { 0, 7, 14.0f,   0.0f, 0.35f, 1,  600.0f, 0.15f },
        { 0, 5, 20.0f,  12.0f, 0.20f, 1,  500.0f, 0.15f },
        { 1, 1,  0.0f, -12.0f, 0.12f, 1,  400.0f, 0.20f } },
      0.5f, 0.8f, 0.9f, 1.0f, 0.48f,
      { 0.12f, 0.90f, 0.35f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.3f, 0.5f, 0.8f, 0.9f, 1.0f, { { "osc1_cutoff", 0.2f } } } } },

    // Tempo-synced wobble: a triangle LFO on 1/8 notes sweeps the shared filter. All three waves feed it.
    // A slow random drift moves the wavetable as well.
    { "Pad", "Tempo Wobble Pad", { 1, 2, 2, 0 },
      { { 3, 5, 18.0f,   0.0f, 0.45f, 1,  600.0f, 0.25f },
        { 0, 3, 14.0f, -12.0f, 0.25f, 1,  600.0f, 0.25f },
        { 2, 1,  0.0f,  12.0f, 0.12f, 1, 1200.0f, 0.10f } },
      1.2f, 1.5f, 0.85f, 2.0f, 0.57f,
      { 0.10f, 0.80f, 0.50f, 0.0f, 0.5f },
      { { true, 1, 2, 1.0f, 5, { { "osc1_cutoff", 0.30f } } } },
      { 0, 0, 0 },
      { { true, 0.7f, 0.6f, { { "osc1_position", 0.15f } } } },
      {} },

    // Tremolo: a sine LFO pulses the level of the second saw stack. Pressure opens the filter.
    // The strings bloom after a short delay.
    { "Pad", "Tremolo Strings", { 2, 3, 1, 0 },
      { { 0, 7, 14.0f,   0.0f, 0.35f, 1, 2500.0f, 0.15f },
        { 0, 5, 20.0f,  12.0f, 0.20f, 1, 2500.0f, 0.15f },
        { 1, 1,  0.0f, -12.0f, 0.12f, 1, 2500.0f, 0.20f } },
      0.5f, 0.8f, 0.9f, 1.0f, 0.69f,
      { 0.12f, 0.90f, 0.35f, 0.0f, 0.5f },
      { { true, 0, 0, 4.5f, 4, { { "osc2_level", 0.25f } }, true } },
      { 0, 1, 2 },
      {},
      { { true, 0.4f, 0.8f, 0.5f, 0.9f, 1.0f, { { "osc1_cutoff", 0.2f } } } } },

    // Slow air: a sine LFO with a twelve-second cycle breathes the resonance of the high-passed triangle.
    // A random wavetable drift keeps the air moving.
    { "Pad", "Slow Air", { 4, 0, 4, 0 },
      { { 3, 3, 10.0f,  0.0f, 1.00f, 2, 1500.0f, 0.10f },
        { 2, 1,  0.0f, 12.0f, 0.50f, 2, 3000.0f, 0.10f },
        { 2, 1,  0.0f, 24.0f, 0.15f, 0, 6000.0f, 0.10f } },
      1.5f, 1.8f, 0.9f, 2.5f, 0.91f,
      { 0.08f, 1.00f, 0.40f, 0.0f, 0.6f },
      { { true, 0, 1, 12.0f, 4, { { "osc1_resonance", 0.15f } } } },
      { 0, 1, 2 },
      { { true, 0.1f, 1.0f, { { "osc1_position", 0.3f } } } },
      {} },

    // A soft pad that brightens as you press. Pressure moves the Morph table from its
    // round frames toward the buzzy ones, while the slide draws the filter.
    // The morph arrives half a second after each note starts.
    { "Pad", "Velvet Morph", { 3, 3, 1, 0 },
      { { 4, 5, 12.0f,   0.0f, 0.45f, 1, 1400.0f, 0.15f, 0, 0.15f },
        { 2, 1,  0.0f,  12.0f, 0.15f, 0, 1800.0f, 0.10f },
        { 4, 1,  0.0f,   0.0f, 0.12f, 1,  900.0f, 0.20f, 1, 0.00f } },
      1.2f, 1.5f, 0.85f, 2.5f, 0.70f,
      { 0.10f, 0.50f, 0.35f, 0.80f, 0.6f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.5f, 1.2f, 1.5f, 0.85f, 2.5f, { { "osc1_position", 0.2f } } } } },

    // A vowel that glides from A toward U as you press, over a soft triangle octave.
    // A slow random drift moves the vowel between presses.
    { "Pad", "Moon Vowel", { 3, 0, 3, 0 },
      { { 4, 3,  8.0f,   0.0f, 0.50f, 1, 1600.0f, 0.25f, 1, 0.00f },
        { 3, 1,  0.0f,  12.0f, 0.12f, 0, 1600.0f, 0.10f },
        { 2, 1,  0.0f,   0.0f, 0.00f, 0, 1600.0f, 0.10f } },
      0.6f, 1.2f, 0.9f, 2.2f, 0.26f,
      { 0.12f, 0.70f, 0.50f, 0.90f, 0.5f }, {}, { 0, 1, 2 },
      { { true, 0.4f, 0.9f, { { "osc1_position", 0.2f } } } },
      {} },

    // A slow ambient swell. Ghost grain on top, a Morph table underneath, and the
    // slide draws the filter. The morph arrives after a slow delay.
    { "Pad", "Glass Tide", { 4, 4, 4, 0 },
      { { 4, 5, 14.0f,   0.0f, 0.40f, 1, 2600.0f, 0.20f, 5, 0.10f },
        { 4, 3, 10.0f,  12.0f, 0.20f, 1, 1800.0f, 0.15f, 0, 0.50f },
        { 2, 1,  0.0f,   0.0f, 0.00f, 0, 1800.0f, 0.10f } },
      1.8f, 2.0f, 0.9f, 3.0f, 0.48f,
      { 0.10f, 0.80f, 0.60f, 0.70f, 0.6f }, {}, { 0, 1, 2 },
      { { true, 0.15f, 0.9f, { { "osc2_cutoff", 0.15f } } } },
      { { true, 1.2f, 1.5f, 2.0f, 0.9f, 3.0f, { { "osc1_position", 0.2f } } } } },

    // Grainy ghost voices that stutter. A triangle LFO on 1/8 notes jumps the table
    // position, so each note flutters like a choir breathing in time.
    { "Pad", "Ghost Choir", { 3, 3, 5, 4 },
      { { 4, 5, 25.0f,   0.0f, 0.45f, 3, 1100.0f, 0.55f, 5, 0.00f },
        { 4, 1,  0.0f,  12.0f, 0.30f, 1, 2400.0f, 0.30f, 1, 0.30f },
        { 2, 1,  0.0f, -12.0f, 0.20f, 0,  900.0f, 0.10f } },
      0.2f, 0.6f, 0.7f, 1.0f, 0.24f,
      { 0.25f, 0.90f, 0.80f, 1.00f, 0.3f },
      { { false, 0, 0, 1.0f, 4, {} },
        { true, 1, 2, 1.0f, 5, { { "osc1_position", 0.50f } } } },
      { 0, 1, 2 },
      {},
      { { true, 0.25f, 0.05f, 0.3f, 0.5f, 1.0f, { { "osc2_cutoff", 0.25f } } } } },

    // ---- Lead ---------------------------------------------------------------

    { "Lead", "Saw Lead", { 1, 0, 0, 1 },
      { { 0, 3, 15.0f,  0.0f, 0.5f,  1, 4000.0f, 0.3f, 0, 0.0f, 0, 0.5f },
        { 0, 1,  0.0f, 12.0f, 0.25f, 0, 4000.0f, 0.3f },
        { 1, 1,  0.0f,  0.0f, 0.0f,  0, 4000.0f, 0.3f } },
      0.01f, 0.2f, 0.7f, 0.3f, 0.35f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.3f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.01f, 0.2f, 0.7f, 0.3f, { { "osc1_cutoff", 0.3f } } } } },

    // Seven-voice saw stack with a wide detune, an octave-up layer for sparkle. The
    // detune drifts slowly, so the stack breathes.
    { "Lead", "Supersaw Lead", { 2, 0, 2, 0 },
      { { 0, 7, 35.0f,   0.0f, 0.45f, 1, 6000.0f, 0.2f },
        { 0, 5, 20.0f,  12.0f, 0.2f,  0, 6000.0f, 0.2f },
        { 1, 1,  0.0f,   0.0f, 0.0f,  0, 6000.0f, 0.2f } },
      0.01f, 0.25f, 0.75f, 0.35f, 0.99f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.3f }, {}, { 0, 1, 2 },
      { { true, 0.8f, 0.5f, { { "osc1_detune", 0.2f }, { "osc2_detune", 0.2f } } } },
      {} },

    // A resonant band-pass square with a bright saw octave on top: vocal and nasal.
    // Each note rings with a resonance spike that settles fast.
    { "Lead", "Screamer", { 0, 1, 0, 2 },
      { { 1, 1,  0.0f,  0.0f, 0.5f,  3, 1800.0f, 0.7f },
        { 0, 3, 15.0f, 12.0f, 0.3f,  1, 5000.0f, 0.3f },
        { 2, 1,  0.0f, 24.0f, 0.15f, 0, 5000.0f, 0.3f } },
      0.005f, 0.4f, 0.6f, 0.25f, 0.22f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.3f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.005f, 0.4f, 0.6f, 0.25f, { { "osc1_resonance", 0.2f } } } } },

    // Slow attack so notes swell into each other, like a legato synth lead: Legato mode with a short glide
    // joins notes played together. A short delay lets the swell start just after the note.
    { "Lead", "Legato Swell", { 3, 0, 1, 0 },
      { { 0, 2,  6.0f,  0.0f, 0.5f,  1, 3000.0f, 0.25f },
        { 3, 1,  0.0f, 12.0f, 0.3f,  0, 3000.0f, 0.25f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 3000.0f, 0.25f } },
      0.08f, 0.2f, 0.85f, 0.3f, 0.64f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.3f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.15f, 0.08f, 0.2f, 0.85f, 0.3f, { { "osc1_cutoff", 0.3f } } } }, { 2, 0.03f } },

    // A thin, pitchy, sci-fi lead: the Fold wavetable through a resonant high pass, with a square an octave up.
    // A fast random jump on the fold position gives the zap.
    { "Lead", "Laser Lead", { 0, 5, 0, 3 },
      { { 4, 1,  0.0f,  0.0f, 0.5f, 2,  800.0f, 0.5f, 4, 0.70f },
        { 0, 1,  0.0f, 12.0f, 0.3f, 0, 4000.0f, 0.3f },
        { 2, 1,  0.0f,  0.0f, 0.0f, 0,  800.0f, 0.3f } },
      0.001f, 0.8f, 0.3f, 0.4f, 0.18f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.1f }, {}, { 0, 1, 2 },
      { { true, 12.0f, 0.1f, { { "osc1_position", 0.3f } } } },
      {} },

    // Detuned saws behind a low pass with resonance. A tempo-synced triangle LFO on the first filter's cutoff
    // gives the wobble; the square on its own filter stays steady.
    { "Lead", "Wobble Lead", { 1, 2, 0, 2 },
      { { 0, 3, 20.0f,  0.0f, 0.5f,  1, 1200.0f, 0.5f },
        { 1, 1,  0.0f, 12.0f, 0.25f, 1, 1200.0f, 0.5f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 1200.0f, 0.5f } },
      0.02f, 0.3f, 0.8f, 0.3f, 0.13f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.3f },
      { { true, 1, 2, 3.0f, 4, { { "osc1_cutoff", 0.5f } } } },
      { 0, 1, 2 } },

    // Soft, airy triangle stack that opens up. Good for melodies over pads.
    // A slow random drift on the cutoff keeps it alive.
    { "Lead", "Air Lead", { 3, 3, 3, 0 },
      { { 3, 3, 12.0f,  0.0f, 0.5f,  1, 6000.0f, 0.1f },
        { 2, 1,  0.0f, 12.0f, 0.3f,  0, 6000.0f, 0.1f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 6000.0f, 0.1f } },
      0.15f, 0.4f, 0.85f, 0.8f, 0.77f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.3f }, {}, { 0, 1, 2 },
      { { true, 0.3f, 0.9f, { { "osc1_cutoff", 0.1f } } } },
      {} },

    // A soft flute: the flute stop of the Organ wavetable over a triangle an octave up.
    // The wavetable position rises a little after the note starts.
    { "Lead", "Flute Lead", { 2, 0, 1, 0 },
      { { 4, 1,  0.0f,  0.0f, 0.6f, 0, 8000.0f, 0.1f, 3, 0.00f },
        { 3, 1,  0.0f, 12.0f, 0.2f, 0, 8000.0f, 0.1f },
        { 2, 1,  0.0f,  0.0f, 0.0f, 0, 8000.0f, 0.1f } },
      0.12f, 0.3f, 0.85f, 0.3f, 0.54f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.2f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.1f, 0.12f, 0.3f, 0.85f, 0.3f, { { "osc1_position", 0.2f } } } } },

    // A breathy flute: a sine with a little band-passed white noise riding on it, as air across the lip.
    // Pressure from an MPE controller opens the filter, so a harder blow is breathier.
    { "Lead", "Breath Flute", { 2, 0, 1, 0 },
      { { 2, 1,  0.0f,  0.0f, 0.55f, 0, 8000.0f, 0.1f },
        { 5, 1,  0.0f,  0.0f, 0.14f, 3, 2600.0f, 0.35f, 0, 0.0f },
        { 2, 1,  0.0f, 12.0f, 0.08f, 0, 8000.0f, 0.1f } },
      0.10f, 0.3f, 0.85f, 0.3f, 0.39f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.08f, 0.1f, 0.3f, 0.85f, 0.3f, { { "osc2_cutoff", 0.15f } } } } },

    // A hard, buzzy lead in the style of a synced oscillator: two detuned saws and a square an octave up.
    // The second wave's cutoff sweeps on each note. (There is no oscillator sync; the sweep imitates it.)
    { "Lead", "Sync Lead", { 0, 1, 0, 2 },
      { { 0, 2,  4.0f,  0.0f, 0.45f, 1, 3500.0f, 0.35f },
        { 1, 1,  0.0f, 12.0f, 0.3f,  1, 3500.0f, 0.35f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 3500.0f, 0.35f } },
      0.01f, 0.3f, 0.7f, 0.3f, 0.21f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.3f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.01f, 0.3f, 0.7f, 0.3f, { { "osc2_cutoff", 0.3f } } } } },

    // Saw stack behind a dark low pass. Pressure brightens it, slide adds growl.
    // The envelope opens the filter a touch on each note.
    { "Lead", "Expressive Lead", { 2, 3, 1, 1 },
      { { 0, 3, 10.0f,   0.0f, 0.50f, 1,  700.0f, 0.35f },
        { 1, 1,  0.0f,  12.0f, 0.20f, 1,  700.0f, 0.35f },
        { 2, 1,  0.0f,   0.0f, 0.00f, 0, 1200.0f, 0.20f } },
      0.01f, 0.25f, 0.8f, 0.3f, 0.30f,
      { 0.20f, 1.00f, 0.80f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.01f, 0.25f, 0.8f, 0.3f, { { "osc1_cutoff", 0.2f } } } } },

    // A vocal tone: the Vowel wavetable and a triangle an octave up, through resonant band passes.
    // Pressure moves the formant brighter. A fast random shift in the vowel gives the voice some life.
    { "Lead", "Vox Lead", { 2, 0, 1, 0 },
      { { 4, 1,  0.0f,  0.0f, 0.50f, 3,  900.0f, 0.55f, 1, 0.00f },
        { 3, 2,  8.0f, 12.0f, 0.25f, 3, 1100.0f, 0.50f },
        { 0, 1,  0.0f, -12.0f, 0.12f, 1,  800.0f, 0.30f } },
      0.05f, 0.30f, 0.85f, 0.40f, 0.30f,
      { 0.12f, 0.80f, 0.70f, 0.90f, 0.6f }, {}, { 0, 1, 2 },
      { { true, 5.0f, 0.8f, { { "osc1_position", 0.15f } } } },
      {} },

    // Vibrato: a sine LFO moves the saw lead's pitch a few tenths of a semitone.
    { "Lead", "Vibrato Lead", { 1, 0, 0, 1 },
      { { 0, 3, 10.0f,   0.0f, 0.50f, 1,  800.0f, 0.35f },
        { 1, 1,  0.0f,  12.0f, 0.20f, 1,  800.0f, 0.35f },
        { 2, 1,  0.0f,   0.0f, 0.00f, 0, 1200.0f, 0.20f } },
      0.01f, 0.25f, 0.8f, 0.3f, 0.22f,
      { 0.25f, 1.00f, 0.60f, 0.0f, 0.5f },
      { { true, 0, 0, 5.5f, 4, { { "osc1_pitch", 0.015f } }, true } },
      { 0, 1, 2 },
      {},
      { { true, 0.6f, 0.2f, 0.25f, 1.0f, 0.3f, { { "osc1_cutoff", 0.15f } } } } },

    // Wah: a slow triangle LFO on the band-pass filter that the saw and square feed. Pressure gives the bite.
    // A random resonance flutter adds a second layer of movement.
    { "Lead", "Pressure Wah", { 0, 2, 0, 2 },
      { { 0, 3, 12.0f,   0.0f, 0.45f, 3,  700.0f, 0.60f },
        { 1, 1,  0.0f, -12.0f, 0.30f, 3,  700.0f, 0.60f },
        { 2, 1,  0.0f,  12.0f, 0.15f, 0,  900.0f, 0.20f } },
      0.02f, 0.4f, 0.8f, 0.5f, 0.14f,
      { 0.15f, 1.00f, 0.70f, 0.0f, 0.3f },
      { { false, 0, 0, 1.0f, 4, {} },
        { true, 1, 1, 8.0f, 4, { { "osc2_cutoff", 0.20f } } } },
      { 1, 1, 2 },
      { { true, 3.0f, 0.5f, { { "osc1_resonance", 0.15f } } } },
      {} },

    // Sweep: the slide gesture sweeps a high-pass filter with strong resonance.
    // The envelope sweeps the cutoff open on each note.
    { "Lead", "Sweep Lead", { 0, 3, 0, 3 },
      { { 0, 3, 15.0f,  0.0f, 0.40f, 0,  400.0f, 0.50f },
        { 1, 1,  0.0f,  0.0f, 0.30f, 0,  400.0f, 0.50f },
        { 0, 1,  0.0f, 12.0f, 0.00f, 2,  600.0f, 0.50f } },
      0.01f, 0.3f, 0.8f, 0.3f, 0.07f,
      { 0.20f, 0.60f, 1.00f, 0.0f, 0.3f },
      {},
      { 2, 2, 2 },
      {},
      { { true, 0.0f, 0.01f, 0.4f, 0.5f, 0.3f, { { "osc1_cutoff", 0.5f } } } } },

    // A wavefolder lead. Pressure folds it harder, slide sweeps the resonant band-pass,
    // and a 5.5 Hz LFO wobbles the fold position. The envelope adds a quick fold snap.
    { "Lead", "Fold Shriek", { 0, 3, 0, 3 },
      { { 4, 3, 20.0f,   0.0f, 0.50f, 3, 1600.0f, 0.60f, 4, 0.20f },
        { 4, 1,  0.0f,  12.0f, 0.25f, 1, 3000.0f, 0.40f, 2, 0.40f },
        { 2, 1,  0.0f, -12.0f, 0.00f, 0,  900.0f, 0.10f } },
      0.005f, 0.3f, 0.75f, 0.25f, 0.10f,
      { 0.35f, 1.00f, 0.90f, 1.00f, 0.2f },
      { { true, 0, 0, 5.5f, 4, { { "osc1_position", 0.25f } }, true } },
      { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.005f, 0.3f, 0.4f, 0.25f, { { "osc2_cutoff", 0.3f } } } } },

    // A metallic lead: two detuned saws multiplied half-way by a sine a fourth above, which adds sidebands that are
    // close to harmonic but not on them, so the tone is hard and a little hollow. A low pass tames the top; a dotted echo.
    { "Lead", "Metal Lead", { 0, 2, 0, 0 },
      { { 0, 2, 10.0f, 0.0f, 0.90f, 1, 4500.0f, 0.30f, 0, 0.0f, 0, 0.0f, 0.0f, 2, 0.0f, 0.5f },
        { 2, 1,  0.0f, 5.0f, 0.00f, 0,  900.0f, 0.2f },
        { 2, 1,  0.0f, 0.0f, 0.00f, 0,  900.0f, 0.2f } },
      0.01f, 0.4f, 0.8f, 0.25f, 0.73f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      {},
      {} },

    // ---- Pluck --------------------------------------------------------------

    { "Pluck", "Pluck", { 1, 0, 0, 1 },
      { { 0, 1,  0.0f,  0.0f, 0.6f,  1, 2200.0f, 0.4f, 0, 0.0f, 0, 0.5f },
        { 1, 1,  0.0f, 12.0f, 0.3f,  0, 2200.0f, 0.4f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 2200.0f, 0.4f } },
      0.002f, 0.25f, 0.0f, 0.15f, 0.51f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.6f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.002f, 0.25f, 0.0f, 0.15f, { { "osc1_cutoff", 0.35f } } } } },

    { "Pluck", "Bright Pluck", { 0, 1, 0, 0 },
      { { 0, 1,  0.0f,  0.0f, 0.6f,  1, 3500.0f, 0.35f },
        { 1, 1,  0.0f, 12.0f, 0.25f, 1, 4000.0f, 0.3f },
        { 3, 1,  0.0f, 24.0f, 0.1f,  0, 4000.0f, 0.3f } },
      0.001f, 0.3f, 0.0f, 0.2f, 0.75f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.6f } },

    // A sine with a triangle octave: the glassy tone of a kalimba. A tiny random
    // level flutter gives the tone its shimmer.
    { "Pluck", "Kalimba", { 2, 5, 1, 0 },
      { { 2, 1,  0.0f, 12.0f, 0.6f,  0, 4000.0f, 0.2f },
        { 3, 1,  0.0f, 24.0f, 0.25f, 0, 4000.0f, 0.2f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 4000.0f, 0.2f } },
      0.001f, 0.6f, 0.0f, 0.5f, 0.92f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.7f }, {}, { 0, 1, 2 },
      { { true, 5.0f, 0.9f, { { "osc1_level", 0.05f } } } },
      {} },

    // Triangle plus a sine an octave up: a woody, hollow marimba.
    { "Pluck", "Marimba", { 1, 0, 0, 0 },
      { { 3, 1,  0.0f,  0.0f, 0.6f,  0, 4000.0f, 0.2f },
        { 2, 1,  0.0f, 12.0f, 0.3f,  0, 4000.0f, 0.2f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 4000.0f, 0.2f } },
      0.001f, 0.35f, 0.0f, 0.25f, 0.84f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.7f } },

    // Short, squelchy resonant low-pass saw: the acid stab. The resonance spikes on each note.
    { "Pluck", "Acid Pluck", { 0, 2, 0, 2 },
      { { 0, 1,  0.0f,   0.0f, 0.6f,  1,  800.0f, 0.75f },
        { 1, 1,  0.0f, -12.0f, 0.3f,  1, 1500.0f, 0.5f },
        { 2, 1,  0.0f,   0.0f, 0.0f,  0,  800.0f, 0.5f } },
      0.001f, 0.18f, 0.05f, 0.12f, 0.27f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.4f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.001f, 0.18f, 0.05f, 0.12f, { { "osc1_resonance", 0.2f } } } } },

    // Band-pass saw and a square an octave up: a twangy, sitar-like buzz. A fast
    // random resonance flutter gives the buzz.
    { "Pluck", "Sitar Buzz", { 1, 0, 2, 0 },
      { { 0, 1,  0.0f,  0.0f, 0.55f, 3, 1200.0f, 0.6f },
        { 1, 1,  0.0f, 12.0f, 0.25f, 1, 2500.0f, 0.4f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 2500.0f, 0.4f } },
      0.001f, 0.5f, 0.3f, 0.4f, 0.50f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.2f }, {}, { 0, 1, 2 },
      { { true, 7.0f, 0.2f, { { "osc1_resonance", 0.1f } } } },
      {} },

    // A hollow stab: three Pulse wavetable voices over a square an octave up and a sine sub.
    // The pulse narrows on each hit, and a warm drive adds some bite.
    { "Pluck", "Hollow Stab", { 1, 1, 0, 1 },
      { { 4, 3,  8.0f,  0.0f, 0.45f, 1, 2000.0f, 0.3f, 2, 0.40f },
        { 1, 1,  0.0f, 12.0f, 0.25f, 0, 2000.0f, 0.3f },
        { 2, 1,  0.0f, -12.0f, 0.3f, 0, 2000.0f, 0.3f } },
      0.001f, 0.25f, 0.2f, 0.3f, 0.48f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.001f, 0.25f, 0.2f, 0.3f, { { "osc1_position", 0.3f } } } } },

    // A saw with a slow-moving sine octave: a plucked harp string that rings.
    { "Pluck", "Harp Pluck", { 2, 0, 1, 0 },
      { { 0, 3,  6.0f,  0.0f, 0.45f, 1, 2500.0f, 0.15f },
        { 3, 1,  0.0f, 12.0f, 0.25f, 0, 2500.0f, 0.15f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0, 2500.0f, 0.15f } },
      0.001f, 0.9f, 0.0f, 0.9f, 0.91f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.6f } },

    // Short, bright and dry: a pizzicato string.
    { "Pluck", "Pizzicato", { 1, 0, 0, 0 },
      { { 0, 1,  0.0f,  0.0f, 1.0f, 1, 1800.0f, 0.3f },
        { 1, 1,  0.0f, 12.0f, 0.35f, 1, 1800.0f, 0.3f },
        { 2, 1,  0.0f,  0.0f, 0.0f, 0, 1800.0f, 0.3f } },
      0.001f, 0.12f, 0.0f, 0.08f, 0.70f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.6f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.001f, 0.12f, 0.0f, 0.08f, { { "osc1_cutoff", 0.2f } } } } },

    // Triangle pluck with a square octave. Bend and pressure work hardest on this one.
    // The filter snaps open on each note, then closes.
    { "Pluck", "Bend Pluck", { 1, 1, 0, 1 },
      { { 3, 1,  0.0f,  0.0f, 0.60f, 1, 1400.0f, 0.30f },
        { 1, 1,  0.0f, 12.0f, 0.20f, 1, 2200.0f, 0.30f },
        { 2, 1,  0.0f,  0.0f, 0.00f, 0, 1200.0f, 0.30f } },
      0.001f, 0.40f, 0.0f, 0.30f, 0.53f,
      { 0.35f, 0.50f, 0.50f, 0.0f, 0.2f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.001f, 0.4f, 0.0f, 0.3f, { { "osc1_cutoff", 0.3f } } } } },

    // Sine and triangle keys with a quick decay. Pressure brightens the note as it sounds.
    { "Pluck", "Soft Keys", { 2, 0, 1, 0 },
      { { 2, 1,  0.0f,  0.0f, 0.60f, 1,  900.0f, 0.15f },
        { 3, 1,  0.0f, 12.0f, 0.20f, 1, 1800.0f, 0.15f },
        { 2, 1,  0.0f, 24.0f, 0.08f, 0, 1800.0f, 0.15f } },
      0.002f, 0.80f, 0.35f, 0.60f, 0.60f,
      { 0.10f, 0.70f, 0.20f, 0.0f, 0.6f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.002f, 0.8f, 0.35f, 0.6f, { { "osc1_cutoff", 0.3f } } } } },

    // A trance pluck: two detuned saw stacks, an octave apart, through a 24 dB low pass that snaps open on every
    // note. A dotted echo and a plate reverb: made for fast patterns.
    { "Pluck", "Trance Pluck", { 2, 7, 0, 0 },
      { { 0, 3, 14.0f,  0.0f, 0.90f, 1, 1800.0f, 0.35f, 0, 0.0f, 1, 0.4f },
        { 0, 3, 14.0f, 12.0f, 0.50f, 0,  900.0f, 0.2f },
        { 2, 1,  0.0f,  0.0f, 0.00f, 0,  900.0f, 0.2f } },
      0.001f, 0.4f, 0.0f, 0.15f, 0.75f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f }, {}, { 0, 0, 2 },
      {},
      { { true, 0.0f, 0.001f, 0.3f, 0.0f, 0.1f, { { "osc1_cutoff", 0.4f } } } },
      { 0, 0.0f, 1.0f, 0.4f } },

    // A bell for arpeggios: sines and a triangle at the octave, the double octave and the fifth above, ringing
    // and fading. A hall reverb and a dotted echo.
    { "Pluck", "Arp Bell", { 3, 7, 0, 0 },
      { { 2, 1,  0.0f, 12.0f, 0.50f, 0, 4000.0f, 0.1f },
        { 3, 1,  0.0f, 24.0f, 0.20f, 0, 4000.0f, 0.1f },
        { 2, 1,  0.0f, 19.0f, 0.10f, 0, 4000.0f, 0.1f } },
      0.001f, 1.2f, 0.0f, 0.8f, 0.89f, { 1.0f, 1.0f, 1.0f, 0.0f, 0.7f } },

    // A struck bell: a sine bent by a sine at 8/3 of its pitch, a slightly inharmonic ratio, so the sidebands are
    // metallic and not quite in tune. The bend starts strong and dies away as the note rings out. A hall adds the room.
    { "Pluck", "FM Bell", { 3, 0, 0, 0 },
      { { 2, 1, 0.0f,  0.0f, 0.50f, 0, 8000.0f, 0.1f, 0, 0.0f, 0, 0.0f, 0.0f, 2, 0.10f },
        { 2, 1, 0.0f, 17.0f, 0.00f, 0, 8000.0f, 0.1f },
        { 2, 1, 0.0f, 12.0f, 0.06f, 0, 8000.0f, 0.1f } },
      0.001f, 2.2f, 0.0f, 1.0f, 0.41f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.001f, 1.4f, 0.0f, 0.5f, { { "osc1_fm", 0.50f } } } } },

    // A clanging bell: a sine multiplied by a sine at about 2.5 times its pitch, so the sound is made of the sum and the
    // difference of the two, which are far from any harmonic. The ring is strongest at the strike and fades as the note rings.
    { "Pluck", "Clang Bell", { 2, 0, 0, 0 },
      { { 2, 1, 0.0f,  0.0f, 0.80f, 0, 8000.0f, 0.1f, 0, 0.0f, 0, 0.0f, 0.0f, 2, 0.0f, 0.15f },
        { 2, 1, 0.0f, 16.0f, 0.00f, 0, 8000.0f, 0.1f },
        { 2, 1, 0.0f, 24.0f, 0.05f, 0, 8000.0f, 0.1f } },
      0.001f, 1.8f, 0.0f, 0.8f, 0.57f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.001f, 1.2f, 0.0f, 0.5f, { { "osc1_ring", 0.55f } } } } },

    // ---- Keys ---------------------------------------------------------------

    // A drawbar organ: the Organ wavetable (flute to reed) with a sine an octave above and below.
    // A fast random flicker on the level gives it the Leslie-speaker feel.
    { "Keys", "Organ", { 2, 0, 0, 4 },
      { { 4, 1,  0.0f,  0.0f, 0.4f,  0, 8000.0f, 0.1f, 3, 0.25f },
        { 2, 1,  0.0f, 12.0f, 0.35f, 0, 8000.0f, 0.1f },
        { 2, 1,  0.0f, -12.0f, 0.3f, 0, 8000.0f, 0.1f } },
      0.005f, 0.2f, 1.0f, 0.1f, 0.10f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.7f }, {}, { 0, 1, 2 },
      { { true, 6.0f, 0.1f, { { "osc1_level", 0.04f } } } },
      {} },

    // A drawbar organ that starts as a flute. Press to move from the flute stop
    // toward the full and reed mixes, like pulling more drawbars. A random flicker on
    // the level keeps the organ alive.
    { "Keys", "Candle Organ", { 2, 0, 1, 0 },
      { { 4, 3,  6.0f,   0.0f, 0.50f, 1, 2200.0f, 0.20f, 3, 0.05f },
        { 2, 1,  0.0f,  12.0f, 0.15f, 0,  900.0f, 0.10f },
        { 2, 1,  0.0f, -12.0f, 0.20f, 0,  900.0f, 0.10f } },
      0.25f, 1.0f, 1.0f, 1.2f, 0.36f,
      { 0.08f, 0.60f, 0.30f, 0.60f, 0.7f }, {}, { 0, 1, 2 },
      { { true, 4.0f, 0.2f, { { "osc1_level", 0.05f } } } },
      {} },

    // A tine electric piano: a sine with a triangle an octave up and a bell overtone. The cutoff follows the
    // keyboard and the touch: harder playing is brighter. A chorus and a small room.
    { "Keys", "Electric Piano", { 1, 0, 7, 0 },
      { { 2, 1,  0.0f,  0.0f, 0.55f, 1, 4000.0f, 0.1f, 0, 0.0f, 0, 0.5f },
        { 3, 1,  0.0f, 12.0f, 0.22f, 0, 4000.0f, 0.1f },
        { 2, 1,  0.0f, 19.0f, 0.07f, 0, 4000.0f, 0.1f } },
      0.002f, 2.2f, 0.12f, 0.5f, 0.51f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.7f }, {}, { 0, 0, 0 },
      {},
      { { true, 0.0f, 0.001f, 0.35f, 0.2f, 0.3f, { { "osc1_cutoff", 0.15f } } } },
      { 0, 0.0f, 1.0f, 0.5f } },

    // A funk clav: a narrow Pulse wavetable with a saw an octave up, a quick filter snap on every note, and
    // a touch that opens the filter. Dry and tight.
    { "Keys", "Clav", { 0, 0, 0, 0 },
      { { 4, 1,  0.0f,  0.0f, 0.60f, 1, 3200.0f, 0.15f, 2, 0.35f, 0, 0.6f },
        { 0, 1,  0.0f, 12.0f, 0.15f, 0, 3200.0f, 0.25f },
        { 2, 1,  0.0f,  0.0f, 0.00f, 0, 3200.0f, 0.25f } },
      0.001f, 0.25f, 0.0f, 0.08f, 0.80f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.6f }, {}, { 0, 0, 2 },
      {},
      { { true, 0.0f, 0.001f, 0.12f, 0.0f, 0.1f, { { "osc1_cutoff", 0.2f } } } },
      { 0, 0.0f, 1.0f, 0.6f } },

    // Vibraphone: a sine with two overtones that ring and fade, and a slow tremolo that starts with each note.
    // A plate reverb.
    { "Keys", "Vibes", { 2, 0, 0, 0 },
      { { 2, 1,  0.0f,  0.0f, 0.55f, 0, 4000.0f, 0.1f },
        { 2, 1,  0.0f, 24.0f, 0.10f, 0, 4000.0f, 0.1f },
        { 3, 1,  0.0f, 12.0f, 0.12f, 0, 4000.0f, 0.1f } },
      0.001f, 2.5f, 0.0f, 1.0f, 0.44f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.7f },
      { { true, 0, 0, 5.0f, 4, { { "osc1_level", 0.15f } }, true } },
      { 0, 1, 2 },
      {}, {}, {} },

    // A reedy electric piano: a triangle with a square an octave up and a sine below, through a low pass that
    // follows the keyboard. A little drive and a chorus give it the grit.
    { "Keys", "Wurli Keys", { 0, 0, 5, 1 },
      { { 3, 1,  0.0f,   0.0f, 0.50f, 1, 2200.0f, 0.2f, 0, 0.0f, 0, 0.4f },
        { 1, 1,  0.0f,  12.0f, 0.12f, 0, 2200.0f, 0.2f },
        { 2, 1,  0.0f, -12.0f, 0.15f, 0,  900.0f, 0.2f } },
      0.003f, 1.4f, 0.25f, 0.3f, 0.37f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.7f }, {}, { 0, 0, 2 },
      {}, {}, { 0, 0.0f, 1.0f, 0.4f } },

    // A tine electric piano by FM: a sine bent by a sine at the same pitch, with the bend brightest at the strike and
    // fading as the note decays, like a tine and its bark. A light chorus and a small room.
    { "Keys", "Tine Keys", { 1, 0, 1, 0 },
      { { 2, 1, 0.0f,  0.0f, 0.50f, 0, 8000.0f, 0.1f, 0, 0.0f, 0, 0.0f, 0.0f, 2, 0.08f },
        { 2, 1, 0.0f,  0.0f, 0.00f, 0, 8000.0f, 0.1f },
        { 2, 1, 0.0f, 12.0f, 0.10f, 0, 8000.0f, 0.1f } },
      0.002f, 1.6f, 0.05f, 0.4f, 0.50f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.001f, 0.7f, 0.0f, 0.3f, { { "osc1_fm", 0.32f } } } }, { 0, 0.0f, 1.0f, 0.0f } },

    // ---- Brass --------------------------------------------------------------

    // Two detuned saws with a fast swell and a low-pass that opens: a brass hit.
    { "Brass", "Brass Stab", { 1, 1, 0, 2 },
      { { 0, 3,  8.0f,  0.0f, 0.5f,  1, 1500.0f, 0.25f, 0, 0.0f, 0, 0.5f },
        { 0, 3,  8.0f, -12.0f, 0.4f, 1,  900.0f, 0.2f },
        { 2, 1,  0.0f,  0.0f, 0.0f,  0,  900.0f, 0.2f } },
      0.04f, 0.35f, 0.6f, 0.2f, 0.19f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.0f, 0.04f, 0.35f, 0.6f, 0.2f, { { "osc1_cutoff", 0.4f } } } } },

    // A brass section: a wide ensemble of detuned saws (seven and five voices) with a triangle an octave down for
    // body, through a soft low pass that swells open on each note. A subtle chorus and a hall reverb, and harder
    // playing is brighter. Poly, for chords: wide and soft, against the lead's tight, nasal line.
    { "Brass", "Brass Section", { 3, 0, 1, 0 },
      { { 0, 7, 14.0f,   0.0f, 0.42f, 1, 1000.0f, 0.15f, 0, 0.0f, 0, 0.3f },
        { 0, 5, 12.0f,   0.0f, 0.28f, 0,  900.0f, 0.2f },
        { 3, 1,  0.0f, -12.0f, 0.22f, 0,  900.0f, 0.2f } },
      0.2f, 0.5f, 0.85f, 0.4f, 0.48f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.6f }, {}, { 0, 0, 0 },
      {},
      { { true, 0.0f, 0.22f, 0.5f, 0.55f, 0.4f, { { "osc1_cutoff", 0.45f } } } },
      { 0, 0.0f, 1.0f, 0.7f } },

    // A solo brass lead: a square and a detuned saw through a resonant 24 dB low pass that blats open on each note,
    // a little scoop up into the pitch, a vibrato that starts with the note, and a grit of drive. Legato with a
    // short glide, a slapback and a small room. Nasal and tight, against the section's wide, soft swell.
    { "Brass", "Brass Lead", { 1, 1, 0, 0 },
      { { 1, 2,  4.0f,  0.0f, 0.50f, 1, 1800.0f, 0.4f, 0, 0.0f, 1, 0.4f, 0.25f },
        { 0, 1,  0.0f,  0.0f, 0.25f, 0,  900.0f, 0.3f },
        { 2, 1,  0.0f,  0.0f, 0.00f, 0,  900.0f, 0.3f } },
      0.01f, 0.2f, 0.75f, 0.2f, 0.34f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.3f },
      { { true, 0, 0, 5.5f, 4, { { "osc1_pitch", 0.006f }, { "osc2_pitch", 0.006f } }, true } },
      { 0, 0, 2 },
      {},
      { { true, 0.0f, 0.005f, 0.15f, 0.5f, 0.2f, { { "osc1_cutoff", 0.45f } } },
        { true, 0.0f, 0.001f, 0.07f, 0.0f, 0.1f, { { "osc1_pitch", -0.02f }, { "osc2_pitch", -0.02f } } } },
      { 2, 0.08f, 1.0f, 0.5f } },

    // ---- FX -----------------------------------------------------------------

    // A high-passed saw stack with a long swell: a rising sweep for transitions.
    // A triangle LFO on the cutoff adds an extra sweep, and the envelope rises
    // over three seconds.
    { "FX", "Riser FX", { 3, 4, 8, 0 },
      { { 4, 5, 40.0f,  0.0f, 0.4f, 2,  300.0f, 0.5f, 5, 0.00f },
        { 3, 3, 30.0f, 12.0f, 0.3f, 2,  400.0f, 0.5f },
        { 2, 1,  0.0f,  0.0f, 0.0f, 0,  400.0f, 0.5f } },
      3.0f, 2.0f, 1.0f, 0.5f, 0.21f,
      {}, { { true, 0, 0, 0.2f, 4, { { "osc1_position", 0.5f } }, true } }, { 0, 1, 2 },
      {},
      { { true, 0.0f, 3.0f, 2.0f, 1.0f, 0.5f, { { "osc1_cutoff", 0.5f } } } } },

    // Slow, wide, dark drone for ambient textures. The wavetable position drifts
    // slowly, so the drone keeps evolving.
    { "FX", "Sci-fi Drone", { 5, 4, 6, 0 },
      { { 4, 3, 25.0f, -12.0f, 0.5f,  1, 600.0f, 0.45f, 0, 0.60f },
        { 1, 1,  0.0f, -24.0f, 0.35f, 1, 600.0f, 0.45f },
        { 2, 1,  0.0f,  12.0f, 0.2f,  0, 600.0f, 0.45f } },
      2.0f, 2.0f, 1.0f, 3.0f, 0.30f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.2f }, {}, { 0, 1, 2 },
      { { true, 0.3f, 0.95f, { { "osc1_position", 0.4f } } } },
      { { true, 1.5f, 2.0f, 2.0f, 1.0f, 3.0f, { { "osc2_cutoff", 0.3f } } } } },

    // A drone for space scenes: the Ghost wavetable with a slow random drift on its position and filter, a sine
    // below and a morphing band-passed layer above. A very slow attack, a cathedral and a long dub echo.
    { "FX", "Deep Space", { 4, 4, 0, 0 },
      { { 4, 3, 20.0f,   0.0f, 0.45f, 1,  900.0f, 0.35f, 5, 0.30f },
        { 2, 1,  0.0f, -12.0f, 0.30f, 0,  900.0f, 0.2f },
        { 4, 1,  0.0f,   7.0f, 0.12f, 3, 1400.0f, 0.4f, 0, 0.50f } },
      2.5f, 2.5f, 1.0f, 4.0f, 0.34f,
      { 0.05f, 1.00f, 0.40f, 0.60f, 0.2f }, {}, { 0, 1, 2 },
      { { true, 0.1f, 0.9f, { { "osc1_position", 0.3f }, { "osc1_cutoff", 0.15f }, { "osc3_position", 0.2f } } } },
      {} },

    // A laser zap: the pitch of a saw and a square drops fast on every note. A dotted echo and a small room.
    { "FX", "Laser Zap", { 1, 2, 0, 0 },
      { { 0, 1,  0.0f,  0.0f, 0.50f, 1, 6000.0f, 0.4f },
        { 1, 1,  0.0f, 12.0f, 0.25f, 1, 6000.0f, 0.4f },
        { 2, 1,  0.0f,  0.0f, 0.00f, 0,  900.0f, 0.2f } },
      0.001f, 0.35f, 0.0f, 0.1f, 0.71f,
      {}, {}, { 0, 0, 2 },
      {},
      { { true, 0.0f, 0.001f, 0.22f, 0.0f, 0.1f, { { "osc1_pitch", 0.45f }, { "osc2_pitch", 0.45f } } } } },

    // A falling sweep for transitions: two wide saw stacks behind a resonant 24 dB low pass that starts open and
    // falls over about three seconds. A hall reverb and a dotted echo.
    { "FX", "Falling Sweep", { 3, 2, 0, 0 },
      { { 0, 7, 30.0f,  0.0f, 0.40f, 1,  300.0f, 0.45f, 0, 0.0f, 1 },
        { 0, 5, 20.0f, 12.0f, 0.25f, 0,  900.0f, 0.2f },
        { 2, 1,  0.0f,  0.0f, 0.00f, 0,  900.0f, 0.2f } },
      0.02f, 3.0f, 0.3f, 2.5f, 0.73f,
      {}, {}, { 0, 0, 2 },
      {},
      { { true, 0.0f, 0.001f, 2.8f, 0.0f, 1.0f, { { "osc1_cutoff", 0.6f } } } } },

    // The sea: pink noise through a low pass that swells and falls on a slow LFO, over a deeper brown rumble.
    // A hall reverb makes the waves wide.
    { "FX", "Ocean Wash", { 3, 0, 0, 0 },
      { { 5, 1,  0.0f, 0.0f, 0.45f, 1, 1100.0f, 0.2f, 0, 0.50f },
        { 5, 1,  0.0f, 0.0f, 0.30f, 1,  280.0f, 0.2f, 0, 1.00f },
        { 2, 1,  0.0f, 0.0f, 0.00f, 0,  900.0f, 0.2f } },
      2.5f, 2.0f, 1.0f, 3.0f, 0.16f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f }, { { true, 0, 0, 0.11f, 4, { { "osc1_cutoff", 0.45f }, { "osc1_level", 0.35f } } } }, { 0, 1, 2 },
      {},
      {} },

    // Wind through a gap: white noise through a resonant band pass that wanders (a slow random on the cutoff)
    // with a faster LFO on the level for gusts. Cathedral reverb.
    { "FX", "Wind Howl", { 4, 0, 0, 0 },
      { { 5, 1,  0.0f, 0.0f, 0.55f, 3, 1500.0f, 0.65f, 0, 0.15f },
        { 2, 1,  0.0f, 0.0f, 0.00f, 0,  900.0f, 0.2f },
        { 2, 1,  0.0f, 0.0f, 0.00f, 0,  900.0f, 0.2f } },
      2.0f, 2.0f, 1.0f, 2.5f, 0.34f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f }, { { true, 0, 0, 0.35f, 4, { { "osc1_level", 0.25f } } } }, { 0, 1, 2 },
      { { true, 0.4f, 0.9f, { { "osc1_cutoff", 0.35f } } } },
      {} },

    // ---- Other --------------------------------------------------------------

    // Pure sine with a high-passed triangle shimmer on top: bell-like and clear. The
    // shimmer fades in a moment after the strike.
    { "Other", "Glass Bell", { 4, 2, 4, 0 },
      { { 2, 1,  0.0f, 12.0f, 0.5f,  0, 2000.0f, 0.2f },
        { 2, 1,  0.0f, 24.0f, 0.25f, 0, 2000.0f, 0.2f },
        { 3, 1,  0.0f,  0.0f, 0.15f, 2, 2000.0f, 0.2f } },
      0.001f, 1.8f, 0.0f, 2.0f, 0.89f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.7f }, {}, { 0, 1, 2 },
      {},
      { { true, 0.4f, 0.2f, 1.8f, 0.0f, 2.0f, { { "osc2_level", 0.25f } } } } },

    // Two square waves and a tiny sine: 8-bit, no filtering. A quick random level
    // flip makes the blips.
    { "Other", "Chiptune", { 0, 1, 0, 0 },
      { { 1, 1,  0.0f,  0.0f, 0.5f, 0, 8000.0f, 0.1f },
        { 1, 1,  0.0f, 12.0f, 0.3f, 0, 8000.0f, 0.1f },
        { 2, 1,  0.0f,  0.0f, 0.0f, 0, 8000.0f, 0.1f } },
      0.001f, 0.1f, 0.7f, 0.05f, 0.31f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.7f }, {}, { 0, 1, 2 },
      { { true, 4.0f, 0.0f, { { "osc1_level", 0.2f } } } },
      {} },

    // Two vowel and fold stacks at full morph. Pressure takes the vowel from A to U
    // and the folded band-pass from calm to shrill. A random sweep on the vowel keeps
    // it restless.
    { "Other", "Vowel Storm", { 4, 3, 0, 3 },
      { { 4, 5, 30.0f,   0.0f, 0.45f, 1, 2000.0f, 0.50f, 1, 0.00f },
        { 4, 3, 15.0f, -12.0f, 0.35f, 3,  900.0f, 0.70f, 4, 0.50f },
        { 2, 1,  0.0f,   0.0f, 0.00f, 0,  900.0f, 0.10f } },
      0.01f, 0.4f, 0.6f, 0.5f, 0.09f,
      { 0.50f, 1.00f, 1.00f, 1.00f, 0.2f }, {}, { 0, 1, 2 },
      { { true, 2.5f, 0.3f, { { "osc1_position", 0.2f } } } },
      { { true, 0.3f, 0.6f, 0.3f, 0.6f, 0.5f, { { "osc2_cutoff", 0.3f } } } } },

    // Seven detuned pulses that thin out as you press, under a sub organ that stays
    // close to full. Slide gives the thick, unstable wobble. A fast random detune
    // makes the stack chatter.
    { "Other", "Pulse Meltdown", { 0, 3, 0, 3 },
      { { 4, 7, 35.0f,   0.0f, 0.35f, 1, 2800.0f, 0.30f, 2, 0.00f },
        { 4, 1,  0.0f, -12.0f, 0.35f, 0,  900.0f, 0.10f, 3, 0.80f },
        { 2, 1,  0.0f,  24.0f, 0.10f, 0,  900.0f, 0.10f } },
      0.05f, 1.2f, 0.5f, 1.5f, 0.16f,
      { 0.20f, 0.90f, 0.70f, 1.00f, 0.2f }, {}, { 0, 1, 2 },
      { { true, 9.0f, 0.1f, { { "osc1_detune", 0.3f } } } },
      {} },

    // A closed hi-hat: a burst of white noise through a high pass, gone in a tenth of a second. It ignores the
    // note's pitch, so every key plays the same hat.
    { "Other", "Closed Hat", { 1, 0, 0, 0 },
      { { 5, 1,  0.0f, 0.0f, 0.80f, 2, 7000.0f, 0.25f, 0, 0.0f },
        { 2, 1,  0.0f, 0.0f, 0.00f, 0,  900.0f, 0.2f },
        { 2, 1,  0.0f, 0.0f, 0.00f, 0,  900.0f, 0.2f } },
      0.001f, 0.08f, 0.0f, 0.05f, 0.71f,
      { 1.0f, 1.0f, 1.0f, 0.0f, 0.5f }, {}, { 0, 1, 2 },
      {},
      {} },
};

inline constexpr int numPresets = (int) (sizeof (presetList) / sizeof (presetList[0]));
}
