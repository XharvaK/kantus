# Country / Guitar: Pattern Figures

Structure-only idiomatic guitar figures for all ten Country styles. Pitched lanes use one token per step, `'` between groups and `|` between bars; every held note is written as `~` so Kantus knows its length, and every attack has a velocity token. Voicings are chord-relative: `[shell]` carries two or three notes, `[open5]` exactly root and fifth, `[mono]` one note. Real timing and velocity feel come from recorded performances (see `_datasets/`), never from these blocks.

## 1. country-two-beat

```pattern
style: country-two-beat
card: Country/Guitar/country-two-beat
genre: Country
subgenre: country-two-beat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 5+8 ~ ~ ~ ' R+3+5 ~ ~ ~ |
guitarVel     : | 7 . . . ' 6 . . . ' 5 . . . ' 6 . . . |
```
The acoustic boom-chuck: a low root-fifth dyad on beat 1, a three-note chuck on beat 2, the fifth-octave boom on beat 3 and the chuck again on beat 4. Every chord is held for its beat and released as the next one starts.

```pattern
style: country-two-beat
card: Country/Guitar/country-two-beat
genre: Country
subgenre: country-two-beat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 5+8 ~ ~ ~ ' 5+8 ~ 6+b7 ~ |
guitarVel     : | 7 . . . ' 6 . . . ' 5 . . . ' 6 . 5 . |
```
Varies verseCell1 in two steps: beat 4 becomes a fifth-octave boom and the 'and' of 4 adds a sixth-flat-seventh dyad, the classic two-beat walk into the next chord.

```pattern
style: country-two-beat
card: Country/Guitar/country-two-beat
genre: Country
subgenre: country-two-beat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 5+8 ~ 6+b7 ~ ' b7+8 ~ R+5 ~ |
guitarVel     : | 7 . . . ' 6 . . . ' 5 . 5 . ' 5 . 6 . |
```
Beats 1 and 2 keep the boom-chuck; beats 3 and 4 walk up 5-6-b7 before landing on the root-fifth boom, the turn every two-beat song uses at the end of a verse.

```pattern
style: country-two-beat
card: Country/Guitar/country-two-beat
genre: Country
subgenre: country-two-beat
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
progression: | G | C | G | D | G | C | G | D7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 5+8 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 5+8 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' 5+8 ~ ~ ~ ' 5+8 ~ ~ ~ | R+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 5+8 ~ ~ ~ ' 5+8 . 6+b7 ~ | R+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 5+8 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 5+8 ~ ~ ~ ' R+3+5 ~ ~ ~ | R+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' 5+8 ~ ~ ~ ' R+3+5 ~ 6+b7 ~ | R+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 5+8 . 6+b7 . ' b7+8 . R+5 ~ |
guitarVel     : | 7 . . . ' 6 . . . ' 5 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 5 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 5 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 5 . . . ' 6 . 5 . | 7 . . . ' 6 . . . ' 5 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 5 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 5 . . . ' 6 . 6 . | 7 . . . ' 6 . . . ' 5 . 5 . ' 6 . 7 . |```
Bars 1, 2, 5 and 6 are the plain boom-chuck. Bar 3 lifts the beat-2 chuck to an add9 shape and moves the beat-4 chuck down to a fifth-octave boom (2 steps). Bar 4 doubles beat 4 with a fifth-octave boom and a sixth-flat-seventh dyad on the 'and' of 4 (3 steps, last beat only). Bar 7 lifts the beat-2 chuck and answers on the 'and' of 4 (2 steps). Bar 8 runs 5-6-b7 into the root-fifth boom across beats 3 and 4 (6 steps).

