# Reverbe Architecture

This document describes how the Reverbe plug-in is put together. It is meant
for developers who want to modify the DSP, restyle the interface, or port the
build to another environment.

## Overview

```
            +---------------------------- ReverbeAudioProcessor ----------------------------+
            |                                                                              |
 Audio In ->|  APVTS (amount, mode, bypass) -> EngineParams -> ReverbEngine -> Audio Out    |
            |                                                   |                          |
            |                              +--------------------+--------------------+     |
            |                              |                                         |     |
            |                       Spring / Hall / Plate                 true-bypass mix  |
            +--------------------------------------------------------------------------------+
```

- `ReverbAudioProcessor` owns the `AudioProcessorValueTreeState` (APVTS), the
  `ReverbEngine`, and the bypass parameter.
- `ReverbAudioProcessorEditor` hosts a single `MainPanel` on a fixed 720 × 1040
  design canvas and scales it with an affine transform.
- All artwork is painted with JUCE vector primitives and gradients. There are no
  external image dependencies except the embedded oncTom logo and the fonts.

## Source map

| File | Responsibility |
| --- | --- |
| `Source/Version.h` | Product name, company name, version and plug-in code constants. |
| `Source/Parameters.h/.cpp` | Parameter IDs, defaults, mode labels, formatting helpers and APVTS layout. |
| `Source/dsp/ReverbEngine.h/.cpp` | Real-time-safe stereo reverb engine and its three voice presets. |
| `Source/PluginProcessor.h/.cpp` | JUCE processor, bus layout rules, parameter reads, bypass and state. |
| `Source/PluginEditor.h/.cpp` | Resizable editor shell, default/window limits and scaling transform. |
| `Source/ui/Theme.h/.cpp` | Design canvas constants, colour palette, embedded fonts and logo, text/path helpers. |
| `Source/ui/ReverbKnob.h/.cpp` | Custom painted `juce::Slider` with fluted skirt, cap, pointer and scale ring. |
| `Source/ui/ModeSwitch.h/.cpp` | Three-position Spring/Hall/Plate selector bound through `juce::ParameterAttachment`. |
| `Source/ui/FootSwitch.h/.cpp` | `juce::Button` painted as a hex nut, washer and chrome actuator. |
| `Source/ui/StatusLed.h/.cpp` | Red jewel lamp with glow, lit from the bypass parameter state. |
| `Source/ui/MainPanel.h/.cpp` | Full pedal painting, control placement, APVTS attachments and lamp timer. |
| `Tests/SmokeTests.cpp` | Dependency-free console test suite registered with CTest. |
| `Tools/PreviewRender.cpp` | Off-screen editor renderer producing the documentation PNGs. |

## Parameters

Defined in `Source/Parameters.cpp`:

| ID | Name | JUCE type | Range / choices | Default |
| --- | --- | --- | --- | --- |
| `amount` | Reverb | `AudioParameterFloat` | 0.0 – 10.0, step 0.01 | 5.0 |
| `mode` | Mode | `AudioParameterChoice` | Spring (0), Hall (1), Plate (2) | Hall (1) |
| `bypass` | Bypass | `AudioParameterBool` | Active / Bypassed | Active (false) |

`Params::amountToNormalised()` maps the knob travel to 0..1 for the engine.
Formatting helpers are shared by the parameter attributes, the knob tooltip
and the test suite. The bypass parameter is also returned by
`getBypassParameter()`, which lets hosts drive it natively.

## DSP engine

`Reverbe::dsp::ReverbEngine` implements a Schroeder/Freeverb-inspired topology
with independently tuned voices. It is intentionally self-contained: it depends
only on `juce_audio_basics` for `AudioBuffer`, `SmoothedValue` and math helpers.

### Signal path

For each sample and channel:

1. **DC blocker** – one-pole high-pass at about 10 Hz.
2. **Input tone shaping** – a one-pole high-pass and low-pass set by the voice
   (for example, Spring is band-limited to roughly 175 Hz – 5.2 kHz, while Plate
   opens up to 12 kHz).
3. **Pre-delay** – a circular delay line (2 ms Spring, 24 ms Hall, 8 ms Plate).
4. **Input diffusion** – four Schroeder allpasses with mutually prime lengths
   derived from 556, 441, 341 and 225 samples at 44.1 kHz. The right channel is
   offset by 23 samples to create a wider, decorrelated image.
5. **Parallel comb bank** – eight feedback comb filters with a one-pole low-pass
   inside each loop. Each comb has its own delay length and a shallow LFO
   modulation, so the tail avoids metallic ringing.
6. **Wet gain and colour** – the eight comb outputs are summed, scaled by 1/8,
   passed through an output high-pass and low-pass pair, and multiplied by the
   voice gain.
7. **Mix** – `wetMix = amount^1.5 × 1.35`, `dryGain = 1 − 0.30 × amount`.
8. **Soft limiter** – transparent below 0.94, then a smooth tanh curve saturating
   towards 1.0. It protects against overload without colouring normal levels.
9. **Bypass crossfade** – output is `active + (dry − active) × bypass`, where
   `bypass` ramps linearly over 10 ms. This gives bit-identical dry output in
   true bypass.

