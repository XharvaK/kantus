#pragma once

#include "engine/AudioToMidiEngine.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {

class AudioSession;
namespace te = tracktion;

struct AudioToMidiApplyOptions
{
    bool writeMidi = true;
    bool writePitchBends = true;
    /** 0 keeps the sung timing; 1 snaps note starts to the project's 1/16 grid. */
    double quantizeStrength = 0.0;
    /** Adapt the project tempo (and meter) to the take. Off: the take keeps its timing on the
        project's own tempo, which is right when the project already has a tempo. */
    bool applyTempo = false;
    bool rubatoTempoMap = false;
    bool applyChords = false;
    bool buildBackingBand = false;
    juce::String bandGenre = "pop";
    juce::StringArray bandInstruments; // empty defaults to drummer, bass, keys
    juce::String targetTrackId;
    juce::String overrideChordProgression; // optional pipe-delimited chords e.g. "C | Am | F | G"
    bool asyncInstrumentLoad = true;
    juce::String undoLabel;
};

struct AudioToMidiApplyReceipt
{
    bool ok = false;
    juce::String error;
    juce::String midiTrackId;
    juce::String midiClipId;
    int noteCount = 0;
    int pitchBendCount = 0;
    int tempoPointsWritten = 0;
    int chordsWritten = 0;
    juce::StringArray bandTrackIds;
    juce::StringArray bandClipIds;
    juce::String summary;

    juce::var toVar() const;
};

class AudioToMidiWorkflow final
{
public:
    AudioToMidiWorkflow() = delete;

    /** Reads the active region audio slice directly from disk (with offline render fallback). */
    static bool extractClipAudio(te::Edit& edit,
                                 te::WaveAudioClip& clip,
                                 juce::AudioBuffer<float>& outBuffer,
                                 double& outSampleRate,
                                 juce::String& error);

    /** Parses pipe-delimited bar chords such as "C | Am | F | G" (or space-separated within a bar). */
    static std::vector<DetectedChord> parseChordStripOverride(const juce::String& text,
                                                              double beatsPerBar,
                                                              double totalQuarterBeats);

    /** Applies transcribed MIDI, tempo/meter map, global Chord Track, and optional Komites
        backing band into the Edit inside a single undoable transaction. */
    static AudioToMidiApplyReceipt applyToEdit(AudioSession& session,
                                               te::WaveAudioClip* sourceClip,
                                               const AudioToMidiResult& result,
                                               const AudioToMidiApplyOptions& options);

    /** Resolves a verified style ID for the given player type and genre keyword. */
    static juce::String resolveBandStyleForGenre(const juce::String& playerType,
                                                 const juce::String& genre);
};

} // namespace kantus
