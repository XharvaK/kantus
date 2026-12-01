# Soul-RnB / Drums: Pattern Figures

Structure-only idiomatic drum figures for all eight Soul-RnB styles. Real timing and velocity curves are measured separately from real-player recordings (see `_datasets/`). The new-jack-swing card is written on a 16th-triplet grid (24 steps, grouping 6+6+6+6); every other card is 4/4 on 16ths.

## 1. motown (Kantus id: `motown`)

```pattern
style: motown
card: Soul-RnB/Drums/motown
genre: Soul-RnB
subgenre: motown
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
kick       : | 9...'8...'9...'8... |
snare      : | ....'7...'....'7... |
hatClosed  : | 5.4.'5.4.'5.4.'5.4. |
tambourine : | ..5.'..5.'..5.'..5. |
```
Four-on-the-floor kick with a crisp 2 and 4 backbeat, 8th hats and an offbeat tambourine; the bar breathes like a hit record, not a rock groove.

```pattern
style: motown
card: Soul-RnB/Drums/motown
genre: Soul-RnB
subgenre: motown
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
kick       : | 9...'8...'9...'8..6 |
snare      : | ....'7...'....'7... |
hatClosed  : | 5.4.'5.4.'5.4.'5.4. |
tambourine : | ..5.'..5.'..6.'..5. |
```
Varies grooveA in 2 steps: a soft kick pickup on the 'a' of 4 and a tambourine accent on the 'and' of 3.

```pattern
style: motown
card: Soul-RnB/Drums/motown
genre: Soul-RnB
subgenre: motown
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
kick       : | 9...'8...'9...'.... | 9 |
snare      : | ....'7...'....'7.78 | . |
hatClosed  : | 5.4.'5.4.'5.4.'.... | . |
tomHigh    : | ....'....'....'..6. | . |
tambourine : | ..5.'..5.'..5.'.... | . |
crash      : | ....'....'....'.... | 9 |
```
Holds the four-on-the-floor through beat 3, plays a one-beat snare-and-tom pickup in beat 4, and lands on kick plus crash.

```pattern
style: motown
card: Soul-RnB/Drums/motown
genre: Soul-RnB
subgenre: motown
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Cm7 | F7 | Bbmaj7 | Ebmaj7 | Cm7 | F7 | Gm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick       : | 9...'8...'9...'8... | 9...'8...'9...'8... | 9...'8...'9...'8..6 | 9...'8...'9...'.... | 9...'8...'9...'8... | 9...'8...'9...'8... | 9...'8..6'9...'8... | 9...'8...'9...'.... |
snare      : | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7.78 | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'7.7.'8.78 |
hatClosed  : | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'.... | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'....'.... |
tomHigh    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..6.'.... |
tomLow     : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'...7'.... |
tambourine : | ..5.'..5.'..5.'..5. | ..5.'..5.'..5.'..5. | ..5.'..5.'..6.'..5. | ..5.'..5.'..5.'.... | ..5.'..5.'..5.'..5. | ..5.'..5.'..5.'..5. | ..5.'..5.'..5.'..6. | ..5.'..5.'....'.... |
```
Bars 1, 2, 5 and 6 hold the four-on-the-floor anchor; bar 3 adds a tambourine accent and a kick pickup; bar 4 drops the last-beat hats for a snare pickup; bar 7 adds a kick on the 'a' of 2 and a tambourine accent on the '&' of 4; bar 8 opens into a two-beat snare-and-tom fill.

```pattern
style: motown
card: Soul-RnB/Drums/motown
genre: Soul-RnB
subgenre: motown
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Bbmaj7 | Gm7 | Cm7 | F7 | Ebmaj7 | Bb/D | Cm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick       : | 9...'8...'9...'8... | 9...'8...'9...'8... | 9...'8...'9...'8..6 | 9...'8...'9...'.... | 9...'8...'9...'8... | 9...'8...'9...'8... | 9...'8..6'9...'8... | 9...'8...'9...'.... |
snare      : | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9.98 | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'9.9.'9.98 |
hatClosed  : | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'.... | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'.56. | ..6.'..6.'....'.... |
tomHigh    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..6.'.... |
tomLow     : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'...6'.... |
tambourine : | 6555'6555'6555'6555 | 6555'6555'6555'6555 | 6555'6555'6565'6555 | 6555'6555'6555'.... | 6555'6555'6555'6555 | 6555'6555'6555'6555 | 6555'6555'6555'6555 | 6555'6555'....'.... |
crash      : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
```
Chorus lifts over verse with tambourine on every 16th, harder snare and kick, a bar-1 crash and hats only on the offbeats; bar 3 accents the tambourine and adds a kick pickup, bar 4 keeps a one-beat snare turnaround, bar 7 adds a kick on the 'a' of 2 and a 16th hat on the 'e' of 4, and bar 8 fills across beats 3 and 4.

