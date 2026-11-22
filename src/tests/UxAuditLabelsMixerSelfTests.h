#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the mixer, piano roll and Quick Sampler labels, tooltips and FX menus (UX audit).
    Returns the number of failed checks; every result is reported through the supplied callback. */
int runUxAuditLabelsMixerSelfTests(AudioSession& session,
                                   const std::function<void(const juce::String&, bool)>& report);

} // namespace tests
} // namespace kantus
