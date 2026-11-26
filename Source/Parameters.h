#pragma once

#include <JuceHeader.h>
#include <vector>
#include "Wavetables.h"

namespace ancient
{
constexpr int numOscs    = 3;   // three "waves"
constexpr int maxUnison  = 7;   // max unison voices per wave
constexpr int numVoices  = 16;  // polyphony

// Wavetable plays the table chosen by the Table dropdown, at the wave's Position.
enum class Wave { Saw = 0, Square, Sine, Triangle, Wavetable, Noise };
enum class FilterType { Off = 0, LowPass, HighPass, BandPass };

constexpr int numLfos = 3;  // LFO 1 keeps the original parameter IDs; 2 and 3 are added after it
constexpr int numRandoms = 3;
constexpr int numAdsrs = 3;
// Modulation sources, by index: the LFOs, then the Random sources, then the ADSR sources, then the macros.
// Each source has its own amount on every modulatable target.
constexpr int numMacros = 4;   // knobs the player turns; each can be assigned to many targets, like any source
constexpr int numSources = numLfos + numRandoms + numAdsrs + numMacros;
inline constexpr int randomSource (int i) noexcept { return numLfos + i; }
inline constexpr int adsrSource (int i) noexcept { return numLfos + numRandoms + i; }
inline constexpr int macroSource (int i) noexcept { return numLfos + numRandoms + numAdsrs + i; }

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

// Whether an LFO runs freely (0) or restarts with every note, each voice having its own (1).
inline juce::String lfoKeyId (int lfo)
{
    return lfo == 0 ? juce::String ("lfo_key") : "lfo" + juce::String (lfo + 1) + "_key";
}

inline juce::String lfoDivisionId (int lfo)
{
    return lfo == 0 ? juce::String ("lfo_division") : "lfo" + juce::String (lfo + 1) + "_division";
}

// Older sessions and preset files stored the filter type with "Off" as its first entry (0 Off, 1 Low Pass, 2 High Pass,
// 3 Band Pass) and had no power button. This converts one old type to the new type index (0 Low Pass, 1 High Pass,
// 2 Band Pass) and works out whether the filter is on: Off is off, and anything else is on unless a power button
// from an interim build said otherwise.
struct FilterPowerAndType { bool on; int type; };
inline FilterPowerAndType migrateOldFilterType (int oldType, bool previousOn = true) noexcept
{
    return { previousOn && oldType != 0, oldType > 0 ? oldType - 1 : 0 };
}

// The display name of a modulation source, by its index.
inline juce::String sourceName (int s)
{
    if (s < numLfos)
        return "LFO " + juce::String (s + 1);
    if (s < numLfos + numRandoms)
        return "Random " + juce::String (s - numLfos + 1);
    if (s < numLfos + numRandoms + numAdsrs)
        return "ADSR " + juce::String (s - numLfos - numRandoms + 1);
    return "Macro " + juce::String (s - numLfos - numRandoms - numAdsrs + 1);
}

// Macro i: a knob from 0 to 1 that the player turns. What it moves is set by its amounts on the targets.
inline juce::String macroId (int i) { return "macro" + juce::String (i + 1); }

// Random source i: how often it picks a new value, and how far it glides toward it.
inline juce::String randomRateId (int i)   { return "rnd" + juce::String (i + 1) + "_rate"; }
inline juce::String randomSmoothId (int i) { return "rnd" + juce::String (i + 1) + "_smooth"; }

// Whether a Random source is shared by all notes (0) or every note has its own (1).
inline juce::String randomKeyId (int i)    { return "rnd" + juce::String (i + 1) + "_key"; }

// ADSR source i: its shape. Its trigger is a button, not a parameter, so it is not saved.
inline juce::String adsrDelayId (int i)   { return "adsr" + juce::String (i + 1) + "_delay"; }
inline juce::String adsrAttackId (int i)  { return "adsr" + juce::String (i + 1) + "_attack"; }
inline juce::String adsrDecayId (int i)   { return "adsr" + juce::String (i + 1) + "_decay"; }
inline juce::String adsrSustainId (int i) { return "adsr" + juce::String (i + 1) + "_sustain"; }
inline juce::String adsrReleaseId (int i) { return "adsr" + juce::String (i + 1) + "_release"; }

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
        targets.push_back ({ oscId (o, "fm"),        prefix + "FM" });
        targets.push_back ({ oscId (o, "ring"),      prefix + "Ring" });
    }

    targets.push_back ({ "amp_attack",  "Amp Attack" });
    targets.push_back ({ "amp_decay",   "Amp Decay" });
    targets.push_back ({ "amp_sustain", "Amp Sustain" });
    targets.push_back ({ "amp_release", "Amp Release" });
    targets.push_back ({ "master",      "Master" });

    targets.push_back ({ "mpe_bend",     "MPE Bend" });
    targets.push_back ({ "pitch_lock",   "Pitch Lock" });
    targets.push_back ({ "mpe_pressure", "MPE Press" });
    targets.push_back ({ "mpe_slide",    "MPE Slide" });
    targets.push_back ({ "mpe_morph",    "MPE Morph" });

    return targets;
}

