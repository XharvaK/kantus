"""MRT3 weights for the Komites Live engine: Q8_0-style int8 blocks and fp16 guards.

The Depthformer's matrices are stored as int8 with one fp32 scale per 32 values along the
contraction axis and multiplied through the Triton W8A16 kernel (q8_triton.py); everything else
runs in fp16. Two spots overflow fp16 and run in fp32: the attention scores, and the second FFN
matmul of encoder layers 0 and 1.

build() caches the quantized weights next to the compile caches, so later starts skip loading the
4.6 GB fp32 checkpoint and quantizing it."""
import json
import math
import os
import types

import torch
import torch.nn as nn

from magenta_rt.torch import mrt3 as M
from magenta_rt.torch.spectrostream import load_spectrostream_decoder
from magenta_rt.torch.spectrostream_encoder import load_spectrostream_encoder

Q8_KERNEL = False  # True: matmuls run through the Triton W8A16 kernel (q8_triton.py)


def use_q8_kernel(on=True):
    global Q8_KERNEL
    if on:
        from . import q8_triton  # noqa: F401  (registers torch.ops.mrt.q8mm)
    Q8_KERNEL = on


class Q8(nn.Module):
    def __init__(self, w2d, axis, orig_shape, transposed=False):
        super().__init__()
        self.transposed = transposed  # stored as W.t() so the kernel sees K along rows
        w = w2d.float()
        if axis == 0:
            r, c = w.shape
            b = w.reshape(r // 32, 32, c)
            s = b.abs().amax(1, keepdim=True) / 127.0
        else:
            r, c = w.shape
            b = w.reshape(r, c // 32, 32)
            s = b.abs().amax(2, keepdim=True) / 127.0
        s = s.clamp_min(1e-12)
        self.register_buffer("q", torch.round(b / s).clamp(-127, 127).to(torch.int8))
        self.s = s  # fp32, kept out of .to(dtype); moved to the device in build()
        self.out_dtype = torch.float32
        self.shape2d = tuple(w.shape)
        self.orig_shape = tuple(orig_shape)

    @classmethod
    def saved(cls, q, s, shape2d, orig_shape, transposed):
        """A Q8 rebuilt from the weights cache, without quantizing again."""
        self = cls.__new__(cls)
        nn.Module.__init__(self)
        self.transposed = transposed
        self.register_buffer("q", q)
        self.s = s
        self.out_dtype = torch.float32
        self.shape2d = tuple(shape2d)
        self.orig_shape = tuple(orig_shape)
        return self

    def full(self):
        return (self.q.to(torch.float32) * self.s).to(self.out_dtype).reshape(self.shape2d)

    def reshape(self, *shape):
        w = self.full()
        return (w.t() if self.transposed else w).reshape(*shape)

    def mm(self, x2d, out_f32=False):
        k, n = self.shape2d
        return torch.ops.mrt.q8mm(x2d.contiguous(), self.q.reshape(k, n), self.s.reshape(-1, n), out_f32)

    @property
    def shape(self):
        return torch.Size(self.orig_shape)

    @property
    def dtype(self):
        return self.out_dtype

    @property
    def device(self):
        return self.q.device

    def __getitem__(self, idx):  # embedding rows (axis 1 blocks)
        r = (self.q[idx].to(torch.float32) * self.s[idx]).to(self.out_dtype)
        return r.reshape(*r.shape[:-2], -1)


def _dense_forward(self, x):
    k = self.kernel
    if isinstance(k, Q8) and Q8_KERNEL:
        y = k.mm(x.reshape(-1, x.shape[-1])).reshape(*x.shape[:-1], -1)
    else:
        y = x @ (k.full() if isinstance(k, Q8) else k)
    return y + self.bias if self.bias is not None else y


_orig_proj, _orig_out = M.Attention.proj, M.Attention.out


def _proj_q8(self, h, w):
    if isinstance(w, Q8) and Q8_KERNEL:
        b, t, d = h.shape
        return w.mm(h.reshape(b * t, d)).reshape(b, t, self.heads, self.head_dim)
    return _orig_proj(self, h, w)


def _out_q8(self, ctx):
    if isinstance(self.o, Q8) and Q8_KERNEL:
        b, t = ctx.shape[:2]
        return self.o.mm(ctx.reshape(b * t, -1))
    return _orig_out(self, ctx)


def _install_q8_patches():
    M.Dense.forward = _dense_forward
    M.Attention.proj, M.Attention.out = _proj_q8, _out_q8


def quantize_q8(model):
    _install_q8_patches()
    stats = {"tensors": 0, "params": 0, "min_scale": 1.0}

    def swap(mod, name, w2d, axis, transposed=False):
        p = getattr(mod, name)
        q = Q8(w2d, axis, p.shape, transposed)
        del mod._parameters[name]
        setattr(mod, name, q)
        stats["tensors"] += 1
        stats["params"] += p.numel()
        stats["min_scale"] = min(stats["min_scale"], float(q.s.min()))

    for mod in list(model.modules()):
        if isinstance(mod, M.Dense):
            swap(mod, "kernel", mod.kernel.data, 0)
        elif isinstance(mod, M.Attention):
            d = mod.q.shape[0]
            for n in ("q", "k", "v"):
                swap(mod, n, getattr(mod, n).data.reshape(d, -1), 0)
            swap(mod, "o", mod.o.data.reshape(d, -1).t().contiguous(), 0, transposed=True)
    swap(model, "embedding", model.embedding.data, 1)
    swap(model, "regular_embedding", model.regular_embedding.data, 1)
    return stats


def _attend_fp32_scores(self, q, k, v, valid, keep=None):
    """The port's attend(), with the q.k scores computed in fp32: in fp16 they reach 73,600
    in the encoder's first layer and overflow (fp16 max 65,504)."""
    logits = torch.einsum("bqnh,bknh->bnqk", q.float() * (1.0 / math.sqrt(self.head_dim)), k.float())
    logits = logits.masked_fill(~valid[:, None, None, :], -1e30)
    if self.sink_scalars is not None:
        b, n, tq, _ = logits.shape
        sink = self.sink_scalars.float()[None, :, None, None].expand(b, n, tq, 1)
        logits = torch.cat([sink, logits], dim=-1)
    probs = torch.softmax(logits, dim=-1)
    if keep is not None:
        probs = probs * keep
    if self.sink_scalars is not None:
        probs = probs[..., 1:]
    return torch.einsum("bnqk,bknh->bqnh", probs.to(v.dtype), v)


def _ffn_fp32_out(self, x):
    """FFN whose second matmul runs in fp32: encoder layers 0-1 peak near 30,000 there."""
    h = M.gelu(self.ffn_layer1(self.pre_norm(x)))
    k = self.ffn_layer2.kernel
    if isinstance(k, Q8) and Q8_KERNEL:
        y = k.mm(h.reshape(-1, h.shape[-1]), out_f32=True).reshape(*h.shape[:-1], -1)
    else:
        y = h.float() @ (k.full() if isinstance(k, Q8) else k).float()
    if self.ffn_layer2.bias is not None:
        y = y + self.ffn_layer2.bias.float()
    return x + self.post_norm(y).to(x.dtype)


def fp16_guards(model):
    torch.backends.cuda.matmul.allow_fp16_reduced_precision_reduction = False
    M.Attention.attend = _attend_fp32_scores
    for i in (0, 1):
        ffn = model.encoder_layers[i].ffn
        ffn.forward = types.MethodType(_ffn_fp32_out, ffn)


CACHE_VERSION = 1


def _cache_path(model_dir, cache_dir, dtype):
    src = os.path.join(model_dir, "mrt3_base.safetensors")
    st = os.stat(src)
    tag = "%d_%d_%s_v%d" % (st.st_size, int(st.st_mtime), str(dtype).split(".")[-1], CACHE_VERSION)
    return os.path.join(cache_dir, "mrt3_q8_%s.safetensors" % tag)


def _save_cache(model, path):
    """Writes the quantized, cast model: every state-dict tensor, each Q8's scales, the two
    non-persistent offset buffers, and each Q8's shape in the metadata."""
    from safetensors.torch import save_file
    tensors, meta = {}, {}
    for name, t in model.state_dict().items():
        tensors[name] = t.detach().contiguous().cpu()
    for name, mod in model.named_modules():
        if isinstance(mod, Q8):
            tensors[name + ".__s"] = mod.s.detach().contiguous().cpu()
            meta[name] = {"shape2d": list(mod.shape2d), "orig_shape": list(mod.orig_shape),
                          "transposed": mod.transposed}
    for name in ("mulan_offsets", "regular_offsets"):
        tensors["__buffer." + name] = getattr(model, name).detach().contiguous().cpu()
    tmp = path + ".tmp"
    save_file(tensors, tmp, metadata={"q8": json.dumps(meta)})
    os.replace(tmp, path)


def _load_cache(path, device, dtype):
    from safetensors import safe_open
    from safetensors.torch import load_file
    with safe_open(path, "pt") as f:
        meta = json.loads(f.metadata()["q8"])
    sd = load_file(path, device=str(device))
    with torch.device("meta"):
        model = M.MRT3Depthformer().eval()
    _install_q8_patches()
    for name, m in meta.items():
        parent_name, _, attr = name.rpartition(".")
        parent = model.get_submodule(parent_name) if parent_name else model
        q = Q8.saved(sd.pop(name + ".q"), sd.pop(name + ".__s"), m["shape2d"], m["orig_shape"], m["transposed"])
        q.out_dtype = dtype
        parent._parameters.pop(attr, None)
        setattr(parent, attr, q)
    for name in ("mulan_offsets", "regular_offsets"):
        model._buffers[name] = sd.pop("__buffer." + name)
    missing, unexpected = model.load_state_dict(sd, strict=False, assign=True)
    left = [n for n, p in list(model.named_parameters()) + list(model.named_buffers()) if p.is_meta]
    if left or unexpected:
        raise RuntimeError("weights cache does not fit the model: missing %s, unexpected %s" % (left[:5], unexpected[:5]))
    return model


def build(model_dir, device="cuda", dtype=torch.float16, phase=None, cache_dir=None):
    """Loads MRT3 with Q8 weights and the SpectroStream codec (fp32). Returns
    (model, encoder, decoder, quantizer, stats). `phase(name)` is called after each step, for
    start-up timing. With `cache_dir`, the quantized model is saved there on the first start and
    loaded straight to the GPU on later ones."""
    from safetensors.torch import load_file
    phase = phase or (lambda name: None)
    stats = None
    cache = _cache_path(model_dir, cache_dir, dtype) if cache_dir else None
    if cache and os.path.exists(cache):
        model = _load_cache(cache, device, dtype)
        if dtype == torch.float16:
            fp16_guards(model)
        phase("load q8 cache")
    else:
        model = M.MRT3Depthformer().eval()
        phase("construct")
        model.load_state_dict(load_file(os.path.join(model_dir, "mrt3_base.safetensors")), strict=False)
        phase("read weights")
        stats = quantize_q8(model)
        phase("quantize")
        if dtype == torch.float16:
            fp16_guards(model)
        model.to(dtype=dtype)
        for m in model.modules():
            if isinstance(m, Q8):
                m.out_dtype = dtype
        if cache:
            os.makedirs(cache_dir, exist_ok=True)
            _save_cache(model, cache)
            phase("write q8 cache")
        model.to(device=device)
        for m in model.modules():
            if isinstance(m, Q8):
                m.s = m.s.to(device)
        phase("to gpu")
    codec = os.path.join(model_dir, "spectrostream.safetensors")
    enc = load_spectrostream_encoder(codec, prefix="params/soundstream/encoder/").eval().to(device)
    dec, quant = load_spectrostream_decoder(codec)
    dec, quant = dec.eval().to(device), quant.to(device)
    phase("codec")
    return model, enc, dec, quant, stats
