"""Two Komites players in one batched CUDA graph: row 0 is voice A, row 1 voice B.

The graph encodes both rows' 40 ms windows, runs one model step with a batch of 2, and
stream-decodes both output frames. Each row keeps its own window, conditioning, sampling
values, model state and decoder state, so reset_row() can restart one voice while the other
keeps running. Pair mode has no logit guidance (the rows are two voices, not a style pair).

The port keeps one scalar `step` for the whole batch; _PairModel below is the port's step
with a step per row, which a row reset needs. Everything else comes from the port unchanged.
"""
import torch

from magenta_rt.torch.mrt3 import SILENT_SPECTROSTREAM_TOKENS, build_conditioning, rope_tables
from magenta_rt.torch.mrt3_engine import DEFAULT_CONTROLS, ENCODER_WINDOW, FRAME, OUTPUT_GAIN
from magenta_rt.torch.spectrostream import codes_to_embeddings
from magenta_rt.torch.spectrostream_encoder import rvq_encode

from . import native_ct
from .voice import prelay_conv_kernels

ROWS = 2


class _PairModel:
    """MRT3Depthformer.step with `state["step"]` as one value per row. The port's temporal_step
    expands one scalar step over the batch, so a per-row reset cannot rewind it there. The rest
    of the step (conditioning embedding, cached attention, sampling) is the port's own code."""

    def __init__(self, model):
        self.model = model
        self.cfg = model.cfg

    def __getattr__(self, name):
        return getattr(self.model, name)

    def init_state(self, batch, device, dtype):
        state = self.model.init_state(batch, device, dtype)
        state["step"] = torch.zeros(batch, dtype=torch.long, device=device)
        return state

    def step(self, cond, state, temperature, top_k, dad_alpha, forced=None, generator=None,
             guidance=None):
        assert guidance is None, "pair mode carries two voices, not a guidance pair"
        m = self.model
        cfg = m.cfg
        b = cond.shape[0]
        step = state["step"]
        P = cfg.past_horizon
        dtype = m.embedding.dtype
        pos = step.reshape(b, 1)
        sc = rope_tables(pos, cfg.head_dim, cfg.rope_max_wavelength, torch.float32)
        idx = torch.arange(P + 1, device=cond.device)
        valid = idx[None, :] >= (P - step)[:, None]
        x = m.embed_conditioning(cond).to(dtype)
        new_enc = []
        for i, blk in enumerate(m.encoder_layers):
            x, kv = m._cached_self(blk.self_attention, x, state["enc_kv"][i], sc, valid)
            x = blk.ffn(x)
            new_enc.append(kv)
        src = m.encoder_ln(x)
        keep = m.dad_keep(dad_alpha)
        y = m.embed_tokens(state["prev"]).float().mean(-2).to(dtype)
        new_self, new_cross = [], []
        for i, blk in enumerate(m.temporal_layers):
            y, kv = m._cached_self(blk.self_attention, y, state["self_kv"][i], sc, valid, keep)
            new_self.append(kv)
            y, kv = m._cached_cross(blk.cross_attention, y, src, state["cross_kv"][i], sc, valid)
            new_cross.append(kv)
            y = blk.ffn(y)
        frame = m.sample_frame(y, temperature, top_k, forced=forced, guidance=None)
        new_state = {"enc_kv": torch.stack(new_enc), "self_kv": torch.stack(new_self),
                     "cross_kv": torch.stack(new_cross), "prev": frame, "step": step + 1}
        return frame, new_state


