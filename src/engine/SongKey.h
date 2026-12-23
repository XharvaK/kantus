#pragma once

#include "engine/ComposeEngine.h"

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <optional>
#include <utility>
#include <vector>

namespace kantus {

namespace te = tracktion;

class ProjectController;

/** The key the song is in, and the whole song in another one. Message thread only. */
class SongKey final {
public:
    SongKey() = delete;

    struct Heard {
        ComposeEngine::Key key; ///< major or natural minor

        bool isMinor() const noexcept { return key.scale != ComposeEngine::Scale::major; }
        /** "E minor" */
        juce::String getName() const;
    };

    /** What the song's chords say. Empty without chords. */
    static std::optional<Heard> heardIn(const te::Edit& edit);
    /** The same for chords with their lengths, in their order. */
    static std::optional<Heard> heardFrom(const std::vector<std::pair<juce::String, double>>& chords);

    /** "Am7/G" two semitones up is "Bm7/A". Written the way the key says, given as the major key with
        the same notes. */
    static juce::String transposed(const juce::String& chord, int semitones, int majorKeynote);

    struct Moved {
        bool ok = false;
        juce::String message;
        int regions = 0;
        int chords = 0;
        juce::StringArray stays; ///< tracks whose takes stay as they were played
    };

    /** Drums and percussion have no key: they never move. */
    static bool hasNoKey(te::AudioTrack& track);
    /** Every region of the song and its chords, or one track alone. Notes move as notes, recordings
        through their region's Transpose. Takes stay as played, and so do Magenta's parts, which
        follow the chords when they are written again. One undo step. */
    static Moved transpose(te::Edit& edit, ProjectController& project, te::AudioTrack* only, int semitones);
};

} // namespace kantus
