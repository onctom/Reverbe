# Reverbe User Guide

Reverbe is a compact stereo reverb pedal in plug-in form. It keeps the
interaction simple – one Reverb knob, one three-position mode switch and one
footswitch – while offering three distinct reverb voices under the hood.

## The interface

| Area | Control | Notes |
| --- | --- | --- |
| Upper left | **Spring / Hall / Plate switch** | Three-position chrome switch. The active mode is underlined in cyan. Click the top, middle or bottom of the slot, drag the bat, or use the mouse wheel. With keyboard focus, use the arrow keys or Space. |
| Upper right | **Reverb knob** | Fluted black knob with a ring of tick marks. Drag vertically, use the mouse wheel, or double-click to reset to 50 %. |
| Centre | **Status lamp** | Red jewel lamp. It glows when the effect is active and goes dark when the pedal is bypassed. |
| Lower centre | **Footswitch** | Chrome hex-nut footswitch. Click to toggle between Active and Bypassed. |
| Bottom | **oncTom logo** | Brand mark on the front plate. |

### Window size

Reverbe opens at a comfortable **450 × 650 px** rather than filling the screen.
Drag the bottom-right corner to resize; the aspect ratio is locked. The window
can range from 360 × 520 px up to 900 × 1300 px and the artwork is vector drawn,
so it stays sharp at every size.

## Controls

### Reverb (0 – 10, default 5)

The Reverb knob sets how much of the reverb tank is mixed with the dry signal.

- **0** – completely dry; output is identical to input (below the safety
  limiter knee).
- **1 – 3** – a hint of room around the source.
- **4 – 6** – clear, usable ambience; the default 5 is a balanced starting
  point.
- **7 – 9** – obvious reverb with a long, deep tail.
- **10** – full wash with the wet signal louder than the dry.

The dry signal always remains in the mix, so the pedal never sounds like it has
lost the note attack. Internally the knob drives both the wet level and a small
dry trim so that high settings stay balanced. The display value is a percentage
of the knob travel (0–100 %).

### Mode switch

The three voices are arranged from top to bottom on the pedal.

| Position | Voice | Character | Typical uses |
| --- | --- | --- | --- |
| Top | **Spring** | Short, lively tank-style decay with a mid-forward, slightly nasal tone, dispersed input and audible movement. | Blues, surf, roots rock, guitar solos that need character without a huge wash. |
| Middle | **Hall** (default) | Long, lush concert-hall decay with a 24 ms pre-delay and wide stereo spread. Smooth and deep. | Pads, ambient guitar, vocals, synth leads, ballads. |
| Bottom | **Plate** | Bright, dense studio-plate character with fast input diffusion, short pre-delay and a polished top end. | Drums, percussion, lead vocals, classic plate-style pop productions. |

Changing mode while audio is running is smoothed over roughly 30 ms, so it can
be automated or ridden live without harsh clicks. Because each voice uses a
different decay time and colour, switching mode while holding a chord produces
a natural, audible morph.

### Footswitch (Active / Bypassed)

Click the chrome footswitch to engage or bypass the effect. The red lamp shows
the current state:

- **Lamp glowing red** – effect active.
- **Lamp dark** – true bypass; the dry input passes through untouched.

Bypass is crossfaded over 10 ms to avoid clicks. Once the crossfade finishes,
the output is bit-for-bit identical to the input. The footswitch is linked to
the host bypass parameter, so using a DAW's own bypass button, automating
bypass, or clicking the pedal all stay in sync and light the same lamp.

## Signal flow in plain language

1. The dry input is DC-protected and gently band-limited according to the
   selected voice.
2. It passes through a short pre-delay (2 ms Spring, 24 ms Hall, 8 ms Plate)
   and a chain of four allpass diffusers that smear transients into a dense
   wash.
3. Eight parallel damped comb filters with tuned, slowly modulated delays build
   the tail. High frequencies decay faster inside each feedback loop, giving
   the natural darkening of a real reverb tail.
4. The summed wet signal is filtered again to finish the voice's tone, then
   mixed with the dry signal according to the Reverb knob.
5. A soft limiter above −0.5 dBFS prevents extreme settings from clipping.
   Bypass crossfades this processed path with the untouched dry input.

The four voices differ in delay lengths, target decay time (RT60), damping,
pre-delay, band-limiting, modulation depth and rate. See
[ARCHITECTURE.md](ARCHITECTURE.md) for the engineering details.

## Host automation

All three controls are exposed to the host:

| Parameter | ID | Type | Range / values | Default |
| --- | --- | --- | --- | --- |
| **Reverb** | `amount` | Float | 0 – 10 (displayed 0 – 100 %) | 5 |
| **Mode** | `mode` | Choice | Spring, Hall, Plate | Hall |
| **Bypass** | `bypass` | Bool | Active / Bypassed | Active |

The **Bypass** parameter is returned from `AudioProcessor::getBypassParameter()`,
so it works as a native host bypass control. Mode changes and Reverb changes
are smoothed inside the DSP, making them safe targets for automation lanes.

## Installation

Build artefacts are produced by the presets in the project root. Typical
install locations:

| Format | Platform | User folder |
| --- | --- | --- |
| VST3 | Linux | `~/.vst3` |
| VST3 | macOS | `~/Library/Audio/Plug-Ins/VST3` |
| VST3 | Windows | `%LOCALAPPDATA%\Programs\Common\VST3` or `C:\Program Files\Common Files\VST3` |
| AU | macOS | `~/Library/Audio/Plug-Ins/Components` |
| LV2 (optional) | Linux | `~/.lv2` |
| Standalone | All | Run the built application in place |

After copying the plug-in, rescan your plug-in folder in the DAW. On macOS,
`killall -9 AudioComponentRegistrar` forces the AU cache to refresh.

See the platform build guides for exact commands:

- [Linux](BUILD-Linux.md)
- [macOS](BUILD-macOS.md)
- [Windows](BUILD-Windows.md)

## Tips and suggested settings

| Sound | Mode | Reverb | Why |
| --- | --- | --- | --- |
| Subtle spring for a clean guitar | Spring | 3 – 4 | Adds character and a little wobble without washing out the pick attack. |
| Ambient swell | Hall | 8 – 10 | Long decay and pre-delay let chords bloom behind the dry signal. |
| Lead vocal polish | Plate | 5 – 7 | Dense, bright tail sits around a voice without a cavernous sound. |
| Drum room / snare | Plate | 3 – 5 | Fast diffusion glues hits together; keep the amount moderate. |
| Big ballad guitar | Hall | 6 – 7 | Lush tail with enough dry signal to keep strumming clear. |
| Organ or synth pad | Spring | 7 – 9 | Pushes the tank voice into obvious, vocal resonance. |

## Troubleshooting

| Problem | Suggestion |
| --- | --- |
| No effect is audible | Check the lamp. If it is dark, click the footswitch or set Bypass to Active. Make sure Reverb is above 0. |
| Sound is too washy | Lower the Reverb knob, or switch from Hall to Plate or Spring. |
| Click when automating bypass | Use the host Bypass parameter rather than bypassing at the plug-in container; the built-in crossfade is 10 ms. |
| Tooltip does not appear | Tooltips appear after hovering a control for about 0.65 s. Some hosts disable plug-in tooltips in sandboxed windows. |
| Window too large or small | Resize the bottom-right corner. The aspect ratio is fixed at 720:1040. |
| Plug-in not listed in DAW | Confirm the whole `.vst3`, `.component` or `.lv2` bundle was copied, then perform a full rescan. |
