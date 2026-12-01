# Cinematic / Drums: Pattern Figures

Structure-only idiomatic drum figures for all eight Cinematic styles. These are scaffold patterns for hybrid kits and orchestral colour, not orchestral mockups. Real timing and velocity behaviour comes from recorded cues (see `_datasets/` and `sources.md`).

Tempo, meter and grouping per style: trailer-hybrid, epic-ostinato, emotional-piano, suspense-pulse, action-percussion and ambient-score are 4/4 on 16 steps (grouping 4+4+4+4); fantasy-orchestral is 3/4 on 12 steps (4+4+4); western-score is 6/8 on 12 steps (6+6).

## 1. trailer-hybrid

```pattern
style: trailer-hybrid
card: Cinematic/Drums/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-128
kick      : | 9...'....'8...'.... |
snare     : | ....'....'9...'.... |
tomLow    : | ....'....'....'..7. |
shaker    : | ..2.'..2.'..2.'..2. |
```

Half-time hybrid anchor: kick on 1 and 3, snare or clap on 3, a low tom pickup on the 'and' of 4, and a soft 16th tick on the 'a' of each beat. Setup: acoustic kick and snare plus sampled taiko-like low toms, anvil or metal hits and a sub boom on the downbeat.

```pattern
style: trailer-hybrid
card: Cinematic/Drums/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-128
kick      : | 9...'...5'8...'.... |
snare     : | ....'....'9...'.... |
tomLow    : | ....'....'....'..7. |
shaker    : | ..2.'..2.'..2.'..24 |
```

Varies grooveA in 2 steps: a soft kick lands on the 'a' of 2 and the tick is accented on the last 16th, which is the kind of small push that lines up with a picture cut. Everything else stays fixed so the layer build still reads.

```pattern
style: trailer-hybrid
card: Cinematic/Drums/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-128
kick      : | 9...'....'8...'.... |9|
snare     : | ....'....'9...'7.78 |.|
tomLow    : | ....'....'....'.7.. |.|
shaker    : | ..2.'..2.'..2.'.... |.|
crash     : | ....'....'....'.... |9|
```

Holds the half-time frame through beat 3, plays a one-beat snare and low-tom pickup inside the last group, and lands on kick plus crash for the braam. The tick stops in beat 4 so the hit has space.

```pattern
style: trailer-hybrid
card: Cinematic/Drums/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-116
progression: | Dm | Bb | F | C | Dm | Bb | Gm | A |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick      : | 9...'....'8...'.... | 9...'....'8...'.... | 9...'....'8..6'.... | 9...'....'8...'.... | 9...'....'8...'.... | 9...'....'8...'.... | 9...'..5.'8...'.... | 9...'....'8...'.... |
snare     : | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'7.78 | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'...3 | ....'....'..67'8.9. |
tomLow    : | ....'....'....'..7. | ....'....'....'..7. | ....'....'....'..7. | ....'....'....'.6.8 | ....'....'....'..7. | ....'....'....'..7. | ....'....'....'..7. | ....'....'....'.6.8 |
shaker    : | ..2.'..2.'..2.'..2. | ..2.'..2.'..2.'..2. | ..2.'..2.'..2.'..23 | ..2.'..2.'..2.'.... | ..2.'..2.'..2.'..2. | ..2.'..2.'..2.'..2. | ..2.'..2.'..2.'..2. | ..2.'..2.'..2.'.... |
crash     : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
```

Bars 1, 2, 5 and 6 hold the half-time anchor; bar 3 adds a kick on the 'a' of 3 and accents the tick on the last 16th (2 steps); bar 4 puts a snare and low-tom pickup in its last group; bar 7 moves the kick to the 'and' of 2 and adds a ghost snare on the last 16th (2 steps); bar 8 opens into a two-beat snare and low-tom fill that clears the tick under the final hit.

```pattern
style: trailer-hybrid
card: Cinematic/Drums/trailer-hybrid
genre: Cinematic
subgenre: trailer-hybrid
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-116
progression: | F | C | Dm | Bb | F | C | Bb | C |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick      : | 9...'8...'9...'8... | 9...'8...'9...'8... | 9...'8...'9..7'8... | 9...'8...'9...'8... | 9...'8...'9...'8... | 9...'8...'9...'8... | 9.6.'8...'9...'8... | 9...'8...'9...'8... |
snare     : | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'7.78 | ....'....'9...'.... | ....'....'9...'.... | ....'....'9...'.... | ....'....'..67'8.9. |
tomLow    : | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9..5 | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9.8.'....'9... | ....'9...'....'9... |
tomHigh   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.6.. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.6.8 |
hatClosed : | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'.... | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'.... |
```

