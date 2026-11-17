# Ancient Synth: professional review

Static review of the whole codebase, including uncommitted work (`Effects.h`, the new FX and ADSR changes). Read: DSP, parameter layout, processor, wavetables, effects and all 60 presets. `PluginEditor.*` was only skimmed (via grep). Not built, run or listened to, and pluginval was not run, so sound-quality points are inferred from the code.

## Verdict

The architecture is more thoughtful than most hobby synths. Four things hold it back from a release-grade product:
- the modulation engine is global, not per-voice
- the audio thread allocates memory
- several click and artifact sources remain
- standard MIDI handling is missing

All are fixable without a rewrite.

## What's strong

- **Wavetables:** procedurally generated through an FFT, 9 band-limit mip levels, no sample files, no aliasing on high notes.
- **Oscillators and filter:** PolyBLEP saw and square, stable TPT state-variable filter.
- **Unison:** 1/sqrt(n) power normalisation, bass kept centred in mono.
- **MPE:** zones, per-channel RPN bend range, ramped bend smoothing, Pitch Lock. A real differentiator.
- **Craft details:** sample-accurate MIDI, `ScopedNoDenormals`, per-chunk level ramps, LFO 1 keeping its original parameter IDs for compatibility.
- **Modulation:** non-destructive, with live knob display.

## P0: correctness and real-time safety

1. **Modulation isn't per-voice.** `updateAdsrs` (`PluginProcessor.cpp:368`) runs one ADSR per source, gated by "any voice held". Overlapping or legato notes never retrigger it, and chords share a single filter envelope. 26 of 60 presets use ADSR to cutoff or resonance as their filter envelope, and the pluck, bass and acid presets depend on it. Moving envelopes (and ideally LFOs with key-sync) into `SynthVoice` is the single most valuable change.
2. **The audio thread allocates.** `modded()`, `modulatedNorm()` and `readSettings()` (`PluginProcessor.cpp:635-700`) build `juce::String` IDs (`modId(...)`, `oscId(...)`) and do hash lookups for every parameter and each of the 9 sources, every block. That is several hundred heap allocations per block, plus more in `applyEffects`. Cache `std::atomic<float>*` pointers in the constructor, in arrays indexed by `[source][target]`.
3. **Voice-steal and retrigger clicks.** `AmpEnvelope::noteOn` hard-sets `level = 0` (`SynthVoice.h:49`) and filters are reset, so stealing or retriggering a sounding voice clicks. Likely audible on the pad presets (2-3 s releases against 8 voices). Start from the current level, or fade the stolen voice over about 5 ms. Raising the voice count to 16 would also help.
4. **No output protection.** Resonance reaches Q=12 (about +21 dB), there is no gain compensation, and the master stage has no limiter. A 7-voice unison stack through a resonant filter can overshoot 0 dBFS. Add a soft clipper or limiter at the end, and ideally filter gain compensation.
5. **`getTailLengthSeconds()` returns 0** (`PluginProcessor.h:28`) although delay and reverb exist. Hosts will cut tails on stop or bounce. Report a tail from reverb, delay and amp release.
6. **Preset load is non-atomic.** `applyPreset` makes about 350 `setValueNotifyingHost` calls (most zero the 279 mod amounts) with no change gestures. A load mid-playback is audible half-applied, and hosts may record automation. Build the new state and swap at a block boundary, or at least skip writing values already at 0.
7. **The 279 mod-amount parameters are exposed to the host** (`Parameters.h:213`). They are "hidden" only in the UI. Mark them non-automatable, or move them into the ValueTree state.

## P1: sound quality

- **Block-rate modulation.** LFOs, Random and ADSR sources are sampled once per block (`PluginProcessor.cpp:285-449`), and settings are snapshotted once per block. Results: zipper noise on cutoff, pitch, detune and resonance; a 1 ms ADSR attack that lasts a whole block; output that varies with host buffer size, so an offline bounce differs from live; "Vibrato Lead" is a stepped pitch change at about 94 Hz with a ±0.7 semitone depth, wider than a typical vibrato. Interpolate per sample for pitch, cutoff and level, or sub-block at 16-32 samples.
- **Filter:** coefficients are computed once per chunk (`SynthVoice.h:443`) with no smoothing. It is 12 dB/oct only, with no key tracking, drive, 24 dB mode or self-oscillation. Cutoff modulation is applied in skewed normalised units, not octaves, so an amount behaves differently at different base cutoffs.
- **Wavetable reads** use linear interpolation on 1024 samples, and the mip level switches without a crossfade. Move to 2048 samples with cubic interpolation. Frames are peak-normalised, so loudness changes along Position (thin pulses and Ghost frames are much quieter than their peak suggests). Normalise by RMS instead.
- **Triangle isn't band-limited.** A BLAMP correction or a table is cheap.
- **Envelopes are linear** in decay and release. Exponential or curved shapes sound more natural.
- **Drive** runs after master gain (`processBlock:222`), so the Master knob changes the distortion character, and it has no oversampling, so `tanh` at 10x gain will alias. Run it before master with 2-4x oversampling.
- **Delay:** time changes jump without smoothing; gating on mix > 0 leaves stale buffer content when re-enabled; no tempo sync although the LFOs have it ("Dotted Eighth" is a hard-coded 375 ms, correct only at 120 BPM).
- **Reverb** is `juce::Reverb` (Freeverb): metallic, no pre-delay, no modulation. An FDN or Dattorro design is the usual upgrade.
- **Performance:** `std::pow` is evaluated per sample per oscillator (`SynthVoice.h:479`); compute the bend multiplier once per voice per chunk. A voice at sustain 0 also keeps rendering silence until note-off.

