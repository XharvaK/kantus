#include "engine/TempoMapController.h"
#include "engine/AutomationController.h"

#include "engine/TempoGrid.h"
#include "engine/RegionController.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>
#include <optional>

namespace kantus {

namespace {

using BeatPosition = te::BeatPosition;
using TimePosition = te::TimePosition;
using BeatDuration = te::BeatDuration;

BeatPosition toBeat(double beats) noexcept
{
    return BeatPosition::fromBeats(beats);
}

/** True when the clip should follow the beat grid instead of absolute time. */
juce::String tempoLabel(bool merged)
{
    return merged ? juce::String("Change Tempo") : juce::String("Add Tempo Change");
}

juce::String signatureLabel(bool merged)
{
    return merged ? juce::String("Change Time Signature") : juce::String("Add Time Signature Change");
}

/** Keeps beat-anchored transport times synced across tempo/signature undo and redo. */
class RestoreTransportTimesAction final : public juce::UndoableAction {
public:
    RestoreTransportTimesAction(te::Edit& editRef,
                                te::TimeRange oldLoop,
                                te::TimeRange newLoop,
                                te::TimePosition oldPos,
                                te::TimePosition newPos,
                                te::TimePosition oldStart,
                                te::TimePosition newStart)
        : edit(editRef),
          oldLoopRange(oldLoop),
          newLoopRange(newLoop),
          oldPlayhead(oldPos),
          newPlayhead(newPos),
          oldStartPosition(oldStart),
          newStartPosition(newStart)
    {
    }

    bool perform() override
    {
        auto& transport = edit.getTransport();
        transport.setLoopRange(newLoopRange);
        transport.startPosition = newStartPosition;
        transport.setPosition(newPlayhead);
        return true;
    }

    bool undo() override
    {
        auto& transport = edit.getTransport();
        transport.setLoopRange(oldLoopRange);
        transport.startPosition = oldStartPosition;
        transport.setPosition(oldPlayhead);
        return true;
    }

