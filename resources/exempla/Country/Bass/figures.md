# Country / Bass: Pattern Figures

Structure-only idiomatic bass figures for all ten Country styles. Real timing and velocity feel come from recorded performances (see `_datasets/`), never from these blocks.

## 1. country-two-beat (Kantus id: `countryTwoBeat`)

```pattern
style: countryTwoBeat
card: Country/Bass/country-two-beat
genre: Country
subgenre: country-two-beat
part: verseCell1
same_as: Cinematic/Bass/emotional-piano
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-126
register: MIDI 28..54
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ |
bassVel: | 8 . . . ' . . . . ' 7 . . . ' . . . . |```
The 1-5 two-beat: root on beat 1, fifth on beat 3, both left to ring; nothing else competes with the vocal. Both styles share the same root-and-fifth scaffold; tempo, note length and the surrounding fills carry the style difference.

```pattern
style: countryTwoBeat
card: Country/Bass/country-two-beat
genre: Country
subgenre: country-two-beat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-126
register: MIDI 28..54
bass   : | R ~ ~ ~ ' ~ ~ 8 ~ ' 5 ~ ~ ~ ' ~ ~ A ~ |
bassVel: | 8 . . . ' . . 6 . ' 7 . . . ' . . 7 . |
```
Varies verseCell1 in 2 steps: an octave lift on the 'and' of 2 and a chromatic A pickup on the 'and' of 4.

```pattern
style: countryTwoBeat
card: Country/Bass/country-two-beat
genre: Country
subgenre: country-two-beat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-126
register: MIDI 28..54
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ 6 ' b7 ~ A ~ |
bassVel: | 8 . . . ' . . . . ' 7 . . 6 ' 7 . 8 . |
```
Holds the two-beat through beat 2, then walks 5-6-b7-A across beats 3 and 4 into the next section.

```pattern
style: countryTwoBeat
card: Country/Bass/country-two-beat
genre: Country
subgenre: country-two-beat
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-126
progression: | G | C | G | D | G | C | G | D7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..54
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ 8 ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ A ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ | R ~ ~ ~ ' ~ ~ 8 ~ ' 5 ~ ~ 6 ' ~ ~ ~ ~ | R ~ ~ ~ ' R ~ ~ ~ ' 5 ~ 6 ~ ' b7 ~ A ~ |
bassVel: | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . 6 . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' 6 . 8 . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' . . . . | 8 . . . ' . . 6 . ' 7 . . 6 ' . . . . | 8 . . . ' 7 . . . ' 7 . 7 . ' 7 . 8 . |```
Bars 1, 2, 5 and 6 are the plain 1-5 two-beat; bar 3 lifts to the octave on the 'and' of 2 (1 step); bar 4 answers 5-A inside beat 4; bar 7 adds the octave and a sixth (2 steps); bar 8 walks 5-6-b7-A into the chorus.

```pattern
style: countryTwoBeat
card: Country/Bass/country-two-beat
genre: Country
subgenre: country-two-beat
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-126
progression: | C | G | D | G | C | G | D7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..54
bass   : | R ~ 8 ~ ' ~ ~ 5 ~ ' R ~ 8 ~ ' ~ ~ 5 ~ | R ~ 8 ~ ' ~ ~ 5 ~ ' R ~ 8 ~ ' ~ ~ 5 ~ | R ~ 8 ~ ' ~ ~ 5 ~ ' R ~ 8 ~ ' ~ b7 5 ~ | R ~ 8 ~ ' ~ ~ 5 ~ ' R ~ 8 ~ ' 5 ~ A ~ | R ~ 8 ~ ' ~ ~ 5 ~ ' R ~ 8 ~ ' ~ ~ 5 ~ | R ~ 8 ~ ' ~ ~ 5 ~ ' R ~ 8 ~ ' ~ ~ 5 ~ | R ~ 8 ~ ' ~ ~ 5 ~ ' R ~ 8 ~ ' ~ ~ 5 6 | R ~ 8 ~ ' ~ ~ 5 ~ ' 5 ~ 6 ~ ' b7 ~ A ~ |
bassVel: | 9 . 7 . ' . . 7 . ' 8 . 8 . ' . . 7 . | 9 . 7 . ' . . 7 . ' 8 . 8 . ' . . 7 . | 9 . 7 . ' . . 7 . ' 8 . 8 . ' . 6 7 . | 9 . 7 . ' . . 7 . ' 8 . 8 . ' 7 . 8 . | 9 . 7 . ' . . 7 . ' 8 . 8 . ' . . 7 . | 9 . 7 . ' . . 7 . ' 8 . 8 . ' . . 7 . | 9 . 7 . ' . . 7 . ' 8 . 8 . ' . . 7 6 | 9 . 7 . ' . . 7 . ' 7 . 7 . ' 7 . 8 . |```
Lifts with an octave on beat 2 and 4 and a root-eighth-fifth bounce under the vocal; bar 3 bends down b7-5 inside beat 4 (2 steps); bar 4 answers 5-A; bar 7 adds a sixth at the end (1 step); bar 8 climbs 5-6-b7-A into the next section.

