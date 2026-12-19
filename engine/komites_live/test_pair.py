"""CPU tests for Komites Live pair mode: the 15 ms frame wait, skipped outputs on a missed
row, and state moves when voice ops switch between the single voice and the pair.

The GPU engines are fakes, so no torch and no GPU is needed.

  cd engine && python -m unittest komites_live.test_pair -v
  python -m unittest engine.komites_live.test_pair
"""
import importlib
import os
import shutil
import sys
import tempfile
import types
import unittest
from types import SimpleNamespace
from unittest import mock

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from komites_live.server import PAIR_WAIT_MS, Engine, gather_pair  # noqa: E402
from komites_live.shm import FLAG_RESET, FRAME, FRAME_HEADER  # noqa: E402


class Clock:
    def __init__(self):
        self.t = 0.0

    def now(self):
        return self.t

    def sleep(self, ms):
        self.t += ms / 1000.0


class FakeVoiceBlock:
    def __init__(self):
        self.in_read = np.zeros(1, np.uint64)
        self.out_write = np.zeros(1, np.uint64)
        self.in_dropped = np.zeros(1, np.uint64)
        self.out_overrun = np.zeros(1, np.uint64)
        self.active = np.zeros(1, np.uint32)
        self.pending = []
        self.outputs = []

    def take_input(self, audio):
        if not self.pending:
            return None
        self.in_read[0] += 1
        return self.pending.pop(0)

    def put_output(self, audio, header):
        self.outputs.append(header)
        self.out_write[0] += 1


class FakeBlock:
    def __init__(self, clock):
        self.voices = [FakeVoiceBlock(), FakeVoiceBlock()]
        self.last_ms = np.zeros(1, np.float32)
        self.p95_ms = np.zeros(1, np.float32)
        self.vram = np.zeros(1, np.uint64)
        self.clock = clock
        self.waits = []

    def wait_input(self, ms):
        self.waits.append(ms)
        self.clock.sleep(ms)
        return False


class FakePipe:
    def __init__(self):
        self.sent = []

    def send(self, obj):
        self.sent.append(obj)
        return True


class FakeLive:
    def __init__(self):
        self.resets = 0

    def reset(self):
        self.resets += 1


class FakeSingle:
    def __init__(self):
        self.rows = 1
        self.submits = []
        self.collects = []
        self.set_rows_calls = []
        self.control_kw = []
        self.resets = 0

    def submit(self, frame):
        self.submits.append(frame.copy())

    def collect(self, out):
        self.collects.append(True)
        out[:] = 0.0

    def reset_voice(self):
        self.resets += 1

    def set_rows(self, rows):
        self.rows = rows
        self.set_rows_calls.append(rows)

    def set_controls(self, **kw):
        self.control_kw.append(kw)


class FakePair:
    def __init__(self):
        self.loads = []
        self.stores = []
        self.submits = []
        self.collects = []
        self.resets = []
        self.control_kw = []
        self.runs = 0

    def load_row(self, row, voice):
        self.loads.append(row)

    def store_row(self, row, voice):
        self.stores.append(row)

    def reset_row(self, row):
        self.resets.append(row)

    def set_controls(self, row, **kw):
        self.control_kw.append((row, kw))

    def submit(self, row, frame):
        self.submits.append(row)

    def run(self):
        self.runs += 1

    def collect(self, row, out):
        self.collects.append(row)
        out[:] = 0.0


def header(frame, flags=0):
    h = np.zeros(1, FRAME_HEADER)[0].copy()  # as the ring hands it over: a numpy record
    h["streamFrame"] = frame
    h["flags"] = flags
    return h


class GatherPairTest(unittest.TestCase):
    def test_both_ready_needs_no_wait(self):
        clock = Clock()
        frames = [header(0), header(0)]
        waits = []
        got = gather_pair(lambda r: frames[r], lambda ms: waits.append(ms), clock.now)
        self.assertEqual(got, frames)
        self.assertEqual(waits, [])

    def test_waits_for_the_second(self):
        clock = Clock()
        avail = {0}
        frames = [header(3), header(4)]

        def take(r):
            return frames[r] if r in avail else None

        def wait(ms):
            clock.sleep(ms)
            avail.add(1)

        got = gather_pair(take, wait, clock.now)
        self.assertIs(got[0], frames[0])
        self.assertIs(got[1], frames[1])
        self.assertLessEqual(clock.t, PAIR_WAIT_MS / 1000.0 + 0.001)

    def test_missing_second_times_out(self):
        clock = Clock()
        frames = [header(0), None]

        got = gather_pair(lambda r: frames[r], clock.sleep, clock.now)
        self.assertIs(got[0], frames[0])
        self.assertIsNone(got[1])
        self.assertAlmostEqual(clock.t, PAIR_WAIT_MS / 1000.0, places=4)

    def test_nothing_ready(self):
        clock = Clock()
        waits = []
        got = gather_pair(lambda r: None, lambda ms: waits.append(ms), clock.now)
        self.assertEqual(got, [None, None])
        self.assertEqual(waits, [])


