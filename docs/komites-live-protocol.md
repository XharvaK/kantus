# Komites Live engine protocol, v1

Kantus runs Magenta RealTime 3 in a separate headless process, the Komites Live engine (`engine/komites_live/server.py`). They share audio through a named file mapping and talk through a duplex named pipe of JSON lines. Kantus's side is `src/engine/KomitesEngineClient`; the layout is `src/engine/KomitesShm.h`, and the Python side mirrors it in `engine/komites_live/shm.py`.

## Names and start-up

Kantus picks three names per engine, unique per process and instance:

| | Name | Created by |
|---|---|---|
| Mapping | `Local\KantusKomites-<pid>-<n>` | Kantus (`CreateFileMappingW`, size `sizeof(SharedBlock)`, initialised with `magic`, `version`, `voices`) |
| Input event | `Local\KantusKomites-<pid>-<n>-in` | Kantus (auto-reset) |
| Pipe | `\\.\pipe\kantus-komites-<pid>-<n>` | Kantus (`PIPE_ACCESS_DUPLEX`, byte mode, one instance) |

Then Kantus starts the engine:

```
"<python.exe>" -u "<server.py>" --shm <mapping> --event <event> --pipe <pipe> --voices <n>
    --port-dir <dir> --model-dir <dir> --musiccoca-dir <dir> --cache-dir <dir>
    [--rows 1|2] [--log <file>]
```

- `--rows`: the conditioning rows a voice starts with (1 by default). Since L1 the engine captures both the one-row and the two-row graph for every voice, so `tighterStyle` can switch live; `--rows` only sets where each voice starts.
- `--log`: the engine appends its own log lines (start-up phases, errors with tracebacks, stats) to this file, so a failed start can be read without the pipe.

- **How it starts:** `CREATE_NO_WINDOW | CREATE_SUSPENDED`, assigned to a job object with `JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE`, `HIGH_PRIORITY_CLASS`, then resumed. The engine dies with Kantus, even after a crash.
- **What the engine does at start:** it opens the mapping, the event and the pipe. It checks `magic` and `version`, sets `engineState = loading`, and says so on the pipe.
- **When it's ready:** after loading the model and capturing its CUDA graphs it sets `engineState = ready`.
- **Heartbeat:** the engine bumps `heartbeat` at least every 100 ms. Kantus treats 2 s without a bump as a stall.

## Audio

Each voice has an input ring and an output ring of 32 frames. A frame is 1920 samples of interleaved stereo float32 (40 ms at 48 kHz), plus a 64-byte `FrameHeader`.

**Kantus → engine (input):**
- **Writing:** for stream frame *c* the audio thread writes the audio and the header (`streamFrame = c`, `timelineSample`, `lap`, `epoch`, `flags`), then advances `in.write`. After a block's pushes it calls `SetEvent`.
- **Ring full:** Kantus drops the frame and counts `stats.inDropped`.
- **Reset:** `kFlagReset` on a frame tells the engine to reset that voice's model state first. Kantus sets it after a seek and on play from stop, and bumps `epoch` with it.

**Engine → Kantus (output):**
- **One answer per input frame:** for each input frame the engine writes one output frame. The header echoes `streamFrame`, `timelineSample`, `lap` and `epoch`, and adds `engineMs`. The first output after a reset carries `kFlagReset`.
- **Where it belongs:** the audio answering input frame *c* belongs at stream frame **c + 6** (`kOutputLeadFrames`): the model's 8-frame look-ahead minus the codec's 2 frames.
- **Mapping it:** Kantus keeps the map from stream frames to timeline samples, laps and epochs, and places each frame. It drops frames from an old epoch.
- **Ring full:** the engine drops the frame and counts `stats.outOverrun`.

**Control timing:** a control applied before the engine processes input frame *c* is first heard at stream frame **c + 7** (`kControlLeadFrames`, 280 ms). For a style change on a bar line at stream frame *b*, Kantus sends `"at": b − 7`.