### Voice parameters

| Voice | Comb lengths (samples @ 44.1 kHz) | RT60 | Damping | Pre-delay | Input HP / LP | Output HP / LP | Mod depth / rate | Allpass coeff | Output gain |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Spring | 941, 1009, 1063, 1117, 1181, 1237, 1291, 1361 | 1.85 s | 0.50 | 2 ms | 175 / 5200 Hz | 185 / 5600 Hz | 0.52 ms / 0.61 Hz | 0.58 | 1.08 |
| Hall | 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 | 4.80 s | 0.32 | 24 ms | 70 / 9500 Hz | 65 / 8200 Hz | 0.35 ms / 0.37 Hz | 0.62 | 1.00 |
| Plate | 1049, 1103, 1151, 1201, 1249, 1301, 1361, 1423 | 2.55 s | 0.19 | 8 ms | 95 / 12000 Hz | 95 / 11000 Hz | 0.22 ms / 0.53 Hz | 0.70 | 1.02 |

All lengths scale by `sampleRate / 44100`. Feedback for each comb is derived
from its length and the voice's RT60:

```
feedback = 10 ^ (-3 × delaySeconds / RT60)
```

clamped to 0.985 for stability. Damping, pre-delay, filter coefficients,
modulation depth, allpass coefficient, comb delays and feedback gains are
smoothed with a one-pole coefficient equivalent to a 30 ms time constant, so
voice changes and automation stay click-free.

### Delay-line interpolation

Comb and pre-delay reads use linear interpolation with double-precision wrap
arithmetic. Using double precision avoids the subtle “wrapped to exactly
buffer-size” case that can occur when a fractional delay equals the current
write index; index 0 is always reduced modulo the buffer length.

### Real-time safety

- All buffers are allocated in `prepare()`; `process()` performs no allocation,
  locking, file I/O or logging.
- `processBlock()` uses `juce::ScopedNoDenormals`.
- Only the amount and bypass values use linear `SmoothedValue`; all other
  smoothing is a branch-light one-pole update per sample.
- Unsupported channel counts above stereo are cleared. Mono and stereo layouts
  are both processed with matching input and output channel sets.

### Tail length and latency

- Reported latency: 0 samples.
- Reported tail: 8 seconds, enough for the Hall voice to fall below −60 dBFS.

## Editor architecture

### Scaling

The editor always lays out its single `MainPanel` at **720 × 1040** design
units and applies a single uniform scale transform in `resized()`. This keeps
every painted primitive aligned with the hit-testing of child controls and
avoids reflow logic at different sizes.

| Property | Value |
| --- | --- |
| Default window | 450 × 650 px (reduced size) |
| Minimum window | 360 × 520 px |
| Maximum window | 900 × 1300 px |
| Aspect ratio | 720 : 1040 (locked) |
| Design canvas | 720 × 1040 |

### Design canvas

Key coordinates from `Source/ui/Theme.h`:

| Element | Rectangle / centre |
| --- | --- |
| Enclosure body | `(92, 32, 536, 968)` |
| Front plate | `(110, 52, 500, 928)` |
| Cyan border | `(128, 72, 464, 888)` |
| Reverb knob centre | `(498, 226)` |
| Mode switch | `(132, 132, 232, 204)` |
| Status lamp centre | `(360, 366)` |
| Orbit ring centre | `(360, 397)` |
| Title | `(160, 430, 400, 86)` |
| Side jacks (Y) | 610 |
| Footswitch | `(278, 646, 164, 164)` |
| oncTom logo | `(278, 782, 164, 164)` |

### Painting order

`MainPanel::paint()` draws, in order:

1. `paintBackdrop()` – dark studio gradient, spotlight, floor glow, vignette and
   dust motes.
2. `paintJacks()` – chrome 1/4-inch side barrels, drawn before the enclosure so
   the body overlaps their inner ends.
3. `paintEnclosure()` – drop shadow, extruded side wall, powder-coated body,
   raised front plate, edge lighting and powder-coat speckle/scuff texture.
4. `paintCyanBorder()` – screen-printed rounded border with deboss shadow and
   gloss highlight.
5. `paintTopMark()` – “9V DC” legend and centre-positive barrel symbol.
6. `paintOrbit()` – cyan elliptical orbit with highlights and sparks.
7. `paintTitle()` – extruded, gradient-filled “REVERBE” lettering with shadow,
   keyline and glossy sweep.
8. `paintSubtitle()` and `paintLegends()` – “STEREO REVERB”, knob legend,
   vertical OUTPUT / INPUT labels.
9. `paintLogo()` – embedded oncTom logo drawn with its true colours.

Child controls paint over the top:

- `ModeSwitch` – recessed dark slot, detent marks, chrome bat, printed labels
  with active underline and hover/focus states. It binds to the `mode`
  parameter through `juce::ParameterAttachment`. Note that the attachment
  callback receives the **denormalised** choice index, so the index is rounded
  directly rather than multiplied by two.
- `ReverbKnob` – tick ring, contact shadow, fluted skirt with 88 ridges, raised
  lathe-grooved cap, cream pointer and focus halo.
