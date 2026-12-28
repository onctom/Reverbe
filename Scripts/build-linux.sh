#!/usr/bin/env bash
#
# Configures and builds Reverbe on Linux.
#
#   ./Scripts/build-linux.sh            # release build (VST3 + Standalone)
#   ./Scripts/build-linux.sh dev        # debug build with preview tool and tests
#   ./Scripts/build-linux.sh linux-lv2  # release build plus LV2
#
set -euo pipefail

preset="${1:-release}"
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root"

case "$preset" in
    release|dev|linux-lv2) ;;
    *)
        echo "Usage: $0 [release|dev|linux-lv2]" >&2
        exit 2
        ;;
esac

if ! command -v cmake >/dev/null 2>&1; then
    echo "cmake was not found. Install CMake 3.22 or newer first." >&2
    exit 1
fi

if ! command -v ninja >/dev/null 2>&1 && [[ "$preset" != "linux-lv2" ]]; then
    echo "ninja was not found. Install Ninja (sudo apt install ninja-build) first." >&2
    exit 1
fi

if [[ -z "${JUCE_DIR:-}" && -d "$HOME/JUCE" ]]; then
    export JUCE_DIR="$HOME/JUCE"
fi

echo "==> Configuring preset '$preset' (JUCE_DIR=${JUCE_DIR:-FetchContent})"
cmake --preset "$preset"

echo "==> Building"
cmake --build --preset "$preset" --parallel

if [[ "$preset" == "dev" ]]; then
    echo "==> Running smoke tests"
    ctest --preset dev --output-on-failure
fi

echo "==> Done. Artefacts live in build/$preset/Reverbe_artefacts/"
