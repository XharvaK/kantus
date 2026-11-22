#include "engine/PluginScanWorker.h"

#include <utility>

namespace kantus {

namespace {

// Exit codes agreed with runVst3ScanWorker() and runVst3HarvestWorker() in src/app/Vst3ScanWorkerMain.cpp.
constexpr int kCleanExitCode = 0;
constexpr int kFailureExitCode = 1;
constexpr int kBadArgumentsExitCode = 2;

// Stage 2 instantiates each plugin type, which is slower than a description read.
constexpr int kHarvestTimeoutMilliseconds = 30000;

// Bounds the walk into a bundle that has no module binary at the usual path.
constexpr int kMaxBundleEntriesWalked = 4096;

// Serialises every child launch: two threads must never share one plugin's result file.
juce::CriticalSection& workerLock()
{
    static juce::CriticalSection lock;
    return lock;
}

juce::File workerTempDirectory()
{
    return juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getChildFile("Kantus")
        .getChildFile("Vst3Scan");
}

// A Windows path cannot contain a double quote, so wrapping each argument is
// enough for CreateProcess to keep a path with spaces together.
juce::String quoteArgument(const juce::String& argument)
{
    return argument.quoted();
}

juce::String describeExitCode(int exitCode)
{
    return "0x" + juce::String::toHexString(static_cast<juce::uint32>(exitCode));
}

} // namespace

//==============================================================================
namespace {

// The label and hash part of a result file name. The hash covers the full path, so two
// folders that both hold "Plugin.vst3" still get different files.
juce::String fileStemFor(const juce::File& vst3File)
{
    // Lower case and forward slashes keep the name stable for the one Windows file
    // spelled with different separators or casing.
    const auto key = vst3File.getFullPathName().replaceCharacter('\\', '/').toLowerCase();
    const auto hash = juce::String::toHexString(static_cast<juce::int64>(key.hashCode64()));

    auto label = juce::File::createLegalFileName(vst3File.getFileNameWithoutExtension());
    label = label.retainCharacters("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_");

    if (label.length() > 48)
        label = label.substring(0, 48);

    if (label.isEmpty())
        label = "plugin";

    return label + "-" + hash;
}

} // namespace

juce::File PluginScanWorker::resultFileFor(const juce::File& vst3File, const juce::File& tempDir)
{
    return tempDir.getChildFile("vst3-scan-" + fileStemFor(vst3File) + ".xml");
}

//==============================================================================
PluginScanWorker::ChildProcessOutcome
PluginScanWorker::runCommandLineWithTimeout(const juce::String& commandLine, int timeoutMs)
{
    ChildProcessOutcome outcome;

    if (commandLine.trim().isEmpty())
        return outcome;

    juce::ChildProcess child;
    if (! child.start(commandLine, 0))
        return outcome;

    outcome.started = true;

    // Wait in short slices so a cancelled scan can kill the child and release workerLock().
    // A single long wait is what made cancelScan() fall through to TerminateThread.
    constexpr int kSliceMs = 50;
    const int budget = juce::jmax(0, timeoutMs);
    int waited = 0;

    while (waited < budget) {
        const int slice = juce::jmin(kSliceMs, budget - waited);

        if (child.waitForProcessToFinish(slice) || ! child.isRunning()) {
            outcome.finished = true;
            outcome.exitCode = static_cast<int>(child.getExitCode());
            return outcome;
        }

        waited += slice;

        if (juce::Thread::currentThreadShouldExit()) {
            child.kill();
            child.waitForProcessToFinish(2000);
            outcome.killed = true;
            outcome.exitCode = static_cast<int>(child.getExitCode());
            return outcome;
        }
    }

    child.kill();
    child.waitForProcessToFinish(2000);
    outcome.killed = true;
    outcome.exitCode = static_cast<int>(child.getExitCode());
    return outcome;
}

PluginScanWorker::ChildProcessOutcome
PluginScanWorker::runCommandLineWithTimeoutForTest(const juce::String& commandLine, int timeoutMs)
{
    const juce::ScopedLock lock(workerLock());
    return runCommandLineWithTimeout(commandLine, timeoutMs);
}

//==============================================================================
PluginScanWorker::PluginScanWorker(juce::File executablePath, int timeoutMs)
    : executable(std::move(executablePath)),
      timeoutMilliseconds(juce::jmax(1, timeoutMs))
{
}

PluginScanWorker::Result PluginScanWorker::scanFile(const juce::File& vst3File) const
{
    Result result;
    result.file = vst3File.getFullPathName();

    if (! executable.existsAsFile()) {
        result.error = "Scanner executable not found: " + executable.getFullPathName();
        return result;
    }

    if (! vst3File.exists()) {
        result.error = "Plugin file not found: " + vst3File.getFullPathName();
        return result;
    }

    if (! vst3File.hasFileExtension(".vst3")) {
        result.error = "Not a VST3 file: " + vst3File.getFullPathName();
        return result;
    }

    // Serialise scans: two threads scanning the same plugin would share a result file,
    // and the plugin manager has no reason to run two plugin loads at once.
    const juce::ScopedLock lock(workerLock());

    const juce::File resultFile = resultFileFor(vst3File, workerTempDirectory());

    if (! resultFile.getParentDirectory().createDirectory()) {
        result.error = "Could not create the scan result folder: "
                       + resultFile.getParentDirectory().getFullPathName();
        return result;
    }

    // A stale file from an earlier crashed scan must never be read as this scan's result.
    resultFile.deleteFile();

    const juce::String commandLine = quoteArgument(executable.getFullPathName())
                                   + " " + juce::String(workerFlag)
                                   + " " + quoteArgument(vst3File.getFullPathName())
                                   + " " + quoteArgument(resultFile.getFullPathName());

    const auto outcome = runCommandLineWithTimeout(commandLine, timeoutMilliseconds);

    if (! outcome.started) {
        result.error = "Could not launch the scanner process: " + executable.getFullPathName();
        return result;
    }

    if (outcome.killed || ! outcome.finished) {
        result.timedOut = true;
        result.error = "Scan timed out after " + juce::String(timeoutMilliseconds)
                       + " ms; the scanner process was terminated";
        resultFile.deleteFile();
        return result;
    }

    if (outcome.exitCode != kCleanExitCode) {
        if (outcome.exitCode == kFailureExitCode || outcome.exitCode == kBadArgumentsExitCode) {
            result.error = "Scanner reported a failure (exit code "
                           + juce::String(outcome.exitCode) + ")";
        } else {
            result.crashed = true;
            result.error = "Scanner crashed (exit code " + describeExitCode(outcome.exitCode) + ")";
        }

        resultFile.deleteFile();
        return result;
    }

    if (! resultFile.existsAsFile()) {
        // The child reached a clean exit code but never wrote its result, which is how
        // a plugin that calls ExitProcess() during the scan looks from out here.
        result.crashed = true;
        result.error = "Scanner exited without writing a result file";
        return result;
    }

    const auto xml = juce::XmlDocument::parse(resultFile);
    resultFile.deleteFile();

    if (xml == nullptr || ! xml->hasTagName("KNOWNPLUGINS")) {
        result.error = "Scanner wrote an unreadable result file";
        return result;
    }

    juce::KnownPluginList scanned;
    scanned.recreateFromXml(*xml);
    result.descriptions = scanned.getTypes();
    result.ok = true;
    return result;
}

//==============================================================================
PluginScanWorker::HarvestResult PluginScanWorker::harvestFile(const juce::File& vst3File) const
{
    HarvestResult result;
    result.file = vst3File.getFullPathName();

    if (! executable.existsAsFile()) {
        result.error = "Scanner executable not found: " + executable.getFullPathName();
        return result;
    }

    if (! vst3File.exists()) {
        result.error = "Plugin file not found: " + vst3File.getFullPathName();
        return result;
    }

    if (! vst3File.hasFileExtension(".vst3")) {
        result.error = "Not a VST3 file: " + vst3File.getFullPathName();
        return result;
    }

    const juce::ScopedLock lock(workerLock());

    const juce::File resultFile = workerTempDirectory()
                                      .getChildFile("vst3-harvest-" + fileStemFor(vst3File) + ".json");

    if (! resultFile.getParentDirectory().createDirectory()) {
        result.error = "Could not create the harvest result folder: "
                       + resultFile.getParentDirectory().getFullPathName();
        return result;
    }

    // A stale file from an earlier crashed harvest must never be read as this one's result.
    resultFile.deleteFile();

    const juce::String commandLine = quoteArgument(executable.getFullPathName())
                                   + " " + juce::String(harvestFlag)
                                   + " " + quoteArgument(vst3File.getFullPathName())
                                   + " " + quoteArgument(resultFile.getFullPathName());

    const auto outcome = runCommandLineWithTimeout(commandLine, kHarvestTimeoutMilliseconds);

    if (! outcome.started) {
        result.error = "Could not launch the harvest process: " + executable.getFullPathName();
        return result;
    }

    if (outcome.killed || ! outcome.finished) {
        result.timedOut = true;
        result.error = "Harvest timed out after " + juce::String(kHarvestTimeoutMilliseconds)
                       + " ms; the harvest process was terminated";
        resultFile.deleteFile();
        return result;
    }

    if (outcome.exitCode != kCleanExitCode) {
        if (outcome.exitCode == kFailureExitCode || outcome.exitCode == kBadArgumentsExitCode) {
            result.error = "Harvest reported a failure (exit code " + juce::String(outcome.exitCode) + ")";
        } else {
            result.crashed = true;
            result.error = "Harvest crashed (exit code " + describeExitCode(outcome.exitCode) + ")";
        }

        resultFile.deleteFile();
        return result;
    }

    if (! resultFile.existsAsFile()) {
        result.crashed = true;
        result.error = "Harvest exited without writing a result file";
        return result;
    }

    juce::var parsed;
    const auto text = resultFile.loadFileAsString();
    resultFile.deleteFile();

    if (juce::JSON::parse(text, parsed).failed() || ! parsed.isArray()) {
        result.error = "Harvest wrote an unreadable result file";
        return result;
    }

    for (const auto& item : *parsed.getArray())
        result.capabilities.push_back(PluginCapability::fromVar(item));

    result.ok = true;
    return result;
}

//==============================================================================
FileFingerprint PluginScanWorker::fingerprintFor(const juce::File& vst3)
{
    FileFingerprint fingerprint;
    fingerprint.path = vst3.getFullPathName();

    juce::File target = vst3;

    if (vst3.isDirectory()) {
        const auto moduleBinary = vst3.getChildFile("Contents")
                                      .getChildFile("x86_64-win")
                                      .getChildFile(vst3.getFileName());

        if (moduleBinary.existsAsFile()) {
            target = moduleBinary;
        } else {
            juce::File newest;
            juce::Time newestTime;
            int walked = 0;

            for (const auto& entry : juce::RangedDirectoryIterator(vst3, true, "*", juce::File::findFiles)) {
                if (++walked > kMaxBundleEntriesWalked)
                    break;

                const auto file = entry.getFile();
                const auto modified = file.getLastModificationTime();
                if (newest == juce::File{} || modified > newestTime) {
                    newest = file;
                    newestTime = modified;
                }
            }

            if (newest != juce::File{})
                target = newest;
        }
    }

    fingerprint.mtimeMs = target.getLastModificationTime().toMilliseconds();
    fingerprint.byteSize = target.existsAsFile() ? target.getSize() : 0;
    return fingerprint;
}

//==============================================================================
bool PluginScanWorker::Blacklist::contains(const juce::File& file) const
{
    if (file == juce::File{})
        return false;

    for (const auto& path : files) {
        if (juce::File(path) == file)
            return true;
    }

    return false;
}

void PluginScanWorker::Blacklist::add(const juce::File& file)
{
    if (file == juce::File{} || contains(file))
        return;

    files.add(file.getFullPathName());
}

void PluginScanWorker::Blacklist::remove(const juce::File& file)
{
    for (int i = files.size(); --i >= 0;) {
        if (juce::File(files[i]) == file)
            files.remove(i);
    }
}

juce::var PluginScanWorker::Blacklist::toVar() const
{
    juce::Array<juce::var> items;
    items.ensureStorageAllocated(files.size());

    for (const auto& path : files)
        items.add(path);

    return juce::var(items);
}

PluginScanWorker::Blacklist PluginScanWorker::Blacklist::fromVar(const juce::var& value)
{
    Blacklist blacklist;

    const auto addPath = [&blacklist](const juce::var& item) {
        const auto path = item.toString().trim();
        if (path.isNotEmpty())
            blacklist.add(juce::File(path));
    };

    if (value.isArray()) {
        for (const auto& item : *value.getArray())
            addPath(item);
    } else if (value.isObject()) {
        // Accept a future {"files": [...]} shape as well as the current plain array.
        const auto& stored = value["files"];

        if (stored.isArray()) {
            for (const auto& item : *stored.getArray())
                addPath(item);
        } else {
            addPath(stored);
        }
    } else if (value.isString()) {
        addPath(value);
    }

    return blacklist;
}

} // namespace kantus
