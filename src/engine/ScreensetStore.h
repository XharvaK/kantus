#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <optional>

namespace kantus {

namespace te = tracktion;

/** One saved window layout. Indexes are 1 to 9, matching the Logic screenset keys. */
struct Screenset {
    bool inspectorOpen = false;
    bool mixerOpen = false;
    bool pianoRollOpen = false;
    juce::String rightPane;
    double zoom = 1.0;
    double scrollBeats = 0.0;
};

/** Saves and recalls screensets in the Edit state. Saving one by hand is an undo step; leaving one,
    which stores it too, is not. */
class ScreensetStore final {
public:
    static constexpr int kCount = 9;

    static void save(te::Edit& edit, int index, const Screenset& screenset, bool withUndoStep = true);
    static std::optional<Screenset> load(const te::Edit& edit, int index);
    static bool has(const te::Edit& edit, int index);
};

} // namespace kantus
