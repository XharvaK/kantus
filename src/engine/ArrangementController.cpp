#include "engine/ArrangementController.h"

#include "engine/AutomationController.h"
#include "engine/ChordController.h"
#include "engine/FreezeController.h"
#include "engine/KomitesController.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/TempoGrid.h"
#include "engine/TempoMapController.h"
#include "engine/RegionController.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <utility>

namespace kantus {

namespace {

constexpr double kBeatEps = 1.0e-6;
constexpr double kAudioCutFadeSeconds = 0.005;

using BeatPosition = te::BeatPosition;

bool holdsBeat(const ArrangementController::Piece& piece, double beat)
{
    return beat >= piece.oldStart - kBeatEps && beat < piece.oldEnd - kBeatEps;
}

/** A copy takes every bar it covers, also of a region that starts before it. */
bool touches(const ArrangementController::Piece& piece, double startBeat, double endBeat)
{
    return piece.copy ? startBeat < piece.oldEnd - kBeatEps && endBeat > piece.oldStart + kBeatEps : holdsBeat(piece, startBeat);
}

double beatOfTime(const te::Edit& edit, te::TimePosition time)
{
    return edit.tempoSequence.toBeats(time).inBeats();
}

double clipStartBeat(const te::Edit& edit, const te::Clip& clip)
{
    return beatOfTime(edit, clip.getPosition().getStart());
}

double clipEndBeat(const te::Edit& edit, const te::Clip& clip)
{
    return beatOfTime(edit, clip.getPosition().getEnd());
}

ArrangementController::Result makeError(const juce::String& code, const juce::String& message)
{
    ArrangementController::Result result;
    result.ok = false;
    result.errorCode = code;
    result.message = message;
    return result;
}

ArrangementController::Result noSuchSection()
{
    return makeError("noSuchSection", "That section no longer exists.");
}

/** Where the music itself is cut. A copy leaves the original whole. */
std::vector<double> collectEdges(const std::vector<ArrangementController::Piece>& pieces)
{
    std::vector<double> edges;
    for (const auto& piece : pieces) {
        if (piece.copy)
            continue;
        if (std::isfinite(piece.oldStart) && piece.oldStart > 0.0)
            edges.push_back(piece.oldStart);
        if (std::isfinite(piece.oldEnd) && piece.oldEnd > 0.0)
            edges.push_back(piece.oldEnd);
    }

    std::sort(edges.begin(), edges.end());
    edges.erase(std::unique(edges.begin(), edges.end(), [](double a, double b) {
        return std::abs(a - b) <= kBeatEps;
    }), edges.end());
    return edges;
}

bool isMusicClipTrack(const te::Track& track)
{
    if (track.isMarkerTrack() || track.isChordTrack())
        return false;

    return dynamic_cast<const te::AudioTrack*>(&track) != nullptr;
}

bool trackAffectedByPieces(const te::Edit& edit,
                           const ProjectController& pc,
                           const te::Track& track,
                           const std::vector<ArrangementController::Piece>& pieces,
                           const std::vector<double>& edges)
{
    if (auto* clipTrack = dynamic_cast<te::ClipTrack*>(const_cast<te::Track*>(&track))) {
        for (auto* clip : clipTrack->getClips()) {
            if (clip == nullptr || ProjectController::isTakeCompClip(*clip))
                continue;

            const double startBeat = clipStartBeat(edit, *clip);
            const double endBeat = clipEndBeat(edit, *clip);
            for (double edge : edges) {
                if (edge > startBeat + kBeatEps && edge < endBeat - kBeatEps)
                    return true;
            }

            const bool isMarker = dynamic_cast<te::MarkerClip*>(clip) != nullptr;
            bool covered = false;
            bool moved = false;
            bool copied = false;
            for (const auto& piece : pieces) {
                if (isMarker ? !holdsBeat(piece, startBeat) : !touches(piece, startBeat, endBeat))
                    continue;
                covered = true;
                if (piece.copy) {
                    if (!isMarker || piece.copyMarkers)
                        copied = true;
                } else if (std::abs(piece.newStart - piece.oldStart) > kBeatEps) {
                    moved = true;
                }
            }
            if (!covered || moved || copied)
                return true;
        }
    }

    if (auto* audio = dynamic_cast<te::AudioTrack*>(const_cast<te::Track*>(&track))) {
        for (const auto& folder : pc.getTakeFolders(*audio)) {
            for (double edge : edges) {
                if (edge > folder.startBeat + kBeatEps && edge < folder.endBeat - kBeatEps)
                    return true;
            }

            bool covered = false;
            bool moved = false;
            bool copied = false;
            for (const auto& piece : pieces) {
                if (!touches(piece, folder.startBeat, folder.endBeat))
                    continue;
                covered = true;
                if (piece.copy)
                    copied = true;
                else if (std::abs(piece.newStart - piece.oldStart) > kBeatEps)
                    moved = true;
            }
            if (!covered || moved || copied)
                return true;
        }
    }

    return false;
}

ArrangementController::Result checkPiecesRefused(const te::Edit& edit,
                                                 const ProjectController& pc,
                                                 const std::vector<ArrangementController::Piece>& pieces)
{
    if (edit.getTransport().isRecording())
        return makeError("recording", "Stop recording first.");

    const auto edges = collectEdges(pieces);

    for (auto* track : te::getAllTracks(edit)) {
        if (track == nullptr || !pc.isTrackProtected(*track))
            continue;

        if (trackAffectedByPieces(edit, pc, *track, pieces, edges)) {
            return makeError("trackProtected",
                             "Unprotect " + track->getName()
                                 + " first: protected tracks keep their regions.");
        }
    }

    for (auto* track : te::getAudioTracks(edit)) {
        if (track == nullptr || !FreezeController::isFrozen(*track))
            continue;

        if (trackAffectedByPieces(edit, pc, *track, pieces, edges)) {
            return makeError("trackFrozen",
                             "Unfreeze " + track->getName()
                                 + " first: frozen tracks keep their regions.");
        }
    }

    ArrangementController::Result result;
    result.ok = true;
    return result;
}

bool audioTrackOverlapsRange(const te::Edit& edit,
                             const ProjectController& pc,
                             const te::AudioTrack& track,
                             double startBeat,
                             double endBeat)
{
    for (auto* clip : track.getClips()) {
        if (clip == nullptr)
            continue;
        const double clipStart = clipStartBeat(edit, *clip);
        const double clipEnd = clipEndBeat(edit, *clip);
        if (clipEnd > startBeat + kBeatEps && clipStart < endBeat - kBeatEps)
            return true;
    }
    for (const auto& folder : pc.getTakeFolders(track)) {
        if (folder.endBeat > startBeat + kBeatEps && folder.startBeat < endBeat - kBeatEps)
            return true;
    }
    return false;
}

ArrangementController::Result checkClearRefused(const te::Edit& edit,
                                                const ProjectController& pc,
                                                double startBeat,
                                                double endBeat)
{
    if (edit.getTransport().isRecording())
        return makeError("recording", "Stop recording first.");

    for (auto* track : te::getAllTracks(edit)) {
        if (track == nullptr || !pc.isTrackProtected(*track))
            continue;

        auto* audio = dynamic_cast<te::AudioTrack*>(track);
        if (audio != nullptr && audioTrackOverlapsRange(edit, pc, *audio, startBeat, endBeat)) {
            return makeError("trackProtected",
                             "Unprotect " + track->getName()
                                 + " first: protected tracks keep their regions.");
        }
    }

    for (auto* track : te::getAudioTracks(edit)) {
        if (track == nullptr || !FreezeController::isFrozen(*track))
            continue;

        if (audioTrackOverlapsRange(edit, pc, *track, startBeat, endBeat)) {
            return makeError("trackFrozen",
                             "Unfreeze " + track->getName()
                                 + " first: frozen tracks keep their regions.");
        }
    }

    ArrangementController::Result result;
    result.ok = true;
    return result;
}

void normaliseMarkers(te::Edit& edit)
{
    const auto sections = ArrangementController::getSections(edit);
    for (const auto& section : sections) {
        auto* marker = MarkerController::findMarker(edit, section.markerId);
        if (marker == nullptr || section.endBeat <= section.startBeat)
            continue;

        const auto position = marker->getPosition();
        if (std::abs(beatOfTime(edit, position.getEnd()) - section.endBeat) <= kBeatEps)
            continue;

        marker->setEnd(edit.tempoSequence.toTime(BeatPosition::fromBeats(section.endBeat)), true);
    }
}

void cutClipsAtEdges(te::Edit& edit, std::vector<double> edges, bool includeChordTrack, const te::ClipTrack* only = nullptr)
{
    std::sort(edges.begin(), edges.end());
    edges.erase(std::unique(edges.begin(), edges.end(), [](double a, double b) {
        return std::abs(a - b) <= kBeatEps;
    }), edges.end());

    if (edges.empty())
        return;

    for (auto* clipTrack : te::getClipTracks(edit)) {
        if (clipTrack == nullptr || (only != nullptr && clipTrack != only))
            continue;

        if (auto* track = dynamic_cast<te::Track*>(clipTrack)) {
            if (track->isMarkerTrack())
                continue;
            if (!includeChordTrack && track->isChordTrack())
                continue;
        }

        for (double edge : edges) {
            if (!(edge > 0.0))
                continue;

            const auto cutTime = edit.tempoSequence.toTime(BeatPosition::fromBeats(edge));
            juce::Array<te::Clip*> clips;
            for (auto* clip : clipTrack->getClips())
                if (clip != nullptr)
                    clips.add(clip);

            for (auto* clip : clips) {
                if (clip == nullptr || ProjectController::isTakeCompClip(*clip))
                    continue;

                const double startBeat = clipStartBeat(edit, *clip);
                const double endBeat = clipEndBeat(edit, *clip);
                if (edge <= startBeat + kBeatEps || edge >= endBeat - kBeatEps)
                    continue;

                if (auto* right = clipTrack->splitClip(*clip, cutTime)) {
                    if (auto* audioLeft = dynamic_cast<te::AudioClipBase*>(clip))
                        audioLeft->setFadeOut(te::TimeDuration::fromSeconds(kAudioCutFadeSeconds));
                    if (auto* audioRight = dynamic_cast<te::AudioClipBase*>(right))
                        audioRight->setFadeIn(te::TimeDuration::fromSeconds(kAudioCutFadeSeconds));
                }
            }
        }
    }
}

/** Each take folder that reaches across an edge becomes two, with all its takes in both. */
void cutFoldersAtEdges(te::Edit& edit, ProjectController& pc, const std::vector<double>& edges)
{
    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr)
            for (const double edge : edges)
                for (const auto& folder : pc.getTakeFolders(*track))
                    pc.splitTakeFolder(*track, folder.id, edge);
}

struct ClipSnapshot {
    te::Clip* clip = nullptr;
    te::ClipTrack* track = nullptr;
    double startBeat = 0.0;
    double endBeat = 0.0;
    double contentStartBeat = 0.0;
    int markerId = 0;
    bool isMarker = false;
};

std::vector<ClipSnapshot> snapshotClips(const te::Edit& edit)
{
    std::vector<ClipSnapshot> result;
    for (auto* clipTrack : te::getClipTracks(edit)) {
        if (clipTrack == nullptr)
            continue;

        for (auto* clip : clipTrack->getClips()) {
            if (clip == nullptr || ProjectController::isTakeCompClip(*clip))
                continue;

            ClipSnapshot snapshot;
            snapshot.clip = clip;
            snapshot.track = clipTrack;
            const auto position = clip->getPosition();
            snapshot.startBeat = beatOfTime(edit, position.getStart());
            snapshot.endBeat = beatOfTime(edit, position.getEnd());
            snapshot.contentStartBeat = beatOfTime(edit, position.getStartOfSource());
            if (auto* marker = dynamic_cast<te::MarkerClip*>(clip)) {
                snapshot.isMarker = true;
                snapshot.markerId = marker->getMarkerID();
            }
            result.push_back(snapshot);
        }
    }
    return result;
}

struct FolderSnapshot {
    te::AudioTrack* track = nullptr;
    juce::String id;
    double startBeat = 0.0;
    double endBeat = 0.0;
};

std::vector<FolderSnapshot> snapshotFolders(const te::Edit& edit, const ProjectController& pc)
{
    std::vector<FolderSnapshot> result;
    for (auto* track : te::getAudioTracks(edit)) {
        if (track == nullptr)
            continue;

        for (const auto& folder : pc.getTakeFolders(*track)) {
            FolderSnapshot snapshot;
            snapshot.track = track;
            snapshot.id = folder.id;
            snapshot.startBeat = folder.startBeat;
            snapshot.endBeat = folder.endBeat;
            result.push_back(snapshot);
        }
    }
    return result;
}

void placeClip(te::Edit& edit,
               te::Clip& clip,
               double startBeat,
               double endBeat,
               double contentStartBeat,
               double deltaBeats)
{
    auto& tempoSequence = edit.tempoSequence;
    if (RegionController::followsBeats(clip)) {
        const auto newStart = tempoSequence.toTime(BeatPosition::fromBeats(startBeat + deltaBeats));
        const auto newEnd = tempoSequence.toTime(BeatPosition::fromBeats(endBeat + deltaBeats));
        const auto newContentStart = tempoSequence.toTime(BeatPosition::fromBeats(contentStartBeat + deltaBeats));
        clip.setPosition({ { newStart, newEnd }, newStart - newContentStart });
        return;
    }

    const auto position = clip.getPosition();
    const auto length = position.getLength();
    const auto newStart = tempoSequence.toTime(BeatPosition::fromBeats(startBeat + deltaBeats));
    clip.setPosition({ { newStart, newStart + length }, position.getOffset() });
}

/** Cuts the clip down to these bars, the way a cut in the song would. */
te::Clip* keepBetween(te::Edit& edit, te::Clip& clip, double fromBeat, double toBeat)
{
    auto* track = clip.getClipTrack();
    auto* kept = &clip;
    const auto shortFade = te::TimeDuration::fromSeconds(kAudioCutFadeSeconds);

    if (track != nullptr && clipStartBeat(edit, *kept) < fromBeat - kBeatEps)
        if (auto* right = track->splitClip(*kept, edit.tempoSequence.toTime(BeatPosition::fromBeats(fromBeat)))) {
            kept->removeFromParent();
            kept = right;
            if (auto* audio = dynamic_cast<te::AudioClipBase*>(kept))
                audio->setFadeIn(shortFade);
        }

    if (track != nullptr && clipEndBeat(edit, *kept) > toBeat + kBeatEps)
        if (auto* right = track->splitClip(*kept, edit.tempoSequence.toTime(BeatPosition::fromBeats(toBeat)))) {
            right->removeFromParent();
            if (auto* audio = dynamic_cast<te::AudioClipBase*>(kept))
                audio->setFadeOut(shortFade);
        }

    return kept;
}

te::Clip* copyClipForSnapshot(te::Edit& edit, const ClipSnapshot& snapshot, int& newMarkerId)
{
    newMarkerId = 0;
    if (snapshot.clip == nullptr || snapshot.track == nullptr)
        return nullptr;

    if (snapshot.isMarker) {
        const int freshId = edit.getMarkerManager().getNextUniqueID();
        const auto baseCopy = te::ClipCopy::fromClip(*snapshot.clip).withNewItemID(edit);
        auto state = baseCopy.getState().createCopy();
        state.setProperty(te::IDs::markerID, freshId, nullptr);
        const auto markerCopy = te::ClipCopy::fromClipboardState(std::move(state), baseCopy.wasInLauncher());
        auto* inserted = te::insertClipCopy(*snapshot.track, markerCopy);
        if (inserted != nullptr)
            newMarkerId = freshId;
        return inserted;
    }

    const auto clipCopy = te::ClipCopy::fromClip(*snapshot.clip).withNewItemID(edit);
    return te::insertClipCopy(*snapshot.track, clipCopy);
}

void applySectionStyles(te::Edit& edit, const std::map<int, int>& copiedMarkers)
{
    std::set<int> existingMarkers;
    for (const auto& marker : MarkerController::getSectionMarkers(edit))
        existingMarkers.insert(marker.markerId);

    auto& um = edit.getUndoManager();

    for (auto* track : te::getAllTracks(edit)) {
        if (track == nullptr || !komites::KomitesController::isPlayerTrack(*track))
            continue;

        auto stateNode = track->state.getChildWithName(komites::KomitesController::kStateNode);
        if (!stateNode.isValid())
            continue;

        auto state = komites::KomitesController::PlayerState::fromValueTree(stateNode);
        bool changed = false;

        for (const auto& [oldMarkerId, newMarkerId] : copiedMarkers) {
            bool alreadyPresent = false;
            for (int i = 0; i < state.sections.size(); ++i) {
                if (state.sections.getReference(i).markerId == newMarkerId) {
                    alreadyPresent = true;
                    break;
                }
            }
            if (alreadyPresent)
                continue;

            for (int i = 0; i < state.sections.size(); ++i) {
                if (state.sections.getReference(i).markerId == oldMarkerId) {
                    auto copy = state.sections.getReference(i);
                    copy.markerId = newMarkerId;
                    state.sections.add(copy);
                    changed = true;
                    break;
                }
            }
        }

        for (int i = state.sections.size(); --i >= 0;) {
            if (existingMarkers.find(state.sections.getReference(i).markerId) == existingMarkers.end()) {
                state.sections.remove(i);
                changed = true;
            }
        }

        if (!changed)
            continue;

        track->state.removeChild(stateNode, &um);
        track->state.addChild(state.toValueTree(), -1, &um);
    }
}

class MapTransportAction final : public juce::UndoableAction {
public:
    MapTransportAction(te::Edit& editRef,
                       te::TimeRange oldLoopRange,
                       te::TimeRange newLoopRange,
                       te::TimePosition oldPlayhead,
                       te::TimePosition newPlayhead)
        : edit(editRef),
          oldLoop(oldLoopRange),
          newLoop(newLoopRange),
          oldPlay(oldPlayhead),
          newPlay(newPlayhead)
    {
    }

