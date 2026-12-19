"""Writes a player's part offline: the model plays along with a recording of what it listens to,
start to end, as it would live, only faster and with nothing missing at the front.

Live, the answer to a frame belongs ANSWER_LEAD frames later, so the first 240 ms after a start
have no answer. Here the caller puts a lead-in before the part (at least that long, better a few
bars) and cuts it off afterwards, so the part opens with the player already in the groove."""
import numpy as np

FRAME = 1920
FRAMES_PER_SECOND = 25
ANSWER_LEAD = 6    # protocol: kOutputLeadFrames
CONTROL_LEAD = 7   # protocol: kControlLeadFrames


def change_calls(changes):
    """[(call index, change)], in order: a change applied before call c is heard from c + 7."""
    timed = [(max(0, int(round(float(c.get("from", 0.0)) * FRAMES_PER_SECOND)) - CONTROL_LEAD), i)
             for i, c in enumerate(changes)]
    return [(call, changes[i]) for call, i in sorted(timed)]


def write_part(voice, audio, controls, changes=(), live=None, progress=None, cancelled=None):
    """`audio` (samples x 2, 48 kHz float32) is what the player hears. Returns its answer, the same
    length, each sample where it belongs. `controls` is a VoiceControls; `changes` are further
    sets, each with "from": the second it should be heard from. `live` (a LiveStyle) feeds the
    controls that need a style of the input. Returns None when cancelled. Leaves the voice reset."""
    n_samples = len(audio)
    n = -(-n_samples // FRAME)
    x = np.zeros((n * FRAME, 2), np.float32)
    x[:n_samples] = audio
    out = np.zeros((n * FRAME, 2), np.float32)
    due = change_calls(list(changes))

    def push_controls():
        rows = controls.rows()
        if rows != voice.rows:
            voice.set_rows(rows)
        kw = controls.port_controls()
        seed = controls.take_seed()
        if seed is not None:
            kw["seed"] = seed
        voice.set_controls(**kw)

    try:
        voice.reset_voice()
        push_controls()
        calls = max(0, n - ANSWER_LEAD)
        for c in range(calls):
            if cancelled is not None and cancelled():
                return None
            changed = controls.tick(1.0 / FRAMES_PER_SECOND)
            while due and due[0][0] <= c:
                controls.apply(due.pop(0)[1])
                changed = True
            heard = x[c * FRAME:(c + 1) * FRAME]
            if live is not None and controls.needs_live_style() and live.push(heard):
                tokens = live.compute(live.snapshot())
                if tokens is not None:
                    controls.set_live_tokens(tokens)
                    changed = True
            if changed:
                push_controls()
            at = (c + ANSWER_LEAD) * FRAME
            out[at:at + FRAME] = voice.process(heard)
            if progress is not None and c % 12 == 0:
                progress(c / calls)
    finally:
        voice.reset_voice()
    return out[:n_samples]
