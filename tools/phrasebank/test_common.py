"""Plain-assert tests for common.py.  Run: py -3 tools/phrasebank/test_common.py"""

import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import common
import ingest_bass


def check(condition, message):
    assert condition, message


def test_grid_snap():
    grid, offset = common.grid_snap(0.27)
    check(abs(grid - 0.25) < 1e-9, "0.27 snaps to 0.25, got %r" % (grid,))
    check(abs(offset - 0.02) < 1e-9, "0.27 offset is +0.02, got %r" % (offset,))

    grid, offset = common.grid_snap(0.64)
    check(abs(grid - 2.0 / 3.0) < 1e-9, "0.64 snaps to 2/3, got %r" % (grid,))
    check(abs(offset - (0.64 - 2.0 / 3.0)) < 1e-9, "0.64 offset, got %r" % (offset,))

    # a grid position itself does not move, and the beat rollover works
    grid, offset = common.grid_snap(3.5)
    check(grid == 3.5 and abs(offset) < 1e-12, "3.5 is already on the grid")
    grid, offset = common.grid_snap(3.98)
    check(abs(grid - 4.0) < 1e-9, "3.98 snaps up to 4.0, got %r" % (grid,))


def test_swing_ratio():
    straight = [common.Note(b, 0.1, b, 0.2, 60, 90, 0) for b in (0.0, 0.5, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5)]
    check(abs(common.swing_ratio(straight) - 0.5) < 1e-9, "straight eighths give 0.50")

    swung = [common.Note(b, 0.1, b, 0.2, 60, 90, 0)
             for b in (0.0, 2.0 / 3.0, 1.0, 1.0 + 2.0 / 3.0, 2.0, 2.0 + 2.0 / 3.0, 3.0, 3.0 + 2.0 / 3.0)]
    check(abs(common.swing_ratio(swung) - round(2.0 / 3.0, 3)) < 1e-9, "triplet swing gives 0.667")

    check(common.swing_ratio(straight[:5]) is None, "fewer than 4 offbeat eighths gives null")


def test_chord_estimate():
    # half-bar 1 starts on C, half-bar 2 starts on G: a walking C-major-ish bar
    walking = [
        common.Note(0.0, 0.5, 0.0, 1.0, 48, 90, 0),
        common.Note(0.5, 0.5, 1.0, 1.0, 52, 90, 0),
        common.Note(1.0, 0.5, 2.0, 1.0, 55, 90, 0),
        common.Note(1.5, 0.5, 3.0, 1.0, 59, 90, 0),
    ]
    bass_spans = common.estimate_chords_bass(walking, 1)
    check(bass_spans[0]["root_pc"] == 0, "first half bar roots on C, got %r" % (bass_spans[0],))
    check(bass_spans[1]["root_pc"] == 7, "second half bar roots on G, got %r" % (bass_spans[1],))
    check(bass_spans[0]["quality"] == "?", "estimated bass quality is ?")

    # Cmaj7 held over a bar should match the maj7 template on root C
    cmaj7 = [common.Note(0.0, 3.9, 0.0, 3.9, 48, 80, 0) for _ in range(1)]
    cmaj7 += [common.Note(0.0, 3.9, 0.0, 3.9, 52, 80, 0), common.Note(0.0, 3.9, 0.0, 3.9, 55, 80, 0),
              common.Note(0.0, 3.9, 0.0, 3.9, 59, 80, 0)]
    spans = common.estimate_chords_pc(cmaj7, 1)
    check(spans[0]["root_pc"] == 0 and spans[0]["quality"] == "maj7",
          "Cmaj7 estimates as Cmaj7, got %r" % (spans[0],))


def test_note_event_and_swing_bounds():
    note = common.Note(0.0, 0.2, 1.02, 0.5, 36, 100, 0)
    ev = common.note_event(note, 120.0)
    check(ev["grid_beat"] == 1.0, "grid beat 1.0, got %r" % (ev["grid_beat"],))
    check(ev["offset_ms"] == 10.0, "0.02 beats at 120 bpm is 10 ms, got %r" % (ev["offset_ms"],))
    check(ev["vel"] == 100 and ev["midi"] == 36, "velocity and pitch kept")


def test_bass_roles():
    chords = [{"beat": 0.0, "root_pc": 0, "quality": "?"}]
    notes = [
        common.Note(0.0, 0.1, 0.0, 1.0, 36, 90, 0),   # root (lowest C is the anchor)
        common.Note(0.0, 0.1, 1.0, 1.0, 40, 90, 0),   # third
        common.Note(0.0, 0.1, 2.0, 1.0, 43, 90, 0),   # fifth
        common.Note(0.0, 0.1, 3.0, 1.0, 46, 90, 0),   # seventh
        common.Note(0.0, 0.1, 3.5, 0.5, 42, 90, 0),   # F# on the offbeat, a semitone under G
        common.Note(0.0, 0.1, 4.0, 1.0, 43, 90, 0),   # fifth, the note it approaches
        common.Note(0.0, 0.1, 5.0, 1.0, 48, 90, 0),   # C an octave above the anchor
    ]
    events = [common.note_event(n, 120.0) for n in notes]
    common.sort_events(events)
    common.tag_bass_events(events, chords)
    roles = [e["role"] for e in events]
    check(roles == ["root", "third", "fifth", "seventh", "approach_chroma", "fifth", "octave"],
          "bass roles %r" % (roles,))
    check(all(e["chord_index"] == 0 for e in events), "all events point at chord 0")


