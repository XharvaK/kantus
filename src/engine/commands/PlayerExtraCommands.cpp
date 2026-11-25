#include "engine/commands/CommandModules.h"

#include "engine/commands/CommandSchemaHelpers.h"

namespace kantus {

// Player commands beyond the core insert/regenerate set: upgrades, inspection and
// the player-owned extras added by the Session Player streams.
void appendPlayerExtraSpecs(std::vector<CommandSpec>& list)
{
    using namespace commands;

    // Z2 hook proof only: removed before the Phase 0 push.
    list.push_back({ "test.z2.module_hook", "Z2 Module Hook", "read", "document",
                     objectSchema({}),
                     [](CommandService&, const juce::var&)
                     {
                         CommandResult result;
                         result.status = "applied";
                         return result;
                     } });
}

} // namespace kantus
