# Electronic / Drums: Pattern Figures

Structure-only idiomatic drum figures for all nineteen Electronic styles. Real timing and velocity curves are measured separately from recorded performances (see `_datasets/`). Figures are one bar unless the lane shows eight bars; every `verse8` and `chorus8` uses the genre test charts in `Electronic/genre.md` (A minor, one chord per bar).

## 1. classic-house (Kantus id: `house`)

```pattern
style: house
card: Electronic/Drums/classic-house
genre: Electronic
subgenre: classic-house
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
kick     : | 9...'9...'9...'9... |
clap     : | ....'7...'....'7... |
hatClosed: | 5...'5...'5...'5... |
hatOpen  : | ..6.'..6.'..6.'..6. |
```
Four-on-the-floor kick, clap on 2 and 4, closed hat on each beat and an open hat on every offbeat: the classic tick-tock house pulse.

```pattern
style: house
card: Electronic/Drums/classic-house
genre: Electronic
subgenre: classic-house
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
kick     : | 9...'9...'9...'9..8 |
clap     : | ....'7...'....'7... |
hatClosed: | 5...'5...'5...'5.4. |
hatOpen  : | ..6.'..6.'..6.'.... |
```
Varies grooveA in 2 steps: adds a 16th kick pickup on the 'a' of 4 and closes the last open hat into a quieter closed tick.

```pattern
style: house
card: Electronic/Drums/classic-house
genre: Electronic
subgenre: classic-house
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
kick     : | 9...'9...'9...'9... | 9 |
snare    : | ....'....'....'.567 | . |
clap     : | ....'7...'....'7... | . |
hatClosed: | 5...'5...'5...'.... | . |
crash    : | ....'....'....'.... | 9 |
tomHigh  : | ....'....'....'..4. | . |
```
Holds the four-on-the-floor through beat 3, plays a three-hit snare lift with a light high-tom accent on the 'and' of 4, and lands on kick plus crash.

```pattern
style: house
card: Electronic/Drums/classic-house
genre: Electronic
subgenre: classic-house
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick     : | 9...'9...'9...'9... | 9...'9...'9...'9... | 9...'9...'9...'9.6. | 9...'9...'9...'9... | 9...'9...'9...'9... | 9...'9...'9...'9... | 9...'9..5'9...'9... | 9...'9...'9...'9... |
snare    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..45 | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'6789 |
clap     : | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'.... |
hatClosed: | 5...'5...'5...'5... | 5...'5...'5...'5... | 5...'5...'5...'5... | 5...'5...'5...'5... | 5...'5...'5...'5... | 5...'5...'5...'5... | 5...'5...'5...'5... | 5...'5...'5...'.... |
hatOpen  : | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. |
crash    : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
```
Bars 1, 2, 5 and 6 keep the anchor; bar 3 adds a kick on the 'and' of 4; bar 4 puts a two-step snare lift in its last group; bar 7 adds a kick on the 'a' of 2; bar 8 runs a four-step snare roll with the clap and hat cleared out of its way.

```pattern
style: house
card: Electronic/Drums/classic-house
genre: Electronic
subgenre: classic-house
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick     : | 9...'9...'9...'9... | 9...'9...'9...'9... | 9...'9...'9...'9.7. | 9...'9...'9...'9... | 9...'9...'9...'9... | 9...'9...'9...'9... | 9...'9..6'9...'9... | 9...'9...'9...'9... |
snare    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..56 | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'7889 |
clap     : | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'.... |
hatClosed: | 6...'6...'6...'6... | 6...'6...'6...'6... | 6...'6...'6...'6... | 6...'6...'6...'6... | 6...'6...'6...'6... | 6...'6...'6...'6... | 6...'6...'6...'6... | 6...'6...'6...'.... |
hatOpen  : | ..7.'..7.'..7.'..7. | ..7.'..7.'..7.'..7. | ..7.'..7.'..7.'..7. | ..7.'..7.'..7.'..7. | ..7.'..7.'..7.'..7. | ..7.'..7.'..7.'..7. | ..7.'..7.'..7.'..7. | ..7.'..7.'..7.'..7. |
crash    : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
```
Chorus8 lifts over the verse with a harder clap, brighter closed hats and louder open hats; bar 3 adds a kick on the 'and' of 4; bar 4 answers with a two-step snare lift; bar 7 adds a kick on the 'a' of 2; bar 8 runs a four-step snare roll into the next section.

## 2. deep-house (no Kantus id)

```pattern
style: deep-house
card: Electronic/Drums/deep-house
genre: Electronic
subgenre: deep-house
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
kick   : | 8...'8...'8...'8... |
clap   : | ....'5...'....'6... |
hatOpen: | ..4.'..4.'..4.'..4. |
shaker : | 2131'2131'2131'2131 |
```
Soft four-on-the-floor with a brushed clap on 2 and 4, quiet open hats on the offbeats and a 16th shaker carrying the top.

```pattern
style: deep-house
card: Electronic/Drums/deep-house
genre: Electronic
subgenre: deep-house
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
kick   : | 8...'8...'8.5.'8... |
clap   : | ....'5...'....'6... |
hatOpen: | ..4.'..4.'..4.'..4. |
shaker : | 2131'2131'2131'2133 |
```
Varies grooveA in 2 steps: adds a soft kick on the 'and' of 3 and lifts the last shaker accent.

```pattern
style: deep-house
card: Electronic/Drums/deep-house
genre: Electronic
subgenre: deep-house
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
kick     : | 8...'8...'8...'.... | 9 |
snare    : | ....'....'....'.456 | . |
clap     : | ....'5...'....'.... | . |
hatClosed: | 3...'3...'....'.... | . |
crash    : | ....'....'....'.... | 9 |
```
Keeps the soft four-on-the-floor through beat 3, brushes a three-hit snare into beat 4, and lands on kick plus crash.

## 3. tech-house (no Kantus id)

```pattern
style: tech-house
card: Electronic/Drums/tech-house
genre: Electronic
subgenre: tech-house
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-128
kick     : | 9...'9...'9...'9... |
clap     : | ....'7...'....'7... |
hatClosed: | .4.3'.4.3'.4.3'.4.3 |
hatOpen  : | ..5.'..5.'..5.'..5. |
```
Four-on-the-floor kick, dry clap on 2 and 4, 16th closed hats with odd-step accents and an open hat on every offbeat.

