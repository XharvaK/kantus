#!/usr/bin/env python3
"""How loud an SFZ instrument plays at each velocity, under Kantus and under the SFZ spec.

Usage:
    python sfz_velocity_probe.py <file.sfz> [--keys 36,38,42] [--vels 30,50,70,90,110,127]
                                 [--window-ms 250] [--json out.json]

For each key and velocity it finds the regions that would sound (attack trigger, CC gates
at their starting value, the default keyswitch), reads each region's sample, and measures the
RMS and peak of the first --window-ms after the sample offset. It then applies the region's
volume, amplitude, velocity crossfade and velocity gain two ways:

    kantus: the StarterInstrumentPlugin engine. curve = amp_velcurve_N points, else v * v, and
            veltrack = amp_veltrack plus its amp_veltrack_oncc modulation (with its curve).
            gain = 1 - veltrack * (1 - curve) when veltrack >= 0, else |veltrack| * (1 - curve).
    spec:   the SFZ spec as written: gain = 1 - veltrack * (1 - curve) with the same curve.

The starting value of a CC is set_cc, or set_hdcc scaled to 0 to 127, else 0. Round robins of
one key and velocity are averaged in power. The summary line per key gives the level change
from velocity 70 to 100, the usual verse to chorus move.

Reads WAV with the standard library. FLAC and OGG need the soundfile package
(pip install soundfile); samples it cannot read are listed and skipped.
"""

import argparse
import json
import math
import os
import re
import struct
import sys
import wave

NOTE_NAMES = {"c": 0, "d": 2, "e": 4, "f": 5, "g": 7, "a": 9, "b": 11}


def parse_key(value):
    """An SFZ key: a MIDI number or a note name where c4 is 60."""
    value = value.strip().lower()
    if re.fullmatch(r"-?\d+", value):
        return int(value)
    m = re.fullmatch(r"([a-g])([#b]?)(-?\d+)", value)
    if not m:
        return None
    semis = NOTE_NAMES[m.group(1)] + (1 if m.group(2) == "#" else -1 if m.group(2) == "b" else 0)
    return (int(m.group(3)) + 1) * 12 + semis


def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", " ", text, flags=re.S)
    return re.sub(r"//[^\n]*", " ", text)


INCLUDE = re.compile(r'#include\s+"([^"]+)"')


def expand(path, root_dir, defines, depth=0):
    """Inline #include and apply #define, as sfizz does (includes are relative to the root file)."""
    if depth > 16:
        return ""
    with open(path, "r", encoding="utf-8", errors="replace") as handle:
        text = strip_comments(handle.read())
    out = []
    for line in text.splitlines():
        stripped = line.strip()
        m = re.match(r'#define\s+(\$\w+)\s+(.*)$', stripped)
        if m:
            defines[m.group(1)] = m.group(2).strip()
            continue
        # #include counts anywhere on a line, as the engine reads it: the text before it, the
        # included file, then the text after it.
        pieces, pos = [], 0
        for m in INCLUDE.finditer(line):
            pieces.append(line[pos:m.start()])
            inc = os.path.join(root_dir, m.group(1).replace("\\", "/"))
            if os.path.isfile(inc):
                pieces.append(expand(inc, root_dir, defines, depth + 1))
            pos = m.end()
        if pieces:
            pieces.append(line[pos:])
            line = "".join(pieces)
        for name in sorted(defines, key=len, reverse=True):
            line = line.replace(name, defines[name])
        out.append(line)
    return "\n".join(out)


OPCODE = re.compile(r"([A-Za-z_][A-Za-z0-9_]*)=")


def parse_opcodes(body):
    """key=value pairs; a value runs to the next opcode, so sample paths may hold spaces."""
    result = {}
    matches = list(OPCODE.finditer(body))
    for i, m in enumerate(matches):
        end = matches[i + 1].start() if i + 1 < len(matches) else len(body)
        value = body[m.end():end].strip()
        key = m.group(1).lower()
        if key != "sample":
            value = value.split()[0] if value.split() else ""
        result[key] = value
    return result


