#pragma once

#include "engine/DrummerGenerator.h"

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

namespace kantus {

namespace te = tracktion;

/** Region backed drum player. Notes are baked into an ordinary MIDI clip, so the
    piano roll, undo, copy and agents all see real notes. The PLAYER child stores
    the recipe so the region can regenerate after a parameter change.
*/
class PlayerController final {
public:
    struct Settings {
        DrummerRequest request;
        int bars = 4;
        juce::String name = "Drummer";
        juce::String drumMap = "gm";
        bool fillLock = false;
        bool swingLock = false;
    };

    PlayerController() = delete;

    static bool isPlayerRegion(const te::MidiClip& clip);
    static juce::String playerType(const te::MidiClip& clip);
    static Settings getSettings(const te::MidiClip& clip);
    static juce::var settingsToVar(const Settings&);
    static Settings settingsFromVar(const juce::var&);

    static te::MidiClip* insertDrummerRegion(te::AudioTrack& track,
                                             double startBeat,
                                             int bars,
                                             const Settings& settings);

    static int insertDrummerRegionsPerMarker(te::Edit& edit,
                                             te::AudioTrack& track,
                                             const Settings& settings);

    static bool regenerate(te::MidiClip& clip,
                           const juce::String& label = "Regenerate Drummer",
                           bool beginTransaction = true);

    static bool setParameter(te::MidiClip& clip, const juce::String& name, const juce::var& value);

    /** Removes the PLAYER block and keeps every baked note. */
    static bool convertToMidi(te::MidiClip& clip);

    static juce::var describeCommands();
    static juce::var toJson(const te::MidiClip& clip);
};

} // namespace kantus
