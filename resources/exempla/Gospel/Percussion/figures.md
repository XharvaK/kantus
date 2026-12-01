# Gospel / Percussion: Pattern Figures

Structure-only idiomatic percussion figures for all six Gospel styles. No open dataset covers gospel percussion (see `sources.md`); timing and velocity feel must come from recordings. Lanes use one character per step: `.` rest, 1-3 ghost, 4-6 normal, 7-9 accent, `'` between groups and `|` between bars.

## 1. traditional-gospel

```pattern
style: traditional-gospel
card: Gospel/Percussion/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
tambourine     : | 4.5.'7.5.'4.5.'7.5. |
shaker         : | 3.4.'3.4.'3.4.'3.5. |
congaOpen      : | 6...'....'..5.'.... |
congaSlap      : | ....'..6.'....'..5. |
```
Traditional gospel bed: tambourine 8ths with the accent on 2 and 4, soft shaker doubling, low conga on beat 1 and the 'and' of 3, upper conga slapping the 'and' of 2 and the 'and' of 4.

```pattern
style: traditional-gospel
card: Gospel/Percussion/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
tambourine     : | 4.5.'7.5.'4.5.'7.56 |
shaker         : | 3.4.'3.4.'3.4.'3.5. |
congaOpen      : | 6...'....'..5.'.... |
congaSlap      : | ....'..64'....'..5. |
```
Varies grooveA in 2 steps: the tambourine adds a 16th pickup on the 'a' of 4 and the upper conga ghosts the 'a' of 2, so the bar leans into the next line.

```pattern
style: traditional-gospel
card: Gospel/Percussion/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-84
tambourine     : | 4.5.'7.5.'4.5.'5678 | . |
shaker         : | 3.4.'3.4.'3.4.'3456 | . |
congaOpen      : | 6...'....'5...'5678 | 9 |
congaSlap      : | ....'..6.'....'.... | . |
```
Holds the bed to beat 3, then rolls tambourine 16ths through beat 4 over a low-to-high conga run and lands on the low conga.

```pattern
style: traditional-gospel
card: Gospel/Percussion/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
progression: | Eb | Cm7 | Fm7 | Bb7 | Eb | Ab | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
tambourine     : | 4.5.'7.5.'4.5.'7.5. | 4.5.'7.5.'4.5.'7.5. | 4.6.'7.5.'4.6.'7.5. | 4.5.'7.5.'4.5.'7.65 | 4.5.'7.5.'4.5.'7.5. | 4.5.'7.5.'4.5.'7.5. | 4.5.'7.5.'4.6.'7.5. | 4.5.'7.5.'4567'7889 |
shaker         : | 3.4.'3.4.'3.4.'3.5. | 3.4.'3.4.'3.4.'3.5. | 3.4.'3.4.'3.4.'3.5. | 3.4.'3.4.'3.4.'3.5. | 3.4.'3.4.'3.4.'3.5. | 3.4.'3.4.'3.4.'3.5. | 3.4.'3.4.'3.4.'3.6. | 3.4.'3.4.'3.4.'3456 |
congaOpen      : | 6...'....'..5.'.... | 6...'....'..5.'.... | 6...'....'..5.'.... | 6...'....'..5.'...6 | 6...'....'..5.'.... | 6...'....'..5.'.... | 6...'....'..5.'.... | 6...'....'..5.'.... |
congaSlap      : | ....'..6.'....'..5. | ....'..6.'....'..5. | ....'..6.'....'..5. | ....'..6.'....'..5. | ....'..6.'....'..5. | ....'..6.'....'..5. | ....'..6.'....'..5. | ....'..6.'....'..5. |
```
Verse8 over | Eb | Cm7 | Fm7 | Bb7 | Eb | Ab | Eb | Bb7 |. Bars 1, 2, 5 and 6 are the same bed. Bar 3 lifts the tambourine's 'and' of 1 and 'and' of 3 from 5 to 6 (2 steps). Bar 4 fills only its last beat: tambourine on the 'and' and 'a' of 4 and the low conga on the 'a' (2 steps). Bar 7 moves the 'and' of 3 tambourine and the 'and' of 4 shaker up one level (2 steps). Bar 8 turns beats 3 and 4 into a tambourine roll with shaker 16ths under it, so the choir enters over a full bar of motion.

