"""Stand-in for Kantus's side of protocol v1, for checking the engine without Kantus.

Creates the shared memory, input event and pipe the way KomitesEngineClient does, starts
server.py headless, feeds a WAV file frame by frame at real-time pace (or faster), places each
answer at c + 6 and writes the part and a mix. Prints start-up time and frame timing as JSON.

  python host_smoke.py --python <venv python> --input in.wav --out out_dir --role bass
      --prompt "slap bass" --port-dir ... --model-dir ... --musiccoca-dir ... --cache-dir ..."""
import argparse
import ctypes
import json
import os
import subprocess
import sys
import threading
import time
from ctypes import wintypes

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from komites_live import shm as S  # noqa: E402

k32 = ctypes.WinDLL("kernel32", use_last_error=True)
k32.CreateFileMappingW.argtypes = [wintypes.HANDLE, ctypes.c_void_p, wintypes.DWORD, wintypes.DWORD,
                                   wintypes.DWORD, wintypes.LPCWSTR]
k32.CreateFileMappingW.restype = wintypes.HANDLE
k32.MapViewOfFile.argtypes = [wintypes.HANDLE, wintypes.DWORD, wintypes.DWORD, wintypes.DWORD, ctypes.c_size_t]
k32.MapViewOfFile.restype = ctypes.c_void_p
k32.CreateEventW.argtypes = [ctypes.c_void_p, wintypes.BOOL, wintypes.BOOL, wintypes.LPCWSTR]
k32.CreateEventW.restype = wintypes.HANDLE
k32.SetEvent.argtypes = [wintypes.HANDLE]
k32.CreateNamedPipeW.argtypes = [wintypes.LPCWSTR, wintypes.DWORD, wintypes.DWORD, wintypes.DWORD,
                                 wintypes.DWORD, wintypes.DWORD, wintypes.DWORD, ctypes.c_void_p]
k32.CreateNamedPipeW.restype = wintypes.HANDLE
k32.ConnectNamedPipe.argtypes = [wintypes.HANDLE, ctypes.c_void_p]
k32.PeekNamedPipe.argtypes = [wintypes.HANDLE, ctypes.c_void_p, wintypes.DWORD, ctypes.c_void_p,
                              ctypes.POINTER(wintypes.DWORD), ctypes.c_void_p]
k32.ReadFile.argtypes = [wintypes.HANDLE, ctypes.c_void_p, wintypes.DWORD, ctypes.POINTER(wintypes.DWORD), ctypes.c_void_p]
k32.WriteFile.argtypes = [wintypes.HANDLE, ctypes.c_void_p, wintypes.DWORD, ctypes.POINTER(wintypes.DWORD), ctypes.c_void_p]
INVALID = wintypes.HANDLE(-1).value
CREATE_NO_WINDOW = 0x08000000
FRAME = S.FRAME


class Host:
    def __init__(self, voices):
        tag = "%d-%d" % (os.getpid(), int(time.time() * 1000) % 100000)
        self.map_name = "Local\\KantusKomites-smoke-" + tag
        self.event_name = self.map_name + "-in"
        self.pipe_name = "\\\\.\\pipe\\kantus-komites-smoke-" + tag
        self.hmap = k32.CreateFileMappingW(INVALID, None, 0x04, 0, S.BLOCK_BYTES, self.map_name)
        view = k32.MapViewOfFile(self.hmap, S.FILE_MAP_ALL_ACCESS, 0, 0, S.BLOCK_BYTES)
        raw = np.frombuffer((ctypes.c_uint8 * S.BLOCK_BYTES).from_address(view), dtype=np.uint8)
        u32 = raw[:32].view("<u4")
        u32[:8] = [S.MAGIC, S.PROTOCOL, S.SAMPLE_RATE, S.FRAME, S.CHANNELS, voices, S.RING, 0]
        self.raw = raw
        self.state = raw[32:36].view("<u4")
        self.heartbeat = raw[40:48].view("<u8")
        self.voices = [S._Voice(raw, S.HEADER_BYTES + v * S.VOICE_BYTES) for v in range(S.MAX_VOICES)]
        self.hevent = k32.CreateEventW(None, False, False, self.event_name)
        self.hpipe = k32.CreateNamedPipeW(self.pipe_name, 0x3, 0, 1, 65536, 65536, 0, None)
        self.buf = b""
        self.lines = []
        self.lock = threading.Lock()

    def connect(self, timeout_s=30):
        done = threading.Event()
        threading.Thread(target=lambda: (k32.ConnectNamedPipe(self.hpipe, None), done.set()), daemon=True).start()
        return done.wait(timeout_s)

    def send(self, obj):
        data = (json.dumps(obj) + "\n").encode()
        n = wintypes.DWORD(0)
        with self.lock:
            return bool(k32.WriteFile(self.hpipe, data, len(data), ctypes.byref(n), None))

    def poll(self):
        avail = wintypes.DWORD(0)
        with self.lock:
            if not k32.PeekNamedPipe(self.hpipe, None, 0, None, ctypes.byref(avail), None):
                return None
            if avail.value:
                b = ctypes.create_string_buffer(avail.value)
                n = wintypes.DWORD(0)
                k32.ReadFile(self.hpipe, b, avail.value, ctypes.byref(n), None)
                self.buf += b.raw[:n.value]
        out = []
        while b"\n" in self.buf:
            line, self.buf = self.buf.split(b"\n", 1)
            out.append(json.loads(line))
        self.lines += out
        return out

    def wait_for(self, pred, timeout_s, on_line=None):
        end = time.monotonic() + timeout_s
        while time.monotonic() < end:
            for m in self.poll() or []:
                if on_line:
                    on_line(m)
                if pred(m):
                    return m
            time.sleep(0.01)
        return None

    def push(self, v, audio, header):
        b = self.voices[v]
        w = int(b.in_write[0])
        if w - int(b.in_read[0]) >= S.RING:
            b.in_dropped[0] += 1
            return False
        slot = w % S.RING
        b.in_audio[slot] = audio
        b.in_headers[slot] = header
        b.in_write[0] = w + 1
        return True

    def pop(self, v):
        b = self.voices[v]
        r = int(b.out_read[0])
        if int(b.out_write[0]) <= r:
            return None
        slot = r % S.RING
        a, h = b.out_audio[slot].copy(), b.out_headers[slot].copy()
        b.out_read[0] = r + 1
        return a, h


