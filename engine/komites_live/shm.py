"""The engine's side of the Komites Live shared memory, mirroring src/engine/KomitesShm.h
(protocol v1). Offsets are fixed by that header's static_asserts; change both together."""
import ctypes
from ctypes import wintypes

import numpy as np

MAGIC = 0x53544D4B
PROTOCOL = 1
SAMPLE_RATE = 48000
FRAME = 1920
CHANNELS = 2
MAX_VOICES = 4
RING = 32

FLAG_RESET = 1
FLAG_SILENT_INPUT = 2

STATE_STARTING, STATE_LOADING, STATE_READY, STATE_FAILED, STATE_STOPPED = range(5)

HEADER_BYTES = 4096
VOICE_BYTES = 987456
BLOCK_BYTES = HEADER_BYTES + MAX_VOICES * VOICE_BYTES
# Within a voice block
IN_WRITE, IN_READ, OUT_WRITE, OUT_READ = 0, 64, 128, 192
IN_DROPPED, OUT_OVERRUN, ACTIVE = 256, 264, 272
IN_HEADERS, OUT_HEADERS, IN_AUDIO, OUT_AUDIO = 320, 2368, 4416, 495936

FRAME_HEADER = np.dtype({
    "names": ["streamFrame", "timelineSample", "lap", "epoch", "flags", "reserved0", "engineMs"],
    "formats": ["<i8", "<i8", "<u4", "<u4", "<u4", "<u4", "<f4"],
    "offsets": [0, 8, 16, 20, 24, 28, 32],
    "itemsize": 64,
})

_k32 = ctypes.WinDLL("kernel32", use_last_error=True)
_k32.OpenFileMappingW.argtypes = [wintypes.DWORD, wintypes.BOOL, wintypes.LPCWSTR]
_k32.OpenFileMappingW.restype = wintypes.HANDLE
_k32.MapViewOfFile.argtypes = [wintypes.HANDLE, wintypes.DWORD, wintypes.DWORD, wintypes.DWORD, ctypes.c_size_t]
_k32.MapViewOfFile.restype = ctypes.c_void_p
_k32.UnmapViewOfFile.argtypes = [ctypes.c_void_p]
_k32.OpenEventW.argtypes = [wintypes.DWORD, wintypes.BOOL, wintypes.LPCWSTR]
_k32.OpenEventW.restype = wintypes.HANDLE
_k32.WaitForSingleObject.argtypes = [wintypes.HANDLE, wintypes.DWORD]
_k32.WaitForSingleObject.restype = wintypes.DWORD
_k32.CloseHandle.argtypes = [wintypes.HANDLE]

FILE_MAP_ALL_ACCESS = 0x000F001F
SYNCHRONIZE = 0x00100000
EVENT_MODIFY_STATE = 0x0002


class _Voice:
    def __init__(self, raw, base):
        def u64(off):
            return raw[base + off:base + off + 8].view("<u8")
        self.in_write, self.in_read = u64(IN_WRITE), u64(IN_READ)
        self.out_write, self.out_read = u64(OUT_WRITE), u64(OUT_READ)
        self.in_dropped, self.out_overrun = u64(IN_DROPPED), u64(OUT_OVERRUN)
        self.active = raw[base + ACTIVE:base + ACTIVE + 4].view("<u4")
        hb = RING * 64
        self.in_headers = raw[base + IN_HEADERS:base + IN_HEADERS + hb].view(FRAME_HEADER)
        self.out_headers = raw[base + OUT_HEADERS:base + OUT_HEADERS + hb].view(FRAME_HEADER)
        ab = RING * FRAME * CHANNELS * 4
        self.in_audio = raw[base + IN_AUDIO:base + IN_AUDIO + ab].view("<f4").reshape(RING, FRAME, CHANNELS)
        self.out_audio = raw[base + OUT_AUDIO:base + OUT_AUDIO + ab].view("<f4").reshape(RING, FRAME, CHANNELS)

    def pending_input(self):
        return int(self.in_write[0]) - int(self.in_read[0])

    def take_input(self, audio_out):
        """Copies the oldest input frame into audio_out and returns its header (a copy), or None."""
        r = int(self.in_read[0])
        if int(self.in_write[0]) <= r:
            return None
        slot = r % RING
        header = self.in_headers[slot].copy()
        audio_out[:] = self.in_audio[slot]
        self.in_read[0] = r + 1
        return header

    def put_output(self, audio, header):
        w = int(self.out_write[0])
        if w - int(self.out_read[0]) >= RING:
            self.out_overrun[0] += 1
            return False
        slot = w % RING
        self.out_audio[slot] = audio
        self.out_headers[slot] = header
        self.out_write[0] = w + 1
        return True


class SharedBlock:
    """Opens Kantus's mapping and input event."""

    def __init__(self, mapping_name, event_name):
        self._map = _k32.OpenFileMappingW(FILE_MAP_ALL_ACCESS, False, mapping_name)
        if not self._map:
            raise OSError("cannot open the shared memory %s (error %d)" % (mapping_name, ctypes.get_last_error()))
        self._view = _k32.MapViewOfFile(self._map, FILE_MAP_ALL_ACCESS, 0, 0, BLOCK_BYTES)
        if not self._view:
            raise OSError("cannot map the shared memory (error %d)" % ctypes.get_last_error())
        self._event = _k32.OpenEventW(SYNCHRONIZE | EVENT_MODIFY_STATE, False, event_name)
        if not self._event:
            raise OSError("cannot open the input event %s (error %d)" % (event_name, ctypes.get_last_error()))
        raw = np.frombuffer((ctypes.c_uint8 * BLOCK_BYTES).from_address(self._view), dtype=np.uint8)
        self.raw = raw
        h = raw[:HEADER_BYTES]
        self.u32 = h[:32].view("<u4")
        self.state = h[32:36].view("<u4")
        self.heartbeat = h[40:48].view("<u8")
        self.last_ms = h[48:52].view("<f4")
        self.p95_ms = h[52:56].view("<f4")
        self.vram = h[56:64].view("<u8")
        if int(self.u32[0]) != MAGIC or int(self.u32[1]) != PROTOCOL:
            raise OSError("shared memory has magic %08x version %d, expected %08x version %d"
                          % (int(self.u32[0]), int(self.u32[1]), MAGIC, PROTOCOL))
        self.voices_in_use = int(self.u32[5])
        self.voices = [_Voice(raw, HEADER_BYTES + v * VOICE_BYTES) for v in range(MAX_VOICES)]

    def wait_input(self, timeout_ms):
        return _k32.WaitForSingleObject(self._event, timeout_ms) == 0

    def close(self):
        self.raw = None
        self.voices = []
        if self._view:
            _k32.UnmapViewOfFile(self._view)
            self._view = None
        for h in (self._event, self._map):
            if h:
                _k32.CloseHandle(h)
        self._event = self._map = None
