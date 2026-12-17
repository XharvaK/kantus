#include "engine/commands/CommandSchemaHelpers.h"

namespace kantus::commands {

juce::var makeObject()
{
    return juce::var(new juce::DynamicObject());
}

void setProp(juce::var& target, const char* name, const juce::var& value)
{
    if (auto* obj = target.getDynamicObject())
        obj->setProperty(name, value);
}

juce::var makeArray()
{
    return juce::var(juce::Array<juce::var>());
}

void addToArray(juce::var& target, const juce::var& value)
{
    if (auto* array = target.getArray())
        array->add(value);
}

juce::var stringArray(std::initializer_list<const char*> values)
{
    juce::Array<juce::var> array;

    for (const auto* value : values)
        array.add(juce::String(value));

    return juce::var(array);
}

juce::var argValue(const juce::var& args, const char* name)
{
    if (auto* obj = args.getDynamicObject())
        return obj->getProperty(name);

    return {};
}

bool hasArg(const juce::var& args, const char* name)
{
    if (auto* obj = args.getDynamicObject())
        return obj->hasProperty(name);

    return false;
}

bool isNumericVar(const juce::var& value) noexcept
{
    return value.isInt() || value.isInt64() || value.isDouble();
}

bool varValuesEqual(const juce::var& a, const juce::var& b)
{
    if (a.isString() && b.isString())
        return a.toString() == b.toString();

    if (isNumericVar(a) && isNumericVar(b))
        return static_cast<double>(a) == static_cast<double>(b);

    if (a.isBool() && b.isBool())
        return static_cast<bool>(a) == static_cast<bool>(b);

    return a == b;
}

juce::var typeSchema(const char* type)
{
    auto schema = makeObject();
    setProp(schema, "type", type);
    return schema;
}

juce::var stringSchema(int minLength)
{
    auto schema = typeSchema("string");

    if (minLength > 0)
        setProp(schema, "minLength", minLength);

    return schema;
}

juce::var numberSchema(std::optional<double> minimum,
                       std::optional<double> maximum)
{
    auto schema = typeSchema("number");

    if (minimum.has_value())
        setProp(schema, "minimum", *minimum);

    if (maximum.has_value())
        setProp(schema, "maximum", *maximum);

    return schema;
}

juce::var integerSchema(std::optional<int> minimum,
                        std::optional<int> maximum)
{
    auto schema = typeSchema("integer");

    if (minimum.has_value())
        setProp(schema, "minimum", *minimum);

    if (maximum.has_value())
        setProp(schema, "maximum", *maximum);

    return schema;
}

juce::var booleanSchema()
{
    return typeSchema("boolean");
}

juce::var enumSchema(const char* type, std::initializer_list<const char*> values)
{
    auto schema = typeSchema(type);
    juce::Array<juce::var> options;

    for (const auto* value : values)
        options.add(juce::String(value));

    setProp(schema, "enum", juce::var(options));
    return schema;
}

juce::var intEnumSchema(std::initializer_list<int> values)
{
    auto schema = typeSchema("integer");
    juce::Array<juce::var> options;

    for (const int value : values)
        options.add(value);

    setProp(schema, "enum", juce::var(options));
    return schema;
}

juce::var arraySchema(const juce::var& itemSchema, int minItems, int maxItems)
{
    auto schema = typeSchema("array");
    setProp(schema, "items", itemSchema);

    if (minItems > 0)
        setProp(schema, "minItems", minItems);

    if (maxItems > 0)
        setProp(schema, "maxItems", maxItems);

    return schema;
}

bool hasAudioFileExtension(const juce::String& pathText)
{
    const auto extension = juce::File(pathText).getFileExtension().toLowerCase();

    return extension == ".wav" || extension == ".aif" || extension == ".aiff"
           || extension == ".flac" || extension == ".mp3" || extension == ".ogg"
           || extension == ".m4a";
}

juce::var objectSchema(std::initializer_list<std::pair<const char*, juce::var>> properties,
                       std::initializer_list<const char*> required,
                       bool additionalProperties)
{
    auto schema = typeSchema("object");
    auto props = makeObject();
    juce::Array<juce::var> requiredNames;

    for (const auto& entry : properties)
        setProp(props, entry.first, entry.second);

    for (const auto* name : required)
        requiredNames.add(juce::String(name));

    setProp(schema, "properties", props);
    setProp(schema, "additionalProperties", additionalProperties);

    if (! requiredNames.isEmpty())
        setProp(schema, "required", juce::var(requiredNames));

    return schema;
}

juce::var requiredBranch(std::initializer_list<const char*> names)
{
    auto branch = makeObject();
    setProp(branch, "required", stringArray(names));
    return branch;
}

juce::var withAnyOf(juce::var schema, std::initializer_list<juce::var> branches)
{
    juce::Array<juce::var> list;

    for (const auto& branch : branches)
        list.add(branch);

    setProp(schema, "anyOf", juce::var(list));
    return schema;
}

CommandResult rejectedResult(const juce::String& code, const juce::String& message)
{
    CommandResult result;
    result.status = "rejected";
    result.errorCode = code;
    result.errorMessage = message;
    return result;
}

CommandResult badArgsResult(const juce::String& message, const juce::String& path)
{
    auto result = rejectedResult("rejected.bad_args", message);

    if (path.isNotEmpty())
    {
        auto readback = makeObject();
        setProp(readback, "path", path);
        result.readback = readback;
    }

    return result;
}

} // namespace kantus::commands