```pattern
style: tech-house
card: Electronic/Drums/tech-house
genre: Electronic
subgenre: tech-house
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-128
kick     : | 9...'9...'9...'9..7 |
clap     : | ....'7...'....'7... |
rim      : | ....'...5'....'.... |
hatClosed: | .4.3'.4.3'.4.3'.4.3 |
hatOpen  : | ..5.'..5.'..5.'..5. |
```
Varies grooveA in 2 steps: adds a rim click on the 'a' of 2 and a kick pickup on the 'a' of 4.

```pattern
style: tech-house
card: Electronic/Drums/tech-house
genre: Electronic
subgenre: tech-house
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-128
kick     : | 9...'9...'9...'.... | 9 |
snare    : | ....'....'....'.567 | . |
clap     : | ....'7...'....'.... | . |
hatClosed: | .4.3'.4..'....'.... | . |
hatOpen  : | ..5.'..5.'....'.... | . |
crash    : | ....'....'....'.... | 9 |
tomLow   : | ....'....'....'..4. | . |
```
Keeps the rolling hats to beat 3, then plays a snare and low tom figure in beat 4, landing on kick plus crash.

## 4. techno (Kantus id: `techno`)

```pattern
style: techno
card: Electronic/Drums/techno
genre: Electronic
subgenre: techno
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
kick     : | 9...'9...'9...'9... |
clap     : | ....'7...'....'7... |
rim      : | ....'...4'....'.... |
hatClosed: | .5.4'.5.4'.5.4'.5.4 |
hatOpen  : | ..5.'....'..5.'.... |
```
Flat four-on-the-floor kick, dry clap on 2 and 4, straight 16th closed hats, open hats on two offbeats only and a rim accent on the a of 2.

```pattern
style: techno
card: Electronic/Drums/techno
genre: Electronic
subgenre: techno
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
kick     : | 9...'9...'9..7'9... |
clap     : | ....'7...'....'7... |
rim      : | ....'...4'....'...4 |
hatClosed: | .5.4'.5.4'.5.4'.5.4 |
hatOpen  : | ..5.'....'..5.'.... |
```
Varies grooveA in 2 steps: adds a kick before beat 4 and a second rim click on the 'a' of 4.

```pattern
style: techno
card: Electronic/Drums/techno
genre: Electronic
subgenre: techno
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
kick     : | 9...'9...'9...'.... | 9 |
snare    : | ....'....'....'.678 | . |
clap     : | ....'7...'....'.... | . |
hatClosed: | .5.4'.5.4'....'.... | . |
hatOpen  : | ..5.'....'....'.... | . |
crash    : | ....'....'....'.... | 9 |
```
Keeps the mechanical hats to beat 3, then plays a three-hit snare rise in beat 4, landing on kick plus crash.

```pattern
style: techno
card: Electronic/Drums/techno
genre: Electronic
subgenre: techno
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick     : | 9...'9...'9...'9... | 9...'9...'9...'9... | 9...'9...'9...'9.7. | 9...'9...'9...'9... | 9...'9...'9...'9... | 9...'9...'9...'9... | 9...'9..6'9...'9... | 9...'9...'9...'9... |
snare    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..46 | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'6789 |
clap     : | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'.... |
rim      : | ....'...4'....'.... | ....'...4'....'.... | ....'...4'....'.... | ....'...4'....'.... | ....'...4'....'.... | ....'...4'....'.... | ....'...4'....'.... | ....'...4'....'.... |
hatClosed: | .5.4'.5.4'.5.4'.5.4 | .5.4'.5.4'.5.4'.5.4 | .5.4'.5.4'.5.4'.5.4 | .5.4'.5.4'.5.4'.5.4 | .5.4'.5.4'.5.4'.5.4 | .5.4'.5.4'.5.4'.5.4 | .5.4'.5.4'.5.4'.5.4 | .5.4'.5.4'.5.4'.5.4 |
hatOpen  : | ..5.'....'..5.'.... | ..5.'....'..5.'.... | ..5.'....'..5.'.... | ..5.'....'..5.'.... | ..5.'....'..5.'.... | ..5.'....'..5.'.... | ..5.'....'..5.'.... | ..5.'....'..5.'.... |
crash    : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
```
Bars 1, 2, 5 and 6 keep the anchor; bar 3 adds a kick on the 'and' of 4; bar 4 puts a two-step snare lift in its last group; bar 7 adds a kick on the 'a' of 2; bar 8 runs a four-step snare roll with the clap removed.

```pattern
style: techno
card: Electronic/Drums/techno
genre: Electronic
subgenre: techno
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick     : | 9...'9...'9...'9... | 9...'9...'9...'9... | 9...'9...'9...'9.8. | 9...'9...'9...'9... | 9...'9...'9...'9... | 9...'9...'9...'9... | 9...'9...'9...'9... | 9...'9...'9...'9... |
snare    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..57 | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'7889 |
clap     : | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'.... |
rim      : | ....'...5'....'.... | ....'...5'....'.... | ....'...5'....'.... | ....'...5'....'.... | ....'...5'....'.... | ....'...5'....'.... | ....'...5'....'...6 | ....'...5'....'.... |
hatClosed: | .6.5'.6.5'.6.5'.6.5 | .6.5'.6.5'.6.5'.6.5 | .6.5'.6.5'.6.5'.6.5 | .6.5'.6.5'.6.5'.6.5 | .6.5'.6.5'.6.5'.6.5 | .6.5'.6.5'.6.5'.6.5 | .6.5'.6.5'.6.5'.6.5 | .6.5'.6.5'.6.5'.6.5 |
hatOpen  : | ..6.'....'..6.'.... | ..6.'....'..6.'.... | ..6.'....'..6.'.... | ..6.'....'..6.'.... | ..6.'....'..6.'.... | ..6.'....'..6.'.... | ..6.'....'..6.'.... | ..6.'....'..6.'.... |
ride     : | ....'4...'....'4... | ....'4...'....'4... | ....'4...'....'4... | ....'4...'....'4... | ....'4...'....'4... | ....'4...'....'4... | ....'4...'....'4... | ....'4...'....'4... |
crash    : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
```
Chorus8 lifts with a harder clap, a full ride layer and brighter hats; bar 3 adds a kick on the 'a' of 4; bar 4 answers with a two-step snare lift; bar 7 moves the rim click to the 'a' of 4; bar 8 runs a four-step snare roll.

