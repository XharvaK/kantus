# SessionBank: master prompt for Neon

Doc gives this whole document to Neon once. Neon builds the full SessionBank/<Genre>/<Instrument> tree for 26 genres and about 230 styles, without per-genre copy and paste. It is resumable through index.json. Round 1 covers drums, bass, keys and synth, the players Kantus has today; round 2 covers percussion, guitar, horns, strings, voices and lead, for later players. Everything inside the fence below is the prompt. This file replaces the earlier draft at Kantus_Reports\prompts\databank_prompts.md.

How Claude uses the result:
- Every link and every quoted licence is checked by script.
- Every figure block goes through `check_pattern_book.py`.
- The music is reviewed before anything goes into Kantus.
- Feel (timing and velocity) comes only from real recorded performances. Figures written here are for structure, never for feel.

---

~~~~
Neon, this is a long, multi-part job for Kantus's Session Players (virtual drums, bass, keys and synth players). Build a reference library called SessionBank: how real session players play every genre below, where to find recordings of real players, and example figures in our machine-readable format. Work through it genre by genre until every folder is complete.

=== 1. WHERE AND HOW TO WRITE ===
Create the folder SessionBank in the working folder you are given (suggested: C:\Users\Xharv\Projects\Kantus_Reports\SessionBank). You need file access; use the web to check sources wherever you can. If you cannot write files, print every file as a fenced block preceded by a line "FILE: <path>", and I will save them.

SessionBank/
  README.md                 what the bank is, the date, the model that built it, how to read it, counts
  index.json                one entry per Genre/Instrument folder: genre, instrument, path, styles, status ("todo" or "done"), cards, blocks, low_confidence, updated
  _brief.md                 an exact copy of this document
  _gaps.md                  what you could not source or were unsure of, per folder
  _datasets/
    datasets.md             real-player datasets table (part 3)
    datasets.jsonl          the same rows, one JSON object per line
  <Genre>/
    genre.md                the genre as a band (part 4)
    <Instrument>/
      playbook.json         one card per style (part 5)
      figures.md            example figures in pattern-book format (part 6)
      sources.md            every source this folder relies on, plus the datasets that cover it (part 7)

How to work:
1. If SessionBank does not exist, create the whole tree first and write index.json with every folder set to "todo".
2. If it exists, read index.json and carry on from the first folder that is not "done". Never rewrite a folder marked "done".
3. Do part 3 (datasets) once, at the start.
4. Round 1: the Drums, Bass, Keys and Synth folders of every genre, in the order of part 2 (Synth only where the genre really uses synth). These are the players Kantus has today.
5. Round 2, only after round 1 is complete: Percussion, Guitar, Horns, Strings, Voices and Lead folders, wherever the genre uses them. These are for players Kantus may add later.
6. In each genre, write genre.md first. In each folder, write playbook.json, figures.md, then sources.md, run the checks in part 8, set the folder to "done" in index.json, and go on.
7. If you run short of room or time, stop after a finished folder; the next run continues from index.json when I say "continue".
8. When every folder is done, write README.md and _gaps.md.

=== 2. GENRES (folder: styles, with meter, grouping and tempo hints; Kantus ids) ===
Each style gets its own card in playbook.json and its own blocks in figures.md. Folder and style names are ASCII with no spaces, exactly as written. Where a style matches an existing Kantus style id, put it in the card's app_id; otherwise app_id is null. If a style is really two styles, write two cards; never blend them.