```pattern
style: country-two-beat
card: Country/Guitar/country-two-beat
genre: Country
subgenre: country-two-beat
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
progression: | C | G | D | G | C | G | D7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..82
guitar[shell] : | R+5+8 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' 5+8+R ~ ~ ~ ' 3+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' 5+8+R ~ ~ ~ ' 3+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' R+3+9 ~ ~ ~ ' 5+8+R ~ ~ ~ ' 5+8+R ~ ~ ~ | R+5+8 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' 5+8+R ~ ~ ~ ' 5+8+R . 6+b7 ~ | R+5+8 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' 5+8+R ~ ~ ~ ' 3+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' 5+8+R ~ ~ ~ ' 3+5+8 ~ ~ ~ | R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' 5+8+R ~ ~ ~ ' 3+5+8 ~ 6+b7 ~ | R+5+8 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' 5+8+R . 6+b7 . ' b7+8 . R+5+8 ~ |
guitarVel     : | 8 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 7 . . . ' 7 . 6 . | 8 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 7 . . . ' 7 . . . | 8 . . . ' 7 . . . ' 7 . . . ' 7 . 6 . | 8 . . . ' 7 . . . ' 7 . 6 . ' 7 . 8 . |```
The chorus moves the boom an octave up and fills every beat with a three-note shell, so the same two-beat reads as a brighter strum. Bars 1, 2, 5 and 6 are the anchor. Bar 3 lifts the beat-2 chuck to a root-third-ninth shape and repeats the fifth-octave boom on beat 4 (2 steps). Bar 4 closes beat 4 with a fifth-octave boom and a sixth-flat-seventh dyad on the 'and' of 4 (3 steps). Bar 7 drops beat 1 to a root-third-fifth shell and answers on the 'and' of 4 (2 steps). Bar 8 runs the 5-6-b7 figure through beats 3 and 4 (6 steps) at chorus weight.

## 2. train-beat

```pattern
style: train-beat
card: Country/Guitar/train-beat
genre: Country
subgenre: train-beat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-160
register: MIDI 45..76
guitar[shell] : | . . . . ' R+3+5 . . . ' . . . . ' R+3+5 . . . |
guitarVel     : | . . . . ' 6 . . . ' . . . . ' 7 . . . |
```
A dry chop on 2 and 4 only, each chord cut short so the snare roll owns the 16th subdivision. The guitar leaves beats 1 and 3 to the bass and kick.

```pattern
style: train-beat
card: Country/Guitar/train-beat
genre: Country
subgenre: train-beat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-160
register: MIDI 45..76
guitar[shell] : | . . . . ' R+3+5 . . . ' . . . . ' R+3+5 . 6+b7 . |
guitarVel     : | . . . . ' 6 . . . ' . . . . ' 7 . 5 . |
```
Varies verseCell1 in one step: a sixth-flat-seventh dyad on the 'and' of 4 leans the last chop into the next bar.

```pattern
style: train-beat
card: Country/Guitar/train-beat
genre: Country
subgenre: train-beat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-160
register: MIDI 45..76
guitar[shell] : | . . . . ' R+3+5 . . . ' 5+8 . 6+b7 . ' R+5 ~ ~ ~ |
guitarVel     : | . . . . ' 6 . . . ' 5 . 5 . ' 7 . . . |
```
Keeps the chop on beat 2, then beats 3 and 4 walk 5-6-b7 and land on a held root-fifth boom, so the roll can stop cleanly on the next downbeat.

## 3. honky-tonk

```pattern
style: honky-tonk
card: Country/Guitar/honky-tonk
genre: Country
subgenre: honky-tonk
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ R+3+5 ~ ~ ' 5+8 ~ ~ R+3+5 ~ ~ ' R+5 ~ ~ R+3+5 ~ ~ ' 5+8 ~ ~ R+3+5 ~ ~ |
guitarVel     : | 7 . . 6 . . ' 6 . . 5 . . ' 7 . . 6 . . ' 6 . . 5 . . |
```
The shuffle boom-chuck-a: an alternating root-fifth bass on the beat and a short chuck on the swung eighth of every beat, the guitar locking to the walking bass and the rim click.

```pattern
style: honky-tonk
card: Country/Guitar/honky-tonk
genre: Country
subgenre: honky-tonk
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ R+3+5 ~ ~ ' 5+8 ~ ~ R+3+5 ~ ~ ' R+5 ~ ~ R+3+5 ~ ~ ' 5+8 ~ ~ 6+b7 ~ ~ |
guitarVel     : | 7 . . 6 . . ' 6 . . 5 . . ' 7 . . 6 . . ' 6 . . 5 . . |
```
Varies verseCell1 in one step: the last chuck of the bar becomes a sixth-flat-seventh dyad on the swung eighth of beat 4, a shuffle pickup into the next chord.

