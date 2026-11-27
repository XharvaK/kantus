#include "engine/PlayerLfo.h"

namespace kantus {

std::vector<PlayerEvent> playerLfoEvents(const BandContext& context,
                                         const PlayerLfoSpec& spec,
                                         double startBeat,
                                         double endBeat)
{
    juce::ignoreUnused(context, spec, startBeat, endBeat);
    return {};
}

} // namespace kantus
