# World-Europe / Guitar: Pattern Figures

Structure-only idiomatic guitar figures for the six World-Europe styles. Pitched lanes use one token per step, with ' between groups and | between bars; every attack carries a velocity token and every held note is written as ~. Voicings are chord-relative, so `R+3+5` is a triad and `R+3` or `3+b7` is a shell. The six styles need six different right hands: rasgueo on the twelve-count in bulerias, a 16th-note rumba strum, a musette pompe on beats 2 and 3, a klezmer tsum on 2 and 4, a slow fado batida, and a 6/8 strum in the tarantella. No dataset measures these idioms (see `sources.md`).

## 1. flamenco-buleria

```pattern
style: flamenco-buleria
card: World-Europe/Guitar/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: verseCell1
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
register: MIDI 52..76
guitar[triad] : | R+3+5 ~ . ' R+3+5 ~ . ' R+3+5 . R+3+5 ' ~ R+3+5 ~ | R+3+5 ~ . ' R+3+5 ~ . ' R+3+5 . R+3+5 ' ~ R+3+5 ~ |
guitarVel     : | 8 . . ' 7 . . ' 8 . 7 ' . 9 . | 8 . . ' 7 . . ' 8 . 7 ' . 9 . |
```
The bulerias compas in one cell: a rasgueo on counts 12, 3, 6, 8 and 10 (steps 1, 4, 7, 9 and 11), each chord left ringing for two eighths, with the thumb taking the low strings on counts 12, 3 and 6 and the fingers on 8 and 10. The fretting hand holds the full triad through the cycle; the right hand damps with the palm between strokes.

```pattern
style: flamenco-buleria
card: World-Europe/Guitar/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: verseCell2
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
register: MIDI 52..76
guitar[triad] : | R+3+5 ~ . ' R+3+5 ~ . ' R+3+5 . R+3+5 ' R+3+5 R+3+5 R+3+5 | R+3+5 ~ . ' R+3+5 ~ . ' R+3+5 . R+3+5 ' ~ R+3+5 ~ |
guitarVel     : | 8 . . ' 7 . . ' 8 . 7 ' 6 9 5 | 8 . . ' 7 . . ' 8 . 7 ' . 9 . |
```
Varies verseCell1 in 2 steps, both in the last group of the first bar: counts 9 and 11 (steps 10 and 12) are strummed instead of held, turning the end of the first cycle into a three-stroke remate.

```pattern
style: flamenco-buleria
card: World-Europe/Guitar/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: turnaround
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
register: MIDI 52..76
guitar[triad] : | R+3+5 ~ . ' R+3+5 ~ . ' R+3+5 . R+3+5 ' R+3+5 R+3+5 ~ |
guitarVel     : | 8 . . ' 7 . . ' 8 . 7 ' 9 6 . |
```
The first two dotted-quarter beats are the normal compas; the last two become the turn: a strum on count 6, the count-8 and count-10 accents, then a two-stroke push on count 9 and count 10 that lands the next cycle on the thumb.

