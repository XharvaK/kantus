# Listening pack analyser

Grades a rendered listening pack against each song's written plan, so a wave can be compared with the last one before Doc listens.

```
Kantus --render-player-pack --out <pack dir> --wave <name>
python3 scripts/listening/analyze_pack.py <pack dir> <out dir> [--compare <old out dir>/analysis.json]
```

On Windows use `py` instead of `python3`. Standard library only.

It reads `NN_slug_plan.json` (bars, sections, chords, meters, tempos, lanes), `NN_slug.mid` (one track per lane) and `NN_slug.wav` from the pack, and writes `analysis.json` (every number) and `report.md` (a table per song).

The gate it prints per song:
- pitched parts repeat what they played one of the last 2 times the same chord came in its section (at least 50% of bars)
- the drums repeat their groove (at least 60% of bars match one of the 2 bars before)

Both repeat checks score only anchor and varied bars (fill bars are left out), and compare a bar only with earlier anchor or varied bars of the same section that have the same length in 16th steps. The role of a bar mirrors `phraseRoleInSection` in `BandContext.cpp` (`phrase_role` in the analyser).
- the chorus is at least 2 dB louder than the verse
- no sample reaches 0.999 of full scale (clipped samples, target 0)
- bar 1 is not silent (within 6 dB of the song median)
- no part starts a note in the last half beat (the song ends instead of being cut off)
- the band reads every section name

`role_for_name` mirrors `BandContext::roleForName`; keep the two in step.
