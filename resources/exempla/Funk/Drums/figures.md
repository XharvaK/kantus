# Funk / Drums: Pattern Figures

Structure-only idiomatic drum figures for all seven Funk styles. Timing and velocity feel come from recorded performances (see `_datasets/`); these blocks carry rhythm and placement only.

## 1. 70s-funk (Kantus id: `funk`)

```pattern
style: funk
card: Funk/Drums/70s-funk
genre: Funk
subgenre: 70s-funk
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
kick      : | 9...'...7'9...'..6. |
snare     : | ...2'8...'..3.'8... |
hatClosed : | 6.4.'6.4.'6.4.'6... |
hatOpen   : | ....'....'....'..5. |
```
Main 70s funk cell: kick on the One and beat 3 with an 'a'-of-2 pickup, snare backbeat with ghost notes on the 'a' of 1 and the 'and' of 3, 8th hats and an open hat on the 'and' of 4.

```pattern
style: funk
card: Funk/Drums/70s-funk
genre: Funk
subgenre: 70s-funk
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
kick      : | 9...'.5.7'9...'..6. |
snare     : | ...2'8...'..3.'8..2 |
hatClosed : | 6.4.'6.4.'6.4.'6... |
hatOpen   : | ....'....'....'..5. |
```
Varies grooveA in 2 steps: adds a kick on the 'e' of 2 and a ghost snare on the 'a' of 4.

```pattern
style: funk
card: Funk/Drums/70s-funk
genre: Funk
subgenre: 70s-funk
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
crash     : | 9...'....'....'.... |9|
kick      : | 9...'....'9...'.... |9|
snare     : | ...2'8...'..36'7... |.|
hatClosed : | 6.4.'6.4.'6.4.'.... |.|
hatOpen   : | ....'....'....'.... |.|
tomHigh   : | ....'....'....'.7.. |.|
tomMid    : | ....'....'....'..8. |.|
tomLow    : | ....'....'....'...8 |.|
```
Holds the groove through beat 3, plays a tight snare-and-tom pickup from the 'a' of 3 through beat 4 and lands on kick plus crash.

```pattern
style: funk
card: Funk/Drums/70s-funk
genre: Funk
subgenre: 70s-funk
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Em9 | Em9 | Em9 | Em9 | A13 | A13 | Em9 | B7#9 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick      : | 9...'...7'9...'..6. | 9...'...7'9...'..6. | 9...'.5.7'9...'..6. | 9...'...7'9...'.... | 9...'...7'9...'..6. | 9...'...7'9...'..6. | 9...'...7'9..5'..6. | 9...'...7'9...'.... |
snare     : | ...2'8...'..3.'8... | ...2'8...'..3.'8... | ...2'8...'..3.'8..2 | ...2'8...'..3.'8... | ...2'8...'..3.'8... | ...2'8...'..3.'8... | ...2'8.2.'..3.'8... | ...2'8...'.567'7... |
hatClosed : | 6.4.'6.4.'6.4.'6... | 6.4.'6.4.'6.4.'6... | 6.4.'6.4.'6.4.'6... | 6.4.'6.4.'6.4.'6... | 6.4.'6.4.'6.4.'6... | 6.4.'6.4.'6.4.'6... | 6.4.'6.4.'6.4.'6... | 6.4.'6.4.'6...'.... |
hatOpen   : | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'.... | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'.... |
tomHigh   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.7.. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.7.. |
tomMid    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..8. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..8. |
tomLow    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...8 | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...9 |
```
Bars 1, 2, 5 and 6 are the identical one-bar anchor; bar 3 adds a kick on the 'e' of 2 and a ghost on the 'a' of 4 (2 steps); bar 4 replaces beat 4 with a snare-and-tom fill (3 steps, all in the last beat); bar 7 adds a kick on the 'a' of 3 and a ghost on the 'and' of 2 (2 steps); bar 8 opens into a 2-beat snare-and-tom fill (7 steps) into the chorus.