```pattern
style: flamenco-buleria
card: World-Europe/Guitar/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: verse8
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
progression: | Am | G | F | E | Am | G | F | E |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..76
guitar[triad] : | R+3+5 ~ . ' R+3+5 ~ . ' R+3+5 . R+3+5 ' ~ R+3+5 ~ | R+3+5 ~ . ' R+3+5 ~ . ' R+3+5 . R+3+5 ' ~ R+3+5 ~ | R+3+5 ~ . ' R+3+5 ~ . ' R+3+5 R+3+5 R+3+5 ' ~ R+3+5 ~ | R+3+5 ~ . ' R+3+5 ~ . ' R+3+5 . R+3+5 ' R+3+5 R+3+5 R+3+5 | R+3+5 ~ . ' R+3+5 ~ . ' R+3+5 . R+3+5 ' ~ R+3+5 ~ | R+3+5 ~ . ' R+3+5 ~ . ' R+3+5 . R+3+5 ' ~ R+3+5 ~ | R+3+5 R+3+5 . ' R+3+5 ~ R+3+5 ' R+3+5 . R+3+5 ' ~ R+3+5 ~ | R+3+5 ~ . ' . . . ' R+3+5 R+3+5 R+3+5 ' R+3+5 R+3+5 R+3+5 |
guitarVel     : | 8 . . ' 7 . . ' 8 . 7 ' . 9 . | 8 . . ' 7 . . ' 8 . 7 ' . 9 . | 8 . . ' 7 . . ' 8 7 7 ' . 9 . | 8 . . ' 7 . . ' 8 . 7 ' 9 8 7 | 8 . . ' 7 . . ' 8 . 7 ' . 9 . | 8 . . ' 7 . . ' 8 . 7 ' . 9 . | 8 4 . ' 7 . 4 ' 8 . 7 ' . 9 . | 8 . . ' . . . ' 8 8 7 ' 9 8 7 |
```
The compas over the Andalusian cadence. Bars 1, 2, 5 and 6 hold it unchanged. Bar 3 strums count 8 as well as counts 6 and 10 (one added stroke on step 8). Bar 4 turns the last group into a three-stroke remate on counts 9, 10 and 11. Bar 7 adds a thumb stroke on count 1 (step 2) and a finger stroke on count 5 (step 6). Bar 8 drops counts 3, 4 and 5 and runs six strums through counts 6 to 11 into the estribillo.

```pattern
style: flamenco-buleria
card: World-Europe/Guitar/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: chorus8
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
progression: | F | G | Am | E7 | F | G | Am | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..76
guitar[triad] : | R+3+5 ~ R+3+5 ' R+3+5 ~ R+3+5 ' R+3+5 . R+3+5 ' ~ R+3+5 ~ | R+3+5 ~ R+3+5 ' R+3+5 ~ R+3+5 ' R+3+5 . R+3+5 ' ~ R+3+5 ~ | R+3+5 ~ R+3+5 ' R+3+5 ~ R+3+5 ' R+3+5 R+3+5 R+3+5 ' ~ R+3+5 ~ | R+3+5 ~ R+3+5 ' R+3+5 ~ R+3+5 ' R+3+5 . R+3+5 ' R+3+5 R+3+5 R+3+5 | R+3+5 ~ R+3+5 ' R+3+5 ~ R+3+5 ' R+3+5 . R+3+5 ' ~ R+3+5 ~ | R+3+5 ~ R+3+5 ' R+3+5 ~ R+3+5 ' R+3+5 . R+3+5 ' ~ R+3+5 ~ | R+3+5 R+3+5 R+3+5 ' R+3+5 ~ . ' R+3+5 . R+3+5 ' ~ R+3+5 ~ | R+3+5 ~ R+3+5 ' . . . ' R+3+5 R+3+5 R+3+5 ' R+3+5 R+3+5 R+3+5 |
guitarVel     : | 9 . 5 ' 8 . 5 ' 8 . 8 ' . 8 . | 9 . 5 ' 8 . 5 ' 8 . 8 ' . 8 . | 9 . 5 ' 8 . 5 ' 8 5 8 ' . 8 . | 9 . 5 ' 8 . 5 ' 8 . 8 ' 9 8 7 | 9 . 5 ' 8 . 5 ' 8 . 8 ' . 8 . | 9 . 5 ' 8 . 5 ' 8 . 8 ' . 8 . | 9 5 8 ' 8 . . ' 8 . 8 ' . 8 . | 9 . 5 ' . . . ' 8 8 7 ' 9 8 7 |
```
The estribillo rasgueo is denser: the five compas accents stay, two extra strums fall on counts 2 and 5 (steps 3 and 6), every stroke is harder, and the chord is damped shorter. Bars 1, 2, 5 and 6 hold it. Bar 3 adds a strum on step 8. Bar 4 ends with a three-stroke remate. Bar 7 puts a strum on step 2 and drops the stroke on step 6. Bar 8 drops counts 3, 4 and 5 and runs six strums through the last two groups.

