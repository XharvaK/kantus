# Jazz / Synth: Pattern Figures

Structure-only idiomatic synth figures for all fourteen Jazz styles. Synth is the least native instrument in this genre: in acoustic styles it doubles the piano or adds a pad, while in fusion it takes a lead or bass role. Real timing and velocity curves come from recordings where available (see `_datasets/` and `_gaps.md`).

## 1. swing

```pattern
style: swing
card: Jazz/Synth/swing
genre: Jazz
subgenre: swing
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
register: MIDI 48..84
synth[mono]     : | R . . . . . ' b3 . . . 5 . ' . . . . 9 . ' . . . . . . |
synthVel        : | 5 . . . . . ' 4 . . . 4 . ' . . . . 4 . ' . . . . . . |
```
Swing synth anchor: a vibraphone-style mono line (root, third, fifth, ninth) that doubles the piano comp without adding pad weight.

```pattern
style: swing
card: Jazz/Synth/swing
genre: Jazz
subgenre: swing
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
register: MIDI 48..84
synth[mono]     : | R . . . . . ' b3 . . . b7 . ' . . . . 9 . ' . . . . . . |
synthVel        : | 5 . . . . . ' 4 . . . 4 . ' . . . . 4 . ' . . . . . . |
```
Varies the anchor in 1 step: beat 2, swung 'and': synth 5 to b7.

```pattern
style: swing
card: Jazz/Synth/swing
genre: Jazz
subgenre: swing
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
register: MIDI 48..84
synth[mono]     : | R . . . . . ' b3 . . . . . ' 5 . . . . . ' 9 . . . A . |
synthVel        : | 5 . . . . . ' 4 . . . . . ' 4 . . . . . ' 4 . . . 4 . |
```
Same bar: the figure holds beats 1 and 2, then the last two beats turn around with a short pickup into the next section.

```pattern
style: swing
card: Jazz/Synth/swing
genre: Jazz
subgenre: swing
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
progression: | Cm7 | Cm7 | Fm7 | Fm7 | Cm7 | Cm7 | Ab7 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..84
synth[mono]: R . . . . . ' b3 . . . 5 . ' . . . . 9 . ' . . . . . . | R . . . . . ' b3 . . . 5 . ' . . . . 9 . ' . . . . . . | R . . . . . ' b3 . . . b7 . ' . . . . 9 . ' . . . . . . | R . . . . . ' b3 . . . 5 . ' . . . . 9 . ' 5 . . . b7 . | R . . . . . ' b3 . . . 5 . ' . . . . 9 . ' . . . . . . | R . . . . . ' b3 . . . 5 . ' . . . . 9 . ' . . . . . . | R . . . . . ' 2 . . . 5 . ' . . . . 5 . ' . . . . . . | R . . . . . ' b3 . . . 5 . ' b7 . b7 . 9 . ' 5 . . . A . |
synthVel        : | 5 . . . . . ' 4 . . . 4 . ' . . . . 4 . ' . . . . . . | 5 . . . . . ' 4 . . . 4 . ' . . . . 4 . ' . . . . . . | 5 . . . . . ' 4 . . . 4 . ' . . . . 4 . ' . . . . . . | 5 . . . . . ' 4 . . . 4 . ' . . . . 4 . ' 4 . . . 4 . | 5 . . . . . ' 4 . . . 4 . ' . . . . 4 . ' . . . . . . | 5 . . . . . ' 4 . . . 4 . ' . . . . 4 . ' . . . . . . | 5 . . . . . ' 4 . . . 4 . ' . . . . 4 . ' . . . . . . | 5 . . . . . ' 4 . . . 4 . ' 4 . 4 . 4 . ' 4 . . . 4 . |```
Bars 1, 2, 5 and 6 hold the swung lead anchor; bar 3 bends the beat-2 swung pickup from 5 to b7 (1 step); bar 4 adds a two-note turnaround in beat 4; bar 7 drops beat 2 to the 2nd and beat 3's swung 'and' to the 5th (2 steps); bar 8 plays a four-note swung phrase across beats 3 and 4 into the chorus. The b3 is a deliberate blue note against the major or dominant chord.

