"""What a voice hears, as a style: a rolling 10 s window of its input, embedded about once a
second and tokenized into MusicCoCa style tokens.

A copy of HelloA2A's LiveStyle (examples/hello_a2a_web/app.py) with the embedder injected, so
tests run without MusicCoCa. The window is a preallocated ring: push() allocates nothing."""
import time

import numpy as np


class LiveStyle:
    WINDOW = 10 * 48000
    MIN_FRAMES = 200
    HOP = 25
    HISTORY = 30
    OLDEST = 0.1
    MIN_RMS = 0.005

    def __init__(self, embed_fn, tokenize_fn, sample_rate=48000):
        self.embed_fn = embed_fn
        self.tokenize_fn = tokenize_fn
        self.sample_rate = int(sample_rate)
        self.WINDOW = 10 * self.sample_rate
        self.buf = np.zeros(self.WINDOW, np.float32)
        self.pos = 0
        self.mono = np.zeros(0, np.float32)
        self.frames = 0
        self.since = 0
        self.history = []
        self.busy = False
        self.tokens = None
        self.stamp = None
        self.decay = self.OLDEST ** (1.0 / (self.HISTORY - 1))

    def push(self, frame):
        n = int(frame.shape[0])
        if n > self.mono.size:
            self.mono = np.zeros(n, np.float32)
        mono = self.mono[:n]
        np.add(frame[:, 0], frame[:, 1], out=mono)
        mono *= 0.5
        if n >= self.WINDOW:
            self.buf[:] = mono[-self.WINDOW:]
            self.pos = 0
        else:
            end = self.pos + n
            if end <= self.WINDOW:
                self.buf[self.pos:end] = mono
            else:
                k = self.WINDOW - self.pos
                self.buf[self.pos:] = mono[:k]
                self.buf[:end - self.WINDOW] = mono[k:]
            self.pos = end % self.WINDOW
        self.frames += 1
        self.since += 1
        return self.frames >= self.MIN_FRAMES and self.since >= self.HOP and not self.busy

    def snapshot(self):
        self.busy = True
        if self.pos == 0:
            return self.buf.copy()
        return np.concatenate([self.buf[self.pos:], self.buf[:self.pos]])

    def compute(self, window):
        self.since = 0
        try:
            win = np.asarray(window, np.float32)
            rms = float(np.sqrt(np.mean(win ** 2)))
            if rms < self.MIN_RMS:
                return None
            peak = float(np.max(np.abs(win))) or 1.0
            win = win * min(0.95 / peak, 16.0)
            emb = np.asarray(self.embed_fn(win), np.float32)
            emb = emb / (np.linalg.norm(emb) or 1.0)
            self.history.insert(0, emb)
            del self.history[self.HISTORY:]
            avg = sum(h * self.decay ** i for i, h in enumerate(self.history))
            n = np.linalg.norm(avg)
            if not n > 0:
                return None
            self.tokens = [int(t) for t in self.tokenize_fn(avg / n)]
            self.stamp = time.monotonic()
            return self.tokens
        finally:
            self.busy = False

    def reset(self):
        self.buf[:] = 0.0
        self.pos = 0
        self.frames = 0
        self.since = 0
        self.history = []
        self.busy = False
        self.tokens = None
        self.stamp = None

    def age_seconds(self, now):
        if self.tokens is None or self.stamp is None:
            return -1.0
        return max(0.0, float(now - self.stamp))
