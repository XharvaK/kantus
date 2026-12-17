#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <optional>

namespace kantus {

namespace te = tracktion;

/** Arrange pointer tools shared by the timeline UI and the command service. */
enum class ArrangeTool {
    pointer,
    pencil,
    eraser,
    scissors,
    join,
    mute,
    solo,
    marquee,
    fade
};

juce::StringArray arrangeToolNames();
juce::String arrangeToolToString(ArrangeTool);
std::optional<ArrangeTool> arrangeToolFromString(const juce::String&);

struct ToolSettings {
    ArrangeTool primary = ArrangeTool::pointer;
    ArrangeTool secondary = ArrangeTool::marquee;
};

/** Reads the persisted tools from the Edit state, defaulting when absent. */
ToolSettings loadToolSettings(const te::Edit&);
/** Writes the tools to the Edit state without adding an undo step. */
void saveToolSettings(te::Edit&, const ToolSettings&);

/** Arrange drag behaviour when a clip is moved or deleted. */
enum class DragModePolicy {
    overlap,
    noOverlap,
    xFade,
    shuffleLeft,
    shuffleRight
};

juce::StringArray dragModePolicyNames();
juce::String dragModePolicyToString(DragModePolicy);
std::optional<DragModePolicy> dragModePolicyFromString(const juce::String&);

/** Snap grid divisions, including Logic-style smart and triplet options. */
enum class SnapDivision {
    smart,
    bar,
    beat,
    eighth,
    sixteenth,
    thirtySecond,
    eighthTriplet,
    sixteenthTriplet,
    ticks,
    off
};

juce::StringArray snapDivisionNames();
juce::String snapDivisionToString(SnapDivision);
std::optional<SnapDivision> snapDivisionFromString(const juce::String&);
/** Division length in beats. Smart depends on the current zoom. Bar returns 4.0 as a
    sentinel; callers snap bar positions to real bar lengths from the tempo map. */
double snapDivisionBeatLength(SnapDivision, double pixelsPerBeat);

struct ArrangePreferences {
    DragModePolicy dragMode = DragModePolicy::overlap;
    SnapDivision snapDivision = SnapDivision::beat;
    bool snapRelative = true;
};

ArrangePreferences loadArrangePreferences(const te::Edit&);
void saveArrangePreferences(te::Edit&, const ArrangePreferences&);

} // namespace kantus
