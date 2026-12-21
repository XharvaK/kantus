#include "ui/CommandPaletteOverlay.h"

#include "engine/AudioSession.h"
#include "engine/BuiltInEffects.h"
#include "engine/MarkerController.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/TempoGrid.h"
#include "ui/CommandRegistry.h"
#include "ui/TextFit.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace te = tracktion;

namespace {

constexpr std::size_t kMaxResults = 60;
constexpr int kRowsPerWheelStep = 3;
const char* const kUnavailableStatus = "This command is not available right now.";
const char* const kUnavailableDetail = "Not available right now";

juce::String shortcutsText(const commands::CommandRegistry& registry, const juce::String& id)
{
    juce::StringArray parts;

    for (const auto& key : registry.effectiveShortcuts(id))
        parts.add(commands::CommandRegistry::keyPressToText(key));

    return parts.joinIntoString(", ");
}

/** Label, shortcut and detail areas of one palette row. */
struct PaletteRowAreas {
    juce::Rectangle<int> label;
    juce::Rectangle<int> shortcut;
    juce::Rectangle<int> detail;
};

/** Width of the label column. An available row gives the label the width its text needs, up to
    three fifths of the row, so the description column takes the rest. An unavailable row gives the
    label whatever its reason and shortcut do not need, so the reason stays whole and the name is cut. */
int paletteLabelWidth(int rowWidth,
                      bool available,
                      const juce::String& labelText,
                      const juce::Font& labelFont,
                      const juce::String& detailText,
                      const juce::Font& detailFont,
                      const juce::String& shortcut,
                      const juce::Font& shortcutFont)
{
    const int gap = static_cast<int>(norma::core::space::s8);

    if (available)
        return juce::jmin(rowWidth * 3 / 5,
                          juce::GlyphArrangement::getStringWidthInt(labelFont, labelText) + 2 * gap);

    const int shortcutWidth = shortcut.isEmpty()
                                  ? 0
                                  : juce::GlyphArrangement::getStringWidthInt(shortcutFont, shortcut) + gap;
    const int reasonWidth = juce::GlyphArrangement::getStringWidthInt(detailFont, detailText);

    // Insets and gaps around the shortcut and the reason.
    return juce::jmax(0, rowWidth - (reasonWidth + shortcutWidth + 4 * gap));
}

PaletteRowAreas splitPaletteRow(juce::Rectangle<int> row,
                                bool available,
                                const juce::String& labelText,
                                const juce::Font& labelFont,
                                const juce::String& detailText,
                                const juce::String& shortcut,
                                const juce::Font& detailFont,
                                const juce::Font& shortcutFont)
{
    const int gap = static_cast<int>(norma::core::space::s8);
    const int labelWidth = paletteLabelWidth(row.getWidth(), available, labelText, labelFont,
                                             detailText, detailFont, shortcut, shortcutFont);

    PaletteRowAreas areas;
    areas.label = row.removeFromLeft(labelWidth).reduced(gap, 0);
    areas.detail = row;
    areas.detail.removeFromRight(gap);

    if (shortcut.isNotEmpty())
    {
        areas.shortcut = areas.detail.removeFromRight(juce::GlyphArrangement::getStringWidthInt(shortcutFont,
                                                                                                shortcut));
        areas.detail.removeFromRight(gap);
    }

    return areas;
}

} // namespace

/** Reports mouse presses on the parent so a click outside the palette can close it. */
class CommandPaletteOverlay::OutsideClickWatcher final : public juce::MouseListener {
public:
    std::function<void(const juce::MouseEvent&)> onMouseDown;

    void mouseDown(const juce::MouseEvent& event) override
    {
        if (onMouseDown)
            onMouseDown(event);
    }
};

