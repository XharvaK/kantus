"""Guitar phrases and bossa thumb bass from GuitarSet.

GuitarSet ships 360 JAMS files: six solo takes and six comp takes per player,
one per style (SS, Rock, Funk, Jazz, BN).  Only the comp takes are used.

    comp take, all six strings              -> guitar, genre from the style
    comp take, strings 0 and 1 (low E, A)   -> bass, bossa (thumb bass)

The JAMS beat annotation replaces the tick grid for this source: the notes
were transcribed from audio, so their own file grid is not the musical grid.
Notes are snapped after mapping their times onto the annotated beats.

JAMS note_midi carries no velocity, so every note gets 90; nothing in the
annotation-only download provides dynamics.

    py -3 tools/phrasebank/ingest_guitarset.py [--limit N]
"""

from __future__ import annotations

import argparse
import bisect
import json
import os
import sys

import common

GUITARSET_ROOT = r"C:\Users\Xharv\Documents\Kantus\Datasets\GuitarSet"
OUT_ROOT = r"C:\Users\Xharv\Documents\Kantus\Phrasebank"
SOURCE = "guitarset"
LICENCE = "CC BY 4.0"
FIXED_VELOCITY = 90

STYLE_GENRE = {
    "SS": "pop",
    "Rock": "rock",
    "Funk": "funk_soul",
    "Jazz": "jazz",
    "BN": "bossa",
}

OPEN_STRINGS = (40, 45, 50, 55, 59, 64)  # low E .. high E
THUMB_STRINGS = (0, 1)

CHORD_QUALITY = {
    "maj": "maj",
    "min": "min",
    "7": "7",
    "maj7": "maj7",
    "min7": "m7",
    "m7": "m7",
    "hdim7": "m7b5",
    "dim": "dim",
    "aug": "aug",
    "sus4": "sus",
    "sus2": "sus",
}

NOTE_NAMES = {"C": 0, "C#": 1, "Db": 1, "D": 2, "D#": 3, "Eb": 3, "E": 4, "F": 5,
              "F#": 6, "Gb": 6, "G": 7, "G#": 8, "Ab": 8, "A": 9, "A#": 10,
              "Bb": 10, "B": 11}


def parse_chord(text):
    """'C#:maj/1' -> (1, 'maj'); None when the label is unusable."""
    if not text or ":" not in text:
        return None
    root_text, rest = text.split(":", 1)
    quality_text = rest.split("/", 1)[0].strip()
    root_text = root_text.strip()
    if root_text not in NOTE_NAMES:
        return None
    quality = CHORD_QUALITY.get(quality_text)
    if quality is None:
        return None
    return NOTE_NAMES[root_text], quality


def is_plain_chord_annotation(annotation):
    """Prefer the annotation without inversion suffixes ('X:maj' over 'X:maj/1')."""
    for obs in annotation["data"]:
        if "/" in str(obs["value"]):
            return False
    return True


class JamsTake:
    def __init__(self, path):
        with open(path, encoding="utf-8") as handle:
            self.doc = json.load(handle)
        annotations = self.doc["annotations"]

        self.notes_by_string = {}
        beat_rows = []
        tempo = None
        chord_annotations = []
        for annotation in annotations:
            namespace = annotation["namespace"]
            if namespace == "note_midi":
                string = len(self.notes_by_string)
                rows = []
                for obs in annotation["data"]:
                    rows.append((float(obs["time"]), float(obs["duration"]),
                                 int(round(float(obs["value"])))))
                rows.sort(key=lambda r: r[0])
                self.notes_by_string[string] = rows
            elif namespace == "beat_position":
                for obs in annotation["data"]:
                    beat_rows.append(float(obs["time"]))
            elif namespace == "tempo" and tempo is None:
                for obs in annotation["data"]:
                    tempo = float(obs["value"])
                    break
            elif namespace == "chord":
                chord_annotations.append(annotation)

        self.beat_times = sorted(set(beat_rows))
        self.tempo = tempo or 120.0

        plain = [a for a in chord_annotations if is_plain_chord_annotation(a)]
        chosen = plain[0] if plain else (chord_annotations[0] if chord_annotations else None)
        self.chord_spans = []
        if chosen is not None:
            for obs in chosen["data"]:
                parsed = parse_chord(str(obs["value"]))
                if parsed is not None:
                    self.chord_spans.append((float(obs["time"]), parsed[0], parsed[1]))

    def beat_of(self, sec):
        """Fractional beat number from the annotated beat times."""
        times = self.beat_times
        if not times:
            return sec * self.tempo / 60.0
        i = bisect.bisect_right(times, sec) - 1
        i = max(0, min(i, len(times) - 1))
        if i + 1 >= len(times):
            extra = sec - times[i]
            interval = times[i] - times[i - 1] if i > 0 else 0.5
            return i + extra / interval if interval > 0 else float(i)
        span = times[i + 1] - times[i]
        return i + (sec - times[i]) / span if span > 0 else float(i)

    def notes(self, strings):
        out = []
        base = self.beat_times[0] if self.beat_times else 0.0
        for string in strings:
            for sec, duration, midi in self.notes_by_string.get(string, []):
                start = self.beat_of(sec)
                end = self.beat_of(sec + duration)
                out.append(common.Note(sec - base, duration, start,
                                       max(0.05, end - start), midi, FIXED_VELOCITY, string))
        out.sort(key=lambda n: (n.beat, n.midi))
        return out

    def chords_in_window(self, start_beat, bars):
        end_beat = start_beat + bars * common.BEATS_PER_BAR
        spans = []
        carry = None
        for sec, root, quality in self.chord_spans:
            beat = self.beat_of(sec)
            if beat <= start_beat:
                carry = (root, quality)
            elif beat < end_beat:
                spans.append({"beat": float(beat - start_beat), "root_pc": int(root),
                              "quality": quality})
        spans.sort(key=lambda c: c["beat"])
        if carry is not None and (not spans or spans[0]["beat"] > 0.0):
            # the chord sounding at the window start carries into it
            spans.insert(0, {"beat": 0.0, "root_pc": int(carry[0]),
                             "quality": carry[1]})
        return spans


