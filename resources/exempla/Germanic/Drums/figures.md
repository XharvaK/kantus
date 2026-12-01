# Germanic / Drums: Pattern Figures

Structure-only idiomatic drum figures for the five Germanic styles. Real timing and velocity curves are measured separately from real-player recordings (see `_datasets/`; no dataset covers Germanic yet).

```pattern
style: waltz
card: Germanic/Drums/waltz
genre: Germanic
subgenre: waltz
part: grooveA
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-168
kick            : | 8...'....'.... |
snare           : | ....'7...'6... |
hatClosed       : | 5...'4...'4... |
```
One bar of German dance waltz: kick on beat 1, snare on beats 2 and 3 with the second beat slightly stronger, closed hat on each quarter. The bass and the chord change under beats 1 and 2, so the drummer owns only the pulse and the two afterbeats.

```pattern
style: waltz
card: Germanic/Drums/waltz
genre: Germanic
subgenre: waltz
part: grooveB
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-168
kick            : | 8...'....'..6. |
snare           : | ....'7...'6... |
hatClosed       : | 5...'4...'4... |
```
Varies grooveA in 1 step: adds a soft kick on the 'and' of 3, the small push into the next bar. Beats 1, 2 and 3 keep their original weights.

```pattern
style: waltz
card: Germanic/Drums/waltz
genre: Germanic
subgenre: waltz
part: fill1Bar
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-168
kick            : | 8...'....'.... |9|
snare           : | ....'7...'6.78 |.|
tomHigh         : | ....'....'..7. |.|
hatClosed       : | 5...'4...'.... |.|
crash           : | ....'....'.... |9|
```
Keeps the kick and the beat-2 snare, then answers in beat 3 with a snare and high-tom pickup; the hats stop at beat 2 and the bar lands on kick plus crash.

```pattern
style: waltz
card: Germanic/Drums/waltz
genre: Germanic
subgenre: waltz
part: verse8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 138-158
progression: | G | C | D | G | Em | C | D | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash           : | 9...'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... |
kick            : | 8...'....'.... | 8...'....'.... | 8...'..6.'.... | 8...'....'.... | 8...'....'.... | 8...'....'.... | 8...'....'..6. | 8...'..6.'.... |
snare           : | ....'7...'6... | ....'7...'6... | ....'7...'6... | ....'7...'6.78 | ....'7...'6... | ....'7...'6... | ....'7...'6... | ....'7...'7.89 |
hatClosed       : | 5...'4...'4... | 5...'4...'4... | 5...'4...'4.4. | 5...'4...'.... | 5...'4...'4... | 5...'4...'4... | 5...'4...'4... | 5...'4...'.... |
tomHigh         : | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'..7. | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.7.. |
tomMid          : | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'..8. |
tomLow          : | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'...9 |
```
Bars 1, 2, 5 and 6 hold the anchor, with a crash on bar 1; bar 3 adds a kick on the 'and' of 2 and a hat lift on the 'and' of 3 (2 steps); bar 4 puts a snare and high-tom pickup in its last beat (3 steps); bar 7 adds a kick on the 'and' of 3 (1 step); bar 8 opens into a four-step snare and tom fill across beat 3 into the next section.

