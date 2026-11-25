#include "engine/commands/CommandModules.h"

#include "engine/commands/CommandSchemaHelpers.h"

namespace kantus {

// Player commands beyond the core insert/regenerate set: upgrades, inspection and
// the player-owned extras added by the Session Player streams.
void appendPlayerExtraSpecs(std::vector<CommandSpec>& list)
{
    using namespace commands;

    juce::ignoreUnused(list);
}

} // namespace kantus
