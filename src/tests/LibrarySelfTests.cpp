#include "tests/LibrarySelfTests.h"

#include "tests/M2SelfTests.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/AppPaths.h"
#include "engine/CapabilityExporter.h"
#include "engine/LibraryManifest.h"
#include "engine/PatchLibrary.h"
#include "engine/ProjectController.h"

#include <algorithm>
#include <thread>
#include <vector>

namespace kantus::tests {

namespace {

/** A throwaway directory under the system temp folder, removed on scope exit. */
struct ScopedTempDir {
    explicit ScopedTempDir(const juce::String& label)
        : dir(juce::File::getSpecialLocation(juce::File::tempDirectory)
                  .getChildFile("KantusLibrarySelfTest_" + label + "_"
                                + juce::String(juce::Time::currentTimeMillis())))
    {
        dir.createDirectory();
    }

    ~ScopedTempDir() { dir.deleteRecursively(); }

    ScopedTempDir(const ScopedTempDir&) = delete;
    ScopedTempDir& operator=(const ScopedTempDir&) = delete;

    juce::File dir;
};

bool writeTextFile(const juce::File& file, const juce::String& text)
{
    return file.getParentDirectory().createDirectory().wasOk() && file.replaceWithText(text);
}

bool itemsEqual(const LibraryItem& a, const LibraryItem& b)
{
    return a.id == b.id
           && a.name == b.name
           && a.category == b.category
           && a.kind == b.kind
           && a.pluginId == b.pluginId
           && a.relativePath == b.relativePath
           && a.tags == b.tags
           && a.description == b.description;
}

/** Deep, property order independent var comparison, so an invented property fails the test. */
bool varsEqual(const juce::var& a, const juce::var& b)
{
    if (a.isObject() || b.isObject()) {
        auto* objectA = a.getDynamicObject();
        auto* objectB = b.getDynamicObject();
        if (objectA == nullptr || objectB == nullptr)
            return false;

        const auto& propertiesA = objectA->getProperties();
        const auto& propertiesB = objectB->getProperties();
        if (propertiesA.size() != propertiesB.size())
            return false;

        for (int i = 0; i < propertiesA.size(); ++i) {
            const auto name = propertiesA.getName(i);
            if (!propertiesB.contains(name))
                return false;
            if (!varsEqual(propertiesA.getValueAt(i), propertiesB[name]))
                return false;
        }

        return true;
    }

    if (a.isArray() || b.isArray()) {
        auto* arrayA = a.getArray();
        auto* arrayB = b.getArray();
        if (arrayA == nullptr || arrayB == nullptr || arrayA->size() != arrayB->size())
            return false;

        for (int i = 0; i < arrayA->size(); ++i)
            if (!varsEqual((*arrayA)[i], (*arrayB)[i]))
                return false;

        return true;
    }

    return a.toString() == b.toString() || a == b;
}

void populateContentRoot(const juce::File& root)
{
    writeTextFile(root.getChildFile("Drums/Kit/kick.sfz"), "<region>sample=kick.wav\n");
    writeTextFile(root.getChildFile("Pianos/grand.sf2"), "sf2 placeholder\n");
    writeTextFile(root.getChildFile("Presets/lead.vst3preset"), "{}\n");
    writeTextFile(root.getChildFile("MIDI/groove.mid"), "MThd placeholder\n");
    writeTextFile(root.getChildFile("Docs/readme.txt"), "not library content\n");
}

juce::String idForRelativePath(const LibraryManifest& manifest, const juce::String& relativePath)
{
    for (const auto& item : manifest.items())
        if (item.relativePath == relativePath)
            return item.id;

    return {};
}

} // namespace

/** The library suite runs without opening an audio device. */
class LibraryHeadlessBehaviour final : public te::EngineBehaviour
{
public:
    bool autoInitialiseDeviceManager() override { return false; }
};

/** The plug-in scan and the sounds window read the patches on threads of their own. That must never
    reload the library the window is reading: it gave a new track a name out of freed memory. */
void testOtherThreadsLeaveTheSharedLibraryAlone(const CheckFn& check)
{
    const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory)
                          .getChildFile("KantusSharedLibrary_" + juce::Uuid().toString());
    const auto userPatches = root.getChildFile("UserPatches");
    userPatches.createDirectory();
    PatchLibrary::setUserPatchesRootForTests(userPatches);

