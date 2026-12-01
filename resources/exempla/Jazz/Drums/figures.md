# Jazz / Drums: Pattern Figures

Structure-only idiomatic drum figures for all fourteen Jazz styles. In the swing styles the ride carries the time and the hi-hat foot marks 2 and 4, written on the `hatPedal` lane; the straight and fusion styles use the ride or closed hats as noted. Real timing and velocity curves are measured separately from real-player recordings (see `_datasets/`).

## 1. swing (Kantus id: `jazz`)

```pattern
style: jazz
card: Jazz/Drums/swing
genre: Jazz
subgenre: swing
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
kick            : | 1.....'1.....'1.....'1..... |
snareGhost      : | ......'......'....2.'...... |
hatPedal        : | ......'5.....'......'5..... |
ride            : | 8.....'6...5.'7.....'6...5. |
```
Main swing ride figure: 1, 2, the swung 'and' of 2, 3, 4, the swung 'and' of 4, foot hi-hat on 2 and 4, feathered bass drum on every quarter, and one soft snare ghost on the swung 'and' of 3.

```pattern
style: jazz
card: Jazz/Drums/swing
genre: Jazz
subgenre: swing
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
kick            : | 1.....'1.....'1.4...'1..... |
snare           : | ......'....5.'......'...... |
hatPedal        : | ......'5.....'......'5..... |
ride            : | 8.....'6...5.'7.....'6...5. |
```
Varies the anchor in 3 steps: beat 2, swung 'and': adds snare; beat 3, second triplet: adds kick; beat 3, swung 'and': removes snareGhost.

```pattern
style: jazz
card: Jazz/Drums/swing
genre: Jazz
subgenre: swing
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
kick            : | 1.....'1.....'......'...... | 9 |
snare           : | ......'......'6...5.'..6... | . |
hatPedal        : | ......'5.....'......'...... | . |
ride            : | 8.....'6...5.'......'...... | . |
tomHigh         : | ......'......'.5...5'...6.. | . |
tomMid          : | ......'......'..5...'5...6. | . |
tomLow          : | ......'......'...5..'.5...6 | . |
```
One-bar set-up: the time holds at the start, the fill grows through the second half of the bar, and the band lands on a crash with the bass drum.

```pattern
style: jazz
card: Jazz/Drums/swing
genre: Jazz
subgenre: swing
part: verse8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
progression: | Cm7 | Cm7 | Fm7 | Fm7 | Cm7 | Cm7 | Ab7 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash           : | 8.....'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... |
kick            : | 1.....'1.....'1.....'1..... | 1.....'1.....'1.....'1..... | 1.....'1.....'1.4...'1..... | 1.....'1.....'1.....'1..... | 1.....'1.....'1.....'1..... | 1.....'1.....'1.....'1..... | 1.....'1.....'1.....'14.... | 1.....'1.....'1.....'1..... |
snare           : | ......'......'......'...... | ......'......'......'...... | ......'....5.'......'...... | ......'......'......'..4... | ......'......'......'...... | ......'......'......'...... | ......'......'.4....'...... | ......'......'5.....'..6... |
snareGhost      : | ......'......'....2.'...... | ......'......'....2.'...... | ......'......'......'...... | ......'......'....2.'...... | ......'......'....2.'...... | ......'......'....2.'...... | ......'......'......'...... | ......'......'....2.'...... |
hatPedal        : | ......'5.....'......'5..... | ......'5.....'......'5..... | ......'5.....'......'5..... | ......'5.....'......'5..... | ......'5.....'......'5..... | ......'5.....'......'5..... | ......'5.....'......'5..... | ......'5.....'......'5..... |
ride            : | ......'6...5.'7.....'6...5. | 8.....'6...5.'7.....'6...5. | 8.....'6...5.'7.....'6...5. | 8.....'6...5.'7.....'6...5. | 8.....'6...5.'7.....'6...5. | 8.....'6...5.'7.....'6...5. | 8.....'6...5.'7.....'6...5. | 8.....'6...5.'......'...... |
tomHigh         : | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...4.. | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'..5...'...5.. |
tomMid          : | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'....5.'....6. |
tomLow          : | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'6....6 |
```
Bars 1, 2, 5 and 6 hold the ride-and-hi-hat swing anchor (crash replaces ride on bar 1 beat 1); bar 3 adds a swung snare comp and light kick feather (3 steps); bar 4 plays a two-step snare-to-high-tom pickup in beat 4; bar 7 answers with a triplet snare/kick comp (3 steps); bar 8 drops the ride for a two-beat snare and tom cascade into the chorus.

