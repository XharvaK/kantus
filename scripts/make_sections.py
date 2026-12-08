#!/usr/bin/env python3
"""Writes the Kantus string and brass section SFZ files from the VSCO2 solo and section files.

Run with the isolated flag so nothing in the working folder shadows the standard library:

    py -I scripts/make_sections.py [content-root]

The content root defaults to Documents\\Kantus\\Content. Each section file stacks several VSCO2
instrument files by key range, one <group> header per part (global and group opcodes merged on
that header). Regions outside a part's range are dropped and the rest are clipped to it. When the
kept regions stop short of an edge of the range, the nearest region is stretched to reach it, and
a warning is printed when that stretch is more than four semitones.

The script is idempotent: an output that already holds the same text is left alone.
"""

import re
import sys
from pathlib import Path

SECTION_FOLDER = "SFZ/Orchestral/VSCO2"
MAX_STRETCH_SEMITONES = 4

# (output file, [(source file, low key, high key), ...]). MIDI keys, C4 = 60.
SECTIONS = [
    ("Kantus_StringSection.sfz", [
        ("ContrabassSusVB.sfz", 24, 40),
        ("CelloEnsSusVib.sfz", 41, 55),
        ("ViolaEnsSusVib.sfz", 56, 64),
        ("ViolinEnsSusVib.sfz", 65, 88),
    ]),
    ("Kantus_StringSectionQuiet.sfz", [
        ("ContrabassSusVB-Quiet.sfz", 24, 40),
        ("CelloEnsSusVib-Quiet.sfz", 41, 55),
        ("ViolaEnsSusVib-Quiet.sfz", 56, 64),
        ("ViolinEnsSusVib-Quiet.sfz", 65, 88),
    ]),
    ("Kantus_BrassSection.sfz", [
        ("TubaSus.sfz", 26, 38),
        ("TromboneSus.sfz", 39, 53),
        ("FHornSus.sfz", 54, 77),
        ("TrumpetSus.sfz", 54, 77),
        ("TrumpetSus.sfz", 78, 84),
    ]),
]

SECTION_HEADER = re.compile(r"<\s*([A-Za-z_]+)\s*>")
OPCODE = re.compile(r"(?:(?<=\s)|^)([A-Za-z_][A-Za-z0-9_]*)=")
NOTE_NAME = re.compile(r"^([a-gA-G])([#b]?)(-?\d+)$")
SEMITONE = {"c": 0, "d": 2, "e": 4, "f": 5, "g": 7, "a": 9, "b": 11}


def note_value(token, fallback):
    """A key as an SFZ file writes it: a number, or a name such as c4 (c4 = 60)."""
    token = token.strip()
    if re.fullmatch(r"-?\d+", token):
        return max(0, min(127, int(token)))
    match = NOTE_NAME.match(token)
    if not match:
        return fallback
    semitone = SEMITONE[match.group(1).lower()] + (1 if match.group(2) == "#" else -1 if match.group(2) == "b" else 0)
    return max(0, min(127, (int(match.group(3)) + 1) * 12 + semitone))


def parse_opcodes(body):
    """Ordered (key, value) pairs. A value runs to the next opcode, so it may hold spaces."""
    matches = list(OPCODE.finditer(body))
    pairs = []
    for index, match in enumerate(matches):
        end = matches[index + 1].start() if index + 1 < len(matches) else len(body)
        pairs.append((match.group(1).lower(), body[match.end():end].strip()))
    return pairs


def read_source(path):
    """Control values, the global opcodes, and one entry per group with its regions."""
    text = path.read_text(encoding="utf-8", errors="replace")
    text = "\n".join(line.split("//", 1)[0] for line in text.splitlines())
    headers = list(SECTION_HEADER.finditer(text))

    default_path = ""
    global_ops = []
    groups = []
    current = None

    for index, header in enumerate(headers):
        end = headers[index + 1].start() if index + 1 < len(headers) else len(text)
        name = header.group(1).lower()
        pairs = parse_opcodes(text[header.end():end])

        if name == "control":
            for key, value in pairs:
                if key == "default_path":
                    default_path = value
        elif name == "global":
            global_ops = pairs
        elif name == "group":
            current = {"ops": pairs, "regions": []}
            groups.append(current)
        elif name == "region":
            if current is None:
                current = {"ops": [], "regions": []}
                groups.append(current)
            current["regions"].append(pairs)
        else:
            raise ValueError("%s: section <%s> is not supported by make_sections.py" % (path.name, name))

    return default_path, global_ops, groups


def sample_relpath(default_path, sample):
    folder = default_path.replace("\\", "/").strip()
    if folder and not folder.endswith("/"):
        folder += "/"
    return folder + sample.replace("\\", "/").strip()


