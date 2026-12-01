# Nordic / Lead: Pattern Figures

Structure-only idiomatic lead figures for the five Nordic styles. The lead is the fiddle line: a single melodic voice carrying the tune while the band marks the dance. All blocks carry `degrees: key` relative to the key tonic, here D minor, so b3 is the key's minor third and stays the minor third even when the chord below it is major. Real timing and velocity feel must come from played performances; no dataset in `_datasets/datasets.jsonl` covers Nordic, so these blocks carry rhythm, contour and register only.

Lead is a single line: one degree per attack, never a stack. `.` is a rest, `~` holds the previous note. Each block has a `lead` lane and a `leadVel` lane, groups are separated by `'` and bars by `|`.

## 1. polska

Voice: fiddle. Long beat 1, a turn on beat 2, a short answer on beat 3.

```pattern
style: polska
card: Nordic/Lead/polska
genre: Nordic
subgenre: polska
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-124
register: MIDI 55..88
degrees: key
lead    : | 5 ~ . . ' 4 . b3 . ' 4 . 5 . |
leadVel : | 6 . . . ' 5 . 4 . ' 5 . 6 . |
```
Anchor polska lead: the long beat 1 holds the fifth of the mode, beat 2 turns down through 4 and b3, and the beat-3 group answers 4 and then 5, so the phrase leans on the fifth without landing on the tonic.

```pattern
style: polska
card: Nordic/Lead/polska
genre: Nordic
subgenre: polska
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-124
register: MIDI 55..88
degrees: key
lead    : | 5 ~ . 4 ' 4 . b3 . ' 4 . R . |
leadVel : | 6 . . 4 ' 5 . 4 . ' 5 . 6 . |
```
Varies the anchor in 2 steps: an ornament 4 on the 'a' of 1 and a landing on the tonic on the 'and' of 3, which closes the phrase instead of leaning on the fifth.

```pattern
style: polska
card: Nordic/Lead/polska
genre: Nordic
subgenre: polska
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-124
register: MIDI 55..88
degrees: key
lead    : | 5 ~ . . ' b3 . 4 . ' 5 . A . |
leadVel : | 6 . . . ' 5 . 5 . ' 5 . 5 . |
```
Keeps the long fifth on beat 1, turns through b3 and 4 on beat 2, and takes a chromatic A on the 'and' of 3 into the next bar's tonic.

### polska: 8-bar test charts

```pattern
style: polska
card: Nordic/Lead/polska
genre: Nordic
subgenre: polska
part: verse8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-120
progression: | Dm | Dm | C | Dm | Dm | Dm | Bb | A |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..88
degrees: key
lead    : | 5 ~ . . ' 4 . b3 . ' 4 . 5 . | 5 ~ . . ' 4 . b3 . ' 4 . 5 . | 5 ~ . 4 ' 4 . b3 2 ' 4 . 5 . | 5 ~ . . ' 4 . b3 . ' 4 . 5 A | 5 ~ . . ' 4 . b3 . ' 4 . 5 . | 5 ~ . . ' 4 . b3 . ' 4 . 5 . | 5 ~ . . ' 4 2 b3 . ' 4 . R . | 5 ~ . 4 ' 4 . b3 2 ' 4 . b3 A |
leadVel : | 6 . . . ' 5 . 4 . ' 5 . 6 . | 6 . . . ' 5 . 4 . ' 5 . 6 . | 6 . . 5 ' 5 . 4 4 ' 5 . 6 . | 6 . . . ' 5 . 4 . ' 5 . 6 5 | 6 . . . ' 5 . 4 . ' 5 . 6 . | 6 . . . ' 5 . 4 . ' 5 . 6 . | 6 . . . ' 5 4 4 . ' 5 . 6 . | 6 . . 5 ' 5 . 4 4 ' 5 . 5 4 |
```
Verse8 over | Dm | Dm | C | Dm | Dm | Dm | Bb | A |. Bars 1, 2, 5 and 6 are the same phrase. Bar 3 adds an ornament 4 on the 'a' of 1 and a 2 on the 'a' of 2 (2 steps). Bar 4 keeps the turn and ends on a chromatic A on the 'a' of 3 (1 step). Bar 7 turns through 2 and b3 across the 'e' and 'and' of 2 and lands on the tonic on the 'and' of 3 (2 steps). Bar 8 ornaments the 'a' of 1, passes through 2 on the 'a' of 2, and lands b3 then A over the last two steps into the chorus (4 steps).

