# Brazilian / Keys: Pattern Figures

Structure-only idiomatic keyboard figures for all eight Brazilian styles. Real timing and velocity feel come from recorded performances (see `_datasets/`). The styles differ in what the keyboard is for: bossa piano plays soft rootless stabs over a root-fifth left hand, samba piano answers the tamborim in 3+3+2 cells, batucada has almost no keys, partido-alto doubles that cell with a swing, baião and forró belong to the accordion, MPB uses through-composed extended harmony, and samba-funk plays short Rhodes or Clavinet stabs locked to the bass.

## 1. bossa-nova

```pattern
style: bossa-nova
card: Brazilian/Keys/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-140
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' . . . . ' . . . . |
keysRH[triad] : | 3+7+9 ~ . . ' . . 3+7+9 . ' . . 3+7+9 . ' . . 3+7+9 . |
keysRHVel     : | 6 . . . ' . . 5 . ' . . 6 . ' . . 5 . |
```
The bossa comp: left hand holds root and fifth for the whole bar, right hand plays three-note rootless voicings (3, 7, 9) on beat 1, the "&" of 2, the "&" of 3 and the "&" of 4. The right hand stays in the middle register and never doubles the guitar's every stab.

```pattern
style: bossa-nova
card: Brazilian/Keys/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-140
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | 3+7+9 ~ . . ' . . 3+7+9 . ' . . 3+5+8 . ' . . 3+7+9 . |
keysRHVel     : | 6 . . . ' . . 5 . ' . . 6 . ' . . 5 . |
```
Varies verseCell1 in 2 steps: the left hand re-states the fifth on beat 3 and the right hand opens the third stab to a 5-8-3 voicing, a small harmonic lift under a long sung note.

```pattern
style: bossa-nova
card: Brazilian/Keys/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-140
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | 3+7+9 ~ . . ' . . 3+7+9 . ' 3+7+9 ~ . . ' . 3+5+8 . . |
keysRHVel     : | 6 . . . ' . . 5 . ' 6 . . . ' . 6 . . |
```
Holds the comp through beats 1 and 2, then turns with a fifth-octave left hand and a right-hand climb in beats 3 and 4.

```pattern
style: bossa-nova
card: Brazilian/Keys/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-134
progression: | Cmaj7 | Dm9 | Em7 | A7b9 | Dm9 | G13 | Cmaj7 | Bb13 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..90
keysLH[open5]: R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | . ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | . ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel: 7 . . . ' . . . . ' . . . . ' . . . . | 7 . . . ' . . . . ' . . . . ' . . . . | . . . . ' . . . . ' . . . . ' . . . . | 7 . . . ' . . . . ' . . . . ' . . . . | 7 . . . ' . . . . ' . . . . ' . . . . | 7 . . . ' . . . . ' . . . . ' . . . . | . . . . ' . . . . ' . . . . ' . . . . | 7 . . . ' . . . . ' 6 . . . ' 6 . . . |
keysRH[triad]: 3+7+9 ~ . . ' . . 3+7+9 . ' . . 3+7+9 . ' . . 3+7+9 . | 3+b7+9 ~ . . ' . . 3+b7+9 . ' . . 3+b7+9 . ' . . 3+b7+9 . | 3+b7+9 ~ . . ' . . 3+b7+9 . ' . . 3+b7+9 . ' . . 3+b7+9 . | 3+b7+9 ~ . . ' . . 3+b7+9 . ' . . 3+b7+9 . ' . 3+5+8 3+b7+9 . | 3+b7+9 ~ . . ' . . 3+b7+9 . ' . . 3+b7+9 . ' . . 3+b7+9 . | 3+b7+9 ~ . . ' . . 3+b7+9 . ' . . 3+b7+9 . ' . . 3+b7+9 . | 3+7+9 ~ . . ' . . 3+7+9 . ' . . 3+7+9 . ' . . 3+7+9 . | 3+b7+9 ~ . . ' . . 3+b7+9 . ' 3+5+8 3+b7+9 . . ' . 3+b7+9 3+5+8 . |
keysRHVel: 6 . . . ' . . 5 . ' . . 6 . ' . . 5 . | 6 . . . ' . . 5 . ' . . 6 . ' . . 5 . | 6 . . . ' . . 5 . ' . . 6 . ' . . 5 . | 6 . . . ' . . 5 . ' . . 6 . ' . 6 5 . | 6 . . . ' . . 5 . ' . . 6 . ' . . 5 . | 6 . . . ' . . 5 . ' . . 6 . ' . . 5 . | 6 . . . ' . . 5 . ' . . 6 . ' . . 5 . | 6 . . . ' . . 5 . ' 6 5 . . ' . 6 6 . |```
Bars 1, 2, 5 and 6 hold the root-fifth left hand and the three-stab right hand; bar 3 re-states the left-hand fifth and opens the third stab to 5-8-3 (2 steps); bar 4 adds a 5-8-3 chord on the "e" of 4 in the last group (1 step); bar 7 changes the last stab to 5-8-3 (1 step); bar 8 climbs through 5-8-3 and 3-7-9 with the left hand moving to the fifth and back (6 steps) into the chorus.

