#include "tests/PartFitSelfTests.h"

#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/KomitesController.h"
#include "engine/MarkerController.h"
#include "engine/PartFit.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"
#include "engine/WavFiles.h"
#include "ui/MagentaParts.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <functional>

namespace kantus::tests {

namespace {

using namespace kantus::komites;
namespace te = tracktion;
using State = KomitesController::PlayerState;

struct TempFolder
{
    TempFolder()
        : dir (juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("KantusPartFit_" + juce::Uuid().toString()))
    {
        dir.createDirectory();
    }

    ~TempFolder() { dir.deleteRecursively(); }

    juce::File dir;
};

/** 120 BPM, 4/4. Verse on bars 1-2, Chorus on bars 3-4; Am F C G, one a bar. A bass whose take was
    written over all of it, and a keys player without one. */
struct Song
{
    Song()
    {
        auto& edit = session.getEdit();
        edit.tempoSequence.getTempo (0)->setBpm (120.0);

        for (const auto& marker : MarkerController::getSectionMarkers (edit))
            MarkerController::remove (edit, marker.markerId);

        if (auto* chords = edit.getChordTrack())
            edit.deleteTrack (chords);

        verse = MarkerController::add (edit, "Verse", 0.0, 8.0).markerId;
        chorus = MarkerController::add (edit, "Chorus", 8.0, 8.0).markerId;
        const char* names[] { "Am", "F", "C", "G" };

        for (int bar = 0; bar < 4; ++bar)
            chords.push_back (ChordController::addChord (edit, names[bar], bar * 4.0, 4.0)->itemID);

        bass = session.getKomitesController()->createPlayer ("bass_slap", "Bass");
        keys = session.getKomitesController()->createPlayer ("bass_slap", "Keys");

        for (auto* track : { bass, keys })
            change ([] (State& state)
            {
                state.followChords = true;
                state.styleText = "warm";
                state.sections.clear();
            }, *track);

        juce::AudioBuffer<float> audio (2, 8 * 48000);
        audio.clear();
        wav = folder.dir.getChildFile ("part.wav");
        writeFloatWav (wav, audio, 48000.0);
        write (*bass);
        undo::sealOpenTransaction (edit);
    }

    void change (const std::function<void (State&)>& how, te::AudioTrack& track)
    {
        auto state = session.getKomitesController()->getState (track).value_or (State {});
        how (state);
        const auto tree = state.toValueTree();
        track.state.removeChild (track.state.getChildWithName (tree.getType()), nullptr);
        track.state.addChild (tree, -1, nullptr);
    }

    void change (const std::function<void (State&)>& how) { change (how, *bass); }

    void section (int markerId, const std::function<void (KomitesController::SectionStyle&)>& how)
    {
        change ([&] (State& state)
        {
            KomitesController::SectionStyle style;
            style.markerId = markerId;
            how (style);
            state.sections.add (style);
        });
    }

    /** What PartWriter does at the end of a part: a take with a note of what it was made for. */
    void write (te::AudioTrack& track, bool ownWords = false, bool stamped = true, double start = 0.0, double length = 16.0)
    {
        ProjectController::TakeInfo take;
        take.name = "Part";
        take.audioFile = wav;
        take.startBeat = start;
        take.lengthBeats = length;
        auto* metadata = new juce::DynamicObject();
        metadata->setProperty ("written", "Whole Song");

        if (stamped)
            metadata->setProperty ("madeFor", PartFit::madeFor (session.getEdit(), *session.getKomitesController()->getState (track),
                                                                start, start + length, ownWords));

        take.metadataJson = juce::JSON::toString (juce::var (metadata), true);
        undo::beginTransaction (session.getEdit(), "Write Part");
        project.addTakeInPlace (track, take, ProjectController::TakeFolderKind::audio);
        undo::sealOpenTransaction (session.getEdit());
    }

    /** "bars 1-2 Style changed; ..." in quarter-note bars. */
    juce::String misfits()
    {
        juce::StringArray all;

        for (const auto& misfit : PartFit::find (session.getEdit(), project))
            all.add (juce::String (misfit.startBeat / 4.0 + 1.0, 0) + "-" + juce::String (misfit.endBeat / 4.0, 0) + " " + misfit.why
                     + (misfit.silentNow ? " (silent)" : ""));

        return all.joinIntoString ("; ");
    }

    int clipsAt (double beat)
    {
        const auto time = session.getEdit().tempoSequence.toTime (te::BeatPosition::fromBeats (beat));
        int count = 0;

        for (auto* clip : bass->getClips())
            count += clip->getEditTimeRange().contains (time) ? 1 : 0;

        return count;
    }