class VoicePair:
    def __init__(self, model, encoder, decoder, quant, compile_step=True):
        self.base = model
        self.model = _PairModel(model)
        if compile_step:  # the port's graph is compiled; this copy of step needs the same
            self.model.step = torch.compile(self.model.step, dynamic=False)
        self.enc, self.dec, self.quant = encoder, decoder, quant
        self.cfg = model.cfg
        self.device = model.embedding.device
        self.dtype = model.embedding.dtype
        d, q = self.device, self.cfg.num_codebooks
        self.s_temp = torch.ones(ROWS, device=d)
        self.s_topk = torch.full((ROWS,), 30, dtype=torch.long, device=d)
        self.s_alpha = torch.ones(ROWS, device=d)
        self.s_cond = torch.zeros(ROWS, 1, self.cfg.cond_channels, dtype=torch.long, device=d)
        self.s_base = torch.zeros_like(self.s_cond)
        self.s_forced = torch.full((ROWS, q), -1, dtype=torch.long, device=d)
        self.s_frame = torch.zeros(ROWS, 1, q, dtype=torch.long, device=d)
        self.silence = (torch.tensor(SILENT_SPECTROSTREAM_TOKENS[:q], device=d)
                        + torch.arange(q, device=d) * self.cfg.codebook_size
                        + self.cfg.num_reserved_tokens).reshape(1, q).expand(ROWS, q)
        self.state = self.model.init_state(ROWS, d, self.dtype)
        self.controls = [dict(DEFAULT_CONTROLS) for _ in range(ROWS)]
        self.dirty = [True, True]
        start = self.cfg.musiccoca_levels
        for spec in self.cfg.regular:
            if spec.key == "input_soundstream_tokens":
                self.audio_slice = slice(start, start + spec.channels)
                self.audio_offset = spec.offset
                self.audio_channels = spec.channels
                break
            start += spec.channels
        self.graph = None
        self.win = None
        self.dstate = {}
        self.calls = [0, 0]
        self.frames_generated = [0, 0]
        self.staged = [False, False]
        self.ran = [False, False]

    # ------------------------------------------------------------------ controls
    def set_controls(self, row, **controls):
        row = int(row)
        assert 0 <= row < ROWS
        self.controls[row].update({k: v for k, v in controls.items() if k in self.controls[row]})
        self.dirty[row] = True
        if controls.get("seed") is not None:
            torch.manual_seed(int(controls["seed"]))

    @torch.no_grad()
    def _refresh(self, row):
        c = self.controls[row]
        base = build_conditioning(self.cfg, c["style"], None, c["role"],
                                  c["cfg_musiccoca"], c["cfg_audio"], c["cfg_role"])
        self.s_base[row, 0].copy_(torch.tensor(base, dtype=torch.long))
        self.s_temp[row] = float(c["temperature"])
        self.s_topk[row] = int(c["top_k"])
        self.s_alpha[row] = float(c["dad_alpha"])
        self.dirty[row] = False

    def _refresh_all(self):
        for row in range(ROWS):
            if self.dirty[row]:
                self._refresh(row)

    # ------------------------------------------------------------------ graph body
    def _body(self):
        frame, new = self.model.step(self.s_cond, self.state, self.s_temp, self.s_topk,
                                     self.s_alpha, forced=self.s_forced, guidance=None)
        for k in ("enc_kv", "self_kv", "cross_kv", "prev", "step"):
            self.state[k].copy_(new[k])
        self.s_frame.copy_(frame)

    def _frame_body(self):
        self.win.copy_(torch.cat([self.win[:, FRAME:], self.new_in], dim=1))
        codes = rvq_encode(self.enc.forward_features(self.win), self.quant, 8)[:, -2]
        self.s_cond.copy_(self.s_base)
        self.s_cond[:, 0, self.audio_slice] = (codes[:, :self.audio_channels].to(torch.long)
                                               + self.audio_offset)
        self._body()
        raw = (self.s_frame - self.cfg.num_reserved_tokens) % self.cfg.codebook_size
        st = dict(self.dstate)
        audio = self.dec.decode_streaming(codes_to_embeddings(raw, self.quant), st)
        for k, v in st.items():
            if torch.is_tensor(v):
                self.dstate[k].copy_(v)
        self.out_buf.copy_(audio.float() * OUTPUT_GAIN)

    # ------------------------------------------------------------------ capture
    @torch.no_grad()
    def capture(self, pool=None):
        """Warms up and captures the two-row graph. `pool` shares another voice's graph memory;
        single and pair graphs replay one after another, never at once."""
        d = self.device
        prelay_conv_kernels(self.enc)
        prelay_conv_kernels(self.dec)
        native_ct.use_native_conv_transpose(True)
        self.win = torch.zeros(ROWS, ENCODER_WINDOW * FRAME, 2, device=d)
        self.new_in = torch.zeros(ROWS, FRAME, 2, device=d)
        self.host_in = torch.zeros(ROWS, FRAME, 2).pin_memory()
        self.out_buf = torch.zeros(ROWS, FRAME, 2, device=d)
        self.host_out = torch.zeros(ROWS, FRAME, 2).pin_memory()
        st = {}
        z = torch.zeros(ROWS, 1, self.cfg.num_codebooks, dtype=torch.long, device=d)
        for _ in range(3):
            self.dec.decode_streaming(codes_to_embeddings(z, self.quant), st)
        self.dstate = {k: (v.clone() if torch.is_tensor(v) else v) for k, v in st.items()}
        self._refresh_all()
        s = torch.cuda.Stream()
        s.wait_stream(torch.cuda.current_stream())
        with torch.cuda.stream(s):
            for _ in range(2):
                self._frame_body()
        torch.cuda.current_stream().wait_stream(s)
        graph = torch.cuda.CUDAGraph()
        with torch.cuda.graph(graph, pool=pool):
            self._frame_body()
        self.graph = graph
        self.reset_pair()

    def pool(self):
        return self.graph.pool() if self.graph is not None else None

    # ------------------------------------------------------------------ per-row state
    @torch.no_grad()
    def reset_pair(self):
        for row in range(ROWS):
            self.reset_row(row)

    @torch.no_grad()
    def reset_row(self, row):
        """Restarts one row: its window, its rows of the model state (KVs, prev, step) and its
        decoder state. The other row is untouched."""
        row = int(row)
        assert 0 <= row < ROWS
        if self.win is not None:
            self.win[row].zero_()
            self.new_in[row].zero_()
            self.s_frame[row].zero_()
        for k in ("enc_kv", "self_kv", "cross_kv"):
            self.state[k][:, :, row].zero_()
        self.state["prev"][row].zero_()
        self.state["step"][row].zero_()
        for v in self.dstate.values():
            if torch.is_tensor(v):
                v[row].zero_()
        self.calls[row] = 0
        self.frames_generated[row] = 0
        self.staged[row] = False
        self.ran[row] = False

    @torch.no_grad()
    def load_row(self, row, voice):
        """Copies a single-voice graph's state into one row (the way Voice.set_rows moves state
        between row counts). A two-row single graph contributes its base row 0."""
        row = int(row)
        self.win[row].copy_(voice.win)
        for k in ("enc_kv", "self_kv", "cross_kv"):
            self.state[k][:, :, row].copy_(voice.state[k][:, :, 0])
        self.state["prev"][row].copy_(voice.state["prev"][0])
        self.state["step"][row].copy_(voice.state["step"])
        for k, v in self.dstate.items():
            if torch.is_tensor(v):
                v[row].copy_(voice.dstate[k][0])
        self.calls[row] = voice.calls
        self.frames_generated[row] = voice.frames_generated
        self.staged[row] = False
        self.ran[row] = False

    @torch.no_grad()
    def store_row(self, row, voice):
        """Copies one row into a single-voice graph. When that graph carries two rows (logit
        guidance), both receive the row, as Voice.set_rows does going from one row to two."""
        row = int(row)
        voice.win.copy_(self.win[row])
        two = getattr(voice, "rows", 1) == 2
        for k in ("enc_kv", "self_kv", "cross_kv"):
            voice.state[k][:, :, 0].copy_(self.state[k][:, :, row])
            if two:
                voice.state[k][:, :, 1].copy_(self.state[k][:, :, row])
        voice.state["prev"][0].copy_(self.state["prev"][row])
        if two:
            voice.state["prev"][1].copy_(self.state["prev"][row])
        voice.state["step"].copy_(self.state["step"][row])
        for k, v in voice.dstate.items():
            if torch.is_tensor(v):
                v[0].copy_(self.dstate[k][row])
        voice.calls = self.calls[row]
        voice.frames_generated = self.frames_generated[row]

    # ------------------------------------------------------------------ frames
    @torch.no_grad()
    def submit(self, row, frame):
        """Stages one input frame (FRAME x 2 float32) for a row. Rows not submitted before
        run() get silence."""
        row = int(row)
        assert 0 <= row < ROWS
        self.host_in.numpy()[row] = frame
        self.new_in[row].copy_(self.host_in[row], non_blocking=True)
        self.calls[row] += 1
        self.staged[row] = True
        self.ran[row] = False

    @torch.no_grad()
    def run(self):
        """Replays the graph once for both rows. A row without a staged frame is stepped on
        silence; its state moves one frame either way. A row on its first call only fills its
        window, exactly as Voice.submit()'s first call: the graph still steps the batch, so
        that row's state and decoder are saved and restored around the replay."""
        if max(self.calls) <= 1:  # every row is still filling its window, as Voice's first call
            for row in range(ROWS):
                if self.staged[row]:
                    self.win[row].copy_(torch.cat([self.win[row, FRAME:], self.new_in[row]]))
                    self.staged[row] = False
            self.ran = [False, False]
            return
        warming = [row for row in range(ROWS) if self.calls[row] == 1]
        saved = {}
        for row in warming:
            win_after = self.win[row].clone()
            if self.staged[row]:
                win_after = torch.cat([win_after[FRAME:], self.new_in[row]])
            saved[row] = {
                "win": win_after,
                "s_frame": self.s_frame[row].clone(),
                "prev": self.state["prev"][row].clone(),
                "step": self.state["step"][row].clone(),
                "enc_kv": self.state["enc_kv"][:, :, row].clone(),
                "self_kv": self.state["self_kv"][:, :, row].clone(),
                "cross_kv": self.state["cross_kv"][:, :, row].clone(),
                "dstate": {k: v[row].clone() for k, v in self.dstate.items() if torch.is_tensor(v)},
            }
        for row in range(ROWS):
            if row in warming:
                continue
            if not self.staged[row]:
                self.new_in[row].zero_()
            c = self.controls[row]
            if c["force_silence"] or self.frames_generated[row] < c["forced_silence_frames"]:
                self.s_forced[row].copy_(self.silence[row])
            else:
                self.s_forced[row].fill_(-1)
        self._refresh_all()
        self.graph.replay()
        for row in range(ROWS):
            if row in warming:
                state = saved[row]
                for k in ("enc_kv", "self_kv", "cross_kv"):
                    self.state[k][:, :, row].copy_(state[k])
                self.state["prev"][row].copy_(state["prev"])
                self.state["step"][row].copy_(state["step"])
                for k, v in self.dstate.items():
                    if torch.is_tensor(v) and k in state["dstate"]:
                        v[row].copy_(state["dstate"][k])
                self.s_frame[row].copy_(state["s_frame"])
                self.win[row].copy_(state["win"])
                self.ran[row] = False
                self.staged[row] = False
                continue
            self.frames_generated[row] += 1
            self.ran[row] = True
            self.staged[row] = False
        self.host_out.copy_(self.out_buf, non_blocking=True)

    def collect(self, row, out):
        """Writes that row's answer to the last run into `out` (FRAME x 2 float32)."""
        row = int(row)
        if self.ran[row] and self.calls[row] > 2:  # call 2 is the decoder's warm-up
            out[:] = self.host_out[row].numpy()
        else:
            out[:] = 0.0
