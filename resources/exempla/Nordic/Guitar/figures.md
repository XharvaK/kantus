# Nordic / Guitar: Pattern Figures

Structure-only idiomatic guitar figures for the five Nordic styles. The guitar is a modern addition to a fiddle-led dance tradition: it marks the dance pulse with low fifths and short chords and never takes the melody from the fiddle. Real timing and velocity feel must come from played performances; no dataset in `_datasets/datasets.jsonl` covers Nordic, so these blocks carry rhythm, voicing and register only.

Pitched lanes use one token per 16th step: `.` rest, `~` hold, a degree or `+` stack on an attack, `x` for a dead note. Each block has one guitar lane and one `guitarVel` lane, groups are separated by `'` and bars by `|`. Voicings: `[open5]` exactly R+5, `[triad]` exactly three notes, `[mono]` one note. A held note always uses `~` so Kantus knows its length.

## 1. polska

Voice: low open fifths under the fiddle. The long beat 1 rings, beat 2 is left open, the lift on beat 3 is short.

```pattern
style: polska
card: Nordic/Guitar/polska
genre: Nordic
subgenre: polska
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-124
register: MIDI 40..64
guitar[open5] : | R+5 ~ ~ ~ ' . . . . ' R+5 ~ . . |
guitarVel     : | 7 . . . ' . . . . ' 5 . . . |
```
Anchor polska guitar: the low fifth lands on the long beat 1 and rings through the beat, beat 2 is left silent for the fiddle's short bow, and a clipped fifth marks the lift on beat 3.

```pattern
style: polska
card: Nordic/Guitar/polska
genre: Nordic
subgenre: polska
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-124
register: MIDI 40..64
guitar[open5] : | R+5 ~ ~ . ' . . . R+5 ' R+5 ~ . . |
guitarVel     : | 7 . . . ' . . . 4 ' 5 . . . |
```
Varies the anchor in 2 steps: the long beat lifts early on the 'a' of 1 so the fiddle can breathe, and a soft short fifth on the 'a' of 2 leads into the lift.

```pattern
style: polska
card: Nordic/Guitar/polska
genre: Nordic
subgenre: polska
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-124
register: MIDI 40..64
guitar[mono]  : | R ~ ~ ~ ' . . b3 4 ' 5 ~ 4 A |
guitarVel     : | 6 . . . ' . . 4 4 ' 5 . 4 5 |
```
Keeps the long beat 1 as a single low root, then turns around from the 'and' of 2 with a picked b3, 4, 5, 4 and a chromatic A into the next chord's root.

### polska: 8-bar test charts

```pattern
style: polska
card: Nordic/Guitar/polska
genre: Nordic
subgenre: polska
part: verse8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-120
progression: | Dm | Dm | C | Dm | Dm | Dm | Bb | A |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..64
guitar[open5] : | R+5 ~ ~ ~ ' . . . . ' R+5 ~ . . | R+5 ~ ~ ~ ' . . . . ' R+5 ~ . . | R+5 ~ ~ . ' . . . R+5 ' R+5 ~ . . | R+5 ~ ~ ~ ' . . . . ' R+5 ~ R+5 ~ | R+5 ~ ~ ~ ' . . . . ' R+5 ~ . . | R+5 ~ ~ ~ ' . . . . ' R+5 ~ . . | R+5 ~ ~ ~ ' . . R+5 . ' R+5 ~ . R+5 | R+5 ~ ~ R+5 ' . . R+5 . ' R+5 ~ R+5 R+5 |
guitarVel     : | 7 . . . ' . . . . ' 5 . . . | 7 . . . ' . . . . ' 5 . . . | 7 . . . ' . . . 4 ' 5 . . . | 7 . . . ' . . . . ' 5 . 4 . | 7 . . . ' . . . . ' 5 . . . | 7 . . . ' . . . . ' 5 . . . | 7 . . . ' . . 4 . ' 5 . . 4 | 7 . . 4 ' . . 4 . ' 6 . 5 5 |
```
Verse8 over | Dm | Dm | C | Dm | Dm | Dm | Bb | A |. Bars 1, 2, 5 and 6 are the same low-fifth cell. Bar 3 lifts the long beat on the 'a' of 1 and takes a soft fifth on the 'a' of 2 (2 steps). Bar 4 pushes the lift twice inside the last beat (2 steps). Bar 7 puts the pickup on the 'and' of 2 and re-strikes the fifth on the 'a' of 3 (2 steps). Bar 8 walks the fifth through the 'a' of 1, the 'and' of 2, the 'and' of 3 and the 'a' of 3 into the chorus (4 steps).

