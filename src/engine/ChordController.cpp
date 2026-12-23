#include "engine/ChordController.h"
#include "engine/ChordDetector.h"
#include "engine/DrumMachineKitController.h"
#include "engine/MarkerController.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace kantus {

namespace {

bool isDrumClip(const te::MidiClip& clip)
{
    auto* track = clip.getTrack();
    return track != nullptr && DrumMachineKitController::findKitForTrack(*track) != nullptr;
}

} // namespace

static const juce::Identifier kHeardProp("kantusChordHeard");
/** The name as it was written: Tracktion makes "Cmaj7" a "CM7". */
static const juce::Identifier kNameProp("kantusChordName");

static void nameChord(te::ChordClip& clip, const juce::String& name)
{
    const auto written = name.isNotEmpty() ? name : juce::String("C");
    if (auto* generator = clip.getPatternGenerator()) {
        generator->setChordProgressionFromChordNames({ written });
        generator->refreshPatternIfNeeded();
    }
    clip.state.setProperty(kNameProp, written, &clip.edit.getUndoManager());
}

te::ChordTrack* ChordController::ensureChordTrack(te::Edit& edit, bool beginTransaction)
{
    if (auto* existing = edit.getChordTrack())
        return existing;

    if (beginTransaction)
        undo::beginTransaction(edit, "Add Chords");

    edit.ensureChordTrack();
    return edit.getChordTrack();
}

bool ChordController::hasChordTrack(const te::Edit& edit)
{
    return edit.getChordTrack() != nullptr;
}

/** Puts a chord into the lane, whatever is there. */
static te::ChordClip* insertChord(te::Edit& edit, te::ChordTrack& track, const juce::String& name, double startBeat,
                                  double lengthBeats, bool heard)
{
    const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto endTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat + lengthBeats));
    auto* chordClip = dynamic_cast<te::ChordClip*>(
        track.insertNewClip(te::TrackItem::Type::chord, te::TimeRange(startTime, endTime), nullptr));

    if (chordClip != nullptr) {
        nameChord(*chordClip, name);

        if (heard)
            chordClip->state.setProperty(kHeardProp, true, &edit.getUndoManager());
    }

    return chordClip;
}

/** Takes the chords out of a range. What they have outside of it stays when `keepOutside`.
    True when there were any. */
static bool clearRange(te::Edit& edit, te::ChordTrack& track, double startBeat, double endBeat, bool keepOutside)
{
    bool any = false;
    std::vector<ChordController::ChordInfo> after;

    if (keepOutside)
        for (const auto& chord : ChordController::getChords(edit))
            if (const double end = chord.startBeat + chord.lengthBeats;
                chord.startBeat < endBeat - 1.0e-6 && end > endBeat + 1.0e-6) {
                after.push_back(chord);
                after.back().startBeat = endBeat;
                after.back().lengthBeats = end - endBeat;
            }

    for (auto* clip : juce::Array<te::Clip*>(track.getClips())) {
        const double start = edit.tempoSequence.toBeats(clip->getPosition().getStart()).inBeats();
        const double end = edit.tempoSequence.toBeats(clip->getPosition().getEnd()).inBeats();

        if (dynamic_cast<te::ChordClip*>(clip) == nullptr || end <= startBeat + 1.0e-6 || start >= endBeat - 1.0e-6)
            continue;

        any = true;

        if (keepOutside && start < startBeat - 1.0e-6)
            clip->setEnd(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat)), false);
        else
            clip->removeFromParent();
    }

    for (const auto& chord : after)
        insertChord(edit, track, chord.name, chord.startBeat, chord.lengthBeats, chord.heard);

    return any;
}

te::ChordClip* ChordController::addChord(te::Edit& edit,
                                         const juce::String& name,
                                         double startBeat,
                                         double lengthBeats,
                                         bool beginTransaction)
{
    if (beginTransaction)
        undo::beginTransaction(edit, "Add Chord");

    auto* track = ensureChordTrack(edit, false);
    if (track == nullptr)
        return nullptr;

    startBeat = juce::jmax(0.0, startBeat);
    lengthBeats = juce::jmax(0.25, lengthBeats);

    // One chord at a time: the players would follow either of two.
    clearRange(edit, *track, startBeat, startBeat + lengthBeats, true);
    return insertChord(edit, *track, name, startBeat, lengthBeats, false);
}

