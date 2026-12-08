#pragma once

#include <juce_core/juce_core.h>

#include <utility>
#include <vector>

namespace kantus {

/** One chord of a phrase's own harmonic frame, in quarter beats from the phrase start. */
struct PhraseChord
{
    double beat = 0.0;
    int rootPc = 0;
    juce::String quality;
};

/** One played event of a phrase. gridBeat and offsetMs are the source's own grid and its played
    deviation at sourceBpm, so the phrase replays exactly as it was recorded, then rides the song. */
struct PhraseEvent
{
    double gridBeat = 0.0, offsetMs = 0.0, durBeats = 0.25;
    int velocity = 100, midi = 60;
    juce::String role;      // bass: root third fifth seventh octave other approach_chroma approach_diatonic
    int chordIndex = -1;    // bass: which of the phrase's chords the note was played against
    bool leftHand = false;  // keys: hand is LH
    int group = -1;         // keys and guitar: notes struck together share it
    int string = -1, fret = -1;  // guitar: 0 is the low E
    int accent = -1;        // Lucerne: 0..4, else absent
};

/** One phrase of the bank: a real recorded performance, in its own meter and tempo. */
struct Phrase
{
    juce::String id, role, genre, kind, tier, source;
    int bars = 4;
    double sourceBpm = 120.0, swingRatio = -1.0 /* null */, energy = 0.5, complexity = 0.5;
    std::vector<PhraseChord> chords;
    std::vector<PhraseEvent> events;
    std::vector<std::pair<double, int>> cc64;

    /** True when the first onset of the phrase carries the metric weight of a groove start. */
    bool isGroove() const noexcept { return kind == "groove"; }
    bool isFill() const noexcept { return kind == "fill"; }
};

/**
    The local phrase bank: real phrases from real players, one JSON file per genre and role.

    Files are named <genre>_<role>.json in the bank directory and hold
    {"genre": ..., "role": ..., "phrases": [ ... ]}. Loading is read only and never fails hard:
    a malformed file is skipped so one bad file cannot empty the bank.

    Phrases with "holdout": true, a meter other than 4/4 and phrases with no events are skipped.
    Each list is sorted by energy, then id, so planning reads a stable order.
*/
class PhraseBank
{
public:
    /** Loads defaultRoot() once. Never touches the real bank during tests. */
    static const PhraseBank& shared();

    /** KANTUS_PHRASEBANK when set, else <Documents>/Kantus/Phrasebank/bank/. */
    static juce::File defaultRoot();

    static const juce::StringArray& genres();
    static juce::String displayName (const juce::String& genre);

    /** "played/<role>/<genre>" -> true and the two parts. */
    static bool parseStyleId (const juce::String& styleId, juce::String& role, juce::String& genre);
    static juce::String styleId (const juce::String& role, const juce::String& genre);

    /** Reads every <genre>_<role>.json in bankDir. Returns true if any phrase was loaded. */
    bool loadFromDirectory (const juce::File& bankDir);

    /** Reads one bank file's text. Returns false when the JSON does not parse. */
    bool addFromJson (const juce::String& jsonText);

    /** The sorted phrases of one genre and role, empty when the bank has none. */
    const std::vector<Phrase>& phrases (const juce::String& genre, const juce::String& role) const;

    /** At least one groove for the genre and role. */
    bool has (const juce::String& genre, const juce::String& role) const;

    /** [{"genre": id, "name": display, "count": n}] for one role, for the style catalogue. */
    juce::var describeCatalog (const juce::String& role) const;

private:
    struct Entry
    {
        juce::String genre, role;
        std::vector<Phrase> phrases;
    };

    bool addText (const juce::String& jsonText, const juce::String& fallbackGenre,
                  const juce::String& fallbackRole);
    void addPhrase (Phrase phrase);
    static void sortPhrases (std::vector<Phrase>& list);

    std::vector<Entry> entries;
};

} // namespace kantus
