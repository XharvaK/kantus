# Funk / Lead: Pattern Figures

Structure-only idiomatic lead-line figures for all seven Funk styles. `degrees: key` makes every token relative to the key tonic (E in the test charts), and the velocity lanes are structural, not measured. Timing feel comes from recorded performances (see `_datasets/`).


```pattern
style: 70s-funk
card: Funk/Lead/70s-funk
genre: Funk
subgenre: 70s-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 52..84
degrees: key
lead    : | R . b3 . ' 4 . b3 . ' R ~ ~ ~ ' b7 . R . |
leadVel : | 7 . 6 . ' 7 . 6 . ' 7 . . . ' 6 . 7 . |
```
Short vocal-like phrase in E dorian: root, flat third, fourth, back to the flat third, a held root, then a flat-seventh answer and a root. Every phrase leaves a rest after it.

```pattern
style: 70s-funk
card: Funk/Lead/70s-funk
genre: Funk
subgenre: 70s-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 52..84
degrees: key
lead    : | R . b3 b3 ' 4 . b3 . ' R ~ ~ ~ ' 5 . R . |
leadVel : | 7 . 6 5 ' 7 . 6 . ' 7 . . . ' 6 . 7 . |
```
Varies verseCell1 in 2 steps: the 'a' of 1 repeats the flat third as a soft echo and the flat seventh on beat 4 becomes the fifth.

```pattern
style: 70s-funk
card: Funk/Lead/70s-funk
genre: Funk
subgenre: 70s-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 52..84
degrees: key
lead    : | R . b3 . ' 4 . b3 . ' b3 . 4 . ' 5 . b7 R |
leadVel : | 7 . 6 . ' 7 . 6 . ' 6 . 7 . ' 7 . 6 8 |
```
Keeps the phrase in beats 1 and 2, then turns in the last 2 beats with a flat third, a fourth, a fifth and a flat seventh that climbs back to the root.

```pattern
style: 70s-funk
card: Funk/Lead/70s-funk
genre: Funk
subgenre: 70s-funk
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Em9 | Em9 | Em9 | Em9 | A13 | A13 | Em9 | B7#9 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..84
degrees: key
lead    : | R . 2 . ' 4 . 5 . ' 6 . 4 . ' R . 2 . | R . 2 . ' 4 . 5 . ' 6 . 4 . ' R . 2 . | R . 2 b3 ' 4 . 5 . ' 6 . 4 b3 ' R . 2 . | R . 2 . ' 4 . 5 . ' 6 . 4 . ' 4 . b3 R | R . 2 . ' 4 . 5 . ' 6 . 4 . ' R . 2 . | R . 2 . ' 4 . 5 . ' 6 . 4 . ' R . 2 . | R . 2 . ' 4 . 5 . ' 6 b3 4 . ' R . 5 . | R . 2 . ' 4 . 5 . ' 5 . b7 . ' R 2 4 5 |
leadVel : | 7 . 6 . ' 8 . 7 . ' 8 . 7 . ' 7 . 6 . | 7 . 6 . ' 8 . 7 . ' 8 . 7 . ' 7 . 6 . | 7 . 6 5 ' 8 . 7 . ' 8 . 7 6 ' 7 . 6 . | 7 . 6 . ' 8 . 7 . ' 8 . 7 . ' 8 . 7 9 | 7 . 6 . ' 8 . 7 . ' 8 . 7 . ' 7 . 6 . | 7 . 6 . ' 8 . 7 . ' 8 . 7 . ' 7 . 6 . | 7 . 6 . ' 8 . 7 . ' 8 6 7 . ' 7 . 8 . | 7 . 6 . ' 8 . 7 . ' 8 . 8 . ' 9 8 9 9 |
```
Bars 1, 2, 5 and 6 are the identical E dorian phrase built from root, second, fourth, fifth and sixth, so it sits over both Em9 and A13; bar 3 adds a flat third on the 'a' of 1 and another on the 'a' of 3 (2 steps); bar 4 turns the last beat into a fourth, flat third and root (3 steps, all in the last beat); bar 7 adds a flat third on the 'e' of 3 and a fifth on the 'e' of 4 (2 steps); bar 8 answers the dominant with a fifth, flat seventh, root, second, fourth and fifth (5 steps) into the chorus.

