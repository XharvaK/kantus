# Latin / Bass: Pattern Figures

Structure-only idiomatic bass figures for all eleven Latin styles. Real timing and velocity feel come from recorded performances (see `_datasets/`). The styles do not share one bass line: the salsa tumbao leaves beat 1 empty and anticipates, the son adds a third note, cha-cha-cha owns the "and" of 4 pickup, mambo drives every beat, bolero and bachata play the bolero rhythm, cumbia and merengue bounce in 2/4, reggaeton sits on the kick, tango marks the marcato, and latin-pop plays a pop pocket with one Latin push.

## 1. salsa (Kantus id: `latinTumbao`)

```pattern
style: latinTumbao
card: Latin/Bass/salsa
genre: Latin
subgenre: salsa
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 180-200
register: MIDI 28..52
bass    : | . . . . ' . . R ~ ' . . . . ' 5 ~ . . |
bassVel : | . . . . ' . . 8 . ' . . . . ' 7 . . . |
```
The salsa tumbao: the root lands on the "and" of 2 and holds, the fifth lands on beat 4. Beat 1 is left empty on purpose, because the anticipated note is what makes the bass sound like a tumbao rather than a march. The kick doubles the same two positions.

## 1. salsa (Kantus id: `latinTumbao`)

```pattern
style: latinTumbao
card: Latin/Bass/salsa
genre: Latin
subgenre: salsa
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 180-200
register: MIDI 28..52
bass    : | . . . . ' . . R ~ ' . . . . ' 8 ~ . . |
bassVel : | . . . . ' . . 8 . ' . . . . ' 8 . . . |
```
Varies verseCell1 in 1 step: the second note jumps to the octave instead of the fifth, the standard octave answer at the end of a phrase.

## 1. salsa (Kantus id: `latinTumbao`)

```pattern
style: latinTumbao
card: Latin/Bass/salsa
genre: Latin
subgenre: salsa
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 180-200
register: MIDI 28..52
bass    : | . . . . ' . . R ~ ' 5 . 6 . ' b7 . A . |
bassVel : | . . . . ' . . 8 . ' 7 . 7 . ' 7 . 8 . |
```
Keeps the tumbao in beats 1 and 2, then walks up 5, 6, b7, A across beats 3 and 4, a chromatic approach into the next chord's root.

## 1. salsa (Kantus id: `latinTumbao`)

```pattern
style: latinTumbao
card: Latin/Bass/salsa
genre: Latin
subgenre: salsa
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 180-196
progression: | Am | Dm | E7 | Am | F | Dm | E7 | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass    : | . . . . ' . . R ~ ' . . . . ' 5 ~ . . | . . . . ' . . R ~ ' . . . . ' 5 ~ . . | . . . . ' . . R ~ ' . . . . ' 5 ~ x . | . . . . ' . . R ~ ' . . . . ' 8 ~ . A | . . . . ' . . R ~ ' . . . . ' 5 ~ . . | . . . . ' . . R ~ ' . . . . ' 5 ~ . . | . . . . ' . . R ~ ' . . . . ' 8 ~ . . | . . . . ' . . R . ' 5 . 6 . ' b7 . A . |
bassVel : | . . . . ' . . 8 . ' . . . . ' 7 . . . | . . . . ' . . 8 . ' . . . . ' 7 . . . | . . . . ' . . 8 . ' . . . . ' 7 . 4 . | . . . . ' . . 8 . ' . . . . ' 8 . . 7 | . . . . ' . . 8 . ' . . . . ' 7 . . . | . . . . ' . . 8 . ' . . . . ' 7 . . . | . . . . ' . . 8 . ' . . . . ' 8 . . . | . . . . ' . . 7 . ' 7 . 7 . ' 7 . 8 . |```
Bars 1, 2, 5 and 6 repeat the plain tumbao. Bar 3 adds a dead-note ghost on the "and" of 4 (1 step), bar 4 takes the octave on beat 4 and a chromatic A on the "a" of 4 (2 steps), bar 7 answers with the octave on beat 4 (1 step), and bar 8 replaces the tumbao with a 5, 6, b7, A walk across beats 3 and 4. Beat 1 stays empty in the verse; the bass lives on the anticipation.

