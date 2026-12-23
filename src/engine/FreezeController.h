#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>
#include <memory>

namespace kantus {

namespace te = tracktion;

/** Renders a track to audio and plays that render instead of the live clips and plugins.

    The original clips are muted and the original plugins bypassed, all in one undo
    step. A stale check catches tempo and plugin list changes after a freeze.
*/
class FreezeController final {
public:
    struct State {
        bool frozen = false;
        bool preFader = true;
        bool sourceOnly = false;
        juce::File file;
        double startBeat = 0.0;
        double lengthBeats = 0.0;
        juce::int64 sourceHash = 0;
        te::EditItemID frozenClipId;

        juce::String getFile() const { return file.getFullPathName(); }
    };

    explicit FreezeController(te::Edit& editToUse);
    ~FreezeController();

    /** While a track is frozen its fader and sends are off in the song's data. A copy of the song made
        meanwhile, such as an autosave, gets them back on with this. */
    static void switchOnAfterFreezing(juce::ValueTree node);

    static bool isFrozen(const te::AudioTrack&);
    static State getState(const te::AudioTrack&);

    /** Renders and applies the freeze on the calling thread. Use a worker thread from the UI. */
    bool freezeTrack(te::AudioTrack&, bool preFader = true, bool sourceOnly = false,
                     juce::String* error = nullptr);
    bool unfreezeTrack(te::AudioTrack&);

    bool isStale(const te::AudioTrack&) const;
    /** Hash of everything that shapes the frozen audio. `preFader` skips the fader and the
        level meter, which sit after the pre-fader point; `flushPluginState` writes the live
        parameter and chunk state into the plugin trees first (message thread only). */
    static juce::int64 computeSourceHash(te::Edit&, const te::AudioTrack&,
                                         bool preFader = true, bool flushPluginState = false);

    /** Runs freezeTrack on a background thread. The callback runs on the message thread. */
    bool freezeAsync(te::AudioTrack&, bool preFader, bool sourceOnly,
                     std::function<void(bool, juce::String)> callback = {});
    void cancelFreeze();
    bool isRunning() const noexcept;
    float getProgress() const noexcept;

    static juce::File getFreezeFolder();
    static void cleanOrphanedFiles(te::Edit&, const juce::File& folderOverride = {});

private:
    struct Work;
    void applyFrozenState(te::AudioTrack&, const State&);

    te::Edit& edit;
    std::unique_ptr<Work> work;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FreezeController)
};

} // namespace kantus
