# Rock / Percussion: Pattern Figures

Structure-only idiomatic session-percussion figures for all ten Rock styles. Lanes name the real instruments of each line-up; strokes are open, slap, muted or shake as noted. Real timing and velocity come from recordings (see `_datasets/`), not from these blocks.

```pattern
style: classic-rock
card: Rock/Percussion/classic-rock
genre: Rock
subgenre: classic-rock
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
tambourine  : | 6.5.'6.6.'5.6.'6.7. |
cowbell     : | 7...'....'6...'.... |
congaOpen   : | ....'6...'....'7... |
congaSlap   : | ....'....'....'..6. |
```
Tambourine shakes straight 8ths with the strong accents on beats 2 and 4; cowbell marks beat 1 and beat 3; the conga plays open tones on 2 and 4 with a slap on the 'and' of 4.

```pattern
style: classic-rock
card: Rock/Percussion/classic-rock
genre: Rock
subgenre: classic-rock
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
tambourine  : | 6.5.'6.6.'5.6.'7.8. |
cowbell     : | 7...'..6.'6...'.... |
congaOpen   : | ....'6...'....'7... |
congaSlap   : | ....'....'....'..6. |
```
Varies grooveA in 3 steps: tambourine lifts the last two 8ths, cowbell adds a push on the 'and' of 2, and the congas keep their open tones and slap.

```pattern
style: classic-rock
card: Rock/Percussion/classic-rock
genre: Rock
subgenre: classic-rock
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
tambourine  : | 6.5.'6.6.'5.6.'5678 | 9 |
cowbell     : | 7...'....'6...'6.7. | . |
congaOpen   : | 7...'...6'....'7... | 9 |
congaSlap   : | ....'....'..6.'6.7. | . |
```
One-bar fill plus landing: tambourine rolls 16ths through beat 4, cowbell adds beat 4 and the 'and' of 4, congas open on 1 and the 'a' of 2, add slaps on the 'and' of 3 and the 'and' of 4, and land together on the open tone.

```pattern
style: classic-rock
card: Rock/Percussion/classic-rock
genre: Rock
subgenre: classic-rock
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-124
progression: | Em | C | G | D | Em | C | Am | B7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
tambourine  : | 6.5.'6.6.'5.6.'6.7. | 6.5.'6.6.'5.6.'6.7. | 6.5.'6.6.'5.6.'8.7. | 6.5.'6.6.'5.6.'5678 | 6.5.'6.6.'5.6.'6.7. | 6.5.'6.6.'5.6.'6.7. | 6.5.'6.6.'7.6.'6.7. | 6.5.'6.6.'7898'9999 |
cowbell     : | 7...'....'6...'.... | 7...'....'6...'.... | 7...'..6.'6...'.... | 7...'....'6...'..8. | 7...'....'6...'.... | 7...'....'6...'.... | 7...'....'6...'..7. | 7...'..6.'6.7.'8.8. |
congaOpen   : | ....'6...'....'7... | ....'6...'....'7... | ....'6...'....'7... | ....'6...'....'7..8 | ....'6...'....'7... | ....'6...'....'7... | ....'6...'....'7... | 7...'..6.'7..6'8.8. |
congaSlap   : | ....'....'....'..6. | ....'....'....'..6. | ....'....'..6.'..6. | ....'....'....'6.8. | ....'....'....'..6. | ....'....'....'..6. | ..6.'....'....'..6. | ..6.'..6.'..6.'6868 |
```
Bars 1, 2, 5 and 6 hold the tambourine 8ths, cowbell downbeats and conga open tones. Bar 3 lifts the tambourine accent on beat 4, adds a cowbell push on the 'and' of 2 and a conga slap on the 'and' of 3 (3 steps). Bar 4 rolls the tambourine through beat 4, adds a cowbell accent on the 'and' of 4, a conga open tone on the 'a' of 4 and a conga slap on beat 4 (all in the last group). Bar 7 lifts the tambourine on beat 3, adds a cowbell push on the 'and' of 4 and adds a conga slap on the 'and' of 1 (3 steps). Bar 8 rolls 16ths through the last two beats, doubles the cowbell and fills the congas with open tones and slaps, bigger than bar 4.

