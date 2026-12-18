#include "tests/LiveUiSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/CycleController.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesPresets.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/SessionSafety.h"
#include "ui/KomitesUiModel.h"
#include "ui/MainComponent.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ArrangeTimelineComponent.h"
#include "ui/views/KomitesPlayerEditorView.h"
#include "ui/views/SectionBandView.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <cmath>
#include <memory>

namespace kantus::tests {

namespace {

juce::String utf8 (const char* text) { return juce::String::fromUTF8 (text); }

juce::String dot()      { return utf8 (" \xc2\xb7 "); }
juce::String enDash()   { return utf8 ("\xe2\x80\x93"); }
juce::String live()     { return utf8 ("\xe2\x97\x8f"); }
juce::String waiting()  { return utf8 ("\xe2\x97\x90"); }
juce::String late()     { return utf8 ("\xe2\x96\xb2"); }
juce::String stopped()  { return utf8 ("\xe2\x9c\x95"); }
juce::String off()      { return utf8 ("\xe2\x97\x8b"); }
juce::String comped()   { return utf8 ("\xe2\x9c\x93"); }
juce::String takes()    { return utf8 ("\xe2\x96\xb6"); }
juce::String nothing()  { return utf8 ("\xe2\x97\x87"); }
juce::String inComp()   { return utf8 ("\xe2\x98\x85"); }

bool nearly (float a, float b, float tolerance = 1.0e-4f)
{
    return std::abs (a - b) <= tolerance;
}

juce::MouseEvent makeLiveUiMouseEvent (juce::Component& target,
                                       juce::Point<int> pos,
                                       juce::Point<int> downPos,
                                       juce::ModifierKeys mods = {})
{
    const auto now = juce::Time::getCurrentTime();
    return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), pos.toFloat(),
                             mods, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, &target, &target, now,
                             downPos.toFloat(), now, 1, false);
}

juce::StringArray roleNames()
{
    juce::StringArray names;
    names.add ("bass");
    names.add ("drums");
    names.add ("other");
    names.add ("bass+drums");
    names.add ("bass+other");
    names.add ("drums+other");
    names.add ("bass+drums+other");
    return names;
}

juce::StringArray listenIds (const juce::Array<kantus::komites::ui::ListenRow>& rows)
{
    juce::StringArray ids;

    for (const auto& row : rows)
        ids.add (row.trackId);

    return ids;
}

kantus::komites::ui::ListenSource makeSource (const char* id, const char* name, bool player, bool live)
{
    kantus::komites::ui::ListenSource source;
    source.trackId = id;
    source.name = name;
    source.isPlayer = player;
    source.isLive = live;
    return source;
}

