# South-Asian / Drums: Pattern Figures

Structure-only idiomatic drum figures for all six South-Asian styles. Drums here means dhol, tabla and dholak vocabulary transferred to a kit, not a rock kit: the low drum maps to kick, the high drum to snare or rim, and the tirkit runs to toms. Real timing and velocity feel come from recorded performances (see `_datasets/`).

## 1. bhangra

```pattern
style: bhangra
card: South-Asian/Drums/bhangra
genre: South-Asian
subgenre: bhangra
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-168
kick      : | 9...'..7.'8...'...6 |
snare     : | ....'7...'....'7... |
hatClosed : | 6.5.'6.5.'6.5.'6.4. |
```
Main bhangra chaal: dham (kick) on 1, the 'and' of 2 and 3, with a pickup on the 'a' of 4; ta (snare) on 2 and 4; the hats keep a light 8th pulse.

```pattern
style: bhangra
card: South-Asian/Drums/bhangra
genre: South-Asian
subgenre: bhangra
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-168
kick      : | 9...'..7.'8..5'...6 |
snare     : | ....'7...'....'7... |
hatClosed : | 6.5.'6.5.'6.5.'6... |
hatOpen   : | ....'....'....'..5. |
```
Varies grooveA in 2 steps: adds a dham on the 'a' of 3 and turns the 'and' of 4 hat into an open-hat lift.

```pattern
style: bhangra
card: South-Asian/Drums/bhangra
genre: South-Asian
subgenre: bhangra
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 148-168
kick      : | 9...'..7.'8...'.... |9|
snare     : | ....'7...'....'5... |.|
tomHigh   : | ....'....'....'.5.. |.|
tomMid    : | ....'....'....'..56 |.|
hatClosed : | 6.5.'6.5.'6.5.'.... |.|
crash     : | ....'....'....'.... |9|
```
Holds the chaal through beat 3, plays a tirkit run of toms and snare across beat 4, and lands on kick plus crash.

```pattern
style: bhangra
card: South-Asian/Drums/bhangra
genre: South-Asian
subgenre: bhangra
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-165
progression: | Dm | Dm | Bb | C | Dm | Dm | Gm | A7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick      : | 9...'..7.'8...'...6 | 9...'..7.'8...'...6 | 9...'..7.'8..5'...6 | 9...'..7.'8...'...6 | 9...'..7.'8...'...6 | 9...'..7.'8...'...6 | 9...'..7.'8..5'...6 | 9...'..7.'8...'9... |
snare     : | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'5.67 | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'5678 |
tomHigh   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.5.. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..6.'.... |
tomMid    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..6. | ....'....'...6'.... |
hatClosed : | 6.5.'6.5.'6.5.'6.4. | 6.5.'6.5.'6.5.'6.4. | 6.5.'6.5.'6.5.'6... | 6.5.'6.5.'6.5.'.... | 6.5.'6.5.'6.5.'6.4. | 6.5.'6.5.'6.5.'6.4. | 6.5.'6.5.'6.5.'6.4. | 6.5.'6.5.'6.5.'.... |
```
Bars 1, 2, 5 and 6 anchor the chaal; bar 3 adds a dham on the 'a' of 3 and an open-hat lift on the 'and' of 4 (2 steps); bar 4 keeps its small fill inside the last group with a snare and tom pickup; bar 7 adds the same dham plus a tom answer on the 'and' of 4 (2 steps); bar 8 runs a tirkit fill from the 'and' of 3 to the end and drops the hats.

```pattern
style: bhangra
card: South-Asian/Drums/bhangra
genre: South-Asian
subgenre: bhangra
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-165
progression: | Bb | C | Dm | Dm | Bb | C | A7 | Dm |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick      : | 9...'..8.'9...'...7 | 9...'..8.'9...'...7 | 9...'..8.'9..5'...7 | 9...'..8.'9...'...7 | 9...'..8.'9...'...7 | 9...'..8.'9...'...7 | 9...'..8.'9..5'...7 | 9...'..8.'9...'9... |
snare     : | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8..6 | ....'8...'....'8.89 | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8899 |
clap      : | ....'6...'....'6... | ....'6...'....'6... | ....'6...'....'6... | ....'6...'....'6... | ....'6...'....'6... | ....'6...'....'6... | ....'6...'....'6.5. | ....'6...'....'6... |
hatClosed : | 7.6.'..6.'7.6.'..5. | 7.6.'..6.'7.6.'..5. | 7.6.'..6.'7.6.'..5. | 7.6.'..6.'7.6.'.... | 7.6.'..6.'7.6.'..5. | 7.6.'..6.'7.6.'..5. | 7.6.'..6.'7.6.'..5. | 7.6.'..6.'7.6.'.... |
tomHigh   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.7.. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..7.'.... |
tomMid    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'...7'.... |
```
Chorus8 lifts over verse8 with a bar-1 crash, louder dham and ta, boliyan claps on 2 and 4, and a tighter hat pattern; bar 3 adds a dham on the 'a' of 3 and a ta pickup on the 'a' of 4 (2 steps); bar 4 puts a tom and snare lift in the last group; bar 7 adds the dham on the 'a' of 3 and a clap on the 'and' of 4 (2 steps); bar 8 drops the hats and runs a four-hit snare and tom fill into the next section.

