#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the strips, inspector, notes, sampler and list splitter craft audit: hit
    targets of at least 24 px, middle-cut strip names with the full name as tooltip, the Transpose
    value fitting its box, keyboard stops and the meter band colours. Returns the number of failed
    checks; every result is reported through the supplied callback. */
int runUxAuditCraftStripsSelfTests(AudioSession& session,
                                   const std::function<void(const juce::String&, bool)>& report);

} // namespace tests
} // namespace kantus
