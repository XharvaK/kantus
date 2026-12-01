# MENA / Voices: Pattern Figures

Structure-only backing-vocal and chorus figures for all ten MENA styles. Each block is one `voices[...]` lane plus its velocity lane, one token per step, `'` between groups and `|` between bars. Every held note is written as `~`, and every attack has a velocity token. Voicings are chord-relative: `3` is the chord's own third, `b7` its minor seventh, and the labels say how many voices actually sound. `[triad]` is a three-part answer, `[cluster]` a four-note group, `[unison+12]` a male chorus in octaves, `[mono]` a single unison line. The syllable colours in the cards are described in words; no audio or note data is shipped.

## 1. maqsum

```pattern
style: maqsum
card: MENA/Voices/maqsum
genre: MENA
subgenre: maqsum
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
register: MIDI 48..77
voices[triad] : | . . . . ' . . . . ' . . . . ' R+3+5 ~ ~ ~ |
voicesVel     : | . . . . ' . . . . ' . . . . ' 5 . . . |
```
Three backing voices answer only at the end of the vocal line: a root, third and fifth on beat 4, held to the bar line on an open "ah". Beats 1 to 3 are silent so the lead is never covered.

```pattern
style: maqsum
card: MENA/Voices/maqsum
genre: MENA
subgenre: maqsum
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
register: MIDI 48..77
voices[triad] : | . . . . ' . . . . ' . . R+3+5 . ' ~ ~ ~ ~ |
voicesVel     : | . . . . ' . . . . ' . . 5 . ' . . . . |
```
Varies verseCell1 in two steps: the answer starts on the 'and' of 3 and holds through beat 4, giving the trio a longer tail under the last word.

```pattern
style: maqsum
card: MENA/Voices/maqsum
genre: MENA
subgenre: maqsum
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-124
register: MIDI 48..77
voices[triad] : | . . . . ' . . . . ' 3+5+8 ~ ~ ~ ' R+3+5 ~ ~ ~ |
voicesVel     : | . . . . ' . . . . ' 5 . . . ' 5 . . . |
```
Beats 1 and 2 stay open. Beat 3 answers with a third, fifth and octave and beat 4 resolves to root, third and fifth, the two-chord "ya leil" turn back into the verse.

```pattern
style: maqsum
card: MENA/Voices/maqsum
genre: MENA
subgenre: maqsum
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
progression: | Dm | Dm | Bb | C | Dm | Dm | Gm | A |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 48..77
voices[triad] : | . . . . ' . . . . ' . . . . ' R+3+5 ~ ~ ~ | . . . . ' . . . . ' . . . . ' R+3+5 ~ ~ ~ | . . . . ' . . . . ' . . R+3+5 . ' ~ ~ ~ ~ | . . . . ' . . . . ' . . . . ' ~ 3+5+8 ~ R+3+5 | . . . . ' . . . . ' . . . . ' R+3+5 ~ ~ ~ | . . . . ' . . . . ' . . . . ' R+3+5 ~ ~ ~ | . . . . ' . . . . ' . . R+3+5 . ' R+3+5 ~ ~ ~ | . . . . ' . . . . ' R+3+5 ~ 3+5+8 ~ ' R+3+5 ~ 3+5+8 ~ |
voicesVel     : | . . . . ' . . . . ' . . . . ' 5 . . . | . . . . ' . . . . ' . . . . ' 5 . . . | . . . . ' . . . . ' . . 5 . ' . . . . | . . . . ' . . . . ' . . . . ' . 5 . 6 | . . . . ' . . . . ' . . . . ' 5 . . . | . . . . ' . . . . ' . . . . ' 5 . . . | . . . . ' . . . . ' . . 5 . ' 5 . . . | . . . . ' . . . . ' 6 . 5 . ' 6 . 5 . |
```
Bars 1, 2, 5 and 6 are the three-part answer on beat 4. Bar 3 starts the answer on the 'and' of 3 and lets the beat-4 attack go (2 steps). Bar 4 changes its last group only: the beat-4 attack becomes a rest, a third, fifth and octave lands on the 'e' of 4 and the tonic triad returns on the 'a' of 4 (3 steps). Bar 7 adds a second answer on the 'and' of 3 above the beat-4 chord (1 step). Bar 8 answers on beat 3, the 'e', 'and' and 'a' of 3, and again on the 'and' of 4 (5 steps).

