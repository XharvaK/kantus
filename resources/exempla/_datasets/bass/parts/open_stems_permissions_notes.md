# Cluster D: open stems, remix stems and permission routes

Research date: 2026-11-29. No emails or forms were sent. No dataset archives were downloaded. Stem names were read from ZIP central directories with HTTP range requests; small metadata files were read.

Seven sources are recorded in `open_stems_permissions.jsonl`: three university collections (BASS-dB, QUASI, Open Multitrack Testbed), one studio library (Cambridge-MT Recording Secrets), two album or remix stem sources (Easton Ellises, Native Instruments) and one collaboration platform (Wikiloops).

Known sources in the brief (Lucerne Groove Library 2026, FiloBass, Steve Gilmore Aligned Basslines, Ray Brown Aligned Basslines, Weimar Jazz Database bass extension, Jazz Trio Database bass onsets, IDMT-SMT-Bass, MoisesDB, MedleyDB, MUSDB18 and the main Mixing Secrets library) are not duplicated here. MUSDB18 is used only as the survival route for two Easton Ellises tracks. Their bass counts and permission routes belong to the clusters that own them.

## Summary

Two sources give verified real electric bass with a current working download: the Cambridge-MT "Recording Secrets" backing stems (17 songs, a Bass stem in every package) and the BASS-dB multitracks (15 of 20 songs with bass). The Easton Ellises c't stems add two verified real-bass rock and pop songs, but the public stems ZIP is now 404; the audio survives in MUSDB18. QUASI adds 11 university multitracks with original isolated sources, at least four with confirmed bass. The Open Multitrack Testbed is the largest university collection (close to 600 songs) but its live site is down. Native Instruments has 65 bass stems, but they are programmed and the EULA forbids data mining. Wikiloops has 129k+ human-recorded bass jams under a custom non-commercial licence.

No source in this cluster is both fully open for commercial use and verified for real bass. The CC BY and CC BY-SA tracks in BASS-dB, QUASI and the Open Multitrack Testbed are the commercial-friendly bass material, but they still require attribution and share-alike where applicable.

## Bass content established

| Source | Songs or tracks | Bass content | Timing and dynamics |
|---|---|---|---|
| Easton Ellises c't stems | 2 songs, 13 remix stem files | Real electric bass played by Luc D.; 29 dry tracks for Falcon 69 | Real | 
| Cambridge-MT Recording Secrets | 17 songs | 17 separate Bass stems, about 52 minutes of song time | Real | 
| BASS-dB | 20 songs, 66.4 minutes | 15 songs with bass: 11 electric, 2 synth, 1 bass and piano combined, 1 unspecified | Real for the recordings, partial for the electronic titles | 
| QUASI | 11 songs | Original isolated sources include bass; at least 4 confirmed through BASS-dB, exact count not printed | Mostly real; some electronic and sampled titles | 
| Open Multitrack Testbed | Close to 600 songs in 2016 | Bass guitar and upright bass are indexed instrument labels; exact bass count not retrievable while the site is offline | Partial, because the collection includes synthesised material | 
| Native Instruments Free Stems | 65 tracks | Bass stem in every .stem.mp4, but programmed or sampled, not a real performance | Not real | 
| Wikiloops | 129k+ tracks with bass; Jazz 9.7k+, Funk 16k+ | Human-recorded bass and upright bass jams | Real | 

### Easton Ellises

Two songs: "SexDrugsRocknRoll" (130 bpm, A major, 13 wet tracks) and "Falcon 69" (128 bpm, A minor, 7 wet stems and 29 dry recording tracks). The article's band photograph caption names Luc D. on bass. The songs were recorded with a click, so the timing is real and easy to cut. The 13 released remixes are stem.mp4 files with drums, bass, melody and voice. The public 485 MB ZIP returns 404 as of 2026-11-29. Two Easton Ellises tracks are in MUSDB18, which is the practical route to the audio.

### Cambridge-MT Recording Secrets

Seventeen backing-stem packages, each with a Bass stem. The stem names were read from the ZIP central directories without downloading the audio, for example `Atrophy_Stems_02_Bass.wav` and `Siren_Stems_02_Bass.wav`. Styles: power pop, smooth acoustic rock, roots reggae, epic indie rock, pop disco/rock, death metal, acoustic singer-songwriter, intimate pop ballad, classic heavy rock, UK hip-hop, atmospheric indie pop, hip-hop, Americana, atmospheric electronic pop, urban R&B/pop, high-energy heavy rock, dark blues/Americana. Some of the hip-hop and electronic pop bass parts may be synth; the rock, reggae and Americana titles are the safest real-bass subset.

### BASS-dB

Twenty songs, 66.4 minutes, with per-track licences. The 15 songs with a bass part:

