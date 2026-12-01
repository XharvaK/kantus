# Jazz / Bass: Pattern Figures

Structure-only idiomatic upright bass figures for all fourteen Jazz styles. Quarter-note walking with chord tones on strong beats and chromatic approaches is the core of swing, bebop and two-feel; the odd-meter fusion styles use the same grammar inside 7/4 and 11/4. Following the walking-bass exception, `swing` `verse8` and `chorus8` play a new walking line every bar matched to each bar's chord quality. Real timing and velocity curves come from recorded players (see `_datasets/`).

## 1. swing (Kantus id: `uprightJazz`)

```pattern
style: uprightJazz
card: Jazz/Bass/swing
genre: Jazz
subgenre: swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
register: MIDI 28..55
bass            : | R ~ ~ ~ ~ . ' b3 ~ ~ ~ ~ . ' 5 ~ ~ ~ ~ . ' A ~ ~ ~ ~ . |
bassVel         : | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 5 . . . . . |
```
Walking anchor: legato quarter notes with root on beat 1, minor third on beat 2, fifth on beat 3, and a chromatic approach to the next chord on beat 4.

```pattern
style: uprightJazz
card: Jazz/Bass/swing
genre: Jazz
subgenre: swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
register: MIDI 28..55
bass            : | R ~ ~ ~ ~ . ' b7 ~ ~ ~ ~ . ' 5 ~ ~ ~ ~ . ' A ~ ~ ~ ~ . |
bassVel         : | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 5 . . . . . |
```
Varies verseCell1 in 1 step: beat 2 drops to the flat seventh (b7) for a descending contour.

```pattern
style: uprightJazz
card: Jazz/Bass/swing
genre: Jazz
subgenre: swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
register: MIDI 28..55
bass            : | R ~ ~ ~ ~ . ' b3 ~ ~ ~ ~ . ' 5 ~ ~ ~ ~ . ' b7 ~ 7 ~ A ~ |
bassVel         : | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 5 . 5 . 5 . |
```
Holds the walking feel on beats 1 through 3, then adds a triplet chromatic turnaround on beat 4 into the next section.

```pattern
style: uprightJazz
card: Jazz/Bass/swing
genre: Jazz
subgenre: swing
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
progression: | Cm7 | Cm7 | Fm7 | Fm7 | Cm7 | Cm7 | Ab7 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass: R ~ ~ ~ ~ . ' 2 ~ ~ ~ ~ . ' b3 ~ ~ ~ ~ . ' 5 ~ ~ ~ ~ . | R ~ ~ ~ ~ . ' 2 ~ ~ ~ ~ . ' b3 ~ ~ ~ ~ . ' 5 ~ ~ ~ ~ . | R ~ ~ ~ ~ . ' b3 ~ ~ ~ ~ . ' 4 ~ ~ ~ ~ . ' 5 ~ ~ ~ ~ . | b7 ~ ~ ~ ~ . ' 5 ~ ~ ~ ~ . ' b3 ~ ~ ~ ~ . ' 2 ~ ~ . A ~ | R ~ ~ ~ ~ . ' 2 ~ ~ ~ ~ . ' b3 ~ ~ ~ ~ . ' 5 ~ ~ ~ ~ . | R ~ ~ ~ ~ . ' 2 ~ ~ ~ ~ . ' b3 ~ ~ ~ ~ . ' 5 ~ ~ ~ ~ . | R ~ ~ ~ ~ . ' 3 ~ ~ ~ ~ . ' 5 ~ ~ ~ ~ . ' b7 ~ ~ ~ ~ . | R ~ ~ ~ ~ . ' 3 ~ ~ ~ ~ . ' 5 ~ ~ . b7 ~ ' 6 ~ ~ . A ~ |
bassVel: 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 5 . . . . . | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 5 . . . . . | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 5 . . . . . | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 6 . . . 5 . | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 5 . . . . . | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 5 . . . . . | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 5 . . . . . | 7 . . . . . ' 6 . . . . . ' 6 . . . 5 . ' 6 . . . 5 . |```
True walking bass across the minor-blues-inflected verse: each bar plays a distinct line with chord tones on beats 1 and 3 and passing or chromatic approaches on beats 2 and 4; bar 4 adds a swung skip-note pickup into Cm7, bars 7-8 outline the major thirds of Ab7 and G7, and bar 8 walks with two swung skip notes into the chorus.

