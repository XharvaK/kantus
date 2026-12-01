# Country / Strings: Pattern Figures

Structure-only idiomatic fiddle, pedal-steel and string-section figures for all ten Country styles. Pitched lanes use one token per step, `'` between groups and `|` between bars; every held note is written as `~` so Kantus knows its length, and every attack has a velocity token. Voicings are chord-relative: `[mono]` is a single line, `[shell]` a two- or three-note fiddle double stop or steel harmony, `[triad]` a three-part section, `[cluster]` a four-note pad. The 3/4 ballad runs on 12 steps, the shuffles and swings on 24.

## 1. country-two-beat

```pattern
style: country-two-beat
card: Country/Strings/country-two-beat
genre: Country
subgenre: country-two-beat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 55..84
strings[mono] : | . . . . ' . . . . ' 3 ~ 5 ~ ' 6 ~ ~ ~ |
stringsVel    : | . . . . ' . . . . ' 6 . 5 . ' 6 . . . |
```
A single fiddle answers only after the vocal line: beats 1 and 2 are silent, then a third, a fifth and a sixth fall into the gap at the end of the phrase. Nothing plays under the singer.

```pattern
style: country-two-beat
card: Country/Strings/country-two-beat
genre: Country
subgenre: country-two-beat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 55..84
strings[mono] : | . . . . ' . . . . ' 3 ~ 5 ~ ' 6 ~ 5 ~ |
stringsVel    : | . . . . ' . . . . ' 6 . 5 . ' 6 . 5 . |
```
Varies verseCell1 in one step: the answer falls back to the fifth instead of holding the sixth, so the fiddle closes the phrase rather than opening it.

```pattern
style: country-two-beat
card: Country/Strings/country-two-beat
genre: Country
subgenre: country-two-beat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 55..84
strings[mono] : | . . . . ' . . . . ' 5 ~ 6 ~ ' b7 ~ A ~ |
stringsVel    : | . . . . ' . . . . ' 5 . 5 . ' 5 . 6 . |
```
Beats 1 and 2 stay open for the vocal; beats 3 and 4 walk 5-6-b7 and a chromatic A into the next chord, the fiddle turnaround that hands the verse back to the singer.

```pattern
style: country-two-beat
card: Country/Strings/country-two-beat
genre: Country
subgenre: country-two-beat
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
progression: | G | C | G | D | G | C | G | D7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
strings[mono] : | . . . . ' . . . . ' 3 ~ 5 ~ ' 6 ~ ~ ~ | . . . . ' . . . . ' 3 ~ 5 ~ ' 6 ~ ~ ~ | . . . . ' . . . . ' 3 ~ 5 ~ ' 5 ~ 3 ~ | . . . . ' . . . . ' 3 ~ 5 ~ ' 5 ~ 6 ~ | . . . . ' . . . . ' 3 ~ 5 ~ ' 6 ~ ~ ~ | . . . . ' . . . . ' 3 ~ 5 ~ ' 6 ~ ~ ~ | . . . . ' . . . . ' 2 ~ 6 ~ ' 6 ~ ~ ~ | . . . . ' . . . . ' 5 . 6 . ' b7 . R ~ |
stringsVel    : | . . . . ' . . . . ' 6 . 5 . ' 6 . . . | . . . . ' . . . . ' 6 . 5 . ' 6 . . . | . . . . ' . . . . ' 6 . 5 . ' 5 . 5 . | . . . . ' . . . . ' 6 . 5 . ' 5 . 6 . | . . . . ' . . . . ' 6 . 5 . ' 6 . . . | . . . . ' . . . . ' 6 . 5 . ' 6 . . . | . . . . ' . . . . ' 5 . 5 . ' 6 . . . | . . . . ' . . . . ' 6 . 5 . ' 5 . 6 . |```
Bars 1, 2, 5 and 6 give the same three-note answer after the vocal. Bar 3 closes the answer on the fifth and adds a lower third on the 'and' of 4 (2 steps). Bar 4 ends on a sixth instead of a held note (2 steps, last beat only). Bar 7 starts the answer on the second and rises to the sixth (2 steps). Bar 8 turns beats 3 and 4 into a 5-6-b7-R walk (7 steps).