def parse_sfz(path):
    root_dir = os.path.dirname(os.path.abspath(path))
    text = expand(path, root_dir, {})
    parts = re.split(r"<(\w+)>", text)
    control, glob, master, group = {}, {}, {}, {}
    regions = []
    for i in range(1, len(parts), 2):
        header = parts[i].lower()
        ops = parse_opcodes(parts[i + 1])
        if header == "control":
            control.update(ops)
        elif header == "global":
            glob, master, group = dict(ops), {}, {}
        elif header == "master":
            master, group = dict(ops), {}
        elif header == "group":
            group = dict(ops)
        elif header == "region":
            merged = {}
            for scope in (glob, master, group, ops):
                merged.update(scope)
            regions.append(merged)
    return root_dir, control, regions


def num(ops, key, default):
    try:
        return float(ops.get(key, default))
    except ValueError:
        return float(default)


def cc_start(control, cc):
    """Starting value of a controller: set_cc, else set_hdcc scaled to 0 to 127, else 0 (the engine)."""
    if "set_cc%d" % cc in control:
        return max(0, min(127, int(num(control, "set_cc%d" % cc, 0))))
    if "set_hdcc%d" % cc in control:
        return max(0, min(127, int(round(num(control, "set_hdcc%d" % cc, 0) * 127.0))))
    return 0


def sfz_cc_curve(curve, x):
    """The *_curvecc shapes of the SFZ spec for a controller value x in 0..1 (the engine's table)."""
    if curve == 1:
        return 2.0 * x - 1.0
    if curve == 2:
        return 1.0 - x
    if curve == 3:
        return 1.0 - 2.0 * x
    if curve == 4:
        return x * x
    if curve == 5:
        return math.sqrt(x)
    if curve == 6:
        return 1.0 - math.sqrt(1.0 - x)
    return x


def region_info(ops, control):
    lo, hi = None, None
    if "key" in ops:
        lo = hi = parse_key(ops["key"])
    if "lokey" in ops:
        lo = parse_key(ops["lokey"])
    if "hikey" in ops:
        hi = parse_key(ops["hikey"])
    if lo is None:
        lo = 0
    if hi is None:
        hi = 127
    shift = int(num(control, "note_offset", 0)) + 12 * int(num(control, "octave_offset", 0))
    curve = {}
    for k, v in ops.items():
        m = re.fullmatch(r"amp_velcurve_(\d+)", k)
        if m:
            try:
                curve[int(m.group(1))] = float(v)
            except ValueError:
                pass
    # amp_veltrack plus its CC modulation: each amp_veltrack_oncc goes through its amp_veltrack_curvecc shape
    # at the controller's starting value. The result is clamped to -100..100 percent.
    veltrack_pct = num(ops, "amp_veltrack", 100)
    for k in ops:
        m = re.fullmatch(r"amp_veltrack_oncc(\d+)", k)
        if m:
            cc = int(m.group(1))
            shape = sfz_cc_curve(int(num(ops, "amp_veltrack_curvecc%d" % cc, 0)), cc_start(control, cc) / 127.0)
            veltrack_pct += num(ops, k, 0) * shape
    veltrack_pct = max(-100.0, min(100.0, veltrack_pct))
    # CC gates (locc/hicc) test the controller's starting value.
    gates = {}
    for k in ops:
        m = re.fullmatch(r"(locc|hicc)(\d+)", k)
        if m:
            cc = int(m.group(2))
            lo_g, hi_g = gates.get(cc, (0, 127))
            if m.group(1) == "locc":
                lo_g = int(num(ops, k, 0))
            else:
                hi_g = int(num(ops, k, 127))
            gates[cc] = (lo_g, hi_g)
    cc_ok = all(lo_g <= cc_start(control, cc) <= hi_g for cc, (lo_g, hi_g) in gates.items())
    volume = num(ops, "volume", 0) + num(ops, "gain", 0)
    for extra in ("global_volume", "master_volume", "group_volume"):
        volume += num(ops, extra, 0)
    amplitude = num(ops, "amplitude", 100) / 100.0
    for extra in ("global_amplitude", "master_amplitude", "group_amplitude"):
        amplitude *= num(ops, extra, 100) / 100.0
    return {
        "lokey": lo + shift, "hikey": hi + shift,
        "lovel": int(num(ops, "lovel", 1)), "hivel": int(num(ops, "hivel", 127)),
        "volume": volume, "amplitude": amplitude,
        "veltrack": veltrack_pct / 100.0,
        "fade": {"in_lo": int(num(ops, "xfin_lovel", 0)), "in_hi": int(num(ops, "xfin_hivel", 0)),
                 "out_lo": int(num(ops, "xfout_lovel", 127)), "out_hi": int(num(ops, "xfout_hivel", 127)),
                 "power": ops.get("xf_velcurve", "gain").lower() == "power"},
        "curve": curve, "trigger": ops.get("trigger", "attack").lower(),
        "offset": int(num(ops, "offset", 0)), "sample": ops.get("sample", ""),
        "sw_last": ops.get("sw_last"), "sw_default": ops.get("sw_default"),
        "cc_ok": cc_ok,
    }


