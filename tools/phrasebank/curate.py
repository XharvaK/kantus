"""Curate the phrase bank from the candidates.

Every (candidate file, source file) pair is judged over all its phrases before
ranking: a near-uniform onset-phase histogram means the source has no beat
grid (drop `grid`), and the bass/keys part checks drop parts that are too
chordal, dense or high for the role (`not_bass`, `not_keys`). Holdout phrases
follow the same rules.

For each genre and role: rank energy and complexity inside that genre/role
pool (candidates and holdout together), write the holdout split, then pick up
to 32 grooves (and up to 8 fills for drums).  Selection balances energy
quartiles, round-robins over sources and then over source files, caps each
source file at 3 phrases (or ceil(32 / files) when the cell has fewer than 4
source files, which also sends no phrase to the holdout), and drops
near-duplicate phrases (Jaccard >= 0.9 on (grid_beat, midi) for drums,
(grid_beat) for everyone else).

Phrases are referenced by (file, byte offset): a candidate file is read once
to judge its source files, and its phrases are loaded again only when one is
actually picked.

    py -3 tools/phrasebank/curate.py
"""

from __future__ import annotations

import argparse
import bisect
import datetime
import json
import math
import os
import sys

import common
import paths

OUT_ROOT = paths.PHRASEBANK
BANK = os.path.join(OUT_ROOT, "bank")
GROOVES_PER_BANK = 32
FILLS_PER_BANK = 8
MAX_PER_SOURCE_FILE = 3
THIN_CELL_FILES = 4
JACCARD_LIMIT = 0.9
QUARTILES = 4
GRID_MIN_EVENTS = 100
GRID_ENTROPY_LIMIT = 0.95


class Ref:
    """One candidate phrase, addressed by its line in a candidates file."""

    __slots__ = ("path", "offset", "phrase_id", "source", "source_file", "kind",
                 "raw_energy", "energy", "raw_complexity", "complexity", "holdout")

    def __init__(self, path, offset, phrase):
        self.path = path
        self.offset = offset
        self.phrase_id = phrase["id"]
        self.source = phrase["source"]
        self.source_file = phrase["source_file"]
        self.kind = phrase["kind"]
        self.raw_energy = phrase["energy"]
        self.energy = phrase["energy"]
        self.raw_complexity = phrase["complexity"]
        self.complexity = phrase["complexity"]
        self.holdout = bool(phrase.get("holdout"))


def load_ref(ref):
    with open(ref.path, "rb") as handle:
        handle.seek(ref.offset)
        line = handle.readline()
    phrase = json.loads(line)
    phrase["energy"] = ref.energy
    phrase["complexity"] = ref.complexity
    return phrase


def candidate_files(root):
    out = []
    folder = os.path.join(root, "candidates")
    if not os.path.isdir(folder):
        return out
    for source in sorted(os.listdir(folder)):
        source_dir = os.path.join(folder, source)
        if not os.path.isdir(source_dir):
            continue
        for name in sorted(os.listdir(source_dir)):
            if name.endswith(".jsonl"):
                out.append((source, os.path.join(source_dir, name)))
    return out


def cell_of(path):
    stem = os.path.basename(path)[:-len(".jsonl")]
    genre, _sep, role = stem.rpartition("_")
    return genre, role


def played_fraction(phrase, event):
    """Beat-phase of one event: grid_beat plus its offset, mod one beat."""
    played = event["grid_beat"] + event["offset_ms"] * phrase["source_bpm"] / 60000.0
    return played - math.floor(played)


def pair_rejection(phrases):
    """Reason to drop a whole (candidate file, source file) pair, or None."""
    events = sum(len(phrase["events"]) for phrase in phrases)
    if events >= GRID_MIN_EVENTS:
        fractions = [played_fraction(phrase, event)
                     for phrase in phrases for event in phrase["events"]]
        if common.phase_entropy(fractions) >= GRID_ENTROPY_LIMIT:
            return "grid"
    role = phrases[0]["role"]
    if role == "bass":
        return common.bass_part_rejection(phrases)
    if role == "keys":
        return common.keys_part_rejection(phrases)
    return None