//==============================================================================
// How a knob's value reads, in the synth and in the host, and how typed text is read back.
enum class Unit { percent, hertz, frequency, seconds, milliseconds, semitones, cents, plain };

inline juce::String valueText (Unit unit, float v)
{
    auto whole = [] (float x) { return juce::String (juce::roundToInt (x)); };

    switch (unit)
    {
        case Unit::percent:      return whole (v * 100.0f) + "%";
        case Unit::hertz:        return juce::String (v, 2) + " Hz";
        case Unit::frequency:    return v < 999.5f ? whole (v) + " Hz" : juce::String (v / 1000.0f, 2) + " kHz";
        case Unit::seconds:      return v < 0.9995f ? whole (v * 1000.0f) + " ms" : juce::String (v, 2) + " s";
        case Unit::milliseconds: return whole (v) + " ms";
        case Unit::semitones:    return (v >= 0.5f ? "+" : "") + whole (v) + " st";
        case Unit::cents:        return juce::String (v, 1) + " ct";
        case Unit::plain:        break;
    }
    return juce::String (v, 2);
}

// A number typed without its unit is read in the unit shown for large values: percent, Hz, seconds.
inline float valueFromText (Unit unit, const juce::String& text)
{
    const auto t = text.trim().toLowerCase();
    const float v = t.getFloatValue();

    switch (unit)
    {
        case Unit::percent:      return v * 0.01f;
        case Unit::frequency:    return t.containsChar ('k') ? v * 1000.0f : v;
        case Unit::seconds:      return t.endsWith ("ms") ? v * 0.001f : v;
        case Unit::hertz:
        case Unit::milliseconds:
        case Unit::semitones:
        case Unit::cents:
        case Unit::plain:        break;
    }
    return v;
}

