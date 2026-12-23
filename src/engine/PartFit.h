#pragma once

#include "engine/KomitesController.h"

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {
class ProjectController;
}

namespace kantus::komites {

namespace te = tracktion;

/** Does what Magenta wrote still fit the song?

    A written take remembers what it was made for (TakeInfo::metadataJson, "madeFor"): the chords
    when its player followed them, where it played and where it was silent, its words, the energy
    and the tempo, each with the beats where it changes, counted from the start of the take. So a
    part that moves along with its section keeps fitting. When the song says something else today,
    those bars no longer fit, and they can be written again without touching the rest.

    Takes that were played live, or written before takes remembered this, are left alone.
    Message thread only. */
class PartFit final {
public:
    PartFit() = delete;

    /** Bars of the take in use that no longer fit. Whole bars, unless the take starts or ends inside one. */
    struct Misfit {
        juce::String trackId, folderId;
        int takeIndex = -1;
        double startBeat = 0.0;
        double endBeat = 0.0;
        juce::String why;        ///< "Chords changed"
        bool silentNow = false;  ///< its player is to be silent there now: nothing to write

        bool operator== (const Misfit&) const = default;
    };

    /** What a part written now is made for. With words of its own (PartWriter::write with a style)
        it does not have to follow the player's. */
    static juce::var madeFor (te::Edit& edit, const KomitesController::PlayerState& state,
                              double startBeat, double endBeat, bool ownWords);

    /** The take's metadata when the take starts this many beats later: what it was made for moves along. */
    static juce::String startingLater (const juce::String& metadataJson, double beats);

    /** In song order, track by track. Players that play live now, and frozen ones, have none. */
    static std::vector<Misfit> find (te::Edit& edit, const ProjectController& project);

    /** "They still fit": from now on these bars count as made for the song as it is. One undo step. */
    static bool keepAsTheyAre (te::Edit& edit, ProjectController& project, const std::vector<Misfit>& misfits);

    /** Takes the bars out that are to be silent now. One undo step. */
    static bool silence (te::Edit& edit, ProjectController& project, const std::vector<Misfit>& misfits);
};

} // namespace kantus::komites
