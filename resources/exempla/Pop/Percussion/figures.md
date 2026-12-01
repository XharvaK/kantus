# Pop / Percussion: Pattern Figures

Structure-only idiomatic percussion figures for all ten Pop styles, in 4/4 with 16th-note steps and 4+4+4+4 grouping. Real timing and velocity curves are measured separately from real-player performances (see `_datasets/`); these blocks carry rhythm, density and register only.

Percussion lanes use one character per 16th step: `.` rest, 1-3 ghost, 4-6 normal, 7-9 accent. Groups are separated by `'` and bars by `|`.

## 1. modern-pop

```pattern
style: modern-pop
card: Pop/Percussion/modern-pop
genre: Pop
subgenre: modern-pop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
tambourine : | 4.5.'7.5.'4.5.'7.5. |
shaker     : | 3434'3434'3434'3434 |
clap       : | ....'7...'....'7... |
congaOpen  : | 6...'....'..5.'.... |
congaSlap  : | ....'....'....'.... |
```
Main modern pop percussion bed: 8th-note tambourine accented on beats 2 and 4, even 16th shaker beneath, handclaps doubling the snare on beats 2 and 4, and a slack low conga on beat 1 and the 'and' of 3.

```pattern
style: modern-pop
card: Pop/Percussion/modern-pop
genre: Pop
subgenre: modern-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
tambourine : | 4.5.'7.5.'4.5.'7.6. |
shaker     : | 3434'3434'3434'3434 |
clap       : | ....'7...'....'7... |
congaOpen  : | 6...'....'..54'.... |
congaSlap  : | ....'....'....'.... |
```
Varies grooveA in 2 steps: the tambourine pushes a pickup on the 'and' of 4 and the conga answers one 16th later, on the 'a' of 3.

```pattern
style: modern-pop
card: Pop/Percussion/modern-pop
genre: Pop
subgenre: modern-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
tambourine : | 4.5.'7.5.'4.5.'5678 | . |
shaker     : | 3434'3434'3434'3434 | . |
clap       : | ....'7...'....'7.8. | . |
congaOpen  : | 6...'....'5...'.567 | 9 |
congaSlap  : | ....'....'....'6789 | . |
```
Holds the verse bed to beat 3, then rolls the tambourine 16ths through beat 4 over a conga open-to-slap run and lands on the low conga.

### modern-pop: 8-bar test charts

```pattern
style: modern-pop
card: Pop/Percussion/modern-pop
genre: Pop
subgenre: modern-pop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
tambourine : | 4.5.'7.5.'4.5.'7.5. | 4.5.'7.5.'4.5.'7.5. | 4.5.'7.6.'4.5.'7.5. | 4.5.'7.5.'4.5.'7.65 | 4.5.'7.5.'4.5.'7.5. | 4.5.'7.5.'4.5.'7.5. | 4.5.'7.5.'4.5.'7.5. | 4.5.'7.5.'4.66'7889 |
shaker     : | 3434'3434'3434'3434 | 3434'3434'3434'3434 | 3434'3434'3434'3434 | 3434'3434'3434'3434 | 3434'3434'3434'3434 | 3434'3434'3434'3434 | 3434'3434'3434'6434 | 3434'3434'3434'3434 |
clap       : | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7... | ....'7...'....'7..7 |
congaOpen  : | 6...'....'..5.'.... | 6...'....'..5.'.... | 6...'....'..5.'.... | 6...'....'..5.'...6 | 6...'....'..5.'.... | 6...'....'..5.'.... | 6...'....'..5.'.... | 6...'....'..5.'678. |
congaSlap  : | ....'....'....'.... | ....'....'....'.... | ....'....'..6.'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'.... | ....'....'....'...8 |
```
Verse8 over | Am | F | C | G | Am | F | Dm7 | G |. Bars 1, 2, 5 and 6 are the same bed. Bar 3 adds a conga slap on the 'and' of 3 and a tambourine accent on the 'and' of 2 (2 steps). Bar 4 keeps beats 1 to 3 and lifts the tambourine through the 'and' and 'a' of 4 with a conga tone on the 'a' (2 steps). Bar 7 brightens the shaker on beat 4 (1 step). Bar 8 starts at the 'and' of 3 and rolls the tambourine, congas, clap and shaker through beat 4 (6 steps).

