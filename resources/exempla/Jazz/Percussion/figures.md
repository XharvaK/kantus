# Jazz / Percussion: Pattern Figures

Structure-only idiomatic percussion figures for all fourteen Jazz styles. Swing, bebop, two-feel, ballad, waltz, hard-bop, modal, big-band and gypsy-jazz blocks sit on the sixteenth-triplet grid (24 steps in 4/4, 18 in 3/4, grouping 6+6 and so on); straight-eighth, second-line and 4/4 fusion blocks use the straight 16th grid with 4+4+4+4; the 7/4 and 11/4 fusion blocks use 28 and 44 straight steps. Percussion lanes use one character per step: `.` rest, 1-3 ghost, 4-6 normal, 7-9 accent. Groups are separated by `'` and bars by `|`. Real timing and velocity curves come from recorded players (see `_datasets/`); these blocks carry stroke placement, density and accent only.

Jazz percussion is a colour chair, not a second kit: the shaker usually duplicates the ride's swung eighth, the congas answer the piano's comping, and the cowbell or tambourine marks 2 and 4. Where a style has no percussion in its classic line-up (gypsy jazz above all) the figures say so and stay minimal.


## 1. swing

```pattern
style: swing
card: Jazz/Percussion/swing
genre: Jazz
subgenre: swing
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
shaker       : | ....4.'....4.'....4.'....4. |
cabasa       : | 4...3.'4...3.'4...3.'4...3. |
cowbell      : | ......'5.....'......'6..... |
congaOpen    : | 5.....'......'5.....'...... |
congaSlap    : | ......'....5.'......'....6. |
```
Main swing percussion bed: shaker on the swung offbeat of every beat, cabasa on the quarters, cowbell on 2 and 4, low conga open on 1 and 3, high conga slap on the swung 'and' of 2 and the swung 'and' of 4.

```pattern
style: swing
card: Jazz/Percussion/swing
genre: Jazz
subgenre: swing
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
shaker       : | ....4.'....4.'....4.'....4. |
cabasa       : | 4...4.'4...3.'4...3.'4...3. |
cowbell      : | ......'5.....'......'6..... |
congaOpen    : | 5.....'......'5.....'...... |
congaSlap    : | ......'....5.'......'...56. |
```
Varies grooveA in 2 steps: the cabasa opens the swung 'and' of 1 at a normal stroke and the high conga adds a second slap late in beat 4.

```pattern
style: swing
card: Jazz/Percussion/swing
genre: Jazz
subgenre: swing
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
shaker       : | ....4.'....4.'....4.'....4. | . |
cabasa       : | 4...3.'4...3.'4...3.'4...3. | . |
cowbell      : | ......'6.....'......'7..4.. | . |
congaOpen    : | 5.....'......'5.....'56.7.. | 9 |
congaSlap    : | ......'....5.'......'..6.7. | . |
```
One-bar fill: the bed holds to beat 3, then the congas and cowbell roll the last beat; the landing is a single accent on the low conga.


## 2. bebop

```pattern
style: bebop
card: Jazz/Percussion/bebop
genre: Jazz
subgenre: bebop
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
shaker       : | ....4.'....4.'....4.'....4. |
cabasa       : | 4.....'4.....'4.....'4..... |
cowbell      : | ......'5.....'......'5..... |
congaOpen    : | 5.....'......'......'...... |
congaSlap    : | ......'....5.'......'....5. |
```
Main bebop percussion bed: light shaker on the swung offbeats, cabasa on the quarters, cowbell on 2 and 4, one low conga open on beat 1 and two slaps on the swung offbeats of 2 and 4.

```pattern
style: bebop
card: Jazz/Percussion/bebop
genre: Jazz
subgenre: bebop
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
shaker       : | ....4.'....4.'....4.'....4. |
cabasa       : | 4.....'4.....'4.....'3..... |
cowbell      : | ......'5.....'......'5..... |
congaOpen    : | 5.....'......'......'...... |
congaSlap    : | ......'....5.'......'....6. |
```
Varies grooveA in 2 steps: the cabasa drops to a ghost on beat 4 and the last conga slap lands one triplet later and harder.

