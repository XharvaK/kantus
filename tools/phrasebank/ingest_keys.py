"""Keys phrases from POP909, PiJAMA and GigaMIDI.

    POP909   pop    the PIANO track, chord labels from chord_midi.txt
    PiJAMA    jazz   both MIDI dumps (hawthorne, kong), estimated chords
    GigaMIDI rock / funk_soul / bossa
             piano, electric piano, clavinet and organ programs (0-7, 16-20),
             expressive files only; chords estimated

POP909's beat_midi.txt is not used: the tempo is read from the MIDI's own
tempo map, which carries the same performance timing.

    py -3 tools/phrasebank/ingest_keys.py [--limit N] [--source NAME]
"""

from __future__ import annotations

import argparse
import glob
import hashlib
import json
import os
import sys

import common

DATASETS = r"C:\Users\Xharv\Documents\Kantus\Datasets"
POP909 = os.path.join(DATASETS, "POP909-Dataset", "POP909-Dataset-master", "POP909")
PIJAMA = os.path.join(DATASETS, "PiJAMA")
GIGAMIDI_SELECTED = os.path.join(DATASETS, "GigaMIDI", "selected")
GIGAMIDI_SELECTION = os.path.join(DATASETS, "GigaMIDI", "selection.json")
OUT_ROOT = r"C:\Users\Xharv\Documents\Kantus\Phrasebank"

KEYS_PROGRAMS = set(range(0, 8)) | set(range(16, 21))

# PiJAMA is 5,554 full-length performances (~170 bars each); POP909 songs are
# 3-5 minutes.  Cutting every 4-bar window would write gigabytes of candidates
# for cells that keep 32 phrases, so each file contributes a bounded, evenly
# spread number of phrases.  PiJAMA files are picked by sha1 of the file name,
# the same rule the holdout uses.
PIJAMA_FILE_CAP = 300
PIJAMA_PHRASES_PER_FILE = 20
POP909_PHRASES_PER_FILE = 12
GIGAMIDI_FILES_PER_GENRE = 300

LICENCES = {
    "pop909": "MIT",
    "pijama": "CC BY 4.0",
    "gigamidi": "CC BY-NC 4.0",
}

POP909_CHORD_QUALITY = {
    "maj": "maj", "min": "min", "m": "min", "7": "7", "maj7": "maj7",
    "m7": "m7", "m7b5": "m7b5", "dim": "dim", "aug": "aug", "sus": "sus",
    "sus4": "sus", "sus2": "sus",
}


def log(message):
    print(message, flush=True)


def parse_pop909_chord(text):
    """'B:maj' -> (11, 'maj'); 'N' is no-chord and returns None."""
    text = (text or "").strip()
    if not text or text == "N" or ":" not in text:
        return None
    root_text, quality_text = text.split(":", 1)
    if root_text not in common_pitch_classes():
        return None
    quality = POP909_CHORD_QUALITY.get(quality_text)
    if quality is None:
        return None
    return common_pitch_classes()[root_text], quality


def common_pitch_classes():
    return {"C": 0, "C#": 1, "Db": 1, "D": 2, "D#": 3, "Eb": 3, "E": 4, "F": 5,
            "F#": 6, "Gb": 6, "G": 7, "G#": 8, "Ab": 8, "A": 9, "A#": 10,
            "Bb": 10, "B": 11}


def read_chord_labels(path, beat_to_bar):
    """chord_midi.txt: start_sec end_sec label, seconds from file start."""
    spans = []
    if not os.path.exists(path):
        return spans
    with open(path, encoding="utf-8") as handle:
        for line in handle:
            parts = line.split()
            if len(parts) < 3:
                continue
            try:
                start = float(parts[0])
            except ValueError:
                continue
            parsed = parse_pop909_chord(parts[-1])
            if parsed is None:
                continue
            spans.append((start, parsed[0], parsed[1]))
    return spans


