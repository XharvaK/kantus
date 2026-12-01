# Caribbean / Percussion: Pattern Figures

Structure-only idiomatic hand-percussion figures for all ten Caribbean styles. Each lane is one real instrument; timing and velocity feel come from recorded performances (see `_datasets/`), not from these blocks. All styles are in 4/4 with 4+4+4+4 grouping on a 16th grid, so every bar carries its group separators.

## 1. ska

```pattern
style: ska
card: Caribbean/Percussion/ska
genre: Caribbean
subgenre: ska
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
congaOpen : | ....'..6.'....'..7. |
congaSlap : | ..7.'....'..7.'.... |
cowbell : | 9...'....'8...'.... |
shaker : | 4.3.'4.3.'4.3.'4.3. |
tambourine : | ..6.'..6.'..6.'..6. |
```
Ska anchor: tambourine on the offbeat 8ths (steps 3, 7, 11, 15) with the guitar skank, shaker running 8ths, cowbell on beat 1 and beat 3, conga open on the 'and' of 2 and 4 and slap on the 'and' of 1 and 3.

```pattern
style: ska
card: Caribbean/Percussion/ska
genre: Caribbean
subgenre: ska
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
congaOpen : | ....'..6.'....'..76 |
congaSlap : | ..7.'....'..7.'.... |
cowbell : | 9...'..7.'8...'.... |
shaker : | 4.3.'4.3.'4.3.'4.3. |
tambourine : | ..6.'..6.'..6.'..6. |
```
Varies grooveA in 2 steps: the conga adds a low open on the 'a' of 4 and the cowbell answers on the 'and' of 2.

```pattern
style: ska
card: Caribbean/Percussion/ska
genre: Caribbean
subgenre: ska
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-170
congaOpen : | ....'..6.'..7.'5678 |9|
congaSlap : | ..7.'....'..7.'.... |.|
cowbell : | 9...'....'8...'.... |.|
shaker : | 4.3.'4.3.'4.3.'4.3. |.|
tambourine : | ..6.'..6.'..6.'.... |.|
```
Holds the cowbell and shaker loop through beat 3, then the congas run four open tones across beat 4 and land on a low open tone; every other lane lands on a rest.

```pattern
style: ska
card: Caribbean/Percussion/ska
genre: Caribbean
subgenre: ska
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-165
progression: | Am | G | F | E7 | Am | G | F | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
congaOpen : | ....'..6.'....'..7. | ....'..6.'....'..7. | ....'..6.'...6'..7. | ....'..6.'....'5678 | ....'..6.'....'..7. | ....'..6.'....'..7. | ....'..6.'....'..7. | ....'..6.'5678'5678 |
congaSlap : | ..7.'....'..7.'.... | ..7.'....'..7.'.... | ..7.'....'..7.'.... | ..7.'....'..7.'.... | ..7.'....'..7.'.... | ..7.'....'..7.'.... | ..7.'..5.'..7.'.... | ..7.'....'..7.'..7. |
cowbell : | 9...'....'8...'.... | 9...'....'8...'.... | 9...'..7.'8...'.... | 9...'....'8...'.... | 9...'....'8...'.... | 9...'....'8...'.... | 9...'....'8...'.... | 9...'....'8...'9... |
shaker : | 4.3.'4.3.'4.3.'4.3. | 4.3.'4.3.'4.3.'4.3. | 4.3.'4.3.'4.3.'4.3. | 4.3.'4.3.'4.3.'4.3. | 4.3.'4.3.'4.3.'4.3. | 4.3.'4.3.'4.3.'4.3. | 4.3.'4.3.'4.3.'4.3. | 4.3.'4.3.'4.3.'4.3. |
tambourine : | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..6. | ..6.'..6.'..6.'..67 | ..6.'..6.'..6.'..6. |
```
Bars 1, 2, 5 and 6 are the same ska cell. Bar 3 opens the conga on the 'a' of 3 and adds the cowbell on the 'and' of 2 (2 steps). Bar 4 turns beat 4 into a four-note conga run (3 steps, all in the last beat). Bar 7 adds a conga ghost on the 'and' of 2 and a tambourine shake on the 'a' of 4 (2 steps). Bar 8 runs the congas through beats 3 and 4, adds a cowbell on beat 4, and lands on the low open tone.

