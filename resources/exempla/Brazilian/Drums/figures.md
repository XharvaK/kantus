# Brazilian / Drums: Pattern Figures

Structure-only idiomatic drum figures for all eight Brazilian styles. Real timing and velocity feel come from recorded performances (see `_datasets/`). The family shares a surdo pulse and a sixteenth-note caixa or tamborim layer, but the styles differ in what the kit is allowed to play: bossa keeps the pulse light and the syncopation in the guitar, samba puts the bateria on the kit, batucada works in two-bar calls, partido-alto swings the tamborim cell, baião and forró hand the pulse to the zabumba, MPB follows the lyric, and samba-funk puts the samba ghosts under a funk backbeat.

## 1. bossa-nova (Kantus id: `bossa`)

```pattern
style: bossa
card: Brazilian/Drums/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-140
kick      : | 8...'....'7...'.... |
sideStick : | ....'6...'....'6... |
hatClosed : | 5.4.'5.4.'5.4.'5.4. |
```
One bar of bossa: the kick is the surdo on beats 1 and 3, the cross-stick is the caixa on 2 and 4, and the closed hat keeps straight 8ths with the downbeat slightly stronger. Nothing is accented above 6, because the guitar and voice own the front of the beat.

```pattern
style: bossa
card: Brazilian/Drums/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-140
kick      : | 8...'....'7...'...6 |
sideStick : | ....'6...'....'6.5. |
hatClosed : | 5.4.'5.4.'5.4.'5.4. |
```
Varies grooveA in 2 steps: a cross-stick pickup on the "and" of 4 and a soft kick on the "a" of 4, the two anticipations a bossa drummer uses at the end of a four-bar phrase.

```pattern
style: bossa
card: Brazilian/Drums/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-140
kick      : | 8...'....'7...'.... |9|
sideStick : | ....'6...'....'.... |.|
tomMid    : | ....'....'....'5.6. |.|
hatClosed : | 5.4.'5.4.'5.4.'.... |.|
crash     : | ....'....'....'.... |8|
```
Holds the bossa pattern through beat 3, plays a one-beat cross-stick and mid-tom pickup in beat 4, and lands on kick plus crash.

```pattern
style: bossa
card: Brazilian/Drums/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-134
progression: | Cmaj7 | Dm9 | Em7 | A7b9 | Dm9 | G13 | Cmaj7 | Bb13 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 8...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick      : | 8...'....'7...'.... | 8...'....'7...'.... | 8...'..6.'7...'.... | 8...'....'7...'.... | 8...'....'7...'.... | 8...'....'7...'.... | 8...'....'7...'..6. | 8...'....'7...'..7. |
sideStick : | ....'6...'....'6... | ....'6...'....'6... | ....'6...'....'6... | ....'6...'....'65.6 | ....'6...'....'6... | ....'6...'....'6... | ....'6...'....'6... | ....'6...'..5.'.... |
tomMid    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...5 | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
tomHigh   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'5.6. |
tomLow    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...7 |
hatClosed : | ..4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5... | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'.... |
```
Bars 1, 2, 5 and 6 hold the light bossa pattern, with the crash replacing the first hat on bar 1; bar 3 adds a kick on the "e" of 2 (1 step); bar 4 answers with a cross-stick on the "e" of 4, a mid-tom on the last sixteenth and the hat thinned under them (3 steps, all in the last group); bar 7 adds a kick pickup on the "and" of 4 (1 step); bar 8 opens into a two-beat cross-stick, high-tom and low-tom fill with the hats cleared (4 steps).