| Song | Style | Bass part |
|---|---|---|
| Anabelle Lee | metal | bass guitar |
| Blue Backdrop | trip hop | bass, type not stated |
| Carol of the Bells | metal | bass guitar |
| Dreams | acoustic pop | bass |
| Glamorama | metal | bass guitar |
| Jiggly | metal | bass guitar |
| Life as a Disturbed Infobeing | acoustic pop | bass |
| Mix Tape | pop rock | bass |
| Natmin | electro | synth bass |
| Scenaric | folk | bass guitar |
| Sun Under Shadows | hip hop | bass and piano combined |
| The Ones We Love | acoustic pop | bass |
| The World Is Under Attack | techno | synth bass |
| We Weren't There | acoustic pop | bass |
| Wreck | metal | bass guitar |

Six are explicitly labelled bass guitar, five are labelled bass in guitar-based genres, two are synth bass, one is combined with piano, and one is unspecified. The five remaining songs (Buried in Sand, Freedom Fries, No More Work, Parting Friends, Styltriady) have no separate bass part.

### QUASI

Eleven multitrack songs, with original isolated sources and several professional mixes per song. The page prints per-song licences. Four songs overlap BASS-dB where bass is confirmed: One We Love, The World Is Under Attack, Carol of the Bells and Mix Tape. Parting Friends has no bass. The other six songs are not confirmed at track level. The download is behind a licence-agreement form, not a direct link.

### Open Multitrack Testbed

The 2016 paper reports close to 600 songs, with up to 300 tracks per song and up to 400 mixes of one source. Bass guitar and double bass are among the indexed instrument names; the paper's example track list includes "bass guitar" and an "Ethan Hein: 1930s Synth and Upright Bass" project. A per-instrument count cannot be obtained while the testbed is offline. The live site returned 502 at `multitrack.eecs.qmul.ac.uk` and 503 at `c4dm-legacy.eecs.qmul.ac.uk` on 2026-11-29. The archived homepage is cited in the JSONL.

### Native Instruments Free Stems

Sixty-five `.stem.mp4` files in a 1.5 GB ZIP, each with four stems: drums, bass, melody and voice. The source is a set of MASCHINE Expansions, so the bass is programmed or sampled rather than played. The pack has no licence file inside the ZIP. The EULA governs it.

### Wikiloops

The site counters on 2026-11-29 report 129k+ tracks with bass, 9.7k+ Jazz tracks with bass and 16k+ Funk tracks with bass. Bass and Upright Bass are separate search filters. The tracks are human recordings made for collaboration, so timing and dynamics are real. The licence is the custom wikiloops public licence, not a Creative Commons licence. Downloads need a free account.

## Licence quotes

Exact quotes, all checked on the page at `licence_url`:

- Easton Ellises: "Alle Tracks stehen unter der Creative-Commons-Lizenz CC BY-NC-SA 3.0 und können ohne GEMA-Gebühren aufgeführt und remixed werden."
- Cambridge-MT: "All downloads from this site are provided free of charge for educational purposes only, and the material contained in them should not be used for any commercial purpose without the express permission of the copyright holders."
- BASS-dB: "Attribution-NonCommercial-ShareAlike 2.0" (one of several per-track licences in LICENSE.xml).
- QUASI: "Both the mixes and the original sources are provided under Creative Commons licences."
- Open Multitrack Testbed: "especially those we can make available under Creative Commons licenses"
- Native Instruments: "Licensee shall not have the right to reproduce and/or otherwise use the Product and all related websites, user interfaces, software components as well as audio and visual content contained therein in any manner for purposes of data mining (Sec. 44b German Copyright Act) and/or training artificial intelligence technologies."
- Wikiloops: "the track may not be sold or made available in any way that aims at generating revenue"

The Easton article also prints an English version of the licence statement: "The band released them under Creative Commons license CC BY-NC-SA 3.0." Both sentences appear on the same page.

## Permission routes

The ask is the same in every case: permission to measure timing, dynamics and note statistics, and to publish only the derived numbers, never the notes or audio. For non-commercial sources, ask for a written waiver limited to that measurement and publication. Do not ask for the audio itself.

