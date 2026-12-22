#include "tests/LiveUiJamSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/ProjectController.h"
#include "engine/TempoMapController.h"
#include "ui/KomitesUiModel.h"
#include "ui/MainComponent.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/KomitesJamView.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <vector>

namespace kantus::tests {

namespace {

using namespace kantus::komites;

namespace te = tracktion;

constexpr double kRate = 48000.0;
constexpr int kBins = 120;
constexpr double kWindow = 120.0;

juce::AudioBuffer<float> tone (double seconds, double frequency, float amplitude)
{
    const int samples = static_cast<int> (std::lround (seconds * kRate));
    juce::AudioBuffer<float> buffer (1, samples);

    for (int i = 0; i < samples; ++i)
        buffer.setSample (0, i, amplitude * static_cast<float> (
                                     std::sin (juce::MathConstants<double>::twoPi * frequency
                                               * static_cast<double> (i) / kRate)));

    return buffer;
}

juce::AudioBuffer<float> clicks (double seconds, double bpm, float amplitude)
{
    const int samples = static_cast<int> (std::lround (seconds * kRate));
    juce::AudioBuffer<float> buffer (1, samples);
    buffer.clear();

    const double beat = 60.0 / bpm;
    const int burst = static_cast<int> (std::lround (0.01 * kRate));

    for (double t = 0.0; t < seconds; t += beat)
    {
        const int start = static_cast<int> (std::lround (t * kRate));

        for (int i = 0; i < burst && start + i < samples; ++i)
        {
            const float envelope = 1.0f - static_cast<float> (i) / static_cast<float> (burst);
            buffer.setSample (0, start + i,
                              amplitude * envelope
                                  * static_cast<float> (std::sin (juce::MathConstants<double>::twoPi
                                                                  * 1000.0
                                                                  * static_cast<double> (i) / kRate)));
        }
    }

    return buffer;
}

te::AudioTrack* trackNamed (te::Edit& edit, const juce::String& name)
{
    for (auto* track : te::getAudioTracks (edit))
        if (track != nullptr && track->getName() == name)
            return track;

    return nullptr;
}

} // namespace

void runLiveUiJamSelfTests (AudioSession& session,
                            const std::function<void (const juce::String&, bool)>& check)
{
    auto* controller = session.getKomitesController();
    auto& project = session.getProjectController();
    auto& edit = session.getEdit();

    check ("live-ui jam: the Komites controller exists", controller != nullptr);

    if (controller == nullptr)
        return;

    // keepJam cuts by the hub's rate; pin it so the sample counts are the 48 kHz ones.
    if (auto* service = session.getKomitesService())
        service->setDeviceFormat (kRate, 512);

    NormaLookAndFeel laf;

    //==============================================================================================
    // 1. The strip draws getJamOverview: 30 empty slices on the left with 90 s of history.
    //==============================================================================================
    {
        auto* player = controller->createPlayer ("bass_slap");
        check ("live-ui jam: a player exists for the overview check", player != nullptr);

        if (player != nullptr) {
            controller->injectJamHistoryForTesting (*player, tone (90.0, 220.0, 0.5f),
                                                    tone (90.0, 110.0, 0.4f), kRate);

            KomitesJamView view (session, laf, player->itemID);
            view.setSize (680, 440);
            view.refreshForTesting();

            const auto& you = view.getLaneForTesting (0);
            const auto& answer = view.getLaneForTesting (1);
            bool emptyLeft = you.size() == static_cast<size_t> (kBins)
                             && answer.size() == static_cast<size_t> (kBins);

            for (int i = 0; emptyLeft && i < 30; ++i)
                emptyLeft = you[static_cast<size_t> (i)] == 0.0f
                            && answer[static_cast<size_t> (i)] == 0.0f;

            const bool dataRight = emptyLeft && you[30] > 0.0f && you[kBins - 1] > 0.0f
                                   && answer[kBins - 1] > 0.0f;
            const bool secondsOk = std::abs (view.getSecondsForTesting() - 90.0) < 0.6;

            check ("live-ui jam: the strip shows 30 empty slices on the left at 120 bins",
                   emptyLeft && dataRight && secondsOk);
        }
    }

    //==============================================================================================
    // 2. No player: the line and the button. With a player: the You and Player rows.
    //==============================================================================================
    {
        KomitesJamView empty (session, laf, {});
        empty.setSize (680, 440);
        empty.refreshForTesting();

        check ("live-ui jam: without a player the tab says what it needs",
               ! empty.hasPlayerForTesting()
                   && empty.getEmptyTextForTesting() == "To jam, add a Magenta player."
                   && empty.isNewPlayerButtonVisibleForTesting());

        auto* player = controller->createPlayer ("bass_slap");
        auto* vocal = project.addAudioTrack ("Vocal");

        if (vocal != nullptr) {
            ProjectController::seedTrackInput (*vocal, { 0, false });
            project.setTrackMonitoring (*vocal, true);
        }

        bool rowsOk = false;

        if (player != nullptr && vocal != nullptr) {
            KomitesJamView view (session, laf, player->itemID);
            view.setSize (680, 440);
            view.refreshForTesting();

            const auto you = view.getYouTextForTesting();
            const auto playerText = view.getPlayerTextForTesting();
            juce::String style;

            // The Jam tab names the player's style in its own words (its text, else its
            // preset's prompt), not the "Komites · preset" line of the player's own tab.
            if (const auto state = controller->getState (*player))
            {
                style = state->styleText;

                if (style.isEmpty())
                    if (const auto* preset = KomitesPresets::find (state->presetId))
                        style = preset->prompt;
            }

            rowsOk = view.hasPlayerForTesting()
                     && you.contains ("Vocal") && you.contains ("Input 1")
                     && playerText.contains (player->getName())
                     && playerText.contains (style);
        }

        check ("live-ui jam: the You row lists Vocal and the Player row its name and style",
               rowsOk);
    }

    //==============================================================================================
    // 3. Keep: one undo step, a region on the track you sing on and a take of exactly the span.
    //==============================================================================================
    {
        auto* player = controller->createPlayer ("bass_slap");
        check ("live-ui jam: a player exists for the keep check", player != nullptr);

        if (player != nullptr) {
            KomitesJamView view (session, laf, player->itemID);
            view.setSize (680, 440);
            view.setKeepSecondsForTesting (30.0);

            juce::String notice;
            view.onNotice = [&notice] (const juce::String& text) { notice = text; };

            view.refreshForTesting();
            const bool noHistoryKept = view.clickKeepForTesting();
            const bool nothingPlayed = notice == "Nothing played yet. Play or sing first.";

            controller->injectJamHistoryForTesting (*player, tone (3.0, 220.0, 0.5f),
                                                    tone (3.0, 110.0, 0.4f), kRate);
            view.refreshForTesting();
            const bool shortKept = view.clickKeepForTesting();
            const auto shortTakes = project.getTakeFolders (*player);

            check ("live-ui jam: nothing played says so, and 3 seconds are kept whole",
                   ! noHistoryKept && nothingPlayed && shortKept && notice == "Kept all 3 s of the jam"
                       && shortTakes.size() == 1 && shortTakes[0].takes.size() == 1);
            edit.getUndoManager().undo();

            controller->injectJamHistoryForTesting (*player, tone (90.0, 220.0, 0.5f),
                                                    tone (90.0, 110.0, 0.4f), kRate);
            view.refreshForTesting();

            const int tracksBefore = te::getAudioTracks (edit).size();
            const auto foldersBefore = project.getTakeFolders (*player);

            const bool kept = view.clickKeepForTesting();
            const auto foldersAfter = project.getTakeFolders (*player);
            auto* vocal = trackNamed (edit, "Vocal"); // monitored, empty and clean since check 2

            bool trackOk = kept && vocal != nullptr && vocal->getClips().size() == 1
                           && std::abs (vocal->getClips().getFirst()->getPosition().getLength().inSeconds() - 30.0) < 0.01
                           && te::getAudioTracks (edit).size() == tracksBefore;
            bool takeOk = foldersAfter.size() == foldersBefore.size() + 1;

            if (takeOk) {
                const auto& folder = foldersAfter.back();
                takeOk = folder.takes.size() == 1 && folder.takes.front().name == "Jam";

                if (takeOk) {
                    juce::AudioFormatManager manager;
                    manager.registerBasicFormats();
                    std::unique_ptr<juce::AudioFormatReader> reader (
                        manager.createReaderFor (folder.takes.front().audioFile));

                    takeOk = reader != nullptr && reader->sampleRate == kRate
                             && reader->lengthInSamples
                                    == static_cast<juce::int64> (std::llround (30.0 * kRate));
                }
            }

            const bool noticeOk = notice == "Kept the last 30 s of the jam";
            const bool undoOk = edit.getUndoManager().getUndoDescription() == "Keep Jam";

            check ("live-ui jam: Keep 30 s adds a region on Vocal and a 30 s take in one step",
                   trackOk && takeOk && noticeOk && undoOk);

            edit.getUndoManager().undo();

            const int tracksAfterUndo = te::getAudioTracks (edit).size();
            const int foldersAfterUndo = static_cast<int> (project.getTakeFolders (*player).size());
            const bool undone = tracksAfterUndo == tracksBefore
                                 && foldersAfterUndo == static_cast<int> (foldersBefore.size())
                                 && vocal != nullptr && vocal->getClips().isEmpty();

            check ("live-ui jam: one undo removes the region and the take", undone);
        }
    }

    //==============================================================================================
    // 4. The tempo toggle: a 100 BPM click sets the project tempo.
    //==============================================================================================
    {
        auto* player = controller->createPlayer ("bass_slap");
        check ("live-ui jam: a player exists for the tempo check", player != nullptr);

        if (player != nullptr) {
            controller->injectJamHistoryForTesting (*player, clicks (90.0, 100.0, 0.9f),
                                                    tone (90.0, 82.4, 0.2f), kRate);

            KomitesJamView view (session, laf, player->itemID);
            view.setSize (680, 440);
            view.setKeepSecondsForTesting (30.0);
            view.setTempoToggleForTesting (true);

            juce::String notice;
            view.onNotice = [&notice] (const juce::String& text) { notice = text; };

            view.refreshForTesting();
            const bool kept = view.clickKeepForTesting();
            const bool said = notice.startsWith ("Kept the last 30 s of the jam") && notice.contains ("finding its tempo");
            const auto takeSeconds = [&]
            {
                const auto folders = project.getTakeFolders (*player);

                if (folders.empty())
                    return 0.0;

                const auto& take = folders.back().takes.back();
                const auto timeOf = [&] (double beat) { return edit.tempoSequence.toTime (te::BeatPosition::fromBeats (beat)).inSeconds(); };
                return timeOf (take.startBeat + take.lengthBeats) - timeOf (take.startBeat);
            };
            const auto until = juce::Time::getMillisecondCounter() + 60000u;

            while (controller->isListeningForJamTempo() && juce::Time::getMillisecondCounter() < until)
                juce::MessageManager::getInstance()->runDispatchLoopUntil (20);

            TempoMapController tempoMap (edit);
            const double bpm = tempoMap.getBpmAtBeat (0.0);

            check ("live-ui jam: the tempo toggle sets the project to the jam's 100 BPM",
                   kept && said && std::abs (bpm - 100.0) <= 1.0
                       && notice.startsWith ("Kept the last 30 s of the jam") && notice.contains ("at 100 BPM"));
            check ("live-ui jam: a player's take is as long at the new tempo as it was in the jam",
                   std::abs (takeSeconds() - 30.0) < 0.02);
            {
                // The clicks come every 0.6 s from the jam's start, so its start is on a beat too.
                const auto folders = project.getTakeFolders (*player);
                const double beat = folders.empty() ? 0.5 : folders.back().takes.back().startBeat;
                check ("live-ui jam: its beats fall on the song's beats", std::abs (beat - std::round (beat)) < 0.06);
            }
            check ("live-ui jam: keeping it at its tempo is one step",
                   edit.getUndoManager().getUndoDescription() == "Keep Jam" && edit.getUndoManager().undo()
                       && std::abs (tempoMap.getBpmAtBeat (0.0) - 100.0) > 1.0 && takeSeconds() < 0.01);
            edit.getUndoManager().redo();
        }
    }

    // 4b. With nothing in the song the jam sets the tempo by itself, and not once there is music.
    {
        AudioSession empty (false);
        empty.getProjectController().resetToEmptyProject (empty.getPluginHostManager());
        auto* voice = empty.getProjectController().addAudioTrack ("Voice");
        KomitesJamView view (empty, laf, {});
        view.refreshForTesting();
        const bool onAtFirst = view.isTempoToggleOnForTesting();

        if (voice != nullptr)
            voice->insertNewClip (te::TrackItem::Type::midi, { te::TimePosition(), te::TimePosition::fromSeconds (2.0) }, nullptr);

        view.refreshForTesting();
        check ("live-ui jam: an empty song takes the jam's tempo, a song with music keeps its own",
               onAtFirst && voice != nullptr && ! view.isTempoToggleOnForTesting());
        view.setTempoToggleForTesting (true);
        view.refreshForTesting();
        check ("live-ui jam: a choice stays", view.isTempoToggleOnForTesting());
    }

    //==============================================================================================
    // 5. The Jam command: on, the tab present, and transport play ends both. It is in the menus,
    //    not on the Control Bar.
    //==============================================================================================
    {
        auto* player = controller->createPlayer ("bass_slap");
        check ("live-ui jam: a player exists for the Jam button check", player != nullptr);

        if (player != nullptr) {
            MainComponent mainView (session);
            mainView.setHeadlessDialogMode (true);
            mainView.setSize (1600, 1000);
            mainView.selectTrackForTest (te::getAudioTracks (edit).indexOf (player));

            auto* service = session.getKomitesService();
            const auto& registry = mainView.getCommandRegistry();
            const bool offBar = mainView.getControlBarItemBounds ("komitesJam").isEmpty()
                                && ! registry.isChecked ("kantus.komites.jam");

            mainView.toggleJamForTest();
            const bool onOk = service != nullptr && service->isJam()
                              && mainView.hasJamTabForTest()
                              && registry.isChecked ("kantus.komites.jam");

            edit.getTransport().play (false);
            mainView.runJamFollowTickForTest();
            const bool offOk = service != nullptr && ! service->isJam()
                               && ! mainView.hasJamTabForTest();
            const bool disabledOk = ! registry.isEnabled ("kantus.komites.jam");

            edit.getTransport().stop (false, false);
            mainView.runJamFollowTickForTest();
            const bool enabledOk = registry.isEnabled ("kantus.komites.jam");

            check ("live-ui jam: the Jam command turns Jam on and transport play ends it",
                   offBar && onOk && offOk && disabledOk && enabledOk);
        }

        edit.getTransport().stop (false, false);
    }

    //==============================================================================================
    // 6. The Launchkey pads: note 38 toggles Tacet, its halves and other notes pass through.
    //==============================================================================================
    {
        auto* player = controller->createPlayer ("bass_slap");
        check ("live-ui jam: a player exists for the pad check", player != nullptr);

        if (player != nullptr) {
            MainComponent mainView (session);
            mainView.setHeadlessDialogMode (true);
            mainView.setSize (1600, 1000);
            mainView.selectTrackForTest (te::getAudioTracks (edit).indexOf (player));

            const bool before = controller->getState (*player)->tacet;
            const bool pressed = mainView.handleKomitesNoteForTest (10, 38, 100);
            const bool after = controller->getState (*player)->tacet;
            const bool released = mainView.handleKomitesNoteForTest (10, 38, 0);

            const bool tacetToggled = pressed && released && after != before;

            const bool wrongChannel = ! mainView.handleKomitesNoteForTest (1, 38, 100);
            const bool otherNote = ! mainView.handleKomitesNoteForTest (10, 40, 100);

            mainView.showNotice ({});
            const bool keepPressed = mainView.handleKomitesNoteForTest (10, 39, 100);
            const bool keepReported = mainView.getLastNoticeForTest() == "Nothing played yet.";

            check ("live-ui jam: pad 38 toggles Tacet and only the pad notes on channel 10 are consumed",
                   tacetToggled && wrongChannel && otherNote && keepPressed && keepReported);
        }
    }

    //==============================================================================================
    // 7. No row label is cut at the default dock width, at 100 % and 200 %.
    //==============================================================================================
    {
        auto* player = controller->createPlayer ("bass_slap");
        check ("live-ui jam: a player exists for the label check", player != nullptr);

        if (player != nullptr) {
            KomitesJamView view (session, laf, player->itemID);

            auto fits = [&view, &laf]() {
                const auto texts = view.getRowLabelTextsForTesting();
                const auto bounds = view.getRowLabelBoundsForTesting();
                const auto font = laf.makeFont (norma::core::text::body);
                bool ok = texts.size() == static_cast<int> (bounds.size()) && ! texts.isEmpty();

                for (int i = 0; ok && i < texts.size(); ++i)
                    ok = juce::GlyphArrangement::getStringWidth (font, texts[i])
                         <= static_cast<float> (bounds[static_cast<size_t> (i)].getWidth());

                return ok;
            };

            view.setSize (680, 440);
            view.refreshForTesting();
            const bool at100 = fits();

            view.setTransform (juce::AffineTransform::scale (2.0f));
            view.resized();
            view.refreshForTesting();
            const bool at200 = fits();
            view.setTransform (juce::AffineTransform());

            check ("live-ui jam: the row labels fit their column at 100 % and 200 %",
                   at100 && at200);
        }
    }
}

} // namespace kantus::tests
