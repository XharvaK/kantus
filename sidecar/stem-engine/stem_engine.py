#!/usr/bin/env python3
"""Kantus Demucs stem separation sidecar.

Protocol: one JSON object per line on stdin and stdout. No network port.
Commands:
    {"cmd": "ping"}
    {"cmd": "load", "model": "htdemucs"}
    {"cmd": "separate", "input": "...wav", "output": "...dir",
     "preset": "2stems|4stems|6stems", "model": "htdemucs|htdemucs_ft"}
    {"cmd": "unload"}
    {"cmd": "quit"}

Events:
    {"event": "pong", "protocol": 1}
    {"event": "loaded", "model": "...", "device": "cuda|cpu", "gpu": true,
     "message": "why CPU was chosen, if it was"}
    {"event": "progress", "value": 0.0..1.0, "label": "..."}
    {"event": "done", "stems": ["vocals", ...], "files": ["C:\\...\\vocals.wav", ...],
     "model": "...", "device": "cuda|cpu", "gpu": true, "samplerate": 44100}
    {"event": "error", "message": "..."}
    {"event": "unloaded"}
    {"event": "bye"}

The sidecar deliberately imports torch and demucs only inside load() (or the
first separate), never at module import, so `--selftest` and CI need neither.

Windows note: juce::ChildProcess can only read a child's stdout; it cannot
write to its stdin. The C++ client therefore passes `--control <file>` and
appends the same JSON lines to that file. The canonical stdin/stdout protocol
and the control-file protocol share one parser and one line framing.
"""

from __future__ import annotations

import argparse
import json
import math
import os
import sys
import tempfile
import time
import traceback
import wave
from pathlib import Path
from typing import Any, Callable, Optional

PROTOCOL_VERSION = 1

VALID_MODELS = ("htdemucs", "htdemucs_ft", "htdemucs_6s")
REQUESTABLE_MODELS = ("htdemucs", "htdemucs_ft")

# Demucs source order. The 2-stem preset mirrors `demucs --two-stems vocals`.
PRESET_STEMS = {
    "2stems": ("vocals", "no_vocals"),
    "4stems": ("drums", "bass", "other", "vocals"),
    "6stems": ("drums", "bass", "other", "vocals", "guitar", "piano"),
}

PRESET_ALIASES = {
    "2": "2stems",
    "2stem": "2stems",
    "4": "4stems",
    "4stem": "4stems",
    "6": "6stems",
    "6stem": "6stems",
}


class ProtocolError(Exception):
    """A command was valid JSON but cannot be executed as written."""


def normalise_preset(value: Any) -> str:
    preset = str(value or "").strip().lower()
    preset = PRESET_ALIASES.get(preset, preset)
    if preset not in PRESET_STEMS:
        raise ProtocolError(
            'unknown preset "%s" (expected 2stems, 4stems or 6stems)' % value
        )
    return preset


def normalise_model(value: Any) -> str:
    model = str(value or "htdemucs").strip().lower()
    if model not in REQUESTABLE_MODELS:
        raise ProtocolError(
            'unknown model "%s" (expected htdemucs or htdemucs_ft)' % value
        )
    return model


def resolve_model_for_preset(preset: str, model: str) -> str:
    """6 stems only exists on htdemucs_6s; 2 and 4 stems use the requested model."""
    if preset == "6stems":
        return "htdemucs_6s"
    return normalise_model(model)


def emit_json(event: dict[str, Any]) -> None:
    sys.stdout.write(json.dumps(event, ensure_ascii=False) + "\n")
    sys.stdout.flush()


# ---------------------------------------------------------------------------
# Backends
# ---------------------------------------------------------------------------


