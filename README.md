# Kantus

An offline-first, native C++20 Digital Audio Workstation (DAW) for Windows 11 x64, built on [Tracktion Engine](https://github.com/Tracktion/tracktion_engine) and [JUCE 9](https://juce.com/) (Direct2D backend) with ASIO support, session players that an AI model plays (**Magenta**), a line you type or speak plain words into, and an integrated AI studio assistant (**Auris**).

## Architecture Overview

- **DAW & Audio Engine (`src/engine/`):** C++20 engine built around Tracktion Engine, JUCE 9.0.5 Direct2D, and the Steinberg ASIO SDK. Supports ASIO and WASAPI audio hardware, VST3 plugin hosting, SFZ/SF2 sample playback, clip editing, chord/marker tracks, and offline rendering (`MIDI C3 = 60`).
- **From an idea to a song (`src/ui/views/StartScreen*`, `src/engine/SongSketch*`):** hum or beatbox, describe it in words, record first, or jam. Kantus finds the tempo, the bar lines and the chords, and a band writes its parts around them.
- **Plain words (`src/engine/Plain*`):** the line at the bottom understands everyday requests by itself, such as "make the bass louder in the chorus", "12 bar blues in A", "add claps in the chorus" or "fade out at the end", and does each as one Undo. What it can't do goes to Auris.
- **Magenta players (`src/engine/Komites*`, `engine/komites_live/`; "Komites" in the code):** each player is an audio track with a role (bass, drums or other) and a sound (one from the list, one of your own, or free text). It writes its part into the song, or plays along live. A headless engine runs Magenta RealTime 3 on the GPU. Live, it answers what the player hears about 240 ms ahead of the beat, through shared-memory audio rings and a JSON control pipe (`docs/komites-live-protocol.md`).
  - A band writes in order: drums, then a bass that hears them, then the rest. When chords, sections or styles change, the bars that no longer fit are marked, and one button writes just those again.
  - Players hear the rest of the song (or named tracks), and with the transport stopped they jam with live input.
  - Every pass can become a take: arm and record for one take per pass or per cycle lap, or keep the last pass afterwards. A jam's last minutes can be kept as an input track and a take.
  - Up to two players live at once, run together as one batched step.
  - The engine and its model are installed separately; Kantus finds them through Magenta > Magenta Settings.
- **Lead-ins (`src/engine/LeadIns*`, `src/dsp/LeadInStage*`):** What happens right before a section: a full stop for a beat, a snare roll, a filter sweep, a cymbal swell or a tape stop, from the section's menu or in words ("build up to the chorus", "stop everything but the vocals before the bridge"). It belongs to the section and moves with it, and no region is changed.
- **Any part on another instrument (`src/engine/AudioImitation*`, `src/engine/MidiSongImport*`):** Magenta plays a recording or a MIDI region again as the instrument you describe, in its own timing: a beatbox becomes a drum kit, a hum a saxophone, a synth bass a fingerstyle one. A dropped MIDI file comes in as a band, each part on its own track with a sound that fits, and songs go out as MIDI with their instruments, levels and sections.
- **Curated Soundbank (`resources/patches/`):** 90 curated `.kpatch` instrument strips, backed by 23 locally fetched open SFZ/SF2 sample libraries and free VST3 instruments (`Surge XT`, `OB-Xf`, `Dexed`, `Shortcircuit XT`).
- **Auris Studio Assistant (`resources/capabilities/`):** Built-in command and MCP control surface (`CommandService`, `McpToolCatalog`) that inspects project state, creates and steers Magenta players (`live.*`), builds chord progressions, and arranges songs.
- **UI & Design System (`src/ui/`):** JUCE Direct2D interface driven by tokens synced from `Norma` (`src/ui/tokens/norma_core.hpp`, `src/ui/tokens/kantus.hpp`).

## Repository Layout

```text
Kantus/
|- src/
|  |- engine/                 # DAW session, Magenta host, plain words, patch/DSP layer
|  |- ui/                     # JUCE 9 Direct2D views, Magenta player tab, Inspector, Norma tokens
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

# Run some of the self-test suites
.\build\KantusTests_artefacts\RelWithDebInfo\KantusTests.exe --self-test --self-test-suite=live-protocol,live-service,live-ui,plain-request,said-and-heard

# Play a backing through the real engine for a minute and report frame times (needs the GPU)
.\build\KantusTests_artefacts\RelWithDebInfo\KantusTests.exe --live-gpu-check --input backing.wav --preset bass_slap --seconds 60

# Render a deterministic headless UI screenshot for visual inspection
.\build\Kantus_artefacts\RelWithDebInfo\Kantus.exe --screenshot build\verify.png
```

## Roadmap Focus

- **Completed:** Tracktion Engine + ASIO + JUCE 9 Direct2D foundation, open SFZ/SF2 + VST3 soundbank, audio to MIDI, and Magenta: players that write their parts or play live, takes, Jam, a style for each section, converting takes to MIDI, and a hum that becomes a song with a band. Everyday requests in plain words, and Auris for the rest.
- **Up Next:** hands-on testing in real sessions, and the fixes it brings.

## Licensing

- **Tracktion Engine** (`Tracktion/tracktion_engine`): GPLv3+
- **JUCE 9** (Direct2D UI & host framework): AGPLv3
- **Steinberg ASIO SDK** (`audiosdk/asio`): GPLv3
- **Locally fetched SFZ/SF2 packs and VST3 essentials:** Subject to each upstream library or vendor license as documented in `scripts/fetch-content.ps1` and `scripts/install-essentials.ps1`.