## P1: MIDI and playability

Without MPE, pitch bend, sustain pedal (CC64), mod wheel (CC1) and channel aftertouch are all ignored (`PluginProcessor.cpp:530-584`). A keyboard player will hit this first. Also missing:
- mono, legato and glide (the "Slide Bass" comment describes it as mono-style, but no mode exists)
- velocity as a modulation source, and velocity to cutoff
- key tracking
- resetting MPE channel pressure/slide state on new notes

## Presets (60: Bass 9, Pad 15, Lead 15, Pluck 11, Other 9, Default 1)

**Good**
- Names and categories are consistent.
- The effects table matches the preset list exactly (60/60).
- Many presets are idiomatic (Reese, Acid, Warm Pad, Kalimba).
- Per-preset MPE depth tuning shows care.

**Issues**
- **Non-deterministic FX:** presets with `-1` for chorus or drive (e.g. Saw Lead's chorus, Pluck Bass's chorus, Default itself) inherit whatever was loaded before, so the same preset sounds different depending on history. Use explicit 0, or a global "Keep FX" switch.
- **The effects table is a parallel list keyed by name string** (`Effects.h:226`), and the lookup allocates strings. Fold the FX fields into `Preset`.
- **Comments don't match the data:**
  - Flute Lead says "breathy sine", but osc1 is the Organ wavetable.
  - Hollow Stab says "two detuned squares", but osc1 is a Pulse wavetable.
  - Sync Lead has no oscillator sync behind it.
  - Slide Bass is described as mono, but no mono mode exists.
- **Partial modulation:** Wobble Lead's LFO only hits osc1's filter, while osc2 has its own unmodulated filter. Several presets share this pattern.
- **Dead oscillators:** about a third of presets leave oscillators at level 0 (Sub Bass has two), which wastes layering potential.
- **Loudness is hand-tuned.** Master ranges from 0.2 to 0.7 with no measurement. Render each preset offline and normalise to a target LUFS and peak.
- **Near-duplicates:** the strings (Ribbon, Tremolo, Ensemble) and plucks (Pluck, Bright, Pizzicato, Bend) are close. "Other" is a catch-all.
- **Missing categories:** Keys, Arp/Seq, FX/Atmospheres, Brass, 808/FM-style bass, Drone.
- The README preset list is stale (it names 5 pads; there are 15).

## P2: feature roadmap

1. Per-voice mod matrix with velocity, key, mod wheel and aftertouch as sources.
2. Mono, legato and portamento modes; optional oscillator sync, FM and ring mod.
3. A noise oscillator.
4. A 24 dB or ladder filter option with drive.
5. Ping-pong tempo-synced delay.
6. User preset save/load (presets are compiled in, and only the current index is saved). Store the preset name instead of the index, plus a state-version field.
7. Macro knobs.
8. An arpeggiator.
9. MIDI learn.
10. A resizable UI.

## P3: engineering and release

- **No tests or CI.** `Wavetables.h` is explicitly JUCE-free "so it can be tested on its own", but nothing tests it. Start with:
  - unit tests for the mip-level aliasing floor
  - a preset sanity test that renders every preset and checks NaN, DC, peak and loudness range
  - pluginval at strictness 5+
  - GitHub Actions builds for macOS and Windows
- `PluginEditor.h` is 1,737 lines of inline classes. Split it for compile time, and consolidate the per-`Knob` timers into one UI timer.
- `settings.json` (Claude permissions) is tracked in the repo and shouldn't be.
- Add a license, versioning and a changelog. Plan code signing and notarisation for macOS.

## Suggested order

1. Cache parameter pointers (removes the RT allocations).
2. Declick voice steal and add a master limiter.
3. Report the tail length.
4. Move envelopes into the voice.
5. Add standard MIDI (bend, sustain, mod wheel).
6. Smooth the modulation.
7. Make preset FX deterministic and normalise loudness.
8. Add tests and CI.