class DemucsBackend:
    """Real backend. Every heavy import is lazy."""

    def __init__(self) -> None:
        self._torch: Any = None
        self._separator: Any = None
        self._model: Optional[str] = None
        self._device: Optional[str] = None
        self._samplerate = 44100

    @property
    def torch_loaded(self) -> bool:
        return self._torch is not None

    def _import_runtime(self) -> Any:
        try:
            import torch  # noqa: F401  (deliberately lazy)
        except Exception as exc:  # pragma: no cover - depends on the venv
            raise ProtocolError(
                "PyTorch is not installed in this Python environment. "
                "Run sidecar/stem-engine/setup.ps1 first. (%s)" % exc
            ) from exc

        try:
            import demucs.api  # noqa: F401
        except Exception as exc:  # pragma: no cover - depends on the venv
            raise ProtocolError(
                "Demucs is not installed in this Python environment. "
                "Run sidecar/stem-engine/setup.ps1 first. (%s)" % exc
            ) from exc

        return torch

    def load(self, model: str, device_preference: str = "auto") -> dict[str, Any]:
        model = str(model or "htdemucs").strip().lower()
        if model not in VALID_MODELS:
            raise ProtocolError('unknown model "%s"' % model)

        torch = self._import_runtime()
        self._torch = torch

        reason = ""
        device = "cpu"

        if device_preference in ("auto", "cuda"):
            try:
                cuda_available = bool(torch.cuda.is_available())
            except Exception as exc:  # pragma: no cover - broken driver
                cuda_available = False
                reason = "CUDA check failed: %s" % exc

            if cuda_available:
                device = "cuda"
            elif device_preference == "cuda":
                reason = "CUDA was requested but is not available"
            else:
                reason = "CUDA is not available; using CPU"
        else:
            reason = "CPU was requested"

        if self._separator is not None:
            self.unload()

        from demucs.api import Separator

        try:
            separator = Separator(model=model, device=device, progress=False)
        except RuntimeError as exc:
            text = str(exc)
            if device == "cuda":
                try:
                    torch.cuda.empty_cache()
                except Exception:
                    pass
                reason = "CUDA could not load the model (%s); using CPU" % text
                device = "cpu"
                separator = Separator(model=model, device=device, progress=False)
            else:
                raise

        self._separator = separator
        self._model = model
        self._device = device
        self._samplerate = int(getattr(separator, "samplerate", 44100) or 44100)

        return {
            "model": model,
            "device": device,
            "gpu": device == "cuda",
            "message": reason,
            "samplerate": self._samplerate,
        }

    def unload(self) -> None:
        self._separator = None
        self._model = None
        self._device = None
        if self._torch is not None:
            try:
                self._torch.cuda.empty_cache()
            except Exception:
                pass

    def separate(
        self,
        input_path: Path,
        output_dir: Path,
        preset: str,
        model: str,
        emit: Callable[[dict[str, Any]], None],
    ) -> tuple[dict[str, Any], list[str]]:
        info: dict[str, Any]
        if self._separator is None or self._model != model:
            emit({"event": "progress", "value": 0.05, "label": "Loading model"})
            info = self.load(model)
            emit({"event": "loaded", **info})
        else:
            info = {
                "model": self._model,
                "device": self._device,
                "gpu": self._device == "cuda",
                "message": "",
                "samplerate": self._samplerate,
            }

        import numpy as np

        emit({"event": "progress", "value": 0.15, "label": "Separating stems"})

        try:
            _origin, separated = self._separator.separate_audio_file(str(input_path))
        except RuntimeError as exc:
            text = str(exc).lower()
            if self._device == "cuda" and "out of memory" in text:
                self.unload()
                info = self.load(model, device_preference="cpu")
                info["message"] = (
                    "CUDA ran out of memory during separation; retried on CPU"
                )
                emit({"event": "loaded", **info})
                _origin, separated = self._separator.separate_audio_file(
                    str(input_path)
                )
            else:
                raise

        selected: dict[str, Any] = {}
        if preset == "2stems":
            vocals = separated.get("vocals")
            others = [t for k, t in separated.items() if k != "vocals"]
            if vocals is None or not others:
                raise ProtocolError("the model did not produce the expected stems")
            other = others[0].clone()
            for tensor in others[1:]:
                other = other + tensor
            selected = {"vocals": vocals, "no_vocals": other}
        else:
            for name in PRESET_STEMS[preset]:
                if name not in separated:
                    raise ProtocolError(
                        'the model did not produce a "%s" stem' % name
                    )
                selected[name] = separated[name]

        import soundfile as sf

        files: list[str] = []
        names = list(PRESET_STEMS[preset])
        for index, name in enumerate(names):
            tensor = selected[name]
            data = tensor.detach().cpu().float().numpy()
            if data.ndim == 1:
                data = data[None, :]
            data = np.transpose(data, (1, 0))
            target = output_dir / (name + ".wav")
            sf.write(str(target), data, self._samplerate, subtype="FLOAT")
            files.append(str(target))
            emit(
                {
                    "event": "progress",
                    "value": 0.90 + 0.09 * ((index + 1) / len(names)),
                    "label": "Writing " + name,
                }
            )

        return info, files


