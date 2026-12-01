# Balkan / Percussion: Pattern Figures

Structure-only figures for the twelve Balkan dance styles, one real instrument per lane. The low tapan head plays the dum, the high head the tek, and the tambourine or def keeps the pulse; cocek adds darbuka and cowbell, Serbian brass uses a dobos snare and bass drum. One character per step, `.` is a rest, 1 to 3 a ghost, 4 to 6 a normal stroke, 7 to 9 an accent, `'` between groups and `|` between bars. Real timing and velocity come from recorded players (see `sources.md`); these blocks carry stroke placement only.

## 1. kopanitsa

```pattern
style: kopanitsa
card: Balkan/Percussion/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: grooveA
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
tapanLow   : | 8...'7...'8.....'7...'8... |
tapanHigh  : | ..6.'..6.'..7...'..6.'..7. |
tambourine : | 5.4.'5.4.'5.4.4.'5.4.'5.4. |
```
Main kopanitsa tapan: the low head plays the dum on 1, 5, 9, 15 and 19, the high head answers with the tek on 3, 7, 11, 17 and 21, and the tambourine keeps the eighth pulse with the group heads accented.

```pattern
style: kopanitsa
card: Balkan/Percussion/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: grooveB
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
tapanLow   : | 8...'7...'8.....'7...'8... |
tapanHigh  : | ..6.'..6.'..7.3.'..6.'..7. |
tambourine : | 5.4.'5.4.'5.4.4.'5.4.'5.46 |
```
Varies grooveA in 2 steps: a ghost tek at 13 inside the 3-group and a tambourine accent on the last eighth (22).

```pattern
style: kopanitsa
card: Balkan/Percussion/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: fill1Bar
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
tapanLow   : | 8...'7...'8.....'7...'8... | 9 |
tapanHigh  : | ..6.'..6.'..7...'..6.'.677 | . |
tambourine : | 5.4.'5.4.'5.4.4.'5.4.'5.4. | . |
```
Full bar of the main pattern with a high-drum answer at 20 and 22 through the last group, then one landing dum on 1.

```pattern
style: kopanitsa
card: Balkan/Percussion/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: verse8
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
progression: | Dm | Dm | Gm | Dm | A7 | Dm | Gm | A7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
tapanLow   : | 8...'7...'8.....'7...'8... | 8...'7...'8.....'7...'8... | 8...'7...'8.....'7...'8... | 8...'7...'8.....'7...'8... | 8...'7...'8.....'7...'8... | 8...'7...'8.....'7...'8... | 8...'7...'8.....'7...'8... | 8...'7...'8.....'7...'8... |
tapanHigh  : | ..6.'..6.'..7...'..6.'..7. | ..6.'..6.'..7...'..6.'..7. | ..6.'..6.'..7.3.'..6.'..7. | ..6.'..6.'..7...'..6.'.675 | ..6.'..6.'..7...'..6.'..7. | ..6.'..6.'..7...'..6.'..7. | ..6.'..6.'..7.4.'..6.'..7. | ..6.'..6.'..7...'..78'7779 |
tambourine : | 5.4.'5.4.'5.4.4.'5.4.'5.4. | 5.4.'5.4.'5.4.4.'5.4.'5.4. | 5.4.'5.4.'5.4.4.'5.4.'5.46 | 5.4.'5.4.'5.4.4.'5.4.'5.4. | 5.4.'5.4.'5.4.4.'5.4.'5.4. | 5.4.'5.4.'5.4.4.'5.4.'5.4. | 5.4.'5.4.'5.4.4.'6.4.'5.4. | 5.4.'5.4.'5.4.4.'5.4.'5.4. |
```
Bars 1, 2, 5 and 6 hold the kopanitsa anchor. Bar 3 adds a ghost tek at 13 and a tambourine accent at 22. Bar 4 answers inside the last group with teks at 20 and 22. Bar 7 repeats the ghost tek at 13 and lifts the tambourine at 15. Bar 8 runs the high drum through the last two groups (17, 18, 19, 20 and 22) into the next section.

