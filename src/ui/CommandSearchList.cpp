#include "ui/CommandSearchList.h"

#include "engine/AudioSession.h"
#include "engine/BuiltInEffects.h"
#include "engine/MarkerController.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/TempoGrid.h"
#include "engine/UserSettingsStore.h"
#include "ui/CommandRegistry.h"
#include "ui/TextFit.h"
#include "ui/UiSettingsFile.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace kantus {

namespace te = tracktion;

namespace {

constexpr std::size_t kMaxResults = 60;
constexpr int kRowsPerWheelStep = 3;
constexpr int kMaxVisibleRows = 9;
constexpr int kRecentCommands = 5;
/** What works now comes before what doesn't, unless the other one is clearly meant. */
constexpr int kUnavailablePenalty = 250;
const char* const kRecentTag = "RecentCommands";
/** A command is marked before Auris once this many letters begin its name. */
constexpr int kLettersThatNameACommand = 3;
const char* const kUnavailableStatus = "This does not work right now.";
const char* const kUnavailableDetail = "Not right now";
const char* const kBusyDetail = "Auris is still working";
const char* const kEnterDetail = "Enter";
const char* const kTryDetail = "Try it";

int px(float value) noexcept { return static_cast<int>(value); }

juce::StringArray wordsOf(const juce::String& text)
{
    auto words = juce::StringArray::fromTokens(text.toLowerCase(), " \t.,;:!?()/-", "\"");
    words.removeEmptyStrings();
    return words;
}

/** Words people type for a word Kantus uses in its names. */
juce::String nameWordFor(const juce::String& word)
{
    static const std::array<std::pair<const char*, const char*>, 8> same { {
        { "add", "new" }, { "create", "new" }, { "make", "new" }, { "remove", "delete" }, { "erase", "delete" },
        { "export", "bounce" }, { "render", "bounce" }, { "loop", "cycle" },
    } };

    for (const auto& [typed, name] : same)
        if (word == typed)
            return name;

    return {};
}

/** True when every wanted word begins one of the words on offer. */
bool everyWordBegins(const juce::StringArray& wanted, const juce::StringArray& offered)
{
    for (const auto& word : wanted) {
        const auto other = nameWordFor(word);
        bool found = false;

        for (const auto& candidate : offered)
            if (candidate.startsWith(word) || (other.isNotEmpty() && candidate == other)) {
                found = true;
                break;
            }

        if (! found)
            return false;
    }

    return ! wanted.isEmpty();
}

/** "Export" for "Bounce...": the whole name in another word. */
bool isCalledDifferently(const juce::String& typed, const CommandSearchList::Item& item)
{
    const auto name = nameWordFor(typed.toLowerCase());
    return name.isNotEmpty() && name.equalsIgnoreCase(item.label.trimCharactersAtEnd("."));
}

/** True when the words typed are the start of this item's name, so Enter means the item. */
bool isNamedBy(const juce::String& query, const CommandSearchList::Item& item)
{
    const auto typed = query.trim();
    return typed.length() >= kLettersThatNameACommand
           && (isCalledDifferently(typed, item) || item.label.startsWithIgnoreCase(typed) || item.name.startsWithIgnoreCase(typed));
}

/** True when the words typed are the whole name, with or without the dots of a window. */
bool isExactlyNamed(const juce::String& typed, const CommandSearchList::Item& item)
{
    return typed.equalsIgnoreCase(item.name.trimCharactersAtEnd(".")) || typed.equalsIgnoreCase(item.label.trimCharactersAtEnd("."));
}

juce::String shortcutsText(const commands::CommandRegistry& registry, const juce::String& id)
{
    juce::StringArray parts;

    for (const auto& key : registry.effectiveShortcuts(id))
        parts.add(commands::CommandRegistry::keyPressToText(key));

    return parts.joinIntoString(", ");
}

/** Label, shortcut and detail areas of one row. */
struct RowAreas {
    juce::Rectangle<int> label;
    juce::Rectangle<int> shortcut;
    juce::Rectangle<int> detail;
};

/** The names share one column, so the descriptions line up. A whole sentence takes the row and
    leaves the words at its right the width they need. */
RowAreas splitRow(juce::Rectangle<int> row, int labelColumn, bool wholeSentence, const juce::String& detailText,
                  const juce::String& shortcut, const juce::Font& detailFont, const juce::Font& shortcutFont)
{
    const int gap = px(norma::core::space::s8);
    const int labelWidth = wholeSentence
                               ? juce::jmax(0, row.getWidth() - juce::GlyphArrangement::getStringWidthInt(detailFont, detailText) - 3 * gap)
                               : labelColumn;

    RowAreas areas;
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

/** A row that says a whole sentence, and gives it the width. */
bool isWholeSentence(const CommandSearchList::Item& item)
{
    return item.kind == CommandSearchList::Kind::ask || item.kind == CommandSearchList::Kind::request
           || item.kind == CommandSearchList::Kind::example || item.kind == CommandSearchList::Kind::everything;
}

/** The words at the right of a row: what it does, or why it cannot run now. */
juce::String detailFor(const CommandSearchList::Item& item, bool available, bool marked)
{
    if (item.kind == CommandSearchList::Kind::example || item.kind == CommandSearchList::Kind::everything)
        return marked && item.kind == CommandSearchList::Kind::example ? kTryDetail : "";

    if (available)
        return isWholeSentence(item) ? (marked ? kEnterDetail : "") : (item.detail.isNotEmpty() ? item.detail : item.group);

    return item.kind == CommandSearchList::Kind::ask ? kBusyDetail : kUnavailableDetail;
}

} // namespace

CommandSearchList::CommandSearchList(AudioSession& sessionToUse,
                                     commands::CommandRegistry& registryToUse,
                                     NormaLookAndFeel& lookAndFeel)
    : session(sessionToUse),
      registry(registryToUse),
      laf(lookAndFeel)
{
    setComponentID("kantus.askLine.list");
    setLookAndFeel(&laf);
    setAlwaysOnTop(true);
    // The ask line keeps the keyboard while a row is clicked.
    setWantsKeyboardFocus(false);
    setMouseClickGrabsKeyboardFocus(false);
    setVisible(false);
}

void CommandSearchList::rebuildItems()
{
    items.clear();
    auto& edit = session.getEdit();

    for (const auto& command : registry.all())
    {
        // A command that needs a number or a name to work can only be sent by a program.
        if (command.needsArguments)
            continue;

        Item item;
        item.kind = Kind::command;
        item.id = command.id;
        item.label = registry.displayLabel(command.id);
        item.name = command.label;
        item.detail = command.description;
        item.group = command.category;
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
        item.detail = juce::String(marker.kind == MarkerController::Kind::flag ? "Marker" : "Section") + " at bar " + juce::String(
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

int CommandSearchList::fuzzyScore(const juce::String& query, const juce::String& text)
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

int CommandSearchList::matchScore(const juce::String& query, const Item& item)
{
    const auto typed = query.trim();

    if (typed.isEmpty())
        return 0;

    if (isExactlyNamed(typed, item))
        return 1100;

    if (isCalledDifferently(typed, item))
        return 1050;

    if (item.label.startsWithIgnoreCase(typed))
        return 1000 - juce::jmin(400, item.label.length() - typed.length());

    if (item.shortcut.isNotEmpty() && item.shortcut.containsIgnoreCase(typed)
        && typed.length() > 1)
        return 550;

    const auto wanted = wordsOf(typed);
    const auto name = wordsOf(item.label);

    if (everyWordBegins(wanted, name))
        return 500 - juce::jmin(100, item.label.length());

    auto everything = name;
    everything.addArray(wordsOf(item.group));
    everything.addArray(wordsOf(item.detail));

    if (everyWordBegins(wanted, everything))
        return 300 - juce::jmin(100, item.label.length());

    // One short word may leave letters out. A sentence never matches this way.
    if (wanted.size() == 1 && typed.length() <= 6)
        if (const int loose = fuzzyScore(typed, item.label); loose * 2 >= typed.length() * 5)
            return juce::jmin(199, 100 + loose);

    return -1;
}

void CommandSearchList::refreshFilter()
{
    const int rowsBefore = static_cast<int>(filtered.size());
    const auto typed = query.trim();
    filtered.clear();
    bool namesACommand = false;

    if (! exampleItems.empty()) {
        filtered = exampleItems;
        totalMatchCount = static_cast<int>(filtered.size());
        selectedIndex = -1;
        firstVisibleRow = 0;
        request.reset();
        repaint();
        if (rowsBefore != totalMatchCount && onHeightChanged)
            onHeightChanged();
        return;
    }

    if (typed.isEmpty())
    {
        const auto recent = recentCommands();
        for (const auto& id : recent)
            for (const auto& item : items)
                if (item.kind == Kind::command && item.id == id && isItemAvailable(item))
                    filtered.push_back(item);
        for (const auto& item : items)
            if (isItemAvailable(item) && ! (item.kind == Kind::command && recent.contains(item.id)))
                filtered.push_back(item);
    }
    else
    {
        std::vector<std::pair<int, const Item*>> scored;

        for (const auto& item : items)
            if (const int score = matchScore(typed, item); score >= 0)
                scored.emplace_back(score - (isItemAvailable(item) || item.label.equalsIgnoreCase(typed) ? 0 : kUnavailablePenalty), &item);

        std::stable_sort(scored.begin(), scored.end(),
                         [](const auto& a, const auto& b) { return a.first > b.first; });

        for (const auto& entry : scored)
            filtered.push_back(*entry.second);

        namesACommand = ! filtered.empty() && isNamedBy(typed, filtered.front())
                        && isItemAvailable(filtered.front());
    }

    totalMatchCount = static_cast<int>(filtered.size());

    if (filtered.size() > kMaxResults)
        filtered.resize(kMaxResults);

    selectedIndex = 0;

    request.reset();

    if (typed.isNotEmpty() && ! namesACommand && understand)
        request = understand(typed);

    if (request.has_value() && request->isGuess && ! filtered.empty())
        request.reset();

    reason.clear();
    if (request.has_value() && request->nothingToDo) {
        reason = request->says;
        request.reset();
    }

    if (request.has_value())
    {
        Item plain;
        plain.kind = Kind::request;
        plain.id = "request";
        plain.label = request->says;
        filtered.insert(filtered.begin(), std::move(plain));
    }

    if (typed.isNotEmpty() && askRow != AskRow::none)
    {
        Item ask;
        ask.kind = Kind::ask;
        ask.id = "ask";
        ask.label = "Ask Auris: " + typed;
        filtered.insert(filtered.begin(), std::move(ask));

        // The marked row is what Enter does: the command whose name was typed, what Kantus can do
        // at once, else Auris. New music goes to Auris, who can also write chords and sections.
        if (namesACommand || (request.has_value() && (! request->usesMagenta || askRow == AskRow::busy)))
            selectedIndex = 1;
    }

    firstVisibleRow = 0;
    ensureSelectedRowVisible();
    repaint();

    if (rowsBefore != static_cast<int>(filtered.size()) && onHeightChanged)
        onHeightChanged();
}

void CommandSearchList::setQuery(const juce::String& newQuery)
{
    query = newQuery;
    exampleItems.clear();
    statusText.clear();
    refreshFilter();
}

void CommandSearchList::setAskRow(AskRow newState)
{
    if (askRow == newState)
        return;

    askRow = newState;

    if (isOpen())
        refreshFilter();
}

void CommandSearchList::moveSelection(int delta)
{
    if (filtered.empty())
        return;

    const int count = static_cast<int>(filtered.size());
    selectedIndex = selectedIndex < 0 ? (delta > 0 ? 0 : count - 1) : (selectedIndex + delta) % count;

    if (selectedIndex < 0)
        selectedIndex += count;

    ensureSelectedRowVisible();
    repaint();
}

const CommandSearchList::Item* CommandSearchList::getSelectedItem() const
{
    if (selectedIndex < 0 || selectedIndex >= static_cast<int>(filtered.size()))
        return nullptr;

    return &filtered[static_cast<std::size_t>(selectedIndex)];
}

void CommandSearchList::setStatus(const juce::String& text)
{
    statusText = text;
    repaint();
}

bool CommandSearchList::isItemAvailable(const Item& item) const
{
    if (item.kind == Kind::ask)
        return askRow == AskRow::ready;

    return item.kind != Kind::command || registry.isEnabled(item.id);
}

bool CommandSearchList::activateSelected()
{
    const auto* selectedItem = getSelectedItem();

    if (selectedItem == nullptr)
        return false;

    // Copy first: a command may rebuild or close the list while it runs.
    const Item item = *selectedItem;
    const auto words = query.trim();

    if (! isItemAvailable(item))
    {
        setStatus(item.kind == Kind::ask ? kBusyDetail : kUnavailableStatus);
        return false;
    }

    if (item.kind == Kind::example || item.kind == Kind::everything)
    {
        if (item.kind == Kind::example && onExample)
            onExample(item.label);
        else if (item.kind == Kind::everything && onEverything)
            onEverything();
        return true;
    }

    // The line lets go of the keyboard first, so a command that opens a window or a text field
    // keeps the focus it takes.
    juce::Component::SafePointer<CommandSearchList> safeThis(this);

    const auto plain = request;

    if (onDone)
        onDone();

    if (safeThis == nullptr)
        return true;

    switch (item.kind)
    {
        case Kind::ask:
            if (onAsk)
                onAsk(words);
            break;

        case Kind::request:
            if (onRequest && plain.has_value())
                onRequest(*plain);
            break;

        case Kind::command:
            rememberCommand(item.id);
            if (registry.invoke(item.id) && onCommandRun)
                onCommandRun(item.id);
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

        case Kind::example:
        case Kind::everything:
            break; // done above, with the keyboard still in the line
    }

    return true;
}

juce::StringArray CommandSearchList::recentCommands()
{
    const auto section = UserSettingsStore::readChildCopy(ui_settings::file(), kRecentTag);
    auto ids = section != nullptr ? juce::StringArray::fromTokens(section->getStringAttribute("ids"), ",", {}) : juce::StringArray();
    ids.removeEmptyStrings();
    return ids;
}

void CommandSearchList::rememberCommand(const juce::String& id)
{
    auto ids = recentCommands();
    ids.removeString(id);
    ids.insert(0, id);
    ids.removeRange(kRecentCommands, ids.size());
    UserSettingsStore::updateChild(ui_settings::file(), kRecentTag,
                                   [&ids](juce::XmlElement& section) { section.setAttribute("ids", ids.joinIntoString(",")); });
}

int CommandSearchList::labelColumnWidth() const
{
    const auto font = laf.makeFont(norma::core::text::strong);
    int widest = 0;
    for (const auto& item : filtered)
        if (! isWholeSentence(item))
            widest = juce::jmax(widest, juce::GlyphArrangement::getStringWidthInt(font, item.label));

    const int row = rowsArea().getWidth();
    return juce::jlimit(row / 4, row / 2, widest + 3 * px(norma::core::space::s8));
}

void CommandSearchList::open(const juce::String& newQuery)
{
    rebuildItems();
    setQuery(newQuery);
    setVisible(true);
    toFront(false);
}

bool CommandSearchList::openExamples()
{
    const auto offered = examples ? examples() : std::vector<Example>();
    if (offered.empty())
        return false;

    query.clear();
    statusText.clear();
    exampleItems.clear();
    for (const auto& example : offered) {
        Item item;
        item.kind = Kind::example;
        item.id = "example";
        item.label = example.words;
        item.magenta = example.magenta;
        exampleItems.push_back(std::move(item));
    }
    Item everything;
    everything.kind = Kind::everything;
    everything.id = "everything";
    everything.label = "All commands";
    exampleItems.push_back(std::move(everything));

    refreshFilter();
    setVisible(true);
    toFront(false);
    return true;
}

void CommandSearchList::close()
{
    exampleItems.clear();
    statusText.clear();
    setVisible(false);
}

juce::String CommandSearchList::footerText() const
{
    if (statusText.isNotEmpty())
        return statusText;

    if (reason.isNotEmpty() && query.trim().isNotEmpty())
        return reason;

    if (askRow == AskRow::none && query.trim().isNotEmpty() && ! request.has_value())
        return filtered.empty() ? "Auris isn't connected, and Kantus doesn't know this one. Try \"tempo 92\" or \"add a funky bass\"."
                                : "Auris isn't connected. Kantus knows commands and short requests, such as \"tempo 92\".";

    if (! exampleItems.empty())
        return "Say it your own way, or pick one and change it.";

    if (query.trim().isEmpty())
        return "Type to find a command, a track, a marker or an effect.";

    if (totalMatchCount > static_cast<int>(kMaxResults))
        return "Showing " + juce::String(static_cast<int>(kMaxResults)) + " of "
               + juce::String(totalMatchCount) + ". Type to find yours.";

    return {};
}

int CommandSearchList::preferredHeight(int maxHeight) const
{
    const int rowHeight = px(norma::core::size::row);
    const int frame = 2 * px(norma::core::space::s8);
    const int footer = footerText().isNotEmpty() ? px(norma::core::space::s24) : 0;
    const int room = juce::jmax(rowHeight, maxHeight - frame - footer);
    const int rows = juce::jlimit(filtered.empty() ? 0 : 1,
                                  juce::jmin(kMaxVisibleRows, juce::jmax(1, room / rowHeight)),
                                  static_cast<int>(filtered.size()));
    return rows * rowHeight + frame + footer;
}

juce::Rectangle<int> CommandSearchList::rowsArea() const
{
    auto area = getLocalBounds().reduced(px(norma::core::space::s8));

    if (footerText().isNotEmpty())
        area.removeFromBottom(px(norma::core::space::s24));

    return area;
}

int CommandSearchList::getVisibleRowCount() const
{
    return juce::jmax(0, rowsArea().getHeight() / px(norma::core::size::row));
}

int CommandSearchList::rowAtPosition(juce::Point<int> position) const
{
    const auto area = rowsArea();

    if (! area.contains(position))
        return -1;

    const int index = firstVisibleRow
                      + (position.y - area.getY()) / px(norma::core::size::row);

    return index < static_cast<int>(filtered.size()) ? index : -1;
}

void CommandSearchList::clampFirstVisibleRow()
{
    const int count = static_cast<int>(filtered.size());
    const int visibleRows = juce::jmax(1, getVisibleRowCount());
    const int maxFirst = juce::jmax(0, count - visibleRows);
    firstVisibleRow = juce::jlimit(0, maxFirst, firstVisibleRow);
}

void CommandSearchList::ensureSelectedRowVisible()
{
    const int visibleRows = juce::jmax(1, getVisibleRowCount());

    if (selectedIndex < firstVisibleRow)
        firstVisibleRow = selectedIndex;
    else if (selectedIndex >= firstVisibleRow + visibleRows)
        firstVisibleRow = selectedIndex - visibleRows + 1;

    clampFirstVisibleRow();
}

void CommandSearchList::resized()
{
    ensureSelectedRowVisible();
}

void CommandSearchList::paint(juce::Graphics& graphics)
{
    const auto& theme = laf.theme();
    const auto card = getLocalBounds().toFloat().reduced(norma::core::border::width * 0.5f);
    const float corner = norma::core::radius::lg;
    const auto tint = [](std::uint32_t argb) { return NormaLookAndFeel::colour(argb); };

    graphics.setColour(tint(theme.surface_overlay));
    graphics.fillRoundedRectangle(card, corner);
    graphics.setColour(tint(theme.line_edge));
    graphics.drawRoundedRectangle(card, corner, norma::core::border::width);

    const int rowHeight = px(norma::core::size::row);
    const int count = static_cast<int>(filtered.size());
    const int visibleRows = getVisibleRowCount();
    const auto rows = rowsArea();

    const auto labelFont = laf.makeFont(norma::core::text::strong);
    const auto detailFont = laf.makeFont(norma::core::text::label);
    const auto shortcutFont = laf.makeFont(norma::core::text::label);
    const int labelColumn = labelColumnWidth();

    for (int slot = 0; slot < visibleRows; ++slot)
    {
        const int i = firstVisibleRow + slot;

        if (i >= count)
            break;

        const auto& item = filtered[static_cast<std::size_t>(i)];
        const bool selected = i == selectedIndex;
        const bool available = isItemAvailable(item);
        const bool ask = item.kind == Kind::ask;
        const bool magenta = ask || item.magenta || (item.kind == Kind::request && request.has_value() && request->usesMagenta);
        const juce::Rectangle<int> row(rows.getX(), rows.getY() + slot * rowHeight, rows.getWidth(), rowHeight);

        if (selected)
        {
            graphics.setColour(tint(theme.state_selected));
            graphics.fillRoundedRectangle(row.toFloat(), norma::core::radius::sm);
        }

        const auto detailText = detailFor(item, available, selected);
        const auto areas = splitRow(row, labelColumn, isWholeSentence(item), detailText, item.shortcut, detailFont, shortcutFont);

        // Magenta says the row goes to Auris or adds a Magenta player; everything else is the owner's own command.
        graphics.setColour(tint(! available ? theme.text_disabled
                                : magenta   ? laf.daw().ai_text
                                : selected  ? theme.accent_text
                                : item.kind == Kind::everything ? theme.text_secondary
                                            : theme.text_primary));
        graphics.setFont(labelFont);
        text_fit::drawSingleLine(graphics, item.label, areas.label, juce::Justification::centredLeft);

        const auto quiet = tint(available ? theme.text_tertiary : theme.text_disabled);

        if (item.shortcut.isNotEmpty())
        {
            graphics.setColour(quiet);
            graphics.setFont(shortcutFont);
            graphics.drawText(item.shortcut, areas.shortcut, juce::Justification::centredRight, false);
        }

        graphics.setColour(quiet);
        graphics.setFont(detailFont);
        text_fit::drawSingleLine(graphics, detailText, areas.detail,
                                 isWholeSentence(item) ? juce::Justification::centredRight : juce::Justification::centredLeft);
    }

    if (const auto footer = footerText(); footer.isNotEmpty())
    {
        const auto line = getLocalBounds().reduced(px(norma::core::space::s8))
                              .removeFromBottom(px(norma::core::space::s24))
                              .reduced(px(norma::core::space::s8), 0);
        graphics.setColour(tint(theme.text_secondary));
        graphics.setFont(detailFont);
        text_fit::drawSingleLine(graphics, footer, line, juce::Justification::centredLeft);
    }
}

bool CommandSearchList::detailTextFits(int index) const
{
    if (index < 0 || index >= static_cast<int>(filtered.size()))
        return false;

    const auto& item = filtered[static_cast<std::size_t>(index)];
    const bool available = isItemAvailable(item);
    const auto row = rowsArea().withHeight(px(norma::core::size::row));
    const auto detailText = detailFor(item, available, index == selectedIndex);
    const auto detailFont = laf.makeFont(norma::core::text::label);
    const auto areas = splitRow(row, labelColumnWidth(), isWholeSentence(item), detailText, item.shortcut, detailFont,
                                laf.makeFont(norma::core::text::label));

    return ! text_fit::isCut(detailText, detailFont, static_cast<float>(areas.detail.getWidth()));
}

void CommandSearchList::mouseMove(const juce::MouseEvent& event)
{
    const int row = rowAtPosition(event.getPosition());

    if (row >= 0 && row != selectedIndex)
    {
        selectedIndex = row;
        repaint();
    }
}

void CommandSearchList::mouseUp(const juce::MouseEvent& event)
{
    const int row = rowAtPosition(event.getPosition());

    if (row < 0)
        return;

    selectedIndex = row;
    activateSelected();
}

void CommandSearchList::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (wheel.deltaY == 0.0f)
        return;

    firstVisibleRow += wheel.deltaY > 0.0f ? -kRowsPerWheelStep : kRowsPerWheelStep;
    clampFirstVisibleRow();
    repaint();
}

} // namespace kantus
