#include "tests/LiveUiArrangeSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesPresets.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "ui/KomitesUiModel.h"
#include "ui/NewTracksDialog.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <memory>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

bool writeSilentWav (const juce::File& file)
{
    file.deleteFile();
    auto fileStream = file.createOutputStream();

    if (fileStream == nullptr || ! fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream (std::move (fileStream));
    juce::WavAudioFormat wav;
    const auto writerOptions = juce::AudioFormatWriterOptions()
                                   .withSampleRate (48000.0)
                                   .withNumChannels (1)
                                   .withBitsPerSample (16);
    auto writer = wav.createWriterFor (stream, writerOptions);

    if (writer == nullptr)
        return false;

    juce::AudioBuffer<float> buffer (1, 480);
    buffer.clear();
    return writer->writeFromAudioSampleBuffer (buffer, 0, buffer.getNumSamples());
}

bool sameStrings (const juce::StringArray& a, const juce::StringArray& b)
{
    return a == b;
}

/** Deletes every track it is given when the scope ends. */
struct TrackCleanup {
    explicit TrackCleanup (ProjectController& projectRef) : project (projectRef) {}

    ~TrackCleanup()
    {
        for (auto* track : tracks)
            if (track != nullptr)
                project.deleteTrack (*track);
    }

    void add (te::AudioTrack* track) { tracks.push_back (track); }

    ProjectController& project;
    std::vector<te::AudioTrack*> tracks;
};

} // namespace

