# Ballad-Songwriter / Lead: Pattern Figures

Structure-only single-line figures for all six Ballad-Songwriter styles. Every block has one `lead` lane, one `leadVel` lane and `degrees: key`, so each token is measured from the key tonic (C in the test charts). Attacks are single degrees, held notes use `~`, and the rests are as written. The 4/4 styles use 16 steps with 4+4+4+4 grouping, ballad-6-8 uses 12 steps as 6+6 and waltz-3-4 uses 12 steps as 4+4+4.

## 1. piano-ballad

```pattern
style: piano-ballad
card: Ballad-Songwriter/Lead/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
register: MIDI 55..88
degrees: key
lead    : | . . . . ' . . . . ' 3 ~ ~ ~ ' 5 ~ ~ ~ |
leadVel : | . . . . ' . . . . ' 3 . . . ' 3 . . . |
```
A solo violin answer: the third of the key on beat 3 held for a beat, then the fifth held to the bar line. Beats 1 and 2 are silent so the voice owns the start of the phrase.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Lead/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
register: MIDI 55..88
degrees: key
lead    : | . . . . ' . . . . ' 3 ~ ~ ~ ' 6 ~ ~ ~ |
leadVel : | . . . . ' . . . . ' 3 . . . ' 3 . . . |
```
Varies verseCell1 in 1 step: the beat-4 note rises from the fifth to the sixth, a softer turn over the chord.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Lead/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
register: MIDI 55..88
degrees: key
lead    : | . . . . ' . . . . ' 3 ~ 4 ~ ' 2 ~ R ~ |
leadVel : | . . . . ' . . . . ' 3 . 3 . ' 3 . 3 . |
```
Beat 3 holds the third, the 'and' of 3 steps to the fourth, beat 4 falls to the second and the 'and' of 4 lands on the tonic, a four-note descent into the next section.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Lead/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..88
degrees: key
lead    : | . . . . ' . . . . ' 3 ~ ~ ~ ' 5 ~ ~ ~ | . . . . ' . . . . ' 3 ~ ~ ~ ' 5 ~ ~ ~ | . . . . ' . . . . ' 3 ~ ~ ~ ' 6 ~ ~ ~ | . . . . ' . . . . ' 3 ~ ~ ~ ' 5 ~ 3 2 | . . . . ' . . . . ' 3 ~ ~ ~ ' 5 ~ ~ ~ | . . . . ' . . . . ' 3 ~ ~ ~ ' 5 ~ ~ ~ | . . . . ' . . . . ' 4 ~ ~ ~ ' 5 ~ ~ ~ | . . . . ' . . . . ' 3 ~ 5 ~ ' 6 ~ 5 ~ |
leadVel : | . . . . ' . . . . ' 3 . . . ' 3 . . . | . . . . ' . . . . ' 3 . . . ' 3 . . . | . . . . ' . . . . ' 3 . . . ' 3 . . . | . . . . ' . . . . ' 3 . . . ' 3 . 3 3 | . . . . ' . . . . ' 3 . . . ' 3 . . . | . . . . ' . . . . ' 3 . . . ' 3 . . . | . . . . ' . . . . ' 3 . . . ' 3 . . . | . . . . ' . . . . ' 3 . 3 . ' 3 . 3 . |
```
Bars 1, 2, 5 and 6 are the anchor. Bar 3 rises to the sixth on beat 4 (1 step). Bar 4 turns down through the fifth, third and second inside its last beat (2 steps). Bar 7 moves the beat-3 note to the fourth over the minor-7 chord (1 step). Bar 8 climbs third, fifth, sixth and back to the fifth across beats 3 and 4 (3 steps), a bigger fill than bar 4.

```pattern
style: piano-ballad
card: Ballad-Songwriter/Lead/piano-ballad
genre: Ballad-Songwriter
subgenre: piano-ballad
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 60-76
progression: | C | G | Am | F | C | G | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..88
degrees: key
lead    : | 5 ~ ~ ~ ' ~ ~ 6 ~ ' 5 ~ ~ ~ ' 3 ~ ~ ~ | 5 ~ ~ ~ ' ~ ~ 6 ~ ' 5 ~ ~ ~ ' 3 ~ ~ ~ | 5 ~ ~ ~ ' ~ ~ 3 ~ ' 5 ~ ~ ~ ' 3 ~ ~ ~ | 5 ~ ~ ~ ' ~ ~ 6 ~ ' 5 ~ ~ ~ ' 3 ~ 2 ~ | 5 ~ ~ ~ ' ~ ~ 6 ~ ' 5 ~ ~ ~ ' 3 ~ ~ ~ | 5 ~ ~ ~ ' ~ ~ 6 ~ ' 5 ~ ~ ~ ' 3 ~ ~ ~ | 5 ~ ~ ~ ' ~ ~ 6 ~ ' 4 ~ ~ ~ ' 3 ~ ~ ~ | 5 ~ ~ ~ ' ~ ~ 6 ~ ' 6 ~ 5 ~ ' 3 ~ 2 ~ |
leadVel : | 5 . . . ' . . 4 . ' 4 . . . ' 4 . . . | 5 . . . ' . . 4 . ' 4 . . . ' 4 . . . | 5 . . . ' . . 4 . ' 4 . . . ' 4 . . . | 5 . . . ' . . 4 . ' 4 . . . ' 4 . 4 . | 5 . . . ' . . 4 . ' 4 . . . ' 4 . . . | 5 . . . ' . . 4 . ' 4 . . . ' 4 . . . | 5 . . . ' . . 4 . ' 4 . . . ' 4 . . . | 5 . . . ' . . 4 . ' 5 . 5 . ' 5 . 5 . |
```
The chorus starts the line on beat 1 and holds the fifth across the bar, so the violin sings with the voice instead of only answering it. Bars 1, 2, 5 and 6 anchor. Bar 3 turns the 'and' of 2 pickup to the third (1 step). Bar 4 adds the second on the 'and' of 4 (1 step). Bar 7 moves the beat-3 note to the fourth over the minor-7 chord (1 step). Bar 8 walks sixth, fifth, third and second through the last two beats (3 steps) with the velocity rising under each note, the longest line of the section.

## 2. acoustic-ballad

```pattern
style: acoustic-ballad
card: Ballad-Songwriter/Lead/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
register: MIDI 60..84
degrees: key
lead    : | 5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 6 ~ ~ ~ |
leadVel : | 4 . . . ' . . . . ' . . . . ' 4 . . . |
```
A cross-harp answer: the fifth of the key on beat 1 held for three beats, then the sixth on beat 4. The note is bent into, the breath is audible, and the line stops where the voice starts.

```pattern
style: acoustic-ballad
card: Ballad-Songwriter/Lead/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
register: MIDI 60..84
degrees: key
lead    : | 5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 3 ~ ~ ~ |
leadVel : | 4 . . . ' . . . . ' . . . . ' 4 . . . |
```
Varies verseCell1 in 1 step: the beat-4 note falls from the sixth to the third, closing the phrase back on the chord.

```pattern
style: acoustic-ballad
card: Ballad-Songwriter/Lead/acoustic-ballad
genre: Ballad-Songwriter
subgenre: acoustic-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-84
register: MIDI 60..84
degrees: key
lead    : | 5 ~ ~ ~ ' ~ ~ ~ ~ ' 6 ~ ~ ~ ' 5 ~ 3 ~ |
leadVel : | 4 . . . ' . . . . ' 4 . . . ' 4 . 4 . |
```
The fifth holds through beat 2; beat 3 takes the sixth and beat 4 falls fifth, third, a breathy turnaround that holds the third into the next bar.

## 3. ballad-6-8

```pattern
style: ballad-6-8
card: Ballad-Songwriter/Lead/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
register: MIDI 52..79
degrees: key
lead    : | 3 ~ ~ ~ ~ ~ ' 5 ~ ~ ~ ~ ~ |
leadVel : | 4 . . . . . ' 4 . . . . . |
```
A clean electric guitar in 6/8: the third of the key on the first dotted-quarter pulse, the fifth on the second, each held for its group. The long notes are bent up to pitch and left to ring.

```pattern
style: ballad-6-8
card: Ballad-Songwriter/Lead/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
register: MIDI 52..79
degrees: key
lead    : | 3 ~ ~ ~ ~ ~ ' 6 ~ ~ ~ ~ ~ |
leadVel : | 4 . . . . . ' 4 . . . . . |
```
Varies verseCell1 in 1 step: the second group rises from the fifth to the sixth, so the answer leans upward.

```pattern
style: ballad-6-8
card: Ballad-Songwriter/Lead/ballad-6-8
genre: Ballad-Songwriter
subgenre: ballad-6-8
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 60-80
register: MIDI 52..79
degrees: key
lead    : | 3 ~ ~ ~ ~ ~ ' 6 ~ 5 ~ ~ ~ |
leadVel : | 4 . . . . . ' 4 . 4 . . . |
```
The first group holds the third; the second group touches the sixth and settles on the fifth, a two-note turn with a slight vibrato on the release.

## 4. waltz-3-4

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Lead/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: verseCell1
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
register: MIDI 40..72
degrees: key
lead    : | 3 ~ ~ ~ ' ~ ~ ~ ~ ' 5 ~ ~ ~ |
leadVel : | 4 . . . ' . . . . ' 3 . . . |
```
A cello line in the waltz: the third of the key on beat 1 held through beat 2, the fifth on beat 3 held to the bar line. Two bow strokes per bar, no vibrato on the first note.

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Lead/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: verseCell2
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
register: MIDI 40..72
degrees: key
lead    : | 3 ~ ~ ~ ' ~ ~ ~ ~ ' 6 ~ ~ ~ |
leadVel : | 4 . . . ' . . . . ' 3 . . . |
```
Varies verseCell1 in 1 step: the beat-3 note rises to the sixth, a passing tone that leans into the next bar.

```pattern
style: waltz-3-4
card: Ballad-Songwriter/Lead/waltz-3-4
genre: Ballad-Songwriter
subgenre: waltz-3-4
part: turnaround
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 72-90
register: MIDI 40..72
degrees: key
lead    : | 3 ~ ~ ~ ' 3 ~ ~ ~ ' 6 ~ 5 ~ |
leadVel : | 4 . . . ' 4 . . . ' 4 . 4 . |
```
Beat 1 holds the third and re-bows on beat 2; beat 3 steps to the sixth and the 'and' of 3 falls to the fifth, so the cello walks the waltz into the next section.

## 5. folk-singer-songwriter

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Lead/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
register: MIDI 55..84
degrees: key
lead    : | . . . . ' . . . . ' 5 ~ ~ ~ ' ~ ~ ~ ~ |
leadVel : | . . . . ' . . . . ' 4 . . . ' . . . . |
```
A fiddle answer after the sung line: the fifth of the key on beat 3 held to the bar line, beats 1 and 2 silent. The bow lands softly and the note grows rather than accents.

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Lead/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
register: MIDI 55..84
degrees: key
lead    : | . . . . ' . . . . ' 5 ~ ~ ~ ' ~ ~ 6 ~ |
leadVel : | . . . . ' . . . . ' 4 . . . ' . . 4 . |
```
Varies verseCell1 in 1 step: the answer ends with the sixth on the 'and' of 4 instead of holding the fifth, a small lift into the next line.

```pattern
style: folk-singer-songwriter
card: Ballad-Songwriter/Lead/folk-singer-songwriter
genre: Ballad-Songwriter
subgenre: folk-singer-songwriter
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 72-90
register: MIDI 55..84
degrees: key
lead    : | . . . . ' . . . . ' 6 ~ 5 ~ ' 3 ~ 2 ~ |
leadVel : | . . . . ' . . . . ' 4 . 4 . ' 4 . 4 . |
```
Beats 1 and 2 stay silent; the last two beats walk sixth, fifth, third, second, a modal descent that lands on the pickup note for the chorus.

## 6. chamber-pop

```pattern
style: chamber-pop
card: Ballad-Songwriter/Lead/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
register: MIDI 54..82
degrees: key
lead    : | R ~ 3 ~ ' ~ ~ 2 ~ ' 3 ~ ~ ~ ' 5 ~ R ~ |
leadVel : | 4 . 4 . ' . . 4 . ' 5 . . . ' 4 . 4 . |
```
A written flugelhorn motif: the tonic on beat 1, the third on the 'and' of 1 held into beat 2, the second on the 'and' of 2, the third on beat 3, the fifth on beat 4 and the tonic on the 'and' of 4. It is a fixed melody, not an improvisation.

```pattern
style: chamber-pop
card: Ballad-Songwriter/Lead/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
register: MIDI 54..82
degrees: key
lead    : | R ~ 3 ~ ' ~ ~ 2 ~ ' 3 ~ ~ ~ ' 6 ~ R ~ |
leadVel : | 4 . 4 . ' . . 4 . ' 5 . . . ' 4 . 4 . |
```
Varies verseCell1 in 1 step: the beat-4 note rises from the fifth to the sixth, softening the return to the tonic.

```pattern
style: chamber-pop
card: Ballad-Songwriter/Lead/chamber-pop
genre: Ballad-Songwriter
subgenre: chamber-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 65-88
register: MIDI 54..82
degrees: key
lead    : | R ~ 3 ~ ' ~ ~ 2 ~ ' 6 ~ 5 ~ ' 3 ~ R ~ |
leadVel : | 4 . 4 . ' . . 4 . ' 5 . 4 . ' 4 . 4 . |
```
The first half keeps the written motif; beat 3 rises to the sixth, the 'and' of 3 falls to the fifth and beat 4 resolves third to tonic, a written cadence.
