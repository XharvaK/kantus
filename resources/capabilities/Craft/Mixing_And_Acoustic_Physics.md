# Mixing and Acoustic Physics

Reference sheet for the physical reasons a mix reads as loud, deep or muddy, and for the order of operations that respects them.

## Loudness perception

- A 1 dB change is audible on a familiar part. Below 0.5 dB it is not worth an argument.
- Louder always reads as better in a quick A/B. Match loudness before judging tone.
- The ear is most sensitive around 2-5 kHz. Presence lifts there also raise fatigue.
- Low end needs far more energy to read as equal loudness. A bass at the same meter reading as a vocal will feel quieter.
- Short sounds need more peak energy to read as loud as long sounds.
- LUFS integrates over time. A dense chorus at -14 LUFS sounds louder than a sparse verse at -14 LUFS.

## EQ order

- Subtract first, add second. A cut removes the reason for a boost.
- Cut narrow, boost wide. Narrow boosts ring; narrow cuts hide.
- Find a problem band by boosting it 6 dB with a narrow Q, then cut it until the problem goes away, then remove the boost.
- High-pass everything that has no musical content in the sub band. Kick, bass and 808 are the exceptions.
- Shelf cuts at 150-350 Hz open more space than a dozen narrow cuts.
- Add air last, after compression, so the compressor does not pump the top end.

## Reverb and space

- Pre-delay separates the dry source from the tail. Vocals: 20-45 ms.
- On faster songs use 20-25 ms. On ballads 30-45 ms.
- Filter the return: 120 Hz to 6 kHz is the default window. Below 120 Hz the tail turns to mud, above 6 kHz it turns to hiss.
- Shorter decay for rhythm parts, longer for pads and lead lines.
- Level the return 10-18 dB below the dry source. If it is audible as a separate thing, it is too loud.
- One shared room plus one plate covers most songs. A third reverb usually costs clarity.

## Delay

- Eighth and dotted-eighth delays sit inside the groove. Quarter notes feel like a second part.
- Duck the delay against the dry signal so repeats open only in the gaps.
- Filter feedback: high-pass around 300 Hz and low-pass around 5 kHz.
- Ping-pong only on wide sources. On a centred vocal it pulls the image apart.
- Keep feedback under 45 percent unless the delay is the effect.

## Phase and mono

- Check every mix in mono. A part that disappears was never really there.
- Two microphones on one source need a phase flip test, not a guess.
- A short delay under 10 ms on a doubled part comb-filters. Move it further or align it.
- Narrow synth layers often add width by phase tricks that collapse badly. Verify in mono.

## Depth and dynamics

- Depth comes from level, reverb, and high-frequency loss, in that order.
- Compression reduces depth. Compress the parts that must stay forward, leave the pads alone.
- Parallel compression adds density without flattening the transient. Keep the parallel path filtered.
- Automate the last 1-2 dB by hand. A static fader on a chorus always reads as flat.

## Practical order

1. Gain stage every track to a nominal -18 dBFS RMS.
2. Clean the low end with high-pass filters.
3. Fix masking with arrangement, then EQ, then dynamics.
4. Compress individual parts.
5. Add sends and effects.
6. Automate levels and mutes.
7. Check mono, then check on a small speaker, then check loudness targets.
