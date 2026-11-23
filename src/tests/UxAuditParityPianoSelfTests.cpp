#include "tests/UxAuditParityPianoSelfTests.h"

#include "engine/AudioSession.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/TextFit.h"
#include "ui/views/PianoRollComponent.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>
#include <memory>

namespace kantus::tests {

namespace {

namespace te = tracktion;

juce::MouseEvent makeMouseEvent(juce::Component& target, juce::Point<float> pos, juce::ModifierKeys mods,
                                int numberOfClicks = 1)
{
    const auto now = juce::Time::getCurrentTime();
    return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), pos, mods, 1.0f,
                            0.0f, 0.0f, 0.0f, 0.0f, &target, &target, now, pos, now, numberOfClicks, false);
}

int undoSteps(te::Edit& edit)
{
    auto& undoManager = edit.getUndoManager();
    undoManager.dispatchPendingMessages();
    return undoManager.getUndoDescriptions().size();
}

juce::TextButton* findTextButton(juce::Component& root, const juce::String& text)
{
    for (auto* child : root.getChildren()) {
        if (auto* button = dynamic_cast<juce::TextButton*>(child)) {
            if (button->getButtonText() == text)
                return button;
        }

        if (auto* nested = findTextButton(*child, text))
            return nested;
    }

    return nullptr;
}

juce::Slider* findSliderWithTooltip(juce::Component& root, const juce::String& prefix)
{
    for (auto* child : root.getChildren()) {
        if (auto* slider = dynamic_cast<juce::Slider*>(child)) {
            if (slider->getTooltip().startsWith(prefix))
                return slider;
        }

        if (auto* nested = findSliderWithTooltip(*child, prefix))
            return nested;
    }

    return nullptr;
}

// A track with one MIDI clip holding three notes, and a piano roll showing it.
// Member order keeps the clip and the look alive until the piano roll is destroyed.
class PianoFixture {
public:
    explicit PianoFixture(AudioSession& session)
        : edit(te::Edit::createSingleTrackEdit(session.getEngine()))
    {
        auto tracks = te::getAudioTracks(*edit);
        auto* track = tracks.isEmpty() ? nullptr : tracks.getFirst();
        if (track == nullptr)
            return;

        clipHolder = track->insertMIDIClip("Audit Piano",
                                           te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                                         te::TimePosition::fromSeconds(4.0)),
                                           nullptr);
        clip = clipHolder.get();
        if (clip == nullptr)
            return;

        clip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0), te::BeatDuration::fromBeats(1.0),
                                    100, 0, nullptr);
        clip->getSequence().addNote(64, te::BeatPosition::fromBeats(2.0), te::BeatDuration::fromBeats(1.0),
                                    100, 0, nullptr);
        clip->getSequence().addNote(67, te::BeatPosition::fromBeats(4.0), te::BeatDuration::fromBeats(1.0),
                                    100, 0, nullptr);

        pianoRoll = std::make_unique<PianoRollComponent>(*edit, look);
        pianoRoll->setSize(900, 520);
        pianoRoll->setTargetClip(clip);
        pianoRoll->setContextMenuSuppressedForTest(true);
        edit->getUndoManager().clearUndoHistory();

        low = findNote(60);
        mid = findNote(64);
        high = findNote(67);
    }

    bool isReady() const noexcept
    {
        return pianoRoll != nullptr && low != nullptr && mid != nullptr && high != nullptr;
    }

    te::MidiNote* findNote(int pitch) const
    {
        if (clip == nullptr)
            return nullptr;
        for (auto* note : clip->getSequence().getNotes()) {
            if (note != nullptr && note->getNoteNumber() == pitch)
                return note;
        }
        return nullptr;
    }

    juce::Point<float> centre(const te::MidiNote& note) const
    {
        return pianoRoll->noteCentreForTest(note);
    }

    std::unique_ptr<te::Edit> edit;
    juce::ReferenceCountedObjectPtr<te::MidiClip> clipHolder;
    te::MidiClip* clip = nullptr;
    NormaLookAndFeel look;
    std::unique_ptr<PianoRollComponent> pianoRoll;
    te::MidiNote* low = nullptr;
    te::MidiNote* mid = nullptr;
    te::MidiNote* high = nullptr;
};

} // namespace

