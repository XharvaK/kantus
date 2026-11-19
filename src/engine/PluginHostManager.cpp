#include "engine/PluginHostManager.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/UtilityTunerProcessor.h"

#include <algorithm>

namespace kantus {

namespace {

juce::File getAppDataKantusDir()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("Kantus");
}

juce::File getDeadMansPedalFile()
{
    return getAppDataKantusDir().getChildFile("vst3-deadmans-pedal.txt");
}

} // namespace

//==============================================================================
class PluginHostManager::PluginEditorWindow final : public juce::DocumentWindow,
                                                    private te::SelectableListener {
public:
    PluginEditorWindow(te::Plugin& pluginToEdit,
                       std::unique_ptr<juce::Component> content,
                       bool resizable,
                       juce::LookAndFeel* laf,
                       std::function<void(te::EditItemID)> onCloseRequest)
        : juce::DocumentWindow(makeWindowTitle(pluginToEdit),
                               resolveWindowBackground(laf),
                               juce::DocumentWindow::closeButton | juce::DocumentWindow::minimiseButton),
          pluginId(pluginToEdit.itemID),
          pluginRef(&pluginToEdit),
          closeCallback(std::move(onCloseRequest))
    {
        if (laf != nullptr)
            setLookAndFeel(laf);

        setUsingNativeTitleBar(true);
        setContentOwned(content.release(), true);
        setResizable(resizable, resizable);

        const int w = std::max(240, getWidth());
        const int h = std::max(120, getHeight());
        centreWithSize(w, h);

        pluginToEdit.addSelectableListener(this);
        listening = true;

        setVisible(true);
        toFront(true);
    }

    ~PluginEditorWindow() override
    {
        detachFromPlugin();
        clearContentComponent();
        setLookAndFeel(nullptr);
    }

    te::EditItemID getPluginId() const noexcept { return pluginId; }

    void closeButtonPressed() override
    {
        requestCloseAsync();
    }

private:
    static juce::String makeWindowTitle(const te::Plugin& plugin)
    {
        if (auto* ownerTrack = plugin.getOwnerTrack()) {
            const auto trackName = ownerTrack->getName().trim();
            if (trackName.isNotEmpty())
                return trackName + " - " + plugin.getDisplayName();
        }
        return plugin.getDisplayName();
    }

    static juce::Colour resolveWindowBackground(juce::LookAndFeel* laf)
    {
        if (laf != nullptr)
            return laf->findColour(juce::ResizableWindow::backgroundColourId);
        return juce::LookAndFeel::getDefaultLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId);
    }

    void detachFromPlugin()
    {
        if (listening) {
            if (auto* p = pluginRef.get())
                p->removeSelectableListener(this);
            listening = false;
        }
    }

    void requestCloseAsync()
    {
        if (closeRequested)
            return;
        closeRequested = true;

        auto cb = closeCallback;
        const auto id = pluginId;
        if (cb != nullptr) {
            if (juce::MessageManager::getInstanceWithoutCreating() != nullptr) {
                juce::MessageManager::callAsync([cb = std::move(cb), id]() { cb(id); });
            } else {
                cb(id);
            }
        }
    }

    void selectableObjectChanged(te::Selectable*) override {}

    void selectableObjectAboutToBeDeleted(te::Selectable*) override
    {
        detachFromPlugin();
        // Destroy hosted AudioProcessorEditor synchronously before its AudioPluginInstance tears down.
        clearContentComponent();
        setVisible(false);
        requestCloseAsync();
    }

    te::EditItemID pluginId;
    te::SafeSelectable<te::Plugin> pluginRef;
    std::function<void(te::EditItemID)> closeCallback;
    bool listening = false;
    bool closeRequested = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PluginEditorWindow)
};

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

        const auto searchPaths = vst3Format.getDefaultLocationsToSearch();
        const auto pedalFile = getDeadMansPedalFile();
        pedalFile.getParentDirectory().createDirectory();

        juce::PluginDirectoryScanner scanner(workingList,
                                             vst3Format,
                                             searchPaths,
                                             true,
                                             pedalFile,
                                             false);

        int lastReportedCount = -1;
        while (!threadShouldExit()) {
            juce::String currentPluginName;
            const bool hasMore = scanner.scanNextFile(true, currentPluginName);
            const int count = workingList.getNumTypes();

            if (count != lastReportedCount) {
                lastReportedCount = count;
                publishWorkingList(workingList, false);
            }

            if (!hasMore)
                break;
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

                if (finished)
                    managerPtr->syncDescriptionsToEngine(snapshot);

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
PluginHostManager::PluginHostManager(te::Engine& eng)
    : engine(eng)
{
    registerBuiltInPluginTypes(engine);
    loadCacheFromDisk();
}

PluginHostManager::~PluginHostManager()
{
    aliveToken->store(false, std::memory_order_release);
    cancelScan();
    closeAllEditorWindows();
}

void PluginHostManager::registerBuiltInPluginTypes(te::Engine& eng)
{
    auto& pm = eng.getPluginManager();
    pm.createBuiltInType<ChannelEqPlugin>();
    pm.createBuiltInType<ChannelDynamicsPlugin>();
    pm.createBuiltInType<UtilityTunerPlugin>();
}

juce::File PluginHostManager::getCacheFile()
{
    return getAppDataKantusDir().getChildFile("vst3-cache.xml");
}

void PluginHostManager::startAsyncScan(std::function<void(int, bool)> onProgressOrComplete)
{
    bool expected = false;
    if (!scanning.compare_exchange_strong(expected, true, std::memory_order_acq_rel))
        return;

    if (scannerThread != nullptr) {
        scannerThread->stopThread(2000);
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
            if (!desc.isInstrument)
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
            if (desc.isInstrument)
                instruments.add(desc);
        }
    }

    std::sort(instruments.begin(), instruments.end(), [](const juce::PluginDescription& a, const juce::PluginDescription& b) {
        return a.name.compareIgnoreCase(b.name) < 0;
    });
    return instruments;
}

