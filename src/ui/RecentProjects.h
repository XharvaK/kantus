#pragma once

#include <juce_core/juce_core.h>

namespace kantus::recent_projects {

/** File > Open Recent lists at most this many projects, newest first. */
constexpr int kMaxRecentProjects = 10;

/**
 * Reads <RecentProjects><Project path="..."/>...</RecentProjects> from the settings
 * file, newest first. Paths that no longer exist on disk are left out.
 */
juce::Array<juce::File> load(const juce::File& settingsFile);
/** Writes the list (capped at kMaxRecentProjects), keeping every other section. */
bool save(const juce::File& settingsFile, const juce::Array<juce::File>& projects);

/** Moves project to the front, drops duplicates, caps the list and saves it. Returns the new list. */
juce::Array<juce::File> add(const juce::File& settingsFile, const juce::File& project);
/** Removes project and saves. Returns the new list. */
juce::Array<juce::File> remove(const juce::File& settingsFile, const juce::File& project);
/** Empties the list (Clear Menu). */
bool clear(const juce::File& settingsFile);

/** Where Save As and Open start: the folder that holds the newest recent project, or the
    user's Documents folder when there is none. */
juce::File projectsFolder(const juce::File& settingsFile);

/**
 * Menu text for each project: the file name without its extension. When two
 * entries share a name, both also show their parent folder, as "Song (Demos)".
 */
juce::StringArray menuLabels(const juce::Array<juce::File>& projects);

} // namespace kantus::recent_projects
