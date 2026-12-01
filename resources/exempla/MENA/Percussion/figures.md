# MENA / Percussion: Pattern Figures

Structure-only darbuka, riq and frame-drum figures for all ten MENA styles. Each lane is one real instrument and one character per step: dum in the centre of the head, tek on the rim, open jingle for the riq, edge tone for the frame drums. The `'` separators follow the grouping. Malfuf is written 3+3+2 with the dum on 1 and the teks on the 4th and 7th sixteenths, not as a 4+4 bar. Real stroke weight and timing come from recordings (see `sources.md`); these blocks carry the cycle, the accents and the phrase shape only.

## 1. maqsum

```pattern
style: maqsum
card: MENA/Percussion/maqsum
genre: MENA
subgenre: maqsum
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
darbukaDum : | 9...'....'8...'.... |
darbukaTek : | ..6.'..5.'....'7... |
riq        : | 6.4.'5.4.'6.4.'5.4. |
tar        : | 8...'..4.'7...'..4. |
```
The maqsum skeleton: darbuka dum on beats 1 and 3, tek on the 'and' of 1, the 'and' of 2 and beat 4, riq on a soft 8th pulse, and the tar doubling both dums with a light edge on the 'and' of 2 and the 'and' of 4.

```pattern
style: maqsum
card: MENA/Percussion/maqsum
genre: MENA
subgenre: maqsum
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
darbukaDum : | 9...'....'8...'..5. |
darbukaTek : | ..6.'..5.'....'7... |
riq        : | 6.4.'5.4.'6...'4.4. |
tar        : | 8...'..4.'7...'..4. |
```
Varies grooveA in 2 steps: a soft dum pickup on the 'and' of 4 and a rest in the riq on the 'and' of 3; the three teks stay exactly where they were.

```pattern
style: maqsum
card: MENA/Percussion/maqsum
genre: MENA
subgenre: maqsum
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
darbukaDum : | 9...'....'8...'.... | 9 |
darbukaTek : | ..6.'..5.'....'7769 | . |
riq        : | 6.4.'5.4.'6.4.'.... | . |
tar        : | 8...'..4.'7...'..7. | . |
```
Holds the maqsum cell through beat 3, then a tek roll across the last beat from step 13 to an accented 'a' of 4, with the riq resting and a single dum landing.

```pattern
style: maqsum
card: MENA/Percussion/maqsum
genre: MENA
subgenre: maqsum
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
progression: | Dm | Dm | Bb | C | Dm | Dm | Gm | A |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
darbukaDum : | 9...'....'8...'.... | 9...'....'8...'.... | 9...'....'8...'..5. | 9...'....'8...'.... | 9...'....'8...'.... | 9...'....'8...'.... | 9...'....'8...'.... | 9...'....'8...'..4. |
darbukaTek : | ..6.'..5.'....'7... | ..6.'..5.'....'7... | ..6.'..5.'..3.'7... | ..6.'..5.'....'7768 | ..6.'..5.'....'7... | ..6.'..5.'....'7... | ..6.'..5.'....'7... | ..6.'..5.'..7.'8769 |
riq        : | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6.4.'5.4. | 6.4.'5.4.'6...'5.4. | 6.4.'5.4.'6.4.'5.4. |
tar        : | 8...'..4.'7...'..4. | 8...'..4.'7...'..4. | 8...'..4.'7...'..4. | 8...'..4.'7...'..4. | 8...'..4.'7...'..4. | 8...'..4.'7...'..4. | 8...'..4.'7...'..6. | 8...'..4.'7...'..7. |
```
Bars 1, 2, 5 and 6 are the maqsum anchor. Bar 3 adds a dum pickup on the 'and' of 4 and a ghost tek on the 'and' of 3 (2 steps). Bar 4 answers inside its last group with a tek roll on steps 14, 15 and 16 (3 steps). Bar 7 rests the riq on the 'and' of 3 and lifts the tar edge on the 'and' of 4 (2 steps). Bar 8 fills from the 'and' of 3 with a rising tek phrase through the last beat and a soft dum under it (5 steps).

