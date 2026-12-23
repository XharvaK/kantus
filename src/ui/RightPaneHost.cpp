#include "ui/RightPaneHost.h"

#include "engine/ControllerValue.h"
#include "engine/PerfUiCounters.h"

#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/TempoMapController.h"
#include "engine/UndoScope.h"
#include "ui/KantusIcons.h"
#include "ui/ListEditorModel.h"
#include "ui/NotesPaneComponent.h"
#include "ui/SmartControlsPanel.h"
#include "ui/tokens/norma_core.hpp"

#include <algorithm>
#include <bit>
#include <cmath>

namespace kantus {

namespace {

const juce::Identifier kRightPaneNode { "KANTUS_RIGHT_PANE" };
const juce::Identifier kRightPaneActiveProp { "active" };
const juce::Identifier kRightPaneWidthProp { "width" };

int panePx(float value)
{
    return static_cast<int>(std::lround(value));
}

// The list splitter is the pane's left edge: a 24 px hit zone (Norma minimum target). Content starts after it.
constexpr float kSplitterZone = norma::core::space::s24;
const int kSplitterKeyStep = panePx(norma::core::space::s8); // One space token per Up or Down press, in pixels.
// Smallest width a list column can be dragged to, in pixels.
constexpr int kListColumnMinWidth = 30;

juce::String paneToString(RightPaneHost::Pane pane)
{
    switch (pane) {
        case RightPaneHost::Pane::lists: return "lists";
        case RightPaneHost::Pane::notes: return "notes";
        case RightPaneHost::Pane::files: return "files";
        case RightPaneHost::Pane::composer: return "composer";
        case RightPaneHost::Pane::smartControls: return "smartControls";
        case RightPaneHost::Pane::none: break;
    }
    return "none";
}

RightPaneHost::Pane paneFromString(const juce::String& text)
{
    if (text == "lists")
        return RightPaneHost::Pane::lists;
    if (text == "notes")
        return RightPaneHost::Pane::notes;
    if (text == "files")
        return RightPaneHost::Pane::files;
    if (text == "composer")
        return RightPaneHost::Pane::composer;
    if (text == "smartControls")
        return RightPaneHost::Pane::smartControls;
    return RightPaneHost::Pane::none;
}

/** Keeps both ends of a long name visible, as lists do for track and region names. */
juce::String middleEllipsis(const juce::Font& font, const juce::String& text, int maxWidth)
{
    if (text.isEmpty() || maxWidth <= 0)
        return {};

    if (juce::GlyphArrangement::getStringWidth(font, text) <= static_cast<float>(maxWidth))
        return text;

    const juce::String ellipsis = juce::String::charToString(static_cast<juce::juce_wchar>(0x2026));
    const int length = text.length();

    if (length <= 1)
        return ellipsis;

    auto build = [&text, &ellipsis, length](int keep) {
        const int head = (keep + 1) / 2;
        const int tail = keep - head;
        return text.substring(0, head) + ellipsis + text.substring(length - tail);
    };

    int low = 1;
    int high = length - 1;
    int best = 0;

    while (low <= high) {
        const int keep = (low + high) / 2;

        if (juce::GlyphArrangement::getStringWidth(font, build(keep)) <= static_cast<float>(maxWidth)) {
            best = keep;
            low = keep + 1;
        } else {
            high = keep - 1;
        }
    }

    return best > 0 ? build(best) : ellipsis;
}

constexpr const char* kLockedPositionText = "The first one always stays at bar 1. Change its value instead.";
constexpr const char* kNoLongerText = "That event is gone.";

/** The Position cell of a row kind; the primary value cell is what Return edits. */
int positionCellOf(ListEditorRow::Kind kind)
{
    switch (kind) {
        case ListEditorRow::Kind::marker: return 2;
        case ListEditorRow::Kind::region: return 0;
        default: return 1;
    }
}

int primaryCellOf(ListEditorRow::Kind kind)
{
    switch (kind) {
        case ListEditorRow::Kind::note: return 4;
        case ListEditorRow::Kind::controller: return 5;
        case ListEditorRow::Kind::marker: return 1;
        case ListEditorRow::Kind::tempo:
        case ListEditorRow::Kind::signature: return 2;
        case ListEditorRow::Kind::region: break;
    }

    return 0;
}

/** The first tempo and signature sit at bar 1, so their position is locked. */
bool isLockedRow(const ListEditorRow& row)
{
    return (row.kind == ListEditorRow::Kind::tempo || row.kind == ListEditorRow::Kind::signature)
           && row.index == 0;
}

/** Keeps the current start when a typed one is within a few thousandths of a beat, so OK on the same text moves nothing. */
double keepIfClose(double current, double typed)
{
    return std::abs(typed - current) < 5.0e-3 ? current : typed;
}

/** A whole number in [low, high], with no sign and no decimal point. */
bool parseWholeNumber(const juce::String& text, int low, int high, int& value)
{
    const auto trimmed = text.trim();
    const bool negative = low < 0 && trimmed.startsWithChar('-');
    const auto digits = negative ? trimmed.substring(1).trim() : trimmed;

    if (!ListEditorModel::isPlainNumber(digits) || digits.containsChar('.'))
        return false;

    const double number = (negative ? -1.0 : 1.0) * digits.getDoubleValue();

    if (number < static_cast<double>(low) || number > static_cast<double>(high))
        return false;

    value = static_cast<int>(number);
    return true;
}

/** A pitch typed as a note name, with Logic's C3 = 60 convention. Card 7.5 adds the shared
    note-name helper; unify this local parser with it when that lands. */
bool parseNoteNameToPitch(const juce::String& text, int& pitch)
{
    const auto trimmed = text.trim();

    if (trimmed.length() < 2)
        return false;

    int pitchClass = -1;

    switch (juce::CharacterFunctions::toUpperCase(trimmed[0])) {
        case 'C': pitchClass = 0; break;
        case 'D': pitchClass = 2; break;
        case 'E': pitchClass = 4; break;
        case 'F': pitchClass = 5; break;
        case 'G': pitchClass = 7; break;
        case 'A': pitchClass = 9; break;
        case 'B': pitchClass = 11; break;
        default: return false;
    }

    int index = 1;
    int octaveAdjust = 0;

    if (index < trimmed.length() && (trimmed[index] == '#' || trimmed[index] == 'b')) {
        if (trimmed[index] == '#') {
            if (++pitchClass > 11) {
                pitchClass = 0;
                ++octaveAdjust;
            }
        } else if (--pitchClass < 0) {
            pitchClass = 11;
            --octaveAdjust;
        }

        ++index;
    }

    // An optional minus reaches C-2, which is MIDI 0; the final range check bounds the rest.
    bool negative = false;

    if (index < trimmed.length() && trimmed[index] == '-') {
        negative = true;
        ++index;
    }

    if (index >= trimmed.length())
        return false;

    int octave = 0;

    for (; index < trimmed.length(); ++index) {
        const auto digit = trimmed[index];

        if (digit < '0' || digit > '9' || octave > 99)
            return false;

        octave = octave * 10 + static_cast<int>(digit - '0');
    }

    if (negative)
        octave = -octave;

    const int note = (octave + octaveAdjust + 2) * 12 + pitchClass;

    if (note < 0 || note > 127)
        return false;

    pitch = note;
    return true;
}

/** A whole number 0 to 127, or a note name such as C3, F#4 or Bb2. */
bool parsePitchText(const juce::String& text, int& pitch)
{
    return parseWholeNumber(text, 0, 127, pitch) || parseNoteNameToPitch(text, pitch);
}

/** Header drawing in Norma colours, with a chevron as the sort mark. */
class ListHeaderLookAndFeel final : public juce::LookAndFeel_V4 {
public:
    explicit ListHeaderLookAndFeel(NormaLookAndFeel& normaLook)
        : laf(normaLook)
    {
    }

    // The header strip itself is drawn by Norma, so it follows the appearance like every other table.
    void drawTableHeaderBackground(juce::Graphics& g, juce::TableHeaderComponent& header) override
    {
        laf.drawTableHeaderBackground(g, header);
    }