```pattern
style: funk
card: Funk/Drums/70s-funk
genre: Funk
subgenre: 70s-funk
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Em9 | A13 | Em9 | A13 | Em9 | A13 | B7#9 | B7#9 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick      : | 9...'.6..'9...'.6.. | 9...'.6..'9...'.6.. | 9...'.6..'9.6.'.6.. | 9...'.6..'9...'.... | 9...'.6..'9...'.6.. | 9...'.6..'9...'.6.. | 9...'.6..'9...'.6.. | 9...'.6..'9...'.... |
snare     : | ...3'9.2.'...3'9... | ...3'9.2.'...3'9... | ...3'9.2.'...3'9..2 | ...3'9.2.'...3'9... | ...3'9.2.'...3'9... | ...3'9.2.'...3'9... | ...3'9.2.'...3'9... | ...3'9.2.'.678'8... |
hatClosed : | 7353'73.3'7353'73.3 | 7353'73.3'7353'73.3 | 7353'73.3'7353'73.3 | 7353'73.3'7353'7... | 7353'73.3'7353'73.3 | 7353'73.3'7353'73.3 | 7353'7343'735.'73.3 | 7353'73.3'7...'.3.3 |
hatOpen   : | ....'..6.'....'..6. | ....'..6.'....'..6. | ....'..6.'....'..6. | ....'..6.'....'.... | ....'..6.'....'..6. | ....'..6.'....'..6. | ....'....'...6'.... | ....'....'....'.... |
tomHigh   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.8.. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.8.. |
tomMid    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..8. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..8. |
tomLow    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...9 | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...9 |
```
Chorus lifts over verse8 with a bar-1 crash, more 16th hats, louder snare and a busier kick; bar 3 adds a kick on the 'and' of 3 and a ghost on the 'a' of 4 (2 steps), bar 4 replaces beat 4 with a tom fill (3 steps), bar 7 moves the open hat from the 'and' of 2 to the 'a' of 3 and clears the 'and' of 4 (3 steps), and bar 8 plays a 2-beat snare and tom fill (8 steps).


## 2. p-funk

```pattern
style: p-funk
card: Funk/Drums/p-funk
genre: Funk
subgenre: p-funk
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-110
kick      : | 9...'....'8...'.6.. |
snare     : | ....'8.2.'....'9.3. |
hatClosed : | 6.4.'6...'6.4.'6... |
hatOpen   : | ....'..5.'....'.... |
```
Laid-back P-Funk cell: kick on the One and beat 3 with a pickup on the 'e' of 4, heavy snare on 2 and 4, ghost notes around it, 8th hats and an open bark on the 'and' of 2.

```pattern
style: p-funk
card: Funk/Drums/p-funk
genre: Funk
subgenre: p-funk
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-110
kick      : | 9...'....'8...'.6.. |
snare     : | ...2'8.2.'....'9.3. |
hatClosed : | 6.4.'6...'6.4.'6... |
hatOpen   : | ....'..5.'....'.... |
tomLow    : | ....'....'....'...7 |
```
Varies grooveA in 2 steps: adds a ghost snare on the 'a' of 1 and a low tom answer on the 'a' of 4.

```pattern
style: p-funk
card: Funk/Drums/p-funk
genre: Funk
subgenre: p-funk
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-110
crash     : | 9...'....'....'.... |9|
kick      : | 9...'....'9...'.... |9|
snare     : | ....'8.2.'...6'7.3. |.|
hatClosed : | 6.4.'6...'6.4.'.... |.|
hatOpen   : | ....'....'....'.... |.|
tomHigh   : | ....'....'....'.7.. |.|
tomMid    : | ....'....'....'..8. |.|
tomLow    : | ....'....'....'...8 |.|
```
Holds the heavy pocket through beat 3, answers with a short snare-and-tom figure from the 'a' of 3 through beat 4 and lands on kick plus crash.


## 3. minneapolis-funk

```pattern
style: minneapolis-funk
card: Funk/Drums/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
kick      : | 9...'..7.'8...'..6. |
snare     : | ..2.'8...'..2.'9... |
hatClosed : | 6343'6343'6343'63.3 |
hatOpen   : | ....'....'....'..5. |
```
Machine-tight Minneapolis cell: clipped kick on the One, the 'and' of 2, beat 3 and the 'and' of 4, dry snare and ghosts, 16th hats and an open hat on the 'and' of 4.

