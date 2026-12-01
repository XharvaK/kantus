# Disco-Dance / Voices: Pattern Figures

Structure-only backing-vocal figures for all seven Disco-Dance styles. Degrees are chord-relative, the bracket gives the written voicing, and every lane has a velocity lane. Sustains use ~ for every held step. Syllables are not notated: the captions and cards name the vowel and the entry, because the same pitch is sung on "ooh", "aah" or a word.

```pattern
style: disco
card: Disco-Dance/Voices/disco
genre: Disco-Dance
subgenre: disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..79
voices[triad]: | . . . . ' . . . . ' . . R+3+5 ~ ' ~ ~ ~ ~ |
voicesVel    : | . . . . ' . . . . ' . . 6 . ' . . . . |
```
A three-part "aah" answer on the 'and' of 3, held to the bar line, sung in a close voicing under the lead; the first two beats are left to the lead vocal.

```pattern
style: disco
card: Disco-Dance/Voices/disco
genre: Disco-Dance
subgenre: disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..79
voices[triad]: | . . . . ' . . . . ' . . . . ' R+3+8 ~ ~ ~ |
voicesVel    : | . . . . ' . . . . ' . . . . ' 6 . . . |
```
Varies the answer in two steps: the entry moves from the 'and' of 3 to beat 4 and opens to the octave, so the phrase lands later and higher.

```pattern
style: disco
card: Disco-Dance/Voices/disco
genre: Disco-Dance
subgenre: disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 48..79
voices[triad]: | . . . . ' . . . . ' R+3+5 ~ ~ ~ ' . R+3+8 ~ ~ |
voicesVel    : | . . . . ' . . . . ' 6 . . . ' . 7 . . |
```
Rests through beats 1 and 2, then sings a chord on beat 3 and a higher chord on the 'e' of 4, the second one louder, to hand the phrase to the chorus.

```pattern
style: disco
card: Disco-Dance/Voices/disco
genre: Disco-Dance
subgenre: disco
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Dm9 | Am7 | Dm9 | Fmaj7 | G7 | Am7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..79
voices[triad]: | . . . . ' . . . . ' . . R+3+5 ~ ' ~ ~ ~ ~ | . . . . ' . . . . ' . . R+3+5 ~ ' ~ ~ ~ ~ | . . . . ' . . . . ' . . R+3+b7 ~ ' ~ ~ ~ ~ | . . . . ' . . . . ' . . R+3+5 ~ ' R+3+9 ~ ~ ~ | . . . . ' . . . . ' . . R+3+5 ~ ' ~ ~ ~ ~ | . . . . ' . . . . ' . . R+3+5 ~ ' ~ ~ ~ ~ | . . . . ' . . . . ' . . R+3+b7 ~ ' ~ ~ R+3+8 ~ | . . . . ' . . R+3+5 ~ ' R+3+b7 ~ ~ ~ ' R+3+9 ~ R+3+b7 ~ |
voicesVel    : | . . . . ' . . . . ' . . 6 . ' . . . . | . . . . ' . . . . ' . . 6 . ' . . . . | . . . . ' . . . . ' . . 6 . ' . . . . | . . . . ' . . . . ' . . 6 . ' 5 . . . | . . . . ' . . . . ' . . 6 . ' . . . . | . . . . ' . . . . ' . . 6 . ' . . . . | . . . . ' . . . . ' . . 6 . ' . . 5 . | . . . . ' . . 7 . ' 6 . . . ' 6 . 7 . |
```
Bars 1, 2, 5 and 6 hold the three-part "aah" answer; bar 3 opens the answer to the flat seventh over Am7; bar 4 sings the chord on the 'and' of 3 and adds a ninth chord on beat 4; bar 7 moves the answer to the flat seventh and adds an octave on the 'and' of 4; bar 8 enters on the 'and' of 2 and answers across beats 3 and 4 over E7.

