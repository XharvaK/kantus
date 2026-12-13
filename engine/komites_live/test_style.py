"""CPU tests for clip styles: Styles.blend mixes the text and audio embeddings before tokenising,
and the server resolves a style with both text and wav through it.

  python -m unittest engine.komites_live.test_style
"""
import os
import sys
import tempfile
import types
import unittest
from unittest import mock

import numpy as np
import soundfile as sf
from scipy.signal import resample_poly  # noqa: F401  (loaded before sys.modules is patched)

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from komites_live.style import Styles  # noqa: E402


TEXT_EMB = np.array([2.0, 0.0, 0.0], np.float32)
AUDIO_EMB = np.array([0.0, 4.0, 8.0], np.float32)


class FakeWaveform:
    def __init__(self, data, rate):
        self.data = np.asarray(data)
        self.rate = rate


class FakeMusicCoCa:
    """Text and audio embeddings are fixed vectors; tokenize records what it was given."""

    def __init__(self):
        self.tokenized = []

    def embed(self, source, is_text, is_text2, level):
        return TEXT_EMB.copy() if isinstance(source, str) else AUDIO_EMB.copy()

    def tokenize(self, emb):
        self.tokenized.append(np.asarray(emb, np.float32))
        return [1, 2, 3]


def fake_magenta_rt():
    module = types.ModuleType("magenta_rt")
    audio = types.ModuleType("magenta_rt.audio")
    audio.Waveform = FakeWaveform
    module.audio = audio
    return {"magenta_rt": module, "magenta_rt.audio": audio}


class BlendTest(unittest.TestCase):
    def setUp(self):
        self.folder = tempfile.TemporaryDirectory()
        self.wav = os.path.join(self.folder.name, "clip.wav")
        sf.write(self.wav, np.zeros((8000, 1), np.float32), 16000)
        self.styles = Styles(None)
        self.mc = FakeMusicCoCa()
        self.styles._mc = self.mc

    def tearDown(self):
        self.folder.cleanup()

    def blend(self, prompt, weight):
        with mock.patch.dict(sys.modules, fake_magenta_rt()):
            return self.styles.blend(prompt, self.wav, weight)

    def test_mixes_text_and_audio_before_tokenizing(self):
        tokens = self.blend("warm bass", 0.25)
        self.assertEqual(tokens, [1, 2, 3])
        self.assertEqual(len(self.mc.tokenized), 1)
        np.testing.assert_allclose(self.mc.tokenized[0], [1.5, 1.0, 2.0], rtol=1.0e-6)

    def test_weight_zero_is_the_words(self):
        self.blend("warm bass", 0.0)
        np.testing.assert_allclose(self.mc.tokenized[0], TEXT_EMB, rtol=1.0e-6)

    def test_weight_one_is_the_clip(self):
        self.blend("warm bass", 1.0)
        np.testing.assert_allclose(self.mc.tokenized[0], AUDIO_EMB, rtol=1.0e-6)

    def test_empty_prompt_is_the_clip(self):
        self.blend("", 0.25)
        np.testing.assert_allclose(self.mc.tokenized[0], AUDIO_EMB, rtol=1.0e-6)


class FakeStyles:
    def __init__(self):
        self.calls = []

    def blend(self, prompt, path, weight):
        self.calls.append((prompt, path, weight))
        return [9] * 12

    def text(self, prompt):
        return [1] * 12

    def audio(self, path):
        return [2] * 12


class ResolveStyleTest(unittest.TestCase):
    def test_text_and_wav_blend_with_the_default_weight(self):
        from komites_live.server import Engine
        engine = Engine.__new__(Engine)
        engine.styles = FakeStyles()
        tokens = engine.resolve_style({"text": "warm bass", "wav": "clip.wav"})
        self.assertEqual(tokens, [9] * 12)
        self.assertEqual(engine.styles.calls, [("warm bass", "clip.wav", 0.5)])

    def test_text_and_wav_take_the_given_weight(self):
        from komites_live.server import Engine
        engine = Engine.__new__(Engine)
        engine.styles = FakeStyles()
        engine.resolve_style({"text": "warm bass", "wav": "clip.wav", "clipWeight": 0.25})
        self.assertEqual(engine.styles.calls, [("warm bass", "clip.wav", 0.25)])

    def test_unknown_style_is_an_error(self):
        from komites_live.server import Engine
        engine = Engine.__new__(Engine)
        engine.styles = FakeStyles()
        with self.assertRaises(ValueError):
            engine.resolve_style({})


if __name__ == "__main__":
    unittest.main()