bool writeToneWav (const juce::File& file, double seconds)
{
    constexpr double sampleRate = 44100.0;

    file.deleteFile();
    auto output = file.createOutputStream();

    if (output == nullptr || ! output->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream (std::move (output));
    juce::WavAudioFormat wav;
    const auto options = juce::AudioFormatWriterOptions()
                             .withSampleRate (sampleRate)
                             .withNumChannels (1)
                             .withBitsPerSample (16);
    auto writer = wav.createWriterFor (stream, options);

    if (writer == nullptr)
        return false;

    const int numSamples = static_cast<int> (seconds * sampleRate);
    juce::AudioBuffer<float> buffer (1, numSamples);

    for (int i = 0; i < numSamples; ++i)
    {
        const double phase = 2.0 * juce::MathConstants<double>::pi * 440.0
                             * static_cast<double> (i) / sampleRate;
        buffer.setSample (0, i, static_cast<float> (0.5 * std::sin (phase)));
    }

    return writer->writeFromAudioSampleBuffer (buffer, 0, numSamples);
}

void runDockViewChecks (AudioSession& session,
                        const std::function<void (const juce::String&, bool)>& check)
{
    using namespace kantus::komites;

    auto* controller = session.getKomitesController();
    auto* service = session.getKomitesService();
    auto& project = session.getProjectController();
    auto& edit = session.getEdit();
    auto& undoManager = edit.getUndoManager();

    check ("live-ui: dock setup has a controller and a service",
           controller != nullptr && service != nullptr);

    if (controller == nullptr || service == nullptr)
        return;

    NormaLookAndFeel laf;
    juce::StringArray addedIds;

    auto createPlayer = [&] () -> te::AudioTrack*
    {
        auto* player = controller->createPlayer ("bass_slap");

        if (player != nullptr)
            addedIds.add (player->itemID.toString());

        return player;
    };

    // 1. Header.
    {
        auto* player = createPlayer();

        if (player == nullptr)
        {
            check ("live-ui: dock header player exists", false);
        }
        else
        {
            const auto playerId = player->itemID.toString();

            {
                KomitesPlayerEditorView view (session, *player, laf);
                view.setSize (1400, 340);
                view.refreshForTesting();

                ui::TrackFacts facts;
                facts.live = KomitesEngineService::PlayerLiveState::off;
                const auto expected = ui::trackStateFor (facts);

                check ("live-ui: dock header shows the model state for a new player",
                       view.getHeaderStateTextForTesting() == expected.full()
                           && view.getHeaderStateTextForTesting().contains ("No takes yet"));

                service->setLiveStateOverrideForScreenshot (playerId,
                                                            KomitesEngineService::PlayerLiveState::live);
                project.setTrackMonitoring (*player, true);
                view.refreshForTesting();

                ui::TrackFacts liveFacts;
                liveFacts.live = KomitesEngineService::PlayerLiveState::live;
                const auto liveBadge = ui::trackStateFor (liveFacts);

                check ("live-ui: dock header shows the live state and glyph",
                       view.getHeaderStateTextForTesting() == liveBadge.full()
                           && view.getHeaderStateTextForTesting().contains ("Live"));

                const auto status = service->getStatus();
                const double blockMs = edit.engine.getDeviceManager().getBlockSizeMs();

                check ("live-ui: dock headroom text is the model's line",
                       view.getHeadroomTextForTesting()
                           == ui::headroomLine (status.p95FrameMs, blockMs, 0.0, status.lateFrames));
            }

            project.deleteTrack (*player);
            controller->pumpCapture();
        }
    }

    // 2. Roles.
    {
        auto* player = createPlayer();

        if (player == nullptr)
        {
            check ("live-ui: dock role player exists", false);
        }
        else
        {
            {
                KomitesPlayerEditorView view (session, *player, laf);
                view.setSize (1400, 340);
                view.refreshForTesting();

                view.pressRoleForTesting (ui::RoleToggle::drums);
                auto state = controller->getState (*player);
                check ("live-ui: dock drums joins the bass role",
                       state.has_value() && state->role == "bass+drums");

                const bool undone = undoManager.undo();
                auto back = controller->getState (*player);
                check ("live-ui: dock role change is one undo step",
                       undone && back.has_value() && back->role == "bass");

                view.refreshForTesting();
                view.pressRoleForTesting (ui::RoleToggle::autoRole);
                auto autoState = controller->getState (*player);
                check ("live-ui: dock Auto clears the role",
                       autoState.has_value() && autoState->role.isEmpty());

                const bool autoUndone = undoManager.undo();
                auto autoBack = controller->getState (*player);
                check ("live-ui: dock Auto change is one undo step",
                       autoUndone && autoBack.has_value() && autoBack->role == "bass");
            }

            project.deleteTrack (*player);
            controller->pumpCapture();
        }
    }

    // 3. Controls.
    {
        auto* player = createPlayer();

        if (player == nullptr)
        {
            check ("live-ui: dock control player exists", false);
        }
        else
        {
            {
                KomitesPlayerEditorView view (session, *player, laf);
                view.setSize (1400, 340);
                view.refreshForTesting();

                const auto before = controller->getState (*player);
                check ("live-ui: dock control player has a state", before.has_value());

                view.setControlPercentForTesting (ui::Control::follow, 75.0f);
                auto after = controller->getState (*player);
                check ("live-ui: dock control percent applies fromPercent",
                       after.has_value()
                           && std::abs (after->follow - ui::fromPercent (ui::Control::follow, 75.0f))
                                  < 1.0e-5f);

                const bool undone = undoManager.undo();
                auto back = controller->getState (*player);
                check ("live-ui: dock control gesture is one undo step",
                       undone && before.has_value() && back.has_value()
                           && std::abs (back->follow - before->follow) < 1.0e-5f);

                view.refreshForTesting();
                view.setControlPercentForTesting (ui::Control::mirror, 0.0f);
                auto mirrorState = controller->getState (*player);
                check ("live-ui: dock mirror at 0% is -1",
                       mirrorState.has_value() && std::abs (mirrorState->mirror + 1.0f) < 1.0e-5f);
            }

            project.deleteTrack (*player);
            controller->pumpCapture();
        }
    }

    // 4. Style text.
    {
        auto* player = createPlayer();

        if (player == nullptr)
        {
            check ("live-ui: dock style player exists", false);
        }
        else
        {
            {
                KomitesPlayerEditorView view (session, *player, laf);
                view.setSize (1400, 340);
                view.refreshForTesting();

                view.setStyleTextForTesting ("motown bass guitar, round");
                auto state = controller->getState (*player);
                check ("live-ui: dock style text commits to the state",
                       state.has_value() && state->styleText == "motown bass guitar, round");
            }

            project.deleteTrack (*player);
            controller->pumpCapture();
        }
    }

    // 5. Listens to.
    {
        auto* player = createPlayer();
        auto* first = project.addAudioTrack ("Dock Listen One");
        auto* second = project.addAudioTrack ("Dock Listen Two");
        auto* bus = project.addAuxBusTrack ("Dock Listen Bus", project.allocateNextAuxBusNumber());

        if (first != nullptr)
            addedIds.add (first->itemID.toString());

        if (second != nullptr)
            addedIds.add (second->itemID.toString());

        if (bus != nullptr)
            addedIds.add (bus->itemID.toString());

        if (player == nullptr || first == nullptr || second == nullptr || bus == nullptr)
        {
            check ("live-ui: dock listen tracks exist", false);
        }
        else
        {
            {
                KomitesPlayerEditorView view (session, *player, laf);
                view.setSize (1400, 340);
                view.refreshForTesting();

                juce::StringArray expectedNames;

                for (auto* other : te::getAudioTracks (edit))
                    if (other != nullptr && other->itemID != player->itemID
                        && ! ProjectController::isAuxBusTrack (*other))
                        expectedNames.add (other->getName());

                const auto names = view.getListenRowNamesForTesting();
                check ("live-ui: dock listen rows list ordinary tracks only",
                       names == expectedNames && names.contains ("Dock Listen One")
                           && names.contains ("Dock Listen Two")
                           && ! names.contains ("Dock Listen Bus")
                           && ! names.contains (player->getName()));

                view.toggleListenForTesting (first->itemID.toString());
                auto state = controller->getState (*player);

                juce::StringArray otherIds;

                for (auto* other : te::getAudioTracks (edit))
                    if (other != nullptr && other->itemID != player->itemID
                        && other->itemID != first->itemID
                        && ! ProjectController::isAuxBusTrack (*other))
                        otherIds.add (other->itemID.toString());

                check ("live-ui: dock unticking the first track leaves exactly the other tracks",
                       state.has_value() && state->listensTo == otherIds
                           && state->listensTo.contains (second->itemID.toString())
                           && ! state->listensTo.contains (first->itemID.toString()));

                view.toggleListenForTesting (first->itemID.toString());
                auto restored = controller->getState (*player);
                check ("live-ui: dock ticking the first track back listens to everything else",
                       restored.has_value() && restored->listensTo.isEmpty());
            }
        }
    }

    // 6. Details.
    {
        auto* player = createPlayer();

        if (player == nullptr)
        {
            check ("live-ui: dock details player exists", false);
        }
        else
        {
            {
                KomitesPlayerEditorView view (session, *player, laf);
                view.setSize (1400, 340);
                view.refreshForTesting();

                check ("live-ui: dock details start closed", ! view.isDetailsOpenForTesting());
                view.setDetailsOpenForTesting (true);
                check ("live-ui: dock details open", view.isDetailsOpenForTesting());

                view.setSize (1400, 340);
                const auto wide = view.createComponentSnapshot (view.getLocalBounds(), true, 1.0f);
                view.setSize (1000, 340);
                const auto narrow = view.createComponentSnapshot (view.getLocalBounds(), true, 1.0f);

                check ("live-ui: dock details paint at both widths",
                       wide.isValid() && narrow.isValid()
                           && wide.getWidth() == 1400 && narrow.getWidth() == 1000);
            }

            project.deleteTrack (*player);
            controller->pumpCapture();
        }
    }

    // 7. Takes.
    {
        auto* player = createPlayer();

        const auto tempDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                 .getChildFile ("kantus-live-ui-dock-" + juce::Uuid().toString());
        const bool madeDir = tempDir.createDirectory().wasOk();
        const auto firstWav = tempDir.getChildFile ("Take 1.wav");
        const auto secondWav = tempDir.getChildFile ("Take 2.wav");
        const bool madeWavs = writeToneWav (firstWav, 0.25) && writeToneWav (secondWav, 0.25);

        if (player == nullptr || ! madeDir || ! madeWavs)
        {
            check ("live-ui: dock take files exist", false);
        }
        else
        {
            ProjectController::TakeInfo first { "Take 1", firstWav, {}, 0, 0.0, 4.0 };
            ProjectController::TakeInfo second { "Take 2", secondWav, {}, 0, 0.0, 4.0 };
            const auto folderId = project.addTakeToRegionFolder (
                *player, {}, first, ProjectController::TakeFolderKind::audio);
            project.addTakeToRegionFolder (
                *player, folderId, second, ProjectController::TakeFolderKind::audio);

            {
                KomitesPlayerEditorView view (session, *player, laf);
                view.setSize (1400, 340);
                view.refreshForTesting();

                check ("live-ui: dock take rows show newest first",
                       view.getTakeRowTitlesForTesting()
                           == juce::StringArray { "Take 2", "Take 1" });
            }

            project.deleteTrack (*player);
            controller->pumpCapture();
        }

        tempDir.deleteRecursively();
    }

    // 8. Keep last pass.
    {
        auto* player = createPlayer();

        if (player == nullptr)
        {
            check ("live-ui: dock keep-last player exists", false);
        }
        else
        {
            {
                KomitesPlayerEditorView view (session, *player, laf);
                view.setSize (1400, 340);
                view.refreshForTesting();

                const auto takeCountBefore = view.getTakeRowTitlesForTesting().size();
                juce::String error;
                const bool kept = view.clickKeepLastForTesting (error);

                check ("live-ui: dock keep last on an idle player fails with a reason",
                       ! kept && error.isNotEmpty()
                           && view.getTakeRowTitlesForTesting().size() == takeCountBefore);
            }

            project.deleteTrack (*player);
            controller->pumpCapture();
        }
    }

    // 9. Removed track.
    {
        auto* player = createPlayer();

        if (player == nullptr)
        {
            check ("live-ui: dock removed player exists", false);
        }
        else
        {
            {
                KomitesPlayerEditorView view (session, *player, laf);
                view.setSize (1400, 340);
                view.refreshForTesting();

                project.deleteTrack (*player);
                view.refreshForTesting();

                const auto snapshot = view.createComponentSnapshot (view.getLocalBounds(), true, 1.0f);

                check ("live-ui: dock removed player says so",
                       view.getHeaderStateTextForTesting() == "This player was removed.");
                check ("live-ui: dock removed player paints", snapshot.isValid());
            }

            controller->pumpCapture();
        }
    }

    // 10. Sections in the Plays column. Earlier suites can leave markers in the shared Edit
    //     (phase2 leaves three), and these checks are about exactly the two added here.
    for (const auto& leftover : MarkerController::getMarkers (edit))
        MarkerController::remove (edit, leftover.markerId);
    const auto introMarker = MarkerController::add (edit, "Intro", 0.0, 16.0);
    const auto verseMarker = MarkerController::add (edit, "Verse", 16.0, 16.0);

    {
        auto* player = createPlayer();

        if (player == nullptr || ! introMarker.ok || ! verseMarker.ok)
        {
            check ("live-ui: dock section player exists", false);
        }
        else
        {
            {
                KomitesPlayerEditorView view (session, *player, laf);
                view.setSize (1400, 340);
                view.refreshForTesting();

                check ("live-ui: dock sections list both with their bar ranges",
                       view.hasSectionListForTesting()
                           && view.getSectionNamesForTesting() == juce::StringArray { "Intro", "Verse" }
                           && view.getSectionBarRangesForTesting()
                                  == juce::StringArray { "bars 1" + enDash() + "4",
                                                        "bars 5" + enDash() + "8" });

                const auto markerId = verseMarker.markerId;
                view.setSectionStyleForTesting (1, "wide strings");

                auto state = controller->getState (*player);
                bool stored = false;

                if (state.has_value())
                    for (const auto& section : state->sections)
                        if (section.markerId == markerId)
                            stored = section.styleText == "wide strings";

                check ("live-ui: dock section style stores on its section", stored);

                const bool undone = undoManager.undo();
                auto back = controller->getState (*player);
                bool gone = back.has_value();

                if (back.has_value())
                    for (const auto& section : back->sections)
                        if (section.markerId == markerId && section.styleText.isNotEmpty())
                            gone = false;

                check ("live-ui: dock section style is one undo step", undone && gone);

                view.refreshForTesting();
                view.toggleSectionTacetForTesting (1);

                auto tacetState = controller->getState (*player);
                bool tacet = false;

                if (tacetState.has_value())
                    for (const auto& section : tacetState->sections)
                        if (section.markerId == markerId)
                            tacet = section.tacet;

                check ("live-ui: dock section Tacet toggles the section", tacet);
            }

            project.deleteTrack (*player);
            controller->pumpCapture();
        }
    }

    MarkerController::remove (edit, introMarker.markerId);
    MarkerController::remove (edit, verseMarker.markerId);

    // 11. No sections: the list is absent.
    {
        auto* player = createPlayer();

        if (player == nullptr)
        {
            check ("live-ui: dock no-sections player exists", false);
        }
        else
        {
            {
                KomitesPlayerEditorView view (session, *player, laf);
                view.setSize (1400, 340);
                view.refreshForTesting();

                check ("live-ui: dock has no section list without sections",
                       ! view.hasSectionListForTesting()
                           && view.getSectionNamesForTesting().isEmpty());
            }

            project.deleteTrack (*player);
            controller->pumpCapture();
        }
    }

    // 12. Ask Auris for 2 takes.
    {
        auto* player = createPlayer();

        if (player == nullptr)
        {
            check ("live-ui: dock ask-auris player exists", false);
        }
        else
        {
            {
                auto& transport = edit.getTransport();
                const auto oldRange = transport.getLoopRange();
                const bool oldLooping = transport.looping.get();
                const auto playerId = player->itemID.toString();

                KomitesPlayerEditorView view (session, *player, laf);
                view.setSize (1400, 340);
                view.refreshForTesting();

                view.setAgentState (false, false);
                check ("live-ui: Ask Auris needs a connection",
                       ! view.isAskAurisEnabledForTesting()
                           && view.getAskAurisTooltipForTesting() == "Auris is not connected");

                view.setAgentState (true, false);
                check ("live-ui: Ask Auris needs Read and Write",
                       ! view.isAskAurisEnabledForTesting()
                           && view.getAskAurisTooltipForTesting()
                                  == "Auris can only read: switch her to Read and Write");

                view.setAgentState (true, true);
                transport.looping = false;
                view.refreshForTesting();

                check ("live-ui: Ask Auris needs Cycle on",
                       ! view.isAskAurisEnabledForTesting()
                           && view.getAskAurisTooltipForTesting()
                                  == "Turn Cycle on over the bars for the takes");

                transport.setLoopRange ({ edit.tempoSequence.toTime (te::BeatPosition::fromBeats (16.0)),
                                          edit.tempoSequence.toTime (te::BeatPosition::fromBeats (32.0)) });
                transport.looping = true;
                view.refreshForTesting();

                check ("live-ui: Ask Auris needs the player live",
                       ! view.isAskAurisEnabledForTesting()
                           && view.getAskAurisTooltipForTesting() == "Turn the player live first (I)");

                service->setLiveStateOverrideForScreenshot (
                    playerId, KomitesEngineService::PlayerLiveState::live);
                view.refreshForTesting();

                check ("live-ui: Ask Auris is enabled when every condition holds",
                       view.isAskAurisEnabledForTesting()
                           && view.getAskAurisTooltipForTesting().isEmpty());

                juce::String sentText, sentTrack;
                view.onAskAuris = [&sentText, &sentTrack] (const juce::String& text,
                                                           const juce::String& trackId)
                {
                    sentText = text;
                    sentTrack = trackId;
                };

                view.clickAskAurisForTesting();

                const auto expected = "Play two contrasting takes on " + player->getName()
                                      + " over the cycle (bars 5" + enDash() + "8): pick two "
                                        "styles that differ in feel, set them as lap styles with "
                                        "live.set, arm the player and record two laps, then tell "
                                        "me each style in one sentence.";

                check ("live-ui: Ask Auris hands over the message and the track",
                       sentText == expected && sentTrack == playerId);

                transport.setLoopRange (oldRange);
                transport.looping = oldLooping;
                service->setLiveStateOverrideForScreenshot (
                    playerId, KomitesEngineService::PlayerLiveState::off);
            }

            project.deleteTrack (*player);
            controller->pumpCapture();
        }
    }

    // 13. Clip styles.
    {
        auto* player = createPlayer();

        const auto root = juce::File::getSpecialLocation (juce::File::tempDirectory)
                              .getChildFile ("kantus-live-ui-clips-" + juce::Uuid().toString());
        const auto sourceFolder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                      .getChildFile ("kantus-live-ui-clip-source-" + juce::Uuid().toString());
        const auto madeRoot = root.createDirectory().wasOk()
                              && sourceFolder.createDirectory().wasOk();
        const auto sourceWav = sourceFolder.getChildFile ("guitar.wav");
        const auto madeWav = madeRoot && writeToneWav (sourceWav, 0.25);
        const auto projectFile = root.getChildFile ("Clip Test.kantus");
        const auto oldProjectFile = session.getSessionSafety().getProjectFile();
        session.getSessionSafety().setProjectFile (projectFile);

        if (player == nullptr || ! madeWav)
        {
            check ("live-ui: dock clip player and file exist", false);
        }
        else
        {
            {
                KomitesPlayerEditorView view (session, *player, laf);
                view.setSize (1400, 340);
                view.refreshForTesting();

                const auto embedsBefore = service->getEmbedRequestCountForTesting();
                juce::String error;
                const bool dropped = view.dropClipFileForTesting (sourceWav, error);
                const auto copied = root.getChildFile ("Komites Clips").getChildFile ("guitar.wav");
                auto state = controller->getState (*player);

                check ("live-ui: dock clip drop copies the file into the project",
                       dropped && error.isEmpty() && copied.existsAsFile());

                check ("live-ui: dock clip drop stores the project-relative path",
                       state.has_value() && state->styleClip.isNotEmpty()
                           && ! juce::File::isAbsolutePath (state->styleClip)
                           && root.getChildFile (state->styleClip) == copied);

                // Since Phase 1 a style change also embeds the Low and High energy variants of the
                // style (same clip, the energy words appended); count only the player's own style.
                const auto requests = service->getEmbedRequestsForTesting();
                int styleEmbeds = 0;
                juce::var styleRequest;

                const int added = service->getEmbedRequestCountForTesting() - embedsBefore;

                for (int i = juce::jmax (0, requests.size() - added); i < requests.size(); ++i)
                {
                    const auto text = requests[i].getProperty ("text", {}).toString();

                    if (text.endsWith (KomitesController::kLowEnergySuffix)
                        || text.endsWith (KomitesController::kHighEnergySuffix))
                        continue;

                    ++styleEmbeds;
                    styleRequest = requests[i];
                }

                const auto* lastObject = styleRequest.getDynamicObject();

                check ("live-ui: dock clip drop sends one embed with the wav and its weight",
                       styleEmbeds == 1 && lastObject != nullptr
                           && lastObject->getProperty ("wav").toString() == copied.getFullPathName()
                           && std::abs (static_cast<double> (lastObject->getProperty ("clipWeight"))
                                        - 0.5) < 1.0e-6);

                const float weightBefore = state.has_value() ? state->clipWeight : -1.0f;
                view.setClipWeightForTesting (0.8f);
                auto weighted = controller->getState (*player);

                check ("live-ui: dock clip slider sets clipWeight",
                       weighted.has_value() && nearly (weighted->clipWeight, 0.8f));

                const bool undone = undoManager.undo();
                auto weightBack = controller->getState (*player);

                check ("live-ui: dock clip slider is one undo step",
                       undone && weightBack.has_value()
                           && nearly (weightBack->clipWeight, weightBefore));

                view.removeClipForTesting();
                auto cleared = controller->getState (*player);

                check ("live-ui: dock clip remove falls back to words",
                       cleared.has_value() && cleared->styleClip.isEmpty());
            }

            project.deleteTrack (*player);
            controller->pumpCapture();
        }

        session.getSessionSafety().setProjectFile (oldProjectFile);
        root.deleteRecursively();
        sourceFolder.deleteRecursively();
    }

    // Clean up every track this function added and leave the undo history usable.
    for (const auto& id : addedIds)
        if (auto* track = te::findTrackForID (edit, te::EditItemID::fromString (id)))
            project.deleteTrack (*track);

    controller->pumpCapture();

    const auto tracksBefore = te::getAudioTracks (edit).size();
    const bool undone = undoManager.undo();
    const bool redone = undoManager.redo();

    check ("live-ui: dock cleanup leaves the undo history usable",
           undone && redone && te::getAudioTracks (edit).size() == tracksBefore);
}

void runPhase1L3Checks (AudioSession& session,
                        const std::function<void (const juce::String&, bool)>& check)
{
    using namespace kantus::komites;

    auto* controller = session.getKomitesController();
    auto* service = session.getKomitesService();
    auto& edit = session.getEdit();
    auto& project = session.getProjectController();
    auto& undoManager = edit.getUndoManager();

    check ("L3 setup: a Komites controller exists", controller != nullptr && service != nullptr);

    if (controller == nullptr)
        return;

    NormaLookAndFeel laf;

    auto clearMarkers = [&]
    {
        for (const auto& marker : MarkerController::getMarkers (edit))
            MarkerController::remove (edit, marker.markerId);
    };

    auto setPlayheadBeat = [&](double beat)
    {
        edit.getTransport().setPosition (
            edit.tempoSequence.toTime (te::BeatPosition::fromBeats (beat)));
    };

    clearMarkers();

    // L3-1: Interact slider writes interact and a drag is one undo step.
    {
        bool ok = false;
        auto* player = controller->createPlayer ("bass_slap");

        if (player == nullptr)
        {
            check ("L3-1 Interact writes the player's interact", false);
        }
        else
        {

            {
                KomitesPlayerEditorView view (session, *player, laf);
                view.setSize (1400, 340);
                view.refreshForTesting();

                const auto before = controller->getState (*player);
                const int stepsBefore = undoManager.getUndoDescriptions().size();

                view.setControlPercentForTesting (ui::Control::interact, 80.0f);

                const auto after = controller->getState (*player);
                const bool wrote = after.has_value() && nearly (after->interact, 0.8f);
                const bool oneStep = undoManager.getUndoDescriptions().size() == stepsBefore + 1;

                const bool undone = undoManager.undo();
                const auto back = controller->getState (*player);
                ok = before.has_value() && wrote && oneStep && undone && back.has_value()
                     && nearly (back->interact, before->interact);
            }

            project.deleteTrack (*player);
            controller->pumpCapture();
        }

        check ("L3-1 Interact writes the player's interact", ok);
    }

    // L3-2: Follow Chords toggles followChords; a drums player shows it off.
    {
        bool ok = false;
        auto* drums = controller->createPlayer ("drums_acoustic");

        if (drums == nullptr)
        {
            check ("L3-2 Follow Chords toggles followChords", false);
        }
        else
        {

            {
                KomitesPlayerEditorView view (session, *drums, laf);
                view.setSize (1400, 340);
                view.refreshForTesting();

                const auto before = controller->getState (*drums);
                const bool offInitially = before.has_value() && ! before->followChords
                                          && ! view.isFollowChordsToggleOnForTesting();

                const bool tooltipOk =
                    view.getFollowChordsTooltipForTesting()
                    == "The player hears a soft guide of the Chord Track a beat early, so it changes "
                       "chord on time. Only the player hears it.";

                view.clickFollowChordsForTesting();

                const auto after = controller->getState (*drums);
                const bool turnedOn = after.has_value() && after->followChords
                                      && view.isFollowChordsToggleOnForTesting()
                                      && undoManager.getUndoDescription() == "Follow Chords";

                const bool undone = undoManager.undo();
                view.refreshForTesting();
                const auto back = controller->getState (*drums);
                const bool offAgain = undone && back.has_value() && ! back->followChords
                                      && ! view.isFollowChordsToggleOnForTesting();

                ok = offInitially && tooltipOk && turnedOn && offAgain;
            }

            project.deleteTrack (*drums);
            controller->pumpCapture();
        }

        check ("L3-2 Follow Chords toggles followChords", ok);
    }

    // L3-3: a section row sets that player's energy.
    {
        bool ok = false;
        auto* player = controller->createPlayer ("bass_slap");
        const auto intro = MarkerController::add (edit, "Intro", 0.0, 16.0);
        const auto verse = MarkerController::add (edit, "Verse", 16.0, 16.0);
        const auto chorus = MarkerController::add (edit, "Chorus", 32.0, 32.0);

        if (player == nullptr || ! intro.ok || ! verse.ok || ! chorus.ok)
        {
            check ("L3-3 a section row sets that player's energy", false);
        }
        else
        {

            {
                KomitesPlayerEditorView view (session, *player, laf);
                view.setSize (1400, 340);
                view.refreshForTesting();

                const bool autoText = view.getSectionEnergyButtonTextForTesting (1)
                                      == "Energy: Auto (Med)";
                const bool initial = view.getSectionEnergyForTesting (1) == -1;

                view.setSectionEnergyForTesting (1, 2);

                const auto state = controller->getState (*player);
                bool storedHigh = false;

                if (state.has_value())
                    for (const auto& section : state->sections)
                        if (section.markerId == verse.markerId)
                            storedHigh = section.energy == 2;

                const bool highText = view.getSectionEnergyButtonTextForTesting (1)
                                      == "Energy: High";
                const bool namedStep = undoManager.getUndoDescription() == "Section Energy";

                const bool undone = undoManager.undo();
                view.refreshForTesting();
                const auto back = controller->getState (*player);
                bool backAuto = false;

                if (back.has_value())
                {
                    backAuto = true;

                    for (const auto& section : back->sections)
                        if (section.markerId == verse.markerId && section.energy == 2)
                            backAuto = false;
                }

                ok = autoText && initial && storedHigh && highText && namedStep && undone
                     && backAuto && view.getSectionEnergyForTesting (1) == -1
                     && view.getSectionEnergyButtonTextForTesting (1) == "Energy: Auto (Med)";
            }

            if (player != nullptr)
                project.deleteTrack (*player);

            controller->pumpCapture();
            clearMarkers();
        }

        check ("L3-3 a section row sets that player's energy", ok);
    }

    // L3-4: the Sections tab lists sections and players, with chords in the selected section.
    {
        bool ok = false;
        auto* bass = controller->createPlayer ("bass_slap");
        auto* drums = controller->createPlayer ("drums_funk");
        const auto intro = MarkerController::add (edit, "Intro", 0.0, 16.0);
        const auto verse = MarkerController::add (edit, "Verse", 16.0, 32.0);
        const auto chorus = MarkerController::add (edit, "Chorus", 48.0, 32.0);

        if (bass == nullptr || drums == nullptr || ! intro.ok || ! verse.ok || ! chorus.ok)
        {
            check ("L3-4 the Sections tab lists sections and players", false);
        }
        else
        {
            ChordController::addChord (edit, "Am", 48.0, 8.0);
            ChordController::addChord (edit, "F", 56.0, 8.0);
            ChordController::addChord (edit, "C", 64.0, 8.0);
            ChordController::addChord (edit, "G", 72.0, 8.0);
            setPlayheadBeat (0.0);


            {
                MainComponent mainView (session);
                mainView.setHeadlessDialogMode (true);
                mainView.setSize (1600, 1000);
                mainView.resized();

                mainView.openSectionsTab();

                auto* view = mainView.getSectionsViewForTest();
                ok = mainView.hasSectionsTabForTest() && mainView.isSectionsTabVisibleForTest()
                     && view != nullptr;

                if (ok)
                {
                    view->refreshForTesting();

                    const bool sectionsOk =
                        view->getSectionNamesForTesting()
                            == juce::StringArray { "Intro", "Verse", "Chorus" }
                        && view->getSectionPillTextsForTesting()
                               == juce::StringArray { "Intro  4 bars", "Verse  8 bars",
                                                      "Chorus  8 bars" };
                    const bool playersOk =
                        view->getPlayerNamesForTesting()
                            == juce::StringArray { bass->getName(), drums->getName() }
                        && view->getPlayerRoleBadgesForTesting()
                               == juce::StringArray { "Bass", "Drums" };

                    view->setSelectedSection (chorus.markerId);
                    const bool chorusOk =
                        view->getSelectedSectionForTesting() == chorus.markerId
                        && view->getSelectedSectionLineForTesting() == "Chorus, bars 13" + enDash() + "20"
                        && view->getSelectedChordsLineForTesting()
                               == "Chords: Am" + dot() + "F" + dot() + "C" + dot() + "G";

                    ok = sectionsOk && playersOk && chorusOk;
                }
            }

            if (bass != nullptr)
                project.deleteTrack (*bass);

            if (drums != nullptr)
                project.deleteTrack (*drums);

            controller->pumpCapture();
            clearMarkers();
        }

        check ("L3-4 the Sections tab lists sections and players", ok);
    }

    // L3-5: energy for all players is one undo step; undo restores every player.
    {
        bool ok = false;
        auto* bass = controller->createPlayer ("bass_slap");
        auto* drums = controller->createPlayer ("drums_funk");
        const auto chorus = MarkerController::add (edit, "Chorus", 0.0, 32.0);

        if (bass == nullptr || drums == nullptr || ! chorus.ok)
        {
            check ("L3-5 energy for all players is one undo step", false);
        }
        else
        {
            setPlayheadBeat (0.0);

            {
                SectionBandView view (session, laf);
                view.setSize (900, 600);
                view.refreshForTesting();

                const int stepsBefore = undoManager.getUndoDescriptions().size();

                view.chooseEnergyForAllForTesting (2);

                bool allHigh = true;

                for (auto* track : { bass, drums })
                {
                    const auto state = controller->getState (*track);
                    bool high = false;

                    if (state.has_value())
                        for (const auto& section : state->sections)
                            if (section.markerId == chorus.markerId)
                                high = section.energy == 2;

                    allHigh = allHigh && high;
                }

                const bool oneStep =
                    undoManager.getUndoDescriptions().size() == stepsBefore + 1
                    && undoManager.getUndoDescription() == "Section Energy (All Players)";
                const bool litHigh = view.getLitEnergyForAllForTesting() == 2;

                const bool undone = undoManager.undo();
                bool noneHigh = true;

                for (auto* track : { bass, drums })
                {
                    const auto state = controller->getState (*track);

                    if (state.has_value())
                        for (const auto& section : state->sections)
                            if (section.markerId == chorus.markerId && section.energy == 2)
                                noneHigh = false;
                }

                view.refreshForTesting();
                const bool litAuto = view.getLitEnergyForAllForTesting() == -1;

                ok = allHigh && oneStep && litHigh && undone && noneHigh && litAuto;
            }

            if (bass != nullptr)
                project.deleteTrack (*bass);

            if (drums != nullptr)
                project.deleteTrack (*drums);

            controller->pumpCapture();
            clearMarkers();
        }

        check ("L3-5 energy for all players is one undo step", ok);
    }

    // L3-6: a Sections row writes the section style and Tacet.
    {
        bool ok = false;
        auto* player = controller->createPlayer ("bass_slap");
        const auto verse = MarkerController::add (edit, "Verse", 0.0, 32.0);

        if (player == nullptr || ! verse.ok)
        {
            check ("L3-6 a Sections row writes the section style and Tacet", false);
        }
        else
        {
            setPlayheadBeat (0.0);

            {
                SectionBandView view (session, laf);
                view.setSize (900, 600);
                view.refreshForTesting();

                const int stepsBefore = undoManager.getUndoDescriptions().size();
                view.setSectionStyleForTesting (0, "wide strings");

                const auto afterStyle = controller->getState (*player);
                bool styleStored = false;

                if (afterStyle.has_value())
                    for (const auto& section : afterStyle->sections)
                        if (section.markerId == verse.markerId)
                            styleStored = section.styleText == "wide strings";

                const bool styleStep =
                    undoManager.getUndoDescriptions().size() == stepsBefore + 1
                    && undoManager.getUndoDescription() == "Komites Section Style";

                view.refreshForTesting();
                view.toggleTacetForTesting (0);

                const auto afterTacet = controller->getState (*player);
                bool tacetStored = false;

                if (afterTacet.has_value())
                    for (const auto& section : afterTacet->sections)
                        if (section.markerId == verse.markerId)
                            tacetStored = section.tacet;

                const bool tacetStep =
                    undoManager.getUndoDescriptions().size() == stepsBefore + 2
                    && undoManager.getUndoDescription() == "Komites Section Style";
                const bool tacetView = view.isTacetOnForTesting (0);

                ok = styleStored && styleStep && tacetStored && tacetStep && tacetView;
            }

            if (player != nullptr)
                project.deleteTrack (*player);

            controller->pumpCapture();
            clearMarkers();
        }

        check ("L3-6 a Sections row writes the section style and Tacet", ok);
    }

    // L3-7: selecting a section in the lane selects it in the tab, and a pill selects it in the lane.
    {
        bool ok = false;
        const auto intro = MarkerController::add (edit, "Intro", 0.0, 16.0);
        const auto verse = MarkerController::add (edit, "Verse", 16.0, 32.0);
        const auto chorus = MarkerController::add (edit, "Chorus", 48.0, 32.0);
        MarkerController::setGlobalTracksVisible (edit, true);

        if (! intro.ok || ! verse.ok || ! chorus.ok)
        {
            check ("L3-7 selecting a section in the lane selects it in the tab", false);
        }
        else
        {

            {
                MainComponent mainView (session);
                mainView.setHeadlessDialogMode (true);
                mainView.setSize (1600, 1000);
                mainView.resized();

                mainView.openSectionsTab();

                auto* arrange = mainView.getArrangeViewForTest();
                auto* view = mainView.getSectionsViewForTest();

                if (arrange != nullptr && view != nullptr)
                {
                    arrange->refreshFromEdit();
                    view->refreshForTesting();

                    const auto bounds = arrange->getArrangementSectionBoundsForTest (chorus.markerId);
                    ok = ! bounds.isEmpty();

                    if (ok)
                    {
                        const auto centre = bounds.getCentre();
                        arrange->mouseDown (makeLiveUiMouseEvent (*arrange, centre, centre));
                        arrange->mouseUp (makeLiveUiMouseEvent (*arrange, centre, centre));

                        ok = arrange->getSelectedSectionIdForTest() == chorus.markerId
                             && view->getSelectedSectionForTesting() == chorus.markerId;
                    }

                    if (ok)
                    {
                        view->clickPillForTesting (intro.markerId);
                        ok = arrange->getSelectedSectionIdForTest() == intro.markerId
                             && view->getSelectedSectionForTesting() == intro.markerId;
                    }

                    if (ok)
                    {
                        arrange->handleArrangementSectionMenuResultForTest (chorus.markerId, 14);
                        ok = view->getSelectedSectionForTesting() == chorus.markerId
                             && mainView.isSectionsTabVisibleForTest();
                    }
                }
            }

            controller->pumpCapture();
            clearMarkers();
        }

        check ("L3-7 selecting a section in the lane selects it in the tab", ok);
    }

    // L3-8: the lane menu's Energy submenu sets energy for all players in one step.
    {
        bool ok = false;
        auto* bass = controller->createPlayer ("bass_slap");
        auto* drums = controller->createPlayer ("drums_funk");
        const auto verse = MarkerController::add (edit, "Verse", 0.0, 32.0);

        if (bass == nullptr || drums == nullptr || ! verse.ok)
        {
            check ("L3-8 the lane menu sets energy for all players", false);
        }
        else
        {

            {
                MainComponent mainView (session);
                mainView.setHeadlessDialogMode (true);
                mainView.setSize (1600, 1000);
                mainView.resized();

                auto* arrange = mainView.getArrangeViewForTest();

                if (arrange != nullptr)
                {
                    const auto menu = arrange->buildArrangementSectionMenuForTest (verse.markerId);
                    juce::PopupMenu::MenuItemIterator it (menu);
                    bool foundEnergy = false;
                    bool foundBand = false;
                    juce::StringArray choices;
                    int highItemId = 0;

                    while (it.next())
                    {
                        const auto& item = it.getItem();

                        if (item.text == "Energy" && item.subMenu != nullptr)
                        {
                            foundEnergy = true;
                            juce::PopupMenu::MenuItemIterator sub (*item.subMenu);

                            while (sub.next())
                            {
                                const auto& choice = sub.getItem();
                                choices.add (choice.text);

                                if (choice.text == "High")
                                    highItemId = choice.itemID;
                            }
                        }
                        else if (item.text == "Show Band for This Section")
                        {
                            foundBand = true;
                        }
                    }

                    ok = foundEnergy && foundBand && highItemId > 0
                         && choices == juce::StringArray { "Auto", "Low", "Med", "High" };

                    if (ok)
                    {
                        const int stepsBefore = undoManager.getUndoDescriptions().size();
                        arrange->handleArrangementSectionMenuResultForTest (verse.markerId,
                                                                             highItemId);

                        bool allHigh = true;

                        for (auto* track : { bass, drums })
                        {
                            const auto state = controller->getState (*track);
                            bool high = false;

                            if (state.has_value())
                                for (const auto& section : state->sections)
                                    if (section.markerId == verse.markerId)
                                        high = section.energy == 2;

                            allHigh = allHigh && high;
                        }

                        const bool oneStep =
                            undoManager.getUndoDescriptions().size() == stepsBefore + 1
                            && undoManager.getUndoDescription() == "Section Energy (All Players)";

                        const bool undone = undoManager.undo();
                        bool noneHigh = true;

                        for (auto* track : { bass, drums })
                        {
                            const auto state = controller->getState (*track);

                            if (state.has_value())
                                for (const auto& section : state->sections)
                                    if (section.markerId == verse.markerId && section.energy == 2)
                                        noneHigh = false;
                        }

                        ok = allHigh && oneStep && undone && noneHigh;
                    }
                }
            }

            if (bass != nullptr)
                project.deleteTrack (*bass);

            if (drums != nullptr)
                project.deleteTrack (*drums);

            controller->pumpCapture();
            clearMarkers();
        }

        check ("L3-8 the lane menu sets energy for all players", ok);
    }

    // L3-9: the empty states.
    {
        clearMarkers();
        setPlayheadBeat (0.0);

        SectionBandView view (session, laf);
        view.setSize (900, 600);
        view.refreshForTesting();

        const bool noSections =
            view.getEmptyTextForTesting()
            == "Add sections in the arrangement lane to shape the band section by section.";

        const auto verse = MarkerController::add (edit, "Verse", 0.0, 16.0);
        view.refreshForTesting();

        const bool noPlayers =
            verse.ok
            && view.getEmptyTextForTesting()
                   == "No Komites players yet. Add one to shape it section by section.";

        check ("L3-9 the empty states", noSections && noPlayers);
        clearMarkers();
    }

    controller->pumpCapture();
}

} // namespace