```pattern
style: bossa-nova
card: Brazilian/Keys/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-134
progression: | Fmaj7 | Bb7 | Am7 | D7b9 | Gm7 | C7 | Fmaj7 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 36..90
keysLH[unison+12]: R+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | . ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | . ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' R+8 ~ ~ ~ |
keysLHVel: 8 . . . ' . . . . ' . . . . ' . . . . | 8 . . . ' . . . . ' . . . . ' . . . . | . . . . ' . . . . ' . . . . ' . . . . | 8 . . . ' . . . . ' . . . . ' 7 . . . | 8 . . . ' . . . . ' . . . . ' . . . . | 8 . . . ' . . . . ' . . . . ' . . . . | . . . . ' . . . . ' . . . . ' . . . . | 8 . . . ' . . . . ' 7 . . . ' 8 . . . |
keysRH[cluster]: 3+5+7+9 ~ . . ' . . 3+5+7+9 . ' . . 3+5+7+9 . ' . . 3+5+7+9 . | 3+5+b7+9 ~ . . ' . . 3+5+b7+9 . ' . . 3+5+b7+9 . ' . . 3+5+b7+9 . | 3+5+b7+9 ~ . . ' . . 3+5+b7+9 . ' . . 3+5+b7+9 . ' . . 3+5+b7+9 . | 3+5+b7+9 ~ . . ' . . 3+5+b7+9 . ' . . 3+5+b7+9 . ' . 3+5+b7+9 3+5+b7+9 . | 3+5+b7+9 ~ . . ' . . 3+5+b7+9 . ' . . 3+5+b7+9 . ' . . 3+5+b7+9 . | 3+5+b7+9 ~ . . ' . . 3+5+b7+9 . ' . . 3+5+b7+9 . ' . . 3+5+b7+9 . | 3+5+7+9 ~ . . ' . . 3+5+7+9 . ' . . 3+5+7+9 . ' . . 3+5+7+9 . | 3+5+b7+9 ~ . . ' . . 3+5+b7+9 . ' 3+5+b7+9 3+5+b7+9 . . ' . 3+5+b7+9 3+5+b7+9 . |
keysRHVel: 8 . . . ' . . 7 . ' . . 8 . ' . . 7 . | 8 . . . ' . . 7 . ' . . 8 . ' . . 7 . | 8 . . . ' . . 7 . ' . . 8 . ' . . 7 . | 8 . . . ' . . 7 . ' . . 8 . ' . 7 7 . | 8 . . . ' . . 7 . ' . . 8 . ' . . 7 . | 8 . . . ' . . 7 . ' . . 8 . ' . . 7 . | 8 . . . ' . . 7 . ' . . 8 . ' . . 7 . | 8 . . . ' . . 7 . ' 8 7 . . ' . 8 7 . |```
Chorus8 lifts over verse8 with wider left-hand octaves, four-note clusters instead of three-note voicings and a louder upper voice; bar 3 adds a chord on the "a" of 3 and changes the final stab to the b7 color (3 steps); bar 4 adds a b7 chord on the "e" of 4 and a left-hand octave on the last beat (2 steps); bar 7 changes the final stab again and moves the left hand to the fifth-octave, holding it (2 steps); bar 8 climbs through the full cluster and the b7 color (6 steps).

## 2. samba

```pattern
style: samba
card: Brazilian/Keys/samba
genre: Brazilian
subgenre: samba
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-112
register: MIDI 36..88
keysLH[open5] : | R+5 ~ . . ' R+5 ~ . . |
keysLHVel     : | 7 . . . ' 6 . . . |
keysRH[triad] : | 3+5+7 . . 3+5+7 ' . . 3+5+7 . |
keysRHVel     : | 6 . . 5 ' . . 6 . |
```
One bar of samba comping in 2/4: the left hand marks both beats with root and fifth; the right hand plays the 3+3+2 cell on sixteenths 1, 4 and 7, three-note voicings. The last chord is left short so the tamborim is heard.

