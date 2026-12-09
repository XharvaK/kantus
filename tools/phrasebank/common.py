"""Shared helpers for the Kantus phrase-bank tools.

Offline Python only: reads MIDI corpora, builds phrase dicts, writes JSON Lines.
Never imports or touches anything outside the corpora/output folders.
"""

from __future__ import annotations

import bisect
import hashlib
import json
import math
import os
import statistics

GRID_FRACS = (0.0, 0.25, 1.0 / 3.0, 0.5, 2.0 / 3.0, 0.75)
BEATS_PER_BAR = 4

GENRES = ("pop", "rock", "funk_soul", "jazz", "bossa")
ROLES = ("drums", "bass", "keys", "guitar")
KINDS = ("groove", "fill")
TIERS = ("played", "timing")
QUALITIES = ("maj", "min", "7", "maj7", "m7", "m7b5", "dim", "aug", "sus", "?")

BASS_ROLE_TAGS = (
    "root",
    "third",
    "fifth",
    "seventh",
    "octave",
    "other",
    "approach_chroma",
    "approach_diatonic",
)

ENERGY_DENSITY = {"drums": 4.0, "bass": 2.0, "keys": 3.0, "guitar": 3.0}

CHORD_TEMPLATES = {
    "maj": (0, 4, 7),
    "min": (0, 3, 7),
    "7": (0, 4, 7, 10),
    "maj7": (0, 4, 7, 11),
    "m7": (0, 3, 7, 10),
    "m7b5": (0, 3, 6, 10),
    "dim": (0, 3, 6),
}
CHORD_QUALITY_ORDER = ("maj", "min", "7", "maj7", "m7", "m7b5", "dim")

PHRASE_FIELDS = (
    "id",
    "role",
    "genre",
    "kind",
    "tier",
    "source",
    "source_file",
    "licence",
    "meter",
    "bars",
    "source_bpm",
    "swing_ratio",
    "energy",
    "complexity",
    "holdout",
    "chords",
    "chords_source",
    "events",
    "cc64",
)


# --------------------------------------------------------------------------
# notes and MIDI reading
# --------------------------------------------------------------------------


class Note:
    """One played note, in seconds and in quarter beats from the file start."""

    __slots__ = ("sec", "dur_sec", "beat", "dur_beats", "midi", "vel", "channel")

    def __init__(self, sec, dur_sec, beat, dur_beats, midi, vel, channel):
        self.sec = sec
        self.dur_sec = dur_sec
        self.beat = beat
        self.dur_beats = dur_beats
        self.midi = int(midi)
        self.vel = int(vel)
        self.channel = int(channel)

    def __repr__(self):  # pragma: no cover - debugging aid
        return "Note(beat=%.3f, midi=%d, vel=%d)" % (self.beat, self.midi, self.vel)


class MidiTrack:
    def __init__(self, index, name):
        self.index = index
        self.name = name
        self.programs = {}  # channel -> program number
        self.notes = []
        self.cc64 = []  # (beat, value)

    def program(self):
        if not self.programs:
            return None
        return min(self.programs.values())


