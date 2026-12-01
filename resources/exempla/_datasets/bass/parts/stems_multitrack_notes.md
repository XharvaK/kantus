# Cluster A: stems and multitrack libraries

Checked 2026-11-29. Nine sources are recorded in `stems_multitrack.jsonl`. This note gives the counts, the method, the Cambridge-MT detail, the overlaps, and the counts that could not be established.

## Method

- Pages and small metadata files were read only. No dataset archive was kept. Some servers ignored the range header; those transfers were aborted and the partial files were deleted without being read.
- For Cambridge-MT, the public listing gives song and track counts but no instrument lists. Bass presence was checked by reading each ZIP central directory (file names only) with an HTTP range request. Servers that ignored the range header were aborted and the partial files were deleted without being used.
- MUSDB18 genre counts come from the public `tracklist.csv` on the SigSep website.
- MedleyDB counts come from the public `tracklist_v1.txt` (122 names), `tracklist_v2.txt` (74 names) and the `medleydb/data/Metadata/*.yaml` files, counting stems with `component: bass` and reading the instrument names inside those stems.
- MoisesDB counts come from the paper and the public README.
- No count below is guessed. Where the public data does not allow a count, the cell says unknown.

## Summary

| Source | Songs or tracks | With a separate bass part | Licence | Access | Size |
|---|---|---|---|---|---|
| MUSDB18 | 150 | 150 (bass stem by construction) | Educational only, no commercial use | Mixed: Zenodo open, SigSep page says request | 4.7 GB (4.4 GB stated) |
| MUSDB18-HQ | 150 | 150 | Educational only, no commercial use | Direct | 22.7 GB |
| DSD100 | 100 | 100 | Not stated on its own page | Direct | 14 GB, 120 MB sample |
| MedleyDB 1.0 | 122 | 75 bass components (58 contain electric, 15 double, 4 synth; some contain both electric and double) | CC BY-NC-SA 4.0 | Request | Unknown |
| MedleyDB 2.0 | 74 | 50 bass components (21 contain electric, 19 double) | CC BY-NC-SA 4.0 | Request | Unknown |
| MoisesDB | 240 | At least 235 (4-stem benchmark N = 235) | CC BY-NC-SA 4.0 | Request | Unknown |
| Cambridge-MT library | 578 full multitracks | 195 of 218 readable ZIP indexes; 100 documented via DSD100 | Educational only, research needs contributor permission | Direct | Individual ZIPs |
| Native Instruments free Stems | 65 | 65 by Stems format | Not stated | Direct | Unknown |
| Easton Ellises c't stems | 2 songs, 13 remix stems | 2 songs | CC BY-NC-SA 3.0 | Email | 485 MB, about 2 GB original packs |

## Cambridge-MT Mixing Secrets Free Multitrack Download Library

The live site now returns a Cloudflare 403 to automated requests, including the requested FAQ URL `https://www.cambridge-mt.com/ms3/mtk-faq/`. The listing was read from the Wayback snapshot of 2025-07-17 and the FAQ from the snapshot of 2025-07-15. The FAQ headings on the indexed ms3 page match the archived ms and ms2 pages.

Listing totals: 357 artists, 578 full multitrack entries, 625 song entries (some songs have only an edited excerpt), six genre groups.

| Genre group | Songs | Artists | Readable ZIP indexes | With a bass-named file | With a non-synth bass file |
|---|---|---|---|---|---|
| Acoustic / Jazz / Country / Orchestral | 107 | 66 | 69 | 54 | 54 |
| Electronica / Dance / Experimental | 79 | 42 | 36 | 35 | 31 |
| Pop / Singer-Songwriter | 92 | 62 | 47 | 42 | 42 |
| Alt Rock / Blues / Country Rock / Indie / Funk / Reggae | 144 | 101 | 51 | 50 | 50 |
| Rock / Punk / Metal | 143 | 76 | 12 | 12 | 12 |
| Hip-Hop / R&B | 13 | 10 | 3 | 2 | 2 |

The readable subset is not a fair sample of the library. 138 mtkdata links returned a small HTML error page and 40 timed out, so those ZIP indexes could not be read. Another 177 full multitracks are hosted on `multitracks.cambridge-mt.com`, which is behind Cloudflare, so their file names are not readable. The readable files are the older mtkdata-hosted ones. A library-wide count of projects with a bass DI or bass track, per genre, is therefore not established. The one solid library-wide bass count is the DSD100 subset: 100 projects selected from this library, all with a bass stem.