```pattern
style: jazz
card: Jazz/Drums/swing
genre: Jazz
subgenre: swing
part: chorus8
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 120-260
progression: | Fm7 | Fm7 | Bb7 | Bb7 | Ebmaj7 | Ebmaj7 | Dm7b5 | G7 |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
crash           : | 9.....'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... |
kick            : | 2.....'2.....'2.7...'2..... | 2.....'2.....'2.7...'2..... | 2.....'2.....'2.7...'26.... | 2.....'2.....'2.7...'2..... | 2.....'2.....'2.7...'2..... | 2.....'2.....'2.7...'2..... | 2.....'2.....'2.7...'2.6... | 2.....'2.....'2.7...'2..... |
snare           : | ......'....8.'....7.'...... | ......'....8.'....7.'...... | ......'....8.'.6..7.'...... | ......'....8.'....7.'..6... | ......'....8.'....7.'...... | ......'....8.'....7.'...... | ......'....8.'....9.'...... | ......'....8.'8...7.'..8... |
snareGhost      : | ......'......'......'...2.. | ......'......'......'...2.. | ......'......'......'...... | ......'......'......'...... | ......'......'......'...2.. | ......'......'......'...2.. | ......'......'......'...... | ......'......'......'...2.. |
hatPedal        : | ......'6.....'......'6..... | ......'6.....'......'6..... | ......'6.....'......'6..... | ......'6.....'......'6..... | ......'6.....'......'6..... | ......'6.....'......'6..... | ......'6.....'......'6..... | ......'6.....'......'6..... |
ride            : | ......'8...7.'9.....'8...7. | 9.....'8...7.'9.....'8...7. | 9.....'8...7.'9.....'8...7. | 9.....'8...7.'9.....'8...7. | 9.....'8...7.'9.....'8...7. | 9.....'8...7.'9.....'8...7. | 9.....'8...7.'9.....'8...7. | 9.....'8...7.'......'...... |
tomHigh         : | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'..7...'...7.. |
tomMid          : | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...5.. | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'....7.'....8. |
tomLow          : | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'...... | ......'......'......'8....9 |
```
Chorus lifts over the verse with stronger ride weight, a bar-1 crash and a bass-drum bomb on the beat-3 triplet; bars 1, 2, 5 and 6 hold the lifted anchor, bar 3 adds a snare/kick comp (3 steps), bar 4 plays a snare-to-mid-tom pickup in beat 4, bar 7 accents the beat-3 swung snare with a beat-4 kick (3 steps), and bar 8 runs a full two-beat tom cascade into the return.

## 2. bebop

```pattern
style: bebop
card: Jazz/Drums/bebop
genre: Jazz
subgenre: bebop
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
kick            : | 1.....'1.....'1.5...'1..... |
snare           : | ......'....7.'....6.'...... |
snareGhost      : | ......'......'......'...2.. |
hatPedal        : | ......'6.....'......'6..... |
ride            : | 8.....'7...6.'8.....'7...6. |
```
Bebop ride figure with heavier accents, a bass-drum bomb on the second triplet of 3, snare comps on the swung 'and' of 2 and the swung 'and' of 3, and a ghost on the last triplet of 4.

```pattern
style: bebop
card: Jazz/Drums/bebop
genre: Jazz
subgenre: bebop
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
kick            : | 1.....'1.....'1.....'1.5... |
snare           : | ......'....7.'....6.'...... |
snareGhost      : | ......'......'......'...3.. |
hatPedal        : | ......'6.....'......'6..... |
ride            : | 8.....'7...6.'8.....'7...6. |
```
Varies the anchor in 3 steps: beat 3, second triplet: removes kick; beat 4, second triplet: adds kick; beat 4, straight 'and': snareGhost 2 to 3.