## 1. salsa (Kantus id: `latinTumbao`)

```pattern
style: latinTumbao
card: Latin/Bass/salsa
genre: Latin
subgenre: salsa
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 184-200
progression: | Am | F | C | G | Am | F | E7 | Am |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..52
bass    : | . . . . ' . . R ~ ' . . 5 . ' 8 . 5 . | . . . . ' . . R ~ ' . . 5 . ' 8 . 5 . | . . . . ' . . R ~ ' . . 5 . ' 8 . 5 A | . . . . ' . . R ~ ' . . 5 . ' 8 . . A | . . . . ' . . R ~ ' . . 5 . ' 8 . 5 . | . . . . ' . . R ~ ' . . 5 . ' 8 . 5 . | . . . . ' R . R ~ ' . . 5 . ' 8 . 5 . | . . . . ' . . R . ' 5 . 6 . ' b7 . A . |
bassVel : | . . . . ' . . 9 . ' . . 7 . ' 8 . 7 . | . . . . ' . . 9 . ' . . 7 . ' 8 . 7 . | . . . . ' . . 9 . ' . . 7 . ' 8 . 7 6 | . . . . ' . . 9 . ' . . 7 . ' 8 . . 7 | . . . . ' . . 9 . ' . . 7 . ' 8 . 7 . | . . . . ' . . 9 . ' . . 7 . ' 8 . 7 . | . . . . ' 6 . 9 . ' . . 7 . ' 8 . 7 . | . . . . ' . . 9 . ' 7 . 7 . ' 8 . 9 . |```
The coro tumbao adds a fifth on the "and" of 3 and a second fifth on the "and" of 4, so the bass drives under the mambo bell. Bar 3 adds the A on the "a" of 4, bar 4 drops the last fifth for the A (2 steps), bar 7 answers the previous bar's fifth with a root on beat 2, and bar 8 walks 5, 6, b7, A. It lifts over verse8 with two more notes per bar and velocities one step higher throughout.

## 2. son-montuno

```pattern
style: son-montuno
card: Latin/Bass/son-montuno
genre: Latin
subgenre: son-montuno
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-116
register: MIDI 28..50
bass    : | . . . . ' . . R ~ ' . . 5 . ' R ~ . . |
bassVel : | . . . . ' . . 7 . ' . . 6 . ' 7 . . . |
```
The son tumbao at a walking tempo: root on the "and" of 2, fifth on the "and" of 3, root again on beat 4. Three notes per bar instead of salsa's two, with longer holds, because the son leaves more air around the voice.

## 2. son-montuno

```pattern
style: son-montuno
card: Latin/Bass/son-montuno
genre: Latin
subgenre: son-montuno
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-116
register: MIDI 28..50
bass    : | . . . . ' . . R ~ ' . . 5 . ' 8 ~ . . |
bassVel : | . . . . ' . . 7 . ' . . 6 . ' 7 . . . |
```
Varies verseCell1 in 1 step: the beat-4 root becomes an octave, the answer the tres or guitar picks up in the next bar.

## 2. son-montuno

```pattern
style: son-montuno
card: Latin/Bass/son-montuno
genre: Latin
subgenre: son-montuno
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-116
register: MIDI 28..50
bass    : | . . . . ' . . R ~ ' . . 5 . ' 6 . A . |
bassVel : | . . . . ' . . 7 . ' . . 6 . ' 6 . 7 . |
```
Keeps the tumbao in beats 1 and 2, then moves 5, 6, A across the last two beats, a softer walk than salsa's because the tempo is slower.

## 3. cha-cha-cha

```pattern
style: cha-cha-cha
card: Latin/Bass/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 28..52
bass    : | R ~ ~ ~ ' . . . . ' 5 . . . ' R . 5 . |
bassVel : | 8 . . . ' . . . . ' 7 . . . ' 7 . 6 . |
```
The cha-cha-cha bass marks beat 1 with a held root, answers with the fifth on beat 3, and takes the pickup on the "and" of 4 that the dance calls cha. The pickup is the style's fingerprint: without it the line is a slow son.

## 3. cha-cha-cha

