#include "engine/CommandService.h"

#include "engine/AudioAnalysis.h"
#include "engine/AudioSession.h"
#include "engine/ExportController.h"
#include "engine/ProjectController.h"
#include "engine/RegionController.h"
#include "engine/SessionSafety.h"
#include "engine/SessionStateSerializer.h"
#include "engine/TempoMapController.h"

#include <juce_events/juce_events.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <exception>
#include <map>
#include <memory>
#include <optional>
#include <thread>
#include <utility>
#include <vector>

namespace kantus {

namespace te = tracktion;

namespace {

//==============================================================================
// Small JSON helpers. Everything the service publishes is built through these,
// so the result envelope, the schema and the argument validator agree.
//==============================================================================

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

//==============================================================================
// JSON Schema builder (a small draft-shaped subset: type, properties, required,
// additionalProperties, enum, minimum, maximum, minLength, minItems, items, anyOf).
//==============================================================================

juce::var typeSchema(const char* type)
{
    auto schema = makeObject();
    setProp(schema, "type", type);
    return schema;
}

juce::var stringSchema(int minLength = 0)
{
    auto schema = typeSchema("string");

    if (minLength > 0)
        setProp(schema, "minLength", minLength);

    return schema;
}

juce::var numberSchema(std::optional<double> minimum = std::nullopt,
                       std::optional<double> maximum = std::nullopt)
{
    auto schema = typeSchema("number");

    if (minimum.has_value())
        setProp(schema, "minimum", *minimum);

    if (maximum.has_value())
        setProp(schema, "maximum", *maximum);

    return schema;
}

juce::var integerSchema(std::optional<int> minimum = std::nullopt,
                        std::optional<int> maximum = std::nullopt)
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

juce::var enumSchema(const char* type, std::initializer_list<const char*> values){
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

juce::var arraySchema(const juce::var& itemSchema, int minItems = 0)
{
    auto schema = typeSchema("array");
    setProp(schema, "items", itemSchema);

    if (minItems > 0)
        setProp(schema, "minItems", minItems);

    return schema;
}

juce::var objectSchema(std::initializer_list<std::pair<const char*, juce::var>> properties,
                       std::initializer_list<const char*> required = {},
                       bool additionalProperties = false)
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

//==============================================================================
// Minimal schema validator. It validates the same JSON Schema the service
// publishes, so schema.list can never drift from accepted arguments.
//==============================================================================

struct ValidationError {
    juce::String path;
    juce::String message;
};

bool validationFailure(ValidationError& error, const juce::String& path, const juce::String& reason)
{
    error.path = path;
    error.message = path.isEmpty() ? reason : (path + ": " + reason);
    return false;
}

bool valueMatchesType(const juce::var& value, const juce::String& type)
{
    if (type == "object")  return value.isObject();
    if (type == "array")   return value.isArray();
    if (type == "string")  return value.isString();
    if (type == "boolean") return value.isBool();
    if (type == "number")  return isNumericVar(value);

    if (type == "integer")
    {
        if (value.isInt() || value.isInt64())
            return true;

        if (value.isDouble())
        {
            const double number = static_cast<double>(value);
            return std::isfinite(number) && std::floor(number) == number;
        }

        return false;
    }

    return true;
}

bool validateValue(const juce::var& value,
                   const juce::var& schema,
                   const juce::String& path,
                   ValidationError& error)
{
    auto* schemaObject = schema.getDynamicObject();

    if (schemaObject == nullptr)
        return true;

    if (schemaObject->hasProperty("type"))
    {
        const auto type = schemaObject->getProperty("type").toString();

        if (! valueMatchesType(value, type))
            return validationFailure(error, path, "expected " + type);
    }

    if (schemaObject->hasProperty("enum"))
    {
        bool matched = false;

        if (auto* allowed = schemaObject->getProperty("enum").getArray())
        {
            for (const auto& option : *allowed)
            {
                if (varValuesEqual(option, value))
                {
                    matched = true;
                    break;
                }
            }
        }

        if (! matched)
            return validationFailure(error, path, "expected one of the allowed values");
    }

    if (isNumericVar(value))
    {
        const double number = static_cast<double>(value);

        if (schemaObject->hasProperty("minimum")
            && number < static_cast<double>(schemaObject->getProperty("minimum")))
            return validationFailure(error, path,
                                     "must be >= " + schemaObject->getProperty("minimum").toString());

        if (schemaObject->hasProperty("maximum")
            && number > static_cast<double>(schemaObject->getProperty("maximum")))
            return validationFailure(error, path,
                                     "must be <= " + schemaObject->getProperty("maximum").toString());
    }

    if (value.isString() && schemaObject->hasProperty("minLength"))
    {
        const int minimumLength = static_cast<int>(schemaObject->getProperty("minLength"));

        if (value.toString().length() < minimumLength)
            return validationFailure(error, path,
                                     "must be at least " + juce::String(minimumLength) + " character(s)");
    }

    if (value.isArray())
    {
        auto* array = value.getArray();
        auto* itemSchema = schemaObject->getProperty("items").getDynamicObject();

        if (array != nullptr && schemaObject->hasProperty("minItems")
            && array->size() < static_cast<int>(schemaObject->getProperty("minItems")))
            return validationFailure(error, path,
                                     "must contain at least "
                                         + schemaObject->getProperty("minItems").toString() + " item(s)");

        if (array != nullptr && itemSchema != nullptr)
        {
            for (int i = 0; i < array->size(); ++i)
            {
                const auto childPath = path + "[" + juce::String(i) + "]";

                if (! validateValue(array->getUnchecked(i), juce::var(itemSchema), childPath, error))
                    return false;
            }
        }
    }

    if (schemaObject->hasProperty("required") && ! value.isObject())
        return validationFailure(error, path, "expected object");

    // JUCE represents an Array<var> with the object flag set as well, but
    // getDynamicObject() is null for it. Treat arrays as arrays only, or the
    // object branch below dereferences null for every array argument.
    if (value.isObject() && ! value.isArray())
    {
        auto* object = value.getDynamicObject();
        if (object == nullptr)
            return validationFailure(error, path, "expected object");

        auto* properties = schemaObject->getProperty("properties").getDynamicObject();
        const bool additionalAllowed = schemaObject->hasProperty("additionalProperties")
                                       && static_cast<bool>(schemaObject->getProperty("additionalProperties"));

        if (schemaObject->hasProperty("required"))
        {
            if (auto* required = schemaObject->getProperty("required").getArray())
            {
                for (const auto& nameVar : *required)
                {
                    const auto name = nameVar.toString();

                    if (! object->hasProperty(name))
                    {
                        const auto childPath = path.isEmpty() ? name : (path + "." + name);
                        return validationFailure(error, childPath, "is required");
                    }
                }
            }
        }

        for (const auto& property : object->getProperties())
        {
            const auto name = property.name.toString();
            const auto childPath = path.isEmpty() ? name : (path + "." + name);

            if (properties != nullptr && properties->hasProperty(property.name))
            {
                if (! validateValue(property.value, properties->getProperty(property.name),
                                    childPath, error))
                    return false;
            }
            else if (properties != nullptr && ! additionalAllowed)
            {
                return validationFailure(error, childPath, "unknown argument");
            }
        }
    }

    if (schemaObject->hasProperty("anyOf"))
    {
        bool matched = false;

        if (auto* branches = schemaObject->getProperty("anyOf").getArray())
        {
            for (const auto& branch : *branches)
            {
                ValidationError branchError;

                if (validateValue(value, branch, path, branchError))
                {
                    matched = true;
                    break;
                }
            }
        }

        if (! matched)
            return validationFailure(error, path, "does not match any allowed argument form");
    }

    return true;
}

bool validateArguments(const juce::var& args,
                       const juce::var& schema,
                       ValidationError& error)
{
    if (! args.isObject())
        return validationFailure(error, "", "arguments must be a JSON object");

    return validateValue(args, schema, "", error);
}

//==============================================================================
// Session lookup helpers
//==============================================================================

te::AudioTrack* findTrackById(te::Edit& edit, const juce::String& id)
{
    const auto wanted = te::EditItemID::fromString(id);

    if (wanted.isInvalid())
        return nullptr;

    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && track->itemID == wanted)
            return track;

    return nullptr;
}

te::MidiClip* findMidiClipById(te::Edit& edit,
                               const juce::String& id,
                               juce::String* trackId = nullptr)
{
    const auto wanted = te::EditItemID::fromString(id);

    if (wanted.isInvalid())
        return nullptr;

    for (auto* track : te::getAudioTracks(edit))
    {
        if (track == nullptr)
            continue;

        for (auto* clip : track->getClips())
        {
            if (clip != nullptr && clip->itemID == wanted)
            {
                if (trackId != nullptr)
                    *trackId = track->itemID.toString();

                return dynamic_cast<te::MidiClip*>(clip);
            }
        }
    }

    return nullptr;
}

te::Clip* findAnyClipById(te::Edit& edit, const juce::String& id)
{
    const auto wanted = te::EditItemID::fromString(id);

    if (wanted.isInvalid())
        return nullptr;

    for (auto* track : te::getAudioTracks(edit))
        for (auto* clip : track->getClips())
            if (clip != nullptr && clip->itemID == wanted)
                return clip;

    return nullptr;
}

int undoDepthOf(te::Edit& edit)
{
    return edit.getUndoManager().getUndoDescriptions().size();
}

int redoDepthOf(te::Edit& edit)
{
    return edit.getUndoManager().getRedoDescriptions().size();
}

double currentPlayheadBeat(te::Edit& edit)
{
    return edit.tempoSequence.toBeats(edit.getTransport().getPosition()).inBeats();
}

//==============================================================================
// Result helpers
//==============================================================================

CommandResult rejectedResult(const juce::String& code, const juce::String& message)
{
    CommandResult result;
    result.status = "rejected";
    result.errorCode = code;
    result.errorMessage = message;
    return result;
}

CommandResult badArgsResult(const juce::String& message, const juce::String& path = {})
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

juce::var appliedEntry(const juce::String& op)
{
    auto entry = makeObject();
    setProp(entry, "op", op);
    return entry;
}

//==============================================================================
// Command handlers. Each one only fills status, applied, readback and errors;
// execute() adds the revision, undo depth and state class to every result.
//==============================================================================

CommandResult handleStateGet(CommandService& service, const juce::var&)
{
    CommandResult result;
    result.status = "applied";
    result.readback = service.getState();
    return result;
}

CommandResult handleSchemaList(CommandService& service, const juce::var&)
{
    CommandResult result;
    result.status = "applied";
    result.readback = service.getSchema();
    return result;
}

CommandResult handleCommandList(CommandService& service, const juce::var&)
{
    CommandResult result;
    result.status = "applied";
    result.readback = service.listCommands();
    return result;
}

CommandResult handleTransportPlay(CommandService& service, const juce::var&)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    if (! session.isPlaying())
        session.togglePlay();

