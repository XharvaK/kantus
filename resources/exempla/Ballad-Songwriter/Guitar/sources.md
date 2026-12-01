# Ballad-Songwriter / Guitar: Sources and Datasets

## Real-Player Datasets Covering Ballad-Songwriter/Guitar (from `_datasets/datasets.jsonl`)

1. **GuitarSet** (`https://zenodo.org/records/3371780`): 360 excerpts of 30 seconds, about 3 hours, played by 6 guitarists in five style labels including Singer-Songwriter. How the notes were made: "played live on a hexaphonic acoustic guitar with semi-automatic per-string pitch/onset annotation into JAMS/MIDI". Timing is left as played (unquantised); velocities are not real. Licence quoted from the row: "Creative Commons Attribution 4.0 International". Commercial use is allowed and derived statistics may be published.
2. **GAPS (Guitar-Aligned Performance Scores)** (`https://zenodo.org/records/13962272`): 14 hours of solo classical guitar by more than 200 performers. How the notes were made: "audio-score aligned note-level MIDI transcriptions from real recorded performances". Timing is unquantised; velocities are not real. Licence quoted from the row: "Creative Commons Attribution Non Commercial Share Alike 4.0 International". Commercial use is not allowed; derived statistics are publishable for non-commercial research.

No other row names `Ballad-Songwriter/Guitar` in its `covers` field. Neither dataset is a ballad-songwriter comping dataset: GuitarSet's Singer-Songwriter label is a 30-second excerpt style tag, and GAPS is classical solo repertoire. They support register, note timing and the physical mechanics of fingerpicking, which is how they are cited. They cannot show how a ballad guitarist balances against a vocal, so `interplay` is never taken from them.

## Books and Teaching Material the Cards Rely On

- Mark Hanson, *The Art of Contemporary Travis Picking* (1986): alternating-bass fingerpicking, the thumb pattern behind the acoustic-ballad and the boom-chuck behind folk-singer-songwriter.
- Ted Greene, *Chord Chemistry* (1971): triad and shell voicings, inversions and voice-leading on the guitar.
- Jimmy Kachulis, *The Songwriter's Workshop: Harmony* (2004): how a guitar part supports a vocal line without doubling it, and section-level density changes.

## What I Am Unsure About, per Style

- **piano-ballad:** the guitar is a shadow of the piano in most recordings, and no dataset measures that balance. The skeleton and register are medium; `interplay` is inferred from the reference recordings.
- **acoustic-ballad:** Travis picking is well documented as a technique, but no dataset measures how loudly the thumb sits against the fingers in this idiom. Dynamics are idiomatic, not measured.
- **ballad-6-8, waltz-3-4, chamber-pop:** no dedicated method covers these guitar roles in a ballad-songwriter session. `interplay` is `low` on all three cards and each carries a `No dedicated ... found` source saying so.
- **folk-singer-songwriter:** the boom-chuck is documented, but the amount of pick noise and the exact damping are performance choices rather than measured values.
- **GAPS is classical guitar:** it is cited for register only; it says nothing about plectrum or fingerstyle ballad comping.
