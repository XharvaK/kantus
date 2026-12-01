# Rock / Drums: Pattern Figures

Structure-only idiomatic drum figures for all ten Rock styles. Real timing and velocity curves are measured separately from real-player recordings (see `_datasets/`).

## 1. classic-rock (Kantus id: `rock`)

```pattern
style: rock
card: Rock/Drums/classic-rock
genre: Rock
subgenre: classic-rock
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
kick      : | 8...'....'6.5.'.... |
snare     : | ....'8...'....'8... |
hatClosed : | 6.5.'6.5.'6.5.'6... |
hatOpen   : | ....'....'....'..5. |
```
Main classic rock 1-bar groove: kick on 1 and 3 with an 'and'-of-3 push, plain 2 and 4 backbeat, straight 8th hats and an open-hat lift on the 'and' of 4.

```pattern
style: rock
card: Rock/Drums/classic-rock
genre: Rock
subgenre: classic-rock
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
kick      : | 8...'..6.'6.5.'.... |
snare     : | ....'8...'....'8.2. |
hatClosed : | 6.5.'6.5.'6.5.'6... |
hatOpen   : | ....'....'....'..5. |
```
Varies grooveA in 2 steps: adds a kick on the 'and' of 2 and a soft snare ghost on the 'a' of 4.

```pattern
style: rock
card: Rock/Drums/classic-rock
genre: Rock
subgenre: classic-rock
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
kick      : | 8...'....'6...'.... |9|
snare     : | ....'8...'....'7... |.|
tomHigh   : | ....'....'....'.6.. |.|
tomMid    : | ....'....'....'..7. |.|
tomLow    : | ....'....'....'...8 |.|
hatClosed : | 6.5.'6.5.'6.5.'.... |.|
crash     : | ....'....'....'.... |9|
```
Holds the groove through beat 3, plays a descending snare and tom fill across beat 4, and lands on kick plus crash.

```pattern
style: rock
card: Rock/Drums/classic-rock
genre: Rock
subgenre: classic-rock
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-124
progression: | Em | C | G | D | Em | C | Am | B7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick      : | 8...'....'6.5.'.... | 8...'....'6.5.'.... | 8...'....'6.5.'...5 | 8...'....'6.5.'.... | 8...'....'6.5.'.... | 8...'....'6.5.'.... | 8...'..6.'6.5.'.... | 8...'....'....'.... |
snare     : | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8.7. | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'7.7.'...8 |
tomHigh   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'.6.6'8... |
tomMid    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..7.'8... |
tomLow    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...6 | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'...8'..9. |
hatClosed : | ..5.'6.5.'6.5.'6... | 6.5.'6.5.'6.5.'6... | 6.5.'6.5.'6.5.'6... | 6.5.'6.5.'6.5.'.... | 6.5.'6.5.'6.5.'6... | 6.5.'6.5.'6.5.'6... | 6.5.'6.5.'6.5.'6... | 6.5.'6.5.'....'.... |
hatOpen   : | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'..7. | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'.... |
```
Bars 1, 2, 5, and 6 anchor the 1-and-3 kick with 8th hats; bar 3 adds a kick pickup on the 'a' of 4; bar 4 replaces the last hat with a snare and floor-tom pickup in its final group; bar 7 adds a kick on the 'and' of 2; bar 8 drops the hats for a 2-beat snare and tom cascade.

