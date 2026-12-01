# SessionBank Gaps and Uncertainties

Updated: 2026-11-30 (Round 1 complete: 94 of 94 folders; Round 2 in progress: 103 of 112).

## 1. Real-Player Dataset Gaps (`_datasets`)

These priority categories from Part 3 have no open, verified, unquantised real-player dataset that meets Kantus's requirements (especially for commercial-safe timing and velocity measurement):

1. **Real human electric bass MIDI/note datasets outside Jazz**:
   - Jazz upright bass is covered by FiloBass (Zenodo says CC BY 4.0, but the companion site says non-commercial research only; use the stricter terms), Steve Gilmore Aligned Basslines, Ray Brown Aligned Basslines, and JTD onsets. The 2026 Lucerne Groove Library (OSF `sfwcg`) adds 444 hand-transcribed 8-bar pop/rock/funk/soul/disco/metal/hip-hop basslines, but its OSF page states no licence (`not stated`). IDMT-SMT-Bass-Single-Track has only 17 multi-style lines under CC BY-NC-ND 4.0.
   - **Missing**: No open, live-MIDI or verified note-aligned real-player electric bass dataset with real velocities exists for **Pop (modern/80s/city-pop), Metal, Punk, Reggae/Caribbean, Afrobeat/African, Latin tumbao, Gospel, Country, Balkan, or Celtic**. Isolated audio stems exist in MoisesDB and MedleyDB (both CC BY-NC-SA 4.0, non-commercial only) and require pitch/onset extraction.
2. **Real human drums for Metal, Odd Meters (5/8 to 13/8), and Human-Played Electronic Styles**:
   - **Metal**: ADTOF (359 h, CC BY-NC-SA 4.0, crowdsourced rhythm-game charts, no velocities) and subsets of STAR Drums / Lucerne include metal tracks, but there is **no open, commercially usable live e-kit MIDI dataset of real metal drummers** (blast beats, double-kick, djent, progressive metal) with true microtiming and velocities.
   - **Odd meters (5/4, 7/8, 7/4, 9/8, 11/8, 13/8)**: Global Grooves v1.0 (CC BY 4.0) contains only 35 short abstracted percussion files (including only two Balkan files, 5/8 and 7/8). **No open real-drummer MIDI corpus exists for odd-meter drum kit playing** (ProgRock, ProgMetal, Balkan, MENA).
   - **Electronic styles played by humans**: IDMT-SMT-Drums has an 11-track synthesized TechnoDrum subset (CC BY-NC-ND 4.0). **No open live-drummer or live-pad MIDI dataset exists for breakbeat, jungle, drum-and-bass, UK garage, house, or techno**.
3. **Keys beyond pop and classical piano**:
   - Solo jazz piano is covered by PiJAMA (CC BY-NC 4.0) and jazz trio piano soloing by JTD (MIT). Classical piano is covered by ATEPP, ASAP, and Aria-MIDI.
   - CONLON ASF-4 contains Rhodes and Hammond organ tracks in Acid Jazz/Soul/Funk, but it is quantized to 1/32 at 120 BPM and strictly academic-only.
   - **Missing**: **No open, unquantised real-player MIDI dataset** was found for **Rhodes electric piano comping, Hammond organ comping, Clavinet funk, Gospel piano/organ, Neo-Soul extended comping, Salsa/Son montuno, Reggae skank/bubble organ, or House piano/organ stabs**.
4. **Synth sequences, arpeggios, pads, and expressive modulation**:
   - CONLON HP-10 provides quantized academic-only pop/trance synth MIDI.
   - **Missing**: **No open real-player MIDI dataset** of live-performed synth basslines, arpeggio performances, pad swells, or expressive mod-wheel/aftertouch control data was found.
5. **Commercial licensing gap across multitrack studio audio**:
   - Virtually all real full-band studio multitrack datasets (MoisesDB, MedleyDB, MDB Drums, IDMT-SMT-*, IEMP, Saraga, ADTOF, Dagstuhl ChoirSet, Choral Singing Dataset) carry Non-Commercial (NC) licences. Only derived, non-copyrightable musical knowledge or commercially licensed datasets (FiloBass, Drum Groove Timing Corpora, JTD annotations, GuitarSet, BRID, Candombe, WJazzD, Global Grooves) can be used directly without commercial licensing restrictions.

### 1b. Bass hunt results (`_datasets/bass/`)

- **36 sources** recorded and verified, with coverage and permission routes.
- **Best note-plus-feel:** Lucerne Groove Library (no corpus licence), FiloBass (non-commercial), IDMT-SMT-Bass-Single-Track (CC BY-NC-ND), Weimar Jazz Database (ODbL), Jazz Trio Database bass onsets (MIT), GigaMIDI (CC BY-NC, partial and scraped).
- **Real timing and dynamics, audio only:** MUSDB18 and MUSDB18-HQ, MedleyDB 1.0 and 2.0, MoisesDB, the Cambridge-MT libraries, Wikiloops.
- **Genres with nothing:** Balkan, Celtic, Nordic, Germanic, MENA, South-Asian.
- **Genres with no note-data source:** Ballad-Songwriter, Cinematic.
- **Permission:** 30 of 36 sources need a written request. `_datasets/bass/permissions.md` lists who to ask and the published address where one exists.
- **No source is both commercially clean and verified for real bass outside jazz, rock, pop and the stem libraries.** The non-commercial stem libraries remain the only broad source for Latin, Caribbean, African and Gospel bass audio.

## 2. Per-Folder Gaps

### Pop/Drums
- No real-player live-MIDI dataset specifically covers **k-pop**, **j-pop**, or **city-pop** drum grooves (with their distinct section-switching, tight linear fills, or 1980s Tokyo studio pocket). Each card carries an explicit no-dedicated note, and every field that rests on it is marked `low`; fields still supported by general pop or production methods stay at `medium`.

### Pop/Bass
- No open, commercially licensed live-MIDI dataset covers modern pop synth-bass/electric-bass interplay, **k-pop**, **j-pop**, or **city-pop** slap/finger bass lines. Published method-book coverage for `k-pop` and `j-pop` bass idioms is limited; every field that rests on a no-dedicated note is marked `low`, and general method-book fields stay at `medium`.

### Pop/Keys
- Pop piano comping is broadly covered by method books, but open real-player datasets for non-classical pop keyboard styles (80s DX7 electric piano, city-pop Rhodes/FM voicings, k-pop/j-pop dense pop voicings) are missing. Aria-MIDI covers solo piano rather than band comping. K-pop, J-pop, and city-pop cards carry explicit no-dedicated notes, with those fields marked `low`; harmony stays `high` where method books support the voicings.