class MidiData:
    """A MIDI file read with its tempo map.

    Onsets/durations are available both in quarter beats (tick / ppq, the
    musical grid the file claims) and in seconds (through the tempo map).
    """

    def __init__(self, path):
        import mido  # imported here so validation and the tests need no mido

        self.path = path
        self.mid = mido.MidiFile(path)
        self.ppq = self.mid.ticks_per_beat or 480
        self._build_tempo_map()
        self.tracks = []
        for index, track in enumerate(self.mid.tracks):
            self.tracks.append(self._read_track(index, track))

    # -- tempo map ---------------------------------------------------------

    def _build_tempo_map(self):
        events = []
        for ti, track in enumerate(self.mid.tracks):
            tick = 0
            for msg in track:
                tick += msg.time
                if msg.type == "set_tempo":
                    events.append((tick, ti, msg.tempo))
        events.sort(key=lambda e: (e[0], e[1]))
        self._tempo_ticks = [0]
        self._tempo_secs = [0.0]
        self._tempo_us = [500000]
        for tick, _ti, tempo in events:
            if tick == self._tempo_ticks[-1]:
                self._tempo_us[-1] = tempo
                continue
            prev_tick = self._tempo_ticks[-1]
            prev_sec = self._tempo_secs[-1]
            prev_us = self._tempo_us[-1]
            sec = prev_sec + (tick - prev_tick) * prev_us / 1e6 / self.ppq
            self._tempo_ticks.append(tick)
            self._tempo_secs.append(sec)
            self._tempo_us.append(tempo)

    def seconds_at_tick(self, tick):
        i = bisect.bisect_right(self._tempo_ticks, tick) - 1
        return self._tempo_secs[i] + (tick - self._tempo_ticks[i]) * self._tempo_us[i] / 1e6 / self.ppq

    def bpm_at_beat(self, beat):
        tick = int(round(beat * self.ppq))
        i = bisect.bisect_right(self._tempo_ticks, tick) - 1
        return 60e6 / self._tempo_us[i]

    def bpm_at_sec(self, sec):
        i = bisect.bisect_right(self._tempo_secs, sec) - 1
        return 60e6 / self._tempo_us[i]

    def beat_at_sec(self, sec):
        """Inverse of seconds_at_tick, in quarter beats."""
        i = bisect.bisect_right(self._tempo_secs, sec) - 1
        i = max(0, min(i, len(self._tempo_secs) - 1))
        before_sec = self._tempo_secs[i]
        tick = self._tempo_ticks[i] + (sec - before_sec) * 1e6 * self.ppq / self._tempo_us[i]
        return tick / self.ppq

    # -- tracks ------------------------------------------------------------

    def _read_track(self, index, track):
        info = MidiTrack(index, track.name or "track%d" % index)
        tick = 0
        open_notes = {}
        for msg in track:
            tick += msg.time
            if msg.type == "program_change":
                info.programs.setdefault(msg.channel, msg.program)
            elif msg.type == "note_on" and msg.velocity > 0:
                open_notes.setdefault((msg.channel, msg.note), []).append((tick, msg.velocity))
            elif msg.type == "note_off" or (msg.type == "note_on" and msg.velocity == 0):
                stack = open_notes.get((msg.channel, msg.note))
                if stack:
                    start, vel = stack.pop()
                    self._add_note(info, start, tick, msg.note, vel, msg.channel)
            elif msg.type == "control_change" and msg.control == 64:
                info.cc64.append((tick / self.ppq, msg.value))
        for (channel, note), stack in open_notes.items():
            for start, vel in stack:
                self._add_note(info, start, tick, note, vel, channel)
        info.notes.sort(key=lambda n: (n.beat, n.midi))
        return info

    def _add_note(self, info, start_tick, end_tick, note, vel, channel):
        if end_tick <= start_tick:
            end_tick = start_tick + max(1, self.ppq // 16)
        sec = self.seconds_at_tick(start_tick)
        end_sec = self.seconds_at_tick(end_tick)
        info.notes.append(
            Note(
                sec=sec,
                dur_sec=end_sec - sec,
                beat=start_tick / self.ppq,
                dur_beats=(end_tick - start_tick) / self.ppq,
                midi=note,
                vel=max(1, min(127, vel)),
                channel=channel,
            )
        )

    # -- helpers -----------------------------------------------------------

    def all_notes(self):
        out = []
        for track in self.tracks:
            out.extend(track.notes)
        out.sort(key=lambda n: (n.beat, n.midi))
        return out

    def length_beats(self):
        notes = self.all_notes()
        if not notes:
            return 0.0
        return max(n.beat + n.dur_beats for n in notes)


def load_midi(path):
    return MidiData(path)


# --------------------------------------------------------------------------
# grid and bar helpers
# --------------------------------------------------------------------------


def grid_snap(beat):
    """Nearest grid position of the six-position beat grid.

    Returns (grid_beat, offset_beats) where offset = played - grid.
    """
    floor = math.floor(beat)
    frac = beat - floor
    best = min(GRID_FRACS, key=lambda g: abs(frac - g))
    if (1.0 - frac) < abs(frac - best):
        best = 1.0
    grid_beat = floor + best
    return grid_beat, beat - grid_beat


def grid_fraction(notes):
    """Share of onsets within 1/12 beat of the nearest grid position."""
    if not notes:
        return 0.0
    hits = 0
    for note in notes:
        _gb, off = grid_snap(note.beat)
        if abs(off) <= 1.0 / 12.0 + 1e-9:
            hits += 1
    return hits / len(notes)


PHASE_BINS = 12


def phase_entropy(fractions):
    """Entropy of the beat-phase histogram, divided by log2(12).

    Each fraction is binned into one of 12 positions through the beat. 1.0
    means the onsets spread evenly (no beat grid); a played part on a grid
    scores well below 1.
    """
    if not fractions:
        return 0.0
    counts = [0] * PHASE_BINS
    for fraction in fractions:
        index = int((fraction - math.floor(fraction)) * PHASE_BINS)
        if index >= PHASE_BINS:
            index = PHASE_BINS - 1
        counts[index] += 1
    total = float(len(fractions))
    entropy = 0.0
    for count in counts:
        if count:
            share = count / total
            entropy -= share * math.log(share, 2)
    return entropy / math.log(PHASE_BINS, 2)


def is_holdout(source_file):
    return int(hashlib.sha1(source_file.encode("utf-8")).hexdigest(), 16) % 100 < 15


def slice_window(notes, start_bar, bars, bpb=BEATS_PER_BAR):
    """Notes whose onset falls in [start_bar, start_bar + bars) bars, rebased."""
    start = start_bar * bpb
    end = start + bars * bpb
    out = []
    for note in notes:
        if start <= note.beat < end:
            out.append(
                Note(
                    sec=note.sec,
                    dur_sec=note.dur_sec,
                    beat=note.beat - start,
                    dur_beats=note.dur_beats,
                    midi=note.midi,
                    vel=note.vel,
                    channel=note.channel,
                )
            )
    return out


def largest_gap_beats(notes):
    if len(notes) < 2:
        return 0.0
    beats = sorted(n.beat for n in notes)
    return max(b - a for a, b in zip(beats, beats[1:]))


def window_is_usable(notes, bars, bpb=BEATS_PER_BAR, min_notes=4, max_gap_bars=2.0):
    if len(notes) < min_notes:
        return False
    if largest_gap_beats(notes) > max_gap_bars * bpb:
        return False
    return True


# --------------------------------------------------------------------------
# events
# --------------------------------------------------------------------------


def note_event(note, bpm):
    grid_beat, offset = grid_snap(note.beat)
    return {
        "grid_beat": grid_beat,
        "offset_ms": round(offset * 60000.0 / bpm, 1),
        "dur_beats": round(note.dur_beats, 4),
        "vel": int(note.vel),
        "midi": int(note.midi),
    }


def sort_events(events):
    events.sort(key=lambda e: (e["grid_beat"], e["midi"]))
    return events


def clamp_events_to_window(events, bars, bpb=BEATS_PER_BAR):
    """Keep every grid_beat inside [0, bars*4): a late onset can snap to the end."""
    end = bars * bpb
    for event in events:
        if event["grid_beat"] >= end:
            event["grid_beat"] = end - 0.25
        elif event["grid_beat"] < 0:
            event["grid_beat"] = 0.0
    return events


def make_events(notes, bpm, bars, bpb=BEATS_PER_BAR):
    """Sorted, window-clamped events for a phrase's notes."""
    events = [note_event(note, bpm) for note in notes]
    clamp_events_to_window(events, bars, bpb)
    return sort_events(events)


def group_numbers(note_seconds, tolerance_sec=0.015):
    """Group ids for onsets that lie within `tolerance_sec` of each other."""
    groups = []
    current = -1
    anchor = None
    for sec in note_seconds:
        if anchor is None or sec - anchor > tolerance_sec + 1e-9:
            current += 1
            anchor = sec
        groups.append(current)
    return groups


def hand_of(midi, median_pitch):
    return "LH" if (midi < 60 and midi < median_pitch) else "RH"


def median_pitch(notes):
    if not notes:
        return 60
    return statistics.median([n.midi for n in notes])


def part_stats(phrases):
    """Median onsets per bar, chord share and pitch over a part's phrases.

    A phrase is any dict with `bars` and its `events` (each with `grid_beat`
    and `midi`). `poly_share` is the share of events that share their
    grid_beat with another event; onsets per bar counts distinct grid_beats.
    """
    onsets_per_bar = []
    poly_shares = []
    pitches = []
    for phrase in phrases:
        bars = max(1, int(phrase.get("bars") or 1))
        counts = {}
        for event in phrase.get("events") or []:
            counts[event["grid_beat"]] = counts.get(event["grid_beat"], 0) + 1
            pitches.append(event["midi"])
        onsets_per_bar.append(len(counts) / float(bars))
        events = sum(counts.values())
        shared = sum(count for count in counts.values() if count > 1)
        poly_shares.append(shared / float(events) if events else 0.0)
    return {
        "onsets_per_bar": statistics.median(onsets_per_bar) if onsets_per_bar else 0.0,
        "poly_share": statistics.median(poly_shares) if poly_shares else 0.0,
        "median_pitch": statistics.median(pitches) if pitches else 60.0,
    }


def bass_part_rejection(phrases):
    """Reason a part cannot be a bass line, or None when it can."""
    stats = part_stats(phrases)
    if (stats["onsets_per_bar"] > 10
            or stats["poly_share"] > 0.10
            or stats["median_pitch"] > 52):
        return "not_bass"
    return None


def keys_part_rejection(phrases):
    """Reason a part cannot be a keys part, or None when it can."""
    stats = part_stats(phrases)
    if stats["onsets_per_bar"] > 12 or not (50 <= stats["median_pitch"] <= 74):
        return "not_keys"
    return None


# --------------------------------------------------------------------------
# metrics
# --------------------------------------------------------------------------


def density(notes, bars, bpb=BEATS_PER_BAR):
    beats = max(1e-9, bars * bpb)
    return len(notes) / beats


def velocity_mean(notes):
    if not notes:
        return 0.0
    return sum(n.vel for n in notes) / len(notes)


def raw_energy(notes, role, bars, bpb=BEATS_PER_BAR):
    d = ENERGY_DENSITY[role]
    return 0.5 * velocity_mean(notes) / 127.0 + 0.5 * min(1.0, density(notes, bars, bpb) / d)


def _frac(beat):
    return beat - math.floor(beat)


def _on_positions(beat, positions):
    f = _frac(beat)
    return any(abs(f - p) < 1e-6 or abs(f - p - 1.0) < 1e-6 for p in positions)


def raw_complexity(events):
    """Share off the eighth + 0.5 x share on the sixteenth after beat/and."""
    if not events:
        return 0.0
    off_eighth = 0
    sixteenth = 0
    for ev in events:
        gb = ev["grid_beat"]
        if not _on_positions(gb, (0.0, 0.5)):
            off_eighth += 1
        if _on_positions(gb, (0.25, 0.75)):
            sixteenth += 1
    n = len(events)
    return off_eighth / n + 0.5 * sixteenth / n


def swing_ratio(notes, min_notes=4):
    positions = []
    for note in notes:
        frac = _frac(note.beat)
        if 0.40 <= frac <= 0.80:
            positions.append(frac)
    if len(positions) < min_notes:
        return None
    return round(statistics.median(positions), 3)


def percentile_rank(values, value):
    """Share of values <= value (empirical CDF)."""
    if not values:
        return 0.0
    return round(sum(1 for v in values if v <= value + 1e-12) / len(values), 2)


def apply_percentile_ranks(phrases, key):
    """Replace phrases[*][key] by its percentile rank within (genre, role)."""
    groups = {}
    for phrase in phrases:
        groups.setdefault((phrase["genre"], phrase["role"]), []).append(phrase)
    for group in groups.values():
        raw = [p[key] for p in group]
        ordered = sorted(raw)
        n = len(ordered)
        for phrase in group:
            phrase[key] = round(bisect.bisect_right(ordered, phrase[key] + 1e-12) / n, 2)
    return phrases


# --------------------------------------------------------------------------
# chords
# --------------------------------------------------------------------------


def _unit(vec):
    norm = math.sqrt(sum(v * v for v in vec))
    if norm == 0:
        return None
    return [v / norm for v in vec]


def estimate_chord_from_hist(hist):
    """Best cosine match over maj/min/7/maj7/m7/m7b5/dim, all 12 roots."""
    unit_h = _unit(hist)
    if unit_h is None:
        return None
    best = None
    for quality in CHORD_QUALITY_ORDER:
        template = CHORD_TEMPLATES[quality]
        for root in range(12):
            vec = [0.0] * 12
            for interval in template:
                vec[(root + interval) % 12] = 1.0
            unit_t = _unit(vec)
            score = sum(a * b for a, b in zip(unit_h, unit_t))
            if best is None or score > best[0] + 1e-12:
                best = (score, root, quality)
    return best[1], best[2]


def pitch_class_histogram(notes, start, end):
    """Duration weighted pitch-class histogram over [start, end) beats."""
    hist = [0.0] * 12
    for note in notes:
        note_end = note.beat + note.dur_beats
        if note_end <= start or note.beat >= end:
            continue
        overlap = min(note_end, end) - max(note.beat, start)
        if overlap <= 0:
            continue
        hist[note.midi % 12] += overlap
    return hist


def estimate_chords_pc(notes, bars, bpb=BEATS_PER_BAR):
    spans = []
    half = bpb // 2
    for start in range(0, bars * bpb, half):
        hist = pitch_class_histogram(notes, start, start + half)
        if sum(hist) <= 0:
            continue
        root, quality = estimate_chord_from_hist(hist)
        spans.append({"beat": float(start), "root_pc": int(root), "quality": quality})
    return spans


def estimate_chords_bass(notes, bars, bpb=BEATS_PER_BAR):
    spans = []
    half = bpb // 2
    for start in range(0, bars * bpb, half):
        inside = [n for n in notes if start <= n.beat < start + half]
        if not inside:
            continue
        inside.sort(key=lambda n: n.beat)
        first = inside[0]
        if first.beat - start <= 0.25 + 1e-9:
            root = first.midi % 12
        else:
            root = min(inside, key=lambda n: n.midi).midi % 12
        spans.append({"beat": float(start), "root_pc": int(root), "quality": "?"})
    return spans


def chord_index_for(beat, chords):
    if not chords:
        return None
    idx = 0
    for i, chord in enumerate(chords):
        if chord["beat"] <= beat + 1e-9:
            idx = i
        else:
            break
    return idx


def _is_chord_tone(midi, root_pc):
    rel = midi - root_pc
    pc = rel % 12
    return pc == 0 or pc in (3, 4) or pc == 7 or pc in (10, 11)


def tag_bass_events(events, chords):
    """Attach role and chord_index to bass events (sorted by grid_beat, midi).

    The chord spans only carry a pitch class, so the octave case is measured
    against the lowest note of that pitch class in the phrase (the register the
    root actually sits in).  Without that anchor every root would read as an
    octave, since bass pitches are always >= 12 semitones above a pitch class.
    """
    anchors = {}
    for chord in chords:
        root = chord["root_pc"]
        candidates = [ev["midi"] for ev in events if ev["midi"] % 12 == root]
        anchors[root] = min(candidates) if candidates else root + 24
    for i, ev in enumerate(events):
        idx = chord_index_for(ev["grid_beat"], chords)
        root = chords[idx]["root_pc"]
        rel = ev["midi"] - anchors[root]
        if rel == 0:
            role = "root"
        elif rel > 0 and rel % 12 == 0:
            role = "octave"
        elif rel % 12 in (3, 4):
            role = "third"
        elif rel % 12 == 7:
            role = "fifth"
        elif rel % 12 in (10, 11):
            role = "seventh"
        else:
            role = "other"
            if _frac(ev["grid_beat"]) > 1e-9 and i + 1 < len(events):
                nxt = events[i + 1]
                step = nxt["midi"] - ev["midi"]
                j = chord_index_for(nxt["grid_beat"], chords)
                if abs(step) in (1, 2) and _is_chord_tone(nxt["midi"], chords[j]["root_pc"]):
                    role = "approach_chroma" if abs(step) == 1 else "approach_diatonic"
        ev["role"] = role
        ev["chord_index"] = idx
    return events


def snap_cc64(cc64, start_bar, bars, bpb=BEATS_PER_BAR):
    start = start_bar * bpb
    end = start + bars * bpb
    out = []
    for beat, value in cc64:
        if start <= beat < end:
            grid_beat, _off = grid_snap(beat)
            local = grid_beat - start
            if 0.0 <= local < bars * bpb:
                out.append([local, int(value)])
    out.sort(key=lambda pair: pair[0])
    return out


# --------------------------------------------------------------------------
# phrase ids, JSON Lines I/O
# --------------------------------------------------------------------------


def file_stem(source_file):
    stem = os.path.splitext(source_file.replace("\\", "/"))[0]
    return stem.replace("/", "_")


def phrase_id(source, genre, role, source_file, start_bar):
    """`<source>_<genre>_<role>_<file stem with / replaced by _>_b<start bar>`.

    Genre and role are part of the id because one source file can feed two
    roles (GuitarSet's bossa comp takes are both the guitar part and the thumb
    bass) and two genres (a GigaMIDI file can carry two style labels), and the
    brief asks for ids unique across the bank.
    """
    return "%s_%s_%s_%s_b%d" % (source, genre, role, file_stem(source_file), start_bar)


def append_jsonl(path, phrases):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "a", encoding="utf-8", newline="\n") as handle:
        for phrase in phrases:
            handle.write(json.dumps(phrase, ensure_ascii=False) + "\n")


