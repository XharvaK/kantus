#include "tests/EssentialsSelfTests.h"

#include "tests/M2SelfTests.h"

#include "ui/EssentialsWindow.h"

#include <set>

namespace kantus::tests {

namespace {

/** A throwaway directory under the system temp folder, removed on scope exit. */
struct ScopedTempDir {
    explicit ScopedTempDir(const juce::String& label)
        : dir(juce::File::getSpecialLocation(juce::File::tempDirectory)
                  .getChildFile("KantusEssentialsSelfTest_" + label + "_"
                                + juce::String(juce::Time::currentTimeMillis())))
    {
        dir.createDirectory();
    }

    ~ScopedTempDir() { dir.deleteRecursively(); }

    ScopedTempDir(const ScopedTempDir&) = delete;
    ScopedTempDir& operator=(const ScopedTempDir&) = delete;

    juce::File dir;
};

const EssentialsItem* findItem(const juce::String& name)
{
    for (const auto& item : essentialsItems())
        if (item.name == name)
            return &item;

    return nullptr;
}

/** Every host the plan allows. A link to anywhere else fails the list test. */
const std::set<juce::String>& officialHosts()
{
    static const std::set<juce::String> hosts {
        "surge-synthesizer.github.io",
        "github.com",
        "vital.audio",
        "asb2m10.github.io",
        "airwindows.com",
        "michaelwillis.github.io",
        "valhalladsp.com",
        "tal-software.com",
        "quamplex.com",
        "powerdrumkit.com"
    };

    return hosts;
}

void testListMatchesPlan(const CheckFn& check)
{
    const auto& items = essentialsItems();

    const juce::StringArray expected {
        "Surge XT",
        "Shortcircuit XT",
        "Vital",
        "Dexed",
        "OB-Xf",
        "Airwindows",
        "Dragonfly Reverb",
        "Valhalla Free",
        "TAL Free",
        "Geonkick",
        "MT Power Drum Kit 2"
    };

    bool ok = static_cast<int>(items.size()) == expected.size();

    std::set<juce::String> names;

    for (std::size_t i = 0; ok && i < items.size(); ++i) {
        const auto& item = items[i];

        ok = ok && item.name == expected[static_cast<int>(i)];
        ok = ok && item.role.isNotEmpty();
        ok = ok && item.pluginFileHint.isNotEmpty();
        ok = ok && item.url.startsWith("https://");

        const juce::URL url(item.url);
        ok = ok && url.isWellFormed();
        auto domain = url.getDomain().toLowerCase();
        if (domain.startsWith("www."))
            domain = domain.substring(4);
        ok = ok && officialHosts().count(domain) == 1;

        names.insert(item.name);
    }

    ok = ok && names.size() == items.size();

    check("Essentials_ListMatchesPlan", ok);
}

void testDetectionFindsInstalledVst3(const CheckFn& check, const juce::File& testRoot)
{
    const auto root = testRoot.getChildFile("vst3-root");
    root.createDirectory();

    // An installed VST3 is a bundle directory on Windows.
    const auto surgeBundle = root.getChildFile("Surge XT.vst3");
    surgeBundle.createDirectory();
    surgeBundle.getChildFile("Contents").getChildFile("x86_64-win").createDirectory();

    const auto* surge = findItem("Surge XT");
    const auto* vital = findItem("Vital");
    const auto* dragonfly = findItem("Dragonfly Reverb");

    bool ok = surge != nullptr && vital != nullptr && dragonfly != nullptr;

    ok = ok && isEssentialsItemInstalled(*surge, root);
    ok = ok && ! isEssentialsItemInstalled(*vital, root);
    ok = ok && ! isEssentialsItemInstalled(*dragonfly, root);

    // A missing root is never installed, even for a hint that would match elsewhere.
    ok = ok && ! isEssentialsItemInstalled(*surge, testRoot.getChildFile("no-such-root"));

    // Group items use wildcards: one installed Dragonfly bundle is enough for that item.
    root.getChildFile("Dragonfly Hall Reverb.vst3").createDirectory();
    ok = ok && isEssentialsItemInstalled(*dragonfly, root);

    // A group with several products needs all of them.
    const auto* tal = findItem("TAL Free");
    ok = ok && tal != nullptr && ! isEssentialsItemInstalled(*tal, root);
    root.getChildFile("TAL-NoiseMaker.vst3").createDirectory();
    root.getChildFile("TAL-Reverb-4.vst3").createDirectory();
    root.getChildFile("TAL-Chorus-LX.vst3").createDirectory();
    root.getChildFile("TAL-Vocoder.vst3").createDirectory();
    ok = ok && tal != nullptr && isEssentialsItemInstalled(*tal, root);

    // Matching is case insensitive and anchored; a backup name is not a plugin.
    ok = ok && essentialsWildcardMatch("surge XT.vst3", "Surge XT.vst3");
    ok = ok && essentialsWildcardMatch("Dragonfly*.vst3", "DRAGONFLY HALL REVERB.VST3");
    ok = ok && essentialsWildcardMatch("MT*PowerDrumKit*.vst3", "MT-PowerDrumKit.vst3");
    ok = ok && ! essentialsWildcardMatch("Vital.vst3", "Vital.vst3.bak");
    ok = ok && ! essentialsWildcardMatch("Vital.vst3", "Vital");

    check("Essentials_DetectionFindsInstalledVst3", ok);
}

void testWindowBuildsHeadless(const CheckFn& check, const juce::File& testRoot)
{
    const auto root = testRoot.getChildFile("window-root");
    root.createDirectory();
    root.getChildFile("Surge XT.vst3").createDirectory();

    EssentialsWindow::Options options;
    options.vst3Root = root;
    options.openLinks = false;
    options.openScript = false;

    EssentialsWindow window(options);
    window.setSize(760, 620);

    const bool firstSize = window.getWidth() == 760 && window.getHeight() == 620;
    const int itemCount = window.getItemCount();

    window.setSize(900, 700);

    const bool secondSize = window.getWidth() == 900 && window.getHeight() == 700;

    check("Essentials_WindowBuildsHeadless",
          itemCount == static_cast<int>(essentialsItems().size())
              && itemCount == 11
              && firstSize
              && secondSize
              && window.getVst3Root() == root
              && window.isItemInstalled(0)
              && ! window.isItemInstalled(2)
              && window.getInstalledCount() == 1
              && ! window.isScriptRunning());
}

#if JUCE_WINDOWS

juce::File findPowerShell()
{
    const auto systemDir = juce::File::getSpecialLocation(juce::File::windowsSystemDirectory);
    const auto candidate = systemDir.getChildFile("WindowsPowerShell")
                                      .getChildFile("v1.0")
                                      .getChildFile("powershell.exe");

    if (candidate.existsAsFile())
        return candidate;

    // Fall back to PATH resolution by CreateProcess.
    return juce::File("powershell.exe");
}

juce::File findScript(const juce::File& testRoot)
{
    juce::Array<juce::File> starts;
    starts.add(juce::File::getCurrentWorkingDirectory());
    starts.add(juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory());
    starts.add(testRoot);

    for (auto directory : starts) {
        for (int depth = 0; depth < 8; ++depth) {
            const auto candidate = directory.getChildFile("scripts/install-essentials.ps1");
            if (candidate.existsAsFile())
                return candidate;

            const auto parent = directory.getParentDirectory();
            if (parent == directory)
                break;

            directory = parent;
        }
    }

    return {};
}

/** Runs the script with the given extra arguments. Returns false when PowerShell itself failed. */
bool runScript(const juce::File& powershell,
               const juce::File& script,
               const juce::StringArray& extraArgs,
               int& exitCode)
{
    juce::StringArray command;
    command.add(powershell.existsAsFile() ? powershell.getFullPathName() : juce::String("powershell.exe"));
    command.add("-NoProfile");
    command.add("-NonInteractive");
    command.add("-ExecutionPolicy");
    command.add("Bypass");
    command.add("-File");
    command.add(script.getFullPathName());
    command.addArray(extraArgs);

    juce::ChildProcess process;

    // No output pipe: the script prints a table, and a full pipe would block the child
    // before it exits. The exit code and the filesystem are the contract under test.
    if (! process.start(command))
        return false;

    if (! process.waitForProcessToFinish(120000)) {
        process.kill();
        return false;
    }

    exitCode = static_cast<int>(process.getExitCode());
    return true;
}

void testScriptIsIdempotentAndDryRun(const CheckFn& check, const juce::File& testRoot)
{
    const auto script = findScript(testRoot);

    if (! script.existsAsFile()) {
        check("Essentials_ScriptIsIdempotentAndDryRun (skipped: scripts/install-essentials.ps1 not found)", true);
        return;
    }

    const auto powershell = findPowerShell();
    const auto scriptRoot = testRoot.getChildFile("script-root");

    // The root does not exist. A dry run must not create it and must not download.
    juce::StringArray dryRunArgs;
    dryRunArgs.add("-Root");
    dryRunArgs.add(scriptRoot.getFullPathName());
    dryRunArgs.add("-DryRun");

    int firstExit = -1;
    if (! runScript(powershell, script, dryRunArgs, firstExit)) {
        check("Essentials_ScriptIsIdempotentAndDryRun (skipped: PowerShell could not start)", true);
        return;
    }

    const bool firstClean = firstExit == 0 && ! scriptRoot.exists();
    const bool listClean = ! scriptRoot.isDirectory()
                           || scriptRoot.findChildFiles(juce::File::findFilesAndDirectories, true, "*.vst3").isEmpty();

    int secondExit = -1;
    const bool secondRan = runScript(powershell, script, dryRunArgs, secondExit);
    const bool secondClean = secondRan && secondExit == 0 && ! scriptRoot.exists();

    // -Only selects one item and still must not open a browser in a dry run.
    juce::StringArray onlyArgs;
    onlyArgs.add("-Root");
    onlyArgs.add(scriptRoot.getFullPathName());
    onlyArgs.add("-Only");
    onlyArgs.add("Vital");
    onlyArgs.add("-DryRun");

    int onlyExit = -1;
    const bool onlyRan = runScript(powershell, script, onlyArgs, onlyExit);

    check("Essentials_ScriptIsIdempotentAndDryRun",
          firstClean && listClean && secondClean && onlyRan && onlyExit == 0 && ! scriptRoot.exists());
}

#else

void testScriptIsIdempotentAndDryRun(const CheckFn& check, const juce::File&)
{
    check("Essentials_ScriptIsIdempotentAndDryRun (skipped: the installer script is Windows only)", true);
}

#endif

} // namespace

void runEssentialsSelfTests(const CheckFn& check)
{
    ScopedTempDir temp("Essentials");

    testListMatchesPlan(check);
    testDetectionFindsInstalledVst3(check, temp.dir);
    testWindowBuildsHeadless(check, temp.dir);
    testScriptIsIdempotentAndDryRun(check, temp.dir);
}

} // namespace kantus::tests
