# Disco-Dance / Bass: Pattern Figures

Structure-only idiomatic bass figures for all seven Disco-Dance styles. Real timing and velocity feel come from recorded performances (see `_datasets/`); these blocks carry pitch choice, placement and note length only.

## 1. disco (Kantus id: `discoOctave`)

```pattern
style: discoOctave
card: Disco-Dance/Bass/disco
genre: Disco-Dance
subgenre: disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 28..55
bass    : | R ~ 8 . ' R ~ 8 . ' R ~ 8 . ' R 5 8 . |
bassVel : | 9 . 7 . ' 8 . 7 . ' 9 . 7 . ' 8 6 7 . |
```
The octave pump: the root holds through each beat and the octave answers on the 'and', with a fifth and octave turn in the last beat.

```pattern
style: discoOctave
card: Disco-Dance/Bass/disco
genre: Disco-Dance
subgenre: disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 28..55
bass    : | R ~ 8 . ' R x 8 . ' R ~ 8 5 ' R 5 8 . |
bassVel : | 9 . 7 . ' 8 4 7 . ' 9 . 7 6 ' 8 6 7 . |
```
Varies verseCell1 in 2 steps: adds a muted dead note on the 'and' of 2 and a fifth pickup on the 'a' of 3.

```pattern
style: discoOctave
card: Disco-Dance/Bass/disco
genre: Disco-Dance
subgenre: disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 28..55
bass    : | R ~ 8 . ' R ~ 8 . ' 5 . 6 . ' b7 . 7 A |
bassVel : | 9 . 7 . ' 8 . 7 . ' 7 . 7 . ' 7 . 7 8 |
```
Holds the pump in beats 1 and 2, then turns in the last 2 beats with a fifth, sixth, flat seventh and chromatic approach into the next root.

```pattern
style: discoOctave
card: Disco-Dance/Bass/disco
genre: Disco-Dance
subgenre: disco
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Dm9 | Am7 | Dm9 | Fmaj7 | G7 | Am7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass: R ~ 8 . ' R ~ 8 . ' R ~ 8 . ' R 5 8 . | R ~ 8 . ' R ~ 8 . ' R ~ 8 . ' R 5 8 . | R ~ 8 . ' R ~ 8 . ' R ~ 8 5 ' R 5 8 A | R ~ 8 . ' R ~ 8 . ' R ~ 8 . ' R 5 8 A | R ~ 8 . ' R ~ 8 . ' R ~ 8 . ' R 5 8 . | R ~ 8 . ' R ~ 8 . ' R ~ 8 . ' R 5 8 . | R ~ 8 . ' R 5 8 . ' R ~ 8 . ' R b7 b7 . | R ~ 8 . ' R ~ 8 . ' R 5 6 b7 ' b7 8 5 A |
bassVel : | 9 . 7 . ' 8 . 7 . ' 9 . 7 . ' 8 6 7 . | 9 . 7 . ' 8 . 7 . ' 9 . 7 . ' 8 6 7 . | 9 . 7 . ' 8 . 7 . ' 9 . 7 6 ' 8 6 7 8 | 9 . 7 . ' 8 . 7 . ' 9 . 7 . ' 8 6 7 8 | 9 . 7 . ' 8 . 7 . ' 9 . 7 . ' 8 6 7 . | 9 . 7 . ' 8 . 7 . ' 9 . 7 . ' 8 6 7 . | 9 . 7 . ' 8 6 7 . ' 9 . 7 . ' 8 7 7 . | 9 . 7 . ' 8 . 7 . ' 9 6 6 7 ' 7 8 6 8 |```
Bars 1, 2, 5 and 6 hold the octave pump; bar 3 adds a fifth on the 'a' of 3 and a chromatic approach on the last 16th (2 steps); bar 4 turns in its last beat with the fifth and the approach (1 step); bar 7 moves the last beat to flat seventh and seventh (2 steps); bar 8 runs a two-beat 5-6-b7-7-8-5-A fill into the chorus.

