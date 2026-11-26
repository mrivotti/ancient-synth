#!/usr/bin/env bash
# Validates the built VST3 with pluginval, which loads it the way a DAW does and tries to break it:
# it opens and closes the editor, sets every parameter to extremes, saves and restores state, and
# plays audio at several sample rates and buffer sizes.
#
#   Tests/run-pluginval.sh [path/to/plugin.vst3]
#
# Build the plugin first:  cmake --build build --config Release --target AncientSynth_VST3
#
# Settings, as environment variables:
#   STRICTNESS         1-10, default 10 (5 is the minimum hosts expect; higher adds fuzzing)
#   SEEDS              random seeds to run, default "1 42 31337" (the fuzzing is random)
#   SKIP_GUI_TESTS=1   leave out the tests that open the editor, for machines with no display
#   PLUGINVAL_VERSION  the pluginval release to use, default v1.0.4
# Any extra arguments after the plugin path go to pluginval.
#
# macOS only. pluginval is downloaded once into build/ (which git ignores).
set -euo pipefail

if [[ "$(uname)" != "Darwin" ]]; then
    echo "This script runs on macOS only." >&2
    exit 2
fi

root="$(cd "$(dirname "$0")/.." && pwd)"
plugin="${1:-$root/build/AncientSynth_artefacts/Release/VST3/Ancient Synth.vst3}"
[[ $# -gt 0 ]] && shift

version="${PLUGINVAL_VERSION:-v1.0.4}"
strictness="${STRICTNESS:-10}"
seeds="${SEEDS:-1 42 31337}"

if [[ ! -d "$plugin" ]]; then
    echo "No plugin at: $plugin" >&2
    echo "Build it first: cmake --build build --config Release --target AncientSynth_VST3" >&2
    exit 2
fi

tools="$root/build/pluginval-$version"
binary="$tools/pluginval.app/Contents/MacOS/pluginval"
if [[ ! -x "$binary" ]]; then
    echo "Downloading pluginval $version..."
    mkdir -p "$tools"
    curl -fsSL -o "$tools/pluginval.zip" \
        "https://github.com/Tracktion/pluginval/releases/download/$version/pluginval_macOS.zip"
    if [[ "$version" == "v1.0.4" ]]; then
        echo "3c4c533bda0c5059eea3ddaea752d757ee2025041f0f47e6bcb0e87f6082b29f  $tools/pluginval.zip" | shasum -a 256 -c -
    fi
    unzip -q -o "$tools/pluginval.zip" -d "$tools"
    rm -f "$tools/pluginval.zip"
fi

logs="$root/build/pluginval-logs"
mkdir -p "$logs"

gui=()
[[ "${SKIP_GUI_TESTS:-0}" == "1" ]] && gui=(--skip-gui-tests)

failed=0
for seed in $seeds; do
    echo "== pluginval $version, strictness $strictness, seed $seed"
    if "$binary" --strictness-level "$strictness" --random-seed "$seed" --timeout-ms 300000 \
                 --output-dir "$logs" --output-filename "pluginval-seed-$seed.log" \
                 ${gui[@]+"${gui[@]}"} "$@" "$plugin"; then
        echo "   passed"
    else
        echo "   FAILED (log: $logs/pluginval-seed-$seed.log)" >&2
        failed=1
    fi
done

exit $failed
