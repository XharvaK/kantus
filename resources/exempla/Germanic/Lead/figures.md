# Germanic / Lead: Pattern Figures

Structure-only idiomatic lead lines for the five Germanic styles: clarinet in B flat, violin, or trumpet, one note at a time. Every block is a single `lead` lane plus `leadVel`, one degree per attack, with `degrees: key` in the header so the tokens are read against the key tonic (G in the test charts, middle C = 60). Every held note is written as `~`. The 3/4 styles run on 12 steps, the 2/4 styles on 8, and the zwiefacher on the combined 20-step 3/4+2/4 cycle. The line always leaves beat 1 to the bass and accordion in the waltz and Landler, and marks the switch in the zwiefacher.

```pattern
style: waltz
card: Germanic/Lead/waltz
genre: Germanic
subgenre: waltz
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-168
register: MIDI 55..84
degrees: key
lead          : | 3 ~ ~ ~ ' 5 ~ 6 ~ ' 5 ~ ~ ~ | 3 ~ ~ ~ ' 2 ~ 3 ~ ' R ~ ~ ~ |
leadVel       : | 6 . . . ' 6 . 5 . ' 5 . . . | 6 . . . ' 5 . 5 . ' 5 . . . |
```
The clarinet enters on beat 2, after the oom-pah has spoken: a third, a fifth with a passing sixth, then a held fifth on beat 3. Bar 2 answers 3-2-root. The line is in G major and leaves beat 1 to the bass.

```pattern
style: waltz
card: Germanic/Lead/waltz
genre: Germanic
subgenre: waltz
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-168
register: MIDI 55..84
degrees: key
lead          : | 3 ~ ~ ~ ' 5 ~ 6 ~ ' 5 ~ 3 ~ | 3 ~ ~ ~ ' 2 ~ 3 ~ ' R ~ ~ ~ |
leadVel       : | 6 . . . ' 6 . 5 . ' 5 . 5 . | 6 . . . ' 5 . 5 . ' 5 . . . |
```
Varies verseCell1 in one step: the first bar closes on the third instead of the fifth (step 11), so the answer is set up rather than stated twice.

```pattern
style: waltz
card: Germanic/Lead/waltz
genre: Germanic
subgenre: waltz
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-168
register: MIDI 55..84
degrees: key
lead          : | 5 ~ ~ ~ ' 6 ~ 5 ~ ' 4 ~ 3 ~ |
leadVel       : | 6 . . . ' 5 . 5 . ' 5 . 5 . |
```
Keeps the fifth on beat 1, then turns through 6-5-4-3 across beats 2 and 3; the descending line is the clarinet's lead back into the next strain.

```pattern
style: waltz
card: Germanic/Lead/waltz
genre: Germanic
subgenre: waltz
part: verse8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-158
progression: | G | C | D | G | Em | C | D | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
degrees: key
lead          : | 3 ~ ~ ~ ' 5 ~ 6 ~ ' 5 ~ ~ ~ | 3 ~ ~ ~ ' 5 ~ 6 ~ ' 5 ~ ~ ~ | 3 ~ ~ ~ ' 5 ~ 6 ~ ' 7 ~ ~ ~ | 3 ~ ~ ~ ' 5 ~ 6 ~ ' 5 ~ 6 ~ | 3 ~ ~ ~ ' 5 ~ 6 ~ ' 5 ~ ~ ~ | 3 ~ ~ ~ ' 5 ~ 6 ~ ' 5 ~ ~ ~ | 3 ~ ~ ~ ' 5 ~ 6 ~ ' 7 ~ 5 ~ | 3 ~ ~ ~ ' 5 . 6 . ' 7 . 8 ~ |
leadVel       : | 6 . . . ' 6 . 5 . ' 5 . . . | 6 . . . ' 6 . 5 . ' 5 . . . | 6 . . . ' 6 . 5 . ' 5 . . . | 6 . . . ' 6 . 5 . ' 5 . 5 . | 6 . . . ' 6 . 5 . ' 5 . . . | 6 . . . ' 6 . 5 . ' 5 . . . | 6 . . . ' 6 . 5 . ' 6 . 5 . | 6 . . . ' 5 . 5 . ' 6 . 7 . |
```
Bars 1, 2, 5 and 6 are the same two-beat entry: a third, a fifth with a passing sixth and a held fifth. Bar 3 lifts the last note to the leading tone (step 9). Bar 4 adds a sixth inside the last beat, on the 'and' of 3 (step 11). Bar 7 puts the leading tone on beat 3 and a fifth on the 'and' (steps 9 and 11). Bar 8 runs 5-6-7-8 through beats 2 and 3 (steps 5, 7, 9 and 11) and lands on the octave.

