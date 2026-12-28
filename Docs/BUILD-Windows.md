# Building Reverbe on Windows

Reverbe builds 64-bit VST3 and Standalone targets on Windows 10/11.

## 1. Prerequisites

- **Visual Studio 2022** (Community or Build Tools) with the *Desktop
  development with C++* workload and a Windows 10/11 SDK.
- **CMake 3.22 or newer** (bundled with Visual Studio or from cmake.org).
- **Git for Windows** (needed only if CMake fetches JUCE).
- **Ninja** for the `release` and `dev` presets. Install with
  `winget install Ninja-build.Ninja`, or use the `windows` Visual Studio
  preset instead.

Open a **Developer PowerShell for VS 2022** so that `cl`, `cmake`, `git` and
`ninja` are on `PATH`.

## 2. Get the source and JUCE

```powershell
git clone <your-fork-or-repo-url> Reverbe
Set-Location Reverbe

# Optional local JUCE checkout
git clone --branch 9.0.7 --depth 1 https://github.com/juce-framework/JUCE.git "$HOME\JUCE"
```

CMake uses `JUCE_DIR`, then `%USERPROFILE%\JUCE`, and otherwise downloads JUCE
9.0.7 via `FetchContent`.

## 3. Build

```powershell
# Release: VST3 + Standalone (Ninja + MSVC)
.\Scripts\build-windows.ps1

# Debug + tests
.\Scripts\build-windows.ps1 -Preset dev

# Visual Studio 17 2022 solution, Release
.\Scripts\build-windows.ps1 -Preset windows

# Explicit JUCE location
.\Scripts\build-windows.ps1 -Preset release -JuceDir C:\JUCE
```

If PowerShell blocks the script for the session:

```powershell
powershell -ExecutionPolicy Bypass -File .\Scripts\build-windows.ps1
```

Direct CMake invocation from a Developer PowerShell:

```powershell
$env:JUCE_DIR = "$HOME\JUCE"       # optional
cmake --preset release
cmake --build --preset release --parallel
```

Expected artefacts for the Ninja presets:

| Target | Location |
| --- | --- |
| VST3 | `build\release\Reverbe_artefacts\Release\VST3\Reverbe.vst3` |
| Standalone | `build\release\Reverbe_artefacts\Release\Standalone\Reverbe.exe` |

The `windows` preset uses the Visual Studio generator; its artefacts land under
`build\windows\Reverbe_artefacts\Release\`.

## 4. Run the tests

```powershell
.\Scripts\build-windows.ps1 -Preset dev
ctest --preset dev --output-on-failure

# Direct
.\build\dev\ReverbeTests_artefacts\Debug\ReverbeTests.exe
```

## 5. Install

Copy the VST3 bundle to the system VST3 folder (administrator PowerShell) or
to the per-user folder:

```powershell
# All users
Copy-Item -Recurse -Force `
  .\build\release\Reverbe_artefacts\Release\VST3\Reverbe.vst3 `
  "C:\Program Files\Common Files\VST3\"

# Current user
Copy-Item -Recurse -Force `
  .\build\release\Reverbe_artefacts\Release\VST3\Reverbe.vst3 `
  "$env:LOCALAPPDATA\Programs\Common\VST3\"
```

Rescan plug-ins in your DAW, or run the standalone executable directly:

```powershell
.\build\release\Reverbe_artefacts\Release\Standalone\Reverbe.exe
```

## 6. Regenerate the documentation screenshots

```powershell
.\Scripts\build-windows.ps1 -Preset dev
.\build\dev\ReverbePreview_artefacts\Debug\ReverbePreview.exe Docs\screenshot.png 1.5
.\build\dev\ReverbePreview_artefacts\Debug\ReverbePreview.exe Docs\screenshot-spring.png 1.5 --spring --amount 7.5
.\build\dev\ReverbePreview_artefacts\Debug\ReverbePreview.exe Docs\screenshot-plate.png 1.5 --plate --amount 5.0
.\build\dev\ReverbePreview_artefacts\Debug\ReverbePreview.exe Docs\screenshot-bypass.png 1.5 --bypass
```

## Troubleshooting

| Symptom | Fix |
| --- | --- |
| `cl` is not recognised | Start the **Developer PowerShell for VS 2022**, not a regular PowerShell window. |
| Ninja is not found | `winget install Ninja-build.Ninja`, reopen the terminal, or use `-Preset windows`. |
| CMake cannot find JUCE or download fails | Clone JUCE 9.0.7 locally and pass `-JuceDir C:\JUCE`. |
| Host does not see the plug-in | Make sure the whole `Reverbe.vst3` folder (not only the `.vst3` DLL inside) is in a scanned VST3 directory, then rescan. |
| Preview tool cannot create the editor | Run it from a desktop session, not a service session without a window station. |
| Stale build after updating Visual Studio | Delete only the affected folder, e.g. `Remove-Item -Recurse -Force build\dev`, and configure again. |
