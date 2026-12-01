# African / Percussion: Pattern Figures

Structure-only idiomatic percussion figures for all nine African styles. The seven 4/4 styles use a 16-step bar with a 4+4+4+4 grouping; ethio-jazz and gnawa use a 12-step bar with a 6+6 grouping. Every lane is one real instrument, one character per step: `.` rest, `1` to `3` ghost, `4` to `6` normal, `7` to `9` accent. No open dataset measures these popular-style parts with real velocities, so these blocks carry stroke placement and density only.

The two matching datasets are hand transcriptions and field recordings, not pop-style session data: Global Grooves reduces 35 traditions to symbolic patterns, and IEMP records Malian jembe ensembles with curator-assigned onsets. Both are used as checks on stroke placement, never as a feel model.

The `shaker` lane is the gourd rattle: a shekere in afrobeat, highlife, juju and soukous, and a plain shaker in afrobeats, mbalax, amapiano and ethio-jazz. The lane name stays generic so the same player can render both.


## 1. afrobeat


```pattern
style: afrobeat
card: African/Percussion/afrobeat
genre: African
subgenre: afrobeat
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
dunun      : | 9...'..6.'7...'...5 |
djembeBass : | 8...'.5..'..4.'.... |
djembeTone : | ...5'...6'...5'..4. |
djembeSlap : | ..7.'....'.6..'.7.. |
shaker     : | 6454'5454'6454'5454 |
cowbell    : | 8..6'.7..'8..6'.7.. |
```
The bell states a 12/8 cross-rhythm over the 4/4 pulse while the dunun marks the One, the 'and' of 2, beat 3 and the 'a' of 4. Djembe bass answers on the 'e' of 2 and the 'and' of 3, tones fill the 'a' of 1, the 'a' of 2, the 'a' of 3 and the 'and' of 4, and slaps land on the 'and' of 1, the 'e' of 3 and the 'e' of 4. Shekere keeps continuous 16ths under all of it.

```pattern
style: afrobeat
card: African/Percussion/afrobeat
genre: African
subgenre: afrobeat
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
dunun      : | 9...'..6.'7...'...5 |
djembeBass : | 8...'.5..'..4.'.... |
djembeTone : | ...5'...6'....'5.4. |
djembeSlap : | ..7.'....'.6..'.7.. |
shaker     : | 6454'5454'6454'6454 |
cowbell    : | 8..6'.7..'8..6'.7.. |
```
Varies grooveA in two steps: the second tone moves from the 'a' of 3 to beat 4, and the shekere lifts its accent on beat 4 with it, so the vamp turns without losing the bell.

```pattern
style: afrobeat
card: African/Percussion/afrobeat
genre: African
subgenre: afrobeat
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
dunun      : | 9...'..6.'7...'.... | 9 |
djembeBass : | 8...'.5..'..4.'.... | . |
djembeTone : | ...5'...6'...5'56.. | . |
djembeSlap : | ..7.'....'.6..'5678 | . |
shaker     : | 6454'5454'6454'5454 | . |
cowbell    : | 8..6'.7..'8..6'.... | . |
```
Holds the interlock through beat 2 and turns beat 4 into a four-stroke slap roll with two tone answers, landing on the dunun. The landing is the band hit, not a crash.