```pattern
style: swing
card: Jazz/Synth/swing
genre: Jazz
subgenre: swing
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
progression: | Fm7 | Fm7 | Bb7 | Bb7 | Ebmaj7 | Ebmaj7 | Dm7b5 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 60..90
synth[mono]: R . . . . . ' 3 . . . 5 . ' . . . . 9 . ' . . . . . . | R . . . . . ' 3 . . . 5 . ' . . . . 9 . ' . . . . . . | R . . . . . ' 3 . . . b7 . ' . . . . 9 . ' . . . . . . | R . . . . . ' 3 . . . 5 . ' . . . . 9 . ' 5 . . . b7 . | R . . . . . ' 3 . . . 5 . ' . . . . 9 . ' . . . . . . | R . . . . . ' 3 . . . 5 . ' . . . . 9 . ' . . . . . . | R . . . . . ' 2 . . . b5 . ' . . . . b5 . ' . . . . . . | R . . . . . ' 3 . . . 5 . ' b7 . b7 . 9 . ' 5 . . . A . |
synthVel: 8 . . . . . ' 7 . . . 7 . ' . . . . 7 . ' . . . . . . | 8 . . . . . ' 7 . . . 7 . ' . . . . 7 . ' . . . . . . | 8 . . . . . ' 7 . . . 7 . ' . . . . 7 . ' . . . . . . | 8 . . . . . ' 7 . . . 7 . ' . . . . 7 . ' 6 . . . 7 . | 8 . . . . . ' 7 . . . 7 . ' . . . . 7 . ' . . . . . . | 8 . . . . . ' 7 . . . 7 . ' . . . . 7 . ' . . . . . . | 8 . . . . . ' 7 . . . 7 . ' . . . . 7 . ' . . . . . . | 8 . . . . . ' 7 . . . 7 . ' 7 . 7 . 8 . ' 7 . . . 7 . |```
Chorus lifts over the verse with a higher register and stronger attack; bars 1, 2, 5 and 6 hold the lifted anchor, bar 3 lifts beat 2's swung pickup to b7 (1 step), bar 4 adds a beat-4 turnaround, bar 7 resolves beat 2 and beat 3 down to 2 and 5 (2 steps), and bar 8 runs a four-note swung pickup across beats 3 and 4. The b3 is a deliberate blue note against the major or dominant chord.

## 2. bebop

```pattern
style: bebop
card: Jazz/Synth/bebop
genre: Jazz
subgenre: bebop
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
register: MIDI 48..84
synth[cluster]  : | R+b3+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
synthVel        : | 4 . . . . . ' . . . . . . ' . . . . . . ' . . . . . . |
```
Bebop synth anchor: no modern synth role exists in the idiom, so this is a warm pad doubling the piano shell, with one colour move at beat 3.

```pattern
style: bebop
card: Jazz/Synth/bebop
genre: Jazz
subgenre: bebop
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
register: MIDI 48..84
synth[cluster]  : | R+b3+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+b3+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
synthVel        : | 4 . . . . . ' . . . . . . ' 3 . . . . . ' . . . . . . |
```
Varies the anchor in 1 step: beat 3: shortens the synth hold into R+b3+9.

```pattern
style: bebop
card: Jazz/Synth/bebop
genre: Jazz
subgenre: bebop
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
register: MIDI 48..84
synth[cluster]  : | R+b3+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+b3+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
synthVel        : | 4 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
```
Same bar: the figure holds beats 1 and 2, then the last two beats turn around with a short pickup into the next section.

## 3. two-feel

