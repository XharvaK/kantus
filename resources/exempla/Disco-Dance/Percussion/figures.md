# Disco-Dance / Percussion: Pattern Figures

Hand-percussion figures for all seven Disco-Dance styles. Every lane is one real instrument: tambourine, shaker, cabasa, cowbell, low conga and conga slap. Digits are stroke weights (1 to 3 ghost, 4 to 6 normal, 7 to 9 accent). All seven styles are 4/4 on the straight 16th grid, grouped 4+4+4+4. GrooveB varies grooveA in one to three steps, and fill1Bar adds one landing step on the low conga after the bar.

```pattern
style: disco
card: Disco-Dance/Percussion/disco
genre: Disco-Dance
subgenre: disco
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
tambourine  : | 5454 ' 7676 ' 5454 ' 7676 |
congaOpen   : | ..4. ' ..6. ' ..4. ' ..7. |
congaSlap   : | .... ' 6... ' .... ' 7... |
cowbell     : | ..6. ' ..6. ' ..6. ' ..7. |
```
Tambourine runs continuous 16ths with the weight on beats 2 and 4, the low conga opens on every offbeat 8th, the slap answers on 2 and 4, and the cowbell doubles the open hi-hat between beats.

```pattern
style: disco
card: Disco-Dance/Percussion/disco
genre: Disco-Dance
subgenre: disco
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
tambourine  : | 5454 ' 7476 ' 5454 ' 7476 |
congaOpen   : | ..4. ' ..6. ' ..4. ' ..76 |
congaSlap   : | .... ' 6... ' .... ' 7... |
cowbell     : | ..6. ' ..6. ' ..6. ' ..7. |
```
Varies grooveA in three steps: the tambourine softens the 'e' of 2 and the 'e' of 4 to ghost weight, and the low conga adds an open tone on the 'a' of 4 as a pickup.

```pattern
style: disco
card: Disco-Dance/Percussion/disco
genre: Disco-Dance
subgenre: disco
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
tambourine  : | 5454 ' 7676 ' 5454 ' 6867 | . |
congaOpen   : | ..4. ' ..6. ' ..4. ' 6.76 | 9 |
congaSlap   : | .... ' 6... ' .... ' .7.8 | . |
cowbell     : | ..6. ' ..6. ' ..6. ' ..6. | . |
```
The last beat fills with a four-stroke tambourine push, an open conga on the 'and' of 4 and a slap on the 'a' of 4, then one landing stroke on the low conga.

```pattern
style: disco
card: Disco-Dance/Percussion/disco
genre: Disco-Dance
subgenre: disco
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Dm9 | Am7 | Dm9 | Fmaj7 | G7 | Am7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
tambourine  : | 5454 ' 7676 ' 5454 ' 7676 | 5454 ' 7676 ' 5454 ' 7676 | 5454 ' 7476 ' 5454 ' 7676 | 5454 ' 7676 ' 5454 ' 6867 | 5454 ' 7676 ' 5454 ' 7676 | 5454 ' 7676 ' 5454 ' 7676 | 5454 ' 7676 ' 5454 ' 7476 | 5454 ' 7676 ' 6867 ' 8789 |
congaOpen   : | ..4. ' ..6. ' ..4. ' ..7. | ..4. ' ..6. ' ..4. ' ..7. | ..4. ' ..6. ' ..4. ' .67. | ..4. ' ..6. ' ..4. ' 6.76 | ..4. ' ..6. ' ..4. ' ..7. | ..4. ' ..6. ' ..4. ' ..7. | ..4. ' .66. ' ..4. ' ..7. | ..4. ' ..6. ' 6.76 ' 7899 |
congaSlap   : | .... ' 6... ' .... ' 7... | .... ' 6... ' .... ' 7... | .... ' 6... ' .... ' 7... | .... ' 6... ' .... ' .7.8 | .... ' 6... ' .... ' 7... | .... ' 6... ' .... ' 7... | .... ' 6... ' .... ' 7..6 | .... ' 6... ' .7.8 ' 7.77 |
cowbell     : | ..6. ' ..6. ' ..6. ' ..7. | ..6. ' ..6. ' ..6. ' ..7. | ..6. ' ..7. ' ..6. ' ..7. | ..6. ' ..6. ' ..6. ' ..6. | ..6. ' ..6. ' ..6. ' ..7. | ..6. ' ..6. ' ..6. ' ..7. | ..6. ' ..6. ' ..6. ' ..7. | ..6. ' ..6. ' ..6. ' 6.68 |
```
Bars 1, 2, 5 and 6 hold the plain 16th tambourine, offbeat congas and cowbell; bar 3 drops the tambourine 'e' of 2 to a ghost, accents the cowbell on the same step and adds a conga tone on the 'e' of 4; bar 4 fills its last beat with a tambourine push, a conga open and a slap, and the cowbell softens on the 'and' of 4; bar 7 softens the tambourine on the 'e' of 4, adds a conga ghost on the 'e' of 2 and a slap on the 'a' of 4; bar 8 runs a two-group tambourine and conga fill and lands on the low conga.

