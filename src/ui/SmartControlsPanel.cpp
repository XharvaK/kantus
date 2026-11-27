#include "ui/SmartControlsPanel.h"

#include "engine/ProjectController.h"
#include "engine/SmartControls.h"
#include "ui/tokens/norma_core.hpp"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

int panePx(float value)
{
    return static_cast<int>(std::lround(value));
}

constexpr const char* kNoTrackText = "Select a track to edit its Smart Controls.";

} // namespace

SmartControlsPanel::SmartControlsPanel(te::Edit& editToUse,
                                       ProjectController& controller,
                                       NormaLookAndFeel& lookAndFeel)
    : edit(&editToUse),
      projectController(&controller),
      laf(lookAndFeel)
{
    setLookAndFeel(&laf);

    tracksLabel.setText("Track", juce::dontSendNotification);
    tracksLabel.setFont(laf.makeFont(norma::core::text::label));
    tracksLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(laf.theme().text_secondary));
    addAndMakeVisible(tracksLabel);

    trackChooser.setTooltip("Track or summing stack whose Smart Controls are shown");
    trackChooser.setColour(juce::ComboBox::textColourId, NormaLookAndFeel::colour(laf.theme().text_primary));
    trackChooser.onChange = [this] {
        if (updating)
            return;

        const int selection = trackChooser.getSelectedItemIndex();
        if (selection >= 0 && selection < static_cast<int>(trackIds.size())) {
            selectedTrackId = trackIds[static_cast<std::size_t>(selection)];
            refresh();
            repaint();
        }
    };
    addAndMakeVisible(trackChooser);

    rows.reserve(static_cast<std::size_t>(SmartControls::kMacroCount));
    for (int index = 1; index <= SmartControls::kMacroCount; ++index) {
        auto row = std::make_unique<MacroRow>(index);

        row->knob.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        row->knob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        row->knob.setRange(0.0, 1.0, 0.001);
        row->knob.setValue(0.5, juce::dontSendNotification);
        row->knob.setDoubleClickReturnValue(true, 0.5);
        row->knob.setTooltip("Smart Control " + juce::String(index));
        row->knob.onDragStart = [this, index] {
            gestureActive = false;
            if (auto* track = getSelectedTrack()) {
                SmartControls::beginGesture(*edit, *track, index);
                gestureActive = true;
            }
        };
        row->knob.onDragEnd = [this, index] {
            if (gestureActive && edit != nullptr) {
                SmartControls::endGesture(*edit);
                gestureActive = false;
                refresh();

                if (auto* track = getSelectedTrack())
                    SmartControls::followNativeMacros(*edit, *track);
            }
            juce::ignoreUnused(index);
        };
        row->knob.onValueChange = [this, rowPointer = row.get()] {
            if (updating)
                return;

            commitKnob(*rowPointer);
        };
        addAndMakeVisible(row->knob);

        row->name.setFont(laf.makeFont(norma::core::text::label));
        row->name.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(laf.theme().text_primary));
        row->name.setJustificationType(juce::Justification::centred);
        row->name.setText("Macro " + juce::String(index), juce::dontSendNotification);
        addAndMakeVisible(row->name);

        row->value.setFont(laf.makeFont(norma::core::text::meta));
        row->value.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(laf.theme().text_tertiary));
        row->value.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(row->value);

        rows.push_back(std::move(row));
    }

    refreshTrackList();
    startTimerHz(8);
}

SmartControlsPanel::~SmartControlsPanel()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void SmartControlsPanel::setEdit(te::Edit& editToUse)
{
    edit = &editToUse;
    refreshTrackList();
}

void SmartControlsPanel::paint(juce::Graphics& g)
{
    const auto& theme = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(laf.daw().pane_inspector));

    auto area = getLocalBounds().reduced(panePx(norma::core::space::s12),
                                         panePx(norma::core::space::s12));

    // Track chooser strip.
    const auto chooserArea = area.removeFromTop(panePx(norma::core::size::controlMd));
    juce::ignoreUnused(chooserArea);

    g.setColour(NormaLookAndFeel::colour(theme.line_divider));
    g.fillRect(area.removeFromTop(panePx(norma::core::border::width)));
    area.removeFromTop(panePx(norma::core::space::s8));

    if (getSelectedTrack() == nullptr) {
        g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::body));
        g.drawFittedText(kNoTrackText, area, juce::Justification::centredTop, 2);
    }
}

void SmartControlsPanel::resized()
{
    auto area = getLocalBounds().reduced(panePx(norma::core::space::s12),
                                         panePx(norma::core::space::s12));

    auto chooserArea = area.removeFromTop(panePx(norma::core::size::controlMd));
    tracksLabel.setBounds(chooserArea.removeFromLeft(panePx(norma::core::space::s48)));
    chooserArea.removeFromLeft(panePx(norma::core::space::s4));
    trackChooser.setBounds(chooserArea);

    area.removeFromTop(panePx(norma::core::space::s8 + norma::core::border::width
                              + norma::core::space::s8));

    if (rows.empty())
        return;

    const int columns = getWidth() >= panePx(norma::core::space::s48 * 6.0f) ? 2 : 1;
    const int rowCount = static_cast<int>((rows.size() + static_cast<std::size_t>(columns) - 1)
                                          / static_cast<std::size_t>(columns));
    const int rowHeight = juce::jmax(panePx(norma::core::space::s48 * 2.0f),
                                     area.getHeight() / juce::jmax(1, rowCount));
    const int columnWidth = area.getWidth() / juce::jmax(1, columns);

    for (int slot = 0; slot < static_cast<int>(rows.size()); ++slot) {
        const int column = slot / rowCount;
        const int rowIndex = slot % rowCount;
        auto bounds = juce::Rectangle<int>(area.getX() + column * columnWidth,
                                           area.getY() + rowIndex * rowHeight,
                                           columnWidth, rowHeight)
                          .reduced(panePx(norma::core::space::s6));

        auto& row = *rows[static_cast<std::size_t>(slot)];
        row.name.setBounds(bounds.removeFromTop(panePx(norma::core::space::s20)));
        row.value.setBounds(bounds.removeFromBottom(panePx(norma::core::space::s16)));
        bounds.reduce(panePx(norma::core::space::s8), panePx(norma::core::space::s2));
        const int knobSize = juce::jmin(bounds.getWidth(), bounds.getHeight());
        row.knob.setBounds(bounds.withSizeKeepingCentre(knobSize, knobSize));
    }
}