def _write_silence(path: Path, seconds: float = 0.02, samplerate: int = 44100) -> None:
    """Minimal PCM16 WAV writer used by the selftest. No numpy, no soundfile."""
    frames = max(1, int(seconds * samplerate))
    with wave.open(str(path), "wb") as handle:
        handle.setnchannels(2)
        handle.setsampwidth(2)
        handle.setframerate(samplerate)
        handle.writeframes(b"\x00\x00" * 2 * frames)


class NullBackend:
    """Selftest backend: same interface, no torch and no demucs import."""

    def __init__(self) -> None:
        self._model: Optional[str] = None

    @property
    def torch_loaded(self) -> bool:
        return False

    def load(self, model: str, device_preference: str = "auto") -> dict[str, Any]:
        self._model = model
        return {
            "model": model,
            "device": "cpu",
            "gpu": False,
            "message": "selftest stub (no torch)",
            "samplerate": 44100,
        }

    def unload(self) -> None:
        self._model = None

    def separate(
        self,
        input_path: Path,
        output_dir: Path,
        preset: str,
        model: str,
        emit: Callable[[dict[str, Any]], None],
    ) -> tuple[dict[str, Any], list[str]]:
        info = self.load(model)
        names = list(PRESET_STEMS[preset])
        files: list[str] = []
        for index, name in enumerate(names):
            target = output_dir / (name + ".wav")
            _write_silence(target)
            files.append(str(target))
            emit(
                {
                    "event": "progress",
                    "value": 0.2 + 0.6 * ((index + 1) / len(names)),
                    "label": "Stub " + name,
                }
            )
        return info, files


# ---------------------------------------------------------------------------
# Command engine
# ---------------------------------------------------------------------------


