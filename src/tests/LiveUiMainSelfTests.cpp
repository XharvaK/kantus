#include "tests/LiveUiMainSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/ProjectController.h"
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
            ok = ok && offText.contains(juce::String("Komites Live") + middleDot() + "off");

            KomitesEngineService::Status ready;
            ready.state = KomitesEngineService::State::ready;
            ready.p95FrameMs = 29.0f;
            service->setStatusOverrideForScreenshot(ready);
            mainView.refreshKomitesPillForTest();
            const auto readyText = mainView.getKomitesPillTextForTest();
            ok = ok && readyText.contains(juce::String("Komites Live") + middleDot() + "ready"
                                          + middleDot() + "29 ms");

            ok = ok && !mainView.getControlBarItemBounds("komitesLive").isEmpty();

            service->setStatusOverrideForScreenshot(std::nullopt);
        }

        check("live-ui main: the pill reads the service status and sits in the control bar", ok);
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
            const bool reported = mainView.getLastNoticeForTest() == "nothing_played";
            const auto foldersAfter = session.getProjectController().getTakeFolders(*player);

            check("live-ui main: Shift+R on a player calls keepLast and reports nothing played",
                  handled && reported && foldersBefore.size() == foldersAfter.size());

            auto* ordinary = addOrdinaryTrack(session, "Ordinary Capture Track");
            bool captureOk = ordinary != nullptr;

            if (ordinary != nullptr) {
                mainView.selectTrackForTest(te::getAudioTracks(session.getEdit()).indexOf(ordinary));

                CommandService service(session);
                const auto direct = service.execute("record.captureLastTake", juce::var());

                mainView.showNotice({});
                const bool ordinaryHandled = mainView.keyPressed(shiftR);
                const bool noticeOk = direct.status != "rejected"
                                       || mainView.getLastNoticeForTest() == "There is no take to capture.";
                captureOk = ordinaryHandled && noticeOk
                            && mainView.getLastNoticeForTest() != "nothing_played";
            }

            check("live-ui main: Shift+R on an ordinary track still runs the capture command", captureOk);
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
