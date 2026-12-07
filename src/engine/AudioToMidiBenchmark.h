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
};

class AudioToMidiBenchmark final
{
public:
    AudioToMidiBenchmark() = delete;

    /** Reads a note CSV with rows "onset_seconds, pitch_hz, duration_seconds" (the Vocadito
        layout). Commas, tabs or spaces separate fields; rows that do not parse are skipped. */
    static std::vector<ReferenceNote> loadReferenceNotes(const juce::File& csv);

    static NoteScore scoreNotes(const std::vector<ReferenceNote>& reference,
                                const std::vector<TranscribedNote>& estimated,
                                double onsetToleranceSeconds = 0.05,
                                double pitchToleranceCents = 50.0);

    /** The annotation for a take: a CSV under `searchRoot` named "<stem>_notes*.csv" (A1 first). */
    static juce::File findReferenceFor(const juce::File& wav, const juce::File& searchRoot);

    /** Kantus.exe --audio-to-midi <wav|folder> [--mode voice|bass|chords|drums|auto] [--ref notes.csv]
        [--sensitivity 0-100] [--split 0-100] [--sweep] [--notes] [--out report.csv]
        Transcribes each take, scores it against its annotation when one exists, and prints a report. */
    static int runCommand(const juce::StringArray& args, const std::function<void(const juce::String&)>& log);
};

} // namespace kantus
