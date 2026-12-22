#include "tests/PlainRequestSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/KomitesController.h"
#include "engine/MarkerController.h"
#include "engine/PlainRequest.h"
#include "engine/ProjectController.h"
#include "engine/TempoGrid.h"
#include "ui/AskLineComponent.h"
#include "ui/CommandRegistry.h"
#include "ui/MainComponent.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <tracktion_engine/tracktion_engine.h>

namespace te = tracktion;

namespace kantus::tests {

namespace {

/** A song with four tracks and four sections; bar 9 is where the playhead stands. */
SongFacts smallSong()
{
    SongFacts facts;
    facts.tracks = { { "1", "Drums", true, false, false, -3.0f, 0.0f },
                     { "2", "Funky Bass", true, false, false, 0.0f, 0.0f },
                     { "3", "Lead Vocals", false, true, false, -6.0f, 0.0f },
                     { "4", "Guitar 1", false, false, true, 0.0f, 0.0f },
                     { "5", "Guitar 2", false, false, false, 0.0f, 0.0f },
                     { "6", "Night Rhodes", true, false, false, 0.0f, 0.0f, "Keys Electric Pianos" } };
    facts.sections = { { 1, "Intro", 0.0, 16.0 }, { 2, "Verse", 16.0, 48.0 }, { 3, "Chorus", 48.0, 80.0 }, { 4, "Verse", 80.0, 112.0 } };
    facts.selectedTrackId = "2";
    facts.tempo = 100.0;
    facts.playheadBeat = 32.0;
    facts.nextChordBeat = 16.0;
    facts.beatForBar = [](int bar) { return (bar - 1) * 4.0; };
    facts.barForBeat = [](double beat) { return static_cast<int>(beat / 4.0) + 1; };
    facts.findSound = [](const juce::String& words) -> std::optional<SongFacts::Sound> {
        return words == "piano" || words == "strings" ? std::optional<SongFacts::Sound>(SongFacts::Sound { "p", "Warm " + words })
                                                      : std::nullopt;
    };
    return facts;
}

struct Example {
    const char* words;
    const char* says;
};

constexpr Example kUnderstood[] {
    { "Tempo 92", "Set the tempo to 92" },
    { "please set the tempo to ninety two", "Set the tempo to 92" },
    { "Can you make it one hundred and five bpm?", "Set the tempo to 105" },
    { "one twenty bpm", "Set the tempo to 120" },
    { "a bit faster", "Set the tempo to 103" },
    { "slow it down", "Set the tempo to 94" },
    { "6/8", "Set the time signature to 6/8" },
    { "Drums a bit quieter", "Make Drums 1.5 dB quieter" },
    { "turn up the bass", "Make Funky Bass 3 dB louder" },
    { "turn the drums and the vocals down by 2 db", "Make Drums and Lead Vocals 2 dB quieter" },
    { "The guitars are too loud.", "Make Guitar 1 and Guitar 2 3 dB quieter" },
    { "make it louder", "Make Funky Bass 3 dB louder" },
    { "set guitar 1 to minus six db", "Set Guitar 1 to -6 dB" },
    { "mute the drums", "Mute Drums" },
    { "unmute the vocals", "Unmute Lead Vocals" },
    { "solo guitar 2", "Solo Guitar 2" },
    { "make the keys louder", "Make Night Rhodes 3 dB louder" },
    { "mute the electric piano", "Mute Night Rhodes" },
    { "turn off all solos", "Turn every solo off" },
    { "unsolo everything", "Turn every solo off" },
    { "pan the drums hard left", "Pan Drums all the way left" },
    { "put the vocals in the middle", "Pan Lead Vocals to the centre" },
    { "go to bar 12", "Go to bar 12" },
    { "play from the chorus", "Play from Chorus" },
    { "play the second verse", "Play from Verse" },
    { "back to the start", "Go to the start" },
    { "loop bars five to eight", "Cycle bars 5 to 8" },
    { "loop 5-8", "Cycle bars 5 to 8" },
    { "loop the chorus", "Cycle Chorus" },
    { "stop looping", "Turn the cycle off" },
    { "chords C Am F G", "Add the chords C Am F G from bar 5" },
    { "Dm7 | G7 | Cmaj7 at bar 9", "Add the chords Dm7 G7 Cmaj7 at bar 9" },
    { "add some reverb to the vocals", "Add reverb to Lead Vocals" },
    { "give the drums some compression", "Add compression to Drums" },
    { "add an echo", "Add echo to Funky Bass" },
    { "the chorus starts here", "Start the section \"Chorus\" at bar 9" },
    { "start the chorus here", "Start the section \"Chorus\" at bar 9" },
    { "new bridge at bar 29", "Start the section \"Bridge\" at bar 29" },
    { "put an outro after the last verse", "Start the section \"Outro\" at bar 29" },
    { "rename the drums to Big Kit", "Rename Drums to Big Kit" },
    { "call it Low End", "Rename Funky Bass to Low End" },
    { "make me a chill beat", "Add Magenta drums, chill" },
    { "add a funky slap bass at 96 bpm", "Add Magenta bass, funky slap, at 96 BPM" },
    { "I want a slow funk groove", "Add Magenta drums and bass, slow funk" },
    { "a jazz trio with drums, bass and electric piano", "Add Magenta drums, bass and keys, jazz trio electric piano" },
    { "add a piano", "Add an instrument track: Warm piano" },
    { "add strings", "Add an instrument track: Warm strings" },
    { "record vocals", "Add an audio track \"Vocals\", ready to record" },
    { "add a guitar track", "Add an audio track \"Guitar\", ready to record" },
    { "let me hum a tune", "Hum a song" },
    { "master my song", "Master the song" },
    { "Undo that", "Undo" },
    { "turn on the metronome", "Turn the metronome on" },
};

/** These need someone who understands the song, or name nothing in it. */
constexpr const char* kLeftAlone[] {
    "make the chorus feel bigger", "add a bass line that follows the guitar in the chorus", "mute the trumpet",
    "make the drums play half time in the verse", "tempo 900", "loop the bridge", "what key is this in",
    "why does the mix sound muddy", "copy the verse after the chorus", "louder", "the guitar", "drums", "make it better",
    "turn the guitar down", "add chorus to the trumpet", "write lyrics about rain", "go to the bridge", "chord", "am", "add",
    "delete the drums", "put a bridge after the chorus",
};

juce::var stepArg(const std::optional<PlainRequest>& request, int step, const char* name)
{
    return request.has_value() && step < static_cast<int>(request->steps.size()) ? request->steps[static_cast<std::size_t>(step)].args[name]
                                                                                : juce::var();
}

} // namespace

void runPlainRequestSelfTests(const std::function<void(const juce::String&, bool)>& check)
{
    const auto report = [&check](const juce::String& name, bool ok) { check("plain request: " + name, ok); };
    const auto song = smallSong();

    //==============================================================================
    for (const auto& example : kUnderstood) {
        const auto request = PlainRequest::understand(example.words, song);

        const auto got = request.has_value() ? request->says : juce::String("nothing");
        report("\"" + juce::String(example.words) + "\" reads as: " + example.says
                   + (got == example.says ? juce::String() : " (got " + got + ")"),
               got == example.says && ! request->steps.empty());
    }

    for (const auto* words : kLeftAlone) {
        const auto request = PlainRequest::understand(words, song);
        report("\"" + juce::String(words) + "\" is left to Auris (" + (request.has_value() ? request->says : juce::String("-")) + ")",
               ! request.has_value());
    }

    for (const auto& words : PlainRequest::examples())
        report("the example \"" + words + "\" works", PlainRequest::understand(words, song).has_value());

    {
        const auto down = PlainRequest::understand("drums a bit quieter", song);
        report("quieter counts from where the fader is", juce::approximatelyEqual(static_cast<double>(stepArg(down, 0, "volumeDb")), -4.5));
        const auto second = PlainRequest::understand("go to the second verse", song);
        report("the second verse is the second one", juce::approximatelyEqual(static_cast<double>(stepArg(second, 0, "beat")), 80.0));
        const auto next = PlainRequest::understand("go to the verse", song);
        report("one of two verses is the next one from here", juce::approximatelyEqual(static_cast<double>(stepArg(next, 0, "beat")), 80.0));
        const auto guess = PlainRequest::understand("chill beat", song);
        const auto told = PlainRequest::understand("make a chill beat", song);
        report("only a description counts as a guess", guess.has_value() && guess->isGuess && told.has_value() && ! told->isGuess);
        report("moving around leaves no undo step", second.has_value() && second->undoName.isEmpty());
    }

    //==============================================================================
    // In a real song
    //==============================================================================
    AudioSession session(false);
    auto& edit = session.getEdit();
    auto& project = session.getProjectController();
    for (auto* track : te::getAudioTracks(edit))
        edit.deleteTrack(track);
    edit.getUndoManager().clearUndoHistory();

    MainComponent view(session);
    view.setHeadlessDialogMode(true);
    view.setSize(1440, 900);
    auto& line = view.getAskLine();
    const juce::KeyPress enter(juce::KeyPress::returnKey);
    const juce::KeyPress escape(juce::KeyPress::escapeKey);
    const auto say = [&](const juce::String& words) {
        line.setTextForTest(words);
        line.pressKeyForTest(enter);
    };
    const auto undoSteps = [&edit] { return edit.getUndoManager().getUndoDescriptions().size(); };
    const auto trackCount = [&edit] { return te::getAudioTracks(edit).size(); };

    line.setTextForTest("tempo 92");
    const auto* marked = line.getList().getSelectedItem();
    report("the first row says what Enter does, without Auris",
           marked != nullptr && marked->kind == CommandSearchList::Kind::request && marked->label == "Set the tempo to 92");
    line.pressKeyForTest(enter);
    report("Enter does it, clears the line and says so",
           juce::approximatelyEqual(edit.tempoSequence.getTempo(0)->getBpm(), 92.0) && line.getText().isEmpty()
               && ! line.isListOpen() && view.getLastNoticeForTest() == "The tempo is 92.");
    report("the undo step has the name of the request", project.getUndoDescription() == "Set the tempo to 92");
    const bool undone = view.runNoticeActionForTest();
    report("Undo in the message takes it back",
           undone && ! juce::approximatelyEqual(edit.tempoSequence.getTempo(0)->getBpm(), 92.0));

    int before = undoSteps();
    say("record vocals");
    auto* vocals = trackCount() == 1 ? te::getAudioTracks(edit)[0] : nullptr;
    report("record vocals adds an armed audio track",
           vocals != nullptr && vocals->getName() == "Vocals" && project.isTrackArmed(*vocals) && ! ProjectController::isMidiTrack(*vocals));
    report("two steps of one request are one undo step", undoSteps() == before + 1);

    before = undoSteps();
    say("chords C Am F G");
    const auto chords = ChordController::getChords(edit);
    report("chords land one a bar, as one undo step",
           chords.size() == 4 && chords[1].name == "Am" && juce::approximatelyEqual(chords[1].startBeat, 4.0) && undoSteps() == before + 1);
    report("the Chords lane comes into sight", MarkerController::areGlobalTracksVisible(edit));
    say("chords Dm G");
    report("the next chords follow the last ones",
           ChordController::getChords(edit).size() == 6 && juce::approximatelyEqual(ChordController::getChords(edit)[4].startBeat, 16.0));

    before = undoSteps();
    say("add reverb");
    report("an effect goes on the track that was just made",
           vocals != nullptr && undoSteps() == before + 1
               && [&] {
                      for (auto* plugin : vocals->pluginList)
                          if (plugin != nullptr && plugin->getName().containsIgnoreCase("reverb"))
                              return true;
                      return false;
                  }());

    before = undoSteps();
    say("start the verse at bar 5");
    say("loop the verse");
    report("a section named in words can be cycled by name",
           MarkerController::getSectionMarkers(edit).size() == 1 && edit.getTransport().looping
               && juce::approximatelyEqual(tempoGrid::beatForBarNumber(edit.tempoSequence, 5),
                                           edit.tempoSequence.toBeats(edit.getTransport().getLoopRange().getStart()).inBeats()));

    before = undoSteps();
    say("make me a funky beat at 96 bpm");
    auto* drums = trackCount() == 2 ? te::getAudioTracks(edit)[1] : nullptr;
    report("a beat is a Magenta player with the words as its style",
           drums != nullptr && komites::KomitesController::isPlayerTrack(*drums) && undoSteps() == before + 1
               && juce::approximatelyEqual(edit.tempoSequence.getTempo(0)->getBpm(), 96.0));
    report("the message offers Play", view.getLastNoticeForTest().contains("Press Play"));

    say("add a piano");
    auto* piano = trackCount() == 3 ? te::getAudioTracks(edit)[2] : nullptr;
    report("an instrument comes from the library, on a track with its name",
           piano != nullptr && ProjectController::isMidiTrack(*piano) && piano->getName().containsIgnoreCase("piano"));

    // With Auris here, music goes to Auris; a plain change still happens at once.
    AurisState here;
    here.connected = true;
    line.setAurisState(here);
    juce::StringArray asked;
    line.onAsk = [&asked](const juce::String& words) { asked.add(words); };
    say("make me a chill beat");
    report("with Auris here, new music goes to Auris", asked == juce::StringArray("make me a chill beat") && trackCount() == 3);
    say("tempo 120");
    report("with Auris here, a plain change still happens at once",
           asked.size() == 1 && juce::approximatelyEqual(edit.tempoSequence.getTempo(0)->getBpm(), 120.0));
    line.takeSpokenWords("Tempo ninety.");
    report("spoken words do the same", asked.size() == 1 && juce::approximatelyEqual(edit.tempoSequence.getTempo(0)->getBpm(), 90.0));
    line.takeSpokenWords("Make the ending bigger.");
    report("spoken words that aren't plain go to Auris", asked.size() == 2);

    // Escape closes an answer, but not a question.
    int escapes = 0;
    line.onEscape = [&escapes] { ++escapes; };
    line.setTextForTest("something");
    line.pressKeyForTest(escape);
    const int withWords = escapes;
    line.pressKeyForTest(escape);
    report("Escape clears the words first, then closes Auris's answer", withWords == 0 && escapes == 1);
}

} // namespace kantus::tests
