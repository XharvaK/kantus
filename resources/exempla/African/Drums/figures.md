# African / Drums: Pattern Figures

Structure-only idiomatic drum figures for all nine African styles. Real timing and velocity feel come from recorded performances (see `_datasets/`); no open real-player dataset covers African drum kit, so these blocks carry structure only. The two 6/8 styles use a 12-step grid with a 6+6 grouping.

## 1. afrobeat (Kantus id: `afrobeat`)

```pattern
style: afrobeat
card: African/Drums/afrobeat
genre: African
subgenre: afrobeat
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
kick       : | 8... ' ..6. ' ..7. ' .... |
snare      : | .... ' 7... ' .... ' 7... |
snareGhost : | ..2. ' .... ' .... ' ..2. |
hatClosed  : | 6.4. ' 6.4. ' 6.4. ' 6.4. |
```
The kit plays around the bell rather than on it: kick on the One and the 'and' of 2, light snare on 2 and 4, two ghosted pickups, and a flowing 8th-note hi-hat that leaves the 16th-note shekere and congas their own layer.

```pattern
style: afrobeat
card: African/Drums/afrobeat
genre: African
subgenre: afrobeat
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
kick       : | 8... ' ..6. ' ..7. ' ..6. |
snare      : | .... ' 7... ' .... ' 7... |
snareGhost : | ..2. ' .... ' .... ' ..2. |
hatClosed  : | 6.4. ' 6.4. ' 6.4. ' 6.4. |
hatOpen    : | .... ' .... ' .... ' ...5 |
```
Varies grooveA in 2 steps: adds a soft kick on the 'and' of 4 and lifts the last hi-hat into an open hat, the small push Tony Allen used to turn the phrase back toward the One.

```pattern
style: afrobeat
card: African/Drums/afrobeat
genre: African
subgenre: afrobeat
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
kick      : | 8... ' ..6. ' .... ' .... | 9 |
snare     : | .... ' 7... ' ..6. ' 7... | . |
tomHigh   : | .... ' .... ' .... ' .6.. | . |
tomMid    : | .... ' .... ' .... ' ..7. | . |
tomLow    : | .... ' .... ' .... ' ...8 | . |
hatClosed : | 6.4. ' 6.4. ' .... ' .... | . |
crash     : | .... ' .... ' .... ' .... | 9 |
```
Holds the groove through beat 2, drops the hi-hat, plays a single snare on the 'and' of 3 and a four-note snare-to-floor-tom descent across beat 4, landing on kick and crash.

```pattern
style: afrobeat
card: African/Drums/afrobeat
genre: African
subgenre: afrobeat
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-114
progression: | Cm | Cm | Fm | Fm | Cm | Cm | Ab | Bb |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick       : | 8... ' ..6. ' ..7. ' .... | 8... ' ..6. ' ..7. ' .... | 8... ' ...6 ' ..7. ' .... | 8... ' ..6. ' ..7. ' .... | 8... ' ..6. ' ..7. ' .... | 8... ' ..6. ' ..7. ' .... | 8... ' ..6. ' ..7. ' ..6. | 8... ' ..6. ' .... ' .... |
snare      : | .... ' 7... ' .... ' 7... | .... ' 7... ' .... ' 7... | .... ' 7... ' .... ' 7... | .... ' 7... ' .... ' 7..6 | .... ' 7... ' .... ' 7... | .... ' 7... ' .... ' 7... | .... ' 7... ' .... ' 7... | .... ' .... ' ..7. ' 8.8. |
snareGhost : | ..2. ' .... ' .... ' ..2. | ..2. ' .... ' .... ' ..2. | ..2. ' .... ' .... ' ..2. | ..2. ' .... ' .... ' ..2. | ..2. ' .... ' .... ' ..2. | ..2. ' .... ' .... ' ..2. | ..2. ' .... ' .... ' ..2. | ..2. ' .... ' .... ' ..2. |
hatClosed  : | 6.4. ' 6.4. ' 6.4. ' 6.4. | 6.4. ' 6.4. ' 6.4. ' 6.4. | 6.4. ' 6.4. ' 6.4. ' 6.4. | 6.4. ' 6.4. ' 6.4. ' 6... | 6.4. ' 6.4. ' 6.4. ' 6.4. | 6.4. ' 6.4. ' 6.4. ' 6.4. | 6.4. ' 6.4. ' 6.4. ' 6.4. | 6.4. ' 6.4. ' .... ' .... |
hatOpen    : | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' ...5 | .... ' .... ' .... ' .... |
tomHigh    : | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .6.. |
tomMid     : | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' ...7 |
```
Bars 1, 2, 5 and 6 hold the anchor; bar 3 pushes the second kick from the 'and' to the 'a' of 2 (2 steps); bar 4 closes the hi-hat early and adds a 16th snare on the 'a' of 4 (2 steps, both in the last beat); bar 7 adds a kick on the 'and' of 4 and opens the hat (2 steps); bar 8 keeps the hats through beat 2, then plays a five-stroke snare and tom fill from the '&' of 3 into the chorus.

