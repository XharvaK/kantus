#include "engine/UserSettingsStore.h"

#include "engine/SessionSafety.h"

namespace kantus {

namespace {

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
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("Kantus")
        .getChildFile("settings.xml");
}

std::unique_ptr<juce::XmlElement> UserSettingsStore::loadRoot(const juce::File& file)
{
    if (file == juce::File{} || !file.existsAsFile())
        return createEmptyRoot();

    auto parsed = juce::XmlDocument::parse(file);
    if (parsed == nullptr || parsed->getTagName() != kRootTag)
        return createEmptyRoot();

    return parsed;
}

bool UserSettingsStore::saveRoot(const juce::File& file, const juce::XmlElement& root)
{
    return SessionSafety::writeXmlAtomically(file, root);
}

bool UserSettingsStore::updateChild(const juce::File& file,
                                    const juce::String& tagName,
                                    const std::function<void(juce::XmlElement&)>& updater)
{
    if (file == juce::File{} || tagName.isEmpty() || !updater)
        return false;

    auto root = loadRoot(file);
    if (root == nullptr)
        return false;

    auto* child = root->getChildByName(tagName);
    if (child == nullptr)
        child = root->createNewChildElement(tagName);

    updater(*child);
    return saveRoot(file, *root);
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

    auto root = loadRoot(file);
    if (root == nullptr)
        return false;

    while (auto* child = root->getChildByName(tagName))
        root->removeChildElement(child, true);

    return saveRoot(file, *root);
}

} // namespace kantus
