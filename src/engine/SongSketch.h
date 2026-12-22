#pragma once

#include "engine/AudioToMidiEngine.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/PartWriter.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {

class AudioSession;
namespace te = tracktion;

struct SketchSection
{
    juce::String name;
    int startBar = 0;
    int bars = 0;
};

struct SketchApplyOptions
{
    AudioToMidiApplyOptions apply;
    std::vector<SketchSection> sections;
    bool writeSections = true;
    /** The recording is heard and the notes are silent. Off, for a beat: the kit plays it and the
        recording is silent. */
    bool muteMelody = true;
    bool replaceStarterDemo = true;
    juce::String undoLabel = "Song from a Hum";
};

struct SketchApplyReceipt
{
    AudioToMidiApplyReceipt apply;
    int sectionsWritten = 0;
    double firstSectionBeat = 0.0;
    /** Who writes a part now, and where; nobody when there is no band or Magenta is off. */
    komites::PartWriter::Band writing;
    bool ok = false;
    juce::String error;
};

/** Song Sketch engine: trims a hum, shapes its tempo and sections, and applies them in one
    undo step. Every function is stateless. */
class SongSketch final
{
public:
    SongSketch() = delete;

    /** The audible part of a buffer in seconds, with small pads around it. */
    static juce::Range<double> findSoundRange(const juce::AudioBuffer<float>& audio, double sampleRate);

    /** Trims a clip to the sound range, keeping its audio where it was on the timeline. */
    static bool trimClipToSound(te::WaveAudioClip& clip, juce::Range<double> soundInClip);

    /** The seconds of silence trimClipToSound cut off the clip's start. */
    static double getSilenceCut(const te::Clip& clip);

    /** True when the edit holds only the starter demo (and ignoreClip), no players and no sections. */
    static bool isBlankForSketch(const te::Edit& edit, te::EditItemID ignoreClip = {});

    /** Doubles or halves the tempo and beat grid of one voice or a beat and refinalises it. */
    static AudioToMidiResult withTempoFactor(const AudioToMidiResult& base,
                                             double factor,
                                             const AudioToMidiOptions& options);

    /** Moves the first downbeat by beats along the beat grid and refinalises the result. */
    static AudioToMidiResult withDownbeatShift(const AudioToMidiResult& base,
                                               int beats,
                                               const AudioToMidiOptions& options);

    /** Proposes an arrangement (Intro, Verse, Chorus, Bridge, Outro) from notes and chords. */
    static std::vector<SketchSection> proposeSections(const AudioToMidiResult& result);

    /** Applies the sketch in one undoable transaction: starter demo removal, tempo, chords,
        melody, sections and the live band. */
    static SketchApplyReceipt applySongSketch(AudioSession& session,
                                              te::WaveAudioClip& clip,
                                              const AudioToMidiResult& result,
                                              const SketchApplyOptions& options);

    /** Decodes Media Foundation audio (M4A, AAC) to a WAV in the session's imported audio folder.
        Other extensions return source unchanged. */
    static juce::File convertForImport(AudioSession& session,
                                       const juce::File& source,
                                       juce::String* error = nullptr);
};

} // namespace kantus
