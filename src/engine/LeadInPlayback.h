#pragma once

#include "dsp/LeadInStage.h"
#include "engine/LeadIns.h"

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    Plays the song's lead-ins, live and in exports.

    Each track that makes a sound of its own gets a stage behind its effects and before its sends and
    fader: a reverb on a bus rings on through a stop, and a frozen track takes part like any other. The
    snare roll and the cymbal swell are added in front of the master's effects.

    A song without lead-ins gets no stage at all.
*/
class LeadInPlayback final {
public:
    LeadInPlayback() = delete;

    /** Hooks the stages into the engine's playback graph. Once per program is enough. */
    static void install();

    /** A render leaves the lead-ins out unless one of these lives while its graph is built, on the message
        thread. A frozen track, a stem to be split or a part Magenta listens to must not carry them. */
    class ScopedInRender final {
    public:
        explicit ScopedInRender(bool shouldPlay);
        ~ScopedInRender();

    private:
        bool active;
        JUCE_DECLARE_NON_COPYABLE(ScopedInRender)
    };

    /** The roll and the swell of the whole song as sounds with a place, for a graph at this rate. */
    static std::vector<LeadInHit> makeHits(const te::Edit& edit, double sampleRate);
    /** What this track's stage does. */
    static std::vector<LeadInTimes> timesFor(const te::Edit& edit, te::EditItemID track, double sampleRate);

    /** Is there a roll or a swell anywhere? */
    static bool hasSounds(const te::Edit& edit);
    /** Writes the roll and the swell between two places of the song into a file, for a stem of their own. */
    static bool writeSounds(const te::Edit& edit, te::TimeRange range, double sampleRate, const juce::File& file);
};

} // namespace kantus
