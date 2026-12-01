# South-Asian / Drums: Sources and Datasets

## Real-Player Datasets Covering South-Asian/Drums (from `_datasets/datasets.jsonl`)

None. No dataset in `_datasets/datasets.jsonl` has `South-Asian/Drums` in its `covers` array. This is true for every Round 1 folder of this genre: no dataset covers South-Asian Drums, Bass, Keys or Synth. There is therefore no measured timing or velocity source for these cards, and every figure in `figures.md` is structure only.

## Datasets That Cover South-Asian Music but Not This Folder

1. **Saraga (Indian Art Music Open Datasets)** (`https://mtg.github.io/saraga/`): 108 Hindustani recordings (43.6 hours) and 249 Carnatic recordings (52.7 hours, 168 multitracks), played live in concerts and studios with manual sama, tempo, section and melodic phrase annotations. Its `covers` array is `South-Asian/Percussion`, `South-Asian/Voices`, `South-Asian/Strings` and `South-Asian/Lead`: Carnatic and Hindustani art music (tabla, mridangam, ghatam, voice, violin), not the bhangra, film, qawwali, fusion or hip-hop styles in this folder, and it contains no drum kit. Licence quoted in the dataset row: Creative Commons Attribution-NonCommercial 4.0 International (CC BY-NC 4.0).
2. **Global Grooves Rhythm Dataset v1.0** (`https://zenodo.org/records/22058189`): 35 hand-transcribed MIDI percussion patterns across 33 traditions, mapped to the Generic Percussion Mapping (GPM-v1.1). It covers `South-Asian/Percussion` only, is percussion rather than kit, and carries no bhangra, film or qawwali kit vocabulary. Licence quoted in the dataset row: Creative Commons Attribution 4.0 International.
3. **IEMP Data Collection** (`https://osf.io/37fws/`): includes a North Indian raga sub-corpus with Hindustani tabla and ensemble onsets, extracted from audio and assigned to metrical positions by specialist curators, but its `covers` array for this genre is `South-Asian/Percussion` only. Licence quoted in the dataset row: Creative Commons Attribution-NonCommercial-NoDerivatives 4.0 International Public License.

These three are the only South-Asian coverage in the bank, and none of them reaches a drum kit. They are not used as support for any field in `playbook.json`.

## Books, Courses and Studies Cited in `playbook.json`

- Gibb Schreffler, *Dhol: Drummers, Identities, and Modern Punjab* (2021). Dhol repertoire, the chaal, and the drummer's role in Punjabi performance.
- Regula Burckhardt Qureshi, *Sufi Music of India and Pakistan: Sound, Context and Meaning in Qawwali* (1986). The qawwali frame: clap cycle, harmonium, theka, tempo build.
- James Kippen, *The Tabla of Lucknow: A Cultural Analysis of a Musical Tradition* (1988). Tabla repertoire and the theka.
- Robert S. Gottlieb, *Solo Tabla Drumming of North India: Its Repertoire, Styles, and Performance Practices* (1993). Tabla composition, tihai and phrase structure.
- Gregory D. Booth, *Behind the Curtain: Making Music in Mumbai's Film Studios* (2008). Mumbai session practice, arrangers and the studio rhythm section.
- Anna Morcom, *Hindi Film Songs and the Cinema* (2007). Film song structure and dance-number convention.
- Peter Manuel, *Popular Musics of the Non-Western World* (1988) and *Cassette Culture: Popular Music and Technology in North India* (1993). Film and regional popular song, production and dissemination.
- Alison Arnold (ed.), *The Garland Encyclopedia of World Music, Volume 5: South Asia* (2000). Instrument survey and regional context.
- Gregory D. Booth and Bradley Shope (eds.), *More than Bollywood: Studies in Indian Popular Music* (2014). Popular music outside the film industry.

## Uncertainties and Gaps

- **No measured feel.** With no dataset covering the folder, the cards describe structure and articulation only. Timing and velocity must come from recordings, not from these figures.
- **Bhangra tempo.** Dhol-led bhangra runs at 140-175 BPM, but many commercial bhangra-pop and crossover records sit at 95-125. That lane is covered by `desi-hip-hop`; this card keeps the dance tempo.
- **Desi hip-hop and Indian fusion.** No dedicated study or method was found for either idiom. The `No dedicated ... found` source entry supports skeleton, sections and interplay, so those fields are marked `low`.
- **Filmi era.** The card covers a long period and a wide range of song types. The 6/8 and 3/4 songs of the era are named in `genre.md` but not written in figures; the Round 1 card is the 4/4 cell.
- **Qawwali clap detail.** The exact khali marking varies between parties (damped clap, reversed hand, or a lighter stroke). The figures use a damped clap at a lower velocity and treat the detail as style-dependent.
