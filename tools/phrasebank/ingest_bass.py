"""Bass phrases from Lucerne, FiloBass and GigaMIDI.

Sources and tiers:
    lucerne    pop, rock, funk_soul (funk/RnB), jazz      timing
    filobass   jazz (score grid + played timing)          played
    gigamidi   bossa (bass programs 32-39, expressive)     played
    guitarset  bossa thumb bass (strings 0/1)              played  [in ingest_guitarset.py]

Gilmore and Brown stay in the code (`--source gilmore|brown`) but are not run
by default: their MIDI is audio-aligned at a nominal tempo, so it has no beat
grid.  PiJAMA's keys ingestion is off for the same reason.

Lucerne is the only timing-tier source.  Its MIDI is aligned to audio, so the
ticks are audio positions rather than a musical grid; the corpus' own
events.csv carries a `position` column on the beat grid and an `accent`
column per note, and both are used here.  FiloBass's aligned MIDI is also
audio timing, so its notes are regridded onto the score MIDI's beat grid.
Chord labels are not provided by Lucerne or FiloBass, so their chords are
estimated; the GigaMIDI files have no chord labels either.

    py -3 tools/phrasebank/ingest_bass.py [--limit N] [--source NAME]
"""

from __future__ import annotations

import argparse
import bisect
import csv
import glob
import os
import sys

import common
import paths

DATASETS = paths.DATASETS
LUCERNE = os.path.join(paths.CORPORA, "lucerne")
LUCERNE_MIDI = os.path.join(LUCERNE, "midi")
LUCERNE_EVENTS = os.path.join(LUCERNE, "events.csv")
LUCERNE_STIMULI = os.path.join(LUCERNE, "stimuli.csv")
FILOBASS = os.path.join(paths.CORPORA, "filobass", "x", "FiloBass ISMIR Publication")
FILOBASS_MIDI = os.path.join(FILOBASS, "midi_fully_aligned")
GILMORE = os.path.join(DATASETS, "SteveGilmoreAlignedBasslines")
BROWN = os.path.join(DATASETS, "RayBrownAlignedBasslines")
GIGAMIDI_SELECTED = os.path.join(DATASETS, "GigaMIDI", "selected")
GIGAMIDI_SELECTION = os.path.join(DATASETS, "GigaMIDI", "selection.json")
OUT_ROOT = paths.PHRASEBANK

BASS_PROGRAMS = set(range(32, 40))

LICENCES = {
    "lucerne": "not stated",
    "filobass": "not stated",
    "gilmore": "not stated",
    "brown": "not stated",
    "gigamidi": "CC BY-NC 4.0",
}

# Lucerne style -> bank genre (the corpus' own Style column from stimuli.csv)
LUCERNE_STYLE_MAP = {
    "Pop": "pop",
    "Rock": "rock",
    "Funk": "funk_soul",
    "RnB": "funk_soul",
    "Soul": "funk_soul",
    "Jazz": "jazz",
}


def log(message):
    print(message, flush=True)


def loaded_midi_notes(path):
    midi = common.load_midi(path)
    notes = []
    for track in midi.tracks:
        notes.extend(track.notes)
    notes.sort(key=lambda n: (n.beat, n.midi))
    return midi, notes


def build_phrase(source, genre, tier, source_file, start_bar, notes, midi, bars=4,
                 chords=None, chords_source="estimated", accents=None, bpm=None):
    bpm = bpm if bpm else midi.bpm_at_beat(start_bar * common.BEATS_PER_BAR)
    ordered = sorted(notes, key=lambda n: (n.beat, n.midi))
    events = common.make_events(ordered, bpm, bars)
    if accents:
        pairs = {}
        for note in ordered:
            accent = accents.get((round(note.beat, 4), note.midi))
            if accent is not None:
                grid_beat, _off = common.grid_snap(note.beat)
                pairs[(grid_beat, note.midi)] = accent
        for event in events:
            accent = pairs.get((event["grid_beat"], event["midi"]))
            if accent is not None:
                event["accent"] = accent
    if chords is None:
        chords = common.estimate_chords_bass(notes, bars)
    common.tag_bass_events(events, chords)
    phrase = {
        "id": common.phrase_id(source, genre, "bass", source_file, start_bar),
        "role": "bass",
        "genre": genre,
        "kind": "groove",
        "tier": tier,
        "source": source,
        "source_file": source_file,
        "licence": LICENCES[source],
        "meter": [4, 4],
        "bars": bars,
        "source_bpm": round(float(bpm), 2),
        "swing_ratio": common.swing_ratio(notes),
        "energy": common.raw_energy(notes, "bass", bars),
        "complexity": common.raw_complexity(events),
        "holdout": common.is_holdout(source_file),
        "chords": chords,
        "chords_source": chords_source,
        "events": events,
        "cc64": [],
    }
    return phrase