class EnginePairTest(unittest.TestCase):
    def make(self):
        clock = Clock()
        self.clock = clock
        block = FakeBlock(clock)
        engine = Engine(SimpleNamespace(voices=2, rows=1, log=None), FakePipe(), block)
        engine.single = FakeSingle()
        engine.pair = FakePair()
        engine.clock = clock.now
        engine.lives = [FakeLive(), FakeLive()]
        self.ins = [np.zeros((FRAME, 2), np.float32) for _ in range(2)]
        self.outs = [np.zeros((FRAME, 2), np.float32) for _ in range(2)]
        self.reset_echo = [False, False]
        self.block = block
        self.engine = engine
        return engine, block

    def serve(self):
        return self.engine.serve_once(self.ins, self.outs, self.reset_echo, lambda: None)

    def activate(self, v, on=True):
        self.engine.handle({"op": "voice", "voice": v, "active": on})

    def test_pair_runs_both_rows(self):
        engine, block = self.make()
        self.activate(0)
        self.activate(1)
        block.voices[0].pending.append(header(0))
        block.voices[1].pending.append(header(0))
        self.assertTrue(self.serve())
        self.assertEqual(engine.pair.submits, [0, 1])
        self.assertEqual(engine.pair.runs, 1)
        self.assertEqual(engine.pair.collects, [0, 1])
        self.assertEqual(len(block.voices[0].outputs), 1)
        self.assertEqual(len(block.voices[1].outputs), 1)
        self.assertEqual(engine.pair_missed, 0)
        self.assertEqual(block.waits, [])

    def test_missed_row_gets_silence_and_no_output(self):
        engine, block = self.make()
        self.activate(0)
        self.activate(1)
        block.voices[0].pending.append(header(7))
        self.assertTrue(self.serve())
        # The pair is run (row 1 stepped on silence by VoicePair), but only row 0 is submitted
        # and only row 0 gets an output; row 1's frame stays in its ring.
        self.assertEqual(engine.pair.submits, [0])
        self.assertEqual(engine.pair.runs, 1)
        self.assertEqual(engine.pair.collects, [0])
        self.assertEqual(len(block.voices[0].outputs), 1)
        self.assertEqual(block.voices[1].outputs, [])
        self.assertEqual(engine.pair_missed, 1)
        self.assertEqual(int(block.voices[1].in_read[0]), 0)
        self.assertGreaterEqual(self.clock.t, PAIR_WAIT_MS / 1000.0)
        stats = engine.stats_message()
        self.assertTrue(stats["pair"])
        self.assertEqual(stats["pairMissed"], 1)

    def test_switch_single_pair_single(self):
        engine, block = self.make()
        self.activate(0)
        block.voices[0].pending.append(header(0))
        self.serve()
        self.assertEqual(engine.pair.stores, [0])  # pair row 0 -> single
        self.assertFalse(engine.pair_mode)
        self.assertEqual(engine.single_voice, 0)
        self.assertEqual(len(engine.single.submits), 1)
        self.assertEqual(engine.pair.submits, [])
        self.assertEqual(len(block.voices[0].outputs), 1)

        self.activate(1)
        block.voices[0].pending.append(header(1))
        block.voices[1].pending.append(header(0))
        self.serve()
        self.assertTrue(engine.pair_mode)
        self.assertIsNone(engine.single_voice)
        self.assertEqual(engine.pair.loads, [0])  # single -> pair row 0
        self.assertEqual(engine.pair.submits, [0, 1])
        self.assertEqual(len(block.voices[0].outputs), 2)
        self.assertEqual(len(block.voices[1].outputs), 1)

        self.activate(0, False)
        block.voices[1].pending.append(header(1))
        self.serve()
        self.assertFalse(engine.pair_mode)
        self.assertEqual(engine.single_voice, 1)
        self.assertEqual(engine.pair.stores, [0, 1])  # pair row 1 -> single
        self.assertEqual(len(engine.single.submits), 2)

    def test_reset_targets_its_row(self):
        engine, block = self.make()
        self.activate(0)
        self.activate(1)
        block.voices[0].pending.append(header(0))
        block.voices[1].pending.append(header(0, FLAG_RESET))
        self.serve()
        self.assertEqual(engine.pair.resets, [1])
        self.assertEqual(engine.lives[1].resets, 1)
        self.assertEqual(int(block.voices[1].outputs[0]["flags"]), FLAG_RESET)

    def test_controls_target_the_active_engine(self):
        engine, block = self.make()
        self.activate(1)
        with engine.pending_lock:
            engine.pending[1].append({"op": "set", "voice": 1, "at": -1, "temperature": 0.5})
        block.voices[1].pending.append(header(0))
        self.serve()
        self.assertTrue(any(kw.get("temperature") == 0.5 for kw in engine.single.control_kw))
        self.assertEqual(engine.pair.control_kw, [])

        self.activate(0)
        with engine.pending_lock:
            engine.pending[0].append({"op": "set", "voice": 0, "at": -1, "temperature": 0.6})
        block.voices[0].pending.append(header(0))
        block.voices[1].pending.append(header(1))
        self.serve()
        self.assertTrue(any(row == 0 and kw.get("temperature") == 0.6
                            for row, kw in engine.pair.control_kw))

    def test_inactive_voice_input_is_not_taken(self):
        engine, block = self.make()
        block.voices[0].pending.append(header(0))
        self.assertEqual(self.serve(), [])
        self.assertEqual(len(block.voices[0].pending), 1)
        self.assertEqual(int(block.voices[0].in_read[0]), 0)
        self.activate(0)
        self.assertTrue(self.serve())
        self.assertEqual(len(block.voices[0].pending), 0)
        self.assertEqual(len(block.voices[0].outputs), 1)