```pattern
style: afrobeat
card: African/Drums/afrobeat
genre: African
subgenre: afrobeat
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-114
progression: | Fm | Fm | Cm | Cm | Ab | Bb | Cm | Cm |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash      : | 9... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... |
kick       : | 9... ' ..7. ' 9... ' ..7. | 9... ' ..7. ' 9... ' ..7. | 9... ' ..7. ' 9... ' ...6 | 9... ' ..7. ' 9... ' ..7. | 9... ' ..7. ' 9... ' ..7. | 9... ' ..7. ' 9... ' ..7. | 9... ' ..7. ' 9... ' ..7. | 9... ' ..7. ' .... ' .... |
snare      : | .... ' 8... ' .... ' 8... | .... ' 8... ' .... ' 8... | .... ' 8... ' .... ' 8... | .... ' 8... ' .... ' 8..7 | .... ' 8... ' .... ' 8... | .... ' 8... ' .... ' 8... | .... ' 8... ' .... ' 8... | .... ' 8... ' ..8. ' 9.9. |
snareGhost : | ..3. ' .... ' .... ' ..3. | ..3. ' .... ' .... ' ..3. | ..3. ' .... ' .... ' ..3. | ..3. ' .... ' .... ' ..3. | ..3. ' .... ' .... ' ..3. | ..3. ' .... ' .... ' ..3. | ..3. ' .... ' ..2. ' ..3. | ..3. ' .... ' .... ' ..3. |
hatClosed  : | 6.5. ' 6.5. ' 6.5. ' 6.5. | 6.5. ' 6.5. ' 6.5. ' 6.5. | 6.5. ' 6.5. ' 6.5. ' 6.5. | 6.5. ' 6.5. ' 6.5. ' 6... | 6.5. ' 6.5. ' 6.5. ' 6.5. | 6.5. ' 6.5. ' 6.5. ' 6.5. | 6.5. ' 6.5. ' 6.5. ' 6.5. | 6.5. ' 6.5. ' .... ' .... |
hatOpen    : | .... ' .... ' .... ' ...7 | .... ' .... ' .... ' ...7 | .... ' .... ' .... ' ...7 | .... ' .... ' .... ' ...7 | .... ' .... ' .... ' ...7 | .... ' .... ' .... ' ...7 | .... ' .... ' .... ' ...7 | .... ' .... ' .... ' ...7 |
tomHigh    : | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .7.. |
tomMid     : | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' .... | .... ' .... ' .... ' ...8 |
```
Chorus lifts over verse8 with a bar-1 crash, a kick on beat 3 in every bar, louder snare and hats, and an open hat on the 'a' of 4; bar 3 moves the last kick from the 'and' to the 'a' of 4 (2 steps), bar 4 adds a snare on the 'a' of 4 and closes the hat early (2 steps), bar 7 adds a ghost on the 'a' of 3 (1 step), and bar 8 cuts the hats for a snare and tom fill.

## 2. afrobeats

```pattern
style: afrobeats
card: African/Drums/afrobeats
genre: African
subgenre: afrobeats
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
kick       : | 9... ' ...6 ' 9... ' ..6. |
clap       : | .... ' .... ' 8... ' .... |
snareGhost : | ..2. ' .... ' .... ' .... |
shaker     : | 5333 ' 4333 ' 5333 ' 4333 |
```
The modern Lagos pulse: a four-note kick cell (the One, the 'a' of 2, beat 3 and the 'a' of 4) with the third note landing on beat 3 under a single clap, a ghosted pickup on the '&' of 1, and a continuous 16th shaker. The snare is not on 2 and 4; the clap on 3 is the anchor.