```pattern
style: disco
card: Disco-Dance/Percussion/disco
genre: Disco-Dance
subgenre: disco
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Fmaj7 | Cmaj7 | G7 | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
tambourine  : | 6767 ' 8787 ' 6767 ' 8787 | 6767 ' 8787 ' 6767 ' 8787 | 6767 ' 8587 ' 6767 ' 8787 | 6767 ' 8787 ' 6767 ' 7988 | 6767 ' 8787 ' 6767 ' 8787 | 6767 ' 8787 ' 6767 ' 8787 | 6767 ' 8787 ' 6767 ' 8788 | 6767 ' 8787 ' 7988 ' 9899 |
congaOpen   : | ..5. ' ..7. ' ..5. ' ..8. | ..5. ' ..7. ' ..5. ' ..8. | ..5. ' ..7. ' ..5. ' .78. | ..5. ' ..7. ' ..5. ' 7.87 | ..5. ' ..7. ' ..5. ' ..8. | ..5. ' ..7. ' ..5. ' ..8. | ..5. ' .77. ' ..5. ' ..8. | ..5. ' ..7. ' 7.87 ' 8989 |
congaSlap   : | .... ' 7... ' .... ' 8... | .... ' 7... ' .... ' 8... | .... ' 7... ' .... ' 8... | .... ' 7... ' .... ' .8.9 | .... ' 7... ' .... ' 8... | .... ' 7... ' .... ' 8... | .... ' 7... ' .... ' 8... | .... ' 7... ' .8.9 ' 8797 |
cowbell     : | ..7. ' ..7. ' ..7. ' ..8. | ..7. ' ..7. ' ..7. ' ..8. | ..7. ' ..8. ' ..7. ' ..8. | ..7. ' ..7. ' ..7. ' ..8. | ..7. ' ..7. ' ..7. ' ..8. | ..7. ' ..7. ' ..7. ' ..8. | ..7. ' ..8. ' ..7. ' ..8. | ..7. ' ..7. ' ..7. ' 7.79 |
```
Chorus8 lifts over verse8 with every tambourine stroke a step louder and the conga opens moved to a brighter weight; bar 3 drops the tambourine 'e' of 2 to a normal stroke, accents the cowbell on the same step and opens the conga on the 'e' of 4; bar 4 fills the last beat with a tambourine roll, conga and slap; bar 7 adds a tambourine accent on the 'a' of 4 and a conga ghost on the 'e' of 2; bar 8 fills the last two groups and lands on the low conga.

```pattern
style: philly-disco
card: Disco-Dance/Percussion/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
tambourine  : | 3434 ' 5645 ' 3434 ' 6545 |
shaker      : | 3.2. ' 3.2. ' 3.2. ' 3.2. |
congaOpen   : | ..4. ' .... ' ..4. ' .... |
```
A soft 16th tambourine wash with the weight on 2 and 4, a dry 8th shaker under it, and two quiet conga opens on the 'and' of 1 and the 'and' of 3, so the percussion is air rather than attack.

```pattern
style: philly-disco
card: Disco-Dance/Percussion/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
tambourine  : | 3434 ' 5445 ' 3434 ' 6445 |
shaker      : | 3.2. ' 3.2. ' 3.2. ' 3.2. |
congaOpen   : | ..4. ' .... ' ..4. ' ..4. |
```
Varies grooveA in three steps: the tambourine 'e' of 2 and 'e' of 4 soften, and the low conga adds a quiet open on the 'and' of 4 under the rolling bass.

