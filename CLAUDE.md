# Ancient Synth

A JUCE (version 9) polyphonic synth plugin: VST3, AU and Standalone. See `README.md` for the features and `REVIEW.md` for the review list (it has not been kept up to date).

## Build

```sh
cmake -S . -B build
cmake --build build
```

The VST3 lands in `build/AncientSynth_artefacts/Release/VST3/Ancient Synth.vst3`.

## Working rules

- One branch per step. Merge into `main` (with `--no-ff`) only when asked. Push only when asked.
- Build only into this repo's `build/` folder, and never copy the plugin into `~/Library/Audio/Plug-Ins/`: the user tests the binaries in `build/`.
- Rebuild the VST3 and Standalone targets after a UI fix.
- The user judges sound and look by eye and ear at the end. Say plainly what was measured or seen and what was not (for example "not listened to", "not opened in a window").
- macOS shell: there is no `timeout` or `stdbuf`; `sed -i` needs a backup argument (`sed -i ''`). Use Python for multi-line edits and send long test output to a file.
- Licence: AGPLv3, JUCE used under AGPLv3. A closed-source or sold version needs a commercial JUCE licence: remind the user if selling comes up.

## Tests and tools

Everything is in `Tests/RenderTest.cpp`, build target `AncientSynthTests` (not part of the normal build). Run it with no arguments for every check; the full run takes a few minutes, so write the output to a file.

- `--loudness --target=-16` measures K-weighted loudness per preset and prints the master that reaches the target. After anything that changes level (effects, envelopes, filters, wavetables), run it and patch the preset `master` values in `Presets.h`. Some masters are set by hand (Clav), so do not patch blindly. Master is capped at 1.0.
- `--headroom` shows how hard the limiter works on a six-note chord.
- `--dump-presets=file` writes every parameter of every preset, to prove a refactor changed nothing.
- `--dump-wavs` renders the website audio examples.
- `--snapshot=file.png [--tab=EFFECTS] [--preset=N] [--user=Name] [--search=text]` draws the editor offscreen. Look at the PNG before committing any layout change.
- `Tests/run-pluginval.sh` validates the built VST3. Run it before pushing anything that touches the plugin.
- Changing UI size constants needs the matching numbers in `testWindowResize`.
- `testRemoveAssignment` simulates clicks. Never click text boxes, dropdowns, buttons or the tree in such a scan: their popup menus block the test, and a hang usually means one opened.

## JUCE gotchas

- TreeView lays out asynchronously through the message loop (the snapshot tool must run the loop). `Button::triggerClick` is asynchronous.
- Compile the test target with `JUCE_MODAL_LOOPS_PERMITTED=1` only.
- A skin change rebuilds the whole panel, because controls read their colours when built. Anything that triggers a rebuild from inside the panel must defer it with `callAsync`.
- A pop-up (`CallOutBox`) is its own component tree: give it the skin's look and feel itself, and open it as a child of the editor so it stays inside the window.
- Merging parallel branches usually conflicts in `Tests/RenderTest.cpp`, `Presets.h` master lines and `README.md`: keep both sides.

## Shared code (three repos)

`Source/Theme.h` (skins, look and feel, fonts) and `Source/Header.h` (top row, Settings pop-up; fx and glitch only) are copies kept in step across ancient-synth, ancient-fx and ancient-glitch. A change to the theme in one repo is ported to the other two. The only intended differences are the `#include` line at the top and the settings folder name in `skinFile()`. Diff the files against a sibling repo after porting.

User preferences (skin, font size) are small files in the user's application-data folder, shared by every instance of a plugin.

## Releases

- Push an annotated tag `vX.Y.Z`; the Release workflow builds macOS arm64, macOS Intel, Windows and Linux. The GitHub Release is published only when all four pass. MSVC (Windows) is the one that catches portability bugs, for example a generic lambda using a local `constexpr` needs it `static`.
- Keep `VERSION` in `CMakeLists.txt` equal to the tag, and keep the three plugins on the same number.
- Check the runs with `../ancient-audio-site/deploy/release-status.sh [--wait] [fx|glitch|synth]`.
- Moving a published tag needs a force push: ask first.
