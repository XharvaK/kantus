#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the piano roll and list editor UX audit (selection queries, Escape and undo routing,
    gesture cancel, list dialog apply rules, list column widths).
    Returns the number of failed checks; every result is reported through the supplied callback. */
int runUxAuditEditorsSelfTests(AudioSession& session,
                               const std::function<void(const juce::String&, bool)>& check);

} // namespace tests
} // namespace kantus
