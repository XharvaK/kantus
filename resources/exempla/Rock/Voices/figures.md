# Rock / Voices: Pattern Figures

Structure-only idiomatic backing-vocal figures for all ten Rock styles. Entries, vowels and cut-offs are described; real timing and velocity curves come from recordings (see `_datasets/`), not from these blocks.

```pattern
style: classic-rock
card: Rock/Voices/classic-rock
genre: Rock
subgenre: classic-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 48..79
voices[cluster]   : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' R+5+8 ~ ~ ~ |
voicesVel         : | 6 . . . ' . . . . ' . . . . ' 6 . . . |
```
Three-part backing on root, fifth and octave: a two-beat 'ooh' on 1 and a two-beat answer on beat 4, with the middle of the bar left open for the lead.

```pattern
style: classic-rock
card: Rock/Voices/classic-rock
genre: Rock
subgenre: classic-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 48..79
voices[cluster]   : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' R+5+8 ~ R+5+8 ~ |
voicesVel         : | 6 . . . ' . . . . ' . . . . ' 6 . 6 . |
```
Varies verseCell1 in 2 steps: splits the beat-4 answer into two shorter 'ooh' entries and holds the second into the next bar.

```pattern
style: classic-rock
card: Rock/Voices/classic-rock
genre: Rock
subgenre: classic-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-128
register: MIDI 48..79
voices[cluster]   : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ . . ' R+5+8 ~ ~ ~ |
voicesVel         : | 6 . . . ' . . . . ' 6 . . . ' 7 . . . |
```
Keeps the opening 'ooh', then answers early on beat 3 and holds a third entry through beat 4 to lead into the chorus.

```pattern
style: classic-rock
card: Rock/Voices/classic-rock
genre: Rock
subgenre: classic-rock
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-124
progression: | Em | C | G | D | Em | C | Am | B7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..79
voices[cluster]   : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' R+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' R+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' R+3+5 ~ R+3+5 ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' R+5+8 ~ R+3+5 ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' R+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' R+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' R+b3+5 ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' R+3+b7 ~ R+3+b7 ~ |
voicesVel         : | 6 . . . ' . . . . ' . . . . ' 6 . . . | 6 . . . ' . . . . ' . . . . ' 6 . . . | 6 . . . ' . . . . ' . . . . ' 7 . 7 . | 6 . . . ' . . . . ' . . . . ' 7 . 6 . | 6 . . . ' . . . . ' . . . . ' 6 . . . | 6 . . . ' . . . . ' . . . . ' 6 . . . | 6 . . . ' . . . . ' . . . . ' 6 . . . | 6 . . . ' . . . . ' . . . . ' 8 . 7 . |```
Bars 1, 2, 5 and 6 keep the neutral root-fifth-octave 'ooh' that fits both Em and C. Bar 3 opens the third for G major and adds a second entry on the 'and' of 4 (2 steps). Bar 4 answers with a major third on the last group (1 step). Bar 7 turns the answer into a minor third for Am (1 step). Bar 8 closes on the dominant with a major third and flat seventh, then repeats the stack (2 steps), a bigger cadence than bar 4.

```pattern
style: classic-rock
card: Rock/Voices/classic-rock
genre: Rock
subgenre: classic-rock
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-124
progression: | G | D | Em | C | G | D | C | D |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..81
voices[cluster]   : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' R+b3+5 ~ R+b3+5 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' R+3+5 ~ R+3+5 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' . . R+3+5 . ' R+3+5 ~ ~ ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' 3+5+8 R+3+5 3+5+8 R+3+5 |
voicesVel         : | 7 . . . ' . . . . ' . . . . ' 7 . . . | 7 . . . ' . . . . ' . . . . ' 7 . . . | 7 . . . ' . . . . ' . . . . ' 7 . 7 . | 7 . . . ' . . . . ' . . . . ' 7 . 7 . | 7 . . . ' . . . . ' . . . . ' 7 . . . | 7 . . . ' . . . . ' . . . . ' 7 . . . | 7 . . . ' . . . . ' . . 6 . ' 7 . . . | 7 . . . ' . . . . ' . . . . ' 8 7 8 7 |```
Chorus lifts to major-triad 'ah' stacks at higher velocity. Bar 3 opens the minor third for Em and doubles the last entry (2 steps). Bar 4 adds a second entry in the last group (1 step). Bar 7 adds a short stack on the 'and' of 3 (1 step). Bar 8 runs four entries through beat 4 and alternates the inversion, a bigger finish than bar 4.