1. Pop: modern-pop (4/4, 90-125), 80s-pop (105-125), dance-pop (115-128), synth-pop (100-130), indie-pop (100-140), acoustic-pop (80-120), power-ballad (65-85), k-pop (90-130, many section changes), j-pop (120-180), city-pop (95-120). Ids: drums pop; bass popModern; keys popStabs, blockChords, brokenChords, rhythmicChords; synth synthPad, simplePad, arpUp, padPulses.
2. Rock: classic-rock (100-140), hard-rock (110-150), garage-rock, punk (160-200), pop-punk (150-190), grunge, alt-indie-rock (110-160), halftime-rock (70-90 felt half), southern-rock, post-rock. Ids: drums rock, halftimerock, punk; bass rockFinger, indiePick; keys rhythmicChords, blockChords.
3. ProgRock: prog-rock and math-rock in odd and mixed meters: 5/4 (3+2), 7/8 (2+2+3), 7/4 (4+3), 9/8 (2+2+2+3), 11/8 (2+2+3+2+2), alternating 4/4 and 7/8, at 90-150. Ids: drums rock (odd meter layer); bass indiePick; keys rhythmicChords.
4. Metal: doom (50-75), sludge, thrash (160-220), death with blast beats (180-260), black (tremolo, 160-220), power-metal, metalcore (breakdowns), djent (odd groupings over 4/4), nu-metal, progressive-metal (7/8, 11/8 as 3+3+3+2, 13/8 as 3+3+3+4). New ids. Kantus has no guitar player, so say how bass and keys cover the riff.
5. Funk: 70s-funk (95-115), p-funk, minneapolis-funk, funk-rock, go-go (swung, 90-110), jazz-funk, boogie. Ids: drums funk; bass funkSlap; keys funkClav, rhodesGroove.
6. Soul-RnB: motown (110-130), stax-southern-soul (70-110), philly-soul (100-120), soul-ballad, new-jack-swing (swung 16ths, 95-110), 90s-rnb (80-100), neo-soul (70-95, laid back), contemporary-rnb (65-90). Ids: drums soul, motown, neosoul; bass motownSoul, neoSoul; keys neoSoulExtended, rhodesGroove.
7. Gospel: traditional-gospel (4/4 or 12/8), quartet, contemporary-gospel, praise-break (fast, 130-160), gospel-shuffle (12/8), worship. Ids: drums gospel; bass gospel; keys gospelSoul.
8. Blues: chicago-shuffle (swung, 90-130), texas-shuffle, slow-blues (12/8, 50-70), jump-blues, blues-rock, soul-blues. Ids: drums blues, shuffle.
9. Jazz: swing with walking bass (120-260), bebop (200-300), two-feel, ballad-brushes (50-80), jazz-waltz (3/4, 120-200), hard-bop, modal, straight-eighth, new-orleans-second-line, gypsy-jazz, big-band, jazz-fusion (4/4, 7/4 as 4+3, 11/4 as 3+3+3+2). Ids: drums jazz; bass uprightJazz, jazzTwoFeel; keys jazzComp.
10. Latin: salsa (160-220, clave 2-3 and 3-2), son-montuno, cha-cha-cha (110-130), mambo, bolero (slow), cumbia (2/4 or 4/4, 85-110), merengue (fast 2/4), bachata (120-140), reggaeton (dembow, 85-100), tango (2/4 or 4/4), latin-pop. Ids: drums latin; bass latinTumbao; keys latinMontuno.
11. Brazilian: bossa-nova (120-150), samba (2/4, half-note feel), batucada, partido-alto, baiao, forro, mpb, samba-funk. Ids: drums bossa, samba.
12. Caribbean: ska (140-180), rocksteady, reggae-one-drop (65-80), rockers, steppers, dub, dancehall, soca (150-165), calypso, zouk. Ids: drums reggae; bass reggaeOneDrop; keys reggaeSkank.
13. African: afrobeat (100-120), afrobeats (95-115), highlife, juju, soukous, mbalax, amapiano (110-115, log drum), ethio-jazz (often 6/8 or 12/8), gnawa (6/8 feel). Ids: drums afrobeat; bass afrobeat; keys rhythmicChords.
14. Country: country-two-beat (90-130), train-beat (120-160), honky-tonk, western-swing, bluegrass, outlaw-country, modern-country, americana, folk-rock, country-ballad (4/4 or 3/4). Ids: drums country; bass countryTwoBeat; keys brokenChords.
15. Hip-Hop: boom-bap (85-95, swung 16ths), g-funk, southern-bounce, trap (130-160 felt half), drill (135-145 felt half), lo-fi (70-90, loose), jazz-rap, phonk. Ids: drums hiphop, boombap, lofi, trap; bass synth808.
16. Electronic: classic-house (120-128), deep-house, tech-house, techno (125-140), minimal, acid, electro, breakbeat, drum-and-bass (165-178), jungle, uk-garage (2-step, 130-136), dubstep (140 felt half), trance (130-140), synthwave (80-118), idm (any meter), trip-hop (70-95), downtempo, psychill (90-110), ambient. Ids: drums house, techno, minimal, electro, electronic, ukgarage, drumandbass; bass sequenced, pump, synth808; keys houseStabs, synthPad, modulatedPad; synth arpUp, arpDown, arpUpDown, arpRandom, sequencedBass, pump, padPulses.
17. Disco-Dance: disco (110-130), philly-disco, hi-nrg, italo-disco, eurodance, nu-disco, french-touch. Ids: drums disco; bass discoOctave; keys rhythmicChords.
18. Ballad-Songwriter: piano-ballad (60-80), acoustic-ballad, ballad-6-8 (6/8 as 3+3), waltz-3-4, folk-singer-songwriter, chamber-pop. Ids: drums ballad; bass balladSustain; keys balladPiano, balladArpeggios.
19. Balkan: kopanitsa (11/8 as 2+2+3+2+2), ruchenitsa (7/8 as 2+2+3), lesnoto (7/8 as 3+2+2), daichovo (9/8 as 2+2+2+3), elenino-horo (13/8 as 2+2+2+2+2+3), paidushko (5/8 as 2+3), pravo-horo (2/4), cocek, serbian-brass, romanian-hora, sirba, kalamatianos (7/8 as 3+2+2). New ids. Drums means tapan-style playing on a kit; Keys includes accordion as the lead.
20. Celtic: reel (2/2), jig (6/8 as 3+3), slip-jig (9/8 as 3+3+3), slide (12/8), hornpipe (swung 4/4), polka (2/4), strathspey, march. New ids. Drums means bodhran style on a kit or frame drum; Keys includes piano and accordion.
21. Nordic: polska (3/4 with uneven beats), halling (2/4), waltz (3/4), schottis, drone-based tunes. New ids.
22. Germanic: waltz (3/4), landler (3/4), polka (2/4), zwiefacher (alternating 3/4 and 2/4), marsch. New ids.
23. World-Europe: flamenco-buleria (12-beat compas), flamenco-rumba, musette-waltz, klezmer-freylekhs, fado, tarantella (6/8). New ids.
24. MENA: maqsum, baladi, saidi, malfuf, ayoub, masmoudi, chaabi, khaleeji, rai, dabke. New ids.
25. South-Asian: bhangra, bollywood-pop, filmi-classic, qawwali, indian-fusion, desi-hip-hop. New ids.
26. Cinematic: trailer-hybrid, epic-ostinato, emotional-piano, suspense-pulse, action-percussion, fantasy-orchestral, ambient-score, western-score. New ids.

