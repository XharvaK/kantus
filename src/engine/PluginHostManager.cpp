#include "engine/PluginHostManager.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/MasterLimiterProcessor.h"
#include "dsp/MidiFxPlugins.h"
#include "dsp/KitPadFilterPlugin.h"
#include "dsp/KitPadSourcePlugin.h"
#include "engine/KomitesPlugins.h"
#include "dsp/QuickSamplerPlugin.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioFilterPlugin.h"
#include "dsp/StudioMeterPlugin.h"
#include "dsp/StudioModulationPlugin.h"
#include "dsp/StudioOscillatorPlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/TapeDelayPlugin.h"
#include "dsp/TrimProcessor.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/BuiltInPluginPresets.h"
#include "engine/AppPaths.h"
#include "engine/CapabilityExporter.h"
#include "engine/PluginScanWorker.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"
#include "engine/UserSettingsStore.h"

#include <algorithm>
#include <array>
#include <utility>

// The engine umbrella header only forward-declares this type; the synchronous parameter refresh
// below needs the concrete class to call its public valueChangedByPlugin().
#include <tracktion_engine/plugins/external/tracktion_ExternalAutomatableParameter.h>

namespace kantus {

namespace {

juce::File getAppDataKantusDir()
{
    return AppPaths::roamingDir();
}

/** Stable settings key for a plugin path. Windows file paths compare case-insensitively. */
juce::String settingsKeyForFile(const juce::File& file)
{
    return file.getFullPathName().toLowerCase();
}

juce::CriticalSection builtInRegistrationLock;
std::map<const te::Engine*, int> builtInRegistrationCounts;

bool hasDescriptionsFor(const juce::KnownPluginList& list, const juce::File& file)
{
    for (const auto& description : list.getTypes()) {
        if (description.fileOrIdentifier.isNotEmpty() && juce::File(description.fileOrIdentifier) == file)
            return true;
    }

    return false;
}

bool isMessageThreadOrNoMessageManager()
{
    return juce::MessageManager::getInstanceWithoutCreating() == nullptr
           || juce::MessageManager::existsAndIsCurrentThread();
}

// One capability per description. A type that stage 2 reported keeps its result; any other
// type keeps its description with harvestError set, so the descriptions always survive.
CapabilityCacheEntry buildCapabilityEntry(const FileFingerprint& fingerprint,
                                          const juce::Array<juce::PluginDescription>& descriptions,
                                          const PluginScanWorker::HarvestResult& harvest)
{
    CapabilityCacheEntry entry;
    entry.fingerprint = fingerprint;
    const auto fingerprintKey = fingerprint.key();

    for (const auto& description : descriptions) {
        const auto uid = CapabilityExporter::uidFor(description);
        const PluginCapability* match = nullptr;

        for (const auto& capability : harvest.capabilities) {
            if (capability.uid == uid && capability.name == description.name) {
                match = &capability;
                break;
            }
        }

        if (match != nullptr) {
            auto capability = *match;
            capability.fingerprint = fingerprintKey;
            entry.capabilities.push_back(std::move(capability));
        } else {
            entry.capabilities.push_back(CapabilityExporter::describeOnly(
                description, fingerprintKey,
                harvest.ok ? juce::String("Harvest reported no result for this type") : harvest.error));
        }
    }

    return entry;
}

} // namespace

//==============================================================================
/** The small decisions of the scanner loop, kept as free functions so ScannerSelfTests can cover
    the blacklist ordering and the rescan replacement without a real VST3 scan. */
namespace scan_detail {

/** Records a plugin file the scanner is about to examine. A blacklisted file is refused and is
    never added to presentPaths, so the cache prune below drops its stale capability entry.
    Returns true when the file may be scanned. */
bool admitScannedFile(const juce::File& file,
                      const PluginScanWorker::Blacklist& blacklist,
                      juce::StringArray& presentPaths)
{
    if (blacklist.contains(file))
        return false;

    presentPaths.add(file.getFullPathName());
    return true;
}

/** Removes the descriptions an earlier scan produced for this file, so a rescan replaces them
    instead of leaving stale duplicates beside the new ones. */
void removeDescriptionsForFile(juce::KnownPluginList& list, const juce::File& file)
{
    for (const auto& description : list.getTypes()) {
        if (description.fileOrIdentifier.isNotEmpty()
            && juce::File(description.fileOrIdentifier) == file) {
            list.removeType(description);
        }
    }
}

/** Drops cache entries for files the scanner no longer sees, including blacklisted files. */
void pruneCapabilityCache(CapabilityCache& cache, const juce::StringArray& presentPaths)
{
    for (auto it = cache.begin(); it != cache.end();) {
        if (presentPaths.contains(it->first))
            ++it;
        else
            it = cache.erase(it);
    }
}

} // namespace scan_detail

//==============================================================================
class PluginHostManager::ScannerThread final : public juce::Thread {
public:
    ScannerThread(PluginHostManager& ownerManager,
                  juce::Array<juce::PluginDescription> initialKnown,
                  std::function<void(int, bool)> callback)
        : juce::Thread("Kantus VST3 Scanner"),
          owner(ownerManager),
          seedDescriptions(std::move(initialKnown)),
          progressCallback(std::move(callback)),
          alive(ownerManager.aliveToken)
    {
    }

    void run() override
    {
        juce::KnownPluginList workingList;
        for (const auto& desc : seedDescriptions)
            workingList.addType(desc);

        // Out-of-process scan: one short-lived Kantus child per plugin file. A
        // crash or a hang can never take this process down, and the blacklist
        // survives in kantus-settings.xml.
        auto blacklist = owner.loadBlacklistFromDisk();
        for (const auto& existing : workingList.getTypes()) {
            if (existing.fileOrIdentifier.isNotEmpty()
                && blacklist.contains(juce::File(existing.fileOrIdentifier))) {
                workingList.removeType(existing);
            }
        }

       #if JUCE_PLUGINHOST_VST3
        juce::VST3PluginFormat vst3Format;

        // Drop cached entries whose backing plugin files were uninstalled.
        for (const auto& existing : workingList.getTypes()) {
            if (threadShouldExit())
                break;
            if (existing.pluginFormatName == vst3Format.getName()
                && !vst3Format.doesPluginStillExist(existing)) {
                workingList.removeType(existing);
            }
        }

        const auto searchPaths = PluginHostManager::getVst3SearchPaths();
        const auto executable = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
        PluginScanWorker worker(executable, 15000);
        const auto files = vst3Format.searchPathsForPlugins(searchPaths, true, false);

        // Stage 2 cache, keyed by file. The before set drives the capabilities.updated diff.
        const auto capabilityCacheFile = owner.activeCapabilityCacheFile();
        auto capabilityCache = CapabilityExporter::loadCache(capabilityCacheFile);
        const auto capabilitiesBefore = CapabilityExporter::byKey(CapabilityExporter::flatten(capabilityCache));
        juce::StringArray presentPaths;

        int lastReportedCount = -1;
        bool blacklistChanged = false;
        for (const auto& path : files) {
            if (threadShouldExit())
                break;

            const juce::File file(path);

            // The blacklist is checked before the file counts as present, so its stale cache entry
            // is pruned instead of being kept alive by presentPaths.
            if (! scan_detail::admitScannedFile(file, blacklist, presentPaths))
                continue;

            // An unchanged bundle whose descriptions are already in the working list skips both stages.
            const auto fingerprint = PluginScanWorker::fingerprintFor(file);
            const auto cached = capabilityCache.find(file.getFullPathName());
            if (cached != capabilityCache.end() && cached->second.fingerprint == fingerprint
                && hasDescriptionsFor(workingList, file))
                continue;

            const auto result = worker.scanFile(file);
            if (result.ok) {
                // Replace the descriptions of an earlier scan of this file.
                scan_detail::removeDescriptionsForFile(workingList, file);

                for (const auto& description : result.descriptions)
                    workingList.addType(description);

                if (result.descriptions.isEmpty()) {
                    capabilityCache.erase(file.getFullPathName());
                } else {
                    // Stage 2 failures keep the descriptions and never blacklist the file.
                    const auto harvest = worker.harvestFile(file);
                    capabilityCache[file.getFullPathName()] =
                        buildCapabilityEntry(fingerprint, result.descriptions, harvest);
                }
            } else if (result.crashed || result.timedOut) {
                const auto reason = result.timedOut
                                        ? juce::String("Timed out while scanning")
                                        : juce::String("Crashed while scanning");
                owner.recordBlacklistReason(file, reason);
                blacklist.add(file);
                blacklistChanged = true;
                capabilityCache.erase(file.getFullPathName());
            }

            const int count = workingList.getNumTypes();
            if (count != lastReportedCount) {
                lastReportedCount = count;
                publishWorkingList(workingList, false);
            }
        }

        if (blacklistChanged) {
            owner.saveBlacklistToDisk(blacklist);
            const juce::ScopedLock sl(owner.listLock);
            owner.activeBlacklist = blacklist;
        }

        if (!threadShouldExit()) {
            // Plugins whose files are gone leave the capability cache with them.
            scan_detail::pruneCapabilityCache(capabilityCache, presentPaths);

            CapabilityExporter::saveCache(capabilityCacheFile, capabilityCache);
            owner.invalidateCapabilityCache();

            const auto capabilities = CapabilityExporter::flatten(capabilityCache);
            const auto diff = CapabilityExporter::computeCapabilityDiff(capabilitiesBefore,
                                                                        CapabilityExporter::byKey(capabilities));
            // File work only, so it is safe on this thread. Plugin docs are rewritten when plugins change
            // or when they were written by an older exporter; the index and content list every time,
            // since they are cheap and must never be left stale.
            const auto root = owner.activeCapabilityRoot();
            const auto formatFile = root.getChildFile(".kantus-capabilities-format");
            const bool formatChanged = formatFile.loadFileAsString().trim()
                                       != juce::String(CapabilityExporter::documentFormatVersion);

            if (!diff.isEmpty() || formatChanged) {
                CapabilityExporter::exportVst3(root, capabilities, diff.removed);
                if (root.isDirectory())
                    formatFile.replaceWithText(juce::String(CapabilityExporter::documentFormatVersion));
            }

            CapabilityExporter::exportContent(root);
            CapabilityExporter::rebuildIndex(root, capabilities);

            // The event tells Claude what changed.
            CapabilityExporter::publishDiff(diff);
        }
       #endif

        if (!threadShouldExit()) {
            workingList.sort(juce::KnownPluginList::sortAlphabetically, true);
            owner.saveCacheToDisk(workingList);
            publishWorkingList(workingList, true);
        } else {
            owner.scanning.store(false, std::memory_order_release);
        }
    }

private:
    void publishWorkingList(const juce::KnownPluginList& workingList, bool finished)
    {
        const auto snapshot = workingList.getTypes();
        const int count = snapshot.size();

        {
            const juce::ScopedLock sl(owner.listLock);
            owner.cachedPluginList.clear();
            for (const auto& desc : snapshot)
                owner.cachedPluginList.addType(desc);
        }

        if (finished)
            owner.scanning.store(false, std::memory_order_release);

        auto cb = progressCallback;
        auto token = alive;
        PluginHostManager* managerPtr = &owner;

        if (juce::MessageManager::getInstanceWithoutCreating() != nullptr) {
            juce::MessageManager::callAsync([token = std::move(token),
                                             managerPtr,
                                             snapshot,
                                             count,
                                             finished,
                                             cb = std::move(cb)]() {
                if (!token->load(std::memory_order_acquire))
                    return;

                if (finished) {
                    managerPtr->syncDescriptionsToEngine(snapshot);
                    managerPtr->writeBuiltInCapabilityDocsOnce();
                }

                if (cb != nullptr)
                    cb(count, finished);
            });
        } else {
            if (finished)
                managerPtr->syncDescriptionsToEngine(snapshot);

            if (cb != nullptr)
                cb(count, finished);
        }
    }

