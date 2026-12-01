# Pop / Synth: Pattern Figures

Structure-only idiomatic synth figures for all ten Pop styles. Real timing and velocity curves come from recorded performances where available (see `_datasets/` and `_gaps.md`).

## 1. modern-pop (Kantus id: `padPulses`)

```pattern
style: padPulses
card: Pop/Synth/modern-pop
genre: Pop
subgenre: modern-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 52..84
synth[triad] : | . . R+3+5 ~ ' . . R+3+5 ~ ' . . R+3+5 ~ ' . . R+3+5 ~ |
synthVel     : | . . 6 . ' . . 6 . ' . . 6 . ' . . 6 . |
```
Offbeat pumping modern pop pad pulse ducking cleanly around every quarter-note kick transient.

```pattern
style: padPulses
card: Pop/Synth/modern-pop
genre: Pop
subgenre: modern-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 52..84
synth[triad] : | . . R+3+5 ~ ' . . R+3+5 ~ ' . . 3+5+9 ~ ' . . R+3+5 ~ |
synthVel     : | . . 6 . ' . . 6 . ' . . 7 . ' . . 6 . |
```
Varies verseCell1 in 1 step: opens the beat-3 offbeat pulse upward to a warm add9 voicing.

```pattern
style: padPulses
card: Pop/Synth/modern-pop
genre: Pop
subgenre: modern-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-118
register: MIDI 52..84
synth[triad] : | . . R+3+5 ~ ' . . R+3+5 ~ ' . . 3+5+9 ~ ' . . . . |
synthVel     : | . . 6 . ' . . 6 . ' . . 7 . ' . . . . |
```
Pumps through beat 3 with a bright add9 lift, then mutes cleanly on beat 4 for the pre-chorus silence.

```pattern
style: padPulses
card: Pop/Synth/modern-pop
genre: Pop
subgenre: modern-pop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..84
synth[triad] : | . . R+3+5 ~ ' ~ ~ . . ' . . R+3+5 ~ ' ~ ~ . . | . . R+3+5 ~ ' ~ ~ . . ' . . R+3+5 ~ ' ~ ~ . . | . . R+3+5 ~ ' ~ ~ . . ' . . 3+5+9 ~ ' ~ ~ . . | . . R+3+5 ~ ' ~ ~ . . ' . . R+3+5 ~ ' . . 3+5+8 ~ | . . R+3+5 ~ ' ~ ~ . . ' . . R+3+5 ~ ' ~ ~ . . | . . R+3+5 ~ ' ~ ~ . . ' . . R+3+5 ~ ' ~ ~ . . | . . R+3+5 ~ ' ~ ~ . . ' . . R+3+5 ~ ' ~ ~ 3+5+9 ~ | . . R+3+5 ~ ' . . R+3+5 ~ ' . . 3+5+9 ~ ' . . . . |
synthVel     : | . . 5 . ' . . . . ' . . 5 . ' . . . . | . . 5 . ' . . . . ' . . 5 . ' . . . . | . . 5 . ' . . . . ' . . 6 . ' . . . . | . . 5 . ' . . . . ' . . 5 . ' . . 6 . | . . 5 . ' . . . . ' . . 5 . ' . . . . | . . 5 . ' . . . . ' . . 5 . ' . . . . | . . 5 . ' . . . . ' . . 5 . ' . . 6 . | . . 6 . ' . . 6 . ' . . 7 . ' . . . . |```
Bars 1, 2, 5, and 6 keep a restrained half-bar verse pad swell; bar 3 brightens the beat-3 pulse to add9 (1 step); bar 4 adds a beat-4 inversion lift; bar 7 adds a gentle 'and'-of-4 add9 glow (1 step); bar 8 accelerates to quarter-beat offbeat pulses and cuts silent on beat 4 before the chorus.

