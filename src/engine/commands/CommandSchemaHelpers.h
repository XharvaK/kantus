#pragma once

#include "engine/CommandService.h"

#include <juce_core/juce_core.h>

#include <initializer_list>
#include <optional>
#include <utility>

namespace kantus::commands {

//==============================================================================
// Small JSON helpers. Everything the service publishes is built through these,
// so the result envelope, the schema and the argument validator agree.
//==============================================================================

juce::var makeObject();

void setProp(juce::var& target, const char* name, const juce::var& value);

juce::var makeArray();

void addToArray(juce::var& target, const juce::var& value);

juce::var stringArray(std::initializer_list<const char*> values);

juce::var argValue(const juce::var& args, const char* name);

bool hasArg(const juce::var& args, const char* name);

bool isNumericVar(const juce::var& value) noexcept;

bool varValuesEqual(const juce::var& a, const juce::var& b);

//==============================================================================
// JSON Schema builder (a small draft-shaped subset: type, properties, required,
// additionalProperties, enum, minimum, maximum, minLength, minItems, maxItems, items, anyOf).
//==============================================================================

juce::var typeSchema(const char* type);

juce::var stringSchema(int minLength = 0);

juce::var numberSchema(std::optional<double> minimum = std::nullopt,
                       std::optional<double> maximum = std::nullopt);

juce::var integerSchema(std::optional<int> minimum = std::nullopt,
                        std::optional<int> maximum = std::nullopt);

juce::var booleanSchema();

juce::var enumSchema(const char* type, std::initializer_list<const char*> values);

juce::var intEnumSchema(std::initializer_list<int> values);

juce::var arraySchema(const juce::var& itemSchema, int minItems = 0, int maxItems = 1000);

/** True when pathText or filename ends in one of the audio extensions agents may read. */
bool hasAudioFileExtension(const juce::String& pathText);

juce::var objectSchema(std::initializer_list<std::pair<const char*, juce::var>> properties,
                       std::initializer_list<const char*> required = {},
                       bool additionalProperties = false);

juce::var requiredBranch(std::initializer_list<const char*> names);

juce::var withAnyOf(juce::var schema, std::initializer_list<juce::var> branches);

//==============================================================================
// Result helpers
//==============================================================================

CommandResult rejectedResult(const juce::String& code, const juce::String& message);

CommandResult badArgsResult(const juce::String& message, const juce::String& path = {});

} // namespace kantus::commands
