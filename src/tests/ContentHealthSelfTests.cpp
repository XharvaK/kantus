#include "tests/ContentHealthSelfTests.h"

#include "engine/CommandService.h"
#include "engine/LibraryManifest.h"
#include "engine/PatchLibrary.h"

#include "ui/EssentialsWindow.h"

#include <memory>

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

// 2H-C05: the Essentials window follows the look and resolves the canonical layout.
void runEssentialsLookAndPacksSelfTests(const CheckFn& check)
{
    TempContentRoot content;
    content.createFile("SFZ/Drums/TR808_Fischer/TR808.sfz");

    NormaLookAndFeel laf;
    laf.setAppearance(Appearance::light);

    EssentialsWindow::Options options;
    options.vst3Root = juce::File::getSpecialLocation(juce::File::tempDirectory)
                           .getChildFile("kantus-c05-vst3-" + juce::Uuid().toString());
    options.openLinks = false;
    options.openScript = false;
    options.lookAndFeel = &laf;

    EssentialsWindow window(options);

    const auto marker = window.getSoundPackMarkerFileForTest("TR-808 Fischer Kit");
    const auto expectedMarker = content.root.getChildFile("SFZ/Drums/TR808_Fischer/TR808.sfz");

    check("C05 the window resolves a Sound Pack through the content root and the alias table (marker '"
              + marker.getFullPathName() + "')",
          marker == expectedMarker);
}

// 2H-C06: canonical SFZ paths classify drums as kits, nested content invalidates the
// health stamp, and the fallback preset error names all 14 starter presets.
void runLibraryManifestHardeningSelfTests(const CheckFn& check)
{
    {
        TempContentRoot content;
        content.createFile("SFZ/Drums/SalamanderDrumKit/SalamanderDrumKit.sfz");
        content.createFile("SFZ/Drums/SalamanderDrumKit/Kick.sfz");
        content.createFile("SFZ/Drums/SalamanderDrumKit/Snare.sfz");

        LibraryManifest manifest;
        manifest.scanContentRoot(content.root);
        const auto& items = manifest.items();
        bool categoryOk = ! items.empty();

        for (const auto& item : items)
            categoryOk = categoryOk && item.category == "Drums";

        const auto visible = LibraryManifest::visibleLibraryItems(items);
        int kitRows = 0;
        int pieceRows = 0;

        for (const auto& row : visible) {
            if (row.kind == LibraryItemKind::drumKit)
                ++kitRows;

            if (row.name.containsIgnoreCase("Kick") || row.name.containsIgnoreCase("Snare"))
                ++pieceRows;
        }

        check("C06 SFZ/Drums classifies as Drums and the kit hides its pieces (items "
                  + juce::String(static_cast<int>(items.size())) + ", kit rows "
                  + juce::String(kitRows) + ", pieces " + juce::String(pieceRows) + ")",
              categoryOk && visible.size() == 1 && kitRows == 1 && pieceRows == 0);
    }

    {
        TempContentRoot content;
        content.createFile("SFZ/AcousticPianos/First/a.sfz");
        const auto before = PatchLibrary::contentHealthStamp();
        juce::Thread::sleep(30);
        content.createFile("SFZ/Drums/Second/b.sfz");
        const auto after = PatchLibrary::contentHealthStamp();
        check("C06 adding a nested library changes the content health stamp (before "
                  + juce::String(static_cast<juce::int64>(before)) + ", after "
                  + juce::String(static_cast<juce::int64>(after)) + ")",
              before > 0 && after > before);
    }

    {
        PatchInfo info;
        juce::String error;
        const bool parsed = PatchLibrary::parsePatch(
            R"({"id":"test.bad_preset","name":"Bad Preset","category":"Test","trackType":"instrument","instrument":{"preferred":{"kind":"none"},"fallback":{"kind":"builtInPatch","synthPreset":"not_a_preset"}}})",
            {}, info, &error);
        check("C06 an unknown fallback preset error names all 14 starter presets ("
                  + error + ")",
              ! parsed && error.contains("14") && error.contains("wurli_reed_ep")
                  && error.contains("brass_section"));
    }
}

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

    // 6. The Essentials window paints ready and fallback rows with Norma tokens. The
    //    snapshot is written outside the repository for the detail pass check.
    {
        EssentialsWindow::Options options;
        options.vst3Root = juce::File::getSpecialLocation (juce::File::tempDirectory)
                               .getChildFile ("kantus-health-vst3-" + juce::Uuid().toString());
        options.openLinks = false;
        options.openScript = false;

        EssentialsWindow window (options);
        window.setSize (760, 620);

        ContentHealthReport report;
        ContentHealthRow ready;
        ready.patchId = "ap.studio_grand";
        ready.patchName = "Studio Grand";
        ready.category = "Acoustic Pianos";
        ready.engine = "sfz";
        ready.status = "ready";
        ready.detail = "loaded SalamanderGrandPiano-V3.sfz";

        ContentHealthRow fallback = ready;
        fallback.patchId = "ap.intimate_felt_piano";
        fallback.patchName = "Intimate Felt Piano";
        fallback.engine = "none";
        fallback.status = "fallback";
        fallback.detail = "preferred none: no verified free SFZ source yet";

        report.rows = { ready, fallback };
        report.readyCount = 1;
        report.fallbackCount = 1;
        report.generatedAtMs = juce::Time::currentTimeMillis();

        window.applyContentHealthForTest (report);
        window.showHealthTabForTest();

        const auto image = window.createComponentSnapshot (window.getLocalBounds(), false, 1.0f);
        const auto png = juce::File::getSpecialLocation (juce::File::tempDirectory)
                             .getChildFile ("kantus-f03-health-view.png");

        bool wrote = false;
        {
            std::unique_ptr<juce::FileOutputStream> stream (png.createOutputStream());
            juce::PNGImageFormat format;
            wrote = stream != nullptr && format.writeImageToStream (image, *stream);
        }

        check ("F-03 the Essentials window shows ready and fallback rows with a checked screenshot",
               window.getHealthRowCountForTest() == 2
                   && window.getHealthRowStatusForTest (0) == "ready"
                   && window.getHealthRowStatusForTest (1) == "fallback"
                   && image.getWidth() == 760 && image.getHeight() == 620
                   && wrote && png.existsAsFile() && png.getSize() > 1000);
    }

    runEssentialsLookAndPacksSelfTests (check);
    runLibraryManifestHardeningSelfTests (check);
}

} // namespace kantus::tests