```pattern
style: waltz
card: Germanic/Drums/waltz
genre: Germanic
subgenre: waltz
part: chorus8
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 140-160
progression: | C | G | D | Em | C | G | D | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash           : | 9...'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... |
kick            : | 9...'....'.... | 9...'....'.... | 9...'..7.'.... | 9...'....'.... | 9...'....'.... | 9...'....'.... | 9...'....'..7. | 9...'..7.'.... |
snare           : | ....'9...'8... | ....'9...'8... | ....'9...'8... | ....'9...'8.89 | ....'9...'8... | ....'9...'8... | ....'9...'8... | ....'9...'9.99 |
hatClosed       : | 5.4.'5.4.'5.4. | 5.4.'5.4.'5.4. | 5.4.'5.4.'5... | 5.4.'5.4.'.... | 5.4.'5.4.'5.4. | 5.4.'5.4.'5.4. | 5.5.'5.4.'5.4. | 5.4.'5.4.'.... |
hatOpen         : | ....'....'.... | ....'....'.... | ....'....'..6. | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... |
tomHigh         : | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'..7. | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.8.. |
tomMid          : | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'..7. |
tomLow          : | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'.... | ....'....'...8 |
```
Chorus8 lifts over verse8 with a bar-1 crash, a harder kick and snare, and 8th-note hats instead of quarters; bar 3 adds a kick on the 'and' of 2 and an open hat on the 'and' of 3 (2 steps); bar 4 puts a snare and high-tom fill in its last beat (3 steps); bar 7 accents the second hat and adds a kick on the 'and' of 3 (2 steps); bar 8 runs a five-step snare and tom fill across beat 3, landing on the next downbeat.

```pattern
style: landler
card: Germanic/Drums/landler
genre: Germanic
subgenre: landler
part: grooveA
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 76-104
kick            : | 8...'....'.... | 8...'....'..5. |
sideStick       : | ....'5...'.... | ....'5...'.... |
snare           : | ....'....'6... | ....'....'6.4. |
hatClosed       : | 5...'....'.... | 5...'....'.... |
hatPedal        : | ....'4...'.... | ....'4...'.... |
```
The two-bar Landler phrase: kick on beat 1, a soft short side stick on beat 2, a ringing snare on beat 3, closed hat on beat 1 and hi-hat foot on beat 2. Bar 2 adds a kick and a soft snare on the 'and' of 3 as the pickup into the repeat. Beat 1 is the only accent; beat 2 is clipped, not pushed early.

```pattern
style: landler
card: Germanic/Drums/landler
genre: Germanic
subgenre: landler
part: grooveB
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 76-104
kick            : | 8...'..6.'.... | 8...'....'..5. |
sideStick       : | ....'6...'.... | ....'5...'.... |
snare           : | ....'....'6... | ....'....'6.4. |
hatClosed       : | 5...'....'.... | 5...'....'.... |
hatPedal        : | ....'4...'.... | ....'4...'.... |
```
Varies bar 1 in 2 steps: a kick on the 'and' of 2 and a slightly firmer side stick on beat 2; bar 2 keeps the pickup, so the phrase still answers itself.

```pattern
style: landler
card: Germanic/Drums/landler
genre: Germanic
subgenre: landler
part: fill1Bar
meter: 3/4
grouping: 4+4+4
grid: 16th
tempo: 76-104
kick            : | 8...'....'.... |9|
sideStick       : | ....'5...'.... |.|
snare           : | ....'....'6.67 |.|
tomHigh         : | ....'....'..7. |.|
hatClosed       : | 5...'....'.... |.|
hatPedal        : | ....'4...'.... |.|
crash           : | ....'....'.... |9|
```
Holds the Landler frame through beat 2, then answers in beat 3 with a snare and high tom; the bar lands on kick plus crash, and the fill stays inside the last beat.

```pattern
style: polka
card: Germanic/Drums/polka
genre: Germanic
subgenre: polka
part: grooveA
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-152
kick            : | 8...'.... |
snare           : | ....'7... |
hatClosed       : | 5.3.'5.3. |
```
One bar of folk polka: kick on beat 1, snare on beat 2, closed hats on the 8th notes. The kick is the bass root and the snare is the chord; the offbeat hats keep the two-beat bounce moving.

```pattern
style: polka
card: Germanic/Drums/polka
genre: Germanic
subgenre: polka
part: grooveB
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-152
kick            : | 8...'..6. |
snare           : | ....'7... |
hatClosed       : | 5.3.'5.3. |
```
Varies grooveA in 1 step: adds a kick on the 'and' of 2, the pickup that leads into the next bar.

