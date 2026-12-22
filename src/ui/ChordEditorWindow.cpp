#include "ui/ChordEditorWindow.h"

#include "engine/AudioSession.h"
#include "engine/ComposeEngine.h"
#include "engine/TempoGrid.h"
#include "engine/UndoScope.h"

#include <cmath>

namespace kantus {

namespace {

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

/** Empty when Kantus knows the chord, else what to tell the user. */
juce::String problemWith(const juce::String& chord)
{
    if (chord.isEmpty())
        return "Type a chord, such as Am or C7.";

    if (chord.equalsIgnoreCase("N.C.") || chord.equalsIgnoreCase("NC")
        || ComposeEngine::parseChordSymbol(chord).has_value())
        return {};

    return "Kantus doesn't know the chord " + chord + ".";
}

std::uint64_t chordSignatureOf(const std::vector<ChordController::ChordInfo>& list)
{
    std::uint64_t hash = 1469598103934665603ull;
    auto mix = [&hash](std::uint64_t value) {
        hash ^= value;
        hash *= 1099511628211ull;
    };

    mix(static_cast<std::uint64_t>(list.size()));

    for (const auto& chord : list) {
        mix(static_cast<std::uint64_t>(chord.clipId.toString().hashCode()));
        mix(static_cast<std::uint64_t>(chord.name.hashCode()));
        mix(static_cast<std::uint64_t>(std::llround(chord.startBeat * 1000.0)));
        mix(static_cast<std::uint64_t>(std::llround(chord.lengthBeats * 1000.0)));
    }

    return hash;
}

} // namespace

ChordEditorWindow::ChordEditorWindow(AudioSession& sessionToUse,
                                     NormaLookAndFeel& lookAndFeel,
                                     std::function<void()> onChangedCallback)
    : session(sessionToUse),
      laf(lookAndFeel),
      onChanged(std::move(onChangedCallback))
{
    setSize(juce::roundToInt(norma::core::space::s48 * 9.0f),
            juce::roundToInt(norma::core::space::s48 * 7.5f));

    auto setupLabel = [this](juce::Label& label, const juce::String& text) {
        label.setText(text, juce::dontSendNotification);
        label.setFont(laf.makeFont(norma::core::text::label));
        addAndMakeVisible(label);
    };
    setupLabel(nameLabel, "Chord, or several");
    setupLabel(startLabel, "Starts at");
    setupLabel(lengthLabel, "Lasts");

    nameEditor.setTitle("Chord");
    // Escape closes the window from here too.
    nameEditor.onEscapeKey = [this] { getTopLevelComponent()->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey)); };
    nameEditor.setTooltip("One chord, such as Am, or several one after another: C Am F G");
    // Enter in the name field updates the selected chord, or adds one when none is selected.
    nameEditor.onReturnKey = [this] {
        if (updateButton.isEnabled())
            updateButton.triggerClick();
        else
            addButton.triggerClick();
    };
    nameEditor.setFont(laf.makeFont(norma::core::text::body));
    addAndMakeVisible(nameEditor);

    startSlider.setTitle("Starts at");
    startSlider.setRange(0.0, 4096.0, 1.0);
    startSlider.textFromValueFunction = [this](double beat) {
        return tempoGrid::describeBeat(session.getEdit().tempoSequence, beat);
    };
    // A typed number is a bar; "3 2" or "3.2" is bar 3, beat 2.
    startSlider.valueFromTextFunction = [this](const juce::String& text) {
        const auto numbers = juce::StringArray::fromTokens(text.retainCharacters("0123456789 ,."), " ,.", {});
        juce::Array<int> found;
        for (const auto& number : numbers)
            if (number.isNotEmpty())
                found.add(number.getIntValue());
        if (found.isEmpty())
            return startSlider.getValue();
        return tempoGrid::beatForBarNumber(session.getEdit().tempoSequence, juce::jmax(1, found[0]))
               + (found.size() > 1 ? juce::jmax(0, found[1] - 1) : 0);
    };
    startSlider.setValue(0.0, juce::dontSendNotification);
    addAndMakeVisible(startSlider);

    lengthSlider.setTitle("Lasts");
    lengthSlider.setRange(1.0, 64.0, 1.0);
    lengthSlider.textFromValueFunction = tempoGrid::describeLength;
    lengthSlider.setValue(4.0, juce::dontSendNotification);
    addAndMakeVisible(lengthSlider);

    addButton.onClick = [this] {
        // Ready for the next chord: it starts where this one ends.
        if (addChord(nameEditor.getText(), startSlider.getValue(), lengthSlider.getValue())) {
            list.deselectAllRows();
            startSlider.setValue(nextFreeBeat(), juce::dontSendNotification);
            nameEditor.clear();
            nameEditor.grabKeyboardFocus();
        }
    };
    updateButton.onClick = [this] {
        updateSelectedChord(nameEditor.getText(), startSlider.getValue(), lengthSlider.getValue());
    };
    removeButton.onClick = [this] {
        removeChordAt(list.getSelectedRow());
    };
    updateButton.setEnabled(false);
    removeButton.setEnabled(false);
    addAndMakeVisible(addButton);
    addAndMakeVisible(updateButton);
    addAndMakeVisible(removeButton);

    status.setFont(laf.makeFont(norma::core::text::label));
    addAndMakeVisible(status);

    list.setRowHeight(px(norma::core::space::s24));
    list.setOutlineThickness(px(norma::core::border::width));
    addAndMakeVisible(list);

    applyThemeColours();
    observedEdit = &session.getEdit();
    refreshList();
    startSlider.setValue(nextFreeBeat(), juce::dontSendNotification);
    startSlider.updateText();
    lengthSlider.updateText();
    resized();
    startTimer(250);
}

