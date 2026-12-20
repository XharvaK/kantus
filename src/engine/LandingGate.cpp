#include "engine/LandingGate.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

namespace kantus {

std::function<bool()> LandingGate::isDraggingForTest;

LandingGate::LandingGate (tracktion::engine::Edit& edit)
    : redoWhenAsked (edit.getUndoManager().getRedoDescriptions())
{
}

bool LandingGate::isDragging()
{
    return isDraggingForTest != nullptr ? isDraggingForTest()
                                        : juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown();
}

LandingGate::Verdict LandingGate::check (tracktion::engine::Edit& edit) const
{
    if (edit.getTransport().isRecording() || isDragging())
        return Verdict::wait;

    const auto& undoManager = edit.getUndoManager();

    if (! allowed && undoManager.canRedo() && undoManager.getRedoDescriptions() != redoWhenAsked)
        return Verdict::held;

    return Verdict::land;
}

} // namespace kantus
