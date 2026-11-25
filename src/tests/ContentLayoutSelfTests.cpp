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

    // 4. Every .kpatch preferred SFZ relPath has a fetch target or an alias row.
    {
        juce::StringArray missing;
        bool sawSfzPatch = false;

        for (const auto& patch : library.allPatches())
        {
            if (patch.preferredKind != "sfz" || patch.preferredRelPath.isEmpty())
                continue;

            sawSfzPatch = true;

            if (PatchLibrary::findContentAlias (patch.preferredRelPath) == nullptr)
                missing.addIfNotAlreadyThere (patch.id + " -> " + patch.preferredRelPath);
        }

        check ("Z6 the library references SFZ content", sawSfzPatch);
        check ("Z6 every preferred SFZ relPath has a fetch target or an alias: "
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
}

} // namespace kantus::tests
