# Cluster C: bass tab and score corpora, and expressive MIDI

Checked 2026-11-29. No dataset archives were downloaded, and no emails or forms were sent. Public pages, README files and small metadata files only.

## Sources

| Source | Licence | Commercial | How the notes were made | Bass content | Access |
|---|---|---|---|---|---|
| DadaGP | not stated for the dataset; paper CC BY 4.0; code MIT | no | GuitarPro tablature | 26,181 songs; most songs have a bass part; exact count not published | Email request |
| GigaMIDI v2.0.0 | CC BY-NC 4.0 | no | Mixed: aggregated and scraped MIDI, human-performed and programmed | 2,136,218 files, 6,891,738 tracks; bass is 4.2 percent of note events; bass-specific expressive count not published | Gated Hugging Face request |
| Lakh MIDI v0.1 | CC BY 4.0 | yes | Mixed: scraped MIDI, sequenced or programmed, no performance flag | 176,581 files; 20,371 songs have at least piano, bass, guitar and drums with 50 notes each | Direct |
| Slakh2100 | CC BY 4.0 | yes | Programmed: Lakh MIDI rendered through virtual instruments | 2,100 songs, every mix has at least one bass source | Direct |
| MetaMIDI | not stated | no | Mixed: scraped MIDI | 436,631 files; bass count not published | Restricted Zenodo request |
| XMIDI | not stated | unknown | Mixed: crawled from Internet Archive, GitHub and Reddit | 108,023 files; bass is one of 17 instrument groups; count not published | Direct Google Drive |
| top-MAGD | not stated | unknown | Label set; notes inherited from Lakh | 22,535 Lakh files with a top-MAGD label; bass count not published | Labels direct, MIDI via Lakh |
| MASD | not stated | unknown | Label set; notes inherited from Lakh | 17,785 Lakh files with a MASD label; bass count not published | Labels direct, MIDI via Lakh |
| PDMX | CC BY 4.0; scores CC0 or public domain | yes | MusicXML scores | 254,077 scores, 6,250.37 hours; bass parts present, count not published | Direct |
| RWC Music Database | CC BY-NC-SA 4.0 for the SMF archive; CC BY-NC 4.0 for the 2026 audio release | no | Hand transcription by ear from the recordings | 315 pieces with SMF; 37 RWC-Jazz bass tracks reported by the FiloBass paper; other subsets uncounted | Direct |
| Los Angeles MIDI Dataset | CC BY-NC-SA 4.0 | no | Mixed: web-scraped MIDI, de-duplicated | 404,714 files; bass count not published | Direct |

## Bass counts established

- Slakh2100: 2,100 songs, and every mixture has at least one bass source. This is the only source in this cluster where a bass count is guaranteed by the official description.
- Lakh MIDI: 20,371 songs have at least piano, bass, guitar and drums, each with at least 50 notes. This is a lower bound for songs with a bass line, not a count of all bass tracks.
- RWC Music Database: 315 pieces carry SMF. The FiloBass paper reports 37 RWC-Jazz tracks with bass and 19,183 bass notes. The other RWC subsets are not counted.
- DadaGP: 26,181 songs. The paper says most songs have four parts, usually two guitars, a bass and drums, so bass is present in most of the corpus, but no exact number is published.
- GigaMIDI: 2,136,218 files and 6,891,738 tracks. Bass accounts for 4.2 percent of note events. The card reports about 28.6 percent expressive tracks; the 2025 paper reports 31 percent and 1,655,649 expressive tracks for the earlier 1.4 million file release. No bass-specific expressive count is published.
- PDMX: 254,077 scores and 6,250.37 hours. Bass parts exist in band and orchestral scores, but parts carry no General MIDI labels, so a count needs parsing.
- top-MAGD and MASD are label sets, not note corpora. The 22,535 and 17,785 figures are Lakh files with labels, not bass counts.
- MetaMIDI, XMIDI and Los Angeles MIDI Dataset publish file counts only. None publishes a bass track count.

## Counts not established

- DadaGP: exact number of songs with a bass track, and exact bass track count.
- GigaMIDI: number of bass tracks, and number of bass tracks flagged expressive.
- Lakh MIDI: total number of bass tracks.
- MetaMIDI: number of bass tracks.
- XMIDI: number of bass tracks.
- top-MAGD: number of bass tracks in the labelled subset.
- MASD: number of bass tracks in the labelled subset.
- PDMX: number of scores with a bass part.
- RWC: bass counts for the popular, genre, classical and royalty-free subsets.
- Los Angeles MIDI Dataset: number of bass tracks.

## Human-played and expressive flag

GigaMIDI is the only collection in this cluster with a public per-track expressive flag. It uses the Note Onset Median Metric Level (NOMML), with level 12 marking an expressive track. The flag is per track and applies to all General MIDI instruments, but the published tables report bass only as 4.2 percent of note events. The number of bass tracks flagged expressive cannot be read from the public metadata because the full CSV is gated.

No collection in this cluster publishes a flag for human-played bass at scale. XMIDI, MetaMIDI, Lakh, Slakh and Los Angeles MIDI Dataset carry no performance flag. PDMX and RWC are score or transcription data, not performance data. DadaGP is tablature, not performance data.

## Excluded after search

