#include "engine/RehearsalController.h"

#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/BandBuilder.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace kantus {

namespace {

constexpr double kBeatEpsilon = 1.0e-9;

te::AudioTrack* findTrackById(te::Edit& edit, const juce::String& trackId)
{
    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && track->itemID.toString() == trackId)
            return track;

    return nullptr;
}

int trackIndexFor(te::Edit& edit, const te::AudioTrack* track)
{
    if (track == nullptr)
        return -1;

    return te::getAudioTracks(edit).indexOf(const_cast<te::AudioTrack*>(track));
}

bool isInputTrack(const te::AudioTrack& track)
{
    return ! komites::KomitesController::isPlayerTrack(track)
           && ! ProjectController::isAuxBusTrack(track);
}

bool isPlayerTrack(const te::AudioTrack& track)
{
    return komites::KomitesController::isPlayerTrack(track);
}

int takeCountBefore(ProjectController& project, const te::AudioTrack& track,
                    double startBeat, double endBeat)
{
    const auto folderId = project.findOverlappingTakeFolderId(track, startBeat, endBeat);
    if (folderId.isEmpty())
        return 0;

    if (const auto folder = project.getTakeFolder(track, folderId); folder.has_value())
        return static_cast<int>(folder->takes.size());

    return 0;
}

bool hasPartIn(const te::AudioTrack& track, double startBeat, double endBeat)
{
    const auto& tempo = track.edit.tempoSequence;
    const te::TimeRange span(tempo.toTime(te::BeatPosition::fromBeats(startBeat)),
                             tempo.toTime(te::BeatPosition::fromBeats(endBeat)));

    for (auto* clip : track.getClips())
        if (clip != nullptr && ! clip->isMuted() && clip->getEditTimeRange().intersects(span))
            return true;

    return false;
}

struct ResolvedSpan {
    bool ok = false;
    double startBeat = 0.0;
    double endBeat = 0.0;
    juce::String error, message;
};

ResolvedSpan resolveSpan(AudioSession& session, const RehearsalController::SpanRequest& request)
{
    auto& edit = session.getEdit();
    const auto sections = ArrangementController::getSections(edit);
    ResolvedSpan span;

    auto useSection = [&span](const ArrangementController::Section& section) {
        span.ok = true;
        span.startBeat = section.startBeat;
        span.endBeat = section.endBeat;
    };

    if (request.markerId > 0) {
        const auto it = std::find_if(sections.begin(), sections.end(),
                                     [&request](const auto& section) {
                                         return section.markerId == request.markerId;
                                     });
        if (it == sections.end()) {
            span.error = "no_such_section";
            span.message = "No section matches '" + juce::String(request.markerId) + "'.";
            return span;
        }
        useSection(*it);
    } else if (request.section.trim().isNotEmpty()) {
        const auto key = request.section.trim();
        bool matched = false;

        if (key.containsOnly("0123456789")) {
            const int index = key.getIntValue();
            if (index >= 1 && index <= static_cast<int>(sections.size())) {
                useSection(sections[static_cast<std::size_t>(index - 1)]);
                matched = true;
            }
        } else {
            for (const auto& section : sections) {
                if (section.name.equalsIgnoreCase(key)) {
                    useSection(section);
                    matched = true;
                    break;
                }
            }
        }

        if (! matched) {
            span.error = "no_such_section";
            span.message = "No section matches '" + key + "'.";
            return span;
        }
    } else if (request.startBeat.has_value() && request.endBeat.has_value()) {
        span.ok = true;
        span.startBeat = *request.startBeat;
        span.endBeat = *request.endBeat;
    } else if (session.isCycleEnabled()) {
        const auto& transport = edit.getTransport();
        const auto range = transport.getLoopRange();
        span.ok = true;
        span.startBeat = edit.tempoSequence.toBeats(range.getStart()).inBeats();
        span.endBeat = edit.tempoSequence.toBeats(range.getEnd()).inBeats();
    } else {
        const auto& transport = edit.getTransport();
        const double playheadBeat = edit.tempoSequence.toBeats(transport.getPosition()).inBeats();
        // The section under the playhead, else the next one, else the last.
        const auto here = std::find_if(sections.begin(), sections.end(), [playheadBeat](const auto& section) {
            return playheadBeat < section.endBeat - kBeatEpsilon;
        });
        if (! sections.empty())
            useSection(here != sections.end() ? *here : sections.back());
        if (! span.ok) {
            span.error = "no_span";
            span.message = "Pick a section or set a cycle range first.";
            return span;
        }
    }

    if (span.endBeat - span.startBeat < 1.0 - kBeatEpsilon) {
        span.ok = false;
        span.error = "bad_range";
        span.message = "The span must be at least one beat long.";
    }

    return span;
}

} // namespace