    auto& shared = PatchLibrary::shared();
    shared.reload();
    const auto* before = shared.allPatches().data();
    const auto count = shared.allPatches().size();

    // Something changed on disk, so whoever refreshes next loads everything again.
    userPatches.getChildFile("New Folder").createDirectory();

    std::size_t rows = 0;
    std::thread other([&] {
        CapabilityExporter::exportContent(root.getChildFile("Capabilities"));
        rows = PatchLibrary::scanContentHealth().rows.size();
    });
    other.join();

    check("Library: another thread writes the index and checks the sounds without touching the shared library",
          count > 0 && rows > 0 && root.getChildFile("Capabilities/Content/INDEX.md").existsAsFile()
              && shared.allPatches().data() == before && shared.allPatches().size() == count);

    PatchLibrary::setUserPatchesRootForTests({});
    shared.reload();
    root.deleteRecursively();
}

/** N6d: a kpatch noteOffset reaches the starter instrument, survives a save and reloads from the saved file. */
void testN6dNoteOffsetSurvivesSaveAndReload(const CheckFn& check)
{
    const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory)
                          .getChildFile("KantusN6dLibrary_" + juce::Uuid().toString());
    root.createDirectory();
    PatchLibrary::setUserPatchesRootForTests(root.getChildFile("UserPatches"));

    te::Engine engine(AppPaths::createPropertyStorage("KantusLibraryN6dSelfTest"), nullptr,
                      std::make_unique<LibraryHeadlessBehaviour>());
    engine.getPluginManager().createBuiltInType<StarterInstrumentPlugin>();
    auto edit = te::Edit::createSingleTrackEdit(engine);
    auto* track = te::getAudioTracks(*edit).getFirst();

    const juce::String json = R"({
  "id": "test.n6d_offset_bass",
  "name": "N6d Offset Bass",
  "category": "Bass",
  "trackType": "instrument",
  "instrument": {
    "preferred": { "kind": "none", "reason": "test", "noteOffset": 12 },
    "fallback": { "kind": "builtInPatch", "synthPreset": "studio_bass" }
  }
})";

    PatchLibrary library;
    PatchInfo info;
    juce::String error;
    const bool parsed = PatchLibrary::parsePatch(json, root.getChildFile("n6d_offset_bass.kpatch"), info, &error);
    const bool readOffset = parsed && info.preferredNoteOffset == 12;

    const bool loaded = track != nullptr && parsed && library.loadPatchInto(*edit, *track, info, &error);
    auto* starter = loaded ? track->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>() : nullptr;
    const bool appliedOnLoad = starter != nullptr && starter->getSfzNoteOffset() == 12;

    // The list marks the sound a track has, and stops when something else is put there.
    if (loaded) {
        const bool marked = PatchLibrary::soundOnTrack(*track) == "test.n6d_offset_bass";
        auto* copy = ProjectController(edit->engine, *edit).duplicateTrack(*track, false, "New Track, Same Settings");
        check("Library: a copied track knows its sound too",
              copy != nullptr && PatchLibrary::soundOnTrack(*copy) == "test.n6d_offset_bass");
        edit->getUndoManager().undo();
        edit->getUndoManager().beginNewTransaction("Another instrument");
        starter->deleteFromParent();
        const bool unmarked = PatchLibrary::soundOnTrack(*track).isEmpty();
        edit->getUndoManager().undo();
        const bool markedAgain = PatchLibrary::soundOnTrack(*track) == "test.n6d_offset_bass";
        check("Library: a track knows which sound it has", marked && unmarked && markedAgain);
        starter = track->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>();
    }

    SavePatchOptions options;
    options.name = "N6d Offset Saved";
    options.category = "Bass";
    options.includeInstrument = true;
    const auto saved = loaded ? library.savePatchFromTrack(*edit, *track, options, &error) : SavedPatch {};
    const bool wrote = saved.file.existsAsFile();
    check("Library: a test saves its sounds in its own folder", saved.file.isAChildOf(root));

    PatchInfo reloaded;
    const bool reparsed = wrote && PatchLibrary::parsePatch(saved.file.loadFileAsString(), saved.file,
                                                           reloaded, &error);
    const bool survivedSave = reparsed && reloaded.preferredNoteOffset == 12;

    const bool reloadedOk = survivedSave && library.loadPatchInto(*edit, *track, reloaded, &error);
    auto* reloadedStarter = reloadedOk ? track->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>() : nullptr;
    const bool reloadedApplied = reloadedStarter != nullptr && reloadedStarter->getSfzNoteOffset() == 12;

    check("Library_N6dKpatchNoteOffset12ParsesAndAppliesToTheStarter (parsed " + juce::String(readOffset ? "yes" : "no")
              + (parsed ? juce::String() : ": " + error)
              + ", applied on load " + juce::String(appliedOnLoad ? "yes" : "no") + ")",
          readOffset && appliedOnLoad);
    check("Library_N6dNoteOffset12SurvivesSaveAndReload (loaded " + juce::String(loaded ? "yes" : "no")
              + ", saved " + juce::String(wrote ? "yes" : "no")
              + ", reloaded " + juce::String(survivedSave ? "yes" : "no") + ", applied "
              + juce::String(reloadedApplied ? "yes" : "no") + (error.isEmpty() ? juce::String() : ": " + error) + ")",
          wrote && survivedSave && reloadedApplied);

    PatchLibrary::setUserPatchesRootForTests({});
    root.deleteRecursively();
}