### Pop/Synth
- No open real-player MIDI dataset covers pop synth arpeggios, sidechain-style pad pulses, 80s poly-synth brass stabs, or k-pop/j-pop/city-pop synth layers. Sources rely primarily on synthesis/arrangement books and sound-design guides rather than empirical corpora. K-pop, J-pop, and city-pop cards carry explicit no-dedicated notes, with those fields marked `low`.

### Rock/Drums
- No dedicated method or real-player dataset covers **garage-rock** section behaviour or **pop-punk** section behaviour; those fields are `low`. **Post-rock** is the largest gap: no dedicated source covers its slow-build skeleton or section arc, so skeleton and sections are `low`. Classic rock, punk and halftime rock map to Kantus ids; the rest have no matching player yet.

### Rock/Bass
- No dedicated rock bass method exists beyond general electric-bass technique. Section behaviour for classic-rock, hard-rock, garage-rock, punk, pop-punk, grunge, halftime-rock and southern-rock rests on a no-dedicated note and is `low`. **Post-rock** also lacks a dedicated source for skeleton, sections and harmony, so those fields are `low`. The 2026 Lucerne library covers rock bass lines but states no licence on OSF, so its notes are used for structure, not shipped.

### Rock/Keys
- No dataset in `_datasets` covers Rock/Keys. Garage-rock, punk and pop-punk section behaviour is `low`; pop-punk, grunge, halftime-rock and post-rock also lack a dedicated keyboard source for skeleton, so those fields are `low`. Classic-rock and hard-rock carry the two mapped Kantus ids.

### ProgRock/Drums
- No dedicated source covers the math-rock format beyond the combined 4/4+7/8 cycle documented in `figures.md`. The six cards are split by meter as required, and `prog-5-4` carries the `rock` odd-meter layer id. The math-rock bass skeleton and the math-rock keys skeleton/sections rest on no-dedicated notes and are `low` in those folders.

### ProgRock/Synth
- No dataset in `_datasets` covers ProgRock/Synth, and no dedicated synth method covers these odd-meter idioms. All six cards carry a no-dedicated note and mark skeleton and sections `low`. Synth has no mapped Kantus id in this genre.

### Metal/Drums
- Doom-metal interplay, sludge and nu-metal skeleton/sections/interplay, djent skeleton/sections/interplay, and power-metal sections lack dedicated metal-drum transcriptions and are `low`. Thrash, death, black and the three prog-metal meters are supported by metal-drum methods and the ADTOF/Lucerne material.

### Metal/Bass
- Sludge, djent and nu-metal lack a dedicated bass transcription for skeleton and sections; power-metal, metalcore and all three prog-metal meters lack one for sections. Those fields are `low`. Every card states how the bass covers the guitar riff.

### Metal/Keys
- Almost every card lacks a dedicated keyboard transcription for skeleton and sections; death-metal also lacks one for harmony. The three prog-metal cards are the only ones with no low field. Keys cover the riff through power-chord stabs, tremolo doubling or synth layers.

### Metal/Synth
- No dataset in `_datasets` covers Metal/Synth, and no dedicated synth method covers these idioms. All twelve cards mark skeleton and sections `low`; sludge, thrash, death-metal, metalcore and nu-metal also mark harmony `low`. Synth has no mapped Kantus id in this genre.

### Gospel/Drums
- Quartet lacks a dedicated drum transcription for skeleton; gospel-shuffle and worship lack one for sections. Those fields are `low`. Traditional-gospel carries the `gospel` id.

### Gospel/Bass
- Quartet lacks a dedicated bass transcription for skeleton; worship lacks one for skeleton and sections. Traditional-gospel carries the `gospel` id.

### Gospel/Keys
- Worship lacks a dedicated keyboard transcription for skeleton. Traditional-gospel carries the `gospelSoul` id. No dataset in `_datasets` covers Gospel/Keys.

### Gospel/Synth
- No dataset in `_datasets` covers Gospel/Synth, and no dedicated synth method covers these idioms. All six cards mark harmony `low`; quartet also marks skeleton `low`. Synth has no mapped Kantus id in this genre.

### Blues/Drums
- Jump-blues and soul-blues lack a dedicated drum transcription for sections and interplay, so those fields are `low`. Chicago-shuffle and slow-blues carry the `blues` and `shuffle` ids. No dataset covers Blues/Drums.

### Blues/Bass
- Soul-blues lacks a dedicated bass transcription for sections and interplay. Chicago-shuffle and slow-blues are covered by the general blues-bass literature; IDMT-SMT-Bass-Single-Track is the only mapped dataset.

### Blues/Keys
- Blues-rock and soul-blues lack a dedicated keyboard transcription for sections and interplay, so those fields are `low`. No dataset covers Blues/Keys.

### Electronic/Drums
- The IDMT drum dataset and the dance-music manuals support the club styles. IDM, psychill and ambient have no dedicated drum transcription, so their skeleton and interplay are `low`; sections stay `medium` on the ambient and electronic-music literature. Drums carries `house`, `techno`, `minimal`, `electro`, `electronic`, `drumandbass` and `ukgarage`.

### Electronic/Bass
- No dataset covers Electronic/Bass; the lines rest on the production manuals. IDM, psychill and ambient are `low` on skeleton and interplay, with sections `medium`. Bass carries `pump`, `sequenced` and `synth808`.

### Electronic/Keys
- No dataset covers Electronic/Keys. IDM, psychill and ambient are `low` on skeleton and interplay, with sections `medium`. Keys carries `houseStabs`, `synthPad` and `modulatedPad`.

### Electronic/Synth
- CONLON covers synth data but is programmed and quantised, so real feel cannot come from it; the folder says so. IDM, psychill and ambient are `low` on skeleton and interplay, with sections `medium`. Synth carries `pump`, `padPulses`, `arpUp`, `arpDown`, `arpUpDown`, `arpRandom` and `sequencedBass`. The IDM card states 7/8 (4+4+6) alongside 4/4, while its figures stay in 4/4 as the brief requires.

### Balkan/Drums
- Global Grooves covers Balkan/Drums but only with 35 hand-transcribed percussion patterns, and it does not cover 11/8, 9/8 or 13/8. Ruchenitsa and paidushko are supported by the 7/8 and 5/8 dataset material; elenino-horo by Goldberg's drumming study; cocek by Silverman. Lesnoto marks skeleton, sections and interplay `low`; romanian-hora, sirba and kalamatianos mark sections and interplay `low`.

### Balkan/Bass
- No dataset covers Balkan/Bass. Lesnoto, romanian-hora, sirba and kalamatianos mark skeleton, sections and interplay `low`; the other eight styles rest on the dance and brass-band literature for metre, accent and form, not on measured bass lines.

### Balkan/Keys
- No dataset covers Balkan/Keys. Lesnoto, romanian-hora, sirba and kalamatianos mark all four fields `low` (skeleton, sections, harmony, interplay). The accordion-led styles rest on the Bulgarian and Roma brass-band studies for the group-head accents and chord rhythm.

