#include "engine/PluginScanWorker.h"

#include <utility>

namespace kantus {

namespace {

// Exit codes agreed with runVst3ScanWorker() in src/app/Vst3ScanWorkerMain.cpp.
constexpr int kCleanExitCode = 0;
constexpr int kFailureExitCode = 1;
constexpr int kBadArgumentsExitCode = 2;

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
juce::File PluginScanWorker::resultFileFor(const juce::File& vst3File, const juce::File& tempDir)
{
    // Lower case and forward slashes keep the name stable for the one Windows file
    // spelled with different separators or casing. The hash covers the full path,
    // so two folders that both hold "Plugin.vst3" still get different files.
    const auto key = vst3File.getFullPathName().replaceCharacter('\\', '/').toLowerCase();
    const auto hash = juce::String::toHexString(static_cast<juce::int64>(key.hashCode64()));

    auto label = juce::File::createLegalFileName(vst3File.getFileNameWithoutExtension());
    label = label.retainCharacters("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_");

    if (label.length() > 48)
        label = label.substring(0, 48);

    if (label.isEmpty())
        label = "plugin";

    return tempDir.getChildFile("vst3-scan-" + label + "-" + hash + ".xml");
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

    // waitForProcessToFinish sleeps between checks; this is the only wait loop.
    if (child.waitForProcessToFinish(juce::jmax(0, timeoutMs)) || ! child.isRunning()) {
        outcome.finished = true;
        outcome.exitCode = static_cast<int>(child.getExitCode());
        return outcome;
    }

    child.kill();
    child.waitForProcessToFinish(2000);
    outcome.killed = true;
    outcome.exitCode = static_cast<int>(child.getExitCode());
    return outcome;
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
    static juce::CriticalSection scanLock;
    const juce::ScopedLock lock(scanLock);

    const juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                   .getChildFile("Kantus")
                                   .getChildFile("Vst3Scan");
    const juce::File resultFile = resultFileFor(vst3File, tempDir);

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

//==============================================================================
// Red stub: roadmap 6.5A-3 replaces this with the real fingerprint.
FileFingerprint PluginScanWorker::fingerprintFor(const juce::File& vst3)
{
    FileFingerprint fingerprint;
    fingerprint.path = vst3.getFullPathName();
    return fingerprint;
}

} // namespace kantus
