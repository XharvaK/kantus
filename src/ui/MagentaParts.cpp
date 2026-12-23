#include "ui/MagentaParts.h"

#include "engine/AudioSession.h"
#include "engine/LandingGate.h"
#include "engine/ProjectController.h"
#include "engine/SongChanges.h"
#include "engine/UndoScope.h"
#include "ui/views/ArrangeTimelineComponent.h"

#include <algorithm>

namespace kantus {

using komites::PartFit;
using komites::PartWriter;

namespace {

/** "Drums, Bass and Keys" */
juce::String listOf(const juce::StringArray& names)
{
    return names.joinIntoString(", ", 0, names.size() - 1) + (names.size() > 1 ? " and " : "") + names[names.size() - 1];
}

juce::StringArray tracksOf(const std::vector<PartFit::Misfit>& misfits)
{
    juce::StringArray ids;
    for (const auto& misfit : misfits)
        ids.addIfNotAlreadyThere(misfit.trackId);
    return ids;
}

/** "the Chorus", "the whole song", "bars 6 to 8" */
juce::String whereIs(te::Edit& edit, const PartWriter::Place& place)
{
    const auto bars = place.name == "Range" ? barsFor(edit, place.startBeat, place.endBeat) : juce::String();
    return bars.isEmpty() ? PartWriter::phraseFor(place) : bars.substring(0, 1).toLowerCase() + bars.substring(1);
}

} // namespace

MagentaParts::MagentaParts(AudioSession& sessionToUse, ArrangeTimelineComponent* arrangeToUse, Window windowToUse)
    : session(sessionToUse), arrange(arrangeToUse), window(std::move(windowToUse))
{
    if (auto* writer = session.getPartWriter()) {
        writer->onBandStarted = [this](const PartWriter::Band& band) { bandStarted(band); };
        writer->onFinished = [this](const PartWriter::Finished& done) { partFinished(done); };
        writer->onHeld = [this](const PartWriter::Finished& ready) { partHeld(ready); };
    }

    auto& queue = session.getPlayAsQueue();
    queue.onFinished = [this](const PlayAsQueue::Finished& done) { playedAs(done); };
    queue.onHeld = [this](const PlayAsQueue::Part& part) {
        window.notice(part.name + " as " + part.as + " is ready. If you add it, you can't redo what you undid.", "Add it",
                      [this, id = part.trackId] { session.getPlayAsQueue().land(id); });
    };

    if (arrange != nullptr)
        arrange->onLaneNoteClicked = [this](const LaneNote& note, juce::Point<int> position) { showNoteMenu(note, position); };
}

MagentaParts::~MagentaParts()
{
    if (auto* writer = session.getPartWriter()) {
        writer->onBandStarted = nullptr;
        writer->onFinished = nullptr;
        writer->onHeld = nullptr;
    }

    session.getPlayAsQueue().onFinished = nullptr;
    session.getPlayAsQueue().onHeld = nullptr;

    if (arrange != nullptr)
        arrange->onLaneNoteClicked = nullptr;
}

void MagentaParts::tick()
{
    // A drag or a recording changes the song all the time; what it means shows when it is over.
    const auto revision = session.getProjectController().getEditRevision();

    if ((! looked || revision != seenRevision) && ! LandingGate::isDragging() && ! session.isRecording())
        look();
    else
        showNotes();
}

void MagentaParts::look()
{
    looked = true;
    seenRevision = session.getProjectController().getEditRevision();
    all = PartFit::find(session.getEdit(), session.getProjectController());
    showNotes();
}

void MagentaParts::showNotes()
{
    std::vector<LaneNote> notes;
    const auto parts = session.getPartWriter() != nullptr ? session.getPartWriter()->getAllParts()
                                                          : std::vector<PartWriter::Status>();

    for (const auto& part : parts)
        notes.push_back({ LaneNote::Kind::writing, part.trackId, part.place.startBeat, part.place.endBeat,
                          PartWriter::describe(part), part.rendering ? part.progress : part.held ? 1.0 : 0.0 });

    for (const auto& part : session.getPlayAsQueue().getParts())
        notes.push_back({ LaneNote::Kind::writing, part.trackId, part.startBeat, part.endBeat, PlayAsQueue::describe(part), part.progress });

    misfits.clear();

    for (const auto& misfit : all) {
        const bool beingWritten = std::any_of(parts.begin(), parts.end(), [&misfit](const auto& part) {
            return part.trackId == misfit.trackId && part.place.startBeat < misfit.startBeat + 0.01
                   && part.place.endBeat > misfit.endBeat - 0.01;
        });

        if (beingWritten)
            continue;

        misfits.push_back(misfit);
        notes.push_back({ LaneNote::Kind::doesNotFit, misfit.trackId, misfit.startBeat, misfit.endBeat, misfit.why, 0.0 });
    }

    if (arrange != nullptr)
        arrange->setLaneNotes(std::move(notes));
}

std::vector<MagentaParts::Misfit> MagentaParts::getMisfits(const juce::String& trackId) const
{
    std::vector<Misfit> own;
    std::copy_if(misfits.begin(), misfits.end(), std::back_inserter(own),
                 [&trackId](const Misfit& misfit) { return misfit.trackId == trackId; });
    return own;
}

juce::String MagentaParts::nameOf(const juce::String& trackId) const
{
    const auto* track = te::findAudioTrackForID(session.getEdit(), te::EditItemID::fromString(trackId));
    return track != nullptr ? track->getName() : juce::String();
}

juce::String MagentaParts::getUpdateLabel(const std::vector<Misfit>& which) const
{
    if (which.empty())
        return {};

    const auto tracks = tracksOf(which);
    const bool onlySilence = std::all_of(which.begin(), which.end(), [](const Misfit& misfit) { return misfit.silentNow; });
    const juce::String verb = onlySilence ? "Silence " : "Update ";
    return tracks.size() == 1 ? verb + nameOf(tracks[0]) : verb + juce::String(tracks.size()) + " parts";
}

juce::String MagentaParts::getUpdateLabelForPlayer(const juce::String& trackId) const
{
    const auto own = getMisfits(trackId);
    if (own.empty())
        return {};

    const bool onlySilence = std::all_of(own.begin(), own.end(), [](const Misfit& misfit) { return misfit.silentNow; });
    const auto bars = barsFor(session.getEdit(), own[0].startBeat, own[0].endBeat);
    return (onlySilence ? "Silence " : "Update ")
           + (own.size() == 1 ? bars.substring(0, 1).toLowerCase() + bars.substring(1) : juce::String(own.size()) + " places");
}

void MagentaParts::update(const std::vector<Misfit>& which)
{
    // A copy: what it is asked for is often the list that changes here.
    const auto wanted = which;
    std::vector<Misfit> silent;
    std::vector<std::pair<juce::String, PartWriter::Place>> parts;

    for (const auto& misfit : wanted) {
        if (misfit.silentNow)
            silent.push_back(misfit);
        else
            parts.push_back({ misfit.trackId, PartWriter::placeBetween(session.getEdit(), misfit.startBeat, misfit.endBeat) });
    }

    if (! silent.empty()) {
        PartFit::silence(session.getEdit(), session.getProjectController(), silent);
        undo::sealOpenTransaction(session.getEdit());
        window.refresh();

        if (parts.empty())
            window.notice(listOf([&] {
                              juce::StringArray names;
                              for (const auto& id : tracksOf(silent))
                                  names.add(nameOf(id));
                              return names;
                          }())
                              + (tracksOf(silent).size() == 1 ? " is" : " are") + " silent there now.",
                          {}, nullptr);
    }

    if (! parts.empty() && session.getPartWriter() != nullptr)
        if (const auto band = session.getPartWriter()->writeTogether(parts); band.error.isNotEmpty())
            window.notice(band.error, {}, nullptr);

    look();
}

void MagentaParts::keep(const std::vector<Misfit>& which)
{
    const auto wanted = which;
    PartFit::keepAsTheyAre(session.getEdit(), session.getProjectController(), wanted);
    undo::sealOpenTransaction(session.getEdit());
    look();
}

void MagentaParts::showNoteMenu(const LaneNote& note, juce::Point<int> screenPosition)
{
    juce::PopupMenu menu;
    juce::WeakReference<MagentaParts> weak(this);

    const auto playing = session.getPlayAsQueue().getParts();
    const auto played = std::find_if(playing.begin(), playing.end(), [&note](const auto& part) { return part.trackId == note.trackId; });

    if (note.kind == LaneNote::Kind::writing && played != playing.end()) {
        menu.addSectionHeader(played->name + " as " + played->as);
        if (played->state == PlayAsQueue::State::held)
            menu.addItem("Add It", [weak, note] {
                if (weak != nullptr)
                    weak->session.getPlayAsQueue().land(note.trackId);
            });
        menu.addItem("Stop", [weak, note] {
            if (weak == nullptr)
                return;

            weak->session.getPlayAsQueue().cancel(note.trackId);
            weak->showNotes();
        });
    } else if (note.kind == LaneNote::Kind::writing) {
        auto* writer = session.getPartWriter();
        if (writer == nullptr)
            return;

        for (const auto& part : writer->getAllParts())
            if (part.held && part.trackId == note.trackId)
                menu.addItem("Add the Part", [weak, part] {
                    if (weak != nullptr)
                        weak->session.getPartWriter()->land(part.trackId, part.place);
                });

        menu.addItem("Stop Writing This Part", [weak, note] {
            if (weak == nullptr)
                return;

            auto* partWriter = weak->session.getPartWriter();
            for (const auto& part : partWriter->getAllParts())
                if (part.trackId == note.trackId && juce::exactlyEqual(part.place.startBeat, note.startBeat)) {
                    partWriter->cancel(part.trackId, part.place);
                    break;
                }
            weak->showNotes();
        });

        if (writer->getNumParts() > 1)
            menu.addItem("Stop Writing Every Part", [weak] {
                if (weak == nullptr)
                    return;

                weak->session.getPartWriter()->cancelAll();
                weak->showNotes();
            });
    } else {
        const auto found = std::find_if(misfits.begin(), misfits.end(), [&note](const Misfit& misfit) {
            return misfit.trackId == note.trackId && juce::exactlyEqual(misfit.startBeat, note.startBeat);
        });
        if (found == misfits.end())
            return;

        const auto one = *found;
        const auto bars = barsFor(session.getEdit(), one.startBeat, one.endBeat);
        menu.addSectionHeader(one.why + (bars.isEmpty() ? juce::String() : ", " + bars.substring(0, 1).toLowerCase() + bars.substring(1)));
        menu.addItem(one.silentNow ? "Silence These Bars" : "Write These Bars Again", [weak, one] {
            if (weak != nullptr)
                weak->update({ one });
        });

        if (misfits.size() > 1)
            menu.addItem("Update Everything That Changed", [weak] {
                if (weak != nullptr)
                    weak->update(weak->misfits);
            });

        menu.addSeparator();
        menu.addItem("Keep It as It Is", [weak, one] {
            if (weak != nullptr)
                weak->keep({ one });
        });
    }

    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({ screenPosition.x, screenPosition.y, 1, 1 }));
}

