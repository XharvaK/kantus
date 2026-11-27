#include "engine/ChordController.h"
#include "engine/UndoScope.h"

namespace kantus {

te::ChordTrack* ChordController::ensureChordTrack(te::Edit& edit, bool beginTransaction)
{
    if (auto* existing = edit.getChordTrack())
        return existing;

    if (beginTransaction)
        undo::beginTransaction(edit, "Create Chord Track");

    edit.ensureChordTrack();
    return edit.getChordTrack();
}

bool ChordController::hasChordTrack(const te::Edit& edit)
{
    return edit.getChordTrack() != nullptr;
}

te::ChordClip* ChordController::addChord(te::Edit& edit,
                                         const juce::String& name,
                                         double startBeat,
                                         double lengthBeats,
                                         bool beginTransaction)
{
    auto* track = ensureChordTrack(edit, beginTransaction);
    if (track == nullptr)
        return nullptr;

    if (beginTransaction)
        undo::beginTransaction(edit, "Add Chord");

    const auto startTime = edit.tempoSequence.toTime(
        te::BeatPosition::fromBeats(juce::jmax(0.0, startBeat)));
    const auto endTime = edit.tempoSequence.toTime(
        te::BeatPosition::fromBeats(juce::jmax(0.0, startBeat) + juce::jmax(0.25, lengthBeats)));

    auto* clip = track->insertNewClip(te::TrackItem::Type::chord,
                                      te::TimeRange(startTime, endTime),
                                      nullptr);
    auto* chordClip = dynamic_cast<te::ChordClip*>(clip);
    if (chordClip == nullptr)
        return nullptr;

    if (auto* generator = chordClip->getPatternGenerator()) {
        generator->setChordProgressionFromChordNames({ name.isNotEmpty() ? name : "C" });
        generator->refreshPatternIfNeeded();
    }

    return chordClip;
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

    undo::beginTransaction(edit, "Edit Chord");

    if (auto* generator = chordClip->getPatternGenerator()) {
        generator->setChordProgressionFromChordNames({ name.isNotEmpty() ? name : "C" });
        generator->refreshPatternIfNeeded();
    }

    if (lengthBeats > 0.0) {
        const auto start = edit.tempoSequence.toBeats(chordClip->getPosition().getStart()).inBeats();
        const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(start + lengthBeats));
        chordClip->setEnd(end, false);
    }

    return true;
}

bool ChordController::removeChord(te::Edit& edit, te::EditItemID clipId)
{
    auto* clip = te::findClipForID(edit, clipId);
    if (clip == nullptr)
        return false;

    undo::beginTransaction(edit, "Remove Chord");
    clip->removeFromParent();
    return true;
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
                    info.name = item->chordName.get();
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
                                           const juce::String& transactionName)
{
    if (rangeEndBeat <= rangeStartBeat)
        return false;

    undo::beginTransaction(edit, transactionName.isNotEmpty() ? transactionName : "Detect Chords");

    auto* track = ensureChordTrack(edit, false);

    if (track == nullptr)
        return false;

    std::vector<te::ChordClip*> existing;

    for (auto* clip : track->getClips()) {
        auto* chordClip = dynamic_cast<te::ChordClip*>(clip);

        if (chordClip == nullptr)
            continue;

        const double start = edit.tempoSequence.toBeats(chordClip->getPosition().getStart()).inBeats();
        const double end = edit.tempoSequence.toBeats(chordClip->getPosition().getEnd()).inBeats();

        if (end > rangeStartBeat + 1.0e-6 && start < rangeEndBeat - 1.0e-6)
            existing.push_back(chordClip);
    }

    for (auto* clip : existing)
        clip->removeFromParent();

    bool added = false;

    for (const auto& chord : chords) {
        if (chord.lengthBeats <= 0.0)
            continue;

        if (addChord(edit, chord.name, chord.startBeat, chord.lengthBeats, false) != nullptr)
            added = true;
    }

    return added || ! existing.empty();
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