```pattern
style: afrobeats
card: African/Drums/afrobeats
genre: African
subgenre: afrobeats
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
kick       : | 9... ' ..6. ' 9..6 ' ..6. |
clap       : | .... ' .... ' 8... ' .... |
snareGhost : | ..2. ' .... ' .... ' .... |
shaker     : | 5333 ' 4333 ' 5333 ' 4333 |
```
Varies grooveA in 3 steps: pulls the second kick a 16th early and adds a fourth kick on the 'a' of 3, the small displacement that keeps the cell from sounding looped.

```pattern
style: afrobeats
card: African/Drums/afrobeats
genre: African
subgenre: afrobeats
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
kick   : | 9... ' ...6 ' .... ' .... | 9 |
clap   : | .... ' .... ' 8... ' .... | . |
snare  : | .... ' .... ' ..7. ' 8.6. | . |
shaker : | 5333 ' 4333 ' 5333 ' .... | . |
crash  : | .... ' .... ' .... ' .... | 9 |
```
Keeps the cell through beat 2, adds one snare on the '&' of 3, then plays a two-stroke snare pickup across beat 4 with the shaker stopped, landing on kick and crash.

## 3. highlife

```pattern
style: highlife
card: African/Drums/highlife
genre: African
subgenre: highlife
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
kick      : | 8... ' .... ' 8... ' ..6. |
snare     : | .... ' 6... ' .... ' 6... |
hatClosed : | 5.4. ' 5.4. ' 5.4. ' 5.4. |
hatOpen   : | .... ' ...5 ' .... ' ...4 |
```
Dance-band highlife on a straight grid: kick on 1 and 3, a soft snare on 2 and 4, 8th-note hats, and an open hat at the end of each half bar to keep the 12/8 lilt audible without swinging the 16ths.

```pattern
style: highlife
card: African/Drums/highlife
genre: African
subgenre: highlife
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
kick       : | 8... ' .... ' 8.6. ' ..6. |
snare      : | .... ' 6... ' .... ' 6... |
snareGhost : | ..2. ' .... ' .... ' .... |
hatClosed  : | 5.4. ' 5.4. ' 5.4. ' 5.4. |
hatOpen    : | .... ' ...5 ' .... ' ...4 |
```
Varies grooveA in 2 steps: a ghosted snare on the 'and' of 1 and an extra kick on the 'and' of 3, the small lift a highlife drummer adds under the guitar mainline.

```pattern
style: highlife
card: African/Drums/highlife
genre: African
subgenre: highlife
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
kick      : | 8... ' .... ' 8... ' .... | 9 |
snare     : | .... ' 6... ' ..6. ' 6... | . |
tomHigh   : | .... ' .... ' .... ' .6.. | . |
tomLow    : | .... ' .... ' .... ' ...6 | . |
hatClosed : | 5.4. ' 5.4. ' .... ' .... | . |
crash     : | .... ' .... ' .... ' .... | 9 |
```
Keeps the boom-chick through beat 2, adds a snare on the 'and' of 3, then alternates snare, high tom, snare and floor tom across beat 4 into a crash landing.

## 4. juju

```pattern
style: juju
card: African/Drums/juju
genre: African
subgenre: juju
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
kick     : | 8... ' .... ' 6... ' .... |
snareRim : | .... ' 5... ' .... ' 5... |
shaker   : | 3232 ' 3232 ' 3232 ' 3232 |
```
The kit stays deliberately light so the dundun talking drum owns the lead: a soft kick on 1 and the 'e' of 3, rim clicks on 2 and 4, and a 16th shekere. Nothing competes with the drum language in the midrange.

```pattern
style: juju
card: African/Drums/juju
genre: African
subgenre: juju
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
kick     : | 8... ' .... ' 66.. ' .... |
snareRim : | .... ' 5... ' .... ' 5.5. |
shaker   : | 3232 ' 3232 ' 3232 ' 3232 |
```
Varies grooveA in 2 steps: doubles the beat-3 kick with the talking drum's low stroke and adds a rim click on the 'and' of 4.

```pattern
style: juju
card: African/Drums/juju
genre: African
subgenre: juju
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
kick     : | 8... ' .... ' 6... ' .... | 9 |
snareRim : | .... ' 5... ' ..5. ' 5... | . |
tomMid   : | .... ' .... ' .... ' .4.. | . |
tomLow   : | .... ' .... ' .... ' ...5 | . |
shaker   : | 3232 ' 3232 ' 3232 ' .... | . |
```
Keeps the light pocket through beat 2, answers with a rim click on the 'and' of 3, then a rim and tom pickup across beat 4. The landing is a kick only; a crash would be too heavy for juju.