## 2. train-beat

```pattern
style: train-beat
card: Country/Bass/train-beat
genre: Country
subgenre: train-beat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-148
register: MIDI 28..54
bass   : | R . 5 . ' R . 5 . ' R . 5 . ' R . 5 . |
bassVel: | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
```
The train-beat engine: even 8th notes alternating root and fifth, one note under every snare accent, no fills in the vocal.

```pattern
style: train-beat
card: Country/Bass/train-beat
genre: Country
subgenre: train-beat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-148
register: MIDI 28..54
bass   : | R . 5 . ' R . 5 . ' R . 5 . ' 6 . A . |
bassVel: | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 6 . 7 . |
```
Varies verseCell1 in 2 steps: the last two 8ths become 6-A, a pickup the snare roll can ride.

```pattern
style: train-beat
card: Country/Bass/train-beat
genre: Country
subgenre: train-beat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-148
register: MIDI 28..54
bass   : | R . 5 . ' R . 5 . ' 5 . 6 . ' b7 . A . |
bassVel: | 7 . 6 . ' 7 . 6 . ' 7 . 7 . ' 7 . 8 . |
```
Keeps the 8th pulse through beat 2, then turns 5-6-b7-A across beats 3 and 4 while the snare keeps rolling.

## 3. honky-tonk

```pattern
style: honky-tonk
card: Country/Bass/honky-tonk
genre: Country
subgenre: honky-tonk
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 104-132
register: MIDI 28..52
bass   : | R . . . . . ' 2 . . . . . ' 5 . . . . . ' A . . . . . |
bassVel: | 8 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . |
```
A four-to-the-bar walking line in shuffle triplets: R on 1, 2 as the step, 5 on 3, A on 4, each note a beat long.

```pattern
style: honky-tonk
card: Country/Bass/honky-tonk
genre: Country
subgenre: honky-tonk
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 104-132
register: MIDI 28..52
bass   : | R . . . . . ' b3 . . . . . ' 5 . . . . . ' 6 . . . . . |
bassVel: | 8 . . . . . ' 6 . . . . . ' 7 . . . . . ' 6 . . . . . |
```
Varies verseCell1 in 2 steps: a blue b3 on beat 2 and a diatonic 6 on beat 4.

```pattern
style: honky-tonk
card: Country/Bass/honky-tonk
genre: Country
subgenre: honky-tonk
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 104-132
register: MIDI 28..52
bass   : | R . . . . . ' 2 . . . . . ' 5 . . . . . ' 6 . . b7 . A |
bassVel: | 8 . . . . . ' 6 . . . . . ' 7 . . . . . ' 7 . . 7 . 8 |
```
Walks through beats 1 and 2, then turns the last two beats with 5-6-b7-A in triplet 8ths.

## 4. western-swing

```pattern
style: western-swing
card: Country/Bass/western-swing
genre: Country
subgenre: western-swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
register: MIDI 28..55
bass   : | R . . . . . ' 3 . . . . . ' 5 . . . . . ' A . . . . . |
bassVel: | 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 6 . . . . . |
```
The walking western-swing line, one note per beat with a triplet lilt: R, 3, 5, then a chromatic A into the next chord.

```pattern
style: western-swing
card: Country/Bass/western-swing
genre: Country
subgenre: western-swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
register: MIDI 28..55
bass   : | R . . . . . ' b7 . . . . . ' 5 . . . . . ' 6 . . . . . |
bassVel: | 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 7 . . . . . |
```
Varies verseCell1 in 2 steps: a bluesy b7 on beat 2 and a diatonic 6 on beat 4.

