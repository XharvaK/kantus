# ProgRock / Drums: Pattern Figures

Structure-only idiomatic drum figures for the six ProgRock styles. Real timing and velocity curves come from recorded performances (see `_datasets/`). Every lane is written in sixteenths; the apostrophes mark the meter's group boundaries, so the odd grouping is visible as well as audible.

```pattern
style: rock
card: ProgRock/Drums/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: grooveA
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
kick      : | 8.......7...'8....... |
snare     : | ....8.......'....8... |
hatClosed : | 5.4.5.4.5.4.'5.4.5.4. |
```
One-bar 5/4 anchor: kick on beat 1 and on the first beat of the 2-group (step 13), snare on beats 2 and 5, and steady eighth hats, so the 3+2 split is carried by the two kick accents.

```pattern
style: rock
card: ProgRock/Drums/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: grooveB
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
kick      : | 8.......7...'8.....6. |
snare     : | ....8.......'....8... |
hatClosed : | 5.4.5.4.5.4.'5.4.5... |
hatOpen   : | ............'......6. |
```
Varies grooveA in 1 step: adds a 16th kick pickup and an open-hat lift on the last 'and' of the bar, pushing into the next 3-group.

```pattern
style: rock
card: ProgRock/Drums/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: fill1Bar
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 104-124
kick      : | 8.......7...'8....... | 9 |
snare     : | ....8.......'....7.78 | . |
tomHigh   : | ............'.....6.. | . |
hatClosed : | 5.4.5.4.5.4.'5.4..... | . |
crash     : | ............'........ | 9 |
```
Holds the 3+2 groove through beat 3, plays a one-beat snare and high-tom fill across beats 4 and 5, and lands on kick plus crash at the start of the next 3-group.

```pattern
style: rock
card: ProgRock/Drums/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: verse8
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 108-118
progression: | Am | F | C | G | Am | Dm7 | F | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 9...........'........ | ............'........ | ............'........ | ............'........ | ............'........ | ............'........ | ............'........ | ............'........ |
kick      : | 8.......7...'8....... | 8.......7...'8....... | 8.......7.6.'8....... | 8.......7...'8....... | 8.......7...'8....... | 8.......7...'8....... | 8.....6.7...'8....... | 8.......7...'8....... |
snare     : | ....8.......'....8... | ....8.......'....8... | ....8.......'....8... | ....8.......'....8.6. | ....8.......'....8... | ....8.......'....8... | ....8.......'....8... | ....8.......'....7.78 |
tomHigh   : | ............'........ | ............'........ | ............'........ | ............'.....5.. | ............'........ | ............'........ | ............'........ | ............'66...... |
tomMid    : | ............'........ | ............'........ | ............'........ | ............'........ | ............'........ | ............'........ | ............'........ | ............'..77.... |
hatClosed : | ..4.5.4.5.4.'5.4.5.4. | 5.4.5.4.5.4.'5.4.5.4. | 5.4.5.4.5.4.'5.4.5.4. | 5.4.5.4.5.4.'5.4.5.4. | 5.4.5.4.5.4.'5.4.5.4. | 5.4.5.4.5.4.'5.4.5.4. | 5.4.5.4.5.4.'5...5.4. | 5.4.5.4.5.4.'5.4..... |
hatOpen   : | ............'........ | ............'........ | ............'.......5 | ............'........ | ............'........ | ............'........ | ............'..5..... | ............'........ |
```
Bars 1, 2, 5 and 6 state the 3+2 anchor; bar 3 adds a kick pickup and an open hat into the 2-group (2 steps); bar 4 answers with a snare and high-tom lift inside its last beat; bar 7 adds a kick lift in the 3-group and an open hat on beat 4 (2 steps); bar 8 opens the last two beats into toms and snare.

```pattern
style: rock
card: ProgRock/Drums/prog-5-4
genre: ProgRock
subgenre: prog-5-4
part: chorus8
meter: 5/4
grouping: 12+8
grid: 16th
tempo: 108-118
progression: | F | G | Am | Am | F | G | E7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 9...........'........ | ............'........ | ............'........ | ............'........ | ............'........ | ............'........ | ............'........ | ............'........ |
kick      : | 9.....6.8...'9....6.. | 9.....6.8...'9....6.. | 9.....6.8.7.'9....6.. | 9.....6.8...'9....6.. | 9.....6.8...'9....6.. | 9.....6.8...'9....6.. | 9.....7.8...'9....6.. | 9.....6.8...'9....... |
snare     : | ....9.......'....9... | ....9.......'....9... | ....9.......'....9.5. | ....9.......'....9.78 | ....9.......'....9... | ....9.......'....9... | ....9.......'....9... | ....9.......'.......9 |
tomHigh   : | ............'........ | ............'........ | ............'........ | ............'........ | ............'........ | ............'........ | ............'........ | ............'....7... |
tomMid    : | ............'........ | ............'........ | ............'........ | ............'........ | ............'........ | ............'........ | ............'........ | ............'.....7.. |
tomLow    : | ............'........ | ............'........ | ............'........ | ............'........ | ............'........ | ............'........ | ............'........ | ............'......7. |
hatClosed : | .33353335333'5333533. | 533353335333'5333533. | 533353335333'5333533. | 533353335333'533353.. | 533353335333'5333533. | 533353335333'5333533. | 533353335333'53.3533. | 533353335333'5333.... |
hatOpen   : | ............'.......6 | ............'.......6 | ............'.......6 | ............'........ | ............'.......6 | ............'.......6 | ............'..6....6 | ............'........ |
```
Chorus8 lifts over verse8 with a bar-1 crash, 16th hi-hats, a beat-3 kick anchor and louder backbeat; bar 3 adds a ghost snare (2 steps), bar 4 turns the last beat into a snare lift, bar 7 opens the 'and' of 3, and bar 8 runs toms into a held snare for the next downbeat.

