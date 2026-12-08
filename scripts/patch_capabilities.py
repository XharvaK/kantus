#!/usr/bin/env python3
"""Writes the `capabilities` block of every .kpatch whose preferred instrument is an SFZ.

    py -I scripts/patch_capabilities.py [content-root]

The content root defaults to Documents\\Kantus\\Content. The block describes what the bank really
plays, in the MIDI notes a track writes (sounding key minus every offset the loader adds):

    range            lowest and highest key any playable region sounds on
    sweetSpot        lowest and highest pitch_keycenter of those regions
    articulations    one entry per keyswitch (sw_last), named by sw_label when the file has one
    percussionMap    drum kits only: each key with regions, named from padMap or "unmapped"
    attackOffsetMs   median time to 10% of peak, over up to 12 regions near the sweet spot's middle

The SFZ reader follows the loader (src/dsp/StarterInstrumentPlugin.cpp): #include and #define $MACROs,
default_path, note_offset and octave_offset from <control>, and the global, group, region scope chain.
A patch whose SFZ cannot be read keeps its old block, and a patch without an SFZ has no block.

Files are rewritten in the PowerShell ConvertTo-Json layout the library uses, and only when their
text changes, so a second run leaves them alone.
"""

import json
import re
import statistics
import sys
from collections import OrderedDict
from pathlib import Path

import numpy as np
import soundfile as sf

REPO = Path(__file__).resolve().parent.parent
PATCHES = REPO / "resources" / "patches"
ALIASES = REPO / "resources" / "content-aliases.json"
DRUM_CATEGORIES = {"drum kit", "electronic drum kit"}
ATTACK_REGIONS = 12
ATTACK_FRACTION = 0.10
MAX_INCLUDE_DEPTH = 16


class SfzError(Exception):
    pass


# ---------------------------------------------------------------------------
# JSON in the PowerShell ConvertTo-Json layout (two spaces after the colon, deep indents).
# The layout is reproduced byte for byte for every existing .kpatch.
# ---------------------------------------------------------------------------

def dump_patch(value, column=0):
    if isinstance(value, dict):
        if not value:
            return "{\n" + " " * column + "}"
        lines = []
        for key, item in value.items():
            head = " " * (column + 4) + json.dumps(key) + ":  "
            lines.append(head + dump_patch(item, column + 4 + len(json.dumps(key)) + 3))
        return "{\n" + ",\n".join(lines) + "\n" + " " * column + "}"
    if isinstance(value, list):
        if not value:
            return "[\n\n" + " " * column + "]"
        items = [" " * (column + 4) + dump_patch(item, column + 4) for item in value]
        return "[\n" + ",\n".join(items) + "\n" + " " * column + "]"
    if value is True:
        return "true"
    if value is False:
        return "false"
    if value is None:
        return "null"
    if isinstance(value, float):
        return repr(value)
    if isinstance(value, int):
        return str(value)
    return json.dumps(value)


# ---------------------------------------------------------------------------
# SFZ reading, mirroring the loader
# ---------------------------------------------------------------------------

NOTE_NAME = re.compile(r"^([a-gA-G])([#b]?)(-?\d+)$")
SEMITONE = {"c": 0, "d": 2, "e": 4, "f": 5, "g": 7, "a": 9, "b": 11}
OPCODE = re.compile(r"(?:(?<=\s)|^)([A-Za-z0-9_]+)=")
LEADING_INT = re.compile(r"^\s*([+-]?\d+)")
DEFINE_NAME = re.compile(r"[A-Za-z0-9_]*")


def note_token(token, fallback):
    """A key as the loader reads it: digits, or a name such as c4 (c4 = 60)."""
    token = token.strip().lower()
    if not token:
        return fallback
    if re.fullmatch(r"[+-]?\d+", token):
        return max(0, min(127, int(token)))
    match = NOTE_NAME.match(token)
    if not match:
        return fallback
    semitone = SEMITONE[match.group(1)] + (1 if match.group(2) == "#" else -1 if match.group(2) == "b" else 0)
    return max(0, min(127, (int(match.group(3)) + 1) * 12 + semitone))


def int_value(text, fallback=0):
    match = LEADING_INT.match(text)
    return int(match.group(1)) if match else fallback


