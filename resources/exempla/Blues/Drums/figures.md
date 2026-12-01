# Blues / Drums: Pattern Figures

Structure-only idiomatic drum figures for all six Blues styles. Real timing and velocity curves are measured separately from recorded performances (see `_datasets/`). Shuffles use the 24-step triplet grid; the slow blues uses the 12-step 12/8 grid.

## 1. chicago-shuffle (Kantus id: `blues`)

```pattern
style: blues
card: Blues/Drums/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
kick          : | 9.....'......'7.....'...... |
snare         : | ......'7.....'......'7..... |
hatPedal      : | ......'5.....'......'5..... |
ride          : | 7...3.'5...3.'7...3.'5...3. |
```
Main one-bar Chicago shuffle: kick on 1 and 3, dry snare on 2 and 4, ride playing the long-short triplets, hi-hat foot closing on the backbeat.

```pattern
style: blues
card: Blues/Drums/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
kick          : | 9.....'....5.'7.....'...... |
snare         : | ......'7.....'......'7....2 |
hatPedal      : | ......'5.....'......'5..... |
ride          : | 7...3.'5...3.'7...3.'5...3. |
```
Varies grooveA in 2 steps: a kick push on the swung eighth of beat 2 and a light snare ghost on the last triplet of beat 4.

```pattern
style: blues
card: Blues/Drums/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
kick          : | 8.....'......'7.....'......|9|
snare         : | ......'5.....'......'7.67..|.|
hatPedal      : | ......'5.....'......'......|.|
ride          : | 6...3.'5...3.'6...3.'......|.|
crash         : | ......'......'......'......|9|
tomHigh       : | ......'......'......'.....7|.|
```
Holds the shuffle through beat 3, plays a triplet snare fill in beat 4 with a high-tom pickup, and lands on kick plus crash.

```pattern
style: blues
card: Blues/Drums/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
progression: | A7 | A7 | D7 | D7 | A7 | A7 | E7 | D7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick          : | 9.....'......'7.....'...... | 9.....'......'7.....'...... | 9.....'....5.'7.....'...... | 9.....'......'7.....'...... | 9.....'......'7.....'...... | 9.....'......'7.....'...... | 9.....'......'7.....'....5. | 9.....'......'7.....'....6. |
snare         : | ......'7.....'......'7..... | ......'7.....'......'7..... | ......'7.....'......'7..... | ......'7.....'......'7.5.6. | ......'7.....'......'7..... | ......'7.....'......'7..... | ......'7.....'......'7..... | ......'5.....'......'7.7.89 |
hatPedal      : | ......'5.....'......'5..... | ......'5.....'......'5..... | ......'5.....'......'5..... | ......'5.....'......'5..... | ......'5.....'......'5..... | ......'5.....'......'5..... | ......'5.....'......'5..... | ......'5.....'......'...... |
ride          : | 7...3.'5...3.'7...3.'5...3. | 7...3.'5...3.'7...3.'5...3. | 7...3.'5...3.'7...3.'5...3. | 7...3.'5...3.'7...3.'5..... | 7...3.'5...3.'7...3.'5...3. | 7...3.'5...3.'7...3.'5...3. | 7...3.'5...3.'7...3.'5...3. | 7...3.'5...3.'6...3.'...... |
tomHigh       : | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'.6.6.. |
tomMid        : | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'..5... |
```
Bars 1, 2, 5 and 6 anchor the shuffle; bar 3 adds the swung kick push (1 step); bar 4 replaces the last ride with a two-note snare fill (2 steps, last group only); bar 7 adds a kick on the last triplet of beat 4 (1 step); bar 8 opens a beat-4 snare and tom fill into the turnaround.

