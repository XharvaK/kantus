# Electronic / Voices: Pattern Figures

Structure-only backing-vocal figures for all nineteen Electronic styles. Every block is a single backing stack on one lane, so the voicing label describes every attack in that block; syllables are not written, only entry, length and velocity. Degrees are chord-relative to the bar's chord in the genre test charts (`Electronic/genre.md`, A minor). Real timing and vibrato are measured separately from recordings (see `_datasets/`).

## 1. classic-house

```pattern
style: classic-house
card: Electronic/Voices/classic-house
genre: Electronic
subgenre: classic-house
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
register: MIDI 48..72
voices[triad] : | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . |
voicesVel    : | . . 6 . ' . . 7 . ' . . 6 . ' . . 6 . |
```
Backing triads stab on every offbeat eighth, short and even, the top note sitting below the lead vocal.

```pattern
style: classic-house
card: Electronic/Voices/classic-house
genre: Electronic
subgenre: classic-house
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
register: MIDI 48..72
voices[triad] : | . . R+3+5 . ' . . 3+5+8 . ' . . R+3+5 . ' . . 3+5+8 . |
voicesVel    : | . . 6 . ' . . 7 . ' . . 6 . ' . . 6 . |
```
The stabs on the 'and' of 2 and the 'and' of 4 move to the first inversion; the rhythm does not change.

```pattern
style: classic-house
card: Electronic/Voices/classic-house
genre: Electronic
subgenre: classic-house
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
register: MIDI 48..72
voices[triad] : | . . R+3+5 . ' . . R+3+5 . ' R+3+5 . 3+5+8 . ' R+3+5 . 3+5+8 . |
voicesVel    : | . . 6 . ' . . 7 . ' 6 . 7 . ' 6 . 7 . |
```
Beats 1 and 2 keep the offbeat stabs; the last two beats answer with four stabs, alternating root position and first inversion.

```pattern
style: classic-house
card: Electronic/Voices/classic-house
genre: Electronic
subgenre: classic-house
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..72
voices[triad] : | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . 3+5+8 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' 3+5+8 . R+3+5 R+3+5 | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . 3+5+8 . ' . . R+3+5 . ' . . R+3+5 . | . . R+3+5 . ' . . R+3+5 . ' . . R+3+5 . ' R+3+5 3+5+8 R+3+5 3+5+8 |
voicesVel    : | . . 6 . ' . . 7 . ' . . 6 . ' . . 6 . | . . 6 . ' . . 7 . ' . . 6 . ' . . 6 . | . . 6 . ' . . 7 . ' . . 6 . ' . . 6 . | . . 6 . ' . . 7 . ' . . 6 . ' 6 . 6 7 | . . 6 . ' . . 7 . ' . . 6 . ' . . 6 . | . . 6 . ' . . 7 . ' . . 6 . ' . . 6 . | . . 6 . ' . . 7 . ' . . 6 . ' . . 6 . | . . 6 . ' . . 7 . ' . . 6 . ' 6 7 7 8 |
```
Bars 1, 2, 5 and 6 hold the anchor; bar 3 moves the stab on the 'and' of 3 to the first inversion; bar 4 adds a first-inversion stab on beat 4 and a root stab on the 'a' of 4; bar 7 inverts the 'and' of 2; bar 8 answers with four stabs through beat 4.

