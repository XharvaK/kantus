# Hip-Hop / Drums: Pattern Figures

Structure-only idiomatic drum figures for all eight Hip-Hop styles. Real timing and velocity feel come from recorded performances where available (see `_datasets/`). Boom-bap is written on the 16th-triplet grid at 24 steps per bar; every other style is on the 16th grid at 16 steps per bar, with trap, drill and phonk felt half.

## 1. boom-bap (Kantus id: `boombap`, 24 steps, swung 16ths)
```pattern
style: boombap
card: Hip-Hop/Drums/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 85-95
kick       : | 9.....'..6...'9.....'...5.. |
snare      : | ......'7.....'......'7..... |
snareGhost : | ....2.'......'....2.'...... |
hatClosed  : | 5..4..'5..4..'5..4..'5..4.. |
```
Main 1-bar boom-bap pocket: kick on 1, the swung 'e' of 2, beat 3, and the swung 8th of 4; snare on 2 and 4 with a 16th ghost before each; hats on swung 8ths.

```pattern
style: boombap
card: Hip-Hop/Drums/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 85-95
kick       : | 9.....'..6...'9..5..'...5.. |
snare      : | ......'7.....'......'7..... |
snareGhost : | ....2.'.....2'....2.'...... |
hatClosed  : | 5.34..'5..4..'5..4..'5..4.. |
```
Varies grooveA in 3 steps: adds a swung 16th hat on the 'e' of 1, a ghost after beat 2, and a kick push on the '&' of 3.

```pattern
style: boombap
card: Hip-Hop/Drums/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 85-95
kick      : | 9.....'..6...'9.....'...5.. | 9 |
snare     : | ......'7.....'......'7.7.8. | . |
tomHigh   : | ......'......'......'...6.. | . |
hatClosed : | 5..4..'5..4..'5..4..'5..... | . |
crash     : | ......'......'......'...... | 9 |
```
Holds the pocket through beat 3, plays a 1-group snare and tom pickup inside beat 4, and lands on kick plus crash.

```pattern
style: boombap
card: Hip-Hop/Drums/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
progression: | Am7 | Am7 | Fmaj7 | Fmaj7 | Dm7 | Dm7 | E7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick       : | 9.....'..6...'9.....'...5.. | 9.....'..6...'9.....'...5.. | 9.....'..6...'9..5..'...5.. | 9.....'..6...'9.....'...5.. | 9.....'..6...'9.....'...5.. | 9.....'..6...'9.....'...5.. | 9.....'..6...'9.....'.6.5.. | 9.....'..6...'9.....'9...5. |
snare      : | ......'7.....'......'7..... | ......'7.....'......'7..... | ......'7.....'......'7..... | ......'7.....'......'7...7. | ......'7.....'......'7..... | ......'7.....'......'7..... | ......'7.....'......'7..... | ......'7.....'7.7.8.'9.8.9. |
snareGhost : | ....2.'......'....2.'...... | ....2.'......'....2.'...... | ....2.'......'....2.'...... | ....2.'......'....2.'...... | ....2.'......'....2.'...... | ....2.'......'....2.'...... | ....2.'.....2'....2.'...... | ......'......'......'...... |
hatClosed  : | 5..4..'5..4..'5..4..'5..4.. | 5..4..'5..4..'5..4..'5..4.. | 5..4..'5..4..'5..4..'5..... | 5..4..'5..4..'5..4..'5..... | 5..4..'5..4..'5..4..'5..4.. | 5..4..'5..4..'5..4..'5..4.. | 5..4..'5..4..'5..4..'5..4.. | 5..4..'5..4..'......'...... |
hatOpen    : | ......'......'......'...... | ......'......'......'...... | ......'......'......'...5.. | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... |
tomHigh    : | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...5.. | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'..6... |
tomLow     : | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'..5...'....6. |
```
Bars 1, 2, 5, 6 anchor the loop; bar 3 adds a kick push and an open-hat lift (2 steps); bar 4 answers with a snare and tom pickup inside its last group; bar 7 adds a ghost and a second kick (2 steps); bar 8 drops the hats and rolls snare into toms for a bigger fill.

