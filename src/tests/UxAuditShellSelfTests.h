#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace kantus {

class AudioSession;

namespace tests {

/** Headless checks for the main window reach: View > Appearance, Edit > Undo History and named
    Undo and Redo labels, Full Screen, screensets on the digit keys, Go to Position and the LCD
    editor, File > Open Recent, the catch playhead command and the removed Pop Out button.
    Returns the number of failed checks; every result is reported through the supplied callback. */
int runUxAuditShellSelfTests(AudioSession& session,
                             const std::function<void(const juce::String&, bool)>& report);

} // namespace tests
} // namespace kantus