```pattern
style: bossa
card: Brazilian/Drums/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-134
progression: | Fmaj7 | Bb7 | Am7 | D7b9 | Gm7 | C7 | Fmaj7 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick      : | 9...'....'8...'...6 | 9...'....'8...'...6 | 9...'..7.'8...'...6 | 9...'....'8...'...6 | 9...'....'8...'...6 | 9...'....'8...'...6 | 9...'....'8.7.'...6 | 9...'....'8...'..6. |
sideStick : | ....'7...'....'7... | ....'7...'....'7... | ....'7..5'....'7... | ....'7...'....'76.7 | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'..5.'.... |
tomMid    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...6 | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
tomHigh   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'5.6. |
tomLow    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...7 |
hatClosed : | ..4.'6.4.'6.4.'6.4. | 6.4.'6.4.'6.4.'6.4. | 6.4.'6.4.'6.4.'6.4. | 6.4.'6.4.'6.4.'6... | 6.4.'6.4.'6.4.'6.4. | 6.4.'6.4.'6.4.'6.4. | 6.4.'6.4.'6.4.'6.4. | 6.4.'6.4.'6.4.'.... |
```
Chorus8 lifts over verse8 with a bar-1 crash, a louder kick and cross-stick, higher hats and an extra kick on the "a" of 4 in every anchor bar (the bar-1 velocity sum rises from 63 to 77); bar 3 adds a kick on the "e" of 2 and a cross-stick on the "a" of 2 (2 steps); bar 4 turns around in its last group with a cross-stick, a mid-tom and a hat gap (3 steps); bar 7 adds a kick on the "and" of 3 (1 step); bar 8 launches the same two-beat fill as the verse, louder.

## 2. samba (Kantus id: `samba`)

```pattern
style: samba
card: Brazilian/Drums/samba
genre: Brazilian
subgenre: samba
part: grooveA
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-112
kick      : | 5...'8... |
snare     : | 5343'5343 |
hatClosed : | .3.3'.3.3 |
```
One bar of 2/4 samba: the kick is the surdo with a short damped stroke on beat 1 and an open accent on beat 2; the snare is the caixa playing teleco-teco sixteenths with the beat accented and ghosts between; the hat marks the offbeat sixteenths, standing in for the tamborim's upper voice. The half-note feel comes from the surdo, not from a slow tempo.

```pattern
style: samba
card: Brazilian/Drums/samba
genre: Brazilian
subgenre: samba
part: grooveB
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-112
kick      : | 5...'8..6 |
snare     : | 5345'5343 |
hatClosed : | .3.3'.3.3 |
```
Varies grooveA in 2 steps: the caixa accent moves to the "a" of 1 and the surdo adds a pickup on the "a" of 2, which is how the pattern turns around into the next bar.

```pattern
style: samba
card: Brazilian/Drums/samba
genre: Brazilian
subgenre: samba
part: fill1Bar
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-112
kick      : | 5...'8... |9|
snare     : | 5343'5.67 |.|
tomHigh   : | ....'..5. |.|
hatClosed : | .3.3'.... |.|
crash     : | ....'.... |8|
```
Keeps the surdo and caixa through beat 1, answers with a caixa roll and a high tom in beat 2, and lands on kick plus crash.

```pattern
style: samba
card: Brazilian/Drums/samba
genre: Brazilian
subgenre: samba
part: verse8
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 98-110
progression: | Cmaj7 | Dm9 | Em7 | A7b9 | Dm9 | G13 | Cmaj7 | Bb13 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 8...'.... | ....'.... | ....'.... | ....'.... | ....'.... | ....'.... | ....'.... | ....'.... |
kick      : | 5...'8... | 5...'8... | 5...'8..6 | 5...'8... | 5...'8... | 5...'8... | 5...'8..6 | 5...'8.66 |
snare     : | 5343'5343 | 5343'5343 | 5343'5343 | 5343'5.67 | 5343'5343 | 5343'5343 | 5345'5343 | 5343'5678 |
tomHigh   : | ....'.... | ....'.... | ....'.... | ....'.... | ....'.... | ....'.... | ....'.... | ....'..5. |
hatClosed : | .3.3'.3.3 | .3.3'.3.3 | .3.3'.3.3 | .3.3'.3.3 | .3.3'.3.3 | .3.3'.3.3 | .3.3'.3.3 | .3.3'5... |
```
Bars 1, 2, 5 and 6 hold the surdo and caixa pattern, with a crash on bar 1; bar 3 adds the surdo pickup on the "a" of 2 (1 step); bar 4 fills in its last group with a caixa roll (3 steps); bar 7 adds the same surdo pickup plus a caixa accent on the "a" of 1 (2 steps); bar 8 opens into a surdo double and a caixa roll with the high tom (4 steps) into the chorus.

