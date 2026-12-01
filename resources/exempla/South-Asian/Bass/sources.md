# South-Asian / Bass: Sources and Datasets

## Real-Player Datasets Covering South-Asian/Bass (from `_datasets/datasets.jsonl`)

None. No dataset in `_datasets/datasets.jsonl` has `South-Asian/Bass` in its `covers` array. No dataset covers South-Asian Drums, Bass, Keys or Synth; the only South-Asian coverage in the bank is percussion, voice, strings and lead in art-music corpora, listed below. There is therefore no measured timing or velocity source for the bass, and every figure in `figures.md` is structure only.

## Datasets That Cover South-Asian Music but Not This Folder

1. **Saraga (Indian Art Music Open Datasets)** (`https://mtg.github.io/saraga/`): Hindustani and Carnatic concert recordings with sama, tempo, section and melodic phrase annotations. It covers `South-Asian/Percussion`, `South-Asian/Voices`, `South-Asian/Strings` and `South-Asian/Lead`; its string and lead material is sarangi, violin and voice in art music, not a bass guitar or bass line, and none of it is bhangra, film, qawwali, fusion or hip-hop. Licence quoted in the dataset row: Creative Commons Attribution-NonCommercial 4.0 International (CC BY-NC 4.0).
2. **Global Grooves Rhythm Dataset v1.0** (`https://zenodo.org/records/22058189`): 35 hand-transcribed percussion patterns, `South-Asian/Percussion` only, no pitched instruments. Licence quoted in the dataset row: Creative Commons Attribution 4.0 International.
3. **IEMP Data Collection** (`https://osf.io/37fws/`): includes a North Indian raga sub-corpus with onsets extracted from audio and assigned to metrical positions by specialist curators, but its `covers` array for this genre is `South-Asian/Percussion` only. Licence quoted in the dataset row: Creative Commons Attribution-NonCommercial-NoDerivatives 4.0 International Public License.

## Books, Courses and Studies Cited in `playbook.json`

- Gibb Schreffler, *Dhol: Drummers, Identities, and Modern Punjab* (2021). The dhol role the bhangra bass locks to.
- Gregory D. Booth, *Behind the Curtain: Making Music in Mumbai's Film Studios* (2008). Session bass practice, arrangers and the studio rhythm section.
- Peter Manuel, *Popular Musics of the Non-Western World* (1988) and *Cassette Culture: Popular Music and Technology in North India* (1993). Film and regional popular song, harmony and production.
- Regula Burckhardt Qureshi, *Sufi Music of India and Pakistan: Sound, Context and Meaning in Qawwali* (1986). The harmonium drone and the qawwali frame.
- Alison Arnold (ed.), *The Garland Encyclopedia of World Music, Volume 5: South Asia* (2000). Instrument survey and drone-based harmony.
- Anna Morcom, *Hindi Film Songs and the Cinema* (2007). Film song form.
- Gregory D. Booth and Bradley Shope (eds.), *More than Bollywood: Studies in Indian Popular Music* (2014). Popular music outside the film industry.

## Uncertainties and Gaps

- **No bass method and no dataset.** The bhangra, qawwali, fusion and desi hip-hop cards carry a `No dedicated ... found` source entry for skeleton and interplay, so those fields are `low`. The film cards are `medium` on the strength of Booth's studio history, which describes the players and the session process but is not a bass method.
- **Qawwali has no traditional bass.** The card documents the optional modern drone, not a repertoire part. It should not be treated as an authentic qawwali voice.
- **Bhangra bass is a record-reading.** The line comes from listening to dhol-pop and bhangra records; no study transcribes it.
- **Desi 808 register.** The card keeps the line inside MIDI 28..40 so it does not collide with the kick and dhol sample; some records go lower, which Kantus should avoid for clarity.