    bool perform() override
    {
        auto& transport = edit.getTransport();
        transport.setLoopRange(newLoop);
        transport.setPosition(newPlay);
        return true;
    }

    bool undo() override
    {
        auto& transport = edit.getTransport();
        transport.setLoopRange(oldLoop);
        transport.setPosition(oldPlay);
        return true;
    }

    int getSizeInUnits() override { return 1; }

private:
    te::Edit& edit;
    te::TimeRange oldLoop;
    te::TimeRange newLoop;
    te::TimePosition oldPlay;
    te::TimePosition newPlay;
};

/** The cycle Kantus puts around a new band's bars is around the whole song. It stays that while the
    song grows, or a song started with a groove would never play to its end. */
bool cycleIsWholeSong(const te::Edit& edit)
{
    const auto loop = edit.getTransport().getLoopRange();
    const auto sections = ArrangementController::getSections(edit);
    const double end = std::max(sections.empty() ? 0.0 : sections.back().endBeat, beatOfTime(edit, te::TimePosition() + edit.getLength()));
    return end > kBeatEps && beatOfTime(edit, loop.getStart()) <= kBeatEps && beatOfTime(edit, loop.getEnd()) >= end - 0.05;
}

void mapTransport(te::Edit& edit, const std::vector<ArrangementController::Piece>& pieces, bool wholeSong)
{
    auto& tempoSequence = edit.tempoSequence;
    auto& transport = edit.getTransport();
    const auto oldLoop = transport.getLoopRange();
    const auto oldPlayhead = transport.getPosition();

    auto mapBeat = [&pieces](double beat) {
        for (const auto& piece : pieces) {
            if (!piece.copy && holdsBeat(piece, beat))
                return piece.newStart + (beat - piece.oldStart);
        }

        const ArrangementController::Piece* next = nullptr;
        for (const auto& piece : pieces) {
            if (piece.oldStart > beat + kBeatEps
                && (next == nullptr || piece.oldStart < next->oldStart))
                next = &piece;
        }
        if (next != nullptr)
            return next->newStart;
        return beat;
    };

    const double oldLoopStartBeat = beatOfTime(edit, oldLoop.getStart());
    const double oldLoopEndBeat = beatOfTime(edit, oldLoop.getEnd());
    const double oldPlayheadBeat = beatOfTime(edit, oldPlayhead);

    // The end goes with the music before it, not with what comes next.
    const double newLoopStartBeat = wholeSong ? oldLoopStartBeat : mapBeat(oldLoopStartBeat);
    double newLoopEndBeat = mapBeat(oldLoopEndBeat);
    for (const auto& piece : pieces)
        if (! wholeSong && ! piece.copy && oldLoopEndBeat > piece.oldStart + kBeatEps && oldLoopEndBeat <= piece.oldEnd + kBeatEps)
            newLoopEndBeat = piece.newStart + (oldLoopEndBeat - piece.oldStart);
    if (newLoopEndBeat <= newLoopStartBeat) // one of the two moved past the other
        newLoopEndBeat = newLoopStartBeat + std::max(0.0, oldLoopEndBeat - oldLoopStartBeat);

    const auto newLoop = te::TimeRange{
        tempoSequence.toTime(BeatPosition::fromBeats(newLoopStartBeat)),
        tempoSequence.toTime(BeatPosition::fromBeats(newLoopEndBeat))
    };
    const auto newPlayhead = tempoSequence.toTime(BeatPosition::fromBeats(mapBeat(oldPlayheadBeat)));

    if (newLoop != oldLoop || newPlayhead != oldPlayhead) {
        edit.getUndoManager().perform(new MapTransportAction(edit, oldLoop, newLoop,
                                                             oldPlayhead, newPlayhead));
    }
}

const ArrangementController::Section* findSection(const std::vector<ArrangementController::Section>& sections,
                                                  int markerId)
{
    for (const auto& section : sections) {
        if (section.markerId == markerId)
            return &section;
    }
    return nullptr;
}

double targetBeat(const std::vector<ArrangementController::Section>& sections, int beforeMarkerId)
{
    if (beforeMarkerId == 0)
        return sections.empty() ? 0.0 : sections.back().endBeat;

    if (const auto* target = findSection(sections, beforeMarkerId))
        return target->startBeat;

    return std::numeric_limits<double>::quiet_NaN();
}

struct AutomationSnapshotEntry {
    te::AutomatableParameter* parameter = nullptr;
    std::vector<AutomationController::Point> points;
};

std::vector<AutomationSnapshotEntry> snapshotAutomation(te::Edit& edit, AutomationController& automation)
{
    std::vector<AutomationSnapshotEntry> entries;

    auto add = [&](te::AutomatableParameter* parameter) {
        if (parameter == nullptr || parameter->getCurve().getNumPoints() == 0)
            return;

        entries.push_back({ parameter, automation.getPoints(*parameter) });
    };

    for (auto* track : te::getAllTracks(edit)) {
        if (track == nullptr)
            continue;
        for (const auto& ref : AutomationController::collectParameters(*track)) {
            if (ref.parameter != nullptr)
                add(ref.parameter.get());
        }
    }

    for (const auto& ref : AutomationController::collectMasterParameters(edit)) {
        if (ref.parameter != nullptr)
            add(ref.parameter.get());
    }

    return entries;
}

std::vector<AutomationController::Point> mappedAutomationPoints(
    AutomationController& automation,
    te::AutomatableParameter& parameter,
    const std::vector<AutomationController::Point>& oldPoints,
    const std::vector<ArrangementController::Piece>& pieces)
{
    std::vector<const ArrangementController::Piece*> ordered;
    ordered.reserve(pieces.size());
    for (const auto& piece : pieces)
        ordered.push_back(&piece);

    std::stable_sort(ordered.begin(), ordered.end(), [](const auto* a, const auto* b) {
        return a->newStart < b->newStart;
    });

    std::vector<AutomationController::Point> points;
    for (const auto* piece : ordered) {
        // An empty piece (an insert at beat 0) carries nothing; skipping it keeps stray points out.
        if (piece->oldEnd - piece->oldStart <= kBeatEps)
            continue;

        bool hasPointAtOldStart = false;
        for (const auto& oldPoint : oldPoints) {
            if (std::abs(oldPoint.beat - piece->oldStart) <= kBeatEps) {
                hasPointAtOldStart = true;
                break;
            }
        }

        if (!hasPointAtOldStart) {
            AutomationController::Point startPoint;
            startPoint.beat = piece->newStart;
            startPoint.value = automation.valueAt(parameter, piece->oldStart);
            startPoint.curve = 0.0f;
            points.push_back(startPoint);
        }

        for (const auto& oldPoint : oldPoints) {
            if (oldPoint.beat >= piece->oldStart - kBeatEps
                && oldPoint.beat < piece->oldEnd - kBeatEps) {
                AutomationController::Point moved;
                moved.beat = piece->newStart + (oldPoint.beat - piece->oldStart);
                moved.value = oldPoint.value;
                moved.curve = oldPoint.curve;
                points.push_back(moved);
            }
        }

        if (std::isfinite(piece->oldEnd)) {
            AutomationController::Point endPoint;
            endPoint.beat = piece->newStart + (piece->oldEnd - piece->oldStart);
            endPoint.value = automation.valueAt(parameter, piece->oldEnd - 1.0e-6);
            endPoint.curve = 0.0f;
            points.push_back(endPoint);
        }
    }

    std::stable_sort(points.begin(), points.end(), [](const auto& a, const auto& b) {
        return a.beat < b.beat;
    });
    return points;
}

bool sameAutomationPoints(const std::vector<AutomationController::Point>& a,
                          const std::vector<AutomationController::Point>& b)
{
    if (a.size() != b.size())
        return false;

    for (std::size_t i = 0; i < a.size(); ++i) {
        if (std::abs(a[i].beat - b[i].beat) > kBeatEps)
            return false;
        if (std::abs(a[i].value - b[i].value) > 1.0e-6f)
            return false;
        if (std::abs(a[i].curve - b[i].curve) > 1.0e-6f)
            return false;
    }
    return true;
}

bool hasPointAtBeat(const std::vector<TempoMapController::TempoPoint>& points, double beat)
{
    for (const auto& point : points) {
        if (std::abs(point.startBeat - beat) <= kBeatEps)
            return true;
    }
    return false;
}

bool hasPointAtBeat(const std::vector<TempoMapController::SignaturePoint>& points, double beat)
{
    for (const auto& point : points) {
        if (std::abs(point.startBeat - beat) <= kBeatEps)
            return true;
    }
    return false;
}

struct MappedTempoMap {
    std::vector<TempoMapController::TempoPoint> tempos;
    std::vector<TempoMapController::SignaturePoint> signatures;
};

constexpr double kRampEndGapBeats = 1.0 / 64.0;

int findTempoPointAtBeat(const std::vector<TempoMapController::TempoPoint>& points, double beat)
{
    for (int i = 0; i < static_cast<int>(points.size()); ++i) {
        if (std::abs(points[static_cast<std::size_t>(i)].startBeat - beat) <= kBeatEps)
            return i;
    }
    return -1;
}

int governingOldPoint(const std::vector<TempoMapController::TempoPoint>& points, double beat)
{
    int found = -1;
    for (int i = 0; i < static_cast<int>(points.size()); ++i) {
        const auto& point = points[static_cast<std::size_t>(i)];
        if (point.startBeat >= beat - kBeatEps)
            continue;
        if (found < 0
            || point.startBeat >= points[static_cast<std::size_t>(found)].startBeat)
            found = i;
    }
    return found;
}

int nextOldPointAfter(const std::vector<TempoMapController::TempoPoint>& points, int index)
{
    if (index < 0 || index >= static_cast<int>(points.size()))
        return -1;

    int found = -1;
    const auto& point = points[static_cast<std::size_t>(index)];
    for (int i = 0; i < static_cast<int>(points.size()); ++i) {
        const auto& candidate = points[static_cast<std::size_t>(i)];
        if (i == index || candidate.startBeat <= point.startBeat + kBeatEps)
            continue;
        if (found < 0
            || candidate.startBeat < points[static_cast<std::size_t>(found)].startBeat)
            found = i;
    }
    return found;
}

bool rampsInto(const std::vector<TempoMapController::TempoPoint>& points,
               double beat,
               int* governingOut = nullptr,
               int* nextOut = nullptr)
{
    const int governing = governingOldPoint(points, beat);
    if (governingOut != nullptr)
        *governingOut = governing;
    if (nextOut != nullptr)
        *nextOut = -1;

    if (governing < 0)
        return false;

    const auto& point = points[static_cast<std::size_t>(governing)];
    if (point.curve > 1.0f - 1.0e-6f)
        return false;

    const int next = nextOldPointAfter(points, governing);
    if (next < 0)
        return false;
    if (nextOut != nullptr)
        *nextOut = next;

    return std::abs(points[static_cast<std::size_t>(next)].bpm - point.bpm) > 1.0e-4;
}

double tempoFromLeft(const std::vector<TempoMapController::TempoPoint>& points,
                     const TempoMapController& map,
                     double beat)
{
    int governing = -1;
    int next = -1;
    if (rampsInto(points, beat, &governing, &next)
        && std::abs(points[static_cast<std::size_t>(next)].startBeat - beat) <= kBeatEps) {
        return points[static_cast<std::size_t>(next)].bpm;
    }
    return map.getBpmAtBeat(beat);
}

MappedTempoMap mapTempoAndSignaturePoints(
    const TempoMapController& map,
    const std::vector<TempoMapController::TempoPoint>& oldTempos,
    const std::vector<TempoMapController::SignaturePoint>& oldSignatures,
    const std::vector<ArrangementController::Piece>& pieces)
{
    std::vector<const ArrangementController::Piece*> ordered;
    ordered.reserve(pieces.size());
    for (const auto& piece : pieces)
        ordered.push_back(&piece);
    std::stable_sort(ordered.begin(), ordered.end(), [](const auto* a, const auto* b) {
        return a->newStart < b->newStart;
    });

    std::vector<const ArrangementController::Piece*> active;
    active.reserve(ordered.size());
    for (const auto* piece : ordered) {
        if (piece->oldEnd - piece->oldStart <= kBeatEps)
            continue;
        active.push_back(piece);
    }

    auto joined = [](const ArrangementController::Piece& a,
                     const ArrangementController::Piece& b) {
        if (!std::isfinite(a.oldEnd))
            return false;
        const double aNewEnd = a.newStart + (a.oldEnd - a.oldStart);
        return std::abs(a.oldEnd - b.oldStart) <= kBeatEps
               && std::abs(aNewEnd - b.newStart) <= kBeatEps;
    };

    auto pieceStartingAt = [&active](double beat) -> const ArrangementController::Piece* {
        for (const auto* piece : active) {
            if (std::abs(piece->newStart - beat) <= kBeatEps)
                return piece;
        }
        return nullptr;
    };

    auto firstTempoOfPiece = [&](const ArrangementController::Piece* piece) {
        if (piece == nullptr)
            return 0.0;
        const int index = findTempoPointAtBeat(oldTempos, piece->oldStart);
        if (index >= 0)
            return oldTempos[static_cast<std::size_t>(index)].bpm;
        return map.getBpmAtBeat(piece->oldStart);
    };

    MappedTempoMap mapped;
    for (std::size_t i = 0; i < active.size(); ++i) {
        const auto& piece = *active[i];
        const auto* previous = i > 0 ? active[i - 1] : nullptr;
        const auto* next = i + 1 < active.size() ? active[i + 1] : nullptr;
        const bool joinedFromPrev = previous != nullptr && joined(*previous, piece);
        const bool joinedToNext = next != nullptr && joined(piece, *next);
        const double delta = piece.newStart - piece.oldStart;

        if (!joinedFromPrev && !hasPointAtBeat(oldTempos, piece.oldStart)) {
            TempoMapController::TempoPoint startPoint;
            startPoint.startBeat = piece.newStart;
            startPoint.bpm = map.getBpmAtBeat(piece.oldStart);
            int governing = -1;
            startPoint.curve = rampsInto(oldTempos, piece.oldStart, &governing)
                                   ? oldTempos[static_cast<std::size_t>(governing)].curve
                                   : TempoMapController::kStepCurve;
            mapped.tempos.push_back(startPoint);
        }
        for (const auto& oldPoint : oldTempos) {
            if (oldPoint.startBeat >= piece.oldStart - kBeatEps
                && oldPoint.startBeat < piece.oldEnd - kBeatEps) {
                auto moved = oldPoint;
                moved.index = -1;
                moved.startBeat = oldPoint.startBeat + delta;
                mapped.tempos.push_back(moved);
            }
        }

        if (std::isfinite(piece.oldEnd) && !joinedToNext) {
            int governing = -1;
            if (rampsInto(oldTempos, piece.oldEnd, &governing)) {
                const double endTempo = tempoFromLeft(oldTempos, map, piece.oldEnd);
                const double newEnd = piece.newStart + (piece.oldEnd - piece.oldStart);
                const auto* nextPiece = pieceStartingAt(newEnd);
                if (nextPiece == nullptr) {
                    TempoMapController::TempoPoint endPoint;
                    endPoint.startBeat = newEnd;
                    endPoint.bpm = endTempo;
                    endPoint.curve = TempoMapController::kStepCurve;
                    mapped.tempos.push_back(endPoint);
                } else if (std::abs(firstTempoOfPiece(nextPiece) - endTempo) > 1.0e-4) {
                    const double governingNewBeat = std::max(
                        piece.newStart,
                        oldTempos[static_cast<std::size_t>(governing)].startBeat + delta);
                    if (governingNewBeat < newEnd - kRampEndGapBeats) {
                        TempoMapController::TempoPoint endPoint;
                        endPoint.startBeat = newEnd - kRampEndGapBeats;
                        endPoint.bpm = endTempo;
                        endPoint.curve = TempoMapController::kStepCurve;
                        mapped.tempos.push_back(endPoint);
                    }
                }
            }
        }

        if (!hasPointAtBeat(oldSignatures, piece.oldStart)) {
            auto startSignature = map.getSignatureAtBeat(piece.oldStart);
            startSignature.index = -1;
            startSignature.startBeat = piece.newStart;
            mapped.signatures.push_back(startSignature);
        }
        for (const auto& oldPoint : oldSignatures) {
            if (oldPoint.startBeat >= piece.oldStart - kBeatEps
                && oldPoint.startBeat < piece.oldEnd - kBeatEps) {
                auto moved = oldPoint;
                moved.index = -1;
                moved.startBeat = oldPoint.startBeat + delta;
                mapped.signatures.push_back(moved);
            }
        }
    }

    std::stable_sort(mapped.tempos.begin(), mapped.tempos.end(),
                     [](const auto& a, const auto& b) { return a.startBeat < b.startBeat; });
    std::vector<TempoMapController::TempoPoint> uniqueTempos;
    for (const auto& point : mapped.tempos) {
        if (!uniqueTempos.empty()
            && std::abs(point.startBeat - uniqueTempos.back().startBeat) <= kBeatEps)
            uniqueTempos.back() = point;
        else
            uniqueTempos.push_back(point);
    }
    mapped.tempos.clear();
    for (const auto& point : uniqueTempos) {
        if (!mapped.tempos.empty()
            && std::abs(point.curve - TempoMapController::kStepCurve) <= 1.0e-6f
            && std::abs(mapped.tempos.back().curve - TempoMapController::kStepCurve) <= 1.0e-6f
            && std::abs(point.bpm - mapped.tempos.back().bpm) <= 1.0e-4)
            continue;
        mapped.tempos.push_back(point);
    }

    std::stable_sort(mapped.signatures.begin(), mapped.signatures.end(),
                     [](const auto& a, const auto& b) { return a.startBeat < b.startBeat; });
    std::vector<TempoMapController::SignaturePoint> uniqueSignatures;
    for (const auto& point : mapped.signatures) {
        if (!uniqueSignatures.empty()
            && std::abs(point.startBeat - uniqueSignatures.back().startBeat) <= kBeatEps)
            uniqueSignatures.back() = point;
        else
            uniqueSignatures.push_back(point);
    }
    mapped.signatures.clear();
    for (const auto& point : uniqueSignatures) {
        if (!mapped.signatures.empty()
            && point.numerator == mapped.signatures.back().numerator
            && point.denominator == mapped.signatures.back().denominator)
            continue;
        mapped.signatures.push_back(point);
    }

    if (mapped.tempos.empty() || mapped.tempos.front().startBeat > kBeatEps) {
        TempoMapController::TempoPoint startPoint;
        startPoint.startBeat = 0.0;
        startPoint.bpm = map.getBpmAtBeat(0.0);
        startPoint.curve = TempoMapController::kStepCurve;
        mapped.tempos.insert(mapped.tempos.begin(), startPoint);
    } else if (mapped.tempos.front().startBeat < kBeatEps) {
        mapped.tempos.front().startBeat = 0.0;
    }

    if (mapped.signatures.empty() || mapped.signatures.front().startBeat > kBeatEps) {
        auto startSignature = map.getSignatureAtBeat(0.0);
        startSignature.index = -1;
        startSignature.startBeat = 0.0;
        mapped.signatures.insert(mapped.signatures.begin(), startSignature);
    } else if (mapped.signatures.front().startBeat < kBeatEps) {
        mapped.signatures.front().startBeat = 0.0;
    }

    return mapped;
}

bool sameTempoPoints(const std::vector<TempoMapController::TempoPoint>& a,
                     const std::vector<TempoMapController::TempoPoint>& b)
{
    if (a.size() != b.size())
        return false;

    for (std::size_t i = 0; i < a.size(); ++i) {
        if (std::abs(a[i].startBeat - b[i].startBeat) > kBeatEps)
            return false;
        if (std::abs(a[i].bpm - b[i].bpm) > 1.0e-4)
            return false;
        if (std::abs(a[i].curve - b[i].curve) > 1.0e-6f)
            return false;
    }
    return true;
}

bool sameSignaturePoints(const std::vector<TempoMapController::SignaturePoint>& a,
                         const std::vector<TempoMapController::SignaturePoint>& b)
{
    if (a.size() != b.size())
        return false;

    for (std::size_t i = 0; i < a.size(); ++i) {
        if (std::abs(a[i].startBeat - b[i].startBeat) > kBeatEps)
            return false;
        if (a[i].numerator != b[i].numerator || a[i].denominator != b[i].denominator)
            return false;
    }
    return true;
}

} // namespace

