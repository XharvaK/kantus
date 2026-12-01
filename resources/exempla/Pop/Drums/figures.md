# Pop / Drums: Pattern Figures

Structure-only idiomatic drum figures for all ten Pop styles. Real timing and velocity curves are measured separately from real-player recordings (see `_datasets/`).

## 1. modern-pop (Kantus id: `pop`)

```pattern
style: pop
card: Pop/Drums/modern-pop
genre: Pop
subgenre: modern-pop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
kick      : | 8...'...6'..7.'.... |
snare     : | ....'8...'....'8... |
hatClosed : | 6.4.'6.4.'6.4.'6... |
hatOpen   : | ....'....'....'..5. |
```
Main 1-bar modern pop groove with beat-1 and syncopated 'a'-of-2 / 'and'-of-3 kick, crisp 2-and-4 backbeat, steady 8th closed hats, and an open-hat lift on the 'and' of 4.

```pattern
style: pop
card: Pop/Drums/modern-pop
genre: Pop
subgenre: modern-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
kick      : | 8...'...6'..7.'...5 |
snare     : | ....'8...'....'8... |
hatClosed : | 6.4.'6.4.'6.4.'6.4. |
hatOpen   : | ....'....'....'.... |
```
Varies grooveA in 2 steps: closes the 'and' of 4 hat and adds a 16th-note kick pickup on the 'a' of 4.

```pattern
style: pop
card: Pop/Drums/modern-pop
genre: Pop
subgenre: modern-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
kick      : | 8...'...6'..7.'.... |9|
snare     : | ....'8...'....'7.78 |.|
tomHigh   : | ....'....'....'.6.. |.|
hatClosed : | 6.4.'6.4.'6.4.'.... |.|
crash     : | ....'....'....'.... |9|
```
Holds the groove through beat 3, plays a tight 1-beat snare/tom pickup in beat 4, and lands on kick plus crash.

```pattern
style: pop
card: Pop/Drums/modern-pop
genre: Pop
subgenre: modern-pop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
kick      : | 8...'...6'..7.'.... | 8...'...6'..7.'.... | 8...'...6'..7.'...5 | 8...'...6'..7.'.... | 8...'...6'..7.'.... | 8...'...6'..7.'.... | 8..5'...6'..7.'.... | 8...'....'7...'.... |
snare     : | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7.67 | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'..67'8.78 |
tomHigh   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.6.. |
hatClosed : | 5.3.'5.3.'5.3.'5.3. | 5.3.'5.3.'5.3.'5.3. | 5.3.'5.3.'5.3.'5... | 5.3.'5.3.'5.3.'.... | 5.3.'5.3.'5.3.'5.3. | 5.3.'5.3.'5.3.'5.3. | 5.3.'5.3.'5.3.'5.3. | 5.3.'5.3.'....'.... |
hatOpen   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'..5. | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
```
Bars 1, 2, 5, and 6 anchor the tight verse pocket; bar 3 adds an open-hat lift on the 'and' of 4 and a kick pickup on the 'a' of 4; bar 4 adds a 1-beat snare pickup; bar 7 adds a kick anticipation on the 'a' of 1; bar 8 opens into a 2-beat snare-and-tom fill into the chorus.

```pattern
style: pop
card: Pop/Drums/modern-pop
genre: Pop
subgenre: modern-pop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | C | G | Am | F | C | G | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash     : | 9...'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... |
kick      : | 9...'...7'8.7.'.... | 9...'...7'8.7.'.... | 9...'...7'8.7.'...6 | 9...'...7'8.7.'.... | 9...'...7'8.7.'.... | 9...'...7'8.7.'.... | 9...'7..7'8.7.'.... | 9...'....'8...'8... |
snare     : | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9.78 | ....'9...'....'9... | ....'9...'....'9... | ....'9...'....'9... | ....'9...'7.7.'8... |
tomHigh   : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'.6.6'.... |
tomLow    : | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.789 |
hatClosed : | .353'6353'6353'63.. | 6353'6353'6353'63.. | 6353'6353'6353'63.. | 6353'6353'6353'.... | 6353'6353'6353'63.. | 6353'6353'6353'63.. | .353'6353'6353'63.. | 6353'6353'....'.... |
hatOpen   : | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'.... | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'..6. | ....'....'....'.... |
```
Chorus lifts over verse8 with a bar-1 crash, louder kick/snare backbeat, driving 16th-note closed hats with open-hat 'and'-of-4 barks, and beat-3 kick anchor; bar 3 adds a beat-4 kick pickup, bar 4 adds a 1-beat snare turnaround in its last group, bar 7 adds a beat-2 kick, and bar 8 launches a 2-beat snare-and-tom fill.