```pattern
style: polka
card: Germanic/Drums/polka
genre: Germanic
subgenre: polka
part: fill1Bar
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 116-152
kick            : | 8...'.... |9|
snare           : | ....'7.89 |.|
tomHigh         : | ....'.6.. |.|
hatClosed       : | 5.3.'.... |.|
crash           : | ....'.... |9|
```
Keeps the kick and the beat-2 snare, then fills the last group with snare and high tom; the hats stop after beat 1 and the bar lands on kick plus crash.

```pattern
style: zwiefacher
card: Germanic/Drums/zwiefacher
genre: Germanic
subgenre: zwiefacher
part: grooveA
meter: 3/4+2/4
grouping: 4+4+4+4+4
grid: 16th
tempo: 116-144
kick            : | 8...'....'....'8...'.... |
snare           : | ....'6...'6...'....'7... |
hatClosed       : | 5...'4...'4...'5.4.'5.4. |
```
One 20-step cycle: the first 12 steps are a 3/4 waltz bar (kick on 1, snare on 2 and 3), the last 8 are a 2/4 polka bar (kick on 1, snare on 2). Each pattern bar is one 3/4+2/4 pair, and the dance alternates them; the drummer keeps the hats running through the switch instead of filling across it.

```pattern
style: zwiefacher
card: Germanic/Drums/zwiefacher
genre: Germanic
subgenre: zwiefacher
part: grooveB
meter: 3/4+2/4
grouping: 4+4+4+4+4
grid: 16th
tempo: 116-144
kick            : | 8...'....'....'8...'..6. |
snare           : | ....'6...'6...'....'7... |
hatClosed       : | 5...'4...'4...'5.4.'5.4. |
```
Varies grooveA in 1 step: adds a kick on the 'and' of 2 inside the 2/4 bar, which leans back into the next 3/4 bar. Each pattern bar is one 3/4+2/4 pair, and the dance alternates them.

```pattern
style: zwiefacher
card: Germanic/Drums/zwiefacher
genre: Germanic
subgenre: zwiefacher
part: fill1Bar
meter: 3/4+2/4
grouping: 4+4+4+4+4
grid: 16th
tempo: 116-144
kick            : | 8...'....'....'8...'.... |9|
snare           : | ....'6...'6...'....'7.89 |.|
tomMid          : | ....'....'....'....'.6.. |.|
hatClosed       : | 5...'4...'4...'5.4.'.... |.|
crash           : | ....'....'....'....'.... |9|
```
Keeps the 3/4 bar and the 2/4 downbeat, then fills the last group of the 2/4 bar with snare and mid tom; the cycle lands on kick plus crash. Each pattern bar is one 3/4+2/4 pair, and the dance alternates them.

```pattern
style: marsch
card: Germanic/Drums/marsch
genre: Germanic
subgenre: marsch
part: grooveA
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-120
kick            : | 8...'7... |
snare           : | ....'6... |
hatClosed       : | 5...'5... |
```
One bar of march: kick and bass drum on both beats, snare on beat 2, closed hat on both quarters. The two downbeats are even and the snare only decorates the second one, which is what separates the march from the polka bounce.

```pattern
style: marsch
card: Germanic/Drums/marsch
genre: Germanic
subgenre: marsch
part: grooveB
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-120
kick            : | 8...'7... |
snare           : | ....'6..3 |
hatClosed       : | 5...'5... |
```
Varies grooveA in 1 step: adds a ghosted snare on the 'a' of 2, the usual rudimental decoration before the next downbeat.

```pattern
style: marsch
card: Germanic/Drums/marsch
genre: Germanic
subgenre: marsch
part: fill1Bar
meter: 2/4
grouping: 4+4
grid: 16th
tempo: 96-120
kick            : | 8...'7... |9|
snare           : | ....'5.78 |.|
tomLow          : | ....'.6.. |.|
hatClosed       : | 5...'.... |.|
crash           : | ....'.... |9|
```
Keeps both bass-drum downbeats, then plays a short snare and floor-tom roll inside beat 2; the bar lands on kick plus crash.
