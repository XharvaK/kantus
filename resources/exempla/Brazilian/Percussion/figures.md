# Brazilian / Percussion: Pattern Figures

Structure-only idiomatic percussion figures for all eight Brazilian styles. Real timing and velocity come from recorded performances (see `_datasets/`); these blocks carry rhythm, density and instrument roles only. The 2/4 styles (samba, batucada, baiao, forro) are written on an eight-step sixteenth grid grouped 4+4, with the half-note pulse carried by the surdo or the zabumba rather than by a slow tempo. Partido-alto is barred in 4/4 here so it lines up with the other four-four styles; it is traditionally barred in 2/4.

Percussion lanes use one character per sixteenth step: `.` rest, 1-3 ghost, 4-6 normal, 7-9 accent. Groups are separated by `'` and bars by `|`. Each lane names one real instrument. The bank has no zabumba sample, so its mallet bom is carried by the `surdo` lane and its stick ta by the `repinique` lane; the Brazilian drumset cards give the same two strokes to kick and snare.

Only bossa-nova carries 8-bar test charts in this folder: the other seven styles are ensemble or production idioms without a Kantus id, so they get the three cell blocks only.

## 1. bossa-nova

```pattern
style: bossa-nova
card: Brazilian/Percussion/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-150
shaker   : | 4.3.'3.3.'4.3.'3.3. |
pandeiro : | ....'5...'....'5... |
agogo    : | 5...'....'..5.'.... |
```
The bossa percussion bed: the shaker in straight 8ths with the beat a shade stronger, the pandeiro ticking the rim on beats 2 and 4, and the agogo placing one bell on beat 1 and one on the 'and' of 3. Nothing is accented above 5, because the guitar's batida and the voice own the front of the phrase.

```pattern
style: bossa-nova
card: Brazilian/Percussion/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-150
shaker   : | 4.3.'3.3.'4.3.'3.3. |
pandeiro : | ....'5...'....'5.4. |
agogo    : | 5...'...4'..5.'.... |
```
Varies grooveA in 2 steps: the pandeiro adds a rim on the 'and' of 4 and the agogo answers with a bell on the 'a' of 2, the two anticipations that turn the bar into the next one.

```pattern
style: bossa-nova
card: Brazilian/Percussion/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-150
shaker   : | 4.3.'3.3.'4.3.'4567 | . |
pandeiro : | ....'5...'....'5.78 | 9 |
agogo    : | 5...'....'..5.'..67 | . |
```
Holds the bed for three beats, then rolls the shaker and the pandeiro through beat 4 while the agogo closes on the 'and' and the 'a', and lands on a single pandeiro stroke.

```pattern
style: bossa-nova
card: Brazilian/Percussion/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-138
progression: | Cmaj7 | Dm9 | Em7 | A7b9 | Dm9 | G13 | Cmaj7 | Bb13 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
shaker   : | 4.3.'3.3.'4.3.'3.3. | 4.3.'3.3.'4.3.'3.3. | 4.3.'3.3.'4.3.'3.3. | 4.3.'3.3.'4.3.'3.3. | 4.3.'3.3.'4.3.'3.3. | 4.3.'3.3.'4.3.'3.3. | 4.3.'3.3.'4.3.'3.3. | 4.3.'3.3.'4.3.'3567 |
pandeiro : | ....'5...'....'5... | ....'5...'....'5... | ....'5...'..4.'5... | ....'5...'....'567. | ....'5...'....'5... | ....'5...'....'5... | ....'5...'....'5... | ....'5...'..4.'5789 |
agogo    : | 5...'....'..5.'.... | 5...'....'..5.'.... | 5...'..4.'..5.'.... | 5...'....'..5.'.... | 5...'....'..5.'.... | 5...'....'..5.'.... | 5...'....'..5.'...4 | 5...'....'..5.'678. |
```
Verse8 over | Cmaj7 | Dm9 | Em7 | A7b9 | Dm9 | G13 | Cmaj7 | Bb13 |. Bars 1, 2, 5 and 6 are the plain bed. Bar 3 puts a pandeiro rim on the 'and' of 3 and an agogo bell on the 'and' of 2 (2 steps). Bar 4 fills only beat 4, with ghosts on the 'e' and the 'and' (2 steps). Bar 7 adds one agogo tap on the 'a' of 4 (1 step). Bar 8 starts at the 'and' of 3: the pandeiro rolls from beat 4 through the 'a', the agogo answers on beat 4, the 'e' and the 'and', and the shaker thickens the last three sixteenths (5 steps).

