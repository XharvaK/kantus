#include "ui/AurisSettings.h"

#include "engine/UserSettingsStore.h"

namespace kantus::auris_settings {

namespace {

constexpr const char* kSectionTag = "Auris";
constexpr const char* kMayChangeAttribute = "mayChange";
constexpr const char* kSuggestsNextAttribute = "suggestsNext";

bool isOn(const juce::File& settingsFile, const char* attribute)
{
    const auto section = UserSettingsStore::readChildCopy(settingsFile, kSectionTag);
    return section == nullptr || section->getBoolAttribute(attribute, true);
}

bool set(const juce::File& settingsFile, const char* attribute, bool value)
{
    return UserSettingsStore::updateChild(settingsFile, kSectionTag, [attribute, value](juce::XmlElement& section) {
        section.setAttribute(attribute, value);
    });
}

} // namespace

bool mayChange(const juce::File& settingsFile)
{
    return isOn(settingsFile, kMayChangeAttribute);
}

bool setMayChange(const juce::File& settingsFile, bool shouldAllow)
{
    return set(settingsFile, kMayChangeAttribute, shouldAllow);
}

bool suggestsNext(const juce::File& settingsFile)
{
    return isOn(settingsFile, kSuggestsNextAttribute);
}

bool setSuggestsNext(const juce::File& settingsFile, bool shouldSuggest)
{
    return set(settingsFile, kSuggestsNextAttribute, shouldSuggest);
}

} // namespace kantus::auris_settings