```pattern
style: classic-rock
card: Rock/Percussion/classic-rock
genre: Rock
subgenre: classic-rock
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-124
progression: | G | D | Em | C | G | D | C | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
tambourine  : | 7.7.'7.7.'7.7.'7.8. | 7.7.'7.7.'7.7.'7.8. | 7.7.'7.7.'7.7.'8.9. | 7.7.'7.7.'7.7.'7899 | 7.7.'7.7.'7.7.'7.8. | 7.7.'7.7.'7.7.'7.8. | 7.7.'7.7.'8.7.'7.8. | 7.7.'7.7.'7898'9999 |
cowbell     : | 8...'..7.'7...'.... | 8...'..7.'7...'.... | 8...'..7.'7...'8... | 8...'..7.'7...'..9. | 8...'..7.'7...'.... | 8...'..7.'7...'.... | 8...'..7.'7...'..7. | 8...'..7.'7.8.'9.9. |
congaOpen   : | ....'7...'....'8... | ....'7...'....'8... | ....'7...'....'8... | ....'7...'....'8..9 | ....'7...'....'8... | ....'7...'....'8... | ....'7...'..8.'8... | 8...'..7.'7.8.'9.9. |
congaSlap   : | ....'..7.'....'..8. | ....'..7.'....'..8. | ..7.'..7.'....'..8. | ....'..7.'....'7.9. | ....'..7.'....'..8. | ....'..7.'....'..8. | ....'..7.'....'..8. | ..7.'..7.'..8.'9.9. |
```
Chorus lifts the tambourine to a brighter 8th shake with an accent on the 'and' of 4 and adds cowbell and conga offbeats. Bar 3 adds a conga slap on the 'and' of 1 and lifts the tambourine on beat 4 and on the 'and' of 4 (3 steps). Bar 4 rolls the tambourine, adds a cowbell accent on the 'and' of 4, an open tone on the 'a' of 4 and slaps on beat 4 and the 'and' of 4 (last group only). Bar 7 lifts the tambourine on beat 3, adds a cowbell hit on the 'and' of 4 and a conga open tone on the 'and' of 3 (3 steps). Bar 8 doubles the tambourine into 16ths through beats 3-4, doubles the cowbell and closes with a run of conga slaps, a bigger lift than bar 4.

```pattern
style: hard-rock
card: Rock/Percussion/hard-rock
genre: Rock
subgenre: hard-rock
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
tambourine  : | 6.7.'6.7.'6.7.'7.8. |
cowbell     : | 8...'..6.'7...'.... |
```
Tambourine drives straight 8ths with backbeat weight on 2 and 4; cowbell accents the riff on beat 1, the 'and' of 2 and beat 3.

```pattern
style: hard-rock
card: Rock/Percussion/hard-rock
genre: Rock
subgenre: hard-rock
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
tambourine  : | 6.7.'6.7.'6.7.'8.8. |
cowbell     : | 8...'..6.'7..6'.... |
```
Varies grooveA in 2 steps: tambourine lifts beat 4 and the cowbell answers the riff with an extra hit on the 'a' of 3.

```pattern
style: hard-rock
card: Rock/Percussion/hard-rock
genre: Rock
subgenre: hard-rock
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
tambourine  : | 6.7.'6.7.'6.7.'6789 | 9 |
cowbell     : | 8...'..6.'7.6.'7.8. | . |
```
One-bar fill plus landing: tambourine rolls 16ths through beat 4, cowbell adds 8ths through beat 4 and both land on the final accent.

```pattern
style: garage-rock
card: Rock/Percussion/garage-rock
genre: Rock
subgenre: garage-rock
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
tambourine  : | 6.5.'6.6.'5.6.'6.7. |
shaker      : | 4.3.'4.4.'3.4.'4.5. |
```
Tambourine carries the 8ths and the backbeat accent; shaker adds a soft 8th layer underneath, both played loose against the kit.

```pattern
style: garage-rock
card: Rock/Percussion/garage-rock
genre: Rock
subgenre: garage-rock
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
tambourine  : | 6.5.'6.6.'5.6.'7.7. |
shaker      : | 4.3.'4.4.'3.4.'4.6. |
```
Varies grooveA in 2 steps: tambourine lifts beat 4 and the shaker swells on the 'and' of 4, so the bar pushes into the next.

