#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <functional>
#include <memory>
#include <vector>

namespace kantus {

namespace te = tracktion;

/** Manages Kantus built-in DSP registration, async VST3 scanning + XML cache, editor windows, and Low Latency Mode. */
class PluginHostManager final {
public:
    explicit PluginHostManager(te::Engine& eng);
    ~PluginHostManager();

    PluginHostManager(const PluginHostManager&) = delete;
    PluginHostManager& operator=(const PluginHostManager&) = delete;

    /** Registers ChannelEqPlugin, ChannelDynamicsPlugin, and UtilityTunerPlugin with Tracktion Engine. */
    static void registerBuiltInPluginTypes(te::Engine& eng);

    /** Returns the persistent VST3 XML cache location (userAppData/Kantus/vst3-cache.xml). */
    static juce::File getCacheFile();

    /** Starts an asynchronous background VST3 scan. Callback receives (numFound, isComplete) on the message thread. */
    void startAsyncScan(std::function<void(int, bool)> onProgressOrComplete = {});

    /** Cancels any active background VST3 scan and waits briefly for thread exit. */
    void cancelScan();

    /** Returns true while the background VST3 scanner thread is running. */
    bool isScanning() const noexcept { return scanning.load(std::memory_order_acquire); }

    /** Thread-safe list of cached/scanned VST3 audio effect descriptions. */
    juce::Array<juce::PluginDescription> getAvailableEffects() const;

    /** Thread-safe list of cached/scanned VST3 instrument descriptions. */
    juce::Array<juce::PluginDescription> getAvailableInstruments() const;

    /** Inserts a VST3 plugin on the track. insertIndex == -1 places instruments at slot 0 and FX pre-fader. */
    te::Plugin::Ptr insertVst3OnTrack(te::AudioTrack& track,
                                      const juce::PluginDescription& description,
                                      int insertIndex = -1);

    /** Inserts a registered built-in plugin by xmlTypeName. insertIndex == -1 places it pre-fader. */
    te::Plugin::Ptr insertBuiltInOnTrack(te::AudioTrack& track,
                                         const juce::String& xmlTypeName,
                                         int insertIndex = -1);

    /** Opens or focuses a floating editor window for a hosted plugin (e.g. VST3 or custom EditorComponent). */
    bool openPluginEditorWindow(te::Plugin& plugin, juce::LookAndFeel* laf = nullptr);

    /** Closes and destroys all open hosted plugin editor windows. */
    void closeAllEditorWindows();

    /** Enables or disables Low Latency Mode, temporarily bypassing plugins whose latency exceeds maxLatencySeconds. */
    void setLowLatencyMode(te::Edit& edit, bool enabled, double maxLatencySeconds = 0.005);

    bool isLowLatencyModeEnabled() const noexcept { return lowLatencyModeEnabled.load(std::memory_order_relaxed); }
    int getBypassedPluginCount() const noexcept { return bypassedPluginCount.load(std::memory_order_relaxed); }

private:
    class ScannerThread;
    class PluginEditorWindow;

    struct BypassedPluginEntry {
        te::EditItemID pluginId;
        te::SafeSelectable<te::Edit> editRef;
        te::SafeSelectable<te::Plugin> pluginRef;
    };

    void loadCacheFromDisk();
    void saveCacheToDisk(const juce::KnownPluginList& listToSave) const;
    void syncDescriptionsToEngine(const juce::Array<juce::PluginDescription>& descriptions);
    int resolveInsertIndex(te::AudioTrack& track, int requestedIndex, bool isInstrument) const;
    void removeEditorWindowForPlugin(te::EditItemID pluginId);
    void restoreLowLatencyBypassedPlugins(te::Edit& edit);

    te::Engine& engine;

    mutable juce::CriticalSection listLock;
    juce::KnownPluginList cachedPluginList;

    std::atomic<bool> scanning { false };
    std::shared_ptr<std::atomic<bool>> aliveToken { std::make_shared<std::atomic<bool>>(true) };
    std::unique_ptr<ScannerThread> scannerThread;

    std::vector<std::unique_ptr<PluginEditorWindow>> editorWindows;

    std::atomic<bool> lowLatencyModeEnabled { false };
    std::atomic<int> bypassedPluginCount { 0 };
    std::vector<BypassedPluginEntry> llmBypassedPlugins;
};

} // namespace kantus