```pattern
style: kopanitsa
card: Balkan/Percussion/kopanitsa
genre: Balkan
subgenre: kopanitsa
part: chorus8
meter: 11/8
grouping: 4+4+6+4+4
grid: 16th
tempo: 124-146
progression: | Dm | Bb | Gm | A7 | Dm | Bb | Gm | A7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
tapanLow   : | 9...'8...'9.....'8...'9... | 9...'8...'9.....'8...'9... | 9...'8...'9.....'8...'9... | 9...'8...'9.....'8...'9... | 9...'8...'9.....'8...'9... | 9...'8...'9.....'8...'9... | 9...'8...'9....7'8...'9... | 9...'8...'9.....'8...'9..8 |
tapanHigh  : | ..8.'..8.'..8.3.'..8.'..9. | ..8.'..8.'..8.3.'..8.'..9. | ..8.'..8.'..8.5.'..8.'..9. | ..8.'..8.'..8.3.'..8.'.796 | ..8.'..8.'..8.3.'..8.'..9. | ..8.'..8.'..8.3.'..8.'..9. | ..8.'..8.'..8.3.'..8.'7.9. | ..8.'..8.'..8.3.'..88'9899 |
tambourine : | 6444'6444'644444'6444'6444 | 6444'6444'644444'6444'6444 | 6444'6444'644444'6444'6448 | 6444'6444'644444'6444'6444 | 6444'6444'644444'6444'6444 | 6444'6444'644444'6444'6444 | 6444'6444'644444'6444'6444 | 6444'6444'644444'6444'6444 |
```
The chorus doubles the tambourine to sixteenths and lifts every dum and tek. Bars 1, 2, 5 and 6 are identical. Bar 3 opens the ghost tek at 13 to a normal stroke and accents 22. Bar 4 answers with teks at 20 and 22. Bar 7 adds a low ghost at 14 and a high answer at 19. Bar 8 fills 18, 19, 20 and 22 and lands on the next downbeat.

## 2. ruchenitsa

```pattern
style: ruchenitsa
card: Balkan/Percussion/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: grooveA
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
tapanLow   : | 8...'7...'8..... |
tapanHigh  : | ..6.'..6.'..7.6. |
tambourine : | 5.4.'5.4.'5.4.4. |
```
Main ruchenitsa pattern: dum on 1, 5 and 9, tek on 3, 7, 11 and 13, tambourine on the eighth pulse, so the long 3-group reads dum-tek-tek.

```pattern
style: ruchenitsa
card: Balkan/Percussion/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: grooveB
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
tapanLow   : | 8...'7...'8....2 |
tapanHigh  : | ..6.'..6.'..7.6. |
tambourine : | 5.4.'5.4.'5.4.46 |
```
Varies grooveA in 1 step: a ghost dum pickup and a tambourine accent together on the last eighth (14).

```pattern
style: ruchenitsa
card: Balkan/Percussion/ruchenitsa
genre: Balkan
subgenre: ruchenitsa
part: fill1Bar
meter: 7/8
grouping: 4+4+6
grid: 16th
tempo: 150-172
tapanLow   : | 8...'7...'8..... | 9 |
tapanHigh  : | ..6.'..6.'..7768 | . |
tambourine : | 5.4.'5.4.'5.4.4. | . |
```
Full bar of the pattern with the high drum climbing at 12 and 14 through the 3-group, then one landing dum on 1.

## 3. lesnoto

```pattern
style: lesnoto
card: Balkan/Percussion/lesnoto
genre: Balkan
subgenre: lesnoto
part: grooveA
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
tapanLow   : | 8.....'7...'8... |
tapanHigh  : | ..5.4.'..5.'..4. |
tambourine : | 5.....'4...'4... |
```
Main lesnoto pattern: a heavy dum on 1, 7 and 11, teks on 3, 5, 9 and 13, and a tambourine that marks only the group heads so the long 6-step group stays open.

```pattern
style: lesnoto
card: Balkan/Percussion/lesnoto
genre: Balkan
subgenre: lesnoto
part: grooveB
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
tapanLow   : | 8.....'7...'8... |
tapanHigh  : | ..5.4.'..5.'..43 |
tambourine : | 5...5.'4...'4... |
```
Varies grooveA in 2 steps: a ghost tek at 14 closing the bar and a tambourine lift on 5 inside the long group.

```pattern
style: lesnoto
card: Balkan/Percussion/lesnoto
genre: Balkan
subgenre: lesnoto
part: fill1Bar
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 96-118
tapanLow   : | 8.....'7...'8... | 9 |
tapanHigh  : | ..5.4.'..5.'.647 | . |
tambourine : | 5.....'4...'4... | . |
```
Full bar of the pattern with the high drum answering at 12 and 14 in the last group, then one landing dum on 1.

