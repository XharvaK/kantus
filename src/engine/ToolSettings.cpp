#include "engine/ToolSettings.h"

namespace kantus {

namespace {

const juce::Identifier kPrimaryToolProperty("kantusPrimaryTool");
const juce::Identifier kSecondaryToolProperty("kantusSecondaryTool");
const juce::Identifier kDragModeProperty("kantusDragMode");
const juce::Identifier kSnapDivisionProperty("kantusSnapDivision");
const juce::Identifier kSnapRelativeProperty("kantusSnapRelative");

} // namespace

juce::StringArray arrangeToolNames()
{
    return { "pointer", "pencil", "eraser", "scissors", "join", "mute", "solo", "marquee", "fade" };
}

juce::String arrangeToolToString(ArrangeTool tool)
{
    switch (tool) {
        case ArrangeTool::pointer: return "pointer";
        case ArrangeTool::pencil: return "pencil";
        case ArrangeTool::eraser: return "eraser";
        case ArrangeTool::scissors: return "scissors";
        case ArrangeTool::join: return "join";
        case ArrangeTool::mute: return "mute";
        case ArrangeTool::solo: return "solo";
        case ArrangeTool::marquee: return "marquee";
        case ArrangeTool::fade: return "fade";
    }

    return "pointer";
}

std::optional<ArrangeTool> arrangeToolFromString(const juce::String& text)
{
    const auto lower = text.trim().toLowerCase();

    if (lower == "pointer" || lower == "arrow" || lower == "select")
        return ArrangeTool::pointer;
    if (lower == "pencil")
        return ArrangeTool::pencil;
    if (lower == "eraser")
        return ArrangeTool::eraser;
    if (lower == "scissors" || lower == "scissor" || lower == "split")
        return ArrangeTool::scissors;
    if (lower == "join" || lower == "glue")
        return ArrangeTool::join;
    if (lower == "mute")
        return ArrangeTool::mute;
    if (lower == "solo")
        return ArrangeTool::solo;
    if (lower == "marquee" || lower == "selectRange")
        return ArrangeTool::marquee;
    if (lower == "fade")
        return ArrangeTool::fade;

    return std::nullopt;
}

ToolSettings loadToolSettings(const te::Edit& edit)
{
    ToolSettings settings;

    if (auto tool = arrangeToolFromString(edit.state.getProperty(kPrimaryToolProperty).toString()))
        settings.primary = *tool;

    if (auto tool = arrangeToolFromString(edit.state.getProperty(kSecondaryToolProperty).toString()))
        settings.secondary = *tool;

    return settings;
}

void saveToolSettings(te::Edit& edit, const ToolSettings& settings)
{
    edit.state.setProperty(kPrimaryToolProperty, arrangeToolToString(settings.primary), nullptr);
    edit.state.setProperty(kSecondaryToolProperty, arrangeToolToString(settings.secondary), nullptr);
}

juce::StringArray dragModePolicyNames()
{
    return { "overlap", "noOverlap", "xFade", "shuffleLeft", "shuffleRight" };
}

juce::String dragModePolicyToString(DragModePolicy policy)
{
    switch (policy) {
        case DragModePolicy::overlap: return "overlap";
        case DragModePolicy::noOverlap: return "noOverlap";
        case DragModePolicy::xFade: return "xFade";
        case DragModePolicy::shuffleLeft: return "shuffleLeft";
        case DragModePolicy::shuffleRight: return "shuffleRight";
    }

    return "overlap";
}

std::optional<DragModePolicy> dragModePolicyFromString(const juce::String& text)
{
    const auto lower = text.trim().toLowerCase();

    if (lower == "overlap")
        return DragModePolicy::overlap;
    if (lower == "nooverlap" || lower == "no-overlap" || lower == "no_overlap")
        return DragModePolicy::noOverlap;
    if (lower == "xfade" || lower == "crossfade")
        return DragModePolicy::xFade;
    if (lower == "shuffleleft" || lower == "shuffle-left")
        return DragModePolicy::shuffleLeft;
    if (lower == "shuffleright" || lower == "shuffle-right")
        return DragModePolicy::shuffleRight;

    return std::nullopt;
}

juce::StringArray snapDivisionNames()
{
    return { "smart", "bar", "beat", "1/8", "1/16", "1/32", "1/8T", "1/16T", "ticks", "off" };
}

juce::String snapDivisionToString(SnapDivision division)
{
    switch (division) {
        case SnapDivision::smart: return "smart";
        case SnapDivision::bar: return "bar";
        case SnapDivision::beat: return "beat";
        case SnapDivision::eighth: return "1/8";
        case SnapDivision::sixteenth: return "1/16";
        case SnapDivision::thirtySecond: return "1/32";
        case SnapDivision::eighthTriplet: return "1/8T";
        case SnapDivision::sixteenthTriplet: return "1/16T";
        case SnapDivision::ticks: return "ticks";
        case SnapDivision::off: return "off";
    }

    return "beat";
}

std::optional<SnapDivision> snapDivisionFromString(const juce::String& text)
{
    const auto lower = text.trim().toLowerCase();

    if (lower == "smart")
        return SnapDivision::smart;
    if (lower == "bar")
        return SnapDivision::bar;
    if (lower == "beat")
        return SnapDivision::beat;
    if (lower == "1/8" || lower == "eighth")
        return SnapDivision::eighth;
    if (lower == "1/16" || lower == "sixteenth")
        return SnapDivision::sixteenth;
    if (lower == "1/32" || lower == "thirtysecond" || lower == "thirty-second")
        return SnapDivision::thirtySecond;
    if (lower == "1/8t" || lower == "eighthtriplet" || lower == "eighth-triplet")
        return SnapDivision::eighthTriplet;
    if (lower == "1/16t" || lower == "sixteenthtriplet" || lower == "sixteenth-triplet")
        return SnapDivision::sixteenthTriplet;
    if (lower == "ticks" || lower == "tick")
        return SnapDivision::ticks;
    if (lower == "off" || lower == "none")
        return SnapDivision::off;

    return std::nullopt;
}

double snapDivisionBeatLength(SnapDivision division, double pixelsPerBeat)
{
    switch (division) {
        case SnapDivision::smart:
            if (pixelsPerBeat < 24.0)
                return 4.0;
            if (pixelsPerBeat < 72.0)
                return 1.0;
            return 0.25;
        // Bar is a sentinel value: the arrange timeline resolves real bar lengths from the tempo map.
        case SnapDivision::bar: return 4.0;
        case SnapDivision::beat: return 1.0;
        case SnapDivision::eighth: return 0.5;
        case SnapDivision::sixteenth: return 0.25;
        case SnapDivision::thirtySecond: return 0.125;
        case SnapDivision::eighthTriplet: return 1.0 / 3.0;
        case SnapDivision::sixteenthTriplet: return 1.0 / 6.0;
        case SnapDivision::ticks: return 1.0 / 960.0;
        case SnapDivision::off: return 0.0;
    }

    return 1.0;
}

ArrangePreferences loadArrangePreferences(const te::Edit& edit)
{
    ArrangePreferences preferences;

    if (auto policy = dragModePolicyFromString(edit.state.getProperty(kDragModeProperty).toString()))
        preferences.dragMode = *policy;

    if (auto division = snapDivisionFromString(edit.state.getProperty(kSnapDivisionProperty).toString()))
        preferences.snapDivision = *division;

    if (edit.state.hasProperty(kSnapRelativeProperty))
        preferences.snapRelative = static_cast<bool>(edit.state.getProperty(kSnapRelativeProperty));

    return preferences;
}

void saveArrangePreferences(te::Edit& edit, const ArrangePreferences& preferences)
{
    edit.state.setProperty(kDragModeProperty, dragModePolicyToString(preferences.dragMode), nullptr);
    edit.state.setProperty(kSnapDivisionProperty, snapDivisionToString(preferences.snapDivision), nullptr);
    edit.state.setProperty(kSnapRelativeProperty, preferences.snapRelative, nullptr);
}

} // namespace kantus
