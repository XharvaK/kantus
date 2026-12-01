# Disco-Dance / Lead: Pattern Figures

Structure-only lead-line figures for all seven Disco-Dance styles. Every block is a single line with `degrees: key`, so the pitches are measured from the key tonic A; one degree per attack, no stacks. The lead instrument changes with the style: tenor sax for disco, flute for Philadelphia, synth lead for hi-NRG, Italo and Eurodance, guitar for nu-disco and a filtered synth for French touch.

```pattern
style: disco
card: Disco-Dance/Lead/disco
genre: Disco-Dance
subgenre: disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 58..84
degrees: key
lead    : | . . . . ' . . 4 . ' 5 . b7 . ' 8 ~ ~ ~ |
leadVel : | . . . . ' . . 6 . ' 6 . 7 . ' 8 . . . |
```
A tenor sax answer that starts on the 'and' of 2, rises through the fourth, fifth and flat seventh and lands on the octave, which it holds to the bar line.

```pattern
style: disco
card: Disco-Dance/Lead/disco
genre: Disco-Dance
subgenre: disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 58..84
degrees: key
lead    : | . . . . ' . . 2 . ' 5 . 5 . ' 8 ~ ~ ~ |
leadVel : | . . . . ' . . 5 . ' 6 . 6 . ' 8 . . . |
```
Varies the answer in two steps: the pickup drops from the fourth to the second and the flat seventh resolves to the fifth, so the phrase climbs by step instead of by leap.

```pattern
style: disco
card: Disco-Dance/Lead/disco
genre: Disco-Dance
subgenre: disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 58..84
degrees: key
lead    : | . . . . ' . . . . ' 5 b7 5 4 ' 2 ~ ~ ~ |
leadVel : | . . . . ' . . . . ' 6 7 6 6 ' 6 . . . |
```
Rests through beats 1 and 2, then runs down the scale in beat 3 and settles on the second, held through beat 4 into the next section.

```pattern
style: disco
card: Disco-Dance/Lead/disco
genre: Disco-Dance
subgenre: disco
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Dm9 | Am7 | Dm9 | Fmaj7 | G7 | Am7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 58..84
degrees: key
lead    : | . . . . ' . . 4 . ' 5 . b7 . ' 8 ~ ~ ~ | . . . . ' . . 4 . ' 5 . b7 . ' 8 ~ ~ ~ | . . . . ' . . b3 . ' 5 . 9 . ' 8 ~ ~ ~ | . . . . ' . . 4 . ' 5 . b7 . ' 2 b3 4 ~ | . . . . ' . . 4 . ' 5 . b7 . ' 8 ~ ~ ~ | . . . . ' . . 4 . ' 5 . b7 . ' 8 ~ ~ ~ | . . . . ' . . b3 . ' 5 . b7 . ' 8 ~ 9 ~ | . . . . ' . . 4 . ' 5 7 5 b7 ' 8 7 5 b7 |
leadVel : | . . . . ' . . 6 . ' 6 . 7 . ' 8 . . . | . . . . ' . . 6 . ' 6 . 7 . ' 8 . . . | . . . . ' . . 6 . ' 6 . 6 . ' 8 . . . | . . . . ' . . 6 . ' 6 . 7 . ' 6 6 6 . | . . . . ' . . 6 . ' 6 . 7 . ' 8 . . . | . . . . ' . . 6 . ' 6 . 7 . ' 8 . . . | . . . . ' . . 6 . ' 6 . 7 . ' 8 . 6 . | . . . . ' . . 6 . ' 6 7 6 8 ' 8 7 6 8 |
```
Bars 1, 2, 5 and 6 hold the rising answer; bar 3 uses the minor third and the ninth over Am7; bar 4 runs second, minor third and fourth in the last group over Dm9; bar 7 uses the minor third, flat seventh and ninth over Am7; bar 8 turns the phrase into a dominant-seventh descent over E7 with the major third and flat seventh.

```pattern
style: disco
card: Disco-Dance/Lead/disco
genre: Disco-Dance
subgenre: disco
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
progression: | Am7 | Fmaj7 | Cmaj7 | G7 | Am7 | Fmaj7 | Dm7 | E7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 60..86
degrees: key
lead    : | . 5 . 4 ' 4 . 2 . ' 5 . b7 . ' 4 ~ ~ ~ | . 5 . 4 ' 4 . 2 . ' 5 . b7 . ' 4 ~ ~ ~ | . 5 . b3 ' 4 . 2 . ' 7 . 5 . ' 4 ~ ~ ~ | . 5 . 4 ' 4 . 2 . ' 5 . b7 . ' 4 b7 5 ~ | . 5 . 4 ' 4 . 2 . ' 5 . b7 . ' 4 ~ ~ ~ | . 5 . 4 ' 4 . 2 . ' 5 . b7 . ' 4 ~ ~ ~ | . 5 . b3 ' 4 . 2 . ' 5 . b7 . ' 4 ~ b3 ~ | . 5 . 7 ' 4 . 2 . ' 5 7 5 b7 ' 8 7 5 b7 |
leadVel : | . 6 . 6 ' 6 . 5 . ' 6 . 7 . ' 8 . . . | . 6 . 6 ' 6 . 5 . ' 6 . 7 . ' 8 . . . | . 6 . 6 ' 6 . 5 . ' 7 . 7 . ' 8 . . . | . 6 . 6 ' 6 . 5 . ' 6 . 7 . ' 8 7 6 . | . 6 . 6 ' 6 . 5 . ' 6 . 7 . ' 8 . . . | . 6 . 6 ' 6 . 5 . ' 6 . 7 . ' 8 . . . | . 6 . 6 ' 6 . 5 . ' 6 . 7 . ' 8 . 6 . | . 6 . 7 ' 6 . 5 . ' 6 7 6 8 ' 8 7 6 8 |
```
Chorus8 lifts over verse8 with a higher register, seven attacks instead of four and brighter velocities; bar 3 introduces the minor third and moves the fifth to the major seventh over Cmaj7; bar 4 fills the last group with the flat seventh and the fifth over G7; bar 7 moves the 'a' of 1 to the minor third and adds a minor third on the 'and' of 4 over Dm7; bar 8 turns the last two groups into a dominant-seventh descent over E7.