int runUxAuditParityPianoSelfTests(AudioSession& session,
                                   const std::function<void(const juce::String&, bool)>& report)
{
    int failures = 0;

    auto check = [&](const juce::String& name, bool ok) {
        report(name, ok);
        if (!ok)
            ++failures;
    };

    constexpr double kBeatEpsilon = 1.0e-6;
    const juce::ModifierKeys rightButton(juce::ModifierKeys::rightButtonModifier);
    const juce::ModifierKeys shift(juce::ModifierKeys::shiftModifier);
    const juce::ModifierKeys ctrl(juce::ModifierKeys::commandModifier);
    const juce::Point<float> dragRight(200.0f, 0.0f);

    // 1. Right-click on a note: no move, one menu request, the note is selected, and no undo step.
    {
        PianoFixture fx(session);
        if (!fx.isReady()) {
            check("UX audit parity piano: fixture builds a piano roll with three notes", false);
        } else {
            auto& roll = *fx.pianoRoll;
            const double startBefore = fx.low->getStartBeat().inBeats();
            const int stepsBefore = undoSteps(*fx.edit);
            const auto centre = fx.centre(*fx.low);

            roll.mouseDown(makeMouseEvent(roll, centre, rightButton));
            roll.mouseDrag(makeMouseEvent(roll, centre + dragRight, rightButton));
            roll.mouseUp(makeMouseEvent(roll, centre + dragRight, rightButton));

            const bool unmoved = std::abs(fx.low->getStartBeat().inBeats() - startBefore) < kBeatEpsilon
                                 && fx.low->getNoteNumber() == 60;
            check("UX audit parity piano: right-click on a note does not move it", unmoved);
            check("UX audit parity piano: right-click on a note adds no undo step",
                  undoSteps(*fx.edit) == stepsBefore);
            check("UX audit parity piano: right-click on a note selects it and requests the note menu",
                  fx.pianoRoll->isNoteSelectedForTest(*fx.low)
                      && fx.pianoRoll->getContextMenuRequestCountForTest() == 1);
        }
    }

    // 2. The empty-space menu disables the note items and keeps Select All.
    {
        PianoFixture fx(session);
        if (!fx.isReady()) {
            check("UX audit parity piano: fixture builds for the menu check", false);
        } else {
            const auto menu = fx.pianoRoll->buildContextMenuForTest(false);
            bool cutEnabled = true;
            bool deleteEnabled = true;
            bool selectAllEnabled = false;
            bool sawCut = false;
            bool sawDelete = false;
            bool sawSelectAll = false;

            juce::PopupMenu::MenuItemIterator iterator(menu);
            while (iterator.next()) {
                const auto& item = iterator.getItem();
                if (item.text == "Cut") {
                    cutEnabled = item.isEnabled;
                    sawCut = true;
                } else if (item.text == "Delete") {
                    deleteEnabled = item.isEnabled;
                    sawDelete = true;
                } else if (item.text == "Select All") {
                    selectAllEnabled = item.isEnabled;
                    sawSelectAll = true;
                }
            }

            check("UX audit parity piano: the empty-space menu disables Cut and Delete",
                  sawCut && sawDelete && !cutEnabled && !deleteEnabled);
            check("UX audit parity piano: the empty-space menu keeps Select All enabled",
                  sawSelectAll && selectAllEnabled);
        }
    }

    // 3. Escape during a move restores the start and pitch, and the mouse-up after it commits nothing.
    {
        PianoFixture fx(session);
        if (!fx.isReady()) {
            check("UX audit parity piano: fixture builds for the Escape check", false);
        } else {
            auto& roll = *fx.pianoRoll;
            const double startBefore = fx.low->getStartBeat().inBeats();
            const double lengthBefore = fx.low->getLengthBeats().inBeats();
            const int stepsBefore = undoSteps(*fx.edit);
            const auto centre = fx.centre(*fx.low);

            roll.mouseDown(makeMouseEvent(roll, centre, {}));
            roll.mouseDrag(makeMouseEvent(roll, centre + juce::Point<float>(200.0f, 40.0f), {}));
            const bool movedDuringDrag = std::abs(fx.low->getStartBeat().inBeats() - startBefore) > 0.5
                                         || fx.low->getNoteNumber() != 60;

            const bool escapeUsed = roll.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
            const bool restored = std::abs(fx.low->getStartBeat().inBeats() - startBefore) < kBeatEpsilon
                                  && std::abs(fx.low->getLengthBeats().inBeats() - lengthBefore) < kBeatEpsilon
                                  && fx.low->getNoteNumber() == 60;

            roll.mouseUp(makeMouseEvent(roll, centre + juce::Point<float>(200.0f, 40.0f), {}));

            check("UX audit parity piano: Escape during a move restores the start and pitch",
                  movedDuringDrag && escapeUsed && restored);
            check("UX audit parity piano: Escape during a move adds no undo step",
                  undoSteps(*fx.edit) == stepsBefore);
        }
    }

    // 4. A move that is not cancelled is one undo step, and Undo restores the start.
    {
        PianoFixture fx(session);
        if (!fx.isReady()) {
            check("UX audit parity piano: fixture builds for the commit check", false);
        } else {
            auto& roll = *fx.pianoRoll;
            const double startBefore = fx.low->getStartBeat().inBeats();
            const int stepsBefore = undoSteps(*fx.edit);
            const auto centre = fx.centre(*fx.low);

            roll.mouseDown(makeMouseEvent(roll, centre, {}));
            roll.mouseDrag(makeMouseEvent(roll, centre + dragRight, {}));
            roll.mouseUp(makeMouseEvent(roll, centre + dragRight, {}));

            const bool moved = std::abs(fx.low->getStartBeat().inBeats() - startBefore) > 0.5;
            check("UX audit parity piano: a committed move is exactly one undo step",
                  moved && undoSteps(*fx.edit) == stepsBefore + 1);

            fx.edit->getUndoManager().undo();
            check("UX audit parity piano: Undo restores a committed move",
                  std::abs(fx.low->getStartBeat().inBeats() - startBefore) < kBeatEpsilon);
        }
    }

    // 5. Shift-click without movement toggles the note in the selection.
    {
        PianoFixture fx(session);
        if (!fx.isReady()) {
            check("UX audit parity piano: fixture builds for the Shift-click check", false);
        } else {
            auto& roll = *fx.pianoRoll;
            roll.mouseDown(makeMouseEvent(roll, fx.centre(*fx.low), {}));
            roll.mouseUp(makeMouseEvent(roll, fx.centre(*fx.low), {}));

            roll.mouseDown(makeMouseEvent(roll, fx.centre(*fx.mid), shift));
            roll.mouseUp(makeMouseEvent(roll, fx.centre(*fx.mid), shift));
            const bool addedOnShiftClick = fx.pianoRoll->isNoteSelectedForTest(*fx.mid)
                                           && fx.pianoRoll->isNoteSelectedForTest(*fx.low);

            roll.mouseDown(makeMouseEvent(roll, fx.centre(*fx.mid), shift));
            roll.mouseUp(makeMouseEvent(roll, fx.centre(*fx.mid), shift));
            const bool removedOnSecondShiftClick = !fx.pianoRoll->isNoteSelectedForTest(*fx.mid)
                                                   && fx.pianoRoll->isNoteSelectedForTest(*fx.low);

            check("UX audit parity piano: Shift-click without movement adds an unselected note",
                  addedOnShiftClick);
            check("UX audit parity piano: Shift-click without movement removes a selected note",
                  removedOnSecondShiftClick);
        }
    }

    // 6. Shift-drag on a selected note moves the whole selection.
    {
        PianoFixture fx(session);
        if (!fx.isReady()) {
            check("UX audit parity piano: fixture builds for the Shift-drag check", false);
        } else {
            auto& roll = *fx.pianoRoll;
            roll.mouseDown(makeMouseEvent(roll, fx.centre(*fx.low), {}));
            roll.mouseUp(makeMouseEvent(roll, fx.centre(*fx.low), {}));
            roll.mouseDown(makeMouseEvent(roll, fx.centre(*fx.mid), shift));
            roll.mouseUp(makeMouseEvent(roll, fx.centre(*fx.mid), shift));

            const double lowBefore = fx.low->getStartBeat().inBeats();
            const double midBefore = fx.mid->getStartBeat().inBeats();
            const auto lowCentre = fx.centre(*fx.low);

            roll.mouseDown(makeMouseEvent(roll, lowCentre, shift));
            roll.mouseDrag(makeMouseEvent(roll, lowCentre + dragRight, shift));
            roll.mouseUp(makeMouseEvent(roll, lowCentre + dragRight, shift));

            const bool bothMoved = std::abs(fx.low->getStartBeat().inBeats() - lowBefore) > 0.5
                                   && std::abs(fx.mid->getStartBeat().inBeats() - midBefore) > 0.5;
            check("UX audit parity piano: Shift-drag of two selected notes moves both", bothMoved);
            check("UX audit parity piano: Shift-drag keeps both notes selected",
                  fx.pianoRoll->isNoteSelectedForTest(*fx.low) && fx.pianoRoll->isNoteSelectedForTest(*fx.mid));
        }
    }

    // 7. Double-click on a note selects only that note and adds no note.
    {
        PianoFixture fx(session);
        if (!fx.isReady()) {
            check("UX audit parity piano: fixture builds for the double-click check", false);
        } else {
            auto& roll = *fx.pianoRoll;
            roll.selectAll();
            const int notesBefore = fx.clip->getSequence().getNotes().size();

            roll.mouseDoubleClick(makeMouseEvent(roll, fx.centre(*fx.mid), {}, 2));

            check("UX audit parity piano: double-click on a note selects only that note",
                  fx.pianoRoll->isNoteSelectedForTest(*fx.mid)
                      && !fx.pianoRoll->isNoteSelectedForTest(*fx.low)
                      && !fx.pianoRoll->isNoteSelectedForTest(*fx.high));
            check("UX audit parity piano: double-click on a note adds no note",
                  fx.clip->getSequence().getNotes().size() == notesBefore);
        }
    }

    // 8. Escape during a Ctrl-click draw removes the drawn note and leaves no undo step.
    {
        PianoFixture fx(session);
        if (!fx.isReady()) {
            check("UX audit parity piano: fixture builds for the draw Escape check", false);
        } else {
            auto& roll = *fx.pianoRoll;
            const auto emptySpot = fx.centre(*fx.low) + juce::Point<float>(300.0f, 0.0f);
            const int notesBefore = fx.clip->getSequence().getNotes().size();
            const int stepsBefore = undoSteps(*fx.edit);

            roll.mouseDown(makeMouseEvent(roll, emptySpot, ctrl));
            const int notesWhileDrawing = fx.clip->getSequence().getNotes().size();
            roll.mouseDrag(makeMouseEvent(roll, emptySpot + juce::Point<float>(100.0f, 0.0f), ctrl));

            const bool escapeUsed = roll.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
            roll.mouseUp(makeMouseEvent(roll, emptySpot + juce::Point<float>(100.0f, 0.0f), ctrl));

            check("UX audit parity piano: Escape during a draw removes the drawn note",
                  notesWhileDrawing == notesBefore + 1 && escapeUsed
                      && fx.clip->getSequence().getNotes().size() == notesBefore);
            check("UX audit parity piano: Escape during a draw adds no undo step",
                  undoSteps(*fx.edit) == stepsBefore);
        }
    }

    // 9. A drawn note that is not cancelled is one undo step, and Undo removes it again.
    {
        PianoFixture fx(session);
        if (!fx.isReady()) {
            check("UX audit parity piano: fixture builds for the draw commit check", false);
        } else {
            auto& roll = *fx.pianoRoll;
            const auto emptySpot = fx.centre(*fx.low) + juce::Point<float>(300.0f, 0.0f);
            const int notesBefore = fx.clip->getSequence().getNotes().size();
            const int stepsBefore = undoSteps(*fx.edit);

            roll.mouseDown(makeMouseEvent(roll, emptySpot, ctrl));
            roll.mouseDrag(makeMouseEvent(roll, emptySpot + juce::Point<float>(100.0f, 0.0f), ctrl));
            roll.mouseUp(makeMouseEvent(roll, emptySpot + juce::Point<float>(100.0f, 0.0f), ctrl));

            check("UX audit parity piano: a drawn note is exactly one undo step on mouse-up",
                  fx.clip->getSequence().getNotes().size() == notesBefore + 1
                      && undoSteps(*fx.edit) == stepsBefore + 1);

            fx.edit->getUndoManager().undo();
            check("UX audit parity piano: Undo removes a drawn note",
                  fx.clip->getSequence().getNotes().size() == notesBefore);
        }
    }

    // Audit32 7.3: the compact piano roll toolbar keeps Quantize readable and shrinks swing first.
    {
        PianoFixture fx(session);
        if (!fx.isReady()) {
            check("Audit32 7.3 piano roll compact Quantize keeps 48 px and fits its label", false);
        } else {
            auto& roll = *fx.pianoRoll;
            roll.setSize(640, 520);
            roll.resized();

            auto* quantize = findTextButton(roll, "Quantize");
            auto* swing = findSliderWithTooltip(roll, "Quantize swing amount");
            const auto labelFont = fx.look.makeFont(norma::core::text::label);
            const bool quantizeFits = quantize != nullptr
                                      && quantize->getWidth() >= static_cast<int>(norma::core::space::s48)
                                      && text_fit::widthOf(labelFont, "Quantize")
                                             <= static_cast<float>(quantize->getWidth())
                                                    - 2.0f * std::round(norma::core::space::s6);
            const bool swingShrinksFirst = swing != nullptr
                                           && swing->getWidth() >= static_cast<int>(norma::core::space::s24)
                                           && swing->getWidth() <= static_cast<int>(norma::core::space::s48
                                                                                    + norma::core::space::s12);
            check("Audit32 7.3 piano roll compact Quantize keeps 48 px and fits its label",
                  quantizeFits && swingShrinksFirst);
        }
    }

    // Audit32 7.5: Logic's spelling, shared with the List Editor and Session Player editor.
    check("Audit32 7.5 note 60 is C3 in the Piano Roll helper",
          PianoRollComponent::noteNameForPitch(60) == "C3"
              && PianoRollComponent::noteNameForPitch(48) == "C2"
              && PianoRollComponent::noteNameForPitch(72) == "C4");

    return failures;
}

} // namespace kantus::tests