### MENA/Drums
- MaqamWorld, Mary Ellen Donald and Hossam Ramzy document the core iqa' cycles, so maqsum, baladi, saidi, malfuf, ayoub and masmoudi are supported. Chaabi, rai and dabke lack a dedicated drum transcription for skeleton and interplay, and khaleeji lacks one for interplay, so those fields are `low`. No dataset covers MENA/Drums.

### MENA/Bass
- Every card marks skeleton and interplay `low`: there is no dedicated MENA bass method and no dataset. The lines follow the iqa' dums and the maqam tonal center, with microtonal inflections approximated rather than measured.

### MENA/Keys
- Every card marks skeleton and interplay `low`. Keys follow the maqam family and answer the vocal, but no dedicated MENA keyboard transcription exists in the sources used. No dataset covers MENA/Keys.

### MENA/Synth
- Every card marks skeleton, harmony and interplay `low`: there is no MENA synth dataset or method. Synth carries pads, pulses or lead lines as original scaffold material only.

### Celtic/Drums
- The bodhran method and the Irish traditional-music literature support the reel, jig, slip-jig, slide, hornpipe, polka and march skeletons. Strathspey lacks a dedicated bodhran transcription, so its skeleton is `low`. No dataset covers Celtic.

### Celtic/Bass
- Every card marks skeleton `low`: there is no dedicated Celtic session-bass method and no dataset. The tune-form, phrase-join and section descriptions come from the traditional-music literature and recordings, not from measured bass lines.

### Celtic/Keys
- Piano and accordion accompaniment rests on the traditional-music literature. Strathspey lacks a dedicated keyboard transcription, so its skeleton is `low`. No dataset covers Celtic keys.

### World-Europe/Drums
- Flamenco buleria and rumba are supported by Graf-Martinez's guitar method, which documents the compas directly. Musette-waltz lacks a dedicated drum source for skeleton and interplay; klezmer-freylekhs for skeleton; fado for skeleton and interplay; tarantella for skeleton and interplay. No dataset covers these three Round 1 folders.

### World-Europe/Bass
- The same four styles carry the same `low` fields as Drums: musette-waltz (skeleton, interplay), klezmer-freylekhs (skeleton), fado (skeleton, interplay), tarantella (skeleton, interplay). The two flamenco styles are supported by the guitar method and recordings. No bass dataset covers World-Europe.

### World-Europe/Keys
- Musette-waltz is `low` on harmony and interplay; klezmer-freylekhs on skeleton; fado on skeleton; tarantella on skeleton, harmony and interplay. Flamenco buleria and rumba stay at medium/high on Graf-Martinez. No dataset covers World-Europe/Keys.

### Germanic/Drums
- No dataset covers Germanic and no dedicated Germanic rhythm-section method was found. All five cards are `low`: waltz, landler, zwiefacher and marsch on skeleton and interplay; polka on skeleton only. No field is marked `high`.

### Germanic/Bass
- All five cards are `low`: waltz, landler, zwiefacher and marsch on skeleton and interplay; polka on skeleton only. There is no Germanic bass note data.

### Germanic/Keys
- All five cards are `low`: waltz, landler, zwiefacher and marsch on skeleton and interplay; polka on skeleton only. Voices named are piano accordion, piano and brass-band block chords. No dataset covers Germanic.

### South-Asian/Drums
- Dhol is supported by Schreffler and qawwali by Qureshi. Indian-fusion and desi-hip-hop have no dedicated drum transcription, so both mark skeleton, sections and interplay `low`. No dataset covers South-Asian Drums.

### South-Asian/Bass
- Bhangra and qawwali mark skeleton `low`; indian-fusion marks skeleton and sections; desi-hip-hop marks skeleton, sections and harmony. No South-Asian bass note data exists.

### South-Asian/Keys
- Indian-fusion marks skeleton and sections `low`; desi-hip-hop marks skeleton, sections and harmony. Bhangra, bollywood-pop, filmi-classic and qawwali are supported at medium/high by the dhol, film and qawwali literature.

### South-Asian/Synth
- Every card carries `low` fields. Bhangra, bollywood-pop and filmi-classic mark skeleton and harmony; qawwali marks skeleton, sections and harmony; indian-fusion marks skeleton and sections; desi-hip-hop marks skeleton, sections and harmony. There is no South-Asian synth dataset or method.

### Cinematic/Drums
- Every card marks interplay `low` because no film-scoring drum dataset exists; trailer-hybrid, emotional-piano and ambient-score also mark skeleton `low`. No dataset covers Cinematic/Drums.

### Cinematic/Bass
- Trailer-hybrid marks skeleton `low`; suspense-pulse and ambient-score mark skeleton and harmony `low`. No dataset covers Cinematic/Bass.

### Cinematic/Keys
- ATEPP, ASAP and Aria-MIDI support piano register and dynamics but are classical solo-piano corpora, not film sessions. Trailer-hybrid marks skeleton and harmony `low`; suspense-pulse marks harmony; ambient-score marks skeleton and harmony. Emotional-piano is the only fully supported card.

### Cinematic/Synth
- Seven cards carry `low` fields. Trailer-hybrid, suspense-pulse and ambient-score mark skeleton and harmony; epic-ostinato, action-percussion and western-score mark harmony; emotional-piano marks skeleton. Four fields were corrected from medium to low during review. No dataset covers Cinematic/Synth.

### Nordic/Drums
- No dataset covers Nordic and no dedicated Nordic rhythm-section method was found, so every card carries `low` fields. Polska is `low` on sections and interplay; halling on skeleton, sections and interplay; waltz, schottis and drone-tunes on sections and interplay, with drone-tunes also `low` on skeleton. The polska's uneven triple pulse is described from the folk-music literature, not measured.

### Nordic/Bass
- Every card is `low` somewhere. Polska is `low` on sections and harmony; halling on skeleton, sections and harmony; waltz on sections; schottis and drone-tunes on sections and harmony, with drone-tunes also `low` on skeleton. There is no Nordic bass note data.

### Nordic/Keys
- Every card is `low` somewhere: polska on sections and harmony; halling on skeleton, sections and harmony; waltz on sections; schottis and drone-tunes on sections and harmony, with drone-tunes also `low` on skeleton. Voices named are harmonium, accordion and piano. No dataset covers Nordic keys.

### Hip-Hop/Drums
- Boom-bap is supported by the Lucerne hip-hop transcriptions and the sample-based production literature, and carries the `boombap` id. G-funk, southern-bounce, drill, lo-fi and jazz-rap lack a dedicated drum transcription for skeleton and interplay, and phonk also lacks one for sections, so those fields are `low`. G-funk, trap and lo-fi carry the `hiphop`, `trap` and `lofi` ids.