class JsonlBuffer:
    """Collect phrases per output file and append them in one write each.

    Opening a JSONL file once per phrase is the slow part of a large ingest;
    this keeps the same on-disk format while cutting the syscalls.
    """

    def __init__(self):
        self._pending = {}

    def add(self, path, phrase):
        self._pending.setdefault(path, []).append(phrase)

    def extend(self, path, phrases):
        self._pending.setdefault(path, []).extend(phrases)

    def flush(self):
        for path, phrases in self._pending.items():
            if phrases:
                append_jsonl(path, phrases)
        self._pending = {}


def read_jsonl(path):
    out = []
    if not os.path.exists(path):
        return out
    with open(path, encoding="utf-8") as handle:
        for line in handle:
            line = line.strip()
            if line:
                out.append(json.loads(line))
    return out


def existing_source_files(path):
    seen = set()
    for phrase in read_jsonl(path):
        seen.add(phrase.get("source_file"))
    return seen


def stats_path(root, source):
    return os.path.join(root, "candidates", source, "_stats.json")


def write_stats(root, source, stats):
    """Persist one source's ingest counters for the report (not a JSONL file).

    Counters add up: a resumed run only processes the files that are still
    missing, so its numbers are merged into whatever the earlier runs stored.
    """
    path = stats_path(root, source)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    merged = {}
    if os.path.exists(path):
        with open(path, encoding="utf-8") as handle:
            merged = json.load(handle)
    for key, value in stats.items():
        if isinstance(value, dict):
            target = merged.setdefault(key, {})
            for inner, count in value.items():
                target[inner] = target.get(inner, 0) + count
        elif isinstance(value, (int, float)) and not isinstance(value, bool):
            merged[key] = merged.get(key, 0) + value
        else:
            merged[key] = value
    with open(path, "w", encoding="utf-8") as handle:
        json.dump(merged, handle, indent=1, sort_keys=True)
        handle.write("\n")


