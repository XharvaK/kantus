"""Komites Live engine process (protocol v1, docs/komites-live-protocol.md).

Kantus starts it headless with the names of its shared memory, input event and control pipe, and
the folders it needs (all from Kantus's settings):

  python -u server.py --shm <name> --event <name> --pipe <name> --voices <n>
      --port-dir <magenta-realtime-torch> --model-dir <weights> --musiccoca-dir <dir> --cache-dir <dir>

It loads MRT3, captures one CUDA graph per voice, then answers every input frame with one output
frame. Audio never goes through the pipe; the pipe carries JSON lines."""
import argparse
import ctypes
import json
import os
import queue
import sys
import threading
import time
import traceback
from ctypes import wintypes

_k32 = ctypes.WinDLL("kernel32", use_last_error=True)
_k32.CreateFileW.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD, ctypes.c_void_p,
                             wintypes.DWORD, wintypes.DWORD, wintypes.HANDLE]
_k32.CreateFileW.restype = wintypes.HANDLE
_k32.WaitNamedPipeW.argtypes = [wintypes.LPCWSTR, wintypes.DWORD]
_k32.PeekNamedPipe.argtypes = [wintypes.HANDLE, ctypes.c_void_p, wintypes.DWORD, ctypes.c_void_p,
                               ctypes.POINTER(wintypes.DWORD), ctypes.c_void_p]
_k32.ReadFile.argtypes = [wintypes.HANDLE, ctypes.c_void_p, wintypes.DWORD, ctypes.POINTER(wintypes.DWORD), ctypes.c_void_p]
_k32.WriteFile.argtypes = [wintypes.HANDLE, ctypes.c_void_p, wintypes.DWORD, ctypes.POINTER(wintypes.DWORD), ctypes.c_void_p]
_k32.CloseHandle.argtypes = [wintypes.HANDLE]
_k32.GetCurrentThread.restype = wintypes.HANDLE
_k32.SetThreadPriority.argtypes = [wintypes.HANDLE, ctypes.c_int]
INVALID_HANDLE = wintypes.HANDLE(-1).value
_k32.GetStdHandle.argtypes = [wintypes.DWORD]
_k32.GetStdHandle.restype = wintypes.HANDLE
_k32.SetStdHandle.argtypes = [wintypes.DWORD, wintypes.HANDLE]
_k32.GetFileType.argtypes = [wintypes.HANDLE]
_k32.GetFileType.restype = wintypes.DWORD
_LOG_LOCK = threading.Lock()


def ensure_std_handles():
    """Points any invalid standard handle at NUL before torch starts. Triton runs ptxas through
    subprocess, which needs inheritable standard handles; a parent that left an invalid one (a
    detached or background launcher) made a cold compile fail with "Cannot find ptxas.exe"."""
    nul = None
    for std in (wintypes.DWORD(-10 & 0xFFFFFFFF), wintypes.DWORD(-11 & 0xFFFFFFFF), wintypes.DWORD(-12 & 0xFFFFFFFF)):
        h = _k32.GetStdHandle(std)
        if h and h != INVALID_HANDLE:
            ctypes.set_last_error(0)
            if _k32.GetFileType(h) != 0 or ctypes.get_last_error() == 0:
                continue
        if nul is None:
            nul = _k32.CreateFileW("NUL", 0xC0000000, 0x3, None, 3, 0, None)  # read/write, shared, open existing
            if not nul or nul == INVALID_HANDLE:
                return
        _k32.SetStdHandle(std, nul)


def log_line(path, text):
    """Appends one timestamped line and flushes it. No path, no file."""
    if not path:
        return
    now = time.time()
    stamp = "%s.%03d" % (time.strftime("%Y-%m-%d %H:%M:%S", time.localtime(now)), int((now % 1.0) * 1000))
    with _LOG_LOCK:
        try:
            with open(path, "a", encoding="utf-8") as f:
                f.write("%s %s\n" % (stamp, text))
                f.flush()
        except OSError:
            pass


