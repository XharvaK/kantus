#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cstdint>
#include <functional>

namespace kantus {

/** Crisp Logic-Pro-inspired vector icon set for Kantus UI chrome. */
enum class KantusIcon {
    library,
    inspector,
    mixer,
    pianoRoll,
    rewind,
    stop,
    play,
    pause,
    record,
    cycle,
    metronome,
    countIn,
    lowLatency,
    undo,
    redo,
    settings,
    popOut,
    marquee,
    scissors,
    pointer,
    pencil,
    eraser,
    join,
    muteTool,
    soloTool,
    fadeTool,
    paperclip,
    lock,
    power,
    chevronDown,
    search,
    plus,
    automation,
    fastRewind,
    fastForward,
    listEditors,
    tuner,
    duplicate,
    komitesSpark,
    audioWaveform,
    busRouting,
    people,
    folder,
    songLanes,
    microphone
};

/** Returns true if the icon is designed to be solid-filled by default rather than stroked. */
bool isKantusIconFilled(KantusIcon icon) noexcept;

/** Builds a centered, aspect-preserving vector path for the requested icon inside bounds. */
juce::Path makeKantusIconPath(KantusIcon icon, juce::Rectangle<float> bounds);

/** Draws Auris's mark, the three inks of the studio overlapping: magenta, cyan and yellow. It is grey
    while Auris isn't there. */
void drawAurisMark(juce::Graphics& g, juce::Rectangle<float> area, const NormaLookAndFeel& laf, bool lit);

/** Renders the geometric Kantus studio emblem using Norma dark palette tokens. */
juce::Image createKantusAppIcon(int sizePx = 64);

/**
 * Norma-styled vector icon button supporting Logic-Pro-style segmented pill groups
 * and optional compact side labels (e.g. "Marquee").
 */
class VectorIconButton final : public juce::Button {
public:
    enum class SegmentPos {
        standalone,
        left,
        middle,
        right
    };

    VectorIconButton(const juce::String& name,
                     KantusIcon icon,
                     const NormaLookAndFeel& lookAndFeel);

    void setIcon(KantusIcon newIcon);
    void setActiveIcon(KantusIcon newActiveIcon);
    void clearActiveIcon();

    void setSegmentPosition(SegmentPos pos);
    void setActiveColors(std::uint32_t bgToken, std::uint32_t fgToken);

    /** Active colours that follow the live look: each source is read when the button paints, so an
        appearance switch updates it. Example: [](const NormaLookAndFeel& look) { return look.daw().meterSafe; } */
    using ColourSource = std::function<std::uint32_t(const NormaLookAndFeel&)>;
    void setActiveColorSources(ColourSource backgroundSource, ColourSource foregroundSource);
    void setStrokeOnly(bool shouldStrokeOnly);
    void setLabelText(const juce::String& text);

    KantusIcon getIcon() const noexcept { return icon; }
    SegmentPos getSegmentPosition() const noexcept { return segmentPos; }
    const juce::String& getLabelText() const noexcept { return labelText; }

protected:
    void paintButton(juce::Graphics& g,
                     bool shouldDrawButtonAsHighlighted,
                     bool shouldDrawButtonAsDown) override;

private:
    std::uint32_t activeBackground(const norma::kantus::ThemeColors& theme) const;
    std::uint32_t activeForeground(const norma::kantus::ThemeColors& theme) const;

    const NormaLookAndFeel& laf;
    KantusIcon icon;
    KantusIcon activeIcon;
    bool hasDistinctActiveIcon = false;
    SegmentPos segmentPos = SegmentPos::standalone;

    std::uint32_t activeBgToken = 0;
    std::uint32_t activeFgToken = 0;
    bool hasCustomActiveColors = false;
    ColourSource activeBgSource;
    ColourSource activeFgSource;

    bool strokeOnlyOverride = false;
    bool strokeOnlyValue = false;

    juce::String labelText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VectorIconButton)
};

} // namespace kantus