```pattern
style: bebop
card: Jazz/Percussion/bebop
genre: Jazz
subgenre: bebop
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
shaker       : | ....4.'....4.'....4.'....4. | . |
cabasa       : | 4.....'4.....'4.....'4..... | . |
cowbell      : | ......'5.....'......'6..... | . |
congaOpen    : | 5.....'......'......'56.... | 9 |
congaSlap    : | ......'....5.'......'..678. | . |
```
One-bar fill: beats 1 to 3 hold the light bed, then the high conga rolls the last beat; the landing is a single accent on the low conga.


## 3. two-feel

```pattern
style: two-feel
card: Jazz/Percussion/two-feel
genre: Jazz
subgenre: two-feel
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
shaker       : | ......'3.....'......'3..... |
cabasa       : | 4.....'4.....'4.....'4..... |
cowbell      : | 4.....'......'3.....'...... |
congaOpen    : | 4.....'......'4.....'...... |
congaSlap    : | ......'....4.'......'....3. |
```
Main two-feel percussion bed: shaker on 2 and 4 only, cabasa on the quarters, a dry cowbell click on 1 and 3, low conga open on 1 and 3 and a single slap on the swung 'and' of 2.

```pattern
style: two-feel
card: Jazz/Percussion/two-feel
genre: Jazz
subgenre: two-feel
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
shaker       : | ......'3.....'......'3..... |
cabasa       : | 4.....'4.....'4.....'4...4. |
cowbell      : | 4.....'......'3.....'...... |
congaOpen    : | 4.....'......'4.....'...... |
congaSlap    : | ......'....4.'......'....4. |
```
Varies grooveA in 1 steps: the cabasa adds the swung 'and' of 4 and the conga slap grows from a ghost to a normal stroke.

```pattern
style: two-feel
card: Jazz/Percussion/two-feel
genre: Jazz
subgenre: two-feel
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
shaker       : | ......'4.....'......'4...4. | . |
cabasa       : | 4.....'4.....'4.....'4..... | . |
cowbell      : | 4.....'......'3.....'4..... | . |
congaOpen    : | 4.....'......'4.....'4.5.6. | 8 |
congaSlap    : | ......'....4.'......'.5.6.. | . |
```
One-bar fill: the two-feel bed holds, then the congas open through beat 4; the landing is a single accent on the low conga.


## 4. ballad-brushes

```pattern
style: ballad-brushes
card: Jazz/Percussion/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
cabasa       : | 3...2.'3...2.'3...2.'3...2. |
shaker       : | ......'......'2.....'2..... |
congaOpen    : | 3.....'......'3.....'...... |
```
Main ballad-brushes percussion bed: cabasa sweeping continuous eighths at a whisper, two soft shaker strokes on 3 and 4, and one mallet stroke on the low conga on 1 and 3.

```pattern
style: ballad-brushes
card: Jazz/Percussion/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
cabasa       : | 3...3.'3...2.'3...2.'3...2. |
shaker       : | ......'......'2.....'2..... |
congaOpen    : | 3.....'......'4.....'...... |
```
Varies grooveA in 2 steps: the cabasa opens the swung 'and' of 1 and the conga's second stroke grows from a ghost to a normal tone.

```pattern
style: ballad-brushes
card: Jazz/Percussion/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
cabasa       : | 3...2.'3...2.'3...2.'3.3.3. | . |
shaker       : | ......'......'2.....'2.2.3. | . |
congaOpen    : | 3.....'......'3.....'3.4.4. | 5 |
```
One-bar fill: the sweep continues while the conga swells through beat 4; the landing is a single accent on the low conga.


## 5. jazz-waltz

```pattern
style: jazz-waltz
card: Jazz/Percussion/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: grooveA
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
shaker       : | 4.....'4.....'4..... |
cabasa       : | ......'4...3.'4...3. |
cowbell      : | ......'5.....'4..... |
congaOpen    : | 5.....'4.....'...... |
congaSlap    : | ......'....5.'...... |
```
Main jazz-waltz percussion bed: shaker on all three beats, cabasa on 2, the swung 'and' of 2 and 3, cowbell on 2 and 3, low conga open on 1 and 2 and a slap on the swung 'and' of 2.