## 4. daichovo

```pattern
style: daichovo
card: Balkan/Percussion/daichovo
genre: Balkan
subgenre: daichovo
part: grooveA
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
tapanLow   : | 8...'7...'8...'8..... |
tapanHigh  : | ..6.'..6.'..7.'..6.7. |
tambourine : | 5.4.'5.4.'5.4.'5.4.4. |
```
Main daichovo pattern: dum on 1, 5, 9 and 13, tek on 3, 7, 11, 15 and 17, tambourine on the eighth pulse, and the long last group left to the high drum.

```pattern
style: daichovo
card: Balkan/Percussion/daichovo
genre: Balkan
subgenre: daichovo
part: grooveB
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
tapanLow   : | 8...'7...'8...'8..... |
tapanHigh  : | ..6.'..6.'..7.'..6.73 |
tambourine : | 5.4.'5.4.'5.4.'5.4.46 |
```
Varies grooveA in 1 step: a ghost tek and a tambourine accent together at 18 inside the long group.

```pattern
style: daichovo
card: Balkan/Percussion/daichovo
genre: Balkan
subgenre: daichovo
part: fill1Bar
meter: 9/8
grouping: 4+4+4+6
grid: 16th
tempo: 128-148
tapanLow   : | 8...'7...'8...'8..... | 9 |
tapanHigh  : | ..6.'..6.'..7.'..6778 | . |
tambourine : | 5.4.'5.4.'5.4.'5.4.4. | . |
```
Full bar of the pattern with the high drum answering at 16 and 18 through the long group, then one landing dum on 1.

## 5. elenino-horo

```pattern
style: elenino-horo
card: Balkan/Percussion/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: grooveA
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
tapanLow   : | 8...'7...'7...'8...'7...'8..... |
tapanHigh  : | ..6.'..6.'..6.'..6.'..6.'..7.7. |
tambourine : | 5.4.'5.4.'5.4.'5.4.'5.4.'5.4.4. |
```
Main elenino pattern: a dum on each of the six group heads (1, 5, 9, 13, 17 and 21), a tek on the second eighth of each group (3, 7, 11, 15, 19, 23 and 25), and a light tambourine on the eighth pulse.

```pattern
style: elenino-horo
card: Balkan/Percussion/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: grooveB
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
tapanLow   : | 8...'7...'7...'8...'7...'8..... |
tapanHigh  : | ..6.'..6.'..6.'..6.'..6.'..7.73 |
tambourine : | 5.4.'5.4.'5.4.'5.4.'5.6.'5.4.4. |
```
Varies grooveA in 2 steps: a ghost tek at 26 in the long last group and a tambourine accent at 19.

```pattern
style: elenino-horo
card: Balkan/Percussion/elenino-horo
genre: Balkan
subgenre: elenino-horo
part: fill1Bar
meter: 13/8
grouping: 4+4+4+4+4+6
grid: 16th
tempo: 138-160
tapanLow   : | 8...'7...'7...'8...'7...'8..... | 9 |
tapanHigh  : | ..6.'..6.'..6.'..6.'..6.'..7778 | . |
tambourine : | 5.4.'5.4.'5.4.'5.4.'5.4.'5.4.4. | . |
```
Full bar of the pattern with the high drum climbing at 24 and 26 through the long last group, then one landing dum on 1.

## 6. paidushko

```pattern
style: paidushko
card: Balkan/Percussion/paidushko
genre: Balkan
subgenre: paidushko
part: grooveA
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
tapanLow   : | 8...'7..... |
tapanHigh  : | ..4.'..5.6. |
tambourine : | 5.4.'5.4.4. |
```
Main paidushko pattern: dum on 1 and 5, tek on 3, 7 and 9, tambourine on the eighth pulse; the short first group and the long second group are kept unequal.

```pattern
style: paidushko
card: Balkan/Percussion/paidushko
genre: Balkan
subgenre: paidushko
part: grooveB
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
tapanLow   : | 8...'7..... |
tapanHigh  : | ..4.'..5.63 |
tambourine : | 5.4.'5.6.4. |
```
Varies grooveA in 2 steps: a ghost tek at 10 on the last sixteenth and a tambourine accent at 7.