void MagentaParts::bandStarted(const PartWriter::Band& band)
{
    const auto who = listOf(band.names) + (band.names.size() == 1 ? " is writing " : " are writing ");
    const auto where = band.onePlace ? whereIs(session.getEdit(), band.place) : juce::String("what no longer fits");
    window.notice(who + where + "." + (band.error.isNotEmpty() ? " " + band.error : juce::String()), "Stop",
                  [this, ids = band.trackIds] {
                      for (const auto& id : ids)
                          session.getPartWriter()->cancel(id);
                      showNotes();
                  });
    showNotes();
}

void MagentaParts::partFinished(const PartWriter::Finished& done)
{
    window.refresh();

    if (done.folderId.isNotEmpty() && done.stillToCome == 0)
        window.showTake(done.trackId, done.folderId);

    const auto where = whereIs(session.getEdit(), done.place);

    if (done.error.isNotEmpty())
        window.notice(done.playerName + " could not write " + where + ". " + done.error, {}, nullptr);
    else if (done.stillToCome == 0)
        // One notice for the whole band, and the song is there to be heard.
        window.notice(done.everyoneWho.size() > 1 ? listOf(done.everyoneWho) + " have written their parts."
                                                  : done.playerName + " wrote " + where + ", take " + juce::String(done.takeIndex + 1) + ".",
                      session.isPlaying() ? juce::String() : juce::String("Play"), [this] { window.play(); });

    look();
}

void MagentaParts::playedAs(const PlayAsQueue::Finished& done)
{
    window.refresh();

    if (done.error.isNotEmpty()) {
        window.notice("Magenta could not play " + done.name + " as " + done.as + ". " + done.error, {}, nullptr);
    } else {
        window.showTake(done.newTrackId, done.folderId);
        window.notice(done.name + " is on the new track " + done.as + " now.", session.isPlaying() ? juce::String() : juce::String("Play"),
                      [this] { window.play(); });
    }

    look();
}

void MagentaParts::partHeld(const PartWriter::Finished& ready)
{
    window.notice(ready.playerName + "'s part for " + whereIs(session.getEdit(), ready.place)
                      + " is ready. If you add it, you can't redo what you undid.",
                  "Add part", [this, ready] {
                      if (auto* writer = session.getPartWriter())
                          writer->land(ready.trackId, ready.place);
                  });
}

} // namespace kantus
