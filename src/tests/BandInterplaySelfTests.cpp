#include "tests/BandInterplaySelfTests.h"

#include "engine/PlayerLfo.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace kantus::tests {

namespace {

int minValue(const std::vector<PlayerEvent>& events)
{
    int value = 127;

    for (const auto& event : events)
        value = std::min(value, event.value);

    return value;
}

int maxValue(const std::vector<PlayerEvent>& events)
{
    int value = 0;

    for (const auto& event : events)
        value = std::max(value, event.value);

    return value;
}

std::vector<int> distinctValues(const std::vector<PlayerEvent>& events)
{
    std::vector<int> values;

    for (const auto& event : events)
        if (std::find(values.begin(), values.end(), event.value) == values.end())
            values.push_back(event.value);

    std::sort(values.begin(), values.end());
    return values;
}

bool onlyControllerEvents(const std::vector<PlayerEvent>& events, int controller)
{
    for (const auto& event : events) {
        if (event.kind != PlayerEvent::Kind::controller || event.pitch != controller
            || event.value < 0 || event.value > 127)
            return false;
    }

    return true;
}

bool onTheOneThirtySecondGrid(const std::vector<PlayerEvent>& events)
{
    for (const auto& event : events) {
        const double steps = event.startBeats * 32.0;

        if (std::abs(steps - std::round(steps)) > 1.0e-9)
            return false;
    }

    return true;
}

} // namespace

void runBandInterplaySelfTests(const CheckFn& check)
{
    // 2M-03: the shared decisions start neutral, so every player behaves as before.
    const BandDecisions neutral;

    check("2M-03 BandDecisions defaults are neutral",
          neutral.isEmpty() && neutral.pushIntoSection.empty() && neutral.fillOwner.empty()
              && neutral.fillSpans.empty() && neutral.layOut.empty()
              && neutral.accentMap.empty() && neutral.drumBarVelocity.empty());

    BandContext context;
    context.regionLengthBeats = 4.0;
    context.pocket.bpm = 120.0;
    context.pocket.beatsPerBar = 4;

    PlayerLfoSpec spec;
    spec.sync = PlayerLfoSync::beats;
    spec.controller = 74;
    spec.centre = 64;
    spec.depth = 63;
    spec.rate = 1.0;
    spec.seed = 7;

    spec.shape = PlayerLfoShape::sine;
    const auto sine = playerLfoEvents(context, spec, 0.0, 4.0);

    check("2M-03 PlayerLfo sine starts at the centre, rises and falls inside one bar",
          sine.size() > 2 && !sine.empty() && sine.front().value == 64
              && maxValue(sine) >= 126 && minValue(sine) <= 2
              && onlyControllerEvents(sine, 74) && onTheOneThirtySecondGrid(sine));

    spec.shape = PlayerLfoShape::triangle;
    const auto triangle = playerLfoEvents(context, spec, 0.0, 4.0);

    check("2M-03 PlayerLfo triangle reaches both rails and differs from sine",
          triangle.size() > 2 && triangle.front().value == 1
              && maxValue(triangle) >= 126 && minValue(triangle) <= 2
              && playerEventsToCanonicalText(triangle)
                     != playerEventsToCanonicalText(sine));

    spec.shape = PlayerLfoShape::saw;
    const auto saw = playerLfoEvents(context, spec, 0.0, 4.0);

    check("2M-03 PlayerLfo saw ramps from the bottom rail to near the top",
          saw.size() > 2 && saw.front().value <= 2 && saw.back().value >= 120
              && onlyControllerEvents(saw, 74));

    spec.shape = PlayerLfoShape::square;
    const auto square = playerLfoEvents(context, spec, 0.0, 4.0);
    const auto squareLevels = distinctValues(square);

    check("2M-03 PlayerLfo square holds two rails and thins to its transitions",
          square.size() >= 2 && square.size() <= 4 && squareLevels.size() == 2
              && squareLevels.front() <= 2 && squareLevels.back() >= 126);

    spec.shape = PlayerLfoShape::random;
    const auto random = playerLfoEvents(context, spec, 0.0, 4.0);
    const auto randomAgain = playerLfoEvents(context, spec, 0.0, 4.0);

    check("2M-03 PlayerLfo random is coordinate keyed and varied",
          random.size() >= 8 && distinctValues(random).size() >= 8
              && playerEventsToCanonicalText(random)
                     == playerEventsToCanonicalText(randomAgain)
              && onlyControllerEvents(random, 74));

    bool syncOk = true;

    for (const auto sync : { PlayerLfoSync::region, PlayerLfoSync::chord, PlayerLfoSync::beats,
                             PlayerLfoSync::free, PlayerLfoSync::random }) {
        spec.shape = PlayerLfoShape::sine;
        spec.sync = sync;
        const auto first = playerLfoEvents(context, spec, 0.0, 4.0);
        const auto second = playerLfoEvents(context, spec, 0.0, 4.0);

        syncOk = syncOk && !first.empty() && onlyControllerEvents(first, 74)
                 && playerEventsToCanonicalText(first) == playerEventsToCanonicalText(second);
    }

    check("2M-03 PlayerLfo writes every sync mode deterministically", syncOk);

    // A depth of 0 never moves the controller, so only the first point is written.
    spec.sync = PlayerLfoSync::beats;
    spec.shape = PlayerLfoShape::sine;
    spec.depth = 0;
    const auto flat = playerLfoEvents(context, spec, 0.0, 4.0);

    check("2M-03 PlayerLfo thins points whose change is under 1",
          flat.size() == 1 && flat.front().value == 64 && flat.front().startBeats == 0.0);
}

} // namespace kantus::tests