class Pipe:
    """Client end of Kantus's duplex pipe. Reads are polled with PeekNamedPipe so a write from
    another thread never waits behind a blocked read on the same synchronous handle."""

    def __init__(self, name, timeout_s=10.0):
        end = time.monotonic() + timeout_s
        while True:
            _k32.WaitNamedPipeW(name, 500)
            h = _k32.CreateFileW(name, 0xC0000000, 0, None, 3, 0, None)  # GENERIC_READ|WRITE, OPEN_EXISTING
            if h and h != INVALID_HANDLE:
                break
            if time.monotonic() > end:
                raise OSError("cannot open the pipe %s (error %d)" % (name, ctypes.get_last_error()))
            time.sleep(0.05)
        self.h = h
        self.lock = threading.Lock()
        self.buf = b""
        self.broken = False

    def send(self, obj):
        data = (json.dumps(obj, separators=(",", ":")) + "\n").encode("utf-8")
        with self.lock:
            if self.broken:
                return False
            n = wintypes.DWORD(0)
            ok = _k32.WriteFile(self.h, data, len(data), ctypes.byref(n), None)
            if not ok:
                self.broken = True
            return bool(ok)

    def poll_lines(self):
        """Returns the complete lines waiting now (maybe none). Sets `broken` when Kantus is gone."""
        avail = wintypes.DWORD(0)
        if not _k32.PeekNamedPipe(self.h, None, 0, None, ctypes.byref(avail), None):
            self.broken = True
            return []
        if avail.value:
            b = ctypes.create_string_buffer(avail.value)
            n = wintypes.DWORD(0)
            if not _k32.ReadFile(self.h, b, avail.value, ctypes.byref(n), None):
                self.broken = True
                return []
            self.buf += b.raw[:n.value]
        lines = []
        while b"\n" in self.buf:
            line, self.buf = self.buf.split(b"\n", 1)
            if line.strip():
                lines.append(line.decode("utf-8", "replace"))
        return lines

    def close(self):
        if self.h:
            _k32.CloseHandle(self.h)
            self.h = None


