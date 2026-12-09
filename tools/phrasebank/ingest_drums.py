"""Drum phrases from the Groove MIDI Dataset.

Groove files are single-track human drumming at a fixed tempo.  "beat" files
are grooves (2-bar phrases, hop 2), "fill" files are fills (1 bar, the bar
holding the most notes).  Style labels in info.csv map onto the bank genres:

    pop                  -> pop
    rock*                -> rock
    funk*, soul*         -> funk_soul
    jazz*                -> jazz
    *bossa*              -> bossa

Everything else (hiphop, latin/samba, afrocuban, reggae, ...) is out of scope.

    py -3 tools/phrasebank/ingest_drums.py [--limit N]
"""

from __future__ import annotations

import argparse
import csv
import os
import sys

import common

GMD_ROOT = r"C:\Users\Xharv\Documents\Kantus\Content\Groove\groove"
GMD_INFO = os.path.join(GMD_ROOT, "info.csv")
OUT_ROOT = r"C:\Users\Xharv\Documents\Kantus\Phrasebank"
SOURCE = "gmd"
LICENCE = "CC BY 4.0"

STYLE_MAP = (
    ("bossa", "bossa"),
    ("pop", "pop"),
    ("rock", "rock"),
    ("funk", "funk_soul"),
    ("soul", "funk_soul"),
    ("jazz", "jazz"),
    ("latin", "bossa"),
)


def genre_for(style):
    label = style.lower()
    for token, genre in STYLE_MAP:
        if token == "bossa":
            if "bossa" in label:
                return genre
        elif token == "latin":
            if "latin" in label and "bossa" in label:
                return genre
        elif label.startswith(token) or ("/" + token) in label or label == token:
            return genre
    return None


def load_rows():
    csv.field_size_limit(1 << 30)
    with open(GMD_INFO, encoding="utf-8", newline="") as handle:
        return list(csv.DictReader(handle))


def busiest_bar(notes, bars, midi):
    """Bar index (0-based) holding the most notes, or None when the file is empty."""
    if not notes:
        return None
    end_bar = int(max(n.beat for n in notes) // common.BEATS_PER_BAR)
    best = None
    best_count = -1
    for start in range(0, end_bar + 1):
        count = len(common.slice_window(notes, start, bars))
        if count > best_count:
            best, best_count = start, count
    return best


def main(argv=None):
    parser = argparse.ArgumentParser(description="Ingest GMD drum phrases.")
    parser.add_argument("--limit", type=int, default=0, help="stop after N usable files (debug)")
    args = parser.parse_args(argv)

    rows = load_rows()
    stats = {
        "files_read": 0,
        "skipped_meter": 0,
        "skipped_grid": 0,
        "skipped_empty": 0,
        "holdout_files": 0,
        "candidates": 0,
        "holdout": 0,
        "per_genre": {},
    }
    used = 0

    out_candidates = os.path.join(OUT_ROOT, "candidates", SOURCE)

    for row in rows:
        style = row.get("style") or ""
        genre = genre_for(style)
        if genre is None:
            continue
        if (row.get("time_signature") or "") != "4-4":
            stats["skipped_meter"] += 1
            continue
        source_file = (row.get("midi_filename") or "").replace("\\", "/")
        if not source_file:
            continue
        candidate_path = os.path.join(out_candidates, "%s_drums.jsonl" % genre)
        if source_file in common.existing_source_files(candidate_path):
            continue

        path = os.path.join(GMD_ROOT, source_file.replace("/", os.sep))
        if not os.path.exists(path):
            continue
        stats["files_read"] += 1
        try:
            midi = common.load_midi(path)
        except Exception as exc:  # unreadable files are counted, not fatal
            stats["skipped_empty"] += 1
            print("skip   %s (%s)" % (source_file, exc))
            continue

        notes = [n for t in midi.tracks for n in t.notes]
        if not notes:
            stats["skipped_empty"] += 1
            continue
        if common.grid_fraction(notes) < 0.60:
            stats["skipped_grid"] += 1
            continue

        kind = "fill" if (row.get("beat_type") or "") == "fill" else "groove"
        if kind == "fill":
            bars = 1
            start_bars = [busiest_bar(notes, bars, midi)]
            start_bars = [b for b in start_bars if b is not None]
        else:
            bars = 2
            end_bar = int(max(n.beat for n in notes) // common.BEATS_PER_BAR)
            start_bars = list(range(0, max(1, end_bar - 1), 2))

        bpm_row = float(row.get("bpm") or 0) or None

        phrases = []
        for start_bar in start_bars:
            window = common.slice_window(notes, start_bar, bars)
            if not common.window_is_usable(window, bars):
                continue
            bpm = midi.bpm_at_beat(start_bar * common.BEATS_PER_BAR) if bpm_row is None else bpm_row
            events = common.make_events(window, bpm, bars)
            phrases.append(
                {
                    "id": common.phrase_id(SOURCE, genre, "drums", source_file, start_bar),
                    "role": "drums",
                    "genre": genre,
                    "kind": kind,
                    "tier": "played",
                    "source": SOURCE,
                    "source_file": source_file,
                    "licence": LICENCE,
                    "meter": [4, 4],
                    "bars": bars,
                    "source_bpm": round(float(bpm), 2),
                    "swing_ratio": common.swing_ratio(window),
                    "energy": common.raw_energy(window, "drums", bars),
                    "complexity": common.raw_complexity(events),
                    "holdout": common.is_holdout(source_file),
                    "chords": [],
                    "chords_source": "none",
                    "events": events,
                    "cc64": [],
                }
            )

        if not phrases:
            continue
        if phrases[0]["holdout"]:
            stats["holdout_files"] += 1
            stats["holdout"] += len(phrases)
        else:
            stats["candidates"] += len(phrases)
        common.append_jsonl(candidate_path, phrases)
        stats["per_genre"][genre] = stats["per_genre"].get(genre, 0) + len(phrases)
        used += 1
        if args.limit and used >= args.limit:
            break

    common.write_stats(OUT_ROOT, SOURCE, stats)
    print("gmd drums:", stats)
    return 0


if __name__ == "__main__":
    sys.exit(main())
