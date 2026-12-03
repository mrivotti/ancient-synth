# Ancient Synth

**Ancient plugins:** [Ancient Synth](https://github.com/mrivotti/ancient-synth) · [Ancient FX](https://github.com/mrivotti/ancient-fx) · [Ancient Glitch](https://github.com/mrivotti/ancient-glitch)

Improvements and new presets are more than welcome: open an issue or a pull request.

A polyphonic synth plugin (VST3, AU and standalone) built with JUCE. It has three waves per voice, each with its own unison, detune, pitch and level, six built-in wavetables with a Position knob to morph through them, three shared filters that the waves are routed to, plus a shared volume ADSR, thirteen modulation sources (three LFOs, three Random, three ADSR and four macros) that you can drag onto the sound's knobs, MPE support, four effects and a preset browser. The default look is an old, glitching CRT terminal, with five other skins.

![The Ancient Synth window](docs/screenshot.png)

## Download and install

Ready-built VST3 plugins for macOS (11 or later, Apple Silicon or Intel), Windows and Linux are on the [releases page](https://github.com/mrivotti/ancient-synth/releases) and at [audio.ancientbug.com](https://audio.ancientbug.com). The AU plugin and the standalone app are not in the downloads: [build them from source](#build).

1. Unzip the download. `Ancient Synth.vst3` is the plugin.
2. Move it to your VST3 folder: `~/Library/Audio/Plug-Ins/VST3/` on macOS, `C:\Program Files\Common Files\VST3\` on Windows, `~/.vst3/` on Linux.
3. macOS only: the builds are not notarized, so macOS may say it can't verify the plugin. Allow it under System Settings, Privacy & Security, or run `xattr -dr com.apple.quarantine "$HOME/Library/Audio/Plug-Ins/VST3/Ancient Synth.vst3"`.
4. Rescan plugins in your DAW.

## Sound engine

Each voice has three waves. Every wave has:

- **Waveform:** Saw, Square, Sine, Triangle, Wavetable or Noise. Saw and square use PolyBLEP anti-aliasing, and the triangle uses its PolyBLAMP counterpart for its corners. Wavetable plays a table instead, as described below.
- **Unison:** 1 to 7 oscillators, panned across the stereo field. Low notes stay centred so bass keeps its weight in mono.
- **Detune:** 0 to 100 cents, spread evenly across the unison stack.
- **Pitch:** -24 to +24 semitones.
- **Level.**
- **Route:** which filter the wave feeds: Filter 1, 2 or 3.

**Noise.** Press NOISE on a wave to make it a noise source. Its Position knob becomes the colour: white at 0, pink in the middle, brown (dark and rumbly) at 1, all at the same loudness. Noise has no pitch, so Voices, Detune and Pitch are dimmed, but the filters still work, and Key tracking makes a filtered noise follow the notes. The left and right channels are different noise, so it is naturally wide. Every note has its own noise, and a render repeats exactly. Breath Flute, Ocean Wash, Wind Howl and Closed Hat use it.

**FM and Ring.** Each wave has a **Mod from** dropdown and two knobs, **FM** and **Ring**. Pick another wave as the source, then turn a knob. The source runs one voice at its own Pitch and shape, and it works even with its Level at 0, so it can be left silent. Its Pitch sets the ratio (+12 is a ratio of 2, +19 of 3, +17 an inharmonic 2.7). Both knobs can be modulated.

- **FM** bends the wave's phase at audio rate, which adds sidebands (new harmonics). An envelope that fades it on every note gives bells, tines and bass bites. FM Bass, FM Bell and Tine Keys use it. It doesn't oversample: at full depth it stays clean to about C6, and above that the highest sidebands start to alias.
- **Ring** multiplies the wave by the source, mixed with the plain wave. At full Ring the original frequencies are gone and only the sum and the difference remain, which gives metallic, inharmonic sounds. Ring works on noise too (ringed noise is a metallic, pitched hiss). Clang Bell and Metal Lead use it.

A wave can't take FM or Ring from itself, and the source is not itself modulated.

**Wavetables.** Set a wave's Waveform to Wavetable, then pick a **Table** and turn its **Position** knob. There are six tables, each 32 frames of one cycle (2048 samples, read with cubic interpolation). Every frame is scaled to the same loudness, so turning Position doesn't swing the volume:

- **Morph:** sine, then triangle, saw and square.
- **Vowel:** the vowels A, E, I, O and U, with the formants gliding between them.
- **Pulse:** a pulse wave, from a square down to a thin spike.
- **Organ:** drawbar mixes, from a flute stop to a reed.
- **Fold:** a sine pushed through a wavefolder, harsher as Position rises.
- **Ghost:** random-phase harmonics with a formant that sweeps up the spectrum. Grainy and breathy.

Position moves through the frames, so the timbre morphs as you turn the knob. Each frame is stored at several band limits, and a note plays the one below Nyquist for its pitch, so high notes don't alias. The tables are generated when the plugin loads, so the plugin ships no sample files.

The **filters** form their own row under the waves. There are three, each with a type (Off, Low Pass, High Pass or Band Pass; a topology-preserving state variable filter), a cutoff (20 Hz to 20 kHz) and a resonance. Waves routed to the same filter are summed and filtered together, so all three waves can share one filter, or each can have its own. A filter set to Off passes its waves straight through. The filtered output is shaped by a shared amplitude ADSR. Sixteen-voice polyphony with voice stealing.

Each filter also has:

- **Slope:** 12 dB or 24 dB per octave. 24 dB is two filters in a row at the same cutoff, the first gentle and the second taking the resonance, so the peak is the same and the slope is twice as steep.
- **Resonance level:** above a resonance of about 0.48 (Q 6) the filter's output is scaled back, by 3 dB at the top, so a high resonance still rings but doesn't jump out or push the output limiter.
- **Key:** key tracking. At 1 the cutoff moves an octave for every octave you play, from middle C, so a note's brightness stays the same across the keyboard; at 0 the cutoff stays where it is.
- **Drive:** saturates the signal on its way into the filter, with an anti-aliased clipper, and keeps the level close to constant. It adds warmth at low settings and grit at high ones.

All three default to off (12 dB, 0, 0), so existing patches sound the same. Acid Bass uses 24 dB, Reese Bass uses Drive, and Pluck, Saw Lead and Brass Stab use Key tracking.

## Modulation

The **modulation** column on the right has thirteen sources in four groups, each with its own tabs: LFO 1 to 3, RND 1 to 3, ADSR 1 to 3 and Macro 1 to 4. Each group shows one panel at a time. Each LFO has a shape (Sine, Triangle, Saw or Square) and a rate, set by its **Mode**:

- **Hz:** the rate in cycles per second, 0.05 to 20 Hz. This is the default.
- **Seconds:** the length of one cycle, 0.05 to 20 seconds.
- **Tempo:** a fixed number of beats per cycle, chosen from 4 bars down to 1/32. The LFO follows the host's position, so it stays in time with the song. Without a host, as in the standalone app, it runs at 120 BPM.

The three start at different rates and shapes.

- **Phase:** Free (the default) runs one LFO for every note, wherever it happens to be. Per note gives every note its own LFO, which starts at the beginning of its cycle when the note starts, so each note gets the same vibrato, tremolo or wobble from the start. Per note counts the cycle from the note, even in Tempo mode. The tile shows the newest note's LFO. Vibrato Lead, Tremolo Strings, Fold Shriek and Riser FX use it.

- **Assign:** drag a source's tile onto a knob. The knob outlines while you hover, and gets a 50% amount on drop.
- **Amount:** each source's ASSIGNED list shows the knobs it's on, with a bipolar slider from -100% to +100%. Negative values invert the sweep. The `x` button removes an assignment.
- **Stacking:** a knob can have more than one source. Their contributions add up, and the total is clamped to the knob's range.
- **Live position:** every knob moves to show where it's actually playing, including the modulation. Drag a knob to set its stored value.
- **Random:** picks a new value from -1 to 1 at its RATE. SMOOTH glides toward each value; at 0 the value steps. **Phase:** Free (the default) shares one Random between all notes. Per note gives every note its own, starting from a value of its own, so the notes of a chord drift apart instead of moving together.
- **ADSR:** a shape that runs while a note is held, or while you hold its HOLD button. Every note has its own copy, so overlapping and legato notes each start their envelope from the beginning, and chords don't share one. The tile shows the newest note's. It waits through DELAY, rises through ATTACK, falls to SUSTAIN over DECAY, and releases when you let go. Each trigger starts the delay again. Its output runs from 0 to 1, so an amount on it moves a knob by up to that much, in the direction of the amount.
- **Macros:** four knobs, 0 to 1, that you turn yourself, each moving every knob it is assigned to. They can be automated and learned to a MIDI controller. Loading a factory preset sets them to 0.
- **Non-destructive:** the sources are added when the synth reads its settings. A knob's stored value never changes, so removing an assignment returns the knob to where you left it.

Knobs that can be modulated are the voices, detune, pitch, level and Position of each wave, the cutoff and resonance of each filter, the volume ADSR and master, and the MPE knobs. The sources' own rates, shapes and times, and the dropdowns, can't be modulated.

## MIDI learn

Right-click a knob and choose **MIDI learn**, then move a control on your keyboard or controller: that CC now moves the knob. One CC moves one knob. Right-click again to forget it. The CCs the synth uses itself (bank select, mod wheel, data entry, sustain pedal, RPN and the channel mode messages) can't be learned. The map is saved with the project, not in presets.

## MPE

The synth accepts MPE (MIDI Polyphonic Expression) controllers such as ROLI Seaboard or LinnStrument. Each note gets its own MIDI channel, so every note can bend, press and slide independently:

- **Zones:** the **MPE** mode box at the bottom right starts on **Auto**: the synth turns MPE on when the controller sends an MPE Configuration Message (RPN 6) on channel 1 (lower zone) or channel 16 (upper zone). Member channels are then used per note; channel 1 or 16 still plays normal notes. For a controller that doesn't send that message, set the box to **On**, which treats channels 2 to 16 as member channels.
- **Pitch bend:** per note, using the bend range the controller sets with RPN 0 (48 semitones by default).
- **Pitch Lock:** a dead zone around the centre of the bend, up to half a semitone at full, for MPE notes. Bend inside the zone is ignored, so a note played slightly off sounds in tune. Past the zone the pitch follows the bend, minus the zone, so it doesn't jump. Every preset sets it to suit its sound: firm for fixed-pitch instruments (Electric Piano, Marimba, Organ, Sub Bass, Glass Bell: 0.6 to 0.7), moderate for most basses, pads and plucks (0.4 to 0.6), light for expressive solo leads and brass (0.1 to 0.3), and none for effects that need free pitch (Riser FX, Laser Zap, Falling Sweep) and the Default patch. Loading a preset sets it, and you can change it with the knob in the MPE panel.
- **Pressure:** channel pressure opens the filter cutoff by up to two octaves.
- **Slide:** CC74 moves the filter cutoff by up to an octave, up or down, and the resonance by up to half its range. Slide is the vertical axis on the MPE display.
- **Morph:** pressure moves the Position of every wavetable wave up toward the end of its table, by up to the Morph depth. Off by default.

Five knobs in the MPE panel set how far each input reaches: **Bend**, **Press**, **Slide** and **Morph**, plus **Pitch Lock**, which is described below. Each runs from 0 (off) to 1 (full). They are saved with the project and can be automated. A preset sets them too.

Pressure and slide only affect filters that are on, and morph only affects wavetable waves.

## Voice modes, glide and velocity

The **VOICE** panel in the bottom row sets how notes are played:

- **Mode:** **Poly** gives every note its own voice (16 in all). **Mono** plays one note at a time, the last one you pressed, and starts its envelopes again for every note. If you let go of it while others are held, it returns to the one before. **Legato** is Mono, but a note played while another is held carries on from it without starting the envelopes again, which is what makes a smooth, connected line. MPE channels always stay polyphonic. The sustain pedal holds the line.
- **Glide:** how long a note takes to slide from the previous note's pitch to its own, up to 2 seconds. It applies in Mono and Legato; Poly ignores it.
- **V>Vol:** how far velocity sets the volume. At 1 (the default) the volume follows velocity, as it always has; at 0 every note is equally loud.
- **V>Cut:** how far velocity moves the filters' cutoffs, up to two octaves up for hard playing and down for soft. At 0 (the default) it does nothing.

Acid Bass, Slide Bass and Legato Swell use Legato with a short glide. Every preset sets all four controls, so a preset sounds the same whatever was loaded before it.

## Standard MIDI

A keyboard without MPE works too, on any channel that isn't an MPE member channel:

- **Pitch wheel:** bends every note on its channel by 2 semitones, or by the range the controller sets with RPN 0. The Bend depth knob doesn't scale it.
- **Sustain pedal (CC64):** notes released while it is down keep sounding until it lifts. In an MPE zone, the pedal on the zone's master channel holds all of its notes.
- **Mod wheel (CC1):** drives the same input as MPE Slide, so it moves the filter cutoff up by up to an octave and the resonance, scaled by the Slide depth knob.
- **Channel aftertouch:** drives the same input as MPE Pressure, so it opens the cutoff and, with Morph on, moves the wavetable Position, scaled by the Press and Morph depth knobs.
- **Reset all controllers (CC121)** centres the wheel and lifts the pedal.

The strip above the keys at the bottom shows them live: PITCH (centred), MOD, AFTER and a SUS light for the pedal. They follow a keyboard on an ordinary channel; MPE notes show as fingers on the display below.

## Envelope and graphs

- **Wave graph:** one period of each wave as it will sound, with the unison stack, detune and level applied. A wavetable shows the frame at its Position.
- **Filter graph:** the filter's frequency response, on a log scale, with the cutoff marked.
- **Envelope graph:** the ADSR shape. The attack rises in a straight line; the decay and the release fall exponentially, so each time is how long the fall takes to cover 40 dB (down to 1%). Segment widths use the square root of their times so short attacks and releases stay visible.

## Presets

The preset browser down the left of the window lists every preset, grouped by type in a tree (see below). Every preset can be played with an MPE controller; without one, it plays normally. There are 83 factory presets:

- **Default:** the starting patch.
- **Bass** (low end: subs, saw and square basses, acid and dub lines, mono and legato basses): Deep Bass (Long), Sub Bass, Reese Bass, Acid Bass, Rubber Bass, Growl Bass, Hollow Sub, Pluck Bass, Slide Bass, 808 Sub, Mono Saw Bass, Dub Wobble, FM Bass.
- **Pad** (long, slow sounds: strings, glass, air, drones that evolve): Warm Pad, Air Pad, Dark Pad, Glass Pad, String Ensemble, Breathing Pad, Glass Drone, Ribbon Strings, Tempo Wobble Pad, Tremolo Strings, Slow Air, Velvet Morph, Moon Vowel, Glass Tide, Ghost Choir.
- **Lead** (solo voices: saws, supersaws, wobbles, vocal and flute tones): Saw Lead, Supersaw Lead, Screamer, Legato Swell, Laser Lead, Wobble Lead, Air Lead, Flute Lead, Sync Lead, Expressive Lead, Vox Lead, Vibrato Lead, Pressure Wah, Sweep Lead, Fold Shriek, Breath Flute, Metal Lead.
- **Pluck** (short, decaying notes: plucks, mallets, arpeggio sounds): Pluck, Bright Pluck, Kalimba, Marimba, Acid Pluck, Sitar Buzz, Hollow Stab, Harp Pluck, Pizzicato, Bend Pluck, Soft Keys, Trance Pluck, Arp Bell, FM Bell, Clang Bell.
- **Keys** (keyboards: electric pianos, clav, vibes, organs): Organ, Candle Organ, Electric Piano, Clav, Vibes, Wurli Keys, Tine Keys.
- **Brass** (brass stabs, sections and a solo lead): Brass Stab, Brass Section, Brass Lead.
- **FX** (risers, sweeps, zaps and drones for transitions and scenes): Riser FX, Sci-fi Drone, Deep Space, Laser Zap, Falling Sweep, Ocean Wash, Wind Howl.
- **Other** (the rest): Glass Bell, Chiptune, Vowel Storm, Pulse Meltdown, Closed Hat.

A preset sets everything: the waves, filters (type, slope, key tracking and drive), envelope, modulation assignments, MPE depths, voice mode, glide and velocity response, and all four effects (Off for the ones it doesn't use). Switching presets therefore never leaves anything behind from the last one. Wavetable presets use one of the six tables; presets that use an LFO, Random or ADSR source set it and clear the old assignments.

### The preset browser and saved presets

The browser runs down the left of the window, beside both the synth and the effects pages:

- **Tree:** the presets are grouped by type (Default, Bass, Pad, Lead, Pluck, Keys, Brass, FX, Other, then any type you make yourself). Click a type to open or close it; the number beside it is how many presets it holds. Click a preset to load it. The up and down arrow keys move through the tree, loading as they go.
- **Search:** type in the box to narrow the tree to the presets that match. Every word must match somewhere in the preset's name or type, so `brass lead` finds Brass Lead and `bass user` finds your saved bass sounds. The word `user` matches saved presets and `factory` matches the built-in ones. Escape clears the search. While searching, every type with a match is open.
- **< and >:** load the previous or next preset in the list as shown, going down through the types and wrapping at the ends; with a search, only through the matches. The left and right arrow keys do the same. The name of the loaded preset is shown above them and at the top of the window.
- **SAVE:** saves the sound as it is now. Give it a name and choose its type (Bass, Pad, and so on); it then appears in that type, in amber with a USER tag, after the factory presets. Saving under a name you already used asks before replacing it.
- **DELETE:** deletes the loaded saved preset, after asking. **FOLDER** opens the folder the presets are kept in.
- **Right-click** a preset for a menu: *Load*; for a saved preset also *Overwrite with the current sound*, *Rename*, *Delete* and *Show the file*; for a factory preset, *Save a copy as a new preset*.

Saved presets are ordinary files, one per preset, named `<name>.ancientpreset` and kept in `~/Library/Application Support/Ancient Synth/Presets` on macOS (`%APPDATA%\Ancient Synth\Presets` on Windows, `~/.config/Ancient Synth/Presets` on Linux). They are plain XML, so you can copy them between computers, back them up, or share them: drop a file into the folder and it shows up the next time the editor opens. A preset file holds every parameter of the sound except the MPE mode, which belongs to your controller and not to a sound; a file that doesn't mention a parameter leaves it at its default, so a preset saved by an older version still loads and always sounds the same, whatever was loaded before. Loading goes through the same fade-out, set, fade-in as the factory presets, so it doesn't click. The factory presets are the host's programs; saved presets are loaded from the browser. A session remembers which saved preset was loaded.

### Loading and automation

Loading a preset (or a saved state) fades the output out over a few milliseconds, sets every parameter while it is silent, and fades back in, so the audio never plays half of the old sound with half of the new. A preset only changes the parameters whose values differ, so the host isn't sent a change for values that stay the same. The 481 modulation amounts (how much each source moves each knob) are saved with the project but are not offered to the host for automation; the synth's controls are.

## Window and settings

The window can be dragged to any size from 40% to 200%. **Settings**, at the top right, chooses the skin (CRT, Desert, Stith, Glass, Water or Paper) and the font size; every copy of the plugin shares them.

## Effects

The top right has two tabs. **SYNTH** is the sound engine. **EFFECTS** holds the drive, chorus, delay and reverb. The drive runs before the master gain, so the Master knob sets the level without changing how hard it clips. The other three run after the master, in the order chorus, delay, reverb:

- **Drive:** MIX and AMOUNT, with presets such as Warm Tube, Crunch, Fuzz and Tape Saturation. It pushes the signal into a soft clipper, adding warmth at low amounts and grit at high ones. The clipper is anti-aliased, so the harmonics it adds don't fold back down as inharmonic noise.
- **Chorus:** a modulation effect with a TYPE dropdown and the knobs MIX, RATE, DEPTH and FEEDBACK, with presets such as Subtle Ensemble, Classic Chorus, Lush Wide, Slow Shimmer, Soft and Jet Flanger, Soft and Deep Phaser. **Chorus** is two short delays swept by a slow sine; the left and right sides sweep out of step, which widens the sound. **Flanger** is a much shorter delay (0.3 to 6 ms) with feedback, a comb filter whose notches sweep, the jet sound. **Phaser** is six all-pass stages swept from about 250 Hz up to several kHz, with feedback: softer, vowel-like notches. FEEDBACK only affects the flanger and the phaser. For those two, MIX 1 is the deepest effect (half dry, half wet). It runs first in the chain, before the delay and reverb.
- **Reverb:** MIX, SIZE and DAMPING, with presets such as Small Room, Plate, Hall, Cathedral and Dark Chamber. It is a feedback delay network of eight modulated delay lines, so the tail is dense and smooth rather than metallic. SIZE sets both the decay time (0.4 s to 12 s) and the size of the room, DAMPING how fast the highs die away, and the wet level stays about the same at every size.
- **Delay:** MIX, TIME (ms), FEEDBACK and TONE, with presets such as Slapback, Dotted Eighth, Tape Echo and Long Dub. TONE darkens the repeats as they fade. MODE **Ping-Pong** sums the input into the left line and feeds each side's repeats into the other, so the echoes bounce left, right, left, right (presets Ping-Pong and Ping-Pong Eighth). SYNC replaces TIME with a note length at the host's tempo (1/4, 1/4 dotted, 1/8, 1/8 dotted, 1/8 triplet, 1/16 or 1/16 dotted; 120 BPM without a host), and the delay follows tempo changes smoothly. Dotted Eighth uses it.

All effects start off (MIX at 0), and their settings are saved with the project. Choosing an effect preset sets its knobs. Each synth preset sets all four effects, with Off for the ones it doesn't use, so a preset sounds the same whatever you loaded before it. The effect dropdowns show what the preset chose. You can still change the effects after loading.

### Output limiter

The last stage is a lookahead limiter with a ceiling of about -1 dBFS (0.89). When a loud chord pushes the signal past it, the volume is turned down smoothly *before* the peak arrives, so a full hand on the keyboard is made quieter instead of being clipped. It looks 2 ms ahead, which makes the output 2 ms late: the plugin reports that delay to the host (96 samples at 48 kHz) so a DAW can compensate, and below the ceiling the limiter doesn't change the sound at all. It lets go over about 80 ms. A sine at 1.6 times full scale comes out with its 3rd harmonic at -64 dB, against -15 dB when it was clipped. A soft clipper at 0.95 stays behind it as a backstop and normally does nothing.

Preset levels are set for a three-note chord, so playing six notes at full velocity pushes some presets (mostly peaky basses and plucks) past the ceiling and the limiter works for them: `AncientSynthTests --headroom` lists how much, preset by preset.

## License

Copyright (C) 2026 Ancient Bug.

Ancient Synth is free software, licensed under the **GNU Affero General Public License, version 3** (AGPLv3). The full text is in [`LICENSE`](LICENSE).

In short: you may use, study, change and share it, including commercially, as long as anything you distribute that is based on it is also released under the AGPLv3, with its complete source code available to the people who receive it. If you run a modified version as a network service, the same applies to the people who use that service.

It is built with the [JUCE](https://juce.com) framework, which is itself dual-licensed under the AGPLv3 and a commercial licence. Ancient Synth uses JUCE under the AGPLv3, which is why Ancient Synth is released under it. Distributing a closed-source or differently licensed version would need a commercial JUCE licence. Other software that JUCE bundles has its own licences, which JUCE lists in its repository.

VST is a registered trademark of Steinberg Media Technologies GmbH.

## Build

Requirements: CMake 3.22+ and a C++17 compiler (the Xcode command line tools on macOS, Visual Studio 2022 on Windows). JUCE 9.0.5 is fetched from GitHub on the first build, so you need network access then. On Linux, install the development packages first (Debian and Ubuntu names):

```sh
sudo apt-get install libasound2-dev libx11-dev libxext-dev libxrandr-dev libxinerama-dev \
    libxcursor-dev libxi-dev libxcomposite-dev libfreetype-dev libfontconfig1-dev libgl1-mesa-dev
```

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Outputs are in `build/AncientSynth_artefacts/Release/`:

- `VST3/Ancient Synth.vst3`
- `AU/Ancient Synth.component`
- `Standalone/Ancient Synth.app`

The AU is built on macOS only. To install on macOS, copy the VST3 bundle to `~/Library/Audio/Plug-Ins/VST3/` and the AU bundle to `~/Library/Audio/Plug-Ins/Components/`, then rescan plugins in your DAW.

## Layout

| File | Purpose |
| --- | --- |
| `CMakeLists.txt` | Build setup. Fetches JUCE 9.0.5 and defines the three plugin formats. |
| `Source/Parameters.h` | Parameter IDs, enums, the parameter layout and the modulation sources and targets |
| `Source/SynthVoice.h` | Oscillators, unison, PolyBLEP, the filter and the voice DSP |
| `Source/PluginProcessor.*` | MIDI handling, MPE zones and expression, voice allocation, the modulation sources (LFO, Random, ADSR), modulation and state save/load |
| `Source/PluginEditor.*` | The window: wave columns, modulation column, envelope and master knobs, voice panel, and the effects page |
| `Source/PresetLibrary.h` | The preset library: the factory presets and the saved ones (files), and the search, grouping and stepping the browser uses. No drawing, so it is tested on its own |
| `Source/PresetBrowser.h` | The preset browser down the left of the window: search, previous and next, the tree, and save, rename and delete |
| `Source/Graphs.h` | The wave, filter and envelope graphs |
| `Source/Presets.h` | The preset table |
| `Source/Effects.h` | Drive, chorus, flanger, phaser, delay, reverb and the output limiter, and the effect presets |
| `Source/Wavetables.h` | The built-in wavetables: frame generation, band limits and table lookup. No JUCE dependency |
| `Source/Theme.h` | Colours, fonts, the look and feel, and the title and scanline overlay |

## Notes

- **Identifiers:** the vendor is Ancient Bug (manufacturer code `AnBg`, plugin code `Asyn`, bundle ID `com.ancientbug.ancientsynth`). Hosts save them in their projects, so don't change them. Projects saved with version 0.4.0 or earlier used other identifiers and won't find this version.
- **Automation:** the knobs can be automated. The modulation amounts are saved with the project but not offered for automation.
- **Timing:** modulation and cutoff and resonance changes move in steps of 32 samples (under 1 ms at 48 kHz), not every sample.

## Loudness and tests

Every preset's master is set so the loudest 200 ms of a typical performance sits near -16 LUFS (K-weighted, ITU-R BS.1770): a single note for the Bass and Lead presets, two for Pluck, and a three-note chord for the rest. Switching presets therefore doesn't jump in level, and the loudest preset peaks at about 0.75 of full scale.

`AncientSynthTests` renders the real processor offline. It checks that every preset is finite, stays within full scale, is audible and sounds the same at any host buffer size; that a preset sounds the same whatever was loaded before it; and the standard MIDI behaviour above. Build and run it:

    cmake --build build --target AncientSynthTests
    build/AncientSynthTests_artefacts/AncientSynthTests

Add `--loudness --target=-16` to print each preset's loudness and the master that would reach the target. Run it after adding or changing a preset, and copy the master values it prints into `Presets.h`.

### Plugin validation

`Tests/run-pluginval.sh` validates the built VST3 with [pluginval](https://github.com/Tracktion/pluginval), which loads it the way a DAW does: it opens and closes the editor, sets every parameter to extremes, saves and restores state, and plays audio at several sample rates and buffer sizes. It downloads a pinned pluginval into `build/` the first time. Build the VST3 first, then run:

    Tests/run-pluginval.sh

It runs at the highest strictness (10) with three random seeds, since the parameter fuzzing is random, and takes about a minute. Set `STRICTNESS`, `SEEDS` or `SKIP_GUI_TESTS=1` to change that. The plugin passes at strictness 10 on macOS. CI runs the same script on every push to `main` and every pull request, without the GUI tests, and keeps the built VST3 as a download.
