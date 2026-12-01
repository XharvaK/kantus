# Funk / Voices: Pattern Figures

Structure-only idiomatic backing-vocal figures for all seven Funk styles. The lanes give written voicings and entry points; the velocity lanes are structural, not measured. Timing feel comes from recorded performances (see `_datasets/`).


```pattern
style: 70s-funk
card: Funk/Voices/70s-funk
genre: Funk
subgenre: 70s-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 48..79
voices[triad] : | R+b3+5 . . . ' . . R+b3+5 . ' . . . . ' R+b3+5 . . . |
voicesVel     : | 8 . . . ' . . 7 . ' . . . . ' 8 . . . |
```
Group-chant anchor: short 'uh' stabs on the One, the 'and' of 2 and beat 4, with wide breaths between so the lead vocal stays clear.

```pattern
style: 70s-funk
card: Funk/Voices/70s-funk
genre: Funk
subgenre: 70s-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 48..79
voices[triad] : | R+b3+5 . R+b3+5 . ' . . R+b3+5 . ' . . . . ' R+b3+5 . R+b3+5 . |
voicesVel     : | 8 . 6 . ' . . 7 . ' . . . . ' 8 . 7 . |
```
Varies verseCell1 in 2 steps: a soft answer lands on the 'and' of 1 and another on the 'and' of 4.

```pattern
style: 70s-funk
card: Funk/Voices/70s-funk
genre: Funk
subgenre: 70s-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
register: MIDI 48..79
voices[triad] : | R+b3+5 . . . ' . . R+b3+5 . ' R+b3+5 . . . ' R+b3+b7 . . . |
voicesVel     : | 8 . . . ' . . 7 . ' 8 . . . ' 7 . . . |
```
Keeps the chant in beats 1 and 2, then turns in the last 2 beats with a stab on beat 3 and a lower third-flat7 tag on beat 4.

```pattern
style: 70s-funk
card: Funk/Voices/70s-funk
genre: Funk
subgenre: 70s-funk
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Em9 | Em9 | Em9 | Em9 | A13 | A13 | Em9 | B7#9 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..79
voices[cluster] : | R+b7+9 . . . ' . . . R+b7+9 ' . . . . ' R+b7+9 . . . | R+b7+9 . . . ' . . . R+b7+9 ' . . . . ' R+b7+9 . . . | R+b7+9 . . R+b3+5 ' . . . R+b7+9 ' . . . . ' R+b7+9 . R+b3+5 . | R+b7+9 . . . ' . . . R+b7+9 ' . . . . ' R+b7+9 . R+5+9 . | R+b7+9 . . . ' . . . R+b7+9 ' . . . . ' R+b7+9 . . . | R+b7+9 . . . ' . . . R+b7+9 ' . . . . ' R+b7+9 . . . | R+b7+9 . . R+b3+b7 ' . . . R+b7+9 ' . . . . ' R+b7+9 . . . | R+b7+9 . . . ' . . . R+b7+9 ' R+3+b7 . R+b7+9 . ' R+3+5 R+b7+9 R+3+b7 R+b7+9 |
voicesVel       : | 8 . . . ' . . . 7 ' . . . . ' 8 . . . | 8 . . . ' . . . 7 ' . . . . ' 8 . . . | 8 . . 6 ' . . . 7 ' . . . . ' 8 . 6 . | 8 . . . ' . . . 7 ' . . . . ' 8 . 6 . | 8 . . . ' . . . 7 ' . . . . ' 8 . . . | 8 . . . ' . . . 7 ' . . . . ' 8 . . . | 8 . . 6 ' . . . 7 ' . . . . ' 8 . . . | 9 . . . ' . . . 7 ' 9 . 8 . ' 9 8 9 9 |```
Bars 1, 2, 5 and 6 are the identical chant figure; bar 3 adds a soft answer on the 'a' of 1 and a lower third answer on the 'and' of 4 (2 steps); bar 4 turns the last beat into a single fifth-ninth answer (1 step, in the last beat); bar 7 adds a third-flat7 answer on the 'a' of 1 (1 step); bar 8 climbs through beats 3 and 4 with dominant voicings (6 steps) into the chorus.

