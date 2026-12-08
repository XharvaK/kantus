#include "engine/MidiSequenceBatch.h"

namespace kantus {

namespace {

juce::ValueTree makeNoteTree(const MidiBatchNote& note)
{
    auto tree = te::createValueTree(te::IDs::NOTE,
                                    te::IDs::p, note.pitch,
                                    te::IDs::b, note.startBeat,
                                    te::IDs::l, std::max(0.0, note.lengthBeats),
                                    te::IDs::v, note.velocity,
                                    te::IDs::c, note.colour);
    if (note.muted)
        tree.setProperty(te::IDs::m, true, nullptr);
    return tree;
}

juce::ValueTree makeControllerTree(const MidiBatchController& ctrl)
{
    const auto beat = te::BeatPosition::fromBeats(std::max(0.0, ctrl.beat));
    return ctrl.hasMetadata
               ? te::MidiControllerEvent::createControllerEvent(beat, ctrl.type, ctrl.value, ctrl.metadata)
               : te::MidiControllerEvent::createControllerEvent(beat, ctrl.type, ctrl.value);
}

void pulseSequenceChanged(juce::ValueTree& seqState)
{
    if (!seqState.isValid())
        return;

    // PL-C1: MidiClip::clearCachedLoopSequence and TreeWatcher only fire when a child
    // inside IDs::SEQUENCE changes, not on a bare SEQUENCE node swap.
    if (seqState.getNumChildren() > 0) {
        auto firstChild = seqState.getChild(0);
        seqState.removeChild(0, nullptr);
        seqState.addChild(firstChild, 0, nullptr);
    } else {
        juce::ValueTree ping(te::IDs::CONTROL);
        seqState.addChild(ping, -1, nullptr);
        seqState.removeChild(ping, nullptr);
    }
}

void buildDetachedSequenceChildren(const juce::ValueTree& oldSeq,
                                   juce::ValueTree& freshState,
                                   const std::vector<MidiBatchNote>& notes,
                                   const std::vector<MidiBatchController>& controllers,
                                   const MidiBatchWriteOptions& options,
                                   int& expectedNotes,
                                   int& expectedControllers)
{
    expectedNotes = 0;
    expectedControllers = 0;

    for (int i = 0; i < oldSeq.getNumChildren(); ++i) {
        const auto child = oldSeq.getChild(i);
        if (child.hasType(te::IDs::NOTE)) {
            if (!options.replaceNotes) {
                freshState.addChild(child.createCopy(), -1, nullptr);
                ++expectedNotes;
            }
        } else if (child.hasType(te::IDs::CONTROL)) {
            if (!options.replaceControllers) {
                freshState.addChild(child.createCopy(), -1, nullptr);
                ++expectedControllers;
            }
        } else if (options.keepSysex || !child.hasType(te::IDs::SYSEX)) {
            freshState.addChild(child.createCopy(), -1, nullptr);
        }
    }

    for (const auto& note : notes) {
        freshState.addChild(makeNoteTree(note), -1, nullptr);
        ++expectedNotes;
    }

    for (const auto& ctrl : controllers) {
        freshState.addChild(makeControllerTree(ctrl), -1, nullptr);
        ++expectedControllers;
    }
}

MidiBatchWriteResult writeSequentialFallback(te::MidiList& list,
                                             const std::vector<MidiBatchNote>& notes,
                                             const std::vector<MidiBatchController>& controllers,
                                             const MidiBatchWriteOptions& options,
                                             juce::UndoManager* um)
{
    MidiBatchWriteResult result;
    if (options.replaceNotes)
        list.removeAllNotes(um);
    if (options.replaceControllers)
        list.removeAllControllers(um);
    if (!options.keepSysex)
        list.removeAllSysexes(um);

    for (const auto& note : notes) {
        if (auto* added = list.addNote(note.pitch,
                                       te::BeatPosition::fromBeats(note.startBeat),
                                       te::BeatDuration::fromBeats(note.lengthBeats),
                                       note.velocity,
                                       note.colour,
                                       um)) {
            if (note.muted)
                added->setMute(true, um);
            ++result.notesWritten;
        }
    }

    for (const auto& ctrl : controllers) {
        auto* added = ctrl.hasMetadata
                          ? list.addControllerEvent(te::BeatPosition::fromBeats(ctrl.beat),
                                                    ctrl.type, ctrl.value, ctrl.metadata, um)
                          : list.addControllerEvent(te::BeatPosition::fromBeats(ctrl.beat),
                                                    ctrl.type, ctrl.value, um);
        if (added != nullptr)
            ++result.controllersWritten;
    }

    return result;
}

} // namespace

MidiBatchWriteResult writeMidiBatchToClip(te::MidiClip& clip,
                                          const std::vector<MidiBatchNote>& notes,
                                          const std::vector<MidiBatchController>& controllers,
                                          const MidiBatchWriteOptions& options,
                                          juce::UndoManager* um)
{
    if (options.midiChannel.has_value())
        clip.setMidiChannel(*options.midiChannel);

    auto& seq = clip.getSequence();
    const bool canSwap = !clip.hasAnyTakes()
                         && !clip.state.getChildWithName(te::IDs::TAKES).isValid()
                         && seq.state.getParent() == clip.state;

    if (canSwap) {
        const auto oldSequence = clip.state.getChildWithName(te::IDs::SEQUENCE);
        auto freshState = te::MidiList::createMidiList();
        freshState.copyPropertiesFrom(oldSequence, nullptr);

        int expectedNotes = 0;
        int expectedControllers = 0;
        buildDetachedSequenceChildren(oldSequence, freshState, notes, controllers, options,
                                      expectedNotes, expectedControllers);

        // Append first, then remove, so MidiClip always has a SEQUENCE child.
        clip.state.appendChild(freshState, um);
        clip.state.removeChild(oldSequence, um);

        auto& newSeq = clip.getSequence();
        const bool verified = newSeq.getNumNotes() == expectedNotes
                              && newSeq.getNumControllerEvents() == expectedControllers;
        jassert(verified);

        if (verified) {
            pulseSequenceChanged(newSeq.state);
            MidiBatchWriteResult result;
            result.batched = true;
            result.notesWritten = static_cast<int>(notes.size());
            result.controllersWritten = static_cast<int>(controllers.size());
            return result;
        }
    }

    return writeSequentialFallback(clip.getSequence(), notes, controllers, options, um);
}

MidiBatchWriteResult writeMidiBatchToList(te::MidiList& list,
                                          const std::vector<MidiBatchNote>& notes,
                                          const std::vector<MidiBatchController>& controllers,
                                          const MidiBatchWriteOptions& options,
                                          juce::UndoManager* um)
{
    auto parent = list.state.getParent();
    const bool parentSupportsSwap = parent.isValid()
                                    && parent.hasType(te::IDs::MIDICLIP)
                                    && !parent.getChildWithName(te::IDs::TAKES).isValid()
                                    && list.state.hasType(te::IDs::SEQUENCE);

    if (parentSupportsSwap) {
        const auto oldSequence = list.state;
        auto freshState = te::MidiList::createMidiList();
        freshState.copyPropertiesFrom(oldSequence, nullptr);

        int expectedNotes = 0;
        int expectedControllers = 0;
        buildDetachedSequenceChildren(oldSequence, freshState, notes, controllers, options,
                                      expectedNotes, expectedControllers);

        parent.appendChild(freshState, um);
        parent.removeChild(oldSequence, um);
        pulseSequenceChanged(freshState);

        MidiBatchWriteResult result;
        result.batched = true;
        result.notesWritten = static_cast<int>(notes.size());
        result.controllersWritten = static_cast<int>(controllers.size());
        return result;
    }

    return writeSequentialFallback(list, notes, controllers, options, um);
}

} // namespace kantus