- `FootSwitch` – hex nut with facet creases, washer rings and domed actuator.
  It uses `ButtonAttachment`; clicking toggles the bypass parameter.
- `StatusLed` – red glowing or dark jewel lens. A 30 Hz `Timer` in `MainPanel`
  reads the bypass atomic and updates the lamp even when bypass changes come
  from host automation rather than the UI.

### Fonts and assets

`CMakeLists.txt` embeds:

- `Assets/onctom_logo.png` (740 × 740 RGBA)
- `Assets/fonts/BarlowCondensed-Medium.ttf`
- `Assets/fonts/BarlowCondensed-SemiBold.ttf`
- `Assets/fonts/Quicksand_Bold.ttf`
- `Assets/fonts/Quicksand_Medium.ttf`

`Theme.cpp` creates `juce::Typeface` instances once from the binary data and
loads the logo image once. Text paths for the big title are generated with
`juce::GlyphArrangement` and scaled to the title rectangle.

## Build system

`CMakeLists.txt` targets:

| Target | Type | Enabled by |
| --- | --- | --- |
| `Reverbe` | VST3 + Standalone (+ AU on macOS, + LV2 on Linux) | Always |
| `ReverbeAssets` | Static binary-data library | Always |
| `ReverbePreview` | Console tool | `REVERBE_BUILD_TOOLS=ON` |
| `ReverbeTests` | Console test executable | `REVERBE_BUILD_TESTS=ON` |

Presets in `CMakePresets.json`:

| Preset | Generator | Type | Tools / tests | Formats |
| --- | --- | --- | --- | --- |
| `release` | Ninja | Release | off | VST3, Standalone (+ AU on macOS) |
| `dev` | Ninja | Debug | on | VST3, Standalone (+ AU on macOS) |
| `linux-lv2` | Ninja | Release | off | VST3, Standalone, LV2 |
| `xcode` | Xcode | Debug | off | VST3, Standalone, AU |
| `windows` | Visual Studio 17 2022 | Release | off | VST3, Standalone |

JUCE resolution order:

1. `-DJUCE_DIR=...` or `JUCE_DIR` environment variable.
2. `~/JUCE` (or `%USERPROFILE%\JUCE` on Windows) if present.
3. `FetchContent` of JUCE 9.0.7 from GitHub.

## Tests

`Tests/SmokeTests.cpp` builds as a standalone console application and is
registered with CTest as `ReverbSmoke`. It covers:

1. Metadata, parameter names/defaults/formats and the 450 × 650 default editor
   size plus min/max constraints and aspect ratio.
2. APVTS XML state round-trip and rejection of invalid state data.
3. Mono/stereo bus layouts and host bypass parameter behaviour.
4. Bit-exact bypass, zero-amount transparency and click-free un-bypassing.
5. Impulse response: dry impulse, finite decaying tail, safety limiter and
   stereo width.
6. Distinct Spring/Hall/Plate impulse responses and late-energy ordering.
7. Long-tail decay for Hall and Spring.
8. Stability at 44.1, 48, 96 and 192 kHz with live mode changes; output is
   finite and bounded by the limiter.
9. Processor-level amount control, dry path, wet tail and host bypass.
10. Mono processing, silence and impulse tail sanity.

The preview tool (`Tools/PreviewRender.cpp`) accepts:

```
ReverbePreview [output.png] [scale] [--spring|--hall|--plate]
               [--amount 0..10] [--bypass]
```

It creates the editor, forces it to the full 720 × 1040 design canvas, lets
the message loop dispatch briefly so attachments and the lamp timer settle, and
writes a PNG snapshot at the requested scale.

## CI

`.github/workflows/build.yml` runs:

- **Tests (Linux):** configures the `dev` preset, builds, runs CTest, renders
  the interface under `xvfb-run` and uploads the screenshot artefact.
- **Build matrix:** Linux (release), macOS (universal release), Windows
  (Visual Studio release), uploading the plug-in bundles as artefacts.

JUCE is cached between runs with `actions/cache`.

## Extending Reverbe

- **New voice:** add a tuning row in `kCombTunings`, handle the index in
  `targetsForMode()`, extend `Params::modeNames` / `modeLabels` /
  `modeDescriptions`, then add a label block in `ModeSwitch` and a case in the
  tests. Keep `Params::numModes` equal to the number of rows.
- **Extra knob or footswitch:** follow the existing pattern: add a parameter in
  `Parameters.cpp`, paint the artwork in `MainPanel`, create the child control,
  bind with a `SliderAttachment`/`ButtonAttachment`/`ParameterAttachment`, and
  feed the new value through `EngineParams`.
- **Different artwork:** all geometry lives in `ui::layout`; the body, face,
  border and title paths are generated from those rectangles, so resizing the
  pedal form is mostly a matter of editing the constants and re-rendering the
  preview screenshots.

## Licence reminders

- Project source: MIT (`LICENSE`).
- oncTom logo: brand asset, not MIT.
- Fonts: SIL OFL 1.1 (`Assets/fonts/OFL-*.txt`).
- JUCE: GPLv3 or commercial licence; see `THIRD_PARTY.md`.
