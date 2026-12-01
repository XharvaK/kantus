# Rock / Voices: Sources and Datasets

## Real-Player Datasets Covering Rock/Voices

None. No row in `_datasets/datasets.jsonl` has `Rock/Voices` in its `covers` array. The vocal rows in the bank cover other folders: Dagstuhl ChoirSet and the Choral Singing Dataset cover Cinematic/Voices and Ballad-Songwriter/Voices; Saraga covers South-Asian/Voices. MedleyDB and MoisesDB contain vocal stems, but their `covers` arrays name Rock/Drums and Rock/Bass only, so they are not counted as Rock/Voices support. None of them contains a rock backing-vocal stack, a gang shout, or a doubled lead.

This is a real gap. Every figure in this folder is a structural idiom drawn from vocal methods and recordings, not from a measured rock-vocal performance, and no card claims dataset support.

## Method Books and References Cited in `playbook.json`

- Anne Peckham, *The Contemporary Singer: Elements of Vocal Technique* (Berklee Press, 2000): posture, breathing, onset, resonance, belting, diction and microphone technique. Supports `setup`, `skeleton` and `harmony` at medium.
- Cathrine Sadolin, *Complete Vocal Technique* (2000): vocal modes, distortion, vowel colour and effects. Supports the shout and distortion styles at medium.
- Andrea Pejrolo and Richard DeRosa, *Acoustic and MIDI Orchestration for the Contemporary Composer* (2017): density, register and section contrast. Supports `sections` and `register`.
- Bobby Owsinski and Paul Ill, *The Studio Musician's Handbook* (Hal Leonard, 2009): the session singer's role and blending with a band. Supports `interplay` at medium.
- Michael Azerrad, *Our Band Could Be Your Life* (2001): history and arrangement context for punk, grunge and alt-indie.
- Mark Yarm, *Everybody Loves Our Town* (2011): oral history of the grunge scene.

## Confidence

No card in this folder reaches `high`. Peckham and Sadolin are general contemporary-vocal methods: they support how a note is produced, breathed and cut off, but not where a backing stack should enter in a rock arrangement. The style-specific entry points, interval choices and section behaviour are drawn from recordings. That is why `skeleton` is at most `medium`, and why the styles with no dedicated source are `low` on `skeleton`, `sections` and `interplay`.

`harmony` is `medium` throughout because the methods cover intervals, blend and vowel matching, but no rock-backing-vocal transcription study exists.

## Uncertainties by Style

- **Classic-rock**: the three-part root-fifth-octave stack is audible on many records, but no method describes the exact entry points. The verse stack is the best-supported part; the chorus third is an interpretation.
- **Hard-rock**: the shout and octave doubling are supported by Sadolin's distortion modes, but the exact gang size and tuning are not documented.
- **Garage-rock**: no dedicated source. The ragged unison is drawn from 1960s singles; `skeleton`, `sections` and `interplay` are `low`.
- **Punk**: Sadolin supports the shout production, but the gang-vocal arrangement is drawn from records. `sections` and `interplay` are `low`.
- **Pop-punk**: the three-part 'whoa' stack is audible, but no method covers it; only the production is supported.
- **Grunge**: the flat octave doubling is drawn from records; `sections` and `interplay` are `low`.
- **Alt-indie-rock**: the single soft harmony line is drawn from records; `skeleton`, `sections` and `interplay` are `low`.
- **Halftime-rock**: the low drone is drawn from records; `skeleton`, `sections` and `interplay` are `low`.
- **Southern-rock**: the three-part thirds-and-sixes stack is well attested, but no southern-rock vocal method exists; `sections` and `interplay` are `low`.
- **Post-rock**: the wordless choir is drawn from records; no method covers it, so `skeleton`, `sections` and `interplay` are `low`.

## Notation Notes

- Voice stacks are written as chord-relative tokens with an interval label that matches the stack size: `[cluster]` for three to six notes, `[mono]` for one, `[unison+12]` for root plus octave.
- Held vowels use `~` for every held step. There are no dead notes in a voice lane.
- The figures describe entry, cut-off and rhythm. Vowel shape, breath and tuning are described in the cards, because the pattern format has no token for them.