def expand_macros(text, macros):
    if not macros or "$" not in text:
        return text
    ordered = sorted(macros.items(), key=lambda item: -len(item[0]))
    result = text
    for _ in range(8):
        changed = False
        for name, value in ordered:
            token = "$" + name
            if token in result:
                result = result.replace(token, value)
                changed = True
        if not changed:
            break
    return result


def find_ci(text, needle):
    return text.lower().find(needle)


def consume_define(line, macros):
    """Removes one #define from the start of `line`, storing its value. Returns the rest of the line."""
    start = find_ci(line, "#define")
    if start < 0:
        return line
    pos = start + 7
    while pos < len(line) and line[pos] in " \t":
        pos += 1
    if pos >= len(line) or line[pos] != "$":
        return line[:start] + line[start + 7:]
    pos += 1
    name_match = DEFINE_NAME.match(line, pos)
    name = name_match.group(0)
    pos = name_match.end()
    if not name:
        return line[:start] + line[start + 7:]
    value_end = len(line)
    rest = line[pos:]
    next_include = find_ci(rest, "#include")
    next_define = find_ci(rest, "#define")
    if next_include >= 0:
        value_end = min(value_end, pos + next_include)
    if next_define >= 0:
        value_end = min(value_end, pos + next_define)
    value = line[pos:value_end].strip()
    comment = value.find("//")
    if comment >= 0:
        value = value[:comment].strip()
    if len(value) >= 2 and value[0] == '"' and value[-1] == '"':
        value = value[1:-1]
    macros[name] = expand_macros(value, macros)
    return line[:start] + line[value_end:]


def preprocess(path, root, macros, stack, depth, out):
    """Expands includes and macros into `out`, one entry per line, as the loader does."""
    if depth > MAX_INCLUDE_DEPTH:
        raise SfzError("include depth exceeded at %s" % path)
    key = str(path)
    if key in stack:
        raise SfzError("include cycle at %s" % path)
    if not path.is_file():
        raise SfzError("missing SFZ include %s" % path)
    text = path.read_text(encoding="utf-8", errors="replace")
    if not text:
        return
    stack.append(key)
    try:
        for line in re.split(r"\r\n|\r|\n", text):
            comment = line.find("//")
            if comment >= 0:
                line = line[:comment]
            built = []
            for _ in range(128):
                define_pos = find_ci(line, "#define")
                include_pos = find_ci(line, "#include")
                first = -1
                is_include = False
                if define_pos >= 0 and include_pos >= 0:
                    if include_pos < define_pos:
                        first, is_include = include_pos, True
                    else:
                        first = define_pos
                elif define_pos >= 0:
                    first = define_pos
                elif include_pos >= 0:
                    first, is_include = include_pos, True
                if first < 0:
                    built.append(expand_macros(line, macros))
                    break
                built.append(expand_macros(line[:first], macros))
                if is_include:
                    quote1 = line.find('"', first + 8)
                    quote2 = line.find('"', quote1 + 1) if quote1 >= 0 else -1
                    if quote1 < 0 or quote2 < 0:
                        raise SfzError("malformed include in %s" % path)
                    include_path = expand_macros(line[quote1 + 1:quote2].strip(), macros)
                    if not include_path:
                        raise SfzError("empty include in %s" % path)
                    inner = []
                    preprocess(root / include_path, root, macros, stack, depth + 1, inner)
                    built.append("".join(inner))
                    line = line[quote2 + 1:]
                else:
                    line = consume_define(line[first:], macros)
            out.append("".join(built) + "\n")
    finally:
        stack.pop()


def parse_opcodes(body):
    matches = list(OPCODE.finditer(body))
    pairs = []
    for index, match in enumerate(matches):
        end = matches[index + 1].start() if index + 1 < len(matches) else len(body)
        pairs.append((match.group(1).lower(), body[match.end():end].strip()))
    return pairs