```pattern
style: paidushko
card: Balkan/Percussion/paidushko
genre: Balkan
subgenre: paidushko
part: fill1Bar
meter: 5/8
grouping: 4+6
grid: 16th
tempo: 150-172
tapanLow   : | 8...'7..... | 9 |
tapanHigh  : | ..4.'..5667 | . |
tambourine : | 5.4.'5.4.4. | . |
```
Full bar of the pattern with the high drum answering at 8 and 10 through the long group, then one landing dum on 1.

## 7. pravo-horo

```pattern
style: pravo-horo
card: Balkan/Percussion/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: grooveA
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
tapanLow   : | 8...'7... |
tapanHigh  : | .45.'.45. |
tambourine : | 5.4.'4.4. |
```
Main pravo pattern: dum on 1 and 5, tek on 3 and 7 with a light sixteenth answer on 2 and 6, tambourine on the two beats, so the second beat lifts instead of marching.

```pattern
style: pravo-horo
card: Balkan/Percussion/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: grooveB
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
tapanLow   : | 8...'7... |
tapanHigh  : | .45.'.453 |
tambourine : | 5.45'4.4. |
```
Varies grooveA in 2 steps: a ghost tek at 8 on the last sixteenth and a tambourine lift at 4.

```pattern
style: pravo-horo
card: Balkan/Percussion/pravo-horo
genre: Balkan
subgenre: pravo-horo
part: fill1Bar
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 108-128
tapanLow   : | 8...'7... | 9 |
tapanHigh  : | .45.'.657 | . |
tambourine : | 5.4.'4.4. | . |
```
Full bar of the pattern with the high drum answering at 6 and 8 on the second beat, then one landing dum on 1.

## 8. cocek

```pattern
style: cocek
card: Balkan/Percussion/cocek
genre: Balkan
subgenre: cocek
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
tapanLow   : | 8...'..7.'7...'.... |
tapanHigh  : | ..6.'....'..6.'7.6. |
darbukaDum : | 8...'....'7...'.... |
darbukaTek : | ...5'....'...6'...5 |
cowbell    : | ...4'...4'...4'...4 |
tambourine : | 5.4.'4.4.'5.4.'4.4. |
```
Main cocek section: tapan low on 1, 7 and 9, tapan high on 3, 11, 13 and 15, darbuka dum on 1 and 9, darbuka tek on 4, 12 and 16, cowbell on the offbeats and tambourine on the eighth pulse.

```pattern
style: cocek
card: Balkan/Percussion/cocek
genre: Balkan
subgenre: cocek
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
tapanLow   : | 8...'..7.'7...'.... |
tapanHigh  : | ..6.'3...'..6.'7.6. |
darbukaDum : | 8...'....'7...'.... |
darbukaTek : | ...5'....'...6'...5 |
cowbell    : | ...4'...4'...4'...4 |
tambourine : | 5.4.'4.4.'5.4.'4.46 |
```
Varies grooveA in 2 steps: a ghost tapan tek at 5 on the and of 2 and a tambourine accent at 16.

```pattern
style: cocek
card: Balkan/Percussion/cocek
genre: Balkan
subgenre: cocek
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-124
tapanLow   : | 8...'..7.'7...'.... | 9 |
tapanHigh  : | ..6.'....'..6.'7768 | . |
darbukaDum : | 8...'....'7...'.... | . |
darbukaTek : | ...5'....'...6'...6 | . |
cowbell    : | ...4'...4'...4'...4 | . |
tambourine : | 5.4.'4.4.'5.4.'4.4. | . |
```
Full bar of the section with the tapan and darbuka answering at 14 and 16 on beat 4, then one landing dum on 1.

## 9. serbian-brass

```pattern
style: serbian-brass
card: Balkan/Percussion/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: grooveA
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
tapanLow : | 8...'7... |
snare    : | ..6.'..67 |
```
Serbian brass percussion: bass drum on 1 and 5 and the dobos snare on 3, 7 and the tek-tek pair at 7 and 8, with no tambourine or cowbell in the pure trubacki line-up.

```pattern
style: serbian-brass
card: Balkan/Percussion/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: grooveB
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
tapanLow : | 8...'7.3. |
snare    : | ..64'..67 |
```
Varies grooveA in 2 steps: a ghost bass-drum stroke at 7 and a soft snare on 4.

