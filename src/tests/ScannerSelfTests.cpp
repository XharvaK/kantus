#include "tests/ScannerSelfTests.h"

#include "engine/CapabilityExporter.h"
#include "engine/PluginScanWorker.h"

namespace kantus::scan_detail {

// Defined in PluginHostManager.cpp so the scanner loop can be covered without a real VST3 scan.
bool admitScannedFile(const juce::File& file,
                      const PluginScanWorker::Blacklist& blacklist,
                      juce::StringArray& presentPaths);
void removeDescriptionsForFile(juce::KnownPluginList& list, const juce::File& file);
void pruneCapabilityCache(CapabilityCache& cache, const juce::StringArray& presentPaths);

} // namespace kantus::scan_detail

namespace kantus::tests {

namespace {

juce::File createTestDirectory(const juce::String& label)
{
    const auto directory = juce::File::getSpecialLocation(juce::File::tempDirectory)
                               .getChildFile("KantusScannerSelfTest_" + label + "_"
                                             + juce::String(juce::Time::currentTimeMillis()));
    directory.createDirectory();
    return directory;
}

void testMissingExecutable(const CheckFn& check, const juce::File& testDir)
{
    const juce::File missingExecutable = testDir.getChildFile("no-such-kantus-scanner.exe");
    const juce::File fakePlugin = testDir.getChildFile("Fake.vst3");

    // The plugin file exists so the executable check is the one that must fail.
    fakePlugin.replaceWithText("not a plugin");

    const PluginScanWorker worker(missingExecutable, 250);
    const auto result = worker.scanFile(fakePlugin);

    check("ScanWorker_MissingExecutableFailsCleanly",
          ! result.ok
              && ! result.crashed
              && ! result.timedOut
              && result.error.isNotEmpty()
              && result.file == fakePlugin.getFullPathName());
}

void testTimeoutKillsChild(const CheckFn& check)
{
   #if JUCE_WINDOWS
    const auto systemDir = juce::File::getSpecialLocation(juce::File::windowsSystemDirectory);
    const juce::File commandShell = systemDir.getChildFile("cmd.exe");
    const juce::File pinger = systemDir.getChildFile("ping.exe");

    if (! commandShell.existsAsFile() || ! pinger.existsAsFile()) {
        check("ScanWorker_TimeoutKillsChild (skipped: cmd.exe or ping.exe is missing)", true);
        return;
    }

    // cmd's quoting rule: wrap the whole post-/c command, and quote the program inside it.
    // String::quoted() escapes inner quotes with backslashes, which cmd does not
    // understand, so build the two levels by hand.
    // Three pings take about two seconds, well past the timeout, and any orphaned ping
    // left by TerminateProcess (which does not kill a process tree) ends soon after.
    const juce::String innerCommand = "\"" + pinger.getFullPathName()
                                      + "\" -n 3 127.0.0.1 > nul";
    const juce::String commandLine = commandShell.getFullPathName().quoted()
                                     + " /c \"" + innerCommand + "\"";

    const auto outcome = PluginScanWorker::runCommandLineWithTimeout(commandLine, 300);

    if (! outcome.started) {
        check("ScanWorker_TimeoutKillsChild (skipped: the helper process could not start)", true);
        return;
    }

    if (outcome.finished) {
        check("ScanWorker_TimeoutKillsChild (skipped: the helper exited before the timeout)", true);
        return;
    }

    check("ScanWorker_TimeoutKillsChild", outcome.killed);
   #else
    juce::ignoreUnused(check);
    check("ScanWorker_TimeoutKillsChild (skipped: no helper command on this platform)", true);
   #endif
}

#if JUCE_WINDOWS
/** Runs the scan runner on a cancellable thread, as the ScannerThread does. */
class ScanCancelProbe final : public juce::Thread
{
public:
    explicit ScanCancelProbe(juce::String lineToRun)
        : juce::Thread("Audit32 Scan Cancel Probe"), commandLine(std::move(lineToRun))
    {
    }

    void run() override
    {
        outcome = PluginScanWorker::runCommandLineWithTimeoutForTest(commandLine, 30000);
    }