```pattern
style: modern-pop
card: Pop/Percussion/modern-pop
genre: Pop
subgenre: modern-pop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | C | G | Am | F | C | G | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
tambourine : | 6.6.'7.6.'6.6.'7.6. | 6.6.'7.6.'6.6.'7.6. | 6.6.'7.6.'6.68'7.6. | 6.6.'7.6.'6.6.'7.76 | 6.6.'7.6.'6.6.'7.6. | 6.6.'7.6.'6.6.'7.6. | 6.6.'7.6.'6.6.'7.6. | 6.6.'7.6.'6.6.'8899 |
shaker     : | 5656'5656'5656'5656 | 5656'5656'5656'5656 | 5656'5656'5656'5656 | 5656'5656'5656'5656 | 5656'5656'5656'5656 | 5656'5656'5656'5656 | 5656'5656'5656'5756 | 5656'5656'5666'5776 |
clap       : | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8... | ....'8...'....'8.7. | ....'8...'....'8..9 |
congaOpen  : | 7...'5...'6...'5... | 7...'5...'6...'5... | 7...'5...'6...'5... | 7...'5...'6...'5..7 | 7...'5...'6...'5... | 7...'5...'6...'5... | 7...'5...'6...'5... | 7...'5...'6...'788. |
congaSlap  : | ..6.'..6.'..6.'..7. | ..6.'..6.'..6.'..7. | ..67'..6.'..6.'..7. | ..6.'..6.'..6.'..7. | ..6.'..6.'..6.'..7. | ..6.'..6.'..6.'..7. | ..6.'..6.'..6.'..7. | ..6.'..6.'..6.'..99 |
```
Chorus8 over | C | G | Am | F | C | G | F | G |. The bed is denser and louder: tambourine 8ths, 16th shaker, claps at 8, conga quarters and offbeat slaps, so the section lifts about 1.4 times the verse in total velocity. Bars 1, 2, 5 and 6 are identical. Bar 3 slips a slap on the 'a' of 1 and a tambourine accent on the 'a' of 3 (2 steps). Bar 4 pushes a tambourine pickup on the 'and' and 'a' of 4 with a conga tone on the 'a' (2 steps). Bar 7 adds a clap on the 'and' of 4 and a shaker lift on the 'e' and 'and' of 4 (2 steps). Bar 8 opens at the 'and' of 3 and rolls tambourine, congas, clap and shaker through beat 4 into the final hit (5 steps).

## 2. 80s-pop

```pattern
style: 80s-pop
card: Pop/Percussion/80s-pop
genre: Pop
subgenre: 80s-pop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-122
tambourine : | 6.6.'7.6.'6.6.'7.6. |
shaker     : | 3434'3434'3434'3434 |
clap       : | ....'7...'....'7... |
cowbell    : | 5...'5...'5...'5... |
```
80s pop percussion: bright 8th tambourine with heavy accents on 2 and 4, a fine shaker under it, claps doubling a gated snare, and a low cowbell marking the quarter-note pulse.

```pattern
style: 80s-pop
card: Pop/Percussion/80s-pop
genre: Pop
subgenre: 80s-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-122
tambourine : | 6.65'7.6.'6.6.'7.6. |
shaker     : | 3434'3434'3434'3434 |
clap       : | ....'7...'....'7... |
cowbell    : | 5...'5...'5.6.'5... |
```
Varies grooveA in 2 steps: an extra tambourine 16th lands on the 'a' of 1 and the cowbell answers on the 'and' of 3.

```pattern
style: 80s-pop
card: Pop/Percussion/80s-pop
genre: Pop
subgenre: 80s-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-122
tambourine : | 6.6.'7.6.'6.6.'6789 | . |
shaker     : | 3434'3434'3434'3434 | . |
clap       : | ....'7...'....'7.7. | . |
cowbell    : | 5...'5...'5...'5.6. | 9 |
```
Beats 1 to 3 keep the 80s stack, then beat 4 rolls tambourine 16ths over a cowbell pickup and lands on the cowbell.