    int getSizeInUnits() override { return 1; }

private:
    te::Edit& edit;
    te::TimeRange oldLoopRange;
    te::TimeRange newLoopRange;
    te::TimePosition oldPlayhead;
    te::TimePosition newPlayhead;
    te::TimePosition oldStartPosition;
    te::TimePosition newStartPosition;
};

} // namespace

//==============================================================================
TempoMapController::Result TempoMapController::Result::success(const juce::String& id,
                                                               const juce::String& text,
                                                               bool didMerge,
                                                               int index)
{
    Result r;
    r.ok = true;
    r.commandId = id;
    r.message = text;
    r.merged = didMerge;
    r.pointIndex = index;
    return r;
}

TempoMapController::Result TempoMapController::Result::failure(const juce::String& id,
                                                               const juce::String& code,
                                                               const juce::String& text)
{
    Result r;
    r.ok = false;
    r.commandId = id;
    r.errorCode = code;
    r.message = text;
    return r;
}

//==============================================================================
TempoMapController::TempoMapController(te::Edit& e) : edit(e)
{
}

//==============================================================================
bool TempoMapController::isValidBpm(double bpm) noexcept
{
    return std::isfinite(bpm) && bpm >= kMinBpm && bpm <= kMaxBpm;
}

bool TempoMapController::isValidDenominator(int denominator) noexcept
{
    switch (denominator) {
        case 1:
        case 2:
        case 4:
        case 8:
        case 16:
        case 32:
            return true;
        default:
            return false;
    }
}

bool TempoMapController::isValidNumerator(int numerator) noexcept
{
    return numerator >= kMinNumerator && numerator <= kMaxNumerator;
}

double TempoMapController::clampBpm(double bpm) noexcept
{
    if (!std::isfinite(bpm))
        return 120.0;
    return std::clamp(bpm, kMinBpm, kMaxBpm);
}

int TempoMapController::clampNumerator(int numerator) noexcept
{
    return std::clamp(numerator, kMinNumerator, kMaxNumerator);
}

juce::Array<int> TempoMapController::getSupportedDenominators()
{
    return { 1, 2, 4, 8, 16, 32 };
}

//==============================================================================
std::vector<TempoMapController::TempoPoint> TempoMapController::getTempoPoints() const
{
    std::vector<TempoPoint> points;
    const int count = edit.tempoSequence.getNumTempos();
    points.reserve(static_cast<std::size_t>(std::max(0, count)));

    for (int i = 0; i < count; ++i) {
        if (auto* tempo = edit.tempoSequence.getTempo(i)) {
            TempoPoint p;
            p.index = i;
            p.startBeat = tempo->getStartBeat().inBeats();
            p.bpm = tempo->getBpm();
            p.curve = tempo->getCurve();
            points.push_back(p);
        }
    }

    return points;
}

std::vector<TempoMapController::SignaturePoint> TempoMapController::getSignaturePoints() const
{
    std::vector<SignaturePoint> points;
    const int count = edit.tempoSequence.getNumTimeSigs();
    points.reserve(static_cast<std::size_t>(std::max(0, count)));

    for (int i = 0; i < count; ++i) {
        if (auto* sig = edit.tempoSequence.getTimeSig(i)) {
            SignaturePoint p;
            p.index = i;
            p.startBeat = sig->getStartBeat().inBeats();
            p.numerator = sig->numerator.get();
            p.denominator = sig->denominator.get();
            points.push_back(p);
        }
    }

    return points;
}

int TempoMapController::getNumTempoPoints() const
{
    return edit.tempoSequence.getNumTempos();
}

int TempoMapController::getNumSignaturePoints() const
{
    return edit.tempoSequence.getNumTimeSigs();
}

double TempoMapController::getBpmAtBeat(double beat) const
{
    return edit.tempoSequence.getBpmAt(edit.tempoSequence.toTime(toBeat(std::max(0.0, beat))));
}

double TempoMapController::getBpmAtTime(te::TimePosition time) const
{
    return edit.tempoSequence.getBpmAt(time);
}

TempoMapController::SignaturePoint TempoMapController::getSignatureAtBeat(double beat) const
{
    const auto& sig = edit.tempoSequence.getTimeSigAt(toBeat(std::max(0.0, beat)));
    SignaturePoint p;
    p.startBeat = sig.getStartBeat().inBeats();
    p.numerator = sig.numerator.get();
    p.denominator = sig.denominator.get();
    p.index = edit.tempoSequence.indexOfTimeSig(&sig);
    return p;
}

TempoMapController::SignaturePoint TempoMapController::getSignatureAtTime(te::TimePosition time) const
{
    return getSignatureAtBeat(edit.tempoSequence.toBeats(time).inBeats());
}

int TempoMapController::getBarNumberForBeat(double beat) const
{
    return tempoGrid::barNumberForBeat(edit.tempoSequence, beat);
}

double TempoMapController::getBeatForBarNumber(int barNumber) const
{
    return tempoGrid::beatForBarNumber(edit.tempoSequence, barNumber);
}

double TempoMapController::getBarStartBeatForBeat(double beat) const
{
    return tempoGrid::barStartBeatForBeat(edit.tempoSequence, beat);
}

int TempoMapController::findTempoIndexAtBeat(double beat) const
{
    return findTempoIndexAtBeatInternal(beat);
}

int TempoMapController::findSignatureIndexAtBeat(double beat) const
{
    return findSignatureIndexAtBeatInternal(beat);
}

int TempoMapController::getGoverningTempoIndexAtBeat(double beat) const
{
    const int count = edit.tempoSequence.getNumTempos();
    for (int i = count; --i >= 0;)
        if (auto* tempo = edit.tempoSequence.getTempo(i))
            if (tempo->getStartBeat().inBeats() <= beat + kBeatEpsilon)
                return i;

    return count > 0 ? 0 : -1;
}

int TempoMapController::getGoverningSignatureIndexAtBeat(double beat) const
{
    const int count = edit.tempoSequence.getNumTimeSigs();
    for (int i = count; --i >= 0;)
        if (auto* sig = edit.tempoSequence.getTimeSig(i))
            if (sig->getStartBeat().inBeats() <= beat + kBeatEpsilon)
                return i;

    return count > 0 ? 0 : -1;
}

int TempoMapController::findTempoIndexAtBeatInternal(double beat) const
{
    const int count = edit.tempoSequence.getNumTempos();
    for (int i = 0; i < count; ++i)
        if (auto* tempo = edit.tempoSequence.getTempo(i))
            if (std::abs(tempo->getStartBeat().inBeats() - beat) <= kBeatEpsilon)
                return i;
    return -1;
}

int TempoMapController::findSignatureIndexAtBeatInternal(double beat) const
{
    const int count = edit.tempoSequence.getNumTimeSigs();
    for (int i = 0; i < count; ++i)
        if (auto* sig = edit.tempoSequence.getTimeSig(i))
            if (std::abs(sig->getStartBeat().inBeats() - beat) <= kBeatEpsilon)
                return i;
    return -1;
}

//==============================================================================
TempoMapController::MusicalSnapshot TempoMapController::captureMusicalPositions() const
{
    MusicalSnapshot snapshot;

    // Automation curves are time based, so their beats must be captured before any
    // tempo change. Every tempo and signature mutator calls this first.
    snapshot.automation = std::make_shared<AutomationController::TempoGuard>(edit);

    for (auto* track : te::getAllTracks(edit)) {
        auto* clipTrack = dynamic_cast<te::ClipTrack*>(track);
        if (clipTrack == nullptr)
            continue;

        for (auto* clip : clipTrack->getClips()) {
            if (clip == nullptr || !RegionController::followsBeats(*clip))
                continue;

            MusicalSnapshotEntry entry;
            entry.itemId = clip->itemID;
            const auto position = clip->getPosition();
            entry.startBeat = edit.tempoSequence.toBeats(position.getStart()).inBeats();
            entry.endBeat = edit.tempoSequence.toBeats(position.getEnd()).inBeats();
            entry.contentStartBeat = edit.tempoSequence.toBeats(position.getStartOfSource()).inBeats();
            snapshot.clips.push_back(entry);
        }
    }

    const auto loopRange = edit.getTransport().getLoopRange();
    snapshot.oldLoopRange = loopRange;
    snapshot.oldPlayhead = edit.getTransport().getPosition();
    snapshot.oldStartPosition = edit.getTransport().startPosition.get();
    snapshot.loopStartBeat = edit.tempoSequence.toBeats(loopRange.getStart()).inBeats();
    snapshot.loopEndBeat = edit.tempoSequence.toBeats(loopRange.getEnd()).inBeats();
    snapshot.playheadBeat = edit.tempoSequence.toBeats(snapshot.oldPlayhead).inBeats();
    snapshot.startPositionBeat = edit.tempoSequence.toBeats(snapshot.oldStartPosition).inBeats();
    snapshot.valid = true;
    return snapshot;
}

void TempoMapController::restoreMusicalPositions(const MusicalSnapshot& snapshot)
{
    if (!snapshot.valid)
        return;

    auto& tempoSequence = edit.tempoSequence;
    auto& transport = edit.getTransport();

    for (const auto& entry : snapshot.clips) {
        auto* clip = te::findClipForID(edit, entry.itemId);
        if (clip == nullptr || !RegionController::followsBeats(*clip))
            continue;

        const auto newStart = tempoSequence.toTime(toBeat(entry.startBeat));
        const auto newEnd = tempoSequence.toTime(toBeat(entry.endBeat));
        const auto newOffset = newStart - tempoSequence.toTime(toBeat(entry.contentStartBeat));

        const auto current = clip->getPosition();
        const double deltaSeconds = std::abs((current.getStart() - newStart).inSeconds())
                                    + std::abs((current.getEnd() - newEnd).inSeconds())
                                    + std::abs((current.getOffset() - newOffset).inSeconds());
        if (deltaSeconds <= 0.0005)
            continue;

        clip->setPosition({ { newStart, newEnd }, newOffset });
    }

    const te::TimeRange newLoopRange { tempoSequence.toTime(toBeat(snapshot.loopStartBeat)),
                                       tempoSequence.toTime(toBeat(snapshot.loopEndBeat)) };
    const auto newStartPosition = tempoSequence.toTime(toBeat(snapshot.startPositionBeat));
    const auto newPlayhead = tempoSequence.toTime(toBeat(snapshot.playheadBeat));

    if (newLoopRange != snapshot.oldLoopRange
        || newPlayhead != snapshot.oldPlayhead
        || newStartPosition != snapshot.oldStartPosition) {
        edit.getUndoManager().perform(new RestoreTransportTimesAction(
            edit,
            snapshot.oldLoopRange,
            newLoopRange,
            snapshot.oldPlayhead,
            newPlayhead,
            snapshot.oldStartPosition,
            newStartPosition));
    } else {
        transport.setLoopRange(newLoopRange);
        transport.startPosition = newStartPosition;
        transport.setPosition(newPlayhead);
    }

    // Last, so the automation rewrite lands in the same undo transaction as the tempo edit.
    if (snapshot.automation != nullptr)
        snapshot.automation->restoreNow();
}

void TempoMapController::normaliseOrder()
{
    // The engine keeps the value tree sorted on insert; this only repairs a
    // sequence that arrived unsorted from a hand edited project file.
    auto& sequence = edit.tempoSequence;
    for (int i = 1; i < sequence.getNumTempos(); ++i) {
        auto* previous = sequence.getTempo(i - 1);
        auto* current = sequence.getTempo(i);
        if (previous != nullptr && current != nullptr
            && current->getStartBeat() < previous->getStartBeat()) {
            current->startBeatNumber = previous->getStartBeat();
        }
    }

    for (int i = 1; i < sequence.getNumTimeSigs(); ++i) {
        auto* previous = sequence.getTimeSig(i - 1);
        auto* current = sequence.getTimeSig(i);
        if (previous != nullptr && current != nullptr
            && current->getStartBeat() < previous->getStartBeat() + BeatDuration::fromBeats(1.0)) {
            current->startBeatNumber = previous->getStartBeat() + BeatDuration::fromBeats(1.0);
        }
    }
}

//==============================================================================
// The bars that a recording is played to stay as they are until it has stopped.
static constexpr const char* kStopRecordingFirst = "Stop recording first.";

TempoMapController::Result TempoMapController::setTempoAtBeat(double beat, double bpm, std::optional<float> curve)
{
    const juce::String id("kantus.tempo.add");

    if (edit.getTransport().isRecording())
        return Result::failure(id, "recording", kStopRecordingFirst);

    if (!std::isfinite(beat) || beat < 0.0)
        return Result::failure(id, "beatOutOfRange", "Tempo position must be a finite beat at or after beat 0.");

    if (!std::isfinite(bpm))
        return Result::failure(id, "bpmNotFinite", "Tempo must be a finite number.");

    const double clampedBpm = clampBpm(bpm);
    const bool wasClamped = std::abs(clampedBpm - bpm) > 0.0001;

    const int existingIndex = findTempoIndexAtBeatInternal(beat);
    const bool merged = existingIndex >= 0;
    const auto snapshot = captureMusicalPositions();

    if (merged) {
        auto* tempo = edit.tempoSequence.getTempo(existingIndex);
        if (tempo == nullptr)
            return Result::failure(id, "pointMissing", "Tempo point no longer exists.");

        // Without an explicit curve the point keeps its own: setting the BPM alone must not
        // flatten a ramp.
        const float appliedCurve = curve.has_value() ? std::clamp(*curve, -1.0f, 1.0f)
                                                     : tempo->getCurve();

        undo::beginTransaction(edit, tempoLabel(true));
        // A value edit keeps the existing position exactly.
        tempo->set(tempo->getStartBeat(), clampedBpm, appliedCurve, false);
    } else {
        const float appliedCurve = curve.has_value() ? std::clamp(*curve, -1.0f, 1.0f)
                                                     : kStepCurve;

        undo::beginTransaction(edit, tempoLabel(false));
        edit.tempoSequence.insertTempo(toBeat(beat), clampedBpm, appliedCurve);
    }

    normaliseOrder();
    restoreMusicalPositions(snapshot);

    const int index = findTempoIndexAtBeatInternal(beat);
    juce::String message = (merged ? "Tempo updated at beat " : "Tempo change added at beat ")
                          + juce::String(beat, 3) + " (" + juce::String(clampedBpm, 2) + " BPM).";
    if (wasClamped)
        message += " Value was clamped into the supported " + juce::String(kMinBpm, 0) + " to "
                   + juce::String(kMaxBpm, 0) + " BPM range.";

    return Result::success(id, message, merged, index);
}

TempoMapController::Result TempoMapController::setTempoAtIndex(int index, double bpm, std::optional<float> curve)
{
    const juce::String id("kantus.tempo.setBpm");

    if (edit.getTransport().isRecording())
        return Result::failure(id, "recording", kStopRecordingFirst);

    if (index < 0 || index >= edit.tempoSequence.getNumTempos())
        return Result::failure(id, "pointMissing", "No tempo point at index " + juce::String(index) + ".");

    auto* tempo = edit.tempoSequence.getTempo(index);
    if (tempo == nullptr)
        return Result::failure(id, "pointMissing", "No tempo point at index " + juce::String(index) + ".");

    if (!std::isfinite(bpm))
        return Result::failure(id, "bpmNotFinite", "Tempo must be a finite number.");

    const double clampedBpm = clampBpm(bpm);
    // A BPM-only set keeps the point's curve; only an explicit curve replaces it.
    const float appliedCurve = curve.has_value() ? std::clamp(*curve, -1.0f, 1.0f)
                                                 : tempo->getCurve();
    const bool wasClamped = std::abs(clampedBpm - bpm) > 0.0001;

    const auto snapshot = captureMusicalPositions();
    const double pointBeat = tempo->getStartBeat().inBeats();
    undo::beginTransaction(edit, "Change Tempo");
    tempo->set(tempo->getStartBeat(), clampedBpm, appliedCurve, false);
    restoreMusicalPositions(snapshot);

    juce::String message = "Tempo point " + juce::String(index) + " set to "
                          + juce::String(clampedBpm, 2) + " BPM.";
    if (wasClamped)
        message += " Value was clamped into the supported " + juce::String(kMinBpm, 0) + " to "
                   + juce::String(kMaxBpm, 0) + " BPM range.";

    return Result::success(id, message, true, index);
}

TempoMapController::Result TempoMapController::moveTempoPoint(int index, double newStartBeat)
{
    const juce::String id("kantus.tempo.move");

    if (edit.getTransport().isRecording())
        return Result::failure(id, "recording", kStopRecordingFirst);

    if (index <= 0)
        return Result::failure(id, "firstPointLocked",
                               "The tempo at beat 0 stays at beat 0. Edit its value instead.");

    if (index >= edit.tempoSequence.getNumTempos())
        return Result::failure(id, "pointMissing", "No tempo point at index " + juce::String(index) + ".");

    auto* tempo = edit.tempoSequence.getTempo(index);
    if (tempo == nullptr)
        return Result::failure(id, "pointMissing", "No tempo point at index " + juce::String(index) + ".");

    if (!std::isfinite(newStartBeat) || newStartBeat < 0.0)
        return Result::failure(id, "beatOutOfRange", "Tempo position must be a finite beat at or after beat 0.");

    const int otherIndex = findTempoIndexAtBeatInternal(newStartBeat);
    if (otherIndex >= 0 && otherIndex != index)
        return Result::failure(id, "positionOccupied",
                               "Another tempo change already sits at beat " + juce::String(newStartBeat, 3) + ".");

    const auto points = getTempoPoints();
    const double lowerBound = points[static_cast<std::size_t>(index - 1)].startBeat + kBeatEpsilon;
    const double upperBound = (index + 1 < static_cast<int>(points.size()))
                                  ? points[static_cast<std::size_t>(index + 1)].startBeat - kBeatEpsilon
                                  : 1.0e9;

    if (newStartBeat <= lowerBound || newStartBeat >= upperBound)
        return Result::failure(id, "noRoom",
                               "The new position would cross a neighbouring tempo change.");

    const auto snapshot = captureMusicalPositions();
    const double oldBeat = tempo->getStartBeat().inBeats();
    undo::beginTransaction(edit, "Move Tempo Change");
    tempo->set(toBeat(newStartBeat), tempo->getBpm(), tempo->getCurve(), false);
    normaliseOrder();
    restoreMusicalPositions(snapshot);
    const double low = juce::jmin(oldBeat, newStartBeat);
    const double high = juce::jmax(oldBeat, newStartBeat);

    return Result::success(id,
                           "Tempo change moved to beat " + juce::String(newStartBeat, 3) + ".",
                           false,
                           findTempoIndexAtBeatInternal(newStartBeat));
}

TempoMapController::Result TempoMapController::removeTempoPoint(int index)
{
    const juce::String id("kantus.tempo.remove");

    if (edit.getTransport().isRecording())
        return Result::failure(id, "recording", kStopRecordingFirst);

    if (index <= 0)
        return Result::failure(id, "firstPointLocked",
                               "The tempo at beat 0 is required and cannot be deleted.");

    if (index >= edit.tempoSequence.getNumTempos())
        return Result::failure(id, "pointMissing", "No tempo point at index " + juce::String(index) + ".");

    auto* tempo = edit.tempoSequence.getTempo(index);
    if (tempo == nullptr)
        return Result::failure(id, "pointMissing", "No tempo point at index " + juce::String(index) + ".");

    const double removedBeat = tempo->getStartBeat().inBeats();
    const auto snapshot = captureMusicalPositions();
    undo::beginTransaction(edit, "Delete Tempo Change");
    edit.tempoSequence.removeTempo(index, false);
    restoreMusicalPositions(snapshot);

    return Result::success(id,
                           "Tempo change at beat " + juce::String(removedBeat, 3) + " deleted.",
                           false,
                           -1);
}

//==============================================================================
TempoMapController::Result TempoMapController::setSignatureAtBeat(double beat, int numerator, int denominator)
{
    const juce::String id("kantus.timeSignature.add");

    if (edit.getTransport().isRecording())
        return Result::failure(id, "recording", kStopRecordingFirst);

    if (!std::isfinite(beat) || beat < 0.0)
        return Result::failure(id, "beatOutOfRange",
                               "Time signature position must be a finite beat at or after beat 0.");

    if (!isValidDenominator(denominator))
        return Result::failure(id, "denominatorNotSupported",
                               "Time signature denominator must be one of 1, 2, 4, 8, 16 or 32.");

    const int clampedNumerator = clampNumerator(numerator);
    const bool wasClamped = clampedNumerator != numerator;

    // Editing a point that already sits at this beat keeps its position. A new point at a
    // mid-bar beat lands on the next bar line, like Logic: signatures only start bars.
    const int existingIndex = findSignatureIndexAtBeatInternal(beat);
    const bool merged = existingIndex >= 0;
    double snappedBeat = beat;

    if (!merged) {
        const double barStart = tempoGrid::barStartBeatForBeat(edit.tempoSequence, beat);
        snappedBeat = beat > barStart + kBeatEpsilon
                          ? tempoGrid::beatForBarNumber(
                                edit.tempoSequence,
                                tempoGrid::barNumberForBeat(edit.tempoSequence, beat) + 1)
                          : barStart;
    }

    const bool wasSnapped = std::abs(snappedBeat - beat) > kBeatEpsilon;

    const auto snapshot = captureMusicalPositions();

    if (merged) {
        auto* sig = edit.tempoSequence.getTimeSig(existingIndex);
        if (sig == nullptr)
            return Result::failure(id, "pointMissing", "Time signature point no longer exists.");

        undo::beginTransaction(edit, signatureLabel(true));
        sig->numerator = clampedNumerator;
        sig->denominator = denominator;
    } else {
        undo::beginTransaction(edit, signatureLabel(false));
        auto inserted = edit.tempoSequence.insertTimeSig(toBeat(snappedBeat));
        if (inserted == nullptr)
            return Result::failure(id, "insertFailed", "The time signature could not be changed here.");

        // The engine rounds to its own beat grid; make sure it did not land on
        // a neighbouring point, otherwise undo the insert instead of editing it.
        if (std::abs(inserted->getStartBeat().inBeats() - snappedBeat) > kBeatEpsilon) {
            edit.getUndoManager().undoCurrentTransactionOnly();
            return Result::failure(id, "insertFailed",
                                   "The time signature moved to another beat, so nothing was changed.");
        }

        inserted->numerator = clampedNumerator;
        inserted->denominator = denominator;
    }

    normaliseOrder();
    restoreMusicalPositions(snapshot);

    juce::String message = (merged ? "Time signature updated to " : "Time signature change added: ")
                          + juce::String(clampedNumerator) + "/" + juce::String(denominator)
                          + " at beat " + juce::String(snappedBeat, 3) + ".";
    if (wasSnapped)
        message += " The position was snapped to the next bar line.";
    if (wasClamped)
        message += " Numerator was clamped into the supported 1 to 32 range.";

    return Result::success(id, message, merged, findSignatureIndexAtBeatInternal(snappedBeat));
}

TempoMapController::Result TempoMapController::setSignatureAtIndex(int index, int numerator, int denominator)
{
    const juce::String id("kantus.timeSignature.set");

    if (edit.getTransport().isRecording())
        return Result::failure(id, "recording", kStopRecordingFirst);

    if (index < 0 || index >= edit.tempoSequence.getNumTimeSigs())
        return Result::failure(id, "pointMissing", "No time signature point at index " + juce::String(index) + ".");

    auto* sig = edit.tempoSequence.getTimeSig(index);
    if (sig == nullptr)
        return Result::failure(id, "pointMissing", "No time signature point at index " + juce::String(index) + ".");

    if (!isValidDenominator(denominator))
        return Result::failure(id, "denominatorNotSupported",
                               "Time signature denominator must be one of 1, 2, 4, 8, 16 or 32.");

    const int clampedNumerator = clampNumerator(numerator);
    const bool wasClamped = clampedNumerator != numerator;

    const auto snapshot = captureMusicalPositions();
    const double signatureBeat = sig->getStartBeat().inBeats();
    undo::beginTransaction(edit, "Change Time Signature");
    sig->numerator = clampedNumerator;
    sig->denominator = denominator;
    restoreMusicalPositions(snapshot);

    juce::String message = "Time signature point " + juce::String(index) + " set to "
                          + juce::String(clampedNumerator) + "/" + juce::String(denominator) + ".";
    if (wasClamped)
        message += " Numerator was clamped into the supported 1 to 32 range.";

    return Result::success(id, message, true, index);
}

TempoMapController::Result TempoMapController::moveSignaturePoint(int index, double newStartBeat)
{
    const juce::String id("kantus.timeSignature.move");

    if (edit.getTransport().isRecording())
        return Result::failure(id, "recording", kStopRecordingFirst);

    if (index <= 0)
        return Result::failure(id, "firstPointLocked",
                               "The time signature at beat 0 stays at beat 0. Edit its value instead.");

    if (index >= edit.tempoSequence.getNumTimeSigs())
        return Result::failure(id, "pointMissing", "No time signature point at index " + juce::String(index) + ".");

    auto* sig = edit.tempoSequence.getTimeSig(index);
    if (sig == nullptr)
        return Result::failure(id, "pointMissing", "No time signature point at index " + juce::String(index) + ".");

    if (!std::isfinite(newStartBeat) || newStartBeat < 0.0)
        return Result::failure(id, "beatOutOfRange",
                               "Time signature position must be a finite beat at or after beat 0.");

    const double target = std::round(newStartBeat);
    const int otherIndex = findSignatureIndexAtBeatInternal(target);
    if (otherIndex >= 0 && otherIndex != index)
        return Result::failure(id, "positionOccupied",
                               "Another time signature change already sits at beat " + juce::String(target, 0) + ".");

    const auto points = getSignaturePoints();
    const double lowerBound = points[static_cast<std::size_t>(index - 1)].startBeat + 1.0;
    const double upperBound = (index + 1 < static_cast<int>(points.size()))
                                  ? points[static_cast<std::size_t>(index + 1)].startBeat - 1.0
                                  : 1.0e9;

    if (target < lowerBound || target > upperBound)
        return Result::failure(id, "noRoom",
                               "The new position would cross a neighbouring time signature change.");

    const auto snapshot = captureMusicalPositions();
    const double oldBeat = sig->getStartBeat().inBeats();
    undo::beginTransaction(edit, "Move Time Signature Change");
    sig->startBeatNumber = toBeat(target);
    normaliseOrder();
    restoreMusicalPositions(snapshot);

    return Result::success(id,
                           "Time signature change moved to beat " + juce::String(target, 0) + ".",
                           false,
                           findSignatureIndexAtBeatInternal(target));
}

TempoMapController::Result TempoMapController::removeSignaturePoint(int index)
{
    const juce::String id("kantus.timeSignature.remove");

    if (edit.getTransport().isRecording())
        return Result::failure(id, "recording", kStopRecordingFirst);

    if (index <= 0)
        return Result::failure(id, "firstPointLocked",
                               "The time signature at beat 0 is required and cannot be deleted.");

    if (index >= edit.tempoSequence.getNumTimeSigs())
        return Result::failure(id, "pointMissing", "No time signature point at index " + juce::String(index) + ".");

    auto* sig = edit.tempoSequence.getTimeSig(index);
    if (sig == nullptr)
        return Result::failure(id, "pointMissing", "No time signature point at index " + juce::String(index) + ".");

    const double removedBeat = sig->getStartBeat().inBeats();
    const auto snapshot = captureMusicalPositions();
    undo::beginTransaction(edit, "Delete Time Signature Change");
    edit.tempoSequence.removeTimeSig(index);
    restoreMusicalPositions(snapshot);

    return Result::success(id,
                           "Time signature change at beat " + juce::String(removedBeat, 3) + " deleted.",
                           false,
                           -1);
}

//==============================================================================
TempoMapController::Result TempoMapController::replaceMap(const std::vector<TempoPoint>& tempos,
                                                         const std::vector<SignaturePoint>& signatures)
{
    const juce::String id("kantus.tempo.replaceMap");

    if (edit.getTransport().isRecording())
        return Result::failure(id, "recording", kStopRecordingFirst);

    if (tempos.empty() || signatures.empty()
        || std::abs(tempos.front().startBeat) > kBeatEpsilon
        || std::abs(signatures.front().startBeat) > kBeatEpsilon) {
        return Result::failure(id, "invalidMap",
                               "The tempo map needs a tempo and a signature at the start.");
    }

    std::vector<TempoPoint> validatedTempos;
    validatedTempos.reserve(tempos.size());
    for (const auto& point : tempos) {
        if (!std::isfinite(point.startBeat) || point.startBeat < 0.0)
            return Result::failure(id, "beatOutOfRange",
                                   "Tempo position must be a finite beat at or after beat 0.");
        if (!std::isfinite(point.bpm))
            return Result::failure(id, "bpmNotFinite", "Tempo must be a finite number.");

        TempoPoint validated = point;
        validated.index = -1;
        validated.bpm = clampBpm(point.bpm);
        validated.curve = std::clamp(point.curve, -1.0f, 1.0f);
        validatedTempos.push_back(validated);
    }

    std::vector<SignaturePoint> validatedSignatures;
    validatedSignatures.reserve(signatures.size());
    for (const auto& point : signatures) {
        if (!std::isfinite(point.startBeat) || point.startBeat < 0.0)
            return Result::failure(id, "beatOutOfRange",
                                   "Time signature position must be a finite beat at or after beat 0.");
        if (!isValidDenominator(point.denominator))
            return Result::failure(id, "denominatorNotSupported",
                                   "Time signature denominator must be one of 1, 2, 4, 8, 16 or 32.");

        SignaturePoint validated = point;
        validated.index = -1;
        validated.numerator = clampNumerator(point.numerator);
        validatedSignatures.push_back(validated);
    }

    auto& sequence = edit.tempoSequence;
    const auto snapshot = captureMusicalPositions();

    if (auto* firstTempo = sequence.getTempo(0))
        firstTempo->set(firstTempo->getStartBeat(), validatedTempos.front().bpm,
                        validatedTempos.front().curve, false);
    if (auto* firstSignature = sequence.getTimeSig(0)) {
        firstSignature->numerator = validatedSignatures.front().numerator;
        firstSignature->denominator = validatedSignatures.front().denominator;
    }

    for (int i = sequence.getNumTempos() - 1; i >= 1; --i)
        sequence.removeTempo(i, false);
    for (int i = sequence.getNumTimeSigs() - 1; i >= 1; --i)
        sequence.removeTimeSig(i);

    for (std::size_t i = 1; i < validatedTempos.size(); ++i)
        sequence.insertTempo(toBeat(validatedTempos[i].startBeat), validatedTempos[i].bpm,
                             validatedTempos[i].curve);

    for (std::size_t i = 1; i < validatedSignatures.size(); ++i) {
        auto inserted = sequence.insertTimeSig(toBeat(validatedSignatures[i].startBeat));
        if (inserted != nullptr) {
            inserted->numerator = validatedSignatures[i].numerator;
            inserted->denominator = validatedSignatures[i].denominator;
        }
    }

    restoreMusicalPositions(snapshot);
    return Result::success(id, "Tempo map replaced.", false, -1);
}

//==============================================================================
juce::StringArray TempoMapController::getCommandIds()
{
    return { "kantus.tempo.add",
             "kantus.tempo.setBpm",
             "kantus.tempo.move",
             "kantus.tempo.remove",
             "kantus.timeSignature.add",
             "kantus.timeSignature.set",
             "kantus.timeSignature.move",
             "kantus.timeSignature.remove" };
}

juce::var TempoMapController::describeCommands()
{
    auto makeCommand = [](const juce::String& id,
                          const juce::String& label,
                          const juce::StringArray& arguments) {
        auto obj = std::make_unique<juce::DynamicObject>();
        obj->setProperty("id", id);
        obj->setProperty("label", label);

        juce::Array<juce::var> argArray;
        for (const auto& argument : arguments)
            argArray.add(argument);
        obj->setProperty("arguments", argArray);
        return juce::var(obj.release());
    };

    juce::Array<juce::var> commands;
    commands.add(makeCommand("kantus.tempo.add", "Add or update a tempo change at a beat",
                             { "beat", "bpm", "curve" }));
    commands.add(makeCommand("kantus.tempo.setBpm", "Set the BPM of a tempo point by index",
                             { "index", "bpm", "curve" }));
    commands.add(makeCommand("kantus.tempo.move", "Move a tempo change to a beat",
                             { "index", "beat" }));
    commands.add(makeCommand("kantus.tempo.remove", "Delete a tempo change by index",
                             { "index" }));
    commands.add(makeCommand("kantus.timeSignature.add", "Add or update a time signature at a beat",
                             { "beat", "numerator", "denominator" }));
    commands.add(makeCommand("kantus.timeSignature.set", "Set a time signature by index",
                             { "index", "numerator", "denominator" }));
    commands.add(makeCommand("kantus.timeSignature.move", "Move a time signature change to a beat",
                             { "index", "beat" }));
    commands.add(makeCommand("kantus.timeSignature.remove", "Delete a time signature change by index",
                             { "index" }));

    auto root = std::make_unique<juce::DynamicObject>();
    root->setProperty("commands", commands);
    root->setProperty("bpmRange", juce::var(juce::Array<juce::var>{ kMinBpm, kMaxBpm }));

    juce::Array<juce::var> denominators;
    for (int value : getSupportedDenominators())
        denominators.add(value);
    root->setProperty("allowedDenominators", denominators);
    return juce::var(root.release());
}

TempoMapController::Result TempoMapController::applyCommand(te::Edit& edit,
                                                            const juce::String& commandId,
                                                            const juce::var& args)
{
    if (!getCommandIds().contains(commandId))
        return Result::failure(commandId, "unknownCommand", "No tempo map command named " + commandId + ".");

    if (!args.isObject())
        return Result::failure(commandId, "missingArguments", "Command " + commandId + " expects an object argument.");

    auto getNumber = [&args](const juce::String& name, bool& found) {
        const juce::var value = args.getProperty(name, juce::var());
        found = value.isDouble() || value.isInt() || value.isInt64();
        return found ? static_cast<double>(value) : 0.0;
    };

    auto getInt = [&args](const juce::String& name) {
        return static_cast<int>(static_cast<double>(args.getProperty(name, juce::var())));
    };

    auto isNumeric = [&args](const juce::String& name) {
        const juce::var value = args.getProperty(name, juce::var());
        return value.isDouble() || value.isInt() || value.isInt64();
    };

    auto missing = [&commandId](const juce::String& name) {
        return Result::failure(commandId, "missingArgument", "Command " + commandId
                                                            + " requires the argument " + name + ".");
    };

    auto invalid = [&commandId](const juce::String& name) {
        return Result::failure(commandId, "invalidArgument", "Command " + commandId
                                                            + " requires a numeric " + name + " argument.");
    };

    TempoMapController controller(edit);

    // No automation guard here: every mutator restores automation itself, so
    // edits made through this dispatcher and through the direct API behave alike.

    auto require = [&](const juce::String& name) -> std::optional<Result> {
        if (args.getProperty(name, juce::var()).isVoid())
            return missing(name);
        if (!isNumeric(name))
            return invalid(name);
        return std::nullopt;
    };

    auto numberArg = [&](const juce::String& name) {
        bool found = false;
        return getNumber(name, found);
    };

    if (commandId == "kantus.tempo.add") {
        if (auto failure = require("beat"))
            return *failure;
        if (auto failure = require("bpm"))
            return *failure;

        const bool hasCurve = isNumeric("curve");
        const std::optional<float> curve = hasCurve ? std::optional<float>(static_cast<float>(numberArg("curve")))
                                                    : std::nullopt;
        return controller.setTempoAtBeat(numberArg("beat"), numberArg("bpm"), curve);
    }

    if (commandId == "kantus.tempo.setBpm") {
        if (auto failure = require("index"))
            return *failure;
        if (auto failure = require("bpm"))
            return *failure;

        const bool hasCurve = isNumeric("curve");
        const std::optional<float> curve = hasCurve ? std::optional<float>(static_cast<float>(numberArg("curve")))
                                                    : std::nullopt;
        return controller.setTempoAtIndex(getInt("index"), numberArg("bpm"), curve);
    }

    if (commandId == "kantus.tempo.move") {
        if (auto failure = require("index"))
            return *failure;
        if (auto failure = require("beat"))
            return *failure;
        return controller.moveTempoPoint(getInt("index"), numberArg("beat"));
    }

    if (commandId == "kantus.tempo.remove") {
        if (auto failure = require("index"))
            return *failure;
        return controller.removeTempoPoint(getInt("index"));
    }

    if (commandId == "kantus.timeSignature.add") {
        if (auto failure = require("beat"))
            return *failure;
        if (auto failure = require("numerator"))
            return *failure;
        if (auto failure = require("denominator"))
            return *failure;
        return controller.setSignatureAtBeat(numberArg("beat"), getInt("numerator"), getInt("denominator"));
    }

    if (commandId == "kantus.timeSignature.set") {
        if (auto failure = require("index"))
            return *failure;
        if (auto failure = require("numerator"))
            return *failure;
        if (auto failure = require("denominator"))
            return *failure;
        return controller.setSignatureAtIndex(getInt("index"), getInt("numerator"), getInt("denominator"));
    }

    if (commandId == "kantus.timeSignature.move") {
        if (auto failure = require("index"))
            return *failure;
        if (auto failure = require("beat"))
            return *failure;
        return controller.moveSignaturePoint(getInt("index"), numberArg("beat"));
    }

    // kantus.timeSignature.remove
    if (auto failure = require("index"))
        return *failure;
    return controller.removeSignaturePoint(getInt("index"));
}

} // namespace kantus