```pattern
style: maqsum
card: MENA/Voices/maqsum
genre: MENA
subgenre: maqsum
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 102-116
progression: | Dm | Bb | C | Dm | Dm | Bb | C | Dm |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 50..79
voices[triad] : | . . . . ' . . . . ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ | . . . . ' . . . . ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ | . . . . ' . . . . ' R+5+8 ~ ~ ~ ' R+5+8 ~ 3+5+8 ~ | . . . . ' . . . . ' R+5+8 ~ ~ ~ ' ~ R+5+8 ~ 3+5+8 | . . . . ' . . . . ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ | . . . . ' . . . . ' R+5+8 ~ ~ ~ ' R+5+8 ~ ~ ~ | . . . . ' . . . . ' R+5+8 ~ R+3+8 ~ ' R+5+8 ~ ~ ~ | . . . . ' . . . . ' R+5+8 3+5+8 3+5+8 ~ ' R+5+8 3+5+8 5+8+3 ~ |
voicesVel     : | . . . . ' . . . . ' 6 . . . ' 6 . . . | . . . . ' . . . . ' 6 . . . ' 6 . . . | . . . . ' . . . . ' 6 . . . ' 6 . 5 . | . . . . ' . . . . ' 6 . . . ' . 6 . 5 | . . . . ' . . . . ' 6 . . . ' 6 . . . | . . . . ' . . . . ' 6 . . . ' 6 . . . | . . . . ' . . . . ' 6 . 5 . ' 6 . . . | . . . . ' . . . . ' 6 5 5 . ' 6 5 5 . |
```
The chorus answers twice a bar, on beat 3 and beat 4, with the top voice on the octave. Bars 1, 2, 5 and 6 are the anchor. Bar 3 adds a third, fifth and octave on the 'and' of 4 (1 step). Bar 4 takes the beat-4 attack out, answers with root, fifth and octave on the 'e' of 4 and closes with a fifth, octave and third on the 'a' of 4 (3 steps). Bar 7 inserts a root, third and octave on the 'and' of 3 (1 step). Bar 8 answers with the third, fifth and octave on the 'e' and 'and' of 3 and again on the 'e' of 4, then a fifth, octave and third on the 'and' of 4 (4 steps), and the whole answer is louder than the verse.

## 2. baladi

```pattern
style: baladi
card: MENA/Voices/baladi
genre: MENA
subgenre: baladi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 43..72
voices[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' 3+5+8+b7 ~ ~ ~ |
voicesVel       : | 5 . . . ' . . . . ' . . . . ' 5 . . . |
```
A low four-voice group: root, third, fifth and octave on beat 1 held through the first half, then a third, fifth, octave and flat seventh on beat 4. The second answer leans into the doubled dum and is the group's signature.

```pattern
style: baladi
card: MENA/Voices/baladi
genre: MENA
subgenre: baladi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 43..72
voices[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' ~ 3+5+8+b7 ~ ~ |
voicesVel       : | 5 . . . ' . . . . ' . . . . ' . 5 . . |
```
Varies verseCell1 in two steps: the beat-4 answer moves to the 'e' of 4, so the group lands late against the darbuka and leaves the 'a' of 4 open for the lead.

```pattern
style: baladi
card: MENA/Voices/baladi
genre: MENA
subgenre: baladi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 84-116
register: MIDI 43..72
voices[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' . . . . ' 4+5+8+b7 ~ ~ ~ |
voicesVel       : | 5 . . . ' . . . . ' . . . . ' 5 . . . |
```
Beats 1 to 3 keep the low tonic. Beat 4 answers with a fourth, fifth, octave and flat seventh, an open suspension that hangs over the final dum before the next verse.

