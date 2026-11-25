#include "engine/commands/CommandModules.h"

#include "engine/commands/CommandSchemaHelpers.h"

namespace kantus {

// plugin hosting, multi-output and plugin manager commands.
void appendPluginHostingSpecs(std::vector<CommandSpec>& list)
{
    using namespace commands;

    juce::ignoreUnused(list);
}

} // namespace kantus