## 2. bollywood-pop

```pattern
style: bollywood-pop
card: South-Asian/Drums/bollywood-pop
genre: South-Asian
subgenre: bollywood-pop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-122
kick      : | 9...'...6'8.6.'.... |
snare     : | ....'8...'....'8... |
clap      : | ....'6...'....'6... |
snareRim  : | ....'..5.'....'..5. |
hatClosed : | 5.4.'..4.'5.4.'..4. |
```
Main Hindi film-pop groove: dha (kick) on 1, the 'a' of 2, 3 and the 'and' of 3; snare and clap on 2 and 4; dholak-style na on the rim at the 'and' of 2 and 4; hats only where the hands allow.

```pattern
style: bollywood-pop
card: South-Asian/Drums/bollywood-pop
genre: South-Asian
subgenre: bollywood-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-122
kick      : | 9...'...6'8.6.'..5. |
snare     : | ....'8...'....'8... |
clap      : | ....'6...'....'6... |
snareRim  : | ....'..5.'....'..5. |
hatClosed : | 5.4.'..4.'5.4.'..4. |
hatOpen   : | ....'....'....'...6 |
```
Varies grooveA in 2 steps: adds a kick pickup on the 'and' of 4 and opens the last hat on the 'a' of 4.

```pattern
style: bollywood-pop
card: South-Asian/Drums/bollywood-pop
genre: South-Asian
subgenre: bollywood-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-122
kick      : | 9...'...6'8.6.'.... |9|
snare     : | ....'8...'....'5.67 |.|
tomMid    : | ....'....'....'.6.. |.|
clap      : | ....'6...'....'.... |.|
snareRim  : | ....'..5.'....'.... |.|
hatClosed : | 5.4.'..4.'5.4.'.... |.|
crash     : | ....'....'....'.... |9|
```
Holds the theka through beat 3, plays a snare and tom pickup in beat 4, and lands on kick plus crash.

## 3. filmi-classic

```pattern
style: filmi-classic
card: South-Asian/Drums/filmi-classic
genre: South-Asian
subgenre: filmi-classic
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
kick      : | 7...'....'6...'.... |
sideStick : | ....'6...'....'6... |
ride      : | 4.3.'4.3.'4.3.'4.3. |
tomHigh   : | ....'....'....'..5. |
```
Classic filmi two-feel: soft kick on 1 and 3, side-stick on 2 and 4, low ride 8ths, and a bongo-style tom answer on the 'and' of 4.

```pattern
style: filmi-classic
card: South-Asian/Drums/filmi-classic
genre: South-Asian
subgenre: filmi-classic
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
kick      : | 7...'..5.'6...'.... |
sideStick : | ....'6...'....'6... |
ride      : | 4.3.'4.3.'4.3.'4.3. |
tomMid    : | ....'....'....'..4. |
```
Varies grooveA in 2 steps: adds a soft kick on the 'and' of 2 and answers on the tom in the last beat.

```pattern
style: filmi-classic
card: South-Asian/Drums/filmi-classic
genre: South-Asian
subgenre: filmi-classic
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
kick      : | 7...'....'6...'.... |9|
sideStick : | ....'6...'....'.... |.|
tomHigh   : | ....'....'....'5.6. |.|
tomMid    : | ....'....'....'.5.6 |.|
ride      : | 4.3.'4.3.'4.3.'.... |.|
crash     : | ....'....'....'.... |8|
```
Holds the two-feel through beat 3, plays a bongo-style tom figure across beat 4, and lands on kick plus a soft crash.

## 4. qawwali

```pattern
style: qawwali
card: South-Asian/Drums/qawwali
genre: South-Asian
subgenre: qawwali
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-128
kick      : | 9...'....'8...'.... |
clap      : | 7...'....'5...'.... |
snareRim  : | ..5.'..5.'..5.'..5. |
snareGhost: | ...3'...3'...3'...3 |
```
Qawwali kaharva frame: dholak dum (kick) on 1 and 3; the party clap on 1 and a damped khali clap on 3; ta on the rim and ka as a ghost, flowing through the offbeats. No backbeat, no hats.

