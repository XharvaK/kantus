# Ballad-Songwriter / Drums: Pattern Figures

Structure-only idiomatic drum figures for all six Ballad-Songwriter styles. Real timing and velocity curves come from recorded performances, never from these blocks.

## 1. piano-ballad (Kantus id: `ballad`)

```pattern
style: ballad
card: Ballad-Songwriter/Drums/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
kick      : | 6...'....'..5.'.... |
snare     : | ....'....'6...'.... |
hatClosed : | 4.3.'4.3.'4.3.'4.3. |
```
Soft brush-feel ballad anchor: kick on 1 and the 'and' of 3, one backbeat on beat 3, quiet 8th hi-hat keeping the pulse in two.

```pattern
style: ballad
card: Ballad-Songwriter/Drums/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
kick      : | 6...'....'..5.'..4. |
snare     : | ....'....'6...'...2 |
hatClosed : | 4.3.'4.3.'4.3.'4.3. |
```
Varies grooveA in 2 steps: a soft kick pickup on the 'and' of 4 and a brushed ghost on 16.

```pattern
style: ballad
card: Ballad-Songwriter/Drums/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
kick      : | 6...'....'..5.'.... |9|
snare     : | ....'....'6...'5.56 |.|
tomMid    : | ....'....'....'.6.. |.|
hatClosed : | 4.3.'4.3.'4.3.'.... |.|
crash     : | ....'....'....'.... |8|
```
Holds the ballad groove through beat 2, then a soft snare and mid-tom fill across beat 4, landing on kick and crash.

```pattern
style: ballad
card: Ballad-Songwriter/Drums/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-72
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick      : | 6...'....'..5.'.... | 6...'....'..5.'.... | 6...'..4.'..5.'.... | 6...'....'..5.'.... | 6...'....'..5.'.... | 6...'....'..5.'.... | 6...'....'..5.'.... | 6...'....'..5.'.... |
snare     : | ....'....'6...'.... | ....'....'6...'.... | ....'....'6...'.... | ....'....'6...'5.56 | ....'....'6...'.... | ....'....'6...'.... | ....'....'6...'.3.. | ....'....'5.6.'7... |
hatClosed : | 4.3.'4.3.'4.3.'4.3. | 4.3.'4.3.'4.3.'4.3. | 4.3.'4.3.'4.3.'4.3. | 4.3.'4.3.'4.3.'.... | 4.3.'4.3.'4.3.'4.3. | 4.3.'4.3.'4.3.'4.3. | 4.3.'4.3.'4.3.'4... | 4.3.'4.3.'....'.... |
hatOpen   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..4. | ....'....'....'.... |
tomMid    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.7.. |
tomLow    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..8. |
```
Bars 1, 2, 5 and 6 are the anchor; bar 3 adds a kick on the 'and' of 2 (1 step); bar 4 keeps the fill inside its last beat with a 5-5-6 snare lift; bar 7 adds a ghost on the 'e' of 4 and an open-hat breath on the 'and' of 4 (2 steps); bar 8 opens into a two-beat snare and tom climb.

```pattern
style: ballad
card: Ballad-Songwriter/Drums/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-72
progression: | C | G | Am | F | C | G | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick      : | 8...'..6.'..6.'.... | 8...'..6.'..6.'.... | 8...'..6.'..6.'..6. | 8...'..6.'..6.'.... | 8...'..6.'..6.'.... | 8...'..6.'..6.'.... | 8...'..6.'..6.'6... | 8...'..6.'..6.'.... |
snare     : | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'5.66 | ....'....'8...'.... | ....'....'8...'.... | ....'....'8...'...4 | ....'....'8.8.'8... |
hatClosed : | ..4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5... | 5.4.'5.4.'5.4.'.... | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'....'.... |
hatOpen   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'..5. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
tomHigh   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.7.. |
tomMid    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..7. |
tomLow    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...8 |
```
Chorus lifts over verse8 with a bar-1 crash, a louder backbeat, a kick on beat 2, and brighter 8th hats; bar 3 adds an open-hat bark on the 'and' of 4 (1 step); bar 4 turns around inside its last beat; bar 7 adds a beat-4 kick and a soft snare answer (2 steps); bar 8 climbs through snare and toms into the next section.

## 2. acoustic-ballad

```pattern
style: acoustic-ballad
card: Ballad-Songwriter/Drums/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
kick      : | 5...'....'..4.'.... |
sideStick : | ....'....'5...'.... |
shaker    : | 3.4.'3.4.'3.4.'3.4. |
```
Acoustic-ballad anchor: a soft kick on 1 and the 'and' of 3, one sideStick on beat 3, shaker 8ths carrying the time.

```pattern
style: acoustic-ballad
card: Ballad-Songwriter/Drums/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
kick      : | 5...'....'..4.'..3. |
sideStick : | ....'....'5...'.... |
snare     : | ....'....'....'...2 |
shaker    : | 3.4.'3.4.'3.4.'3.4. |
```
Varies grooveA in 2 steps: a quiet kick pickup on the 'and' of 4 and a brushed snare breath on 16.