```pattern
style: polska
card: Nordic/Lead/polska
genre: Nordic
subgenre: polska
part: chorus8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-120
progression: | Dm | F | C | Dm | Dm | F | Bb | A |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..88
degrees: key
lead    : | 8 ~ 5 . ' 4 . b3 . ' 4 . 5 . | 8 ~ 5 . ' 4 . b3 . ' 4 . 5 . | 8 ~ 5 4 ' 4 . b3 2 ' 4 . 5 . | 8 ~ 5 . ' 4 . b3 . ' 4 . 5 A | 8 ~ 5 . ' 4 . b3 . ' 4 . 5 . | 8 ~ 5 . ' 4 . b3 . ' 4 . 5 . | 8 ~ 5 . ' 4 2 b3 . ' 4 . R . | 8 ~ 5 4 ' 4 . b3 2 ' 4 . b3 A |
leadVel : | 7 . 5 . ' 5 . 5 . ' 6 . 5 . | 7 . 5 . ' 5 . 5 . ' 6 . 5 . | 7 . 5 4 ' 5 . 5 5 ' 6 . 5 . | 7 . 5 . ' 5 . 5 . ' 6 . 5 4 | 7 . 5 . ' 5 . 5 . ' 6 . 5 . | 7 . 5 . ' 5 . 5 . ' 6 . 5 . | 7 . 5 . ' 5 5 5 . ' 6 . 5 . | 7 . 5 4 ' 5 . 5 4 ' 6 . 5 4 |
```
Chorus8 over | Dm | F | C | Dm | Dm | F | Bb | A |. The phrase jumps the octave on beat 1 and stays higher, with a denser turn and a higher velocity, so the whole section lifts above the verse. Bars 1, 2, 5 and 6 match. Bar 3 adds 4 on the 'a' of 1 and 2 on the 'a' of 2 (2 steps). Bar 4 ends on the chromatic A (1 step). Bar 7 passes through 2 on the 'e' of 2 and lands on the tonic on the 'and' of 3 (2 steps). Bar 8 ornaments the 'a' of 1, passes 2 on the 'a' of 2, and lands b3 and A over the last two steps (4 steps).

## 2. halling

Voice: fiddle. Strong 1, springy 2, the lift on the 'and' of 2.

```pattern
style: halling
card: Nordic/Lead/halling
genre: Nordic
subgenre: halling
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 106-130
register: MIDI 57..88
degrees: key
lead    : | 5 ~ 4 . ' b3 ~ R . |
leadVel : | 7 . 5 . ' 5 . 6 . |
```
Anchor halling lead: the fifth lands on the strong beat 1 and falls through 4 on the 'and' of 1 to b3 on beat 2, then a short lift on the 'and' of 2 drops to the tonic. The spring lives in the second half of the bar.

```pattern
style: halling
card: Nordic/Lead/halling
genre: Nordic
subgenre: halling
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 106-130
register: MIDI 57..88
degrees: key
lead    : | 5 ~ 4 b3 ' b3 ~ 2 R |
leadVel : | 7 . 5 4 ' 5 . 4 6 |
```
Varies the anchor in 2 steps: a passing b3 on the 'a' of 1 and a 2 on the 'and' of 2, which turn the drop into a two-note ending.

```pattern
style: halling
card: Nordic/Lead/halling
genre: Nordic
subgenre: halling
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 106-130
register: MIDI 57..88
degrees: key
lead    : | 5 ~ . . ' b3 . 4 A |
leadVel : | 6 . . . ' 5 . 5 5 |
```
Keeps the long fifth on beat 1, then runs b3, 4 and a chromatic A across beat 2 so the next strain starts on the tonic.

## 3. waltz

Voice: fiddle or accordion. An even, stepwise line with the tonic held on beat 3.

```pattern
style: waltz
card: Nordic/Lead/waltz
genre: Nordic
subgenre: waltz
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 88-126
register: MIDI 55..86
degrees: key
lead    : | 5 . 4 . ' b3 . 2 . ' R ~ . . |
leadVel : | 6 . 5 . ' 5 . 5 . ' 6 . . . |
```
Anchor waltz lead: an even, stepwise falling phrase, one note on beat 1, the 'and' of 1, beat 2, the 'and' of 2 and beat 3, with the tonic held through beat 3, so the three beats stay equal and nothing suggests the polska lilt.

