# Funk / Keys: Sources and Datasets

## Real-Player Datasets Covering Funk/Keys (from `_datasets/datasets.jsonl`)

1. **CONLON (ASF-4 and HP-10)** (`https://paolo-f.github.io/CONLON/datasets.html`): ASF-4 contains 910 four-bar patterns and HP-10 contains 983 four-bar patterns across bass, Rhodes electric piano, Hammond organ, brass-synth, pads, guitar, strings, choir and lead. **CAUTION**: the patterns were programmed in a DAW by two professional musicians and quantized at 1/32 resolution at 120 BPM, so they carry structural voicings only, not live feel. Academic research only; no commercial use.

*(No other dataset in `_datasets/datasets.jsonl` lists Funk/Keys in its `covers` array. There is no open dataset of played clavinet or Rhodes funk comping with unquantised timing.)*

## Books, Courses, and References Cited in `playbook.json`

- Allan Slutsky and Chuck Silverman, *The Funkmasters: The Great James Brown Rhythm Sections 1960-1973* (1997)
- Mark Harrison, *The Pop Piano Book* (1995)
- Mark Levine, *The Jazz Piano Book* (1989)
- John Novello, *The Contemporary Keyboardist*
- Mark Vail, *The Synthesizer* (2014)
- Rickey Vincent, *Funk: The Music, the People, and the Rhythm of the One* (1996)
- Kip Lornell and Charles C. Stephenson Jr., *The Beat: Go-Go Music from Washington, D.C.* (2009)

## Uncertainties and Gaps

- **No played clavinet or Rhodes funk dataset**: CONLON is programmed and quantized, so it can confirm voicing shapes and instrument roles but not feel. The `figures.md` velocity lanes are written for structure, not measured.
- **P-Funk, Minneapolis and go-go**: no dedicated keyboard method exists for these idioms in English. Each card carries an explicit no-dedicated note, and the fields that rest on it (skeleton, interplay) are marked `low`; sections stay `medium` where Vincent or Lornell supports the form.
- **Voicing labels**: three-note stacks such as root, flat seventh and ninth are labelled `[cluster]` because they are not triads and not open fifths; four-note jazz-funk voicings are also `[cluster]`.
- **70s clavinet**: the exact wah, amp and pickup settings vary by record; the cards describe the common bright, short clavinet sound, not one artist's rig.
