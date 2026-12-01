# Country / Lead: Pattern Figures

Structure-only idiomatic lead lines for all ten Country styles: fiddle, pedal steel, Telecaster, mandolin and the odd banjo-flavoured fill. Each block is a single `lead` lane plus `leadVel`, one degree per attack, with `degrees: key` in the header so the tokens are read against the key tonic (G in the test charts, middle C = 60). Every held note is written as `~`. The 3/4 ballad runs on 12 steps, the shuffles and swings on 24.

## 1. country-two-beat

```pattern
style: country-two-beat
card: Country/Lead/country-two-beat
genre: Country
subgenre: country-two-beat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 55..84
degrees: key
lead    : | . . . . ' . . . . ' . . 5 . ' 3 ~ 2 ~ |
leadVel : | . . . . ' . . . . ' . . 5 . ' 5 . 4 . |
```
A fiddle fill in the gap after the vocal: a fifth on the 'and' of 3, then a third and a second falling to the bar line. The line is played with a light bow and no vibrato until the last note.

```pattern
style: country-two-beat
card: Country/Lead/country-two-beat
genre: Country
subgenre: country-two-beat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 55..84
degrees: key
lead    : | . . . . ' . . . . ' . . 5 . ' 3 ~ R ~ |
leadVel : | . . . . ' . . . . ' . . 5 . ' 5 . 4 . |
```
Varies verseCell1 in one step: the last note falls to the root instead of the second, so the fill closes rather than leaning into the next line.

```pattern
style: country-two-beat
card: Country/Lead/country-two-beat
genre: Country
subgenre: country-two-beat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 55..84
degrees: key
lead    : | . . . . ' . . . . ' 5 ~ 6 ~ ' b7 ~ R ~ |
leadVel : | . . . . ' . . . . ' 5 . 5 . ' 5 . 6 . |
```
Beats 1 and 2 stay open for the vocal; beats 3 and 4 walk 5-6-b7 up to the root, the turnaround that hands the next verse to the singer.

```pattern
style: country-two-beat
card: Country/Lead/country-two-beat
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
degrees: key
lead    : | . . . . ' . . . . ' . . 5 . ' 3 ~ 2 ~ | . . . . ' . . . . ' . . 5 . ' 3 ~ 2 ~ | . . . . ' . . . . ' . . 6 . ' 3 ~ 5 ~ | . . . . ' . . . . ' . . 5 . ' 5 ~ 3 ~ | . . . . ' . . . . ' . . 5 . ' 3 ~ 2 ~ | . . . . ' . . . . ' . . 5 . ' 3 ~ 2 ~ | . . . . ' . . . . ' . . 6 . ' 5 ~ R ~ | . . . . ' . . . . ' 5 . 6 . ' b7 . R ~ |
leadVel : | . . . . ' . . . . ' . . 5 . ' 5 . 4 . | . . . . ' . . . . ' . . 5 . ' 5 . 4 . | . . . . ' . . . . ' . . 5 . ' 5 . 4 . | . . . . ' . . . . ' . . 5 . ' 5 . 4 . | . . . . ' . . . . ' . . 5 . ' 5 . 4 . | . . . . ' . . . . ' . . 5 . ' 5 . 4 . | . . . . ' . . . . ' . . 5 . ' 5 . 4 . | . . . . ' . . . . ' 5 . 5 . ' 5 . 6 . |```
Bars 1, 2, 5 and 6 are the plain gap fill. Bar 3 lifts the fifth to the sixth and closes on the fifth instead of the second (2 steps). Bar 4 turns the last beat into a 5-3 pair (2 steps, last beat only). Bar 7 starts on the sixth and closes on the root (3 steps). Bar 8 runs 5-6-b7-R across beats 3 and 4 (5 steps).