```pattern
style: bebop
card: Jazz/Drums/bebop
genre: Jazz
subgenre: bebop
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 200-300
kick            : | 2.....'1.....'......'...... | 9 |
snare           : | ......'..5.6.'7...6.'6.7... | . |
hatPedal        : | ......'6.....'......'...... | . |
ride            : | 8.....'7.....'......'...... | . |
tomHigh         : | ......'...5..'.6...6'...7.. | . |
tomMid          : | ......'.....5'..6...'.7..8. | . |
tomLow          : | ......'......'...7..'.....9 | . |
```
One-bar set-up: the time holds at the start, the fill grows through the second half of the bar, and the band lands on a crash with the bass drum.

## 3. two-feel

```pattern
style: two-feel
card: Jazz/Drums/two-feel
genre: Jazz
subgenre: two-feel
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
kick            : | 1.....'1.....'1.....'1..... |
snareGhost      : | ......'......'....2.'...... |
hatPedal        : | ......'5.....'......'5..... |
ride            : | 7.....'5...4.'6.....'5...4. |
```
Light two-feel ride pattern with quarter-note pulse, foot hi-hat on 2 and 4, feathered bass drum, and a single soft snare ghost on the swung 'and' of 3; the bass owns the motion.

```pattern
style: two-feel
card: Jazz/Drums/two-feel
genre: Jazz
subgenre: two-feel
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
kick            : | 1.....'1.....'1.3...'1..... |
snare           : | ......'....4.'......'...... |
hatPedal        : | ......'5.....'......'5..... |
ride            : | 7.....'5...4.'6.....'5...4. |
```
Varies the anchor in 3 steps: beat 2, swung 'and': adds snare; beat 3, second triplet: adds kick; beat 3, swung 'and': removes snareGhost.

```pattern
style: two-feel
card: Jazz/Drums/two-feel
genre: Jazz
subgenre: two-feel
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-220
kick            : | 1.....'1.....'1.....'1..... | 9 |
snare           : | ......'......'......'5.5... | . |
hatPedal        : | ......'5.....'......'5..... | . |
ride            : | 7.....'5.....'6.....'...... | . |
tomHigh         : | ......'......'......'.4.4.. | . |
tomMid          : | ......'......'......'....5. | . |
tomLow          : | ......'......'......'.....5 | . |
```
One-bar set-up: the time holds at the start, the fill grows through the second half of the bar, and the band lands on a crash with the bass drum.

## 4. ballad-brushes

```pattern
style: ballad-brushes
card: Jazz/Drums/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
kick            : | 1.....'1.....'1.....'1..... |
snare           : | ......'....3.'....2.'...... |
snareGhost      : | 1..1..'1..1..'2..1..'1..1.. |
hatPedal        : | ......'3.....'......'3..... |
```
Brush ballad figure: the snare sweeps triplet eighths at ghost velocity, the hi-hat foot marks 2 and 4, the bass drum feathers each quarter, and two soft brush accents fall on the swung 'and' of 2 and the swung 'and' of 3.

```pattern
style: ballad-brushes
card: Jazz/Drums/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
kick            : | 1.....'1.....'1.....'1..... |
snare           : | ......'....3.'....2.'..3... |
snareGhost      : | 1..1..'1..1..'2..1..'1..... |
hatPedal        : | 3.....'3.....'......'3..... |
```
Varies the anchor in 3 steps: beat 1: adds hatPedal; beat 4, second triplet: adds snare; beat 4, straight 'and': removes snareGhost.

```pattern
style: ballad-brushes
card: Jazz/Drums/ballad-brushes
genre: Jazz
subgenre: ballad-brushes
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 50-80
kick            : | 1.....'1.....'1.....'1..... | 9 |
snare           : | ......'......'....3.'4.4.5. | . |
snareGhost      : | 1..1..'1..1..'2222..'...... | . |
hatPedal        : | ......'2.....'......'2..... | . |
```
One-bar set-up: the time holds at the start, the fill grows through the second half of the bar, and the band lands on a crash with the bass drum.

## 5. jazz-waltz

```pattern
style: jazz-waltz
card: Jazz/Drums/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: grooveA
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
kick            : | 1.....'1.....'1..... |
snareGhost      : | ......'......'....2. |
hatPedal        : | ......'4.....'4..... |
ride            : | 7.....'6...5.'6..... |
```
3/4 jazz waltz ride on 1, 2, the swung 'and' of 2, and 3, hi-hat foot on 2 and 3, feathered bass drum, and one snare ghost on the swung 'and' of 3.

