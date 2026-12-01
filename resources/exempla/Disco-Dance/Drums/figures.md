# Disco-Dance / Drums: Pattern Figures

Structure-only idiomatic drum figures for all seven Disco-Dance styles. Real timing and velocity feel come from recorded performances (see `_datasets/`); these blocks carry rhythm, placement and lane choice only.

## 1. disco (Kantus id: `disco`)

```pattern
style: disco
card: Disco-Dance/Drums/disco
genre: Disco-Dance
subgenre: disco
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
kick      : | 9...'8...'9...'8... |
snare     : | ....'8...'....'8... |
hatPedal  : | 5...'4...'5...'4... |
hatOpen   : | ..6.'..6.'..6.'..6. |
```
The plain disco loop: kick on every quarter, snare on 2 and 4, the foot closing the hats on the beat and the hand opening them on every offbeat.

```pattern
style: disco
card: Disco-Dance/Drums/disco
genre: Disco-Dance
subgenre: disco
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
kick       : | 9...'8...'9..6'8... |
snare      : | ....'8...'....'8... |
snareGhost : | ....'....'....'.2.. |
hatPedal   : | 5...'4...'5...'4... |
hatOpen    : | ..6.'..6.'..6.'..6. |
```
Varies grooveA in 2 steps: adds a 16th kick on the 'a' of 3 and a ghost snare on the 'e' of 4.

```pattern
style: disco
card: Disco-Dance/Drums/disco
genre: Disco-Dance
subgenre: disco
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
kick      : | 9...'8...'9...'.... |9|
snare     : | ....'8...'8.7.'6.78 |.|
tomHigh   : | ....'....'....'.6.. |.|
hatPedal  : | 5...'4...'....'.... |.|
hatOpen   : | ..6.'..6.'....'.... |.|
crash     : | ....'....'....'.... |9|
```
Holds the groove through beat 3, then plays a 2-beat snare and tom pickup and lands on kick plus crash.

```pattern
style: disco
card: Disco-Dance/Drums/disco
genre: Disco-Dance
subgenre: disco
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Dm9 | Am7 | Dm9 | Fmaj7 | G7 | Am7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash      : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick       : | 9...'8...'9...'8... | 9...'8...'9...'8... | 9...'8...'9..6'8... | 9...'8...'9...'8... | 9...'8...'9...'8... | 9...'8...'9...'8... | 9...'8...'9..6'8... | 9...'8...'9...'.... |
snare      : | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8.78 | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'..6.'7.88 |
snareGhost : | ....'....'....'.... | ....'....'....'.... | ....'.2..'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.2.. | ....'....'....'.... |
hatPedal   : | 5...'4...'5...'4... | 5...'4...'5...'4... | 5...'4...'5...'4... | 5...'4...'5...'4... | 5...'4...'5...'4... | 5...'4...'5...'4... | 5...'4...'5...'4... | 5...'4...'....'.... |
hatOpen    : | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'....'.... |
```
Bars 1, 2, 5 and 6 hold the plain disco loop; bar 3 adds a ghost snare on the 'e' of 2 and a 16th kick on the 'a' of 3 (2 steps); bar 4 turns in its last beat with a snare 7-8 (2 steps); bar 7 repeats the 16th kick and moves the ghost to the 'e' of 4 (2 steps); bar 8 drops the hats and fills across beats 3 and 4 with snare and high tom into the chorus.

```pattern
style: disco
card: Disco-Dance/Drums/disco
genre: Disco-Dance
subgenre: disco
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Fmaj7 | Cmaj7 | G7 | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash      : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick       : | 9...'9...'9...'9... | 9...'9...'9...'9... | 9...'9...'9..6'9... | 9...'9...'9...'9... | 9...'9...'9...'9... | 9...'9...'9...'9... | 9...'9...'9..6'9... | 9...'9...'9...'.... |
snare      : | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9.78 | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'..7.'7.88 |
snareGhost : | ....'....'....'.... | ....'....'....'.... | ....'.2..'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.2.. | ....'....'....'.... |
hatPedal   : | 5...'5...'5...'5... | 5...'5...'5...'5... | 5...'5...'5...'5... | 5...'5...'5...'5... | 5...'5...'5...'5... | 5...'5...'5...'5... | 5...'5...'5...'5... | 5...'5...'....'.... |
hatClosed  : | .4.4'.4.4'.4.4'.4.4 | .4.4'.4.4'.4.4'.4.4 | .4.4'.4.4'.4.4'.4.4 | .4.4'.4.4'.4.4'.4.4 | .4.4'.4.4'.4.4'.4.4 | .4.4'.4.4'.4.4'.4.4 | .4.4'.4.4'.4.4'.4.4 | .4.4'.4.4'....'.... |
hatOpen    : | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'....'.... |
```
Chorus8 lifts over verse8 with a harder kick on every quarter, a louder snare, 16th closed hats between the foot chick and the open hat, and a crash on bar 1; bar 3 adds the ghost and the 16th kick (2 steps), bar 4 turns in its last beat (2 steps), bar 7 repeats the change (2 steps), and bar 8 fills across beats 3 and 4 with snare and high tom.

