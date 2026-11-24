# Bounce Checklist

Reference sheet for the last pass before a render leaves the session. Run it in order, every time.

## 1. Session state

- Save the project before bouncing. A render that changes the session is a render to redo.
- Confirm the file path is outside the project bundle unless the deliverable is a session archive.
- Confirm no track is soloed by accident. Check mute and solo on every track, including aux buses.
- Confirm the master is not muted or dimmed.

## 2. Master chain

- MasterLimiterPlugin active on the master, not bypassed, ceiling at -1.0 dB.
- No second limiter stacked after it. Two limiters take twice the reduction and sound worse.
- Master EQ and compression before the limiter.
- Master trim set so the limiter takes no more than 3-5 dB on the loudest section.

## 3. Peak and clipping

- `clippedSamples` must be 0.
- `truePeakDb` must be at or below -1.0.
- Sample peak alone is not enough. Inter-sample peaks clip converters.
- If either check fails, lower the master or the limiter input. Do not lower the limit ceiling to hide it.
- Measure with `analysis.measure` on the render, or `analysis.measureEdit` on the master before rendering.

## 4. Bounds and content

- Cycle bounds verified: start and end land on bar lines, with 3-5 seconds of tail after the last note.
- No bar of silence at the start unless the song asks for it.
- No count-in left in.
- Fade-out length matches the arrangement. A 1-bar fade on a 4-bar outro sounds like a mistake.
- Check the tail decay. Reverb and delay should fall below -60 dBFS before the file ends.

## 5. Format

- 24-bit WAV for masters and for anything that will be processed again.
- 16-bit WAV or MP3 only for delivery copies, and only from the 24-bit master.
- Sample rate matches the session, usually 44.1 or 48 kHz. Do not upsample a 44.1 kHz session to 96 kHz for no reason.
- Dither only when reducing bit depth. 24-bit delivery needs no dither.
- Use TPDF or high-pass TPDF for 16-bit. Do not dither twice.
- Loudness normalisation on export is off unless the brief asks for it.

## 6. Loudness and delivery

- Streaming master: -14 LUFS integrated, -1.0 dBTP.
- Modern loud master: -9 LUFS integrated, -1.0 dBTP.
- Club or DJ copy: ask before going louder than -8 LUFS.
- MP3 delivery at 320 kbps from the WAV master, never from another MP3.
- Name the file with song, version and date. No spaces if the file is going to a web pipeline.

## 7. Listening checks

- Listen to the render, not the session. They are not the same.
- Check the first five seconds and the last five seconds. Most defects live there.
- Check mono.
- Check on a phone speaker. The vocal and the kick must survive.
- Check the loudest chorus at low volume. If it falls apart quietly, it is over-compressed.

## 8. Close out

- Record the loudness and true peak values in the session notes.
- Keep the pre-master bounce. It is the only way back from a bad master.
- Confirm `render.status` reports complete before sending the file.
- If the render failed, read the error and fix the cause. Do not re-run the same command and hope.