```pattern
style: blues
card: Blues/Drums/chicago-shuffle
genre: Blues
subgenre: chicago-shuffle
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 90-130
progression: | D7 | D7 | A7 | A7 | E7 | D7 | A7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick          : | 9.....'....6.'8.....'...... | 9.....'....6.'8.....'...... | 9.....'....6.'8.....'....6. | 9.....'....6.'8.....'...... | 9.....'....6.'8.....'...... | 9.....'....6.'8.....'...... | 9.....'....6.'8.....'...... | 9.....'....6.'8.....'....7. |
snare         : | ......'8.....'......'8..... | ......'8.....'......'8..... | ......'8.....'......'8..... | ......'8.....'......'8.6.7. | ......'8.....'......'8..... | ......'8.....'......'8..... | ......'8.....'....3.'8..... | ......'8.....'......'8.8.99 |
hatPedal      : | ......'6.....'......'6..... | ......'6.....'......'6..... | ......'6.....'......'6..... | ......'6.....'......'6..... | ......'6.....'......'6..... | ......'6.....'......'6..... | ......'6.....'......'6..... | ......'6.....'......'...... |
ride          : | 8...4.'6...4.'8...4.'6...4. | 8...4.'6...4.'8...4.'6...4. | 8...4.'6...4.'8...4.'6...4. | 8...4.'6...4.'8...4.'6..... | 8...4.'6...4.'8...4.'6...4. | 8...4.'6...4.'8...4.'6...4. | 8...4.'6...4.'8...4.'6...4. | 8...4.'6...4.'8...4.'...... |
crash         : | 9.....'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... |
tomHigh       : | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'.7.7.. |
tomMid        : | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'..7... |
```
Chorus lifts over the verse with a bar-1 crash, louder kick and snare, and brighter ride; bar 3 adds a beat-4 kick (1 step); bar 4 answers with a last-group snare fill (2 steps); bar 7 adds a snare ghost on the last triplet of beat 3 (1 step); bar 8 runs a beat-4 snare and tom fill. Crash only on bar 1.

## 2. texas-shuffle (no Kantus id)

```pattern
style: texas-shuffle
card: Blues/Drums/texas-shuffle
genre: Blues
subgenre: texas-shuffle
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
kick          : | 8.....'....5.'7.....'...... |
snare         : | ......'6.....'......'6..... |
hatPedal      : | ......'4.....'......'4..... |
ride          : | 6...3.'5...3.'6...3.'5...3. |
```
Texas shuffle: light ride, snare on 2 and 4, kick on 1 and 3 with a soft push on the swung eighth of beat 2. More air than Chicago so the walking bass and single-string lead stay audible.

```pattern
style: texas-shuffle
card: Blues/Drums/texas-shuffle
genre: Blues
subgenre: texas-shuffle
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
kick          : | 8.....'....5.'7.....'....5. |
snare         : | ......'6.....'..2...'6..... |
hatPedal      : | ......'4.....'......'4..... |
ride          : | 6...3.'5...3.'6...3.'5...3. |
```
Varies grooveA in 2 steps: a light kick on the last triplet of beat 4 and a snare ghost on the last triplet of beat 3.

```pattern
style: texas-shuffle
card: Blues/Drums/texas-shuffle
genre: Blues
subgenre: texas-shuffle
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-140
kick          : | 8.....'......'7.....'......|9|
snare         : | ......'6.....'......'6.56..|.|
hatPedal      : | ......'4.....'......'......|.|
ride          : | 6...3.'5...3.'6...3.'......|.|
crash         : | ......'......'......'......|9|
tomMid        : | ......'......'......'....6.|.|
tomLow        : | ......'......'......'.....7|.|
```
Keeps the ride through beat 3, plays a soft triplet snare fill in beat 4, drops to mid and low toms, and lands on kick plus crash.

## 3. slow-blues (Kantus id: `shuffle`)

```pattern
style: shuffle
card: Blues/Drums/slow-blues
genre: Blues
subgenre: slow-blues
part: grooveA
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 50-70
kick          : | 8..'...'7..'... |
snare         : | ...'7..'...'7.. |
hatPedal      : | ...'5..'...'5.. |
ride          : | 6.3'5.3'6.3'5.3 |
```
Slow 12/8 blues: kick on 1 and 3, snare on 2 and 4, ride marking all three eighths of each beat with the long-short accent, hi-hat foot on the backbeat.

```pattern
style: shuffle
card: Blues/Drums/slow-blues
genre: Blues
subgenre: slow-blues
part: grooveB
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 50-70
kick          : | 8..'...'7.5'... |
snare         : | ...'7.2'...'7.. |
hatPedal      : | ...'5..'...'5.. |
ride          : | 6.3'5.3'6.3'5.3 |
```
Varies grooveA in 2 steps: a kick push on the third eighth of beat 3 and a snare ghost on the third eighth of beat 2.

```pattern
style: shuffle
card: Blues/Drums/slow-blues
genre: Blues
subgenre: slow-blues
part: fill1Bar
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 50-70
kick          : | 8..'...'7..'...|9|
snare         : | ...'7..'...'77.|.|
hatPedal      : | ...'5..'...'...|.|
ride          : | 6.3'5.3'6.3'...|.|
crash         : | ...'...'...'...|9|
tomMid        : | ...'...'...'..6|.|
```
Holds the 12/8 pulse through beat 2, fills beat 4 with snare and a mid-tom, and lands on kick plus crash.

