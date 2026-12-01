# Germanic / Strings: Pattern Figures

Structure-only idiomatic string-section figures for the five Germanic styles. In a small band this is two violins and a cello; in a salon or spa orchestra it is violins, viola and cello. The section is not the melody player here: the clarinet, trumpet or first violin carries the tune, and these figures are the bowed or plucked cushion under it. Pitched lanes use one token per step, `'` between groups and `|` between bars; every held note is written as `~`, and every attack has a velocity token. Voicings are chord-relative: `[triad]` is a three-note block, `[cluster]` (in the chorus) is a four-note block, and `[shell]` is a two- or three-note block used for the polka's cello root and fifth. The 3/4 styles run on 12 steps, the 2/4 styles on 8, and the zwiefacher on the combined 20-step 3/4+2/4 cycle.

```pattern
style: waltz
card: Germanic/Strings/waltz
genre: Germanic
subgenre: waltz
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-168
register: MIDI 48..84
strings[triad]: | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel    : | 6 . . . ' . . . . ' . . . . |
```
One bowed chord for the whole bar: the section attacks on beat 1 and holds, with the cello on the root and the first violin on top. There is no afterbeat chop; the accordion owns beats 2 and 3. Written over the tonic chord.

```pattern
style: waltz
card: Germanic/Strings/waltz
genre: Germanic
subgenre: waltz
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-168
register: MIDI 48..84
strings[triad]: | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ |
stringsVel    : | 6 . . . ' . . . . ' 6 . . . |
```
Varies verseCell1 in one step: the section re-bows on beat 3 (step 9), so the last beat blooms instead of staying one long bow.

```pattern
style: waltz
card: Germanic/Strings/waltz
genre: Germanic
subgenre: waltz
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-168
register: MIDI 48..84
strings[triad]: | R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' R+3+5 ~ ~ ~ |
stringsVel    : | 6 . . . ' 5 . . . ' 5 . . . |
```
Keeps the long beat-1 bow, then turns in beats 2 and 3 with a first-inversion chord and a return to the root; the re-bow is on the beat, not before it.

```pattern
style: waltz
card: Germanic/Strings/waltz
genre: Germanic
subgenre: waltz
part: verse8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-158
progression: | G | C | D | G | Em | C | D | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..84
strings[triad]: | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ 3+5+8 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ R+3+5 ~ | R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' R+3+5 ~ 3+5+8 ~ |
stringsVel    : | 6 . . . ' . . . . ' . . . . | 6 . . . ' . . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . | 6 . . . ' . . . . ' . . 6 . | 6 . . . ' . . . . ' . . . . | 6 . . . ' . . . . ' . . . . | 6 . . . ' 5 . . . ' . . 5 . | 6 . . . ' 5 . . . ' 6 . 6 . |
```
Bars 1, 2, 5 and 6 are one bow per bar. Bar 3 re-bows on beat 3 (step 9). Bar 4 moves the inner voice to the first inversion inside the last beat, on the 'and' of 3 (step 11). Bar 7 re-bows the first inversion on beat 2 (step 5) and the root on the 'and' of 3 (step 11). Bar 8 re-bows the inversion on beat 2 (step 5) and alternates root and inversion through beat 3 (steps 9 and 11).

```pattern
style: waltz
card: Germanic/Strings/waltz
genre: Germanic
subgenre: waltz
part: chorus8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 140-160
progression: | C | G | D | Em | C | G | D | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 50..86
strings[cluster]: | R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ 3+5+8+9 ~ | R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' R+3+5+8 ~ ~ ~ | R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' R+3+5+8 ~ 3+5+8+9 ~ | R+3+5+8 ~ ~ ~ ' 3+5+8+9 ~ R+3+5+8 ~ ' 3+5+8+9 ~ R+3+5+8 ~ |
stringsVel    : | 7 . . . ' 6 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 6 . 6 . | 7 . . . ' 6 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 6 . . . | 7 . . . ' 6 . . . ' 6 . 6 . | 7 . . . ' 7 . 6 . ' 7 . 6 . |
```
The chorus lifts with a four-note chord (root, third, fifth and octave) and a re-bow on every beat. Bars 1, 2, 5 and 6 hold the fuller bowing. Bar 3 changes the beat-3 chord to the add9 voicing (step 9). Bar 4 adds the add9 inside the last beat, on the 'and' of 3 (step 11). Bar 7 puts the add9 on beat 2 (step 5) and on the 'and' of 3 (step 11). Bar 8 alternates add9 and full chord through beats 2 and 3 (steps 5, 7, 9 and 11), and is louder in every bar than the verse.

```pattern
style: landler
card: Germanic/Strings/landler
genre: Germanic
subgenre: landler
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 76-104
register: MIDI 48..82
strings[triad]: | . . . . ' R+3+5 . . . ' R+3+5 ~ ~ ~ | . . . . ' R+3+5 . . . ' 3+5+8 ~ ~ ~ |
stringsVel    : | . . . . ' 4 . . . ' 5 . . . | . . . . ' 4 . . . ' 5 . . . |
```
The two-bar phrase. Beat 1 is left to the bass; the chord is clipped to one 16th on beat 2 and bowed long on beat 3. Bar 2 turns the beat-3 chord to the first inversion as the answer. Written over the tonic chord.