RehearsalController::RehearsalController(AudioSession& sessionIn)
    : session(sessionIn)
{
    installDefaultHooks();
}

void RehearsalController::installDefaultHooks()
{
    hooks.startRecording = [this](int trackIndex) {
        if (! session.isRecording())
            session.toggleRecord(trackIndex);
        return session.isRecording() || session.isPlaying();
    };
    hooks.stop = [this] { session.stop(); };
    hooks.play = [this] {
        if (! session.isPlaying())
            session.togglePlay();
    };
    hooks.isRecording = [this] { return session.isRecording(); };
    hooks.isPlaying = [this] { return session.isPlaying(); };
    hooks.positionBeats = [this] {
        const auto& edit = session.getEdit();
        return edit.tempoSequence.toBeats(edit.getTransport().getPosition()).inBeats();
    };
}

void RehearsalController::setHooksForTest(Hooks newHooks)
{
    hooks = std::move(newHooks);
}

bool RehearsalController::isActive() const
{
    return state != State::idle;
}

bool RehearsalController::playsOn(const te::AudioTrack& track) const
{
    return isActive() && playsOnTrackId.isNotEmpty() && track.itemID.toString() == playsOnTrackId;
}

RehearsalController::Result RehearsalController::start(const SpanRequest& request)
{
    if (state != State::idle)
        return { false, "busy", "A rehearsal is already running." };

    if (hooks.isRecording && hooks.isRecording())
        return { false, "recording", "Stop recording first." };

    auto& edit = session.getEdit();
    auto& project = session.getProjectController();
    const auto resolvedSpan = resolveSpan(session, request);
    if (! resolvedSpan.ok)
        return { false, resolvedSpan.error, resolvedSpan.message };

    const auto audioTracks = te::getAudioTracks(edit);
    std::vector<te::AudioTrack*> inputTracks;
    juce::String playsOnId;

    if (! request.trackIds.isEmpty()) {
        for (const auto& rawId : request.trackIds) {
            auto* found = findTrackById(edit, rawId);
            if (found == nullptr || ! isInputTrack(*found))
                return { false, "bad_value", "Track '" + rawId + "' cannot be a rehearsal input." };
            if (std::find(inputTracks.begin(), inputTracks.end(), found) == inputTracks.end())
                inputTracks.push_back(found);
        }
    } else {
        for (auto* track : audioTracks) {
            if (track != nullptr && isInputTrack(*track) && project.isTrackArmed(*track))
                inputTracks.push_back(track);
        }

        if (inputTracks.empty() && request.preferredTrackIndex >= 0
            && request.preferredTrackIndex < audioTracks.size()) {
            if (auto* preferred = audioTracks.getUnchecked(request.preferredTrackIndex);
                preferred != nullptr && isInputTrack(*preferred)) {
                inputTracks.push_back(preferred);
                if (hasPartIn(*preferred, resolvedSpan.startBeat, resolvedSpan.endBeat))
                    playsOnId = preferred->itemID.toString();
            }
        }
    }

    if (inputTracks.empty())
        return { false, "no_input_track", "Arm or select the track you play on." };

    std::vector<te::AudioTrack*> allPlayers;
    std::vector<te::AudioTrack*> playerTracks;
    for (auto* track : audioTracks)
        if (track != nullptr && isPlayerTrack(*track))
            allPlayers.push_back(track);

    for (auto* track : allPlayers)
        if (project.isTrackArmed(*track) || project.isTrackMonitoring(*track))
            playerTracks.push_back(track);

    if (playerTracks.empty()) {
        const int voices = BandBuilder::voiceCount(session.getKomitesService());
        for (auto* track : allPlayers) {
            if (static_cast<int>(playerTracks.size()) >= voices)
                break;
            playerTracks.push_back(track);
        }
    }

    snapshot.clear();
    snapshot.reserve(static_cast<std::size_t>(audioTracks.size()));
    for (auto* track : audioTracks) {
        if (track == nullptr)
            continue;
        snapshot.push_back({ track->itemID.toString(),
                             project.isTrackArmed(*track),
                             project.isTrackMonitoring(*track) });
    }

    playsOnTrackId = playsOnId;
    inputPlans.clear();
    inputPlans.reserve(inputTracks.size());
    for (auto* track : inputTracks) {
        inputPlans.push_back({ track->itemID.toString(),
                               takeCountBefore(project, *track, resolvedSpan.startBeat, resolvedSpan.endBeat),
                               false });
    }

    playerPlans.clear();
    playerPlans.reserve(playerTracks.size());
    for (auto* track : playerTracks) {
        playerPlans.push_back({ track->itemID.toString(),
                                takeCountBefore(project, *track, resolvedSpan.startBeat, resolvedSpan.endBeat),
                                true });
    }

    if (hooks.isPlaying && hooks.isPlaying() && hooks.stop)
        hooks.stop();

    session.setCycleRangeBeats(resolvedSpan.startBeat, resolvedSpan.endBeat);
    session.setCycleEnabled(true);
    session.setPositionBeats(resolvedSpan.startBeat);

    auto armTrack = [this, &edit, &project](te::AudioTrack* track) {
        if (track == nullptr)
            return;
        const int index = trackIndexFor(edit, track);
        if (index >= 0)
            session.setTrackArmed(index, true);
        else
            project.setTrackArmed(*track, true);
    };

    // Arming is undoable in Kantus; give it a step of its own so it never joins the last edit.
    undo::beginTransaction(edit, "Rehearse");

    for (auto* track : inputTracks)
        armTrack(track);
    for (auto* track : playerTracks)
        armTrack(track);

    state = State::starting; // recording sets itself up for separate laps
    auto firstInput = findTrackById(edit, inputPlans.front().trackId);
    const int firstInputIndex = trackIndexFor(edit, firstInput);
    const bool started = hooks.startRecording ? hooks.startRecording(firstInputIndex) : false;
    if (! started) {
        state = State::idle;
        restoreSnapshot();
        const auto why = session.getLastRecordStartError();
        return { false, "could_not_start", why.isNotEmpty() ? why : juce::String("Recording could not start.") };
    }

    spanStart = resolvedSpan.startBeat;
    spanEnd = resolvedSpan.endBeat;
    state = State::starting;
    lap = 0;
    fraction = 0.0;
    pendingKeep = false;
    markedLap = 0;
    keptLap = 0;
    lastPos = spanStart;
    startingSilentTicks = 0;
    finishingTicks = 0;
    finishReason.clear();
    session.startRehearsalTicking();

    return { true, {}, "Rehearsal started." };
}

