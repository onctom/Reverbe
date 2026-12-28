# Building Reverbe on Linux

Reverbe builds VST3 and Standalone targets by default, plus an optional LV2
bundle. Everything below works on current Debian/Ubuntu derivatives and
similar distributions.

## 1. Prerequisites

Install a C++20 compiler, CMake 3.22 or newer, Ninja, pkg-config and the JUCE
development headers:

```bash
sudo apt-get update
sudo apt-get install -y \
  build-essential cmake ninja-build pkg-config git \
  libasound2-dev libfreetype6-dev libfontconfig1-dev \
  libx11-dev libxcomposite-dev libxcursor-dev libxext-dev \
  libxinerama-dev libxrandr-dev libxrender-dev libglu1-mesa-dev

# Only needed to regenerate the documentation screenshots on a headless machine
sudo apt-get install -y xvfb
```

Fedora and Arch users need the equivalent packages (`alsa-lib-devel`,
`freetype-devel`, `fontconfig-devel`, `libX11-devel`, `libXcomposite-devel`,
`libXcursor-devel`, `libXext-devel`, `libXinerama-devel`, `libXrandr-devel`,
`libXrender-devel`, `mesa-libGLU-devel`, `cmake`, `ninja-build`).

## 2. Get the source and JUCE

Clone the repository and either provide a local JUCE 9.0.7 checkout or let
CMake fetch it:

```bash
git clone <your-fork-or-repo-url> Reverbe
cd Reverbe

# Option A: local JUCE checkout
git clone --branch 9.0.7 --depth 1 https://github.com/juce-framework/JUCE.git ~/JUCE

# Option B: do nothing – CMake downloads JUCE 9.0.7 automatically
```

The default CMake setup looks for `JUCE_DIR`, then `~/JUCE`. If neither exists
it uses `FetchContent` to download the pinned 9.0.7 release.

## 3. Build

The helper script wraps the presets:

```bash
# Release: VST3 + Standalone
./Scripts/build-linux.sh

# Debug: VST3 + Standalone + tests + preview renderer, then run ctest
./Scripts/build-linux.sh dev

# Release plus LV2
./Scripts/build-linux.sh linux-lv2
```

Or use CMake directly:

```bash
export JUCE_DIR="$HOME/JUCE"       # optional if JUCE lives in ~/JUCE
cmake --preset release
cmake --build --preset release --parallel
```

Expected artefacts:

| Preset | Target | Location |
| --- | --- | --- |
| `release` | VST3 | `build/release/Reverbe_artefacts/Release/VST3/Reverbe.vst3` |
| `release` | Standalone | `build/release/Reverbe_artefacts/Release/Standalone/Reverbe` |
| `linux-lv2` | LV2 bundle | `build/linux-lv2/Reverbe_artefacts/Release/LV2/Reverbe.lv2` |
| `dev` | VST3 / Standalone | `build/dev/Reverbe_artefacts/Debug/...` |

## 4. Run the tests

```bash
./Scripts/build-linux.sh dev
ctest --preset dev --output-on-failure

# or run the test binary directly
./build/dev/ReverbeTests_artefacts/Debug/ReverbeTests
```

## 5. Install

```bash
# VST3 for the current user
mkdir -p ~/.vst3
cp -r build/release/Reverbe_artefacts/Release/VST3/Reverbe.vst3 ~/.vst3/

# Optional LV2 bundle
mkdir -p ~/.lv2
cp -r build/linux-lv2/Reverbe_artefacts/Release/LV2/Reverbe.lv2 ~/.lv2/
```

Rescan plug-ins in your DAW, or run the standalone binary directly:

```bash
./build/release/Reverbe_artefacts/Release/Standalone/Reverbe
```

## 6. Optional: validate the VST3

[pluginval](https://github.com/Tracktion/pluginval) is a good pre-release check:

```bash
pluginval --strictness-level 7 \
  --validate build/release/Reverbe_artefacts/Release/VST3/Reverbe.vst3
```

## 7. Regenerate the documentation screenshots

The preview renderer needs an X display. On a desktop session:

```bash
./Scripts/build-linux.sh dev
DISPLAY=:0 ./Scripts/render-preview.sh
```

On a headless machine:

```bash
xvfb-run -a ./Scripts/render-preview.sh
```

## Troubleshooting

| Symptom | Fix |
| --- | --- |
| CMake cannot find ALSA, X11 or FreeType | Install the `-dev` packages listed above and re-run the configure step. |
| `Unknown CMake command "juce_add_plugin"` or configure stops while fetching JUCE | Check network access or point `JUCE_DIR` at a JUCE 9.0.7 checkout: `export JUCE_DIR=$HOME/JUCE`. |
| Host does not see the plug-in | Confirm the `Reverbe.vst3` folder is inside `~/.vst3` or `/usr/local/lib/vst3`, then trigger a full plug-in rescan. |
| Preview tool exits with “Could not create the editor” | Set `DISPLAY` or run under `xvfb-run -a`. |
| Stale objects after switching presets or compilers | Remove only the affected build folder, e.g. `rm -rf build/dev`, and configure again. |
