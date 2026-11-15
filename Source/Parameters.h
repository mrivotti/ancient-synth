#pragma once

#include <JuceHeader.h>
#include <vector>
#include "Wavetables.h"

namespace ancient
{
constexpr int numOscs    = 3;   // three "waves"
constexpr int maxUnison  = 7;   // max unison voices per wave
constexpr int numVoices  = 8;   // polyphony

// Wavetable plays the table chosen by the Table dropdown, at the wave's Position.
enum class Wave { Saw = 0, Square, Sine, Triangle, Wavetable };
enum class FilterType { Off = 0, LowPass, HighPass, BandPass };

constexpr int numLfos = 3;  // LFO 1 keeps the original parameter IDs; 2 and 3 are added after it

// Pitch Lock: a dead zone around the centre of the bend. At full lock, bend within half a
// semitone of the centre is ignored, so a note played slightly off still sounds in tune.
// Past the zone the pitch follows the bend, minus the zone, so it doesn't jump.
inline constexpr float pitchLockZoneSemitones = 0.5f;

inline float lockedBend (float bend, float lock) noexcept
{
    const float zone = juce::jlimit (0.0f, 1.0f, lock) * pitchLockZoneSemitones;
    if (bend > zone)
        return bend - zone;
    if (bend < -zone)
        return bend + zone;
    return 0.0f;
}

// Parameter ID for oscillator `osc` (0-based), e.g. "osc1_wave".
inline juce::String oscId (int osc, const char* suffix)
{
    return "osc" + juce::String (osc + 1) + "_" + suffix;
}

// Which shared filter a wave feeds: "Filter 1", "Filter 2" or "Filter 3".
inline juce::String oscRouteId (int osc)
{
    return oscId (osc, "route");
}

inline juce::ParameterID pid (const juce::String& id)
{
    return juce::ParameterID { id, 1 };
}

// A knob the LFO can modulate, and its display name.
struct ModTarget
{
    juce::String paramId;
    juce::String name;
};

// Each modulatable parameter has a hidden amount parameter alongside it: -1..1,
// where 0 means "not assigned" and the sign sets the direction of the sweep.
// The amount of LFO `lfo` (0-based) on a parameter. LFO 1 keeps the original IDs so saved projects still load.
inline juce::String modId (const juce::String& paramId, int lfo = 0)
{
    const juce::String prefix = lfo == 0 ? juce::String ("mod_") : "mod" + juce::String (lfo + 1) + "_";
    return prefix + paramId;
}

inline juce::String lfoRateId (int lfo)
{
    return lfo == 0 ? juce::String ("lfo_rate") : "lfo" + juce::String (lfo + 1) + "_rate";
}

inline juce::String lfoShapeId (int lfo)
{
    return lfo == 0 ? juce::String ("lfo_shape") : "lfo" + juce::String (lfo + 1) + "_shape";
}

// How an LFO's rate parameter is read: 0 Hz, 1 Seconds (the value is the cycle length), 2 Tempo.
inline juce::String lfoModeId (int lfo)
{
    return lfo == 0 ? juce::String ("lfo_mode") : "lfo" + juce::String (lfo + 1) + "_mode";
}

inline juce::String lfoDivisionId (int lfo)
{
    return lfo == 0 ? juce::String ("lfo_division") : "lfo" + juce::String (lfo + 1) + "_division";
}

// Tempo divisions: the beats in one LFO cycle, in the order the dropdown lists them.
inline constexpr double lfoDivisionBeats[] { 16.0, 8.0, 4.0, 2.0, 1.0, 0.5, 0.25, 0.125 };
inline constexpr int numLfoDivisions = 8;
inline constexpr int defaultLfoDivision = 4;   // 1/4

inline std::vector<ModTarget> modTargets()
{
    std::vector<ModTarget> targets;

    for (int o = 0; o < numOscs; ++o)
    {
        const juce::String prefix = "Osc " + juce::String (o + 1) + " ";
        targets.push_back ({ oscId (o, "voices"),    prefix + "Voices" });
        targets.push_back ({ oscId (o, "detune"),    prefix + "Detune" });
        targets.push_back ({ oscId (o, "pitch"),     prefix + "Pitch" });
        targets.push_back ({ oscId (o, "level"),     prefix + "Level" });
        targets.push_back ({ oscId (o, "cutoff"),    prefix + "Cutoff" });
        targets.push_back ({ oscId (o, "resonance"), prefix + "Resonance" });
        targets.push_back ({ oscId (o, "position"),  prefix + "Position" });
    }

    targets.push_back ({ "amp_attack",  "Amp Attack" });
    targets.push_back ({ "amp_decay",   "Amp Decay" });
    targets.push_back ({ "amp_sustain", "Amp Sustain" });
    targets.push_back ({ "amp_release", "Amp Release" });
    targets.push_back ({ "master",      "Master" });

    return targets;
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;

    AudioProcessorValueTreeState::ParameterLayout layout;

    const StringArray waveNames   { "Saw", "Square", "Sine", "Triangle", "Wavetable" };
    const StringArray filterNames { "Off", "Low Pass", "High Pass", "Band Pass" };

    const int   defaultWave[numOscs]    { 0, 1, 2 };
    const int   defaultVoices[numOscs]  { 3, 1, 1 };
    const float defaultDetune[numOscs]  { 10.0f, 0.0f, 0.0f };
    const float defaultPitch[numOscs]   { 0.0f, -12.0f, 0.0f };   // wave 2 is a sub-octave square
    const float defaultLevel[numOscs]   { 0.5f, 0.3f, 0.4f };
    const int   defaultFilter[numOscs]  { 1, 0, 0 };

    for (int o = 0; o < numOscs; ++o)
    {
        const String name = "Osc " + String (o + 1) + " ";

        layout.add (std::make_unique<AudioParameterChoice> (pid (oscId (o, "wave")), name + "Wave",
                                                            waveNames, defaultWave[o]));
        layout.add (std::make_unique<AudioParameterChoice> (pid (oscId (o, "table")), name + "Table",
                                                            StringArray { wt::tableNames, wt::numTables }, 0));
        layout.add (std::make_unique<AudioParameterFloat> (pid (oscId (o, "position")), name + "Position",
                                                           NormalisableRange<float> (0.0f, 1.0f), 0.0f));
        layout.add (std::make_unique<AudioParameterInt> (pid (oscId (o, "voices")), name + "Voices",
                                                         1, maxUnison, defaultVoices[o]));
        layout.add (std::make_unique<AudioParameterFloat> (pid (oscId (o, "detune")), name + "Detune",
                                                           NormalisableRange<float> (0.0f, 100.0f),
                                                           defaultDetune[o]));
        layout.add (std::make_unique<AudioParameterFloat> (pid (oscId (o, "pitch")), name + "Pitch",
                                                           NormalisableRange<float> (-24.0f, 24.0f, 1.0f), defaultPitch[o]));
        layout.add (std::make_unique<AudioParameterFloat> (pid (oscId (o, "level")), name + "Level",
                                                           NormalisableRange<float> (0.0f, 1.0f),
                                                           defaultLevel[o]));

        layout.add (std::make_unique<AudioParameterChoice> (pid (oscRouteId (o)), name + "Route",
                                                            StringArray { "Filter 1", "Filter 2", "Filter 3" }, o));
        layout.add (std::make_unique<AudioParameterChoice> (pid (oscId (o, "filter_type")), "Filter " + String (o + 1) + " Type",
                                                            filterNames, defaultFilter[o]));
        layout.add (std::make_unique<AudioParameterFloat> (pid (oscId (o, "cutoff")), name + "Cutoff",
                                                           NormalisableRange<float> (20.0f, 20000.0f, 0.0f, 0.3f),
                                                           900.0f));
        layout.add (std::make_unique<AudioParameterFloat> (pid (oscId (o, "resonance")), name + "Resonance",
                                                           NormalisableRange<float> (0.0f, 1.0f), 0.3f));
    }

    // Shared amplitude envelope and master output.
    layout.add (std::make_unique<AudioParameterFloat> (pid ("amp_attack"), "Amp Attack",
                                                       NormalisableRange<float> (0.001f, 5.0f, 0.0f, 0.3f), 0.01f));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("amp_decay"), "Amp Decay",
                                                       NormalisableRange<float> (0.001f, 5.0f, 0.0f, 0.3f), 0.3f));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("amp_sustain"), "Amp Sustain",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.8f));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("amp_release"), "Amp Release",
                                                       NormalisableRange<float> (0.001f, 10.0f, 0.0f, 0.3f), 0.5f));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("master"), "Master",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.5f));

    // One amount parameter per LFO and modulatable target.
    for (int l = 0; l < numLfos; ++l)
        for (const auto& target : modTargets())
            layout.add (std::make_unique<AudioParameterFloat> (pid (modId (target.paramId, l)),
                                                               "LFO " + String (l + 1) + " Mod " + target.name,
                                                               NormalisableRange<float> (-1.0f, 1.0f), 0.0f));

    // The LFOs: a rate and a shape each.
    const float defaultRate[numLfos]  { 1.0f, 0.25f, 4.0f };
    const int   defaultShape[numLfos] { 0, 1, 2 };

    for (int l = 0; l < numLfos; ++l)
    {
        const String name = "LFO " + String (l + 1) + " ";
        layout.add (std::make_unique<AudioParameterFloat> (pid (lfoRateId (l)), name + "Rate",
                                                           NormalisableRange<float> (0.05f, 20.0f, 0.0f, 0.3f), defaultRate[l]));
        layout.add (std::make_unique<AudioParameterChoice> (pid (lfoShapeId (l)), name + "Shape",
                                                            StringArray { "Sine", "Triangle", "Saw", "Square" }, defaultShape[l]));
        layout.add (std::make_unique<AudioParameterChoice> (pid (lfoModeId (l)), name + "Mode",
                                                            StringArray { "Hz", "Seconds", "Tempo" }, 0));
        layout.add (std::make_unique<AudioParameterChoice> (pid (lfoDivisionId (l)), name + "Division",
                                                            StringArray { "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/32" },
                                                            defaultLfoDivision));
    }

    // MPE expression depth: how far each expression input reaches. 1 is full, 0 turns it off.
    layout.add (std::make_unique<AudioParameterFloat> (pid ("mpe_bend"), "MPE Bend",
                                                       NormalisableRange<float> (0.0f, 1.0f), 1.0f));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("mpe_pressure"), "MPE Pressure",
                                                       NormalisableRange<float> (0.0f, 1.0f), 1.0f));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("mpe_slide"), "MPE Slide",
                                                       NormalisableRange<float> (0.0f, 1.0f), 1.0f));
    // Pitch Lock: not part of presets, so loading one keeps your setting.
    layout.add (std::make_unique<AudioParameterFloat> (pid ("pitch_lock"), "Pitch Lock",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.0f));
    // Morph: how far pressure moves each wavetable's Position. Off by default, so older presets sound the same.
    layout.add (std::make_unique<AudioParameterFloat> (pid ("mpe_morph"), "MPE Morph",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.0f));

    // Auto follows the controller's MPE Configuration Message. On treats channels 2-16 as MPE
    // channels without waiting for it, for controllers that never send one.
    layout.add (std::make_unique<AudioParameterChoice> (pid ("mpe_mode"), "MPE Mode",
                                                        StringArray { "Auto", "On" }, 1));

    return layout;
}
}