std::vector<ArrangementController::Section> ArrangementController::getSections(const te::Edit& edit)
{
    const auto markers = MarkerController::getSectionMarkers(edit);
    std::vector<Section> sections;
    sections.reserve(markers.size());

    for (std::size_t i = 0; i < markers.size(); ++i) {
        const auto& marker = markers[i];
        Section section;
        section.markerId = marker.markerId;
        section.name = marker.name;
        section.startBeat = marker.startBeat;
        if (i + 1 < markers.size()) {
            section.endBeat = markers[i + 1].startBeat;
        } else {
            const double length = marker.lengthBeats > 0.0
                                      ? marker.lengthBeats
                                      : MarkerController::defaultSectionLength(edit, marker.startBeat);
            section.endBeat = marker.startBeat + length;
        }
        sections.push_back(std::move(section));
    }

    return sections;
}

bool ArrangementController::sectionHasRegions(const te::Edit& edit, int markerId)
{
    const auto sections = getSections(edit);
    const auto* section = findSection(sections, markerId);
    if (section == nullptr)
        return false;

    for (auto* track : te::getAudioTracks(edit)) {
        if (track == nullptr)
            continue;

        for (auto* clip : track->getClips()) {
            if (clip == nullptr)
                continue;

            const double startBeat = clipStartBeat(edit, *clip);
            const double endBeat = clipEndBeat(edit, *clip);
            if (endBeat > section->startBeat + kBeatEps && startBeat < section->endBeat - kBeatEps)
                return true;
        }
    }

    return false;
}

