#include "tests/AurisWorkSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/AurisRequests.h"
#include "engine/ProjectController.h"
#include "engine/SongChanges.h"
#include "engine/UndoScope.h"
#include "engine/WavFiles.h"
#include "ui/AurisCard.h"
#include "ui/AurisWork.h"
#include "ui/CommandRegistry.h"
#include "ui/ComposerComponent.h"
#include "ui/HearBeforeVeil.h"
#include "ui/MainComponent.h"
#include "ui/UndoHistoryWindow.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <tracktion_engine/tracktion_engine.h>

namespace te = tracktion;

namespace kantus::tests {

namespace {

using Action = AurisCard::Action;

struct ScratchDir {
    ScratchDir() : dir(juce::File::createTempFile("auriswork")) { dir.createDirectory(); }
    ~ScratchDir() { dir.deleteRecursively(); }
    juce::File dir;
};

bool writeTone(const juce::File& file)
{
    std::unique_ptr<juce::OutputStream> stream(file.createOutputStream());

    if (stream == nullptr)
        return false;

    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor(stream, juce::AudioFormatWriterOptions()
                                                  .withSampleRate(48000.0)
                                                  .withNumChannels(1)
                                                  .withBitsPerSample(16));
    juce::AudioBuffer<float> buffer(1, 96000);

    for (int i = 0; i < buffer.getNumSamples(); ++i)
        buffer.setSample(0, i, 0.1f * std::sin(static_cast<float>(i) * 0.03f));

    return writer != nullptr && writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
}

/** The rows of the card as one line each: "Bars 1 to 4 / New notes on Keys / Notes". */
juce::StringArray rowsOf(const AurisCard& card)
{
    juce::StringArray lines;

    for (const auto& row : card.getAnswer().rows)
        lines.add(row.place + " / " + row.text + " / " + row.tag);

    return lines;
}

} // namespace

int runAurisWorkSelfTests(AudioSession& session, const std::function<void(const juce::String&, bool)>& check)
{
    juce::ignoreUnused(session);
    int failures = 0;
    const auto report = [&](const juce::String& name, bool ok) {
        check("auris work: " + name, ok);

        if (! ok)
            ++failures;
    };
    const auto reportRows = [&](const juce::String& name, const AurisCard& card, const juce::StringArray& expected) {
        const auto rows = rowsOf(card);
        report(name + (rows == expected ? juce::String() : " [got: " + rows.joinIntoString(" | ") + "]"), rows == expected);
    };

    //------------------------------------------------------------------ titles
    report("a request is named in one short line",
           undo::makeRequestTitle("  make it\nslower ") == "Auris: make it slower"
               && undo::makeRequestTitle({}) == "Auris: changes"
               && undo::makeRequestTitle(juce::String::repeatedString("longer words ", 20)).length() < 60
               && ! undo::isRequestTitle("Add Track"));

    ScratchDir scratch;
    AudioSession testSession(false);
    auto& edit = testSession.getEdit();
    auto& controller = testSession.getProjectController();

    for (auto* track : te::getAudioTracks(edit))
        edit.deleteTrack(track);

    auto* keys = controller.addMidiTrack("Keys");
    auto* voice = controller.addAudioTrack("Voice");
    const auto tone = scratch.dir.getChildFile("Lead.wav");
    const bool ready = keys != nullptr && voice != nullptr && writeTone(tone);
    report("the song for these checks is ready", ready);

    if (! ready)
        return failures;

    undo::beginTransaction(edit, "Record");
    voice->insertWaveClip("Lead", tone, { { te::TimePosition(), te::TimePosition::fromSeconds(2.0) }, {} }, false);
    undo::clearHistory(edit);

    const auto keysId = keys->itemID.toString();
    const auto voiceId = voice->itemID.toString();

    MainComponent view(testSession);
    view.setHeadlessDialogMode(true);
    view.setSize(1440, 900);
    auto& work = view.getAurisWork();
    auto& card = view.getAurisCard();
    auto& arrange = *view.getArrangeViewForTest();
    auto& registry = view.getCommandRegistry();
    auto& undoManager = edit.getUndoManager();
    auto& requests = testSession.getAurisRequests();

    const auto run = [&](const juce::String& op, const juce::String& args) {
        return work.run(op, juce::JSON::parse(args));
    };
    const auto statusOf = [](const juce::var& reply) { return reply.getProperty("status", {}).toString(); };
    const auto newClip = [&](const juce::String& name, int beat) {
        run("clip.createMidi", "{\"trackId\":\"" + keysId + "\",\"name\":\"" + name + "\",\"startBeat\":" + juce::String(beat)
                                   + ",\"lengthBeats\":16}");
        juce::String id;

        for (auto* clip : keys->getClips())
            if (clip != nullptr && clip->getName() == name)
                id = clip->itemID.toString();

        return id;
    };
    const auto addNote = [&](const juce::String& clipId, int pitch) {
        return run("midi.addNotes", "{\"clipId\":\"" + clipId + "\",\"notes\":[{\"pitch\":" + juce::String(pitch)
                                        + ",\"startBeat\":0,\"lengthBeats\":1,\"velocity\":90}]}");
    };
    const auto volumeOf = [&] { return voice->getVolumePlugin() != nullptr ? voice->getVolumePlugin()->getVolumeDb() : 0.0f; };
    const auto numNotes = [&](const juce::String& clipId) {
        auto* clip = dynamic_cast<te::MidiClip*>(te::findClipForID(edit, te::EditItemID::fromString(clipId)));
        return clip != nullptr ? clip->getSequence().getNumNotes() : -1;
    };

    //------------------------------------------------------------------ one request, one Undo
    work.requestSent("make a verse");
    const auto verse = newClip("Verse", 0);
    addNote(verse, 60);
    addNote(verse, 64);
    run("mixer.set", "{\"trackId\":\"" + voiceId + "\",\"volumeDb\":-6}");
    report("the card waits until Auris is done", ! card.isVisible());
    work.answered("make a verse", "There is a verse now.", false);

    report("every step of the request has its name", undo::stepsInOneUndo(undoManager) >= 4);
    report("the card says how much changed",
           card.isVisible() && card.getAnswer().question == "make a verse"
               && card.getAnswer().headline == "Done. Two things changed."
               && card.getAnswer().reply == "There is a verse now.");
    reportRows("the card lists the changes in plain words", card,
               { "Bars 1 to 4 / New notes on Keys / Notes", "Whole track / Voice 6 dB down / Mix" });
    report("the card offers Undo both, and Ctrl+Z does the same",
           card.getButton(Action::undo).isVisible() && card.getAnswer().undoLabel == "Undo both"
               && card.getAnswer().undoKeyWorks && card.getButton(Action::soundsGood).isVisible()
               && card.getButton(Action::hearBefore).isVisible());
    report("the new region is marked New, and only that one",
           arrange.getAurisMarks().size() == 1 && arrange.getAurisMarks().count(verse) == 1
               && arrange.getAurisMarks().at(verse) == RegionMark::isNew);

    registry.invoke("kantus.edit.undo");
    report("one Undo takes the whole request back",
           numNotes(verse) == -1 && std::abs(volumeOf()) < 0.1f && ! undoManager.canUndo());
    report("the card says so and offers the way back",
           card.isVisible() && card.getAnswer().headline == "Taken back." && card.getButton(Action::bringBack).isVisible()
               && ! card.getButton(Action::undo).isVisible() && arrange.getAurisMarks().empty());

    card.getButton(Action::bringBack).onClick();
    report("Bring it back returns all of it",
           numNotes(verse) == 2 && std::abs(volumeOf() + 6.0f) < 0.1f && ! undoManager.canRedo()
               && card.getAnswer().kind == AurisCard::Kind::done && arrange.getAurisMarks().size() == 1);

    registry.invoke("kantus.edit.undo");
    registry.invoke("kantus.edit.redo");
    report("one Redo brings the whole request back as well", numNotes(verse) == 2 && ! undoManager.canRedo());

    //------------------------------------------------------------------ the owner's own changes in between
    controller.renameTrack(*voice, "Lead Voice");
    work.tick();
    report("Ctrl+Z takes back the owner's change first, and the card says what its button does",
           card.getAnswer().note.contains("the change you made after it") && ! card.getAnswer().undoKeyWorks);
    registry.invoke("kantus.edit.undo");
    report("the owner's change goes alone", voice->getName() == "Voice" && numNotes(verse) == 2);
    controller.renameTrack(*voice, "Lead Voice");
    card.getButton(Action::undo).onClick();
    report("the card's Undo goes back to before the request", voice->getName() == "Voice" && numNotes(verse) == -1);
    card.getButton(Action::bringBack).onClick();
    report("and Bring it back returns the owner's change too",
           voice->getName() == "Lead Voice" && numNotes(verse) == 2);
    registry.invoke("kantus.edit.undo");

    card.getButton(Action::soundsGood).onClick();
    report("Sounds good clears the card and the marks", ! card.isVisible() && arrange.getAurisMarks().empty());
    registry.invoke("kantus.edit.undo");
    report("Undo still works after it", numNotes(verse) == -1);
    registry.invoke("kantus.edit.redo");

    //------------------------------------------------------------------ the next request
    work.requestSent("brighter");
    addNote(verse, 72);
    run("mixer.set", "{\"trackId\":\"" + voiceId + "\",\"volumeDb\":-3}");
    run("mixer.set", "{\"trackId\":\"" + voiceId + "\",\"volumeDb\":-6}");
    work.answered("brighter", "Brighter now.", false);
    reportRows("what a request changes and puts back is not listed", card,
               { "Bars 1 to 4 / Changed notes on Keys / Notes" });
    report("a region that was there is marked Changed",
           arrange.getAurisMarks().size() == 1 && arrange.getAurisMarks().at(verse) == RegionMark::changed);
    report("a single change says Undo", card.getAnswer().undoLabel == "Undo"
                                            && card.getAnswer().headline == "Done. One thing changed.");

    //------------------------------------------------------------------ what comes after the answer
    addNote(verse, 74);
    work.tick();
    report("a change right after the answer still belongs to it",
           card.getAnswer().question == "brighter" && undo::stepsInOneUndo(undoManager) >= 2);

    const int brighter = work.getShownRequest();
    work.requestSent("something else");
    work.answered("something else", "Nothing to do.", false);
    {
        const AurisRequests::Step late(requests, brighter);
        undo::beginTransaction(edit, "Write Part");
        controller.renameTrack(*keys, "Piano");
    }
    report("a part that lands late carries the name of its own request",
           undoManager.getUndoDescription() == "Auris: brighter");
    registry.invoke("kantus.edit.undo");
    registry.invoke("kantus.edit.undo");
    report("the next change of the owner's gets its own step",
           [&] {
               controller.renameTrack(*keys, "Rhodes");
               const bool own = ! undo::isRequestTitle(undoManager.getUndoDescription());
               registry.invoke("kantus.edit.undo");
               return own && keys->getName() != "Rhodes";
           }());

    //------------------------------------------------------------------ hear it before
    work.accept();
    undo::clearHistory(edit);
    const auto bridge = newClip("Bridge", 32);
    work.tick();
    report("changes nobody asked for here get a card without a question",
           card.isVisible() && card.getAnswer().question.isEmpty() && card.getAnswer().headline == "One thing changed.");

    juce::Component* veil = nullptr;
    for (auto* child : view.getChildren())
        if (dynamic_cast<HearBeforeVeil*>(child) != nullptr)
            veil = child;

    card.getButton(Action::hearBefore).onClick();
    report("Hear it before plays the song without the change, behind a veil",
           work.isHearingBefore() && numNotes(bridge) == -1 && veil != nullptr && veil->isVisible()
               && veil->getBounds() == view.getLocalBounds() && ! card.isVisible());
    static_cast<HearBeforeVeil*>(veil)->onLeave();
    report("a click brings the change back, with its card and marks",
           ! work.isHearingBefore() && numNotes(bridge) == 0 && ! veil->isVisible() && card.isVisible()
               && arrange.getAurisMarks().count(bridge) == 1);

    work.hearBefore();
    controller.renameTrack(*keys, "Clavinet");
    report("a change that lands meanwhile lands on the new version",
           ! work.isHearingBefore() && numNotes(bridge) == 0 && keys->getName() == "Clavinet");
    work.tick();
    registry.invoke("kantus.edit.undo");

    work.hearBefore();
    undo::aboutToChange();
    report("a knob on a keyboard brings the change back before it turns", ! work.isHearingBefore() && numNotes(bridge) == 0);
    work.tick();

    work.hearBefore();
    addNote(bridge, 50);
    report("Auris's next step waits for the change to come back too", ! work.isHearingBefore() && numNotes(bridge) == 1);

    work.tick();
    work.hearBefore();
    registry.invoke("kantus.edit.undo");
    report("Undo while listening takes the request back",
           ! work.isHearingBefore() && numNotes(bridge) == -1 && undoManager.canRedo());
    registry.invoke("kantus.edit.redo");
    testSession.stop();

    //------------------------------------------------------------------ deleting a recording asks
    const auto lead = voice->getClips().getFirst()->itemID.toString();
    const auto leadIsThere = [&] { return te::findClipForID(edit, te::EditItemID::fromString(lead)) != nullptr; };
    work.requestSent("clean up");
    const auto waiting = run("clip.delete", "{\"clipId\":\"" + lead + "\"}");
    const auto notRecorded = run("clip.delete", "{\"clipId\":\"" + bridge + "\"}");
    report("deleting a recording waits for a yes, deleting notes does not",
           statusOf(waiting) == "needs_confirmation" && leadIsThere() && statusOf(notRecorded).startsWith("applied")
               && numNotes(bridge) == -1);
    report("the card asks, and names the recording",
           card.isVisible() && card.getAnswer().kind == AurisCard::Kind::question
               && card.getAnswer().headline == "Auris wants to delete a recording."
               && card.getAnswer().note.contains("Lead on Voice") && card.getButton(Action::keepThem).isVisible()
               && card.getButton(Action::deleteThem).isVisible()
               && card.getButton(Action::deleteThem).getButtonText() == "Delete it");
    card.getButton(Action::keepThem).onClick();
    report("No keeps it, and Auris hears about it",
           leadIsThere() && work.takeNotes().joinIntoString(" ").contains("kept"));

    run("track.delete", "{\"trackId\":\"" + voiceId + "\"}");
    report("deleting a track with a recording on it asks as well",
           leadIsThere() && card.getAnswer().kind == AurisCard::Kind::question);
    card.getButton(Action::deleteThem).onClick();
    work.answered("clean up", "All tidy.", false);
    report("Yes deletes it as part of the request",
           ! leadIsThere() && work.takeNotes().joinIntoString(" ").contains("agreed")
               && rowsOf(card).joinIntoString("|").contains("Deleted the track Voice"));
    registry.invoke("kantus.edit.undo");
    report("and one Undo brings everything back", leadIsThere() && numNotes(bridge) == 1);

    //------------------------------------------------------------------ the song's own changes
    work.requestSent("lay it out");
    run("tempo.set", "{\"bpm\":96,\"index\":0}");
    run("chord.add", "{\"name\":\"Am\",\"bar\":1}");
    run("track.create", "{\"name\":\"Strings\",\"kind\":\"midi\"}");
    work.answered("lay it out", {}, false);
    {
        const auto rows = rowsOf(card).joinIntoString("|");
        report("a new track, the tempo and the chords are told as well [" + rows + "]",
               rows.contains("New track: Strings / Track") && rows.contains(" to 96 / Song")
                   && rows.contains("New chords / Song"));
    }

    //------------------------------------------------------------------ the card in the window
    for (const auto size : { juce::Point<int>(1024, 680), juce::Point<int>(1440, 900) }) {
        view.setSize(size.x, size.y);
        bool inside = view.getLocalBounds().contains(card.getBounds());
        juce::Array<juce::Rectangle<int>> taken;

        for (const auto action : { Action::soundsGood, Action::undo, Action::hearBefore, Action::conversation }) {
            const auto& button = card.getButton(action);
            inside = inside && button.isVisible() && card.getLocalBounds().contains(button.getBounds());

            for (const auto& other : taken)
                inside = inside && ! other.intersects(button.getBounds());

            taken.add(button.getBounds());
        }

        report("the card and its buttons fit at " + juce::String(size.x), inside);
    }

    registry.invoke("kantus.view.composer");
    work.tick();
    report("with the conversation open the card shows the changes, not the words",
           card.isVisible() && card.getAnswer().reply.isEmpty() && ! card.getButton(Action::conversation).isVisible());
    registry.invoke("kantus.view.composer");
    work.accept();

    //------------------------------------------------------------------ the selection goes along
    {
        auto& composer = view.getComposerForTest();
        view.selectTrackForTest(0);
        const auto context = composer.onCollectContext().joinIntoString("|");
        report("the selected track and the playhead go along with a request",
               context.contains("Selected track: ") && context.contains(keysId) && context.contains("Playhead: bar "));
    }

    //------------------------------------------------------------------ Undo History
    {
        undo::clearHistory(edit);
        controller.renameTrack(*keys, "First");
        controller.renameTrack(*keys, "Second");
        work.requestSent("third and fourth");
        run("track.rename", "{\"trackId\":\"" + keysId + "\",\"name\":\"Third\"}");
        run("track.rename", "{\"trackId\":\"" + keysId + "\",\"name\":\"Fourth\"}");
        work.answered("third and fourth", "Done.", false);
        controller.renameTrack(*keys, "Fifth");

        NormaLookAndFeel laf;
        UndoHistoryWindow history(edit, laf);
        report("Undo History lists the oldest change first and a request as one row",
               history.getRowCount() == 5 && history.getCurrentRow() == 4
                   && history.getRowText(3).contains("Auris: third and fourth"));
        history.jumpToIndex(1);
        const bool first = keys->getName() == "First" && history.getCurrentRow() == 1 && history.getRowCount() == 5;
        history.jumpToIndex(3);
        const bool fourth = keys->getName() == "Fourth" && history.getCurrentRow() == 3;
        history.jumpToIndex(0);
        const bool before = keys->getName() != "First" && ! undoManager.canUndo();
        history.jumpToIndex(4);
        report("a click goes to the state after that row's change",
               first && fourth && before && keys->getName() == "Fifth");
    }

    //------------------------------------------------------------------ a big song
    {
        undo::clearHistory(edit);

        for (int t = 0; t < 12; ++t) {
            auto* track = controller.addMidiTrack("Big " + juce::String(t));

            for (int c = 0; track != nullptr && c < 8; ++c) {
                const auto range = te::TimeRange(te::TimePosition::fromSeconds(c * 8.0), te::TimeDuration::fromSeconds(8.0));

                if (auto clip = track->insertMIDIClip("Part " + juce::String(c), range, nullptr))
                    for (int n = 0; n < 200; ++n)
                        clip->getSequence().addNote(40 + n % 40, te::BeatPosition::fromBeats(n * 0.08),
                                                    te::BeatDuration::fromBeats(0.07), 90, 0, nullptr);
            }
        }

        const double start = juce::Time::getMillisecondCounterHiRes();

        for (int i = 0; i < 5; ++i)
            SongPicture::take(edit, controller);

        const double each = (juce::Time::getMillisecondCounterHiRes() - start) / 5.0;
        report("a look at a song with 19,200 notes takes " + juce::String(each, 1) + " ms, under 100", each < 100.0);
    }

    return failures;
}

} // namespace kantus::tests