te::Plugin::Ptr PluginHostManager::insertVst3OnTrack(te::AudioTrack& track,
                                                     const juce::PluginDescription& description,
                                                     int insertIndex)
{
    const auto state = te::ExternalPlugin::create(engine, description);
    if (!state.isValid())
        return {};

    auto plugin = track.edit.getPluginCache().createNewPlugin(state);
    if (plugin == nullptr)
        return {};

    const int resolvedIndex = resolveInsertIndex(track, insertIndex, description.isInstrument);
    track.pluginList.insertPlugin(plugin, resolvedIndex, nullptr);

    if (!track.pluginList.contains(plugin.get()))
        return {};

    return plugin;
}

te::Plugin::Ptr PluginHostManager::insertBuiltInOnTrack(te::AudioTrack& track,
                                                        const juce::String& xmlTypeName,
                                                        int insertIndex)
{
    if (xmlTypeName.isEmpty())
        return {};

    const auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
    auto plugin = track.edit.getPluginCache().createNewPlugin(state);
    if (plugin == nullptr)
        return {};

    const int resolvedIndex = resolveInsertIndex(track, insertIndex, plugin->isSynth());
    track.pluginList.insertPlugin(plugin, resolvedIndex, nullptr);

    if (!track.pluginList.contains(plugin.get()))
        return {};

    return plugin;
}