Chorus lifts over verse8 with a quarter-note low drum under every beat, a crash on bar 1 only, a 16th hat pulse at a higher velocity, and low toms on beats 2 and 4 instead of a single pickup. Bar 3 pushes the kick to the 'a' of 3 and end-accelerates the low tom (2 steps); bar 4 adds a snare and high-tom turnaround in its last group; bar 7 adds a beat-1 kick and a beat-2 low tom (2 steps); bar 8 runs a full two-beat snare and tom fill across the last group.

## 2. epic-ostinato

```pattern
style: epic-ostinato
card: Cinematic/Drums/epic-ostinato
genre: Cinematic
subgenre: epic-ostinato
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-132
kick      : | 9...'8...'9...'8... |
tomLow    : | ..5.'..5.'..5.'..5. |
snare     : | ....'7...'....'7... |
shaker    : | 3.2.'3.2.'3.2.'3.2. |
```

Epic ostinato anchor: kick or low drum on every quarter, floor tom on the 'and' of each beat answering the string cell, a light backbeat on 2 and 4, and a shaker 16th grid. Setup: 24 inch kick or taiko-like bass drum, deep floor toms, tight snare used sparingly.

```pattern
style: epic-ostinato
card: Cinematic/Drums/epic-ostinato
genre: Cinematic
subgenre: epic-ostinato
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-132
kick      : | 9...'8...'9...'8.6. |
tomLow    : | ..5.'..5.'..7.'..5. |
snare     : | ....'7...'....'7... |
shaker    : | 3.2.'3.2.'3.2.'3.2. |
```

Varies grooveA in 2 steps: the low tom is accented on the 'and' of 3 and a kick pickup lands on the 'and' of 4. Both are accents inside the existing cell, not new notes, so the ostinato is still the hook.

```pattern
style: epic-ostinato
card: Cinematic/Drums/epic-ostinato
genre: Cinematic
subgenre: epic-ostinato
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-132
kick      : | 9...'8...'9...'.... |9|
snare     : | ....'7...'....'.... |.|
tomLow    : | ..5.'..5.'..5.'6789 |.|
shaker    : | 3.2.'3.2.'3.2.'.... |.|
crash     : | ....'....'....'.... |9|
```

Keeps the cell through beat 3, then runs 16th floor toms through the last group and lands on kick plus crash with the full section. The shaker clears in the fill so the tom run reads.

## 3. emotional-piano

```pattern
style: emotional-piano
card: Cinematic/Drums/emotional-piano
genre: Cinematic
subgenre: emotional-piano
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
kick      : | 5...'....'4...'.... |
sideStick : | ....'4...'....'4... |
hatClosed : | 3.2.'3.2.'3.2.'3.2. |
```

Sparse piano-cue anchor: felt kick on 1 and 3, side stick on 2 and 4, brushed closed hat 8ths. Setup: felt-beater kick, side stick, brushes, light closed hat; the kit enters after the piano has stated the theme.

```pattern
style: emotional-piano
card: Cinematic/Drums/emotional-piano
genre: Cinematic
subgenre: emotional-piano
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
kick      : | 5...'....'4.3.'.... |
sideStick : | ....'4...'....'4... |
snareGhost: | ....'....'....'..2. |
hatClosed : | 3.2.'3.2.'3.2.'3.2. |
```

Varies grooveA in 2 steps: a soft kick on the 'and' of 3 and a brush ghost on the last 16th. Both stay under velocity 4 so the piano keeps the foreground.

```pattern
style: emotional-piano
card: Cinematic/Drums/emotional-piano
genre: Cinematic
subgenre: emotional-piano
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
kick      : | 5...'....'4...'.... |9|
sideStick : | ....'4...'....'.... |.|
snare     : | ....'....'....'4.45 |.|
hatClosed : | 3.2.'3.2.'3.2.'.... |.|
crash     : | ....'....'....'.... |9|
```

