# Symbolic bass notes and bass transcription datasets (cluster B)

Checked 2026-11-29. Twelve sources, one JSON line each in `symbolic_bass.jsonl`.

Scope: symbolic bass note data and bass transcription corpora, including the sources named in the brief and the datasets compared in the FiloBass table. No dataset archive was downloaded. The only files fetched were small metadata files: the Lucerne `stimuli.csv` (288,546 bytes) and the WJD `csv_bass.zip` (71,258 bytes). Every URL below was opened on the check date; every licence quote was matched word for word against the page it cites, except the Lucerne corpus, which states no licence.

## Sources at a glance

| # | Source | Year | Notes made by | Timing | Dynamics | Bass content | Licence | Access |
|---|---|---|---|---|---|---|---|---|
| 1 | Lucerne Groove Library | 2026 | Hand transcription of recordings, onsets measured by hand | real | 4 levels | 444 patterns, 3552 bars, 26,038 bass events, electric | not stated | direct |
| 2 | FiloBass | 2023 | Melodyne plus manual correction, proof-read by a bassist | real | velocity | 48 tracks, 53,646 notes, upright | non-commercial research terms | direct, but terms say request |
| 3 | Steve Gilmore Aligned Basslines | 2025 | not documented | unknown | unknown | 17 tracks, upright | MIT in metadata only | direct |
| 4 | Ray Brown Aligned Basslines | 2025 | not documented | unknown | unknown | 9 tracks, upright | MIT in metadata only | direct |
| 5 | WJD beat-wise bass pitch (v2.2, v2.3) | 2018 | automatic, 41 hand checked | one pitch per beat | none | 456 solos, 122,540 beats, instrument not stated | ODbL | direct |
| 6 | WJD bass CSV export | 2017 | automatic plus manual verification | beat level | none | 41 solos, 4,959 notes | ODbL (parent) | direct |
| 7 | Jazz Trio Database | 2024 | onset detection on separated stems | real | none | 1,294 recordings, 543,693 bass onsets | MIT | mixed |
| 8 | RWC-Jazz (RWC 2.0) | 2001, re-released 2026 | transcribed by ear by karaoke transcribers | MIDI realigned to audio | not measured | 50 tracks, 37 with bass, 19,183 notes | CC BY-NC 4.0 | direct |
| 9 | MDB-bass-synth | 2018 | analysis and resynthesis of the bass stem | frame level | none | 71 songs, 4.0 h | CC BY-NC 4.0 | direct |
| 10 | IDMT-SMT-Bass | 2010 | recorded single notes | annotated onsets | none | about 4,300 notes, 3.6 h | CC BY-NC-ND 4.0 | direct |
| 11 | IDMT-SMT-Bass-Single-Track | 2013 | hand annotation of recorded lines | real | none | 17 lines | CC BY-NC-ND 4.0 | direct |
| 12 | Slakh2100 | 2019 | programmed from Lakh MIDI | quantized MIDI | MIDI only | 2,100 tracks, each with bass | CC BY 4.0 | direct |

Mapping to the FiloBass comparison table: WJD Bass is record 6, WJD v2.2 is record 5, MDB-bass-synth is record 9, RWC-Jazz is record 8 and IDMT-SMT-Bass is record 10. Read the timing and dynamics columns strictly. "Real" means measured from a performance. RWC and Slakh carry transcribed or quantized MIDI timing, not performance microtiming. Only Lucerne and FiloBass carry a plausible dynamic contour, and Lucerne reduces it to four levels.

## The Lucerne Groove Library: counts from the public stimuli.csv

Source: https://osf.io/sfwcg/ (file `stimuli.csv`, 288,546 bytes, guid ufrkd). The archive was not touched.

- 444 data rows and 67 columns, one row per stimulus. Description matches the brief: 444 eight-bar drum and bass patterns.
- 440 distinct titles, 175 distinct bands. Four titles appear twice: Get Lucky, Come Together, Live Wire and Rock Steady, because two different eight-bar sections of the same recording can be included.
- Total duration 7,756.2 s (129.3 minutes) from the Duration column. Bars: 444 x 8 = 3,552.
- 50 patterns include percussion (column Percussion = yes), 394 do not.
- Recording years run from 1956 to 2017; 2 rows have NULL in the Year column.
- 26,038 bass events in total, measured by hand, per the paper's Methods.
- The paper describes five bass sample sets rendered with Ample Sound plugins, so the shipped audio is a sample-based reconstruction even though the notes and timing come from the real recording.