## 2. flamenco-rumba

```pattern
style: flamenco-rumba
card: World-Europe/Guitar/flamenco-rumba
genre: World-Europe
subgenre: flamenco-rumba
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-118
register: MIDI 52..76
guitar[triad] : | R+3+5 . R+3+5 . ' . . R+3+5 R+3+5 ' R+3+5 . R+3+5 . ' . . R+3+5 R+3+5 | R+3+5 . R+3+5 . ' . . R+3+5 R+3+5 ' R+3+5 . R+3+5 . ' . . R+3+5 R+3+5 |
guitarVel     : | 8 . 5 . ' . . 6 4 ' 8 . 5 . ' . . 6 4 | 8 . 5 . ' . . 6 4 ' 8 . 5 . ' . . 6 4 |
```
The rumba strum in two bars: downstrokes on beat 1 and the 'and' of 1 (steps 1 and 3), the pair on the 'and' of 2 and the 'a' of 2 (steps 7 and 8) that leads into beat 3, beat 3 and its 'and' (steps 9 and 11), and the closing pair on the 'and' of 4 and the 'a' of 4 (steps 15 and 16). The right hand keeps moving through the rests; the fretting hand holds one triad and the left-hand fingers add the top note on the accents.

```pattern
style: flamenco-rumba
card: World-Europe/Guitar/flamenco-rumba
genre: World-Europe
subgenre: flamenco-rumba
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-118
register: MIDI 52..76
guitar[triad] : | R+3+5 . R+3+5 . ' R+3+5 . R+3+5 R+3+5 ' R+3+5 . R+3+5 . ' R+3+5 . R+3+5 R+3+5 | R+3+5 . R+3+5 . ' . . R+3+5 R+3+5 ' R+3+5 . R+3+5 . ' . . R+3+5 R+3+5 |
guitarVel     : | 8 . 5 . ' 6 . 6 4 ' 8 . 5 . ' 6 . 6 4 | 8 . 5 . ' . . 6 4 ' 8 . 5 . ' . . 6 4 |
```
Varies verseCell1 in 2 steps, both in the first bar: downstrokes on beat 2 and beat 4 (steps 5 and 13), the heavier four-to-the-bar strum that leads into the estribillo.

```pattern
style: flamenco-rumba
card: World-Europe/Guitar/flamenco-rumba
genre: World-Europe
subgenre: flamenco-rumba
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-118
register: MIDI 52..76
guitar[triad] : | R+3+5 . R+3+5 . ' . . R+3+5 R+3+5 ' R+3+5 . R+3+5 . ' . R+3+5 R+3+5 R+3+5 |
guitarVel     : | 8 . 5 . ' . . 6 4 ' 8 . 5 . ' . 7 6 8 |
```
The first two beats keep the rumba strum; the last two turn it into a closing run, keeping beat 3 and its 'and' (steps 9 and 11) then adding three strokes on the 'a' of 3, the 'and' of 4 and the 'a' of 4 (steps 14, 15 and 16), so the next section starts from a hard accent.

## 3. musette-waltz

```pattern
style: musette-waltz
card: World-Europe/Guitar/musette-waltz
genre: World-Europe
subgenre: musette-waltz
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 168-204
register: MIDI 52..76
guitar[shell] : | . . . . ' R+3+6 . . . ' R+3+6 . . . | . . . . ' R+3+6 . . . ' R+3+6 . 3+5+6 . |
guitarVel     : | . . . . ' 8 . . . ' 8 . . . | . . . . ' 8 . . . ' 8 . 7 . |
```
The musette pompe, played on the banjo chair or on a guitar with a hard pick: beat 1 is left to the accordion's bass button, beats 2 and 3 take a light sixth-chord chop (steps 5 and 9), and the second bar adds a push on the 'and' of 3 (step 11). The chord rings for a beat and is damped before the next chop.

