# Cinematic / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all eight Cinematic styles. These are scaffold patterns for piano, harp, celesta and orchestral reductions, not orchestral mockups. Real timing and velocity behaviour comes from recorded cues and, for the piano cards, from the classical piano datasets listed in `sources.md` (register and dynamics only).

Voicing labels follow the brief: `[mono]` is one note at a time, `[open5]` is a root and fifth, `[triad]` is three notes, `[cluster]` is three to six notes, `[shell]` is two or three, and `[unison+12]` is a root and octave.

## 1. trailer-hybrid

```pattern
style: trailer-hybrid
card: Cinematic/Keys/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-128
register: MIDI 36..84
keysLH[open5]   : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel       : | 8 . . . ' . . . . ' 7 . . . ' . . . . |
```

Trailer keys anchor: a low open fifth held for the whole bar, and a four-note cluster on beat 1 and beat 3. Setup: low piano or low string pad with a hard attack, plus a wide string cluster layer.

```pattern
style: trailer-hybrid
card: Cinematic/Keys/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-128
register: MIDI 36..84
keysLH[open5]   : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel       : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster] : | 3+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel       : | 8 . . . ' . . . . ' 7 . . . ' . . . . |
```

Varies verseCell1 in 2 steps: both clusters widen to include the ninth, which lifts the voicing without adding an attack. The low fifth is unchanged, so the hit still lands with the kick.

```pattern
style: trailer-hybrid
card: Cinematic/Keys/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-128
register: MIDI 36..84
keysLH[open5]   : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ . . ' R+5 ~ . . |
keysLHVel       : | 7 . . . ' . . . . ' 6 . . . ' 6 . . . |
keysRH[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' R+3+5+8 ~ . . |
keysRHVel       : | 8 . . . ' . . . . ' 7 . . . ' 8 . . . |
```

Holds through beat 2, then re-hits the fifth and the cluster in the last two beats, with the upper cluster moving up a semitone. The final hit is left to ring into the braam.

```pattern
style: trailer-hybrid
card: Cinematic/Keys/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-116
progression: | Dm | Bb | F | C | Dm | Bb | Gm | A |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..84
keysLH[open5]   : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ R+5 ' R+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ . . ' R+5 ~ . . |
keysLHVel       : | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' 6 . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' . . . . | 7 . . . ' . . . 6 ' 6 . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' 6 . . . |
keysRH[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 . . . | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ 3+5+8+9 ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' R+3+5+8 ~ . . |
keysRHVel       : | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' 8 . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . 7 . ' . . . . | 8 . . . ' . . . . ' 8 . . . ' 8 . . . |```

Bars 1, 2, 5 and 6 hold the held fifth and the two clusters; bar 3 moves the second cluster up a semitone and re-hits the fifth on beat 4 (2 steps in the bar); bar 4 replaces the last group with a cluster and a rest (4 steps); bar 7 re-hits the fifth on the 'and' of 2 and lifts the second cluster's top note (2 steps); bar 8 clears beat 4 and lands on a wide cluster with the low strings.

```pattern
style: trailer-hybrid
card: Cinematic/Keys/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-116
progression: | F | C | Dm | Bb | F | C | Bb | C |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..90
keysLH[unison+12] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ R+8 ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ R+8 ~ ' R+8 ~ ~ ~ ' R+8 ~ ~ ~ | R+8 ~ ~ ~ ' . . R+8 . ' R+8 ~ ~ ~ ' R+8 ~ . . |
keysLHVel         : | 9 . . . ' . . . . ' 8 . . . ' 8 . . . | 9 . . . ' . . . . ' 8 . . . ' 8 . . . | 9 . . . ' . . . 8 ' 8 . . . ' 8 . . . | 9 . . . ' . . . . ' 8 . . . ' 8 . . . | 9 . . . ' . . . . ' 8 . . . ' 8 . . . | 9 . . . ' . . . . ' 8 . . . ' 8 . . . | 9 . . . ' . . 8 . ' 8 . . . ' 8 . . . | 9 . . . ' . . 8 . ' 8 . . . ' 8 . . . |
keysRH[cluster]   : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 . 3+5+8+9 . | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ 3+5+8+9 ~ ' 3+5+8+9 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' R+3+5+8 ~ . . |
keysRHVel         : | 9 . . . ' . . . . ' 8 . . . ' 9 . . . | 9 . . . ' . . . . ' 8 . . . ' 9 . . . | 9 . . . ' . . . . ' 8 . . . ' 9 . . . | 9 . . . ' . . . . ' 8 . . . ' 9 . 9 . | 9 . . . ' . . . . ' 8 . . . ' 9 . . . | 9 . . . ' . . . . ' 8 . . . ' 9 . . . | 9 . . . ' . . . . ' 8 . 9 . ' 9 . . . | 9 . . . ' . . . . ' 9 . . . ' 9 . . . |```