```pattern
style: hard-rock
card: Rock/Voices/hard-rock
genre: Rock
subgenre: hard-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
register: MIDI 45..76
voices[mono]      : | R ~ ~ . ' . . R ~ ' . . . . ' R ~ ~ ~ |
voicesVel         : | 8 . . . ' . . 7 . ' . . . . ' 8 . . . |
```
Unison gang shout on the tonic: a short 'hey' on 1, a second on the 'and' of 2 and a longer shout on beat 4, all at one pitch.

```pattern
style: hard-rock
card: Rock/Voices/hard-rock
genre: Rock
subgenre: hard-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
register: MIDI 45..76
voices[mono]      : | R ~ ~ . ' . . R ~ ' . . . . ' R ~ R ~ |
voicesVel         : | 8 . . . ' . . 7 . ' . . . . ' 8 . 8 . |
```
Varies verseCell1 in 1 step: splits the beat-4 shout into two attacks so the gang lands with the last two guitar chugs.

```pattern
style: hard-rock
card: Rock/Voices/hard-rock
genre: Rock
subgenre: hard-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
register: MIDI 45..76
voices[mono]      : | R ~ ~ . ' . . R ~ ' R ~ . . ' R ~ ~ ~ |
voicesVel         : | 8 . . . ' . . 7 . ' 9 . . . ' 8 . . . |
```
Keeps the first half, then moves the shout to beat 3 and holds the tonic through beat 4 into the next section.

