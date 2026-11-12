#pragma once

#include <JuceHeader.h>
#include <vector>

namespace ancient
{
constexpr int numOscs    = 3;   // three "waves"
constexpr int maxUnison  = 7;   // max unison voices per wave
constexpr int numVoices  = 8;   // polyphony

enum class Wave { Saw = 0, Square, Sine, Triangle };
enum class FilterType { Off = 0, LowPass, HighPass, BandPass };

// Parameter ID for oscillator `osc` (0-based), e.g. "osc1_wave".
inline juce::String oscId (int osc, const char* suffix)
{
    return "osc" + juce::String (osc + 1) + "_" + suffix;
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
inline juce::String modId (const juce::String& paramId)
{
    return "mod_" + paramId;
}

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

    const StringArray waveNames   { "Saw", "Square", "Sine", "Triangle" };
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

        layout.add (std::make_unique<AudioParameterChoice> (pid (oscId (o, "filter_type")), name + "Filter",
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

    // One amount parameter per modulatable target.
    for (const auto& target : modTargets())
        layout.add (std::make_unique<AudioParameterFloat> (pid (modId (target.paramId)),
                                                           "Mod " + target.name,
                                                           NormalisableRange<float> (-1.0f, 1.0f), 0.0f));

    // The LFO.
    layout.add (std::make_unique<AudioParameterFloat> (pid ("lfo_rate"), "LFO Rate",
                                                       NormalisableRange<float> (0.05f, 20.0f, 0.0f, 0.3f), 1.0f));
    layout.add (std::make_unique<AudioParameterChoice> (pid ("lfo_shape"), "LFO Shape",
                                                        StringArray { "Sine", "Triangle", "Saw", "Square" }, 0));

    return layout;
}
}