void SmartControlsPanel::timerCallback()
{
    if (! isVisible())
        return;

    refresh();
}

void SmartControlsPanel::refreshTrackList()
{
    updating = true;
    trackChooser.clear(juce::dontSendNotification);
    trackIds.clear();

    if (edit != nullptr)
        for (auto* track : te::getAllTracks(*edit)) {
            if (track == nullptr || ! SmartControls::isControllableTrack(*track))
                continue;

            juce::String label = track->getName();
            if (track->isFolderTrack())
                label += " (stack)";

            trackIds.push_back(track->itemID.toString());
            trackChooser.addItem(label, trackChooser.getNumItems() + 1);
        }

    if (selectedTrackId.isEmpty() && projectController != nullptr)
        selectedTrackId = trackIds.empty() ? juce::String() : trackIds.front();

    const auto found = std::find(trackIds.begin(), trackIds.end(), selectedTrackId);
    if (found == trackIds.end())
        selectedTrackId = trackIds.empty() ? juce::String() : trackIds.front();

    const auto position = std::find(trackIds.begin(), trackIds.end(), selectedTrackId);
    if (position != trackIds.end())
        trackChooser.setSelectedItemIndex(static_cast<int>(std::distance(trackIds.begin(), position)),
                                          juce::dontSendNotification);

    updating = false;
    refresh();
}

void SmartControlsPanel::refresh()
{
    auto* track = getSelectedTrack();

    for (auto& row : rows) {
        row->knob.setEnabled(track != nullptr);
        updateRow(*row);
    }

    repaint();
}

te::Track* SmartControlsPanel::getSelectedTrack() const
{
    if (edit == nullptr || selectedTrackId.isEmpty())
        return nullptr;

    return SmartControls::findTrackById(*edit, selectedTrackId);
}

void SmartControlsPanel::updateRow(MacroRow& row)
{
    auto* track = getSelectedTrack();

    if (track == nullptr) {
        row.name.setText("Macro " + juce::String(row.index), juce::dontSendNotification);
        row.value.setText("", juce::dontSendNotification);
        return;
    }

    const auto macro = SmartControls::readMacro(*track, row.index);
    int mapped = 0;
    if (edit != nullptr) {
        for (const auto& m : macro.mappings)
            if (SmartControls::findParameter(*edit, m.parameterId, m.pluginId) != nullptr)
                ++mapped;
    }

    row.name.setText(macro.name, juce::dontSendNotification);
    row.value.setText(juce::String(juce::roundToInt(macro.value * 100.0f)) + "%  /  "
                          + juce::String(mapped) + " mapped",
                      juce::dontSendNotification);

    if (! gestureActive && ! row.knob.isMouseButtonDown()) {
        updating = true;
        row.knob.setValue(static_cast<double>(macro.value), juce::dontSendNotification);
        updating = false;
    }
}

void SmartControlsPanel::commitKnob(MacroRow& row)
{
    auto* track = getSelectedTrack();
    if (track == nullptr || edit == nullptr)
        return;

    const float value = static_cast<float>(row.knob.getValue());

    if (gestureActive)
        SmartControls::setMacroValue(*edit, *track, row.index, value);
    else
        SmartControls::applyMacroOnce(*edit, *track, row.index, value,
                                      "Smart Control " + juce::String(row.index));

    updateRow(row);
}

void SmartControlsPanel::selectTrack(const juce::String& trackId)
{
    const auto found = std::find(trackIds.begin(), trackIds.end(), trackId);

    if (found == trackIds.end()) {
        selectedTrackId = trackId;
        refreshTrackList();
        return;
    }

    selectedTrackId = trackId;
    updating = true;
    trackChooser.setSelectedItemIndex(static_cast<int>(std::distance(trackIds.begin(), found)),
                                      juce::dontSendNotification);
    updating = false;
    refresh();
}

juce::String SmartControlsPanel::getSelectedTrackId() const
{
    return selectedTrackId;
}

SmartControlMacro SmartControlsPanel::getSelectedMacro(int index) const
{
    SmartControlMacro macro;
    macro.index = juce::jlimit(1, SmartControls::kMacroCount, index);

    if (auto* track = getSelectedTrack())
        return SmartControls::readMacro(*track, macro.index);

    return macro;
}

juce::String SmartControlsPanel::getMacroNameForTest(int index) const
{
    return getSelectedMacro(index).name;
}

juce::String SmartControlsPanel::getMacroValueTextForTest(int index) const
{
    const int position = juce::jlimit(1, SmartControls::kMacroCount, index) - 1;
    return rows[static_cast<std::size_t>(position)]->value.getText();
}

void SmartControlsPanel::setMacroValueForTest(int index, float value)
{
    auto* track = getSelectedTrack();
    if (track == nullptr || edit == nullptr)
        return;

    SmartControls::applyMacroOnce(*edit, *track, index, value,
                                  "Smart Control " + juce::String(index));
    refresh();
}

} // namespace kantus