### Patterns per Style

| Style (as printed) | Patterns | SessionBank folder |
|---|---|---|
| Rock | 71 | Rock |
| Funk | 57 | Funk |
| Pop | 41 | Pop |
| Jazz | 41 | Jazz |
| RockNRoll | 41 | Rock |
| Blues | 32 | Blues |
| AlternativeIndie | 28 | Rock |
| Disco | 25 | Disco-Dance |
| CountryWestern | 22 | Country |
| DanceElectronic | 21 | Electronic |
| RnB | 20 | Soul-RnB |
| ReggaeDubDancehall | 20 | Caribbean |
| HeavyMetal | 16 | Metal |
| RapHipHop | 9 | Hip-Hop |
| **Total** | **444** | |

Twelve SessionBank folders are represented: Pop, Rock, Funk, Jazz, Blues, Disco-Dance, Soul-RnB, Country, Electronic, Caribbean, Metal, Hip-Hop. Nothing here for ProgRock, Gospel, Latin, Brazilian, African, Ballad-Songwriter, Balkan, Celtic, Nordic, Germanic, World-Europe, MENA, South-Asian or Cinematic.

### Bassists named in the file

118 distinct names in the Bassist column, reproduced as printed, plus 7 rows marked NULL (no bassist given). The full list:

Abe Laboriel, Anthony Jackson, Arthur Barrow, Aston Family Man Barrett, Bakithi Kumalo, Bernard Edwards, Bernard Odum, Berry Oakley, Bill Black, Bill Wyman, Billy Sheehan, Bob Bushnell, Bobby Watson, Bootsy Collins, Byron Miller, Carmine Rojas, Carol Kaye, Chester Thompson, Chirs Squire, Chris Chaney, Chris Wood, Chuck Rainey, Clif Magness, Cliff Burton, Cliff Williams, Darryl Jones, Dave Grohl, David Hungate, Dennis Irwin, Derrick Hodge, Donald Duck Dunn, Erick "Jesus" Coomes, Ernest Tibbs, Fima Ephron, Flea, Fred Thomas, Gary Willis, Geddy Lee, Geezer Butler, George Porter Jr., Hub, Ian Hill, Jack Bruce, Jaco Pastorius, James Alexander, James Jamerson, Jason Lader, Jerry Brooks, Jesse Murphy, Jimmie Sloas, Jimmy Johnson, Jimmy Lewis, Joe Osborn, John Davis, John Deacon, John Entwistle, John Illsley, John Myung, John Paul Jones, Keith Richards, Kim Deal, Krist Novoselic, Larry Goldings, Larry Graham, Lee Sklar, Lemmy Kilmister, Les Claypool, Lewie Steinberg, Louis Johnson, Marcus Miller, Mark Hoppus, Mark King, Matt Johnson, Matt Perrine, Melvin Dunlap, Meshell Ndegeocello, Michael Henderson, Mo Foster, Nathan East, Nathan Watts, Nick Fyffe, Noel Redding, Owen Biddle, Paul Jackson, Paul McCartney, Phil Lesh, Phil Lynott, Pino Palladino, Prince, Randy Jackson, Reinie Press, Robert "Kool" Bell, Robert Walter, Rocco Prestia, Rodney "Skeet" Curtis, Roger Glover, Roger Waters, Ronnie Baker, Rossana Nicolosi, Scott Edwards, Stanley Clarke, Steve Harris, Steve Lukather, Sting, Stu Hamm, Stuart Zender, Sweet Charles Sherrell, Tal Wilkenfeld, Tim Commerford, Tina Weymouth, Tommy Stinson, Tony Levin, Trent Reznor, Verdine White, Victor Bailey, Victor Wooten, Will Lee, Wilton Felder

Data quality notes on that column:

