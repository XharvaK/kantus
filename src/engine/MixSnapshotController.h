#pragma once

#include <tracktion_engine/tracktion_engine.h>

#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    Named mix snapshots with click-free, loudness-matched A/B recall.

    Snapshots live under KANTUS_MIX_SNAPSHOTS on the Edit state: track volume,
    pan, trim, mute and solo, plugin enabled state and every automatable plugin
    parameter, plus an optional cached integrated LUFS value. Recall is one undo
    transaction. A/B matching offsets the master Trim by the measured loudness
    delta, so comparing two mixes never jumps level.
*/
class MixSnapshotController final {
public:
    struct SnapshotInfo {
        juce::String name;
        bool hasLufs = false;
        double lufs = 0.0;
    };

    explicit MixSnapshotController(te::Edit& editToUse);

    bool save(const juce::String& name, std::optional<double> lufs = std::nullopt);
    /** False when the mix has been changed since it was saved under this name or called back. */
    bool isAsSaved(const juce::String& name) const;
    bool recall(const juce::String& name);
    bool remove(const juce::String& name);
    bool rename(const juce::String& from, const juce::String& to);
    std::vector<SnapshotInfo> list() const;
    bool has(const juce::String& name) const;

    /** Recalls name, then offsets master Trim by referenceLufs - targetLufs. */
    bool recallWithLoudnessMatch(const juce::String& name, const juce::String& reference);

    /** Switches to the other snapshot of an A/B pair. */
    bool toggleAb(const juce::String& snapshotA, const juce::String& snapshotB, bool loudnessMatch);

    juce::String getActiveName() const;

    static const juce::Identifier& snapshotsNode();

private:
    std::vector<juce::ValueTree> captureMix() const;
    bool applySnapshot(const juce::ValueTree& snapshot, float loudnessOffsetDb = 0.0f);
    const juce::ValueTree findSnapshot(const juce::String& name) const;
    juce::ValueTree findOrCreateSnapshot(const juce::String& name, juce::UndoManager* um);
    std::optional<double> getSnapshotLufs(const juce::String& name) const;

    te::Edit& edit;
};

} // namespace kantus
