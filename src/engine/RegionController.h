#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <optional>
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
        // MIDI region parameters. Playback-only; the stored notes never change.
        bool canMidiParams = false;
        juce::String quantize = "Off";
        int quantizeStrength = 0;
        int velocityOffset = 0;
        int delayTicks = 0;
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
    static constexpr int maxMidiTransposeSemitones = 96;
    static constexpr int maxMidiVelocityOffset = 99;
    static constexpr int maxMidiDelayTicks = 1920;

    /** The Logic-style quantize choices the MIDI Region Inspector offers. */
    static juce::StringArray midiQuantizeChoices();

    /** Pure mappings between the inspector's note names and the engine's beat fractions. */
    static juce::String engineQuantizeTypeForName(const juce::String& name);
    static juce::String quantizeNameForEngineType(const juce::String& engineType);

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

    /** Sets the region transpose in semitones. Audio regions keep the audio transpose; MIDI
        regions store the playback-only transpose property (both undo in one step). */
    static Result setTranspose(te::Clip& clip, int semitones);
    static Result setTranspose(const std::vector<te::Clip*>& clips, int semitones);

    /** Sets non-destructive MIDI region parameters. Each optional argument that is present is
        applied to every selected MIDI region in one undo step. */
    static Result setMidiParams(const std::vector<te::Clip*>& clips,
                                std::optional<juce::String> quantize,
                                std::optional<int> quantizeStrength,
                                std::optional<int> velocity,
                                std::optional<int> delayTicks,
                                bool startTransaction = true);
    static Result setMidiParams(te::Clip& clip,
                                std::optional<juce::String> quantize,
                                std::optional<int> quantizeStrength,
                                std::optional<int> velocity,
                                std::optional<int> delayTicks,
                                bool startTransaction = true);

    /** Whether this region keeps its beats when the tempo changes, rather than its seconds. */
    static bool followsBeats(const te::Clip& clip);
    /** Puts a region somewhere else, sounding as it did: notes keep their beats, also past a tempo
        change, and recordings their seconds. Opens no undo step. */
    static void moveTo(te::Clip& clip, double startBeat);

    /** Turns region looping on or off. A loop runs until the next region of its track, or to the end
        of the song; off leaves one round. A message says when one of several had no room. */
    static Result setLoop(te::Clip& clip, bool enabled);
    static Result setLoop(const std::vector<te::Clip*>& clips, bool enabled);

    /** Renames the region. An empty name restores the clip's default name. */
    static Result rename(te::Clip& clip, const juce::String& name);

    static juce::var toJson(const te::Clip& clip);
};

} // namespace kantus