def test_metrics():
    notes = [common.Note(0.0, 0.1, b, 0.25, 36, 100, 0) for b in (0.0, 0.25, 0.5, 0.75)]
    check(abs(common.density(notes, 1) - 1.0) < 1e-9, "4 notes in a bar is 1 note per beat")
    events = [common.note_event(n, 120.0) for n in notes]
    # 2 of 4 off the eighth (0.25 and 0.75), 2 of 4 on the sixteenth after beat/"and"
    check(abs(common.raw_complexity(events) - (0.5 + 0.5 * 0.5)) < 1e-9,
          "complexity of the four sixteenths, got %r" % (common.raw_complexity(events),))


def make_phrase():
    return {
        "id": "gmd_drummer1_session1_42_funk_95_beat_4-4_b3",
        "role": "drums",
        "genre": "funk_soul",
        "kind": "groove",
        "tier": "played",
        "source": "gmd",
        "source_file": "drummer1/session1/42_funk_95_beat_4-4.mid",
        "licence": "CC BY 4.0",
        "meter": [4, 4],
        "bars": 2,
        "source_bpm": 95.0,
        "swing_ratio": 0.52,
        "energy": 0.61,
        "complexity": 0.44,
        "holdout": False,
        "chords": [],
        "chords_source": "none",
        "events": [
            {"grid_beat": 0.0, "offset_ms": -3.1, "dur_beats": 0.24, "vel": 104, "midi": 36}
        ],
        "cc64": [],
    }


def test_validator():
    phrase = make_phrase()
    check(common.validate_phrase(phrase) == [], "the example phrase validates")

    del phrase["energy"]
    errors = common.validate_phrase(phrase)
    check(any("energy" in e for e in errors), "missing field is reported, got %r" % (errors,))

    phrase = make_phrase()
    phrase["events"][0]["vel"] = 0
    check(any("velocity" in e for e in common.validate_phrase(phrase)), "velocity 0 is rejected")

    phrase = make_phrase()
    phrase["events"][0]["grid_beat"] = 8.0
    check(any("grid_beat" in e for e in common.validate_phrase(phrase)), "grid beyond window is rejected")

    phrase = make_phrase()
    phrase["events"][0]["chord_index"] = 2
    check(any("chord_index" in e for e in common.validate_phrase(phrase)), "bad chord_index is rejected")

    phrase = make_phrase()
    phrase["holdout"] = True
    check(any("holdout" in e for e in common.validate_phrase(phrase, in_bank=True)),
          "holdout phrase in the bank is rejected")
    check(common.validate_phrase(phrase, in_bank=False) == [], "holdout phrase is fine as a candidate")


def test_holdout_rule():
    # the rule is deterministic and lands near 15 %
    names = ["drummer%d/session%d/%d_funk_%d_beat_4-4.mid" % (d, s, i, 90 + i)
             for d in range(1, 9) for s in range(1, 4) for i in range(30)]
    share = sum(1 for n in names if common.is_holdout(n)) / len(names)
    check(0.10 < share < 0.20, "holdout share near 15 %%, got %r" % (share,))


def test_group_and_hands():
    groups = common.group_numbers([0.0, 0.004, 0.02, 0.5])
    check(groups == [0, 0, 1, 2], "15 ms grouping, got %r" % (groups,))
    check(common.hand_of(55, 62) == "LH", "below C4 and below the median is LH")
    check(common.hand_of(64, 62) == "RH", "above C4 is RH")


def test_regrid_filobass():
    score = [common.Note(b * 0.5, 0.5, float(b), 1.0, 40, 90, 0) for b in range(16)]
    aligned = [common.Note(b * 0.5, 0.5, float(b), 1.0, 40, 90, 0) for b in range(16)]
    aligned[5] = common.Note(2.51, 0.5, 5.0, 1.0, 40, 90, 0)
    result = ingest_bass.regrid_filobass(score, aligned)
    check(result is not None, "the synthetic pair regrids")
    notes, _anchor_beats, _anchor_secs = result
    check(abs(notes[5].beat - 5.02) < 0.002,
          "beat 5 played 10 ms late is 5.02, got %r" % (notes[5].beat,))
    check(abs(notes[4].beat - 4.0) < 0.002,
          "beat 4 stays 4.0, got %r" % (notes[4].beat,))


def test_phase_entropy():
    even = [i / 1200.0 for i in range(1200)]
    check(common.phase_entropy(even) > 0.98,
          "evenly spread phases score near 1, got %r" % (common.phase_entropy(even),))
    two = [0.0] * 600 + [0.5] * 600
    check(common.phase_entropy(two) < 0.35,
          "two phases score low, got %r" % (common.phase_entropy(two),))


def make_part(pairs, bars=1):
    return [{"bars": bars,
             "events": [{"grid_beat": grid_beat, "midi": midi}
                        for grid_beat, midi in pairs]}]


def test_part_checks():
    chords = []
    for beat in range(4):
        chords.append((float(beat), 40))
        chords.append((float(beat), 52))
    check(common.bass_part_rejection(make_part(chords)) == "not_bass",
          "a chord on every onset is not a bass line")
    line = [(float(beat), 40) for beat in range(4)]
    check(common.bass_part_rejection(make_part(line)) is None,
          "one note per beat at pitch 40 is a bass line")
    check(common.keys_part_rejection(make_part(line)) == "not_keys",
          "a part at median pitch 40 is not keys")


if __name__ == "__main__":
    tests = [value for name, value in sorted(globals().items()) if name.startswith("test_")]
    for test in tests:
        test()
        print("ok  %s" % test.__name__)
    print("%d tests passed" % len(tests))
