# Gospel / Drums: Pattern Figures

Structure-only idiomatic drum figures for all six Gospel styles. No open dataset covers gospel drums (see `sources.md`); timing and velocity feel must come from recordings.

## 1. traditional-gospel (Kantus id: `gospel`)

```pattern
style: gospel
card: Gospel/Drums/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-84
kick     : | 8...'....'7...'.... |
snare    : | ....'7...'....'8... |
ride     : | 6.5.'6.5.'6.5.'6.5. |
hatPedal : | ....'4...'....'4... |
```
Main 4/4 traditional gospel groove: ride on 8th notes, kick on 1 and 3, snare on 2 and 4, hi-hat foot marking the backbeat.

```pattern
style: gospel
card: Gospel/Drums/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-84
kick     : | 8...'....'7.5.'.... |
snare    : | ....'7...'....'8..2 |
ride     : | 6.5.'6.5.'6.5.'6.5. |
hatPedal : | ....'4...'....'4... |
```
Varies grooveA in 2 steps: adds a soft kick on the 'and' of 3 and a ghost snare on the last 16th.

```pattern
style: gospel
card: Gospel/Drums/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 66-84
kick     : | 8...'....'7...'.... | 9 |
snare    : | ....'7...'....'.6.7 | . |
tomHigh  : | ....'....'....'6... | . |
tomMid   : | ....'....'....'..7. | . |
ride     : | 6.5.'6.5.'6.5.'.... | . |
hatPedal : | ....'4...'....'4... | . |
crash    : | ....'....'....'.... | 9 |
```
Rides through beat 3, then plays a 1-beat snare and tom fill in beat 4 and lands on kick plus crash.

```pattern
style: gospel
card: Gospel/Drums/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-88
progression: | Eb | Cm7 | Fm7 | Bb7 | Eb | Ab | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash    : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick     : | 8...'....'7...'.... | 8...'....'7...'.... | 8...'..6.'7...'.... | 8...'....'7...'.... | 8...'....'7...'.... | 8...'....'7...'.... | 8...'..6.'7...'.... | 8...'....'7...'.... |
snare    : | ....'7...'....'8... | ....'7...'....'8... | ....'7...'....'8... | ....'7...'....'876. | ....'7...'....'8... | ....'7...'....'8... | ....'7...'....'8..2 | ....'7...'....'8..7 |
tomHigh  : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.6.. |
tomMid   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..7. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..7. |
tomLow   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...8 |
ride     : | ..5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6... | 6.5.'6.5.'6.5.'6... | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'.... |
hatPedal : | ....'4...'....'4... | ....'4...'....'4... | ....'4...'....'4... | ....'4...'....'4... | ....'4...'....'4... | ....'4...'....'4... | ....'4...'....'4... | ....'4...'....'4... |
hatOpen  : | ....'....'....'.... | ....'....'....'.... | ....'....'....'..5. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
```
Bars 1, 2, 5 and 6 ride the anchor; bar 3 adds a kick on the 'and' of 2 and opens the hat on the 'and' of 4 (2 steps); bar 4 plays a 1-beat snare and tom fill inside its last beat; bar 7 adds the same kick push plus a ghost snare on the last 16th (2 steps); bar 8 opens into a 2-beat tom run into the chorus.

