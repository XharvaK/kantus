# World-Europe / Lead: Pattern Figures

Structure-only single-line figures for the six World-Europe styles. Every block has one `lead` lane, one `leadVel` lane and `degrees: key`, so each token is measured from the key tonic; attacks are single degrees, held notes use ~, and the rests are as written. The lead is a different instrument in each tradition: the falseta line in bulerias (A por medio), the copla melody in rumba (D minor), the accordion in the musette waltz (G major), the clarinet in the freylekhs (D freygish), the guitarra portuguesa in fado (D minor) and the organetto or violin in the tarantella (D minor). No dataset measures any of these melodic idioms (see `sources.md`).

## 1. flamenco-buleria

```pattern
style: flamenco-buleria
card: World-Europe/Lead/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: verseCell1
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
register: MIDI 55..84
degrees: key
lead    : | . . 5 ' ~ ~ . ' R ~ b3 ' ~ 4 . | b3 ~ . ' 2 ~ . ' R ~ . ' b7 ~ . |
leadVel : | . . 6 ' . . . ' 8 . 7 ' . 5 . | 6 . . ' 5 . . ' 7 . . ' 6 . . |
```
The falseta in A por medio: it enters on count 2 (step 3) with the fifth, holds across count 3, lands on the tonic on count 6 and touches the flat third on count 8 before falling to the fourth. The second bar descends b3-2-R and ends on the flat seventh, leaving the cycle open for the cante. Degrees are from A.

```pattern
style: flamenco-buleria
card: World-Europe/Lead/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: verseCell2
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
register: MIDI 55..84
degrees: key
lead    : | . . 5 ' ~ ~ . ' R ~ 4 ' ~ 5 . | b3 ~ . ' 2 ~ . ' R ~ . ' b7 ~ . |
leadVel : | . . 6 ' . . . ' 8 . 6 ' . 6 . | 6 . . ' 5 . . ' 7 . . ' 6 . . |
```
Varies verseCell1 in 2 steps, both in the first bar: the peak on count 8 is the fourth instead of the flat third, and the phrase ends on the fifth, so the line opens upward rather than closing down.

```pattern
style: flamenco-buleria
card: World-Europe/Lead/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: turnaround
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
register: MIDI 55..84
degrees: key
lead    : | . . 4 ' ~ ~ . ' b3 2 R ' ~ . . |
leadVel : | . . 6 ' . . . ' 8 6 5 ' . . . |
```
The first two dotted-quarter beats hold the fourth; the last two are the turn, a three-note descent b3-2-R that lands on count 8 and is held through the next cycle, the phrase a singer or guitarist uses to close a letra.

```pattern
style: flamenco-buleria
card: World-Europe/Lead/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: verse8
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
progression: | Am | G | F | E | Am | G | F | E |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
degrees: key
lead    : | . . 5 ' ~ ~ . ' R ~ b3 ' ~ 4 . | . . 5 ' ~ ~ . ' R ~ b3 ' ~ 4 . | . . 5 ' ~ ~ . ' R 4 b3 ' ~ 4 . | . . 5 ' ~ ~ . ' R ~ b3 ' ~ 4 5 | . . 5 ' ~ ~ . ' R ~ b3 ' ~ 4 . | . . 5 ' ~ ~ . ' R ~ b3 ' ~ 4 . | . . 5 ' ~ 2 . ' R ~ b3 ' ~ 5 . | . . 5 ' ~ ~ . ' R b3 2 ' R ~ . |
leadVel : | . . 6 ' . . . ' 8 . 7 ' . 5 . | . . 6 ' . . . ' 8 . 7 ' . 5 . | . . 6 ' . . . ' 8 6 7 ' . 5 . | . . 6 ' . . . ' 8 . 7 ' . 5 4 | . . 6 ' . . . ' 8 . 7 ' . 5 . | . . 6 ' . . . ' 8 . 7 ' . 5 . | . . 6 ' . 5 . ' 8 . 7 ' . 6 . | . . 6 ' . . . ' 8 6 5 ' 7 . . |
```
Bars 1, 2, 5 and 6 state the falseta unchanged. Bar 3 touches the fourth on count 7 (step 8) before the flat third. Bar 4 adds a fifth on the last eighth (step 12) as a small lift. Bar 7 answers the fifth with a second on count 4 (step 5) and ends on the fifth instead of the flat seventh. Bar 8 runs R-b3-2 across counts 6, 7 and 8 and lands on the tonic on count 9, held, so the cante can enter.