```pattern
style: waltz
card: Nordic/Lead/waltz
genre: Nordic
subgenre: waltz
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 88-126
register: MIDI 55..86
degrees: key
lead    : | 5 4 4 . ' b3 . 2 b3 ' R ~ . . |
leadVel : | 6 5 5 . ' 5 . 5 4 ' 6 . . . |
```
Varies the anchor in 2 steps: a passing 4 on the 'e' of 1 and a b3 on the 'a' of 2, which keep the line moving through the mode before the tonic.

```pattern
style: waltz
card: Nordic/Lead/waltz
genre: Nordic
subgenre: waltz
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 88-126
register: MIDI 55..86
degrees: key
lead    : | 5 . 4 . ' b3 . 4 . ' 5 . A . |
leadVel : | 6 . 5 . ' 5 . 5 . ' 5 . 5 . |
```
Keeps beat 1, walks down through 4 and b3 on beat 2, then climbs 4, 5 and a chromatic A on beat 3 into the next bar.

## 4. schottis

Voice: fiddle or accordion. Detached notes, the hop on the offbeat.

```pattern
style: schottis
card: Nordic/Lead/schottis
genre: Nordic
subgenre: schottis
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-130
register: MIDI 57..88
degrees: key
lead    : | 5 . 5 b3 ' 4 . 2 R |
leadVel : | 6 . 5 4 ' 5 . 4 6 |
```
Anchor schottis lead: a short hop on 5 with a b3 turn on the 'a' of 1, then 4, 2 and the tonic across beat 2, every note detached so the offbeat keeps kicking.

```pattern
style: schottis
card: Nordic/Lead/schottis
genre: Nordic
subgenre: schottis
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-130
register: MIDI 57..88
degrees: key
lead    : | 5 . 5 b3 ' b3 . 2 7 |
leadVel : | 6 . 5 4 ' 4 . 4 6 |
```
Varies the anchor in 2 steps: the 'e' of 2 moves to b3 and the last 16th becomes the leading tone 7, so the phrase tips into the next bar instead of closing.

```pattern
style: schottis
card: Nordic/Lead/schottis
genre: Nordic
subgenre: schottis
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-130
register: MIDI 57..88
degrees: key
lead    : | R . 2 . ' b3 . 4 A |
leadVel : | 6 . 5 . ' 5 . 5 5 |
```
Keeps the short downbeat on the tonic, climbs 2 on the 'and' of 1, then b3 and 4 across beat 2, and takes a chromatic A on the last 16th into the next strain.

## 5. drone-tunes

Voice: fiddle over a pedal. A slow modal arch with no leading tone and no cadence.

```pattern
style: drone-tunes
card: Nordic/Lead/drone-tunes
genre: Nordic
subgenre: drone-tunes
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-92
register: MIDI 55..84
degrees: key
lead    : | R ~ ~ . ' 2 ~ b3 ~ ' 4 ~ b3 ~ ' 2 ~ R ~ |
leadVel : | 5 . . . ' 4 . 4 . ' 5 . 4 . ' 4 . 5 . |
```
Anchor drone-tune lead: a slow modal arch from the tonic up to the fourth and back, all over a held tonic pedal, with no leading tone and no cadence.

```pattern
style: drone-tunes
card: Nordic/Lead/drone-tunes
genre: Nordic
subgenre: drone-tunes
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-92
register: MIDI 55..84
degrees: key
lead    : | R ~ ~ . ' 2 ~ b3 ~ ' 4 ~ 5 ~ ' 4 ~ R ~ |
leadVel : | 5 . . . ' 4 . 4 . ' 5 . 5 . ' 4 . 5 . |
```
Varies the anchor in 2 steps: the line climbs to the fifth on the 'and' of 3 and turns back through the fourth, opening the mode's upper colour without leaving the tonic.

```pattern
style: drone-tunes
card: Nordic/Lead/drone-tunes
genre: Nordic
subgenre: drone-tunes
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-92
register: MIDI 55..84
degrees: key
lead    : | 5 ~ ~ . ' 4 ~ b3 ~ ' 2 ~ R ~ ' 2 ~ R ~ |
leadVel : | 6 . . . ' 5 . 4 . ' 4 . 5 . ' 4 . 5 . |
```
Keeps the upper fifth on beat 1, then walks down 4 and b3 across beat 2, 2 and the tonic across beat 3, and settles on 2 and the tonic over beat 4, without a leading tone.