RehearsalController::Result RehearsalController::keep(bool keepRolling, int* lapOut, bool* pendingOut)
{
    if (lapOut != nullptr)
        *lapOut = 0;
    if (pendingOut != nullptr)
        *pendingOut = false;

    if (state != State::rehearsing) {
        if (state == State::starting)
            return { false, "not_rehearsing", "The rehearsal has not reached its first lap yet." };
        return { false, "not_rehearsing", "No rehearsal is running." };
    }

    if (keepRolling) {
        markedLap = (lap >= 2 && fraction < 0.25) ? lap - 1 : lap;
        if (lapOut != nullptr)
            *lapOut = markedLap;
        if (pendingOut != nullptr)
            *pendingOut = pendingKeep;
        return { true, {}, "Marked lap " + juce::String(markedLap) + "." };
    }

    if (pendingKeep) {
        keptLap = lap;
        finishReason = "keep";
        if (hooks.stop)
            hooks.stop();
        state = State::finishing;
        finishingTicks = 0;
        if (lapOut != nullptr)
            *lapOut = keptLap;
        return { true, {}, "Keeping lap " + juce::String(keptLap) + "." };
    }

    if (lap >= 2 && fraction < 0.25) {
        keptLap = lap - 1;
        finishReason = "keep";
        if (hooks.stop)
            hooks.stop();
        state = State::finishing;
        finishingTicks = 0;
        if (lapOut != nullptr)
            *lapOut = keptLap;
        return { true, {}, "Keeping lap " + juce::String(keptLap) + "." };
    }

    pendingKeep = true;
    if (pendingOut != nullptr)
        *pendingOut = true;
    return { true, {}, "Keep waits for the end of the lap." };
}