```pattern
style: country-two-beat
card: Country/Strings/country-two-beat
genre: Country
subgenre: country-two-beat
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
progression: | C | G | D | G | C | G | D7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 58..86
strings[mono] : | . . . . ' 3 ~ 5 ~ ' 6 ~ 8 ~ ' 5 ~ ~ ~ | . . . . ' 3 ~ 5 ~ ' 6 ~ 8 ~ ' 5 ~ ~ ~ | . . . . ' 3 ~ 5 ~ ' 6 ~ 6 ~ ' 3 ~ ~ ~ | . . . . ' 3 ~ 5 ~ ' 6 ~ 8 ~ ' 6 . 5 ~ | . . . . ' 3 ~ 5 ~ ' 6 ~ 8 ~ ' 5 ~ ~ ~ | . . . . ' 3 ~ 5 ~ ' 6 ~ 8 ~ ' 5 ~ ~ ~ | . . . . ' 3 ~ 5 ~ ' 6 ~ b7 ~ ' R ~ ~ ~ | . . . . ' 3 ~ 5 ~ ' b7 . 8 . ' R . 5 ~ |
stringsVel    : | . . . . ' 6 . 5 . ' 6 . 5 . ' 6 . . . | . . . . ' 6 . 5 . ' 6 . 5 . ' 6 . . . | . . . . ' 6 . 5 . ' 6 . 5 . ' 5 . . . | . . . . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . | . . . . ' 6 . 5 . ' 6 . 5 . ' 6 . . . | . . . . ' 6 . 5 . ' 6 . 5 . ' 6 . . . | . . . . ' 6 . 5 . ' 6 . 5 . ' 5 . . . | . . . . ' 6 . 5 . ' 5 . 5 . ' 6 . 6 . |```
The chorus fiddle enters a beat earlier and climbs to the octave, an octave above the verse. Bars 1, 2, 5 and 6 are the anchor. Bar 3 turns the octave down to the sixth and closes on the third (2 steps). Bar 4 ends with a short sixth-fifth pair (3 steps, last beat only). Bar 7 moves the climb to the flat seventh and lands on the root (2 steps). Bar 8 turns beats 3 and 4 into a b7-8-R-5 run (6 steps) and is louder than the verse in every bar.

## 2. train-beat

```pattern
style: train-beat
card: Country/Strings/train-beat
genre: Country
subgenre: train-beat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-160
register: MIDI 55..84
strings[mono] : | 5 ~ ~ ~ ' ~ ~ ~ ~ ' 3 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel    : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
A long bowed note on the fifth, then a long third under the snare roll. The fiddle is a drone colour, not a rhythmic part: two bow changes per bar, no 16ths, nothing that competes with the train.

```pattern
style: train-beat
card: Country/Strings/train-beat
genre: Country
subgenre: train-beat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-160
register: MIDI 55..84
strings[mono] : | 5 ~ ~ ~ ' ~ ~ ~ ~ ' 2 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel    : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in one step: the second bow lands on the second instead of the third, a darker colour for a minor verse.