```pattern
style: jazz-waltz
card: Jazz/Drums/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: grooveB
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
kick            : | 1.....'1.....'1.3... |
snare           : | ......'....4.'...... |
hatPedal        : | ......'4.....'4..... |
ride            : | 7.....'6...5.'6..... |
```
Varies the anchor in 3 steps: beat 2, swung 'and': adds snare; beat 3, second triplet: adds kick; beat 3, swung 'and': removes snareGhost.

```pattern
style: jazz-waltz
card: Jazz/Drums/jazz-waltz
genre: Jazz
subgenre: jazz-waltz
part: fill1Bar
meter: 3/4
grouping: 6+6+6
grid: 16th-triplet
tempo: 120-200
kick            : | 1.....'1.....'...... | 9 |
snare           : | ......'...5..'5..6.. | . |
hatPedal        : | ......'4.....'...... | . |
ride            : | 7.....'6.....'...... | . |
tomHigh         : | ......'....5.'.5..6. | . |
tomMid          : | ......'.....5'..5..6 | . |
```
One-bar set-up: the time holds at the start, the fill grows through the second half of the bar, and the band lands on a crash with the bass drum.

## 6. hard-bop

```pattern
style: hard-bop
card: Jazz/Drums/hard-bop
genre: Jazz
subgenre: hard-bop
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
kick            : | 2.....'1.....'2.5...'1..... |
snare           : | ......'7.....'......'7..... |
snareGhost      : | ......'......'......'...2.. |
hatPedal        : | ......'5.....'......'5..... |
ride            : | 8.....'6...5.'7.....'6...5. |
```
Hard-bop ride pattern with a real backbeat on 2 and 4, foot hi-hat reinforcing the backbeat, feathered quarters, a bass-drum bomb on the second triplet of 3, and a ghost on the last triplet of 4.

```pattern
style: hard-bop
card: Jazz/Drums/hard-bop
genre: Jazz
subgenre: hard-bop
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
kick            : | 2.....'1.....'2.....'14.... |
snare           : | ......'7.....'......'6..... |
snareGhost      : | ......'......'......'...2.. |
hatPedal        : | ......'5.....'......'5..... |
ride            : | 8.....'6...5.'7.....'6...5. |
```
Varies the anchor in 3 steps: beat 3, second triplet: removes kick; beat 4: snare 7 to 6; beat 4, first triplet: adds kick.

```pattern
style: hard-bop
card: Jazz/Drums/hard-bop
genre: Jazz
subgenre: hard-bop
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 130-260
kick            : | 2.....'1.....'......'...... | 9 |
snare           : | ......'....6.'8...7.'..8... | . |
hatPedal        : | ......'6.....'......'...... | . |
ride            : | 8.....'6.....'......'...... | . |
tomHigh         : | ......'.....6'.7...6'...7.. | . |
tomMid          : | ......'......'..7...'7...8. | . |
tomLow          : | ......'......'...8..'.8...9 | . |
```
One-bar set-up: the time holds at the start, the fill grows through the second half of the bar, and the band lands on a crash with the bass drum.

## 7. modal

```pattern
style: modal
card: Jazz/Drums/modal
genre: Jazz
subgenre: modal
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
kick            : | 2.....'1.....'2.....'1..... |
snare           : | ......'......'....4.'...... |
snareGhost      : | ......'...2..'......'...... |
hatPedal        : | ......'5.....'......'5..... |
ride            : | 8.....'6...5.'7.....'6...5. |
```
Modal ride pattern with a light triplet feel, feathered bass drum, a snare comp on the swung 'and' of 3, and a ghost on the second triplet of 2 that implies a cross-rhythm.

```pattern
style: modal
card: Jazz/Drums/modal
genre: Jazz
subgenre: modal
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
kick            : | 2.....'1.....'2.....'1.3... |
snareGhost      : | ......'...2..'......'...... |
hatPedal        : | ......'5.....'......'5..... |
ride            : | 8.....'6...5.'7.....'6...5. |
tomMid          : | ......'......'.4....'...... |
```
Varies the anchor in 3 steps: beat 3, first triplet: adds tomMid; beat 3, swung 'and': removes snare; beat 4, second triplet: adds kick.

