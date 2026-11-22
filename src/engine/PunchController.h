#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

namespace kantus {

namespace te = tracktion;

class AudioSession;
class SessionSafety;

/**
    Autopunch model for M1b.

    Punch is independent of cycle: its own in and out beats, its own gate. The gate
    runs in Kantus and never enables Tracktion's recordingPunchInOut, because that
    engine flag is tied to the cycle/loop range. All punch settings are transport
    state: they do not open undo transactions, but they do mark the project dirty.
*/
class PunchController final {
public:
    enum class GateAction { none, beginRecording, stopRecording };

    struct Settings {
        bool enabled = false;
        double startBeat = 0.0;
        double endBeat = 4.0;
        bool allowQuickPunchIn = false;

        bool isValid() const noexcept { return endBeat > startBeat + 1.0e-6; }
    };

    struct Result {
        bool ok = false;
        juce::String commandId;
        juce::String errorCode;
        juce::String message;

        static Result success(const juce::String& id, const juce::String& text);
        static Result failure(const juce::String& id, const juce::String& code, const juce::String& text);
    };

    static constexpr double kMinRangeBeats = 0.25;

    PunchController() = delete;

    static juce::StringArray getCommandIds();
    static juce::var describeCommands();

    static Settings getSettings(const te::Edit& edit);
    static bool setRange(te::Edit& edit, SessionSafety* safety, double startBeat, double endBeat);
    static bool setEnabled(te::Edit& edit, SessionSafety* safety, bool enabled);
    static bool toggle(te::Edit& edit, SessionSafety* safety);
    static bool getAllowQuickPunchIn(const te::Edit& edit);
    static bool setAllowQuickPunchIn(te::Edit& edit, SessionSafety* safety, bool enabled);

    /**
        The punch gate decision for one playhead position. With a lead, recording opens
        leadBeats before the punch in and closes leadBeats after the punch out, so the take
        covers both edges. trimPassClips then cuts the take back to the punch range.
    */
    static GateAction gate(double playheadBeat,
                           const Settings& settings,
                           bool currentlyRecording,
                           double epsilon = 1.0e-4,
                           double leadBeats = 0.0);

    /**
        Trims each new clip of an autopunch pass to [startBeat, endBeat] and puts a short fade
        on each audio edge. Starts only move later and ends only move earlier, so no audio is
        added. Clips outside the range are left as recorded. Runs in the caller's undo transaction.
    */
    static void trimPassClips(te::Edit& edit,
                              const juce::Array<te::Clip*>& clips,
                              double startBeat,
                              double endBeat);

    /** True when Record is pressed during playback: Quick Punch-In records at once. */
    static bool shouldQuickPunch(const Settings& settings, bool transportPlaying);

    static Result applyCommand(AudioSession& session, const juce::String& commandId, const juce::var& args);
    static Result applyCommand(te::Edit& edit,
                               SessionSafety* safety,
                               const juce::String& commandId,
                               const juce::var& args);
};

} // namespace kantus