```pattern
style: shuffle
card: Blues/Drums/slow-blues
genre: Blues
subgenre: slow-blues
part: verse8
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 50-70
progression: | A7 | A7 | D7 | D7 | A7 | A7 | E7 | D7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick          : | 8..'...'7..'... | 8..'...'7..'... | 8..'...'7.5'... | 8..'...'7..'... | 8..'...'7..'... | 8..'...'7..'... | 8..'...'7..'... | 8..'...'7..'... |
snare         : | ...'7..'...'7.. | ...'7..'...'7.. | ...'7..'...'7.. | ...'7..'...'76. | ...'7..'...'7.. | ...'7..'...'7.. | ...'7.2'...'7.. | ...'7..'...'789 |
hatPedal      : | ...'5..'...'5.. | ...'5..'...'5.. | ...'5..'...'5.. | ...'5..'...'5.. | ...'5..'...'5.. | ...'5..'...'5.. | ...'5..'...'5.. | ...'5..'...'5.. |
ride          : | 6.3'5.3'6.3'5.3 | 6.3'5.3'6.3'5.3 | 6.3'5.3'6.3'5.3 | 6.3'5.3'6.3'5.. | 6.3'5.3'6.3'5.3 | 6.3'5.3'6.3'5.3 | 6.3'5.3'6.3'5.3 | 7.4'6.4'...'... |
tomHigh       : | ...'...'...'... | ...'...'...'... | ...'...'...'... | ...'...'...'..6 | ...'...'...'... | ...'...'...'... | ...'...'...'... | ...'...'.5.'... |
tomMid        : | ...'...'...'... | ...'...'...'... | ...'...'...'... | ...'...'...'... | ...'...'...'... | ...'...'...'... | ...'...'...'... | ...'...'...'.68 |
```
Bars 1, 2, 5 and 6 anchor the slow 12/8; bar 3 adds a kick on the third eighth of beat 3 (1 step); bar 4 turns the last beat into a snare and high-tom fill (2 steps, last group only); bar 7 adds a snare ghost on the third eighth of beat 2 (1 step); bar 8 opens a full last-beat fill with toms into the turnaround.

```pattern
style: shuffle
card: Blues/Drums/slow-blues
genre: Blues
subgenre: slow-blues
part: chorus8
meter: 12/8
grouping: 3+3+3+3
grid: 8th
tempo: 50-70
progression: | D7 | D7 | A7 | A7 | E7 | D7 | A7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick          : | 9..'...'8..'... | 9..'...'8..'... | 9..'...'8.6'... | 9..'...'8..'... | 9..'...'8..'... | 9..'...'8..'... | 9..'...'8..'... | 9..'...'8..'... |
snare         : | ...'8..'...'8.. | ...'8..'...'8.. | ...'8..'...'8.. | ...'8..'...'87. | ...'8..'...'8.. | ...'8..'...'8.. | ...'8.3'...'8.. | ...'8..'...'99. |
hatPedal      : | ...'6..'...'6.. | ...'6..'...'6.. | ...'6..'...'6.. | ...'6..'...'6.. | ...'6..'...'6.. | ...'6..'...'6.. | ...'6..'...'6.. | ...'6..'...'... |
ride          : | 7.4'6.4'7.4'6.4 | 7.4'6.4'7.4'6.4 | 7.4'6.4'7.4'6.4 | 7.4'6.4'7.4'6.. | 7.4'6.4'7.4'6.4 | 7.4'6.4'7.4'6.4 | 7.4'6.4'7.4'6.4 | 7.4'6.4'...'... |
crash         : | 9..'...'...'... | ...'...'...'... | ...'...'...'... | ...'...'...'... | ...'...'...'... | ...'...'...'... | ...'...'...'... | ...'...'...'... |
tomHigh       : | ...'...'...'... | ...'...'...'... | ...'...'...'... | ...'...'...'..8 | ...'...'...'... | ...'...'...'... | ...'...'...'... | ...'...'.78'... |
tomMid        : | ...'...'...'... | ...'...'...'... | ...'...'...'... | ...'...'...'... | ...'...'...'... | ...'...'...'... | ...'...'...'... | ...'...'...'.79 |
```
Chorus lifts over the verse with a bar-1 crash, louder snare and ride; bar 3 adds a beat-3 kick (1 step); bar 4 answers with a last-beat snare and high-tom fill (2 steps); bar 7 adds a snare ghost on the third eighth of beat 2 (1 step); bar 8 opens a last-beat snare and tom fill. Crash only on bar 1.

## 4. jump-blues (no Kantus id)