bool ChordController::setChord(te::Edit& edit,
                               te::EditItemID clipId,
                               const juce::String& name,
                               double lengthBeats)
{
    auto* clip = te::findClipForID(edit, clipId);
    auto* chordClip = dynamic_cast<te::ChordClip*>(clip);
    if (chordClip == nullptr)
        return false;

    undo::beginTransaction(edit, "Change Chord");
    chordClip->state.removeProperty(kHeardProp, &edit.getUndoManager());

    nameChord(*chordClip, name);

    if (lengthBeats > 0.0) {
        const auto start = edit.tempoSequence.toBeats(chordClip->getPosition().getStart()).inBeats();
        const auto oldEnd = edit.tempoSequence.toBeats(chordClip->getPosition().getEnd()).inBeats();

        // One chord at a time here too: what a longer chord reaches over makes room.
        if (auto* track = edit.getChordTrack(); track != nullptr && start + lengthBeats > oldEnd + 1.0e-6)
            clearRange(edit, *track, oldEnd, start + lengthBeats, true);

        chordClip->setEnd(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(start + lengthBeats)), false);
    }

    return true;
}

bool ChordController::removeChord(te::Edit& edit, te::EditItemID clipId)
{
    auto* clip = te::findClipForID(edit, clipId);
    if (clip == nullptr)
        return false;

    undo::beginTransaction(edit, "Delete Chord");
    clip->removeFromParent();
    return true;
}

std::pair<double, double> ChordController::lastRow(const te::Edit& edit)
{
    auto chords = getChords(edit);
    if (chords.empty())
        return { 0.0, 0.0 };

    std::sort(chords.begin(), chords.end(), [](const auto& a, const auto& b) { return a.startBeat < b.startBeat; });
    double sectionStart = 0.0;
    for (const auto& section : MarkerController::getSectionMarkers(edit))
        if (section.startBeat <= chords.back().startBeat + 0.001)
            sectionStart = std::max(sectionStart, section.startBeat);

    double start = chords.back().startBeat;
    for (auto chord = std::next(chords.rbegin()); chord != chords.rend(); ++chord) {
        if (chord->startBeat < sectionStart - 0.001 || std::abs(chord->startBeat + chord->lengthBeats - start) > 0.01)
            break;
        start = chord->startBeat;
    }
    return { start, chords.back().startBeat + chords.back().lengthBeats };
}

bool ChordController::repeatChords(te::Edit& edit, double startBeat, double endBeat, double atBeat, double untilBeat)
{
    const double length = endBeat - startBeat;
    if (length <= 0.001 || untilBeat <= atBeat)
        return false;

    std::vector<ChordInfo> row, again;
    for (auto chord : getChords(edit)) {
        const double from = std::max(chord.startBeat, startBeat), to = std::min(chord.startBeat + chord.lengthBeats, endBeat);
        if (to - from <= 0.001)
            continue;
        chord.startBeat = from - startBeat;
        chord.lengthBeats = to - from;
        row.push_back(chord);
    }
    if (row.empty())
        return false;
    std::sort(row.begin(), row.end(), [](const auto& a, const auto& b) { return a.startBeat < b.startBeat; });

    for (double at = atBeat; at < untilBeat - 0.001; at += length)
        for (auto chord : row) {
            chord.startBeat += at;
            chord.lengthBeats = std::min(chord.lengthBeats, untilBeat - chord.startBeat);
            if (chord.lengthBeats > 0.001)
                again.push_back(chord);
        }
    return replaceChordsInRange(edit, again, atBeat, untilBeat, "Repeat Chords", true);
}

std::vector<ChordController::ChordInfo> ChordController::getChords(const te::Edit& edit)
{
    std::vector<ChordInfo> chords;
    auto* track = edit.getChordTrack();
    if (track == nullptr)
        return chords;

    for (auto* clip : track->getClips()) {
        auto* chordClip = dynamic_cast<te::ChordClip*>(clip);
        if (chordClip == nullptr)
            continue;

        ChordInfo info;
        info.clipId = chordClip->itemID;
        info.heard = static_cast<bool>(chordClip->state.getProperty(kHeardProp, false));
        info.startBeat = edit.tempoSequence.toBeats(chordClip->getPosition().getStart()).inBeats();
        info.lengthBeats = edit.tempoSequence.toBeats(chordClip->getPosition().getEnd()).inBeats()
                           - info.startBeat;

        if (auto* generator = chordClip->getPatternGenerator()) {
            // Tracktion's formatted chord name drops any symbol it does not know (G13 reads back
            // as G), so non roman chords report the raw name that was stored. Roman numerals keep
            // the formatted readback, which the raw list lowercases.
            const auto& progression = generator->getChordProgression();
            auto* item = progression.isEmpty() ? nullptr : progression.getFirst();

            if (item != nullptr) {
                if (item->isRomanNumeral()) {
                    const auto names = generator->getChordProgressionChordNames(false);

                    if (!names.isEmpty())
                        info.name = names[0];
                } else {
                    const auto written = chordClip->state.getProperty(kNameProp).toString();
                    info.name = written.isNotEmpty() ? written : item->chordName.get().replace("M7", "maj7");
                }
            }
        }

        if (info.name.isEmpty())
            info.name = chordClip->getName();

        chords.push_back(info);
    }

    return chords;
}