def build_phrase(source, genre, source_file, start_bar, window, bpm, chords,
                 chords_source, midi_split, holdout, cc64):
    """One 4-bar keys phrase; hand comes from the MIDI track split when present."""
    pitch_median = common.median_pitch(window)
    ordered = sorted(window, key=lambda n: (n.beat, n.midi))
    groups = common.group_numbers([n.sec for n in ordered])
    pairs = []
    for note, group in zip(ordered, groups):
        event = common.note_event(note, bpm)
        split = midi_split.get(note.channel, "split")
        if split == "split":
            event["hand"] = common.hand_of(note.midi, pitch_median)
        else:
            event["hand"] = split
        event["group"] = group
        pairs.append((note, event))
    events = [event for _note, event in pairs]
    common.clamp_events_to_window(events, 4)
    common.sort_events(events)

    phrase = {
        "id": common.phrase_id(source, genre, "keys", source_file, start_bar),
        "role": "keys",
        "genre": genre,
        "kind": "groove",
        "tier": "played",
        "source": source,
        "source_file": source_file,
        "licence": LICENCES[source],
        "meter": [4, 4],
        "bars": 4,
        "source_bpm": round(float(bpm), 2),
        "swing_ratio": common.swing_ratio(window),
        "energy": common.raw_energy(window, "keys", 4),
        "complexity": common.raw_complexity(events),
        "holdout": holdout,
        "chords": chords,
        "chords_source": chords_source,
        "events": events,
        "cc64": cc64,
    }
    return phrase


def track_split(midi):
    """channel -> 'LH'/'RH'/'split', from explicit left/right track names.

    A single piano track is not a hand split, so it maps to 'split' and the
    per-phrase median-pitch rule decides each note's hand.
    """
    split = {}
    for track in midi.tracks:
        name = (track.name or "").lower()
        if not track.notes:
            continue
        if "lh" in name or "left hand" in name or name.strip() == "left":
            hand = "LH"
        elif "rh" in name or "right hand" in name or name.strip() == "right":
            hand = "RH"
        else:
            hand = "split"
        for channel in set(n.channel for n in track.notes):
            split.setdefault(channel, hand)
    return split


