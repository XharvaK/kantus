# Pop / Lead: Pattern Figures

Structure-only idiomatic lead figures for all ten Pop styles, in 4/4 with 16th-note steps and 4+4+4+4 grouping. Real timing and velocity curves are measured separately from real-player performances (see `_datasets/`); these blocks carry rhythm, density and register only.

Lead is a single line: one degree per attack, never a stack. All blocks carry `degrees: key`, so every number is a scale degree of C major (R = C). `.` is a rest, `~` holds the previous note. Each block has a `lead` lane and a `leadVel` lane, groups are separated by `'` and bars by `|`.

## 1. modern-pop

```pattern
style: modern-pop
card: Pop/Lead/modern-pop
genre: Pop
subgenre: modern-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 55..84
degrees: key
lead    : | 6 . . . ' . . R . ' . . 6 . ' . 5 . . |
leadVel : | 6 . . . ' . . 5 . ' . . 6 . ' . 4 . . |
```
Anchor modern pop lead: a two-bar vocal-like hook on 6 and R with a 5 on the 'and' of 2, rests on every other 16th so the line breathes.

```pattern
style: modern-pop
card: Pop/Lead/modern-pop
genre: Pop
subgenre: modern-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 55..84
degrees: key
lead    : | 6 . . . ' . . R . ' . . 6 . ' 3 5 . . |
leadVel : | 6 . . . ' . . 5 . ' . . 6 . ' 5 4 . . |
```
Varies verseCell1 in 1 step: beat 4 moves to 3 for a softer landing before the repeat.

```pattern
style: modern-pop
card: Pop/Lead/modern-pop
genre: Pop
subgenre: modern-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-118
register: MIDI 55..84
degrees: key
lead    : | 6 . . . ' . . R . ' 5 . 6 . ' R 5 2 . |
leadVel : | 6 . . . ' . . 5 . ' 5 . 4 . ' 6 4 5 . |
```
Beats 1 and 2 keep the hook; beat 3 falls to 5, and beats 4 and the 'and' of 4 answer R and 2 up into the next bar.

### modern-pop: 8-bar test charts

```pattern
style: modern-pop
card: Pop/Lead/modern-pop
genre: Pop
subgenre: modern-pop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
degrees: key
lead    : | 6 . . . ' . . R . ' . . 6 . ' . 5 . . | 6 . . . ' . . R . ' . . 6 . ' . 5 . . | 6 . . . ' . . R . ' 3 . 6 . ' 5 5 . . | 6 . . . ' . . R . ' . . 6 . ' . 5 2 . | 6 . . . ' . . R . ' . . 6 . ' . 5 . . | 6 . . . ' . . R . ' . . 6 . ' . 5 . . | 6 . . . ' . . R . ' 2 . 6 . ' 4 5 . . | 6 . . . ' . . R . ' 3 . 5 . ' 2 5 R . |
leadVel : | 6 . . . ' . . 5 . ' . . 6 . ' . 4 . . | 6 . . . ' . . 5 . ' . . 6 . ' . 4 . . | 6 . . . ' . . 5 . ' 6 . 6 . ' 5 4 . . | 6 . . . ' . . 5 . ' . . 6 . ' . 4 4 . | 6 . . . ' . . 5 . ' . . 6 . ' . 4 . . | 6 . . . ' . . 5 . ' . . 6 . ' . 4 . . | 6 . . . ' . . 5 . ' 5 . 6 . ' 5 4 . . | 6 . . . ' . . 5 . ' 6 . 6 . ' 5 4 6 . |
```
Verse8 over | Am | F | C | G | Am | F | Dm7 | G |. Bars 1, 2, 5 and 6 are identical. Bar 3 (C) moves to 3 on beat 3 and 5 on beat 4 (2 steps). Bar 4 answers on 2 at the 'and' of 4 (1 step). Bar 7 (Dm7) moves to 2 on beat 3 and 4 on beat 4 (2 steps). Bar 8 sets 3 on beat 3, 5 on the 'and' of 3, 2 on beat 4 and R on the 'and' of 4 (4 steps).