```pattern
style: maqsum
card: MENA/Percussion/maqsum
genre: MENA
subgenre: maqsum
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
progression: | Dm | Bb | C | Dm | Dm | Bb | C | Dm |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
darbukaDum : | 9..5'....'8...'.... | 9..5'....'8...'.... | 9..5'....'8...'.... | 9..5'....'8...'.... | 9..5'....'8...'.... | 9..5'....'8...'.... | 9..5'....'8...'..6. | 9..5'....'8...'..7. |
darbukaTek : | ..7.'..6.'....'8... | ..7.'..6.'....'8... | ..7.'..6.'..4.'8... | ..7.'..6.'....'8879 | ..7.'..6.'....'8... | ..7.'..6.'....'8... | ..7.'..6.'....'8... | ..7.'..6.'..88'9889 |
riq        : | 7.5.'6.5.'7.5.'6.5. | 7.5.'6.5.'7.5.'6.5. | 7.5.'6.5.'7.5.'6.5. | 7.5.'6.5.'7.5.'6.5. | 7.5.'6.5.'7.5.'6.5. | 7.5.'6.5.'7.5.'6.5. | 7.5.'6.5.'7...'6.5. | 7.5.'6.5.'7.5.'6.5. |
tar        : | 8...'..5.'8...'..5. | 8...'..5.'8...'..5. | 8...'..5.'8...'..5. | 8...'..5.'8...'..5. | 8...'..5.'8...'..5. | 8...'..5.'8...'..5. | 8...'..5.'8...'..6. | 8...'..5.'8...'..6. |
clap       : | 8...'....'7...'.... | 8...'....'7...'.... | 8...'....'7...'.... | 8...'....'7...'.... | 8...'....'7...'.... | 8...'....'7...'.... | 8...'....'7...'..6. | 8...'....'7...'..8. |
```
The chorus keeps the maqsum skeleton but adds a dum on the 'a' of 1, a hand clap on each dum and a louder riq. Bar 3 moves the tek to the 'and' of 3 (1 step). Bar 4 fills its last group with an accented tek run on steps 14 to 16 (3 steps). Bar 7 rests the riq on the 'and' of 3 and accents the 'and' of 4 with dum, tar and clap (2 steps). Bar 8 runs a tek roll from the 'and' of 3 through the last beat with dum and clap accents (6 steps).

## 2. baladi

```pattern
style: baladi
card: MENA/Percussion/baladi
genre: MENA
subgenre: baladi
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
darbukaDum : | 9.8.'....'7...'.... |
darbukaTek : | ....'..6.'....'7... |
riq        : | 5.3.'4.3.'5.3.'4.3. |
tar        : | 8...'....'6...'.... |
```
Baladi is the doubled dum: dums on beat 1, the 'and' of 1 and beat 3, teks on the 'and' of 2 and beat 4, a soft riq 8th shimmer and a heavy tar on the first dum with a lighter one on beat 3.

```pattern
style: baladi
card: MENA/Percussion/baladi
genre: MENA
subgenre: baladi
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
darbukaDum : | 9.8.'....'7...'..4. |
darbukaTek : | ....'..6.'....'7... |
riq        : | 5.3.'4.3.'5.3.'4.3. |
tar        : | 8...'....'6..4'.... |
```
Varies grooveA in 2 steps: a low dum pickup on the 'a' of 4 and a tar edge on the 'a' of 3; the doubled dum and both teks are unchanged.

```pattern
style: baladi
card: MENA/Percussion/baladi
genre: MENA
subgenre: baladi
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
darbukaDum : | 9.8.'....'7...'.... | 9 |
darbukaTek : | ....'..6.'....'6768 | . |
riq        : | 5.3.'4.3.'5.3.'.... | . |
tar        : | 8...'....'6...'..7. | . |
```
Keeps the doubled dum through beat 3, rolls the tek across the last beat from step 13, drops the riq for the tag and lands on the first dum.

## 3. saidi

