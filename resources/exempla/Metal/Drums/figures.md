# Metal / Drums: Pattern Figures

Structure-only idiomatic drum figures for all twelve Metal styles. Real timing and velocity come from recorded performances (see `_datasets/`); the figures here are for structure and phrase shape, never for feel.

## 1. doom-metal

```pattern
style: doom-metal
card: Metal/Drums/doom-metal
genre: Metal
subgenre: doom-metal
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
kick      : | 8...'..6.'..6.'.... |
snare     : | ....'....'8...'.... |
hatClosed : | 5.3.'4.3.'4.3.'4.3. |
```
Half-time doom anchor: kick on the riff's structural accents (beat 1, the 'and' of 2, the 'and' of 3), one heavy snare on beat 3, slow 8th closed hats.

```pattern
style: doom-metal
card: Metal/Drums/doom-metal
genre: Metal
subgenre: doom-metal
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
kick      : | 8...'..6.'..6.'..6. |
snare     : | ....'....'8...'.... |
hatClosed : | 5.3.'4.3.'4.3.'4.3. |
hatOpen   : | ....'....'....'.5.. |
```
Varies grooveA in 2 steps: adds a kick pickup on the 'and' of 4 and a brief open hat bark on the 'e' of 4 before the closed hat returns.

```pattern
style: doom-metal
card: Metal/Drums/doom-metal
genre: Metal
subgenre: doom-metal
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
kick      : | 8...'..6.'..6.'.... |9|
snare     : | ....'....'8...'6... |.|
hatClosed : | 5.3.'4.3.'4.3.'.... |.|
tomHigh   : | ....'....'....'.6.. |.|
tomLow    : | ....'....'....'..7. |.|
crash     : | ....'....'....'.... |9|
```
Holds the groove through beat 3, then a slow snare, high tom and floor tom descent in beat 4, landing on kick and crash.

```pattern
style: doom-metal
card: Metal/Drums/doom-metal
genre: Metal
subgenre: doom-metal
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
progression: | Em | Em | C | C | Em | Em | C | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick      : | 8...'..6.'..6.'.... | 8...'..6.'..6.'.... | 8...'..6.'..6.'..6. | 8...'..6.'..6.'.... | 8...'..6.'..6.'.... | 8...'..6.'..6.'.... | 8...'..6.'..6.'..6. | 8...'..6.'..6.'...9 |
snare     : | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'5... | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'.... | ....'....'8.8.'8... |
hatClosed : | 5.3.'4.3.'4.3.'4.3. | 5.3.'4.3.'4.3.'4.3. | 5.3.'4.3.'4.3.'4.3. | 5.3.'4.3.'4.3.'..3. | 5.3.'4.3.'4.3.'4.3. | 5.3.'4.3.'4.3.'4.3. | 5.3.'4.3.'4.3.'4.3. | 5.3.'4.3.'4.3.'.... |
hatOpen   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.5.. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.5.. | ....'....'....'.... |
tomHigh   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.8.. |
tomMid    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.6.. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'...7'.... |
tomLow    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..6. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..8. |
```
Bars 1, 2, 5 and 6 hold the half-time anchor; bar 3 adds a kick and an open hat at the phrase end (2 steps); bar 4 replaces the last three steps with a snare and tom descent; bar 7 repeats the bar 3 lift; bar 8 runs a 6-step snare and tom fill into the next section.

```pattern
style: doom-metal
card: Metal/Drums/doom-metal
genre: Metal
subgenre: doom-metal
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 54-68
progression: | Em | C | G | D | Em | C | D | Em |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick     : | 9...'6.7.'..7.'6... | 9...'6.7.'..7.'6... | 9...'6.7.'..7.'6..7 | 9...'6.7.'..7.'6..8 | 9...'6.7.'..7.'6... | 9...'6.7.'..7.'6... | 9...'6.7.'..7.'6..7 | 9...'6.7.'..7.'6..9 |
snare    : | ....'....'9...'..6. | ....'....'9...'..6. | ....'....'9...'..6. | ....'....'9...'7.6. | ....'....'9...'..6. | ....'....'9...'..6. | ....'....'9...'..6. | ....'....'9.8.'8... |
hatOpen  : | ....'....'....'.5.. | ....'....'....'.5.. | ....'....'....'.5.. | ....'....'....'.... | ....'....'....'.5.. | ....'....'....'.5.. | ....'....'....'.5.. | ....'....'....'.... |
crash    : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
ride     : | 6.3.'3.3.'4.3.'3.3. | 6.3.'3.3.'4.3.'3.3. | 6.3.'3.3.'4.3.'3.3. | 6.3.'3.3.'4.3.'..3. | 6.3.'3.3.'4.3.'3.3. | 6.3.'3.3.'4.3.'3.3. | 6.3.'3.3.'4.3.'3.3. | 6.3.'3.3.'4.3.'.... |
tomHigh  : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.6.. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.8.. |
tomMid   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'...8'.... |
tomLow   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..8. |
rideBell : | ....'....'....'.... | ....'....'....'.... | ....'.5..'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'.5..'....'.... | ....'....'....'.... |
```
Chorus8 lifts over verse8 with a bar-1 crash, a ride wash, a heavier kick and a snare answer on the 'and' of 4; bar 3 adds a ride-bell lift and a 16th kick (2 steps), bar 4 turns the last group into a fill, bar 7 repeats the lift, bar 8 lands a 6-step fill.

