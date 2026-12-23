#include "engine/SongRepair.h"

#include "engine/ControllerValue.h"

#include <cmath>
#include <optional>
#include <vector>

namespace kantus::song_repair {
namespace {

constexpr double kLongestSong = 48.0 * 60.0 * 60.0; // seconds, the engine's own limit
constexpr double kMostBeats = kLongestSong * 5.0;   // that long at 300 bpm

struct Rule {
    const char* type;     ///< the element, or "clip" for every kind of region
    const char* property;
    double lowest;
    double highest;
    double otherwise;     ///< used where the value is no number, or makes no sense at all
    bool whole = false;
};

const std::vector<Rule>& rules()
{
    static const std::vector<Rule> all {
        { "clip", "start", 0.0, kLongestSong, 0.0 },
        { "clip", "length", 0.0, kLongestSong, 1.0 },
        { "clip", "offset", -kLongestSong, kLongestSong, 0.0 },
        { "clip", "speed", 0.01, 100.0, 1.0 },
        { "clip", "loopStart", -kLongestSong, kLongestSong, 0.0 },
        { "clip", "loopLength", 0.0, kLongestSong, 0.0 },
        { "clip", "loopStartBeats", -kMostBeats, kMostBeats, 0.0 },
        { "clip", "loopLengthBeats", 0.0, kMostBeats, 0.0 },
        { "clip", "fadeIn", 0.0, kLongestSong, 0.0 },
        { "clip", "fadeOut", 0.0, kLongestSong, 0.0 },
        { "TEMPO", "startBeat", 0.0, kMostBeats, 0.0 },
        { "TEMPO", "bpm", 20.0, 300.0, 120.0 },
        { "TEMPO", "curve", -1.0, 1.0, 1.0 },
        { "TIMESIG", "startBeat", 0.0, kMostBeats, 0.0 },
        { "TIMESIG", "numerator", 1.0, 99.0, 4.0, true },
        { "TIMESIG", "denominator", 1.0, 64.0, 4.0, true },
        { "PITCH", "startBeat", 0.0, kMostBeats, 0.0 },
        { "PITCH", "pitch", 0.0, 127.0, 60.0, true },
        { "TRANSPORT", "position", 0.0, kLongestSong, 0.0 },
        { "TRANSPORT", "start", 0.0, kLongestSong, 0.0 },
        { "TRANSPORT", "loopPoint1", 0.0, kLongestSong, 0.0 },
        { "TRANSPORT", "loopPoint2", 0.0, kLongestSong, 0.0 },
        { "NOTE", "p", 0.0, 127.0, 60.0, true },
        { "NOTE", "v", 0.0, 127.0, 100.0, true },
        { "NOTE", "b", -kMostBeats, kMostBeats, 0.0 },
        { "NOTE", "l", 0.0, kMostBeats, 0.25 },
        { "CONTROL", "b", -kMostBeats, kMostBeats, 0.0 },
        { "POINT", "t", -kMostBeats, kMostBeats, 0.0 },
        { "SIDECHAINCONNECTION", "srcChan", 0.0, 63.0, 0.0, true },
        { "SIDECHAINCONNECTION", "dstChan", 0.0, 63.0, 0.0, true },
    };
    return all;
}

/** The number a value says, or nothing where it is no number. */
std::optional<double> numberIn(const juce::var& value)
{
    if (! value.isString()) {
        const auto number = static_cast<double>(value);
        return std::isfinite(number) ? std::optional(number) : std::nullopt;
    }

    const auto text = value.toString().trim();
    if (text.isEmpty() || ! text.containsOnly("0123456789+-.eE"))
        return std::nullopt;
    const auto number = text.getDoubleValue();
    return std::isfinite(number) ? std::optional(number) : std::nullopt;
}

bool isClip(const juce::ValueTree& tree)
{
    const auto type = tree.getType().toString();
    return type.endsWith("CLIP") && type != "CLIP";
}

int putRightHere(juce::ValueTree& tree)
{
    int wrong = 0;
    const bool clip = isClip(tree);

    for (const auto& rule : rules()) {
        const juce::Identifier property(rule.property);
        if (! (juce::String(rule.type) == "clip" ? clip : tree.hasType(rule.type)) || ! tree.hasProperty(property))
            continue;

        const auto number = numberIn(tree[property]);
        // Rounding may leave a hair less than nothing, and the engine copes with that.
        if (number.has_value() && *number >= rule.lowest - 1.0e-6 && *number <= rule.highest + 1.0e-6)
            continue;

        // 128 becomes 127, but a length of -1 or of a million years says nothing about the real one.
        const bool justOver = number.has_value() && *number > rule.highest && *number < 2.0 * rule.highest;
        const double right = justOver ? rule.highest : rule.otherwise;
        tree.setProperty(property, rule.whole ? juce::var(juce::roundToInt(right)) : juce::var(right), nullptr);
        ++wrong;
    }

    // Earlier versions drew and typed controllers as 0 to 127 where the engine counts in steps of 128, so
    // they played as nothing. A recorded one is never less than a whole step.
    if (tree.hasType("CONTROL"))
        if (const int value = tree["val"]; value > 0 && value < 128 && ! controller_value::isPitchBend(tree["type"])) {
            tree.setProperty("val", controller_value::toEngine(tree["type"], value), nullptr);
        }

    // What a plugin can't read as a number, it finds in its own defaults.
    if (tree.hasType("PLUGIN"))
        for (int i = tree.getNumProperties(); --i >= 0;) {
            const auto property = tree.getPropertyName(i);
            const auto value = tree[property].toString().trim().trimCharactersAtStart("+-").toLowerCase();
            if ((value == "nan" || value == "inf") && ! property.toString().containsIgnoreCase("name")) {
                tree.removeProperty(property, nullptr);
                ++wrong;
            }
        }

    return wrong;
}

} // namespace

int putRight(juce::ValueTree& song)
{
    int wrong = putRightHere(song);
    for (auto child : song)
        wrong += putRight(child);
    return wrong;
}

} // namespace kantus::song_repair