```pattern
style: uprightJazz
card: Jazz/Bass/swing
genre: Jazz
subgenre: swing
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
progression: | Fm7 | Fm7 | Bb7 | Bb7 | Ebmaj7 | Ebmaj7 | Dm7b5 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass: R ~ ~ ~ ~ . ' 3 ~ ~ ~ ~ . ' 5 ~ ~ ~ ~ . ' 3 ~ ~ ~ ~ . | R ~ ~ ~ ~ . ' 3 ~ ~ ~ ~ . ' 5 ~ ~ ~ ~ . ' 3 ~ ~ ~ ~ . | R ~ ~ ~ ~ . ' 3 ~ ~ ~ ~ . ' 5 ~ ~ ~ ~ . ' 6 ~ ~ ~ ~ . | b7 ~ ~ ~ ~ . ' 5 ~ ~ ~ ~ . ' 3 ~ ~ ~ ~ . ' 2 ~ ~ . A ~ | R ~ ~ ~ ~ . ' 3 ~ ~ ~ ~ . ' 5 ~ ~ ~ ~ . ' 3 ~ ~ ~ ~ . | R ~ ~ ~ ~ . ' 3 ~ ~ ~ ~ . ' 5 ~ ~ ~ ~ . ' 3 ~ ~ ~ ~ . | R ~ ~ ~ ~ . ' b3 ~ ~ ~ ~ . ' b5 ~ ~ ~ ~ . ' b7 ~ ~ ~ ~ . | R ~ ~ ~ ~ . ' 3 ~ ~ ~ ~ . ' 5 ~ ~ . b7 ~ ' 5 ~ ~ . A ~ |
bassVel: 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 6 . . . . . | 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 6 . . . . . | 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 6 . . . . . | 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 7 . . . 6 . | 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 6 . . . . . | 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 6 . . . . . | 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 6 . . . . . | 8 . . . . . ' 7 . . . . . ' 7 . . . 6 . ' 7 . . . 6 . |```
Chorus lifts over the verse with stronger quarter-note weight, wider octave range, and extra swung skip notes (bars 2, 4 and 8); each bar matches its chord quality (minor 3rd on Fm7, major 3rd on Bb7 and Ebmaj7, b3 and b5 on Dm7b5, major 3rd and b7 on G7) before turning back to the top.

## 2. bebop

```pattern
style: bebop
card: Jazz/Bass/bebop
genre: Jazz
subgenre: bebop
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
register: MIDI 28..55
bass            : | R . . . . . ' b3 . . . . . ' b7 . . . . . ' A . . . . . |
bassVel         : | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 5 . . . . . |
```
Bebop walking anchor: root, minor third, flat seventh and a chromatic approach, quarters throughout with the flat seventh replacing the fifth for a more modern sound.

```pattern
style: bebop
card: Jazz/Bass/bebop
genre: Jazz
subgenre: bebop
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
register: MIDI 28..55
bass            : | R . . . . . ' 2 . . . . . ' b7 . . . . . ' A . . . . . |
bassVel         : | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 5 . . . . . |
```
Varies the anchor in 1 step: beat 2: bass b3 to 2.

```pattern
style: bebop
card: Jazz/Bass/bebop
genre: Jazz
subgenre: bebop
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
register: MIDI 28..55
bass            : | R . . . . . ' b3 . . . . . ' 5 . . . b7 . ' 7 . . . A . |
bassVel         : | 7 . . . . . ' 6 . . . . . ' 6 . . . 5 . ' 5 . . . 5 . |
```
Same bar: the groove holds in beats 1 and 2, then the last two beats turn around with a chromatic or arpeggiated pickup into the next section.

## 3. two-feel (Kantus id: `jazzTwoFeel`)