## 5. minimal (Kantus id: `minimal`)

```pattern
style: minimal
card: Electronic/Drums/minimal
genre: Electronic
subgenre: minimal
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
kick     : | 7...'....'7...'.... |
rim      : | ....'4...'....'4... |
hatClosed: | ..3.'....'..3.'.... |
```
Two-beat kick with a rim on 2 and 4 and one quiet hat tick on each and; the space between hits is the point.

```pattern
style: minimal
card: Electronic/Drums/minimal
genre: Electronic
subgenre: minimal
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
kick     : | 7...'....'7...'..4. |
rim      : | ....'4.2.'....'4... |
hatClosed: | ..3.'....'..3.'.... |
```
Varies grooveA in 2 steps: adds a quiet kick on the 'and' of 4 and a rim click on the 'and' of 2.

```pattern
style: minimal
card: Electronic/Drums/minimal
genre: Electronic
subgenre: minimal
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
kick     : | 7...'....'7...'.... | 9 |
snare    : | ....'....'....'..34 | . |
rim      : | ....'4...'....'.... | . |
hatClosed: | ..3.'....'....'.... | . |
crash    : | ....'....'....'.... | 9 |
```
Almost silent: the kick and one rim click hold the pulse, then two soft snare taps land on kick plus crash.

```pattern
style: minimal
card: Electronic/Drums/minimal
genre: Electronic
subgenre: minimal
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick     : | 7...'....'7...'.... | 7...'....'7...'.... | 7...'....'7...'.... | 7...'....'7...'.... | 7...'....'7...'.... | 7...'....'7...'.... | 7...'....'7...'.... | 7...'....'7...'.... |
snare    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...3 | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.345 |
rim      : | ....'4...'....'4... | ....'4...'....'4... | ....'4...'...2'4... | ....'4...'....'4... | ....'4...'....'4... | ....'4...'....'4... | ....'4...'....'4... | ....'4...'....'4... |
hatClosed: | ..3.'....'..3.'.... | ..3.'....'..3.'.... | ..3.'....'..3.'.... | ..3.'....'..3.'.... | ..3.'....'..3.'.... | ..3.'....'..3.'.... | ..3.'..2.'..3.'.... | ..3.'....'..3.'.... |
crash    : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
```
Bars 1, 2, 5 and 6 keep the sparse anchor; bar 3 adds a rim click on the 'a' of 3; bar 4 taps one soft snare on the 'a' of 4; bar 7 adds a closed hat on the 'and' of 2; bar 8 plays a three-step soft snare lift.

```pattern
style: minimal
card: Electronic/Drums/minimal
genre: Electronic
subgenre: minimal
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick     : | 8...'7...'8...'7... | 8...'7...'8...'7... | 8...'7...'8...'7.5. | 8...'7...'8...'7... | 8...'7...'8...'7... | 8...'7...'8...'7... | 8...'7...'8...'7... | 8...'7...'8...'7... |
snare    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'..34 | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'4567 |
rim      : | ....'4...'....'4... | ....'4...'....'4... | ....'4...'....'4... | ....'4...'....'4... | ....'4...'....'4... | ....'4...'....'4... | ....'4.3.'....'4... | ....'4...'....'.... |
hatClosed: | ..3.'..2.'..3.'..2. | ..3.'..2.'..3.'..2. | ..3.'..2.'..3.'..2. | ..3.'..2.'..3.'..2. | ..3.'..2.'..3.'..2. | ..3.'..2.'..3.'..2. | ..3.'..2.'..3.'..2. | ..3.'..2.'..3.'..2. |
crash    : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
```
Chorus8 lifts by turning the two-beat pulse into a soft four-on-the-floor with a second rim click; bar 3 adds a kick on the 'and' of 4; bar 4 taps two soft snares; bar 7 adds a rim click on the 'and' of 2; bar 8 plays a four-step soft snare lift with the rim cleared.

## 6. acid (no Kantus id)

```pattern
style: acid
card: Electronic/Drums/acid
genre: Electronic
subgenre: acid
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-135
kick     : | 9...'9...'9...'9... |
snare    : | ....'7...'....'7... |
hatClosed: | .5.4'.5.4'.5.4'.5.4 |
hatOpen  : | ..6.'..6.'..6.'..6. |
```
909 four-on-the-floor with a snare on 2 and 4, 16th hats and open hats on every offbeat, leaving the top clear for the 303.

```pattern
style: acid
card: Electronic/Drums/acid
genre: Electronic
subgenre: acid
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-135
kick     : | 9...'9...'9...'9..7 |
snare    : | ....'7...'....'7... |
hatClosed: | .5.4'.544'.5.4'.5.4 |
hatOpen  : | ..6.'....'..6.'..6. |
```
Varies grooveA in 2 steps: adds a kick on the 'a' of 4 and closes the 'and' of 2 open hat into a closed tick.

```pattern
style: acid
card: Electronic/Drums/acid
genre: Electronic
subgenre: acid
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-135
kick     : | 9...'9...'9...'.... | 9 |
snare    : | ....'7...'....'.... | . |
hatClosed: | .5.4'.5..'....'.... | . |
hatOpen  : | ..6.'....'....'.... | . |
crash    : | ....'....'....'.... | 9 |
tomMid   : | ....'....'....'.567 | . |
```
Keeps the 909 drive to beat 3, then plays a three-hit tom and snare figure in beat 4, landing on kick plus crash.

## 7. electro (Kantus id: `electro`)

```pattern
style: electro
card: Electronic/Drums/electro
genre: Electronic
subgenre: electro
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
kick     : | 9...'..8.'9...'..8. |
snare    : | ....'8...'....'8... |
hatClosed: | 4.3.'4...'4.3.'4... |
hatOpen  : | ....'..5.'....'..5. |
```
808 kick on 1, the and of 2, 3 and the and of 4, snare on 2 and 4, 8th hats and two open-hat lifts; the syncopated kick is the hook.

```pattern
style: electro
card: Electronic/Drums/electro
genre: Electronic
subgenre: electro
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
kick     : | 9..6'..8.'9...'..8. |
snare    : | ....'8...'...3'8... |
hatClosed: | 4.3.'4...'4.3.'4... |
hatOpen  : | ....'..5.'....'..5. |
```
Varies grooveA in 2 steps: adds an 808 kick on the 'a' of 1 and a ghost snare on the 'a' of 3.