ArrangementController::Result ArrangementController::moveSection(te::Edit& edit,
                                                                 ProjectController& pc,
                                                                 int markerId,
                                                                 int beforeMarkerId)
{
    const auto sections = getSections(edit);
    const auto* section = findSection(sections, markerId);
    if (section == nullptr)
        return noSuchSection();

    const double at = targetBeat(sections, beforeMarkerId);
    if (! std::isfinite(at))
        return noSuchSection();

    const double s = section->startBeat;
    const double e = section->endBeat;
    const double len = e - s;

    if (std::abs(at - s) <= kBeatEps || std::abs(at - e) <= kBeatEps) {
        Result result;
        result.ok = true;
        result.markerId = markerId;
        return result;
    }

    const double infinity = std::numeric_limits<double>::infinity();
    std::vector<Piece> pieces;
    if (at < s) {
        pieces = {
            { 0.0, at, 0.0, false, true },
            { s, e, at, false, true },
            { at, s, at + len, false, true },
            { e, infinity, e, false, true }
        };
    } else if (at > e) {
        pieces = {
            { 0.0, s, 0.0, false, true },
            { e, at, s, false, true },
            { s, e, at - len, false, true },
            { at, infinity, at, false, true }
        };
    } else {
        Result result;
        result.ok = true;
        result.markerId = markerId;
        return result;
    }

    const auto refused = checkPiecesRefused(edit, pc, pieces);
    if (!refused.ok)
        return refused;

    undo::beginTransaction(edit, "Move Section");
    undo::BatchScope batch;
    normaliseMarkers(edit);

    auto result = applyPieces(edit, pc, pieces);
    if (result.ok)
        result.markerId = markerId;
    return result;
}