```pattern
style: waltz
card: Germanic/Lead/waltz
genre: Germanic
subgenre: waltz
part: chorus8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 140-160
progression: | C | G | D | Em | C | G | D | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 57..86
degrees: key
lead          : | 5 ~ ~ ~ ' 8 ~ 6 ~ ' 5 ~ ~ ~ | 5 ~ ~ ~ ' 8 ~ 6 ~ ' 5 ~ ~ ~ | 5 ~ ~ ~ ' 8 ~ 6 ~ ' 7 ~ ~ ~ | 5 ~ ~ ~ ' 8 ~ 6 ~ ' 5 ~ 6 ~ | 5 ~ ~ ~ ' 8 ~ 6 ~ ' 5 ~ ~ ~ | 5 ~ ~ ~ ' 8 ~ 6 ~ ' 5 ~ ~ ~ | 5 ~ ~ ~ ' 8 ~ 6 ~ ' 7 ~ 5 ~ | 5 ~ ~ ~ ' 8 . 6 . ' 7 . 8 ~ |
leadVel       : | 8 . . . ' 8 . 7 . ' 7 . . . | 8 . . . ' 8 . 7 . ' 7 . . . | 8 . . . ' 8 . 7 . ' 7 . . . | 8 . . . ' 8 . 7 . ' 7 . 8 . | 8 . . . ' 8 . 7 . ' 7 . . . | 8 . . . ' 8 . 7 . ' 7 . . . | 8 . . . ' 8 . 7 . ' 8 . 7 . | 8 . . . ' 7 . 7 . ' 8 . 9 . |
```
The chorus lifts into the upper octave: the entry is 5-8-6-5, and every attack is louder. Bars 1, 2, 5 and 6 hold the high entry. Bar 3 lifts the last note to the leading tone (step 9). Bar 4 adds a sixth inside the last beat (step 11). Bar 7 puts the leading tone on beat 3 and a fifth on the 'and' (steps 9 and 11). Bar 8 runs 8-6-7-8 through beats 2 and 3 (steps 5, 7, 9 and 11), the high point of the strain.

```pattern
style: landler
card: Germanic/Lead/landler
genre: Germanic
subgenre: landler
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 76-104
register: MIDI 55..82
degrees: key
lead          : | 3 ~ ~ ~ ' 5 ~ ~ ~ ' 6 ~ 5 ~ | 3 ~ ~ ~ ' 2 ~ ~ ~ ' R ~ 2 ~ |
leadVel       : | 6 . . . ' 5 . . . ' 5 . 5 . | 6 . . . ' 5 . . . ' 5 . 5 . |
```
The two-bar phrase in G major. Bar 1 states 3-5 with a sixth falling to the fifth; bar 2 answers 3-2 and ends with a pickup on 2 across beat 3, which is the Landler's signature. Beat 1 is left to the bass.

```pattern
style: landler
card: Germanic/Lead/landler
genre: Germanic
subgenre: landler
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 76-104
register: MIDI 55..82
degrees: key
lead          : | 3 ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ 3 ~ | 3 ~ ~ ~ ' 2 ~ ~ ~ ' R ~ 2 ~ |
leadVel       : | 6 . . . ' 5 . . . ' 5 . 5 . | 6 . . . ' 5 . . . ' 5 . 5 . |
```
Varies verseCell1 in two steps: the first bar closes 5-3 instead of 6-5 (steps 9 and 11), so the answer is prepared by a fall rather than a turn.

```pattern
style: landler
card: Germanic/Lead/landler
genre: Germanic
subgenre: landler
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 76-104
register: MIDI 55..82
degrees: key
lead          : | 3 ~ ~ ~ ' 5 ~ 6 ~ ' 2 ~ 3 ~ |
leadVel       : | 6 . . . ' 5 . 5 . ' 5 . 5 . |
```
Keeps the third on beat 1, then turns 5-6 and a 2-3 pickup across beat 3; the pickup is played, not left out, because it is the answer to the two-bar phrase.

```pattern
style: polka
card: Germanic/Lead/polka
genre: Germanic
subgenre: polka
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-152
register: MIDI 55..86
degrees: key
lead          : | 3 . 3 ~ ' 5 . 5 ~ | 6 ~ 5 ~ ' 3 . 2 . |
leadVel       : | 6 . 6 . ' 6 . 6 . | 6 . 5 . ' 7 . 5 . |
```
A two-bar phrase in G major of short eighths: repeated third, repeated fifth, then 6-5 and a 3-2 pickup in the last beat. Every note is short and cut, the cadence note is the loudest, and the figure is written over the tonic chord.

```pattern
style: polka
card: Germanic/Lead/polka
genre: Germanic
subgenre: polka
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-152
register: MIDI 55..86
degrees: key
lead          : | 5 . 3 ~ ' 5 . 5 ~ | 6 ~ 5 ~ ' 3 . 5 . |
leadVel       : | 6 . 6 . ' 6 . 6 . | 6 . 5 . ' 7 . 5 . |
```
Varies verseCell1 in two steps: the first bar opens on the fifth instead of the third (step 1) and the pickup rises 3-5 instead of 3-2 (step 15).

