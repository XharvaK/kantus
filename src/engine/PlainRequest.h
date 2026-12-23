#pragma once

#include <juce_core/juce_core.h>

#include <functional>
#include <optional>
#include <vector>

namespace kantus {

class AudioSession;

/** What a plain request needs to know about the song. */
struct SongFacts {
    struct Track {
        juce::String id, name;
        bool player = false;
        bool muted = false;
        bool soloed = false;
        float volumeDb = 0.0f;
        float pan = 0.0f;
        /** What it plays, such as "Drums": people say that when the track is called "Acoustic Kit". */
        juce::String plays;
        /** For each section: whether the track has anything there, whether that sounds, and for a
            Magenta player whether it rests and its energy (0 to 2). In the order of the sections. */
        struct InSection {
            bool hasMusic = false;
            bool sounds = false;
            bool rests = false;
            int energy = 1;
        };
        std::vector<InSection> inSections;
        /** A Magenta player that plays live, not its takes. */
        bool live = false;
        /** The volume moves along the song, so the fader alone doesn't say how loud it is. */
        bool volumeDrawn = false;
        float trimDb = 0.0f;
        /** The effects it has, by their xml type names, and whether some of it goes to a bus. */
        juce::StringArray effects;
        bool hasSends = false;
        bool hasNotes = false; ///< in regions, so they can move to the grid
        bool hasAudio = false; ///< recordings, in regions or takes
        bool takesNotes = false; ///< an instrument track, so a sound from the library fits
        bool hasTakes = false; ///< they stay as they were played when the song changes its key
        juce::String notesRegionId; ///< the region with notes at the playhead, or the first one
        /** Where its first music starts and its last ends. */
        double startBeat = 0.0;
        double endBeat = 0.0;
        /** What a Magenta player is told to play, in words. */
        juce::String style;
    };
    struct Section {
        int id = 0;
        juce::String name;
        double startBeat = 0.0;
        double endBeat = 0.0;
        juce::StringArray leadIn {}; ///< what leads into it, by the names section.leadIn uses
    };
    struct Sound {
        juce::String id, name;
    };
    struct Chord {
        juce::String id, name;
        double startBeat = 0.0;
        double lengthBeats = 0.0;
    };

    std::vector<Track> tracks;
    std::vector<Section> sections;
    juce::String selectedTrackId;
    struct Region {
        juce::String id;
        double startBeat = 0.0;
    };
    std::optional<std::vector<Region>> selectedRegions; ///< empty when nobody looked
    bool takesSelected = false;
    /** At the playhead, as the display shows it: which of the song's tempos, and the bar where it starts. */
    double tempo = 120.0;
    int tempoIndex = 0;
    int tempoFromBar = 1;
    double playheadBeat = 0.0;
    /** Of the cycle, while it is on. */
    double cycleStartBeat = 0.0;
    double cycleEndBeat = 0.0;
    /** Where the next chord goes: after the last one. */
    double nextChordBeat = 0.0;
    /** The chords that end there without a gap, from the start of their section or of the row. */
    double chordRowBeat = 0.0;
    /** The end of the last region or take. */
    double musicEndBeat = 0.0;
    std::function<bool(double startBeat, double endBeat)> hasMusic;
    double beatsPerBar = 4.0;
    bool metronomeOn = false;
    bool countInOn = false;
    bool cycleOn = false;
    double masterTrimDb = 0.0;
    double masterVolumeDb = 0.0; ///< the fader of the Stereo Out
    struct Bus {
        juce::String name;
        int number = 0;
    };
    std::vector<Bus> buses;
    bool lowLatencyOn = false;
    bool hasMixA = false, hasMixB = false; ///< saved mixes
    bool songFades = false; ///< the volume of the Stereo Out moves along the song
    std::vector<Chord> chords; ///< in their order in time
    /** The key the chords are in, from C as 0. Below zero without chords. */
    int keyRoot = -1;
    bool keyIsMinor = false;
    /** Magenta is set up, so a player can write a part that isn't there. */
    bool magentaWrites = false;
    std::function<double(int bar)> beatForBar;
    std::function<int(double beat)> barForBeat;
    std::function<double(double beat)> secondsForBeat;
    /** The library sound that fits the words best, if one does. */
    std::function<std::optional<Sound>(const juce::String& words)> findSound;

    static SongFacts of(AudioSession& session, const juce::String& selectedTrackId);
};

/**
    A request short and clear enough for Kantus itself, such as "tempo 92", "drums a bit quieter",
    "loop bars 5 to 8", "add reverb to the vocals" or "make me a chill beat".

    It reads the whole sentence or nothing: when a word is left over, the request is not plain and
    belongs to Auris. The steps are the same commands Auris uses, so every one can be undone.
*/
struct PlainRequest {
    struct Step {
        /** A command of the CommandService, or of the CommandRegistry when `isMenuCommand`. In
            `args`, the text "$new" stands for the track or section that a step before made. */
        juce::String id;
        /** Of a menu command the track it is for, "trackId", or several, "trackIds", and what they
            should sound like, "as". */
        juce::var args;
        bool isMenuCommand = false;
    };

    juce::String says; ///< on the row, before: "Set the tempo to 92"
    juce::String done; ///< afterwards: "The tempo is 92." Empty when the window shows it anyway.
    juce::String undoName;
    std::vector<Step> steps;
    bool usesMagenta = false;
    /** Only a description, such as "chill beat". It may just as well be the name of something. */
    bool isGuess = false;
    /** Kantus knows what was meant, but the song is like that already: `says` tells so. */
    bool nothingToDo = false;
    /** Then the words name something the song doesn't have. Auris may still know what was meant. */
    bool aurisMayKnow = false;
    /** It takes music away. Spoken words may be misheard, so they only show it; Enter does it. */
    bool asksFirst = false;

    static std::optional<PlainRequest> understand(const juce::String& words, const SongFacts& facts);
    /** Runs the steps as one entry in the undo history. Returns what went wrong, or nothing. */
    juce::String run(AudioSession& session, const std::function<bool(const juce::String& menuCommand, const juce::var& args)>& runMenuCommand) const;

    /** Sentences that work in this song, for someone who has typed nothing yet. The most useful two
        come first; the others take turns. */
    static juce::StringArray examplesFor(const SongFacts& facts, int howMany = 5, int turn = 0);
};

} // namespace kantus
