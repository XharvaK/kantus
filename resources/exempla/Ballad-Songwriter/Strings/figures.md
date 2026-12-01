# Ballad-Songwriter / Strings: Pattern Figures

Structure-only string-section figures for all six Ballad-Songwriter styles. Pads and solo lines are written as sustained tokens: a bowed note is an attack plus `~` for the length of the bow, never a row of dots. The 4/4 styles use 16 steps with 4+4+4+4 grouping, ballad-6-8 uses 12 steps as 6+6 and waltz-3-4 uses 12 steps as 4+4+4. Each block has one `strings[...]` lane and one `stringsVel` lane.

## 1. piano-ballad

```pattern
style: piano-ballad
card: Ballad-Songwriter/Strings/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
register: MIDI 40..84
strings[cluster]    : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel          : | 4 . . . ' . . . . ' 4 . . . ' . . . . |
```
A sustained four-note voicing bowed on beat 1 and again on beat 3, each held for two beats. The cello holds the root, the violins the third and octave, and nothing else sounds inside the bar.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Strings/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
register: MIDI 40..84
strings[cluster]    : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel          : | 4 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the beat-3 bow opens to the ninth, so the pad swells inside the bar instead of repeating the same voicing.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Strings/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
register: MIDI 40..84
strings[cluster]    : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' 5+8+9+11 ~ ~ ~ |
stringsVel          : | 4 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Beat 1 holds the tonic voicing; beat 3 re-bows with the ninth and beat 4 climbs to the eleventh, so the section hands the phrase to the chorus.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Strings/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
strings[cluster]    : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' 5+8+9+R ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+b7+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+9+11 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ |
stringsVel          : | 4 . . . ' . . . . ' 4 . . . ' . . . . | 4 . . . ' . . . . ' 4 . . . ' . . . . | 4 . . . ' . . . . ' 4 . . . ' . . . . | 4 . . . ' . . . . ' 4 . . . ' 5 . . . | 4 . . . ' . . . . ' 4 . . . ' . . . . | 4 . . . ' . . . . ' 4 . . . ' . . . . | 4 . . . ' . . . . ' 4 . . . ' . . . . | 4 . . . ' . . . . ' 5 . . . ' 6 . . . |
```
Bars 1, 2, 5 and 6 bow the anchor on beats 1 and 3. Bar 3 opens the beat-3 bow to the add9 (1 step). Bar 4 adds the fifth, octave, ninth and root on beat 4 (1 step), the only movement in its last group. Bar 7 colours the beat-3 bow of the minor-7 bar with the flat seventh (1 step). Bar 8 re-bows on beat 3 with the eleventh and on beat 4 with the add9 (2 steps), a two-attack swell bigger than bar 4.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Strings/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
progression: | C | G | Am | F | C | G | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 40..84
strings[cluster]    : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+9+R ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' 5+8+9+R ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+b7+9 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+9+11 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ |
stringsVel          : | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' 5 . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 5 . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' 6 . . . |
```
The chorus opens the beat-3 bow to the add9 in every bar and lifts the velocities, so the section is fuller than the verse while the top voice stays above the vocal. Bars 1, 2, 5 and 6 anchor. Bar 3 moves the beat-3 bow to the fifth, octave, ninth and root (1 step). Bar 4 adds the high fifth, octave, ninth and root on beat 4 (1 step). Bar 7 takes the flat seventh and ninth of the minor-7 bar on beat 3 (1 step). Bar 8 swells through the eleventh on beat 3 and the add9 on beat 4 (2 steps), the widest voicing of the section.

## 2. acoustic-ballad

```pattern
style: acoustic-ballad
card: Ballad-Songwriter/Strings/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
register: MIDI 40..64
strings[mono]    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel       : | 4 . . . ' . . . . ' 4 . . . ' . . . . |
```
A solo cello under the guitar: the root on beat 1 held to beat 3, then the fifth held to the bar line. Two long notes per bar, no vibrato, the bow change hidden under the guitar's thumb.

```pattern
style: acoustic-ballad
card: Ballad-Songwriter/Strings/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
register: MIDI 40..64
strings[mono]    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 9 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel       : | 4 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the second note of the bar moves from the fifth to the ninth, opening the cello line upward.

```pattern
style: acoustic-ballad
card: Ballad-Songwriter/Strings/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
register: MIDI 40..64
strings[mono]    : | R ~ ~ ~ ' ~ ~ ~ ~ ' 8 ~ ~ ~ ' 5 ~ ~ ~ |
stringsVel       : | 4 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
The root holds through beat 2; beat 3 steps up to the octave and beat 4 falls to the fifth, setting up the chorus entry.

## 3. ballad-6-8