class StemEngine:
    def __init__(self, backend: Any) -> None:
        self.backend = backend
        self.should_quit = False
        self.model: Optional[str] = None
        self.device = "cpu"
        self.gpu = False

    def _set_loaded(self, info: dict[str, Any]) -> dict[str, Any]:
        self.model = info.get("model")
        self.device = str(info.get("device") or "cpu")
        self.gpu = bool(info.get("gpu")) or self.device == "cuda"
        return info

    def handle(self, raw_line: str, emit: Callable[[dict[str, Any]], None]) -> None:
        if not raw_line.strip():
            return

        try:
            command = json.loads(raw_line)
        except Exception:
            emit({"event": "error", "message": "Malformed JSON line"})
            return

        if not isinstance(command, dict):
            emit({"event": "error", "message": "A command must be a JSON object"})
            return

        name = str(command.get("cmd") or "").strip().lower()

        try:
            if name == "ping":
                emit(
                    {
                        "event": "pong",
                        "protocol": PROTOCOL_VERSION,
                        "torchLoaded": bool(getattr(self.backend, "torch_loaded", False)),
                    }
                )
                return

            if name == "load":
                model = normalise_model(command.get("model"))
                emit({"event": "progress", "value": 0.02, "label": "Loading model"})
                info = self.backend.load(model)
                self._set_loaded(info)
                emit({"event": "loaded", **info})
                return

            if name == "separate":
                self._separate(command, emit)
                return

            if name == "unload":
                self.backend.unload()
                self.model = None
                emit({"event": "unloaded"})
                return

            if name == "quit":
                self.backend.unload()
                self.model = None
                self.should_quit = True
                emit({"event": "bye"})
                return

            emit(
                {
                    "event": "error",
                    "message": 'unknown command "%s"' % name,
                }
            )
        except ProtocolError as exc:
            emit({"event": "error", "message": str(exc)})
        except Exception as exc:
            message = "%s: %s" % (type(exc).__name__, exc)
            if os.environ.get("KANTUS_STEM_DEBUG"):
                message += "\n" + traceback.format_exc()
            emit({"event": "error", "message": message})

    def _separate(
        self, command: dict[str, Any], emit: Callable[[dict[str, Any]], None]
    ) -> None:
        input_value = command.get("input")
        output_value = command.get("output")
        if not input_value or not output_value:
            raise ProtocolError('separate needs "input" and "output" paths')

        input_path = Path(str(input_value)).expanduser()
        output_dir = Path(str(output_value)).expanduser()

        if not input_path.is_file():
            raise ProtocolError("input file not found: %s" % input_path)
        if input_path.suffix.lower() not in (
            ".wav",
            ".flac",
            ".mp3",
            ".ogg",
            ".m4a",
            ".aiff",
            ".aif",
        ):
            raise ProtocolError("unsupported input format: %s" % input_path.suffix)

        preset = normalise_preset(command.get("preset"))
        requested = normalise_model(command.get("model"))
        model = resolve_model_for_preset(preset, requested)

        output_dir.mkdir(parents=True, exist_ok=True)

        emit({"event": "progress", "value": 0.02, "label": "Preparing"})

        info, files = self.backend.separate(
            input_path, output_dir, preset, model, emit
        )
        self._set_loaded(info)

        stems = list(PRESET_STEMS[preset])
        emit(
            {
                "event": "progress",
                "value": 1.0,
                "label": "Done",
            }
        )
        emit(
            {
                "event": "done",
                "stems": stems,
                "files": files,
                "model": info.get("model", model),
                "device": info.get("device", self.device),
                "gpu": bool(info.get("gpu")) or info.get("device") == "cuda",
                "samplerate": int(info.get("samplerate", 44100) or 44100),
                "message": info.get("message", ""),
            }
        )


# ---------------------------------------------------------------------------
# Framing
# ---------------------------------------------------------------------------


def run_lines(
    lines: Any,
    engine: StemEngine,
    emit: Callable[[dict[str, Any]], None] = emit_json,
) -> None:
    for line in lines:
        if not line:
            continue
        engine.handle(line.rstrip("\r\n"), emit)
        if engine.should_quit:
            break


def iter_control_file(
    path: Path, stop: Callable[[], bool], idle_timeout: float = 0.0, poll: float = 0.05
) -> Any:
    """Yield lines appended to a control file.

    juce::ChildProcess cannot write to a child's stdin on Windows, so the Kantus
    client appends the same JSON lines here instead. A line is only consumed
    once its newline has arrived.
    """
    offset = 0
    pending = ""
    last_activity = time.monotonic()

    while not stop():
        if idle_timeout > 0.0 and time.monotonic() - last_activity > idle_timeout:
            return

        if not path.is_file():
            time.sleep(poll)
            continue

        try:
            size = path.stat().st_size
            if size < offset:  # truncated by a new session
                offset = 0
                pending = ""
            with path.open("rb") as handle:
                handle.seek(offset)
                chunk = handle.read()
                offset = handle.tell()
        except OSError:
            time.sleep(poll)
            continue

        if not chunk:
            time.sleep(poll)
            continue

        last_activity = time.monotonic()
        pending += chunk.decode("utf-8", errors="replace")

        while "\n" in pending:
            line, pending = pending.split("\n", 1)
            yield line


def read_stdin_lines() -> Any:
    try:
        sys.stdin.reconfigure(errors="replace")  # type: ignore[attr-defined]
    except Exception:
        pass
    for line in sys.stdin:
        yield line


# ---------------------------------------------------------------------------
# Selftest
# ---------------------------------------------------------------------------