Chorus8 lifts over verse8 with left-hand octaves instead of fifths, a cluster on every beat-1 and beat-4 hit, and higher velocity throughout. Bar 3 adds a left-hand octave on the 'and' of 2 and moves the beat-3 cluster up (2 steps); bar 4 turns the last group into a cluster and a rest (4 steps); bar 7 adds an octave on the 'and' of 1 and a cluster on the 'and' of 3 (2 steps); bar 8 clears beat 4 and lands on the wide cluster.

## 2. epic-ostinato

```pattern
style: epic-ostinato
card: Cinematic/Keys/epic-ostinato
genre: Cinematic
subgenre: epic-ostinato
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-132
register: MIDI 40..84
degrees: key
keysLH[shell] : | R+8 . R+8 . ' 5+8 . R+8 . ' b3+8 . R+8 . ' 5+8 . R+8 . |
keysLHVel         : | 8 . 7 . ' 7 . 8 . ' 7 . 8 . ' 7 . 8 . |
keysRH[open5]     : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel         : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```

Epic ostinato reduction: the cell in left-hand octave dyads (root and octave, fifth and octave, minor third and octave) with a sustained tonic fifth above it. `degrees: key` means the degrees are relative to the key tonic, so the cell stays fixed while the harmony moves. Setup: piano or plucked synth voiced like low strings.

```pattern
style: epic-ostinato
card: Cinematic/Keys/epic-ostinato
genre: Cinematic
subgenre: epic-ostinato
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-132
register: MIDI 40..84
degrees: key
keysLH[shell] : | R+8 . R+8 . ' 5+8 . R+8 . ' b3+8 . R+8 . ' 5+8 . R+8 5+8 |
keysLHVel         : | 8 . 7 . ' 7 . 8 . ' 7 . 8 . ' 7 . 8 7 |
keysRH[open5]     : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel         : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```

Varies verseCell1 in 2 steps: an extra cell note on the 'and' of 2 and a fifth on the last 16th, which is the fill a player adds when the next layer enters.

```pattern
style: epic-ostinato
card: Cinematic/Keys/epic-ostinato
genre: Cinematic
subgenre: epic-ostinato
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-132
register: MIDI 40..84
degrees: key
keysLH[shell] : | R+8 . R+8 . ' 5+8 . R+8 . ' b3+8 . 4+8 . ' 5+8 . b7+8 . |
keysLHVel         : | 8 . 7 . ' 7 . 8 . ' 7 . 7 . ' 7 . 8 . |
keysRH[open5]     : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ . . ' R+5 ~ . . |
keysRHVel         : | 6 . . . ' . . . . ' 5 . . . ' 5 . . . |
```

Keeps the cell through beat 2, then climbs b3-4-5-b7 through the second half bar. The drone re-attacks with it, so the last two beats push into the next section.

## 3. emotional-piano

```pattern
style: emotional-piano
card: Cinematic/Keys/emotional-piano
genre: Cinematic
subgenre: emotional-piano
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 36..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[mono]  : | R . 3 . ' 5 . 3 . ' 8 . 5 . ' 3 . 5 . |
keysRHVel     : | 5 . 4 . ' 5 . 4 . ' 6 . 5 . ' 4 . 4 . |
```