- Larry Goldings and Robert Walter are organists, and Prince and Keith Richards are guitarists, yet they appear as bassists. The column likely records the act or the record's credited personnel rather than the bass chair in every row.
- Spelling is reproduced as printed: "Chirs Squire" (Chris Squire), "Donald Duck Dunn" (Donald "Duck" Dunn), "Aston Family Man Barrett" (Aston "Family Man" Barrett).
- 7 rows have the literal string NULL. The same marker appears in Year and elsewhere, so it is a missing-value marker.
- Because of the errors above, the number of genuine bassists in the corpus is lower than 118 but cannot be established from this file alone.

### Licence position for Lucerne

- The OSF project has no licence: the OSF API reports `node_license: null` for node sfwcg, and the project wiki readme carries no licence line.
- The paper is different. Behaviour Research Methods published it open access on 5 May 2026, and the article states: "This article is licensed under a Creative Commons Attribution 4.0 International License, which permits use, sharing, adaptation, distribution and reproduction in any medium or format, as long as you give appropriate credit to the original author(s) and the source, provide a link to the Creative Commons licence, and indicate if changes were made."
- CC BY 4.0 covers the article text and figures, not the corpus. The corpus needs permission. Corresponding authors printed on the OSF wiki readme: toni.bechtold@hslu.ch and olivier.senn@hslu.ch.

## Source notes

### 1. Lucerne Groove Library (2026)

The best symbolic bass source in this cluster for feel, because both notes and microtiming come from real recordings and the timing was measured to within 15 ms. One caveat matters for Kantus: the shipped audio is rendered from samples, and the note data was transcribed by ear, so this is a transcription of feel, not a recording of it. The electric bass is the only instrument; the authors excluded players who mainly played jazz or double bass. Ask Bechtold or Senn before measuring anything for a commercial product.

### 2. FiloBass (2023)

48 Aebersold backing tracks, 53,646 notes, performance-aligned MIDI with velocity, MusicXML scores, and Demucs bass stems. The bass is upright and the style is walking jazz, so it is narrow but deep. Two licence statements conflict: the Zenodo record says CC BY 4.0, the companion site says non-commercial research only, personal and non-transferable, with written permission needed for redistribution. Treat the site terms as binding and ask Xavier Riley. Note also that the Aebersold audio itself is not distributed; the site explains how to buy it.

### 3 and 4. Steve Gilmore and Ray Brown Aligned Basslines (2025)

Small, useful jazz sets from Aebersold Vol. 35 (Gilmore, 17 tracks) and the Oscar Peterson Trio album "We Get Requests" (Ray Brown, 9 tracks). Both carry MIDI, bass stems and SoundSlice scores. The Hugging Face metadata says MIT, but there is no licence text and the underlying audio is commercial, so MIT cannot cover the audio. The transcription and alignment method is not documented on the cards. Ask Xavier Riley, whose address is printed on the FiloBass site, before using them beyond private checking.

### 5. Weimar Jazz Database beat-wise bass pitch (2018)

The WJD `beats` table stores `bass_pitch` as a fractional MIDI value for every beat, for all 456 solos. That is one pitch per beat: enough for root movement and chord-tone statistics, useless for groove, because all timing inside the beat is gone. 41 of the transcriptions were checked by hand, the other 415 are automatic. The database is ODbL, so commercial use is allowed with attribution and share-alike on derivative databases. Audio is not included.

### 6. WJD bass note transcription export (2017)

The Jazztube download page offers `csv_bass.zip` (71 KB) with 41 CSV files and 4,959 note rows. Each row has onset in seconds, MIDI pitch, duration in seconds, and a fourth numeric column with values 1 or 0.8 whose meaning is undocumented. Pitch range is MIDI 26 to 69. This is the same 41-solo annotation that the FiloBass table calls WJD Bass, and the same set used in the 2017 AES walking-bass paper. The Jazztube page prints no licence line; the parent database is ODbL, but confirm before shipping anything derived.

### 7. Jazz Trio Database (2024)