def build_part(root, source_name, low, high, warnings):
    """The <group> blocks for one part (one per source group), or None when no region reaches the range.

    Each block carries the source's global and group opcodes on its <group> header. Regions keep
    their own opcodes and get explicit lokey/hikey clipped to the part's range."""
    default_path, global_ops, groups = read_source(root / SECTION_FOLDER / source_name)

    blocks = []
    kept_total = 0
    for group in groups:
        header = dict(global_ops)
        header.update(dict(group["ops"]))
        kept = []

        for region in group["regions"]:
            own = dict(region)
            if "sample" not in own:
                continue
            if "key" in own:
                region_lo = region_hi = note_value(own["key"], 60)
            else:
                region_lo = note_value(own["lokey"], 0) if "lokey" in own else note_value(header.get("lokey", "0"), 0)
                region_hi = note_value(own["hikey"], 127) if "hikey" in own else note_value(header.get("hikey", "127"), 127)
            if region_hi < low or region_lo > high:
                continue

            rest = [(k, v) for k, v in region if k not in ("sample", "lokey", "hikey", "key")]
            if "key" in own and "pitch_keycenter" not in own:
                rest.append(("pitch_keycenter", own["key"]))

            kept.append({
                "sample": sample_relpath(default_path, own["sample"]),
                "lo": max(region_lo, low),
                "hi": min(region_hi, high),
                "rest": rest,
            })

        if not kept:
            continue

        lowest = min(region["lo"] for region in kept)
        if lowest > low:
            nearest = min(kept, key=lambda region: region["lo"])
            stretch = nearest["lo"] - low
            nearest["lo"] = low
            if stretch > MAX_STRETCH_SEMITONES:
                warnings.append("%s: stretched the low edge of keys %d-%d by %d semitones (%s)"
                                % (source_name, low, high, stretch, nearest["sample"]))

        highest = max(region["hi"] for region in kept)
        if highest < high:
            nearest = max(kept, key=lambda region: region["hi"])
            stretch = high - nearest["hi"]
            nearest["hi"] = high
            if stretch > MAX_STRETCH_SEMITONES:
                warnings.append("%s: stretched the high edge of keys %d-%d by %d semitones (%s)"
                                % (source_name, low, high, stretch, nearest["sample"]))

        for region in kept:
            if not (root / SECTION_FOLDER / region["sample"]).is_file():
                warnings.append("%s: missing sample %s" % (source_name, region["sample"]))

        block = ["<group>"] + ["%s=%s" % (key, value) for key, value in header.items()]
        for region in kept:
            block.append("<region>")
            block.append("sample=%s" % region["sample"])
            block.append("lokey=%d" % region["lo"])
            block.append("hikey=%d" % region["hi"])
            block += ["%s=%s" % (key, value) for key, value in region["rest"]]
        blocks.append(block)
        kept_total += len(kept)

    if not blocks:
        warnings.append("%s: no region reaches keys %d-%d" % (source_name, low, high))
        return None, 0

    lines = ["// %s, keys %d-%d" % (source_name, low, high)]
    for block in blocks:
        lines += block
    return lines, kept_total


def build_section(root, output_name, parts, warnings):
    lines = [
        "// %s: written by scripts/make_sections.py from the VSCO2 folder. Do not edit by hand." % output_name,
        "// One <group> per part, stacked by key range. Parts are clipped to their own range.",
        "",
    ]
    counts = []
    for source_name, low, high in parts:
        block, count = build_part(root, source_name, low, high, warnings)
        counts.append((source_name, low, high, count))
        if block is None:
            continue
        lines += block
        lines.append("")
    return "\r\n".join(lines).rstrip("\r\n") + "\r\n", counts


def main(argv):
    root = Path(argv[1]) if len(argv) > 1 else Path.home() / "Documents" / "Kantus" / "Content"
    folder = root / SECTION_FOLDER

    if not (folder / SECTIONS[0][1][0][0]).is_file():
        print("make_sections: VSCO2 folder not present at %s; nothing written." % folder)
        return 0

    warnings = []
    for output_name, parts in SECTIONS:
        text, counts = build_section(root, output_name, parts, warnings)
        output = folder / output_name
        previous = output.read_bytes() if output.is_file() else None
        status = "unchanged" if previous == text.encode("utf-8") else "wrote"
        if status == "wrote":
            output.write_bytes(text.encode("utf-8"))
        print("%s %s (%d bytes)" % (status, output, len(text.encode("utf-8"))))
        for source_name, low, high, count in counts:
            print("    %-30s keys %3d-%3d  regions %3d" % (source_name, low, high, count))

    for message in warnings:
        print("WARNING: %s" % message)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