```pattern
style: boombap
card: Hip-Hop/Drums/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
progression: | Am7 | Fmaj7 | Cmaj7 | G | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash      : | 9.....'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... |
kick       : | 9.....'..7...'9.....'...6.. | 9.....'..7...'9.....'...6.. | 9.....'..7...'9.....'...6.. | 9.....'..7...'9.....'...6.. | 9.....'..7...'9.....'...6.. | 9.....'..7...'9.....'...6.. | 9.....'..7...'9.....'...6.. | 9.....'..7...'9.....'9...6. |
snare      : | ......'8.....'......'8..... | ......'8.....'......'8..... | ......'8.....'......'8..... | ......'8.....'......'8...7. | ......'8.....'......'8..... | ......'8.....'......'8..... | ......'8.....'......'8..... | ......'8.....'8.8.9.'9.8.9. |
snareGhost : | ....3.'......'....3.'...... | ....3.'......'....3.'...... | ....3.'......'....3.'...... | ....3.'......'....3.'...... | ....3.'......'....3.'...... | ....3.'......'....3.'...... | ....3.'.....3'....3.'...... | ....3.'......'....3.'...... |
hatClosed  : | 6.45..'6.45..'6.45..'6.45.. | 6.45..'6.45..'6.45..'6.45.. | 6.45..'6.45..'6.45..'6.4... | 6.45..'6.45..'6.45..'6.4... | 6.45..'6.45..'6.45..'6.45.. | 6.45..'6.45..'6.45..'6.45.. | 6.45..'6.45..'6.45..'6.45.. | 6.45..'6.45..'......'...... |
hatOpen    : | ......'......'......'...... | ......'......'......'...... | ......'......'......'....6. | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... |
tomHigh    : | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...5.. | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'..6... |
tomLow     : | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'..6...'....6. |
```
Lifts over verse8 with a bar-1 crash, a louder backbeat, swung 16th hats, and a faster kick answer; bar 3 adds a kick and an open hat (2 steps), bar 4 fills inside its last group, bar 7 adds a ghost and a kick (2 steps), and bar 8 rolls snare and toms into the next section.

## 2. g-funk (Kantus id: `hiphop`)
```pattern
style: hiphop
card: Hip-Hop/Drums/g-funk
genre: Hip-Hop
subgenre: g-funk
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-100
kick       : | 8...'..6.'8...'...5 |
snare      : | ....'7...'....'7... |
snareGhost : | ....'..2.'....'..2. |
hatClosed  : | 5.4.'5.4.'5.4.'5.4. |
```
Main 1-bar G-funk pocket: kick on 1, the '&' of 2, beat 3, and the 'a' of 4; dry snare on 2 and 4 with a lazy ghost; flat 8th hats that sit slightly behind the grid.

```pattern
style: hiphop
card: Hip-Hop/Drums/g-funk
genre: Hip-Hop
subgenre: g-funk
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-100
kick       : | 8...'..66'8...'...5 |
snare      : | ....'7...'....'7... |
snareGhost : | ....'..2.'....'.22. |
hatClosed  : | 5.4.'5.4.'5.4.'5... |
hatOpen    : | ....'....'....'..3. |
```
Varies grooveA in 3 steps: doubles the 'a' of 2 kick, adds a ghost on the 'e' of 4, and opens the hat on the '&' of 4.

```pattern
style: hiphop
card: Hip-Hop/Drums/g-funk
genre: Hip-Hop
subgenre: g-funk
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-100
kick      : | 8...'..6.'8...'...5 | 9 |
snare     : | ....'7...'....'7.67 | . |
tomMid    : | ....'....'....'..6. | . |
hatClosed : | 5.4.'5.4.'5.4.'.... | . |
crash     : | ....'....'....'.... | 9 |
```
Keeps the lazy pocket for three beats, answers with a snare and tom pickup in beat 4, and lands on kick plus crash.

