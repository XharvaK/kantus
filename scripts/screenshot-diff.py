"""Compares two screenshot folders pixel for pixel (renders are deterministic).

    python scripts/screenshot-diff.py <before-dir> <after-dir>

Prints, per PNG present in both: same, or the changed pixel count, the largest channel
difference and the box around the change; writes <name>-diff.png into the after folder with
changed pixels in magenta over a dimmed copy. Exits 1 when any image changed or is missing.
"""
import sys
from pathlib import Path

import numpy as np
from PIL import Image


def main() -> int:
    before, after = Path(sys.argv[1]), Path(sys.argv[2])
    total = changed = 0

    for a in sorted(before.glob("*.png")):
        if a.name.endswith("-diff.png"):
            continue
        b = after / a.name
        total += 1
        if not b.exists():
            print("MISSING", a.name)
            changed += 1
            continue
        x = np.asarray(Image.open(a).convert("RGB"), dtype=np.int16)
        y = np.asarray(Image.open(b).convert("RGB"), dtype=np.int16)
        if x.shape != y.shape:
            print("SIZE   ", a.name, x.shape, y.shape)
            changed += 1
            continue
        d = np.abs(x - y).max(axis=2)
        n = int((d > 0).sum())
        if n == 0:
            print("same   ", a.name)
            continue
        changed += 1
        ys, xs = np.nonzero(d)
        print("DIFF    %-44s %7d px  max %3d  box x%d-%d y%d-%d" % (
            a.name, n, int(d.max()), xs.min(), xs.max(), ys.min(), ys.max()))
        out = (np.asarray(Image.open(b).convert("RGB")) // 3).astype(np.uint8)
        out[d > 0] = (255, 0, 255)
        Image.fromarray(out).save(after / (a.stem + "-diff.png"))

    print("%d of %d images changed" % (changed, total))
    return 1 if changed else 0


if __name__ == "__main__":
    sys.exit(main())