```pattern
style: ballad-6-8
card: Ballad-Songwriter/Strings/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
register: MIDI 40..84
strings[triad]    : | R+3+5 ~ ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ~ ~ |
stringsVel        : | 4 . . . . . ' 5 . . . . . |
```
Two bowed chords per bar, one at the start of each 3+3 group and each held for its group. The top voice arches to the octave in the second group, so the bar breathes as two halves.

```pattern
style: ballad-6-8
card: Ballad-Songwriter/Strings/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
register: MIDI 40..84
strings[triad]    : | R+3+5 ~ ~ ~ ~ ~ ' 3+5+9 ~ ~ ~ ~ ~ |
stringsVel        : | 4 . . . . . ' 5 . . . . . |
```
Varies verseCell1 in 1 step: the second group's top note becomes the ninth, so the second half of the bar arches higher.

```pattern
style: ballad-6-8
card: Ballad-Songwriter/Strings/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
register: MIDI 40..84
strings[triad]    : | R+3+5 ~ ~ ~ ~ ~ ' 3+5+9 ~ 5+8+R ~ ~ ~ |
stringsVel        : | 4 . . . . . ' 5 . 5 . . . |
```
The first group keeps the root chord; the second group re-bows with the ninth on top and again on the fifth, octave and root, a rising turn into the chorus.

## 4. waltz-3-4

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Strings/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
register: MIDI 62..84
strings[mono]    : | 3 ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ |
stringsVel       : | 4 . . . ' . . . . ' 4 . . . |
```
A solo violin line: the third on beat 1 held through beat 2, the fifth on beat 3 held to the bar line. Two bow strokes per bar, never the oom-pah.

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Strings/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
register: MIDI 62..84
strings[mono]    : | 3 ~ ~ ~ ' ~ ~ ~ ~ ' 6 ~ ~ ~ |
stringsVel       : | 4 . . . ' . . . . ' 4 . . . |
```
Varies verseCell1 in 1 step: the beat-3 note rises from the fifth to the sixth, a passing colour over the waltz chord.

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Strings/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
register: MIDI 62..84
strings[mono]    : | 3 ~ ~ ~ ' 3 ~ ~ ~ ' 6 ~ 5 ~ |
stringsVel       : | 4 . . . ' 4 . . . ' 5 . 5 . |
```
Beat 1 holds the third and re-bows it on beat 2; beat 3 steps to the sixth and the 'and' of 3 falls to the fifth, turning the line back into the next verse.

## 5. folk-singer-songwriter

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Strings/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
register: MIDI 55..84
strings[mono]    : | . . . . ' . . . . ' 5 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel       : | . . . . ' . . . . ' 4 . . . ' . . . . |
```
A fiddle answer in the gap after the vocal line: the fifth on beat 3 held to the bar line, with beats 1 and 2 left silent so the voice owns the phrase.

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Strings/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
register: MIDI 55..84
strings[mono]    : | . . . . ' . . . . ' 5 ~ ~ ~ ' ~ ~ 3 ~ |
stringsVel       : | . . . . ' . . . . ' 4 . . . ' . . 4 . |
```
Varies verseCell1 in 1 step: the answer ends with the third on the 'and' of 4, a two-note turn instead of one held note.

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Strings/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
register: MIDI 55..84
strings[mono]    : | . . . . ' . . . . ' 5 ~ 6 ~ ' 5 ~ 3 ~ |
stringsVel       : | . . . . ' . . . . ' 4 . 4 . ' 4 . 4 . |
```
Beats 1 and 2 stay silent; the last two beats turn fifth, sixth, fifth, third, so the fiddle walks the phrase into the chorus.

## 6. chamber-pop

```pattern
style: chamber-pop
card: Ballad-Songwriter/Strings/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
register: MIDI 48..84
strings[cluster]    : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel          : | 4 . . . ' . . . . ' 5 . . . ' . . . . |
```
A written four-part string chord on beat 1 and a second, colour chord on beat 3, each bowed and held. The arrangement moves the inner voices, not the rhythm.

```pattern
style: chamber-pop
card: Ballad-Songwriter/Strings/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
register: MIDI 48..84
strings[cluster]    : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' 5+8+9+11 ~ ~ ~ |
stringsVel          : | 4 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: the section adds a four-note chord with the eleventh on beat 4, the first written swell of the verse.

```pattern
style: chamber-pop
card: Ballad-Songwriter/Strings/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
register: MIDI 48..84
strings[cluster]    : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+9+11 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ |
stringsVel          : | 4 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Beat 1 holds the tonic; beat 3 moves the whole section to the eleventh and beat 4 settles on the add9, handing the line to the flugelhorn.
