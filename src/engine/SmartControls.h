#pragma once

#include "engine/AudioSession.h"

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <functional>
#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    One parameter mapped to a smart control macro.

    parameterId is an AutomatableParameter paramID. pluginId narrows the search to
    one plugin when two plugins expose the same parameter id; empty searches every
    plugin of the Edit and picks the first match.

    minNormalised and maxNormalised bound the mapped parameter in its own normalised
    0..1 range. curve shapes the macro travel between them: 0 bends toward the low
    end, 0.5 is linear and 1 bends toward the high end.
*/
struct SmartControlMapping {
    juce::String parameterId;
    juce::String pluginId;
    float minNormalised = 0.0f;
    float maxNormalised = 1.0f;
    float curve = 0.5f;
    bool enabled = true;
};

/**
    One of the eight macros of a track or summing stack. value is normalised 0..1.

    A macro without mappings is automatic: it turns what automatic_knobs gives its place, and its
    value is read from there.
*/
struct SmartControlMacro {
    int index = 1;
    juce::String name;
    float value = 0.5f;
    std::vector<SmartControlMapping> mappings;

    /** It turns the usual setting for its place. */
    bool automatic = false;
    /** It turns nothing: this track has no use for its place, and nothing was chosen. */
    bool unused = false;
    /** Its effect isn't on the track, or is switched off. turn() brings it. */
    bool off = false;
    /** Its middle means "no change". */
    bool centred = false;
    /** Where it changes nothing. */
    float neutral = 0.5f;
    /** "+3.5 dB", "35 %", "Off". */
    juce::String text;
    /** What it turns: "Studio Reverb, Wet". */
    juce::String target;
    /** The name its place has by itself: "Reverb". Empty when nothing was given to it. */
    juce::String usualName;
    /** The owner gave it a name or settings of its own. */
    bool customised = false;
};

/**
    Smart Controls: eight macro knobs on every track or summing stack. Until the owner chooses
    something else, they turn the usual things: see automatic_knobs.

    Tracktion's AudioTrack exposes native macro parameters, but FolderTrack has no
    MacroParameterElement, so the definitions and mappings live in a Kantus child of
    the track state (SMARTCONTROLS). Every write goes through the Edit undo manager.
    AudioTrack macros also mirror their value into the native macro parameters so an
    automation lane can drive them; followNativeMacros() pulls an automated native
    macro back into the mapped parameters on the message thread.

    All calls are message thread only. Reads never create state.
*/
class SmartControls final {
public:
    static constexpr int kMacroCount = 8;

    /** The child of Track::state that holds the macros. */
    static const juce::Identifier& stateType();

    /** Reads the eight macros, filling defaults for those the track has not created. */
    static std::vector<SmartControlMacro> readMacros(te::Track& track);
    static SmartControlMacro readMacro(te::Track& track, int index);

    /** Readback for kantus.smart.list: one object per track, all eight macros each. */
    static juce::var tracksToJson(te::Edit& edit);
    static juce::var toJson(te::Track& track);

    /** Renames a macro. With asOwnTransaction false the caller already opened one. */
    static bool setMacroName(te::Edit& edit, te::Track& track, int index,
                             const juce::String& name, bool asOwnTransaction = true);
    static bool mapParameter(te::Edit& edit, te::Track& track, int index,
                             const SmartControlMapping& mapping);
    static bool unmapParameter(te::Edit& edit, te::Track& track, int index,
                               const juce::String& parameterId);
    /** Takes the owner's name and settings away, so the knob is automatic again. */
    static bool clearMacro(te::Edit& edit, te::Track& track, int index);

    /** Starts the one undo transaction a knob gesture shares. */
    static void beginGesture(te::Edit& edit, te::Track& track, int index);
    /** Writes the value and moves every mapped parameter inside the open transaction. False for an
        automatic knob whose effect isn't there. */
    static bool setMacroValue(te::Edit& edit, te::Track& track, int index,
                              float normalisedValue);
    /** What a hand on the knob does: setMacroValue, but an effect that isn't there comes in, and one
        that is switched off comes on, inside the open transaction. */
    static bool turn(te::Edit& edit, te::Track& track, int index, float normalisedValue);
    /** The undo step's name: "Turn Reverb". */
    static juce::String turnName(te::Track& track, int index);
    /** Writes the value and moves every mapped parameter without creating undo entries
        (for background automation follow and live MIDI Learn CC sweeps). */
    static bool setMacroValueLive(te::Edit& edit, te::Track& track, int index,
                                  float normalisedValue);
    /** Seals the transaction beginGesture opened. */
    static void endGesture(te::Edit& edit);
    /** One complete turn as one undo step, for a click on a knob or a command. */
    static bool applyMacroOnce(te::Edit& edit, te::Track& track, int index,
                               float normalisedValue, const juce::String& label);

    /** Maps 0..1 through the curve, with 0.5 linear. */
    static float applyCurve(float normalisedValue, float curve) noexcept;

    static te::AutomatableParameter* findParameter(te::Edit& edit,
                                                   const juce::String& parameterId,
                                                   const juce::String& pluginId);
    static te::Track* findTrackById(te::Edit& edit, const juce::String& trackId);

