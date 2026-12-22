#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <optional>

namespace kantus {

namespace te = tracktion;

struct PatternRenderOptions {
    bool clearExisting = true;
    int transpose = 0;
};

/**
    A step pattern region: 16 rows of up to 64 steps, stored on a te::MidiClip.

    Every step carries velocity, gate, probability, ratchet and repeat. Every row
    carries its own length in steps and its own rate, so rows can run polyrhythms
    inside one clip. The rendered notes are written on the message thread, never on
    the audio thread. Probability is resolved deterministically from the row and step
    index so a render is repeatable; the musical distribution is UNVERIFIED.
*/
class PatternRegion final {
public:
    static constexpr int kRowCount = 16;
    static constexpr int kStepCount = 64;
    static constexpr int kMinVelocity = 1;
    static constexpr int kMaxVelocity = 127;
    static constexpr int kUnusedRow = -1;
    static constexpr int kUsualNote = -2;

    struct Step {
        bool enabled = false;
        int velocity = 100;
        /** Note length as a fraction of one step, before the ratchet split. */
        float gate = 0.5f;
        /** 0 to 100; 100 always plays. */
        int probability = 100;
        /** Hit count inside one step, 1 to 8. */
        int ratchet = 1;
        /** Extra repeats of the step after its first hit, 0 to 8. */
        int repeat = 0;
        bool operator==(const Step&) const = default;
    };

    struct Row {
        /** Steps this row plays before its cycle repeats, 1 to 64. */
        int length = 16;
        /** One of 1/4, 1/8, 1/16, 1/32. */
        juce::String rate = "1/16";
        /** The MIDI note of the row, kUnusedRow for a row that is not there, or kUsualNote. */
        int note = kUsualNote;
        std::array<Step, kStepCount> steps {};
        bool operator==(const Row&) const = default;
    };

    struct Pattern {
        std::array<Row, kRowCount> rows {};
        bool operator==(const Pattern&) const = default;
    };

    // Defined at namespace scope so GCC accepts it as a default argument below.
    using RenderOptions = PatternRenderOptions;

    /** The clip state tag that marks a pattern region. */
    static const juce::Identifier& tagProperty();
    /** ValueTree type of the stored pattern. */
    static const juce::Identifier& nodeType();
    static const juce::Identifier& rowType();
    static const juce::Identifier& stepType();

    static bool isValidRate(const juce::String& rate);
    static double stepBeatsForRate(const juce::String& rate);
    /** The MIDI note a row plays by default; row 0 is 60. */
    static int defaultNoteForRow(int row);

    static Pattern defaultPattern();
    /** Clamps every field into its documented range and replaces an unknown rate. */
    static Pattern normalised(const Pattern& pattern);

    static juce::ValueTree toValueTree(const Pattern& pattern);
    static Pattern fromValueTree(const juce::ValueTree& tree);

    static bool isPatternClip(const te::Clip& clip);
    static std::optional<Pattern> patternOf(const te::Clip& clip);
    static bool store(te::MidiClip& clip, const Pattern& pattern,
                      juce::UndoManager* undoManager = nullptr);
    /** Stores the pattern and writes its notes into the region, as one undo step with this name. */
    static bool write(te::MidiClip& clip, const Pattern& pattern, const juce::String& undoName);
    /**
        Writes the notes again after the region got longer or shorter, inside the current undo step.
        A region whose notes were changed by hand since keeps them.
    */
    static void lengthChanged(te::Clip& clip, double lengthBeatsBefore);

    /**
        Creates a tagged pattern clip, stores the pattern and renders its notes into
        the clip on the calling (message) thread. Returns null on a bad track or range.
    */
    static te::MidiClip* createClip(te::Edit& edit, te::AudioTrack& track,
                                    double startBeat, double lengthBeats,
                                    const juce::String& name, const Pattern& pattern,
                                    juce::String* error = nullptr);

    /** Renders the pattern into a MidiList, relative to beat 0 of the clip. Returns the note count. */
    static int renderToMidi(te::MidiList& list, const Pattern& pattern,
                            double clipLengthBeats, const RenderOptions& options = {},
                            juce::UndoManager* undoManager = nullptr);
};

} // namespace kantus