```pattern
style: philly-disco
card: Disco-Dance/Lead/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 60..86
degrees: key
lead    : | 5 ~ ~ ~ ' ~ ~ ~ 3 ' 5 ~ ~ ~ ' ~ ~ ~ ~ |
leadVel : | 6 . . . ' . . . 5 ' 6 . . . ' . . . . |
```
A legato flute line: the fifth held for most of the bar, a touch of the major third at the end of beat 2, then the fifth again for the second half, with no articulation between the notes.

```pattern
style: philly-disco
card: Disco-Dance/Lead/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 60..86
degrees: key
lead    : | 5 ~ ~ ~ ' ~ ~ ~ 2 ' 5 ~ ~ ~ ' ~ ~ 6 ~ |
leadVel : | 6 . . . ' . . . 5 ' 6 . . . ' . . 6 . |
```
Varies the line in two steps: the touch note drops from the third to the second and the phrase closes on the sixth at the end of beat 4, so the line leans into the next chord.

```pattern
style: philly-disco
card: Disco-Dance/Lead/philly-disco
genre: Disco-Dance
subgenre: philly-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-120
register: MIDI 60..86
degrees: key
lead    : | 5 ~ ~ ~ ' ~ ~ ~ ~ ' 3 ~ 5 ~ ' 6 ~ 5 ~ |
leadVel : | 6 . . . ' . . . . ' 5 . 6 . ' 7 . 6 . |
```
Holds the fifth through beats 1 and 2, then turns through the third and fifth in beat 3 and settles on the sixth and fifth in beat 4, a soft turn into the chorus.

```pattern
style: hi-nrg
card: Disco-Dance/Lead/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 62..88
degrees: key
lead    : | 8 . . . ' . . b7 . ' 8 . . . ' . . 5 . |
leadVel : | 8 . . . ' . . 7 . ' 8 . . . ' . . 7 . |
```
A synth lead hook on the octave, the flat seventh and the fifth: the octave on beat 1, the flat seventh on the 'and' of 2, the octave on beat 3 and the fifth on the 'and' of 4, with the octave and the fifth the strongest; the part is a machine hook, not a sung line.

```pattern
style: hi-nrg
card: Disco-Dance/Lead/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 62..88
degrees: key
lead    : | 8 . . . ' . . 5 . ' 8 . . . ' . . 7 . |
leadVel : | 8 . . . ' . . 7 . ' 8 . . . ' . . 8 . |
```
Varies the hook in two steps: the flat seventh drops to the fifth and the last note rises to the leading tone, so the phrase pulls into the chorus.

```pattern
style: hi-nrg
card: Disco-Dance/Lead/hi-nrg
genre: Disco-Dance
subgenre: hi-nrg
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 126-138
register: MIDI 62..88
degrees: key
lead    : | 8 . . . ' . . b7 . ' 8 b7 5 b7 ' 8 . . . |
leadVel : | 8 . . . ' . . 7 . ' 8 7 6 7 ' 9 . . . |
```
Holds the hook through beat 2, then runs octave, flat seventh, fifth and flat seventh in beat 3 and lands on a hard octave in beat 4.

```pattern
style: italo-disco
card: Disco-Dance/Lead/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 64..88
degrees: key
lead    : | 8 ~ ~ ~ ' . . . . ' b7 ~ ~ ~ ' . . . . |
leadVel : | 7 . . . ' . . . . ' 6 . . . ' . . . . |
```
A high synth line of two long notes per bar, the octave and the flat seventh, each held for a beat with silence between; the space is as important as the notes.

```pattern
style: italo-disco
card: Disco-Dance/Lead/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 64..88
degrees: key
lead    : | 8 ~ ~ ~ ' . . . . ' 5 ~ ~ ~ ' . . . 8 |
leadVel : | 7 . . . ' . . . . ' 6 . . . ' . . . 7 |
```
Varies the line in two steps: the second note moves from the flat seventh to the fifth and a short octave is added on the 'a' of 4 as a pickup.

