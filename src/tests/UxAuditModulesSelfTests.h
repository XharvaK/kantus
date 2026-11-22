#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus::tests {

/** Headless checks for the settings modules behind View > Appearance and File > Open Recent:
    choice names, resolve(), settings file round trips, the recent list and its menu labels.
    Needs no AudioSession. Returns the number of failed checks; every result is reported through the supplied callback. */
int runUxAuditModulesSelfTests(const std::function<void(const juce::String&, bool)>& report);

} // namespace kantus::tests
