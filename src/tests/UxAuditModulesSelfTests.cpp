#include "tests/UxAuditModulesSelfTests.h"

#include "engine/UserSettingsStore.h"
#include "ui/AppearanceSettings.h"
#include "ui/RecentProjects.h"
#include "ui/UiSettingsFile.h"

namespace kantus::tests {

namespace {

/** Creates one empty file of the given name inside dir and returns it. */
juce::File makeProjectFile(const juce::File& dir, const juce::String& relativePath)
{
    const auto file = dir.getChildFile(relativePath);
    file.getParentDirectory().createDirectory();
    file.replaceWithText("project");
    return file;
}

} // namespace

int runUxAuditModulesSelfTests(const std::function<void(const juce::String&, bool)>& report)
{
    int failures = 0;

    auto check = [&](const juce::String& name, bool ok) {
        report(name, ok);
        if (!ok)
            ++failures;
    };

    const auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                         .getChildFile("KantusUxAuditModules_" + juce::Uuid().toString());
    dir.createDirectory();

    // Choice names and labels.
    {
        check("UX audit modules: choice names round-trip",
              appearance_settings::choiceFromName(appearance_settings::choiceName(AppearanceChoice::system)) == AppearanceChoice::system
                  && appearance_settings::choiceFromName(appearance_settings::choiceName(AppearanceChoice::dark)) == AppearanceChoice::dark
                  && appearance_settings::choiceFromName(appearance_settings::choiceName(AppearanceChoice::light)) == AppearanceChoice::light);
        check("UX audit modules: choice names are system, dark and light",
              appearance_settings::choiceName(AppearanceChoice::system) == "system"
                  && appearance_settings::choiceName(AppearanceChoice::dark) == "dark"
                  && appearance_settings::choiceName(AppearanceChoice::light) == "light");
        check("UX audit modules: unknown choice names give System",
              appearance_settings::choiceFromName("sepia") == AppearanceChoice::system
                  && appearance_settings::choiceFromName("") == AppearanceChoice::system);
        check("UX audit modules: choice labels are System, Dark and Light",
              appearance_settings::choiceLabel(AppearanceChoice::system) == "Same as Windows"
                  && appearance_settings::choiceLabel(AppearanceChoice::dark) == "Dark"
                  && appearance_settings::choiceLabel(AppearanceChoice::light) == "Light");
    }

    // resolve() for every choice and system mode.
    {
        check("UX audit modules: resolve Dark gives dark when the system is light",
              appearance_settings::resolve(AppearanceChoice::dark, false) == Appearance::dark);
        check("UX audit modules: resolve Dark gives dark when the system is dark",
              appearance_settings::resolve(AppearanceChoice::dark, true) == Appearance::dark);
        check("UX audit modules: resolve Light gives light when the system is light",
              appearance_settings::resolve(AppearanceChoice::light, false) == Appearance::light);
        check("UX audit modules: resolve Light gives light when the system is dark",
              appearance_settings::resolve(AppearanceChoice::light, true) == Appearance::light);
        check("UX audit modules: resolve System follows a light system to light",
              appearance_settings::resolve(AppearanceChoice::system, false) == Appearance::light);
        check("UX audit modules: resolve System follows a dark system to dark",
              appearance_settings::resolve(AppearanceChoice::system, true) == Appearance::dark);
    }

    // Appearance settings file.
    {
        const auto settings = dir.getChildFile("appearance.xml");
        settings.deleteFile();

        check("UX audit modules: load on a missing file gives System",
              appearance_settings::load(settings) == AppearanceChoice::system);

        settings.replaceWithText("<KANTUS_SETTINGS version=\"1\"><Other a=\"1\"/></KANTUS_SETTINGS>");
        check("UX audit modules: save returns true for a file with a sibling section",
              appearance_settings::save(settings, AppearanceChoice::light));
        check("UX audit modules: save then load returns the saved choice",
              appearance_settings::load(settings) == AppearanceChoice::light);

        const auto sibling = UserSettingsStore::readChildCopy(settings, "Other");
        check("UX audit modules: save keeps a sibling section written before it",
              sibling != nullptr && sibling->getStringAttribute("a") == "1");

        settings.deleteFile();
    }

    // Recent projects.
    {
        const auto settings = dir.getChildFile("recent.xml");
        settings.deleteFile();
        const auto one = makeProjectFile(dir, "projects/One.kantus");
        const auto two = makeProjectFile(dir, "projects/Two.kantus");
        const auto three = makeProjectFile(dir, "projects/Three.kantus");

        recent_projects::add(settings, one);
        recent_projects::add(settings, two);
        auto list = recent_projects::add(settings, three);
        check("UX audit modules: recent list is newest first",
              list.size() == 3 && list[0] == three && list[1] == two && list[2] == one
                  && recent_projects::load(settings) == list);

        list = recent_projects::add(settings, one);
        check("UX audit modules: adding an existing project moves it to the front without duplicates",
              list.size() == 3 && list[0] == one && list[1] == three && list[2] == two);

        list = recent_projects::remove(settings, three);
        check("UX audit modules: remove drops one project and keeps the rest in order",
              list.size() == 2 && list[0] == one && list[1] == two
                  && recent_projects::load(settings) == list);

        check("UX audit modules: Save As and Open start in the newest project's folder",
              recent_projects::projectsFolder(settings) == one.getParentDirectory());

        check("UX audit modules: clear empties the recent list",
              recent_projects::clear(settings) && recent_projects::load(settings).isEmpty());
        check("UX audit modules: with no recent project Save As starts in Documents",
              recent_projects::projectsFolder(settings)
                  == juce::File::getSpecialLocation(juce::File::userDocumentsDirectory));
        settings.deleteFile();
    }

    // The list is capped at kMaxRecentProjects.
    {
        const auto settings = dir.getChildFile("recent_cap.xml");
        settings.deleteFile();

        juce::File newest;
        for (int i = 1; i <= 12; ++i) {
            newest = makeProjectFile(dir, "cap/Project" + juce::String(i) + ".kantus");
            recent_projects::add(settings, newest);
        }

        const auto list = recent_projects::load(settings);
        check("UX audit modules: adding 12 projects keeps 10",
              recent_projects::kMaxRecentProjects == 10 && list.size() == 10);
        check("UX audit modules: the capped list still starts with the newest project",
              !list.isEmpty() && list[0] == newest);
        settings.deleteFile();
    }

    // A project deleted from disk disappears on load.
    {
        const auto settings = dir.getChildFile("recent_deleted.xml");
        settings.deleteFile();
        const auto keep = makeProjectFile(dir, "gone/Keep.kantus");
        const auto gone = makeProjectFile(dir, "gone/Gone.kantus");

        recent_projects::add(settings, keep);
        recent_projects::add(settings, gone);
        gone.deleteFile();

        const auto list = recent_projects::load(settings);
        check("UX audit modules: a deleted project disappears from the recent list on load",
              list.size() == 1 && list[0] == keep);
        settings.deleteFile();
    }

    // Menu labels.
    {
        const auto songA = makeProjectFile(dir, "labels/A/Song.kantus");
        const auto songB = makeProjectFile(dir, "labels/B/Song.kantus");
        const auto unique = makeProjectFile(dir, "labels/C/Unique.kantus");

        const auto labels = recent_projects::menuLabels({ songA, songB, unique });
        check("UX audit modules: menu labels disambiguate two songs with the same name by folder",
              labels.size() == 3 && labels[0] == "Song (A)" && labels[1] == "Song (B)");
        check("UX audit modules: menu labels leave a unique name alone",
              labels.size() == 3 && labels[2] == "Unique");
    }

    // The settings file override.
    {
        const auto override = dir.getChildFile("override.xml");
        ui_settings::setFileOverrideForTest(override);
        check("UX audit modules: ui_settings::file returns the override while it is set",
              ui_settings::file() == override);

        override.deleteFile();
        check("UX audit modules: saveUserChoice and loadUserChoice use the override file",
              appearance_settings::saveUserChoice(AppearanceChoice::dark)
                  && appearance_settings::loadUserChoice() == AppearanceChoice::dark);

        ui_settings::setFileOverrideForTest(juce::File{});
        check("UX audit modules: ui_settings::file returns the default after the override is reset",
              ui_settings::file() == UserSettingsStore::getDefaultFile());
        override.deleteFile();
    }

    dir.deleteRecursively();
    check("UX audit modules: the temporary test folder is removed",
          !dir.exists());

    return failures;
}

} // namespace kantus::tests