```pattern
style: saidi
card: MENA/Percussion/saidi
genre: MENA
subgenre: saidi
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
darbukaDum : | 9...'..8.'8...'.... |
darbukaTek : | ..7.'....'....'6... |
riq        : | 6.4.'5.4.'6.4.'5.4. |
clap       : | ....'..7.'8...'.... |
```
Saidi: dum on beat 1, tek on the 'and' of 1, the signature middle dum pair on the 'and' of 2 and beat 3, tek on beat 4, with the claps doubling that middle pair for the tahtib step.

```pattern
style: saidi
card: MENA/Percussion/saidi
genre: MENA
subgenre: saidi
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
darbukaDum : | 9...'..8.'8...'..4. |
darbukaTek : | ..7.'....'..3.'6... |
riq        : | 6.4.'5.4.'6.4.'5.4. |
clap       : | ....'..7.'8...'.... |
```
Varies grooveA in 2 steps: a ghost tek on the 'and' of 3 and a dum pickup on the 'a' of 4, leaving the middle dum pair at full weight.

```pattern
style: saidi
card: MENA/Percussion/saidi
genre: MENA
subgenre: saidi
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
darbukaDum : | 9...'..8.'8...'.... | 9 |
darbukaTek : | ..7.'....'....'6768 | . |
riq        : | 6.4.'5.4.'6.4.'.... | . |
clap       : | ....'..7.'8...'..7. | . |
```
Holds the middle dum pair through beat 3, then a tek roll in the last beat with a clap accent on the 'and' of 4, landing on the dum.

## 4. malfuf

```pattern
style: malfuf
card: MENA/Percussion/malfuf
genre: MENA
subgenre: malfuf
part: grooveA
meter: 2/4
grouping: 3+3+2
grid: 16th
tempo: 112-148
darbukaDum : | 9..'...'.. |
darbukaTek : | ...'7..'6. |
riq        : | 5.4'.5.'4. |
frameDrum  : | ...'6..'6. |
```
Malfuf is three strokes in 3+3+2: dum on 1, tek on the 'a' of 1 and tek on the 'and' of 2. The frame drum carries the two teks with its edge tone, the riq keeps a light 8th pulse and the last two sixteenths are rest.

```pattern
style: malfuf
card: MENA/Percussion/malfuf
genre: MENA
subgenre: malfuf
part: grooveB
meter: 2/4
grouping: 3+3+2
grid: 16th
tempo: 112-148
darbukaDum : | 9..'...'.. |
darbukaTek : | ...'7..'5. |
riq        : | 5.4'.5.'45 |
frameDrum  : | ...'6..'6. |
```
Varies grooveA in 2 steps: the second tek softens on the 'and' of 2 and the riq adds a stroke on the 'a' of 2, which is the last sixteenth of the cycle.

```pattern
style: malfuf
card: MENA/Percussion/malfuf
genre: MENA
subgenre: malfuf
part: fill1Bar
meter: 2/4
grouping: 3+3+2
grid: 16th
tempo: 112-148
darbukaDum : | 9..'...'.. | 9 |
darbukaTek : | ...'5..'89 | . |
riq        : | 5.4'.5.'.. | . |
frameDrum  : | ...'6..'7. | . |
```
Keeps the dum and the first tek, rolls the second tek into steps 7 and 8, drops the riq and lands on the dum.

## 5. ayoub

```pattern
style: ayoub
card: MENA/Percussion/ayoub
genre: MENA
subgenre: ayoub
part: grooveA
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-144
darbukaDum : | 9..7'.... |
darbukaTek : | ..4.'7.4. |
def        : | 8..7'.... |
clap       : | 6..5'.... |
```
Ayoub, also called zar: dum on beat 1, a light ka on the 'and' of 1, the second dum on the 'a' of 1, the tek on beat 2, and a light ka on the 'and' of 2; the def doubles both dums and the claps sit under them, so the loop can run for minutes without a fill.

```pattern
style: ayoub
card: MENA/Percussion/ayoub
genre: MENA
subgenre: ayoub
part: grooveB
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-144
darbukaDum : | 9..7'.... |
darbukaTek : | ..4.'734. |
def        : | 8..7'...4 |
clap       : | 6..5'.... |
```
Varies grooveA in 2 steps: a ghost tek on the 'e' of 2 and a soft def pickup on the 'a' of 2; both dums stay fixed.