def read48(path):
    import soundfile as sf
    from scipy.signal import resample_poly
    x, sr = sf.read(path, dtype="float32", always_2d=True)
    if x.shape[1] == 1:
        x = np.repeat(x, 2, 1)
    x = x[:, :2]
    if sr != 48000:
        g = np.gcd(sr, 48000)
        x = resample_poly(x, 48000 // g, sr // g, axis=0).astype(np.float32)
    return x


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--python", required=True)
    ap.add_argument("--input", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--role", default="bass")
    ap.add_argument("--prompt", default="funk electric bass")
    ap.add_argument("--levels", type=int, default=6)
    ap.add_argument("--seconds", type=float, default=30)
    ap.add_argument("--voices", type=int, default=1)
    ap.add_argument("--rows", type=int, default=1)
    ap.add_argument("--toggle-tighter", type=float, default=0.0,
                    help="send tighterStyle true/false alternately every N seconds (voice 0)")
    ap.add_argument("--mirror", type=float, default=None, help="set voice 0's mirror once at start")
    ap.add_argument("--log", default=None, help="passed to the server as --log")
    ap.add_argument("--fast", action="store_true", help="feed as fast as the engine answers, not in real time")
    ap.add_argument("--port-dir", required=True)
    ap.add_argument("--model-dir", required=True)
    ap.add_argument("--musiccoca-dir", required=True)
    ap.add_argument("--cache-dir", required=True)
    a = ap.parse_args()
    os.makedirs(a.out, exist_ok=True)
    import soundfile as sf

    host = Host(a.voices)
    server = os.path.join(os.path.dirname(os.path.abspath(__file__)), "server.py")
    cmd = [a.python, "-u", server, "--shm", host.map_name, "--event", host.event_name, "--pipe", host.pipe_name,
           "--voices", str(a.voices), "--rows", str(a.rows), "--port-dir", a.port_dir, "--model-dir", a.model_dir,
           "--musiccoca-dir", a.musiccoca_dir, "--cache-dir", a.cache_dir]
    if a.log:
        cmd += ["--log", a.log]
    log = open(os.path.join(a.out, "server.log"), "w", encoding="utf-8")
    t0 = time.perf_counter()
    proc = subprocess.Popen(cmd, stdout=log, stderr=subprocess.STDOUT, creationflags=CREATE_NO_WINDOW)
    if not host.connect(60):
        print(json.dumps({"error": "engine never connected"}))
        proc.kill()
        return 1
    host.send({"op": "hello", "protocol": 1})
    progress = []
    ready = host.wait_for(lambda m: m.get("op") == "status" and m.get("state") == "ready"
                          or m.get("op") == "error" and m.get("fatal"), 1800,
                          on_line=lambda m: progress.append((round(time.perf_counter() - t0, 1), m)))
    start_s = time.perf_counter() - t0
    if not ready or ready.get("op") == "error":
        print(json.dumps({"error": ready, "progress": progress}, default=str))
        proc.kill()
        return 1
    for v in range(a.voices):
        role = a.role.split(",")[v % len(a.role.split(","))]
        prompt = a.prompt.split("|")[v % len(a.prompt.split("|"))]
        host.send({"op": "set", "voice": v, "at": -1, "role": role, "style": {"text": prompt},
                   "styleLevels": a.levels, "seed": 7 + v})
        host.send({"op": "voice", "voice": v, "active": True})
    if a.mirror is not None:
        host.send({"op": "set", "voice": 0, "at": -1, "mirror": a.mirror})
    time.sleep(1.0)  # let the text embed land before frame 0

    x = read48(a.input)[:int(a.seconds * 48000)]
    n = len(x) // FRAME
    x = x[:n * FRAME]
    peak = np.abs(x).max() + 1e-9
    x = x * min(1.0, 0.5 / peak)
    parts = [np.zeros((n * FRAME + 8 * FRAME, 2), np.float32) for _ in range(a.voices)]
    ms, got = [], [0] * a.voices
    late = 0
    tstart = time.perf_counter()
    timeline = []

    def observe(m):
        if m.get("op") == "stats":
            timeline.append({"t": round(time.perf_counter() - tstart, 1),
                             "rows": [v.get("rows") for v in m.get("voices", [])],
                             "liveStyleAge": [v.get("liveStyleAge") for v in m.get("voices", [])]})

    toggle_on = not (a.rows == 2)
    next_toggle = tstart + a.toggle_tighter if a.toggle_tighter > 0 else None
    c = 0
    while min(got) < n:
        if c < n:
            due = tstart + c * 0.04
            if a.fast or time.perf_counter() >= due:
                if all(int(host.voices[v].in_write[0]) - got[v] < S.RING - 2 for v in range(a.voices)):
                    h = np.zeros((), S.FRAME_HEADER)
                    h["streamFrame"], h["timelineSample"], h["epoch"] = c, c * FRAME, 1
                    if c == 0:
                        h["flags"] = S.FLAG_RESET
                    for v in range(a.voices):
                        host.push(v, x[c * FRAME:(c + 1) * FRAME], h)
                    k32.SetEvent(host.hevent)
                    c += 1
        for v in range(a.voices):
            while True:
                r = host.pop(v)
                if r is None:
                    break
                audio, h = r
                fc = int(h["streamFrame"])
                pos = (fc + 6) * FRAME
                parts[v][pos:pos + FRAME] = audio
                if v == 0:
                    ms.append(float(h["engineMs"]))
                    # real-time check: the answer to c is needed by the time frame c+6 plays
                    if not a.fast and time.perf_counter() > tstart + (fc + 6) * 0.04 - 0.02:
                        late += 1
                got[v] += 1
        for m in host.poll() or []:
            observe(m)
        if next_toggle is not None and time.perf_counter() >= next_toggle:
            host.send({"op": "set", "voice": 0, "at": -1, "tighterStyle": toggle_on})
            toggle_on = not toggle_on
            next_toggle += a.toggle_tighter
            if next_toggle <= time.perf_counter():
                next_toggle = time.perf_counter() + a.toggle_tighter
        time.sleep(0.001)
    wall = time.perf_counter() - tstart
    host.send({"op": "stats"})
    stats = host.wait_for(lambda m: m.get("op") == "stats", 5)
    if stats is not None:
        observe(stats)
    host.send({"op": "quit"})
    stopped = host.wait_for(lambda m: m.get("op") == "status" and m.get("state") == "stopped", 10)
    try:
        proc.wait(10)
    except subprocess.TimeoutExpired:
        proc.kill()
    msa = np.array(ms[5:]) if len(ms) > 5 else np.array(ms)
    mix = x.copy()
    for v in range(a.voices):
        p = parts[v][:len(x)]
        sf.write(os.path.join(a.out, "part%d.wav" % v), p, 48000, subtype="PCM_24")
        mix = mix + p
    mix *= min(1.0, 0.95 / (np.abs(mix).max() + 1e-9))
    sf.write(os.path.join(a.out, "mix.wav"), mix, 48000, subtype="PCM_24")
    res = {"start_seconds": round(start_s, 1), "ready": ready, "frames": n, "wall_s": round(wall, 1),
           "frame_ms_mean": round(float(msa.mean()), 2), "p50": round(float(np.percentile(msa, 50)), 2),
           "p95": round(float(np.percentile(msa, 95)), 2), "p99": round(float(np.percentile(msa, 99)), 2),
           "max": round(float(msa.max()), 2), "late_frames": late,
           "part_rms_db": [round(20 * np.log10(np.sqrt((parts[v] ** 2).mean()) + 1e-12), 1) for v in range(a.voices)],
           "stats": stats, "stats_timeline": timeline, "stopped": bool(stopped), "exit": proc.returncode,
           "errors": [m for m in host.lines if m.get("op") == "error"],
           "progress": [(t, m.get("message"), m.get("progress")) for t, m in progress if m.get("op") == "status"]}
    json.dump(res, open(os.path.join(a.out, "result.json"), "w"), indent=1, default=str)
    print(json.dumps(res, default=str))
    return 0


if __name__ == "__main__":
    sys.exit(main())