```pattern
style: cha-cha-cha
card: Latin/Bass/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 28..52
bass    : | R ~ ~ ~ ' . . . . ' 5 . . . ' R . A . |
bassVel : | 8 . . . ' . . . . ' 7 . . . ' 7 . 7 . |
```
Varies verseCell1 in 1 step: the "and" of 4 pickup becomes a chromatic A into the next bar.

## 3. cha-cha-cha

```pattern
style: cha-cha-cha
card: Latin/Bass/cha-cha-cha
genre: Latin
subgenre: cha-cha-cha
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-126
register: MIDI 28..52
bass    : | R ~ ~ ~ ' . . . . ' 5 . 6 . ' b7 . A . |
bassVel : | 8 . . . ' . . . . ' 7 . 6 . ' 7 . 8 . |
```
Holds the groove in beats 1 and 2, then climbs 5, 6, b7, A across beats 3 and 4 into the coro.

## 4. mambo

```pattern
style: mambo
card: Latin/Bass/mambo
genre: Latin
subgenre: mambo
part: verseCell1
same_as: Latin/Bass/salsa
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-196
register: MIDI 28..52
bass    : | . . . . ' . . R ~ ' . . . . ' 5 ~ . . |
bassVel : | . . . . ' . . 8 . ' . . . . ' 7 . . . |
```
Mambo bass plays the tumbao: beat 1 empty, the root anticipated on the 'and' of 2 and held, the fifth on beat 4. It is the same tumbao cell as salsa; mambo plays it harder and faster, pushing the bell and the brass rather than sitting behind them.

## 4. mambo

```pattern
style: mambo
card: Latin/Bass/mambo
genre: Latin
subgenre: mambo
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-196
register: MIDI 28..52
bass    : | . . . . ' . . 8 ~ ' . . . . ' b7 ~ . . |
bassVel : | . . . . ' . . 8 . ' . . . . ' 7 . . . |
```
Varies verseCell1 in 2 steps: the root jumps to the octave on the 'and' of 2 and the fifth on beat 4 becomes a b7, the two turns mambo uses at the end of a phrase.

## 4. mambo

```pattern
style: mambo
card: Latin/Bass/mambo
genre: Latin
subgenre: mambo
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 176-196
register: MIDI 28..52
bass    : | R . . . ' 5 . . . ' 5 . 6 . ' b7 . A . |
bassVel : | 8 . . . ' 7 . . . ' 7 . 7 . ' 7 . 8 . |
```
Keeps the drive through beat 2, then runs 5, 6, b7, A across beats 3 and 4 into the next section.

## 5. bolero

```pattern
style: bolero
card: Latin/Bass/bolero
genre: Latin
subgenre: bolero
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 28..48
bass    : | R ~ ~ ~ ' ~ ~ 5 . ' R . . . ' 5 . . . |
bassVel : | 6 . . . ' . . 5 . ' 6 . . . ' 5 . . . |
```
The bolero bass is the bolero rhythm: root on beat 1 held for a beat and a half, the fifth on the "and" of 2, the root on beat 3, the fifth on beat 4. It is the same figure bachata plays in derecho, and it must stay soft enough that the voice sits above it.

## 5. bolero

```pattern
style: bolero
card: Latin/Bass/bolero
genre: Latin
subgenre: bolero
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 28..48
bass    : | R ~ ~ ~ ' ~ ~ 5 . ' R . . . ' 3 . . . |
bassVel : | 6 . . . ' . . 5 . ' 6 . . . ' 5 . . . |
```
Varies verseCell1 in 1 step: the last note becomes the third, a gentler close than the fifth.

## 5. bolero

```pattern
style: bolero
card: Latin/Bass/bolero
genre: Latin
subgenre: bolero
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 62-76
register: MIDI 28..48
bass    : | R ~ ~ ~ ' ~ ~ 5 . ' . . 6 . ' b7 . A . |
bassVel : | 6 . . . ' . . 5 . ' . . 5 . ' 5 . 6 . |
```
Sustains the bolero rhythm through beat 2, then walks 5, 6, b7, A in 8th notes across beats 3 and 4, slow and legato.

## 6. cumbia

```pattern
style: cumbia
card: Latin/Bass/cumbia
genre: Latin
subgenre: cumbia
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
register: MIDI 28..48
bass    : | R ~ ~ ~ ' 5 . R . |
bassVel : | 7 . . . ' 6 . 6 . |
```
The cumbia pum-pa: root on beat 1 held through the first beat, fifth on beat 2, root on the "and" of 2. In a 2/4 bar the bar has only two beats, so the groove fills beat 1 and the turnaround takes beat 2.

