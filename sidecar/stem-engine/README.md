# Kantus stem engine (Demucs sidecar)

Separates an audio file into 2, 4 or 6 stems with [Demucs](https://github.com/adefossez/demucs)
and PyTorch. Kantus starts it as a child process, speaks line-based JSON over
stdin/stdout, and never opens a network port.

Python is not bundled with Kantus. Run `setup.ps1` once.

## Setup

```powershell
cd sidecar\stem-engine
powershell -ExecutionPolicy Bypass -File .\setup.ps1
```

The script creates `.venv`, installs the **CUDA build** of PyTorch from the
official index (`https://download.pytorch.org/whl/cu124` by default), then
installs `requirements.txt`. Override the index when the machine needs another
CUDA build:

```powershell
.\setup.ps1 -TorchIndex https://download.pytorch.org/whl/cu126
```

Check the result:

```powershell
.\.venv\Scripts\python.exe -c "import torch; print(torch.__version__, torch.cuda.is_available())"
```

No API keys, tokens or other secrets are used anywhere.

## Protocol

One JSON object per line, in both directions. Stdout is reserved for protocol
events; diagnostics go to the events themselves.

| Command | Meaning |
|---|---|
| `{"cmd":"ping"}` | Health check. Replies `pong`. |
| `{"cmd":"load","model":"htdemucs"}` | Load a model to the GPU (or CPU). |
| `{"cmd":"separate","input":"...wav","output":"...dir","preset":"4stems","model":"htdemucs"}` | Separate one file into `output`. |
| `{"cmd":"unload"}` | Drop the model and call `torch.cuda.empty_cache()`. |
| `{"cmd":"quit"}` | Unload, reply `bye`, exit. |

| Event | Meaning |
|---|---|
| `{"event":"progress","value":0.0..1.0,"label":"..."}` | Coarse stage progress. |
| `{"event":"loaded","model":"...","device":"cuda","gpu":true,"message":"..."}` | The model is ready. `message` explains a CPU fallback. |
| `{"event":"done","stems":["drums",...],"files":["C:\\...\\drums.wav",...],"device":"cuda","gpu":true}` | Finished. Files are 32-bit float WAV. |
| `{"event":"error","message":"..."}` | A command failed. The process stays alive for the next command. |
| `{"event":"pong"}`, `{"event":"unloaded"}`, `{"event":"bye"}` | Command acknowledgements. |

Malformed JSON, missing fields, unknown commands and unreadable inputs produce
an `error` event and do not kill the process.

`torch` and `demucs` are imported only on `load` or the first `separate`, never
at startup, so `--selftest` and CI work on a machine without Python packages.

## Presets and models

| Preset | Stems | Model used |
|---|---|---|
| `2stems` | `vocals`, `no_vocals` | `htdemucs` or `htdemucs_ft`, summed like `demucs --two-stems vocals` |
| `4stems` | `drums`, `bass`, `other`, `vocals` | `htdemucs` or `htdemucs_ft` |
| `6stems` | `drums`, `bass`, `other`, `vocals`, `guitar`, `piano` | `htdemucs_6s` (the only 6-source Demucs model) |

Kantus sends `htdemucs_6s` for the 6-stem preset regardless of the requested
model; `htdemucs_ft` has no 6-source variant.

## GPU lifecycle (binding Kantus rule)

Kantus starts the sidecar and loads the model **only on the first Split Stems
click**. While the stem panel is open the model stays resident. After the panel
closes, Kantus keeps it resident for **5 minutes**; any reuse or reopening in
that window cancels the timer. When the timer fires Kantus sends `unload` and
`quit` and terminates the process, which is the guaranteed way to free VRAM.
There is no load and unload per job.

If CUDA is missing, the sidecar falls back to CPU and says why in the `loaded`
event (`message`). If CUDA runs out of memory it retries once on CPU and reports
that too.

## Running by hand

```powershell
.\.venv\Scripts\python.exe .\stem_engine.py
{"cmd":"ping"}
{"cmd":"separate","input":"C:\\Music\\mix.wav","output":"C:\\Music\\stems","preset":"4stems","model":"htdemucs"}
{"cmd":"quit"}
```

Windows note: JUCE's `ChildProcess` can read a child's stdout but cannot write
to its stdin. Kantus therefore starts the sidecar with `--control <file>` and
appends the same JSON lines to that file; the parser and framing are identical.
The stdin protocol above is the canonical one for manual and CI use.

`--selftest` exercises framing and command handling with a stub backend and
proves no torch import happens:

```powershell
python .\stem_engine.py --selftest
```

`--idle-timeout SECONDS` is an optional safety exit in control-file mode. Kantus
leaves it at 0 because it owns the 5-minute rule.
