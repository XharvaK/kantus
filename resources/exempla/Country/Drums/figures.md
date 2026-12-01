# Country / Drums: Pattern Figures

Structure-only idiomatic drum figures for all ten Country styles. Real timing and velocity feel come from recorded performances (see `_datasets/`), never from these blocks.

## 1. country-two-beat (Kantus id: `country`)

```pattern
style: country
card: Country/Drums/country-two-beat
genre: Country
subgenre: country-two-beat
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-126
kick     : | 8...'....'7...'.... |
snare    : | ....'8...'....'8... |
hatClosed: | 5.4.'5.4.'5.4.'5.4. |
```
The bare two-beat: kick on 1 and 3, backbeat on 2 and 4, closed hats on the 8ths.

```pattern
style: country
card: Country/Drums/country-two-beat
genre: Country
subgenre: country-two-beat
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-126
kick     : | 8...'..6.'7...'.... |
snare    : | ....'8...'....'8... |
hatClosed: | 5.4.'5.4.'5.4.'5.3. |
```
Varies grooveA in 2 steps: adds a kick on the 'and' of 2 and softens the last hat.

```pattern
style: country
card: Country/Drums/country-two-beat
genre: Country
subgenre: country-two-beat
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-126
kick     : | 8...'....'7...'.... |9|
snare    : | ....'8...'....'567. |.|
tomLow   : | ....'....'....'...8 |.|
hatClosed: | 5.4.'5.4.'5.4.'.... |.|
crash    : | ....'....'....'.... |9|
```
Holds the two-beat through beat 3, rolls the snare across beat 4, lands on a floor tom and crashes the downbeat.

```pattern
style: country
card: Country/Drums/country-two-beat
genre: Country
subgenre: country-two-beat
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-126
progression: | G | C | G | D | G | C | G | D7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick     : | 8...'....'7...'.... | 8...'....'7...'.... | 8...'....'7...'...6 | 8...'....'7...'.... | 8...'....'7...'.... | 8...'....'7...'.... | 8...'....'7...'.... | 8...'....'7...'.... |
snare    : | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'5678 | ....'8...'....'8... | ....'8...'....'8... | ....'8..2'....'8... | ....'8...'7.7.'8..8 |
tomLow   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'.6.6'.67. |
hatClosed: | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'.... | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'....'.... |
```
Bars 1, 2, 5 and 6 are the bare two-beat; bar 3 adds a kick pickup on the 'a' of 4 (1 step); bar 4 rolls beat 4 on the snare; bar 7 ghosts the 'a' of 2 (1 step); bar 8 fills across beats 3 and 4 with alternating snare and floor tom.

```pattern
style: country
card: Country/Drums/country-two-beat
genre: Country
subgenre: country-two-beat
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-126
progression: | C | G | D | G | C | G | D7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash    : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick     : | 9...'....'8...'.... | 9...'....'8...'.... | 9...'....'8...'...7 | 9...'....'8...'.... | 9...'....'8...'.... | 9...'....'8...'.... | 9...'....'8...'.... | 9...'....'8...'.... |
snare    : | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'6789 | ....'9...'....'9... | ....'9...'....'9... | ....'9..2'....'9... | ....'9...'7.8.'9..9 |
tomHigh  : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'.7.7'.77. |
hatClosed: | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'.... | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'....'.... |
```
Lifts with a bar-1 crash, a louder 1-and-3 kick, a harder backbeat and 8th-note hats under it; bar 3 adds a kick on the 'a' of 4 (1 step); bar 4 rolls beat 4; bar 7 ghosts the 'a' of 2 (1 step); bar 8 runs a bigger snare and high-tom fill over beats 3 and 4.

## 2. train-beat

```pattern
style: train-beat
card: Country/Drums/train-beat
genre: Country
subgenre: train-beat
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-148
kick    : | 8...'....'7...'.... |
snare   : | 3546'8756'3546'8756 |
hatPedal: | ....'5...'....'5... |
```
The rolling train beat: continuous 16ths on the snare with the accents on 2 and 4, kick on 1 and 3, foot hi-hat on the backbeat.