```pattern
style: western-swing
card: Country/Bass/western-swing
genre: Country
subgenre: western-swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
register: MIDI 28..55
bass   : | R . . . . . ' 3 . . . . . ' 5 . . . . . ' b7 . 7 . A . |
bassVel: | 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 7 . 7 . 8 . |
```
Walks beats 1 and 2, then turns 5-b7-7-A in the last two beats, the chromatic run that sets up the next chorus.

## 5. bluegrass

```pattern
style: bluegrass
card: Country/Bass/bluegrass
genre: Country
subgenre: bluegrass
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 28..54
bass   : | R . . . ' 5 . . . ' R . . . ' 5 . . . |
bassVel: | 8 . . . ' 7 . . . ' 8 . . . ' 7 . . . |
```
The upright boom-chuck: root on 1, fifth on 2, root on 3, fifth on 4, all quarter notes so the mandolin can chuck between them.

```pattern
style: bluegrass
card: Country/Bass/bluegrass
genre: Country
subgenre: bluegrass
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 28..54
bass   : | R . . . ' 5 . . . ' R . . . ' 5 . A . |
bassVel: | 8 . . . ' 7 . . . ' 8 . . . ' 7 . 7 . |
```
Varies verseCell1 in 1 step: an A pickup on the 'and' of 4 that leans into the next chord.

```pattern
style: bluegrass
card: Country/Bass/bluegrass
genre: Country
subgenre: bluegrass
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 28..54
bass   : | R . . . ' 5 . . . ' 5 . 6 . ' b7 . A . |
bassVel: | 8 . . . ' 7 . . . ' 7 . 7 . ' 7 . 8 . |
```
Keeps the quarter pulse through beat 2, then turns 5-6-b7-A across beats 3 and 4 under the banjo roll.

## 6. outlaw-country

```pattern
style: outlaw-country
card: Country/Bass/outlaw-country
genre: Country
subgenre: outlaw-country
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-122
register: MIDI 28..54
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ A |
bassVel: | 8 . . . ' . . . . ' 7 . . . ' . . . 6 |
```
Sparse outlaw bass: a long root on 1, the same root on 3, and a single chromatic A at the end of the bar; the space is the point.

```pattern
style: outlaw-country
card: Country/Bass/outlaw-country
genre: Country
subgenre: outlaw-country
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-122
register: MIDI 28..54
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ 5 ~ ' ~ ~ ~ 6 |
bassVel: | 8 . . . ' . . . . ' 7 . 6 . ' . . . 6 |
```
Varies verseCell1 in 2 steps: a fifth on the 'and' of 3 and a sixth on the 'a' of 4.

```pattern
style: outlaw-country
card: Country/Bass/outlaw-country
genre: Country
subgenre: outlaw-country
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-122
register: MIDI 28..54
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' b7 ~ A ~ |
bassVel: | 8 . . . ' . . . . ' 7 . . . ' 7 . 8 . |
```
Holds the dry root through beats 1 and 2, then walks 5-b7-A in beats 3 and 4 with no decoration.

## 7. modern-country

```pattern
style: modern-country
card: Country/Bass/modern-country
genre: Country
subgenre: modern-country
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-126
register: MIDI 28..52
bass   : | R ~ . 8 ' . . 5 . ' R ~ . 8 ' . . 5 . |
bassVel: | 9 . . 7 ' . . 6 . ' 9 . . 7 ' . . 6 . |
```
The modern root-fifth pocket: root on 1, octave on the 'a', fifth on the 'and' of 2, repeated on beat 3; short notes, no sustain into the snare.

```pattern
style: modern-country
card: Country/Bass/modern-country
genre: Country
subgenre: modern-country
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-126
register: MIDI 28..52
bass   : | R ~ . 8 ' . . 5 . ' R ~ . 8 ' . 6 A . |
bassVel: | 9 . . 7 ' . . 6 . ' 9 . . 7 ' . 6 7 . |
```
Varies verseCell1 in 2 steps: the last two 16ths become 6-A, a pop-country pickup into the next bar.