```pattern
style: philly-disco
card: Disco-Dance/Percussion/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
tambourine  : | 3434 ' 5645 ' 3434 ' 4657 | . |
shaker      : | 3.2. ' 3.2. ' 3.2. ' 3445 | . |
congaOpen   : | ..4. ' .... ' ..4. ' 5.46 | 9 |
```
The last beat turns into a soft tambourine and shaker roll and a conga open on the 'and' of 4, then one landing stroke on the low conga.

```pattern
style: hi-nrg
card: Disco-Dance/Percussion/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
tambourine  : | 6.7. ' 7.6. ' 6.7. ' 7.6. |
cabasa      : | 4545 ' 6767 ' 4545 ' 6767 |
cowbell     : | 7... ' 7... ' 7... ' 7... |
congaOpen   : | 6... ' .... ' 6... ' .... |
```
Machine-tight hi-NRG percussion: tambourine on the 8ths with hard accents on 2 and 4, cabasa running straight 16ths, cowbell on all four beats, and the low conga doubling the kick on 1 and 3.

```pattern
style: hi-nrg
card: Disco-Dance/Percussion/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
tambourine  : | 6.7. ' 7.6. ' 6.7. ' 7.8. |
cabasa      : | 4545 ' 4767 ' 4545 ' 6767 |
cowbell     : | 7... ' 7... ' 8... ' 7... |
congaOpen   : | 6... ' .... ' 6... ' .... |
```
Varies grooveA in three steps: the tambourine 'and' of 4 lifts to an accent, the cabasa adds a stroke on the 'e' of 2, and the cowbell accents beat 3.

```pattern
style: hi-nrg
card: Disco-Dance/Percussion/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
tambourine  : | 6.7. ' 7.6. ' 6.7. ' 7889 | . |
cabasa      : | 4545 ' 6767 ' 4545 ' 7879 | . |
cowbell     : | 7... ' 7... ' 7... ' 7... | . |
congaOpen   : | 6... ' .... ' 6... ' 6.78 | 9 |
```
The last beat fills with a hard tambourine roll, a cabasa run and a conga pickup, then one landing stroke on the low conga.

```pattern
style: italo-disco
card: Disco-Dance/Percussion/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
cabasa      : | 3434 ' 4545 ' 3434 ' 4545 |
cowbell     : | ..6. ' ..6. ' ..6. ' ..7. |
congaOpen   : | .... ' 6... ' .... ' 7... |
```
Italo percussion is a drum-machine loop with two live colours: a light cabasa in 16ths, a cowbell on every offbeat, and a low conga on 2 and 4 under the gated snare.

```pattern
style: italo-disco
card: Disco-Dance/Percussion/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
cabasa      : | 3434 ' 4445 ' 3434 ' 4545 |
cowbell     : | ..6. ' ..6. ' ..6. ' ..8. |
congaOpen   : | .... ' 6... ' .... ' 6... |
```
Varies grooveA in three steps: the cabasa 'e' of 2 softens, the cowbell 'and' of 4 lifts to an accent, and the conga on 4 drops to a normal stroke.

```pattern
style: italo-disco
card: Disco-Dance/Percussion/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
cabasa      : | 3434 ' 4545 ' 3434 ' 4656 | . |
cowbell     : | ..6. ' ..6. ' ..6. ' 6.67 | . |
congaOpen   : | .... ' 6... ' .... ' 6.78 | 9 |
```
The last beat adds a cabasa and cowbell roll and a conga run on beat 4, the 'and' of 4 and the 'a' of 4, then one landing stroke on the low conga.

```pattern
style: eurodance
card: Disco-Dance/Percussion/eurodance
genre: Disco-Dance
subgenre: eurodance
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
tambourine  : | ..6. ' ..7. ' ..6. ' ..8. |
shaker      : | 3434 ' 4545 ' 3434 ' 5656 |
congaOpen   : | 6... ' ..6. ' 6... ' ..7. |
```
Eurodance percussion is an offbeat layer: tambourine on every 'and' with the heaviest stroke on 4, a straight 16th shaker, and a low conga on the downbeats with an answer on the offbeat.

