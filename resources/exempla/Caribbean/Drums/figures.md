# Caribbean / Drums: Pattern Figures

Structure-only idiomatic drum figures for all ten Caribbean styles. Real timing and velocity curves are measured separately from real-player recordings (see `_datasets/`). One-drop, rockers and steppers are separated by where the kick falls, not by tempo alone.

## 1. ska

```pattern
style: ska
card: Caribbean/Drums/ska
genre: Caribbean
subgenre: ska
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
kick          : | 8...'....'8...'.... |
snare         : | ....'7...'....'7... |
hatClosed     : | 5.5.'5.5.'5.5.'5.5. |
snareGhost    : | ..2.'....'..2.'.... |
```
Fast ska anchor: kick on 1 and 3, snare on 2 and 4, closed hats in 8ths, and a ghost 16th on the 'a' of 1 and the 'a' of 3. The offbeat 8ths are left to the guitar and keys.

```pattern
style: ska
card: Caribbean/Drums/ska
genre: Caribbean
subgenre: ska
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
kick          : | 8...'....'8...'..7. |
snare         : | ....'7...'....'7... |
hatClosed     : | 5.5.'5.5.'5.5.'5... |
hatOpen       : | ....'....'....'..6. |
snareGhost    : | ..2.'....'..2.'.... |
```
Varies grooveA in 2 steps: a kick pickup on the 'a' of 4, and the last closed hat opens on the 'and' of 4.

```pattern
style: ska
card: Caribbean/Drums/ska
genre: Caribbean
subgenre: ska
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
kick          : | 8...'....'8...'.... | 9 |
snare         : | ....'7...'....'7.78 | . |
tomHigh       : | ....'....'....'..6. | . |
hatClosed     : | 5.5.'5.5.'5.5.'.... | . |
crash         : | ....'....'....'.... | 9 |
```
Keeps the march through beat 3 and plays a one-beat snare and high-tom figure on beat 4, landing on kick and crash.

```pattern
style: ska
card: Caribbean/Drums/ska
genre: Caribbean
subgenre: ska
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-165
progression: | Am | G | F | E7 | Am | G | F | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick          : | 8...'....'8...'.... | 8...'....'8...'.... | 8...'....'8...'...6 | 8...'....'8...'.... | 8...'....'8...'.... | 8...'....'8...'.... | 8...'....'8...'..7. | 8...'....'....'..8. |
snare         : | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8..8 | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'88.. | ....'8...'7.7.'8... |
hatClosed     : | 5.5.'5.5.'5.5.'5.5. | 5.5.'5.5.'5.5.'5.5. | 5.5.'5.5.'5.5.'5.5. | 5.5.'5.5.'5.5.'5... | 5.5.'5.5.'5.5.'5.5. | 5.5.'5.5.'5.5.'5.5. | 5.5.'5.5.'5.5.'5.5. | 5.5.'5.5.'5...'.... |
snareGhost    : | ..2.'....'..2.'.... | ..2.'....'..2.'.... | ..2.'....'..2.'.2.. | ..2.'....'..2.'.... | ..2.'....'..2.'.... | ..2.'....'..2.'.... | ..2.'....'..2.'.... | ..2.'....'....'.... |
tomHigh       : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..6. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..6.'..6. |
tomMid        : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.7.. |
```
Bars 1, 2, 5 and 6 hold the ska march with a ghost on the 'a' of 1 and 3; bar 3 adds a kick pickup and a ghost on the 'a' of 4 (2 steps); bar 4 answers with a one-beat snare and tom figure; bar 7 adds a kick and snare pickup on the 'a' of 4 (2 steps); bar 8 opens into a two-beat snare and tom fill into the chorus.