```pattern
style: train-beat
card: Country/Strings/train-beat
genre: Country
subgenre: train-beat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-160
register: MIDI 55..84
strings[mono] : | 5 ~ ~ ~ ' ~ ~ ~ ~ ' 6 ~ ~ ~ ' b7 ~ ~ ~ |
stringsVel    : | 5 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Beats 1 and 2 hold the fifth; beats 3 and 4 step up to the sixth and the flat seventh, a two-note rise that marks the end of the verse without breaking the roll.

## 3. honky-tonk

```pattern
style: honky-tonk
card: Country/Strings/honky-tonk
genre: Country
subgenre: honky-tonk
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 55..84
strings[mono] : | . . . . . . ' . . . . . . ' . . . . 3 ~ ' 5 ~ 6 ~ b7 ~ |
stringsVel    : | . . . . . . ' . . . . . . ' . . . . 6 . ' 5 . 5 . 5 . |
```
The fiddle stays out of the first two beats, then answers with a swung triplet figure on the third and fourth: third on the last triplet of 3, then a 5-6-b7 climb. The line is played with a short bow so the triplets match the piano's right hand.

```pattern
style: honky-tonk
card: Country/Strings/honky-tonk
genre: Country
subgenre: honky-tonk
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 55..84
strings[mono] : | . . . . . . ' . . . . . . ' . . . . 3 ~ ' 5 ~ 5 ~ b7 ~ |
stringsVel    : | . . . . . . ' . . . . . . ' . . . . 6 . ' 5 . 5 . 5 . |
```
Varies verseCell1 in one step: the middle note of the climb stays on the fifth instead of rising to the sixth, a flatter, more old-fashioned answer.

```pattern
style: honky-tonk
card: Country/Strings/honky-tonk
genre: Country
subgenre: honky-tonk
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 55..84
strings[mono] : | . . . . . . ' . . . . . . ' 5 ~ 6 ~ b7 ~ ' R ~ ~ ~ ~ ~ |
stringsVel    : | . . . . . . ' . . . . . . ' 5 . 5 . 5 . ' 6 . . . . . |
```
Beats 1 and 2 stay open; beats 3 and 4 walk 5-6-b7 and land on the root, held through the bar line so the next verse starts under the fiddle's ring.

## 4. western-swing

```pattern
style: western-swing
card: Country/Strings/western-swing
genre: Country
subgenre: western-swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
register: MIDI 55..84
strings[shell] : | . . . R+3 . . ' . . . 5+7 . . ' . . . R+3 . . ' . . . 6+8 . . |
stringsVel     : | . . . 6 . . ' . . . 5 . . ' . . . 6 . . ' . . . 5 . . |
```
A written two-fiddle section in thirds and sixths: a short two-note double stop on the swung eighth of every beat, the fiddle reading the same offbeat pushes as the horns. The bow is short and the chord is released as soon as it speaks.

```pattern
style: western-swing
card: Country/Strings/western-swing
genre: Country
subgenre: western-swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
register: MIDI 55..84
strings[shell] : | . . . R+3 . . ' . . . 5+7 . . ' . . . R+3 . . ' . . . 5+7 . . |
stringsVel     : | . . . 6 . . ' . . . 5 . . ' . . . 6 . . ' . . . 5 . . |
```
Varies verseCell1 in one step: the last push drops from a sixth to a fifth, so the section closes on the interval the horns leave open.

```pattern
style: western-swing
card: Country/Strings/western-swing
genre: Country
subgenre: western-swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
register: MIDI 55..84
strings[shell] : | . . . R+3 . . ' . . . 5+7 . . ' . . . 5+8+3 . . ' . . . R+3 . . |
stringsVel     : | . . . 6 . . ' . . . 5 . . ' . . . 6 . . ' . . . 5 . . |
```
Beats 1 and 2 keep the offbeat double stops; beat 3 opens to a three-note fifth-octave-third shape and beat 4 lands on a root-third dyad, a section turnaround into the next chorus.

## 5. bluegrass

```pattern
style: bluegrass
card: Country/Strings/bluegrass
genre: Country
subgenre: bluegrass
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-170
register: MIDI 55..84
strings[mono] : | R ~ 3 ~ ' 5 ~ 6 ~ ' 5 ~ 3 ~ ' 2 ~ R ~ |
stringsVel    : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 5 . 6 . |
```
A fiddle break line in continuous 8ths: root, third, fifth and sixth over the chord, then back down through the third to the second and root. The bow is separate on every note, with a slight accent on the first note of each beat, the bluegrass drive without a drummer.

```pattern
style: bluegrass
card: Country/Strings/bluegrass
genre: Country
subgenre: bluegrass
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-170
register: MIDI 55..84
strings[mono] : | R ~ 3 ~ ' 5 ~ b7 ~ ' 5 ~ 3 ~ ' 5 ~ R ~ |
stringsVel    : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 5 . 6 . |
```
Varies verseCell1 in two steps: the sixth becomes a flat seventh and the last second becomes a fifth, the bluesy bluegrass colour that points at the next chord.

```pattern
style: bluegrass
card: Country/Strings/bluegrass
genre: Country
subgenre: bluegrass
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-170
register: MIDI 55..84
strings[mono] : | R ~ 3 ~ ' 5 ~ 6 ~ ' 5 ~ 6 ~ ' b7 ~ R ~ |
stringsVel    : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 7 . |
```
Beats 1 and 2 keep the break line; beats 3 and 4 climb 5-6-b7 into the root, the run a fiddle uses to hand the break to the next instrument.

## 6. outlaw-country

```pattern
style: outlaw-country
card: Country/Strings/outlaw-country
genre: Country
subgenre: outlaw-country
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 52..84
strings[mono] : | 5 ~ ~ ~ ' ~ ~ 3 ~ ' ~ ~ ~ ~ ' . . . . |
stringsVel    : | 5 . . . ' . . 4 . ' . . . . ' . . . . |
```
Pedal steel rather than fiddle: a long fifth, a long third, then silence. The bar is a slide and a hold, and the rests are as written as the notes, because the steel is answering a vocal that needs the space.

```pattern
style: outlaw-country
card: Country/Strings/outlaw-country
genre: Country
subgenre: outlaw-country
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 52..84
strings[mono] : | 5 ~ ~ ~ ' ~ ~ 2 ~ ' ~ ~ ~ ~ ' . . . . |
stringsVel    : | 5 . . . ' . . 4 . ' . . . . ' . . . . |
```
Varies verseCell1 in one step: the second note falls to the second instead of the third, a darker steel answer for the minor-leaning outlaw verse.

```pattern
style: outlaw-country
card: Country/Strings/outlaw-country
genre: Country
subgenre: outlaw-country
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 52..84
strings[mono] : | 5 ~ ~ ~ ' ~ ~ 3 ~ ' 6 ~ b7 ~ ' ~ ~ ~ ~ |
stringsVel    : | 5 . . . ' . . 4 . ' 5 . 5 . ' . . . . |
```
Beats 1 and 2 hold the fifth and third; beats 3 and 4 slide up to the sixth and flat seventh and hold, a steel turnaround that lets the guitar take the last fill.

## 7. modern-country

```pattern
style: modern-country
card: Country/Strings/modern-country
genre: Country
subgenre: modern-country
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 48..84
strings[cluster] : | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel       : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
A wide string pad: one four-note add9 cluster on beat 1 and one on beat 3, each held to the next attack. The pad sits under the vocal and gives the chorus its lift when it opens an octave higher.

