# Kantus Development Guide

## Stack & Licensing
- **Language:** C++20 (MSVC Build Tools / Ninja / CMake)
- **Audio & DAW Engine:** `Tracktion/tracktion_engine` (GPLv3+)
- **UI & Audio/Plugin Host Framework:** JUCE 9.0.5 Direct2D backend (AGPLv3)
- **Low-Latency Audio Driver SDK:** Steinberg ASIO SDK (`audiosdk/asio`, GPLv3)
- **Target OS & Hardware Baseline:** Windows 11 x64, MOTU M2 (ASIO / WASAPI), RØDE PodMic, Novation Launchkey Mini Mk3

## Design System (Norma)
- UI design tokens and rules live in `c:\Users\Xharv\Projects\Norma` on branch `kantus` (`norma/profiles/kantus.md`, `norma/tokens/themes/kantus.tokens.json`).
- **Never hardcode literal colors, font sizes, spacing, or radii in C++ UI code.** Sync generated headers from Norma via:
  ```powershell
  powershell -ExecutionPolicy Bypass -File scripts/sync-tokens.ps1
  ```
- Consumes `src/ui/tokens/norma_core.hpp` and `src/ui/tokens/kantus.hpp`.
- Every UI pass must render `--screenshot <path>` and inspect the image against `c:\Users\Xharv\Projects\Norma\norma\patterns\detail-pass.md`.

## Build & Verify
```powershell
powershell -ExecutionPolicy Bypass -File scripts/fetch-deps.ps1
powershell -ExecutionPolicy Bypass -File scripts/sync-tokens.ps1
powershell -ExecutionPolicy Bypass -File scripts/build.ps1
```
Run CLI hardware and visual checks:
```powershell
.\build\Kantus_artefacts\RelWithDebInfo\Kantus.exe --list-devices
.\build\Kantus_artefacts\RelWithDebInfo\Kantus.exe --screenshot build\verify.png
```