```pattern
style: disco
card: Disco-Dance/Voices/disco
genre: Disco-Dance
subgenre: disco
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Fmaj7 | Cmaj7 | G7 | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..82
voices[triad]: | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' . . R+3+9 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' . . R+3+9 ~ | R+3+7 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' . . R+3+9 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' R+3+b7 . R+3+9 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' . . R+3+9 ~ | R+3+5 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' . . R+3+9 ~ | R+3+b7 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' . . R+3+b7 ~ | R+3+b7 ~ ~ ~ ' ~ ~ R+3+9 ~ ' R+3+b7 ~ ~ ~ ' R+3+9 R+3+b7 ~ ~ |
voicesVel    : | 7 . . . ' . . . . ' . . . . ' . . 7 . | 7 . . . ' . . . . ' . . . . ' . . 7 . | 7 . . . ' . . . . ' . . . . ' . . 7 . | 7 . . . ' . . . . ' . . . . ' 7 . 7 . | 7 . . . ' . . . . ' . . . . ' . . 7 . | 7 . . . ' . . . . ' . . . . ' . . 7 . | 7 . . . ' . . . . ' . . . . ' . . 7 . | 7 . . . ' . . 7 . ' 7 . . . ' 8 8 . . |
```
Chorus8 lifts over verse8 with a written "ooh" pad on beat 1 and a higher "aah" answer on the 'and' of 4; bar 3 moves the pad to the major seventh over Cmaj7; bar 4 fills the last group with the flat seventh and the ninth over G7; bar 7 moves the pad to the flat seventh over Dm7; bar 8 adds an entry on the 'and' of 2 and answers across beats 3 and 4 over E7.

```pattern
style: philly-disco
card: Disco-Dance/Voices/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 48..79
voices[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel      : | 6 . . . ' . . . . ' . . . . ' . . . . |
```
A four-part gospel-inflected "ooh" chord on beat 1, held for the whole bar with a soft entry and no re-articulation, sitting under the lead like a choir.

```pattern
style: philly-disco
card: Disco-Dance/Voices/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 48..79
voices[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel      : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies the choir chord in one step: the group re-attacks on beat 3 with the same voicing and a softer breath, so the phrase breathes in two halves.

```pattern
style: philly-disco
card: Disco-Dance/Voices/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 48..79
voices[cluster]: | R+3+5+9 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9+R ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel      : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
Holds the chord through beat 2, then re-voices it with the third on top on beat 3 and lets it ring into the chorus, the top voice stepping up.

```pattern
style: hi-nrg
card: Disco-Dance/Voices/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 50..80
voices[triad]: | R+3+5 . . . ' . . R+3+5 . ' R+3+5 . . . ' . . R+3+5 . |
voicesVel    : | 8 . . . ' . . 8 . ' 8 . . . ' . . 8 . |
```
A female trio on short "ah" stabs on beat 1, the 'and' of 2, beat 3 and the 'and' of 4, doubling the piano and brass rhythm with a hard, bright attack.

```pattern
style: hi-nrg
card: Disco-Dance/Voices/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 50..80
voices[triad]: | R+3+5 R+3+5 . . ' . . R+3+5 . ' R+3+5 . . . ' . . R+3+5 R+3+5 |
voicesVel    : | 8 7 . . ' . . 8 . ' 8 . . . ' . . 8 7 |
```
Varies the stabs in two steps: a softer double on the 'e' of 1 and another on the 'a' of 4, pushing into the pre-chorus.

```pattern
style: hi-nrg
card: Disco-Dance/Voices/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 50..80
voices[triad]: | R+3+5 . . . ' . . R+3+5 . ' R+3+5 ~ ~ ~ ' . . R+3+9 ~ |
voicesVel    : | 8 . . . ' . . 8 . ' 8 . . . ' . . 8 . |
```
Keeps the stabs through beat 2, then holds a long "ooh" on beat 3 and answers with a ninth on the 'e' of 4, opening the phrase into the chorus.

