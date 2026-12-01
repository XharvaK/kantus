# Germanic / Bass: Pattern Figures

Structure-only idiomatic bass figures for the five Germanic styles. Real timing and velocity curves are measured separately from real-player recordings (see `_datasets/`; no dataset covers Germanic yet).

```pattern
style: waltz
card: Germanic/Bass/waltz
genre: Germanic
subgenre: waltz
part: verseCell1
same_as: Cinematic/Bass/fantasy-orchestral
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-168
register: MIDI 28..52
bass            : | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ |
bassVel         : | 7 . . . ' 5 . . . ' 5 . . . |```
Waltz bass: root on beat 1 held through the beat, fifth on beat 2, fifth on beat 3. Beat 1 is long and the two afterbeats are short, so the line breathes with the dancers' turn. Both styles share the same root-and-fifth scaffold; tempo, note length and the surrounding fills carry the style difference.

```pattern
style: waltz
card: Germanic/Bass/waltz
genre: Germanic
subgenre: waltz
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-168
register: MIDI 28..52
bass            : | R ~ ~ ~ ' 5 ~ ~ ~ ' 8 ~ ~ ~ |
bassVel         : | 7 . . . ' 5 . . . ' 6 . . . |
```
Varies verseCell1 in 1 step: the beat-3 fifth jumps to the octave, the small lift a waltz bass uses at the end of a two-bar phrase.

```pattern
style: waltz
card: Germanic/Bass/waltz
genre: Germanic
subgenre: waltz
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-168
register: MIDI 28..52
bass            : | R ~ ~ ~ ' 5 ~ 6 ~ ' b7 ~ A ~ |
bassVel         : | 7 . . . ' 6 . 5 . ' 5 . 6 . |
```
Keeps the root on beat 1, then turns in beats 2 and 3 with 5, 6, b7 and a chromatic approach into the next section.

```pattern
style: waltz
card: Germanic/Bass/waltz
genre: Germanic
subgenre: waltz
part: verse8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-158
progression: | G | C | D | G | Em | C | D | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass            : | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ | R ~ ~ ~ ' 5 ~ 6 ~ ' 8 ~ ~ ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' b7 ~ A ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ | R ~ ~ ~ ' 5 ~ 5 ~ ' 5 ~ ~ 6 | R ~ ~ ~ ' 5 ~ 6 ~ ' b7 ~ A 8 |
bassVel         : | 7 . . . ' 5 . . . ' 5 . . . | 7 . . . ' 5 . . . ' 5 . . . | 7 . . . ' 5 . 5 . ' 5 . . . | 7 . . . ' 5 . . . ' 5 . 6 . | 7 . . . ' 5 . . . ' 5 . . . | 7 . . . ' 5 . . . ' 5 . . . | 7 . . . ' 5 . 4 . ' 5 . . 4 | 7 . . . ' 5 . 5 . ' 5 . 6 4 |```
Bars 1, 2, 5 and 6 hold the root-fifth cell; bar 3 adds a sixth on the 'and' of 2 and takes the beat-3 fifth up an octave (2 steps); bar 4 walks b7 to a chromatic approach in its last beat (2 steps); bar 7 adds a fifth on the 'and' of 2 and a sixth pickup on the last 16th (2 steps); bar 8 climbs 5, 6, b7, A and lands on the octave (4 steps).

```pattern
style: waltz
card: Germanic/Bass/waltz
genre: Germanic
subgenre: waltz
part: chorus8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 140-160
progression: | C | G | D | Em | C | G | D | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass            : | R ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ ~ ~ | R ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ ~ ~ | R ~ ~ ~ ' 8 ~ 9 ~ ' 5 ~ ~ ~ | R ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ 6 A | R ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ ~ ~ | R ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ ~ ~ | R ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ 6 ~ | R ~ ~ ~ ' 8 ~ 9 ~ ' 5 ~ A 8 |
bassVel         : | 8 . . . ' 7 . . . ' 6 . . . | 8 . . . ' 7 . . . ' 6 . . . | 8 . . . ' 7 . 7 . ' 6 . . . | 8 . . . ' 7 . . . ' 6 . 6 5 | 8 . . . ' 7 . . . ' 6 . . . | 8 . . . ' 7 . . . ' 6 . . . | 8 . . . ' 7 . . . ' 6 . 6 . | 8 . . . ' 7 . 7 . ' 6 . 6 5 |```
Chorus8 lifts over verse8 with the fifth moved to the octave, harder velocities and a fuller last beat; bar 3 adds a ninth on the 'and' of 2 (1 step); bar 4 adds a sixth and a chromatic approach in its last beat (2 steps); bar 7 adds a sixth on the 'and' of 3 (1 step); bar 8 climbs 9, 6, A and the octave (3 steps).

```pattern
style: landler
card: Germanic/Bass/landler
genre: Germanic
subgenre: landler
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 76-104
register: MIDI 28..52
bass            : | R ~ ~ ~ ' 5 . . . ' 6 ~ b7 ~ | R ~ ~ ~ ' 5 . . . ' 6 ~ A ~ |
bassVel         : | 7 . . . ' 5 . . . ' 5 . 5 . | 7 . . . ' 5 . . . ' 5 . 5 . |
```
The two-bar Landler bass: root on beat 1 held, a short fifth on beat 2, sixth on beat 3; bar 2 turns the last note into a chromatic approach. Beat 1 rings, beat 2 is clipped, and the phrase ends on the beat-3 pickup.

