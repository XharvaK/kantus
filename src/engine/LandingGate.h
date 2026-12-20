#pragma once

#include <juce_core/juce_core.h>

#include <functional>

namespace tracktion {
inline namespace engine {
class Edit;
}
}

namespace kantus {

/** When work that was finished in the background (a written part, generated audio) may go into
    the project.

    It waits while a recording runs or a mouse button is down in Kantus, so it never cuts a drag
    into two undo steps. It is held back when the user has stepped back with Undo since the work
    was asked for, because any change to the project takes Redo away: then the user decides.
    Message thread only. */
class LandingGate final
{
public:
    enum class Verdict
    {
        land,
        wait, ///< for a moment: a recording or a drag
        held  ///< until allow(), or until there is nothing left to redo
    };

    /** Remembers what could be redone when the work was asked for: that is the user's to lose. */
    explicit LandingGate (tracktion::engine::Edit& edit);

    Verdict check (tracktion::engine::Edit& edit) const;
    /** The user asked for it: it lands, and Redo goes. */
    void allow() noexcept { allowed = true; }

    /** A mouse button is down in one of Kantus's windows. */
    static bool isDragging();
    static std::function<bool()> isDraggingForTest;

private:
    juce::StringArray redoWhenAsked;
    bool allowed = false;
};

} // namespace kantus