Do not include Turkish genres (a rule for Kantus).

=== 3. _datasets: real players to measure (do this first) ===
Find open datasets of real musicians playing, which I can download and measure. Most wanted:
1. bass played by people, in any genre above;
2. drums played by people for metal, odd meters (5/8 to 13/8) and electronic styles;
3. keys beyond pop piano: Rhodes and organ comping, clavinet, gospel, neo-soul, jazz comping, montuno, reggae skank, house stabs;
4. lower priority: synth sequences and arpeggios, choir, pads.

For each dataset give:
- name, official page URL, who made it, year, paper if any;
- licence, quoted word for word from the official page, with the URL of the page that states it; whether commercial use is allowed; whether derived statistics may be published;
- size (files, hours), instruments, genres (map them to the genre folders above);
- how the notes were made: played live on a MIDI instrument, transcribed from audio by hand, transcribed by an algorithm, programmed in a DAW, or synthetic. This matters most;
- whether timing is left as played (not quantised), and whether velocities are real;
- annotations (beats, downbeats, chords, sections, style labels), format and download size.

Rules:
- Only datasets with an official page you can link.
- Never guess a licence. Write "not stated" when the page has none.
- Record each licence, but never leave a source out because of it: Kantus is Doc's own DAW and is never shipped or given to anyone, so a licence never rules a source out (rule of 2026-11-30). The licence columns stay as a record only.
- Skip what is already in use: Groove MIDI Dataset, E-GMD, MAESTRO, POP909.
- Slakh2100 and Lakh MIDI are mostly programmed, not played. Mark them so if you list them.
- List anything you could not find under gaps.md. Never fill a gap with a weak match.

