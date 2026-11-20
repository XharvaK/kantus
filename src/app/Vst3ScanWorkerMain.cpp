#include "app/Vst3ScanWorkerMain.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace kantus {

namespace {

constexpr int kSuccess = 0;
constexpr int kFailure = 1;
constexpr int kBadArguments = 2;

juce::File resolveWorkerPath(const juce::String& argument)
{
    // getChildFile() returns the argument unchanged when it is already absolute.
    return juce::File::getCurrentWorkingDirectory().getChildFile(argument);
}

bool writeResultXml(const juce::File& resultFile, const juce::KnownPluginList& scanned)
{
    if (! resultFile.getParentDirectory().createDirectory())
        return false;

    const auto xml = scanned.createXml();
    if (xml == nullptr)
        return false;

    return xml->writeTo(resultFile);
}

} // namespace

int runVst3ScanWorker(const juce::StringArray& args)
{
    const int flagIndex = args.indexOf(PluginScanWorker::workerFlag);
    if (flagIndex < 0 || flagIndex + 2 >= args.size())
        return kBadArguments;

    const juce::File pluginFile = resolveWorkerPath(args[flagIndex + 1]);
    const juce::File resultFile = resolveWorkerPath(args[flagIndex + 2]);

    if (! pluginFile.exists())
        return kFailure;

    // Refuse a result path that would overwrite the plugin (a VST3 can be a folder,
    // so this also catches a result file placed inside the bundle).
    if (resultFile == pluginFile || resultFile.isAChildOf(pluginFile))
        return kBadArguments;

   #if JUCE_PLUGINHOST_VST3
    juce::AudioPluginFormatManager formats;
    formats.addFormat(std::make_unique<juce::VST3PluginFormat>());

    auto* format = formats.getFormat(0);
    if (format == nullptr)
        return kFailure;

    // A stale result from an earlier run must not be mistaken for this scan.
    resultFile.deleteFile();

    juce::KnownPluginList scanned;
    juce::OwnedArray<juce::PluginDescription> found;
    scanned.scanAndAddFile(pluginFile.getFullPathName(), false, found, *format);
    scanned.sort(juce::KnownPluginList::sortAlphabetically, true);

    return writeResultXml(resultFile, scanned) ? kSuccess : kFailure;
   #else
    juce::ignoreUnused(resultFile);
    return kFailure;
   #endif
}

} // namespace kantus
