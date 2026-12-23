#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {

namespace te = tracktion;

/** Chord track groundwork for the M3 Drummer and future session bass and keys players. */
class ChordController final {
public:
    struct ChordInfo {
        te::EditItemID clipId;
        double startBeat = 0.0;
        double lengthBeats = 4.0;
        juce::String name;
        bool heard = false; ///< Kantus heard it in the music, nobody wrote it
    };

    ChordController() = delete;

    static te::ChordTrack* ensureChordTrack(te::Edit& edit, bool beginTransaction = true);
    static bool hasChordTrack(const te::Edit& edit);

    static te::ChordClip* addChord(te::Edit& edit,
                                   const juce::String& name,
                                   double startBeat,
                                   double lengthBeats = 4.0,
                                   bool beginTransaction = true);

    static bool setChord(te::Edit& edit, te::EditItemID clipId, const juce::String& name, double lengthBeats = -1.0);
    static bool removeChord(te::Edit& edit, te::EditItemID clipId);
    static std::vector<ChordInfo> getChords(const te::Edit& edit);
    static juce::var toJson(const te::Edit& edit);

    /** Replaces every chord clip that overlaps the beat range with the given chords in one
        undo transaction. An empty chord list removes the range only. With keepOutside a chord that
        reaches into the range is cut at its edge instead of going altogether. */
    static bool replaceChordsInRange(te::Edit& edit,
                                     const std::vector<ChordInfo>& chords,
                                     double rangeStartBeat,
                                     double rangeEndBeat,
                                     const juce::String& transactionName = "Detect Chords",
                                     bool keepOutside = false);

    /** The last chords of the song that follow each other without a gap, from the start of the section
        they end in, as start and end beat. Both 0 without chords. */
    static std::pair<double, double> lastRow(const te::Edit& edit);

    /** Plays the chords between startBeat and endBeat again from atBeat on, over and over until
        untilBeat, over what is there. False when there are none. One undo step. */
    static bool repeatChords(te::Edit& edit, double startBeat, double endBeat, double atBeat, double untilBeat);

    /** Extracts chords from non-muted MIDI clips on `track` using MidiChordDetector and
        replaces overlapping Chord track clips in [startBeat, endBeat). When endBeat <= startBeat,
        spans all non-muted MIDI clips on `track`. Returns the number of chords written. */
    static int extractChordsFromTrack(te::Edit& edit,
                                      const te::AudioTrack& track,
                                      double startBeat = 0.0,
                                      double endBeat = -1.0,
                                      const juce::String& transactionName = "Extract Chords to Chord Track");
};

} // namespace kantus
