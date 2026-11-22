#include "tests/DmdSpikeSelfTests.h"

#include "dsp/QuickSamplerPlugin.h"
#include "engine/AudioSession.h"
#include "engine/DrumMachineKitController.h"
#include "engine/ProjectController.h"

#include <juce_core/juce_core.h>

#include <memory>
#include <vector>

namespace kantus::tests {
namespace {

namespace te = tracktion;

std::vector<KitPad> makeTestPads()
{
    return {
        KitPad{36, "Kick", 0, DrumPiece::kick},
        KitPad{38, "Snare", 0, DrumPiece::snare},
        KitPad{42, "Closed Hat", 1, DrumPiece::hatClosed},
        KitPad{46, "Open Hat", 1, DrumPiece::hatOpen}
    };
}

const std::vector<int> kExpectedNotes { 36, 38, 42, 46 };
const std::vector<int> kExpectedChokes { 0, 0, 1, 1 };

QuickSamplerPlugin* findSampler(te::Track& track)
{
    for (auto* plugin : track.pluginList)
        if (auto* sampler = dynamic_cast<QuickSamplerPlugin*>(plugin))
            return sampler;

    return nullptr;
}

// Pad notes and choke groups in kit order, for comparing a kit before and after a save.
void collectPadData(const te::FolderTrack& kit, std::vector<int>& notes, std::vector<int>& chokes, int& samplerCount)
{
    notes.clear();
    chokes.clear();
    samplerCount = 0;

    for (auto* pad : DrumMachineKitController::findPadTracks(kit)) {
        notes.push_back(DrumMachineKitController::getPadNote(*pad));
        chokes.push_back(DrumMachineKitController::getChokeGroup(*pad));

        if (findSampler(*pad) != nullptr)
            ++samplerCount;
    }
}

// Structure, tags, Drummer retarget and the kit DrumMap, all on one fresh temporary edit.
void testStructureAndRetarget(AudioSession& session, const CheckFn& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    edit->getUndoManager().clearUndoHistory();

    const auto badNotes = std::vector<KitPad> { KitPad{36, "A"}, KitPad{36, "B"} };
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: duplicate pad notes are refused",
          DrumMachineKitController::createKit(*edit, "Bad Kit", badNotes) == nullptr);
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: empty pad list is refused",
          DrumMachineKitController::createKit(*edit, "Empty Kit", {}) == nullptr);

    auto* kit = DrumMachineKitController::createKit(*edit, "Test Kit", makeTestPads());
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: kit folder is tagged as a kit",
          kit != nullptr && DrumMachineKitController::isKitFolder(kit));

    if (kit == nullptr)
        return;

    auto* conductor = DrumMachineKitController::findConductor(*kit);
    const auto pads = DrumMachineKitController::findPadTracks(*kit);

    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: kit has a conductor and four pad tracks",
          conductor != nullptr && pads.size() == kExpectedNotes.size() && conductor->getParentFolderTrack() == kit);

    std::vector<int> notes;
    std::vector<int> chokes;
    int samplerCount = 0;
    collectPadData(*kit, notes, chokes, samplerCount);

    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: pads keep their notes in kit order",
          notes == kExpectedNotes);
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: pads keep their choke groups",
          chokes == kExpectedChokes);
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: every pad has a Quick Sampler",
          samplerCount == static_cast<int>(kExpectedNotes.size()));
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: a pad finds its kit",
          !pads.empty() && DrumMachineKitController::findKitForTrack(*pads[1]) == kit);

    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: kit folder resolves to conductor",
          DrumMachineKitController::resolveDrummerTarget(*kit) == conductor);
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: pad resolves to conductor",
          !pads.empty() && DrumMachineKitController::resolveDrummerTarget(*pads[0]) == conductor);
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: conductor resolves to itself",
          DrumMachineKitController::resolveDrummerTarget(*conductor) == conductor);

    auto* plain = te::getAudioTracks(*edit).getFirst();
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: a track outside the kit resolves to itself",
          plain != nullptr && plain != conductor && DrumMachineKitController::resolveDrummerTarget(*plain) == plain);

    const auto map = DrumMachineKitController::buildKitDrumMap(*kit);
    bool mapHasNotes = map.getEntries().size() == kExpectedNotes.size();
    for (int note : kExpectedNotes)
        mapHasNotes = mapHasNotes && map.containsNote(note);

    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: kit map lists the pad notes",
          mapHasNotes);
    check("DmdSpike_DrummerRegionRetargetsToConductorAndUsesKitMap: kit map resolves Drummer roles to pad notes",
          map.noteFor(DrumPiece::kick) == 36 && map.noteFor(DrumPiece::snare) == 38
              && map.noteFor(DrumPiece::hatOpen) == 46);
}

