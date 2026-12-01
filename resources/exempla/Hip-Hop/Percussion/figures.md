# Hip-Hop / Percussion: Pattern Figures

Structure-only idiomatic percussion figures for all eight Hip-Hop styles. Boom-bap is written on the 16th-triplet grid at 24 steps per bar with 6+6+6+6 grouping; every other style is on the 16th grid at 16 steps with 4+4+4+4 grouping. Percussion lanes use one character per step: `.` rest, 1-3 ghost, 4-6 normal, 7-9 accent. Each lane is one real instrument, groups are separated by `'` and bars by `|`. Real timing and velocity feel come from recorded performances; these blocks carry stroke placement and density only.

## 1. boom-bap (first style, 24 steps, swung 16ths)

```pattern
style: boom-bap
card: Hip-Hop/Percussion/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
tambourine : | 5..4..'7..4..'5..4..'7..4.. |
shaker     : | 3.3.3.'3.3.3.'3.3.3.'3.3.3. |
cowbell    : | 7.....'......'...5..'...... |
```
Main boom-bap percussion loop: the tambourine doubles the swung 8th hats and accents beats 2 and 4, the shaker runs triplet 8ths, and the cowbell marks beat 1 and the '&' of 3.

```pattern
style: boom-bap
card: Hip-Hop/Percussion/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
tambourine : | 5..4..'7..4.5'5..4..'7..4.. |
shaker     : | 3.3.3.'3.3.33'3.3.3.'3.3.3. |
cowbell    : | 7.....'......'...5..'.....5 |
```
Varies grooveA in 3 steps: the tambourine adds a pickup at the end of the second triplet group, the shaker adds a ghost on the same step, and the cowbell answers on the last triplet of beat 4.

```pattern
style: boom-bap
card: Hip-Hop/Percussion/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
tambourine : | 5..4..'7..4..'5..4..'56789. | . |
shaker     : | 3.3.3.'3.3.3.'3.3.3.'343434 | . |
cowbell    : | 7.....'......'...5..'..6... | 9 |
```
Holds the loop through beat 3, rolls tambourine and shaker through beat 4, and lands on the cowbell.

```pattern
style: boom-bap
card: Hip-Hop/Percussion/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
progression: | Am7 | Am7 | Fmaj7 | Fmaj7 | Dm7 | Dm7 | E7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
tambourine : | 5..4..'7..4..'5..4..'7..4.. | 5..4..'7..4..'5..4..'7..4.. | 5..4..'7..4.6'5..4..'7..4.. | 5..4..'7..4..'5..4..'7..456 | 5..4..'7..4..'5..4..'7..4.. | 5..4..'7..4..'5..4..'7..4.. | 5..4..'7..4..'5..4.6'7..4.. | 5..4..'7..4..'5..4..'56789. |
shaker     : | 3.3.3.'3.3.3.'3.3.3.'3.3.3. | 3.3.3.'3.3.3.'3.3.3.'3.3.3. | 3.3.3.'3.3.3.'3.3.3.'3.3.3. | 3.3.3.'3.3.3.'3.3.3.'3.3.3. | 3.3.3.'3.3.3.'3.3.3.'3.3.3. | 3.3.3.'3.3.3.'3.3.3.'3.3.3. | 3.3.3.'3.3.3.'3.3.3.'3.3.34 | 3.3.3.'3.3.3.'3.3.3.'343434 |
cowbell    : | 7.....'......'...5..'...... | 7.....'......'...5..'...... | 7..5..'......'...5..'...... | 7.....'......'...5..'...... | 7.....'......'...5..'...... | 7.....'......'...5..'...... | 7.....'......'...5..'....5. | 7.....'......'...5..'..6789 |
```
Bars 1, 2, 5 and 6 anchor the loop. Bar 3 adds a tambourine pickup at the end of beat 2 and a cowbell on the '&' of 1 (2 steps). Bar 4 keeps the loop to beat 3 and answers with a tambourine pickup on the last two triplets of beat 4 (2 steps). Bar 7 adds a tambourine answer at the end of beat 3, a shaker ghost on the last triplet of beat 4, and a cowbell answer late in beat 4 (3 steps). Bar 8 rolls tambourine, shaker and cowbell through beat 4 into the hook.