```pattern
style: ska
card: Caribbean/Percussion/ska
genre: Caribbean
subgenre: ska
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-165
progression: | C | Am | F | G | C | Am | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
congaOpen : | ..6.'..7.'..6.'..7. | ..6.'..7.'..6.'..7. | ..6.'..7.'..65'..7. | ..6.'..7.'..6.'..7. | ..6.'..7.'..6.'..7. | ..6.'..7.'..6.'..7. | ..6.'..56'..6.'..7. | ..6.'..7.'5678'5678 |
congaSlap : | ..7.'..7.'..7.'..7. | ..7.'..7.'..7.'..7. | ..7.'..7.'..7.'..7. | ..7.'..7.'..7.'5678 | ..7.'..7.'..7.'..7. | ..7.'..7.'..7.'..7. | ..7.'..7.'..7.'..7. | ..7.'..7.'..7.'5678 |
cowbell : | 9..7'..7.'8..7'..7. | 9..7'..7.'8..7'..7. | 9..7'..7.'8..7'..6. | 9..7'..7.'8..7'..7. | 9..7'..7.'8..7'..7. | 9..7'..7.'8..7'..7. | 9..7'..7.'8..7'..7. | 9..7'..7.'9..7'9..7 |
shaker : | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5.4. | 5.4.'5.4.'5.4.'5678 |
tambourine : | ..7.'..7.'..7.'..7. | ..7.'..7.'..7.'..7. | ..7.'..7.'..7.'..7. | ..7.'..7.'..7.'..7. | ..7.'..7.'..7.'..7. | ..7.'..7.'..7.'..7. | ..7.'..7.'..7.'..79 | ..7.'..7.'..7.'5678 |
```
The chorus doubles every offbeat: conga opens on all four 'and's, slaps answer, shaker and tambourine are louder. Bars 1, 2, 5 and 6 are identical. Bar 3 moves the conga to the 'a' of 3 and lightens the cowbell on the 'and' of 4 (2 steps). Bar 4 turns the last beat into a four-note conga run (3 steps). Bar 7 moves the conga answer from the 'and' of 2 to a ghost on the 'a' of 2, and accents the tambourine on the 'a' of 4 (3 steps). Bar 8 runs congas, shaker and tambourine through beats 3 and 4, with the cowbell on beat 3 and 4, into the next section.

## 2. rocksteady

```pattern
style: rocksteady
card: Caribbean/Percussion/rocksteady
genre: Caribbean
subgenre: rocksteady
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
congaOpen : | ....'..5.'....'..6. |
congaMute : | 4...'....'4...'.... |
cowbell : | 8...'....'....'.... |
shaker : | 3.2.'3.2.'3.2.'3.2. |
tambourine : | ....'6...'....'6... |
```
Rocksteady anchor: shaker in soft 8ths, tambourine on beats 2 and 4 (steps 5 and 13), conga open on the 'and' of 2 and 4, conga mute on beat 1 and a single cowbell on beat 1. No 16th motion.

```pattern
style: rocksteady
card: Caribbean/Percussion/rocksteady
genre: Caribbean
subgenre: rocksteady
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
congaOpen : | ....'..5.'....'..6. |
congaMute : | 4...'....'4...'..5. |
cowbell : | 8...'....'....'.... |
shaker : | 3.2.'3.2.'3.2.'3.2. |
tambourine : | ....'6...'....'..6. |
```
Varies grooveA in 2 steps: the tambourine drops the beat-4 shake, and the conga adds a mute on the 'and' of 4 with the tambourine answering on the same step.

```pattern
style: rocksteady
card: Caribbean/Percussion/rocksteady
genre: Caribbean
subgenre: rocksteady
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 82-96
congaOpen : | ....'..5.'....'4567 |9|
congaMute : | 4...'....'4...'.... |.|
cowbell : | 8...'....'....'.... |.|
shaker : | 3.2.'3.2.'3.2.'3.2. |.|
tambourine : | ....'6...'....'.... |.|
```
Keeps the shaker through beat 3, then the conga runs four open tones across beat 4 and lands on a low open tone.

## 3. reggae-one-drop

```pattern
style: reggae-one-drop
card: Caribbean/Percussion/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
congaOpen : | ....'....'7...'.... |
congaMute : | 4...'....'....'.... |
cowbell : | ....'....'8...'.... |
shaker : | 3.2.'3.2.'3.2.'3.2. |
```
One-drop anchor: the bar has one strong percussion event, the conga open and cowbell on beat 3. The conga mute sits on beat 1, the shaker runs soft 8ths and beats 2 and 4 stay empty.

