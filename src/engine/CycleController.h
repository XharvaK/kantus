#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <optional>

namespace kantus {

namespace te = tracktion;

class AudioSession;
class SessionSafety;

/**
    Headless cycle transport controller for argument-bearing cycle commands.
    Cycle range edits and toggling are transport state: they add no undo step,
    mark the session dirty, and notify listeners.
*/
class CycleController final {
public:
    static constexpr double kMinRangeBeats = 0.25;
    /** Laps shorter than this can be played but not recorded. The engine has the same limit, see
        tracktion-short-cycle-recording.patch. */
    static constexpr double kShortestRecordedLapSeconds = 0.4;

    struct Result {
        bool ok = false;
        juce::String commandId;
        juce::String errorCode;
        juce::String message;
        double startBeat = 0.0;
        double endBeat = 0.0;
        bool enabled = false;

        static Result success(const juce::String& id,
                              const juce::String& text,
                              double startBeatValue,
                              double endBeatValue,
                              bool isEnabled);
        static Result failure(const juce::String& id,
                              const juce::String& code,
                              const juce::String& text);
    };

    CycleController() = delete;

    static juce::StringArray getCommandIds();
    static juce::var describeCommands();

    static Result setRange(te::Edit& edit,
                           SessionSafety* safety,
                           double startBeat,
                           double endBeat,
                           std::optional<bool> enabled = std::nullopt);

    static Result moveRange(te::Edit& edit,
                            SessionSafety* safety,
                            double deltaBeats);

    static Result applyCommand(AudioSession& session,
                               const juce::String& commandId,
                               const juce::var& args);

    static Result applyCommand(te::Edit& edit,
                               SessionSafety* safety,
                               const juce::String& commandId,
                               const juce::var& args);
};

} // namespace kantus