```pattern
style: jazz-waltz
card: Jazz/Percussion/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: grooveB
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
shaker       : | 4.....'4.....'4..... |
cabasa       : | ......'4...3.'4...3. |
cowbell      : | ......'5.....'5..... |
congaOpen    : | 5.....'4.....'...... |
congaSlap    : | ......'....5.'....4. |
```
Varies grooveA in 2 steps: the cowbell lifts on beat 3 and the high conga adds a slap on the last triplet of the bar.

```pattern
style: jazz-waltz
card: Jazz/Percussion/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: fill1Bar
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
shaker       : | 4.....'4.....'4.4.44 | . |
cabasa       : | ......'4...3.'4.4.44 | . |
cowbell      : | ......'5.....'6.5... | . |
congaOpen    : | 5.....'4.....'556... | 9 |
congaSlap    : | ......'....5.'...67. | . |
```
One-bar fill: the waltz bed holds to beat 2, then the congas roll beat 3; the landing is a single accent on the low conga.


## 6. hard-bop

```pattern
style: hard-bop
card: Jazz/Percussion/hard-bop
genre: Jazz
subgenre: hard-bop
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
congaOpen    : | 6.....'5.....'6.....'...... |
congaSlap    : | ....5.'....6.'......'6...5. |
cowbell      : | ......'6.....'......'7..... |
shaker       : | ....4.'....4.'....4.'....4. |
```
Main hard-bop percussion bed: low conga open on 1, 2 and 3, high conga slaps on the backbeat of 2 and 4 and late in 4, cowbell with the backbeat, shaker on the swung offbeats.

```pattern
style: hard-bop
card: Jazz/Percussion/hard-bop
genre: Jazz
subgenre: hard-bop
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
congaOpen    : | 6.....'5.....'7.....'...... |
congaSlap    : | ....5.'....6.'......'6...5. |
cowbell      : | ......'6.....'......'7..... |
shaker       : | ....4.'....4.'..3.4.'....4. |
```
Varies grooveA in 2 steps: the low conga opens harder on beat 3 and the shaker adds a ghost late in beat 3.

```pattern
style: hard-bop
card: Jazz/Percussion/hard-bop
genre: Jazz
subgenre: hard-bop
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
congaOpen    : | 5.....'5.....'5.....'66.... | 9 |
congaSlap    : | ....5.'....5.'......'6.778. | . |
cowbell      : | ......'6.....'......'7..... | . |
shaker       : | ....4.'....4.'....5.'55555. | . |
```
One-bar fill: the conga and shaker roll the last beat over the backbeat; the landing is a single accent on the low conga.


## 7. modal

```pattern
style: modal
card: Jazz/Percussion/modal
genre: Jazz
subgenre: modal
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
shaker       : | 3...3.'3...3.'3...3.'3...3. |
congaOpen    : | 5.....'......'5.....'...... |
congaSlap    : | ......'5.....'......'5..... |
cowbell      : | 4.....'..4...'....4.'...... |
```
Main modal percussion bed: continuous swung eighths on the shaker, low conga open on 1 and 3, high conga slap on 2 and 4, and a cowbell three-beat cycle that cuts across the bar.

```pattern
style: modal
card: Jazz/Percussion/modal
genre: Jazz
subgenre: modal
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
shaker       : | 3...3.'3...3.'3...3.'3...3. |
congaOpen    : | 5.....'......'5.....'...... |
congaSlap    : | ......'5.....'......'6..... |
cowbell      : | 4.....'..5...'....4.'...... |
```
Varies grooveA in 2 steps: the cowbell's middle stroke grows and the high conga's second slap is accented, so the cross rhythm turns.

```pattern
style: modal
card: Jazz/Percussion/modal
genre: Jazz
subgenre: modal
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
shaker       : | 3...3.'3...3.'3...3.'3.3.3. | . |
congaOpen    : | 5.....'......'5.....'56.... | 9 |
congaSlap    : | ......'5.....'......'5.678. | . |
cowbell      : | 5.....'..4...'....5.'...... | . |
```
One-bar fill: the vamp holds, then the congas roll the last beat without breaking the shaker; the landing is a single accent on the low conga.


## 8. straight-eighth

