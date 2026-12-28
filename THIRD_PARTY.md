# Third-party components and licences

Reverbe is original source code released under the MIT Licence (see
[LICENSE](LICENSE)). It uses the following third-party components and brand
assets.

| Component | Version | Licence | Where it lives | Notes |
| --- | --- | --- | --- | --- |
| [JUCE](https://juce.com/) | 9.0.7 | Dual licence: GPLv3 or commercial JUCE licence | Not vendored. Located through `JUCE_DIR` or fetched by CMake `FetchContent`. | The plug-in links JUCE audio, GUI and plug-in client modules. Distributing binaries requires compliance with a JUCE licence (GPLv3 or a commercial licence). |
| [Barlow Condensed](https://github.com/jpt/barlow) | Medium, SemiBold | SIL Open Font License 1.1 | `Assets/fonts/BarlowCondensed-*.ttf` | Copyright 2017 The Barlow Project Authors. Full licence text: `Assets/fonts/OFL-Barlow.txt`. |
| [Quicksand](https://fonts.google.com/specimen/Quicksand) | Medium, Bold | SIL Open Font License 1.1 | `Assets/fonts/Quicksand_*.ttf` | Copyright 2011 The Quicksand Project Authors. Full licence text: `Assets/fonts/OFL-Quicksand.txt`. |
| oncTom brand logo | — | oncTom brand asset, not open source | `Assets/onctom_logo.png` | Supplied oncTom Audio logo used on the front plate and as the plug-in icon. |

## JUCE licence summary

JUCE is available under the GNU General Public License version 3 (or later)
or under a commercial licence from Raw Material Software. This repository does
not include JUCE source code. If you clone or fetch JUCE to build Reverbe, your
use of JUCE is governed by the licence you hold with Raw Material Software:

- <https://juce.com/legal/>
- <https://github.com/juce-framework/JUCE/blob/master/LICENSE.md>

The source code in this repository is MIT-licensed; that does not change the
licence terms of JUCE or of the bundled fonts.

## Fonts

The font files are unmodified copies of the upstream releases. Their OFL
licence texts are included next to the fonts so that redistributors can ship
them with the binary:

- `Assets/fonts/OFL-Barlow.txt`
- `Assets/fonts/OFL-Quicksand.txt`

## Trademarks

Reverbe is an original product name and does not use the names, logos or
trade dress of any third-party pedal manufacturer. The visual design is an
original interpretation of the compact, powder-coated reverb pedal form
factor.