## 2. stax-southern-soul (Kantus id: `soul`)

```pattern
style: soul
card: Soul-RnB/Drums/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
kick       : | 9...'..7.'9..5'.... |
snare      : | ....'9...'....'9... |
snareGhost : | ...2'....'..2.'.... |
hatClosed  : | 6.5.'6.5.'6.5.'6.5. |
```
Dry Memphis backbeat: kick on 1, the 'and' of 2, 3 and the 'a' of 3, hard snare on 2 and 4, soft ghosts, short 8th hats and no tambourine.

```pattern
style: soul
card: Soul-RnB/Drums/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
kick       : | 9...'..7.'9..5'...6 |
snare      : | ....'9...'....'9... |
snareGhost : | ...2'....'..2.'.2.. |
hatClosed  : | 6.5.'6.5.'6.5.'6.5. |
```
Varies grooveA in 2 steps: a kick pickup on the 'a' of 4 and a ghost note on the 'e' of 4.

```pattern
style: soul
card: Soul-RnB/Drums/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
kick       : | 9...'..7.'9...'.... | 9 |
snare      : | ....'9...'....'9.99 | . |
snareGhost : | ...2'....'....'.... | . |
hatClosed  : | 6.5.'6.5.'6.5.'.... | . |
tomMid     : | ....'....'....'.6.. | . |
crash      : | ....'....'....'.... | 9 |
```
Keeps the dry pocket through beat 3, then a one-beat snare-and-tom figure in beat 4 with the hats stopped, landing on kick and crash.

```pattern
style: soul
card: Soul-RnB/Drums/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
progression: | Cm7 | F7 | Bbmaj7 | Ebmaj7 | Cm7 | F7 | Gm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick       : | 9...'..7.'9..5'.... | 9...'..7.'9..5'.... | 9...'..76'9..5'.... | 9...'..7.'9..5'.... | 9...'..7.'9..5'.... | 9...'..7.'9..5'.... | 9...'..7.'9..6'.... | 9...'..7.'9...'.... |
snare      : | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9.99 | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'9.9.'9.99 |
snareGhost : | ...2'....'..2.'.... | ...2'....'..2.'.... | ...2'....'..2.'.... | ...2'....'..2.'.... | ...2'....'..2.'.... | ...2'....'..2.'.... | ...2'....'..2.'..2. | ...2'....'....'.... |
hatClosed  : | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.57'6.5.'6.5. | 6.5.'6.5.'6.5.'.... | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'6.5.'6.5. | 6.5.'6.5.'....'.... |
tomHigh    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..6.'.... |
tomMid     : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.6.. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'...6'.... |
```
Bars 1, 2, 5 and 6 keep the dry anchor; bar 3 adds a kick and a hat accent on the 'a' of 2; bar 4 plays a one-beat snare-and-tom figure; bar 7 adds a ghost on the '&' of 4 and a harder kick on the 'a' of 3; bar 8 fills across beats 3 and 4 with snare and toms.

```pattern
style: soul
card: Soul-RnB/Drums/stax-southern-soul
genre: Soul-RnB
subgenre: stax-southern-soul
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 78-104
progression: | Bbmaj7 | Gm7 | Cm7 | F7 | Ebmaj7 | Bb/D | Cm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick       : | 9...'..7.'9..5'.... | 9...'..7.'9..5'.... | 9...'..7.'9..5'...6 | 9...'..7.'9..5'.... | 9...'..7.'9..5'.... | 9...'..7.'9..5'.... | 9...'..76'9..5'.... | 9...'..7.'9...'.... |
snare      : | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9.99 | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'9.9.'9.99 |
hatClosed  : | 7675'7675'7675'76.5 | 7675'7675'7675'76.5 | 7675'7675'7875'76.5 | 7675'7675'7675'.... | 7675'7675'7675'76.5 | 7675'7675'7675'76.5 | 7675'7875'7675'76.5 | 7675'7675'....'.... |
hatOpen    : | ....'....'....'..7. | ....'....'....'..7. | ....'....'....'..7. | ....'....'....'.... | ....'....'....'..7. | ....'....'....'..7. | ....'....'....'..7. | ....'....'....'.... |
tomHigh    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..6.'.... |
tomMid     : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'...6'.... |
crash      : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
```
Chorus lifts over verse with continuous 16th hats, a harder snare and a bar-1 crash while staying dry and unghosted; bar 3 accents the hat on the 'e' of 3 and adds a kick pickup, bar 4 keeps a one-beat snare turnaround, bar 7 adds a kick on the 'a' of 2 and a hat accent on the 'e' of 2, and bar 8 fills with snare and toms.

