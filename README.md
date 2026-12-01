# Kantus

An offline-first, native C++20 Digital Audio Workstation (DAW) for Windows 11 x64, built on [Tracktion Engine](https://github.com/Tracktion/tracktion_engine) and [JUCE 9](https://juce.com/) (Direct2D backend) with ASIO support, procedural session musicians (**Komites**), a multi-genre reference databank (**Exempla**), and an integrated AI studio assistant (**Auris**).

## Architecture Overview

- **DAW & Audio Engine (`src/engine/`):** C++20 engine built around Tracktion Engine, JUCE 9.0.5 Direct2D, and the Steinberg ASIO SDK. Supports ASIO and WASAPI audio hardware, VST3 plugin hosting, SFZ/SF2 sample playback, clip editing, chord/marker tracks, and offline rendering (`MIDI C3 = 60`).
- **Komites (Procedural Session Players):** Offline, coordinate-keyed deterministic virtual players (`Drummer`, `Bass Player`, `Keyboard Player`, `Synth Player`) controlled via `DrummerGenerator`, `BassGenerator`, `KeysGenerator`, `SynthPlayerGenerator`, `BandContext`, `PlayerController`, and `SessionPlayerPatch`.
  - Editing a region at bar 12 never mutates bar 4: every note, fill, and groove offset derives deterministically from clip coordinates, chord/meter context, and explicit seeds.
  - Across core styles and the Exempla catalog, Komites currently wires **832 styles**: 227 Drums, 227 Bass, 227 Keys, and 151 Synth cards.
- **Exempla (`resources/exempla/`):** Structured musicological reference databank spanning **26 genres**, **227 styles**, and **10 instrument families**.
  - Wired into Komites today: Drums, Bass, Keys, Synth.
  - Indexed in Exempla for upcoming waves: Guitar (179), Percussion (177), Lead (227), Voices (165), Horns (121), Strings (112).
  - Includes empirical dataset registries in `resources/exempla/_datasets/`.
- **Curated Soundbank (`resources/patches/`):** 88 curated `.kpatch` instrument strips paired automatically with Komites styles via `SessionPlayerPatch`, backed by 23 locally fetched open SFZ/SF2 sample libraries and free VST3 instruments (`Surge XT`, `OB-Xf`, `Dexed`, `Shortcircuit XT`).
- **Auris Studio Assistant (`resources/capabilities/`):** Built-in command and MCP control surface (`CommandService`, `McpToolCatalog`) that inspects project state, steers Komites parameters, builds chord progressions, and arranges full multi-section songs (`player.insertPerMarker`).
- **UI & Design System (`src/ui/`):** JUCE Direct2D interface driven by tokens synced from `Norma` (`src/ui/tokens/norma_core.hpp`, `src/ui/tokens/kantus.hpp`).

## Repository Layout

```text
Kantus/
|- src/
|  |- engine/                 # DAW session, Komites generators, Exempla loader, patch/DSP layer
|  |- ui/                     # JUCE 9 Direct2D views, Komites editor, Inspector, Norma tokens
|  |- tests/                  # Automated self-test suites (--self-test-players, etc.)
|- resources/
|  |- exempla/                # 26-genre musicological databank (playbook.json, figures.md, sources.md)
|  |- patches/                # 88 curated .kpatch mixer + instrument strips
|  |- capabilities/           # Auris assistant skills, personas, and command workflows
|- scripts/                   # Dependency fetchers, token sync, content fetchers, build & QA scripts
|- deps/                      # Local third-party checkouts (populated by scripts/fetch-deps.ps1)
```

## Windows 11 Build & Quick Start

**Prerequisites:** Windows 11 x64, MSVC Build Tools (vcvars64.bat), CMake, Ninja, PowerShell 5.1+, and Git.

1. **Fetch core engine dependencies** (JUCE 9.0.5, Tracktion Engine, Steinberg ASIO SDK):
   ```powershell
   powershell -ExecutionPolicy Bypass -File scripts\fetch-deps.ps1
   ```

2. **Build `Kantus.exe`** (defaults to `RelWithDebInfo` in `build\`):
   ```powershell
   powershell -ExecutionPolicy Bypass -File scripts\build.ps1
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

# Run the Komites, Exempla, Odd-Meter, and Capability self-test suite
.\build\Kantus_artefacts\RelWithDebInfo\Kantus.exe --self-test-players

# Render a deterministic headless UI screenshot for visual inspection
.\build\Kantus_artefacts\RelWithDebInfo\Kantus.exe --screenshot build\verify.png

# Render the multi-genre audio showcase WAV pack (requires fetched SFZ content)
.\build\Kantus_artefacts\RelWithDebInfo\Kantus.exe --render-listening-pack
```

## Roadmap Focus

- **Completed:** Tracktion Engine + ASIO + JUCE 9 Direct2D foundation, Komites (`Drummer`, `Bass`, `Keys`, `Synth`), Exempla 832-style integration, multi-section Auris song workflows, and open SFZ/SF2 + VST3 soundbank wiring.
- **Up Next:** Exempla v2 empirical groove/articulation upgrades, additional Komites players (Guitar, Percussion, Strings, Horns), and **Audio-to-MIDI / Hum-to-MIDI** (recording or humming a melody or rhythm and generating a locked full-band arrangement).

## Licensing

- **Tracktion Engine** (`Tracktion/tracktion_engine`): GPLv3+
- **JUCE 9** (Direct2D UI & host framework): AGPLv3
- **Steinberg ASIO SDK** (`audiosdk/asio`): GPLv3
- **Locally fetched SFZ/SF2 packs and VST3 essentials:** Subject to each upstream library or vendor license as documented in `scripts/fetch-content.ps1`, `scripts/install-essentials.ps1`, and `resources/exempla/_datasets/`.