```pattern
style: afrobeat
card: African/Percussion/afrobeat
genre: African
subgenre: afrobeat
part: verse8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
progression: | Cm | Cm | Fm | Fm | Cm | Cm | Ab | Bb |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
dunun      : | 9...'..6.'7...'...5 | 9...'..6.'7...'...5 | 9...'..6.'7...'...5 | 9...'..6.'7...'...5 | 9...'..6.'7...'...5 | 9...'..6.'7...'...5 | 9...'..6.'7...'...5 | 9...'..6.'7...'...5 |
djembeBass : | 8...'.5..'..4.'.... | 8...'.5..'..4.'.... | 8...'.5..'..4.'.... | 8...'.5..'..4.'.... | 8...'.5..'..4.'.... | 8...'.5..'..4.'.... | 8...'.5..'..4.'.... | 8...'.5..'..4.'.... |
djembeTone : | ...5'...6'...5'..4. | ...5'...6'...5'..4. | ...5'...6'...5'..4. | ...5'...6'...5'..45 | ...5'...6'...5'..4. | ...5'...6'...5'..4. | ...5'...6'...5'..4. | ...5'...6'...5'5.46 |
djembeSlap : | ..7.'....'.6..'.7.. | ..7.'....'.6..'.7.. | ..7.'....'..6.'.7.. | ..7.'....'.6..'.76. | ..7.'....'.6..'.7.. | ..7.'....'.6..'.7.. | ..7.'....'.6..'.7.. | ..7.'....'.6..'5678 |
shaker     : | 6454'5454'6454'5454 | 6454'5454'6454'5454 | 6454'5454'6454'5454 | 6454'5454'6454'5454 | 6454'5454'6454'5454 | 6454'5454'6454'5454 | 6454'6454'6454'5454 | 6454'5454'6454'5454 |
cowbell    : | 8..6'.7..'8..6'.7.. | 8..6'.7..'8..6'.7.. | 8..6'.7..'8..6'.7.. | 8..6'.7..'8..6'.7.. | 8..6'.7..'8..6'.7.. | 8..6'.7..'8..6'.7.. | 8..6'.7..'8.6.'.7.. | 8..6'.7..'8..6'.7.. |
```
Bars 1, 2, 5 and 6 hold the groove. Bar 3 moves the second slap from the 'e' of 3 to the 'and' of 3 (2 steps). Bar 4 adds a tone on the 'a' of 4 and a slap on the 'and' of 4 (2 steps, last beat). Bar 7 moves the bell from the 'a' of 3 to the 'and' of 3 and lifts the shaker on beat 2 (3 steps). Bar 8 turns beat 4 into a four-stroke slap roll with two tone answers (4 steps).

```pattern
style: afrobeat
card: African/Percussion/afrobeat
genre: African
subgenre: afrobeat
part: chorus8
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 104-116
progression: | Fm | Fm | Cm | Cm | Ab | Bb | Cm | Cm |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
dunun      : | 9...'5...'8...'5..6 | 9...'5...'8...'5..6 | 9...'5...'8...'5..6 | 9...'5...'8...'5..6 | 9...'5...'8...'5..6 | 9...'5...'8...'5..6 | 9...'5...'8...'5..6 | 9...'5...'8...'5.56 |
djembeBass : | 8...'.6..'..5.'.... | 8...'.6..'..5.'.... | 8...'.6..'..5.'.... | 8...'.6..'..5.'.... | 8...'.6..'..5.'.... | 8...'.6..'..5.'.... | 8...'.6..'..5.'.... | 8...'.6..'..5.'.... |
djembeTone : | ...6'...7'...6'..5. | ...6'...7'...6'..5. | ...6'...7'...6'..5. | ...6'...7'...6'..56 | ...6'...7'...6'..5. | ...6'...7'...6'..5. | ...6'...7'...6'..5. | ...6'...7'...6'6.57 |
djembeSlap : | ..8.'..5.'.7..'.8.. | ..8.'..5.'.7..'.8.. | ..8.'..5.'..7.'.8.. | ..8.'..5.'.7..'.86. | ..8.'..5.'.7..'.8.. | ..8.'..5.'.7..'.8.. | ..8.'..5.'.7..'.8.. | ..8.'..5.'.7..'6789 |
shaker     : | 6565'6565'6565'6565 | 6565'6565'6565'6565 | 6565'6565'6565'6565 | 6565'6565'6565'6565 | 6565'6565'6565'6565 | 6565'6565'6565'6565 | 6565'6565'6565'6565 | 7565'6565'6565'6565 |
cowbell    : | 9..7'.8..'9..7'.8.. | 9..7'.8..'9..7'.8.. | 9..7'.8..'9..7'.8.. | 9..7'.8..'9..7'.8.. | 9..7'.8..'9..7'.8.. | 9..7'.8..'9..7'.8.. | 9..7'.8..'9...'88.. | 9..7'.8..'9..7'.8.. |
```
Bars 1, 2, 5 and 6 carry the brighter chorus layer, with the dunun also on beat 2, beat 4 and the 'a' of 4, slaps on the 'and' of 2, the 'e' of 3 and the 'e' of 4, and the shekere at 5-6 throughout. Bar 3 moves the second slap to the 'and' of 3 (2 steps). Bar 4 adds a tone on the 'a' of 4 and a slap on the 'and' of 4 (2 steps). Bar 7 moves the bell from the 'a' of 3 to beat 4 (2 steps). Bar 8 rolls beat 4 on the slaps with two tone answers, adds a dunun push on the 'and' of 4 and lifts the shaker on the One (5 steps).


## 2. afrobeats


