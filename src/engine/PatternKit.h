#pragma once

#include "engine/PatternRegion.h"

#include <vector>

namespace kantus {

class AudioSession;

/**
    What makes a step grid musical: rows that are the sounds of a drum kit or the notes of a key,
    their names, and a few beats to start from.
*/
class PatternKit final {
public:
    PatternKit() = delete;

    /** True when the track's instrument is a drum kit, so its rows have the names of drums. */
    static bool playsDrums(const te::AudioTrack& track);
    /** "Kick" on a drum track, "C3" (middle C) on any other. */
    static juce::String nameOf(const te::AudioTrack* track, int note);

    /** A new track with a drum kit, named after it. Part of the current undo step. */
    static te::AudioTrack* addDrumTrack(AudioSession& session);

    /** One row for each sound the kit has, kick on top. Without a track: every usual sound. */
    static PatternRegion::Pattern drumRows(const te::AudioTrack* track);

    struct Scale {
        const char* name;
        std::vector<int> intervals;
    };
    static const std::vector<Scale>& scales();
    struct Key {
        int rootPc = 0;
        int scale = 0; ///< an index into scales()
        bool operator==(const Key&) const = default;
    };
    /** The key of the song's chords and notes, or C major in an empty song. */
    static Key keyOf(te::Edit& edit);
    /** Sixteen notes of the key, the lowest at the bottom. `lowest` is where the key starts. */
    static PatternRegion::Pattern keyRows(const Key& key, int lowest = 48);
    /** The key whose notes these rows are, if they are one. */
    static std::optional<Key> keyOfRows(const PatternRegion::Pattern& pattern);
    /** The same steps on the notes of another key. */
    static void changeKey(PatternRegion::Pattern& pattern, const Key& key);

    struct Beat {
        const char* id;
        const char* name;
    };
    static const std::vector<Beat>& beats();
    /** Puts a beat on the rows that can play it. Rows without a kick become the drums of the track first. */
    static bool applyBeat(PatternRegion::Pattern& pattern, const juce::String& beatId, const te::AudioTrack* track);

    static constexpr int kStepsPerBeat = 4;
    /** Bars before the longest usual row starts again. */
    static int barsOf(const PatternRegion::Pattern& pattern, double beatsPerBar);
    /** Makes every row of sixteenths this many bars long. A longer row starts with what it had, repeated. */
    static void setBars(PatternRegion::Pattern& pattern, int bars, double beatsPerBar);
    /** Makes the region at least this long, up to the region that follows it. */
    static void makeRoom(te::Clip& clip, double beats);
    /** Every step off. The rows stay. */
    static void clear(PatternRegion::Pattern& pattern);

    /** Steps as text, for commands: `X` loud, `x` normal, `o` soft, `r` three quick notes, `.` nothing. */
    static bool setSteps(PatternRegion::Row& row, const juce::String& steps);
    static juce::String stepsOf(const PatternRegion::Row& row);
    /** The row that plays this note: the one that has it, or a free one that is given it. -1 when full. */
    static int rowFor(PatternRegion::Pattern& pattern, int note);
    /** The note of a drum called this, such as "kick" or "closed hat". -1 when there is none. */
    static int noteOfDrum(const juce::String& name);
};

} // namespace kantus
