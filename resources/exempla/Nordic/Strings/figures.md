# Nordic / Strings: Pattern Figures

Structure-only idiomatic string-section figures for the five Nordic styles. In this genre the strings are the fiddle family: one or two lead fiddles with a second fiddle, viola and cello filling out a spelmanslag sound. The section holds the frame under the lead fiddle and never turns the dance into a string pad. Real timing and velocity feel must come from played performances; no dataset in `_datasets/datasets.jsonl` covers Nordic, so these blocks carry rhythm, voicing and register only.

Pitched lanes use one token per 16th step: `.` rest, `~` hold, a degree or `+` stack on an attack. Each block has one strings lane and one `stringsVel` lane, groups are separated by `'` and bars by `|`. Voicings: `[cluster]` three to six notes, `[shell]` two or three. Every held note uses `~` so Kantus knows the bow length.

## 1. polska

Voice: two to four fiddles with viola and cello. The long beat 1 is bowed and left, beat 2 is silent, the lift on beat 3 is short.

```pattern
style: polska
card: Nordic/Strings/polska
genre: Nordic
subgenre: polska
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-124
register: MIDI 36..79
strings[cluster] : | R+5+8 ~ ~ ~ ' . . . . ' R+5+8 ~ . . |
stringsVel       : | 7 . . . ' . . . . ' 5 . . . |
```
Anchor polska strings: root, fifth and octave bowed on the long beat 1 and released before beat 2, then a clipped re-bow on the lift at beat 3. The section breathes with the fiddle's short bow instead of holding a pad.

```pattern
style: polska
card: Nordic/Strings/polska
genre: Nordic
subgenre: polska
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-124
register: MIDI 36..79
strings[cluster] : | 3+5+8 ~ ~ ~ ' . . 3+5+8 . ' R+5+8 ~ . . |
stringsVel       : | 7 . . . ' . . 5 . ' 5 . . . |
```
Varies the anchor in 2 steps: the long chord turns over to its first inversion and a short three-note answer enters on the 'and' of 2, so the bar answers the fiddle before the lift.

```pattern
style: polska
card: Nordic/Strings/polska
genre: Nordic
subgenre: polska
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-124
register: MIDI 36..79
strings[cluster] : | R+5+8 ~ ~ ~ ' . . . . ' 3+5+8 ~ R+5+8 ~ |
stringsVel       : | 6 . . . ' . . . . ' 6 . 5 . |
```
Keeps the long beat and the empty short beat, then bows a first-inversion answer on beat 3 and returns to the home shape on the 'and' of 3, so the next strain re-enters on the low fifth.

### polska: 8-bar test charts

```pattern
style: polska
card: Nordic/Strings/polska
genre: Nordic
subgenre: polska
part: verse8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-120
progression: | Dm | Dm | C | Dm | Dm | Dm | Bb | A |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..79
strings[cluster] : | R+5+8 ~ ~ ~ ' . . . . ' R+5+8 ~ . . | R+5+8 ~ ~ ~ ' . . . . ' R+5+8 ~ . . | R+5+8 ~ ~ . ' . . 3+5+8 . ' R+5+8 ~ . . | R+5+8 ~ ~ ~ ' . . . . ' R+5+8 ~ R+5+8 ~ | R+5+8 ~ ~ ~ ' . . . . ' R+5+8 ~ . . | R+5+8 ~ ~ ~ ' . . . . ' R+5+8 ~ . . | R+5+8 ~ ~ ~ ' . . 3+5+8 . ' 3+5+8 ~ . . | R+5+8 ~ ~ 3+5+8 ' . . 3+5+8 . ' R+5+8 ~ 3+5+8 A+5+8 |
stringsVel       : | 7 . . . ' . . . . ' 5 . . . | 7 . . . ' . . . . ' 5 . . . | 7 . . . ' . . 5 . ' 5 . . . | 7 . . . ' . . . . ' 5 . 4 . | 7 . . . ' . . . . ' 5 . . . | 7 . . . ' . . . . ' 5 . . . | 7 . . . ' . . 5 . ' 5 . . . | 7 . . 5 ' . . 5 . ' 6 . 5 5 |
```
Verse8 over | Dm | Dm | C | Dm | Dm | Dm | Bb | A |. Bars 1, 2, 5 and 6 are the same bowed chord. Bar 3 releases the long note on the 'a' of 1 and adds a short answer on the 'and' of 2 (2 steps). Bar 4 doubles the lift inside the last beat (2 steps). Bar 7 keeps the answer on the 'and' of 2 and moves the lift to first inversion (2 steps). Bar 8 opens the 'a' of 1 into the first-inversion chord, keeps the answer on the 'and' of 2, and over the last group replaces the lift with a third-fifth-octave chord and adds a chromatic approach chord on the 'a' of 3 (4 steps).

