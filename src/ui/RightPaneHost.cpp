#include "ui/RightPaneHost.h"

#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/TempoMapController.h"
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
                                         private juce::ListBoxModel {
public:
    ListEditors(te::Edit& edit, ProjectController& controller, NormaLookAndFeel& lookAndFeel)
        : edit(&edit)
        , projectController(&controller)
        , laf(lookAndFeel)
    {
        for (auto* button : { &eventTab, &markerTab, &tempoTab, &signatureTab }) {
            button->setClickingTogglesState(false);
            button->setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(laf.theme().accent_fill));
            button->setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(laf.theme().accent_onFill));
            addAndMakeVisible(button);
        }

        eventTab.onClick = [this] { selectTab(Tab::events); };
        markerTab.onClick = [this] { selectTab(Tab::markers); };
        tempoTab.onClick = [this] { selectTab(Tab::tempo); };
        signatureTab.onClick = [this] { selectTab(Tab::signature); };

        list.setModel(this);
        list.setRowHeight(px(norma::core::space::s24));
        list.setColour(juce::ListBox::backgroundColourId, juce::Colour());
        list.setColour(juce::ListBox::outlineColourId, NormaLookAndFeel::colour(laf.theme().line_divider));
        addAndMakeVisible(list);

        addButton.setTooltip("Add a row at the playhead");
        deleteButton.setTooltip("Delete the selected row");
        addButton.onClick = [this] { addRow(); };
        deleteButton.onClick = [this] { deleteSelectedRow(); };
        addAndMakeVisible(addButton);
        addAndMakeVisible(deleteButton);

        selectTab(Tab::events);
    }

    void setEdit(te::Edit& newEdit) { edit = &newEdit; refresh(); }

    void selectTabIndex(int index)
    {
        if (index < 0 || index > 3)
            return;
        selectTab(static_cast<Tab>(index));
    }

    void refresh()
    {
        rows.clear();
        if (edit == nullptr)
            return;

        switch (activeTab) {
            case Tab::events: {
                for (auto* track : te::getAudioTracks(*edit)) {
                    if (track == nullptr)
                        continue;
                    for (auto* clip : track->getClips()) {
                        if (clip == nullptr)
                            continue;
                        const auto pos = clip->getPosition();
                        const double start = edit->tempoSequence.toBeats(pos.getStart()).inBeats();
                        const double end = edit->tempoSequence.toBeats(pos.getEnd()).inBeats();
                        rows.push_back({ track->getName(), clip->getName(), start, end, 0, 0, 0, false });
                    }
                }
                break;
            }
            case Tab::markers: {
                for (const auto& marker : MarkerController::getMarkers(*edit))
                    rows.push_back({ marker.name, "Marker " + juce::String(marker.markerId),
                                     marker.startBeat, marker.startBeat + marker.lengthBeats,
                                     0, 0, marker.markerId, marker.markerId == 0 });
                break;
            }
            case Tab::tempo: {
                for (const auto& point : TempoMapController(*edit).getTempoPoints())
                    rows.push_back({ "Tempo " + juce::String(point.index + 1), "BPM",
                                     point.startBeat, point.startBeat, point.bpm, 0, 0, false });
                break;
            }
            case Tab::signature: {
                for (const auto& point : TempoMapController(*edit).getSignaturePoints())
                    rows.push_back({ "Signature " + juce::String(point.index + 1), "",
                                     point.startBeat, point.startBeat, 0,
                                     point.numerator * 1000 + point.denominator, 0, false });
                break;
            }
        }

        list.updateContent();
        list.repaint();
        addButton.setEnabled(activeTab != Tab::events);
        deleteButton.setEnabled(activeTab == Tab::markers || activeTab == Tab::tempo || activeTab == Tab::signature);
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(NormaLookAndFeel::colour(laf.theme().surface_base));
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(px(norma::core::space::s8));
        auto tabs = area.removeFromTop(px(norma::core::size::controlMd));
        const int tabW = std::max(1, tabs.getWidth() / 4);
        eventTab.setBounds(tabs.removeFromLeft(tabW));
        markerTab.setBounds(tabs.removeFromLeft(tabW));
        tempoTab.setBounds(tabs.removeFromLeft(tabW));
        signatureTab.setBounds(tabs);

        auto footer = area.removeFromBottom(px(norma::core::size::controlMd));
        addButton.setBounds(footer.removeFromLeft(tabW));
        footer.removeFromLeft(px(norma::core::space::s4));
        deleteButton.setBounds(footer.removeFromLeft(tabW));

        area.removeFromTop(px(norma::core::space::s4));
        list.setBounds(area);
    }

    void visibilityChanged() override
    {
        if (isVisible())
            refresh();
    }

    int getNumRows() override { return static_cast<int>(rows.size()); }

    void paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected) override
    {
        if (rowNumber < 0 || rowNumber >= static_cast<int>(rows.size()))
            return;

        if (rowIsSelected) {
            g.setColour(NormaLookAndFeel::colour(laf.theme().state_selected));
            g.fillRect(0, 0, width, height);
        }

        const auto& row = rows[static_cast<std::size_t>(rowNumber)];
        g.setColour(NormaLookAndFeel::colour(laf.theme().text_primary));
        g.setFont(laf.makeFont(norma::core::text::label));

        const int pad = px(norma::core::space::s4);
        auto text = row.primary;
        if (row.numeric > 0.0)
            text << "  " << juce::String(row.numeric, 3) << " BPM";
        else if (row.secondaryNumeric > 0)
            text << "  " << juce::String(row.secondaryNumeric / 1000) << "/"
                 << juce::String(row.secondaryNumeric % 1000);
        else if (row.secondary.isNotEmpty())
            text << "  " << row.secondary;

        text << "  " << juce::String(row.startBeat, 3);
        if (row.endBeat > row.startBeat)
            text << " to " << juce::String(row.endBeat, 3);

        g.drawFittedText(text, pad, 0, width - pad * 2, height, juce::Justification::centredLeft, 1);
    }

    void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override
    {
        if (row < 0 || row >= static_cast<int>(rows.size()))
            return;

        if (activeTab == Tab::tempo)
            editTempoRow(row);
        else if (activeTab == Tab::signature)
            editSignatureRow(row);
        else if (activeTab == Tab::markers)
            editMarkerRow(row);
    }