```pattern
style: two-feel
card: Jazz/Synth/two-feel
genre: Jazz
subgenre: two-feel
part: verseCell1
same_as: Jazz/Synth/bebop
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
register: MIDI 48..84
synth[cluster]  : | R+b3+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
synthVel        : | 4 . . . . . ' . . . . . . ' . . . . . . ' . . . . . . |```
Two-feel synth anchor: a sustained pad doubling the piano's shell, holding the two-feel space rather than filling it. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: two-feel
card: Jazz/Synth/two-feel
genre: Jazz
subgenre: two-feel
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
register: MIDI 48..84
synth[cluster]  : | R+b3+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+b3+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
synthVel        : | 4 . . . . . ' . . . . . . ' 3 . . . . . ' . . . . . . |
```
Varies the anchor in 1 step: beat 3: shortens the synth hold into R+b3+9.

```pattern
style: two-feel
card: Jazz/Synth/two-feel
genre: Jazz
subgenre: two-feel
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
register: MIDI 48..84
synth[cluster]  : | R+b3+5 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+b3+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
synthVel        : | 4 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
```
Same bar: the figure holds beats 1 and 2, then the last two beats turn around with a short pickup into the next section.

## 4. ballad-brushes

```pattern
style: ballad-brushes
card: Jazz/Synth/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
register: MIDI 48..84
synth[cluster]  : | R+b3+5+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
synthVel        : | 3 . . . . . ' . . . . . . ' . . . . . . ' . . . . . . |
```
Ballad synth anchor: a soft four-note cluster held for the whole bar, used as a pad under the piano.

```pattern
style: ballad-brushes
card: Jazz/Synth/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
register: MIDI 48..84
synth[cluster]  : | R+b3+5+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+b3+5+11 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
synthVel        : | 3 . . . . . ' . . . . . . ' 3 . . . . . ' . . . . . . |
```
Varies the anchor in 1 step: beat 3: shortens the synth hold into R+b3+5+11.

```pattern
style: ballad-brushes
card: Jazz/Synth/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
register: MIDI 48..84
synth[cluster]  : | R+b3+5+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' R+b3+5+11 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
synthVel        : | 3 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
```
Same bar: the figure holds beats 1 and 2, then the last two beats turn around with a short pickup into the next section.

## 5. jazz-waltz

```pattern
style: jazz-waltz
card: Jazz/Synth/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: verseCell1
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
register: MIDI 48..84
synth[mono]     : | R . . . . . ' b3 . . . . . ' 5 . . . . . |
synthVel        : | 4 . . . . . ' 4 . . . . . ' 4 . . . . . |
```
Waltz synth anchor: a celesta-style mono line on root, third and fifth, doubling the piano's top voice in 3/4.

```pattern
style: jazz-waltz
card: Jazz/Synth/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: verseCell2
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
register: MIDI 48..84
synth[mono]     : | R . . . . . ' 5 . . . . . ' 9 . . . . . |
synthVel        : | 4 . . . . . ' 4 . . . . . ' 4 . . . . . |
```
Varies the anchor in 2 steps: beat 2: synth b3 to 5; beat 3: synth 5 to 9.

```pattern
style: jazz-waltz
card: Jazz/Synth/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: turnaround
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
register: MIDI 48..84
synth[mono]     : | R . . . . . ' b3 . . . . . ' 5 . . A . . |
synthVel        : | 4 . . . . . ' 4 . . . . . ' 4 . . 4 . . |
```
Same bar: the figure holds beats 1 and 2, then the last two beats turn around with a short pickup into the next section.

## 6. hard-bop

```pattern
style: hard-bop
card: Jazz/Synth/hard-bop
genre: Jazz
subgenre: hard-bop
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
register: MIDI 48..84
synth[mono]     : | R . . . . . ' b3 . . . . . ' b7 . . . . . ' 9 . . . . . |
synthVel        : | 5 . . . . . ' 5 . . . . . ' 5 . . . . . ' 4 . . . . . |
```
Hard-bop synth anchor: an organ-style mono line doubling the piano comp, with a bluesy flat seventh on beat 3.

```pattern
style: hard-bop
card: Jazz/Synth/hard-bop
genre: Jazz
subgenre: hard-bop
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
register: MIDI 48..84
synth[mono]     : | R . . . . . ' 4 . . . . . ' b7 . . . . . ' 9 . . . . . |
synthVel        : | 5 . . . . . ' 5 . . . . . ' 5 . . . . . ' 4 . . . . . |
```
Varies the anchor in 1 step: beat 2: synth b3 to 4.

```pattern
style: hard-bop
card: Jazz/Synth/hard-bop
genre: Jazz
subgenre: hard-bop
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
register: MIDI 48..84
synth[mono]     : | R . . . . . ' b3 . . . . . ' 5 . . . . . ' b7 . . . A . |
synthVel        : | 5 . . . . . ' 5 . . . . . ' 5 . . . . . ' 4 . . . 4 . |
```
Same bar: the figure holds beats 1 and 2, then the last two beats turn around with a short pickup into the next section.

## 7. modal

```pattern
style: modal
card: Jazz/Synth/modal
genre: Jazz
subgenre: modal
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
register: MIDI 48..84
synth[mono]     : | R . . . . . ' 4 . . . . . ' b7 . . . . . ' 9 . . . . . |
synthVel        : | 5 . . . . . ' 4 . . . . . ' 4 . . . . . ' 4 . . . . . |
```
Modal synth anchor: a mono quartal line on root, fourth, flat seventh and ninth, the modal colour without a functional third.

```pattern
style: modal
card: Jazz/Synth/modal
genre: Jazz
subgenre: modal
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
register: MIDI 48..84
synth[mono]     : | R . . . . . ' 4 . . . . . ' b7 . . . . . ' 11 . . . . . |
synthVel        : | 5 . . . . . ' 4 . . . . . ' 4 . . . . . ' 4 . . . . . |
```
Varies the anchor in 1 step: beat 4: synth 9 to 11.

```pattern
style: modal
card: Jazz/Synth/modal
genre: Jazz
subgenre: modal
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
register: MIDI 48..84
synth[mono]     : | R . . . . . ' 4 . . . . . ' b7 . . . 9 . ' . . . . A . |
synthVel        : | 5 . . . . . ' 4 . . . . . ' 4 . . . 4 . ' . . . . 4 . |
```
Same bar: the figure holds beats 1 and 2, then the last two beats turn around with a short pickup into the next section.

## 8. straight-eighth

```pattern
style: straight-eighth
card: Jazz/Synth/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
register: MIDI 48..84
synth[cluster]  : | 4+b7+b3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 4+b7+b3+9 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel        : | 4 . . . ' . . . . ' 4 . . . ' . . . . |
```
Straight-eighth synth anchor: two quartal clusters per bar in even eighths, doubling the piano's sus harmony.

```pattern
style: straight-eighth
card: Jazz/Synth/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
register: MIDI 48..84
synth[cluster]  : | 4+b7+b3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 5+b7+9+4 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel        : | 4 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies the anchor in 1 step: beat 3: synth 4+b7+b3+9 to 5+b7+9+4.

