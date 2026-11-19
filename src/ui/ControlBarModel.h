#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <vector>

namespace kantus {

/**
    Pure layout model for the Logic-style control bar.

    The model owns the width budget so the bar can be tested headlessly at
    1024 px and at 1440 px. Optional right-cluster items hide in a fixed
    order before the LCD drops below its minimum, which keeps the required
    Replace, Autopunch and Count-in controls on screen at 1024 px.
*/
class ControlBarModel final {
public:
    struct ItemSpec {
        juce::String id;
        int width = 28;
        int priority = 0;   // 0 required, higher hides first
        bool visible = true;
    };

    struct Slot {
        juce::String id;
        juce::Rectangle<int> bounds;
        bool visible = false;
    };

    struct Layout {
        std::vector<Slot> slots;
        juce::Rectangle<int> lcdBounds;
        int usedWidth = 0;
        bool fits = false;
        juce::StringArray hidden;

        const Slot* find(const juce::String& id) const;
    };

    static constexpr int kMinWindowWidth = 1024;

    ControlBarModel() = delete;

    static std::vector<ItemSpec> defaultItems();
    static Layout layout(int width, int height, int scale = 1);
};

} // namespace kantus
