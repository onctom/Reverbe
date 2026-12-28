# Reverbe

**A vintage-inspired compact reverb pedal for your DAW.**  
Three reverb voices, a single Reverb knob and a chunky chrome footswitch, wrapped
in a powder-coated ivory enclosure with cyan screen print and the oncTom logo.
Reverbe is an original JUCE 9 audio plug-in built in the spirit of classic
compact reverb pedals.

![Reverbe interface](Docs/screenshot.png)

| Spring | Plate | Bypassed |
| --- | --- | --- |
| ![Spring mode](Docs/screenshot-spring.png) | ![Plate mode](Docs/screenshot-plate.png) | ![Bypassed](Docs/screenshot-bypass.png) |

## Features

- **Three reverb voices on one switch** – Spring, Hall and Plate share the same
  algorithm but each has its own tank lengths, decay, damping, pre-delay,
  modulation and tone shaping.
  - **Spring** – short, lively tank-style decay with a mid-forward voice,
    dispersed input and gentle wobble.
  - **Hall** – long, lush concert-hall tail with a 24 ms pre-delay and wide
    stereo spread.
  - **Plate** – bright, dense studio-plate character with fast diffusion and a
    polished high end.
- **One-knob reverb amount** – a musical wet/dry control that stays natural
  from a touch of ambience to a fully drenched wash.
- **True bypass footswitch** – click-free 10 ms crossfade, and a bit-transparent
  dry path once bypassed. The footswitch is also exposed as the host bypass
  parameter, so generic DAW bypass buttons light the same red jewel lamp.
- **3D-inspired pedal artwork** – powder-coat texture, bevelled metal casing,
  fluted knob, chrome footswitch, side jacks, cyan orbit ring and extruded
  title, all drawn in high-resolution vectors.
- **Reduced default window** – opens at 450 × 650 px rather than filling the
  screen, and can be resized from 360 × 520 px up to 900 × 1300 px with a
  locked aspect ratio.
- **Automation-ready** – Reverb, Mode and Bypass are all host parameters with
  clear text values.
- **Wide format support** – VST3 and Standalone on Linux, macOS and Windows,
  AU on macOS, and optional LV2 on Linux.

## Quick start

You need CMake 3.22+, a C++20 compiler and JUCE 9.0.7. The build scripts use a
local JUCE checkout at `~/JUCE` (or `%USERPROFILE%\JUCE`) when present and
otherwise fetch JUCE automatically.

```bash
# Linux – release build (VST3 + Standalone)
./Scripts/build-linux.sh

# Linux – debug build with tests and the preview renderer
./Scripts/build-linux.sh dev

# macOS – universal release build (VST3 + AU + Standalone)
./Scripts/build-macos.sh

# Windows – from a Developer PowerShell for Visual Studio
.\Scripts\build-windows.ps1
```

Or drive CMake directly:

```bash
JUCE_DIR=~/JUCE cmake --preset release
cmake --build --preset release --parallel
```

Platform guides with prerequisites, install paths and troubleshooting:

- [Building on Linux](Docs/BUILD-Linux.md)
- [Building on macOS](Docs/BUILD-macOS.md)
- [Building on Windows](Docs/BUILD-Windows.md)

## Controls

| Control | Range | What it does |
| --- | --- | --- |
| **Reverb** | 0 – 10 | Amount of reverb. 0 is completely dry, 10 is a full wet wash. |
| **Mode switch** | Spring / Hall / Plate | Selects the reverb voice. Click the top, middle or bottom of the slot, drag, or use the mouse wheel. |
| **Activate / Bypass** | Active / Bypassed | Chrome footswitch. The red lamp glows when the effect is active and goes dark in bypass. |

The Reverb knob also responds to the mouse wheel, vertical drags and
double-click reset (back to 50 %). Hovering any interactive control shows its
current value in a tooltip.

## Using Reverbe in a DAW

- **VST3 (Linux / macOS / Windows):** copy `Reverbe.vst3` into your system or
  user VST3 folder (`~/.vst3` on Linux, `~/Library/Audio/Plug-Ins/VST3` on
  macOS, `C:\Program Files\Common Files\VST3` on Windows) and rescan plug-ins
  in your host.
- **AU (macOS):** copy `Reverbe.component` into
  `~/Library/Audio/Plug-Ins/Components` and restart your host.
- **Standalone (all platforms):** launch the `Reverbe` application for a quick
  audition without a DAW. Use the Options button to choose your audio device.
- **LV2 (Linux, optional):** build with `./Scripts/build-linux.sh linux-lv2` and
  copy the `Reverbe.lv2` folder into `~/.lv2`.

Full details are in the [User Guide](Docs/USER-GUIDE.md).

## Testing

```bash
./Scripts/build-linux.sh dev                 # configure, build and run ctest
ctest --preset dev --output-on-failure       # re-run the smoke tests
```

The ten smoke tests cover metadata and parameter formatting, the reduced
450 × 650 editor size, state round-trips, mono/stereo buses, host bypass,
bit-transparent bypass and zero-amount dry paths, click-free un-bypassing,
impulse tails and stereo width, distinct Spring/Hall/Plate voicings, long-tail
decay, stability across 44.1 / 48 / 96 / 192 kHz with live mode switching, and
silent-input behaviour.

To regenerate the screenshots on a machine with an X display:

```bash
DISPLAY=:0 ./Scripts/render-preview.sh
```

## Project layout

```
Assets/                 oncTom logo and embedded fonts with their OFL licences
Docs/                   Build guides, user guide, architecture notes, screenshots
Scripts/                One-step build scripts for Linux, macOS and Windows
Source/
  PluginProcessor.*     JUCE processor, parameter wiring, host bypass, state
  PluginEditor.*        Aspect-locked resizable editor, 450 × 650 default size
  Parameters.*          Parameter layout, ranges, choices and formatting
  Version.h             Product, company and version constants
  dsp/ReverbEngine.*    Stereo reverb engine (Spring / Hall / Plate)
  ui/                   Theme, knob, mode switch, footswitch, lamp and main panel
Tests/SmokeTests.cpp    Dependency-free C++ smoke test suite
Tools/PreviewRender.cpp Off-screen PNG renderer for documentation and CI
.github/workflows/      CI: smoke tests, screenshot rendering, release builds
CMakeLists.txt          Cross-platform build (VST3, Standalone, AU, LV2, tools)
CMakePresets.json       dev, release, linux-lv2, xcode and windows presets
```

More technical detail is available in [Docs/ARCHITECTURE.md](Docs/ARCHITECTURE.md).

## Licence

The source code is released under the [MIT Licence](LICENSE). The oncTom name
and logo are brand assets of oncTom. Barlow Condensed and Quicksand are bundled
under the SIL Open Font License; see `Assets/fonts/`. JUCE is used under its
own licence. See [THIRD_PARTY.md](THIRD_PARTY.md) for the complete list of
third-party components and licence texts.