class FakeImitator:
    """Gives the recording back 6 dB down, as if it were the new instrument."""

    def __init__(self):
        self.calls = []

    def render(self, audio, controls, pull, guide=None, progress=None, cancelled=None):
        self.calls.append((len(audio), controls, pull, guide))
        for i in range(4):
            if cancelled():
                raise RuntimeError("cancelled")
            progress(i / 4)
        return audio * 0.5


class ImitateTest(unittest.TestCase):
    make, serve, activate = EnginePairTest.make, EnginePairTest.serve, EnginePairTest.activate

    def job(self, engine, **extra):
        import soundfile as sf

        folder = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, folder, ignore_errors=True)
        source, out = os.path.join(folder, "in.wav"), os.path.join(folder, "out.wav")
        t = np.arange(5000) / 48000.0
        sf.write(source, (0.5 * np.sin(2 * np.pi * 220 * t)).astype(np.float32), 48000, subtype="FLOAT")
        engine.resolve_style = lambda style: list(range(12))
        engine.imitator = FakeImitator()
        msg = {"op": "imitate", "id": "i1", "in": source, "out": out, "text": "funk kit",
               "role": "drums", "pull": [5, 3], "cfgStyle": 3.0, "seed": 4}
        msg.update(extra)
        engine.handle(msg)
        return out

    def test_writes_the_same_length_and_answers(self):
        import soundfile as sf

        engine, _ = self.make()
        out = self.job(engine)
        engine.run_job(engine.jobs.get())
        x, rate = sf.read(out, dtype="float32", always_2d=True)
        self.assertEqual((x.shape, rate), ((5000, 2), 48000))
        self.assertAlmostEqual(float(np.abs(x).max()), 0.25, places=3)
        length, controls, pull, guide = engine.imitator.calls[0]
        self.assertEqual((length, pull, guide), (5000, [5, 3], None))
        self.assertEqual((controls["role"], controls["cfg_musiccoca"], controls["seed"]), (1, 3.0, 4))
        sent = [m for m in engine.pipe.sent if m.get("id") == "i1"]
        self.assertEqual(sent[-1]["op"], "rendered")
        self.assertEqual(sent[-1]["out"], out)
        self.assertEqual([m["op"] for m in sent[:-1]], ["rendering"] * 5)

    def test_written_hits_become_a_plain_kit_to_follow(self):
        from komites_live.kit import kit_guide

        hits = [[0.5, 36, 120], [1.0, 38, 60], [99.0, 42, 100]]
        guide = kit_guide(hits, 96000)
        self.assertEqual(guide.shape, (96000, 2))
        self.assertEqual(float(np.abs(guide[:24000]).max()), 0.0)
        self.assertGreater(np.abs(guide[24000:30000]).max(), 2 * np.abs(guide[48000:54000]).max())
        self.assertAlmostEqual(float(np.sqrt(np.mean(guide ** 2))), 0.126, places=2)
        engine, _ = self.make()
        self.job(engine, hits=hits)
        engine.run_job(engine.jobs.get())
        self.assertEqual(engine.imitator.calls[0][3].shape, (5000, 2))

    def test_resamples_a_44100_recording(self):
        import soundfile as sf

        engine, _ = self.make()
        out = self.job(engine)
        msg = engine.jobs.get()
        sf.write(msg["in"], np.zeros((44100, 2), np.float32), 44100, subtype="FLOAT")
        engine.run_job(msg)
        x, rate = sf.read(out, dtype="float32", always_2d=True)
        self.assertEqual((x.shape, rate), ((48000, 2), 48000))

    def test_keeps_the_players_state_aside(self):
        engine, block = self.make()
        self.activate(0)
        block.voices[0].pending.append(header(0))
        self.serve()
        self.assertEqual(engine.single_voice, 0)
        self.job(engine)
        engine.run_job(engine.jobs.get())
        self.assertIsNone(engine.single_voice)
        self.assertEqual(engine.pair.loads, [0])

    def test_cancel_writes_nothing_and_reports_no_error(self):
        engine, _ = self.make()
        out = self.job(engine)
        engine.handle({"op": "cancelRender", "id": "i1"})
        engine.run_job(engine.jobs.get())
        self.assertFalse(os.path.exists(out))
        self.assertEqual([m for m in engine.pipe.sent if m.get("op") in ("error", "rendered")], [])
        self.assertEqual(engine.cancelled_jobs, set())

    def test_a_bad_file_answers_with_the_jobs_id(self):
        engine, _ = self.make()
        self.job(engine, **{"in": "nowhere.wav"})
        engine.run_job(engine.jobs.get())
        self.assertEqual((engine.pipe.sent[-1]["op"], engine.pipe.sent[-1]["id"]), ("error", "i1"))
        self.assertFalse(engine.pipe.sent[-1]["fatal"])


