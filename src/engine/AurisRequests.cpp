#include "engine/AurisRequests.h"

#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/PartWriter.h"
#include "engine/PlayAsQueue.h"
#include "engine/ProjectController.h"
#include "engine/TempoGrid.h"
#include "engine/UndoScope.h"

#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <utility>

namespace kantus {

namespace {

/** Changes Auris makes unasked within this time of each other are one request. */
constexpr double kUnaskedGapMs = 60000.0;
constexpr std::size_t kMaxRequests = 50;

} // namespace

AurisRequests::AurisRequests(AudioSession& sessionToUse) : session(sessionToUse) {}

AurisRequests::~AurisRequests() = default;

void AurisRequests::reset()
{
    requests.clear();
    usedTitles.clear();
    openId = 0;
    unaskedId = 0;
    ++generation;
}

AurisRequests::Request* AurisRequests::find(int requestId) const
{
    for (const auto& request : requests)
        if (request->id == requestId)
            return request.get();

    return nullptr;
}

int AurisRequests::begin(const juce::String& words)
{
    auto request = std::make_unique<Request>();
    request->id = nextId++;
    request->words = words.trim();

    // The title is how the undo history knows the request, so no two are the same.
    const auto title = undo::makeRequestTitle(words);
    request->title = title;

    for (int copy = 2; ! usedTitles.insert(request->title).second; ++copy)
        request->title = title + " (" + juce::String(copy) + ")";

    openId = request->id;
    unaskedId = 0;
    requests.push_back(std::move(request));

    if (requests.size() > kMaxRequests)
        requests.erase(requests.begin());

    return openId;
}

void AurisRequests::end()
{
    if (openId == 0)
        return;

    unaskedId = std::exchange(openId, 0);
    lastUnaskedMs = juce::Time::getMillisecondCounterHiRes();
}

int AurisRequests::idForChange()
{
    if (openId != 0)
        return openId;

    const double now = juce::Time::getMillisecondCounterHiRes();

    const auto* recent = find(unaskedId);

    if (recent == nullptr || now - lastUnaskedMs > kUnaskedGapMs || wasTakenBack(*recent)) {
        const int id = begin({});
        openId = 0;
        unaskedId = id;
    }

    lastUnaskedMs = now;
    return unaskedId;
}

//==============================================================================
AurisRequests::Step::Step(AurisRequests& requests, int requestId)
{
    auto* request = requests.find(requestId);

    if (request == nullptr)
        return;

    if (requests.onBeforeStep)
        requests.onBeforeStep();

    owner = &requests;
    id = requestId;
    generation = requests.generation;
    outerId = std::exchange(requests.changingId, requestId);

    // What the owner did just now stays a step of its own.
    auto& edit = requests.session.getEdit();
    undo::sealOpenTransaction(edit);
    historyBefore = undo::makeHistoryPositionSignature(edit.getUndoManager());
    before = SongPicture::take(edit, requests.session.getProjectController());
    scope = std::make_unique<undo::RequestScope>(request->title);
    // Also for a change that starts no step of its own.
    undo::beginBatchTransaction(edit, request->title);
}

AurisRequests::Step::~Step()
{
    if (owner == nullptr)
        return;

    owner->changingId = outerId;
    auto* request = owner->find(id);
    auto& edit = owner->session.getEdit();
    auto& undoManager = edit.getUndoManager();

    if (request != nullptr && generation == owner->generation && undo::hasOpenTransaction(undoManager))
        undo::nameTransaction(edit, request->title);

    undo::sealOpenTransaction(edit);
    scope.reset();
    // The next change is the owner's, so it must not carry the request's name.
    undo::beginUnnamedTransaction(edit);

    if (request == nullptr || generation != owner->generation
        || undo::makeHistoryPositionSignature(undoManager) == historyBefore)
        return;

    request->log.add(before, SongPicture::take(edit, owner->session.getProjectController()));

    if (owner->onChanged)
        owner->onChanged(id);
}

bool AurisRequests::wasTakenBack(const Request& request) const
{
    return ! request.log.isEmpty()
           && undo::stepsToUndoRequest(session.getEdit().getUndoManager(), request.title) == 0;
}

//==============================================================================
std::optional<AurisRequests::Result> AurisRequests::resultOf(int requestId) const
{
    const auto* request = find(requestId);

    if (request == nullptr)
        return std::nullopt;

    Result result;
    result.words = request->words;

    if (auto* writer = session.getPartWriter())
        result.stillWriting = writer->partsFor(requestId);
    result.stillWriting.addArray(session.getPlayAsQueue().partsFor(requestId));

    if (request->log.isEmpty())
        return result;

    auto& edit = session.getEdit();
    const auto& undoManager = edit.getUndoManager();

    if (const int steps = undo::stepsToUndoRequest(undoManager, request->title); steps > 0) {
        const auto names = undoManager.getUndoDescriptions();

        for (int i = 0; i < steps; ++i)
            result.laterSteps += names[i] == request->title ? 0 : 1;

        result.changes = request->log.describe(SongPicture::take(edit, session.getProjectController()));
        result.state = result.changes.empty() ? State::unchanged : State::done;
    } else {
        result.state = undo::stepsToRedoRequest(undoManager, request->title) > 0 ? State::takenBack : State::gone;
    }

    return result;
}

std::map<juce::String, RegionMark> AurisRequests::regionMarks(int requestId) const
{
    const auto* request = find(requestId);

    if (request == nullptr || request->log.isEmpty()
        || undo::stepsToUndoRequest(session.getEdit().getUndoManager(), request->title) == 0)
        return {};

    return request->log.regionMarks(SongPicture::take(session.getEdit(), session.getProjectController()));
}

bool AurisRequests::takeBack(int requestId)
{
    auto* request = find(requestId);

    if (request == nullptr)
        return false;

    auto& controller = session.getProjectController();
    const int steps = undo::stepsToUndoRequest(session.getEdit().getUndoManager(), request->title);
    int undone = 0;

    while (undone < steps && controller.undo())
        ++undone;

    request->undoneSteps = undone;
    return undone > 0 && undone == steps;
}

bool AurisRequests::bringBack(int requestId)
{
    auto* request = find(requestId);

    if (request == nullptr)
        return false;

    auto& controller = session.getProjectController();
    // With the owner's later steps, when takeBack undid those too.
    const auto& undoManager = session.getEdit().getUndoManager();
    const int steps = juce::jmax(undo::stepsToRedoRequest(undoManager, request->title),
                                 juce::jmin(request->undoneSteps, undoManager.getRedoDescriptions().size()));
    int redone = 0;

    while (redone < steps && controller.redo())
        ++redone;

    request->undoneSteps = 0;
    return redone > 0 && redone == steps;
}

//==============================================================================
juce::StringArray AurisRequests::recordingsDeletedBy(const juce::String& op, const juce::var& args) const
{
    juce::StringArray names;
    collectDeletions(op, args, names);
    return names;
}

void AurisRequests::collectDeletions(const juce::String& op, const juce::var& args, juce::StringArray& names) const
{
    if (op == "batch.apply") {
        if (const auto* steps = args.getProperty("ops", {}).getArray())
            for (const auto& step : *steps)
                collectDeletions(step.getProperty("op", {}).toString(), step.getProperty("args", {}), names);

        return;
    }

    const bool deletesTrack = op == "track.delete";
    const bool deletesBars = op == "bars.delete";
    const bool deletesSection = op == "section.delete" || deletesBars;

    if (! deletesTrack && ! deletesSection && op != "clip.delete")
        return;

    const auto target = args.getProperty(deletesTrack ? "trackId" : "clipId", {}).toString();
    const auto picture = SongPicture::take(session.getEdit(), session.getProjectController());
    ArrangementController::Section section;

    if (deletesBars) {
        const auto& sequence = session.getEdit().tempoSequence;
        section.startBeat = tempoGrid::beatForBarNumber(sequence, static_cast<int>(args.getProperty("fromBar", 1)));
        section.endBeat = tempoGrid::beatForBarNumber(sequence, static_cast<int>(args.getProperty("toBar", 1)) + 1);
    } else if (deletesSection)
        for (const auto& one : ArrangementController::getSections(session.getEdit()))
            if (one.markerId == static_cast<int>(args.getProperty("markerId", 0)))
                section = one;

    for (const auto& [id, region] : picture.regions) {
        const bool inTheWay = deletesSection ? region.startBeat < section.endBeat && region.endBeat > section.startBeat
                                             : (deletesTrack ? region.trackId : id) == target;

        if (! region.recording || ! inTheWay)
            continue;

        if (std::any_of(requests.begin(), requests.end(),
                        [&id = id](const auto& request) { return request->log.madeRegion(id); }))
            continue;

        const auto track = picture.tracks.find(region.trackId);
        const auto where = barsFor(session.getEdit(), region.startBeat, region.endBeat);
        names.add((region.name.isNotEmpty() ? region.name : juce::String("A recording"))
                  + (track != picture.tracks.end() && track->second.name != region.name ? " on " + track->second.name
                                                                                       : juce::String())
                  + (where.isNotEmpty() ? ", " + where.toLowerCase() : juce::String()));
    }
}

} // namespace kantus