```pattern
style: flamenco-buleria
card: World-Europe/Lead/flamenco-buleria
genre: World-Europe
subgenre: flamenco-buleria
part: chorus8
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 96-132
progression: | F | G | Am | E7 | F | G | Am | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
degrees: key
lead    : | . . 8 ' ~ 8 . ' R ~ b3 ' ~ 4 5 | . . 8 ' ~ 8 . ' R ~ b3 ' ~ 4 5 | . . 8 ' ~ 8 5 ' R ~ b3 ' ~ 4 5 | . . 8 ' ~ 8 . ' R ~ b3 ' ~ b3 4 | . . 8 ' ~ 8 . ' R ~ b3 ' ~ 4 5 | . . 8 ' ~ 8 . ' R ~ b3 ' ~ 4 5 | . . 8 ' ~ 8 8 ' R ~ b3 ' ~ 4 5 | . . 8 ' ~ 8 . ' R b3 2 ' R ~ . |
leadVel : | . . 7 ' . 6 . ' 8 . 7 ' . 6 6 | . . 7 ' . 6 . ' 8 . 7 ' . 6 6 | . . 7 ' . 6 5 ' 8 . 7 ' . 6 6 | . . 7 ' . 6 . ' 8 . 7 ' . 5 6 | . . 7 ' . 6 . ' 8 . 7 ' . 6 6 | . . 7 ' . 6 . ' 8 . 7 ' . 6 6 | . . 7 ' . 6 5 ' 8 . 7 ' . 6 6 | . . 7 ' . 6 . ' 8 6 5 ' 7 . . |
```
The estribillo falseta sits an octave above the verse and answers the coro: an octave 8 on count 2, the same octave answered on count 4, the tonic on count 6 and the flat third on count 8, closing on the fourth and fifth. Bars 1, 2, 5 and 6 hold it. Bar 3 adds the fifth on step 6. Bar 4 closes on the flat third and fourth (steps 11 and 12). Bar 7 answers its own fifth on step 6. Bar 8 runs R-b3-2 across counts 6, 7 and 8 and holds the tonic on count 9.

## 2. flamenco-rumba

```pattern
style: flamenco-rumba
card: World-Europe/Lead/flamenco-rumba
genre: World-Europe
subgenre: flamenco-rumba
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-118
register: MIDI 55..84
degrees: key
lead    : | . . 5 ~ ' ~ . b3 4 ' 5 ~ ~ . ' . b3 2 . | . . R ~ ' ~ . b3 2 ' R ~ ~ . ' . . . . |
leadVel : | . . 6 . ' . . 7 5 ' 7 . . . ' . 5 4 . | . . 6 . ' . . 7 5 ' 7 . . . ' . . . . |
```
The rumba copla melody in D minor: a phrase that starts on the 'and' of 1 (step 3) so the strum owns the downbeat, rises to the fifth, turns through the flat third and fourth, and falls back to the tonic on the 'and' of 1 in the second bar. Every long note is held rather than repeated. Degrees are from D.

```pattern
style: flamenco-rumba
card: World-Europe/Lead/flamenco-rumba
genre: World-Europe
subgenre: flamenco-rumba
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-118
register: MIDI 55..84
degrees: key
lead    : | . . 5 ~ ' ~ . 2 b3 ' 5 ~ ~ . ' . b3 2 5 | . . R ~ ' ~ . b3 2 ' R ~ ~ . ' . . . . |
leadVel : | . . 6 . ' . . 7 5 ' 7 . . . ' . 5 4 5 | . . 6 . ' . . 7 5 ' 7 . . . ' . . . . |
```
Varies verseCell1 in 2 steps, both in the first bar: a 16th pickup on the second degree before the flat third (step 6) and a closing fifth on the last 16th (step 16), the two gestures a singer adds before the estribillo.

```pattern
style: flamenco-rumba
card: World-Europe/Lead/flamenco-rumba
genre: World-Europe
subgenre: flamenco-rumba
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-118
register: MIDI 55..84
degrees: key
lead    : | . . 5 ~ ' ~ . b3 4 ' 5 ~ 4 b3 ' 2 ~ R . |
leadVel : | . . 6 . ' . . 7 5 ' 7 . 6 5 ' 5 . 7 . |
```
The first two beats keep the copla phrase; the last two turn it into a cadence, 5-4-b3-2-R, with the tonic landing on the 'and' of 4 and held, so the next section starts on the strum rather than the melody.