### Hip-Hop/Bass
- Boom-bap and trap are supported by the Lucerne transcriptions and the 808 programming literature. G-funk lacks a dedicated bass source for skeleton; southern-bounce, drill, lo-fi and jazz-rap for skeleton and interplay; phonk for skeleton, sections and interplay. Trap carries the `synth808` id.

### Hip-Hop/Keys
- Every card marks skeleton `low` because no dedicated hip-hop keyboard transcription exists; phonk also marks sections and interplay. Jazz-rap harmony is supported by Levine's jazz piano method. No Keys card has a mapped Kantus id.

### Hip-Hop/Synth
- Every card marks skeleton `low`; g-funk, trap and drill also mark interplay, and phonk adds sections. There is no hip-hop synth dataset or method in `_datasets`. Synth has no mapped Kantus id in this genre.

### Disco-Dance/Drums
- Disco itself is supported by the dance-music manuals and the drum methods, so it carries no `low` field and the `disco` id. The six later styles lack a dedicated drum transcription for at least one field: philly-disco (variation, phrase ends), hi-nrg (skeleton, interplay, dynamics), italo-disco (skeleton, interplay, variation), eurodance (skeleton, variation), nu-disco (skeleton, sections, variation) and french-touch (skeleton, interplay, variation).

### Disco-Dance/Bass
- Disco is fully supported and carries the `discoOctave` id. Philly-disco is `low` on variation and phrase ends; hi-nrg and eurodance on skeleton and variation; italo-disco on skeleton, harmony and interplay; nu-disco on skeleton and sections; french-touch on skeleton, harmony and interplay.

### Disco-Dance/Keys
- Disco carries no `low` field and the `rhythmicChords` id. Philly-disco is `low` on skeleton, variation and phrase ends; hi-nrg and eurodance on skeleton and variation; italo-disco and french-touch on skeleton, harmony and variation; nu-disco on skeleton, sections and variation.

### Disco-Dance/Synth
- No dataset covers Disco-Dance synth and no dedicated synth method addresses these idioms. Every card marks skeleton and variation `low`; hi-nrg, italo-disco, eurodance and french-touch also mark harmony, and nu-disco marks sections and harmony. Synth has no mapped Kantus id in this genre.

### Country/Drums
- Bluegrass has no drummer, so its kit adaptation is `low` on skeleton and interplay; americana and folk-rock lack a dedicated drum method, so they are `low` on the same fields. The honky-tonk, western-swing, outlaw, modern and ballad cards rest on the country drum methods. Country-two-beat carries the `country` id.

### Country/Bass
- Bluegrass, americana and folk-rock lack a dedicated bass method for skeleton and interplay, so those fields are `low`. Country-two-beat carries the `countryTwoBeat` id; the western-swing walking line and the modern root-fifth pocket are supported by Letsch and Rosier.

### Country/Keys
- Americana and folk-rock lack a dedicated keyboard source for skeleton, so those fields are `low`. Honky-tonk carries the `brokenChords` id; the saloon broken chord and the modern add9 pad are drawn from the country keyboard methods and Harrison.

### Ballad-Songwriter/Drums
- Every card marks `variation` low because no played ballad drum dataset with note data exists; MedleyDB and MoisesDB carry audio only. Chamber-pop also marks `interplay` low because its kit is a production texture rather than a fixed role. Piano-ballad carries the `ballad` id.

### Ballad-Songwriter/Bass
- Every card marks `variation` low for the same reason: no ballad bass note data exists in `_datasets`, only stem audio. Chamber-pop also marks `interplay` low. Ballad-6-8 carries the `balladSustain` id.

### Ballad-Songwriter/Keys
- Ballad-6-8, waltz-3-4, folk-singer-songwriter and chamber-pop mark `variation` low; piano-ballad and acoustic-ballad are fully supported by Harrison's *Pop Piano Book*. Piano-ballad carries `balladPiano` and acoustic-ballad carries `balladArpeggios`.

### Brazilian/Drums
- Da Fonseca and Weiner and Uribe support the bossa and samba kit skeletons, and BRID covers the samba feel. Partido-alto, MPB and samba-funk lack a dedicated drum transcription for section pacing, and forró lacks one for sections and interplay, so those fields are `low`. Bossanova carries the `bossa` id and samba carries `samba`.

### Brazilian/Bass
- No Brazilian bass method or dataset covers every style. Batucada has no bass tradition at all, so all four fields are `low`; partido-alto, forró and the MPB and samba-funk forms lack a dedicated source for sections and interplay; baião lacks one for sections. Bossa and samba are supported by the Brazilian rhythm methods and BRID. No Bass card has a mapped Kantus id.

### Brazilian/Keys
- Bossa-nova and samba lack a dedicated keyboard transcription for section pacing, and batucada has no keyboard tradition, so all four fields are `low`. Partido-alto, baião, forró, MPB and samba-funk lack a dedicated source for sections. Every Keys `app_id` is null.

### Caribbean/Drums
- MDB Drums and the reggae method books support the one-drop, rockers and steppers skeletons. Dub lacks a dedicated transcription for section pacing, and dancehall and zouk lack one for both skeleton and sections, so those fields are `low`. Reggae-one-drop carries the `reggae` id.

### Caribbean/Bass
- Friedland's *Reggae Bass* carries the reggae family and ska. Soca, calypso and zouk have no dedicated bass transcription, so their skeletons are `low`. Reggae-one-drop carries the `reggaeOneDrop` id.

### Caribbean/Keys
- Peart's reggae keyboard method supports the skank and bubble vocabulary. Dub lacks a dedicated keyboard source for sections; dancehall lacks one for skeleton and sections; soca and calypso lack one for skeleton. Those fields are `low`. Reggae-one-drop carries the `reggaeSkank` id.

### Caribbean/Synth
- No dataset covers Caribbean synth and no dedicated synth method addresses these idioms. Every card marks skeleton and sections `low`; dub, dancehall and zouk were corrected from medium to low during review. Synth has no mapped Kantus id in this genre.

### African/Drums
- No dataset covers African drum kit; Global Grooves and IEMP cover percussion only. Afrobeat is the only card without a `low` field beyond highlife, because Tony Allen's autobiography and Veal's Fela study document the kit role directly. Afrobeats, mbalax and amapiano are `low` on skeleton and interplay; juju, soukous and ethio-jazz on skeleton; gnawa on skeleton, sections and interplay. Afrobeat carries the `afrobeat` id.

### African/Bass
- No played African bass data exists in `_datasets`. Only highlife reaches `high` on skeleton, because Collins documents the guitar-and-bass mainline. Afrobeat, juju, soukous and ethio-jazz are `low` on skeleton; afrobeats, mbalax and amapiano are `low` on skeleton and harmony; gnawa is `low` on skeleton and sections. Afrobeat carries the `afrobeat` id.

