# Building Reverbe on macOS

Reverbe builds VST3, AU and Standalone targets as a universal binary
(`arm64` + `x86_64`) by default. The minimum deployment target is macOS 11.0.

## 1. Prerequisites

Install the Xcode command line tools and Homebrew (or install CMake/Ninja
manually):

```bash
xcode-select --install
brew install cmake ninja git
```

CMake 3.22 or newer and a C++20 compiler (Apple Clang from Xcode 14 or newer)
are required.

## 2. Get the source and JUCE

```bash
git clone <your-fork-or-repo-url> Reverbe
cd Reverbe

# Optional local JUCE checkout
git clone --branch 9.0.7 --depth 1 https://github.com/juce-framework/JUCE.git ~/JUCE
```

CMake uses `JUCE_DIR`, then `~/JUCE`, and otherwise downloads JUCE 9.0.7 via
`FetchContent`.

## 3. Build

```bash
# Universal release build: VST3 + AU + Standalone
./Scripts/build-macos.sh

# Debug build with tests and the preview renderer, then run ctest
./Scripts/build-macos.sh dev

# Generate an Xcode project in build/xcode (Debug)
./Scripts/build-macos.sh xcode
```

Direct CMake invocation:

```bash
export JUCE_DIR="$HOME/JUCE"       # optional if JUCE lives in ~/JUCE
cmake --preset release
cmake --build --preset release --parallel
```

To build only for the current machine while iterating, override the
architecture list at configure time:

```bash
cmake --preset dev -DCMAKE_OSX_ARCHITECTURES=arm64
```

Expected artefacts:

| Preset | Target | Location |
| --- | --- | --- |
| `release` | VST3 | `build/release/Reverbe_artefacts/Release/VST3/Reverbe.vst3` |
| `release` | AU | `build/release/Reverbe_artefacts/Release/AU/Reverbe.component` |
| `release` | Standalone | `build/release/Reverbe_artefacts/Release/Standalone/Reverbe.app` |
| `dev` | Debug variants | `build/dev/Reverbe_artefacts/Debug/...` |
| `xcode` | Xcode project | `build/xcode/Reverbe.xcodeproj` |

## 4. Run the tests

```bash
./Scripts/build-macos.sh dev
ctest --preset dev --output-on-failure

# Direct
./build/dev/ReverbeTests_artefacts/Debug/ReverbeTests
```

## 5. Install

```bash
mkdir -p ~/Library/Audio/Plug-Ins/VST3 ~/Library/Audio/Plug-Ins/Components

cp -R build/release/Reverbe_artefacts/Release/VST3/Reverbe.vst3 \
      ~/Library/Audio/Plug-Ins/VST3/
cp -R build/release/Reverbe_artefacts/Release/AU/Reverbe.component \
      ~/Library/Audio/Plug-Ins/Components/
```

Restart your DAW or run `killall -9 AudioComponentRegistrar` so macOS picks up
the new AU. To validate the Audio Unit:

```bash
auval -a | grep -i reverbe
auval -v aufx Rvrb Onct
```

The Standalone application can be launched straight from the build folder:

```bash
open build/release/Reverbe_artefacts/Release/Standalone/Reverbe.app
```

## 6. Signing and notarisation (optional)

Local builds are ad-hoc signed automatically. For distribution outside your
machine, sign with your Developer ID and enable hardened runtime, then notarise
the VST3, AU and Standalone app:

```bash
codesign --deep --force --options runtime \
  --sign "Developer ID Application: Your Name (TEAMID)" \
  build/release/Reverbe_artefacts/Release/VST3/Reverbe.vst3

xcrun notarytool submit Reverbe.zip --keychain-profile "notary-profile" --wait
xcrun stapler staple build/release/Reverbe_artefacts/Release/VST3/Reverbe.vst3
```

## 7. Regenerate the documentation screenshots

```bash
./Scripts/build-macos.sh dev
./Scripts/render-preview.sh
```

## Troubleshooting

| Symptom | Fix |
| --- | --- |
| `cmake: command not found` | `brew install cmake` or add `/Applications/CMake.app/Contents/bin` to `PATH`. |
| Ninja missing | `brew install ninja`, or use `./Scripts/build-macos.sh xcode`. |
| Universal build fails for one slice | Make sure Xcode and the command line tools are fully installed (`sudo xcode-select -s /Applications/Xcode.app`). |
| DAW does not list the AU | Copy to `~/Library/Audio/Plug-Ins/Components`, run `killall -9 AudioComponentRegistrar`, then restart the DAW. |
| Gatekeeper blocks a downloaded build | Sign and notarise the artefacts, or allow the app in System Settings → Privacy & Security. |
| Stale build after switching generators | Delete only the relevant folder, e.g. `rm -rf build/dev`. |