```pattern
style: discoOctave
card: Disco-Dance/Bass/disco
genre: Disco-Dance
subgenre: disco
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Fmaj7 | Cmaj7 | G7 | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass: R ~ 8 . ' R 8 5 . ' R ~ 8 . ' R 8 5 A | R ~ 8 . ' R 8 5 . ' R ~ 8 . ' R 8 5 A | R ~ 8 . ' R 8 5 . ' R ~ 8 5 ' R 8 5 7 | R ~ 8 . ' R 8 5 . ' R ~ 8 . ' R 8 6 A | R ~ 8 . ' R 8 5 . ' R ~ 8 . ' R 8 5 A | R ~ 8 . ' R 8 5 . ' R ~ 8 . ' R 8 5 A | R ~ 8 . ' R R 5 . ' R 5 8 . ' R 8 5 A | R ~ 8 . ' R 8 5 . ' R 5 6 b7 ' b7 8 5 A |
bassVel : | 9 . 7 . ' 8 7 6 . ' 9 . 7 . ' 8 7 6 8 | 9 . 7 . ' 8 7 6 . ' 9 . 7 . ' 8 7 6 8 | 9 . 7 . ' 8 7 6 . ' 9 . 7 6 ' 8 7 6 7 | 9 . 7 . ' 8 7 6 . ' 9 . 7 . ' 8 7 6 8 | 9 . 7 . ' 8 7 6 . ' 9 . 7 . ' 8 7 6 8 | 9 . 7 . ' 8 7 6 . ' 9 . 7 . ' 8 7 6 8 | 9 . 7 . ' 8 7 6 . ' 9 7 7 . ' 8 7 6 8 | 9 . 7 . ' 8 7 6 . ' 9 6 6 7 ' 7 8 6 8 |```
Chorus8 lifts over verse8 with octave pops on the 'and' of every beat, a fifth under the octave, and higher velocity; bar 3 adds a fifth and moves the last note to flat seventh (2 steps), bar 4 turns in its last beat with a sixth (1 step), bar 7 doubles the root on the 'e' of 2 and adds a fifth on the 'e' of 3 (2 steps), bar 8 runs the two-beat fill into the next section.

## 2. philly-disco

```pattern
style: philly-disco
card: Disco-Dance/Bass/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 28..55
bass    : | R . 5 . ' 8 . 5 . ' R . 3 . ' 5 . 6 . |
bassVel : | 8 . 6 . ' 7 . 6 . ' 8 . 6 . ' 6 . 6 . |
```
The rolling Philly line: root on beat 1, fifth on the 'and', octave on beat 2, fifth again, then the third and a sixth as the bar turns.