Piano theme cell: root-fifth left hand, even 16th broken chord in the right. The right hand plays one note at a time, so its lane is `[mono]`. Setup: solo grand or felt piano, sustain pedal changed at each harmony.

```pattern
style: emotional-piano
card: Cinematic/Keys/emotional-piano
genre: Cinematic
subgenre: emotional-piano
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 36..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
keysRH[mono]  : | R . 3 . ' 5 . 3 . ' 8 . 9 . ' 8 . 5 . |
keysRHVel     : | 5 . 4 . ' 5 . 4 . ' 6 . 5 . ' 5 . 4 . |
```

Varies verseCell1 in 2 steps: the ninth replaces the fifth at the top of the arpeggio and the descent starts an octave higher. Both are melodic moves inside the same broken-chord shape.

```pattern
style: emotional-piano
card: Cinematic/Keys/emotional-piano
genre: Cinematic
subgenre: emotional-piano
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 36..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ . . ' R+5 ~ . . |
keysLHVel     : | 6 . . . ' . . . . ' 5 . . . ' 5 . . . |
keysRH[mono]  : | R . 3 . ' 5 . 3 . ' 8 . 5 . ' 3 . 5 8 |
keysRHVel     : | 5 . 4 . ' 5 . 4 . ' 6 . 5 . ' 4 . 4 6 |
```

Holds the comp through beat 2, then moves the left hand on the 'and' of 3 and lifts the right hand to the octave on the last 16th. The top note is left ringing as the cadence.

## 4. suspense-pulse

```pattern
style: suspense-pulse
card: Cinematic/Keys/suspense-pulse
genre: Cinematic
subgenre: suspense-pulse
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-110
register: MIDI 36..80
keysLH[mono]  : | R . R . ' R . R . ' R . R . ' R . R . |
keysLHVel     : | 5 . 4 . ' 5 . 4 . ' 5 . 4 . ' 5 . 4 . |
keysRH[shell] : | R+b2 . . . ' . . . . ' . . . . ' . . . . |
keysRHVel     : | 4 . . . ' . . . . ' . . . . ' . . . . |
```

Suspense keyboard anchor: a low 8th pulse in one note at a time, and a two-note minor-second dyad struck on beat 1. The dyad is labelled `[shell]` because it is two notes, not a fifth. Setup: muted upright or soft electric piano with the tone rolled off.

```pattern
style: suspense-pulse
card: Cinematic/Keys/suspense-pulse
genre: Cinematic
subgenre: suspense-pulse
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-110
register: MIDI 36..80
keysLH[mono]  : | R . R . ' R . R . ' R . R . ' R . R 5 |
keysLHVel     : | 5 . 4 . ' 5 . 4 . ' 5 . 4 . ' 5 . 4 4 |
keysRH[shell] : | R+b2 . . . ' . . . . ' . . . . ' R+b2 . . . |
keysRHVel     : | 4 . . . ' . . . . ' . . . . ' 4 . . . |
```

Varies verseCell1 in 2 steps: the pulse reaches the fifth on the last 16th and the dyad is re-struck on beat 4. The interval itself does not move.

```pattern
style: suspense-pulse
card: Cinematic/Keys/suspense-pulse
genre: Cinematic
subgenre: suspense-pulse
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-110
register: MIDI 36..80
keysLH[mono]  : | R . R . ' R . R . ' b2 . R . ' b2 . R . |
keysLHVel     : | 5 . 4 . ' 5 . 4 . ' 4 . 5 . ' 4 . 5 . |
keysRH[shell] : | R+b2 . . . ' . . . . ' R+b2 . R+b5 . ' R+b2 . . . |
keysRHVel     : | 4 . . . ' . . . . ' 4 . 4 . ' 4 . . . |
```

Keeps the pulse through beat 2, then creeps to b2 in the left hand while the right-hand dyad moves to a tritone and back. The turn is chromatic, not harmonic.