## 6. cumbia

```pattern
style: cumbia
card: Latin/Bass/cumbia
genre: Latin
subgenre: cumbia
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
register: MIDI 28..48
bass    : | R ~ ~ ~ ' 5 . 5 . |
bassVel : | 7 . . . ' 6 . 6 . |
```
Varies verseCell1 in 1 step: the closing root becomes the fifth, so the bar ends open instead of closed.

## 6. cumbia

```pattern
style: cumbia
card: Latin/Bass/cumbia
genre: Latin
subgenre: cumbia
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 88-108
register: MIDI 28..48
bass    : | R ~ ~ . ' 5 6 b7 A |
bassVel : | 7 . . . ' 6 6 6 7 |
```
Holds the root through beat 1, then turns around inside beat 2 with 5, 6, b7, A.

## 7. merengue

```pattern
style: merengue
card: Latin/Bass/merengue
genre: Latin
subgenre: merengue
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-160
register: MIDI 28..50
bass    : | R ~ ~ . ' 5 . R . |
bassVel : | 8 . . . ' 7 . 7 . |
```
Merengue bass is a two-feel bounce: root on beat 1, fifth on beat 2, root on the "and" of 2. Short notes, no sustain, because the tambora and guira own the top of the groove and the bass only has to mark the frame.

## 7. merengue

```pattern
style: merengue
card: Latin/Bass/merengue
genre: Latin
subgenre: merengue
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-160
register: MIDI 28..50
bass    : | R ~ ~ . ' 5 . 8 . |
bassVel : | 8 . . . ' 7 . 7 . |
```
Varies verseCell1 in 1 step: the closing root jumps to the octave, the lift into the jaleo.

## 7. merengue

```pattern
style: merengue
card: Latin/Bass/merengue
genre: Latin
subgenre: merengue
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 140-160
register: MIDI 28..50
bass    : | R ~ ~ . ' 5 6 b7 A |
bassVel : | 8 . . . ' 7 6 6 8 |
```
Keeps the two-feel in beat 1, then runs 5, 6, b7, A inside beat 2 into the next section.

## 8. bachata

```pattern
style: bachata
card: Latin/Bass/bachata
genre: Latin
subgenre: bachata
part: verseCell1
same_as: Latin/Bass/bolero
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 28..48
bass    : | R ~ ~ ~ ' ~ ~ 5 . ' R . . . ' 5 . . . |
bassVel : | 7 . . . ' . . 6 . ' 7 . . . ' 6 . . . |```
Bachata's derecho bass is the bolero rhythm: root on 1 held a beat and a half, the fifth on the "and" of 2 as a pickup, the root on 3, the fifth on 4. The short note on the "and" of 2 is what pushes the bar forward. Both styles share the same root-and-fifth scaffold; tempo, note length and the surrounding fills carry the style difference.

## 8. bachata

```pattern
style: bachata
card: Latin/Bass/bachata
genre: Latin
subgenre: bachata
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 28..48
bass    : | R ~ ~ ~ ' ~ ~ 5 . ' R . . . ' 3 . . . |
bassVel : | 7 . . . ' . . 6 . ' 7 . . . ' 6 . . . |
```
Varies verseCell1 in 1 step: the last note becomes the third, the softer close the majao picks up.

## 8. bachata

```pattern
style: bachata
card: Latin/Bass/bachata
genre: Latin
subgenre: bachata
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 124-136
register: MIDI 28..48
bass    : | R ~ ~ ~ ' ~ ~ 5 . ' . . 6 . ' b7 . A . |
bassVel : | 7 . . . ' . . 6 . ' . . 6 . ' 6 . 7 . |
```
Sustains the derecho figure through beat 2, then walks 5, 6, b7, A across beats 3 and 4 into the chorus.

## 9. reggaeton