    void drawTableHeaderColumn(juce::Graphics& g, juce::TableHeaderComponent&, const juce::String& columnName,
                               int, int width, int height, bool isMouseOver, bool isMouseDown,
                               int columnFlags) override
    {
        const auto& theme = laf.theme();
        const auto highlight = NormaLookAndFeel::colour(theme.state_selected);

        if (isMouseDown)
            g.fillAll(highlight);
        else if (isMouseOver)
            g.fillAll(highlight.withMultipliedAlpha(0.625f));

        auto area = juce::Rectangle<int>(0, 0, width, height).reduced(panePx(norma::core::space::s4), 0);

        // The chevron points up for an ascending column and down for a descending one.
        if ((columnFlags & (juce::TableHeaderComponent::sortedForwards | juce::TableHeaderComponent::sortedBackwards)) != 0) {
            const auto box = area.removeFromRight(panePx(norma::core::space::s16)).toFloat();
            const auto bounds = box.withSizeKeepingCentre(norma::core::space::s8, norma::core::space::s8);
            auto chevron = makeKantusIconPath(KantusIcon::chevronDown, bounds);

            if ((columnFlags & juce::TableHeaderComponent::sortedForwards) != 0)
                chevron.applyTransform(juce::AffineTransform::rotation(juce::MathConstants<float>::pi,
                                                                       bounds.getCentreX(),
                                                                       bounds.getCentreY()));

            g.setColour(NormaLookAndFeel::colour(theme.text_primary));
            g.strokePath(chevron, juce::PathStrokeType(norma::core::border::width,
                                                       juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
        }

        g.setColour(NormaLookAndFeel::colour(theme.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawFittedText(columnName, area, juce::Justification::centredLeft, 1);
    }

private:
    NormaLookAndFeel& laf;
};


} // namespace

RightPaneHost::State RightPaneHost::StateStore::read(te::Edit& edit)
{
    State state;
    const auto tree = edit.state.getChildWithName(kRightPaneNode);
    if (tree.isValid()) {
        state.active = paneFromString(tree.getProperty(kRightPaneActiveProp).toString());
        state.width = juce::jlimit(State::minWidthFor(state.active), State::kMaxWidth,
                                   static_cast<int>(tree.getProperty(kRightPaneWidthProp, State::kDefaultWidth)));
    }
    return state;
}

void RightPaneHost::StateStore::write(te::Edit& edit, const State& state)
{
    auto tree = edit.state.getChildWithName(kRightPaneNode);
    if (!tree.isValid()) {
        tree = juce::ValueTree(kRightPaneNode);
        edit.state.addChild(tree, -1, nullptr);
    }

    tree.setProperty(kRightPaneActiveProp, paneToString(state.active), nullptr);
    tree.setProperty(kRightPaneWidthProp,
                     juce::jlimit(State::minWidthFor(state.active), State::kMaxWidth, state.width),
                     nullptr);
}

RightPaneHost::State RightPaneHost::StateStore::open(te::Edit& edit, Pane pane, int width)
{
    State state = read(edit);
    state.active = pane;
    if (width > 0)
        state.width = width;
    state.width = juce::jlimit(State::minWidthFor(pane), State::kMaxWidth, state.width);
    write(edit, state);
    return state;
}

RightPaneHost::State RightPaneHost::StateStore::close(te::Edit& edit)
{
    State state = read(edit);
    state.active = Pane::none;
    write(edit, state);
    return state;
}

RightPaneHost::State RightPaneHost::StateStore::setWidth(te::Edit& edit, int width)
{
    State state = read(edit);
    state.width = juce::jlimit(State::minWidthFor(state.active), State::kMaxWidth, width);
    write(edit, state);
    return state;
}

juce::var RightPaneHost::StateStore::toJson(const te::Edit& edit)
{
    const auto tree = edit.state.getChildWithName(kRightPaneNode);
    auto obj = std::make_unique<juce::DynamicObject>();
    obj->setProperty("active", tree.isValid() ? tree.getProperty(kRightPaneActiveProp).toString() : "none");
    obj->setProperty("width", tree.isValid()
                                 ? static_cast<int>(tree.getProperty(kRightPaneWidthProp, State::kDefaultWidth))
                                 : State::kDefaultWidth);
    return juce::var(obj.release());
}

//==============================================================================
class RightPaneHost::ListEditors final : public juce::Component,
                                         private juce::TableListBoxModel,
                                         private juce::Timer {
public:
    ListEditors(RightPaneHost& ownerToUse,
                te::Edit& editToUse,
                ProjectController& controller,
                NormaLookAndFeel& lookAndFeel)
        : owner(ownerToUse)
        , edit(&editToUse)
        , projectController(&controller)
        , laf(lookAndFeel)
        , headerLook(lookAndFeel)
    {
        for (auto* button : { &eventTab, &markerTab, &tempoTab, &signatureTab }) {
            button->setClickingTogglesState(false);
            addAndMakeVisible(button);
        }
        eventTab.setConnectedEdges(juce::Button::ConnectedOnRight);
        markerTab.setConnectedEdges(juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
        tempoTab.setConnectedEdges(juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
        signatureTab.setConnectedEdges(juce::Button::ConnectedOnLeft);

        eventTab.onClick = [this] { selectTab(Tab::events); };
        markerTab.onClick = [this] { selectTab(Tab::markers); };
        tempoTab.onClick = [this] { selectTab(Tab::tempo); };
        signatureTab.onClick = [this] { selectTab(Tab::signature); };

        levelButton.setTooltip("Regions shows the whole song. Events shows the selected MIDI region.");
        levelButton.onClick = [this] {
            setEventLevel(eventLevel == ListEditorModel::EventLevel::regions
                              ? ListEditorModel::EventLevel::events
                              : ListEditorModel::EventLevel::regions);
        };
        addAndMakeVisible(levelButton);

        filterBox.addItem("All events", 1);
        filterBox.addItem("Notes", 2);
        filterBox.addItem("Controllers", 3);
        filterBox.setSelectedId(1, juce::dontSendNotification);
        filterBox.onChange = [this] {
            switch (filterBox.getSelectedId()) {
                case 2: eventFilter = ListEditorModel::EventFilter::notes; break;
                case 3: eventFilter = ListEditorModel::EventFilter::controllers; break;
                default: eventFilter = ListEditorModel::EventFilter::all; break;
            }
            refresh();
        };
        addAndMakeVisible(filterBox);

        table.setModel(this);
        table.setRowHeight(px(norma::core::space::s24));
        table.setHeaderHeight(px(norma::core::space::s24));
        table.setMultipleSelectionEnabled(false);
        table.setOutlineThickness(0);
        table.getHeader().setLookAndFeel(&headerLook);
        addAndMakeVisible(table);

        titleLabel.setText("Event lists", juce::dontSendNotification);
        titleLabel.setJustificationType(juce::Justification::centredLeft);
        titleLabel.setFont(laf.makeFont(norma::core::text::label));
        titleLabel.setVisible(false);
        addChildComponent(titleLabel);

        cellEditor.setFont(laf.makeFont(norma::core::text::label));
        cellEditor.onFocusLost = [this] { commitCellEdit(); };
        cellEditor.onKeyPress = [this](const juce::KeyPress& key) { return handleCellKey(key); };
        addChildComponent(cellEditor);

        deleteButton.setButtonText("Delete");
        addButton.setTooltip("Add at the playhead");
        deleteButton.setTooltip("Delete the selected row");
        addButton.onClick = [this] { addRow(); };
        deleteButton.onClick = [this] { deleteRow(table.getSelectedRow()); };
        addButton.setWantsKeyboardFocus(true);
        deleteButton.setWantsKeyboardFocus(true);
        addAndMakeVisible(addButton);
        addAndMakeVisible(deleteButton);

        selectTab(Tab::events);
        startTimerHz(4);
        applyThemeColours();
    }

    void lookAndFeelChanged() override
    {
        applyThemeColours();
        repaint();
    }

    void applyThemeColours()
    {
        const auto& theme = laf.theme();

        for (auto* button : { &eventTab, &markerTab, &tempoTab, &signatureTab }) {
            button->setColour(juce::TextButton::buttonColourId,
                              NormaLookAndFeel::colour(theme.surface_raised));
            button->setColour(juce::TextButton::textColourOffId,
                              NormaLookAndFeel::colour(theme.text_secondary));
            button->setColour(juce::TextButton::buttonOnColourId,
                              NormaLookAndFeel::colour(theme.accent_fill));
            button->setColour(juce::TextButton::textColourOnId,
                              NormaLookAndFeel::colour(theme.accent_onFill));
        }

        table.setColour(juce::TableListBox::backgroundColourId,
                        NormaLookAndFeel::colour(theme.surface_base));
        table.setColour(juce::TableListBox::outlineColourId,
                        NormaLookAndFeel::colour(theme.line_divider));
        table.getHeader().setColour(juce::TableHeaderComponent::backgroundColourId,
                                    NormaLookAndFeel::colour(theme.surface_chrome));
        table.getHeader().setColour(juce::TableHeaderComponent::textColourId,
                                    NormaLookAndFeel::colour(theme.text_secondary));
        table.getHeader().setColour(juce::TableHeaderComponent::outlineColourId,
                                    NormaLookAndFeel::colour(theme.line_divider));
        table.getHeader().setColour(juce::TableHeaderComponent::highlightColourId,
                                    NormaLookAndFeel::colour(theme.state_selected));

        titleLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_tertiary));
        cellEditor.setColour(juce::TextEditor::backgroundColourId,
                             NormaLookAndFeel::colour(theme.surface_sunken));
        cellEditor.setColour(juce::TextEditor::textColourId, NormaLookAndFeel::colour(theme.text_primary));
        cellEditor.setColour(juce::TextEditor::highlightColourId, NormaLookAndFeel::colour(theme.accent_fill));
        cellEditor.setColour(juce::TextEditor::highlightedTextColourId,
                             NormaLookAndFeel::colour(theme.accent_onFill));
        applyCellEditorOutline();
    }

    void setEdit(te::Edit& newEdit)
    {
        if (cellEditing)
            closeCellEditor();

        edit = &newEdit;
        drilledClipId = {};
        lastMidiClipId = {};
        refresh();
    }

    void selectTabIndex(int index)
    {
        if (index < 0 || index > 3)
            return;

        selectTab(static_cast<Tab>(index));
    }

    void showClipEvents(te::EditItemID clipId)
    {
        drilledClipId = clipId;
        setEventLevel(ListEditorModel::EventLevel::events);
    }

    void showRegionsLevel()
    {
        setEventLevel(ListEditorModel::EventLevel::regions);
    }

    /** A cheap fingerprint of what the rows are built from: the clip, its sequence children and
        the undo action being edited. When it matches, the timer skips buildRows entirely. */
    struct RowsGuard {
        te::EditItemID clipId;
        int undoActions = -1;
        int sequenceChildren = -1;
        std::uint64_t sequenceHash = 0;
        std::uint64_t documentRevision = 0;

        bool operator== (const RowsGuard& other) const noexcept
        {
            return clipId == other.clipId && undoActions == other.undoActions
                   && sequenceChildren == other.sequenceChildren
                   && sequenceHash == other.sequenceHash
                   && documentRevision == other.documentRevision;
        }
    };

    /** Allocation-free revision of what the table draws from a sequence tree. */
    static std::uint64_t sequenceStateHash(const juce::ValueTree& sequence)
    {
        std::uint64_t hash = 1469598103934665603ull;
        if (! sequence.isValid())
            return hash;

        auto mix = [&hash](std::uint64_t value) {
            hash ^= value;
            hash *= 1099511628211ull;
        };

        for (int i = 0; i < sequence.getNumChildren(); ++i) {
            const auto child = sequence.getChild(i);

            if (child.hasType(te::IDs::NOTE)) {
                mix(1);
                mix(static_cast<std::uint64_t>(static_cast<std::int64_t>(
                    static_cast<int>(child.getProperty(te::IDs::p, 0)))));
                mix(std::bit_cast<std::uint64_t>(
                    static_cast<double>(child.getProperty(te::IDs::b, 0.0))));
                mix(std::bit_cast<std::uint64_t>(
                    static_cast<double>(child.getProperty(te::IDs::l, 0.0))));
                mix(static_cast<std::uint64_t>(static_cast<std::int64_t>(
                    static_cast<int>(child.getProperty(te::IDs::v, 0)))));
                mix(static_cast<std::uint64_t>((bool) child.getProperty(te::IDs::m, false) ? 1u : 0u));
            } else if (child.hasType(te::IDs::CONTROL)) {
                mix(2);
                mix(static_cast<std::uint64_t>(static_cast<std::int64_t>(
                    static_cast<int>(child.getProperty(te::IDs::type, 0)))));
                mix(static_cast<std::uint64_t>(static_cast<std::int64_t>(
                    static_cast<int>(child.getProperty(te::IDs::val, 0)))));
                mix(std::bit_cast<std::uint64_t>(
                    static_cast<double>(child.getProperty(te::IDs::b, 0.0))));
                mix(static_cast<std::uint64_t>(static_cast<std::int64_t>(
                    static_cast<int>(child.getProperty(te::IDs::metadata, 0)))));
            } else {
                mix(child.hasType(te::IDs::SYSEX) ? 3u : 4u);
            }
        }

        return hash;
    }

    void refresh()
    {
        rebuildColumns();

        auto* midiClip = currentMidiClip();
        rows = buildRows();
        rowsGuard = makeRowsGuard();

        lastMidiClipId = midiClip != nullptr ? midiClip->itemID : te::EditItemID{};
        table.updateContent();
        table.repaint();
        updateButtons();
        updatePlayheadRow();
        repaint();
    }

    RowsGuard makeRowsGuard() const
    {
        RowsGuard guard;
        if (edit == nullptr)
            return guard;

        auto* midi = currentMidiClip();
        guard.clipId = midi != nullptr ? midi->itemID : te::EditItemID{};
        guard.undoActions = edit->getUndoManager().getNumActionsInCurrentTransaction();
        guard.sequenceChildren = midi != nullptr ? midi->getSequence().state.getNumChildren() : 0;
        guard.sequenceHash = midi != nullptr ? sequenceStateHash(midi->getSequence().state) : 0;
        guard.documentRevision = owner.documentRevision();
        return guard;
    }

    std::vector<ListEditorRow> buildRows()
    {
        ++buildRowsCalls;

        if (edit == nullptr)
            return {};

        ListEditorModel::Options options;
        options.tab = activeTab;
        options.level = eventLevel;
        options.filter = eventFilter;
        options.midiClip = currentMidiClip();

        auto built = ListEditorModel::build(*edit, options);
        ListEditorModel::sortRows(built, activeTab, eventLevel, sortColumnId, sortForwards);
        return built;
    }

    static bool sameRow(const ListEditorRow& x, const ListEditorRow& y)
    {
        return x.kind == y.kind && x.cells == y.cells
               && std::abs(x.startBeat - y.startBeat) <= 1.0e-6
               && std::abs(x.endBeat - y.endBeat) <= 1.0e-6
               && x.index == y.index && x.markerId == y.markerId
               && x.note == y.note && x.controller == y.controller
               && x.clipId == y.clipId;
    }

    static bool sameRows(const std::vector<ListEditorRow>& a,
                         const std::vector<ListEditorRow>& b)
    {
        if (a.size() != b.size())
            return false;

        for (std::size_t i = 0; i < a.size(); ++i)
            if (!sameRow(a[i], b[i]))
                return false;

        return true;
    }

    void paint(juce::Graphics& g) override
    {
        const auto& theme = laf.theme();
        g.fillAll(NormaLookAndFeel::colour(theme.surface_chrome));
        if (!table.getBounds().isEmpty()) {
            g.setColour(NormaLookAndFeel::colour(theme.line_divider));
            g.drawRect(table.getBounds(), px(norma::core::border::width));
        }
    }

    void paintOverChildren(juce::Graphics& g) override
    {
        if (!rows.empty())
            return;

        juce::String message;

        if (activeTab == Tab::events) {
            if (eventLevel == ListEditorModel::EventLevel::events && currentMidiClip() == nullptr)
                message = "Select a MIDI region to see its notes here.";
            else if (eventLevel == ListEditorModel::EventLevel::regions)
                message = "No regions yet.";
        } else if (activeTab == Tab::markers) {
            message = "No sections or markers yet. + adds a marker at the playhead.";
        }

        if (message.isEmpty())
            return;

        g.setColour(NormaLookAndFeel::colour(laf.theme().text_secondary));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawFittedText(message,
                         table.getBounds().withTrimmedTop(table.getHeaderHeight()).reduced(
                             px(norma::core::space::s16)),
                         juce::Justification::centred, 3);
    }

    void resized() override
    {
        auto area = getLocalBounds();
        const int gap4 = px(norma::core::space::s4);
        const int gap8 = px(norma::core::space::s8);

        auto tabs = area.removeFromTop(px(norma::core::size::controlMd));
        const int tabWidth = std::max(1, tabs.getWidth() / 4);
        eventTab.setBounds(tabs.removeFromLeft(tabWidth));
        markerTab.setBounds(tabs.removeFromLeft(tabWidth));
        tempoTab.setBounds(tabs.removeFromLeft(tabWidth));
        signatureTab.setBounds(tabs);

        area.removeFromTop(gap8);
        auto toolbar = area.removeFromTop(px(norma::core::size::controlSm));
        deleteButton.setBounds(toolbar.removeFromRight(px(norma::core::space::s48 + norma::core::space::s8)));
        toolbar.removeFromRight(gap4);
        addButton.setBounds(toolbar.removeFromRight(px(norma::core::space::s32)));

        if (activeTab == Tab::events) {
            toolbar.removeFromRight(gap8);
            levelButton.setBounds(toolbar.removeFromLeft(px(norma::core::space::s48 + norma::core::space::s16)));
            if (eventLevel == ListEditorModel::EventLevel::events) {
                toolbar.removeFromLeft(gap4);
                filterBox.setBounds(toolbar);
            }
        }

        area.removeFromTop(gap8);
        table.setBounds(area);
        if (table.getWidth() > 0)
            table.getHeader().resizeAllColumnsToFit(table.getWidth());

        if (cellEditing)
            cellEditor.setBounds(cellBoundsFor(cellRowNumber, cellColumn));
    }

    void visibilityChanged() override
    {
        if (isVisible())
            refresh();
        else if (cellEditing)
            closeCellEditor();
    }

    //==========================================================================
    int getNumRows() override { return static_cast<int>(rows.size()); }

    void paintRowBackground(juce::Graphics& g,
                            int rowNumber,
                            int width,
                            int height,
                            bool rowIsSelected) override
    {
        juce::ignoreUnused(width);

        if (rowIsSelected)
            g.fillAll(NormaLookAndFeel::colour(laf.theme().state_selected));
        else
            g.fillAll(NormaLookAndFeel::colour((rowNumber % 2) == 0 ? laf.theme().surface_base
                                                                    : laf.theme().surface_chrome));

        // Logic marks the event nearest the playhead; a bar reads as "this row",
        // where a rule under the header would read as a border.
        if (rowNumber == playheadRow) {
            g.setColour(NormaLookAndFeel::colour(laf.theme().accent_fill));
            g.fillRect(0, 0, panePx(norma::core::space::s2), height);
        }
    }

    void paintCell(juce::Graphics& g,
                   int rowNumber,
                   int columnId,
                   int width,
                   int height,
                   bool rowIsSelected) override
    {
        if (rowNumber < 0 || rowNumber >= static_cast<int>(rows.size()))
            return;

        const auto& row = rows[static_cast<std::size_t>(rowNumber)];
        const int cell = columnId - 1;

        if (cell < 0 || cell >= static_cast<int>(row.cells.size()))
            return;

        juce::ignoreUnused(rowIsSelected);

        const bool primary = isPrimaryColumn(row.kind, columnId);

        g.setColour(NormaLookAndFeel::colour(primary ? laf.theme().text_primary
                                                     : laf.theme().text_secondary));

        const auto font = laf.makeFont(norma::core::text::label);
        g.setFont(font);

        const int pad = px(norma::core::space::s4);
        const int textWidth = std::max(0, width - pad * 2);
        const auto cellText = row.cells[static_cast<std::size_t>(cell)];

        // Names keep both ends; identifiers such as "C2 (48)" keep their start.
        const bool nameCell = (row.kind == ListEditorRow::Kind::region && (columnId == 1 || columnId == 2))
                              || (row.kind == ListEditorRow::Kind::marker && columnId == 1)
                              || ((row.kind == ListEditorRow::Kind::note
                                   || row.kind == ListEditorRow::Kind::controller)
                                  && columnId == 2);

        if (nameCell) {
            g.drawText(middleEllipsis(font, cellText, textWidth),
                       pad, 0, textWidth, height, juce::Justification::centredLeft, false);
        } else {
            g.drawFittedText(cellText, pad, 0, textWidth, height,
                             juce::Justification::centredLeft, 1);
        }
    }

    void cellClicked(int rowNumber, int columnId, const juce::MouseEvent&) override
    {
        juce::ignoreUnused(columnId);

        if (rowNumber < 0 || rowNumber >= static_cast<int>(rows.size()))
            return;

        const auto& row = rows[static_cast<std::size_t>(rowNumber)];

        if (row.kind == ListEditorRow::Kind::marker
            || row.kind == ListEditorRow::Kind::tempo
            || row.kind == ListEditorRow::Kind::signature)
            movePlayhead(row.startBeat);
    }

    void cellDoubleClicked(int rowNumber, int columnId, const juce::MouseEvent&) override
    {
        if (rowNumber < 0 || rowNumber >= static_cast<int>(rows.size()))
            return;

        const auto row = rows[static_cast<std::size_t>(rowNumber)];

        if (row.kind == ListEditorRow::Kind::region) {
            drillIntoRegion(row);
            return;
        }

        beginCellEdit(rowNumber, columnId);
    }

    void sortOrderChanged(int newSortColumnId, bool isForwards) override
    {
        sortColumnId = newSortColumnId;
        sortForwards = isForwards;
        reloadRows();
    }

    // Test hooks: each one takes the same path as the keyboard or the mouse.
    bool beginCellEditForTest(int rowNumber, int columnId) { return beginCellEdit(rowNumber, columnId); }
    void setCellEditorTextForTest(const juce::String& text) { cellEditor.setText(text, false); }
    bool commitCellEditForTest() { return commitCellEdit(); }
    void cancelCellEditForTest() { cancelCellEdit(); }
    bool isCellEditorShowingForTest() const { return cellEditing; }
    bool buttonsWantKeyboardFocusForTest() const
    {
        // JUCE reports no keyboard focus for a disabled component, and Delete is disabled with
        // nothing selected, so read the flag with both buttons enabled and then restore them.
        auto& add = const_cast<juce::TextButton&>(addButton);
        auto& del = const_cast<juce::TextButton&>(deleteButton);
        const bool addEnabled = add.isEnabled();
        const bool deleteEnabled = del.isEnabled();
        add.setEnabled(true);
        del.setEnabled(true);
        const bool wants = add.getWantsKeyboardFocus() && del.getWantsKeyboardFocus();
        add.setEnabled(addEnabled);
        del.setEnabled(deleteEnabled);
        return wants;
    }
    juce::String getCellEditorTooltipForTest() { return cellEditor.getTooltip(); }

    void clickHeaderForTest(int columnId)
    {
        const bool forwards = columnId == sortColumnId ? !sortForwards : true;
        table.getHeader().setSortColumnId(columnId, forwards);
        sortOrderChanged(columnId, forwards);
    }

    juce::String getRowTextForTest(int rowNumber, int columnId) const
    {
        if (rowNumber < 0 || rowNumber >= static_cast<int>(rows.size()) || columnId < 1
            || columnId > static_cast<int>(rows[static_cast<std::size_t>(rowNumber)].cells.size()))
            return {};

        return rows[static_cast<std::size_t>(rowNumber)].cells[static_cast<std::size_t>(columnId - 1)];
    }

    void selectedRowsChanged(int lastRowSelected) override
    {
        juce::ignoreUnused(lastRowSelected);
        updateButtons();
    }

    void deleteKeyPressed(int lastRowSelected) override
    {
        deleteRow(lastRowSelected);
    }

    void returnKeyPressed(int lastRowSelected) override
    {
        if (lastRowSelected < 0 || lastRowSelected >= static_cast<int>(rows.size()))
            return;

        const auto row = rows[static_cast<std::size_t>(lastRowSelected)];

        if (row.kind == ListEditorRow::Kind::region) {
            drillIntoRegion(row);
            return;
        }

        beginCellEdit(lastRowSelected, primaryCellOf(row.kind));
    }

private:
    using Tab = ListEditorModel::Tab;

    static int px(float value) { return static_cast<int>(std::lround(value)); }

    bool isPrimaryColumn(ListEditorRow::Kind kind, int columnId) const
    {
        switch (kind) {
            case ListEditorRow::Kind::region: return columnId == 2;
            case ListEditorRow::Kind::note:
            case ListEditorRow::Kind::controller: return columnId == 2 || columnId == 4;
            case ListEditorRow::Kind::marker: return columnId == 1;
            case ListEditorRow::Kind::tempo:
            case ListEditorRow::Kind::signature: return columnId == 2;
        }

        return false;
    }

    void selectTab(Tab tab)
    {
        if (cellEditing)
            closeCellEditor();

        activeTab = tab;
        resetSortToPosition();

        eventTab.setToggleState(tab == Tab::events, juce::dontSendNotification);
        markerTab.setToggleState(tab == Tab::markers, juce::dontSendNotification);
        tempoTab.setToggleState(tab == Tab::tempo, juce::dontSendNotification);
        signatureTab.setToggleState(tab == Tab::signature, juce::dontSendNotification);

        updateToolbar();
        refresh();
        resized();
    }

    void setEventLevel(ListEditorModel::EventLevel level)
    {
        if (cellEditing)
            closeCellEditor();

        eventLevel = level;
        resetSortToPosition();

        if (level == ListEditorModel::EventLevel::regions)
            drilledClipId = {};

        updateToolbar();
        refresh();
        resized();
    }

    void updateToolbar()
    {
        levelButton.setVisible(activeTab == Tab::events);
        levelButton.setButtonText(eventLevel == ListEditorModel::EventLevel::regions
                                      ? "Regions"
                                      : "Events");
        filterBox.setVisible(activeTab == Tab::events
                             && eventLevel == ListEditorModel::EventLevel::events);
    }

    void rebuildColumns()
    {
        auto& header = table.getHeader();
        header.removeAllColumns();

        const auto titles = ListEditorModel::columnTitles(activeTab, eventLevel);
        const auto widths = ListEditorModel::columnWidths(activeTab, eventLevel);

        for (int i = 0; i < titles.size(); ++i)
            // Whether a row is a section or a marker reads best right after its name.
            header.addColumn(titles[i], i + 1, widths[i], kListColumnMinWidth, -1,
                             juce::TableHeaderComponent::defaultFlags,
                             activeTab == Tab::markers && titles[i] == "Kind" ? 1 : -1);

        // Removing the columns clears their sort marks, so put the view's sort back.
        header.setSortColumnId(sortColumnId, sortForwards);

        header.setStretchToFitActive(true);
        if (table.getWidth() > 0)
            header.resizeAllColumnsToFit(table.getWidth());
    }

    te::MidiClip* currentMidiClip() const
    {
        if (edit == nullptr)
            return nullptr;

        if (drilledClipId.isValid()) {
            if (auto* clip = te::findClipForID(*edit, drilledClipId)) {
                if (auto* midi = dynamic_cast<te::MidiClip*>(clip))
                    return midi;
            }
        }

        if (owner.getSelectedClips)
            if (auto* selected = ListEditorModel::findMidiClip(owner.getSelectedClips()))
                return selected;

        return owner.getShownNotes ? owner.getShownNotes() : nullptr;
    }

    void movePlayhead(double beat)
    {
        if (edit == nullptr)
            return;

        edit->getTransport().setPosition(
            edit->tempoSequence.toTime(te::BeatPosition::fromBeats(std::max(0.0, beat))));
    }

    /** Selects the row that a create just produced, so it is ready to edit. */
    void selectRow(ListEditorRow::Kind kind, double beat)
    {
        for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
            const auto& row = rows[static_cast<std::size_t>(i)];

            if (row.kind == kind && std::abs(row.startBeat - beat) < 1.0e-3) {
                table.selectRow(i);
                table.scrollToEnsureRowIsOnscreen(i);
                updateButtons();
                return;
            }
        }
    }

    int findPlayheadRow() const
    {
        if (edit == nullptr || rows.empty())
            return -1;

        const double beat = edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats();
        int best = -1;
        double bestDistance = 0.0;

        for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
            const double distance = std::abs(rows[static_cast<std::size_t>(i)].startBeat - beat);

            if (best < 0 || distance < bestDistance) {
                best = i;
                bestDistance = distance;
            }
        }

        return best;
    }

    void updatePlayheadRow()
    {
        const int next = findPlayheadRow();

        if (next == playheadRow)
            return;

        const int previous = playheadRow;
        playheadRow = next;

        if (previous >= 0)
            table.repaintRow(previous);

        if (playheadRow >= 0)
            table.repaintRow(playheadRow);
    }

    void updateButtons()
    {
        const int selected = table.getSelectedRow();
        const bool hasSelection = selected >= 0 && selected < static_cast<int>(rows.size());

        bool canAdd = false;
        bool canDelete = false;
        bool lockedFirstRow = false;
        juce::String addTooltip;
        juce::String addBlocked;

        switch (activeTab) {
            case Tab::events:
                if (eventLevel == ListEditorModel::EventLevel::events) {
                    canAdd = currentMidiClip() != nullptr;
                    canDelete = hasSelection;
                    addTooltip = eventFilter == ListEditorModel::EventFilter::controllers
                                     ? "Add a controller event at the playhead"
                                     : "Add a note at the playhead";
                    addBlocked = "Select a MIDI region first";
                } else {
                    addBlocked = "Select a MIDI region first";
                }
                break;
            case Tab::markers:
                canAdd = true;
                canDelete = hasSelection;
                addTooltip = "Add a marker at the playhead";
                break;
            case Tab::tempo:
                canAdd = true;
                canDelete = hasSelection && rows[static_cast<std::size_t>(selected)].index > 0;
                lockedFirstRow = hasSelection && rows[static_cast<std::size_t>(selected)].index == 0;
                addTooltip = "Add a tempo change at the playhead";
                break;
            case Tab::signature:
                canAdd = true;
                canDelete = hasSelection && rows[static_cast<std::size_t>(selected)].index > 0;
                lockedFirstRow = hasSelection && rows[static_cast<std::size_t>(selected)].index == 0;
                addTooltip = "Add a time signature at the playhead";
                break;
        }

        juce::String deleteTooltip = "Delete the selected row";

        switch (activeTab) {
            case Tab::events: deleteTooltip = "Delete the selected event"; break;
            case Tab::markers: deleteTooltip = "Delete the selected marker, or the name and edges of a section"; break;
            case Tab::tempo: deleteTooltip = "Delete the selected tempo change"; break;
            case Tab::signature: deleteTooltip = "Delete the selected time signature"; break;
        }

        addButton.setEnabled(canAdd);
        addButton.setTooltip(canAdd ? addTooltip
                                    : addBlocked.isNotEmpty() ? addBlocked : "Nothing to add here");

        const juce::String deleteBlocked = lockedFirstRow
                                               ? "The first one cannot be deleted."
                                               : "Select a row to delete it";

        deleteButton.setEnabled(canDelete);
        deleteButton.setTooltip(canDelete ? deleteTooltip : deleteBlocked);
    }

    void timerCallback() override
    {
        if (edit == nullptr || !isShowing())
            return;

        tickRows();
    }

    /** Runs one timer pass; also the headless test hook (plan 22 item E-10). */
public:
    int tickRows()
    {
        lastTimerRowsTouched = 0;

        auto* midi = currentMidiClip();
        const auto id = midi != nullptr ? midi->itemID : te::EditItemID{};

        if (id != lastMidiClipId) {
            lastMidiClipId = id;

            if (cellEditing)
                closeCellEditor();

            refresh();
            return lastTimerRowsTouched;
        }

        // A cheap guard first: when the clip, its sequence and the undo action are unchanged,
        // the rows cannot have changed, so skip the full build and compare (U3-26).
        if (rowsGuard == makeRowsGuard()) {
            auto& perf = perf_ui::rightPaneCounters();
            if (perf.enabled)
                ++perf.timerPasses;

            updatePlayheadRow();

            if (cellEditing)
                cellEditor.setBounds(cellBoundsFor(cellRowNumber, cellColumn));

            return 0;
        }

        // Undo, commands and the other views edit the same objects; follow them.
        auto fresh = buildRows();
        const bool changed = !sameRows(fresh, rows);
        rowsGuard = makeRowsGuard();

        if (changed) {
            // An open cell may point at a row that just changed or went away, so it closes.
            if (cellEditing)
                closeCellEditor();

            const int selected = table.getSelectedRow();
            auto& perf = perf_ui::rightPaneCounters();
            int changedRows = 0;

            if (fresh.size() == rows.size()) {
                // Same row count: replace only the rows whose cells changed and repaint just
                // those rows (plan 22 item E-10).
                for (std::size_t i = 0; i < fresh.size(); ++i) {
                    if (sameRow(fresh[i], rows[i]))
                        continue;

                    rows[i] = fresh[i];
                    table.repaintRow(static_cast<int>(i));
                    ++changedRows;
                }

                if (perf.enabled)
                    perf.rowsUpdatedInPlace += changedRows;
            } else {
                rows = std::move(fresh);
                table.updateContent();
                changedRows = static_cast<int>(rows.size());

                if (perf.enabled)
                    perf.rowsRebuilt += changedRows;
            }

            lastTimerRowsTouched = changedRows;

            if (selected >= 0 && selected < static_cast<int>(rows.size()))
                table.selectRow(selected, true);
            else if (selected >= 0)
                table.deselectAllRows();

            updateButtons();
        }

        auto& perf = perf_ui::rightPaneCounters();
        if (perf.enabled)
            ++perf.timerPasses;

        updatePlayheadRow();

        // The table scrolls under an open cell, so the editor follows it.
        if (cellEditing)
            cellEditor.setBounds(cellBoundsFor(cellRowNumber, cellColumn));

        if (changed)
            repaint();

        return lastTimerRowsTouched;
    }

    int getRowCountForTest() const { return static_cast<int>(rows.size()); }
    int getBuildRowsCountForTest() const { return buildRowsCalls; }

private:

    void drillIntoRegion(const ListEditorRow& row)
    {
        if (edit == nullptr || !row.clipId.isValid())
            return;

        auto* clip = te::findClipForID(*edit, row.clipId);

        if (dynamic_cast<te::MidiClip*>(clip) == nullptr)
            return;

        drilledClipId = row.clipId;
        setEventLevel(ListEditorModel::EventLevel::events);
    }

    //==========================================================================
    // In-cell editing, one field at a time. Return or a click away commits,
    // Escape cancels, and Tab moves to the next editable cell in the row.

    enum class CellOutcome { unchanged, applied, invalid };

    void notify(const juce::String& text)
    {
        if (owner.onNotice)
            owner.onNotice(text);
    }

    te::MidiClip* midiClipFor(const ListEditorRow& row) const
    {
        if (edit == nullptr)
            return nullptr;

        return dynamic_cast<te::MidiClip*>(te::findClipForID(*edit, row.clipId));
    }

    static bool ownsEvent(te::MidiClip& midi, const ListEditorRow& row)
    {
        if (row.kind == ListEditorRow::Kind::note)
            return row.note != nullptr && midi.getSequence().getNotes().contains(row.note);

        if (row.kind == ListEditorRow::Kind::controller)
            return row.controller != nullptr
                   && midi.getSequence().getControllerEvents().contains(row.controller);

        return false;
    }

    static CellOutcome outcomeFor(bool ok, const juce::String& message, juce::String& reason)
    {
        if (ok)
            return CellOutcome::applied;

        reason = message.isNotEmpty() ? message : juce::String("That change could not be made.");
        return CellOutcome::invalid;
    }

    /** The text a cell's field is prefilled with, which is also what "edited" is measured against. */
    juce::String originalCellText(const ListEditorRow& row, int columnId) const
    {
        if (columnId == positionCellOf(row.kind))
            return ListEditorModel::formatBarBeat(*edit, row.startBeat);

        switch (row.kind) {
            case ListEditorRow::Kind::note:
                if (row.note == nullptr)
                    return {};
                if (columnId == 4)
                    return juce::String(row.note->getNoteNumber());
                if (columnId == 5)
                    return juce::String(row.note->getVelocity());
                return ListEditorModel::formatLength(row.note->getLengthBeats().inBeats());
            case ListEditorRow::Kind::controller:
                if (row.controller == nullptr)
                    return {};
                return juce::String(controller_value::toShown(*row.controller));
            case ListEditorRow::Kind::marker:
                if (columnId == 1)
                    return row.cells[0];
                return ListEditorModel::formatLength(std::max(0.0, row.endBeat - row.startBeat));
            case ListEditorRow::Kind::tempo:
                return row.cells[1].upToFirstOccurrenceOf(" ", false, false);
            case ListEditorRow::Kind::signature:
                return row.cells[1];
            case ListEditorRow::Kind::region:
                break;
        }

        return {};
    }

    CellOutcome applyPosition(const ListEditorRow& row, const juce::String& text,
                              const juce::String& original, juce::String& reason)
    {
        if (!ListEditorModel::isEditedText(original, text))
            return CellOutcome::unchanged;

        if (isLockedRow(row)) {
            reason = kLockedPositionText;
            return CellOutcome::invalid;
        }

        double beat = 0.0;

        if (!ListEditorModel::parseBarBeat(*edit, text, beat)) {
            reason = "Type the position as bar.beat, for example 3.2 or 3.2.50.";
            return CellOutcome::invalid;
        }

        switch (row.kind) {
            case ListEditorRow::Kind::marker: {
                const auto result = MarkerController::move(*edit, row.markerId, beat);
                return outcomeFor(result.ok, result.message, reason);
            }
            case ListEditorRow::Kind::tempo: {
                TempoMapController map(*edit);
                const auto result = map.moveTempoPoint(row.index, beat);
                return outcomeFor(result.ok, result.message, reason);
            }
            case ListEditorRow::Kind::signature: {
                TempoMapController map(*edit);
                const auto result = map.moveSignaturePoint(row.index, beat);
                return outcomeFor(result.ok, result.message, reason);
            }
            case ListEditorRow::Kind::note:
            case ListEditorRow::Kind::controller:
                break;
            case ListEditorRow::Kind::region:
                return CellOutcome::unchanged;
        }

        auto* midi = midiClipFor(row);

        if (midi == nullptr || !ownsEvent(*midi, row)) {
            reason = kNoLongerText;
            return CellOutcome::invalid;
        }

        const double typedStart = ListEditorModel::clipLocalBeat(*edit, *midi, beat);
        auto& um = edit->getUndoManager();

        if (row.kind == ListEditorRow::Kind::note) {
            const double start = keepIfClose(row.note->getStartBeat().inBeats(), typedStart);
            undo::beginTransaction(*edit, "Edit MIDI Note");
            row.note->setStartAndLength(te::BeatPosition::fromBeats(start),
                                        row.note->getLengthBeats(), &um);
        } else {
            const double start = keepIfClose(row.controller->getBeatPosition().inBeats(), typedStart);
            undo::beginTransaction(*edit, "Edit MIDI Controller");
            row.controller->setBeatPosition(te::BeatPosition::fromBeats(start), &um);
        }

        return CellOutcome::applied;
    }

    CellOutcome applyField(const ListEditorRow& row, int columnId, const juce::String& text,
                           const juce::String& original, juce::String& reason)
    {
        if (columnId == positionCellOf(row.kind))
            return applyPosition(row, text, original, reason);

        if (!ListEditorModel::isEditedText(original, text))
            return CellOutcome::unchanged;

        switch (row.kind) {
            case ListEditorRow::Kind::marker: {
                if (columnId == 1) {
                    if (text.trim().isEmpty()) {
                        reason = "Type a name.";
                        return CellOutcome::invalid;
                    }

                    const auto result = MarkerController::rename(*edit, row.markerId, text);
                    return outcomeFor(result.ok, result.message, reason);
                }

                if (!ListEditorModel::isPlainNumber(text)) {
                    reason = "Type a length in beats, 0 or more.";
                    return CellOutcome::invalid;
                }

                const auto result = MarkerController::resize(*edit, row.markerId,
                                                             text.trim().getDoubleValue());
                return outcomeFor(result.ok, result.message, reason);
            }

            case ListEditorRow::Kind::note: {
                auto* midi = midiClipFor(row);

                if (midi == nullptr || !ownsEvent(*midi, row)) {
                    reason = kNoLongerText;
                    return CellOutcome::invalid;
                }

                auto& um = edit->getUndoManager();

                if (columnId == 4) {
                    int pitch = 0;

                    if (!parsePitchText(text, pitch)) {
                        reason = "Type a note such as C3, or a number from 0 to 127.";
                        return CellOutcome::invalid;
                    }

                    undo::beginTransaction(*edit, "Edit MIDI Note");
                    row.note->setNoteNumber(pitch, &um);
                    return CellOutcome::applied;
                }

                if (columnId == 5) {
                    int velocity = 0;

                    if (!parseWholeNumber(text, 1, 127, velocity)) {
                        reason = "Type a number from 1 to 127.";
                        return CellOutcome::invalid;
                    }

                    undo::beginTransaction(*edit, "Edit MIDI Note");
                    row.note->setVelocity(velocity, &um);
                    return CellOutcome::applied;
                }

                if (!ListEditorModel::isPlainNumber(text) || text.trim().getDoubleValue() <= 0.0) {
                    reason = "Type a length in beats, more than 0.";
                    return CellOutcome::invalid;
                }

                undo::beginTransaction(*edit, "Edit MIDI Note");
                ListEditorModel::applyNoteLengthEdit(*row.note, original, text, um);
                return CellOutcome::applied;
            }

            case ListEditorRow::Kind::controller: {
                auto* midi = midiClipFor(row);

                if (midi == nullptr || !ownsEvent(*midi, row)) {
                    reason = kNoLongerText;
                    return CellOutcome::invalid;
                }

                int value = 0;

                const int type = row.controller->getType();
                const auto range = controller_value::rangeOf(type);

                if (!parseWholeNumber(text, range.lowest, range.highest, value)) {
                    reason = "Type a number from " + juce::String(range.lowest) + " to " + juce::String(range.highest) + ".";
                    return CellOutcome::invalid;
                }

                auto& um = edit->getUndoManager();
                undo::beginTransaction(*edit, "Edit MIDI Controller");
                row.controller->setControllerValue(controller_value::toEngine(type, value), &um);
                return CellOutcome::applied;
            }

            case ListEditorRow::Kind::tempo: {
                const double bpm = text.trim().getDoubleValue();

                if (!ListEditorModel::isPlainNumber(text) || !TempoMapController::isValidBpm(bpm)) {
                    reason = "Type a tempo from " + juce::String(TempoMapController::kMinBpm, 0)
                             + " to " + juce::String(TempoMapController::kMaxBpm, 0) + " BPM.";
                    return CellOutcome::invalid;
                }

                TempoMapController map(*edit);
                const auto result = map.setTempoAtIndex(row.index, bpm);
                return outcomeFor(result.ok, result.message, reason);
            }

            case ListEditorRow::Kind::signature: {
                const auto trimmed = text.trim();
                const int slash = trimmed.indexOfChar('/');
                int numerator = 0;
                int denominator = 0;

                const bool valid = slash > 0
                                   && parseWholeNumber(trimmed.substring(0, slash), 1, 999, numerator)
                                   && parseWholeNumber(trimmed.substring(slash + 1), 1, 999, denominator)
                                   && TempoMapController::isValidNumerator(numerator)
                                   && TempoMapController::isValidDenominator(denominator);

                if (!valid) {
                    reason = "Type a time signature such as 4/4 or 6/8.";
                    return CellOutcome::invalid;
                }

                TempoMapController map(*edit);
                const auto result = map.setSignatureAtIndex(row.index, numerator, denominator);
                return outcomeFor(result.ok, result.message, reason);
            }

            case ListEditorRow::Kind::region:
                break;
        }

        return CellOutcome::unchanged;
    }

    /** Opens the in-cell editor on one cell. Refused cells explain why, without an alert. */
    bool beginCellEdit(int rowNumber, int columnId)
    {
        if (edit == nullptr || rowNumber < 0 || rowNumber >= static_cast<int>(rows.size()))
            return false;

        // A refused value stays open until it is fixed or cancelled, so another cell does not replace it.
        if (cellEditing) {
            cellEditor.grabKeyboardFocus();
            return false;
        }

        const auto row = rows[static_cast<std::size_t>(rowNumber)];

        if (!ListEditorModel::editableColumns(row.kind).contains(columnId))
            return false;

        if (columnId == positionCellOf(row.kind) && isLockedRow(row)) {
            notify(kLockedPositionText);
            return false;
        }

        if (midiClipFor(row) == nullptr
            && (row.kind == ListEditorRow::Kind::note || row.kind == ListEditorRow::Kind::controller))
            return false;

        cellRow = row;
        cellRowNumber = rowNumber;
        cellColumn = columnId;
        cellOriginal = originalCellText(row, columnId);
        cellEditing = true;

        table.scrollToEnsureRowIsOnscreen(rowNumber);
        cellEditor.setText(cellOriginal, false);
        setCellError({});
        cellEditor.setBounds(cellBoundsFor(rowNumber, columnId));
        cellEditor.setVisible(true);
        cellEditor.grabKeyboardFocus();
        cellEditor.selectAll();
        return true;
    }

    /** Applies the open cell. Returns true when the editor closed; false while a refused value stays open. */
    bool commitCellEdit()
    {
        if (!cellEditing)
            return true;

        juce::String reason;
        const auto outcome = applyField(cellRow, cellColumn, cellEditor.getText(), cellOriginal, reason);

        if (outcome == CellOutcome::invalid) {
            setCellError(reason);
            return false;
        }

        closeCellEditor();

        if (outcome == CellOutcome::applied)
            refresh();

        return true;
    }

    void commitCellEditAndMove(int direction)
    {
        if (!cellEditing)
            return;

        const auto row = cellRow;
        const int column = cellColumn;

        if (!commitCellEdit())
            return;

        const auto columns = ListEditorModel::editableColumns(row.kind);
        const int next = columns.indexOf(column) + direction;

        if (next < 0 || next >= columns.size())
            return;

        const int rowNumber = findRowIndex(row);

        if (rowNumber >= 0)
            beginCellEdit(rowNumber, columns[next]);
    }

    void cancelCellEdit()
    {
        if (cellEditing)
            closeCellEditor();
    }

    void closeCellEditor()
    {
        cellEditing = false;
        cellEditor.setVisible(false);
        setCellError({});
        table.grabKeyboardFocus();
    }

    void setCellError(const juce::String& reason)
    {
        cellError = reason;
        applyCellEditorOutline();
        cellEditor.setTooltip(reason);
    }

    void applyCellEditorOutline()
    {
        const auto& theme = laf.theme();
        const bool failed = cellError.isNotEmpty();

        cellEditor.setColour(juce::TextEditor::outlineColourId,
                             NormaLookAndFeel::colour(failed ? theme.status_failed : theme.line_edge));
        cellEditor.setColour(juce::TextEditor::focusedOutlineColourId,
                             NormaLookAndFeel::colour(failed ? theme.status_failed : theme.line_ring));
    }

    bool handleCellKey(const juce::KeyPress& key)
    {
        if (key.isKeyCode(juce::KeyPress::returnKey)) {
            commitCellEdit();
            return true;
        }

        if (key.isKeyCode(juce::KeyPress::escapeKey)) {
            cancelCellEdit();
            return true;
        }

        if (key.isKeyCode(juce::KeyPress::tabKey)) {
            commitCellEditAndMove(key.getModifiers().isShiftDown() ? -1 : 1);
            return true;
        }

        return false;
    }

    juce::Rectangle<int> cellBoundsFor(int rowNumber, int columnId) const
    {
        return table.getCellPosition(columnId, rowNumber, true).translated(table.getX(), table.getY());
    }

    int findRowIndex(const ListEditorRow& target) const
    {
        for (int i = 0; i < static_cast<int>(rows.size()); ++i) {
            const auto& row = rows[static_cast<std::size_t>(i)];

            if (row.kind == target.kind && row.note == target.note && row.controller == target.controller
                && row.markerId == target.markerId && row.index == target.index
                && row.clipId == target.clipId)
                return i;
        }

        return -1;
    }

    /** Reloads the rows in the current view order and keeps the selected row selected. */
    void reloadRows()
    {
        const int selected = table.getSelectedRow();
        const bool hadSelection = selected >= 0 && selected < static_cast<int>(rows.size());
        const auto selectedRow = hadSelection ? rows[static_cast<std::size_t>(selected)] : ListEditorRow{};

        rows = buildRows();
        table.updateContent();

        if (hadSelection) {
            const int index = findRowIndex(selectedRow);

            if (index >= 0)
                table.selectRow(index, true);
            else
                table.deselectAllRows();
        }

        updateButtons();
        updatePlayheadRow();
        repaint();
    }

    void resetSortToPosition()
    {
        sortColumnId = ListEditorModel::positionColumnId(activeTab, eventLevel);
        sortForwards = true;
    }

    void addRow()
    {
        if (edit == nullptr)
            return;

        const double beat = edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats();

        auto addedKind = ListEditorRow::Kind::region;
        bool added = false;

        if (activeTab == Tab::events) {
            auto* midi = currentMidiClip();

            if (eventLevel != ListEditorModel::EventLevel::events || midi == nullptr)
                return;

            const double local = ListEditorModel::clipLocalBeat(*edit, *midi, beat);
            auto& um = edit->getUndoManager();

            undo::beginTransaction(*edit, "Add MIDI Event");

            if (eventFilter == ListEditorModel::EventFilter::controllers) {
                added = midi->getSequence().addControllerEvent(
                            te::BeatPosition::fromBeats(local), 1, controller_value::toEngine(1, 64), &um) != nullptr;
                addedKind = ListEditorRow::Kind::controller;
            } else {
                added = midi->getSequence().addNote(60,
                                                    te::BeatPosition::fromBeats(local),
                                                    te::BeatDuration::fromBeats(0.25),
                                                    100, 0, &um)
                        != nullptr;
                addedKind = ListEditorRow::Kind::note;
            }
        } else if (activeTab == Tab::markers) {
            added = MarkerController::add(*edit, {}, beat, 0.0, MarkerController::Kind::flag).ok;
            addedKind = ListEditorRow::Kind::marker;
        } else if (activeTab == Tab::tempo) {
            TempoMapController map(*edit);
            added = map.setTempoAtBeat(beat, map.getBpmAtBeat(beat)).ok;
            addedKind = ListEditorRow::Kind::tempo;
        } else if (activeTab == Tab::signature) {
            TempoMapController map(*edit);
            const auto sig = map.getSignatureAtBeat(beat);
            added = map.setSignatureAtBeat(beat, sig.numerator, sig.denominator).ok;
            addedKind = ListEditorRow::Kind::signature;
        }

        refresh();

        // Logic selects a new event, so it is ready to type over.
        if (added)
            selectRow(addedKind, beat);
    }

    void deleteRow(int rowNumber)
    {
        if (edit == nullptr || rowNumber < 0 || rowNumber >= static_cast<int>(rows.size()))
            return;

        const auto row = rows[static_cast<std::size_t>(rowNumber)];

        if ((row.kind == ListEditorRow::Kind::tempo || row.kind == ListEditorRow::Kind::signature)
            && row.index == 0) {
            notify("The first one cannot be deleted. Change its value instead.");
            return;
        }

        switch (row.kind) {
            case ListEditorRow::Kind::note:
            case ListEditorRow::Kind::controller: {
                auto* clip = te::findClipForID(*edit, row.clipId);
                auto* midi = dynamic_cast<te::MidiClip*>(clip);

                if (midi == nullptr)
                    return;

                auto& um = edit->getUndoManager();
                undo::beginTransaction(*edit, "Delete MIDI Event");

                if (row.note != nullptr && midi->getSequence().getNotes().contains(row.note))
                    midi->getSequence().removeNote(*row.note, &um);
                else if (row.controller != nullptr
                         && midi->getSequence().getControllerEvents().contains(row.controller))
                    midi->getSequence().removeControllerEvent(*row.controller, &um);
                break;
            }
            case ListEditorRow::Kind::marker:
                MarkerController::remove(*edit, row.markerId);
                break;
            case ListEditorRow::Kind::tempo: {
                TempoMapController map(*edit);
                map.removeTempoPoint(row.index);
                break;
            }
            case ListEditorRow::Kind::signature: {
                TempoMapController map(*edit);
                map.removeSignaturePoint(row.index);
                break;
            }
            case ListEditorRow::Kind::region:
                break;
        }

        refresh();
    }

    RightPaneHost& owner;
    te::Edit* edit = nullptr;
    ProjectController* projectController = nullptr;
    NormaLookAndFeel& laf;

    Tab activeTab = Tab::events;
    // The Event tab opens on events of the selected MIDI region; Regions is one toggle away.
    ListEditorModel::EventLevel eventLevel = ListEditorModel::EventLevel::events;
    ListEditorModel::EventFilter eventFilter = ListEditorModel::EventFilter::all;
    te::EditItemID drilledClipId;
    te::EditItemID lastMidiClipId;
    int playheadRow = -1;
    std::vector<ListEditorRow> rows;
    /** Rows this timer pass replaced or repainted (plan 22 item E-10). */
    int lastTimerRowsTouched = 0;

    /** A cheap fingerprint of what the rows are built from: the clip, its sequence children and
        the undo action being edited. When it matches, the timer skips buildRows entirely. */
    RowsGuard rowsGuard;
    int buildRowsCalls = 0;

    // The view's sort: position ascending until a header is clicked. Sorting never touches the edit.
    int sortColumnId = 0;
    bool sortForwards = true;

    // The open in-cell edit. A refused value keeps cellEditing true with an error in cellError.
    bool cellEditing = false;
    int cellRowNumber = -1;
    int cellColumn = 0;
    ListEditorRow cellRow;
    juce::String cellOriginal;
    juce::String cellError;

    ListHeaderLookAndFeel headerLook;
    juce::TableListBox table { "Event lists", nullptr };
    juce::TextButton eventTab { "Event" };
    juce::TextButton markerTab { "Marker" };
    juce::TextButton tempoTab { "Tempo" };
    juce::TextButton signatureTab { "Signature" };
    juce::TextButton levelButton { "Regions" };
    juce::ComboBox filterBox;
    juce::TextButton addButton { "+" };
    juce::TextButton deleteButton { "-" };
    juce::Label titleLabel;

    /** A single-line editor that reports Return, Escape and Tab before the text editor uses them. */
    class CellEditor final : public juce::TextEditor {
    public:
        std::function<bool(const juce::KeyPress&)> onKeyPress;

        bool keyPressed(const juce::KeyPress& key) override
        {
            if (onKeyPress && onKeyPress(key))
                return true;

            return juce::TextEditor::keyPressed(key);
        }
    };

    CellEditor cellEditor;
};
//==============================================================================
// SplitterStop: the list splitter's keyboard stop on the pane's left edge
//==============================================================================

class RightPaneHost::SplitterStop final : public juce::Component {
public:
    explicit SplitterStop(std::function<void(int)> onStepPressed)
        : onStep(std::move(onStepPressed))
    {
        // Mouse drags start from the pane itself, so clicks pass through to it.
        setInterceptsMouseClicks(false, false);
        setWantsKeyboardFocus(true);
    }