```pattern
style: honky-tonk
card: Country/Guitar/honky-tonk
genre: Country
subgenre: honky-tonk
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 45..79
guitar[shell] : | R+5 ~ ~ R+3+5 ~ ~ ' 5+8 ~ ~ R+3+5 ~ ~ ' 5+8 ~ ~ 6+b7 ~ ~ ' b7+8 ~ ~ R+3+5 ~ ~ |
guitarVel     : | 7 . . 6 . . ' 6 . . 5 . . ' 6 . . 5 . . ' 6 . . 6 . . |
```
Beats 1 and 2 keep the shuffle comp; beats 3 and 4 walk 5-6-b7 before the last chuck, the two-bar turnaround compressed into one bar.

## 4. western-swing

```pattern
style: western-swing
card: Country/Guitar/western-swing
genre: Country
subgenre: western-swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
register: MIDI 45..79
guitar[shell] : | R+3+5 . . . . . ' R+3+5 . . R+3+5 . . ' R+3+5 . . . . . ' R+3+5 . . R+3+5 . . |
guitarVel     : | 6 . . . . . ' 5 . . 5 . . ' 6 . . . . . ' 6 . . 5 . . |
```
Four-to-the-bar chords with a short, damped Freddie Green attack, plus a swung push on the 'and' of 2 and 4 where the horns leave a gap. The guitar is a drum with pitch.

```pattern
style: western-swing
card: Country/Guitar/western-swing
genre: Country
subgenre: western-swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
register: MIDI 45..79
guitar[shell] : | R+3+5 . . . . . ' R+3+5 . . R+3+5 . . ' R+3+5 . . . . . ' R+3+5 . . R+3+9 . . |
guitarVel     : | 6 . . . . . ' 5 . . 5 . . ' 6 . . . . . ' 6 . . 5 . . |
```
Varies verseCell1 in one step: the last push on the 'and' of 4 opens to a root-third-ninth shell, the colour the piano and horns share.

```pattern
style: western-swing
card: Country/Guitar/western-swing
genre: Country
subgenre: western-swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
register: MIDI 45..79
guitar[shell] : | R+3+5 . . . . . ' R+3+5 . . R+3+5 . . ' 5+8+3 . . . . . ' R+3+5 . . 6+8+3 . . |
guitarVel     : | 6 . . . . . ' 5 . . 5 . . ' 6 . . . . . ' 6 . . 5 . . |
```
Beats 1 and 2 hold the four-to-the-bar comp; beat 3 turns the shell over to a fifth-octave-third voicing and beat 4 answers with a sixth-octave-third shape, a dance-band turnaround.

## 5. bluegrass

```pattern
style: bluegrass
card: Country/Guitar/bluegrass
genre: Country
subgenre: bluegrass
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-170
register: MIDI 43..79
guitar[mono] : | R ~ ~ ~ ' 5 ~ ~ ~ ' R ~ 3 ~ ' 5 ~ 6 ~ |
guitarVel    : | 7 . . . ' 6 . . . ' 7 . 5 . ' 6 . 5 . |
```
A flatpicked bass run rather than a strum: root and fifth on the quarters, then a third-fifth-sixth walk in the second half that hands the next chord to the mandolin chop. One note at a time, no chord blocks.

```pattern
style: bluegrass
card: Country/Guitar/bluegrass
genre: Country
subgenre: bluegrass
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-170
register: MIDI 43..79
guitar[mono] : | R ~ ~ ~ ' 5 ~ ~ ~ ' R ~ 3 ~ ' 6 ~ b7 ~ |
guitarVel    : | 7 . . . ' 6 . . . ' 7 . 5 . ' 6 . 5 . |
```
Varies verseCell1 in two steps: the run ends 6-b7 instead of 5-6, the modal colour that leads into a minor or a seventh chord.

```pattern
style: bluegrass
card: Country/Guitar/bluegrass
genre: Country
subgenre: bluegrass
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-170
register: MIDI 43..79
guitar[mono] : | R ~ ~ ~ ' 5 ~ ~ ~ ' 3 ~ 5 ~ ' 6 ~ b7 ~ |
guitarVel    : | 7 . . . ' 6 . . . ' 5 . 6 . ' 6 . 5 . |
```
Beats 1 and 2 keep the root-fifth quarters; beats 3 and 4 run 3-5-6-b7, the G-run shape that ends a bluegrass verse and sets up the tag.

