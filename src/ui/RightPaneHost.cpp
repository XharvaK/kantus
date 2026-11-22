#include "ui/RightPaneHost.h"

#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/TempoMapController.h"
#include "ui/ListEditorModel.h"
#include "ui/NotesPaneComponent.h"
#include "ui/tokens/norma_core.hpp"

#include <algorithm>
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

juce::String paneToString(RightPaneHost::Pane pane)
{
    switch (pane) {
        case RightPaneHost::Pane::lists: return "lists";
        case RightPaneHost::Pane::notes: return "notes";
        case RightPaneHost::Pane::files: return "files";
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

} // namespace

RightPaneHost::State RightPaneHost::StateStore::read(te::Edit& edit)
{
    State state;
    const auto tree = edit.state.getChildWithName(kRightPaneNode);
    if (tree.isValid()) {
        state.active = paneFromString(tree.getProperty(kRightPaneActiveProp).toString());
        state.width = juce::jlimit(State::kMinWidth, State::kMaxWidth,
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
    tree.setProperty(kRightPaneWidthProp, juce::jlimit(State::kMinWidth, State::kMaxWidth, state.width), nullptr);
}

RightPaneHost::State RightPaneHost::StateStore::open(te::Edit& edit, Pane pane, int width)
{
    State state = read(edit);
    state.active = pane;
    if (width > 0)
        state.width = juce::jlimit(State::kMinWidth, State::kMaxWidth, width);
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
    state.width = juce::jlimit(State::kMinWidth, State::kMaxWidth, width);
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
    {
        for (auto* button : { &eventTab, &markerTab, &tempoTab, &signatureTab }) {
            button->setClickingTogglesState(false);
            addAndMakeVisible(button);
        }

        eventTab.onClick = [this] { selectTab(Tab::events); };
        markerTab.onClick = [this] { selectTab(Tab::markers); };
        tempoTab.onClick = [this] { selectTab(Tab::tempo); };
        signatureTab.onClick = [this] { selectTab(Tab::signature); };

        levelButton.setTooltip("Regions lists the project; Events lists the selected MIDI region");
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
        table.setHeaderHeight(px(norma::core::space::s20));
        table.setMultipleSelectionEnabled(false);
        table.setOutlineThickness(0);
        addAndMakeVisible(table);

        addButton.setTooltip("Add at the playhead");
        deleteButton.setTooltip("Delete the selected row");
        addButton.onClick = [this] { addRow(); };
        deleteButton.onClick = [this] { deleteRow(table.getSelectedRow()); };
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
    }

    void setEdit(te::Edit& newEdit)
    {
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

    void refresh()
    {
        rebuildColumns();

        auto* midiClip = currentMidiClip();
        rows = buildRows();

        lastMidiClipId = midiClip != nullptr ? midiClip->itemID : te::EditItemID{};
        table.updateContent();
        table.repaint();
        updateButtons();
        updatePlayheadRow();
        repaint();
    }

    std::vector<ListEditorRow> buildRows() const
    {
        if (edit == nullptr)
            return {};

        ListEditorModel::Options options;
        options.tab = activeTab;
        options.level = eventLevel;
        options.filter = eventFilter;
        options.midiClip = currentMidiClip();

        return ListEditorModel::build(*edit, options);
    }

    static bool sameRows(const std::vector<ListEditorRow>& a,
                         const std::vector<ListEditorRow>& b)
    {
        if (a.size() != b.size())
            return false;

        for (std::size_t i = 0; i < a.size(); ++i) {
            const auto& x = a[i];
            const auto& y = b[i];

            if (x.kind != y.kind || x.cells != y.cells
                || std::abs(x.startBeat - y.startBeat) > 1.0e-6
                || std::abs(x.endBeat - y.endBeat) > 1.0e-6
                || x.index != y.index || x.markerId != y.markerId
                || x.note != y.note || x.controller != y.controller
                || x.clipId != y.clipId)
                return false;
        }

        return true;
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(NormaLookAndFeel::colour(laf.theme().surface_base));
    }

    void paintOverChildren(juce::Graphics& g) override
    {
        if (!rows.empty())
            return;

        juce::String message;

        if (activeTab == Tab::events) {
            if (eventLevel == ListEditorModel::EventLevel::events && currentMidiClip() == nullptr)
                message = "Select a MIDI region, or double-click a region, to list its events.";
            else if (eventLevel == ListEditorModel::EventLevel::regions)
                message = "No regions in this project.";
        } else if (activeTab == Tab::markers) {
            message = "No markers. Press + to add one at the playhead.";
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
        auto area = getLocalBounds().reduced(px(norma::core::space::s8));
        auto tabs = area.removeFromTop(px(norma::core::size::controlMd));
        const int tabWidth = std::max(1, tabs.getWidth() / 4);
        eventTab.setBounds(tabs.removeFromLeft(tabWidth));
        markerTab.setBounds(tabs.removeFromLeft(tabWidth));
        tempoTab.setBounds(tabs.removeFromLeft(tabWidth));
        signatureTab.setBounds(tabs);

        if (activeTab == Tab::events) {
            area.removeFromTop(px(norma::core::space::s4));
            auto toolbar = area.removeFromTop(px(norma::core::size::controlSm));
            levelButton.setBounds(toolbar.removeFromLeft(px(norma::core::space::s48
                                                           + norma::core::space::s24)));

            if (eventLevel == ListEditorModel::EventLevel::events)
                filterBox.setBounds(toolbar.removeFromRight(px(norma::core::space::s48 * 2)));
        }

        auto footer = area.removeFromBottom(px(norma::core::size::controlMd));
        addButton.setBounds(footer.removeFromLeft(px(norma::core::space::s48)));
        footer.removeFromLeft(px(norma::core::space::s4));
        deleteButton.setBounds(footer.removeFromLeft(px(norma::core::space::s48)));

        area.removeFromTop(px(norma::core::space::s4));
        table.setBounds(area);
    }

    void visibilityChanged() override
    {
        if (isVisible())
            refresh();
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
            g.fillRect(0, 0, 2, height);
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

        const auto& row = rows[static_cast<std::size_t>(rowNumber)];

        switch (row.kind) {
            case ListEditorRow::Kind::region:
                drillIntoRegion(row);
                break;
            case ListEditorRow::Kind::note:
            case ListEditorRow::Kind::controller:
                editMidiEvent(rowNumber);
                break;
            case ListEditorRow::Kind::marker:
                if (columnId == 2)
                    editPosition(rowNumber);
                else if (columnId == 3)
                    editMarkerLength(rowNumber);
                else
                    editMarkerName(rowNumber);
                break;
            case ListEditorRow::Kind::tempo:
                if (columnId == 1)
                    editPosition(rowNumber);
                else
                    editTempoValue(rowNumber);
                break;
            case ListEditorRow::Kind::signature:
                if (columnId == 1)
                    editPosition(rowNumber);
                else
                    editSignatureValue(rowNumber);
                break;
        }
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

        switch (rows[static_cast<std::size_t>(lastRowSelected)].kind) {
            case ListEditorRow::Kind::region:
                drillIntoRegion(rows[static_cast<std::size_t>(lastRowSelected)]);
                break;
            case ListEditorRow::Kind::note:
            case ListEditorRow::Kind::controller:
                editMidiEvent(lastRowSelected);
                break;
            case ListEditorRow::Kind::marker:
                editMarkerName(lastRowSelected);
                break;
            case ListEditorRow::Kind::tempo:
                editTempoValue(lastRowSelected);
                break;
            case ListEditorRow::Kind::signature:
                editSignatureValue(lastRowSelected);
                break;
        }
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
        activeTab = tab;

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
        eventLevel = level;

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
            header.addColumn(titles[i], i + 1, widths[i], 30, -1);

        // The marker Text column takes whatever width the pane leaves over.
        header.setStretchToFitActive(activeTab == Tab::markers);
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
            return ListEditorModel::findMidiClip(owner.getSelectedClips());

        return nullptr;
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
                    addBlocked = "Double-click a MIDI region to list its events";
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
            case Tab::markers: deleteTooltip = "Delete the selected marker"; break;
            case Tab::tempo: deleteTooltip = "Delete the selected tempo change"; break;
            case Tab::signature: deleteTooltip = "Delete the selected time signature"; break;
        }

        addButton.setEnabled(canAdd);
        addButton.setTooltip(canAdd ? addTooltip
                                    : addBlocked.isNotEmpty() ? addBlocked : "Nothing to add here");

        const juce::String deleteBlocked = lockedFirstRow
                                               ? "The first tempo and signature cannot be deleted."
                                               : "Select a row to delete it";

        deleteButton.setEnabled(canDelete);
        deleteButton.setTooltip(canDelete ? deleteTooltip : deleteBlocked);
    }

    void timerCallback() override
    {
        if (edit == nullptr || !isShowing())
            return;

        auto* midi = currentMidiClip();
        const auto id = midi != nullptr ? midi->itemID : te::EditItemID{};

        if (id != lastMidiClipId) {
            lastMidiClipId = id;
            refresh();
            return;
        }

        // Undo, commands and the other views edit the same objects; follow them.
        auto fresh = buildRows();
        const bool changed = !sameRows(fresh, rows);

        if (changed) {
            const int selected = table.getSelectedRow();
            rows = std::move(fresh);
            table.updateContent();

            if (selected >= 0 && selected < static_cast<int>(rows.size()))
                table.selectRow(selected, true);
            else if (selected >= 0)
                table.deselectAllRows();

            updateButtons();
        }

        updatePlayheadRow();

        if (changed)
            repaint();
    }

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

    void editPosition(int rowNumber)
    {
        if (edit == nullptr)
            return;

        const auto row = rows[static_cast<std::size_t>(rowNumber)];

        if ((row.kind == ListEditorRow::Kind::tempo || row.kind == ListEditorRow::Kind::signature)
            && row.index == 0) {
            juce::AlertWindow::showMessageBoxAsync(
                juce::MessageBoxIconType::InfoIcon, "Position locked",
                "The first tempo or time signature stays at bar 1. Edit its value instead.");
            return;
        }

        const juce::String title = row.kind == ListEditorRow::Kind::marker ? "Move Marker"
                                   : row.kind == ListEditorRow::Kind::tempo ? "Move Tempo Change"
                                                                            : "Move Time Signature";

        const auto originalPosition = ListEditorModel::formatBarBeat(*edit, row.startBeat);

        auto* alert = new juce::AlertWindow(title,
                                            "Position as bar.beat, now " + originalPosition,
                                            juce::MessageBoxIconType::NoIcon);
        alert->addTextEditor("position", originalPosition, "Bar.Beat");
        alert->addButton("OK", 1);
        alert->addButton("Cancel", 0);

        juce::Component::SafePointer<ListEditors> safeThis(this);
        juce::Component::SafePointer<juce::AlertWindow> safeAlert(alert);

        alert->enterModalState(true, juce::ModalCallbackFunction::create(
            [safeThis, safeAlert, row, originalPosition](int result) {
                if (safeThis == nullptr || result != 1 || safeAlert == nullptr || safeThis->edit == nullptr)
                    return;

                const auto text = safeAlert->getTextEditorContents("position");
                if (!ListEditorModel::isEditedText(originalPosition, text))
                    return;

                double beat = 0.0;

                if (!safeThis->readPosition(text, beat))
                    return;

                if (row.kind == ListEditorRow::Kind::marker) {
                    MarkerController::move(*safeThis->edit, row.markerId, beat);
                } else {
                    TempoMapController map(*safeThis->edit);
                    if (row.kind == ListEditorRow::Kind::tempo)
                        map.moveTempoPoint(row.index, beat);
                    else
                        map.moveSignaturePoint(row.index, beat);
                }

                safeThis->refresh();
            }), true);
    }

    bool readPosition(const juce::String& text, double& beat) const
    {
        if (edit != nullptr && ListEditorModel::parseBarBeat(*edit, text, beat))
            return true;

        juce::AlertWindow::showMessageBoxAsync(
            juce::MessageBoxIconType::InfoIcon, "Position not understood",
            "Type the position as bar.beat, for example 3.2 or 3.2.50.");
        return false;
    }

    void editMarkerLength(int rowNumber)
    {
        if (edit == nullptr)
            return;

        const auto row = rows[static_cast<std::size_t>(rowNumber)];

        const auto originalLength = ListEditorModel::formatLength(std::max(0.0, row.endBeat - row.startBeat));

        auto* alert = new juce::AlertWindow("Marker Length",
                                            "Length in beats (now " + originalLength + ")",
                                            juce::MessageBoxIconType::NoIcon);
        alert->addTextEditor("length", originalLength, "Beats");
        alert->addButton("OK", 1);
        alert->addButton("Cancel", 0);

        juce::Component::SafePointer<ListEditors> safeThis(this);
        juce::Component::SafePointer<juce::AlertWindow> safeAlert(alert);

        alert->enterModalState(true, juce::ModalCallbackFunction::create(
            [safeThis, safeAlert, row, originalLength](int result) {
                if (safeThis == nullptr || result != 1 || safeAlert == nullptr || safeThis->edit == nullptr)
                    return;

                const auto text = safeAlert->getTextEditorContents("length");
                if (!ListEditorModel::isEditedText(originalLength, text))
                    return;

                const double length = std::max(0.0, text.getDoubleValue());

                MarkerController::resize(*safeThis->edit, row.markerId, length);
                safeThis->refresh();
            }), true);
    }

    void editMarkerName(int rowNumber)
    {
        if (edit == nullptr)
            return;

        const auto row = rows[static_cast<std::size_t>(rowNumber)];

        auto* alert = new juce::AlertWindow("Rename Marker", "Marker name", juce::MessageBoxIconType::NoIcon);
        alert->addTextEditor("name", row.cells[0], "Name");
        alert->addButton("OK", 1);
        alert->addButton("Cancel", 0);

        juce::Component::SafePointer<ListEditors> safeThis(this);
        juce::Component::SafePointer<juce::AlertWindow> safeAlert(alert);
        alert->enterModalState(true, juce::ModalCallbackFunction::create(
            [safeThis, safeAlert, row](int result) {
                if (safeThis == nullptr || result != 1 || safeAlert == nullptr || safeThis->edit == nullptr)
                    return;

                const auto text = safeAlert->getTextEditorContents("name");
                if (!ListEditorModel::isEditedText(row.cells[0], text))
                    return;

                MarkerController::rename(*safeThis->edit, row.markerId, text);
                safeThis->refresh();
            }), true);
    }

    void editTempoValue(int rowNumber)
    {
        if (edit == nullptr)
            return;

        const auto row = rows[static_cast<std::size_t>(rowNumber)];

        const auto originalBpm = row.cells[1].upToFirstOccurrenceOf(" ", false, false);

        auto* alert = new juce::AlertWindow("Edit Tempo", "Tempo in BPM", juce::MessageBoxIconType::NoIcon);
        alert->addTextEditor("bpm", originalBpm, "BPM");
        alert->addButton("OK", 1);
        alert->addButton("Cancel", 0);

        juce::Component::SafePointer<ListEditors> safeThis(this);
        juce::Component::SafePointer<juce::AlertWindow> safeAlert(alert);
        alert->enterModalState(true, juce::ModalCallbackFunction::create(
            [safeThis, safeAlert, row, originalBpm](int result) {
                if (safeThis == nullptr || result != 1 || safeAlert == nullptr || safeThis->edit == nullptr)
                    return;

                const auto text = safeAlert->getTextEditorContents("bpm");
                if (!ListEditorModel::isEditedText(originalBpm, text))
                    return;

                TempoMapController map(*safeThis->edit);
                map.setTempoAtIndex(row.index, text.getDoubleValue());
                safeThis->refresh();
            }), true);
    }

    void editSignatureValue(int rowNumber)
    {
        if (edit == nullptr)
            return;

        const auto row = rows[static_cast<std::size_t>(rowNumber)];

        auto* alert = new juce::AlertWindow("Edit Time Signature",
                                            "Numerator/denominator, for example 4/4",
                                            juce::MessageBoxIconType::NoIcon);
        alert->addTextEditor("signature", row.cells[1], "Signature");
        alert->addButton("OK", 1);
        alert->addButton("Cancel", 0);

        juce::Component::SafePointer<ListEditors> safeThis(this);
        juce::Component::SafePointer<juce::AlertWindow> safeAlert(alert);
        alert->enterModalState(true, juce::ModalCallbackFunction::create(
            [safeThis, safeAlert, row](int result) {
                if (safeThis == nullptr || result != 1 || safeAlert == nullptr || safeThis->edit == nullptr)
                    return;

                const auto edited = safeAlert->getTextEditorContents("signature");
                if (!ListEditorModel::isEditedText(row.cells[1], edited))
                    return;

                auto text = edited.trim();
                const int slash = text.indexOfChar('/');

                if (slash <= 0)
                    return;

                const int numerator = text.substring(0, slash).getIntValue();
                const int denominator = text.substring(slash + 1).getIntValue();

                TempoMapController map(*safeThis->edit);
                map.setSignatureAtIndex(row.index, numerator, denominator);
                safeThis->refresh();
            }), true);
    }

    void editMidiEvent(int rowNumber)
    {
        if (edit == nullptr)
            return;

        const auto row = rows[static_cast<std::size_t>(rowNumber)];

        if (row.note != nullptr) {
            // Each field is applied only when its text changed, so OK on an untouched dialog changes nothing.
            const auto originalPosition = ListEditorModel::formatBarBeat(*edit, row.startBeat);
            const auto originalPitch = juce::String(row.note->getNoteNumber());
            const auto originalVelocity = juce::String(row.note->getVelocity());
            const auto originalLength = ListEditorModel::formatLength(row.note->getLengthBeats().inBeats());

            auto* alert = new juce::AlertWindow("Edit Note", "Position, pitch, velocity and length",
                                                juce::MessageBoxIconType::NoIcon);
            alert->addTextEditor("position", originalPosition, "Bar.Beat");
            alert->addTextEditor("pitch", originalPitch, "Pitch (0-127)");
            alert->addTextEditor("velocity", originalVelocity, "Velocity (1-127)");
            alert->addTextEditor("length", originalLength, "Length (beats)");
            alert->addButton("OK", 1);
            alert->addButton("Cancel", 0);

            juce::Component::SafePointer<ListEditors> safeThis(this);
            juce::Component::SafePointer<juce::AlertWindow> safeAlert(alert);

            alert->enterModalState(true, juce::ModalCallbackFunction::create(
                [safeThis, safeAlert, row, originalPosition, originalPitch, originalVelocity, originalLength](int result) {
                    if (safeThis == nullptr || result != 1 || safeAlert == nullptr || safeThis->edit == nullptr)
                        return;

                    auto* clip = te::findClipForID(*safeThis->edit, row.clipId);
                    auto* midi = dynamic_cast<te::MidiClip*>(clip);

                    if (midi == nullptr || !midi->getSequence().getNotes().contains(row.note))
                        return;

                    const auto positionText = safeAlert->getTextEditorContents("position");
                    const auto pitchText = safeAlert->getTextEditorContents("pitch");
                    const auto velocityText = safeAlert->getTextEditorContents("velocity");
                    const auto lengthText = safeAlert->getTextEditorContents("length");

                    const bool positionEdited = ListEditorModel::isEditedText(originalPosition, positionText);
                    const bool pitchEdited = ListEditorModel::isEditedText(originalPitch, pitchText);
                    const bool velocityEdited = ListEditorModel::isEditedText(originalVelocity, velocityText);
                    const bool lengthEdited = ListEditorModel::isEditedText(originalLength, lengthText);

                    if (!positionEdited && !pitchEdited && !velocityEdited && !lengthEdited)
                        return;

                    double timelineBeat = 0.0;

                    if (positionEdited && !safeThis->readPosition(positionText, timelineBeat))
                        return;

                    auto& um = safeThis->edit->getUndoManager();
                    um.beginNewTransaction("Edit MIDI Note");

                    if (pitchEdited)
                        row.note->setNoteNumber(juce::jlimit(0, 127, pitchText.getIntValue()), &um);

                    if (velocityEdited)
                        row.note->setVelocity(juce::jlimit(1, 127, velocityText.getIntValue()), &um);

                    if (positionEdited) {
                        const double currentStart = row.note->getStartBeat().inBeats();
                        const double typedStart = ListEditorModel::clipLocalBeat(
                            *safeThis->edit, *midi, timelineBeat);
                        const double start = std::abs(typedStart - currentStart) < 5.0e-3
                                                 ? currentStart
                                                 : typedStart;
                        row.note->setStartAndLength(te::BeatPosition::fromBeats(start),
                                                    row.note->getLengthBeats(), &um);
                    }

                    ListEditorModel::applyNoteLengthEdit(*row.note, originalLength, lengthText, um);
                    safeThis->refresh();
                }), true);
        } else if (row.controller != nullptr) {
            const auto originalPosition = ListEditorModel::formatBarBeat(*edit, row.startBeat);
            const auto originalValue = juce::String(row.controller->getControllerValue());

            auto* alert = new juce::AlertWindow("Edit Controller", "Position and value",
                                                juce::MessageBoxIconType::NoIcon);
            alert->addTextEditor("position", originalPosition, "Bar.Beat");
            alert->addTextEditor("value", originalValue, "Value (0-127)");
            alert->addButton("OK", 1);
            alert->addButton("Cancel", 0);

            juce::Component::SafePointer<ListEditors> safeThis(this);
            juce::Component::SafePointer<juce::AlertWindow> safeAlert(alert);

            alert->enterModalState(true, juce::ModalCallbackFunction::create(
                [safeThis, safeAlert, row, originalPosition, originalValue](int result) {
                    if (safeThis == nullptr || result != 1 || safeAlert == nullptr || safeThis->edit == nullptr)
                        return;

                    auto* clip = te::findClipForID(*safeThis->edit, row.clipId);
                    auto* midi = dynamic_cast<te::MidiClip*>(clip);

                    if (midi == nullptr
                        || !midi->getSequence().getControllerEvents().contains(row.controller))
                        return;

                    const auto positionText = safeAlert->getTextEditorContents("position");
                    const auto valueText = safeAlert->getTextEditorContents("value");

                    const bool positionEdited = ListEditorModel::isEditedText(originalPosition, positionText);
                    const bool valueEdited = ListEditorModel::isEditedText(originalValue, valueText);

                    if (!positionEdited && !valueEdited)
                        return;

                    double timelineBeat = 0.0;

                    if (positionEdited && !safeThis->readPosition(positionText, timelineBeat))
                        return;

                    auto& um = safeThis->edit->getUndoManager();
                    um.beginNewTransaction("Edit MIDI Controller");

                    if (positionEdited) {
                        const double currentStart = row.controller->getBeatPosition().inBeats();
                        const double typedStart = ListEditorModel::clipLocalBeat(
                            *safeThis->edit, *midi, timelineBeat);
                        const double start = std::abs(typedStart - currentStart) < 5.0e-3
                                                 ? currentStart
                                                 : typedStart;
                        row.controller->setBeatPosition(te::BeatPosition::fromBeats(start), &um);
                    }

                    if (valueEdited)
                        row.controller->setControllerValue(
                            juce::jlimit(0, 127, valueText.getIntValue()), &um);

                    safeThis->refresh();
                }), true);
        }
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

            um.beginNewTransaction("Add MIDI Event");

            if (eventFilter == ListEditorModel::EventFilter::controllers) {
                added = midi->getSequence().addControllerEvent(
                            te::BeatPosition::fromBeats(local), 1, 64, &um) != nullptr;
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
            added = MarkerController::add(*edit, {}, beat).ok;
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
            juce::AlertWindow::showMessageBoxAsync(
                juce::MessageBoxIconType::InfoIcon, "Position locked",
                "The first tempo or time signature cannot be deleted. Edit its value instead.");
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
                um.beginNewTransaction("Delete MIDI Event");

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

    juce::TableListBox table { "List Editors", nullptr };
    juce::TextButton eventTab { "Event" };
    juce::TextButton markerTab { "Marker" };
    juce::TextButton tempoTab { "Tempo" };
    juce::TextButton signatureTab { "Signature" };
    juce::TextButton levelButton { "Regions" };
    juce::ComboBox filterBox;
    juce::TextButton addButton { "+" };
    juce::TextButton deleteButton { "-" };
};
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

    closeButton.setTooltip("Close the right pane");
    closeButton.onClick = [this] { closePane(); };
    addAndMakeVisible(closeButton);

    updatePaneVisibility();
    setVisible(state.active != Pane::none);
}

RightPaneHost::~RightPaneHost() = default;

void RightPaneHost::setEdit(te::Edit& newEdit)
{
    edit = &newEdit;
    state = StateStore::read(newEdit);
    if (listEditors != nullptr)
        listEditors->setEdit(newEdit);
    if (notesPane != nullptr)
        notesPane->setEdit(newEdit);
    updatePaneVisibility();
    setVisible(state.active != Pane::none);
    resized();
}

void RightPaneHost::openPane(Pane pane)
{
    if (edit == nullptr)
        return;

    state = StateStore::open(*edit, pane, state.width);
    setVisible(pane != Pane::none);
    if (listEditors != nullptr)
        listEditors->refresh();
    if (notesPane != nullptr && pane == Pane::notes)
        notesPane->refresh();
    updatePaneVisibility();
    resized();
    if (onStateChanged)
        onStateChanged(state.active, state.width);
}

void RightPaneHost::closePane()
{
    if (edit != nullptr)
        state = StateStore::close(*edit);
    setVisible(false);
    updatePaneVisibility();
    if (onStateChanged)
        onStateChanged(state.active, state.width);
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

void RightPaneHost::showComment(const juce::String& commentId)
{
    openPane(Pane::notes);

    if (notesPane != nullptr)
        notesPane->selectCommentById(commentId);
}

NotesPaneComponent* RightPaneHost::getNotesPane() const noexcept
{
    return notesPane.get();
}

void RightPaneHost::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(t.surface_base));
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(0, 0, panePx(norma::core::border::width), getHeight());
}

void RightPaneHost::resized()
{
    auto area = getLocalBounds().reduced(panePx(norma::core::space::s8));
    auto header = area.removeFromTop(panePx(norma::core::size::controlMd));
    closeButton.setBounds(header.removeFromRight(panePx(norma::core::space::s48)));

    if (listEditors != nullptr)
        listEditors->setBounds(area);
    if (notesPane != nullptr)
        notesPane->setBounds(area);
}

void RightPaneHost::updatePaneVisibility()
{
    if (listEditors != nullptr)
        listEditors->setVisible(state.active == Pane::lists);
    if (notesPane != nullptr)
        notesPane->setVisible(state.active == Pane::notes);
}

void RightPaneHost::mouseDown(const juce::MouseEvent& event)
{
    resizingWidth = event.x <= panePx(norma::core::space::s6);
}

void RightPaneHost::mouseDrag(const juce::MouseEvent& event)
{
    if (!resizingWidth || edit == nullptr || getParentComponent() == nullptr)
        return;

    const int parentRight = getParentComponent()->getScreenX() + getParentComponent()->getWidth();
    const int proposed = parentRight - event.getScreenX();
    state.width = juce::jlimit(State::kMinWidth, State::kMaxWidth, proposed);
    persist();
    if (onStateChanged)
        onStateChanged(state.active, state.width);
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
    setVisible(state.active != Pane::none);
}

void RightPaneHost::persist()
{
    if (edit != nullptr)
        StateStore::write(*edit, state);
}

} // namespace kantus