CommandPaletteOverlay::CommandPaletteOverlay(AudioSession& sessionToUse,
                                             commands::CommandRegistry& registryToUse,
                                             Appearance appearanceToUse)
    : session(sessionToUse),
      registry(registryToUse),
      appearance(appearanceToUse)
{
    laf.setAppearance(appearance);
    setLookAndFeel(&laf);
    setAlwaysOnTop(true);
    setInterceptsMouseClicks(true, true);
    setWantsKeyboardFocus(true);

    queryEditor.setComponentID("kantus.commandPalette.search");
    queryEditor.setFont(laf.makeFont(norma::core::text::body));
    queryEditor.setJustification(juce::Justification::centredLeft);
    applyQueryEditorColours();
    queryEditor.onTextChange = [this] { refreshFilter(); };
    queryEditor.addKeyListener(this);
    addAndMakeVisible(queryEditor);

    rebuildItems();
    setVisible(false);
}

CommandPaletteOverlay::~CommandPaletteOverlay()
{
    stopWatchingOutsideClicks();
    queryEditor.removeKeyListener(this);
    setLookAndFeel(nullptr);
}

void CommandPaletteOverlay::setAppearance(Appearance newAppearance)
{
    appearance = newAppearance;
    laf.setAppearance(appearance);
    applyQueryEditorColours();
    repaint();
}

void CommandPaletteOverlay::lookAndFeelChanged()
{
    applyQueryEditorColours();
    repaint();
}

void CommandPaletteOverlay::applyQueryEditorColours()
{
    queryEditor.setTextToShowWhenEmpty("Search commands, tracks, markers and plugins",
                                       laf.findColour(juce::TextEditor::textColourId));
    queryEditor.setColour(juce::TextEditor::backgroundColourId,
                          laf.findColour(juce::TextEditor::backgroundColourId));
    queryEditor.setColour(juce::TextEditor::outlineColourId,
                          laf.findColour(juce::TextEditor::outlineColourId));
    queryEditor.setColour(juce::TextEditor::focusedOutlineColourId,
                          laf.findColour(juce::TextEditor::focusedOutlineColourId));
}

void CommandPaletteOverlay::rebuildItems()
{
    items.clear();
    auto& edit = session.getEdit();

    for (const auto& command : registry.all())
    {
        Item item;
        item.kind = Kind::command;
        item.id = command.id;
        item.label = command.label;
        item.detail = command.category + (command.description.isNotEmpty()
                                              ? "  " + command.description
                                              : juce::String());
        item.shortcut = shortcutsText(registry, command.id);
        items.push_back(item);
    }

    const auto tracks = te::getAudioTracks(edit);

    for (int i = 0; i < tracks.size(); ++i)
    {
        auto* track = tracks[i];

        if (track == nullptr)
            continue;

        Item item;
        item.kind = Kind::track;
        item.id = track->itemID.toString();
        item.label = track->getName();
        item.detail = ProjectController::isMidiTrack(*track) ? "MIDI track" : "Audio track";
        item.trackIndex = i;
        items.push_back(item);
    }

    for (const auto& marker : MarkerController::getMarkers(edit))
    {
        Item item;
        item.kind = Kind::marker;
        item.id = juce::String(marker.markerId);
        item.label = marker.name;
        item.detail = "Marker at bar " + juce::String(
            tempoGrid::barNumberForBeat(edit.tempoSequence, marker.startBeat));
        item.markerBeat = marker.startBeat;
        items.push_back(item);
    }

    auto addEffect = [this](const BuiltInEffectInfo& effect) {
        Item item;
        item.kind = Kind::plugin;
        item.id = effect.xmlTypeName;
        item.label = effect.displayName;
        item.detail = effect.category + "  " + effect.shortHint;
        items.push_back(item);
    };

    for (const auto& effect : effectPickerCatalog())
        addEffect(effect);

    auto& host = session.getPluginHostManager();

    for (const auto& description : host.getAvailableEffects())
    {
        Item item;
        item.kind = Kind::plugin;
        item.id = description.createIdentifierString();
        item.label = description.name;
        item.detail = "VST3  " + description.manufacturerName;
        items.push_back(item);
    }

    refreshFilter();
}