```pattern
style: rock
card: Rock/Drums/classic-rock
genre: Rock
subgenre: classic-rock
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-124
progression: | G | D | Em | C | G | D | C | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick      : | 9...'..7.'9.6.'.... | 9...'..7.'9.6.'.... | 9...'..7.'9.6.'...5 | 9...'..7.'9.6.'.... | 9...'..7.'9.6.'.... | 9...'..7.'9.6.'.... | 9...'..7.'9.6.'..5. | 9...'..7.'....'.... |
snare     : | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'..8. | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'7...'...9 |
tomHigh   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'.6..'8... |
tomMid    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..7.'8... |
tomLow    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...9 | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'...8'..9. |
hatClosed : | ..5.'6.5.'6.5.'6... | 6.5.'6.5.'6.5.'6... | 6.5.'6.5.'6.5.'6... | 6.5.'6.5.'6.5.'.... | 6.5.'6.5.'6.5.'6... | 6.5.'6.5.'6.5.'6... | 6.5.'6.5.'6.5.'6... | 6.5.'6.5.'....'.... |
hatOpen   : | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'.... |
```
Chorus lifts over verse8 with a bar-1 crash, a harder kick on 1 and 3 plus the 'and' of 2, snare at 9, open hats on the 'and' of 4 and higher velocities; bar 3 adds a 16th kick pickup, bar 4 replaces the last hat with a snare and floor-tom pickup, bar 7 adds a kick on the 'and' of 4, and bar 8 runs a 2-beat snare and tom cascade into the next section.

## 2. hard-rock

```pattern
style: hard-rock
card: Rock/Drums/hard-rock
genre: Rock
subgenre: hard-rock
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-140
kick      : | 9...'..6.'9.5.'.... |
snare     : | ....'8...'....'8... |
hatClosed : | 6.4.'6.4.'6.4.'6.4. |
```
Heavy hard rock 1-bar groove: kick on 1, the 'and' of 2 and beat 3 with an 'and'-of-3 double, plain heavy snare on 2 and 4, straight 8th hats.

```pattern
style: hard-rock
card: Rock/Drums/hard-rock
genre: Rock
subgenre: hard-rock
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-140
kick      : | 9...'..6.'9.5.'...6 |
snare     : | ....'8...'....'8... |
hatClosed : | 6.4.'6.4.'6.4.'6... |
hatOpen   : | ....'....'....'..6. |
```
Varies grooveA in 2 steps: opens the hat on the 'and' of 4 and adds a 16th kick pickup on the 'a' of 4.

```pattern
style: hard-rock
card: Rock/Drums/hard-rock
genre: Rock
subgenre: hard-rock
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-140
kick      : | 9...'....'9...'.... |9|
snare     : | ....'8...'....'8... |.|
tomHigh   : | ....'....'....'.6.. |.|
tomMid    : | ....'....'....'..7. |.|
tomLow    : | ....'....'....'...8 |.|
hatClosed : | 6.4.'6.4.'6.4.'.... |.|
crash     : | ....'....'....'.... |9|
```
Cuts the hats after beat 2, plays a 1-beat tom cascade on beat 4, and lands on kick plus crash.

## 3. garage-rock

```pattern
style: garage-rock
card: Rock/Drums/garage-rock
genre: Rock
subgenre: garage-rock
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-144
kick      : | 7...'....'7...'.... |
snare     : | ....'7...'....'7... |
hatClosed : | 5.4.'5.4.'5.4.'5.4. |
```
Plain garage rock 1-bar groove: kick on 1 and 3, snare on 2 and 4, 8th hats with no cymbal decoration.

```pattern
style: garage-rock
card: Rock/Drums/garage-rock
genre: Rock
subgenre: garage-rock
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-144
kick      : | 7...'....'7.5.'.... |
snare     : | ....'7...'....'7.2. |
hatClosed : | 5.4.'5.4.'5.4.'5.4. |
```
Varies grooveA in 2 steps: adds a light kick on the 'and' of 3 and a snare ghost on the 'a' of 4.

```pattern
style: garage-rock
card: Rock/Drums/garage-rock
genre: Rock
subgenre: garage-rock
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-144
kick      : | 7...'....'7...'.... |9|
snare     : | ....'7...'....'7... |.|
tomMid    : | ....'....'....'..6. |.|
tomLow    : | ....'....'....'...7 |.|
hatClosed : | 5.4.'5.4.'5.4.'.... |.|
crash     : | ....'....'....'.... |9|
```
Plain 2-beat snare and tom run on beat 4 with a crash landing, no decoration.

## 4. punk (Kantus id: `punk`)

```pattern
style: punk
card: Rock/Drums/punk
genre: Rock
subgenre: punk
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
kick      : | 8...'....'8...'.... |
snare     : | ....'8...'....'8... |
hatClosed : | 6.5.'6.5.'6.5.'6.5. |
```
Fast punk 1-bar groove: kick on 1 and 3, snare on 2 and 4, unbroken 8th hats.