def run_selftest() -> int:
    checks: list[tuple[str, bool]] = []

    def check(name: str, ok: bool) -> None:
        checks.append((name, ok))

    if "torch" in sys.modules:
        check("Selftest_NoTorchImportedAtStartup", False)
        return _report_selftest(checks)

    engine = StemEngine(NullBackend())
    events: list[dict[str, Any]] = []

    def emit(event: dict[str, Any]) -> None:
        events.append(event)

    temp_root = Path(tempfile.mkdtemp(prefix="kantus-stem-selftest-"))
    input_file = temp_root / "input.wav"
    _write_silence(input_file, seconds=0.05)
    output_dir = temp_root / "stems"

    run_lines(['{"cmd":"ping"}'], engine, emit)
    check(
        "Selftest_Ping",
        bool(events) and events[-1].get("event") == "pong",
    )

    run_lines(['{"cmd":"load","model":"htdemucs"}'], engine, emit)
    check(
        "Selftest_Load",
        bool(events)
        and events[-1].get("event") == "loaded"
        and events[-1].get("gpu") is False,
    )

    run_lines(
        [
            json.dumps(
                {
                    "cmd": "separate",
                    "input": str(input_file),
                    "output": str(output_dir),
                    "preset": "4stems",
                    "model": "htdemucs",
                }
            )
        ],
        engine,
        emit,
    )
    done = [e for e in events if e.get("event") == "done"]
    check("Selftest_Progress", any(e.get("event") == "progress" for e in events))
    check(
        "Selftest_Done",
        bool(done)
        and done[-1].get("stems") == list(PRESET_STEMS["4stems"])
        and len(done[-1].get("files") or []) == 4
        and all(Path(f).is_file() for f in done[-1].get("files") or []),
    )

    run_lines(['{"cmd":"separate"'], engine, emit)
    check(
        "Selftest_MalformedJson",
        bool(events) and events[-1].get("event") == "error",
    )

    run_lines(['{"cmd":"nonsense"}'], engine, emit)
    check(
        "Selftest_UnknownCommand",
        bool(events) and events[-1].get("event") == "error",
    )

    run_lines(['{"cmd":"unload"}'], engine, emit)
    check(
        "Selftest_Unload",
        bool(events) and events[-1].get("event") == "unloaded",
    )

    run_lines(['{"cmd":"quit"}'], engine, emit)
    check(
        "Selftest_Quit",
        bool(events) and events[-1].get("event") == "bye" and engine.should_quit,
    )

    check("Selftest_NoTorchImported", "torch" not in sys.modules)

    # Clean up the throwaway files.
    try:
        import shutil

        shutil.rmtree(temp_root)
    except OSError:
        pass

    return _report_selftest(checks)


def _report_selftest(checks: list[tuple[str, bool]]) -> int:
    failed = 0
    for name, ok in checks:
        print(("PASS " if ok else "FAIL ") + name)
        if not ok:
            failed += 1
    print("Selftest: %d passed, %d failed" % (len(checks) - failed, failed))
    return 0 if failed == 0 else 1


# ---------------------------------------------------------------------------
# Entry point
# ---------------------------------------------------------------------------


def main(argv: Optional[list[str]] = None) -> int:
    parser = argparse.ArgumentParser(
        description="Kantus Demucs stem separation sidecar (JSON lines)"
    )
    parser.add_argument(
        "--selftest",
        action="store_true",
        help="run the line framing with a stub backend (no torch import)",
    )
    parser.add_argument(
        "--control",
        metavar="FILE",
        help="read JSON command lines appended to FILE instead of stdin",
    )
    parser.add_argument(
        "--idle-timeout",
        type=float,
        default=0.0,
        metavar="SECONDS",
        help="safety exit in control-file mode; 0 disables it (Kantus owns unload)",
    )
    args = parser.parse_args(argv)

    if args.selftest:
        return run_selftest()

    backend = DemucsBackend()
    engine = StemEngine(backend)

    if args.control:
        control = Path(args.control).expanduser()
        lines = iter_control_file(
            control, lambda: engine.should_quit, idle_timeout=args.idle_timeout
        )
    else:
        lines = read_stdin_lines()

    try:
        run_lines(lines, engine, emit_json)
    except KeyboardInterrupt:
        pass
    finally:
        backend.unload()

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