```pattern
style: jazzTwoFeel
card: Jazz/Bass/two-feel
genre: Jazz
subgenre: two-feel
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
register: MIDI 28..55
bass            : | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' A ~ ~ ~ ~ ~ |
bassVel         : | 7 . . . . . ' . . . . . . ' 6 . . . . . ' 5 . . . . . |
```
Two-feel anchor: root held for two beats, fifth on beat 3 held, chromatic approach in beat 4, so the line moves in half notes with a single push.

```pattern
style: jazzTwoFeel
card: Jazz/Bass/two-feel
genre: Jazz
subgenre: two-feel
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
register: MIDI 28..55
bass            : | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' b3 ~ ~ ~ ~ ~ ' A ~ ~ ~ ~ ~ |
bassVel         : | 7 . . . . . ' . . . . . . ' 6 . . . . . ' 5 . . . . . |
```
Varies the anchor in 1 step: beat 3: bass 5 to b3.

```pattern
style: jazzTwoFeel
card: Jazz/Bass/two-feel
genre: Jazz
subgenre: two-feel
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
register: MIDI 28..55
bass            : | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' b7 ~ 7 . A ~ |
bassVel         : | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 5 . 5 . 5 . |
```
Same bar: the groove holds in beats 1 and 2, then the last two beats turn around with a chromatic or arpeggiated pickup into the next section.

```pattern
style: jazzTwoFeel
card: Jazz/Bass/two-feel
genre: Jazz
subgenre: two-feel
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
progression: | Cm7 | Cm7 | Fm7 | Fm7 | Cm7 | Cm7 | Ab7 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass: R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' A ~ ~ ~ ~ ~ | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' A ~ ~ ~ ~ ~ | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' b3 ~ ~ ~ ~ ~ ' A ~ ~ ~ ~ ~ | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' b7 ~ b7 ~ A ~ | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' A ~ ~ ~ ~ ~ | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' A ~ ~ ~ ~ ~ | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' b7 ~ ~ ~ ~ ~ ' 9 ~ ~ ~ ~ ~ | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ ~ ~ ' 5 ~ b7 ~ b7 ~ ' 9 ~ b7 ~ A ~ |
bassVel         : | 7 . . . . . ' . . . . . . ' 6 . . . . . ' 5 . . . . . | 7 . . . . . ' . . . . . . ' 6 . . . . . ' 5 . . . . . | 7 . . . . . ' . . . . . . ' 6 . . . . . ' 5 . . . . . | 7 . . . . . ' . . . . . . ' 6 . . . . . ' 5 . 5 . 5 . | 7 . . . . . ' . . . . . . ' 6 . . . . . ' 5 . . . . . | 7 . . . . . ' . . . . . . ' 6 . . . . . ' 5 . . . . . | 7 . . . . . ' . . . . . . ' 6 . . . . . ' 5 . . . . . | 7 . . . . . ' 6 . . . . . ' 6 . 5 . 5 . ' 5 . 5 . 5 . |```
Bars 1, 2, 5 and 6 hold the two-feel half-note anchor; bar 3 swaps beat 3 from the fifth to the third (1 step); bar 4 plays a triplet chromatic turnaround (b7-7-A) on beat 4; bar 7 shifts beat 3 to b7 and beat 4 to the 9th (2 steps); bar 8 breaks into a walking triplet climb across beats 2-4 into the chorus. The b3 is a deliberate blue note against the major or dominant chord.

