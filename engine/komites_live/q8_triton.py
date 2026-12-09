"""W8A16 matmul for MRT3's Q8_0-style weights: y[M,N] = x[M,K] @ (q[K,N] * s[K//32,N]).

q is int8 with one fp32 scale per 32 rows (blocks along the contraction axis K). The kernel
loads int8 tiles, dequantizes in registers and multiplies on the tensor cores, so each
weight byte is read from memory once. Exposed as torch.ops.mrt.q8mm so torch.compile treats
it as one opaque op and CUDA graphs can capture it.

Autotuning tries 128+ configs per weight shape, which costs minutes on a fresh start. The best
configs measured on an RTX 2080 Super (sm_75) are pinned in q8_configs_sm75.json and loaded on
import when the GPU matches; other GPUs tune once and keep the result in TRITON_CACHE_DIR."""
import json
import os

import torch
import triton
import triton.language as tl

PINNED_FILE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "q8_configs_sm75.json")


@triton.autotune(
    configs=[triton.Config({"BLOCK_N": bn, "BLOCK_K": bk}, num_warps=w, num_stages=st)
             for bn in (32, 64, 128) for bk in (64, 128, 256) for w in (2, 4) for st in (2, 3)],
    key=["N", "K"], cache_results=True,
)
@triton.jit
def _q8mm_kernel(x_ptr, q_ptr, s_ptr, y_ptr, M, N, K,
                 sxm, sxk, sqk, sqn, ssk, ssn, sym, syn,
                 OUT_F32: tl.constexpr, BLOCK_M: tl.constexpr, BLOCK_N: tl.constexpr, BLOCK_K: tl.constexpr):
    pid_n = tl.program_id(0)
    pid_m = tl.program_id(1)
    offs_m = pid_m * BLOCK_M + tl.arange(0, BLOCK_M)
    offs_n = pid_n * BLOCK_N + tl.arange(0, BLOCK_N)
    acc = tl.zeros((BLOCK_M, BLOCK_N), dtype=tl.float32)
    for k0 in range(0, K, BLOCK_K):
        offs_k = k0 + tl.arange(0, BLOCK_K)
        xm = (offs_m[:, None] < M) & (offs_k[None, :] < K)
        x = tl.load(x_ptr + offs_m[:, None] * sxm + offs_k[None, :] * sxk, mask=xm, other=0.0)
        wm = (offs_k[:, None] < K) & (offs_n[None, :] < N)
        q = tl.load(q_ptr + offs_k[:, None] * sqk + offs_n[None, :] * sqn, mask=wm, other=0)
        s = tl.load(s_ptr + (offs_k[:, None] // 32) * ssk + offs_n[None, :] * ssn, mask=wm, other=0.0)
        w = (q.to(tl.float32) * s).to(tl.float16)
        acc += tl.dot(x.to(tl.float16), w)
    ym = (offs_m[:, None] < M) & (offs_n[None, :] < N)
    out = acc if OUT_F32 else acc.to(tl.float16)
    tl.store(y_ptr + offs_m[:, None] * sym + offs_n[None, :] * syn, out, mask=ym)


@triton.autotune(
    configs=[triton.Config({"BLOCK_N": bn, "BLOCK_K": bk, "SPLIT_K": sk}, num_warps=w, num_stages=st)
             for bn in (64, 128, 256) for bk in (32, 64, 128) for sk in (1, 2, 4, 8) for w in (4, 8) for st in (2, 3)
             if bn * bk <= 16384],
    key=["N", "K"], reset_to_zero=["y_ptr"], cache_results=True,
)
@triton.jit
def _q8gemv_kernel(x_ptr, q_ptr, s_ptr, y_ptr, M, N, K, sxm, sqk, ssk,
                   BLOCK_N: tl.constexpr, BLOCK_K: tl.constexpr, SPLIT_K: tl.constexpr):
    """M <= 2 rows. Plain FMAs into a [BLOCK_K, BLOCK_N] accumulator, reduced once at the end;
    one scale per 32 rows, broadcast; split-K partials added atomically into fp32 y."""
    pid_n = tl.program_id(0)
    pid_k = tl.program_id(1)
    offs_n = pid_n * BLOCK_N + tl.arange(0, BLOCK_N)
    nmask = offs_n < N
    k_per = tl.cdiv(K, SPLIT_K * BLOCK_K) * BLOCK_K
    k_lo = pid_k * k_per
    acc0 = tl.zeros((BLOCK_K // 32, 32, BLOCK_N), dtype=tl.float32)
    acc1 = tl.zeros((BLOCK_K // 32, 32, BLOCK_N), dtype=tl.float32)
    for k0 in range(k_lo, k_lo + k_per, BLOCK_K):
        offs_k = k0 + tl.arange(0, BLOCK_K)
        kmask = offs_k < K
        q = tl.load(q_ptr + offs_k[:, None] * sqk + offs_n[None, :], mask=kmask[:, None] & nmask[None, :], other=0)
        offs_b = k0 // 32 + tl.arange(0, BLOCK_K // 32)
        s = tl.load(s_ptr + offs_b[:, None] * ssk + offs_n[None, :], mask=(offs_b[:, None] * 32 < K) & nmask[None, :], other=0.0)
        w = tl.reshape(q.to(tl.float32), (BLOCK_K // 32, 32, BLOCK_N)) * s[:, None, :]
        x0 = tl.load(x_ptr + offs_k, mask=kmask, other=0.0).to(tl.float32)
        x1 = tl.load(x_ptr + sxm + offs_k, mask=kmask & (M > 1), other=0.0).to(tl.float32)
        acc0 += tl.reshape(x0, (BLOCK_K // 32, 32, 1)) * w
        acc1 += tl.reshape(x1, (BLOCK_K // 32, 32, 1)) * w
    r0 = tl.sum(tl.sum(acc0, axis=0), axis=0)
    r1 = tl.sum(tl.sum(acc1, axis=0), axis=0)
    if SPLIT_K == 1:
        tl.store(y_ptr + offs_n, r0, mask=nmask)
        tl.store(y_ptr + N + offs_n, r1, mask=nmask & (M > 1))
    else:
        tl.atomic_add(y_ptr + offs_n, r0, mask=nmask)
        tl.atomic_add(y_ptr + N + offs_n, r1, mask=nmask & (M > 1))


@torch.library.custom_op("mrt::q8mm", mutates_args=())
def q8mm(x: torch.Tensor, q: torch.Tensor, s: torch.Tensor, out_f32: bool) -> torch.Tensor:
    M, K = x.shape
    N = q.shape[1]
    if M <= 2:
        y = torch.zeros((M, N), device=x.device, dtype=torch.float32)
        grid = lambda meta: (triton.cdiv(N, meta["BLOCK_N"]), meta["SPLIT_K"])  # noqa: E731
        _q8gemv_kernel[grid](x, q, s, y, M, N, K, x.stride(0), q.stride(0), s.stride(0))
        return y if out_f32 else y.to(torch.float16)
    y = torch.empty((M, N), device=x.device, dtype=torch.float32 if out_f32 else torch.float16)
    grid = lambda meta: (triton.cdiv(N, meta["BLOCK_N"]), triton.cdiv(M, 16))  # noqa: E731
    _q8mm_kernel[grid](x, q, s, y, M, N, K, x.stride(0), x.stride(1), q.stride(0), q.stride(1),
                       s.stride(0), s.stride(1), y.stride(0), y.stride(1), OUT_F32=out_f32, BLOCK_M=16)
    return y


@q8mm.register_fake
def _(x, q, s, out_f32):
    return x.new_empty((x.shape[0], q.shape[1]), dtype=torch.float32 if out_f32 else torch.float16)


_KERNELS = {"q8mm": _q8mm_kernel, "q8gemv": _q8gemv_kernel}


def dump_tuned(path=PINNED_FILE):
    """Writes the configs autotuning chose in this process (run a few frames first)."""
    rows = []
    for name, k in _KERNELS.items():
        for key, cfg in k.cache.items():
            rows.append({"kernel": name, "key": [x if isinstance(x, (int, str)) else str(x) for x in key],
                         "kwargs": dict(cfg.kwargs), "num_warps": cfg.num_warps, "num_stages": cfg.num_stages})
    with open(path, "w", encoding="utf-8") as f:
        json.dump({"gpu": torch.cuda.get_device_name(), "capability": list(torch.cuda.get_device_capability()),
                   "triton": triton.__version__, "configs": rows}, f, indent=1)
    return len(rows)


def load_pinned(path=PINNED_FILE):
    """Seeds the autotuners with pinned configs if the file matches this GPU. Returns how many."""
    if not os.path.exists(path) or not torch.cuda.is_available():
        return 0
    with open(path, encoding="utf-8") as f:
        data = json.load(f)
    if list(torch.cuda.get_device_capability()) != data.get("capability"):
        return 0
    n = 0
    for row in data["configs"]:
        k = _KERNELS.get(row["kernel"])
        if k is None:
            continue
        k.cache[tuple(row["key"])] = triton.Config(row["kwargs"], num_warps=row["num_warps"],
                                                   num_stages=row["num_stages"])
        n += 1
    return n


PINNED = load_pinned()
