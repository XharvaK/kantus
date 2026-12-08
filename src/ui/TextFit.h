#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "engine/PerfUiCounters.h"

#include <array>
#include <cstdint>
#include <utility>

namespace kantus::text_fit {

/** The ellipsis Norma uses when text is cut. */
inline juce::String ellipsis()
{
    return juce::String::charToString(static_cast<juce::juce_wchar>(0x2026));
}

namespace detail {

// Fitted text is cached by text, width, font and cut mode, because paint asks for the same
// clip titles and strip names many times a second and every miss costs a binary search over
// glyph widths. The table is fixed so a lookup allocates nothing (plan 22 item E-06).
struct FitCacheEntry {
    bool used = false;
    juce::String text;
    juce::Font font { juce::FontOptions() };
    float maxWidth = 0.0f;
    bool cutInMiddle = false;
    juce::String result;
};

constexpr int kFitCacheBuckets = 64;
constexpr int kFitCacheWays = 4;

/** The fitted-text cache. A juce::Font and a juce::String must not be destroyed after the
    JUCE shutdown order began, so the table lives in a DeletedAtShutdown object that JUCE
    deletes before its own services stop (plan 22 item 2H-B11). */
struct FitCacheStore final : public juce::DeletedAtShutdown
{
    std::array<std::array<FitCacheEntry, kFitCacheWays>, kFitCacheBuckets> entries;
    std::array<std::uint8_t, kFitCacheBuckets> cursors {};
};

inline FitCacheStore& fitCacheStore()
{
    static FitCacheStore* store = new FitCacheStore();
    return *store;
}

inline std::array<std::array<FitCacheEntry, kFitCacheWays>, kFitCacheBuckets>& fitCache()
{
    return fitCacheStore().entries;
}

inline std::array<std::uint8_t, kFitCacheBuckets>& fitCacheCursors()
{
    return fitCacheStore().cursors;
}

inline int fitCacheBucketFor(const juce::String& text) noexcept
{
    return static_cast<int>(static_cast<std::uint32_t>(text.hashCode())
                            & static_cast<std::uint32_t>(kFitCacheBuckets - 1));
}

inline const juce::String* findCachedFit(const juce::String& text,
                                         const juce::Font& font,
                                         float maxWidth,
                                         bool cutInMiddle)
{
    auto& bucket = fitCache()[static_cast<std::size_t>(fitCacheBucketFor(text))];

    for (auto& slot : bucket) {
        if (!slot.used
            || slot.cutInMiddle != cutInMiddle
            || slot.maxWidth != maxWidth
            || !(slot.font == font))
            continue;

        if (slot.text == text)
            return &slot.result;
    }

    return nullptr;
}

inline void storeCachedFit(const juce::String& text,
                           const juce::Font& font,
                           float maxWidth,
                           bool cutInMiddle,
                           juce::String result)
{
    const int bucketIndex = fitCacheBucketFor(text);
    auto& bucket = fitCache()[static_cast<std::size_t>(bucketIndex)];
    auto& cursor = fitCacheCursors()[static_cast<std::size_t>(bucketIndex)];
    auto& slot = bucket[static_cast<std::size_t>(cursor)];
    cursor = static_cast<std::uint8_t>((cursor + 1) % kFitCacheWays);

    slot.used = true;
    slot.text = text;
    slot.font = font;
    slot.maxWidth = maxWidth;
    slot.cutInMiddle = cutInMiddle;
    slot.result = std::move(result);
}

} // namespace detail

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

    if (const auto* cached = detail::findCachedFit(text, font, maxWidth, false)) {
        if (counters.enabled)
            ++counters.cacheHits;
        return *cached;
    }

    if (counters.enabled)
        ++counters.cacheMisses;

    juce::String result;

    if (widthOf(font, text) <= maxWidth) {
        result = text;
    } else {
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

        result = low > 0 ? text.substring(0, low).trimEnd() + dots : juce::String();
    }

    detail::storeCachedFit(text, font, maxWidth, false, result);
    return result;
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

    if (const auto* cached = detail::findCachedFit(text, font, maxWidth, true)) {
        if (counters.enabled)
            ++counters.cacheHits;
        return *cached;
    }

    if (counters.enabled)
        ++counters.cacheMisses;

    juce::String result;

    if (widthOf(font, text) <= maxWidth) {
        result = text;
    } else {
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

        if (low == 0) {
            result = {};
        } else {
            const int head = (low + 1) / 2;
            const int tail = low - head;
            result = text.substring(0, head).trimEnd() + dots + text.substring(length - tail).trimStart();
        }
    }

    detail::storeCachedFit(text, font, maxWidth, true, result);
    return result;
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