```pattern
style: minneapolis-funk
card: Funk/Drums/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
kick      : | 9...'..7.'8..6'..6. |
snare     : | ..2.'82..'..2.'9... |
hatClosed : | 6343'6343'6343'63.3 |
hatOpen   : | ....'....'....'..5. |
```
Varies grooveA in 2 steps: adds a kick on the 'a' of 3 and a ghost snare on the 'e' of 2.

```pattern
style: minneapolis-funk
card: Funk/Drums/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
crash     : | 9...'....'....'.... |9|
kick      : | 9...'....'9...'.... |9|
snare     : | ..2.'8...'..26'7... |.|
hatClosed : | 6343'6343'634.'.... |.|
hatOpen   : | ....'....'....'.... |.|
tomHigh   : | ....'....'....'.7.. |.|
tomMid    : | ....'....'....'..8. |.|
tomLow    : | ....'....'....'...8 |.|
```
Keeps the machine cell through beat 3, adds a clipped live snare-and-tom burst from the 'a' of 3 through beat 4 and lands on kick plus crash.


## 4. funk-rock

```pattern
style: funk-rock
card: Funk/Drums/funk-rock
genre: Funk
subgenre: funk-rock
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
kick      : | 9.6.'....'9..6'.... |
snare     : | ....'9..2'....'9..2 |
hatClosed : | 7.4.'7.4.'7.4.'7.4. |
```
Funk-rock cell: hard kick on the One and beat 3 with a 16th push after the One and an 'a'-of-3 pickup, loud snare on 2 and 4, 8th hats and two ghost notes.

```pattern
style: funk-rock
card: Funk/Drums/funk-rock
genre: Funk
subgenre: funk-rock
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
kick      : | 9.6.'....'9..6'..6. |
snare     : | ...2'9..2'....'9..2 |
hatClosed : | 7.4.'7.4.'7.4.'7.4. |
```
Varies grooveA in 2 steps: adds a kick pickup on the 'and' of 4 and a ghost snare on the 'a' of 1.

```pattern
style: funk-rock
card: Funk/Drums/funk-rock
genre: Funk
subgenre: funk-rock
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
crash     : | 9...'....'....'.... |9|
kick      : | 9...'....'9...'.... |9|
snare     : | ....'9..2'...6'7..2 |.|
hatClosed : | 7.4.'7.4.'7.4.'.... |.|
tomHigh   : | ....'....'....'.7.. |.|
tomMid    : | ....'....'....'..8. |.|
tomLow    : | ....'....'....'...8 |.|
```
Keeps the riff groove through beat 3, plays a hard snare-and-tom fill from the 'a' of 3 through beat 4 and lands on kick plus crash.


## 5. go-go

```pattern
style: go-go
card: Funk/Drums/go-go
genre: Funk
subgenre: go-go
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
kick      : | 9.....'7.....'8.....'7..... |
snare     : | ....2.'8...2.'....2.'9...2. |
hatClosed : | 6..4..'6..4..'6..4..'6..4.. |
shaker    : | ..3..3'..3..3'..3..3'..3..3 |
```
Swung go-go pocket on the triplet grid: kick on every beat, snare on 2 and 4 with ghost notes between, 8th hats and shaker on the swung 16ths.

```pattern
style: go-go
card: Funk/Drums/go-go
genre: Funk
subgenre: go-go
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
kick      : | 9.....'7..6..'8.....'7..... |
snare     : | ....22'8...2.'....2.'9...2. |
hatClosed : | 6..4..'6..4..'6.....'6..4.. |
hatOpen   : | ......'......'...5..'...... |
shaker    : | ..3..3'..3..3'..3..3'..3..3 |
```
Varies grooveA in 3 steps: adds a kick in beat 2, a ghost snare in beat 1 and an open hat on the fourth triplet of beat 3.