def scan(files):
    """Read every candidate once: judge each (file, source_file) pair over all
    its phrases, then build per-cell metric arrays and compact refs from the
    pairs that pass."""
    refs = {}
    metrics = {}
    dropped = {}
    for source, path in files:
        pairs = {}
        with open(path, "rb") as handle:
            offset = 0
            for line in handle:
                phrase = json.loads(line)
                pairs.setdefault(phrase["source_file"], []).append((offset, phrase))
                offset += len(line)
        for rows in pairs.values():
            phrases = [phrase for _offset, phrase in rows]
            reason = pair_rejection(phrases)
            if reason is not None:
                dropped[(source, reason)] = dropped.get((source, reason), 0) + 1
                continue
            cell = (phrases[0]["genre"], phrases[0]["role"])
            bucket = metrics.setdefault(cell, {"energy": [], "complexity": []})
            for offset, phrase in rows:
                bucket["energy"].append(phrase["energy"])
                bucket["complexity"].append(phrase["complexity"])
                refs.setdefault(cell, []).append(Ref(path, offset, phrase))
    for bucket in metrics.values():
        bucket["energy"].sort()
        bucket["complexity"].sort()
    return refs, metrics, dropped


def rank(value, ordered):
    if not ordered:
        return 0.0
    return round(bisect.bisect_right(ordered, value + 1e-12) / len(ordered), 2)


def quartile_of(value):
    return min(QUARTILES - 1, int(value * QUARTILES))


def signature(phrase):
    if phrase["role"] == "drums":
        return frozenset((round(e["grid_beat"], 4), e["midi"]) for e in phrase["events"])
    return frozenset(round(e["grid_beat"], 4) for e in phrase["events"])


def jaccard(a, b):
    if not a and not b:
        return 1.0
    return len(a & b) / len(a | b)


def round_robin_order(refs):
    """Order a quartile's refs: sources round-robin, then source files."""
    by_source = {}
    for ref in refs:
        by_source.setdefault(ref.source, {}).setdefault(ref.source_file, []).append(ref)
    file_queues = {}
    for source, files in by_source.items():
        queues = []
        for _name, file_refs in sorted(files.items()):
            file_refs.sort(key=lambda r: r.phrase_id)
            queues.append(list(file_refs))
        file_queues[source] = queues

    sources = sorted(file_queues)
    ordered = []
    while True:
        progressed = False
        for source in sources:
            for file_refs in file_queues[source]:
                if file_refs:
                    ordered.append(file_refs.pop(0))
                    progressed = True
                    break
        if not progressed:
            break
    return ordered


def pick(refs, wanted, per_file_cap):
    """Balanced, round-robin, non-duplicate selection from one genre/role pool."""
    buckets = {}
    for ref in refs:
        buckets.setdefault(quartile_of(ref.energy), []).append(ref)
    orders = {quartile: round_robin_order(rows) for quartile, rows in buckets.items()}

    chosen = []
    chosen_signatures = []
    chosen_ids = set()
    per_file = {}

    def try_add(ref):
        if ref.phrase_id in chosen_ids:
            return False
        key = (ref.source, ref.source_file)
        if per_file.get(key, 0) >= per_file_cap:
            return False
        phrase = load_ref(ref)
        sig = signature(phrase)
        for other in chosen_signatures:
            if jaccard(sig, other) >= JACCARD_LIMIT:
                return False
        chosen.append(phrase)
        chosen_signatures.append(sig)
        chosen_ids.add(ref.phrase_id)
        per_file[key] = per_file.get(key, 0) + 1
        return True

    quota = wanted // QUARTILES
    extra = wanted % QUARTILES
    for quartile in range(QUARTILES):
        target = quota + (1 if quartile < extra else 0)
        got = 0
        for ref in orders.get(quartile, []):
            if got >= target:
                break
            if try_add(ref):
                got += 1
    if len(chosen) < wanted:
        for quartile in range(QUARTILES):
            for ref in orders.get(quartile, []):
                if len(chosen) >= wanted:
                    break
                try_add(ref)
    return chosen


SKIP_LABELS = {
    "skipped_grid": "grid check",
    "skipped_meter": "not 4/4",
    "skipped_short": "too few notes / unreadable",
    "skipped_empty": "no notes",
    "skipped_style": "style out of scope",
    "skipped_notime": "no usable timing",
    "skipped_json": "unreadable JAMS",
    "skipped_nokeys": "no keys program",
}