### African/Keys
- No dataset covers African keys. Only highlife reaches `high` on skeleton. Afrobeats (skeleton, sections, harmony), soukous and mbalax (skeleton, harmony), gnawa (skeleton, sections) and amapiano, juju, ethio-jazz and afrobeat (skeleton) carry `low` fields. Afrobeat carries the `rhythmicChords` id.

### African/Synth
- No dataset covers African synth and no dedicated synth method addresses these idioms. Every card marks skeleton `low`; six also mark harmony, and gnawa marks sections. Synth has no mapped Kantus id in this genre.

### Jazz/Drums
- Gypsy-jazz and the 7/4 and 11/4 fusion cards lack a dedicated drum transcription for every field, so those fields are `low`. Swing, bebop, hard-bop, big-band and the straight-eighth styles are covered by jazz-drum methods and the JTD/WJazzD material.

### Jazz/Bass
- The 7/4 and 11/4 fusion cards lack a dedicated walking or fusion bass transcription, so every field is `low`. Swing carries `uprightJazz` and two-feel carries `jazzTwoFeel`; FiloBass and JTD supply the measured bass behaviour.

### Jazz/Keys
- Gypsy-jazz and the 7/4 and 11/4 fusion cards lack a dedicated keyboard transcription, so every field is `low`. Swing carries the `jazzComp` id and is backed by the Levine method and the jazz datasets.

### Jazz/Synth
- No dataset covers Jazz/Synth and no dedicated synth method covers these idioms. Every card marks skeleton, sections and interplay `low`; new-orleans-second-line, gypsy-jazz and big-band also mark harmony `low`. Synth has no mapped Kantus id in this genre.

### Latin/Drums
- Bolero, cumbia and merengue lack a dedicated drum transcription for skeleton and interplay; bachata, reggaeton, tango and latin-pop lack one for interplay; latin-pop also lacks one for skeleton. Those fields are `low`. Salsa is backed by the IEMP son/salsa corpus and the MDB Drums set, and carries the `latin` id.

### Latin/Bass
- Cumbia, merengue and latin-pop lack a dedicated bass source for skeleton and harmony; reggaeton and tango lack one for harmony. Those fields are `low`. Salsa carries the `latinTumbao` id and is the only Latin folder with a real-player dataset (IEMP, audio and onsets, non-commercial).

### Latin/Keys
- Cumbia, merengue and latin-pop lack a dedicated keyboard source for skeleton and harmony; bolero has no dedicated method for its arpeggiated skeleton, now `medium`. Salsa carries the `latinMontuno` id. No dataset covers Latin/Keys.

### Latin/Synth
- No dataset covers Latin/Synth and no dedicated synth method covers these idioms. Every card carries a no-dedicated note; salsa, son-montuno, cha-cha-cha, mambo, bolero, bachata and tango mark skeleton `low`, and cumbia, merengue and latin-pop mark skeleton and harmony `low`. Synth has no mapped Kantus id in this genre.

### Funk/Drums
- P-funk, Minneapolis funk, go-go and boogie lack a dedicated drum transcription for their skeleton and interplay, so those fields are `low`. 70s funk is covered by the James Brown rhythm-section literature and carries the `funk` id.

### Funk/Bass
- P-funk, Minneapolis funk and go-go lack a dedicated bass transcription for skeleton and interplay, so those fields are `low`. 70s funk is covered by funk-bass methods and carries the `funkSlap` id.

### Funk/Keys
- P-funk, Minneapolis funk and go-go lack a dedicated keyboard transcription for skeleton and interplay, so those fields are `low`. 70s funk and jazz-funk carry the two mapped ids.

### Funk/Synth
- No dataset in `_datasets` covers Funk/Synth, and no dedicated synth method covers these idioms. All seven cards carry a no-dedicated note and mark skeleton and interplay `low`. Synth has no mapped Kantus id in this genre.

### Soul-RnB/Drums
- Contemporary R&B lacks a dedicated drum method for its sparse, sub-heavy section behaviour, so sections and interplay are `low`. Motown, Stax and neo-soul have dedicated transcription books and are mapped to the Kantus ids.

### Soul-RnB/Bass
- Philly-soul lacks a dedicated bass transcription for skeleton and sections; soul-ballad and new-jack-swing lack a dedicated bass source for skeleton; neo-soul lacks one for sections; contemporary R&B lacks one for skeleton and sections. Those fields are `low`. Motown and neo-soul carry the mapped ids.

### Soul-RnB/Keys
- Motown and Stax section behaviour is `low` because no dedicated keyboard transcription covers it; contemporary R&B lacks a dedicated source for skeleton and sections. Philly-soul and neo-soul carry the mapped ids.

### Soul-RnB/Synth
- No dataset in `_datasets` covers Soul-RnB/Synth, and no dedicated synth method covers these idioms. Every card carries a no-dedicated note, with skeleton, sections and interplay `low` where that note is the only support. Synth has no mapped Kantus id in this genre.

## 3. Round 2 Per-Folder Gaps

### Pop/Percussion
- No dataset covers Pop/Percussion and no dedicated pop percussion method exists. Interplay is `low` on synth-pop, power-ballad, k-pop, j-pop and city-pop; sections are `low` on k-pop, j-pop and city-pop. Layer stacking is described from production practice, not measured. Five cards also drop skeleton to `low` where only a no-dedicated note supports it.

### Pop/Guitar
- EGDB covers Pop/Guitar with performed electric-guitar onsets and pitches but no real velocities and no band context. Skeleton is `low` on acoustic-pop and power-ballad; sections and interplay are `low` on k-pop, j-pop and city-pop. No dedicated pop rhythm-guitar method exists for those styles.

### Pop/Horns
- No dataset and no dedicated pop horn-section method. Interplay is `low` on all ten styles; sections are `low` on k-pop, j-pop and city-pop; skeleton is `low` on dance-pop, indie-pop and acoustic-pop. Section size, mute choice and stab placement are inferred from records.

### Pop/Strings
- No dataset and no dedicated pop string-writing method. Interplay is `low` on all ten styles; sections are `low` on k-pop, j-pop and city-pop; skeleton is `low` on dance-pop and indie-pop. The bed-versus-hook role is an arranging inference.

### Pop/Voices
- No dataset and no dedicated pop backing-vocal method. Interplay is `low` on all ten styles; sections are `low` on k-pop, j-pop and city-pop. Stack sizes, vowels and cut-offs are inferred from records, not measured.

### Pop/Lead
- No dataset and no dedicated pop topline method. Interplay is `low` on all ten styles; sections are `low` on k-pop, j-pop and city-pop; skeleton is `low` on eight styles where only a no-dedicated note supports it. Hook phrasing and ornament choices are idiomatic reconstructions.

### Rock/Percussion
- No dataset and no dedicated rock session-percussion method. Garage-rock, grunge, halftime-rock and post-rock mark skeleton, sections and interplay `low`; punk and pop-punk mark sections and interplay `low`; hard-rock and alt-indie-rock mark sections `low`.