## 6. outlaw-country

```pattern
style: outlaw-country
card: Country/Guitar/outlaw-country
genre: Country
subgenre: outlaw-country
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 45..82
guitar[mono] : | . . 5 . ' . . 3 . ' . . . . ' . 2 . . |
guitarVel    : | . . 6 . ' . . 5 . ' . . . . ' . 6 . . |
```
A clipped Telecaster fill in the gaps of the vocal: one note on the 'and' of 1, one on the 'and' of 2, and a two-note answer on the 'e' of 4. The strings are damped with the palm, so every note is short and dry.

```pattern
style: outlaw-country
card: Country/Guitar/outlaw-country
genre: Country
subgenre: outlaw-country
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 45..82
guitar[mono] : | . . 3 . ' . . 5 . ' . . . . ' . 4 . . |
guitarVel    : | . . 6 . ' . . 5 . ' . . . . ' . 6 . . |
```
Varies verseCell1 in three steps: the same gaps now answer 3 then 5, and the last note becomes a fourth on the 'e' of 4, so the fill rises instead of falling.

```pattern
style: outlaw-country
card: Country/Guitar/outlaw-country
genre: Country
subgenre: outlaw-country
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 45..82
guitar[mono] : | . . 5 . ' . . 3 . ' 5 . 6 . ' b7 . R . |
guitarVel    : | . . 6 . ' . . 5 . ' 6 . 6 . ' 6 . 7 . |
```
Beats 1 and 2 keep the gap fills; beats 3 and 4 climb 5-6-b7-R in clipped eighths, the Telecaster turnaround that pushes the last chorus.

## 7. modern-country

```pattern
style: modern-country
card: Country/Guitar/modern-country
genre: Country
subgenre: modern-country
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 40..79
guitar[open5] : | R+5 . R+5 . ' R+5 . R+5 . ' 5+8 . 5+8 . ' R+5 . R+5 . |
guitarVel     : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . |
```
The modern country acoustic drive: root-fifth power chords on straight 8ths, damped between attacks, with the fifth-octave shape on beat 3 so the loop moves without changing chord. It sits under the vocal and leaves the 16th shaker to the percussion.

```pattern
style: modern-country
card: Country/Guitar/modern-country
genre: Country
subgenre: modern-country
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 40..79
guitar[open5] : | R+5 . R+5 . ' 5+8 . R+5 . ' 5+8 . R+5 . ' R+5 . R+5 . |
guitarVel     : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . |
```
Varies verseCell1 in two steps: the second 8th of beat 2 moves to the fifth-octave shape and the second 8th of beat 3 returns to the root-fifth, a small syncopation that keeps the loop from sounding quantised.

```pattern
style: modern-country
card: Country/Guitar/modern-country
genre: Country
subgenre: modern-country
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 40..79
guitar[shell] : | R+5 . R+5 . ' R+5 . R+5 . ' 5+8 . 6+b7 . ' b7+8 . R+5 . |
guitarVel     : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 6 . |
```
Beats 1 and 2 keep the 8th drive; beats 3 and 4 walk 5-6-b7 up to the root-fifth, so the loop hands the chorus a rising pickup.

## 8. americana

```pattern
style: americana
card: Country/Guitar/americana
genre: Country
subgenre: americana
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-120
register: MIDI 45..79
guitar[mono] : | R ~ 5 ~ ' 3 ~ 5 ~ ' R ~ 5 ~ ' 3 ~ 2 ~ |
guitarVel    : | 6 . 5 . ' 5 . 4 . ' 5 . 4 . ' 4 . 4 . |
```
A loose fingerpicked pattern, one note at a time: root on 1, fifth on the 'and', third and fifth through the middle, and a second on the 'and' of 4 that leans back into the bar. The thumb keeps the root, the fingers do the rest.