private:
    enum class Tab { events, markers, tempo, signature };

    struct Row {
        juce::String primary;
        juce::String secondary;
        double startBeat = 0.0;
        double endBeat = 0.0;
        double numeric = 0.0;
        int secondaryNumeric = 0;
        int markerId = 0;
        bool isNewMarker = false;
    };

    static int px(float value) { return static_cast<int>(std::lround(value)); }

    void selectTab(Tab tab)
    {
        activeTab = tab;
        eventTab.setToggleState(tab == Tab::events, juce::dontSendNotification);
        markerTab.setToggleState(tab == Tab::markers, juce::dontSendNotification);
        tempoTab.setToggleState(tab == Tab::tempo, juce::dontSendNotification);
        signatureTab.setToggleState(tab == Tab::signature, juce::dontSendNotification);
        title = tab == Tab::events ? "Events" : (tab == Tab::markers ? "Markers"
                                                    : (tab == Tab::tempo ? "Tempo" : "Signature"));
        refresh();
    }

    void editTempoRow(int row)
    {
        if (edit == nullptr || row < 0 || row >= static_cast<int>(rows.size()))
            return;

        const int index = row;
        const double current = rows[static_cast<std::size_t>(row)].numeric;
        auto* alert = new juce::AlertWindow("Edit Tempo", "Tempo in BPM", juce::MessageBoxIconType::NoIcon);
        alert->addTextEditor("bpm", juce::String(current, 3), "BPM");
        alert->addButton("OK", 1);
        alert->addButton("Cancel", 0);
        juce::Component::SafePointer<ListEditors> safeThis(this);
        juce::Component::SafePointer<juce::AlertWindow> safeAlert(alert);
        alert->enterModalState(true, juce::ModalCallbackFunction::create(
            [safeThis, safeAlert, index](int result) {
                if (safeThis == nullptr || result != 1 || safeAlert == nullptr || safeThis->edit == nullptr)
                    return;

                const double bpm = safeAlert->getTextEditorContents("bpm").getDoubleValue();
                auto obj = std::make_unique<juce::DynamicObject>();
                obj->setProperty("index", index);
                obj->setProperty("bpm", bpm);
                TempoMapController::applyCommand(*safeThis->edit, "kantus.tempo.setBpm",
                                                 juce::var(obj.release()));
                safeThis->refresh();
            }), true);
    }

    void editSignatureRow(int row)
    {
        if (edit == nullptr || row < 0 || row >= static_cast<int>(rows.size()))
            return;

        const int index = row;
        const int encoded = rows[static_cast<std::size_t>(row)].secondaryNumeric;
        const juce::String current = juce::String(encoded / 1000) + "/" + juce::String(encoded % 1000);
        auto* alert = new juce::AlertWindow("Edit Time Signature", "Numerator/denominator, for example 4/4",
                                            juce::MessageBoxIconType::NoIcon);
        alert->addTextEditor("signature", current, "Signature");
        alert->addButton("OK", 1);
        alert->addButton("Cancel", 0);
        juce::Component::SafePointer<ListEditors> safeThis(this);
        juce::Component::SafePointer<juce::AlertWindow> safeAlert(alert);
        alert->enterModalState(true, juce::ModalCallbackFunction::create(
            [safeThis, safeAlert, index](int result) {
                if (safeThis == nullptr || result != 1 || safeAlert == nullptr || safeThis->edit == nullptr)
                    return;

                auto text = safeAlert->getTextEditorContents("signature").trim();
                const int slash = text.indexOfChar('/');
                if (slash <= 0)
                    return;
                const int numerator = text.substring(0, slash).getIntValue();
                const int denominator = text.substring(slash + 1).getIntValue();

                auto obj = std::make_unique<juce::DynamicObject>();
                obj->setProperty("index", index);
                obj->setProperty("numerator", numerator);
                obj->setProperty("denominator", denominator);
                TempoMapController::applyCommand(*safeThis->edit, "kantus.timeSignature.set",
                                                 juce::var(obj.release()));
                safeThis->refresh();
            }), true);
    }

    void editMarkerRow(int row)
    {
        if (edit == nullptr || row < 0 || row >= static_cast<int>(rows.size()))
            return;

        const int markerId = rows[static_cast<std::size_t>(row)].markerId;
        const juce::String current = rows[static_cast<std::size_t>(row)].primary;
        auto* alert = new juce::AlertWindow("Rename Marker", "Marker name", juce::MessageBoxIconType::NoIcon);
        alert->addTextEditor("name", current, "Name");
        alert->addButton("OK", 1);
        alert->addButton("Cancel", 0);
        juce::Component::SafePointer<ListEditors> safeThis(this);
        juce::Component::SafePointer<juce::AlertWindow> safeAlert(alert);
        alert->enterModalState(true, juce::ModalCallbackFunction::create(
            [safeThis, safeAlert, markerId](int result) {
                if (safeThis == nullptr || result != 1 || safeAlert == nullptr || safeThis->edit == nullptr)
                    return;
                MarkerController::rename(*safeThis->edit, markerId,
                                         safeAlert->getTextEditorContents("name"));
                safeThis->refresh();
            }), true);
    }

    void addRow()
    {
        if (edit == nullptr)
            return;

        const double beat = edit->tempoSequence.toBeats(edit->getTransport().getPosition()).inBeats();
        if (activeTab == Tab::tempo) {
            auto obj = std::make_unique<juce::DynamicObject>();
            obj->setProperty("beat", beat);
            obj->setProperty("bpm", edit->tempoSequence.getBpmAt(edit->getTransport().getPosition()));
            TempoMapController::applyCommand(*edit, "kantus.tempo.add", juce::var(obj.release()));
        } else if (activeTab == Tab::signature) {
            auto& sig = edit->tempoSequence.getTimeSigAt(edit->getTransport().getPosition());
            auto obj = std::make_unique<juce::DynamicObject>();
            obj->setProperty("beat", beat);
            obj->setProperty("numerator", sig.numerator.get());
            obj->setProperty("denominator", sig.denominator.get());
            TempoMapController::applyCommand(*edit, "kantus.timeSignature.add", juce::var(obj.release()));
        } else if (activeTab == Tab::markers) {
            auto obj = std::make_unique<juce::DynamicObject>();
            obj->setProperty("startBeat", beat);
            MarkerController::applyCommand(*edit, nullptr, "kantus.marker.add", juce::var(obj.release()));
        }
        refresh();
    }

    void deleteSelectedRow()
    {
        if (edit == nullptr)
            return;

        const int row = list.getSelectedRow();
        if (row < 0 || row >= static_cast<int>(rows.size()))
            return;

        if (activeTab == Tab::markers) {
            MarkerController::remove(*edit, rows[static_cast<std::size_t>(row)].markerId);
        } else if (activeTab == Tab::tempo || activeTab == Tab::signature) {
            auto obj = std::make_unique<juce::DynamicObject>();
            obj->setProperty("index", row);
            TempoMapController::applyCommand(*edit,
                                             activeTab == Tab::tempo ? "kantus.tempo.remove"
                                                                     : "kantus.timeSignature.remove",
                                             juce::var(obj.release()));
        }
        refresh();
    }

    te::Edit* edit = nullptr;
    ProjectController* projectController = nullptr;
    NormaLookAndFeel& laf;
    Tab activeTab = Tab::events;
    juce::String title { "Events" };
    std::vector<Row> rows;
    juce::ListBox list { "List Editor", nullptr };
    juce::TextButton eventTab { "Event" };
    juce::TextButton markerTab { "Marker" };
    juce::TextButton tempoTab { "Tempo" };
    juce::TextButton signatureTab { "Signature" };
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
    listEditors = std::make_unique<ListEditors>(initialEdit, controller, lookAndFeel);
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