```pattern
style: 70s-funk
card: Funk/Voices/70s-funk
genre: Funk
subgenre: 70s-funk
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Em9 | A13 | Em9 | A13 | Em9 | A13 | B7#9 | B7#9 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..79
voices[cluster] : | R+b7+9 . R+b7+9 . ' . . R+b7+9 . ' . . R+b7+9 . ' . . R+b7+9 . | R+b7+9 . R+b7+9 . ' . . R+b7+9 . ' . . R+b7+9 . ' . . R+b7+9 . | R+b7+9 . R+b7+9 . ' R+b3+b7 . R+b7+9 . ' . . R+b7+9 R+5+9 ' . . R+b7+9 . | R+b7+9 . R+b7+9 . ' . . R+b7+9 . ' . . R+b7+9 . ' R+b7+9 . R+5+9 . | R+b7+9 . R+b7+9 . ' . . R+b7+9 . ' . . R+b7+9 . ' . . R+b7+9 . | R+b7+9 . R+b7+9 . ' . . R+b7+9 . ' . . R+b7+9 . ' . . R+b7+9 . | R+b7+9 . R+3+b7 . ' . . R+b7+9 . ' . . R+b7+9 . ' . . R+3+b7 . | R+b7+9 . R+b7+9 . ' . . R+b7+9 . ' R+3+b7 . R+b7+9 . ' R+3+5 R+b7+9 R+3+b7 R+b7+9 |
voicesVel       : | 9 . 7 . ' . . 7 . ' . . 8 . ' . . 7 . | 9 . 7 . ' . . 7 . ' . . 8 . ' . . 7 . | 9 . 7 . ' 7 . 7 . ' . . 8 6 ' . . 7 . | 9 . 7 . ' . . 7 . ' . . 8 . ' 8 . 7 . | 9 . 7 . ' . . 7 . ' . . 8 . ' . . 7 . | 9 . 7 . ' . . 7 . ' . . 8 . ' . . 7 . | 9 . 8 . ' . . 7 . ' . . 8 . ' . . 8 . | 9 . 8 . ' . . 7 . ' 9 . 8 . ' 9 8 9 9 |```
Chorus adds a chant stab on the 'a' of 1 and a fifth-ninth colour on the 'a' of 3; bar 3 adds a flat-third answer on beat 2 and a fifth-ninth answer on the 'a' of 3 (2 steps); bar 4 turns the last beat into two answers (2 steps, all in the last beat); bar 7 swaps the stabs on the 'and' of 2 and the 'and' of 4 to a dominant shell (2 steps); bar 8 runs a dominant climb through beats 3 and 4 (5 steps) into the next section.