## 3. philly-soul

```pattern
style: philly-soul
card: Soul-RnB/Drums/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-118
kick       : | 9...'.6..'9...'.6.. |
snare      : | ....'8...'....'8... |
hatClosed  : | 6545'6545'6545'6545 |
tambourine : | ..5.'..5.'..5.'..5. |
```
Lush Philly roll: kick on 1, the 'and' of 2, 3 and the 'and' of 4, fat snare on 2 and 4, continuous 16th hats and an offbeat tambourine.

```pattern
style: philly-soul
card: Soul-RnB/Drums/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-118
kick       : | 9...'.6..'9..5'.6.. |
snare      : | ....'8...'....'8... |
hatClosed  : | 6545'6545'6545'6545 |
tambourine : | ..5.'..6.'..5.'..5. |
```
Varies grooveA in 3 steps: a hat accent on the 'e' of 1, a tambourine accent on the 'and' of 2 and a softer kick on the 'a' of 3.

```pattern
style: philly-soul
card: Soul-RnB/Drums/philly-soul
genre: Soul-RnB
subgenre: philly-soul
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-118
kick       : | 9...'.6..'9...'.... | 9 |
snare      : | ....'8...'....'8.88 | . |
hatClosed  : | 6545'6545'....'.... | . |
tomHigh    : | ....'....'....'..6. | . |
tambourine : | ..5.'..5.'....'.... | . |
crash      : | ....'....'....'.... | 9 |
```
Rolls through beat 3, then a one-beat snare-and-tom figure in beat 4 with the hats and tambourine stopped, landing on kick and crash.

## 4. soul-ballad

```pattern
style: soul-ballad
card: Soul-RnB/Drums/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
kick       : | 9...'....'6...'.... |
snare      : | ....'8...'....'8... |
snareGhost : | ....'...2'....'.... |
hatClosed  : | 4...'4...'4...'4... |
```
Slow and exposed: kick on 1 and 3, soft snare on 2 and 4, quarter-note hats and a single ghost before beat 4, with no 16th-note chatter.

```pattern
style: soul-ballad
card: Soul-RnB/Drums/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
kick       : | 9...'....'6...'...4 |
snare      : | ....'8...'....'8... |
snareGhost : | ....'...2'....'.... |
hatClosed  : | 4...'4...'4...'45.. |
```
Varies grooveA in 2 steps: a soft kick pickup on the 'a' of 4 and a slightly stronger hat on the 'e' of 4.

```pattern
style: soul-ballad
card: Soul-RnB/Drums/soul-ballad
genre: Soul-RnB
subgenre: soul-ballad
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-74
kick       : | 9...'....'6...'.... | 9 |
snare      : | ....'8...'....'8.6. | . |
snareGhost : | ....'...2'....'.... | . |
hatClosed  : | 4...'4...'4...'.... | . |
tomLow     : | ....'....'....'...7 | . |
crash      : | ....'....'....'.... | 9 |
```
Holds the ballad pocket through beat 3, then a slow one-beat snare-and-floor-tom figure in beat 4, landing on kick and crash.

## 5. new-jack-swing

```pattern
style: new-jack-swing
card: Soul-RnB/Drums/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
kick       : | 9.....'....8.'9...8.'....8. |
snare      : | ......'9.....'......'9..... |
hatClosed  : | 5..5..'5..5..'5..5..'5..5.. |
tambourine : | ..5..5'..5..5'..5..5'..5..5 |
```
Hard swung 16ths on a triplet grid: kick on 1, the '&' of 2, 3, the '&' of 3 and the '&' of 4, snare on 2 and 4, swung 8th hats and tambourine on the swung 16ths.

```pattern
style: new-jack-swing
card: Soul-RnB/Drums/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
kick       : | 9.....'....8.'9...86'....8. |
snare      : | ......'9.....'......'9..... |
hatClosed  : | 5..5..'5.....'5..5..'5..5.. |
hatOpen    : | ......'...7..'......'...... |
tambourine : | ..5..5'..5..5'..5..5'..5..5 |
```
Varies grooveA in 2 steps: a kick on the 'a' of 3 and an open hat replacing the closed hat on the 'and' of 2.

