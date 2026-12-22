#include "ui/SmartControlsPanel.h"

#include "engine/AutomaticKnobs.h"
#include "engine/AutomationController.h"
#include "engine/ProjectController.h"
#include "engine/SmartControls.h"
#include "ui/KantusIcons.h"
#include "ui/TextFit.h"
#include "ui/tokens/norma_core.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>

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

constexpr const char* kNoTrackText = "Add a track, and its eight knobs are here.";

/** What an effect that isn't on the track is called in a sentence. */
juce::String effectWord(const juce::String& knobName)
{
    if (knobName == "Low" || knobName == "Mid" || knobName == "High")
        return "an EQ";
    if (knobName == "Brightness")
        return "a filter";
    if (knobName == "Compress")
        return "a compressor";
    if (knobName == "Drive")
        return "a drive effect";
    if (knobName == "Movement")
        return "a chorus";
    return knobName == "Echo" ? "an echo" : "a reverb";
}

juce::String describe(const SmartControlMacro& macro, const juce::String& usualName)
{
    if (macro.unused)
        return "Nothing to turn here on this track. Click the name to choose something.";
    if (macro.off && macro.target.isEmpty())
        return "Turn it to add " + effectWord(usualName) + " to this track.";
    if (macro.off)
        return macro.target.upToFirstOccurrenceOf(",", false, false) + " is switched off. Turn this to switch it on.";
    return "Turns " + macro.target + ".";
}

/** A knob whose middle is "no change" runs from -1 to 1, so it is drawn from its middle. */
double toKnob(const SmartControlMacro& macro, float position)
{
    return macro.centred ? position * 2.0 - 1.0 : static_cast<double>(position);
}

float fromKnob(const SmartControlMacro& macro, double value)
{
    return static_cast<float>(macro.centred ? (value + 1.0) * 0.5 : value);
}

} // namespace

void SmartControlsPanel::NameButton::paintButton(juce::Graphics& g, bool highlighted, bool down)
{
    const auto& theme = laf.theme();
    const auto area = getLocalBounds();
    if (highlighted || down || hasKeyboardFocus(false)) {
        g.setColour(NormaLookAndFeel::colour(down ? theme.state_selected : theme.state_hover));
        g.fillRoundedRectangle(area.toFloat(), norma::core::radius::sm);
    }

    g.setFont(laf.makeFont(norma::core::text::label));
    const auto text = getButtonText();
    const int arrow = panePx(norma::core::space::s8);
    const int gap = panePx(norma::core::space::s2);
    const int textWidth = panePx(std::ceil(text_fit::widthOf(g.getCurrentFont(), text)));
    const bool showsArrow = textWidth + gap + arrow <= area.getWidth();
    auto line = area.withSizeKeepingCentre(juce::jmin(area.getWidth(), textWidth + (showsArrow ? gap + arrow : 0)), area.getHeight());

    if (showsArrow) {
        g.setColour(NormaLookAndFeel::colour(highlighted ? theme.text_primary : theme.text_tertiary));
        g.strokePath(makeKantusIconPath(KantusIcon::chevronDown, line.removeFromRight(arrow).toFloat().withSizeKeepingCentre(
                                                                     norma::core::space::s8, norma::core::space::s8)),
                     juce::PathStrokeType(norma::core::border::width));
        line.removeFromRight(gap);
    }

    const bool dimmed = static_cast<bool>(getProperties()["dimmed"]);
    g.setColour(NormaLookAndFeel::colour(dimmed ? theme.text_secondary : theme.text_primary));
    text_fit::drawSingleLine(g, text, line, juce::Justification::centred);
}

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
    addAndMakeVisible(tracksLabel);

    trackChooser.setTooltip("The track these knobs belong to");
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
        auto row = std::make_unique<MacroRow>(index, laf);

        row->knob.setRange(0.0, 1.0, 0.0);
        row->knob.setShowValuePopup(false);
        row->knob.onDragStart = [this, index] {
            gestureActive = false;
            if (auto* track = getSelectedTrack()) {
                SmartControls::beginGesture(*edit, *track, index);
                gestureActive = true;
            }
        };
        row->knob.onDragEnd = [this] {
            if (gestureActive && edit != nullptr) {
                SmartControls::endGesture(*edit);
                gestureActive = false;
                refresh();

                if (auto* track = getSelectedTrack())
                    SmartControls::followNativeMacros(*edit, *track);
            }
        };
        row->knob.onValueChange = [this, rowPointer = row.get()] {
            if (updating)
                return;

            commitKnob(*rowPointer);
        };
        row->knob.addMouseListener(this, false);
        addAndMakeVisible(row->knob);

        row->name.onClick = [this, rowPointer = row.get()] { openMacroMenu(*rowPointer, &rowPointer->name); };
        row->name.addMouseListener(this, false);
        addAndMakeVisible(row->name);

        row->value.setFont(laf.makeFont(norma::core::text::label));
        row->value.setJustificationType(juce::Justification::centred);
        row->value.setInterceptsMouseClicks(false, false);
        row->value.setBorderSize({});
        addAndMakeVisible(row->value);

        rows.push_back(std::move(row));
    }

    keyboardToggle.setButtonText("My keyboard's knobs turn these");
    keyboardToggle.setTooltip("The eight knobs of a Launchkey, or any that send controllers 21 to 28. They follow the selected track.");
    keyboardToggle.setToggleState(MidiLearnController::instance().areKeyboardKnobsOn(), juce::dontSendNotification);
    keyboardToggle.onClick = [this] { MidiLearnController::instance().setKeyboardKnobsOn(keyboardToggle.getToggleState()); };
    addAndMakeVisible(keyboardToggle);

    lookAndFeelChanged();
    refreshTrackList();
    startTimerHz(8);
}