```pattern
style: jazzTwoFeel
card: Jazz/Bass/two-feel
genre: Jazz
subgenre: two-feel
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
progression: | Fm7 | Fm7 | Bb7 | Bb7 | Ebmaj7 | Ebmaj7 | Dm7b5 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
bass: R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' A ~ ~ ~ ~ ~ | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' A ~ ~ ~ ~ ~ | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' b3 ~ ~ ~ ~ ~ ' A ~ ~ ~ ~ ~ | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' b7 ~ b7 ~ A ~ | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' A ~ ~ ~ ~ ~ | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' A ~ ~ ~ ~ ~ | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' b7 ~ ~ ~ ~ ~ ' 9 ~ ~ ~ ~ ~ | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ ~ ~ ' 5 ~ b7 ~ b7 ~ ' 9 ~ b7 ~ A ~ |
bassVel         : | 8 . . . . . ' . . . . . . ' 7 . . . . . ' 6 . . . . . | 8 . . . . . ' . . . . . . ' 7 . . . . . ' 6 . . . . . | 8 . . . . . ' . . . . . . ' 7 . . . . . ' 6 . . . . . | 8 . . . . . ' . . . . . . ' 7 . . . . . ' 6 . 6 . 6 . | 8 . . . . . ' . . . . . . ' 7 . . . . . ' 6 . . . . . | 8 . . . . . ' . . . . . . ' 7 . . . . . ' 6 . . . . . | 8 . . . . . ' . . . . . . ' 7 . . . . . ' 6 . . . . . | 8 . . . . . ' 7 . . . . . ' 7 . 6 . 6 . ' 6 . 6 . 6 . |```
Chorus lifts over the verse with firmer half-note weight on every downbeat; bars 1, 2, 5 and 6 hold the two-feel anchor, bar 3 shifts beat 3 to the third (1 step), bar 4 runs a beat-4 chromatic turnaround, bar 7 moves beats 3-4 to b7 and 9 (2 steps), and bar 8 walks up in triplets into the return. The b3 is a deliberate blue note against the major or dominant chord.

## 4. ballad-brushes

```pattern
style: ballad-brushes
card: Jazz/Bass/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
register: MIDI 28..55
bass            : | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
bassVel         : | 5 . . . . . ' . . . . . . ' . . . . . . ' . . . . . . |
```
Ballad anchor: whole-note root under the melody, no motion, letting the piano and brushes carry the time.

```pattern
style: ballad-brushes
card: Jazz/Bass/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
register: MIDI 28..55
bass            : | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
bassVel         : | 5 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
```
Varies the anchor in 1 step: beat 3: shortens the bass hold into 5.

```pattern
style: ballad-brushes
card: Jazz/Bass/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
register: MIDI 28..55
bass            : | R ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' 5 ~ ~ ~ b3 ~ ' A ~ ~ ~ ~ ~ |
bassVel         : | 5 . . . . . ' . . . . . . ' 4 . . . 4 . ' 5 . . . . . |
```
Same bar: the groove holds in beats 1 and 2, then the last two beats turn around with a chromatic or arpeggiated pickup into the next section.

## 5. jazz-waltz

```pattern
style: jazz-waltz
card: Jazz/Bass/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: verseCell1
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
register: MIDI 28..55
bass            : | R . . . . . ' b3 . . . . . ' A . . . . . |
bassVel         : | 7 . . . . . ' 6 . . . . . ' 5 . . . . . |
```
Waltz walking anchor: root on 1, minor third on 2, chromatic approach on 3.

```pattern
style: jazz-waltz
card: Jazz/Bass/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: verseCell2
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
register: MIDI 28..55
bass            : | R . . . . . ' 5 . . . . . ' A . . . . . |
bassVel         : | 7 . . . . . ' 6 . . . . . ' 5 . . . . . |
```
Varies the anchor in 1 step: beat 2: bass b3 to 5.

```pattern
style: jazz-waltz
card: Jazz/Bass/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: turnaround
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
register: MIDI 28..55
bass            : | R ~ ~ ~ ~ ~ ' b3 ~ ~ ~ ~ ~ ' 5 ~ ~ A ~ ~ |
bassVel         : | 7 . . . . . ' 6 . . . . . ' 5 . . 5 . . |
```
Same bar: the groove holds in beats 1 and 2, then the last two beats turn around with a chromatic or arpeggiated pickup into the next section.

## 6. hard-bop

```pattern
style: hard-bop
card: Jazz/Bass/hard-bop
genre: Jazz
subgenre: hard-bop
part: verseCell1
same_as: Jazz/Bass/bebop
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
register: MIDI 28..55
bass            : | R . . . . . ' b3 . . . . . ' b7 . . . . . ' A . . . . . |
bassVel         : | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 6 . . . . . |```
Hard-bop walking anchor: root, minor third, flat seventh, chromatic approach, with a heavier blues colour on beat 3. Both styles share the same root-and-fifth scaffold; tempo, note length and the surrounding fills carry the style difference.