## 5. action-percussion

```pattern
style: action-percussion
card: Cinematic/Keys/action-percussion
genre: Cinematic
subgenre: action-percussion
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-156
register: MIDI 40..88
keysLH[open5] : | R+5 . . . ' . R+5 . . ' R+5 . . . ' . R+5 . . |
keysLHVel     : | 8 . . . ' . 8 . . ' 8 . . . ' . 7 . . |
keysRH[triad] : | . . . . ' R+3+5 . . . ' . . . . ' R+3+5 . . . |
keysRHVel     : | . . . . ' 8 . . . ' . . . . ' 8 . . . |
```

Action stab cell: short open fifths in the left hand on the kick accents, short triads in the right hand on the snare accents. Setup: bright piano or staccato strings, close and dry.

```pattern
style: action-percussion
card: Cinematic/Keys/action-percussion
genre: Cinematic
subgenre: action-percussion
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-156
register: MIDI 40..88
keysLH[open5] : | R+5 . . . ' . R+5 . . ' R+5 . R+5 . ' . R+5 . . |
keysLHVel     : | 8 . . . ' . 8 . . ' 8 . 7 . ' . 7 . . |
keysRH[triad] : | . . . . ' R+3+5 . . . ' . . . . ' R+3+5 . R+3+5 . |
keysRHVel     : | . . . . ' 8 . . . ' . . . . ' 8 . 7 . |
```

Varies verseCell1 in 2 steps: an extra fifth on the 'and' of 3 and an extra triad on the 'e' of 4, which is the accent a cut point adds.

```pattern
style: action-percussion
card: Cinematic/Keys/action-percussion
genre: Cinematic
subgenre: action-percussion
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-156
register: MIDI 40..88
keysLH[open5] : | R+5 . . . ' . R+5 . . ' R+5 . R+5 . ' R+5 . . . |
keysLHVel     : | 8 . . . ' . 8 . . ' 8 . 7 . ' 7 . . . |
keysRH[triad] : | . . . . ' R+3+5 . . . ' . . . . ' 3+5+8 . . . |
keysRHVel     : | . . . . ' 8 . . . ' . . . . ' 7 . . . |
```

Carries the stabs through beat 3, then turns the right-hand triad to an inversion on beat 4. The last hit is cut, not held, so the next sequence starts clean.

## 6. fantasy-orchestral

```pattern
style: fantasy-orchestral
card: Cinematic/Keys/fantasy-orchestral
genre: Cinematic
subgenre: fantasy-orchestral
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-132
register: MIDI 40..90
keysLH[mono]  : | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ |
keysLHVel     : | 6 . . . ' 4 . . . ' 4 . . . |
keysRH[triad] : | . . . . ' R+3+5 . . . ' R+3+5 . . . |
keysRHVel     : | . . . . ' 5 . . . ' 5 . . . |
```

Waltz keyboard anchor: root on beat 1 in the left hand, a close triad on beats 2 and 3 as the 'pah-pah'. Setup: harp, piano or celesta, light and short.

```pattern
style: fantasy-orchestral
card: Cinematic/Keys/fantasy-orchestral
genre: Cinematic
subgenre: fantasy-orchestral
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-132
register: MIDI 40..90
keysLH[mono]  : | R ~ ~ ~ ' 5 ~ 3 ~ ' 5 ~ ~ ~ |
keysLHVel     : | 6 . . . ' 4 . 4 . ' 4 . . . |
keysRH[triad] : | . . . . ' R+3+5 . . . ' 3+5+8 . . . |
keysRHVel     : | . . . . ' 5 . . . ' 5 . . . |
```

Varies verseCell1 in 2 steps: the left hand takes a third on the 'and' of 2 and the right hand inverts the beat-3 chord, which is the light colour change the B section uses.