```pattern
style: ayoub
card: MENA/Percussion/ayoub
genre: MENA
subgenre: ayoub
part: fill1Bar
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-144
darbukaDum : | 9..7'.... | 9 |
darbukaTek : | ..4.'6789 | . |
def        : | 8..7'.... | . |
clap       : | 6..5'.... | . |
```
Holds the first and second dums, fills beat 2 with a tek roll from step 5 to an accented 'a' of 2, and lands on the dum while the def and claps keep their strokes.

## 6. masmoudi

```pattern
style: masmoudi
card: MENA/Percussion/masmoudi
genre: MENA
subgenre: masmoudi
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-108
darbukaDum : | 9.7.'....'8...'.... |
darbukaTek : | ....'..5.'....'6.5. |
riq        : | 5.3.'4.3.'5.3.'4.3. |
frameDrum  : | 8...'....'7...'.... |
```
Masoudi saghir, the 4/4 form (baladi plus one tek): dums on 1, the 'and' of 1 and beat 3, teks on the 'and' of 2, beat 4 and the 'and' of 4. Masmoudi kebir is the separate 8-beat cycle. The frame drum marks the first and third dums and the riq keeps a soft pulse.

```pattern
style: masmoudi
card: MENA/Percussion/masmoudi
genre: MENA
subgenre: masmoudi
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-108
darbukaDum : | 9.7.'....'8...'..4. |
darbukaTek : | ....'..5.'....'6.5. |
riq        : | 5.3.'4.3.'5.3.'4.3. |
frameDrum  : | 8...'....'7..4'.... |
```
Varies grooveA in 2 steps: a low dum pickup on the 'a' of 4 and a frame-drum edge on the 'a' of 3; the three dums and the three teks are unchanged.

```pattern
style: masmoudi
card: MENA/Percussion/masmoudi
genre: MENA
subgenre: masmoudi
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-108
darbukaDum : | 9.7.'....'8...'.... | 9 |
darbukaTek : | ....'..5.'....'6768 | . |
riq        : | 5.3.'4.3.'5.3.'.... | . |
frameDrum  : | 8...'....'7...'..7. | . |
```
Holds the three dums through beat 3, rolls the tek across the last beat and lands on the first dum, with the riq resting and the frame drum marking the 'and' of 4.

## 7. chaabi

```pattern
style: chaabi
card: MENA/Percussion/chaabi
genre: MENA
subgenre: chaabi
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-128
darbukaDum : | 9..6'....'8..7'.... |
darbukaTek : | ..7.'..6.'....'7... |
tar        : | .5.4'.5.4'.5.4'.5.4 |
```
Chaabi pushes against the bar line: dums on 1, the 'a' of 1, beat 3 and the 'a' of 3, teks on the 'and' of 1, the 'and' of 2 and beat 4, and the tar on every 8th offbeat with a heavier stroke on the fourth of each beat.

```pattern
style: chaabi
card: MENA/Percussion/chaabi
genre: MENA
subgenre: chaabi
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-128
darbukaDum : | 9...'..6.'8..7'.... |
darbukaTek : | ..7.'..6.'....'7... |
tar        : | .5.4'.5.4'.5.4'.5.6 |
```
Varies grooveA in 3 steps: the first dum pickup moves from the 'a' of 1 to the 'and' of 2 and the tar's last stroke lifts on the 'a' of 4.

```pattern
style: chaabi
card: MENA/Percussion/chaabi
genre: MENA
subgenre: chaabi
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-128
darbukaDum : | 9..6'....'8..7'.... | 9 |
darbukaTek : | ..7.'..6.'....'7678 | . |
tar        : | .5.4'.5.4'.5.4'..5. | . |
```
Keeps the shifted dums through beat 3, rolls the tek over steps 14 to 16 and lands on the dum; the tar keeps its offbeat shimmer until the final sixteenth.

## 8. khaleeji