```pattern
style: americana
card: Country/Guitar/americana
genre: Country
subgenre: americana
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-120
register: MIDI 45..79
guitar[mono] : | R ~ 5 ~ ' 3 ~ 5 ~ ' R ~ R ~ ' 3 ~ 6 ~ |
guitarVel    : | 6 . 5 . ' 5 . 4 . ' 5 . 4 . ' 4 . 4 . |
```
Varies verseCell1 in two steps: the middle note returns to the root and the last note becomes a sixth, the small harmonic lift an americana verse uses before the chorus.

```pattern
style: americana
card: Country/Guitar/americana
genre: Country
subgenre: americana
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-120
register: MIDI 45..79
guitar[mono] : | R ~ 5 ~ ' 3 ~ 5 ~ ' 5 ~ 6 ~ ' b7 ~ R ~ |
guitarVel    : | 6 . 5 . ' 5 . 4 . ' 5 . 5 . ' 5 . 6 . |
```
Beats 1 and 2 keep the fingerpicked figure; beats 3 and 4 walk 5-6-b7 back to the root, played quietly so the last vocal line stays in front.

## 9. folk-rock

```pattern
style: folk-rock
card: Country/Guitar/folk-rock
genre: Country
subgenre: folk-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-135
register: MIDI 45..79
guitar[triad] : | R+3+5 ~ R+3+5 ~ ' R+3+5 ~ R+3+5 ~ ' R+3+5 ~ R+3+5 ~ ' R+3+5 ~ R+3+5 ~ |
guitarVel     : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . |
```
Twelve-string-style straight 8th strums with the top strings ringing: a full triad on every 8th, accented on the beat and lighter on the 'and'. No syncopation; the drive comes from the constant right hand.

```pattern
style: folk-rock
card: Country/Guitar/folk-rock
genre: Country
subgenre: folk-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-135
register: MIDI 45..79
guitar[triad] : | R+3+5 ~ R+3+5 ~ ' R+3+5 ~ R+3+5 ~ ' 3+5+8 ~ R+3+5 ~ ' R+3+5 ~ 3+5+8 ~ |
guitarVel     : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . |
```
Varies verseCell1 in two steps: the second 8th of beat 3 and the second 8th of beat 4 move to a first-inversion triad, a small jangle that lifts the end of the bar.

```pattern
style: folk-rock
card: Country/Guitar/folk-rock
genre: Country
subgenre: folk-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-135
register: MIDI 45..79
guitar[triad] : | R+3+5 ~ R+3+5 ~ ' R+3+5 ~ R+3+5 ~ ' 3+5+8 ~ 3+5+8 ~ ' R+3+5 ~ R+3+5 ~ |
guitarVel     : | 6 . 5 . ' 6 . 5 . ' 6 . 6 . ' 6 . 5 . |
```
Beats 1 and 2 keep the 8th strums; beats 3 and 4 move to the first-inversion triad and back, a two-beat lift into the chorus.

## 10. country-ballad

```pattern
style: country-ballad
card: Country/Guitar/country-ballad
genre: Country
subgenre: country-ballad
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 60-80
register: MIDI 45..76
guitar[mono] : | R ~ ~ ~ ' 3 ~ ~ ~ ' 5 ~ ~ ~ |
guitarVel    : | 6 . . . ' 5 . . . ' 5 . . . |
```
The 3/4 ballad guitar: one slow broken chord per bar, root on 1, third on 2, fifth on 3, each note left to ring. No strumming, no fills while the vocal is moving.

```pattern
style: country-ballad
card: Country/Guitar/country-ballad
genre: Country
subgenre: country-ballad
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 60-80
register: MIDI 45..76
guitar[mono] : | R ~ ~ ~ ' 3 ~ ~ ~ ' 5 ~ 2 ~ |
guitarVel    : | 6 . . . ' 5 . . . ' 5 . 4 . |
```
Varies verseCell1 in one step: a second appears on the 'and' of 3 as a quiet pickup back to the root.

```pattern
style: country-ballad
card: Country/Guitar/country-ballad
genre: Country
subgenre: country-ballad
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 60-80
register: MIDI 45..76
guitar[mono] : | R ~ ~ ~ ' 5 ~ 6 ~ ' b7 ~ A ~ |
guitarVel    : | 6 . . . ' 5 . 5 . ' 5 . 5 . |
```
Beat 1 holds the root; beats 2 and 3 walk 5-6-b7 and a chromatic A into the last chord, the ballad turnaround played as single notes, not chords.