```pattern
style: punk
card: Rock/Drums/punk
genre: Rock
subgenre: punk
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
kick      : | 8...'....'8.7.'.... |
snare     : | ....'8...'....'8... |
hatClosed : | 6.5.'6.5.'6.5.'6... |
hatOpen   : | ....'....'....'..6. |
```
Varies grooveA in 2 steps: adds a kick on the 'and' of 3 and opens the hat on the 'and' of 4.

```pattern
style: punk
card: Rock/Drums/punk
genre: Rock
subgenre: punk
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
kick      : | 8...'....'8...'.... |9|
snare     : | ....'8...'....'8888 |.|
hatClosed : | 6.5.'6.5.'....'.... |.|
crash     : | ....'....'....'.... |9|
```
1-bar punk fill: groove through beat 2, then a four-hit 16th snare run on beat 4 into a crash.

```pattern
style: punk
card: Rock/Drums/punk
genre: Rock
subgenre: punk
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-188
progression: | Em | C | G | D | Em | C | Am | B7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick      : | 8...'....'8...'.... | 8...'....'8...'.... | 8...'....'8.5.'.... | 8...'....'8...'.... | 8...'....'8...'.... | 8...'....'8...'.... | 8...'..6.'8...'.... | 8...'....'8...'.... |
snare     : | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8.88 | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'8.8.'888. |
tomLow    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...9 |
hatClosed : | ..5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'.... | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'....'.... |
```
Bars 1, 2, 5, and 6 hold the unbroken 8th-hat verse; bar 3 adds a kick on the 'and' of 3; bar 4 adds a 16th snare run in its last group; bar 7 adds a kick on the 'and' of 2; bar 8 drops the hats on beat 3 and runs 16th snares into a floor-tom landing.

```pattern
style: punk
card: Rock/Drums/punk
genre: Rock
subgenre: punk
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 172-188
progression: | G | D | Em | C | G | D | C | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick      : | 9...'....'9.7.'.... | 9...'....'9.7.'.... | 9...'....'9.7.'...6 | 9...'....'9.7.'.... | 9...'....'9.7.'.... | 9...'....'9.7.'.... | 9...'..7.'9.7.'.... | 9...'....'9...'.... |
snare     : | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9.89 | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'8.8.'999. |
tomLow    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...9 | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...9 |
hatClosed : | ..5.'6.5.'6.5.'6... | 6.5.'6.5.'6.5.'6... | 6.5.'6.5.'6.5.'6... | 6.5.'6.5.'6.5.'.... | 6.5.'6.5.'6.5.'6... | 6.5.'6.5.'6.5.'6... | 6.5.'6.5.'6.5.'6... | 6.5.'6.5.'....'.... |
hatOpen   : | ....'....'....'..7. | ....'....'....'..7. | ....'....'....'..7. | ....'....'....'..7. | ....'....'....'..7. | ....'....'....'..7. | ....'....'....'..7. | ....'....'....'.... |
```
Chorus lifts over verse8 with a crash, snare at 9, a harder kick on 1 and 3 with a 16th double, open hats on the 'and' of 4 and a tighter snare run; bar 3 adds an 'a'-of-4 kick, bar 4 adds a snare and floor-tom pickup in its last group, bar 7 adds a kick on the 'and' of 2, and bar 8 runs 16th snares into a floor-tom landing.

## 5. pop-punk

```pattern
style: pop-punk
card: Rock/Drums/pop-punk
genre: Rock
subgenre: pop-punk
part: grooveA
same_as: Rock/Drums/punk
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 158-180
kick      : | 8...'....'8...'.... |
snare     : | ....'8...'....'8... |
hatClosed : | 6.5.'6.5.'6.5.'6.5. |```
Pop-punk verse 1-bar groove: kick on 1 and 3, snare on 2 and 4, straight 8th hats with a bright attack. Both styles share the same core backbeat or stroke skeleton; tempo, accent and fill vocabulary carry the style difference.