```pattern
style: modern-pop
card: Pop/Lead/modern-pop
genre: Pop
subgenre: modern-pop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | C | G | Am | F | C | G | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 57..86
degrees: key
lead    : | 5 . . 6 ' . 5 . . ' 5 . . 6 ' . 2 . . | 5 . . 6 ' . 5 . . ' 5 . . 6 ' . 2 . . | 5 . . 6 ' . 5 . . ' 6 . . 6 ' R 2 . . | 5 . . 6 ' . 5 . . ' 5 . . 6 ' . 2 R . | 5 . . 6 ' . 5 . . ' 5 . . 6 ' . 2 . . | 5 . . 6 ' . 5 . . ' 5 . . 6 ' . 2 . . | 5 . . 6 ' . 5 . . ' R . . 6 ' 4 2 . . | 5 . . 6 ' . 5 . . ' 6 . R 6 ' 5 2 2 R |
leadVel : | 7 . . 5 ' . 5 . . ' 7 . . 5 ' . 5 . . | 7 . . 5 ' . 5 . . ' 7 . . 5 ' . 5 . . | 7 . . 5 ' . 5 . . ' 7 . . 5 ' 5 5 . . | 7 . . 5 ' . 5 . . ' 7 . . 5 ' . 5 5 . | 7 . . 5 ' . 5 . . ' 7 . . 5 ' . 5 . . | 7 . . 5 ' . 5 . . ' 7 . . 5 ' . 5 . . | 7 . . 5 ' . 5 . . ' 7 . . 5 ' 5 5 . . | 7 . . 5 ' . 5 . . ' 7 . 6 5 ' 7 5 6 5 |
```
Chorus8 over | C | G | Am | F | C | G | F | G |. The hook moves up into a shout on 5 and 2 with 6 as colour, denser and higher than the verse (about 1.5 times the total velocity). Bars 1, 2, 5 and 6 are identical. Bar 3 (Am) moves to 6 on beat 3 and R on beat 4 (2 steps). Bar 4 answers R at the 'and' of 4 (1 step). Bar 7 (F) moves to R on beat 3 and 4 on beat 4 (2 steps). Bar 8 sets 6 on beat 3, R on the 'and' of 3, 5 on beat 4, 2 on the 'and' of 4 and R on the 'a' of 4 (5 steps).

## 2. 80s-pop

```pattern
style: 80s-pop
card: Pop/Lead/80s-pop
genre: Pop
subgenre: 80s-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 57..86
degrees: key
lead    : | 5 . 6 . ' . 5 . . ' 8 . 5 . ' . 6 . . |
leadVel : | 7 . 5 . ' . 5 . . ' 6 . 5 . ' . 5 . . |
```
Anchor 80s pop lead: a syncopated phrase on 5, 6 and the octave, hitting beat 1, the 'and' of 1, the 'e' of 2, beat 3, the 'and' of 3 and the 'e' of 4.

```pattern
style: 80s-pop
card: Pop/Lead/80s-pop
genre: Pop
subgenre: 80s-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 57..86
degrees: key
lead    : | 5 . 6 . ' . 5 . . ' 8 . 5 . ' 9 6 . . |
leadVel : | 7 . 5 . ' . 5 . . ' 6 . 5 . ' 6 5 . . |
```
Varies verseCell1 in 1 step: the beat-4 note rises to 9 for the chorus lift.

```pattern
style: 80s-pop
card: Pop/Lead/80s-pop
genre: Pop
subgenre: 80s-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 57..86
degrees: key
lead    : | 5 . 6 . ' . 5 . . ' 9 . 5 . ' 6 6 5 . |
leadVel : | 7 . 5 . ' . 5 . . ' 7 . 5 . ' 6 5 5 . |
```
Beats 1 and 2 keep the phrase; beats 3 and 4 climb 9, 5, 6 and 5, pulling into the next section.