## 2. sludge

```pattern
style: sludge
card: Metal/Drums/sludge
genre: Metal
subgenre: sludge
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
kick  : | 8...'.6..'..7.'.... |
snare : | ....'7...'....'8... |
ride  : | 5.3.'4.3.'5.3.'4.3. |
china : | ....'....'7...'.... |
```
Loose sludge anchor: kick follows the chugs on beat 1, the 'e' of 2 and the 'and' of 3, snare cracks on 2 and 4, and ride wash with a china accent on beat 3.

```pattern
style: sludge
card: Metal/Drums/sludge
genre: Metal
subgenre: sludge
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
kick  : | 8...'.6..'..7.'..6. |
snare : | ....'7...'....'8... |
ride  : | 5.3.'4.3.'5.3.'4.3. |
china : | ....'.6..'7...'.... |
```
Varies grooveA in 2 steps: adds a kick on the 'and' of 4 and a china bark on the 'and' of 2.

```pattern
style: sludge
card: Metal/Drums/sludge
genre: Metal
subgenre: sludge
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-86
kick    : | 8...'.6..'..7.'...6 |9|
snare   : | ....'7...'....'8... |.|
ride    : | 5.3.'4.3.'5.3.'4... |.|
china   : | ....'....'7...'.... |.|
tomHigh : | ....'....'....'.7.. |.|
tomLow  : | ....'....'....'..7. |.|
crash   : | ....'....'....'.... |9|
```
Keeps the ride wash through beat 3, adds a high to low tom drop in beat 4 and a kick pickup, landing on kick and crash.

## 3. thrash

```pattern
style: thrash
card: Metal/Drums/thrash
genre: Metal
subgenre: thrash
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
kick      : | 9...'....'8.7.'..7. |
snare     : | ....'9...'....'9... |
hatClosed : | 5.4.'4.4.'5.4.'4.4. |
```
Thrash anchor: hard kick on beat 1 and beat 3 with a 16th pickup after beat 3, snare on 2 and 4, even 8th closed hats.

```pattern
style: thrash
card: Metal/Drums/thrash
genre: Metal
subgenre: thrash
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
kick      : | 9.6.'..6.'8.7.'..7. |
snare     : | ....'9...'....'9... |
hatClosed : | 5.4.'4.4.'5.4.'4.4. |
```
Varies grooveA in 2 steps: adds 16th kick pickups on the 'a' of 1 and the 'e' of 2 for the gallop push.

```pattern
style: thrash
card: Metal/Drums/thrash
genre: Metal
subgenre: thrash
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-210
kick      : | 9...'....'8.7.'...7 |9|
snare     : | ....'9...'....'96.. |.|
hatClosed : | 5.4.'4.4.'5.4.'.... |.|
tomHigh   : | ....'....'....'..7. |.|
tomLow    : | ....'....'....'...8 |.|
crash     : | ....'....'....'.... |9|
```
Holds the groove through beat 3, then a snare, high tom and floor tom 16th run in beat 4, landing on kick and crash.

## 4. death-metal

```pattern
style: death-metal
card: Metal/Drums/death-metal
genre: Metal
subgenre: death-metal
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
kick  : | 9.6.'7.6.'8.6.'7.6. |
snare : | ....'9...'....'9... |
ride  : | 4.3.'4.3.'4.3.'4.3. |
```
Double-kick death metal anchor: 8th kick under a tremolo riff, snare on 2 and 4, ride ticking the 8ths.

```pattern
style: death-metal
card: Metal/Drums/death-metal
genre: Metal
subgenre: death-metal
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
kick  : | 9.6.'7.6.'8.6.'7.67 |
snare : | ....'9...'....'9.6. |
ride  : | 4.3.'4.3.'4.3.'4.3. |
```
Varies grooveA in 2 steps: adds a 16th kick on the 'a' of 4 and a snare pickup on the 'and' of 4.

