"""Komites Live L6 spike, step 1: what a batched voice pair would cost, measured by parts.

A pair runs one model step with two rows (one per voice) instead of one, and also encodes two
input windows and decodes two output frames. The two-row step is already timed by the
Tighter style graph; this measures the codec at batch 1 and batch 2 so the pair's frame time
can be estimated before a VoicePair graph is built.

  python bench_pair_parts.py --port-dir ... --model-dir ... --cache-dir ... [--iters 300]

Prints JSON: per part, mean / p50 / p99 in ms at batch 1 and 2, the captured one- and two-row
frame graphs' replay times, and the estimated pair frame (two-row graph + the codec's batch-2
extra)."""
import argparse
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))


def stats(samples):
    import numpy as np
    a = np.array(samples)
    return {"mean": round(float(a.mean()), 3), "p50": round(float(np.percentile(a, 50)), 3),
            "p99": round(float(np.percentile(a, 99)), 3)}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--port-dir", required=True)
    ap.add_argument("--model-dir", required=True)
    ap.add_argument("--cache-dir", required=True)
    ap.add_argument("--iters", type=int, default=300)
    a = ap.parse_args()
    from komites_live.server import set_cache_env
    set_cache_env(a.cache_dir)
    sys.path.insert(0, a.port_dir)

    import torch
    from komites_live import q8
    from komites_live.voice import Voice
    from magenta_rt.torch.mrt3_engine import ENCODER_WINDOW, FRAME
    from magenta_rt.torch.spectrostream import codes_to_embeddings
    from magenta_rt.torch.spectrostream_encoder import rvq_encode

    q8.use_q8_kernel(True)
    model, enc, dec, quant, _ = q8.build(a.model_dir, "cuda", torch.float16, cache_dir=a.cache_dir)
    model.step = torch.compile(model.step, dynamic=False)
    voice = Voice(model, enc, dec, quant, rows=1)
    voice.capture()  # warms the conv kernels the codec uses, and captures both graphs

    def timed(fn, iters):
        out = []
        start, end = torch.cuda.Event(enable_timing=True), torch.cuda.Event(enable_timing=True)
        for _ in range(10):
            fn()
        torch.cuda.synchronize()
        for _ in range(iters):
            start.record()
            fn()
            end.record()
            torch.cuda.synchronize()
            out.append(start.elapsed_time(end))
        return stats(out)

    result = {}
    with torch.no_grad():
        for n in (1, 2):
            g = voice.sets[n]["graph"]
            result["graph_rows%d" % n] = timed(g.replay, a.iters)

        for b in (1, 2):
            win = torch.randn(b, ENCODER_WINDOW * FRAME, 2, device="cuda") * 0.1
            result["encode_b%d" % b] = timed(
                lambda: rvq_encode(enc.forward_features(win), quant, 8), a.iters)

        q = model.cfg.num_codebooks
        for b in (1, 2):
            st = {}
            z = torch.zeros(b, 1, q, dtype=torch.long, device="cuda")
            for _ in range(3):
                dec.decode_streaming(codes_to_embeddings(z, quant), st)
            emb = codes_to_embeddings(z, quant)

            def decode():
                s = dict(st)
                dec.decode_streaming(emb, s)

            result["decode_b%d" % b] = timed(decode, a.iters)

    extra = (result["encode_b2"]["p99"] - result["encode_b1"]["p99"]) \
        + (result["decode_b2"]["p99"] - result["decode_b1"]["p99"])
    result["pair_estimate_p99_ms"] = round(result["graph_rows2"]["p99"] + extra, 2)
    result["note"] = ("codec parts are eager (Python overhead included), so the batch-2 extra is "
                      "an upper bound; the graphs are replays")
    print(json.dumps(result, indent=1))


if __name__ == "__main__":
    main()