```pattern
style: pop-punk
card: Rock/Drums/pop-punk
genre: Rock
subgenre: pop-punk
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 158-180
kick      : | 8...'..6.'8...'.... |
snare     : | ....'8...'....'8.3. |
hatClosed : | 6.5.'6.5.'6.5.'6... |
hatOpen   : | ....'....'....'..6. |
```
Varies grooveA in 3 steps: adds a kick on the 'and' of 2, opens the hat on the 'and' of 4 and adds a snare ghost on the 'a' of 4.

```pattern
style: pop-punk
card: Rock/Drums/pop-punk
genre: Rock
subgenre: pop-punk
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 158-180
kick      : | 8...'....'8...'.... |9|
snare     : | ....'8...'....'8... |.|
tomHigh   : | ....'....'....'.6.. |.|
tomMid    : | ....'....'....'..7. |.|
tomLow    : | ....'....'....'...8 |.|
hatClosed : | 6.5.'6.5.'....'.... |.|
crash     : | ....'....'....'.... |9|
```
Pop-punk tom run across beat 4 with the hats cut after beat 2, landing on kick plus crash.

## 6. grunge

```pattern
style: grunge
card: Rock/Drums/grunge
genre: Rock
subgenre: grunge
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
kick      : | 7...'..6.'7...'.... |
snare     : | ....'7...'....'7... |
snareGhost: | ....'....'....'...2 |
hatClosed : | 5.4.'5.4.'5.4.'5.4. |
```
Quiet grunge verse 1-bar groove: kick on 1, the 'and' of 2 and beat 3, a loose snare on 2 and 4 with a ghost before the next bar, and soft 8th hats.

```pattern
style: grunge
card: Rock/Drums/grunge
genre: Rock
subgenre: grunge
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
kick      : | 7...'..6.'7.6.'.... |
snare     : | ....'7...'....'7... |
snareGhost: | ...2'....'....'...2 |
hatClosed : | 5.4.'5.4.'5.4.'5... |
hatOpen   : | ....'....'....'..6. |
```
Varies grooveA in 3 steps: adds an early ghost on the 'a' of 1, a kick on the 'and' of 3 and an open hat on the 'and' of 4.

```pattern
style: grunge
card: Rock/Drums/grunge
genre: Rock
subgenre: grunge
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
kick      : | 7...'....'7...'.... |9|
snare     : | ....'7...'....'7... |.|
snareGhost: | ...2'....'....'.... |.|
tomMid    : | ....'....'....'..6. |.|
tomLow    : | ....'....'....'...7 |.|
hatClosed : | 5.4.'5.4.'5.4.'.... |.|
crash     : | ....'....'....'.... |9|
```
Loose grunge fill: early ghost retained, snare on 4, mid and floor toms on the last two 16ths, crash landing.

## 7. alt-indie-rock

```pattern
style: alt-indie-rock
card: Rock/Drums/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-148
kick      : | 8...'..6.'8...'.... |
snare     : | ....'7...'....'7... |
hatClosed : | 5.3.'5.3.'5.3.'5... |
hatOpen   : | ....'....'....'..5. |
```
Dry alt-indie 1-bar groove: kick on 1, the 'and' of 2 and 3, dry snare on 2 and 4, light 8th hats and a small open-hat lift.

```pattern
style: alt-indie-rock
card: Rock/Drums/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-148
kick      : | 8...'..6.'8.6.'.... |
snare     : | ....'7...'....'7.2. |
snareGhost: | ....'....'....'...3 |
hatClosed : | 5.3.'5.3.'5.3.'5... |
hatOpen   : | ....'....'....'..5. |
```
Varies grooveA in 3 steps: adds a kick on the 'and' of 3, a ghost on the 'a' of 4 and a second soft ghost on the last 16th.

```pattern
style: alt-indie-rock
card: Rock/Drums/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-148
kick      : | 8...'..6.'8...'.... |9|
snare     : | ....'7...'....'6.7. |.|
tomHigh   : | ....'....'....'.5.. |.|
tomLow    : | ....'....'....'...7 |.|
hatClosed : | 5.3.'5.3.'5.3.'.... |.|
crash     : | ....'....'....'.... |9|
```
Short dry fill: snare and high tom on beat 4, floor tom on the last 16th, crash landing.