```pattern
style: electro
card: Electronic/Drums/electro
genre: Electronic
subgenre: electro
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
kick     : | 9...'..8.'9...'.... | 9 |
snare    : | ....'8...'....'..89 | . |
hatClosed: | 4.3.'....'....'.... | . |
hatOpen  : | ....'..5.'....'.... | . |
crash    : | ....'....'....'.... | 9 |
tomHigh  : | ....'....'...5'67.. | . |
```
Holds the syncopated 808 kick, then plays a rising tom and snare figure over beat 4, landing on kick plus crash.

```pattern
style: electro
card: Electronic/Drums/electro
genre: Electronic
subgenre: electro
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick     : | 9...'..8.'9...'..8. | 9...'..8.'9...'..8. | 9...'..8.'9..5'..8. | 9...'..8.'9...'..8. | 9...'..8.'9...'..8. | 9...'..8.'9...'..8. | 9...'..8.'9...'.58. | 9...'..8.'9...'..8. |
snare    : | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8.46 | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'6789 |
hatClosed: | 4.3.'4...'4.3.'4... | 4.3.'4...'4.3.'4... | 4.3.'4...'4.3.'4... | 4.3.'4...'4.3.'4... | 4.3.'4...'4.3.'4... | 4.3.'4...'4.3.'4... | 4.3.'4...'4.3.'4... | 4.3.'4...'4.3.'.... |
hatOpen  : | ....'..5.'....'..5. | ....'..5.'....'..5. | ....'..5.'....'..5. | ....'..5.'....'..5. | ....'..5.'....'..5. | ....'..5.'....'..5. | ....'..5.'....'..5. | ....'..5.'....'..5. |
crash    : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
```
Bars 1, 2, 5 and 6 keep the syncopated anchor; bar 3 adds a kick on the 'a' of 3; bar 4 answers with a two-step snare lift; bar 7 adds a kick on the 'e' of 4; bar 8 runs a four-step snare roll with the closed hat cleared.

```pattern
style: electro
card: Electronic/Drums/electro
genre: Electronic
subgenre: electro
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick     : | 9...'..9.'9...'..9. | 9...'..9.'9...'..9. | 9..6'..9.'9...'..9. | 9...'..9.'9...'..9. | 9...'..9.'9...'..9. | 9...'..9.'9...'..9. | 9...'..9.'9..6'..9. | 9...'..9.'9...'..9. |
snare    : | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9.57 | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'7889 |
hatClosed: | 5.4.'5...'5.4.'5... | 5.4.'5...'5.4.'5... | 5.4.'5...'5.4.'5... | 5.4.'5...'5.4.'5... | 5.4.'5...'5.4.'5... | 5.4.'5...'5.4.'5... | 5.4.'5...'5.4.'5... | 5.4.'5...'5.4.'.... |
hatOpen  : | ....'..6.'....'..6. | ....'..6.'....'..6. | ....'..6.'....'..6. | ....'..6.'....'..6. | ....'..6.'....'..6. | ....'..6.'....'..6. | ....'..6.'....'..6. | ....'..6.'....'..6. |
crash    : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
shaker   : | .2.2'.2.2'.2.2'.2.2 | .2.2'.2.2'.2.2'.2.2 | .2.2'.2.2'.2.2'.2.2 | .2.2'.2.2'.2.2'.2.2 | .2.2'.2.2'.2.2'.2.2 | .2.2'.2.2'.2.2'.2.2 | .2.2'.2.2'.2.2'.2.2 | .2.2'.2.2'.2.2'.2.2 |
```
Chorus8 lifts with harder kicks, a louder snare, brighter opens and a 16th shaker; bar 3 adds a kick on the 'a' of 1; bar 4 answers with a two-step snare lift; bar 7 adds a kick on the 'a' of 3; bar 8 runs a four-step snare roll.

## 8. breakbeat (Kantus id: `electronic`)

```pattern
style: electronic
card: Electronic/Drums/breakbeat
genre: Electronic
subgenre: breakbeat
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
kick     : | 9...'..8.'..7.'.... |
snare    : | ....'8..2'....'9..3 |
hatClosed: | 5.3.'4.3.'5.3.'4.3. |
```
Funk break with the kick on 1, the and of 2 and the a of 3, a loud snare on 2 and 4 and ghosts on the a of 2 and 4.

```pattern
style: electronic
card: Electronic/Drums/breakbeat
genre: Electronic
subgenre: breakbeat
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
kick     : | 9..7'..8.'..7.'.... |
snare    : | ....'8..2'....'9.43 |
hatClosed: | 5.3.'4.3.'5.3.'4.3. |
```
Varies grooveA in 2 steps: adds a kick on the 'a' of 1 and a ghost snare on the 'and' of 4.

```pattern
style: electronic
card: Electronic/Drums/breakbeat
genre: Electronic
subgenre: breakbeat
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
kick     : | 9...'..8.'....'.... | 9 |
snare    : | ....'8...'....'...8 | . |
hatClosed: | 5.3.'4.3.'....'.... | . |
crash    : | ....'....'....'.... | 9 |
tomHigh  : | ....'....'....'567. | . |
```
Keeps the break through beat 3, then plays a tom and snare cascade over beat 4, landing on kick plus crash.

```pattern
style: electronic
card: Electronic/Drums/breakbeat
genre: Electronic
subgenre: breakbeat
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick     : | 9...'..8.'..7.'.... | 9...'..8.'..7.'.... | 9...'..8.'..76'.... | 9...'..8.'..7.'.... | 9...'..8.'..7.'.... | 9...'..8.'..7.'.... | 9...'..85'..7.'.... | 9...'..8.'..7.'.... |
snare    : | ....'8..2'....'9..3 | ....'8..2'....'9..3 | ....'8..2'....'9..3 | ....'8..2'....'9343 | ....'8..2'....'9..3 | ....'8..2'....'9..3 | ....'8..2'....'9..3 | ....'8..2'....'6789 |
hatClosed: | 5.3.'4.3.'5.3.'4.3. | 5.3.'4.3.'5.3.'4.3. | 5.3.'4.3.'5.3.'4.3. | 5.3.'4.3.'5.3.'4.3. | 5.3.'4.3.'5.3.'4.3. | 5.3.'4.3.'5.3.'4.3. | 5.3.'4.3.'5.3.'4.3. | 5.3.'4.3.'5.3.'..3. |
crash    : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
```
Bars 1, 2, 5 and 6 keep the anchor break; bar 3 adds a kick on the 'a' of 3; bar 4 adds two ghost snares in its last group; bar 7 adds a kick on the 'a' of 2; bar 8 runs a four-step snare fill with the closed hat cleared.