```pattern
style: gospel
card: Gospel/Drums/traditional-gospel
genre: Gospel
subgenre: traditional-gospel
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-92
progression: | Ab | Bb | Eb | Cm7 | Fm7 | Bb7 | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick      : | 9..7'....'9..7'.... | 9..7'....'9..7'.... | 9..7'..6.'9..7'.... | 9..7'....'9..7'.5.. | 9..7'....'9..7'.... | 9..7'....'9..7'.... | 9..7'..6.'9..7'.... | 9..6'....'8...'.... |
snare     : | ....'9...'....'9..3 | ....'9...'....'9..3 | ....'9...'....'6..3 | ....'9...'....'9..7 | ....'9...'....'9..3 | ....'9...'....'9..3 | ....'9...'....'9..7 | ....'9...'....'9... |
tomHigh   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.7.. |
tomMid    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..8. |
tomLow    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...9 |
hatClosed : | ..5.'7.5.'8.5.'7... | 8.5.'7.5.'8.5.'7... | 8.5.'7.5.'8.5.'7... | 8.5.'7.5.'8.5.'7... | 8.5.'7.5.'8.5.'7... | 8.5.'7.5.'8.5.'7... | 8.5.'7.5.'8.5.'7... | 8.5.'7.5.'8.5.'.... |
hatOpen   : | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'.... |
```
Chorus lifts over the verse with a bar-1 crash, a busier kick (1, the 'a' of 1, 3, the 'a' of 3), an open hat on the 'and' of 4 and a harder backbeat; bar 3 adds a kick on the 'and' of 2 and a ghosted snare (2 steps); bar 4 adds a kick pickup and a snare push in its last beat; bar 7 repeats the bar-3 kick and turns the last 16th into a snare push; bar 8 runs snare and three toms across the last 2 beats.

## 2. quartet

```pattern
style: quartet
card: Gospel/Drums/quartet
genre: Gospel
subgenre: quartet
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-112
kick      : | 8...'....'7...'.... |
snare     : | ....'8...'....'9... |
clap      : | ....'5...'....'5... |
ride      : | 6...'....'6...'.... |
hatClosed : | ..4.'..4.'..4.'..4. |
```
Two-beat quartet groove: kick on 1 and 3, snare and camp-meeting claps together on 2 and 4, ride marking the downbeats and closed hats on the offbeats.

```pattern
style: quartet
card: Gospel/Drums/quartet
genre: Gospel
subgenre: quartet
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-112
kick      : | 8...'..6.'7...'.... |
snare     : | ....'8...'....'9... |
clap      : | ....'5...'....'5... |
ride      : | 6...'....'6...'.... |
hatClosed : | ..4.'..4.'..4.'.... |
hatOpen   : | ....'....'....'..4. |
```
Varies grooveA in 2 steps: adds a kick on the 'and' of 2 and opens the hat on the 'and' of 4.

```pattern
style: quartet
card: Gospel/Drums/quartet
genre: Gospel
subgenre: quartet
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-112
kick      : | 8...'....'7...'.... | 9 |
snare     : | ....'8...'....'7567 | . |
clap      : | ....'5...'....'5... | . |
ride      : | 6...'....'6...'.... | . |
hatClosed : | ..4.'..4.'..4.'.... | . |
crash     : | ....'....'....'.... | 9 |
```
Keeps the two-beat groove through beat 3, then plays a press-roll snare fill across beat 4 and lands on kick plus crash.

```pattern
style: quartet
card: Gospel/Drums/quartet
genre: Gospel
subgenre: quartet
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
progression: | Eb | Cm7 | Fm7 | Bb7 | Eb | Ab | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick      : | 8...'....'7...'.... | 8...'....'7...'.... | 8...'..6.'7...'.... | 8...'....'7...'.... | 8...'....'7...'.... | 8...'....'7...'.... | 8...'..6.'7...'.... | 8...'..6.'7..5'.... |
snare     : | ....'8...'....'9... | ....'8...'....'9... | ....'8...'....'9... | ....'8...'....'7567 | ....'8...'....'9... | ....'8...'....'9... | ....'8...'....'9..2 | ....'8...'....'7567 |
clap      : | ....'5...'....'5... | ....'5...'....'5... | ....'5...'....'5... | ....'5...'....'5... | ....'5...'....'5... | ....'5...'....'5... | ....'5...'....'5... | ....'5...'....'5... |
ride      : | 6...'....'6...'.... | 6...'....'6...'.... | 6...'....'6...'.... | 6...'....'6...'.... | 6...'....'6...'.... | 6...'....'6...'.... | 6...'....'6...'.... | 6...'....'6...'.... |
hatClosed : | ..4.'..4.'..4.'..4. | ..4.'..4.'..4.'..4. | ..4.'..4.'..4.'..4. | ..4.'..4.'..4.'.... | ..4.'..4.'..4.'..4. | ..4.'..4.'..4.'..4. | ..4.'..4.'..4.'..4. | ..4.'..4.'....'.... |
```
Bars 1, 2, 5 and 6 keep the two-beat anchor; bar 3 adds a kick on the 'and' of 2; bar 4 turns beat 4 into a press roll; bar 7 adds the same kick push plus a ghost snare on the last 16th; bar 8 carries the press roll into the last beat and leaves the claps to land the section.