```pattern
style: hiphop
card: Hip-Hop/Drums/g-funk
genre: Hip-Hop
subgenre: g-funk
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
progression: | Am7 | Am7 | Fmaj7 | Fmaj7 | Dm7 | Dm7 | E7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick       : | 8...'..6.'8...'...5 | 8...'..6.'8...'...5 | 8...'..6.'..5.'...5 | 8...'..6.'8...'...5 | 8...'..6.'8...'...5 | 8...'..6.'8...'...5 | 8...'..66'8...'...5 | 8...'..6.'8...'8... |
snare      : | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7.67 | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'....'....'7.89 |
snareGhost : | ....'..2.'....'..2. | ....'..2.'....'..2. | ....'..2.'....'..2. | ....'..2.'....'.... | ....'..2.'....'..2. | ....'..2.'....'..2. | ....'..2.'....'.22. | ....'....'....'.... |
hatClosed  : | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5... | 5.4.'5.4.'5.4.'5... | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'....'.... |
hatOpen    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'..3. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
tomMid     : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..6. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..5.'.... |
tomHigh    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..6. |
```
Bars 1, 2, 5, 6 hold the lazy anchor; bar 3 adds a kick on the '&' of 3 and opens the hat on the '&' of 4 (2 steps); bar 4 answers with a snare and tom pickup inside its last group; bar 7 doubles the 'a' of 2 kick and adds a ghost (2 steps); bar 8 rolls snare and toms over the last two beats.

```pattern
style: hiphop
card: Hip-Hop/Drums/g-funk
genre: Hip-Hop
subgenre: g-funk
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
progression: | Am7 | Fmaj7 | Cmaj7 | G | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash      : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick       : | 9...'..7.'9...'...6 | 9...'..7.'9...'...6 | 9...'..7.'..5.'...6 | 9...'..7.'9...'...6 | 9...'..7.'9...'...6 | 9...'..7.'9...'...6 | 9...'..7.'9.6.'...6 | 9...'..7.'9...'9... |
snare      : | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8.78 | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8.89 |
snareGhost : | ....'..3.'....'..3. | ....'..3.'....'..3. | ....'..3.'....'..3. | ....'..3.'....'..3. | ....'..3.'....'..3. | ....'..3.'....'..3. | ....'..3.'....'..3. | ....'....'....'.... |
hatClosed  : | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6... | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'....'.... |
hatOpen    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
shaker     : | .3..'.3..'.3..'.3.. | .3..'.3..'.3..'.3.. | .3..'.3..'.3..'.3.. | .3..'.3..'.3..'.3.. | .3..'.3..'.3..'.3.. | .3..'.3..'.3..'.3.. | .3..'.3..'.3..'.3.. | .3..'.3..'.3..'.... |
tomHigh    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..6.'.... |
```
Lifts over verse8 with a bar-1 crash, a louder backbeat, 8th hats, and offbeat shaker; bar 3 moves the kick to the '&' of 3 (1 step); bar 4 fills in its last group; bar 7 adds a ghost and shaker 16th (2 steps); bar 8 rolls snare and toms into the next section.

## 3. southern-bounce
```pattern
style: southern-bounce
card: Hip-Hop/Drums/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-104
kick      : | 9..6'..7.'9...'..5. |
snare     : | ....'7...'....'7... |
clap      : | ....'....'7...'.... |
hatClosed : | 5.4.'5.4.'5.4.'5678 |
```
Main bounce pocket: kick on 1, the 'a' of 1, the '&' of 2, beat 3, and the '&' of 3; snare on 2 and 4 with a clap on 3; 8th hats that break into a 16th trill in beat 4.

