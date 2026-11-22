#include "ui/UiSettingsFile.h"

#include "engine/UserSettingsStore.h"

namespace kantus::ui_settings {

namespace {

juce::File& storedOverride()
{
    static juce::File stored;
    return stored;
}

} // namespace

juce::File file()
{
    const auto chosen = storedOverride();
    if (chosen != juce::File{})
        return chosen;

    return UserSettingsStore::getDefaultFile();
}

void setFileOverrideForTest(const juce::File& overrideFile)
{
    storedOverride() = overrideFile;
}

} // namespace kantus::ui_settings
