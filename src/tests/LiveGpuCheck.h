#pragma once

#include <juce_core/juce_core.h>

namespace kantus::tests {

/** Komites Live L1, on demand only (never part of --self-test):

      KantusTests.exe --live-gpu-check [--input <backing.wav>] [--seconds 20] [--preset bass_slap]
                      [--out <folder>]

    Starts the real engine from the KomitesLive settings, plays the backing through a player at
    real-time pace (a simulated audio thread: 512-sample blocks at the backing's rate), and
    writes <out>/live-gpu-check.json (start seconds, engine frame ms p50/p95/max, late frames,
    stale answers, refused pushes, VRAM) plus <out>/player.wav and <out>/mix.wav. Returns 0
    when late frames are 0 and p95 is under 35 ms, else 1. */
int runLiveGpuCheck (const juce::StringArray& args);

/** Audio to generated audio with the real engine, the app's whole path (also on demand only):

      KantusTests.exe --imitate-check <recording.wav> [--as "tight funk drum kit"] [--closeness 0.5]
                      [--out <result.wav>]

    Imports the recording into an empty project, guesses beatbox or melody, runs AudioImitation
    and copies the take it placed. Returns 0 when there is one. */
int runImitateCheck (const juce::StringArray& args);

/** Write This Part with the real engine, the app's whole path (also on demand only):

      KantusTests.exe --write-check <backing.wav> [--bpm 120] [--preset bass_slap] [--as "..."]
                      [--chords "C G Am F"] [--out <folder>]

    Imports the backing, halves it into a Verse and a Chorus (Chorus energy High), has one player
    write both, and copies the two takes to <out>/verse.wav and <out>/chorus.wav, each as long as
    its section. Returns 0 when both are there. */
int runWriteCheck (const juce::StringArray& args);

} // namespace kantus::tests