    auto readback = makeObject();
    setProp(readback, "playing", session.isPlaying());
    setProp(readback, "positionBeat", currentPlayheadBeat(edit));

    CommandResult result;
    result.status = "runtime";
    result.applied.add(appliedEntry("transport.play"));
    result.readback = readback;
    return result;
}

CommandResult handleTransportStop(CommandService& service, const juce::var&)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    session.stop();

    auto readback = makeObject();
    setProp(readback, "playing", session.isPlaying());
    setProp(readback, "positionBeat", currentPlayheadBeat(edit));

    CommandResult result;
    result.status = "runtime";
    result.applied.add(appliedEntry("transport.stop"));
    result.readback = readback;
    return result;
}

CommandResult handleTransportSetPosition(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    double beat = 0.0;

    if (hasArg(args, "bar"))
    {
        TempoMapController tempoMap(edit);
        const int bar = static_cast<int>(argValue(args, "bar"));
        const int beatInBar = hasArg(args, "beat") ? static_cast<int>(argValue(args, "beat")) : 1;
        const int tick = hasArg(args, "tick") ? static_cast<int>(argValue(args, "tick")) : 0;

        if (bar < 1 || beatInBar < 1)
            return badArgsResult("bar and beat are 1-based", bar < 1 ? "bar" : "beat");

        if (tick < 0 || tick > 959)
            return badArgsResult("tick must be in 0..959", "tick");

        beat = tempoMap.getBeatForBarNumber(bar)
               + static_cast<double>(beatInBar - 1)
               + static_cast<double>(tick) / 960.0;
    }
    else if (hasArg(args, "seconds"))
    {
        const double seconds = static_cast<double>(argValue(args, "seconds"));

        if (! std::isfinite(seconds) || seconds < 0.0)
            return badArgsResult("seconds must be a non-negative number", "seconds");

        beat = edit.tempoSequence.toBeats(te::TimePosition::fromSeconds(seconds)).inBeats();
    }
    else if (hasArg(args, "beat"))
    {
        beat = static_cast<double>(argValue(args, "beat"));

        if (! std::isfinite(beat) || beat < 0.0)
            return badArgsResult("beat must be a non-negative number", "beat");
    }
    else
    {
        return badArgsResult("one of bar, beat or seconds is required");
    }

    session.setPositionBeats(beat);

    auto readback = makeObject();
    setProp(readback, "positionBeat", currentPlayheadBeat(edit));
    setProp(readback, "positionSeconds", session.getPositionSeconds());

    CommandResult result;
    result.status = "runtime";
    result.applied.add(appliedEntry("transport.setPosition"));
    result.readback = readback;
    return result;
}

