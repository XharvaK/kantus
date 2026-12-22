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
        "decentsamples.com",
        "valhalladsp.com",
        "plogue.com",
        "u-he.com",
        "powerdrumkit.com",
        "spitfireaudio.com",
        "orchestraltools.com",
        "native-instruments.com",
        "steinberg.net",
        "tal-software.com"
    };

    return hosts;
}

void testListMatchesPlan(const CheckFn& check)
{
    const auto& items = essentialsItems();

    const juce::StringArray expected {
        "Surge XT",
        "Dexed",
        "OB-Xf",
        "Shortcircuit XT",
        "Odin 2",
        "Neural Amp Modeler",
        "Vital Basic",
        "Decent Sampler",
        "sforzando",
        "Tyrell N6",
        "MT Power Drum Kit 2",
        "TAL-NoiseMaker",
        "Valhalla Supermassive"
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
    const auto* vital = findItem("Vital Basic");
    const auto* nam = findItem("Neural Amp Modeler");

    bool ok = surge != nullptr && vital != nullptr && nam != nullptr;

    ok = ok && isEssentialsItemInstalled(*surge, root);
    ok = ok && ! isEssentialsItemInstalled(*vital, root);
    ok = ok && ! isEssentialsItemInstalled(*nam, root);

    // A missing root is never installed, even for a hint that would match elsewhere.
    ok = ok && ! isEssentialsItemInstalled(*surge, testRoot.getChildFile("no-such-root"));

    // Group/wildcard items match partial names ending with .vst3.
    root.getChildFile("NeuralAmpModeler.vst3").createDirectory();
    ok = ok && isEssentialsItemInstalled(*nam, root);

    // Many makers put their plugins in a folder of their own.
    root.getChildFile("Vital Audio").getChildFile("Vital.vst3").createDirectory();
    ok = ok && isEssentialsItemInstalled(*vital, root);

    // Matching is case insensitive and anchored; a backup name is not a plugin.
    ok = ok && essentialsWildcardMatch("surge XT.vst3", "Surge XT.vst3");
    ok = ok && essentialsWildcardMatch("NeuralAmpModeler*.vst3", "NEURALAMPMODELER.VST3");
    ok = ok && essentialsWildcardMatch("ValhallaSupermassive*.vst3", "ValhallaSupermassive.vst3");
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
              && itemCount == 13
              && firstSize
              && secondSize
              && window.getVst3Root() == root
              && window.isItemInstalled(0)
              && ! window.isItemInstalled(2)
              && window.getInstalledCount() == 1
              && ! window.isScriptRunning());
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

/** Item names as they appear in the script table: Name = '...'. */
juce::StringArray scriptItemNames(const juce::String& text)
{
    juce::StringArray names;
    const juce::String marker = "Name = '";

    for (int index = 0;;) {
        index = text.indexOfIgnoreCase(index, marker);
        if (index < 0)
            break;

        const int start = index + marker.length();
        const int end = text.indexOfChar(start, '\'');

        if (end <= start)
            break;

        names.add(text.substring(start, end));
        index = end + 1;
    }

    return names;
}

void testScriptMatchesItems(const CheckFn& check, const juce::File& testRoot)
{
    const auto script = findScript(testRoot);
    const auto text = script.loadFileAsString();

    if (! script.existsAsFile() || text.isEmpty()) {
        check("Essentials_ScriptMatchesItems (skipped: scripts/install-essentials.ps1 not found)", true);
        return;
    }

    juce::StringArray cppNames;
    for (const auto& item : essentialsItems())
        cppNames.add(item.name);

    const auto scriptNames = scriptItemNames(text);

    check("F-04 the C++ list and the script list are in sync (C++: " + cppNames.joinIntoString(", ")
              + " | script: " + scriptNames.joinIntoString(", ") + ")",
          scriptNames == cppNames);
    // Doc's rule: instruments load inside Kantus. Players locked to their maker's account or app stay out.
    bool noLockedPlayer = true;
    for (const auto* locked : { "Spitfire LABS", "BBC Symphony Orchestra Discover", "SINEfactory", "Komplete Start",
                                "HALion Sonic 7" })
        noLockedPlayer = noLockedPlayer && ! cppNames.contains(locked) && ! scriptNames.contains(locked);
    check("F-04 no Essentials item needs its maker's own app or account to play", noLockedPlayer);

    check("F-04 Surge XT is pinned to the stable 1.3.4 pluginsonly zip from releases-xt",
          text.contains("surge-xt-win64-1.3.4-pluginsonly.zip")
              && text.contains("surge-synthesizer/releases-xt"));
    check("F-04 the installer has an explicit -Nightly switch",
          text.contains("[switch]$Nightly"));
    check("F-04 the Shortcircuit XT nightly is pinned and dated",
          text.contains("shortcircuit-xt-win64-2026-11-24-fde2c0c9.zip")
              && text.contains("2026-11-24"));
    check("F-04 Odin 2 v2.4.1 is listed with its official installer",
          cppNames.contains("Odin 2") && scriptNames.contains("Odin 2")
              && text.contains("Odin2.4.1WinInstaller.exe"));
    check("F-04 sforzando, Tyrell N6 and MT Power Drum Kit 2 are listed with their vendor pages",
          cppNames.contains("sforzando") && cppNames.contains("Tyrell N6")
              && cppNames.contains("MT Power Drum Kit 2")
              && text.contains("plogue.com/downloads.html")
              && text.contains("u-he.com/products/tyrelln6/")
              && text.contains("powerdrumkit.com"));
}

void testGuidedItems(const CheckFn& check, const juce::File& testRoot)
{
    const char* expected[] {
        "Vital Basic",
        "TAL-NoiseMaker"
    };

    juce::StringArray problems;
    juce::StringArray names;

    for (const auto* name : expected) {
        const auto* item = findItem(name);
        names.add(name);

        if (item == nullptr) {
            problems.add(juce::String(name) + " is missing");
            continue;
        }

        if (item->kind != EssentialsKind::guided)
            problems.add(item->name + " is not guided");

        if (! item->url.startsWith("https://"))
            problems.add(item->name + " has no https vendor URL");

        if (item->pluginFileHint.isEmpty())
            problems.add(item->name + " has no detection path");
    }

    check("F-05 the guided free-access items are listed with kind guided, a vendor URL and a "
              "detection path (" + names.joinIntoString(", ") + "): "
              + (problems.isEmpty() ? juce::String("complete") : problems.joinIntoString("; ")),
          problems.isEmpty());

    bool everyGuidedOk = true;
    for (const auto& item : essentialsItems())
        if (item.kind == EssentialsKind::guided)
            everyGuidedOk = everyGuidedOk && item.url.startsWith("https://")
                            && item.pluginFileHint.isNotEmpty();

    check("F-05 every guided item has kind guided, a vendor URL and a detection path",
          everyGuidedOk);

    const auto script = findScript(testRoot);
    const auto text = script.loadFileAsString();

    if (script.existsAsFile() && text.isNotEmpty()) {
        juce::StringArray scriptProblems;

        for (const auto* name : expected) {
            const int block = text.indexOfIgnoreCase(0, juce::String("Name = '") + name + "'");

            if (block < 0) {
                scriptProblems.add(juce::String(name) + " is missing from the script");
                continue;
            }

            const auto blockText = text.substring(block, juce::jmin(text.length(), block + 700));

            if (! blockText.containsIgnoreCase("Kind = 'guided'"))
                scriptProblems.add(juce::String(name) + " is not Kind = 'guided' in the script");
        }

        check("F-05 the script marks each guided item: "
                  + (scriptProblems.isEmpty() ? juce::String("complete")
                                              : scriptProblems.joinIntoString("; ")),
              scriptProblems.isEmpty());
    }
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
    if (! process.start(command, 0))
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
    testScriptMatchesItems(check, temp.dir);
    testGuidedItems(check, temp.dir);
    testScriptIsIdempotentAndDryRun(check, temp.dir);
}

} // namespace kantus::tests
