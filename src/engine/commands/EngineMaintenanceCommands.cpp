#include "engine/commands/CommandModules.h"

#include "engine/commands/CommandSchemaHelpers.h"

namespace kantus {

// engine maintenance commands such as autosave and freeze.
void appendEngineMaintenanceSpecs(std::vector<CommandSpec>& list)
{
    using namespace commands;

    juce::ignoreUnused(list);
}

} // namespace kantus