A one-beat soft snare lead-in in the last group, then a landing with the chord. The side stick and hat clear in beat 4 so the piano's cadence stays audible.

## 4. suspense-pulse

```pattern
style: suspense-pulse
card: Cinematic/Drums/suspense-pulse
genre: Cinematic
subgenre: suspense-pulse
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-110
kick      : | 6...'....'....'.... |
snareRim  : | ....'....'5...'.... |
hatClosed : | 4.3.'4.3.'4.3.'4.3. |
```

Suspense anchor: one deep soft kick on beat 1, a rim on beat 3, and a metronomic closed-hat pulse. Setup: rim or side stick, closed hat tick, deep soft kick, with the option of a metal tick instead of the hat.

```pattern
style: suspense-pulse
card: Cinematic/Drums/suspense-pulse
genre: Cinematic
subgenre: suspense-pulse
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-110
kick      : | 6...'....'....'..5. |
snareRim  : | ....'....'5...'...3 |
hatClosed : | 4.3.'4.3.'4.3.'4.3. |
```

Varies grooveA in 2 steps: a second soft kick on the 'and' of 4 and a rim ghost on the last 16th. The pulse itself is untouched, which is the point: the clock keeps running.

```pattern
style: suspense-pulse
card: Cinematic/Drums/suspense-pulse
genre: Cinematic
subgenre: suspense-pulse
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-110
kick      : | 6...'....'....'.... |9|
snareRim  : | ....'....'5...'5678 |.|
hatClosed : | 4.3.'4.3.'4.3.'.... |.|
crash     : | ....'....'....'.... |9|
```

A rim crescendo across the last group is the only fill this style allows; the hat clears under it and the landing is a single hit. In practice the cue is more likely to stop than to fill, and the next bar would be silent.

## 5. action-percussion

```pattern
style: action-percussion
card: Cinematic/Drums/action-percussion
genre: Cinematic
subgenre: action-percussion
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-156
kick      : | 9..7'..8.'9..7'..8. |
snare     : | ....'9...'....'9... |
hatClosed : | 5.5.'5.5.'5.5.'5.5. |
```

Action anchor: syncopated double kick, hard snare on 2 and 4, 16th hat pulse. Setup: double kick, deep snare, taiko-like floor toms, metal anvil and china, close-miked with short room ambience.

```pattern
style: action-percussion
card: Cinematic/Drums/action-percussion
genre: Cinematic
subgenre: action-percussion
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-156
kick      : | 9..7'..8.'9..7'..8. |
snare     : | ...2'9...'....'9..3 |
tomLow    : | ....'....'....'..7. |
hatClosed : | 5.5.'5.5.'5.5.'5.5. |
```

Varies grooveA in 3 steps: a ghost snare on the 'a' of 1, a floor-tom accent on the 'e' of 4 and a ghost snare on the last 16th. This is the accent map shifting toward the cut, not a new groove.

```pattern
style: action-percussion
card: Cinematic/Drums/action-percussion
genre: Cinematic
subgenre: action-percussion
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-156
kick      : | 9..7'..8.'9..7'.... |9|
snare     : | ....'9...'....'9... |.|
tomHigh   : | ....'....'....'6.6. |.|
tomMid    : | ....'....'....'.7.7 |.|
hatClosed : | 5.5.'5.5.'5.5.'.... |.|
crash     : | ....'....'....'.... |9|
```

A 16th tom run through the last group with the snare on beat 4, landing on a unison kick and crash. The hats drop out in beat 4 so the toms sit in front.

## 6. fantasy-orchestral

```pattern
style: fantasy-orchestral
card: Cinematic/Drums/fantasy-orchestral
genre: Cinematic
subgenre: fantasy-orchestral
part: grooveA
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-132
kick      : | 6...'....'.... |
tomLow    : | ....'4...'4... |
hatClosed : | 3.2.'3.2.'3.2. |
```

Waltz colour anchor: soft bass drum or timpani on beat 1, low tom on beats 2 and 3, shaker or closed hat on the 8ths. Setup: timpani or bass drum, low tom, brushes, suspended cymbal and triangle, no backbeat.

