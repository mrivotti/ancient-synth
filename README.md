# Ancient Synth

A polyphonic synth plugin (VST3, AU and standalone) built with JUCE. It has three waves per voice, each with its own unison, detune, pitch, level and filter, plus a shared ADSR, an LFO you can drag onto any knob, and a preset list. The look matches [ancient-fx](../ancient-fx): an old, glitching CRT terminal.

## Sound engine

Each voice has three waves. Every wave has:

- **Waveform:** Saw, Square, Sine or Triangle. Saw and square use PolyBLEP anti-aliasing.
- **Unison:** 1 to 7 oscillators, panned across the stereo field. Low notes stay centred so bass keeps its weight in mono.
- **Detune:** 0 to 100 cents, spread evenly across the unison stack.
- **Pitch:** -24 to +24 semitones.
- **Level.**
- **Filter:** Off, Low Pass, High Pass or Band Pass (topology-preserving state variable filter), with cutoff (20 Hz to 20 kHz) and resonance.

The three waves are filtered separately, summed, and shaped by a shared amplitude ADSR. Eight-voice polyphony with voice stealing.

## Modulation

The **LFO** column on the right has one LFO with a rate (0.05 to 20 Hz) and a shape (Sine, Triangle, Saw or Square).

- **Assign:** drag the LFO tile onto any knob. The knob outlines while you hover, and gets a 50% amount on drop.
- **Amount:** the ASSIGNED list shows every assigned knob with a bipolar slider from -100% to +100%. Negative values invert the sweep. The `x` button removes an assignment.
- **Non-destructive:** the LFO is added when the synth reads its settings. A knob's stored value never changes, so removing an assignment returns the knob to where you left it.

Knobs that can be modulated are the voices, detune, pitch, level, cutoff and resonance of each wave, plus the ADSR and master. The LFO rate and the wave and filter dropdowns can't be modulated.

## Envelope and graphs

- **Wave graph:** one period of each wave as it will sound, with the unison stack, detune and level applied.
- **Filter graph:** the filter's frequency response, on a log scale, with the cutoff marked.
- **Envelope graph:** the ADSR shape. Segment widths use the square root of their times so short attacks and releases stay visible.

## Presets

The dropdown at the top lists 37 presets, grouped by category and labelled with the category as a prefix (for example `Bass: Deep Bass (Long)`):

- **Default:** the starting patch.
- **Bass:** Deep Bass (Long), Sub Bass, Reese Bass, Acid Bass, Rubber Bass, Growl Bass, Hollow Sub, Pluck Bass.
- **Pad:** Warm Pad, Air Pad, Dark Pad, Glass Pad, String Ensemble.
- **Lead:** Saw Lead, Supersaw Lead, Screamer, Legato Swell, Laser Lead, Wobble Lead, Air Lead, Flute Lead, Sync Lead.
- **Pluck:** Pluck, Bright Pluck, Kalimba, Marimba, Acid Pluck, Sitar Buzz, Hollow Stab, Harp Pluck, Pizzicato.
- **Other:** Glass Bell, Organ, Brass Stab, Riser FX, Sci-fi Drone, Chiptune.

Presets set knob positions and the envelope, but they leave LFO assignments alone.

## Build (macOS)

Requirements: CMake 3.22+ and the Xcode command line tools. JUCE 9.0.5 is fetched from GitHub on the first build, so you need network access then.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Outputs are in `build/AncientSynth_artefacts/Release/`:

- `VST3/Ancient Synth.vst3`
- `AU/Ancient Synth.component`
- `Standalone/Ancient Synth.app`

To install, copy the VST3 bundle to `~/Library/Audio/Plug-Ins/VST3/` and the AU bundle to `~/Library/Audio/Plug-Ins/Components/`, then rescan plugins in your DAW.

## Layout

| File | Purpose |
| --- | --- |
| `CMakeLists.txt` | Build setup. Fetches JUCE 9.0.5 and defines the three plugin formats. |
| `Source/Parameters.h` | Parameter IDs, enums, the parameter layout and the LFO modulation targets |
| `Source/SynthVoice.h` | Oscillators, unison, PolyBLEP, the filter and the voice DSP |
| `Source/PluginProcessor.*` | MIDI handling, voice allocation, the LFO, modulation and state save/load |
| `Source/PluginEditor.*` | The window: wave columns, LFO column, envelope and master knobs, preset dropdown |
| `Source/Graphs.h` | The wave, filter and envelope graphs |
| `Source/Presets.h` | The preset table |
| `Source/Theme.h` | Colours, fonts, the look and feel, and the title and scanline overlay |

## Notes

- **Placeholder identifiers:** the plugin code (`Ansy` / `Asyn`) and bundle ID (`com.ancientsynth.ancientsynth`) are placeholders. Change them in `CMakeLists.txt` before you distribute the plugin.
- **Automation:** every modulation amount is a parameter, so a DAW's generic device view lists them as well as the knobs.
- **LFO timing:** the LFO updates once per audio block, roughly every 10 ms at typical buffer sizes. Very fast LFO rates can sound slightly stepped.
- **Filter smoothing:** cutoff and resonance are not smoothed per sample, so fast automation can zipper.