```pattern
style: samba
card: Brazilian/Keys/samba
genre: Brazilian
subgenre: samba
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-112
register: MIDI 36..88
keysLH[open5] : | R+5 ~ . . ' . R+5 . . |
keysLHVel     : | 7 . . . ' . 6 . . |
keysRH[triad] : | 3+5+7 . . 3+5+7 ' . . 3+5+7 3+5+7 |
keysRHVel     : | 6 . . 5 ' . . 6 5 |
```
Varies verseCell1 in 3 steps: the left hand moves to the "e" of 2 and the right hand adds a fourth chord on the last sixteenth, the answer that leads into the next bar.

```pattern
style: samba
card: Brazilian/Keys/samba
genre: Brazilian
subgenre: samba
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-112
register: MIDI 36..88
keysLH[open5] : | R+5 ~ . . ' 5+8 ~ . . |
keysLHVel     : | 7 . . . ' 6 . . . |
keysRH[triad] : | 3+5+7 . . 3+5+7 ' . 3+5+7 . 3+5+7 |
keysRHVel     : | 6 . . 5 ' . 5 . 5 |
```
Holds the cell through beat 1, then turns with a fifth-octave left hand and a right-hand push across beat 2.

## 3. batucada

```pattern
style: batucada
card: Brazilian/Keys/batucada
genre: Brazilian
subgenre: batucada
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-126
register: MIDI 48..84
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 6 . . . ' . . . . |
keysRH[triad] : | 3+5+7 . 3+5+7 . ' 3+5+7 . 3+5+7 . |
keysRHVel     : | 7 . 6 . ' 7 . 6 . |
```
Batucada is unaccompanied percussion. When keys are present, the right hand doubles the tamborim call on the 8th-note grid and the left hand holds a tonic fifth; there is no continuous comping, and the call stops for every parada.

```pattern
style: batucada
card: Brazilian/Keys/batucada
genre: Brazilian
subgenre: batucada
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-126
register: MIDI 48..84
keysLH[open5] : | R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel     : | 6 . . . ' 5 . . . |
keysRH[triad] : | 3+5+7 . 3+5+7 3+5+7 ' 3+5+7 . 3+5+7 . |
keysRHVel     : | 7 . 6 5 ' 7 . 6 . |
```
Varies verseCell1 in 2 steps: a fourth stroke in the call on the "a" of 1 and a left-hand re-statement on beat 2, the way a repique answer doubles the tamborim.

```pattern
style: batucada
card: Brazilian/Keys/batucada
genre: Brazilian
subgenre: batucada
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-126
register: MIDI 48..84
keysLH[open5] : | R+5 ~ ~ ~ ' 5+8 ~ ~ ~ |
keysLHVel     : | 6 . . . ' 5 . . . |
keysRH[triad] : | 3+5+7 . 3+5+7 . ' 3+5+7 3+5+7 . . |
keysRHVel     : | 7 . 6 . ' 6 5 . . |
```
A parada call: the left hand moves to the fifth-octave and the right hand answers twice on beat 2, then stops.

## 4. partido-alto

```pattern
style: partido-alto
card: Brazilian/Keys/partido-alto
genre: Brazilian
subgenre: partido-alto
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-116
register: MIDI 36..88
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | 3+5+7 . . 3+5+7 ' . . 3+5+7 . ' 3+5+7 . . 3+5+7 ' . . 3+5+7 . |
keysRHVel     : | 6 . . 5 ' . . 6 . ' 6 . . 5 ' . . 6 . |
```
The partido-alto piano comp: the left hand marks the two halves of the 4/4 bar; the right hand plays the 3+3+2 cell twice, on sixteenths 1, 4, 7, 9, 12 and 15. The cell answers the tamborim, so it must swing with it.

```pattern
style: partido-alto
card: Brazilian/Keys/partido-alto
genre: Brazilian
subgenre: partido-alto
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-116
register: MIDI 36..88
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' 5 . . . |
keysRH[triad] : | 3+5+7 . . 3+5+7 ' . . 3+5+7 . ' 3+5+7 . . 3+5+7 ' . . 3+5+8 . |
keysRHVel     : | 6 . . 5 ' . . 6 . ' 6 . . 5 ' . . 6 . |
```
Varies verseCell1 in 2 steps: the left hand re-states the fifth on the last beat and the final cell opens to 5-8-3, a harmonic lift into the refrain.

