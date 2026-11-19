#pragma once

#include "engine/ProjectController.h"

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

namespace kantus {

namespace te = tracktion;

class AudioSession;

/**
    Headless controller for take selection, take folder actions, and overlap recording policy.
    Every user action maps to a stable kantus.take.* or kantus.record.* command id.
*/
class TakeController final {
public:
    struct Result {
        bool ok = false;
        juce::String commandId;
        juce::String errorCode;
        juce::String message;
        int trackIndex = -1;
        juce::String folderId;
        int activeTakeIndex = -1;

        static Result success(const juce::String& id,
                              const juce::String& text,
                              int trackIdx = -1,
                              const juce::String& folder = {},
                              int activeTake = -1);
        static Result failure(const juce::String& id,
                              const juce::String& code,
                              const juce::String& text);
    };

    TakeController() = delete;

    static juce::StringArray getCommandIds();
    static juce::var describeCommands();

    static Result applyCommand(AudioSession& session,
                               const juce::String& commandId,
                               const juce::var& args);

    static Result applyCommand(te::Edit& edit,
                               ProjectController& controller,
                               const juce::String& commandId,
                               const juce::var& args);
};

} // namespace kantus