```pattern
style: new-jack-swing
card: Soul-RnB/Drums/new-jack-swing
genre: Soul-RnB
subgenre: new-jack-swing
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 96-108
kick       : | 9.....'....8.'9...8.'...... | 9 |
snare      : | ......'9.....'......'9.9..9 | . |
hatClosed  : | 5..5..'5..5..'5..5..'...... | . |
tomHigh    : | ......'......'......'..6... | . |
tambourine : | ..5..5'..5..5'..5..5'...... | . |
crash      : | ......'......'......'...... | 9 |
```
Keeps the swung loop through beat 3, then a six-step snare burst across the last triplet group with a high tom, landing on kick and crash.

## 6. 90s-rnb

```pattern
style: 90s-rnb
card: Soul-RnB/Drums/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
kick       : | 9...'...5'9...'.5.. |
snare      : | ....'9...'....'9... |
rim        : | ....'...3'....'...3 |
hatClosed  : | 5.3.'..3.'5.3.'..3. |
clap       : | ....'9...'....'9... |
```
Programmed 90s pocket: kick on 1, the 'a' of 2, 3 and the 'e' of 4, snare and clap layered on 2 and 4, 8th hats that skip the backbeat, and rim clicks on the 'a' of 2 and 4.

```pattern
style: 90s-rnb
card: Soul-RnB/Drums/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
kick       : | 9...'...5'9...'.5.5 |
snare      : | ....'9...'....'9... |
rim        : | ....'...3'....'...3 |
hatClosed  : | 5.3.'.43.'5.3.'..3. |
clap       : | ....'9...'....'9... |
```
Varies grooveA in 2 steps: a soft kick pickup on the 'a' of 4 and an extra 16th hat on the 'e' of 2.

```pattern
style: 90s-rnb
card: Soul-RnB/Drums/90s-rnb
genre: Soul-RnB
subgenre: 90s-rnb
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-98
kick       : | 9...'...5'9...'.... | 9 |
snare      : | ....'9...'....'9.99 | . |
rim        : | ....'...3'....'.... | . |
hatClosed  : | 5.3.'..3.'5.3.'.... | . |
clap       : | ....'9...'....'.... | . |
crash      : | ....'....'....'.... | 9 |
```
Holds the loop through beat 3, then a one-beat 16th snare run in beat 4 with the hats stopped, landing on kick and crash.

## 7. neo-soul (Kantus id: `neosoul`)

```pattern
style: neosoul
card: Soul-RnB/Drums/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
kick       : | 9...'.5..'9...'.5.. |
snare      : | ....'8...'....'8... |
snareGhost : | ...3'....'..2.'.... |
hatClosed  : | 5.4.'5.44'5.4.'5.34 |
```
Laid-back human stumble: kick on 1, the 'and' of 2, 3 and the 'and' of 4, soft late snare on 2 and 4, ghosts on the 'a' of 1 and the 'e' of 3, and hats that drag and skip.

```pattern
style: neosoul
card: Soul-RnB/Drums/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
kick       : | 9...'.5..'9..5'.5.. |
snare      : | ....'8...'....'8... |
snareGhost : | ...3'....'..2.'.... |
hatClosed  : | 5.4.'5244'5.4.'5.34 |
```
Varies grooveA in 2 steps: an extra soft kick on the 'a' of 3 and a lighter hat on the 'e' of 2.

```pattern
style: neosoul
card: Soul-RnB/Drums/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
kick       : | 9...'.5..'9...'.... | 9 |
snare      : | ....'8...'....'8.78 | . |
snareGhost : | ...3'....'..2.'.... | . |
hatClosed  : | 5.4.'5.44'5.4.'.... | . |
tomHigh    : | ....'....'....'..6. | . |
crash      : | ....'....'....'.... | 9 |
```
Keeps the stumble through beat 3, then a one-beat rim-and-snare figure with a high tom in beat 4, landing on kick and crash.