```pattern
style: ska
card: Caribbean/Drums/ska
genre: Caribbean
subgenre: ska
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-165
progression: | C | Am | F | G | C | Am | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash         : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick          : | 9...'..8.'9...'.... | 9...'..8.'9...'.... | 9...'..8.'9...'...6 | 9...'..8.'9...'.... | 9...'..8.'9...'.... | 9...'..8.'9...'.... | 9...'..8.'9...'..7. | 9...'..8.'....'..8. |
snare         : | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9.98 | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'98.. | ....'9...'7.8.'8... |
hatClosed     : | 7...'7...'7...'7... | 7...'7...'7...'7... | 7...'7...'7...'7... | 7...'7...'7...'7... | 7...'7...'7...'7... | 7...'7...'7...'7... | 7...'7...'7...'7... | 7...'7...'....'.... |
hatOpen       : | ..8.'..9.'..8.'..9. | ..8.'..9.'..8.'..9. | ..8.'..9.'..8.'..8. | ..8.'..9.'..8.'.... | ..8.'..9.'..8.'..9. | ..8.'..9.'..8.'..9. | ..8.'..9.'..8.'..9. | ..8.'..9.'....'.... |
tomHigh       : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..7.'..9. |
tomMid        : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.8.. |
```
Chorus lifts over verse8 with a bar-1 crash only, a louder four-on-the-floor-style kick on 1 and 3 plus an 'and' of 2 push, quarter-note closed hats with open-hat barks on every offbeat, and hard snare accents; bar 3 adds a kick pickup and an open-hat lift on the 'a' of 4 (2 steps); bar 4 plays a last-beat snare and tom figure; bar 7 adds a kick and a snare push on the 'and' of 4 (2 steps); bar 8 launches a two-beat snare and tom fill with a crash landing.

## 2. rocksteady

```pattern
style: rocksteady
card: Caribbean/Drums/rocksteady
genre: Caribbean
subgenre: rocksteady
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
kick          : | 8...'....'8...'.... |
sideStick     : | ....'....'7...'.... |
hatClosed     : | 4.4.'4.4.'4.4.'4.4. |
snareGhost    : | ....'..2.'....'.... |
```
Rocksteady anchor: kick on 1 and 3, cross-stick on 3, soft 8th hats and a ghost note on the 'a' of 2. The drums are quiet under the vocal and the bass carries the movement.

```pattern
style: rocksteady
card: Caribbean/Drums/rocksteady
genre: Caribbean
subgenre: rocksteady
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
kick          : | 8...'..6.'8...'.... |
sideStick     : | ....'....'7...'.... |
hatClosed     : | 4.4.'4.4.'4.4.'4... |
hatOpen       : | ....'....'....'..5. |
snareGhost    : | ....'..2.'....'.... |
```
Varies grooveA in 2 steps: a soft kick on the 'and' of 2, and the last hat opens on the 'and' of 4.

```pattern
style: rocksteady
card: Caribbean/Drums/rocksteady
genre: Caribbean
subgenre: rocksteady
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
kick          : | 8...'....'8...'.... | 9 |
sideStick     : | ....'....'7...'.... | . |
snare         : | ....'....'....'5.67 | . |
hatClosed     : | 4.4.'4.4.'4.4.'.... | . |
crash         : | ....'....'....'.... | 9 |
```
Holds the cross-stick through beat 3, then plays a soft snare pickup in beat 4 and lands on kick and crash with no tom movement.

## 3. reggae-one-drop (Kantus id: `reggae`)

```pattern
style: reggae
card: Caribbean/Drums/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
kick          : | ....'....'8...'.... |
sideStick     : | ....'....'8...'.... |
hatClosed     : | 5.5.'5.5.'5.5.'5.5. |
```
One-drop anchor: kick and cross-stick together on beat 3 only, beat 1 empty, closed hats in 8ths. Nothing else is needed; the bass fills the hole on beat 1.

```pattern
style: reggae
card: Caribbean/Drums/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
kick          : | ....'....'8..6'.... |
sideStick     : | ....'....'8...'.... |
hatClosed     : | 5.5.'5.5.'5.5.'5... |
hatOpen       : | ....'....'....'..5. |
```
Varies grooveA in 2 steps: a kick pickup on the 'a' of 3 and an open-hat lift on the 'and' of 4.

```pattern
style: reggae
card: Caribbean/Drums/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
kick          : | ....'....'8...'.... | 9 |
sideStick     : | ....'....'8...'.... | . |
snare         : | ....'....'....'4.56 | . |
hatClosed     : | 5.5.'5.5.'5.5.'.... | . |
crash         : | ....'....'....'.... | 9 |
```
Keeps the drop on 3, then answers with soft snare notes in the last beat and lands on kick and crash.

