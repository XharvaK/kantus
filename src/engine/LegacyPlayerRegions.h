#pragma once

namespace tracktion {
inline namespace engine {
class Edit;
}
}

namespace kantus {

/**
    Opening old projects: Session Player regions become plain MIDI.

    The old players stored their recipe in a PLAYER child of a MIDI clip's state. That state is
    no longer read by anything, so a loaded project keeps the clip's notes, position, loop and
    name and drops the player state. Runs on project load, so it takes no undo step.
*/
class LegacyPlayerRegions final
{
public:
    LegacyPlayerRegions() = delete;

    /** Removes the old player state from every MIDI clip that carries it. Returns how many
        clips were converted. */
    static int convertToPlainMidi(tracktion::engine::Edit& edit);
};

} // namespace kantus