def read_sfz(sfz_path):
    """Control values and one record per region that names a sample, after the loader's scope chain.

    Each record holds the region's effective opcodes (global, then group, then region) and whether
    its sample file exists. Sample paths follow the control section's default_path."""
    root = sfz_path.parent
    macros = {}
    preprocessed = []
    preprocess(sfz_path, root, macros, [], 0, preprocessed)
    text = "".join(preprocessed)

    cleaned = "\n".join(line.split("//", 1)[0] for line in text.split("\n"))
    sections = []
    pos = 0
    while pos < len(cleaned):
        open_at = cleaned.find("<", pos)
        if open_at < 0:
            break
        close_at = cleaned.find(">", open_at + 1)
        if close_at < 0:
            break
        header = cleaned[open_at + 1:close_at].strip().lower()
        next_open = cleaned.find("<", close_at + 1)
        body_end = next_open if next_open >= 0 else len(cleaned)
        sections.append((header, cleaned[close_at + 1:body_end]))
        pos = body_end

    control = {"default_path": "", "note_offset": 0, "octave_offset": 0}
    global_scope = {}
    group_scope = {}
    regions = []

    for header, body in sections:
        if header == "control":
            for key, value in parse_opcodes(body):
                if key == "default_path":
                    control["default_path"] = value
                elif key == "note_offset":
                    control["note_offset"] = max(-127, min(127, int_value(value)))
                elif key == "octave_offset":
                    control["octave_offset"] = max(-10, min(10, int_value(value)))
        elif header == "global":
            global_scope = dict(parse_opcodes(body))
            group_scope = dict(global_scope)
        elif header == "group":
            group_scope = dict(global_scope)
            group_scope.update(parse_opcodes(body))
        elif header == "region":
            scope = dict(group_scope)
            scope.update(parse_opcodes(body))
            if scope.get("sample", ""):
                regions.append(scope)

    default_path = control["default_path"].replace("\\", "/")
    if default_path and not default_path.endswith("/"):
        default_path += "/"

    records = []
    for scope in regions:
        relative = default_path + scope["sample"].replace("\\", "/")
        sample_path = root / relative
        if "key" in scope:
            low = high = note_token(scope["key"], 60)
            pitch = low
        else:
            low = note_token(scope.get("lokey", "0"), 0)
            high = note_token(scope.get("hikey", "127"), 127)
            pitch = note_token(scope["pitch_keycenter"], 60) if "pitch_keycenter" in scope \
                else (low if low == high else 60)
        if "pitch_keycenter" in scope and "key" in scope:
            pitch = note_token(scope["pitch_keycenter"], 60)
        # Regions no key press plays as a note stay out of the range and sweet spot:
        # - keyless: a key of -1 (the Salamander's pedal noises) or a CC trigger (on_locc/on_hicc);
        # - unpitched (outside drum kits, whose hits are often pitch_keytrack=0): pitch_keytrack=0, or a 0-127 span with no pitch_keycenter (the Black and
        #   Green guitars' feedback noise bed).
        key_texts = [scope.get(name, "").strip() for name in ("key", "lokey", "hikey")]
        keyless = any(text.startswith("-") for text in key_texts if text) \
            or any(name.startswith(("on_locc", "on_hicc")) for name in scope)
        unpitched = int_value(scope.get("pitch_keytrack", "100"), 100) == 0 \
            or ("pitch_keycenter" not in scope and "key" not in scope
                and min(low, high) == 0 and max(low, high) == 127)
        records.append({
            "keyless": keyless,
            "unpitched": unpitched,
            "low": min(low, high),
            "high": max(low, high),
            "pitch": pitch,
            "lovel": max(0, min(127, int_value(scope.get("lovel", "0")))),
            "hivel": max(0, min(127, int_value(scope.get("hivel", "127"), 127))),
            "offset": max(0, int_value(scope.get("offset", "0"))),
            "release": scope.get("trigger", "").lower() in ("release", "release_key"),
            "sw_lokey": note_token(scope.get("sw_lokey", ""), -1),
            "sw_hikey": note_token(scope.get("sw_hikey", ""), -1),
            "sw_last": note_token(scope.get("sw_last", ""), -1),
            "sw_label": scope.get("sw_label", "").strip(),
            "sample_path": sample_path,
            "exists": sample_path.is_file(),
        })
    return control, records


# ---------------------------------------------------------------------------
# Capabilities
# ---------------------------------------------------------------------------

_attack_cache = {}


