#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>
#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;

/** The beat that people played to, heard in what they played. */
struct HeardTempo {
    double bpm = 120.0;
    int beatsPerBar = 4;
    double firstBarSeconds = 0.0;   ///< the first bar line, from the start of the audio
    double firstSoundSeconds = 0.0; ///< the silence before anything is played

    /** Every bar line, when the player wanders too far for one tempo. Empty for a steady one. */
    std::vector<double> barSeconds {};
};

/** Finds the beat of a recording or of a whole jam, on the processor so Magenta keeps the graphics
    card. Empty when it isn't steady. `several`: more than one plays, so it
    can't be a lone voice. Takes seconds: not for the message thread. */
std::optional<HeardTempo> findHeardTempo(const juce::AudioBuffer<float>& audio, double rate, int beatsPerBarHint, bool several,
                                         const std::function<bool()>& shouldStop = {});

/** True when the song already goes at this tempo, or at half or double of it. */
bool isTempoOf(double songBpm, const HeardTempo& tempo);

/** Gives the song this tempo and returns the first bar line at or after `earliest` seconds that has
    room for `pickup` seconds before it. A song with nothing in it gets its beats in a bar too. The
    caller owns the undo step. Empty when the tempo is out of range. */
std::optional<double> giveSongTempo(te::Edit& edit, const HeardTempo& tempo, double startBeat, double pickup, bool songIsEmpty);

/** Gives the song the tempo of its only recording, and puts the recording's first bar on a bar line.
    When the player wandered, the song does too, bar by bar.
    Silence before the playing goes off its front, where it can be pulled out again. One undo step. */
bool fitSongToRecording(te::WaveAudioClip& recording, const HeardTempo& tempo);

} // namespace kantus
