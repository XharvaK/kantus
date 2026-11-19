#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace kantus {

/**
 * Applies consolidated Windows 11 native dark titlebar chrome, Norma caption/text
 * colors, and the geometric Kantus application icon to any top-level window.
 */
void applyKantusWindowChrome(juce::TopLevelWindow& window, const NormaLookAndFeel& laf);

} // namespace kantus