int CommandPaletteOverlay::fuzzyScore(const juce::String& query, const juce::String& text)
{
    const auto needle = query.trim().toLowerCase();
    const auto haystack = text.toLowerCase();

    if (needle.isEmpty())
        return 0;

    if (haystack.isEmpty())
        return -1;

    int score = 0;
    int haystackIndex = 0;
    int previousMatch = -2;

    for (int i = 0; i < needle.length(); ++i)
    {
        const auto wanted = needle[i];
        bool found = false;

        while (haystackIndex < haystack.length())
        {
            const auto candidate = haystack[haystackIndex];

            if (candidate == wanted)
            {
                score += 1;

                if (haystackIndex == previousMatch + 1)
                    score += 3;

                if (haystackIndex == 0
                    || ! juce::CharacterFunctions::isLetterOrDigit(haystack[haystackIndex - 1]))
                    score += 2;

                previousMatch = haystackIndex++;
                found = true;
                break;
            }

            ++haystackIndex;
        }

        if (! found)
            return -1;
    }

    // Prefer shorter labels and earlier matches.
    score -= juce::jmax(0, haystack.length() - needle.length()) / 8;
    return score;
}

const std::vector<CommandPaletteOverlay::Item>& CommandPaletteOverlay::filteredItems() const noexcept
{
    return filtered;
}

void CommandPaletteOverlay::refreshFilter()
{
    const auto query = getQuery().trim();
    filtered.clear();

    if (query.isEmpty())
    {
        filtered.assign(items.begin(), items.end());
    }
    else
    {
        std::vector<std::pair<int, Item>> scored;

        for (const auto& item : items)
        {
            const int labelScore = fuzzyScore(query, item.label);
            const int detailScore = fuzzyScore(query, item.detail);
            const int shortcutScore = fuzzyScore(query, item.shortcut);
            const int score = labelScore >= 0 ? labelScore * 2
                                              : (detailScore >= 0 ? detailScore
                                                                  : (shortcutScore >= 0 ? shortcutScore : -1));

            if (score >= 0)
                scored.emplace_back(score, item);
        }

        std::stable_sort(scored.begin(), scored.end(),
                         [](const auto& a, const auto& b) { return a.first > b.first; });

        for (auto& entry : scored)
            filtered.push_back(std::move(entry.second));
    }

    totalMatchCount = static_cast<int>(filtered.size());

    if (filtered.size() > kMaxResults)
        filtered.resize(kMaxResults);

    selectedIndex = juce::jlimit(0, juce::jmax(0, static_cast<int>(filtered.size()) - 1),
                                selectedIndex);
    ensureSelectedRowVisible();
    repaint();
}

void CommandPaletteOverlay::setQueryForTest(const juce::String& query)
{
    queryEditor.setText(query, true);
    refreshFilter();
}

juce::String CommandPaletteOverlay::getQuery() const
{
    return queryEditor.getText();
}

void CommandPaletteOverlay::moveSelection(int delta)
{
    if (filtered.empty())
        return;

    const int count = static_cast<int>(filtered.size());
    selectedIndex = (selectedIndex + delta) % count;

    if (selectedIndex < 0)
        selectedIndex += count;

    ensureSelectedRowVisible();
    repaint();
}

const CommandPaletteOverlay::Item* CommandPaletteOverlay::getSelectedItem() const
{
    if (selectedIndex < 0 || selectedIndex >= static_cast<int>(filtered.size()))
        return nullptr;

    return &filtered[static_cast<std::size_t>(selectedIndex)];
}

void CommandPaletteOverlay::activateSelectedForTest()
{
    activateCurrent();
}

void CommandPaletteOverlay::setStatus(const juce::String& text)
{
    statusText = text;
    repaint();
}

bool CommandPaletteOverlay::isItemAvailable(const Item& item) const
{
    return item.kind != Kind::command || registry.isEnabled(item.id);
}