SOURCE_NOTES = {
    "lucerne": "timing tier; its MIDI is audio-aligned, so `events.csv` `position` "
               "supplies the beat grid and `accent` the level",
    "filobass": "regridded onto `midi_from_score`: a played note keeps its score beat "
                "plus its residual against a tempo fitted locally through on-beat notes",
    "gigamidi": "expressive files; bass keeps a lowest-track fallback, keys only by "
                "piano/organ program",
    "guitarset": "JAMS beat annotation is the grid; JAMS carries no velocity, so vel is 90",
    "pop909": "PIANO track with chord_midi.txt labels",
}


def write_report(bank_totals, stats, pools, derived, dropped):
    lines = ["# Phrase bank report", ""]
    lines.append("Built %s from local corpora. 4/4 only; 4-bar phrases for bass, keys and "
                 "guitar, 2-bar drum grooves, 1-bar drum fills." % datetime.date.today().isoformat())
    lines.append("")
    lines.append("## Sources")
    lines.append("")
    lines.append("Counted from the candidates on disk; a file appears once per role it feeds.")
    lines.append("")
    lines.append("| source | role | files with phrases | holdout files | phrases written |")
    lines.append("|---|---|---|---|---|")
    for (source, role) in sorted(derived):
        row = derived[(source, role)]
        lines.append("| %s | %s | %d | %d | %d |"
                     % (source, role, row["files"], row["holdout_files"], row["phrases"]))
    lines.append("")
    lines.append("Files dropped before the cut:")
    lines.append("")
    lines.append("| source | reason | files |")
    lines.append("|---|---|---|")
    any_skip = False
    for source in sorted(stats):
        for key, label in SKIP_LABELS.items():
            count = stats[source].get(key, 0)
            if count:
                lines.append("| %s | %s | %d |" % (source, label, count))
                any_skip = True
    if not any_skip:
        lines.append("| - | none | 0 |")
    lines.append("")
    lines.append("Phrase and holdout counts are read from the files on disk; the skip "
                 "counters come from each ingest run (`candidates/<source>/_stats.json`).")
    lines.append("")
    lines.append("Pairs dropped whole before ranking (counted per candidate file and "
                 "source file together):")
    lines.append("")
    lines.append("| source | grid | not_bass | not_keys |")
    lines.append("|---|---|---|---|")
    dropped_sources = sorted({source for source, _reason in dropped})
    if not dropped_sources:
        lines.append("| - | 0 | 0 | 0 |")
    for source in dropped_sources:
        lines.append("| %s | %d | %d | %d |"
                     % (source,
                        dropped.get((source, "grid"), 0),
                        dropped.get((source, "not_bass"), 0),
                        dropped.get((source, "not_keys"), 0)))
    lines.append("")
    lines.append("`grid` means the played onsets spread evenly through the beat "
                 "(phase entropy >= %.2f over 12 bins, at least %d events); "
                 "`not_bass` and `not_keys` are the role part checks."
                 % (GRID_ENTROPY_LIMIT, GRID_MIN_EVENTS))
    lines.append("")
    for source in sorted(SOURCE_NOTES):
        if source in stats:
            lines.append("- **%s**: %s" % (source, SOURCE_NOTES[source]))
    lines.append("")

    lines.append("## Count table (grooves per genre and role, with sources)")
    lines.append("")
    lines.append("| genre | drums | bass | keys | guitar |")
    lines.append("|---|---|---|---|---|")
    for genre in common.GENRES:
        cells = []
        for role in common.ROLES:
            entry = bank_totals.get((genre, role))
            if entry is None:
                cells.append("-")
            else:
                marker = "; no holdout" if entry.get("no_holdout") else ""
                cells.append("%d (%s%s)"
                             % (entry["grooves"], ", ".join(entry["sources"]) or "-", marker))
        lines.append("| %s | %s |" % (genre, " | ".join(cells)))
    lines.append("")
    lines.append("Drum cells show grooves only; fills are listed in `bank/index.json`.")
    lines.append("")

    lines.append("## Cells under 12 grooves")
    lines.append("")
    thin = [(genre, role) for genre in common.GENRES for role in common.ROLES
            if bank_totals.get((genre, role), {}).get("grooves", 0) < 12]
    if not thin:
        lines.append("None.")
    for genre, role in thin:
        entry = bank_totals.get((genre, role), {})
        count = entry.get("grooves", 0)
        pool = pools.get((genre, role), {})
        total = pool.get("count", 0)
        n_files = pool.get("files", 0)
        sources = pool.get("sources", [])
        reason = []
        if not total:
            if pool.get("holdout", 0):
                reason.append("every source file for this cell fell into the holdout "
                              "(%d holdout phrases); holdout phrases never enter the bank"
                              % pool["holdout"])
            else:
                reason.append("no source in the brief covers this genre and role")
        else:
            reason.append("%d candidates from %d source files survive the holdout split"
                          % (total, n_files))
            if pool.get("no_holdout"):
                reason.append("the cell has fewer than %d source files, so no phrase goes "
                              "to the holdout and the per-file cap is ceil(32/files)"
                              % THIN_CELL_FILES)
            cap = pool.get("cap", MAX_PER_SOURCE_FILE)
            if n_files * cap < 12:
                reason.append("%d files x the %d-per-file cap is below 12"
                              % (n_files, cap))
            reason.append("sources: %s" % ", ".join(sources))
        lines.append("- **%s / %s**: %d grooves. %s." % (genre, role, count, "; ".join(reason)))
    lines.append("")

    lines.append("## GigaMIDI expressive filter")
    lines.append("")
    selection_path = os.path.join(paths.DATASETS, "GigaMIDI", "selection.json")
    if os.path.exists(selection_path):
        with open(selection_path, encoding="utf-8") as handle:
            selection = json.load(handle)
        lines.append("Column used: `%s`; threshold: %s."
                     % (selection.get("expressive_column"), selection.get("expressive_threshold")))
        lines.append("At most %d files per genre and role; %d files selected."
                     % (selection.get("cap_per_genre_role", 0), len(selection.get("files", []))))
        scan = selection.get("scan", {})
        lines.append("Metadata scan: %d rows, %d expressive, %d with no usable genre label."
                     % (scan.get("rows", 0), scan.get("expressive", 0), scan.get("no_genre", 0)))
    else:
        lines.append("selection.json was not found, so no GigaMIDI file was used.")
    lines.append("")
    lines.append("## Caps on phrase volume")
    lines.append("")
    lines.append("- **POP909**: every song, at most 12 phrases per song, spread evenly.")
    lines.append("- **GigaMIDI**: at most 300 files per genre and role (the metadata "
                 "selection cap), all 4-bar windows kept; keys tracks only by program.")
    lines.append("- Drums, guitar and bass keep every window: their files are short.")
    lines.append("")
    lines.append("## Sources not used")
    lines.append("")
    lines.append("- **Gilmore**, **Brown**: audio-aligned bass MIDI at a nominal tempo; "
                 "their ticks are not beats, so no beat grid can be recovered.")
    lines.append("- **PiJAMA**: transcribed solo piano with no beat grid.")
    lines.append("")
    report = "\n".join(lines)
    os.makedirs(BANK, exist_ok=True)
    with open(os.path.join(BANK, "REPORT.md"), "w", encoding="utf-8", newline="\n") as handle:
        handle.write(report)
    return report