def attack_offset_ms(sample_path, offset):
    """Milliseconds from the sample start (after `offset`) to 10% of its peak, or None when unreadable."""
    key = (str(sample_path), offset)
    if key in _attack_cache:
        return _attack_cache[key]
    result = None
    try:
        with sf.SoundFile(str(sample_path)) as handle:
            rate = handle.samplerate
            if offset < handle.frames:
                handle.seek(offset)
                data = handle.read(dtype="float32", always_2d=True)
                magnitude = np.max(np.abs(data), axis=1) if data.size else np.zeros(0, dtype=np.float32)
                peak = float(magnitude.max()) if magnitude.size else 0.0
                if peak > 0.0:
                    index = int(np.argmax(magnitude >= ATTACK_FRACTION * peak))
                    result = index * 1000.0 / rate
    except Exception:
        result = None
    _attack_cache[key] = result
    return result


def clamp_key(value):
    return max(0, min(127, value))


def build_capabilities(sfz_path, rel_path, note_offset, is_drum, pad_map, warnings):
    control, records = read_sfz(sfz_path)
    total_offset = control["note_offset"] + 12 * control["octave_offset"] + note_offset

    # The loader ignores keyswitch keys for sounding, and a release-trigger region never sounds
    # from a key press, so both stay out of the range (computeSfzKeyLayout, StarterInstrumentPlugin.cpp).
    switch_low = switch_high = -1
    for record in records:
        if record["sw_lokey"] >= 0:
            first = record["sw_lokey"]
            second = record["sw_hikey"] if record["sw_hikey"] >= 0 else first
            switch_low, switch_high = min(first, second), max(first, second)
            break

    playable = [record for record in records
                if not record["release"] and not record["keyless"]
                and (is_drum or not record["unpitched"])]
    usable = [record for record in playable if record["exists"]]
    if not usable:
        # Samples not installed on this machine: describe the declared regions, so the patch still
        # has a block. The attack time stays null because no sample can be decoded.
        usable = playable
        warnings.append("%s: no sample file is installed; range and sweet spot come from the declared regions"
                        % rel_path)
    if not usable:
        raise SfzError("no playable region in %s" % rel_path)

    sounding = set()
    for record in usable:
        for key in range(record["low"], record["high"] + 1):
            sounding.add(clamp_key(key))
    if switch_low >= 0:
        sounding = {key for key in sounding if not (switch_low <= key <= switch_high)}
    if not sounding:
        raise SfzError("no playable key in %s" % rel_path)

    pitches = [record["pitch"] for record in usable]
    written_range = (clamp_key(min(sounding) - total_offset), clamp_key(max(sounding) - total_offset))
    written_sweet = (clamp_key(min(pitches) - total_offset), clamp_key(max(pitches) - total_offset))

    switches = {}
    for record in records:
        if record["sw_last"] < 0:
            continue
        written = record["sw_last"] - total_offset
        if not 0 <= written <= 127:
            continue
        entry = switches.setdefault(record["sw_last"], [written, ""])
        if not entry[1] and record["sw_label"]:
            entry[1] = record["sw_label"]
    articulations = [OrderedDict([("name", label or "keyswitch %d" % written), ("keyswitch", written)])
                     for written, label in sorted(switches.values(), key=lambda entry: entry[0])]

    percussion_map = None
    if is_drum:
        names_by_note = OrderedDict()
        for name, note in pad_map.items():
            names_by_note.setdefault(note, name)
        percussion_map = OrderedDict()
        written_keys = sorted({key - total_offset for key in sounding if 0 <= key - total_offset <= 127})
        for key in written_keys:
            percussion_map[str(key)] = names_by_note.get(key, "unmapped")

    attack_candidates = []
    if usable:
        middle = (min(pitches) + max(pitches)) / 2.0
        by_pitch = {}
        for record in usable:
            by_pitch.setdefault(record["pitch"], []).append(record)
        for pitch, group in by_pitch.items():
            top = max(record["hivel"] for record in group)
            attack_candidates += [record for record in group if record["hivel"] == top]
        attack_candidates.sort(key=lambda record: (abs(record["pitch"] - middle), record["pitch"], str(record["sample_path"])))
        attack_candidates = attack_candidates[:ATTACK_REGIONS]

    attack_values = []
    for record in attack_candidates:
        value = attack_offset_ms(record["sample_path"], record["offset"])
        if value is not None:
            attack_values.append(value)
    attack = round(statistics.median(attack_values), 1) if attack_values else None
    if attack is None:
        warnings.append("%s: no sample could be decoded for attackOffsetMs" % rel_path)

    block = OrderedDict()
    block["derivedFrom"] = rel_path
    block["range"] = OrderedDict([("low", written_range[0]), ("high", written_range[1])])
    block["sweetSpot"] = OrderedDict([("low", written_sweet[0]), ("high", written_sweet[1])])
    block["articulations"] = articulations
    block["percussionMap"] = percussion_map
    block["attackOffsetMs"] = attack
    return block


