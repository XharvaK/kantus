#include "engine/UndoScope.h"

#include "engine/AutomationController.h"

#include <tracktion_engine/tracktion_engine.h>

#include <set>

namespace kantus {

namespace te = tracktion;

namespace undo {

namespace {
thread_local int batchDepth = 0;

// A function-local thread_local, so a thread that never runs a request never makes the string.
juce::String& currentRequestTitle()
{
    thread_local juce::String title;
    return title;
}

constexpr const char* kRequestPrefix = "Auris: ";
constexpr const char* kRunPrefix = "Magenta: ";

std::function<void()> beforeChange; // message thread only

void callBeforeChange()
{
    if (! juce::MessageManager::existsAndIsCurrentThread() || ! beforeChange)
        return;

    // A copy, because the callback usually removes itself.
    const auto callback = beforeChange;
    callback();
}

int runAtTop(const juce::StringArray& names)
{
    if (names.isEmpty())
        return 0;

    int count = 1;

    if (isRunTitle(names[0]))
        while (count < names.size() && names[count] == names[0])
            ++count;

    return count;
}
}

RequestScope::RequestScope(const juce::String& title) : previous(currentRequestTitle())
{
    currentRequestTitle() = title;
}

RequestScope::~RequestScope()
{
    currentRequestTitle() = previous;
}

juce::String requestTitle()
{
    return currentRequestTitle();
}

juce::String makeRequestTitle(const juce::String& words)
{
    // The menu shows it after "Undo", so it is one short line.
    constexpr int longest = 48;
    auto line = words.replaceCharacters("\r\n\t", "   ").trim();

    while (line.contains("  "))
        line = line.replace("  ", " ");

    if (line.length() > longest) {
        const auto cut = line.substring(0, longest);
        line = (cut.containsChar(' ') ? cut.upToLastOccurrenceOf(" ", false, false) : cut)
                   .trimCharactersAtEnd(" ,.;:")
               + juce::String::charToString(static_cast<juce::juce_wchar>(0x2026));
    }

    return kRequestPrefix + (line.isNotEmpty() ? line : juce::String("changes"));
}

bool isRequestTitle(const juce::String& stepName)
{
    return stepName.startsWith(kRequestPrefix);
}

juce::String makeRunTitle(const juce::UndoManager& undoManager, const juce::String& what)
{
    const auto taken = undoManager.getUndoDescriptions();
    const auto again = undoManager.getRedoDescriptions();
    auto title = kRunPrefix + what;
    for (int number = 2; taken.contains(title) || again.contains(title); ++number)
        title = kRunPrefix + what + " (" + juce::String(number) + ")";
    return title;
}

bool isRunTitle(const juce::String& stepName)
{
    return isRequestTitle(stepName) || stepName.startsWith(kRunPrefix);
}

void nameTransaction(te::Edit& edit, const juce::String& label)
{
    const auto& title = currentRequestTitle();
    edit.getUndoManager().setCurrentTransactionName(title.isNotEmpty() ? title : label);
}

int stepsInOneUndo(const juce::UndoManager& undoManager)
{
    return runAtTop(undoManager.getUndoDescriptions());
}

int stepsInOneRedo(const juce::UndoManager& undoManager)
{
    return runAtTop(undoManager.getRedoDescriptions());
}

int stepsToUndoRequest(const juce::UndoManager& undoManager, const juce::String& title)
{
    // Newest first, so the last match is the request's first step.
    const auto names = undoManager.getUndoDescriptions();

    for (int i = names.size(); --i >= 0;)
        if (names[i] == title)
            return i + 1;

    return 0;
}

int stepsToRedoRequest(const juce::UndoManager& undoManager, const juce::String& title)
{
    const auto names = undoManager.getRedoDescriptions();

    for (int i = names.size(); --i >= 0;)
        if (names[i] == title)
            return i + 1;

    return 0;
}

BatchScope::BatchScope()
{
    ++batchDepth;
}

BatchScope::~BatchScope()
{
    --batchDepth;
}

bool isBatchActive() noexcept
{
    return batchDepth > 0;
}

void beginTransaction(te::Edit& edit, const juce::String& label)
{
    if (! isBatchActive())
        beginBatchTransaction(edit, label);
}

void setBeforeChange(std::function<void()> callback)
{
    beforeChange = std::move(callback);
}

void aboutToChange()
{
    callBeforeChange();
}

void beginBatchTransaction(te::Edit& edit, const juce::String& label)
{
    callBeforeChange();
    const auto& title = currentRequestTitle();
    edit.getUndoManager().beginNewTransaction(title.isNotEmpty() ? title : label);
}

namespace {

// The order Tracktion's ClipOwner::ClipList::sortClips gives a clip owner's children, which it
// applies on an async update through the Edit's undo manager. That sorter is private to
// Tracktion, so this mirrors it: automation tracks, clips by start, plugins, output devices,
// LFOs. The GAP-6 check in night-session fails if the two drift apart.
struct TracktionClipOrder {
    static int priority(const juce::Identifier& type)
    {
        if (type == te::IDs::AUTOMATIONTRACK) return 0;
        if (te::Clip::isClipState(type))      return 1;
        if (type == te::IDs::PLUGIN)          return 2;
        if (type == te::IDs::OUTPUTDEVICES)   return 3;
        if (type == te::IDs::LFOS)            return 4;
        return -1;
    }

