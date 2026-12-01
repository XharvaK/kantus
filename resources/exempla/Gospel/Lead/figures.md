# Gospel / Lead: Pattern Figures

Structure-only idiomatic lead-line figures for all six Gospel styles. No open dataset covers gospel lead playing (see `sources.md`); timing and velocity feel must come from recordings. The `lead` lane is a single line with one degree per attack and `degrees: key` in every header, relative to E flat major. `.` rest, `~` hold, `A` a chromatic approach to the next chord root. Every `lead` lane has a `leadVel` lane; groups are separated by `'` and bars by `|`.

```pattern
style: traditional-gospel
card: Gospel/Lead/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 48..84
degrees: key
lead           : | 5 ~ ~ ~' . . 4 3' 2 ~ ~ ~' . . R . |
leadVel        : | 5 . . .' . . 4 4' 4 . . .' . . 4 . |
```
A psalm-like lead: the fifth is held for a beat, the line steps down 4-3 on the 'and' and 'a' of 2, the second is held for a beat, and the root answers on the 'and' of 4.

```pattern
style: traditional-gospel
card: Gospel/Lead/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 48..84
degrees: key
lead           : | 5 ~ ~ ~' . . 4 6' 2 ~ ~ 3' . . R . |
leadVel        : | 5 . . .' . . 4 4' 4 . . 4' . . 4 . |
```
Varies verseCell1 in 2 steps: the step down becomes 4-6 and the held second is answered by a third on the 'a' of 3, so the line arches instead of settling.

```pattern
style: traditional-gospel
card: Gospel/Lead/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
register: MIDI 48..84
degrees: key
lead           : | 5 ~ ~ ~' . 4 . 3' 4 ~ 5 ~' 6 . A . |
leadVel        : | 5 . . .' . 4 . 4' 4 . 4 .' 4 . 3 . |
```
Keeps the first two beats, then climbs 4-5 through beat 3 and 6 on beat 4, and lands on a chromatic approach to the next chord on the 'and' of 4.

```pattern
style: traditional-gospel
card: Gospel/Lead/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
progression: | Eb | Cm7 | Fm7 | Bb7 | Eb | Ab | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..84
degrees: key
lead           : | 5 ~ ~ ~' . . 4 3' 2 ~ ~ ~' . . R . | 5 ~ ~ ~' . . 4 3' 2 ~ ~ ~' . . R . | 5 ~ ~ ~' . . 6 3' 2 ~ ~ ~' . . b7 . | 5 ~ ~ ~' . . 4 3' 2 ~ ~ ~' . . R 2 | 5 ~ ~ ~' . . 4 3' 2 ~ ~ ~' . . R . | 5 ~ ~ ~' . . 4 3' 2 ~ ~ ~' . . R . | 5 ~ ~ ~' . . 4 3' 2 ~ 2 ~' . . 6 . | 5 ~ ~ ~' . . 4 3' 2 ~ 4 ~' . 6 R 8 |
leadVel        : | 5 . . .' . . 4 4' 4 . . .' . . 4 . | 5 . . .' . . 4 4' 4 . . .' . . 4 . | 5 . . .' . . 4 4' 4 . . .' . . 4 . | 5 . . .' . . 4 4' 4 . . .' . . 4 4 | 5 . . .' . . 4 4' 4 . . .' . . 4 . | 5 . . .' . . 4 4' 4 . . .' . . 4 . | 5 . . .' . . 4 4' 4 . 4 .' . . 4 . | 5 . . .' . . 4 4' 4 . 4 .' . 5 4 5 |
```
Verse8 over | Eb | Cm7 | Fm7 | Bb7 | Eb | Ab | Eb | Bb7 | in E flat major. Bars 1, 2, 5 and 6 are the same phrase. Bar 3 answers with the sixth on the 'and' of 2 and a flat seventh on the 'and' of 4 over Fm7 (2 steps). Bar 4 resolves to the second on the 'a' of 4 (1 step, last group). Bar 7 moves the 'and' of 3 to the second and the 'and' of 4 to the sixth on Eb (2 steps). Bar 8 climbs 4 on the 'and' of 3 and 6-8 through beat 4 (3 steps), so the lead hands the chorus a rising line.

