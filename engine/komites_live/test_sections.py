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
from komites_live.shm import FRAME, FRAME_HEADER, STATE_FAILED  # noqa: E402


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
        self.active = np.zeros(1, np.uint32)


class FakeBlock:
    def __init__(self):
        self.voices = [FakeVoiceStats()]
        self.state = np.zeros(1, np.uint32)


class FakeVoice:
    def __init__(self):
        self.rows = 1
        self.resets = 0
        self.control_kw = []

    def reset_voice(self):
        self.resets += 1

    def set_controls(self, **kw):
        self.control_kw.append(kw)


class FakeStyles:
    def __init__(self, tokens=None, error=None):
        self.calls = []
        self.tokens = tokens or [9] * 12
        self.error = error

    def text(self, prompt):
        self.calls.append(prompt)
        if self.error is not None:
            raise self.error
        return list(self.tokens)

    def audio(self, path):
        self.calls.append(path)
        if self.error is not None:
            raise self.error
        return list(self.tokens)

    def blend(self, prompt, path, weight):
        self.calls.append((prompt, path, weight))
        if self.error is not None:
            raise self.error
        return list(self.tokens)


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
        engine.voices = [FakeVoice() for _ in range(voices)]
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

    def test_clear_timed_drops_only_timed_sets(self):
        engine = self.make()
        self.queue(engine, {"op": "set", "voice": 0, "at": -1, "role": "bass"})
        self.queue(engine, {"op": "set", "voice": 0, "at": 5, "epoch": 1, "tacet": True})
        self.queue(engine, {"op": "set", "voice": 0, "at": 8, "epoch": 1, "tacet": True})
        engine.handle({"op": "clearTimed", "voice": 0})
        self.assertEqual(len(engine.pending[0]), 1)
        self.prepare(engine, 5, 1)
        self.assertFalse(engine.controls[0].tacet)
        self.assertEqual(engine.controls[0].role, "bass")

    def test_voice_generation_clears_timed_set_and_resets(self):
        engine = self.make()
        self.queue(engine, {"op": "set", "voice": 0, "at": 5, "epoch": 1,
                            "tokens": [7] * 12, "tacet": True})
        self.queue(engine, {"op": "set", "voice": 0, "at": -1, "role": "drums"})
        self.prepare(engine, 0, 1)
        self.assertFalse(engine.controls[0].tacet)
        self.assertEqual(engine.controls[0].role, "drums")
        self.assertEqual(len(engine.pending[0]), 1)
        engine.handle({"op": "voice", "voice": 0, "active": False, "generation": 1})
        self.assertEqual(engine.pending[0], [])
        engine.handle({"op": "voice", "voice": 0, "active": True, "generation": 2})
        self.prepare(engine, 5, 1)
        self.assertFalse(engine.controls[0].tacet)
        self.assertIsNone(engine.controls[0].role)
        self.assertIsNone(engine.controls[0].tokens)
        self.assertEqual(engine.voices[0].resets, 1)
        self.assertEqual(engine.pending[0], [])

    def test_text_style_set_does_not_embed_inline(self):
        engine = self.make()
        engine.styles = FakeStyles([9] * 12)
        self.queue(engine, {"op": "set", "voice": 0, "at": -1, "tokens": [5] * 12})
        self.prepare(engine, 0, 1)
        self.assertEqual(engine.controls[0].tokens, [5] * 12)
        engine.handle({"op": "set", "voice": 0, "at": -1, "style": {"text": "warm bass"}})
        self.assertEqual(engine.styles.calls, [])
        self.assertEqual(engine.controls[0].tokens, [5] * 12)
        engine.handle({"op": "set", "voice": 0, "at": -1, "style": {"text": "warm bass"}})
        self.assertEqual(engine.embed_q.qsize(), 1)
        item = engine.embed_q.get_nowait()
        engine._embed_one(item)
        self.assertEqual(engine.styles.calls, ["warm bass"])
        self.prepare(engine, 1, 1)
        self.assertEqual(engine.controls[0].tokens, [9] * 12)

    def test_text_style_change_enqueues_once_per_text(self):
        engine = self.make()
        engine.styles = FakeStyles([9] * 12)
        engine.handle({"op": "set", "voice": 0, "at": -1, "style": {"text": "one"}})
        engine.handle({"op": "set", "voice": 0, "at": -1, "style": {"text": "one"}})
        engine.handle({"op": "set", "voice": 0, "at": -1, "style": {"text": "two"}})
        self.assertEqual(engine.embed_q.qsize(), 2)
        self.assertEqual(engine.styles.calls, [])

    def test_embed_failure_carries_request_id(self):
        engine = self.make()
        engine.styles = FakeStyles(error=RuntimeError("bad clip"))
        engine._embed_one({"op": "embed", "id": "embed-7", "text": "broken"})
        error = engine.pipe.sent[-1]
        self.assertEqual(error["op"], "error")
        self.assertEqual(error["id"], "embed-7")
        self.assertFalse(error["fatal"])

    def test_hello_checks_protocol(self):
        engine = self.make()
        engine.handle({"op": "hello", "protocol": 1})
        reply = engine.pipe.sent[-1]
        self.assertEqual(reply["op"], "hello")
        self.assertEqual(reply["protocol"], 1)
        engine.handle({"op": "hello", "protocol": 999})
        error = engine.pipe.sent[-1]
        self.assertEqual(error["op"], "error")
        self.assertTrue(error["fatal"])
        self.assertEqual(error["message"],
                         "The Komites engine is a different version. Update engine/komites_live.")
        self.assertEqual(int(engine.block.state[0]), STATE_FAILED)


if __name__ == "__main__":
    unittest.main()
