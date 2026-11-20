#pragma once

#include "engine/PluginScanWorker.h"

#include <juce_core/juce_core.h>

namespace kantus {

/** Runs Kantus as a single-file VST3 scan worker.

    Called from KantusApplication::initialise() when the command line holds
    PluginScanWorker::workerFlag, with

        --vst3-scan-worker <pluginFile> <resultXmlFile>

    Scans only that file, writes its PluginDescriptions as a KnownPluginList XML,
    and returns 0 even when the file holds no plugin types. Returns 2 for bad
    arguments and 1 when the plugin is missing or the result cannot be written.

    Never opens audio devices, creates windows, or starts the main application.
*/
int runVst3ScanWorker(const juce::StringArray& args);

} // namespace kantus
