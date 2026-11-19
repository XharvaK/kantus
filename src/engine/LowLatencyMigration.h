#pragma once

#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {

namespace te = tracktion;

/** One-time migration model for projects saved while Low Latency Mode was on.
    Older Kantus builds wrote the plugin "enabled" property through the edit undo
    manager, so those projects can contain plugins that look deliberately bypassed.
    This model finds them once (guarded by the kantusLowLatencyFixVersion project
    property) and re-enables them as one undoable step. */
class LowLatencyMigration {
public:
    static constexpr int currentVersion = 1;

    struct Notice {
        std::vector<te::EditItemID> pluginIds;
        juce::StringArray pluginNames;

        bool shouldShow() const noexcept { return !pluginIds.empty(); }
    };

    /** Returns the project property that records that the one-time fix has run. */
    static const juce::Identifier& getVersionProperty();

    /** Reads the stored fix version, or 0 when the project predates the fix. */
    static int getFixVersion(const te::Edit& edit);

    /** Writes the current fix version without touching the undo history. */
    static void markFixed(te::Edit& edit);

    /** Finds every disabled, disable-able plugin that the old Low Latency Mode could
        have bypassed. Returns an empty notice when the project is already marked fixed. */
    static Notice scan(te::Edit& edit);

    /** Re-enables every plugin in the notice as one undo transaction.
        Returns false when nothing changed. */
    static bool reEnableAll(te::Edit& edit, const Notice& notice);
};

} // namespace kantus