ArrangementController::Result ArrangementController::copySection(te::Edit& edit,
                                                                 ProjectController& pc,
                                                                 int markerId,
                                                                 int beforeMarkerId)
{
    const auto sections = getSections(edit);
    const auto* section = findSection(sections, markerId);
    if (section == nullptr)
        return noSuchSection();

    const double at = targetBeat(sections, beforeMarkerId);
    if (! std::isfinite(at))
        return noSuchSection();

    const double s = section->startBeat;
    const double e = section->endBeat;
    const double len = e - s;
    const double infinity = std::numeric_limits<double>::infinity();

    const std::vector<Piece> pieces = {
        { 0.0, at, 0.0, false, true },
        { at, infinity, at + len, false, true },
        { s, e, at, true, true }
    };

    const auto refused = checkPiecesRefused(edit, pc, pieces);
    if (!refused.ok)
        return refused;

    undo::beginTransaction(edit, "Copy Section");
    undo::BatchScope batch;
    normaliseMarkers(edit);

    return applyPieces(edit, pc, pieces);
}

ArrangementController::Result ArrangementController::deleteSection(te::Edit& edit,
                                                                   ProjectController& pc,
                                                                   int markerId)
{
    const auto sections = getSections(edit);
    const auto* section = findSection(sections, markerId);
    if (section == nullptr)
        return noSuchSection();

    const double s = section->startBeat;
    const double e = section->endBeat;

    if (sectionHasRegions(edit, markerId)) {
        const auto refused = checkClearRefused(edit, pc, s, e);
        if (!refused.ok)
            return refused;

        undo::beginTransaction(edit, "Clear Section");
        undo::BatchScope batch;
        normaliseMarkers(edit);

        cutClipsAtEdges(edit, { s, e }, false);
        cutFoldersAtEdges(edit, pc, { s, e });

        for (auto* clipTrack : te::getClipTracks(edit)) {
            auto* track = dynamic_cast<te::Track*>(clipTrack);
            if (track == nullptr || !isMusicClipTrack(*track))
                continue;

            juce::Array<te::Clip*> toRemove;
            for (auto* clip : clipTrack->getClips()) {
                if (clip == nullptr || ProjectController::isTakeCompClip(*clip))
                    continue;

                const double clipStart = clipStartBeat(edit, *clip);
                const double clipEnd = clipEndBeat(edit, *clip);
                if (clipStart < e - kBeatEps && clipEnd > s + kBeatEps)
                    toRemove.add(clip);
            }
            for (auto* clip : toRemove)
                clip->removeFromParent();
        }

        std::vector<std::pair<te::AudioTrack*, juce::String>> foldersToDelete;
        for (auto* track : te::getAudioTracks(edit)) {
            if (track == nullptr)
                continue;
            for (const auto& folder : pc.getTakeFolders(*track)) {
                if (folder.startBeat >= s - kBeatEps && folder.startBeat < e - kBeatEps)
                    foldersToDelete.emplace_back(track, folder.id);
            }
        }
        for (const auto& [track, id] : foldersToDelete)
            pc.deleteTakeFolder(*track, id);

        Result result;
        result.ok = true;
        result.markerId = markerId;
        result.cleared = true;
        return result;
    }

    const double infinity = std::numeric_limits<double>::infinity();
    const std::vector<Piece> pieces = {
        { 0.0, s, 0.0, false, true },
        { e, infinity, s, false, true }
    };

    const auto refused = checkPiecesRefused(edit, pc, pieces);
    if (!refused.ok)
        return refused;

    undo::beginTransaction(edit, "Delete Section");
    undo::BatchScope batch;
    normaliseMarkers(edit);

    auto result = applyPieces(edit, pc, pieces);
    if (result.ok) {
        result.markerId = markerId;
        result.removed = true;
    }
    return result;
}