// createKit is one undo step, and the kit survives a bundle save and reload with its roles, notes and choke groups.
void testSaveReloadAndUndo(AudioSession& session, const CheckFn& check)
{
    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    ProjectController pc(session.getEngine(), *edit);
    edit->getUndoManager().clearUndoHistory();

    const auto tracksBefore = te::getAllTracks(*edit).size();
    const auto tracksWithKit = tracksBefore + 2 + static_cast<int>(kExpectedNotes.size()); // folder, conductor, pads

    auto* kit = DrumMachineKitController::createKit(*edit, "Undo Kit", makeTestPads());
    check("DmdSpike_SaveReloadAndSingleUndoStepIntegrity: kit adds its folder, conductor and pads",
          kit != nullptr && te::getAllTracks(*edit).size() == tracksWithKit);

    edit->getUndoManager().undo();
    check("DmdSpike_SaveReloadAndSingleUndoStepIntegrity: one undo removes the whole kit",
          te::getAllTracks(*edit).size() == tracksBefore && DrumMachineKitController::findKitFolders(*edit).empty());

    edit->getUndoManager().redo();
    check("DmdSpike_SaveReloadAndSingleUndoStepIntegrity: redo restores the whole kit",
          te::getAllTracks(*edit).size() == tracksWithKit && DrumMachineKitController::findKitFolders(*edit).size() == 1);

    const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("KantusDmdSpike_" + juce::String(juce::Time::currentTimeMillis()));
    tempDir.createDirectory();
    const auto bundleDir = tempDir.getChildFile("Bundle");

    const bool saved = pc.saveProjectBundle(bundleDir);
    std::unique_ptr<te::Edit> loaded;
    if (saved)
        loaded = pc.loadProjectBundle(bundleDir);

    check("DmdSpike_SaveReloadAndSingleUndoStepIntegrity: kit survives a bundle save and reload",
          loaded != nullptr);

    if (loaded != nullptr) {
        const auto kits = DrumMachineKitController::findKitFolders(*loaded);
        check("DmdSpike_SaveReloadAndSingleUndoStepIntegrity: one kit folder after reload",
              kits.size() == 1);

        if (kits.size() == 1) {
            const auto& reloaded = *kits.front();
            std::vector<int> notes;
            std::vector<int> chokes;
            int samplerCount = 0;
            collectPadData(reloaded, notes, chokes, samplerCount);

            check("DmdSpike_SaveReloadAndSingleUndoStepIntegrity: conductor role survives reload",
                  DrumMachineKitController::findConductor(reloaded) != nullptr);
            check("DmdSpike_SaveReloadAndSingleUndoStepIntegrity: pad notes survive reload",
                  notes == kExpectedNotes);
            check("DmdSpike_SaveReloadAndSingleUndoStepIntegrity: pad choke groups survive reload",
                  chokes == kExpectedChokes);
            check("DmdSpike_SaveReloadAndSingleUndoStepIntegrity: pad samplers survive reload",
                  samplerCount == static_cast<int>(kExpectedNotes.size()));
        }
    }

    tempDir.deleteRecursively();
}

} // namespace

void runDmdSpikeSelfTests(AudioSession& session, const CheckFn& check)
{
    testStructureAndRetarget(session, check);
    testSaveReloadAndUndo(session, check);
}

} // namespace kantus::tests
