#pragma once

#include <juce_core/juce_core.h>

namespace kantus::ui_settings {

/**
 * The settings file that user interface preferences (appearance, recent projects)
 * read and write. It is UserSettingsStore::getDefaultFile() unless a self-test set
 * an override, so tests never touch the user's real settings.
 */
juce::File file();

/** Points file() at another file. Pass juce::File() to go back to the default. */
void setFileOverrideForTest(const juce::File& overrideFile);

} // namespace kantus::ui_settings