    //==============================================================================
    // Native AudioTrack macros. FolderTrack has no MacroParameterElement, so these
    // return false for it and the Kantus schema stays the only store.

    static bool ensureNativeMacros(te::AudioTrack& track);
    /** Mirrors a macro value into the track's native macro parameter. */
    static bool syncNativeMacro(te::AudioTrack& track, int index, float normalisedValue);
    /** Applies native macro automation to the mapped parameters. Returns how many moved. */
    static int followNativeMacros(te::Edit& edit, te::Track& track);

    //==============================================================================
    // Patch serialization: the "smartControls" member of a .kpatch document.

    static juce::var toPatchVar(te::Track& track);
    static bool applyPatchVar(te::Edit& edit, te::Track& track, const juce::var& patch,
                              bool replaceExisting);

    /** Excludes internal/fixed/conductor/pad/aux tracks from Smart Controls listings. */
    static bool isControllableTrack(te::Track& track);

private:
    SmartControls() = delete;
};

//==============================================================================
// MIDI Learn

/** One learned controller or note mapping. channel 0 matches every channel. */
struct MidiLearnBinding {
    juce::String id;
    juce::String target;   // smart, fader, mute, solo, transport.play, transport.stop, transport.record
    juce::String trackId;
    int macro = 1;
    int channel = 0;
    bool isNote = false;
    int number = 0;
};

/** The learned mappings, with JSON and UserSettingsStore round trips. */
class MidiLearnMap final {
public:
    const std::vector<MidiLearnBinding>& bindings() const noexcept { return bindingList; }
    bool add(const MidiLearnBinding& binding, juce::String* error = nullptr);
    bool remove(const juce::String& id);
    void clear() noexcept;

    /** Appends every binding that matches one event. */
    int matching(const AudioSession::MidiLearnEvent& event,
                 std::vector<const MidiLearnBinding*>& out) const;

    juce::var toJson() const;
    bool fromJson(const juce::var& json, juce::String* error = nullptr);

    bool save(const juce::File& settingsFile) const;
    bool load(const juce::File& settingsFile);

private:
    std::vector<MidiLearnBinding> bindingList;
    int nextId = 1;
};

/**
    The live learn session: owns the map, the armed target and the settings path,
    applies drained events on the message thread, and installs the AudioSession sink.
*/
class MidiLearnController final {
public:
    static MidiLearnController& instance();

    void setSettingsFile(const juce::File& file);
    juce::File getSettingsFile() const;

    MidiLearnMap& getMap() noexcept { return map; }
    const MidiLearnMap& getMap() const noexcept { return map; }

    bool load();
    bool save();

    bool arm(const juce::String& target, const juce::String& trackId, int macro,
             int channel, juce::String* error = nullptr);
    void disarm() noexcept;
    bool isArmed() const noexcept { return armed; }
    juce::String getArmedTarget() const { return armedTarget; }
    int getArmedMacro() const noexcept { return armedMacro; }

    bool bind(const MidiLearnBinding& binding, juce::String* error = nullptr);
    void processEvent(AudioSession& session, const AudioSession::MidiLearnEvent& event);
    juce::String getLastAppliedIdForTest() const { return lastAppliedId; }

    static void install(AudioSession& session);
    static bool isValidTarget(const juce::String& target);

    //==============================================================================
    // A keyboard's own eight knobs. They send controllers 21 to 28 (as a Launchkey Mini does) and turn
    // the selected track's Smart Controls, unless a controller was learned for something else.

    static constexpr int kFirstKeyboardKnob = 21;

    bool areKeyboardKnobsOn() const;
    bool setKeyboardKnobsOn(bool on);
    /** Tells which track is selected. Without it the keyboard's knobs do nothing. */
    void setSelectedTrack(std::function<te::Track*()> provider) { selectedTrack = std::move(provider); }
    /** Runs after a keyboard knob turned something, to show it. */
    std::function<void(te::Track&, int index)> onKeyboardKnobTurned;

    /** Where a setting goes when its knob moves. The knob doesn't know where the setting stands, so the
        two approach each other instead of jumping: they meet at the end of the travel at the latest. */
    static float approach(float knobBefore, float knobNow, float setting) noexcept;

private:
    MidiLearnController() = default;

    bool turnSelectedTrack(AudioSession& session, const AudioSession::MidiLearnEvent& event);
    /** One undo step for each run of movements of the same knob. */
    void turnFromKeyboard(AudioSession& session, te::Track& track, int index, float value);

    std::function<te::Track*()> selectedTrack;
    std::array<float, SmartControls::kMacroCount> keyboardKnobs = [] {
        std::array<float, SmartControls::kMacroCount> unknown {};
        unknown.fill(-1.0f);
        return unknown;
    }();
    mutable std::optional<bool> keyboardKnobsOn;
    juce::String turningTrackId;
    int turningIndex = 0;
    juce::uint32 turnedAtMs = 0;

    MidiLearnMap map;
    juce::File settingsFile;
    bool loadedOnce = false;
    bool armed = false;
    juce::String armedTarget;
    juce::String armedTrackId;
    int armedMacro = 1;
    int armedChannel = 0;
    juce::String lastAppliedId;
};

} // namespace kantus
