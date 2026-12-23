#pragma once

#include <juce_core/juce_core.h>

#include <cstdint>
#include <map>
#include <vector>

namespace tracktion {
inline namespace engine {
class Edit;
}
}

namespace kantus {

class ProjectController;

/**
    A song as far as its changes can be told in words: tracks, regions, takes, tempo, sections,
    chords and the mix. Taken before and after a step, two of them say what the step did.
*/
struct SongPicture {
    /** At least a third of the notes start together with two others, give or take a strum. */
    static bool playsChords(const tracktion::engine::MidiList& notes);

    struct Effect {
        juce::String name;
        bool instrument = false;
        std::int64_t state = 0;
    };

    struct Track {
        juce::String name;
        int order = 0;
        bool player = false; ///< a Magenta player
        juce::String role;   ///< what a player plays: "bass", "drums", "bass+drums", ...
        bool armed = false;
        float volumeDb = 0.0f;
        float pan = 0.0f;
        bool muted = false;
        bool soloed = false;
        juce::String playsWhat;          ///< a player's own description
        std::int64_t playerSettings = 0; ///< everything else about how a player plays
        std::map<juce::String, Effect> effects;
        std::int64_t sends = 0;
        std::int64_t automation = 0;
    };

    /** A region, or a take folder, which the timeline draws as one. */
    struct Region {
        juce::String trackId;
        juce::String name;
        double startBeat = 0.0;
        double endBeat = 0.0;
        bool notes = false;
        bool chords = false;    ///< notes that often sound three or more at once
        bool recording = false; ///< audio that is not a Magenta player's
        int takes = 0;
        std::int64_t content = 0;
    };

    struct Mark {
        double beat = 0.0;
        double endBeat = 0.0;
        juce::String text;
        bool operator==(const Mark& other) const;
    };

    std::map<juce::String, Track> tracks;
    std::map<juce::String, Region> regions;
    std::vector<Mark> tempos;
    std::vector<Mark> signatures;
    std::vector<Mark> sections;
    /** What leads into a section, by the section's id. */
    struct LeadIn {
        juce::String section, words; ///< "Chorus", "Snare roll over 2 bars"
        double startBeat = 0.0, endBeat = 0.0;
    };
    std::map<int, LeadIn> leadIns;
    std::vector<Mark> chords;
    float masterDb = 0.0f;

    static SongPicture take(tracktion::engine::Edit& edit, const ProjectController& controller);

    /** The key of a take folder in `regions`: a folder's own id is only unique on its track. */
    static juce::String folderKey(const juce::String& trackId, const juce::String& folderId)
    {
        return trackId + "/" + folderId;
    }
};

/** One thing that changed, in a musician's words. */
struct SongChange {
    enum class Kind { magenta, notes, audio, track, song, mix };

    Kind kind = Kind::song;
    juce::String text;       ///< "New notes on Piano"
    juce::String trackId;    ///< empty for the whole song
    juce::StringArray regionIds;
    double startBeat = 0.0;  ///< the bars it concerns; equal to endBeat when it has none
    double endBeat = 0.0;

    bool hasPlace() const noexcept { return endBeat > startBeat; }
};

/** What a region looks like after a change, for its mark in the timeline. */
enum class RegionMark { none, isNew, newTake, changed };

/**
    Collects what the steps of one request changed. It keeps the first state of everything a step
    touched, so what the owner does meanwhile to other things never counts, and a change that was
    taken back within the request disappears.
*/
class SongChangeLog {
public:
    /** One step went from `before` to `after`. */
    void add(const SongPicture& before, const SongPicture& after);
    bool isEmpty() const noexcept;

    /** What is different now, the parts first and the mix last. */
    std::vector<SongChange> describe(const SongPicture& now) const;
    std::map<juce::String, RegionMark> regionMarks(const SongPicture& now) const;
    /** True for a region that did not exist before these steps. */
    bool madeRegion(const juce::String& regionId) const;

private:
    // The first state of each touched thing. A second value of false: it did not exist.
    std::map<juce::String, std::pair<SongPicture::Track, bool>> tracks;
    std::map<juce::String, std::pair<SongPicture::Region, bool>> regions;
    SongPicture first;
    bool tempoTouched = false;
    bool signatureTouched = false;
    bool sectionsTouched = false;
    bool leadInsTouched = false;
    bool chordsTouched = false;
    bool masterTouched = false;
};

/** "Bars 21 to 28", "Bar 28", or empty for a change without a place. */
juce::String barsFor(const tracktion::engine::Edit& edit, double startBeat, double endBeat);

} // namespace kantus
