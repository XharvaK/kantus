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

} // namespace kantus::tests