void ChordEditorWindow::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void ChordEditorWindow::applyThemeColours()
{
    const auto& theme = laf.theme();

    laf.makeMain(addButton);

    for (auto* label : { &nameLabel, &startLabel, &lengthLabel })
        label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));

    NormaLookAndFeel::makeField(nameEditor);
    nameEditor.setColour(juce::TextEditor::textColourId,
                         NormaLookAndFeel::colour(theme.text_primary));

    status.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_tertiary));

    list.setColour(juce::ListBox::backgroundColourId,
                   NormaLookAndFeel::colour(theme.surface_sunken));
    list.setColour(juce::ListBox::outlineColourId,
                   NormaLookAndFeel::colour(theme.line_divider));
}

void ChordEditorWindow::paint(juce::Graphics& g)
{
    g.fillAll(NormaLookAndFeel::colour(laf.theme().surface_chrome));
}

void ChordEditorWindow::resized()
{
    auto area = getLocalBounds().reduced(px(norma::core::space::s16));
    const int gap = px(norma::core::space::s8);
    const int field = px(norma::core::size::controlMd);

    // Three fields side by side, each under its name.
    auto names = area.removeFromTop(px(norma::core::space::s20));
    auto fields = area.removeFromTop(field);
    const int startWidth = px(norma::core::space::s48 * 2.8f);
    const int lengthWidth = px(norma::core::space::s48 * 2.0f);
    const int nameWidth = fields.getWidth() - startWidth - lengthWidth - 2 * gap;

    const auto place = [&](juce::Label& label, juce::Component& control, int width) {
        label.setBounds(names.removeFromLeft(width).withTrimmedBottom(px(norma::core::space::s2)));
        control.setBounds(fields.removeFromLeft(width));
        names.removeFromLeft(gap);
        fields.removeFromLeft(gap);
    };
    place(nameLabel, nameEditor, nameWidth);
    place(startLabel, startSlider, startWidth);
    place(lengthLabel, lengthSlider, lengthWidth);
    for (auto* slider : { &startSlider, &lengthSlider })
        slider->setTextBoxStyle(juce::Slider::TextBoxLeft, false,
                                slider->getWidth() - px(norma::core::space::s24), field);

    area.removeFromTop(px(norma::core::space::s12));
    laf.placeButtons(area.removeFromBottom(field), { &addButton, &updateButton, &removeButton });
    area.removeFromBottom(gap);
    status.setBounds(area.removeFromBottom(px(norma::core::space::s20)));
    area.removeFromBottom(px(norma::core::space::s4));
    list.setBounds(area);
}