- Guitar-only tab corpora: GuitarToday (363 fingerstyle tabs), Leduc (232 jazz guitar tabs), SCORE-SET (Guitar Pro derived from piano MIDI), GOAT and GuitarSet. These have no bass part.
- ABC and folk corpora: The Session, the Essen Folksong Collection and the Nottingham dataset. These are melody-only and have no bass part.
- Choir and string score collections: the JSB Chorales have a vocal bass line but no bass instrument; OpenScore Lieder and OpenScore String Quartets have piano or cello bass lines, not bass guitar or double bass. They were not counted as bass sources.
- Piano-only expressive MIDI: ASAP, ATEPP, MAESTRO, the Vienna 4x22 corpus and the Batik-plays-Mozart corpus. These have no bass part.
- Sources already on the known list, such as FiloBass, the Steve Gilmore and Ray Brown aligned basslines, the Weimar Jazz Database bass extension and IDMT-SMT-Bass, are handled in another cluster and are not duplicated here.

## Rights and access notes

- Scraped collections: DadaGP (Ultimate Guitar), GigaMIDI, Lakh, MetaMIDI, XMIDI and Los Angeles MIDI Dataset. Their collection licences do not clear the underlying songs.
- No licence stated: DadaGP, MetaMIDI, XMIDI, top-MAGD and MASD. Treat these as research-only and ask before commercial use.
- Non-commercial: GigaMIDI (CC BY-NC 4.0), RWC (CC BY-NC-SA 4.0 for the SMF archive) and Los Angeles MIDI Dataset (CC BY-NC-SA 4.0).
- Commercial use clear on the collection, with caveats about the songs: Lakh and Slakh (CC BY 4.0), PDMX (CC BY 4.0, scores CC0 or public domain).
- Derived statistics: for every source, publish only aggregate numbers, never the notes or audio. For DadaGP and MetaMIDI the dataset licence or access terms make this a permission request. For XMIDI, top-MAGD and MASD the position is unknown.

## Permission routes

| Source | Who | Address | Ask |
|---|---|---|---|
| DadaGP | Pedro Sarmento, corresponding author | p.p.sarmento@qmul.ac.uk | Measure statistics only; ship only the numbers, never the notes or audio. |
| GigaMIDI | Keon Ju Maverick Lee, main curator | keon_maverick@sfu.ca | Measure statistics only; ship only the numbers, never the notes or audio. |
| MetaMIDI | Jeff Ens, first author | jeffe@sfu.ca | Measure statistics only; ship only the numbers, never the notes or audio. |
| XMIDI | Sida Tian, first author | not stated | Measure statistics only; ship only the numbers, never the notes or audio. |
| top-MAGD | not stated | not stated | Measure statistics only; ship only the numbers, never the notes or audio. |
| MASD | not stated | not stated | Measure statistics only; ship only the numbers, never the notes or audio. |
| RWC | RWC Music Database Administrator, Masataka Goto, AIST | rwc-mdb-ml@aist.go.jp | Measure statistics only; ship only the numbers, never the notes or audio. |
| Los Angeles MIDI Dataset | Aleksandr Lev | not stated | Measure statistics only; ship only the numbers, never the notes or audio. |
| Lakh, Slakh, PDMX | no permission needed | not applicable | Publish aggregate numbers only, never the notes or audio. |

## Verification

All URLs below returned HTTP 200 on 2026-11-29. Licence quotes were checked against the rendered page at the licence URL.

| Source | Official URL | Status | Licence URL | Status | Quote found |
|---|---|---|---|---|---|
| DadaGP | https://github.com/dada-bots/dadaGP | 200 | not stated | 0 | not stated |
| GigaMIDI | https://huggingface.co/datasets/Metacreation/GigaMIDI | 200 | https://huggingface.co/datasets/Metacreation/GigaMIDI | 200 | yes |
| Lakh MIDI | https://colinraffel.com/projects/lmd/ | 200 | https://colinraffel.com/projects/lmd/ | 200 | yes |
| Slakh2100 | https://github.com/ethman/Slakh | 200 | https://github.com/ethman/Slakh | 200 | yes |
| MetaMIDI | https://zenodo.org/records/5142664 | 200 | not stated | 0 | not stated |
| XMIDI | https://github.com/xmusic-project/XMIDI_Dataset | 200 | not stated | 0 | not stated |
| top-MAGD | https://www.ifs.tuwien.ac.at/mir/msd/TopMAGD.html | 200 | not stated | 0 | not stated |
| MASD | https://www.ifs.tuwien.ac.at/mir/msd/MASD.html | 200 | not stated | 0 | not stated |
| PDMX | https://zenodo.org/records/15571083 | 200 | https://zenodo.org/records/15571083 | 200 | yes |
| RWC | https://zenodo.org/records/18656623 | 200 | https://zenodo.org/records/15804654 | 200 | yes |
| Los Angeles MIDI Dataset | https://huggingface.co/datasets/projectlosangeles/Los-Angeles-MIDI-Dataset | 200 | https://huggingface.co/datasets/projectlosangeles/Los-Angeles-MIDI-Dataset | 200 | yes |

The original AIST host timed out from this network. The RWC entries rely on the official Zenodo records instead: Zenodo 18656623 for the 2026 audio release and Zenodo 15804654 for the archived website that holds the SMF.

## Caveats

- Counts are as published by the source. They were not recomputed from the data.
- No archive was downloaded. GigaMIDI metadata is gated, and the PDMX metadata CSV is 225 MB, so neither was opened.
- Slakh MIDI is synthesized from Lakh, so its bass lines are not human performance and its timing is not performance timing.
- RWC SMF was transcribed by ear into score timing. It is useful for note choice and register, not for feel.
- DadaGP and PDMX are score or tablature data. They are useful for note choice and riffs only, never for feel.
- The `derived_statistics_publishable` value for GigaMIDI, RWC and Los Angeles MIDI Dataset means non-commercial publication under their licences. For DadaGP and MetaMIDI it means ask first. For XMIDI, top-MAGD and MASD it is unknown.