bool PluginHostManager::openPluginEditorWindow(te::Plugin& plugin, juce::LookAndFeel* laf)
{
    const auto targetId = plugin.itemID;

    for (auto& existing : editorWindows) {
        if (existing != nullptr && existing->getPluginId() == targetId) {
            existing->setVisible(true);
            existing->toFront(true);
            return true;
        }
    }

    std::unique_ptr<juce::Component> content;
    bool resizable = true;

    if (auto customEditor = plugin.createEditor()) {
        resizable = customEditor->allowWindowResizing();
        content = std::move(customEditor);
    } else if (auto* processor = plugin.getWrappedAudioProcessor()) {
        if (processor->hasEditor() && processor->getActiveEditor() == nullptr) {
            if (auto* rawEditor = processor->createEditorAndMakeActive()) {
                resizable = rawEditor->isResizable();
                content.reset(rawEditor);
            }
        }
        if (content == nullptr) {
            content = std::make_unique<juce::GenericAudioProcessorEditor>(*processor);
            resizable = true;
        }
    }

    if (content == nullptr)
        return false;

    auto token = aliveToken;
    auto window = std::make_unique<PluginEditorWindow>(
        plugin,
        std::move(content),
        resizable,
        laf,
        [this, token = std::move(token)](te::EditItemID id) {
            if (!token->load(std::memory_order_acquire))
                return;
            removeEditorWindowForPlugin(id);
        });

    editorWindows.push_back(std::move(window));
    return true;
}

void PluginHostManager::closeAllEditorWindows()
{
    editorWindows.clear();
}

void PluginHostManager::setLowLatencyMode(te::Edit& edit, bool enabled, double maxLatencySeconds)
{
    if (!enabled) {
        restoreLowLatencyBypassedPlugins(edit);
        lowLatencyModeEnabled.store(false, std::memory_order_relaxed);
        bypassedPluginCount.store(0, std::memory_order_relaxed);
        return;
    }

    // Re-applying LLM starts from a clean restored baseline so threshold changes or new plugins are handled accurately.
    if (lowLatencyModeEnabled.load(std::memory_order_relaxed))
        restoreLowLatencyBypassedPlugins(edit);

    const double thresholdSeconds = std::max(0.0, maxLatencySeconds);
    llmBypassedPlugins.clear();

    const auto allPlugins = te::getAllPlugins(edit, false);
    for (auto* plugin : allPlugins) {
        if (plugin == nullptr || !plugin->canBeDisabled())
            continue;

        if (plugin->isEnabled() && plugin->getLatencySeconds() > thresholdSeconds) {
            llmBypassedPlugins.push_back({
                plugin->itemID,
                te::SafeSelectable<te::Edit>(&edit),
                te::SafeSelectable<te::Plugin>(plugin)
            });
            plugin->setEnabled(false);
        }
    }

    lowLatencyModeEnabled.store(true, std::memory_order_relaxed);
    bypassedPluginCount.store(static_cast<int>(llmBypassedPlugins.size()), std::memory_order_relaxed);
}

void PluginHostManager::loadCacheFromDisk()
{
    const auto cacheFile = getCacheFile();
    if (!cacheFile.existsAsFile())
        return;

    auto xml = juce::XmlDocument::parse(cacheFile);
    if (xml == nullptr)
        return;

    juce::Array<juce::PluginDescription> loaded;
    {
        const juce::ScopedLock sl(listLock);
        cachedPluginList.recreateFromXml(*xml);
        loaded = cachedPluginList.getTypes();
    }

    syncDescriptionsToEngine(loaded);
}

void PluginHostManager::saveCacheToDisk(const juce::KnownPluginList& listToSave) const
{
    const auto cacheFile = getCacheFile();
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

    if (isInstrument)
        return 0;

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

void PluginHostManager::removeEditorWindowForPlugin(te::EditItemID pluginId)
{
    auto it = std::remove_if(editorWindows.begin(), editorWindows.end(),
                             [pluginId](const std::unique_ptr<PluginEditorWindow>& w) {
                                 return w == nullptr || w->getPluginId() == pluginId;
                             });
    editorWindows.erase(it, editorWindows.end());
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
            plugin->setEnabled(true);
    }

    llmBypassedPlugins.clear();
}

} // namespace kantus