```pattern
style: death-metal
card: Metal/Drums/death-metal
genre: Metal
subgenre: death-metal
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 190-244
kick    : | 9.6.'7.6.'8.6.'...9 |9|
snare   : | ....'9...'....'8... |.|
ride    : | 4.3.'4.3.'4.3.'.... |.|
tomHigh : | ....'....'....'.8.. |.|
tomMid  : | ....'....'....'..8. |.|
tomLow  : | ....'....'....'...8 |.|
crash   : | ....'....'....'.... |9|
```
Double kick through beat 3, then a snare and three-tom 16th descent in beat 4, landing on kick and crash.

## 5. black-metal

```pattern
style: black-metal
card: Metal/Drums/black-metal
genre: Metal
subgenre: black-metal
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
kick  : | 9.7.'8.7.'8.7.'8.7. |
snare : | .6.6'.6.7'.6.6'.7.6 |
ride  : | 3.3.'3.3.'3.3.'3.3. |
```
One-foot black metal blast: 8th kick on the beat, snare on every offbeat eighth, ride washing the same 8ths.

```pattern
style: black-metal
card: Metal/Drums/black-metal
genre: Metal
subgenre: black-metal
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
kick   : | 9.7.'8.7.'8.7.'8.7. |
snare  : | .6.6'.6.7'.6.6'.7.. |
ride   : | 3.3.'3.3.'3.3.'3.3. |
china  : | ....'....'6...'.... |
tomMid : | ....'....'....'...6 |
```
Varies grooveA in 2 steps: adds a china crash on beat 3 and replaces the last offbeat snare with a mid tom.

```pattern
style: black-metal
card: Metal/Drums/black-metal
genre: Metal
subgenre: black-metal
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-212
kick    : | 9.7.'8.7.'8.7.'.... |9|
snare   : | .6.6'.6.7'.6.6'...8 |.|
ride    : | 3.3.'3.3.'3.3.'.... |.|
tomHigh : | ....'....'....'7... |.|
tomMid  : | ....'....'....'.7.. |.|
tomLow  : | ....'....'....'..8. |.|
crash   : | ....'....'....'.... |9|
```
Blast through beat 3, then a high, mid and floor tom run in beat 4 with a last snare, landing on kick and crash.

## 6. power-metal

```pattern
style: power-metal
card: Metal/Drums/power-metal
genre: Metal
subgenre: power-metal
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
kick      : | 976.'7.6.'876.'7.6. |
snare     : | ....'9...'....'9... |
hatClosed : | 5.4.'5.4.'5.4.'4.4. |
```
Power metal gallop anchor: kick plays a 16th push into beats 1 and 3, snare is bright on 2 and 4, hats ride the 8ths.

```pattern
style: power-metal
card: Metal/Drums/power-metal
genre: Metal
subgenre: power-metal
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
kick      : | 976.'7.6.'876.'7.67 |
snare     : | ....'9...'....'9... |
hatClosed : | 5.4.'5.4.'5.4.'4.4. |
tomHigh   : | ....'....'....'.6.. |
```
Varies grooveA in 2 steps: adds a 16th kick on the 'a' of 4 and a high tom pickup before it.

```pattern
style: power-metal
card: Metal/Drums/power-metal
genre: Metal
subgenre: power-metal
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-188
kick      : | 976.'7.6.'876.'7... |9|
snare     : | ....'9...'....'9... |.|
hatClosed : | 5.4.'5.4.'5.4.'.... |.|
tomHigh   : | ....'....'....'.7.. |.|
tomMid    : | ....'....'....'..7. |.|
tomLow    : | ....'....'....'...8 |.|
crash     : | ....'....'....'.... |9|
```
Gallop through beat 3, then a three-tom 16th cascade in beat 4 under a kick, landing on kick and crash.

## 7. metalcore

```pattern
style: metalcore
card: Metal/Drums/metalcore
genre: Metal
subgenre: metalcore
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
kick      : | 9.6.'..7.'8.6.'..7. |
snare     : | ....'9...'....'9... |
hatClosed : | 5.4.'5.4.'5.4.'4.4. |
china     : | 7...'....'....'.... |
```
Metalcore verse anchor: 16th chug kicks with a china accent on bar 1, hard snare on 2 and 4, tight 8th hats.