```pattern
style: khaleeji
card: MENA/Percussion/khaleeji
genre: MENA
subgenre: khaleeji
part: grooveA
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 80-126
mirwasDum  : | 9.8...'7.8... |
mirwasTek  : | ....6.'....5. |
tabl       : | 8.....'7..... |
clap       : | .3.4..'.3.4.. |
```
Khaleeji in 6/8: the mirwas plays dum dum tek in each group of six sixteenths, the tabl marks the first dum of each group and the sherbaka claps answer inside the cycle.

```pattern
style: khaleeji
card: MENA/Percussion/khaleeji
genre: MENA
subgenre: khaleeji
part: grooveB
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 80-126
mirwasDum  : | 9.8...'7.8..4 |
mirwasTek  : | ....6.'...456 |
tabl       : | 8.....'7..... |
clap       : | .3.4..'.3.4.. |
```
Varies grooveA in 2 steps: a tek on the sixteenth before the third eighth of the second group and a dum pickup on its last sixteenth.

```pattern
style: khaleeji
card: MENA/Percussion/khaleeji
genre: MENA
subgenre: khaleeji
part: fill1Bar
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 80-126
mirwasDum  : | 9.8...'..8... | 9 |
mirwasTek  : | ....6.'45678. | . |
tabl       : | 8.....'7..... | . |
clap       : | .3.4..'..3.4. | . |
```
Keeps the first group, fills the second with a rising tek roll from its first to its fifth sixteenth and lands on the dum.

## 9. rai

```pattern
style: rai
card: MENA/Percussion/rai
genre: MENA
subgenre: rai
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
bendir     : | 5...'8...'5...'8... |
darbukaDum : | 9..6'....'8..5'.... |
darbukaTek : | ..6.'..6.'..6.'..6. |
```
Rai: the bendir holds the strong 2 and 4, the darbuka puts syncopated dums on the 'a' of 1 and the 'a' of 3 and teks on every offbeat, so the frame drum carries the backbeat and the darbuka pushes between it.

```pattern
style: rai
card: MENA/Percussion/rai
genre: MENA
subgenre: rai
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
bendir     : | 5...'8...'5...'8..5 |
darbukaDum : | 9..6'....'8..5'...4 |
darbukaTek : | ..6.'..6.'..6.'..36 |
```
Varies grooveA in 2 steps: the last offbeat tek softens on the 'and' of 4, a ghost tek lands on the 'a' of 4 and the bendir and dum take the same pickup.

```pattern
style: rai
card: MENA/Percussion/rai
genre: MENA
subgenre: rai
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
bendir     : | 5...'8...'5...'8... | . |
darbukaDum : | 9..6'....'8..5'.... | 9 |
darbukaTek : | ..6.'..6.'..6.'6789 | . |
```
Keeps the bendir backbeat and the syncopated dums through beat 3, rolls the tek across the last beat and lands on the dum.

## 10. dabke

```pattern
style: dabke
card: MENA/Percussion/dabke
genre: MENA
subgenre: dabke
part: grooveA
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 112-146
darbukaDum : | 9.8...'..8... |
darbukaTek : | ....7.'7...6. |
def        : | 8.....'7..... |
clap       : | 7.....'6..... |
```
Dabke stomp in 6/8: dums on the first and second sixteenths of the first group and on the second sixteenth of the second group, teks on the third eighth of each group, with def and claps doubling the stomp.

```pattern
style: dabke
card: MENA/Percussion/dabke
genre: MENA
subgenre: dabke
part: grooveB
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 112-146
darbukaDum : | 9.8...'..8... |
darbukaTek : | ....7.'7..56. |
def        : | 8.....'7....4 |
clap       : | 7.....'6....5 |
```
Varies grooveA in 2 steps: a soft tek on the sixteenth before the third eighth of the second group, then a def and clap pickup on the last sixteenth.

```pattern
style: dabke
card: MENA/Percussion/dabke
genre: MENA
subgenre: dabke
part: fill1Bar
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 112-146
darbukaDum : | 9.8...'..8... | 9 |
darbukaTek : | ....7.'45678. | . |
def        : | 8.....'7..... | . |
clap       : | 7.....'6..... | . |
```
Keeps the stomp in the first group, rolls the tek through the second group from its first to its fifth sixteenth and lands on the dum.
