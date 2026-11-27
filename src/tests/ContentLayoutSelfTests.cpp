#include "tests/ContentLayoutSelfTests.h"

#include "engine/PatchLibrary.h"

#include <vector>

namespace kantus::tests {

namespace {

/** A throwaway content root for one check. Removed when it goes out of scope. */
struct TempContentRoot
{
    TempContentRoot()
        : root (juce::File::getSpecialLocation (juce::File::tempDirectory)
                    .getChildFile ("kantus-content-layout-" + juce::Uuid().toString()))
    {
        root.createDirectory();
        PatchLibrary::setContentRootForTests (root);
    }

    ~TempContentRoot()
    {
        PatchLibrary::setContentRootForTests ({});
        root.deleteRecursively();
    }

    juce::File createFile (const juce::String& relativePath) const
    {
        const auto file = root.getChildFile (relativePath);
        file.getParentDirectory().createDirectory();
        file.replaceWithText ("// content layout test");
        return file;
    }

    juce::File root;
};

#if JUCE_WINDOWS
juce::File findPowerShellForContentTests()
{
    const auto systemPowerShell = juce::File::getSpecialLocation (juce::File::windowsSystemDirectory)
                                      .getChildFile ("WindowsPowerShell")
                                      .getChildFile ("v1.0")
                                      .getChildFile ("powershell.exe");

    return systemPowerShell.existsAsFile() ? systemPowerShell : juce::File ("powershell.exe");
}

/** Runs fetch-content.ps1 with stdout and stderr in a file, so a long dry run cannot fill a pipe. */
bool runContentScript (const juce::File& script, const juce::String& arguments, const juce::File& output)
{
    const auto powershell = findPowerShellForContentTests().getFullPathName();

    // cmd /c wraps the whole command in one extra pair of quotes when the program path is
    // quoted. The line is passed whole, so JUCE's argument quoting cannot mangle it.
    const juce::String commandLine = "cmd.exe /c \"\"" + powershell
                                     + "\" -NoProfile -NonInteractive -ExecutionPolicy Bypass -File \""
                                     + script.getFullPathName() + "\" " + arguments
                                     + " > \"" + output.getFullPathName() + "\" 2>&1\"";

    juce::ChildProcess process;

    if (! process.start (commandLine))
        return false;

    if (! process.waitForProcessToFinish (240000))
    {
        process.kill();
        return false;
    }

    return process.getExitCode() == 0;
}
#endif

} // namespace

void runContentLayoutSelfTests (AudioSession& session, const CheckFn& check)
{
    juce::ignoreUnused (session);

    PatchLibrary library;

    // 1. An existing install in the old fetcher layout must keep resolving.
    {
        TempContentRoot content;
        const auto legacy = content.createFile ("Pianos/SalamanderGrandPiano/Salamander Grand Piano V3.sfz");

        if (const auto* patch = library.findPatch ("ap.studio_grand"))
        {
            juce::String note;
            const auto resolved = PatchLibrary::resolvePreferredInstrument (*patch, &note);
            check ("Z6 old fetcher layout resolves ap.studio_grand",
                   resolved.existsAsFile() && resolved == legacy);
            check ("Z6 the resolution note names the legacy match",
                   note.containsIgnoreCase ("legacy"));
        }
        else
        {
            check ("Z6 the ap.studio_grand patch is in the library", false);
        }
    }

    // 2. The canonical layout resolves without any alias.
    {
        TempContentRoot content;
        const auto canonical = content.createFile ("SFZ/AcousticPianos/SalamanderGrandPiano/SalamanderGrandPiano-V3.sfz");

        if (const auto* patch = library.findPatch ("ap.studio_grand"))
        {
            juce::String note;
            const auto resolved = PatchLibrary::resolvePreferredInstrument (*patch, &note);
            check ("Z6 canonical layout resolves ap.studio_grand",
                   resolved.existsAsFile() && resolved == canonical);
        }
        else
        {
            check ("Z6 the ap.studio_grand patch is in the library (canonical)", false);
        }
    }

    // 3. A file that exists nowhere reports the reason instead of falling back silently.
    {
        TempContentRoot content;
        juce::ignoreUnused (content);

        if (const auto* patch = library.findPatch ("ap.studio_grand"))
        {
            juce::String note;
            const auto resolved = PatchLibrary::resolvePreferredInstrument (*patch, &note);
            check ("Z6 a missing preferred file resolves to nothing", ! resolved.existsAsFile());
            check ("Z6 a missing preferred file records the reason",
                   note.startsWith ("missing file " + patch->preferredRelPath));
        }
        else
        {
            check ("Z6 the ap.studio_grand patch is in the library (missing)", false);
        }
    }

    // 4. Every .kpatch preferred SFZ/SF2 relPath has a fetch target or an alias row.
    {
        juce::StringArray missing;
        bool sawSfzPatch = false;

        for (const auto& patch : library.allPatches())
        {
            const bool isSampleBank = patch.preferredKind == "sfz" || patch.preferredKind == "sf2";

            if (! isSampleBank || patch.preferredRelPath.isEmpty())
                continue;

            sawSfzPatch = true;

            if (PatchLibrary::findContentAlias (patch.preferredRelPath) == nullptr)
                missing.addIfNotAlreadyThere (patch.id + ": " + patch.preferredRelPath);
        }

        check ("Z6 the library references SFZ/SF2 content", sawSfzPatch);
        check ("Z6 every preferred SFZ/SF2 relPath has a fetch target or an alias: "
                   + (missing.isEmpty() ? juce::String ("complete") : missing.joinIntoString ("; ")),
               missing.isEmpty());
    }

    // 5. Every alias row marked fetched is really written by the fetcher script.
    {
        const auto resources = PatchLibrary::resourcesRoot();
        const auto script = resources.getParentDirectory()
                                .getChildFile ("scripts")
                                .getChildFile ("fetch-content.ps1");
        const auto text = script.loadFileAsString();

        check ("Z6 the content fetcher script is readable", script.existsAsFile() && text.isNotEmpty());

        for (const auto& alias : PatchLibrary::contentAliases())
        {
            if (! alias.fetched)
                continue;

            check ("Z6 fetched alias is a fetcher target: " + alias.canonical,
                   text.contains (alias.canonical)
                       || text.contains (alias.canonical.replace ("/", "\\")));
        }
    }

    // 6. F-01: every .kpatch names a fetch step or an explicit none marker. A patch whose
    //    library has neither falls back silently, which is the defect this item closes.
    {
        const auto resources = PatchLibrary::resourcesRoot();
        const auto script = resources.getParentDirectory()
                                .getChildFile ("scripts")
                                .getChildFile ("fetch-content.ps1");
        const auto scriptText = script.loadFileAsString();

        juce::StringArray unmapped;
        juce::StringArray noneWithoutReason;
        int sfzCount = 0;
        int noneCount = 0;

        for (const auto& patch : library.allPatches())
        {
            if (patch.preferredKind == "sfz" || patch.preferredKind == "sf2")
            {
                ++sfzCount;

                const auto* alias = PatchLibrary::findContentAlias (patch.preferredRelPath);
                const bool fetched = alias != nullptr && alias->fetched;
                const bool listed = scriptText.contains (patch.preferredRelPath)
                                    || scriptText.contains (patch.preferredRelPath.replace ("/", "\\"));

                if (! (fetched && listed))
                    unmapped.addIfNotAlreadyThere (patch.id + ": " + patch.preferredRelPath);
            }
            else if (patch.preferredKind == "none")
            {
                ++noneCount;

                const auto parsed = juce::JSON::parse (patch.sourceFile.loadFileAsString());
                const auto preferred = parsed.getProperty ("instrument", {})
                                             .getProperty ("preferred", {});

                if (preferred.getProperty ("reason", {}).toString().trim().isEmpty())
                    noneWithoutReason.add (patch.id);
            }
            else if (patch.preferredKind == "vst3")
            {
                // A VST3 item belongs to the Essentials plugin pack, not to the content fetcher.
            }
            else if (patch.preferredKind.isNotEmpty())
            {
                unmapped.addIfNotAlreadyThere (patch.id + ": unknown kind " + patch.preferredKind);
            }
        }

        check ("F-01 the library references content engines and none markers",
               sfzCount > 0 && noneCount > 0);
        check ("F-01 every referenced library has a fetch step or a none marker ("
                   + juce::String (unmapped.size()) + " unmapped): "
                   + (unmapped.isEmpty() ? juce::String ("complete") : unmapped.joinIntoString ("; ")),
               unmapped.isEmpty());
        check ("F-01 every none marker carries a reason: "
                   + (noneWithoutReason.isEmpty() ? juce::String ("complete")
                                                  : noneWithoutReason.joinIntoString ("; ")),
               noneWithoutReason.isEmpty());
    }

#if JUCE_WINDOWS
    // 7. F-02: the content dry run lists every Wave A library with its official URL, a target
    //    path and a size, and downloads nothing. The real fetch is OWNER-RUN.
    {
        const auto resources = PatchLibrary::resourcesRoot();
        const auto script = resources.getParentDirectory()
                                .getChildFile ("scripts")
                                .getChildFile ("fetch-content.ps1");

        struct WaveALibrary { const char* id; const char* url; };
        static const WaveALibrary waveA[] {
            { "jrhodes3d", "https://github.com/sfzinstruments/jlearman.jRhodes3d" },
            { "gregsullivan-e-pianos", "https://github.com/sfzinstruments/GregSullivan.E-Pianos" },
            { "osiris-piano", "https://github.com/sfzinstruments/Osiris_Piano" },
            { "vsco2", "https://github.com/sgossner/VSCO-2-CE/tree/SFZ" },
            { "black-and-blue-basses", "https://github.com/sfzinstruments/karoryfer.black-and-blue-basses" },
            { "double-bass", "https://github.com/sfzinstruments/dsmolken.double-bass" },
            { "black-and-green-guitars", "https://github.com/sfzinstruments/karoryfer.black-and-green-guitars" },
            { "mtg-solo-sax", "https://github.com/sfzinstruments/MTG.SoloSax" },
            { "naked-drums", "https://github.com/sfzinstruments/WilkinsonAudio.NakedDrums" },
            { "virtuosity-drums", "https://github.com/sfzinstruments/virtuosity_drums" },
            { "aliexpress-erhu", "https://github.com/sfzinstruments/aliexpress-erhu" },
            { "steel-drum", "https://github.com/sfzinstruments/jlearman.SteelDrum" },
            { "discord-gm", "https://github.com/sfzinstruments/Discord-SFZ-GM-Bank" },
            { "swirly-drums", "https://github.com/sfzinstruments/karoryfer.swirly-drums" },
            { "ethan-winer-brushed-snare", "https://ethanwiner.com/snare_brushed.zip" }
        };

        const auto tempFolder = juce::File::getSpecialLocation (juce::File::tempDirectory);
        const auto root = tempFolder.getChildFile ("kantus-f02-dry-" + juce::Uuid().toString());
        const auto output = tempFolder.getChildFile ("kantus-f02-dry-run-" + juce::Uuid().toString() + ".txt");

        const bool ran = runContentScript (script, "-Root \"" + root.getFullPathName() + "\" -DryRun", output);
        const auto text = output.loadFileAsString();
        output.deleteFile();

        juce::StringArray missing;
        for (const auto& library : waveA)
            if (! text.contains (library.id) || ! text.contains (library.url))
                missing.add (library.id);

        check ("F-02 the content dry run finishes: "
                   + (ran ? juce::String ("exit 0") : juce::String ("the script did not run")),
               ran && text.contains ("Dry run finished"));
        check ("F-02 the dry run lists every Wave A library with its official URL ("
                   + juce::String (static_cast<int> (sizeof (waveA) / sizeof (waveA[0])))
                   + " libraries): "
                   + (missing.isEmpty() ? juce::String ("complete") : missing.joinIntoString ("; ")),
               missing.isEmpty());
        check ("F-02 the dry run reports a library count, a total size and a license per row",
               text.contains ("Libraries:") && text.contains ("Total size:")
                   && text.contains ("GB") && text.contains ("CC0-1.0")
                   && text.contains ("NOASSERTION"));
        check ("F-02 the dry run downloads nothing and creates no content root",
               ! text.containsIgnoreCase ("  downloading ") && ! root.exists());

        // -Only selects one library and still downloads nothing.
        const auto onlyOutput = tempFolder.getChildFile ("kantus-f02-only-" + juce::Uuid().toString() + ".txt");
        const bool onlyRan = runContentScript (script,
                                               "-Root \"" + root.getFullPathName() + "\" -DryRun -Only vsco2",
                                               onlyOutput);
        const auto onlyText = onlyOutput.loadFileAsString();
        onlyOutput.deleteFile();

        check ("F-02 -Only lists the selected library only",
               onlyRan && onlyText.contains ("Libraries: 1 total")
                   && onlyText.contains ("VSCO-2-CE") && ! root.exists());
    }
#else
    check ("F-02 the content dry run is Windows only (skipped)", true);
#endif

    // 8. Swirly Drums (SFZ) and Ethan Winer Brushed Snare (SF2) patches resolve cleanly.
    {
        TempContentRoot content;
        const auto swirlySfz = content.createFile ("SFZ/Drums/SwirlyDrums/Programs/Basic_kit.sfz");
        const auto ethanSf2 = content.createFile ("SF2/Drums/EthanWinerBrushedSnare/snare_brushed.sf2");

        const auto* swirlyPatch = library.findPatch ("drum.swirly_brush_kit");
        const auto* ethanPatch = library.findPatch ("drum.ethan_brushed_snare");

        check ("S02 swirly brush kit patch resolves canonical SFZ",
               swirlyPatch != nullptr
                   && PatchLibrary::resolvePreferredInstrument (*swirlyPatch) == swirlySfz);
        check ("S02 ethan brushed snare patch resolves canonical SF2",
               ethanPatch != nullptr
                   && PatchLibrary::resolvePreferredInstrument (*ethanPatch) == ethanSf2);
    }
}

} // namespace kantus::tests
