#pragma once

#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <cmath>

namespace kantus::controller_value {

namespace te = tracktion;

/** The engine keeps every controller in 14 bits: a pedal that is down is 127 * 128. People, and MIDI
    itself, count from 0 to 127. Pitch bend uses all 14 bits, and reads as a percentage up or down. */
struct Range {
    int lowest = 0;
    int highest = 127;
};

inline bool isPitchBend(int type) noexcept { return type == te::MidiControllerEvent::pitchWheelType; }

inline Range rangeOf(int type) noexcept { return isPitchBend(type) ? Range { -100, 100 } : Range {}; }

inline int toEngine(int type, int shown) noexcept
{
    const auto range = rangeOf(type);
    const int value = std::clamp(shown, range.lowest, range.highest);
    return isPitchBend(type) ? std::clamp(8192 + static_cast<int>(std::lround(value * 81.92)), 0, 16383) : value << 7;
}

inline int toShown(int type, int engineValue) noexcept
{
    const auto range = rangeOf(type);
    const int shown = isPitchBend(type) ? static_cast<int>(std::lround((engineValue - 8192) / 81.92)) : engineValue >> 7;
    return std::clamp(shown, range.lowest, range.highest);
}

inline int toShown(const te::MidiControllerEvent& event) noexcept { return toShown(event.getType(), event.getControllerValue()); }

} // namespace kantus::controller_value