## 3. dance-pop

```pattern
style: dance-pop
card: Pop/Lead/dance-pop
genre: Pop
subgenre: dance-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 55..82
degrees: key
lead    : | R . . R ' . . 5 . ' R . . R ' . 2 . . |
leadVel : | 6 . . 5 ' . . 5 . ' 6 . . 5 ' . 4 . . |
```
Anchor dance pop lead: a filtered pluck hook on R and 5, hitting beat 1, the 'a' of 1, the 'and' of 2, beat 3 and the 'a' of 3, with rests in between so the hook reads as a bounce.

```pattern
style: dance-pop
card: Pop/Lead/dance-pop
genre: Pop
subgenre: dance-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 55..82
degrees: key
lead    : | R . . R ' . . 5 . ' R . 6 R ' . 2 . . |
leadVel : | 6 . . 5 ' . . 5 . ' 6 . 5 5 ' . 4 . . |
```
Varies verseCell1 in 1 step: the 'and' of 3 answers on 6.

```pattern
style: dance-pop
card: Pop/Lead/dance-pop
genre: Pop
subgenre: dance-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 55..82
degrees: key
lead    : | R . . R ' . . 5 . ' 5 . 5 R ' 8 2 5 . |
leadVel : | 6 . . 5 ' . . 5 . ' 6 . 5 5 ' 6 4 5 . |
```
Beats 1 and 2 keep the hook; beats 3 and 4 climb 5, 5, 8 and 5 into the drop.

## 4. synth-pop

```pattern
style: synth-pop
card: Pop/Lead/synth-pop
genre: Pop
subgenre: synth-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 50..79
degrees: key
lead    : | 5 ~ ~ ~ ' . . . . ' 6 ~ ~ ~ ' . . . . |
leadVel : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Anchor synth pop lead: a sustained analog line holding 5 for a beat and 6 for a beat, with a slow attack and no vibrato.

```pattern
style: synth-pop
card: Pop/Lead/synth-pop
genre: Pop
subgenre: synth-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 50..79
degrees: key
lead    : | 5 ~ ~ ~ ' . . . . ' 6 ~ ~ ~ ' 5 . . . |
leadVel : | 6 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: beat 4 drops to 5 instead of holding 6.

```pattern
style: synth-pop
card: Pop/Lead/synth-pop
genre: Pop
subgenre: synth-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 50..79
degrees: key
lead    : | 5 ~ ~ ~ ' . . . . ' 3 ~ 5 ~ ' 5 . 2 . |
leadVel : | 6 . . . ' . . . . ' 5 . 4 . ' 5 . 4 . |
```
Beats 1 and 2 keep the first hold; beats 3 and 4 move 3, 5, 5 and 2 under the pad.

## 5. indie-pop

```pattern
style: indie-pop
card: Pop/Lead/indie-pop
genre: Pop
subgenre: indie-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-136
register: MIDI 55..84
degrees: key
lead    : | 6 . 5 . ' . . R . ' . . 6 . ' . 5 . . |
leadVel : | 6 . 5 . ' . . 5 . ' . . 6 . ' . 5 . . |
```
Anchor indie pop lead: a jangly hook on 6, 5 and R, played on beat 1, the 'and' of 1, the 'and' of 2, the 'and' of 3 and the 'and' of 4 with a clean, dry attack.

```pattern
style: indie-pop
card: Pop/Lead/indie-pop
genre: Pop
subgenre: indie-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-136
register: MIDI 55..84
degrees: key
lead    : | 6 . 5 . ' . . R . ' . . 3 . ' . 5 . . |
leadVel : | 6 . 5 . ' . . 5 . ' . . 5 . ' . 5 . . |
```
Varies verseCell1 in 1 step: the 'and' of 3 answers on 3.