```pattern
style: straight-eighth
card: Jazz/Percussion/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
shaker       : | 4.3.'4.3.'4.3.'4.3. |
cabasa       : | .3..'.3..'.3..'.3.. |
congaOpen    : | 5...'....'5...'.... |
congaSlap    : | ....'5...'....'5... |
cowbell      : | 5...'....'4...'.... |
```
Main straight-eighth percussion bed: even 8th shaker, cabasa on the offbeat 16ths, low conga open on 1 and 3, high conga slap on 2 and 4, cowbell on 1 and 3.

```pattern
style: straight-eighth
card: Jazz/Percussion/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
shaker       : | 4.3.'4.3.'4.3.'4.3. |
cabasa       : | .3..'.3..'.4..'.3.. |
congaOpen    : | 5...'....'5...'.... |
congaSlap    : | ....'5...'....'6... |
cowbell      : | 5...'....'4...'.... |
```
Varies grooveA in 2 steps: the cabasa lifts its offbeat 16th on the 'e' of 3 and the second conga slap is accented.

```pattern
style: straight-eighth
card: Jazz/Percussion/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
shaker       : | 4.3.'4.3.'4.3.'4444 | . |
cabasa       : | .3..'.3..'.3..'.34. | . |
congaOpen    : | 5...'....'5...'56.. | 9 |
congaSlap    : | ....'5...'....'6.67 | . |
cowbell      : | 5...'....'4...'5... | . |
```
One-bar fill: the even bed holds, then the congas fill the last beat; the landing is a single accent on the low conga.


## 9. new-orleans-second-line

```pattern
style: new-orleans-second-line
card: Jazz/Percussion/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
cowbell      : | ....'6.5.'....'6.5. |
tambourine   : | 4.4.'5.4.'4.4.'5.4. |
congaOpen    : | 5...'..5.'5...'.... |
congaSlap    : | ..6.'....'..6.'.... |
shaker       : | 3.3.'3.3.'3.3.'3.3. |
```
Main new-orleans-second-line percussion bed: cowbell on 2 and 4 with a push on the 'and' of 2 and the 'and' of 4, tambourine on the 8ths, low conga on beat 1, the 'and' of 2 and beat 3, high conga slaps on the 'and' of 1 and the 'and' of 3.

```pattern
style: new-orleans-second-line
card: Jazz/Percussion/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
cowbell      : | ....'6.5.'....'6.5. |
tambourine   : | 4.4.'5.4.'4.4.'5.5. |
congaOpen    : | 5...'..5.'5...'.... |
congaSlap    : | ..6.'....'..7.'.... |
shaker       : | 3.3.'3.3.'3.3.'3.3. |
```
Varies grooveA in 2 steps: the high conga slap grows on the 'and' of 3 and the tambourine accents the last 8th of the bar.

```pattern
style: new-orleans-second-line
card: Jazz/Percussion/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
cowbell      : | ....'6.5.'....'6.5. | . |
tambourine   : | 4.4.'5.4.'4.4.'5566 | . |
congaOpen    : | 5...'..5.'5...'56.. | 9 |
congaSlap    : | ..6.'....'..6.'..67 | . |
shaker       : | 3.3.'3.3.'3.3.'4.4. | . |
```
One-bar fill: the march holds to beat 3, then congas and tambourine roll the last beat; the landing is a single accent on the low conga.


## 10. gypsy-jazz

```pattern
style: gypsy-jazz
card: Jazz/Percussion/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
shaker       : | ......'3.....'......'3..... |
cabasa       : | 3.....'3.....'3.....'3..... |
```
Main gypsy-jazz percussion bed: shaker on 2 and 4 and a cabasa on the four beats, with no conga and no cowbell because most groups carry no percussion at all.

```pattern
style: gypsy-jazz
card: Jazz/Percussion/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
shaker       : | ......'3.....'......'4..... |
cabasa       : | 3.....'4.....'3.....'3..... |
```
Varies grooveA in 2 steps: the cabasa accents 2 and the shaker answers with a normal stroke on 4.