A set sent for a section or lap boundary also carries the engine `epoch` it was computed for. Such a set (with `at >= 0`) is held until that voice processes an input frame whose header `epoch` equals it and whose `streamFrame >= at`. If the voice's frames carry a later epoch first (the player seeked), the set is dropped, never applied, and counted in `stats.voices[].droppedTimedSets`. Sets without `epoch` keep the plain behaviour: held until `at`, then applied.

## Control pipe

One JSON object per line, UTF-8, ending in `\n`.

**Kantus → engine:**

| Message | Meaning |
|---|---|
| `{"op":"hello","protocol":1}` | First line. `protocol` is the shared header's version (`kProtocolVersion` / `PROTOCOL`). The engine answers `{"op":"hello","protocol":1,"engine":"..."}`, or `{"op":"error","message":"The Komites engine is a different version. Update engine/komites_live.","fatal":true}` when the protocol does not match. Kantus treats a missing or mismatched hello as a failed start with that message. |
| `{"op":"set","voice":0,"at":-1, ...fields}` | Change controls. `at` is the input stream frame to apply them before (−1 = now). Fields, all optional: `role` (`"bass"`, `"drums"`, `"other"`, `"bass+drums"`, `"bass+other"`, `"drums+other"`, `"bass+drums+other"`, or `null` for none), `style` (`{"text": "..."}`, `{"tokens": [12 ints]}`, or `{"wav": "path"}`), `tokens` (12 ints, a shortcut for `style:{"tokens":…}` on scheduled sets), `epoch` (see control timing: with `at >= 0`, the set waits for a frame of this epoch and is dropped after a later one), `styleLevels` (1–12, default 6), `cfgStyle` (default 1.4), `cfgAudio` (0.6), `cfgRole` (3.6), `temperature` (1.0), `topK` (30), `logitGuidance` (bool), `mirror` (bool), `tacet` (bool), `seed` (int). A `style` carrying only `text`/`wav` never embeds inline on the control thread: the voice keeps its previous tokens and the engine embeds that style once on its embed thread, applying the tokens when ready. |
| `{"op":"voice","voice":0,"active":true,"generation":3}` | Starts or stops a voice. `generation` (optional, added by Kantus) increments on every release and grant of the slot; when it changes the engine drops pending sets for the voice and resets its controls, live style, window and model state before its next frame. Kantus also empties both rings of the slot on release and grant. Inactive voices' input is not processed. |
| `{"op":"clearTimed","voice":0}` | Drops that voice's pending timed sets (`at >= 0`), keeping untimed sets. Sent when the tempo map, meter map or section markers change under an already-scheduled schedule. |
| `{"op":"set", ...L1 fields}` | Added in L1 (all optional, all in the same `set`): see "L1 control fields" below. |
| `{"op":"embed","id":"...","text":"..."}` or `{"op":"embed","id":"...","wav":"path"}` | Embed a style. The answer is `{"op":"embedded","id":"...","tokens":[12 ints]}`. A failure answers `{"op":"error","id":"...","message":"...","fatal":false}` with the same `id`. |
| `{"op":"imitate","id":"...","in":"path","out":"path","text":"...","role":"drums","pull":[6,3],"cfgStyle":3,"seed":1}` | Play a recording again as the instrument `text` describes (Convert Audio, Generated Audio). Offline, one at a time, on the frame thread, so Kantus releases every voice first and holds them back until the answer. `in` is a wave file at any rate; `out` is written at 48 kHz with the same length and timing. `pull` is how hard each codec level is held to the recording, level 0 first; missing levels are 0. `hits` (optional, for drums) is `[[seconds, MIDI drum note, velocity], ...]`: the engine plays them on a plain synthesised kit and stays close to that instead of `in`. `cfgStyle` and the other `set` controls apply. |
| `{"op":"write","id":"...","in":"path","out":"path","set":{...},"changes":[{"from":9.6,"style":{"tokens":[...]},"tacet":false,"temperature":1.08}]}` | Write a player's part offline (Write This Part), under the same rules as `imitate`. `in` is what the player hears, with a lead-in of at least 240 ms in front; `out` is its answer, each sample where it belongs, so the caller cuts the lead-in off. `set` is a whole `set` message; each change applies further `set` fields, heard from its second of the file on. |
| `{"op":"cancelRender","id":"..."}` | Stops that job. Nothing is answered for it. |
| `{"op":"stats"}` | Asks for a stats line now. |
| `{"op":"quit"}` | Finish and exit. The answer is `{"op":"status","state":"stopped"}`. |