```pattern
style: hard-bop
card: Jazz/Bass/hard-bop
genre: Jazz
subgenre: hard-bop
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
register: MIDI 28..55
bass            : | R . . . . . ' 4 . . . . . ' b7 . . . . . ' A . . . . . |
bassVel         : | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 6 . . . . . |
```
Varies the anchor in 1 step: beat 2: bass b3 to 4.

```pattern
style: hard-bop
card: Jazz/Bass/hard-bop
genre: Jazz
subgenre: hard-bop
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
register: MIDI 28..55
bass            : | R . . . . . ' b3 . . . . . ' 5 . . . #5 . ' 6 . . . A . |
bassVel         : | 7 . . . . . ' 6 . . . . . ' 6 . . . 5 . ' 5 . . . 5 . |
```
Same bar: the groove holds in beats 1 and 2, then the last two beats turn around with a chromatic or arpeggiated pickup into the next section.

## 7. modal

```pattern
style: modal
card: Jazz/Bass/modal
genre: Jazz
subgenre: modal
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
register: MIDI 28..55
bass            : | R . . . . . ' 2 . . . . . ' 4 . . . . . ' 5 . . . . . |
bassVel         : | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 5 . . . . . |
```
Modal anchor: root, second, fourth, fifth, avoiding the third so the line stays modal rather than functional.

```pattern
style: modal
card: Jazz/Bass/modal
genre: Jazz
subgenre: modal
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
register: MIDI 28..55
bass            : | R . . . . . ' b7 . . . . . ' 4 . . . . . ' 5 . . . . . |
bassVel         : | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 5 . . . . . |
```
Varies the anchor in 1 step: beat 2: bass 2 to b7.

```pattern
style: modal
card: Jazz/Bass/modal
genre: Jazz
subgenre: modal
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
register: MIDI 28..55
bass            : | R . . . . . ' 2 . . . . . ' 4 . . . b7 . ' 4 . . . A . |
bassVel         : | 7 . . . . . ' 6 . . . . . ' 6 . . . 5 . ' 5 . . . 5 . |
```
Same bar: the groove holds in beats 1 and 2, then the last two beats turn around with a chromatic or arpeggiated pickup into the next section.

## 8. straight-eighth

```pattern
style: straight-eighth
card: Jazz/Bass/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
register: MIDI 28..55
bass            : | R . . . ' b3 . . . ' 5 . . . ' A . . . |
bassVel         : | 7 . . . ' 6 . . . ' 6 . . . ' 6 . . . |
```
Straight-eighth walking anchor: root, minor third, fifth, chromatic approach in even quarter notes under a straight-eighth ride.

```pattern
style: straight-eighth
card: Jazz/Bass/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
register: MIDI 28..55
bass            : | R . . . ' 2 . . . ' 5 . . . ' A . . . |
bassVel         : | 7 . . . ' 6 . . . ' 6 . . . ' 6 . . . |
```
Varies the anchor in 1 step: beat 2: bass b3 to 2.

```pattern
style: straight-eighth
card: Jazz/Bass/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
register: MIDI 28..55
bass            : | R . . . ' b3 . . . ' 5 . b7 . ' 7 . A . |
bassVel         : | 7 . . . ' 6 . . . ' 6 . 5 . ' 5 . 5 . |
```
Same bar: the groove holds in beats 1 and 2, then the last two beats turn around with a chromatic or arpeggiated pickup into the next section.

## 9. new-orleans-second-line

```pattern
style: new-orleans-second-line
card: Jazz/Bass/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
register: MIDI 28..55
bass            : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' A ~ b7 ~ |
bassVel         : | 8 . . . ' . . . . ' 7 . . . ' 6 . 6 . |
```
Second-line anchor: root held over the first two beats, fifth on beat 3, chromatic approach and flat seventh pickup at the end of the bar.