```pattern
style: afrobeats
card: African/Percussion/afrobeats
genre: African
subgenre: afrobeats
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
shaker     : | 5444'5444'5444'5444 |
cowbell    : | ....'..6.'....'..6. |
clave      : | 6..5'..6.'..5.'6... |
djembeBass : | ....'4...'....'5... |
djembeTone : | .4..'....'....'.6.. |
```
Shaker runs even 16ths with a light accent on each beat. The woodblock answers on the 'and' of 2 and the 'and' of 4, the clave plays beat 1, the 'a' of 1, the 'and' of 2, the 'and' of 3 and beat 4, and one low conga note sits on beat 2 with another on beat 4. Nothing plays above the vocal.

```pattern
style: afrobeats
card: African/Percussion/afrobeats
genre: African
subgenre: afrobeats
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
shaker     : | 5444'5444'5444'5444 |
cowbell    : | ....'..6.'....'.6.. |
clave      : | 6..5'..6.'..5.'6... |
djembeBass : | ....'4...'....'5... |
djembeTone : | .4..'....'....'.6.. |
```
Varies grooveA in two steps: the second woodblock answer moves from the 'and' of 4 to the 'e' of 4, the small turn a live percussionist makes when the vocal phrase ends, and nothing else moves.

```pattern
style: afrobeats
card: African/Percussion/afrobeats
genre: African
subgenre: afrobeats
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 98-112
shaker     : | 5444'5444'5444'6666 | . |
cowbell    : | ....'..6.'....'..6. | . |
clave      : | 6..5'..6.'..55'6667 | . |
djembeBass : | ....'4...'....'5... | 9 |
djembeTone : | .4..'....'....'.6.. | . |
```
Keeps the shaker and clave through the bar and turns the last beat into a shaker and clave roll, landing on the low conga. The roll is soft, a section change rather than a solo.


## 3. highlife


```pattern
style: highlife
card: African/Percussion/highlife
genre: African
subgenre: highlife
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
cowbell    : | 8.6.'7.5.'8.6.'7.5. |
shaker     : | .4.6'.4.4'.4.6'.4.4 |
clave      : | ...5'....'....'.6.. |
djembeTone : | .4..'.5..'.4..'.5.. |
```
The bell plays an 8th-note cycle with the accent on beats 1 and 3 and softer strokes between. The rattle answers on the even 16ths, the claves mark the 'a' of 1 and the 'e' of 4, and the conga plays four soft offbeats on the 'e' of each beat.

```pattern
style: highlife
card: African/Percussion/highlife
genre: African
subgenre: highlife
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
cowbell    : | 8.6.'7.5.'8.6.'7.5. |
shaker     : | .4.6'.4.4'.4.6'.4.4 |
clave      : | ...5'....'....'.6.. |
djembeTone : | .5..'.5..'.5..'.5.. |
```
Varies grooveA in two steps: the conga lifts the 'e' of 1 and the 'e' of 3, so its four offbeats become two pairs and the bell's cycle is heard more clearly.

```pattern
style: highlife
card: African/Percussion/highlife
genre: African
subgenre: highlife
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
cowbell    : | 8.6.'7.5.'8.6.'7788 | . |
shaker     : | .4.6'.4.4'.4.6'.4.4 | . |
clave      : | ...5'....'....'.6.. | . |
djembeTone : | .4..'.5..'.4..'.5.. | 9 |
```
Holds the bell and rattle, then turns the last beat into a bell roll with an accent on the 'a' of 4, landing on the conga. The fill stays light, one shade above the groove.


## 4. juju


```pattern
style: juju
card: African/Percussion/juju
genre: African
subgenre: juju
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
shaker     : | 6455'4554'6455'4554 |
dunun      : | 8.5.'6...'7.5.'6..4 |
cowbell    : | ...6'....'...7'.... |
clave      : | ....'.5..'....'.5.. |
```
Shekere runs continuous 16ths with the accent on beats 1 and 3. The dundun speaks seven strokes: beat 1, the 'and' of 1, beat 2, beat 3, the 'and' of 3, beat 4 and the 'a' of 4. The bell answers on the 'a' of 1 and the 'a' of 3, and the claves on the 'e' of 2 and the 'e' of 4.

```pattern
style: juju
card: African/Percussion/juju
genre: African
subgenre: juju
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
shaker     : | 6455'4554'6455'4554 |
dunun      : | 8.5.'6...'75..'6..4 |
cowbell    : | ...6'....'...7'.... |
clave      : | ....'.5..'....'.5.. |
```
Varies grooveA in two steps: the dundun's fifth stroke moves from the 'and' of 3 to the 'e' of 3, a speech inflection rather than a new pattern, and nothing else moves in the bar.

