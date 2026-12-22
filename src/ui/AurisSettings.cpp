#include "ui/AurisSettings.h"

#include "engine/UserSettingsStore.h"

namespace kantus::auris_settings {

namespace {

constexpr const char* kSectionTag = "Auris";
constexpr const char* kMayChangeAttribute = "mayChange";

} // namespace

bool mayChange(const juce::File& settingsFile)
{
    const auto section = UserSettingsStore::readChildCopy(settingsFile, kSectionTag);
    return section == nullptr || section->getBoolAttribute(kMayChangeAttribute, true);
}

bool setMayChange(const juce::File& settingsFile, bool shouldAllow)
{
    return UserSettingsStore::updateChild(settingsFile, kSectionTag, [shouldAllow](juce::XmlElement& section) {
        section.setAttribute(kMayChangeAttribute, shouldAllow);
    });
}

} // namespace kantus::auris_settings