```pattern
style: polska
card: Nordic/Strings/polska
genre: Nordic
subgenre: polska
part: chorus8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-120
progression: | Dm | F | C | Dm | Dm | F | Bb | A |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..79
strings[cluster] : | R+5+8 ~ . . ' 3+5+8 ~ . . ' R+5+8 ~ . . | R+5+8 ~ . . ' 3+5+8 ~ . . ' R+5+8 ~ . . | R+5+8 ~ . 3+5+8 ' 3+5+8 ~ 5+8+9 . ' R+5+8 ~ . . | R+5+8 ~ . . ' 3+5+8 ~ . . ' R+5+8 ~ R+5+8 R+5+8 | R+5+8 ~ . . ' 3+5+8 ~ . . ' R+5+8 ~ . . | R+5+8 ~ . . ' 3+5+8 ~ . . ' R+5+8 ~ . . | R+5+8 ~ . . ' 3+5+8 5+8+9 . . ' 3+5+8 ~ . . | R+5+8 ~ . 3+5+8 ' 3+5+8 ~ . . ' R+5+8 ~ 3+5+8 A+5+8 |
stringsVel       : | 8 . . . ' 6 . . . ' 7 . . . | 8 . . . ' 6 . . . ' 7 . . . | 8 . . 5 ' 6 . 5 . ' 7 . . . | 8 . . . ' 6 . . . ' 7 . 6 6 | 8 . . . ' 6 . . . ' 7 . . . | 8 . . . ' 6 . . . ' 7 . . . | 8 . . . ' 6 5 . . ' 7 . . . | 8 . . 5 ' 5 . . . ' 7 . 5 5 |
```
Chorus8 over | Dm | F | C | Dm | Dm | F | Bb | A |. The section takes a chord on every beat: home shape on beat 1, first inversion on beat 2, home shape or first inversion on beat 3, at a higher velocity and a broader bow. Bars 1, 2, 5 and 6 match. Bar 3 opens the 'a' of 1 and adds a cluster on the 'and' of 2 (2 steps). Bar 4 doubles the beat-3 chord inside the last beat (2 steps). Bar 7 adds a cluster on the 'e' of 2 and moves the beat-3 chord to first inversion (2 steps). Bar 8 opens the 'a' of 1 and lands the first-inversion chord on beat 3 and the approach chord on the 'a' of 3 (3 steps).

## 2. halling

Voice: two fiddles and a viola. Short springy bows, double stops, no cello.

```pattern
style: halling
card: Nordic/Strings/halling
genre: Nordic
subgenre: halling
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 106-130
register: MIDI 43..81
strings[shell] : | R+5 ~ ~ . ' R+8 ~ . R+8 |
stringsVel     : | 7 . . . ' 5 . . 5 |
```
Anchor halling strings: a root-fifth double stop on the strong beat 1, a lighter octave double stop on beat 2, and a short re-bow on the 'and' of 2 that lifts the dancer without a backbeat.

```pattern
style: halling
card: Nordic/Strings/halling
genre: Nordic
subgenre: halling
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 106-130
register: MIDI 43..81
strings[shell] : | R+5 ~ 5+8 . ' R+8 . . R+8 |
stringsVel     : | 7 . 5 . ' 5 . . 5 |
```
Varies the anchor in 2 steps: the first violins add a fifth-octave double stop on the 'and' of 1, and the beat-2 bow is cut short so the lift has a gap before it.

```pattern
style: halling
card: Nordic/Strings/halling
genre: Nordic
subgenre: halling
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 106-130
register: MIDI 43..81
strings[shell] : | R+5 ~ ~ . ' 5+8 . 3+8 A+5 |
stringsVel     : | 6 . . . ' 5 . 5 5 |
```
Keeps the double stop on beat 1, then climbs fifth-octave, third-octave and a chromatic approach double stop across beat 2 and hands the next strain to the fiddle.

