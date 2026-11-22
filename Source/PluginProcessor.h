#pragma once

#include <JuceHeader.h>
#include <array>
#include <vector>
#include "SynthVoice.h"
#include "Presets.h"
#include "PresetLibrary.h"
#include "Effects.h"

// Tests that click every pixel turn the knobs' MIDI learn menu off, or each click would open a popup.
inline bool midiLearnMenuEnabled = true;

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
    double getTailLengthSeconds() const override;

    // Each preset in ancient::presetList is one program, so the host's preset menu lists them.
    int getNumPrograms() override { return ancient::numPresets; }
    int getCurrentProgram() override { return currentPreset.load(); }
    void setCurrentProgram (int index) override { loadPreset (index); }
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    // Sets every parameter to the preset's values and makes it the current program.
    void loadPreset (int index);

    //==========================================================================
    // The preset library: the factory presets and the player's saved ones. The factory presets are the
    // host's programs; saved presets are files in the library's folder, and are loaded and saved from the editor.
    ancient::PresetLibrary library;

    // Which preset is loaded: a factory one, or a saved one by name and type.
    struct CurrentPreset
    {
        bool user = false;
        juce::String name, category;
    };
    CurrentPreset getCurrentPreset() const;

    // Counts up whenever the loaded preset changes or the library is saved to, so the editor knows to refresh.
    int getPresetRevision() const noexcept { return presetRevision.load(); }

    // The sound as it is now, as a preset file. Everything the synth keeps is in it except the MPE mode, which
    // belongs to the controller and not to a sound.
    std::unique_ptr<juce::XmlElement> createPresetXml (const juce::String& name, const juce::String& category) const;

    // Saves the sound as a preset in the library, makes it the current one, and lists it. False, with the reason, if it can't.
    bool saveUserPreset (const juce::String& name, const juce::String& category, juce::String& error);

    // Loads a preset from the library: a factory one by its index, a saved one from its file. A saved preset sets
    // every parameter: those it doesn't mention go to their defaults, so it sounds the same whatever was loaded before.
    bool loadEntry (const ancient::PresetEntry& entry);

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> currentPreset { 0 };  // index into ancient::presetList; 0 is "Default"

    // How many times a preset or state load gave up waiting for the audio thread to fall silent. It stays
    // at 0 while the audio thread is running normally; the tests check it.
    std::atomic<int> loadTimeouts { 0 };

    // How far down the output limiter has turned the volume since it was last cleared: 1 means it never acted.
    float limiterLowestGain() const noexcept { return limiter.lowestGain(); }
    void clearLimiterLowestGain() noexcept { limiter.clearLowestGain(); }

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
    // The wheels, aftertouch and pedal of a keyboard on an ordinary (non-MPE) channel, for the display.
    std::atomic<float> wheelPitch { 0.0f };     // -1..1, 0 is centred
    std::atomic<float> wheelMod { 0.0f };       // 0..1
    std::atomic<float> wheelPressure { 0.0f };  // 0..1
    std::atomic<bool> pedalDown { false };
    std::atomic<int> zoneLower { 0 }, zoneUpper { 0 };  // member channels in effect, for the display
    std::array<std::atomic<float>, ancient::numSources> sourceOut {};  // current value of each source, for the tiles and knobs

    // The ADSR's trigger: the button on its tile, held down to gate it.
    void setAdsrGate (int adsr, bool held) noexcept { adsrGate[(size_t) adsr].store (held); }
    // The wavetable Position each oscillator is playing, for the wave graph: the newest held
    // note's, which includes MPE morph, or the knob with LFO when no note is held.
    std::array<std::atomic<float>, ancient::numOscs> displayPosition {};

    // MIDI learn. A hardware knob (a CC number) can be tied to any parameter; the map belongs to the controller,
    // so it is saved with the session but not in presets. Learning is armed for one parameter: the next
    // CC that arrives is tied to it. CCs the synth already uses (mod wheel, pedal, RPN, channel mode) can't be learned.
    static bool isLearnableCc (int cc) noexcept;
    void armMidiLearn (const juce::String& paramId);         // "" cancels
    juce::String getMidiLearnTarget() const;                 // "" when not armed
    int getCcFor (const juce::String& paramId) const;        // -1 when unmapped
    void forgetCc (const juce::String& paramId);
    int getMidiMapRevision() const noexcept { return midiMapRevision.load(); }

    // The knob's position with every LFO applied, as a normalised value. For the display.
    float displayNormalised (const juce::String& paramId) const;

