#include "tests/LiveUiMainSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"
#include "ui/KomitesSettingsPanel.h"
#include "ui/KomitesUiModel.h"
#include "ui/MainComponent.h"
#include "ui/NormaLookAndFeel.h"

#include <cmath>
#include <optional>

namespace kantus::tests {

namespace {

namespace te = tracktion;

juce::String middleDot() { return juce::String::fromUTF8(" \xc2\xb7 "); }

te::AudioTrack* addOrdinaryTrack(AudioSession& session, const juce::String& name)
{
    return session.getProjectController().addAudioTrack(name);
}

komites::KomitesController::PlayerState playerStateFor(AudioSession& session, te::AudioTrack& track)
{
    if (auto* controller = session.getKomitesController())
        if (auto state = controller->getState(track))
            return *state;

    return {};
}

} // namespace

void runLiveUiMainSelfTests(AudioSession& session,
                            const std::function<void(const juce::String&, bool)>& check)
{
    using namespace kantus::komites;

    //==============================================================================================
    // 1. The Player tab hosts the Komites editor.
    //==============================================================================================
    {
        auto* controller = session.getKomitesController();
        auto* player = controller != nullptr ? controller->createPlayer("bass_slap") : nullptr;
        check("live-ui main: a player exists for the dock check", player != nullptr);

        if (player != nullptr) {
            MainComponent mainView(session);
            mainView.setHeadlessDialogMode(true);
            mainView.setSize(1600, 1000);
            mainView.selectTrackForTest(te::getAudioTracks(session.getEdit()).indexOf(player));

            mainView.clearDialogRequests();
            mainView.openKomitesPlayerEditor(*player);
            const bool headlessNoted = mainView.hasDialogRequest("komitesPlayerEditor")
                                       && !mainView.hasKomitesPlayerEditorForTest();

            mainView.openKomitesPlayerEditorForTest(*player);
            const bool hosted = mainView.hasKomitesPlayerEditorForTest()
                                && mainView.getKomitesPlayerEditorTrackIdForTest() == player->itemID;

            check("live-ui main: openKomitesPlayerEditor notes a dialog headless and hosts the view otherwise",
                  headlessNoted && hosted);
        }
    }

    //==============================================================================================
    // 2. The pill's text and its control bar slot.
    //==============================================================================================
    {
        MainComponent mainView(session);
        mainView.setHeadlessDialogMode(true);
        mainView.setSize(1600, 1000);
        mainView.resized();

        auto* service = session.getKomitesService();
        bool ok = service != nullptr;

        if (service != nullptr) {
            KomitesEngineService::Status stopped;
            stopped.state = KomitesEngineService::State::stopped;
            service->setStatusOverrideForScreenshot(stopped);
            mainView.refreshKomitesPillForTest();
            const auto offText = mainView.getKomitesPillTextForTest();
            ok = ok && offText.contains(juce::String("Komites") + middleDot() + "off");

            KomitesEngineService::Status ready;
            ready.state = KomitesEngineService::State::ready;
            ready.p95FrameMs = 29.0f;
            service->setStatusOverrideForScreenshot(ready);
            mainView.refreshKomitesPillForTest();
            const auto readyText = mainView.getKomitesPillTextForTest();
            ok = ok && readyText.contains(juce::String("Komites") + middleDot() + "29 ms");

            ok = ok && !mainView.getControlBarItemBounds("komitesLive").isEmpty();

            service->setStatusOverrideForScreenshot(std::nullopt);
        }

        check("live-ui main: the pill reads the service status and sits in the control bar", ok);
    }

    //==============================================================================================
    // 2b. The Control Bar fits a 1280 px window (Doc, overnight audit 2026-12-17): the starting
    //     bar shows every item, and the words of the Komites pill and the agent pill fit their
    //     slots in the button font, so nothing is squashed or cut.
    //==============================================================================================
    {
        MainComponent mainView(session);
        mainView.setHeadlessDialogMode(true);

        for (const int windowWidth : { 1280, 1366, 1440, 1600 }) {
            mainView.setSize(windowWidth, 900);
            mainView.resized();
            const bool all = mainView.getHiddenControlBarItemsForTest().isEmpty()
                             && !mainView.getControlBarItemBounds("masterVolume").isEmpty()
                             && !mainView.getControlBarItemBounds("komitesLive").isEmpty()
                             && !mainView.getControlBarItemBounds("agentPresence").isEmpty();
            check("live-ui main: the starting Control Bar shows every item at " + juce::String(windowWidth) + " px",
                  all);
        }

        mainView.setSize(1280, 900);
        mainView.resized();
        juce::TextButton probe;
        auto fits = [&](const juce::String& slotId, const juce::String& text) {
            const auto slot = mainView.getControlBarItemBounds(slotId);
            const auto font = mainView.getLookAndFeel().getTextButtonFont(probe, slot.getHeight());
            const float room = static_cast<float>(slot.getWidth())
                               - 2.0f * std::round(norma::core::space::s6);
            return !slot.isEmpty() && juce::GlyphArrangement::getStringWidth(font, text) <= room;
        };

        KomitesEngineService::Status status;
        juce::StringArray pillTexts;
        status.state = KomitesEngineService::State::notSetUp;
        pillTexts.add(ui::pillFor(status, 0).badge.full());
        status.state = KomitesEngineService::State::stopped;
        pillTexts.add(ui::pillFor(status, 0).badge.full());
        status.message = "CUDA out of memory. Close another app and retry.";
        pillTexts.add(ui::pillFor(status, 0).badge.full());
        status.state = KomitesEngineService::State::starting;
        status.progress = 1.0f;
        pillTexts.add(ui::pillFor(status, 0).badge.full());
        status.state = KomitesEngineService::State::restarting;
        status.retryInSeconds = 30.0;
        pillTexts.add(ui::pillFor(status, 0).badge.full());
        status.state = KomitesEngineService::State::ready;
        status.p95FrameMs = 120.0f;
        pillTexts.add(ui::pillFor(status, 0).badge.full());
        pillTexts.add(ui::pillFor(status, 99).badge.full());

        bool pillFits = true;
        for (const auto& text : pillTexts)
            pillFits = pillFits && fits("komitesLive", text);
        check("live-ui main: every Komites pill text fits its slot", pillFits);
        check("live-ui main: every agent pill text fits its slot",
              fits("agentPresence", "Agent: Off") && fits("agentPresence", "Agent: Read Only")
                  && fits("agentPresence", "Agent: Read and Write"));
    }

    //==============================================================================================
    // 3. Shift+R keeps the last pass on a player, and stays the capture command otherwise.
    //==============================================================================================
    {
        auto* controller = session.getKomitesController();
        auto* player = controller != nullptr ? controller->createPlayer("bass_slap") : nullptr;
        check("live-ui main: a player exists for the Shift+R check", player != nullptr);

        if (player != nullptr) {
            MainComponent mainView(session);
            mainView.setHeadlessDialogMode(true);
            mainView.setSize(1600, 1000);
            mainView.selectTrackForTest(te::getAudioTracks(session.getEdit()).indexOf(player));

            const auto shiftR = juce::KeyPress('R', juce::ModifierKeys::shiftModifier, 'R');
            const auto foldersBefore = session.getProjectController().getTakeFolders(*player);
            const bool handled = mainView.keyPressed(shiftR);
            const bool reported = mainView.getLastNoticeForTest() == "Nothing played yet.";
            const auto foldersAfter = session.getProjectController().getTakeFolders(*player);

            check("live-ui main: Shift+R on a player calls keepLast and reports nothing played",
                  handled && reported && foldersBefore.size() == foldersAfter.size());

            auto* ordinary = addOrdinaryTrack(session, "Ordinary Capture Track");
            bool captureOk = ordinary != nullptr;
            juce::String seen;

            if (ordinary != nullptr) {
                mainView.selectTrackForTest(te::getAudioTracks(session.getEdit()).indexOf(ordinary));

                session.forgetWhatWasPlayed(); // earlier suites played in this session
                CommandService service(session);
                const auto direct = service.execute("record.captureLastTake", juce::var());

                mainView.showNotice({});
                const bool ordinaryHandled = mainView.keyPressed(shiftR);
                const bool noticeOk = direct.status != "rejected"
                                       || mainView.getLastNoticeForTest() == "There is nothing to keep yet.";
                seen = direct.status + " '" + direct.errorMessage + "' / '" + mainView.getLastNoticeForTest() + "'";
                captureOk = ordinaryHandled && noticeOk
                            && mainView.getLastNoticeForTest() != "Nothing played yet.";
            }

            check("live-ui main: Shift+R on an ordinary track still runs the capture command (" + seen + ")", captureOk);

            if (ordinary != nullptr) {
                session.pushRetrospectiveAudioForTest(24000, 0.2f);
                mainView.keyPressed(shiftR);
                const auto first = mainView.getLastNoticeForTest();
                mainView.keyPressed(shiftR);
                const auto second = mainView.getLastNoticeForTest();
                check("live-ui main: Shift+R keeps your playing once, then says it is in the song",
                      first == "Kept what you played." && second == "That is already in the song."
                          && ordinary->getClips().size() == 1);
                session.forgetWhatWasPlayed();
            }
        }
    }

    //==============================================================================================
    // 4. The knob override drives only a selected player.
    //==============================================================================================
    {
        auto* controller = session.getKomitesController();
        auto* player = controller != nullptr ? controller->createPlayer("bass_slap") : nullptr;
        check("live-ui main: a player exists for the knob check", player != nullptr);

        if (player != nullptr) {
            MainComponent mainView(session);
            mainView.setHeadlessDialogMode(true);
            mainView.setSize(1600, 1000);
            mainView.selectTrackForTest(te::getAudioTracks(session.getEdit()).indexOf(player));

            const bool consumed = mainView.handleKomitesKnobForTest(21, 127);
            const auto state = playerStateFor(session, *player);
            const float followMax = ui::specFor(ui::Control::follow).maxValue;

            auto* ordinary = addOrdinaryTrack(session, "Ordinary Knob Track");
            bool ordinaryIgnored = false;

            if (ordinary != nullptr) {
                mainView.selectTrackForTest(te::getAudioTracks(session.getEdit()).indexOf(ordinary));
                ordinaryIgnored = ! mainView.handleKomitesKnobForTest(21, 127);
            }

            check("live-ui main: CC 21 sets follow on a player and is not consumed on an ordinary track",
                  consumed && std::abs(state.follow - followMax) < 1.0e-4f && ordinaryIgnored);
        }
    }

    //==============================================================================================
    // 5. A New Tracks request for a Komites player adds and selects it.
    //==============================================================================================
    {
        auto* controller = session.getKomitesController();
        check("live-ui main: the Komites controller exists", controller != nullptr);

        if (controller != nullptr) {
            MainComponent mainView(session);
            mainView.setHeadlessDialogMode(true);
            mainView.setSize(1600, 1000);

            const int before = controller->getPlayerTracks().size();

            NewTracksRequest request;
            request.kind = NewTracksRequest::Kind::komitesPlayer;
            request.komitesPresetId = "bass_slap";
            request.openKomitesEditor = false;
            mainView.applyNewTracksRequest(request);

            const auto tracks = te::getAudioTracks(session.getEdit());
            auto* selected = tracks.isEmpty() ? nullptr
                                             : tracks[juce::jlimit(0, tracks.size() - 1,
                                                                   mainView.getSelectedTrackIndexForTest())];
            const bool ok = controller->getPlayerTracks().size() == before + 1
                            && selected != nullptr && KomitesController::isPlayerTrack(*selected);
            check("live-ui main: applyNewTracksRequest adds and selects a Komites player", ok);

            // Drums and bass at once: the picked bass, the first drums, live, one undo step.
            auto& edit = session.getEdit();
            auto& undoManager = edit.getUndoManager();
            undo::sealOpenTransaction(edit);
            request.komitesDrumsAndBass = true;
            request.komitesStartLive = true;
            request.komitesStylePrompt = "picked bass, dry";
            mainView.applyNewTracksRequest(request);
            const auto players = controller->getPlayerTracks();
            bool pair = players.size() == before + 3 && undoManager.getUndoDescription() == "New Drums and Bass";

            if (pair) {
                const auto drums = controller->getState(*players[before + 1]);
                const auto bass = controller->getState(*players[before + 2]);
                pair = drums.has_value() && bass.has_value() && drums->role == "drums" && bass->role == "bass"
                       && bass->styleText == "picked bass, dry" && drums->styleText != bass->styleText
                       && session.getProjectController().isTrackMonitoring(*players[before + 1])
                       && session.getProjectController().isTrackMonitoring(*players[before + 2]);
            }

            check("live-ui main: New Tracks makes a drums and a bass player at once", pair);
            undoManager.undo();
            check("live-ui main: one undo removes both", controller->getPlayerTracks().size() == before + 1);
        }
    }

    //==============================================================================================
    // 6. The settings page reads the model and writes through the service.
    //==============================================================================================
    {
        NormaLookAndFeel laf;
        const auto root = juce::File::getSpecialLocation(juce::File::tempDirectory)
                              .getChildFile("KantusLiveUiMainTests")
                              .getChildFile(juce::Uuid().toString());
        root.createDirectory();
        const auto settingsFile = root.getChildFile("KomitesLive.xml");

        KomitesEngineService service(session.getEngine(), settingsFile);
        KomitesSettingsPanel panel(service, laf);

        const auto labels = panel.getRowLabelsForTesting();
        const auto fields = ui::settingsFields(service.getSettings());
        bool labelsOk = labels.size() == static_cast<int>(fields.size());

        for (std::size_t i = 0; labelsOk && i < fields.size(); ++i)
            labelsOk = labels[static_cast<int>(i)] == fields[i].label;

        const auto modelDir = root.getChildFile("Model");
        modelDir.createDirectory();
        panel.choosePathForTesting("modelDir", modelDir);
        const bool pathOk = panel.isRowOkForTesting("modelDir")
                            && panel.getRowValueForTesting("modelDir") == modelDir.getFullPathName()
                            && service.getSettings().modelDir == modelDir;

        panel.setStartWithKantusForTesting(false);
        const bool startupOk = ! service.getSettings().startAtLaunch
                               && ! KomitesEngineService::Settings::load(settingsFile).startAtLaunch;

        // L6: Voices 2 is available and writes through; Voices 1 puts it back.
        const bool twoClicked = panel.clickVoicesForTesting(2);
        const bool twoOk = twoClicked && service.getSettings().voices == 2
                           && KomitesEngineService::Settings::load(settingsFile).voices == 2;
        panel.clickVoicesForTesting(1);
        const bool oneOk = service.getSettings().voices == 1;
        check("live-ui main: Voices 2 is enabled and writes through, Voices 1 restores it",
              twoOk && oneOk);

        root.deleteRecursively();

        check("live-ui main: the settings page labels, paths and Start with Kantus write through",
              labelsOk && pathOk && startupOk);
    }
}

} // namespace kantus::tests