```pattern
style: reggae
card: Caribbean/Drums/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-76
progression: | Am | G | F | E7 | Am | G | F | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick          : | ....'....'8...'.... | ....'....'8...'.... | ....'....'8..6'.... | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'...6 | ....'....'....'..7. |
sideStick     : | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'..56 | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'.... |
snare         : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..5.'5.6. |
hatClosed     : | 5.5.'5.5.'5.5.'5.5. | 5.5.'5.5.'5.5.'5.5. | 5.5.'5...'5.5.'5.5. | 5.5.'5.5.'5.5.'5.5. | 5.5.'5.5.'5.5.'5.5. | 5.5.'5.5.'5.5.'5.5. | 5.5.'5.5.'5.5.'5... | 5.5.'5.5.'5.5.'.... |
hatOpen       : | ....'....'....'.... | ....'....'....'.... | ....'..5.'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..5. | ....'....'....'..6. |
tomMid        : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.7.. |
tomLow        : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...8 |
```
Bars 1, 2, 5 and 6 hold the one-drop with an empty beat 1; bar 3 adds a kick pickup and an open-hat bubble on the 'and' of 2 (2 steps); bar 4 plays a cross-stick pickup on the last beat; bar 7 opens the hat on the 'and' of 4 and adds a kick pickup (3 steps); bar 8 plays a two-beat snare and tom fill into the chorus.

```pattern
style: reggae
card: Caribbean/Drums/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-76
progression: | C | Am | F | G | C | Am | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash         : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick          : | ....'....'9...'.... | ....'....'9...'.... | ....'....'9..7'.... | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'...6 | ....'....'....'...6 |
sideStick     : | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'..46 | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'.... |
snare         : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..6.'7..8 |
hatClosed     : | 7.6.'7.6.'7.6.'7... | 7.6.'7.6.'7.6.'7... | 7.6.'7.6.'7...'7... | 7.6.'7.6.'7.6.'7... | 7.6.'7.6.'7.6.'7... | 7.6.'7.6.'7.6.'7... | 7.6.'7.6.'7.6.'7... | 7.6.'7.6.'....'.... |
hatOpen       : | ....'....'....'..8. | ....'....'....'..8. | ....'....'..8.'.... | ....'....'....'..8. | ....'....'....'..8. | ....'....'....'..8. | ....'....'....'..9. | ....'....'....'..9. |
tomMid        : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...5 | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.6.. |
tomLow        : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..8. |
```
Chorus lifts over verse8 with a single bar-1 crash, a louder beat-3 drop, a 16th-note hat pattern with an open-hat bark on the 'and' of 4, and a cross-stick push; bar 3 adds a kick pickup and moves the open hat to the 'and' of 2 (3 steps); bar 4 adds cross-stick and tom notes in the last beat; bar 7 adds a kick pickup and raises the open hat (2 steps); bar 8 drops into a two-beat snare and tom fill.

## 4. rockers

```pattern
style: rockers
card: Caribbean/Drums/rockers
genre: Caribbean
subgenre: rockers
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
kick          : | 8...'....'8...'..6. |
snare         : | ....'....'8...'.... |
hatClosed     : | 5.5.'5.5.'5.5.'5.5. |
snareGhost    : | ..3.'....'..3.'.... |
```
Rockers anchor: the beat-3 drop is kept but the kick also plays beat 1 and a pickup on the 'a' of 4, the snare doubles the cross-stick on 3, and the hats stay in 8ths with ghosts underneath.

```pattern
style: rockers
card: Caribbean/Drums/rockers
genre: Caribbean
subgenre: rockers
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
kick          : | 8...'..6.'8...'..6. |
snare         : | ....'....'8...'.... |
hatClosed     : | 5.5.'5.5.'5.5.'5... |
hatOpen       : | ....'....'....'..5. |
snareGhost    : | ..3.'....'..3.'.... |
```
Varies grooveA in 2 steps: an extra kick on the 'and' of 2 and an open-hat lift on the 'and' of 4.

```pattern
style: rockers
card: Caribbean/Drums/rockers
genre: Caribbean
subgenre: rockers
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
kick          : | 8...'....'8...'.... | 9 |
snare         : | ....'....'8...'7.89 | . |
tomHigh       : | ....'....'....'..6. | . |
hatClosed     : | 5.5.'5.5.'5.5.'.... | . |
crash         : | ....'....'....'.... | 9 |
```
Keeps the drop on 3 and turns beat 4 into a snare and high-tom run that lands on kick and crash.

## 5. steppers