## 2. 80s-pop

```pattern
style: 80s-pop
card: Pop/Drums/80s-pop
genre: Pop
subgenre: 80s-pop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
kick      : | 8...'....'8.7.'.... |
snare     : | ....'9...'....'9... |
hatClosed : | 6353'6353'6353'6353 |
```
Classic 80s pop 1-bar groove with driving 16th closed hi-hats, commanding gated-style snare on 2 and 4, and kick on 1, 3, and the 'and' of 3.

```pattern
style: 80s-pop
card: Pop/Drums/80s-pop
genre: Pop
subgenre: 80s-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
kick      : | 8...'...6'8.7.'.... |
snare     : | ....'9...'....'9... |
hatClosed : | 6353'6353'6353'63.. |
hatOpen   : | ....'....'....'..6. |
```
Varies grooveA in 3 steps: adds a kick anticipation on the 'a' of 2 and opens the hi-hat on the 'and' of 4 (closing step 15/16 closed hat).

```pattern
style: 80s-pop
card: Pop/Drums/80s-pop
genre: Pop
subgenre: 80s-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
kick      : | 8...'....'....'.... |9|
snare     : | ....'9...'8.8.'.... |.|
tomHigh   : | ....'....'.7.7'.... |.|
tomMid    : | ....'....'....'7.7. |.|
tomLow    : | ....'....'....'.7.8 |.|
hatClosed : | 6353'6353'....'.... |.|
crash     : | ....'....'....'.... |9|
```
Signature 80s descending 2-beat tom cascade across snare, high, mid, and floor toms landing on kick and crash.

## 3. dance-pop

```pattern
style: dance-pop
card: Pop/Drums/dance-pop
genre: Pop
subgenre: dance-pop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
kick      : | 9...'8...'9...'8... |
snare     : | ....'8...'....'8... |
hatClosed : | 4...'4...'4...'4... |
hatOpen   : | ..6.'..6.'..6.'..6. |
```
Four-on-the-floor dance-pop groove with quarter-note kicks, crisp backbeat snares, and bright offbeat open hi-hats.

```pattern
style: dance-pop
card: Pop/Drums/dance-pop
genre: Pop
subgenre: dance-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
kick      : | 9...'8...'9...'8..6 |
snare     : | ....'8...'....'8... |
hatClosed : | 4..3'4...'4..3'4... |
hatOpen   : | ..6.'..6.'..6.'..6. |
```
Varies grooveA in 3 steps: adds two subtle closed-hat 16th skips ('a' of 1 and 'a' of 3) and a kick pickup on the 'a' of 4.

```pattern
style: dance-pop
card: Pop/Drums/dance-pop
genre: Pop
subgenre: dance-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
kick      : | 9...'8...'9...'.... |9|
snare     : | ....'8.6.'7.7.'7889 |.|
hatOpen   : | ..6.'....'....'.... |.|
crash     : | ....'....'....'.... |9|
```
Club-pop escalating snare build across beats 3 and 4 with beat-4 kick drop-out before landing on beat-1 kick and crash.

## 4. synth-pop

```pattern
style: synth-pop
card: Pop/Drums/synth-pop
genre: Pop
subgenre: synth-pop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-124
kick      : | 8...'....'8...'.... |
snare     : | ....'8...'....'8... |
hatClosed : | 5353'5353'5353'5353 |
```
Clean, clockwork synth-pop groove with straight 1-and-3 kick, crisp 2-and-4 snare, and crisp sequenced 16th closed hi-hats.

```pattern
style: synth-pop
card: Pop/Drums/synth-pop
genre: Pop
subgenre: synth-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-124
kick      : | 8...'..6.'8...'.... |
snare     : | ....'8...'....'8..5 |
hatClosed : | 5353'5353'5353'5353 |
```
Varies grooveA in 2 steps: adds a kick on the 'and' of 2 and a crisp snare pickup on the 'a' of 4.

```pattern
style: synth-pop
card: Pop/Drums/synth-pop
genre: Pop
subgenre: synth-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-124
kick      : | 8...'....'8...'.... |9|
snare     : | ....'8...'....'8... |.|
tomHigh   : | ....'....'....'.6.. |.|
tomMid    : | ....'....'....'..7. |.|
tomLow    : | ....'....'....'...8 |.|
hatClosed : | 5353'5353'5353'.... |.|
crash     : | ....'....'....'.... |9|
```
Minimal 1-beat electronic tom cascade on beat 4 landing cleanly on kick and crash.

## 5. indie-pop

