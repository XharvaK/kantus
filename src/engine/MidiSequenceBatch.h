#pragma once

#include <tracktion_engine/tracktion_engine.h>

#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;

struct MidiBatchNote {
    int pitch = 60;
    double startBeat = 0.0;
    double lengthBeats = 0.25;
    int velocity = 100;
    int colour = 0;
    bool muted = false;
};

struct MidiBatchController {
    double beat = 0.0;
    int type = 0;
    int value = 0;
    int metadata = 0;
    bool hasMetadata = false;
};

struct MidiBatchWriteOptions {
    bool replaceNotes = true;
    bool replaceControllers = false;
    bool keepSysex = true;
    std::optional<te::MidiChannel> midiChannel;
};

struct MidiBatchWriteResult {
    bool batched = false;
    int notesWritten = 0;
    int controllersWritten = 0;
};

/**
    Replaces or appends notes and controller events on a clip in linear O(N) time by
    building a detached SEQUENCE ValueTree and swapping it in as one UndoManager step.
    Falls back to sequential MidiList writes when the clip holds multi-take state or
    belongs to an external parent layout. Always re-fetch clip.getSequence() after
    calling, since swapping the SEQUENCE child replaces Tracktion's internal MidiList.
*/
MidiBatchWriteResult writeMidiBatchToClip(te::MidiClip& clip,
                                          const std::vector<MidiBatchNote>& notes,
                                          const std::vector<MidiBatchController>& controllers,
                                          const MidiBatchWriteOptions& options,
                                          juce::UndoManager* um);

/**
    Detached SEQUENCE ValueTree write into a te::MidiList. When `list` is the direct
    SEQUENCE child of a standalone te::MidiClip (no TAKES subtree), swaps the SEQUENCE
    on the parent clip in one undo step; otherwise builds into `list` directly.
*/
MidiBatchWriteResult writeMidiBatchToList(te::MidiList& list,
                                          const std::vector<MidiBatchNote>& notes,
                                          const std::vector<MidiBatchController>& controllers,
                                          const MidiBatchWriteOptions& options,
                                          juce::UndoManager* um);

} // namespace kantus