```pattern
style: boom-bap
card: Hip-Hop/Percussion/boom-bap
genre: Hip-Hop
subgenre: boom-bap
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 86-92
progression: | Am7 | Fmaj7 | Cmaj7 | G | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
tambourine : | 6..6..'6..6..'6..6..'6..6.. | 6..6..'6..6..'6..6..'6..6.. | 6..6..'6..6.5'6..6..'6..6.. | 6..6..'6..6..'6..6..'6..678 | 6..6..'6..6..'6..6..'6..6.. | 6..6..'6..6..'6..6..'6..6.. | 6..6..'6..6..'6..6.8'6..6.. | 6..6..'6..6..'6..6..'6789.. |
shaker     : | 454545'454545'454545'454545 | 454545'454545'454545'454545 | 454545'454545'454545'454545 | 454545'454545'454545'454545 | 454545'454545'454545'454545 | 454545'454545'454545'454545 | 454545'454545'454546'454545 | 454545'454545'454545'676767 |
cowbell    : | 7..5..'......'7..5..'...... | 7..5..'......'7..5..'...... | 7..5..'....6.'7..5..'...... | 7..5..'......'7..5..'...... | 7..5..'......'7..5..'...... | 7..5..'......'7..5..'...... | 7..5..'......'7..5..'...... | 7..5..'......'7..5..'5.6.7. |
```
Lifts over verse8 with 8th-note tambourine, triplet shaker and a louder cowbell. Bars 1, 2, 5 and 6 are identical. Bar 3 adds a tambourine 16th at the end of beat 2 and a cowbell on the '&' of 2 (2 steps). Bar 4 adds two tambourine 16ths in the last triplet group (2 steps). Bar 7 accents the shaker and tambourine at the end of beat 3 (2 steps). Bar 8 rolls tambourine, shaker and cowbell through beat 4 into the last hit.

## 2. g-funk

```pattern
style: g-funk
card: Hip-Hop/Percussion/g-funk
genre: Hip-Hop
subgenre: g-funk
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
cabasa     : | 3.4.'3.4.'3.4.'3.4. |
tambourine : | ....'7...'....'7... |
cowbell    : | 6...'....'..5.'.... |
```
Main G-funk percussion bed: lazy cabasa 8ths, tambourine on beats 2 and 4, and a low cowbell on beat 1 and the '&' of 3.

```pattern
style: g-funk
card: Hip-Hop/Percussion/g-funk
genre: Hip-Hop
subgenre: g-funk
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
cabasa     : | 3.4.'3.44'3.4.'3.4. |
tambourine : | ....'7...'....'78.. |
cowbell    : | 6...'....'..5.'..5. |
```
Varies grooveA in 3 steps: the cabasa adds a second hit on the 'a' of 2, the tambourine adds a 16th on the 'e' of 4, and the cowbell answers on the '&' of 4.

```pattern
style: g-funk
card: Hip-Hop/Percussion/g-funk
genre: Hip-Hop
subgenre: g-funk
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-98
cabasa     : | 3.4.'3.4.'3.4.'3456 | . |
tambourine : | ....'7...'....'7.89 | . |
cowbell    : | 6...'....'..5.'..67 | 9 |
```
Keeps the bed through beat 3, rolls cabasa and tambourine through beat 4, and lands on the cowbell.

## 3. southern-bounce

```pattern
style: southern-bounce
card: Hip-Hop/Percussion/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
cowbell    : | 7.7.'5.7.'7.7.'5.7. |
tambourine : | 4.4.'4.4.'4.4.'4.4. |
shaker     : | 3434'3434'3434'3434 |
```
Main bounce percussion: the cowbell plays the bounce cell on 1 and the '&' of 1, then 3 and the '&' of 3, with lower answers on beats 2 and 4; the tambourine doubles the 8ths and the shaker runs 16ths.