```pattern
style: gypsy-jazz
card: Jazz/Percussion/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
shaker       : | ......'3.....'......'44556. | 7 |
cabasa       : | 3.....'3.....'3.....'3..... | . |
```
One-bar fill: the two strokes hold, then the shaker rolls the last beat and lands alone because there is no low drum; the landing is a single accent on the low conga.


## 11. big-band

```pattern
style: big-band
card: Jazz/Percussion/big-band
genre: Jazz
subgenre: big-band
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
tambourine   : | ......'5.....'......'6..... |
cowbell      : | 5.....'......'5.....'...... |
shaker       : | ....4.'....4.'....4.'....4. |
timbale      : | ......'6.....'......'6...5. |
congaOpen    : | 6.....'......'5.....'...... |
```
Main big-band percussion bed: tambourine on 2 and 4, cowbell on the first beat of each written figure, shaker on the swung offbeats, timbale doubling the brass stabs and low conga on 1 and 3.

```pattern
style: big-band
card: Jazz/Percussion/big-band
genre: Jazz
subgenre: big-band
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
tambourine   : | ......'5.....'......'6..... |
cowbell      : | 5.....'......'4.....'...... |
shaker       : | ....4.'....4.'....4.'....4. |
timbale      : | ......'6.....'......'6...6. |
congaOpen    : | 6.....'......'5.....'...... |
```
Varies grooveA in 2 steps: the timbale accents the last 8th of the bar and the cowbell drops to a normal stroke on beat 3.

```pattern
style: big-band
card: Jazz/Percussion/big-band
genre: Jazz
subgenre: big-band
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
tambourine   : | ......'5.....'......'6.5.5. | . |
cowbell      : | 5.....'......'5.....'6..... | . |
shaker       : | ....4.'....4.'....4.'4.4.4. | . |
timbale      : | ......'6.....'......'667... | . |
congaOpen    : | 6.....'......'5.....'67.... | 9 |
```
One-bar fill: the written figure holds, then timbale and conga fill the last beat; the landing is a single accent on the low conga.


## 12. jazz-fusion-4-4

```pattern
style: jazz-fusion-4-4
card: Jazz/Percussion/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
congaOpen    : | 6..5'....'6..5'.... |
congaSlap    : | ....'6.5.'....'6.5. |
shaker       : | 3333'3333'3333'3333 |
cabasa       : | .3..'.3..'.3..'.3.. |
cowbell      : | ..5.'....'..5.'.... |
```
Main jazz-fusion-4-4 percussion bed: low conga on 1, the 'a' of 1, 3 and the 'a' of 3, high conga slaps on 2, the 'and' of 2, 4 and the 'and' of 4, 16th shaker, offbeat cabasa and cowbell on the 'and' of 1 and the 'and' of 3.

```pattern
style: jazz-fusion-4-4
card: Jazz/Percussion/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
congaOpen    : | 6..5'....'6..5'.... |
congaSlap    : | ....'6.5.'....'6.6. |
shaker       : | 3333'3333'3333'3333 |
cabasa       : | .3..'.3..'.4..'.3.. |
cowbell      : | ..5.'....'..5.'.... |
```
Varies grooveA in 2 steps: the cabasa lifts its 'e' of 3 and the last conga slap is accented into the next bar.

```pattern
style: jazz-fusion-4-4
card: Jazz/Percussion/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
congaOpen    : | 6..5'....'6..5'66.. | 9 |
congaSlap    : | ....'6.5.'....'5.78 | . |
shaker       : | 3333'3333'3333'4444 | . |
cabasa       : | .3..'.3..'.3..'.3.. | . |
cowbell      : | ..5.'....'..5.'5... | . |
```
One-bar fill: the vamp holds to beat 3, then the congas roll the last beat over the 16th shaker; the landing is a single accent on the low conga.


## 13. jazz-fusion-7-4

```pattern
style: jazz-fusion-7-4
card: Jazz/Percussion/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: grooveA
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
cowbell      : | 7...............'7.......5... |
congaOpen    : | 6...5...........'6...5....... |
congaSlap    : | ........5...5...'........5.5. |
shaker       : | 3.3.3.3.3.3.3.3.'3.3.3.3.3.3. |
```
Main jazz-fusion-7-4 percussion bed: cowbell and low conga on the 4+3 group starts, high conga slaps inside each group, and 8th shaker across all seven beats.

