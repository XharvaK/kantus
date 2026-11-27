#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    User track stacks: folder groupings and summing stacks built on te::FolderTrack.

    A stack is tagged with kantusTrackStackKind. The tag is deliberately separate from
    kantusDrumKit: a drum kit folder is never reported as a user stack. A MIDI summing
    stack adds an internal conductor AudioTrack tagged kantusStackRole = midiConductor,
    which carries MIDI and Session Player clips for the child instruments.
*/
class TrackStacks final {
public:
    enum class Kind {
        folder,
        audioSumming,
        midiSumming
    };

    /** kantusTrackStackKind. */
    static const juce::Identifier& kindProperty();
    /** kantusStackRole. */
    static const juce::Identifier& roleProperty();
    /** The kantusStackRole value of an internal MIDI conductor track. */
    static const juce::String& conductorRole();

    static juce::String kindToString(Kind kind);
    static std::optional<Kind> kindFromString(const juce::String& text);

    /** True for a user FolderTrack stack, never for a drum kit folder. */
    static bool isStackFolder(const te::Track* track);
    static std::optional<Kind> kindOf(const te::Track* track);
    static bool isConductorTrack(const te::Track* track);

    static te::AudioTrack* findConductor(const te::FolderTrack& stack);
    /** The nearest MIDI summing stack that holds this track, or null. */
    static te::FolderTrack* findMidiSummingStackForTrack(te::Track& track);

    /**
        Creates a stack around the given AudioTracks as one undo step.
        folder and audioSumming take audio or instrument tracks. midiSumming requires
        MIDI tracks and creates the conductor. The call fails on an empty or invalid set.
    */
    static te::FolderTrack* createStack(te::Edit& edit,
                                        const juce::Array<te::Track*>& tracks,
                                        Kind kind,
                                        const juce::String& name,
                                        juce::String* error = nullptr);

    /** Moves the children back out and removes the stack as one undo step. */
    static bool flattenStack(te::Edit& edit, te::FolderTrack& stack, juce::String* error = nullptr);

    /**
        The tracks the mixer shows as strips, in Edit order: AudioTracks plus user stack
        masters. Internal conductors and sidechain key buses are excluded; drum kit
        folders stay out so a kit is never shown as a user stack.
    */
    static std::vector<te::Track*> getMixableTracks(te::Edit& edit);

    static te::Track* findAnyTrackById(te::Edit& edit, te::EditItemID id);
    static te::Track* findAnyTrackById(te::Edit& edit, const juce::String& idText);

    /** True when destination has a saved MIDI input destination that targets source. */
    static bool hasSavedMidiInput(const te::Track& destination, const te::Track& source);
};

} // namespace kantus