```pattern
style: bossa-nova
card: Brazilian/Percussion/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-138
progression: | Fmaj7 | Bb7 | Am7 | D7b9 | Gm7 | C7 | Fmaj7 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
shaker   : | 5.4.'4.4.'5.4.'4.4. | 5.4.'4.4.'5.4.'4.4. | 5.4.'4.4.'5.4.'4.4. | 5.4.'4.4.'5.4.'4.4. | 5.4.'4.4.'5.4.'4.4. | 5.4.'4.4.'5.4.'4.4. | 5.4.'4.4.'5.4.'4.4. | 5.4.'4.4.'5.4.'4678 |
pandeiro : | ..4.'5.4.'..4.'5.4. | ..4.'5.4.'..4.'5.4. | ..4.'5.4.'..4.'5.45 | ..4.'5.4.'..4.'5646 | ..4.'5.4.'..4.'5.4. | ..4.'5.4.'..4.'5.4. | ..4.'5.4.'..4.'5.4. | ..4.'5.4.'..4.'5789 |
agogo    : | 5..4'..5.'5..4'..5. | 5..4'..5.'5..4'..5. | 5..4'..5.'5.44'..5. | 5..4'..5.'5..4'..5. | 5..4'..5.'5..4'..5. | 5..4'..5.'5..4'..5. | 5..4'..5.'5..4'..54 | 5..4'..5.'5..4'6.78 |
```
Chorus8 over | Fmaj7 | Bb7 | Am7 | D7b9 | Gm7 | C7 | Fmaj7 | G7 |. The same shape one step louder: the shaker moves to 4 and 5, the pandeiro adds the 'and' of 1 and the 'and' of 3, and the agogo answers on the 'a' of 1 and the 'and' of 2, so total velocity is about a third above the verse. Bars 1, 2, 5 and 6 are identical. Bar 3 adds a pandeiro ghost on the 'a' of 4 and an agogo bell on the 'and' of 3 (2 steps). Bar 4 fills beat 4 with ghosts on the 'e' and the 'a' (2 steps). Bar 7 adds an agogo tap on the 'a' of 4 (1 step). Bar 8 rolls the pandeiro through beat 4 with the agogo on the beat, the 'and' and the 'a', and the shaker lifting the last three sixteenths (4 steps).


## 2. samba

```pattern
style: samba
card: Brazilian/Percussion/samba
genre: Brazilian
subgenre: samba
part: grooveA
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-116
surdo    : | 5...'8... |
tamborim : | 6.56'.6.5 |
pandeiro : | 4.3.'4.3. |
cuica    : | ....'..5. |
```
One bar of 2/4 samba percussion: the surdo plays a short damped stroke on beat 1 and the open accent on beat 2, the tamborim answers with the teleco-teco on the sixteenths around the beats, the pandeiro keeps the 8ths with a light lilt, and the cuica marks the 'and' of 2. The half-note feel is in the surdo, not in the tempo.

```pattern
style: samba
card: Brazilian/Percussion/samba
genre: Brazilian
subgenre: samba
part: grooveB
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-116
surdo    : | 5...'8..6 |
tamborim : | 6.56'.65. |
pandeiro : | 4.3.'4.3. |
cuica    : | ....'..5. |
```
Varies grooveA in 2 steps: the tamborim's answer moves forward to the 'and' of 2 and the surdo adds a damped pickup on the 'a' of 2.

```pattern
style: samba
card: Brazilian/Percussion/samba
genre: Brazilian
subgenre: samba
part: fill1Bar
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-116
surdo    : | 5...'8... | 9 |
tamborim : | 6.56'5678 | . |
pandeiro : | 4.3.'4.56 | . |
cuica    : | ....'..67 | . |
```
Keeps the surdo and the tamborim through beat 1, then rolls the tamborim, the pandeiro and the cuica through beat 2 and lands on the surdo.


## 3. batucada

```pattern
style: batucada
card: Brazilian/Percussion/batucada
genre: Brazilian
subgenre: batucada
part: grooveA
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
surdo     : | 5...'8... |
repinique : | 6.5.'..6. |
tamborim  : | 65.5'.65. |
agogo     : | 5.4.'5.4. |
cuica     : | ....'...5 |
```
One batucada block: the surdo on the damped 1 and open 2, the repinique calling on the 'and' of 1 and the 'e' of 2, the tamborim answering on the sixteenths around the beat, the agogo steady in 8ths and the cuica on the 'a' of 2. Every voice states its call and then leaves space, which is what keeps a bateria from turning into a wall of sixteenths.