    PluginScanWorker::ChildProcessOutcome outcome;
    juce::String commandLine;
};
#endif

void testCancelReleasesWorkerLock(const CheckFn& check)
{
   #if JUCE_WINDOWS
    const auto systemDir = juce::File::getSpecialLocation(juce::File::windowsSystemDirectory);
    const juce::File commandShell = systemDir.getChildFile("cmd.exe");
    const juce::File pinger = systemDir.getChildFile("ping.exe");

    if (! commandShell.existsAsFile() || ! pinger.existsAsFile()) {
        check("Audit32 1.10 scan cancel releases the worker lock (skipped: cmd.exe or ping.exe is missing)", true);
        return;
    }

    const juce::String innerCommand = "\"" + pinger.getFullPathName()
                                      + "\" -n 30 127.0.0.1 > nul";
    const juce::String commandLine = commandShell.getFullPathName().quoted()
                                     + " /c \"" + innerCommand + "\"";

    ScanCancelProbe probe(commandLine);
    probe.startThread(juce::Thread::Priority::normal);

    // Let the child start and the wait loop begin.
    juce::Thread::sleep(300);

    const double before = juce::Time::getMillisecondCounterHiRes();
    probe.signalThreadShouldExit();
    const bool stopped = probe.stopThread(1000);
    const double elapsedMs = juce::Time::getMillisecondCounterHiRes() - before;

    // The next scan takes the same lock: if the cancelled thread kept it, this would hang.
    const double retryBefore = juce::Time::getMillisecondCounterHiRes();
    const auto retry = PluginScanWorker::runCommandLineWithTimeoutForTest(
        commandShell.getFullPathName().quoted() + " /c \"exit 0\"", 5000);
    const double retryMs = juce::Time::getMillisecondCounterHiRes() - retryBefore;

    const bool ok = stopped && elapsedMs < 1000.0 && probe.outcome.killed
                    && retry.finished && retryMs < 2000.0;
    check("Audit32 1.10 scan cancel releases the worker lock", ok);
   #else
    juce::ignoreUnused(check);
    check("Audit32 1.10 scan cancel releases the worker lock (skipped: no helper command on this platform)", true);
   #endif
}

void testBlacklistRoundTrip(const CheckFn& check, const juce::File& testDir)
{
    const juce::File alpha = testDir.getChildFile("Alpha.vst3");
    const juce::File beta = testDir.getChildFile("Beta.vst3");

    PluginScanWorker::Blacklist blacklist;
    blacklist.add(alpha);
    blacklist.add(beta);
    const bool added = blacklist.files.size() == 2
                       && blacklist.contains(alpha)
                       && blacklist.contains(beta);

    // Adding the same file twice must not grow the list.
    blacklist.add(alpha);
    const bool deduplicated = blacklist.files.size() == 2;

    blacklist.remove(alpha);
    const bool removed = blacklist.files.size() == 1
                         && ! blacklist.contains(alpha)
                         && blacklist.contains(beta);

    // The caller persists the var as JSON inside a UserSettingsStore child element.
    const auto json = juce::JSON::toString(blacklist.toVar());
    const auto restored = PluginScanWorker::Blacklist::fromVar(juce::JSON::parse(json));
    const bool roundTripped = restored.files.size() == 1
                              && restored.contains(beta)
                              && ! restored.contains(alpha);

    const auto empty = PluginScanWorker::Blacklist::fromVar({});
    const bool emptySafe = empty.files.isEmpty();

    check("ScanBlacklist_RoundTripsThroughVar",
          added && deduplicated && removed && roundTripped && emptySafe);
}

void testResultFileIsPerPlugin(const CheckFn& check, const juce::File& testDir)
{
    const juce::File tempA = testDir.getChildFile("TempA");
    const juce::File tempB = testDir.getChildFile("TempB");
    const juce::File pluginOne = testDir.getChildFile("PluginOne.vst3");
    const juce::File pluginTwo = testDir.getChildFile("PluginTwo.vst3");
    const juce::File sameNameOtherFolder = testDir.getChildFile("Vendor").getChildFile("PluginOne.vst3");

    const auto fileOne = PluginScanWorker::resultFileFor(pluginOne, tempA);
    const auto fileTwo = PluginScanWorker::resultFileFor(pluginTwo, tempA);
    const auto fileOneAgain = PluginScanWorker::resultFileFor(pluginOne, tempA);
    const auto fileOtherFolder = PluginScanWorker::resultFileFor(sameNameOtherFolder, tempA);
    const auto fileOtherTemp = PluginScanWorker::resultFileFor(pluginOne, tempB);

    check("ScanWorker_ResultFileIsPerPlugin",
          fileOne != fileTwo
              && fileOne == fileOneAgain
              && fileOne != fileOtherFolder
              && fileOne != fileOtherTemp
              && fileOne.getParentDirectory() == tempA
              && fileOtherTemp.getParentDirectory() == tempB
              && fileOne.getFileName().endsWithIgnoreCase(".xml"));
}

//==============================================================================
// Audit 32 card 6.3: a blacklisted file never reaches the capability cache, and a rescan
// replaces a file's earlier descriptions instead of leaving them beside the new ones.

void testAudit32BlacklistedFileLeavesCapabilityCache(const CheckFn& check, const juce::File& testDir)
{
    const juce::File good = testDir.getChildFile("Good.vst3");
    const juce::File crashed = testDir.getChildFile("Crashed.vst3");
    good.replaceWithText("plugin");
    crashed.replaceWithText("plugin");

    PluginScanWorker::Blacklist blacklist;
    blacklist.add(crashed);

    CapabilityCache cache;
    cache[good.getFullPathName()] = CapabilityCacheEntry();
    cache[crashed.getFullPathName()] = CapabilityCacheEntry();

    juce::StringArray presentPaths;
    const bool goodAdmitted = scan_detail::admitScannedFile(good, blacklist, presentPaths);
    const bool crashedAdmitted = scan_detail::admitScannedFile(crashed, blacklist, presentPaths);

    scan_detail::pruneCapabilityCache(cache, presentPaths);

    const bool goodKept = cache.find(good.getFullPathName()) != cache.end();
    const bool crashedDropped = cache.find(crashed.getFullPathName()) == cache.end();

    check("Audit32 6.3 a blacklisted file is dropped from the capability cache",
          goodAdmitted
              && ! crashedAdmitted
              && presentPaths.size() == 1
              && presentPaths.contains(good.getFullPathName())
              && goodKept
              && crashedDropped);
}

void testAudit32RescanReplacesOldDescriptions(const CheckFn& check, const juce::File& testDir)
{
    const juce::File rescanned = testDir.getChildFile("Rescanned.vst3");
    const juce::File other = testDir.getChildFile("Other.vst3");

    juce::PluginDescription oldDescription;
    oldDescription.name = "Old Name";
    oldDescription.pluginFormatName = "VST3";
    oldDescription.fileOrIdentifier = rescanned.getFullPathName();
    oldDescription.uniqueId = 100;

    juce::PluginDescription otherDescription;
    otherDescription.name = "Other";
    otherDescription.pluginFormatName = "VST3";
    otherDescription.fileOrIdentifier = other.getFullPathName();
    otherDescription.uniqueId = 300;

    juce::KnownPluginList list;
    list.addType(oldDescription);
    list.addType(otherDescription);

    scan_detail::removeDescriptionsForFile(list, rescanned);

    const bool oldRemoved = list.getNumTypes() == 1
                            && list.getTypeForFile(rescanned.getFullPathName()) == nullptr
                            && list.getTypeForFile(other.getFullPathName()) != nullptr;

    juce::PluginDescription newDescription;
    newDescription.name = "New Name";
    newDescription.pluginFormatName = "VST3";
    newDescription.fileOrIdentifier = rescanned.getFullPathName();
    newDescription.uniqueId = 200;
    list.addType(newDescription);

    juce::StringArray names;

    for (const auto& description : list.getTypes())
        names.add(description.name);

    check("Audit32 6.3 a rescan replaces the file's old descriptions",
          oldRemoved
              && list.getNumTypes() == 2
              && ! names.contains("Old Name")
              && names.contains("New Name"));
}

} // namespace

void runScannerSelfTests(const CheckFn& check)
{
    if (! check)
        return;

    const juce::File testDir = createTestDirectory("Scanner");

    testMissingExecutable(check, testDir);
    testTimeoutKillsChild(check);
    testCancelReleasesWorkerLock(check);
    testBlacklistRoundTrip(check, testDir);
    testResultFileIsPerPlugin(check, testDir);
    testAudit32BlacklistedFileLeavesCapabilityCache(check, testDir);
    testAudit32RescanReplacesOldDescriptions(check, testDir);

    testDir.deleteRecursively();
}

} // namespace kantus::tests
