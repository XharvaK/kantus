# Ballad-Songwriter / Voices: Pattern Figures

Structure-only backing-vocal figures for all six Ballad-Songwriter styles. Every entry is an attack plus `~` sustains, so the pad or answer lasts as long as the singers hold it. The 4/4 styles use 16 steps with 4+4+4+4 grouping, ballad-6-8 uses 12 steps as 6+6 and waltz-3-4 uses 12 steps as 4+4+4. Each block has one `voices[...]` lane and one `voicesVel` lane.

## 1. piano-ballad

```pattern
style: piano-ballad
card: Ballad-Songwriter/Voices/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
register: MIDI 48..79
voices[triad]    : | . . . . ' . . . . ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel        : | . . . . ' . . . . ' 3 . . . ' . . . . |
```
A low three-part ooh enters on beat 3 and holds to the bar line, under the vocal and above the piano's left hand. The vowel stays open, the cut-off is soft, and nothing attacks with the downbeat.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Voices/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
register: MIDI 48..79
voices[triad]    : | . . . . ' . . . . ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel        : | . . . . ' . . . . ' 3 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the beat-3 chord moves to the first inversion, so the top voice steps up instead of repeating.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Voices/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
register: MIDI 48..79
voices[triad]    : | . . . . ' . . . . ' 3+5+8 ~ ~ ~ ' 5+8+R ~ ~ ~ |
voicesVel        : | . . . . ' . . . . ' 3 . . . ' 4 . . . |
```
The turnaround sings the inverted chord on beat 3, then adds a second harmony entry on beat 4, a two-entry answer that leads the chorus in.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Voices/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..79
voices[triad]    : | . . . . ' . . . . ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | . . . . ' . . . . ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | . . . . ' . . . . ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | . . . . ' . . . . ' R+3+5 ~ ~ ~ ' 5+8+R ~ ~ ~ | . . . . ' . . . . ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | . . . . ' . . . . ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ | . . . . ' . . . . ' R+3+b7 ~ ~ ~ ' ~ ~ ~ ~ | . . . . ' . . . . ' 3+5+8 ~ ~ ~ ' 5+8+9 ~ ~ ~ |
voicesVel        : | . . . . ' . . . . ' 3 . . . ' . . . . | . . . . ' . . . . ' 3 . . . ' . . . . | . . . . ' . . . . ' 3 . . . ' . . . . | . . . . ' . . . . ' 3 . . . ' 3 . . . | . . . . ' . . . . ' 3 . . . ' . . . . | . . . . ' . . . . ' 3 . . . ' . . . . | . . . . ' . . . . ' 3 . . . ' . . . . | . . . . ' . . . . ' 4 . . . ' 4 . . . |
```
Bars 1, 2, 5 and 6 are the anchor ooh. Bar 3 inverts the chord on beat 3 (1 step). Bar 4 answers with a second entry on beat 4 (1 step). Bar 7 colours the minor-7 bar with the flat seventh (1 step). Bar 8 lifts to the ninth on beat 4 after the inverted beat-3 chord (2 steps), the only place the verse opens up.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Voices/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
progression: | C | G | Am | F | C | G | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..84
voices[triad]    : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+9 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' 5+8+R ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+b7 ~ ~ ~ ' ~ ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+9 ~ ~ ~ ' 3+5+8 ~ ~ ~ |
voicesVel        : | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' 4 . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 4 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
The chorus gives the harmony a second entry on beat 1 and lifts the top voice, so the stack is present at every bar line rather than only at phrase ends. Bars 1, 2, 5 and 6 anchor. Bar 3 moves the beat-3 chord to a fifth, octave and ninth voicing (1 step). Bar 4 adds a third entry on beat 4 (1 step). Bar 7 takes the flat seventh of the minor-7 bar (1 step). Bar 8 re-enters on the ninth and settles on the add9 (2 steps), the widest stack in the song.

## 2. acoustic-ballad

```pattern
style: acoustic-ballad
card: Ballad-Songwriter/Voices/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
register: MIDI 50..79
voices[triad]    : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel        : | 4 . . . ' . . . . ' . . . . ' . . . . |
```
A close three-part ooh on the downbeat, held through the whole bar. The voices sit under the lead and above the guitar's bass strings, and the attack is breathy rather than accented.

```pattern
style: acoustic-ballad
card: Ballad-Songwriter/Voices/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
register: MIDI 50..79
voices[triad]    : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+8 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel        : | 4 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the pad re-enters on beat 3 with the octave on top, widening the chord without changing its function.

```pattern
style: acoustic-ballad
card: Ballad-Songwriter/Voices/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
register: MIDI 50..79
voices[triad]    : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+8 ~ ~ ~ ' 5+8+R ~ ~ ~ |
voicesVel        : | 4 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
The downbeat chord holds through beat 2; beat 3 re-enters with the octave and beat 4 turns to the first inversion, so the ooh lifts into the chorus.