CommandResult handleTrackCreate(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();

    const auto kind = argValue(args, "kind").toString();
    const auto name = argValue(args, "name").toString().trim();

    if (name.isEmpty())
        return badArgsResult("track name must not be empty", "name");

    if (kind != "audio" && kind != "midi")
        return badArgsResult("kind must be audio or midi", "kind");

    auto* track = kind == "midi" ? controller.addMidiTrack(name)
                                 : controller.addAudioTrack(name);

    if (track == nullptr)
        return badArgsResult("the engine could not create the track");

    const auto trackId = track->itemID.toString();
    const auto index = te::getAudioTracks(edit).indexOf(track);

    auto entry = appliedEntry("track.create");
    setProp(entry, "id", trackId);
    setProp(entry, "kind", kind);

    auto readback = makeObject();
    setProp(readback, "trackId", trackId);
    setProp(readback, "name", track->getName());
    setProp(readback, "kind", kind);
    setProp(readback, "index", index);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleTrackRename(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();

    const auto trackId = argValue(args, "trackId").toString();
    const auto name = argValue(args, "name").toString().trim();

    auto* track = findTrackById(edit, trackId);

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No track with id " + trackId);

    if (name.isEmpty())
        return badArgsResult("track name must not be empty", "name");

    const auto previousName = track->getName();
    controller.renameTrack(*track, name);

    if (track->getName() != name)
        return badArgsResult("the engine did not accept the new track name", "name");

    auto entry = appliedEntry("track.rename");
    setProp(entry, "id", trackId);
    setProp(entry, "from", previousName);
    setProp(entry, "to", name);

    auto readback = makeObject();
    setProp(readback, "trackId", trackId);
    setProp(readback, "name", track->getName());

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleTrackDelete(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();

    const auto trackId = argValue(args, "trackId").toString();
    auto* track = findTrackById(edit, trackId);

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No track with id " + trackId);

    const auto name = track->getName();

    if (! controller.deleteTrack(*track))
        return badArgsResult("the engine refused to delete this track", "trackId");

    auto entry = appliedEntry("track.delete");
    setProp(entry, "id", trackId);
    setProp(entry, "name", name);

    auto readback = makeObject();
    setProp(readback, "trackId", trackId);
    setProp(readback, "deleted", findTrackById(edit, trackId) == nullptr);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

std::vector<te::Clip*> regionClipsFromArgs(te::Edit& edit, const juce::var& args, juce::String& error)
{
    std::vector<te::Clip*> clips;

    const auto single = argValue(args, "clipId").toString();

    if (single.isNotEmpty()) {
        if (auto* clip = findAnyClipById(edit, single))
            clips.push_back(clip);
        else
            error = "No region with id " + single;

        return clips;
    }

    if (auto* array = argValue(args, "clipIds").getArray())
        for (const auto& value : *array)
            if (auto* clip = findAnyClipById(edit, value.toString()))
                clips.push_back(clip);

    if (clips.empty())
        error = "clipId or clipIds is required";

    return clips;
}

CommandResult regionApplied(const char* commandId, const std::vector<te::Clip*>& clips)
{
    auto entry = appliedEntry(commandId);
    juce::Array<juce::var> ids;

    for (auto* clip : clips)
        ids.add(clip->itemID.toString());

    setProp(entry, "clipIds", juce::var(ids));

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = RegionController::toJson(*clips.front());
    return result;
}

CommandResult handleRegionRead(CommandService& service, const juce::var& args)
{
    juce::String error;
    const auto clips = regionClipsFromArgs(service.getSession().getEdit(), args, error);

    if (clips.empty())
        return rejectedResult("rejected.not_found", error);

    CommandResult result;
    result.status = "applied";
    result.readback = RegionController::toJson(*clips.front());
    return result;
}

CommandResult handleRegionSetGain(CommandService& service, const juce::var& args)
{
    juce::String error;
    const auto clips = regionClipsFromArgs(service.getSession().getEdit(), args, error);

    if (clips.empty())
        return rejectedResult("rejected.not_found", error);

    const auto result = RegionController::setGainDb(clips,
                                                    static_cast<float>(argValue(args, "gainDb")
                                                                           .toString()
                                                                           .getDoubleValue()));

    if (!result.ok)
        return badArgsResult(result.message, "gainDb");

    return regionApplied("region.setGain", clips);
}

CommandResult handleRegionSetFades(CommandService& service, const juce::var& args)
{
    juce::String error;
    const auto clips = regionClipsFromArgs(service.getSession().getEdit(), args, error);

    if (clips.empty())
        return rejectedResult("rejected.not_found", error);

    const auto result = RegionController::setFades(
        clips,
        argValue(args, "fadeInSeconds").toString().getDoubleValue(),
        argValue(args, "fadeOutSeconds").toString().getDoubleValue());

    if (!result.ok)
        return badArgsResult(result.message, "fadeInSeconds");

    return regionApplied("region.setFades", clips);
}

CommandResult handleRegionSetTranspose(CommandService& service, const juce::var& args)
{
    juce::String error;
    const auto clips = regionClipsFromArgs(service.getSession().getEdit(), args, error);

    if (clips.empty())
        return rejectedResult("rejected.not_found", error);

    const auto result = RegionController::setTranspose(
        clips, static_cast<int>(argValue(args, "semitones").toString().getIntValue()));

    if (!result.ok)
        return badArgsResult(result.message, "semitones");

    return regionApplied("region.setTranspose", clips);
}

CommandResult handleRegionSetLoop(CommandService& service, const juce::var& args)
{
    juce::String error;
    const auto clips = regionClipsFromArgs(service.getSession().getEdit(), args, error);

    if (clips.empty())
        return rejectedResult("rejected.not_found", error);

    const auto result = RegionController::setLoop(clips, static_cast<bool>(argValue(args, "enabled")));

    if (!result.ok)
        return badArgsResult(result.message, "enabled");

    return regionApplied("region.setLoop", clips);
}

CommandResult handleRegionRename(CommandService& service, const juce::var& args)
{
    juce::String error;
    const auto clips = regionClipsFromArgs(service.getSession().getEdit(), args, error);

    if (clips.empty())
        return rejectedResult("rejected.not_found", error);

    const auto result = RegionController::rename(*clips.front(), argValue(args, "name").toString());

    if (!result.ok)
        return badArgsResult(result.message, "name");

    return regionApplied("region.rename", { clips.front() });
}

CommandResult handleClipCreateMidi(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    const auto trackId = argValue(args, "trackId").toString();
    auto* track = findTrackById(edit, trackId);

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No track with id " + trackId);

    if (! ProjectController::isMidiTrack(*track))
        return badArgsResult("clip.createMidi needs a MIDI track", "trackId");

    const auto start = argValue(args, "start");
    auto* startObject = start.getDynamicObject();

    if (startObject == nullptr || ! startObject->hasProperty("bar"))
        return badArgsResult("start.bar is required", "start.bar");

    const int bar = static_cast<int>(startObject->getProperty("bar"));
    const int beatInBar = startObject->hasProperty("beat")
                              ? static_cast<int>(startObject->getProperty("beat"))
                              : 1;
    const int tick = startObject->hasProperty("tick")
                         ? static_cast<int>(startObject->getProperty("tick"))
                         : 0;

    if (bar < 1)
        return badArgsResult("bar is 1-based", "start.bar");

    if (beatInBar < 1)
        return badArgsResult("beat is 1-based", "start.beat");

    if (tick < 0 || tick > 959)
        return badArgsResult("tick must be in 0..959", "start.tick");

    const int lengthBars = static_cast<int>(argValue(args, "lengthBars"));

    if (lengthBars < 1)
        return badArgsResult("lengthBars must be at least 1", "lengthBars");

    TempoMapController tempoMap(edit);
    const double startBeat = tempoMap.getBeatForBarNumber(bar)
                             + static_cast<double>(beatInBar - 1)
                             + static_cast<double>(tick) / 960.0;
    const auto signature = tempoMap.getSignatureAtBeat(startBeat);
    const double beatsPerBar = static_cast<double>(signature.numerator)
                               * 4.0 / static_cast<double>(signature.denominator);
    const double lengthBeats = static_cast<double>(lengthBars) * beatsPerBar;

    const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto endTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat + lengthBeats));

    const auto name = hasArg(args, "name") ? argValue(args, "name").toString().trim()
                                           : juce::String("MIDI Clip");

    auto& undoManager = edit.getUndoManager();
    undoManager.beginNewTransaction("Create MIDI Clip");

    auto midiClip = track->insertMIDIClip(name.isNotEmpty() ? name : juce::String("MIDI Clip"),
                                          te::TimeRange(startTime, endTime),
                                          nullptr);

    if (midiClip == nullptr)
        return badArgsResult("the engine could not create the MIDI clip", "trackId");

    const auto clipId = midiClip->itemID.toString();

    auto entry = appliedEntry("clip.createMidi");
    setProp(entry, "id", clipId);
    setProp(entry, "trackId", trackId);

    auto readback = makeObject();
    setProp(readback, "clipId", clipId);
    setProp(readback, "trackId", trackId);
    setProp(readback, "name", midiClip->getName());
    setProp(readback, "startBeat", startBeat);
    setProp(readback, "lengthBeats", lengthBeats);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleMidiAddNotes(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    const auto clipId = argValue(args, "clipId").toString();
    juce::String trackId;
    auto* clip = findMidiClipById(edit, clipId, &trackId);

    if (clip == nullptr)
        return rejectedResult("rejected.not_found", "No MIDI clip with id " + clipId);

    const auto notesVar = argValue(args, "notes");
    auto* notes = notesVar.getArray();

    if (notes == nullptr || notes->isEmpty())
        return badArgsResult("notes must contain at least one note", "notes");

    auto& sequence = clip->getSequence();
    const int notesBefore = sequence.getNumNotes();
    auto& undoManager = edit.getUndoManager();
    undoManager.beginNewTransaction("Add MIDI Notes");

    for (const auto& noteVar : *notes)
    {
        auto* note = noteVar.getDynamicObject();

        if (note == nullptr)
            continue;

        const int pitch = static_cast<int>(note->getProperty("pitch"));
        const double startBeat = static_cast<double>(note->getProperty("startBeat"));
        const double lengthBeats = static_cast<double>(note->getProperty("lengthBeats"));
        const int velocity = static_cast<int>(note->getProperty("velocity"));

        sequence.addNote(pitch,
                         te::BeatPosition::fromBeats(startBeat),
                         te::BeatDuration::fromBeats(lengthBeats),
                         velocity,
                         0,
                         &undoManager);
    }

    const int notesAfter = sequence.getNumNotes();
    const int added = notesAfter - notesBefore;

    if (added <= 0)
        return badArgsResult("the engine did not add any MIDI notes", "notes");

    auto entry = appliedEntry("midi.addNotes");
    setProp(entry, "clipId", clipId);
    setProp(entry, "added", added);

    auto readback = makeObject();
    setProp(readback, "clipId", clipId);
    setProp(readback, "trackId", trackId);
    setProp(readback, "noteCount", notesAfter);
    setProp(readback, "added", added);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleMidiList(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();

    const auto clipId = argValue(args, "clipId").toString();
    juce::String trackId;
    auto* clip = findMidiClipById(edit, clipId, &trackId);

    if (clip == nullptr)
        return rejectedResult("rejected.not_found", "No MIDI clip with id " + clipId);

    const auto& sequence = clip->getSequence();
    auto notesArray = makeArray();

    for (auto* note : sequence.getNotes())
    {
        if (note == nullptr)
            continue;

        auto noteObject = makeObject();
        setProp(noteObject, "pitch", note->getNoteNumber());
        setProp(noteObject, "startBeat", note->getStartBeat().inBeats());
        setProp(noteObject, "lengthBeats", note->getLengthBeats().inBeats());
        setProp(noteObject, "velocity", note->getVelocity());
        setProp(noteObject, "muted", note->isMute());
        addToArray(notesArray, noteObject);
    }

    auto readback = makeObject();
    setProp(readback, "clipId", clipId);
    setProp(readback, "trackId", trackId);
    setProp(readback, "noteCount", sequence.getNumNotes());
    setProp(readback, "notes", notesArray);

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handleMixerSet(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();

    const auto trackId = argValue(args, "trackId").toString();
    auto* track = findTrackById(edit, trackId);

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No track with id " + trackId);

    auto* volumePlugin = track->getVolumePlugin();

    if (volumePlugin == nullptr)
        return rejectedResult("rejected.not_found", "Track " + trackId + " has no volume plugin");

    if (! hasArg(args, "volumeDb") && ! hasArg(args, "pan"))
        return badArgsResult("volumeDb or pan is required", "volumeDb");

    auto& undoManager = edit.getUndoManager();
    undoManager.beginNewTransaction("Set Mixer");

    auto entry = appliedEntry("mixer.set");
    setProp(entry, "id", trackId);

    if (hasArg(args, "volumeDb"))
    {
        const auto volumeDb = static_cast<double>(argValue(args, "volumeDb"));
        controller.setTrackVolumeNormalized(*track,
                                            te::decibelsToVolumeFaderPosition(static_cast<float>(volumeDb)));
        setProp(entry, "volumeDb", volumeDb);
    }

    if (hasArg(args, "pan"))
    {
        const auto pan = static_cast<double>(argValue(args, "pan"));
        controller.setTrackPan(*track, static_cast<float>(pan));
        setProp(entry, "pan", pan);
    }

    auto readback = makeObject();
    setProp(readback, "trackId", trackId);
    setProp(readback, "volumeDb", static_cast<double>(volumePlugin->getVolumeDb()));
    setProp(readback, "pan", static_cast<double>(volumePlugin->getPan()));

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleMarkerAdd(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();

    const auto name = argValue(args, "name").toString().trim();
    const double beat = static_cast<double>(argValue(args, "beat"));

    if (name.isEmpty())
        return badArgsResult("marker name must not be empty", "name");

    if (! std::isfinite(beat) || beat < 0.0)
        return badArgsResult("beat must be a non-negative number", "beat");

    // One transaction covers the marker track (if it does not exist yet) and the
    // marker itself, so marker.add is exactly one undo step.
    auto& undoManager = edit.getUndoManager();
    undoManager.beginNewTransaction("Add Marker");
    edit.ensureMarkerTrack();

    if (edit.getMarkerTrack() == nullptr)
        return rejectedResult("rejected.bad_args", "Could not create the marker track");

    const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(beat));
    auto markerPtr = edit.getMarkerManager().createMarker(edit.getMarkerManager().getNextUniqueID(),
                                                          startTime,
                                                          te::TimeDuration(),
                                                          te::Clip::syncBarsBeats,
                                                          nullptr);
    auto* marker = dynamic_cast<te::MarkerClip*>(markerPtr.get());

    if (marker == nullptr)
        return rejectedResult("rejected.bad_args", "Could not create the marker");

    marker->setName(name);

    auto entry = appliedEntry("marker.add");
    setProp(entry, "markerId", marker->getMarkerID());
    setProp(entry, "name", marker->getName());

    auto readback = makeObject();
    setProp(readback, "markerId", marker->getMarkerID());
    setProp(readback, "name", marker->getName());
    setProp(readback, "startBeat", beat);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleAnalysisMeasure(CommandService& service, const juce::var& args)
{
    juce::ignoreUnused(service);

    const auto path = argValue(args, "file").toString();

    if (path.isEmpty())
        return badArgsResult("file is required", "file");

    juce::File file(path);

    if (! juce::File::isAbsolutePath(path))
        file = juce::File::getCurrentWorkingDirectory().getChildFile(path);

    if (! file.existsAsFile())
        return rejectedResult("rejected.not_found", "No file at " + file.getFullPathName());

    const auto measurement = analysis::measureFile(file);
    auto readback = measurement.toVar();

    if (! measurement.ok)
    {
        auto result = rejectedResult("rejected.bad_args",
                                     measurement.error.isNotEmpty()
                                         ? measurement.error
                                         : juce::String("Could not measure the file"));
        result.readback = readback;
        return result;
    }

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handleProjectSave(CommandService& service, const juce::var&)
{
    auto& session = service.getSession();
    auto& controller = session.getProjectController();
    auto& safety = session.getSessionSafety();

    const auto projectFile = safety.getProjectFile();

    if (projectFile == juce::File{})
        return rejectedResult("rejected.no_project",
                              "No project path is open. Save the project from the app first.");

    const bool plainEdit = ! projectFile.isDirectory()
                           && projectFile.hasFileExtension("tracktionedit");
    const bool written = plainEdit ? controller.writeEditFile(projectFile, true)
                                   : controller.writeProjectBundle(projectFile, true);

    if (! written)
        return badArgsResult("Could not write the project: " + projectFile.getFullPathName());

    safety.setProjectFile(projectFile);
    safety.markSaved();

    auto entry = appliedEntry("project.save");
    setProp(entry, "path", projectFile.getFullPathName());

    auto readback = makeObject();
    setProp(readback, "path", projectFile.getFullPathName());
    const auto stateFile = projectFile.isDirectory()
                               ? projectFile.getChildFile("project.tracktionedit")
                               : projectFile;
    setProp(readback, "bytes", static_cast<juce::int64>(stateFile.getSize()));

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

juce::String destructiveSummary(const CommandService& service,
                                const juce::String& id,
                                const juce::var& args)
{
    auto& edit = service.getSession().getEdit();

    if (id == "track.delete")
    {
        const auto trackId = argValue(args, "trackId").toString();

        if (auto* track = findTrackById(edit, trackId))
        {
            const auto clipCount = track->getClips().size();
            int pluginCount = 0;

            for (auto* plugin : track->pluginList)
            {
                if (plugin == nullptr
                    || dynamic_cast<te::VolumeAndPanPlugin*>(plugin) != nullptr
                    || dynamic_cast<te::LevelMeterPlugin*>(plugin) != nullptr)
                    continue;

                ++pluginCount;
            }

            return "Delete track \"" + track->getName() + "\" with "
                   + juce::String(clipCount) + " clip(s) and "
                   + juce::String(pluginCount) + " plugin(s).";
        }

        return {};
    }

    return "Command " + id + " changes document state destructively.";
}

} // namespace

//==============================================================================
// Render job storage
//==============================================================================

struct CommandService::Impl {
    struct RenderJob {
        juce::String id;
        juce::String path;
        std::atomic<float> progress { 0.0f };
        std::atomic<bool> running { true };
        bool success = false;
        juce::String error;
        juce::String finalPath;
        juce::Array<juce::var> files;
        std::thread thread;
    };

    ~Impl()
    {
        std::map<juce::String, std::shared_ptr<RenderJob>> pending;

        {
            const juce::ScopedLock lockGuard(lock);
            pending = jobs;
        }

        // The worker holds a shared_ptr to its job, so a job destructor must never
        // join its own thread. Join here, on the owning thread, before jobs die.
        for (auto& entry : pending)
            if (entry.second != nullptr && entry.second->thread.joinable())
                entry.second->thread.join();
    }

    juce::CriticalSection lock;
    std::map<juce::String, std::shared_ptr<RenderJob>> jobs;
    std::map<juce::String, CommandResult> idempotentResults;
    std::atomic<bool> lastCallOffMessageThread { false };
    std::uint64_t revision = 1;
    int nextJobNumber = 1;
};

//==============================================================================
// CommandService
//==============================================================================

CommandService::CommandService(AudioSession& sessionToDrive)
    : impl(std::make_unique<Impl>()),
      session(sessionToDrive)
{
    impl->revision = session.getStateRevision();
}

CommandService::~CommandService() = default;

const std::vector<CommandSpec>& CommandService::specs()
{
    static const std::vector<CommandSpec> catalog = buildSpecs();
    return catalog;
}

const CommandSpec* CommandService::findSpec(const juce::String& id)
{
    for (const auto& spec : specs())
        if (spec.id == id)
            return &spec;

    return nullptr;
}

std::vector<CommandSpec> CommandService::buildSpecs()
{
    std::vector<CommandSpec> list;
    list.reserve(20);

    list.push_back({ "state.get", "Get Session State", "read", "document",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleStateGet(service, args);
                     } });

    list.push_back({ "schema.list", "List Command Schemas", "read", "document",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSchemaList(service, args);
                     } });

    list.push_back({ "command.list", "List Commands", "read", "document",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleCommandList(service, args);
                     } });

    list.push_back({ "transport.play", "Play", "runtime", "runtime",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleTransportPlay(service, args);
                     } });

    list.push_back({ "transport.stop", "Stop", "runtime", "runtime",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleTransportStop(service, args);
                     } });

    list.push_back({ "transport.setPosition", "Set Playhead Position", "runtime", "runtime",
                     withAnyOf(objectSchema({
                                   { "bar", integerSchema(1) },
                                   { "beat", numberSchema(0.0) },
                                   { "tick", integerSchema(0, 959) },
                                   { "seconds", numberSchema(0.0) }
                               }),
                               { requiredBranch({ "bar" }),
                                 requiredBranch({ "beat" }),
                                 requiredBranch({ "seconds" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleTransportSetPosition(service, args);
                     } });

    list.push_back({ "track.create", "Create Track", "reversible", "document",
                     objectSchema({
                                      { "name", stringSchema(1) },
                                      { "kind", enumSchema("string", { "audio", "midi" }) }
                                  },
                                  { "name", "kind" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleTrackCreate(service, args);
                     } });

    list.push_back({ "track.rename", "Rename Track", "reversible", "document",
                     objectSchema({
                                      { "trackId", stringSchema(1) },
                                      { "name", stringSchema(1) }
                                  },
                                  { "trackId", "name" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleTrackRename(service, args);
                     } });

    list.push_back({ "track.delete", "Delete Track", "destructive", "document",
                     objectSchema({
                                      { "trackId", stringSchema(1) }
                                  },
                                  { "trackId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleTrackDelete(service, args);
                     } });

    list.push_back({ "clip.createMidi", "Create MIDI Clip", "reversible", "document",
                     objectSchema({
                                      { "trackId", stringSchema(1) },
                                      { "name", stringSchema(1) },
                                      { "start", objectSchema({
                                                     { "bar", integerSchema(1) },
                                                     { "beat", integerSchema(1) },
                                                     { "tick", integerSchema(0, 959) }
                                                 },
                                                 { "bar" }) },
                                      { "lengthBars", integerSchema(1) }
                                  },
                                  { "trackId", "start", "lengthBars" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleClipCreateMidi(service, args);
                     } });

    list.push_back({ "region.read", "Read Region Parameters", "read", "document",
                     objectSchema({ { "clipId", stringSchema(1) } }, { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleRegionRead(service, args);
                     } });

    list.push_back({ "region.setGain", "Set Region Gain", "reversible", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) },
                                      { "clipIds", arraySchema(stringSchema(1)) },
                                      { "gainDb", numberSchema(-24.0, 24.0) }
                                  },
                                  { "gainDb" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleRegionSetGain(service, args);
                     } });

    list.push_back({ "region.setFades", "Set Region Fades", "reversible", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) },
                                      { "clipIds", arraySchema(stringSchema(1)) },
                                      { "fadeInSeconds", numberSchema(0.0) },
                                      { "fadeOutSeconds", numberSchema(0.0) }
                                  },
                                  { "fadeInSeconds", "fadeOutSeconds" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleRegionSetFades(service, args);
                     } });

    list.push_back({ "region.setTranspose", "Transpose Region", "reversible", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) },
                                      { "clipIds", arraySchema(stringSchema(1)) },
                                      { "semitones", integerSchema(-24, 24) }
                                  },
                                  { "semitones" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleRegionSetTranspose(service, args);
                     } });

    list.push_back({ "region.setLoop", "Set Region Looping", "reversible", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) },
                                      { "clipIds", arraySchema(stringSchema(1)) },
                                      { "enabled", booleanSchema() }
                                  },
                                  { "enabled" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleRegionSetLoop(service, args);
                     } });

    list.push_back({ "region.rename", "Rename Region", "reversible", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) },
                                      { "name", stringSchema(1) }
                                  },
                                  { "clipId", "name" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleRegionRename(service, args);
                     } });

    list.push_back({ "midi.addNotes", "Add MIDI Notes", "reversible", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) },
                                      { "notes", arraySchema(objectSchema({
                                                                 { "pitch", integerSchema(0, 127) },
                                                                 { "startBeat", numberSchema(0.0) },
                                                                 { "lengthBeats", numberSchema(0.001) },
                                                                 { "velocity", integerSchema(1, 127) }
                                                             },
                                                             { "pitch", "startBeat", "lengthBeats", "velocity" }),
                                                             1) }
                                  },
                                  { "clipId", "notes" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMidiAddNotes(service, args);
                     } });

    list.push_back({ "midi.list", "List MIDI Notes", "read", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) }
                                  },
                                  { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMidiList(service, args);
                     } });

    list.push_back({ "mixer.set", "Set Mixer Channel", "reversible", "document",
                     withAnyOf(objectSchema({
                                   { "trackId", stringSchema(1) },
                                   { "volumeDb", numberSchema(-100.0, 12.0) },
                                   { "pan", numberSchema(-1.0, 1.0) }
                               },
                               { "trackId" }),
                               { requiredBranch({ "volumeDb" }),
                                 requiredBranch({ "pan" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMixerSet(service, args);
                     } });

    list.push_back({ "marker.add", "Add Marker", "reversible", "document",
                     objectSchema({
                                      { "name", stringSchema(1) },
                                      { "beat", numberSchema(0.0) }
                                  },
                                  { "name", "beat" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMarkerAdd(service, args);
                     } });

    list.push_back({ "render.export", "Render Export", "expensive", "runtime",
                     objectSchema({
                                      { "range", enumSchema("string", { "cycle", "song", "selection" }) },
                                      { "format", enumSchema("string", { "wav", "aiff", "flac", "mp3" }) },
                                      { "bitDepth", intEnumSchema({ 16, 24, 32 }) },
                                      { "path", stringSchema(1) },
                                      { "startSeconds", numberSchema(0.0) },
                                      { "endSeconds", numberSchema(0.0) }
                                  },
                                  { "range", "format", "path" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return service.startRenderCommand(args);
                     } });

    list.push_back({ "render.status", "Render Job Status", "read", "runtime",
                     objectSchema({
                                      { "jobId", stringSchema(1) }
                                  },
                                  { "jobId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return service.getRenderStatusCommand(args);
                     } });

    list.push_back({ "analysis.measure", "Measure Audio File", "read", "document",
                     objectSchema({
                                      { "file", stringSchema(1) }
                                  },
                                  { "file" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleAnalysisMeasure(service, args);
                     } });

    list.push_back({ "project.save", "Save Project", "reversible", "session",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleProjectSave(service, args);
                     } });

    return list;
}

CommandResult CommandService::execute(const juce::String& id,
                                      const juce::var& args,
                                      const juce::String& requestId,
                                      std::optional<std::uint64_t> expectedRevision,
                                      bool dryRun,
                                      bool confirmed)
{
    const bool onMessageThread = []() {
        if (auto* messageManager = juce::MessageManager::getInstanceWithoutCreating())
            return messageManager->isThisTheMessageThread();

        return false;
    }();

    impl->lastCallOffMessageThread.store(! onMessageThread, std::memory_order_release);

    if (requestId.isNotEmpty())
    {
        const juce::ScopedLock lockGuard(impl->lock);
        const auto stored = impl->idempotentResults.find(requestId);

        if (stored != impl->idempotentResults.end())
            return stored->second;
    }

    auto remember = [this, &requestId, dryRun](const CommandResult& result) {
        if (requestId.isEmpty() || dryRun || result.status == "needs_confirmation")
            return;

        const juce::ScopedLock lockGuard(impl->lock);
        impl->idempotentResults[requestId] = result;
    };

    auto finishEnvelope = [this, &requestId](CommandResult& result, const juce::String& stateClass) {
        result.requestId = requestId;
        result.stateClass = stateClass;
        result.revision = currentRevision();
        result.undoDepth = undoDepthOf(session.getEdit());
        result.redoDepth = redoDepthOf(session.getEdit());
    };

    const auto* spec = findSpec(id);

    if (spec == nullptr)
    {
        auto result = rejectedResult("rejected.unknown_op",
                                     "Unknown command '" + id
                                         + "'. Read schema.list or command.list.");
        finishEnvelope(result, "document");
        remember(result);
        return result;
    }

    const auto revisionNow = currentRevision();

    if (expectedRevision.has_value()
        && spec->safetyClass != "read"
        && *expectedRevision != revisionNow)
    {
        auto result = rejectedResult("rejected.stale_revision",
                                     "Expected revision "
                                         + juce::String(static_cast<juce::int64>(*expectedRevision))
                                         + " but the session is at "
                                         + juce::String(static_cast<juce::int64>(revisionNow))
                                         + ". Re-read state.get and re-plan.");
        auto readback = makeObject();
        setProp(readback, "expectedRevision", static_cast<juce::int64>(*expectedRevision));
        setProp(readback, "revision", static_cast<juce::int64>(revisionNow));
        result.readback = readback;
        finishEnvelope(result, spec->stateClass);
        remember(result);
        return result;
    }

    auto effectiveArgs = args.isVoid() ? makeObject() : args;
    ValidationError validationError;

    if (! validateArguments(effectiveArgs, spec->argumentSchema, validationError))
    {
        auto result = badArgsResult(validationError.message, validationError.path);
        finishEnvelope(result, spec->stateClass);
        remember(result);
        return result;
    }

    if (dryRun && spec->safetyClass != "read")
    {
        auto entry = appliedEntry(id);
        setProp(entry, "args", effectiveArgs);

        auto readback = makeObject();
        auto wouldApply = makeArray();
        addToArray(wouldApply, entry);
        setProp(readback, "dryRun", true);
        setProp(readback, "wouldApply", wouldApply);
        setProp(readback, "summary", spec->label + " would run; nothing was written.");

        CommandResult result;
        result.status = "applied";
        result.applied.add(entry);
        result.readback = readback;
        finishEnvelope(result, spec->stateClass);
        return result;
    }

    if (spec->safetyClass == "destructive" && ! confirmed)
    {
        const auto summary = destructiveSummary(*this, id, effectiveArgs);

        if (summary.isEmpty())
        {
            auto result = rejectedResult("rejected.not_found",
                                         "The destructive target no longer exists.");
            finishEnvelope(result, spec->stateClass);
            remember(result);
            return result;
        }

        auto readback = makeObject();
        setProp(readback, "summary", summary);
        setProp(readback, "requiresConfirmation", true);

        CommandResult result;
        result.status = "needs_confirmation";
        result.errorCode = "rejected.unsafe";
        result.errorMessage = "Confirmation required: " + summary;
        result.readback = readback;
        finishEnvelope(result, spec->stateClass);
        return result;
    }

    CommandResult result;

    try
    {
        result = spec->handler(*this, effectiveArgs);
    }
    catch (const std::exception& exception)
    {
        result = rejectedResult("rejected.bad_args",
                                juce::String("Command failed: ") + exception.what());
    }
    catch (...)
    {
        result = rejectedResult("rejected.bad_args", "Command failed with an unknown error.");
    }

    if (result.status.isEmpty())
        result.status = "applied";

    if (spec->stateClass == "document"
        && spec->safetyClass != "read"
        && (result.status == "applied" || result.status == "applied_verified"))
        noteDocumentMutation();

    finishEnvelope(result, spec->stateClass);
    remember(result);
    return result;
}

juce::var CommandService::getState() const
{
    auto state = SessionStateSerializer::serializeSessionState(session);

    if (auto* obj = state.getDynamicObject())
    {
        obj->setProperty("revision", static_cast<juce::int64>(currentRevision()));
        obj->setProperty("undoDepth", undoDepthOf(session.getEdit()));
        obj->setProperty("redoDepth", redoDepthOf(session.getEdit()));
        obj->setProperty("stateClass", "document");
    }

    return state;
}

juce::var CommandService::getSchema() const
{
    auto root = makeObject();
    setProp(root, "schemaVersion", 1);
    setProp(root, "title", "Kantus engine command schema");

    auto commands = makeArray();

    for (const auto& spec : specs())
    {
        auto entry = makeObject();
        setProp(entry, "id", spec.id);
        setProp(entry, "label", spec.label);
        setProp(entry, "safetyClass", spec.safetyClass);
        setProp(entry, "stateClass", spec.stateClass);
        setProp(entry, "argumentSchema", spec.argumentSchema);
        addToArray(commands, entry);
    }

    setProp(root, "commands", commands);
    return root;
}

juce::var CommandService::listCommands() const
{
    auto root = makeObject();
    auto commands = makeArray();

    for (const auto& spec : specs())
    {
        auto entry = makeObject();
        setProp(entry, "id", spec.id);
        setProp(entry, "label", spec.label);
        setProp(entry, "safetyClass", spec.safetyClass);
        setProp(entry, "stateClass", spec.stateClass);
        addToArray(commands, entry);
    }

    setProp(root, "count", commands.getArray() != nullptr ? commands.getArray()->size() : 0);
    setProp(root, "commands", commands);
    return root;
}

bool CommandService::lastCallWasOffMessageThread() const
{
    return impl->lastCallOffMessageThread.load(std::memory_order_acquire);
}

std::uint64_t CommandService::currentRevision() const
{
    const auto liveRevision = session.getStateRevision();
    const juce::ScopedLock lockGuard(impl->lock);

    if (liveRevision > impl->revision)
        impl->revision = liveRevision;

    return impl->revision;
}

void CommandService::noteDocumentMutation()
{
    const auto liveRevision = session.getStateRevision();
    const juce::ScopedLock lockGuard(impl->lock);
    impl->revision = std::max(impl->revision + 1, liveRevision);
}

bool CommandService::hasRunningRender() const
{
    const juce::ScopedLock lockGuard(impl->lock);

    for (const auto& entry : impl->jobs)
        if (entry.second != nullptr && entry.second->running.load(std::memory_order_acquire))
            return true;

    return false;
}

CommandResult CommandService::startRenderCommand(const juce::var& args)
{
    auto& sessionRef = session;
    auto& edit = sessionRef.getEdit();
    auto& controller = sessionRef.getProjectController();

    if (hasRunningRender() || controller.isExportRunning())
        return rejectedResult("rejected.busy", "A render is already running. Wait for it or cancel it.");

    const auto rangeName = argValue(args, "range").toString();
    std::optional<te::TimeRange> requestedRange;

    if (rangeName == "song")
    {
        // Song means the whole edit, even when the transport is cycling.
        if (edit.getLength() > te::TimeDuration::fromSeconds(0.0))
        {
            requestedRange = te::TimeRange(te::TimePosition::fromSeconds(0.0), edit.getLength());
        }
        else
        {
            const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(16.0));
            requestedRange = te::TimeRange(te::TimePosition::fromSeconds(0.0), end);
        }
    }
    else if (rangeName == "cycle")
    {
        const auto loop = edit.getTransport().getLoopRange();

        if (loop.getLength() <= te::TimeDuration::fromSeconds(0.0))
            return badArgsResult("the cycle range is empty", "range");

        requestedRange = loop;
    }
    else
    {
        const bool hasStart = hasArg(args, "startSeconds");
        const bool hasEnd = hasArg(args, "endSeconds");

        if (hasStart != hasEnd)
            return badArgsResult("startSeconds and endSeconds must be supplied together",
                                 hasStart ? "endSeconds" : "startSeconds");

        if (hasStart && hasEnd)
        {
            const double startSeconds = static_cast<double>(argValue(args, "startSeconds"));
            const double endSeconds = static_cast<double>(argValue(args, "endSeconds"));

            if (! std::isfinite(startSeconds) || ! std::isfinite(endSeconds)
                || endSeconds <= startSeconds)
                return badArgsResult("endSeconds must be greater than startSeconds", "endSeconds");

            requestedRange = te::TimeRange(te::TimePosition::fromSeconds(startSeconds),
                                           te::TimePosition::fromSeconds(endSeconds));
        }
        else
        {
            const auto loop = edit.getTransport().getLoopRange();

            if (loop.getLength() <= te::TimeDuration::fromSeconds(0.0))
                return badArgsResult("selection needs startSeconds and endSeconds, "
                                     "or a non-empty cycle range",
                                     "range");

            requestedRange = loop;
        }
    }

    const auto formatName = argValue(args, "format").toString();
    ExportSettings::Format format = ExportSettings::Format::wav;

    if (formatName == "wav")       format = ExportSettings::Format::wav;
    else if (formatName == "aiff") format = ExportSettings::Format::aiff;
    else if (formatName == "flac") format = ExportSettings::Format::flac;
    else if (formatName == "mp3")  format = ExportSettings::Format::mp3;
    else return badArgsResult("format must be wav, aiff, flac or mp3", "format");

    const int bitDepth = hasArg(args, "bitDepth")
                             ? static_cast<int>(argValue(args, "bitDepth"))
                             : 24;

    if (format == ExportSettings::Format::flac && bitDepth == 32)
        return badArgsResult("flac supports 16 or 24 bit", "bitDepth");

    const auto path = argValue(args, "path").toString();

    if (path.isEmpty())
        return badArgsResult("path is required", "path");

    juce::File destination(path);

    if (! juce::File::isAbsolutePath(path))
        destination = juce::File::getCurrentWorkingDirectory().getChildFile(path);

    const auto parent = destination.getParentDirectory();

    if (! parent.isDirectory() && ! parent.createDirectory().wasOk())
        return badArgsResult("could not create the destination folder: "
                                 + parent.getFullPathName(),
                             "path");

    ExportSettings settings;
    settings.format = format;
    settings.bitDepth = bitDepth;
    settings.range = requestedRange;
    settings.includeMaster = true;

    const auto resolvedRange = ExportController(edit).resolveRange(requestedRange);

    std::shared_ptr<Impl::RenderJob> job;
    juce::String jobId;

    {
        const juce::ScopedLock lockGuard(impl->lock);
        jobId = "render-" + juce::String(impl->nextJobNumber++);
        job = std::make_shared<Impl::RenderJob>();
        job->id = jobId;
        job->path = destination.getFullPathName();
        impl->jobs[jobId] = job;
    }

    auto* editPointer = &edit;

    try
    {
        job->thread = std::thread([job, editPointer, settings, destination]() {
            ExportController exporter(*editPointer);
            const auto outcome = exporter.exportTo(
                destination,
                settings,
                [job](float progress) {
                    job->progress.store(juce::jlimit(0.0f, 1.0f, progress),
                                        std::memory_order_relaxed);
                });

            job->success = outcome.success;
            job->error = outcome.error;

            for (const auto& file : outcome.files)
                job->files.add(file.getFullPathName());

            if (outcome.success)
            {
                job->finalPath = destination.getFullPathName();
                job->progress.store(1.0f, std::memory_order_relaxed);
            }

            job->running.store(false, std::memory_order_release);
        });
    }
    catch (const std::exception& exception)
    {
        job->running.store(false, std::memory_order_release);

        {
            const juce::ScopedLock lockGuard(impl->lock);
            impl->jobs.erase(jobId);
        }

        return rejectedResult("rejected.busy",
                              juce::String("Could not start the render worker: ") + exception.what());
    }

    auto entry = appliedEntry("render.export");
    setProp(entry, "jobId", jobId);
    setProp(entry, "path", destination.getFullPathName());
    setProp(entry, "format", formatName);

    auto readback = makeObject();
    setProp(readback, "jobId", jobId);
    setProp(readback, "state", "running");
    setProp(readback, "progress", 0.0);
    setProp(readback, "path", destination.getFullPathName());
    setProp(readback, "format", formatName);
    setProp(readback, "range", rangeName);
    setProp(readback, "startSeconds", resolvedRange.getStart().inSeconds());
    setProp(readback, "endSeconds", resolvedRange.getEnd().inSeconds());

    CommandResult result;
    result.status = "applied";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult CommandService::getRenderStatusCommand(const juce::var& args)
{
    const auto jobId = argValue(args, "jobId").toString();
    std::shared_ptr<Impl::RenderJob> job;

    {
        const juce::ScopedLock lockGuard(impl->lock);
        const auto found = impl->jobs.find(jobId);

        if (found == impl->jobs.end())
            return rejectedResult("rejected.not_found", "No render job with id " + jobId);

        job = found->second;
    }

    const bool running = job->running.load(std::memory_order_acquire);
    const auto state = running ? juce::String("running")
                               : (job->success ? juce::String("succeeded")
                                               : juce::String("failed"));

    auto readback = makeObject();
    setProp(readback, "jobId", jobId);
    setProp(readback, "state", state);
    setProp(readback, "progress", static_cast<double>(job->progress.load(std::memory_order_relaxed)));
    setProp(readback, "path", job->path);
    setProp(readback, "success", ! running && job->success);
    setProp(readback, "error", running ? juce::String() : job->error);

    if (! running && job->success)
    {
        setProp(readback, "finalPath", job->finalPath);
        setProp(readback, "files", juce::var(job->files));
    }

    CommandResult result;
    result.status = "runtime";
    result.readback = readback;
    return result;
}

juce::var CommandResult::toVar() const
{
    auto object = makeObject();
    setProp(object, "requestId", requestId);
    setProp(object, "status", status);
    setProp(object, "stateClass", stateClass);
    setProp(object, "revision", static_cast<juce::int64>(revision));
    setProp(object, "undoDepth", undoDepth);
    setProp(object, "redoDepth", redoDepth);
    setProp(object, "applied", juce::var(applied));
    setProp(object, "warnings", juce::var(warnings));

    if (! readback.isVoid())
        setProp(object, "readback", readback);

    if (errorCode.isNotEmpty())
        setProp(object, "errorCode", errorCode);

    if (errorMessage.isNotEmpty())
        setProp(object, "errorMessage", errorMessage);

    return object;
}

} // namespace kantus