```pattern
style: italo-disco
card: Disco-Dance/Lead/italo-disco
genre: Disco-Dance
subgenre: italo-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 64..88
degrees: key
lead    : | 8 ~ ~ ~ ' . . . . ' b7 ~ ~ ~ ' 5 ~ 3 ~ |
leadVel : | 7 . . . ' . . . . ' 6 . . . ' 6 . 5 . |
```
Holds the octave, then the flat seventh, then falls through the fifth and the major third in beat 4, ending the phrase on the third before the chorus.

```pattern
style: eurodance
card: Disco-Dance/Lead/eurodance
genre: Disco-Dance
subgenre: eurodance
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 62..86
degrees: key
lead    : | . . 8 . ' . . b7 . ' . . 8 . ' . . 5 . |
leadVel : | . . 9 . ' . . 8 . ' . . 9 . ' . . 7 . |
```
A saw lead on the offbeats: octave, flat seventh, octave and fifth, one note per beat, short and hard, doubling the piano hook an octave above.

```pattern
style: eurodance
card: Disco-Dance/Lead/eurodance
genre: Disco-Dance
subgenre: eurodance
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 62..86
degrees: key
lead    : | . . 8 . ' . . 5 . ' . . 8 . ' . . 7 . |
leadVel : | . . 9 . ' . . 8 . ' . . 9 . ' . . 8 . |
```
Varies the hook in two steps: the flat seventh drops to the fifth and the last note rises to the leading tone, pushing into the chorus.

```pattern
style: eurodance
card: Disco-Dance/Lead/eurodance
genre: Disco-Dance
subgenre: eurodance
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 128-142
register: MIDI 62..86
degrees: key
lead    : | . . 8 . ' . . b7 . ' 8 b7 5 b7 ' 8 . . . |
leadVel : | . . 9 . ' . . 8 . ' 8 7 6 7 ' 9 . . . |
```
Keeps the offbeat hook through beat 2, then runs sixteen notes through the octave, flat seventh and fifth in beat 3 and lands on a hard octave in beat 4.

```pattern
style: nu-disco
card: Disco-Dance/Lead/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 55..84
degrees: key
lead    : | . . 5 . ' b7 . 8 . ' . . 5 b3 ' 2 ~ ~ ~ |
leadVel : | . . 7 . ' 6 . 7 . ' . . 6 5 ' 6 . . . |
```
A played guitar lead in the minor pentatonic: a fifth and flat seventh on beat 2, a leap to the octave, then a fifth and minor third on beat 3 and a second held through beat 4.

```pattern
style: nu-disco
card: Disco-Dance/Lead/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 55..84
degrees: key
lead    : | . . 5 5 ' b7 . 8 . ' . . 5 b7 ' 2 ~ ~ ~ |
leadVel : | . . 7 6 ' 6 . 7 . ' . . 6 6 ' 6 . . . |
```
Varies the phrase in two steps: a second fifth on the 'a' of 1 and the minor third gets bent up to the flat seventh on the 'a' of 3, a bluesier turn.

```pattern
style: nu-disco
card: Disco-Dance/Lead/nu-disco
genre: Disco-Dance
subgenre: nu-disco
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 55..84
degrees: key
lead    : | . . 5 . ' b7 . 8 . ' 5 b7 8 b7 ' 5 ~ ~ ~ |
leadVel : | . . 7 . ' 6 . 7 . ' 6 7 8 7 ' 6 . . . |
```
Keeps the pickup through beat 2, then runs fifth, flat seventh, octave and flat seventh in beat 3 and holds the fifth through beat 4 into the next section.

```pattern
style: french-touch
card: Disco-Dance/Lead/french-touch
genre: Disco-Dance
subgenre: french-touch
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 58..84
degrees: key
lead    : | 5 ~ ~ ~ ' ~ ~ ~ ~ ' b3 ~ ~ ~ ' ~ ~ ~ ~ |
leadVel : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
A filtered synth lead of two long notes per bar, the fifth and the minor third, each held for half a bar with no articulation between them; the filter carries the expression.

```pattern
style: french-touch
card: Disco-Dance/Lead/french-touch
genre: Disco-Dance
subgenre: french-touch
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 58..84
degrees: key
lead    : | 5 ~ ~ ~ ' ~ ~ ~ ~ ' 4 ~ ~ ~ ' ~ ~ ~ . |
leadVel : | 6 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies the line in two steps: the second note drops to the fourth and the tail is cut on the last 16th, so the loop ends short under the filter.

```pattern
style: french-touch
card: Disco-Dance/Lead/french-touch
genre: Disco-Dance
subgenre: french-touch
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-120
register: MIDI 58..84
degrees: key
lead    : | 5 ~ ~ ~ ' ~ ~ ~ ~ ' b3 ~ ~ ~ ' 5 ~ ~ ~ |
leadVel : | 6 . . . ' . . . . ' 5 . . . ' 6 . . . |
```
Holds the fifth through beats 1 and 2, falls to the minor third in beat 3 and returns to the fifth in beat 4, a two-note filtered phrase that rings into the chorus.