=== 4. <Genre>/genre.md: the genre as a band ===
For each style:
- tempo range, meter and grouping, feel (straight, swing amount such as "long eighth about 60%", shuffle, half-time), typical song forms with section lengths in bars;
- interplay: who locks with whom (kick and bass), who leaves room for whom, call and response;
- the section arc: how each instrument changes from intro to verse, pre-chorus, chorus, bridge, breakdown and outro (density, register, dynamics, hats to ride, octave jumps, drop-outs, who rests);
- how songs in this style start and end (count-ins, pickups, final hits, ring-outs, fade);
- band-level fake signs: what makes a programmed band in this style sound fake;
- 2 to 4 well-known recordings that show it (artist and title only);
- sources (books, method courses, lessons, interviews: author and title) and a confidence of high, medium or low per section.
Then, once per genre, two original test charts in a typical key: an 8-bar verse and an 8-bar chorus, one chord symbol per bar. Odd-meter and folk genres state the meter and grouping of each chart.

=== 5. <Genre>/<Instrument>/playbook.json: one card per style ===
A JSON array, one card per listed style, in the order listed, written for this folder's instrument:
{
  "id": "Funk/Bass/70s-funk",
  "genre": "Funk", "instrument": "Bass", "style": "70s-funk",
  "app_id": "funkSlap",
  "also_called": [],
  "era_region": "US, about 1968-1979",
  "tempo_bpm": [90, 115],
  "meters": [{"meter": "4/4", "grouping": "4+4+4+4"}],
  "feel": "straight | swing | shuffle | half-time | double-time | aksak | free",
  "swing": "none, or how much, e.g. 'light, long eighth about 55-60%'",
  "setup": "the instrument and sound, e.g. P-bass, flatwounds, fingers; kit pieces; Rhodes Mk I",
  "skeleton": "the basic figure in words, beat by beat",
  "figure_length_bars": 2,
  "repetition": "how strictly the figure repeats",
  "variation": "what changes from pass to pass, and how much",
  "phrase_ends": "what happens in the last bar or beats of a 4- or 8-bar phrase, and how often",
  "sections": {"intro": "", "verse": "", "pre_chorus": "", "chorus": "", "bridge": "", "breakdown": "", "solo": "", "outro": ""},
  "dynamics": "where the accents and ghost notes go",
  "register": "lowest and highest usual MIDI notes (middle C = 60 = C3), or n/a",
  "harmony": "pitched parts: chord tones, approach notes, voicings, scale or mode",
  "interplay": "what this part locks with, and what it leaves room for",
  "fake_signs": ["3 to 6 things that make a programmed part in this style sound fake"],
  "references": [{"artist": "", "title": "", "why": "what to listen for"}],
  "sources": [{"source": "author, title, year", "url": "", "supports": "which fields"}],
  "confidence": {"skeleton": "high", "sections": "medium", "harmony": "low"}
}
What the skeleton describes depends on the instrument:
- Drums: kick, snare, hats or ride, other voices, and what changes on fills.
- Bass: which chord tones fall on which beats, and how the bass lines up with the kick.
- Keys: comping rhythm, voicing type, register, what each hand does.
- Synth: the line or pad, its rhythm, sound type, arpeggio or gate pattern.
- Round 2: Percussion (each instrument's strokes), Guitar (strum or comping pattern), Horns and Strings (section size, stabs, pads, lines), Voices (backing or choir role), Lead (melodic role, phrasing, ornaments, scale or mode).

=== 6. <Genre>/<Instrument>/figures.md: example figures (structure only) ===
Figures are idioms, not performances: no humanised timing. For every style write three blocks:
- Drums and Percussion: grooveA (the main 1 or 2 bar figure), grooveB (the same figure varied in 1 to 3 steps), fill1Bar.
- All other instruments: verseCell1 (the main figure), verseCell2 (the same figure varied in 1 to 3 steps), turnaround (the last 2 beats before a new section).
Then, for the genre's first style and for every style that has a Kantus id, also write verse8 and chorus8 over the genre's test charts. They follow the phrase shape real players use:
- bars 1, 2, 5 and 6 play the anchor figure;
- bars 3 and 7 change 1 to 3 steps;
- bar 4 has a small fill or turnaround in its last beat or last group;
- bar 8 has a bigger fill into the next section;
- the chorus lifts over the verse;
- a crash only on bar 1 of a section or after a big fill.
A walking bass is the exception: it plays a new line every bar, chord tones on beats 1 and 3, approaches on 2 and 4.

Block format (strict):
```pattern
style: <id>
genre: <Genre folder>
subgenre: <style name from part 2>
part: <part name from above>
meter: 4/4
grouping: 4+4+4+4
grid: 16th
tempo: 96-104
progression: | Am | F | C | G | Am | F | C | G |
roles: | anchor | anchor | varied | smallFill | anchor | anchor | varied | bigFill |
register: MIDI 28..55
kick      : | 9...'....'7...'.... | ...one bar per | ... |
snare     : | ....'7...'....'7... | ... |
hatClosed : | 5.5.'5.5.'5.5.'5.5. | ... |
```
- grid is 16th, 8th or 16th-triplet (use 16th-triplet for swing and shuffle). Steps per bar: 16 for 4/4 on 16th, 12 for 3/4 or 6/8, 14 for 7/8, 18 for 9/8, 22 for 11/8, 26 for 13/8, 10 for 5/8, 20 for 5/4, 28 for 7/4, 8 for 2/4 or 2/2 on 16th; 24 for 4/4 on 16th-triplet.
- roles and progression lines appear only on verse8 and chorus8. register appears on bass, keys and synth blocks.
- Drum lanes: piece names only from: kick snare sideStick snareGhost snareRim hatClosed hatPedal hatOpen ride rideBell crash china tomHigh tomMid tomLow clap rim shaker tambourine. Write one character per step: . is a rest, 1-3 a ghost, 4-6 normal, 7-9 an accent. Put ' between groups and | between bars. hatClosed and hatOpen never sound on the same step. A fill1Bar ends with one extra landing step after the last bar: |9|. One drummer has two hands and two feet, so never more than 2 hand hits on one step.
- Bass, keys and synth lanes: space-separated tokens, one per step.
  - Chord-relative degrees: R b2 2 b3 3 4 b5 5 #5 6 b7 7 9 11 13.
  - 8 is an octave up, -8 an octave down, A a chromatic approach to the next chord's root.
  - ~ holds the previous note, . is a rest, x is a dead note.
  - Add `degrees: key` to the header when degrees are relative to the key tonic (modal riffs).
- Lane names:
  - bass: bass;
  - keys: keysLH[voicing] and keysRH[voicing], with voicing from mono, shell, open5, triad, cluster, unison+12 or unison+19 (stack degrees with +, for example 3+b7+9);
  - synth: synth[voicing].
  - round 2: guitar[voicing], horns[voicing], strings[voicing], voices[voicing] and lead (single line, degrees: key), using the same token grammar; percussion uses drum-style lanes named after the instrument (for example congaOpen, congaSlap, bongoHigh, cowbell, clave, shaker, darbukaDum, darbukaTek, bodhran).
  - Under every pitched lane add a velocity lane named <lane>Vel, with one token per step: a digit 1-9 on attack steps and . elsewhere.
- Under every block write one line saying what changes in bars 3, 4, 7 and 8 (or in the variation), and for chorus8 what lifts.

=== 7. <Genre>/<Instrument>/sources.md ===
- Real-player datasets from _datasets that cover this genre and instrument, with how their notes were made.
- The books, courses, lessons and interviews the playbook relies on (author and title).
- What you are unsure about.

=== 8. RULES FOR EVERYTHING ===
- Describe in your own words and write original figures in the idiom. Never transcribe specific songs.
- Never invent a source, a link or a licence. When unsure, say so and mark the confidence low.
- Numbers are typical ranges, not exact values.
- No em dashes or arrow characters anywhere. Middle C is MIDI 60 (C3).
- Before finishing each figures.md, check every block yourself: every bar of every lane has exactly the right number of steps; anchor bars are identical within a player; varied bars differ from the anchor by 1 to 3 steps; hats and hands obey the rules above.
- Before a folder is done: playbook.json parses, has one card per listed style in order with no repeated id, and every card has sources or says "no source found" with low confidence; figures.md has every required block; sources.md lists every source the cards cite and the datasets whose covers name this folder.
- When everything is done, README.md lists every genre and instrument with its status and counts, and every entry in index.json is "done".
~~~~
