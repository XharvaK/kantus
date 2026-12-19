"""A plain drum kit made of sines and noise, for an imitation to follow (imitate.py)."""
import numpy as np
from scipy.signal import butter, sosfilt


def kit_guide(hits, n_samples, rate=48000):
    """A plain synthesised kit playing `hits` ([seconds, MIDI drum note, velocity]...), as loud as a
    normal track. Staying close to this instead of the beatbox itself keeps the hits and their
    accents without the sound of the mouth that made them."""
    rng = np.random.default_rng(1)
    t = np.arange(int(0.35 * rate)) / rate

    def noise(above, decay):
        band = butter(2, above, btype="high", output="sos", fs=rate)
        return sosfilt(band, rng.standard_normal(len(t))) * np.exp(-t / decay)

    def drum(note):
        if note in (35, 36, 41, 43, 45):     # kicks and low toms: a falling sine with a click
            sweep = 50.0 * t + 3.3 * (1.0 - np.exp(-t / 0.03))
            return np.sin(2 * np.pi * sweep) * np.exp(-t / 0.12) + 0.2 * noise(2000, 0.004)
        if note in (37, 38, 39, 40, 47, 48, 50):
            return 0.5 * np.sin(2 * np.pi * 190.0 * t) * np.exp(-t / 0.06) + 0.35 * noise(900, 0.08)
        return 0.22 * noise(7000, 0.12 if note in (46, 49, 51, 57) else 0.035)

    out = np.zeros(n_samples + len(t), np.float64)
    for seconds, note, velocity in hits:
        at = int(seconds * rate)
        if 0 <= at < n_samples:
            out[at:at + len(t)] += drum(int(note)) * (velocity / 127.0) ** 1.5
    out = out[:n_samples]
    out *= 0.126 / max(1e-9, float(np.sqrt(np.mean(out ** 2))))
    return np.repeat(np.clip(out, -1.0, 1.0).astype(np.float32)[:, None], 2, axis=1)
