"""Styles for Komites players: MusicCoCa embeddings of a text prompt or an audio clip, as the 12
RVQ tokens MRT3 conditions on. Players use the first `levels` tokens (default 6) and -1 for the
rest: fewer levels give a looser style."""
import threading

import numpy as np

LEVELS = 12


class Styles:
    def __init__(self, resource_dir):
        self.resource_dir = resource_dir
        self._mc = None
        self._lock = threading.Lock()

    def _model(self):
        with self._lock:
            if self._mc is None:
                from magenta_rt import musiccoca
                self._mc = musiccoca.MusicCoCa(resource_dir=self.resource_dir, lazy=False)
            return self._mc

    def text(self, prompt):
        mc = self._model()
        with self._lock:
            return [int(t) for t in mc.tokenize(mc.embed(prompt, True, True, 0))]

    def audio(self, path, seconds=10.0):
        """Embeds up to `seconds` from the middle of the file (any rate, any channels)."""
        import soundfile as sf
        from scipy.signal import resample_poly
        from magenta_rt import audio as A
        x, sr = sf.read(path, dtype="float32", always_2d=True)
        mono = x.mean(1)
        n = int(seconds * sr)
        if len(mono) > n:
            s = (len(mono) - n) // 2
            mono = mono[s:s + n]
        g = np.gcd(int(sr), 16000)
        mono = resample_poly(mono, 16000 // g, int(sr) // g).astype(np.float32)
        mc = self._model()
        with self._lock:
            emb = mc.embed(A.Waveform(mono[:, None], 16000), True, False, 0)
            return [int(t) for t in mc.tokenize(emb)]


def at_levels(tokens, levels):
    levels = max(1, min(LEVELS, int(levels)))
    return [t if i < levels else -1 for i, t in enumerate(tokens)]
