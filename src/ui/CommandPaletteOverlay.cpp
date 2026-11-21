#include "ui/CommandPaletteOverlay.h"

#include "engine/AudioSession.h"
#include "engine/BuiltInEffects.h"
#include "engine/MarkerController.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/TempoGrid.h"
#include "ui/CommandRegistry.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace te = tracktion;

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
    queryEditor.setTextToShowWhenEmpty("Search commands, tracks, markers and plugins",
                                       laf.findColour(juce::TextEditor::textColourId));
    queryEditor.setColour(juce::TextEditor::backgroundColourId,
                          laf.findColour(juce::TextEditor::backgroundColourId));
    queryEditor.setColour(juce::TextEditor::outlineColourId,
                          laf.findColour(juce::TextEditor::outlineColourId));
    queryEditor.setColour(juce::TextEditor::focusedOutlineColourId,
                          laf.findColour(juce::TextEditor::focusedOutlineColourId));
    queryEditor.onTextChange = [this] { refreshFilter(); };
    queryEditor.addKeyListener(this);
    addAndMakeVisible(queryEditor);

    rebuildItems();
    setVisible(false);
}

CommandPaletteOverlay::~CommandPaletteOverlay()
{
    queryEditor.removeKeyListener(this);
    setLookAndFeel(nullptr);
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

    for (const auto& effect : stockEffects())
        addEffect(effect);

    for (const auto& effect : airwindowsEffects())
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

std::vector<CommandPaletteOverlay::Item> CommandPaletteOverlay::filteredItems() const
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
            const int score = labelScore >= 0 ? labelScore * 2
                                              : (detailScore >= 0 ? detailScore : -1);

            if (score >= 0)
                scored.emplace_back(score, item);
        }

        std::stable_sort(scored.begin(), scored.end(),
                         [](const auto& a, const auto& b) { return a.first > b.first; });

        for (auto& entry : scored)
            filtered.push_back(std::move(entry.second));
    }

    if (filtered.size() > 60)
        filtered.resize(60);

    selectedIndex = juce::jlimit(0, juce::jmax(0, static_cast<int>(filtered.size()) - 1),
                                selectedIndex);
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

void CommandPaletteOverlay::activateCurrent()
{
    const auto* item = getSelectedItem();

    if (item == nullptr)
        return;

    switch (item->kind)
    {
        case Kind::command:
            registry.invoke(item->id);
            break;

        case Kind::track:
            if (onTrackChosen)
                onTrackChosen(item->trackIndex);
            break;

        case Kind::marker:
            session.setPositionBeats(item->markerBeat);
            break;

        case Kind::plugin:
            if (onPluginChosen)
                onPluginChosen(item->id);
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
    setVisible(true);
    toFront(true);
    resized();

    if (getParentComponent() != nullptr)
        queryEditor.grabKeyboardFocus();
}

void CommandPaletteOverlay::close()
{
    setVisible(false);

    if (previousFocus != nullptr)
        previousFocus->grabKeyboardFocus();
}

void CommandPaletteOverlay::resized()
{
    auto bounds = getLocalBounds().reduced(static_cast<int>(norma::core::space::s16));
    bounds.setHeight(juce::jmax(static_cast<int>(norma::core::size::controlLg),
                                bounds.getHeight()));
    queryEditor.setBounds(bounds.removeFromTop(static_cast<int>(norma::core::size::controlLg))
                              .reduced(static_cast<int>(norma::core::space::s8), 0));
}

void CommandPaletteOverlay::paint(juce::Graphics& graphics)
{
    const auto palette = paletteFor(appearance);
    const auto& theme = palette.theme;
    auto card = getLocalBounds().toFloat().reduced(1.0f);
    const float corner = norma::core::radius::lg;

    graphics.setColour(colour(theme.surface_overlay));
    graphics.fillRoundedRectangle(card, corner);

    graphics.setColour(colour(theme.line_edge));
    graphics.drawRoundedRectangle(card, corner, norma::core::border::width);

    auto content = getLocalBounds().reduced(static_cast<int>(norma::core::space::s16));
    auto header = content.removeFromTop(static_cast<int>(norma::core::size::controlLg));
    juce::ignoreUnused(header);

    content.removeFromTop(static_cast<int>(norma::core::space::s8));

    const int rowHeight = static_cast<int>(norma::core::size::row);

    for (int i = 0; i < static_cast<int>(filtered.size()); ++i)
    {
        auto row = content.removeFromTop(rowHeight);

        if (row.getBottom() > getHeight() - static_cast<int>(norma::core::space::s12))
            break;

        const bool selected = i == selectedIndex;

        if (selected)
        {
            graphics.setColour(colour(theme.state_selected));
            graphics.fillRoundedRectangle(row.toFloat().reduced(2.0f),
                                          norma::core::radius::sm);
        }

        graphics.setColour(colour(selected ? theme.accent_text : theme.text_primary));
        graphics.setFont(laf.makeFont(norma::core::text::strong));
        graphics.drawText(filtered[static_cast<std::size_t>(i)].label,
                          row.removeFromLeft(row.getWidth() * 2 / 3)
                              .reduced(static_cast<int>(norma::core::space::s8), 0),
                          juce::Justification::centredLeft, true);

        graphics.setColour(colour(theme.text_tertiary));
        graphics.setFont(laf.makeFont(norma::core::text::meta));
        graphics.drawText(filtered[static_cast<std::size_t>(i)].detail,
                          row.reduced(static_cast<int>(norma::core::space::s8), 0),
                          juce::Justification::centredRight, true);
    }

    if (filtered.empty())
    {
        graphics.setColour(colour(theme.text_tertiary));
        graphics.setFont(laf.makeFont(norma::core::text::body));
        graphics.drawText("No matching commands, tracks, markers or plugins.",
                          content.removeFromTop(rowHeight),
                          juce::Justification::centred, true);
    }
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
        repaint();
        return true;
    }

    if (key.getKeyCode() == juce::KeyPress::endKey)
    {
        selectedIndex = juce::jmax(0, static_cast<int>(filtered.size()) - 1);
        repaint();
        return true;
    }

    return false;
}

} // namespace kantus