double ChordEditorWindow::nextFreeBeat() const
{
    double end = 0.0;
    for (const auto& chord : chords)
        end = std::max(end, chord.startBeat + chord.lengthBeats);
    return end;
}

bool ChordEditorWindow::addChord(const juce::String& text, double startBeat, double lengthBeats)
{
    auto names = juce::StringArray::fromTokens(text, " ,|", {});
    names.removeEmptyStrings();
    if (names.isEmpty())
        names.add({});

    for (const auto& name : names)
        if (const auto problem = problemWith(name); problem.isNotEmpty()) {
            status.setText(problem, juce::dontSendNotification);
            return false;
        }

    auto& edit = session.getEdit();
    undo::beginBatchTransaction(edit, names.size() == 1 ? "Add Chord" : "Add Chords");
    const undo::BatchScope batch;

    for (int i = 0; i < names.size(); ++i)
        if (ChordController::addChord(edit, names[i], startBeat + i * lengthBeats, lengthBeats) == nullptr) {
            refreshList();
            status.setText("The chord could not be added.", juce::dontSendNotification);
            return false;
        }

    // refreshList() writes its own count line, so the result text comes after it.
    refreshList();
    status.setText("Added " + names.joinIntoString(", ") + ".", juce::dontSendNotification);

    if (onChanged)
        onChanged();

    return true;
}

bool ChordEditorWindow::updateSelectedChord(const juce::String& name, double startBeat, double lengthBeats)
{
    const int row = list.getSelectedRow();

    if (row < 0 || row >= static_cast<int>(chords.size()))
        return false;

    const auto chord = name.trim();

    if (const auto problem = problemWith(chord); problem.isNotEmpty()) {
        status.setText(problem, juce::dontSendNotification);
        return false;
    }

    auto& edit = session.getEdit();
    const auto info = chords[static_cast<std::size_t>(row)];

    // setChord opens the "Change Chord" undo transaction; the move below joins it.
    if (! ChordController::setChord(edit, info.clipId, chord, lengthBeats)) {
        status.setText("The chord could not be changed.", juce::dontSendNotification);
        return false;
    }

    const double newStart = juce::jmax(0.0, startBeat);

    if (std::abs(newStart - info.startBeat) > 1.0e-6) {
        if (auto* chordClip = dynamic_cast<te::ChordClip*>(te::findClipForID(edit, info.clipId)))
            chordClip->setStart(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(newStart)),
                                false, true);
    }

    // refreshList() writes its own count line, so the result text comes after it.
    refreshList();
    status.setText("Changed " + chord + ".", juce::dontSendNotification);

    if (onChanged)
        onChanged();

    return true;
}

bool ChordEditorWindow::removeChordAt(int index)
{
    if (index < 0 || index >= static_cast<int>(chords.size()))
        return false;

    const auto info = chords[static_cast<std::size_t>(index)];
    auto& edit = session.getEdit();
    const bool removed = ChordController::removeChord(edit, info.clipId);

    if (removed) {
        refreshList();
        status.setText("Deleted " + info.name + ".", juce::dontSendNotification);

        if (onChanged)
            onChanged();
    }

    return removed;
}

void ChordEditorWindow::refreshList()
{
    const int oldRow = list.getSelectedRow();
    const bool selectionWasValid = oldRow >= 0 && oldRow < static_cast<int>(chords.size());
    const te::EditItemID oldSelectedId = selectionWasValid
                                             ? chords[static_cast<std::size_t>(oldRow)].clipId
                                             : te::EditItemID();
    const bool editChanged = observedEdit != &session.getEdit();
    observedEdit = &session.getEdit();

    chords = ChordController::getChords(session.getEdit());
    chordSignature = chordSignatureOf(chords);
    list.updateContent();

    int newRow = -1;

    if (! editChanged) {
        if (selectionWasValid && oldSelectedId.isValid()) {
            for (int i = 0; i < static_cast<int>(chords.size()); ++i)
                if (chords[static_cast<std::size_t>(i)].clipId == oldSelectedId) {
                    newRow = i;
                    break;
                }
        }

        if (newRow < 0 && selectionWasValid && ! chords.empty())
            newRow = juce::jlimit(0, static_cast<int>(chords.size()) - 1, oldRow);
    }

    if (newRow >= 0) {
        if (list.getSelectedRow() != newRow)
            list.selectRow(newRow, true, true);
        loadSelectedChordIntoEditors();
    } else {
        if (list.getSelectedRow() >= 0)
            list.deselectAllRows();
        updateButton.setEnabled(false);
        removeButton.setEnabled(false);

        if (selectionWasValid || editChanged)
            clearEditors();
    }

    if (chords.empty())
        status.setText("No chords yet. Magenta players follow the chords you add.",
                       juce::dontSendNotification);
    else
        status.setText(juce::String(static_cast<int>(chords.size()))
                           + (chords.size() == 1 ? " chord." : " chords."),
                       juce::dontSendNotification);

    list.repaint();
}