```pattern
style: modern-country
card: Country/Strings/modern-country
genre: Country
subgenre: modern-country
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 48..84
strings[cluster] : | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel       : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
Varies verseCell1 in one step: the beat-3 cluster moves to a first-inversion add9, a small voice-leading change under the last line of the verse.

```pattern
style: modern-country
card: Country/Strings/modern-country
genre: Country
subgenre: modern-country
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 48..84
strings[cluster] : | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ 3+5+8+9 ~ ' R+3+5+9 ~ ~ ~ |
stringsVel       : | 6 . . . ' . . . . ' 6 . 5 . ' 6 . . . |
```
Beats 1 and 2 hold the pad; beat 3 re-voices to the first inversion and beat 4 returns to the root cluster, so the section hands the chorus a held add9.

## 8. americana

```pattern
style: americana
card: Country/Strings/americana
genre: Country
subgenre: americana
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-120
register: MIDI 52..84
strings[mono] : | . . . . ' 3 ~ 5 ~ ' ~ ~ ~ ~ ' . . . . |
stringsVel    : | . . . . ' 4 . 4 . ' . . . . ' . . . . |
```
A pedal-steel answer in the second beat only: a third and a fifth, both held, then silence for the rest of the bar. The steel is a colour under the voice, not a counter-melody.

```pattern
style: americana
card: Country/Strings/americana
genre: Country
subgenre: americana
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-120
register: MIDI 52..84
strings[mono] : | . . . . ' 2 ~ 6 ~ ' ~ ~ ~ ~ ' . . . . |
stringsVel    : | . . . . ' 4 . 4 . ' . . . . ' . . . . |
```
Varies verseCell1 in two steps: the answer starts on the second and rises to the sixth, a wider interval that lifts the end of the verse.

```pattern
style: americana
card: Country/Strings/americana
genre: Country
subgenre: americana
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-120
register: MIDI 52..84
strings[mono] : | . . . . ' 3 ~ 5 ~ ' 5 ~ 6 ~ ' b7 ~ R ~ |
stringsVel    : | . . . . ' 4 . 4 . ' 4 . 4 . ' 4 . 4 . |
```
Beat 1 stays open; beat 2 keeps the third-fifth answer; beats 3 and 4 walk 5-6-b7 to the root, quietly, under the last vocal line.

## 9. folk-rock

```pattern
style: folk-rock
card: Country/Strings/folk-rock
genre: Country
subgenre: folk-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-135
register: MIDI 48..84
strings[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+3 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
A small string section playing two sustained triads a bar, the second in first inversion. The pad fills the midrange under the 12-string and the organ and never moves on the 8th grid.

```pattern
style: folk-rock
card: Country/Strings/folk-rock
genre: Country
subgenre: folk-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-135
register: MIDI 48..84
strings[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel     : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies verseCell1 in one step: the second chord becomes a first-inversion triad on the third, a gentler voice-leading into the chorus.

```pattern
style: folk-rock
card: Country/Strings/folk-rock
genre: Country
subgenre: folk-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-135
register: MIDI 48..84
strings[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ 5+8+3 ~ ' ~ ~ ~ ~ |
stringsVel     : | 6 . . . ' . . . . ' 5 . 5 . ' . . . . |
```
Beats 1 and 2 hold the tonic triad; beat 3 moves to the first inversion and then to a fifth-octave-third voicing, a two-chord lift into the chorus.

## 10. country-ballad

```pattern
style: country-ballad
card: Country/Strings/country-ballad
genre: Country
subgenre: country-ballad
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 60-80
register: MIDI 48..84
strings[cluster] : | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel       : | 5 . . . ' . . . . ' . . . . |
```
The 3/4 ballad string pad: one four-note add9 cluster on beat 1, held through the whole bar. The section breathes with the vocal and changes only when the chord changes.

```pattern
style: country-ballad
card: Country/Strings/country-ballad
genre: Country
subgenre: country-ballad
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 60-80
register: MIDI 48..84
strings[cluster] : | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ |
stringsVel       : | 5 . . . ' . . . . ' 5 . . . |
```
Varies verseCell1 in one step: beat 3 re-voices to a first-inversion add9, a quiet harmonic move under the last line of the verse.

```pattern
style: country-ballad
card: Country/Strings/country-ballad
genre: Country
subgenre: country-ballad
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 60-80
register: MIDI 48..84
strings[cluster] : | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+3 ~ ~ ~ |
stringsVel       : | 5 . . . ' . . . . ' 5 . . . |
```
Beat 1 holds the tonic cluster; beat 3 turns to a fifth-octave-third voicing, the section turnaround that opens the last chorus.