```pattern
style: samba
card: Brazilian/Drums/samba
genre: Brazilian
subgenre: samba
part: chorus8
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 98-110
progression: | Fmaj7 | Bb7 | Am7 | D7b9 | Gm7 | C7 | Fmaj7 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 9...'.... | ....'.... | ....'.... | ....'.... | ....'.... | ....'.... | ....'.... | ....'.... |
kick      : | 9...'9... | 9...'9... | 9...'9..6 | 9...'9... | 9...'9... | 9...'9... | 9...'9..6 | 9...'9.66 |
snare     : | 6454'6454 | 6454'6454 | 6454'6454 | 6454'6.78 | 6454'6454 | 6454'6454 | 6455'6454 | 6454'6789 |
tomHigh   : | ....'.... | ....'.... | ....'.... | ....'.... | ....'.... | ....'.... | ....'.... | ....'..5. |
hatClosed : | .343'4343 | 4343'4343 | 4343'4343 | 4343'4343 | 4343'4343 | 4343'4343 | 4343'4343 | 4343'.... |
```
Chorus8 lifts over verse8 with a bar-1 crash, a louder surdo on both beats, a full sixteenth hat and a heavier caixa (the chorus velocity sum is about 43 per cent above the verse); bar 3 adds the surdo pickup (1 step); bar 4 rolls the caixa in its last group (3 steps); bar 7 adds the surdo pickup and a caixa accent (2 steps); bar 8 lands a four-step caixa roll with the high tom.

## 3. batucada

```pattern
style: batucada
card: Brazilian/Drums/batucada
genre: Brazilian
subgenre: batucada
part: grooveA
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-126
kick      : | 6...'8... | 6...'8..6 |
snare     : | 5445'3443 | 5445'3443 |
sideStick : | ..5.'..5. | ....'5.5. |
hatClosed : | .4.4'.4.4 | .4.4'.4.4 |
```
Two bars of batucada: the kick carries the surdo family with a damped stroke on beat 1, an open one on beat 2 and the second surdo's pickup on the "a" of 2; the snare is the caixa and repique stream; the cross-stick is the tamborim call; the hat is the agogô. Bar 1 is the call and bar 2 is the answer, with the tamborim moving to beat 2 and the "&" of 2. Every voice has a rest, which is what makes a bateria breathe.

```pattern
style: batucada
card: Brazilian/Drums/batucada
genre: Brazilian
subgenre: batucada
part: grooveB
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-126
kick      : | 6..6'8... | 6...'8..6 |
snare     : | 5445'3443 | 5445'3443 |
sideStick : | ..5.'5.5. | ....'5.5. |
hatClosed : | .4.4'.4.4 | .4.4'.4.4 |
```
Varies the call in 2 steps: a second surdo stroke on the "a" of 1 and a tamborim stroke on beat 2; the answer in bar 2 is unchanged, so the response stays recognisable.

```pattern
style: batucada
card: Brazilian/Drums/batucada
genre: Brazilian
subgenre: batucada
part: fill1Bar
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-126
kick      : | 6...'8... |9|
snare     : | 5445'5678 |.|
sideStick : | ..5.'.... |.|
tomLow    : | ....'..6. |.|
hatClosed : | .4.4'.... |.|
crash     : | ....'.... |9|
```
A parada: the call continues through beat 1, then the caixa and floor tom land across beat 2, and the whole bateria stops on beat 1 with kick and crash.

## 4. partido-alto