## 5. soukous

```pattern
style: soukous
card: African/Drums/soukous
genre: African
subgenre: soukous
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-138
kick      : | 9... ' ..7. ' 9... ' ..7. |
snare     : | .... ' 8... ' .... ' 8... |
hatClosed : | 5353 ' 5353 ' 5353 ' 535. |
hatOpen   : | .... ' .... ' .... ' ...6 |
```
The sebene drive: kick on 1 and 3 with a push on the 'and' of 2 and 4, a hard snare on 2 and 4, continuous 16th hats and an open hat on the 'a' of 4 to keep the guitar ostinato airborne.

```pattern
style: soukous
card: African/Drums/soukous
genre: African
subgenre: soukous
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-138
kick      : | 9... ' ..7. ' 9.6. ' ..7. |
snare     : | .... ' 8... ' .... ' 8.6. |
hatClosed : | 5353 ' 5353 ' 5353 ' 535. |
hatOpen   : | .... ' .... ' .... ' ...6 |
```
Varies grooveA in 2 steps: an extra kick on the '&' of 3 and a snare pickup on the '&' of 4, the two moves a soukous drummer uses to push into the next guitar phrase.

```pattern
style: soukous
card: African/Drums/soukous
genre: African
subgenre: soukous
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-138
kick      : | 9... ' ..7. ' .... ' .... | 9 |
snare     : | .... ' 8... ' ..7. ' 8... | . |
tomHigh   : | .... ' .... ' .... ' .7.. | . |
tomMid    : | .... ' .... ' .... ' ..7. | . |
tomLow    : | .... ' .... ' .... ' ...8 | . |
hatClosed : | 5353 ' 5353 ' .... ' .... | . |
crash     : | .... ' .... ' .... ' .... | 9 |
```
Holds the sebene through beat 2, plays one snare on the 'and' of 3, then a three-tom run down beat 4 into a kick and crash landing.

## 6. mbalax

```pattern
style: mbalax
card: African/Drums/mbalax
genre: African
subgenre: mbalax
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
kick      : | 8... ' 8... ' 8... ' ..6. |
snare     : | .... ' 7... ' .... ' 7... |
hatClosed : | 5.4. ' 5.4. ' 5.4. ' 5.4. |
tomMid    : | .... ' .... ' ..5. ' .... |
```
The kit holds a plain, almost rock-steady pulse, kick on 1, 2, 3 and the '&' of 4, snare on 2 and 4, and one mid-tom answer on the '&' of 3 that mirrors the sabar's open stroke. The sabar and tama carry the rhythm; the kit must not fill their space.

```pattern
style: mbalax
card: African/Drums/mbalax
genre: African
subgenre: mbalax
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
kick      : | 8... ' 8... ' 8... ' ...6 |
snare     : | .... ' 7... ' .... ' 7... |
hatClosed : | 5.4. ' 5.4. ' 5.4. ' 5.4. |
tomMid    : | .... ' .... ' ..5. ' .... |
```
Varies grooveA in 2 steps: the fourth kick moves from the 'and' to the 'a' of 4, so the bar turns later and leaves the tama a beat of air before the next sabar phrase.

```pattern
style: mbalax
card: African/Drums/mbalax
genre: African
subgenre: mbalax
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
kick      : | 8... ' 8... ' 8... ' .... | 9 |
snare     : | .... ' 7... ' ..7. ' 7... | . |
tomHigh   : | .... ' .... ' .... ' .6.. | . |
tomMid    : | .... ' .... ' .... ' ..7. | . |
tomLow    : | .... ' .... ' .... ' ...7 | . |
hatClosed : | 5.4. ' 5.4. ' .... ' .... | . |
crash     : | .... ' .... ' .... ' .... | 9 |
```
Keeps the pulse through beat 2, adds a snare on the 'and' of 3, then a tom run across beat 4 that answers the sabar rather than copying it, landing on kick and crash.

## 7. amapiano

```pattern
style: amapiano
card: African/Drums/amapiano
genre: African
subgenre: amapiano
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
kick   : | 9... ' .... ' 9... ' .... |
rim    : | .... ' 7... ' .... ' 7... |
shaker : | 4333 ' 3333 ' 4333 ' 3333 |
```
Sparse and deep: a heavy kick on 1 and 3, rimshot on 2 and 4, and a 16th shaker that carries the top. The log drum and the chord stabs sit in the gaps, so the kit leaves most of the bar empty on purpose.

