Reference manual for dynamic broadcast mics. Never assume Doc used this mic on a track unless confirmed by session input/track facts or Doc's words.

# Vocal Chain for Dynamic Broadcast Mics

Applies to low-output dynamic broadcast microphones: RODE PodMic, Shure SM7B, Electro-Voice RE20 and similar. These mics are dark, tight and low output, so the chain adds gain and presence without adding mud.

## 1. Input and gain staging

- Set the interface gain so speech peaks land between -12 and -6 dBFS.
- Do not use the chain to fix a recording that clipped. Re-record if the peaks are over 0 dBFS.
- Aim for a nominal -18 dBFS RMS on the raw take before any processing.
- If the take is noisy, the problem is gain before the interface, not the plug-in chain.

## 2. High-pass filter

- 80-100 Hz, 12 dB per octave.
- Use 100 Hz for close speech, 80 Hz for a deeper voice with body.
- Do not high-pass above 120 Hz. These mics already lose weight, and a higher cut makes them thin.

## 3. Proximity mud check

- Sweep 220-300 Hz and cut 2-3 dB if the voice sounds boxy.
- A narrow cut at 250 Hz is usually enough. A wide cut removes chest tone.
- If the voice is already thin, skip this stage rather than cutting further.

## 4. Presence

- Check 3.5 kHz. Add 1-2 dB with a medium Q if words are hard to follow.
- Cut 1-2 dB instead if the mic sits close and the take already sounds hard.
- Above 5 kHz these mics roll off. A gentle shelf at 6-8 kHz is safer than a big spike at 4 kHz.

## 5. Compression

- Gentle FET or optical style, 3:1 ratio.
- 3-5 dB of gain reduction on the loudest phrases, not more.
- Attack 10-20 ms, release 100-150 ms.
- A second stage with 1-2 dB of reduction is fine for a very dynamic read.

## 6. De-esser

- Target 6-8 kHz.
- 2-4 dB of reduction on the loudest S sounds is enough.
- Check the "sh" and "ch" sounds as well as the S. Over-de-essing makes a lisp.

## 7. Space

- Send to a plate: the send menu makes a bus with a Plate Reverb.
- Use the kantusStudioReverb preset Lead Vocal Plate with preDelayMs at 30.
- Keep the send around -12 to -14 dB for a lead, -18 dB for a double.
- Filter the return to 120 Hz-6 kHz.
- Use a Room Reverb bus only for a small amount of shared space, or not at all.

## 8. Placement in the mix

- The vocal owns 500 Hz-2.5 kHz. Carve guitars and keys 2-4 kHz rather than raising the vocal.
- Keep the vocal in the centre. Width comes from doubles and the plate, not from panning the lead.
- Backing vocals can be wider and 3-6 dB lower, with more air and less compression.

## 9. Delivery checks

- Confirm the take is not clipping before the chain.
- Check mono. The vocal must stay forward.
- Check on a small speaker. Words must be clear without the low end.
- Confirm the send reaches an Aux Bus track before claiming the plate is active.