The listing itself states, immediately below the library introduction:

> All downloads from this site are provided free of charge for educational purposes only, and the material contained in them should not be used for any commercial purpose without the express permission of the copyright holders.

The FAQ answer on research, quoted word for word from the archived page:

> While I’m inclined to feel that this does fall within the general spirit of ‘educational use’, it hasn’t been specifically agreed with contributors to the library. So please contact the relevant contributors directly to agree proper terms of usage in this case, especially if your research is for commercial purposes.

The FAQ answer on classroom use is more permissive, but it still excludes commercial teaching products:

> Absolutely. Providing useful classroom materials for teachers was one of the primary reasons I set up the resource in the first place. If you have any problems using the multitracks within your own school/college environment, please do let me know so that I can make the library as user-friendly and accessible as possible for educators. The only proviso is that you aren't premitted to package these multitracks into any kind of commercial teaching product (such an instructional DVD for sale, say) - for that kind of use, please contact the relevant multitrack contributors directly for permission.

The typo `premitted` is in the original. Permission for research goes to the individual contributor whose contact link sits beside each library listing, or to Mike Senior through the site contact page. No email address is printed on the FAQ.

## MUSDB18 and MUSDB18-HQ components

| Component | Tracks | Licence stated in the public tracklist | Bass stem |
|---|---|---|---|
| DSD100 | 100 | Restricted, rights per the Cambridge-MT library | Yes, by construction |
| MedleyDB | 46 | CC BY-NC-SA | Yes |
| Native Instruments | 2 | Restricted | Yes |
| Easton Ellises c't remix | 2 | CC BY-NC-SA 3.0 | Yes |

The two Native Instruments tracks are `PR - Happy Daze` and `PR - Oh No`, both also on the NI free Stems page as Paradise Rinse tracks. The two Easton Ellises tracks are `Falcon 69` and `SDRNR (Baumi remix)`.

MUSDB18 genre counts, from `tracklist.csv`: Pop/Rock 72, Rock 17, Singer/Songwriter 14, Heavy Metal 12, Pop 11, Electronic 8, Rap 8, Country 3, Jazz 3, Reggae 2. Total 150.

DSD100 genre counts, from the DSD rows of the same file: Pop/Rock 70, Heavy Metal 12, Electronic 6, Rap 6, Jazz 2, Reggae 2, Rock 1, Country 1. Total 100.

The SigSep page says the dataset is on Zenodo and requires a manually checked request for academic purposes. The Zenodo records for MUSDB18 (4.7 GB) and MUSDB18-HQ (22.7 GB) are currently marked Open and the files are directly downloadable. Both statements are recorded; the licence remains non-commercial either way. The MUSDB18-HQ zip is the better transcription source because it is uncompressed WAV.

## MedleyDB counts

The metadata marks a stem as `component: bass` for the bass line function, so the instrument inside can be electric bass, double bass, synth bass, bassoon, cello or organ. The counts below separate the first three from the rest.

MedleyDB 1.0, 122 songs:

| Genre | Songs | With a bass component |
|---|---|---|
| Classical | 22 | 7 |
| Singer/Songwriter | 22 | 16 |
| Rock | 20 | 20 |
| World/Folk | 18 | 6 |
| Electronic/Fusion | 13 | 1 |
| Jazz | 11 | 11 |
| Pop | 10 | 10 |
| Musical Theatre | 4 | 2 |
| Rap | 2 | 2 |

MedleyDB 2.0, 74 songs:

| Genre | Songs | With a bass component |
|---|---|---|
| Classical | 27 | 13 |
| Jazz | 22 | 16 |
| Rock | 11 | 11 |
| World/Folk | 5 | 2 |
| Singer/Songwriter | 4 | 3 |
| Pop | 3 | 3 |
| Electronic/Fusion | 2 | 2 |

Across both versions: 196 songs, 125 with a bass component. Electric bass appears in 79 songs, double bass in 34 and synth bass in 5. Ten bass-component songs use bassoon, cello, tuba or organ instead. Some songs have both electric and double bass.