```pattern
style: polska
card: Nordic/Guitar/polska
genre: Nordic
subgenre: polska
part: chorus8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 104-120
progression: | Dm | F | C | Dm | Dm | F | Bb | A |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..64
guitar[triad] : | R+3+5 ~ ~ ~ ' . . . . ' R+3+8 ~ . . | R+3+5 ~ ~ ~ ' . . . . ' R+3+8 ~ . . | R+3+5 ~ ~ . ' . . 3+5+8 . ' R+3+8 ~ . . | R+3+5 ~ ~ ~ ' . . . . ' R+3+8 ~ R+3+5 ~ | R+3+5 ~ ~ ~ ' . . . . ' R+3+8 ~ . . | R+3+5 ~ ~ ~ ' . . . . ' R+3+8 ~ . . | R+3+5 ~ ~ ~ ' . . 3+5+8 . ' R+3+8 ~ . . | R+3+5 ~ ~ ~ ' . . 3+5+8 . ' R+3+5 ~ R+3+8 R+3+5 |
guitarVel     : | 8 . . . ' . . . . ' 7 . . . | 8 . . . ' . . . . ' 7 . . . | 8 . . . ' . . 5 . ' 7 . . . | 8 . . . ' . . . . ' 7 . 5 . | 8 . . . ' . . . . ' 7 . . . | 8 . . . ' . . . . ' 7 . . . | 8 . . . ' . . 5 . ' 7 . . . | 8 . . . ' . . 5 . ' 7 . 7 7 |
```
Chorus8 over | Dm | F | C | Dm | Dm | F | Bb | A |. The fifths become full three-note chords: root, third and fifth on the long beat, root, third and octave on the lift, all at a higher velocity. Bars 1, 2, 5 and 6 match. Bar 3 lifts the long beat on the 'a' of 1 and adds a higher third-fifth-octave chord on the 'and' of 2 (2 steps). Bar 4 doubles the lift inside the last beat (2 steps). Bar 7 adds that higher chord on the 'and' of 2 (1 step). Bar 8 adds the higher chord on the 'and' of 2 and pushes the lift three times across the last group (3 steps).

## 2. halling

Voice: low fifths and double stops. The spring is on the 'and' of 2, not on a backbeat.

```pattern
style: halling
card: Nordic/Guitar/halling
genre: Nordic
subgenre: halling
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 106-130
register: MIDI 40..66
guitar[open5] : | R+5 ~ ~ . ' R+5 ~ R+5 . |
guitarVel     : | 8 . . . ' 6 . 5 . |
```
Anchor halling guitar: root and fifth on the strong beat 1, a lighter fifth on beat 2, and a short lift on the 'and' of 2. Nothing lands on the 'a' of 2, so the fiddle's ornament has room.

```pattern
style: halling
card: Nordic/Guitar/halling
genre: Nordic
subgenre: halling
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 106-130
register: MIDI 40..66
guitar[open5] : | R+5 ~ R+5 . ' R+5 . R+5 . |
guitarVel     : | 8 . 5 . ' 6 . 5 . |
```
Varies the anchor in 2 steps: a short fifth on the 'and' of 1 doubles the kick, and the beat-2 fifth is cut short so the lift on the 'and' of 2 speaks alone.

```pattern
style: halling
card: Nordic/Guitar/halling
genre: Nordic
subgenre: halling
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 106-130
register: MIDI 40..66
guitar[mono]  : | R ~ ~ . ' b3 4 5 A |
guitarVel     : | 6 . . . ' 4 4 5 5 |
```
Keeps the root on beat 1, then turns around on beat 2 with a picked b3, 4, 5 and a chromatic A that leans into the next bar.

## 3. waltz

Voice: bass fifth on 1, light chords on 2 and 3. Three even beats.

```pattern
style: waltz
card: Nordic/Guitar/waltz
genre: Nordic
subgenre: waltz
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 88-126
register: MIDI 40..67
guitar[triad] : | R+5+8 ~ ~ . ' R+3+5 ~ . . ' R+3+5 ~ . . |
guitarVel     : | 7 . . . ' 5 . . . ' 5 . . . |
```
Anchor waltz guitar: a root-fifth-octave bass shape thumbed on beat 1, then a light three-note chord on beat 2 and beat 3. Three even beats with no lilt, unlike the polska.

