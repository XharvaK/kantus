"""Styles for Komites players: MusicCoCa embeddings of a text prompt or an audio clip, as the 12
RVQ tokens MRT3 conditions on. Players use the first `levels` tokens (default 6) and -1 for the
rest: fewer levels give a looser style. A style can also mix both, weighted by `clipWeight`."""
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

    def _embed_text(self, prompt):
        mc = self._model()
        with self._lock:
            return mc.embed(prompt, True, True, 0)

    def _embed_audio(self, path, seconds=10.0):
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
            return mc.embed(A.Waveform(mono[:, None], 16000), True, False, 0)

    def _tokenize(self, emb):
        mc = self._model()
        with self._lock:
            return [int(t) for t in mc.tokenize(emb)]

    def text(self, prompt):
        return self._tokenize(self._embed_text(prompt))

    def audio(self, path, seconds=10.0):
        return self._tokenize(self._embed_audio(path, seconds))

    def blend(self, prompt, path, weight, seconds=10.0):
        """A style from words and a clip: (1 - weight) * text + weight * audio, tokenised as one
        embedding. Weight 0 is the words alone, 1 the clip alone; an empty prompt is the clip."""
        weight = max(0.0, min(1.0, float(weight)))
        if not prompt or weight >= 1.0:
            return self.audio(path, seconds)
        if weight <= 0.0:
            return self.text(prompt)
        mixed = ((1.0 - weight) * np.asarray(self._embed_text(prompt))
                 + weight * np.asarray(self._embed_audio(path, seconds)))
        return self._tokenize(mixed)


def at_levels(tokens, levels):
    levels = max(1, min(LEVELS, int(levels)))
    return [t if i < levels else -1 for i, t in enumerate(tokens)]