```pattern
style: batucada
card: Brazilian/Percussion/batucada
genre: Brazilian
subgenre: batucada
part: grooveB
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
surdo     : | 5...'8... |
repinique : | 6.5.'..5. |
tamborim  : | 64.5'.65. |
agogo     : | 5.4.'554. |
cuica     : | ....'...5 |
```
Varies grooveA in 3 steps: the repinique adds an answer on the 'and' of 2, the tamborim opens its first ghost on the 'e' of 1, and the agogo doubles the 'e' of 2.

```pattern
style: batucada
card: Brazilian/Percussion/batucada
genre: Brazilian
subgenre: batucada
part: fill1Bar
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
surdo     : | 5...'8... | 9 |
repinique : | 6.5.'6789 | . |
tamborim  : | 65.5'.678 | . |
agogo     : | 5.4.'5.67 | . |
cuica     : | ....'..78 | . |
```
Holds the call through beat 1, then fires a four-hit repinique roll with the tamborim, the agogo and the cuica closing under it, and lands on the surdo.


## 4. partido-alto

```pattern
style: partido-alto
card: Brazilian/Percussion/partido-alto
genre: Brazilian
subgenre: partido-alto
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
surdo    : | 7...'....'8...'.... |
tamborim : | ..6.'..5.'..6.'..5. |
pandeiro : | 4.3.'4.3.'4.3.'4.3. |
cuica    : | ....'...5'....'5... |
```
The partido-alto circle bed: the surdo on 1 and 3 with the 3 open, the tamborim on the 'and' of every beat, the pandeiro in 8ths with a lilt, and the cuica answering on the 'a' of 2 and on beat 4. The tamborim carries the swing, so the lilt sits in its note lengths rather than in a triplet grid.

```pattern
style: partido-alto
card: Brazilian/Percussion/partido-alto
genre: Brazilian
subgenre: partido-alto
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
surdo    : | 7...'....'8...'...5 |
tamborim : | ..6.'..5.'..6.'..6. |
pandeiro : | 4.3.'4.3.'4.3.'4.3. |
cuica    : | ....'...5'..4.'5... |
```
Varies grooveA in 3 steps: the surdo adds a damped pickup on the 'a' of 4, the tamborim opens the 'and' of 4, and the cuica answers early on the 'and' of 3.

```pattern
style: partido-alto
card: Brazilian/Percussion/partido-alto
genre: Brazilian
subgenre: partido-alto
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
surdo    : | 7...'....'8...'.... | 9 |
tamborim : | ..6.'..5.'..6.'5678 | . |
pandeiro : | 4.3.'4.3.'4.3.'4.56 | . |
cuica    : | ....'...5'....'..67 | . |
```
Keeps the circle for three beats, then rolls the tamborim, the pandeiro and the cuica through beat 4 and lands on the surdo.


## 5. baiao

```pattern
style: baiao
card: Brazilian/Percussion/baiao
genre: Brazilian
subgenre: baiao
part: grooveA
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
surdo     : | 8...'7... |
repinique : | ..5.'..6. |
tri       : | 5.3.'5.3. |
shaker    : | 3434'3434 |
```
The baião bed: the zabumba's mallet bom on both beats (surdo lane), the stick ta on the 'and' of each beat (repinique lane), the triangle in 8ths with a mute on the beat, and the ganza shaker in 16ths. The forward lean comes from the ta on the offbeat, not from playing ahead of the click.

```pattern
style: baiao
card: Brazilian/Percussion/baiao
genre: Brazilian
subgenre: baiao
part: grooveB
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
surdo     : | 8...'7..6 |
repinique : | ..5.'..65 |
tri       : | 5.3.'5.3. |
shaker    : | 3434'3434 |
```
Varies grooveA in 1 step: the zabumba adds a light bom on the 'a' of 2 and the stick ta doubles it, the pair that pushes the trio into the next bar.

```pattern
style: baiao
card: Brazilian/Percussion/baiao
genre: Brazilian
subgenre: baiao
part: fill1Bar
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
surdo     : | 8...'7... | 9 |
repinique : | ..5.'5678 | . |
tri       : | 5.3.'5.34 | . |
shaker    : | 3434'3434 | . |
```
Holds the bom and the triangle through beat 1, then rolls the ta through beat 2 with the triangle answering, and lands on the bom.


## 6. forro