```pattern
style: electronic
card: Electronic/Drums/breakbeat
genre: Electronic
subgenre: breakbeat
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick     : | 9...'..9.'..8.'.... | 9...'..9.'..8.'.... | 9...'..9.'..87'.... | 9...'..9.'..8.'.... | 9...'..9.'..8.'.... | 9...'..9.'..8.'.... | 9...'..96'..8.'.... | 9...'..9.'..8.'.... |
snare    : | ....'9..3'....'9..3 | ....'9..3'....'9..3 | ....'9..3'....'9..3 | ....'9..3'....'9453 | ....'9..3'....'9..3 | ....'9..3'....'9..3 | ....'9..3'....'9..3 | ....'9..3'....'7889 |
hatClosed: | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6.4.'..4. |
crash    : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
```
Chorus8 lifts with harder kicks, a louder snare and brighter hats; bar 3 adds a kick on the 'a' of 3; bar 4 adds two snares in its last group; bar 7 adds a kick on the 'a' of 2; bar 8 runs a four-step snare fill.

## 9. drum-and-bass (Kantus id: `drumandbass`)

```pattern
style: drumandbass
card: Electronic/Drums/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
kick     : | 9...'....'..8.'.... |
snare    : | ....'9...'....'9.2. |
hatClosed: | 5.3.'4.3.'5.3.'4.3. |
hatOpen  : | ....'...5'....'...6 |
```
Two-step at 174: kick on 1 and the and of 3, snare on 2 and 4, ghost before 4, 16th hats and open hats on the a of 2 and 4.

```pattern
style: drumandbass
card: Electronic/Drums/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
kick     : | 9...'..7.'..8.'.... |
snare    : | ....'9...'....'9.23 |
hatClosed: | 5.3.'4.3.'5.3.'4.3. |
hatOpen  : | ....'...5'....'...6 |
```
Varies grooveA in 2 steps: adds a kick on the 'and' of 2 and a ghost snare on the 'a' of 4.

```pattern
style: drumandbass
card: Electronic/Drums/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
kick     : | 9...'....'..8.'.... | 9 |
snare    : | ....'9...'....'...8 | . |
hatClosed: | 5.3.'4.3.'....'.... | . |
hatOpen  : | ....'...5'....'.... | . |
crash    : | ....'....'....'.... | 9 |
tomMid   : | ....'....'....'567. | . |
```
Keeps the two-step to beat 3, then plays a tom and snare roll over beat 4, landing on kick plus crash.

```pattern
style: drumandbass
card: Electronic/Drums/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick     : | 9...'....'..8.'.... | 9...'....'..8.'.... | 9...'....'..8.'..5. | 9...'....'..8.'.... | 9...'....'..8.'.... | 9...'....'..8.'.... | 9..5'....'..8.'.... | 9...'....'..8.'.... |
snare    : | ....'9...'....'9.2. | ....'9...'....'9.2. | ....'9...'....'9.2. | ....'9...'....'934. | ....'9...'....'9.2. | ....'9...'....'9.2. | ....'9...'....'9.2. | ....'9...'....'6789 |
hatClosed: | 5.3.'4.3.'5.3.'4.3. | 5.3.'4.3.'5.3.'4.3. | 5.3.'4.3.'5.3.'4.3. | 5.3.'4.3.'5.3.'4.3. | 5.3.'4.3.'5.3.'4.3. | 5.3.'4.3.'5.3.'4.3. | 5.3.'4.3.'5.3.'4.3. | 5.3.'4.3.'5.3.'4.3. |
hatOpen  : | ....'...5'....'...6 | ....'...5'....'...6 | ....'...5'....'...6 | ....'...5'....'...6 | ....'...5'....'...6 | ....'...5'....'...6 | ....'...5'....'...6 | ....'...5'....'.... |
crash    : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
```
Bars 1, 2, 5 and 6 keep the two-step; bar 3 adds a kick on the 'and' of 4; bar 4 adds two ghost snares in its last group; bar 7 adds a kick on the 'a' of 1; bar 8 runs a four-step snare roll with the last open hat closed.

```pattern
style: drumandbass
card: Electronic/Drums/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick     : | 9...'....'..9.'.... | 9...'....'..9.'.... | 9...'....'..9.'..6. | 9...'....'..9.'.... | 9...'....'..9.'.... | 9...'....'..9.'.... | 9..6'....'..9.'.... | 9...'....'..9.'.... |
snare    : | ....'9...'....'9.3. | ....'9...'....'9.3. | ....'9...'....'9.3. | ....'9...'....'945. | ....'9...'....'9.3. | ....'9...'....'9.3. | ....'9...'....'9.3. | ....'9...'....'7899 |
hatClosed: | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6.4.'5.4. |
hatOpen  : | ....'...6'....'...7 | ....'...6'....'...7 | ....'...6'....'...7 | ....'...6'....'...7 | ....'...6'....'...7 | ....'...6'....'...7 | ....'...6'....'...7 | ....'...6'....'.... |
crash    : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
```
Chorus8 lifts with harder kicks, a louder snare and brighter hats; bar 3 adds a kick on the 'and' of 4; bar 4 adds two snares; bar 7 adds a kick on the 'a' of 1; bar 8 runs a four-step snare roll.

## 10. jungle (no Kantus id)

```pattern
style: jungle
card: Electronic/Drums/jungle
genre: Electronic
subgenre: jungle
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 160-175
kick     : | 9..7'....'..8.'.... |
snare    : | ....'9..6'...4'9..2 |
hatClosed: | .4..'.3..'.4..'.3.. |
hatOpen  : | ..5.'..4.'....'..5. |
```
Chopped break with kicks on 1, the e of 1 and the and of 3, snares on 2, the a of 2, the a of 3 and 4, with ghosts between.

