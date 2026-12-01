# Disco-Dance / Strings: Pattern Figures

Structure-only string-section figures for all seven Disco-Dance styles. Degrees are chord-relative, the bracket gives the written section voicing, and every lane has a velocity lane. Pads and held chords use ~ for every held step. Disco and Philadelphia write for a live section; hi-NRG, Italo and Eurodance write for a string machine; nu-disco is a small live section; French touch is a sampled string swell.

```pattern
style: disco
card: Disco-Dance/Strings/disco
genre: Disco-Dance
subgenre: disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 55..84
strings[triad]: | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel    : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
Two sustained three-note chords per bar, root, fifth and octave on beats 1 and 3, held for half a bar each, sweetening the vocal without moving.

```pattern
style: disco
card: Disco-Dance/Strings/disco
genre: Disco-Dance
subgenre: disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 55..84
strings[triad]: | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ 3+5+9 ~ ' ~ ~ ~ ~ |
stringsVel    : | 6 . . . ' . . . . ' . . 6 . ' . . . . |
```
Varies the pad in two steps: the second chord arrives on the 'and' of 3 instead of beat 3 and opens to the ninth, so the phrase leans toward the next bar.

```pattern
style: disco
card: Disco-Dance/Strings/disco
genre: Disco-Dance
subgenre: disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 55..84
strings[triad]: | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+3 ~ ~ ~ ' 3+8+5 ~ ~ ~ |
stringsVel    : | 6 . . . ' . . . . ' 6 . . . ' 7 . . . |
```
Holds the pad through beat 2, then walks the top voice down through two inversions in beats 3 and 4, the second one louder, turning into the chorus.

```pattern
style: disco
card: Disco-Dance/Strings/disco
genre: Disco-Dance
subgenre: disco
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Dm9 | Am7 | Dm9 | Fmaj7 | G7 | Am7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
strings[triad]: | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' b7+9+5 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' b7+9+5 ~ ~ ~ ' ~ ~ 9+5+8 ~ | R+5+8 ~ ~ ~ ' ~ ~ b7+9+5 ~ ' 5+8+3 ~ ~ ~ ' b7+9+5 3+8+5 ~ ~ |
stringsVel    : | 6 . . . ' . . . . ' . . . . ' . . . . | 6 . . . ' . . . . ' . . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . . . | 6 . . . ' . . . . ' . . . . ' 5 . . . | 6 . . . ' . . . . ' . . . . ' . . . . | 6 . . . ' . . . . ' . . . . ' . . . . | 6 . . . ' . . . . ' 6 . . . ' . . 5 . | 6 . . . ' . . 7 . ' 6 . . . ' 6 6 . . |
```
Bars 1, 2, 5 and 6 hold the root, fifth and octave pad; bar 3 moves the beat-3 chord to the flat seventh and ninth over Am7; bar 4 re-attacks the pad on beat 4 with the ninth; bar 7 moves the beat-3 chord to the flat seventh and adds a ninth shape on the 'and' of 4; bar 8 answers with a flat seventh and ninth chord on the 'and' of 2, a first inversion on beat 3 and another flat seventh and ninth with a first inversion across beat 4, all over E7.

```pattern
style: disco
card: Disco-Dance/Strings/disco
genre: Disco-Dance
subgenre: disco
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Fmaj7 | Cmaj7 | G7 | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 60..88
strings[triad]: | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ R+5+9 ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ R+5+9 ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ 7+5+8 ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ R+5+9 ~ ' R+3+b7 ~ 3+5+b7 ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ R+5+9 ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ R+5+9 ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ b7+9+5 ~ ' ~ ~ 9+5+8 ~ | R+5+8 ~ ~ ~ ' ~ ~ b7+9+5 ~ ' 5+8+3 ~ ~ ~ ' b7+9+5 3+8+5 3+5+b7 ~ |
stringsVel    : | 7 . . . ' . . . . ' . . 6 . ' . . . . | 7 . . . ' . . . . ' . . 6 . ' . . . . | 7 . . . ' . . . . ' . . 6 . ' . . . . | 7 . . . ' . . . . ' . . 6 . ' 6 . 6 . | 7 . . . ' . . . . ' . . 6 . ' . . . . | 7 . . . ' . . . . ' . . 6 . ' . . . . | 7 . . . ' . . . . ' . . 6 . ' . . 5 . | 7 . . . ' . . 7 . ' 6 . . . ' 6 6 6 . |
```
Chorus8 lifts over verse8 with a higher register, a second chord on the 'and' of 3 and brighter velocities; bar 3 moves that chord to the major seventh over Cmaj7; bar 4 fills the last group with a flat seventh chord on beat 4 and a third and flat seventh on the 'and' of 4 over G7; bar 7 moves the 'and' of 3 to the flat seventh over Dm7 and adds a ninth on the 'and' of 4; bar 8 answers with a flat seventh and ninth chord on the 'and' of 2, a first inversion on beat 3 and another flat seventh and ninth with a first inversion across beat 4, all over E7.

```pattern
style: philly-disco
card: Disco-Dance/Strings/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 50..86
strings[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel      : | 6 . . . ' . . . . ' . . . . ' . . . . |
```
One four-part written chord held for the whole bar, with the third and seventh inner and the ninth on top; the section swells rather than re-articulates.

```pattern
style: philly-disco
card: Disco-Dance/Strings/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 50..86
strings[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ R+3+5+7 ~ ' ~ ~ ~ ~ |
stringsVel      : | 6 . . . ' . . . . ' 5 . 5 . ' . . . . |
```
Varies the chord in two steps: the section re-attacks on beat 3 and moves the top voice from the ninth to the major seventh on the 'and' of 3, then holds to the bar line.

```pattern
style: philly-disco
card: Disco-Dance/Strings/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 50..86
strings[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9+R ~ ~ ~ ' 5+9+R+3 ~ ~ ~ |
stringsVel      : | 6 . . . ' . . . . ' 6 . . . ' 7 . . . |
```
Holds the chord through beat 2, then rises through two inversions in beats 3 and 4, the second one louder, into the chorus.

```pattern
style: hi-nrg
card: Disco-Dance/Strings/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 55..86
strings[cluster]: | R+5+8+9 ~ R+5+8+9 ~ ' R+5+8+9 ~ R+5+8+9 ~ ' R+5+8+9 ~ R+5+8+9 ~ ' R+5+8+9 ~ R+5+8+9 ~ |
stringsVel      : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 6 . |
```
A pulsing string-machine pad: the same four-note chord attacked on every eighth and held for a 16th, with the beat strokes louder than the offbeats, so the machine breathes with the four-on-the-floor.

```pattern
style: hi-nrg
card: Disco-Dance/Strings/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 55..86
strings[cluster]: | R+5+8+9 ~ R+5+8+9 ~ ' R+5+8+9 ~ R+5+8+9 ~ ' R+5+b7+9 ~ R+5+8+9 ~ ' R+5+8+9 ~ R+5+9+8 ~ |
stringsVel      : | 7 . 6 . ' 7 . 6 . ' 6 . 6 . ' 7 . 8 . |
```
Varies the pulse in two steps: the beat-3 chord opens to the flat seventh and drops a step, and the last offbeat re-voices with the ninth on top.

```pattern
style: hi-nrg
card: Disco-Dance/Strings/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 55..86
strings[cluster]: | R+5+8+9 ~ R+5+8+9 ~ ' R+5+8+9 ~ R+5+8+9 ~ ' R+5+8+9 ~ R+5+8+9 ~ ' R+5+8+9 ~ R+5+9+8 ~ |
stringsVel      : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 8 . 8 . |
```
Keeps the eighth-note pulse through beat 2, then re-attacks on the 'and' of 4 with the ninth on top and accents the final chord into the chorus.

```pattern
style: italo-disco
card: Disco-Dance/Strings/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 52..88
strings[cluster]: | R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel      : | 6 . . . ' . . . . ' . . . . ' . . . . |
```
One wide string-machine chord held for the whole bar, root, fifth, octave and ninth, with a slow attack and a long release; the pad is the backing, the arpeggio is the hook.

```pattern
style: italo-disco
card: Disco-Dance/Strings/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 52..88
strings[cluster]: | R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8+9 ~ ~ ~ ' ~ ~ R+5+8+9 ~ |
stringsVel      : | 6 . . . ' . . . . ' 5 . . . ' . . 5 . |
```
Varies the pad in two steps: the chord re-attacks on beat 3 and again on the 'and' of 4, so the swell pulses twice at the end of the bar.

```pattern
style: italo-disco
card: Disco-Dance/Strings/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 52..88
strings[cluster]: | R+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8+9 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel      : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
Holds the wide chord through beat 2, then re-voices it with the third on top on beat 3 and lets the new colour ring into the chorus.

```pattern
style: eurodance
card: Disco-Dance/Strings/eurodance
genre: Disco-Dance
subgenre: eurodance
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 52..86
strings[triad]: | . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . ' . . R+5+8 . |
stringsVel    : | . . 8 . ' . . 8 . ' . . 8 . ' . . 9 . |
```
Short synth-string chords on every offbeat 8th, doubling the piano stabs and the brass; the pads are as short as the piano, so the pump stays clean.

```pattern
style: eurodance
card: Disco-Dance/Strings/eurodance
genre: Disco-Dance
subgenre: eurodance
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 52..86
strings[triad]: | . . R+5+8 . ' . . R+5+8 R+5+8 ' . . R+5+8 . ' . . R+5+8 R+5+8 |
stringsVel    : | . . 8 . ' . . 8 7 ' . . 8 . ' . . 9 7 |
```
Varies the offbeat chords in two steps: a softer double on the 'a' of 2 and another on the 'a' of 4, adding weight before the chorus.

```pattern
style: eurodance
card: Disco-Dance/Strings/eurodance
genre: Disco-Dance
subgenre: eurodance
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 52..86
strings[triad]: | . . R+5+8 . ' . . R+5+8 . ' R+5+8 . R+5+8 . ' R+5+8 . R+5+8 . |
stringsVel    : | . . 8 . ' . . 8 . ' 8 . 8 . ' 8 . 9 . |
```
Holds the offbeat chords through beat 2, then moves to eighth-note pushes in beats 3 and 4 and accents the last one into the chorus.

```pattern
style: nu-disco
card: Disco-Dance/Strings/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 50..82
strings[triad]: | . . . R+5+9 ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel    : | . . . 6 ' . . . . ' . . . . ' . . . . |
```
A small live section enters on the 'a' of 1 with root, fifth and ninth and holds to the bar line, filling the midrange above the Rhodes and leaving the downbeat to the bass.

```pattern
style: nu-disco
card: Disco-Dance/Strings/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 50..82
strings[triad]: | . . . . ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel    : | . . . . ' 6 . . . ' . . . . ' . . . . |
```
Varies the entry in two steps: the section waits for beat 2 instead of the 'and' of 1, so the downbeat is left to the bass and the vocal.

```pattern
style: nu-disco
card: Disco-Dance/Strings/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 50..82
strings[triad]: | . . . R+5+9 ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' R+3+5 ~ ~ ~ |
stringsVel    : | . . . 6 ' . . . . ' 6 . . . ' 5 . . . |
```
Holds the entry chord through beat 2, then re-attacks on beat 3 and closes with a plainer triad on beat 4, thinning into the next section.

```pattern
style: french-touch
card: Disco-Dance/Strings/french-touch
genre: Disco-Dance
subgenre: french-touch
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..82
strings[cluster]: | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel      : | 6 . . . ' . . . . ' . . . . ' . . . . |
```
A sampled string swell on beat 1, held for the whole bar with a long release so the filter tail is part of the loop; the downbeat attack is the only articulation.

```pattern
style: french-touch
card: Disco-Dance/Strings/french-touch
genre: Disco-Dance
subgenre: french-touch
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..82
strings[cluster]: | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ R+3+5+9 ~ ' ~ ~ ~ ~ |
stringsVel      : | 6 . . . ' . . . . ' . . 6 . ' . . . . |
```
Varies the swell in one step: a second chord arrives on the 'and' of 3 with the ninth on top, so the filter opens on a new harmony at the end of the bar.

```pattern
style: french-touch
card: Disco-Dance/Strings/french-touch
genre: Disco-Dance
subgenre: french-touch
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..82
strings[cluster]: | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
stringsVel      : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
Holds the first swell through beats 1 and 2, then moves the second chord to beat 3 and lets it ring across beat 4 into the filter opening.