```pattern
style: indie-pop
card: Pop/Lead/indie-pop
genre: Pop
subgenre: indie-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-136
register: MIDI 55..84
degrees: key
lead    : | 6 . 5 . ' . . R . ' 5 . 6 . ' 8 5 2 . |
leadVel : | 6 . 5 . ' . . 5 . ' 5 . 5 . ' 6 5 5 . |
```
Beats 1 and 2 keep the hook; beats 3 and 4 climb 5, 6, 8 and 2 into the chorus.

## 6. acoustic-pop

```pattern
style: acoustic-pop
card: Pop/Lead/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-112
register: MIDI 52..79
degrees: key
lead    : | R ~ ~ . ' . 5 ~ ~ ' . . 6 ~ ' . . . . |
leadVel : | 5 . . . ' . 4 . . ' . . 4 . ' . . . . |
```
Anchor acoustic pop lead: a soft sung hook holding R for a beat and 5 for a beat, with 6 as the only colour and rests between phrases.

```pattern
style: acoustic-pop
card: Pop/Lead/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-112
register: MIDI 52..79
degrees: key
lead    : | R ~ ~ . ' . 5 ~ ~ ' . . 6 ~ ' 5 . . . |
leadVel : | 5 . . . ' . 4 . . ' . . 4 . ' 4 . . . |
```
Varies verseCell1 in 1 step: the last phrase starts on 5 instead of resting.

```pattern
style: acoustic-pop
card: Pop/Lead/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-112
register: MIDI 52..79
degrees: key
lead    : | R ~ ~ . ' . 5 ~ ~ ' 5 . 9 ~ ' 8 . 5 . |
leadVel : | 5 . . . ' . 4 . . ' 5 . 4 . ' 5 . 4 . |
```
Beats 1 and 2 keep the phrase; beats 3 and 4 walk 5, 9, 8 and 5.

## 7. power-ballad

```pattern
style: power-ballad
card: Pop/Lead/power-ballad
genre: Pop
subgenre: power-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-82
register: MIDI 48..79
degrees: key
lead    : | 5 ~ ~ ~ ' ~ ~ ~ ~ ' 6 ~ ~ ~ ' ~ ~ ~ ~ |
leadVel : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Anchor power ballad lead: a soaring line holding 5 for a full beat and 6 for a full beat, each note sustained with slow vibrato.

```pattern
style: power-ballad
card: Pop/Lead/power-ballad
genre: Pop
subgenre: power-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-82
register: MIDI 48..79
degrees: key
lead    : | 5 ~ ~ ~ ' ~ ~ ~ ~ ' 3 ~ ~ ~ ' ~ ~ ~ ~ |
leadVel : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second half drops to 3 under the verse lyric.

```pattern
style: power-ballad
card: Pop/Lead/power-ballad
genre: Pop
subgenre: power-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-82
register: MIDI 48..79
degrees: key
lead    : | 5 ~ ~ ~ ' ~ ~ ~ ~ ' 3 ~ ~ ~ ' 5 ~ ~ ~ |
leadVel : | 6 . . . ' . . . . ' 5 . . . ' 6 . . . |
```
Beats 1 and 2 keep the long 5; beats 3 and 4 drop to 3 and rise again to 5 for the chorus.

## 8. k-pop

```pattern
style: k-pop
card: Pop/Lead/k-pop
genre: Pop
subgenre: k-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-124
register: MIDI 56..86
degrees: key
lead    : | R . 5 . ' . 6 . . ' R . 5 . ' . 2 . . |
leadVel : | 7 . 6 . ' . 5 . . ' 7 . 6 . ' . 5 . . |
```
Anchor K pop lead: a bright topline hook on R, 5 and 6, hitting beat 1, the 'and' of 1, the 'e' of 2, beat 3, the 'and' of 3 and the 'and' of 4.

