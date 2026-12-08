#pragma once

#include "engine/AudioToMidiEngine.h"

#include <juce_core/juce_core.h>

#include <functional>
#include <vector>

namespace kantus {

/** One note of a hand annotation: onset and length in seconds, pitch as a (fractional) MIDI number. */
struct ReferenceNote
{
    double onsetSeconds = 0.0;
    double durationSeconds = 0.0;
    double midi = 60.0;
};

/** Note-level accuracy in the mir_eval style: a transcribed note matches a reference note when its
    onset is within the onset tolerance and its pitch within the pitch tolerance; each note matches
    at most once. The offset-aware score also asks the end to land within 20% of the reference
    length (at least 50 ms). */
struct NoteScore
{
    int referenceCount = 0;
    int estimatedCount = 0;
    int matched = 0;
    int matchedWithOffset = 0;
    double precision = 0.0;
    double recall = 0.0;
    double f1 = 0.0;
    double f1WithOffset = 0.0;
    double meanOnsetErrorMs = 0.0;
    double meanSignedOnsetErrorMs = 0.0;
    int shortRefCount = 0;   // durationSeconds < 0.12
    int shortMatched = 0;
    double shortRecall = 0.0;
    int longRefCount = 0;    // durationSeconds >= 0.12
    int longMatched = 0;
    double longRecall = 0.0;
    int repeatRefCount = 0;  // same integer MIDI pitch with < 50 ms gap from previous note
    int repeatMatched = 0;
    double repeatRecall = 0.0;
};

/** A per-take fit of the labels to the take: onset' = scale * onset + shift, pitch + semis. For sets
    whose labels are the prompt melody rather than an annotation of the take (HumTrans): the hummer
    starts late, drifts in tempo or hums an octave away. Three numbers per take, voted from
    same-pitch note pairs, so the fit can't reshape the melody. */
struct LabelAlignment
{
    double scale = 1.0;
    double shiftSeconds = 0.0;
    int semis = 0;
    double looseRecall = 0.0; // recall at a 150 ms onset window after the fit
};

class AudioToMidiBenchmark final
{
public:
    AudioToMidiBenchmark() = delete;

    /** Reads a note annotation CSV ("onset, hz, duration" or header-tagged MIDI/offset columns)
        or Standard MIDI file (.mid / .midi). */
    static std::vector<ReferenceNote> loadReferenceNotes(const juce::File& csvOrMidi);

    static NoteScore scoreNotes(const std::vector<ReferenceNote>& reference,
                                const std::vector<TranscribedNote>& estimated,
                                double onsetToleranceSeconds = 0.05,
                                double pitchToleranceCents = 50.0);

    /** Fits the labels to a take (--align-labels): a shift within +-2 s, a scale within +-10 %
        and an octave either way, voted from same-pitch note pairs. */
    static LabelAlignment fitLabelAlignment(const std::vector<ReferenceNote>& reference,
                                            const std::vector<TranscribedNote>& estimated);
    static std::vector<ReferenceNote> applyAlignment(const std::vector<ReferenceNote>& reference,
                                                     const LabelAlignment& alignment);

    /** The primary annotation for a take (A1 first, or matching .csv / .mid). */
    static juce::File findReferenceFor(const juce::File& wav, const juce::File& searchRoot);

    /** All matching annotations for a take (e.g. A1 and A2 ordered by priority). */
    static std::vector<juce::File> findReferencesFor(const juce::File& wav, const juce::File& searchRoot);

    /** Kantus.exe --audio-to-midi <wav|folder> [--mode voice|bass|chords|drums|auto] [--ref notes.csv]
        [--sensitivity 0-100] [--split 0-100] [--sweep] [--notes] [--out report.csv]
        Transcribes each take, scores it against its annotation when one exists, and prints a report. */
    static int runCommand(const juce::StringArray& args, const std::function<void(const juce::String&)>& log);
};

} // namespace kantus