```pattern
style: garage-rock
card: Rock/Percussion/garage-rock
genre: Rock
subgenre: garage-rock
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
tambourine  : | 6.5.'6.6.'5.6.'5678 | 9 |
shaker      : | 4.3.'4.4.'3.4.'4567 | . |
```
One-bar fill plus landing: tambourine rolls 16ths through beat 4, shaker follows with a short crescendo and both stop on the landing.

```pattern
style: punk
card: Rock/Percussion/punk
genre: Rock
subgenre: punk
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
tambourine  : | 7.6.'7.7.'6.7.'7.8. |
clap        : | ....'8...'....'8... |
```
Tambourine rides unbroken 8ths at speed with the accent on the backbeat; two- or three-voice claps mark beats 2 and 4.

```pattern
style: punk
card: Rock/Percussion/punk
genre: Rock
subgenre: punk
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
tambourine  : | 7.6.'7.7.'7.7.'7.8. |
clap        : | ....'8...'....'8..8 |
```
Varies grooveA in 2 steps: tambourine lifts beat 3 and the clap adds a pickup on the 'and' of 4 into the chorus.

```pattern
style: punk
card: Rock/Percussion/punk
genre: Rock
subgenre: punk
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
tambourine  : | 7.6.'7.7.'7.7.'7899 | 9 |
clap        : | ....'8...'....'8888 | . |
```
One-bar fill plus landing: tambourine rolls 16ths through beat 4 and the claps double into 8ths, both stopped by the landing.

```pattern
style: pop-punk
card: Rock/Percussion/pop-punk
genre: Rock
subgenre: pop-punk
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 156-184
tambourine  : | 7.7.'7.7.'7.7.'7.8. |
clap        : | ....'8...'....'8... |
```
Bright tambourine 8ths with a lift on the 'and' of 4; claps on 2 and 4, tuned tight to the snare.

```pattern
style: pop-punk
card: Rock/Percussion/pop-punk
genre: Rock
subgenre: pop-punk
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 156-184
tambourine  : | 7.7.'7.7.'7.7.'8.9. |
clap        : | ....'8...'....'8.8. |
```
Varies grooveA in 3 steps: tambourine lifts the last two 8ths and the clap adds a ghost on the 'e' of 4, pushing into the chorus.

```pattern
style: pop-punk
card: Rock/Percussion/pop-punk
genre: Rock
subgenre: pop-punk
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 156-184
tambourine  : | 7.7.'7.7.'7.7.'7899 | 9 |
clap        : | ....'8...'....'8888 | . |
```
One-bar fill plus landing: tambourine rolls 16ths through beat 4, claps double into 8ths and everything stops on the landing.

```pattern
style: grunge
card: Rock/Percussion/grunge
genre: Rock
subgenre: grunge
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-132
tambourine  : | 5.4.'6.5.'4.6.'5.7. |
shaker      : | 3.3.'4.3.'3.4.'3.5. |
```
Loose tambourine 8ths with uneven accents and a soft shaker 8th layer, both sitting behind the snare rather than on it.

```pattern
style: grunge
card: Rock/Percussion/grunge
genre: Rock
subgenre: grunge
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-132
tambourine  : | 5.4.'6.5.'4.6.'6.7. |
shaker      : | 3.3.'4.3.'3.4.'4.5. |
```
Varies grooveA in 2 steps: tambourine and shaker both lift beat 4, dragging the bar late into the next.

```pattern
style: grunge
card: Rock/Percussion/grunge
genre: Rock
subgenre: grunge
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-132
tambourine  : | 5.4.'6.5.'4.6.'5678 | 9 |
shaker      : | 3.3.'4.3.'3.4.'3567 | . |
```
One-bar fill plus landing: tambourine rolls 16ths through beat 4, shaker swells beneath it and both cut on the landing.

```pattern
style: alt-indie-rock
card: Rock/Percussion/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 116-152
tambourine  : | 6.5.'5.5.'6.5.'5.6. |
shaker      : | 3.4.'3.3.'4.3.'3.4. |
```
Dry tambourine 8ths with light, even accents and a quiet 8th shaker; neither instrument fills the gaps between the kit hits.

```pattern
style: alt-indie-rock
card: Rock/Percussion/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 116-152
tambourine  : | 6.5.'5.5.'6.5.'5.7. |
shaker      : | 3.4.'3.3.'4.3.'4.4. |
```
Varies grooveA in 2 steps: tambourine lifts the 'and' of 4 and the shaker accents beat 4, a small push into the next bar.