```pattern
style: classic-house
card: Electronic/Voices/classic-house
genre: Electronic
subgenre: classic-house
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-128
progression: | F | C | G | Am | F | C | G | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..72
voices[triad] : | . R+3+5 . 3+5+8 ' . R+3+5 . 3+5+8 ' . R+3+5 . 3+5+8 ' . R+3+5 . 3+5+8 | . R+3+5 . 3+5+8 ' . R+3+5 . 3+5+8 ' . R+3+5 . 3+5+8 ' . R+3+5 . 3+5+8 | . R+3+5 . 3+5+8 ' . R+3+5 . 3+5+8 ' . R+3+5 . R+3+5 ' . R+3+5 . 3+5+8 | . R+3+5 . 3+5+8 ' . R+3+5 . 3+5+8 ' . R+3+5 . 3+5+8 ' R+3+5 R+3+5 . 3+5+8 | . R+3+5 . 3+5+8 ' . R+3+5 . 3+5+8 ' . R+3+5 . 3+5+8 ' . R+3+5 . 3+5+8 | . R+3+5 . 3+5+8 ' . R+3+5 . 3+5+8 ' . R+3+5 . 3+5+8 ' . R+3+5 . 3+5+8 | . R+3+5 . 3+5+8 ' . 3+5+8 . 3+5+8 ' . R+3+5 . 3+5+8 ' . R+3+5 . 3+5+8 | . R+3+5 . 3+5+8 ' . R+3+5 . 3+5+8 ' . R+3+5 . 3+5+8 ' R+3+5 R+3+5 R+3+5 3+5+8 |
voicesVel    : | . 7 . 8 ' . 7 . 8 ' . 7 . 8 ' . 7 . 8 | . 7 . 8 ' . 7 . 8 ' . 7 . 8 ' . 7 . 8 | . 7 . 8 ' . 7 . 8 ' . 7 . 8 ' . 7 . 8 | . 7 . 8 ' . 7 . 8 ' . 7 . 8 ' 7 8 . 8 | . 7 . 8 ' . 7 . 8 ' . 7 . 8 ' . 7 . 8 | . 7 . 8 ' . 7 . 8 ' . 7 . 8 ' . 7 . 8 | . 7 . 8 ' . 7 . 8 ' . 7 . 8 ' . 7 . 8 | . 7 . 8 ' . 7 . 8 ' . 7 . 8 ' 7 8 8 8 |
```
The chorus doubles the stabs to every second 16th with harder velocities; bar 3 returns the stab on the 'a' of 3 to root position; bar 4 adds a root stab on beat 4 and turns the 'e' of 4 to root position; bar 7 inverts the stab on the 'e' of 2; bar 8 runs four stabs on beat 4.

## 2. deep-house

