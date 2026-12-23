#include "tests/BigSongSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/KomitesController.h"
#include "engine/KomitesPresets.h"
#include "engine/LeadInPlayback.h"
#include "engine/LeadIns.h"
#include "engine/MarkerController.h"
#include "engine/PartFit.h"
#include "engine/ProjectController.h"
#include "engine/SongChanges.h"
#include "engine/UndoScope.h"
#include "engine/WavFiles.h"
#include "ui/MainComponent.h"
#include "ui/views/ArrangeTimelineComponent.h"

namespace kantus::tests {

namespace {

namespace te = tracktion;
using namespace kantus::komites;

struct TempFolder
{
    TempFolder()
        : dir (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("KantusBigSong_" + juce::Uuid().toString()))
    {
        dir.createDirectory();
    }

    ~TempFolder() { dir.deleteRecursively(); }

    juce::File dir;
};

constexpr int kBars = 150, kSections = 10, kPlayers = 12, kAudioTracks = 10, kMidiTracks = 10, kTakes = 3;
constexpr double kSectionBeats = kBars * 4.0 / kSections;

void makeSong (AudioSession& session, const juce::File& folder)
{
    auto& edit = session.getEdit();
    auto& project = session.getProjectController();
    edit.tempoSequence.getTempo (0)->setBpm (120.0);

    const char* names[] { "Intro", "Verse", "Chorus", "Verse", "Chorus", "Bridge", "Chorus", "Verse", "Chorus", "Outro" };

    for (int i = 0; i < kSections; ++i)
    {
        const auto section = MarkerController::add (edit, names[i], i * kSectionBeats, kSectionBeats);
        if (i > 0)
        {
            auto leadIn = LeadIns::buildUp (edit, section.markerId);
            leadIn[LeadInPart::stop] = 1.0;
            LeadIns::set (edit, section.markerId, leadIn);
        }
    }

    const char* chords[] { "Am", "F", "C", "G", "Dm7", "E7" };

    for (int bar = 0; bar < kBars; ++bar)
        ChordController::addChord (edit, chords[bar % 6], bar * 4.0, 4.0);

    juce::AudioBuffer<float> audio (2, static_cast<int> (kSectionBeats * 0.5 * 48000.0));

    for (int i = 0; i < audio.getNumSamples(); ++i)
        for (int channel = 0; channel < 2; ++channel)
            audio.setSample (channel, i, 0.2f * std::sin (0.02f * static_cast<float> (i)) * std::exp (-static_cast<float> (i % 24000) / 6000.0f));

    const auto wav = folder.getChildFile ("part.wav");
    writeFloatWav (wav, audio, 48000.0);

    for (int player = 0; player < kPlayers; ++player)
    {
        auto* track = session.getKomitesController()->createPlayer (KomitesPresets::all()[player * 5].id, {});
        const auto state = *session.getKomitesController()->getState (*track);

        for (int section = 0; section < kSections; ++section)
            for (int number = 0; number < kTakes; ++number)
            {
                ProjectController::TakeInfo take;
                take.name = "Magenta Take " + juce::String (number + 1);
                take.audioFile = wav;
                take.startBeat = section * kSectionBeats;
                take.lengthBeats = kSectionBeats;
                auto* metadata = new juce::DynamicObject();
                metadata->setProperty ("madeFor", PartFit::madeFor (edit, state, take.startBeat, take.startBeat + kSectionBeats, false));
                take.metadataJson = juce::JSON::toString (juce::var (metadata), true);
                project.addTakeInPlace (*track, take, ProjectController::TakeFolderKind::audio);
            }
    }

    for (int i = 0; i < kAudioTracks; ++i)
    {
        auto* track = project.addAudioTrack ("Audio " + juce::String (i + 1));

        for (int section = 0; section < kSections; ++section)
            project.importAudioFile (*track, wav, section * kSectionBeats);
    }

    for (int i = 0; i < kMidiTracks; ++i)
    {
        auto* track = project.addMidiTrack ("Notes " + juce::String (i + 1));

        for (int section = 0; section < kSections; ++section)
        {
            const auto from = edit.tempoSequence.toTime (te::BeatPosition::fromBeats (section * kSectionBeats));
            const auto to = edit.tempoSequence.toTime (te::BeatPosition::fromBeats ((section + 1) * kSectionBeats));

            if (auto clip = track->insertMIDIClip ("Notes", { from, to }, nullptr))
                for (int note = 0; note < static_cast<int> (kSectionBeats) * 4; ++note)
                    clip->getSequence().addNote (48 + note * 7 % 36, te::BeatPosition::fromBeats (note * 0.25),
                                                 te::BeatDuration::fromBeats (0.2), 90, 0, nullptr);
        }
    }

    undo::clearHistory (edit);
}

} // namespace

void runBigSongSelfTests (const CheckFn& check)
{
    TempFolder folder;
    AudioSession session (false);
    auto& project = session.getProjectController();
    project.resetToEmptyProject (session.getPluginHostManager(), ProjectController::FirstTracks::none);

    const auto timed = [&check] (const juce::String& what, double limitMs, int times, const std::function<void()>& work)
    {
        const auto from = juce::Time::getMillisecondCounterHiRes();

        for (int i = 0; i < times; ++i)
            work();

        const auto ms = (juce::Time::getMillisecondCounterHiRes() - from) / times;
        check ("big song: " + what + " (" + juce::String (ms, 1) + " ms)", ms < limitMs);
    };

    timed ("made", 120000.0, 1, [&] { makeSong (session, folder.dir); });
    auto& edit = session.getEdit();
    check ("big song: 32 tracks, 150 bars, 360 takes",
           te::getAudioTracks (edit).size() == kPlayers + kAudioTracks + kMidiTracks && ChordController::getChords (edit).size() == kBars);

    timed ("where the lead-ins are", 1.0, 20, [&] { LeadIns::places (edit); });
    timed ("their sounds, read once", 1000.0, 1, [&] { LeadInPlayback::makeHits (edit, 48000.0); });
    timed ("the lead-ins for a new graph", 20.0, 5, [&]
    {
        LeadInPlayback::makeHits (edit, 48000.0);
        for (auto* track : te::getAudioTracks (edit))
            LeadInPlayback::timesFor (edit, track->itemID, 48000.0);
    });
    timed ("which parts still fit", 60.0, 3, [&] { PartFit::find (edit, project); });
    timed ("a picture of the song for Auris", 400.0, 3, [&] { SongPicture::take (edit, project); });

    MainComponent view (session);
    view.setHeadlessDialogMode (true);
    view.setSize (1920, 1080);
    view.refreshViewsAfterDocumentChangeForTest();
    view.tickForTest();

    // Into memory: getting a picture back from the graphics card would be most of the time.
    const auto paintOf = [] (juce::Component& component)
    {
        juce::Image image (juce::Image::ARGB, component.getWidth(), component.getHeight(), true, juce::SoftwareImageType());
        juce::Graphics g (image);
        component.paintEntireComponent (g, true);
    };
    const auto paint = [&] { paintOf (view); };
    timed ("the first picture of the window", 3000.0, 1, paint);
    timed ("every later one", 400.0, 3, paint);
    auto* arrange = view.getArrangeViewForTest();
    timed ("the timeline alone", 400.0, 3, [&] { paintOf (*arrange); });
    timed ("a tick with nothing new", 40.0, 20, [&] { view.tickForTest(); });

    int next = 0;
    timed ("another track selected", 150.0, 8, [&] { view.selectTrackForTest (next++ * 3 % 32); view.tickForTest(); });

    auto* first = te::getAudioTracks (edit)[0];
    timed ("a track muted", 250.0, 6, [&]
    {
        undo::beginTransaction (edit, "Mute");
        first->setMute (! first->isMuted (false));
        undo::sealOpenTransaction (edit);
        view.tickForTest();
    });
    timed ("a chord changed, and every part looked at again", 400.0, 4, [&]
    {
        ChordController::addChord (edit, next++ % 2 == 0 ? "Bb" : "Eb", 8.0, 4.0);
        view.tickForTest();
    });

    const auto chordAtBar3 = [&edit]
    {
        for (const auto& chord : ChordController::getChords (edit))
            if (std::abs (chord.startBeat - 8.0) < 0.01)
                return chord.name;

        return juce::String();
    };
    const auto before = chordAtBar3();
    timed ("undone", 400.0, 3, [&] { edit.undo(); view.tickForTest(); });
    check ("big song: Undo did something (" + before + ", " + chordAtBar3() + ")", before != chordAtBar3());

    const auto bundle = folder.dir.getChildFile ("Big.kantus");
    timed ("saved", 5000.0, 2, [&] { project.saveProjectBundle (bundle); });
    std::unique_ptr<te::Edit> loaded;
    timed ("read from the disk", 15000.0, 1, [&] { loaded = project.loadProjectBundle (bundle); });
    check ("big song: all of it is there again", loaded != nullptr && te::getAudioTracks (*loaded).size() == 32);
}

} // namespace kantus::tests