```pattern
style: jungle
card: Electronic/Drums/jungle
genre: Electronic
subgenre: jungle
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 160-175
kick     : | 9..7'....'..8.'..7. |
snare    : | ....'9..6'.3.4'9..2 |
hatClosed: | .4..'.3..'.4..'.3.. |
hatOpen  : | ..5.'..4.'....'..5. |
```
Varies grooveA in 2 steps: adds a kick on the 'and' of 4 and a ghost snare on the 'e' of 3.

```pattern
style: jungle
card: Electronic/Drums/jungle
genre: Electronic
subgenre: jungle
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 160-175
kick     : | 9..7'....'....'.... | 9 |
snare    : | ....'9..6'....'..78 | . |
hatClosed: | .4..'.3..'....'.... | . |
hatOpen  : | ..5.'..4.'....'.... | . |
crash    : | ....'....'....'.... | 9 |
tomHigh  : | ....'....'....'56.. | . |
```
Keeps the chopped break to beat 3, then plays a high tom and snare cascade over beat 4, landing on kick plus crash.

## 11. uk-garage (Kantus id: `ukgarage`)

```pattern
style: ukgarage
card: Electronic/Drums/uk-garage
genre: Electronic
subgenre: uk-garage
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
kick     : | 9.....'......'8.....'...... |
snare    : | ......'8.....'......'9..... |
hatClosed: | 5.3...'..5...'..4.5.'..3... |
hatOpen  : | ....5.'....4.'......'....5. |
shaker   : | .2.2.2'.2.2.2'.2.2.2'.2.2.2 |
```
Shuffled 2-step: kick on 1 and 3, snare on 2 and 4 with a late second hit, swung hats, an open hat on the skip and shaker on the triplet offbeats.

```pattern
style: ukgarage
card: Electronic/Drums/uk-garage
genre: Electronic
subgenre: uk-garage
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
kick     : | 9.....'......'8..6..'...... |
snare    : | ......'8....2'......'9..... |
hatClosed: | 5.3...'..5...'..4.5.'..3... |
hatOpen  : | ....5.'....4.'......'....5. |
shaker   : | .2.2.2'.2.2.2'.2.2.2'.2.2.2 |
```
Varies grooveA in 2 steps: adds the 2-step skip kick late in beat 3 and a ghost snare on the last triplet of beat 2.

```pattern
style: ukgarage
card: Electronic/Drums/uk-garage
genre: Electronic
subgenre: uk-garage
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
kick     : | 9.....'......'8.....'...... | 9 |
snare    : | ......'8.....'......'..6789 | . |
hatClosed: | 5.3...'......'......'...... | . |
hatOpen  : | ....5.'......'......'...... | . |
crash    : | ......'......'......'...... | 9 |
```
Keeps the shuffle to beat 3, then plays a four-hit snare skip over beat 4, landing on kick plus crash.

```pattern
style: ukgarage
card: Electronic/Drums/uk-garage
genre: Electronic
subgenre: uk-garage
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick     : | 9.....'......'8.....'...... | 9.....'......'8.....'...... | 9.....'......'8..5..'...... | 9.....'......'8.....'...... | 9.....'......'8.....'...... | 9.....'......'8.....'...... | 9.....'...5..'8.....'...... | 9.....'......'8.....'...... |
snare    : | ......'8.....'......'9..... | ......'8.....'......'9..... | ......'8.....'......'9..... | ......'8.....'......'9..45. | ......'8.....'......'9..... | ......'8.....'......'9..... | ......'8.....'......'9..... | ......'8.....'......'9.6789 |
hatClosed: | 5.3...'..5...'..4.5.'..3... | 5.3...'..5...'..4.5.'..3... | 5.3...'..5...'..4.5.'..3... | 5.3...'..5...'..4.5.'..3... | 5.3...'..5...'..4.5.'..3... | 5.3...'..5...'..4.5.'..3... | 5.3...'..5...'..4.5.'..3... | 5.3...'..5...'..4.5.'..3... |
hatOpen  : | ....5.'....4.'......'....5. | ....5.'....4.'......'....5. | ....5.'....4.'......'....5. | ....5.'....4.'......'....5. | ....5.'....4.'......'....5. | ....5.'....4.'......'....5. | ....5.'....4.'......'....5. | ....5.'....4.'......'...... |
crash    : | 9.....'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... |
shaker   : | .2.2.2'.2.2.2'.2.2.2'.2.2.2 | .2.2.2'.2.2.2'.2.2.2'.2.2.2 | .2.2.2'.2.2.2'.2.2.2'.2.2.2 | .2.2.2'.2.2.2'.2.2.2'.2.2.2 | .2.2.2'.2.2.2'.2.2.2'.2.2.2 | .2.2.2'.2.2.2'.2.2.2'.2.2.2 | .2.2.2'.2.2.2'.2.2.2'.2.2.2 | .2.2.2'.2.2.2'.2.2.2'.2.2.2 |
```
Bars 1, 2, 5 and 6 keep the shuffled anchor; bar 3 adds the skip kick late in beat 3; bar 4 adds two snare ghosts in its last group; bar 7 adds a kick late in beat 2; bar 8 runs a four-step snare skip with the last open hat closed.

```pattern
style: ukgarage
card: Electronic/Drums/uk-garage
genre: Electronic
subgenre: uk-garage
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick     : | 9.....'......'8.....'...... | 9.....'......'8.....'...... | 9.....'......'8..6..'...... | 9.....'......'8.....'...... | 9.....'......'8.....'...... | 9.....'......'8.....'...... | 9.....'...6..'8.....'...... | 9.....'......'8.....'...... |
snare    : | ......'9.....'......'9..... | ......'9.....'......'9..... | ......'9.....'......'9..... | ......'9.....'......'9..56. | ......'9.....'......'9..... | ......'9.....'......'9..... | ......'9.....'......'9..... | ......'9.....'......'9.7899 |
hatClosed: | 6.4...'..6...'..5.6.'..4... | 6.4...'..6...'..5.6.'..4... | 6.4...'..6...'..5.6.'..4... | 6.4...'..6...'..5.6.'..4... | 6.4...'..6...'..5.6.'..4... | 6.4...'..6...'..5.6.'..4... | 6.4...'..6...'..5.6.'..4... | 6.4...'..6...'..5.6.'..4... |
hatOpen  : | ....6.'....5.'......'....6. | ....6.'....5.'......'....6. | ....6.'....5.'......'....6. | ....6.'....5.'......'....6. | ....6.'....5.'......'....6. | ....6.'....5.'......'....6. | ....6.'....5.'......'....6. | ....6.'....5.'......'...... |
crash    : | 9.....'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... |
shaker   : | .3.3.3'.3.3.3'.3.3.3'.3.3.3 | .3.3.3'.3.3.3'.3.3.3'.3.3.3 | .3.3.3'.3.3.3'.3.3.3'.3.3.3 | .3.3.3'.3.3.3'.3.3.3'.3.3.3 | .3.3.3'.3.3.3'.3.3.3'.3.3.3 | .3.3.3'.3.3.3'.3.3.3'.3.3.3 | .3.3.3'.3.3.3'.3.3.3'.3.3.3 | .3.3.3'.3.3.3'.3.3.3'.3.3.3 |
```
Chorus8 lifts with a louder snare, brighter shuffled hats and a stronger shaker; bar 3 adds the skip kick late in beat 3; bar 4 adds two snare ghosts; bar 7 adds a kick late in beat 2; bar 8 runs a four-step snare skip.

