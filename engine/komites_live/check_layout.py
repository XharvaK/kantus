"""Checks that shm.py's offsets match src/engine/KomitesShm.h's static_asserts. No GPU needed.

  python check_layout.py   (exit 0 when they match)"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
from komites_live import shm as S  # noqa: E402

HEADER = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "src", "engine", "KomitesShm.h")

EXPECT = {
    ("sizeof", "VoiceBlock"): S.VOICE_BYTES, ("sizeof", "SharedHeader"): S.HEADER_BYTES,
    ("offsetof", "VoiceBlock, out"): S.OUT_WRITE, ("offsetof", "VoiceBlock, stats"): S.IN_DROPPED,
    ("offsetof", "VoiceBlock, inHeaders"): S.IN_HEADERS, ("offsetof", "VoiceBlock, outHeaders"): S.OUT_HEADERS,
    ("offsetof", "VoiceBlock, inAudio"): S.IN_AUDIO, ("offsetof", "VoiceBlock, outAudio"): S.OUT_AUDIO,
    ("offsetof", "RingCounters, read"): S.IN_READ, ("offsetof", "VoiceStats, active"): S.ACTIVE - S.IN_DROPPED,
    ("offsetof", "SharedHeader, engineState"): 32, ("offsetof", "SharedHeader, heartbeat"): 40,
    ("offsetof", "SharedHeader, lastFrameMs"): 48, ("offsetof", "SharedHeader, p95FrameMs"): 52,
    ("offsetof", "SharedHeader, vramBytes"): 56, ("offsetof", "SharedBlock, voices"): S.HEADER_BYTES,
    ("sizeof", "FrameHeader"): S.FRAME_HEADER.itemsize,
}
for name in ("timelineSample", "lap", "epoch", "flags", "engineMs"):
    EXPECT[("offsetof", "FrameHeader, " + name)] = S.FRAME_HEADER.fields[name][1]


def main():
    text = open(HEADER, encoding="utf-8").read()
    found = {(m.group(1), m.group(2).strip()): int(m.group(3))
             for m in re.finditer(r"static_assert \((sizeof|offsetof) \(([^)]*)\) == (\d+)\)", text)}
    consts = {"kMagic": (r"kMagic = 0x([0-9A-Fa-f]+)u", S.MAGIC, 16), "kProtocolVersion": (r"kProtocolVersion = (\d+)", S.PROTOCOL, 10),
              "kFrameSamples": (r"kFrameSamples = (\d+)", S.FRAME, 10), "kMaxVoices": (r"kMaxVoices = (\d+)", S.MAX_VOICES, 10),
              "kRingFrames": (r"kRingFrames = (\d+)", S.RING, 10)}
    bad = []
    for key, want in EXPECT.items():
        if found.get(key) != want:
            bad.append("%s(%s): header %s, shm.py %s" % (key[0], key[1], found.get(key), want))
    for name, (rx, want, base) in consts.items():
        m = re.search(rx, text)
        if not m or int(m.group(1), base) != want:
            bad.append("%s: header %s, shm.py %s" % (name, m and m.group(1), want))
    flags = {"kFlagReset": S.FLAG_RESET, "kFlagSilentInput": S.FLAG_SILENT_INPUT}
    for name, want in flags.items():
        m = re.search(name + r" = 1u << (\d+)", text)
        if not m or 1 << int(m.group(1)) != want:
            bad.append(name)
    print("\n".join(bad) if bad else "layout ok: %d checks" % (len(EXPECT) + len(consts) + len(flags)))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