```pattern
style: 70s-funk
card: Funk/Lead/70s-funk
genre: Funk
subgenre: 70s-funk
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Em9 | A13 | Em9 | A13 | Em9 | A13 | B7#9 | B7#9 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..84
degrees: key
lead    : | R 2 4 . ' 5 4 2 . ' R 2 4 . ' 5 . R . | R 2 4 . ' 5 4 2 . ' R 2 4 . ' 5 . R . | R 2 4 b3 ' 5 4 2 . ' R 2 4 . ' 5 b3 R . | R 2 4 . ' 5 4 2 . ' R 2 4 . ' 2 4 R . | R 2 4 . ' 5 4 2 . ' R 2 4 . ' 5 . R . | R 2 4 . ' 5 4 2 . ' R 2 4 . ' 5 . R . | R 2 4 . ' 5 b7 2 . ' R 2 4 . ' 5 7 R . | R 2 4 . ' 5 4 2 . ' 5 . b7 . ' R 2 4 5 |
leadVel : | 8 6 7 . ' 8 6 6 . ' 8 6 7 . ' 8 . 7 . | 8 6 7 . ' 8 6 6 . ' 8 6 7 . ' 8 . 7 . | 8 6 7 6 ' 8 6 6 . ' 8 6 7 . ' 8 6 7 . | 8 6 7 . ' 8 6 6 . ' 8 6 7 . ' 7 6 7 . | 8 6 7 . ' 8 6 6 . ' 8 6 7 . ' 8 . 7 . | 8 6 7 . ' 8 6 6 . ' 8 6 7 . ' 8 . 7 . | 8 6 7 . ' 8 8 6 . ' 8 6 7 . ' 8 8 7 . | 8 6 7 . ' 8 6 6 . ' 9 . 8 . ' 9 8 9 9 |
```
Chorus doubles the phrase to 16th motion and lifts every accent; bar 3 adds a flat third on the 'a' of 1 and a flat third pickup on the 'e' of 4 (2 steps); bar 4 turns the last beat into a second and fourth leading into the root (2 steps, in the last beat); bar 7 swaps the 'e' of 2 and the 'e' of 4 to flat seventh and major seventh over B7#9 (2 steps); bar 8 runs a fifth, flat seventh, root, second, fourth and fifth through beats 3 and 4 (7 steps) into the next section.

```pattern
style: p-funk
card: Funk/Lead/p-funk
genre: Funk
subgenre: p-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-110
register: MIDI 52..84
degrees: key
lead    : | R ~ ~ ~ ' . . b3 ~ ' ~ ~ . . ' 4 . . . |
leadVel : | 7 . . . ' . . 6 . ' . . . . ' 6 . . . |
```
Long wah lead note on the root for two beats, a flat-third answer held on the 'and' of 2, then a fourth on beat 4; the rests are as important as the notes.

```pattern
style: p-funk
card: Funk/Lead/p-funk
genre: Funk
subgenre: p-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-110
register: MIDI 52..84
degrees: key
lead    : | R ~ ~ ~ ' R . b3 ~ ' ~ ~ . . ' 4 . b7 . |
leadVel : | 7 . . . ' 6 . 6 . ' . . . . ' 6 . 5 . |
```
Varies verseCell1 in 2 steps: a root restates on beat 2 and a flat seventh answers on the 'and' of 4.

```pattern
style: p-funk
card: Funk/Lead/p-funk
genre: Funk
subgenre: p-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-110
register: MIDI 52..84
degrees: key
lead    : | R ~ ~ ~ ' . . b3 ~ ' 4 . b3 . ' 5 . b7 . |
leadVel : | 7 . . . ' . . 6 . ' 6 . 6 . ' 6 . 5 . |
```
Keeps the long root in beats 1 and 2, then turns in the last 2 beats with a fourth, flat third, fifth and flat seventh, each short and separated.