```pattern
style: indie-pop
card: Pop/Drums/indie-pop
genre: Pop
subgenre: indie-pop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-136
kick      : | 8...'..6.'8...'.... |
snare     : | ....'8...'....'8... |
hatClosed : | 6.4.'6.4.'6.4.'6.4. |
```
Upbeat, dry indie-pop groove with buoyant kick on 1, 'and' of 2, and 3, punchy snare backbeat, and crisp 8th-note closed hats.

```pattern
style: indie-pop
card: Pop/Drums/indie-pop
genre: Pop
subgenre: indie-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-136
kick      : | 8...'..6.'8.6.'.... |
snare     : | ....'8...'....'8... |
hatClosed : | 6.4.'6.4.'6.4.'6... |
hatOpen   : | ....'....'....'..6. |
```
Varies grooveA in 2 steps: adds an extra kick on the 'and' of 3 and opens the hi-hat on the 'and' of 4.

```pattern
style: indie-pop
card: Pop/Drums/indie-pop
genre: Pop
subgenre: indie-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-136
kick      : | 8...'..6.'8...'.... |9|
snare     : | ....'8...'..7.'7.78 |.|
tomLow    : | ....'....'8...'.... |.|
hatClosed : | 6.4.'6.4.'....'.... |.|
crash     : | ....'....'....'.... |9|
```
Punchy 2-beat floor-tom and snare fill driving cleanly into the chorus downbeat.

## 6. acoustic-pop

```pattern
style: acoustic-pop
card: Pop/Drums/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
kick      : | 6...'..5.'6...'.... |
sideStick : | ....'6...'....'6... |
hatClosed : | 4.3.'4.3.'4.3.'4.3. |
```
Warm, understated acoustic-pop verse groove with cross-stick on 2 and 4, soft kick pocket, and light 8th closed hats.

```pattern
style: acoustic-pop
card: Pop/Drums/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
kick      : | 6...'..5.'6.4.'.... |
sideStick : | ....'6...'....'6... |
snareGhost: | ....'....'....'..2. |
hatClosed : | 4.3.'4.3.'4.3.'4... |
```
Varies grooveA in 2 steps: adds a gentle kick on the 'and' of 3 and replaces the final hat 8th with a soft snare ghost pickup on the 'and' of 4.

```pattern
style: acoustic-pop
card: Pop/Drums/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
kick      : | 6...'..5.'6...'.... |7|
sideStick : | ....'6...'....'.... |.|
snare     : | ....'....'....'5.56 |.|
tomMid    : | ....'....'....'.4.. |.|
hatClosed : | 4.3.'4.3.'4.3.'.... |.|
crash     : | ....'....'....'.... |7|
```
Gentle 1-beat snare and mid-tom lead-in transitioning smoothly from sideStick into a chorus crash.

## 7. power-ballad

```pattern
style: power-ballad
card: Pop/Drums/power-ballad
genre: Pop
subgenre: power-ballad
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
kick      : | 8...'....'..6.'.... |
snare     : | ....'9...'....'9... |
hatClosed : | 6.4.'6.4.'6.4.'6.4. |
```
Power-ballad verse groove: kick on 1 and the 'and' of 3, snare on 2 and 4, closed hats in straight 8ths. The wide spread between the kick and the backbeat is the style; the chorus keeps the same 2-and-4 backbeat and opens the hats and cymbals for weight.

```pattern
style: power-ballad
card: Pop/Drums/power-ballad
genre: Pop
subgenre: power-ballad
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
kick      : | 8...'....'8.6.'.... |
snare     : | ....'9...'....'9... |
hatClosed : | 6.4.'6.4.'6.4.'6... |
hatOpen   : | ....'....'....'..6. |
```
Varies grooveA in 2 steps: adds a beat-3 kick before the 'and' of 3 and swells an open hi-hat on the 'and' of 4.

```pattern
style: power-ballad
card: Pop/Drums/power-ballad
genre: Pop
subgenre: power-ballad
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
kick      : | 8...'....'....'.... |9|
snare     : | ....'9...'7.7.'.... |.|
tomHigh   : | ....'....'..78'.... |.|
tomMid    : | ....'....'....'8.7. |.|
tomLow    : | ....'....'....'..89 |.|
hatClosed : | 6.4.'6.4.'....'.... |.|
crash     : | ....'....'....'.... |9|
```
Slow, dramatic 2-beat arena tom descent with spacious 8th/16th phrasing crashing heavily into bar 1.

## 8. k-pop