```pattern
style: traditional-gospel
card: Gospel/Percussion/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-88
progression: | Ab | Bb | Eb | Cm7 | Fm7 | Bb7 | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
tambourine     : | 6.7.'8.7.'6.7.'8.7. | 6.7.'8.7.'6.7.'8.7. | 6.7.'8.7.'6.8.'8.7. | 6.7.'8.7.'6.7.'8.76 | 6.7.'8.7.'6.7.'8.7. | 6.7.'8.7.'6.7.'8.7. | 6.7.'8.7.'7.7.'8.7. | 6.7.'8.7.'6789'7898 |
shaker         : | 4545'4545'4545'4645 | 4545'4545'4545'4645 | 4545'4545'4545'4645 | 4545'4545'4545'4645 | 4545'4545'4545'4645 | 4545'4545'4545'4645 | 4545'4545'4547'4645 | 4545'4545'4545'4645 |
congaOpen      : | 7...'....'..6.'.... | 7...'....'..6.'.... | 7...'....'..6.'.... | 7...'....'..6.'...7 | 7...'....'..6.'.... | 7...'....'..6.'.... | 7...'....'..6.'.... | 7...'....'..6.'5678 |
congaSlap      : | ....'..7.'....'..6. | ....'..7.'....'..6. | ....'..74'....'..6. | ....'..7.'....'..6. | ....'..7.'....'..6. | ....'..7.'....'..6. | ....'..7.'....'..6. | ....'..7.'....'..6. |
```
Chorus8 over | Ab | Bb | Eb | Cm7 | Fm7 | Bb7 | Eb | Bb7 |. The tambourine and shaker sit 1 to 2 levels higher than the verse and the congas move to the front of each beat, so the whole stack lifts. Bars 1, 2, 5 and 6 are identical. Bar 3 opens the 'and' of 3 tambourine and adds a conga slap on the 'a' of 2 (2 steps). Bar 4 answers on the 'a' of 4 with tambourine and low conga (1 step, in the last group). Bar 7 brightens the tambourine on beat 3 and the shaker on the 'a' of 3 (2 steps). Bar 8 rolls tambourine through beats 3 and 4 over a conga open run and hands the choir a full bar of 16th motion.

## 2. quartet

```pattern
style: quartet
card: Gospel/Percussion/quartet
genre: Gospel
subgenre: quartet
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
tambourine     : | ....'7...'....'7... |
shaker         : | 3.4.'3.4.'3.4.'3.4. |
congaOpen      : | 6...'....'5...'.... |
```
Quartet bed: tambourine marks 2 and 4 only, shaker keeps even 8ths, and one conga taps beats 1 and 3; the backbeat is the whole part and the voices keep the rest.

```pattern
style: quartet
card: Gospel/Percussion/quartet
genre: Gospel
subgenre: quartet
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
tambourine     : | ....'7...'....'7..6 |
shaker         : | 3.4.'3.4.'3.4.'3.4. |
congaOpen      : | 6...'....'5..4'.... |
```
Varies grooveA in 2 steps: a tambourine pickup on the 'a' of 4 and a light conga ghost on the 'a' of 3 answer the guitar chop without crowding the quartet.

```pattern
style: quartet
card: Gospel/Percussion/quartet
genre: Gospel
subgenre: quartet
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-112
tambourine     : | ....'7...'....'5678 | . |
shaker         : | 3.4.'3.4.'3.4.'3456 | . |
congaOpen      : | 6...'....'5...'5678 | 9 |
```
Keeps the backbeat through beat 3, then rolls tambourine and shaker through beat 4 and lands the conga on the next downbeat with the group's final hit.

## 3. contemporary-gospel

```pattern
style: contemporary-gospel
card: Gospel/Percussion/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
tambourine     : | 4.5.'6.5.'4.5.'6.7. |
shaker         : | 3434'3434'3434'3434 |
congaOpen      : | 6..4'....'..5.'.... |
congaSlap      : | ....'..6.'....'..5. |
```
Contemporary stack: tambourine 16ths accenting 2 and 4, even shaker underneath, low conga on 1 with a ghost on the 'a' of 1, open on the 'and' of 3, and a slap on the 'and' of 2 and 4.

```pattern
style: contemporary-gospel
card: Gospel/Percussion/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
tambourine     : | 4.5.'6.5.'4.5.'6.76 |
shaker         : | 3434'3434'3434'3434 |
congaOpen      : | 6..4'....'..5.'.... |
congaSlap      : | ....'..64'....'..5. |
```
Varies grooveA in 2 steps: a tambourine pickup on the 'a' of 4 and a conga ghost on the 'a' of 2, the two places a gospel percussionist answers a vocal line.

```pattern
style: contemporary-gospel
card: Gospel/Percussion/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
tambourine     : | 4.5.'6.5.'4.5.'5678 | . |
shaker         : | 3434'3434'3434'3456 | . |
congaOpen      : | 6..4'....'..5.'5678 | 9 |
congaSlap      : | ....'..6.'....'.... | . |
```
Holds the 16th stack to beat 3, then runs tambourine, shaker and congas through beat 4 and lands on the low conga one 16th before the next section.

## 4. praise-break