void CommandPaletteOverlay::activateCurrent()
{
    const auto* selectedItem = getSelectedItem();

    if (selectedItem == nullptr)
        return;

    // Copy first: a command may rebuild or close the palette while it runs.
    const Item item = *selectedItem;

    switch (item.kind)
    {
        case Kind::command:
            if (! registry.invoke(item.id))
            {
                setStatus(kUnavailableStatus);
                return;
            }
            break;

        case Kind::track:
            if (onTrackChosen)
                onTrackChosen(item.trackIndex);
            break;

        case Kind::marker:
            session.setPositionBeats(item.markerBeat);
            break;

        case Kind::plugin:
            if (onPluginChosen)
                onPluginChosen(item.id);
            break;
    }

    close();
}

void CommandPaletteOverlay::open()
{
    previousFocus = juce::Component::getCurrentlyFocusedComponent();
    rebuildItems();
    queryEditor.clear();
    queryEditor.setText({}, false);
    selectedIndex = 0;
    firstVisibleRow = 0;
    statusText.clear();
    setVisible(true);
    toFront(true);
    resized();
    startWatchingOutsideClicks();

    if (getParentComponent() != nullptr)
        queryEditor.grabKeyboardFocus();
}

void CommandPaletteOverlay::close()
{
    stopWatchingOutsideClicks();
    setVisible(false);

    if (previousFocus != nullptr)
        previousFocus->grabKeyboardFocus();
}

void CommandPaletteOverlay::startWatchingOutsideClicks()
{
    stopWatchingOutsideClicks();

    auto* parent = getParentComponent();

    if (parent == nullptr)
        return;

    if (outsideClickWatcher == nullptr)
    {
        outsideClickWatcher = std::make_unique<OutsideClickWatcher>();

        juce::Component::SafePointer<CommandPaletteOverlay> safeThis(this);
        outsideClickWatcher->onMouseDown = [safeThis](const juce::MouseEvent& event) {
            if (safeThis == nullptr || ! safeThis->isOpen())
                return;

            const juce::Component* clicked = event.eventComponent;

            if (clicked == nullptr || clicked == safeThis.getComponent() || safeThis->isParentOf(clicked))
                return;

            // Close after the mouse dispatch finishes, not inside the listener call.
            juce::MessageManager::callAsync([safeThis] {
                if (safeThis != nullptr && safeThis->isOpen())
                    safeThis->close();
            });
        };
    }

    watchedParent = parent;
    parent->addMouseListener(outsideClickWatcher.get(), true);
}

void CommandPaletteOverlay::stopWatchingOutsideClicks()
{
    if (outsideClickWatcher != nullptr && watchedParent != nullptr)
        watchedParent->removeMouseListener(outsideClickWatcher.get());

    watchedParent = nullptr;
}

juce::Rectangle<int> CommandPaletteOverlay::rowsArea() const
{
    // Layout: search field, then rows, then two footer lines (cap note and status).
    auto area = getLocalBounds().reduced(static_cast<int>(norma::core::space::s16));
    area.removeFromTop(static_cast<int>(norma::core::size::controlLg));
    area.removeFromTop(static_cast<int>(norma::core::space::s8));
    area.removeFromBottom(static_cast<int>(norma::core::space::s24) * 2);
    return area;
}

int CommandPaletteOverlay::getVisibleRowCount() const
{
    return juce::jmax(0, rowsArea().getHeight() / static_cast<int>(norma::core::size::row));
}

int CommandPaletteOverlay::rowAtPosition(juce::Point<int> position) const
{
    const auto area = rowsArea();

    if (! area.contains(position))
        return -1;

    const int index = firstVisibleRow
                      + (position.y - area.getY()) / static_cast<int>(norma::core::size::row);

    return index < static_cast<int>(filtered.size()) ? index : -1;
}

