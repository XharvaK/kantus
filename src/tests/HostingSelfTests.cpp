#include "tests/HostingSelfTests.h"

#include "engine/CommandService.h"
#include "engine/PluginHostManager.h"
#include "ui/PluginManagerWindow.h"

#include <juce_graphics/juce_graphics.h>

#include <vector>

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

bool containsFile(const std::vector<PluginHostManager::ManagedPlugin>& entries,
                  const juce::String& path)
{
    for (const auto& entry : entries)
        if (entry.fileOrIdentifier == path)
            return true;

    return false;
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

    host.setManagedPluginHidden(broken.getFullPathName(), true);
    const auto visibleEntries = host.getManagedPlugins(false);
    const auto allEntries = host.getManagedPlugins(true);

    check("G03 hiding a plugin removes it from the visible list and keeps it in the full list",
          ! containsFile(visibleEntries, broken.getFullPathName())
              && containsFile(allEntries, broken.getFullPathName()));

    host.setManagedPluginEnabled(broken.getFullPathName(), nullptr);
    check("G03 re-enabling a plugin clears its blacklist entry and hidden state",
          ! containsFile(host.getManagedPlugins(true), broken.getFullPathName()));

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

std::vector<PluginHostManager::ManagedPlugin> makePluginManagerFixture()
{
    using ManagedPlugin = PluginHostManager::ManagedPlugin;

    std::vector<ManagedPlugin> entries;
    entries.push_back({ "a", "Studio Grand", "Kantus Tests", "Instrument",
                        "/fixture/Studio Grand.vst3", "VST3", true, true, false, {}, 64 });
    entries.push_back({ "b", "Channel EQ", "Kantus Tests", "EQ",
                        "/fixture/Channel EQ.vst3", "VST3", false, true, false, {}, 0 });
    entries.push_back({ "c", "Analog Pad", "Kantus Tests", "Instrument",
                        "/fixture/Analog Pad.vst3", "VST3", true, false, false,
                        "Crashed while scanning", 32 });
    entries.push_back({ "d", "Room Reverb", "Kantus Tests", "Reverb",
                        "/fixture/Room Reverb.vst3", "VST3", false, true, true, {},
                        PluginHostManager::kLatencyNotMeasured });
    entries.push_back({ "e", "Tape Delay", "Kantus Tests", "Delay",
                        "/fixture/Tape Delay.vst3", "VST3", false, false, false,
                        "Timed out while scanning", 128 });
    return entries;
}

void writeSnapshotIfRequested(const juce::Image& image, const juce::String& suffix)
{
    const auto base = juce::SystemStats::getEnvironmentVariable("KANTUS_HOSTING_UI_SNAPSHOT", {});

    if (base.isEmpty() || ! image.isValid())
        return;

    auto file = juce::File(base);

    if (suffix.isNotEmpty())
        file = file.getSiblingFile(file.getFileNameWithoutExtension() + suffix
                                   + file.getFileExtension());

    file.getParentDirectory().createDirectory();
    file.deleteFile();

    juce::FileOutputStream stream(file);

    if (stream.openedOk()) {
        juce::PNGImageFormat png;
        png.writeImageToStream(image, stream);
    }
}

void testPluginManagerWindow(const CheckFn& check, AudioSession& session, const juce::File& directory){
    PluginHostManager host(session.getEngine(),
                           directory.getChildFile("pm-window-cache.xml"),
                           directory.getChildFile("pm-window-settings.xml"));
    const auto entries = makePluginManagerFixture();

    NormaLookAndFeel darkLaf;
    PluginManagerWindow darkWindow(host, darkLaf);
    darkWindow.setEntriesForTest(entries);
    darkWindow.setSize(960, 600);
    const auto darkImage = darkWindow.renderPreview(960, 600);

    check("G03 the plugin manager draws five rows and their columns (rows "
              + juce::String(darkWindow.getRowCount()) + ", image "
              + juce::String(darkImage.getWidth()) + "x" + juce::String(darkImage.getHeight()) + ")",
          darkWindow.getRowCount() == 5 && darkImage.isValid()
              && darkImage.getWidth() == 960 && darkImage.getHeight() == 600
              && darkWindow.getRowText(2).contains("Crashed while scanning"));
    writeSnapshotIfRequested(darkImage, {});

    NormaLookAndFeel lightLaf;
    lightLaf.setAppearance(Appearance::light);
    PluginManagerWindow lightWindow(host, lightLaf);
    lightWindow.setEntriesForTest(entries);
    lightWindow.setSize(960, 600);
    const auto lightImage = lightWindow.renderPreview(960, 600);
    check("G03 the plugin manager paints in the light appearance", lightImage.isValid());
    writeSnapshotIfRequested(lightImage, "-light");

    NormaLookAndFeel highLaf;
    highLaf.setAppearance(Appearance::dark_high);
    PluginManagerWindow highWindow(host, highLaf);
    highWindow.setEntriesForTest(entries);
    highWindow.setSize(960, 600);
    const auto highImage = highWindow.renderPreview(960, 600);
    check("G03 the plugin manager paints in the high contrast appearance", highImage.isValid());
    writeSnapshotIfRequested(highImage, "-high");
}

// G-04: built-in plugin types are registered once per engine.
void testBuiltInRegistrationCount(const CheckFn& check, AudioSession& session)
{
    const int count = session.getBuiltInRegistrationCountAtStartupForTest();
    check("G04 registerBuiltInPluginTypes runs once per engine (measured " + juce::String(count)
              + ", want 1)",
          count == 1);
}

} // namespace

void runHostingSelfTests(AudioSession& session, const CheckFn& check)
{
    if (! check)
        return;

    const auto directory = makeHostingTestDirectory("Hosting");
    testPluginManagerList(check, session, directory);
    testPluginManagerWindow(check, session, directory);
    testBuiltInRegistrationCount(check, session);
    directory.deleteRecursively();
}

} // namespace kantus::tests
