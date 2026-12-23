#include "tests/AskLineSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/ChordController.h"
#include "engine/CommandService.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "ui/AskLineComponent.h"
#include "ui/AurisCard.h"
#include "ui/AurisSettings.h"
#include "ui/AurisState.h"
#include "ui/CommandRegistry.h"
#include "ui/ComposerComponent.h"
#include "ui/ControlBarModel.h"
#include "ui/MainComponent.h"
#include "ui/views/ArrangeTimelineComponent.h"
#include "ui/views/StartScreen.h"

#include <tracktion_engine/tracktion_engine.h>

#include <array>

namespace te = tracktion;

namespace kantus::tests {

namespace {

using Kind = CommandSearchList::Kind;

CommandSearchList::Item commandItem(const juce::String& label, const juce::String& detail = {},
                                    const juce::String& shortcut = {})
{
    CommandSearchList::Item item;
    item.label = label;
    item.detail = detail;
    item.shortcut = shortcut;
    return item;
}

void addCommand(commands::CommandRegistry& registry, const juce::String& id, const juce::String& label,
                std::function<void()> run, bool enabled = true)
{
    commands::CommandSpec spec;
    spec.id = id;
    spec.label = label;
    spec.category = "Test";
    spec.execute = std::move(run);
    spec.isEnabled = [enabled] { return enabled; };
    registry.add(std::move(spec));
}

AurisState hereAndReady()
{
    AurisState state;
    state.connected = true;
    return state;
}

const std::array<StartAction, 5> kEveryStart { StartAction::hum, StartAction::describe, StartAction::record,
                                               StartAction::jam, StartAction::open };

/** The edit of this session with every track gone. */
void clearTracks(AudioSession& session)
{
    auto& edit = session.getEdit();

    for (auto* track : te::getAudioTracks(edit))
        edit.deleteTrack(track);
}

} // namespace

int runAskLineSelfTests(AudioSession& session, const std::function<void(const juce::String&, bool)>& check)
{
    int failures = 0;
    const auto report = [&](const juce::String& name, bool ok) {
        check("ask line: " + name, ok);

        if (! ok)
            ++failures;
    };
    const juce::KeyPress enter(juce::KeyPress::returnKey);
    const juce::KeyPress escape(juce::KeyPress::escapeKey);
    const juce::KeyPress up(juce::KeyPress::upKey);

    //==============================================================================
    // How words find a command
    //==============================================================================
    {
        const auto score = [](const juce::String& words, const CommandSearchList::Item& item) {
            return CommandSearchList::matchScore(words, item);
        };
        const auto audioTrack = commandItem("New Audio Track", "Track  Add a track for a microphone or a guitar.");
        const auto bounce = commandItem("Bounce...", "File  Turn the song into an audio file.", "Ctrl+B");

        report("the start of a name beats its other words, and those beat the description",
               score("new audio", audioTrack) > score("track new", audioTrack)
                   && score("track new", audioTrack) > score("guitar track", audioTrack)
                   && score("guitar track", audioTrack) >= 0);
        auto undo = commandItem("Undo Mute Electric Bass", "Take back the last change.");
        undo.name = "Undo";
        report("a command's own name beats a longer one that begins with it",
               score("undo", undo) > score("undo", commandItem("Undo History...", "See every change.")));
        report("one short word may leave letters out",
               score("bnc", bounce) >= 0 && score("bnc", bounce) < score("audio file", bounce));
        report("add finds what is called new, by name",
               score("add track", audioTrack) > score("add track", commandItem("Add EQ", "Mix  Add an EQ to the track.")));
        report("export means Bounce before a name that begins with it",
               score("export", bounce) > score("export", commandItem("Export MIDI...", "File  Save the notes.")) && score("export midi", bounce) < 0);
        report("a key finds its command", score("ctrl+b", bounce) >= 0);
        report("a sentence matches no command by loose letters",
               score("make the chorus feel bigger", audioTrack) < 0
                   && score("make the chorus feel bigger", bounce) < 0);
    }

    //==============================================================================
    // What Enter does
    //==============================================================================
    {
        NormaLookAndFeel laf;
        commands::CommandRegistry registry;
        int bounced = 0;
        juce::StringArray asked;
        addCommand(registry, "test.bounce", "Zither Bounce", [&bounced] { ++bounced; });
        addCommand(registry, "test.blocked", "Quagga Blocked", [] {}, false);

        commands::CommandSpec valueOnly;
        valueOnly.id = "test.valueOnly";
        valueOnly.label = "Yodel Set Value";
        valueOnly.needsArguments = true;
        valueOnly.execute = [] {};
        registry.add(std::move(valueOnly));

        juce::Component window;
        window.setSize(1440, 900);
        AskLineComponent line(session, registry, laf);
        window.addAndMakeVisible(line);
        window.addChildComponent(line.getList());
        line.setBounds(0, 900 - AskLineComponent::preferredHeight(), 1440, AskLineComponent::preferredHeight());
        line.onAsk = [&asked](const juce::String& words) { asked.add(words); };
        line.setAurisState(hereAndReady());

        line.setTextForTest("make the chorus feel bigger");
        const auto* marked = line.getList().getSelectedItem();
        report("a sentence marks Ask Auris",
               line.isListOpen() && marked != nullptr && marked->kind == Kind::ask
                   && marked->label == "Ask Auris: make the chorus feel bigger");
        report("the list opens above the line, inside the window",
               window.getLocalBounds().contains(line.getList().getBounds())
                   && line.getList().getBottom() <= line.getY() + line.getPillBounds().getY());
        line.pressKeyForTest(enter);
        report("Enter sends the words, clears the line and closes the list",
               asked == juce::StringArray("make the chorus feel bigger") && line.getText().isEmpty()
                   && ! line.isListOpen());

        line.setTextForTest("zither");
        marked = line.getList().getSelectedItem();
        const bool commandMarked = marked != nullptr && marked->id == "test.bounce"
                                   && line.getList().filteredItems().front().kind == Kind::ask;
        line.pressKeyForTest(enter);
        report("typing the start of a command's name marks the command, with Ask Auris above it", commandMarked);
        report("Enter then runs the command and asks nobody", bounced == 1 && asked.size() == 1);

        line.setTextForTest("zither");
        line.pressKeyForTest(up);
        line.pressKeyForTest(enter);
        report("one step up asks Auris with the same words", bounced == 1 && asked.size() == 2 && asked[1] == "zither");

        line.setTextForTest("quagga");
        marked = line.getList().getSelectedItem();
        report("a command that cannot run now does not take Enter from Auris",
               marked != nullptr && marked->kind == Kind::ask && line.getList().filteredItems().size() == 2);
        line.pressKeyForTest(juce::KeyPress(juce::KeyPress::downKey));
        line.pressKeyForTest(enter);
        report("choosing it says so and keeps the words",
               line.isListOpen() && line.getText() == "quagga" && line.getList().getStatusText().isNotEmpty());

        line.pressKeyForTest(escape);
        report("Escape clears the line and closes the list", line.getText().isEmpty() && ! line.isListOpen());
        line.pressKeyForTest(up);
        report("Up in the empty line brings the last words back", line.getText() == "quagga");
        line.pressKeyForTest(escape);

        report("Ctrl+Space goes past the text field, so it types no space",
               ! line.pressKeyForTest(juce::KeyPress(juce::KeyPress::spaceKey, juce::ModifierKeys::commandModifier, 0)));

        line.setTextForTest("yodel");
        report("a command that needs a value is not offered", line.getList().filteredItems().size() == 1);
        line.pressKeyForTest(escape);

        // An answer stays until it is read.
        line.getList().understand = [](const juce::String& words) -> std::optional<PlainRequest> {
            PlainRequest answer;
            answer.says = "92 BPM.";
            answer.nothingToDo = true;
            return words == "how fast is it" ? std::optional(answer) : std::nullopt;
        };
        line.setAurisState({});
        line.setTextForTest("how fast is it");
        line.pressKeyForTest(enter);
        const bool answered = line.isListOpen() && line.getText() == "how fast is it";
        line.pressKeyForTest(enter);
        report("a question keeps its answer on Enter, and Enter again puts it away", answered && ! line.isListOpen() && line.getText().isEmpty());
        line.getList().understand = nullptr;
        line.setAurisState(hereAndReady());

        // The empty line shows what can be said.
        const bool nothingToShow = ! line.isListOpen();
        line.getList().examples = [] {
            return std::vector<CommandSearchList::Example> { { "Tempo 92", false }, { "Make me a chill beat", true } };
        };
        line.showExamples();
        const auto rows = line.getList().filteredItems();
        report("the empty line shows examples, and every command below them",
               nothingToShow && line.isListOpen() && rows.size() == 3 && rows[0].label == "Tempo 92" && rows[1].magenta
                   && rows[2].kind == Kind::everything && line.getList().getSelectedItem() == nullptr);
        line.pressKeyForTest(enter);
        report("Enter alone does nothing there", line.isListOpen() && line.getText().isEmpty() && asked.size() == 2);
        line.pressKeyForTest(juce::KeyPress(juce::KeyPress::downKey));
        line.pressKeyForTest(enter);
        report("an example goes into the line, to be changed or sent",
               line.getText() == "Tempo 92" && line.isListOpen() && ! line.getList().isShowingExamples() && asked.size() == 2);
        line.setTextForTest("");
        const bool back = line.getList().isShowingExamples();
        line.pressKeyForTest(up);
        line.pressKeyForTest(enter);
        report("without words they are back, and the last row lists every command",
               back && line.isListOpen() && ! line.getList().isShowingExamples() && line.getList().filteredItems().size() >= 2);
        line.pressKeyForTest(escape);
        line.showExamples();
        line.setTalk(AskLineComponent::Talk::listening);
        report("they make room when the user talks", ! line.isListOpen());
        line.setTalk(AskLineComponent::Talk::ready);
        line.getList().examples = nullptr;

        line.browseCommands();
        report("Find a Command lists everything without a word typed",
               line.isListOpen() && line.getList().filteredItems().size() >= 2
                   && line.getList().filteredItems().front().kind != Kind::ask);
        line.leave();

        // Busy: the words wait instead of getting lost.
        auto working = hereAndReady();
        working.working = true;
        working.workingSeconds = 72.0;
        working.activity = auris_words::activityFor("kantus.live.write");
        line.setAurisState(working);
        report("while Auris works the line says at what and for how long",
               line.getPromptText() == "Auris is asking Magenta for a part  1:12" && line.isStopShown());
        line.setTextForTest("and slower");
        line.pressKeyForTest(enter);
        report("a request typed while Auris works stays in the line",
               asked.size() == 2 && line.getText() == "and slower" && line.isListOpen());
        line.pressKeyForTest(escape);

        auto question = working;
        question.asking = true;
        line.setAurisState(question);
        report("a question from Auris shows Answer instead of Stop",
               line.isAnswerShown() && ! line.isStopShown() && line.getPromptText() == "Auris has a question");

        // Offline: commands only.
        line.setAurisState({});
        line.setTextForTest("zither");
        report("without Auris the list has commands only, and Enter runs them",
               line.getList().filteredItems().front().id == "test.bounce");
        line.pressKeyForTest(enter);
        report("commands work without Auris", bounced == 2);
        report("the empty line says that Auris isn't there",
               line.getPromptText() == "Say it in a few words, such as \"tempo 92\". Auris isn't connected.");
    }

    //==============================================================================
    // Words and settings
    //==============================================================================
    {
        juce::StringArray without;

        for (const auto* op : { "live.write", "live.band", "section.arrange", "chord.set", "midi.addNotes", "tempo.set",
                                "library.search", "audio.analyze", "mixer.setVolume", "plugin.insert", "transport.play",
                                "comment.list", "clip.move", "track.create", "session.overview", "marker.add" })
            if (auris_words::activityFor(op).isEmpty())
                without.add(op);

        report("every kind of step has plain words (" + without.joinIntoString(", ") + ")", without.isEmpty());
        report("a step without words reads as thinking",
               auris_words::activityFor("something.else").isEmpty()
                   && auris_words::progressFor(AurisState()) == "Auris is thinking  0:00");
        report("an answer loses its markdown",
               auris_words::plainText("## Done\n\n\n**Bar 17** opens up in `C`.\n- one\n")
                   == "Done\n\nBar 17 opens up in C.\n" + juce::String::fromUTF8("\xe2\x80\xa2") + " one");

        const auto file = juce::File::getSpecialLocation(juce::File::tempDirectory)
                              .getNonexistentChildFile("KantusAurisSettings", ".xml");
        const bool allowedAtFirst = auris_settings::mayChange(file);
        const bool saved = auris_settings::setMayChange(file, false);
        const bool forbidden = ! auris_settings::mayChange(file);
        auris_settings::setMayChange(file, true);
        report("Auris may change the song until the owner says no, and Kantus remembers it",
               allowedAtFirst && saved && forbidden && auris_settings::mayChange(file));
        file.deleteFile();
    }

    //==============================================================================
    // The main window
    //==============================================================================
    {
        AudioSession testSession(false);
        clearTracks(testSession);
        MainComponent view(testSession);
        view.setHeadlessDialogMode(true);
        view.setSize(1440, 900);
        auto& line = view.getAskLine();
        auto& start = view.getArrangeViewForTest()->getStartScreen();

        report("the line stands at the bottom of the window",
               line.isVisible() && line.getBottom() == 900 && line.getRight() == 1440
                   && line.getHeight() == AskLineComponent::preferredHeight());

        juce::StringArray needValues;
        line.browseCommands();
        for (const auto& item : line.getList().allItems())
            if (item.kind == Kind::command)
                if (const auto* spec = view.getCommandRegistry().find(item.id); spec != nullptr && spec->needsArguments)
                    needValues.add(item.id);
        line.leave();
        report("no command that needs a value is listed (" + needValues.joinIntoString(", ") + ")", needValues.isEmpty());

        {
            const bool before = testSession.isLowLatencyEnabled();
            line.setTextForTest("low latency mode");
            line.pressKeyForTest(juce::KeyPress(juce::KeyPress::returnKey));
            const bool on = testSession.isLowLatencyEnabled() != before
                            && view.getLastNoticeForTest() == juce::String("Low Latency Mode is ") + (before ? "off." : "on.");
            line.setTextForTest("low latency mode");
            line.pressKeyForTest(juce::KeyPress(juce::KeyPress::returnKey));
            report("a setting that shows only as a tick in a menu says what it is now",
                   on && testSession.isLowLatencyEnabled() == before
                       && view.getLastNoticeForTest() == juce::String("Low Latency Mode is ") + (before ? "on." : "off."));
            line.leave();
        }

        report("the song's name and whether it is saved stand in the menu bar",
               view.getSongNameText() == "New song" + juce::String::fromUTF8(" \xc2\xb7 ") + "not saved yet");

        //------------------------------------------------------------------ first screen
        report("an empty song shows five ways to start", start.isVisible());

        {
            auto& edit = testSession.getEdit();
            auto& arrange = *view.getArrangeViewForTest();
            const bool wereVisible = MarkerController::areGlobalTracksVisible(edit);
            MarkerController::setGlobalTracksVisible(edit, true);
            auto* chord = ChordController::addChord(edit, "Am", 0.0, 4.0);
            arrange.refreshFromEdit();
            const auto chords = arrange.getChordLaneBounds();
            report("the chord lane of a song without tracks stays in sight above the first screen",
                   start.isVisible() && ! chords.isEmpty() && ! start.getBounds().intersects(chords));
            if (chord != nullptr)
                ChordController::removeChord(edit, chord->itemID);
            MarkerController::setGlobalTracksVisible(edit, wereVisible);
            arrange.refreshFromEdit();
        }

        for (const auto size : { juce::Point<int>(1024, 680), juce::Point<int>(1440, 900), juce::Point<int>(2048, 1152) }) {
            view.setSize(size.x, size.y);
            bool inside = true;
            bool apart = true;
            juce::Array<juce::Rectangle<int>> taken;

            for (const auto action : kEveryStart) {
                auto& button = start.getButton(action);
                const auto bounds = start.getLocalArea(&button, button.getLocalBounds());
                inside = inside && ! bounds.isEmpty() && start.getLocalBounds().contains(bounds);

                for (const auto& other : taken)
                    apart = apart && ! other.intersects(bounds);

                taken.add(bounds);
            }

            const auto name = juce::String(size.x) + "x" + juce::String(size.y);
            report("the five buttons lie inside the timeline at " + name, inside);
            report("the five buttons do not touch at " + name, apart);
        }

        view.setSize(1440, 900);
        start.setAurisHere(false);
        const bool offlineSaysSo = start.getButton(StartAction::describe).isEnabled()
                                   && start.getWordsFor(StartAction::describe).contains("Auris isn't connected");
        start.setAurisHere(true);
        report("Describe it works without Auris for a few words, and says so while they are away",
               offlineSaysSo && start.getButton(StartAction::describe).isEnabled()
                   && start.getWordsFor(StartAction::describe).startsWith("Say what"));

        start.getButton(StartAction::open).onClick();
        report("Bring something in opens a menu", view.hasDialogRequest("start.openOrImport"));

        start.getButton(StartAction::record).onClick();
        const auto tracks = te::getAudioTracks(testSession.getEdit());
        report("Record first adds one audio track, ready to record",
               tracks.size() == 1 && testSession.getProjectController().isTrackArmed(*tracks.getFirst())
                   && ! ProjectController::isMidiTrack(*tracks.getFirst()));
        report("the first screen leaves with the first track", ! start.isVisible());

        clearTracks(testSession);
        view.getArrangeViewForTest()->refreshFromEdit();
        report("the first screen comes back when the last track goes", start.isVisible());

        //------------------------------------------------------------------ the answer card
        auto& composer = view.getComposerForTest();
        auto& card = view.getAurisCard();
        const auto answer = [&composer](const juce::String& kind, const juce::String& text) {
            composer.setLastPromptForTest("make it slower");
            AgentBridgeEvent running;
            running.kind = "status";
            running.text = "thinking";
            composer.handleBridgeEventForTest(running);
            AgentBridgeEvent event;
            event.kind = kind;
            event.text = text;
            composer.handleBridgeEventForTest(event);
        };

        answer("chat", "**Done.** The song runs at `92` BPM.");
        report("the answer appears on a card above the line",
               card.isVisible() && card.getAnswer().question == "make it slower"
                   && card.getAnswer().reply == "Done. The song runs at 92 BPM." && ! card.getAnswer().failed
                   && card.getBottom() <= line.getY() && view.getLocalBounds().contains(card.getBounds()));

        juce::String lengthy;
        for (int i = 0; i < 200; ++i)
            lengthy << "This line of the answer is number " << i << ".\n";
        answer("chat", lengthy);
        report("a long answer stays inside the window",
               card.getY() > 0 && view.getLocalBounds().contains(card.getBounds()));

        answer("error", "Auris did not answer in time.");
        report("a failed request says so on the card", card.isVisible() && card.getAnswer().failed);
        card.dismiss();

        AgentBridgeEvent note;
        note.kind = "chat";
        note.text = "Something Auris said unasked.";
        note.isProactive = true;
        composer.handleBridgeEventForTest(note);
        report("words nobody asked for open no card", ! card.isVisible());

        view.getCommandRegistry().invoke("kantus.view.composer");
        answer("chat", "Done again.");
        report("no card while the conversation is open", ! card.isVisible());
    }

    return failures;
}

} // namespace kantus::tests