```pattern
style: waltz
card: Nordic/Guitar/waltz
genre: Nordic
subgenre: waltz
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 88-126
register: MIDI 40..67
guitar[triad] : | R+5+8 ~ ~ . ' 3+5+8 ~ . . ' R+3+8 ~ . . |
guitarVel     : | 7 . . . ' 5 . . . ' 6 . . . |
```
Varies the anchor in 2 steps: beat 2 turns the chord over to its first inversion and beat 3 brightens to root, third and octave.

```pattern
style: waltz
card: Nordic/Guitar/waltz
genre: Nordic
subgenre: waltz
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 88-126
register: MIDI 40..67
guitar[triad] : | R+5+8 ~ ~ . ' R+3+5 ~ . . ' R+3+5 ~ R+3+5 ~ |
guitarVel     : | 7 . . . ' 5 . . . ' 5 . 4 . |
```
Keeps the bass shape and beat 2, then pushes the beat-3 chord twice so the next bar starts under a ringing chord.

## 4. schottis

Voice: boom on 1 and 2, offbeat chord on the 'and' of each beat. The hop lives in the offbeat.

```pattern
style: schottis
card: Nordic/Guitar/schottis
genre: Nordic
subgenre: schottis
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-130
register: MIDI 40..67
guitar[triad] : | R+5+8 ~ R+3+5 . ' R+5+8 ~ R+3+5 . |
guitarVel     : | 8 . 5 . ' 7 . 6 . |
```
Anchor schottis guitar: a low root-and-octave boom on 1, the offbeat chord on the 'and' of 1, the same pair on beat 2, and the second offbeat slightly stronger. The palm damps the boom so the offbeat speaks as a separate event.

```pattern
style: schottis
card: Nordic/Guitar/schottis
genre: Nordic
subgenre: schottis
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-130
register: MIDI 40..67
guitar[triad] : | R+5+8 ~ R+3+5 3+5+8 ' R+5+8 ~ 3+5+8 . |
guitarVel     : | 8 . 5 4 ' 7 . 6 . |
```
Varies the anchor in 2 steps: a soft extra chord on the 'a' of 1 thickens the hop, and the second offbeat takes the higher third-fifth-octave shape.

```pattern
style: schottis
card: Nordic/Guitar/schottis
genre: Nordic
subgenre: schottis
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-130
register: MIDI 40..67
guitar[triad] : | R+5+8 ~ R+3+5 . ' R+5+8 ~ R+3+5 3+5+8 |
guitarVel     : | 8 . 5 . ' 7 . 6 6 |
```
Keeps the boom and the first offbeat, then cuts the second offbeat and adds a higher chord on the 'a' of 2 to push into the next strain.

## 5. drone-tunes

Voice: one open fifth held as a pedal. No third, no chord change.

```pattern
style: drone-tunes
card: Nordic/Guitar/drone-tunes
genre: Nordic
subgenre: drone-tunes
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-92
register: MIDI 40..62
guitar[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ R+5 |
guitarVel     : | 5 . . . ' . . . . ' . . . . ' . . . 3 |
```
Anchor drone-tune guitar: the open fifth is struck once on beat 1, rings through the whole bar and is picked again softly on the last 16th as a pickup. No third and no chord change, so the modal melody owns the harmony.

```pattern
style: drone-tunes
card: Nordic/Guitar/drone-tunes
genre: Nordic
subgenre: drone-tunes
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-92
register: MIDI 40..62
guitar[open5] : | R+5 ~ ~ ~ ' ~ R+5 ~ ~ ' ~ ~ R+5 ~ ' ~ ~ ~ R+5 |
guitarVel     : | 5 . . . ' . 4 . . ' . . 4 . ' . . . 3 |
```
Varies the anchor in 2 steps: the pedal is re-struck on the 'e' of 2 and again on the 'and' of 3, a slow three-against-four pulse that nudges the tune without changing pitch.

```pattern
style: drone-tunes
card: Nordic/Guitar/drone-tunes
genre: Nordic
subgenre: drone-tunes
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-92
register: MIDI 40..62
guitar[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ R+5 ~ |
guitarVel     : | 5 . . . ' . . . . ' 4 . . . ' 4 . 4 . |
```
Holds the fifth through the first half, then re-strikes it on beat 3, beat 4 and the 'and' of 4, so the drone turns without any chord change.
