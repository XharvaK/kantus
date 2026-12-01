# Rock / Guitar: Sources and Datasets

## Real-Player Datasets Covering Rock/Guitar

Two rows in `_datasets/datasets.jsonl` name `Rock/Guitar` in their `covers`.

- **GuitarSet** (Qingyang Xi, Rachel M. Bittner, Johan Pauwels, Xuzhou Ye, Juan P. Bello, 2018; official page `https://zenodo.org/records/3371780`). 360 excerpts of about 30 seconds by six guitarists in five styles, Rock among them. The notes were made by playing live on a hexaphonic acoustic guitar with semi-automatic per-string pitch and onset annotation into JAMS/MIDI. Timing is left unquantised; velocities are not real. Licence, quoted word for word from the dataset row: "Creative Commons Attribution 4.0 International". It supports `skeleton` (onset and strum placement) and `harmony` (chords and voicings), but it is an acoustic guitar recorded under a close microphone, so it does not measure an electric amp, a band or a distorted rhythm part.
- **EGDB (Electric Guitar Database)** (Yu-Hua Chen et al., 2022; official page `https://ss12f32v.github.io/Guitar-Transcription/`). 240 performed tablatures, about 118 minutes per tone, on a hexaphonic electric guitar with a DI and five amp models. The notes were played live to a click track, with automatic per-string onset detection checked by hand on all 240 recordings. Timing is unquantised; velocities are not real. Licence, quoted word for word from the dataset row: "not stated". It supports `skeleton` for electric rock guitar, but it contains no band, no section labels and no chord annotations.

No dataset in the bank records a rock guitar player inside a band, and none records real velocities. Feel therefore comes from the recordings cited in the cards, not from the datasets.

## Method Books and References Cited in `playbook.json`

- Ralph Denyer, *The Guitar Handbook* (1982): posture, picking, chords, scales, bends, vibrato and the rock idiom.
- Ted Greene, *Chord Chemistry* (Dale Zdenek Publications, 1971): chord construction, inversions and voice leading.
- Troy Stetina, *Speed Mechanics for Lead Guitar* (Hal Leonard, 1992): alternate picking, legato and speed control for hard-rock and metal lead.
- Mick Goodrick, *The Advancing Guitarist* (Hal Leonard, 1987): modes, fingerboard organisation and improvisation.
- Steve Vai, *Vaideology* (Hal Leonard, 2019): scales, intervals, modes and chord scales.
- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2017): density and section contrast.
- Bobby Owsinski and Paul Ill, *The Studio Musician's Handbook* (Hal Leonard, 2009): the session guitarist's role and interplay with a band.
- Michael Azerrad, *Our Band Could Be Your Life* (2001): history and arrangement context for garage, punk, grunge and alt-indie guitar.
- Mark Yarm, *Everybody Loves Our Town* (2011): oral history of the grunge scene.

## Confidence

`high` appears only where a dedicated method or a real-player dataset supports the field directly:

- `skeleton` is `high` for classic-rock, hard-rock, garage-rock, alt-indie-rock and southern-rock, where Denyer, Stetina, EGDB or GuitarSet supports the strum, picking or onset placement.
- `harmony` is `high` for classic-rock, hard-rock, alt-indie-rock and southern-rock, where Chord Chemistry and GuitarSet support the voicing and chord choice.
- `sections` and `interplay` never exceed `medium`. No source measures a guitar part against a full rock band; the session handbook and the orchestration book support the role, not the exact arrangement.

## Uncertainties by Style

- **Classic-rock**: GuitarSet is acoustic and EGDB is a solo electric performance to a click; neither is a 1970s band recording. The push-and-pull against the kit is drawn from recordings.
- **Hard-rock**: Stetina is a technique method, not a style transcription. The riff shapes are idiomatic, but the exact palm-mute length is not measured.
- **Garage-rock**: the dataset support is for clean and lightly driven guitar; the small-amp breakup and tuning drift are described from records, not measured.
- **Punk**: no dedicated punk guitar method exists. `skeleton` stays `medium` even though Denyer and EGDB support downstroke technique, because neither is punk-specific.
- **Pop-punk**: no dedicated pop-punk guitar method exists; the octave hook and the 8th-to-16th chorus lift are drawn from recordings.
- **Grunge**: no dedicated method; the detuned, slack feel is drawn from records. `sections` and `interplay` are `low`.
- **Alt-indie-rock**: GuitarSet supports the clean comping and chord shapes; the exact dry amp tone is not measured.
- **Halftime-rock**: no dedicated method; the spaced riff and the down-tuning are drawn from recordings. `sections` and `interplay` are `low`.
- **Southern-rock**: the double-stop harmony is supported by Chord Chemistry and GuitarSet, but the two-guitar trade is not measured.
- **Post-rock**: Goodrick and GuitarSet support the arpeggio and the open voicings; the long layered build is drawn from recordings, so `sections` and `interplay` are `low`.

## Notation Notes

- Every attack is one chord token with the voicing label that matches its stack size: `[open5]` is exactly R+5, `[triad]` exactly three notes, `[shell]` two or three, `[mono]` one.
- Held chords use `~` for every held step. `x` is a dead note, used only at phrase ends.
- All registers are written as `MIDI lo..hi (working range; middle C = 60 = C3)`.