```pattern
style: modal
card: Jazz/Drums/modal
genre: Jazz
subgenre: modal
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-200
kick            : | 2.....'1.....'......'...... | 9 |
snare           : | ......'......'6...6.'..7... | . |
hatPedal        : | ......'5.....'......'...... | . |
ride            : | 8.....'6...5.'......'...... | . |
tomHigh         : | ......'......'.5...5'...6.. | . |
tomMid          : | ......'......'..5...'5...6. | . |
tomLow          : | ......'......'...6..'.6...7 | . |
```
One-bar set-up: the time holds at the start, the fill grows through the second half of the bar, and the band lands on a crash with the bass drum.

## 8. straight-eighth

```pattern
style: straight-eighth
card: Jazz/Drums/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
kick            : | 1...'1...'1.4.'1... |
snare           : | ....'...4'....'.... |
snareGhost      : | ....'....'....'...2 |
hatPedal        : | ....'5...'....'5... |
ride            : | 8.5.'6.5.'8.5.'6.5. |
```
Straight-eighth ride pattern across the bar, hi-hat foot on 2 and 4, feathered bass drum, a snare comp on the 'a' of 2, and a ghost on the 'a' of 4.

```pattern
style: straight-eighth
card: Jazz/Drums/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
kick            : | 1...'1...'1...'1... |
snare           : | ....'...4'....'..5. |
hatPedal        : | ....'5...'....'5... |
ride            : | 8.5.'6.5.'8.5.'6.5. |
```
Varies the anchor in 3 steps: the 'and' of 3: removes kick; the 'and' of 4: adds snare; the 'a' of 4: removes snareGhost.

```pattern
style: straight-eighth
card: Jazz/Drums/straight-eighth
genre: Jazz
subgenre: straight-eighth
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 100-220
kick            : | 1...'1...'....'.... | 9 |
snare           : | ....'....'7.6.'.... | . |
hatPedal        : | ....'5...'....'5... | . |
ride            : | 8.5.'6.5.'....'.... | . |
tomHigh         : | ....'....'.6.6'.... | . |
tomMid          : | ....'....'....'7.7. | . |
tomLow          : | ....'....'....'.6.8 | . |
```
One-bar set-up: the time holds at the start, the fill grows through the second half of the bar, and the band lands on a crash with the bass drum.

## 9. new-orleans-second-line

```pattern
style: new-orleans-second-line
card: Jazz/Drums/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
kick            : | 8...'....'7..4'.... |
snare           : | ....'7...'....'7... |
snareGhost      : | ..2.'..3.'..2.'..3. |
hatClosed       : | 5.3.'5.3.'5.3.'5.3. |
```
Second-line march: bass drum on 1 and 3 with a pickup on the 'a' of 3, snare backbeat on 2 and 4, rudimental 16th ghosts, and an 8th-note hi-hat.

```pattern
style: new-orleans-second-line
card: Jazz/Drums/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
kick            : | 8...'....'7..4'..4. |
snare           : | ....'7...'....'7... |
snareGhost      : | ..2.'..3.'..2.'..3. |
hatClosed       : | 5.3.'5.3.'5.3.'5... |
tomMid          : | ....'....'....'...5 |
```
Varies the anchor in 2 steps: the 'and' of 4: adds kick, removes hatClosed; the 'a' of 4: adds tomMid.

```pattern
style: new-orleans-second-line
card: Jazz/Drums/new-orleans-second-line
genre: Jazz
subgenre: new-orleans-second-line
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-140
kick            : | 8...'....'7...'.... | 9 |
snare           : | ....'7..6'5...'7668 | . |
snareGhost      : | ....'..3.'....'.... | . |
hatClosed       : | 4.3.'4.3.'....'.... | . |
tomHigh         : | ....'....'.5.5'.... | . |
tomMid          : | ....'....'..5.'.... | . |
```
One-bar set-up: the time holds at the start, the fill grows through the second half of the bar, and the band lands on a crash with the bass drum.

## 10. gypsy-jazz

```pattern
style: gypsy-jazz
card: Jazz/Drums/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
kick            : | 1.....'1.....'1.....'1..... |
sideStick       : | ......'6.....'......'6..... |
snareGhost      : | ......'....2.'....2.'...... |
hatPedal        : | ......'4.....'......'4..... |
```
Light snare adaptation of gypsy jazz, since the idiom normally has no drum kit: side-stick on 2 and 4, foot hi-hat on 2 and 4, feathered bass drum, and two soft brush ghosts.