```pattern
style: partido-alto
card: Brazilian/Keys/partido-alto
genre: Brazilian
subgenre: partido-alto
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-116
register: MIDI 36..88
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[triad] : | 3+5+7 . . 3+5+7 ' . . 3+5+7 . ' 3+5+7 . 5+7+9 . ' 5+7+9 . 3+5+7 . |
keysRHVel     : | 6 . . 5 ' . . 6 . ' 6 . 5 . ' 6 . 5 . |
```
Holds the double cell through beats 1 and 2, then turns with a fifth-octave left hand and a right-hand climb through two voicings across beats 3 and 4.

## 5. baiao

```pattern
style: baiao
card: Brazilian/Keys/baiao
genre: Brazilian
subgenre: baiao
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-126
register: MIDI 48..84
keysLH[open5] : | R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
keysLHVel     : | 8 . . . ' 7 . . . |
keysRH[triad] : | 3+5+7 ~ ~ ~ ' 3+5+7 3+5+7 3+5+7 . |
keysRHVel     : | 7 . . . ' 6 6 5 . |
```
The baião accordion: the left hand plays the bom on both beats, the right hand holds a chord on beat 1 and repeats it in a quick three-stroke turn on beat 2. The turn is heard as a triplet in performance; it is written here as sixteenths on a straight grid.

```pattern
style: baiao
card: Brazilian/Keys/baiao
genre: Brazilian
subgenre: baiao
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-126
register: MIDI 48..84
keysLH[open5] : | R+5 ~ ~ ~ ' R+5 ~ ~ 5+8 |
keysLHVel     : | 8 . . . ' 7 . . 5 |
keysRH[triad] : | 3+5+7 ~ 3+5+7 ~ ' 3+5+7 3+5+7 3+5+7 . |
keysRHVel     : | 7 . 5 . ' 6 6 5 . |
```
Varies verseCell1 in 2 steps: an early chord on the "&" of 1 and a fifth-octave left-hand pickup on the last sixteenth, which pushes into the next bar.

```pattern
style: baiao
card: Brazilian/Keys/baiao
genre: Brazilian
subgenre: baiao
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-126
register: MIDI 48..84
keysLH[open5] : | R+5 ~ ~ ~ ' 5+8 ~ ~ ~ |
keysLHVel     : | 8 . . . ' 6 . . . |
keysRH[triad] : | 3+5+7 ~ ~ ~ ' 5+7+9 5+7+9 5+7+9 . |
keysRHVel     : | 7 . . . ' 6 6 5 . |
```
Holds the chord through beat 1, then turns with a fifth-octave left hand and a three-stroke turn on the upper voicing across beat 2.

## 6. forro

```pattern
style: forro
card: Brazilian/Keys/forro
genre: Brazilian
subgenre: forro
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-142
register: MIDI 48..86
keysLH[open5] : | R+5 ~ . . ' 5+8 ~ . . |
keysLHVel     : | 8 . . . ' 7 . . . |
keysRH[triad] : | 3+5+7 . 3+5+7 . ' 3+5+7 . 3+5+7 . |
keysRHVel     : | 7 . 6 . ' 7 . 6 . |
```
The forró accordion comp: the left hand alternates root and fifth on the two beats, the right hand plays short chords on the beat and the "&" of each beat. The top voice moves in thirds or sixths and the comp is continuous and bright.

```pattern
style: forro
card: Brazilian/Keys/forro
genre: Brazilian
subgenre: forro
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-142
register: MIDI 48..86
keysLH[open5] : | R+5 ~ . . ' 5+8 ~ R+5 . |
keysLHVel     : | 8 . . . ' 7 . 6 . |
keysRH[triad] : | 3+5+7 3+5+7 3+5+7 . ' 3+5+7 . 3+5+7 . |
keysRHVel     : | 7 5 6 . ' 7 . 6 . |
```
Varies verseCell1 in 2 steps: the right hand doubles on the "e" of 1 and the left hand answers the fifth-octave on the "&" of 2, the push into a refrain.

```pattern
style: forro
card: Brazilian/Keys/forro
genre: Brazilian
subgenre: forro
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-142
register: MIDI 48..86
keysLH[open5] : | R+5 ~ . . ' 5+8 ~ ~ ~ |
keysLHVel     : | 8 . . . ' 7 . . . |
keysRH[triad] : | 3+5+7 . 3+5+7 . ' 5+7+9 . 5+7+9 . |
keysRHVel     : | 7 . 6 . ' 7 . 6 . |
```
Holds the offbeat comp through beat 1, then turns with the upper voicing on beat 2.

## 7. mpb

