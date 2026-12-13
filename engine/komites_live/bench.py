"""Komites Live L0 measurements, without Kantus: start-up phases, frame timing for one or two
voices with one or two conditioning rows, the encoder's share of a frame, and a listening render.

  python bench.py --port-dir ... --model-dir ... --musiccoca-dir ... --cache-dir ...
      --input backing.wav --out dir --case v1r1 [--case v1r2 --case v2r1 ...] [--dump-configs]

Each case runs the backing at real-time pace (one frame every 40 ms, as Kantus would) and
reports p50/p95/p99/max frame time, frames over budget, and VRAM. Writes <case>_part<v>.wav."""
import argparse
import json
import os
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port-dir", required=True)
    ap.add_argument("--model-dir", required=True)
    ap.add_argument("--musiccoca-dir", required=True)
    ap.add_argument("--cache-dir", required=True)
    ap.add_argument("--input", required=True)
    ap.add_argument("--out", required=True)
    ap.add_argument("--case", action="append", default=[], help="v<voices>r<rows>, e.g. v1r1, v1r2, v2r1")
    ap.add_argument("--seconds", type=float, default=30)
    ap.add_argument("--prompts", default="slap bass guitar, funky|rhodes electric piano")
    ap.add_argument("--roles", default="bass,other")
    ap.add_argument("--levels", type=int, default=6)
    ap.add_argument("--budget-ms", type=float, default=38.0)
    ap.add_argument("--dump-configs", action="store_true", help="write the tuned Triton configs to the pinned file")
    ap.add_argument("--no-compile", action="store_true")
    ap.add_argument("--check-independence", action="store_true",
                    help="v2pair: resetting row 1 must leave row 0 sample-identical")
    a = ap.parse_args()
    from komites_live.server import set_cache_env
    set_cache_env(a.cache_dir)
    sys.path.insert(0, a.port_dir)
    os.makedirs(a.out, exist_ok=True)

    t0 = time.perf_counter()
    times = {}
    last = [t0]

    def phase(name):
        now = time.perf_counter()
        times[name] = round(now - last[0], 2)
        last[0] = now

    import numpy as np
    import soundfile as sf
    import torch
    phase("import torch")
    from komites_live import q8, q8_triton
    from komites_live.style import Styles, at_levels
    from komites_live.voice import Voice
    from komites_live.host_smoke import read48
    from magenta_rt.torch.mrt3_engine import FRAME
    phase("import port")
    q8.use_q8_kernel(True)
    times["pinned_configs"] = q8_triton.PINNED
    model, enc, dec, quant, _ = q8.build(a.model_dir, "cuda", torch.float16, phase=phase, cache_dir=a.cache_dir)
    if not a.no_compile:
        model.step = torch.compile(model.step, dynamic=False)
    styles = Styles(a.musiccoca_dir)
    prompts = a.prompts.split("|")
    roles = a.roles.split(",")
    toks = [at_levels(styles.text(p), a.levels) for p in prompts]
    phase("styles")

    x = read48(a.input)[:int(a.seconds * 48000)]
    n = len(x) // FRAME
    x = (x[:n * FRAME] * min(1.0, 0.5 / (np.abs(x).max() + 1e-9))).astype(np.float32)
    ROLES = ("bass", "drums", "other", "bass+drums", "bass+other", "drums+other", "bass+drums+other")
    results = {"start_phases": times, "cases": {}}
    first = True
    for case in a.case or ["v1r1"]:
        is_pair = case == "v2pair"
        nv = 2 if is_pair else int(case[1])
        rows = 1 if is_pair else int(case[3])
        torch.cuda.empty_cache()
        torch.cuda.reset_peak_memory_stats()
        tc = time.perf_counter()
        voices, pair, pool = [], None, None
        if is_pair:
            from komites_live.voice_pair import VoicePair
            pair = VoicePair(model, enc, dec, quant, compile_step=not a.no_compile)
            pair.capture(None)
            pair.set_controls(0, style=toks[0], role=ROLES.index(roles[0]), seed=7)
            pair.set_controls(1, style=toks[1 % len(toks)],
                              role=ROLES.index(roles[1 % len(roles)]), seed=8)
        else:
            for v in range(nv):
                voice = Voice(model, enc, dec, quant, rows=rows)
                voice.capture(pool)
                pool = voice.pool()
                voice.set_controls(style=toks[v % len(toks)], role=ROLES.index(roles[v % len(roles)]),
                                   seed=7 + v)
                voices.append(voice)
        torch.cuda.synchronize()
        capture_s = time.perf_counter() - tc
        if first:
            phase("compile + capture (first case)")
            first = False
        parts = [np.zeros((n * FRAME + 8 * FRAME, 2), np.float32) for _ in range(nv)]
        out = np.zeros((FRAME, 2), np.float32)
        ms = []
        tstart = time.perf_counter() + 0.1
        for c in range(n):
            due = tstart + c * 0.04
            while time.perf_counter() < due:
                time.sleep(0.0005)
            t = time.perf_counter()
            if is_pair:
                pair.submit(0, x[c * FRAME:(c + 1) * FRAME])
                pair.submit(1, x[c * FRAME:(c + 1) * FRAME])
                pair.run()
            else:
                for voice in voices:
                    voice.submit(x[c * FRAME:(c + 1) * FRAME])
            torch.cuda.current_stream().synchronize()
            ms.append((time.perf_counter() - t) * 1000.0)
            if is_pair:
                for v in range(2):
                    pair.collect(v, out)
                    parts[v][(c + 6) * FRAME:(c + 7) * FRAME] = out
            else:
                for v, voice in enumerate(voices):
                    voice.collect(out)
                    parts[v][(c + 6) * FRAME:(c + 7) * FRAME] = out
        m = np.array(ms[5:])
        res = {"voices": nv, "rows": rows, "capture_s": round(capture_s, 1),
               "p50": round(float(np.percentile(m, 50)), 2), "p95": round(float(np.percentile(m, 95)), 2),
               "p99": round(float(np.percentile(m, 99)), 2), "max": round(float(m.max()), 2),
               "mean": round(float(m.mean()), 2), "over_budget": int((m > a.budget_ms).sum()),
               "frames": len(m), "vram_peak_mb": round(torch.cuda.max_memory_allocated() / 2**20),
               "vram_reserved_mb": round(torch.cuda.memory_reserved() / 2**20)}
        if nv == 2:
            res["part_max_diff"] = round(float(np.abs(parts[0] - parts[1]).max()), 6)
        mix = x.copy()
        for v in range(nv):
            p = parts[v][:len(x)]
            res.setdefault("part_rms_db", []).append(round(float(20 * np.log10(np.sqrt((p ** 2).mean()) + 1e-12)), 1))
            sf.write(os.path.join(a.out, "%s_part%d.wav" % (case, v)), p, 48000, subtype="PCM_24")
            mix = mix + p
        mix *= min(1.0, 0.95 / (np.abs(mix).max() + 1e-9))
        sf.write(os.path.join(a.out, "%s_mix.wav" % case), mix, 48000, subtype="PCM_24")
        results["cases"][case] = res
        print(json.dumps({case: res}, default=float), flush=True)
        del voices, pair, pool
    if a.check_independence:
        # Two identical runs are bit-comparable only on a deterministic path: the q8 split-K
        # reductions add parenthesized partials atomically, and cuDNN/TF32 reorder too, so a
        # ~1e-7 logit drift flips a sampled token now and then. Dense fp16 matmuls with
        # deterministic cuDNN and TF32 off repeat exactly over a whole render.
        from komites_live.voice_pair import VoicePair
        torch.cuda.empty_cache()
        q8.use_q8_kernel(False)
        torch.backends.cudnn.deterministic = True
        torch.backends.cudnn.benchmark = False
        torch.backends.cuda.matmul.allow_tf32 = False
        pair = VoicePair(model, enc, dec, quant, compile_step=not a.no_compile)
        pair.capture(None)
        pair.set_controls(0, style=toks[0], role=ROLES.index(roles[0]))
        pair.set_controls(1, style=toks[0], role=ROLES.index(roles[0]))

        def render(reset_at):
            pair.reset_pair()
            torch.manual_seed(11)
            out0 = np.zeros((n * FRAME, 2), np.float32)
            o = np.zeros((FRAME, 2), np.float32)
            for c in range(n):
                if c == reset_at:
                    pair.reset_row(1)
                pair.submit(0, x[c * FRAME:(c + 1) * FRAME])
                pair.submit(1, x[c * FRAME:(c + 1) * FRAME])
                pair.run()
                torch.cuda.current_stream().synchronize()
                pair.collect(0, o)
                out0[c * FRAME:(c + 1) * FRAME] = o
            return out0

        ref = render(None)
        ref2 = render(None)
        got = render(n // 2)
        noise = float(np.abs(ref - ref2).max())
        diff = float(np.abs(ref - got).max())
        results["check_independence"] = {
            "frames": n, "reset_at": n // 2,
            "identical": bool(np.array_equal(ref, got)),
            "max_abs_diff": round(diff, 9),
            "no_reset_noise": round(noise, 9)}
        print(json.dumps({"check_independence": results["check_independence"]}), flush=True)
    results["start_phases"] = times
    results["total_to_first_ready_s"] = round(sum(v for k, v in times.items() if isinstance(v, float)), 1)
    if a.dump_configs:
        results["dumped_configs"] = q8_triton.dump_tuned()
    with open(os.path.join(a.out, "bench.json"), "w", encoding="utf-8") as f:
        json.dump(results, f, indent=1, default=float)
    print(json.dumps(results, default=float), flush=True)


if __name__ == "__main__":
    main()