```pattern
style: praise-break
card: Gospel/Percussion/praise-break
genre: Gospel
subgenre: praise-break
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-156
tambourine     : | 6.7.'8.7.'6.7.'8.8. |
cowbell        : | 7.6.'7.6.'7.6.'7.8. |
congaOpen      : | 7...'....'..6.'.... |
congaSlap      : | ....'..7.'....'..8. |
shaker         : | 4545'4545'4545'4545 |
```
Shout bed: cowbell on every beat with the 'and' softer, tambourine 16ths accenting the backbeat, low conga on 1 and the 'and' of 3, high conga slapping the 'and' of 2 and the 'a' of 4, shaker 16ths underneath.

```pattern
style: praise-break
card: Gospel/Percussion/praise-break
genre: Gospel
subgenre: praise-break
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-156
tambourine     : | 6.7.'8.7.'6.7.'8.86 |
cowbell        : | 7.6.'7.6.'7.66'7.8. |
congaOpen      : | 7...'....'..6.'.... |
congaSlap      : | ....'..74'....'..8. |
shaker         : | 4545'4545'4545'4545 |
```
Varies grooveA in 3 steps: the cowbell adds a ghost on the 'a' of 3, the tambourine a pickup on the 'a' of 4, and the conga a ghost on the 'a' of 2, so the shout pushes harder without new instruments.

```pattern
style: praise-break
card: Gospel/Percussion/praise-break
genre: Gospel
subgenre: praise-break
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-156
tambourine     : | 6.7.'8.7.'6.7.'6789 | . |
cowbell        : | 7.6.'7.6.'7.6.'7898 | . |
congaOpen      : | 7...'....'..6.'6789 | 9 |
congaSlap      : | ....'..7.'....'.... | . |
shaker         : | 4545'4545'4545'4567 | . |
```
Keeps the shout locked to beat 3, then every lane runs 16ths through beat 4 into a conga landing, the cue for the band's next stop or key lift.

## 5. gospel-shuffle

```pattern
style: gospel-shuffle
card: Gospel/Percussion/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: grooveA
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
tambourine     : | 4.5'4.5'4.5'4.6 |
shaker         : | 345'345'345'345 |
congaOpen      : | 6..'...'5..'... |
congaSlap      : | ...'..6'...'..5 |
```
12/8 bed: tambourine on the beat and the third triplet of each beat, shaker on every triplet at a low level, low conga on beats 1 and 3, high conga on the third triplet of 2 and 4.

```pattern
style: gospel-shuffle
card: Gospel/Percussion/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: grooveB
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
tambourine     : | 4.5'4.5'4.5'4.7 |
shaker         : | 345'345'345'345 |
congaOpen      : | 6..'...'5..'... |
congaSlap      : | ...'..4'...'..5 |
```
Varies grooveA in 2 steps: the tambourine opens the last triplet of beat 4 into a pickup and the upper conga ghosts the third triplet of beat 2, the two places the shuffle breathes.

```pattern
style: gospel-shuffle
card: Gospel/Percussion/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: fill1Bar
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 84-112
tambourine     : | 4.5'4.5'4.5'678 | . |
shaker         : | 345'345'345'456 | . |
congaOpen      : | 6..'...'5..'5.7 | 9 |
congaSlap      : | ...'..6'...'... | . |
```
Keeps the triplet bed to beat 3, then rolls tambourine and shaker through the last triplet group and lands the conga on beat 1 of the next bar.

## 6. worship

```pattern
style: worship
card: Gospel/Percussion/worship
genre: Gospel
subgenre: worship
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-72
shaker         : | 2.3.'2.3.'2.3.'2.4. |
tambourine     : | 3...'4...'3...'4... |
congaOpen      : | 5...'....'....'.... |
```
Worship bed: shaker 8ths at a low level, a soft tambourine on each beat with beat 3 lifted, and one low conga on beat 1; nothing runs in 16ths and the layer is felt more than heard.

```pattern
style: worship
card: Gospel/Percussion/worship
genre: Gospel
subgenre: worship
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-72
shaker         : | 2.3.'2.3.'2.3.'2.43 |
tambourine     : | 3...'4...'3..4'4... |
congaOpen      : | 5...'....'....'.... |
```
Varies grooveA in 2 steps: a shaker 16th on the 'a' of 4 and a soft tambourine colour on the 'a' of 3, the only movement before the bridge.

```pattern
style: worship
card: Gospel/Percussion/worship
genre: Gospel
subgenre: worship
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-72
shaker         : | 2.3.'2.3.'2.3.'2345 | . |
tambourine     : | 3...'4...'3...'4..5 | . |
congaOpen      : | 5...'....'....'.... | 9 |
```
A gentle fill: the shaker swells to 16ths in the last beat, the tambourine adds one accent, and the conga lands softly; no roll and no crash, so the congregation keeps singing.