```pattern
style: minneapolis-funk
card: Funk/Lead/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 52..84
degrees: key
lead    : | R . R . ' b3 . R . ' 4 . b3 . ' R . . . |
leadVel : | 8 . 7 . ' 7 . 8 . ' 7 . 6 . ' 8 . . . |
```
Staccato synth hook: repeated roots on beat 1, a flat third on the 'and' of 2, a fourth on beat 3 and a flat third on the 'and' of 3; every note is clipped before the next machine hit.

```pattern
style: minneapolis-funk
card: Funk/Lead/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 52..84
degrees: key
lead    : | R . R . ' b3 . R . ' 4 . b3 . ' b3 . . R |
leadVel : | 8 . 7 . ' 7 . 8 . ' 7 . 6 . ' 7 . . 7 |
```
Varies verseCell1 in 2 steps: the 'a' of 3 drops to a flat third and the 'a' of 4 returns to the root.

```pattern
style: minneapolis-funk
card: Funk/Lead/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 52..84
degrees: key
lead    : | R . R . ' b3 . R . ' b3 . 4 . ' 5 . b3 R |
leadVel : | 8 . 7 . ' 7 . 8 . ' 7 . 7 . ' 8 . 7 8 |
```
Keeps the hook in beats 1 and 2, then turns in the last 2 beats with a flat third, fourth, fifth and flat third before a final root.

```pattern
style: funk-rock
card: Funk/Lead/funk-rock
genre: Funk
subgenre: funk-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 52..84
degrees: key
lead    : | R . b3 . ' 4 . b3 . ' 5 . 4 . ' b3 . R . |
leadVel : | 8 . 7 . ' 8 . 7 . ' 8 . 7 . ' 8 . 7 . |
```
Minor-pentatonic riff: root, flat third, fourth, fifth and back down through the flat third to the root, one note on every 8th and no rests inside the phrase.

```pattern
style: funk-rock
card: Funk/Lead/funk-rock
genre: Funk
subgenre: funk-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 52..84
degrees: key
lead    : | R . b3 . ' 4 . b3 5 ' 5 . 4 . ' b3 . b7 . |
leadVel : | 8 . 7 . ' 8 . 7 8 ' 8 . 7 . ' 8 . 7 . |
```
Varies verseCell1 in 2 steps: the 'a' of 2 climbs to the fifth and the 'and' of 4 drops to the flat seventh.

```pattern
style: funk-rock
card: Funk/Lead/funk-rock
genre: Funk
subgenre: funk-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 52..84
degrees: key
lead    : | R . b3 . ' 4 . b3 . ' b3 . 4 . ' 5 . b7 5 |
leadVel : | 8 . 7 . ' 8 . 7 . ' 7 . 7 . ' 8 . 7 9 |
```
Keeps the riff in beats 1 and 2, then turns in the last 2 beats with a flat third, fourth, fifth and flat seventh, the last note accented.

```pattern
style: go-go
card: Funk/Lead/go-go
genre: Funk
subgenre: go-go
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
register: MIDI 52..84
degrees: key
lead    : | R . . b3 . . ' 4 . . b3 . . ' R . . . . . ' b7 . . R . . |
leadVel : | 7 . . 6 . . ' 7 . . 6 . . ' 7 . . . . . ' 6 . . 7 . . |
```
Swung go-go hook: root on the One, flat third on the fourth triplet of beat 1, fourth and flat third across beat 2, a root on beat 3 and a flat seventh answering on beat 4.

