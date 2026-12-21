#include "ui/SmartControlsPanel.h"

#include "engine/AutomationController.h"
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

void mixTextSignature(std::uint64_t& hash, const juce::String& text)
{
    hash ^= static_cast<std::uint64_t>(text.length());
    hash *= 1099511628211ull;

    for (const char* utf8 = text.toRawUTF8(); *utf8 != '\0'; ++utf8) {
        hash ^= static_cast<std::uint64_t>(static_cast<unsigned char>(*utf8));
        hash *= 1099511628211ull;
    }
}

constexpr const char* kNoTrackText = "Select a track to edit its Smart Controls.";

} // namespace

SmartControlsPanel::PaintCounters& SmartControlsPanel::paintCountersForTest() noexcept
{
    static PaintCounters counters;
    return counters;
}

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

        row->value.setFont(laf.makeFont(norma::core::text::label));
        row->value.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(laf.theme().text_tertiary));
        row->value.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(row->value);

        row->mapButton.setButtonText("Map");
        row->mapButton.setTooltip("Assign parameters, rename macro, invert range, or MIDI Learn");
        row->mapButton.onClick = [this, rowPointer = row.get()] {
            openMacroMenu(*rowPointer, &rowPointer->mapButton);
        };
        addAndMakeVisible(row->mapButton);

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
    ++paintCountersForTest().paints;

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
        auto headerRow = bounds.removeFromTop(panePx(norma::core::size::controlSm));
        row.mapButton.setBounds(headerRow.removeFromRight(panePx(norma::core::space::s32 + norma::core::space::s8)));
        headerRow.removeFromRight(panePx(norma::core::space::s4));
        row.name.setBounds(headerRow);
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

    const auto signature = computeTrackListSignature();
    if (! hasTrackListSignature || signature != trackListSignature) {
        refreshTrackList();
        return;
    }

    refresh();
}

std::uint64_t SmartControlsPanel::computeTrackListSignature() const
{
    std::uint64_t signature = 1469598103934665603ull;

    if (edit != nullptr) {
        for (auto* track : te::getAllTracks(*edit)) {
            if (track == nullptr || ! SmartControls::isControllableTrack(*track))
                continue;

            juce::String label = track->getName();
            if (track->isFolderTrack())
                label += " (stack)";

            mixTextSignature(signature, track->itemID.toString());
            mixTextSignature(signature, label);
        }
    }

    return signature;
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
    trackListSignature = computeTrackListSignature();
    hasTrackListSignature = true;
    refresh();
}