```pattern
style: acoustic-ballad
card: Ballad-Songwriter/Drums/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
kick      : | 5...'....'..4.'.... |9|
sideStick : | ....'....'5...'.... |.|
snare     : | ....'....'....'4.5. |.|
tomLow    : | ....'....'....'...5 |.|
shaker    : | 3.4.'3.4.'3.4.'.... |.|
crash     : | ....'....'....'.... |8|
```
Keeps the shaker and kick through beat 2, then a light snare and floor-tom lift in beat 4 with the shaker dropping out, landing on kick and crash.

## 3. ballad-6-8

```pattern
style: ballad-6-8
card: Ballad-Songwriter/Drums/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: grooveA
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
kick      : | 6.....'..4... |
snare     : | ......'6..... |
hatClosed : | 4.3.3.'4.3.3. |
```
6/8 ballad anchor grouped 6+6: kick on the 1st and 5th eighths, backbeat on the 4th eighth, soft eighth-note hat with the 3+3 accent.

```pattern
style: ballad-6-8
card: Ballad-Songwriter/Drums/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: grooveB
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
kick      : | 6...3.'..4... |
snare     : | ......'6..... |
hatClosed : | 4.3.3.'4.3... |
hatOpen   : | ......'....4. |
```
Varies grooveA in 2 steps: a felt kick on the 3rd eighth and an open-hat lift on the 6th eighth.

```pattern
style: ballad-6-8
card: Ballad-Songwriter/Drums/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: fill1Bar
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
kick      : | 6.....'..4... |9|
snare     : | ......'5.5.6. |.|
hatClosed : | 4.3.3.'...... |.|
tomLow    : | ......'.....6 |.|
crash     : | ......'...... |8|
```
Holds the 6/8 groove through the first half, then a soft snare climb on the second half with the hat out, landing on kick and crash.

## 4. waltz-3-4

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Drums/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: grooveA
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
kick      : | 6...'....'.... |
sideStick : | ....'5...'5... |
hatClosed : | 4.3.'4.3.'4.3. |
```
Slow waltz anchor in 3/4: kick on beat 1, sideStick on beats 2 and 3, light 8th hat underneath.

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Drums/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: grooveB
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
kick      : | 6...'....'..4. |
sideStick : | ....'5...'5... |
snare     : | ....'....'...2 |
hatClosed : | 4.3.'4.3.'4.3. |
```
Varies grooveA in 2 steps: a soft kick on the 'and' of 3 and a brushed ghost on the last 16th.

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Drums/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: fill1Bar
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
kick      : | 6...'....'.... |9|
sideStick : | ....'5...'5... |.|
snare     : | ....'....'..5. |.|
tomMid    : | ....'....'...5 |.|
hatClosed : | 4.3.'4.3.'4... |.|
crash     : | ....'....'.... |8|
```
Holds beats 1 and 2, then a snare and mid-tom lift across the second half of beat 3, landing on kick and crash.

## 5. folk-singer-songwriter

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Drums/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
kick       : | 5...'....'4...'.... |
snare      : | ....'5...'....'5... |
snareGhost : | ....'....'....'..2. |
shaker     : | 4.3.'4.3.'4.3.'4.3. |
```
Folk anchor in brushes: soft kick on 1 and 3, brush snare on 2 and 4 with one ghost on the 'and' of 4, shaker 8ths.

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Drums/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
kick       : | 5...'..4.'4...'.... |
snare      : | ....'5...'....'5... |
snareGhost : | ....'....'....'..22 |
shaker     : | 4.3.'4.3.'4.3.'4.3. |
```
Varies grooveA in 2 steps: a brush kick push on the 'and' of 2 and a second ghost on 16.

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Drums/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
kick   : | 5...'..4.'4...'.... |9|
snare  : | ....'5...'....'5566 |.|
shaker : | 4.3.'4.3.'4.3.'.... |.|
crash  : | ....'....'....'.... |8|
```
Keeps the brush groove to beat 2, then a four-note brush roll across beat 4, landing on kick and crash.

## 6. chamber-pop

```pattern
style: chamber-pop
card: Ballad-Songwriter/Drums/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
kick       : | 6...'....'5...'.... |
snare      : | ....'5...'....'5... |
tambourine : | ..4.'..4.'..4.'..4. |
```
Chamber-pop anchor: soft kick on 1 and 3, light snare on 2 and 4, tambourine on the offbeat 8ths for the lift.

```pattern
style: chamber-pop
card: Ballad-Songwriter/Drums/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
kick       : | 6...'....'5...'..4. |
snare      : | ....'5...'....'5..2 |
tambourine : | ..4.'..4.'..4.'..4. |
```
Varies grooveA in 2 steps: a kick pickup on the 'and' of 4 and a soft snare on 16.

```pattern
style: chamber-pop
card: Ballad-Songwriter/Drums/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
kick       : | 6...'....'5...'.... |9|
snare      : | ....'5...'....'66.. |.|
tomMid     : | ....'....'....'..6. |.|
tomLow     : | ....'....'....'...7 |.|
tambourine : | ..4.'..4.'..4.'.... |.|
crash      : | ....'....'....'.... |8|
```
Holds the tambourine groove through beat 2, then a mallet-like snare and tom figure across beat 4, landing on kick and crash.