```pattern
style: reggae-one-drop
card: Caribbean/Percussion/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
congaOpen : | ....'..5.'7...'.... |
congaMute : | 4...'....'....'.... |
cowbell : | ....'....'8...'..6. |
shaker : | 3.2.'3.2.'3.2.'3.2. |
```
Varies grooveA in 2 steps: the conga adds a ghost open on the 'and' of 2 and the cowbell answers on the 'and' of 4.

```pattern
style: reggae-one-drop
card: Caribbean/Percussion/reggae-one-drop
genre: Caribbean
subgenre: reggae-one-drop
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
congaOpen : | ....'....'7...'5678 |9|
congaMute : | 4...'....'....'.... |.|
cowbell : | ....'....'8...'.... |.|
shaker : | 3.2.'3.2.'3.2.'3.2. |.|
```
Holds the shaker through beat 3, then the conga runs four open tones across beat 4 and lands on a low open tone; the cowbell and mute stay out of the fill.

## 4. rockers

```pattern
style: rockers
card: Caribbean/Percussion/rockers
genre: Caribbean
subgenre: rockers
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
congaOpen : | ....'..6.'....'..7. |
congaSlap : | ..6.'....'..6.'.... |
cowbell : | 9...'..7.'8...'..7. |
shaker : | 4.3.'4.3.'4.3.'4.3. |
tambourine : | ....'6...'....'6... |
```
Rockers anchor: 16th shaker, cowbell on 1 and 3 with pushes on the 'and' of 2 and 4, conga open on the 'and' of 2 and 4, conga slap on the 'and' of 1 and 3, tambourine on 2 and 4. The beat-3 drop is still the anchor.

```pattern
style: rockers
card: Caribbean/Percussion/rockers
genre: Caribbean
subgenre: rockers
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
congaOpen : | ....'..6.'....'..76 |
congaSlap : | ..6.'....'..6.'.... |
cowbell : | 9...'..7.'8..6'..7. |
shaker : | 4.3.'4.3.'4.3.'4.3. |
tambourine : | ....'6...'....'6... |
```
Varies grooveA in 2 steps: the conga adds a low open on the 'a' of 4 and the cowbell adds the 'a' of 3.

```pattern
style: rockers
card: Caribbean/Percussion/rockers
genre: Caribbean
subgenre: rockers
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 74-86
congaOpen : | ....'..6.'..7.'5678 |9|
congaSlap : | ..6.'....'..6.'.... |.|
cowbell : | 9...'..7.'8...'.... |.|
shaker : | 4.3.'4.3.'4.3.'4.3. |.|
tambourine : | ....'6...'....'6... |.|
```
Keeps the shaker and cowbell through beat 3, then the congas run four open tones across beat 4 and land on a low open tone.

## 5. steppers

```pattern
style: steppers
card: Caribbean/Percussion/steppers
genre: Caribbean
subgenre: steppers
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
congaOpen : | 7...'....'7...'.... |
congaSlap : | ....'7...'....'7... |
cowbell : | 9...'7...'8...'7... |
shaker : | 4.3.'4.3.'4.3.'4.3. |
tambourine : | ....'6...'....'6... |
```
Steppers anchor: cowbell on all four beats, shaker 16ths, conga open on 1 and 3, conga slap on 2 and 4, tambourine on 2 and 4. The cross-stick on 3 stays clear.

```pattern
style: steppers
card: Caribbean/Percussion/steppers
genre: Caribbean
subgenre: steppers
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
congaOpen : | 7.5.'....'7...'.... |
congaSlap : | ....'7...'....'7... |
cowbell : | 9...'7...'8...'7..8 |
shaker : | 4.3.'4.3.'4.3.'4.3. |
tambourine : | ....'6...'....'6... |
```
Varies grooveA in 2 steps: the conga adds a ghost on the 'and' of 1 and the cowbell accents the 'a' of 4.

