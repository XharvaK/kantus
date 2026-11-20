#pragma once

#include <juce_core/juce_core.h>

#include <functional>
#include <memory>

namespace kantus {

/** Shared atomic store for %APPDATA%/Kantus/settings.xml preserving sibling sections. */
class UserSettingsStore final {
public:
    UserSettingsStore() = delete;

    static juce::File getDefaultFile();

    static std::unique_ptr<juce::XmlElement> loadRoot(const juce::File& file);
    static bool saveRoot(const juce::File& file, const juce::XmlElement& root);

    static bool updateChild(const juce::File& file,
                            const juce::String& tagName,
                            const std::function<void(juce::XmlElement&)>& updater);
    static std::unique_ptr<juce::XmlElement> readChildCopy(const juce::File& file,
                                                           const juce::String& tagName);
    static bool removeChild(const juce::File& file, const juce::String& tagName);
};

} // namespace kantus