```pattern
style: juju
card: African/Percussion/juju
genre: African
subgenre: juju
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 106-122
shaker     : | 6455'4554'6455'4554 | . |
dunun      : | 8.5.'6...'7.5.'6678 | 9 |
cowbell    : | ...6'....'...7'.... | . |
clave      : | ....'.5..'....'.5.. | . |
```
Keeps the shekere and the speech phrase, then answers itself across beat 4 with four rising dundun strokes, landing on the drum. The bell and claves stay out of the fill.


## 5. soukous


```pattern
style: soukous
card: African/Percussion/soukous
genre: African
subgenre: soukous
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-136
cowbell    : | 8.6.'..6.'..6.'..6. |
shaker     : | 5444'5444'5444'5444 |
clave      : | 7...'5...'6...'5... |
djembeTone : | .5..'.6..'.5..'.7.. |
```
The bell marks the One and then the 'and' of every beat, the shaker runs 16ths with an accent on each beat, the claves play beats 1 to 4, and the congas answer on the 'e' of each beat. The layer is bright and forward, built for the sebene.

```pattern
style: soukous
card: African/Percussion/soukous
genre: African
subgenre: soukous
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-136
cowbell    : | 8.6.'..6.'..6.'..6. |
shaker     : | 5444'5444'5444'5444 |
clave      : | 7...'5...'6...'5... |
djembeTone : | .5..'.6..'.5..'..7. |
```
Varies grooveA in two steps: the last conga answer moves from the 'e' of 4 to the 'and' of 4, and the bell keeps its offbeats, so the push into the next bar gets sharper without adding notes.

```pattern
style: soukous
card: African/Percussion/soukous
genre: African
subgenre: soukous
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 120-136
cowbell    : | 8.6.'..6.'..6.'..6. | . |
shaker     : | 5444'5444'5444'5444 | . |
clave      : | 7...'5...'6...'5... | . |
djembeTone : | .5..'.6..'.5..'6788 | 9 |
```
Holds the bell and shaker, then turns beat 4 into a conga roll that starts on beat 4 and climbs through the 'e', the 'and' and the 'a', landing on the conga. The bell marks the landing with the band.


## 6. mbalax


```pattern
style: mbalax
card: African/Percussion/mbalax
genre: African
subgenre: mbalax
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-126
dunun      : | 8..5'.7..'8..5'.7.. |
djembeBass : | 7...'..5.'6...'..4. |
djembeTone : | ..5.'6...'..5.'6... |
djembeSlap : | ....'...7'....'...7 |
shaker     : | 4.5.'4.5.'4.5.'4.5. |
```
The col marks beat 1, the 'and' of 2, beat 3 and the 'and' of 4. The nder tone answers on the 'and' of 1, beat 2, the 'and' of 3 and beat 4, and the nder slap lands on the 'a' of 2 and the 'a' of 4. The tama speaks on beat 1, the 'a' of 1, the 'e' of 2, beat 3, the 'a' of 3 and the 'e' of 4. The shaker keeps 8ths.

```pattern
style: mbalax
card: African/Percussion/mbalax
genre: African
subgenre: mbalax
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-126
dunun      : | 8..5'.7..'8..5'.7.. |
djembeBass : | 7...'..5.'6...'..4. |
djembeTone : | ..5.'6...'..56'.... |
djembeSlap : | ....'...7'....'...7 |
shaker     : | 4.5.'4.5.'4.5.'4.5. |
```
Varies grooveA in two steps: the nder's last tone moves from beat 4 to the 'a' of 3, the two-stroke displacement that keeps the sabar conversation alive without adding a note.

```pattern
style: mbalax
card: African/Percussion/mbalax
genre: African
subgenre: mbalax
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 114-126
dunun      : | 8..5'.7..'8..5'.7.. | 9 |
djembeBass : | 7...'..5.'6...'..4. | . |
djembeTone : | ..5.'6...'..5.'6788 | . |
djembeSlap : | ....'...7'....'6789 | . |
shaker     : | 4.5.'4.5.'4.5.'4.5. | . |
```
Holds the col and shaker, then turns beat 4 into a nder roll on the tones and slaps, landing on the dunun. The sabar keeps the 16th language; the landing is the band cue.


## 7. amapiano