```pattern
style: partido-alto
card: Brazilian/Drums/partido-alto
genre: Brazilian
subgenre: partido-alto
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-116
kick      : | 6...'....'8...'.... |
sideStick : | ..5.'..5.'..5.'..5. |
snare     : | ....'6...'....'6... |
hatClosed : | 4.3.'4.3.'4.3.'4.3. |
```
One bar of partido-alto written in 4/4: the kick is the surdo on 1 and 3, the cross-stick is the tamborim cell on the "&" of every beat, the snare keeps a light backbeat, and the hat is the pandeiro in 8ths. The lilt is played, not notated: the long sixteenths sit near 56% and the short ones near 44%.

```pattern
style: partido-alto
card: Brazilian/Drums/partido-alto
genre: Brazilian
subgenre: partido-alto
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-116
kick      : | 6...'....'8...'..6. |
sideStick : | ..5.'.55.'..5.'..5. |
snare     : | ....'6...'....'6... |
hatClosed : | 4.3.'4.3.'4.3.'4.3. |
```
Varies grooveA in 2 steps: a tamborim ghost on the "e" of 2 and a surdo pickup on the "&" of 4, the two moves that lead into the refrain.

```pattern
style: partido-alto
card: Brazilian/Drums/partido-alto
genre: Brazilian
subgenre: partido-alto
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-116
kick      : | 6...'....'8...'.... |9|
sideStick : | ..5.'..5.'....'.... |.|
snare     : | ....'6...'..6.'6.78 |.|
tomHigh   : | ....'....'....'.6.. |.|
hatClosed : | 4.3.'4.3.'4.3.'.... |.|
crash     : | ....'....'....'.... |9|
```
Holds the circle groove through beat 2, then drops the tamborim and answers with a caixa and high-tom figure across beats 3 and 4, landing on kick and crash.

## 5. baiao

```pattern
style: baiao
card: Brazilian/Drums/baiao
genre: Brazilian
subgenre: baiao
part: grooveA
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-126
kick      : | 8...'7... |
snare     : | ..5.'..5. |
hatClosed : | 4.3.'4.3. |
```
One bar of baião: the kick is the zabumba's bom on both beats, the snare is the stick tá on the "and" of each beat, and the hat is the triangle in 8ths. The bom is the anchor and the tá is the forward push; the accordion's triplet turns are an ornament over this straight grid.

```pattern
style: baiao
card: Brazilian/Drums/baiao
genre: Brazilian
subgenre: baiao
part: grooveB
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-126
kick      : | 8...'7.5. |
snare     : | ..5.'..57 |
hatClosed : | 4.3.'4.3. |
```
Varies grooveA in 2 steps: a second bom on the "e" of 2 and a tá accent on the last sixteenth, the pair that pushes into the next bar.

```pattern
style: baiao
card: Brazilian/Drums/baiao
genre: Brazilian
subgenre: baiao
part: fill1Bar
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-126
kick      : | 8...'7... |9|
snare     : | ..5.'5.78 |.|
tomMid    : | ....'..6. |.|
hatClosed : | 4.3.'4... |.|
crash     : | ....'.... |8|
```
Keeps the bom and the first tá, then doubles the stick across beat 2 with a mid tom and lands on kick plus crash.

## 6. forro

```pattern
style: forro
card: Brazilian/Drums/forro
genre: Brazilian
subgenre: forro
part: grooveA
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-142
kick      : | 8...'7... |
snare     : | .5.5'.5.5 |
hatClosed : | 4343'4343 |
```
One bar of forró: the kick is the zabumba's bom on beats 1 and 2, the snare is the stick tá on every offbeat sixteenth, and the hat is the triangle in sixteenths. There is no backbeat; the drive comes from the continuous alternation, with the second tá sitting slightly late.