Genre mapping used in the JSONL: Classical to Cinematic and World/Folk to World-Europe are approximations. Musical Theatre is mapped to Ballad-Songwriter. Electronic/Fusion to Electronic. Rap to Hip-Hop.

The MedleyDB download page states that the audio was modified from the original, including editing of the original timing. That is why `timing_real` is `partial` for both MedleyDB records. The page also asks that the dataset not be republished in full or in part without consent.

## MoisesDB

240 songs, 45 to 47 artists (the abstract says 45, section 3 says 47), 12 high-level genres, 14 hours 24 minutes 46 seconds. The paper says vocals, drums and bass appear on virtually every song, and its 4-stem benchmark table has N = 235, so 235 is a documented lower bound for songs with a bass stem. The stem taxonomy names Bass Guitar, Bass Synthesizer and Contrabass. Bass per genre could not be established because the 12 genre names appear only in a figure, not as text.

## What could not be established

- Cambridge-MT: library-wide number of projects with a bass DI or bass track, per genre. The listing does not publish instrument lists, 138 old links are dead, 40 timed out and 177 files sit behind Cloudflare. Only the 218 readable ZIP indexes and the documented 100-track DSD100 subset are counted.
- MoisesDB: bass-bearing songs per genre. The total lower bound is 235 of 240.
- MedleyDB 1.0 and 2.0: total download sizes. The Zenodo records are restricted and do not show file sizes.
- Native Instruments: licence, performer credits and whether the bass parts are played or programmed. The page states none of these.
- Easton Ellises: a live public link to the raw multitrack packs. The contest packs were sent by email after registration, and the public 13-track Stems zip now returns 404.
- MUSDB18: an exact count of non-silent bass stems. All 150 songs have a bass stem by construction, but the dataset does not publish which stems are silent or contain bleed.

## Checked and left out

- Open Multitrack Testbed (`multitrack.eecs.qmul.ac.uk`): returned 502 on 2026-11-29, so no record was made. It indexes MedleyDB and other multitracks; it is not a separate audio source.
- Slakh2100: synthetic audio rendered from MIDI, not real bass playing, so it does not belong in a real-player cluster.
- ccMixter: hosts many CC-licensed isolated bass uploads, including real bassists, but the API limits and the lack of a stable instrument field made a reliable count impossible. It could be revisited as a separate cluster with per-upload licence checks.
- Commercial libraries such as Toontrack EZbass, Native Instruments Session Bass and Band-in-a-Box RealTracks: paid products whose licences do not allow dataset-style analysis or redistribution. Not recorded.

## Overlaps

- DSD100 is the 100-track subset of MUSDB18. Counting both double-counts 100 songs.
- MUSDB18 contains 46 MedleyDB tracks, 2 Native Instruments tracks and 2 Easton Ellises tracks.
- MedleyDB 1.0 plus 2.0 is 196 songs; 46 of the 1.0 songs are also in MUSDB18.
- The Cambridge-MT library underlies DSD100 and therefore 100 of the MUSDB18 tracks.
- For a non-overlapping bass count: MUSDB18 150 plus MedleyDB songs not in MUSDB18 150 (196 minus 46) plus MoisesDB 235 plus Native Instruments songs not in MUSDB18 63 (65 minus 2) plus Easton Ellises songs not in MUSDB18 0 (both are already in MUSDB18) gives 598 distinct songs with a bass part from these sources, before any Cambridge-MT projects beyond DSD100.

## Verification notes

- All nine official URLs were checked on 2026-11-29. Eight returned 200. The Cambridge-MT live listing returned 403 from Cloudflare; its archived copy returned 200.
- Zenodo temporarily rate-limited repeated checks with a 403 unusual-traffic page after the first passes. The licence text for MUSDB18, MUSDB18-HQ and MedleyDB 2.0 was captured on the successful 200 fetches and matches the quotes in the JSONL.
- The MedleyDB quote is the sentence before the inline link; the page continues with a link to `http://creativecommons.org/licenses/by-nc-sa/4.0/`. The JSONL quote stops before the colon so that it can be matched against the visible text without the link.
- The Cambridge-MT quote uses the page's typographic right single quotes for both the opening and closing quote around `educational use`, exactly as the archived page does.
