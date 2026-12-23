#pragma once

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    Lead-ins: what happens in the last beats or bars before a section starts.

    A lead-in belongs to the section it leads into and is kept on that section's marker, so it moves,
    copies and goes with it, and Undo and saving need nothing of their own. It never touches a region:
    the playback graph does the work (see LeadInPlayback), so any part takes part in it: notes,
    recordings, takes and Magenta players.

    Five parts mix freely. The roll, the sweep, the swell and the tape stop run up to the stop, or to the
    section when there is none.
*/
enum class LeadInPart { stop, roll, sweep, swell, tape };
inline constexpr std::array<LeadInPart, 5> kLeadInParts { LeadInPart::roll, LeadInPart::sweep, LeadInPart::swell,
                                                          LeadInPart::tape, LeadInPart::stop };

struct LeadIn {
    std::array<double, 5> beats {};                ///< how long each part is; 0: not used
    double levelDb = 0.0;                          ///< of the roll and the swell
    std::vector<te::EditItemID> playsThrough;      ///< tracks that play on as if there was no lead-in

    double operator[](LeadInPart part) const noexcept { return beats[static_cast<std::size_t>(part)]; }
    double& operator[](LeadInPart part) noexcept { return beats[static_cast<std::size_t>(part)]; }
    bool has(LeadInPart part) const noexcept { return (*this)[part] > 0.0; }
    bool isEmpty() const noexcept;
    bool operator==(const LeadIn&) const = default;
};

class LeadIns final {
public:
    static constexpr double kLongestBeats = 64.0;
    static constexpr double kLevelStepDb = 6.0;

    struct Result {
        bool ok = false;
        juce::String errorCode; ///< noSuchSection, startsTheSong, recording
        juce::String message;
    };

    LeadIns() = delete;

    static LeadIn get(const te::Edit& edit, int markerId);
    /** One undo step. An empty lead-in takes it off. */
    static Result set(te::Edit& edit, int markerId, const LeadIn& leadIn);
    /** Why nothing can lead into this section, or empty. */
    static juce::String whyNot(const te::Edit& edit, int markerId);
    static bool hasAny(const te::Edit& edit);

    /** A snare roll, a filter sweep and a cymbal swell together. */
    static LeadIn buildUp(const te::Edit& edit, int markerId, double beats = 0.0);
    static bool isBuildUp(const LeadIn& leadIn);

    /** The length a part gets when nobody says: one beat, two beats or two bars. */
    static double usualBeats(const te::Edit& edit, int markerId, LeadInPart part);
    /** The lengths to choose from, short to long. */
    static std::vector<double> lengthsFor(const te::Edit& edit, int markerId, LeadInPart part);
    static double barBeatsBefore(const te::Edit& edit, int markerId);

    /** "Snare Roll" */
    static juce::String nameOf(LeadInPart part);
    /** "stop", "roll", "sweep", "swell", "tape": the names commands use. */
    static juce::String idOf(LeadInPart part);
    /** "1 beat", "2 bars" */
    static juce::String lengthInWords(const te::Edit& edit, int markerId, double beats);
    /** "Snare roll and filter sweep over 2 bars, then a stop for 1 beat". Empty when there is none. */
    static juce::String describe(const te::Edit& edit, int markerId);
    static juce::String describe(const te::Edit& edit, int markerId, const LeadIn& leadIn);

    //==============================================================================
    struct Stroke {
        double seconds = 0.0;
        double strength = 0.0; ///< 0 the softest, 1 the loudest
        bool operator==(const Stroke&) const = default;
    };

    /** Where a lead-in and its parts start, in beats; a part that isn't used is -1. */
    struct Place {
        int markerId = 0;
        double target = 0.0, stop = -1.0, roll = -1.0, sweep = -1.0, swell = -1.0, tape = -1.0;
        LeadIn leadIn;

        double end() const noexcept { return stop >= 0.0 ? stop : target; }
        double from() const noexcept;
    };

    /** Every lead-in of the song in song order. None reaches back past the section before it that has
        one of its own, or past the start of the song. */
    static std::vector<Place> places(const te::Edit& edit);

    /** A lead-in laid out on the song's own time, in seconds; a part that isn't used is -1. */
    struct Layout {
        double target = 0.0, stop = -1.0, sweep = -1.0, tape = -1.0, swell = -1.0;
        std::vector<Stroke> roll;
        double levelDb = 0.0;
        std::vector<te::EditItemID> playsThrough;

        double end() const noexcept { return stop >= 0.0 ? stop : target; }
        bool operator==(const Layout&) const = default;
    };

    /** The same as places(), as the song plays it. A track needs no rolls: they are the master's. */
    static std::vector<Layout> layOut(const te::Edit& edit, bool withRolls = true);
};

/** Has the song played anew when its lead-ins changed: one was set, or a section or the tempo moved. */
class LeadInWatcher final : private juce::ValueTree::Listener,
                            private juce::AsyncUpdater {
public:
    explicit LeadInWatcher(te::Edit& edit);
    ~LeadInWatcher() override;

private:
    void look(const juce::ValueTree& changed);
    void valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier&) override { look(tree); }
    void valueTreeChildAdded(juce::ValueTree&, juce::ValueTree& child) override { look(child); }
    void valueTreeChildRemoved(juce::ValueTree&, juce::ValueTree& child, int) override { look(child); }
    void handleAsyncUpdate() override;

    te::SafeSelectable<te::Edit> edit; // a song may be closed before the one who watches it
    juce::ValueTree state;
    std::vector<LeadIns::Layout> played;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LeadInWatcher)
};

} // namespace kantus