```pattern
style: serbian-brass
card: Balkan/Percussion/serbian-brass
genre: Balkan
subgenre: serbian-brass
part: fill1Bar
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 120-140
tapanLow : | 8...'7... | 9 |
snare    : | ..6.'6.68 | . |
```
Full bar of the march with the snare answering at 5 and 8 on beat 2, then one landing bass drum on 1.

## 10. romanian-hora

```pattern
style: romanian-hora
card: Balkan/Percussion/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: grooveA
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
tapanLow   : | 8...'6...'7... |
tapanHigh  : | ..5.'..6.'..6. |
tambourine : | 5.4.'4.4.'4.4. |
```
Main Romanian hora: a heavy dum on 1, lighter dums on 5 and 9, teks on 3, 7 and 11, and tambourine on the eighth pulse so the 3/4 rolls instead of waltzing.

```pattern
style: romanian-hora
card: Balkan/Percussion/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: grooveB
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
tapanLow   : | 8...'6...'7... |
tapanHigh  : | .35.'..6.'..6. |
tambourine : | 5.4.'4.4.'4.46 |
```
Varies grooveA in 2 steps: a ghost tek at 2 on the first beat and a tambourine accent at 12.

```pattern
style: romanian-hora
card: Balkan/Percussion/romanian-hora
genre: Balkan
subgenre: romanian-hora
part: fill1Bar
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 96-116
tapanLow   : | 8...'6...'7... | 9 |
tapanHigh  : | ..5.'..6.'.667 | . |
tambourine : | 5.4.'4.4.'4.4. | . |
```
Full bar of the hora with the high drum answering at 10 and 12 on the last beat, then one landing dum on 1.

## 11. sirba

```pattern
style: sirba
card: Balkan/Percussion/sirba
genre: Balkan
subgenre: sirba
part: grooveA
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
tapanLow   : | 8...'7... |
tapanHigh  : | ..5.'..46 |
tambourine : | 5.4.'4.4. |
```
Main sirba: dum on 1 and 5, tek on 3 and the tek-tek pair at 7 and 8, tambourine on the eighth pulse, built for a fast running dance.

```pattern
style: sirba
card: Balkan/Percussion/sirba
genre: Balkan
subgenre: sirba
part: grooveB
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
tapanLow   : | 8...'7... |
tapanHigh  : | .35.'..46 |
tambourine : | 5.45'4.4. |
```
Varies grooveA in 2 steps: a ghost tek at 2 on the first beat and a tambourine accent at 4.

```pattern
style: sirba
card: Balkan/Percussion/sirba
genre: Balkan
subgenre: sirba
part: fill1Bar
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-164
tapanLow   : | 8...'7... | 9 |
tapanHigh  : | ..5.'.647 | . |
tambourine : | 5.4.'4.4. | . |
```
Full bar of the sirba with the high drum answering at 6 and 8 on the second beat, then one landing dum on 1.

## 12. kalamatianos

```pattern
style: kalamatianos
card: Balkan/Percussion/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: grooveA
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-132
tapanLow   : | 8.....'7...'8... |
tapanHigh  : | ..5...'..5.'..4. |
tambourine : | 5.4.4.'4.4.'5.4. |
```
Main kalamatianos: dum on 1, 7 and 11, tek on 3, 9 and 13, tambourine on the eighth pulse with the heads accented, so the long first group reads as the step and the two short groups answer.

```pattern
style: kalamatianos
card: Balkan/Percussion/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: grooveB
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-132
tapanLow   : | 8.....'7...'8... |
tapanHigh  : | ..5.3.'..5.'..4. |
tambourine : | 5.4.4.'4.4.'564. |
```
Varies grooveA in 2 steps: a ghost tek at 5 inside the long group and a tambourine accent at 12.

```pattern
style: kalamatianos
card: Balkan/Percussion/kalamatianos
genre: Balkan
subgenre: kalamatianos
part: fill1Bar
meter: 7/8
grouping: 6+4+4
grid: 16th
tempo: 108-132
tapanLow   : | 8.....'7...'8... | 9 |
tapanHigh  : | ..5...'..56'.74. | . |
tambourine : | 5.4.4.'4.4.'5.4. | . |
```
Full bar of the line dance with the high drum answering at 10 and 12 in the last group, then one landing dum on 1.