## 2. philly-disco

```pattern
style: philly-disco
card: Disco-Dance/Drums/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
kick       : | 8...'7...'8...'7... |
snare      : | ....'8...'....'8... |
snareGhost : | ..2.'....'..2.'.... |
hatClosed  : | .4.3'.4.3'.4.3'.4.3 |
hatOpen    : | ..5.'..5.'..5.'..5. |
```
The Philly loop: a softer kick, a fat backbeat with light ghosts, and a busy hat wash with an open lift on every offbeat.

```pattern
style: philly-disco
card: Disco-Dance/Drums/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
kick       : | 8...'7...'8..6'7... |
snare      : | ....'8...'....'8... |
snareGhost : | ..2.'....'..2.'.2.. |
hatClosed  : | .4.3'.4.3'.4.3'.4.3 |
hatOpen    : | ..5.'..5.'..5.'..5. |
```
Varies grooveA in 2 steps: adds a light kick on the 'a' of 3 and a ghost snare on the 'e' of 4.

```pattern
style: philly-disco
card: Disco-Dance/Drums/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
kick      : | 8...'7...'8...'.... |9|
snare     : | ....'8...'..6.'7.88 |.|
tomMid    : | ....'....'....'.6.. |.|
hatClosed : | .4.3'.4.3'....'.... |.|
hatOpen   : | ..5.'..5.'....'.... |.|
crash     : | ....'....'....'.... |7|
```
Holds the soft four through beat 3, plays a snare and mid-tom cascade in the last two beats and lands on kick plus crash.

## 3. hi-nrg

```pattern
style: hi-nrg
card: Disco-Dance/Drums/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
kick      : | 9...'9...'9...'9... |
snare     : | ....'8...'....'8... |
clap      : | ....'7...'....'7... |
hatPedal  : | 5...'5...'5...'5... |
hatClosed : | .5.4'.5.4'.5.4'.5.4 |
hatOpen   : | ..7.'..7.'..7.'..7. |
```
Machine-tight hi-NRG loop: hard four, snare and clap on 2 and 4, a foot chick on the beat and 16th hats with the open hat on every offbeat.

```pattern
style: hi-nrg
card: Disco-Dance/Drums/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
kick      : | 9...'9...'9..6'9... |
snare     : | ....'8...'....'8... |
clap      : | ....'7...'....'7.7. |
hatPedal  : | 5...'5...'5...'5... |
hatClosed : | .5.4'.5.4'.5.4'.5.4 |
hatOpen   : | ..7.'..7.'..7.'..7. |
```
Varies grooveA in 2 steps: adds a 16th kick on the 'a' of 3 and a clap pickup on the 'and' of 4.

```pattern
style: hi-nrg
card: Disco-Dance/Drums/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
kick      : | 9...'9...'9...'.... |9|
snare     : | ....'8...'..7.'7.88 |.|
tomHigh   : | ....'....'....'.6.. |.|
hatPedal  : | 5...'5...'....'.... |.|
hatClosed : | .5.4'.5.4'....'.... |.|
hatOpen   : | ..7.'..7.'....'.... |.|
crash     : | ....'....'....'.... |9|
```
Cuts the hats at beat 3, runs a machine snare and tom fill in the last two beats and lands on kick plus crash.

## 4. italo-disco

```pattern
style: italo-disco
card: Disco-Dance/Drums/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
kick      : | 9...'8...'9...'8... |
snare     : | ....'8...'....'8... |
clap      : | ....'7...'....'7... |
tomMid    : | ....'....'....'..6. |
hatPedal  : | 5...'5...'5...'5... |
hatOpen   : | ..6.'..6.'..6.'..6. |
```
Drum-machine Italo loop: plain four, gated snare with clap, eighth hats with an open lift, and one electronic tom on the 'and' of 4.

```pattern
style: italo-disco
card: Disco-Dance/Drums/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
kick      : | 9...'8...'9..6'8... |
snare     : | ....'8...'....'8... |
clap      : | ....'7...'....'7... |
tomHigh   : | ....'....'....'..7. |
hatPedal  : | 5...'5...'5...'5... |
hatOpen   : | ..6.'..6.'..6.'..6. |
```
Varies grooveA in 2 steps: adds a 16th kick on the 'a' of 3 and moves the electronic tom from the mid tom to the high tom.

```pattern
style: italo-disco
card: Disco-Dance/Drums/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
kick      : | 9...'8...'9...'.... |9|
snare     : | ....'8...'8.7.'6.78 |.|
tomMid    : | ....'....'....'..7. |.|
tomHigh   : | ....'....'....'.6.. |.|
hatPedal  : | 5...'5...'....'.... |.|
hatOpen   : | ..6.'..6.'....'.... |.|
crash     : | ....'....'....'.... |9|
```
Holds through beat 3, then a descending electronic tom run and a gated snare fill land on kick plus crash.