void SmartControlsPanel::lookAndFeelChanged()
{
    if (&getLookAndFeel() != &laf)
        return; // it is on its way out, and so may the song be
    tracksLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(laf.theme().text_secondary));
    if (! rows.empty() && getSelectedTrack() != nullptr)
        refresh();
    repaint();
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

    if (getSelectedTrack() == nullptr) {
        g.setColour(NormaLookAndFeel::colour(theme.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::body));
        g.drawFittedText(kNoTrackText, getLocalBounds().reduced(panePx(norma::core::space::s12)).withTrimmedTop(panePx(norma::core::space::s48)),
                         juce::Justification::centredTop, 2);
        return;
    }

    if (dividerY < 0)
        return;
    g.setColour(NormaLookAndFeel::colour(theme.line_divider));
    g.fillRect(panePx(norma::core::space::s12), dividerY, getWidth() - 2 * panePx(norma::core::space::s12), panePx(norma::core::border::width));
}

void SmartControlsPanel::resized()
{
    auto area = getLocalBounds().reduced(panePx(norma::core::space::s12),
                                         panePx(norma::core::space::s12));

    auto chooserArea = area.removeFromTop(panePx(norma::core::size::controlMd));
    tracksLabel.setBounds(chooserArea.removeFromLeft(panePx(norma::core::space::s48)));
    chooserArea.removeFromLeft(panePx(norma::core::space::s4));
    trackChooser.setBounds(chooserArea);

    if (rows.empty())
        return;

    // Two rows of four, as on the keyboard. A narrow pane has two columns.
    const int columns = area.getWidth() >= panePx(norma::core::space::s48 * 6.0f) ? 4 : 2;
    const int lines = static_cast<int>(rows.size()) / columns;
    const int nameHeight = panePx(norma::core::size::controlSm);
    const int valueHeight = panePx(norma::core::space::s16);
    const int smallestKnob = panePx(norma::core::space::s32);
    int gap = panePx(norma::core::space::s16);
    int footer = gap * 2 + panePx(norma::core::size::controlMd);

    // With the mixer open below, the pane is low: the space between the parts goes first.
    const bool isLow = area.getHeight() < gap + lines * (nameHeight + smallestKnob + valueHeight + gap) + footer;
    if (isLow) {
        gap = panePx(norma::core::space::s4);
        footer = panePx(norma::core::size::controlMd);
    }
    area.removeFromTop(isLow ? panePx(norma::core::space::s8) : gap);
    const int roomForKnob = (area.getHeight() - footer) / lines - nameHeight - valueHeight - gap;
    const int knobSize = juce::jlimit(smallestKnob, panePx(norma::core::space::s48 * 1.25f), roomForKnob);
    const int columnWidth = area.getWidth() / columns;

    for (int line = 0; line < lines; ++line) {
        auto strip = area.removeFromTop(nameHeight + knobSize + valueHeight);
        area.removeFromTop(gap);
        for (int column = 0; column < columns; ++column) {
            auto& row = *rows[static_cast<std::size_t>(line * columns + column)];
            auto cell = strip.removeFromLeft(columnWidth);
            row.name.setBounds(cell.removeFromTop(nameHeight).reduced(panePx(norma::core::space::s2), 0));
            row.value.setBounds(cell.removeFromBottom(valueHeight));
            row.knob.setBounds(cell.withSizeKeepingCentre(knobSize, knobSize));
        }
    }

    dividerY = isLow ? -1 : area.getY();
    if (! isLow)
        area.removeFromTop(panePx(norma::core::space::s12));
    keyboardLineFits = area.getHeight() >= panePx(norma::core::size::controlMd);
    keyboardToggle.setBounds(area.removeFromTop(panePx(norma::core::size::controlMd)));
    keyboardToggle.setVisible(keyboardLineFits && getSelectedTrack() != nullptr);
}

