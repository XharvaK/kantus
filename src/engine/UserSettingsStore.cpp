#include "engine/UserSettingsStore.h"

#include "engine/SessionSafety.h"

#include <mutex>

namespace kantus {

namespace {

std::mutex& settingsFileMutex()
{
    static std::mutex m;
    return m;
}

constexpr const char* kRootTag = "KANTUS_SETTINGS";

std::unique_ptr<juce::XmlElement> createEmptyRoot()
{
    auto root = std::make_unique<juce::XmlElement>(kRootTag);
    root->setAttribute("version", 1);
    return root;
}

} // namespace

juce::File UserSettingsStore::getDefaultFile()
{
    const auto folder = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                            .getChildFile("Kantus");
    const auto file = folder.getChildFile("kantus-settings.xml");

    static std::once_flag migrated;
    std::call_once(migrated, [&] { migrateLegacyFile(folder.getChildFile("settings.xml"), file); });
    return file;
}

bool UserSettingsStore::migrateLegacyFile(const juce::File& legacyFile, const juce::File& targetFile)
{
    if (targetFile == juce::File{} || targetFile.existsAsFile() || ! legacyFile.existsAsFile())
        return false;

    // The old name is shared with Tracktion's Settings.xml; only a Kantus root is ours to copy.
    auto parsed = juce::XmlDocument::parse(legacyFile);
    if (parsed == nullptr || parsed->getTagName() != kRootTag)
        return false;

    return saveRoot(targetFile, *parsed);
}

std::unique_ptr<juce::XmlElement> UserSettingsStore::loadRoot(const juce::File& file)
{
    const std::lock_guard<std::mutex> lock(settingsFileMutex());
    if (file == juce::File{} || !file.existsAsFile())
        return createEmptyRoot();

    auto parsed = juce::XmlDocument::parse(file);
    if (parsed == nullptr || parsed->getTagName() != kRootTag)
        return createEmptyRoot();

    return parsed;
}

bool UserSettingsStore::saveRoot(const juce::File& file, const juce::XmlElement& root)
{
    const std::lock_guard<std::mutex> lock(settingsFileMutex());
    return SessionSafety::writeXmlAtomically(file, root);
}

bool UserSettingsStore::updateChild(const juce::File& file,
                                    const juce::String& tagName,
                                    const std::function<void(juce::XmlElement&)>& updater)
{
    if (file == juce::File{} || tagName.isEmpty() || !updater)
        return false;

    const std::lock_guard<std::mutex> lock(settingsFileMutex());
    auto parsed = (file.existsAsFile() ? juce::XmlDocument::parse(file) : nullptr);
    auto root = (parsed != nullptr && parsed->getTagName() == kRootTag) ? std::move(parsed) : createEmptyRoot();
    if (root == nullptr)
        return false;

    auto* child = root->getChildByName(tagName);
    if (child == nullptr)
        child = root->createNewChildElement(tagName);

    updater(*child);
    return SessionSafety::writeXmlAtomically(file, *root);
}

std::unique_ptr<juce::XmlElement> UserSettingsStore::readChildCopy(const juce::File& file,
                                                                   const juce::String& tagName)
{
    if (file == juce::File{} || tagName.isEmpty() || !file.existsAsFile())
        return nullptr;

    auto root = loadRoot(file);
    if (root == nullptr)
        return nullptr;

    if (const auto* child = root->getChildByName(tagName))
        return std::make_unique<juce::XmlElement>(*child);

    return nullptr;
}

bool UserSettingsStore::removeChild(const juce::File& file, const juce::String& tagName)
{
    if (file == juce::File{} || tagName.isEmpty() || !file.existsAsFile())
        return true;

    const std::lock_guard<std::mutex> lock(settingsFileMutex());
    auto parsed = juce::XmlDocument::parse(file);
    auto root = (parsed != nullptr && parsed->getTagName() == kRootTag) ? std::move(parsed) : createEmptyRoot();
    if (root == nullptr)
        return false;

    while (auto* child = root->getChildByName(tagName))
        root->removeChildElement(child, true);

    return SessionSafety::writeXmlAtomically(file, *root);
}

} // namespace kantus