```pattern
style: musette-waltz
card: World-Europe/Guitar/musette-waltz
genre: World-Europe
subgenre: musette-waltz
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 168-204
register: MIDI 52..76
guitar[shell] : | . . . 3+5+6 ' R+3+6 . . . ' R+3+6 . . . | . . . . ' R+3+6 . . . ' R+3+6 . 3+5+6 . |
guitarVel     : | . . . 5 ' 8 . . . ' 8 . . . | . . . . ' 8 . . . ' 8 . 7 . |
```
Varies verseCell1 in 1 step: a pickup chord on the last 16th of beat 1 (step 4) leads into the first chop, which is how the pompe is pushed when the tune moves to the next chord.

```pattern
style: musette-waltz
card: World-Europe/Guitar/musette-waltz
genre: World-Europe
subgenre: musette-waltz
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 168-204
register: MIDI 52..76
guitar[shell] : | . . . . ' R+3+6 . . . ' 3+b7 . 3+b7 . |
guitarVel     : | . . . . ' 7 . . . ' 6 . 8 . |
```
The first beat stays with the accordion; the last two beats turn the pompe into a dominant push, two shell chords on beats 3 and the 'and' of 3 with the flat seventh on top, so the next strain starts on the tonic.

## 4. klezmer-freylekhs

```pattern
style: klezmer-freylekhs
card: World-Europe/Guitar/klezmer-freylekhs
genre: World-Europe
subgenre: klezmer-freylekhs
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 52..76
guitar[shell] : | R+3 . . . ' 3+b7 . . . ' R+3 . . . ' 3+b7 . . . | R+3 . . . ' 3+b7 . . . ' R+3 . . . ' 3+b7 . . . |
guitarVel     : | 6 . . . ' 8 . . . ' 6 . . . ' 8 . . . | 6 . . . ' 8 . . . ' 6 . . . ' 8 . . . |
```
The klezmer two-feel on the banjo or guitar: a short root-and-third shell on beats 1 and 3 and the 'tsum' on beats 2 and 4, with the flat seventh in the offbeat chord. Nothing is strummed across the bar; every chord is damped before the next one, so the clarinet keeps the middle register to itself.

```pattern
style: klezmer-freylekhs
card: World-Europe/Guitar/klezmer-freylekhs
genre: World-Europe
subgenre: klezmer-freylekhs
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 52..76
guitar[shell] : | R+3 . 3+b7 . ' 3+b7 . . . ' R+3 . 3+b7 . ' 3+b7 . . . | R+3 . . . ' 3+b7 . . . ' R+3 . . . ' 3+b7 . . . |
guitarVel     : | 6 . 5 . ' 8 . . . ' 6 . 5 . ' 8 . . . | 6 . . . ' 8 . . . ' 6 . . . ' 8 . . . |
```
Varies verseCell1 in 2 steps: two offbeat pushes on the 'and' of 1 and the 'and' of 3 (steps 3 and 11), the little catch that makes the freylekhs dance rather than march.

```pattern
style: klezmer-freylekhs
card: World-Europe/Guitar/klezmer-freylekhs
genre: World-Europe
subgenre: klezmer-freylekhs
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 52..76
guitar[shell] : | R+3 . . . ' 3+b7 . . . ' R+3 . 3+b7 . ' 3+b7 . 3+b7 . |
guitarVel     : | 6 . . . ' 8 . . . ' 6 . 7 . ' 8 . 8 . |
```
The first half is the plain two-feel; the last two beats answer on the 'and' of 3, beat 4 and the 'and' of 4 (steps 11, 13 and 15), a doubled offbeat that pushes the next strain.

## 5. fado

```pattern
style: fado
card: World-Europe/Guitar/fado
genre: World-Europe
subgenre: fado
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-84
register: MIDI 48..72
guitar[shell] : | R+3 . . . ' R+3+5 . . . ' R+3 . . . ' R+3+5 . . 3+5 | R+3 . . . ' R+3+5 . . . ' R+3 . . . ' R+3+5 . . 3+5 |
guitarVel     : | 5 . . . ' 6 . . . ' 5 . . . ' 6 . . 4 | 5 . . . ' 6 . . . ' 5 . . . ' 6 . . 4 |
```
The fado batida on the viola (the classical guitar of the trio): a low root-and-third shell on beats 1 and 3, a fuller chord on beats 2 and 4, and a light two-note pickup on the last 16th of the bar. The thumb plays the bass notes and the fingers the chords; everything is left ringing, because fado is slow and the guitar must not chop under the voice.