```pattern
style: reggaeton
card: Latin/Bass/reggaeton
genre: Latin
subgenre: reggaeton
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 28..43
bass    : | R . . . ' R . . . ' R . . . ' R . . . |
bassVel : | 9 . . . ' 8 . . . ' 9 . . . ' 8 . . . |
```
The reggaeton sub locks to the four-beat dembow kick: root on 1, 2, 3 and 4, short and deep, no melodic movement in the verse. The space between the notes is what lets the dembow snare read.

## 9. reggaeton

```pattern
style: reggaeton
card: Latin/Bass/reggaeton
genre: Latin
subgenre: reggaeton
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 28..43
bass    : | R . . . ' R . . . ' R . . . ' 8 . x . |
bassVel : | 9 . . . ' 8 . . . ' 9 . . . ' 9 . 4 . |
```
Varies verseCell1 in 2 steps: the beat-4 root jumps to the octave and a dead-note ghost fills the "and" of 4.

## 9. reggaeton

```pattern
style: reggaeton
card: Latin/Bass/reggaeton
genre: Latin
subgenre: reggaeton
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 88-98
register: MIDI 28..43
bass    : | R . . . ' R . . . ' 5 . 6 . ' b7 . A . |
bassVel : | 9 . . . ' 8 . . . ' 8 . 7 . ' 8 . 8 . |
```
Keeps the sub on the first two kicks, then moves 5, 6, b7, A across the last two beats, the melodic fill before the drop.

## 10. tango

```pattern
style: tango
card: Latin/Bass/tango
genre: Latin
subgenre: tango
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 28..50
bass    : | R ~ ~ ~ ' . . . . ' 5 . . . ' . . . . |
bassVel : | 8 . . . ' . . . . ' 7 . . . ' . . . . |
```
The tango bass marks the marcato: a held root on beat 1 and the fifth on beat 3, with the fourth beat left for the chan-chan the band plays. The line is felt in two even when the chart is in 4/4.

## 10. tango

```pattern
style: tango
card: Latin/Bass/tango
genre: Latin
subgenre: tango
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 28..50
bass    : | R ~ ~ ~ ' . . . . ' 8 . . . ' . . . . |
bassVel : | 8 . . . ' . . . . ' 7 . . . ' . . . . |
```
Varies verseCell1 in 1 step: the beat-3 fifth jumps to the octave, the lift before a chan-chan.

## 10. tango

```pattern
style: tango
card: Latin/Bass/tango
genre: Latin
subgenre: tango
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-126
register: MIDI 28..50
bass    : | R ~ ~ ~ ' . . . . ' 5 . 6 . ' b7 . A . |
bassVel : | 8 . . . ' . . . . ' 7 . 7 . ' 7 . 8 . |
```
Holds the root through beat 1, then climbs 5, 6, b7, A across beats 3 and 4 into the next section, an arrastre in notes rather than in drums.

## 11. latin-pop

```pattern
style: latin-pop
card: Latin/Bass/latin-pop
genre: Latin
subgenre: latin-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 28..52
bass    : | R ~ ~ ~ ' . . 5 . ' R . . . ' 8 . . . |
bassVel : | 8 . . . ' . . 6 . ' 7 . . . ' 7 . . . |
```
Latin pop bass is a pop pocket with one Latin push: the root holds beat 1, the fifth anticipates beat 3 on the "and" of 2, the root returns on 3, and the octave pops on beat 4. It is simpler than a tumbao and louder in the mix than a bolero line.

## 11. latin-pop

```pattern
style: latin-pop
card: Latin/Bass/latin-pop
genre: Latin
subgenre: latin-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 28..52
bass    : | R ~ ~ ~ ' . . 5 . ' R . . . ' 5 . x . |
bassVel : | 8 . . . ' . . 6 . ' 7 . . . ' 7 . 4 . |
```
Varies verseCell1 in 2 steps: the beat-4 octave falls back to the fifth and a dead-note ghost fills the "and" of 4.

## 11. latin-pop

```pattern
style: latin-pop
card: Latin/Bass/latin-pop
genre: Latin
subgenre: latin-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
register: MIDI 28..52
bass    : | R ~ ~ ~ ' . . 5 . ' 6 . b7 . ' 7 . A . |
bassVel : | 8 . . . ' . . 6 . ' 7 . 7 . ' 7 . 8 . |
```
Keeps the pop pocket through beat 2, then walks 6, b7, 7, A across beats 3 and 4 into the chorus.
