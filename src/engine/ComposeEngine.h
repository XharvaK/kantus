#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;

/** One generated MIDI note, in beats relative to the clip start. */
struct ComposeNote {
    int pitch = 60;
    double startBeats = 0.0;
    double lengthBeats = 0.5;
    int velocity = 100;
    int channel = 1;
};

/** One baked automation point, normalised 0..1. */
struct ComposeShapePoint {
    double beat = 0.0;
    float value = 0.5f;
};

/**
    Deterministic, agent agnostic musical DSL.

    The engine is pure: every generator is a function of its request and its
    seed, with no edit, UI or clock access, so the same request always writes
    the same notes. CommandService resolves the timeline position and bakes the
    result into an ordinary MIDI clip in one undo step, which keeps the
    Tracktion Edit as the only authoritative model.

    Seed handling is split: each facet (timing, velocity, voicing, noise) draws
    from its own splitmix64 stream, so changing one does not reshuffle another.
*/
class ComposeEngine final {
public:
    enum class Scale {
        major,
        naturalMinor,
        dorian,
        mixolydian,
        harmonicMinor
    };

    struct Key {
        int rootPc = 0;
        Scale scale = Scale::major;

        /** The major key with the same notes, which says how they are written. */
        int majorKeynote() const noexcept;
        juce::String toString() const;
    };

    /** Split seed PRNG. Every stream gets its own independent sequence. */
    class Rng final {
    public:
        explicit Rng(juce::uint64 seedToUse) : state(seedToUse == 0 ? 0x9e3779b97f4a7c15ull : seedToUse) {}

        juce::uint64 nextU64() noexcept;
        /** Uniform in [0, 1). */
        double nextDouble() noexcept;
        /** Uniform in [-1, 1). */
        double nextBipolar() noexcept;
        /** Uniform integer in [0, limit). */
        int nextInt(int limit) noexcept;

    private:
        juce::uint64 state = 0;
    };

    static juce::uint64 splitSeed(juce::uint32 seed, juce::uint64 stream) noexcept;

    //==============================================================================
    // Keys and pitch material

    static juce::StringArray scaleNames();
    static juce::String scaleToString(Scale);
    static std::optional<Scale> scaleFromString(const juce::String&);
    /** Parses "C minor", "F# dorian", "Bb major" or "A harmonic minor". */
    static std::optional<Key> parseKey(const juce::String& text);
    /** "C", "C#", "Db", "Bb" to a pitch class, or -1. */
    static int noteNameToPitchClass(const juce::String& text);
    static juce::String pitchClassName(int pitchClass);
    /** MIDI note for a scale degree at an octave (C4 is octave 4, note 60). */
    static int pitchForDegree(const Key& key, int degree, int octave);

    //==============================================================================
    // Harmony

    struct Chord {
        int rootPc = 0;
        int bassPc = -1; // -1 means no slash bass
        juce::String symbol;
        std::vector<int> intervals { 0, 4, 7 };
        bool noChord = false; // "N.C.": the band rests, intervals is empty
    };

    /** Parses "Cm", "Eb", "G7", "Fmaj7", "Bbm7", "D/F#" and similar symbols. */
    static std::optional<Chord> parseChordSymbol(const juce::String& text);
    /** Parses "i", "VI", "III", "bVII", "V7", "iio", "Vsus4" in a key. */
    static std::optional<Chord> parseRomanNumeral(const juce::String& numeral, const Key& key);

    /** The inversion closest to the previous voicing inside [low, high]. */
    static std::vector<int> voiceChord(const Chord& chord,
                                       const std::vector<int>& previous,
                                       int low,
                                       int high);

    struct ProgressionRequest {
        Key key;
        juce::StringArray chords;
        double beatsPerChord = 4.0;
        juce::String voicing = "lead";  // lead, keys, triads, bass
        juce::String perform = "block"; // block, strum, arp
        double strumMs = 25.0;
        double bpm = 120.0;
        double humanize = 0.0;
        juce::uint32 seed = 1;
        int octave = 4;
    };
    static std::vector<ComposeNote> progression(const ProgressionRequest&);

    //==============================================================================
    // Drums

    static int drumPitchForName(const juce::String& instrument);
    static juce::StringArray drumInstrumentNames();

    struct DrumLine {
        int pitch = 36;
        juce::String grid;
    };

