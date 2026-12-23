#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

/** Naming a project in the Windows save window. A project is a folder named "Song.kantus". Windows'
    folder window only takes folders that exist, so a new name needs the file window. */
namespace kantus::project_files {

inline constexpr const char* extension = ".kantus";

inline constexpr int saveWindowFlags = juce::FileBrowserComponent::saveMode
                                       | juce::FileBrowserComponent::canSelectFiles;

/** The name the window starts with: a free one beside `current`, or in `folder` for a song that
    was never saved, called `wanted` when that says something. Never an existing project, because
    the window would open that folder. */
inline juce::File suggestedTarget(const juce::File& current, const juce::File& folder, const juce::String& wanted = {})
{
    const bool saved = current != juce::File{};
    const auto home = saved ? current.getParentDirectory() : folder;
    const auto asked = juce::File::createLegalFileName(wanted).trim();
    const auto name = asked.isNotEmpty() ? asked : saved ? current.getFileNameWithoutExtension() : juce::String("New Song");
    auto target = home.getChildFile(name + extension);

    for (int number = 2; target.exists(); ++number)
        target = home.getChildFile(name + " " + juce::String(number) + extension);

    return target;
}

/** What the person meant: the name with its ending, or the project they stepped into. */
inline juce::File targetFor(const juce::File& chosen)
{
    for (auto folder = chosen.getParentDirectory(); ! folder.isRoot() && folder != juce::File{};
         folder = folder.getParentDirectory())
        if (folder.hasFileExtension(extension))
            return folder;

    return chosen.hasFileExtension(extension) ? chosen
                                              : chosen.getSiblingFile(chosen.getFileName() + extension);
}

} // namespace kantus::project_files