```pattern
style: p-funk
card: Funk/Voices/p-funk
genre: Funk
subgenre: p-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-110
register: MIDI 48..79
voices[cluster] : | R+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7+13 ~ ~ ~ ' ~ ~ . . |
voicesVel       : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
Long chant pad: root-flat7-ninth for beats 1 and 2 and a thirteenth colour on beat 3, each vowel held with no re-attack and left to ring under the lead.

```pattern
style: p-funk
card: Funk/Voices/p-funk
genre: Funk
subgenre: p-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-110
register: MIDI 48..79
voices[cluster] : | R+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7+13 ~ ~ ~ ' ~ ~ R+5+9 x |
voicesVel       : | 6 . . . ' . . . . ' 6 . . . ' . . 5 4 |
```
Varies verseCell1 in 2 steps: the 'and' of 4 opens to a fifth-ninth vowel and the 'a' of 4 becomes a short closed-mouth answer.

```pattern
style: p-funk
card: Funk/Voices/p-funk
genre: Funk
subgenre: p-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 94-110
register: MIDI 48..79
voices[cluster] : | R+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+b7+13 . x . ' R+5+9 . x . |
voicesVel       : | 6 . . . ' . . . . ' 7 . 4 . ' 6 . 4 . |
```
Keeps the long vowel in beats 1 and 2, then turns in the last 2 beats with a thirteenth stab and two closed-mouth answers.

```pattern
style: minneapolis-funk
card: Funk/Voices/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 48..79
voices[triad] : | R+b3+5 . . . ' . . . R+b3+5 ' . . . . ' . . R+b3+5 . |
voicesVel     : | 8 . . . ' . . . 7 ' . . . . ' . . 7 . |
```
Clipped group-vocal anchor: short triads on the One, the 'a' of 2 and the 'and' of 4, cut with the breath so the machine and the lead stay dry.

```pattern
style: minneapolis-funk
card: Funk/Voices/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 48..79
voices[triad] : | R+b3+5 . . R+b3+5 ' . . . R+b3+5 ' . . . . ' R+b3+5 . R+b3+5 . |
voicesVel     : | 8 . . 7 ' . . . 7 ' . . . . ' 7 . 7 . |
```
Varies verseCell1 in 2 steps: an answer lands on the 'a' of 1 and another on beat 4.

```pattern
style: minneapolis-funk
card: Funk/Voices/minneapolis-funk
genre: Funk
subgenre: minneapolis-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 48..79
voices[triad] : | R+b3+5 . . . ' . . . R+b3+5 ' R+b3+5 . R+b3+5 . ' R+b3+5 . R+b3+5 . |
voicesVel     : | 8 . . . ' . . . 7 ' 8 . 7 . ' 8 . 7 . |
```
Keeps the clipped chant in beats 1 and 2, then turns in the last 2 beats with four short answers, all equal in length.

```pattern
style: funk-rock
card: Funk/Voices/funk-rock
genre: Funk
subgenre: funk-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 48..79
voices[unison+12] : | R+8 . . . ' . . . . ' R+8 . . . ' . . . . |
voicesVel         : | 9 . . . ' . . . . ' 9 . . . ' . . . . |
```
Shouted octave-unison anchor: one hard root-and-octave shout on the One and one on beat 3, with the rest of the bar left to the guitar riff.

```pattern
style: funk-rock
card: Funk/Voices/funk-rock
genre: Funk
subgenre: funk-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 48..79
voices[unison+12] : | R+8 . . . ' . . R+8 . ' R+8 . . . ' . . R+8 . |
voicesVel         : | 9 . . . ' . . 8 . ' 9 . . . ' . . 8 . |
```
Varies verseCell1 in 2 steps: a shout lands on the 'a' of 2 and another on the 'and' of 4.

```pattern
style: funk-rock
card: Funk/Voices/funk-rock
genre: Funk
subgenre: funk-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 48..79
voices[unison+12] : | R+8 . . . ' . . . . ' R+8 . R+8 . ' R+8 . . . |
voicesVel         : | 9 . . . ' . . . . ' 9 . 8 . ' 9 . . . |
```
Keeps the One and beat-3 shouts, then turns in the last 2 beats with two octave shouts and a final accent on beat 4.

```pattern
style: go-go
card: Funk/Voices/go-go
genre: Funk
subgenre: go-go
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
register: MIDI 48..79
voices[triad] : | R+b3+5 . . . . . ' . . . . . . ' R+b3+5 . . . . . ' . . . . . . |
voicesVel     : | 8 . . . . . ' . . . . . . ' 8 . . . . . ' . . . . . . |
```
Call-and-response chant anchor: the group answers on the One and on the first triplet of beat 3, leaving the lead call in between.

```pattern
style: go-go
card: Funk/Voices/go-go
genre: Funk
subgenre: go-go
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
register: MIDI 48..79
voices[triad] : | R+b3+5 . . . . . ' R+b3+5 . . . . . ' R+b3+5 . . . . . ' R+b3+5 . . . . . |
voicesVel     : | 8 . . . . . ' 7 . . . . . ' 7 . . . . . ' 7 . . . . . |
```
Varies verseCell1 in 2 steps: answers fill the first triplet of beats 2 and 4, so the chant trades with the lead every two beats.

```pattern
style: go-go
card: Funk/Voices/go-go
genre: Funk
subgenre: go-go
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 94-106
register: MIDI 48..79
voices[triad] : | R+b3+5 . . . . . ' . . . . . . ' R+b3+5 . R+b3+5 . . . ' . R+b3+5 . R+b3+5 . . |
voicesVel     : | 8 . . . . . ' . . . . . . ' 8 . 7 . . . ' . 7 . 8 . . |
```
Keeps the one- and three-answers in beats 1 and 2, then turns in the last 2 beats with four stabs across beats 3 and 4.

```pattern
style: jazz-funk
card: Funk/Voices/jazz-funk
genre: Funk
subgenre: jazz-funk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-114
register: MIDI 48..79
voices[cluster] : | R+b3+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' . . . . |
voicesVel       : | 5 . . . ' . . . . ' . . . . ' . . . . |
```
Wordless jazz-funk pad: a four-note minor-ninth vowel on beats 1 and 2, then silence; the group is a colour, not a chant.

```pattern
style: jazz-funk
card: Funk/Voices/jazz-funk
genre: Funk
subgenre: jazz-funk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-114
register: MIDI 48..79
voices[cluster] : | R+b3+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' . . R+5+9+13 x |
voicesVel       : | 5 . . . ' . . . . ' . . . . ' . . 5 4 |
```
Varies verseCell1 in 2 steps: a fifth-ninth-thirteenth vowel opens on the 'and' of 4 and closes with a soft dead answer.

```pattern
style: jazz-funk
card: Funk/Voices/jazz-funk
genre: Funk
subgenre: jazz-funk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-114
register: MIDI 48..79
voices[cluster] : | R+b3+b7+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9+13 ~ ~ ~ ' b3+5+b7 . . . |
voicesVel       : | 5 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Keeps the pad in beats 1 and 2, then turns in the last 2 beats with a fifth-ninth-thirteenth chord on beat 3 and a lower colour on beat 4.

