#pragma once

#include <JuceHeader.h>
#include <array>
#include <vector>
#include "SynthVoice.h"
#include "Presets.h"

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

    // Each preset in ancient::presetList is one program, so the host's preset menu lists them.
    int getNumPrograms() override { return ancient::numPresets; }
    int getCurrentProgram() override { return currentPreset.load(); }
    void setCurrentProgram (int index) override { loadPreset (index); }
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    // Sets every parameter to the preset's values and makes it the current program.
    void loadPreset (int index);

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> currentPreset { 0 };  // index into ancient::presetList; 0 is "Default"

    // One entry per voice, written by the audio thread and read by the editor's
    // MPE display. Values are raw controller data, before the depth knobs.
    struct FingerView
    {
        std::atomic<bool>  active { false };
        std::atomic<int>   note { -1 };
        std::atomic<float> bend { 0.0f };      // semitones
        std::atomic<float> pressure { 0.0f };  // 0..1
        std::atomic<float> slide { 0.0f };     // -1..1
    };
    std::array<FingerView, ancient::numVoices> fingers;
    std::atomic<int> zoneLower { 0 }, zoneUpper { 0 };  // member channels in effect, for the display
    std::array<std::atomic<float>, ancient::numLfos> lfoOut {};  // current LFO values, -1..1, for the knobs

    // The knob's position with every LFO applied, as a normalised value. For the display.
    float displayNormalised (const juce::String& paramId) const;

private:
    void publishFingers();
    int lowerMembers() const noexcept { return mpeForced ? 15 : mpeLowerMembers; }
    int upperMembers() const noexcept { return mpeUpperMembers; }

    // Per-channel controller state used for MPE. Channels are 0-based.
    struct MpeChannel
    {
        int pitchWheel = 8192;      // 0..16383, centre 8192
        float pressure = 0.0f;      // channel pressure, 0..1
        float slide = 0.0f;         // CC74, -1..1
        int bendRange = 48;         // semitones, set by RPN 0 (MPE default for member channels)
        int rpnMsb = 127, rpnLsb = 127;  // 127/127 means no RPN selected
    };

    ancient::SynthSettings readSettings() const;
    float modded (const juce::String& paramId) const;
    void updateLfo (int numSamples);
    void handleMidi (const juce::MidiMessage& message, int64_t when);
    void handleController (int channel, int controller, int value);
    void noteOn (int note, float velocity, int channel);
    void noteOff (int note, int channel);

    // A Note On waits a short time before it starts. If the Note Off of the note it
    // replaces arrives in that time, the old voice glides to the new note instead of
    // retriggering. Seaboard controllers hand notes over this way when a finger slides.
    struct PendingNote
    {
        int note;
        float velocity;
        int channel;
        int64_t due;  // the sample when the note starts
    };
    void queueNote (int note, float velocity, int channel, int64_t when);
    bool glideEnabled() const { return apvts.getRawParameterValue ("glide")->load() >= 0.5f; }
    void startDuePending (int64_t now);

    std::vector<PendingNote> pendingNotes;
    std::vector<juce::MidiMessageMetadata> eventScratch;  // this block's MIDI, copied for splitting
    int64_t sampleClock = 0;     // the sample at the start of the current block
    int pendingSamples = 0;      // how long a Note On waits, in samples
    void renderVoices (juce::AudioBuffer<float>& buffer, int start, int numSamples);

    bool mpeActive() const noexcept { return lowerMembers() > 0 || upperMembers() > 0; }
    bool isMpeMember (int channel) const noexcept;
    ancient::MpeExpression expressionFor (int channel) const;
    bool sameKey (const ancient::SynthVoice& v, int note, int channel) const noexcept;

    std::array<ancient::SynthVoice, ancient::numVoices> voices;
    uint64_t stampCounter = 0;

    std::array<MpeChannel, 16> mpeChannels {};
    int mpeLowerMembers = 0;   // member channels in the lower zone (master = channel 1)
    int mpeUpperMembers = 0;   // member channels in the upper zone (master = channel 16)

    // Depth of each MPE input, from the mpe_* parameters. Read once per block.
    struct MpeDepth
    {
        float bend = 1.0f, pressure = 1.0f, slide = 1.0f, morph = 0.0f;
    } mpeDepth;
    bool mpeForced = false;    // mpe_mode is On

    double sampleRate = 44100.0;
    void readHost();

    std::array<double, ancient::numLfos> lfoPhase {};
    double hostBpm = 120.0;      // the host's tempo, or 120 without one
    double hostPpq = 0.0;        // the host's position in quarter notes
    bool hostHasPpq = false;     // true when the host reports a position
    std::array<float, ancient::numLfos> lfoValue {};   // -1..1, updated once per block

    float modulatedNorm (const juce::String& paramId, const std::array<float, ancient::numLfos>& values) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AncientSynthProcessor)
};