## 3. saidi

```pattern
style: saidi
card: MENA/Voices/saidi
genre: MENA
subgenre: saidi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 48..72
voices[unison+12] : | . . . . ' . . R+8 . ' R+8 . . . ' . . . . |
voicesVel         : | . . . . ' . . 6 . ' 6 . . . ' . . . . |
```
A male chorus in octaves answers on the middle dum pair alone: root and octave on the 'and' of 2 and again on beat 3, the tahtib shout answered by the line of men. Nothing else sounds.

```pattern
style: saidi
card: MENA/Voices/saidi
genre: MENA
subgenre: saidi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 48..72
voices[unison+12] : | . . . . ' . . R+8 . ' R+8 . . . ' . . R+8 . |
voicesVel         : | . . . . ' . . 6 . ' 6 . . . ' . . 6 . |
```
Varies verseCell1 in one step: a third shout on the 'and' of 4 doubles the drum pickup and carries the answer into the next bar.

```pattern
style: saidi
card: MENA/Voices/saidi
genre: MENA
subgenre: saidi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 48..72
voices[unison+12] : | . . . . ' . . R+8 . ' R+8 . . . ' . . R . |
voicesVel         : | . . . . ' . . 6 . ' 6 . . . ' . . 5 . |
```
The middle pair is answered as before. On the 'and' of 4 the chorus drops the octave and lands on the root alone, a low shout that closes the tahtib call.

## 4. malfuf

```pattern
style: malfuf
card: MENA/Voices/malfuf
genre: MENA
subgenre: malfuf
part: verseCell1
meter: 2/4
grouping: 3+3+2
grid: 16th
tempo: 112-148
register: MIDI 48..74
voices[triad] : | . . . ' R+3+5 . . ' 3+5+8 . |
voicesVel     : | . . . ' 6 . . ' 5 . |
```
A three-part "hey" on the two teks, with the last two sixteenths empty. The group answers the drum's strokes rather than the bar line, and the vowels are short and closed.

```pattern
style: malfuf
card: MENA/Voices/malfuf
genre: MENA
subgenre: malfuf
part: verseCell2
meter: 2/4
grouping: 3+3+2
grid: 16th
tempo: 112-148
register: MIDI 48..74
voices[triad] : | R+3+5 . . ' . . . ' 3+5+8 . |
voicesVel     : | 6 . . ' . . . ' 5 . |
```
Varies verseCell1 in two steps: the first answer moves from the first tek back to the dum, so the group starts the cycle with the drum instead of answering it.

```pattern
style: malfuf
card: MENA/Voices/malfuf
genre: MENA
subgenre: malfuf
part: turnaround
meter: 2/4
grouping: 3+3+2
grid: 16th
tempo: 112-148
register: MIDI 48..74
voices[triad] : | R+3+5 . . ' 3+5+8 . . ' R+3+5 . |
voicesVel     : | 6 . . ' 5 . . ' 6 . |
```
In 2/4 the turnaround fills the whole bar: the group answers the dum, then the first tek, then returns to the tonic triad on the last stroke before the next cycle.

## 5. ayoub

```pattern
style: ayoub
card: MENA/Voices/ayoub
genre: MENA
subgenre: ayoub
part: verseCell1
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-144
register: MIDI 48..72
voices[unison+12] : | R+8 ~ ~ ~ ' 5 ~ ~ ~ |
voicesVel         : | 6 . . . ' 5 . . . |
```
The response is a two-note chant in octaves: root on the first dum, fifth on the second, each held through the beat. The loop repeats until the chant leader changes the line.

```pattern
style: ayoub
card: MENA/Voices/ayoub
genre: MENA
subgenre: ayoub
part: verseCell2
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-144
register: MIDI 48..72
voices[unison+12] : | R+8 ~ ~ ~ ' 4 ~ ~ ~ |
voicesVel         : | 6 . . . ' 5 . . . |
```
Varies verseCell1 in one step: the second answer falls to the fourth instead of the fifth, a darker response for the middle of a long chant.