```pattern
style: train-beat
card: Country/Drums/train-beat
genre: Country
subgenre: train-beat
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-148
kick    : | 8...'....'7...'...6 |
snare   : | 3546'8757'3546'8756 |
hatPedal: | ....'5...'....'5... |
```
Varies grooveA in 2 steps: a kick pickup on the 'a' of 4 and a heavier snare at the end of beat 2.

```pattern
style: train-beat
card: Country/Drums/train-beat
genre: Country
subgenre: train-beat
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-148
kick    : | 8...'....'7...'.... |9|
snare   : | 3546'8756'3546'678. |.|
tomMid  : | ....'....'....'...6 |.|
hatPedal: | ....'5...'....'.... |.|
crash   : | ....'....'....'.... |9|
```
Keeps the 16th roll to the end of beat 3, then accents beat 4 on snare with a mid-tom answer before the downbeat crash.

## 3. honky-tonk

```pattern
style: honky-tonk
card: Country/Drums/honky-tonk
genre: Country
subgenre: honky-tonk
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 104-132
kick     : | 8.....'......'7.....'...... |
snare    : | ......'6.....'......'6..... |
hatClosed: | 5...3.'5...3.'5...3.'5...3. |
```
The backbeat shuffle: kick on 1 and 3, brushy snare on 2 and 4, and the triplet hi-hat pattern that carries the lilt.

```pattern
style: honky-tonk
card: Country/Drums/honky-tonk
genre: Country
subgenre: honky-tonk
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 104-132
kick     : | 8.....'....6.'7.....'...... |
snare    : | .....2'6.....'......'6..... |
hatClosed: | 5...3.'5...3.'5...3.'5...3. |
```
Varies grooveA in 2 steps: a kick on the swung eighth of beat 2 and a snare ghost at the end of beat 1.

```pattern
style: honky-tonk
card: Country/Drums/honky-tonk
genre: Country
subgenre: honky-tonk
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 104-132
kick     : | 8.....'......'7.....'...... |9|
snare    : | ......'8.....'......'5.6.7. |.|
tomLow   : | ......'......'......'.6.7.8 |.|
hatClosed: | 5...3.'5...3.'5...3.'...... |.|
crash    : | ......'......'......'...... |9|
```
Holds the shuffle through beat 3, then trades snare and floor tom across beat 4 in triplet 16ths and lands on the crash.

## 4. western-swing

```pattern
style: western-swing
card: Country/Drums/western-swing
genre: Country
subgenre: western-swing
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
ride    : | 8.....'7...7.'7.....'7...7. |
hatPedal: | ......'4.....'......'4..... |
kick    : | 6.....'......'5.....'...... |
snare   : | ......'6.....'......'6..... |
```
The swing ride pattern with a feathered bass drum, brushes on 2 and 4, and the foot hi-hat marking the backbeat.

```pattern
style: western-swing
card: Country/Drums/western-swing
genre: Country
subgenre: western-swing
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
ride    : | 8.....'7...7.'7.....'7...7. |
hatPedal: | ......'4.....'......'4..... |
kick    : | 6.....'......'5.....'...5.. |
snare   : | .....2'6.....'......'6..... |
```
Varies grooveA in 2 steps: a brush ghost at the end of beat 1 and a bass-drum drop on the last triplet of beat 4.

```pattern
style: western-swing
card: Country/Drums/western-swing
genre: Country
subgenre: western-swing
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 128-168
ride   : | 8.....'7..7..'7.....'...... |.|
kick   : | 6.....'......'5.....'...... |9|
snare  : | ......'6.....'......'5..... |.|
tomHigh: | ......'......'......'.6.7.. |.|
tomLow : | ......'......'......'..7.8. |.|
crash  : | ......'......'......'...... |9|
```
Keeps the ride through beat 3 and answers with a snare and two-tom cascade across beat 4.

## 5. bluegrass

