#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {
class AudioSession;
}

namespace kantus::tests {

/** Short requests that Kantus carries out without Auris: what is understood, what is left alone,
    and that each is one step in the undo history. */
void runPlainRequestSelfTests(const std::function<void(const juce::String&, bool)>& check);

} // namespace kantus::tests