```pattern
style: forro
card: Brazilian/Percussion/forro
genre: Brazilian
subgenre: forro
part: grooveA
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 110-150
surdo     : | 8...'8... |
repinique : | ..6.'.6.6 |
tri       : | 4545'4545 |
shaker    : | 3.4.'3.4. |
```
The forró push: the bom on both beats (surdo lane), the stick ta on the 'and' of 1, the 'e' of 2 and the pushed 'a' of 2 (repinique lane), the triangle in continuous 16ths with the beat accented, and the ganza on the offbeats. The second ta is deliberately late, which is what makes the trio drive.

```pattern
style: forro
card: Brazilian/Percussion/forro
genre: Brazilian
subgenre: forro
part: grooveB
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 110-150
surdo     : | 8...'8..6 |
repinique : | ..6.'.666 |
tri       : | 4545'4545 |
shaker    : | 3.4.'3.4. |
```
Varies grooveA in 2 steps: the stick ta adds a stroke on the 'and' of 2 and the bom answers on the 'a' of 2, so the two hands cross instead of landing together.

```pattern
style: forro
card: Brazilian/Percussion/forro
genre: Brazilian
subgenre: forro
part: fill1Bar
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 110-150
surdo     : | 8...'8... | 9 |
repinique : | ..6.'.678 | . |
tri       : | 4545'4545 | . |
shaker    : | 3.4.'3.45 | . |
```
Keeps the bom and the triangle, rolls the ta through beat 2 with the ganza on top, and lands on the bom with the triangle left ringing.


## 7. mpb

```pattern
style: mpb
card: Brazilian/Percussion/mpb
genre: Brazilian
subgenre: mpb
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-100
shaker    : | 3.3.'3.3.'3.3.'3.3. |
pandeiro  : | ....'4...'....'4... |
congaOpen : | 5...'....'4...'.... |
```
The MPB percussion layer: a soft shaker in 8ths, one pandeiro touch on beats 2 and 4, and a low conga on 1 and 3 under the piano. It colours the bar instead of driving it, and the middle of every beat stays open for the lyric.

```pattern
style: mpb
card: Brazilian/Percussion/mpb
genre: Brazilian
subgenre: mpb
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-100
shaker    : | 3.3.'3.3.'3.3.'3.3. |
pandeiro  : | ....'4...'....'43.. |
congaOpen : | 5...'....'4.4.'.... |
```
Varies grooveA in 2 steps: the pandeiro answers on the 'e' of 4 and the conga adds a second stroke on the 'and' of 3.

```pattern
style: mpb
card: Brazilian/Percussion/mpb
genre: Brazilian
subgenre: mpb
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-100
shaker    : | 3.3.'3.3.'3.3.'4567 | . |
pandeiro  : | ....'4...'....'4.56 | . |
congaOpen : | 5...'....'4...'..67 | 9 |
```
Keeps the layer for three beats, then swells the shaker through beat 4 with one pandeiro touch and a conga pickup, and lands on the conga.


## 8. samba-funk

```pattern
style: samba-funk
card: Brazilian/Percussion/samba-funk
genre: Brazilian
subgenre: samba-funk
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-120
tamborim : | 6.56'6.56'6.56'6.56 |
pandeiro : | ..4.'..4.'..4.'..4. |
agogo    : | 5..4'..5.'5..4'..5. |
cuica    : | ....'..5.'....'..5. |
```
The samba-funk percussion layer over a funk backbeat: tamborim sixteenths with the beat accented, pandeiro accents on the 'and' of every beat, agogo on the 'a' of 1 and the 'and' of 2, and the cuica answering on the 'and' of 2. The kit keeps the backbeat; these lanes supply the Brazilian accent.

```pattern
style: samba-funk
card: Brazilian/Percussion/samba-funk
genre: Brazilian
subgenre: samba-funk
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-120
tamborim : | 6.56'6.55'6.56'6.56 |
pandeiro : | ..5.'..4.'..4.'..4. |
agogo    : | 5..4'..5.'5..4'..5. |
cuica    : | ....'..5.'....'..5. |
```
Varies grooveA in 2 steps: the tamborim lightens the 'a' of 2 and the pandeiro accents the 'and' of 1, tightening the loop into the next bar.

```pattern
style: samba-funk
card: Brazilian/Percussion/samba-funk
genre: Brazilian
subgenre: samba-funk
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-120
tamborim : | 6.56'6.56'6.56'6789 | 9 |
pandeiro : | ..4.'..4.'..4.'..56 | . |
agogo    : | 5..4'..5.'5..4'..67 | . |
cuica    : | ....'..5.'....'..67 | . |
```
Keeps the sixteenth bed through beat 3, then rolls the tamborim through beat 4 with the pandeiro, agogo and cuica closing under it, and lands on the tamborim.

