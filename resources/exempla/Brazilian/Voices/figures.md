# Brazilian / Voices: Pattern Figures

Structure-only idiomatic voice figures for all eight Brazilian styles. Real timing and velocity come from recorded performances (see `_datasets/`); these blocks carry rhythm, density and voicing only. The 2/4 styles (samba, batucada, baiao, forro) are written on an eight-step sixteenth grid grouped 4+4.

Each block has one `voices[voicing]` lane plus a `voicesVel` lane, one token per step: `.` rest, `~` hold, a degree or `+` stack on an attack, and a velocity digit under every attack. Groups are separated by `'` and bars by `|`. `[mono]` is one note, `[unison+12]` one or two (unison with the octave), `[shell]` two or three, `[triad]` exactly three, `[cluster]` three to six. Sustains are written with `~` for their whole length, because a choir's cut-off is the notation's job.

Only bossa-nova carries 8-bar test charts in this folder.

## 1. bossa-nova

```pattern
style: bossa-nova
card: Brazilian/Voices/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-150
register: MIDI 52..76
voices[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel     : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
Bossa backing voices sing a soft closed-mouth 'ooh' on a three-note stack, root, third and fifth, held for two beats on beat 1 and again on beat 3. The syllable never opens to a word and the cut-off is on the bar line, so the stack reads as another instrument rather than as a second lead.

```pattern
style: bossa-nova
card: Brazilian/Voices/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-150
register: MIDI 52..76
voices[triad] : | R+3+5 ~ ~ ~ ' ~ ~ 3+5+8 ~ ' R+3+5 ~ ~ ~ ' ~ ~ 3+5+8 ~ |
voicesVel     : | 5 . . . ' . . 4 . ' 5 . . . ' . . 4 . |
```
Varies verseCell1 in 2 steps: a short open 'ah' answers on the 'and' of 2 and another on the 'and' of 4, the only place the bossa backing moves inside the bar.

```pattern
style: bossa-nova
card: Brazilian/Voices/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-150
register: MIDI 52..76
voices[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' 3+5+7 ~ ~ ~ |
voicesVel     : | 5 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
Beats 1 to 3 keep the closed 'ooh'. Beat 4 opens to a seventh on top and holds it into the next section, which is how a bossa group turns without a melisma.

```pattern
style: bossa-nova
card: Brazilian/Voices/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-138
progression: | Cmaj7 | Dm9 | Em7 | A7b9 | Dm9 | G13 | Cmaj7 | Bb13 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..76
voices[triad] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+b3+b7 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ R+3+b7 ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+7 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+b7 ~ ~ ~ ' ~ ~ R+3+5 ~ |
voicesVel     : | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . 4 . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . 5 . |```
Verse8 over | Cmaj7 | Dm9 | Em7 | A7b9 | Dm9 | G13 | Cmaj7 | Bb13 |. Bars 1, 2, 5 and 6 hold root, fifth and octave, the stack that fits every chord in those bars. Bar 3 (Em7) moves beat 3 to flat third and flat seventh (1 step). Bar 4 (A7b9) answers on the 'and' of 4 with third and flat seventh (1 step). Bar 7 (Cmaj7) moves beat 3 to third and seventh (1 step). Bar 8 (Bb13) puts third and flat seventh on beat 3 and third and fifth on the 'and' of 4 (2 steps).

```pattern
style: bossa-nova
card: Brazilian/Voices/bossa-nova
genre: Brazilian
subgenre: bossa-nova
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-138
progression: | Fmaj7 | Bb7 | Am7 | D7b9 | Gm7 | C7 | Fmaj7 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..76
voices[triad] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' . . R+5+8 ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' . . R+5+8 ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+b3+b7 ~ ~ ~ ' . . R+5+8 ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' . . R+3+b7 ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' . . R+5+8 ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' . . R+5+8 ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+7 ~ ~ ~ ' . . R+5+8 ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+b7 ~ ~ ~ ' . . R+3+5 ~ |
voicesVel     : | 6 . . . ' . . . . ' 6 . . . ' . . 5 . | 6 . . . ' . . . . ' 6 . . . ' . . 5 . | 6 . . . ' . . . . ' 6 . . . ' . . 5 . | 6 . . . ' . . . . ' 6 . . . ' . . 5 . | 6 . . . ' . . . . ' 6 . . . ' . . 5 . | 6 . . . ' . . . . ' 6 . . . ' . . 5 . | 6 . . . ' . . . . ' 6 . . . ' . . 5 . | 6 . . . ' . . . . ' 6 . . . ' . . 6 . |```
Chorus8 over | Fmaj7 | Bb7 | Am7 | D7b9 | Gm7 | C7 | Fmaj7 | G7 |. The stack stays but the group opens its vowel and adds a short answer on the 'and' of 4 of every bar, so the chorus is denser and about a quarter louder in total velocity without a new line. Bars 1, 2, 5 and 6 are identical. Bar 3 (Am7) moves beat 3 to flat third and flat seventh (1 step). Bar 4 (D7b9) answers on the 'and' of 4 with third and flat seventh (1 step). Bar 7 (Fmaj7) moves beat 3 to third and seventh (1 step). Bar 8 (G7) puts third and flat seventh on beat 3 and third and fifth on the 'and' of 4 (2 steps).


## 2. samba

```pattern
style: samba
card: Brazilian/Voices/samba
genre: Brazilian
subgenre: samba
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-116
register: MIDI 48..72
voices[unison+12] : | R . . R ' . R+8 ~ ~ |
voicesVel         : | 5 . . 4 ' . 6 . . |
```
The response group sings the refrain line in unison with the octave doubling on the answer: the first note lands on beat 1, a short answer on the 'a' of 1, and the phrase's second half enters on the 'e' of 2 and holds. No harmony, because the tamborim and the cavaquinho already fill the middle.

```pattern
style: samba
card: Brazilian/Voices/samba
genre: Brazilian
subgenre: samba
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-116
register: MIDI 48..72
voices[unison+12] : | R . R R ' . R+8 ~ R+8 |
voicesVel         : | 5 . 4 4 ' . 6 . 5 |
```
Varies verseCell1 in 2 steps: a syllable lands on the 'and' of 1 and the last sixteenth answers, so the response tracks a longer refrain line.

```pattern
style: samba
card: Brazilian/Voices/samba
genre: Brazilian
subgenre: samba
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 92-116
register: MIDI 48..72
voices[unison+12] : | R . . R ' R+8 ~ ~ ~ |
voicesVel         : | 5 . . 4 ' 6 . . . |
```
Beat 1 keeps the two syllables. Beat 2 lands the octave on the beat and holds it through the bar line, so the group is singing when the next refrain starts.


## 3. batucada

```pattern
style: batucada
card: Brazilian/Voices/batucada
genre: Brazilian
subgenre: batucada
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 40..64
voices[mono] : | R . . . ' . . . . |
voicesVel    : | 8 . . . ' . . . . |
```
The voices in a batucada are shouts, not a choir: one unison syllable on beat 1, short, open and cut, answering the repinique's call. There is no pitch content beyond the shout itself and no harmony, and the rest of the block is silence.

```pattern
style: batucada
card: Brazilian/Voices/batucada
genre: Brazilian
subgenre: batucada
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 40..64
voices[mono] : | R . . . ' R . . . |
voicesVel    : | 8 . . . ' 8 . . . |
```
Varies verseCell1 in 1 step: a second shout lands on beat 2, so the answer is two syllables instead of one.

```pattern
style: batucada
card: Brazilian/Voices/batucada
genre: Brazilian
subgenre: batucada
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 40..64
voices[mono] : | R . . . ' R R . . |
voicesVel    : | 8 . . . ' 7 8 . . |
```
Beat 1 keeps the single shout. Beat 2 fires two quick syllables, the cue the bateria answers with its parada.


## 4. partido-alto

```pattern
style: partido-alto
card: Brazilian/Voices/partido-alto
genre: Brazilian
subgenre: partido-alto
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 48..72
voices[unison+12] : | R ~ ~ ~ ' R+8 ~ ~ ~ ' R ~ ~ ~ ' R+8 ~ . . |
voicesVel         : | 6 . . . ' 6 . . . ' 6 . . . ' 6 . . . |
```
The circle's response is a chant: one syllable per beat, unison with the octave on the second and fourth beats, each held for a beat and cut. It answers the soloist line by line and never harmonises, because the whole point is that forty untrained voices can join.

```pattern
style: partido-alto
card: Brazilian/Voices/partido-alto
genre: Brazilian
subgenre: partido-alto
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 48..72
voices[unison+12] : | R ~ ~ ~ ' R+8 ~ R ~ ' R ~ ~ ~ ' R+8 ~ R+8 . |
voicesVel         : | 6 . . . ' 6 . 5 . ' 6 . . . ' 6 . 5 . |
```
Varies verseCell1 in 2 steps: an extra syllable on the 'and' of 2 and another on the 'and' of 4 lengthen the response when the soloist's line runs long.

```pattern
style: partido-alto
card: Brazilian/Voices/partido-alto
genre: Brazilian
subgenre: partido-alto
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-120
register: MIDI 48..72
voices[unison+12] : | R ~ ~ ~ ' R+8 ~ ~ ~ ' R ~ ~ ~ ' R+8 ~ ~ ~ |
voicesVel         : | 6 . . . ' 6 . . . ' 6 . . . ' 6 . . . |
```
The four syllables stay, but the last one is held through the bar line instead of being cut, so the circle is still singing when the next verse begins.


## 5. baiao

```pattern
style: baiao
card: Brazilian/Voices/baiao
genre: Brazilian
subgenre: baiao
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 50..74
voices[shell] : | 3+5 ~ ~ ~ ' 3+5 ~ ~ ~ |
voicesVel     : | 5 . . . ' 5 . . . |
```
A small refrain group sings in parallel thirds: one pair on beat 1 and the same pair on beat 2, each held and cut. The thirds are the whole harmony, no root and no fifth, and the group stays under the accordion's melody rather than doubling it.

```pattern
style: baiao
card: Brazilian/Voices/baiao
genre: Brazilian
subgenre: baiao
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 50..74
voices[shell] : | 3+5 ~ 3+5 ~ ' 3+5 ~ 3+5 ~ |
voicesVel     : | 5 . 4 . ' 5 . 4 . |
```
Varies verseCell1 in 2 steps: a short pair answers on the 'and' of 1 and another on the 'and' of 2, so the refrain has four syllables instead of two.

```pattern
style: baiao
card: Brazilian/Voices/baiao
genre: Brazilian
subgenre: baiao
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 100-130
register: MIDI 50..74
voices[shell] : | 3+5 ~ ~ ~ ' 5+8 ~ ~ ~ |
voicesVel     : | 5 . . . ' 5 . . . |
```
Beat 1 keeps the third. Beat 2 moves the pair up to a fifth and octave and holds it, the lift into the last refrain.


## 6. forro

```pattern
style: forro
card: Brazilian/Voices/forro
genre: Brazilian
subgenre: forro
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 110-150
register: MIDI 52..76
voices[triad] : | R+3+5 . . . ' . R+3+5 . . |
voicesVel     : | 5 . . . ' . 5 . . |
```
Forró backing is a close three-part answer on the offbeat: one chord on beat 1 and one on the 'e' of 2, both short. The group sings open vowels and cuts with the accordion, so the answer sounds like part of the melody rather than a chorus.

```pattern
style: forro
card: Brazilian/Voices/forro
genre: Brazilian
subgenre: forro
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 110-150
register: MIDI 52..76
voices[triad] : | R+3+5 . R+3+5 . ' . R+3+5 . R+3+5 |
voicesVel     : | 5 . 4 . ' . 5 . 4 |
```
Varies verseCell1 in 2 steps: a chord lands on the 'and' of 1 and the last sixteenth answers, the pair the group uses when the refrain has four lines instead of two.

```pattern
style: forro
card: Brazilian/Voices/forro
genre: Brazilian
subgenre: forro
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 110-150
register: MIDI 52..76
voices[triad] : | R+3+5 . . . ' R+3+7 ~ ~ ~ |
voicesVel     : | 5 . . . ' 5 . . . |
```
Beat 1 keeps the short chord. Beat 2 lands a third and seventh on the beat and holds it, so the next refrain starts on a colour rather than on the tonic.


## 7. mpb

```pattern
style: mpb
card: Brazilian/Voices/mpb
genre: Brazilian
subgenre: mpb
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-100
register: MIDI 45..79
voices[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+7+9 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel       : | 4 . . . ' . . . . ' 4 . . . ' . . . . |
```
An MPB choir pad: a four-note closed-mouth stack on beat 1 and a colour chord on beat 3, each held for half a bar with a soft attack and a tapered release. The choir breathes with the singer and never sings a word while the lead has a line.

```pattern
style: mpb
card: Brazilian/Voices/mpb
genre: Brazilian
subgenre: mpb
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-100
register: MIDI 45..79
voices[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ R+3+5+8 ~ ' 3+5+7+9 ~ ~ ~ ' ~ ~ 3+5+7+9 ~ |
voicesVel       : | 4 . . . ' . . 4 . ' 4 . . . ' . . 4 . |
```
Varies verseCell1 in 2 steps: a short re-attack on the 'and' of 2 and another on the 'and' of 4 keep the pad alive under a lyric that moves faster than one chord per bar.

```pattern
style: mpb
card: Brazilian/Voices/mpb
genre: Brazilian
subgenre: mpb
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-100
register: MIDI 45..79
voices[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+7+9 ~ ~ ~ ' R+3+5+8 ~ ~ ~ |
voicesVel       : | 4 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
Beats 1 and 2 hold the opening stack. Beat 3 moves to the colour chord and beat 4 returns to the plain one, so the bridge begins on a chord the verse never used.


## 8. samba-funk

```pattern
style: samba-funk
card: Brazilian/Voices/samba-funk
genre: Brazilian
subgenre: samba-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-120
register: MIDI 48..76
voices[cluster] : | R+3+5+8 ~ ~ ~ ' . . R+3+5+8 . ' R+3+5+8 ~ ~ ~ ' . . R+3+5+8 . |
voicesVel       : | 6 . . . ' . . 5 . ' 6 . . . ' . . 5 . |
```
The samba-funk backing sings short 'ah' stabs in four parts: a chord on beat 1 and beat 3, each held for a beat, with a short answer on the 'and' of 2 and the 'and' of 4. The stabs share the guitar riff's accents and leave the backbeat to the snare.

```pattern
style: samba-funk
card: Brazilian/Voices/samba-funk
genre: Brazilian
subgenre: samba-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-120
register: MIDI 48..76
voices[cluster] : | R+3+5+8 ~ ~ R+3+5+8 ' . . R+3+5+8 . ' R+3+5+8 ~ ~ R+3+5+8 ' . . R+3+5+8 . |
voicesVel       : | 6 . . 5 ' . . 5 . ' 6 . . 5 ' . . 5 . |
```
Varies verseCell1 in 2 steps: a short chord lands on the 'a' of 1 and another on the 'a' of 3, thickening the stab without changing its pitch content.

```pattern
style: samba-funk
card: Brazilian/Voices/samba-funk
genre: Brazilian
subgenre: samba-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 95-120
register: MIDI 48..76
voices[cluster] : | R+3+5+8 ~ ~ ~ ' . . R+3+5+8 . ' R+3+5+8 ~ ~ ~ ' 3+5+b7+9 ~ ~ ~ |
voicesVel       : | 6 . . . ' . . 5 . ' 6 . . . ' 5 . . . |
```
Beats 1 to 3 keep the stabs. Beat 4 lands a third, fifth, flat seventh and ninth and holds it, the chord the voices hang on while the percussion stops.

