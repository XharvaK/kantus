#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "tests/PerfUiSelfTests.h"

namespace kantus::text_fit {

/** The ellipsis Norma uses when text is cut. */
inline juce::String ellipsis()
{
    return juce::String::charToString(static_cast<juce::juce_wchar>(0x2026));
}

/** Width of text in the given font, in pixels. */
inline float widthOf(const juce::Font& font, const juce::String& text)
{
    auto& counters = perf_ui::textFitCounters();
    if (counters.enabled)
        ++counters.widthMeasurements;

    return juce::GlyphArrangement::getStringWidth(font, text);
}

/** Cuts text at the end with an ellipsis so it fits maxWidth. Never squeezes glyphs. */
inline juce::String endEllipsis(const juce::String& text, const juce::Font& font, float maxWidth)
{
    auto& counters = perf_ui::textFitCounters();
    if (counters.enabled)
        ++counters.fits;

    if (maxWidth <= 0.0f)
        return {};

    if (widthOf(font, text) <= maxWidth)
        return text;

    const auto dots = ellipsis();
    int low = 0;
    int high = text.length();
    while (low < high) {
        const int mid = (low + high + 1) / 2;
        if (widthOf(font, text.substring(0, mid).trimEnd() + dots) <= maxWidth)
            low = mid;
        else
            high = mid - 1;
    }

    return low > 0 ? text.substring(0, low).trimEnd() + dots : juce::String();
}

/** Cuts text in the middle with an ellipsis so both ends stay readable, for names such as
    "Lead Vocal Take 3" that differ at the end. Never squeezes glyphs. */
inline juce::String middleEllipsis(const juce::String& text, const juce::Font& font, float maxWidth)
{
    auto& counters = perf_ui::textFitCounters();
    if (counters.enabled)
        ++counters.fits;

    if (maxWidth <= 0.0f)
        return {};

    if (widthOf(font, text) <= maxWidth)
        return text;

    const auto dots = ellipsis();
    const int length = text.length();
    int low = 0;
    int high = length;
    while (low < high) {
        const int keep = (low + high + 1) / 2;
        const int head = (keep + 1) / 2;
        const int tail = keep - head;
        const auto candidate = text.substring(0, head).trimEnd() + dots + text.substring(length - tail).trimStart();
        if (widthOf(font, candidate) <= maxWidth)
            low = keep;
        else
            high = keep - 1;
    }

    if (low == 0)
        return {};

    const int head = (low + 1) / 2;
    const int tail = low - head;
    return text.substring(0, head).trimEnd() + dots + text.substring(length - tail).trimStart();
}

/** Draws one line of text in area with the graphics context's current font, cut with an
    ellipsis (at the end, or in the middle) instead of squeezed. */
inline void drawSingleLine(juce::Graphics& g, const juce::String& text, juce::Rectangle<int> area,
                           juce::Justification justification, bool cutInMiddle = false)
{
    const auto font = g.getCurrentFont();
    const auto width = static_cast<float>(area.getWidth());
    const auto fitted = cutInMiddle ? middleEllipsis(text, font, width) : endEllipsis(text, font, width);
    g.drawText(fitted, area, justification, false);
}

/** True when text needs cutting to fit maxWidth, so callers can offer the full text as a tooltip. */
inline bool isCut(const juce::String& text, const juce::Font& font, float maxWidth)
{
    return widthOf(font, text) > maxWidth;
}

} // namespace kantus::text_fit
