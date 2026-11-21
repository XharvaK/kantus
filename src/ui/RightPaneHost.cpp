#include "ui/RightPaneHost.h"

#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/TempoMapController.h"
#include "ui/ListEditorModel.h"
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
            button->setColour(juce::TextButton::buttonOnColourId,
                              NormaLookAndFeel::colour(laf.theme().accent_fill));
            button->setColour(juce::TextButton::textColourOnId,
                              NormaLookAndFeel::colour(laf.theme().accent_onFill));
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
        table.setColour(juce::TableListBox::backgroundColourId,
                        NormaLookAndFeel::colour(laf.theme().surface_base));
        table.setColour(juce::TableListBox::outlineColourId,
                        NormaLookAndFeel::colour(laf.theme().line_divider));
        table.getHeader().setColour(juce::TableHeaderComponent::backgroundColourId,
                                    NormaLookAndFeel::colour(laf.theme().surface_chrome));
        table.getHeader().setColour(juce::TableHeaderComponent::textColourId,
                                    NormaLookAndFeel::colour(laf.theme().text_secondary));
        table.getHeader().setColour(juce::TableHeaderComponent::outlineColourId,
                                    NormaLookAndFeel::colour(laf.theme().line_divider));
        table.getHeader().setColour(juce::TableHeaderComponent::highlightColourId,
                                    NormaLookAndFeel::colour(laf.theme().state_selected));
        addAndMakeVisible(table);

        addButton.setTooltip("Add at the playhead");
        deleteButton.setTooltip("Delete the selected row");
        addButton.onClick = [this] { addRow(); };
        deleteButton.onClick = [this] { deleteRow(table.getSelectedRow()); };
        addAndMakeVisible(addButton);
        addAndMakeVisible(deleteButton);

        selectTab(Tab::events);
        startTimerHz(4);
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

        ListEditorModel::Options options;
        options.tab = activeTab;
        options.level = eventLevel;
        options.filter = eventFilter;
        options.midiClip = midiClip;

        rows = edit != nullptr ? ListEditorModel::build(*edit, options)
                               : std::vector<ListEditorRow>{};

        lastMidiClipId = midiClip != nullptr ? midiClip->itemID : te::EditItemID{};
        table.updateContent();
        table.repaint();
        updateButtons();
        repaint();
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
                message = "Select a MIDI clip, or double-click a region, to list its events.";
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
        juce::ignoreUnused(width, height);

        if (rowIsSelected) {
            g.fillAll(NormaLookAndFeel::colour(laf.theme().state_selected));
            return;
        }

        g.fillAll(NormaLookAndFeel::colour((rowNumber % 2) == 0 ? laf.theme().surface_base
                                                                : laf.theme().surface_chrome));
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

        const bool primary = isPrimaryColumn(row.kind, columnId);

        g.setColour(NormaLookAndFeel::colour(primary ? laf.theme().text_primary
                                                     : laf.theme().text_secondary));
        g.setFont(laf.makeFont(norma::core::text::label));

        const int pad = px(norma::core::space::s4);
        g.drawFittedText(row.cells[static_cast<std::size_t>(cell)],
                         pad, 0, std::max(0, width - pad * 2), height,
                         juce::Justification::centredLeft, 1);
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
        const auto widths = columnWidths();

        for (int i = 0; i < titles.size(); ++i)
            header.addColumn(titles[i], i + 1, widths[i], 30, -1);
    }

    juce::Array<int> columnWidths() const
    {
        if (activeTab == Tab::events) {
            if (eventLevel == ListEditorModel::EventLevel::regions)
                return { 50, 92, 54, 44 };

            return { 54, 48, 20, 58, 30, 40 };
        }

        if (activeTab == Tab::markers)
            return { 104, 66, 44 };

        return { 74, 74 };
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

    void updateButtons()
    {
        const int selected = table.getSelectedRow();
        const bool hasSelection = selected >= 0 && selected < static_cast<int>(rows.size());

        bool canAdd = false;
        bool canDelete = false;

        switch (activeTab) {
            case Tab::events:
                if (eventLevel == ListEditorModel::EventLevel::events) {
                    canAdd = currentMidiClip() != nullptr;
                    canDelete = hasSelection;
                }
                break;
            case Tab::markers:
                canAdd = true;
                canDelete = hasSelection;
                break;
            case Tab::tempo:
            case Tab::signature:
                canAdd = true;
                canDelete = hasSelection && rows[static_cast<std::size_t>(selected)].index > 0;
                break;
        }

        addButton.setEnabled(canAdd);
        deleteButton.setEnabled(canDelete);
    }

    void timerCallback() override
    {
        if (edit == nullptr || !isShowing())
            return;

        auto* midi = currentMidiClip();
        const auto id = midi != nullptr ? midi->itemID : te::EditItemID{};

        if (id != lastMidiClipId) {
            lastMidiClipId = id;

            if (activeTab == Tab::events)
                refresh();
        }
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

        auto* alert = new juce::AlertWindow(title, "Position in beats (now "
                                                       + ListEditorModel::formatBarBeat(*edit, row.startBeat)
                                                       + ")",
                                            juce::MessageBoxIconType::NoIcon);
        alert->addTextEditor("position", juce::String(row.startBeat, 3), "Beats");
        alert->addButton("OK", 1);
        alert->addButton("Cancel", 0);

        juce::Component::SafePointer<ListEditors> safeThis(this);
        juce::Component::SafePointer<juce::AlertWindow> safeAlert(alert);

        alert->enterModalState(true, juce::ModalCallbackFunction::create(
            [safeThis, safeAlert, row](int result) {
                if (safeThis == nullptr || result != 1 || safeAlert == nullptr || safeThis->edit == nullptr)
                    return;

                const double beat = safeAlert->getTextEditorContents("position").getDoubleValue();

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

                MarkerController::rename(*safeThis->edit, row.markerId,
                                         safeAlert->getTextEditorContents("name"));
                safeThis->refresh();
            }), true);
    }

    void editTempoValue(int rowNumber)
    {
        if (edit == nullptr)
            return;

        const auto row = rows[static_cast<std::size_t>(rowNumber)];

        auto* alert = new juce::AlertWindow("Edit Tempo", "Tempo in BPM", juce::MessageBoxIconType::NoIcon);
        alert->addTextEditor("bpm", row.cells[1].upToFirstOccurrenceOf(" ", false, false), "BPM");
        alert->addButton("OK", 1);
        alert->addButton("Cancel", 0);

        juce::Component::SafePointer<ListEditors> safeThis(this);
        juce::Component::SafePointer<juce::AlertWindow> safeAlert(alert);
        alert->enterModalState(true, juce::ModalCallbackFunction::create(
            [safeThis, safeAlert, row](int result) {
                if (safeThis == nullptr || result != 1 || safeAlert == nullptr || safeThis->edit == nullptr)
                    return;

                TempoMapController map(*safeThis->edit);
                map.setTempoAtIndex(row.index,
                                    safeAlert->getTextEditorContents("bpm").getDoubleValue());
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

                auto text = safeAlert->getTextEditorContents("signature").trim();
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
            auto* alert = new juce::AlertWindow("Edit Note", "Pitch, velocity and length",
                                                juce::MessageBoxIconType::NoIcon);
            alert->addTextEditor("pitch", juce::String(row.note->getNoteNumber()), "Pitch (0-127)");
            alert->addTextEditor("velocity", juce::String(row.note->getVelocity()), "Velocity (1-127)");
            alert->addTextEditor("length", ListEditorModel::formatLength(
                                               row.note->getLengthBeats().inBeats()),
                                 "Length (beats)");
            alert->addButton("OK", 1);
            alert->addButton("Cancel", 0);

            juce::Component::SafePointer<ListEditors> safeThis(this);
            juce::Component::SafePointer<juce::AlertWindow> safeAlert(alert);

            alert->enterModalState(true, juce::ModalCallbackFunction::create(
                [safeThis, safeAlert, row](int result) {
                    if (safeThis == nullptr || result != 1 || safeAlert == nullptr || safeThis->edit == nullptr)
                        return;

                    auto* clip = te::findClipForID(*safeThis->edit, row.clipId);
                    auto* midi = dynamic_cast<te::MidiClip*>(clip);

                    if (midi == nullptr || !midi->getSequence().getNotes().contains(row.note))
                        return;

                    const int pitch = juce::jlimit(0, 127,
                                                   safeAlert->getTextEditorContents("pitch").getIntValue());
                    const int velocity = juce::jlimit(1, 127,
                                                      safeAlert->getTextEditorContents("velocity").getIntValue());
                    const double length = juce::jmax(
                        0.001, safeAlert->getTextEditorContents("length").getDoubleValue());

                    auto& um = safeThis->edit->getUndoManager();
                    um.beginNewTransaction("Edit MIDI Note");
                    row.note->setNoteNumber(pitch, &um);
                    row.note->setVelocity(velocity, &um);
                    row.note->setStartAndLength(row.note->getStartBeat(),
                                                te::BeatDuration::fromBeats(length), &um);
                    safeThis->refresh();
                }), true);
        } else if (row.controller != nullptr) {
            auto* alert = new juce::AlertWindow("Edit Controller", "Controller value",
                                                juce::MessageBoxIconType::NoIcon);
            alert->addTextEditor("value", juce::String(row.controller->getControllerValue()),
                                 "Value (0-127)");
            alert->addButton("OK", 1);
            alert->addButton("Cancel", 0);

            juce::Component::SafePointer<ListEditors> safeThis(this);
            juce::Component::SafePointer<juce::AlertWindow> safeAlert(alert);

            alert->enterModalState(true, juce::ModalCallbackFunction::create(
                [safeThis, safeAlert, row](int result) {
                    if (safeThis == nullptr || result != 1 || safeAlert == nullptr || safeThis->edit == nullptr)
                        return;

                    auto* clip = te::findClipForID(*safeThis->edit, row.clipId);
                    auto* midi = dynamic_cast<te::MidiClip*>(clip);

                    if (midi == nullptr
                        || !midi->getSequence().getControllerEvents().contains(row.controller))
                        return;

                    auto& um = safeThis->edit->getUndoManager();
                    um.beginNewTransaction("Edit MIDI Controller");
                    row.controller->setControllerValue(
                        juce::jlimit(0, 127,
                                     safeAlert->getTextEditorContents("value").getIntValue()),
                        &um);
                    safeThis->refresh();
                }), true);
        }
    }

    void addRow()
    {
        if (edit == nullptr)
            return;

        const double beat = edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats();

        if (activeTab == Tab::events) {
            auto* midi = currentMidiClip();

            if (eventLevel != ListEditorModel::EventLevel::events || midi == nullptr)
                return;

            const double local = ListEditorModel::clipLocalBeat(*edit, *midi, beat);
            auto& um = edit->getUndoManager();

            um.beginNewTransaction("Add MIDI Event");

            if (eventFilter == ListEditorModel::EventFilter::controllers)
                midi->getSequence().addControllerEvent(
                    te::BeatPosition::fromBeats(local), 1, 64, &um);
            else
                midi->getSequence().addNote(60,
                                            te::BeatPosition::fromBeats(local),
                                            te::BeatDuration::fromBeats(0.25),
                                            100, 0, &um);
        } else if (activeTab == Tab::markers) {
            MarkerController::add(*edit, {}, beat);
        } else if (activeTab == Tab::tempo) {
            TempoMapController map(*edit);
            map.setTempoAtBeat(beat, map.getBpmAtBeat(beat));
        } else if (activeTab == Tab::signature) {
            TempoMapController map(*edit);
            const auto sig = map.getSignatureAtBeat(beat);
            map.setSignatureAtBeat(beat, sig.numerator, sig.denominator);
        }

        refresh();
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
    ListEditorModel::EventLevel eventLevel = ListEditorModel::EventLevel::regions;
    ListEditorModel::EventFilter eventFilter = ListEditorModel::EventFilter::all;
    te::EditItemID drilledClipId;
    te::EditItemID lastMidiClipId;
    std::vector<ListEditorRow> rows;

    juce::TableListBox table { "List Editor", nullptr };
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

    closeButton.setTooltip("Close the right pane");
    closeButton.onClick = [this] { closePane(); };
    addAndMakeVisible(closeButton);

    setVisible(state.active != Pane::none);
}

RightPaneHost::~RightPaneHost() = default;

void RightPaneHost::setEdit(te::Edit& newEdit)
{
    edit = &newEdit;
    state = StateStore::read(newEdit);
    if (listEditors != nullptr)
        listEditors->setEdit(newEdit);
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
    resized();
    if (onStateChanged)
        onStateChanged(state.active, state.width);
}

void RightPaneHost::closePane()
{
    if (edit != nullptr)
        state = StateStore::close(*edit);
    setVisible(false);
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
    setVisible(state.active != Pane::none);
}

void RightPaneHost::persist()
{
    if (edit != nullptr)
        StateStore::write(*edit, state);
}

} // namespace kantus