1,294 jazz piano-trio recordings, 44.5 hours, 543,693 bass onsets, 98 bassists. The bass annotation is onsets only: no pitch, no velocity. It is the strongest public source for jazz bass timing in an ensemble, and it is MIT licensed, but the audio was taken from YouTube and is released only to approved research projects through Zenodo 13828030. The MIT licence explicitly does not cover the audio. For note choice, pair it with WJD or FiloBass.

### 8. RWC-Jazz (2001, re-released 2026)

Fifty jazz tracks recorded for the database, 3:42:20 in total, 37 of them with bass in the instrumentation. The MIDI was transcribed by ear by professional karaoke transcribers and only realigned to the audio in the 2026 re-release, so onsets are close but the microtiming is not performance data. The 2026 release put the audio on Zenodo under CC BY-NC 4.0 and the annotations on GitHub. The FiloBass table reports 19,183 bass notes; summing the published track lengths for the 37 bass tracks gives 10,489 s, while FiloBass gives 10,878 s. Use the Zenodo route now, not the old CD pledge.

### 9. MDB-bass-synth (2018)

Seventy-one MedleyDB songs where the bass stem had no bleed, resynthesized so that the f0 annotation is exact. Frame-level f0 at a 2.9 ms hop, no notes and no velocity. The audio is synthetic; the pitch and timing contour come from the real bass. CC BY-NC 4.0, 3.0 GB. No genre breakdown is published for the 71 tracks.

### 10 and 11. IDMT-SMT-Bass and IDMT-SMT-Bass-Single-Track

IDMT-SMT-Bass is 4,300 single notes, 3.6 hours, three electric basses, ten playing techniques, E1 to G3. It is a timbre and technique resource, not a line resource. The Single-Track set is 17 real bass lines with onset, offset, pitch, string, fret, plucking style and expression style per note, which is useful for articulation statistics. Both are CC BY-NC-ND 4.0, so no derivatives may be shared without permission. Contact printed on both pages: Hanna Lukashevich, hanna.lukashevich@idmt.fraunhofer.de. Author of both datasets: Jakob Abeßer.

### 12. Slakh2100 (2019)

2,100 tracks of MIDI rendered with sampled instruments, each mix containing at least one bass. The MIDI comes from Lakh, so timing is quantized and dynamics are whatever the MIDI file says. Useful for note choice and register statistics in rock and pop, not for feel. CC BY 4.0, 104.3 GB for the redux release.

## Paper survey, 2010 to 2026

The brief asked for ISMIR, TISMIR, ICASSP, DAFx and Behavior Research Methods. All five appear below. This is not an exhaustive bibliography: it lists the papers whose data trail I could follow to a dataset, plus the generation papers that released nothing. Dataset details and licences are in the JSON records, referenced by number.

| Paper | Venue, year | Data used | Data released | Record |
|---|---|---|---|---|
| Abeßer, Lukashevich, Schuller, Feature-based extraction of plucking and expression styles of the electric bass guitar | ICASSP 2010 | Own recordings of single bass notes | IDMT-SMT-Bass | 10 |
| Abeßer, Dittmar, Schuller, Automatic recognition and parametrization of frequency modulation techniques in bass-guitar recordings | AES 42nd Conference 2011 | IDMT-SMT-Bass | none new | 10 |
| Abeßer, Dittmar, Kramer, Schuller, Parametric audio coding of bass guitar recordings using a tuned physical modeling algorithm | DAFx 2013 | Own recordings of 17 bass lines | IDMT-SMT-Bass-Single-Track | 11 |
| Abeßer, Balke, Frieler, Pfleiderer, Mueller, Deep learning for jazz walking bass transcription | AES Semantic Audio 2017 | 41 WJD solos with bass | WJD bass note CSVs | 6 |
| Abeßer, Balke, Improving bass saliency estimation using label propagation and transfer learning | ISMIR 2018 | WJD bass annotations | none | 5, 6 |
| Abeßer, Mueller, Jazz bass transcription using a U-Net architecture | Electronics 2021 | WJD bass annotations | none | 5, 6 |
| Araz, Automatic bassline transcription for electronic music | ISMIR 2021 late-breaking demo | Source-separated bass from electronic music | none found in the demo abstract | none |
| Riley, Dixon, FiloBass: A Dataset and Corpus Based Study of Jazz Basslines | ISMIR 2023 | FiloSax backing tracks | FiloBass | 2 |
| Cheston, Schlichting, Cross, Harrison, Jazz Trio Database | TISMIR 2024 | 1,294 jazz trio recordings from YouTube | JTD annotations, audio on request | 7 |
| Pasini, Grachten, Lattner, Bass Accompaniment Generation via Latent Diffusion | ICASSP 2024 | Internal set of 20,000 songs with stems | none | none |
| Haki, Jorda, A Bassline Generation System Based on Sequence-to-Sequence Learning | NIME 2019 | not established | none found | none |
| Shiga, Kitahara, Generating Walking Bass Lines with HMM | CMMR 2021 | not stated in the abstract | none found | none |
| Bechtold, Jerjen, Hoesl, Kilchenmann, Senn, The Lucerne Groove Library | Behavior Research Methods 2026 | 444 commercial recordings, transcribed | Lucerne Groove Library, no licence | 1 |
| Balke et al., RWC Revisited: Towards a Community-Driven MIR Corpus | TISMIR 2026 | RWC audio and MIDI | RWC 2.0 audio and annotations | 8 |