def parse_args(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument("--shm", required=True)
    ap.add_argument("--event", required=True)
    ap.add_argument("--pipe", required=True)
    ap.add_argument("--voices", type=int, default=1)
    ap.add_argument("--rows", type=int, default=1, choices=(1, 2),
                    help="conditioning rows per voice: 2 adds logit guidance (about twice the step cost)")
    ap.add_argument("--port-dir", required=True)
    ap.add_argument("--model-dir", required=True)
    ap.add_argument("--musiccoca-dir", required=True)
    ap.add_argument("--cache-dir", required=True)
    ap.add_argument("--log", default=None, help="append engine log lines to this file")
    ap.add_argument("--no-compile", action="store_true")
    return ap.parse_args(argv)


def set_cache_env(cache_dir):
    """Persistent compile caches on a short path. Must run before torch or triton is imported."""
    os.makedirs(cache_dir, exist_ok=True)
    os.environ.setdefault("TORCHINDUCTOR_CACHE_DIR", os.path.join(cache_dir, "inductor"))
    os.environ.setdefault("TRITON_CACHE_DIR", os.path.join(cache_dir, "triton"))
    os.environ.setdefault("TORCHINDUCTOR_FX_GRAPH_CACHE", "1")
    os.environ.setdefault("TORCHINDUCTOR_AUTOGRAD_CACHE", "1")


PAIR_WAIT_MS = 15.0


def gather_pair(take, wait, now, wait_ms=PAIR_WAIT_MS, rows=2):
    """Takes one frame per row, waiting on `wait` until `wait_ms` after the first arrived for
    the rest. Returns a header per row, or None for a row that missed the deadline."""
    frames = [None] * rows
    first = None
    for r in range(rows):
        header = take(r)
        if header is not None:
            frames[r] = header
            if first is None:
                first = now()
    if first is not None and any(f is None for f in frames):
        deadline = first + wait_ms / 1000.0
        while any(f is None for f in frames):
            left = deadline - now()
            if left <= 0:
                break
            wait(max(1, int(left * 1000)))
            for r in range(rows):
                if frames[r] is None:
                    header = take(r)
                    if header is not None:
                        frames[r] = header
    return frames


class Engine:
    def __init__(self, args, pipe, block):
        from komites_live.controls import VoiceControls

        self.a, self.pipe, self.block = args, pipe, block
        self.quit = threading.Event()
        self.pending = [[] for _ in range(args.voices)]  # resolved "set" messages per voice
        self.pending_lock = threading.Lock()
        self.dropped_timed_sets = [0] * args.voices  # timed sets whose epoch the voice had left
        self.controls = [VoiceControls() for _ in range(args.voices)]
        for c in self.controls:
            c.tighterStyle = (args.rows == 2)
        self.voice_gen = [0] * args.voices  # generation last sent by Kantus
        self.applied_gen = [0] * args.voices  # generation whose state reset was applied
        self.style_latest = [None] * args.voices  # last style text/wav key each voice asked for
        self.hello_event = threading.Event()
        self.lives = [None] * args.voices
        self.live_gen = [0] * args.voices
        self.frame_ms = []
        self.t_start = time.perf_counter()
        self.styles = None
        self.embed_q = queue.Queue()
        self.log_path = getattr(args, "log", None)
        self.single = None       # the one-row path; nv == 2 has one of these and one pair
        self.pair = None
        self.single_voice = None  # which voice's state is in `single`
        self.pair_mode = False
        self.pair_missed = 0
        self.clock = time.perf_counter
        self.jobs = queue.Queue()       # offline renders ("imitate", "write"), one at a time
        self.cancelled_jobs = set()
        self.imitator = None

    def log(self, text):
        log_line(self.log_path, text)

    def send_error(self, message, fatal=False, trace=None, include_trace=False, message_id=None):
        self.log("error: %s" % message)
        if trace:
            self.log(trace.rstrip())
        msg = {"op": "error", "message": message, "fatal": fatal}
        if message_id is not None:
            msg["id"] = message_id
        if include_trace and trace:
            msg["trace"] = trace[-2000:]
        self.pipe.send(msg)

    # ------------------------------------------------------------------ status
    def status(self, state, **kw):
        msg = {"op": "status", "state": state}
        msg.update(kw)
        self.pipe.send(msg)

    def heartbeat_loop(self):
        while not self.quit.is_set():
            self.block.heartbeat[0] += 1
            time.sleep(0.05)

    # ------------------------------------------------------------------ load
    def load(self):
        import torch
        from komites_live import q8
        from komites_live.live_style import LiveStyle
        from komites_live.style import Styles
        from komites_live.voice import Voice

        a = self.a
        t0 = time.perf_counter()
        times = {}
        last = [t0]

        def phase(name, progress=None):
            now = time.perf_counter()
            times[name] = round(now - last[0], 2)
            last[0] = now
            self.log("phase %s: %.2fs" % (name, times[name]))
            if progress is not None:
                self.status("loading", progress=progress, message=name)

        self.status("loading", progress=0.02, message="reading the model")
        q8.use_q8_kernel(True)
        model, enc, dec, quant, _ = q8.build(a.model_dir, "cuda", torch.float16, cache_dir=a.cache_dir,
                                             phase=lambda n: phase(n, {"construct": 0.05, "read weights": 0.2,
                                                                       "quantize": 0.3, "write q8 cache": 0.33,
                                                                       "to gpu": 0.35, "load q8 cache": 0.35,
                                                                       "codec": 0.4}.get(n)))
        if not a.no_compile:
            model.step = torch.compile(model.step, dynamic=False)
        self.status("loading", progress=0.45, message="compiling")
        self.voices = []
        pool = None
        if a.voices == 2:
            # One single-voice graph for whichever voice is alone (the faster path) and one
            # two-row graph for both. They share a memory pool, so VRAM stays near one voice's.
            from komites_live.voice_pair import VoicePair

            single = Voice(model, enc, dec, quant, rows=a.rows)
            single.capture(None)
            phase("capture voice", 0.7)
            pair = VoicePair(model, enc, dec, quant, compile_step=not a.no_compile)
            pair.capture(single.pool())
            phase("capture pair", 0.95)
            self.single, self.pair = single, pair
            self.single_voice, self.pair_mode = None, False
        else:
            for v in range(a.voices):
                voice = Voice(model, enc, dec, quant, rows=a.rows)
                voice.capture(pool)
                pool = voice.pool()
                self.voices.append(voice)
                phase("capture voice %d" % v, 0.45 + 0.5 * (v + 1) / a.voices)
        torch.cuda.synchronize()
        self.styles = Styles(a.musiccoca_dir)
        # Load and warm MusicCoCa now, before ready: loading it on the first style embed while
        # the frame loop runs held the GIL for about 3.5 s and lost 87 frames (L1 GPU check).
        self.status("loading", progress=0.96, message="style model")
        self.styles.text("warm up")
        phase("style model", 0.98)
        self.lives = [LiveStyle(self.embed_style_audio, self.tokenize_embedding)
                      for _ in range(a.voices)]
        self.times = times
        self.start_seconds = round(time.perf_counter() - self.t_start, 1)
        self.block.vram[0] = int(torch.cuda.memory_reserved())

    # ------------------------------------------------------------------ controls
    def resolve_style(self, style):
        if "tokens" in style:
            return [int(t) for t in style["tokens"]][:12]
        if "text" in style and "wav" in style:
            return self.styles.blend(str(style["text"]), str(style["wav"]),
                                     float(style.get("clipWeight", 0.5)))
        if "text" in style:
            return self.styles.text(str(style["text"]))
        if "wav" in style:
            return self.styles.audio(str(style["wav"]))
        raise ValueError("style needs tokens, text or wav")

    def embed_style_audio(self, mono):
        """LiveStyle's embedder: 48 kHz mono -> 16 kHz Waveform -> MusicCoCa embedding, as
        Styles.audio does. Runs on the embed thread only."""
        import numpy as np
        from scipy.signal import resample_poly
        from magenta_rt import audio as A

        g = np.gcd(48000, 16000)
        x = resample_poly(mono, 16000 // g, 48000 // g).astype(np.float32)
        mc = self.styles._model()
        with self.styles._lock:
            return mc.embed(A.Waveform(x[:, None], 16000), True, False, 0)

    def tokenize_embedding(self, emb):
        mc = self.styles._model()
        with self.styles._lock:
            return [int(t) for t in mc.tokenize(emb)]

    def _style_key(self, style):
        return ("text" in style, str(style.get("text", "")), "wav" in style,
                str(style.get("wav", "")), round(float(style.get("clipWeight", 0.5)), 6))

    def handle(self, msg):
        op = msg.get("op")
        if op == "hello":
            from komites_live.shm import PROTOCOL, STATE_FAILED

            if msg.get("protocol") != PROTOCOL:
                state = getattr(self.block, "state", None)
                if state is not None:
                    state[0] = STATE_FAILED
                self.send_error("The Komites engine is a different version. Update engine/komites_live.",
                                fatal=True)
            else:
                self.pipe.send({"op": "hello", "protocol": PROTOCOL, "engine": "komites-live mrt3"})
            self.hello_event.set()
        elif op == "set":
            v = int(msg.get("voice", 0))
            if not 0 <= v < self.a.voices:
                raise ValueError("no voice %d" % v)
            m = dict(msg)
            style = m.get("style")
            if isinstance(style, dict):
                if "tokens" in style:
                    m["styleTokens"] = self.resolve_style(style)
                elif "text" in style or "wav" in style:
                    # Resolving text or a clip embeds with MusicCoCa, which must never run on
                    # the control thread. Keep the voice's previous tokens until the embed
                    # thread has them; one request per distinct style text.
                    key = self._style_key(style)
                    m.pop("style", None)
                    m.pop("styleTokens", None)
                    if key != self.style_latest[v]:
                        self.style_latest[v] = key
                        self.embed_q.put(("style", v, self.voice_gen[v], key, dict(style)))
                else:
                    raise ValueError("style needs tokens, text or wav")
            elif "tokens" in m and "styleTokens" not in m:
                m["styleTokens"] = [int(t) for t in m["tokens"]][:12]
            with self.pending_lock:
                self.pending[v].append(m)
        elif op == "voice":
            v = int(msg.get("voice", 0))
            if not 0 <= v < self.a.voices:
                raise ValueError("no voice %d" % v)
            if msg.get("generation") is not None:
                gen = int(msg["generation"])
                if gen != self.voice_gen[v]:
                    self.voice_gen[v] = gen
                    self.style_latest[v] = None
                    with self.pending_lock:
                        self.pending[v] = []
            self.block.voices[v].active[0] = 1 if msg.get("active", True) else 0
        elif op == "clearTimed":
            v = int(msg.get("voice", 0))
            if not 0 <= v < self.a.voices:
                raise ValueError("no voice %d" % v)
            with self.pending_lock:
                self.pending[v] = [m for m in self.pending[v] if int(m.get("at", -1)) < 0]
        elif op == "embed":
            self.embed_q.put(msg)
        elif op in ("imitate", "write"):
            self.jobs.put(dict(msg))
        elif op == "cancelRender":
            self.cancelled_jobs.add(msg.get("id"))
        elif op == "stats":
            self.send_stats()
        elif op == "quit":
            self.quit.set()
        else:
            raise ValueError("unknown op %r" % op)

    def control_loop(self):
        while not self.quit.is_set():
            lines = self.pipe.poll_lines()
            if self.pipe.broken:
                self.quit.set()  # Kantus is gone
                break
            for line in lines:
                try:
                    self.handle(json.loads(line))
                except Exception as e:  # a bad message is reported, never fatal
                    self.send_error("%s: %s" % (type(e).__name__, e), trace=traceback.format_exc())
            time.sleep(0.005)

    def _embed_one(self, item):
        is_live = isinstance(item, tuple) and item and item[0] == "live"
        is_style = isinstance(item, tuple) and item and item[0] == "style"
        try:
            if is_live:
                _, v, gen, window = item
                tokens = self.lives[v].compute(window)
                if tokens is not None and gen == self.live_gen[v]:
                    with self.pending_lock:
                        self.pending[v].append({"op": "set", "voice": v, "at": -1,
                                                "_live": tokens, "_gen": gen})
            elif is_style:
                _, v, gen, key, style = item
                tokens = self.resolve_style(style)
                if gen == self.voice_gen[v] and self.style_latest[v] == key:
                    with self.pending_lock:
                        self.pending[v].append({"op": "set", "voice": v, "at": -1,
                                                "styleTokens": tokens})
            else:
                msg = item
                style = {k: msg[k] for k in ("text", "wav", "clipWeight") if k in msg}
                self.pipe.send({"op": "embedded", "id": msg.get("id"),
                                "tokens": self.resolve_style(style)})
        except Exception as e:
            label = "live style" if is_live else "embed"
            message_id = None if (is_live or is_style) else (
                item.get("id") if isinstance(item, dict) else None)
            self.send_error("%s: %s" % (label, e), trace=traceback.format_exc(),
                            message_id=message_id)

    def embed_loop(self):
        while not self.quit.is_set():
            try:
                item = self.embed_q.get(timeout=0.1)
            except queue.Empty:
                continue
            self._embed_one(item)

    def apply(self, v, m):
        c = self.controls[v]
        gen = m.get("_gen")
        if gen is not None and gen != self.live_gen[v]:
            return
        if "_live" in m:
            c.set_live_tokens(m["_live"])
        c.apply(m)
        kw = c.port_controls()
        seed = c.take_seed()
        if seed is not None:
            kw["seed"] = seed
        if self.pair is not None:
            if self.pair_mode:
                self.pair.set_controls(v, **kw)
            else:
                rows = c.rows()
                if rows != self.single.rows:
                    self.log("voice %d rows %d -> %d" % (v, self.single.rows, rows))
                    self.single.set_rows(rows)
                self.single.set_controls(**kw)
            return
        voice = self.voices[v]
        rows = c.rows()
        if rows != voice.rows:
            self.log("voice %d rows %d -> %d" % (v, voice.rows, rows))
            voice.set_rows(rows)
        voice.set_controls(**kw)

    def stats_message(self):
        import numpy as np
        ms = self.frame_ms[-250:]
        now = time.monotonic()
        voices = []
        for i, b in enumerate(self.block.voices[:self.a.voices]):
            live = self.lives[i] if i < len(self.lives) else None
            toks = self.controls[i].live_tokens
            age = round(live.age_seconds(now), 1) if live is not None and toks is not None else -1.0
            voices.append({"in": int(b.in_read[0]), "out": int(b.out_write[0]),
                           "inDropped": int(b.in_dropped[0]), "outOverrun": int(b.out_overrun[0]),
                           "droppedTimedSets": self.dropped_timed_sets[i],
                           "rows": self.voice_rows(i),
                           "liveStyleAge": age,
                           "liveStyleTokens": toks})
        return {"op": "stats",
                "frameMs": round(ms[-1], 2) if ms else 0.0,
                "p95FrameMs": round(float(np.percentile(ms, 95)), 2) if ms else 0.0,
                "pair": self._both_active(),
                "pairMissed": self.pair_missed,
                "voices": voices}

    def voice_rows(self, i):
        if self.pair is not None:
            return 1 if self.pair_mode else self.controls[i].rows()
        return self.voices[i].rows

    def send_stats(self):
        self.pipe.send(self.stats_message())

    # ------------------------------------------------------------------ frames
    def _both_active(self):
        return (self.pair is not None and self.a.voices == 2
                and int(self.block.voices[0].active[0]) != 0
                and int(self.block.voices[1].active[0]) != 0)

    def _set_controls(self, v, kw):
        if self.pair is not None and self.pair_mode:
            self.pair.set_controls(v, **kw)
        elif self.pair is not None:
            self.single.set_controls(**kw)
        else:
            self.voices[v].set_controls(**kw)

    def _sync_pair_row(self, v):
        self.pair.set_controls(v, **self.controls[v].port_controls())

    def _enter_pair(self):
        """Both voices active: move the single graph's occupant into its pair row and run the
        pair from now on. The other row keeps whatever state it had."""
        if self.pair_mode:
            return
        self.pair_mode = True
        if self.single_voice is not None:
            v = self.single_voice
            self.pair.load_row(v, self.single)
            self._sync_pair_row(v)
            self.single_voice = None

    def _enter_single(self, v):
        """One voice alone: move the pair row into the single graph (or switch its occupant)
        and apply that voice's controls."""
        if not self.pair_mode and self.single_voice == v:
            return
        if self.pair_mode:
            self.pair.store_row(v, self.single)
            self.pair_mode = False
            self.single_voice = v
        elif self.single_voice != v:
            if self.single_voice is not None:
                self.pair.load_row(self.single_voice, self.single)
                self._sync_pair_row(self.single_voice)
            self.pair.store_row(v, self.single)
            self.single_voice = v
        c = self.controls[v]
        rows = c.rows()
        if rows != self.single.rows:
            self.log("voice %d rows %d -> %d" % (v, self.single.rows, rows))
            self.single.set_rows(rows)
        self.single.set_controls(**c.port_controls())

    def _reset_voice_model(self, v):
        if self.pair is not None and self.pair_mode:
            self.pair.reset_row(v)
        elif self.pair is not None:
            self.single.reset_voice()
        else:
            self.voices[v].reset_voice()

    def _reset_voice_for_generation(self, v):
        """A new player took or freed the slot: forget the old player's controls, live style
        and model window/state, never anything carried over."""
        from komites_live.controls import VoiceControls

        self._reset_voice_model(v)
        self.lives[v].reset()
        self.live_gen[v] += 1
        controls = VoiceControls()
        controls.tighterStyle = (self.a.rows == 2)
        self.controls[v] = controls
        self._set_controls(v, controls.port_controls())

    def _prepare_voice(self, v, header, audio, reset_echo):
        from komites_live.shm import FLAG_RESET

        c = int(header["streamFrame"])
        epoch = int(header["epoch"])
        gen_reset = self.applied_gen[v] != self.voice_gen[v]
        if gen_reset:
            self.applied_gen[v] = self.voice_gen[v]
            self.style_latest[v] = None
            self._reset_voice_for_generation(v)
            reset_echo[v] = True
            self.log("voice %d generation %d at frame %d" % (v, self.voice_gen[v], c))
        if int(header["flags"]) & FLAG_RESET:
            if not gen_reset:
                self._reset_voice_model(v)
                self.lives[v].reset()
                self.live_gen[v] += 1
                self.controls[v].set_live_tokens(None)
                self._set_controls(v, self.controls[v].port_controls())
            reset_echo[v] = True
            self.log("voice %d reset at frame %d" % (v, c))
        due = []
        kept = []
        with self.pending_lock:
            for m in self.pending[v]:
                at = int(m.get("at", -1))
                if at < 0:
                    due.append(m)
                    continue
                if "epoch" in m:
                    set_epoch = int(m["epoch"])
                    if epoch > set_epoch:
                        self.dropped_timed_sets[v] += 1
                        continue
                    if epoch < set_epoch:
                        kept.append(m)
                        continue
                (due if at <= c else kept).append(m)
            self.pending[v] = kept
        for m in due:
            try:
                self.apply(v, m)
            except Exception as e:
                self.send_error("set: %s" % e, trace=traceback.format_exc())
        if self.controls[v].tick(0.04):
            self._set_controls(v, self.controls[v].port_controls())
        if self.controls[v].needs_live_style():
            live = self.lives[v]
            if live.push(audio):
                self.embed_q.put(("live", v, self.live_gen[v], live.snapshot()))

    def _take_active_input(self, v, audio):
        if int(self.block.voices[v].active[0]) == 0:
            return None
        return self.block.voices[v].take_input(audio)

    def _serve_pair(self, ins, outs, reset_echo, sync):
        from komites_live.shm import FLAG_RESET

        frames = gather_pair(lambda r: self._take_active_input(r, ins[r]),
                             self.block.wait_input, self.clock)
        if frames[0] is None and frames[1] is None:
            return []
        self._enter_pair()
        headers = {}
        for v in (0, 1):
            if frames[v] is None:
                # Silence for this row (VoicePair steps unsubmitted rows on silence). No output:
                # its input frame stayed in the ring, so its frame numbering does not advance.
                self.pair_missed += 1
                other = frames[1 - v]
                at = int(other["streamFrame"]) if other is not None else -1
                self.log("pair missed voice %d at frame %d" % (v, at))
                continue
            headers[v] = frames[v]
            self._prepare_voice(v, frames[v], ins[v], reset_echo)
            self.pair.submit(v, ins[v])
        t = self.clock()
        self.pair.run()
        sync()
        ms = (self.clock() - t) * 1000.0
        for v in sorted(headers):
            self.pair.collect(v, outs[v])
            out = headers[v].copy()
            out["engineMs"] = ms
            out["flags"] = FLAG_RESET if reset_echo[v] else 0
            reset_echo[v] = False
            self.block.voices[v].put_output(outs[v], out)
        return [ms]

    def _serve_single(self, ins, outs, reset_echo, sync):
        """nv == 2 but not both active: the single Voice serves whichever voice has input."""
        from komites_live.shm import FLAG_RESET

        frames = []
        for v in range(self.a.voices):
            if int(self.block.voices[v].active[0]) == 0:
                continue
            header = self.block.voices[v].take_input(ins[v])
            if header is not None:
                frames.append((v, header))
        if not frames:
            return []
        ms_list = []
        for v, header in frames:
            self._enter_single(v)
            self._prepare_voice(v, header, ins[v], reset_echo)
            t = self.clock()
            self.single.submit(ins[v])
            sync()
            ms = (self.clock() - t) * 1000.0
            ms_list.append(ms)
            self.single.collect(outs[v])
            out = header.copy()
            out["engineMs"] = ms
            out["flags"] = FLAG_RESET if reset_echo[v] else 0
            reset_echo[v] = False
            self.block.voices[v].put_output(outs[v], out)
        return ms_list

    def _serve_voices(self, ins, outs, reset_echo, sync):
        """One Voice per voice, as before pair mode (nv != 2)."""
        from komites_live.shm import FLAG_RESET

        frames = []
        for v in range(self.a.voices):
            if int(self.block.voices[v].active[0]) == 0:
                continue
            header = self.block.voices[v].take_input(ins[v])
            if header is not None:
                frames.append((v, header))
        if not frames:
            return []
        for v, header in frames:
            self._prepare_voice(v, header, ins[v], reset_echo)
            self.voices[v].submit(ins[v])
        t = self.clock()
        sync()
        ms = (self.clock() - t) * 1000.0
        for v, header in frames:
            self.voices[v].collect(outs[v])
            out = header.copy()
            out["engineMs"] = ms
            out["flags"] = FLAG_RESET if reset_echo[v] else 0
            reset_echo[v] = False
            self.block.voices[v].put_output(outs[v], out)
        return [ms]

    # ------------------------------------------------------------------ offline renders
    def _free_voice(self):
        """The Voice an offline render may use, its player's state kept aside first."""
        if self.pair is None:
            return self.voices[0]
        if self.single_voice is not None:
            self.pair.load_row(self.single_voice, self.single)
            self._sync_pair_row(self.single_voice)
            self.single_voice = None
        return self.single

    def _make_imitator(self, voice):
        from komites_live.imitate import Imitator

        return Imitator(voice, compile_step=not self.a.no_compile)

    def run_job(self, msg):
        """One offline render, start to end, on the frame thread. Kantus keeps its players off the
        engine meanwhile. The file holds the same length and timing as the one it was given."""
        import soundfile as sf
        from komites_live.shm import SAMPLE_RATE

        job = msg.get("id")

        def progress(done):
            self.pipe.send({"op": "rendering", "id": job, "progress": round(float(done), 3)})

        def stop():
            return self.quit.is_set() or job in self.cancelled_jobs

        try:
            if stop():
                return
            started = self.clock()
            progress(0.0)
            audio = self._read_job_audio(msg["in"])
            render = self._write if msg["op"] == "write" else self._imitate
            out = render(msg, audio, progress, stop)
            if stop():
                return
            sf.write(msg["out"], out, SAMPLE_RATE, subtype="FLOAT")
            took = self.clock() - started
            self.log("%s %.1f s in %.1f s" % (msg["op"], len(audio) / SAMPLE_RATE, took))
            self.pipe.send({"op": "rendered", "id": job, "out": msg["out"], "seconds": round(took, 1)})
        except Exception as e:
            if stop():
                self.log("%s cancelled" % msg["op"])
            else:
                self.send_error("%s: %s" % (msg["op"], e), trace=traceback.format_exc(), message_id=job)
        finally:
            self.cancelled_jobs.discard(job)

    def _read_job_audio(self, path):
        from fractions import Fraction

        import numpy as np
        import soundfile as sf
        from scipy.signal import resample_poly
        from komites_live.shm import SAMPLE_RATE

        x, rate = sf.read(path, dtype="float32", always_2d=True)
        x = np.repeat(x, 2, axis=1) if x.shape[1] == 1 else x[:, :2]
        if rate != SAMPLE_RATE:
            ratio = Fraction(SAMPLE_RATE, int(rate)).limit_denominator(2000)
            x = resample_poly(x, ratio.numerator, ratio.denominator, axis=0).astype(np.float32)
        return x

    def _imitate(self, msg, audio, progress, stop):
        """{"op":"imitate"}: a recording played again as another instrument."""
        from komites_live.controls import VoiceControls
        from komites_live.kit import kit_guide
        from komites_live.shm import SAMPLE_RATE

        controls = VoiceControls()
        controls.apply({**msg, "styleTokens": self.resolve_style({"text": str(msg["text"])})})
        kw = controls.port_controls()
        kw["seed"] = int(msg.get("seed", 1))
        kw["logit_guidance"] = False
        guide = kit_guide(msg["hits"], len(audio), SAMPLE_RATE) if msg.get("hits") else None
        voice = self._free_voice()
        if self.imitator is None:
            self.imitator = self._make_imitator(voice)
        return self.imitator.render(audio, kw, msg.get("pull", []), guide, progress, stop)

    def _write(self, msg, audio, progress, stop):
        """{"op":"write"}: a player's part, played along with a recording of what it hears."""
        from komites_live.controls import VoiceControls
        from komites_live.live_style import LiveStyle
        from komites_live.write import write_part

        def resolved(m):
            style = m.get("style")
            if not isinstance(style, dict):
                return m
            return {**{k: v for k, v in m.items() if k != "style"}, "styleTokens": self.resolve_style(style)}

        controls = VoiceControls()
        controls.apply(resolved(msg["set"]))
        changes = [resolved(m) for m in msg.get("changes", [])]
        live = LiveStyle(self.embed_style_audio, self.tokenize_embedding)
        return write_part(self._free_voice(), audio, controls, changes, live, progress, stop)

    def serve_once(self, ins, outs, reset_echo, sync):
        if self.pair is not None and self._both_active():
            return self._serve_pair(ins, outs, reset_echo, sync)
        if self.pair is not None:
            return self._serve_single(ins, outs, reset_echo, sync)
        return self._serve_voices(ins, outs, reset_echo, sync)

    def frame_loop(self):
        import numpy as np
        import torch
        from komites_live.shm import FRAME

        _k32.SetThreadPriority(_k32.GetCurrentThread(), 2)  # THREAD_PRIORITY_HIGHEST
        nv = self.a.voices
        ins = [np.zeros((FRAME, 2), np.float32) for _ in range(nv)]
        outs = [np.zeros((FRAME, 2), np.float32) for _ in range(nv)]
        reset_echo = [False] * nv
        last_stats = time.monotonic()
        last_log = time.monotonic()
        idle_since = time.monotonic()
        keep = torch.zeros(512, 512, device="cuda", dtype=torch.float16)
        sync = torch.cuda.current_stream().synchronize
        while not self.quit.is_set():
            self.block.wait_input(5)
            while not self.quit.is_set() and not self.jobs.empty():
                self.run_job(self.jobs.get())
            while not self.quit.is_set():
                ms_list = self.serve_once(ins, outs, reset_echo, sync)
                if not ms_list:
                    break
                self.frame_ms.extend(ms_list)
                if len(self.frame_ms) > 5000:
                    del self.frame_ms[:2500]
                self.block.last_ms[0] = ms_list[-1]
                idle_since = time.monotonic()
            now = time.monotonic()
            if now - last_stats > 2.0:
                last_stats = now
                if self.frame_ms:
                    self.block.p95_ms[0] = float(np.percentile(self.frame_ms[-250:], 95))
                self.block.vram[0] = int(torch.cuda.memory_reserved())
                self.send_stats()
            if now - last_log > 10.0:
                last_log = now
                self.log("stats " + json.dumps(self.stats_message(), separators=(",", ":")))
            if now - idle_since > 0.2:  # keep the GPU's clocks up between frames
                torch.mm(keep, keep)
                idle_since = now - 0.1

    def run(self):
        from komites_live.shm import STATE_FAILED, STATE_LOADING, STATE_READY, STATE_STOPPED
        threading.Thread(target=self.heartbeat_loop, daemon=True).start()
        self.block.state[0] = STATE_LOADING
        self.log("start voices=%d rows=%d" % (self.a.voices, self.a.rows))
        try:
            self.load()
        except Exception as e:
            self.block.state[0] = STATE_FAILED
            self.send_error("load failed: %s" % e, fatal=True, trace=traceback.format_exc(),
                            include_trace=True)
            return 1
        threading.Thread(target=self.control_loop, daemon=True).start()
        threading.Thread(target=self.embed_loop, daemon=True).start()
        # The client sends hello as soon as the pipe connects, long before the model loads.
        # Answer it before saying ready so the version check comes before any ready status.
        self.hello_event.wait(0.5)
        if self.block.state[0] == STATE_FAILED:
            return 1
        self.block.state[0] = STATE_READY
        self.status("ready", frameMs=0.0, vramMb=int(self.block.vram[0]) // 2**20,
                    startSeconds=self.start_seconds, phases=self.times)
        self.log("ready startSeconds=%.1f vramMb=%d" % (self.start_seconds, int(self.block.vram[0]) // 2**20))
        try:
            self.frame_loop()
        except Exception as e:
            self.block.state[0] = STATE_FAILED
            self.send_error("engine failed: %s" % e, fatal=True, trace=traceback.format_exc(),
                            include_trace=True)
            return 1
        self.block.state[0] = STATE_STOPPED
        self.status("stopped")
        return 0


def main(argv=None):
    a = parse_args(argv)
    ensure_std_handles()
    set_cache_env(a.cache_dir)
    sys.path.insert(0, a.port_dir)
    from komites_live.shm import SharedBlock
    pipe = Pipe(a.pipe)
    try:
        block = SharedBlock(a.shm, a.event)
    except OSError as e:
        log_line(a.log, "error: %s" % e)
        pipe.send({"op": "error", "message": str(e), "fatal": True})
        return 1
    try:
        return Engine(a, pipe, block).run()
    finally:
        pipe.close()


if __name__ == "__main__":
    sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    sys.exit(main())