```pattern
style: k-pop
card: Pop/Drums/k-pop
genre: Pop
subgenre: k-pop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
kick      : | 9...'...7'..8.'.... |
snare     : | ....'8...'....'8... |
hatClosed : | 5353'5.5.'5353'5... |
hatOpen   : | ....'....'....'..6. |
```
Razor-sharp modern K-pop groove combining tight 16th/8th alternating closed hats, punchy syncopated kick, crisp snare backbeat, and an open-hat snap on the 'and' of 4.

```pattern
style: k-pop
card: Pop/Drums/k-pop
genre: Pop
subgenre: k-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
kick      : | 9...'...7'..8.'..6. |
snare     : | ....'8...'....'8... |
hatClosed : | 5353'5.5.'5353'5... |
hatOpen   : | ....'....'....'.... |
```
Varies grooveA in 1 step: swaps the 'and'-of-4 open hat for a punchy syncopated kick anticipation on the 'and' of 4.

```pattern
style: k-pop
card: Pop/Drums/k-pop
genre: Pop
subgenre: k-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
kick      : | 9...'...7'8...'.... |9|
snare     : | ....'8...'..88'.... |.|
hatClosed : | 5353'5.5.'....'.... |.|
crash     : | ....'....'....'.... |9|
```
Tight K-pop snare double on the 'and-a' of 3 followed by a dramatic full beat-4 silence before exploding into the chorus drop.

## 9. j-pop

```pattern
style: j-pop
card: Pop/Drums/j-pop
genre: Pop
subgenre: j-pop
part: grooveA
same_as: Pop/Drums/indie-pop
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
kick      : | 8...'..6.'8.7.'.... |
snare     : | ....'8...'....'8... |
hatClosed : | 6.4.'6.4.'6.4.'6.4. |```
Brisk, forward-driving J-pop groove with agile double-kick push on 3-'and' and bright crisp 8th closed hi-hats. Both styles share the same core backbeat or stroke skeleton; tempo, accent and fill vocabulary carry the style difference.

```pattern
style: j-pop
card: Pop/Drums/j-pop
genre: Pop
subgenre: j-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
kick      : | 8...'..6.'8.7.'...6 |
snare     : | ....'8...'....'8... |
hatClosed : | 6.4.'6.4.'6.4.'6... |
hatOpen   : | ....'....'....'..6. |
```
Varies grooveA in 2 steps: lifts the 'and' of 4 with an open hat and adds a brisk kick pickup on the 'a' of 4.

```pattern
style: j-pop
card: Pop/Drums/j-pop
genre: Pop
subgenre: j-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
kick      : | 8...'..6.'....'.... |9|
snare     : | ....'8...'7.7.'8... |.|
tomHigh   : | ....'....'.6.6'.... |.|
tomMid    : | ....'....'....'.7.. |.|
tomLow    : | ....'....'....'..89 |.|
hatClosed : | 6.4.'6.4.'....'.... |.|
crash     : | ....'....'....'.... |9|
```
Articulate, high-energy 2-beat J-pop linear snare-and-tom cascade launching into the Sabi (chorus) crash.

## 10. city-pop

```pattern
style: city-pop
card: Pop/Drums/city-pop
genre: Pop
subgenre: city-pop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
kick      : | 8...'...6'8...'.... |
snare     : | ....'8...'....'8... |
hatClosed : | 6353'6353'6353'63.. |
hatOpen   : | ....'....'....'..6. |
```
Glossy Tokyo studio city-pop groove with articulate 16th-note closed hats, syncopated kick on the 'a' of 2 into beat 3, dry snappy backbeat, and crisp open-hat bark on the 'and' of 4.

```pattern
style: city-pop
card: Pop/Drums/city-pop
genre: Pop
subgenre: city-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
kick      : | 8...'...6'8.6.'.... |
snare     : | ....'8...'....'8... |
snareGhost: | ...2'....'....'.... |
hatClosed : | 635.'6353'6353'63.. |
hatOpen   : | ....'....'....'..6. |
```
Varies grooveA in 2 steps: inserts a subtle snare ghost on the 'a' of 1 (clearing that hat step to keep two hands) and adds an extra kick on the 'and' of 3.

```pattern
style: city-pop
card: Pop/Drums/city-pop
genre: Pop
subgenre: city-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
kick      : | 8...'...6'8...'.... |9|
snare     : | ....'8...'..7.'7... |.|
tomHigh   : | ....'....'...6'.6.. |.|
tomMid    : | ....'....'....'..7. |.|
tomLow    : | ....'....'....'...8 |.|
hatClosed : | 6353'6353'63..'.... |.|
crash     : | ....'....'....'.... |9|
```
Wait-free clean 2-beat studio snare-and-tom turnaround resolving on beat-1 kick and crash.