### Rock/Guitar
- GuitarSet and EGDB cover Rock/Guitar but are solo or click-track performances without band context and without real velocities. Grunge, halftime-rock and post-rock mark sections and interplay `low`; the riff skeletons are supported by the datasets.

### Rock/Voices
- No dataset and no dedicated rock backing-vocal method. Garage-rock, alt-indie-rock, halftime-rock and post-rock mark skeleton, sections and interplay `low`; punk, pop-punk, grunge and southern-rock mark sections and interplay `low`.

### Rock/Lead
- No dataset covers Rock/Lead. Garage-rock, punk, pop-punk, grunge, alt-indie-rock and post-rock mark sections and interplay `low`; halftime-rock also marks skeleton `low`; harmony is `low` on garage-rock, punk and grunge where only a no-dedicated note supports it.

### ProgRock/Guitar
- No dataset covers progressive-rock guitar and no dedicated progressive-rock or math-rock guitar method was found. Math-rock-mixed marks skeleton, sections and interplay `low`; the five odd-meter styles rest on general guitar methods for voicing and register.

### ProgRock/Lead
- No dataset covers progressive-rock lead guitar. Math-rock-mixed marks skeleton, sections and interplay `low`. Bends, vibrato and odd-meter phrasing are described as idiom, not measured.

### Metal/Guitar
- EGDB covers Metal/Guitar at genre level with performed onsets and pitches, no real velocities. Sludge marks sections, harmony and interplay `low`; black-metal marks harmony `low`; djent marks sections, harmony and interplay `low`; nu-metal marks harmony and interplay `low`. No dedicated doom, sludge, djent or nu-metal guitar method was found.

### Metal/Voices
- No metal vocal dataset and no dedicated extreme-vocal method beyond Melissa Cross's general technique. Every card marks sections, harmony and interplay `low`.

### Metal/Lead
- No metal lead transcription dataset. Interplay is `low` on every card; sludge, djent and nu-metal also mark sections and harmony `low`; black-metal marks sections `low`. Mechanics come from Stetina; style language is idiomatic reconstruction.

### Funk/Percussion
- No dataset and no dedicated funk hand-percussion method. P-funk marks sections and interplay `low`; minneapolis-funk marks interplay `low`; boogie marks skeleton and interplay `low`; go-go and jazz-funk mark interplay `low`.

### Funk/Guitar
- GuitarSet covers Funk/Guitar but is acoustic, unquantised and has no real velocities; it supports harmony and register only. P-funk marks sections and interplay `low`; minneapolis-funk marks sections and interplay `low`; boogie marks skeleton and interplay `low`. No electric funk rhythm-guitar dataset exists.

### Funk/Horns
- No dataset and no dedicated funk horn-section method. P-funk marks interplay `low`; minneapolis-funk and boogie mark skeleton and interplay `low`.

### Funk/Voices
- No dataset and no dedicated funk backing-vocal method. P-funk marks interplay `low`; minneapolis-funk, jazz-funk and boogie mark skeleton and interplay `low`; harmony is `low` on 70s-funk, funk-rock and go-go where only a no-dedicated note supports it.

### Funk/Lead
- No dataset and no dedicated funk lead method. P-funk and minneapolis-funk mark skeleton and interplay `low`; go-go marks skeleton `low`; boogie marks skeleton and interplay `low`.

### Soul-RnB/Percussion
- No dataset covers soul/R&B percussion and no dedicated method exists. Sections are `low` on motown, Stax, philly-soul, soul-ballad, neo-soul and contemporary R&B; soul-ballad also marks interplay `low`; contemporary R&B marks skeleton, sections and interplay `low`.

### Soul-RnB/Guitar
- No dataset covers soul/R&B guitar and no dedicated method exists. Interplay is `low` on soul-ballad, new-jack-swing and 90s-R&B; skeleton is `low` on neo-soul; contemporary R&B marks all four fields `low`.

### Soul-RnB/Horns
- No dataset and no dedicated soul/R&B horn-section method. Interplay is `low` on soul-ballad and 90s-R&B; skeleton is `low` on neo-soul; contemporary R&B marks all four fields `low`.

### Soul-RnB/Strings
- No dataset and no dedicated soul/R&B string-writing method. Interplay is `low` on Stax, soul-ballad and 90s-R&B; skeleton is `low` on neo-soul; contemporary R&B marks all four fields `low`.

### Soul-RnB/Voices
- No dataset and no dedicated soul/R&B backing-vocal method. Interplay is `low` on soul-ballad and 90s-R&B; skeleton is `low` on neo-soul; contemporary R&B marks all four fields `low`. Vocal syllables and section sizes are inferred from records.

### Soul-RnB/Lead
- No dataset and no dedicated soul/R&B lead method. Interplay is `low` on soul-ballad and 90s-R&B; skeleton is `low` on neo-soul; contemporary R&B marks skeleton, sections and interplay `low`; lead harmony stays `medium` via Levine.

## 4. Round 2 Per-Folder Gaps (Batch 2)

### Gospel/Percussion
- No dataset covers Gospel/Percussion and no dedicated gospel percussion method exists. Sections and interplay are `low` on all six cards; worship also marks skeleton `low`. Conga is optional in traditional gospel; praise-break stops are arranged live.

### Gospel/Guitar
- No dataset and no dedicated gospel guitar method. Interplay is `low` on all six cards; worship also marks skeleton `low`. The figures are idiom reconstructions from the recordings and the general guitar methods.

### Gospel/Horns
- No dataset and no dedicated gospel horn-section method. Sections and interplay are `low` on all six cards; worship also marks skeleton `low`. Horns are optional or a single tenor in quartet.

### Gospel/Voices
- No dataset and no dedicated gospel choir or backing-vocal method. Interplay is `low` on all six cards; worship also marks skeleton `low`. Voicing and syllable choices are inferred from records.

### Gospel/Lead
- No dataset and no dedicated gospel lead method. Interplay is `low` on all six cards; worship also marks skeleton `low`. Lead may be voice, organ right hand or piano; the figures treat it as one line.

### Blues/Guitar
- No dataset covers Blues/Guitar. Soul-blues marks interplay `low`; no dedicated soul-blues guitar method exists.

### Blues/Horns
- No dataset and no dedicated blues horn-section method. Blues-rock marks skeleton, sections and interplay `low`; the other styles are `medium` from general section-writing sources.

### Blues/Lead
- No dataset covers Blues/Lead. Soul-blues marks interplay `low`; no dedicated soul-blues lead method exists.

### Jazz/Percussion
- No dataset covers Jazz/Percussion and no dedicated jazz small-percussion method exists. Gypsy-jazz marks skeleton, sections and interplay `low`; fusion-7-4 and fusion-11-4 mark sections and interplay `low`.

### Jazz/Guitar
- GuitarSet and WJazzD cover Jazz/Guitar but not the fusion odd meters. Fusion-7-4 and fusion-11-4 mark sections and interplay `low`.

