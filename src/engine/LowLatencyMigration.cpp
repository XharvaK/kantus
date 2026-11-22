#include "engine/LowLatencyMigration.h"
#include "engine/UndoScope.h"

namespace kantus {

const juce::Identifier& LowLatencyMigration::getVersionProperty()
{
    static const juce::Identifier property("kantusLowLatencyFixVersion");
    return property;
}

int LowLatencyMigration::getFixVersion(const te::Edit& edit)
{
    return static_cast<int>(edit.state.getProperty(getVersionProperty(), 0));
}

void LowLatencyMigration::markFixed(te::Edit& edit)
{
    if (getFixVersion(edit) == currentVersion)
        return;

    // A project property is document state, but the one-time notice itself must
    // not create an undo step. The save that carries this property is the commit.
    edit.state.setProperty(getVersionProperty(), currentVersion, nullptr);
}

LowLatencyMigration::Notice LowLatencyMigration::scan(te::Edit& edit)
{
    Notice notice;
    if (getFixVersion(edit) >= currentVersion)
        return notice;

    for (auto* plugin : te::getAllPlugins(edit, false)) {
        if (plugin == nullptr || !plugin->canBeDisabled() || plugin->isEnabled())
            continue;

        notice.pluginIds.push_back(plugin->itemID);
        notice.pluginNames.add(plugin->getDisplayName());
    }

    return notice;
}

bool LowLatencyMigration::reEnableAll(te::Edit& edit, const Notice& notice)
{
    if (!notice.shouldShow())
        return false;

    auto& um = edit.getUndoManager();
    undo::beginTransaction(edit, "Re-enable Plugins");

    bool changed = false;
    for (const auto& id : notice.pluginIds) {
        auto plugin = te::findPluginForID(edit, id);
        if (plugin == nullptr || plugin->isEnabled())
            continue;

        plugin->state.setProperty(te::IDs::enabled, true, &um);
        changed = true;
    }

    return changed;
}

} // namespace kantus
