#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

namespace kantus {

namespace te = tracktion;

class PluginHostManager;

/** Melodyne hosting status and the insert workflow fallback. */
struct MelodyneStatus {
    bool pluginInstalled = false;
    juce::String pluginName;
    juce::String pluginFormat;
    bool araCompiled = false;
    bool araAvailable = false;
    juce::String reason;
};

class MelodyneSupport final {
public:
    MelodyneSupport() = delete;

    static MelodyneStatus probe(const PluginHostManager& host);

    /** Inserts Melodyne on the track as a normal effect, the fallback when ARA is off. */
    static te::Plugin::Ptr insertAsInsert(PluginHostManager& host, te::AudioTrack& track);

    static juce::String fallbackInstructions();
    static juce::var toVar(const MelodyneStatus& status);
};

} // namespace kantus