```pattern
style: jazz-fusion-7-4
card: Jazz/Percussion/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: grooveB
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
cowbell      : | 7...............'7.......5... |
congaOpen    : | 6...5...........'6...5....... |
congaSlap    : | ........5...5...'........6.5. |
shaker       : | 3.3.3.3.3.3.3.3.'3.3.3.3.3.4. |
```
Varies grooveA in 2 steps: the shaker accents the last 8th of the tag and the high conga slap at the top of the tag grows.

```pattern
style: jazz-fusion-7-4
card: Jazz/Percussion/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: fill1Bar
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
cowbell      : | 7...............'7.......6... | . |
congaOpen    : | 6...5...........'655......... | 9 |
congaSlap    : | ........5...5...'....6.6.7.7. | . |
shaker       : | 3.3.3.3.3.3.3.3.'3.3.3.3.3.3. | . |
```
One-bar fill: the 4+3 figure holds, then the congas fill the last three beats; the landing is a single accent on the low conga.


## 14. jazz-fusion-11-4

```pattern
style: jazz-fusion-11-4
card: Jazz/Percussion/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: grooveA
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
congaOpen    : | 6...........'6...........'6...........'6....... |
congaSlap    : | ......5.....'......5.....'......5.....'....5.6. |
cowbell      : | 7...........'6...........'7...........'7....... |
shaker       : | 3.3.3.3.3.3.'3.3.3.3.3.3.'3.3.3.3.3.3.'3.3.3.3. |
guiro        : | ............'............'............'.4.4.5.5 |
```
Main jazz-fusion-11-4 percussion bed: low conga and cowbell on the three 3-beat group starts, high conga slaps inside the groups and on the tag, 8th shaker across the bar and a guiro scrape through the tag.

```pattern
style: jazz-fusion-11-4
card: Jazz/Percussion/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: grooveB
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
congaOpen    : | 6...........'6...........'6...........'6....... |
congaSlap    : | ......5.....'......5.....'......6.....'....5.6. |
cowbell      : | 7...........'6...........'8...........'7....... |
shaker       : | 3.3.3.3.3.3.'3.3.3.3.3.3.'3.3.3.3.3.3.'3.3.3.3. |
guiro        : | ............'............'............'.4.4.5.6 |
```
Varies grooveA in 3 steps: the cowbell accents the third group start and the high conga slap inside the third group grows.

```pattern
style: jazz-fusion-11-4
card: Jazz/Percussion/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: fill1Bar
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
congaOpen    : | 6...........'6...........'6...........'6.6.7... | 9 |
congaSlap    : | ......5.....'......5.....'......5.....'.5.6.788 | . |
cowbell      : | 7...........'6...........'7...........'7....... | . |
shaker       : | 3.3.3.3.3.3.'3.3.3.3.3.3.'3.3.3.3.3.3.'3.3.3.3. | . |
guiro        : | ............'............'............'.5.5.6.7 | . |
```
One-bar fill: the three groups hold, then congas and guiro fill the two-beat tag; the landing is a single accent on the low conga.

### swing: 8-bar test charts

