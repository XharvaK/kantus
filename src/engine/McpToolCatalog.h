#pragma once

#include <juce_core/juce_core.h>

#include <vector>

namespace kantus::mcp {

/** One MCP tool and the CommandService ops it can run. */
struct ToolDefinition {
    juce::String name;
    juce::String title;
    juce::String description;
    juce::StringArray ops;
};

/** The tool catalog. Every op maps one-to-one to a CommandService id. Shared by the MCP
    server and the command wiring parity test, so a command cannot be added to the engine
    and silently missed by the agent surface. */
const std::vector<ToolDefinition>& toolDefinitions();

const ToolDefinition* findTool(const juce::String& name);

} // namespace kantus::mcp
