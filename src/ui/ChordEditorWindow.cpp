#include "ui/ChordEditorWindow.h"

#include "engine/AudioSession.h"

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
    const auto& theme = laf.theme();

    setSize(juce::roundToInt(norma::core::space::s48 * 9.0f),
            juce::roundToInt(norma::core::space::s48 * 7.5f));

    title.setText("Chord Track", juce::dontSendNotification);
    title.setFont(laf.makeFont(norma::core::text::title));
    title.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_primary));
    addAndMakeVisible(title);

    auto setupLabel = [this, &theme](juce::Label& label, const juce::String& text) {
        label.setText(text, juce::dontSendNotification);
        label.setFont(laf.makeFont(norma::core::text::meta));
        label.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));
        addAndMakeVisible(label);
    };
    setupLabel(nameLabel, "Chord");
    setupLabel(startLabel, "Start beat");
    setupLabel(lengthLabel, "Length");

    nameEditor.setText("C", juce::dontSendNotification);
    nameEditor.setFont(laf.makeFont(norma::core::text::body));
    nameEditor.setColour(juce::TextEditor::backgroundColourId,
                         NormaLookAndFeel::colour(theme.surface_sunken));
    nameEditor.setColour(juce::TextEditor::textColourId,
                         NormaLookAndFeel::colour(theme.text_primary));
    nameEditor.setColour(juce::TextEditor::outlineColourId,
                         NormaLookAndFeel::colour(theme.line_divider));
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
        updateSelectedChord(nameEditor.getText(), lengthSlider.getValue());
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
    status.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_tertiary));
    addAndMakeVisible(status);

    list.setRowHeight(px(norma::core::space::s24));
    list.setColour(juce::ListBox::backgroundColourId,
                   NormaLookAndFeel::colour(theme.surface_sunken));
    list.setColour(juce::ListBox::outlineColourId,
                   NormaLookAndFeel::colour(theme.line_divider));
    list.setOutlineThickness(1);
    addAndMakeVisible(list);

    refreshList();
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
    const auto chord = name.trim().isNotEmpty() ? name.trim() : juce::String("C");

    auto* clip = ChordController::addChord(session.getEdit(), chord, startBeat, lengthBeats);

    if (clip == nullptr) {
        status.setText("Could not create the chord.", juce::dontSendNotification);
        return false;
    }

    status.setText("Added " + chord + ".", juce::dontSendNotification);
    refreshList();

    if (onChanged)
        onChanged();

    return true;
}

bool ChordEditorWindow::updateSelectedChord(const juce::String& name, double lengthBeats)
{
    const int row = list.getSelectedRow();

    if (row < 0 || row >= static_cast<int>(chords.size()))
        return false;

    const auto chord = name.trim().isNotEmpty() ? name.trim() : juce::String("C");
    const bool updated = ChordController::setChord(session.getEdit(), chords[static_cast<std::size_t>(row)].clipId,
                                                   chord, lengthBeats);

    if (updated) {
        status.setText("Updated " + chord + ".", juce::dontSendNotification);
        refreshList();

        if (onChanged)
            onChanged();
    }

    return updated;
}

bool ChordEditorWindow::removeChordAt(int index)
{
    if (index < 0 || index >= static_cast<int>(chords.size()))
        return false;

    const auto id = chords[static_cast<std::size_t>(index)].clipId;
    const bool removed = ChordController::removeChord(session.getEdit(), id);

    if (removed) {
        status.setText("Chord removed.", juce::dontSendNotification);
        refreshList();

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
        g.fillAll(NormaLookAndFeel::colour(theme.surface_sunken));

    auto area = juce::Rectangle<int>(0, 0, width, height)
                    .reduced(px(norma::core::space::s8), 0);

    g.setFont(laf.makeFont(norma::core::text::body));
    g.setColour(NormaLookAndFeel::colour(theme.text_primary));
    g.drawText(chord.name, area.removeFromLeft(px(norma::core::space::s48 * 1.5f)),
               juce::Justification::centredLeft, true);

    g.setFont(laf.makeFont(norma::core::text::meta));
    g.setColour(NormaLookAndFeel::colour(theme.text_secondary));
    g.drawText("Beat " + juce::String(chord.startBeat, 0) + "  ·  "
                   + juce::String(chord.lengthBeats, 0) + " beats",
               area, juce::Justification::centredRight, true);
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
