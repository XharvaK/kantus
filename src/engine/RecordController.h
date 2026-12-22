#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {

namespace te = tracktion;

class AudioSession;
class ProjectController;

/**
    Headless record path model for M1a.

    The controller owns the parts of recording that do not need live hardware:

    - record target resolution (selected track first, then an armed track, never a
      silent fallback to track 0),
    - the arm to monitor mode mapping (Auto Input Monitoring),
    - input pair/channel math and conflict detection for the input routing UI,
    - the extended count-in model (1 to 6 bars plus one and two beats), which maps
      down to the engine modes that exist in Tracktion 3.5.0 and tells the caller
      when Kantus must run the longer pre-roll itself,
    - the replace recording flag.

    All durable settings live in a "kantusRecordSettings" child of the edit state
    so a project save keeps them and SessionStateSerializer can expose them.
*/
class RecordController final {
public:
    struct TargetResolution {
        int trackIndex = -1;
        bool fromSelection = false;
        bool fromArm = false;

        bool ok() const noexcept { return trackIndex >= 0; }
    };

    /** One input route as the UI and the conflict detector see it. */
    struct InputRoute {
        int trackIndex = -1;
        juce::String deviceName;
        int firstChannel = 0;
        int numChannels = 1;
    };

    struct InputConflict {
        int firstTrackIndex = -1;
        int secondTrackIndex = -1;
        juce::String deviceName;
        int channel = 0;
        juce::String message;
    };

    struct CountInMode {
        enum class Kind { off, bars, beats };

        Kind kind = Kind::off;
        int bars = 1;
        int beats = 1;

        bool isOff() const noexcept { return kind == Kind::off; }

        static CountInMode off() { return {}; }
        static CountInMode barCount(int count);
        static CountInMode beatCount(int count);

        juce::String toString() const;
        static CountInMode fromString(const juce::String& text);
    };

    struct Result {
        bool ok = false;
        juce::String commandId;
        juce::String errorCode;
        juce::String message;

        static Result success(const juce::String& id, const juce::String& text);
        static Result failure(const juce::String& id, const juce::String& code, const juce::String& text);
    };

    static constexpr int kMinBars = 1;
    static constexpr int kMaxBars = 6;
    static constexpr int kMinBeats = 1;
    static constexpr int kMaxBeats = 2;

    RecordController() = delete;

    static juce::StringArray getCommandIds();
    static juce::var describeCommands();

    //==============================================================================
    // Record target
    static TargetResolution resolveRecordTarget(const te::Edit& edit,
                                                const ProjectController& controller,
                                                int preferredTrackIndex);

    //==============================================================================
    // Arm and monitoring
    static te::InputDevice::MonitorMode monitorModeForArm(bool armed, bool autoInputMonitoring);

    /** Peak sample level (linear, 0..1+) of an audio file, or -1 when it cannot be read. */
    static float measureFilePeak(const juce::File& file);
    static constexpr float soundPeak = 0.01f; ///< -40 dB: louder than an open mic in a quiet room
    /** A plain hint for a take whose peak is too low (below -24 dBFS) or clipped (at or above
        -0.1 dBFS); empty when the level is fine or unknown (peak < 0). */
    static juce::String describeTakeLevel(float peakLinear);
    static bool isAutoInputMonitoringEnabled(const te::Edit& edit);
    static void setAutoInputMonitoringEnabled(te::Edit& edit, bool enabled);

    //==============================================================================
    // Input routing model
    static std::vector<int> channelsForInput(int firstChannel, bool stereo);
    static std::vector<InputConflict> findInputConflicts(const std::vector<InputRoute>& routes);
    static juce::String describeConflicts(const std::vector<InputConflict>& conflicts);
    static bool setTrackInputRouting(ProjectController& controller,
                                     te::AudioTrack& track,
                                     const juce::String& deviceName,
                                     int firstChannel,
                                     bool stereo);

    //==============================================================================
    // Count-in model
    static CountInMode getCountInMode(const te::Edit& edit);
    static bool setCountInMode(te::Edit& edit, const CountInMode& mode);
    static te::Edit::CountIn engineCountInMode(const CountInMode& mode);
    static bool needsManualPreroll(const CountInMode& mode);
    static int countInBeats(const te::Edit& edit, const CountInMode& mode, double atBeat = 0.0);
    static CountInMode toggleCountIn(const te::Edit& edit);

    //==============================================================================
    // Replace recording
    static bool isReplaceEnabled(const te::Edit& edit);
    static void setReplaceEnabled(te::Edit& edit, bool enabled);

    //==============================================================================
    // Undo and record-finish path
    /** Opens the one named transaction that one record pass shares from start to stop. */
    static void beginRecordPass(te::Edit& edit);
    /** True while the current undo transaction is a record pass ("Record" or "Record ..."). */
    static bool isInsideRecordPass(const te::Edit& edit);
    /** Runs the same finish path the AudioSession recordingFinished callback uses. */
    static bool finishRecordPass(te::Edit& edit,
                                 ProjectController& controller,
                                 te::AudioTrack& track,
                                 const juce::Array<te::Clip*>& recordedClips,
                                 bool wasCycleRecording);

    //==============================================================================
    // Headless commands
    static Result applyCommand(AudioSession& session, const juce::String& commandId, const juce::var& args);
    static Result applyCommand(te::Edit& edit, const juce::String& commandId, const juce::var& args);
};

} // namespace kantus