void CommandPaletteOverlay::clampFirstVisibleRow()
{
    const int count = static_cast<int>(filtered.size());
    const int visibleRows = juce::jmax(1, getVisibleRowCount());
    const int maxFirst = juce::jmax(0, count - visibleRows);
    firstVisibleRow = juce::jlimit(0, maxFirst, firstVisibleRow);
}

void CommandPaletteOverlay::ensureSelectedRowVisible()
{
    const int visibleRows = juce::jmax(1, getVisibleRowCount());

    if (selectedIndex < firstVisibleRow)
        firstVisibleRow = selectedIndex;
    else if (selectedIndex >= firstVisibleRow + visibleRows)
        firstVisibleRow = selectedIndex - visibleRows + 1;

    clampFirstVisibleRow();
}

void CommandPaletteOverlay::resized()
{
    auto bounds = getLocalBounds().reduced(static_cast<int>(norma::core::space::s16));
    bounds.setHeight(juce::jmax(static_cast<int>(norma::core::size::controlLg),
                                bounds.getHeight()));
    queryEditor.setBounds(bounds.removeFromTop(static_cast<int>(norma::core::size::controlLg))
                              .reduced(static_cast<int>(norma::core::space::s8), 0));
    ensureSelectedRowVisible();
}

void CommandPaletteOverlay::paint(juce::Graphics& graphics)
{
    // Read the live palette, so the rows follow a switch made after the palette was built.
    const auto& theme = laf.theme();
    auto card = getLocalBounds().toFloat().reduced(norma::core::border::width);
    const float corner = norma::core::radius::lg;

    graphics.setColour(colour(theme.surface_overlay));
    graphics.fillRoundedRectangle(card, corner);

    graphics.setColour(colour(theme.line_edge));
    graphics.drawRoundedRectangle(card, corner, norma::core::border::width);

    const int rowHeight = static_cast<int>(norma::core::size::row);
    const int count = static_cast<int>(filtered.size());
    const int visibleRows = getVisibleRowCount();
    auto rows = rowsArea();

    for (int slot = 0; slot < visibleRows; ++slot)
    {
        const int i = firstVisibleRow + slot;

        if (i >= count)
            break;

        const auto& item = filtered[static_cast<std::size_t>(i)];
        const bool selected = i == selectedIndex;
        const bool available = isItemAvailable(item);
        juce::Rectangle<int> row(rows.getX(), rows.getY() + slot * rowHeight, rows.getWidth(), rowHeight);

        if (selected)
        {
            graphics.setColour(colour(theme.state_selected));
            graphics.fillRoundedRectangle(row.toFloat().reduced(norma::core::space::s2),
                                          norma::core::radius::sm);
        }

        const auto detailText = available ? item.detail : juce::String(kUnavailableDetail);
        const auto labelFont = laf.makeFont(norma::core::text::strong);
        const auto detailFont = laf.makeFont(norma::core::text::label);
        const auto shortcutFont = laf.makeFont(norma::core::text::label, true);
        const auto areas = splitPaletteRow(row, available, item.label, labelFont, detailText,
                                           item.shortcut, detailFont, shortcutFont);

        graphics.setColour(colour(! available ? theme.text_disabled
                                              : (selected ? theme.accent_text : theme.text_primary)));
        graphics.setFont(labelFont);
        graphics.drawText(item.label, areas.label, juce::Justification::centredLeft, true);

        const auto metaColour = colour(available ? theme.text_tertiary : theme.text_disabled);

        if (item.shortcut.isNotEmpty())
        {
            graphics.setColour(metaColour);
            graphics.setFont(shortcutFont);
            graphics.drawText(item.shortcut, areas.shortcut, juce::Justification::centredRight, true);
        }

        graphics.setColour(metaColour);
        graphics.setFont(detailFont);
        graphics.drawText(detailText, areas.detail, juce::Justification::centredRight, true);
    }

    if (filtered.empty())
    {
        graphics.setColour(colour(theme.text_tertiary));
        graphics.setFont(laf.makeFont(norma::core::text::body));
        graphics.drawText("No matching commands, tracks, markers or plugins.",
                          rows.removeFromTop(rowHeight),
                          juce::Justification::centred, true);
    }

    auto footer = getLocalBounds().reduced(static_cast<int>(norma::core::space::s16));
    const auto statusLine = footer.removeFromBottom(static_cast<int>(norma::core::space::s24));
    const auto capLine = footer.removeFromBottom(static_cast<int>(norma::core::space::s24));

    if (totalMatchCount > count)
    {
        graphics.setColour(colour(theme.text_tertiary));
        graphics.setFont(laf.makeFont(norma::core::text::label));
        graphics.drawText("Showing " + juce::String(count) + " of "
                              + juce::String(totalMatchCount) + ". Type to narrow the list.",
                          capLine, juce::Justification::centredLeft, true);
    }

    if (statusText.isNotEmpty())
    {
        graphics.setColour(colour(theme.text_secondary));
        graphics.setFont(laf.makeFont(norma::core::text::label));
        graphics.drawText(statusText, statusLine, juce::Justification::centredLeft, true);
    }
}