void SmartControlsPanel::mouseDown(const juce::MouseEvent& event)
{
    if (! event.mods.isPopupMenu())
        return;
    for (auto& row : rows)
        if (event.eventComponent == &row->knob || event.eventComponent == &row->name)
            openMacroMenu(*row, &row->name);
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
    const auto macros = track != nullptr ? SmartControls::readMacros(*track) : std::vector<SmartControlMacro>();

    for (std::size_t i = 0; i < rows.size(); ++i) {
        auto& row = *rows[i];
        for (auto* part : std::initializer_list<juce::Component*> { &row.knob, &row.name, &row.value })
            part->setVisible(track != nullptr);
        if (i < macros.size())
            updateRow(row, macros[i]);
    }
    keyboardToggle.setVisible(track != nullptr && keyboardLineFits);
    noteWhatIsShown();
}

void SmartControlsPanel::noteWhatIsShown()
{
    // The panel itself only paints its background and the no-track message; its rows are
    // child components that repaint themselves when their text changes. So a timer tick
    // whose state hash is unchanged asks for nothing (P4 finding U-14).
    std::uint64_t signature = 1469598103934665603ull;
    mixTextSignature(signature, selectedTrackId);
    for (const auto& row : rows) {
        mixTextSignature(signature, row->name.getButtonText());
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

void SmartControlsPanel::updateRow(MacroRow& row, const SmartControlMacro& macro)
{
    const bool turning = gestureActive || row.knob.isMouseButtonDown();
    row.macro = macro;

    const bool dimmed = macro.off || macro.unused;
    if (static_cast<bool>(row.name.getProperties()["dimmed"]) != dimmed) {
        row.name.getProperties().set("dimmed", dimmed);
        row.name.repaint();
        row.knob.getProperties().set("off", dimmed);
        row.knob.repaint();
    }
    row.name.setButtonText(macro.name);
    row.value.setText(macro.unused ? juce::String("Nothing yet") : macro.text, juce::dontSendNotification);
    row.value.setColour(juce::Label::textColourId,
                        NormaLookAndFeel::colour(dimmed ? laf.theme().text_tertiary : laf.theme().text_secondary));

    const auto help = describe(macro, macro.usualName);
    row.knob.setTooltip(help);
    row.name.setTooltip(help);
    row.knob.setTitle(macro.name);
    row.knob.setEnabled(! macro.unused);

    if (! turning) {
        const juce::ScopedValueSetter<bool> quiet(updating, true);
        row.knob.setRange(macro.centred ? -1.0 : 0.0, 1.0, 0.0);
        row.knob.setDoubleClickReturnValue(true, toKnob(macro, macro.neutral));
        row.knob.setValue(toKnob(macro, macro.value), juce::dontSendNotification);
    }
}

void SmartControlsPanel::commitKnob(MacroRow& row)
{
    auto* track = getSelectedTrack();
    if (track == nullptr || edit == nullptr)
        return;

    const float value = fromKnob(row.macro, row.knob.getValue());
    const bool turned = gestureActive ? SmartControls::turn(*edit, *track, row.index, value)
                                      : SmartControls::applyMacroOnce(*edit, *track, row.index, value, {});
    if (! turned && onStatus)
        onStatus("This track can't take another effect.");

    updateRow(row, SmartControls::readMacro(*track, row.index));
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

    SmartControls::applyMacroOnce(*edit, *track, index, value, {});
    refresh();
}

juce::Button* SmartControlsPanel::getMacroButtonForTest(int index) const
{
    return &rows[static_cast<std::size_t>(juce::jlimit(1, SmartControls::kMacroCount, index) - 1)]->name;
}

void SmartControlsPanel::openMacroMenu(MacroRow& row, juce::Component* anchor)
{
    auto* track = getSelectedTrack();
    if (track == nullptr || edit == nullptr)
        return;

    const auto macro = SmartControls::readMacro(*track, row.index);
    const auto params = AutomationController::collectParameters(*track);

    // One submenu for each effect, because an instrument can have hundreds of settings.
    const auto* automatic = macro.mappings.empty()
                                ? automatic_knobs::forTrack(*track)[static_cast<std::size_t>(row.index - 1)].parameter : nullptr;
    juce::PopupMenu paramMenu;
    std::vector<std::pair<juce::String, juce::PopupMenu>> groups;
    std::vector<bool> groupTicked;
    for (int i = 0; i < static_cast<int>(params.size()); ++i) {
        const auto& ref = params[static_cast<std::size_t>(i)];
        if (ref.parameter == nullptr)
            continue;

        const juce::String pId = ref.parameter->paramID;
        const juce::String plId = ref.key.containsChar(':')
                                      ? ref.key.upToFirstOccurrenceOf(":", false, false)
                                      : juce::String();
        bool alreadyMapped = ref.parameter.get() == automatic;
        for (const auto& m : macro.mappings) {
            if (m.parameterId == pId && (m.pluginId.isEmpty() || m.pluginId == plId)) {
                alreadyMapped = true;
                break;
            }
        }

        const auto owner = ref.ownerName.isNotEmpty() ? ref.ownerName : juce::String("Track");
        auto group = std::find_if(groups.begin(), groups.end(), [&owner](const auto& entry) { return entry.first == owner; });
        if (group == groups.end()) {
            groups.emplace_back(owner, juce::PopupMenu());
            groupTicked.push_back(false);
            group = std::prev(groups.end());
        }
        group->second.addItem(1000 + i, ref.name, true, alreadyMapped);
        const auto position = static_cast<std::size_t>(std::distance(groups.begin(), group));
        groupTicked[position] = groupTicked[position] || alreadyMapped;
    }
    for (std::size_t i = 0; i < groups.size(); ++i)
        paramMenu.addSubMenu(groups[i].first, groups[i].second, true, nullptr, groupTicked[i]);
    if (params.empty())
        paramMenu.addItem(999, "Nothing to choose here", false, false);

    juce::PopupMenu menu;
    menu.addSubMenu("Turns", paramMenu);
    menu.addItem(2, "Turn the Other Way", ! macro.mappings.empty());
    menu.addItem(4, "Back to the Usual", macro.customised);
    menu.addSeparator();
    menu.addItem(1, "Rename...");
    menu.addItem(3, "Use a Knob on My Keyboard");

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
                    panel.onStatus("Turn a knob on your keyboard now, and it will turn "
                                   + SmartControls::readMacro(*targetTrack, macroIndex).name + " on this track.");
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
    renameEditor->setText(row.name.getButtonText(), juce::dontSendNotification);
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