```pattern
style: southern-bounce
card: Hip-Hop/Drums/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-104
kick      : | 9..6'..7.'9..6'..5. |
snare     : | ....'7...'....'7... |
clap      : | ....'....'7...'..6. |
hatClosed : | 5.4.'5.45'5.4.'5678 |
```
Varies grooveA in 3 steps: adds a kick on the 'a' of 3, a clap pickup on the 'a' of 4, and one more 16th in the beat-2 hat.

```pattern
style: southern-bounce
card: Hip-Hop/Drums/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-104
kick      : | 9..6'..7.'9...'..5. | 9 |
snare     : | ....'7...'....'7.89 | . |
clap      : | ....'....'7...'.... | . |
tomHigh   : | ....'....'....'..6. | . |
hatClosed : | 5.4.'5.4.'5.4.'56.. | . |
crash     : | ....'....'....'.... | 9 |
```
Keeps the bounce through beat 3, turns beat 4 into a 16th snare roll with a tom, and lands on kick plus crash.

## 4. trap (Kantus id: `trap`)
```pattern
style: trap
card: Hip-Hop/Drums/trap
genre: Hip-Hop
subgenre: trap
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-148
kick      : | 9...'....'9...'.... |
snare     : | ....'....'8...'.... |
hatClosed : | 5.4.'5.4.'5.4.'5..5 |
hatOpen   : | ....'....'....'..5. |
```
Main trap pocket felt half: kick on 1 and 3, snare on 3, 8th hats with one 16th at the end of the bar, and an open-hat lift on the '&' of 4. The extra hats in beat 4 stand in for the triplet roll that is played over this half-time grid.

```pattern
style: trap
card: Hip-Hop/Drums/trap
genre: Hip-Hop
subgenre: trap
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-148
kick      : | 9...'....'9..6'.... |
snare     : | ....'....'8...'.... |
hatClosed : | 5.4.'5.44'5.4.'5..6 |
hatOpen   : | ....'....'....'..5. |
```
Varies grooveA in 3 steps: adds a kick on the 'a' of 3, a 16th hat on the 'a' of 2, and an accent on the last 16th of 4.

```pattern
style: trap
card: Hip-Hop/Drums/trap
genre: Hip-Hop
subgenre: trap
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-148
kick      : | 9...'....'9...'.... | 9 |
snare     : | ....'....'8...'8.89 | . |
tomMid    : | ....'....'....'..7. | . |
hatClosed : | 5.4.'5.4.'5.4.'5... | . |
crash     : | ....'....'....'.... | 9 |
```
Holds the sparse pocket through beat 3, plays a 16th snare roll with a tom inside beat 4, and lands on kick plus crash.

```pattern
style: trap
card: Hip-Hop/Drums/trap
genre: Hip-Hop
subgenre: trap
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
progression: | Am7 | Am7 | Fmaj7 | Fmaj7 | Dm7 | Dm7 | E7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick      : | 9...'....'9...'.... | 9...'....'9...'.... | 9...'....'9..6'.... | 9...'....'9...'.... | 9...'....'9...'.... | 9...'....'9...'.... | 9...'....'9..6'.... | 9...'....'9...'9... |
snare     : | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'8.89 | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'8.89 |
hatClosed : | 5.4.'5.4.'5.4.'5..5 | 5.4.'5.4.'5.4.'5..5 | 5.4.'5.44'5.4.'5..5 | 5.4.'5.4.'5.4.'5... | 5.4.'5.4.'5.4.'5..5 | 5.4.'5.4.'5.4.'5..5 | 5.4.'5.4.'5.4.'5..5 | 5.4.'5.4.'5...'5... |
hatOpen   : | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'.... | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'..5. | ....'....'....'.... |
tomMid    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..7. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..7.'..7. |
```
Bars 1, 2, 5, 6 hold the sparse half-time anchor; bar 3 adds a kick and one extra hat 16th (2 steps); bar 4 rolls snare and tom inside its last group; bar 7 repeats the bar-3 kick and hat lift (2 steps); bar 8 drops the open hat and doubles the snare roll into the hook.