```pattern
style: forro
card: Brazilian/Drums/forro
genre: Brazilian
subgenre: forro
part: grooveB
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-142
kick      : | 8..6'7... |
snare     : | .5.5'.5.7 |
hatClosed : | 4343'4343 |
```
Varies grooveA in 2 steps: a bom on the "a" of 1 and a tá accent on the last sixteenth, which is the push into a refrain.

```pattern
style: forro
card: Brazilian/Drums/forro
genre: Brazilian
subgenre: forro
part: fill1Bar
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-142
kick      : | 8...'7... |9|
snare     : | .5.5'5.78 |.|
tomLow    : | ....'..6. |.|
hatClosed : | 4343'4... |.|
crash     : | ....'.... |9|
```
Keeps the bom through the bar, doubles the tá into a floor tom across beat 2, and lands on kick and crash.

## 7. mpb

```pattern
style: mpb
card: Brazilian/Drums/mpb
genre: Brazilian
subgenre: mpb
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-94
kick      : | 6...'....'7...'.... |
sideStick : | ....'6...'....'6... |
ride      : | 4.3.'4.3.'4.3.'4.3. |
```
One bar of MPB: a light kick on 1 and 3, a cross-stick on 2 and 4, and a soft ride in 8ths. The pattern is deliberately plain; in MPB the kit follows the lyric, so the bar is a starting point rather than a loop.

```pattern
style: mpb
card: Brazilian/Drums/mpb
genre: Brazilian
subgenre: mpb
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-94
kick      : | 6...'....'7...'..5. |
sideStick : | ....'6...'..5.'6... |
ride      : | 4.3.'4.3.'4.3.'4.3. |
```
Varies grooveA in 2 steps: a cross-stick on the "&" of 3 and a soft kick on the "e" of 4, the kind of small comment a drummer makes under a repeated vocal line.

```pattern
style: mpb
card: Brazilian/Drums/mpb
genre: Brazilian
subgenre: mpb
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-94
kick      : | 6...'....'7...'.... |9|
sideStick : | ....'6...'....'.... |.|
tomMid    : | ....'....'....'5.6. |.|
ride      : | 4.3.'4.3.'4.3.'.... |.|
crash     : | ....'....'....'.... |8|
```
Holds the soft pattern through beat 3, plays a one-beat cross-stick and mid-tom comment in beat 4, and lands on kick plus a light crash.

## 8. samba-funk

```pattern
style: samba-funk
card: Brazilian/Drums/samba-funk
genre: Brazilian
subgenre: samba-funk
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
kick      : | 8.6.'..6.'8.6.'..7. |
snare     : | ....'65..'....'75.. |
hatClosed : | 6453'6453'6453'6453 |
```
One bar of samba-funk: the kick is a funk pattern with samba syncopation on 1, the "&" of 1, the "&" of 2, 3, the "&" of 3 and the "&" of 4; the snare keeps a real backbeat with two ghost sixteenths after it; the hats run in sixteenths with the beat accented. The ghosts are the Brazilian layer, not a decoration on a rock beat.

```pattern
style: samba-funk
card: Brazilian/Drums/samba-funk
genre: Brazilian
subgenre: samba-funk
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
kick      : | 8.6.'6.6.'8.6.'..7. |
snare     : | ....'65..'....'75.. |
sideStick : | ....'....'...5'.... |
hatClosed : | 6453'6453'6453'6453 |
```
Varies grooveA in 2 steps: a kick on beat 2 and a rim click on the "a" of 3, the tamborim answer that appears when the horn section leaves a gap.

```pattern
style: samba-funk
card: Brazilian/Drums/samba-funk
genre: Brazilian
subgenre: samba-funk
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
kick      : | 8.6.'..6.'8.6.'.... |9|
snare     : | ....'65..'....'6.78 |.|
tomHigh   : | ....'....'....'.6.. |.|
hatClosed : | 6453'6453'64..'.... |.|
crash     : | ....'....'....'.... |9|
```
Keeps the syncopated kick through beat 3, then answers with a snare and high-tom break across beat 4, landing on kick and crash.