```pattern
style: fado
card: World-Europe/Guitar/fado
genre: World-Europe
subgenre: fado
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-84
register: MIDI 48..72
guitar[shell] : | R+3 . . . ' R+3+5 . . . ' R+3 . 3+5 . ' R+3+5 . . . | R+3 . . . ' R+3+5 . . . ' R+3 . . . ' R+3+5 . . 3+5 |
guitarVel     : | 5 . . . ' 6 . . . ' 5 . 4 . ' 6 . . . | 5 . . . ' 6 . . . ' 5 . . . ' 6 . . 4 |
```
Varies verseCell1 in 2 steps, both in the first bar: the chord on the 'and' of 3 (step 11) leads into the next line and the last-16th pickup is dropped, the two ways a fado guitarist marks the end of a sung phrase.

```pattern
style: fado
card: World-Europe/Guitar/fado
genre: World-Europe
subgenre: fado
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-84
register: MIDI 48..72
guitar[shell] : | R+3 . . . ' R+3+5 . . . ' R+3 . 3+5 . ' 3+5 . R+3+5 . |
guitarVel     : | 5 . . . ' 6 . . . ' 5 . 4 . ' 4 . 6 . |
```
The first two beats are the plain batida; the last two become the cadence, with a two-note chord on the 'and' of 3 (step 11) and on beat 4 (step 13), and the final tonic on the 'and' of 4 left to ring under the guitarra.

## 6. tarantella

```pattern
style: tarantella
card: World-Europe/Guitar/tarantella
genre: World-Europe
subgenre: tarantella
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 152-184
register: MIDI 52..76
guitar[triad] : | R+3+5 . . ' . R+3+5 . ' R+3+5 . . ' . R+3+5 . | R+3+5 . . ' . R+3+5 . ' R+3+5 . . ' . R+3+5 . |
guitarVel     : | 8 . . ' . 6 . ' 8 . . ' . 6 . | 8 . . ' . 6 . ' 8 . . ' . 6 . |
```
The tarantella strum in 6/8: a chord on each dotted-quarter beat (steps 1 and 7) and a lighter chord on the third eighth of each group (steps 5 and 11), which is where the tambourine and the dance step also land. The right hand stays on the same triad and lets each chord ring for two eighths.

```pattern
style: tarantella
card: World-Europe/Guitar/tarantella
genre: World-Europe
subgenre: tarantella
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 152-184
register: MIDI 52..76
guitar[triad] : | R+3+5 . R+3+5 ' . R+3+5 . ' R+3+5 . R+3+5 ' . R+3+5 . | R+3+5 . . ' . R+3+5 . ' R+3+5 . . ' . R+3+5 . |
guitarVel     : | 8 . 5 ' . 6 . ' 8 . 5 ' . 6 . | 8 . . ' . 6 . ' 8 . . ' . 6 . |
```
Varies verseCell1 in 2 steps, both in the first bar: the chord on the second eighth of each group (steps 3 and 9) is added, doubling the tambourine's answer when the B strain starts.

```pattern
style: tarantella
card: World-Europe/Guitar/tarantella
genre: World-Europe
subgenre: tarantella
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 152-184
register: MIDI 52..76
guitar[triad] : | R+3+5 . . ' . R+3+5 . ' R+3+5 R+3+5 . ' R+3+5 R+3+5 . |
guitarVel     : | 8 . . ' . 6 . ' 8 7 . ' 9 8 . |
```
The first group is the plain strum; the second group turns into a four-stroke closing run on steps 7, 8, 10 and 11, played into the coda where the dance accelerates.
