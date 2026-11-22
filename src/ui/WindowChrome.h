#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace kantus::window_chrome {

/**
 * Turns the Windows 11 native title bar dark or light for the window that holds
 * component (its top-level peer). Does nothing when there is no peer yet or on
 * other platforms.
 */
void setTitleBarDark(juce::Component& component, bool dark);

} // namespace kantus::window_chrome