void SmartControlsPanel::refresh()
{
    auto* track = getSelectedTrack();

    for (auto& row : rows) {
        row->knob.setEnabled(track != nullptr);
        updateRow(*row);
    }

    // The panel itself only paints its background and the no-track message; its rows are
    // child components that repaint themselves when their text changes. So a timer tick
    // whose state hash is unchanged asks for nothing (P4 finding U-14).
    std::uint64_t signature = 1469598103934665603ull;
    mixTextSignature(signature, selectedTrackId);
    for (const auto& row : rows) {
        mixTextSignature(signature, row->name.getText());
        mixTextSignature(signature, row->value.getText());
    }

    if (!hasRefreshSignature || signature != refreshSignature) {
        refreshSignature = signature;
        hasRefreshSignature = true;
        ++paintCountersForTest().repaintRequests;
        repaint();
    }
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

void SmartControlsPanel::openMacroMenu(MacroRow& row, juce::Component* anchor)
{
    auto* track = getSelectedTrack();
    if (track == nullptr || edit == nullptr)
        return;

    const auto macro = SmartControls::readMacro(*track, row.index);
    const auto params = AutomationController::collectParameters(*track);

    juce::PopupMenu paramMenu;
    for (int i = 0; i < static_cast<int>(params.size()); ++i) {
        const auto& ref = params[static_cast<std::size_t>(i)];
        if (ref.parameter == nullptr)
            continue;

        const juce::String pId = ref.parameter->paramID;
        const juce::String plId = ref.key.containsChar(':')
                                      ? ref.key.upToFirstOccurrenceOf(":", false, false)
                                      : juce::String();
        bool alreadyMapped = false;
        for (const auto& m : macro.mappings) {
            if (m.parameterId == pId && (m.pluginId.isEmpty() || m.pluginId == plId)) {
                alreadyMapped = true;
                break;
            }
        }
        paramMenu.addItem(1000 + i, ref.getDisplayName(), true, alreadyMapped);
    }
    if (params.empty())
        paramMenu.addItem(999, "No Automatable Parameters", false, false);

    juce::PopupMenu menu;
    menu.addSubMenu("Assign Parameter", paramMenu);
    menu.addSeparator();
    menu.addItem(1, "Rename Macro...");
    menu.addItem(2, "Invert Mapped Range", !macro.mappings.empty());
    menu.addItem(3, "MIDI Learn");
    menu.addSeparator();
    menu.addItem(4, "Clear Macro Mappings", !macro.mappings.empty());

    const int macroIndex = row.index;
    const juce::String trackId = track->itemID.toString();
    juce::Component::SafePointer<SmartControlsPanel> safeThis(this);
    auto options = anchor != nullptr
                       ? juce::PopupMenu::Options().withTargetComponent(anchor)
                       : juce::PopupMenu::Options();

    menu.showMenuAsync(options, [safeThis, macroIndex, trackId, params](int result) {
        if (safeThis == nullptr || safeThis->edit == nullptr || result == 0)
            return;

        auto& panel = *safeThis;
        auto* targetTrack = panel.getSelectedTrack();
        if (targetTrack == nullptr || targetTrack->itemID.toString() != trackId)
            return;

        if (result == 1) {
            const int pos = juce::jlimit(1, SmartControls::kMacroCount, macroIndex) - 1;
            if (pos < static_cast<int>(panel.rows.size()))
                panel.beginRenameMacro(*panel.rows[static_cast<std::size_t>(pos)]);
            return;
        }

        if (result == 2) {
            const auto current = SmartControls::readMacro(*targetTrack, macroIndex);
            for (auto m : current.mappings) {
                std::swap(m.minNormalised, m.maxNormalised);
                SmartControls::mapParameter(*panel.edit, *targetTrack, macroIndex, m);
            }
            panel.refresh();
            return;
        }

        if (result == 3) {
            juce::String err;
            if (MidiLearnController::instance().arm("smart", trackId, macroIndex, 0, &err)) {
                if (panel.onStatus)
                    panel.onStatus("MIDI Learn armed for Macro " + juce::String(macroIndex)
                                   + ". Move a MIDI control to bind.");
            } else if (panel.onStatus && err.isNotEmpty()) {
                panel.onStatus(err);
            }
            return;
        }

        if (result == 4) {
            SmartControls::clearMacro(*panel.edit, *targetTrack, macroIndex);
            panel.refresh();
            return;
        }

        if (result >= 1000 && result < 1000 + static_cast<int>(params.size())) {
            const auto& ref = params[static_cast<std::size_t>(result - 1000)];
            if (ref.parameter == nullptr)
                return;

            const juce::String pId = ref.parameter->paramID;
            const juce::String plId = ref.key.containsChar(':')
                                          ? ref.key.upToFirstOccurrenceOf(":", false, false)
                                          : juce::String();
            const auto current = SmartControls::readMacro(*targetTrack, macroIndex);
            bool alreadyMapped = false;
            for (const auto& m : current.mappings) {
                if (m.parameterId == pId && (m.pluginId.isEmpty() || m.pluginId == plId)) {
                    alreadyMapped = true;
                    break;
                }
            }

            if (alreadyMapped) {
                SmartControls::unmapParameter(*panel.edit, *targetTrack, macroIndex, pId);
            } else {
                SmartControlMapping mapping;
                mapping.parameterId = pId;
                mapping.pluginId = plId;
                SmartControls::mapParameter(*panel.edit, *targetTrack, macroIndex, mapping);
            }
            panel.refresh();
        }
    });
}

void SmartControlsPanel::beginRenameMacro(MacroRow& row)
{
    commitRenameMacro(false);
    auto* track = getSelectedTrack();
    if (track == nullptr)
        return;

    renamingMacroIndex = row.index;
    renameEditor = std::make_unique<juce::TextEditor>();
    renameEditor->setFont(laf.makeFont(norma::core::text::label));
    renameEditor->setText(row.name.getText(), juce::dontSendNotification);
    renameEditor->selectAll();
    renameEditor->setBounds(row.name.getBounds());
    renameEditor->setColour(juce::TextEditor::backgroundColourId,
                            NormaLookAndFeel::colour(laf.theme().surface_raised));
    renameEditor->setColour(juce::TextEditor::textColourId,
                            NormaLookAndFeel::colour(laf.theme().text_primary));
    renameEditor->setColour(juce::TextEditor::outlineColourId,
                            NormaLookAndFeel::colour(laf.theme().line_edge));
    renameEditor->setColour(juce::TextEditor::focusedOutlineColourId,
                            NormaLookAndFeel::colour(laf.theme().accent_fill));

    juce::Component::SafePointer<SmartControlsPanel> safeThis(this);
    renameEditor->onReturnKey = [safeThis] {
        if (safeThis != nullptr)
            safeThis->commitRenameMacro(true);
    };
    renameEditor->onEscapeKey = [safeThis] {
        if (safeThis != nullptr)
            safeThis->commitRenameMacro(false);
    };
    renameEditor->onFocusLost = [safeThis] {
        if (safeThis != nullptr)
            safeThis->commitRenameMacro(true);
    };

    addAndMakeVisible(*renameEditor);
    renameEditor->grabKeyboardFocus();
}

void SmartControlsPanel::commitRenameMacro(bool apply)
{
    if (renameEditor == nullptr)
        return;

    auto editor = std::move(renameEditor);
    const int idx = renamingMacroIndex;
    renamingMacroIndex = -1;

    const juce::String newName = editor->getText().trim();
    removeChildComponent(editor.get());
    editor.reset();

    if (apply && newName.isNotEmpty() && idx >= 1 && edit != nullptr) {
        if (auto* track = getSelectedTrack()) {
            SmartControls::setMacroName(*edit, *track, idx, newName, true);
            refresh();
        }
    }
}

} // namespace kantus