```pattern
style: italo-disco
card: Disco-Dance/Voices/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 52..82
voices[mono]: | R ~ ~ ~ ' . . . . ' 3 ~ ~ ~ ' . . . . |
voicesVel   : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
A single airy "aah" line: the root held for a beat, silence, then the third held for a beat; the part is a colour, not a harmony group, and it doubles the top of the string pad.

```pattern
style: italo-disco
card: Disco-Dance/Voices/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 52..82
voices[mono]: | R ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . . R |
voicesVel   : | 6 . . . ' . . . . ' 5 . . . ' . . . 6 |
```
Varies the line in two steps: the second note moves from the third to the fifth and a short root is added on the 'a' of 4 as a pickup.

```pattern
style: italo-disco
card: Disco-Dance/Voices/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 52..82
voices[mono]: | R ~ ~ ~ ' . . . . ' 3 ~ ~ ~ ' 2 ~ R ~ |
voicesVel   : | 6 . . . ' . . . . ' 5 . . . ' 5 . 6 . |
```
Holds the root and third, then falls by step from the second to the root in beat 4, letting the line settle before the chorus.

```pattern
style: eurodance
card: Disco-Dance/Voices/eurodance
genre: Disco-Dance
subgenre: eurodance
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 50..82
voices[mono]: | . . R . ' . . R . ' . . R . ' . . R . |
voicesVel   : | . . 8 . ' . . 8 . ' . . 8 . ' . . 9 . |
```
A unison "oh" on every offbeat 8th, one short syllable per beat, doubling the piano stab and the bass pump; the chorus hook is a chant, not a harmony line.

```pattern
style: eurodance
card: Disco-Dance/Voices/eurodance
genre: Disco-Dance
subgenre: eurodance
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 50..82
voices[mono]: | . . R . ' . . R . ' . . 5 . ' . . R R |
voicesVel   : | . . 8 . ' . . 8 . ' . . 8 . ' . . 7 7 |
```
Varies the chant in two steps: the third offbeat moves to the fifth and a second "oh" is added on the 'a' of 4, lifting the end of the line.

```pattern
style: eurodance
card: Disco-Dance/Voices/eurodance
genre: Disco-Dance
subgenre: eurodance
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 50..82
voices[mono]: | . . R . ' . . R . ' R . 3 . ' 5 . R . |
voicesVel   : | . . 8 . ' . . 8 . ' 8 . 7 . ' 8 . 9 . |
```
Keeps the offbeat chant through beat 2, then moves to eighth-note syllables in beats 3 and 4 and rises to the fifth before the chorus.

```pattern
style: nu-disco
card: Disco-Dance/Voices/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..78
voices[cluster]: | . . R+3+5 . ' . . . . ' . . R+3+5 . ' . . . . |
voicesVel      : | . . 6 . ' . . . . ' . . 6 . ' . . . . |
```
Two close-harmony "ooh" stabs on the 'and' of 1 and the 'and' of 3, low and conversational, with the downbeats left to the lead.

```pattern
style: nu-disco
card: Disco-Dance/Voices/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..78
voices[cluster]: | . . R+3+5 . ' . . . R+3+9 ' . . R+3+b7 . ' . . . . |
voicesVel      : | . . 6 . ' . . . 5 ' . . 6 . ' . . . . |
```
Varies the stabs in two steps: a ninth chord appears on the 'a' of 2 and the second stab opens to the flat seventh, so the harmony leans into the next bar.

```pattern
style: nu-disco
card: Disco-Dance/Voices/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..78
voices[cluster]: | . . R+3+5 . ' . . . . ' R+3+5 . R+3+9 . ' R+3+b7 ~ ~ ~ |
voicesVel      : | . . 6 . ' . . . . ' 6 . 7 . ' 6 . . . |
```
Keeps the first two stabs, then doubles the chord hits in beat 3 and holds a flat seventh chord across beat 4, ending the phrase on a warm tense colour.

```pattern
style: french-touch
card: Disco-Dance/Voices/french-touch
genre: Disco-Dance
subgenre: french-touch
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..78
voices[mono]: | R ~ ~ ~ ' ~ ~ ~ ~ ' R ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel   : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
A wordless filtered vocal line: the root held for half a bar, then the same note again, so the part reads as a sampled "ooh" loop rather than a sung phrase.

```pattern
style: french-touch
card: Disco-Dance/Voices/french-touch
genre: Disco-Dance
subgenre: french-touch
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..78
voices[mono]: | R ~ ~ ~ ' ~ ~ ~ ~ ' b3 ~ ~ ~ ' ~ ~ ~ . |
voicesVel   : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies the line in two steps: the second note drops to the minor third and the tail is cut on the last 16th, so the loop ends short under the filter.

```pattern
style: french-touch
card: Disco-Dance/Voices/french-touch
genre: Disco-Dance
subgenre: french-touch
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 48..78
voices[mono]: | R ~ ~ ~ ' ~ ~ ~ ~ ' b3 ~ ~ ~ ' 5 ~ ~ ~ |
voicesVel   : | 6 . . . ' . . . . ' 5 . . . ' 6 . . . |
```
Holds the root through beats 1 and 2, then falls to the minor third and rises to the fifth, a two-note filtered phrase that rings into the chorus.