## 3. dance-pop

```pattern
style: dance-pop
card: Pop/Percussion/dance-pop
genre: Pop
subgenre: dance-pop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
tambourine : | ..5.'..5.'..5.'..5. |
shaker     : | 3434'3434'3434'3434 |
congaOpen  : | 6..5'..6.'..5.'.6.. |
congaSlap  : | ....'....'.6..'.7.. |
clap       : | ....'7...'....'7... |
```
Four-on-the-floor dance pop percussion: tambourine on every offbeat 8th, even 16th shaker, a two-note conga figure under the kick, one conga slap on the 'and' of 3, and claps on 2 and 4.

```pattern
style: dance-pop
card: Pop/Percussion/dance-pop
genre: Pop
subgenre: dance-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
tambourine : | ..5.'..5.'..5.'..6. |
shaker     : | 3434'3434'3434'3434 |
congaOpen  : | 6..5'..6.'..5.'.6.. |
congaSlap  : | ....'....'.6..'.7.8 |
clap       : | ....'7...'....'7... |
```
Varies grooveA in 2 steps: an extra tambourine offbeat on the 'and' of 4 and a slap accent on the 'a' of 4, tightening the loop into the next bar.

```pattern
style: dance-pop
card: Pop/Percussion/dance-pop
genre: Pop
subgenre: dance-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
tambourine : | ..5.'..5.'..5.'5678 | . |
shaker     : | 3434'3434'3434'3434 | . |
congaOpen  : | 6..5'..6.'..5.'.6.. | 9 |
congaSlap  : | ....'....'6.6.'6789 | . |
clap       : | ....'7...'....'7... | . |
```
Keeps the offbeat tambourine and shaker, then stacks conga tones and slaps from beat 3 through beat 4 and lands on the low conga.

## 4. synth-pop

```pattern
style: synth-pop
card: Pop/Percussion/synth-pop
genre: Pop
subgenre: synth-pop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-128
tambourine : | 4...'6...'4...'6... |
cabasa     : | 3434'3434'3434'3434 |
cowbell    : | 5...'5.5.'5...'5.5. |
```
Synth pop percussion is sparse and machine-tight: quarter-note tambourine answered by a cabasa 16th bed, with a short cowbell figure on beats 2 and 4 plus their 'and' answers.

```pattern
style: synth-pop
card: Pop/Percussion/synth-pop
genre: Pop
subgenre: synth-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-128
tambourine : | 4...'6...'4...'65.. |
cabasa     : | 3434'3434'3434'3434 |
cowbell    : | 5...'5.5.'5...'5.56 |
```
Varies grooveA in 2 steps: the tambourine adds a ghost on the 'a' of 4 and the cowbell ticks on top of it.

```pattern
style: synth-pop
card: Pop/Percussion/synth-pop
genre: Pop
subgenre: synth-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-128
tambourine : | 4...'6...'4...'6789 | 9 |
cabasa     : | 3434'3434'3434'3434 | . |
cowbell    : | 5...'5.5.'5...'5.6. | . |
```
Beats 1 to 3 stay sparse, then a tambourine 16th roll and one cowbell pickup fill beat 4 before landing on the tambourine.

## 5. indie-pop

```pattern
style: indie-pop
card: Pop/Percussion/indie-pop
genre: Pop
subgenre: indie-pop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-138
tambourine : | 4.5.'4.5.'4.5.'4.5. |
shaker     : | 3434'3434'3434'3434 |
clap       : | ....'6...'....'6... |
```
Indie pop percussion keeps the kit dry: even 8th tambourine at a medium level, loose 16th shaker, and claps on beats 2 and 4 sitting slightly under the backbeat.