```pattern
style: bluegrass
card: Country/Drums/bluegrass
genre: Country
subgenre: bluegrass
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
kick     : | 8...'....'6...'.... |
sideStick: | ....'6...'....'6... |
hatClosed: | 5...'4...'5...'4... |
```
Bluegrass bands carry no drum kit, so this is the hired-kit fallback: a light two-beat with a rim or brush backbeat and quarter-note hats under the mandolin chuck.

```pattern
style: bluegrass
card: Country/Drums/bluegrass
genre: Country
subgenre: bluegrass
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
kick     : | 8...'....'6...'...5 |
sideStick: | ....'6...'....'6..2 |
hatClosed: | 5...'4...'5...'4... |
```
Varies grooveA in 2 steps: a kick on the 'a' of 4 and a softer last backbeat.

```pattern
style: bluegrass
card: Country/Drums/bluegrass
genre: Country
subgenre: bluegrass
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
kick     : | 8...'....'6...'.... |9|
snare    : | ....'6...'....'5678 |.|
hatClosed: | 5...'4...'....'.... |.|
crash    : | ....'....'....'.... |9|
```
Straight two-beat to beat 3, then a short snare run in beat 4 that hands over to the banjo roll on the downbeat.

## 6. outlaw-country

```pattern
style: outlaw-country
card: Country/Drums/outlaw-country
genre: Country
subgenre: outlaw-country
part: grooveA
same_as: Country/Drums/country-two-beat
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-122
kick     : | 8...'....'7.6.'.... |
snare    : | ....'8...'....'8... |
hatClosed: | 5.4.'5.4.'5.4.'5.4. |```
The dry outlaw backbeat: kick on 1, 3 and the 'and' of 3, a close snare on 2 and 4, and flat 8th hats with no open barks. Both styles share the same core backbeat or stroke skeleton; tempo, accent and fill vocabulary carry the style difference.

```pattern
style: outlaw-country
card: Country/Drums/outlaw-country
genre: Country
subgenre: outlaw-country
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-122
kick     : | 8...'....'7.6.'...5 |
snare    : | ....'8..2'....'8... |
hatClosed: | 5.4.'5.4.'5.4.'5.4. |
```
Varies grooveA in 2 steps: a snare ghost on the 'a' of 2 and a kick pickup on the 'a' of 4.

```pattern
style: outlaw-country
card: Country/Drums/outlaw-country
genre: Country
subgenre: outlaw-country
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-122
kick     : | 8...'....'7.6.'.... |9|
snare    : | ....'8...'....'5..7 |.|
tomLow   : | ....'....'....'..6. |.|
hatClosed: | 5.4.'5.4.'5.4.'.... |.|
crash    : | ....'....'....'.... |9|
```
Plays the dry groove through beat 3, then a two-note snare and floor-tom punch in beat 4 rather than a long roll.

## 7. modern-country

```pattern
style: modern-country
card: Country/Drums/modern-country
genre: Country
subgenre: modern-country
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-126
kick     : | 9...'..6.'8...'.... |
snare    : | ....'9...'....'9... |
hatClosed: | 6.5.'6.5.'6.5.'6.5. |
```
The modern pop backbeat: a pushed kick on 1 and the 'and' of 2, a big snare on 2 and 4, and steady 8th hats with a soft offbeat.

```pattern
style: modern-country
card: Country/Drums/modern-country
genre: Country
subgenre: modern-country
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-126
kick     : | 9...'..6.'8...'..6. |
snare    : | ....'9...'....'9... |
hatClosed: | 6.5.'6.5.'6.5.'6.4. |
```
Varies grooveA in 2 steps: a second kick anticipation on the 'and' of 4 and a softer last hat.

```pattern
style: modern-country
card: Country/Drums/modern-country
genre: Country
subgenre: modern-country
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-126
kick     : | 9...'..6.'8...'.... |9|
snare    : | ....'9...'....'6.78 |.|
tomHigh  : | ....'....'....'.6.. |.|
hatClosed: | 6.5.'6.5.'6.5.'.... |.|
crash    : | ....'....'....'.... |9|
```
Keeps the big backbeat to beat 3, then a snare and high-tom burst in beat 4 with a crash landing.

## 8. americana

