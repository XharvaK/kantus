"""Exact replacement for the port's streaming transposed conv (zero-stuffing + conv2d) with the
native conv_transpose2d: flip the kernel, swap its channel axes, crop/pad to the same window."""
import torch
import torch.nn.functional as F
import magenta_rt.torch.spectrostream as SS

_orig = SS.SpectroStreamDecoder._s_conv_transpose


def _dilated_conv(xc, wk, bias, strides, pt, pf, cache, key):
    """== F.conv2d(F.pad(_dilate2d(xc, strides), (pf[0], pf[1], pt[0], pt[1])), wk, bias)"""
    wt = cache.get(key)
    if wt is None:
        wt = cache[key] = wk.flip(2, 3).transpose(0, 1).contiguous()
    kh, kw = wk.shape[2], wk.shape[3]
    sh, sw = strides
    n_h, n_w = xc.shape[2], xc.shape[3]
    full = F.conv_transpose2d(xc, wt, stride=strides)          # length (n-1)s + k per dim
    o_h = (n_h - 1) * sh + 1 + pt[0] + pt[1] - kh + 1
    o_w = (n_w - 1) * sw + 1 + pf[0] + pf[1] - kw + 1
    s_h, s_w = kh - 1 - pt[0], kw - 1 - pf[0]
    lf_h, lf_w = full.shape[2], full.shape[3]
    out = F.pad(full, (-s_w, s_w + o_w - lf_w, -s_h, s_h + o_h - lf_h))
    return out + bias.view(1, -1, 1, 1)


def _s_conv_transpose_native(self, x, prefix, kh, kw, strides, st, key):
    sh, sw = strides
    pt = SS._transpose_pad(kh, sh, "causal"); pf = SS._transpose_pad(kw, sw, "same")
    ctx = (pt[0] + sh - 1) // sh + 1
    c = st.get(key)
    if c is None:
        c = x.new_zeros(x.shape[0], x.shape[1], ctx, x.shape[3])
    C = x.shape[2]
    xc = torch.cat([c, x], dim=2)
    st[key] = xc[:, :, xc.shape[2] - ctx:, :]
    w = self._g(prefix + "/conv/kernel"); b = self._g(prefix + "/conv/bias")
    if not hasattr(self, "_ct_cache"):
        self._ct_cache = {}
    out = _dilated_conv(xc, w.permute(3, 2, 0, 1).to(x.dtype), b.to(x.dtype), strides, pt, pf, self._ct_cache, prefix)
    return out[:, :, out.shape[2] - C * sh:, :]


def use_native_conv_transpose(on=True):
    SS.SpectroStreamDecoder._s_conv_transpose = _s_conv_transpose_native if on else _orig