```pattern
style: indie-pop
card: Pop/Percussion/indie-pop
genre: Pop
subgenre: indie-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-138
tambourine : | 4.5.'4.6.'4.5.'4.5. |
shaker     : | 3434'3435'3434'3434 |
clap       : | ....'6...'....'6... |
```
Varies grooveA in 2 steps: the tambourine lifts the 'and' of 2 and the shaker answers on the 'a' of 2.

```pattern
style: indie-pop
card: Pop/Percussion/indie-pop
genre: Pop
subgenre: indie-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-138
tambourine : | 4.5.'4.5.'4.5.'5678 | 9 |
shaker     : | 3434'3434'3434'3434 | . |
clap       : | ....'6...'....'6.7. | . |
```
The tambourine holds through beat 3, then rolls 16ths across beat 4 with a clap pickup and lands on the tambourine.

## 6. acoustic-pop

```pattern
style: acoustic-pop
card: Pop/Percussion/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 85-115
shaker     : | 3.3.'4.3.'3.3.'4.3. |
tambourine : | ....'4...'....'4... |
cabasa     : | ....'..3.'....'3... |
```
Acoustic pop percussion is a light singer-songwriter layer: 8th shaker with soft accents on 1 and 3, a brushed tambourine on 2 and 4, and a cabasa touch on the 'and' of 2 and beat 4.

```pattern
style: acoustic-pop
card: Pop/Percussion/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 85-115
shaker     : | 3.3.'4.4.'3.3.'4.3. |
tambourine : | ....'4...'....'4... |
cabasa     : | ....'..3.'....'3..4 |
```
Varies grooveA in 2 steps: the shaker swells the 'and' of 2 and the cabasa ticks the 'a' of 4.

```pattern
style: acoustic-pop
card: Pop/Percussion/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 85-115
shaker     : | 3.3.'4.3.'3.3.'4567 | 9 |
tambourine : | ....'4...'....'4.5. | . |
cabasa     : | ....'..3.'....'3.45 | . |
```
The shaker stays even for three beats, then rolls gently up through beat 4 with a cabasa answer and lands on the shaker.

## 7. power-ballad

```pattern
style: power-ballad
card: Pop/Percussion/power-ballad
genre: Pop
subgenre: power-ballad
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-82
tambourine : | ....'6...'....'6... |
shaker     : | 3.3.'3.3.'3.3.'3.3. |
congaOpen  : | 6...'....'6...'.... |
```
A ballad percussion layer at 70 BPM: sparse tambourine on 2 and 4, slow 8th shaker, and a deep conga on beats 1 and 3 that doubles the piano's left hand.

```pattern
style: power-ballad
card: Pop/Percussion/power-ballad
genre: Pop
subgenre: power-ballad
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-82
tambourine : | ....'6...'....'65.. |
shaker     : | 3.3.'3.3.'3.3.'3.3. |
congaOpen  : | 6...'....'6.4.'.... |
```
Varies grooveA in 2 steps: a soft tambourine pickup on the 'e' of 4 and a conga lift on the 'and' of 3.

```pattern
style: power-ballad
card: Pop/Percussion/power-ballad
genre: Pop
subgenre: power-ballad
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-82
tambourine : | ....'6...'....'6.89 | . |
shaker     : | 3.3.'3.3.'3.3.'4567 | . |
congaOpen  : | 6...'....'6...'.5.6 | 9 |
```
Beats 1 to 3 stay wide, then beat 4 opens a tambourine roll and a shaker crescendo over one conga pickup, landing on the low conga.

## 8. k-pop

```pattern
style: k-pop
card: Pop/Percussion/k-pop
genre: Pop
subgenre: k-pop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-125
clap       : | ....'8...'....'8... |
tambourine : | 5.5.'6.5.'5.5.'6.5. |
shaker     : | 3434'3434'3434'3434 |
cowbell    : | ..7.'..7.'..7.'..7. |
```
K pop percussion is a tight, edited stack: hard claps on 2 and 4, 8th tambourine, even 16th shaker, and a syncopated cowbell on the 'and' of 1, 2, 3 and 4.