```pattern
style: alt-indie-rock
card: Rock/Percussion/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 116-152
tambourine  : | 6.5.'5.5.'6.5.'5678 | 9 |
shaker      : | 3.4.'3.3.'4.3.'3456 | . |
```
One-bar fill plus landing: tambourine rolls 16ths through beat 4 and the shaker steps up with it, both ending on the landing.

```pattern
style: halftime-rock
card: Rock/Percussion/halftime-rock
genre: Rock
subgenre: halftime-rock
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-88
tambourine  : | 7...'....'6...'..7. |
shaker      : | 3.4.'3.3.'3.4.'3.4. |
```
Half-time tambourine on 1, 3 and the 'and' of 4; shaker keeps a slow 8th pulse, leaving the space between hits open.

```pattern
style: halftime-rock
card: Rock/Percussion/halftime-rock
genre: Rock
subgenre: halftime-rock
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-88
tambourine  : | 7...'...4'6...'..7. |
shaker      : | 3.4.'3.3.'4.4.'3.4. |
```
Varies grooveA in 2 steps: tambourine adds a ghost on the 'a' of 2 and the shaker accents beat 3, thickening the slow pulse.

```pattern
style: halftime-rock
card: Rock/Percussion/halftime-rock
genre: Rock
subgenre: halftime-rock
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-88
tambourine  : | 7...'....'6...'5678 | 9 |
shaker      : | 3.4.'3.3.'3.4.'3456 | . |
```
One-bar fill plus landing: tambourine rolls 16ths through beat 4, shaker climbs beneath it and both stop dead on the landing.

```pattern
style: southern-rock
card: Rock/Percussion/southern-rock
genre: Rock
subgenre: southern-rock
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
tambourine  : | 6.6.'5.7.'6.6.'5.7. |
cowbell     : | 7...'....'..6.'.... |
congaOpen   : | ....'6...'....'7... |
```
Swampy tambourine 8ths with a late accent; cowbell on beat 1 and the 'and' of 3; conga open tones on 2 and 4 under the two guitars.

```pattern
style: southern-rock
card: Rock/Percussion/southern-rock
genre: Rock
subgenre: southern-rock
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
tambourine  : | 6.6.'5.7.'6.6.'6.7. |
cowbell     : | 7...'....'6...'.... |
congaOpen   : | ....'6...'....'7... |
```
Varies grooveA in 3 steps: tambourine lifts beat 4, the cowbell moves from the 'and' of 3 to beat 3, and the conga keeps its open tones.

```pattern
style: southern-rock
card: Rock/Percussion/southern-rock
genre: Rock
subgenre: southern-rock
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
tambourine  : | 6.6.'5.7.'6.6.'5678 | 9 |
cowbell     : | 7...'....'6...'6.7. | . |
congaOpen   : | 7...'..6.'6.6.'7868 | 9 |
```
One-bar fill plus landing: tambourine rolls the last beat, cowbell adds beat 4 and the 'and' of 4, and the conga moves through open tones and heel strokes before the landing.

```pattern
style: post-rock
card: Rock/Percussion/post-rock
genre: Rock
subgenre: post-rock
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-124
shaker      : | 3.3.'3.4.'3.3.'4.3. |
tambourine  : | 5...'....'4...'.... |
```
Shaker carries a quiet 8th pulse; tambourine enters only on beat 1 and beat 3, so the groove grows by adding layers, not by adding volume.

```pattern
style: post-rock
card: Rock/Percussion/post-rock
genre: Rock
subgenre: post-rock
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-124
shaker      : | 3.3.'3.4.'3.3.'4.4. |
tambourine  : | 5...'..4.'4...'..4. |
```
Varies grooveA in 3 steps: shaker lifts the 'and' of 4, tambourine adds a ghost on the 'and' of 2 and another on the 'and' of 4, opening the build.

```pattern
style: post-rock
card: Rock/Percussion/post-rock
genre: Rock
subgenre: post-rock
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-124
shaker      : | 3.4.'3.4.'4.5.'6789 | 9 |
tambourine  : | 5...'....'4...'5678 | . |
```
One-bar fill plus landing: shaker climbs through 16ths to the landing while tambourine rolls the last beat, the crest of a long build.
