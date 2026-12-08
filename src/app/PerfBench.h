#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

/** P0: Kantus.exe --perf-bench --out <folder> [options]. Measures the audio callback through
    Tracktion's hosted device (no sound card), timed message-thread jobs, and the UI thread.
    Writes perf_bench.json and perf_bench.md into the folder. Returns the exit code. */
int runPerfBench(const juce::StringArray& args,
                 const std::function<void(const juce::String&)>& say,
                 const juce::String& commit);

} // namespace kantus
