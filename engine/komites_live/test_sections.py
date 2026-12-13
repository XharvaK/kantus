"""CPU tests for scheduled section sets: a set with `epoch` and `at >= 0` is held until its
voice's frames reach that epoch and frame, dropped once they carry a later epoch, and untimed
sets behave as before.

  cd engine && python -m unittest komites_live.test_sections -v
  python -m unittest engine.komites_live.test_sections
"""
import os
import sys
import unittest
from types import SimpleNamespace

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from komites_live.server import Engine  # noqa: E402
from komites_live.shm import FRAME, FRAME_HEADER  # noqa: E402


class FakePipe:
    def __init__(self):
        self.sent = []

    def send(self, obj):
        self.sent.append(obj)
        return True


class FakeLive:
    def reset(self):
        pass

    def push(self, audio):
        return False


class FakeVoiceStats:
    def __init__(self):
        self.in_read = np.zeros(1, np.uint64)
        self.out_write = np.zeros(1, np.uint64)
        self.in_dropped = np.zeros(1, np.uint64)
        self.out_overrun = np.zeros(1, np.uint64)


class FakeBlock:
    def __init__(self):
        self.voices = [FakeVoiceStats()]


def header(frame, epoch, flags=0):
    """A frame header as the ring hands it over: a numpy record, not a dict."""
    h = np.zeros(1, FRAME_HEADER)[0].copy()
    h["streamFrame"] = frame
    h["epoch"] = epoch
    h["flags"] = flags
    return h


class SectionsTest(unittest.TestCase):
    def make(self, voices=1):
        engine = Engine(SimpleNamespace(voices=voices, rows=1, log=None), FakePipe(), FakeBlock())
        engine.lives = [FakeLive() for _ in range(voices)]
        engine.voices = [SimpleNamespace(rows=1) for _ in range(voices)]
        self.audio = np.zeros((FRAME, 2), np.float32)
        return engine

    def prepare(self, engine, frame, epoch, voice=0):
        engine._prepare_voice(voice, header(frame, epoch), self.audio, [False])

    def queue(self, engine, message, voice=0):
        engine.handle(message)

    def test_timed_set_is_held_until_its_frame(self):
        engine = self.make()
        self.queue(engine, {"op": "set", "voice": 0, "at": 5, "epoch": 1,
                             "tokens": [7] * 12, "tacet": True})
        self.prepare(engine, 4, 1)
        self.assertFalse(engine.controls[0].tacet)
        self.assertIsNone(engine.controls[0].tokens)
        self.assertEqual(len(engine.pending[0]), 1)
        self.prepare(engine, 5, 1)
        self.assertTrue(engine.controls[0].tacet)
        self.assertEqual(engine.controls[0].tokens, [7] * 12)
        self.assertEqual(engine.pending[0], [])

    def test_set_waits_for_its_epoch(self):
        engine = self.make()
        self.queue(engine, {"op": "set", "voice": 0, "at": 0, "epoch": 3, "tacet": True})
        self.prepare(engine, 0, 2)
        self.assertFalse(engine.controls[0].tacet)
        self.assertEqual(len(engine.pending[0]), 1)
        self.prepare(engine, 0, 3)
        self.assertTrue(engine.controls[0].tacet)
        self.assertEqual(engine.pending[0], [])

    def test_drop_once_the_voice_has_a_later_epoch(self):
        engine = self.make()
        self.queue(engine, {"op": "set", "voice": 0, "at": 100, "epoch": 1, "tacet": True})
        self.prepare(engine, 0, 2)
        self.assertFalse(engine.controls[0].tacet)
        self.assertEqual(engine.pending[0], [])
        self.assertEqual(engine.dropped_timed_sets[0], 1)
        stats = engine.stats_message()
        self.assertEqual(stats["voices"][0]["droppedTimedSets"], 1)

    def test_untimed_sets_are_unchanged(self):
        engine = self.make()
        engine.handle({"op": "set", "voice": 0, "at": -1, "tacet": True})
        self.prepare(engine, 0, 5)
        self.assertTrue(engine.controls[0].tacet)
        self.assertEqual(engine.dropped_timed_sets[0], 0)

        # A timed set without an epoch is held until its frame, then applied; no epoch drops it.
        self.queue(engine, {"op": "set", "voice": 0, "at": 10, "tacet": False})
        self.prepare(engine, 0, 5)
        self.assertTrue(engine.controls[0].tacet)
        self.prepare(engine, 10, 6)
        self.assertFalse(engine.controls[0].tacet)
        self.assertEqual(engine.dropped_timed_sets[0], 0)

    def test_top_level_tokens_become_the_style(self):
        engine = self.make()
        engine.handle({"op": "set", "voice": 0, "at": 0, "epoch": 1,
                       "tokens": list(range(12)), "tacet": False})
        self.prepare(engine, 0, 1)
        self.assertEqual(engine.controls[0].tokens, list(range(12)))

    def test_timed_sets_keep_their_order(self):
        engine = self.make()
        self.queue(engine, {"op": "set", "voice": 0, "at": 2, "epoch": 1, "tacet": True})
        self.queue(engine, {"op": "set", "voice": 0, "at": 4, "epoch": 1, "tacet": False})
        self.prepare(engine, 3, 1)
        self.assertTrue(engine.controls[0].tacet)
        self.prepare(engine, 4, 1)
        self.assertFalse(engine.controls[0].tacet)


if __name__ == "__main__":
    unittest.main()