```pattern
style: traditional-gospel
card: Gospel/Lead/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
progression: | Ab | Bb | Eb | Cm7 | Fm7 | Bb7 | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..84
degrees: key
lead           : | 8 ~ ~ ~' . . 6 5' 8 ~ ~ ~' . . 5 6 | 8 ~ ~ ~' . . 6 5' 8 ~ ~ ~' . . 5 6 | 8 ~ ~ ~' . . 4 5' 8 ~ ~ ~' . . b7 6 | 8 ~ ~ ~' . . 6 5' 8 ~ ~ ~' . . 5 3 | 8 ~ ~ ~' . . 6 5' 8 ~ ~ ~' . . 5 6 | 8 ~ ~ ~' . . 6 5' 8 ~ ~ ~' . . 5 6 | 8 ~ ~ ~' . . 6 5' 8 ~ 6 ~' . . 5 6 | 8 ~ ~ ~' . . 6 5' 8 ~ 4 ~' . . 6 8 |
leadVel        : | 6 . . .' . . 5 5' 6 . . .' . . 5 5 | 6 . . .' . . 5 5' 6 . . .' . . 5 5 | 6 . . .' . . 5 5' 6 . . .' . . 5 5 | 6 . . .' . . 5 5' 6 . . .' . . 5 5 | 6 . . .' . . 5 5' 6 . . .' . . 5 5 | 6 . . .' . . 5 5' 6 . . .' . . 5 5 | 6 . . .' . . 5 5' 6 . 5 .' . . 5 5 | 6 . . .' . . 5 5' 6 . 5 .' . . 5 5 |
```
Chorus8 over | Ab | Bb | Eb | Cm7 | Fm7 | Bb7 | Eb | Bb7 |. The line moves up an octave and gains 2 levels of velocity. Bars 1, 2, 5 and 6 are identical. Bar 3 answers with the fourth on the 'and' of 2 and a flat seventh on the 'and' of 4 over Fm7 (2 steps). Bar 4 resolves to the third on the 'a' of 4 (1 step). Bar 7 moves the 'and' of 3 to the sixth (1 step). Bar 8 climbs 4 on the 'and' of 3 and 6-8 through beat 4 (3 steps) and turns the chorus back to the verse.

```pattern
style: quartet
card: Gospel/Lead/quartet
genre: Gospel
subgenre: quartet
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 48..84
degrees: key
lead           : | R . 2 .' 3 ~ ~ ~' . . 5 .' 3 ~ ~ ~ |
leadVel        : | 4 . 4 .' 5 . . .' . . 4 .' 4 . . . |
```
Quartet lead: root and second as an pickup, the third held for a beat, the fifth on the 'and' of 3, and the third held into the next line; the rests are as important as the notes.

```pattern
style: quartet
card: Gospel/Lead/quartet
genre: Gospel
subgenre: quartet
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 48..84
degrees: key
lead           : | R . 2 .' 3 ~ ~ 2' . . 5 .' 3 ~ R ~ |
leadVel        : | 4 . 4 .' 5 . . 4' . . 4 .' 4 . 4 . |
```
Varies verseCell1 in 2 steps: the held third is answered by the second on the 'a' of 2 and the last phrase resolves to the root, the quartet's answer cadence.

```pattern
style: quartet
card: Gospel/Lead/quartet
genre: Gospel
subgenre: quartet
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
register: MIDI 48..84
degrees: key
lead           : | R . 2 .' 3 ~ ~ ~' 5 . 6 .' 5 ~ ~ ~ |
leadVel        : | 4 . 4 .' 5 . . .' 4 . 4 .' 4 . . . |
```
Keeps the first two beats, then climbs 5-6 on beat 3 and holds the fifth across beat 4 into the tag.

```pattern
style: contemporary-gospel
card: Gospel/Lead/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 48..84
degrees: key
lead           : | R . 2 .' 3 . 5 .' 6 ~ ~ ~' . . 5 3 |
leadVel        : | 5 . 4 .' 4 . 5 .' 6 . . .' . . 4 4 |
```
Contemporary lead: a rising root-2-3-5 pickup, the sixth held for a beat, and a 5-3 answer on the 'and' and 'a' of 4; the delay repeats the tail but the line itself is short.

```pattern
style: contemporary-gospel
card: Gospel/Lead/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 48..84
degrees: key
lead           : | R . 2 .' 3 . 5 6' 6 ~ ~ ~' . . 5 4 |
leadVel        : | 5 . 4 .' 4 . 5 5' 6 . . .' . . 4 4 |
```
Varies verseCell1 in 2 steps: the pickup adds the sixth and the answer falls to the fourth, so the line turns back toward the tonic.

```pattern
style: contemporary-gospel
card: Gospel/Lead/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
register: MIDI 48..84
degrees: key
lead           : | R . 2 .' 3 . 5 .' 6 ~ 5 ~' 3 . 2 . |
leadVel        : | 5 . 4 .' 4 . 5 .' 6 . 5 .' 4 . 4 . |
```
Keeps the rise to the sixth, then descends 6-5-3-2 through beat 3 and the last beat into the chorus, leaving the delay to fill the gaps.