class EchoVoice:
    """Answers each frame with the frame itself, and keeps what it was told and when."""

    def __init__(self):
        self.rows, self.calls, self.resets, self.sets = 1, 0, 0, []

    def set_rows(self, rows):
        self.rows = rows

    def reset_voice(self):
        self.resets += 1
        self.calls = 0

    def set_controls(self, **kw):
        self.sets.append((self.calls, kw))

    def process(self, frame):
        self.calls += 1
        return frame.copy()


class WriteTest(unittest.TestCase):
    def part(self, seconds=2.0, changes=(), **controls):
        from komites_live.controls import VoiceControls
        from komites_live.write import write_part

        n = int(seconds * 48000)
        audio = np.repeat((np.arange(n, dtype=np.float32) / n)[:, None], 2, axis=1)
        c = VoiceControls()
        c.apply({"styleTokens": list(range(12)), **controls})
        voice = EchoVoice()
        return audio, write_part(voice, audio, c, changes), voice

    def test_every_answer_lands_six_frames_after_what_it_heard(self):
        audio, out, voice = self.part()
        self.assertEqual(out.shape, audio.shape)
        self.assertEqual(float(np.abs(out[:6 * 1920]).max()), 0.0)
        np.testing.assert_array_equal(out[6 * 1920:], audio[:-6 * 1920])
        self.assertEqual((voice.calls, voice.resets), (0, 2))  # left clean for the next player

    def test_a_change_is_heard_from_its_second(self):
        _, _, voice = self.part(changes=[{"from": 1.0, "tacet": True}, {"from": 0.0, "temperature": 0.9}])
        self.assertEqual([at for at, _ in voice.sets], [0, 0, 25 - 7])
        self.assertEqual([kw["force_silence"] for _, kw in voice.sets], [False, False, True])
        self.assertEqual(voice.sets[1][1]["temperature"], 0.9)

    def test_tighter_style_runs_two_rows_and_a_seed_is_used_once(self):
        _, _, voice = self.part(seed=7, changes=[{"from": 1.0, "tacet": True}], tighterStyle=True)
        self.assertEqual(voice.rows, 2)
        self.assertEqual([kw.get("seed") for _, kw in voice.sets], [7, None])

    def test_the_server_writes_the_part_and_answers(self):
        import soundfile as sf

        make = types.MethodType(ImitateTest.make, self)
        engine, _ = make()
        out = types.MethodType(ImitateTest.job, self)(
            engine, op="write", set={"role": "bass", "style": {"tokens": list(range(12))}},
            changes=[{"from": 0.05, "style": {"text": "louder"}, "tacet": False}])
        voice = EchoVoice()
        engine._free_voice = lambda: voice
        engine.run_job(engine.jobs.get())
        x, rate = sf.read(out, dtype="float32", always_2d=True)
        self.assertEqual((x.shape, rate), ((5000, 2), 48000))
        self.assertEqual([m["op"] for m in engine.pipe.sent if m.get("id") == "i1"][-1], "rendered")
        self.assertEqual([kw["role"] for _, kw in voice.sets], [0] * len(voice.sets))

    def test_a_cancelled_part_writes_nothing(self):
        make = types.MethodType(ImitateTest.make, self)
        engine, _ = make()
        out = types.MethodType(ImitateTest.job, self)(engine, op="write", set={})
        voice = EchoVoice()
        engine._free_voice = lambda: voice
        voice.reset_voice = lambda: engine.handle({"op": "cancelRender", "id": "i1"})
        engine.run_job(engine.jobs.get())
        self.assertFalse(os.path.exists(out))
        self.assertEqual([m for m in engine.pipe.sent if m.get("op") in ("error", "rendered")], [])