```pattern
style: deep-house
card: Electronic/Voices/deep-house
genre: Electronic
subgenre: deep-house
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
register: MIDI 48..77
voices[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel    : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
A held triad on beat 1 runs through the whole first half, then a softer first-inversion triad from beat 3 to the end of the bar.

```pattern
style: deep-house
card: Electronic/Voices/deep-house
genre: Electronic
subgenre: deep-house
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
register: MIDI 48..77
voices[triad] : | R+3+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel    : | 5 . . . ' . . . . ' 4 . . . ' . . . . |
```
The two held chords take an added ninth colour; the entries and lengths stay the same.

```pattern
style: deep-house
card: Electronic/Voices/deep-house
genre: Electronic
subgenre: deep-house
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-125
register: MIDI 48..77
voices[triad] : | R+3+5 ~ ~ ~ ' ~ ~ R+3+5 ~ ' ~ ~ ~ . ' 3+5+9 ~ ~ ~ |
voicesVel    : | 5 . . . ' . . 4 . ' . . . . ' 4 . . . |
```
The first chord holds through the 'e' of 2, the second enters on the 'and' of 2 and the last chord waits for beat 4.

## 3. tech-house

```pattern
style: tech-house
card: Electronic/Voices/tech-house
genre: Electronic
subgenre: tech-house
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-128
register: MIDI 52..79
voices[mono] : | . . . R ' . . . R ' . . . 5 ' . . . R |
voicesVel    : | . . . 6 ' . . . 5 ' . . . 6 ' . . . 5 |
```
Four clipped single-note syllables on the 'a' of each beat, so the voice chops against the kick rather than over it.

```pattern
style: tech-house
card: Electronic/Voices/tech-house
genre: Electronic
subgenre: tech-house
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-128
register: MIDI 52..79
voices[mono] : | . . . R ' . . . R ' . . . 3 ' . . . 5 |
voicesVel    : | . . . 6 ' . . . 5 ' . . . 6 ' . . . 5 |
```
The third and fourth syllables change pitch to the third and fifth; the placement and cut-offs stay clipped.

```pattern
style: tech-house
card: Electronic/Voices/tech-house
genre: Electronic
subgenre: tech-house
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 122-128
register: MIDI 52..79
voices[mono] : | . . . R ' . . . R ' . R . 5 ' . 3 . R |
voicesVel    : | . . . 6 ' . . . 5 ' . 6 . 5 ' . 6 . 5 |
```
The first two beats keep the two chops; the last two beats answer with four syllables on the 'e' of 3, beat 4, the 'e' of 4 and the 'a' of 4, root, fifth, third, root.

## 4. techno

```pattern
style: techno
card: Electronic/Voices/techno
genre: Electronic
subgenre: techno
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 45..72
voices[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' 5 ~ ~ ~ |
voicesVel    : | 6 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
A long root chant fills the first half of the bar, then a shorter root and a fifth hold the second half, dry and unadorned.

```pattern
style: techno
card: Electronic/Voices/techno
genre: Electronic
subgenre: techno
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 45..72
voices[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' 2 ~ ~ ~ |
voicesVel    : | 6 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
The last held note moves from the fifth to the second, a colder interval that avoids a singable cadence.

```pattern
style: techno
card: Electronic/Voices/techno
genre: Electronic
subgenre: techno
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 45..72
voices[mono] : | R ~ ~ ~ ' ~ ~ 2 ~ ' R ~ ~ ~ ' 5 ~ ~ ~ |
voicesVel    : | 6 . . . ' . . 5 . ' 5 . . . ' 6 . . . |
```
The root releases on the 'e' of 2, a second enters on the 'and' of 2 for two steps, then the root and fifth close the bar.

## 5. minimal

```pattern
style: minimal
card: Electronic/Voices/minimal
genre: Electronic
subgenre: minimal
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
register: MIDI 50..74
voices[mono] : | . . . . ' . . . . ' . . . . ' . R . . |
voicesVel    : | . . . . ' . . . . ' . . . . ' . 4 . . |
```
One short root syllable on the 'e' of 4, almost a sample fragment, with the rest of the bar silent.

```pattern
style: minimal
card: Electronic/Voices/minimal
genre: Electronic
subgenre: minimal
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
register: MIDI 50..74
voices[mono] : | . . . . ' . . . . ' . . . . ' . 5 . . |
voicesVel    : | . . . . ' . . . . ' . . . . ' . 4 . . |
```
The single syllable moves up to the fifth; its length and low level are unchanged.

```pattern
style: minimal
card: Electronic/Voices/minimal
genre: Electronic
subgenre: minimal
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-130
register: MIDI 50..74
voices[mono] : | . . . . ' R . . . ' . . . . ' . 5 . . |
voicesVel    : | . . . . ' 4 . . . ' . . . . ' . 4 . . |
```
A quiet root appears on beat 2 and the fragment on the 'e' of 4 answers a fifth higher.

## 6. acid

```pattern
style: acid
card: Electronic/Voices/acid
genre: Electronic
subgenre: acid
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-135
register: MIDI 48..76
voices[mono] : | R . . 3 ' . . R . ' . 5 . . ' R . . 3 |
voicesVel    : | 7 . . 6 ' . . 7 . ' . 6 . . ' 8 . . 6 |
```
Six short root-third-fifth shouts spread across the bar, loud on the downbeats and clipped between them.

```pattern
style: acid
card: Electronic/Voices/acid
genre: Electronic
subgenre: acid
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-135
register: MIDI 48..76
voices[mono] : | R . . 3 ' . . 5 . ' . R . . ' R . . 3 |
voicesVel    : | 7 . . 6 ' . . 7 . ' . 6 . . ' 8 . . 6 |
```
The third and fourth shouts swap root and fifth, which turns the phrase around without adding a note.

```pattern
style: acid
card: Electronic/Voices/acid
genre: Electronic
subgenre: acid
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-135
register: MIDI 48..76
voices[mono] : | R . . 3 ' . . . . ' R . 3 . ' 5 . R . |
voicesVel    : | 7 . . 6 ' . . . . ' 8 . 7 . ' 7 . 8 . |
```
The first half keeps the opening pair; the last two beats shout root, third, fifth and root again, crowding the 303.

## 7. electro

```pattern
style: electro
card: Electronic/Voices/electro
genre: Electronic
subgenre: electro
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
register: MIDI 48..79
voices[triad] : | R+3+5 . . . ' R+3+5 . . . ' R+3+5 . . . ' R+3+5 . . . |
voicesVel    : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . |
```
A vocoder triad on each beat, short and square, with the root doubled in the mid register.

```pattern
style: electro
card: Electronic/Voices/electro
genre: Electronic
subgenre: electro
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
register: MIDI 48..79
voices[triad] : | R+3+5 . . . ' 3+5+8 . . . ' R+3+5 . . . ' 3+5+8 . . . |
voicesVel    : | 7 . . . ' 6 . . . ' 7 . . . ' 6 . . . |
```
The triads on beats 2 and 4 move to the first inversion, the classic vocoder lift.

```pattern
style: electro
card: Electronic/Voices/electro
genre: Electronic
subgenre: electro
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-130
register: MIDI 48..79
voices[triad] : | R+3+5 . . . ' R+3+5 . . . ' R+3+5 . 3+5+8 . ' R+3+5 . 3+5+8 . |
voicesVel    : | 7 . . . ' 6 . . . ' 7 . 6 . ' 7 . 6 . |
```
The first two beats hold the pattern; the last two beats answer with four alternating root and first-inversion triads.

## 8. breakbeat

```pattern
style: breakbeat
card: Electronic/Voices/breakbeat
genre: Electronic
subgenre: breakbeat
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 45..76
voices[open5] : | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ ~ ~ |
voicesVel    : | 8 . . . ' 8 . . . ' 8 . . . ' 8 . . . |
```
A root-fifth shout on every beat, held for a full beat so the sample tail rings over the break.

```pattern
style: breakbeat
card: Electronic/Voices/breakbeat
genre: Electronic
subgenre: breakbeat
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 45..76
voices[open5] : | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ R+5 ~ ' R+5 ~ ~ ~ |
voicesVel    : | 8 . . . ' 8 . . . ' 8 . 7 . ' 8 . . . |
```
Beat 3 splits into two shorter shouts, the second lighter, which gives the bar a big-beat push.

```pattern
style: breakbeat
card: Electronic/Voices/breakbeat
genre: Electronic
subgenre: breakbeat
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 125-140
register: MIDI 45..76
voices[open5] : | R+5 ~ ~ ~ ' R+5 ~ ~ ~ ' R+5 ~ R+5 ~ ' R+5 ~ R+5 ~ |
voicesVel    : | 8 . . . ' 8 . . . ' 7 . 8 . ' 7 . 8 . |
```
The first two beats stay whole; the last two beats answer with four half-beat shouts, accenting the offbeats.

## 9. drum-and-bass

```pattern
style: drum-and-bass
card: Electronic/Voices/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
register: MIDI 50..79
voices[triad] : | R+3+5 ~ ~ ~ ' ~ ~ 3+5+8 ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ |
voicesVel    : | 5 . . . ' . . 4 . ' . . . . ' 5 . . . |
```
A root-position triad across beat 1 and a half, a first-inversion triad from the 'and' of 2, and a root triad on beat 4, each released before the snare.

```pattern
style: drum-and-bass
card: Electronic/Voices/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
register: MIDI 50..79
voices[triad] : | R+3+8 ~ ~ ~ ' ~ ~ 3+5+9 ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ |
voicesVel    : | 5 . . . ' . . 4 . ' . . . . ' 5 . . . |
```
The first two triads re-voice with the octave and the ninth; the third stays root position.

```pattern
style: drum-and-bass
card: Electronic/Voices/drum-and-bass
genre: Electronic
subgenre: drum-and-bass
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 165-178
register: MIDI 50..79
voices[triad] : | R+3+5 ~ ~ ~ ' ~ ~ R+3+5 ~ ' R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ |
voicesVel    : | 5 . . . ' . . 4 . ' 6 . . . ' 5 . . . |
```
The first chord releases on the 'and' of 2, a short re-entry fills the gap, beat 3 restates root position and beat 4 answers in first inversion.

## 10. jungle

```pattern
style: jungle
card: Electronic/Voices/jungle
genre: Electronic
subgenre: jungle
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 160-175
register: MIDI 45..74
voices[mono] : | R . . R ' . . 2 . ' . . R . ' 5 . R . |
voicesVel    : | 7 . . 6 ' . . 7 . ' . . 8 . ' 6 . 7 . |
```
A shouted root chant with a second and a fifth, placed on the downbeat, the 'a' of 1, the 'and' of 2, the 'and' of 3, beat 4 and the 'and' of 4.

```pattern
style: jungle
card: Electronic/Voices/jungle
genre: Electronic
subgenre: jungle
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 160-175
register: MIDI 45..74
voices[mono] : | R . . 2 ' . . 2 . ' . . R . ' 5 . 5 . |
voicesVel    : | 7 . . 6 ' . . 7 . ' . . 8 . ' 6 . 7 . |
```
The second shout moves to the second and the last shout to the fifth, a ragga answer to the first call.

```pattern
style: jungle
card: Electronic/Voices/jungle
genre: Electronic
subgenre: jungle
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 160-175
register: MIDI 45..74
voices[mono] : | R . . R ' . . . . ' R 2 R . ' 5 . R . |
voicesVel    : | 7 . . 6 ' . . . . ' 8 7 8 . ' 7 . 8 . |
```
The first half keeps the call; the last two beats crowd five shouts together, root, second, root, fifth, root.

## 11. uk-garage

```pattern
style: uk-garage
card: Electronic/Voices/uk-garage
genre: Electronic
subgenre: uk-garage
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
register: MIDI 50..79
voices[mono] : | R . . R . . ' 5 . . R . . ' 3 . . R . . ' 5 . . R . . |
voicesVel    : | 7 . . 6 . . ' 7 . . 6 . . ' 7 . . 6 . . ' 7 . . 6 . . |
```
A chopped vocal on the first and fourth triplet of each beat, skipping across the shuffled 2-step.

```pattern
style: uk-garage
card: Electronic/Voices/uk-garage
genre: Electronic
subgenre: uk-garage
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
register: MIDI 50..79
voices[mono] : | R . . 2 . . ' 5 . . R . . ' 3 . . 5 . . ' 5 . . R . . |
voicesVel    : | 7 . . 6 . . ' 7 . . 6 . . ' 7 . . 6 . . ' 7 . . 6 . . |
```
The second chop moves up to the second and the sixth to the fifth, the usual garage answer.

```pattern
style: uk-garage
card: Electronic/Voices/uk-garage
genre: Electronic
subgenre: uk-garage
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-136
register: MIDI 50..79
voices[mono] : | R . . R . . ' 5 . . R . . ' R . 5 . 3 . ' R . 5 . R . |
voicesVel    : | 7 . . 6 . . ' 7 . . 6 . . ' 7 . 6 . 7 . ' 6 . 7 . 6 . |
```
The first half keeps the skip; the last two beats answer with six chops, root, fifth, third, root, fifth, root.

## 12. dubstep

```pattern
style: dubstep
card: Electronic/Voices/dubstep
genre: Electronic
subgenre: dubstep
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
register: MIDI 43..70
voices[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ |
voicesVel    : | 5 . . . ' . . . . ' . . . . ' 5 . . . |
```
One long root held across three beats with a fifth in the last beat, almost swallowed by the sub.

```pattern
style: dubstep
card: Electronic/Voices/dubstep
genre: Electronic
subgenre: dubstep
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
register: MIDI 43..70
voices[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ 3 ~ ' ~ ~ ~ ~ |
voicesVel    : | 5 . . . ' . . . . ' . . 4 . ' . . . . |
```
The root releases two steps early and a quiet third fills the tail, giving the line a downward turn.

```pattern
style: dubstep
card: Electronic/Voices/dubstep
genre: Electronic
subgenre: dubstep
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 138-142
register: MIDI 43..70
voices[mono] : | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' 5 ~ ~ ~ |
voicesVel    : | 5 . . . ' . . . . ' 4 . . . ' 5 . . . |
```
The root holds for half the bar, restates shorter, then the fifth closes it over the half-time backbeat.

## 13. trance

```pattern
style: trance
card: Electronic/Voices/trance
genre: Electronic
subgenre: trance
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
register: MIDI 53..82
voices[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9 ~ ~ ~ |
voicesVel    : | 6 . . . ' . . . . ' . . . . ' 6 . . . |
```
A wide triad held for three beats, then a higher ninth-coloured first inversion in the last beat, opening upward at the bar line.

```pattern
style: trance
card: Electronic/Voices/trance
genre: Electronic
subgenre: trance
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
register: MIDI 53..82
voices[triad] : | R+3+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ |
voicesVel    : | 6 . . . ' . . . . ' . . . . ' 6 . . . |
```
The long chord takes the ninth and the last chord drops it to the fifth, a slightly darker lift.

```pattern
style: trance
card: Electronic/Voices/trance
genre: Electronic
subgenre: trance
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 130-140
register: MIDI 53..82
voices[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ |
voicesVel    : | 6 . . . ' . . . . ' 6 . . . ' 6 . . . |
```
The first chord holds through beat 2, restates on beat 3 and the first inversion closes the bar.

## 14. synthwave

```pattern
style: synthwave
card: Electronic/Voices/synthwave
genre: Electronic
subgenre: synthwave
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
register: MIDI 48..79
voices[triad] : | R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ |
voicesVel    : | 6 . . . ' 6 . . . ' 6 . . . ' 6 . . . |
```
A held triad on each beat, alternating root position and first inversion, like a gated backing-vocal pad.

```pattern
style: synthwave
card: Electronic/Voices/synthwave
genre: Electronic
subgenre: synthwave
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
register: MIDI 48..79
voices[triad] : | R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ ' R+3+5 ~ ~ ~ |
voicesVel    : | 6 . . . ' 6 . . . ' 6 . . . ' 6 . . . |
```
All four chords settle on root position, which makes the bar flatter and more machine-like.

```pattern
style: synthwave
card: Electronic/Voices/synthwave
genre: Electronic
subgenre: synthwave
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-118
register: MIDI 48..79
voices[triad] : | R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ ' R+3+5 ~ 3+5+8 ~ ' R+3+5 ~ 3+5+8 ~ |
voicesVel    : | 6 . . . ' 6 . . . ' 6 . 6 . ' 6 . 6 . |
```
The first two beats alternate as before; the last two beats split into four half-beat chords.

## 15. idm

```pattern
style: idm
card: Electronic/Voices/idm
genre: Electronic
subgenre: idm
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 48..81
voices[mono] : | . R . . ' . . 5 . ' . . . 2 ' . . R . |
voicesVel    : | . 5 . . ' . . 6 . ' . . . 5 ' . . 6 . |
```
Four isolated syllables on the 'e' of 1, the 'and' of 2, the 'a' of 3 and the 'and' of 4, each cut before it can settle.

```pattern
style: idm
card: Electronic/Voices/idm
genre: Electronic
subgenre: idm
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 48..81
voices[mono] : | . R . . ' . . 4 . ' . . . R ' . . R . |
voicesVel    : | . 5 . . ' . . 6 . ' . . . 5 ' . . 6 . |
```
The second syllable drops to the fourth and the third to the root, making the phrase lopsided.

```pattern
style: idm
card: Electronic/Voices/idm
genre: Electronic
subgenre: idm
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 48..81
voices[mono] : | . R . . ' . . 5 . ' 5 . 2 . ' . R . 5 |
voicesVel    : | . 5 . . ' . . 6 . ' 5 . 6 . ' . 5 . 7 |
```
The first half keeps two fragments; the last two beats scatter four more, including a final fifth on the last 16th.

## 16. trip-hop

```pattern
style: trip-hop
card: Electronic/Voices/trip-hop
genre: Electronic
subgenre: trip-hop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-95
register: MIDI 45..72
voices[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' . 3+5+8 ~ ~ ' ~ ~ ~ ~ |
voicesVel    : | 5 . . . ' . . . . ' . 4 . . ' . . . . |
```
A dark triad held through the first half, then a late first-inversion triad from the 'e' of 3, both behind the beat.

```pattern
style: trip-hop
card: Electronic/Voices/trip-hop
genre: Electronic
subgenre: trip-hop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-95
register: MIDI 45..72
voices[triad] : | R+3+8 ~ ~ ~ ' ~ ~ ~ ~ ' . 3+5+9 ~ ~ ' ~ ~ ~ ~ |
voicesVel    : | 5 . . . ' . . . . ' . 4 . . ' . . . . |
```
The two chords re-voice with the octave and the ninth, the same lazy entries.

```pattern
style: trip-hop
card: Electronic/Voices/trip-hop
genre: Electronic
subgenre: trip-hop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 70-95
register: MIDI 45..72
voices[triad] : | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ' 3+5+8 ~ ~ ~ |
voicesVel    : | 5 . . . ' . . . . ' 5 . . . ' 4 . . . |
```
The first chord holds through beat 2, then root position and first inversion answer in the last two beats.

## 17. downtempo

```pattern
style: downtempo
card: Electronic/Voices/downtempo
genre: Electronic
subgenre: downtempo
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-110
register: MIDI 45..74
voices[triad] : | R+3+5 ~ ~ ~ ' ~ ~ 3+5+9 ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ |
voicesVel    : | 5 . . . ' . . 4 . ' . . . . ' 5 . . . |
```
A warm triad on beat 1, a ninth-coloured inversion on the 'and' of 2 and a root-position return on beat 4.

```pattern
style: downtempo
card: Electronic/Voices/downtempo
genre: Electronic
subgenre: downtempo
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-110
register: MIDI 45..74
voices[triad] : | R+3+5 ~ ~ ~ ' ~ ~ 3+5+8 ~ ' ~ ~ ~ ~ ' 3+5+9 ~ ~ ~ |
voicesVel    : | 5 . . . ' . . 4 . ' . . . . ' 5 . . . |
```
The middle chord drops the ninth to the octave and the last chord takes the ninth instead, a soft re-colouring.

```pattern
style: downtempo
card: Electronic/Voices/downtempo
genre: Electronic
subgenre: downtempo
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 80-110
register: MIDI 45..74
voices[triad] : | R+3+5 ~ ~ ~ ' ~ ~ 3+5+9 ~ ' R+3+5 ~ ~ ~ ' 3+5+9 ~ ~ ~ |
voicesVel    : | 5 . . . ' . . 4 . ' 5 . . . ' 4 . . . |
```
The first chord holds into beat 2, the middle chord shortens, and root position plus a ninth answer in the last two beats.

## 18. psychill

```pattern
style: psychill
card: Electronic/Voices/psychill
genre: Electronic
subgenre: psychill
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
register: MIDI 43..72
voices[cluster] : | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9+8 ~ ~ ~ |
voicesVel    : | 4 . . . ' . . . . ' . . . . ' 4 . . . |
```
A four-note cluster held for three beats and a higher cluster in the last beat, floating above the delay.

```pattern
style: psychill
card: Electronic/Voices/psychill
genre: Electronic
subgenre: psychill
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
register: MIDI 43..72
voices[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9+8 ~ ~ ~ |
voicesVel    : | 4 . . . ' . . . . ' . . . . ' 4 . . . |
```
The first cluster lowers its top note from the ninth to the octave; the second cluster is unchanged.

```pattern
style: psychill
card: Electronic/Voices/psychill
genre: Electronic
subgenre: psychill
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-110
register: MIDI 43..72
voices[cluster] : | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' 3+5+9+8 ~ ~ ~ |
voicesVel    : | 4 . . . ' . . . . ' 3 . . . ' 4 . . . |
```
The first cluster releases on beat 3, restates softly, then the higher cluster closes the bar.

## 19. ambient

```pattern
style: ambient
card: Electronic/Voices/ambient
genre: Electronic
subgenre: ambient
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
register: MIDI 36..67
voices[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel    : | 3 . . . ' . . . . ' . . . . ' . . . . |
```
A single root-fifth drone held for the whole bar at a very low level.

```pattern
style: ambient
card: Electronic/Voices/ambient
genre: Electronic
subgenre: ambient
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
register: MIDI 36..67
voices[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel    : | 3 . . . ' . . . . ' 2 . . . ' . . . . |
```
The drone re-attacks at the midpoint and fades instead of holding straight through.

```pattern
style: ambient
card: Electronic/Voices/ambient
genre: Electronic
subgenre: ambient
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-90
register: MIDI 36..67
voices[open5] : | R+5 ~ ~ ~ ' ~ ~ ~ ~ ' R+5 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel    : | 3 . . . ' . . . . ' 2 . . . ' . . . . |
```
The drone holds for half the bar and re-enters softly at the midpoint, with no other movement.