```pattern
style: trap
card: Hip-Hop/Drums/trap
genre: Hip-Hop
subgenre: trap
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
progression: | Am7 | Fmaj7 | Cmaj7 | G | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick      : | 9...'....'9..6'.... | 9...'....'9..6'.... | 9...'....'9.6.'.... | 9...'....'9..6'.... | 9...'....'9..6'.... | 9...'....'9..6'.... | 9...'....'9.6.'.... | 9...'....'9...'9... |
snare     : | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'9.99 | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'9.99 |
hatClosed : | 6453'6453'6453'645. | 6453'6453'6453'645. | 6453'6453'6453'645. | 6453'6453'6453'64.. | 6453'6453'6453'645. | 6453'6453'6453'645. | 6453'6453'6453'645. | 6453'6453'....'.... |
hatOpen   : | ....'....'....'...6 | ....'....'....'...6 | ....'....'....'...6 | ....'....'....'...6 | ....'....'....'...6 | ....'....'....'...6 | ....'....'....'...6 | ....'....'....'.... |
tomHigh   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..7. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..7.'.... |
tomLow    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..7. |
```
Lifts over verse8 with a bar-1 crash, 16th hats, a louder snare, and an open hat on every beat-4 '&'; bar 3 adds a kick on the 'e' of 3 (1 step); bar 4 rolls into its last group; bar 7 repeats the extra kick (1 step); bar 8 cuts the hats and doubles the snare and tom roll.

## 5. drill
```pattern
style: drill
card: Hip-Hop/Drums/drill
genre: Hip-Hop
subgenre: drill
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 135-145
kick       : | 9...'...6'..5.'.... |
snare      : | ....'....'7...'.... |
snareGhost : | ....'....'....'..2. |
hatClosed  : | 6453'6453'6.53'6453 |
```
Main drill pocket felt half: kick on 1, the 'a' of 2, and the '&' of 3; one snare on 3; 16th hats with a gap early in beat 3 and a ghost late in beat 4.

```pattern
style: drill
card: Hip-Hop/Drums/drill
genre: Hip-Hop
subgenre: drill
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 135-145
kick       : | 9...'...6'..5.'..6. |
snare      : | ....'....'7...'.... |
snareGhost : | ....'....'....'..2. |
rim        : | ....'....'....'3... |
hatClosed  : | 6453'6453'6.5.'6453 |
```
Varies grooveA in 3 steps: adds a kick on the 'a' of 4, a rim tick on beat 4, and opens a gap at the 'e' of 3 in the hats.

```pattern
style: drill
card: Hip-Hop/Drums/drill
genre: Hip-Hop
subgenre: drill
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 135-145
kick      : | 9...'...6'..5.'.... | 9 |
snare     : | ....'....'7...'789. | . |
tomHigh   : | ....'....'....'..6. | . |
hatClosed : | 6453'6453'6.53'64.. | . |
crash     : | ....'....'....'.... | 9 |
```
Holds the sparse pocket through beat 3, rolls snare and tom inside beat 4, and lands on kick plus crash.

## 6. lo-fi (Kantus id: `lofi`)
```pattern
style: lofi
card: Hip-Hop/Drums/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-86
kick       : | 7...'..4.'7...'.... |
snare      : | ....'5...'....'5... |
snareGhost : | ..2.'....'..2.'.... |
hatClosed  : | 4.3.'4.3.'4.3.'4.3. |
```
Main lo-fi pocket: soft kick on 1, the '&' of 2, and 3; low snare on 2 and 4 with lazy ghosts; quiet 8th hats that drag behind the grid.