    /** Up widens the pane and Down narrows it, one space token per press. */
    bool keyPressed(const juce::KeyPress& key) override
    {
        if (key.isKeyCode(juce::KeyPress::upKey)) {
            onStep(1);
            return true;
        }

        if (key.isKeyCode(juce::KeyPress::downKey)) {
            onStep(-1);
            return true;
        }

        return false;
    }

private:
    std::function<void(int)> onStep;
};

//==============================================================================
// RightPaneHost
//==============================================================================

RightPaneHost::RightPaneHost(te::Edit& initialEdit,
                             ProjectController& controller,
                             NormaLookAndFeel& lookAndFeel)
    : edit(&initialEdit)
    , projectController(&controller)
    , laf(lookAndFeel)
{
    state = StateStore::read(initialEdit);
    listEditors = std::make_unique<ListEditors>(*this, initialEdit, controller, lookAndFeel);
    addAndMakeVisible(*listEditors);

    splitter = std::make_unique<SplitterStop>([this](int steps) {
        setPaneWidth(state.width + steps * kSplitterKeyStep);
    });
    addAndMakeVisible(*splitter);

    notesPane = std::make_unique<NotesPaneComponent>(initialEdit, lookAndFeel);
    addChildComponent(*notesPane);
    notesPane->onJump = [this](const CommentStore::Comment& comment) {
        if (edit != nullptr)
            edit->getTransport().setPosition(
                edit->tempoSequence.toTime(te::BeatPosition::fromBeats(comment.anchor.startBeat)));

        if (onJumpToComment)
            onJumpToComment(comment.anchor.startBeat, comment.anchor.clipId);
    };
    notesPane->onChanged = [this] {
        if (onCommentsChanged)
            onCommentsChanged();
    };

    smartControlsPanel = std::make_unique<SmartControlsPanel>(initialEdit, controller, lookAndFeel);
    addChildComponent(*smartControlsPanel);

    closeButton.setTooltip("Close");
    closeButton.onClick = [this] { closePane(); };
    addAndMakeVisible(closeButton);

    updatePaneVisibility();
    setVisible(effectivePane() != Pane::none);
}

RightPaneHost::~RightPaneHost() = default;

void RightPaneHost::setDocumentRevisionProvider(std::function<std::uint64_t()> provider)
{
    documentRevisionProvider = std::move(provider);
}

void RightPaneHost::setEdit(te::Edit& newEdit)
{
    edit = &newEdit;
    state = StateStore::read(newEdit);
    if (listEditors != nullptr)
        listEditors->setEdit(newEdit);
    if (notesPane != nullptr)
        notesPane->setEdit(newEdit);
    if (smartControlsPanel != nullptr)
        smartControlsPanel->setEdit(newEdit);
    updatePaneVisibility();
    setVisible(effectivePane() != Pane::none);
    resized();
}

void RightPaneHost::setReviewCommentsShown(bool shown)
{
    if (reviewCommentsShown == shown)
        return;

    const bool notesWasOpen = reviewCommentsShown && state.active == Pane::notes;
    reviewCommentsShown = shown;
    if (! shown && notesWasOpen) {
        closePane();
        return;
    }

    updatePaneVisibility();
    setVisible(effectivePane() != Pane::none);
    if (shown && effectivePane() == Pane::notes && notesPane != nullptr)
        notesPane->refresh();
    resized();
    repaint();
}

void RightPaneHost::openPane(Pane pane)
{
    if (edit == nullptr)
        return;
    if (pane == Pane::notes && ! reviewCommentsShown)
        return;

    state = StateStore::open(*edit, pane, state.width);
    setVisible(effectivePane() != Pane::none);
    if (listEditors != nullptr)
        listEditors->refresh();
    if (notesPane != nullptr && pane == Pane::notes)
        notesPane->refresh();
    if (smartControlsPanel != nullptr && pane == Pane::smartControls)
        smartControlsPanel->refresh();
    updatePaneVisibility();
    resized();
    if (onStateChanged)
        onStateChanged(getActivePane(), state.width);
}

void RightPaneHost::closePane()
{
    if (edit != nullptr)
        state = StateStore::close(*edit);
    setVisible(false);
    updatePaneVisibility();
    if (onStateChanged)
        onStateChanged(getActivePane(), state.width);
}

void RightPaneHost::showListTab(int tabIndex)
{
    if (listEditors != nullptr)
        listEditors->selectTabIndex(tabIndex);
}

void RightPaneHost::showListEventsForClip(te::EditItemID clipId)
{
    if (listEditors != nullptr)
        listEditors->showClipEvents(clipId);
}

void RightPaneHost::showListRegions()
{
    if (listEditors != nullptr)
        listEditors->showRegionsLevel();
}

void RightPaneHost::showComment(const juce::String& commentId)
{
    if (! reviewCommentsShown)
        return;

    openPane(Pane::notes);

    if (notesPane != nullptr)
        notesPane->selectCommentById(commentId);
}

NotesPaneComponent* RightPaneHost::getNotesPane() const noexcept
{
    return notesPane.get();
}

SmartControlsPanel* RightPaneHost::getSmartControlsPanel() const noexcept
{
    return smartControlsPanel.get();
}

bool RightPaneHost::beginCellEditForTest(int rowNumber, int columnId)
{
    return listEditors != nullptr && listEditors->beginCellEditForTest(rowNumber, columnId);
}

void RightPaneHost::setCellEditorTextForTest(const juce::String& text)
{
    if (listEditors != nullptr)
        listEditors->setCellEditorTextForTest(text);
}

bool RightPaneHost::commitCellEditForTest()
{
    return listEditors != nullptr && listEditors->commitCellEditForTest();
}

void RightPaneHost::cancelCellEditForTest()
{
    if (listEditors != nullptr)
        listEditors->cancelCellEditForTest();
}

bool RightPaneHost::isCellEditorShowingForTest() const
{
    return listEditors != nullptr && listEditors->isCellEditorShowingForTest();
}

juce::String RightPaneHost::getCellEditorTooltipForTest() const
{
    return listEditors != nullptr ? listEditors->getCellEditorTooltipForTest() : juce::String();
}

void RightPaneHost::clickHeaderForTest(int columnId)
{
    if (listEditors != nullptr)
        listEditors->clickHeaderForTest(columnId);
}

juce::String RightPaneHost::getRowTextForTest(int rowNumber, int columnId) const
{
    return listEditors != nullptr ? listEditors->getRowTextForTest(rowNumber, columnId) : juce::String();
}

void RightPaneHost::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(laf.daw().pane_inspector));
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(0, 0, panePx(norma::core::border::width), getHeight());