def velocity_fade(fade, vel):
    """Crossfade factor at MIDI velocity vel: the fade-in ramps 0 to 1 over xfin, the fade-out 1 to 0
    over xfout. Gain is linear; xf_velcurve=power takes the square root."""
    if vel >= fade["in_hi"]:
        fin = 1.0
    elif vel <= fade["in_lo"]:
        fin = 0.0
    else:
        fin = (vel - fade["in_lo"]) / float(fade["in_hi"] - fade["in_lo"])
    if vel <= fade["out_lo"]:
        fout = 1.0
    elif vel >= fade["out_hi"]:
        fout = 0.0
    else:
        fout = (fade["out_hi"] - vel) / float(fade["out_hi"] - fade["out_lo"])
    if fade["power"]:
        fin, fout = math.sqrt(fin), math.sqrt(fout)
    return fin * fout


def velocity_gain(veltrack, curve_v):
    """The engine's velocity gain: the response is weighted by veltrack, inverted below zero."""
    if veltrack >= 0.0:
        return 1.0 - veltrack * (1.0 - curve_v)
    return -veltrack * (1.0 - curve_v)


def curve_value(curve, v7):
    """sfizz: piecewise linear through the given points, 0 at 0 and 1 at 127 unless given."""
    points = {0: 0.0, 127: 1.0}
    points.update(curve)
    keys = sorted(points)
    for a, b in zip(keys, keys[1:]):
        if a <= v7 <= b:
            t = 0.0 if b == a else (v7 - a) / float(b - a)
            return points[a] + t * (points[b] - points[a])
    return points[keys[-1]]


def read_samples(path, offset, window_ms):
    """Mono float frames of the window, or None when the file cannot be read."""
    try:
        import soundfile  # optional
        with soundfile.SoundFile(path) as f:
            rate = f.samplerate
            f.seek(min(offset, max(0, f.frames - 1)))
            data = f.read(int(rate * window_ms / 1000.0), dtype="float32", always_2d=True)
            return [sum(frame) / len(frame) for frame in data.tolist()]
    except ImportError:
        pass
    except Exception:
        return None
    if not path.lower().endswith(".wav"):
        return None
    try:
        with wave.open(path, "rb") as w:
            width, channels, rate = w.getsampwidth(), w.getnchannels(), w.getframerate()
            w.setpos(min(offset, max(0, w.getnframes() - 1)))
            raw = w.readframes(int(rate * window_ms / 1000.0))
    except Exception:
        return None
    frames = []
    step = width * channels
    for i in range(0, len(raw) - step + 1, step):
        total = 0.0
        for c in range(channels):
            chunk = raw[i + c * width:i + (c + 1) * width]
            if width == 2:
                total += struct.unpack("<h", chunk)[0] / 32768.0
            elif width == 3:
                total += int.from_bytes(chunk, "little", signed=True) / 8388608.0
            elif width == 4:
                total += struct.unpack("<i", chunk)[0] / 2147483648.0
            else:
                total += (chunk[0] - 128) / 128.0
        frames.append(total / channels)
    return frames