```pattern
style: lofi
card: Hip-Hop/Drums/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-86
kick       : | 7...'..4.'7...'.4.. |
snare      : | .'.'.'.'''5'.'.'.'''.'.'.'.'''5'.'.'. |
snareGhost : | ..2.'....'..2.'...2 |
hatClosed  : | 4.34'4.3.'4.3.'4.3. |
```
Varies grooveA in 3 steps: adds a soft kick on the 'e' of 4, a ghost on the last 16th, and one more hat 16th on the 'a' of 1.

```pattern
style: lofi
card: Hip-Hop/Drums/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-86
kick      : | 7...'..4.'7...'.... | 7 |
snare     : | ....'5...'....'5.56 | . |
tomHigh   : | ....'....'....'..4. | . |
hatClosed : | 4.3.'4.3.'4.3.'4... | . |
crash     : | ....'....'....'.... | 5 |
```
Keeps the dusty pocket through beat 3, plays a soft snare and tom pickup inside beat 4, and lands on a quiet kick and crash.

```pattern
style: lofi
card: Hip-Hop/Drums/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-84
progression: | Am7 | Am7 | Fmaj7 | Fmaj7 | Dm7 | Dm7 | E7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick       : | 7...'..4.'7...'.... | 7...'..4.'7...'.... | 7...'..4.'7..4'.... | 7...'..4.'7...'.... | 7...'..4.'7...'.... | 7...'..4.'7...'.... | 7...'..4.'7...'.4.. | 7...'..4.'7...'7... |
snare      : | ....'5...'....'5... | ....'5...'....'5... | ....'5...'....'5... | ....'5...'....'5.56 | ....'5...'....'5... | ....'5...'....'5... | ....'5...'....'5... | ....'5...'....'5.56 |
snareGhost : | ..2.'....'..2.'.... | ..2.'....'..2.'.... | ..2.'....'..2.'.... | ..2.'....'..2.'.... | ..2.'....'..2.'.... | ..2.'....'..2.'.... | ..2.'...2'..2.'.... | ....'....'....'.... |
hatClosed  : | 4.3.'4.3.'4.3.'4.3. | 4.3.'4.3.'4.3.'4.3. | 4.3.'4.3.'4.3.'4.34 | 4.3.'4.3.'4.3.'4... | 4.3.'4.3.'4.3.'4.3. | 4.3.'4.3.'4.3.'4.3. | 4.3.'4.3.'4.3.'4.3. | 4.3.'4.3.'....'.... |
tomHigh    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..4. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..4.'.... |
```
Bars 1, 2, 5, 6 keep the dusty anchor; bar 3 adds a kick on the 'a' of 3 and a hat 16th (2 steps); bar 4 answers with a soft snare and tom inside its last group; bar 7 adds a ghost and a late kick (2 steps); bar 8 thins the hats and rolls snare and tom softly.

```pattern
style: lofi
card: Hip-Hop/Drums/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-84
progression: | Am7 | Fmaj7 | Cmaj7 | G | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash      : | 5...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick       : | 8...'..5.'8...'.... | 8...'..5.'8...'.... | 8...'..5.'8..5'.... | 8...'..5.'8...'.... | 8...'..5.'8...'.... | 8...'..5.'8...'.... | 8...'..5.'8..5'.... | 8...'..5.'8...'8... |
snare      : | ....'6...'....'6... | ....'6...'....'6... | ....'6...'....'6... | ....'6...'....'6.66 | ....'6...'....'6... | ....'6...'....'6... | ....'6...'....'6... | ....'6...'....'6.66 |
snareGhost : | ..3.'....'..3.'.... | ..3.'....'..3.'.... | ..3.'....'..3.'.... | ..3.'....'..3.'.... | ..3.'....'..3.'.... | ..3.'....'..3.'.... | ..3.'....'..3.'.... | ....'....'....'.... |
hatClosed  : | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5... | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'....'.... |
shaker     : | .2..'.2..'.2..'.2.. | .2..'.2..'.2..'.2.. | .2..'.2..'.2..'.2.. | .2..'.2..'.2..'.2.. | .2..'.2..'.2..'.2.. | .2..'.2..'.2..'.2.. | .2..'.2..'.2..'.2.. | .2..'.2..'.2..'.... |
tomHigh    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..4.'.... |
```
Lifts over verse8 with a soft bar-1 crash, louder drums, and a 16th shaker; bar 3 adds a kick and hat (2 steps); bar 4 fills inside its last group; bar 7 keeps the anchor (0 changes) before the shaker and drum drop on bar 8, so the lift is carried by the added shaker and velocity rather than a busier figure.