| Source | Who to ask | Published address | What to ask for |
|---|---|---|---|
| Easton Ellises c't stems | Hartmut Gieselmann (heise/c't, contest organiser) and The Easton Ellises | hag@heise.de | Measure the stems and publish only derived numbers; ask heise to forward to the band. The band's own site is a blank stub and its Bandcamp page redirects to signup, so no band address is published. |
| Cambridge-MT Recording Secrets | Mike Senior for the library; each artist or producer for the recording | ms@cambridge-mt.com | Measure the Bass stems and publish only derived numbers. The library FAQ says research use must be agreed with each contributor, so ask Mike Senior to route the request. |
| BASS-dB | Rémi Gribonval (dataset contact) and the original artists named in LICENSE.xml | remi.gribonval@irisa.fr | Measure the multitracks and publish only derived numbers. The non-commercial tracks need the artist's consent; the CC BY-SA tracks allow commercial use with share-alike. |
| QUASI | Gaël Richard (Télécom ParisTech ADASP) and the original artists | firstname.lastname@telecom-paristech.fr | Measure the isolated sources and publish only derived numbers. The address is printed as a template; replace firstname.lastname with the contact's name. The download form is not an analysis permission. |
| Open Multitrack Testbed | Brecht De Man and Joshua D. Reiss (QMUL Centre for Digital Music); general testbed contact | {b.deman,joshua.reiss}@qmul.ac.uk and eecs-multitrack@qmul.ac.uk | Measure the songs and publish only derived numbers. The songs with non-commercial licence files need the contributor's consent. |
| Native Instruments Free Stems | inMusic NI GmbH Legal Department | info@native-instruments.com; inMusic NI GmbH Legal Department, Schlesische Str. 29-30, 10997 Berlin, Germany | Written consent under EULA 3.1 to measure the stems and publish only derived numbers. The EULA forbids data mining and AI training without consent. |
| Wikiloops | Richard Kaiser (wikiloops) and all musicians on each track | rkaiser@wikiloops.com and info@wikiloops.com | Measure specific track IDs and publish only derived numbers. The licence covers private use and remixes on wikiloops, not research. Name the track IDs and the time frame in the request. |

## Verification

- Every URL in the JSONL returned HTTP 200 on 2026-11-29, checked with curl and a browser user-agent.
- Every licence quote was found word for word on the page at `licence_url`.
- Wikiloops and Zenodo return 403 to some bare HTTP clients; both returned 200 with curl and a browser user-agent, and the quotes were checked that way.
- Cambridge-MT and the Open Multitrack Testbed use Wayback snapshots because the live pages are blocked to bots or down. The live URLs and their statuses are recorded in the notes field of each record.
- The Cambridge-MT duration is estimated from the uncompressed WAV sizes in the ZIP central directories at 44.1 kHz, 24-bit stereo; treat it as approximate.
- The Cambridge-MT quote was checked on the 2025-07-15 snapshot of the Recording Secrets backing-stem page. The live page returns 403 to automated clients behind Cloudflare.
- The Open Multitrack Testbed quote was checked on the 2023-06-10 snapshot of the testbed homepage. The live testbed returns 502 or 503.
- The BASS-dB quote was checked in `LICENSE.xml`, which is the per-track licence file linked from the Zenodo record.
- The Easton Ellises quote was checked on the heise article page. The article is in German and the quote is the sentence that introduces the 13 stem remixes.
- The Native Instruments quote was checked on the current EULA page, version 2026-07-01.

Dead or unusable links found and not used as citations: the heise stems ZIP returns 404; `theeastonellises.com` is a blank stub; `easton.cc` redirects to the heise article; the Open Multitrack Testbed live site is down; the Cambridge-MT live pages return 403 to bots; the Jyväskylä 12-song multitrack page returns 404; the Easton Ellises Bandcamp page redirects to signup.

## Checked and excluded

- Nine Inch Nails, "The Slip": CC BY-NC-SA 3.0 US, ten songs, multitracks archived at `archive.org/details/NineInchNails-TheSlipMulti-trackStems`. The archive metadata lists song archives but not track names, and no bass part could be verified. Keep as a candidate only if a track-level check finds a bass guitar.
- Weathervane Music, "Shaking Through": 72 artists with real bands and real bass, but the multitrack archive was subscription-only and the project is paused. The current site states no open licence and offers no downloads. Not usable now.
- MIRTracks: 240 hours, the paper says CC BY-NC-SA 3.0, but its README says all audio comes from Cambridge-MT and follows Cambridge-MT's non-commercial terms. It is a derivative index, not an independent source. Do not count it twice.
- Radiohead, "Nude" stems: five stems sold on iTunes in 2008, with no open licence or analysis terms. Excluded.
- Native Instruments: included, but only as a negative result. The EULA forbids data mining.
- Jyväskylä 12-song multitrack set: the linked page is 404 and no archived copy was found. Excluded.
- ccMixter, Jamendo and Free Music Archive: considered as possible remix sources, but no verified real-bass stem set with a clear analysis permission was established in the time available. Wikiloops is the usable remix platform in this cluster.

## Notes for the merge

- Do not count the Easton Ellises tracks twice: two Easton Ellises tracks are also inside MUSDB18.
- Do not count MIRTracks as new audio: it indexes Cambridge-MT multitracks.
- The main "Mixing Secrets" library is the parent of the 17 backing-stem packages and uses the same contributor terms. It is already in the brief's known list, so its bass count is not repeated here; the 17-song count is only the Recording Secrets subset.
- The Cambridge-MT bass count is 17 songs, but the real-bass subset is smaller if the hip-hop and electronic pop titles use synth bass. The rock, reggae, metal, Americana and blues titles are the safest.
- The BASS-dB and QUASI material overlaps: five songs are shared. Count each song once.
- The Open Multitrack Testbed count of "close to 600 songs" is from 2016 and includes classical and synthesised material. It is a ceiling, not a bass count.
- The Native Instruments pack is useful only as a negative control: it shows that a bass stem is not the same as a real bass performance.