```pattern
style: k-pop
card: Pop/Percussion/k-pop
genre: Pop
subgenre: k-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-125
clap       : | ....'8...'....'8..7 |
tambourine : | 5.5.'6.5.'5.5.'6.5. |
shaker     : | 3434'3434'3434'3434 |
cowbell    : | ..7.'..7.'..7.'.67. |
```
Varies grooveA in 2 steps: an extra clap lands on the 'a' of 4 and the cowbell ticks the 'e' of 4 into the next bar.

```pattern
style: k-pop
card: Pop/Percussion/k-pop
genre: Pop
subgenre: k-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-125
clap       : | ....'8...'....'8.89 | 9 |
tambourine : | 5.5.'6.5.'5.5.'6789 | . |
shaker     : | 3434'3434'3434'3434 | . |
cowbell    : | ..7.'..7.'..7.'7.8. | . |
```
Beats 1 to 3 hold the stack, then beat 4 fires a clap-to-tambourine roll with a cowbell accent and lands on the clap.

## 9. j-pop

```pattern
style: j-pop
card: Pop/Percussion/j-pop
genre: Pop
subgenre: j-pop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-165
tambourine : | 6.6.'7.6.'6.6.'7.6. |
shaker     : | 3434'3434'3434'3434 |
cabasa     : | ..4.'..4.'..4.'..4. |
congaOpen  : | 6...'....'5...'.... |
```
J pop percussion at speed: bright 8th tambourine accented on 2 and 4, dense 16th shaker, cabasa offbeats, and a conga marking beat 1 and beat 3.

```pattern
style: j-pop
card: Pop/Percussion/j-pop
genre: Pop
subgenre: j-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-165
tambourine : | 6.6.'7.6.'6.6.'7.7. |
shaker     : | 3434'3434'3434'3434 |
cabasa     : | ..4.'..4.'..4.'..4. |
congaOpen  : | 6...'....'5...'5... |
```
Varies grooveA in 2 steps: the tambourine accents the 'and' of 4 and the conga answers on beat 4.

```pattern
style: j-pop
card: Pop/Percussion/j-pop
genre: Pop
subgenre: j-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-165
tambourine : | 6.6.'7.6.'6.6.'6789 | . |
shaker     : | 3434'3434'3434'3434 | . |
cabasa     : | ..4.'..4.'..4.'4.5. | . |
congaOpen  : | 6...'....'5...'.567 | 9 |
```
Beats 1 to 3 keep the bright stack, then beat 4 adds a tambourine roll, a cabasa swell and a conga run, landing on the low conga.

## 10. city-pop

```pattern
style: city-pop
card: Pop/Percussion/city-pop
genre: Pop
subgenre: city-pop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
cabasa     : | 3434'3434'3434'3434 |
tambourine : | 5.5.'6.5.'5.5.'6.5. |
congaOpen  : | 6..5'..6.'..5.'.6.. |
cowbell    : | ....'5...'....'5... |
```
City pop studio percussion: continuous 16th cabasa, 8th tambourine accented on 2 and 4, a syncopated two-note conga figure, and a soft cowbell on 2 and 4.

```pattern
style: city-pop
card: Pop/Percussion/city-pop
genre: Pop
subgenre: city-pop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
cabasa     : | 3434'3434'3434'3434 |
tambourine : | 5.5.'6.5.'5.5.'6.5. |
congaOpen  : | 6..5'..5.'..5.'.6.. |
cowbell    : | ....'5...'....'5.6. |
```
Varies grooveA in 2 steps: the conga adds an 'and'-of-2 tone and the cowbell lifts the 'and' of 4.

```pattern
style: city-pop
card: Pop/Percussion/city-pop
genre: Pop
subgenre: city-pop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
cabasa     : | 3434'3434'3434'3434 | . |
tambourine : | 5.5.'6.5.'5.5.'6789 | . |
congaOpen  : | 6..5'..6.'..5.'.678 | 9 |
cowbell    : | ....'5...'....'5.7. | . |
```
The cabasa and tambourine hold through beat 3, then beat 4 gets a conga run and a cowbell pickup before landing on the low conga.