```pattern
style: mpb
card: Brazilian/Keys/mpb
genre: Brazilian
subgenre: mpb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-94
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster] : | 3+5+7+9 ~ ~ ~ ' . . 3+5+7+9 ~ ' ~ ~ . . ' . . 3+5+7+9 . |
keysRHVel     : | 7 . . . ' . . 6 . ' . . . . ' . . 6 . |
```
The MPB piano: left hand root and fifth in half notes, right hand a four-note voicing (3, 5, 7, 9) with the melody on top. The comp is sparse and legato, and each bar gets a voicing that fits its chord rather than a repeated shape.

```pattern
style: mpb
card: Brazilian/Keys/mpb
genre: Brazilian
subgenre: mpb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-94
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster] : | 3+5+7+9 ~ ~ ~ ' . . 3+5+7+9 ~ ' ~ ~ 3+5+7+9 . ' . . 3+5+7+9 . |
keysRHVel     : | 7 . . . ' . . 6 . ' . . 6 . ' . . 6 . |
```
Varies verseCell1 in 2 steps: the left hand moves to the fifth-octave on beat 3 and the right hand adds a chord on the "&" of 3, a small harmonic answer under a long sung note.

```pattern
style: mpb
card: Brazilian/Keys/mpb
genre: Brazilian
subgenre: mpb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-94
register: MIDI 36..90
keysLH[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8 ~ ~ ~ ' ~ ~ ~ ~ |
keysLHVel     : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
keysRH[cluster] : | 3+5+7+9 ~ ~ ~ ' . . 3+5+7+9 . ' 3+5+7+9 . . . ' . 5+7+9 3+5+7+9 . |
keysRHVel     : | 7 . . . ' . . 6 . ' 6 . . . ' . 6 6 . |
```
Holds the voicing through beats 1 and 2, then turns with a chord on beat 3 and a two-chord cadence across beat 4.

## 8. samba-funk

```pattern
style: samba-funk
card: Brazilian/Keys/samba-funk
genre: Brazilian
subgenre: samba-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
register: MIDI 40..88
keysLH[shell] : | R+b7 . . R+b7 ' . . R+b7 . ' . . R+b7 . ' . R+b7 . . |
keysLHVel     : | 7 . . 6 ' . . 6 . ' . . 6 . ' . 5 . . |
keysRH[cluster] : | 3+5+b7+9 . . 3+5+b7+9 ' . . 3+5+b7+9 . ' 3+5+b7+9 . . . ' . 3+5+b7+9 . . |
keysRHVel     : | 7 . . 6 ' . . 6 . ' 6 . . . ' . 6 . . |
```
The samba-funk comp: left hand shell voicings (root and b7) and right hand four-note clusters (3, 5, b7, 9) on the same syncopated accents as the bass. The chords are short, with a Rhodes or Clavinet envelope, and the dead space between them is part of the groove.

```pattern
style: samba-funk
card: Brazilian/Keys/samba-funk
genre: Brazilian
subgenre: samba-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
register: MIDI 40..88
keysLH[shell] : | R+b7 . . R+b7 ' . . R+b7 . ' . . R+b7 . ' . R+b7 . R+b7 |
keysLHVel     : | 7 . . 6 ' . . 6 . ' . . 6 . ' . 5 . 6 |
keysRH[cluster] : | 3+5+b7+9 . . 3+5+b7+9 ' . . 3+5+b7+9 . ' 3+5+b7+9 . . 3+5+b7+9 ' . 3+5+b7+9 . . |
keysRHVel     : | 7 . . 6 ' . . 6 . ' 6 . . 5 ' . 6 . . |
```
Varies verseCell1 in 2 steps: a fourth right-hand stab on the "a" of 3 and a left-hand shell on the last sixteenth, the two pushes that lead into the chorus.

```pattern
style: samba-funk
card: Brazilian/Keys/samba-funk
genre: Brazilian
subgenre: samba-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
register: MIDI 40..88
keysLH[shell] : | R+b7 . . R+b7 ' . . R+b7 . ' 5+8 . R+b7 . ' . R+b7 . . |
keysLHVel     : | 7 . . 6 ' . . 6 . ' 6 . 6 . ' . 5 . . |
keysRH[cluster] : | 3+5+b7+9 . . 3+5+b7+9 ' . . 3+5+b7+9 . ' 3+5+b7+9 . 5+7+9 . ' . 3+5+b7+9 . . |
keysRHVel     : | 7 . . 6 ' . . 6 . ' 6 . 5 . ' . 6 . . |
```
Holds the stab pattern through beats 1 and 2, then turns with a fifth-octave shell and a lighter triad across beats 3 and 4.