void RehearsalController::tick()
{
    if (state == State::idle)
        return;

    if (state == State::starting) {
        const bool recording = hooks.isRecording && hooks.isRecording();
        if (recording) {
            state = State::rehearsing;
            startingSilentTicks = 0;
            lastPos = spanStart;
            return;
        }

        const bool playing = hooks.isPlaying && hooks.isPlaying();
        if (playing) {
            startingSilentTicks = 0;
            return;
        }

        ++startingSilentTicks;
        if (startingSilentTicks > 15) {
            restoreSnapshot();
            state = State::idle;
            lap = 0;
            fraction = 0.0;
            pendingKeep = false;
            markedLap = 0;
            keptLap = 0;
            finishReason.clear();
            last = LastResult { "cancelled", 0, 0, 0 };
        }
        return;
    }

    if (state == State::rehearsing) {
        const double pos = hooks.positionBeats ? hooks.positionBeats() : spanStart;
        const double spanLength = std::max(spanEnd - spanStart, kBeatEpsilon);

        if (pos >= spanStart && pos < spanEnd && lap == 0)
            lap = 1;

        if (lap >= 1 && pos < lastPos - 0.5 * spanLength) {
            lap += 1;
            if (pendingKeep) {
                keptLap = lap - 1;
                finishReason = "keep";
                if (hooks.stop)
                    hooks.stop();
                fraction = juce::jlimit(0.0, 1.0, (pos - spanStart) / spanLength);
                lastPos = pos;
                state = State::finishing;
                finishingTicks = 0;
                return;
            }
        }

        fraction = juce::jlimit(0.0, 1.0, (pos - spanStart) / spanLength);
        lastPos = pos;

        const bool recording = hooks.isRecording && hooks.isRecording();
        if (! recording) {
            finishReason = "stop";
            state = State::finishing;
            finishingTicks = 1;
            return;
        }
        return;
    }

    if (state == State::finishing) {
        ++finishingTicks;
        const bool capturing = anyPlayerCapturing();
        if ((finishingTicks >= 10 && ! capturing) || finishingTicks >= 90) {
            finalise();
            state = State::idle;
        }
        return;
    }
}

bool RehearsalController::anyPlayerCapturing() const
{
    auto* komites = session.getKomitesController();
    if (komites == nullptr)
        return false;

    auto& edit = session.getEdit();
    for (auto* track : te::getAudioTracks(edit)) {
        if (track != nullptr && isPlayerTrack(*track) && komites->getCapturingPass(*track).has_value())
            return true;
    }

    return false;
}

void RehearsalController::restoreSnapshot()
{
    auto& edit = session.getEdit();
    auto& project = session.getProjectController();

    for (const auto& entry : snapshot) {
        auto* track = findTrackById(edit, entry.trackId);
        if (track == nullptr)
            continue;

        const int index = trackIndexFor(edit, track);
        if (project.isTrackArmed(*track) != entry.armed) {
            if (index >= 0)
                session.setTrackArmed(index, entry.armed);
            else
                project.setTrackArmed(*track, entry.armed);
        }

        if (project.isTrackMonitoring(*track) != entry.monitoring) {
            if (index >= 0)
                session.setTrackMonitoring(index, entry.monitoring);
            else
                project.setTrackMonitoring(*track, entry.monitoring);
        }
    }
}

