#pragma once

#include <juce_core/juce_core.h>

#include <functional>
#include <memory>

namespace kantus {

/** Shared atomic store for %APPDATA%/Kantus/kantus-settings.xml preserving sibling sections.

    It used to be settings.xml, which on Windows is the same file as Tracktion's own Settings.xml
    (file names ignore case): each side's save replaced the other's, so the saved audio device,
    autosave and plugin window settings kept vanishing. */
class UserSettingsStore final {
public:
    UserSettingsStore() = delete;

    static juce::File getDefaultFile();
    /** Copies a Kantus settings file left at the old name to the new one, once: only when the
        new file does not exist and the old one still holds Kantus settings (not Tracktion's). */
    static bool migrateLegacyFile(const juce::File& legacyFile, const juce::File& targetFile);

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