ArrangementController::Result ArrangementController::insertSection(te::Edit& edit,
                                                                   ProjectController& pc,
                                                                   int beforeMarkerId,
                                                                   double lengthBeats)
{
    const auto sections = getSections(edit);
    const double at = targetBeat(sections, beforeMarkerId);
    if (! std::isfinite(at))
        return noSuchSection();

    const double len = lengthBeats > 0.0 ? lengthBeats
                                         : MarkerController::defaultSectionLength(edit, at);
    const double infinity = std::numeric_limits<double>::infinity();
    const std::vector<Piece> pieces = {
        { 0.0, at, 0.0, false, true },
        { at, infinity, at + len, false, true }
    };

    const auto refused = checkPiecesRefused(edit, pc, pieces);
    if (!refused.ok)
        return refused;

    const int markerCountBefore = static_cast<int>(MarkerController::getSectionMarkers(edit).size());

    undo::beginTransaction(edit, "New Section Before");
    undo::BatchScope batch;
    normaliseMarkers(edit);

    auto result = applyPieces(edit, pc, pieces);
    if (!result.ok)
        return result;

    edit.ensureMarkerTrack();
    if (edit.getMarkerTrack() == nullptr)
        return makeError("noMarkerTrack", "Could not create the marker track.");

    const auto start = edit.tempoSequence.toTime(BeatPosition::fromBeats(at));
    const auto length = edit.tempoSequence.toTime(BeatPosition::fromBeats(at + len)) - start;
    const int nextId = edit.getMarkerManager().getNextUniqueID();
    auto markerPtr = edit.getMarkerManager().createMarker(nextId, start, length, te::Clip::syncBarsBeats, nullptr);
    auto* marker = dynamic_cast<te::MarkerClip*>(markerPtr.get());
    if (marker == nullptr)
        return makeError("createFailed", "Could not create the marker clip.");

    marker->setName(MarkerController::sectionNameFor(markerCountBefore));
    result.markerId = marker->getMarkerID();
    return result;
}

ArrangementController::Result ArrangementController::doubleSection(te::Edit& edit,
                                                                   ProjectController& pc,
                                                                   int markerId)
{
    const auto sections = getSections(edit);
    const auto* section = findSection(sections, markerId);
    if (section == nullptr)
        return noSuchSection();

    const double s = section->startBeat;
    const double e = section->endBeat;
    const double len = e - s;
    const double infinity = std::numeric_limits<double>::infinity();
    const std::vector<Piece> pieces = {
        { 0.0, e, 0.0, false, true },
        { s, e, e, true, false },
        { e, infinity, e + len, false, true }
    };

    const auto refused = checkPiecesRefused(edit, pc, pieces);
    if (!refused.ok)
        return refused;

    undo::beginTransaction(edit, "Repeat Section");
    undo::BatchScope batch;
    normaliseMarkers(edit);

    auto result = applyPieces(edit, pc, pieces);
    if (!result.ok)
        return result;

    if (auto* marker = MarkerController::findMarker(edit, markerId))
        marker->setEnd(edit.tempoSequence.toTime(BeatPosition::fromBeats(e + len)), true);

    result.markerId = markerId;
    return result;
}

bool ArrangementController::hasMusic(const te::Edit& edit, const ProjectController& pc, double startBeat, double endBeat)
{
    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && audioTrackOverlapsRange(edit, pc, *track, startBeat, endBeat))
            return true;
    return false;
}