```pattern
style: swing
card: Jazz/Percussion/swing
genre: Jazz
subgenre: swing
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
progression: | Cm7 | Cm7 | Fm7 | Fm7 | Cm7 | Cm7 | Ab7 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
shaker       : | ....3.'....3.'....3.'....3. | ....3.'....3.'....3.'....3. | ....3.'....3.'....3.'....3. | ....3.'....3.'....3.'....3. | ....3.'....3.'....3.'....3. | ....3.'....3.'....3.'....3. | 2...3.'....3.'....3.'....3. | ....4.'....4.'....4.'444.4. |
cabasa       : | 4.....'4.....'4.....'4..... | 4.....'4.....'4.....'4..... | 4.....'4...3.'4.....'4..... | 4.....'4.....'4.....'4..... | 4.....'4.....'4.....'4..... | 4.....'4.....'4.....'4..... | 4.....'4.....'4.....'4..... | 4.....'4.....'4.....'4..... |
cowbell      : | ......'4.....'......'5..... | ......'4.....'......'5..... | ......'4.....'......'5..... | ......'4.....'......'5..... | ......'4.....'......'5..... | ......'4.....'......'5..... | ......'4.....'4.....'5..... | ......'5.....'......'7..... |
congaOpen    : | 4.....'......'4.....'...... | 4.....'......'4.....'...... | 4.....'......'4.....'...... | 4.....'......'4.....'...4.. | 4.....'......'4.....'...... | 4.....'......'4.....'...... | 4.....'......'4.....'...... | 5.....'......'5....5'677... |
congaSlap    : | ......'....4.'......'....4. | ......'....4.'......'....4. | ......'....4.'....4.'....4. | ......'....4.'......'....5. | ......'....4.'......'....4. | ......'....4.'......'....4. | ......'....4.'......'....4. | ......'....5.'......'...78. |
```
Verse8 over | Cm7 | Cm7 | Fm7 | Fm7 | Cm7 | Cm7 | Ab7 | G7 |. Bars 1, 2, 5 and 6 are the light offbeat bed. Bar 3 adds a conga slap on the swung 'and' of 3 and ghosts the cabasa on the swung 'and' of 2 (2 steps). Bar 4 keeps beats 1 to 3 and puts a conga open and a harder slap on the last two triplets of beat 4 (2 steps). Bar 7 adds a cowbell on beat 3 and a soft shaker on beat 1 (2 steps). Bar 8 rolls shaker, cowbell and both congas through beats 3 and 4 into the chorus (12 steps).

```pattern
style: swing
card: Jazz/Percussion/swing
genre: Jazz
subgenre: swing
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
progression: | Fm7 | Fm7 | Bb7 | Bb7 | Ebmaj7 | Ebmaj7 | Dm7b5 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
shaker       : | ....5.'....5.'....5.'....5. | ....5.'....5.'....5.'....5. | ....6.'....5.'....5.'....5. | ....5.'....5.'....5.'....5. | ....5.'....5.'....5.'....5. | ....5.'....5.'....5.'....5. | ....5.'....5.'....5.'....5. | ....6.'....6.'....6.'555.5. |
cabasa       : | 5...4.'5...4.'5...4.'5...4. | 5...4.'5...4.'5...4.'5...4. | 5...4.'5...4.'5...4.'5...4. | 5...4.'5...4.'5...4.'5...4. | 5...4.'5...4.'5...4.'5...4. | 5...4.'5...4.'5...4.'5...4. | 5...4.'5...5.'5...4.'5...4. | 6...4.'6...4.'6...4.'6...5. |
cowbell      : | ......'6.....'......'7..... | ......'6.....'......'7..... | ......'6.....'......'7..... | ......'6.....'......'7..... | ......'6.....'......'7..... | ......'6.....'......'7..... | ......'6.....'5.....'7..... | ......'7.....'......'8..... |
congaOpen    : | 6.....'......'6.....'...... | 6.....'......'6.....'...... | 6.....'......'6.....'...... | 6.....'......'6.....'...5.. | 6.....'......'6.....'...... | 6.....'......'6.....'...... | 6.....'......'6.....'...... | 7.....'......'7....6'788... |
congaSlap    : | ......'....6.'......'....7. | ......'....6.'......'....7. | ......'....6.'....6.'....7. | ......'....6.'......'....8. | ......'....6.'......'....7. | ......'....6.'......'....7. | ......'....6.'......'....7. | ......'....7.'......'...89. |
```
Chorus8 over | Fm7 | Fm7 | Bb7 | Bb7 | Ebmaj7 | Ebmaj7 | Dm7b5 | G7 |. The bed is fuller and louder: the shaker and cabasa move to 5 and the congas to 6 and 7, so the section lifts about 1.4 times the verse in total velocity. Bars 1, 2, 5 and 6 are identical. Bar 3 adds a conga slap on the swung 'and' of 3 and lifts the shaker on beat 2 (2 steps). Bar 4 puts a conga open and a harder slap on the last two triplets of beat 4 (2 steps). Bar 7 lifts the cabasa on the swung 'and' of 2 and adds a cowbell on beat 3 (2 steps). Bar 8 rolls shaker, cabasa, cowbell and both congas through beats 3 and 4 (12 steps).