```pattern
style: garage-rock
card: Rock/Voices/garage-rock
genre: Rock
subgenre: garage-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
register: MIDI 48..74
voices[mono]      : | R ~ ~ ~ ' . . . . ' R ~ ~ ~ ' . . . . |
voicesVel         : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Ragged two-voice unison: one shouted tonic on 1 and one on 3, each cut short, with no harmony above.

```pattern
style: garage-rock
card: Rock/Voices/garage-rock
genre: Rock
subgenre: garage-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
register: MIDI 48..74
voices[mono]      : | R ~ ~ ~ ' . . . . ' R ~ ~ ~ ' . . R ~ |
voicesVel         : | 6 . . . ' . . . . ' 5 . . . ' . . 5 . |
```
Varies verseCell1 in 1 step: adds a late tonic shout on the 'and' of 4 that runs into the next phrase.

```pattern
style: garage-rock
card: Rock/Voices/garage-rock
genre: Rock
subgenre: garage-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-144
register: MIDI 48..74
voices[mono]      : | R ~ ~ ~ ' . . . . ' R ~ R ~ ' . . . . |
voicesVel         : | 6 . . . ' . . . . ' 6 . 5 . ' . . . . |
```
Keeps the beat-1 shout, then doubles the beat-3 shout and cuts off before beat 4, leaving the room audible.

```pattern
style: punk
card: Rock/Voices/punk
genre: Rock
subgenre: punk
part: verseCell1
same_as: Rock/Voices/garage-rock
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
register: MIDI 48..72
voices[mono]      : | R ~ ~ ~ ' . . . . ' R ~ ~ ~ ' . . . . |
voicesVel         : | 9 . . . ' . . . . ' 9 . . . ' . . . . |```
Two- or three-voice gang shout on the tonic, one on 1 and one on 3, each a single short syllable with no vibrato. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: punk
card: Rock/Voices/punk
genre: Rock
subgenre: punk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
register: MIDI 48..72
voices[mono]      : | R ~ ~ ~ ' . . . . ' R ~ ~ ~ ' . . R ~ |
voicesVel         : | 9 . . . ' . . . . ' 9 . . . ' . . 8 . |
```
Varies verseCell1 in 1 step: adds a pickup shout on the 'and' of 4, the usual 'hey' into the chorus.

```pattern
style: punk
card: Rock/Voices/punk
genre: Rock
subgenre: punk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 168-192
register: MIDI 48..72
voices[mono]      : | R ~ ~ ~ ' . . . . ' R ~ R ~ ' . . . . |
voicesVel         : | 9 . . . ' . . . . ' 9 . 9 . ' . . . . |
```
Keeps the beat-1 shout, then two quick shouts across beat 3 and a hard stop, leaving beat 4 silent for the drum pickup.

```pattern
style: pop-punk
card: Rock/Voices/pop-punk
genre: Rock
subgenre: pop-punk
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 156-184
register: MIDI 48..79
voices[cluster]   : | R+5+8 ~ R+5+8 ~ ' R+5+8 ~ R+5+8 ~ ' R+5+8 ~ R+5+8 ~ ' R+5+8 ~ R+5+8 ~ |
voicesVel         : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 8 . |
```
Three-part 'whoa' chant on open fifths and octaves: every 8th attacked, with the last 8th accented for the chorus lift.

```pattern
style: pop-punk
card: Rock/Voices/pop-punk
genre: Rock
subgenre: pop-punk
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 156-184
register: MIDI 48..79
voices[cluster]   : | R+5+8 ~ R+5+8 ~ ' R+5+8 ~ R+5+8 ~ ' R+5+8 ~ R+5+8 ~ ' R+5+8 ~ x ~ |
voicesVel         : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 3 . |
```
Varies verseCell1 in 2 steps: chokes the final 8th into a dead note, a clipped pop-punk ending.

```pattern
style: pop-punk
card: Rock/Voices/pop-punk
genre: Rock
subgenre: pop-punk
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 156-184
register: MIDI 48..79
voices[cluster]   : | R+5+8 ~ R+5+8 ~ ' R+5+8 ~ R+5+8 ~ ' R+5+8 ~ . . ' R+5+8 ~ ~ ~ |
voicesVel         : | 7 . 6 . ' 7 . 6 . ' 8 . . . ' 7 . . . |
```
Keeps the chant through beat 2, stops on beat 3 and holds one long 'whoa' through beat 4 into the chorus.

```pattern
style: grunge
card: Rock/Voices/grunge
genre: Rock
subgenre: grunge
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-132
register: MIDI 43..76
voices[unison+12] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' R+8 ~ ~ ~ |
voicesVel         : | 6 . . . ' . . . . ' . . . . ' 6 . . . |
```
One low voice doubled at the octave: a two-beat drone on 1 and a two-beat answer on beat 4, sung without vibrato and left slightly under the guitar.

```pattern
style: grunge
card: Rock/Voices/grunge
genre: Rock
subgenre: grunge
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-132
register: MIDI 43..76
voices[unison+12] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' R+8 ~ R+8 ~ |
voicesVel         : | 6 . . . ' . . . . ' . . . . ' 6 . 5 . |
```
Varies verseCell1 in 2 steps: splits the beat-4 answer into two flat entries, the second quieter and behind the beat.

```pattern
style: grunge
card: Rock/Voices/grunge
genre: Rock
subgenre: grunge
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-132
register: MIDI 43..76
voices[unison+12] : | R+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+8 ~ . . ' R+8 ~ ~ ~ |
voicesVel         : | 6 . . . ' . . . . ' 5 . . . ' 6 . . . |
```
Keeps the opening drone, answers early on beat 3 and holds the octave through beat 4 into the loud section.

```pattern
style: alt-indie-rock
card: Rock/Voices/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 116-152
register: MIDI 55..79
voices[mono]      : | R ~ ~ ~ ' . . 5 ~ ' . . . . ' R ~ ~ ~ |
voicesVel         : | 5 . . . ' . . 4 . ' . . . . ' 5 . . . |
```
One soft harmony line a fifth above the lead: a long tonic on 1, a short fifth on the 'and' of 2 and a tonic answer on beat 4.

```pattern
style: alt-indie-rock
card: Rock/Voices/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 116-152
register: MIDI 55..79
voices[mono]      : | R ~ ~ ~ ' . . 5 ~ ' . . . . ' R ~ 5 ~ |
voicesVel         : | 5 . . . ' . . 4 . ' . . . . ' 5 . 4 . |
```
Varies verseCell1 in 1 step: adds a fifth on the 'and' of 4, ending the phrase on the open interval rather than the tonic.

```pattern
style: alt-indie-rock
card: Rock/Voices/alt-indie-rock
genre: Rock
subgenre: alt-indie-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 116-152
register: MIDI 55..79
voices[mono]      : | R ~ ~ ~ ' . . 5 ~ ' 8 ~ . . ' R ~ ~ ~ |
voicesVel         : | 5 . . . ' . . 4 . ' 5 . . . ' 5 . . . |
```
Keeps the first half, then lifts to the octave on beat 3 and returns to the tonic on beat 4, a quiet two-note hook.

```pattern
style: halftime-rock
card: Rock/Voices/halftime-rock
genre: Rock
subgenre: halftime-rock
part: verseCell1
same_as: Pop/Voices/modern-pop
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-88
register: MIDI 43..72
voices[cluster]   : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel         : | 5 . . . ' . . . . ' 4 . . . ' . . . . |```
Low three-part drone in half time: one held stack on 1 and one on 3, both left to ring for two slow beats over the riff. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: halftime-rock
card: Rock/Voices/halftime-rock
genre: Rock
subgenre: halftime-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-88
register: MIDI 43..72
voices[cluster]   : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ R+5+8 ~ |
voicesVel         : | 5 . . . ' . . . . ' 4 . . . ' . . 4 . |
```
Varies verseCell1 in 2 steps: adds a late stack on the 'and' of 4 and holds it into the next bar, thickening the turnaround.

```pattern
style: halftime-rock
card: Rock/Voices/halftime-rock
genre: Rock
subgenre: halftime-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-88
register: MIDI 43..72
voices[cluster]   : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ . . ' R+5+8 ~ ~ ~ |
voicesVel         : | 5 . . . ' . . . . ' 4 . . . ' 5 . . . |
```
Holds the first two beats, answers on beat 3 and sustains the final stack through beat 4, so the section change arrives over a held chord.

```pattern
style: southern-rock
card: Rock/Voices/southern-rock
genre: Rock
subgenre: southern-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 48..79
voices[cluster]   : | R+5+8 ~ ~ . ' . . R+5+8 . ' . . . . ' R+5+8 ~ ~ . |
voicesVel         : | 6 . . . ' . . 5 . ' . . . . ' 6 . . . |
```
Three-part southern harmony on open fifth and octave: a dotted-8th stack on 1, a short answer on the 'and' of 2 and a third stack on beat 4.

```pattern
style: southern-rock
card: Rock/Voices/southern-rock
genre: Rock
subgenre: southern-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 48..79
voices[cluster]   : | R+5+8 ~ ~ . ' . . R+5+8 . ' . . . . ' R+5+8 ~ R+5+8 ~ |
voicesVel         : | 6 . . . ' . . 5 . ' . . . . ' 6 . 5 . |
```
Varies verseCell1 in 2 steps: splits the beat-4 stack into two entries so the harmony moves with the organ swell.

```pattern
style: southern-rock
card: Rock/Voices/southern-rock
genre: Rock
subgenre: southern-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 48..79
voices[cluster]   : | R+5+8 ~ ~ . ' . . R+5+8 . ' R+5+8 ~ . . ' R+5+8 ~ . . |
voicesVel         : | 6 . . . ' . . 5 . ' 6 . . . ' 6 . . . |
```
Keeps the first half, then two separated stacks across beats 3-4, each cut short so the guitars can answer.

```pattern
style: post-rock
card: Rock/Voices/post-rock
genre: Rock
subgenre: post-rock
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-124
register: MIDI 52..81
voices[cluster]   : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel         : | 3 . . . ' . . . . ' . . . . ' . . . . |
```
Wordless three-part choir on one held stack for the whole bar, entering under the guitar figure at low dynamics.

```pattern
style: post-rock
card: Rock/Voices/post-rock
genre: Rock
subgenre: post-rock
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-124
register: MIDI 52..81
voices[cluster]   : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel         : | 3 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: re-enters on beat 3 so the choir breathes with the 8-bar build instead of holding one long note.

```pattern
style: post-rock
card: Rock/Voices/post-rock
genre: Rock
subgenre: post-rock
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-124
register: MIDI 52..81
voices[cluster]   : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ |
voicesVel         : | 3 . . . ' . . . . ' 4 . . . ' 5 . . . |
```
Keeps the opening stack, re-enters on beat 3 and adds a third entry on beat 4, a small crescendo into the next layer.
