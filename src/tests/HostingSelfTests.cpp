#include "tests/HostingSelfTests.h"

#include "engine/CommandService.h"
#include "engine/PluginHostManager.h"

namespace kantus::tests {

namespace {

juce::File makeHostingTestDirectory(const juce::String& label)
{
    const auto directory = juce::File::getSpecialLocation(juce::File::tempDirectory)
                               .getChildFile("KantusHostingSelfTest_" + label + "_"
                                             + juce::String(juce::Time::currentTimeMillis()));
    directory.createDirectory();
    return directory;
}

// G-03: a blacklisted plugin is listed as disabled with the reason it was refused.
void testPluginManagerList(const CheckFn& check, AudioSession& session, const juce::File& directory)
{
    PluginHostManager host(session.getEngine(),
                           directory.getChildFile("pm-cache.xml"),
                           directory.getChildFile("pm-settings.xml"));

    const auto broken = directory.getChildFile("Broken Plugin.vst3");
    broken.replaceWithText("not a plugin");
    host.blacklistPluginFile(broken);

    const auto entries = host.getManagedPlugins(true);
    bool found = false;
    PluginHostManager::ManagedPlugin entry;

    for (const auto& candidate : entries) {
        if (candidate.fileOrIdentifier == broken.getFullPathName()) {
            found = true;
            entry = candidate;
            break;
        }
    }

    check("G03 a blacklisted plugin appears disabled with a reason (found: "
              + juce::String(found ? "yes" : "no") + ", enabled: "
              + juce::String(entry.enabled ? "yes" : "no") + ", reason: '"
              + entry.disabledReason + "')",
          found && ! entry.enabled && entry.disabledReason.isNotEmpty());

    bool hasList = false;
    bool hasEnable = false;
    bool hasRescan = false;

    for (const auto& spec : CommandService::specs()) {
        hasList = hasList || spec.id == "plugin.list";
        hasEnable = hasEnable || spec.id == "plugin.enable";
        hasRescan = hasRescan || spec.id == "plugin.rescan";
    }

    check("G03 plugin.list, plugin.enable and plugin.rescan are registered",
          hasList && hasEnable && hasRescan);
}

} // namespace

void runHostingSelfTests(AudioSession& session, const CheckFn& check)
{
    if (! check)
        return;

    const auto directory = makeHostingTestDirectory("Hosting");
    testPluginManagerList(check, session, directory);
    directory.deleteRecursively();
}

} // namespace kantus::tests
