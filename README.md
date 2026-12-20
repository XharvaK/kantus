# Kantus

An offline-first, native C++20 Digital Audio Workstation (DAW) for Windows 11 x64, built on [Tracktion Engine](https://github.com/Tracktion/tracktion_engine) and [JUCE 9](https://juce.com/) (Direct2D backend) with ASIO support, live model-driven session players (**Komites Live**), and an integrated AI studio assistant (**Auris**).

## Architecture Overview

- **DAW & Audio Engine (`src/engine/`):** C++20 engine built around Tracktion Engine, JUCE 9.0.5 Direct2D, and the Steinberg ASIO SDK. Supports ASIO and WASAPI audio hardware, VST3 plugin hosting, SFZ/SF2 sample playback, clip editing, chord/marker tracks, and offline rendering (`MIDI C3 = 60`).
- **Komites Live (`src/engine/Komites*`, `engine/komites_live/`):** session players that play audio live. Each player is an audio track with a role (bass, drums or other) and a style (a preset or free text). A headless engine runs Magenta RealTime 3 on the GPU and answers what the player hears about 240 ms ahead of the beat, through shared-memory audio rings and a JSON control pipe (`docs/komites-live-protocol.md`).
  - Players hear the rest of the song (or named tracks), and with the transport stopped they jam with live input.
  - Every pass can become a take: arm and record for one take per pass or per cycle lap, or keep the last pass afterwards. A jam's last minutes can be kept as an input track and a take.
  - Up to two players live at once, run together as one batched step.
  - The engine and its model are installed separately; Kantus finds them through its Komites Live settings page.
- **Curated Soundbank (`resources/patches/`):** 90 curated `.kpatch` instrument strips, backed by 23 locally fetched open SFZ/SF2 sample libraries and free VST3 instruments (`Surge XT`, `OB-Xf`, `Dexed`, `Shortcircuit XT`).
- **Auris Studio Assistant (`resources/capabilities/`):** Built-in command and MCP control surface (`CommandService`, `McpToolCatalog`) that inspects project state, creates and steers Komites players (`live.*`), builds chord progressions, and arranges songs.
- **UI & Design System (`src/ui/`):** JUCE Direct2D interface driven by tokens synced from `Norma` (`src/ui/tokens/norma_core.hpp`, `src/ui/tokens/kantus.hpp`).

## Repository Layout

```text
Kantus/
|- src/
|  |- engine/                 # DAW session, Komites Live host, patch/DSP layer
|  |- ui/                     # JUCE 9 Direct2D views, Komites player tab, Inspector, Norma tokens
|  |- tests/                  # Automated self-test suites (--self-test --self-test-suite=<names>)
|- resources/
|  |- patches/                # 90 curated .kpatch mixer + instrument strips
|  |- capabilities/           # Auris assistant skills, personas, and command workflows
|- scripts/                   # Dependency fetchers, token sync, content fetchers, build & QA scripts
|- third_party/               # Local third-party checkouts (populated by scripts/fetch-deps.ps1)
```

## Windows 11 Build & Quick Start

**Prerequisites:** Windows 11 x64, MSVC Build Tools (vcvars64.bat), CMake, Ninja, PowerShell 5.1+, and Git.

1. **Fetch core engine dependencies** (JUCE 9.0.5, Tracktion Engine, Steinberg ASIO SDK):
   ```powershell
   powershell -ExecutionPolicy Bypass -File scripts\fetch-deps.ps1
   ```

2. **Build `Kantus.exe` and the self-tests** (defaults to `RelWithDebInfo` in `build\`; leave out `-Tests` to build only the app):
   ```powershell
   powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Tests
   ```

3. **Optional - Fetch local open SFZ/SF2 content and free VST3 essentials:**
   ```powershell
   powershell -ExecutionPolicy Bypass -File scripts\fetch-content.ps1 -DryRun
   powershell -ExecutionPolicy Bypass -File scripts\fetch-content.ps1
   powershell -ExecutionPolicy Bypass -File scripts\install-essentials.ps1 -DryRun
   ```
   SFZ/SF2 packs are downloaded from their official vendor/GitHub sources into `%USERPROFILE%\Documents\Kantus\Content` and are not committed to the repository.

4. **Optional - Sync UI tokens** (when modifying tokens in the sibling `Norma` repository):
   ```powershell
   powershell -ExecutionPolicy Bypass -File scripts\sync-tokens.ps1
   ```

## CLI & Automated Verification

After building, run hardware, UI, and self-test checks from the repository root:

```powershell
# List ASIO and WASAPI audio devices + MIDI ports
.\build\Kantus_artefacts\RelWithDebInfo\Kantus.exe --list-devices

# Scan installed VST3 plugins
.\build\Kantus_artefacts\RelWithDebInfo\Kantus.exe --scan-vst3

# Run the Komites Live self-test suites
.\build\KantusTests_artefacts\RelWithDebInfo\KantusTests.exe --self-test --self-test-suite=live-protocol,live-timing,live-service,live-capture,live-jam,live-ui

# Play a backing through the real engine for a minute and report frame times (needs the GPU)
.\build\KantusTests_artefacts\RelWithDebInfo\KantusTests.exe --live-gpu-check --input backing.wav --preset bass_slap --seconds 60

# Render a deterministic headless UI screenshot for visual inspection
.\build\Kantus_artefacts\RelWithDebInfo\Kantus.exe --screenshot build\verify.png
```

## Roadmap Focus

- **Completed:** Tracktion Engine + ASIO + JUCE 9 Direct2D foundation, open SFZ/SF2 + VST3 soundbank, audio to MIDI, and Komites Live: live players with takes, Jam, two players at once, section styles, Auris steering, converting takes to MIDI, and Song Sketch: a hum becomes a song with a live band.
- **Up Next:** hands-on testing in real sessions, and the fixes it brings.

## Licensing

- **Tracktion Engine** (`Tracktion/tracktion_engine`): GPLv3+
- **JUCE 9** (Direct2D UI & host framework): AGPLv3
- **Steinberg ASIO SDK** (`audiosdk/asio`): GPLv3
- **Locally fetched SFZ/SF2 packs and VST3 essentials:** Subject to each upstream library or vendor license as documented in `scripts/fetch-content.ps1` and `scripts/install-essentials.ps1`.
