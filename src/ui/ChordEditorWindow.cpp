#include "ui/ChordEditorWindow.h"

#include "engine/AudioSession.h"
#include "engine/ComposeEngine.h"
#include "engine/PlayerController.h"

#include <cmath>

namespace kantus {

namespace {

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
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

    title.setText("Chord Track", juce::dontSendNotification);
    title.setFont(laf.makeFont(norma::core::text::title));
    addAndMakeVisible(title);

    auto setupLabel = [this](juce::Label& label, const juce::String& text) {
        label.setText(text, juce::dontSendNotification);
        label.setFont(laf.makeFont(norma::core::text::meta));
        addAndMakeVisible(label);
    };
    setupLabel(nameLabel, "Chord");
    setupLabel(startLabel, "Start beat");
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

    status.setFont(laf.makeFont(norma::core::text::meta));
    addAndMakeVisible(status);

    list.setRowHeight(px(norma::core::space::s24));
    list.setOutlineThickness(1);
    addAndMakeVisible(list);

    applyThemeColours();
    refreshList();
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
        status.setText("Type a chord name.", juce::dontSendNotification);
        return false;
    }

    if (!chord.equalsIgnoreCase("N.C.") && !chord.equalsIgnoreCase("NC")
        && !ComposeEngine::parseChordSymbol(chord).has_value()) {
        status.setText("Unrecognized chord symbol: " + chord, juce::dontSendNotification);
        return false;
    }

    auto& edit = session.getEdit();
    auto* clip = ChordController::addChord(edit, chord, startBeat, lengthBeats);

    if (clip == nullptr) {
        status.setText("Could not create the chord.", juce::dontSendNotification);
        return false;
    }

    const double spanStart = juce::jmax(0.0, startBeat);
    const double spanEnd = spanStart + juce::jmax(0.25, lengthBeats);
    PlayerController::regenerateChordFollowers(edit, spanStart, spanEnd, {}, false);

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
        status.setText("Type a chord name.", juce::dontSendNotification);
        return false;
    }

    if (!chord.equalsIgnoreCase("N.C.") && !chord.equalsIgnoreCase("NC")
        && !ComposeEngine::parseChordSymbol(chord).has_value()) {
        status.setText("Unrecognized chord symbol: " + chord, juce::dontSendNotification);
        return false;
    }

    auto& edit = session.getEdit();
    const auto info = chords[static_cast<std::size_t>(row)];

    // setChord opens the "Edit Chord" undo transaction; the move below joins it.
    if (! ChordController::setChord(edit, info.clipId, chord, lengthBeats)) {
        status.setText("Could not update the chord.", juce::dontSendNotification);
        return false;
    }

    const double newStart = juce::jmax(0.0, startBeat);

    if (std::abs(newStart - info.startBeat) > 1.0e-6) {
        if (auto* chordClip = dynamic_cast<te::ChordClip*>(te::findClipForID(edit, info.clipId)))
            chordClip->setStart(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(newStart)),
                                false, true);
    }

    const double appliedLength = lengthBeats > 0.0 ? lengthBeats : info.lengthBeats;
    const double unionStart = juce::jmin(info.startBeat, newStart);
    const double unionEnd = juce::jmax(info.startBeat + info.lengthBeats, newStart + appliedLength);
    PlayerController::regenerateChordFollowers(edit, unionStart, unionEnd, {}, false);

    // refreshList() writes its own count line, so the result text comes after it.
    refreshList();
    status.setText("Updated " + chord + ".", juce::dontSendNotification);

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
        PlayerController::regenerateChordFollowers(edit, info.startBeat, info.startBeat + info.lengthBeats, {}, false);
        refreshList();
        status.setText("Chord removed.", juce::dontSendNotification);

        if (onChanged)
            onChanged();
    }

    return removed;
}

void ChordEditorWindow::refreshList()
{
    chords = ChordController::getChords(session.getEdit());
    list.updateContent();

    const bool hasSelection = list.getSelectedRow() >= 0
                              && list.getSelectedRow() < static_cast<int>(chords.size());
    updateButton.setEnabled(hasSelection);
    removeButton.setEnabled(hasSelection);

    if (chords.empty())
        status.setText("No chords yet. Add one to create the chord track.",
                       juce::dontSendNotification);
    else
        status.setText(juce::String(static_cast<int>(chords.size()))
                           + (chords.size() == 1 ? " chord." : " chords."),
                       juce::dontSendNotification);

    list.repaint();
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

    g.setFont(laf.makeFont(norma::core::text::meta));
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
    updateButton.setEnabled(hasSelection);
    removeButton.setEnabled(hasSelection);

    if (hasSelection) {
        const auto& chord = chords[static_cast<std::size_t>(row)];
        nameEditor.setText(chord.name, juce::dontSendNotification);
        startSlider.setValue(chord.startBeat, juce::dontSendNotification);
        lengthSlider.setValue(chord.lengthBeats, juce::dontSendNotification);
    }
}

} // namespace kantus
