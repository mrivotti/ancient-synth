#pragma once

#include <JuceHeader.h>
#include <array>
#include "SynthVoice.h"

class AncientSynthProcessor : public juce::AudioProcessor
{
public:
    AncientSynthProcessor();
    ~AncientSynthProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Ancient Synth"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    ancient::SynthSettings readSettings() const;
    float modded (const juce::String& paramId) const;
    void updateLfo (int numSamples);
    void handleMidi (const juce::MidiMessage& message);
    void noteOn (int note, float velocity);
    void noteOff (int note);
    void renderVoices (juce::AudioBuffer<float>& buffer, int start, int numSamples);

    std::array<ancient::SynthVoice, ancient::numVoices> voices;
    uint64_t stampCounter = 0;

    double sampleRate = 44100.0;
    double lfoPhase = 0.0;
    float lfoValue = 0.0f;   // -1..1, updated once per block

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AncientSynthProcessor)
};