def windows_for(notes, bars=4, hop=4):
    total = int(max((n.beat for n in notes), default=0) // common.BEATS_PER_BAR)
    return list(range(0, max(1, total - bars + 1), hop))


def spread(items, cap):
    """At most `cap` items, evenly spread through the list (first and last kept)."""
    if cap <= 0 or len(items) <= cap:
        return list(items)
    if cap == 1:
        return [items[0]]
    step = (len(items) - 1) / (cap - 1)
    indices = sorted({int(round(i * step)) for i in range(cap)})
    return [items[i] for i in indices]


def rows_seen(source, genre):
    return common.existing_source_files(
        os.path.join(OUT_ROOT, "candidates", source, "%s_keys.jsonl" % genre))


# --------------------------------------------------------------------------
# POP909
# --------------------------------------------------------------------------


def ingest_pop909(limit=0):
    stats = {"files_read": 0, "skipped_grid": 0, "skipped_short": 0, "skipped_meter": 0,
             "holdout_files": 0, "candidates": 0, "holdout": 0}
    buffer = common.JsonlBuffer()
    used = 0
    for folder in sorted(os.listdir(POP909)):
        if limit and used >= limit:
            break
        song_dir = os.path.join(POP909, folder)
        midi_path = os.path.join(song_dir, "%s.mid" % folder)
        if not os.path.exists(midi_path):
            continue
        source_file = "%s/%s.mid" % (folder, folder)
        if source_file in rows_seen("pop909", "pop"):
            continue
        try:
            midi = common.load_midi(midi_path)
        except Exception:
            stats["skipped_short"] += 1
            continue
        # the accompaniment is the PIANO track; fall back to the densest track
        piano = [t for t in midi.tracks if (t.name or "").upper() == "PIANO" and t.notes]
        if not piano:
            piano = [t for t in midi.tracks if t.notes]
            if not piano:
                stats["skipped_short"] += 1
                continue
            piano = [max(piano, key=lambda t: len(t.notes))]
        notes = []
        for track in piano:
            notes.extend(track.notes)
        notes.sort(key=lambda n: (n.beat, n.midi))
        if not notes:
            continue
        # grid check on the played onsets in the file's own beat grid
        hits = 0
        for note in notes:
            _gb, off = common.grid_snap(note.beat)
            hits += abs(off) <= 1.0 / 12.0 + 1e-9
        if hits / len(notes) < 0.60:
            stats["skipped_grid"] += 1
            continue
        stats["files_read"] += 1
        holdout = common.is_holdout(source_file)
        if holdout:
            stats["holdout_files"] += 1

        chords = read_chord_labels(os.path.join(song_dir, "chord_midi.txt"), None)
        cc64_by_channel = {}
        for track in piano:
            cc64 = [(beat, value) for beat, value in track.cc64]
            for channel in set(n.channel for n in track.notes):
                cc64_by_channel[channel] = cc64
        split = track_split(midi)
        # the track split applies to channels present in the file, not in the
        # accompaniment alone: normalise to the accompaniment's channels
        accompaniment_channels = set(n.channel for n in notes)
        split = {channel: split.get(channel, "RH") for channel in accompaniment_channels}
        written = 0
        for start_bar in spread(windows_for(notes, 4, 4), POP909_PHRASES_PER_FILE):
            window = common.slice_window(notes, start_bar, 4)
            if not common.window_is_usable(window, 4):
                continue
            window_start_beat = start_bar * common.BEATS_PER_BAR
            bpm = midi.bpm_at_beat(window_start_beat)
            window_secs = [n.sec for n in window]
            local = []
            carry = None
            for start_sec, root, quality in chords:
                beat = midi.beat_at_sec(start_sec)
                if beat <= window_start_beat:
                    carry = (root, quality)
                elif beat < window_start_beat + 16:
                    local.append({"beat": round(beat - window_start_beat, 3),
                                  "root_pc": root, "quality": quality})
            local.sort(key=lambda c: c["beat"])
            if carry is not None and (not local or local[0]["beat"] > 0.0):
                local.insert(0, {"beat": 0.0, "root_pc": carry[0], "quality": carry[1]})
            if not local:
                local = common.estimate_chords_pc(window, 4)
                source_label = "estimated"
            else:
                source_label = "label"
            cc64 = []
            for channel, rows in cc64_by_channel.items():
                cc64.extend(rows)
            phrase = build_phrase("pop909", "pop", source_file, start_bar, window, bpm,
                                  local, source_label, split, holdout,
                                  common.snap_cc64(cc64, start_bar, 4))
            buffer.add(os.path.join(OUT_ROOT, "candidates", "pop909", "pop_keys.jsonl"), phrase)
            written += 1
        if written:
            buffer.flush()
        if holdout:
            stats["holdout"] += written
        else:
            stats["candidates"] += written
        used += 1
    return stats


# --------------------------------------------------------------------------
# PiJAMA
# --------------------------------------------------------------------------


def ingest_pijama(limit=0):
    stats = {"files_read": 0, "skipped_grid": 0, "skipped_short": 0, "skipped_meter": 0,
             "holdout_files": 0, "candidates": 0, "holdout": 0}
    buffer = common.JsonlBuffer()
    used = 0
    files = sorted(glob.glob(os.path.join(PIJAMA, "**", "*.midi"), recursive=True) +
                   glob.glob(os.path.join(PIJAMA, "**", "*.mid"), recursive=True))
    # deterministic 300-file subset: sort by sha1 of the file name (relative to
    # PiJAMA) and take the first 300
    def digest(path):
        rel = os.path.relpath(path, PIJAMA).replace("\\", "/")
        return hashlib.sha1(rel.encode("utf-8")).hexdigest()

    files = sorted(files, key=digest)[:PIJAMA_FILE_CAP]
    files.sort()
    for path in files:
        if limit and used >= limit:
            break
        source_file = os.path.relpath(path, PIJAMA).replace("\\", "/")
        if source_file in rows_seen("pijama", "jazz"):
            continue
        try:
            midi = common.load_midi(path)
        except Exception:
            stats["skipped_short"] += 1
            continue
        notes = []
        for track in midi.tracks:
            notes.extend(track.notes)
        notes.sort(key=lambda n: (n.beat, n.midi))
        if len(notes) < 16:
            stats["skipped_short"] += 1
            continue
        hits = 0
        for note in notes:
            _gb, off = common.grid_snap(note.beat)
            hits += abs(off) <= 1.0 / 12.0 + 1e-9
        if hits / len(notes) < 0.60:
            stats["skipped_grid"] += 1
            continue
        if not is_4_4(path):
            stats["skipped_meter"] += 1
            continue
        stats["files_read"] += 1
        holdout = common.is_holdout(source_file)
        if holdout:
            stats["holdout_files"] += 1
        split = track_split(midi)
        cc64 = []
        for track in midi.tracks:
            cc64.extend(track.cc64)
        written = 0
        for start_bar in spread(windows_for(notes, 4, 4), PIJAMA_PHRASES_PER_FILE):
            window = common.slice_window(notes, start_bar, 4)
            if not common.window_is_usable(window, 4):
                continue
            bpm = midi.bpm_at_beat(start_bar * common.BEATS_PER_BAR)
            chords = common.estimate_chords_pc(window, 4)
            phrase = build_phrase("pijama", "jazz", source_file, start_bar, window, bpm,
                                  chords, "estimated", split, holdout,
                                  common.snap_cc64(cc64, start_bar, 4))
            buffer.add(os.path.join(OUT_ROOT, "candidates", "pijama", "jazz_keys.jsonl"), phrase)
            written += 1
        if written:
            buffer.flush()
        if holdout:
            stats["holdout"] += written
        else:
            stats["candidates"] += written
        used += 1
    return stats


# --------------------------------------------------------------------------
# GigaMIDI keys
# --------------------------------------------------------------------------


def ingest_gigamidi(limit=0):
    stats = {"files_read": 0, "skipped_grid": 0, "skipped_short": 0, "skipped_meter": 0,
             "holdout_files": 0, "candidates": 0, "holdout": 0}
    if not os.path.exists(GIGAMIDI_SELECTION):
        log("gigamidi: selection.json missing, run fetch.py first")
        return stats
    with open(GIGAMIDI_SELECTION, encoding="utf-8") as handle:
        selection = json.load(handle)
    entries = [e for e in selection["files"] if e["role"] == "keys"]
    buffer = common.JsonlBuffer()
    used = 0
    per_genre = {}
    for entry in entries:
        if limit and used >= limit:
            break
        if per_genre.get(entry["genre"], 0) >= GIGAMIDI_FILES_PER_GENRE:
            continue
        member = entry["member"]
        path = os.path.join(GIGAMIDI_SELECTED, member.replace("/", os.sep))
        if not os.path.exists(path):
            continue
        genre = entry["genre"]
        if member in rows_seen("gigamidi", genre):
            continue
        try:
            midi = common.load_midi(path)
        except Exception:
            stats["skipped_short"] += 1
            continue
        programs = [int(p) for p in entry.get("programs") or []]
        tracks = []
        for track in midi.tracks:
            program = track.program()
            if track.notes and program is not None and program in KEYS_PROGRAMS:
                if not programs or program in programs:
                    tracks.append(track)
        if not tracks:
            # single-track files: the metadata's expressive program list is
            # the only hint, so take the track with the most notes
            pitched = [t for t in midi.tracks if t.notes]
            if not pitched:
                stats["skipped_short"] += 1
                continue
            tracks = [max(pitched, key=lambda t: len(t.notes))]
        notes = []
        for track in tracks:
            notes.extend(track.notes)
        notes.sort(key=lambda n: (n.beat, n.midi))
        if len(notes) < 16:
            stats["skipped_short"] += 1
            continue
        if not is_4_4(path):
            stats["skipped_meter"] += 1
            continue
        hits = 0
        for note in notes:
            _gb, off = common.grid_snap(note.beat)
            hits += abs(off) <= 1.0 / 12.0 + 1e-9
        if hits / len(notes) < 0.60:
            stats["skipped_grid"] += 1
            continue
        stats["files_read"] += 1
        per_genre[genre] = per_genre.get(genre, 0) + 1
        holdout = common.is_holdout(member)
        if holdout:
            stats["holdout_files"] += 1
        split = {}
        for track in tracks:
            for channel in set(n.channel for n in track.notes):
                split[channel] = "split"
        cc64 = []
        for track in tracks:
            cc64.extend(track.cc64)
        written = 0
        for start_bar in windows_for(notes, 4, 4):
            window = common.slice_window(notes, start_bar, 4)
            if not common.window_is_usable(window, 4):
                continue
            bpm = midi.bpm_at_beat(start_bar * common.BEATS_PER_BAR)
            chords = common.estimate_chords_pc(window, 4)
            phrase = build_phrase("gigamidi", genre, member, start_bar, window, bpm,
                                  chords, "estimated", split, holdout,
                                  common.snap_cc64(cc64, start_bar, 4))
            buffer.add(os.path.join(OUT_ROOT, "candidates", "gigamidi",
                                    "%s_keys.jsonl" % genre), phrase)
            written += 1
        if written:
            buffer.flush()
        if holdout:
            stats["holdout"] += written
        else:
            stats["candidates"] += written
        used += 1
    return stats


def is_4_4(path):
    import mido

    midi = mido.MidiFile(path)
    for track in midi.tracks:
        for msg in track:
            if msg.type == "time_signature":
                return msg.numerator == 4 and msg.denominator == 4
    return True


def main(argv=None):
    parser = argparse.ArgumentParser(description="Ingest keys phrases.")
    parser.add_argument("--limit", type=int, default=0)
    parser.add_argument("--source", default="", help="pop909|pijama|gigamidi")
    args = parser.parse_args(argv)

    report = {}
    if not args.source or args.source == "pop909":
        report["pop909"] = ingest_pop909(args.limit)
    if not args.source or args.source == "pijama":
        report["pijama"] = ingest_pijama(args.limit)
    if not args.source or args.source == "gigamidi":
        report["gigamidi"] = ingest_gigamidi(args.limit)
    for name, stats in report.items():
        log("%s: %s" % (name, stats))
        common.write_stats(OUT_ROOT, name, stats)
    return 0


if __name__ == "__main__":
    sys.exit(main())
