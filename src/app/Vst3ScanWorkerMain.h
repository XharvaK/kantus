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

/** Runs Kantus as a single-file capability harvester (stage 2 of the VST3 scan).

    Called from KantusApplication::initialise() when the command line holds
    PluginScanWorker::harvestFlag, with

        --vst3-harvest-worker <pluginFile> <capabilityJsonFile>

    Instantiates each type in the file at 48 kHz and a 512 sample block, prepares it,
    harvests its CapabilityExporter fields and releases it, then writes a JSON array of
    PluginCapability objects. Returns 0 on success, 2 for bad arguments and 1 when the
    plugin is missing or the result cannot be written. A type that fails to instantiate
    is written with harvestError set, so the array still covers every type.

    Never opens audio devices, creates windows, or starts the main application.
*/
int runVst3HarvestWorker(const juce::StringArray& args);

} // namespace kantus