## 8. halftime-rock (Kantus id: `halftimerock`)

```pattern
style: halftimerock
card: Rock/Drums/halftime-rock
genre: Rock
subgenre: halftime-rock
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-88
kick      : | 8...'..7.'....'.... |
snare     : | ....'....'8...'.... |
hatClosed : | 5.4.'5.4.'5.4.'5... |
hatOpen   : | ....'....'....'..5. |
```
Half-time rock 1-bar groove: kick on 1 and the 'and' of 2, snare only on beat 3, 8th hats and an open-hat lift, with beat 4 left open.

```pattern
style: halftimerock
card: Rock/Drums/halftime-rock
genre: Rock
subgenre: halftime-rock
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-88
kick      : | 8...'..7.'..6.'.... |
snare     : | ....'....'8...'.... |
snareGhost: | ....'...2'....'.... |
hatClosed : | 5.4.'5.4.'5.4.'5... |
hatOpen   : | ....'....'....'..5. |
```
Varies grooveA in 2 steps: adds a kick on the 'and' of 3 and a ghost before the beat-3 snare.

```pattern
style: halftimerock
card: Rock/Drums/halftime-rock
genre: Rock
subgenre: halftime-rock
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-88
kick      : | 8...'..7.'....'.... |9|
snare     : | ....'....'8...'.... |.|
tomMid    : | ....'....'....'..6. |.|
tomLow    : | ....'....'....'...7 |.|
hatClosed : | 5.4.'5.4.'5.4.'.... |.|
crash     : | ....'....'....'.... |9|
```
Half-time fill: keeps the beat-3 snare, adds floor toms on the last two 16ths, lands on kick plus crash.

```pattern
style: halftimerock
card: Rock/Drums/halftime-rock
genre: Rock
subgenre: halftime-rock
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
progression: | Em | C | G | D | Em | C | Am | B7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick      : | 8...'..7.'....'.... | 8...'..7.'....'.... | 8...'..7.'....'...5 | 8...'..7.'....'.... | 8...'..7.'....'.... | 8...'..7.'....'.... | 8...'..7.'..6.'.... | 8...'..7.'....'.... |
snare     : | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'...6 | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'...8 |
snareGhost: | ....'....'...2'.... | ....'....'...2'.... | ....'....'...2'.... | ....'....'...2'.... | ....'....'...2'.... | ....'....'...2'.... | ....'....'...2'.... | ....'....'...2'.... |
hatClosed : | ..4.'5.4.'5.4.'5... | 5.4.'5.4.'5.4.'5... | 5.4.'5.4.'5.4.'5... | 5.4.'5.4.'5.4.'.... | 5.4.'5.4.'5.4.'5... | 5.4.'5.4.'5.4.'5... | 5.4.'5.4.'5.4.'5... | 5.4.'5.4.'....'.... |
hatOpen   : | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'.... |
tomLow    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..7. |
```
Bars 1, 2, 5, and 6 anchor the half-time groove with a ghost before the beat-3 snare; bar 3 adds a 16th kick pickup on the 'a' of 4; bar 4 replaces the last hat with a floor tom in its final group; bar 7 adds a kick on the 'and' of 3; bar 8 drops the hats and runs a ghost, floor tom and snare lift.