    if (!headerTitleBounds.isEmpty()) {
        const auto active = effectivePane();
        const juce::String title = active == Pane::notes
                                       ? "Comments"
                                       : (active == Pane::composer
                                              ? "Auris"
                                              : (active == Pane::smartControls
                                                     ? "Smart Controls"
                                                     : "Event lists"));
        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.setFont(laf.makeFont(norma::core::text::heading));
        g.drawText(title, headerTitleBounds, juce::Justification::centredLeft);
    }

    if (headerDividerY > 0) {
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.fillRect(panePx(norma::core::space::s12),
                   headerDividerY,
                   std::max(0, getWidth() - panePx(norma::core::space::s12) * 2),
                   panePx(norma::core::border::width));
    }
}

void RightPaneHost::resized()
{
    auto area = getLocalBounds().reduced(panePx(norma::core::space::s12),
                                         panePx(norma::core::space::s8));
    auto header = area.removeFromTop(panePx(norma::core::size::controlSm));
    closeButton.setBounds(header.removeFromRight(panePx(norma::core::space::s48 + norma::core::space::s4)));
    header.removeFromRight(panePx(norma::core::space::s8));
    headerTitleBounds = header;

    area.removeFromTop(panePx(norma::core::space::s6));
    headerDividerY = area.getY();
    area.removeFromTop(panePx(norma::core::space::s8));

    splitter->setBounds(getLocalBounds().withWidth(panePx(kSplitterZone)));

    if (listEditors != nullptr)
        listEditors->setBounds(area);
    if (notesPane != nullptr)
        notesPane->setBounds(area);
    if (smartControlsPanel != nullptr)
        smartControlsPanel->setBounds(area);
    if (composerContent != nullptr) {
        composerContent->setBounds(getLocalBounds());
        composerContent->setVisible(effectivePane() == Pane::composer);
    }
}

void RightPaneHost::setComposerComponent(juce::Component* component)
{
    composerContent = component;

    if (composerContent != nullptr) {
        addChildComponent(composerContent);
        composerContent->setVisible(effectivePane() == Pane::composer);
        resized();
    }

    updatePaneVisibility();
}

void RightPaneHost::updatePaneVisibility()
{
    if (listEditors != nullptr)
        listEditors->setVisible(effectivePane() == Pane::lists);
    if (notesPane != nullptr)
        notesPane->setVisible(reviewCommentsShown && effectivePane() == Pane::notes);
    if (smartControlsPanel != nullptr)
        smartControlsPanel->setVisible(effectivePane() == Pane::smartControls);
    if (composerContent != nullptr)
        composerContent->setVisible(effectivePane() == Pane::composer);
}

void RightPaneHost::mouseDown(const juce::MouseEvent& event)
{
    resizingWidth = event.x < panePx(kSplitterZone);
}

void RightPaneHost::mouseDrag(const juce::MouseEvent& event)
{
    if (!resizingWidth || edit == nullptr || getParentComponent() == nullptr)
        return;

    const int parentRight = getParentComponent()->getScreenX() + getParentComponent()->getWidth();
    const int proposed = parentRight - event.getScreenX();
    setPaneWidth(proposed);
}

void RightPaneHost::setPaneWidth(int width)
{
    state.width = juce::jlimit(State::minWidthFor(state.active), State::kMaxWidth, width);
    persist();
    if (onStateChanged)
        onStateChanged(getActivePane(), state.width);
}

juce::Rectangle<int> RightPaneHost::getSplitterHitBoundsForTest() const
{
    return splitter->getBounds();
}

bool RightPaneHost::isSplitterKeyboardStopForTest() const
{
    return splitter->getWantsKeyboardFocus();
}

bool RightPaneHost::pressSplitterKeyForTest(bool upKey)
{
    return splitter->keyPressed(juce::KeyPress(upKey ? juce::KeyPress::upKey : juce::KeyPress::downKey));
}

bool RightPaneHost::buttonsWantKeyboardFocusForTest() const
{
    return listEditors != nullptr && listEditors->buttonsWantKeyboardFocusForTest();
}

int RightPaneHost::runListEditorTimerForTest()
{
    if (listEditors == nullptr)
        return 0;

    return listEditors->tickRows();
}

int RightPaneHost::getListEditorRowCountForTest() const
{
    return listEditors != nullptr ? listEditors->getRowCountForTest() : 0;
}

int RightPaneHost::getListBuildRowsCountForTest() const
{
    return listEditors != nullptr ? listEditors->getBuildRowsCountForTest() : 0;
}

void RightPaneHost::mouseUp(const juce::MouseEvent&)
{
    resizingWidth = false;
}

void RightPaneHost::syncFromProject()
{
    if (edit == nullptr)
        return;
    state = StateStore::read(*edit);
    updatePaneVisibility();
    setVisible(effectivePane() != Pane::none);
}

void RightPaneHost::persist()
{
    if (edit != nullptr)
        StateStore::write(*edit, state);
}

} // namespace kantus
