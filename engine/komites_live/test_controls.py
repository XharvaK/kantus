"""CPU tests for the Komites Live L1 control mapping and live style window.

  cd engine && python -m unittest komites_live.test_controls -v"""
import os
import sys
import unittest

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from komites_live.controls import ROLE_NAMES, VoiceControls  # noqa: E402
from komites_live.live_style import LiveStyle  # noqa: E402
from komites_live.style import at_levels  # noqa: E402

PORT_KEYS = {"style", "live_style", "role", "mirror_obeys_role", "cfg_musiccoca", "cfg_audio",
             "cfg_role", "temperature", "top_k", "dad_alpha", "logit_guidance", "coarse_style",
             "fine_style", "cutoff", "forced_silence_frames", "force_silence"}


class ControlsTest(unittest.TestCase):
    def test_defaults(self):
        c = VoiceControls()
        pc = c.port_controls()
        self.assertEqual(set(pc), PORT_KEYS)
        self.assertEqual(c.rows(), 1)
        self.assertFalse(pc["logit_guidance"])
        self.assertIsNone(pc["style"])
        self.assertEqual(pc["dad_alpha"], 1.0)
        self.assertEqual(pc["top_k"], 30)
        self.assertEqual(pc["cfg_musiccoca"], 1.4)

    def test_partial_sets_keep_fields(self):
        c = VoiceControls()
        c.apply({"op": "set", "voice": 0, "at": -1, "role": "bass", "unknown": 7})
        c.apply({"temperature": 0.5})
        pc = c.port_controls()
        self.assertEqual(pc["role"], ROLE_NAMES.index("bass"))
        self.assertEqual(pc["temperature"], 0.5)

    def test_tighter_style_defaults(self):
        c = VoiceControls()
        c.apply({"tighterStyle": True})
        pc = c.port_controls()
        self.assertEqual(c.rows(), 2)
        self.assertTrue(pc["logit_guidance"])
        self.assertEqual(pc["coarse_style"], -0.7)
        self.assertEqual(pc["fine_style"], -0.7)

    def test_mirror_rows(self):
        c = VoiceControls()
        c.apply({"mirror": 0.4})
        pc = c.port_controls()
        self.assertEqual(c.rows(), 2)
        self.assertEqual(pc["coarse_style"], 0.4)
        self.assertEqual(pc["fine_style"], 0.4)
        c = VoiceControls()
        c.apply({"mirror": 0})
        self.assertEqual(c.rows(), 1)

    def test_classic_mirror(self):
        base = list(range(100, 112))
        live = [900 + i for i in range(12)]
        c = VoiceControls()
        c.apply({"styleTokens": base, "styleLevels": 6, "mirrorMode": "classic", "mirror": 0.6})
        c.set_live_tokens(live)
        pc = c.port_controls()
        self.assertEqual(pc["style"], at_levels(live, 6))
        self.assertEqual(c.rows(), 1)
        self.assertEqual(pc["logit_guidance"], False)
        self.assertEqual(pc["coarse_style"], 0.0)
        self.assertEqual(pc["fine_style"], 0.0)
        c.apply({"mirror": 0.4})
        self.assertEqual(c.port_controls()["style"], at_levels(base, 6))

    def test_nudges(self):
        c = VoiceControls()
        c.apply({"styleTokens": [10] * 12, "styleNudge": [1, 2, 3], "styleLevels": 12})
        self.assertEqual(c.port_controls()["style"],
                         [10, 11, 13, 16, 16, 16, 16, 16, 16, 16, 16, 16])
        c = VoiceControls()
        base = [10] * 12
        base[1] = 1023
        c.apply({"styleTokens": base, "styleNudge": [1, 0, 0], "styleLevels": 12})
        style = c.port_controls()["style"]
        self.assertEqual(style[0], 10)
        self.assertEqual(style[1], 0)
        c = VoiceControls()
        base = [10] * 12
        base[0] = -1
        c.apply({"styleTokens": base, "styleNudge": [1, 2, 3], "styleLevels": 12})
        self.assertEqual(c.port_controls()["style"][0], -1)
        c.apply({"styleLevels": 6})
        self.assertEqual(c.port_controls()["style"][6:], [-1] * 6)

    def test_style_link(self):
        c = VoiceControls()
        c.apply({"styleLink": True, "coarseStyle": -0.3})
        pc = c.port_controls()
        self.assertEqual(pc["coarse_style"], -0.3)
        self.assertEqual(pc["fine_style"], -0.3)
        c = VoiceControls()
        c.apply({"styleLink": False, "coarseStyle": -0.3})
        pc = c.port_controls()
        self.assertEqual(pc["coarse_style"], -0.3)
        self.assertEqual(pc["fine_style"], -0.7)

    def test_wander(self):
        c = VoiceControls()
        c.apply({"wander": 2.0})
        for _ in range(49):
            self.assertFalse(c.tick(0.04))
        self.assertTrue(c.tick(0.04))
        self.assertEqual(c.styleNudge[2], 1)

    def test_roles(self):
        c = VoiceControls()
        c.apply({"role": None})
        self.assertIsNone(c.port_controls()["role"])
        c.apply({"role": "bass+drums"})
        self.assertEqual(c.port_controls()["role"], ROLE_NAMES.index("bass+drums"))

    def test_seed_once(self):
        c = VoiceControls()
        c.apply({"seed": 5})
        self.assertEqual(c.take_seed(), 5)
        self.assertIsNone(c.take_seed())

    def test_mirror_bool(self):
        c = VoiceControls()
        c.apply({"mirror": True})
        self.assertEqual(c.mirror, 1.0)
        self.assertEqual(c.rows(), 2)


class LiveStyleTest(unittest.TestCase):
    def make(self):
        return LiveStyle(lambda win: np.ones(8, np.float32), lambda emb: list(range(12)))

    @staticmethod
    def frame(value=0.1):
        return np.full((1920, 2), value, np.float32)

    def test_push_cadence_and_compute(self):
        live = self.make()
        f = self.frame()
        r = [live.push(f) for _ in range(200)]
        self.assertFalse(any(r[:199]))
        self.assertTrue(r[199])
        toks = live.compute(live.snapshot())
        self.assertEqual(toks, list(range(12)))
        r = [live.push(f) for _ in range(25)]
        self.assertFalse(any(r[:24]))
        self.assertTrue(r[24])

    def test_silence(self):
        live = self.make()
        for _ in range(200):
            live.push(self.frame(0.0))
        self.assertIsNone(live.compute(live.snapshot()))

    def test_reset(self):
        live = self.make()
        f = self.frame()
        for _ in range(200):
            live.push(f)
        live.reset()
        r = [live.push(f) for _ in range(200)]
        self.assertFalse(any(r[:199]))
        self.assertTrue(r[199])

    def test_ring_is_reused(self):
        live = self.make()
        ring = live.buf
        f = self.frame()
        for _ in range(1000):
            live.push(f)
        self.assertIs(live.buf, ring)


if __name__ == "__main__":
    unittest.main()