    PluginHostManager& owner;
    juce::Array<juce::PluginDescription> seedDescriptions;
    std::function<void(int, bool)> progressCallback;
    std::shared_ptr<std::atomic<bool>> alive;
};

//==============================================================================
/** One out-of-process rescan on a worker thread. The scan and the stage 2 harvest never
    touch the engine; the finished result is posted back to the message thread, which owns
    the plugin list, the engine sync and the capability cache. */
class PluginHostManager::RescanThread final : public juce::Thread {
public:
    RescanThread(PluginHostManager& ownerManager, juce::File fileToScan,
                 std::function<void(int, juce::String)> finishedCallback)
        : juce::Thread("Kantus VST3 Rescan"),
          owner(ownerManager),
          file(std::move(fileToScan)),
          callback(std::move(finishedCallback)),
          alive(ownerManager.aliveToken)
    {
    }

    void run() override
    {
        bool handedOffToMessageThread = false;
        const auto resetFlagOnAbort = [&] {
            if (! handedOffToMessageThread && alive->load(std::memory_order_acquire))
                owner.asyncRescanRunning.store(false, std::memory_order_release);
        };

        const auto executable = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
        PluginScanWorker worker(executable, 15000);
        auto result = worker.scanFile(file);

        std::optional<PluginScanWorker::HarvestResult> harvest;

        if (result.ok && ! result.descriptions.isEmpty() && ! threadShouldExit())
            harvest = worker.harvestFile(file);

        if (threadShouldExit()) {
            resetFlagOnAbort();
            return;
        }

        auto token = alive;
        PluginHostManager* managerPtr = &owner;
        auto cb = std::move(callback);
        auto finish = [token = std::move(token),
                       managerPtr,
                       file = file,
                       result = std::move(result),
                       harvest = std::move(harvest),
                       cb = std::move(cb)]() mutable {
            if (! token->load(std::memory_order_acquire))
                return;

            const auto outcome = managerPtr->finishAsyncManagedPluginRescan(file, result, harvest);

            if (cb != nullptr)
                cb(outcome.typesFound, outcome.message);
        };

        if (juce::MessageManager::getInstanceWithoutCreating() != nullptr) {
            handedOffToMessageThread = true;
            juce::MessageManager::callAsync(std::move(finish));
        } else {
            resetFlagOnAbort();
        }
    }

private:
    PluginHostManager& owner;
    juce::File file;
    std::function<void(int, juce::String)> callback;
    std::shared_ptr<std::atomic<bool>> alive;
};

//==============================================================================
PluginHostManager::PluginHostManager(te::Engine& eng)
    : PluginHostManager(eng, {}, {})
{
}

PluginHostManager::PluginHostManager(te::Engine& eng,
                                     juce::File cacheFileOverride,
                                     juce::File settingsFileOverride)
    : engine(eng),
      cacheFileOverridePath(std::move(cacheFileOverride)),
      settingsFileOverridePath(std::move(settingsFileOverride))
{
    registerBuiltInPluginTypes(engine);
    {
        auto initialBlacklist = loadBlacklistFromDisk();
        const juce::ScopedLock sl(listLock);
        activeBlacklist = std::move(initialBlacklist);
    }
    loadBlacklistReasonsFromDisk();
    loadHiddenFilesFromDisk();
    loadCacheFromDisk();
}

PluginHostManager::~PluginHostManager()
{
    aliveToken->store(false, std::memory_order_release);
    stopDeferredCapabilityWork();
    cancelScan();
    cancelAsyncRescan();
}

void PluginHostManager::registerBuiltInPluginTypes(te::Engine& eng)
{
    {
        const juce::ScopedLock sl(builtInRegistrationLock);
        ++builtInRegistrationCounts[&eng];
    }

    auto& pm = eng.getPluginManager();
    pm.createBuiltInType<ChannelEqPlugin>();
    pm.createBuiltInType<ChannelDynamicsPlugin>();
    pm.createBuiltInType<MasterLimiterPlugin>();
    pm.createBuiltInType<UtilityTunerPlugin>();
    pm.createBuiltInType<QuickSamplerPlugin>();
    pm.createBuiltInType<KitPadFilterPlugin>();
    pm.createBuiltInType<KitPadSourcePlugin>();
    pm.createBuiltInType<TrimPlugin>();
    pm.createBuiltInType<komites::KomitesTapPlugin>();
    pm.createBuiltInType<komites::KomitesPlayerPlugin>();

    // Studio DSP suite: reverb, tape delay, modulation, filter, drive, meter,
    // safe oscillator and MIDI effects. Presets live in BuiltInPluginPresets.
    pm.createBuiltInType<StudioReverbPlugin>();
    pm.createBuiltInType<TapeDelayPlugin>();
    pm.createBuiltInType<StudioModulationPlugin>();
    pm.createBuiltInType<StudioFilterPlugin>();
    pm.createBuiltInType<StudioDrivePlugin>();
    pm.createBuiltInType<StudioMeterPlugin>();
    pm.createBuiltInType<StudioOscillatorPlugin>();
    pm.createBuiltInType<KantusArpeggiatorPlugin>();
    pm.createBuiltInType<KantusChordTriggerPlugin>();
    pm.createBuiltInType<KantusMidiTransposerPlugin>();
    pm.createBuiltInType<KantusNoteRepeaterPlugin>();
    pm.createBuiltInType<KantusRandomizerPlugin>();
    pm.createBuiltInType<KantusVelocityProcessorPlugin>();
    pm.createBuiltInType<KantusModifierPlugin>();
    pm.createBuiltInType<KantusModulatorPlugin>();

   #if TRACKTION_AIR_WINDOWS
    // Airwindows DeBess is compiled into Tracktion Engine for our native De-Esser.
    pm.initialiseAirWindows();
   #endif

    // F-06 (R19 W1.1): the pinned engine declares Impulse Response but does not register
    // its type, so the Tracktion group could not create it. Register it with the other
    // host-owned built-ins.
    pm.createBuiltInType<te::ImpulseResponsePlugin>();
}

int PluginHostManager::getBuiltInRegistrationCountForTest(const te::Engine& eng)
{
    const juce::ScopedLock sl(builtInRegistrationLock);
    const auto found = builtInRegistrationCounts.find(&eng);
    return found != builtInRegistrationCounts.end() ? found->second : 0;
}

juce::File PluginHostManager::getCacheFile()
{
    return getAppDataKantusDir().getChildFile("vst3-cache.xml");
}

juce::File PluginHostManager::getUserVst3Directory()
{
    return AppPaths::localDir().getChildFile("Plugins").getChildFile("VST3");
}

juce::FileSearchPath PluginHostManager::getVst3SearchPaths()
{
    const auto userDir = getUserVst3Directory();
    userDir.createDirectory();

    juce::FileSearchPath paths;
   #if JUCE_PLUGINHOST_VST3
    juce::VST3PluginFormat vst3Format;
    paths = vst3Format.getDefaultLocationsToSearch();
   #endif
    paths.addIfNotAlreadyThere(userDir);
    if (AppPaths::isSandboxed()) {
        const auto realUserDir = AppPaths::realLocalDir().getChildFile("Plugins").getChildFile("VST3");
        if (realUserDir.isDirectory())
            paths.addIfNotAlreadyThere(realUserDir);
    }
    return paths;
}

void PluginHostManager::startAsyncScan(std::function<void(int, bool)> onProgressOrComplete)
{
    bool expected = false;
    if (!scanning.compare_exchange_strong(expected, true, std::memory_order_acq_rel))
        return;

    if (scannerThread != nullptr) {
        scannerThread->stopThread(3000);
        scannerThread.reset();
    }

    juce::Array<juce::PluginDescription> seed;
    {
        const juce::ScopedLock sl(listLock);
        seed = cachedPluginList.getTypes();
    }

    scannerThread = std::make_unique<ScannerThread>(*this, std::move(seed), std::move(onProgressOrComplete));
    if (!scannerThread->startThread(juce::Thread::Priority::low)) {
        scanning.store(false, std::memory_order_release);
        scannerThread.reset();
    }
}

void PluginHostManager::cancelScan()
{
    if (scannerThread != nullptr) {
        scannerThread->signalThreadShouldExit();
        scannerThread->stopThread(3000);
        scannerThread.reset();
    }
    scanning.store(false, std::memory_order_release);
}

juce::Array<juce::PluginDescription> PluginHostManager::getAvailableEffects() const
{
    juce::Array<juce::PluginDescription> effects;
    {
        const juce::ScopedLock sl(listLock);
        for (const auto& desc : cachedPluginList.getTypes()) {
            if (!desc.isInstrument && !isDescriptionBlacklistedLocked(desc)
                && !isDescriptionHiddenLocked(desc))
                effects.add(desc);
        }
    }

    std::sort(effects.begin(), effects.end(), [](const juce::PluginDescription& a, const juce::PluginDescription& b) {
        return a.name.compareIgnoreCase(b.name) < 0;
    });
    return effects;
}

juce::Array<juce::PluginDescription> PluginHostManager::getAvailableInstruments() const
{
    juce::Array<juce::PluginDescription> instruments;
    {
        const juce::ScopedLock sl(listLock);
        for (const auto& desc : cachedPluginList.getTypes()) {
            if (desc.isInstrument && !isDescriptionBlacklistedLocked(desc)
                && !isDescriptionHiddenLocked(desc))
                instruments.add(desc);
        }
    }

    std::sort(instruments.begin(), instruments.end(), [](const juce::PluginDescription& a, const juce::PluginDescription& b) {
        return a.name.compareIgnoreCase(b.name) < 0;
    });
    return instruments;
}

std::vector<PluginHostManager::ManagedPlugin> PluginHostManager::getManagedPlugins(bool includeHidden) const
{
    std::vector<ManagedPlugin> entries;
    juce::Array<juce::PluginDescription> descriptions;
    PluginScanWorker::Blacklist blacklist;
    juce::StringArray hidden;
    std::map<juce::String, juce::String> reasons;

    {
        const juce::ScopedLock sl(listLock);
        descriptions = cachedPluginList.getTypes();
        blacklist = activeBlacklist;
        hidden = hiddenPluginFiles;
        reasons = blacklistReasons;
    }

    // Latency comes from the stage 2 capability cache. No cached value means not measured,
    // never zero.
    std::map<juce::String, int> latencyByUid;
    std::map<juce::String, int> latencyByPath;
    {
        const auto cache = getCachedCapabilities();

        for (const auto& cached : cache) {
            int firstLatency = kLatencyNotMeasured;

            for (const auto& capability : cached.second.capabilities) {
                latencyByUid[capability.uid] = capability.latencySamples;

                if (firstLatency == kLatencyNotMeasured)
                    firstLatency = capability.latencySamples;
            }

            latencyByPath[cached.first.toLowerCase()] = firstLatency;
        }
    }

    auto reasonFor = [&reasons](const juce::String& path) {
        const auto key = juce::File(path).getFullPathName().toLowerCase();
        const auto found = reasons.find(key);
        return found != reasons.end() ? found->second
                                      : juce::String("Blacklisted after a scan failure");
    };

    for (const auto& description : descriptions) {
        ManagedPlugin entry;
        entry.id = description.createIdentifierString();
        entry.name = description.name;
        entry.vendor = description.manufacturerName;
        entry.category = description.category;
        entry.fileOrIdentifier = description.fileOrIdentifier;
        entry.format = description.pluginFormatName;
        entry.isInstrument = description.isInstrument;
        entry.enabled = ! blacklist.contains(juce::File(description.fileOrIdentifier));
        entry.hidden = hidden.contains(settingsKeyForFile(juce::File(description.fileOrIdentifier)));

        if (! entry.enabled)
            entry.disabledReason = reasonFor(description.fileOrIdentifier);

        const auto uid = CapabilityExporter::uidFor(description);
        const auto byUid = latencyByUid.find(uid);

        if (byUid != latencyByUid.end()) {
            entry.latencySamples = byUid->second;
        } else {
            const auto byPath = latencyByPath.find(description.fileOrIdentifier.toLowerCase());

            if (byPath != latencyByPath.end())
                entry.latencySamples = byPath->second;
        }

        if (includeHidden || ! entry.hidden)
            entries.push_back(std::move(entry));
    }

    for (const auto& path : blacklist.files) {
        const juce::File file(path);
        const auto fullPath = file.getFullPathName();
        bool hasDescription = false;

        for (const auto& description : descriptions) {
            if (juce::File(description.fileOrIdentifier) == file) {
                hasDescription = true;
                break;
            }
        }

        if (hasDescription)
            continue;

        ManagedPlugin entry;
        entry.id = "file:" + fullPath;
        entry.name = file.getFileNameWithoutExtension();
        entry.fileOrIdentifier = fullPath;
        entry.format = "VST3";
        entry.enabled = false;
        entry.hidden = hidden.contains(settingsKeyForFile(file));
        entry.disabledReason = reasonFor(fullPath);

        const auto byPath = latencyByPath.find(fullPath.toLowerCase());

        if (byPath != latencyByPath.end())
            entry.latencySamples = byPath->second;

        if (includeHidden || ! entry.hidden)
            entries.push_back(std::move(entry));
    }

    std::sort(entries.begin(), entries.end(), [](const ManagedPlugin& a, const ManagedPlugin& b) {
        if (a.enabled != b.enabled)
            return a.enabled;
        return a.name.compareIgnoreCase(b.name) < 0;
    });

    return entries;
}

bool PluginHostManager::setManagedPluginEnabled(const juce::String& filePath, juce::String* error)
{
    if (filePath.isEmpty()) {
        if (error != nullptr)
            *error = "No plugin file was named.";
        return false;
    }

    const juce::File file(filePath);
    const auto key = settingsKeyForFile(file);
    PluginScanWorker::Blacklist copy;

    {
        const juce::ScopedLock sl(listLock);
        activeBlacklist.remove(file);
        blacklistReasons.erase(key);
        hiddenPluginFiles.removeString(key);
        copy = activeBlacklist;
    }

    saveBlacklistToDisk(copy);
    saveHiddenFilesToDisk();
    return true;
}

bool PluginHostManager::setManagedPluginHidden(const juce::String& filePath, bool hidden)
{
    if (filePath.isEmpty())
        return false;

    const auto key = settingsKeyForFile(juce::File(filePath));

    {
        const juce::ScopedLock sl(listLock);

        if (hidden) {
            if (! hiddenPluginFiles.contains(key))
                hiddenPluginFiles.add(key);
        } else {
            hiddenPluginFiles.removeString(key);
        }
    }

    saveHiddenFilesToDisk();
    return true;
}

int PluginHostManager::rescanManagedPlugin(const juce::String& filePath, juce::String* error)
{
    const juce::File file(filePath);

    if (! file.exists()) {
        if (error != nullptr)
            *error = "No plugin file at that path.";
        return -1;
    }

    const auto executable = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
    PluginScanWorker worker(executable, 15000);
    const auto result = worker.scanFile(file);

    if (! result.ok)
        return applyManagedPluginScanResult(file, result, nullptr, error);

    PluginScanWorker::HarvestResult harvest;

    if (! result.descriptions.isEmpty())
        harvest = worker.harvestFile(file);

    return applyManagedPluginScanResult(file, result,
                                        result.descriptions.isEmpty() ? nullptr : &harvest,
                                        error);
}

int PluginHostManager::applyManagedPluginScanResult(const juce::File& file,
                                                    const PluginScanWorker::Result& result,
                                                    const PluginScanWorker::HarvestResult* harvest,
                                                    juce::String* error)
{
    if (! result.ok) {
        juce::String reason;

        if (result.timedOut)
            reason = "Timed out while scanning";
        else if (result.crashed)
            reason = "Crashed while scanning";
        else if (result.error.isNotEmpty())
            reason = result.error;
        else
            reason = "The scanner could not read the plugin.";

        blacklistPluginFile(file, reason);

        if (error != nullptr)
            *error = reason;

        return -1;
    }

    juce::Array<juce::PluginDescription> descriptions;
    juce::KnownPluginList listCopy;
    PluginScanWorker::Blacklist blacklistCopy;

    {
        const juce::ScopedLock sl(listLock);
        scan_detail::removeDescriptionsForFile(cachedPluginList, file);

        for (const auto& description : result.descriptions)
            cachedPluginList.addType(description);

        activeBlacklist.remove(file);
        blacklistReasons.erase(settingsKeyForFile(file));
        descriptions = cachedPluginList.getTypes();
        blacklistCopy = activeBlacklist;

        if (auto xml = cachedPluginList.createXml())
            listCopy.recreateFromXml(*xml);
    }

    saveCacheToDisk(listCopy);
    saveBlacklistToDisk(blacklistCopy);

    auto& engineList = engine.getPluginManager().knownPluginList;
    const auto oldTypes = engineList.getTypes();

    for (const auto& description : oldTypes)
        if (juce::File(description.fileOrIdentifier) == file)
            engineList.removeType(description);

    syncDescriptionsToEngine(descriptions);

    // Stage 2 lives beside stage 1 in the cache, so the plugin manager sees the new latency
    // without waiting for a full scan.
    if (harvest != nullptr && ! result.descriptions.isEmpty()) {
        auto cache = CapabilityExporter::loadCache(activeCapabilityCacheFile());
        cache[file.getFullPathName()] = buildCapabilityEntry(
            PluginScanWorker::fingerprintFor(file), result.descriptions, *harvest);
        CapabilityExporter::saveCache(activeCapabilityCacheFile(), cache);
        invalidateCapabilityCache();
    }

    return result.descriptions.size();
}

bool PluginHostManager::startAsyncManagedPluginRescan(
    const juce::File& file,
    std::function<void(int, juce::String)> onFinished)
{
    if (! file.exists())
        return false;

    bool expected = false;

    if (! asyncRescanRunning.compare_exchange_strong(expected, true, std::memory_order_acq_rel))
        return false;

    if (rescanThread != nullptr) {
        if (rescanThread->stopThread(3000))
            rescanThread.reset();
        else
            (void) rescanThread.release(); // An orphan cannot touch this manager after aliveToken clears.
    }

    rescanThread = std::make_unique<RescanThread>(*this, file, std::move(onFinished));

    if (! rescanThread->startThread(juce::Thread::Priority::normal)) {
        rescanThread.reset();
        asyncRescanRunning.store(false, std::memory_order_release);
        return false;
    }

    return true;
}

PluginHostManager::ManagedRescanOutcome PluginHostManager::finishAsyncManagedPluginRescan(
    const juce::File& file,
    const PluginScanWorker::Result& result,
    const std::optional<PluginScanWorker::HarvestResult>& harvest)
{
    juce::String error;
    const int typesFound = applyManagedPluginScanResult(file, result,
                                                        harvest ? &*harvest : nullptr,
                                                        &error);

    ManagedRescanOutcome outcome;
    outcome.typesFound = typesFound;
    outcome.message = typesFound >= 0
                          ? "Scanned " + juce::String(typesFound) + " type"
                                + (typesFound == 1 ? "" : "s")
                          : (error.isNotEmpty()
                                 ? error
                                 : juce::String("The plugin could not be rescanned."));

    {
        const juce::ScopedLock sl(rescanResultLock);
        lastRescanResult = outcome.message;
    }

    completedRescans.fetch_add(1, std::memory_order_relaxed);
    asyncRescanRunning.store(false, std::memory_order_release);
    return outcome;
}

void PluginHostManager::cancelAsyncRescan()
{
    asyncRescanRunning.store(false, std::memory_order_release);

    if (rescanThread == nullptr)
        return;

    if (rescanThread->stopThread(3000))
        rescanThread.reset();
    else
        (void) rescanThread.release();
}

namespace {
int resolvePluginListInsertIndex(te::PluginList& pluginList, int requestedIndex, bool isInstrument)
{
    const int count = pluginList.size();
    if (requestedIndex >= 0)
        return std::clamp(requestedIndex, 0, count);

    if (isInstrument) {
        if (count > 0 && dynamic_cast<KitPadFilterPlugin*>(pluginList[0]) != nullptr)
            return 1;
        return 0;
    }

    for (int i = 0; i < count; ++i) {
        if (auto* p = pluginList[i]) {
            if (dynamic_cast<te::VolumeAndPanPlugin*>(p) != nullptr
                || dynamic_cast<te::LevelMeterPlugin*>(p) != nullptr) {
                return i;
            }
        }
    }

    return count;
}
} // namespace

te::Plugin::Ptr PluginHostManager::insertVst3OnTrack(te::AudioTrack& track,
                                                     const juce::PluginDescription& description,
                                                     int insertIndex)
{
    if (description.fileOrIdentifier.isNotEmpty()
        && isFileBlacklisted(juce::File(description.fileOrIdentifier)))
        return {};

    const auto state = te::ExternalPlugin::create(engine, description);
    if (!state.isValid())
        return {};

    // Making a plugin writes its values into the song, so its undo step starts here.
    undo::beginTransaction(track.edit, "Insert Plugin");
    auto plugin = track.edit.getPluginCache().createNewPlugin(state);
    if (plugin == nullptr)
        return {};

    plugin->initialiseFully();

    const int resolvedIndex = resolvePluginListInsertIndex(track.pluginList, insertIndex, description.isInstrument);
    // PluginList::insertPlugin(ValueTree) records into &track.edit.getUndoManager() via getUndoManager().
    undo::nameTransaction(track.edit, "Insert " + plugin->getName());
    auto inserted = track.pluginList.insertPlugin(plugin->state, resolvedIndex);
    if (inserted == nullptr || !track.pluginList.contains(inserted.get()))
        return {};

    return inserted;
}

te::Plugin::Ptr PluginHostManager::insertVst3OnTrack(te::FolderTrack& track,
                                                     const juce::PluginDescription& description,
                                                     int insertIndex)
{
    if (! track.isSubmixFolder())
        return {};

    if (description.fileOrIdentifier.isNotEmpty()
        && isFileBlacklisted(juce::File(description.fileOrIdentifier)))
        return {};

    const auto state = te::ExternalPlugin::create(engine, description);
    if (!state.isValid())
        return {};

    // Making a plugin writes its values into the song, so its undo step starts here.
    undo::beginTransaction(track.edit, "Insert Plugin");
    auto plugin = track.edit.getPluginCache().createNewPlugin(state);
    if (plugin == nullptr)
        return {};

    plugin->initialiseFully();

    const int resolvedIndex = resolvePluginListInsertIndex(track.pluginList, insertIndex, description.isInstrument);
    undo::nameTransaction(track.edit, "Insert " + plugin->getName());
    auto inserted = track.pluginList.insertPlugin(plugin->state, resolvedIndex);
    if (inserted == nullptr || !track.pluginList.contains(inserted.get()))
        return {};

    return inserted;
}

te::Plugin::Ptr PluginHostManager::insertBuiltInOnTrack(te::AudioTrack& track,
                                                        const juce::String& xmlTypeName,
                                                        int insertIndex)
{
    if (xmlTypeName.isEmpty())
        return {};

    const auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
    // Making a plugin writes its values into the song, so its undo step starts here.
    undo::beginTransaction(track.edit, "Insert Plugin");
    auto plugin = track.edit.getPluginCache().createNewPlugin(state);
    if (plugin == nullptr)
        return {};

    plugin->initialiseFully();

    const int resolvedIndex = resolvePluginListInsertIndex(track.pluginList, insertIndex, plugin->isSynth());
    undo::nameTransaction(track.edit, "Insert " + plugin->getName());
    auto inserted = track.pluginList.insertPlugin(plugin->state, resolvedIndex);
    if (inserted == nullptr || !track.pluginList.contains(inserted.get()))
        return {};

    return inserted;
}

te::Plugin::Ptr PluginHostManager::insertBuiltInOnTrack(te::FolderTrack& track,
                                                        const juce::String& xmlTypeName,
                                                        int insertIndex)
{
    if (! track.isSubmixFolder() || xmlTypeName.isEmpty())
        return {};

    const auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
    // Making a plugin writes its values into the song, so its undo step starts here.
    undo::beginTransaction(track.edit, "Insert Plugin");
    auto plugin = track.edit.getPluginCache().createNewPlugin(state);
    if (plugin == nullptr)
        return {};

    plugin->initialiseFully();

    const int resolvedIndex = resolvePluginListInsertIndex(track.pluginList, insertIndex, plugin->isSynth());
    undo::nameTransaction(track.edit, "Insert " + plugin->getName());
    auto inserted = track.pluginList.insertPlugin(plugin->state, resolvedIndex);
    if (inserted == nullptr || !track.pluginList.contains(inserted.get()))
        return {};

    return inserted;
}

bool PluginHostManager::insertEffectsOnTrack(te::AudioTrack& track,
                                             const std::vector<juce::String>& xmlTypeNames,
                                             const juce::String& transactionName,
                                             int insertIndex)
{
    if (xmlTypeNames.empty())
        return false;

    undo::beginTransaction(track.edit, transactionName);

    int nextIndex = insertIndex;
    bool allInserted = true;

    for (const auto& xmlTypeName : xmlTypeNames) {
        const auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
        auto plugin = track.edit.getPluginCache().createNewPlugin(state);
        if (plugin == nullptr) {
            allInserted = false;
            continue;
        }

        plugin->initialiseFully();
        const int resolvedIndex = resolvePluginListInsertIndex(track.pluginList, nextIndex, plugin->isSynth());
        auto inserted = track.pluginList.insertPlugin(plugin->state, resolvedIndex);
        if (inserted == nullptr || !track.pluginList.contains(inserted.get())) {
            allInserted = false;
            continue;
        }

        if (nextIndex >= 0)
            nextIndex = resolvedIndex + 1;
    }

    return allInserted;
}

bool PluginHostManager::insertEffectsOnTrack(te::FolderTrack& track,
                                             const std::vector<juce::String>& xmlTypeNames,
                                             const juce::String& transactionName,
                                             int insertIndex)
{
    if (! track.isSubmixFolder() || xmlTypeNames.empty())
        return false;

    undo::beginTransaction(track.edit, transactionName);

    int nextIndex = insertIndex;
    bool allInserted = true;

    for (const auto& xmlTypeName : xmlTypeNames) {
        const auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
        auto plugin = track.edit.getPluginCache().createNewPlugin(state);
        if (plugin == nullptr) {
            allInserted = false;
            continue;
        }

        plugin->initialiseFully();
        const int resolvedIndex = resolvePluginListInsertIndex(track.pluginList, nextIndex, plugin->isSynth());
        auto inserted = track.pluginList.insertPlugin(plugin->state, resolvedIndex);
        if (inserted == nullptr || !track.pluginList.contains(inserted.get())) {
            allInserted = false;
            continue;
        }

        if (nextIndex >= 0)
            nextIndex = resolvedIndex + 1;
    }

    return allInserted;
}

te::Plugin::Ptr PluginHostManager::insertBuiltInOnMaster(te::Edit& edit,
                                                         const juce::String& xmlTypeName,
                                                         int insertIndex,
                                                         bool beginTransaction)
{
    if (xmlTypeName.isEmpty())
        return {};

    const auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
    // Making a plugin writes its values into the song, so its undo step starts here.
    if (beginTransaction)
        undo::beginTransaction(edit, "Insert Plugin");
    auto plugin = edit.getPluginCache().createNewPlugin(state);
    if (plugin == nullptr)
        return {};

    plugin->initialiseFully();

    auto& masterList = edit.getMasterPluginList();
    const int resolvedIndex = resolveMasterInsertIndex(edit, insertIndex);
    if (beginTransaction)
        undo::nameTransaction(edit, "Insert " + plugin->getName());
    auto inserted = masterList.insertPlugin(plugin->state, resolvedIndex);
    if (inserted == nullptr || !masterList.contains(inserted.get()))
        return {};

    return inserted;
}

te::Plugin::Ptr PluginHostManager::insertVst3OnMaster(te::Edit& edit,
                                                      const juce::PluginDescription& description,
                                                      int insertIndex)
{
    if (description.isInstrument)
        return {};
    if (description.fileOrIdentifier.isNotEmpty()
        && isFileBlacklisted(juce::File(description.fileOrIdentifier)))
        return {};

    const auto state = te::ExternalPlugin::create(engine, description);
    if (!state.isValid())
        return {};

    // Making a plugin writes its values into the song, so its undo step starts here.
    undo::beginTransaction(edit, "Insert Plugin");
    auto plugin = edit.getPluginCache().createNewPlugin(state);
    if (plugin == nullptr)
        return {};

    plugin->initialiseFully();

    auto& masterList = edit.getMasterPluginList();
    const int resolvedIndex = resolveMasterInsertIndex(edit, insertIndex);
    undo::nameTransaction(edit, "Insert " + plugin->getName());
    auto inserted = masterList.insertPlugin(plugin->state, resolvedIndex);
    if (inserted == nullptr || !masterList.contains(inserted.get()))
        return {};

    return inserted;
}

const juce::Identifier& PluginHostManager::getRoleProperty()
{
    static const juce::Identifier property("kantusRole");
    return property;
}

juce::String PluginHostManager::getSafetyLimiterRole()
{
    return "safetyLimiter";
}

bool PluginHostManager::isSafetyLimiter(const te::Plugin& plugin)
{
    return plugin.state.getProperty(getRoleProperty()).toString() == getSafetyLimiterRole();
}

void PluginHostManager::tagSafetyLimiter(te::Plugin& plugin, juce::UndoManager* um)
{
    // Exactly one plugin owns the safety limiter role.
    for (auto* other : plugin.edit.getMasterPluginList().getPlugins()) {
        if (other != nullptr && other != &plugin && isSafetyLimiter(*other))
            other->state.removeProperty(getRoleProperty(), nullptr);
    }

    plugin.state.setProperty(getRoleProperty(), getSafetyLimiterRole(), um);
}

int PluginHostManager::tagLegacySafetyLimiter(te::Edit& edit)
{
    auto& masterList = edit.getMasterPluginList();
    for (auto* plugin : masterList.getPlugins())
        if (plugin != nullptr && isSafetyLimiter(*plugin))
            return 0;

    for (int i = masterList.size() - 1; i >= 0; --i) {
        if (auto* plugin = masterList[i]) {
            if (dynamic_cast<ChannelDynamicsPlugin*>(plugin) != nullptr) {
                tagSafetyLimiter(*plugin, nullptr);
                return 1;
            }
        }
    }

    return 0;
}

void PluginHostManager::setPluginEnabledWithoutUndo(te::Plugin& plugin, bool enabled)
{
    // Low Latency Mode is transport state, never document state. Writing the
    // property directly keeps it out of the edit UndoManager and out of the
    // dirty signature. Saves always suspend the bypass first.
    plugin.state.setProperty(te::IDs::enabled, enabled || !plugin.canBeDisabled(), nullptr);
}

juce::File PluginHostManager::resolveManagedPluginFile(const juce::String& id) const
{
    const auto trimmed = id.trim();

    if (trimmed.isEmpty())
        return {};

    if (trimmed.startsWithIgnoreCase("file:")) {
        const juce::File file(trimmed.substring(5).trim());
        return file.exists() ? file : juce::File();
    }

    const juce::File direct(trimmed);

    if (direct.exists())
        return direct;

    juce::Array<juce::PluginDescription> descriptions;
    {
        const juce::ScopedLock sl(listLock);
        descriptions = cachedPluginList.getTypes();
    }

    for (const auto& description : descriptions) {
        if (description.createIdentifierString() != trimmed)
            continue;

        const juce::File file(description.fileOrIdentifier);
        return file.exists() ? file : juce::File();
    }

    return {};
}

juce::String PluginHostManager::getLastRescanResultForTest() const
{
    const juce::ScopedLock sl(rescanResultLock);
    return lastRescanResult;
}

//==============================================================================
// Sidechain input routing (plan 22 Stream G)

namespace {

constexpr int kSidechainMaxAuxBusCount = 32;

// Matches ProjectController's private bus number and track kind identifiers. The strip uses
// the same document property names for the aux menus.
const juce::Identifier kSidechainBusNumberStateProp { "kantusBusNumber" };
const juce::Identifier kSidechainTrackKindStateProp { "kantusTrackKind" };

const juce::Identifier& sidechainSourceIdProperty()
{
    static const juce::Identifier property("kantusSidechainSourceId");
    return property;
}

const juce::Identifier& sidechainFaderProperty()
{
    static const juce::Identifier property("kantusSidechainFader");
    return property;
}

const juce::Identifier& sidechainKeyBusProperty()
{
    static const juce::Identifier property("kantusSidechainKeyBus");
    return property;
}

const juce::Identifier& sidechainKeySendProperty()
{
    static const juce::Identifier property("kantusSidechainKeySend");
    return property;
}

/** The lowest aux bus number no aux return and no bus track claims, or -1. */
int allocateKeyBusNumber(te::Edit& edit)
{
    std::array<bool, kSidechainMaxAuxBusCount> used {};

    for (auto* track : te::getAudioTracks(edit)) {
        if (track == nullptr)
            continue;

        for (auto* auxReturn : track->pluginList.getPluginsOfType<te::AuxReturnPlugin>()) {
            const int bus = auxReturn->busNumber.get();

            if (bus >= 0 && bus < kSidechainMaxAuxBusCount)
                used[static_cast<std::size_t>(bus)] = true;
        }

        if (track->state.hasProperty(kSidechainBusNumberStateProp)) {
            const int bus = static_cast<int>(track->state.getProperty(kSidechainBusNumberStateProp, -1));

            if (bus >= 0 && bus < kSidechainMaxAuxBusCount)
                used[static_cast<std::size_t>(bus)] = true;
        }
    }

    for (int i = 0; i < kSidechainMaxAuxBusCount; ++i)
        if (! used[static_cast<std::size_t>(i)])
            return i;

    return -1;
}

te::AudioTrack* findKeyBusTrack(te::Edit& edit, int busNumber)
{
    if (busNumber < 0)
        return nullptr;

    for (auto* track : te::getAudioTracks(edit))
        for (auto* auxReturn : track->pluginList.getPluginsOfType<te::AuxReturnPlugin>())
            if (auxReturn->busNumber.get() == busNumber)
                return track;

    return nullptr;
}

/** True when following the key sources of the tracks from `from` reaches `target`.
    Setting a key that would close such a loop must be rejected. */
bool keyChainReaches(te::Edit& edit, te::AudioTrack* from, te::EditItemID target, int depth = 0)
{
    if (from == nullptr || depth > 32)
        return false;

    if (from->itemID == target)
        return true;

    for (auto* plugin : from->pluginList) {
        if (plugin == nullptr)
            continue;

        const auto stored = plugin->state.getProperty(sidechainSourceIdProperty()).toString();

        if (stored.isEmpty())
            continue;

        auto* next = dynamic_cast<te::AudioTrack*>(
            findTrackForID(edit, te::EditItemID::fromString(stored)));

        if (next != nullptr && next != from && keyChainReaches(edit, next, target, depth + 1))
            return true;
    }

    return false;
}

/** True when another plugin still uses this track as its key source. */
bool anotherPluginUsesKeySource(const te::Plugin& plugin, te::EditItemID sourceId)
{
    if (sourceId.isInvalid())
        return false;

    for (auto* other : plugin.edit.getPluginCache().getPlugins())
        if (other != nullptr && other != &plugin && other->getSidechainSourceID() == sourceId)
            return true;

    return false;
}

void removeKeySends(te::AudioTrack& source, int busNumber)
{
    const auto sends = source.pluginList.getPluginsOfType<te::AuxSendPlugin>();

    for (auto* send : sends) {
        // Only a send this feature created is removed; a user send to the same bus stays.
        if (send == nullptr || send->getBusNumber() != busNumber
            || ! static_cast<bool>(send->state.getProperty(sidechainKeySendProperty())))
            continue;

        te::Plugin::Ptr ref(send);
        ref->removeFromParent();
    }
}

/** Removes the pre-fader send and key bus this plugin's assignment created. */
void releaseKeyAssignment(te::Edit& edit, te::Plugin& plugin)
{
    const int bus = static_cast<int>(plugin.state.getProperty(sidechainKeyBusProperty(), -1));

    if (bus < 0) {
        plugin.state.removeProperty(sidechainKeyBusProperty(), &edit.getUndoManager());
        return;
    }

    auto* keyBus = findKeyBusTrack(edit, bus);
    const bool sharedWithAnotherPlugin = keyBus != nullptr
                                         && anotherPluginUsesKeySource(plugin, keyBus->itemID);

    if (! sharedWithAnotherPlugin) {
        const auto sourceId = te::EditItemID::fromString(
            plugin.state.getProperty(sidechainSourceIdProperty()).toString());

        if (auto* source = findTrackForID(edit, sourceId))
            if (auto* sourceTrack = dynamic_cast<te::AudioTrack*>(source))
                removeKeySends(*sourceTrack, bus);

        if (keyBus != nullptr)
            edit.deleteTrack(keyBus);
    }

    plugin.state.removeProperty(sidechainKeyBusProperty(), &edit.getUndoManager());
}

/** Creates the aux bus return track a pre-fader key is fed into. */
te::AudioTrack* createKeyBusTrack(te::Edit& edit, int busNumber, const juce::String& sourceName)
{
    auto newTrack = edit.insertNewAudioTrack(te::TrackInsertPoint::getEndOfTracks(edit), nullptr, true);

    if (newTrack == nullptr)
        return nullptr;

    auto& um = edit.getUndoManager();
    const juce::String name = "Key " + sourceName.trim();
    newTrack->setName(name);
    newTrack->state.setProperty(kSidechainTrackKindStateProp, "sidechainKey", &um);
    newTrack->state.setProperty(kSidechainBusNumberStateProp, busNumber, &um);

    // A key bus carries a control signal, not audio for the mix. A muted sidechain source
    // still processes and still feeds its SendNode, so the key stays alive and silent.
    newTrack->setMute(true);

    const auto pluginState = te::createValueTree(te::IDs::PLUGIN, te::IDs::type,
                                                 te::AuxReturnPlugin::xmlTypeName);

    if (auto plugin = newTrack->pluginList.insertPlugin(pluginState, 0)) {
        plugin->initialiseFully();

        if (auto* auxReturn = dynamic_cast<te::AuxReturnPlugin*>(plugin.get()))
            auxReturn->busNumber = busNumber;
    }

    edit.setAuxBusName(busNumber, name);
    return newTrack.get();
}

/** Inserts a unity pre-fader send to the key bus, before the source track's fader. */
bool insertPreFaderSend(te::AudioTrack& source, int busNumber)
{
    auto sendPtr = source.edit.getPluginCache().createNewPlugin(te::AuxSendPlugin::xmlTypeName, {});
    auto* send = dynamic_cast<te::AuxSendPlugin*>(sendPtr.get());

    if (send == nullptr)
        return false;

    int insertIndex = source.pluginList.size();

    if (auto* volume = source.getVolumePlugin()) {
        const int volumeIndex = source.pluginList.indexOf(volume);

        if (volumeIndex >= 0)
            insertIndex = volumeIndex;
    }

    source.pluginList.insertPlugin(sendPtr, insertIndex, nullptr);
    send->busNumber = busNumber;
    send->state.setProperty(sidechainKeySendProperty(), true, &source.edit.getUndoManager());

    if (send->gain != nullptr)
        send->setGainDb(0.0f);

    return true;
}

} // namespace

bool PluginHostManager::canPluginUseSidechain(te::Plugin& plugin)
{
    // Any plugin that reports more than its main stereo input can take a key: Channel
    // Dynamics' declared Key L/R channels and a hosted VST3 second input bus both qualify.
    // The engine routes the source track into channels 2 and 3 for both cases.
    return plugin.canSidechain();
}

std::vector<PluginHostManager::SidechainSource> PluginHostManager::getSidechainSources(te::Edit& edit,
                                                                                       const te::Plugin& plugin)
{
    std::vector<SidechainSource> sources;
    auto* owner = plugin.getOwnerTrack();

    for (auto* track : te::getAudioTracks(edit)) {
        if (track == nullptr || track == owner)
            continue;

        if (isSidechainKeyBus(*track))
            continue;

        SidechainSource entry;
        entry.trackId = track->itemID.toString();
        entry.name = track->getName();
        entry.isAuxBus = ProjectController::isAuxBusTrack(*track);

        if (entry.isAuxBus) {
            const int bus = static_cast<int>(track->state.getProperty(kSidechainBusNumberStateProp, -1));

            if (bus >= 0)
                entry.name = "Bus " + juce::String(bus + 1) + ": " + entry.name;
        }

        sources.push_back(std::move(entry));
    }

    return sources;
}

te::AudioTrack* PluginHostManager::findSidechainSourceTrack(te::Edit& edit, const juce::String& idOrName)
{
    const auto wantedId = te::EditItemID::fromString(idOrName);

    for (auto* track : te::getAudioTracks(edit)) {
        if (track == nullptr)
            continue;

        if (wantedId.isValid() && track->itemID == wantedId)
            return track;

        if (track->getName() == idOrName)
            return track;
    }

    return nullptr;
}

bool PluginHostManager::canListenTo(te::Edit& edit, const te::AudioTrack& track, const te::AudioTrack& source)
{
    return &source != &track && ! keyChainReaches(edit, const_cast<te::AudioTrack*>(&source), track.itemID);
}

bool PluginHostManager::setPluginSidechainSource(te::Edit& edit, te::Plugin& plugin,
                                                 const juce::String& sourceIdOrName, bool preFader,
                                                 juce::String* error)
{
    if (! canPluginUseSidechain(plugin)) {
        if (error != nullptr)
            *error = "This plugin cannot listen to another track.";
        return false;
    }

    auto* source = findSidechainSourceTrack(edit, sourceIdOrName);

    if (source == nullptr) {
        if (error != nullptr)
            *error = "That track or bus is gone.";
        return false;
    }

    if (source == plugin.getOwnerTrack()) {
        if (error != nullptr)
            *error = "A plugin cannot listen to its own track.";
        return false;
    }

    if (auto* owner = dynamic_cast<te::AudioTrack*>(plugin.getOwnerTrack())) {
        if (keyChainReaches(edit, source, owner->itemID)) {
            if (error != nullptr)
                *error = "These two tracks would listen to each other in a circle.";
            return false;
        }
    }

    undo::beginTransaction(edit, "Set Sidechain");
    undo::BatchScope batch;

    te::AudioTrack* engineSource = source;
    int keyBus = -1;

    if (preFader) {
        keyBus = allocateKeyBusNumber(edit);

        if (keyBus < 0) {
            if (error != nullptr)
                *error = "All 32 buses are in use, so the sound before the fader cannot be used.";
            return false;
        }

        auto* busTrack = createKeyBusTrack(edit, keyBus, source->getName());

        if (busTrack == nullptr || ! insertPreFaderSend(*source, keyBus)) {
            if (busTrack != nullptr)
                edit.deleteTrack(busTrack);

            if (error != nullptr)
                *error = "The sound before the fader could not be used.";
            return false;
        }

        engineSource = busTrack;
    }

    // The old key bus is only released once the new one exists, so a failed reassign
    // leaves the previous key in place.
    releaseKeyAssignment(edit, plugin);

    plugin.setSidechainSourceID(engineSource->itemID);

    if (plugin.getNumWires() == 0)
        plugin.guessSidechainRouting();

    auto& um = edit.getUndoManager();
    plugin.state.setProperty(sidechainSourceIdProperty(), source->itemID.toString(), &um);
    plugin.state.setProperty(sidechainFaderProperty(), preFader ? "pre" : "post", &um);

    if (keyBus >= 0)
        plugin.state.setProperty(sidechainKeyBusProperty(), keyBus, &um);
    else
        plugin.state.removeProperty(sidechainKeyBusProperty(), &um);

    return true;
}

void PluginHostManager::clearPluginSidechainSource(te::Edit& edit, te::Plugin& plugin)
{
    undo::beginTransaction(edit, "Clear Sidechain");
    undo::BatchScope batch;

    releaseKeyAssignment(edit, plugin);
    plugin.setSidechainSourceID(te::EditItemID());

    auto& um = edit.getUndoManager();
    plugin.state.removeProperty(sidechainSourceIdProperty(), &um);
    plugin.state.removeProperty(sidechainFaderProperty(), &um);
}

juce::String PluginHostManager::getPluginSidechainSourceId(const te::Plugin& plugin)
{
    const auto stored = plugin.state.getProperty(sidechainSourceIdProperty()).toString();

    if (stored.isNotEmpty())
        return stored;

    return plugin.getSidechainSourceID().isValid() ? plugin.getSidechainSourceID().toString()
                                                   : juce::String();
}

juce::String PluginHostManager::getPluginSidechainSourceName(const te::Plugin& plugin)
{
    const auto id = getPluginSidechainSourceId(plugin);

    if (id.isEmpty())
        return {};

    if (auto* track = findTrackForID(plugin.edit, te::EditItemID::fromString(id)))
        return track->getName();

    return {};
}

bool PluginHostManager::isPluginSidechainPreFader(const te::Plugin& plugin)
{
    return plugin.state.getProperty(sidechainFaderProperty()).toString() == "pre";
}

bool PluginHostManager::isSidechainKeyBus(const te::AudioTrack& track)
{
    return track.state.getProperty(kSidechainTrackKindStateProp).toString()
                .equalsIgnoreCase("sidechainKey");
}

void PluginHostManager::cleanupSidechainForDeletedPlugin(te::Edit& edit, te::Plugin& plugin)
{
    undo::BatchScope batch;
    releaseKeyAssignment(edit, plugin);
}

void PluginHostManager::cleanupSidechainForDeletedTrack(te::Edit& edit, te::EditItemID trackId)
{
    if (trackId.isInvalid())
        return;

    undo::BatchScope batch;
    auto& um = edit.getUndoManager();
    const auto plugins = edit.getPluginCache().getPlugins();

    for (auto* plugin : plugins) {
        if (plugin == nullptr)
            continue;

        const auto stored = plugin->state.getProperty(sidechainSourceIdProperty()).toString();

        if (stored.isEmpty())
            continue;

        if (te::EditItemID::fromString(stored) != trackId
            && plugin->getSidechainSourceID() != trackId)
            continue;

        releaseKeyAssignment(edit, *plugin);
        plugin->setSidechainSourceID(te::EditItemID());
        plugin->state.removeProperty(sidechainSourceIdProperty(), &um);
        plugin->state.removeProperty(sidechainFaderProperty(), &um);
    }
}

std::vector<te::EditItemID> PluginHostManager::getLowLatencyBypassedPluginIds() const
{
    std::vector<te::EditItemID> ids;
    ids.reserve(llmBypassedPlugins.size());

    for (const auto& entry : llmBypassedPlugins)
        ids.push_back(entry.pluginId);

    return ids;
}

void PluginHostManager::setLowLatencyGraphListener(std::function<void(bool)> listener)
{
    lowLatencyGraphListener = std::move(listener);
    notifyLowLatencyGraphState();
}

void PluginHostManager::notifyLowLatencyGraphState()
{
    if (lowLatencyGraphListener != nullptr) {
        const bool removeBypassed = lowLatencyModeEnabled.load(std::memory_order_acquire)
                                    && ! bypassSuspended.load(std::memory_order_acquire);
        lowLatencyGraphListener(removeBypassed);
    }
}

void PluginHostManager::setLowLatencyMode(te::Edit& edit, bool enabled, double maxLatencySeconds)
{
    const bool wasEnabled = lowLatencyModeEnabled.load(std::memory_order_relaxed);
    const std::size_t previousCount = llmBypassedPlugins.size();

    if (!enabled) {
        restoreLowLatencyBypassedPlugins(edit);
        bypassSuspended.store(false, std::memory_order_relaxed);
        bypassSuspendDepth.store(0, std::memory_order_relaxed);
        lowLatencyModeEnabled.store(false, std::memory_order_relaxed);
        bypassedPluginCount.store(0, std::memory_order_relaxed);
        notifyLowLatencyGraphState();
        if ((wasEnabled || previousCount > 0)
            && edit.getTransport().getCurrentPlaybackContext() != nullptr
            && isMessageThreadOrNoMessageManager()) {
            edit.getTransport().ensureContextAllocated(true);
        }
        return;
    }

    // Re-applying LLM starts from a clean restored baseline so threshold changes or new plugins are handled accurately.
    if (wasEnabled || !llmBypassedPlugins.empty())
        restoreLowLatencyBypassedPlugins(edit);

    const double thresholdSeconds = std::max(0.0, maxLatencySeconds);
    llmBypassedPlugins.clear();

    const auto allPlugins = te::getAllPlugins(edit, false);
    for (auto* plugin : allPlugins) {
        if (plugin == nullptr || !plugin->canBeDisabled() || isSafetyLimiter(*plugin))
            continue;

        if (plugin->isEnabled() && plugin->getLatencySeconds() > thresholdSeconds) {
            llmBypassedPlugins.push_back({
                plugin->itemID,
                te::SafeSelectable<te::Edit>(&edit),
                te::SafeSelectable<te::Plugin>(plugin)
            });
            setPluginEnabledWithoutUndo(*plugin, false);
        }
    }

    bypassSuspended.store(false, std::memory_order_relaxed);
    lowLatencyModeEnabled.store(true, std::memory_order_relaxed);
    bypassedPluginCount.store(static_cast<int>(llmBypassedPlugins.size()), std::memory_order_relaxed);
    notifyLowLatencyGraphState();

    if (edit.getTransport().getCurrentPlaybackContext() != nullptr && isMessageThreadOrNoMessageManager())
        edit.getTransport().ensureContextAllocated(true);
}

void PluginHostManager::suspendLowLatencyBypass(te::Edit& edit)
{
    if (!lowLatencyModeEnabled.load(std::memory_order_relaxed))
        return;

    // An async export suspends on the message thread before its worker starts, then the render
    // inside the worker suspends again. Only the outermost level may write plugin state, so the
    // worker never touches the ValueTree or walks the bypass list.
    if (bypassSuspendDepth.fetch_add(1, std::memory_order_acq_rel) > 0)
        return;

    jassert(isMessageThreadOrNoMessageManager());

    for (auto& entry : llmBypassedPlugins) {
        te::Plugin* plugin = entry.pluginRef.get();
        if (plugin == nullptr && entry.editRef.get() == &edit && entry.pluginId.isValid()) {
            if (auto found = te::findPluginForID(edit, entry.pluginId))
                plugin = found.get();
        }

        if (plugin != nullptr && &plugin->edit == &edit)
            setPluginEnabledWithoutUndo(*plugin, true);
    }

    bypassSuspended.store(true, std::memory_order_relaxed);
    notifyLowLatencyGraphState();
    bypassStateWriteCount.fetch_add(1, std::memory_order_relaxed);
    lastBypassStateWriteOnMessageThread.store(isMessageThreadOrNoMessageManager(),
                                              std::memory_order_relaxed);
}

void PluginHostManager::resumeLowLatencyBypass()
{
    if (bypassSuspendDepth.load(std::memory_order_acquire) <= 0)
        return;

    // A nested resume only leaves the outer suspension in place, so it never writes state.
    if (bypassSuspendDepth.fetch_sub(1, std::memory_order_acq_rel) > 1)
        return;

    if (!bypassSuspended.load(std::memory_order_relaxed))
        return;

    jassert(isMessageThreadOrNoMessageManager());

    for (auto& entry : llmBypassedPlugins) {
        auto* plugin = entry.pluginRef.get();
        if (plugin == nullptr)
            if (auto* edit = entry.editRef.get())
                plugin = te::findPluginForID(*edit, entry.pluginId).get();

        if (plugin != nullptr)
            setPluginEnabledWithoutUndo(*plugin, false);
    }

    bypassSuspended.store(false, std::memory_order_relaxed);
    notifyLowLatencyGraphState();
    for (auto& entry : llmBypassedPlugins) {
        if (auto* targetEdit = entry.editRef.get();
            targetEdit != nullptr && targetEdit->getTransport().getCurrentPlaybackContext() != nullptr
            && isMessageThreadOrNoMessageManager()) {
            targetEdit->getTransport().ensureContextAllocated(true);
            break;
        }
    }
    bypassStateWriteCount.fetch_add(1, std::memory_order_relaxed);
    lastBypassStateWriteOnMessageThread.store(isMessageThreadOrNoMessageManager(),
                                              std::memory_order_relaxed);
}

juce::File PluginHostManager::getCapabilityCacheFile()
{
    return getCacheFile().getSiblingFile("vst3-capabilities.json");
}

juce::File PluginHostManager::activeCacheFile() const
{
    return cacheFileOverridePath != juce::File{} ? cacheFileOverridePath : getCacheFile();
}

juce::File PluginHostManager::activeCapabilityCacheFile() const
{
    return activeCacheFile().getSiblingFile("vst3-capabilities.json");
}

CapabilityCache PluginHostManager::getCachedCapabilities() const
{
    const juce::ScopedLock sl(capabilityCacheLock);
    const auto file = activeCapabilityCacheFile();

    if (! memoisedCapabilityCacheValid || memoisedCapabilityCacheFile != file) {
        memoisedCapabilityCache = CapabilityExporter::loadCache(file);
        memoisedCapabilityCacheFile = file;
        memoisedCapabilityCacheValid = true;
        capabilityCacheReads.fetch_add(1, std::memory_order_relaxed);
    }

    return memoisedCapabilityCache;
}

void PluginHostManager::invalidateCapabilityCache()
{
    const juce::ScopedLock sl(capabilityCacheLock);
    memoisedCapabilityCacheValid = false;
}

juce::File PluginHostManager::activeCapabilityRoot() const
{
    // A test cache override keeps the capability folder beside it, never in the user's profile.
    if (cacheFileOverridePath != juce::File{})
        return cacheFileOverridePath.getParentDirectory().getChildFile("Capabilities");

    return CapabilityExporter::defaultRoot();
}

void PluginHostManager::writeBuiltInCapabilityDocsOnce()
{
    // Built-in docs are cheap but not free, so they are written once per app start, not per scan.
    if (builtInCapabilityDocsWritten.exchange(true, std::memory_order_acq_rel))
        return;

    scheduleBuiltInCapabilityDocs(0);
}

void PluginHostManager::stopDeferredCapabilityWork()
{
    deferredCapabilityWorkStopped.store(true, std::memory_order_release);
}

void PluginHostManager::scheduleBuiltInCapabilityDocs(int attempt, int delayOverrideMs)
{
    // The export builds and destroys a temporary Edit. A render pumps the message loop while it runs,
    // so this callback can arrive inside that render; it then waits until no Edit is rendering and no
    // scan is writing the capability cache.
    constexpr int maxAttempts = 150;
    const int delayMs = delayOverrideMs >= 0 ? delayOverrideMs : capabilityExportDelayMs;

    auto token = aliveToken;
    juce::Timer::callAfterDelay(delayMs, [this, token, attempt] {
        if (!token->load(std::memory_order_acquire)
            || deferredCapabilityWorkStopped.load(std::memory_order_acquire))
            return;

        bool rendering = false;
        bool busyTransport = false;
        for (auto* edit : engine.getActiveEdits().getEdits()) {
            if (edit == nullptr)
                continue;

            rendering = rendering || edit->isRendering();
            const auto& transport = edit->getTransport();
            busyTransport = busyTransport || transport.isPlaying() || transport.isRecording();
        }

        // A playing or recording transport must not lose the message thread to the export.
        if (busyTransport) {
            if (attempt + 1 < maxAttempts)
                scheduleBuiltInCapabilityDocs(attempt + 1, capabilityExportTransportRetryMs);
            return;
        }

        if (rendering || scanning.load(std::memory_order_acquire)) {
            if (attempt + 1 < maxAttempts)
                scheduleBuiltInCapabilityDocs(attempt + 1);
            return;
        }

        // Runs on the message thread, as before: exportContent refreshes the shared
        // PatchLibrary the UI reads, so it must not move to a worker. The transport check
        // above keeps it away from playback and recording (overnight audit A1-11).
        const auto root = activeCapabilityRoot();
        capabilityExportRunning.store(true, std::memory_order_release);
        CapabilityExporter::exportBuiltIns(engine, root);
        CapabilityExporter::exportContent(root);
        CapabilityExporter::rebuildIndex(root, CapabilityExporter::flatten(getCachedCapabilities()));
        capabilityExportRunning.store(false, std::memory_order_release);
    });
}

juce::File PluginHostManager::activeSettingsFile() const
{
    return settingsFileOverridePath != juce::File{} ? settingsFileOverridePath
                                                    : UserSettingsStore::getDefaultFile();
}

PluginScanWorker::Blacklist PluginHostManager::loadBlacklistFromDisk() const
{
    const auto file = activeSettingsFile();
    auto child = UserSettingsStore::readChildCopy(file, "vst3ScanBlacklist");
    if (child == nullptr)
        return {};

    return PluginScanWorker::Blacklist::fromVar(juce::JSON::parse(child->getStringAttribute("json")));
}

void PluginHostManager::saveBlacklistToDisk(const PluginScanWorker::Blacklist& blacklist) const
{
    UserSettingsStore::updateChild(
        activeSettingsFile(),
        "vst3ScanBlacklist",
        [&blacklist](juce::XmlElement& child) {
            child.setAttribute("json", juce::JSON::toString(blacklist.toVar(), true));
        });

    saveBlacklistReasonsToDisk();
}

void PluginHostManager::loadBlacklistReasonsFromDisk()
{
    auto child = UserSettingsStore::readChildCopy(activeSettingsFile(), "vst3ScanBlacklistReasons");

    if (child == nullptr)
        return;

    auto parsed = juce::JSON::parse(child->getStringAttribute("json"));
    auto* object = parsed.getDynamicObject();

    if (object == nullptr)
        return;

    const juce::ScopedLock sl(listLock);
    blacklistReasons.clear();

    for (const auto& property : object->getProperties())
        blacklistReasons[property.name.toString()] = property.value.toString();
}

void PluginHostManager::loadHiddenFilesFromDisk()
{
    auto child = UserSettingsStore::readChildCopy(activeSettingsFile(), "vst3HiddenFiles");

    if (child == nullptr)
        return;

    auto parsed = juce::JSON::parse(child->getStringAttribute("json"));
    auto* array = parsed.getArray();

    if (array == nullptr)
        return;

    const juce::ScopedLock sl(listLock);
    hiddenPluginFiles.clear();

    for (const auto& value : *array)
        hiddenPluginFiles.addIfNotAlreadyThere(value.toString().toLowerCase());
}

void PluginHostManager::saveBlacklistReasonsToDisk() const
{
    juce::var reasonsVar(new juce::DynamicObject());

    {
        const juce::ScopedLock sl(listLock);
        auto* object = reasonsVar.getDynamicObject();

        for (const auto& reason : blacklistReasons)
            object->setProperty(reason.first, reason.second);
    }

    UserSettingsStore::updateChild(
        activeSettingsFile(),
        "vst3ScanBlacklistReasons",
        [&reasonsVar](juce::XmlElement& child) {
            child.setAttribute("json", juce::JSON::toString(reasonsVar, true));
        });
}

void PluginHostManager::saveHiddenFilesToDisk() const
{
    juce::Array<juce::var> hidden;

    {
        const juce::ScopedLock sl(listLock);

        for (const auto& path : hiddenPluginFiles)
            hidden.add(path);
    }

    const auto json = juce::JSON::toString(juce::var(hidden), true);

    UserSettingsStore::updateChild(
        activeSettingsFile(),
        "vst3HiddenFiles",
        [&json](juce::XmlElement& child) {
            child.setAttribute("json", json);
        });
}

void PluginHostManager::recordBlacklistReason(const juce::File& file, const juce::String& reason)
{
    const juce::ScopedLock sl(listLock);
    blacklistReasons[settingsKeyForFile(file)] = reason;
}

bool PluginHostManager::isDescriptionBlacklistedLocked(const juce::PluginDescription& description) const
{
    return description.fileOrIdentifier.isNotEmpty()
           && activeBlacklist.contains(juce::File(description.fileOrIdentifier));
}

void PluginHostManager::purgeBlacklistedEntriesLocked()
{
    for (const auto& desc : cachedPluginList.getTypes()) {
        if (isDescriptionBlacklistedLocked(desc))
            cachedPluginList.removeType(desc);
    }
}

bool PluginHostManager::isFileBlacklisted(const juce::File& file) const
{
    if (file == juce::File{})
        return false;

    const juce::ScopedLock sl(listLock);
    return activeBlacklist.contains(file);
}

void PluginHostManager::blacklistPluginFile(const juce::File& file)
{
    blacklistPluginFile(file, "Blacklisted after a scan failure");
}

void PluginHostManager::blacklistPluginFile(const juce::File& file, const juce::String& reason)
{
    if (file == juce::File{})
        return;

    PluginScanWorker::Blacklist copy;
    {
        const juce::ScopedLock sl(listLock);
        activeBlacklist.add(file);
        blacklistReasons[settingsKeyForFile(file)] = reason.isNotEmpty()
                                                        ? reason
                                                        : juce::String("Blacklisted after a scan failure");
        purgeBlacklistedEntriesLocked();
        copy = activeBlacklist;
    }
    saveBlacklistToDisk(copy);

    auto& engineList = engine.getPluginManager().knownPluginList;
    for (const auto& desc : engineList.getTypes()) {
        if (desc.fileOrIdentifier.isNotEmpty() && juce::File(desc.fileOrIdentifier) == file)
            engineList.removeType(desc);
    }
}

bool PluginHostManager::isDescriptionHiddenLocked(const juce::PluginDescription& description) const
{
    return description.fileOrIdentifier.isNotEmpty()
           && hiddenPluginFiles.contains(settingsKeyForFile(juce::File(description.fileOrIdentifier)));
}

void PluginHostManager::loadCacheFromDisk()
{
    const auto cacheFile = activeCacheFile();
    if (!cacheFile.existsAsFile())
        return;

    auto xml = juce::XmlDocument::parse(cacheFile);
    if (xml == nullptr)
        return;

    juce::Array<juce::PluginDescription> loaded;
    {
        const juce::ScopedLock sl(listLock);
        cachedPluginList.recreateFromXml(*xml);
        purgeBlacklistedEntriesLocked();
        loaded = cachedPluginList.getTypes();
    }

    syncDescriptionsToEngine(loaded);
}

void PluginHostManager::saveCacheToDisk(const juce::KnownPluginList& listToSave) const
{
    const auto cacheFile = activeCacheFile();
    cacheFile.getParentDirectory().createDirectory();

    if (auto xml = listToSave.createXml())
        xml->writeTo(cacheFile);
}

void PluginHostManager::syncDescriptionsToEngine(const juce::Array<juce::PluginDescription>& descriptions)
{
    auto& engineList = engine.getPluginManager().knownPluginList;
    for (const auto& desc : descriptions)
        engineList.addType(desc);
}

int PluginHostManager::resolveInsertIndex(te::AudioTrack& track, int requestedIndex, bool isInstrument) const
{
    const int count = track.pluginList.size();
    if (requestedIndex >= 0)
        return std::clamp(requestedIndex, 0, count);

    if (isInstrument) {
        // A pad track already starts with its note filter; the instrument sits right after it.
        if (count > 0 && dynamic_cast<KitPadFilterPlugin*>(track.pluginList[0]) != nullptr)
            return 1;

        return 0;
    }

    // Default FX insertion slot: immediately before VolumeAndPanPlugin or LevelMeterPlugin.
    for (int i = 0; i < count; ++i) {
        if (auto* p = track.pluginList[i]) {
            if (dynamic_cast<te::VolumeAndPanPlugin*>(p) != nullptr
                || dynamic_cast<te::LevelMeterPlugin*>(p) != nullptr) {
                return i;
            }
        }
    }

    return count;
}

int PluginHostManager::resolveMasterInsertIndex(const te::Edit& edit, int requestedIndex) const
{
    const auto& masterList = edit.getMasterPluginList();
    const int count = masterList.size();
    if (requestedIndex >= 0)
        return std::clamp(requestedIndex, 0, count);

    // Explicit role first: extra Channel Dynamics plugins on the master must never
    // move the insert point away from the real safety limiter.
    for (int i = count - 1; i >= 0; --i) {
        if (auto* plugin = masterList[i]) {
            if (isSafetyLimiter(*plugin))
                return i;
        }
    }

    // Legacy projects: the last Channel Dynamics was the safety limiter.
    for (int i = count - 1; i >= 0; --i) {
        if (dynamic_cast<ChannelDynamicsPlugin*>(masterList[i]) != nullptr)
            return i;
    }

    return count;
}

void PluginHostManager::restoreLowLatencyBypassedPlugins(te::Edit& edit)
{
    for (auto& entry : llmBypassedPlugins) {
        te::Plugin* plugin = entry.pluginRef.get();
        if (plugin == nullptr && entry.editRef.get() == &edit && entry.pluginId.isValid()) {
            if (auto found = te::findPluginForID(edit, entry.pluginId))
                plugin = found.get();
        }

        if (plugin != nullptr && &plugin->edit == &edit)
            setPluginEnabledWithoutUndo(*plugin, true);
    }

    llmBypassedPlugins.clear();
}

//==============================================================================
// Plugin presets

namespace {

constexpr int maxPresetFilesPerWalk = 2000;
constexpr int maxPresetPageSize = 200;

juce::File getUserDocumentsFolder()
{
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
}

juce::File getCommonAppDataFolder()
{
    return juce::File::getSpecialLocation(juce::File::commonApplicationDataDirectory);
}

void setPresetError(juce::String* error, const juce::String& message)
{
    if (error != nullptr)
        *error = message;
}

/** Stops an external plugin instance rendering while its state is replaced. */
class ScopedProcessingSuspend
{
public:
    explicit ScopedProcessingSuspend(juce::AudioProcessor& processorToSuspend)
        : processor(processorToSuspend)
    {
        processor.suspendProcessing(true);
    }