bool CommandPaletteOverlay::detailTextFitsForTest(int index) const
{
    if (index < 0 || index >= static_cast<int>(filtered.size()))
        return false;

    const auto& item = filtered[static_cast<std::size_t>(index)];
    const bool available = isItemAvailable(item);
    const auto rows = rowsArea();
    const auto row = juce::Rectangle<int>(rows.getX(), rows.getY(), rows.getWidth(),
                                          static_cast<int>(norma::core::size::row));
    const auto detailText = available ? item.detail : juce::String(kUnavailableDetail);
    const auto labelFont = laf.makeFont(norma::core::text::strong);
    const auto detailFont = laf.makeFont(norma::core::text::label);
    const auto shortcutFont = laf.makeFont(norma::core::text::label, true);
    const auto areas = splitPaletteRow(row, available, item.label, labelFont, detailText,
                                       item.shortcut, detailFont, shortcutFont);

    return ! text_fit::isCut(detailText, detailFont, static_cast<float>(areas.detail.getWidth()));
}

void CommandPaletteOverlay::mouseMove(const juce::MouseEvent& event)
{
    const int row = rowAtPosition(event.getPosition());

    if (row >= 0 && row != selectedIndex)
    {
        selectedIndex = row;
        repaint();
    }
}

void CommandPaletteOverlay::mouseDown(const juce::MouseEvent& event)
{
    const int row = rowAtPosition(event.getPosition());

    if (row < 0)
        return;

    selectedIndex = row;
    activateCurrent();
}

void CommandPaletteOverlay::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (wheel.deltaY == 0.0f)
        return;

    firstVisibleRow += wheel.deltaY > 0.0f ? -kRowsPerWheelStep : kRowsPerWheelStep;
    clampFirstVisibleRow();
    repaint();
}

bool CommandPaletteOverlay::keyPressed(const juce::KeyPress& key,
                                       juce::Component* originatingComponent)
{
    juce::ignoreUnused(originatingComponent);

    if (! isOpen())
        return false;

    if (key == juce::KeyPress::escapeKey)
    {
        close();
        return true;
    }

    if (key == juce::KeyPress::returnKey)
    {
        activateCurrent();
        return true;
    }

    if (key.getKeyCode() == juce::KeyPress::upKey || key.getKeyCode() == juce::KeyPress::downKey)
    {
        moveSelection(key.getKeyCode() == juce::KeyPress::upKey ? -1 : 1);
        return true;
    }

    if (key.getKeyCode() == juce::KeyPress::homeKey)
    {
        selectedIndex = 0;
        ensureSelectedRowVisible();
        repaint();
        return true;
    }

    if (key.getKeyCode() == juce::KeyPress::endKey)
    {
        selectedIndex = juce::jmax(0, static_cast<int>(filtered.size()) - 1);
        ensureSelectedRowVisible();
        repaint();
        return true;
    }

    return false;
}

} // namespace kantus
