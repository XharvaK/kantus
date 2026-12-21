#include "ui/ChordEditorWindow.h"

#include "engine/AudioSession.h"
#include "engine/ComposeEngine.h"

#include <cmath>

namespace kantus {

namespace {

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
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

    title.setText("Chords", juce::dontSendNotification);
    title.setFont(laf.makeFont(norma::core::text::title));
    addAndMakeVisible(title);

    auto setupLabel = [this](juce::Label& label, const juce::String& text) {
        label.setText(text, juce::dontSendNotification);
        label.setFont(laf.makeFont(norma::core::text::label));
        addAndMakeVisible(label);
    };
    setupLabel(nameLabel, "Chord");
    setupLabel(startLabel, "Starts at beat");
    setupLabel(lengthLabel, "Length");

    nameEditor.setText("C", juce::dontSendNotification);
    // Enter in the name field updates the selected chord, or adds one when none is selected.
    nameEditor.onReturnKey = [this] {
        if (updateButton.isEnabled())
            updateButton.triggerClick();
        else
            addButton.triggerClick();
    };
    nameEditor.setFont(laf.makeFont(norma::core::text::body));
    addAndMakeVisible(nameEditor);

    startSlider.setRange(0.0, 512.0, 1.0);
    startSlider.setValue(0.0, juce::dontSendNotification);
    addAndMakeVisible(startSlider);

    lengthSlider.setRange(1.0, 64.0, 1.0);
    lengthSlider.setValue(4.0, juce::dontSendNotification);
    addAndMakeVisible(lengthSlider);

    addButton.onClick = [this] {
        addChord(nameEditor.getText(), startSlider.getValue(), lengthSlider.getValue());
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

    title.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_primary));

    for (auto* label : { &nameLabel, &startLabel, &lengthLabel })
        label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));

    nameEditor.setColour(juce::TextEditor::backgroundColourId,
                         NormaLookAndFeel::colour(theme.surface_sunken));
    nameEditor.setColour(juce::TextEditor::textColourId,
                         NormaLookAndFeel::colour(theme.text_primary));
    nameEditor.setColour(juce::TextEditor::outlineColourId,
                         NormaLookAndFeel::colour(theme.line_divider));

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
    title.setBounds(area.removeFromTop(px(norma::core::space::s32)));
    area.removeFromTop(px(norma::core::space::s8));

    auto inputRow = area.removeFromTop(px(norma::core::space::s32));
    nameLabel.setBounds(inputRow.removeFromLeft(px(norma::core::space::s48 * 0.8f)));
    nameEditor.setBounds(inputRow.removeFromLeft(px(norma::core::space::s48 * 1.5f)));
    inputRow.removeFromLeft(px(norma::core::space::s8));
    startLabel.setBounds(inputRow.removeFromLeft(px(norma::core::space::s48 * 1.2f)));
    startSlider.setBounds(inputRow.removeFromLeft(px(norma::core::space::s48 * 1.4f)));
    inputRow.removeFromLeft(px(norma::core::space::s8));
    lengthLabel.setBounds(inputRow.removeFromLeft(px(norma::core::space::s48 * 0.9f)));
    lengthSlider.setBounds(inputRow.removeFromLeft(px(norma::core::space::s48 * 1.3f)));

    area.removeFromTop(px(norma::core::space::s8));

    auto buttons = area.removeFromBottom(px(norma::core::size::controlMd));
    addButton.setBounds(buttons.removeFromLeft(px(norma::core::space::s48 * 1.2f)));
    buttons.removeFromLeft(px(norma::core::space::s8));
    updateButton.setBounds(buttons.removeFromLeft(px(norma::core::space::s48 * 1.5f)));
    buttons.removeFromLeft(px(norma::core::space::s8));
    removeButton.setBounds(buttons.removeFromLeft(px(norma::core::space::s48 * 1.5f)));
    status.setBounds(area.removeFromBottom(px(norma::core::space::s24)));

    area.removeFromBottom(px(norma::core::space::s8));
    list.setBounds(area);
}

bool ChordEditorWindow::addChord(const juce::String& name, double startBeat, double lengthBeats)
{
    const auto chord = name.trim();

    if (chord.isEmpty()) {
        status.setText("Type a chord, such as Am or C7.", juce::dontSendNotification);
        return false;
    }

    if (!chord.equalsIgnoreCase("N.C.") && !chord.equalsIgnoreCase("NC")
        && !ComposeEngine::parseChordSymbol(chord).has_value()) {
        status.setText("Kantus does not know this chord: " + chord, juce::dontSendNotification);
        return false;
    }

    auto& edit = session.getEdit();
    auto* clip = ChordController::addChord(edit, chord, startBeat, lengthBeats);

    if (clip == nullptr) {
        status.setText("The chord could not be added.", juce::dontSendNotification);
        return false;
    }

    // refreshList() writes its own count line, so the result text comes after it.
    refreshList();
    status.setText("Added " + chord + ".", juce::dontSendNotification);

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

    if (chord.isEmpty()) {
        status.setText("Type a chord, such as Am or C7.", juce::dontSendNotification);
        return false;
    }

    if (!chord.equalsIgnoreCase("N.C.") && !chord.equalsIgnoreCase("NC")
        && !ComposeEngine::parseChordSymbol(chord).has_value()) {
        status.setText("Kantus does not know this chord: " + chord, juce::dontSendNotification);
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
        status.setText("Chord removed.", juce::dontSendNotification);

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
        status.setText("No chords yet. Add the first one, and the players follow it.",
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
    startSlider.setValue(0.0, juce::dontSendNotification);
    lengthSlider.setValue(1.0, juce::dontSendNotification);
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

    const auto barBeat = session.getEdit().tempoSequence.toBarsAndBeats(
        session.getEdit().tempoSequence.toTime(te::BeatPosition::fromBeats(chord.startBeat)));
    const int barNum = barBeat.bars + 1;
    const double beatNum = barBeat.beats.inBeats() + 1.0;

    g.setFont(laf.makeFont(norma::core::text::label));
    g.setColour(NormaLookAndFeel::colour(theme.text_secondary));
    g.drawText("Bar " + juce::String(barNum) + ":" + juce::String(beatNum, 1) + "  ·  "
                   + juce::String(chord.lengthBeats, 1) + " beats",
               area, juce::Justification::centredRight, true);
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