## 3. ballad-6-8

```pattern
style: ballad-6-8
card: Ballad-Songwriter/Voices/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
register: MIDI 48..79
voices[triad]    : | R+3+5 ~ ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ~ ~ |
voicesVel        : | 4 . . . . . ' 5 . . . . . |
```
Two three-part oohs per bar, one on each dotted-quarter pulse. The second group answers the first a little higher, so the 3+3 lilt is sung rather than played.

```pattern
style: ballad-6-8
card: Ballad-Songwriter/Voices/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
register: MIDI 48..79
voices[triad]    : | R+3+5 ~ ~ ~ ~ ~ ' R+3+9 ~ ~ ~ ~ ~ |
voicesVel        : | 4 . . . . . ' 5 . . . . . |
```
Varies verseCell1 in 1 step: the second group keeps the root position but adds the ninth, so the answer arches instead of inverting.

```pattern
style: ballad-6-8
card: Ballad-Songwriter/Voices/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
register: MIDI 48..79
voices[triad]    : | R+3+5 ~ ~ ~ ~ ~ ' 3+5+9 ~ 5+8+9 ~ ~ ~ |
voicesVel        : | 4 . . . . . ' 4 . 5 . . . |
```
The first group holds the root chord; the second group moves to the ninth and then to a higher inversion on the fifth 8th, a two-chord lift into the chorus.

## 4. waltz-3-4

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Voices/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
register: MIDI 50..81
voices[triad]    : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ |
voicesVel        : | 5 . . . ' . . . . ' 4 . . . |
```
A hummed three-part chord on beat 1 held through beat 2, then a second, higher entry on beat 3 that answers the piano and releases with the bar line.

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Voices/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
register: MIDI 50..81
voices[triad]    : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+9 ~ ~ ~ |
voicesVel        : | 5 . . . ' . . . . ' 4 . . . |
```
Varies verseCell1 in 1 step: the beat-3 answer moves to the ninth, so the hum arches instead of repeating the same chord.

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Voices/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
register: MIDI 50..81
voices[triad]    : | R+3+5 ~ ~ ~ ' 5+8+9 ~ ~ ~ ' 3+5+R ~ ~ ~ |
voicesVel        : | 5 . . . ' 4 . . . ' 4 . . . |
```
Beat 1 keeps the tonic hum; beat 2 moves to a higher inversion with the ninth and beat 3 settles on the first inversion, turning the three beats into a written answer.

## 5. folk-singer-songwriter

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Voices/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
register: MIDI 48..76
voices[shell]    : | . . . . ' . . . . ' R+3 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel        : | . . . . ' . . . . ' 4 . . . ' . . . . |
```
Two-part harmony on the root and third, entering only on beat 3 of each line and holding to the bar line. The voices stay out of the first two beats so the lead phrase is bare.

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Voices/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
register: MIDI 48..76
voices[shell]    : | . . . . ' . . . . ' 3+5 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel        : | . . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the pair moves up from root and third to third and fifth, thickening the answer without adding a voice.

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Voices/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
register: MIDI 48..76
voices[shell]    : | . . . . ' . . . . ' 3+5 ~ ~ ~ ' R+3 ~ ~ ~ |
voicesVel        : | . . . . ' . . . . ' 4 . . . ' 4 . . . |
```
Beat 3 takes the third and fifth; beat 4 returns to root and third, so the pair closes the verse and hands the line back to the singer.

## 6. chamber-pop

```pattern
style: chamber-pop
card: Ballad-Songwriter/Voices/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
register: MIDI 50..84
voices[cluster]    : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel          : | 4 . . . ' . . . . ' 5 . . . ' . . . . |
```
A small choir in four parts, written rather than stacked: a root-position chord on beat 1 and a colour chord on beat 3, both on an open ah. The inner voices move by step and the top voice stays under the lead.

```pattern
style: chamber-pop
card: Ballad-Songwriter/Voices/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
register: MIDI 50..84
voices[cluster]    : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' 5+8+9+11 ~ ~ ~ |
voicesVel          : | 4 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: the choir adds a four-note chord with the eleventh on beat 4, the first written swell of the verse.

```pattern
style: chamber-pop
card: Ballad-Songwriter/Voices/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
register: MIDI 50..84
voices[cluster]    : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+9+11 ~ ~ ~ ' 3+5+8+9 ~ ~ ~ |
voicesVel          : | 4 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Beat 1 holds the tonic chord; beat 3 moves the choir to the eleventh and beat 4 resolves to the add9, handing the phrase to the strings.
