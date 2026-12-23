#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <limits>
#include <vector>

namespace kantus {

namespace te = tracktion;

class ProjectController;

/**
    Arrangement section edits that carry the music, as Logic's arrangement markers do.

    A section is a marker clip on the marker track. Its extent is what the arrangement
    lane draws: from its start to the next marker's start; the last one ends at its own
    stored end, or 8 bars after its start when that length is 0.

    Every edit is one undo step built from pieces: a piece places everything that lay in
    [oldStart, oldEnd) of the old timeline at newStart on the new one, and what no piece
    names is dropped. Clips are cut at the piece edges first; take folders move, copy or
    drop whole; Komites section styles follow their markers.
*/
class ArrangementController final {
public:
    struct Section {
        int markerId = 0;
        juce::String name;
        double startBeat = 0.0;
        double endBeat = 0.0;
    };

    struct Piece {
        double oldStart = 0.0;
        double oldEnd = std::numeric_limits<double>::infinity();
        double newStart = 0.0;
        bool copy = false;        ///< places a duplicate with new ids; another piece keeps the original
        bool copyMarkers = true;  ///< false: this copy leaves marker clips out
        bool copyChords = true;   ///< false: this copy leaves the chord lane out
    };

    struct Result {
        bool ok = false;
        juce::String errorCode;   ///< noSuchSection, notInsideSection, recording, trackProtected, trackFrozen
        juce::String message;
        int markerId = 0;         ///< the new marker for a copy, else the edited one
        bool cleared = false;     ///< deleteSection cleared the section's regions
        bool removed = false;     ///< deleteSection removed the empty section and closed the gap
        bool madeRoom = false;    ///< copyBars moved what was there
    };

    ArrangementController() = delete;

    static std::vector<Section> getSections(const te::Edit& edit);
    static bool sectionHasRegions(const te::Edit& edit, int markerId);

    /** Puts the section before the one named by beforeMarkerId, or after the last section when that is 0. */
    static Result moveSection(te::Edit& edit, ProjectController& pc, int markerId, int beforeMarkerId);
    static Result copySection(te::Edit& edit, ProjectController& pc, int markerId, int beforeMarkerId);
    /** Two presses, as in Logic: clears the section's regions; on a section without regions, removes it and closes the gap. */
    static Result deleteSection(te::Edit& edit, ProjectController& pc, int markerId);
    /** Opens empty time before the section named by beforeMarkerId (after the last when 0) and adds a section there.
        lengthBeats <= 0 means eight bars. */
    static Result insertSection(te::Edit& edit, ProjectController& pc, int beforeMarkerId, double lengthBeats = 0.0);
    /** Plays the section twice: its music is copied right after it, and the section grows to cover both. */
    static Result doubleSection(te::Edit& edit, ProjectController& pc, int markerId);
    /** Splits the section at the bar line nearest atBeat; the music stays where it is. */
    static Result splitSection(te::Edit& edit, ProjectController& pc, int markerId, double atBeat);

    /** True when a region or a take plays between these beats. */
    static bool hasMusic(const te::Edit& edit, const ProjectController& pc, double startBeat, double endBeat);
    /** Plays these bars again from atBeat. Empty bars there are filled; when something plays there, it
        and all that follows move later to make room. The bars copied stay as they are. */
    static Result copyBars(te::Edit& edit, ProjectController& pc, double startBeat, double endBeat, double atBeat);

    /** Opens empty bars at atBeat: what plays on there is cut, and everything after it moves later. The
        section around that place gets longer. When the place is the end of a section, growMarkerId says
        that this one gets longer, also when it is the last. One undo step. */
    static Result insertBars(te::Edit& edit, ProjectController& pc, double atBeat, double lengthBeats, int growMarkerId = 0);
    /** Takes these bars out on every track and closes the gap. A section that loses all its bars goes
        with them; one that loses some gets shorter. One undo step. */
    static Result deleteBars(te::Edit& edit, ProjectController& pc, double startBeat, double endBeat);

    /** The track is silent between these beats, or plays there again. Its regions are cut at the edges
        and muted, its take folders keep every take; nothing is deleted. One undo step. */
    static Result restTrack(te::Edit& edit, ProjectController& pc, te::AudioTrack& track,
                            double startBeat, double endBeat, bool rests);

    /** The pipeline every edit uses. Call it inside an open undo transaction. */
    static Result applyPieces(te::Edit& edit, ProjectController& pc, const std::vector<Piece>& pieces);
};

} // namespace kantus
