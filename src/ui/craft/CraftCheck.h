#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <optional>
#include <vector>

namespace kantus::craft {

/** One "id: description" line per craft check, plus a line on what the walk cannot see. */
juce::StringArray listChecks();

/**
    Runs the craft check (--craft-check) or the screenshot diff (--craft-diff).
    Returns the process exit code: 0 when clean, 1 when a fail line was written,
    2 for bad arguments. Every line of output goes through log.
*/
int runCraftCheckCommand(const juce::StringArray& args,
                         const std::function<void(const juce::String&)>& log);

namespace detail {

/** One problem found on a component. Bounds are in the MainComponent coordinate space. */
struct Finding {
    juce::String check;
    juce::String severity;
    juce::String path;
    juce::String type;
    juce::String text;
    juce::Rectangle<int> bounds;
    std::optional<double> value;
    std::optional<double> limit;
    juce::String message;
};

struct TreeReport {
    std::vector<Finding> findings;
    int checked = 0;
};

/** WCAG contrast ratio between two opaque colours, from 1:1 to 21:1. */
double contrastRatio(juce::Colour a, juce::Colour b) noexcept;

/** Runs every per-component check on the showing descendants of root. */
TreeReport checkComponentTree(juce::Component& root);

} // namespace detail

} // namespace kantus::craft
