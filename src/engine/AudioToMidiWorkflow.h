#pragma once

#include "engine/AudioToMidiEngine.h"
#include "engine/KomitesPresets.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>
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
    juce::String bandGenre = "pop"; // kept for the audio.toMidi command's option; no longer used
    juce::StringArray bandInstruments; // pick names (drums, bass, drums+bass, keys, guitar); empty defaults to drums, bass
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
    /** Player tracks created beyond the free voices; they wait until armed or monitored. */
    juce::StringArray stagedTrackIds;
    juce::String summary;

    juce::var toVar() const;
};

/** One band member picked for Hum to Band: its pick id, role, preset and track name. */
struct BandPick
{
    juce::String id;      ///< "drums", "bass", "drums+bass", "keys" or "guitar"
    juce::String role;    ///< "drums", "bass", "bass+drums" or "other"
    const komites::KomitesPreset* preset = nullptr;
    juce::String trackName;
};

/** Maps requested instrument names to unique band picks, in play order. Empty means drums and bass. */
std::vector<BandPick> bandPicksForInstruments (const juce::StringArray& requested);

class AudioToMidiWorkflow final
{
public:
    AudioToMidiWorkflow() = delete;

    /** Reads the active region audio slice directly from disk (with offline render fallback). */
    static bool extractClipAudio(te::Edit& edit,
                                 te::WaveAudioClip& clip,
                                 juce::AudioBuffer<float>& outBuffer,
                                 double& outSampleRate,
                                 juce::String& error,
                                 const std::function<bool()>& shouldAbort = {});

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
};

} // namespace kantus
