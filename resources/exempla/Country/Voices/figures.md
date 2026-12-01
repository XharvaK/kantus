# Country / Voices: Pattern Figures

Structure-only idiomatic backing-vocal figures for all ten Country styles. Each block is one voices lane plus one `voicesVel` lane, one token per step, `'` between groups and `|` between bars. Every held note is written as `~` so Kantus knows its length. Voicings: `[mono]` is one harmony voice, `[triad]` a three-part trio, `[cluster]` a four-part quartet or a stacked pad. The 3/4 ballad runs on 12 steps, the shuffles and swings on 24. Syllables and vowels are named in the card, not in the lane.

## 1. country-two-beat

```pattern
style: country-two-beat
card: Country/Voices/country-two-beat
genre: Country
subgenre: country-two-beat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 48..79
voices[mono] : | . . . . ' . . . . ' 3 ~ ~ ~ ' 5 ~ ~ ~ |
voicesVel    : | . . . . ' . . . . ' 5 . . . ' 5 . . . |
```
One close harmony voice above the lead, entering on beat 3 and holding through beat 4 with an "ooh". It sings only where the lead has finished a line, so the lyric is never doubled.

```pattern
style: country-two-beat
card: Country/Voices/country-two-beat
genre: Country
subgenre: country-two-beat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 48..79
voices[mono] : | . . . . ' . . . . ' 3 ~ ~ ~ ' 6 ~ ~ ~ |
voicesVel    : | . . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Varies verseCell1 in one step: the second note rises to the sixth, a wider harmony that lifts the end of the verse without adding a second voice.

```pattern
style: country-two-beat
card: Country/Voices/country-two-beat
genre: Country
subgenre: country-two-beat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 48..79
voices[mono] : | . . . . ' . . . . ' 3 ~ 5 ~ ' 6 ~ ~ ~ |
voicesVel    : | . . . . ' . . . . ' 5 . 5 . ' 5 . . . |
```
Beats 1 and 2 stay silent; beats 3 and 4 sing a 3-5-6 "ooh" that ends on the sixth and holds through the bar line, the turnaround the lead takes back on the next verse.

```pattern
style: country-two-beat
card: Country/Voices/country-two-beat
genre: Country
subgenre: country-two-beat
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
progression: | G | C | G | D | G | C | G | D7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..79
voices[mono] : | . . . . ' . . . . ' 3 ~ ~ ~ ' 5 ~ ~ ~ | . . . . ' . . . . ' 3 ~ ~ ~ ' 5 ~ ~ ~ | . . . . ' . . . . ' 5 ~ 3 ~ ' 5 ~ ~ ~ | . . . . ' . . . . ' 3 ~ ~ ~ ' 3 ~ 5 ~ | . . . . ' . . . . ' 3 ~ ~ ~ ' 5 ~ ~ ~ | . . . . ' . . . . ' 3 ~ ~ ~ ' 5 ~ ~ ~ | . . . . ' . . . . ' 2 ~ 3 ~ ' 6 ~ ~ ~ | . . . . ' . . . . ' 5 . 6 . ' b7 . R ~ |
voicesVel    : | . . . . ' . . . . ' 5 . . . ' 5 . . . | . . . . ' . . . . ' 5 . . . ' 5 . . . | . . . . ' . . . . ' 5 . 4 . ' 5 . . . | . . . . ' . . . . ' 5 . . . ' 5 . 5 . | . . . . ' . . . . ' 5 . . . ' 5 . . . | . . . . ' . . . . ' 5 . . . ' 5 . . . | . . . . ' . . . . ' 4 . 4 . ' 5 . . . | . . . . ' . . . . ' 5 . 5 . ' 5 . 6 . |```
Bars 1, 2, 5 and 6 are the plain third-fifth "ooh". Bar 3 opens the answer to 5-3 and adds a lower third on the 'and' of 3 (2 steps). Bar 4 turns beat 4 into a 3-5 pair (2 steps, last beat only). Bar 7 starts on the second and rises to the sixth (3 steps). Bar 8 sings a 5-6-b7-R walk across beats 3 and 4 (7 steps).

```pattern
style: country-two-beat
card: Country/Voices/country-two-beat
genre: Country
subgenre: country-two-beat
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
progression: | C | G | D | G | C | G | D7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 50..81
voices[mono] : | 3 ~ ~ ~ ' 5 ~ ~ ~ ' 6 ~ ~ ~ ' 8 ~ ~ ~ | 3 ~ ~ ~ ' 5 ~ ~ ~ ' 6 ~ ~ ~ ' 8 ~ ~ ~ | 3 ~ ~ ~ ' 6 ~ 5 ~ ' 6 ~ ~ ~ ' 8 ~ ~ ~ | 3 ~ ~ ~ ' 5 ~ ~ ~ ' 6 ~ ~ ~ ' 6 ~ 5 ~ | 3 ~ ~ ~ ' 5 ~ ~ ~ ' 6 ~ ~ ~ ' 8 ~ ~ ~ | 3 ~ ~ ~ ' 5 ~ ~ ~ ' 6 ~ ~ ~ ' 8 ~ ~ ~ | 3 ~ ~ ~ ' 5 ~ ~ ~ ' 6 ~ ~ ~ ' R ~ ~ ~ | 5 . 6 . ' b7 . R ~ ' 3 ~ 5 ~ ' 6 ~ 8 ~ |
voicesVel    : | 6 . . . ' 5 . . . ' 6 . . . ' 5 . . . | 6 . . . ' 5 . . . ' 6 . . . ' 5 . . . | 6 . . . ' 5 . 4 . ' 6 . . . ' 5 . . . | 6 . . . ' 5 . . . ' 6 . . . ' 5 . 5 . | 6 . . . ' 5 . . . ' 6 . . . ' 5 . . . | 6 . . . ' 5 . . . ' 6 . . . ' 5 . . . | 6 . . . ' 5 . . . ' 6 . . . ' 5 . . . | 6 . 5 . ' 5 . 6 . ' 6 . 5 . ' 6 . 7 . |```
The chorus harmony sings on every beat, a step higher and louder than the verse. Bars 1, 2, 5 and 6 are the anchor. Bar 3 moves the second beat to the sixth and back to the fifth (2 steps). Bar 4 closes with a sixth-fifth pair on beat 4 (2 steps). Bar 7 starts on the second, adds a third on the 'and' of 3 and closes on the sixth (3 steps). Bar 8 replaces the whole bar with a 5-6-b7-R walk in beats 1 and 2 and a 3-5-6-8 climb in beats 3 and 4 (11 steps), well above the verse in total velocity.

## 2. train-beat

```pattern
style: train-beat
card: Country/Voices/train-beat
genre: Country
subgenre: train-beat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-160
register: MIDI 48..79
voices[mono] : | 5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel    : | 4 . . . ' . . . . ' . . . . ' . . . . |
```
A low closed-mouth hum on the fifth, one breath for the whole bar. The train-beat backing is a drone colour, not a sung harmony; it stays under the roll and under the voice.

```pattern
style: train-beat
card: Country/Voices/train-beat
genre: Country
subgenre: train-beat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-160
register: MIDI 48..79
voices[mono] : | 3 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel    : | 4 . . . ' . . . . ' . . . . ' . . . . |
```
Varies verseCell1 in one step: the hum starts on the third instead of the fifth, a darker drone for a minor verse.

```pattern
style: train-beat
card: Country/Voices/train-beat
genre: Country
subgenre: train-beat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-160
register: MIDI 48..79
voices[mono] : | 5 ~ ~ ~ ' ~ ~ ~ ~ ' 6 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel    : | 4 . . . ' . . . . ' 4 . . . ' . . . . |
```
Beats 1 and 2 hold the fifth; beats 3 and 4 move the hum up to the sixth and hold, a two-note lift that marks the verse end without breaking the drone.

## 3. honky-tonk

```pattern
style: honky-tonk
card: Country/Voices/honky-tonk
genre: Country
subgenre: honky-tonk
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 48..79
voices[triad] : | . . . . . . ' . . . . . . ' R+3+5 ~ ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ~ ~ |
voicesVel     : | . . . . . . ' . . . . . . ' 6 . . . . . ' 5 . . . . . |
```
A three-part "ooh" trio answering at the end of the line: the chord on beat 3 and the first inversion on beat 4, both held. The trio sings only after the lead has finished, and the top voice carries the tune of the answer.

```pattern
style: honky-tonk
card: Country/Voices/honky-tonk
genre: Country
subgenre: honky-tonk
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 48..79
voices[triad] : | . . . . . . ' . . . . . . ' R+3+5 ~ ~ ~ ~ ~ ' 6+8+3 ~ ~ ~ ~ ~ |
voicesVel     : | . . . . . . ' . . . . . . ' 6 . . . . . ' 5 . . . . . |
```
Varies verseCell1 in one step: the beat-4 chord becomes a sixth-octave-third voicing, a brighter close to the answer.

```pattern
style: honky-tonk
card: Country/Voices/honky-tonk
genre: Country
subgenre: honky-tonk
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
register: MIDI 48..79
voices[triad] : | . . . . . . ' . . . . . . ' R+3+5 ~ ~ ~ ~ ~ ' 6+8+3 ~ ~ ~ ~ ~ |
voicesVel     : | . . . . . . ' . . . . . . ' 6 . . . . . ' 5 . . . . . |
```
Beats 1 and 2 stay open; beats 3 and 4 sing the tonic trio and then a sixth-octave-third voicing, holding it through the bar line into the next verse.

## 4. western-swing

```pattern
style: western-swing
card: Country/Voices/western-swing
genre: Country
subgenre: western-swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
register: MIDI 48..81
voices[triad] : | . . . R+3+5 . . ' . . . 3+5+8 . . ' . . . R+3+5 . . ' . . . 6+8+3 . . |
voicesVel     : | . . . 6 . . ' . . . 5 . . ' . . . 6 . . ' . . . 5 . . |
```
The close-harmony trio sings on the swung eighth of every beat, the same offbeat pushes as the horns: root-third-fifth, then a first inversion, then a sixth-octave-third. Short vowels, cut off with the section.

```pattern
style: western-swing
card: Country/Voices/western-swing
genre: Country
subgenre: western-swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
register: MIDI 48..81
voices[triad] : | . . . R+3+5 . . ' . . . 3+5+8 . . ' . . . R+3+5 . . ' . . . 3+5+8 . . |
voicesVel     : | . . . 6 . . ' . . . 5 . . ' . . . 6 . . ' . . . 5 . . |
```
Varies verseCell1 in one step: the last push drops from the sixth voicing to the first inversion, so the trio closes on the interval the horns leave.

```pattern
style: western-swing
card: Country/Voices/western-swing
genre: Country
subgenre: western-swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
register: MIDI 48..81
voices[triad] : | . . . R+3+5 . . ' . . . 3+5+8 . . ' R+3+5 . . . . . ' b7+9+3 . . 3+5+8 . . |
voicesVel     : | . . . 6 . . ' . . . 5 . . ' 5 . . . . . ' 5 . . 5 . . |
```
Beats 1 and 2 keep the offbeat pushes; beat 3 sings on the beat and beat 4 answers with a flat-seventh-ninth trio and a first inversion, the section turnaround into the next chorus.

## 5. bluegrass

```pattern
style: bluegrass
card: Country/Voices/bluegrass
genre: Country
subgenre: bluegrass
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-170
register: MIDI 48..81
voices[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' 3+5+8+R ~ ~ ~ |
voicesVel       : | 6 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
The four-part quartet on the chorus: root, third, fifth and octave, a new attack on beat 1 and beat 3, held through the bar. The top voice is the melody and the bottom voice is the baritone, and every part sings the same syllable.

```pattern
style: bluegrass
card: Country/Voices/bluegrass
genre: Country
subgenre: bluegrass
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-170
register: MIDI 48..81
voices[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' 3+5+8+R ~ ~ ~ |
voicesVel       : | 6 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Varies verseCell1 in one step: the beat-3 chord opens to an add9, the colour a gospel-leaning bluegrass quartet uses at the end of a verse.

```pattern
style: bluegrass
card: Country/Voices/bluegrass
genre: Country
subgenre: bluegrass
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-170
register: MIDI 48..81
voices[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' 3+5+8+R ~ 3+5+8+9 ~ |
voicesVel       : | 6 . . . ' . . . . ' 5 . . . ' 5 . 5 . |
```
Beats 1 and 2 hold the quartet; beat 3 opens to the add9 and beat 4 adds a second attack and a higher ninth, the tag that ends a bluegrass chorus.

## 6. outlaw-country

```pattern
style: outlaw-country
card: Country/Voices/outlaw-country
genre: Country
subgenre: outlaw-country
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 48..76
voices[mono] : | . . . . ' . . . . ' 3 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel    : | . . . . ' . . . . ' 4 . . . ' . . . . |
```
One low harmony voice on the third, entering on beat 3 and holding to the bar line. No stack, no "ooh" answer on every line; the outlaw sound is a single voice and a lot of space.

```pattern
style: outlaw-country
card: Country/Voices/outlaw-country
genre: Country
subgenre: outlaw-country
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 48..76
voices[mono] : | . . . . ' . . . . ' 2 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel    : | . . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in one step: the harmony moves to the second, a darker interval that suits a minor-leaning outlaw verse.

```pattern
style: outlaw-country
card: Country/Voices/outlaw-country
genre: Country
subgenre: outlaw-country
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 48..76
voices[mono] : | . . . . ' . . . . ' 3 ~ 5 ~ ' 6 ~ ~ ~ |
voicesVel    : | . . . . ' . . . . ' 4 . 4 . ' 4 . . . |
```
Beats 1 and 2 stay silent; beats 3 and 4 sing a 3-5-6 answer, ending on the sixth and holding, the only place the harmony moves in the verse.

## 7. modern-country

```pattern
style: modern-country
card: Country/Voices/modern-country
genre: Country
subgenre: modern-country
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 52..84
voices[cluster] : | R+3+5+9 ~ R+3+5+9 ~ ' R+3+5+9 ~ R+3+5+9 ~ ' R+3+5+9 ~ R+3+5+9 ~ ' R+3+5+9 ~ R+3+5+9 ~ |
voicesVel       : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . |
```
A stacked "oh" pad on 8th notes, four parts on an add9 cluster, the top voice doubled an octave up in the mix. It is a texture behind the lead, tuned and aligned, and it never sings a word.

```pattern
style: modern-country
card: Country/Voices/modern-country
genre: Country
subgenre: modern-country
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 52..84
voices[cluster] : | R+3+5+9 ~ R+3+5+9 ~ ' R+3+5+9 ~ R+3+5+9 ~ ' 3+5+8+9 ~ R+3+5+9 ~ ' R+3+5+9 ~ R+3+5+9 ~ |
voicesVel       : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . |
```
Varies verseCell1 in one step: one 8th pulse moves to a first-inversion add9, a small voice-leading change under the last line of the verse.

```pattern
style: modern-country
card: Country/Voices/modern-country
genre: Country
subgenre: modern-country
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-130
register: MIDI 52..84
voices[cluster] : | R+3+5+9 ~ R+3+5+9 ~ ' R+3+5+9 ~ R+3+5+9 ~ ' 5+8+3+9 ~ 5+8+3+9 ~ ' R+3+5+9 ~ R+3+5+9 ~ |
voicesVel       : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . |
```
Beats 1 and 2 keep the pulse; beats 3 and 4 move to a fifth-octave-third-ninth voicing and back, so the pad hands the chorus a brighter shape.

## 8. americana

```pattern
style: americana
card: Country/Voices/americana
genre: Country
subgenre: americana
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-120
register: MIDI 48..79
voices[mono] : | . . . . ' 3 ~ ~ ~ ' 5 ~ ~ ~ ' 6 ~ ~ ~ |
voicesVel    : | . . . . ' 4 . . . ' 4 . . . ' 4 . . . |
```
One harmony voice in parallel motion above the lead: third, fifth and sixth, one note per beat, soft and slightly behind. It doubles the melody's shape rather than answering it.

```pattern
style: americana
card: Country/Voices/americana
genre: Country
subgenre: americana
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-120
register: MIDI 48..79
voices[mono] : | . . . . ' 3 ~ ~ ~ ' 5 ~ ~ ~ ' 5 ~ ~ ~ |
voicesVel    : | . . . . ' 4 . . . ' 4 . . . ' 4 . . . |
```
Varies verseCell1 in one step: the last note stays on the fifth instead of rising to the sixth, so the harmony closes rather than opening.

```pattern
style: americana
card: Country/Voices/americana
genre: Country
subgenre: americana
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-120
register: MIDI 48..79
voices[mono] : | . . . . ' 3 ~ ~ ~ ' 5 ~ 6 ~ ' b7 ~ R ~ |
voicesVel    : | . . . . ' 4 . . . ' 4 . 4 . ' 4 . 4 . |
```
Beat 1 stays open; beat 2 keeps the third; beats 3 and 4 walk 5-6-b7 to the root, the quiet turnaround that hands the last line to the lead.

## 9. folk-rock

```pattern
style: folk-rock
card: Country/Voices/folk-rock
genre: Country
subgenre: folk-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-135
register: MIDI 48..81
voices[triad] : | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ |
voicesVel     : | 6 . . . ' 6 . . . ' 6 . . . ' 5 . . . |
```
A three-part harmony on quarter-note attacks, one chord per beat, with the top voice on the melody. It is a chorus sound: three voices, plain vowels, no vibrato, mixed just behind the lead.

```pattern
style: folk-rock
card: Country/Voices/folk-rock
genre: Country
subgenre: folk-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-135
register: MIDI 48..81
voices[triad] : | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 5+8+3 ~ ~ ~ |
voicesVel     : | 6 . . . ' 6 . . . ' 6 . . . ' 5 . . . |
```
Varies verseCell1 in one step: the last chord becomes a fifth-octave-third voicing, a brighter close for the chorus.

```pattern
style: folk-rock
card: Country/Voices/folk-rock
genre: Country
subgenre: folk-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-135
register: MIDI 48..81
voices[triad] : | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' 5+8+3 ~ ~ ~ |
voicesVel     : | 6 . . . ' 6 . . . ' 6 . . . ' 5 . . . |
```
Beats 1 and 2 hold the tonic; beats 3 and 4 move to the first inversion and then a fifth-octave-third voicing, the lift into the last chorus.

## 10. country-ballad

```pattern
style: country-ballad
card: Country/Voices/country-ballad
genre: Country
subgenre: country-ballad
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 60-80
register: MIDI 48..79
voices[triad] : | R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel     : | 5 . . . ' 4 . . . ' . . . . |
```
In 3/4 the trio enters on beat 1 and re-voices on beat 2, both chords held: root, third and fifth, then a first inversion. The harmony is a warm pad under the lead, and the top voice stays below the lead's last chorus.

```pattern
style: country-ballad
card: Country/Voices/country-ballad
genre: Country
subgenre: country-ballad
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 60-80
register: MIDI 48..79
voices[triad] : | R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' 5+8+3 ~ ~ ~ |
voicesVel     : | 5 . . . ' 4 . . . ' 4 . . . |
```
Varies verseCell1 in one step: beat 3 moves to a fifth-octave-third voicing, a small voice-leading change under the last line of the verse.

```pattern
style: country-ballad
card: Country/Voices/country-ballad
genre: Country
subgenre: country-ballad
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 60-80
register: MIDI 48..79
voices[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+3 ~ ~ ~ |
voicesVel     : | 5 . . . ' . . . . ' 5 . . . |
```
Beat 1 holds the tonic trio; beat 3 turns to a fifth-octave-third voicing, the section lift that opens the final chorus.