ArrangementController::Result ArrangementController::copyBars(te::Edit& edit,
                                                              ProjectController& pc,
                                                              double startBeat,
                                                              double endBeat,
                                                              double atBeat)
{
    if (startBeat < 0.0 || atBeat < 0.0 || endBeat <= startBeat + kBeatEps)
        return makeError("noSuchSection", "The end must come after the start.");
    if (atBeat > startBeat + kBeatEps && atBeat < endBeat - kBeatEps)
        return makeError("notInsideSection", "The copy can't start inside the bars it copies.");

    const double length = endBeat - startBeat;
    const double infinity = std::numeric_limits<double>::infinity();
    const bool makesRoom = hasMusic(edit, pc, atBeat, atBeat + length);
    std::vector<Piece> pieces;

    if (makesRoom) {
        pieces = { { 0.0, atBeat, 0.0 }, { atBeat, infinity, atBeat + length }, { startBeat, endBeat, atBeat, true, false } };
    } else {
        const auto chords = ChordController::getChords(edit);
        const bool chordsThere = std::any_of(chords.begin(), chords.end(), [&](const auto& chord) {
            return chord.startBeat < atBeat + length - kBeatEps && chord.startBeat + chord.lengthBeats > atBeat + kBeatEps;
        });
        pieces = { { 0.0, infinity, 0.0 }, { startBeat, endBeat, atBeat, true, false, ! chordsThere } };
    }

    const auto refused = checkPiecesRefused(edit, pc, pieces);
    if (!refused.ok)
        return refused;

    undo::beginTransaction(edit, "Copy Bars");
    undo::BatchScope batch;
    normaliseMarkers(edit);

    auto result = applyPieces(edit, pc, pieces);
    result.madeRoom = makesRoom;
    return result;
}

ArrangementController::Result ArrangementController::insertBars(te::Edit& edit,
                                                                ProjectController& pc,
                                                                double atBeat,
                                                                double lengthBeats,
                                                                int growMarkerId)
{
    if (atBeat < 0.0 || lengthBeats <= kBeatEps)
        return makeError("noSuchSection", "There is no such place in the song.");

    const double infinity = std::numeric_limits<double>::infinity();
    const std::vector<Piece> pieces = { { 0.0, atBeat, 0.0 }, { atBeat, infinity, atBeat + lengthBeats } };
    const auto refused = checkPiecesRefused(edit, pc, pieces);
    if (!refused.ok)
        return refused;

    const auto sections = getSections(edit);
    undo::beginTransaction(edit, "Insert Bars");
    undo::BatchScope batch;
    normaliseMarkers(edit);

    auto result = applyPieces(edit, pc, pieces);
    if (!result.ok)
        return result;

    for (const auto& section : sections) {
        const bool around = section.startBeat < atBeat - kBeatEps && section.endBeat > atBeat + kBeatEps;
        if (auto* marker = around || section.markerId == growMarkerId ? MarkerController::findMarker(edit, section.markerId) : nullptr)
            marker->setEnd(edit.tempoSequence.toTime(BeatPosition::fromBeats(section.endBeat + lengthBeats)), true);
    }
    return result;
}

ArrangementController::Result ArrangementController::deleteBars(te::Edit& edit,
                                                                ProjectController& pc,
                                                                double startBeat,
                                                                double endBeat)
{
    if (startBeat < 0.0 || endBeat <= startBeat + kBeatEps)
        return makeError("noSuchSection", "The end must come after the start.");

    const double length = endBeat - startBeat;
    const double infinity = std::numeric_limits<double>::infinity();
    const std::vector<Piece> pieces = { { 0.0, startBeat, 0.0 }, { endBeat, infinity, startBeat } };
    const auto refused = checkPiecesRefused(edit, pc, pieces);
    if (!refused.ok)
        return refused;

    const auto sections = getSections(edit);
    undo::beginTransaction(edit, "Delete Bars");
    undo::BatchScope batch;
    normaliseMarkers(edit);

    // A section that starts in these bars and goes on after them starts with the bars it keeps.
    for (const auto& section : sections)
        if (section.startBeat >= startBeat - kBeatEps && section.startBeat < endBeat - kBeatEps && section.endBeat > endBeat + kBeatEps)
            if (auto* marker = MarkerController::findMarker(edit, section.markerId))
                marker->setPosition({ { edit.tempoSequence.toTime(BeatPosition::fromBeats(endBeat)),
                                        edit.tempoSequence.toTime(BeatPosition::fromBeats(section.endBeat)) }, {} });

    auto result = applyPieces(edit, pc, pieces);
    if (!result.ok)
        return result;

    for (const auto& section : sections)
        if (section.startBeat < startBeat - kBeatEps && section.endBeat > startBeat + kBeatEps)
            if (auto* marker = MarkerController::findMarker(edit, section.markerId))
                marker->setEnd(edit.tempoSequence.toTime(BeatPosition::fromBeats(section.endBeat - std::min(length, section.endBeat - startBeat))), true);
    result.removed = true;
    return result;
}

ArrangementController::Result ArrangementController::restTrack(te::Edit& edit,
                                                               ProjectController& pc,
                                                               te::AudioTrack& track,
                                                               double startBeat,
                                                               double endBeat,
                                                               bool rests)
{
    if (endBeat <= startBeat + kBeatEps)
        return makeError("noSuchSection", "The end must come after the start.");
    if (edit.getTransport().isRecording())
        return makeError("recording", "Stop recording first.");
    if (pc.isTrackProtected(track))
        return makeError("trackProtected", "Unprotect " + track.getName() + " first: protected tracks keep their regions.");
    if (FreezeController::isFrozen(track))
        return makeError("trackFrozen", "Unfreeze " + track.getName() + " first.");

    undo::beginTransaction(edit, rests ? "Rest Track" : "Play Track");
    undo::BatchScope batch;

    if (rests)
        cutClipsAtEdges(edit, { startBeat, endBeat }, false, &track);

    for (auto* clip : track.getClips())
        if (clip != nullptr && !ProjectController::isTakeCompClip(*clip)
            && clipStartBeat(edit, *clip) >= startBeat - kBeatEps && clipEndBeat(edit, *clip) <= endBeat + kBeatEps
            && clip->isMuted() != rests)
            clip->setMuted(rests);

    if (rests) {
        for (const auto kind : { ProjectController::TakeFolderKind::audio, ProjectController::TakeFolderKind::midi })
            pc.silenceTakes(track, startBeat, endBeat, kind);
    } else {
        // Where a folder is silent it plays the take it plays elsewhere, or else its newest one.
        for (const auto& folder : pc.getTakeFolders(track)) {
            const auto covers = [&folder](int index, double beat) {
                if (!juce::isPositiveAndBelow(index, static_cast<int>(folder.takes.size())))
                    return false;
                const auto& take = folder.takes[static_cast<std::size_t>(index)];
                return beat > take.startBeat - kBeatEps && beat < take.startBeat + take.lengthBeats - kBeatEps;
            };

            auto segments = folder.compSegments;
            std::sort(segments.begin(), segments.end(), [](const auto& a, const auto& b) { return a.startBeat < b.startBeat; });
            const double end = std::min(endBeat, folder.endBeat);
            double at = std::max(startBeat, folder.startBeat);

            for (std::size_t i = 0; at < end - kBeatEps; ++i) {
                const double next = i < segments.size() ? std::min(segments[i].startBeat, end) : end;
                if (next > at + kBeatEps) {
                    int take = folder.activeTakeIndex;
                    for (int newest = static_cast<int>(folder.takes.size()) - 1; newest >= 0 && !covers(take, at); --newest)
                        take = newest;
                    if (covers(take, at))
                        pc.applyQuickSwipeComp(track, folder.id, take, at, next, false);
                }
                at = i < segments.size() ? std::max(at, segments[i].endBeat) : end;
            }
        }
    }

    Result result;
    result.ok = true;
    return result;
}