```pattern
style: amapiano
card: African/Percussion/amapiano
genre: African
subgenre: amapiano
part: grooveA
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
shaker     : | 5444'4444'5444'4444 |
cowbell    : | ...5'....'...5'.... |
clave      : | ....'...4'....'...4 |
```
The shaker runs continuous 16ths at one soft level with a small accent on beats 1 and 3. The woodblock marks the 'a' of 1 and the 'a' of 3, and the claves answer on the 'a' of 2 and the 'a' of 4. Nothing else: the log drum and the kick own the low end.

```pattern
style: amapiano
card: African/Percussion/amapiano
genre: African
subgenre: amapiano
part: grooveB
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
shaker     : | 5444'4444'5444'4444 |
cowbell    : | ...5'....'...5'.... |
clave      : | ....'..4.'....'...4 |
```
Varies grooveA in two steps: the second clave answer moves from the 'a' of 2 to the 'and' of 2, and the shaker keeps its even 16ths, so the loop turns without drawing attention.

```pattern
style: amapiano
card: African/Percussion/amapiano
genre: African
subgenre: amapiano
part: fill1Bar
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 110-115
shaker     : | 5444'4444'5444'6666 | . |
cowbell    : | ...5'....'....'6.7. | 9 |
clave      : | ....'...4'....'...4 | . |
```
A shaker roll across the last beat with two woodblock answers, landing on the woodblock because amapiano has no hand drum in this line-up. The fill is a section marker, not a solo.


## 8. ethio-jazz


```pattern
style: ethio-jazz
card: African/Percussion/ethio-jazz
genre: African
subgenre: ethio-jazz
part: grooveA
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 86-110
djembeBass : | 8..4..'7..4.. |
djembeTone : | ..5.6.'..5.6. |
shaker     : | 4.4.4.'4.4.4. |
cowbell    : | 7..5..'7..5.. |
```
In 6/8 the kebero bass marks the first and second dotted-quarter beats and the 4th 16th of each group. The kebero tone answers on the 3rd and 5th 16th of each group, the shaker keeps 8ths, and the bell marks the two dotted quarters with a softer answer on the 4th 16th.

```pattern
style: ethio-jazz
card: African/Percussion/ethio-jazz
genre: African
subgenre: ethio-jazz
part: grooveB
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 86-110
djembeBass : | 8..4..'7..4.. |
djembeTone : | ..5.4.'..5.6. |
shaker     : | 4.4.4.'4.4.4. |
cowbell    : | 7..5..'7..5.. |
```
Varies grooveA in one step: the second tone in the first group drops from the 5th to the 4th 16th, a small breath before the next cycle, and the shaker keeps its 8ths.

```pattern
style: ethio-jazz
card: African/Percussion/ethio-jazz
genre: African
subgenre: ethio-jazz
part: fill1Bar
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 86-110
djembeBass : | 8..4..'7.6..5 | 9 |
djembeTone : | ..5.6.'..5677 | . |
shaker     : | 4.4.4.'4.4.4. | . |
cowbell    : | 7..5..'7..5.. | . |
```
Keeps the first group, then turns the second group into a kebero roll from the 4th to the 6th 16th with bass strokes on the 3rd and 6th 16ths, landing on the kebero bass.


## 9. gnawa


```pattern
style: gnawa
card: African/Percussion/gnawa
genre: African
subgenre: gnawa
part: grooveA
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 96-124
cowbell    : | 745645'745645 |
dunun      : | 9.....'7..... |
clave      : | ...5..'...6.. |
```
The qraqeb keep a continuous metal pattern with a hard stroke on the first and seventh 16ths and light strokes between. The low drum marks the two dotted quarters, and the woodblock answers on the 4th and 10th 16ths. Nothing plays between the strokes.

```pattern
style: gnawa
card: African/Percussion/gnawa
genre: African
subgenre: gnawa
part: grooveB
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 96-124
cowbell    : | 745645'745645 |
dunun      : | 9.....'....7. |
clave      : | ...5..'...6.. |
```
Varies grooveA in two steps: the low drum's second stroke moves from the seventh 16th to the eleventh, the small displacement a guembri player uses to turn the cycle, and the iron keeps its pattern.

```pattern
style: gnawa
card: African/Percussion/gnawa
genre: African
subgenre: gnawa
part: fill1Bar
meter: 6/8
grouping: 6+6
grid: 16th
tempo: 96-124
cowbell    : | 745645'745668 | . |
dunun      : | 9.....'7..5.8 | 9 |
clave      : | ...5..'...6.. | . |
```
Holds the iron, then thickens the last two strokes and adds two low-drum strokes across the second group, landing on the dum. The cycle turns by density, not by a fill.
