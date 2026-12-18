#include "ui/RecentProjects.h"

#include "engine/UserSettingsStore.h"

namespace kantus::recent_projects {

namespace {

constexpr const char* kSectionTag = "RecentProjects";
constexpr const char* kProjectTag = "Project";
constexpr const char* kPathAttribute = "path";

void capToLimit(juce::Array<juce::File>& projects)
{
    while (projects.size() > kMaxRecentProjects)
        projects.removeLast();
}

} // namespace

juce::Array<juce::File> load(const juce::File& settingsFile)
{
    juce::Array<juce::File> projects;

    const auto section = UserSettingsStore::readChildCopy(settingsFile, kSectionTag);
    if (section == nullptr)
        return projects;

    for (auto* entry = section->getFirstChildElement(); entry != nullptr; entry = entry->getNextElement()) {
        if (!entry->hasTagName(kProjectTag))
            continue;

        const juce::File project(entry->getStringAttribute(kPathAttribute));
        if (project == juce::File{} || !project.exists() || projects.contains(project))
            continue;

        projects.add(project);
        if (projects.size() >= kMaxRecentProjects)
            break;
    }

    return projects;
}

bool save(const juce::File& settingsFile, const juce::Array<juce::File>& projects)
{
    juce::Array<juce::File> capped = projects;
    capToLimit(capped);

    return UserSettingsStore::updateChild(settingsFile, kSectionTag, [&capped](juce::XmlElement& section) {
        section.deleteAllChildElements();
        for (const auto& project : capped)
            section.createNewChildElement(kProjectTag)->setAttribute(kPathAttribute, project.getFullPathName());
    });
}

juce::Array<juce::File> add(const juce::File& settingsFile, const juce::File& project)
{
    auto projects = load(settingsFile);
    projects.removeAllInstancesOf(project);
    projects.insert(0, project);
    capToLimit(projects);

    save(settingsFile, projects);
    return projects;
}

juce::Array<juce::File> remove(const juce::File& settingsFile, const juce::File& project)
{
    auto projects = load(settingsFile);
    projects.removeAllInstancesOf(project);

    save(settingsFile, projects);
    return projects;
}

bool clear(const juce::File& settingsFile)
{
    return save(settingsFile, {});
}

juce::File projectsFolder(const juce::File& settingsFile)
{
    for (const auto& project : load(settingsFile)) {
        const auto folder = project.getParentDirectory();
        if (folder.isDirectory())
            return folder;
    }

    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
}

juce::StringArray menuLabels(const juce::Array<juce::File>& projects)
{
    juce::StringArray labels;

    for (const auto& project : projects) {
        const auto name = project.getFileNameWithoutExtension();

        int sameName = 0;
        for (const auto& other : projects) {
            if (other.getFileNameWithoutExtension().equalsIgnoreCase(name))
                ++sameName;
        }

        if (sameName < 2) {
            labels.add(name);
            continue;
        }

        const auto parent = project.getParentDirectory();
        const auto folder = parent.getFileName().isNotEmpty() ? parent.getFileName() : parent.getFullPathName();
        labels.add(name + " (" + folder + ")");
    }

    return labels;
}

} // namespace kantus::recent_projects
