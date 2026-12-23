#pragma once

#include "engine/LeadIns.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace kantus {

/** What leads into a section, as a menu. The section's own menu in the lane and the Lead-in button of the
    Sections tab show the same one.

    Each part is an item with its usual length: a click puts it in or takes it out, and its submenu has the
    other lengths. */
class LeadInMenu final {
public:
    static constexpr int kFirstId = 5000, kLastId = 5999;
    static constexpr int kHearId = 5903;

    LeadInMenu() = delete;

    static juce::PopupMenu build(const te::Edit& edit, int markerId);
    static bool isItem(int itemId) noexcept { return itemId >= kFirstId && itemId <= kLastId; }
    /** Does what was chosen, as one undo step. Hear It is the caller's: only the window can play. */
    static LeadIns::Result choose(te::Edit& edit, int markerId, int itemId);
    /** Where Hear It starts to play: a bar before the lead-in, or -1 without one. */
    static double hearFrom(const te::Edit& edit, int markerId);

    /** One or two words for the lane: "Build up", "Snare roll", "Tape stop", "Stop". */
    static juce::String shortName(const LeadIn& leadIn);
};

} // namespace kantus
