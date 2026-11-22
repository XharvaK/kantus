#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the arrange labels audit: toolbar words, automation pill and scope text,
    track type badges, shortcut hints from the provider and region inspector captions. Returns the
    number of failed checks; every result is reported through the supplied callback. */
int runUxAuditLabelsArrangeSelfTests(AudioSession& session,
                                     const std::function<void(const juce::String&, bool)>& report);

} // namespace tests
} // namespace kantus
