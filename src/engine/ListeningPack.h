#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace kantus {

namespace te = tracktion;

struct PlayerPatchResult;

/**
    The W1-5 listening pack: the eight songs of spec 38 section 2, built as Edits with markers,
    chords, tempo and meter maps and one player lane per player, then rendered to WAV and MIDI
    for Doc's ten minute ear check (file 47).

    Bars are 1-based and inclusive. barStartBeats returns quarter beats, so a 7/8 bar is 3.5 and a 6/8 bar
    is 3. Tempo, meter, markers, chords and region starts are edit beats (engine beats), converted through
    PlayerBeatMap. A bar is numerator engine beats long, so every bar starts on a whole engine beat.
*/
class ListeningPack final {
public:
    struct MeterSpan {
        int fromBar = 1;
        int toBar = 1;
        int numerator = 4;
        int denominator = 4;
        juce::String groups;             // additive groups, text only, for example "2+2+3"
    };

    struct TempoSpan {
        int fromBar = 1;
        double bpm = 120.0;              // quarter note BPM, the engine's tempo
    };

    struct Section {
        juce::String name;
        int bars = 4;
        juce::StringArray chords;        // one chord per bar, cycled through the section
    };

    struct PlayerSpan {
        int fromBar = 1;
        int toBar = 1;
        juce::String style;              // the engine style id that plays
        juce::String nominal;            // the style the table names; differs from style for NEW styles
        int lowNote = 0;                 // register from the table, 0 when the table gives none
        int highNote = 0;
        std::vector<std::pair<juce::String, double>> settings;   // extra numeric recipe keys
    };

    struct Player {
        juce::String type;               // drummer, bass, keys or synth
        juce::String persona;            // recorded in ratings.md only; empty when the table names none
        std::vector<PlayerSpan> spans;
    };

    struct Song {
        int number = 0;
        juce::String title;
        juce::String slug;
        juce::String genre;
        std::vector<TempoSpan> tempo;
        std::vector<MeterSpan> meter;
        std::vector<Section> sections;
        std::vector<Player> players;
        juce::StringArray limits;        // what the engine could not express, and what was done instead
    };

    struct LaneCoverage {
        juce::String label;              // for example "Drums pop (Mason)"
        int firstEmptyBar = 0;           // first bar with no sounding note and no band layout, 0 when none
        int barsChecked = 0;
        int layOutBars = 0;              // silent bars the band lays out on purpose (intro bar 1, breakdowns)
        juce::String source;             // what generated the lane's regions ("phrase-bank", "bass", ...)
    };

    static const std::vector<Song>& songs();
    static const std::vector<Song>& exemplaSongs();
    /** K3a blind A/B: five 32-bar songs, played (phrase bank) or sketch (report-57 styles). */
    static const std::vector<Song>& k3aSongs(bool played);
    static int totalBars(const Song& song);

    /** The quarter beat where each bar starts, totalBars + 1 entries (the last one is the song end). */
    static std::vector<double> barStartBeats(const Song& song);

    /** The "fallback: <new id> played by <existing id>" labels a song uses, one per NEW style span. */
    static juce::StringArray fallbackLabels(const Song& song);

    /** Builds one song as a fresh Edit on the engine, with no audio rendering. Null with error on failure.
        loadInstruments true (the render path) loads each lane's sound through SessionPlayerPatch, so the
        lanes play installed SFZ kits and pianos. False skips that step: the regions and notes are the same,
        but no real instrument is loaded, which is all the note checks need and keeps them quick.
        lanePatches, when given, receives what each lane loaded, in lane order (kind "skipped" when
        loadInstruments is false). */
    static std::unique_ptr<te::Edit> buildSong(te::Engine& engine, const Song& song,
                                               juce::String* error = nullptr, bool loadInstruments = true,
                                               std::vector<PlayerPatchResult>* lanePatches = nullptr);

    /** For every lane's bars, whether a note sounds in the bar (a note that starts earlier and is still
        sounding counts). Bars the band lays out on purpose are counted apart, not as empty. A null edit
        reports every bar empty. */
    static std::vector<LaneCoverage> coverage(te::Edit* edit, const Song& song);

    /** The player table of ratings.md for one song: a header, then one row per lane, each naming the
        sound that lane loaded ("sound: SFZ ...", "sound: built-in preset ..."). */
    static juce::String playerRatingsRows(const Song& song, const std::vector<PlayerPatchResult>& lanes);

    /** The plan of one song as JSON, written beside each WAV as <base>_plan.json: the bar map, form,
        chords, meters, tempos and the player lanes with their spans and their MIDI track index. */
    static juce::var planJson(const Song& song);

    /** Builds, renders and writes the eight songs, then ratings.md, into outDir. Returns 0 on success. */
    static int renderPack(te::Engine& engine, const juce::File& outDir, const juce::String& wave,
                          const juce::String& commit, const std::function<void(const juce::String&)>& log);
};

} // namespace kantus