```pattern
style: k-pop
card: Pop/Lead/k-pop
genre: Pop
subgenre: k-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-124
register: MIDI 56..86
degrees: key
lead    : | R . 5 . ' . 6 . . ' R . 3 . ' . 2 . . |
leadVel : | 7 . 6 . ' . 5 . . ' 7 . 6 . ' . 5 . . |
```
Varies verseCell1 in 1 step: the 'and' of 3 answers on 3.

```pattern
style: k-pop
card: Pop/Lead/k-pop
genre: Pop
subgenre: k-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-124
register: MIDI 56..86
degrees: key
lead    : | R . 5 . ' . 6 . . ' 5 . 6 . ' 8 2 5 . |
leadVel : | 7 . 6 . ' . 5 . . ' 7 . 5 . ' 6 5 5 . |
```
Beats 1 and 2 keep the hook; beats 3 and 4 climb 5, 6, 8 and 5 into the chorus.

## 9. j-pop

```pattern
style: j-pop
card: Pop/Lead/j-pop
genre: Pop
subgenre: j-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-160
register: MIDI 55..86
degrees: key
lead    : | 5 6 R 5 ' 6 . 5 . ' 8 6 5 R ' 6 . 5 . |
leadVel : | 7 5 6 5 ' 5 . 5 . ' 7 5 6 5 ' 5 . 5 . |
```
Anchor J pop lead: a busy 16th hook running 5, 6, R, 5 on beat 1, 6 and 5 on beat 2, 8, 6, 5, R on beat 3 and 6 and 5 on beat 4.

```pattern
style: j-pop
card: Pop/Lead/j-pop
genre: Pop
subgenre: j-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-160
register: MIDI 55..86
degrees: key
lead    : | 5 6 R 5 ' 6 . 5 . ' 8 6 3 R ' 6 . 5 . |
leadVel : | 7 5 6 5 ' 5 . 5 . ' 7 5 6 5 ' 5 . 5 . |
```
Varies verseCell1 in 1 step: the 'and' of 3 takes 3 instead of 5 for a darker turn.

```pattern
style: j-pop
card: Pop/Lead/j-pop
genre: Pop
subgenre: j-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-160
register: MIDI 55..86
degrees: key
lead    : | 5 6 R 5 ' 6 . 5 . ' 9 6 6 R ' 5 . R . |
leadVel : | 7 5 6 5 ' 5 . 5 . ' 7 5 5 5 ' 6 . 5 . |
```
Beats 1 and 2 keep the run; beats 3 and 4 climb 9, 6, 5 and R.

## 10. city-pop

```pattern
style: city-pop
card: Pop/Lead/city-pop
genre: Pop
subgenre: city-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 54..84
degrees: key
lead    : | 6 . 5 . ' . . R . ' . . 6 . ' . 2 . . |
leadVel : | 6 . 5 . ' . . 5 . ' . . 6 . ' . 5 . . |
```
Anchor city pop lead: a smooth hook on 6, 5 and R, played on beat 1, the 'and' of 1, the 'and' of 2, the 'and' of 3 and the 'and' of 4 with a soft attack and a slide into the long note.

```pattern
style: city-pop
card: Pop/Lead/city-pop
genre: Pop
subgenre: city-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 54..84
degrees: key
lead    : | 6 . 5 . ' . . R . ' . . 6 . ' 4 2 . . |
leadVel : | 6 . 5 . ' . . 5 . ' . . 6 . ' 5 5 . . |
```
Varies verseCell1 in 1 step: beat 4 takes 4 as a passing tone.

```pattern
style: city-pop
card: Pop/Lead/city-pop
genre: Pop
subgenre: city-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 54..84
degrees: key
lead    : | 6 . 5 . ' . . R . ' 5 . 6 . ' A 2 R . |
leadVel : | 6 . 5 . ' . . 5 . ' 5 . 5 . ' 4 5 5 . |
```
Beats 1 and 2 keep the hook; beat 3 falls to 5, then 6, a chromatic approach A on beat 4 and R on the 'and' of 4 into the next chord.