```pattern
style: go-go
card: Funk/Lead/go-go
genre: Funk
subgenre: go-go
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
register: MIDI 52..84
degrees: key
lead    : | R . . b3 . . ' 4 . . b3 . . ' R . . b3 . . ' b7 . . R 5 . |
leadVel : | 7 . . 6 . . ' 7 . . 6 . . ' 7 . . 6 . . ' 6 . . 7 6 . |
```
Varies verseCell1 in 2 steps: a flat third fills the fourth triplet of beat 3 and the fifth answers on the fourth triplet of beat 4.

```pattern
style: go-go
card: Funk/Lead/go-go
genre: Funk
subgenre: go-go
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
register: MIDI 52..84
degrees: key
lead    : | R . . b3 . . ' 4 . . b3 . . ' b3 . 4 . . . ' 5 . b7 . R . |
leadVel : | 7 . . 6 . . ' 7 . . 6 . . ' 6 . 7 . . . ' 7 . 6 . 8 . |
```
Keeps the hook in beats 1 and 2, then turns in the last 2 beats with a flat third, fourth, fifth, flat seventh and root, all on the swung grid.

```pattern
style: jazz-funk
card: Funk/Lead/jazz-funk
genre: Funk
subgenre: jazz-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-114
register: MIDI 52..84
degrees: key
lead    : | R . 2 . ' b3 . 4 . ' 5 . b7 . ' 6 . 5 . |
leadVel : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 6 . |
```
Jazz-funk line: root, second, flat third, fourth, fifth, flat seventh and sixth in continuous 8ths, soft and even, leaving the downbeats light so the Rhodes can comp.

```pattern
style: jazz-funk
card: Funk/Lead/jazz-funk
genre: Funk
subgenre: jazz-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-114
register: MIDI 52..84
degrees: key
lead    : | R . 2 b3 ' b3 . 4 . ' 5 . b7 4 ' 6 . 5 . |
leadVel : | 6 . 5 4 ' 6 . 5 . ' 6 . 5 5 ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: a flat third passes on the 'a' of 1 and a fourth on the 'a' of 3, both as gentle approach notes.

```pattern
style: jazz-funk
card: Funk/Lead/jazz-funk
genre: Funk
subgenre: jazz-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-114
register: MIDI 52..84
degrees: key
lead    : | R . 2 . ' b3 . 4 . ' b7 . 6 . ' 5 . 4 b3 |
leadVel : | 6 . 5 . ' 6 . 5 . ' 5 . 6 . ' 6 . 5 6 |
```
Keeps the 8th line in beats 1 and 2, then turns in the last 2 beats with a flat seventh, sixth, fifth, fourth and flat third descending into the next section.

```pattern
style: boogie
card: Funk/Lead/boogie
genre: Funk
subgenre: boogie
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
register: MIDI 52..84
degrees: key
lead    : | R . 8 . ' R . 8 . ' b7 . 8 . ' b7 . 8 . |
leadVel : | 8 . 7 . ' 8 . 7 . ' 7 . 8 . ' 7 . 8 . |
```
Boogie synth hook: root and octave on beats 1 and 2, flat seventh and octave on beats 3 and 4, every note clipped and repeated with the machine.

```pattern
style: boogie
card: Funk/Lead/boogie
genre: Funk
subgenre: boogie
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
register: MIDI 52..84
degrees: key
lead    : | R . 8 . ' R . 8 R ' b7 . 8 . ' b7 . 8 b7 |
leadVel : | 8 . 7 . ' 8 . 7 7 ' 7 . 8 . ' 7 . 8 6 |
```
Varies verseCell1 in 2 steps: the 'e' of 2 and the 'e' of 4 add a short upper answer.

```pattern
style: boogie
card: Funk/Lead/boogie
genre: Funk
subgenre: boogie
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
register: MIDI 52..84
degrees: key
lead    : | R 8 b7 8 ' R 8 b7 8 ' R 8 b7 8 ' R 8 b7 8 |
leadVel : | 8 7 6 7 ' 8 7 6 7 ' 8 7 6 7 ' 8 7 6 8 |
```
Keeps the octave hook in beats 1 and 2, then turns in the last 2 beats with the same root, octave, flat seventh and octave figure, the last note accented.
