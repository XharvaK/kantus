#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the mixer and channel strip UX audit (aux bus menus, safety limiter, readouts, tooltips).
    Returns the number of failed checks; every result is reported through the supplied callback. */
int runUxAuditMixerSelfTests(AudioSession& session,
                             const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