```pattern
style: jump-blues
card: Blues/Drums/jump-blues
genre: Blues
subgenre: jump-blues
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-180
kick          : | 7.....'6.....'7.....'6..... |
snare         : | ......'8.....'......'8..... |
hatPedal      : | ......'5.....'......'5..... |
ride          : | 7...4.'6...4.'7...4.'6...4. |
```
Jump blues: light kick on every beat, hard snare on 2 and 4, ride playing the shuffle. The four-on-the-floor kick is feathered, not stomped, so the walking bass and boogie piano keep the bottom.

```pattern
style: jump-blues
card: Blues/Drums/jump-blues
genre: Blues
subgenre: jump-blues
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-180
kick          : | 7.....'6...5.'7.....'6..... |
snare         : | ......'8.....'......'8...3. |
hatPedal      : | ......'5.....'......'5..... |
ride          : | 7...4.'6...4.'7...4.'6...4. |
```
Varies grooveA in 2 steps: a kick push on the swung eighth of beat 2 and a snare ghost on the last triplet of beat 4.

```pattern
style: jump-blues
card: Blues/Drums/jump-blues
genre: Blues
subgenre: jump-blues
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-180
kick          : | 7.....'......'7.....'......|9|
snare         : | ......'8.....'......'8.67..|.|
hatPedal      : | ......'5.....'......'......|.|
ride          : | 7...4.'6...4.'7...4.'......|.|
crash         : | ......'......'......'......|9|
tomHigh       : | ......'......'......'....7.|.|
tomLow        : | ......'......'......'.....8|.|
```
Holds the jump pulse through beat 3, plays a fast triplet snare fill in beat 4, drops to high and low toms, and lands on kick plus crash.

## 5. blues-rock (no Kantus id)

```pattern
style: blues-rock
card: Blues/Drums/blues-rock
genre: Blues
subgenre: blues-rock
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-140
kick          : | 8...'..6.'..7.'.... |
snare         : | ....'9...'....'9... |
hatClosed     : | 6.4.'6.4.'6.4.'6.4. |
```
Straight blues-rock: heavy snare on 2 and 4, kick on 1, the and of 2 and the and of 3, closed hats in straight eighths with accented downbeats.

```pattern
style: blues-rock
card: Blues/Drums/blues-rock
genre: Blues
subgenre: blues-rock
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-140
kick          : | 8...'..6.'..7.'..5. |
snare         : | ....'9...'....'9... |
hatClosed     : | 6.4.'6.4.'6.4.'6... |
hatOpen       : | ....'....'....'..5. |
```
Varies grooveA in 3 steps: a kick pickup on the and of 4, the closed hat replaced by an open hat there, and the following closed hat removed.

```pattern
style: blues-rock
card: Blues/Drums/blues-rock
genre: Blues
subgenre: blues-rock
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-140
kick          : | 8...'..6.'..7.'....|9|
snare         : | ....'9...'....'978.|.|
hatClosed     : | 6.4.'6.4.'6.4.'....|.|
crash         : | ....'....'....'....|9|
tomHigh       : | ....'....'....'...8|.|
```
Holds the backbeat through beat 3, plays a snare and high-tom fill in beat 4, and lands on kick plus crash.

## 6. soul-blues (no Kantus id)

```pattern
style: soul-blues
card: Blues/Drums/soul-blues
genre: Blues
subgenre: soul-blues
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
kick          : | 8...'....'7..5'.... |
snare         : | ....'8...'....'8... |
hatClosed     : | 6.4.'6.4.'6.4.'6.4. |
rideBell      : | ....'....'6...'.... |
```
Soul-blues pocket: kick on 1 and 3 with a push before 4, deep snare on 2 and 4, straight hi-hat eighths, and a ride-bell accent on the and of 3 that the horns can answer.

```pattern
style: soul-blues
card: Blues/Drums/soul-blues
genre: Blues
subgenre: soul-blues
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
kick          : | 8...'....'7..5'..5. |
snare         : | ....'....'....'8... |
sideStick     : | ....'6...'....'.... |
hatClosed     : | 6.4.'6.4.'6.4.'6.4. |
rideBell      : | ....'....'6...'.... |
```
Varies grooveA in 3 steps: the verse snare on beat 2 becomes a side stick, and a soft kick answers on the and of 4.

```pattern
style: soul-blues
card: Blues/Drums/soul-blues
genre: Blues
subgenre: soul-blues
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-100
kick          : | 8...'....'7..5'....|9|
snare         : | ....'8...'....'867.|.|
hatClosed     : | 6.4.'6.4.'6.4.'....|.|
crash         : | ....'....'....'....|9|
tomMid        : | ....'....'....'...7|.|
```
Holds the pocket through beat 3, plays a snare and mid-tom fill in beat 4, and lands on kick plus crash.
