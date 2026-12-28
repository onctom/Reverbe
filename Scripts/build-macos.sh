#!/usr/bin/env bash
#
# Configures and builds Reverbe on macOS (VST3, AU and Standalone).
#
#   ./Scripts/build-macos.sh            # universal release build
#   ./Scripts/build-macos.sh dev        # debug build with preview tool and tests
#   ./Scripts/build-macos.sh xcode      # Xcode project (Debug)
#
set -euo pipefail

preset="${1:-release}"
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root"

case "$preset" in
    release|dev|xcode) ;;
    *)
        echo "Usage: $0 [release|dev|xcode]" >&2
        exit 2
        ;;
esac

if ! command -v cmake >/dev/null 2>&1; then
    echo "cmake was not found. Install CMake 3.22 or newer (brew install cmake) first." >&2
    exit 1
fi

if [[ "$preset" != "xcode" ]] && ! command -v ninja >/dev/null 2>&1; then
    echo "ninja was not found. Install Ninja (brew install ninja) first." >&2
    exit 1
fi

if [[ -z "${JUCE_DIR:-}" && -d "$HOME/JUCE" ]]; then
    export JUCE_DIR="$HOME/JUCE"
fi

echo "==> Configuring preset '$preset' (JUCE_DIR=${JUCE_DIR:-FetchContent})"
cmake --preset "$preset"

echo "==> Building"
if [[ "$preset" == "xcode" ]]; then
    cmake --build --preset xcode --config Debug --parallel
else
    cmake --build --preset "$preset" --parallel
fi

if [[ "$preset" == "dev" ]]; then
    echo "==> Running smoke tests"
    ctest --preset dev --output-on-failure
fi

echo "==> Done. Artefacts live in build/$preset/Reverbe_artefacts/"
