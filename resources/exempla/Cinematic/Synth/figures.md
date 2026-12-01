# Cinematic / Synth: Pattern Figures

Structure-only idiomatic synth figures for all eight Cinematic styles: pads, pulses and ostinati. These are scaffold patterns, not orchestral mockups, and no figure was measured from a real session. Real timing and velocity behaviour comes from recorded cues (see `sources.md`).

The role changes by style: trailer-hybrid uses a wide cluster and a sub, epic-ostinato uses a sequenced cell, emotional-piano uses a warm pad, suspense-pulse uses a gated fifth, action-percussion uses a cut-driven sequence, fantasy-orchestral uses a bell arpeggio, ambient-score uses an evolving pad, and western-score uses a reed-organ drone.

## 1. trailer-hybrid

```pattern
style: trailer-hybrid
card: Cinematic/Synth/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-128
register: MIDI 40..84
synth[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel       : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```

Trailer synth anchor: a wide four-note cluster on beat 1 held through the bar, a smaller triad on beat 3, and a long release. Setup: detuned saw stack for the cluster, sub oscillator on the root, pitch-drop envelope for the braam.

```pattern
style: trailer-hybrid
card: Cinematic/Synth/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-128
register: MIDI 40..84
synth[cluster] : | 3+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel       : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```

Varies verseCell1 in 2 steps: both clusters widen to include the ninth. It is the same rhythm and the same length, so the hit still lands with the drums while the colour opens.

```pattern
style: trailer-hybrid
card: Cinematic/Synth/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-128
register: MIDI 40..84
synth[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' 3+5+8+9 ~ . . |
synthVel       : | 6 . . . ' . . . . ' 5 . . . ' 6 . . . |
```

Holds through beat 2, then re-hits the cluster on beat 3 and opens it on beat 4 before clearing. The release is left long so the tail covers the percussion fill.

```pattern
style: trailer-hybrid
card: Cinematic/Synth/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-116
progression: | Dm | Bb | F | C | Dm | Bb | Gm | A |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
synth[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' 3+5+8+9 ~ . . | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ R+3+5 ' R+3+5 ~ 3+5+8+9 ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' R+3+5 ~ . . |
synthVel       : | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' 5 . . . | 7 . . . ' . . . . ' 6 . . . ' 7 . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . 6 ' 6 . 7 . ' . . . . | 7 . . . ' . . . . ' 7 . . . ' 6 . . . |```

Bars 1, 2, 5 and 6 hold the two-cluster anchor; bar 3 widens the beat-3 cluster and re-attacks the triad on beat 4 (2 steps); bar 4 clears the last beat after a widened cluster (3 steps); bar 7 re-hits the cluster on the 'and' of 2 and widens the beat-3 hit (2 steps); bar 8 moves the beat-3 cluster up a semitone and clears beat 4 for the braam.

```pattern
style: trailer-hybrid
card: Cinematic/Synth/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-116
progression: | F | C | Dm | Bb | F | C | Bb | C |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..90
synth[cluster] : | R+3+5+8 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' R+3+5 ~ 3+5+8+9 ~ ' R+3+5+8 ~ 3+5+8+9 ~ ' 3+5+8+9 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 . 5+8+9 . | R+3+5+8 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ | R+3+5+8 ~ R+3+5 ~ ' R+3+5 ~ 3+5+8+9 ~ ' R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' R+3+5+8 ~ . . |
synthVel       : | 8 . . . ' 7 . . . ' 8 . . . ' 9 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 9 . . . | 8 . . . ' 7 . 7 . ' 8 . 8 . ' 9 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 9 . 8 . | 8 . . . ' 7 . . . ' 8 . . . ' 9 . . . | 8 . . . ' 7 . . . ' 8 . . . ' 9 . . . | 8 . 7 . ' 7 . 7 . ' 8 . . . ' 9 . . . | 8 . . . ' 9 . . . ' 9 . . . ' 8 . . . |```

Chorus8 lifts over verse8 with a hit on every half bar, a wider top cluster and higher velocity. Bar 3 adds two offbeat clusters (2 steps); bar 4 turns the last group into a wider cluster and a rest (4 steps); bar 7 adds a beat-1 attack and an offbeat cluster (2 steps); bar 8 hits on the half bar, the beat 3 and the last beat, clearing beat 4.

## 2. epic-ostinato

```pattern
style: epic-ostinato
card: Cinematic/Synth/epic-ostinato
genre: Cinematic
subgenre: epic-ostinato
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-132
register: MIDI 40..88
degrees: key
synth[mono] : | R . R . ' R . 5 . ' R . R . ' R . 5 . |
synthVel    : | 7 . 6 . ' 7 . 7 . ' 7 . 6 . ' 7 . 7 . |
```

The ostinato cell on synth: tonic and fifth in even 16ths, accents on beats 1 and 3. `degrees: key` means the cell is key-relative and stays fixed while the harmony moves. Setup: plucked or short-envelope synth doubling the low strings an octave up.

