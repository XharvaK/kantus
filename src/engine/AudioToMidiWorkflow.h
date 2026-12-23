#pragma once

#include "engine/AudioToMidiEngine.h"
#include "engine/BandBuilder.h"
#include "engine/KomitesPresets.h"
#include "engine/RenderThreading.h"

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
    /** Adapt the project tempo (and meter) to the take, and move it so that its first downbeat
        lands on a bar line. An empty song has that tempo from its start. Off: the take keeps its
        timing on the project's own tempo, which is right when the project already has a tempo. */
    bool applyTempo = false;
    bool rubatoTempoMap = false;
    bool applyChords = false;
    bool buildBackingBand = false;
    juce::String bandFeel; // when set, each player's style is preset prompt + ", " + bandFeel
    juce::String bandGenre = "pop"; // kept for the audio.toMidi command's option; no longer used
    juce::StringArray bandInstruments; // pick names (drums, bass, drums+bass, keys, guitar); empty defaults to drums, bass
    juce::String targetTrackId;
    juce::String overrideChordProgression; // optional pipe-delimited chords e.g. "C | Am | F | G"
    bool asyncInstrumentLoad = true;
    /** The notes play in place of the recording: their new track stands under it, and the recording
        is muted. */
    bool notesReplaceRecording = false;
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
    double firstDownbeatProjectBeat = 0.0; // project beat the take's first downbeat lands on
    juce::StringArray bandTrackIds;
    juce::String summary;

    juce::var toVar() const;
};

class AudioToMidiWorkflow final
{
public:
    AudioToMidiWorkflow() = delete;

    /** What reading a region needs to know of it. A worker takes this along from the message thread, as
        the region may be deleted while it is read. */
    struct Region {
        te::TimeRange range;
        RenderTracks track;
        juce::File file;         ///< the recording; none where the track has to be played
        double offsetSeconds = 0.0;
        double speed = 1.0;
        juce::String problem;    ///< why it can't be read
    };
    /** `play`: through the instrument and the effects of its track. Notes always are. Message thread. */
    static Region describe(te::Clip& clip, bool play = false);
    /** Any thread. */
    static bool read(te::Edit& edit, const Region& region, juce::AudioBuffer<float>& outBuffer, double& outSampleRate,
                     juce::String& error, const std::function<bool()>& shouldAbort = {});

    /** Plays the track of any region, notes too, through its instrument and effects while the region lasts. */
    static bool renderClipAudio(te::Edit& edit,
                                te::Clip& clip,
                                juce::AudioBuffer<float>& outBuffer,
                                double& outSampleRate,
                                juce::String& error,
                                const std::function<bool()>& shouldAbort = {});

    /** Reads the active region audio slice directly from disk (with offline render fallback). */
    static bool extractClipAudio(te::Edit& edit,
                                 te::WaveAudioClip& clip,
                                 juce::AudioBuffer<float>& outBuffer,
                                 double& outSampleRate,
                                 juce::String& error,
                                 const std::function<bool()>& shouldAbort = {});

    /** Where the take's first bar starts, in beats of its own grid. */
    static double firstBarBeat(const AudioToMidiResult& result);

    /** The heard chords, bar by bar from the first downbeat: "C | C | Am | F G". */
    static juce::String formatChordStrip(const AudioToMidiResult& result);

    /** Parses pipe-delimited bar chords such as "C | Am | F | G" (or space-separated within a bar). */
    static std::vector<DetectedChord> parseChordStripOverride(const juce::String& text,
                                                              double beatsPerBar,
                                                              double totalQuarterBeats);

    /** Gives a new track the sound for its transcription: a Rhodes for voice and chords, a P-Bass
        for bass, an acoustic kit for drums and beatbox. Replaces the track's plugin chain, so it
        is for tracks the transcription just made, never for a track the user already set up. */
    static void giveTranscriptionSound(AudioSession& session,
                                       te::AudioTrack& track,
                                       AudioToMidiMode mode,
                                       bool asyncInstrumentLoad);

    /** Applies transcribed MIDI, tempo/meter map, global Chord Track, and optional Komites
        backing band into the Edit inside a single undoable transaction. */
    static AudioToMidiApplyReceipt applyToEdit(AudioSession& session,
                                               te::WaveAudioClip* sourceClip,
                                               const AudioToMidiResult& result,
                                               const AudioToMidiApplyOptions& options);
};

} // namespace kantus