ArrangementController::Result ArrangementController::splitSection(te::Edit& edit,
                                                                  ProjectController& pc,
                                                                  int markerId,
                                                                  double atBeat)
{
    juce::ignoreUnused(pc);
    const auto sections = getSections(edit);
    const auto* section = findSection(sections, markerId);
    if (section == nullptr)
        return noSuchSection();

    const double s = section->startBeat;
    const double e = section->endBeat;
    const double snapped = tempoGrid::snapToBar(edit.tempoSequence, atBeat);
    if (!(snapped > s + kBeatEps && snapped < e - kBeatEps)) {
        Result refused;
        refused.ok = false;
        refused.errorCode = "notInsideSection";
        refused.message = "Split inside the section, at least one bar from its edges.";
        return refused;
    }

    auto* original = MarkerController::findMarker(edit, markerId);
    if (original == nullptr)
        return noSuchSection();

    const juce::String newName = original->getName() + " 2";
    const juce::Identifier colorProp("kantusMarkerColor");
    const bool hasColor = original->state.hasProperty(colorProp);
    const juce::var colorValue = hasColor ? original->state.getProperty(colorProp) : juce::var();

    undo::beginTransaction(edit, "Split Section");
    undo::BatchScope batch;
    normaliseMarkers(edit);

    const auto splitTime = edit.tempoSequence.toTime(BeatPosition::fromBeats(snapped));
    const auto endTime = edit.tempoSequence.toTime(BeatPosition::fromBeats(e));
    const int nextId = edit.getMarkerManager().getNextUniqueID();
    auto markerPtr = edit.getMarkerManager().createMarker(nextId, splitTime, endTime - splitTime,
                                                          te::Clip::syncBarsBeats, nullptr);
    auto* newMarker = dynamic_cast<te::MarkerClip*>(markerPtr.get());
    if (newMarker == nullptr)
        return makeError("createFailed", "Could not create the marker clip.");

    newMarker->setName(newName);
    if (hasColor)
        newMarker->state.setProperty(colorProp, colorValue, &edit.getUndoManager());

    if (auto* originalAgain = MarkerController::findMarker(edit, markerId))
        originalAgain->setEnd(splitTime, true);

    applySectionStyles(edit, { { markerId, newMarker->getMarkerID() } });

    Result result;
    result.ok = true;
    result.markerId = newMarker->getMarkerID();
    return result;
}

ArrangementController::Result ArrangementController::applyPieces(te::Edit& edit,
                                                                 ProjectController& pc,
                                                                 const std::vector<Piece>& pieces)
{
    const auto refused = checkPiecesRefused(edit, pc, pieces);
    if (!refused.ok)
        return refused;

    TempoMapController tempoMap(edit);
    const auto oldTempoPoints = tempoMap.getTempoPoints();
    const auto oldSignaturePoints = tempoMap.getSignaturePoints();

    const bool wholeSong = cycleIsWholeSong(edit);

    AutomationController automation(edit);
    const auto automationEntries = snapshotAutomation(edit, automation);

    const auto edges = collectEdges(pieces);
    cutClipsAtEdges(edit, edges, true);
    cutFoldersAtEdges(edit, pc, edges);

    const auto clips = snapshotClips(edit);
    const auto folders = snapshotFolders(edit, pc);

    std::map<int, int> copiedMarkers;
    int firstCopiedMarkerId = 0;

    for (const auto& piece : pieces) {
        if (!piece.copy)
            continue;

        const double delta = piece.newStart - piece.oldStart;
        for (const auto& snapshot : clips) {
            if (snapshot.isMarker ? !holdsBeat(piece, snapshot.startBeat) || !piece.copyMarkers
                                  : !touches(piece, snapshot.startBeat, snapshot.endBeat))
                continue;
            if (!piece.copyChords && dynamic_cast<te::ChordTrack*>(snapshot.track) != nullptr)
                continue;

            int newMarkerId = 0;
            auto* newClip = copyClipForSnapshot(edit, snapshot, newMarkerId);
            if (newClip == nullptr)
                continue;

            if (snapshot.isMarker) {
                placeClip(edit, *newClip, snapshot.startBeat, snapshot.endBeat, snapshot.contentStartBeat, delta);
            } else {
                newClip = keepBetween(edit, *newClip, piece.oldStart, piece.oldEnd);
                const auto position = newClip->getPosition();
                placeClip(edit, *newClip, beatOfTime(edit, position.getStart()), beatOfTime(edit, position.getEnd()),
                          beatOfTime(edit, position.getStartOfSource()), delta);
            }
            if (snapshot.isMarker && newMarkerId != 0) {
                copiedMarkers[snapshot.markerId] = newMarkerId;
                const auto* copied = dynamic_cast<const te::MarkerClip*>(newClip);
                if (firstCopiedMarkerId == 0 && copied != nullptr
                    && MarkerController::kindOf(*copied) == MarkerController::Kind::section)
                    firstCopiedMarkerId = newMarkerId;
            }
        }
    }

    for (const auto& snapshot : clips) {
        if (snapshot.clip == nullptr)
            continue;

        bool covered = false;
        bool moved = false;
        for (const auto& piece : pieces) {
            if (!holdsBeat(piece, snapshot.startBeat))
                continue;
            covered = true;
            if (piece.copy || moved)
                continue;

            const double delta = piece.newStart - piece.oldStart;
            if (std::abs(delta) > kBeatEps)
                placeClip(edit, *snapshot.clip, snapshot.startBeat, snapshot.endBeat,
                          snapshot.contentStartBeat, delta);
            moved = true;
        }

        if (!covered)
            snapshot.clip->removeFromParent();
    }

    for (const auto& piece : pieces) {
        if (!piece.copy)
            continue;

        const double delta = piece.newStart - piece.oldStart;
        for (const auto& folder : folders) {
            if (touches(piece, folder.startBeat, folder.endBeat))
                pc.copyTakeFolder(*folder.track, folder.id, delta, piece.oldStart, piece.oldEnd);
        }
    }

    for (const auto& folder : folders) {
        bool covered = false;
        bool moved = false;
        for (const auto& piece : pieces) {
            if (!holdsBeat(piece, folder.startBeat))
                continue;
            covered = true;
            if (piece.copy || moved)
                continue;

            const double delta = piece.newStart - piece.oldStart;
            if (std::abs(delta) > kBeatEps)
                pc.shiftTakeFolder(*folder.track, folder.id, delta);
            moved = true;
        }

        if (!covered)
            pc.deleteTakeFolder(*folder.track, folder.id);
    }

    applySectionStyles(edit, copiedMarkers);

    for (const auto& entry : automationEntries) {
        if (entry.parameter == nullptr)
            continue;

        auto newPoints = mappedAutomationPoints(automation, *entry.parameter, entry.points, pieces);
        if (!sameAutomationPoints(newPoints, entry.points))
            automation.setPoints(*entry.parameter, newPoints);
    }

    mapTransport(edit, pieces, wholeSong);

    const auto mappedMap = mapTempoAndSignaturePoints(tempoMap, oldTempoPoints,
                                                      oldSignaturePoints, pieces);
    if (!sameTempoPoints(mappedMap.tempos, oldTempoPoints)
        || !sameSignaturePoints(mappedMap.signatures, oldSignaturePoints)) {
        struct AbsoluteClipNote {
            te::EditItemID id;
            double startBeat = 0.0;
        };
        std::vector<AbsoluteClipNote> absoluteClips;
        for (auto* clipTrack : te::getClipTracks(edit)) {
            if (clipTrack == nullptr)
                continue;
            for (auto* clip : clipTrack->getClips()) {
                if (clip == nullptr || RegionController::followsBeats(*clip))
                    continue;
                absoluteClips.push_back({ clip->itemID,
                                          beatOfTime(edit, clip->getPosition().getStart()) });
            }
        }

        const auto replaced = tempoMap.replaceMap(mappedMap.tempos, mappedMap.signatures);
        if (!replaced.ok)
            return makeError(replaced.errorCode, replaced.message);

        for (const auto& note : absoluteClips) {
            auto* clip = te::findClipForID(edit, note.id);
            if (clip == nullptr || RegionController::followsBeats(*clip))
                continue;
            const auto position = clip->getPosition();
            const auto newStart = edit.tempoSequence.toTime(BeatPosition::fromBeats(note.startBeat));
            clip->setPosition({ { newStart, newStart + position.getLength() }, position.getOffset() });
        }

        for (auto* track : te::getAudioTracks(edit)) {
            if (track == nullptr)
                continue;
            for (const auto& folder : pc.getTakeFolders(*track))
                pc.shiftTakeFolder(*track, folder.id, 0.0);
        }
    }

    Result result;
    result.ok = true;
    result.markerId = firstCopiedMarkerId;
    return result;
}

} // namespace kantus