```pattern
style: steppers
card: Caribbean/Drums/steppers
genre: Caribbean
subgenre: steppers
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
kick          : | 8...'8...'8...'8... |
sideStick     : | ....'....'8...'.... |
hatClosed     : | 5.5.'5.5.'5.5.'5... |
hatOpen       : | ....'....'....'..5. |
```
Steppers anchor: kick on all four beats, cross-stick on 3 so the reggae backbeat survives, closed hats in 8ths and an open-hat bark on the 'and' of 4.

```pattern
style: steppers
card: Caribbean/Drums/steppers
genre: Caribbean
subgenre: steppers
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
kick          : | 8...'8..6'8...'8... |
sideStick     : | ....'....'8...'.... |
snare         : | ....'....'....'4... |
hatClosed     : | 5.5.'5.5.'5.5.'5... |
hatOpen       : | ....'....'....'..5. |
```
Varies grooveA in 2 steps: a kick pickup on the 'a' of 2 and a light snare on beat 4.

```pattern
style: steppers
card: Caribbean/Drums/steppers
genre: Caribbean
subgenre: steppers
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
kick          : | 8...'8...'8...'.... | 9 |
sideStick     : | ....'....'8...'.... | . |
snare         : | ....'....'....'5.67 | . |
hatClosed     : | 5.5.'5.5.'5.5.'.... | . |
hatOpen       : | ....'....'....'.... | . |
crash         : | ....'....'....'.... | 9 |
```
Drops the last kick of the bar, plays a one-beat snare fill and lands on kick and crash.

## 6. dub

```pattern
style: dub
card: Caribbean/Drums/dub
genre: Caribbean
subgenre: dub
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
kick          : | 8...'....'7...'.... |
sideStick     : | ....'....'7...'.... |
hatClosed     : | 4...'4...'4...'4... |
```
Dub anchor: kick and cross-stick on 1 and 3, hats on quarter notes, and nothing else. The holes are the arrangement; the mix will fill them with delay.

```pattern
style: dub
card: Caribbean/Drums/dub
genre: Caribbean
subgenre: dub
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
kick          : | 8...'....'7..5'.... |
sideStick     : | ....'..4.'7...'.... |
hatClosed     : | 4...'4...'4...'4... |
```
Varies grooveA in 2 steps: a soft rim on the 'and' of 2 and a kick on the 'a' of 3.

```pattern
style: dub
card: Caribbean/Drums/dub
genre: Caribbean
subgenre: dub
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
kick          : | 8...'....'7...'.... | 9 |
sideStick     : | ....'....'7...'.... | . |
tomLow        : | ....'....'....'..4. | . |
hatClosed     : | 4...'4...'4...'.... | . |
crash         : | ....'....'....'.... | 9 |
```
Keeps the drop on 3, adds one low tom on the 'and' of 4 and lands on kick and crash, which the mix will echo.

## 7. dancehall

```pattern
style: dancehall
card: Caribbean/Drums/dancehall
genre: Caribbean
subgenre: dancehall
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
kick          : | 9...'..8.'9...'.... |
snare         : | ....'....'7...'.... |
hatClosed     : | 5.3.'5.3.'5.3.'5.3. |
```
Digital dancehall anchor: hard kick on 1 and 3 with a pickup on the 'and' of 2, a single snare on 3, and a quantised 16th hat with a skip on every 'e' and 'a'.

```pattern
style: dancehall
card: Caribbean/Drums/dancehall
genre: Caribbean
subgenre: dancehall
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
kick          : | 9...'..8.'9..7'.... |
snare         : | ....'....'7...'.... |
clap          : | ....'....'....'4... |
hatClosed     : | 5.3.'5.3.'5.3.'5.3. |
```
Varies grooveA in 2 steps: a kick pickup on the 'a' of 3 and a clap on beat 4.

```pattern
style: dancehall
card: Caribbean/Drums/dancehall
genre: Caribbean
subgenre: dancehall
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
kick          : | 9...'..8.'9...'.... | 9 |
snare         : | ....'....'7...'8.89 | . |
hatClosed     : | 5.3.'5.3.'5.3.'5... | . |
crash         : | ....'....'....'.... | 9 |
```
Leaves the last hat group open for a machine-like snare roll on beat 4 and lands on kick and crash.

## 8. soca