```pattern
style: quartet
card: Gospel/Drums/quartet
genre: Gospel
subgenre: quartet
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-116
progression: | Ab | Bb | Eb | Cm7 | Fm7 | Bb7 | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick      : | 9...'..6.'8..5'.... | 9...'..6.'8..5'.... | 9..6'..6.'8..5'.... | 9...'..6.'8..5'.6.. | 9...'..6.'8..5'.... | 9...'..6.'8..5'.... | 9..6'..6.'8..5'.... | 9...'..6.'8...'.... |
snare     : | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9..7 | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'7689 |
clap      : | ....'6...'....'6... | ....'6...'....'6... | ....'6...'....'6... | ....'6...'....'6... | ....'6...'....'6... | ....'6...'....'6... | ....'6...'....'6... | ....'6...'....'6... |
ride      : | 7...'....'7...'.... | 7...'....'7...'.... | 7...'....'7...'.... | 7...'....'7...'.... | 7...'....'7...'.... | 7...'....'7...'.... | 7...'....'7...'.... | 7...'....'....'.... |
hatClosed : | ..4.'..4.'..4.'.... | ..4.'..4.'..4.'.... | ..4.'..4.'..4.'.... | ..4.'..4.'..4.'.... | ..4.'..4.'..4.'.... | ..4.'..4.'..4.'.... | ..4.'..4.'..4.'.... | ..4.'..4.'....'.... |
hatOpen   : | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'.... |
```
Chorus lifts with a bar-1 crash, a rolling kick on 1, the 'and' of 2, 3 and the 'a' of 3, harder snare and claps, and a faster tambourine-style hat; bar 3 adds a kick on the 'a' of 1 (1 step); bar 4 adds a kick pickup and a snare push in its last beat; bar 7 repeats the bar-3 push; bar 8 runs a press roll and tom landing across the last 2 beats.

## 3. contemporary-gospel

```pattern
style: contemporary-gospel
card: Gospel/Drums/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-96
kick       : | 9..6'....'8.6.'..5. |
snare      : | ....'8...'....'9... |
snareGhost : | ....'...2'....'...2 |
hatClosed  : | 7354'6353'7353'6453 |
```
Modern gospel pocket: kick on 1, the 'a' of 1, 3, the 'and' of 3 and the 'and' of 4; backbeat on 2 and 4 with ghost notes on the 'a' of 2 and the last 16th; 16th hats with accent on the downbeats.

```pattern
style: contemporary-gospel
card: Gospel/Drums/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-96
kick       : | 9..6'..5.'8.6.'..5. |
snare      : | ....'8...'....'9... |
snareGhost : | ....'...2'....'...2 |
hatClosed  : | 7354'6353'7353'64.3 |
hatOpen    : | ....'....'....'..5. |
```
Varies grooveA in 2 steps: adds a kick on the 'and' of 2 and replaces the beat-4 hat with an open hat.

```pattern
style: contemporary-gospel
card: Gospel/Drums/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-96
kick       : | 9..6'....'8...'.... | 9 |
snare      : | ....'8...'....'86.. | . |
snareGhost : | ....'...2'....'...3 | . |
tomHigh    : | ....'....'....'..7. | . |
tomMid     : | ....'....'....'...6 | . |
hatClosed  : | 7354'6353'7353'.... | . |
crash      : | ....'....'....'.... | 9 |
```
Holds the pocket through beat 3, then plays a linear 16th fill (snare, snare, high tom, mid tom) in beat 4 and lands on kick plus crash.