```pattern
style: go-go
card: Funk/Drums/go-go
genre: Funk
subgenre: go-go
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
crash     : | 9.....'......'......'...... |9|
kick      : | 9.....'......'8.....'9..... |9|
snare     : | ....2.'8...2.'....2.'967.2. |.|
hatClosed : | 6..4..'6..4..'6..4..'...... |.|
shaker    : | ..3..3'..3..3'..3..3'...... |.|
tomHigh   : | ......'......'......'...8.. |.|
tomMid    : | ......'......'......'....8. |.|
tomLow    : | ......'......'......'.....9 |.|
```
Keeps the swung pocket through beat 3, answers with a snare-and-tom figure in the last group and lands on kick plus crash.


## 6. jazz-funk

```pattern
style: jazz-funk
card: Funk/Drums/jazz-funk
genre: Funk
subgenre: jazz-funk
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
kick      : | 8...'..6.'8...'..5. |
snare     : | ....'7...'.2..'8..2 |
ride      : | 6.4.'6.4.'6.4.'6.4. |
hatPedal  : | ....'4...'....'4... |
```
Light jazz-funk cell: kick on the One and the 'and' of 2, soft snare on 2 and 4, ride 8ths and hi-hat pedal on the backbeat.

```pattern
style: jazz-funk
card: Funk/Drums/jazz-funk
genre: Funk
subgenre: jazz-funk
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
kick      : | 8...'..6.'8..5'..5. |
snare     : | ....'72..'.2..'8..2 |
ride      : | 6.4.'6.4.'6.4.'6.4. |
hatPedal  : | ....'4...'....'4... |
```
Varies grooveA in 2 steps: adds a kick on the 'a' of 3 and a ghost snare on the 'e' of 2.

```pattern
style: jazz-funk
card: Funk/Drums/jazz-funk
genre: Funk
subgenre: jazz-funk
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-116
crash     : | 9...'....'....'.... |9|
kick      : | 9...'....'9...'.... |9|
snare     : | ....'7...'.2.6'7..2 |.|
ride      : | 6.4.'6.4.'6.4.'.... |.|
hatPedal  : | ....'4...'....'4... |.|
tomHigh   : | ....'....'....'.7.. |.|
tomMid    : | ....'....'....'..8. |.|
tomLow    : | ....'....'....'...8 |.|
```
Keeps the light ride groove through beat 3, plays a soft snare-and-tom figure from the 'a' of 3 through beat 4 and lands on kick plus crash.


## 7. boogie

```pattern
style: boogie
card: Funk/Drums/boogie
genre: Funk
subgenre: boogie
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
kick      : | 9...'7...'8...'7... |
snare     : | ....'8...'....'9.2. |
hatClosed : | 5...'....'5...'.... |
hatOpen   : | ..6.'..6.'..6.'..6. |
shaker    : | .3.3'.3.3'.3.3'.3.3 |
```
Four-on-the-floor boogie cell: kick on every beat, clap-like snare on 2 and 4, open hats on every offbeat 8th and shaker 16ths.

```pattern
style: boogie
card: Funk/Drums/boogie
genre: Funk
subgenre: boogie
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
kick      : | 9...'7...'8.6.'7... |
snare     : | ..2.'8...'....'9.2. |
hatClosed : | 5...'....'5...'.... |
hatOpen   : | ..6.'..6.'..6.'..6. |
shaker    : | .3.3'.3.3'.3.3'.3.3 |
```
Varies grooveA in 2 steps: adds a kick on the 'and' of 3 and a ghost snare on the 'and' of 1.

```pattern
style: boogie
card: Funk/Drums/boogie
genre: Funk
subgenre: boogie
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
crash     : | 9...'....'....'.... |9|
kick      : | 9...'....'9...'.... |9|
snare     : | ....'8...'...6'7.2. |.|
hatClosed : | 5...'....'5...'.... |.|
hatOpen   : | ....'....'....'.... |.|
shaker    : | .3.3'.3.3'.3.3'.... |.|
tomHigh   : | ....'....'....'.7.. |.|
tomMid    : | ....'....'....'..8. |.|
tomLow    : | ....'....'....'...8 |.|
```
Keeps the four-on-the-floor groove through beat 3, adds a machine-like snare-and-tom burst from the 'a' of 3 through beat 4 and lands on kick plus crash.