```pattern
style: epic-ostinato
card: Cinematic/Synth/epic-ostinato
genre: Cinematic
subgenre: epic-ostinato
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-132
register: MIDI 40..88
degrees: key
synth[mono] : | R . R . ' R . 5 . ' R . b3 . ' R . 4 . |
synthVel    : | 7 . 6 . ' 7 . 7 . ' 7 . 6 . ' 7 . 7 . |
```

Varies verseCell1 in 2 steps: the last note of the third beat moves to the minor third and the last 16th to the fourth. Both are inside the same rhythm, so the cell still reads as one hook.

```pattern
style: epic-ostinato
card: Cinematic/Synth/epic-ostinato
genre: Cinematic
subgenre: epic-ostinato
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-132
register: MIDI 40..88
degrees: key
synth[mono] : | R . R . ' R . 5 . ' b3 . 4 . ' 5 . b7 . |
synthVel    : | 7 . 6 . ' 7 . 7 . ' 7 . 7 . ' 7 . 8 . |
```

Keeps the cell through beat 2, then climbs b3-4-5-b7 across the second half bar. That is the only bar where the cell is broken, and it points at the next layer.

## 3. emotional-piano

```pattern
style: emotional-piano
card: Cinematic/Synth/emotional-piano
genre: Cinematic
subgenre: emotional-piano
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 48..84
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 4 . . . ' . . . . ' . . . . ' . . . . |
```

Warm pad under the piano: one triad on beat 1, held for the bar with a slow swell. Setup: analog pad with a slow attack, low-pass filtered, placed behind the piano.

```pattern
style: emotional-piano
card: Cinematic/Synth/emotional-piano
genre: Cinematic
subgenre: emotional-piano
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 48..84
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+9 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 4 . . . ' . . . . ' 4 . . . ' . . . . |
```

Varies verseCell1 in 1 step: the pad re-voices on beat 3 to an add9, which is the only harmonic movement in the bar and it happens under a held melody note.

```pattern
style: emotional-piano
card: Cinematic/Synth/emotional-piano
genre: Cinematic
subgenre: emotional-piano
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 48..84
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+9 ~ ~ ~ ' 3+5+9 ~ ~ ~ |
synthVel     : | 4 . . . ' . . . . ' 4 . . . ' 4 . . . |
```

No fill: the pad moves through two colours in the second half of the bar and releases after the piano cadence. It stays behind the melody and never re-articulates with the right hand.

## 4. suspense-pulse

```pattern
style: suspense-pulse
card: Cinematic/Synth/suspense-pulse
genre: Cinematic
subgenre: suspense-pulse
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-110
register: MIDI 48..80
synth[open5] : | R+5 . . . ' R+5 . . . ' R+5 . . . ' R+5 . . . |
synthVel     : | 5 . . . ' 5 . . . ' 5 . . . ' 5 . . . |
```

Gated fifth: an open fifth clocked on every quarter note, short and even, with no accent. Setup: gated pad or short synth tick with the tone rolled off.

```pattern
style: suspense-pulse
card: Cinematic/Synth/suspense-pulse
genre: Cinematic
subgenre: suspense-pulse
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-110
register: MIDI 48..80
synth[open5] : | R+5 . R+5 . ' R+5 . R+5 . ' R+5 . . . ' R+5 . . . |
synthVel     : | 5 . 5 . ' 5 . 5 . ' 5 . . . ' 5 . . . |
```

Varies verseCell1 in 2 steps: the gate doubles to 8ths in the first half of the bar. The pitch does not move, so the clock is still the only event.

```pattern
style: suspense-pulse
card: Cinematic/Synth/suspense-pulse
genre: Cinematic
subgenre: suspense-pulse
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-110
register: MIDI 48..80
synth[open5] : | R+5 . . . ' R+5 . . . ' R+5 . R+5 . ' R+5 . R+5 . |
synthVel     : | 5 . . . ' 5 . . . ' 5 . 5 . ' 5 . 5 . |
```

Keeps the quarter gate through beat 2, then doubles it in the second half. The last pulse is cut rather than released, so the silence after it is complete.

## 5. action-percussion

```pattern
style: action-percussion
card: Cinematic/Synth/action-percussion
genre: Cinematic
subgenre: action-percussion
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-156
register: MIDI 40..88
synth[mono] : | R . R R ' . R . R ' R . R R ' . R . 5 |
synthVel    : | 7 . 5 6 ' . 5 . 6 ' 7 . 5 6 ' . 5 . 7 |
```

Action sequence: a short 16th pulse on the root with a fifth on the last 16th, accents on the kick map. Setup: short-envelope synth with a resonant filter and no tail.

```pattern
style: action-percussion
card: Cinematic/Synth/action-percussion
genre: Cinematic
subgenre: action-percussion
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-156
register: MIDI 40..88
synth[mono] : | R . R R ' . R . 8 ' R . R R ' . R . 8 |
synthVel    : | 7 . 5 6 ' . 5 . 8 ' 7 . 5 6 ' . 5 . 8 |
```