```pattern
style: padPulses
card: Pop/Synth/modern-pop
genre: Pop
subgenre: modern-pop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-112
progression: | C | G | Am | F | C | G | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..88
synth[triad] : | . . 3+5+8 ~ ' . . 3+5+8 ~ ' . . 3+5+9 ~ ' . . 3+5+8 ~ | . . 3+5+8 ~ ' . . 3+5+8 ~ ' . . 3+5+9 ~ ' . . 3+5+8 ~ | . . 3+5+8 ~ ' . . 3+5+8 ~ ' . . 5+8+9 ~ ' . . 3+5+8 ~ | . . 3+5+8 ~ ' . . 3+5+8 ~ ' . . 3+5+9 ~ ' . . 5+8+9 ~ | . . 3+5+8 ~ ' . . 3+5+8 ~ ' . . 3+5+9 ~ ' . . 3+5+8 ~ | . . 3+5+8 ~ ' . . 3+5+8 ~ ' . . 3+5+9 ~ ' . . 3+5+8 ~ | . . 3+5+8 ~ ' . . 3+5+9 ~ ' . . 3+5+9 ~ ' . . 3+5+8 ~ | . . 3+5+8 ~ ' . . 3+5+9 ~ ' . . 5+8+9 ~ ' 5+8+9 ~ . . |
synthVel     : | . . 7 . ' . . 7 . ' . . 8 . ' . . 7 . | . . 7 . ' . . 7 . ' . . 8 . ' . . 7 . | . . 7 . ' . . 7 . ' . . 8 . ' . . 7 . | . . 7 . ' . . 7 . ' . . 8 . ' . . 8 . | . . 7 . ' . . 7 . ' . . 8 . ' . . 7 . | . . 7 . ' . . 7 . ' . . 8 . ' . . 7 . | . . 7 . ' . . 8 . ' . . 8 . ' . . 7 . | . . 7 . ' . . 8 . ' . . 8 . ' 9 . . . |```
Chorus8 lifts over verse8 with twice the pulsing rate, brighter upper inversions, and stronger velocity; bar 3 raises the beat-3 peak to 5+8+9 (1 step), bar 4 lifts beat 4, bar 7 brings the add9 forward onto beat 2 (1 step), and bar 8 swells to an accented beat-4 climax.

## 2. 80s-pop (Kantus id: `synthPad`)

```pattern
style: synthPad
card: Pop/Synth/80s-pop
genre: Pop
subgenre: 80s-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 48..84
synth[triad] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 6 . . . ' . . . . ' 6 . . . ' . . . . |
```
Lush, warm chorus-drenched 80s analog poly-pad blooming smoothly in half-note swells.

```pattern
style: synthPad
card: Pop/Synth/80s-pop
genre: Pop
subgenre: 80s-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 48..84
synth[triad] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 4+5+8 ~ ~ ~ ' ~ ~ 3+5+8 ~ |
synthVel     : | 6 . . . ' . . . . ' 7 . . . ' . . 6 . |
```
Varies verseCell1 in 2 steps: inserts a signature 80s sus4 swell on beat 3 resolving gently to the 3rd on the 'and' of 4.

```pattern
style: synthPad
card: Pop/Synth/80s-pop
genre: Pop
subgenre: 80s-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 112-122
register: MIDI 48..84
synth[triad] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 4+5+8 ~ 3+5+8 ~ ' 3+5+9 ~ ~ ~ |
synthVel     : | 6 . . . ' . . . . ' 7 . 7 . ' 8 . . . |
```
Holds the warm analog pad through beat 2, then answers with a bright 80s poly-brass cadence in beats 3-4.