```pattern
style: straight-eighth
card: Jazz/Synth/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
register: MIDI 48..84
synth[cluster]  : | 4+b7+b3+5 ~ ~ ~ ' ~ ~ ~ ~ ' 4+b7+b3+9 ~ ~ ~ ' 4+b7+b3 ~ ~ ~ |
synthVel        : | 4 . . . ' . . . . ' 4 . . . ' 4 . . . |
```
Same bar: the figure holds beats 1 and 2, then the last two beats turn around with a short pickup into the next section.

## 9. new-orleans-second-line

```pattern
style: new-orleans-second-line
card: Jazz/Synth/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: verseCell1
same_as: African/Synth/highlife
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
register: MIDI 48..84
synth[triad]    : | R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 ~ . . |
synthVel        : | 4 . . . ' 4 . . . ' 4 . . . ' 4 . . . |```
Second-line synth anchor: no synth role in the idiom, so this is a short triad doubling the piano's offbeat answers. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: new-orleans-second-line
card: Jazz/Synth/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
register: MIDI 48..84
synth[triad]    : | R+3+5 ~ . . ' R+3+5 ~ . . ' R+3+5 ~ . . ' 3+5+R ~ . . |
synthVel        : | 4 . . . ' 5 . . . ' 4 . . . ' 5 . . . |
```
Varies the anchor in 1 step: beat 4: synth R+3+5 to 3+5+R.

```pattern
style: new-orleans-second-line
card: Jazz/Synth/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
register: MIDI 48..84
synth[triad]    : | . . . . ' . . . . ' R+3+5 ~ R+3+5 ~ ' R+3+5 ~ R+3+5 ~ |
synthVel        : | . . . . ' . . . . ' 5 . 4 . ' 5 . 5 . |
```
Same bar: the figure holds beats 1 and 2, then the last two beats turn around with a short pickup into the next section.

## 10. gypsy-jazz

```pattern
style: gypsy-jazz
card: Jazz/Synth/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
register: MIDI 48..84
synth[triad]    : | R+3+5 . . . . . ' R+3+5 . . . . . ' R+3+5 . . . . . ' R+3+5 . . . . . |
synthVel        : | 4 . . . . . ' 4 . . . . . ' 4 . . . . . ' 4 . . . . . |
```
Gypsy-jazz synth anchor: no synth role in the idiom, so this is a short triad imitating la pompe for productions without a rhythm guitar.

```pattern
style: gypsy-jazz
card: Jazz/Synth/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
register: MIDI 48..84
synth[triad]    : | R+3+5 . . . . . ' R+3+5 . . . . . ' 3+5+R . . . . . ' R+3+5 . . . . . |
synthVel        : | 4 . . . . . ' 5 . . . . . ' 4 . . . . . ' 5 . . . . . |
```
Varies the anchor in 1 step: beat 3: synth R+3+5 to 3+5+R.

```pattern
style: gypsy-jazz
card: Jazz/Synth/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
register: MIDI 48..84
synth[triad]    : | . . . . . . ' . . . . . . ' R+3+5 . R+3+5 . R+3+5 . ' R+3+5 . . . . . |
synthVel        : | . . . . . . ' . . . . . . ' 4 . 4 . 4 . ' 5 . . . . . |
```
Same bar: the figure holds beats 1 and 2, then the last two beats turn around with a short pickup into the next section.

## 11. big-band

```pattern
style: big-band
card: Jazz/Synth/big-band
genre: Jazz
subgenre: big-band
part: verseCell1
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
register: MIDI 48..84
synth[cluster]  : | b3+5+b7 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' b3+5+b7 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
synthVel        : | 4 . . . . . ' . . . . . . ' 3 . . . . . ' . . . . . . |
```
Big-band synth anchor: no synth role in the idiom, so this is a sustained cluster doubling the brass pad in a hybrid arrangement.

```pattern
style: big-band
card: Jazz/Synth/big-band
genre: Jazz
subgenre: big-band
part: verseCell2
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
register: MIDI 48..84
synth[cluster]  : | b3+5+b7 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' b3+5+b7+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
synthVel        : | 4 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
```
Varies the anchor in 1 step: beat 3: synth b3+5+b7 to b3+5+b7+9.

```pattern
style: big-band
card: Jazz/Synth/big-band
genre: Jazz
subgenre: big-band
part: turnaround
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
register: MIDI 48..84
synth[cluster]  : | b3+5+b7 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ ' b3+5+b7+9 ~ ~ ~ ~ ~ ' ~ ~ ~ ~ ~ ~ |
synthVel        : | 4 . . . . . ' . . . . . . ' 4 . . . . . ' . . . . . . |
```
Same bar: the figure holds beats 1 and 2, then the last two beats turn around with a short pickup into the next section.

## 12. jazz-fusion-4-4

```pattern
style: jazz-fusion-4-4
card: Jazz/Synth/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 48..84
synth[mono]     : | R . . b3 ' . . 5 . ' . . b7 . ' . . 9 . |
synthVel        : | 6 . . 5 ' . . 5 . ' . . 5 . ' . . 4 . |
```
Fusion 4/4 synth lead: a syncopated mono figure on root, minor third, fifth, flat seventh and ninth over the vamp.

```pattern
style: jazz-fusion-4-4
card: Jazz/Synth/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 48..84
synth[mono]     : | R . . b3 ' . . b7 . ' . . 9 . ' . . A . |
synthVel        : | 6 . . 5 ' . . 5 . ' . . 5 . ' . . 4 . |
```
Varies the anchor in 3 steps: the 'and' of 2: synth 5 to b7; the 'and' of 3: synth b7 to 9; the 'and' of 4: synth 9 to A.

```pattern
style: jazz-fusion-4-4
card: Jazz/Synth/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
register: MIDI 48..84
synth[mono]     : | R . . b3 ' . . 5 . ' b7 . 9 . ' . . A . |
synthVel        : | 6 . . 5 ' . . 5 . ' 5 . 5 . ' . . 4 . |
```
Same bar: the figure holds beats 1 and 2, then the last two beats turn around with a short pickup into the next section.

## 13. jazz-fusion-7-4

```pattern
style: jazz-fusion-7-4
card: Jazz/Synth/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: verseCell1
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
register: MIDI 48..84
synth[mono]     : | R . . . b3 . . . 5 . . . . . . . ' b7 . . . . . 9 . . . A . |
synthVel        : | 6 . . . 5 . . . 5 . . . . . . . ' 5 . . . . . 4 . . . 4 . |
```
7/4 fusion synth lead: the riff crosses the 4+3 boundary with the flat seventh and ninth.

```pattern
style: jazz-fusion-7-4
card: Jazz/Synth/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: verseCell2
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
register: MIDI 48..84
synth[mono]     : | R . . . b3 . . . 5 . . . . . . . ' 9 . . . . . b7 . . . A . |
synthVel        : | 6 . . . 5 . . . 5 . . . . . . . ' 5 . . . . . 4 . . . 4 . |
```
Varies the anchor in 2 steps: beat 5: synth b7 to 9; the 'and' of 6: synth 9 to b7.

```pattern
style: jazz-fusion-7-4
card: Jazz/Synth/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: turnaround
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
register: MIDI 48..84
synth[mono]     : | R . . . b3 . . . 5 . . . . . . . ' b7 . . . 9 . . . . . A . |
synthVel        : | 6 . . . 5 . . . 5 . . . . . . . ' 5 . . . 4 . . . . . 4 . |
```
Same bar: the figure holds beats 1 and 2, then the last two beats turn around with a short pickup into the next section.

## 14. jazz-fusion-11-4

```pattern
style: jazz-fusion-11-4
card: Jazz/Synth/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: verseCell1
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
register: MIDI 48..84
synth[mono]     : | R . . . . . b3 . . . . . ' 5 . . . . . . . . . . . ' b7 . . . . . . . . . . . ' 9 . . . . . A . |
synthVel        : | 6 . . . . . 5 . . . . . ' 5 . . . . . . . . . . . ' 5 . . . . . . . . . . . ' 4 . . . . . 4 . |
```
11/4 fusion synth lead: the riff marks the 3-beat groups and turns the final 2-beat tag.

```pattern
style: jazz-fusion-11-4
card: Jazz/Synth/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: verseCell2
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
register: MIDI 48..84
synth[mono]     : | R . . . . . b3 . . . . . ' 5 . . . . . . . . . . . ' 9 . . . . . . . . . . . ' b7 . . . . . A . |
synthVel        : | 6 . . . . . 5 . . . . . ' 5 . . . . . . . . . . . ' 5 . . . . . . . . . . . ' 4 . . . . . 4 . |
```
Varies the anchor in 2 steps: beat 7: synth b7 to 9; beat 10: synth 9 to b7.

```pattern
style: jazz-fusion-11-4
card: Jazz/Synth/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: turnaround
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
register: MIDI 48..84
synth[mono]     : | R . . . . . b3 . . . . . ' 5 . . . . . . . . . . . ' b7 . . . . . 9 . . . . . ' . . . . . . A . |
synthVel        : | 6 . . . . . 5 . . . . . ' 5 . . . . . . . . . . . ' 5 . . . . . 4 . . . . . ' . . . . . . 4 . |
```
Same bar: the figure holds beats 1 and 2, then the last two beats turn around with a short pickup into the next section.