```pattern
style: modern-country
card: Country/Bass/modern-country
genre: Country
subgenre: modern-country
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-126
register: MIDI 28..52
bass   : | R ~ . 8 ' . . 5 . ' 5 ~ 6 ~ ' b7 ~ A ~ |
bassVel: | 9 . . 7 ' . . 6 . ' 8 . 7 . ' 7 . 8 . |
```
Keeps the pocket through beat 2, then turns 5-6-b7-A across beats 3 and 4 with the same short articulation.

## 8. americana

```pattern
style: americana
card: Country/Bass/americana
genre: Country
subgenre: americana
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-112
register: MIDI 28..48
bass   : | R ~ ~ ~ ' ~ ~ 5 ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
bassVel: | 7 . . . ' . . 5 . ' 6 . . . ' . . . . |
```
An upright-flavoured americana line: a long root, one fifth on the 'and' of 2, the root again on 3, then air.

```pattern
style: americana
card: Country/Bass/americana
genre: Country
subgenre: americana
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-112
register: MIDI 28..48
bass   : | R ~ ~ ~ ' ~ ~ 5 ~ ' R ~ ~ ~ ' ~ ~ 8 ~ |
bassVel: | 7 . . . ' . . 5 . ' 6 . . . ' . . 5 . |
```
Varies verseCell1 in 1 step: a soft octave on the 'and' of 4.

```pattern
style: americana
card: Country/Bass/americana
genre: Country
subgenre: americana
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-112
register: MIDI 28..48
bass   : | R ~ ~ ~ ' ~ ~ 5 ~ ' 5 ~ 6 ~ ' b7 ~ A ~ |
bassVel: | 7 . . . ' . . 5 . ' 6 . 6 . ' 6 . 6 . |
```
Holds through beat 2, then walks 5-6-b7-A in the last two beats without raising the dynamics.

## 9. folk-rock

```pattern
style: folk-rock
card: Country/Bass/folk-rock
genre: Country
subgenre: folk-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-128
register: MIDI 28..54
bass   : | R . R . ' 5 . R . ' R . 8 . ' 5 . 6 . |
bassVel: | 8 . 7 . ' 7 . 7 . ' 8 . 7 . ' 7 . 7 . |
```
A driving folk-rock 8th line under the acoustic guitar: root, root, fifth, root through beats 1 and 2, then an octave and a sixth.

```pattern
style: folk-rock
card: Country/Bass/folk-rock
genre: Country
subgenre: folk-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-128
register: MIDI 28..54
bass   : | R . R . ' 5 . R . ' R . 8 . ' 5 . A . |
bassVel: | 8 . 7 . ' 7 . 7 . ' 8 . 7 . ' 7 . 7 . |
```
Varies verseCell1 in 1 step: a chromatic A closes the bar into the chorus.

```pattern
style: folk-rock
card: Country/Bass/folk-rock
genre: Country
subgenre: folk-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-128
register: MIDI 28..54
bass   : | R . R . ' 5 . R . ' 5 . 6 . ' b7 . A . |
bassVel: | 8 . 7 . ' 7 . 7 . ' 7 . 7 . ' 7 . 8 . |
```
Keeps the 8th pulse through beat 2, then turns 5-6-b7-A across beats 3 and 4.

## 10. country-ballad

```pattern
style: country-ballad
card: Country/Bass/country-ballad
genre: Country
subgenre: country-ballad
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 62-78
register: MIDI 28..48
bass   : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ |
bassVel: | 7 . . . ' . . . . ' 6 . . . |
```
The 3/4 ballad foundation: a long root on 1, a fifth on beat 3, nothing on beat 2 so the piano and steel can fill it.

```pattern
style: country-ballad
card: Country/Bass/country-ballad
genre: Country
subgenre: country-ballad
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 62-78
register: MIDI 28..48
bass   : | R ~ ~ ~ ' 3 ~ ~ ~ ' 5 ~ ~ ~ |
bassVel: | 7 . . . ' 5 . . . ' 6 . . . |
```
Varies verseCell1 in 1 step: a third on beat 2 as a gentle lift into beat 3.

```pattern
style: country-ballad
card: Country/Bass/country-ballad
genre: Country
subgenre: country-ballad
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 62-78
register: MIDI 28..48
bass   : | R ~ ~ ~ ' 5 ~ ~ ~ ' 6 ~ A ~ |
bassVel: | 7 . . . ' 6 . . . ' 6 . 6 . |
```
Keeps the root on beat 1, then turns beats 2 and 3 with 5-6-A under the vocal tag.
