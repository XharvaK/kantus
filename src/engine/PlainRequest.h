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
    };
    struct Section {
        int id = 0;
        juce::String name;
        double startBeat = 0.0;
        double endBeat = 0.0;
    };
    struct Sound {
        juce::String id, name;
    };

    std::vector<Track> tracks;
    std::vector<Section> sections;
    juce::String selectedTrackId;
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
    double beatsPerBar = 4.0;
    bool metronomeOn = false;
    bool cycleOn = false;
    std::function<double(int bar)> beatForBar;
    std::function<int(double beat)> barForBeat;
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

    static std::optional<PlainRequest> understand(const juce::String& words, const SongFacts& facts);
    /** Runs the steps as one entry in the undo history. Returns what went wrong, or nothing. */
    juce::String run(AudioSession& session, const std::function<bool(const juce::String& menuCommand)>& runMenuCommand) const;

    /** Sentences to show someone who asks what can be said. */
    static juce::StringArray examples();
};

} // namespace kantus
