# Gain Staging and LUFS

Reference sheet for keeping a session clean before loudness becomes a decision.

## Track targets

| Stage | Target | Notes |
| --- | --- | --- |
| Raw recording | -18 dBFS nominal RMS | peaks between -12 and -6 dBFS |
| After trim | -18 dBFS nominal RMS | the same target on every track, before FX |
| Bus with compression | -16 to -12 dBFS | compression adds density, not level |
| Master before limiter | -6 to -3 dBFS peaks | room for the limiter to work |
| Streaming master | -14 LUFS integrated | -1.0 dBTP ceiling |
| Modern loud master | -9 LUFS integrated | -1.0 dBTP ceiling, only when asked |

## Trim and volume are different tools

- `mixer.setTrim` changes the pre-fader Trim stage. It moves the level going into the inserts and the fader.
- Volume automation moves the fader after the inserts. It does not change how hard the compressor works.
- Setting Trim first means later volume automation does not change the amount of compression.
- Moving a fader to fix a level problem leaves a hidden automation shadow: the fader now disagrees with the trim, and any later automation fights the new position.
- Rule: fix static level balance with Trim, fix movement with volume automation.
- Trim is limited to -24 to +24 dB. If a track needs more, the clip gain or the recording is wrong.

## Order of operations

1. Trim every track to the same nominal level.
2. Compress individual parts.
3. Automate levels and mutes.
4. Add effects and sends.
5. Set the master chain.
6. Measure loudness and true peak.

## Measuring

- `analysis.measure` reads one audio file and returns integrated LUFS, true peak and clipped samples.
- `analysis.measureEdit` reads the project offline and returns per-track and master metrics.
- Measure the master, not a single track, when judging delivery loudness.
- Measure before and after any gain change. Do not trust the fader value as a loudness reading.
- True peak is not sample peak. A file under 0 dBFS sample peak can still clip on a converter.

## Master targets

- Streaming, dynamic master: -14 LUFS integrated, true peak at or below -1.0 dBTP.
- Streaming, louder master: -11 to -12 LUFS, still -1.0 dBTP. Ask before going louder.
- Modern pop, loud master: -9 LUFS. Sparse arrangements suffer at this level; check the verses.
- Club or DJ delivery: -8 to -7 LUFS is common but not a default.
- Do not normalise the master to a loudness number and then also limit it. Choose one stage for loudness and one for peak safety.

## Limiter rules

- The master limiter sits last in the master chain and stays active when bouncing.
- Ceiling -1.0 dB. Leave it there unless delivery asks otherwise.
- If the limiter takes more than 4-5 dB of gain reduction, fix the mix rather than pushing harder.
- Gain reduction on a crowded chorus should be steady, not pumping on the kick.

## Common failures

- Every track recorded hot, then attenuated 12 dB on each fader. Record at the target instead.
- Trim raised to fix a quiet take that also has noise. The noise rose with it.
- Master pushed to -9 LUFS for a ballad with one vocal and a piano.
- LUFS met on an export that still clips because true peak was ignored.