    TempFolder folder;
    AudioSession session { false };
    ProjectController& project { session.getProjectController() };
    te::AudioTrack* bass = nullptr;
    te::AudioTrack* keys = nullptr;
    int verse = 0, chorus = 0;
    std::vector<te::EditItemID> chords;
    juce::File wav;
};

void runFindChecks (const CheckFn& check)
{
    const auto expect = [&check] (const juce::String& what, Song& song, const juce::String& wanted)
    {
        const auto found = song.misfits();
        check ("part-fit: " + what + (found == wanted ? juce::String() : " (found \"" + found + "\")"), found == wanted);
    };

    {
        Song song;
        auto& edit = song.session.getEdit();
        expect ("a part fits the song it was written for", song, {});
        ChordController::setChord (edit, song.chords[1], "Dm");
        expect ("another chord concerns the bar it is in", song, "2-2 Chords changed");
        ChordController::setChord (edit, song.chords[3], "E7");
        expect ("two places with one bar between them are one", song, "2-4 Chords changed");
        edit.getUndoManager().undo();
        edit.getUndoManager().undo();
        expect ("undo makes it fit again", song, {});
    }

    {
        Song song;
        auto& edit = song.session.getEdit();
        ChordController::setChord (edit, song.chords[0], "Bb");
        song.write (*song.bass);
        ChordController::setChord (edit, song.chords[0], "A#");
        expect ("the same chord in another spelling still fits", song, {});
        song.change ([] (State& state) { state.followChords = false; });
        ChordController::setChord (edit, song.chords[0], "E");
        expect ("a player that does not follow the chords does not mind other chords", song, {});
    }

    {
        Song song;
        auto& edit = song.session.getEdit();
        edit.getUndoManager().undo(); // the part over both sections, which would be cut in two
        song.write (*song.bass, false, true, 0.0, 8.0);
        song.write (*song.bass, false, true, 8.0, 8.0);
        const auto move = ArrangementController::moveSection (edit, song.project, song.chorus, song.verse);
        juce::String first;
        for (const auto& chord : ChordController::getChords (edit))
            if (chord.startBeat < 0.01)
                first = chord.name;
        check ("part-fit: the sections change places, with their chords and parts (" + move.message + ", " + first + ")",
               move.ok && first == "C" && song.clipsAt (2.0) == 1);
        expect ("a part that moves along with its section and its chords still fits", song, {});
    }

    {
        Song song;
        song.section (song.chorus, [] (auto& style) { style.styleText = "busy sixteenths"; });
        expect ("a section's new style concerns that section", song, "3-4 Style changed");
        song.change ([] (State& state) { state.sections.clear(); state.styleText = "bright"; });
        expect ("the player's own new style concerns the whole part", song, "1-4 Style changed");
    }

    {
        Song song;
        song.section (song.verse, [] (auto& style) { style.energy = 0; });
        expect ("so does its energy", song, "1-2 Energy changed");
        ChordController::setChord (song.session.getEdit(), song.chords[0], "E");
        expect ("two reasons together have one name", song, "1-2 The song changed");
    }

    {
        Song song;
        song.session.getEdit().tempoSequence.getTempo (0)->setBpm (96.0);
        expect ("another tempo concerns every bar", song, "1-4 Tempo changed");
    }

    {
        Song song;
        song.write (*song.bass, true);
        song.change ([] (State& state) { state.styleText = "bright"; });
        expect ("a take in words of its own does not follow the player's", song, {});
        song.write (*song.bass, false, false);
        song.change ([] (State& state) { state.styleText = "dark"; });
        expect ("a take that does not say what it was made for is left alone", song, {});
    }

    {
        // Detect Chords after the part: the chords come from the music, the part included.
        Song song;
        auto& edit = song.session.getEdit();

        for (const auto id : song.chords)
            ChordController::removeChord (edit, id);

        song.write (*song.bass);
        ChordController::ChordInfo heard, written;
        heard.name = "Em";
        heard.startBeat = 0.0;
        heard.lengthBeats = 4.0;
        heard.heard = true;
        ChordController::replaceChordsInRange (edit, { heard }, 0.0, 4.0, "Detect Chords");
        expect ("chords that Kantus heard in the music do not make its parts wrong", song, {});
        written.name = "G";
        written.startBeat = 4.0;
        written.lengthBeats = 4.0;
        ChordController::replaceChordsInRange (edit, { written }, 4.0, 8.0, "Chords");
        expect ("chords you write do", song, "2-2 Chords changed");
        ChordController::setChord (edit, ChordController::getChords (edit)[0].clipId, "C");
        expect ("and so does a heard one that you change", song, "1-2 Chords changed");
    }

    {
        Song song;
        song.change ([] (State& state) { state.styleText = "bright"; });
        song.project.setTrackMonitoring (*song.bass, true);
        expect ("a player that plays live has no part to worry about", song, {});
    }
}

void runAnswerChecks (const CheckFn& check)
{
    Song song;
    auto& edit = song.session.getEdit();
    song.section (song.chorus, [] (auto& style) { style.tacet = true; });
    const auto silent = PartFit::find (edit, song.project);
    const bool marked = song.misfits() == "3-4 Silent here now (silent)";
    undo::sealOpenTransaction (edit);
    const bool done = PartFit::silence (edit, song.project, silent);
    undo::sealOpenTransaction (edit);
    const bool quiet = song.clipsAt (2.0) == 1 && song.clipsAt (12.0) == 0 && song.misfits().isEmpty();
    edit.getUndoManager().undo();
    check ("part-fit: bars that are to be silent are taken out, and one undo brings them back",
           marked && done && quiet && song.clipsAt (12.0) == 1 && song.misfits() == "3-4 Silent here now (silent)");

    song.change ([] (State& state) { state.sections.clear(); });
    ChordController::setChord (edit, song.chords[1], "Dm");
    ChordController::setChord (edit, song.chords[3], "E7");
    undo::sealOpenTransaction (edit);
    auto misfits = PartFit::find (edit, song.project);
    misfits[0].endBeat = 8.0; // only the Verse
    const bool kept = PartFit::keepAsTheyAre (edit, song.project, misfits);
    undo::sealOpenTransaction (edit);
    const auto rest = song.misfits();
    ChordController::setChord (edit, song.chords[1], "C");
    const auto changedAgain = song.misfits();
    edit.getUndoManager().undo();
    edit.getUndoManager().undo();
    check ("part-fit: Keep It as It Is is for these bars and this change only (" + rest + "; " + changedAgain + ")",
           kept && rest == "4-4 Chords changed" && changedAgain == "2-4 Chords changed" && song.misfits() == "2-4 Chords changed");

    // Part of the take only: a later part has taken the Chorus over.
    song.write (*song.bass, false, true, 8.0, 8.0);
    check ("part-fit: only what sounds is looked at", song.misfits() == "2-2 Chords changed");
}

void runScreenChecks (const CheckFn& check)
{
    Song song;
    auto& edit = song.session.getEdit();
    NormaLookAndFeel laf;
    ArrangeTimelineComponent view (edit, song.project, laf);
    view.setAudioSession (&song.session);
    view.setSize (1400, 700);
    view.refreshFromEdit();
    juce::StringArray notices;
    int refreshes = 0;
    MagentaParts::Window window;
    window.refresh = [&refreshes] { ++refreshes; };
    window.showTake = [] (const juce::String&, const juce::String&) {};
    window.notice = [&notices] (const juce::String& text, const juce::String&, std::function<void()>) { notices.add (text); };
    window.play = [] {};
    MagentaParts parts (song.session, &view, window);

    parts.tick();
    const bool clean = view.getLaneNotes().empty() && parts.getUpdateLabel (parts.getMisfits()).isEmpty();
    ChordController::setChord (edit, song.chords[1], "Dm");
    parts.tick();
    const auto notes = view.getLaneNotes();
    const bool noted = notes.size() == 1 && notes[0].text == "Chords changed" && notes[0].kind == LaneNote::Kind::doesNotFit
                       && notes[0].trackId == song.bass->itemID.toString()
                       && juce::exactlyEqual (notes[0].startBeat, 4.0) && juce::exactlyEqual (notes[0].endBeat, 8.0);
    check ("part-fit: the timeline says which bars no longer fit, and why", clean && noted);
    check ("part-fit: its words are on those bars", noted && ! view.getLaneNoteLabelBounds (notes[0]).isEmpty()
                                                       && view.getLocalBounds().contains (view.getLaneNoteLabelBounds (notes[0])));
    check ("part-fit: the button names the player",
           parts.getUpdateLabel (parts.getMisfits()) == "Update Bass" && parts.getMisfits (song.keys->itemID.toString()).empty());

    song.write (*song.keys);
    ChordController::setChord (edit, song.chords[2], "E7");
    parts.tick();
    check ("part-fit: or counts them", parts.getUpdateLabel (parts.getMisfits()) == "Update 2 parts");
    const auto oneLabel = parts.getUpdateLabelForPlayer (parts.getMisfits()[0].trackId);
    check ("part-fit: a player's own button names the bars (" + oneLabel + ")", oneLabel.startsWith ("Update bar"));

    // No Magenta here: it says so, and the marks stay.
    parts.update (parts.getMisfits());
    check ("part-fit: without Magenta an update says why nothing happens",
           notices.size() == 1 && notices[0].contains ("Magenta is not running") && parts.getMisfits().size() == 2);
    parts.keep (parts.getMisfits());
    check ("part-fit: Keep It as It Is takes the marks away", parts.getMisfits().empty() && view.getLaneNotes().empty());

    song.section (song.chorus, [] (auto& style) { style.tacet = true; });
    parts.tick();
    const auto label = parts.getUpdateLabel (parts.getMisfits());
    parts.update (parts.getMisfits());
    check ("part-fit: a player that is silent now is offered silence",
           label == "Silence Bass" && parts.getMisfits().empty() && song.clipsAt (12.0) == 0 && refreshes == 1
               && notices[notices.size() - 1] == "Bass is silent there now.");
}

} // namespace

void runPartFitSelfTests (const CheckFn& check)
{
    runFindChecks (check);
    runAnswerChecks (check);
    runScreenChecks (check);
}

} // namespace kantus::tests