```pattern
style: country-two-beat
card: Country/Lead/country-two-beat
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
degrees: key
lead    : | . . . . ' . . 3 . ' 5 ~ 6 ~ ' 8 ~ 5 ~ | . . . . ' . . 3 . ' 5 ~ 6 ~ ' 8 ~ 5 ~ | . . . . ' . . 2 . ' 5 ~ 6 ~ ' 8 ~ 6 ~ | . . . . ' . . 3 . ' 5 ~ 6 ~ ' 5 ~ 3 ~ | . . . . ' . . 3 . ' 5 ~ 6 ~ ' 8 ~ 5 ~ | . . . . ' . . 3 . ' 5 ~ 6 ~ ' 8 ~ 5 ~ | . . . . ' . . 6 . ' 5 ~ 6 ~ ' b7 ~ R ~ | . . . . ' . . 3 . ' 5 . 6 . ' b7 . 8 ~ |
leadVel : | . . . . ' . . 5 . ' 6 . 5 . ' 6 . 5 . | . . . . ' . . 5 . ' 6 . 5 . ' 6 . 5 . | . . . . ' . . 5 . ' 6 . 5 . ' 6 . 5 . | . . . . ' . . 5 . ' 6 . 5 . ' 6 . 5 . | . . . . ' . . 5 . ' 6 . 5 . ' 6 . 5 . | . . . . ' . . 5 . ' 6 . 5 . ' 6 . 5 . | . . . . ' . . 5 . ' 6 . 5 . ' 5 . 6 . | . . . . ' . . 5 . ' 6 . 5 . ' 6 . 7 . |```
The chorus lead enters a beat earlier and climbs to the octave. Bars 1, 2, 5 and 6 are the anchor. Bar 3 moves the first note to the second and closes on the sixth (2 steps). Bar 4 ends on a 5-3 pair (2 steps, last beat only). Bar 7 starts on the sixth and takes the last note down to the root over D7 (3 steps). Bar 8 runs 5-6-b7-8 across beats 3 and 4 (5 steps) and is louder than the verse in every bar.

## 2. train-beat

```pattern
style: train-beat
card: Country/Lead/train-beat
genre: Country
subgenre: train-beat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-160
register: MIDI 55..84
degrees: key
lead    : | 5 ~ ~ ~ ' ~ ~ ~ ~ ' 3 ~ ~ ~ ' ~ ~ ~ ~ |
leadVel : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
A long bowed fifth, then a long third: two notes a bar, no 16ths, nothing that fights the snare roll. The lead is a drone colour under the voice, not a break.

```pattern
style: train-beat
card: Country/Lead/train-beat
genre: Country
subgenre: train-beat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-160
register: MIDI 55..84
degrees: key
lead    : | 5 ~ ~ ~ ' ~ ~ ~ ~ ' 2 ~ ~ ~ ' ~ ~ ~ ~ |
leadVel : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in one step: the second bow lands on the second instead of the third, a darker colour for a minor verse.