### Jazz/Horns
- WJazzD and the Charlie Parker Omnibook support the swing vocabulary. Gypsy-jazz marks all four fields `low`; fusion-7-4 and fusion-11-4 mark sections and interplay `low`. No multi-track horn-section corpus exists.

### Jazz/Lead
- WJazzD and the Omnibook support the swing vocabulary. Fusion-7-4 and fusion-11-4 mark sections and interplay `low`; no dedicated 7/4 or 11/4 fusion lead method exists.

### Latin/Percussion
- Global Grooves, Candombe and IEMP cover Latin/Percussion. Bolero marks interplay `low`; cumbia, merengue, reggaeton, tango and latin-pop mark all three fields `low` because no dedicated percussion transcription exists.

### Latin/Guitar
- No dataset covers Latin/Guitar. Bolero marks interplay `low`; cumbia, merengue, reggaeton, tango and latin-pop mark all four fields `low`.

### Latin/Horns
- No dataset and no dedicated Latin horn-section method. Cumbia, merengue, bachata, reggaeton, tango and latin-pop mark all four fields `low`.

### Latin/Strings
- No dataset and no dedicated Latin string-writing method. Cumbia, merengue, bachata, reggaeton and latin-pop mark all four fields `low`; tango marks skeleton, harmony and interplay `low`, with sections `medium` from Thompson.

### Latin/Voices
- No dataset and no dedicated Latin backing-vocal method. Bolero, cumbia, merengue, bachata, reggaeton, tango and latin-pop mark all four fields `low`.

### Latin/Lead
- No dataset and no dedicated Latin lead method. Bolero marks interplay `low`; cumbia, merengue, reggaeton, tango and latin-pop mark all four fields `low`.

### Brazilian/Percussion
- BRID and Global Grooves cover Brazilian/Percussion, but BRID has no real velocities. Partido-alto, forro, mpb and samba-funk mark `low` fields where the source is missing; mpb is all-low.

### Brazilian/Guitar
- GuitarSet covers Brazilian/Guitar with unquantised acoustic performances but no real velocities. Batucada, partido-alto, baiao, forro and samba-funk mark `low` fields; batucada has no guitar line in the idiom.

### Brazilian/Horns
- No dataset and no dedicated Brazilian horn-section method. Bossa-nova, batucada, partido-alto, baiao and forro mark `low` fields; no `high` field is claimed.

### Brazilian/Voices
- No dataset and no dedicated Brazilian vocal-ensemble method. Batucada, partido-alto, baiao, forro and samba-funk mark `low` fields; batucada has no vocal line in the idiom.

### Brazilian/Lead
- No dataset and no dedicated Brazilian lead method. Every style except mpb marks `low` fields; batucada, partido-alto, baiao and forro have no lead line in the idiom.

### Caribbean/Percussion
- Global Grooves covers Caribbean/Percussion with one hand-transcribed reggae pattern, not a full corpus. Dancehall and zouk mark skeleton `low`; nyabinghi strokes do not map to the conga lanes.

### Caribbean/Guitar
- No dataset and no dedicated Caribbean guitar method. Harmony is `low` on all ten cards; dancehall also marks skeleton `low`. The skank, soca comp and zouk figures are band conventions.

### Caribbean/Horns
- No dataset and no dedicated Caribbean horn-section method. Harmony is `low` on all ten cards; dancehall also marks skeleton `low`. Section sizes and mute choices are inferred from records.

### Caribbean/Voices
- No dataset and no dedicated Caribbean backing-vocal method. Harmony is `low` on all ten cards; dancehall also marks skeleton `low`. Vocal syllables and entry points are inferred from records.

### Caribbean/Lead
- No dataset and no dedicated Caribbean lead method. Harmony is `low` on all ten cards. Soca/calypso iron patterns and the zouk ti-bwa are simplified band conventions, not canonical transcriptions.


## 5. Round 2 Per-Folder Gaps (Batch 3)

### African/Percussion
- Global Grooves and IEMP cover stroke placement only (quantised, no real velocities). Afrobeats, amapiano, ethio-jazz and gnawa mark skeleton and interplay `low`; mbalax marks skeleton and interplay `low`. The shekere is written on the `shaker` lane because the checker counts kit lane names.

### African/Guitar
- No dataset and no dedicated method. Afrobeats, amapiano and gnawa are `low` on most fields; mbalax is `low` on skeleton, harmony and interplay; ethio-jazz is `low` on three fields.

### African/Horns
- No dataset and no dedicated method. Afrobeats, mbalax, amapiano and gnawa mark skeleton, harmony and interplay `low`; ethio-jazz marks skeleton and interplay `low`.

### African/Voices
- No dataset and no dedicated method. Afrobeats, mbalax, amapiano and gnawa mark most fields `low`; ethio-jazz marks skeleton and interplay `low`; breath, blend and vibrato are not measured.

### African/Lead
- No dataset and no dedicated method. Afrobeats, mbalax, amapiano and gnawa mark most fields `low`; ethio-jazz marks skeleton and interplay `low`; bends, slides and vibrato are not measured.

### Country/Guitar
- No country guitar dataset and no dedicated modern-country layer method. Modern-country marks interplay `low`; fiddle, steel and mandolin methods support the skeleton, while Malone and Rosenberg stay at `medium` as cultural history.

### Country/Strings
- No dataset and no dedicated country string-section method. Modern-country and folk-rock mark interplay `low`; the ballad remains `medium`.

### Country/Voices
- No dedicated country harmony-vocal method. All ten cards mark interplay `low`; stack sizes, blend and cut-offs are inferred from recordings.

### Country/Lead
- No dataset and no dedicated modern-country lead method. Modern-country and folk-rock mark interplay `low`; fiddle, steel and mandolin skeletons rest on dedicated methods.

### Hip-Hop/Percussion
- No dataset and no dedicated method. All eight cards mark skeleton `low`; southern-bounce, drill and phonk also mark sections and interplay `low`; stroke practice is reconstructed from recordings.

### Hip-Hop/Guitar
- No dataset and no dedicated method. All eight cards mark skeleton `low`; production manuals support sections and interplay at `medium`.

### Hip-Hop/Voices
- No dataset and no dedicated method. All eight cards mark skeleton `low`; breath, blend and cut-off are not measured.

### Hip-Hop/Lead
- No dataset and no dedicated method. All eight cards mark skeleton `low`; portamento and bends are described but not encodable; no measured timing or velocity.

### Electronic/Percussion
- No dataset and no dedicated method. IDM, psychill and ambient mark skeleton and interplay `low`; no played electronic hand-percussion corpus exists.

### Electronic/Voices
- No dataset and no dedicated method. IDM, psychill and ambient mark skeleton, harmony and interplay `low`.