void RehearsalController::finalise()
{
    auto& edit = session.getEdit();
    auto& project = session.getProjectController();

    const int laps = lap;
    int resolvedLap = 0;

    if (finishReason == "keep") {
        resolvedLap = keptLap;
    } else if (finishReason == "stop") {
        if (markedLap > 0)
            resolvedLap = markedLap;
        else if (lap <= 0)
            resolvedLap = 0;
        else if (fraction >= 0.9)
            resolvedLap = lap;
        else
            resolvedLap = std::max(1, lap - 1);
    }

    int tracksSelected = 0;

    if (resolvedLap > 0) {
        struct Selection {
            te::AudioTrack* track = nullptr;
            juce::String folderId;
            int takeIndex = 0;
        };
        std::vector<Selection> selections;

        auto collectSelection = [&](const TrackPlan& plan) {
            auto* track = findTrackById(edit, plan.trackId);
            if (track == nullptr)
                return;

            const auto folderId = project.findOverlappingTakeFolderId(*track, spanStart, spanEnd);
            if (folderId.isEmpty())
                return;

            const auto folder = project.getTakeFolder(*track, folderId);
            if (! folder.has_value())
                return;

            const int takeCount = static_cast<int>(folder->takes.size());
            if (takeCount <= plan.baselineTakes)
                return;

            // A take that knows its lap is found by it: a lap in which you played no note has no
            // take. Then the latest one before it is the nearest to what was heard.
            int chosenIndex = -1;
            {
                int nearest = -1;
                bool lapsKnown = false;

                for (int i = plan.baselineTakes; i < takeCount; ++i) {
                    const auto parsed = juce::JSON::parse(folder->takes[static_cast<std::size_t>(i)].metadataJson);
                    if (auto* object = parsed.getDynamicObject()) {
                        const auto lapValue = object->getProperty("lap");
                        if (lapValue.isInt() || lapValue.isDouble()) {
                            const int metadataLap = static_cast<int>(static_cast<double>(lapValue));
                            lapsKnown = true;
                            if (metadataLap == resolvedLap - 1) {
                                chosenIndex = i;
                                break;
                            }
                            if (metadataLap < resolvedLap - 1)
                                nearest = i;
                        }
                    }
                }

                if (chosenIndex < 0 && lapsKnown)
                    chosenIndex = nearest >= 0 ? nearest : plan.baselineTakes;
            }

            if (chosenIndex < 0) {
                chosenIndex = plan.baselineTakes + resolvedLap - 1;
                if (chosenIndex >= takeCount)
                    chosenIndex = takeCount - 1;
                if (chosenIndex < 0)
                    chosenIndex = 0;
            }

            if (chosenIndex >= 0 && chosenIndex < takeCount)
                selections.push_back({ track, folderId, chosenIndex });
        };

        for (const auto& plan : inputPlans)
            collectSelection(plan);
        for (const auto& plan : playerPlans)
            collectSelection(plan);

        if (! selections.empty()) {
            const auto label = "Keep Rehearsal Lap " + juce::String(resolvedLap);
            undo::beginTransaction(edit, label);
            {
                undo::BatchScope batch;
                for (const auto& selection : selections) {
                    // Over the span only: what plays before and after it stays.
                    project.applyQuickSwipeComp(*selection.track, selection.folderId, selection.takeIndex,
                                                spanStart, spanEnd, false);
                    ++tracksSelected;
                }
            }
            undo::nameTransaction(edit, label);
        }
    }

    // The restore (and turning the players off after Keep) joins the Keep step, so one undo
    // takes the rehearsal back; with nothing selected it gets a step of its own.
    if (tracksSelected == 0)
        undo::beginTransaction(edit, "Stop Rehearsing");

    restoreSnapshot();

    if (finishReason == "keep") {
        for (const auto& plan : playerPlans) {
            auto* track = findTrackById(edit, plan.trackId);
            if (track != nullptr) {
                const int index = trackIndexFor(edit, track);
                if (index >= 0) {
                    session.setTrackArmed(index, false);
                    session.setTrackMonitoring(index, false);
                } else {
                    project.setTrackArmed(*track, false);
                    project.setTrackMonitoring(*track, false);
                }
            }

            if (auto* service = session.getKomitesService())
                service->setWantsLive(plan.trackId, false);
        }

        session.setPositionBeats(spanStart);
        if (hooks.play)
            hooks.play();
    }

    last = LastResult { finishReason, resolvedLap, laps, tracksSelected };
    lap = 0;
    markedLap = 0;
    pendingKeep = false;
    keptLap = 0;
    finishReason.clear();
}

RehearsalController::Status RehearsalController::getStatus() const
{
    Status status;
    status.state = state;
    status.startBeat = spanStart;
    status.endBeat = spanEnd;
    status.lap = lap;
    status.fraction = fraction;
    status.pendingKeep = pendingKeep;
    status.markedLap = markedLap;
    status.last = last;
    status.playsOnTrackId = isActive() ? playsOnTrackId : juce::String();

    for (const auto& plan : inputPlans)
        status.inputTrackIds.add(plan.trackId);
    for (const auto& plan : playerPlans)
        status.playerTrackIds.add(plan.trackId);

    return status;
}

} // namespace kantus