```pattern
style: steppers
card: Caribbean/Percussion/steppers
genre: Caribbean
subgenre: steppers
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-84
congaOpen : | 7...'....'7...'5678 |9|
congaSlap : | ....'7...'....'.... |.|
cowbell : | 9...'7...'8...'7... |.|
shaker : | 4.3.'4.3.'4.3.'4.3. |.|
tambourine : | ....'6...'....'6... |.|
```
Keeps the four-on-the-floor cowbell through beat 3, then the congas run four open tones across beat 4 and land on a low open tone.

## 6. dub

```pattern
style: dub
card: Caribbean/Percussion/dub
genre: Caribbean
subgenre: dub
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
congaOpen : | ....'....'7...'.... |
congaMute : | 4...'....'....'.... |
cowbell : | ....'....'8...'.... |
shaker : | 2...'....'2...'.... |
```
Dub anchor: two or three events only. Conga mute on beat 1, conga open and cowbell on beat 3, two soft shaker hits. Everything else is space for the delay.

```pattern
style: dub
card: Caribbean/Percussion/dub
genre: Caribbean
subgenre: dub
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
congaOpen : | ....'..5.'7...'.... |
congaMute : | 4...'....'....'.... |
cowbell : | ....'....'8...'.... |
shaker : | 2...'....'2...'..3. |
```
Varies grooveA in 2 steps: the conga adds a ghost on the 'and' of 2 before beat 3 and the shaker adds a tail on the 'and' of 4.

```pattern
style: dub
card: Caribbean/Percussion/dub
genre: Caribbean
subgenre: dub
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
congaOpen : | ....'....'7...'...5 |9|
congaMute : | 4...'....'....'.... |.|
cowbell : | ....'....'8...'.... |.|
shaker : | 2...'....'2...'.... |.|
```
Keeps the single beat-3 open, then adds one short conga on the 'a' of 4 and lands on a low open tone; the mute, cowbell and shaker stay out.

## 7. dancehall

```pattern
style: dancehall
card: Caribbean/Percussion/dancehall
genre: Caribbean
subgenre: dancehall
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
congaOpen : | 7...'....'7...'.... |
congaSlap : | ..6.'....'..6.'.... |
cowbell : | 9...'....'8...'.... |
shaker : | 4.3.'4.3.'4.3.'4.3. |
tambourine : | ....'....'7...'.... |
```
Dancehall anchor: a quantised one-bar loop. Shaker 16ths, cowbell on 1 and 3, conga low on 1 and 3, conga slap on the 'and' of 1 and 3, tambourine on 3. No rolls, no long decays.

```pattern
style: dancehall
card: Caribbean/Percussion/dancehall
genre: Caribbean
subgenre: dancehall
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
congaOpen : | 7...'....'7...'.... |
congaSlap : | ..6.'..5.'..6.'.... |
cowbell : | 9...'....'8...'.... |
shaker : | 4.3.'4.3.'4.3.'4.3. |
tambourine : | ....'....'7...'..6. |
```
Varies grooveA in 2 steps: the conga slap moves to the 'and' of 2 and the tambourine answers on the 'and' of 4.

```pattern
style: dancehall
card: Caribbean/Percussion/dancehall
genre: Caribbean
subgenre: dancehall
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-108
congaOpen : | 7...'....'7...'5678 |9|
congaSlap : | ..6.'....'..6.'.... |.|
cowbell : | 9...'....'8...'.... |.|
shaker : | 4.3.'4.3.'4.3.'4.3. |.|
tambourine : | ....'....'7...'.... |.|
```
Keeps the riddim loop through beat 3, then the conga runs four low notes across beat 4 and lands on a low open tone.

## 8. soca

```pattern
style: soca
card: Caribbean/Percussion/soca
genre: Caribbean
subgenre: soca
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
congaOpen : | 7...'..6.'7...'..7. |
congaSlap : | ..7.'....'..7.'.... |
cowbell : | 9...'..7.'9...'..7. |
shaker : | 5.4.'5.4.'5.4.'5.4. |
tambourine : | ..6.'..6.'..6.'..6. |
```
Soca anchor: iron on 1 and 3 with pushes on the 'and' of 2 and 4, 16th shaker, conga open on 1, 3 and the offbeats, conga slap on the 'and' of 1 and 3, tambourine on every offbeat. The iron carries the timeline.