### Electronic/Lead
- No dataset and no dedicated method. IDM, psychill and ambient mark skeleton, harmony and interplay `low`; no measured lead-synth performance.

### Disco-Dance/Percussion
- No dataset and no dedicated method. Six of seven cards mark `low` fields (all but disco); italo, eurodance and french-touch are machine or sample parts.

### Disco-Dance/Guitar
- No dataset and no dedicated method. Six of seven cards mark `low` fields (all but disco).

### Disco-Dance/Horns
- No dataset and no dedicated method. Six of seven cards mark `low` fields; Philadelphia writing rests on history books and Adler at `medium`.

### Disco-Dance/Strings
- No dataset and no dedicated method. Hi-nrg, italo, eurodance, nu-disco and french-touch mark `low` fields.

### Disco-Dance/Voices
- No dataset and no dedicated method. Hi-nrg, italo, eurodance, nu-disco and french-touch mark `low` fields; blend and cut-off are not measured.

### Disco-Dance/Lead
- No dataset and no dedicated method. All seven cards mark `low` fields; french-touch sample sources are not identified.

### Ballad-Songwriter/Guitar
- GuitarSet and GAPS are solo classical or acoustic performances, not ballad comping. Ballad-6-8, waltz-3-4 and chamber-pop mark interplay `low`.

### Ballad-Songwriter/Strings
- No dataset. Acoustic-ballad, ballad-6-8, waltz-3-4 and folk-singer-songwriter mark interplay `low`.

### Ballad-Songwriter/Voices
- Dagstuhl ChoirSet and the Choral Singing Dataset are choral, not pop backing vocals. Five cards mark interplay `low`.

### Ballad-Songwriter/Lead
- No dataset. Piano-ballad, acoustic-ballad, ballad-6-8 and waltz-3-4 mark interplay `low`.


## 6. Round 2 Per-Folder Gaps (Batch 4)

### Balkan/Percussion
- Global Grooves covers the folder with hand-transcribed patterns, quantised and without real velocities. Lesnoto marks skeleton, sections and interplay `low`; romanian-hora, sirba and kalamatianos mark sections and interplay `low`. The tapan/daouli lane mapping and the cocek split across tapan, darbuka, cowbell and tambourine are the bank's adaptations, not transcriptions.

### Balkan/Guitar
- No dedicated Balkan rhythm-guitar method. All 12 cards mark skeleton `low`; serbian-brass and kalamatianos also mark sections and interplay `low`.

### Balkan/Horns
- No dedicated Balkan horn-section method. Lesnoto and kalamatianos mark skeleton, sections and interplay `low`.

### Balkan/Strings
- No dedicated Balkan string-section method. All 12 cards mark skeleton `low`; serbian-brass and kalamatianos also mark sections and interplay `low`.

### Balkan/Lead
- No dedicated Greek kalamatianos clarinet method. Kalamatianos marks skeleton and interplay `low`.

### Celtic/Percussion
- No dedicated strathspey bodhran method and no Celtic dataset. Strathspey marks skeleton and interplay `low`; every figure is structural.

### Celtic/Guitar
- No dedicated strathspey rhythm-guitar method and no Celtic dataset. Strathspey marks skeleton and interplay `low`.

### Celtic/Strings
- No dedicated Celtic string-section method. All eight cards mark interplay `low`; skeleton, sections and harmony stay `medium` through Cranitch, Hardie/Neil and Adler.

### Celtic/Lead
- No dedicated Celtic lead method and no Celtic dataset. The ornaments are session inferences and no field is `high`.

### Nordic/Guitar
- No dedicated Nordic folk guitar method and no Nordic dataset. All five cards mark skeleton `low`; polska, halling and schottis also mark interplay `low`; halling and schottis mark harmony `low`.

### Nordic/Strings
- No dedicated Nordic string-section or spelmanslag method and no dataset. All five cards mark skeleton `low`; polska, halling and schottis also mark interplay `low`; halling and schottis mark harmony `low`.

### Nordic/Lead
- No dedicated Nordic fiddle or lead method and no dataset. All five cards mark skeleton `low`; polska, halling and schottis also mark interplay `low`; halling and schottis mark harmony `low`. The polska beat ratio and ornament placement are inferred from the dance research and the named recordings.

### Germanic/Horns
- No dedicated Germanic brass-band method and no dataset. All five cards mark skeleton `low`; interplay is `low` on waltz, landler, zwiefacher and marsch, and `medium` on polka through Keil's ethnography.

### Germanic/Strings
- No dedicated Germanic string-section method and no dataset. All five cards mark skeleton `low`; interplay is `low` except polka, which stays `medium`.

### Germanic/Lead
- No dedicated Germanic dance-melody method and no dataset. All five cards mark skeleton `low`; interplay is `low` except polka. The zwiefacher accompaniment and lead are reconstructed from Hoerburger's study of the dance melodies, not from a part-writing source.

### World-Europe/Percussion
- Global Grooves covers the folder for bulerias only; it is hand-transcribed, quantised and without real velocities. Rumba marks interplay `low`; musette marks skeleton, sections and interplay `low`; klezmer marks skeleton and interplay `low`; fado marks skeleton, sections and interplay `low`. Palmas are written on the `clap` lane because the velocity-lift check reads kit lane names.

### World-Europe/Guitar
- GAPS covers the folder but its repertoire is classical guitar, so it is not used as style evidence. Musette, klezmer, fado and tarantella mark harmony and interplay `low`. Flamenco bulerias and rumba reach `high` on skeleton and harmony through Graf-Martinez.

### World-Europe/Strings
- No string-section method for flamenco or fado. Bulerias, rumba and fado mark all four fields `low`; musette and tarantella mark harmony `low`. The string sections are arrangement additions.

### World-Europe/Lead
- No musette or tarantella lead method. Musette marks interplay `low`; fado and tarantella mark harmony and interplay `low`. Flamenco bulerias and rumba reach `high` on skeleton and harmony through Graf-Martinez.

### MENA/Percussion
- Global Grooves (Maqsum) and IEMP (Tunisian Stambeli) cover the folder as stroke-placement checks; Global Grooves is quantised and has no real velocities. Chaabi marks skeleton and sections `low`; rai marks skeleton `low`; dabke marks skeleton and sections `low`. Khaleeji's 6/8, the masmoudi compression into one 4/4 bar and the malfuf 3+3+2 are stated adaptations.

### MENA/Strings
- No dataset covers the folder. Malfuf, ayoub, chaabi and rai mark skeleton `low`; rai also marks harmony `low`. Maqam intonation is a 12-tone approximation.

### MENA/Voices
- No dataset covers the folder. Malfuf, chaabi and rai mark skeleton `low`; chaabi and rai also mark harmony `low`.

### MENA/Lead
- No dataset covers the folder. Malfuf, chaabi and rai mark skeleton `low`; rai also marks harmony `low`.