```pattern
style: metalcore
card: Metal/Drums/metalcore
genre: Metal
subgenre: metalcore
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
kick      : | 9.6.'..7.'8.6.'.67. |
snare     : | ....'9...'....'9... |
hatClosed : | 5.4.'5.4.'5.4.'4.4. |
china     : | 7...'....'..6.'.... |
```
Varies grooveA in 2 steps: adds a china accent on the 'and' of 3 and a 16th kick before the backbeat.

```pattern
style: metalcore
card: Metal/Drums/metalcore
genre: Metal
subgenre: metalcore
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-190
kick      : | 9.6.'..7.'8.6.'.... |9|
snare     : | ....'9...'....'9... |.|
hatClosed : | 5.4.'5.4.'5.4.'.... |.|
china     : | 7...'....'....'.... |.|
tomHigh   : | ....'....'....'.7.. |.|
tomLow    : | ....'....'....'..8. |.|
crash     : | ....'....'....'.... |9|
```
Chugs through beat 3, then a high to floor tom drop in beat 4, landing on kick and crash.

## 8. djent

```pattern
style: djent
card: Metal/Drums/djent
genre: Metal
subgenre: djent
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
kick      : | 9..7'..6.'.7..'8..6 |
snare     : | ....'....'9...'.... |
hatClosed : | 4.3.'3.3.'4.3.'3.3. |
```
Djent 3+3+3+3+4 anchor: kick marks the displaced 16th groups, snare sits on beat 3, hats stay sparse.

```pattern
style: djent
card: Metal/Drums/djent
genre: Metal
subgenre: djent
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
kick       : | 9..7'..6.'.7..'8.66 |
snare      : | ....'....'9...'.... |
hatClosed  : | 4.3.'3.3.'4.3.'3.3. |
snareGhost : | ....'....'....'.2.. |
```
Varies grooveA in 2 steps: adds a ghost snare on the 'e' of 4 and a kick on the 'and' of 4.

```pattern
style: djent
card: Metal/Drums/djent
genre: Metal
subgenre: djent
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-150
kick      : | 9..7'..6.'.7..'.... |9|
snare     : | ....'....'9...'.... |.|
hatClosed : | 4.3.'3.3.'4.3.'.... |.|
tomHigh   : | ....'....'....'.7.. |.|
tomLow    : | ....'....'....'..8. |.|
crash     : | ....'....'....'.... |9|
```
Keeps the displaced kick through beat 3, then a high to low tom pair in beat 4, landing on kick and crash.

## 9. nu-metal

```pattern
style: nu-metal
card: Metal/Drums/nu-metal
genre: Metal
subgenre: nu-metal
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
kick      : | 9..6'...7'..6.'..7. |
snare     : | ....'9...'....'9... |
hatClosed : | 4.3.'4.3.'4.3.'4.3. |
hatOpen   : | ....'....'....'.5.. |
```
Nu-metal anchor: syncopated drop-tuned kick on 1, the 'a' of 1, the 'a' of 2, the 'and' of 3 and the 'and' of 4, snare on 2 and 4, an open hat on the 'a' of 4.

```pattern
style: nu-metal
card: Metal/Drums/nu-metal
genre: Metal
subgenre: nu-metal
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
kick      : | 9..6'...7'..66'..7. |
snare     : | ....'9...'....'9... |
hatClosed : | 4.3.'4.3.'4.3.'4.3. |
hatOpen   : | ....'....'....'.5.. |
sideStick : | ....'....'....'...4 |
```
Varies grooveA in 2 steps: adds a kick on the 'a' of 3 and a side-stick answer on the last 16th.

```pattern
style: nu-metal
card: Metal/Drums/nu-metal
genre: Metal
subgenre: nu-metal
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-106
kick      : | 9..6'...7'..6.'.... |9|
snare     : | ....'9...'....'9... |.|
hatClosed : | 4.3.'4.3.'4.3.'.... |.|
hatOpen   : | ....'....'....'.... |.|
tomHigh   : | ....'....'....'.7.. |.|
tomMid    : | ....'....'....'..7. |.|
tomLow    : | ....'....'....'...8 |.|
crash     : | ....'....'....'.... |9|
```
Keeps the syncopated kick through beat 3, then a tom drop where the open hat was in beat 4, landing on kick and crash.

## 10. prog-metal-7-8

```pattern
style: prog-metal-7-8
card: Metal/Drums/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: grooveA
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
kick      : | 9.6.'7...'8..7.. |
snare     : | ....'9...'...8.. |
hatClosed : | 5.4.'5.4.'5.4.4. |
```
7/8 anchor in 4+4+6: kick marks the three groups, snare lands on beat 2 and on the fourth 16th of the 6-group, hats keep the 8th pulse.