```pattern
style: soca
card: Caribbean/Percussion/soca
genre: Caribbean
subgenre: soca
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
congaOpen : | 7...'..6.'7...'..76 |
congaSlap : | ..7.'....'..7.'.... |
cowbell : | 9...'..7.'9..6'..7. |
shaker : | 5.4.'5.4.'5.4.'5.4. |
tambourine : | ..6.'..6.'..6.'..6. |
```
Varies grooveA in 2 steps: the conga adds a low open on the 'a' of 4 and the iron adds the 'a' of 3.

```pattern
style: soca
card: Caribbean/Percussion/soca
genre: Caribbean
subgenre: soca
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 150-161
congaOpen : | 7...'..6.'7...'5678 |9|
congaSlap : | ..7.'....'..7.'.... |.|
cowbell : | 9...'..7.'9...'..7. |.|
shaker : | 5.4.'5.4.'5.4.'5.4. |.|
tambourine : | ..6.'..6.'..6.'..6. |.|
```
Keeps the iron and shaker through beat 3, then the congas run four open tones across beat 4 and land on a low open tone.

## 9. calypso

```pattern
style: calypso
card: Caribbean/Percussion/calypso
genre: Caribbean
subgenre: calypso
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
congaOpen : | ....'..6.'....'..6. |
congaSlap : | ..6.'....'..6.'.... |
cowbell : | 8...'....'7...'.... |
shaker : | 3.2.'3.2.'3.2.'3.2. |
tambourine : | ....'6...'....'6... |
```
Calypso anchor: iron on 1 and 3, shaker in 8ths, conga open on the 'and' of 2 and 4, conga slap on the 'and' of 1 and 3, tambourine on 2 and 4. Relaxed, with no 16th shaker.

```pattern
style: calypso
card: Caribbean/Percussion/calypso
genre: Caribbean
subgenre: calypso
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
congaOpen : | ....'..6.'..4.'..6. |
congaSlap : | ..6.'....'..6.'.... |
cowbell : | 8...'....'7...'.... |
shaker : | 3.2.'3.2.'3.2.'3.2. |
tambourine : | ....'6...'....'...6 |
```
Varies grooveA in 3 steps: the conga adds a soft open on the 'and' of 3, the tambourine drops the beat-4 shake and answers on the 'a' of 4.

```pattern
style: calypso
card: Caribbean/Percussion/calypso
genre: Caribbean
subgenre: calypso
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-128
congaOpen : | ....'..6.'....'4567 |9|
congaSlap : | ..6.'....'..6.'.... |.|
cowbell : | 8...'....'7...'.... |.|
shaker : | 3.2.'3.2.'3.2.'3.2. |.|
tambourine : | ....'5...'....'.... |.|
```
Keeps the iron and shaker through beat 3, then the conga runs four open tones across beat 4 and lands on a low open tone.

## 10. zouk

```pattern
style: zouk
card: Caribbean/Percussion/zouk
genre: Caribbean
subgenre: zouk
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
congaOpen : | ..6.'..6.'..6.'..6. |
congaSlap : | ....'7...'....'7... |
cowbell : | 9...'....'8...'.... |
clave : | ..77'..77'..77'..77 |
shaker : | 5.4.'5.4.'5.4.'5.4. |
```
Zouk anchor: the ti-bwa on the woodblock (clave lane) on the 'and' of each beat plus the 16th after, 16th shaker, cowbell on 1 and 3, conga open on every offbeat 8th and conga slap on 2 and 4.

```pattern
style: zouk
card: Caribbean/Percussion/zouk
genre: Caribbean
subgenre: zouk
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
congaOpen : | ..6.'..6.'..6.'..67 |
congaSlap : | ....'7...'....'7... |
cowbell : | 9...'....'8...'.... |
clave : | ..77'..77'..77'..67 |
shaker : | 5.4.'5.4.'5.4.'5.4. |
```
Varies grooveA in 2 steps: the conga adds a low open on the 'a' of 4 and the ti-bwa lightens the 'and' of 4.

```pattern
style: zouk
card: Caribbean/Percussion/zouk
genre: Caribbean
subgenre: zouk
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 140-158
congaOpen : | ..6.'..6.'..6.'5678 |9|
congaSlap : | ....'7...'....'7... |.|
cowbell : | 9...'....'8...'.... |.|
clave : | ..77'..77'..77'..77 |.|
shaker : | 5.4.'5.4.'5.4.'5.4. |.|
```
Keeps the ti-bwa and shaker through beat 3, then the congas run four open tones across beat 4 and land on a low open tone.