```pattern
style: fantasy-orchestral
card: Cinematic/Keys/fantasy-orchestral
genre: Cinematic
subgenre: fantasy-orchestral
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-132
register: MIDI 40..90
keysLH[mono]  : | R ~ ~ ~ ' 5 . 6 . ' b7 . A . |
keysLHVel     : | 6 . . . ' 4 . 4 . ' 5 . 5 . |
keysRH[triad] : | . . . . ' R+3+5 . . . ' 3+5+8 . . . |
keysRHVel     : | . . . . ' 5 . . . ' 5 . . . |
```

Keeps the root and the first answer, then walks 5-6-b7-A through beat 3 into the return. The waltz frame is still felt because beat 1 keeps the root.

## 7. ambient-score

```pattern
style: ambient-score
card: Cinematic/Keys/ambient-score
genre: Cinematic
subgenre: ambient-score
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 56-72
register: MIDI 36..88
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 4 . . . ' . . . . ' . . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel     : | 3 . . . ' . . . . ' . . . . ' . . . . |
```

Ambient chord: an open fifth and a triad struck once and left to ring for the whole bar with the pedal down. Setup: felt piano or warm analog pad.

```pattern
style: ambient-score
card: Cinematic/Keys/ambient-score
genre: Cinematic
subgenre: ambient-score
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 56-72
register: MIDI 36..88
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 4 . . . ' . . . . ' . . . . ' . . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+9 ~ ~ ~ ' ~ ~ ~ ~ |
keysRHVel     : | 3 . . . ' . . . . ' 3 . . . ' . . . . |
```

Varies verseCell1 in 1 step: the right hand re-voices on beat 3 to an add9, which is the only harmonic event in the bar.

```pattern
style: ambient-score
card: Cinematic/Keys/ambient-score
genre: Cinematic
subgenre: ambient-score
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 56-72
register: MIDI 36..88
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel     : | 4 . . . ' . . . . ' 3 . . . ' 3 . . . |
keysRH[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+9 ~ ~ ~ ' 3+5+9 ~ ~ ~ |
keysRHVel     : | 3 . . . ' . . . . ' 3 . . . ' 3 . . . |
```

No fill: the chord is re-struck gently in the second half and left to ring. The last voicing is the one the next texture enters over.

## 8. western-score

```pattern
style: western-score
card: Cinematic/Keys/western-score
genre: Cinematic
subgenre: western-score
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-104
register: MIDI 40..84
keysLH[mono]  : | R ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ |
keysLHVel     : | 6 . . . . . ' 4 . . . . . |
keysRH[triad] : | . . . . . . ' R+3+5 ~ ~ ~ ~ ~ |
keysRHVel     : | . . . . . . ' 5 . . . . . |
```

Western keyboard anchor: root on the heavy beat, fifth on the light beat, and a close triad answering on the light beat. Setup: tack piano, upright or harmonium, dry.

```pattern
style: western-score
card: Cinematic/Keys/western-score
genre: Cinematic
subgenre: western-score
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-104
register: MIDI 40..84
keysLH[mono]  : | R ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ 8 |
keysLHVel     : | 6 . . . . . ' 4 . . . . 5 |
keysRH[triad] : | . . R+3+5 . . . ' R+3+5 ~ ~ ~ ~ ~ |
keysRHVel     : | . . 5 . . . ' 5 . . . . . |
```

Varies verseCell1 in 2 steps: the right hand answers on the third 16th as well as the light beat, and the left hand adds the octave on the last 16th of the bar.

```pattern
style: western-score
card: Cinematic/Keys/western-score
genre: Cinematic
subgenre: western-score
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-104
register: MIDI 40..84
keysLH[mono]  : | R ~ ~ ~ ~ ~ ' 5 . 6 . b7 . |
keysLHVel     : | 6 . . . . . ' 4 . 4 . 5 . |
keysRH[triad] : | . . . . . . ' R+3+5 . 3+5+8 . 3+5+9 . |
keysRHVel     : | . . . . . . ' 5 . 5 . 5 . |
```

Heavy beat holds the root, then the light beat walks 5-6-b7 while the right hand climbs through inversions. The walk is on chord tones, so it stays in period.