```pattern
style: southern-bounce
card: Hip-Hop/Percussion/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
cowbell    : | 7.7.'5.77'7.7.'5.7. |
tambourine : | 4.4.'4.4.'4.4.'4.7. |
shaker     : | 3434'3434'3434'3436 |
```
Varies grooveA in 3 steps: the bell doubles the second hit of beat 2, the tambourine accents the '&' of 4, and the shaker pushes a 16th on the 'a' of 4.

```pattern
style: southern-bounce
card: Hip-Hop/Percussion/southern-bounce
genre: Hip-Hop
subgenre: southern-bounce
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-102
cowbell    : | 7.7.'5.7.'7.7.'5678 | 9 |
tambourine : | 4.4.'4.4.'4.4.'4.56 | . |
shaker     : | 3434'3434'3434'3456 | . |
```
Holds the bounce through beat 3, then rolls bell, tambourine and shaker through beat 4 and lands on the bell.

## 4. trap

```pattern
style: trap
card: Hip-Hop/Percussion/trap
genre: Hip-Hop
subgenre: trap
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
shaker     : | 5.5.'5.5.'5.5.'5.5. |
tambourine : | ....'....'7...'.... |
cabasa     : | ..3.'..3.'..3.'..3. |
```
Main trap percussion bed: shaker 8ths, tambourine on the felt beat 3, and a cabasa ghost on the '&' of each beat.

```pattern
style: trap
card: Hip-Hop/Percussion/trap
genre: Hip-Hop
subgenre: trap
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
shaker     : | 5.5.'5.5.'5.5.'5.56 |
tambourine : | ....'....'7...'...4 |
cabasa     : | ..3.'..3.'..34'..3. |
```
Varies grooveA in 3 steps: the shaker adds a 16th roll at the end of beat 4, the tambourine adds a 16th before the bar line, and the cabasa adds a ghost on the 'a' of 3.

```pattern
style: trap
card: Hip-Hop/Percussion/trap
genre: Hip-Hop
subgenre: trap
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
shaker     : | 5.5.'5.5.'5.5.'5678 | . |
tambourine : | ....'....'7...'..67 | 9 |
cabasa     : | ..3.'..3.'..3.'..45 | . |
```
Keeps the sparse bed to beat 3, rolls shaker and cabasa through beat 4, and lands on the tambourine.

## 5. drill

```pattern
style: drill
card: Hip-Hop/Percussion/drill
genre: Hip-Hop
subgenre: drill
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
shaker     : | 5..4'5...'5..4'5... |
tambourine : | ....'....'7...'.... |
```
Main drill percussion: a broken shaker figure with a gap on the 'a' of 1 and across the 'e' and '&' of 3, and a tambourine on beat 3 alone.

```pattern
style: drill
card: Hip-Hop/Percussion/drill
genre: Hip-Hop
subgenre: drill
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
shaker     : | 5..4'5..4'5..4'5... |
tambourine : | ....'....'7...'...4 |
```
Varies grooveA in 2 steps: the shaker fills the 'a' of 2 and the tambourine adds a 16th before the bar line.

```pattern
style: drill
card: Hip-Hop/Percussion/drill
genre: Hip-Hop
subgenre: drill
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-144
shaker     : | 5..4'5...'5.34'5678 | . |
tambourine : | ....'....'7...'..67 | 9 |
```
Keeps the broken figure to beat 3, rolls shaker through beat 4, and lands on the tambourine.

## 6. lo-fi

```pattern
style: lo-fi
card: Hip-Hop/Percussion/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
shaker     : | 2.3.'2.3.'2.3.'2.3. |
tambourine : | ....'3...'....'3... |
cabasa     : | 1..2'1..2'1..2'1..2 |
```
Main lo-fi percussion: lazy shaker 8ths at 2-3, a soft tambourine on beats 2 and 4, and a low cabasa shadow on each beat and its 'a'.

