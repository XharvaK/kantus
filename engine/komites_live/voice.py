"""One Komites player on the GPU: SpectroStream encode -> MRT3 step -> streaming decode, captured
as one CUDA graph per frame.

Timeline (same as the port's A2AEngine.process()): the first call only fills the encoder window
and the second returns the decoder's warm-up, so the audio answering input frame c belongs at
stream frame c + 6 (protocol: kOutputLeadFrames).

Every voice captures both conditioning shapes: one row (style + role) and two rows (the port's
logit guidance: live style, role only if mirror_obeys_role). set_rows() moves the state between
them without a reset, so tighterStyle can switch live. The two graphs share one memory pool."""
import numpy as np
import torch
import torch.nn.functional as F

import magenta_rt.torch.spectrostream_encoder as _E
from magenta_rt.torch.mrt3 import SILENT_SPECTROSTREAM_TOKENS, build_conditioning
from magenta_rt.torch.mrt3_engine import A2AEngine, DEFAULT_CONTROLS, ENCODER_WINDOW, FRAME, OUTPUT_GAIN
from magenta_rt.torch.spectrostream import codes_to_embeddings
from magenta_rt.torch.spectrostream_encoder import rvq_encode

from . import native_ct

_WIN = {}


def _stft_cached_window(wav, frame_length=_E.FRAME_LENGTH, frame_step=_E.FRAME_STEP, fft_length=_E.FFT_LENGTH):
    """The port's stft_forward, with the Hann window built once per device instead of copied
    from NumPy on every call (a host copy a CUDA graph cannot hold)."""
    b, S, C = wav.shape
    key = (wav.device, wav.dtype, frame_length)
    win = _WIN.get(key)
    if win is None:
        win = _WIN[key] = torch.from_numpy(_E._hann_window(frame_length)).to(wav.device, wav.dtype)
    wavp = F.pad(wav, (0, 0, 0, frame_length - 1))
    nf = (wavp.shape[1] - frame_length) // frame_step + 1
    idx = (torch.arange(frame_length, device=wav.device)[None, :]
           + torch.arange(nf, device=wav.device)[:, None] * frame_step)
    frames = wavp[:, idx, :] * win[None, None, :, None]
    spec = torch.fft.rfft(frames.float(), n=fft_length, dim=2)
    sf = torch.view_as_real(spec).reshape(b, nf, fft_length // 2 + 1, C * 2)[:, :, :-1, :]
    return sf.permute(0, 3, 1, 2).contiguous()


_E.stft_forward = _stft_cached_window


def prelay_conv_kernels(mod):
    """Store each 4-D conv kernel so the port's per-call .permute(3,2,0,1) is already contiguous
    (saves one copy kernel per conv per frame). Safe to call twice."""
    for k in list(mod.w.keys()):
        v = mod.w[k]
        if v.dim() == 4 and not v.permute(3, 2, 0, 1).is_contiguous():
            c = v.data.permute(3, 2, 0, 1).contiguous()
            mod.w[k] = torch.nn.Parameter(c.permute(2, 3, 1, 0), requires_grad=False)


class Voice(A2AEngine):
    def __init__(self, model, encoder, decoder, quant, rows=1):
        # A2AEngine.__init__ with the batch (conditioning rows) as a parameter instead of 2.
        assert rows in (1, 2)
        self.model, self.enc, self.dec, self.quant = model, encoder, decoder, quant
        self.cfg = model.cfg
        self.device = model.embedding.device
        self.dtype = model.embedding.dtype
        self.use_graph = True
        d, q = self.device, self.cfg.num_codebooks
        self.s_temp = torch.ones(1, device=d)
        self.s_topk = torch.full((1,), 30, dtype=torch.long, device=d)
        self.s_alpha = torch.ones(1, device=d)
        self.sets = {}
        for n in (1, 2):
            silence = (torch.tensor(SILENT_SPECTROSTREAM_TOKENS[:q], device=d)
                       + torch.arange(q, device=d) * self.cfg.codebook_size
                       + self.cfg.num_reserved_tokens).reshape(1, q).expand(n, q)
            entry = {
                "s_cond": torch.zeros(n, 1, self.cfg.cond_channels, dtype=torch.long, device=d),
                "s_forced": torch.full((n, q), -1, dtype=torch.long, device=d),
                "s_frame": torch.zeros(n, 1, q, dtype=torch.long, device=d),
                "state": model.init_state(n, d, self.dtype),
                "s_base": torch.zeros(n, 1, self.cfg.cond_channels, dtype=torch.long, device=d),
                "silence": silence,
                "graph": None,
            }
            if n == 2:
                entry["s_guidance"] = torch.tensor([-0.7, -0.7, 3.0], device=d)
            self.sets[n] = entry
        self.rows = rows
        self._use(rows)
        start = self.cfg.musiccoca_levels
        for spec in self.cfg.regular:
            if spec.key == "input_soundstream_tokens":
                self.audio_slice = slice(start, start + spec.channels)
                self.audio_offset = spec.offset
                self.audio_channels = spec.channels
                break
            start += spec.channels
        self.dirty = True
        self.controls = dict(DEFAULT_CONTROLS)
        self.reset()

    def _use(self, n):
        s = self.sets[n]
        self.rows = n
        self.s_cond = s["s_cond"]
        self.s_forced = s["s_forced"]
        self.s_frame = s["s_frame"]
        self.state = s["state"]
        self.s_base = s["s_base"]
        self.silence = s["silence"]
        self.s_guidance = s.get("s_guidance")
        self.fgraph = s["graph"]

    @torch.no_grad()
    def _refresh(self):
        c = self.controls
        role = c["role"]
        rows = [build_conditioning(self.cfg, c["style"], None, role,
                                   c["cfg_musiccoca"], c["cfg_audio"], c["cfg_role"])]
        if self.rows == 2:
            rows.append(build_conditioning(self.cfg, c["live_style"], None,
                                           role if c["mirror_obeys_role"] else None,
                                           c["cfg_musiccoca"], c["cfg_audio"], c["cfg_role"]))
        self.s_base.copy_(torch.tensor(rows, dtype=torch.long).reshape(self.rows, 1, -1))
        self.s_temp.fill_(float(c["temperature"]))
        self.s_topk.fill_(int(c["top_k"]))
        self.s_alpha.fill_(float(c["dad_alpha"]))
        if self.rows == 2:
            if c["logit_guidance"]:
                g = [float(c["coarse_style"]), float(c["fine_style"]), float(c["cutoff"])]
            else:
                g = [0.0, 0.0, 0.0]
            self.s_guidance.copy_(torch.tensor(g))
        self.dirty = False

    def _body(self):
        frame, new = self.model.step(self.s_cond, self.state, self.s_temp, self.s_topk, self.s_alpha,
                                     forced=self.s_forced,
                                     guidance=self.s_guidance if self.rows == 2 else None)
        for k in ("enc_kv", "self_kv", "cross_kv", "prev", "step"):
            self.state[k].copy_(new[k])
        self.s_frame.copy_(frame)

    def _frame_body(self):
        self.win.copy_(torch.cat([self.win[FRAME:], self.new_in]))
        codes = rvq_encode(self.enc.forward_features(self.win[None]), self.quant, 8)[0, -2]
        self.s_cond.copy_(self.s_base)
        self.s_cond[:, 0, self.audio_slice] = codes[:self.audio_channels].to(torch.long) + self.audio_offset
        self._body()
        raw = (self.s_frame[:1] - self.cfg.num_reserved_tokens) % self.cfg.codebook_size
        st = dict(self.dstate)
        audio = self.dec.decode_streaming(codes_to_embeddings(raw, self.quant), st)
        for k, v in st.items():
            if torch.is_tensor(v):
                self.dstate[k].copy_(v)
        self.out_buf.copy_(audio[0].float() * OUTPUT_GAIN)

    @torch.no_grad()
    def capture(self, pool=None):
        """Warms up and captures both row counts. `pool` shares another voice's graph memory
        (voices replay one after another, never at once)."""
        d = self.device
        active = self.rows
        prelay_conv_kernels(self.enc)
        prelay_conv_kernels(self.dec)
        native_ct.use_native_conv_transpose(True)
        self.win = torch.zeros(ENCODER_WINDOW * FRAME, 2, device=d)
        self.new_in = torch.zeros(FRAME, 2, device=d)
        self.host_in = torch.zeros(FRAME, 2).pin_memory()
        self.out_buf = torch.zeros(FRAME, 2, device=d)
        self.host_out = torch.zeros(FRAME, 2).pin_memory()
        st = {}
        z = torch.zeros(1, 1, self.cfg.num_codebooks, dtype=torch.long, device=d)
        for _ in range(3):
            self.dec.decode_streaming(codes_to_embeddings(z, self.quant), st)
        self.dstate = {k: (v.clone() if torch.is_tensor(v) else v) for k, v in st.items()}
        for n in (1, 2):
            self._use(n)
            self._refresh()
            s = torch.cuda.Stream()
            s.wait_stream(torch.cuda.current_stream())
            with torch.cuda.stream(s):
                for _ in range(2):
                    self._frame_body()
            torch.cuda.current_stream().wait_stream(s)
            graph = torch.cuda.CUDAGraph()
            with torch.cuda.graph(graph, pool=pool):
                self._frame_body()
            self.sets[n]["graph"] = graph
            pool = graph.pool()
        self._use(active)
        self.reset_voice()

    def pool(self):
        g = self.sets[2]["graph"]
        return g.pool() if g is not None else None

    @torch.no_grad()
    def set_rows(self, n):
        """Switches the active graph on the next submit without a reset: one-row state into both
        rows going up, row 0 out going down (the decoder reads row 0 either way)."""
        assert n in (1, 2)
        if n == self.rows:
            return
        src = self.sets[self.rows]["state"]
        dst = self.sets[n]["state"]
        for k in ("enc_kv", "self_kv", "cross_kv"):
            if n == 2:
                dst[k][:, :, 0].copy_(src[k][:, :, 0])
                dst[k][:, :, 1].copy_(src[k][:, :, 0])
            else:
                dst[k].copy_(src[k][:, :, 0:1])
        if n == 2:
            dst["prev"][0].copy_(src["prev"][0])
            dst["prev"][1].copy_(src["prev"][0])
        else:
            dst["prev"].copy_(src["prev"][0:1])
        dst["step"].copy_(src["step"])
        self._use(n)
        self.dirty = True

    @torch.no_grad()
    def reset_voice(self):
        self.reset()
        for n in (1, 2):
            for v in self.sets[n]["state"].values():
                v.zero_()
        self.win.zero_()
        for v in self.dstate.values():
            if torch.is_tensor(v):
                v.zero_()
        self.calls = 0

    @torch.no_grad()
    def submit(self, frame):
        """Queues one input frame (FRAME x 2 float32) on the GPU. Pair with collect() after a
        torch.cuda.current_stream().synchronize(); submit several voices before one sync."""
        self.host_in.numpy()[:] = frame
        self.new_in.copy_(self.host_in, non_blocking=True)
        self.calls += 1
        self._ran = False
        if self.calls == 1:  # the first frame only fills the window, as in process()
            self.win.copy_(torch.cat([self.win[FRAME:], self.new_in]))
            return
        if self.dirty:
            self._refresh()
        c = self.controls
        if c["force_silence"] or self.frames_generated < c["forced_silence_frames"]:
            self.s_forced.copy_(self.silence)
        else:
            self.s_forced.fill_(-1)
        self.fgraph.replay()
        self.frames_generated += 1
        self.host_out.copy_(self.out_buf, non_blocking=True)
        self._ran = True

    def collect(self, out):
        """Writes the answer to the last submitted frame into `out` (FRAME x 2 float32)."""
        if self._ran and self.calls > 2:  # call 2 is the decoder's warm-up, dropped as in process()
            out[:] = self.host_out.numpy()
        else:
            out[:] = 0.0

    def process(self, frame):
        out = np.zeros((FRAME, 2), np.float32)
        self.submit(frame)
        torch.cuda.current_stream().synchronize()
        self.collect(out)
        return out