    ~ScopedProcessingSuspend()
    {
        processor.suspendProcessing(false);
    }

    ScopedProcessingSuspend(const ScopedProcessingSuspend&) = delete;
    ScopedProcessingSuspend& operator=(const ScopedProcessingSuspend&) = delete;

private:
    juce::AudioProcessor& processor;
};

/** The synchronous half of te::ExternalPlugin::refreshParameterValues(), which is private in the
    pinned engine: pull every parameter value back from the instance so plugin.listParams sees the
    new values before the next async update. With skipSingleCurvePoints set, a parameter whose one
    automation point would be moved through the edit UndoManager is left to the async update that
    updateHostDisplay starts: that write must not run inside UndoableAction::perform or undo(). */
void refreshExternalParameterValues(te::ExternalPlugin& external, bool skipSingleCurvePoints)
{
    for (auto* parameter : external.getAutomatableParameters())
    {
        if (skipSingleCurvePoints && parameter->getCurve().getNumPoints() == 1)
            continue;

        if (auto* externalParameter = dynamic_cast<te::ExternalAutomatableParameter*>(parameter))
            externalParameter->valueChangedByPlugin();
    }
}

// Walks one folder for files matching pattern. The category is the first subfolder below root.
void appendPresetFiles(std::vector<PresetEntry>& out,
                       const juce::File& root,
                       const juce::String& pattern,
                       const juce::String& source,
                       const juce::String& format,
                       bool loadable)
{
    if (! root.isDirectory())
        return;

    int visited = 0;

    for (const auto& item : juce::RangedDirectoryIterator(root, true, pattern, juce::File::findFiles))
    {
        if (visited++ >= maxPresetFilesPerWalk)
            break;

        const auto file = item.getFile();

        juce::StringArray parts;
        parts.addTokens(file.getRelativePathFrom(root).replaceCharacter('\\', '/'), "/", "");

        PresetEntry entry;
        entry.presetId = "file:" + file.getFullPathName();
        entry.name = file.getFileNameWithoutExtension();
        entry.category = parts.size() > 1 ? parts[0] : juce::String();
        entry.source = source;
        entry.format = format;
        entry.loadable = loadable;
        out.push_back(entry);
    }
}

// A manufacturer or plugin name becomes one folder below a VST3 presets root. A name that
// legalises to nothing, or to a dot-only name such as "." or "..", would resolve to the root
// itself or to its parent, so it is refused instead.
std::optional<juce::String> legalPresetFolderName(const juce::String& raw)
{
    const auto legal = juce::File::createLegalFileName(raw.trim()).trim();

    if (legal.isEmpty() || legal.containsOnly("."))
        return std::nullopt;

    return legal;
}

std::vector<juce::File> getVst3PresetFolders(const juce::PluginDescription& description)
{
    const auto vendor = legalPresetFolderName(description.manufacturerName);
    const auto plugin = legalPresetFolderName(description.name);

    if (! vendor.has_value() || ! plugin.has_value())
        return {};

    const std::vector<juce::File> roots { getUserDocumentsFolder().getChildFile("VST3 Presets"),
                                          getCommonAppDataFolder().getChildFile("VST3 Presets") };
    std::vector<juce::File> folders;

    for (const auto& root : roots)
    {
        const auto folder = root.getChildFile(*vendor).getChildFile(*plugin);

        // Belt and braces: the listing must stay below the presets root it was built from.
        if (folder.isAChildOf(root))
            folders.push_back(folder);
    }

    return folders;
}

struct NativePresetFolder {
    juce::File folder;
    juce::String pattern;
    juce::String format;
};

// Native files of three known instruments. They can be listed but only the plugin's own browser opens them.
std::vector<NativePresetFolder> getNativePresetFolders(const juce::PluginDescription& description)
{
    std::vector<NativePresetFolder> folders;
    const auto documents = getUserDocumentsFolder();

    if (description.name.containsIgnoreCase("Surge"))
    {
        folders.push_back({ documents.getChildFile("Surge XT").getChildFile("Patches"), "*.fxp", "fxp" });
        folders.push_back({ getCommonAppDataFolder().getChildFile("Surge XT").getChildFile("patches_factory"),
                            "*.fxp", "fxp" });
    }

    if (description.name.containsIgnoreCase("Vital"))
        folders.push_back({ documents.getChildFile("Vital"), "*.vital", "vital" });

    if (description.name.containsIgnoreCase("Dexed"))
        folders.push_back({ documents.getChildFile("DigitalSuburban").getChildFile("Dexed").getChildFile("Cartridges"),
                            "*.syx", "syx" });

    return folders;
}

void appendProgramPresets(std::vector<PresetEntry>& out, juce::AudioPluginInstance& instance)
{
    const int numPrograms = instance.getNumPrograms();

    if (numPrograms <= 0)
        return;

    juce::StringArray names;

    for (int i = 0; i < numPrograms; ++i)
        names.add(instance.getProgramName(i).trim());

    // Some plugins report one empty or "Default" program. That is not a preset list.
    if (numPrograms == 1 && (names[0].isEmpty() || names[0].equalsIgnoreCase("Default")))
        return;

    for (int i = 0; i < numPrograms; ++i)
    {
        if (names[i].isEmpty())
            continue;

        PresetEntry entry;
        entry.presetId = "program:" + juce::String(i);
        entry.name = names[i];
        entry.source = "program";
        entry.format = "program";
        out.push_back(entry);
    }
}

// Every preset the plugin offers, before filtering and paging.
std::vector<PresetEntry> collectPluginPresets(const te::Plugin& plugin)
{
    std::vector<PresetEntry> entries;

    if (const auto* external = dynamic_cast<const te::ExternalPlugin*>(&plugin))
    {
        if (auto* instance = external->getAudioPluginInstance())
            appendProgramPresets(entries, *instance);

        const auto& description = external->desc;

        if (description.pluginFormatName == "VST3")
            for (const auto& folder : getVst3PresetFolders(description))
                appendPresetFiles(entries, folder, "*.vstpreset", "vst3preset", "vstpreset", true);

        for (const auto& native : getNativePresetFolders(description))
            appendPresetFiles(entries, native.folder, native.pattern, "file", native.format, false);
    }
    else
    {
        const auto xmlTypeName = plugin.state.getProperty(te::IDs::type).toString();

        for (const auto& preset : BuiltInPluginPresets::listPresetMeta(xmlTypeName))
        {
            PresetEntry entry;
            entry.presetId = "builtin:" + preset.name;
            entry.name = preset.name;
            entry.category = preset.category;
            entry.source = "builtin";
            entry.format = "kantus";
            entries.push_back(entry);
        }
    }

    return entries;
}

int sourceRank(const juce::String& source)
{
    if (source == "program")
        return 0;

    if (source == "vst3preset")
        return 1;

    if (source == "builtin")
        return 2;

    return 3;
}

bool matchesPresetFilters(const PresetEntry& entry, const juce::String& query, const juce::String& category)
{
    if (query.isNotEmpty() && ! entry.name.containsIgnoreCase(query) && ! entry.category.containsIgnoreCase(query))
        return false;

    return category.isEmpty() || entry.category.equalsIgnoreCase(category);
}

te::AutomatableParameter* findBuiltInParameter(te::Plugin& plugin, const juce::String& paramID)
{
    const auto list = plugin.getAutomatableParameters();

    for (auto* parameter : list)
        if (parameter != nullptr && parameter->paramID == paramID)
            return parameter;

    return nullptr;
}

/** One undoable sweep of built-in parameters. The engine writes a built-in parameter's state
    with a null UndoManager, so the ValueTree cannot record it; the action stores both values and
    writes with notifications, which also flushes the plugin's cached state. Writing from inside
    perform/undo cannot re-enter the manager, because that cached-value write passes null.
    It looks the plugin up by id each time, so a deleted plugin can never be touched. */
class BuiltInPresetAction final : public juce::UndoableAction {
public:
    struct Change {
        juce::String paramID;
        float oldNormalised = 0.0f;
        float newNormalised = 0.0f;
    };