## 7. jazz-rap
```pattern
style: jazz-rap
card: Hip-Hop/Drums/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-102
kick       : | 8...'..5.'8...'.... |
snare      : | ....'6...'....'7... |
snareGhost : | ....'....'....'...2 |
ride       : | 5.4.'5.4.'5.4.'5.3. |
```
Main jazz-rap break: light kick on 1, the '&' of 2, and 3; brushes-style snare on 2 and 4; ride 8ths with a skipped last 16th and a ghost late in the bar. The swing lives in the sampled break, so the figure is written straight and played behind.

```pattern
style: jazz-rap
card: Hip-Hop/Drums/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-102
kick       : | 8...'..5.'8...'.5.. |
snare      : | .'.'.'.'''6'.'.'.'''.'.'.'.'''7'.'.'. |
snareGhost : | ....'....'...2'...2 |
ride       : | 5.4.'5.4.'5.4.'5.34 |
```
Varies grooveA in 3 steps: adds a kick on the 'e' of 4, a ghost on the 'a' of 3, and the skipped ride 16th at the end of the bar.

```pattern
style: jazz-rap
card: Hip-Hop/Drums/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-102
kick   : | 8...'..5.'8...'.... | 8 |
snare  : | ....'6...'....'6.78 | . |
tomMid : | ....'....'....'..5. | . |
ride   : | 5.4.'5.4.'5.4.'5... | . |
crash  : | ....'....'....'.... | 8 |
```
Keeps the break through beat 3, plays a brushy snare and tom pickup in beat 4, and lands on kick plus ride crash.

## 8. phonk
```pattern
style: phonk
card: Hip-Hop/Drums/phonk
genre: Hip-Hop
subgenre: phonk
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-148
kick      : | 9...'..6.'9...'..5. |
snare     : | ....'7...'....'7... |
rim       : | ....'....'....'...3 |
hatClosed : | 5.4.'5.4.'5.4.'5.4. |
```
Main Memphis phonk pocket: heavy kick on 1, the '&' of 2, 3, and the '&' of 3; snare on 2 and 4; flat 8th hats and a tape-tick rim on the last 16th.

```pattern
style: phonk
card: Hip-Hop/Drums/phonk
genre: Hip-Hop
subgenre: phonk
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-148
kick       : | 9...'..6.'9...'.6.. |
snare      : | .'.'.'.'''7'.'.'.'''.'.'.'.'''7'.'.'. |
snareGhost : | ....'....'....'..2. |
rim        : | ....'....'...3'...3 |
hatClosed  : | 5'.'4'.'''5'.'4'.'''5'.'4'.'''5'.'4'. |
```
Varies grooveA in 3 steps: adds a kick on the 'e' of 4, a ghost before it, and a second rim tick on the 'a' of 3.

```pattern
style: phonk
card: Hip-Hop/Drums/phonk
genre: Hip-Hop
subgenre: phonk
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-148
kick      : | 9...'..6.'9...'..5. | 9 |
snare     : | ....'7...'....'7.89 | . |
tomHigh   : | ....'....'....'..6. | . |
hatClosed : | 5.4.'5.4.'5.4.'5... | . |
crash     : | ....'....'....'.... | 9 |
```
Keeps the Memphis pocket through beat 3, turns beat 4 into a snare and tom pickup, and lands on kick plus crash.