## 5. eurodance

```pattern
style: eurodance
card: Disco-Dance/Drums/eurodance
genre: Disco-Dance
subgenre: eurodance
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
kick       : | 9...'9...'9...'9... |
snare      : | ....'7...'....'7... |
clap       : | ....'8...'....'8... |
hatPedal   : | 4...'4...'4...'4... |
hatOpen    : | ..6.'..6.'..6.'..6. |
tambourine : | ..5.'..5.'..5.'..5. |
```
Eurodance loop: dry four, snare and clap on 2 and 4, foot chicks on the beat with open hats and a tambourine on the offbeats.

```pattern
style: eurodance
card: Disco-Dance/Drums/eurodance
genre: Disco-Dance
subgenre: eurodance
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
kick       : | 9...'9...'9...'9..6 |
snare      : | ....'7...'....'7... |
clap       : | ....'8...'.8..'8... |
hatPedal   : | 4...'4...'4...'4... |
hatOpen    : | ..6.'..6.'..6.'..6. |
tambourine : | ..5.'..5.'..5.'..5. |
```
Varies grooveA in 2 steps: adds a clap on the 'e' of 3 and a 16th kick on the 'a' of 4.

```pattern
style: eurodance
card: Disco-Dance/Drums/eurodance
genre: Disco-Dance
subgenre: eurodance
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
kick      : | 9...'9...'9...'.... |9|
snare     : | ....'7...'..6.'7.8. |.|
clap      : | ....'8...'....'7.88 |.|
hatPedal  : | 4...'4...'....'.... |.|
hatOpen   : | ..6.'..6.'....'.... |.|
crash     : | ....'....'....'.... |9|
```
A clap and snare build across beats 3 and 4 with the hats cut, landing on kick plus crash.

## 6. nu-disco

```pattern
style: nu-disco
card: Disco-Dance/Drums/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
kick       : | 9...'8...'9...'8... |
snare      : | ....'8...'....'8... |
snareGhost : | ..3.'....'....'..2. |
hatClosed  : | .5.4'.5.4'.5.4'.5.4 |
hatOpen    : | ..6.'..6.'..6.'..6. |
```
Live-feel nu-disco loop: a warm four, ghost notes around the backbeat, and 16th hats that move between closed and open.

```pattern
style: nu-disco
card: Disco-Dance/Drums/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
kick       : | 9...'8...'9..6'8... |
snare      : | ....'8...'....'8... |
snareGhost : | ..3.'..2.'....'..2. |
hatClosed  : | .5.4'.5.4'.5.4'.5.4 |
hatOpen    : | ..6.'..6.'..6.'..6. |
```
Varies grooveA in 2 steps: adds a 16th kick on the 'a' of 3 and a second ghost snare on the 'e' of 3.

```pattern
style: nu-disco
card: Disco-Dance/Drums/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
kick      : | 9...'8...'9...'.... |9|
snare     : | ....'8...'..6.'7.88 |.|
tomHigh   : | ....'....'....'.6.. |.|
tomLow    : | ....'....'....'..7. |.|
hatClosed : | .5.4'.5.4'....'.... |.|
hatOpen   : | ..6.'..6.'....'.... |.|
crash     : | ....'....'....'.... |8|
```
A live snare and tom fill across the last two beats, with the hats cut at beat 3, landing on kick plus crash.

## 7. french-touch

```pattern
style: french-touch
card: Disco-Dance/Drums/french-touch
genre: Disco-Dance
subgenre: french-touch
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
kick      : | 9...'9...'9...'9... |
snare     : | ....'8...'....'8... |
clap      : | ....'8...'....'8... |
hatClosed : | .4.3'.4.3'.4.3'.4.3 |
hatOpen   : | ..6.'..6.'..6.'..6. |
```
A filtered loop: dry four, snare and clap together on 2 and 4, and 16th hats with an open hat on every offbeat.

```pattern
style: french-touch
card: Disco-Dance/Drums/french-touch
genre: Disco-Dance
subgenre: french-touch
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
kick       : | 9...'9...'9..6'9... |
snare      : | ....'8...'....'8... |
snareGhost : | ....'....'.2..'.... |
clap       : | ....'8...'....'8... |
hatClosed  : | .4.3'.4.3'.4.3'.4.3 |
hatOpen    : | ..6.'..6.'..6.'..6. |
```
Varies grooveA in 2 steps: adds a 16th kick on the 'a' of 3 and a sampled ghost snare on the 'e' of 3.

```pattern
style: french-touch
card: Disco-Dance/Drums/french-touch
genre: Disco-Dance
subgenre: french-touch
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
kick      : | 9...'9...'9...'.... |9|
snare     : | ....'8...'....'6.8. |.|
hatClosed : | .4.3'.4.3'....'.... |.|
hatOpen   : | ..6.'..6.'....'.... |.|
crash     : | ....'....'....'.... |9|
```
The loop is cut at beat 3 and two snare hits in the last beat hand back to the downbeat on kick plus crash.