def build_phrase(role, genre, take, source_file, start_bar, window, chords, bpm, holdout):
    ordered = sorted(window, key=lambda n: (n.beat, n.midi))
    groups = common.group_numbers([n.sec for n in ordered])
    events = []
    if role == "guitar":
        for note, group in zip(ordered, groups):
            event = common.note_event(note, bpm)
            string = min(note.channel, 5)
            event["string"] = string
            event["fret"] = int(note.midi - OPEN_STRINGS[string])
            event["group"] = group
            events.append(event)
    else:
        events = [common.note_event(n, bpm) for n in ordered]
    common.clamp_events_to_window(events, 4)
    common.sort_events(events)
    chords = [c for c in chords if 0.0 <= c["beat"] < 4 * common.BEATS_PER_BAR]
    if role == "bass" and not chords:
        chords = common.estimate_chords_bass(ordered, 4)
    if role == "bass":
        common.tag_bass_events(events, chords)

    return {
        "id": common.phrase_id(SOURCE, genre, role, source_file, start_bar),
        "role": role,
        "genre": genre,
        "kind": "groove",
        "tier": "played",
        "source": SOURCE,
        "source_file": source_file,
        "licence": LICENCE,
        "meter": [4, 4],
        "bars": 4,
        "source_bpm": round(float(bpm), 2),
        "swing_ratio": common.swing_ratio(window),
        "energy": common.raw_energy(window, role, 4),
        "complexity": common.raw_complexity(events),
        "holdout": holdout,
        "chords": chords,
        "chords_source": "label",
        "events": events,
        "cc64": [],
    }


def style_of(stem):
    """'00_BN1-129-Eb' -> 'BN'; the style is the leading letters of the 2nd field."""
    parts = stem.split("_")
    if len(parts) < 2:
        return None
    letters = []
    for ch in parts[1]:
        if ch.isalpha():
            letters.append(ch)
        else:
            break
    return "".join(letters)


def main(argv=None):
    parser = argparse.ArgumentParser(description="Ingest GuitarSet comp takes.")
    parser.add_argument("--limit", type=int, default=0)
    args = parser.parse_args(argv)

    files = sorted(name for name in os.listdir(GUITARSET_ROOT) if name.endswith("_comp.jams"))
    stats = {"files_read": 0, "skipped_grid": 0, "skipped_json": 0, "skipped_style": 0,
             "holdout_files": 0, "candidates": 0, "holdout": 0, "per_bucket": {}}
    used = 0

    out_candidates = os.path.join(OUT_ROOT, "candidates", SOURCE)

    for name in files:
        if args.limit and used >= args.limit:
            break
        stem = name[:-len("_comp.jams")]
        genre = STYLE_GENRE.get(style_of(stem))
        if genre is None:
            stats["skipped_style"] += 1
            continue
        source_file = name
        holdout = common.is_holdout(source_file)
        already = common.existing_source_files(os.path.join(out_candidates, "%s_guitar.jsonl" % genre))
        if source_file in already:
            continue
        try:
            take = JamsTake(os.path.join(GUITARSET_ROOT, name))
        except (ValueError, KeyError, OSError) as exc:
            stats["skipped_json"] += 1
            print("skip   %s (%s)" % (name, exc))
            continue
        if len(take.beat_times) < 4:
            stats["skipped_grid"] += 1
            continue

        guitar = take.notes(range(6))
        thumb = take.notes(THUMB_STRINGS)
        if not guitar:
            continue
        hits = 0
        for note in guitar:
            _gb, off = common.grid_snap(note.beat)
            hits += abs(off) <= 1.0 / 12.0 + 1e-9
        if hits / len(guitar) < 0.60:
            stats["skipped_grid"] += 1
            continue

        stats["files_read"] += 1
        if holdout:
            stats["holdout_files"] += 1

        total_bars = int(max(n.beat for n in guitar) // common.BEATS_PER_BAR)
        written = 0
        for start_bar in range(0, max(1, total_bars - 3), 4):
            roles = [("guitar", guitar)]
            if genre == "bossa":
                roles.append(("bass", thumb))
            for role, pool in roles:
                window = common.slice_window(pool, start_bar, 4)
                if not common.window_is_usable(window, 4):
                    continue
                chords = take.chords_in_window(start_bar * common.BEATS_PER_BAR, 4)
                phrase = build_phrase(role, genre, take, source_file, start_bar,
                                      window, chords, take.tempo, holdout)
                path = os.path.join(out_candidates, "%s_%s.jsonl" % (genre, role))
                common.append_jsonl(path, [phrase])
                written += 1
                key = "%s/%s" % (genre, role)
                stats["per_bucket"][key] = stats["per_bucket"].get(key, 0) + 1
        if written == 0:
            continue
        if holdout:
            stats["holdout"] += written
        else:
            stats["candidates"] += written
        used += 1

    print("guitarset:", stats)
    common.write_stats(OUT_ROOT, SOURCE, stats)
    return 0


if __name__ == "__main__":
    sys.exit(main())