    BuiltInPresetAction(te::Edit& editToChange, te::EditItemID pluginToChange, std::vector<Change> changesToApply)
        : edit(&editToChange), pluginId(pluginToChange), changes(std::move(changesToApply))
    {
    }

    bool perform() override   { return apply(true); }
    bool undo() override      { return apply(false); }

    int getSizeInUnits() override
    {
        return static_cast<int>(changes.size()) * 16;
    }

private:
    bool apply(bool useNewValues)
    {
        auto plugin = te::findPluginForID(*edit, pluginId);

        if (plugin == nullptr)
            return false;

        for (const auto& change : changes)
            if (auto* parameter = findBuiltInParameter(*plugin, change.paramID))
                parameter->setNormalisedParameter(useNewValues ? change.newNormalised : change.oldNormalised,
                                                  juce::sendNotificationSync);

        return true;
    }

    te::Edit* edit = nullptr;
    te::EditItemID pluginId;
    std::vector<Change> changes;
};

/** Restores the plugin state blob of an external plugin on undo and redo. The preset is already
    applied to the instance when the action is recorded, so the first perform only records it. */
class ExternalPresetStateAction final : public juce::UndoableAction {
public:
    ExternalPresetStateAction(te::Edit& editToChange,
                              te::EditItemID pluginToChange,
                              juce::MemoryBlock stateBefore,
                              juce::MemoryBlock stateAfter,
                              int programBeforeIn,
                              int programAfterIn)
        : edit(&editToChange), pluginId(pluginToChange),
          before(std::move(stateBefore)), after(std::move(stateAfter)),
          programBefore(programBeforeIn), programAfter(programAfterIn)
    {
    }

