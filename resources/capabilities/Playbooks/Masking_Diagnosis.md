# Masking Diagnosis

Reference sheet for reading `analysis.masking` and for fixing overlap in the right order.

## What the measurement returns

- `pairs`: up to twelve track pairs, sorted by overlap score, highest first.
- `trackA`, `trackB`: the two track names.
- `trackAId`, `trackBId`: their ids, for follow-up commands.
- `overlapScore`: 0 to 1. The share of shared energy between the two tracks across the spectrum.
- `hotBands`: the frequency centres where both tracks sit within 12 dB of each other and above -58 dB.
- `lowMud`: true when both tracks carry energy below 160 Hz.
- `suggestion`: a starting move, not an instruction to follow blindly.
- `trackCount`: how many tracks were measured.
- Silent tracks are ignored, so a pair with a muted track will not appear.

## Reading the result

- 0.8 to 1.0: the two parts are effectively the same part. Fix arrangement first.
- 0.6 to 0.8: strong overlap. One cut or one octave move will usually clear it.
- 0.4 to 0.6: some overlap. Worth checking which bands are hot.
- Below 0.4: leave it alone unless the mix clearly feels crowded.
- `lowMud` true means the pair is fighting below 160 Hz. High-pass one of them before any other move.
- A wide spread of hot bands means broad tonal similarity. A single hot band means one frequency collision.

## Three classic collisions

### Kick and bass, 60-110 Hz

- Both want the same octave. Decide who owns the fundamental.
- Kick: 50-70 Hz fundamental, 2-4 kHz click. Bass: 70-120 Hz weight, 700-900 Hz growl.
- Cut 2-3 dB at 80-100 Hz on the bass, or high-pass the kick at 40 Hz and the bass at 30 Hz.
- Do not cut both. One owner per band.
- If the bass note changes and the kick does not, a static EQ cut only fixes part of the problem. Automate it or duck the bass with the kick.

### Vocal and guitars or keys, 180-350 Hz and 2-4 kHz

- 180-350 Hz is body. Two sources there read as mud.
- 2-4 kHz is intelligibility and pick attack. Two sources there read as harsh.
- Carve 2-3 dB at 250-350 Hz from the guitars or keys when the vocal is present.
- Carve 2-4 kHz from the rhythm parts rather than boosting the vocal.
- If the part only overlaps in the chorus, automate the cut instead of applying it to the whole song.

### Snare and pads

- The snare crack lives at 3-5 kHz and the pad air at 5-12 kHz.
- A pad with a wide 3-6 kHz band buries the snare without sounding loud.
- High-pass the pad at 200-300 Hz and shelf down 1-2 dB above 3 kHz.
- If the snare still disappears, shorten the pad or move it in time.

## Fix order

1. Arrangement: mute a doubled part, move one part an octave, or alternate the two in time.
2. Level: lower the less important part by 1-3 dB with Trim. Do not raise the important one.
3. EQ: cut the shared band on one part. Narrow Q for a resonance, wide shelf for a region.
4. Dynamics: sidechain the pad or bass from the kick, or duck the guitar from the vocal.
5. Space: pull back the reverb return. Reverb is the most common hidden source of overlap.

## Verification

- Re-run `analysis.masking` after the change. The pair should drop or leave the top of the list.
- Check in mono. A cut that only works in stereo is not a fix.
- Check the soloed part. If it sounds broken alone, the cut is too deep.
- Confirm the move helped the section that mattered, not only the whole-song average.
