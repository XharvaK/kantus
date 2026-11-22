#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the List Editors parity pass: in-cell editing, one undo step per commit,
    refused values kept open with a reason, notices instead of alerts, and column sorting.
    Returns the number of failed checks; every result is reported through the supplied callback. */
int runUxAuditParityListSelfTests(AudioSession& session,
                                  const std::function<void(const juce::String&, bool)>& report);

} // namespace tests
} // namespace kantus