    bool perform() override
    {
        if (! recorded)
        {
            recorded = true;
            return true;
        }

        return applyState(after, programAfter);
    }

    bool undo() override      { return applyState(before, programBefore); }

    int getSizeInUnits() override
    {
        return static_cast<int>(before.getSize() + after.getSize());
    }

private:
    bool applyState(const juce::MemoryBlock& state, int program)
    {
        auto plugin = te::findPluginForID(*edit, pluginId);
        auto* external = dynamic_cast<te::ExternalPlugin*>(plugin.get());

        if (external == nullptr)
            return false;

        auto* instance = external->getAudioPluginInstance();

        if (instance == nullptr)
            return false;

        if (! state.isEmpty())
        {
            const ScopedProcessingSuspend suspend(*instance);
            instance->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        }

        // The state chunk does not always carry the program index, so restore it by hand.
        if (program >= 0)
            external->setCurrentProgram(program, false);

        // Pull the restored values into the parameter cache now; the one exception is a parameter
        // with a single automation point, whose refresh must not write through the UndoManager here.
        refreshExternalParameterValues(*external, true);

        instance->updateHostDisplay(juce::AudioProcessorListener::ChangeDetails()
                                        .withProgramChanged(true)
                                        .withParameterInfoChanged(true));

        // What the song keeps of the plugin goes along.
        external->flushPluginStateToValueTree();
        return true;
    }

