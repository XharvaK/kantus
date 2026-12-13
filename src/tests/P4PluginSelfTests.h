#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** P4: repaint and rebuild checks for the plugin editors (P4 findings in StudioPluginViews and the native editors). Suite `p4-plugins`. */
void runP4PluginSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