inline juce::AudioParameterFloatAttributes shownAs (Unit unit)
{
    return juce::AudioParameterFloatAttributes()
        .withStringFromValueFunction ([unit] (float v, int) { return valueText (unit, v); })
        .withValueFromStringFunction ([unit] (const juce::String& t) { return valueFromText (unit, t); });
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;

    AudioProcessorValueTreeState::ParameterLayout layout;

    const StringArray waveNames   { "Saw", "Square", "Sine", "Triangle", "Wavetable", "Noise" };
    // The filter's power is its own button (filter_on), so the types are just these three: index + 1 is the FilterType.
    const StringArray filterNames { "Low Pass", "High Pass", "Band Pass" };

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
                                                           NormalisableRange<float> (0.0f, 1.0f), 0.0f, shownAs (Unit::percent)));
        layout.add (std::make_unique<AudioParameterInt> (pid (oscId (o, "voices")), name + "Voices",
                                                         1, maxUnison, defaultVoices[o]));
        layout.add (std::make_unique<AudioParameterFloat> (pid (oscId (o, "detune")), name + "Detune",
                                                           NormalisableRange<float> (0.0f, 100.0f),
                                                           defaultDetune[o], shownAs (Unit::cents)));
        layout.add (std::make_unique<AudioParameterFloat> (pid (oscId (o, "pitch")), name + "Pitch",
                                                           NormalisableRange<float> (-24.0f, 24.0f, 1.0f), defaultPitch[o], shownAs (Unit::semitones)));
        layout.add (std::make_unique<AudioParameterFloat> (pid (oscId (o, "level")), name + "Level",
                                                           NormalisableRange<float> (0.0f, 1.0f),
                                                           defaultLevel[o], shownAs (Unit::percent)));

        // FM and ring mod: another wave bends this wave's phase (FM), or multiplies it (Ring), at audio rate. Both use
        // the same source wave. Source Off (or this wave itself) turns them off. (The ID is "fm_source" from before Ring.)
        layout.add (std::make_unique<AudioParameterChoice> (pid (oscId (o, "fm_source")), name + "Mod Source",
                                                            StringArray { "Off", "Wave 1", "Wave 2", "Wave 3" }, 0));
        layout.add (std::make_unique<AudioParameterFloat> (pid (oscId (o, "fm")), name + "FM",
                                                           NormalisableRange<float> (0.0f, 1.0f), 0.0f, shownAs (Unit::percent)));
        layout.add (std::make_unique<AudioParameterFloat> (pid (oscId (o, "ring")), name + "Ring",
                                                           NormalisableRange<float> (0.0f, 1.0f), 0.0f, shownAs (Unit::percent)));

        layout.add (std::make_unique<AudioParameterChoice> (pid (oscRouteId (o)), name + "Route",
                                                            StringArray { "Filter 1", "Filter 2", "Filter 3" }, o));
        layout.add (std::make_unique<AudioParameterChoice> (pid (oscId (o, "filter_type")), "Filter " + String (o + 1) + " Type",
                                                            filterNames, 0));
        // The filter's power button: off, the waves routed to it pass through unfiltered. The type is kept.
        // A two-item choice rather than a bool: a choice snaps to 0 or 1 when set, but a bool keeps a fuzzed 0.63,
        // which then no longer matches the saved state (pluginval's state restoration test catches it). Same 0/1 values.
        layout.add (std::make_unique<AudioParameterChoice> (pid (oscId (o, "filter_on")), "Filter " + String (o + 1) + " On",
                                                            StringArray { "Off", "On" }, defaultFilter[o] != 0 ? 1 : 0));
        layout.add (std::make_unique<AudioParameterChoice> (pid (oscId (o, "slope")), "Filter " + String (o + 1) + " Slope",
                                                            StringArray { "12 dB", "24 dB" }, 0));
        // Key tracking: how far the cutoff follows the note. 1 moves it an octave for every octave played,
        // from middle C; 0 leaves it where it is.
        layout.add (std::make_unique<AudioParameterFloat> (pid (oscId (o, "keytrack")), "Filter " + String (o + 1) + " Key Track",
                                                           NormalisableRange<float> (0.0f, 1.0f), 0.0f, shownAs (Unit::percent)));
        // Drive: saturates the signal on its way into the filter.
        layout.add (std::make_unique<AudioParameterFloat> (pid (oscId (o, "drive")), "Filter " + String (o + 1) + " Drive",
                                                           NormalisableRange<float> (0.0f, 1.0f), 0.0f, shownAs (Unit::percent)));
        layout.add (std::make_unique<AudioParameterFloat> (pid (oscId (o, "cutoff")), name + "Cutoff",
                                                           NormalisableRange<float> (20.0f, 20000.0f, 0.0f, 0.3f),
                                                           900.0f, shownAs (Unit::frequency)));
        layout.add (std::make_unique<AudioParameterFloat> (pid (oscId (o, "resonance")), name + "Resonance",
                                                           NormalisableRange<float> (0.0f, 1.0f), 0.3f, shownAs (Unit::percent)));
    }

    // Shared amplitude envelope and master output.
    layout.add (std::make_unique<AudioParameterFloat> (pid ("amp_attack"), "Amp Attack",
                                                       NormalisableRange<float> (0.001f, 5.0f, 0.0f, 0.3f), 0.01f, shownAs (Unit::seconds)));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("amp_decay"), "Amp Decay",
                                                       NormalisableRange<float> (0.001f, 5.0f, 0.0f, 0.3f), 0.3f, shownAs (Unit::seconds)));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("amp_sustain"), "Amp Sustain",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.8f, shownAs (Unit::percent)));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("amp_release"), "Amp Release",
                                                       NormalisableRange<float> (0.001f, 10.0f, 0.0f, 0.3f), 0.5f, shownAs (Unit::seconds)));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("master"), "Master",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.5f, shownAs (Unit::percent)));

    // How notes are played. Poly gives every note a voice. Mono plays one note at a time, the last one held,
    // and starts its envelopes again for every note. Legato is Mono, but a note played while another is
    // held carries on from it instead. Glide is how long a note takes to slide from the last one's pitch
    // (Mono and Legato only).
    layout.add (std::make_unique<AudioParameterChoice> (pid ("voice_mode"), "Voice Mode",
                                                        StringArray { "Poly", "Mono", "Legato" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("glide"), "Glide",
                                                       NormalisableRange<float> (0.0f, 2.0f, 0.0f, 0.4f), 0.0f, shownAs (Unit::seconds)));

    // How much velocity matters: Vel Amp is how much it sets the volume (1 is fully, as it always was), and
    // Vel Cutoff how far it moves the filters' cutoffs, up to two octaves up (hard) or down (soft).
    layout.add (std::make_unique<AudioParameterFloat> (pid ("vel_amp"), "Velocity to Volume",
                                                       NormalisableRange<float> (0.0f, 1.0f), 1.0f, shownAs (Unit::percent)));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("vel_cutoff"), "Velocity to Cutoff",
                                                       NormalisableRange<float> (-1.0f, 1.0f), 0.0f, shownAs (Unit::percent)));

    // One amount parameter per modulation source and modulatable target.
    for (int s = 0; s < numSources; ++s)
        for (const auto& target : modTargets())
            layout.add (std::make_unique<AudioParameterFloat> (pid (modId (target.paramId, s)),
                                                               sourceName (s) + " Mod " + target.name,
                                                               NormalisableRange<float> (-1.0f, 1.0f), 0.0f,
                                                               // The amounts belong to the synth's own modulation: they are
                                                               // saved with the project but kept out of the host's automation.
                                                               shownAs (Unit::percent).withAutomatable (false)));

    // The macros: plain knobs, automatable and MIDI-learnable. Each is a source with its amount on every target.
    for (int i = 0; i < numMacros; ++i)
        layout.add (std::make_unique<AudioParameterFloat> (pid (macroId (i)), "Macro " + String (i + 1),
                                                           NormalisableRange<float> (0.0f, 1.0f), 0.0f, shownAs (Unit::percent)));

    // The Random sources: how often each picks a value, and how far it glides toward it.
    for (int i = 0; i < numRandoms; ++i)
    {
        const String name = "Random " + String (i + 1) + " ";
        layout.add (std::make_unique<AudioParameterFloat> (pid (randomRateId (i)), name + "Rate",
                                                           NormalisableRange<float> (0.05f, 20.0f, 0.0f, 0.3f), 2.0f, shownAs (Unit::hertz)));
        layout.add (std::make_unique<AudioParameterFloat> (pid (randomSmoothId (i)), name + "Smooth",
                                                           NormalisableRange<float> (0.0f, 1.0f), 0.0f, shownAs (Unit::percent)));
        layout.add (std::make_unique<AudioParameterChoice> (pid (randomKeyId (i)), name + "Phase",
                                                            StringArray { "Free", "Per note" }, 0));
    }

    // The ADSR sources: the shape of each. Their output runs 0 to 1.
    for (int i = 0; i < numAdsrs; ++i)
    {
        const String name = "ADSR " + String (i + 1) + " ";
        layout.add (std::make_unique<AudioParameterFloat> (pid (adsrDelayId (i)), name + "Delay",
                                                           NormalisableRange<float> (0.0f, 10.0f, 0.0f, 0.3f), 0.0f, shownAs (Unit::seconds)));
        layout.add (std::make_unique<AudioParameterFloat> (pid (adsrAttackId (i)), name + "Attack",
                                                           NormalisableRange<float> (0.001f, 5.0f, 0.0f, 0.3f), 0.05f, shownAs (Unit::seconds)));
        layout.add (std::make_unique<AudioParameterFloat> (pid (adsrDecayId (i)), name + "Decay",
                                                           NormalisableRange<float> (0.001f, 5.0f, 0.0f, 0.3f), 0.3f, shownAs (Unit::seconds)));
        layout.add (std::make_unique<AudioParameterFloat> (pid (adsrSustainId (i)), name + "Sustain",
                                                           NormalisableRange<float> (0.0f, 1.0f), 0.6f, shownAs (Unit::percent)));
        layout.add (std::make_unique<AudioParameterFloat> (pid (adsrReleaseId (i)), name + "Release",
                                                           NormalisableRange<float> (0.001f, 10.0f, 0.0f, 0.3f), 0.5f, shownAs (Unit::seconds)));
    }

    // The LFOs: a rate and a shape each.
    const float defaultRate[numLfos]  { 1.0f, 0.25f, 4.0f };
    const int   defaultShape[numLfos] { 0, 1, 2 };

    for (int l = 0; l < numLfos; ++l)
    {
        const String name = "LFO " + String (l + 1) + " ";
        layout.add (std::make_unique<AudioParameterFloat> (pid (lfoRateId (l)), name + "Rate",
                                                           NormalisableRange<float> (0.05f, 20.0f, 0.0f, 0.3f), defaultRate[l], shownAs (Unit::plain)));
        layout.add (std::make_unique<AudioParameterChoice> (pid (lfoShapeId (l)), name + "Shape",
                                                            StringArray { "Sine", "Triangle", "Saw", "Square" }, defaultShape[l]));
        layout.add (std::make_unique<AudioParameterChoice> (pid (lfoModeId (l)), name + "Mode",
                                                            StringArray { "Hz", "Seconds", "Tempo" }, 0));
        layout.add (std::make_unique<AudioParameterChoice> (pid (lfoKeyId (l)), name + "Phase",
                                                            StringArray { "Free", "Per note" }, 0));
        layout.add (std::make_unique<AudioParameterChoice> (pid (lfoDivisionId (l)), name + "Division",
                                                            StringArray { "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/32" },
                                                            defaultLfoDivision));
    }

    // MPE expression depth: how far each expression input reaches. 1 is full, 0 turns it off.
    layout.add (std::make_unique<AudioParameterFloat> (pid ("mpe_bend"), "MPE Bend",
                                                       NormalisableRange<float> (0.0f, 1.0f), 1.0f, shownAs (Unit::percent)));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("mpe_pressure"), "MPE Pressure",
                                                       NormalisableRange<float> (0.0f, 1.0f), 1.0f, shownAs (Unit::percent)));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("mpe_slide"), "MPE Slide",
                                                       NormalisableRange<float> (0.0f, 1.0f), 1.0f, shownAs (Unit::percent)));
    // Pitch Lock: each preset sets it, like the other MPE depths.
    layout.add (std::make_unique<AudioParameterFloat> (pid ("pitch_lock"), "Pitch Lock",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.0f, shownAs (Unit::percent)));
    // Morph: how far pressure moves each wavetable's Position. Off by default, so older presets sound the same.
    layout.add (std::make_unique<AudioParameterFloat> (pid ("mpe_morph"), "MPE Morph",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.0f, shownAs (Unit::percent)));

    // Auto follows the controller's MPE Configuration Message. On treats channels 2-16 as MPE
    // channels without waiting for it, for controllers that never send one.
    layout.add (std::make_unique<AudioParameterChoice> (pid ("mpe_mode"), "MPE Mode",
                                                        StringArray { "Auto", "On" }, 0));

    // Effects, after the synth: the reverb and the delay, each with a wet mix. Off by default.
    layout.add (std::make_unique<AudioParameterFloat> (pid ("reverb_mix"), "Reverb Mix",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.0f, shownAs (Unit::percent)));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("reverb_size"), "Reverb Size",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.5f, shownAs (Unit::percent)));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("reverb_damping"), "Reverb Damping",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.5f, shownAs (Unit::percent)));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("delay_mix"), "Delay Mix",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.0f, shownAs (Unit::percent)));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("delay_time"), "Delay Time",
                                                       NormalisableRange<float> (1.0f, 2000.0f, 0.0f, 0.4f), 350.0f, shownAs (Unit::milliseconds)));
    layout.add (std::make_unique<AudioParameterChoice> (pid ("delay_sync"), "Delay Sync",
                                                        StringArray { "Free", "1/4", "1/4 dotted", "1/8", "1/8 dotted", "1/8 triplet", "1/16", "1/16 dotted" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("delay_feedback"), "Delay Feedback",
                                                       NormalisableRange<float> (0.0f, 0.95f), 0.4f, shownAs (Unit::percent)));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("delay_tone"), "Delay Tone",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.6f, shownAs (Unit::percent)));
    layout.add (std::make_unique<AudioParameterChoice> (pid ("delay_mode"), "Delay Mode",
                                                        StringArray { "Stereo", "Ping-Pong" }, 0));

    layout.add (std::make_unique<AudioParameterFloat> (pid ("chorus_mix"), "Chorus Mix",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.0f, shownAs (Unit::percent)));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("chorus_rate"), "Chorus Rate",
                                                       NormalisableRange<float> (0.05f, 5.0f, 0.0f, 0.5f), 0.8f, shownAs (Unit::hertz)));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("chorus_depth"), "Chorus Depth",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.5f, shownAs (Unit::percent)));
    layout.add (std::make_unique<AudioParameterChoice> (pid ("chorus_type"), "Chorus Type",
                                                        StringArray { "Chorus", "Flanger", "Phaser" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("chorus_feedback"), "Chorus Feedback",
                                                       NormalisableRange<float> (0.0f, 0.9f), 0.3f, shownAs (Unit::percent)));

    layout.add (std::make_unique<AudioParameterFloat> (pid ("drive_mix"), "Drive Mix",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.0f, shownAs (Unit::percent)));
    layout.add (std::make_unique<AudioParameterFloat> (pid ("drive_amount"), "Drive Amount",
                                                       NormalisableRange<float> (0.0f, 1.0f), 0.5f, shownAs (Unit::percent)));

    return layout;
}
}