**Engine → Kantus:**

| Message | Meaning |
|---|---|
| `{"op":"status","state":"loading","progress":0.4,"message":"compiling the model"}` | While loading. |
| `{"op":"status","state":"ready","frameMs":29.4,"vramMb":2900,"startSeconds":18.2}` | Ready. |
| `{"op":"stats","frameMs":..,"p95FrameMs":..,"voices":[{"in":..,"out":..,"droppedTimedSets":..}]}` | About every 2 s, and on request. |
| `{"op":"rendering","id":"...","progress":0.42}` | During an `imitate` or `write` job. 0 until the first frame: the first job after a start compiles its graph. |
| `{"op":"rendered","id":"...","out":"path","seconds":21.5}` | The file is written. A failed job answers `error` with its `id` and `fatal:false`. |
| `{"op":"error","message":"...","fatal":true}` | A fatal error also sets `engineState = failed`. Kantus keeps the message in the client status and shows it in the stopped/restarting pill tooltip and the Settings Check line. An embed error also carries the request `id`. |

## L1 control fields

All of them go in `set`, take effect before the input frame `at` names (or the next one), and never reset the voice.

| Field | Meaning | Range, default |
|---|---|---|
| `tighterStyle` | Two conditioning rows (logit guidance) instead of one. Switching moves the voice's state (encoder window, decoder state, KV row 0) into the other graph on the next frame. | bool, false |
| `coarseStyle`, `fineStyle` | Guidance strength below and above `cutoff` RVQ levels (coarse: rhythm and note choice; fine: timbre). Negative leans away from the second row's style (the live input's, or none before it is known), so toward the preset. Used with two rows in guided mode. | −1..1, −0.7 / −0.7 |
| `cutoff` | The RVQ level where coarse ends and fine begins. | 0..12, 3 |
| `styleLink` | Coarse and fine move together: a `set` carrying only one of them sets both. | bool, false |
| `memory` | Temporal dropout of the model's own recent playing (`dad_alpha`): 1 leans on it fully, lower is fresher. | 0.5..1.0, 1.0 |
| `mirror` | Guided mode: sets `coarseStyle` and `fineStyle` both to this value, against a second row conditioned on the live input's own style (embedded from the voice's last 10 s of input about every second, once 8 s have been heard). −1 leans away from what it hears, 0 is the preset alone, +1 copies it; HelloA2A's default −0.7 is the same as Tighter style. Any value other than 0 needs two rows, so the engine turns `tighterStyle` on. Classic mode: at 0.5 or more the style tokens are replaced by the live style's. Before L1 this field was a bool; a bool is read as 0 or 1. | −1..1, 0 |
| `mirrorMode` | `"guided"` (the second row, as above) or `"classic"` (no guidance, one row: at 0.5 or more the style tokens are replaced by the live style's). | `"guided"` |
| `mirrorObeysRole` | The live-style row also carries the role. | bool, false |
| `styleNudge` | Offsets added to the style tokens at levels 1, 2 and 3 ("broad", "medium", "fine"): neighbours of the preset. | three ints 0..1023, [0,0,0] |
| `wander` | Seconds between automatic +1 steps of the finest nudge (the style drifts while it plays); 0 is off. HelloA2A's interval is 1 s. | ≥ 0, 0 |
| `listenFirstFrames` | After the next reset the voice stays silent (`force_silence`) for this many frames while it listens. | ≥ 0, 0 |
| `role: null` | Auto role: the model picks what is missing. | |

The engine reports the live style it hears in `stats`: `"voices":[{..., "liveStyleAge": seconds, "liveStyleTokens": [12 ints]}]`.

## Rules

- **Audio stays out of the pipe.** The pipe never carries audio, and the audio thread never touches the pipe.
- **Rendering never runs the engine.** Export, bounce and freeze play kept takes.
- **Paths come from settings:** the venv, port, weights and caches are configured, never in the repo.
