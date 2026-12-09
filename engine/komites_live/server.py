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

ROLE_NAMES = ("bass", "drums", "other", "bass+drums", "bass+other", "drums+other", "bass+drums+other")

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
    ap.add_argument("--no-compile", action="store_true")
    return ap.parse_args(argv)


def set_cache_env(cache_dir):
    """Persistent compile caches on a short path. Must run before torch or triton is imported."""
    os.makedirs(cache_dir, exist_ok=True)
    os.environ.setdefault("TORCHINDUCTOR_CACHE_DIR", os.path.join(cache_dir, "inductor"))
    os.environ.setdefault("TRITON_CACHE_DIR", os.path.join(cache_dir, "triton"))
    os.environ.setdefault("TORCHINDUCTOR_FX_GRAPH_CACHE", "1")
    os.environ.setdefault("TORCHINDUCTOR_AUTOGRAD_CACHE", "1")


class Engine:
    def __init__(self, args, pipe, block):
        self.a, self.pipe, self.block = args, pipe, block
        self.quit = threading.Event()
        self.pending = [[] for _ in range(args.voices)]  # resolved "set" messages per voice
        self.pending_lock = threading.Lock()
        self.style_full = [None] * args.voices
        self.levels = [6] * args.voices
        self.frame_ms = []
        self.t_start = time.perf_counter()
        self.styles = None
        self.embed_q = queue.Queue()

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
        for v in range(a.voices):
            voice = Voice(model, enc, dec, quant, rows=a.rows)
            voice.capture(pool)
            pool = voice.pool()
            self.voices.append(voice)
            phase("capture voice %d" % v, 0.45 + 0.5 * (v + 1) / a.voices)
        torch.cuda.synchronize()
        self.styles = Styles(a.musiccoca_dir)
        self.times = times
        self.start_seconds = round(time.perf_counter() - self.t_start, 1)
        self.block.vram[0] = int(torch.cuda.memory_reserved())

    # ------------------------------------------------------------------ controls
    def resolve_style(self, style):
        if "tokens" in style:
            return [int(t) for t in style["tokens"]][:12]
        if "text" in style:
            return self.styles.text(str(style["text"]))
        if "wav" in style:
            return self.styles.audio(str(style["wav"]))
        raise ValueError("style needs tokens, text or wav")

    def handle(self, msg):
        op = msg.get("op")
        if op == "hello":
            self.pipe.send({"op": "hello", "protocol": 1, "engine": "komites-live mrt3"})
        elif op == "set":
            v = int(msg.get("voice", 0))
            if not 0 <= v < self.a.voices:
                raise ValueError("no voice %d" % v)
            m = dict(msg)
            if isinstance(m.get("style"), dict):
                m["styleTokens"] = self.resolve_style(m["style"])
            with self.pending_lock:
                self.pending[v].append(m)
        elif op == "voice":
            v = int(msg.get("voice", 0))
            self.block.voices[v].active[0] = 1 if msg.get("active", True) else 0
        elif op == "embed":
            self.embed_q.put(msg)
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
                    self.pipe.send({"op": "error", "message": "%s: %s" % (type(e).__name__, e), "fatal": False})
            time.sleep(0.005)

    def embed_loop(self):
        while not self.quit.is_set():
            try:
                msg = self.embed_q.get(timeout=0.1)
            except queue.Empty:
                continue
            try:
                style = {k: msg[k] for k in ("text", "wav") if k in msg}
                self.pipe.send({"op": "embedded", "id": msg.get("id"), "tokens": self.resolve_style(style)})
            except Exception as e:
                self.pipe.send({"op": "error", "id": msg.get("id"), "message": "embed: %s" % e, "fatal": False})

    def apply(self, v, m):
        from komites_live.style import at_levels
        voice = self.voices[v]
        kw = {}
        if "role" in m:
            r = m["role"]
            kw["role"] = None if r is None else ROLE_NAMES.index(r)
        if "styleTokens" in m:
            self.style_full[v] = m["styleTokens"]
        if "styleLevels" in m:
            self.levels[v] = int(m["styleLevels"])
        if "styleTokens" in m or "styleLevels" in m:
            kw["style"] = None if self.style_full[v] is None else at_levels(self.style_full[v], self.levels[v])
        for src, dst in (("cfgStyle", "cfg_musiccoca"), ("cfgAudio", "cfg_audio"), ("cfgRole", "cfg_role"),
                         ("temperature", "temperature"), ("topK", "top_k"), ("logitGuidance", "logit_guidance"),
                         ("tacet", "force_silence"), ("seed", "seed")):
            if src in m:
                kw[dst] = m[src]
        voice.set_controls(**kw)

    def send_stats(self):
        import numpy as np
        ms = self.frame_ms[-250:]
        msg = {"op": "stats",
               "frameMs": round(ms[-1], 2) if ms else 0.0,
               "p95FrameMs": round(float(np.percentile(ms, 95)), 2) if ms else 0.0,
               "voices": [{"in": int(b.in_read[0]), "out": int(b.out_write[0]),
                           "inDropped": int(b.in_dropped[0]), "outOverrun": int(b.out_overrun[0])}
                          for b in self.block.voices[:self.a.voices]]}
        self.pipe.send(msg)

    # ------------------------------------------------------------------ frames
    def frame_loop(self):
        import numpy as np
        import torch
        from komites_live.shm import FLAG_RESET, FRAME

        _k32.SetThreadPriority(_k32.GetCurrentThread(), 2)  # THREAD_PRIORITY_HIGHEST
        nv = self.a.voices
        ins = [np.zeros((FRAME, 2), np.float32) for _ in range(nv)]
        outs = [np.zeros((FRAME, 2), np.float32) for _ in range(nv)]
        reset_echo = [False] * nv
        last_stats = time.monotonic()
        idle_since = time.monotonic()
        keep = torch.zeros(512, 512, device="cuda", dtype=torch.float16)
        while not self.quit.is_set():
            self.block.wait_input(5)
            while not self.quit.is_set():
                batch = []
                for v in range(nv):
                    hb = self.block.voices[v]
                    header = hb.take_input(ins[v])
                    if header is None:
                        continue
                    c = int(header["streamFrame"])
                    voice = self.voices[v]
                    if int(header["flags"]) & FLAG_RESET:
                        voice.reset_voice()
                        reset_echo[v] = True
                    with self.pending_lock:
                        due = [m for m in self.pending[v] if int(m.get("at", -1)) < 0 or int(m["at"]) <= c]
                        self.pending[v] = [m for m in self.pending[v] if m not in due]
                    for m in due:
                        try:
                            self.apply(v, m)
                        except Exception as e:
                            self.pipe.send({"op": "error", "message": "set: %s" % e, "fatal": False})
                    voice.submit(ins[v])
                    batch.append((v, header))
                if not batch:
                    break
                t = time.perf_counter()
                torch.cuda.current_stream().synchronize()
                ms = (time.perf_counter() - t) * 1000.0
                self.frame_ms.append(ms)
                if len(self.frame_ms) > 5000:
                    del self.frame_ms[:2500]
                for v, header in batch:
                    self.voices[v].collect(outs[v])
                    out = header.copy()
                    out["engineMs"] = ms
                    out["flags"] = FLAG_RESET if reset_echo[v] else 0
                    reset_echo[v] = False
                    self.block.voices[v].put_output(outs[v], out)
                self.block.last_ms[0] = ms
                idle_since = time.monotonic()
            now = time.monotonic()
            if now - last_stats > 2.0:
                last_stats = now
                if self.frame_ms:
                    self.block.p95_ms[0] = float(np.percentile(self.frame_ms[-250:], 95))
                self.block.vram[0] = int(torch.cuda.memory_reserved())
                self.send_stats()
            if now - idle_since > 0.2:  # keep the GPU's clocks up between frames
                torch.mm(keep, keep)
                idle_since = now - 0.1

    def run(self):
        from komites_live.shm import STATE_FAILED, STATE_LOADING, STATE_READY, STATE_STOPPED
        threading.Thread(target=self.heartbeat_loop, daemon=True).start()
        self.block.state[0] = STATE_LOADING
        try:
            self.load()
        except Exception as e:
            self.block.state[0] = STATE_FAILED
            self.pipe.send({"op": "error", "message": "load failed: %s" % e, "fatal": True,
                            "trace": traceback.format_exc()[-2000:]})
            return 1
        threading.Thread(target=self.control_loop, daemon=True).start()
        threading.Thread(target=self.embed_loop, daemon=True).start()
        self.block.state[0] = STATE_READY
        self.status("ready", frameMs=0.0, vramMb=int(self.block.vram[0]) // 2**20,
                    startSeconds=self.start_seconds, phases=self.times)
        try:
            self.frame_loop()
        except Exception as e:
            self.block.state[0] = STATE_FAILED
            self.pipe.send({"op": "error", "message": "engine failed: %s" % e, "fatal": True,
                            "trace": traceback.format_exc()[-2000:]})
            return 1
        self.block.state[0] = STATE_STOPPED
        self.status("stopped")
        return 0


def main(argv=None):
    a = parse_args(argv)
    set_cache_env(a.cache_dir)
    sys.path.insert(0, a.port_dir)
    from komites_live.shm import SharedBlock
    pipe = Pipe(a.pipe)
    try:
        block = SharedBlock(a.shm, a.event)
    except OSError as e:
        pipe.send({"op": "error", "message": str(e), "fatal": True})
        return 1
    try:
        return Engine(a, pipe, block).run()
    finally:
        pipe.close()


if __name__ == "__main__":
    sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
    sys.exit(main())