```pattern
style: eurodance
card: Disco-Dance/Percussion/eurodance
genre: Disco-Dance
subgenre: eurodance
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
tambourine  : | ..7. ' ..7. ' ..6. ' ..8. |
shaker      : | 3434 ' 4445 ' 3434 ' 5656 |
congaOpen   : | 6... ' ..6. ' 6... ' ..6. |
```
Varies grooveA in three steps: the tambourine 'and' of 1 lifts, the shaker 'e' of 2 softens, and the conga on the 'and' of 4 drops to a normal stroke.

```pattern
style: eurodance
card: Disco-Dance/Percussion/eurodance
genre: Disco-Dance
subgenre: eurodance
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
tambourine  : | ..6. ' ..7. ' ..6. ' 7889 | . |
shaker      : | 3434 ' 4545 ' 3434 ' 5678 | . |
congaOpen   : | 6... ' ..6. ' 6... ' 6.78 | 9 |
```
The last beat fills with an offbeat tambourine roll, a shaker crescendo and a conga run, then one landing stroke on the low conga.

```pattern
style: nu-disco
card: Disco-Dance/Percussion/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
tambourine  : | 5.6. ' 7.5. ' 5.6. ' 7.6. |
shaker      : | 3434 ' 4543 ' 3434 ' 4543 |
congaOpen   : | ..5. ' .4.. ' ..5. ' .4.6 |
congaSlap   : | .... ' 5... ' .... ' ...6 |
```
A played nu-disco percussion layer: the tambourine sits behind the beat on the 8ths, the shaker runs 16ths with ghost strokes, the conga opens on the 'and' of 1 and 3 with a pickup on the 'a' of 4, and the slap answers on beat 2.

```pattern
style: nu-disco
card: Disco-Dance/Percussion/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
tambourine  : | 5.6. ' 7.5. ' 5.6. ' 5.6. |
shaker      : | 3434 ' 4443 ' 3434 ' 4543 |
congaOpen   : | ..5. ' .4.. ' ..5. ' .4.7 |
congaSlap   : | .... ' 5... ' .... ' ...6 |
```
Varies grooveA in three steps: the tambourine beat 4 drops to a normal stroke, the shaker 'e' of 2 softens, and the conga pickup on the 'a' of 4 lifts.

```pattern
style: nu-disco
card: Disco-Dance/Percussion/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
tambourine  : | 5.6. ' 7.5. ' 5.6. ' 6768 | . |
shaker      : | 3434 ' 4543 ' 3434 ' 4546 | . |
congaOpen   : | ..5. ' .4.. ' ..5. ' 4.67 | 9 |
congaSlap   : | .... ' 5... ' .... ' .6.7 | . |
```
The last beat fills with tambourine, shaker, conga and slap strokes, then one landing stroke on the low conga.

```pattern
style: french-touch
card: Disco-Dance/Percussion/french-touch
genre: Disco-Dance
subgenre: french-touch
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
tambourine  : | 5.6. ' 5.6. ' 5.6. ' 5.7. |
shaker      : | 3434 ' 3434 ' 3434 ' 3434 |
congaOpen   : | ..5. ' .... ' ..5. ' .... |
```
The sampled-loop layer: a tight tambourine on the 8ths with an accent on 4, an even 16th shaker, and a soft conga on the 'and' of 1 and 3, all short enough to sit inside a filtered loop.

```pattern
style: french-touch
card: Disco-Dance/Percussion/french-touch
genre: Disco-Dance
subgenre: french-touch
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
tambourine  : | 5.6. ' 5.6. ' 5.6. ' 5.6. |
shaker      : | 3434 ' 3434 ' 3434 ' 4434 |
congaOpen   : | ..5. ' .... ' ..5. ' ..6. |
```
Varies grooveA in three steps: the tambourine 'e' of 4 drops to a normal stroke, the shaker beat 4 lifts to a normal stroke, and the conga adds a quiet open on the 'and' of 4.

```pattern
style: french-touch
card: Disco-Dance/Percussion/french-touch
genre: Disco-Dance
subgenre: french-touch
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
tambourine  : | 5.6. ' 5.6. ' 5.6. ' 5678 | . |
shaker      : | 3434 ' 3434 ' 3434 ' 4545 | . |
congaOpen   : | ..5. ' .... ' ..5. ' ..78 | 9 |
```
The last beat turns into a short tambourine and shaker roll with a conga run on the 'and' and 'a' of 4, then one landing stroke on the low conga.