```pattern
style: lo-fi
card: Hip-Hop/Percussion/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
shaker     : | 2.3.'2.34'2.3.'2.3. |
tambourine : | ....'3...'....'3..4 |
cabasa     : | 1..2'1..2'1.32'1..2 |
```
Varies grooveA in 3 steps: the shaker adds a ghost on the 'a' of 2, the tambourine adds a soft 16th before the bar line, and the cabasa adds a shadow on the '&' of 3.

```pattern
style: lo-fi
card: Hip-Hop/Percussion/lo-fi
genre: Hip-Hop
subgenre: lo-fi
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-84
shaker     : | 2.3.'2.3.'2.3.'2345 | . |
tambourine : | ....'3...'....'3.45 | 9 |
cabasa     : | 1..2'1..2'1..2'1.23 | . |
```
Keeps the soft bed to beat 3, rolls shaker and cabasa through beat 4, and lands on the tambourine.

## 7. jazz-rap

```pattern
style: jazz-rap
card: Hip-Hop/Percussion/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-102
shaker    : | 3.4.'3.4.'3.4.'3.4. |
cabasa    : | ....'3.4.'....'3.4. |
congaOpen : | 6...'....'..5.'.... |
```
Main jazz-rap percussion: a light shaker 8th pulse, a brushed cabasa on the offbeats, and a soft conga on beat 1 and the '&' of 3.

```pattern
style: jazz-rap
card: Hip-Hop/Percussion/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-102
shaker    : | 3.4.'3.4.'3.4.'3.45 |
cabasa    : | ....'3.4.'...5'3.4. |
congaOpen : | 6...'..4.'..5.'.... |
```
Varies grooveA in 3 steps: the shaker lifts the last 16th, the cabasa answers on the 'a' of 3, and the conga adds a soft tone on the '&' of 2.

```pattern
style: jazz-rap
card: Hip-Hop/Percussion/jazz-rap
genre: Hip-Hop
subgenre: jazz-rap
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-102
shaker    : | 3.4.'3.4.'3.4.'3434 | . |
cabasa    : | ....'3.4.'....'..45 | . |
congaOpen : | 6...'....'..5.'6.78 | 9 |
```
Keeps the light bed to beat 3, rolls shaker and cabasa through beat 4, and lands on the conga.

## 8. phonk

```pattern
style: phonk
card: Hip-Hop/Percussion/phonk
genre: Hip-Hop
subgenre: phonk
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
cowbell    : | 7.7.'..5.'7.7.'..5. |
shaker     : | 4.4.'4.4.'4.4.'4.4. |
tambourine : | ....'6...'....'6... |
```
Main phonk percussion: the cowbell riff on 1 and the '&' of 1, answered on the '&' of 2, then 3 and the '&' of 3, answered on the '&' of 4; a dirty shaker on 8ths, and a tambourine on beats 2 and 4.

```pattern
style: phonk
card: Hip-Hop/Percussion/phonk
genre: Hip-Hop
subgenre: phonk
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
cowbell    : | 7.7.'..56'7.7.'..5. |
shaker     : | 4.4.'4.4.'4.46'4.4. |
tambourine : | ....'6...'....'6.7. |
```
Varies grooveA in 3 steps: the bell adds a low answer on the 'a' of 2, the shaker pushes a 16th on the 'a' of 3, and the tambourine adds a hit on the '&' of 4.

```pattern
style: phonk
card: Hip-Hop/Percussion/phonk
genre: Hip-Hop
subgenre: phonk
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 136-146
cowbell    : | 7.7.'..5.'7.7.'6789 | 9 |
shaker     : | 4.4.'4.4.'4.4.'4567 | . |
tambourine : | ....'6...'....'6.78 | . |
```
Holds the riff to beat 3, rolls bell, shaker and tambourine through beat 4, and lands on the cowbell.
