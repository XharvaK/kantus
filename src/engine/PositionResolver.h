#pragma once

#include <juce_core/juce_core.h>

namespace tracktion {
inline namespace engine {
class Edit;
}
}

namespace kantus {

/**
    Resolves one agent position argument to a timeline beat.

    Accepted forms, shared by every timed command:
    - { "bar": 2, "beat": 1, "tick": 0 } with 1-based bar and beat and
      tick in 0..959 at 960 PPQN;
    - { "beat": 4.0 } as a 0-based timeline beat;
    - { "seconds": 2.0 }, converted through the edit tempo sequence.
*/
bool resolveBeatPosition(const tracktion::engine::Edit& edit,
                         const juce::var& position,
                         double& beatOut,
                         juce::String* errorOut = nullptr);

} // namespace kantus