```pattern
style: philly-disco
card: Disco-Dance/Bass/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 28..55
bass    : | R . 5 . ' 8 . 3 . ' R . 3 . ' 5 . b7 . |
bassVel : | 8 . 6 . ' 7 . 6 . ' 8 . 6 . ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: moves the fifth on the 'and' of 2 to the third and the sixth in the last beat to the flat seventh.

```pattern
style: philly-disco
card: Disco-Dance/Bass/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 28..55
bass    : | R . 5 . ' 8 . 5 . ' R . 3 . ' 5 6 b7 7 |
bassVel : | 8 . 6 . ' 7 . 6 . ' 8 . 6 . ' 6 6 6 7 |
```
Keeps the roll in beats 1 and 2, then turns in the last 2 beats with a stepwise 5-6-b7-7 climb into the next chord.

## 3. hi-nrg

```pattern
style: hi-nrg
card: Disco-Dance/Bass/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 28..55
bass    : | R . 8 . ' R . 8 . ' R . 8 . ' R . 8 5 |
bassVel : | 9 . 7 . ' 8 . 7 . ' 9 . 7 . ' 8 . 8 6 |
```
The straight octave pump: root on the beat, octave on the offbeat, repeated without a rest, with a fifth in the last 16th.

```pattern
style: hi-nrg
card: Disco-Dance/Bass/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 28..55
bass    : | R . 8 5 ' R . 8 . ' R . 8 5 ' R . 8 5 |
bassVel : | 9 . 7 6 ' 8 . 7 . ' 9 . 7 6 ' 8 . 8 6 |
```
Varies verseCell1 in 2 steps: adds a fifth on the 'a' of 1 and on the 'a' of 3.

```pattern
style: hi-nrg
card: Disco-Dance/Bass/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 28..55
bass    : | R . 8 . ' R . 8 . ' 5 . 6 . ' b7 . 8 A |
bassVel : | 9 . 7 . ' 8 . 7 . ' 7 . 7 . ' 7 . 8 8 |
```
Holds the pump in beats 1 and 2, then climbs 5-6-b7-8-A in the last 2 beats into the chorus.

## 4. italo-disco

```pattern
style: italo-disco
card: Disco-Dance/Bass/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 28..55
bass    : | R ~ . 8 ' . 8 R . ' R ~ . 8 ' . 5 8 . |
bassVel : | 9 . . 7 ' . 7 8 . ' 9 . . 7 ' . 6 7 . |
```
The syncopated Italo figure: the root holds, the octave answers late on the 'a' of 1 and the 'e' of 2, and the second root falls on the 'and' of 2.

```pattern
style: italo-disco
card: Disco-Dance/Bass/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 28..55
bass    : | R ~ . 8 ' . 5 R . ' R ~ . 8 ' . b7 8 . |
bassVel : | 9 . . 7 ' . 6 8 . ' 9 . . 7 ' . 6 7 . |
```
Varies verseCell1 in 2 steps: moves the 'e' of 2 octave to the fifth and adds a flat seventh before the last octave.

```pattern
style: italo-disco
card: Disco-Dance/Bass/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 28..55
bass    : | R ~ . 8 ' . 8 R . ' 5 . 6 . ' b7 . 7 A |
bassVel : | 9 . . 7 ' . 7 8 . ' 7 . 7 . ' 7 . 7 8 |
```
Holds the syncopated figure in beats 1 and 2, then runs 5-6-b7-7-A in the last 2 beats into the next section.

## 5. eurodance

```pattern
style: eurodance
card: Disco-Dance/Bass/eurodance
genre: Disco-Dance
subgenre: eurodance
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 28..55
bass    : | . . R . ' . . R . ' . . R . ' . . 8 . |
bassVel : | . . 8 . ' . . 8 . ' . . 8 . ' . . 7 . |
```
The offbeat pump: one short root on every 'and', never on the kick, with the octave on the last offbeat of the bar.

```pattern
style: eurodance
card: Disco-Dance/Bass/eurodance
genre: Disco-Dance
subgenre: eurodance
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 28..55
bass    : | . 8 R . ' . . R . ' . . R . ' . b7 8 . |
bassVel : | . 7 8 . ' . . 8 . ' . . 8 . ' . 6 7 . |
```
Varies verseCell1 in 2 steps: adds a 16th octave pickup before the first root and a flat seventh before the last octave.

```pattern
style: eurodance
card: Disco-Dance/Bass/eurodance
genre: Disco-Dance
subgenre: eurodance
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 28..55
bass    : | . . R . ' . . R . ' . 8 R . ' . b7 8 A |
bassVel : | . . 8 . ' . . 8 . ' . 7 8 . ' . 6 7 8 |
```
Keeps the offbeat pump in beats 1 and 2, then adds an octave and a flat seventh climb with a chromatic approach in the last 2 beats.

## 6. nu-disco

```pattern
style: nu-disco
card: Disco-Dance/Bass/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 28..55
bass    : | R ~ x . ' . 8 . 5 ' R ~ x . ' . 8 5 . |
bassVel : | 9 . 4 . ' . 7 . 6 ' 8 . 4 . ' . 7 6 . |
```
A played nu-disco line: root and dead note on beat 1, an octave and fifth across beat 2, the root and dead note again on beat 3, and a fifth and octave at the end.

```pattern
style: nu-disco
card: Disco-Dance/Bass/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 28..55
bass    : | R ~ x . ' . 8 . 5 ' R ~ x 8 ' . 8 5 A |
bassVel : | 9 . 4 . ' . 7 . 6 ' 8 . 4 7 ' . 7 6 8 |
```
Varies verseCell1 in 2 steps: adds an octave on the 'a' of 3 and a chromatic approach on the last 16th.

```pattern
style: nu-disco
card: Disco-Dance/Bass/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 28..55
bass    : | R ~ x . ' . 8 . 5 ' R 5 6 b7 ' 7 8 A . |
bassVel : | 9 . 4 . ' . 7 . 6 ' 7 6 6 7 ' 7 8 8 . |
```
Keeps the played groove in beats 1 and 2, then walks 5-6-b7-7-8-A in the last 2 beats with the dead note on the final 16th.

## 7. french-touch

```pattern
style: french-touch
card: Disco-Dance/Bass/french-touch
genre: Disco-Dance
subgenre: french-touch
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 28..55
bass    : | R ~ 8 . ' R ~ 8 . ' R ~ 8 . ' R ~ 8 . |
bassVel : | 9 . 7 . ' 8 . 7 . ' 9 . 7 . ' 8 . 7 . |
```
The filtered loop: root and octave, one pair per beat, repeated without variation so the filter can do the work.

```pattern
style: french-touch
card: Disco-Dance/Bass/french-touch
genre: Disco-Dance
subgenre: french-touch
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 28..55
bass    : | R ~ 8 . ' R x 8 . ' R ~ 8 5 ' R ~ 8 . |
bassVel : | 9 . 7 . ' 8 4 7 . ' 9 . 7 6 ' 8 . 7 . |
```
Varies verseCell1 in 2 steps: adds a gated dead note on the 'and' of 2 and a fifth on the 'a' of 3.

```pattern
style: french-touch
card: Disco-Dance/Bass/french-touch
genre: Disco-Dance
subgenre: french-touch
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 28..55
bass    : | R ~ 8 . ' R ~ 8 . ' R ~ 5 . ' b7 . 8 A |
bassVel : | 9 . 7 . ' 8 . 7 . ' 8 . 6 . ' 7 . 8 8 |
```
Keeps the loop in beats 1 and 2, then a short 5-b7-8-A turn in the last 2 beats before the filter opens.