```pattern
style: synthPad
card: Pop/Synth/80s-pop
genre: Pop
subgenre: 80s-pop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-120
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..84
synth[triad] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 4+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 4+5+8 ~ 3+5+8 ~ ' 3+5+9 ~ ~ ~ |
synthVel     : | 5 . . . ' . . . . ' . . . . ' . . . . | 5 . . . ' . . . . ' . . . . ' . . . . | 5 . . . ' . . . . ' 6 . . . ' . . . . | 5 . . . ' . . . . ' . . . . ' 6 . . . | 5 . . . ' . . . . ' . . . . ' . . . . | 5 . . . ' . . . . ' . . . . ' . . . . | 5 . . . ' . . . . ' 6 . . . ' . . . . | 5 . . . ' . . . . ' 7 . 7 . ' 8 . . . |```
Bars 1, 2, 5, and 6 sustain a dark, calm whole-note analog verse pad; bar 3 swells softly to add9 on beat 3 (1 step); bar 4 adds a beat-4 turnaround re-articulation; bar 7 adds a beat-3 sus4 color (1 step); bar 8 opens into a bright poly-brass cadence into the chorus.

```pattern
style: synthPad
card: Pop/Synth/80s-pop
genre: Pop
subgenre: 80s-pop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-120
progression: | C | G | Am | F | C | G | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..88
synth[triad] : | 3+5+8 ~ ~ ~ ' ~ ~ 3+5+9 ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ 3+5+9 ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ 3+5+9 ~ ' ~ ~ 5+8+9 ~ ' 3+5+8 ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ 3+5+9 ~ ' ~ ~ ~ ~ ' 3+5+8 ~ 5+8+9 ~ | 3+5+8 ~ ~ ~ ' ~ ~ 3+5+9 ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ 3+5+9 ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ 4+5+8 ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ 3+5+9 ~ ' 3+5+9 ~ 5+8+9 ~ ' 5+8+9 ~ ~ ~ |
synthVel     : | 7 . . . ' . . 7 . ' . . . . ' 7 . . . | 7 . . . ' . . 7 . ' . . . . ' 7 . . . | 7 . . . ' . . 7 . ' . . 8 . ' 7 . . . | 7 . . . ' . . 7 . ' . . . . ' 7 . 8 . | 7 . . . ' . . 7 . ' . . . . ' 7 . . . | 7 . . . ' . . 7 . ' . . . . ' 7 . . . | 7 . . . ' . . 8 . ' . . . . ' 7 . . . | 7 . . . ' . . 7 . ' 8 . 8 . ' 9 . . . |```
Chorus8 lifts over verse8 with higher register, brighter poly-brass syncopated swells on the 'and' of 2 and beat 4, and higher dynamics; bar 3 adds a bright 'and'-of-3 lift (1 step), bar 4 adds an 'and'-of-4 push, bar 7 touches sus4 on the 'and' of 2 (1 step), and bar 8 climbs brassily into the next section.

## 3. dance-pop

```pattern
style: dance-pop
card: Pop/Synth/dance-pop
genre: Pop
subgenre: dance-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 55..88
synth[triad] : | . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+9 . ' . . 3+5+8 . |
synthVel     : | . . 8 . ' . . 7 . ' . . 8 . ' . . 7 . |
```
Punchy offbeat supersaw/pluck dance-pop chords bouncing cleanly between every four-on-the-floor kick hit.

```pattern
style: dance-pop
card: Pop/Synth/dance-pop
genre: Pop
subgenre: dance-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 55..88
synth[triad] : | . . 3+5+8 . ' . . 3+5+8 . ' . . 3+5+9 3+5+8 ' . . 5+8+9 . |
synthVel     : | . . 8 . ' . . 7 . ' . . 8 6 ' . . 8 . |
```
Varies verseCell1 in 2 steps: adds a crisp 16th-note pluck bounce on the 'a' of 3 and lifts the 'and' of 4.

```pattern
style: dance-pop
card: Pop/Synth/dance-pop
genre: Pop
subgenre: dance-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-126
register: MIDI 55..88
synth[triad] : | . . 3+5+8 . ' . . 3+5+8 . ' 3+5+9 . 5+8+9 . ' . . . . |
synthVel     : | . . 8 . ' . . 7 . ' 8 . 9 . ' . . . . |
```
Bounces on the offbeats in beats 1-2, fires two bright rising punches in beat 3, and drops silent on beat 4 before the drop.