```pattern
style: gypsy-jazz
card: Jazz/Drums/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
kick            : | 1.....'1.....'1.....'1.3... |
snare           : | ......'......'......'....4. |
sideStick       : | ......'6.....'......'6..... |
snareGhost      : | ......'......'....2.'...... |
hatPedal        : | ......'4.....'......'4..... |
```
Varies the anchor in 3 steps: beat 2, swung 'and': removes snareGhost; beat 4, second triplet: adds kick; beat 4, swung 'and': adds snare.

```pattern
style: gypsy-jazz
card: Jazz/Drums/gypsy-jazz
genre: Jazz
subgenre: gypsy-jazz
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 140-280
kick            : | 1.....'1.....'1.....'...... | 9 |
snare           : | ......'......'5...5.'..6... | . |
sideStick       : | ......'6.....'......'6..... | . |
hatPedal        : | ......'4.....'......'...... | . |
tomHigh         : | ......'......'.4...4'...5.. | . |
tomMid          : | ......'......'..4...'4...5. | . |
tomLow          : | ......'......'...5..'.5...6 | . |
```
One-bar set-up: the time holds at the start, the fill grows through the second half of the bar, and the band lands on a crash with the bass drum.

## 11. big-band

```pattern
style: big-band
card: Jazz/Drums/big-band
genre: Jazz
subgenre: big-band
part: grooveA
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
kick            : | 2.....'1.....'2.6...'1..... |
snare           : | ......'....6.'....5.'...... |
snareGhost      : | ......'......'......'...2.. |
hatPedal        : | ......'6.....'......'6..... |
ride            : | 8.....'7...6.'8.....'7...6. |
```
Big-band ride pattern with accented quarters, foot hi-hat on 2 and 4, a bass-drum bomb on the second triplet of 3, snare comps on the swung 'and' of 2 and the swung 'and' of 3, and a ghost on the last triplet of 4.

```pattern
style: big-band
card: Jazz/Drums/big-band
genre: Jazz
subgenre: big-band
part: grooveB
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
kick            : | 2.....'1.....'2.....'1....4 |
snare           : | ......'....6.'....5.'.7.... |
snareGhost      : | ......'......'......'...2.. |
hatPedal        : | ......'6.....'......'6..... |
ride            : | 8.....'7...6.'8.....'7...6. |
```
Varies the anchor in 3 steps: beat 3, second triplet: removes kick; beat 4, first triplet: adds snare; beat 4, last triplet: adds kick.

```pattern
style: big-band
card: Jazz/Drums/big-band
genre: Jazz
subgenre: big-band
part: fill1Bar
meter: 4/4
grouping: 6+6+6+6
grid: 16th-triplet
tempo: 100-260
kick            : | 2.....'1.....'......'...... | 9 |
snare           : | ......'......'8...7.'..8... | . |
hatPedal        : | ......'6.....'......'...... | . |
ride            : | 8.....'7...6.'......'...... | . |
tomHigh         : | ......'......'.7...6'...7.. | . |
tomMid          : | ......'......'..7...'7...8. | . |
tomLow          : | ......'......'...8..'.8...9 | . |
```
One-bar set-up: the time holds at the start, the fill grows through the second half of the bar, and the band lands on a crash with the bass drum.

## 12. jazz-fusion-4-4

```pattern
style: jazz-fusion-4-4
card: Jazz/Drums/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
kick            : | 8..6'..7.'..5.'.... |
snare           : | ....'8...'....'8... |
hatClosed       : | 5343'5343'5343'5343 |
```
Fusion 4/4 backbeat: snare on 2 and 4, syncopated kick on the 'a' of 1, 'and' of 2 and the 'and' of 3, and a continuous 16th-note closed hi-hat with alternating accents.

```pattern
style: jazz-fusion-4-4
card: Jazz/Drums/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
kick            : | 8..6'..7.'....'.... |
snare           : | ....'8...'....'8... |
hatClosed       : | 5343'5343'5343'534. |
hatOpen         : | ....'....'....'...5 |
```
Varies the anchor in 2 steps: the 'and' of 3: removes kick; the 'a' of 4: removes hatClosed, adds hatOpen.