```pattern
style: fantasy-orchestral
card: Cinematic/Drums/fantasy-orchestral
genre: Cinematic
subgenre: fantasy-orchestral
part: grooveB
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-132
kick      : | 6...'....'..5. |
tomLow    : | ....'4...'4... |
sideStick : | ....'....'...4 |
hatClosed : | 3.2.'3.2.'3.2. |
```

Varies grooveA in 2 steps: a soft kick on the 'and' of 3 and a side stick on the last 16th, which lightly marks the turn into the next bar. The three-beat frame is unchanged.

```pattern
style: fantasy-orchestral
card: Cinematic/Drums/fantasy-orchestral
genre: Cinematic
subgenre: fantasy-orchestral
part: fill1Bar
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-132
kick      : | 6...'....'.... |9|
tomLow    : | ....'4...'4... |.|
snare     : | ....'....'4.45 |.|
hatClosed : | 3.2.'3.2.'.... |.|
crash     : | ....'....'.... |9|
```

A light snare and roll figure in beat 3 turning into the theme, with a cymbal landing. The low tom keeps beats 2 and 3 so the waltz frame never disappears.

## 7. ambient-score

```pattern
style: ambient-score
card: Cinematic/Drums/ambient-score
genre: Cinematic
subgenre: ambient-score
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 56-72
kick      : | 5...'....'....'.... |
tomLow    : | ....'....'4...'.... |
shaker    : | ..1.'..1.'..1.'..1. |
```

Ambient anchor: one soft kick on beat 1, a low tom on beat 3, and a ghost shaker on the offbeats. Setup: deep soft kick, frame drum or low tom, shaker; no snare backbeat and no hats unless the cue needs a clock.

```pattern
style: ambient-score
card: Cinematic/Drums/ambient-score
genre: Cinematic
subgenre: ambient-score
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 56-72
kick      : | 5...'...3'....'.... |
tomLow    : | ....'....'4...'.... |
snareGhost: | ....'....'....'..1. |
shaker    : | ..1.'..1.'..1.'..1. |
```

Varies grooveA in 2 steps: a ghost kick on the 'and' of 2 and a brush ghost on the last 16th. At this tempo the two hits are the whole event of the bar.

```pattern
style: ambient-score
card: Cinematic/Drums/ambient-score
genre: Cinematic
subgenre: ambient-score
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 56-72
kick      : | 5...'....'....'.... |9|
tomLow    : | ....'....'4...'.... |.|
snareGhost: | ....'....'....'..1. |.|
shaker    : | ..1.'..1.'..1.'.... |.|
```

No fill: the last group simply thins to a ghost and a single low landing. Ambient cues usually change texture instead of filling, and the next bar may be silent.

## 8. western-score

```pattern
style: western-score
card: Cinematic/Drums/western-score
genre: Cinematic
subgenre: western-score
part: grooveA
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-104
kick      : | 8.....'7..... |
snareRim  : | ..5...'..5... |
tomLow    : | ....5.'....5. |
hatClosed : | 3.2.3.'3.2.3. |
```

Western lope anchor: bass drum on the heavy first dotted quarter, rim on the light 8ths, low tom on the last 16th of each group so the next bar leans in. Setup: bass drum or timpani, rim or snare, low tom, whip or anvil; no hi-hat and no modern cymbal work.

```pattern
style: western-score
card: Cinematic/Drums/western-score
genre: Cinematic
subgenre: western-score
part: grooveB
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-104
kick      : | 8.....'7...6. |
snareRim  : | ..5...'..5..4 |
tomLow    : | ....5.'....5. |
hatClosed : | 3.2.3.'3.2.3. |
```

Varies grooveA in 2 steps: a kick pickup on the fifth 16th of the second group and a rim on the last 16th. The pickup is what makes the lope limp into the next bar.

```pattern
style: western-score
card: Cinematic/Drums/western-score
genre: Cinematic
subgenre: western-score
part: fill1Bar
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 84-104
kick      : | 8.....'7..... |9|
snareRim  : | ..5...'..5... |.|
snare     : | ......'4.5678 |.|
tomLow    : | ....5.'....5. |.|
hatClosed : | 3.2.3.'...... |.|
crash     : | ......'...... |9|
```

A snare run through the second group with a whip accent on the landing, while the heavy first beat and the low tom keep the lope. The hats clear in the second group so the run reads.