## 4. synth-pop (Kantus id: `arpUp`)

```pattern
style: arpUp
card: Pop/Synth/synth-pop
genre: Pop
subgenre: synth-pop
part: verseCell1
same_as: Electronic/Synth/trance
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-124
register: MIDI 55..88
synth[mono] : | R 3 5 8 ' R 3 5 8 ' R 3 5 8 ' R 3 5 8 |
synthVel    : | 7 5 6 5 ' 7 5 6 5 ' 7 5 6 5 ' 7 5 6 5 |```
Clockwork ascending 16th-note synth-pop arpeggio cycling cleanly R-3-5-8 on every beat. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: arpUp
card: Pop/Synth/synth-pop
genre: Pop
subgenre: synth-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-124
register: MIDI 55..88
synth[mono] : | R 3 5 8 ' R 3 5 8 ' R 3 5 9 ' R 3 5 8 |
synthVel    : | 7 5 6 5 ' 7 5 6 5 ' 7 5 6 6 ' 7 5 6 5 |
```
Varies verseCell1 in 1 step: reaches up to the sparkling 9th on the 'a' of beat 3.

```pattern
style: arpUp
card: Pop/Synth/synth-pop
genre: Pop
subgenre: synth-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-124
register: MIDI 55..88
synth[mono] : | R 3 5 8 ' R 3 5 8 ' 3 5 8 9 ' 5 8 9 8 |
synthVel    : | 7 5 6 5 ' 7 5 6 5 ' 7 6 7 7 ' 8 7 8 7 |
```
Runs the ascending arp in beats 1-2, then climbs upward into the high 9th register across beats 3-4.

```pattern
style: arpUp
card: Pop/Synth/synth-pop
genre: Pop
subgenre: synth-pop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-120
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..84
synth[mono] : | R . 3 . ' 5 . 8 . ' R . 3 . ' 5 . 8 . | R . 3 . ' 5 . 8 . ' R . 3 . ' 5 . 8 . | R . 3 . ' 5 . 8 . ' R . 3 . ' 5 . 9 . | R . 3 . ' 5 . 8 . ' R . 3 . ' 5 8 9 8 | R . 3 . ' 5 . 8 . ' R . 3 . ' 5 . 8 . | R . 3 . ' 5 . 8 . ' R . 3 . ' 5 . 8 . | R . 3 . ' 5 . 9 . ' R . 3 . ' 5 . 8 . | R . 3 . ' 5 . 8 . ' R 3 5 8 ' 3 5 8 9 |
synthVel    : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 6 . | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 6 7 6 | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . 5 . | 6 . 5 . ' 6 . 6 . ' 6 . 5 . ' 6 . 5 . | 6 . 5 . ' 6 . 5 . ' 7 6 7 6 ' 7 7 8 8 |```
Bars 1, 2, 5, and 6 pulse an understated 8th-note ascending verse arpeggio; bar 3 brightens the final step to 9 (1 step); bar 4 doubles into a 1-beat 16th-note shimmer; bar 7 peaks on 9 on the 'and' of 2 (1 step); bar 8 switches to full ascending 16ths launching directly into the chorus.

```pattern
style: arpUp
card: Pop/Synth/synth-pop
genre: Pop
subgenre: synth-pop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-120
progression: | C | G | Am | F | C | G | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 60..91
synth[mono] : | R 3 5 8 ' R 3 5 8 ' R 3 5 8 ' R 3 5 8 | R 3 5 8 ' R 3 5 8 ' R 3 5 8 ' R 3 5 8 | R 3 5 8 ' R 3 5 8 ' R 3 5 9 ' R 3 5 8 | R 3 5 8 ' R 3 5 8 ' R 3 5 8 ' 3 5 8 9 | R 3 5 8 ' R 3 5 8 ' R 3 5 8 ' R 3 5 8 | R 3 5 8 ' R 3 5 8 ' R 3 5 8 ' R 3 5 8 | R 3 5 8 ' R 3 5 9 ' R 3 5 8 ' R 3 5 8 | R 3 5 8 ' R 3 5 8 ' 3 5 8 9 ' 5 8 9 8 |
synthVel    : | 7 5 6 5 ' 7 5 6 5 ' 7 5 6 5 ' 7 5 6 5 | 7 5 6 5 ' 7 5 6 5 ' 7 5 6 5 ' 7 5 6 5 | 7 5 6 5 ' 7 5 6 5 ' 7 5 6 6 ' 7 5 6 5 | 7 5 6 5 ' 7 5 6 5 ' 7 5 6 5 ' 7 6 7 8 | 7 5 6 5 ' 7 5 6 5 ' 7 5 6 5 ' 7 5 6 5 | 7 5 6 5 ' 7 5 6 5 ' 7 5 6 5 ' 7 5 6 5 | 7 5 6 5 ' 7 5 6 6 ' 7 5 6 5 ' 7 5 6 5 | 7 5 6 5 ' 7 5 6 5 ' 7 6 7 7 ' 8 7 8 8 |```
Chorus8 lifts over verse8 by doubling to full shimmering 16th-note ascending arpeggios an octave higher; bar 3 sparkles to 9 on the 'a' of 3 (1 step), bar 4 climbs on beat 4, bar 7 sparkles to 9 on the 'a' of 2 (1 step), and bar 8 rises cleanly across beats 3-4.

## 5. indie-pop

```pattern
style: indie-pop
card: Pop/Synth/indie-pop
genre: Pop
subgenre: indie-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-136
register: MIDI 57..88
synth[triad] : | R+3+5 . . . ' . . 3+5+8 . ' . . . . ' 3+5+9 . . . |
synthVel     : | 6 . . . ' . . 6 . ' . . . . ' 6 . . . |
```
Airy, playful vintage analog indie-pop synth chord plucks with generous open space.

```pattern
style: indie-pop
card: Pop/Synth/indie-pop
genre: Pop
subgenre: indie-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-136
register: MIDI 57..88
synth[triad] : | R+3+5 . . . ' . . 3+5+8 . ' . . 3+5+8 . ' 3+5+9 . . . |
synthVel     : | 6 . . . ' . . 6 . ' . . 5 . ' 6 . . . |
```
Varies verseCell1 in 1 step: adds a bouncy echo chord pluck on the 'and' of 3.

```pattern
style: indie-pop
card: Pop/Synth/indie-pop
genre: Pop
subgenre: indie-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 118-136
register: MIDI 57..88
synth[triad] : | R+3+5 . . . ' . . 3+5+8 . ' 3+5+8 . 3+5+9 . ' 5+8+9 . . . |
synthVel     : | 6 . . . ' . . 6 . ' 6 . 7 . ' 7 . . . |
```
Keeps the playful spacing in beats 1-2, then hops brightly upward across beats 3-4.

## 6. acoustic-pop (Kantus id: `simplePad`)

```pattern
style: simplePad
card: Pop/Synth/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
register: MIDI 52..79
synth[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 4 . . . ' . . . . ' . . . . ' . . . . |
```
Soft, unobtrusive whole-note warm open-fifth-with-octave pad adding gentle air underneath acoustic piano.

```pattern
style: simplePad
card: Pop/Synth/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
register: MIDI 52..79
synth[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 4 . . . ' . . . . ' 4 . . . ' . . . . |
```
Varies verseCell1 in 1 step: gently blooms a warm 9th overtone on beat 3.

```pattern
style: simplePad
card: Pop/Synth/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-112
register: MIDI 52..79
synth[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ |
synthVel     : | 4 . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Sustains softly in beats 1-2, then swells warmly into the next section across beats 3-4.

```pattern
style: simplePad
card: Pop/Synth/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-108
progression: | Am | F | C | G | Am | F | Dm7 | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 52..76
synth[cluster] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+9 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' ~ ~ ~ ~ | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ' R+5+9 ~ ~ ~ |
synthVel     : | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' 4 . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' 5 . . . | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' . . . . ' . . . . | 4 . . . ' . . . . ' 4 . . . ' . . . . | 4 . . . ' . . . . ' 5 . . . ' 5 . . . |```
Bars 1, 2, 5, and 6 hold a whisper-soft whole-note open fifth with octave; bar 3 blooms to add9 on beat 3 (1 step); bar 4 gently lifts on beat 4; bar 7 adds the octave on beat 3 (1 step); bar 8 swells softly through beats 3-4 into the chorus.

```pattern
style: simplePad
card: Pop/Synth/acoustic-pop
genre: Pop
subgenre: acoustic-pop
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-108
progression: | C | G | Am | F | C | G | F | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 55..81
synth[triad] : | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9 ~ ~ ~ ' ~ ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9 ~ ~ ~ ' ~ ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 5+8+9 ~ ~ ~ ' ~ ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9 ~ ~ ~ ' 5+8+9 ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9 ~ ~ ~ ' ~ ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9 ~ ~ ~ ' ~ ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ 3+5+9 ~ ' 3+5+9 ~ ~ ~ ' ~ ~ ~ ~ | 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+9 ~ ~ ~ ' 5+8+9 ~ 3+5+8 ~ |
synthVel     : | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 6 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' 6 . . . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 5 . . . ' . . . . | 5 . . . ' . . 5 . ' 5 . . . ' . . . . | 5 . . . ' . . . . ' 6 . . . ' 6 . 6 . |```
Chorus8 lifts over verse8 with warmer full-triad/add9 voicings, slightly higher register, and gentle half-note motion; bar 3 peaks to 5+8+9 on beat 3 (1 step), bar 4 lifts beat 4, bar 7 anticipates the add9 on the 'and' of 2 (1 step), and bar 8 swells gracefully into the next phrase.

## 7. power-ballad

```pattern
style: power-ballad
card: Pop/Synth/power-ballad
genre: Pop
subgenre: power-ballad
part: verseCell1
same_as: Pop/Synth/80s-pop
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 48..86
synth[triad] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 3+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
synthVel     : | 6 . . . ' . . . . ' 6 . . . ' . . . . |```
Wide, sweeping orchestral-analog power-ballad pad gliding smoothly in rich half-note harmonies. The main cell is shared as a generic comping or pad scaffold; the styles differ in tempo, articulation, voicing and section role.

```pattern
style: power-ballad
card: Pop/Synth/power-ballad
genre: Pop
subgenre: power-ballad
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 48..86
synth[triad] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 4+5+8 ~ ~ ~ ' 3+5+8 ~ ~ ~ |
synthVel     : | 6 . . . ' . . . . ' 7 . . . ' 6 . . . |
```
Varies verseCell1 in 2 steps: swells emotionally to sus4 on beat 3 and resolves onto beat 4.

```pattern
style: power-ballad
card: Pop/Synth/power-ballad
genre: Pop
subgenre: power-ballad
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 68-78
register: MIDI 48..86
synth[triad] : | R+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' 4+5+8 ~ ~ ~ ' 3+5+9 ~ 5+8+9 ~ |
synthVel     : | 6 . . . ' . . . . ' 7 . . . ' 8 . 8 . |
```
Sustains richly through beat 2, then swells upward across beats 3-4 into the stadium chorus crash.

## 8. k-pop

```pattern
style: k-pop
card: Pop/Synth/k-pop
genre: Pop
subgenre: k-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 55..91
synth[triad] : | 3+5+9 . . . ' . . . 3+5+9 ' . . 5+9+13 . ' . . . . |
synthVel     : | 8 . . . ' . . . 7 ' . . 8 . ' . . . . |
```
Razor-sharp K-pop poly-brass/pluck stabs locking to beat 1, the 'a' of 2, and 'and' of 3 with clean silence on beat 4.

```pattern
style: k-pop
card: Pop/Synth/k-pop
genre: Pop
subgenre: k-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 55..91
synth[triad] : | 3+5+9 . . . ' . . . 3+5+9 ' . . 5+9+13 3+5+9 ' . . . . |
synthVel     : | 8 . . . ' . . . 7 ' . . 8 7 ' . . . . |
```
Varies verseCell1 in 1 step: adds a snappy 16th-note double stab on the 'a' of 3.

```pattern
style: k-pop
card: Pop/Synth/k-pop
genre: Pop
subgenre: k-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 108-124
register: MIDI 55..91
synth[triad] : | 3+5+9 . . . ' . . . 3+5+9 ' 3+5+9 . 5+9+13 . ' . . . . |
synthVel     : | 8 . . . ' . . . 7 ' 8 . 9 . ' . . . . |
```
Hits crisp syncopated punches through beat 3 and cuts completely silent on beat 4 for the choreographed chorus drop.

## 9. j-pop

```pattern
style: j-pop
card: Pop/Synth/j-pop
genre: Pop
subgenre: j-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 60..93
synth[mono] : | 8 . 5 . ' 9 . 8 . ' 5 . 3 . ' 8 . 9 . |
synthVel    : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 . 7 . |
```
Sparkling high-register crystalline J-pop 8th-note bell/arp figure dancing briskly over bright piano.

```pattern
style: j-pop
card: Pop/Synth/j-pop
genre: Pop
subgenre: j-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 60..93
synth[mono] : | 8 . 5 . ' 9 . 8 . ' 5 . 3 . ' 8 9 8 . |
synthVel    : | 7 . 6 . ' 7 . 6 . ' 7 . 6 . ' 7 7 8 . |
```
Varies verseCell1 in 2 steps: adds a sparkling 16th-note ornament on beat 4.

```pattern
style: j-pop
card: Pop/Synth/j-pop
genre: Pop
subgenre: j-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 132-168
register: MIDI 60..93
synth[mono] : | 8 . 5 . ' 9 . 8 . ' 3 5 8 9 ' 8 . . . |
synthVel    : | 7 . 6 . ' 7 . 6 . ' 7 7 8 8 ' 9 . . . |
```
Dances briskly in beats 1-2, shoots up a sparkling 16th-note run on beat 3, and nails a crisp beat-4 B-Melo/Sabi accent.

## 10. city-pop

```pattern
style: city-pop
card: Pop/Synth/city-pop
genre: Pop
subgenre: city-pop
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
register: MIDI 55..88
synth[triad] : | 3+7+9 ~ ~ ~ ' ~ ~ 5+9+13 . ' . . . . ' 5+9+13 . . . |
synthVel     : | 6 . . . ' . . 7 . ' . . . . ' 7 . . . |
```
Glossy Tokyo Jupiter-8 style city-pop synth combining a warm extended pad swell on beat 1 with crisp poly-brass answers on the 'and' of 2 and beat 4.

```pattern
style: city-pop
card: Pop/Synth/city-pop
genre: Pop
subgenre: city-pop
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
register: MIDI 55..88
synth[triad] : | 3+7+9 ~ ~ ~ ' ~ ~ 5+9+13 . ' . . 5+9+11 . ' 5+9+13 . . . |
synthVel     : | 6 . . . ' . . 7 . ' . . 6 . ' 7 . . . |
```
Varies verseCell1 in 1 step: adds a breezy 11th poly-brass grace hit on the 'and' of 3.

```pattern
style: city-pop
card: Pop/Synth/city-pop
genre: Pop
subgenre: city-pop
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
register: MIDI 55..88
synth[triad] : | 3+7+9 ~ ~ ~ ' ~ ~ 5+9+13 . ' 5+9+11 . 5+9+13 . ' 5+9+13 ~ . . |
synthVel     : | 6 . . . ' . . 7 . ' 7 . 8 . ' 8 . . . |
```
Holds the breezy AOR groove in beats 1-2, then plays a glossy 2-beat poly-brass fanfare into the chorus.