```pattern
style: landler
card: Germanic/Bass/landler
genre: Germanic
subgenre: landler
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 76-104
register: MIDI 28..52
bass            : | R ~ ~ ~ ' 5 . . . ' 6 ~ A ~ | R ~ ~ ~ ' 5 . . . ' 6 ~ A ~ |
bassVel         : | 7 . . . ' 5 . . . ' 5 . 5 . | 7 . . . ' 5 . . . ' 5 . 5 . |
```
Varies verseCell1 in 1 step: the first bar already takes the chromatic approach on beat 3, so the two-bar phrase leans forward instead of answering. The clipped beat 2 stays.

```pattern
style: landler
card: Germanic/Bass/landler
genre: Germanic
subgenre: landler
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 76-104
register: MIDI 28..52
bass            : | R ~ ~ ~ ' 5 . . . ' 6 ~ A ~ |
bassVel         : | 7 . . . ' 6 . . . ' 5 . 6 . |
```
Keeps the root on beat 1, the short fifth on beat 2, then turns across beat 3 with 6 and a chromatic approach into the next phrase.

```pattern
style: polka
card: Germanic/Bass/polka
genre: Germanic
subgenre: polka
part: verseCell1
same_as: Celtic/Bass/polka
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-152
register: MIDI 28..52
bass            : | R ~ ~ ~ ' 5 ~ ~ ~ |
bassVel         : | 8 . . . ' 6 . . . |```
Polka two-beat: root on beat 1 held, fifth on beat 2 held. The bass is the 'oom' and the chord above it is the 'pah'; nothing sits between the two beats. Both styles share the same root-and-fifth scaffold; tempo, note length and the surrounding fills carry the style difference.

```pattern
style: polka
card: Germanic/Bass/polka
genre: Germanic
subgenre: polka
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-152
register: MIDI 28..52
bass            : | R ~ ~ ~ ' 8 ~ ~ ~ |
bassVel         : | 8 . . . ' 6 . . . |
```
Varies verseCell1 in 1 step: beat 2 jumps to the octave, the small lift into the next bar.

```pattern
style: polka
card: Germanic/Bass/polka
genre: Germanic
subgenre: polka
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-152
register: MIDI 28..52
bass            : | R ~ ~ ~ ' 5 ~ 6 A |
bassVel         : | 8 . . . ' 6 . 5 6 |
```
Keeps the root on beat 1, then turns inside beat 2 with 5, 6 and a chromatic approach into the next section.

```pattern
style: marsch
card: Germanic/Bass/marsch
genre: Germanic
subgenre: marsch
part: verseCell1
same_as: Celtic/Bass/polka
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-120
register: MIDI 28..52
bass            : | R ~ ~ ~ ' 5 ~ ~ ~ |
bassVel         : | 7 . . . ' 6 . . . |```
March bass: root on beat 1, fifth on beat 2, both even and unmoved. The line doubles the bass drum's two downbeats and leaves the 16th-note detail to the snare. Both styles share the same root-and-fifth scaffold; tempo, note length and the surrounding fills carry the style difference.

```pattern
style: marsch
card: Germanic/Bass/marsch
genre: Germanic
subgenre: marsch
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-120
register: MIDI 28..52
bass            : | R ~ ~ ~ ' R ~ ~ ~ |
bassVel         : | 7 . . . ' 6 . . . |
```
Varies verseCell1 in 1 step: beat 2 returns to the root instead of the fifth, the heavier 'boom-boom' a march band uses when the melody sits on the dominant.

```pattern
style: marsch
card: Germanic/Bass/marsch
genre: Germanic
subgenre: marsch
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-120
register: MIDI 28..52
bass            : | R ~ ~ ~ ' 5 ~ b7 A |
bassVel         : | 7 . . . ' 6 . 5 6 |
```
Keeps both downbeats, then turns inside beat 2 with 5, b7 and a chromatic approach into the trio.

```pattern
style: zwiefacher
card: Germanic/Bass/zwiefacher
genre: Germanic
subgenre: zwiefacher
part: verseCell1
meter: 3/4+2/4
grouping: 4+4+4+4+4
grid: 16th
tempo: 116-144
register: MIDI 28..52
bass            : | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ ' R ~ ~ ~ ' 5 ~ ~ ~ |
bassVel         : | 7 . . . ' 5 . . . ' 5 . . . ' 7 . . . ' 5 . . . |
```
One 20-step cycle: root, fifth, fifth in the 3/4 bar, then root and fifth in the 2/4 bar. Each pattern bar is one 3/4+2/4 pair, and the dance alternates them; the bass marks both downbeats so the switch is felt before it is heard.

```pattern
style: zwiefacher
card: Germanic/Bass/zwiefacher
genre: Germanic
subgenre: zwiefacher
part: verseCell2
meter: 3/4+2/4
grouping: 4+4+4+4+4
grid: 16th
tempo: 116-144
register: MIDI 28..52
bass            : | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ ' R ~ ~ ~ ' 5 ~ 6 ~ |
bassVel         : | 7 . . . ' 5 . . . ' 5 . . . ' 7 . . . ' 5 . 5 . |
```
Varies verseCell1 in 1 step: adds a sixth pickup on the 'and' of 2 in the 2/4 bar, which pushes back into the 3/4 bar. Each pattern bar is one 3/4+2/4 pair, and the dance alternates them.

```pattern
style: zwiefacher
card: Germanic/Bass/zwiefacher
genre: Germanic
subgenre: zwiefacher
part: turnaround
meter: 3/4+2/4
grouping: 4+4+4+4+4
grid: 16th
tempo: 116-144
register: MIDI 28..52
bass            : | R ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ ' R ~ 5 ~ ' 6 ~ A ~ |
bassVel         : | 7 . . . ' 5 . . . ' 5 . . . ' 7 . 5 . ' 5 . 6 . |
```
Keeps the 3/4 root-fifth-fifth as the groove, then uses the whole 2/4 bar as the turnaround with root, fifth, sixth and a chromatic approach. Each pattern bar is one 3/4+2/4 pair, and the dance alternates them.