def db(x):
    return 20.0 * math.log10(x) if x > 1e-9 else -180.0


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("sfz")
    parser.add_argument("--keys", default="")
    parser.add_argument("--vels", default="30,50,70,90,100,110,127")
    parser.add_argument("--window-ms", type=float, default=250.0)
    parser.add_argument("--json", default="")
    args = parser.parse_args()

    root_dir, control, raw_regions = parse_sfz(args.sfz)
    default_path = control.get("default_path", "").replace("\\", "/")
    regions = [region_info(r, control) for r in raw_regions]
    sw_default = next((r["sw_default"] for r in regions if r["sw_default"]), None)
    sw_first = next((r["sw_last"] for r in regions if r["sw_last"]), None)
    wanted_sw = parse_key(sw_default) if sw_default else (parse_key(sw_first) if sw_first else None)

    def active(r):
        if r["trigger"] != "attack" or not r["cc_ok"] or not r["sample"] or r["sample"].startswith("*"):
            return False
        if r["sw_last"] is not None and parse_key(r["sw_last"]) != wanted_sw:
            return False
        return True

    live = [r for r in regions if active(r)]
    if args.keys:
        keys = [parse_key(k) for k in args.keys.split(",")]
    else:
        keys = [k for k in (36, 38, 42, 40, 48, 60, 72) if any(r["lokey"] <= k <= r["hikey"] for r in live)][:4]
    vels = [int(v) for v in args.vels.split(",")]

    cache, unreadable = {}, set()

    def level(r):
        path = os.path.normpath(os.path.join(root_dir, default_path, r["sample"].replace("\\", "/")))
        key = (path, r["offset"])
        if key not in cache:
            frames = read_samples(path, r["offset"], args.window_ms)
            if not frames:
                unreadable.add(path)
                cache[key] = None
            else:
                rms = math.sqrt(sum(x * x for x in frames) / len(frames))
                cache[key] = (rms, max(abs(x) for x in frames))
        return cache[key]

    print("# %s" % os.path.basename(args.sfz))
    print("regions %d, sounding %d, default keyswitch %s" % (len(regions), len(live), wanted_sw))
    print("key  vel  layer      n  sampleRMS  kantusRMS  specRMS  kantusPeak specPeak  veltrack velcurve")
    report = {"file": args.sfz, "keys": {}}
    for key in keys:
        rows = []
        for vel in vels:
            hits = [r for r in live if r["lokey"] <= key <= r["hikey"] and r["lovel"] <= vel <= r["hivel"]]
            measured = [(r, level(r)) for r in hits]
            measured = [(r, m) for r, m in measured if m is not None]
            if not measured:
                print("%3d  %3d  (no readable region, %d matched)" % (key, vel, len(hits)))
                continue
            v = vel / 127.0
            p_sample = p_k = p_s = 0.0
            pk_k = pk_s = 0.0
            for r, (rms, peak) in measured:
                base = 10 ** (r["volume"] / 20.0) * r["amplitude"] * velocity_fade(r["fade"], vel)
                curve_v = curve_value(r["curve"], vel) if r["curve"] else v * v
                g_k = velocity_gain(r["veltrack"], curve_v)
                g_s = 1.0 - r["veltrack"] * (1.0 - curve_v)
                p_sample += rms * rms
                p_k += (rms * base * g_k) ** 2
                p_s += (rms * base * g_s) ** 2
                pk_k = max(pk_k, peak * base * g_k)
                pk_s = max(pk_s, peak * base * g_s)
            n = len(measured)
            r0 = measured[0][0]
            row = {"vel": vel, "layer": [r0["lovel"], r0["hivel"]], "n": n,
                   "sample_db": db(math.sqrt(p_sample / n)), "kantus_db": db(math.sqrt(p_k / n)),
                   "spec_db": db(math.sqrt(p_s / n)), "kantus_peak_db": db(pk_k), "spec_peak_db": db(pk_s),
                   "veltrack": r0["veltrack"] * 100, "velcurve": bool(r0["curve"])}
            rows.append(row)
            print("%3d  %3d  %3d-%-3d  %3d  %8.1f  %9.1f  %7.1f  %10.1f %8.1f  %8.0f %s" % (
                key, vel, row["layer"][0], row["layer"][1], n, row["sample_db"], row["kantus_db"],
                row["spec_db"], row["kantus_peak_db"], row["spec_peak_db"], row["veltrack"],
                "yes" if row["velcurve"] else "no"))
        by_vel = {r["vel"]: r for r in rows}
        if 70 in by_vel and 100 in by_vel:
            dk = by_vel[100]["kantus_db"] - by_vel[70]["kantus_db"]
            ds = by_vel[100]["spec_db"] - by_vel[70]["spec_db"]
            print("key %d: velocity 70 to 100 is %+.1f dB in Kantus, %+.1f dB by the spec" % (key, dk, ds))
        report["keys"][str(key)] = rows
    if unreadable:
        print("unreadable samples (%d), first: %s" % (len(unreadable), sorted(unreadable)[0]))
    report["unreadable"] = sorted(unreadable)
    if args.json:
        with open(args.json, "w", encoding="utf-8") as handle:
            json.dump(report, handle, indent=1)
    return 0


if __name__ == "__main__":
    sys.exit(main())
