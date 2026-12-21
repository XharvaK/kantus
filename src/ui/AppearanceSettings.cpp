#include "ui/AppearanceSettings.h"

#include "engine/UserSettingsStore.h"
#include "ui/UiSettingsFile.h"

namespace kantus {

namespace {

constexpr const char* kSectionTag = "Appearance";
constexpr const char* kChoiceAttribute = "choice";

} // namespace

namespace appearance_settings {

juce::String choiceName(AppearanceChoice choice)
{
    switch (choice) {
        case AppearanceChoice::dark:
            return "dark";
        case AppearanceChoice::light:
            return "light";
        case AppearanceChoice::system:
            break;
    }
    return "system";
}

AppearanceChoice choiceFromName(const juce::String& name) noexcept
{
    if (name == "dark")
        return AppearanceChoice::dark;
    if (name == "light")
        return AppearanceChoice::light;
    return AppearanceChoice::system;
}

juce::String choiceLabel(AppearanceChoice choice)
{
    switch (choice) {
        case AppearanceChoice::dark:
            return "Dark";
        case AppearanceChoice::light:
            return "Light";
        case AppearanceChoice::system:
            break;
    }
    return "Same as Windows";
}

Appearance resolve(AppearanceChoice choice, bool systemIsDark) noexcept
{
    switch (choice) {
        case AppearanceChoice::dark:
            return Appearance::dark;
        case AppearanceChoice::light:
            return Appearance::light;
        case AppearanceChoice::system:
            break;
    }
    return systemIsDark ? Appearance::dark : Appearance::light;
}

bool isSystemDark()
{
    return juce::Desktop::getInstance().isDarkModeActive();
}

AppearanceChoice load(const juce::File& settingsFile)
{
    const auto section = UserSettingsStore::readChildCopy(settingsFile, kSectionTag);
    if (section == nullptr)
        return AppearanceChoice::system;

    return choiceFromName(section->getStringAttribute(kChoiceAttribute));
}

bool save(const juce::File& settingsFile, AppearanceChoice choice)
{
    return UserSettingsStore::updateChild(settingsFile, kSectionTag, [choice](juce::XmlElement& section) {
        section.setAttribute(kChoiceAttribute, choiceName(choice));
    });
}

AppearanceChoice loadUserChoice()
{
    return load(ui_settings::file());
}

bool saveUserChoice(AppearanceChoice choice)
{
    return save(ui_settings::file(), choice);
}

} // namespace appearance_settings
} // namespace kantus