# ---------------------------------------------------------------------------
# Driver
# ---------------------------------------------------------------------------

def load_aliases():
    table = {}
    if not ALIASES.is_file():
        return table
    data = json.loads(ALIASES.read_text(encoding="utf-8"))
    for entry in data.get("entries", []):
        canonical = str(entry.get("canonical", "")).strip()
        if canonical:
            table[canonical] = [str(item) for item in entry.get("legacy", [])]
    return table


def resolve_sfz(content, rel_path, aliases):
    """The file a relPath names: the canonical path, else a legacy alias that exists."""
    rel_path = rel_path.strip()
    if not rel_path:
        return None
    if Path(rel_path).is_absolute():
        return Path(rel_path) if Path(rel_path).is_file() else None
    canonical = content / rel_path
    if canonical.is_file():
        return canonical
    for legacy in aliases.get(rel_path, []):
        candidate = content / legacy
        if candidate.is_file():
            return candidate
    return None


def process_patch(path, content, aliases, warnings):
    """Returns (status, id, block). Status is "written", "unchanged", "removed", "kept" or "none"."""
    raw = path.read_text(encoding="utf-8")
    patch = json.loads(raw, object_pairs_hook=OrderedDict)
    patch_id = patch.get("id", path.stem)

    instrument = patch.get("instrument")
    preferred = instrument.get("preferred") if isinstance(instrument, dict) else None
    kind = str(preferred.get("kind", "")).strip().lower() if isinstance(preferred, dict) else ""

    if kind != "sfz":
        if "capabilities" not in patch:
            return "none", patch_id, None
        del patch["capabilities"]
        return write_if_changed(path, raw, patch, "removed"), patch_id, None

    rel_path = str(preferred.get("relPath", "")).strip()
    sfz_path = resolve_sfz(content, rel_path, aliases)
    if sfz_path is None:
        warnings.append("%s: SFZ not found (%s); block kept" % (patch_id, rel_path))
        return "kept", patch_id, None

    note_offset = max(-127, min(127, int_value(str(preferred.get("noteOffset", 0)))))
    category = str(patch.get("category", "")).strip().lower()
    pad_map = patch.get("padMap") if isinstance(patch.get("padMap"), dict) else OrderedDict()

    try:
        block = build_capabilities(sfz_path, rel_path, note_offset,
                                   category in DRUM_CATEGORIES, pad_map, warnings)
    except SfzError as error:
        warnings.append("%s: %s; block kept" % (patch_id, error))
        return "kept", patch_id, None

    patch["capabilities"] = block
    return write_if_changed(path, raw, patch, "written"), patch_id, block


def write_if_changed(path, raw, patch, changed_status):
    text = dump_patch(patch) + "\n"
    if text == raw:
        return "unchanged"
    path.write_text(text, encoding="utf-8", newline="\n")
    return changed_status


def describe(block):
    if block is None:
        return ""
    rng = block["range"]
    sweet = block["sweetSpot"]
    pct = block["percussionMap"]
    pct_text = "" if pct is None else " pads %d" % len(pct)
    attack = "-" if block["attackOffsetMs"] is None else "%.1f ms" % block["attackOffsetMs"]
    return "range %d-%d, sweet %d-%d, switches %d,%s attack %s" % (
        rng["low"], rng["high"], sweet["low"], sweet["high"],
        len(block["articulations"]), pct_text, attack)


def main(argv):
    content = Path(argv[1]) if len(argv) > 1 else Path.home() / "Documents" / "Kantus" / "Content"
    aliases = load_aliases()
    warnings = []
    counts = {}

    for path in sorted(PATCHES.glob("*/*.kpatch")):
        status, patch_id, block = process_patch(path, content, aliases, warnings)
        counts[status] = counts.get(status, 0) + 1
        if block is not None:
            print("%-36s %-9s %s" % (patch_id, status, describe(block)))

    print("patches: " + ", ".join("%s %d" % (key, counts[key]) for key in sorted(counts)))
    for message in warnings:
        print("WARNING: %s" % message)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
