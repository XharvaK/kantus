#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    Per-region parameters, the model behind Logic's Region inspector.

    Audio regions expose gain, fades, transpose and looping. MIDI regions expose
    looping and read-only timing. Every setter opens one named undo transaction
    and writes into the clip state, so a value survives save and reload.

    Regions are called clips in the engine; the UI and these names use Logic's
    region vocabulary.
*/
class RegionController final {
public:
    struct Info {
        juce::String name;
        juce::String trackName;
        bool isMidi = false;
        bool canGain = false;
        bool canFade = false;
        bool canTranspose = false;
        bool canLoop = false;
        bool loopEnabled = false;
        double startBeat = 0.0;
        double lengthBeats = 0.0;
        float gainDb = 0.0f;
        double fadeInSeconds = 0.0;
        double fadeOutSeconds = 0.0;
        int transposeSemitones = 0;
    };

    struct Result {
        bool ok = false;
        juce::String errorCode;
        juce::String message;

        static Result success(const juce::String& text = {});
        static Result failure(const juce::String& code, const juce::String& text);
    };

    static constexpr float minGainDb = -24.0f;
    static constexpr float maxGainDb = 24.0f;
    static constexpr int maxTransposeSemitones = 24;

    RegionController() = delete;

    static Info read(const te::Clip& clip);

    /** Sets the region gain in dB. Audio regions only. One undo step for the whole selection. */
    static Result setGainDb(te::Clip& clip, float db);
    static Result setGainDb(const std::vector<te::Clip*>& clips, float db,
                            bool startTransaction = true);

    /** Sets both fade lengths in seconds. Values are clamped so they never overlap. */
    static Result setFades(te::Clip& clip, double fadeInSeconds, double fadeOutSeconds);
    static Result setFades(const std::vector<te::Clip*>& clips,
                           double fadeInSeconds,
                           double fadeOutSeconds,
                           bool startTransaction = true);

    /** Sets the region transpose in semitones. Audio regions only. */
    static Result setTranspose(te::Clip& clip, int semitones);
    static Result setTranspose(const std::vector<te::Clip*>& clips, int semitones);

    /** Turns region looping on or off, keeping the current content as one loop. */
    static Result setLoop(te::Clip& clip, bool enabled);
    static Result setLoop(const std::vector<te::Clip*>& clips, bool enabled);

    /** Renames the region. An empty name restores the clip's default name. */
    static Result rename(te::Clip& clip, const juce::String& name);

    static juce::var toJson(const te::Clip& clip);
};

} // namespace kantus