```pattern
style: americana
card: Country/Drums/americana
genre: Country
subgenre: americana
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-112
kick     : | 6...'....'5...'.... |
snare    : | ....'5...'....'5... |
hatClosed: | 4.3.'4.3.'4.3.'4.3. |
shaker   : | ..3.'..3.'..3.'..3. |
```
A loose, low kit: soft kick on 1 and 3, roomy snare on 2 and 4, 8th hats and a shaker carrying the top.

```pattern
style: americana
card: Country/Drums/americana
genre: Country
subgenre: americana
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-112
kick     : | 6...'..4.'5...'.... |
snare    : | ....'5...'....'5... |
hatClosed: | 4.3.'4.3.'4.3.'4.3. |
shaker   : | ..3.'..3.'..3.'...2 |
```
Varies grooveA in 2 steps: a quiet kick on the 'and' of 2 and a softer shaker at the end of the bar.

```pattern
style: americana
card: Country/Drums/americana
genre: Country
subgenre: americana
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-112
kick     : | 6...'....'5...'.... |9|
snare    : | ....'5...'....'.4.5 |.|
tomLow   : | ....'....'....'..4. |.|
hatClosed: | 4.3.'4.3.'4.3.'.... |.|
crash    : | ....'....'....'.... |.|
```
Keeps the loose groove to beat 3 and answers with two soft snare taps and a floor tom in beat 4.

## 9. folk-rock

```pattern
style: folk-rock
card: Country/Drums/folk-rock
genre: Country
subgenre: folk-rock
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-128
kick      : | 8...'..6.'8...'.... |
snare     : | ....'7...'....'7... |
hatClosed : | 5.4.'5.4.'5.4.'5.4. |
tambourine: | ..5.'..5.'..5.'..5. |
```
A straight folk-rock kit: kick on 1, 3 and the 'and' of 2, snare on 2 and 4, 8th hats with tambourine on the offbeats.

```pattern
style: folk-rock
card: Country/Drums/folk-rock
genre: Country
subgenre: folk-rock
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-128
kick      : | 8...'..6.'8.6.'.... |
snare     : | ....'7...'....'7..3 |
hatClosed : | 5.4.'5.4.'5.4.'5.4. |
tambourine: | ..5.'..5.'..5.'..5. |
```
Varies grooveA in 2 steps: a kick on the 'and' of 3 and a light snare ghost on the 'a' of 4.

```pattern
style: folk-rock
card: Country/Drums/folk-rock
genre: Country
subgenre: folk-rock
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-128
kick     : | 8...'..6.'8...'.... |9|
snare    : | ....'7...'....'567. |.|
tomMid   : | ....'....'....'...6 |.|
hatClosed: | 5.4.'5.4.'5.4.'.... |.|
crash    : | ....'....'....'.... |9|
```
Holds the straight groove through beat 3, then a snare and mid-tom lift in beat 4 into the chorus.

## 10. country-ballad

```pattern
style: country-ballad
card: Country/Drums/country-ballad
genre: Country
subgenre: country-ballad
part: grooveA
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 62-78
kick     : | 8...'....'.... |
sideStick: | ....'6...'6... |
hatClosed: | 5...'4...'4... |
```
The 3/4 ballad: kick on 1, side-stick on 2 and 3, and a quiet hat on every beat.

```pattern
style: country-ballad
card: Country/Drums/country-ballad
genre: Country
subgenre: country-ballad
part: grooveB
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 62-78
kick     : | 8...'....'...5 |
sideStick: | ....'6...'6... |
hatClosed: | 5...'4...'4..3 |
```
Varies grooveA in 2 steps: a soft kick pickup on beat 3 and a softer final hat.

```pattern
style: country-ballad
card: Country/Drums/country-ballad
genre: Country
subgenre: country-ballad
part: fill1Bar
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 62-78
kick     : | 8...'....'.... |9|
snare    : | ....'....'5678 |.|
hatClosed: | 5...'4...'.... |.|
crash    : | ....'....'.... |.|
```
Keeps the waltz through beat 2, then a four-note snare roll across beat 3 onto a crash.
