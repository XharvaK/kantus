#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the built-in plugin windows and Quick Sampler UX audit (EQ flatten undo, Delay sync
    readout, Dynamics tooltips and state labels, Quick Sampler load feedback).
    Returns the number of failed checks; every result is reported through the supplied callback. */
int runUxAuditPluginsSelfTests(AudioSession& session,
                               const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