```pattern
style: qawwali
card: South-Asian/Drums/qawwali
genre: South-Asian
subgenre: qawwali
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-128
kick      : | 9...'....'8...'.... |
clap      : | 7...'....'5...'6... |
snareRim  : | ..5.'..5.'..5.'56.. |
snareGhost: | ...3'...3'...3'...3 |
```
Varies grooveA in 2 steps: adds a clap on beat 4 and a double rim stroke on beat 4 and the 'e' of 4, the beginning of a tihai.

```pattern
style: qawwali
card: South-Asian/Drums/qawwali
genre: South-Asian
subgenre: qawwali
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-128
kick      : | 9...'....'8...'.... |9|
clap      : | 7...'....'5...'.... |.|
snareRim  : | ..5.'..5.'..5.'5678 |.|
snareGhost: | ...3'...3'...3'.... |.|
```
Holds the frame through beat 3, plays a rising rim tihai across beat 4, and lands on the dholak dum alone. No crash; qawwali ends on sam, not on a cymbal.

## 5. indian-fusion

```pattern
style: indian-fusion
card: South-Asian/Drums/indian-fusion
genre: South-Asian
subgenre: indian-fusion
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-114
kick      : | 8...'..5.'7..5'.... |
snare     : | ....'6...'....'6... |
hatClosed : | 5.4.'5.4.'5.4.'5.4. |
snareGhost: | ..3.'..3.'..3.'..3. |
```
Fusion 4/4: a light jazz-rock kick with a push on the 'and' of 2, a dry snare on 2 and 4, 8th hats, and tabla-derived na ghosts on the offbeats. The odd-meter fusion repertoire is out of scope for this card.

```pattern
style: indian-fusion
card: South-Asian/Drums/indian-fusion
genre: South-Asian
subgenre: indian-fusion
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-114
kick      : | 8...'..5.'7..5'..6. |
snare     : | ....'6...'....'6... |
hatClosed : | 5.4.'5.4.'5.4.'5... |
snareGhost: | ..3.'..3.'..3.'..3. |
tomMid    : | ....'....'....'..5. |
```
Varies grooveA in 2 steps: adds a kick on the 'e' of 4 and a tabla-style tom answer on the 'and' of 4.

```pattern
style: indian-fusion
card: South-Asian/Drums/indian-fusion
genre: South-Asian
subgenre: indian-fusion
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-114
kick      : | 8...'..5.'7..5'.... |9|
snare     : | ....'6...'....'6... |.|
snareGhost: | ..3.'..3.'..3.'.... |.|
tomHigh   : | ....'....'....'5.6. |.|
tomMid    : | ....'....'....'.5.6 |.|
hatClosed : | 5.4.'5.4.'5.4.'.... |.|
crash     : | ....'....'....'.... |9|
```
Holds the groove through beat 3, plays a tabla-style tom figure across beat 4, and lands on kick plus crash.

## 6. desi-hip-hop

```pattern
style: desi-hip-hop
card: South-Asian/Drums/desi-hip-hop
genre: South-Asian
subgenre: desi-hip-hop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 86-94
kick      : | 8...'..6.'8...'.... |
snare     : | ....'7...'....'7... |
hatClosed : | 4.3.'4.3.'4.3.'4.3. |
```
Desi boom-bap: kick on 1, the 'a' of 2 and 3; snare on 2 and 4; straight 8th hats with a soft offbeat. No swing in this card; the dhol sample sits on top of this frame.

```pattern
style: desi-hip-hop
card: South-Asian/Drums/desi-hip-hop
genre: South-Asian
subgenre: desi-hip-hop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 86-94
kick      : | 8...'..6.'8..5'.... |
snare     : | ....'7...'....'7... |
hatClosed : | 4.3.'4.3.'4.3.'4... |
hatOpen   : | ....'....'....'...4 |
```
Varies grooveA in 2 steps: adds a kick on the 'a' of 3 and turns the last hat into an open hat.

```pattern
style: desi-hip-hop
card: South-Asian/Drums/desi-hip-hop
genre: South-Asian
subgenre: desi-hip-hop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 86-94
kick      : | 8...'..6.'8...'.... |9|
snare     : | ....'7...'....'5567 |.|
hatClosed : | 4.3.'4.3.'4.3.'.... |.|
crash     : | ....'....'....'.... |9|
```
Holds the frame through beat 3, plays a snare pickup in beat 4, and lands on kick plus crash.