void runLiveUiSelfTests (AudioSession& session, const std::function<void (const juce::String&, bool)>& check)
{
    using namespace kantus::komites;

    //==============================================================================================
    // 1. The Control Bar pill
    //==============================================================================================
    {
        KomitesEngineService::Status status;
        status.state = KomitesEngineService::State::notSetUp;
        const auto pill = ui::pillFor (status, 0);

        check ("live-ui: pill not set up",
               pill.badge.full() == off() + " Komites" + dot() + "not set up"
                   && pill.badge.glyph == off()
                   && pill.badge.tone == ui::Tone::neutral
                   && pill.action == ui::PillAction::openSettings
                   && pill.words == juce::String ("Komites Live") + dot() + "not set up"
                   && pill.badge.tooltip == pill.words);
    }

    {
        KomitesEngineService::Status status;
        status.state = KomitesEngineService::State::stopped;
        const auto pill = ui::pillFor (status, 0);

        check ("live-ui: pill stopped without a message",
               pill.badge.full() == off() + " Komites" + dot() + "off"
                   && pill.badge.tone == ui::Tone::neutral
                   && pill.action == ui::PillAction::start);
    }

    {
        KomitesEngineService::Status status;
        status.state = KomitesEngineService::State::stopped;
        status.message = "CUDA out of memory. Close another app and retry.";
        const auto pill = ui::pillFor (status, 0);

        check ("live-ui: pill stopped with a message",
               pill.badge.full() == stopped() + " Komites" + dot() + "stopped"
                   && pill.words == juce::String ("Komites Live") + dot() + "stopped" + dot() + "GPU memory"
                   && pill.badge.tone == ui::Tone::failed
                   && pill.action == ui::PillAction::retry
                   && pill.badge.tooltip == status.message);
    }

    {
        KomitesEngineService::Status status;
        status.state = KomitesEngineService::State::starting;
        status.progress = 0.4f;
        const auto pill = ui::pillFor (status, 0);

        check ("live-ui: pill starting",
               pill.badge.full() == waiting() + " Komites" + dot() + "starting 40%"
                   && pill.words == juce::String ("Komites Live") + dot() + "starting" + dot() + "40%"
                   && pill.badge.tone == ui::Tone::waiting
                   && pill.action == ui::PillAction::showStatus);
    }

    {
        KomitesEngineService::Status status;
        status.state = KomitesEngineService::State::restarting;
        status.retryInSeconds = 10.0;
        const auto pill = ui::pillFor (status, 0);

        check ("live-ui: pill restarting",
               pill.badge.full() == waiting() + " Komites" + dot() + "retry in 10 s"
                   && pill.words == juce::String ("Komites Live") + dot() + "restarting in 10 s"
                   && pill.badge.tone == ui::Tone::waiting
                   && pill.action == ui::PillAction::showStatus);
    }

    {
        KomitesEngineService::Status status;
        status.state = KomitesEngineService::State::ready;
        status.frameMs = 29.0f;
        status.p95FrameMs = 0.0f;
        const auto pill = ui::pillFor (status, 0);

        check ("live-ui: pill ready falls back to frameMs",
               pill.badge.full() == live() + " Komites" + dot() + "29 ms"
                   && pill.badge.tone == ui::Tone::live
                   && pill.action == ui::PillAction::showStatus
                   && pill.words == juce::String ("Komites Live") + dot() + "ready" + dot() + "29 ms"
                   && pill.badge.tooltip == pill.words);
    }

    {
        KomitesEngineService::Status status;
        status.state = KomitesEngineService::State::ready;
        status.frameMs = 5.0f;
        status.p95FrameMs = 31.6f;
        const auto pill = ui::pillFor (status, 0);

        check ("live-ui: pill ready rounds the p95 frame time",
               pill.badge.full() == live() + " Komites" + dot() + "32 ms");
    }

    {
        KomitesEngineService::Status status;
        status.state = KomitesEngineService::State::ready;
        const auto many = ui::pillFor (status, 3);
        const auto one = ui::pillFor (status, 1);

        check ("live-ui: pill late frames",
               many.badge.full() == late() + " Komites" + dot() + "3 late frames"
                   && many.badge.tone == ui::Tone::warning
                   && many.action == ui::PillAction::showStatus
                   && one.badge.full() == late() + " Komites" + dot() + "1 late frame");
    }

    //==============================================================================================
    // 2. Short stopped reason (the full words in Settings)
    //==============================================================================================
    check ("live-ui: short reason names GPU memory",
           ui::shortReason ("CUDA out of memory. Try a smaller model.") == "GPU memory"
               && ui::shortReason ("OUT OF MEMORY") == "GPU memory");
    check ("live-ui: short reason counts three tries",
           ui::shortReason ("The engine stopped three times. Retry to start it again.") == "after 3 tries");
    check ("live-ui: short reason falls back to engine error",
           ui::shortReason ("socket closed") == "engine error");

    //==============================================================================================
    // 3. Track state word
    //==============================================================================================
    {
        ui::TrackFacts facts;
        facts.live = KomitesEngineService::PlayerLiveState::live;
        facts.capturing = true;
        facts.takeCount = 2;
        facts.frozen = true;
        const auto badge = ui::trackStateFor (facts);

        check ("live-ui: track state frozen wins over live and capturing",
               badge.full() == juce::String::fromUTF8 ("\xe2\x96\xa0") + " Frozen"
                   && badge.tone == ui::Tone::neutral
                   && badge.tooltip == "Unfreeze to play live");
    }

    {
        ui::TrackFacts facts;
        facts.live = KomitesEngineService::PlayerLiveState::waiting;
        const auto badge = ui::trackStateFor (facts);

        check ("live-ui: track state waiting",
               badge.full() == waiting() + " Waiting"
                   && badge.tone == ui::Tone::waiting
                   && badge.tooltip == "Plays its takes until the engine is free");
    }

    {
        ui::TrackFacts facts;
        facts.live = KomitesEngineService::PlayerLiveState::live;
        facts.fallingBehind = true;
        facts.capturing = true;
        facts.capturingTake = 2;
        const auto badge = ui::trackStateFor (facts);

        check ("live-ui: track state falling behind wins over capturing",
               badge.full() == late() + " Falling behind"
                   && badge.tone == ui::Tone::warning
                   && badge.tooltip == "Another app may be using the GPU");
    }

    {
        ui::TrackFacts facts;
        facts.live = KomitesEngineService::PlayerLiveState::live;
        facts.capturing = true;
        facts.capturingTake = 4;
        const auto badge = ui::trackStateFor (facts);

        check ("live-ui: track state capturing uses capturingTake",
               badge.full() == live() + " Live" + dot() + "take 4"
                   && badge.tone == ui::Tone::live
                   && badge.tooltip == "R on: every pass is a take");
    }

    {
        ui::TrackFacts facts;
        facts.live = KomitesEngineService::PlayerLiveState::live;
        facts.capturing = true;
        facts.takeCount = 3;
        const auto badge = ui::trackStateFor (facts);

        check ("live-ui: track state capturing falls back to takeCount + 1",
               badge.full() == live() + " Live" + dot() + "take 4");
    }

    {
        ui::TrackFacts facts;
        facts.live = KomitesEngineService::PlayerLiveState::live;
        facts.listensToNothing = true;
        const auto badge = ui::trackStateFor (facts);

        check ("live-ui: track state listening to nothing",
               badge.full() == nothing() + " Listening to nothing"
                   && badge.tone == ui::Tone::neutral
                   && badge.tooltip == "Plays from the style alone");
    }

    {
        ui::TrackFacts facts;
        facts.live = KomitesEngineService::PlayerLiveState::live;
        const auto badge = ui::trackStateFor (facts);

        check ("live-ui: track state live",
               badge.full() == live() + " Live"
                   && badge.tone == ui::Tone::live
                   && badge.tooltip == "I on: you hear it play now");
    }

    {
        ui::TrackFacts facts;
        facts.comped = true;
        facts.takeCount = 3;
        const auto three = ui::trackStateFor (facts);
        facts.takeCount = 1;
        const auto one = ui::trackStateFor (facts);

        check ("live-ui: track state comped",
               three.full() == comped() + " Comped" + dot() + "3 takes"
                   && three.tone == ui::Tone::neutral
                   && one.full() == comped() + " Comped" + dot() + "1 take");
    }

    {
        ui::TrackFacts facts;
        facts.takeCount = 2;
        const auto badge = ui::trackStateFor (facts);

        check ("live-ui: track state plays takes",
               badge.full() == takes() + " Plays takes"
                   && badge.tone == ui::Tone::neutral
                   && badge.tooltip == "I off: plays what you kept");
    }

    {
        const auto badge = ui::trackStateFor ({});

        check ("live-ui: track state no takes yet",
               badge.full() == off() + " No takes yet"
                   && badge.tone == ui::Tone::neutral
                   && badge.tooltip == "Turn on I to hear it play");
    }

    //==============================================================================================
    // 4. Role glyphs
    //==============================================================================================
    {
        struct Case { const char* role; const char* glyphs; };
        const Case cases[] {
            { "bass", "B" },
            { "drums", "D" },
            { "other", "O" },
            { "bass+drums", "BD" },
            { "bass+other", "BO" },
            { "drums+other", "DO" },
            { "bass+drums+other", "BDO" },
            { "", "A" },
        };

        bool ok = true;

        for (const auto& item : cases)
            ok = ok && ui::roleGlyphs (item.role).joinIntoString ("") == item.glyphs;

        check ("live-ui: role glyphs for every role and Auto", ok);
    }

    //==============================================================================================
    // 5. toggleRole and roleHas
    //==============================================================================================
    check ("live-ui: toggleRole worked cases",
           ui::toggleRole ("bass", ui::RoleToggle::drums) == "bass+drums"
               && ui::toggleRole ("bass+drums", ui::RoleToggle::bass) == "drums"
               && ui::toggleRole ("bass", ui::RoleToggle::bass).isEmpty()
               && ui::toggleRole ("bass+other", ui::RoleToggle::autoRole).isEmpty()
               && ui::toggleRole ("", ui::RoleToggle::other) == "other");

    {
        const auto known = roleNames();

        juce::StringArray roles;
        roles.add ("");
        roles.addArray (known);

        const ui::RoleToggle toggles[] {
            ui::RoleToggle::bass,
            ui::RoleToggle::drums,
            ui::RoleToggle::other,
            ui::RoleToggle::autoRole,
        };

        bool ok = true;

        for (const auto& role : roles)
            for (const auto toggle : toggles)
            {
                const auto result = ui::toggleRole (role, toggle);
                ok = ok && (result.isEmpty() || known.contains (result));
            }

        check ("live-ui: toggleRole always yields a role name or Auto", ok);
    }

    {
        const auto known = roleNames();
        const ui::RoleToggle toggles[] {
            ui::RoleToggle::bass,
            ui::RoleToggle::drums,
            ui::RoleToggle::other,
            ui::RoleToggle::autoRole,
        };

        bool ok = true;

        for (const auto& role : known)
            for (const auto toggle : toggles)
                if (! ui::roleHas (role, toggle))
                {
                    const auto after = ui::toggleRole (role, toggle);
                    ok = ok && ui::roleHas (after, toggle);
                }

        check ("live-ui: roleHas agrees with toggleRole", ok);
    }

    check ("live-ui: roleHas reads the set",
           ui::roleHas ("bass+other", ui::RoleToggle::bass)
               && ! ui::roleHas ("bass+other", ui::RoleToggle::drums)
               && ui::roleHas ("bass+other", ui::RoleToggle::other)
               && ! ui::roleHas ("bass+other", ui::RoleToggle::autoRole)
               && ui::roleHas ("", ui::RoleToggle::autoRole)
               && ! ui::roleHas ("", ui::RoleToggle::bass)
               && ui::roleHas ("bass+drums+other", ui::RoleToggle::drums));

    //==============================================================================================
    // 6. Style line
    //==============================================================================================
    {
        KomitesController::PlayerState state;
        state.presetId = "bass_slap";
        state.styleText = "slap bass guitar, funky";
        const auto fromPreset = ui::styleLine (state);

        state.presetId = {};
        state.styleText = "a style of my own";
        const auto fromText = ui::styleLine (state);

        state.styleText = {};
        const auto neither = ui::styleLine (state);

        check ("live-ui: style line names the preset, the text or the player",
               fromPreset == juce::String ("Komites") + dot() + "Slap Bass"
                   && fromText == juce::String ("Komites") + dot() + "a style of my own"
                   && neither == "Komites player");
    }

    //==============================================================================================
    // 7. Control table
    //==============================================================================================
    {
        const auto& specs = ui::allControls();

        check ("live-ui: the control table lists ten controls in order",
               specs.size() == 10 && ui::specFor (ui::Control::styleDetail).id == "styleDetail"
                   && ui::specFor (ui::Control::interact).id == "interact");

        const juce::StringArray ids {
            "follow", "style", "variation", "mirror", "roleStrength",
            "range", "tightness", "memory", "styleDetail", "interact",
        };
        const juce::StringArray labels {
            "Follow", "Style", "Variation", "Mirror", "Role strength",
            "Range", "Tightness", "Memory", "Style detail", "Interact",
        };
        const juce::StringArray descriptions {
            "How closely it plays off what it hears",
            "How firmly it keeps to the style",
            "How far each pass strays",
            "Leans toward the style it hears, or away from it",
            "How strictly it keeps to its part",
            "How many choices it weighs for each note",
            "How hard Tighter style pulls toward the preset",
            "How much it leans on its own recent playing",
            "Loose to exact: how much of the style it uses",
            "How much the player makes room for you. It turns down a little while your live input plays.",
        };

        bool tableOk = true;

        for (int i = 0; i < 10; ++i)
            tableOk = tableOk && static_cast<int> (specs[static_cast<size_t> (i)].control) == i
                    && specs[static_cast<size_t> (i)].id == ids[i]
                    && specs[static_cast<size_t> (i)].label == labels[i]
                    && specs[static_cast<size_t> (i)].description == descriptions[i];

        check ("live-ui: control ids, labels and description lines", tableOk);

        const KomitesController::PlayerState defaults;

        check ("live-ui: control defaults match PlayerState",
               specs[0].defaultValue == defaults.follow
                   && specs[1].defaultValue == defaults.styleAmount
                   && specs[2].defaultValue == defaults.variation
                   && specs[3].defaultValue == defaults.mirror
                   && specs[4].defaultValue == defaults.roleStrength
                   && specs[5].defaultValue == static_cast<float> (defaults.range)
                   && specs[6].defaultValue == defaults.coarseStyle
                   && specs[7].defaultValue == defaults.memory
                   && specs[8].defaultValue == static_cast<float> (defaults.styleLevels)
                   && specs[9].defaultValue == defaults.interact);
    }

    //==============================================================================================
    // 8. Percent mapping
    //==============================================================================================
    check ("live-ui: percent mapping anchors the defaults at 50",
           nearly (ui::toPercent (ui::Control::follow, 0.6f), 50.0f)
               && nearly (ui::toPercent (ui::Control::style, 1.4f), 50.0f)
               && nearly (ui::toPercent (ui::Control::roleStrength, 3.6f), 50.0f)
               && nearly (ui::toPercent (ui::Control::range, 30.0f), 50.0f)
               && nearly (ui::toPercent (ui::Control::mirror, 0.0f), 50.0f)
               && nearly (ui::toPercent (ui::Control::variation, 1.0f), 50.0f));

    check ("live-ui: percent mapping known values",
           nearly (ui::toPercent (ui::Control::tightness, -0.7f), 15.0f)
               && nearly (ui::toPercent (ui::Control::memory, 1.0f), 100.0f)
               && std::abs (ui::toPercent (ui::Control::styleDetail, 6.0f) - 45.45f) <= 0.01f);

    {
        bool ok = true;

        for (const auto& spec : ui::allControls())
        {
            for (int i = 0; i < 20; ++i)
            {
                auto value = spec.minValue
                           + (spec.maxValue - spec.minValue) * static_cast<float> (i) / 19.0f;

                const auto integerControl = spec.control == ui::Control::range
                                         || spec.control == ui::Control::styleDetail;

                if (integerControl)
                    value = static_cast<float> (std::round (value));

                const auto back = ui::fromPercent (spec.control, ui::toPercent (spec.control, value));

                if (integerControl)
                    ok = ok && back == value;
                else
                    ok = ok && std::abs (back - value) <= 1.0e-4f;
            }
        }

        check ("live-ui: percent mapping round-trips every control", ok);
    }

    check ("live-ui: percent mapping clamps",
           ui::toPercent (ui::Control::follow, -1.0f) == 0.0f
               && ui::toPercent (ui::Control::follow, 99.0f) == 100.0f
               && ui::toPercent (ui::Control::tightness, -9.0f) == 0.0f
               && ui::toPercent (ui::Control::tightness, 9.0f) == 100.0f
               && nearly (ui::fromPercent (ui::Control::follow, -5.0f), 0.0f)
               && nearly (ui::fromPercent (ui::Control::follow, 105.0f), 3.0f));

    //==============================================================================================
    // 9. formatValue
    //==============================================================================================
    check ("live-ui: formatValue percents",
           ui::formatValue (ui::Control::follow, 0.6f) == "50%"
               && ui::formatValue (ui::Control::follow, 0.3f) == "25%"
               && ui::formatValue (ui::Control::style, 1.4f) == "50%"
               && ui::formatValue (ui::Control::variation, 1.0f) == "50%"
               && ui::formatValue (ui::Control::roleStrength, 3.6f) == "50%"
               && ui::formatValue (ui::Control::tightness, -0.7f) == "15%"
               && ui::formatValue (ui::Control::memory, 1.0f) == "100%");

    check ("live-ui: formatValue mirror",
           ui::formatValue (ui::Control::mirror, 0.0f) == "Off"
               && ui::formatValue (ui::Control::mirror, -0.4f) == "Away 40%"
               && ui::formatValue (ui::Control::mirror, 0.4f) == "Toward 40%");

    check ("live-ui: formatValue style detail and range",
           ui::formatValue (ui::Control::styleDetail, 6.0f) == "6 of 12"
               && ui::formatValue (ui::Control::range, 30.0f) == "30");

    //==============================================================================================
    // 10. getValue and setValue
    //==============================================================================================
    {
        KomitesController::PlayerState state;
        bool defaultsOk = true;

        for (const auto& spec : ui::allControls())
            defaultsOk = defaultsOk && ui::getValue (state, spec.control) == spec.defaultValue;

        check ("live-ui: getValue reads the PlayerState defaults", defaultsOk);
    }

    {
        KomitesController::PlayerState state;
        const float targets[] { 2.0f, 3.0f, 1.2f, -0.5f, 5.0f, 42.0f, 0.3f, 0.8f, 9.0f, 0.8f };

        bool ok = true;
        int index = 0;

        for (const auto& spec : ui::allControls())
        {
            ui::setValue (state, spec.control, targets[index]);
            ok = ok && ui::getValue (state, spec.control) == targets[index];
            ++index;
        }

        check ("live-ui: setValue and getValue round-trip every control", ok);
    }

    {
        KomitesController::PlayerState state;

        ui::setValue (state, ui::Control::follow, 99.0f);
        const auto highFollow = state.follow;
        ui::setValue (state, ui::Control::follow, -2.0f);
        const auto lowFollow = state.follow;
        ui::setValue (state, ui::Control::range, 0.0f);
        const auto lowRange = state.range;
        ui::setValue (state, ui::Control::range, 500.0f);
        const auto highRange = state.range;
        ui::setValue (state, ui::Control::styleDetail, 0.0f);
        const auto lowDetail = state.styleLevels;
        ui::setValue (state, ui::Control::styleDetail, 99.0f);
        const auto highDetail = state.styleLevels;
        ui::setValue (state, ui::Control::mirror, -5.0f);
        const auto lowMirror = state.mirror;

        check ("live-ui: setValue clamps to the spec range",
               highFollow == 3.0f && lowFollow == 0.0f
                   && lowRange == 5 && highRange == 100
                   && lowDetail == 1 && highDetail == 12
                   && lowMirror == -1.0f);
    }

    {
        KomitesController::PlayerState state;

        state.styleLink = true;
        ui::setValue (state, ui::Control::tightness, -0.25f);
        const auto linked = state.coarseStyle == -0.25f && state.fineStyle == -0.25f;

        state.styleLink = false;
        state.fineStyle = 0.5f;
        ui::setValue (state, ui::Control::tightness, 0.1f);
        const auto unlinked = state.coarseStyle == 0.1f && state.fineStyle == 0.5f;

        check ("live-ui: tightness sets fineStyle only while styleLink is on", linked && unlinked);
    }

    //==============================================================================================
    // 11. Wander and Listen first
    //==============================================================================================
    check ("live-ui: wander seconds",
           ui::wanderSeconds (ui::Wander::off) == 0.0f
               && ui::wanderSeconds (ui::Wander::slow) == 4.0f
               && ui::wanderSeconds (ui::Wander::fast) == 1.0f);

    check ("live-ui: wanderFor maps seconds back",
           ui::wanderFor (0.0f) == ui::Wander::off
               && ui::wanderFor (4.0f) == ui::Wander::slow
               && ui::wanderFor (2.5f) == ui::Wander::slow
               && ui::wanderFor (1.0f) == ui::Wander::fast);

    check ("live-ui: listen first frames",
           ui::listenFirstFrames (2, 120.0, 4) == 100
               && ui::listenFirstFrames (1, 98.0, 4) == 61
               && ui::listenFirstFrames (0, 120.0, 4) == 0);

    check ("live-ui: listen first bars",
           ui::listenFirstBars (100, 120.0, 4) == 2
               && ui::listenFirstBars (61, 98.0, 4) == 1
               && ui::listenFirstBars (0, 120.0, 4) == 0
               && ui::listenFirstBars (200, 120.0, 4) == 4);

    //==============================================================================================
    // 12. Nudge and the style strip
    //==============================================================================================
    {
        juce::Random first (0x51ab);
        juce::Random second (0x51ab);
        const auto a = ui::rollNudge (first);
        const auto b = ui::rollNudge (second);

        bool ok = true;

        for (size_t i = 0; i < a.size(); ++i)
            ok = ok && a[i] >= 0 && a[i] <= 1023 && a[i] == b[i];

        check ("live-ui: rollNudge keeps 0..1023 and follows the seed", ok);
    }

    {
        juce::Array<int> tokens;

        for (int i = 0; i < 12; ++i)
            tokens.add (1000 + i);

        const auto strip = ui::styleStrip (tokens, 6);
        bool ok = true;

        for (int i = 0; i < 12; ++i)
        {
            const auto& cell = strip[static_cast<size_t> (i)];
            ok = ok && cell.token == tokens[i] && cell.active == (i < 6);
        }

        const juce::Array<int> noTokens;
        const auto emptyStrip = ui::styleStrip (noTokens, 6);

        for (const auto& cell : emptyStrip)
            ok = ok && cell.token == -1;

        check ("live-ui: style strip marks the embedded levels", ok);
    }

    //==============================================================================================
    // 13. Headroom line
    //==============================================================================================
    check ("live-ui: headroom line",
           ui::headroomLine (30.0f, 2.67, 0.0, 0)
               == juce::String ("200 ms ahead of the beat") + dot() + "0 late frames"
               && ui::headroomLine (30.0f, 2.67, 11.0, 1)
               == juce::String ("190 ms ahead of the beat") + dot() + "1 late frame"
               && ui::headroomLine (250.0f, 10.0, 0.0, 3)
               == juce::String ("0 ms ahead of the beat") + dot() + "3 late frames");

    //==============================================================================================
    // 14. Style chips
    //==============================================================================================
    {
        bool promptsOk = true;

        for (const auto* role : { "bass", "drums", "other" })
        {
            const auto chips = ui::styleChips (role);
            promptsOk = promptsOk && chips.size() == 5;

            for (const auto& chip : chips)
                promptsOk = promptsOk && chip.prompt.isNotEmpty()
                                      && chip.prompt == chip.prompt.toLowerCase();
        }

        check ("live-ui: style chips are five lower-case prompts per role", promptsOk);
    }

    {
        const auto labelsOf = [] (const juce::Array<ui::StyleChip>& chips)
        {
            juce::StringArray labels;

            for (const auto& chip : chips)
                labels.add (chip.label);

            return labels;
        };

        const juce::StringArray bassLabels {
            "Motown", "Synth bass", "Upright jazz", "808", "Reggae",
        };
        const juce::StringArray drumLabels {
            "Funk kit", "Boom bap", "Brushes", "Afrobeat", "Breakbeat",
        };
        const juce::StringArray otherLabels {
            "Rhodes", "Clav", "Funk guitar", "Synth pad", "Oud",
        };

        check ("live-ui: style chips follow the header order",
               labelsOf (ui::styleChips ("bass")) == bassLabels
                   && labelsOf (ui::styleChips ("drums")) == drumLabels
                   && labelsOf (ui::styleChips ("other")) == otherLabels);
    }

    {
        const auto bass = ui::styleChips ("bass");
        const auto autoChips = ui::styleChips ("");
        const auto firstPart = ui::styleChips ("drums+other");

        bool ok = bass.size() == autoChips.size() && firstPart.size() == 5;

        for (int i = 0; i < bass.size() && i < autoChips.size(); ++i)
            ok = ok && bass[i].label == autoChips[i].label && bass[i].prompt == autoChips[i].prompt;

        check ("live-ui: Auto chips are bass chips", ok);
    }

    //==============================================================================================
    // 15. Listens to
    //==============================================================================================
    const juce::Array<ui::ListenSource> sources {
        makeSource ("drums", "Drums", false, false),
        makeSource ("vocal", "Vocal", false, true),
        makeSource ("keys", "Keys", false, false),
        makeSource ("hum", "Hum", false, false),
        makeSource ("player", "Bass player", true, false),
    };

    {
        const juce::StringArray everyNonPlayer;
        const auto rows = ui::listenRows (sources, everyNonPlayer);

        const juce::StringArray ids { "drums", "vocal", "keys", "hum", "player" };
        const juce::StringArray names { "Drums", "Vocal", "Keys", "Hum", "Bass player" };
        const juce::StringArray notes { "", "live mic", "", "", "player" };
        const bool on[] { true, true, true, true, false };

        bool ok = rows.size() == 5;

        for (int i = 0; i < rows.size() && i < 5; ++i)
            ok = ok && rows[i].trackId == ids[i] && rows[i].name == names[i]
                    && rows[i].note == notes[i] && rows[i].on == on[i];

        check ("live-ui: listen rows under everything else", ok && listenIds (rows) == ids);
    }

    {
        const juce::StringArray everything;
        juce::StringArray expected { "drums", "vocal", "hum" };
        const auto withoutKeys = ui::toggleListen (sources, everything, "keys");

        check ("live-ui: unticking a row lists the others", withoutKeys == expected);
        check ("live-ui: ticking every non-player collapses to everything else",
               ui::toggleListen (sources, withoutKeys, "keys").isEmpty());
    }

    {
        juce::StringArray current;
        current = ui::toggleListen (sources, current, "drums");
        current = ui::toggleListen (sources, current, "vocal");
        current = ui::toggleListen (sources, current, "keys");
        current = ui::toggleListen (sources, current, "hum");

        juce::StringArray none;
        none.add (ui::kListenNothing);

        check ("live-ui: unticking every non-player leaves nothing", current == none);
    }

    {
        juce::StringArray all { "drums", "vocal", "keys", "hum", "player" };
        const auto withPlayer = ui::toggleListen (sources, juce::StringArray(), "player");

        check ("live-ui: ticking the player lists every source", withPlayer == all);
    }

    {
        const juce::StringArray everything;
        const auto recorded = ui::listensToFor (ui::ListenPreset::recordedOnly, sources);
        const auto liveOnly = ui::listensToFor (ui::ListenPreset::liveOnly, sources);
        const auto nothing = ui::listensToFor (ui::ListenPreset::nothing, sources);

        juce::StringArray expectedRecorded { "drums", "keys", "hum" };
        juce::StringArray expectedLive { "vocal" };
        juce::StringArray expectedNothing;
        expectedNothing.add (ui::kListenNothing);

        check ("live-ui: listen presets choose sources",
               ui::listensToFor (ui::ListenPreset::everythingElse, sources).isEmpty()
                   && recorded == expectedRecorded
                   && liveOnly == expectedLive
                   && nothing == expectedNothing);

        juce::StringArray custom { "drums", "hum" };

        check ("live-ui: listen preset labels",
               ui::listenPresetLabel (sources, everything) == "Everything else"
                   && ui::listenPresetLabel (sources, recorded) == "Recorded tracks"
                   && ui::listenPresetLabel (sources, liveOnly) == "Live inputs"
                   && ui::listenPresetLabel (sources, nothing) == "Nothing"
                   && ui::listenPresetLabel (sources, custom) == "Custom");
    }

    //==============================================================================================
    // 16. Listen footnote
    //==============================================================================================
    check ("live-ui: listen footnote",
           ui::listenFootnote (true, 11.0, true)
               == "Live mic round trip 11 ms, compensated. Level into the model is set for you."
               && ui::listenFootnote (false, 11.0, true) == "Level into the model is set for you."
               && ui::listenFootnote (false, 11.0, false)
                      == "Players hear your level as it is.");

    //==============================================================================================
    // 17. Takes
    //==============================================================================================
    {
        ui::TakeFacts take1;
        take1.number = 1;

        ui::TakeFacts take2;
        take2.number = 2;
        take2.sectionName = "Verse";

        ui::TakeFacts take3;
        take3.number = 3;
        take3.inComp = true;

        ui::TakeFacts take4;
        take4.number = 4;
        take4.capturing = true;

        juce::Array<ui::TakeFacts> takes { take1, take2, take3, take4 };
        const auto rows = ui::takeRows (takes);

        bool ok = rows.size() == 4;

        if (ok)
        {
            ok = rows[0].glyph == live() && rows[0].title == "Take 4"
                 && rows[0].note == "capturing" && rows[0].tone == ui::Tone::recording
                 && rows[1].glyph == inComp() && rows[1].title == "Take 3"
                 && rows[1].note == "in the comp" && rows[1].tone == ui::Tone::neutral
                 && rows[2].glyph == off() && rows[2].title == "Take 2"
                 && rows[2].note == "kept, verse" && rows[2].tone == ui::Tone::neutral
                 && rows[3].glyph == off() && rows[3].title == "Take 1"
                 && rows[3].note.isEmpty() && rows[3].tone == ui::Tone::neutral;
        }

        check ("live-ui: take rows come out newest first", ok);
    }

    check ("live-ui: takes title",
           ui::takesTitle (true, "Chorus", 17, 25)
               == juce::String ("Takes") + dot() + "chorus cycle, bars 17" + enDash() + "25"
               && ui::takesTitle (true, "", 17, 25)
               == juce::String ("Takes") + dot() + "cycle, bars 17" + enDash() + "25"
               && ui::takesTitle (false, "Chorus", 17, 25) == "Takes");

    //==============================================================================================
    // 18. Preset groups
    //==============================================================================================
    {
        const auto groups = ui::presetGroups();
        const juce::StringArray families {
            "Bass", "Drums", "Percussion", "Keys", "Guitar",
            "Horns", "Synth", "Mallets", "World",
        };

        bool ok = groups.size() == families.size();
        int total = 0;
        int flatIndex = 0;
        const auto* presets = KomitesPresets::all();

        for (int i = 0; i < groups.size(); ++i)
        {
            if (i < families.size())
                ok = ok && groups[i].family == families[i];

            ok = ok && ! groups[i].presets.isEmpty();
            total += groups[i].presets.size();

            for (const auto* preset : groups[i].presets)
            {
                ok = ok && flatIndex < KomitesPresets::count() && preset == &presets[flatIndex]
                        && juce::String (preset->family) == groups[i].family;
                ++flatIndex;
            }
        }

        ok = ok && total == KomitesPresets::count() && flatIndex == KomitesPresets::count();

        check ("live-ui: preset groups cover every preset in table order", ok);
    }

    {
        const auto* slap = KomitesPresets::find ("bass_slap");

        check ("live-ui: audition line",
               slap != nullptr
                   && ui::auditionLine (*slap)
                       == juce::String ("Slap Bass") + dot() + "slap bass guitar, funky");
    }

    {
        const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                .getChildFile ("kantus-live-ui-preview-" + juce::Uuid().toString());
        const auto madeFolder = folder.createDirectory().wasOk();
        const auto wav = folder.getChildFile ("bass_slap.wav");
        const auto madeFile = wav.replaceWithText ("preview");

        const auto* slap = KomitesPresets::find ("bass_slap");
        const auto* electric = KomitesPresets::find ("bass_electric");

        bool ok = madeFolder && madeFile && slap != nullptr && electric != nullptr;

        if (ok)
        {
            const auto found = ui::previewFile (folder, *slap);
            ok = ok && found.has_value() && found->getFullPathName() == wav.getFullPathName()
                    && ! ui::previewFile (folder, *electric).has_value();
        }

        folder.deleteRecursively();
        check ("live-ui: preview file finds <id>.wav", ok);
    }

    //==============================================================================================
    // 19. Launchkey knobs
    //==============================================================================================
    {
        bool mappingOk = true;

        for (int i = 0; i < 8; ++i)
        {
            const auto knob = ui::knobForController (21 + i);
            mappingOk = mappingOk && knob.has_value() && static_cast<int> (*knob) == i;
        }

        check ("live-ui: knob map covers CC 21..28 only",
               mappingOk && ! ui::knobForController (20).has_value()
                   && ! ui::knobForController (29).has_value());
    }

    {
        KomitesController::PlayerState state;

        const auto followHigh = ui::applyKnob (state, ui::Knob::follow, 127);
        const auto followHighValue = state.follow;
        const auto followLow = ui::applyKnob (state, ui::Knob::follow, 0);
        const auto followLowValue = state.follow;

        const auto mirrorLow = ui::applyKnob (state, ui::Knob::mirror, 0);
        const auto mirrorLowValue = state.mirror;
        const auto mirrorHigh = ui::applyKnob (state, ui::Knob::mirror, 127);
        const auto mirrorHighValue = state.mirror;

        check ("live-ui: follow and mirror knobs map through percent",
               followHigh && followLow && followHighValue == 3.0f && followLowValue == 0.0f
                   && mirrorLow && mirrorHigh && mirrorLowValue == -1.0f && mirrorHighValue == 1.0f);
    }

    {
        KomitesController::PlayerState state;
        state.follow = 1.25f;
        state.styleAmount = 2.0f;
        state.variation = 0.9f;
        state.roleStrength = 2.0f;
        state.mirror = 0.25f;
        state.coarseStyle = 0.1f;
        state.fineStyle = 0.2f;

        const auto blend = ui::applyKnob (state, ui::Knob::blend, 64);
        const auto volume = ui::applyKnob (state, ui::Knob::volume, 64);
        const auto send = ui::applyKnob (state, ui::Knob::send, 64);

        check ("live-ui: blend, volume and send knobs leave the state alone",
               ! blend && ! volume && ! send
                   && state.follow == 1.25f && state.styleAmount == 2.0f
                   && state.variation == 0.9f && state.roleStrength == 2.0f
                   && state.mirror == 0.25f && state.coarseStyle == 0.1f
                   && state.fineStyle == 0.2f);
    }

    //==============================================================================================
    // 20. Shift+R
    //==============================================================================================
    {
        const auto shift = juce::ModifierKeys::shiftModifier;

        check ("live-ui: Shift+R is Keep last pass",
               ui::isKeepLastPassKey (juce::KeyPress ('R', shift, 'R'))
                   && ui::isKeepLastPassKey (juce::KeyPress ('r', shift, 'r'))
                   && ! ui::isKeepLastPassKey (juce::KeyPress ('R', 0, 'R'))
                   && ! ui::isKeepLastPassKey (juce::KeyPress ('R', shift | juce::ModifierKeys::ctrlModifier, 'R'))
                   && ! ui::isKeepLastPassKey (juce::KeyPress ('R', shift | juce::ModifierKeys::altModifier, 'R')));
    }

    //==============================================================================================
    // 21. Settings fields
    //==============================================================================================
    {
        const auto root = juce::File::getSpecialLocation (juce::File::tempDirectory)
                              .getChildFile ("kantus-live-ui-settings-" + juce::Uuid().toString());
        const auto madeRoot = root.createDirectory().wasOk();
        const auto file = root.getChildFile ("python.exe");
        const auto madeFile = file.replaceWithText ("python");
        const auto folder = root.getChildFile ("engine");
        const auto madeFolder = folder.createDirectory().wasOk();
        const auto missing = root.getChildFile ("missing");

        KomitesEngineService::Settings settings;
        settings.pythonExe = file;
        settings.serverScript = missing;
        settings.portDir = folder;
        settings.modelDir = missing;

        const auto fields = ui::settingsFields (settings);
        const auto pathOk = madeRoot && madeFile && madeFolder;

        const bool orderOk = fields[0].id == "pythonExe" && fields[0].label == "Python program"
                          && fields[1].id == "serverScript" && fields[1].label == "Engine script"
                          && fields[2].id == "portDir" && fields[2].label == "Magenta RealTime folder"
                          && fields[3].id == "modelDir" && fields[3].label == "Model folder"
                          && fields[4].id == "musicCocaDir" && fields[4].label == "MusicCoCa folder"
                          && fields[5].id == "cacheDir" && fields[5].label == "Cache folder";

        const bool okOk = fields[0].ok && ! fields[1].ok && fields[2].ok
                       && ! fields[3].ok && ! fields[4].ok && ! fields[5].ok;

        const bool folderOk = ! fields[0].isFolder && ! fields[1].isFolder
                           && fields[2].isFolder && fields[3].isFolder
                           && fields[4].isFolder && fields[5].isFolder;

        const bool valuesOk = fields[0].value == file.getFullPathName()
                           && fields[1].value == missing.getFullPathName()
                           && fields[4].value.isEmpty();

        root.deleteRecursively();
        check ("live-ui: settings fields in header order", pathOk && orderOk);
        check ("live-ui: settings fields check paths", pathOk && okOk && folderOk && valuesOk);
    }

    //==============================================================================================
    // 22. Check line
    //==============================================================================================
    check ("live-ui: check result line",
           ui::checkResultLine (true, 31.24, 28.4f, 3113851290ULL, {})
               == juce::String ("Started in 31.2 s") + dot() + "28 ms a frame" + dot() + "2.9 GB"
               && ui::checkResultLine (false, 0.0, 0.0f, 0, "no GPU")
               == "Could not start: no GPU");

    //==============================================================================================
    // 23. The Komites player's dock view
    //==============================================================================================
    runDockViewChecks (session, check);

    //==============================================================================================
    // 24. Phase 1 L3: listening controls, section energy and the Sections tab
    //==============================================================================================
    runPhase1L3Checks (session, check);
}

} // namespace kantus::tests