def _load_voice_pair_for_test(torch):
    mrt3 = types.ModuleType("magenta_rt.torch.mrt3")
    mrt3.SILENT_SPECTROSTREAM_TOKENS = [1, 2]
    mrt3.build_conditioning = lambda cfg, style, live, role, cs, ca, cr: [0] * cfg.cond_channels
    mrt3.rope_tables = lambda *a, **k: None
    engine_mod = types.ModuleType("magenta_rt.torch.mrt3_engine")
    engine_mod.DEFAULT_CONTROLS = {
        "style": None, "live_style": None, "role": None, "mirror_obeys_role": False,
        "cfg_musiccoca": 1.4, "cfg_audio": 0.6, "cfg_role": 3.6, "temperature": 1.0,
        "top_k": 30, "dad_alpha": 1.0, "logit_guidance": False, "coarse_style": -0.7,
        "fine_style": -0.7, "cutoff": 3.0, "forced_silence_frames": 0, "force_silence": False,
    }
    engine_mod.ENCODER_WINDOW = 2
    engine_mod.FRAME = 4
    engine_mod.OUTPUT_GAIN = 1.0
    ss = types.ModuleType("magenta_rt.torch.spectrostream")
    ss.codes_to_embeddings = lambda *a, **k: None
    sse = types.ModuleType("magenta_rt.torch.spectrostream_encoder")
    sse.rvq_encode = lambda *a, **k: None
    magenta = types.ModuleType("magenta_rt")
    mt = types.ModuleType("magenta_rt.torch")
    magenta.torch = mt
    mt.mrt3 = mrt3
    mt.mrt3_engine = engine_mod
    mt.spectrostream = ss
    mt.spectrostream_encoder = sse
    native = types.ModuleType("komites_live.native_ct")
    native.use_native_conv_transpose = lambda on=True: None
    voice_mod = types.ModuleType("komites_live.voice")
    voice_mod.prelay_conv_kernels = lambda m: None
    modules = {
        "magenta_rt": magenta,
        "magenta_rt.torch": mt,
        "magenta_rt.torch.mrt3": mrt3,
        "magenta_rt.torch.mrt3_engine": engine_mod,
        "magenta_rt.torch.spectrostream": ss,
        "magenta_rt.torch.spectrostream_encoder": sse,
        "komites_live.native_ct": native,
        "komites_live.voice": voice_mod,
    }
    old = sys.modules.pop("komites_live.voice_pair", None)
    try:
        with mock.patch.dict(sys.modules, modules):
            return importlib.import_module("komites_live.voice_pair")
    finally:
        if old is None:
            sys.modules.pop("komites_live.voice_pair", None)
        else:
            sys.modules["komites_live.voice_pair"] = old