```pattern
style: prog-7-8
card: ProgRock/Drums/prog-7-8
genre: ProgRock
subgenre: prog-7-8
part: grooveA
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 112-138
kick      : | 8...'8...'8..... |
snare     : | ..7.'..7.'....7. |
hatClosed : | 5.4.'5.4.'5.4.4. |
```
One-bar 2+2+3 anchor: kick on all three group starts (eighths 1, 3 and 5), snare on the second eighth of the short groups and the third eighth of the long group, and even eighth hats, so the long 3-group is heard as the answering limb.

```pattern
style: prog-7-8
card: ProgRock/Drums/prog-7-8
genre: ProgRock
subgenre: prog-7-8
part: grooveB
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 112-138
kick      : | 8...'8...'8..6.. |
snare     : | ..7.'..7.'....7. |
hatClosed : | 5.4.'5.4.'5.4.4. |
hatOpen   : | ....'....'.....6 |
```
Varies grooveA in 2 steps: adds a 16th kick inside the long group and an open-hat lift on the final eighth, leaning into the next 2-group.

```pattern
style: prog-7-8
card: ProgRock/Drums/prog-7-8
genre: ProgRock
subgenre: prog-7-8
part: fill1Bar
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 112-138
kick      : | 8...'8...'8..... | 9 |
snare     : | ..7.'..7.'..7.78 | . |
tomHigh   : | ....'....'...6.. | . |
hatClosed : | 5.4.'5.4.'5.4... | . |
crash     : | ....'....'...... | 9 |
```
Keeps the three kick anchors, then fills the long 3-group with snare, high tom and a final snare, landing on kick and crash at the next group start.

```pattern
style: prog-7-4
card: ProgRock/Drums/prog-7-4
genre: ProgRock
subgenre: prog-7-4
part: grooveA
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 92-112
kick      : | 8.......7.......'9...7....... |
snare     : | ....8.......8...'........8... |
hatClosed : | 5.4.5.4.5.4.5.4.'5.4.5.4.5.4. |
```
One-bar 4+3 anchor: kick on beat 1 and on beat 5 (the 3-group start), snare on beats 2, 4 and 7, and even eighth hats, so the second group is a deliberate three-beat answer.

```pattern
style: prog-7-4
card: ProgRock/Drums/prog-7-4
genre: ProgRock
subgenre: prog-7-4
part: grooveB
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 92-112
kick      : | 8.......7.6.....'9...7.6..... |
snare     : | ....8.......8...'........8... |
hatClosed : | 5.4.5.4.5.4.5.4.'5.4.5.4.5.4. |
hatOpen   : | ................'...........6 |
```
Varies grooveA in 3 steps: adds two 16th kick pushes inside the two groups and an open hat on the last eighth, widening the bar without losing the 4+3 split.

```pattern
style: prog-7-4
card: ProgRock/Drums/prog-7-4
genre: ProgRock
subgenre: prog-7-4
part: fill1Bar
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 92-112
kick      : | 8.......7.......'9...7....... | 9 |
snare     : | ....8.......8...'........7.78 | . |
tomHigh   : | ................'.........6.. | . |
tomLow    : | ................'..........6. | . |
hatClosed : | 5.4.5.4.5.4.5.4.'5.4.5.4..... | . |
crash     : | ................'............ | 9 |
```
Holds the 4+3 groove through beat 5, then fills the last beat with snare, high tom and low tom, landing on kick and crash at the next 4-group.

```pattern
style: prog-9-8
card: ProgRock/Drums/prog-9-8
genre: ProgRock
subgenre: prog-9-8
part: grooveA
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 104-132
kick      : | 8...'8...'8...'8..... |
snare     : | ..7.'..7.'..7.'....7. |
hatClosed : | 5.4.'5.4.'5.4.'5.4.5. |
```
One-bar 2+2+2+3 anchor: kick on all four group starts, snare on the second eighth of each short group and the third eighth of the long group, and even eighth hats, so the six-sixteenth answer is audible.

```pattern
style: prog-9-8
card: ProgRock/Drums/prog-9-8
genre: ProgRock
subgenre: prog-9-8
part: grooveB
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 104-132
kick      : | 8...'8...'8...'8..6.. |
snare     : | ..7.'..7.'..7.'....7. |
hatClosed : | 5.4.'5.4.'5.4.'5.4.5. |
hatOpen   : | ....'....'....'.....6 |
```
Varies grooveA in 2 steps: adds a 16th kick inside the long group and an open hat on the last eighth, pushing the 3-group forward.