## 12. dubstep (no Kantus id)

```pattern
style: dubstep
card: Electronic/Drums/dubstep
genre: Electronic
subgenre: dubstep
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
kick     : | 9...'....'...8'.... |
snare    : | ....'....'9...'.... |
clap     : | ....'....'7...'.... |
hatClosed: | 3.2.'3...'..2.'3... |
hatOpen  : | ....'..4.'....'..4. |
```
Half-time: kick on 1 and the and of 3, snare and clap on 3, short 16th hats and open hats on two offbeats; the bar feels half speed.

```pattern
style: dubstep
card: Electronic/Drums/dubstep
genre: Electronic
subgenre: dubstep
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
kick     : | 9...'..7.'...8'.... |
snare    : | ....'....'9...'...3 |
clap     : | ....'....'7...'.... |
hatClosed: | 3.2.'3...'..2.'3... |
hatOpen  : | ....'..4.'....'..4. |
```
Varies grooveA in 2 steps: adds a kick on the 'and' of 2 and a ghost snare on the 'a' of 4.

```pattern
style: dubstep
card: Electronic/Drums/dubstep
genre: Electronic
subgenre: dubstep
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
kick     : | 9...'....'...8'.... | 9 |
snare    : | ....'....'9...'.... | . |
clap     : | ....'....'7...'.... | . |
hatClosed: | 3.2.'3...'....'.... | . |
hatOpen  : | ....'..4.'....'.... | . |
crash    : | ....'....'....'.... | 9 |
tomLow   : | ....'....'....'..56 | . |
```
Holds the half-time spine through beat 3, then plays a two-step low tom drop in beat 4, landing on kick plus crash.

## 13. trance (no Kantus id)

```pattern
style: trance
card: Electronic/Drums/trance
genre: Electronic
subgenre: trance
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
kick     : | 9...'9...'9...'9... |
snare    : | ....'4...'....'4... |
clap     : | ....'7...'....'7... |
hatClosed: | .4.3'.4.3'.4.3'.4.3 |
hatOpen  : | ..7.'..7.'..7.'..7. |
```
Four-on-the-floor kick, a clap and snare layer on 2 and 4, 16th hats and an open hat on every offbeat.

```pattern
style: trance
card: Electronic/Drums/trance
genre: Electronic
subgenre: trance
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
kick     : | 9...'9...'9...'9..6 |
snare    : | ....'4...'....'4... |
clap     : | ....'7...'....'7... |
hatClosed: | .4.3'.4.3'.443'.4.3 |
hatOpen  : | ..7.'..7.'....'..7. |
```
Varies grooveA in 2 steps: adds a kick on the 'a' of 4 and closes the 'and' of 3 open hat into a closed tick.

```pattern
style: trance
card: Electronic/Drums/trance
genre: Electronic
subgenre: trance
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
kick     : | 9...'9...'9...'.... | 9 |
snare    : | ....'4...'....'6789 | . |
clap     : | ....'7...'....'.... | . |
hatClosed: | .4.3'.4..'....'.... | . |
hatOpen  : | ..7.'....'....'.... | . |
crash    : | ....'....'....'.... | 9 |
```
Keeps the offbeat open hats to beat 3, then plays a four-hit snare roll in beat 4, landing on kick plus crash.

## 14. synthwave (no Kantus id)

```pattern
style: synthwave
card: Electronic/Drums/synthwave
genre: Electronic
subgenre: synthwave
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
kick     : | 9...'..7.'9...'.... |
snare    : | ....'9...'....'9... |
hatClosed: | 5.3.'4.3.'5...'4.3. |
hatOpen  : | ....'....'..4.'...5 |
```
Machine groove with the kick on 1, the and of 2 and 3, a big gated snare on 2 and 4, 8th hats and two open-hat lifts.

```pattern
style: synthwave
card: Electronic/Drums/synthwave
genre: Electronic
subgenre: synthwave
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
kick     : | 9...'..7.'9..7'.... |
snare    : | ....'9...'....'9..4 |
hatClosed: | 5.3.'4.3.'5...'4.3. |
hatOpen  : | ....'....'..4.'...5 |
```
Varies grooveA in 2 steps: adds a kick before beat 4 and a ghost snare on the 'a' of 4.

```pattern
style: synthwave
card: Electronic/Drums/synthwave
genre: Electronic
subgenre: synthwave
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
kick     : | 9...'..7.'....'.... | 9 |
snare    : | ....'9...'....'...8 | . |
hatClosed: | 5.3.'4...'....'.... | . |
crash    : | ....'....'....'.... | 9 |
tomMid   : | ....'....'....'567. | . |
```
Keeps the machine groove to beat 3, then plays a tom and snare cascade over beat 4, landing on kick plus crash.

## 15. idm (no Kantus id)

```pattern
style: idm
card: Electronic/Drums/idm
genre: Electronic
subgenre: idm
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
kick     : | 8...'.6..'..7.'.... |
snare    : | ....'....'.8..'.... |
rim      : | ...4'....'....'.3.. |
hatClosed: | .2..'3..2'....'3... |
hatOpen  : | ....'....'....'...4 |
```
Broken kit: kick on 1, the e of 2 and the and of 3, one snare on 3 and rim clicks on the a of 1 and 3, with sparse gated hats.