```pattern
style: contemporary-gospel
card: Gospel/Drums/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-96
progression: | Eb | Cm7 | Fm7 | Bb7 | Eb | Ab | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash      : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick       : | 9..6'....'8.6.'..5. | 9..6'....'8.6.'..5. | 9..6'..5.'8.6.'..5. | 9..6'....'8.6.'..5. | 9..6'....'8.6.'..5. | 9..6'....'8.6.'..5. | 9..6'..5.'8.6.'..5. | 9..6'....'8.6.'.... |
snare      : | ....'8...'....'9... | ....'8...'....'9... | ....'8...'....'9... | ....'8...'....'967. | ....'8...'....'9... | ....'8...'....'9... | ....'8...'....'9... | ....'8...'....'96.. |
snareGhost : | ....'...2'....'...2 | ....'...2'....'...2 | ....'...2'....'...2 | ....'...2'....'.... | ....'...2'....'...2 | ....'...2'....'...2 | ....'...3'....'...2 | ....'...2'....'.... |
tomHigh    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..7. |
tomMid     : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...7 | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...6 |
tomLow     : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'...7'.... |
hatClosed  : | 7354'6353'7353'6453 | 7354'6353'7353'6453 | 7354'6353'7353'6453 | 7354'6353'7353'6453 | 7354'6353'7353'6453 | 7354'6353'7353'6453 | 7354'6353'7353'6453 | 7354'6353'7353'6453 |
```
Bars 1, 2, 5 and 6 keep the 16th-note pocket; bar 3 adds a kick on the 'and' of 2 (1 step); bar 4 moves the last beat to snare and tom (3 steps); bar 7 adds the same kick push plus a louder ghost on the 'a' of 2 (2 steps); bar 8 plays a 2-beat linear run into the chorus.

```pattern
style: contemporary-gospel
card: Gospel/Drums/contemporary-gospel
genre: Gospel
subgenre: contemporary-gospel
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-104
progression: | Ab | Bb | Eb | Cm7 | Fm7 | Bb7 | Eb | Bb7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash      : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick       : | 9..6'..6.'9..6'..5. | 9..6'..6.'9..6'..5. | 9..6'..6.'9..6'.55. | 9..6'..6.'9..6'.55. | 9..6'..6.'9..6'..5. | 9..6'..6.'9..6'..5. | 9..6'..6.'9..6'.55. | 9..6'....'9...'.... |
snare      : | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'97.. | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'97.. |
snareGhost : | ....'...2'....'...2 | ....'...2'....'...2 | ....'...3'....'...2 | ....'...2'....'.... | ....'...2'....'...2 | ....'...2'....'...2 | ....'...3'....'...2 | ....'...2'....'.... |
tomHigh    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..8. |
tomMid     : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...9 |
hatClosed  : | 8465'7464'8464'75.4 | 8465'7464'8464'75.4 | 8465'7464'8464'75.4 | 8465'7464'8464'75.4 | 8465'7464'8464'75.4 | 8465'7464'8464'75.4 | 8465'7464'8464'75.4 | 8465'7464'8...'.... |
hatOpen    : | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'.... |
```
Chorus lifts with a crash, a busier kick including the 'and' of 2 and the 'a' of 3, harder snare, brighter hats and an open hat on the 'and' of 4; bar 3 adds a kick push on the 'e' of 4 and a louder ghost (2 steps); bar 4 adds a snare push in its last beat; bar 7 repeats the bar-3 push; bar 8 runs a linear 16th fill over the last 2 beats.

## 4. praise-break

```pattern
style: praise-break
card: Gospel/Drums/praise-break
genre: Gospel
subgenre: praise-break
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-156
kick     : | 9..7'8..7'9..7'8..7 |
snare    : | ....'9...'....'9... |
rideBell : | 7.6.'7.6.'7.6.'7.6. |
hatPedal : | ....'6...'....'6... |
```
Shout groove: kick on every beat with 16th pushes, hard snare on 2 and 4, ride bell on 8ths, hi-hat foot on the backbeat.