void runLiveUiArrangeSelfTests (AudioSession& session, const std::function<void (const juce::String&, bool)>& check)
{
    using namespace kantus::komites;

    auto* controller = session.getKomitesController();
    auto* service = session.getKomitesService();

    check ("live-ui arrange setup: the session has a service and a controller",
           service != nullptr && controller != nullptr);

    if (service == nullptr || controller == nullptr)
        return;

    auto& edit = session.getEdit();
    auto& project = session.getProjectController();
    NormaLookAndFeel laf;
    TrackCleanup cleanup (project);

    // 1. A player draws in the player amber and says Komites; an ordinary audio track is unchanged.
    {
        auto* player = controller->createPlayer ("bass_slap");
        auto plainTrack = edit.insertNewAudioTrack (te::TrackInsertPoint::getEndOfTracks (edit), nullptr, true);
        auto* plain = plainTrack.get();
        cleanup.add (player);
        cleanup.add (plain);

        ArrangeTimelineComponent view (edit, project, laf);
        view.setKomitesController (controller);
        view.refreshFromEdit();

        const bool playerOk = player != nullptr
                              && view.getTrackAccentColorForTest (*player) == laf.daw().track_player
                              && view.getTrackTypeBadgeForTest (*player) == "Magenta";
        const bool plainOk = plain != nullptr
                             && view.getTrackAccentColorForTest (*plain) == laf.daw().track_audio
                             && view.getTrackTypeBadgeForTest (*plain) == "Audio";

        check ("live-ui arrange: a player's accent and type badge", playerOk && plainOk);
    }

    // 2. The header meta row: role glyphs for each role and the preset's label as the style.
    {
        auto* player = controller->createPlayer ("bass_slap");
        cleanup.add (player);

        ArrangeTimelineComponent view (edit, project, laf);
        view.setKomitesController (controller);
        view.refreshFromEdit();

        if (player == nullptr) {
            check ("live-ui arrange: role glyphs follow the role", false);
        } else {
            const auto preset = KomitesPresets::find ("bass_slap");
            const bool styleOk = view.getTrackStyleLineForTest (*player) == juce::String (preset->label);

            const bool bassOk = sameStrings (view.getTrackRoleGlyphsForTest (*player),
                                             juce::StringArray { "B" });

            auto state = controller->getState (*player);
            bool mixedOk = false;
            bool autoOk = false;

            if (state.has_value()) {
                auto mixed = *state;
                mixed.role = "bass+drums";
                controller->setState (*player, mixed);
                mixedOk = sameStrings (view.getTrackRoleGlyphsForTest (*player),
                                       juce::StringArray { "B", "D" });

                auto autoRole = *state;
                autoRole.role = {};
                controller->setState (*player, autoRole);
                autoOk = sameStrings (view.getTrackRoleGlyphsForTest (*player),
                                      juce::StringArray { "A" });
            }

            check ("live-ui arrange: role glyphs follow the role and the style line names the preset",
                   styleOk && bassOk && mixedOk && autoOk);
        }
    }

    // 2b. A section the player rests in says so in its lane, until a region is there.
    {
        auto* player = controller->createPlayer ("bass_slap");
        cleanup.add (player);
        const int verse = MarkerController::add (edit, "Verse", 0.0, 32.0).markerId;
        const int chorus = MarkerController::add (edit, "Chorus", 32.0, 32.0).markerId;

        ArrangeTimelineComponent view (edit, project, laf);
        view.setKomitesController (controller);
        view.setSize (1200, 600);
        view.refreshFromEdit();
        const juce::Rectangle<int> lane (0, 100, 1200, 40);
        const bool none = player != nullptr && view.getSilentLabelBounds (*player, lane).empty();
        bool one = false, gone = false;

        if (player != nullptr) {
            auto state = controller->getState (*player);
            KomitesController::SectionStyle rest;
            rest.markerId = verse;
            rest.tacet = true;
            state->sections.add (rest);
            controller->setState (*player, *state);
            view.refreshFromEdit();
            one = view.getSilentLabelBounds (*player, lane).size() == 1;

            const auto range = te::TimeRange (te::TimePosition::fromSeconds (0.0), te::TimePosition::fromSeconds (8.0));
            player->insertNewClip (te::TrackItem::Type::midi, "Part", range, nullptr);
            view.refreshFromEdit();
            gone = view.getSilentLabelBounds (*player, lane).empty();
        }

        check ("live-ui arrange: a player's rest stands in its lane as Silent, unless a region is there", none && one && gone);
        MarkerController::remove (edit, verse);
        MarkerController::remove (edit, chorus);
    }

    // 3. The state word: no takes, live, then two kept takes.
    {
        auto* player = controller->createPlayer ("bass_slap");
        cleanup.add (player);

        ArrangeTimelineComponent view (edit, project, laf);
        view.setKomitesController (controller);
        view.refreshFromEdit();

        bool noTakesOk = false;
        bool liveOk = false;
        bool takesOk = false;

        if (player != nullptr) {
            const auto trackId = player->itemID.toString();
            noTakesOk = view.getTrackStateBadgeForTest (*player).text == "No takes yet";

            service->setLiveStateOverrideForScreenshot (trackId, KomitesEngineService::PlayerLiveState::live);
            liveOk = view.getTrackStateBadgeForTest (*player).text == "Live";

            const auto tempDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                     .getChildFile ("kantus-live-ui-arrange-"
                                                    + juce::String::toHexString (
                                                        juce::Random::getSystemRandom().nextInt64()));
            tempDir.createDirectory();

            const auto first = tempDir.getChildFile ("take-1.wav");
            const auto second = tempDir.getChildFile ("take-2.wav");
            const bool wavs = writeSilentWav (first) && writeSilentWav (second);

            ProjectController::TakeInfo take;
            take.startBeat = 0.0;
            take.lengthBeats = 2.0;
            take.audioFile = first;
            project.addTakeToRegionFolder (*player, {}, take, ProjectController::TakeFolderKind::audio);

            take.startBeat = 2.0;
            take.audioFile = second;
            project.addTakeToRegionFolder (*player, {}, take, ProjectController::TakeFolderKind::audio);

            service->setLiveStateOverrideForScreenshot (trackId, KomitesEngineService::PlayerLiveState::off);
            takesOk = wavs && view.getTrackStateBadgeForTest (*player).text == "Plays its takes";

            tempDir.deleteRecursively();
        }

        check ("live-ui arrange: the state word for no takes, live and kept takes",
               noTakesOk && liveOk && takesOk);

        // One switch says it on a Magenta track, in place of the I button.
        auto* recorded = project.addAudioTrack ("Recorded");
        cleanup.add (recorded);
        view.setSize (1200, 4000);
        view.refreshFromEdit();
        bool switchOk = player != nullptr && recorded != nullptr && view.getLiveSwitchForTest (*recorded) == nullptr
                        && view.getLiveSwitchForTest (*player) != nullptr;

        if (switchOk)
        {
            auto& liveSwitch = *view.getLiveSwitchForTest (*player);
            const bool shown = liveSwitch.isVisible() && ! liveSwitch.isLive();
            liveSwitch.choose (true);
            const bool on = project.isTrackMonitoring (*player);
            project.setTrackMonitoring (*player, false);
            view.refreshFromEdit();
            const auto states = view.getHeaderWidgetStatesForTest().joinIntoString (" ");
            switchOk = shown && on && ! view.getLiveSwitchForTest (*player)->isLive() && states.contains ("|iv0") && states.contains ("|lv1");
        }

        check ("live-ui arrange: a Magenta track has the Live or Takes switch in place of I", switchOk);
    }

    // 4. New Tracks: the first card is a Komites player, the families follow the model, and the
    //    request carries the chosen preset and the open-player toggle.
    {
        int acceptCount = 0;
        NewTracksRequest accepted;
        NewTracksDialog dialog (NewTracksOptions {}, laf,
                                [&acceptCount, &accepted] (const NewTracksRequest& request) {
                                    ++acceptCount;
                                    accepted = request;
                                });

        const auto firstCard = dialog.getKindCardKindForTest (0);
        dialog.selectKindCardForTest (0);
        const bool cardOk = firstCard == NewTracksRequest::Kind::komitesPlayer
                            && dialog.getRequestForTest().kind == NewTracksRequest::Kind::komitesPlayer;

        juce::StringArray modelFamilies;
        juce::String secondBassId;

        for (const auto& group : ui::presetGroups()) {
            modelFamilies.add (group.family);

            if (group.family == "Bass" && group.presets.size() > 1)
                secondBassId = group.presets[1]->id;
        }

        const bool familiesOk = dialog.getKomitesFamilyHeadersForTest() == modelFamilies
                                && secondBassId.isNotEmpty();

        const bool selected = secondBassId.isNotEmpty()
                              && dialog.selectKomitesPresetForTest (secondBassId);
        const bool createOn = dialog.isCreateEnabledForTest();

        dialog.setSize (640, 420);
        const auto sheet = dialog.createComponentSnapshot (dialog.getLocalBounds(), false, 1.0f);
        const bool painted = sheet.isValid() && sheet.getWidth() == 640 && sheet.getHeight() == 420;

        dialog.acceptForTest();

        check ("live-ui arrange: New Tracks makes a Komites player with the chosen preset",
               cardOk && familiesOk && selected && createOn && painted && acceptCount == 1
                   && accepted.kind == NewTracksRequest::Kind::komitesPlayer
                   && accepted.komitesPresetId == secondBassId
                   && accepted.openKomitesEditor && ! accepted.komitesDrumsAndBass);

        const bool shown = dialog.isDrumsAndBassShownForTest();
        dialog.pressDrumsAndBassForTest();
        const bool pair = acceptCount == 2 && accepted.komitesDrumsAndBass && accepted.komitesPresetId == secondBassId
                          && ! dialog.getRequestForTest().komitesDrumsAndBass;
        dialog.selectKindForTest (NewTracksRequest::Kind::audio);
        check ("live-ui arrange: New Tracks has one button for drums and bass together, for players only",
               shown && pair && ! dialog.isDrumsAndBassShownForTest());
    }

    // 5. Two players and their state words paint at both layout sizes.
    {
        auto* first = controller->createPlayer ("bass_slap");
        auto* second = controller->createPlayer ("drums_funk");
        cleanup.add (first);
        cleanup.add (second);

        ArrangeTimelineComponent view (edit, project, laf);
        view.setKomitesController (controller);
        view.refreshFromEdit();
        view.refreshKomitesFactsForTest();

        view.setSize (1600, 900);
        const auto wide = view.createComponentSnapshot (view.getLocalBounds(), false, 1.0f);

        view.setSize (900, 600);
        const auto narrow = view.createComponentSnapshot (view.getLocalBounds(), false, 1.0f);

        check ("live-ui arrange: two players paint at 1600 x 900 and 900 x 600",
               first != nullptr && second != nullptr
                   && wide.isValid() && narrow.isValid()
                   && wide.getWidth() == 1600 && wide.getHeight() == 900
                   && narrow.getWidth() == 900 && narrow.getHeight() == 600);
    }
}

} // namespace kantus::tests