```pattern
style: amapiano
card: African/Drums/amapiano
genre: African
subgenre: amapiano
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
kick   : | 9... ' .... ' 9... ' ..6. |
rim    : | .... ' 7... ' ..6. ' 7... |
shaker : | 4333 ' 3333 ' 4333 ' 3333 |
```
Varies grooveA in 2 steps: a late kick on the '&' of 4 and a rim answer on the '&' of 3, the two small marks that stop the loop from sounding static.

```pattern
style: amapiano
card: African/Drums/amapiano
genre: African
subgenre: amapiano
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
kick   : | 9... ' .... ' 9... ' .... | 9 |
rim    : | .... ' 7... ' ..7. ' 7... | . |
tomMid : | .... ' .... ' .... ' .6.. | . |
shaker : | 4333 ' 3333 ' .... ' .... | . |
crash  : | .... ' .... ' .... ' .... | 9 |
```
Holds the sparse pocket through beat 2, adds a rim on the 'and' of 3, then a rim and tom pickup in beat 4 with the shaker dropped, landing on kick and crash.

## 8. ethio-jazz

```pattern
style: ethio-jazz
card: African/Drums/ethio-jazz
genre: African
subgenre: ethio-jazz
part: grooveA
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-112
kick     : | 8..... ' 7..... |
snare    : | ...5.. ' ...5.. |
ride     : | 6.4.5. ' 6.4.5. |
hatPedal : | ..4... ' ..4... |
```
A jazz 6/8 on a 12-step grid: kick on both dotted-quarter beats, a light snare on the fourth 16th of each group, the ride marking every 8th, and the hi-hat foot on the third 8th. The lilt comes from the ride and the horn line, not from a triplet shuffle.

```pattern
style: ethio-jazz
card: African/Drums/ethio-jazz
genre: African
subgenre: ethio-jazz
part: grooveB
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-112
kick     : | 8..6.. ' 7..... |
snare    : | ...5.. ' ...5.. |
ride     : | 6.4.5. ' 6.4.4. |
hatPedal : | ..4... ' ..4... |
```
Varies grooveA in 2 steps: adds a kick on the fourth 16th under the snare and softens the last ride stroke of the bar, the small rub that keeps a long modal vamp alive.

```pattern
style: ethio-jazz
card: African/Drums/ethio-jazz
genre: African
subgenre: ethio-jazz
part: fill1Bar
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-112
kick    : | 8..... ' ...... | 9 |
snare   : | ...5.. ' .....5 | . |
tomHigh : | ...... ' ..6... | . |
tomMid  : | ...... ' ...6.. | . |
tomLow  : | ...... ' ....7. | . |
ride    : | 6.4.5. ' 6..... | . |
crash   : | ...... ' ...... | 9 |
```
Keeps the first half bar, then answers with a snare on the last 16th and a high-to-low tom run across the second group, landing on kick and crash. The fill stays inside the second group so the 6+6 grouping is never blurred.

## 9. gnawa

```pattern
style: gnawa
card: African/Drums/gnawa
genre: African
subgenre: gnawa
part: grooveA
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 92-128
kick      : | 8..... ' 8..... |
snare     : | ..6.6. ' ..6.6. |
hatClosed : | .4.4.4 ' .4.4.4 |
```
The kit translates the qraqeb and guembri: kick as the low dum on both dotted-quarter beats, snare as the tek pairs on the 3rd and 5th 16th of each group, and closed hats on the even 16ths standing in for the iron castanets.

```pattern
style: gnawa
card: African/Drums/gnawa
genre: African
subgenre: gnawa
part: grooveB
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 92-128
kick      : | 8..... ' 8.8... |
snare     : | ..6.6. ' ..6.6. |
hatClosed : | .4.4.4 ' .4.4.4 |
```
Varies grooveA in 1 step: a second low dum on the third 16th of the second group, the syncopated guembri stroke that starts the next cycle early.

```pattern
style: gnawa
card: African/Drums/gnawa
genre: African
subgenre: gnawa
part: fill1Bar
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 92-128
kick      : | 8..... ' ...... | 9 |
snare     : | ..6.6. ' .6.6.6 | . |
tomMid    : | ...... ' ....7. | . |
hatClosed : | .4.4.4 ' .4.... | . |
crash     : | ...... ' ...... | 9 |
```
Holds the qraqeb pattern through the first group, then thickens the tek strokes across the second group and adds one mid-tom accent before the kick and crash landing.