```pattern
style: praise-break
card: Gospel/Drums/praise-break
genre: Gospel
subgenre: praise-break
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-156
kick     : | 9..7'8.77'9..7'8.67 |
snare    : | ....'9...'....'9... |
rideBell : | 7.6.'7.6.'7.6.'7... |
hatOpen  : | ....'....'....'..6. |
hatPedal : | ....'6...'....'6... |
```
Varies grooveA in 2 steps: adds a kick on the 'and' of 2 and moves the ride bell on the 'and' of 4 to an open hat.

```pattern
style: praise-break
card: Gospel/Drums/praise-break
genre: Gospel
subgenre: praise-break
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-156
kick     : | 9...'8...'9...'.... | 9 |
snare    : | ....'9...'....'87.. | . |
tomHigh  : | ....'....'....'..8. | . |
tomMid   : | ....'....'....'...7 | . |
rideBell : | 7.6.'7.6.'7.6.'.... | . |
hatPedal : | ....'6...'....'6... | . |
crash    : | ....'....'....'.... | 9 |
```
Plays the shout through beat 3, then a 16th-note snare and tom fill across beat 4, landing on kick plus crash.

## 5. gospel-shuffle

```pattern
style: gospel-shuffle
card: Gospel/Drums/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: grooveA
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 88-112
kick      : | 9..'...'8..'... |
snare     : | ...'8..'...'9.. |
ride      : | 7..'6..'7..'6.. |
hatClosed : | ..4'..4'..4'..4 |
```
12/8 gospel shuffle: ride on the four beats, closed hat on the third triplet of each beat, kick on 1 and 3, snare on 2 and 4.

```pattern
style: gospel-shuffle
card: Gospel/Drums/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: grooveB
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 88-112
kick      : | 9..'..6'8..'... |
snare     : | ...'8..'...'9.. |
ride      : | 7..'6..'7..'6.. |
hatClosed : | ..4'..4'..4'... |
hatOpen   : | ...'...'...'..5 |
```
Varies grooveA in 2 steps: adds a kick on the third triplet of 2 and opens the hat on the last triplet of 4.

```pattern
style: gospel-shuffle
card: Gospel/Drums/gospel-shuffle
genre: Gospel
subgenre: gospel-shuffle
part: fill1Bar
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 88-112
kick      : | 9..'...'8..'... | 9 |
snare     : | ...'8..'...'75. | . |
tomMid    : | ...'...'...'.8. | . |
tomLow    : | ...'...'...'..9 | . |
ride      : | 7..'6..'7..'6.. | . |
hatClosed : | ..4'..4'...'... | . |
crash     : | ...'...'...'... | 9 |
```
Keeps the shuffle through beat 2, then plays a triplet snare and tom fill across beats 3 and 4 and lands on kick plus crash.

## 6. worship

```pattern
style: worship
card: Gospel/Drums/worship
genre: Gospel
subgenre: worship
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-72
kick      : | 5...'....'4...'.... |
sideStick : | ....'....'5...'.... |
hatClosed : | 3.2.'3.2.'3.2.'3.2. |
```
Half-time worship groove: soft kick on 1 and 3, side stick on 3, quiet 8th hats; no fill and no crash.

```pattern
style: worship
card: Gospel/Drums/worship
genre: Gospel
subgenre: worship
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-72
kick      : | 5...'....'4...'..3. |
sideStick : | ....'....'5...'.... |
hatClosed : | 3.2.'3...'3.2.'3.2. |
hatOpen   : | ....'..3.'....'.... |
```
Varies grooveA in 2 steps: adds a soft kick pickup on the last 16th and opens the hat on the 'and' of 2.

```pattern
style: worship
card: Gospel/Drums/worship
genre: Gospel
subgenre: worship
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-72
kick      : | 5...'....'....'.... | 6 |
sideStick : | ....'....'5...'.... | . |
snare     : | ....'....'....'.4.. | . |
tomMid    : | ....'....'....'..4. | . |
tomLow    : | ....'....'....'...5 | . |
hatClosed : | 3.2.'3.2.'3.2.'.... | . |
crash     : | ....'....'....'.... | 6 |
```
Keeps the soft half-time feel, then plays a low 2-step tom pickup in the last beat and lands on a soft kick and crash.