```pattern
style: new-orleans-second-line
card: Jazz/Bass/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
register: MIDI 28..55
bass            : | R ~ ~ ~ ' 2 ~ R ~ ' 5 ~ ~ ~ ' A ~ b7 ~ |
bassVel         : | 8 . . . ' 6 . 6 . ' 7 . . . ' 6 . 6 . |
```
Varies the anchor in 2 steps: beat 2: shortens the bass hold into 2; the 'and' of 2: shortens the bass hold into R.

```pattern
style: new-orleans-second-line
card: Jazz/Bass/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
register: MIDI 28..55
bass            : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ b7 ~ ' A ~ R ~ |
bassVel         : | 8 . . . ' . . . . ' 7 . 6 . ' 6 . 8 . |
```
Same bar: the groove holds in beats 1 and 2, then the last two beats turn around with a chromatic or arpeggiated pickup into the next section.

## 10. gypsy-jazz

```pattern
style: gypsy-jazz
card: Jazz/Bass/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
register: MIDI 28..55
bass            : | R ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' 8 ~ ~ ~ ~ ~ ' A ~ ~ ~ ~ ~ |
bassVel         : | 8 . . . . . ' 7 . . . . . ' 6 . . . . . ' 6 . . . . . |
```
Gypsy-jazz anchor: root held for two beats, fifth for two beats, octave root on beat 3, chromatic approach in beat 4, the two-feel pulse of la pompe.

```pattern
style: gypsy-jazz
card: Jazz/Bass/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
register: MIDI 28..55
bass            : | R ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' b3 ~ ~ ~ ~ ~ ' A ~ ~ ~ ~ ~ |
bassVel         : | 8 . . . . . ' 7 . . . . . ' 6 . . . . . ' 6 . . . . . |
```
Varies the anchor in 1 step: beat 3: bass 8 to b3.

```pattern
style: gypsy-jazz
card: Jazz/Bass/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
register: MIDI 28..55
bass            : | R ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ ' b7 ~ 7 ~ 8 ~ ' A ~ ~ ~ ~ ~ |
bassVel         : | 8 . . . . . ' 7 . . . . . ' 6 . 5 . 5 . ' 6 . . . . . |
```
Same bar: the groove holds in beats 1 and 2, then the last two beats turn around with a chromatic or arpeggiated pickup into the next section.

## 11. big-band

```pattern
style: big-band
card: Jazz/Bass/big-band
genre: Jazz
subgenre: big-band
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
register: MIDI 28..55
bass            : | R . . . . . ' b3 . . . . . ' 5 . . . . . ' A . . . . . |
bassVel         : | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 5 . . . . . |
```
Big-band walking anchor: root, minor third, fifth, chromatic approach, quarter notes locked to the chart's accents.

```pattern
style: big-band
card: Jazz/Bass/big-band
genre: Jazz
subgenre: big-band
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
register: MIDI 28..55
bass            : | R . . . . . ' 2 . . . . . ' 5 . . . . . ' b7 . . . . . |
bassVel         : | 7 . . . . . ' 6 . . . . . ' 6 . . . . . ' 5 . . . . . |
```
Varies the anchor in 2 steps: beat 2: bass b3 to 2; beat 4: bass A to b7.

```pattern
style: big-band
card: Jazz/Bass/big-band
genre: Jazz
subgenre: big-band
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
register: MIDI 28..55
bass            : | R . . . . . ' b3 . . . . . ' 5 . . . b7 . ' 7 . . . A . |
bassVel         : | 7 . . . . . ' 6 . . . . . ' 6 . . . 5 . ' 5 . . . 5 . |
```
Same bar: the groove holds in beats 1 and 2, then the last two beats turn around with a chromatic or arpeggiated pickup into the next section.

## 12. jazz-fusion-4-4

```pattern
style: jazz-fusion-4-4
card: Jazz/Bass/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 28..55
bass            : | R . . R ' . . 5 . ' . . b7 . ' . . A . |
bassVel         : | 8 . . 6 ' . . 6 . ' . . 6 . ' . . 5 . |
```
Fusion anchor: root on 1, a 16th push on the 'a' of 1, fifth on the 'and' of 2, flat seventh on the 'and' of 3, chromatic approach on the 'a' of 4.