bool ChordController::replaceChordsInRange(te::Edit& edit,
                                           const std::vector<ChordInfo>& chords,
                                           double rangeStartBeat,
                                           double rangeEndBeat,
                                           const juce::String& transactionName,
                                           bool keepOutside)
{
    if (rangeEndBeat <= rangeStartBeat)
        return false;

    undo::beginTransaction(edit, transactionName.isNotEmpty() ? transactionName : "Detect Chords");

    auto* track = ensureChordTrack(edit, false);

    if (track == nullptr)
        return false;

    const bool hadChords = clearRange(edit, *track, rangeStartBeat, rangeEndBeat, keepOutside);
    bool added = false;

    for (const auto& chord : chords) {
        if (chord.lengthBeats <= 0.0)
            continue;

        if (auto* clip = addChord(edit, chord.name, chord.startBeat, chord.lengthBeats, false)) {
            if (chord.heard)
                clip->state.setProperty(kHeardProp, true, &edit.getUndoManager());
            added = true;
        }
    }

    return added || hadChords;
}

int ChordController::extractChordsFromTrack(te::Edit& edit,
                                            const te::AudioTrack& track,
                                            double startBeat,
                                            double endBeat,
                                            const juce::String& transactionName)
{
    double rangeStart = juce::jmax(0.0, startBeat);
    double rangeEnd = endBeat;

    if (rangeEnd <= rangeStart + 1.0e-6) {
        double minBeat = std::numeric_limits<double>::max();
        double maxBeat = 0.0;

        for (auto* clip : track.getClips()) {
            auto* midi = dynamic_cast<te::MidiClip*>(clip);
            if (midi == nullptr || midi->isMuted() || isDrumClip(*midi))
                continue;

            const auto pos = midi->getPosition();
            minBeat = juce::jmin(minBeat, edit.tempoSequence.toBeats(pos.getStart()).inBeats());
            maxBeat = juce::jmax(maxBeat, edit.tempoSequence.toBeats(pos.getEnd()).inBeats());
        }

        if (maxBeat <= minBeat + 1.0e-6)
            return 0;

        rangeStart = minBeat;
        rangeEnd = maxBeat;
    }

    const double rangeLength = rangeEnd - rangeStart;
    if (rangeLength <= 0.25)
        return 0;

    std::vector<ChordDetectorNote> detectorNotes;

    for (auto* clip : track.getClips()) {
        auto* midi = dynamic_cast<te::MidiClip*>(clip);
        if (midi == nullptr || midi->isMuted() || isDrumClip(*midi))
            continue;
        if (midi->getMidiChannel().getChannelNumber() == 10)
            continue;

        const auto pos = midi->getPosition();
        const double clipStartB = edit.tempoSequence.toBeats(pos.getStart()).inBeats();
        const double clipEndB = edit.tempoSequence.toBeats(pos.getEnd()).inBeats();
        if (clipEndB <= rangeStart + 1.0e-6 || clipStartB >= rangeEnd - 1.0e-6)
            continue;

        const auto& seq = midi->getSequence();
        if (seq.getNumNotes() == 0)
            continue;

        const bool looping = midi->isLooping();
        const double loopStartB = looping ? midi->getLoopStartBeats().inBeats() : 0.0;
        const double loopLenB = looping ? midi->getLoopLengthBeats().inBeats() : 0.0;
        const double offsetB = midi->getOffsetInBeats().inBeats();

        if (looping && loopLenB > 1.0e-4) {
            const double winStartInClip = juce::jmax(0.0, rangeStart - clipStartB) + offsetB;
            const double winEndInClip = juce::jmin(clipEndB - clipStartB, rangeEnd - clipStartB) + offsetB;
            const int firstRep = static_cast<int>(std::floor((winStartInClip - loopStartB) / loopLenB));
            const int lastRep = static_cast<int>(std::ceil((winEndInClip - loopStartB) / loopLenB));

            for (int rep = juce::jmax(0, firstRep); rep <= lastRep; ++rep) {
                const double cycleStartInClip = rep * loopLenB;

                for (auto* note : seq.getNotes()) {
                    if (note == nullptr || note->isMute())
                        continue;

                    const double noteInLoop = note->getStartBeat().inBeats() - loopStartB;
                    if (noteInLoop < -1.0e-4 || noteInLoop >= loopLenB - 1.0e-4)
                        continue;

                    const double absStart = clipStartB + (cycleStartInClip - offsetB) + noteInLoop;
                    const double maxLen = juce::jmin(note->getLengthBeats().inBeats(), loopLenB - noteInLoop);
                    const double clampedStart = juce::jmax(rangeStart, juce::jmax(clipStartB, absStart));
                    const double clampedEnd = juce::jmin(rangeEnd, juce::jmin(clipEndB, absStart + maxLen));
                    if (clampedEnd <= clampedStart + 1.0e-4)
                        continue;

                    detectorNotes.push_back({
                        clampedStart - rangeStart,
                        clampedEnd - clampedStart,
                        note->getNoteNumber(),
                        juce::jlimit(0.05f, 1.0f, static_cast<float>(note->getVelocity()) / 127.0f)
                    });
                }
            }
        } else {
            for (auto* note : seq.getNotes()) {
                if (note == nullptr || note->isMute())
                    continue;

                const double absStart = clipStartB - offsetB + note->getStartBeat().inBeats();
                const double absEnd = absStart + note->getLengthBeats().inBeats();
                const double clampedStart = juce::jmax(rangeStart, juce::jmax(clipStartB, absStart));
                const double clampedEnd = juce::jmin(rangeEnd, juce::jmin(clipEndB, absEnd));
                if (clampedEnd <= clampedStart + 1.0e-4)
                    continue;

                detectorNotes.push_back({
                    clampedStart - rangeStart,
                    clampedEnd - clampedStart,
                    note->getNoteNumber(),
                    juce::jlimit(0.05f, 1.0f, static_cast<float>(note->getVelocity()) / 127.0f)
                });
            }
        }
    }

    if (detectorNotes.empty())
        return 0;

    const auto& sig = edit.tempoSequence.getTimeSigAt(
        edit.tempoSequence.toTime(te::BeatPosition::fromBeats(rangeStart)));
    const double bpb = juce::jmax(1.0,
                                  static_cast<double>(sig.numerator.get()) * 4.0
                                      / static_cast<double>(juce::jmax(1, static_cast<int>(sig.denominator.get()))));

    ChordDetectorOptions opts;
    opts.grid = ChordSegmentGrid::halfBar;
    opts.beatsPerBar = bpb;

    auto detected = mergeAdjacentChords(MidiChordDetector::detect(detectorNotes, rangeLength, opts));
    std::vector<ChordInfo> infos;
    infos.reserve(detected.size());

    for (const auto& dc : detected) {
        if (dc.name.isEmpty() || dc.endBeat <= dc.startBeat + 1.0e-4)
            continue;
        ChordInfo info;
        info.name = dc.name;
        info.heard = true;
        info.startBeat = rangeStart + dc.startBeat;
        info.lengthBeats = dc.endBeat - dc.startBeat;
        infos.push_back(info);
    }

    if (infos.empty())
        return 0;

    replaceChordsInRange(edit, infos, rangeStart, rangeEnd, transactionName);
    return static_cast<int>(infos.size());
}

juce::var ChordController::toJson(const te::Edit& edit)
{
    juce::Array<juce::var> array;
    for (const auto& chord : getChords(edit)) {
        auto* object = new juce::DynamicObject();
        object->setProperty("clipId", chord.clipId.toString());
        object->setProperty("startBeat", chord.startBeat);
        object->setProperty("lengthBeats", chord.lengthBeats);
        object->setProperty("name", chord.name);
        array.add(juce::var(object));
    }

    auto* root = new juce::DynamicObject();
    root->setProperty("hasChordTrack", hasChordTrack(edit));
    root->setProperty("chords", juce::var(array));
    return juce::var(root);
}

} // namespace kantus
