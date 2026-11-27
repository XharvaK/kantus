#include "engine/PlayerLfo.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace kantus {

namespace {

constexpr double kStepBeats = 0.125; // one 32nd note
constexpr double kTwoPi = 6.28318530717958647692;

double positiveRate(double rate) noexcept
{
    return rate > 0.0 ? rate : 1.0;
}

double wrapped(double phase) noexcept
{
    return phase - std::floor(phase);
}

double shapeAt(PlayerLfoShape shape, double phase, std::uint32_t seed, std::int64_t step)
{
    switch (shape) {
        case PlayerLfoShape::sine:
            return std::sin(wrapped(phase) * kTwoPi);

        case PlayerLfoShape::triangle:
            // -1 at the phase start, +1 halfway through.
            return 1.0 - 4.0 * std::abs(wrapped(phase) - 0.5);

        case PlayerLfoShape::saw:
            return 2.0 * wrapped(phase) - 1.0;

        case PlayerLfoShape::square:
            return wrapped(phase) < 0.5 ? 1.0 : -1.0;

        case PlayerLfoShape::random: {
            const auto value = players::unit(seed, static_cast<std::uint32_t>(step),
                                             players::tag("lfoRandom"));
            return value * 2.0 - 1.0;
        }
    }

    return 0.0;
}

double phaseAt(const BandContext& context, const PlayerLfoSpec& spec, double beat)
{
    const double rate = positiveRate(spec.rate);

    switch (spec.sync) {
        case PlayerLfoSync::region:
            return (beat / std::max(context.regionLengthBeats, 1.0e-9)) * rate;

        case PlayerLfoSync::chord: {
            const auto& chord = context.chordAt(beat);
            const double length = std::max(chord.lengthBeats(), 1.0e-9);
            const double offset = std::max(0.0, beat - chord.startBeat);
            return (offset / length) * rate;
        }

        case PlayerLfoSync::beats:
            return (beat / std::max(context.beatsPerBar(), 1.0e-9)) * rate;

        case PlayerLfoSync::free:
            return (beat * 60.0 / std::max(context.pocket.bpm, 1.0e-9)) * rate;

        case PlayerLfoSync::random:
            return (beat / std::max(context.regionLengthBeats, 1.0e-9)) * rate
                   + players::unit(spec.seed, players::tag("lfoPhase"));
    }

    return 0.0;
}

} // namespace

std::vector<PlayerEvent> playerLfoEvents(const BandContext& context,
                                         const PlayerLfoSpec& spec,
                                         double startBeat,
                                         double endBeat)
{
    std::vector<PlayerEvent> events;

    if (endBeat <= startBeat || spec.controller < 0 || spec.controller > 127)
        return events;

    const int depth = std::clamp(std::abs(spec.depth), 0, 127);
    const int centre = std::clamp(spec.centre, 0, 127);

    const auto firstStep = static_cast<std::int64_t>(std::ceil(startBeat / kStepBeats - 1.0e-9));
    const auto endStep = static_cast<std::int64_t>(std::ceil(endBeat / kStepBeats - 1.0e-9));

    int lastValue = -1;

    for (auto step = firstStep; step < endStep; ++step) {
        const double beat = static_cast<double>(step) * kStepBeats;
        const double shape = shapeAt(spec.shape, phaseAt(context, spec, beat), spec.seed, step);
        const int value = std::clamp(centre + static_cast<int>(std::lround(depth * shape)), 0, 127);

        // A CC holds its value, so a point that moves it by less than 1 is dropped.
        if (lastValue >= 0 && value == lastValue)
            continue;

        PlayerEvent event;
        event.kind = PlayerEvent::Kind::controller;
        event.pitch = spec.controller;
        event.startBeats = beat;
        event.lengthBeats = kStepBeats;
        event.value = value;
        event.channel = spec.channel;
        event.articulation = "lfo";
        events.push_back(event);
        lastValue = value;
    }

    return events;
}

} // namespace kantus