```pattern
style: halftimerock
card: Rock/Drums/halftime-rock
genre: Rock
subgenre: halftime-rock
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
progression: | G | D | Em | C | G | D | C | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick      : | 9...'..8.'9...'.... | 9...'..8.'9...'.... | 9...'..8.'9...'...6 | 9...'..8.'9...'.... | 9...'..8.'9...'.... | 9...'..8.'9...'.... | 9...'..8.'9.7.'.... | 9...'..8.'9...'.... |
snare     : | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'..8. | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'8.9. |
snareGhost: | ....'....'..2.'.... | ....'....'..2.'.... | ....'....'..2.'.... | ....'....'..2.'.... | ....'....'..2.'.... | ....'....'..2.'.... | ....'....'..2.'.... | ....'....'..2.'.... |
tomMid    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.8.. |
tomLow    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...9 | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..9. |
hatClosed : | ..4.'5.4.'5.4.'5... | 5.4.'5.4.'5.4.'5... | 5.4.'5.4.'5.4.'5... | 5.4.'5.4.'5.4.'.... | 5.4.'5.4.'5.4.'5... | 5.4.'5.4.'5.4.'5... | 5.4.'5.4.'5.4.'5... | 5.4.'5.4.'....'.... |
hatOpen   : | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'.... |
```
Chorus lifts over verse8 with a crash, a heavier kick on 1 and 3, snare at 9 with a stronger ghost, open hats and higher velocities; bar 3 adds an 'a'-of-4 kick, bar 4 adds a floor-tom pickup in its last group, bar 7 adds a kick on the 'and' of 3, and bar 8 runs a ghost, tom and snare lift into the next section.

## 9. southern-rock

```pattern
style: southern-rock
card: Rock/Drums/southern-rock
genre: Rock
subgenre: southern-rock
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
kick      : | 7...'....'6.5.'.... |
snare     : | ....'7...'....'7... |
hatClosed : | 5.4.'5.4.'5.4.'5.4. |
```
Laid-back southern rock 1-bar groove: kick on 1 and 3 with an 'and'-of-3 push, plain snare on 2 and 4, relaxed 8th hats.

```pattern
style: southern-rock
card: Rock/Drums/southern-rock
genre: Rock
subgenre: southern-rock
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
kick      : | 7...'..6.'6.5.'.... |
snare     : | ....'7...'....'7... |
hatClosed : | 5.4.'5.4.'5.4.'5... |
hatOpen   : | ....'....'....'..6. |
```
Varies grooveA in 2 steps: adds a kick on the 'and' of 2 and opens the hat on the 'and' of 4.

```pattern
style: southern-rock
card: Rock/Drums/southern-rock
genre: Rock
subgenre: southern-rock
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
kick      : | 7...'....'6...'.... |9|
snare     : | ....'7...'....'7... |.|
tomHigh   : | ....'....'....'.5.. |.|
tomMid    : | ....'....'....'..6. |.|
tomLow    : | ....'....'....'...7 |.|
hatClosed : | 5.4.'5.4.'5.4.'.... |.|
crash     : | ....'....'....'.... |9|
```
Relaxed southern tom descent on beat 4 with the hats cut after beat 2, crash landing.

## 10. post-rock

```pattern
style: post-rock
card: Rock/Drums/post-rock
genre: Rock
subgenre: post-rock
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-116
kick      : | 4...'....'....'.... |
sideStick : | ....'5...'....'5... |
ride      : | 5.4.'5.4.'5.4.'5.4. |
```
Quiet post-rock layer: soft kick on 1, side-stick on 2 and 4, even ride 8ths, no hats and no crash.

```pattern
style: post-rock
card: Rock/Drums/post-rock
genre: Rock
subgenre: post-rock
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-116
kick      : | 4...'....'4...'.... |
sideStick : | ....'5...'....'5... |
ride      : | 5.4.'5.4.'5.4.'5... |
rideBell  : | ....'....'....'..6. |
```
Varies grooveA in 2 steps: adds a soft kick on beat 3 and moves the last ride 8th to the bell.

```pattern
style: post-rock
card: Rock/Drums/post-rock
genre: Rock
subgenre: post-rock
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-116
kick      : | 4...'....'6...'.... |9|
sideStick : | ....'5...'....'.... |.|
snare     : | ....'....'....'67.. |.|
tomMid    : | ....'....'....'..7. |.|
tomLow    : | ....'....'....'...8 |.|
ride      : | 5.4.'5.4.'5.4.'.... |.|
crash     : | ....'....'....'.... |9|
```
Build fill into a peak: side-stick stops after beat 2, snare on the first two 16ths of beat 4, mid and floor toms after it, crash landing.