```pattern
style: jazz-fusion-4-4
card: Jazz/Bass/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 28..55
bass            : | R . . R ' . . b7 . ' . . 9 . ' . . A . |
bassVel         : | 8 . . 6 ' . . 6 . ' . . 6 . ' . . 5 . |
```
Varies the anchor in 2 steps: the 'and' of 2: bass 5 to b7; the 'and' of 3: bass b7 to 9.

```pattern
style: jazz-fusion-4-4
card: Jazz/Bass/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 28..55
bass            : | R . . R ' . . 5 . ' b7 . 9 . ' . . A . |
bassVel         : | 8 . . 6 ' . . 6 . ' 6 . 6 . ' . . 5 . |
```
Same bar: the groove holds in beats 1 and 2, then the last two beats turn around with a chromatic or arpeggiated pickup into the next section.

## 13. jazz-fusion-7-4

```pattern
style: jazz-fusion-7-4
card: Jazz/Bass/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: verseCell1
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
register: MIDI 28..55
bass            : | R . . . . . . . 5 . . . . . . . ' R . . . . . b7 . . . A . |
bassVel         : | 8 . . . . . . . 7 . . . . . . . ' 7 . . . . . 6 . . . 5 . |
```
7/4 fusion anchor: root on beat 1, fifth on beat 3, root on beat 5, flat seventh on the 'and' of 6, chromatic approach in the last beat of the 4+3 bar.

```pattern
style: jazz-fusion-7-4
card: Jazz/Bass/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: verseCell2
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
register: MIDI 28..55
bass            : | R . . . . . . . 5 . . . . . . . ' 9 . . . . . b7 . . . A . |
bassVel         : | 8 . . . . . . . 7 . . . . . . . ' 7 . . . . . 6 . . . 5 . |
```
Varies the anchor in 1 step: beat 5: bass R to 9.

```pattern
style: jazz-fusion-7-4
card: Jazz/Bass/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: turnaround
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
register: MIDI 28..55
bass            : | R . . . . . . . 5 . . . . . . . ' R . . . b7 . 9 . . . A . |
bassVel         : | 8 . . . . . . . 7 . . . . . . . ' 7 . . . 6 . 6 . . . 5 . |
```
Same bar: the groove holds in beats 1 and 2, then the last two beats turn around with a chromatic or arpeggiated pickup into the next section.

## 14. jazz-fusion-11-4

```pattern
style: jazz-fusion-11-4
card: Jazz/Bass/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: verseCell1
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
register: MIDI 28..55
bass            : | R . . . . . . . . . . . ' 5 . . . . . . . . . . . ' R . . . . . . . . . . . ' b7 . . . . . A . |
bassVel         : | 8 . . . . . . . . . . . ' 7 . . . . . . . . . . . ' 7 . . . . . . . . . . . ' 6 . . . . . 5 . |
```
11/4 fusion anchor: root on beat 1, fifth on beat 4, root on beat 7, flat seventh on beat 10, chromatic approach in the final 2-beat tag.

```pattern
style: jazz-fusion-11-4
card: Jazz/Bass/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: verseCell2
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
register: MIDI 28..55
bass            : | R . . . . . . . . . . . ' 5 . . . . . . . . . . . ' 9 . . . . . . . . . . . ' b7 . . . . . A . |
bassVel         : | 8 . . . . . . . . . . . ' 7 . . . . . . . . . . . ' 7 . . . . . . . . . . . ' 6 . . . . . 5 . |
```
Varies the anchor in 1 step: beat 7: bass R to 9.

```pattern
style: jazz-fusion-11-4
card: Jazz/Bass/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: turnaround
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
register: MIDI 28..55
bass            : | R . . . . . . . . . . . ' 5 . . . . . . . . . . . ' R . . . . . . . . . . . ' b7 . . . 9 . A . |
bassVel         : | 8 . . . . . . . . . . . ' 7 . . . . . . . . . . . ' 7 . . . . . . . . . . . ' 6 . . . 6 . 5 . |
```
Same bar: the groove holds in beats 1 and 2, then the last two beats turn around with a chromatic or arpeggiated pickup into the next section.