def main(argv=None):
    global OUT_ROOT, BANK
    parser = argparse.ArgumentParser(description="Curate the phrase bank.")
    parser.add_argument("--output", default=OUT_ROOT)
    args = parser.parse_args(argv)

    OUT_ROOT = args.output
    BANK = os.path.join(OUT_ROOT, "bank")
    os.makedirs(BANK, exist_ok=True)

    files = candidate_files(OUT_ROOT)
    if not files:
        print("no candidate files under %s" % OUT_ROOT)
        return 1
    refs, metrics, dropped = scan(files)

    # clear stale holdout files; every cell writes its own below
    holdout_root = os.path.join(OUT_ROOT, "holdout")
    if os.path.isdir(holdout_root):
        for source in os.listdir(holdout_root):
            folder = os.path.join(holdout_root, source)
            if os.path.isdir(folder):
                for name in os.listdir(folder):
                    if name.endswith(".jsonl"):
                        os.remove(os.path.join(folder, name))

    index = []
    bank_totals = {}
    pools = {}
    derived = {}
    holdout_total = 0
    for genre in common.GENRES:
        for role in common.ROLES:
            cell = (genre, role)
            cell_refs = refs.get(cell, [])
            energy_sorted = metrics.get(cell, {}).get("energy", [])
            complexity_sorted = metrics.get(cell, {}).get("complexity", [])
            for ref in cell_refs:
                ref.energy = rank(ref.raw_energy, energy_sorted)
                ref.complexity = rank(ref.raw_complexity, complexity_sorted)
            files_in_cell = {(ref.source, ref.source_file) for ref in cell_refs}
            thin = 0 < len(files_in_cell) < THIN_CELL_FILES
            for ref in cell_refs:
                row = derived.setdefault((ref.source, role),
                                         {"files": set(), "holdout_files": set(),
                                          "phrases": 0})
                row["files"].add(ref.source_file)
                if ref.holdout and not thin:
                    row["holdout_files"].add(ref.source_file)
                row["phrases"] += 1
            if not cell_refs:
                bank_totals[cell] = {"grooves": 0, "fills": 0, "sources": [],
                                     "no_holdout": False}
                pools[cell] = {"count": 0, "files": 0, "sources": [], "holdout": 0,
                               "no_holdout": False, "cap": MAX_PER_SOURCE_FILE}
                continue

            holdout_rows = {}
            kept = []
            for ref in cell_refs:
                if ref.holdout and not thin:
                    holdout_rows.setdefault(ref.source, []).append(ref)
                else:
                    kept.append(ref)

            for source, rows in holdout_rows.items():
                path = os.path.join(OUT_ROOT, "holdout", source,
                                    "%s_%s.jsonl" % (genre, role))
                os.makedirs(os.path.dirname(path), exist_ok=True)
                with open(path, "w", encoding="utf-8", newline="\n") as handle:
                    for ref in rows:
                        handle.write(json.dumps(load_ref(ref), ensure_ascii=False) + "\n")
                holdout_total += len(rows)

            per_file_cap = MAX_PER_SOURCE_FILE
            if thin:
                per_file_cap = int(math.ceil(GROOVES_PER_BANK / float(len(files_in_cell))))
            grooves = [r for r in kept if r.kind == "groove"]
            fills = [r for r in kept if r.kind == "fill"] if role == "drums" else []
            picked_grooves = pick(grooves, GROOVES_PER_BANK, per_file_cap)
            picked_fills = pick(fills, FILLS_PER_BANK, per_file_cap)
            picked = picked_grooves + picked_fills
            for phrase in picked:
                phrase["holdout"] = False
            picked.sort(key=lambda p: (p["energy"], p["id"]))

            path = os.path.join(BANK, "%s_%s.json" % (genre, role))
            with open(path, "w", encoding="utf-8") as handle:
                json.dump({"genre": genre, "role": role, "phrases": picked},
                          handle, ensure_ascii=False, indent=1)
                handle.write("\n")
            index.append({"genre": genre, "role": role,
                          "count": len(picked), "fills": len(picked_fills)})
            bank_totals[cell] = {
                "grooves": len(picked_grooves),
                "fills": len(picked_fills),
                "sources": sorted({p["source"] for p in picked_grooves}),
                "no_holdout": thin,
            }
            pools[cell] = {
                "count": len(kept),
                "files": len(files_in_cell),
                "sources": sorted({r.source for r in kept}),
                "holdout": sum(len(rows) for rows in holdout_rows.values()),
                "no_holdout": thin,
                "cap": per_file_cap,
            }
            print("%-10s %-6s %2d grooves %d fills (from %d candidates)"
                  % (genre, role, len(picked_grooves), len(picked_fills), len(kept)))

    with open(os.path.join(BANK, "index.json"), "w", encoding="utf-8") as handle:
        json.dump({
            "version": 1,
            "built": datetime.date.today().isoformat(),
            "files": index,
        }, handle, indent=1)
        handle.write("\n")
    print("holdout phrases: %d" % holdout_total)
    for key in derived:
        derived[key]["files"] = len(derived[key]["files"])
        derived[key]["holdout_files"] = len(derived[key]["holdout_files"])
    print(write_report(bank_totals, common.read_stats(OUT_ROOT), pools, derived, dropped))
    return 0


if __name__ == "__main__":
    sys.exit(main())