private:
    // CC number -> index into learnable (-1 none). Written by the audio thread (learning) and the message thread (forgetting).
    std::vector<juce::RangedAudioParameter*> learnable;
    std::array<std::atomic<int>, 128> ccTarget;
    std::atomic<int> learnIndex { -1 };
    std::atomic<int> midiMapRevision { 0 };
    int indexOfParam (const juce::String& paramId) const;
    void applyMappedCc (int cc, int value);

    // Runs `change` (which sets many parameters) while the output is silent. A preset sets hundreds of
    // parameters one at a time; without this the audio thread could render a block in the middle of it
    // and play half of the old sound with half of the new. The output fades out over a few milliseconds,
    // `change` runs once the audio thread says it has, and the output fades back in.
    template <typename Change>
    void changeWhileMuted (Change&& change);

    void applyPresetXml (const juce::XmlElement& xml);
    mutable juce::CriticalSection presetLock;
    bool userPresetActive = false;                  // a saved preset is the current one (guarded by presetLock)
    juce::String userPresetName, userPresetCategory;
    std::atomic<int> presetRevision { 0 };

    std::atomic<bool> muteRequested { false };
    std::atomic<bool> muteAcknowledged { false };
    std::atomic<juce::uint32> lastBlockMs { 0 };           // when the audio thread last ran, to tell if it is running
    std::atomic<juce::Thread::ThreadID> audioThread { nullptr };
    float outputGate = 1.0f;                                // the fade, 1 open and 0 silent. Audio thread only.

    // A knob the sources can modulate, with everything the audio thread needs looked up once, in the
    // constructor: the parameter, its raw value, and the amount of every source on it.
    struct ModulatedParam
    {
        juce::RangedAudioParameter* param = nullptr;
        std::array<std::atomic<float>*, ancient::numSources> amounts {};
    };

    struct OscParams
    {
        std::atomic<float>* wave = nullptr;
        std::atomic<float>* route = nullptr;
        std::atomic<float>* filterType = nullptr;
        std::atomic<float>* filterOn = nullptr;
        std::atomic<float>* table = nullptr;
        std::atomic<float>* slope = nullptr;
        std::atomic<float>* keyTrack = nullptr;
        std::atomic<float>* drive = nullptr;
        std::atomic<float>* fmSource = nullptr;
        ModulatedParam voices, detune, pitch, level, cutoff, resonance, position, fm, ring;
    };

    struct LfoParams { std::atomic<float>* shape; std::atomic<float>* rate; std::atomic<float>* mode; std::atomic<float>* division; std::atomic<float>* key; };
    struct RandomParams { std::atomic<float>* rate; std::atomic<float>* smooth; std::atomic<float>* key; };
    struct AdsrParams { std::atomic<float>* delay; std::atomic<float>* attack; std::atomic<float>* decay;
                        std::atomic<float>* sustain; std::atomic<float>* release; };
    struct FxParams
    {
        std::atomic<float>* driveMix; std::atomic<float>* driveAmount;
        std::atomic<float>* chorusMix; std::atomic<float>* chorusRate; std::atomic<float>* chorusDepth; std::atomic<float>* chorusType; std::atomic<float>* chorusFeedback;
        std::atomic<float>* delayMix; std::atomic<float>* delayTime; std::atomic<float>* delaySync; std::atomic<float>* delayFeedback; std::atomic<float>* delayTone; std::atomic<float>* delayMode;
        std::atomic<float>* reverbMix; std::atomic<float>* reverbSize; std::atomic<float>* reverbDamping;
    };
    struct VoiceParams { std::atomic<float>* mode; std::atomic<float>* glide; std::atomic<float>* velAmp; std::atomic<float>* velCutoff; };
    struct MpeParams { std::atomic<float>* bend; std::atomic<float>* pressure; std::atomic<float>* slide;
                       std::atomic<float>* morph; std::atomic<float>* lock; std::atomic<float>* mode; };

    ModulatedParam makeModulated (const juce::String& paramId) const;
    void cacheParameters();

    std::array<OscParams, ancient::numOscs> oscParams {};
    std::array<LfoParams, ancient::numLfos> lfoParams {};
    std::array<RandomParams, ancient::numRandoms> randomParams {};
    std::array<AdsrParams, ancient::numAdsrs> adsrParams {};
    std::array<std::atomic<float>*, ancient::numMacros> macroParams {};
    ModulatedParam ampAttack, ampDecay, ampSustain, ampRelease, masterParam;
    FxParams fxParams {};
    MpeParams mpeParams {};
    VoiceParams voiceParams {};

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
        int standardRange = 2;      // the same RPN, for an ordinary channel, where the default is 2
        float modWheel = 0.0f;      // CC1, 0..1
        bool sustain = false;       // CC64, the sustain pedal
        int rpnMsb = 127, rpnLsb = 127;  // 127/127 means no RPN selected
    };

    ancient::SynthSettings readSettings (const std::array<float, ancient::numSources>& values) const;
    float modded (const ModulatedParam& p, const std::array<float, ancient::numSources>& values) const;
    void updateLfo (int numSamples);
    void updateRandoms (int numSamples);
    void updateAdsrs (int numSamples);
    void handleMidi (const juce::MidiMessage& message);
    void handleController (int channel, int controller, int value);
    void noteOn (int note, float velocity, int channel);
    ancient::SynthVoice* takeVoice (int note, int channel);

    // Mono and Legato: the notes held on ordinary channels, in the order they were played. The sounding note is the
    // last one; letting it go returns to the one before. MPE channels always stay polyphonic.
    struct HeldNote { int note; float velocity; int channel; };
    enum class VoiceMode { poly, mono, legato };
    VoiceMode voiceMode() const noexcept;
    void monoNoteOn (int note, float velocity, int channel);
    void monoNoteOff (int note, int channel);
    std::array<HeldNote, 32> heldNotes {};
    int numHeldNotes = 0;
    int monoVoice = -1;                                 // the voice playing the mono line, if any
    std::array<HeldNote, 32> pedalReleased {};          // notes let go while the pedal was down, waiting for it to lift
    int numPedalReleased = 0;
    bool sustainDown (int channel) const noexcept;
    void releaseSustained();
    std::array<bool, ancient::numVoices> sustained {};  // notes released while the pedal is down, waiting for it to lift
    void noteOff (int note, int channel);

    void renderVoices (juce::AudioBuffer<float>& buffer, int start, int numSamples);

    // The effects, run on the output after the master gain: the chorus, the delay, then the reverb.
    // The drive is not one of them: it runs before the master gain, inside renderVoices.
    void applyEffects (juce::AudioBuffer<float>& buffer);
    float delayTimeNow() const;
    ancient::Drive driveFx;
    ancient::OutputLimiter limiter;
    ancient::StereoChorus chorusFx;
    ancient::StereoDelay delayFx;
    ancient::StereoReverb reverbFx;
    bool delayRunning = false, reverbRunning = false;  // whether each effect has audio in it, so it can be emptied when switched off

    bool mpeActive() const noexcept { return lowerMembers() > 0 || upperMembers() > 0; }
    bool isMpeMember (int channel) const noexcept;
    bool isStandardChannel (int channel) const noexcept;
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
        float lock = 0.0f;  // Pitch Lock, 0..1
    } mpeDepth;
    bool mpeForced = false;    // mpe_mode is On
    std::array<float, ancient::numOscs> blockPosition {};  // Position from the knob and LFO, this block

    double sampleRate = 44100.0;
    void readHost();

    std::array<double, ancient::numLfos> lfoPhase {};
    std::array<double, ancient::numLfos> lfoStep {};   // how far each LFO moves in one step, as a fraction of its cycle
    std::array<ancient::Wave, ancient::numLfos> lfoShape {};
    std::array<bool, ancient::numLfos> lfoPerNote {};  // set to Per note: every voice has its own

    // Random sources: the phase of each pick, the value it is heading to, and the value now.
    std::array<ancient::RandomWalk, ancient::numRandoms> randomWalk {};
    std::array<ancient::RandomShape, ancient::numRandoms> randomShape {};
    std::array<bool, ancient::numRandoms> randomPerNote {};   // set to Per note: every voice has its own
    juce::Random random;

    // ADSR sources: the stage each is in (0 idle, 1 attack, 2 decay, 3 sustain, 4 release, 5 delay),
    // its level, 0..1, and the seconds spent in the delay so far.
    std::array<int, ancient::numAdsrs> adsrStage {};
    std::array<float, ancient::numAdsrs> adsrLevel {};
    std::array<float, ancient::numAdsrs> adsrElapsed {};
    std::array<std::atomic<bool>, ancient::numAdsrs> adsrGate {};
    double hostBpm = 120.0;      // the host's tempo, or 120 without one
    double hostPpq = 0.0;        // the host's position in quarter notes
    bool hostHasPpq = false;     // true when the host reports a position
    std::array<float, ancient::numSources> sourceValue {};   // each source's value now. The ADSRs show the newest note's; each voice uses its own.

    // Modulation moves in steps of this many samples, so it stays smooth and doesn't depend on the host's buffer size.
    static constexpr int modStepSamples = 32;
    int samplesIntoBlock = 0;     // samples of this block already rendered, for the tempo-synced LFOs
    float masterPrevious = 0.5f;  // the master gain at the end of the last step, to ramp from

    float modulatedNorm (const ModulatedParam& p, const std::array<float, ancient::numSources>& values) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AncientSynthProcessor)
};
