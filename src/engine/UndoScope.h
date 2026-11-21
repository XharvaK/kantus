#pragma once

#include <juce_core/juce_core.h>

namespace tracktion {
inline namespace engine {
class Edit;
}
}

namespace kantus::undo {

/**
    Suppresses nested undo transaction boundaries while a batch runs.

    Controllers normally begin a named transaction before they mutate, which is
    right for a single command. Inside batch.apply the whole batch must land in
    one transaction, so beginTransaction() is a no-op while a BatchScope is
    active on the calling thread.
*/
class BatchScope final {
public:
    BatchScope();
    ~BatchScope();

    BatchScope(const BatchScope&) = delete;
    BatchScope& operator=(const BatchScope&) = delete;
};

/** True while a BatchScope is alive on this thread. */
bool isBatchActive() noexcept;

/** Starts a named transaction unless a batch already owns the transaction. */
void beginTransaction(tracktion::engine::Edit& edit, const juce::String& label);

} // namespace kantus::undo