def read_stats(root):
    out = {}
    candidates = os.path.join(root, "candidates")
    if not os.path.isdir(candidates):
        return out
    for source in sorted(os.listdir(candidates)):
        path = stats_path(root, source)
        if os.path.exists(path):
            with open(path, encoding="utf-8") as handle:
                out[source] = json.load(handle)
    return out


# --------------------------------------------------------------------------
# validation
# --------------------------------------------------------------------------


def _is_num(value):
    return isinstance(value, (int, float)) and not isinstance(value, bool)


def validate_phrase(phrase, in_bank=False):
    """Return a list of human readable problems (empty when the phrase is fine)."""
    errors = []
    if not isinstance(phrase, dict):
        return ["phrase is not an object"]
    for field in PHRASE_FIELDS:
        if field not in phrase:
            errors.append("missing field %r" % field)
    if errors:
        return errors

    if not isinstance(phrase["id"], str) or not phrase["id"]:
        errors.append("id is not a non-empty string")
    if phrase["role"] not in ROLES:
        errors.append("unknown role %r" % (phrase["role"],))
    if phrase["genre"] not in GENRES:
        errors.append("unknown genre %r" % (phrase["genre"],))
    kind = phrase["kind"]
    if kind not in KINDS:
        errors.append("unknown kind %r" % (kind,))
    if phrase["tier"] not in TIERS:
        errors.append("unknown tier %r" % (phrase["tier"],))
    for field in ("source", "source_file", "licence"):
        if not isinstance(phrase[field], str):
            errors.append("%s is not a string" % field)
    meter = phrase["meter"]
    if not (isinstance(meter, list) and len(meter) == 2 and all(isinstance(v, int) for v in meter)):
        errors.append("meter is not a two-int list")
    elif meter != [4, 4]:
        errors.append("meter is not 4/4")
    bars = phrase["bars"]
    if not isinstance(bars, int) or bars <= 0:
        errors.append("bars is not a positive int")
        bars = 0
    if not _is_num(phrase["source_bpm"]) or phrase["source_bpm"] <= 0:
        errors.append("source_bpm is not a positive number")
    if phrase["swing_ratio"] is not None and not _is_num(phrase["swing_ratio"]):
        errors.append("swing_ratio is neither null nor a number")
    for field in ("energy", "complexity"):
        if not _is_num(phrase[field]):
            errors.append("%s is not a number" % field)
        elif not (0.0 <= float(phrase[field]) <= 1.0):
            errors.append("%s outside 0..1" % field)
    if not isinstance(phrase["holdout"], bool):
        errors.append("holdout is not a bool")
    elif in_bank and phrase["holdout"]:
        errors.append("bank phrase has holdout true")

    chords_source = phrase["chords_source"]
    if chords_source not in ("label", "estimated", "none"):
        errors.append("unknown chords_source %r" % (chords_source,))
    chords = phrase["chords"]
    if not isinstance(chords, list):
        errors.append("chords is not a list")
        chords = []
    last_beat = None
    for chord in chords:
        if not isinstance(chord, dict):
            errors.append("chord is not an object")
            continue
        if set(("beat", "root_pc", "quality")) - set(chord):
            errors.append("chord misses a field")
            continue
        if not _is_num(chord["beat"]):
            errors.append("chord beat is not a number")
        elif last_beat is not None and chord["beat"] < last_beat - 1e-9:
            errors.append("chords are unsorted")
        else:
            last_beat = chord["beat"]
        if not isinstance(chord["root_pc"], int) or not (0 <= chord["root_pc"] <= 11):
            errors.append("chord root_pc outside 0..11")
        if chord["quality"] not in QUALITIES:
            errors.append("unknown chord quality %r" % (chord["quality"],))

    events = phrase["events"]
    if not isinstance(events, list):
        errors.append("events is not a list")
        events = []
    if not events:
        errors.append("events is empty")
    previous = None
    for ev in events:
        if not isinstance(ev, dict):
            errors.append("event is not an object")
            continue
        for field in ("grid_beat", "offset_ms", "dur_beats", "vel", "midi"):
            if field not in ev:
                errors.append("event misses %r" % field)
        if "grid_beat" not in ev or not _is_num(ev.get("grid_beat")):
            errors.append("event grid_beat is not a number")
            continue
        if not (0.0 <= ev["grid_beat"] < bars * BEATS_PER_BAR):
            errors.append("event grid_beat outside the window")
        if not _is_num(ev.get("offset_ms")):
            errors.append("event offset_ms is not a number")
        if not _is_num(ev.get("dur_beats")) or ev.get("dur_beats") < 0:
            errors.append("event dur_beats is not a non-negative number")
        if not isinstance(ev.get("vel"), int) or not (1 <= ev["vel"] <= 127):
            errors.append("event velocity outside 1..127")
        if not isinstance(ev.get("midi"), int) or not (0 <= ev["midi"] <= 127):
            errors.append("event midi outside 0..127")
        key = (ev["grid_beat"], ev.get("midi"))
        if previous is not None and key < previous:
            errors.append("events are unsorted")
        previous = key
        if "chord_index" in ev:
            idx = ev["chord_index"]
            if not isinstance(idx, int) or not (0 <= idx < len(chords)):
                errors.append("event chord_index out of range")
        if "role" in ev and ev["role"] not in BASS_ROLE_TAGS:
            errors.append("unknown bass role tag %r" % (ev["role"],))
        if "hand" in ev and ev["hand"] not in ("LH", "RH"):
            errors.append("unknown hand %r" % (ev["hand"],))
        if "string" in ev:
            if not isinstance(ev["string"], int) or not (0 <= ev["string"] <= 5):
                errors.append("string outside 0..5")
            fret = ev.get("fret")
            if not isinstance(fret, int) or fret < 0:
                errors.append("fret is not a non-negative int")
        if "group" in ev and (not isinstance(ev["group"], int) or ev["group"] < 0):
            errors.append("group is not a non-negative int")
        if "accent" in ev and (not isinstance(ev["accent"], int) or not (0 <= ev["accent"] <= 4)):
            errors.append("accent outside 0..4")

    cc64 = phrase["cc64"]
    if not isinstance(cc64, list):
        errors.append("cc64 is not a list")
    else:
        for pair in cc64:
            if not (isinstance(pair, list) and len(pair) == 2):
                errors.append("cc64 entry is not a two-item list")
                continue
            if not _is_num(pair[0]) or not (0.0 <= pair[0] < bars * BEATS_PER_BAR):
                errors.append("cc64 beat outside the window")
            if not isinstance(pair[1], int) or not (0 <= pair[1] <= 127):
                errors.append("cc64 value outside 0..127")
    return errors