class PairWarmupTest(unittest.TestCase):
    def test_new_or_reset_row_fills_window_without_stepping(self):
        try:
            import torch
        except ImportError:
            self.skipTest("torch is not available")
        vp = _load_voice_pair_for_test(torch)
        frame = vp.FRAME
        cfg = SimpleNamespace(
            num_codebooks=2, cond_channels=4, codebook_size=16, num_reserved_tokens=1,
            musiccoca_levels=0,
            regular=[SimpleNamespace(key="input_soundstream_tokens", channels=2, offset=0)])

        class FakeModel:
            def __init__(self):
                self.cfg = cfg
                self.embedding = torch.zeros(1)

            def init_state(self, batch, device, dtype):
                return {
                    "enc_kv": torch.zeros(1, 1, batch, 1, dtype=dtype),
                    "self_kv": torch.zeros(1, 1, batch, 1, dtype=dtype),
                    "cross_kv": torch.zeros(1, 1, batch, 1, dtype=dtype),
                    "prev": torch.zeros(batch, 1, cfg.num_codebooks, dtype=torch.long),
                }

            def step(self, *a, **k):
                raise AssertionError("the fake graph replays instead")

        class FakeGraph:
            def __init__(self, pair):
                self.pair = pair
                self.replays = 0

            def replay(self):
                self.replays += 1
                p = self.pair
                for r in range(2):
                    p.state["step"][r] += 1
                    p.state["enc_kv"][:, :, r] += 1
                    p.state["self_kv"][:, :, r] += 1
                    p.state["cross_kv"][:, :, r] += 1
                    p.state["prev"][r] += 1
                    p.s_frame[r] += 1
                    p.win[r] += 1
                    for v in p.dstate.values():
                        if torch.is_tensor(v):
                            v[r] += 1
                    p.out_buf[r] += 1

        pair = vp.VoicePair(FakeModel(), None, None, None, compile_step=False)
        pair.win = torch.zeros(2, vp.ENCODER_WINDOW * frame, 2)
        pair.new_in = torch.zeros(2, frame, 2)
        pair.host_in = torch.zeros(2, frame, 2)
        pair.out_buf = torch.zeros(2, frame, 2)
        pair.host_out = torch.zeros(2, frame, 2)
        pair.dstate = {"h": torch.zeros(2, 4)}
        pair.graph = FakeGraph(pair)

        a = np.full((frame, 2), 0.25, np.float32)
        b = np.full((frame, 2), 0.75, np.float32)
        pair.submit(0, a)
        pair.run()  # call 1: fill only
        self.assertEqual(int(pair.state["step"][0]), 0)
        pair.submit(0, a)
        pair.run()  # call 2: row 0 steps
        self.assertEqual(int(pair.state["step"][0]), 1)
        self.assertEqual(pair.frames_generated[0], 1)

        # Player B joins (or B was reset) on row 1: row 0 keeps running, row 1 is on its first call.
        pair.reset_row(1)
        pair.submit(0, a)
        pair.submit(1, b)
        pair.run()
        self.assertEqual(int(pair.state["step"][0]), 2)
        self.assertEqual(pair.frames_generated[0], 2)
        self.assertEqual(int(pair.state["step"][1]), 0)
        self.assertEqual(pair.frames_generated[1], 0)
        self.assertFalse(pair.ran[1])
        expected = torch.cat([torch.zeros(frame, 2), torch.tensor(b)])
        self.assertTrue(torch.allclose(pair.win[1].cpu(), expected))

        # Its second call steps the model (decoder warm-up), the third delivers audio,
        # exactly as Voice.submit/collect.
        out = np.zeros((frame, 2), np.float32)
        pair.submit(1, b)
        pair.run()
        pair.collect(1, out)
        self.assertEqual(int(pair.state["step"][1]), 1)
        self.assertFalse(np.any(out != 0.0))
        pair.submit(1, b)
        pair.run()
        pair.collect(1, out)
        self.assertEqual(int(pair.state["step"][1]), 2)
        self.assertEqual(pair.frames_generated[1], 2)
        self.assertTrue(np.any(out != 0.0))


if __name__ == "__main__":
    unittest.main()