```pattern
style: jazz-fusion-4-4
card: Jazz/Drums/jazz-fusion-4-4
genre: Jazz
subgenre: jazz-fusion-4-4
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 90-160
kick            : | 8...'..7.'....'.... | 9 |
snare           : | ....'8...'7...'8... | . |
hatClosed       : | 5343'....'....'.... | . |
tomHigh         : | ....'.7..'.7..'.7.. | . |
tomMid          : | ....'..7.'..7.'..7. | . |
tomLow          : | ....'...8'...7'...9 | . |
```
One-bar set-up: the time holds at the start, the fill grows through the second half of the bar, and the band lands on a crash with the bass drum.

## 13. jazz-fusion-7-4

```pattern
style: jazz-fusion-7-4
card: Jazz/Drums/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: grooveA
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
kick            : | 8.....5.........'8.....5..... |
snare           : | ........8.......'........8... |
hatClosed       : | 5.3.5.3.5.3.5.3.'5.3.5.3.5.3. |
```
7/4 fusion groove grouped 4+3: kick on 1, the 'and' of 2, beat 5 and the 'and' of 6, snare on beats 3 and 7, and straight 8th closed hats across all seven beats.

```pattern
style: jazz-fusion-7-4
card: Jazz/Drums/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: grooveB
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
kick            : | 8.....5.........'8........... |
snare           : | ........8.......'........8... |
hatClosed       : | 5.3.5.3.5.3.5.3.'5.3.5.3.5... |
hatOpen         : | ................'..........5. |
```
Varies the anchor in 2 steps: the 'and' of 6: removes kick; the 'and' of 7: removes hatClosed, adds hatOpen.

```pattern
style: jazz-fusion-7-4
card: Jazz/Drums/jazz-fusion-7-4
genre: Jazz
subgenre: jazz-fusion-7-4
part: fill1Bar
meter: 7/4
grouping: 16+12
grid: 16th
tempo: 80-150
kick            : | 8...............'8........... | 9 |
snare           : | ........8...7...'....8...8... | . |
hatClosed       : | 5.3.4.3.........'............ | . |
tomHigh         : | .........6...6..'.....6...7.. | . |
tomMid          : | ..........6...6.'......6...7. | . |
tomLow          : | ...........7...8'.......7...9 | . |
```
One-bar set-up: the time holds at the start, the fill grows through the second half of the bar, and the band lands on a crash with the bass drum.

## 14. jazz-fusion-11-4

```pattern
style: jazz-fusion-11-4
card: Jazz/Drums/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: grooveA
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
kick            : | 8.........5.'8.......5...'8.........5.'8....... |
snare           : | ............'8...........'8...........'8....... |
hatClosed       : | 5.3.5.3.5.3.'5.3.5.3.5.3.'5.3.5.3.5.3.'5.3.5.3. |
```
11/4 fusion groove grouped 3+3+3+2: kick marks the group starts and the tag with anticipations before the second and third groups and the tag, snare falls on beats 4, 7 and 10, and straight 8th closed hats carry the bar.

```pattern
style: jazz-fusion-11-4
card: Jazz/Drums/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: grooveB
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
kick            : | 8.........5.'8...........'8.........5.'8....... |
snare           : | ............'8...........'8...........'8....... |
hatClosed       : | 5.3.5.3.5.3.'5.3.5.3.5.3.'5.3.5.3.5.3.'5.3.5... |
hatOpen         : | ............'............'............'......5. |
```
Varies the anchor in 2 steps: beat 6: removes kick; the 'and' of 11: removes hatClosed, adds hatOpen.

```pattern
style: jazz-fusion-11-4
card: Jazz/Drums/jazz-fusion-11-4
genre: Jazz
subgenre: jazz-fusion-11-4
part: fill1Bar
meter: 11/4
grouping: 12+12+12+8
grid: 16th
tempo: 70-140
kick            : | 8...........'8...........'8...........'........ | 9 |
snare           : | ............'............'........8...'8...8... | . |
hatClosed       : | 5.3.5.3.5.3.'5.3.5.3.5.3.'5.3.5.3.....'........ | . |
tomHigh         : | ............'............'.........7..'.7...7.. | . |
tomMid          : | ............'............'..........7.'..7...7. | . |
tomLow          : | ............'............'...........8'...8...9 | . |
```
One-bar set-up: the time holds at the start, the fill grows through the second half of the bar, and the band lands on a crash with the bass drum.

