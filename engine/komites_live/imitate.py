"""Plays a recording again as another instrument: a beatbox as a drum kit, a hum as a saxophone.

MRT3 on its own accompanies what it hears, it does not copy it. Here the sampler is pulled toward
a guide while it plays: at every frame and codebook level, each code's score drops with its
distance from what the guide's own audio still has left to explain at that level. `pull` is the
strength per level (level 0 carries timing, energy and pitch; the fine levels carry timbre), and
the style prompt fills in the rest.

This runs offline, one recording at a time, on a Voice nobody else is using. Its graph shares the
Voice's buffers and memory pool, so it costs no second model."""
import numpy as np
import torch

from magenta_rt.torch.mrt3 import rope_tables
from magenta_rt.torch.mrt3_engine import ENCODER_WINDOW, FRAME, OUTPUT_GAIN
from magenta_rt.torch.spectrostream import codes_to_embeddings
from magenta_rt.torch.spectrostream_encoder import rvq_encode

LEAD_FRAMES = 2   # the answer to input frame i comes out of call i + 2
GUIDE_BATCH = 16


class Cancelled(Exception):
    pass


class Imitator:
    def __init__(self, voice, compile_step=True):
        self.voice = voice
        self.cfg = voice.cfg
        d, n = voice.device, voice.cfg.num_codebooks
        self.codes = voice.quant[:n].float()                 # [levels, codes, dim]
        self.energy = self.codes.pow(2).sum(-1)              # [levels, codes]
        self.scale = self.energy.mean(-1)                    # a level's typical size
        self.g_emb = torch.zeros(self.codes.shape[-1], device=d)
        self.g_pull = torch.zeros(n, device=d)
        self.graph = None
        self.step = torch.compile(self._step, dynamic=False) if compile_step else self._step

    def _sample(self, temporal_out, temperature, top_k):
        """The port's sample_frame for one row, with the pull toward the guide."""
        m, cfg = self.voice.model, self.cfg
        n, dtype = cfg.num_codebooks, temporal_out.dtype
        d = temporal_out.device
        kv = torch.zeros(cfg.depth_layers, 2, 1, n, cfg.depth_heads, cfg.head_dim, device=d, dtype=dtype)
        table = rope_tables(torch.arange(n, device=d).reshape(1, n), cfg.head_dim,
                            cfg.rope_max_wavelength, dtype)
        h = m.depth_input_adapter(temporal_out)
        left = self.g_emb.clone()
        toks = []
        for q in range(n):
            logits, kv = m.depth_logits_step(h, kv, q, table)
            lo = cfg.num_reserved_tokens + q * cfg.codebook_size
            score = logits[:, 0, lo:lo + cfg.codebook_size].float()
            far = (self.energy[q] - 2 * (self.codes[q] @ left)) / self.scale[q]
            score = score - self.g_pull[q] * (far - far.min())[None]
            ranked = torch.sort(score, dim=-1, descending=True).values
            kth = torch.gather(ranked, -1, top_k.clamp(1, cfg.codebook_size).reshape(-1, 1) - 1)
            score = torch.where(score >= kth, score, torch.full_like(score, -1e30))
            u = torch.rand(score.shape, device=d).clamp_(1e-10, 1.0 - 1e-7)
            tok = (score - torch.log(-torch.log(u)) * temperature.reshape(-1, 1)).argmax(-1)
            left = left - torch.index_select(self.codes[q], 0, tok.reshape(1))[0]
            tok = tok + lo
            toks.append(tok)
            h = m.depth_input_adapter(m.embed_tokens(tok.reshape(1, 1)))
        return torch.stack(toks, dim=-1).reshape(1, 1, n)

    def _step(self, cond, state, temperature, top_k, dad_alpha):
        y, enc_kv, self_kv, cross_kv = self.voice.model.temporal_step(cond, state, dad_alpha)
        frame = self._sample(y, temperature, top_k)
        return frame, {"enc_kv": enc_kv, "self_kv": self_kv, "cross_kv": cross_kv,
                       "prev": frame, "step": state["step"] + 1}

    def _frame_body(self):
        v = self.voice
        v.win.copy_(torch.cat([v.win[FRAME:], v.new_in]))
        codes = rvq_encode(v.enc.forward_features(v.win[None]), v.quant, 8)[0, -2]
        v.s_cond.copy_(v.s_base)
        v.s_cond[:, 0, v.audio_slice] = codes[:v.audio_channels].to(torch.long) + v.audio_offset
        frame, new = self.step(v.s_cond, v.state, v.s_temp, v.s_topk, v.s_alpha)
        for k in ("enc_kv", "self_kv", "cross_kv", "prev", "step"):
            v.state[k].copy_(new[k])
        v.s_frame.copy_(frame)
        raw = (v.s_frame[:1] - self.cfg.num_reserved_tokens) % self.cfg.codebook_size
        st = dict(v.dstate)
        audio = v.dec.decode_streaming(codes_to_embeddings(raw, v.quant), st)
        for k, t in st.items():
            if torch.is_tensor(t):
                v.dstate[k].copy_(t)
        v.out_buf.copy_(audio[0].float() * OUTPUT_GAIN)

    @torch.no_grad()
    def capture(self):
        """Records the guided frame as a graph, once. Overwrites the voice's one-row state."""
        if self.graph is not None:
            return
        v = self.voice
        v._use(1)
        v._refresh()
        s = torch.cuda.Stream()
        s.wait_stream(torch.cuda.current_stream())
        with torch.cuda.stream(s):
            for _ in range(2):
                self._frame_body()
        torch.cuda.current_stream().wait_stream(s)
        graph = torch.cuda.CUDAGraph()
        with torch.cuda.graph(graph, pool=v.pool()):
            self._frame_body()
        self.graph = graph

    @torch.no_grad()
    def _guide_embeddings(self, frames):
        """Each frame of the guide as the codec hears it, with the live input's own framing."""
        v = self.voice
        d = v.device
        padded = torch.zeros((ENCODER_WINDOW - 1 + len(frames)) * FRAME, 2, device=d)
        # The decoder's output is halved on its way out, so the guide is doubled on its way in.
        padded[(ENCODER_WINDOW - 1) * FRAME:] = torch.from_numpy(frames.reshape(-1, 2)).to(d) / OUTPUT_GAIN
        windows = padded.unfold(0, ENCODER_WINDOW * FRAME, FRAME).permute(0, 2, 1)
        return torch.cat([v.enc.forward_features(windows[i:i + GUIDE_BATCH])[:, -2].float()
                          for i in range(0, len(frames), GUIDE_BATCH)])

    @torch.no_grad()
    def render(self, audio, controls, pull, guide=None, progress=None, cancelled=None):
        """`audio` (samples x 2, 48 kHz float32) played again, same length and timing. `guide` is
        what to stay close to, the recording itself when None. Leaves the voice reset."""
        n_samples = len(audio)
        n = -(-n_samples // FRAME)

        def framed(x):
            out = np.zeros((n * FRAME, 2), np.float32)
            out[:min(len(x), n * FRAME)] = x[:n * FRAME]
            return out.reshape(n, FRAME, 2)

        v = self.voice
        x = framed(audio)
        target = self._guide_embeddings(x if guide is None else framed(guide))
        self.capture()
        v._use(1)
        v.reset_voice()
        v.set_controls(**controls)
        levels = (list(pull) + [0.0] * self.cfg.num_codebooks)[:self.cfg.num_codebooks]
        self.g_pull.copy_(torch.tensor(levels, dtype=torch.float32))
        own_graph, v.fgraph = v.fgraph, self.graph
        out = np.zeros(((n + LEAD_FRAMES) * FRAME, 2), np.float32)
        silence = np.zeros((FRAME, 2), np.float32)
        try:
            for i in range(n + LEAD_FRAMES):
                if cancelled is not None and cancelled():
                    raise Cancelled()
                self.g_emb.copy_(target[min(i, n - 1)])
                out[i * FRAME:(i + 1) * FRAME] = v.process(x[i] if i < n else silence)
                if progress is not None and i % 12 == 0:
                    progress(i / (n + LEAD_FRAMES))
        finally:
            v.fgraph = own_graph
            v.reset_voice()
        return out[LEAD_FRAMES * FRAME:][:n_samples]