void ChordEditorWindow::timerCallback()
{
    const auto latest = ChordController::getChords(session.getEdit());

    if (observedEdit != &session.getEdit()
        || chordSignatureOf(latest) != chordSignature)
        refreshList();
}

te::EditItemID ChordEditorWindow::getSelectedChordIdForTest() const
{
    const int row = list.getSelectedRow();

    if (row < 0 || row >= static_cast<int>(chords.size()))
        return {};

    return chords[static_cast<std::size_t>(row)].clipId;
}

void ChordEditorWindow::loadSelectedChordIntoEditors()
{
    const int row = list.getSelectedRow();
    const bool hasSelection = row >= 0 && row < static_cast<int>(chords.size());
    updateButton.setEnabled(hasSelection);
    removeButton.setEnabled(hasSelection);

    if (! hasSelection)
        return;

    const auto& chord = chords[static_cast<std::size_t>(row)];
    nameEditor.setText(chord.name, juce::dontSendNotification);
    startSlider.setValue(chord.startBeat, juce::dontSendNotification);
    lengthSlider.setValue(chord.lengthBeats, juce::dontSendNotification);
}

void ChordEditorWindow::clearEditors()
{
    nameEditor.setText({}, juce::dontSendNotification);
    startSlider.setValue(nextFreeBeat(), juce::dontSendNotification);
}

int ChordEditorWindow::getNumRows()
{
    return static_cast<int>(chords.size());
}

void ChordEditorWindow::paintListBoxItem(int row, juce::Graphics& g, int width, int height,
                                         bool rowIsSelected)
{
    if (row < 0 || row >= static_cast<int>(chords.size()))
        return;

    const auto& chord = chords[static_cast<std::size_t>(row)];
    const auto& theme = laf.theme();

    if (rowIsSelected)
        g.fillAll(NormaLookAndFeel::colour(theme.state_selected));

    auto area = juce::Rectangle<int>(0, 0, width, height)
                    .reduced(px(norma::core::space::s8), 0);

    g.setFont(laf.makeFont(norma::core::text::body));
    g.setColour(NormaLookAndFeel::colour(theme.text_primary));
    g.drawText(chord.name, area.removeFromLeft(px(norma::core::space::s48 * 1.5f)),
               juce::Justification::centredLeft, true);

    g.setFont(laf.makeFont(norma::core::text::label));
    g.setColour(NormaLookAndFeel::colour(theme.text_secondary));
    g.drawText(tempoGrid::describeLength(chord.lengthBeats), area.removeFromRight(px(norma::core::space::s48 * 1.5f)),
               juce::Justification::centredRight, true);
    g.drawText(tempoGrid::describeBeat(session.getEdit().tempoSequence, chord.startBeat), area,
               juce::Justification::centredLeft, true);
}

bool ChordEditorWindow::selectChordRowForTest(int row)
{
    if (row < 0 || row >= static_cast<int>(chords.size()))
        return false;

    list.selectRow(row);
    return list.getSelectedRow() == row;
}

void ChordEditorWindow::selectedRowsChanged(int)
{
    const int row = list.getSelectedRow();
    const bool hasSelection = row >= 0 && row < static_cast<int>(chords.size());

    if (hasSelection)
        loadSelectedChordIntoEditors();
    else {
        updateButton.setEnabled(false);
        removeButton.setEnabled(false);
        clearEditors();
    }
}

} // namespace kantus