Varies verseCell1 in 2 steps: the octave replaces the fifth on the last 16th of both half bars, which is the accent a cut point adds.

```pattern
style: action-percussion
card: Cinematic/Synth/action-percussion
genre: Cinematic
subgenre: action-percussion
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-156
register: MIDI 40..88
synth[mono] : | R . R R ' . R . R ' 5 . 6 . ' b7 . A . |
synthVel    : | 7 . 5 6 ' . 5 . 6 ' 7 . 7 . ' 7 . 8 . |
```

Keeps the sequence through beat 2, then climbs 5-6-b7-A through the second half bar. The last A is cut on the cut, not released.

## 6. fantasy-orchestral

```pattern
style: fantasy-orchestral
card: Cinematic/Synth/fantasy-orchestral
genre: Cinematic
subgenre: fantasy-orchestral
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-132
register: MIDI 60..96
synth[mono] : | R . 3 . ' 5 . 8 . ' 5 . 3 . |
synthVel    : | 4 . 3 . ' 4 . 5 . ' 4 . 3 . |
```

Bell arpeggio in 3/4: tonic, third, fifth, octave, fifth, third in even 8ths, with the top note on beat 3. Setup: celesta or bell synth with a long shimmer tail.

```pattern
style: fantasy-orchestral
card: Cinematic/Synth/fantasy-orchestral
genre: Cinematic
subgenre: fantasy-orchestral
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-132
register: MIDI 60..96
synth[mono] : | R . 3 . ' 5 . 9 . ' 5 . 9 . |
synthVel    : | 4 . 3 . ' 4 . 5 . ' 4 . 5 . |
```

Varies verseCell1 in 2 steps: the ninth replaces the octave on the top of the arpeggio and again on the way down, which brightens the bar without changing its shape.

```pattern
style: fantasy-orchestral
card: Cinematic/Synth/fantasy-orchestral
genre: Cinematic
subgenre: fantasy-orchestral
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-132
register: MIDI 60..96
synth[mono] : | R . 3 . ' 5 . 8 . ' 9 . 5 . |
synthVel    : | 4 . 3 . ' 4 . 5 . ' 6 . 5 . |
```

Runs the arpeggio up through the ninth on beat 3 and stops on the fifth. The tail carries into the return of the theme, so the pad can enter underneath.

## 7. ambient-score

```pattern
style: ambient-score
card: Cinematic/Synth/ambient-score
genre: Cinematic
subgenre: ambient-score
part: verseCell1
same_as: Cinematic/Synth/emotional-piano
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 56-72
register: MIDI 40..88
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 3 . . . ' . . . . ' . . . . ' . . . . |```

Ambient pad: one triad faded in on beat 1 and held for the bar. Setup: slow analog or granular pad, filtered dark, long release, no gate. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: ambient-score
card: Cinematic/Synth/ambient-score
genre: Cinematic
subgenre: ambient-score
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 56-72
register: MIDI 40..88
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+9 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 3 . . . ' . . . . ' 3 . . . ' . . . . |
```

Varies verseCell1 in 1 step: the pad opens to an add9 on beat 3. The attack is slow enough that the change is felt as a colour rather than heard as a chord.

```pattern
style: ambient-score
card: Cinematic/Synth/ambient-score
genre: Cinematic
subgenre: ambient-score
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 56-72
register: MIDI 40..88
synth[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+9 ~ ~ ~ |
synthVel     : | 3 . . . ' . . . . ' 3 . . . ' 3 . . . |
```

No fill: the pad re-strikes twice in the second half and releases over 8 bars. The last voicing is the one the next texture fades in over.

## 8. western-score

```pattern
style: western-score
card: Cinematic/Synth/western-score
genre: Cinematic
subgenre: western-score
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-104
register: MIDI 48..72
synth[mono] : | R ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ |
synthVel    : | 4 . . . . . ' 3 . . . . . |
```

Reed-organ drone: tonic on the heavy beat, fifth on the light beat, sustained and dry. Setup: harmonium or thin analog drone with a slow attack, no modulation.

```pattern
style: western-score
card: Cinematic/Synth/western-score
genre: Cinematic
subgenre: western-score
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-104
register: MIDI 48..72
synth[mono] : | R ~ ~ ~ ~ 6 ' 5 ~ ~ ~ ~ 8 |
synthVel    : | 4 . . . . 4 ' 3 . . . . 4 |
```

Varies verseCell1 in 2 steps: a sixth on the last 16th of the heavy beat and an octave on the last 16th of the bar. That is the two-note lean the lope needs before the next bar.

```pattern
style: western-score
card: Cinematic/Synth/western-score
genre: Cinematic
subgenre: western-score
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-104
register: MIDI 48..72
synth[mono] : | R ~ ~ ~ ~ ~ ' 5 . 6 . b7 . |
synthVel    : | 4 . . . . . ' 3 . 4 . 4 . |
```

Heavy beat holds the tonic, then the light beat walks 5-6-b7 into the final chord with the ensemble. The drone stays under the melody and never accents the light beat on its own.