```pattern
style: prog-9-8
card: ProgRock/Drums/prog-9-8
genre: ProgRock
subgenre: prog-9-8
part: fill1Bar
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 104-132
kick      : | 8...'8...'8...'8..... | 9 |
snare     : | ..7.'..7.'....'7.7.78 | . |
tomHigh   : | ....'....'....'...6.. | . |
hatClosed : | 5.4.'5.4.'5.4.'5..... | . |
crash     : | ....'....'....'...... | 9 |
```
Keeps the four kick anchors through group 3, then fills the long group with snare and high tom, landing on kick and crash at the next 2-group.

```pattern
style: prog-11-8
card: ProgRock/Drums/prog-11-8
genre: ProgRock
subgenre: prog-11-8
part: grooveA
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 100-128
kick      : | 8...'8...'8.....'8...'8... |
snare     : | ..7.'..7.'....7.'..7.'..7. |
hatClosed : | 5.4.'5.4.'5.4.4.'5.4.'5.4. |
```
One-bar 2+2+3+2+2 anchor: kick on all five group starts, snare on the second eighth of the short groups and the third eighth of the long group, and even eighth hats, so the single long group is heard as the middle stretch of the bar.

```pattern
style: prog-11-8
card: ProgRock/Drums/prog-11-8
genre: ProgRock
subgenre: prog-11-8
part: grooveB
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 100-128
kick      : | 8...'8...'8..6..'8...'8... |
snare     : | ..7.'..7.'....7.'..7.'..7. |
hatClosed : | 5.4.'5.4.'5.4.4.'5.4.'5.4. |
hatOpen   : | ....'....'......'....'...6 |
```
Varies grooveA in 2 steps: adds a 16th kick inside the 3-group and an open-hat lift on the final sixteenth, pushing into the next bar.

```pattern
style: prog-11-8
card: ProgRock/Drums/prog-11-8
genre: ProgRock
subgenre: prog-11-8
part: fill1Bar
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 100-128
kick      : | 8...'8...'8.....'8...'8... | 9 |
snare     : | ..7.'..7.'....7.'..7.'..78 | . |
tomHigh   : | ....'....'......'....'.6.. | . |
hatClosed : | 5.4.'5.4.'5.4.4.'5.4.'.... | . |
crash     : | ....'....'......'....'.... | 9 |
```
Keeps the five kick anchors through the fourth group, then fills the last group with high tom and snare, landing on kick and crash at the next 2-group.

```pattern
style: math-rock-mixed
card: ProgRock/Drums/math-rock-mixed
genre: ProgRock
subgenre: math-rock-mixed
part: grooveA
meter: 4/4+7/8
grouping: 4+4+4+4+4+4+6
grid: 16th
tempo: 120-144
kick      : | 8...'....'8...'....'8...'8...'8..... |
snare     : | ....'8...'....'8...'..7.'..7.'....7. |
hatClosed : | 5.4.'5.4.'5.4.'5.4.'5.4.'5.4.'5.4.5. |
```
One written bar is a 4/4 bar (steps 1-16, groups 4+4+4+4) followed by a 7/8 bar (steps 17-30, groups 4+4+6); kick marks 1, 5, 9, 13 and 17, 21, 25, snare keeps the 4/4 backbeat then answers inside the 7/8 groups.

```pattern
style: math-rock-mixed
card: ProgRock/Drums/math-rock-mixed
genre: ProgRock
subgenre: math-rock-mixed
part: grooveB
meter: 4/4+7/8
grouping: 4+4+4+4+4+4+6
grid: 16th
tempo: 120-144
kick      : | 8...'....'8.6.'....'8...'8...'8.6... |
snare     : | ....'8...'....'8...'..7.'..7.'....7. |
hatClosed : | 5.4.'5.4.'5.4.'5.4.'5.4.'5.4.'5.4.5. |
hatOpen   : | ....'....'....'....'....'....'.....6 |
```
Varies grooveA in 3 steps: adds a 16th kick in each half and an open-hat lift on the final 7/8 sixteenth, so the cycle leans into the next 4/4 bar.

```pattern
style: math-rock-mixed
card: ProgRock/Drums/math-rock-mixed
genre: ProgRock
subgenre: math-rock-mixed
part: fill1Bar
meter: 4/4+7/8
grouping: 4+4+4+4+4+4+6
grid: 16th
tempo: 120-144
kick      : | 8...'....'8...'....'8...'8...'8..... | 9 |
snare     : | ....'8...'....'8...'....'....'..7.78 | . |
tomHigh   : | ....'....'....'....'....'....'...6.. | . |
hatClosed : | 5.4.'5.4.'5.4.'5.4.'5.4.'5.4.'5..... | . |
crash     : | ....'....'....'....'....'....'...... | 9 |
```
Keeps the cycle through the 4/4 bar, then fills the last 7/8 group with snare and high tom, landing on kick and crash at the next 4/4 downbeat.
