#include "ui/AurisWork.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/PartWriter.h"
#include "engine/PlayAsQueue.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <algorithm>
#include <utility>

namespace kantus {

namespace {

/** Commands that ask for a yes elsewhere but are one Undo away here. */
bool canBeUndone(const juce::String& op, const juce::var& args)
{
    if (op == "batch.apply") {
        const auto* steps = args.getProperty("ops", {}).getArray();
        return steps != nullptr && std::all_of(steps->begin(), steps->end(), [](const juce::var& step) {
                   const auto inner = step.getProperty("op", {}).toString();
                   return inner != "kantus.project.newFromTemplate" && inner != "batch.apply";
               });
    }

    return op == "track.delete" || op == "clip.delete" || op == "plugin.remove" || op == "compose.detachRecipe";
}

juce::String numberWord(int count, bool capital)
{
    static const char* const words[] = { "no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten" };

    if (count < 0 || count > 10)
        return juce::String(count);

    const juce::String word(words[count]);
    return capital ? word.substring(0, 1).toUpperCase() + word.substring(1) : word;
}

juce::String tagFor(SongChange::Kind kind)
{
    switch (kind) {
        case SongChange::Kind::magenta: return "Magenta";
        case SongChange::Kind::notes:   return "Notes";
        case SongChange::Kind::audio:   return "Audio";
        case SongChange::Kind::track:   return "Track";
        case SongChange::Kind::song:    return "Song";
        case SongChange::Kind::mix:     break;
    }

    return "Mix";
}

} // namespace

AurisWork::AurisWork(AudioSession& sessionToUse, AurisCard& cardToUse, ArrangeTimelineComponent* arrangeToUse,
                     Window windowToUse)
    : session(sessionToUse),
      requests(sessionToUse.getAurisRequests()),
      card(cardToUse),
      arrange(arrangeToUse),
      window(std::move(windowToUse))
{
    requests.onBeforeStep = [this] { leaveBefore(); };
    requests.onChanged = [this](int requestId) { changed(requestId); };

    card.onSoundsGood = [this] { accept(); };
    card.onUndo = [this] { takeBack(); };
    card.onBringBack = [this] { bringBack(); };
    card.onHearBefore = [this] { hearBefore(); };
    card.onDecided = [this](bool shouldDelete) { decideDeletion(shouldDelete); };
    card.onClosed = [this] { cardOpen = false; };
    card.onRowClicked = [this](const AurisCard::Row& row) { showPlace(row); };
}

AurisWork::~AurisWork()
{
    // The window may close while the old version plays: the change stays in the song.
    window = {};
    leaveBefore();
    requests.onBeforeStep = nullptr;
    requests.onChanged = nullptr;
}

//==============================================================================
void AurisWork::requestSent(const juce::String& words)
{
    leaveBefore();

    if (! deletions.empty())
        decideDeletion(false);

    shown = requests.begin(words);
    question = words;
    turnRunning = true;
    cardOpen = false;
    accepted = false;
    reply.clear();
    replyFailed = false;
    update();
}

void AurisWork::turnChanged(bool running)
{
    if (std::exchange(turnRunning, running) == running || running)
        return;

    // Stopped by the owner: what is done so far still deserves its card.
    requests.end();
    cardOpen = true;
    dirty = true;
}

void AurisWork::answered(const juce::String& asked, const juce::String& words, bool failed)
{
    question = asked;
    turnRunning = false;
    requests.end();
    reply = words;
    replyFailed = failed;
    cardOpen = true;
    update();
}

juce::StringArray AurisWork::takeNotes()
{
    return std::exchange(notes, {});
}

juce::var AurisWork::run(const juce::String& op, const juce::var& args)
{
    // First, or the request would look taken back and this change would start a new one.
    leaveBefore();
    CommandService service(session);

    if (const auto names = requests.recordingsDeletedBy(op, args); ! names.isEmpty()) {
        deletions.push_back({ requests.idForChange(), op, args, names });
        update();

        CommandResult waiting;
        waiting.status = "needs_confirmation";
        waiting.errorCode = "rejected.unsafe";
        waiting.errorMessage = "This deletes recordings, so Kantus is asking the user now: "
                               + names.joinIntoString("; ")
                               + ". Kantus does it on a yes. Do not ask again; carry on with the rest.";
        return waiting.toVar();
    }

    const AurisRequests::Step step(requests, requests.idForChange());
    return service.execute(op, args, "agent", std::nullopt, false, canBeUndone(op, args)).toVar();
}

void AurisWork::changed(int requestId)
{
    // Changes nobody asked for here get a card of their own; a late part joins the one shown.
    if (requestId > shown) {
        shown = requestId;
        question.clear();
        reply.clear();
        replyFailed = false;
    }

    if (requestId != shown)
        return;

    accepted = false;
    dirty = true;

    if (! turnRunning)
        cardOpen = true;
}

//==============================================================================
juce::String AurisWork::makeSignature() const
{
    auto text = juce::String(shown) + "|" + undo::makeHistoryPositionSignature(session.getEdit().getUndoManager());

    if (auto* writer = session.getPartWriter())
        text << "|" << writer->partsFor(shown).joinIntoString("|");
    text << "|" << session.getPlayAsQueue().partsFor(shown).joinIntoString("|");

    if (window.isConversationOpen && window.isConversationOpen())
        text << "|open";

    return text;
}

void AurisWork::tick()
{
    if (std::exchange(viewsAreOld, false) && window.refresh)
        window.refresh();

    // Nothing on screen depends on the song once the result is accepted.
    if (! dirty && (shown == 0 || hearing || (accepted && ! cardOpen)))
        return;

    if (dirty || makeSignature() != signature)
        update();
}

void AurisWork::update()
{
    dirty = false;
    signature = makeSignature();

    if (hearing)
        return;

    const auto result = shown != 0 ? requests.resultOf(shown) : std::nullopt;

    if (arrange != nullptr)
        arrange->setAurisMarks(shown != 0 && ! accepted ? requests.regionMarks(shown)
                                                        : std::map<juce::String, RegionMark> {});

    if (! deletions.empty()) {
        showCard(describeQuestion());
        return;
    }

    const bool conversationOpen = window.isConversationOpen && window.isConversationOpen();
    const bool saysSomething = reply.isNotEmpty() && ! conversationOpen;
    const bool changedSomething = result.has_value() && result->state != AurisRequests::State::unchanged;

    if (! cardOpen || ! (saysSomething || changedSomething)) {
        card.dismiss();
        return;
    }

    showCard(describe(result.value_or(AurisRequests::Result {})));
}

void AurisWork::showCard(AurisCard::Answer answer)
{
    answer.conversationOpen = window.isConversationOpen && window.isConversationOpen();
    card.show(std::move(answer));

    if (window.placeCard)
        window.placeCard();
}

AurisCard::Answer AurisWork::describe(const AurisRequests::Result& result) const
{
    using State = AurisRequests::State;
    AurisCard::Answer answer;
    answer.question = question;
    answer.failed = replyFailed;

    // The conversation has the words already when it is open.
    if (! (window.isConversationOpen && window.isConversationOpen()))
        answer.reply = reply;

    if (result.state == State::takenBack || result.state == State::gone) {
        answer.kind = AurisCard::Kind::takenBack;
        answer.headline = "Taken back.";
        answer.canBringBack = result.state == State::takenBack;
        answer.reply.clear();
        return answer;
    }

    if (! result.stillWriting.isEmpty())
        answer.note = "Magenta is still working on " + result.stillWriting.joinIntoString("; ") + ".";

    if (result.state != State::done)
        return answer;

    const int count = static_cast<int>(result.changes.size());
    answer.kind = AurisCard::Kind::done;
    answer.headline = juce::String(replyFailed ? "Auris did not finish. " : question.isEmpty() ? "" : "Done. ")
                      + numberWord(count, true) + (count == 1 ? " thing changed." : " things changed.");
    answer.undoLabel = count == 1   ? juce::String("Undo")
                       : count == 2 ? juce::String("Undo both")
                                    : "Undo all" + (count <= 10 ? " " + numberWord(count, false) : juce::String());
    answer.undoKeyWorks = result.laterSteps == 0;
    answer.canHearBefore = result.stillWriting.isEmpty();

    if (result.laterSteps > 0)
        answer.note = (answer.note.isNotEmpty() ? answer.note + "\n" : juce::String())
                      + (result.laterSteps == 1 ? juce::String("Undo also takes back the change you made after it.")
                                                : "Undo also takes back the " + numberWord(result.laterSteps, false)
                                                      + " changes you made after it.");

    for (const auto& change : result.changes) {
        AurisCard::Row row;
        row.place = change.hasPlace() ? barsFor(session.getEdit(), change.startBeat, change.endBeat)
                    : change.trackId.isNotEmpty() ? juce::String("Whole track")
                                                  : juce::String("Whole song");
        row.text = change.text;
        row.tag = tagFor(change.kind);
        row.beat = change.hasPlace() ? change.startBeat : -1.0;
        row.trackId = change.trackId;
        answer.rows.push_back(std::move(row));
    }

    return answer;
}

AurisCard::Answer AurisWork::describeQuestion() const
{
    AurisCard::Answer answer;
    answer.kind = AurisCard::Kind::question;
    juce::StringArray names;

    for (const auto& deletion : deletions)
        for (const auto& name : deletion.names)
            names.addIfNotAlreadyThere(name);

    answer.asksAboutOne = names.size() == 1;
    answer.headline = answer.asksAboutOne ? "Auris wants to delete a recording."
                                          : "Auris wants to delete " + numberWord(names.size(), false) + " recordings.";
    answer.note = names.joinIntoString("\n", 0, 8);

    if (names.size() > 8)
        answer.note << "\nand " << (names.size() - 8) << " more";

    return answer;
}

//==============================================================================
void AurisWork::undo()
{
    leaveBefore();
    viewsAreOld = false;
    auto& controller = session.getProjectController();

    // While recording, one Undo is for the recording alone.
    const bool recording = session.getEdit().getTransport().isRecording();
    for (int steps = recording ? 1 : undo::stepsInOneUndo(session.getEdit().getUndoManager()); --steps >= 0;)
        if (! controller.undo())
            break;

    if (window.refresh)
        window.refresh();

    update();
}

void AurisWork::redo()
{
    leaveBefore();
    viewsAreOld = false;
    auto& controller = session.getProjectController();

    for (int steps = undo::stepsInOneRedo(session.getEdit().getUndoManager()); --steps >= 0;)
        if (! controller.redo())
            break;

    if (window.refresh)
        window.refresh();

    update();
}

bool AurisWork::refusesWhileRecording()
{
    if (session.isRecording() && window.notice)
        window.notice("Stop recording first.");

    return session.isRecording();
}

void AurisWork::takeBack()
{
    if (refusesWhileRecording())
        return;

    leaveBefore();

    if (! requests.takeBack(shown) && window.notice)
        window.notice("There is nothing left to take back.");

    accepted = false;
    cardOpen = true;

    if (window.refresh)
        window.refresh();

    update();
}

void AurisWork::bringBack()
{
    if (refusesWhileRecording())
        return;

    if (! requests.bringBack(shown) && window.notice)
        window.notice("The song changed since, so this cannot come back.");

    if (window.refresh)
        window.refresh();

    update();
}

void AurisWork::accept()
{
    accepted = true;
    cardOpen = false;
    requests.settle();
    update();
}

void AurisWork::decideDeletion(bool shouldDelete)
{
    const auto decided = std::exchange(deletions, {});

    for (const auto& deletion : decided) {
        const auto names = deletion.names.joinIntoString("; ");

        if (! shouldDelete) {
            notes.add("The user kept these recordings, nothing was deleted: " + names);
            continue;
        }

        const AurisRequests::Step step(requests, deletion.requestId);
        CommandService service(session);
        const auto result = service.execute(deletion.op, deletion.args, "agent", std::nullopt, false, true);
        const bool ok = result.status.startsWith("applied");
        notes.add((ok ? "The user agreed, so these recordings are deleted: "
                      : "The user agreed, but these recordings could not be deleted: ") + names);

        if (! ok && window.notice)
            window.notice("Could not delete " + names + ".");
    }

    if (shouldDelete && window.refresh)
        window.refresh();

    update();
}

std::pair<double, double> AurisWork::changedRange() const
{
    std::pair<double, double> range { 0.0, 0.0 };
    const auto result = requests.resultOf(shown);

    if (! result.has_value())
        return range;

    for (const auto& change : result->changes) {
        if (! change.hasPlace())
            continue;

        range = range.second > range.first ? std::make_pair(std::min(range.first, change.startBeat),
                                                            std::max(range.second, change.endBeat))
                                           : std::make_pair(change.startBeat, change.endBeat);
    }

    return range;
}

void AurisWork::showPlace(const AurisCard::Row& row)
{
    if (row.trackId.isNotEmpty() && window.selectTrack)
        window.selectTrack(row.trackId);

    if (row.beat >= 0.0 && arrange != nullptr)
        arrange->revealCommentAnchor(row.beat, {});
}

void AurisWork::cycleChangedBars()
{
    const auto range = changedRange();

    if (range.second > range.first && arrange != nullptr)
        arrange->setCycleRange(range.first, range.second);
    else if (window.notice)
        window.notice("This change has no bars of its own.");
}

//==============================================================================
void AurisWork::hearBefore()
{
    if (hearing || shown == 0)
        return;

    if (refusesWhileRecording())
        return;

    heardRange = changedRange();

    if (! requests.takeBack(shown)) {
        requests.bringBack(shown);
        return;
    }

    hearing = true;
    // Whatever changes the song meanwhile, such as a finished import, must land on the new version.
    undo::setBeforeChange([this] { leaveBefore(); });
    card.dismiss();

    if (arrange != nullptr)
        arrange->setAurisMarks({});

    if (window.refresh)
        window.refresh();

    auto& edit = session.getEdit();
    auto& transport = edit.getTransport();
    const double playhead = edit.tempoSequence.toBeats(transport.getPosition()).inBeats();
    startedPlaying = ! session.isPlaying();

    if (heardRange.second > heardRange.first && (playhead < heardRange.first || playhead >= heardRange.second))
        transport.setPosition(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(heardRange.first)));

    if (startedPlaying)
        session.togglePlay();

    if (window.showVeil)
        window.showVeil(true);
}

void AurisWork::leaveBefore(bool compare)
{
    if (! std::exchange(hearing, false))
        return;

    undo::setBeforeChange({});

    if (! requests.bringBack(shown) && window.notice)
        window.notice("The song changed meanwhile, so the change could not come back.");

    if (compare && startedPlaying && session.isPlaying() && heardRange.second > heardRange.first) {
        auto& edit = session.getEdit();
        edit.getTransport().setPosition(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(heardRange.first)));
    }

    if (window.showVeil)
        window.showVeil(false);

    cardOpen = ! accepted;
    viewsAreOld = true;
    dirty = true;
}

void AurisWork::songReplaced()
{
    // The old song's history is gone, and with it everything that could be taken back.
    const bool veiled = std::exchange(hearing, false);
    undo::setBeforeChange({});
    shown = 0;
    turnRunning = false;
    cardOpen = false;
    accepted = false;
    question.clear();
    reply.clear();
    deletions.clear();
    notes.clear();

    if (veiled && window.showVeil)
        window.showVeil(false);

    update();
}

} // namespace kantus
