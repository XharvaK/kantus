#include "engine/LowLatencyMigration.h"

namespace kantus {

const juce::Identifier& LowLatencyMigration::getVersionProperty()
{
    static const juce::Identifier property("kantusLowLatencyFixVersion");
    return property;
}

int LowLatencyMigration::getFixVersion(const te::Edit& edit)
{
    juce::ignoreUnused(edit);
    return 0;
}

void LowLatencyMigration::markFixed(te::Edit& edit)
{
    juce::ignoreUnused(edit);
}

LowLatencyMigration::Notice LowLatencyMigration::scan(te::Edit& edit)
{
    juce::ignoreUnused(edit);
    return {};
}

bool LowLatencyMigration::reEnableAll(te::Edit& edit, const Notice& notice)
{
    juce::ignoreUnused(edit, notice);
    return false;
}

} // namespace kantus
