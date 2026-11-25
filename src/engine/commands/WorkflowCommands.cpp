#include "engine/commands/CommandModules.h"

#include "engine/commands/CommandSchemaHelpers.h"

namespace kantus {

// workflow commands such as templates, stacks and Smart Tempo.
void appendWorkflowSpecs(std::vector<CommandSpec>& list)
{
    using namespace commands;

    juce::ignoreUnused(list);
}

} // namespace kantus