## 3. musette-waltz

```pattern
style: musette-waltz
card: World-Europe/Lead/musette-waltz
genre: World-Europe
subgenre: musette-waltz
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 168-204
register: MIDI 55..84
degrees: key
lead    : | 5 ~ 6 ' ~ 5 . ' 3 ~ 2 ' ~ R . | R ~ . ' b7 ~ . ' 6 ~ 5 ' ~ . . |
leadVel : | 7 . 5 ' . 6 . ' 6 . 5 ' . 6 . | 6 . . ' 5 . . ' 5 . 4 ' . . . |
```
The musette accordion melody in G: a descending phrase 5-6-5-3-2-1 with the sixth as the colour note, then a second bar that touches the flat seventh (the accordion's blue note) before settling on the fifth. The grace notes of a real musette are written here as two 16ths rather than as ornaments. Degrees are from G.

```pattern
style: musette-waltz
card: World-Europe/Lead/musette-waltz
genre: World-Europe
subgenre: musette-waltz
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 168-204
register: MIDI 55..84
degrees: key
lead    : | 5 ~ 6 ' ~ 5 3 ' 3 ~ 2 ' ~ R 5 | R ~ . ' b7 ~ . ' 6 ~ 5 ' ~ . . |
leadVel : | 7 . 5 ' . 6 4 ' 6 . 5 ' . 6 4 | 6 . . ' 5 . . ' 5 . 4 ' . . . |
```
Varies verseCell1 in 2 steps, both in the first bar: a passing third on beat 2 (step 6) and a fifth pickup into the next bar (step 12), the turn the melody makes when a strain repeats.

```pattern
style: musette-waltz
card: World-Europe/Lead/musette-waltz
genre: World-Europe
subgenre: musette-waltz
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 168-204
register: MIDI 55..84
degrees: key
lead    : | . . 5 ' ~ 3 b3 ' 2 b2 R ' ~ . . |
leadVel : | . . 6 ' . 6 5 ' 7 6 5 ' . . . |
```
The musette chute: beat 1 is a pickup to the fifth, then a chromatic descent 3-b3-2-b2-R across beats 2 and 3. The flat second is the accordion's slide into the tonic, not a wrong note, and the phrase is left to ring at the cadence.

## 4. klezmer-freylekhs

```pattern
style: klezmer-freylekhs
card: World-Europe/Lead/klezmer-freylekhs
genre: World-Europe
subgenre: klezmer-freylekhs
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 55..84
degrees: key
lead    : | . 5 ~ ~ ' . 4 3 ~ ' . b2 R ~ ' . . 3 . | 4 ~ 3 ~ ' b2 ~ R ~ ' . . 5 . ' . . . . |
leadVel : | . 6 . . ' . 5 6 . ' . 5 7 . ' . . 5 . | 6 . 5 . ' 5 . 7 . ' . . 6 . ' . . . . |
```
The freylekhs clarinet line in D freygish: it opens on the fifth, ornaments the fourth with the flat second below it, and lands on the tonic on beat 3 (step 11). The second bar descends 4-3-b2-R and then jumps to the fifth as a pickup. The krekhts of a real clarinet are written here as the flat-second neighbour rather than as a bend. Degrees are from D.

```pattern
style: klezmer-freylekhs
card: World-Europe/Lead/klezmer-freylekhs
genre: World-Europe
subgenre: klezmer-freylekhs
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 55..84
degrees: key
lead    : | . 5 ~ ~ ' . 4 3 ~ ' . 3 R ~ ' . . b2 . | 4 ~ 3 ~ ' b2 ~ R ~ ' . . 5 . ' . . . . |
leadVel : | . 6 . . ' . 5 6 . ' . 5 7 . ' . . 5 . | 6 . 5 . ' 5 . 7 . ' . . 6 . ' . . . . |
```
Varies verseCell1 in 2 steps, both in the first bar: the approach to the tonic comes from above (3 instead of the flat second) and the flat second moves to the last 16th as a pickup, the two ways a clarinettist varies the same phrase.

```pattern
style: klezmer-freylekhs
card: World-Europe/Lead/klezmer-freylekhs
genre: World-Europe
subgenre: klezmer-freylekhs
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 55..84
degrees: key
lead    : | . 5 ~ ~ ' . 4 3 ~ ' 4 3 b2 R ' ~ . . . |
leadVel : | . 6 . . ' . 5 6 . ' 7 5 5 7 ' . . . . |
```
The first two beats hold the phrase; the last two are the cadence, a stepwise descent 4-3-b2-R across steps 9 to 12 that lands on the tonic on the 'a' of 3 and is held through beat 4, the close that sends the next strain back to the top.

## 5. fado

```pattern
style: fado
card: World-Europe/Lead/fado
genre: World-Europe
subgenre: fado
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-84
register: MIDI 55..84
degrees: key
lead    : | 5 ~ ~ ~ ' 4 ~ ~ ~ ' b3 ~ ~ ~ ' 2 ~ ~ ~ | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' 4 ~ ~ ~ |
leadVel : | 5 . . . ' 4 . . . ' 4 . . . ' 3 . . . | 5 . . . ' . . . . ' 4 . . . ' 3 . . . |
```
The fado line as the guitarra portuguesa plays it between sung lines: one note per beat, each held, a slow descent 5-4-b3-2-R followed by a new phrase from the fifth. No ornament is written; the guitarra's ornaments are its own, and the lead here is the plain melodic frame. Degrees are from D.

```pattern
style: fado
card: World-Europe/Lead/fado
genre: World-Europe
subgenre: fado
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-84
register: MIDI 55..84
degrees: key
lead    : | R ~ ~ ~ ' 4 ~ ~ ~ ' b3 ~ ~ ~ ' 7 ~ ~ ~ | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' 4 ~ ~ ~ |
leadVel : | 5 . . . ' 4 . . . ' 4 . . . ' 4 . . . | 5 . . . ' . . . . ' 4 . . . ' 3 . . . |
```
Varies verseCell1 in 2 steps, both in the first bar: the phrase starts on the tonic instead of the fifth and the descent ends on the raised seventh (7), the leading tone that makes the cadence harmonic minor rather than natural minor.

```pattern
style: fado
card: World-Europe/Lead/fado
genre: World-Europe
subgenre: fado
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 58-84
register: MIDI 55..84
degrees: key
lead    : | 5 ~ ~ ~ ' 4 ~ ~ ~ ' 7 ~ R ~ ' ~ . . . |
leadVel : | 5 . . . ' 4 . . . ' 5 . 6 . ' . . . . |
```
The first two beats hold the descent; the last two are the cadence, the raised seventh resolving to the tonic on the 'and' of 3 (step 11) and held through beat 4, with no ornament and no fill, which is how a fado line ends.

## 6. tarantella

```pattern
style: tarantella
card: World-Europe/Lead/tarantella
genre: World-Europe
subgenre: tarantella
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 152-184
register: MIDI 55..84
degrees: key
lead    : | R . b3 ' . 4 . ' 5 . b7 ' . 5 4 | b3 . 2 ' . R ~ ' ~ . 4 ' . b3 . |
leadVel : | 8 . 7 ' . 6 . ' 8 . 7 ' . 6 5 | 7 . 6 ' . 7 . ' . . 5 ' . 6 . |
```
The tarantella tune in D minor, played by the organetto or violin: it rises R-b3-4-5, touches the flat seventh and falls back through 5-4, then answers with b3-2-R and a pickup on the fourth. The eighths are even and the line never swings; the drive comes from the accents on the first and third eighths of each group. Degrees are from D.

```pattern
style: tarantella
card: World-Europe/Lead/tarantella
genre: World-Europe
subgenre: tarantella
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 152-184
register: MIDI 55..84
degrees: key
lead    : | R . b3 ' . 4 b3 ' 5 . b7 ' . 5 2 | b3 . 2 ' . R ~ ' ~ . 4 ' . b3 . |
leadVel : | 8 . 7 ' . 6 5 ' 8 . 7 ' . 6 4 | 7 . 6 ' . 7 . ' . . 5 ' . 6 . |
```
Varies verseCell1 in 2 steps, both in the first bar: a flat third on the second eighth of the first group (step 6) and the second degree in place of the fourth at the end of the second group (step 12), the turn the tune makes when the B strain repeats.

```pattern
style: tarantella
card: World-Europe/Lead/tarantella
genre: World-Europe
subgenre: tarantella
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 152-184
register: MIDI 55..84
degrees: key
lead    : | R . b3 ' . 4 . ' 5 4 b3 ' 2 R . |
leadVel : | 8 . 7 ' . 6 . ' 8 6 5 ' 6 7 . |
```
The first group is the plain opening; the second is the cadence, 5-4-b3-2-R across the six steps, landing on the tonic on the fifth eighth and held, so the next strain starts on the dance's downbeat.
