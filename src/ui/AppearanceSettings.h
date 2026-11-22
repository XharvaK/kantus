#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_core/juce_core.h>

namespace kantus {

/** What the user picked in View > Appearance. System follows the Windows app mode. */
enum class AppearanceChoice {
    system,
    dark,
    light
};

namespace appearance_settings {

/** Stable names stored in the settings file: "system", "dark", "light". */
juce::String choiceName(AppearanceChoice choice);
/** Unknown or empty names give AppearanceChoice::system. */
AppearanceChoice choiceFromName(const juce::String& name) noexcept;
/** Menu text: "System", "Dark", "Light". */
juce::String choiceLabel(AppearanceChoice choice);

/** Dark gives Appearance::dark, Light gives Appearance::light, System follows systemIsDark. */
Appearance resolve(AppearanceChoice choice, bool systemIsDark) noexcept;
/** The Windows app mode through juce::Desktop::isDarkModeActive(). */
bool isSystemDark();

/** Reads <Appearance choice="..."/> from the settings file. System when it is missing. */
AppearanceChoice load(const juce::File& settingsFile);
/** Writes <Appearance choice="..."/>, keeping every other section of the file. */
bool save(const juce::File& settingsFile, AppearanceChoice choice);

/** load() and save() on ui_settings::file(). */
AppearanceChoice loadUserChoice();
bool saveUserChoice(AppearanceChoice choice);

} // namespace appearance_settings
} // namespace kantus