```pattern
style: prog-metal-7-8
card: Metal/Drums/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: grooveB
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
kick      : | 9.6.'7...'8..7.6 |
snare     : | ....'9...'...8.. |
hatClosed : | 5.4.'5.4.'5.4.4. |
tomHigh   : | ....'....'..6... |
```
Varies grooveA in 2 steps: adds a kick on the last 16th of the 6-group and a high tom before it.

```pattern
style: prog-metal-7-8
card: Metal/Drums/prog-metal-7-8
genre: Metal
subgenre: prog-metal-7-8
part: fill1Bar
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 104-142
kick      : | 9.6.'7...'8..... |9|
snare     : | ....'9...'.....8 |.|
hatClosed : | 5.4.'5.4.'...... |.|
tomHigh   : | ....'....'..7... |.|
tomMid    : | ....'....'...7.. |.|
tomLow    : | ....'....'....8. |.|
crash     : | ....'....'...... |9|
```
Keeps the 4+4 opening, then fills the whole 6-group with snare and three toms, landing on kick and crash.

## 11. prog-metal-11-8

```pattern
style: prog-metal-11-8
card: Metal/Drums/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: grooveA
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
kick      : | 9..6'7...'8..7..'7...'9..6 |
snare     : | ....'8...'......'9...'.... |
hatClosed : | 5.4.'4.4.'5.4.4.'4.5.'4.4. |
```
11/8 anchor in 4+4+6+4+4: kick marks all five groups, snare lands on the start of the second and fourth groups, hats keep the pulse.

```pattern
style: prog-metal-11-8
card: Metal/Drums/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: grooveB
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
kick      : | 9..6'7...'8.67..'7...'9..6 |
snare     : | ....'8...'......'9...'.... |
hatClosed : | 5.4.'4.4.'5.4.4.'4.5.'4.4. |
china     : | ....'....'......'....'6... |
```
Varies grooveA in 2 steps: adds a kick inside the 6-group and a china accent on the fifth group.

```pattern
style: prog-metal-11-8
card: Metal/Drums/prog-metal-11-8
genre: Metal
subgenre: prog-metal-11-8
part: fill1Bar
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 92-136
kick      : | 9..6'7...'8..7..'7...'.... |9|
snare     : | ....'8...'......'9...'...8 |.|
hatClosed : | 5.4.'4.4.'5.4.4.'4.5.'.... |.|
china     : | ....'....'......'....'.... |.|
tomHigh   : | ....'....'......'....'8... |.|
tomMid    : | ....'....'......'....'.8.. |.|
tomLow    : | ....'....'......'....'..8. |.|
crash     : | ....'....'......'....'.... |9|
```
Plays the five groups, then fills the last 4-group with three toms and a snare, landing on kick and crash.

## 12. prog-metal-13-8

```pattern
style: prog-metal-13-8
card: Metal/Drums/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: grooveA
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
kick      : | 9..6..'7...8.'6.....'9..7..6. |
snare     : | ......'9.....'......'8....... |
hatClosed : | 5.4.5.'4.5.4.'5.4.5.'4.5.4.4. |
```
13/8 anchor in 6+6+6+8: kick marks each group, snare lands on the start of the second and fourth groups, hats hold the 8th pulse.

```pattern
style: prog-metal-13-8
card: Metal/Drums/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: grooveB
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
kick      : | 9..6..'7...8.'6.....'9..7..66 |
snare     : | ......'9.....'......'8....... |
hatClosed : | 5.4.5.'4.5.4.'5.4.5.'4.5.4.4. |
tomMid    : | ......'......'....6.'........ |
```
Varies grooveA in 2 steps: adds a mid tom before the last group and a kick on the final 16th.

```pattern
style: prog-metal-13-8
card: Metal/Drums/prog-metal-13-8
genre: Metal
subgenre: prog-metal-13-8
part: fill1Bar
meter: 13/8
grouping: 6+6+6+8
grid: 16th
tempo: 92-136
kick      : | 9..6..'7...8.'6.....'........ |9|
snare     : | ......'9.....'......'...8.... |.|
hatClosed : | 5.4.5.'4.5.4.'5.4.5.'........ |.|
tomHigh   : | ......'......'......'8....... |.|
tomMid    : | ......'......'......'.8...... |.|
tomLow    : | ......'......'......'..8..... |.|
crash     : | ......'......'......'........ |9|
```
Holds the first three groups, then fills the first half of the 8-step last group with snare and toms, landing on kick and crash.