    struct DrumGridRequest {
        std::vector<DrumLine> lines;
        double stepBeats = 0.25;
        double swing = 0.0;
        double humanize = 0.0;
        double bpm = 120.0;
        juce::uint32 seed = 1;
    };
    static std::vector<ComposeNote> drumGrid(const DrumGridRequest&);
    static double drumGridLengthBeats(const DrumGridRequest&);

    struct EuclidRequest {
        int pulses = 5;
        int steps = 16;
        int rotation = 0;
        int pitch = 38;
        int velocity = 100;
        double stepBeats = 0.25;
        int channel = 10;
    };
    /** Bjorklund distribution: pulses spread as evenly as possible over steps. */
    static std::vector<bool> bjorklund(int pulses, int steps);
    static std::vector<ComposeNote> euclid(const EuclidRequest&);

    //==============================================================================
    // Sequencer

    struct SeqStep {
        int degree = 0;
        int octaveOffset = 0;
        bool tie = false;
        bool accent = false;
        bool slide = false;
        bool rest = false;
    };

    struct SeqRequest {
        Key key;
        juce::String pattern;
        int octave = 4;
        double stepBeats = 0.25;
        double gateBeats = 0.2;
        int velocity = 96;
        int channel = 1;
        double humanize = 0.0;
        double bpm = 120.0;
        juce::uint32 seed = 1;
    };
    static std::vector<SeqStep> parseSeqPattern(const juce::String& pattern);
    static std::vector<ComposeNote> seq(const SeqRequest&);

    //==============================================================================
    // Automation shapes

    enum class Shape {
        sine,
        triangle,
        rampUp,
        rampDown,
        perlin,
        step
    };

    static juce::StringArray shapeNames();
    static juce::String shapeToString(Shape);
    static std::optional<Shape> shapeFromString(const juce::String&);

    struct ShapeRequest {
        Shape shape = Shape::sine;
        double startBeat = 0.0;
        double endBeat = 16.0;
        double cycles = 2.0;
        float minValue = 0.0f;
        float maxValue = 1.0f;
        int points = 32;
        int steps = 8;
        juce::uint32 seed = 1;
    };
    static std::vector<ComposeShapePoint> automationShape(const ShapeRequest&);

    //==============================================================================
    // Recipes and baking

    static juce::String notesToCanonicalText(const std::vector<ComposeNote>&);
    static juce::String noteHash(const std::vector<ComposeNote>&);

    /** One generated clip, ready to bake. */
    struct GeneratedClip {
        juce::String kind;
        juce::String name;
        double lengthBeats = 0.0;
        std::vector<ComposeNote> notes;
        juce::var args;
        juce::String error;
    };

    /** Reads generation args from JSON and produces the clip content. */
    static GeneratedClip generate(const juce::String& kind, const juce::var& args);

    /** Replaces every note in the clip. Returns the note count. */
    static int applyNotes(te::MidiClip& clip,
                          const std::vector<ComposeNote>& notes,
                          juce::UndoManager* um);

    /** Creates and fills a MIDI clip, one transaction unless told otherwise. */
    static te::MidiClip* bakeClip(te::AudioTrack& track,
                                  double startBeat,
                                  double lengthBeats,
                                  const juce::String& name,
                                  const std::vector<ComposeNote>& notes,
                                  const juce::String& label,
                                  bool beginTransaction = true);

    //==============================================================================
    // Stored procedural clip recipes (KANTUS_COMPOSE_RECIPE on the MidiClip)

    struct RecipeInfo {
        bool hasRecipe = false;
        juce::String kind;
        juce::var args;
        juce::String noteHash;
        bool manualEdits = false;
    };

    static const juce::Identifier& recipeNode();
    static RecipeInfo getRecipe(const te::MidiClip& clip);
    static bool setRecipe(te::MidiClip& clip,
                          const juce::String& kind,
                          const juce::var& args,
                          const std::vector<ComposeNote>& notes,
                          juce::UndoManager* um);
    static bool detachRecipe(te::MidiClip& clip, juce::UndoManager* um);

    /** Regenerates the notes from the stored recipe, one transaction. */
    static bool regenerateFromRecipe(te::MidiClip& clip,
                                     const juce::String& label = "Regenerate Compose Clip");
    /** Merges a patch into the recipe and regenerates unless manual edits exist and force is false. */
    static bool updateRecipe(te::MidiClip& clip,
                             const juce::var& patch,
                             bool force,
                             juce::String& errorOut,
                             const juce::String& label = "Update Compose Recipe");
    /** The notes currently written in the clip, in generation order. */
    static std::vector<ComposeNote> notesFromClip(const te::MidiClip& clip);
};

} // namespace kantus