```pattern
style: ayoub
card: MENA/Voices/ayoub
genre: MENA
subgenre: ayoub
part: turnaround
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 104-144
register: MIDI 48..72
voices[unison+12] : | R+8 ~ ~ ~ ' 4 ~ 5 ~ |
voicesVel         : | 6 . . . ' 5 . 5 . |
```
In 2/4 the turnaround takes the whole second beat: the fourth on beat 2 and the fifth on the 'and' of 2, a two-step lift back into the chant.

## 6. masmoudi

```pattern
style: masmoudi
card: MENA/Voices/masmoudi
genre: MENA
subgenre: masmoudi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-108
register: MIDI 45..72
voices[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel       : | 5 . . . ' . . . . ' . . . . ' . . . . |
```
One four-note chord on beat 1, held for the whole bar under the tarab voice. The group does not answer inside the vocal line; it is a sustained bed that moves when the harmony moves.

```pattern
style: masmoudi
card: MENA/Voices/masmoudi
genre: MENA
subgenre: masmoudi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-108
register: MIDI 45..72
voices[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel       : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
Varies verseCell1 in one step: the chord re-attacks on beat 3, a small swell for a long vocal phrase that needs air in the middle of the bar.

```pattern
style: masmoudi
card: MENA/Voices/masmoudi
genre: MENA
subgenre: masmoudi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 76-108
register: MIDI 45..72
voices[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' b7+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ |
voicesVel       : | 5 . . . ' . . . . ' 5 . . . ' . . . . |
```
Beats 1 and 2 hold the tonic chord. Beat 3 moves to a flat seventh cluster and holds to the bar line, the suspension that sets up the final cadence.

## 7. chaabi

```pattern
style: chaabi
card: MENA/Voices/chaabi
genre: MENA
subgenre: chaabi
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-128
register: MIDI 48..74
voices[mono] : | R . 2 . ' 3 . 2 . ' R . . . ' 4 . 3 . |
voicesVel    : | 6 . 5 . ' 6 . 5 . ' 6 . . . ' 5 . 5 . |
```
A single unison group line, not a chord: tonic, second, third and back, with short syllables on the offbeats. The group sings the refrain with the lead an octave below, so the line stays a shout rather than a harmony.

```pattern
style: chaabi
card: MENA/Voices/chaabi
genre: MENA
subgenre: chaabi
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-128
register: MIDI 48..74
voices[mono] : | R . 2 . ' 3 . 2 . ' R . . . ' 3 . 2 . |
voicesVel    : | 6 . 5 . ' 6 . 5 . ' 6 . . . ' 5 . 5 . |
```
Varies verseCell1 in two steps: the last two notes fall to the third and second instead of rising to the fourth and third, closing the refrain rather than pushing it on.

```pattern
style: chaabi
card: MENA/Voices/chaabi
genre: MENA
subgenre: chaabi
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 92-128
register: MIDI 48..74
voices[mono] : | R . 2 . ' 3 . 4 . ' 3 . 2 . ' R . . . |
voicesVel    : | 6 . 5 . ' 6 . 5 . ' 6 . 5 . ' 6 . . . |
```
Beats 1 and 2 keep the refrain shape. Beats 3 and 4 climb to the fourth and walk back down through the third and second to the tonic, the group's turn into the next verse.

## 8. khaleeji

```pattern
style: khaleeji
card: MENA/Voices/khaleeji
genre: MENA
subgenre: khaleeji
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 80-126
register: MIDI 50..77
voices[triad] : | R+3+5 ~ ~ ~ ~ ~ ' ~ ~ R+3+5 ~ ~ ~ |
voicesVel     : | 5 . . . . . ' . . 5 . . . |
```
The sawt group answers on the first dum and again on the second eighth of the second group, a three-part chord each time. The long holds leave the claps and the oud visible between the answers.

```pattern
style: khaleeji
card: MENA/Voices/khaleeji
genre: MENA
subgenre: khaleeji
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 80-126
register: MIDI 50..77
voices[triad] : | R+3+5 ~ ~ ~ ~ ~ ' R+3+5 ~ ~ ~ ~ ~ |
voicesVel     : | 5 . . . . . ' 5 . . . . . |
```
Varies verseCell1 in two steps: the second answer moves from the second eighth to the first, so both groups start with the chord and the group marks the two dums.

```pattern
style: khaleeji
card: MENA/Voices/khaleeji
genre: MENA
subgenre: khaleeji
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 80-126
register: MIDI 50..77
voices[triad] : | R+3+5 ~ ~ ~ ~ ~ ' R+5+8 ~ ~ ~ ~ ~ |
voicesVel     : | 5 . . . . . ' 5 . . . . . |
```
The first group keeps root, third and fifth; the second answers with root, fifth and octave, a brighter chord for the tawshih close.

## 9. rai

```pattern
style: rai
card: MENA/Voices/rai
genre: MENA
subgenre: rai
part: verseCell1
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 48..74
voices[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ ~ ~ ' R+3+5 ~ ~ ~ |
voicesVel       : | 5 . . . ' . . . . ' . . . . ' 5 . . . |
```
A four-note "ah" bed on beat 1 and a shorter three-note answer on beat 4. The group stays behind the lead and leaves the midrange to the accordion, so the pad thickens the chorus without becoming a countermelody.

```pattern
style: rai
card: MENA/Voices/rai
genre: MENA
subgenre: rai
part: verseCell2
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 48..74
voices[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ R+3+5 ~ ' ~ ~ ~ ~ |
voicesVel       : | 5 . . . ' . . . . ' . . 5 . ' . . . . |
```
Varies verseCell1 in two steps: the answer moves from beat 4 to the 'and' of 3, so the group lands ahead of the backbeat and leaves beat 4 to the lead.

```pattern
style: rai
card: MENA/Voices/rai
genre: MENA
subgenre: rai
part: turnaround
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-136
register: MIDI 48..74
voices[cluster] : | R+3+5+8 ~ ~ ~ ' ~ ~ ~ ~ ' ~ ~ R+5+8 ~ ' ~ ~ ~ ~ |
voicesVel       : | 5 . . . ' . . . . ' . . 5 . ' . . . . |
```
Beats 1 and 2 keep the "ah" bed. The 'and' of 3 answers with root, fifth and octave, a brighter chord that cuts through the bendir before the final chorus.

## 10. dabke

```pattern
style: dabke
card: MENA/Voices/dabke
genre: MENA
subgenre: dabke
part: verseCell1
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 112-146
register: MIDI 48..72
voices[unison+12] : | R+8 ~ . . . . ' 4+8 ~ . . . . |
voicesVel         : | 6 . . . . . ' 5 . . . . . |
```
A group shout in octaves on the first dum of each group: tonic in the first, fourth in the second. The vowels are open and short, and the group stops before the next stroke.

```pattern
style: dabke
card: MENA/Voices/dabke
genre: MENA
subgenre: dabke
part: verseCell2
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 112-146
register: MIDI 48..72
voices[unison+12] : | R+8 ~ . . . . ' 5+8 ~ . . . . |
voicesVel         : | 6 . . . . . ' 5 . . . . . |
```
Varies verseCell1 in one step: the second shout rises from the fourth to the fifth, so the answer pushes up into the next stomp.

```pattern
style: dabke
card: MENA/Voices/dabke
genre: MENA
subgenre: dabke
part: turnaround
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 112-146
register: MIDI 48..72
voices[unison+12] : | R+8 ~ . . . . ' 5+8 ~ 4+8 . 3+8 . |
voicesVel         : | 6 . . . . . ' 5 . 5 . 5 . |
```
The first group keeps the tonic shout. The second turns down through the fifth, fourth and third with three short strokes, the call that hands the line back to the dancers.