```pattern
style: landler
card: Germanic/Strings/landler
genre: Germanic
subgenre: landler
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 76-104
register: MIDI 48..82
strings[triad]: | . . . . ' R+3+5 . . . ' 3+5+8 ~ ~ ~ | . . . . ' R+3+5 . . . ' 3+5+8 ~ ~ ~ |
stringsVel    : | . . . . ' 4 . . . ' 5 . . . | . . . . ' 4 . . . ' 5 . . . |
```
Varies verseCell1 in one step: the first bar already takes the first inversion on beat 3 (step 9), so the phrase states the lift twice and closes harder.

```pattern
style: landler
card: Germanic/Strings/landler
genre: Germanic
subgenre: landler
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 76-104
register: MIDI 48..82
strings[triad]: | R+3+5 ~ ~ ~ ' 3+5+8 . . . ' R+3+5 ~ ~ ~ |
stringsVel    : | 6 . . . ' 4 . . . ' 5 . . . |
```
Keeps the long beat-1 chord and the clipped beat-2 chord, then turns on beat 3 with a first inversion and a root chord; every re-bow lands on the beat.

```pattern
style: polka
card: Germanic/Strings/polka
genre: Germanic
subgenre: polka
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-152
register: MIDI 48..84
strings[shell]: | R+5 . . . ' R+3+5 . . . |
stringsVel    : | 6 . . . ' 6 . . . |
```
The cello bows the root and fifth on beat 1; the violins and viola pluck a short chord on the 'and' of 1 and again on beat 2, both dry and cut before the next beat. Written over the tonic chord.

```pattern
style: polka
card: Germanic/Strings/polka
genre: Germanic
subgenre: polka
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-152
register: MIDI 48..84
strings[shell]: | R+5 . 3+5+8 . ' R+3+5 . . . |
stringsVel    : | 6 . 5 . ' 6 . . . |
```
Varies verseCell1 in one step: the first pluck on the 'and' of 1 moves to the first inversion, so the two plucks lean into beat 2.

```pattern
style: polka
card: Germanic/Strings/polka
genre: Germanic
subgenre: polka
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-152
register: MIDI 48..84
strings[shell]: | R+5 . . . ' 3+5+8 . R+3+5 . |
stringsVel    : | 6 . . . ' 5 . 5 . |
```
Keeps the beat-1 root and fifth, then turns inside beat 2 with a first inversion and a root chord on the 'and'; the plucks are short so the brass answer is heard.

```pattern
style: zwiefacher
card: Germanic/Strings/zwiefacher
genre: Germanic
subgenre: zwiefacher
part: verseCell1
meter: 3/4+2/4
grouping: 4+4+4+4+4
grid: 16th
tempo: 116-144
register: MIDI 48..82
strings[triad]: | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 . . . |
stringsVel    : | 6 . . . ' . . . . ' . . . . ' 6 . . . ' 5 . . . |
```
One 20-step cycle. The 3/4 bar is a single bowed chord from its downbeat (steps 1 to 12); the 2/4 bar re-bows the chord on its downbeat (step 13) and clips it on beat 2 (step 17). Written over the tonic chord.

```pattern
style: zwiefacher
card: Germanic/Strings/zwiefacher
genre: Germanic
subgenre: zwiefacher
part: verseCell2
meter: 3/4+2/4
grouping: 4+4+4+4+4
grid: 16th
tempo: 116-144
register: MIDI 48..82
strings[triad]: | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' 3+5+8 . . . |
stringsVel    : | 6 . . . ' . . . . ' . . . . ' 6 . . . ' 5 . . . |
```
Varies verseCell1 in one step: the 2/4 beat-2 chord moves to the first inversion (step 17), so the short answer lifts instead of repeating.

```pattern
style: zwiefacher
card: Germanic/Strings/zwiefacher
genre: Germanic
subgenre: zwiefacher
part: turnaround
meter: 3/4+2/4
grouping: 4+4+4+4+4
grid: 16th
tempo: 116-144
register: MIDI 48..82
strings[triad]: | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' R+3+5 . . . |
stringsVel    : | 6 . . . ' . . . . ' . . . . ' 6 . . . ' 5 . . . |
```
Keeps the long 3/4 chord as the groove, then uses the 2/4 bar as the turnaround: a first-inversion chord on the 2/4 downbeat (step 13) and a short root chord on its beat 2 (step 17).

```pattern
style: marsch
card: Germanic/Strings/marsch
genre: Germanic
subgenre: marsch
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-120
register: MIDI 48..84
strings[triad]: | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
stringsVel    : | 6 . . . ' 6 . . . |
```
A full chord on each of the two beats, even bow weight, no offbeat; the cello doubles the tenor horn on the root and the chord is held for the whole beat. Written over the tonic chord.

```pattern
style: marsch
card: Germanic/Strings/marsch
genre: Germanic
subgenre: marsch
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-120
register: MIDI 48..84
strings[triad]: | R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ |
stringsVel    : | 6 . . . ' 6 . . . |
```
Varies verseCell1 in one step: beat 2 turns to the first inversion, which opens the second half of the bar without syncopating it.

```pattern
style: marsch
card: Germanic/Strings/marsch
genre: Germanic
subgenre: marsch
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-120
register: MIDI 48..84
strings[triad]: | R+3+5 ~ ~ ~ ' 3+5+8 ~ R+3+5 ~ |
stringsVel    : | 6 . . . ' 5 . 6 . |
```
Keeps the beat-1 block chord, then turns inside beat 2 with a first inversion on the beat and a root chord on the 'and'; the chord stays a block, with no syncopation before the beat.