```pattern
style: neosoul
card: Soul-RnB/Drums/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
progression: | Cm7 | F7 | Bbmaj7 | Ebmaj7 | Cm7 | F7 | Gm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick       : | 9...'.5..'9...'.5.. | 9...'.5..'9...'.5.. | 9...'.5..'9...'.5.6 | 9...'.5..'9...'.... | 9...'.5..'9...'.5.. | 9...'.5..'9...'.5.. | 9...'.5.4'9...'.5.. | 9...'.5..'9...'.... |
snare      : | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8.78 | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'8.8.'8.78 |
snareGhost : | ...3'....'..2.'.... | ...3'....'..2.'.... | ...3'....'..2.'..2. | ...3'....'..2.'.... | ...3'....'..2.'.... | ...3'....'..2.'.... | ...3'....'..2.'.... | ...3'....'....'.... |
hatClosed  : | 5.4.'5.44'5.4.'5.34 | 5.4.'5.44'5.4.'5.34 | 5.4.'5.42'5.4.'5.34 | 5.4.'5.44'5.4.'.... | 5.4.'5.44'5.4.'5.34 | 5.4.'5.44'5.4.'5.34 | 5.4.'5.34'5.4.'5.34 | 5.4.'5.44'....'.... |
tomHigh    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..6. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..6.'.... |
tomLow     : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'...5'.... |
```
Bars 1, 2, 5 and 6 keep the late, ghosted anchor; bar 3 adds a soft kick, a lighter hat and an extra ghost; bar 4 plays a one-beat snare-and-tom stumble; bar 7 adds a soft kick on the 'a' of 2 and a dragged hat; bar 8 fills loosely across beats 3 and 4.

```pattern
style: neosoul
card: Soul-RnB/Drums/neo-soul
genre: Soul-RnB
subgenre: neo-soul
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-92
progression: | Bbmaj7 | Gm7 | Cm7 | F7 | Ebmaj7 | Bb/D | Cm7 | F7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick       : | 9...'.5..'9...'.5.. | 9...'.5..'9...'.5.. | 9...'.5..'9..6'.5.. | 9...'.5..'9...'.... | 9...'.5..'9...'.5.. | 9...'.5..'9...'.5.. | 9...'.5..'9...'.5.6 | 9...'.5..'9...'.... |
snare      : | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9.99 | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'9.9.'9.99 |
snareGhost : | ...3'...3'..2.'..2. | ...3'...3'..2.'..2. | ...3'...3'.32.'..2. | ...3'...3'..2.'.... | ...3'...3'..2.'..2. | ...3'...3'..2.'..2. | ...3'..33'..2.'..2. | ...3'...3'....'.... |
hatClosed  : | 6.5.'6.55'6...'6.45 | 6.5.'6.55'6...'6.45 | 6.5.'6.55'6...'6.45 | 6.5.'6.55'6...'.... | 6.5.'6.55'6...'6.45 | 6.5.'6.55'6...'6.45 | 6.5.'6.55'6...'6.45 | 6.5.'6.55'....'.... |
hatOpen    : | ....'....'..6.'.... | ....'....'..6.'.... | ....'....'..6.'.... | ....'....'..6.'.... | ....'....'..6.'.... | ....'....'..6.'.... | ....'....'..6.'.... | ....'....'....'.... |
tomHigh    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'..6.'.... |
tomLow     : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'...5'.... |
crash      : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
```
Chorus lifts over verse with a harder but still late snare, more ghosts, an open hat on the '&' of 3 and a bar-1 crash; bar 3 adds a kick and a ghost, bar 4 keeps a one-beat snare turnaround, bar 7 adds a kick pickup on the 'a' of 4 and a ghost on the '&' of 2, and bar 8 fills with snare and toms.

## 8. contemporary-rnb

```pattern
style: contemporary-rnb
card: Soul-RnB/Drums/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-88
kick       : | 9...'....'..5.'.... |
snare      : | ....'8...'....'8... |
rim        : | ....'...2'....'...2 |
hatClosed  : | ..3.'..3.'..3.'..3. |
```
Sparse and atmospheric: kick on 1 and the 'and' of 3, clap-soft snare on 2 and 4, offbeat 8th hats only, and rim clicks on the 'a' of 2 and 4.

```pattern
style: contemporary-rnb
card: Soul-RnB/Drums/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-88
kick       : | 9...'....'..5.'...5 |
snare      : | ....'8...'....'8... |
rim        : | ....'...2'....'...2 |
hatClosed  : | ..32'..3.'..3.'..3. |
```
Varies grooveA in 2 steps: a soft kick pickup on the 'a' of 4 and a lighter hat on the 'a' of 1.

```pattern
style: contemporary-rnb
card: Soul-RnB/Drums/contemporary-rnb
genre: Soul-RnB
subgenre: contemporary-rnb
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-88
kick       : | 9...'....'..5.'.... | 9 |
snare      : | ....'8...'....'8.88 | . |
rim        : | ....'...2'....'.... | . |
hatClosed  : | ..3.'..3.'....'.... | . |
crash      : | ....'....'....'.... | 9 |
```
Holds the half-time space through beat 3, then a one-beat 16th snare lift in beat 4, landing on kick and crash.