```pattern
style: polka
card: Germanic/Lead/polka
genre: Germanic
subgenre: polka
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-152
register: MIDI 55..86
degrees: key
lead          : | 3 ~ 5 ~ ' 6 ~ 2 . |
leadVel       : | 6 . 5 . ' 5 . 5 . |
```
Keeps the third and fifth on beat 1, then turns inside beat 2 with a sixth and a 2-staccato pickup; the short last note hands the phrase back to the band.

```pattern
style: zwiefacher
card: Germanic/Lead/zwiefacher
genre: Germanic
subgenre: zwiefacher
part: verseCell1
meter: 3/4+2/4
grouping: 4+4+4+4+4
grid: 16th
tempo: 116-144
register: MIDI 55..84
degrees: key
lead          : | 3 ~ 5 ~ ' 6 ~ 5 ~ ' 3 ~ ~ ~ ' 2 ~ 3 ~ ' R ~ ~ ~ |
leadVel       : | 6 . 6 . ' 6 . 5 . ' 5 . . . ' 5 . 5 . ' 7 . . . |
```
One 20-step cycle in G major. The 3/4 bar rises 3-5-6-5 and holds the third; the 2/4 bar answers 2-3 and cadences on the root. The melody marks the switch by changing direction, not by changing scale.

```pattern
style: zwiefacher
card: Germanic/Lead/zwiefacher
genre: Germanic
subgenre: zwiefacher
part: verseCell2
meter: 3/4+2/4
grouping: 4+4+4+4+4
grid: 16th
tempo: 116-144
register: MIDI 55..84
degrees: key
lead          : | 3 ~ 5 ~ ' 6 ~ 5 ~ ' 3 ~ 5 ~ ' 2 ~ 3 ~ ' R ~ 2 ~ |
leadVel       : | 6 . 6 . ' 6 . 5 . ' 5 . 5 . ' 5 . 5 . ' 6 . 5 . |
```
Varies verseCell1 in two steps: the 3/4 bar holds the third then touches the fifth (step 11), and the 2/4 cadence rises to the second (step 20), so the pair leans into the repeat.

```pattern
style: zwiefacher
card: Germanic/Lead/zwiefacher
genre: Germanic
subgenre: zwiefacher
part: turnaround
meter: 3/4+2/4
grouping: 4+4+4+4+4
grid: 16th
tempo: 116-144
register: MIDI 55..84
degrees: key
lead          : | 3 ~ 5 ~ ' 6 ~ 5 ~ ' 3 ~ ~ ~ ' 5 ~ 6 ~ ' 2 ~ 3 ~ |
leadVel       : | 6 . 6 . ' 6 . 5 . ' 5 . . . ' 6 . 5 . ' 5 . 5 . |
```
Keeps the 3/4 figure, then uses the 2/4 bar as the turnaround: 5-6, then 2-3, climbing back to the third for the next cycle instead of closing on the root.

```pattern
style: marsch
card: Germanic/Lead/marsch
genre: Germanic
subgenre: marsch
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-120
register: MIDI 55..84
degrees: key
lead          : | 5 . 5 ~ ' 3 . 5 ~ | 6 . 5 ~ ' 3 . R ~ |
leadVel       : | 7 . 7 . ' 7 . 7 . | 7 . 7 . ' 6 . 8 . |
```
A two-bar fanfare in G major: bar 1 states 5-5-3-5 with the repeated notes cut short; bar 2 answers 6-5-3-root, the last root held. Even 16ths, no swing.

```pattern
style: marsch
card: Germanic/Lead/marsch
genre: Germanic
subgenre: marsch
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-120
register: MIDI 55..84
degrees: key
lead          : | 6 . 5 ~ ' 3 . 5 ~ | 7 . 5 ~ ' 3 . R ~ |
leadVel       : | 7 . 7 . ' 7 . 7 . | 7 . 7 . ' 6 . 8 . |
```
Varies verseCell1 in two steps: the first bar opens on the sixth instead of the fifth (step 1) and bar 2 on the leading tone instead of the sixth (step 9), so both halves of the repeat brighten without syncopating.

```pattern
style: marsch
card: Germanic/Lead/marsch
genre: Germanic
subgenre: marsch
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-120
register: MIDI 55..84
degrees: key
lead          : | 5 . 5 ~ ' 3 . 2 . |
leadVel       : | 6 . 6 . ' 5 . 5 . |
```
Keeps the 5-5 figure on beat 1, then turns inside beat 2 with 3 and a 2-staccato pickup; the snare roll fills the space above it.
