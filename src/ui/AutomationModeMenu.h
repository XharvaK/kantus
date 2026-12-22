#pragma once

#include "engine/AutomationController.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>

namespace kantus {

/** The five automation modes of a track, each with what it does. An item's id is the mode plus one. */
inline juce::PopupMenu automationModeMenu(AutomationController::Mode current)
{
    using Mode = AutomationController::Mode;
    juce::PopupMenu menu;
    const auto add = [&menu, current](Mode mode, const char* text) {
        menu.addItem(static_cast<int>(mode) + 1, text, true, mode == current);
    };
    add(Mode::off, "Off: Ignore the Automation");
    add(Mode::read, "Read: Follow the Automation");
    menu.addSeparator();
    add(Mode::touch, "Touch: Write While a Control Is Held");
    add(Mode::latch, "Latch: Write from the First Move until Stop");
    add(Mode::write, "Write: Replace Everything While Playing");
    return menu;
}

/** Shows that menu under an area of the screen and sets the mode chosen. */
inline void showAutomationModeMenu(tracktion::Edit& edit, tracktion::Track& track, juce::Rectangle<int> screenArea,
                                   std::function<void()> onChanged)
{
    const tracktion::SafeSelectable<tracktion::Edit> safeEdit(edit);
    automationModeMenu(AutomationController(edit).getTrackMode(track))
        .showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(screenArea),
                       [safeEdit, id = track.itemID, onChanged = std::move(onChanged)](int chosen) {
                           if (chosen <= 0 || safeEdit.get() == nullptr)
                               return;
                           if (auto* target = tracktion::findTrackForID(*safeEdit, id)) {
                               AutomationController(*safeEdit).setTrackMode(*target, static_cast<AutomationController::Mode>(chosen - 1));
                               if (onChanged)
                                   onChanged();
                           }
                       });
}

} // namespace kantus
