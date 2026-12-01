# Rock / Lead: Sources and Datasets

## Real-Player Datasets Covering Rock/Lead

None. No row in `_datasets/datasets.jsonl` has `Rock/Lead` in its `covers` array. Two electric-guitar datasets are close but do not name this folder: GuitarSet (`https://zenodo.org/records/3371780`) and EGDB (`https://ss12f32v.github.io/Guitar-Transcription/`) both cover Rock/Guitar, and neither labels a take as lead or rhythm. The other lead rows cover other folders: the Charlie Parker Omnibook covers Jazz/Lead and Horns, and Saraga covers South-Asian/Lead.

This matters for confidence: EGDB was played on an electric guitar to a click and supports note and onset placement (`skeleton`), but it contains no band, no chord labels and no section labels. It cannot support `sections`, `harmony` or `interplay` for a lead line. GuitarSet is acoustic and does not measure an amplified lead tone.

## Method Books and References Cited in `playbook.json`

- Ralph Denyer, *The Guitar Handbook* (1982): bends, vibrato, slides, scales, improvisation and lead technique.
- Troy Stetina, *Speed Mechanics for Lead Guitar* (Hal Leonard, 1992): alternate picking, legato and speed control for hard-rock lead.
- Mick Goodrick, *The Advancing Guitarist* (Hal Leonard, 1987): modes, fingerboard organisation and melodic development.
- Steve Vai, *Vaideology* (Hal Leonard, 2019): scales, intervals, modes and chord scales.
- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2017): register and section contrast.
- Bobby Owsinski and Paul Ill, *The Studio Musician's Handbook* (Hal Leonard, 2009): the session guitarist's role and interplay with a band.

## Confidence

`high` appears only where a dedicated method supports the field directly:

- `skeleton` is `high` for classic-rock, hard-rock and southern-rock, where Denyer, Stetina and Goodrick cover the bends, vibrato, phrasing and picking used in those idioms.
- `harmony` is `high` for classic-rock, hard-rock and southern-rock, where Goodrick and Vai cover the pentatonic, aeolian and major-pentatonic choices.
- `sections` and `interplay` never exceed `medium`. No lead method measures a solo against a full arrangement, and no dataset covers Rock/Lead.

## Uncertainties by Style

- **Classic-rock**: the pentatonic call and the B7 third are supported by theory, but the exact blues inflection and bend depth come from recordings.
- **Hard-rock**: Stetina and Vai support the technique and scale choice; the phrase shapes are idiomatic rather than transcribed.
- **Garage-rock**: no dedicated method. The fuzz fragment is drawn from 1960s singles; `sections`, `harmony` and `interplay` rely on general guitar sources, and `sections` and `interplay` are `low`.
- **Punk**: no dedicated punk lead method. The short burst is supported by Denyer's general technique only, so `sections` and `interplay` are `low`.
- **Pop-punk**: no dedicated method; the major-pentatonic hook is drawn from records. `sections` and `interplay` are `low`.
- **Grunge**: no dedicated method; the noise-and-fragment approach is drawn from records. `sections` and `interplay` are `low`.
- **Alt-indie-rock**: Goodrick supports the modal motif, but the dry, delay-based presentation is drawn from records; `sections` and `interplay` are `low`.
- **Halftime-rock**: no dedicated method; the slow bend role is drawn from records, so `skeleton`, `sections` and `interplay` are `low`.
- **Southern-rock**: Denyer and Goodrick support the major-pentatonic and slide vocabulary, but the two-guitar trade is not measured.
- **Post-rock**: Goodrick supports the motif and open intervals, but the layered build is drawn from records; `sections` and `interplay` are `low`.

## Notation Notes

- Every block carries `degrees: key`. The verse uses the E minor tonic and the chorus the relative G major tonic; the block notes state this where an 8-bar chart is present.
- `b3` appears only over a minor chord. Over B7 the figures use 3, 5, b7, 9 and 4, never b3.
- One degree per attack. `~` holds the previous note; there are no stacks in a lead lane.
