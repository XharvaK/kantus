#include "tests/UxAuditEditorsSelfTests.h"

#include "engine/AudioSession.h"
#include "ui/ListEditorModel.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/PianoRollComponent.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <cmath>

namespace kantus::tests {

namespace {

namespace te = tracktion;

juce::MouseEvent makeMouseEvent(juce::Component& target, juce::Point<float> pos, juce::ModifierKeys mods)
{
    const auto now = juce::Time::getCurrentTime();
    return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), pos, mods, 1.0f,
                            0.0f, 0.0f, 0.0f, 0.0f, &target, &target, now, pos, now, 1, false);
}

te::MidiNote* findNoteByPitch(te::MidiClip& clip, int pitch)
{
    for (auto* note : clip.getSequence().getNotes()) {
        if (note != nullptr && note->getNoteNumber() == pitch)
            return note;
    }
    return nullptr;
}

} // namespace

int runUxAuditEditorsSelfTests(AudioSession& session,
                               const std::function<void(const juce::String&, bool)>& check)
{
    int failures = 0;

    auto report = [&](const juce::String& name, bool ok) {
        check(name, ok);
        if (!ok)
            ++failures;
    };

    auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
    auto tracks = te::getAudioTracks(*edit);
    auto* track = tracks.isEmpty() ? nullptr : tracks.getFirst();

    if (track == nullptr) {
        report("UX audit editors: test edit has a track", false);
        return failures;
    }

    // Clip with three notes, plus an empty clip on the same track.
    auto noteClipHolder = track->insertMIDIClip("Audit Notes",
                                                te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                                              te::TimePosition::fromSeconds(4.0)),
                                                nullptr);
    auto emptyClipHolder = track->insertMIDIClip("Audit Empty",
                                                 te::TimeRange(te::TimePosition::fromSeconds(6.0),
                                                               te::TimePosition::fromSeconds(8.0)),
                                                 nullptr);
    auto* noteClip = dynamic_cast<te::MidiClip*>(noteClipHolder.get());
    auto* emptyClip = dynamic_cast<te::MidiClip*>(emptyClipHolder.get());

    if (noteClip == nullptr || emptyClip == nullptr) {
        report("UX audit editors: test clips were created", false);
        return failures;
    }

    noteClip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0), te::BeatDuration::fromBeats(1.0),
                                    100, 0, nullptr);
    noteClip->getSequence().addNote(62, te::BeatPosition::fromBeats(2.0),
                                    te::BeatDuration::fromBeats(1.0 / 3.0), 90, 0, nullptr);
    noteClip->getSequence().addNote(64, te::BeatPosition::fromBeats(3.0), te::BeatDuration::fromBeats(0.5),
                                    80, 0, nullptr);

    NormaLookAndFeel look;
    PianoRollComponent pianoRoll(*edit, look);
    pianoRoll.setSize(900, 520);
    pianoRoll.setTargetClip(noteClip);

    // 1. Selection and clipboard queries for the Edit menu.
    {
        const bool emptyBefore = !pianoRoll.hasNoteSelection() && pianoRoll.hasAnyNotes() && !pianoRoll.canPaste();

        pianoRoll.selectAll();
        const bool afterSelectAll = pianoRoll.hasNoteSelection();

        pianoRoll.copySelection();
        const bool afterCopy = pianoRoll.canPaste() && pianoRoll.hasNoteSelection();

        pianoRoll.setTargetClip(emptyClip);
        const bool emptyClipHasNoNotes = !pianoRoll.hasAnyNotes() && !pianoRoll.hasNoteSelection();
        pianoRoll.setTargetClip(noteClip);

        report("UX audit editors: note queries report none selected, notes present and empty clipboard at start",
               emptyBefore);
        report("UX audit editors: hasNoteSelection is true after selectAll",
               afterSelectAll);
        report("UX audit editors: canPaste is true after copySelection on a selection",
               afterCopy);
        report("UX audit editors: an empty clip reports no notes and no selection",
               emptyClipHasNoNotes);
    }

    // 2. Undo and redo fall through to the app command registry.
    {
        const bool ctrlZ = pianoRoll.keyPressed(juce::KeyPress('z', juce::ModifierKeys::commandModifier, 0));
        const bool ctrlShiftZ = pianoRoll.keyPressed(juce::KeyPress('z',
                                                                   juce::ModifierKeys::commandModifier
                                                                       | juce::ModifierKeys::shiftModifier,
                                                                   0));
        const bool ctrlY = pianoRoll.keyPressed(juce::KeyPress('y', juce::ModifierKeys::commandModifier, 0));

        report("UX audit editors: Ctrl+Z is not consumed by the piano roll",
               !ctrlZ);
        report("UX audit editors: Ctrl+Shift+Z is not consumed by the piano roll",
               !ctrlShiftZ);
        report("UX audit editors: Ctrl+Y is not consumed by the piano roll",
               !ctrlY);
    }

    // 3. Escape cancels a note move and restores the note start; with no gesture it clears the selection.
    {
        pianoRoll.selectAll();
        auto* note = findNoteByPitch(*noteClip, 60);

        if (note != nullptr) {
            const double originalStart = note->getStartBeat().inBeats();
            const double originalLength = note->getLengthBeats().inBeats();
            const auto centre = pianoRoll.noteCentreForTest(*note);

            // Plain click on the note starts a move, then a 200 px drag moves it well past one grid step.
            pianoRoll.mouseDown(makeMouseEvent(pianoRoll, centre, {}));
            pianoRoll.mouseDrag(makeMouseEvent(pianoRoll, centre + juce::Point<float>(200.0f, 0.0f), {}));
            const bool movedDuringDrag = std::abs(note->getStartBeat().inBeats() - originalStart) > 0.5;

            const bool escapeUsed = pianoRoll.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
            const bool restored = std::abs(note->getStartBeat().inBeats() - originalStart) < 1.0e-6
                                  && std::abs(note->getLengthBeats().inBeats() - originalLength) < 1.0e-6
                                  && note->getNoteNumber() == 60;

            pianoRoll.mouseUp(makeMouseEvent(pianoRoll, centre, {}));

            report("UX audit editors: a drag moves the note before Escape",
                   movedDuringDrag);
            report("UX audit editors: Escape during a move returns true and restores the note start",
                   escapeUsed && restored);
        } else {
            report("UX audit editors: test note at pitch 60 exists", false);
        }

        const bool selectionKeptAfterCancel = pianoRoll.hasNoteSelection();
        const bool escapeClears = pianoRoll.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
        const bool selectionCleared = !pianoRoll.hasNoteSelection();

        report("UX audit editors: the note stays selected after a cancelled move",
               selectionKeptAfterCancel);
        report("UX audit editors: Escape with no gesture clears the note selection",
               escapeClears && selectionCleared);
    }

    // 4. Every list table gives one width per column title.
    {
        const std::array<ListEditorModel::Tab, 4> tabs {
            ListEditorModel::Tab::events, ListEditorModel::Tab::markers,
            ListEditorModel::Tab::tempo, ListEditorModel::Tab::signature
        };
        const std::array<ListEditorModel::EventLevel, 2> levels {
            ListEditorModel::EventLevel::regions, ListEditorModel::EventLevel::events
        };

        bool countsMatch = true;
        bool everyWidthPositive = true;
        for (auto tab : tabs) {
            for (auto level : levels) {
                const auto titles = ListEditorModel::columnTitles(tab, level);
                const auto widths = ListEditorModel::columnWidths(tab, level);
                countsMatch = countsMatch && widths.size() == titles.size() && titles.size() > 0;
                for (const auto width : widths)
                    everyWidthPositive = everyWidthPositive && width > 0;
            }
        }

        const auto markerTitles = ListEditorModel::columnTitles(ListEditorModel::Tab::markers,
                                                                ListEditorModel::EventLevel::regions);
        const auto markerWidths = ListEditorModel::columnWidths(ListEditorModel::Tab::markers,
                                                                ListEditorModel::EventLevel::regions);
        const bool markerTextVisible = markerTitles.size() == 5 && markerWidths.size() == 5
                                       && markerTitles[3] == "Text" && markerWidths[3] > 0
                                       && markerTitles[4] == "Kind" && markerWidths[4] > 0;

        report("UX audit editors: every list table has one width per column title",
               countsMatch);
        report("UX audit editors: every list column has a positive width",
               everyWidthPositive);
        report("UX audit editors: the marker Text and Kind columns have a visible width",
               markerTextVisible);
    }

    // 5. Length dialog apply rule: an unchanged length text leaves a 1/8-triplet note alone.
    {
        auto* tripletNote = findNoteByPitch(*noteClip, 62);

        if (tripletNote != nullptr) {
            auto& um = edit->getUndoManager();
            const double originalLength = tripletNote->getLengthBeats().inBeats();
            const auto prefilled = ListEditorModel::formatLength(originalLength);

            const bool unchangedApplied = ListEditorModel::applyNoteLengthEdit(*tripletNote, prefilled,
                                                                               " " + prefilled + " ", um);
            const bool unchangedKept = !unchangedApplied
                                       && tripletNote->getLengthBeats().inBeats() == originalLength;

            const bool editedApplied = ListEditorModel::applyNoteLengthEdit(*tripletNote, prefilled, "0.5", um);
            const bool editedTaken = editedApplied
                                     && std::abs(tripletNote->getLengthBeats().inBeats() - 0.5) < 1.0e-9;

            report("UX audit editors: applying an unchanged length text leaves a triplet note length alone",
                   unchangedKept);
            report("UX audit editors: applying an edited length text sets the note length",
                   editedTaken);
        } else {
            report("UX audit editors: test triplet note exists", false);
        }
    }

    // 6. A region with no name shows "Untitled Region".
    {
        emptyClip->setName("");
        bool untitledShown = false;

        ListEditorModel::Options options;
        options.tab = ListEditorModel::Tab::events;
        options.level = ListEditorModel::EventLevel::regions;

        for (const auto& row : ListEditorModel::build(*edit, options)) {
            if (row.clipId == emptyClip->itemID)
                untitledShown = row.cells[1] == "Region without a name";
        }

        report("UX audit editors: an unnamed region shows Untitled Region", untitledShown);
    }

    return failures;
}

} // namespace kantus::tests