```pattern
style: praise-break
card: Gospel/Lead/praise-break
genre: Gospel
subgenre: praise-break
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-156
register: MIDI 48..84
degrees: key
lead           : | R 2 3 4' 5 . 6 .' 5 4 3 2' R . A . |
leadVel        : | 8 7 6 6' 7 . 6 .' 6 6 6 6' 5 . 3 . |
```
Shout lead: a 16th run up from the root to the fifth, a 6-5-4-3-2 descent through beats 2 and 3, and a chromatic approach on the 'and' of 4; the line is built to repeat every two bars.

```pattern
style: praise-break
card: Gospel/Lead/praise-break
genre: Gospel
subgenre: praise-break
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-152
register: MIDI 48..84
degrees: key
lead           : | R 2 3 4' 5 . 6 5' 5 4 3 2' R . A 3 |
leadVel        : | 8 7 6 6' 7 . 6 5' 6 6 6 6' 5 . 3 4 |
```
Varies verseCell1 in 2 steps: the 'a' of 2 adds the fifth and the 'a' of 4 resolves to the third, so the lick turns back to the tonic.

```pattern
style: praise-break
card: Gospel/Lead/praise-break
genre: Gospel
subgenre: praise-break
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-156
register: MIDI 48..84
degrees: key
lead           : | R 2 3 4' 5 . 6 .' 5 4 3 2' R 2 A . |
leadVel        : | 8 7 6 6' 7 . 6 .' 6 6 6 6' 5 4 3 . |
```
Keeps the run and descent, then adds a second and a chromatic approach in the last beat, so the band can re-enter on the next downbeat.

```pattern
style: gospel-shuffle
card: Gospel/Lead/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: verseCell1
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 48..84
degrees: key
lead           : | 5 ~ ~' . 4 3' 2 ~ ~' . R . |
leadVel        : | 5 . .' . 4 4' 4 . .' . 4 . |
```
12/8 lead: the fifth held for a beat, a 4-3 step across beat 2, the second held through beat 3, and the root on the second triplet of beat 4.

```pattern
style: gospel-shuffle
card: Gospel/Lead/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: verseCell2
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 48..84
degrees: key
lead           : | 5 ~ ~' . 4 6' 2 ~ ~' . R 2 |
leadVel        : | 5 . .' . 4 4' 4 . .' . 4 4 |
```
Varies verseCell1 in 2 steps: the step up becomes 4-6 and the last note moves to the second, so the phrase arches over the triplet.

```pattern
style: gospel-shuffle
card: Gospel/Lead/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: turnaround
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
register: MIDI 48..84
degrees: key
lead           : | 5 ~ ~' . 4 3' 4 ~ 5' ~ 6 A |
leadVel        : | 5 . .' . 4 4' 4 . 4' . 4 3 |
```
Keeps the first two beats, climbs 4-5 across beat 3 and 6 into beat 4, and lands on a chromatic approach on the last triplet that holds into the chorus.

```pattern
style: worship
card: Gospel/Lead/worship
genre: Gospel
subgenre: worship
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-72
register: MIDI 48..84
degrees: key
lead           : | 3 ~ ~ ~' ~ ~ ~ ~' 2 ~ ~ ~' ~ ~ ~ ~ |
leadVel        : | 3 . . .' . . . .' 3 . . .' . . . . |
```
Worship lead: the third on beat 1 held for half the bar and the second on beat 3 held to the bar line, with no attack in between; the line is a sung breath, not a riff.

```pattern
style: worship
card: Gospel/Lead/worship
genre: Gospel
subgenre: worship
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-72
register: MIDI 48..84
degrees: key
lead           : | 3 ~ ~ 4' ~ ~ ~ ~' 2 ~ ~ ~' ~ ~ ~ 3 |
leadVel        : | 3 . . 3' . . . .' 3 . . .' . . . 3 |
```
Varies verseCell1 in 2 steps: the first note steps up to the fourth on the 'a' of 1 and the second note resolves to the third at the bar line, so the phrase sighs.

```pattern
style: worship
card: Gospel/Lead/worship
genre: Gospel
subgenre: worship
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-72
register: MIDI 48..84
degrees: key
lead           : | 3 ~ ~ ~' ~ ~ ~ ~' 2 ~ ~ ~' 5 ~ ~ ~ |
leadVel        : | 3 . . .' . . . .' 3 . . .' 3 . . . |
```
Holds the third through beat 2, moves beat 3 to the second and beat 4 to the fifth, holding the last note into the bridge.