```pattern
style: soca
card: Caribbean/Drums/soca
genre: Caribbean
subgenre: soca
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
kick          : | 9...'8...'9...'8... |
snare         : | ....'7...'....'7... |
hatClosed     : | 5353'5353'5353'5353 |
```
Soca anchor: four-on-the-floor kick with beats 1 and 3 louder, snare on 2 and 4, and continuous 16th hats. The offbeat snare push that separates soca from disco is added in the variation.

```pattern
style: soca
card: Caribbean/Drums/soca
genre: Caribbean
subgenre: soca
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
kick          : | 9...'8...'9...'8..6 |
snare         : | ....'7...'....'7.7. |
hatClosed     : | 5353'5353'5353'53.. |
```
Varies grooveA in 2 steps: a kick pickup on the 'a' of 4, an offbeat snare push on the 'a' of 4, and the last two 16th hats drop out.

```pattern
style: soca
card: Caribbean/Drums/soca
genre: Caribbean
subgenre: soca
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
kick          : | 9...'8...'9...'.... | 9 |
snare         : | ....'7...'....'7.78 | . |
tomHigh       : | ....'....'....'..6. | . |
hatClosed     : | 5353'5353'5353'.... | . |
crash         : | ....'....'....'.... | 9 |
```
Stops the hats for the last beat, plays a snare and high-tom push and lands on kick and crash.

## 9. calypso

```pattern
style: calypso
card: Caribbean/Drums/calypso
genre: Caribbean
subgenre: calypso
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
kick          : | 7...'....'7...'.... |
sideStick     : | ....'6...'....'6... |
hatClosed     : | 4.4.'4.4.'4.4.'4.4. |
snareGhost    : | ..3.'....'..3.'.... |
```
Calypso anchor: kick on 1 and 3, cross-stick on 2 and 4, light 8th hats and a ghost 16th. No four-on-the-floor; that is soca.

```pattern
style: calypso
card: Caribbean/Drums/calypso
genre: Caribbean
subgenre: calypso
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
kick          : | 7...'..5.'7...'.... |
sideStick     : | ....'6...'....'6... |
hatClosed     : | 4.4.'4.4.'4.4.'4... |
hatOpen       : | ....'....'....'..4. |
snareGhost    : | ..3.'....'..3.'.... |
```
Varies grooveA in 2 steps: a soft kick on the 'and' of 2 and the last hat opening on the 'and' of 4.

```pattern
style: calypso
card: Caribbean/Drums/calypso
genre: Caribbean
subgenre: calypso
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
kick          : | 7...'....'7...'.... | 7 |
sideStick     : | ....'6...'....'.... | . |
snare         : | ....'....'....'5.56 | . |
hatClosed     : | 4.4.'4.4.'4.4.'.... | . |
crash         : | ....'....'....'.... | 6 |
```
Keeps the two-beat feel, answers with a soft snare on the last beat and lands on kick and a light crash.

## 10. zouk

```pattern
style: zouk
card: Caribbean/Drums/zouk
genre: Caribbean
subgenre: zouk
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
kick          : | 8...'..7.'8...'..7. |
snare         : | ....'7...'....'7... |
hatClosed     : | 5.3.5.3.'5.3.5.3. |
```
Zouk anchor: fast 16th hats on the ti-bwa grid, kick on 1 and 3 with an 'and' of 2 pickup, snare on 2 and 4. The bar never stops moving.

```pattern
style: zouk
card: Caribbean/Drums/zouk
genre: Caribbean
subgenre: zouk
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
kick          : | 8...'..7.'8...'..7. |
snare         : | ....'7...'8...'7... |
hatClosed     : | 5.3.5.3.'5.3.5.3. |
tomHigh       : | ....'....'....'..5. |
```
Varies grooveA in 2 steps: a snare on beat 3 and a high tom on the 'and' of 4.

```pattern
style: zouk
card: Caribbean/Drums/zouk
genre: Caribbean
subgenre: zouk
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
kick          : | 8...'..7.'8...'.... | 9 |
snare         : | ....'7...'....'7.78 | . |
tomHigh       : | ....'....'....'..6. | . |
hatClosed     : | 5.3.5.3.'5.3.5... | . |
crash         : | ....'....'....'.... | 9 |
```
Drops the last kick, plays a snare and high-tom push on beat 4 and lands on kick and crash.