## 3. waltz

Voice: two violins, viola and cello. One long legato bow per bar, even beats.

```pattern
style: waltz
card: Nordic/Strings/waltz
genre: Nordic
subgenre: waltz
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 88-126
register: MIDI 36..79
strings[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ |
stringsVel       : | 6 . . . ' . . . . ' 5 . . . |
```
Anchor waltz strings: one bowed chord held across beats 1 and 2 and re-bowed on beat 3, so the pad breathes once a bar and the three beats stay even.

```pattern
style: waltz
card: Nordic/Strings/waltz
genre: Nordic
subgenre: waltz
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 88-126
register: MIDI 36..79
strings[cluster] : | R+5+8 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' 3+5+8 ~ ~ ~ |
stringsVel       : | 6 . . . ' 5 . . . ' 6 . . . |
```
Varies the anchor in 2 steps: the violas take the chord's third on beat 2 and beat 3, so the pad opens into first inversion for the second half of the bar.

```pattern
style: waltz
card: Nordic/Strings/waltz
genre: Nordic
subgenre: waltz
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 88-126
register: MIDI 36..79
strings[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ R+5+8 ~ |
stringsVel       : | 6 . . . ' . . . . ' 5 . 5 . |
```
Keeps the long bow through beat 2, then turns on beat 3 through the first-inversion chord and back to the home shape on the 'and' of 3.

## 4. schottis

Voice: two fiddles and a viola. Spiccato bows; the section marks the downbeats and answers on the second offbeat.

```pattern
style: schottis
card: Nordic/Strings/schottis
genre: Nordic
subgenre: schottis
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-130
register: MIDI 43..84
strings[shell] : | R+5 ~ ~ . ' R+5 ~ 3+5 . |
stringsVel     : | 7 . . . ' 6 . 5 . |
```
Anchor schottis strings: a short bowed fifth on each downbeat and a detached third-fifth answer on the 'and' of 2, with the first offbeat left to the accordion so the two sections share the hop.

```pattern
style: schottis
card: Nordic/Strings/schottis
genre: Nordic
subgenre: schottis
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-130
register: MIDI 43..84
strings[shell] : | R+5 ~ ~ 5+8 ' R+5 5+8 3+5 . |
stringsVel     : | 7 . . 4 ' 6 4 5 . |
```
Varies the anchor in 2 steps: a fifth-octave is added on the 'a' of 1 and a fifth on the 'e' of 2, filling the hop without moving the downbeats.

```pattern
style: schottis
card: Nordic/Strings/schottis
genre: Nordic
subgenre: schottis
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-130
register: MIDI 43..84
strings[shell] : | R+5 ~ ~ . ' R+5 3+5 5+8 ~ |
stringsVel     : | 7 . . . ' 6 5 5 . |
```
Keeps beat 1 out of the way, then climbs through the third and the fifth on beat 2 so the section lands high going into the next strain.

## 5. drone-tunes

Voice: viola and cello on the pedal, one or two fiddles above. One bow change per half bar, no vibrato.

```pattern
style: drone-tunes
card: Nordic/Strings/drone-tunes
genre: Nordic
subgenre: drone-tunes
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-92
register: MIDI 36..72
strings[shell]   : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Anchor drone-tune strings: the viola and cello bow the tonic and fifth for a full bar with one re-bow on beat 3. Nothing moves but the bow, and no third is sounded, so the melody keeps its modal freedom.

```pattern
style: drone-tunes
card: Nordic/Strings/drone-tunes
genre: Nordic
subgenre: drone-tunes
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-92
register: MIDI 36..72
strings[shell]   : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel       : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies the anchor in 1 step: the re-bow on beat 3 adds the octave to the two-note pedal, the only change in the figure and still not a chord change.

```pattern
style: drone-tunes
card: Nordic/Strings/drone-tunes
genre: Nordic
subgenre: drone-tunes
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-92
register: MIDI 36..72
strings[shell]   : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ A+5 R+5 |
stringsVel       : | 5 . . . ' . . . . ' 4 . . . ' . . 4 5 |
```
Holds the pedal, re-bows on beat 3, then bows a chromatic approach double stop on the 'and' of 4 and the home fifth on the last 16th, all over the same tonic and with no cadence.
