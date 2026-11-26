#include "tests/ContentHealthSelfTests.h"

#include "engine/CommandService.h"
#include "engine/PatchLibrary.h"

namespace kantus::tests {

namespace {

/** A throwaway content root for one check. Removed when it goes out of scope. */
struct TempContentRoot
{
    TempContentRoot()
        : root (juce::File::getSpecialLocation (juce::File::tempDirectory)
                    .getChildFile ("kantus-content-health-" + juce::Uuid().toString()))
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
        file.replaceWithText ("// content health test");
        return file;
    }

    juce::File root;
};

const ContentHealthRow* findRow (const ContentHealthReport& report, const juce::String& patchId)
{
    for (const auto& row : report.rows)
        if (row.patchId == patchId)
            return &row;

    return nullptr;
}

bool isReadCommand (const juce::String& id)
{
    for (const auto& spec : CommandService::specs())
        if (spec.id == id)
            return spec.safetyClass == "read";

    return false;
}

} // namespace

void runContentHealthSelfTests (const CheckFn& check)
{
    PatchLibrary library;

    if (library.findPatch ("ap.studio_grand") == nullptr
        || library.findPatch ("ap.intimate_felt_piano") == nullptr)
    {
        check ("F-03 the library holds the sampled grand and the felt piano patch", false);
        return;
    }

    check ("F-03 the library holds the sampled grand and the felt piano patch", true);

    // 1. A preferred file that is absent reports fallback with a reason.
    {
        TempContentRoot content;
        const auto report = PatchLibrary::scanContentHealth();
        const auto* row = findRow (report, "ap.studio_grand");

        check ("F-03 an absent preferred file reports fallback with a reason",
               row != nullptr && row->status == "fallback"
                   && row->detail.startsWith ("missing file "));
    }

    // 2. A present preferred file reports ready.
    {
        TempContentRoot content;
        content.createFile ("SFZ/AcousticPianos/SalamanderGrandPiano/SalamanderGrandPiano-V3.sfz");
        const auto report = PatchLibrary::scanContentHealth();
        const auto* row = findRow (report, "ap.studio_grand");

        check ("F-03 a present preferred file reports ready",
               row != nullptr && row->status == "ready"
                   && row->detail.startsWith ("loaded "));
    }

    // 3. A none marker reports fallback with the marker's reason.
    {
        TempContentRoot content;
        const auto report = PatchLibrary::scanContentHealth();
        const auto* row = findRow (report, "ap.intimate_felt_piano");

        check ("F-03 a none marker reports fallback with its reason",
               row != nullptr && row->status == "fallback"
                   && row->detail.startsWith ("preferred none"));
    }

    // 4. The counts and the rows agree, and every row names its patch.
    {
        TempContentRoot content;
        const auto report = PatchLibrary::scanContentHealth();

        bool rowsOk = ! report.rows.empty();

        for (const auto& row : report.rows)
            rowsOk = rowsOk && row.patchId.isNotEmpty() && row.patchName.isNotEmpty()
                     && row.category.isNotEmpty()
                     && (row.status == "ready" || row.status == "fallback")
                     && row.detail.isNotEmpty();

        check ("F-03 the report counts and rows agree",
               rowsOk && report.readyCount + report.fallbackCount
                             == static_cast<int> (report.rows.size())
                   && report.fallbackCount > 0 && report.generatedAtMs > 0);
    }

    // 5. The read command is registered.
    check ("F-03 library.health is a read command",
           isReadCommand ("library.health") && isReadCommand ("kantus.library.health"));
}

} // namespace kantus::tests