```pattern
style: boogie
card: Funk/Voices/boogie
genre: Funk
subgenre: boogie
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
register: MIDI 48..79
voices[triad] : | . . R+b3+5 . ' . . R+b3+5 . ' . . R+b3+5 . ' . . R+b3+5 . |
voicesVel     : | . . 7 . ' . . 6 . ' . . 7 . ' . . 6 . |
```
Boogie group-vocal anchor: short 'ooh' triads on the 'and' of every beat, clipped and dry, with the downbeats left to the machine and the lead.

```pattern
style: boogie
card: Funk/Voices/boogie
genre: Funk
subgenre: boogie
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
register: MIDI 48..79
voices[triad] : | . . R+b3+5 R+b3+5 ' . . R+b3+5 . ' . . R+b3+5 . ' R+b3+5 . R+b3+5 . |
voicesVel     : | . . 7 7 ' . . 6 . ' . . 7 . ' 7 . 7 . |
```
Varies verseCell1 in 2 steps: the 'a' of 1 doubles the vowel and beat 4 opens with another.

```pattern
style: boogie
card: Funk/Voices/boogie
genre: Funk
subgenre: boogie
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-118
register: MIDI 48..79
voices[triad] : | . . R+b3+5 . ' . . R+b3+5 . ' R+b3+5 . R+b3+5 . ' R+b3+5 . R+b3+5 . |
voicesVel     : | . . 7 . ' . . 6 . ' 7 . 7 . ' 8 . 7 . |
```
Keeps the offbeat vowels in beats 1 and 2, then turns in the last 2 beats with four clipped triads.
