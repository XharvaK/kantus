#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <optional>
#include <vector>

namespace kantus {

/**
    Pure layout model for the Logic-style control bar.

    The bar has four zones, as in Logic Pro: view buttons pinned to the left
    edge, the transport group, the LCD and the mode buttons as one central
    cluster, and view buttons pinned to the right edge. The LCD is centred on
    the bar (and so on the window) whatever the side zones weigh. When the
    window is too narrow, the LCD shrinks first, then optional items hide in
    a fixed priority order, and only as a last resort the cluster leaves the
    centre.

    The model is headless so self-tests can check widths from 1024 px up.
*/
class ControlBarModel final {
public:
    enum class Group { viewLeft, transport, modes, viewRight };

    /** LCD display modes, matching Logic's Display menu (Custom is a reduced set). */
    enum class LcdMode { beatsAndProject, beatsAndTime, beats, time, custom };

    struct ItemSpec {
        juce::String id;
        juce::String label;      // name shown in the Customize dialog
        Group group = Group::viewLeft;
        int width = 28;          // unscaled width in px
        int collapsePriority = 0; // 0 never hides; higher hides first
        bool defaultVisible = true;
        bool capsuleBreakBefore = false; // starts a new capsule inside its group
    };

    struct Config {
        juce::StringArray enabled;
        LcdMode lcdMode = LcdMode::beatsAndProject;

        static Config defaults();
        static Config allEnabled();

        bool isEnabled(const juce::String& id) const;
        void setEnabled(const juce::String& id, bool shouldBeEnabled);

        juce::String toString() const;
        static Config fromString(const juce::String& text);

        bool operator==(const Config& other) const;
        bool operator!=(const Config& other) const { return !(*this == other); }
    };

    /** Project-backed storage of the Config inside an Edit state tree. */
    struct StateStore {
        static Config read(const juce::ValueTree& editState);
        static void write(juce::ValueTree& editState, const Config& config);

        static std::optional<Config> readIfPresent(const juce::ValueTree& editState);

        /** User-level default for new projects, stored in settings.xml. */
        static Config readUserDefault();
        static bool writeUserDefault(const Config& config);
        static bool hasUserDefault();
    };

    struct Slot {
        juce::String id;
        juce::Rectangle<int> bounds;
        bool visible = false;
    };

    struct LcdField {
        juce::String id; // position, time, tempo, signature, midi, menu
        juce::Rectangle<int> bounds;
    };

    struct Layout {
        std::vector<Slot> slots;
        juce::Rectangle<int> lcdBounds;
        std::vector<LcdField> lcdFields;
        int usedWidth = 0;
        bool fits = false;
        bool lcdCentred = false;
        /** Items that did not fit, in the order they were hidden. Non-empty means the More button shows. */
        juce::StringArray hidden;

        const Slot* find(const juce::String& id) const;
        juce::Rectangle<int> fieldBounds(const juce::String& id) const;
    };

    /** Bar, beat, division and tick parts of a position, with Logic-style dim padding. */
    struct BeatsReadout {
        juce::String barPadding; // leading zeros drawn dim, so the bar reads as three digits
        juce::String bar;
        juce::String beat;
        juce::String division;
        juce::String tick;
    };

    static constexpr int kMinWindowWidth = 1024;

    ControlBarModel() = delete;

    /** Every control the bar can show, in display order. */
    static const std::vector<ItemSpec>& catalog();
    static const ItemSpec* findSpec(const juce::String& id);

    static Layout layout(int width, int height, const Config& config = Config::defaults(), int scale = 1);

    /** Same as layout, with reservedRight pixels kept free at the far right for the More button. */
    static Layout layoutReserving(int width, int height, const Config& config, int scale, int reservedRight);

    /** Width of the More button that lists the hidden items; it sits after the right view zone. */
    static int moreButtonWidth(int scale = 1);

    static std::vector<LcdField> layoutLcd(juce::Rectangle<int> lcd, LcdMode mode, int scale = 1);

    /** Gap between the transport capsule and the LCD, and between the LCD and the modes. */
    static int lcdGap(int scale = 1);

    static int idealLcdWidth(LcdMode mode, int scale = 1);
    static int minLcdWidth(LcdMode mode, int scale = 1);

    static juce::String lcdModeId(LcdMode mode);
    static juce::String lcdModeName(LcdMode mode);
    static LcdMode lcdModeFromId(const juce::String& id);
    static std::vector<LcdMode> allLcdModes();

    /** Splits the session's "bar beat division tick" string. */
    static BeatsReadout splitBeats(const juce::String& barsBeatsTicks);

    /** Absolute time as h:mm:ss.mmm, the Kantus stand-in for Logic's SMPTE display. */
    static juce::String formatTime(double seconds);
};

} // namespace kantus