```pattern
style: idm
card: Electronic/Drums/idm
genre: Electronic
subgenre: idm
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
kick     : | 8...'.6.5'..7.'.... |
snare    : | ....'....'.8..'.... |
rim      : | ...4'....'...3'.3.. |
hatClosed: | .2..'3..2'....'3... |
hatOpen  : | ....'....'....'...4 |
```
Varies grooveA in 2 steps: adds a kick on the 'a' of 2 and a rim click on the 'a' of 3.

```pattern
style: idm
card: Electronic/Drums/idm
genre: Electronic
subgenre: idm
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
kick     : | 8...'.6..'....'.... | 9 |
snare    : | ....'....'.8..'..67 | . |
rim      : | ...4'....'....'.... | . |
hatClosed: | .2..'3...'....'.... | . |
crash    : | ....'....'....'.... | 9 |
tomLow   : | ....'....'....'45.. | . |
```
Almost a bar of silence: the displaced kick and snare hold on, then a low tom and snare burst lands in beat 4.

## 16. trip-hop (no Kantus id)

```pattern
style: trip-hop
card: Electronic/Drums/trip-hop
genre: Electronic
subgenre: trip-hop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-95
kick     : | 8...'....'..6.'.... |
snare    : | ....'7...'....'8..2 |
hatClosed: | 4.2.'..3.'4.3.'..2. |
hatOpen  : | ....'4...'....'4... |
```
Dusty break with the kick on 1 and the and of 3, snare on 2 and 4 with a late ghost, 8th hats and open hats on 2 and 4.

```pattern
style: trip-hop
card: Electronic/Drums/trip-hop
genre: Electronic
subgenre: trip-hop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-95
kick     : | 8...'..5.'..6.'.... |
snare    : | ....'7...'...2'8..2 |
hatClosed: | 4.2.'..3.'4.3.'..2. |
hatOpen  : | ....'4...'....'4... |
```
Varies grooveA in 2 steps: adds a kick on the 'and' of 2 and a ghost snare on the 'a' of 3.

```pattern
style: trip-hop
card: Electronic/Drums/trip-hop
genre: Electronic
subgenre: trip-hop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-95
kick     : | 8...'....'....'.... | 9 |
snare    : | ....'7...'....'5678 | . |
hatClosed: | 4.2.'....'....'.... | . |
hatOpen  : | ....'4...'....'.... | . |
crash    : | ....'....'....'.... | 9 |
```
Drops to the kick and one snare, then plays a four-hit lazy snare roll over beat 4, landing on kick plus crash.

## 17. downtempo (no Kantus id)

```pattern
style: downtempo
card: Electronic/Drums/downtempo
genre: Electronic
subgenre: downtempo
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-110
kick     : | 6...'....'6...'.... |
rim      : | ....'4...'....'4... |
hatClosed: | ..2.'..2.'..2.'..2. |
shaker   : | 2121'2121'2121'2121 |
```
Soft two-beat kick with a light rim on 2 and 4, a 16th shaker and a quiet closed hat on each and.

```pattern
style: downtempo
card: Electronic/Drums/downtempo
genre: Electronic
subgenre: downtempo
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-110
kick     : | 6...'....'6...'..4. |
rim      : | ....'4...'....'4... |
hatClosed: | ..2.'..2.'..2.'..2. |
shaker   : | 2121'2121'2121'2123 |
```
Varies grooveA in 2 steps: adds a soft kick on the 'and' of 4 and lifts the last shaker accent.

```pattern
style: downtempo
card: Electronic/Drums/downtempo
genre: Electronic
subgenre: downtempo
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-110
kick  : | 6...'....'....'.... | 9 |
snare : | ....'....'....'3456 | . |
rim   : | ....'4...'....'.... | . |
crash : | ....'....'....'.... | 9 |
shaker: | 2121'....'....'.... | . |
```
Keeps the soft two-beat pulse to beat 3, then plays a four-step snare brush over beat 4, landing on kick plus crash.

## 18. psychill (no Kantus id)

```pattern
style: psychill
card: Electronic/Drums/psychill
genre: Electronic
subgenre: psychill
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
kick  : | 6...'6...'6...'6... |
snare : | ....'4...'....'5... |
rim   : | ....'....'....'..3. |
shaker: | 2131'2131'2131'2131 |
```
Soft four-on-the-floor with a low snare on 2 and 4, a 16th shaker and a rim answer on the a of 4.

```pattern
style: psychill
card: Electronic/Drums/psychill
genre: Electronic
subgenre: psychill
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
kick  : | 6...'6...'6...'6.4. |
snare : | ....'4...'....'5... |
rim   : | ....'....'....'..3. |
shaker: | 2131'2131'2131'2134 |
```
Varies grooveA in 2 steps: adds a soft kick on the 'and' of 4 and lifts the last shaker accent.

```pattern
style: psychill
card: Electronic/Drums/psychill
genre: Electronic
subgenre: psychill
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
kick  : | 6...'6...'6...'.... | 9 |
snare : | ....'4...'....'.... | . |
rim   : | ....'....'....'.345 | . |
crash : | ....'....'....'.... | 9 |
shaker: | 2131'....'....'.... | . |
```
Keeps the soft pulse to beat 3, then plays a rim and shaker figure over beat 4, landing on kick plus crash.

## 19. ambient (no Kantus id)

```pattern
style: ambient
card: Electronic/Drums/ambient
genre: Electronic
subgenre: ambient
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
kick     : | 4...'....'3...'.... |
hatClosed: | ....'.2..'....'.2.. |
```
A pulse rather than a beat: a soft kick on 1 and 3 with two brushed hat ticks and no backbeat.

```pattern
style: ambient
card: Electronic/Drums/ambient
genre: Electronic
subgenre: ambient
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
kick     : | 4...'....'3...'.... |
hatClosed: | ....'.2..'...2'.2.. |
```
Varies grooveA in 1 step: adds a soft closed hat on the 'a' of 3.

```pattern
style: ambient
card: Electronic/Drums/ambient
genre: Electronic
subgenre: ambient
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
kick     : | 4...'....'....'.... | 9 |
hatClosed: | ....'.2..'....'.... | . |
crash    : | ....'....'....'.... | 9 |
tomLow   : | ....'....'....'..23 | . |
```
A pulse and one soft tom: the kick lands alone and the closed hat and low tom decay into the next section.
