#include "engine/UndoScope.h"

#include <tracktion_engine/tracktion_engine.h>

namespace kantus {

namespace te = tracktion;

namespace undo {

namespace {
thread_local int batchDepth = 0;
}

BatchScope::BatchScope()
{
    ++batchDepth;
}

BatchScope::~BatchScope()
{
    --batchDepth;
}

bool isBatchActive() noexcept
{
    return batchDepth > 0;
}

void beginTransaction(te::Edit& edit, const juce::String& label)
{
    if (! isBatchActive())
        edit.getUndoManager().beginNewTransaction(label);
}

} // namespace undo
} // namespace kantus