void runLibrarySelfTests(const CheckFn& check)
{
    // Manifest round trip: every field survives, and the file is version 2.
    {
        ScopedTempDir temp("RoundTrip");

        LibraryManifest manifest;

        LibraryItem piano;
        piano.id = "piano.salamander";
        piano.name = "Salamander Grand";
        piano.category = "Pianos";
        piano.kind = LibraryItemKind::instrument;
        piano.pluginId = "kantusStarterInstrument";
        piano.relativePath = "Pianos/Salamander/salamander.sfz";
        piano.tags = { "piano", "acoustic" };
        piano.description = "Deep concert grand";

        LibraryItem groove;
        groove.id = "midi.groove.gm";
        groove.name = "GM Groove";
        groove.category = "GM";
        groove.kind = LibraryItemKind::midiFile;
        groove.relativePath = "MIDI/groove.mid";
        groove.tags = { "groove", "gm" };
        groove.description = "GM drum groove";

        const bool added = manifest.addItem(piano) && manifest.addItem(groove);

        const auto file = temp.dir.getChildFile("manifest.json");
        const bool saved = manifest.saveToFile(file);

        LibraryManifest loaded;
        const bool opened = loaded.loadFromFile(file);

        const auto* foundPiano = loaded.findById(piano.id);
        const auto* foundGroove = loaded.findById(groove.id);
        const bool fieldsKept = foundPiano != nullptr && itemsEqual(*foundPiano, piano)
                                && foundGroove != nullptr && itemsEqual(*foundGroove, groove);

        bool kindsOk = true;
        const LibraryItemKind allKinds[] { LibraryItemKind::instrument,
                                           LibraryItemKind::patch,
                                           LibraryItemKind::samplePack,
                                           LibraryItemKind::drumKit,
                                           LibraryItemKind::loop,
                                           LibraryItemKind::midiFile };
        for (const auto kind : allKinds)
            kindsOk = kindsOk
                      && LibraryManifest::kindFromString(LibraryManifest::kindToString(kind)) == kind;

        const auto parsedVar = juce::JSON::parse(file.loadFileAsString());
        const bool version2 = static_cast<int>(parsedVar.getProperty("version", 0)) == 2;
        const bool sameJson = juce::JSON::toString(loaded.toVar(), true)
                              == juce::JSON::toString(manifest.toVar(), true);

        check("Library_ManifestRoundTripsJson",
              added && saved && opened && loaded.items().size() == 2 && fieldsKept && kindsOk
                  && version2 && sameJson);
    }

    // Duplicate ids are rejected and a removed id is never handed out again.
    {
        LibraryManifest manifest;

        LibraryItem item;
        item.id = "dup.item";
        item.name = "First";

        const bool firstAdded = manifest.addItem(item);
        item.name = "Second";
        const bool duplicateRejected = !manifest.addItem(item);
        const bool oneEntry = manifest.items().size() == 1;
        const bool firstNameKept = manifest.findById("dup.item") != nullptr
                                   && manifest.findById("dup.item")->name == "First";

        const bool removed = manifest.removeItem("dup.item");
        const bool gone = manifest.findById("dup.item") == nullptr;
        const bool reuseRejected = !manifest.addItem(item);
        const bool secondRemoveRejected = !manifest.removeItem("dup.item");

        LibraryItem emptyId;
        emptyId.name = "No id";
        const bool emptyIdRejected = !manifest.addItem(emptyId);

        check("Library_ManifestRejectsDuplicateIds",
              firstAdded && duplicateRejected && oneEntry && firstNameKept
                  && removed && gone && reuseRejected && secondRemoveRejected && emptyIdRejected);
    }

    // Content root scan: the four supported extensions, stable ids, tag aware search.
    {
        ScopedTempDir temp("Scan");

        const auto rootA = temp.dir.getChildFile("ContentA");
        const auto rootB = temp.dir.getChildFile("ContentB");
        populateContentRoot(rootA);
        populateContentRoot(rootB);

        LibraryManifest manifest;
        const int added = manifest.scanContentRoot(rootA, "Drums");
        const int rescanned = manifest.scanContentRoot(rootA, "Drums");

        std::vector<juce::String> ids;
        bool idsLookStable = true;
        for (const auto& item : manifest.items()) {
            ids.push_back(item.id);
            idsLookStable = idsLookStable && item.id.startsWith("scan:")
                            && item.relativePath.indexOfChar('\\') < 0;
        }
        std::sort(ids.begin(), ids.end());
        idsLookStable = idsLookStable && std::adjacent_find(ids.begin(), ids.end()) == ids.end();

        LibraryManifest otherRoot;
        otherRoot.scanContentRoot(rootB, "Drums");

        std::vector<juce::String> otherIds;
        for (const auto& item : otherRoot.items())
            otherIds.push_back(item.id);
        std::sort(otherIds.begin(), otherIds.end());

        const auto sfzHits = manifest.search("sfz");
        const auto midHits = manifest.search("mid");
        const bool searchOk = sfzHits.size() == 1
                              && sfzHits.front().relativePath.endsWithIgnoreCase(".sfz")
                              && midHits.size() == 1
                              && midHits.front().kind == LibraryItemKind::midiFile;

        check("Library_ScanContentRootFindsSfzAndMidi",
              added == 4 && rescanned == 0 && manifest.items().size() == 4 && idsLookStable
                  && ids == otherIds && searchOk);
    }

    // Missing content: deleting a file is reported by id and by relative path.
    {
        ScopedTempDir temp("Missing");

        const auto root = temp.dir.getChildFile("Content");
        populateContentRoot(root);

        LibraryManifest manifest;
        manifest.scanContentRoot(root, "Drums");

        LibraryItem builtIn;
        builtIn.id = "builtin.vocal";
        builtIn.name = "Vocal";
        manifest.addItem(builtIn);

        const auto before = manifest.findMissing(root);
        const bool initiallyComplete = before.missingIds.isEmpty() && before.missingPaths.isEmpty();

        const auto kickHits = manifest.search("kick");
        const juce::String kickId = kickHits.empty() ? juce::String() : kickHits.front().id;
        root.getChildFile("Drums/Kit/kick.sfz").deleteFile();

        const auto after = manifest.findMissing(root);
        const bool oneMissing = after.missingIds.size() == 1 && after.missingIds[0] == kickId
                                && after.missingPaths.size() == 1
                                && after.missingPaths[0] == "Drums/Kit/kick.sfz";

        const auto withoutRoot = manifest.findMissing(juce::File{});
        const bool allPathsMissing = withoutRoot.missingIds.size() == 4
                                     && withoutRoot.missingIds.indexOf("builtin.vocal") < 0;

        check("Library_MissingContentReported", initiallyComplete && oneMissing && allPathsMissing);
    }

    // Relink: point the entry at the moved file and clear the missing report.
    {
        ScopedTempDir temp("Relink");

        const auto root = temp.dir.getChildFile("Content");
        populateContentRoot(root);

        LibraryManifest manifest;
        manifest.scanContentRoot(root, "Drums");

        const auto kickId = idForRelativePath(manifest, "Drums/Kit/kick.sfz");
        const auto moved = root.getChildFile("Drums/Kit/kick.sfz")
                               .moveFileTo(root.getChildFile("Drums/Kit/kick_v2.sfz"));

        const bool relinked = manifest.relink(kickId, "Drums/Kit/kick_v2.sfz");
        const auto* relinkedItem = manifest.findById(kickId);
        const juce::String relinkedPath = relinkedItem != nullptr ? relinkedItem->relativePath
                                                                  : juce::String();

        const auto missing = manifest.findMissing(root);
        const bool unknownRejected = !manifest.relink("missing.id", "Drums/Kit/other.sfz");
        const bool emptyRejected = !manifest.relink(kickId, "   ");
        const auto* afterReject = manifest.findById(kickId);
        const bool pathKept = afterReject != nullptr
                              && afterReject->relativePath == "Drums/Kit/kick_v2.sfz";

        check("Library_RelinkUpdatesPath",
              moved && kickId.isNotEmpty() && relinked && relinkedPath == "Drums/Kit/kick_v2.sfz"
                  && missing.missingIds.isEmpty() && missing.missingPaths.isEmpty()
                  && unknownRejected && emptyRejected && pathKept);
    }

    // A neutral item writes its id and name only; no default values are invented.
    {
        LibraryManifest manifest;

        LibraryItem neutral;
        neutral.id = "neutral.item";
        neutral.name = "Neutral";
        manifest.addItem(neutral);

        const auto rootVar = manifest.toVar();
        auto* rootObject = rootVar.getDynamicObject();
        const bool versionOk = rootObject != nullptr
                               && static_cast<int>(rootObject->getProperty("version"))
                                      == LibraryManifest::kCurrentVersion;

        juce::var itemVar;
        bool oneItem = false;
        if (rootObject != nullptr) {
            auto* itemsArray = rootObject->getProperty("items").getArray();
            oneItem = itemsArray != nullptr && itemsArray->size() == 1;
            if (oneItem)
                itemVar = (*itemsArray)[0];
        }

        juce::DynamicObject::Ptr expected(new juce::DynamicObject());
        expected->setProperty("id", neutral.id);
        expected->setProperty("name", neutral.name);

        auto* itemObject = itemVar.getDynamicObject();
        const bool exactlyIdAndName = itemObject != nullptr
                                      && itemObject->getProperties().size() == 2
                                      && itemObject->hasProperty("id")
                                      && itemObject->hasProperty("name");
        const bool matches = exactlyIdAndName
                             && varsEqual(itemVar, juce::var(expected.get()));

        LibraryManifest bare;
        LibraryItem idOnly;
        idOnly.id = "bare.id";
        bare.addItem(idOnly);

        const auto bareVar = bare.toVar();
        const auto bareItemVar = bareVar["items"][0];
        auto* bareObject = bareItemVar.getDynamicObject();
        const bool bareIsIdOnly = bareObject != nullptr
                                  && bareObject->getProperties().size() == 1
                                  && bareObject->hasProperty("id");

        check("Library_NeutralItemWritesNothing",
              versionOk && oneItem && matches && bareIsIdOnly);
    }

    // Search: case insensitive over name, category and tags.
    {
        LibraryManifest manifest;

        LibraryItem piano;
        piano.id = "piano.salamander";
        piano.name = "Salamander Grand";
        piano.category = "Pianos";
        piano.kind = LibraryItemKind::instrument;
        piano.tags = { "piano", "acoustic" };

        LibraryItem bass;
        bass.id = "synth.surge.bass";
        bass.name = "Surge Bass";
        bass.category = "Synths";
        bass.tags = { "bass", "analog" };

        LibraryItem kit;
        kit.id = "drums.kit.rock";
        kit.name = "Rock Kit";
        kit.category = "Drums";
        kit.kind = LibraryItemKind::drumKit;
        kit.tags = { "acoustic" };

        const bool added = manifest.addItem(piano) && manifest.addItem(bass)
                           && manifest.addItem(kit);

        const bool byName = manifest.search("SALAMANDER").size() == 1;
        const bool byTag = manifest.search("Piano").size() == 1;
        const bool bySharedTag = manifest.search("ACOUSTIC").size() == 2;
        const bool byCategory = manifest.search("synth").size() == 1;
        const bool bySubstring = manifest.search("alam").size() == 1;
        const bool noHits = manifest.search("zzz").empty();
        const bool emptyQuery = manifest.search("   ").size() == 3;

        check("Library_SearchIsCaseInsensitiveAndTagAware",
              added && byName && byTag && bySharedTag && byCategory && bySubstring && noHits
                  && emptyQuery);
    }

    testOtherThreadsLeaveTheSharedLibraryAlone(check);
    testN6dNoteOffsetSurvivesSaveAndReload(check);
}

} // namespace kantus::tests