```pattern
style: train-beat
card: Country/Lead/train-beat
genre: Country
subgenre: train-beat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-160
register: MIDI 55..84
degrees: key
lead    : | 5 ~ ~ ~ ' ~ ~ ~ ~ ' 6 ~ ~ ~ ' b7 ~ ~ ~ |
leadVel : | 5 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Beats 1 and 2 hold the fifth; beats 3 and 4 step up to the sixth and the flat seventh and hold, a two-note rise that marks the verse end without breaking the roll.

## 3. honky-tonk

```pattern
style: honky-tonk
card: Country/Lead/honky-tonk
genre: Country
subgenre: honky-tonk
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 55..84
degrees: key
lead    : | . . . . . . ' . . . . . . ' 5 ~ 6 ~ b7 ~ ' R ~ ~ ~ ~ ~ |
leadVel : | . . . . . . ' . . . . . . ' 5 . 5 . 5 . ' 6 . . . . . |
```
A fiddle fill in the second half of the bar: fifth on the last triplet of 3, then a 6-b7 climb and a root held through the bar line. The triplets are played with a short bow so they match the piano.

```pattern
style: honky-tonk
card: Country/Lead/honky-tonk
genre: Country
subgenre: honky-tonk
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 55..84
degrees: key
lead    : | . . . . . . ' . . . . . . ' 5 ~ 5 ~ b7 ~ ' R ~ ~ ~ ~ ~ |
leadVel : | . . . . . . ' . . . . . . ' 5 . 5 . 5 . ' 6 . . . . . |
```
Varies verseCell1 in one step: the middle note stays on the fifth instead of rising to the sixth, a flatter, older answer.

```pattern
style: honky-tonk
card: Country/Lead/honky-tonk
genre: Country
subgenre: honky-tonk
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 55..84
degrees: key
lead    : | . . . . . . ' . . . . . . ' 5 ~ 6 ~ 8 ~ ' R ~ ~ ~ ~ ~ |
leadVel : | . . . . . . ' . . . . . . ' 5 . 5 . 5 . ' 6 . . . . . |
```
Beats 1 and 2 stay open; beats 3 and 4 climb 5-6-8 and land on the root, held through the bar line so the next verse starts under the fiddle's ring.

## 4. western-swing

```pattern
style: western-swing
card: Country/Lead/western-swing
genre: Country
subgenre: western-swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
register: MIDI 55..86
degrees: key
lead    : | R ~ 3 ~ 5 ~ ' 6 ~ 5 ~ 3 ~ ' 5 ~ 6 ~ b7 ~ ' R ~ 5 ~ 3 ~ |
leadVel : | 6 . 5 . 6 . ' 5 . 6 . 5 . ' 6 . 5 . 6 . ' 5 . 6 . 5 . |
```
A fiddle or steel line in eighth-note triplets: root, third, fifth and sixth, then a descending turn and a flat seventh leading home. It is a written head, so the rhythm stays even and the syncopation is in the triplet subdivision, not in the note lengths.

```pattern
style: western-swing
card: Country/Lead/western-swing
genre: Country
subgenre: western-swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
register: MIDI 55..86
degrees: key
lead    : | R ~ 3 ~ 5 ~ ' 6 ~ 5 ~ 3 ~ ' 5 ~ 6 ~ 6 ~ ' R ~ 5 ~ 3 ~ |
leadVel : | 6 . 5 . 6 . ' 5 . 6 . 5 . ' 6 . 5 . 6 . ' 5 . 6 . 5 . |
```
Varies verseCell1 in one step: the flat seventh becomes a sixth, so the line closes on the section's interval rather than turning away.

```pattern
style: western-swing
card: Country/Lead/western-swing
genre: Country
subgenre: western-swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
register: MIDI 55..86
degrees: key
lead    : | R ~ 3 ~ 5 ~ ' 6 ~ 5 ~ 3 ~ ' 5 ~ 6 ~ A ~ ' b7 ~ 6 ~ 5 ~ |
leadVel : | 6 . 5 . 6 . ' 5 . 6 . 5 . ' 6 . 5 . 6 . ' 5 . 6 . 5 . |
```
Beats 1 and 2 keep the head; beat 3 climbs to the sixth and a chromatic approach, and beat 4 falls b7-6-5 into the next chorus, the written turnaround the section plays.

## 5. bluegrass

```pattern
style: bluegrass
card: Country/Lead/bluegrass
genre: Country
subgenre: bluegrass
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-170
register: MIDI 55..86
degrees: key
lead    : | R ~ 2 ~ ' 3 ~ 5 ~ ' 6 ~ 8 ~ ' 5 ~ 3 ~ |
leadVel : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . |
```
A fiddle break in continuous 8ths: root, second, third, fifth and sixth, then an octave and a fall through the fifth to the third. Separate bows and even notes, the drive coming from the right arm rather than from syncopation.

```pattern
style: bluegrass
card: Country/Lead/bluegrass
genre: Country
subgenre: bluegrass
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-170
register: MIDI 55..86
degrees: key
lead    : | R ~ 2 ~ ' 3 ~ 5 ~ ' 6 ~ b7 ~ ' 5 ~ R ~ |
leadVel : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . |
```
Varies verseCell1 in two steps: the octave becomes a flat seventh and the last third becomes a root, the bluesy close a bluegrass break uses before the tag.

```pattern
style: bluegrass
card: Country/Lead/bluegrass
genre: Country
subgenre: bluegrass
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-170
register: MIDI 55..86
degrees: key
lead    : | R ~ 2 ~ ' 3 ~ 5 ~ ' 5 ~ 6 ~ ' b7 ~ R ~ |
leadVel : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 7 . |
```
Beats 1 and 2 keep the break line; beats 3 and 4 climb 5-6-b7 into the root, the run that hands the break to the banjo or the next verse.

## 6. outlaw-country

```pattern
style: outlaw-country
card: Country/Lead/outlaw-country
genre: Country
subgenre: outlaw-country
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 55..86
degrees: key
lead    : | . . 5 . ' . . 3 . ' . . . . ' . 2 . . |
leadVel : | . . 6 . ' . . 5 . ' . . . . ' . 6 . . |
```
A clipped Telecaster fill in the gaps of the vocal: a fifth on the 'and' of 1, a third on the 'and' of 2 and a second on the 'e' of 4. Every note is palm-damped and released, and the rests are as important as the notes.

```pattern
style: outlaw-country
card: Country/Lead/outlaw-country
genre: Country
subgenre: outlaw-country
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 55..86
degrees: key
lead    : | . . 4 . ' . . 3 . ' . . . . ' . 2 . . |
leadVel : | . . 6 . ' . . 5 . ' . . . . ' . 6 . . |
```
Varies verseCell1 in one step: the first fill rises to the fourth instead of the fifth, so the phrase leans into the next chord rather than away from it.

```pattern
style: outlaw-country
card: Country/Lead/outlaw-country
genre: Country
subgenre: outlaw-country
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 55..86
degrees: key
lead    : | . . 5 . ' . . 3 . ' 5 . 6 . ' b7 . R . |
leadVel : | . . 6 . ' . . 5 . ' 6 . 6 . ' 6 . 7 . |
```
Beats 1 and 2 keep the gap fills; beats 3 and 4 climb 5-6-b7-R in clipped eighths, the Telecaster turnaround that pushes the last chorus.

## 7. modern-country

```pattern
style: modern-country
card: Country/Lead/modern-country
genre: Country
subgenre: modern-country
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 58..88
degrees: key
lead    : | . 5 ~ 5 ' . 3 ~ . ' 5 ~ 6 ~ ' . . 2 ~ |
leadVel : | . 6 . 5 ' . 5 . . ' 6 . 5 . ' . . 6 . |
```
A syncopated Telecaster or steel hook: fifth on the 'e' and 'a' of 1, third on the 'and' of 2, fifth and sixth through beat 3 and a second on the 'and' of 4. The rests are square and the hook is short enough to answer the vocal.

```pattern
style: modern-country
card: Country/Lead/modern-country
genre: Country
subgenre: modern-country
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 58..88
degrees: key
lead    : | . 5 ~ 5 ' . 4 ~ . ' 5 ~ 6 ~ ' . . 3 ~ |
leadVel : | . 6 . 5 ' . 5 . . ' 6 . 5 . ' . . 6 . |
```
Varies verseCell1 in two steps: the third on the 'and' of 2 rises to the fourth and the last second becomes a third, so the hook ends open rather than closed.

```pattern
style: modern-country
card: Country/Lead/modern-country
genre: Country
subgenre: modern-country
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 58..88
degrees: key
lead    : | . . 5 ~ ' . . 3 ~ ' 5 ~ 6 ~ ' b7 ~ R ~ |
leadVel : | . . 6 . ' . . 5 . ' 6 . 6 . ' 6 . 7 . |
```
Beats 1 and 2 keep the short answers; beats 3 and 4 climb 5-6-b7-R, the hook that hands the chorus its first line.

## 8. americana

```pattern
style: americana
card: Country/Lead/americana
genre: Country
subgenre: americana
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-120
register: MIDI 55..84
degrees: key
lead    : | . . . . ' 3 ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ |
leadVel : | . . . . ' 4 . . . ' . . . . ' 4 . . . |
```
A steel or fiddle answer in the second and fourth beats: a third and a fifth, both held, with silence around them. The line is slow and sparse, and the rests carry as much of the phrase as the notes.

```pattern
style: americana
card: Country/Lead/americana
genre: Country
subgenre: americana
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-120
register: MIDI 55..84
degrees: key
lead    : | . . . . ' 3 ~ ~ ~ ' ~ ~ ~ ~ ' 6 ~ ~ ~ |
leadVel : | . . . . ' 4 . . . ' . . . . ' 4 . . . |
```
Varies verseCell1 in one step: the second answer rises to the sixth, a wider interval that lifts the end of the verse.

```pattern
style: americana
card: Country/Lead/americana
genre: Country
subgenre: americana
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-120
register: MIDI 55..84
degrees: key
lead    : | . . . . ' 3 ~ 5 ~ ' 6 ~ ~ ~ ' ~ ~ ~ ~ |
leadVel : | . . . . ' 4 . 4 . ' 4 . . . ' . . . . |
```
Beat 1 stays open; beat 2 keeps the third and adds a fifth; beat 3 moves to the sixth and holds, the quiet turnaround under the last vocal line.

## 9. folk-rock

```pattern
style: folk-rock
card: Country/Lead/folk-rock
genre: Country
subgenre: folk-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-135
register: MIDI 55..86
degrees: key
lead    : | 5 ~ 3 ~ ' 2 ~ R ~ ' 3 ~ 5 ~ ' 6 ~ 5 ~ |
leadVel : | 6 . 5 . ' 5 . 5 . ' 6 . 5 . ' 6 . 5 . |
```
A jangly lead-guitar hook on straight 8ths: fifth, third, second, root, then a climb back to the sixth. It sits above the vocal and fills the top of the arrangement without syncopation.

```pattern
style: folk-rock
card: Country/Lead/folk-rock
genre: Country
subgenre: folk-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-135
register: MIDI 55..86
degrees: key
lead    : | 5 ~ 3 ~ ' 2 ~ R ~ ' 3 ~ 5 ~ ' 7 ~ 3 ~ |
leadVel : | 6 . 5 . ' 5 . 5 . ' 6 . 5 . ' 6 . 5 . |
```
Varies verseCell1 in two steps: the sixth becomes a seventh and the last fifth becomes a third, a brighter turn that points at the chorus.

```pattern
style: folk-rock
card: Country/Lead/folk-rock
genre: Country
subgenre: folk-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-135
register: MIDI 55..86
degrees: key
lead    : | 5 ~ 3 ~ ' 2 ~ R ~ ' 5 ~ 6 ~ ' b7 ~ R ~ |
leadVel : | 6 . 5 . ' 5 . 5 . ' 6 . 5 . ' 6 . 6 . |
```
Beats 1 and 2 keep the 8th hook; beats 3 and 4 climb 5-6-b7 back to the root, the lift into the last chorus.

## 10. country-ballad

```pattern
style: country-ballad
card: Country/Lead/country-ballad
genre: Country
subgenre: country-ballad
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 60-80
register: MIDI 55..84
degrees: key
lead    : | 3 ~ ~ ~ ' 5 ~ ~ ~ ' 6 ~ ~ ~ |
leadVel : | 4 . . . ' 4 . . . ' 4 . . . |
```
In 3/4 the steel or fiddle plays one note per beat, each held: third, fifth and sixth. The line is a slow arch under the vocal and never moves faster than the bar.

```pattern
style: country-ballad
card: Country/Lead/country-ballad
genre: Country
subgenre: country-ballad
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 60-80
register: MIDI 55..84
degrees: key
lead    : | 3 ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ |
leadVel : | 4 . . . ' 4 . . . ' 4 . . . |
```
Varies verseCell1 in one step: the last note stays on the fifth instead of rising to the sixth, so the phrase closes under the final word.

```pattern
style: country-ballad
card: Country/Lead/country-ballad
genre: Country
subgenre: country-ballad
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 60-80
register: MIDI 55..84
degrees: key
lead    : | 3 ~ ~ ~ ' 5 ~ 6 ~ ' b7 ~ R ~ |
leadVel : | 4 . . . ' 4 . 4 . ' 4 . 4 . |
```
Beat 1 holds the third; beats 2 and 3 walk 5-6-b7 to the root, the ballad turnaround that opens the final chorus.