    te::Edit* edit = nullptr;
    te::EditItemID pluginId;
    juce::MemoryBlock before;
    juce::MemoryBlock after;
    int programBefore = -1;
    int programAfter = -1;
    bool recorded = false;
};

bool loadBuiltInPreset(te::Plugin& plugin, const PresetEntry& entry, juce::String* error)
{
    const auto presetName = entry.presetId.fromFirstOccurrenceOf("builtin:", false, false);
    const auto xmlTypeName = plugin.state.getProperty(te::IDs::type).toString();

    const BuiltInPluginPreset* preset = nullptr;

    for (const auto& candidate : BuiltInPluginPresets::getPresets(xmlTypeName))
    {
        if (juce::String(candidate.name) == presetName)
        {
            preset = &candidate;
            break;
        }
    }

    if (preset == nullptr)
    {
        if (BuiltInPluginPresets::applyPreset(plugin, presetName, true))
            return true;

        setPresetError(error, "No preset with that id.");
        return false;
    }

    // Resolve every parameter before the transaction opens, so a bad preset leaves no undo step.
    std::vector<BuiltInPresetAction::Change> changes;

    for (const auto& value : preset->values)
    {
        auto* parameter = findBuiltInParameter(plugin, value.paramID);

        if (parameter == nullptr)
        {
            setPresetError(error, "The plugin has no parameter " + juce::String(value.paramID) + ".");
            return false;
        }

        BuiltInPresetAction::Change change;
        change.paramID = value.paramID;
        change.oldNormalised = parameter->getCurrentNormalisedValue();
        change.newNormalised = juce::jlimit(0.0f, 1.0f, parameter->valueRange.convertTo0to1(value.value));
        changes.push_back(change);
    }

    undo::beginTransaction(plugin.edit, "Load Preset " + entry.name);
    plugin.edit.getUndoManager().perform(new BuiltInPresetAction(plugin.edit, plugin.itemID, std::move(changes)));
    return true;
}

bool loadExternalPreset(te::ExternalPlugin& external, const PresetEntry& entry, juce::String* error)
{
    auto* instance = external.getAudioPluginInstance();

    if (instance == nullptr)
    {
        setPresetError(error, "The plugin is not loaded.");
        return false;
    }

    juce::MemoryBlock before;
    instance->getStateInformation(before);
    const int programBefore = instance->getNumPrograms() > 0 ? instance->getCurrentProgram() : -1;

    bool applied = false;

    if (entry.source == "program")
    {
        const int index = entry.presetId.fromFirstOccurrenceOf("program:", false, false).getIntValue();

        if (index < 0 || index >= instance->getNumPrograms())
        {
            setPresetError(error, "No preset with that id.");
            return false;
        }

        const ScopedProcessingSuspend suspend(*instance);
        instance->setCurrentProgram(index);
        applied = true;
    }
    else
    {
        const auto path = entry.presetId.fromFirstOccurrenceOf("file:", false, false);
        juce::MemoryBlock presetData;

        if (auto* vst3 = instance->getVST3Client(); vst3 == nullptr)
            setPresetError(error, "This plugin does not accept VST3 presets.");
        else if (! juce::File(path).loadFileAsData(presetData))
            setPresetError(error, "The preset file could not be read.");
        else
        {
            const ScopedProcessingSuspend suspend(*instance);
            applied = vst3->setPreset(presetData);
        }
    }

    if (! applied)
    {
        if (before.getSize() > 0)
        {
            const ScopedProcessingSuspend suspend(*instance);
            instance->setStateInformation(before.getData(), static_cast<int>(before.getSize()));
        }

        if (error != nullptr && error->isEmpty())
            *error = "The plugin rejected the preset.";

        return false;
    }

    // The plugin may not notify a parameter change for a state load, so pull the values now:
    // plugin.listParams has to show them before this call returns.
    refreshExternalParameterValues(external, false);

    const int programAfter = instance->getNumPrograms() > 0 ? instance->getCurrentProgram() : -1;

    juce::MemoryBlock after;
    instance->getStateInformation(after);
    instance->updateHostDisplay(juce::AudioProcessorListener::ChangeDetails()
                                    .withProgramChanged(true)
                                    .withParameterInfoChanged(true));

    // The action holds the plugin's state and program before and after. Undo and redo give them to the
    // plugin and write down in the song what it has then.
    undo::beginTransaction(external.edit, "Load Preset " + entry.name);
    external.edit.getUndoManager().perform(new ExternalPresetStateAction(external.edit, external.itemID,
                                                                         std::move(before), std::move(after),
                                                                         programBefore, programAfter));
    external.flushPluginStateToValueTree();
    return true;
}

} // namespace

std::vector<PresetEntry> PluginHostManager::scanVst3PresetFolder(const juce::File& pluginPresetFolder)
{
    std::vector<PresetEntry> entries;
    appendPresetFiles(entries, pluginPresetFolder, "*.vstpreset", "vst3preset", "vstpreset", true);

    std::sort(entries.begin(), entries.end(), [](const PresetEntry& a, const PresetEntry& b)
    {
        if (a.category != b.category)
            return a.category < b.category;

        return a.name < b.name;
    });

    return entries;
}

PresetListing PluginHostManager::listPresetsForPlugin(const te::Plugin& plugin,
                                                      const juce::String& query,
                                                      const juce::String& category,
                                                      int limit,
                                                      int offset) const
{
    const auto trimmedQuery = query.trim();
    const auto trimmedCategory = category.trim();

    std::vector<PresetEntry> matches;

    for (auto& entry : collectPluginPresets(plugin))
        if (matchesPresetFilters(entry, trimmedQuery, trimmedCategory))
            matches.push_back(std::move(entry));

    std::stable_sort(matches.begin(), matches.end(), [](const PresetEntry& a, const PresetEntry& b)
    {
        if (sourceRank(a.source) != sourceRank(b.source))
            return sourceRank(a.source) < sourceRank(b.source);

        if (a.category != b.category)
            return a.category < b.category;

        if (a.name != b.name)
            return a.name < b.name;

        return a.presetId < b.presetId;
    });

    PresetListing listing;
    listing.totalCount = static_cast<int>(matches.size());

    const int start = juce::jlimit(0, listing.totalCount, offset);
    const int end = juce::jmin(listing.totalCount, start + juce::jlimit(0, maxPresetPageSize, limit));

    for (int i = start; i < end; ++i)
        listing.entries.push_back(matches[static_cast<size_t>(i)]);

    return listing;
}

std::optional<PresetEntry> PluginHostManager::findPresetForPlugin(const te::Plugin& plugin,
                                                                  const juce::String& presetId) const
{
    for (auto& entry : collectPluginPresets(plugin))
        if (entry.presetId == presetId)
            return entry;

    return std::nullopt;
}

bool PluginHostManager::loadPresetOnPlugin(te::Plugin& plugin, const juce::String& presetId, juce::String* error)
{
    const auto entry = findPresetForPlugin(plugin, presetId.trim());

    if (! entry)
    {
        setPresetError(error, "No preset with that id.");
        return false;
    }

    if (! entry->loadable)
    {
        setPresetError(error, "This preset opens only in the plugin's own browser.");
        return false;
    }

    if (entry->source == "builtin")
        return loadBuiltInPreset(plugin, *entry, error);

    if (auto* external = dynamic_cast<te::ExternalPlugin*>(&plugin))
        return loadExternalPreset(*external, *entry, error);

    setPresetError(error, "No preset with that id.");
    return false;
}

} // namespace kantus