def write(phrase, source):
    path = os.path.join(OUT_ROOT, "candidates", source, "%s_bass.jsonl" % phrase["genre"])
    common.append_jsonl(path, [phrase])
    return path


def notes_in_window(notes, start_bar, bars):
    return common.slice_window(notes, start_bar, bars)


def windows_for(notes, bars, hop):
    total = int(max((n.beat for n in notes), default=0) // common.BEATS_PER_BAR)
    return list(range(0, max(1, total - bars + 1), hop))


# --------------------------------------------------------------------------
# Lucerne
# --------------------------------------------------------------------------


def read_lucerne_events():
    """events.csv grouped by siglum, split into pitched and drum rows."""
    pitched = {}
    drums = {}
    csv.field_size_limit(1 << 30)
    with open(LUCERNE_EVENTS, encoding="utf-8-sig", newline="") as handle:
        for row in csv.DictReader(handle):
            siglum = row["siglum"]
            name = (row["name"] or "").strip()
            if name and name[0] in "ABCDEFG" and len(name) > 1:
                pitched.setdefault(siglum, []).append(row)
            else:
                drums.setdefault(siglum, []).append(row)
    return pitched, drums


def accent_value(raw):
    """Lucerne accent codes are 1-4 plus two-digit 'note+accent' forms (21..24)."""
    text = (raw or "").strip()
    if not text:
        return None
    digits = "".join(ch for ch in text if ch.isdigit())
    if not digits:
        return None
    value = int(digits[-1])
    return value if 1 <= value <= 4 else None


NOTE_SEMITONES = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


def name_to_midi(name):
    """'E2' -> 40, 'G#3' -> 56; None when the name is not a pitch."""
    if not name:
        return None
    letter = name[0].upper()
    if letter not in NOTE_SEMITONES:
        return None
    rest = name[1:]
    accidental = 0
    if rest[:1] in ("#", "b"):
        accidental = 1 if rest[0] == "#" else -1
        rest = rest[1:]
    if not rest or not rest.lstrip("-").isdigit():
        return None
    octave = int(rest)
    return 12 * (octave + 1) + NOTE_SEMITONES[letter] + accidental


def ingest_lucerne(limit=0):
    stimuli = {}
    buffer = common.JsonlBuffer()
    csv.field_size_limit(1 << 30)
    with open(LUCERNE_STIMULI, encoding="utf-8-sig", newline="") as handle:
        for row in csv.DictReader(handle):
            stimuli[(row.get("Stimulus") or "").strip()] = row

    pitched, _drums = read_lucerne_events()
    stats = {"files_read": 0, "skipped_grid": 0, "skipped_style": 0, "skipped_notime": 0,
             "holdout_files": 0, "candidates": 0, "holdout": 0}
    used = 0

    for path in sorted(glob.glob(os.path.join(LUCERNE_MIDI, "*.mid"))):
        if limit and used >= limit:
            break
        siglum = os.path.splitext(os.path.basename(path))[0]
        stimulus = stimuli.get(siglum)
        if stimulus is None:
            stats["skipped_style"] += 1
            continue
        genre = LUCERNE_STYLE_MAP.get((stimulus.get("Style") or "").strip())
        if genre is None:
            stats["skipped_style"] += 1
            continue
        rows = pitched.get(siglum, [])
        if not rows:
            stats["skipped_notime"] += 1
            continue
        source_file = os.path.basename(path)
        if source_file in common.existing_source_files(
                os.path.join(OUT_ROOT, "candidates", "lucerne", "%s_bass.jsonl" % genre)):
            continue

        # the corpus grid: position is in quarter beats from the take start
        midi_file = common.load_midi(path)
        midi_velocities = {}
        for track in midi_file.tracks:
            for note in track.notes:
                midi_velocities[(round(note.sec, 3), note.midi)] = note.vel
        notes = []
        accents = {}
        for row in rows:
            try:
                position = float(row["position"])
                time_sec = float(row["time"])
            except (TypeError, ValueError):
                continue
            midi_note = name_to_midi(row["name"])
            if midi_note is None:
                continue
            try:
                duration = float(row["duration"])
            except (TypeError, ValueError):
                duration = 50.0
            duration_beats = max(0.05, duration / 100.0)
            velocity = midi_velocities.get((round(time_sec, 3), midi_note), 100)
            notes.append(common.Note(time_sec, duration_beats, position,
                                     duration_beats, midi_note, velocity, 0))
            accents[(round(position, 4), midi_note)] = accent_value(row.get("accent"))
        notes.sort(key=lambda n: (n.beat, n.midi))
        if len(notes) < 8:
            stats["skipped_notime"] += 1
            continue
        # grid check on the corpus' own grid
        hits = 0
        for note in notes:
            _gb, off = common.grid_snap(note.beat)
            hits += abs(off) <= 1.0 / 12.0 + 1e-9
        if hits / len(notes) < 0.60:
            stats["skipped_grid"] += 1
            continue

        bpm = None
        try:
            bpm = float(stimulus.get("Tempo") or 0) or None
        except ValueError:
            bpm = None
        if bpm is None:
            stats["skipped_notime"] += 1
            continue

        stats["files_read"] += 1
        holdout = common.is_holdout(source_file)
        if holdout:
            stats["holdout_files"] += 1
        written = 0
        for start_bar in windows_for(notes, 4, 4):
            window = notes_in_window(notes, start_bar, 4)
            if not common.window_is_usable(window, 4):
                continue
            phrase = build_phrase("lucerne", genre, "timing", source_file, start_bar,
                                  window, None, bars=4, bpm=bpm, accents=accents)
            buffer.add(os.path.join(OUT_ROOT, "candidates", "lucerne",
                                    "%s_bass.jsonl" % genre), phrase)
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
# FiloBass / Gilmore / Brown
# --------------------------------------------------------------------------


def ingest_midi_folder(source, folder, genre, limit=0):
    stats = {"files_read": 0, "skipped_grid": 0, "skipped_short": 0,
             "holdout_files": 0, "candidates": 0, "holdout": 0}
    buffer = common.JsonlBuffer()
    used = 0
    files = sorted(glob.glob(os.path.join(folder, "*.mid")))
    for path in files:
        if limit and used >= limit:
            break
        source_file = os.path.basename(path)
        if source_file in common.existing_source_files(
                os.path.join(OUT_ROOT, "candidates", source, "%s_bass.jsonl" % genre)):
            continue
        try:
            midi, notes = loaded_midi_notes(path)
        except Exception as exc:
            stats["skipped_short"] += 1
            log("skip   %s (%s)" % (source_file, exc))
            continue
        if len(notes) < 8:
            stats["skipped_short"] += 1
            continue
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
        written = 0
        for start_bar in windows_for(notes, 4, 4):
            window = notes_in_window(notes, start_bar, 4)
            if not common.window_is_usable(window, 4):
                continue
            phrase = build_phrase(source, genre, "played", source_file, start_bar, window, midi)
            buffer.add(os.path.join(OUT_ROOT, "candidates", source, "%s_bass.jsonl" % genre), phrase)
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
# FiloBass on its score grid
# --------------------------------------------------------------------------
#
# FiloBass's aligned MIDI holds the played seconds at a nominal 120 bpm, so its
# ticks are not beats. The score MIDI holds the same notes, in the same order, on
# the score's grid. A note's played beat is its score beat plus its residual
# against a tempo fitted locally through the on-beat notes around it.

FILOBASS_SCORE = os.path.join(FILOBASS, "midi_from_score")
FIT_HALF_WIDTH = 8.0  # beats either side of the note


def _notes_by(path, key):
    midi = common.load_midi(path)
    notes = []
    for track in midi.tracks:
        notes.extend(track.notes)
    notes.sort(key=key)
    return notes


def _local_fit(anchor_beats, anchor_secs, centre, half_width):
    """Least-squares seconds = intercept + slope * beat over the anchors near centre."""
    lo = bisect.bisect_left(anchor_beats, centre - half_width)
    hi = bisect.bisect_right(anchor_beats, centre + half_width)
    if hi - lo < 4:
        return None
    beats = anchor_beats[lo:hi]
    secs = anchor_secs[lo:hi]
    mean_b = sum(beats) / len(beats)
    mean_s = sum(secs) / len(secs)
    var = sum((b - mean_b) ** 2 for b in beats)
    if var <= 0:
        return None
    slope = sum((b - mean_b) * (s - mean_s) for b, s in zip(beats, secs)) / var
    if slope <= 0:
        return None
    return mean_s - slope * mean_b, slope


def regrid_filobass(score_notes, aligned_notes):
    """Pairs score and aligned notes by index; returns notes whose beat is the played
    position on the score's grid, or None when the two files do not pair up."""
    if not score_notes or len(score_notes) != len(aligned_notes):
        return None
    same = sum(1 for s, a in zip(score_notes, aligned_notes) if s.midi == a.midi)
    if same < 0.9 * len(score_notes):
        return None
    anchors = sorted((s.beat, a.sec) for s, a in zip(score_notes, aligned_notes)
                     if abs(s.beat - round(s.beat)) < 1e-6)
    anchor_beats = [b for b, _ in anchors]
    anchor_secs = [t for _, t in anchors]
    out = []
    for s, a in zip(score_notes, aligned_notes):
        fit = (_local_fit(anchor_beats, anchor_secs, s.beat, FIT_HALF_WIDTH)
               or _local_fit(anchor_beats, anchor_secs, s.beat, 2 * FIT_HALF_WIDTH))
        if fit is None:
            continue
        intercept, slope = fit
        played = s.beat + (a.sec - (intercept + slope * s.beat)) / slope
        out.append(common.Note(a.sec, a.dur_sec, played, a.dur_sec / slope, a.midi, a.vel, 0))
    out.sort(key=lambda n: (n.beat, n.midi))
    return out, anchor_beats, anchor_secs


def ingest_filobass(limit=0):
    stats = {"files_read": 0, "skipped_pairing": 0, "skipped_short": 0,
             "holdout_files": 0, "candidates": 0, "holdout": 0}
    out_path = os.path.join(OUT_ROOT, "candidates", "filobass", "jazz_bass.jsonl")
    buffer = common.JsonlBuffer()
    used = 0
    for score_path in sorted(glob.glob(os.path.join(FILOBASS_SCORE, "*.mid"))):
        if limit and used >= limit:
            break
        source_file = os.path.basename(score_path)
        aligned_path = os.path.join(FILOBASS_MIDI, source_file)
        if not os.path.exists(aligned_path):
            stats["skipped_pairing"] += 1
            continue
        if source_file in common.existing_source_files(out_path):
            continue
        result = regrid_filobass(_notes_by(score_path, lambda n: (n.beat, n.midi)),
                                 _notes_by(aligned_path, lambda n: (n.sec, n.midi)))
        if result is None:
            stats["skipped_pairing"] += 1
            log("skip   %s (score and aligned notes do not pair)" % source_file)
            continue
        notes, anchor_beats, anchor_secs = result
        if len(notes) < 8:
            stats["skipped_short"] += 1
            continue
        stats["files_read"] += 1
        holdout = common.is_holdout(source_file)
        if holdout:
            stats["holdout_files"] += 1
        written = 0
        for start_bar in windows_for(notes, 4, 4):
            window = notes_in_window(notes, start_bar, 4)
            if not common.window_is_usable(window, 4):
                continue
            centre = (start_bar + 2) * common.BEATS_PER_BAR
            fit = _local_fit(anchor_beats, anchor_secs, centre, 2 * FIT_HALF_WIDTH)
            if fit is None:
                continue
            phrase = build_phrase("filobass", "jazz", "played", source_file, start_bar, window,
                                  None, bpm=60.0 / fit[1])
            buffer.add(out_path, phrase)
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
# GigaMIDI bossa bass
# --------------------------------------------------------------------------


def ingest_gigamidi(limit=0):
    import json

    stats = {"files_read": 0, "skipped_grid": 0, "skipped_short": 0, "skipped_meter": 0,
             "holdout_files": 0, "candidates": 0, "holdout": 0}
    if not os.path.exists(GIGAMIDI_SELECTION):
        log("gigamidi: selection.json missing, run fetch.py first")
        return stats
    with open(GIGAMIDI_SELECTION, encoding="utf-8") as handle:
        selection = json.load(handle)
    entries = [e for e in selection["files"] if e["role"] == "bass" and e["genre"] == "bossa"]
    buffer = common.JsonlBuffer()
    used = 0
    for entry in entries:
        if limit and used >= limit:
            break
        member = entry["member"]
        path = os.path.join(GIGAMIDI_SELECTED, member.replace("/", os.sep))
        if not os.path.exists(path):
            continue
        source_file = member
        if source_file in common.existing_source_files(
                os.path.join(OUT_ROOT, "candidates", "gigamidi", "bossa_bass.jsonl")):
            continue
        try:
            midi = common.load_midi(path)
        except Exception:
            stats["skipped_short"] += 1
            continue
        tracks = []
        for track in midi.tracks:
            program = track.program()
            if program is not None and program in BASS_PROGRAMS and track.notes:
                tracks.append(track)
        if not tracks:
            # single-track files often omit program changes; fall back to the
            # lowest-sounding pitched track in the file
            pitched = [t for t in midi.tracks if t.notes]
            if not pitched:
                stats["skipped_short"] += 1
                continue
            tracks = [min(pitched, key=lambda t: statistics_median(t.notes))]
        notes = []
        for track in tracks:
            notes.extend(track.notes)
        notes.sort(key=lambda n: (n.beat, n.midi))
        if len(notes) < 8:
            stats["skipped_short"] += 1
            continue
        if not midi_is_4_4(path):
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
        holdout = common.is_holdout(source_file)
        if holdout:
            stats["holdout_files"] += 1
        written = 0
        for start_bar in windows_for(notes, 4, 4):
            window = notes_in_window(notes, start_bar, 4)
            if not common.window_is_usable(window, 4):
                continue
            phrase = build_phrase("gigamidi", "bossa", "played", source_file, start_bar,
                                  window, midi)
            buffer.add(os.path.join(OUT_ROOT, "candidates", "gigamidi",
                                    "bossa_bass.jsonl"), phrase)
            written += 1
        if written:
            buffer.flush()
        if holdout:
            stats["holdout"] += written
        else:
            stats["candidates"] += written
        used += 1
    return stats


def statistics_median(notes):
    import statistics

    return statistics.median([n.midi for n in notes])


def midi_is_4_4(path):
    import mido

    midi = mido.MidiFile(path)
    for track in midi.tracks:
        for msg in track:
            if msg.type == "time_signature":
                return msg.numerator == 4 and msg.denominator == 4
    return True  # no signature means the default 4/4


def main(argv=None):
    parser = argparse.ArgumentParser(description="Ingest bass phrases.")
    parser.add_argument("--limit", type=int, default=0)
    parser.add_argument("--source", default="", help="lucerne|filobass|gilmore|brown|gigamidi")
    args = parser.parse_args(argv)

    wanted = args.source
    report = {}
    if not wanted or wanted == "lucerne":
        report["lucerne"] = ingest_lucerne(args.limit)
    if not wanted or wanted == "filobass":
        report["filobass"] = ingest_filobass(args.limit)
    if wanted == "gilmore":
        report["gilmore"] = ingest_midi_folder("gilmore", GILMORE, "jazz", args.limit)
    if wanted == "brown":
        report["brown"] = ingest_midi_folder("brown", BROWN, "jazz", args.limit)
    if not wanted or wanted == "gigamidi":
        report["gigamidi"] = ingest_gigamidi(args.limit)

    for name, stats in report.items():
        log("%s: %s" % (name, stats))
        common.write_stats(OUT_ROOT, name, stats)
    return 0


if __name__ == "__main__":
    sys.exit(main())
