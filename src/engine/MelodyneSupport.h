#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

namespace kantus {

namespace te = tracktion;

class PluginHostManager;

/** Melodyne hosting status and the insert workflow fallback. */
struct MelodyneStatus {
    bool pluginInstalled = false;
    bool pluginHasARAExtension = false;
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

    /** Finds Melodyne among the scanned plugins. When requireARA is true only a
        description advertising the ARA 2 extension is accepted. */
    static juce::PluginDescription findPlugin(const PluginHostManager& host, bool requireARA);

    /** Inserts Melodyne on the track as a normal effect, the fallback when ARA is off. */
    static te::Plugin::Ptr insertAsInsert(PluginHostManager& host, te::AudioTrack& track);

    /** Puts an audio clip into Melodyne ARA mode (clip time-stretch mode plus the
        plugin description) and opens Melodyne's ARA editor. Returns false and sets
        error when ARA is not compiled in or no ARA-capable Melodyne is installed. */
    static bool applyARAToClip(PluginHostManager& host, te::AudioClipBase& clip,
                               juce::String& error, bool showEditor = true);

    static juce::String fallbackInstructions();
    static juce::var toVar(const MelodyneStatus& status);
};

} // namespace kantus
