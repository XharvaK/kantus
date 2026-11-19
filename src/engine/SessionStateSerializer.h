#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

namespace kantus {

namespace te = tracktion;

class AudioSession;
class PluginHostManager;
class ProjectController;

/**
 * Pure read-only message-thread serializer for Kantus session state (agent-native / MCP seam).
 * Every track, clip, and plugin is keyed by its stable Tracktion EditItemID string.
 */
class SessionStateSerializer final {
public:
    SessionStateSerializer() = delete;

    static juce::var serializeSessionState(const AudioSession& session);
    static juce::var serializeTracks(const te::Edit& edit, const ProjectController& controller);
    static juce::var serializeMixer(const te::Edit& edit, const ProjectController& controller);
    static juce::var serializeTrackMidi(const te::AudioTrack& track);
    static juce::var serializeAvailablePlugins(const PluginHostManager& host);

    /** Tempo map (tempo points, time signature points, limits) for agent access. */
    static juce::var serializeTempoMap(const te::Edit& edit);

    static juce::String toJsonString(const juce::var& data, bool pretty = true);
};

} // namespace kantus