Related dataset papers that the survey depends on: Goto et al., RWC Music Database, ISMIR 2002 (record 8); Salamon et al., An analysis/synthesis framework for automatic f0 annotation of multitrack datasets, ISMIR 2017 (record 9); Manilow et al., Cutting Music Source Separation Some Slakh, WASPAA 2019 (record 12).

Transparency on the survey rows: the ISMIR 2023, TISMIR 2024 and TISMIR 2026 papers were read in full, and the BRM 2026 paper through its methods and data availability sections. The ICASSP 2010, DAFx 2013, ICASSP 2024 and ISMIR 2021 rows were read as abstracts or through the dataset page. The AES 2011, ISMIR 2018, Electronics 2021, NIME 2019 and CMMR 2021 rows rest on the dataset page or the FiloBass related-work section. No row should be read as a claim about a paper I did not see.

Observations from the survey:

- Automatic bass transcription papers overwhelmingly evaluate on WJD bass, IDMT-SMT-Bass or RWC-Jazz. The bass-specific public releases since 2020 are FiloBass, JTD and the Lucerne corpus.
- Bass line generation papers release almost nothing. Pasini et al. train on an internal 20,000-song catalogue; Haki and Jorda and Shiga and Kitahara report no public dataset.
- Behavior Research Methods published no automatic bass transcription paper in this window that I could find; its contribution is the Lucerne corpus, which is a stimulus set rather than a transcription method.
- The 2026 RWC re-release is the newest verifiable change in access terms: RWC bass MIDI, previously behind a signed CD pledge, is now reachable through Zenodo and GitHub.

## Counts I could not establish

- Lucerne: how many of the 118 bassist strings are true bass players. At least four are organists or guitarists, and 7 rows are NULL.
- Lucerne: total size of the OSF project (MIDI, WAVE, RPP and Transcriptions folders together).
- Steve Gilmore and Ray Brown sets: total duration, bar count, and the transcription and alignment method. The cards give file size only.
- WJD: total bars. Only beats are published, 122,540 of them.
- WJD: instrument per solo (upright or electric). The release does not state it.
- RWC-Jazz: an independent bass note count. 19,183 is the FiloBass figure, not a count I made. Duration of the 37 bass tracks is either 10,489 s (sum of published track lengths) or 10,878 s (FiloBass); the difference is unexplained.
- MDB-bass-synth: genre breakdown of the 71 songs.
- IDMT-SMT-Bass-Single-Track: total duration in minutes.
- Slakh2100: bass-only hours, and genre breakdown.
- Jazz Trio Database: the names of the 98 bassists. The paper names four.

## Verification log

URLs opened on 2026-11-29 with the status actually seen:

| URL | Status |
|---|---|
| https://osf.io/sfwcg/ | 200 |
| https://api.osf.io/v2/nodes/sfwcg/ | 200, `node_license` null |
| https://osf.io/download/ufrkd/ | 200, 288,546 bytes |
| https://link.springer.com/article/10.3758/s13428-026-02989-z | 200 |
| https://aim-qmul.github.io/FiloBass/ | 200 |
| https://zenodo.org/records/10069709 | 200 |
| https://huggingface.co/datasets/xavriley/SteveGilmoreAlignedBasslines | 200 |
| https://huggingface.co/datasets/xavriley/RayBrownAlignedBasslines | 200 |
| https://jazzomat.hfm-weimar.de/download/download.html | 200 |
| http://mir.audiolabs.uni-erlangen.de/jazztube/downloads | 200 |
| http://mir.audiolabs.uni-erlangen.de/jazztube/static/csv_bass.zip | 200, 71,258 bytes |
| https://github.com/HuwCheston/Jazz-Trio-Database | 200 |
| https://raw.githubusercontent.com/HuwCheston/Jazz-Trio-Database/main/LICENSE | 200 |
| https://zenodo.org/records/13828030 | 200 |
| https://zenodo.org/records/17177919 | 200 |
| https://github.com/rwc-music/rwc-annotations | 200 |
| https://transactions.ismir.net/articles/10.5334/tismir.326 | 200 |
| https://zenodo.org/records/1481165 | 200 |
| https://www.idmt.fraunhofer.de/en/publications/datasets/bass.html | 200 |
| https://www.idmt.fraunhofer.de/en/publications/datasets/bass_lines.html | 200 |
| https://zenodo.org/records/7188892 | 200 |
| https://zenodo.org/records/7544099 | 200 |
| https://zenodo.org/records/4599666 | 200 |
| https://arxiv.org/abs/2311.02023 | 200 |
| https://transactions.ismir.net/articles/10.5334/tismir.186 | 200 |
| https://dafx.de/paper-archive/2013/papers/24.dafx2013_submission_9.pdf | 200 |
| https://audiolabs-erlangen.de/content/05_fau/assistant/00_balke/01_publications/2017_AbesserBFPM_JazzWalkingBass_AES.pdf | 200 |
| https://arxiv.org/abs/2402.01412 | 200 |
| https://arxiv.org/abs/2407.04822 | 200 |

The non-www IDMT addresses returned 308 redirects, so the www forms are recorded above and in the JSON.

Licence quote checks, each matched against the page at the recorded licence URL:

| Record | Quote fragment checked | Result |
|---|---|---|
| 1 | no licence line on OSF, `node_license` null | not stated |
| 1 (paper) | This article is licensed under a Creative Commons Attribution 4.0 International License | found |
| 2 | FiloBass may be used only for non-commercial research purposes. | found |
| 3, 4 | license: mit (Hugging Face card front matter) | found |
| 5, 6 | The Weimar Jazz Database is released under the Open Data Commons Open DataBase License (ODbL) | found |
| 7 | The MIT License (MIT) (LICENSE file) | found |
| 8 | In 2026, the dataset was released under the Creative Commons Attribution-NonCommercial 4.0 International license | found |
| 9 | MDB-bass-synth is licensed under the Creative Commons Attribution-NonCommercial 4.0 International License (CC BY-NC 4.0). | found |
| 10, 11 | The dataset is provided for evaluation purpose under the Creative Commons licence CC BY-NC-ND 4.0 | found |
| 12 | Creative Commons Attribution 4.0 International | found |

The Springer page blocks plain scripted fetches, so its quote was checked against the article text retrieved through the browsing tool, not through the URL status script. The article page itself returned 200.

## Seen but not included

- Basso Continuo Goes Digital (Zenodo 16946799): 175 MIDI recordings of continuo performance. It is a keyboard and continuo resource, not electric or upright bass in popular genres, so it was not counted.
- GigaMIDI and DadaGP: expressive MIDI and tab corpora that may contain bass tracks. They belong to the MIDI and tab clusters; counting their bass tracks needs their full indexes and was left out of this file rather than estimated.
- MoisesDB, MedleyDB and MUSDB18 stems, and the Cambridge-MT library: audio stem sources assigned to other clusters.

All twelve dataset records rest on an official page or paper that I opened; the paper rows marked thin rest on secondary references, as stated above.