    int compareElements(const juce::ValueTree& first, const juce::ValueTree& second) const noexcept
    {
        const auto difference = priority(first.getType()) - priority(second.getType());
        if (difference != 0)
            return difference;

        if (te::Clip::isClipState(first) && te::Clip::isClipState(second)) {
            const double a = first[te::IDs::start];
            const double b = second[te::IDs::start];
            return a < b ? -1 : (b < a ? 1 : 0);
        }

        return 0;
    }
};

/** Does now the two sorts Tracktion runs later, after a track or a clip was added. Left for later they
    would open a step of their own, and the first Undo would seem to do nothing. */
void sortTracksAndClips(te::Edit& edit, juce::UndoManager* undoManager)
{
    te::TrackList::sortTracksByType(edit.state, undoManager);
    TracktionClipOrder clipOrder;
    for (auto* track : te::getClipTracks(edit))
        track->state.sort(clipOrder, undoManager, true);
}

} // namespace

void beginUnnamedTransaction(te::Edit& edit)
{
    if (isBatchActive())
        return;

    auto& undoManager = edit.getUndoManager();
    if (undoManager.getNumActionsInCurrentTransaction() > 0)
        sortTracksAndClips(edit, &undoManager);
    undoManager.beginNewTransaction();
}

void clearHistory(te::Edit& edit)
{
    sortTracksAndClips(edit, nullptr);

    auto& undoManager = edit.getUndoManager();
    undoManager.clearUndoHistory();
    undoManager.beginNewTransaction();
}

void sealOpenTransaction(te::Edit& edit)
{
    auto& undoManager = edit.getUndoManager();

    if (! isBatchActive() && undoManager.getNumActionsInCurrentTransaction() > 0) {
        sortTracksAndClips(edit, &undoManager);

        // Close the open transaction, so the next action starts a new undo step. Nothing
        // waits for the wall clock here: the history position signature reads the open
        // transaction state, which clears with this call and returns after an undo, so a
        // new action is a different position even when it lands in the same millisecond
        // with the same label at the history cap. A monotonic seal serial cannot replace
        // the clock tick, because it cannot return to its earlier value after an undo,
        // which the saved position needs.
        undoManager.beginNewTransaction(undoManager.getCurrentTransactionName());
    }
}

namespace {
void forEachParameter(te::Edit& edit, const std::function<void(te::AutomatableParameter&)>& use)
{
    auto plugins = te::getAllPlugins(edit, true);

    // The master's fader is in no list of effects.
    if (auto master = edit.getMasterVolumePlugin())
        plugins.addIfNotAlreadyThere(master.get());

    for (auto* plugin : plugins)
        if (plugin != nullptr)
            for (auto* parameter : plugin->getAutomatableParameters())
                if (parameter != nullptr)
                    use(*parameter);

    for (auto* track : te::getAllTracks(edit)) {
        auto* holder = dynamic_cast<te::MacroParameterElement*>(track);
        if (auto* list = holder != nullptr ? holder->getMacroParameterList() : nullptr)
            for (auto* macro : list->getMacroParameters())
                if (macro != nullptr)
                    use(*macro);
    }
}
} // namespace

bool step(te::Edit& edit, const std::function<bool()>& undoOrRedo)
{
    // Only compared later, never followed: the step may take their effects away.
    std::set<const te::AutomatableParameter*> hadCurve;
    forEachParameter(edit, [&hadCurve](te::AutomatableParameter& parameter) {
        if (parameter.hasAutomationPoints())
            hadCurve.insert(&parameter);
    });

    auto& undoManager = edit.getUndoManager();
    auto& transport = edit.getTransport();
    const bool soundWasReady = transport.isPlayContextActive();

    // The engine sorts moved regions a moment later. That belongs to the step that moved them. Later
    // it would be a new step, and the redo steps would be gone.
    if (hasOpenTransaction(undoManager))
        sortTracksAndClips(edit, &undoManager);

    const bool worked = undoOrRedo();
    sortTracksAndClips(edit, nullptr);

    // A track that others listen to takes the playback graph with it, and without one a live
    // keyboard is silent.
    if (soundWasReady && ! transport.isPlayContextActive())
        transport.ensureContextAllocated();

    // Whether a curve plays is kept outside the history, so it follows the track's mode here.
    AutomationController(edit).refreshAllBypass();
    const bool nothingOpen = ! hasOpenTransaction(undoManager);
    const bool couldRedo = undoManager.canRedo();
    const auto position = transport.getPosition();
    forEachParameter(edit, [&hadCurve, position](te::AutomatableParameter& parameter) {
        if (parameter.hasAutomationPoints())
            return; // the curve says
        if (hadCurve.count(&parameter) > 0)
            parameter.updateToFollowCurve(position); // without points this is the value set by hand
        else if (! parameter.isAutomationActive())
            parameter.updateFromAttachedValue();
    });

    // A setting that is back where nothing was stored stores its default, as an edit of its own
    // that takes the redo steps away. This takes the edit back and returns them. Only then: with
    // no redo steps now, JUCE would return ones that were dropped long ago.
    if (nothingOpen && couldRedo && hasOpenTransaction(undoManager))
        undoManager.undoCurrentTransactionOnly();

    return worked;
}

bool hasOpenTransaction(const juce::UndoManager& undoManager) noexcept
{
    return undoManager.getNumActionsInCurrentTransaction() > 0;
}

juce::String makeHistoryPositionSignature(const juce::UndoManager& undoManager)
{
    if (! undoManager.canUndo())
        return {};

    // The time stamp is taken when the transaction's first action ran, so it tells apart
    // two transactions that share a label, while redo keeps the same stamp. The depth is
    // deliberately absent: at the history cap, trimming the oldest step changes the depth
    // without moving the position. getUndoDescriptions returns the newest transaction
    // first, so the newest labels stay stable while the cap trims the old end
    // (plan 22 item 2H-B04).
    const auto descriptions = undoManager.getUndoDescriptions();
    const int tailLength = juce::jmin(4, descriptions.size());
    juce::String tail;

    for (int i = 0; i < tailLength; ++i)
        tail << descriptions[i] << "\n";

    return undoManager.getUndoDescription() + "|"
           + juce::String(undoManager.getTimeOfUndoTransaction().toMilliseconds())
           + "|" + tail;
}

} // namespace undo
} // namespace kantus
