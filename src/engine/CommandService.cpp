#include "engine/CommandService.h"

#include "engine/commands/CommandSchemaHelpers.h"
#include "engine/commands/CommandModules.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/QuickSamplerPlugin.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/TrimProcessor.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/AppPaths.h"
#include "engine/AudioAnalysis.h"
#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/BuiltInEffects.h"
#include "engine/ChordController.h"
#include "engine/ChordLine.h"
#include "engine/CommentStore.h"
#include "engine/ChordDetector.h"
#include "engine/ComposeEngine.h"
#include "engine/CycleController.h"
#include "engine/EvidenceRenderer.h"
#include "engine/ExportController.h"
#include "engine/LastTake.h"
#include "engine/LoopbackServer.h"
#include "engine/MarkerController.h"
#include "engine/MidiSequenceBatch.h"
#include "engine/MixSnapshotController.h"
#include "engine/DrumMachineKitController.h"
#include "engine/PatchLibrary.h"
#include "engine/PatternRegion.h"
#include "engine/PluginHostManager.h"
#include "engine/PositionResolver.h"
#include "engine/ProjectController.h"
#include "engine/PunchController.h"
#include "engine/AurisRequests.h"
#include "engine/KomitesPlugins.h"
#include "engine/RegionController.h"
#include "engine/RenderThreading.h"
#include "engine/ScoreLinter.h"
#include "engine/SessionSafety.h"
#include "engine/SessionStateSerializer.h"
#include "engine/TrackStacks.h"
#include "engine/TempoGrid.h"
#include "engine/TempoMapController.h"
#include "engine/ToolSettings.h"
#include "engine/UndoScope.h"
#include "engine/VolumeShape.h"
#include <juce_events/juce_events.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <deque>
#include <exception>
#include <map>
#include <memory>
#include <optional>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

namespace kantus {

namespace te = tracktion;

using namespace commands;

bool runOnMessageThreadForJob(const std::function<void()>& change, const BackgroundJobContext& context)
{
    if (change == nullptr)
        return true;

    std::function<void()> fn = change;

    if (context.runForRequest)
        fn = [change, run = context.runForRequest] { run(change); };

    if (juce::MessageManager::getInstanceWithoutCreating() == nullptr
        || juce::MessageManager::existsAndIsCurrentThread()) {
        fn();
        return true;
    }

    struct SharedCall {
        std::function<void()> fn;
        juce::WaitableEvent done;
        std::atomic<int> state { 0 }; // 0 waiting, 1 claimed, 2 abandoned
        std::exception_ptr error;
    };
    auto call = std::make_shared<SharedCall>();
    call->fn = fn;

    juce::MessageManager::callAsync([call]() {
        int expected = 0;
        if (call->state.compare_exchange_strong(expected, 1, std::memory_order_acq_rel)) {
            try {
                if (call->fn)
                    call->fn();
            } catch (...) {
                call->error = std::current_exception();
            }
        }
        call->done.signal();
    });

    for (;;) {
        if (call->done.wait(10)) {
            if (call->error != nullptr)
                std::rethrow_exception(call->error);
            return true;
        }

        if (context.cancelled && context.cancelled()) {
            int expected = 0;
            if (call->state.compare_exchange_strong(expected, 2, std::memory_order_acq_rel))
                return false;

            while (! call->done.wait(10)) {}
            if (call->error != nullptr)
                std::rethrow_exception(call->error);
            return false;
        }
    }
}

namespace {

// Folds "." and ".." segments out of an absolute path. Returns false when ".." would climb
// above the drive or the top folder, so the caller rejects the path instead of guessing.
bool foldDotSegments(const juce::String& absolutePath, juce::String& folded)
{
    const bool unixRoot = absolutePath.startsWithChar('/');
    const auto tokens = juce::StringArray::fromTokens(absolutePath, "/\\", "");
    juce::StringArray kept;

    for (const auto& token : tokens)
    {
        if (token.isEmpty() || token == ".")
            continue;

        if (token == "..")
        {
            if (kept.size() <= 1)
                return false;

            kept.remove(kept.size() - 1);
            continue;
        }

        kept.add(token);
    }

    const auto separator = unixRoot ? juce::String("/") : juce::String("\\");
    folded = (unixRoot ? separator : juce::String()) + kept.joinIntoString(separator);
    return true;
}

} // namespace

juce::File getAgentOutputRoot()
{
    return AppPaths::roamingDir().getChildFile("agent-output");
}

bool resolveAgentOutputPath(const juce::String& pathText, juce::File& resolved)
{
    const auto root = getAgentOutputRoot();
    const auto joined = juce::File::isAbsolutePath(pathText)
                            ? pathText
                            : root.getFullPathName() + juce::File::getSeparatorString() + pathText;

    juce::String folded;

    // A UNC or otherwise unusual path folds to something that is not absolute: reject it.
    if (! foldDotSegments(joined, folded) || ! juce::File::isAbsolutePath(folded))
        return false;

    const juce::File candidate(folded);
    const auto tempRoot = juce::File::getSpecialLocation(juce::File::tempDirectory);

    const bool insideRoot = candidate == root || candidate.isAChildOf(root);
    const bool insideTemp = candidate == tempRoot || candidate.isAChildOf(tempRoot);

    if (! insideRoot && ! insideTemp)
        return false;

    resolved = candidate;
    return true;
}

/** A prefix is a single plain filename stem: it never chooses a folder. */
static bool isSafeFileStem(const juce::String& text)
{
    return text.isNotEmpty()
           && text.length() <= 64
           && ! text.startsWithChar('.')
           && ! text.containsAnyOf("/\\:")
           && ! text.contains("..");
}

namespace {

//==============================================================================
// One render at a time: the claim lives on the session, so both services and the UI agree.
class RenderClaimScope {
public:
    explicit RenderClaimScope(AudioSession& sessionToClaim)
        : session(sessionToClaim), held(session.tryClaimRender())
    {
    }

    ~RenderClaimScope()
    {
        if (held)
            session.releaseRenderClaim();
    }

    bool isHeld() const noexcept { return held; }

private:
    AudioSession& session;
    bool held = false;
};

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
    if (type == "object")  return value.isObject() && ! value.isArray();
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

        if (type == "integer" && isNumericVar(value) && ! std::isfinite(static_cast<double>(value)))
            return validationFailure(error, path, "must be a finite number");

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

        if (! std::isfinite(number))
            return validationFailure(error, path, "must be a finite number");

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

        if (array != nullptr && schemaObject->hasProperty("maxItems")
            && array->size() > static_cast<int>(schemaObject->getProperty("maxItems")))
            return validationFailure(error, path,
                                     "must contain at most "
                                         + schemaObject->getProperty("maxItems").toString() + " item(s)");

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
        {
            // Branches that only require one field read best as "give one of: a, b, c".
            juce::StringArray alternatives;
            bool allSimple = true;

            if (auto* branches = schemaObject->getProperty("anyOf").getArray())
            {
                for (const auto& branch : *branches)
                {
                    const auto* required = branch.getProperty("required", {}).getArray();
                    auto* branchObject = branch.getDynamicObject();

                    if (required == nullptr || required->size() != 1 || branchObject == nullptr
                        || branchObject->getProperties().size() != 1)
                    {
                        allSimple = false;
                        break;
                    }

                    alternatives.add(required->getReference(0).toString());
                }
            }

            if (allSimple && ! alternatives.isEmpty())
                return validationFailure(error, path, "give one of: " + alternatives.joinIntoString(", "));

            return validationFailure(error, path, "does not match any allowed argument form");
        }
    }

    return true;
}

bool validateArguments(const juce::var& args,
                       const juce::var& schema,
                       ValidationError& error)
{
    if (! args.isObject() || args.isArray())
        return validationFailure(error, "", "arguments must be a JSON object");

    return validateValue(args, schema, "", error);
}

//==============================================================================
// Session lookup helpers
//==============================================================================

te::AudioTrack* findAudioTrackById(te::Edit& edit, const juce::String& id)
{
    const auto wanted = te::EditItemID::fromString(id);

    if (wanted.isInvalid())
        return nullptr;

    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && track->itemID == wanted)
            return track;

    return nullptr;
}

/** Resolves an audio track, a stack master or a stack conductor, so commands that only
    need a track (rename, delete, mixer, automation) can address a stack by its id. */
te::Track* findTrackById(te::Edit& edit, const juce::String& id)
{
    return TrackStacks::findAnyTrackById(edit, id);
}

juce::String formatTrackColour(juce::uint32 argb)
{
    if (argb == 0)
        return "none";

    static constexpr char digits[] = "0123456789ABCDEF";
    const auto rgb = argb & 0x00ffffffu;
    juce::String text("#");

    for (int shift = 20; shift >= 0; shift -= 4)
        text += digits[(rgb >> shift) & 0xfu];

    return text;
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

te::Plugin* findPluginInList(te::PluginList& list, const te::EditItemID& wanted)
{
    for (auto* plugin : list)
        if (plugin != nullptr && plugin->itemID == wanted && ! komites::isListenerPlugin(plugin))
            return plugin;

    return nullptr;
}

/** Why a plugin can't be taken out: it is part of the track, not something somebody added. */
juce::String partOfTheTrack(const te::Plugin& plugin)
{
    if (dynamic_cast<const komites::KomitesPlayerPlugin*>(&plugin) != nullptr)
        return "This is where Magenta plays. Remove the track, or turn its part into audio with live.freeze.";
    if (PluginHostManager::isSafetyLimiter(plugin))
        return "The limiter on the master stays on.";
    if (dynamic_cast<const te::VolumeAndPanPlugin*>(&plugin) != nullptr || dynamic_cast<const te::VCAPlugin*>(&plugin) != nullptr
        || dynamic_cast<const te::LevelMeterPlugin*>(&plugin) != nullptr)
        return "This is the track's fader or its meter. Use mixer.set for the volume.";
    if (dynamic_cast<const te::AuxReturnPlugin*>(&plugin) != nullptr)
        return "The bus gets its sound through this.";
    return {};
}

te::Plugin* findPluginById(te::Edit& edit, const juce::String& id)
{
    const auto wanted = te::EditItemID::fromString(id);

    if (wanted.isInvalid())
        return nullptr;

    for (auto* track : te::getAllTracks(edit))
        if (auto* plugin = track != nullptr ? findPluginInList(track->pluginList, wanted) : nullptr)
            return plugin;

    if (auto* plugin = findPluginInList(edit.getMasterPluginList(), wanted))
        return plugin;

    return nullptr;
}

juce::var positionUnionSchema()
{
    return withAnyOf(objectSchema({
                         { "bar", integerSchema(1) },
                         { "beat", numberSchema(0.0) },
                         { "tick", integerSchema(0, 959) },
                         { "seconds", numberSchema(0.0) }
                     }),
                     { requiredBranch({ "bar" }),
                       requiredBranch({ "beat" }),
                       requiredBranch({ "seconds" }) });
}

constexpr double kMaxAnalysisRangeSecondsCap = 7200.0;
constexpr double kMaxAnalysisBeatField = 36000.0;

double maxAnalysisRangeSeconds(const te::Edit& edit)
{
    const double editSeconds = juce::jmax(0.0, edit.getLength().inSeconds());
    return juce::jlimit(60.0, kMaxAnalysisRangeSecondsCap, editSeconds + 60.0);
}

bool validateAnalysisRangeSeconds(te::Edit& edit, double startBeat, double endBeat,
                                  const juce::String& field, juce::String& message)
{
    if (! std::isfinite(startBeat) || ! std::isfinite(endBeat)
        || std::fabs(startBeat) > 1.0e9 || std::fabs(endBeat) > 1.0e9) {
        message = field + " is outside the supported range.";
        return false;
    }

    const auto startTime = edit.tempoSequence.toTime(
        te::BeatPosition::fromBeats(juce::jmax(0.0, startBeat)));
    const auto endTime = edit.tempoSequence.toTime(
        te::BeatPosition::fromBeats(juce::jmax(0.0, endBeat)));
    const double seconds = endTime.inSeconds() - startTime.inSeconds();
    const double limitSeconds = maxAnalysisRangeSeconds(edit);

    if (! std::isfinite(seconds) || seconds > limitSeconds) {
        message = field + " is too long; the analysis range may be at most "
                  + juce::String(juce::roundToInt(limitSeconds)) + " seconds.";
        return false;
    }

    return true;
}

void deleteEditOnMessageThread(te::Edit* edit)
{
    if (edit == nullptr)
        return;

    auto* messageManager = juce::MessageManager::getInstanceWithoutCreating();

    if (messageManager == nullptr || messageManager->isThisTheMessageThread()) {
        delete edit;
        return;
    }

    juce::MessageManager::callAsync([edit]() { delete edit; });
}

std::shared_ptr<te::Edit> makeRenderEditCopy(AudioSession& session, juce::String* error = nullptr)
{
    auto& liveEdit = session.getEdit();
    liveEdit.flushState();
    const auto stateCopy = liveEdit.state.createCopy();

    if (! stateCopy.isValid()) {
        if (error != nullptr)
            *error = "The project state could not be copied.";
        return {};
    }

    auto copied = te::loadEditFromState(session.getEngine(), stateCopy,
                                        te::Edit::EditRole::forRendering);

    if (copied == nullptr) {
        if (error != nullptr)
            *error = "The analysis project copy could not be prepared.";
        return {};
    }

    return std::shared_ptr<te::Edit>(copied.release(), [](te::Edit* edit) {
        deleteEditOnMessageThread(edit);
    });
}

int undoDepthOf(te::Edit& edit)
{
    return edit.getUndoManager().getUndoDescriptions().size();
}

int redoDepthOf(te::Edit& edit)
{
    return edit.getUndoManager().getRedoDescriptions().size();
}

// Names the newest undo step by its label and the time its first action ran. Unlike the history
// position signature it leaves out the depth, which stops growing once the history limit trims the
// oldest steps, so an agent step keeps its name while newer steps pile up above it.
juce::String newestUndoStepId(const juce::UndoManager& undoManager)
{
    if (! undoManager.canUndo())
        return {};

    return undoManager.getUndoDescription() + "|"
           + juce::String(undoManager.getTimeOfUndoTransaction().toMilliseconds());
}

double currentPlayheadBeat(te::Edit& edit)
{
    return edit.tempoSequence.toBeats(edit.getTransport().getPosition()).inBeats();
}

CommandResult outsideAgentOutputResult(const juce::String& op, const char* path)
{
    return badArgsResult(op + " writes only inside " + getAgentOutputRoot().getFullPathName()
                             + " or the temp folder",
                         path);
}

// Flushes the undo notifications of a change that ran since revisionBefore, then bumps the
// document revision once when that change made an undo step without a notification. A
// command that changed neither the undo history nor the revision changed nothing to settle.
void settleDocumentRevision(AudioSession& session, std::uint64_t revisionBefore,
                            const juce::String& historyBefore)
{
    session.flushPendingDocumentChanges();

    if (session.getDocumentRevision() == revisionBefore
        && undo::makeHistoryPositionSignature(session.getEdit().getUndoManager()) != historyBefore)
        session.bumpDocumentRevision();
}

// Errors that describe a moment rather than the request. A retry must run again, so they are never replayed.
bool isTransientErrorCode(const juce::String& code)
{
    return code == "rejected.stale_revision"
           || code == "rejected.busy"
           || code == "rejected.permission_denied"
           || code == "rejected.timeout";
}

CommandResult controllerRejection(const juce::String& code, const juce::String& message)
{
    return rejectedResult(code.isNotEmpty() ? code : juce::String("rejected.bad_args"),
                          message.isNotEmpty() ? message : juce::String("The engine rejected the change."));
}

juce::var appliedEntry(const juce::String& op)
{
    auto entry = makeObject();
    setProp(entry, "op", op);
    return entry;
}

void addWarning(CommandResult& result,
                const char* code,
                const juce::String& message,
                const char* path,
                const char* severity = "warning")
{
    auto warning = makeObject();
    setProp(warning, "code", code);
    setProp(warning, "message", message);
    setProp(warning, "path", path);
    setProp(warning, "severity", severity);
    result.warnings.add(warning);
}

te::AutomatableParameter* findParameterInPlugin(te::Plugin& plugin, const juce::String& id)
{
    for (auto* parameter : plugin.getAutomatableParameters())
        if (parameter != nullptr
            && (parameter->paramID == id || parameter->getParameterName() == id))
            return parameter;

    return nullptr;
}

/** One undoable parameter sweep across built-in and VST3 parameters. Built-in values are applied
    with notifications, which also flush the plugin's cached state; the engine's cached-value write
    passes a null UndoManager, so writing from inside perform/undo cannot re-enter the manager.
    The action stores IDs, not parameter pointers: a delete and undo creates a new parameter object
    for the same ID. */
class SetPluginParametersAction final : public juce::UndoableAction {
public:
    struct Change {
        te::EditItemID pluginId;
        juce::String parameterId;
        float oldNormalised = 0.0f;
        float newNormalised = 0.0f;
    };

    SetPluginParametersAction(te::Edit& editToChange, std::vector<Change> changesToApply)
        : edit(editToChange), changes(std::move(changesToApply))
    {
    }

    bool perform() override
    {
        apply(true);
        return true;
    }

    bool undo() override
    {
        apply(false);
        return true;
    }

    int getSizeInUnits() override
    {
        return static_cast<int>(changes.size()) * 16;
    }

private:
    void apply(bool useNewValue)
    {
        for (auto& change : changes) {
            auto plugin = te::findPluginForID(edit, change.pluginId);

            if (plugin == nullptr)
                continue;

            if (auto* parameter = findParameterInPlugin(*plugin, change.parameterId))
                parameter->setNormalisedParameter(useNewValue ? change.newNormalised
                                                              : change.oldNormalised,
                                                  juce::sendNotificationSync);
        }
    }

    te::Edit& edit;
    std::vector<Change> changes;
};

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

CommandResult handleTransportStop(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    // Agents get no rewind on a repeated stop unless they ask for it (the UI button keeps Logic's double Stop).
    const bool returnToStart = hasArg(args, "returnToStart") && static_cast<bool>(argValue(args, "returnToStart"));
    session.stop(returnToStart);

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
    juce::String positionError;

    if (! resolveBeatPosition(edit, args, beat, &positionError))
        return badArgsResult(positionError);

    if (! session.setPositionBeats(beat))
        return rejectedResult("rejected.busy", "Stop recording first.");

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

    // A track's name has room for 64 characters, and the rest is left off as it is when typed.
    const auto previousName = track->getName();
    controller.renameTrack(*track, name);

    if (track->getName() != name.substring(0, 64))
        return badArgsResult("the engine did not accept the new track name", "name");

    auto entry = appliedEntry("track.rename");
    setProp(entry, "id", trackId);
    setProp(entry, "from", previousName);
    setProp(entry, "to", track->getName());

    auto readback = makeObject();
    setProp(readback, "trackId", trackId);
    setProp(readback, "name", track->getName());

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleTrackSetColor(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();

    const auto trackId = argValue(args, "trackId").toString();
    auto* track = findTrackById(edit, trackId);

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No track with id " + trackId);

    const auto colorText = argValue(args, "color").toString();
    juce::uint32 argb = 0;

    if (colorText.equalsIgnoreCase("none")) {
        argb = 0;
    } else {
        bool valid = colorText.length() == 7 && colorText[0] == '#';

        if (valid) {
            juce::uint32 rgb = 0;

            for (int i = 1; i < 7; ++i) {
                const auto c = colorText[i];
                int digit = -1;

                if (c >= '0' && c <= '9')       digit = c - '0';
                else if (c >= 'a' && c <= 'f')  digit = c - 'a' + 10;
                else if (c >= 'A' && c <= 'F')  digit = c - 'A' + 10;

                if (digit < 0) {
                    valid = false;
                    break;
                }

                rgb = (rgb << 4) | static_cast<juce::uint32>(digit);
            }

            if (valid)
                argb = 0xff000000u | rgb;
        }

        if (! valid)
            return badArgsResult("color must be #RRGGBB or none", "color");
    }

    controller.setTrackColour(*track, argb);

    auto entry = appliedEntry("track.setColor");
    setProp(entry, "trackId", trackId);
    setProp(entry, "color", formatTrackColour(controller.getTrackColour(*track, 0)));

    auto readback = makeObject();
    setProp(readback, "trackId", trackId);
    setProp(readback, "color", formatTrackColour(controller.getTrackColour(*track, 0)));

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

    if (controller.isBeingRecorded(*track))
        return rejectedResult("rejected.busy", "Stop recording first.");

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

CommandResult handleRegionSetMidiParams(CommandService& service, const juce::var& args)
{
    juce::String error;
    const auto clips = regionClipsFromArgs(service.getSession().getEdit(), args, error);

    if (clips.empty())
        return rejectedResult("rejected.not_found", error);

    std::optional<juce::String> quantize;
    std::optional<int> quantizeStrength;
    std::optional<int> velocity;
    std::optional<int> delayTicks;

    if (hasArg(args, "quantize"))
        quantize = argValue(args, "quantize").toString();
    if (hasArg(args, "quantizeStrength"))
        quantizeStrength = static_cast<int>(argValue(args, "quantizeStrength"));
    if (hasArg(args, "velocity"))
        velocity = static_cast<int>(argValue(args, "velocity"));
    if (hasArg(args, "delayTicks"))
        delayTicks = static_cast<int>(argValue(args, "delayTicks"));

    if (! quantize.has_value() && ! quantizeStrength.has_value() && ! velocity.has_value()
        && ! delayTicks.has_value())
        return badArgsResult("one MIDI region parameter is required", "quantize");

    const auto result = RegionController::setMidiParams(clips, std::move(quantize),
                                                        quantizeStrength, velocity, delayTicks);

    if (! result.ok)
        return badArgsResult(result.message, "quantize");

    return regionApplied("region.setMidiParams", clips);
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

CommandResult handleRegionSetMute(CommandService& service, const juce::var& args)
{
    juce::String error;
    const auto clips = regionClipsFromArgs(service.getSession().getEdit(), args, error);

    if (clips.empty())
        return rejectedResult("rejected.not_found", error);

    if (! hasArg(args, "muted"))
        return badArgsResult("muted is required", "muted");

    const bool muted = static_cast<bool>(argValue(args, "muted"));
    undo::beginTransaction(service.getSession().getEdit(), muted ? "Mute Regions" : "Unmute Regions");

    for (auto* clip : clips)
        clip->setMuted(muted);

    return regionApplied("region.setMute", clips);
}

CommandResult handleClipCreateMidi(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    const auto trackId = argValue(args, "trackId").toString();
    auto* track = findAudioTrackById(edit, trackId);

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No track with id " + trackId);

    if (! ProjectController::isMidiTrack(*track))
        return badArgsResult("clip.createMidi needs a MIDI track", "trackId");

    const auto start = argValue(args, "start");
    double startBeat = 0.0;
    juce::String positionError;

    if (start.isVoid())
    {
        if (! hasArg(args, "startBeat"))
            return badArgsResult("start or startBeat is required", "start");

        auto position = makeObject();
        setProp(position, "beat", argValue(args, "startBeat"));

        if (! resolveBeatPosition(edit, position, startBeat, &positionError))
            return badArgsResult(positionError, "startBeat");
    }
    else if (! resolveBeatPosition(edit, start, startBeat, &positionError))
    {
        return badArgsResult(positionError, "start");
    }

    if (! std::isfinite(startBeat) || startBeat < 0.0)
        return badArgsResult("start is before the timeline start", "start");

    const bool hasLengthBars = hasArg(args, "lengthBars");
    const bool hasLengthBeats = hasArg(args, "lengthBeats");

    if (! hasLengthBars && ! hasLengthBeats)
        return badArgsResult("lengthBars or lengthBeats is required", "lengthBars");

    TempoMapController tempoMap(edit);
    const auto signature = tempoMap.getSignatureAtBeat(startBeat);
    const double beatsPerBar = static_cast<double>(signature.numerator)
                               * 4.0 / static_cast<double>(signature.denominator);
    const double lengthBeats = hasLengthBars
                                   ? static_cast<double>(argValue(args, "lengthBars")) * beatsPerBar
                                   : static_cast<double>(argValue(args, "lengthBeats"));

    if (! std::isfinite(lengthBeats) || lengthBeats <= 0.0)
        return badArgsResult("the clip length must be positive",
                             hasLengthBars ? "lengthBars" : "lengthBeats");

    if (! std::isfinite(startBeat + lengthBeats))
        return badArgsResult("the clip end is too large", "lengthBeats");

    const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto endTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat + lengthBeats));

    const auto name = hasArg(args, "name") ? argValue(args, "name").toString().trim()
                                           : juce::String("MIDI Clip");

    undo::beginTransaction(edit, "New MIDI Region");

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

CommandResult handleClipCreateAlias(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    juce::String trackId;
    auto* clip = findMidiClipById(edit, argValue(args, "clipId").toString(), &trackId);

    if (clip == nullptr)
        return rejectedResult("rejected.not_found", "No MIDI clip with that id.");

    double startBeat = clip->getStartBeat().inBeats() + clip->getLengthInBeats().inBeats();

    if (hasArg(args, "startBeat"))
        startBeat = static_cast<double>(argValue(args, "startBeat"));

    auto* alias = session.getProjectController().createAliasClip(*clip, startBeat);

    if (alias == nullptr)
        return rejectedResult("rejected.no_op", "Could not create the alias clip.");

    session.notifySessionMutated();

    auto readback = makeObject();
    setProp(readback, "aliasClipId", alias->itemID.toString());
    setProp(readback, "sourceClipId", clip->itemID.toString());
    setProp(readback, "trackId", trackId);
    setProp(readback, "startBeat", startBeat);
    setProp(readback, "aliasGroupId",
            alias->state.getProperty(juce::Identifier("kantusAliasGroupId")).toString());

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("clip.createAlias"));
    result.readback = readback;
    return result;
}

CommandResult handleClipConvertAlias(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    auto* clip = findMidiClipById(edit, argValue(args, "clipId").toString());

    if (clip == nullptr)
        return rejectedResult("rejected.not_found", "No MIDI clip with that id.");

    if (! session.getProjectController().convertAliasToReal(*clip))
        return rejectedResult("rejected.no_op", "The clip is not an alias.");

    session.notifySessionMutated();

    auto readback = makeObject();
    setProp(readback, "clipId", clip->itemID.toString());
    setProp(readback, "isAlias", ProjectController::isAliasClip(*clip));

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("clip.convertAliasToReal"));
    result.readback = readback;
    return result;
}

CommandResult handleMidiAddNotes(CommandService& service, const juce::var& args){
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

    const int notesBefore = clip->getSequence().getNumNotes();
    auto& undoManager = edit.getUndoManager();
    undo::beginTransaction(edit, "Add MIDI Notes");

    std::vector<MidiBatchNote> batchNotes;
    batchNotes.reserve(static_cast<std::size_t>(notes->size()));
    for (const auto& noteVar : *notes) {
        auto* note = noteVar.getDynamicObject();
        if (note == nullptr)
            continue;

        MidiBatchNote bn;
        bn.pitch = static_cast<int>(note->getProperty("pitch"));
        bn.startBeat = static_cast<double>(note->getProperty("startBeat"));
        bn.lengthBeats = static_cast<double>(note->getProperty("lengthBeats"));
        if (! std::isfinite(bn.startBeat) || ! std::isfinite(bn.lengthBeats) || ! std::isfinite(bn.startBeat + bn.lengthBeats))
            return badArgsResult("note startBeat and lengthBeats must be finite numbers", "notes");
        bn.velocity = static_cast<int>(note->getProperty("velocity"));
        bn.colour = 0;
        batchNotes.push_back(bn);
    }

    if (! batchNotes.empty()) {
        MidiBatchWriteOptions opts;
        opts.replaceNotes = false;
        opts.replaceControllers = false;
        opts.keepSysex = true;
        writeMidiBatchToClip(*clip, batchNotes, {}, opts, &undoManager);
    }

    const int notesAfter = clip->getSequence().getNumNotes();
    const int added = notesAfter - notesBefore;

    if (added <= 0)
        return badArgsResult("the engine did not add any MIDI notes", "notes");

    service.getSession().getProjectController().syncAliasGroup(*clip, &undoManager);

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

    // The fader of the Stereo Out. It has none of the others.
    if (trackId == "master") {
        auto master = edit.getMasterVolumePlugin();
        if (master == nullptr || ! hasArg(args, "volumeDb") || args.getDynamicObject()->getProperties().size() != 2)
            return badArgsResult("the master has only volumeDb", "volumeDb");
        if (VolumeShape::isDrawn(edit, nullptr))
            return rejectedResult("rejected.automated", "The master's volume is drawn along the song. Use mixer.setTrim with master: true to move all of it.");

        const auto volumeDb = juce::jlimit(-60.0, 6.0, static_cast<double>(argValue(args, "volumeDb")));
        undo::beginTransaction(edit, "Set Master Volume");
        controller.setMasterVolumeNormalized(te::decibelsToVolumeFaderPosition(static_cast<float>(volumeDb)));

        CommandResult result;
        auto entry = appliedEntry("mixer.set");
        setProp(entry, "id", "master");
        setProp(entry, "volumeDb", volumeDb);
        result.applied.add(entry);
        auto readback = makeObject();
        setProp(readback, "trackId", "master");
        setProp(readback, "volumeDb", static_cast<double>(master->getVolumeDb()));
        result.readback = readback;
        result.status = std::abs(master->getVolumeDb() - volumeDb) < 0.05 ? "applied_verified" : "applied";
        return result;
    }

    auto* track = findTrackById(edit, trackId);

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No track with id " + trackId);

    auto* audioTrack = dynamic_cast<te::AudioTrack*>(track);
    auto* folderTrack = dynamic_cast<te::FolderTrack*>(track);
    auto* volumePlugin = audioTrack != nullptr
                             ? audioTrack->getVolumePlugin()
                             : (folderTrack != nullptr ? folderTrack->getVolumePlugin() : nullptr);
    auto* vcaPlugin = folderTrack != nullptr ? folderTrack->getVCAPlugin() : nullptr;

    if (volumePlugin == nullptr && vcaPlugin == nullptr)
        return rejectedResult("rejected.not_found", "Track " + trackId + " has no volume plugin");

    if ((hasArg(args, "arm") || hasArg(args, "monitor")) && audioTrack == nullptr)
        return badArgsResult("arm and monitor apply to audio tracks only", "arm");

    if ((hasArg(args, "sendDb") || hasArg(args, "sendIndex")) && audioTrack == nullptr)
        return badArgsResult("sends apply to audio tracks only", "sendDb");

    if (! hasArg(args, "volumeDb") && ! hasArg(args, "pan")
        && ! hasArg(args, "mute") && ! hasArg(args, "solo")
        && ! hasArg(args, "arm") && ! hasArg(args, "monitor")
        && ! hasArg(args, "sendDb"))
        return badArgsResult("one mixer parameter is required", "volumeDb");

    undo::beginTransaction(edit, "Set Mixer");

    CommandResult result;
    auto entry = appliedEntry("mixer.set");
    setProp(entry, "id", trackId);

    if (hasArg(args, "volumeDb"))
    {
        const auto requestedDb = static_cast<double>(argValue(args, "volumeDb"));
        const auto volumeDb = juce::jlimit(-60.0, 6.0, requestedDb);

        if (std::abs(volumeDb - requestedDb) > 0.0001)
            addWarning(result, "mixer.volume_clamped",
                       "volumeDb " + juce::String(requestedDb, 2) + " dB was clamped to "
                           + juce::String(volumeDb, 2) + " dB.",
                       "volumeDb");

        const float normalized = te::decibelsToVolumeFaderPosition(static_cast<float>(volumeDb));

        if (audioTrack != nullptr)
            controller.setTrackVolumeNormalized(*audioTrack, normalized);
        else if (folderTrack != nullptr)
            controller.setStackVolumeNormalized(*folderTrack, normalized);
        setProp(entry, "volumeDb", volumeDb);

        auto* volAutoParam = volumePlugin != nullptr ? volumePlugin->volParam.get()
                                                     : (vcaPlugin != nullptr ? vcaPlugin->volParam.get() : nullptr);
        if (volAutoParam != nullptr
            && volAutoParam->getCurve().getNumPoints() > 0)
            addWarning(result, "mix.automation-shadow",
                       "volumeDb is shadowed by the Volume automation curve on this track. "
                       "Use mixer.setTrim for a static pre-fader gain that leaves automation untouched.",
                       "volumeDb");
    }

    if (hasArg(args, "pan"))
    {
        const auto requestedPan = static_cast<double>(argValue(args, "pan"));
        const auto pan = juce::jlimit(-1.0, 1.0, requestedPan);

        if (std::abs(pan - requestedPan) > 0.0001)
            addWarning(result, "mixer.pan_clamped",
                       "pan " + juce::String(requestedPan, 2) + " was clamped to "
                           + juce::String(pan, 2) + ".",
                       "pan");

        controller.setTrackPan(*track, static_cast<float>(pan));
        setProp(entry, "pan", pan);
    }

    if (hasArg(args, "mute"))
        controller.setTrackMuted(*track, static_cast<bool>(argValue(args, "mute")));

    if (hasArg(args, "solo"))
        controller.setTrackSoloed(*track, static_cast<bool>(argValue(args, "solo")));

    if (hasArg(args, "mute") || hasArg(args, "solo")) {
        // A conductor's mute and solo act on the kit folder; report the track that really
        // changed, so an agent does not assume the conductor track's own flags moved.
        auto& affected = ProjectController::getMuteSoloTarget(*track);

        if (&affected != track) {
            setProp(entry, "affectedTrackId", affected.itemID.toString());
            setProp(entry, "affectedTrackName", affected.getName());
        }
    }

    if (hasArg(args, "arm") && audioTrack != nullptr)
        controller.setTrackArmed(*audioTrack, static_cast<bool>(argValue(args, "arm")));

    if (hasArg(args, "monitor") && audioTrack != nullptr)
        controller.setTrackMonitoring(*audioTrack, static_cast<bool>(argValue(args, "monitor")));

    te::AuxSendPlugin* send = nullptr;

    if (hasArg(args, "sendDb") || hasArg(args, "sendIndex"))
    {
        const int sendIndex = hasArg(args, "sendIndex")
                                  ? juce::jlimit(0, 63, static_cast<int>(argValue(args, "sendIndex")))
                                  : 0;
        send = audioTrack != nullptr
                   ? audioTrack->getAuxSendPlugin(sendIndex, te::AuxPosition::byBus)
                   : nullptr;

        if (send == nullptr && audioTrack != nullptr)
        {
            if (auto plugin = edit.getPluginCache().createNewPlugin(te::AuxSendPlugin::xmlTypeName, {}))
            {
                int insertIndex = audioTrack->pluginList.size();

                if (auto* volume = audioTrack->getVolumePlugin())
                {
                    const int volumeIndex = audioTrack->pluginList.indexOf(volume);

                    if (volumeIndex >= 0)
                        insertIndex = volumeIndex + 1;
                }

                audioTrack->pluginList.insertPlugin(plugin, insertIndex, nullptr);
                send = dynamic_cast<te::AuxSendPlugin*>(plugin.get());

                if (send != nullptr)
                    send->busNumber = sendIndex;
            }
        }

        if (send != nullptr && hasArg(args, "sendDb"))
        {
            const auto requestedDb = static_cast<double>(argValue(args, "sendDb"));
            const auto sendDb = juce::jlimit(-60.0, 12.0, requestedDb);
            controller.setAuxSendGainDb(*send, static_cast<float>(sendDb));
        }
    }

    auto readback = makeObject();
    setProp(readback, "trackId", trackId);
    setProp(readback, "volumeDb", static_cast<double>(volumePlugin->getVolumeDb()));
    setProp(readback, "pan", static_cast<double>(volumePlugin->getPan()));
    setProp(readback, "muted", static_cast<bool>(track->state.getProperty(te::IDs::mute)));
    setProp(readback, "soloed", static_cast<bool>(track->state.getProperty(te::IDs::solo)));
    setProp(readback, "armed", audioTrack != nullptr && controller.isTrackArmed(*audioTrack));
    setProp(readback, "monitoring", audioTrack != nullptr && controller.isTrackMonitoring(*audioTrack));

    if (send != nullptr)
    {
        setProp(readback, "sendIndex", send->getBusNumber());
        setProp(readback, "sendDb", static_cast<double>(send->getGainDb()));
    }

    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

te::AutomatableParameter* findTrackParameter(te::Track& track, const juce::String& id)
{
    // An exact key (pluginItemId:paramId) names one instance. Plain ids are the fallback.
    if (id.isNotEmpty()) {
        for (const auto& ref : AutomationController::collectParameters(track)) {
            if (ref.parameter != nullptr && ref.key == id)
                return ref.parameter.get();
        }
    }

    for (const auto& ref : AutomationController::collectParameters(track)) {
        if (ref.parameter == nullptr)
            continue;

        if (id.isEmpty())
            return ref.isVolume ? ref.parameter.get() : nullptr;

        if (ref.parameter->paramID == id
            || ref.name.equalsIgnoreCase(id)
            || (id.equalsIgnoreCase("trim") && ref.isTrim)
            || (id.equalsIgnoreCase("volume") && ref.isVolume)
            || (id.equalsIgnoreCase("pan") && ref.isPan))
            return ref.parameter.get();
    }

    return nullptr;
}

// True when a plain id matches more than one plugin parameter on the track and no key matches
// exactly. Such an id cannot say which instance is meant, so the caller must reject it.
bool isAmbiguousTrackParameterId(te::Track& track, const juce::String& id)
{
    if (id.isEmpty())
        return false;

    int plainMatches = 0;

    for (const auto& ref : AutomationController::collectParameters(track)) {
        if (ref.parameter == nullptr)
            continue;

        if (ref.key == id)
            return false;

        if (ref.isPluginParameter
            && (ref.parameter->paramID == id || ref.name.equalsIgnoreCase(id)))
            ++plainMatches;
    }

    return plainMatches > 1;
}

CommandResult ambiguousParameterResult()
{
    return badArgsResult("parameter id is ambiguous on this track; use the key from automation.getTrackMode (pluginId:paramId)",
                         "parameterId");
}

CommandResult handleAutomationSetTrackMode(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* track = findTrackById(edit, argValue(args, "trackId").toString());

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No track with that id.");

    const auto mode = AutomationController::modeFromString(argValue(args, "mode").toString());

    if (! mode.has_value())
        return badArgsResult("mode must be one of off, read, touch, latch or write", "mode");

    AutomationController automation(edit);
    automation.setTrackMode(*track, *mode);

    auto readback = makeObject();
    setProp(readback, "trackId", track->itemID.toString());
    setProp(readback, "mode", AutomationController::modeToString(*mode));
    setProp(readback, "playbackActive", automation.isAutomationPlaybackActive(*track));

    CommandResult result;
    result.status = "applied_verified";
    result.readback = readback;
    return result;
}

CommandResult handleAutomationGetTrackMode(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* track = findTrackById(edit, argValue(args, "trackId").toString());

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No track with that id.");

    AutomationController automation(edit);
    const auto mode = automation.getTrackMode(*track);
    auto parameters = makeArray();

    for (const auto& ref : AutomationController::collectParameters(*track)) {
        if (ref.parameter == nullptr)
            continue;

        auto entry = makeObject();
        setProp(entry, "id", ref.parameter->paramID);
        setProp(entry, "key", ref.key);
        setProp(entry, "name", ref.name);
        setProp(entry, "owner", ref.ownerName);
        setProp(entry, "isVolume", ref.isVolume);
        setProp(entry, "isPan", ref.isPan);
        setProp(entry, "isTrim", ref.isTrim);
        setProp(entry, "pointCount", ref.parameter->getCurve().getNumPoints());
        addToArray(parameters, entry);
    }

    auto readback = makeObject();
    setProp(readback, "trackId", track->itemID.toString());
    setProp(readback, "mode", AutomationController::modeToString(mode));
    setProp(readback, "playbackActive", automation.isAutomationPlaybackActive(*track));
    setProp(readback, "parameters", parameters);

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handleAutomationAddPoint(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* track = findTrackById(edit, argValue(args, "trackId").toString());

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No track with that id.");

    const auto parameterId = argValue(args, "parameterId").toString();

    if (isAmbiguousTrackParameterId(*track, parameterId))
        return ambiguousParameterResult();

    auto* parameter = findTrackParameter(*track, parameterId);

    if (parameter == nullptr)
        return rejectedResult("rejected.not_found", "No matching automatable parameter.");

    const double beat = static_cast<double>(argValue(args, "beat"));

    if (! std::isfinite(beat))
        return badArgsResult("beat must be a finite number", "beat");

    float normalized = 0.0f;

    if (hasArg(args, "normalized")) {
        normalized = static_cast<float>(argValue(args, "normalized"));
    } else if (hasArg(args, "value")) {
        normalized = parameter->valueRange.convertTo0to1(static_cast<float>(argValue(args, "value")));
    } else {
        normalized = parameter->getCurrentNormalisedValue();
    }

    AutomationController automation(edit);
    const bool added = automation.addPoint(*parameter, beat, normalized);

    if (! added)
        return rejectedResult("rejected.no_op", "The automation point could not be added.");

    auto readback = makeObject();
    setProp(readback, "trackId", track->itemID.toString());
    setProp(readback, "parameterId", parameter->paramID);
    setProp(readback, "beat", beat);
    setProp(readback, "normalized", static_cast<double>(normalized));

    AutomationController::ParameterRef displayRef;
    displayRef.parameter = parameter;
    displayRef.name = parameter->getParameterName();
    setProp(readback, "display",
            AutomationController::formatParameterValue(displayRef, normalized));
    setProp(readback, "pointCount", parameter->getCurve().getNumPoints());

    CommandResult result;
    result.status = "applied_verified";
    result.readback = readback;
    return result;
}

CommandResult handleAutomationClear(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* track = findTrackById(edit, argValue(args, "trackId").toString());

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No track with that id.");

    AutomationController automation(edit);
    int cleared = 0;

    if (hasArg(args, "parameterId")) {
        if (isAmbiguousTrackParameterId(*track, argValue(args, "parameterId").toString()))
            return ambiguousParameterResult();

        auto* parameter = findTrackParameter(*track, argValue(args, "parameterId").toString());

        if (parameter == nullptr)
            return rejectedResult("rejected.not_found", "No matching automatable parameter.");

        cleared = automation.clear(*parameter) ? 1 : 0;
    } else {
        auto* audioTrack = dynamic_cast<te::AudioTrack*>(track);

        if (audioTrack == nullptr)
            return badArgsResult("automation.clear needs an audio track id", "trackId");

        cleared = automation.clearAll(*audioTrack);
    }

    auto readback = makeObject();
    setProp(readback, "trackId", track->itemID.toString());
    setProp(readback, "cleared", cleared);

    CommandResult result;
    result.status = "applied_verified";
    result.readback = readback;
    return result;
}

CommandResult handleAutomationSetRegionPoints(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = te::findClipForID(edit, te::EditItemID::fromString(argValue(args, "clipId").toString()));

    if (clip == nullptr)
        return rejectedResult("rejected.not_found", "No clip with that id.");

    const auto parameterId = argValue(args, "parameterId").toString();

    if (auto* clipTrack = clip->getTrack(); clipTrack != nullptr
        && isAmbiguousTrackParameterId(*clipTrack, parameterId))
        return ambiguousParameterResult();

    auto* points = argValue(args, "points").getArray();

    if (points == nullptr)
        return badArgsResult("points must be an array", "points");

    std::vector<AutomationController::RegionPoint> regionPoints;
    regionPoints.reserve(static_cast<std::size_t>(points->size()));

    for (const auto& item : *points) {
        auto* object = item.getDynamicObject();

        if (object == nullptr)
            return badArgsResult("each point must be an object", "points");

        AutomationController::RegionPoint point;
        point.beat = static_cast<double>(object->getProperty("beat"));
        point.value = static_cast<float>(object->getProperty("value"));
        point.curve = static_cast<float>(object->getProperty("curve"));
        regionPoints.push_back(point);
    }

    const bool stored = AutomationController::setRegionPoints(*clip, parameterId, regionPoints,
                                                              "Set Region Automation");
    auto readback = makeObject();
    setProp(readback, "clipId", clip->itemID.toString());
    setProp(readback, "parameterId", parameterId);
    setProp(readback, "pointCount", static_cast<int>(regionPoints.size()));

    if (! stored)
        return rejectedResult("rejected.no_op", "Region automation could not be written.");

    CommandResult result;
    result.status = "applied_verified";
    result.readback = readback;
    return result;
}

CommandResult handleAutomationConvertScope(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = te::findClipForID(edit, te::EditItemID::fromString(argValue(args, "clipId").toString()));

    if (clip == nullptr)
        return rejectedResult("rejected.not_found", "No clip with that id.");

    auto* track = clip->getTrack();

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "The clip has no track.");

    const auto parameterId = argValue(args, "parameterId").toString();

    if (isAmbiguousTrackParameterId(*track, parameterId))
        return ambiguousParameterResult();

    const auto from = argValue(args, "from").toString().toLowerCase();
    const auto to = argValue(args, "to").toString().toLowerCase();
    AutomationController automation(edit);
    bool converted = false;

    if (from == "region" && to == "track")
        converted = automation.convertRegionToTrack(*clip, *track, parameterId);
    else if (from == "track" && to == "region")
        converted = automation.convertTrackToRegion(*clip, *track, parameterId);

    if (! converted)
        return rejectedResult("rejected.no_op", "No automation points were converted.");

    auto readback = makeObject();
    setProp(readback, "clipId", clip->itemID.toString());
    setProp(readback, "parameterId", parameterId);
    setProp(readback, "from", from);
    setProp(readback, "to", to);

    CommandResult result;
    result.status = "applied_verified";
    result.readback = readback;
    return result;
}

CommandResult handleMixerSetTrim(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();

    if (! hasArg(args, "trimDb"))
        return badArgsResult("trimDb is required", "trimDb");

    const auto requested = static_cast<double>(argValue(args, "trimDb"));
    const float trimDb = static_cast<float>(juce::jlimit(-24.0, 24.0, requested));

    if (argValue(args, "master").isBool() && static_cast<bool>(argValue(args, "master"))) {
        controller.setMasterTrimDb(trimDb);

        CommandResult result;
        auto entry = appliedEntry("mixer.setTrim");
        setProp(entry, "master", true);
        setProp(entry, "trimDb", static_cast<double>(controller.getMasterTrimDb()));
        result.status = "applied_verified";
        result.applied.add(entry);

        auto readback = makeObject();
        setProp(readback, "master", true);
        setProp(readback, "trimDb", static_cast<double>(controller.getMasterTrimDb()));
        result.readback = readback;
        return result;
    }

    auto* track = findTrackById(edit, argValue(args, "trackId").toString());

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No track with that id.");

    controller.setTrackTrimDb(*track, trimDb);

    CommandResult result;
    auto entry = appliedEntry("mixer.setTrim");
    setProp(entry, "trackId", track->itemID.toString());
    setProp(entry, "trimDb", static_cast<double>(controller.getTrackTrimDb(*track)));
    result.status = "applied_verified";
    result.applied.add(entry);

    auto readback = makeObject();
    setProp(readback, "trackId", track->itemID.toString());
    setProp(readback, "trimDb", static_cast<double>(controller.getTrackTrimDb(*track)));
    result.readback = readback;
    return result;
}

CommandResult handleMixerSetDimSolo(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& controller = session.getProjectController();

    const bool enabled = hasArg(args, "enabled") ? static_cast<bool>(argValue(args, "enabled"))
                                                 : controller.isDimSoloEnabled();
    const float dimDb = hasArg(args, "dimDb")
                            ? static_cast<float>(argValue(args, "dimDb"))
                            : controller.getDimSoloDb();
    controller.setDimSolo(enabled, dimDb);

    CommandResult result;
    auto entry = appliedEntry("mixer.setDimSolo");
    setProp(entry, "enabled", controller.isDimSoloEnabled());
    setProp(entry, "dimDb", static_cast<double>(controller.getDimSoloDb()));
    result.status = "applied_verified";
    result.applied.add(entry);

    auto readback = makeObject();
    setProp(readback, "enabled", controller.isDimSoloEnabled());
    setProp(readback, "dimDb", static_cast<double>(controller.getDimSoloDb()));
    result.readback = readback;
    return result;
}

CommandResult handleSnapshotSave(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    MixSnapshotController snapshots(edit);
    const auto name = argValue(args, "name").toString().trim();

    if (name.isEmpty())
        return badArgsResult("name is required", "name");

    std::optional<double> lufs;

    if (hasArg(args, "lufs"))
        lufs = static_cast<double>(argValue(args, "lufs"));

    if (! snapshots.save(name, lufs))
        return rejectedResult("rejected.no_op", "The snapshot could not be saved.");

    CommandResult result;
    result.status = "applied_verified";

    auto readback = makeObject();
    setProp(readback, "name", name);
    setProp(readback, "snapshotCount", static_cast<int>(snapshots.list().size()));
    result.readback = readback;
    return result;
}

CommandResult handleSnapshotRecall(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    MixSnapshotController snapshots(edit);
    const auto name = argValue(args, "name").toString();

    if (! snapshots.has(name))
        return rejectedResult("rejected.not_found", "No snapshot named " + name);

    const bool loudnessMatch = hasArg(args, "loudnessMatch")
                                   && static_cast<bool>(argValue(args, "loudnessMatch"));
    const auto reference = hasArg(args, "reference") ? argValue(args, "reference").toString()
                                                     : snapshots.getActiveName();
    const bool recalled = loudnessMatch && reference.isNotEmpty()
                              ? snapshots.recallWithLoudnessMatch(name, reference)
                              : snapshots.recall(name);

    if (! recalled)
        return rejectedResult("rejected.no_op", "The snapshot could not be recalled.");

    CommandResult result;
    result.status = "applied_verified";

    auto readback = makeObject();
    setProp(readback, "name", name);
    setProp(readback, "active", snapshots.getActiveName());
    setProp(readback, "loudnessMatched", loudnessMatch);
    result.readback = readback;
    return result;
}

CommandResult handleSnapshotList(CommandService& service, const juce::var&)
{
    auto& edit = service.getSession().getEdit();
    MixSnapshotController snapshots(edit);
    auto array = makeArray();

    for (const auto& snapshot : snapshots.list()) {
        auto entry = makeObject();
        setProp(entry, "name", snapshot.name);
        setProp(entry, "hasLufs", snapshot.hasLufs);

        if (snapshot.hasLufs)
            setProp(entry, "lufs", snapshot.lufs);

        addToArray(array, entry);
    }

    CommandResult result;
    result.status = "applied";

    auto readback = makeObject();
    setProp(readback, "snapshots", array);
    setProp(readback, "active", snapshots.getActiveName());
    result.readback = readback;
    return result;
}

CommandResult handleSnapshotDelete(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    MixSnapshotController snapshots(edit);
    const auto name = argValue(args, "name").toString();

    if (! snapshots.remove(name))
        return rejectedResult("rejected.not_found", "No snapshot named " + name);

    CommandResult result;
    result.status = "applied_verified";

    auto readback = makeObject();
    setProp(readback, "name", name);
    setProp(readback, "snapshotCount", static_cast<int>(snapshots.list().size()));
    result.readback = readback;
    return result;
}

CommandResult handleSnapshotToggleAb(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    MixSnapshotController snapshots(edit);
    const auto a = argValue(args, "snapshotA").toString();
    const auto b = argValue(args, "snapshotB").toString();

    if (! snapshots.has(a) || ! snapshots.has(b))
        return rejectedResult("rejected.not_found", "Both snapshots must exist.");

    const bool loudnessMatch = ! hasArg(args, "loudnessMatch")
                               || static_cast<bool>(argValue(args, "loudnessMatch"));

    if (! snapshots.toggleAb(a, b, loudnessMatch))
        return rejectedResult("rejected.no_op", "A/B recall failed.");

    CommandResult result;
    result.status = "applied_verified";

    auto readback = makeObject();
    setProp(readback, "active", snapshots.getActiveName());
    setProp(readback, "loudnessMatched", loudnessMatch);
    setProp(readback, "masterTrimDb",
            static_cast<double>(service.getSession().getProjectController().getMasterTrimDb()));
    result.readback = readback;
    return result;
}

CommandResult handleUiHighlight(CommandService& service, const juce::var& args)
{
    const double startBeat = hasArg(args, "startBeat") ? static_cast<double>(argValue(args, "startBeat")) : 0.0;
    const double endBeat = hasArg(args, "endBeat") ? static_cast<double>(argValue(args, "endBeat")) : startBeat + 4.0;
    const int ttlMs = hasArg(args, "ttlMs") ? juce::jlimit(200, 60000, static_cast<int>(argValue(args, "ttlMs")))
                                            : 4000;
    service.getSession().setUiHighlight(argValue(args, "trackId").toString(),
                                        startBeat, endBeat,
                                        argValue(args, "label").toString(),
                                        ttlMs);

    CommandResult result;
    result.status = "applied";

    auto readback = makeObject();
    setProp(readback, "active", true);
    setProp(readback, "startBeat", startBeat);
    setProp(readback, "endBeat", endBeat);
    setProp(readback, "ttlMs", ttlMs);
    result.readback = readback;
    return result;
}

CommandResult handleUiClearHighlight(CommandService& service, const juce::var&)
{
    service.getSession().clearUiHighlight();

    CommandResult result;
    result.status = "applied";

    auto readback = makeObject();
    setProp(readback, "active", false);
    result.readback = readback;
    return result;
}

CommandResult handleToolGet(CommandService& service, const juce::var&)
{
    const auto settings = loadToolSettings(service.getSession().getEdit());

    auto readback = makeObject();
    setProp(readback, "primary", arrangeToolToString(settings.primary));
    setProp(readback, "secondary", arrangeToolToString(settings.secondary));
    juce::Array<juce::var> available;

    for (const auto& name : arrangeToolNames())
        available.add(name);

    setProp(readback, "available", juce::var(available));

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handleToolSet(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto settings = loadToolSettings(edit);

    if (hasArg(args, "primary")) {
        const auto tool = arrangeToolFromString(argValue(args, "primary").toString());

        if (! tool.has_value())
            return badArgsResult("primary must be a known arrange tool", "primary");

        settings.primary = *tool;
    }

    if (hasArg(args, "secondary")) {
        const auto tool = arrangeToolFromString(argValue(args, "secondary").toString());

        if (! tool.has_value())
            return badArgsResult("secondary must be a known arrange tool", "secondary");

        settings.secondary = *tool;
    }

    saveToolSettings(edit, settings);

    auto readback = makeObject();
    setProp(readback, "primary", arrangeToolToString(settings.primary));
    setProp(readback, "secondary", arrangeToolToString(settings.secondary));

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handleArrangeGetState(CommandService& service, const juce::var&)
{
    auto& edit = service.getSession().getEdit();
    const auto preferences = loadArrangePreferences(edit);

    auto readback = makeObject();
    setProp(readback, "dragMode", dragModePolicyToString(preferences.dragMode));
    setProp(readback, "snapDivision", snapDivisionToString(preferences.snapDivision));
    setProp(readback, "snapRelative", preferences.snapRelative);

    juce::Array<juce::var> modes;

    for (const auto& name : dragModePolicyNames())
        modes.add(name);

    setProp(readback, "dragModes", juce::var(modes));

    juce::Array<juce::var> divisions;

    for (const auto& name : snapDivisionNames())
        divisions.add(name);

    setProp(readback, "snapDivisions", juce::var(divisions));

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handleArrangeSetDragMode(CommandService& service, const juce::var& args)
{
    const auto policy = dragModePolicyFromString(argValue(args, "mode").toString());

    if (! policy.has_value())
        return badArgsResult("mode must be overlap, noOverlap, xFade, shuffleLeft or shuffleRight", "mode");

    auto& controller = service.getSession().getProjectController();
    controller.setDragModePolicy(*policy);

    auto readback = makeObject();
    setProp(readback, "dragMode", dragModePolicyToString(*policy));

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handleArrangeSetSnap(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto preferences = loadArrangePreferences(edit);

    if (hasArg(args, "division")) {
        const auto division = snapDivisionFromString(argValue(args, "division").toString());

        if (! division.has_value())
            return badArgsResult("division must be smart, bar, beat, 1/8, 1/16, 1/32, 1/8T, 1/16T, ticks or off",
                                 "division");

        preferences.snapDivision = *division;
    }

    if (hasArg(args, "relative"))
        preferences.snapRelative = static_cast<bool>(argValue(args, "relative"));

    saveArrangePreferences(edit, preferences);

    auto readback = makeObject();
    setProp(readback, "snapDivision", snapDivisionToString(preferences.snapDivision));
    setProp(readback, "snapRelative", preferences.snapRelative);

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handleRecordCaptureLastTake(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    te::AudioTrack* asked = nullptr;

    if (hasArg(args, "trackId")) {
        asked = te::findAudioTrackForID(session.getEdit(),
                                        te::EditItemID::fromString(argValue(args, "trackId").toString()));

        if (asked == nullptr)
            return rejectedResult("rejected.not_found", "No track has that id.");
    }

    // Notes go to a MIDI track and audio to an audio track, never to a Komites player's.
    const auto allowed = [asked](te::AudioTrack* track) { return asked == nullptr || track == asked ? track : nullptr; };
    auto* notesTrack = allowed(LastTake::trackForNotes(session, asked));
    auto* audioTrack = allowed(LastTake::trackForAudio(session, asked));

    if (notesTrack == nullptr && audioTrack == nullptr)
        return rejectedResult("rejected.not_found", "No armed or requested track for the capture.");

    const bool midi = notesTrack != nullptr && (audioTrack == nullptr || LastTake::canKeepNotes(session));
    auto* target = midi ? notesTrack : audioTrack;
    const auto taken = midi ? LastTake::keepNotes(session, *target) : LastTake::keepAudio(session, *target);

    if (! taken.ok)
        return rejectedResult("rejected.no_op", taken.message);

    session.notifySessionMutated();

    auto readback = makeObject();
    setProp(readback, "kind", midi ? "midi" : "audio");
    setProp(readback, "clipId", taken.clipId.toString());
    setProp(readback, "trackId", target->itemID.toString());
    setProp(readback, "startBeat", taken.startBeat);
    setProp(readback, "lengthBeats", taken.lengthBeats);

    if (midi)
        setProp(readback, "noteCount", taken.noteCount);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("record.captureLastTake"));
    result.readback = readback;
    return result;
}

CommandResult handleMarkerAdd(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    const auto name = argValue(args, "name").toString().trim();

    if (name.isEmpty())
        return badArgsResult("marker name must not be empty", "name");

    auto position = hasArg(args, "position") ? argValue(args, "position") : makeObject();

    if (! hasArg(args, "position"))
    {
        if (hasArg(args, "bar"))
            setProp(position, "bar", argValue(args, "bar"));
        else if (hasArg(args, "seconds"))
            setProp(position, "seconds", argValue(args, "seconds"));
        else
            setProp(position, "beat", argValue(args, "beat"));

        if (hasArg(args, "beat") && hasArg(args, "bar"))
            setProp(position, "beat", argValue(args, "beat"));

        if (hasArg(args, "tick"))
            setProp(position, "tick", argValue(args, "tick"));
    }

    double beat = 0.0;
    juce::String positionError;

    if (! resolveBeatPosition(edit, position, beat, &positionError))
        return badArgsResult(positionError, "beat");

    if (! std::isfinite(beat) || beat < 0.0)
        return badArgsResult("beat must be a non-negative finite number", "beat");

    const bool flag = argValue(args, "kind").toString() == "marker";
    const auto added = MarkerController::add(edit, name, beat, 0.0,
                                             flag ? MarkerController::Kind::flag : MarkerController::Kind::section);

    if (! added.ok)
        return rejectedResult("rejected.bad_args", added.message);

    // What was just added has to show.
    MarkerController::setGlobalTracksVisible(edit, true);

    const auto kind = juce::String(flag ? "marker" : "section");
    auto entry = appliedEntry("marker.add");
    setProp(entry, "markerId", added.markerId);
    setProp(entry, "name", name);
    setProp(entry, "kind", kind);

    auto readback = makeObject();
    setProp(readback, "markerId", added.markerId);
    setProp(readback, "name", name);
    setProp(readback, "kind", kind);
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

    if (! commands::hasAudioFileExtension(path))
        return badArgsResult("file must be an audio file (.wav, .aif, .aiff, .flac, .mp3, .ogg, .m4a).", "file");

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

//==============================================================================
// Phase 5: compose.*, analysis.*, session sheets and ui.screenshot
//==============================================================================

namespace {

int beatsPerBarAtBeat(const te::Edit& edit, double beat)
{
    const auto& signature = edit.tempoSequence.getTimeSigAt(
        te::BeatPosition::fromBeats(juce::jmax(0.0, beat)));
    return juce::jmax(1, static_cast<int>(signature.numerator.get()));
}

double bpmAtBeat(const te::Edit& edit, double beat)
{
    return edit.tempoSequence.getTempoAt(te::BeatPosition::fromBeats(juce::jmax(0.0, beat))).getBpm();
}

juce::var positionFromArgs(const juce::var& args, const char* positionKey, const char* beatKey)
{
    if (hasArg(args, positionKey))
        return argValue(args, positionKey);

    auto position = makeObject();

    if (hasArg(args, beatKey))
        setProp(position, "beat", argValue(args, beatKey));
    else
        setProp(position, "bar", 1);

    return position;
}

juce::var copyArgsWith(const juce::var& args,
                       std::initializer_list<std::pair<const char*, juce::var>> extra)
{
    auto* object = new juce::DynamicObject();

    if (auto* source = args.getDynamicObject())
        for (const auto& property : source->getProperties())
            object->setProperty(property.name, property.value);

    for (const auto& entry : extra)
        object->setProperty(entry.first, entry.second);

    return juce::var(object);
}

struct AnalysisRangeResolution {
    std::optional<te::TimeRange> range;
    juce::String errorField;
    juce::String errorMessage;
    bool isOk() const noexcept { return errorMessage.isEmpty(); }
};

AnalysisRangeResolution analysisRangeFromArgs(te::Edit& edit, const juce::var& args)
{
    AnalysisRangeResolution resolution;
    const bool hasStart = hasArg(args, "start") || hasArg(args, "startBeat");
    const bool hasEnd = hasArg(args, "end") || hasArg(args, "endBeat");

    if (! hasStart && ! hasEnd)
        return resolution;

    const juce::String startField = hasArg(args, "startBeat") ? "startBeat" : "start";
    const juce::String endField = hasArg(args, "endBeat") ? "endBeat" : "end";
    double startBeat = 0.0;
    double endBeat = 0.0;

    if (! resolveBeatPosition(edit, positionFromArgs(args, "start", "startBeat"), startBeat)) {
        resolution.errorField = startField;
        resolution.errorMessage = startField + " is not a valid position.";
        return resolution;
    }

    if (hasEnd) {
        if (! resolveBeatPosition(edit, positionFromArgs(args, "end", "endBeat"), endBeat)) {
            resolution.errorField = endField;
            resolution.errorMessage = endField + " is not a valid position.";
            return resolution;
        }
    } else {
        endBeat = startBeat + 16.0;
    }

    if (endBeat <= startBeat)
        endBeat = startBeat + 16.0;

    juce::String rangeError;

    if (! validateAnalysisRangeSeconds(edit, startBeat, endBeat, endField, rangeError)) {
        resolution.errorField = endField;
        resolution.errorMessage = rangeError;
        return resolution;
    }

    resolution.range = te::TimeRange(edit.tempoSequence.toTime(
                                         te::BeatPosition::fromBeats(juce::jmax(0.0, startBeat))),
                                     edit.tempoSequence.toTime(
                                         te::BeatPosition::fromBeats(endBeat)));
    return resolution;
}

juce::String chordSymbolFor(const juce::String& text, const ComposeEngine::Key& key)
{
    const auto roman = ComposeEngine::parseRomanNumeral(text, key);

    if (! roman.has_value()) {
        const auto symbol = ComposeEngine::parseChordSymbol(text);
        return symbol.has_value() ? text : juce::String();
    }

    const auto root = pitchNameInKey(roman->rootPc, key.majorKeynote());
    const auto& intervals = roman->intervals;

    if (intervals == std::vector<int> { 0, 3, 7 })
        return root + "m";
    if (intervals == std::vector<int> { 0, 4, 7 })
        return root;
    if (intervals == std::vector<int> { 0, 4, 7, 10 })
        return root + "7";
    if (intervals == std::vector<int> { 0, 3, 7, 10 })
        return root + "m7";
    if (intervals == std::vector<int> { 0, 4, 7, 11 })
        return root + "maj7";
    if (intervals == std::vector<int> { 0, 3, 6 })
        return root + "dim";
    if (intervals == std::vector<int> { 0, 5, 7 })
        return root + "sus4";
    if (intervals == std::vector<int> { 0, 2, 7 })
        return root + "sus2";

    return root;
}

} // namespace

CommandResult handleComposeClip(CommandService& service, const juce::var& args, const juce::String& kind)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    auto* track = findAudioTrackById(edit, argValue(args, "trackId").toString());

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No track with that id.");

    double startBeat = 0.0;
    juce::String positionError;

    if (! resolveBeatPosition(edit, positionFromArgs(args, "start", "startBeat"), startBeat,
                              &positionError))
        return badArgsResult(positionError, "start");

    const auto fullArgs = copyArgsWith(args,
                                       { { "beatsPerBar", beatsPerBarAtBeat(edit, startBeat) },
                                         { "bpm", bpmAtBeat(edit, startBeat) } });

    const auto generated = ComposeEngine::generate(kind, fullArgs);

    if (generated.error.isNotEmpty())
        return badArgsResult(generated.error);

    if (generated.notes.empty())
        return rejectedResult("rejected.no_op", "The " + kind + " request produced no notes.");

    undo::beginTransaction(edit, "Compose " + kind);
    auto& um = edit.getUndoManager();
    auto* clip = ComposeEngine::bakeClip(*track, startBeat, generated.lengthBeats, generated.name,
                                         generated.notes, "Compose " + kind, false);

    if (clip == nullptr)
        return rejectedResult("rejected.no_op", "The engine could not create the MIDI clip.");

    ComposeEngine::setRecipe(*clip, kind, fullArgs, generated.notes, &um);

    bool chordTrackSynced = false;

    if (kind == "progression" && hasArg(args, "syncChordTrack")
        && static_cast<bool>(argValue(args, "syncChordTrack"))) {
        const auto key = ComposeEngine::parseKey(argValue(fullArgs, "key").toString())
                             .value_or(ComposeEngine::Key {});
        const double beatsPerChord = static_cast<double>(
            juce::jmax(0.25, static_cast<double>(argValue(fullArgs, "beatsPerChord").isVoid()
                                                    ? static_cast<double>(beatsPerBarAtBeat(edit, startBeat))
                                                    : static_cast<double>(argValue(fullArgs, "beatsPerChord")))));
        double chordStart = startBeat;

        if (auto* chords = argValue(fullArgs, "progression").getArray()) {
            for (const auto& chord : *chords) {
                const auto symbol = chordSymbolFor(chord.toString(), key);

                if (symbol.isNotEmpty()) {
                    ChordController::addChord(edit, symbol, chordStart, beatsPerChord, false);
                    chordTrackSynced = true;
                }

                chordStart += beatsPerChord;
            }
        }
    }

    session.notifySessionMutated();

    auto entry = appliedEntry("compose." + kind);
    setProp(entry, "clipId", clip->itemID.toString());

    auto readback = makeObject();
    setProp(readback, "clipId", clip->itemID.toString());
    setProp(readback, "trackId", track->itemID.toString());
    setProp(readback, "kind", kind);
    setProp(readback, "name", clip->getName());
    setProp(readback, "startBeat", startBeat);
    setProp(readback, "lengthBeats", generated.lengthBeats);
    setProp(readback, "noteCount", static_cast<int>(generated.notes.size()));
    setProp(readback, "noteHash", ComposeEngine::noteHash(generated.notes));
    setProp(readback, "hasRecipe", true);
    setProp(readback, "chordTrackSynced", chordTrackSynced);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleComposeAutomationShape(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    auto* track = findTrackById(edit, argValue(args, "trackId").toString());

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No track with that id.");

    if (isAmbiguousTrackParameterId(*track, argValue(args, "parameterId").toString()))
        return ambiguousParameterResult();

    auto* parameter = findTrackParameter(*track, argValue(args, "parameterId").toString());

    if (parameter == nullptr)
        return rejectedResult("rejected.not_found", "No matching automatable parameter.");

    const auto shape = ComposeEngine::shapeFromString(argValue(args, "shape").toString());

    if (! shape.has_value())
        return badArgsResult("shape must be sine, triangle, rampUp, rampDown, perlin or step", "shape");

    double startBeat = 0.0;
    double endBeat = 0.0;
    juce::String positionError;

    if (! resolveBeatPosition(edit, positionFromArgs(args, "start", "startBeat"), startBeat,
                              &positionError))
        return badArgsResult(positionError, "start");

    if (hasArg(args, "end") || hasArg(args, "endBeat")) {
        if (! resolveBeatPosition(edit, positionFromArgs(args, "end", "endBeat"), endBeat,
                                  &positionError))
            return badArgsResult(positionError, "end");
    } else {
        endBeat = startBeat + 16.0;
    }

    ComposeEngine::ShapeRequest request;
    request.shape = *shape;
    request.startBeat = startBeat;
    request.endBeat = endBeat;
    request.cycles = hasArg(args, "cycles") ? static_cast<double>(argValue(args, "cycles")) : 2.0;
    request.minValue = hasArg(args, "minValue") ? static_cast<float>(argValue(args, "minValue")) : 0.0f;
    request.maxValue = hasArg(args, "maxValue") ? static_cast<float>(argValue(args, "maxValue")) : 1.0f;
    request.points = hasArg(args, "points") ? static_cast<int>(argValue(args, "points")) : 32;
    request.steps = hasArg(args, "steps") ? static_cast<int>(argValue(args, "steps")) : 8;
    request.seed = hasArg(args, "seed")
                       ? static_cast<juce::uint32>(static_cast<juce::int64>(argValue(args, "seed")))
                       : 1;

    const auto points = ComposeEngine::automationShape(request);

    if (points.empty())
        return rejectedResult("rejected.no_op", "The shape produced no points.");

    undo::beginTransaction(edit, "Compose Automation Shape");
    auto& um = edit.getUndoManager();
    auto& curve = parameter->getCurve();
    const bool replace = ! hasArg(args, "replace") || static_cast<bool>(argValue(args, "replace"));
    const auto toPosition = [&curve, &edit](double beat) {
        if (curve.timeBase == te::AutomationCurve::TimeBase::beats)
            return te::EditPosition(te::BeatPosition::fromBeats(juce::jmax(0.0, beat)));

        return te::EditPosition(edit.tempoSequence.toTime(
            te::BeatPosition::fromBeats(juce::jmax(0.0, beat))));
    };

    if (replace)
        curve.clear(&um);

    for (const auto& point : points)
        curve.addPoint(toPosition(point.beat),
                       AutomationController::toParameterValue(*parameter, point.value),
                       0.0f, &um);

    parameter->curveHasChanged();
    session.notifySessionMutated();

    auto entry = appliedEntry("compose.automationShape");
    setProp(entry, "parameterId", parameter->paramID);

    auto readback = makeObject();
    setProp(readback, "trackId", track->itemID.toString());
    setProp(readback, "parameterId", parameter->paramID);
    setProp(readback, "shape", ComposeEngine::shapeToString(*shape));
    setProp(readback, "startBeat", startBeat);
    setProp(readback, "endBeat", endBeat);
    setProp(readback, "pointCount", static_cast<int>(points.size()));
    setProp(readback, "replaced", replace);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleComposeGetRecipe(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    juce::String trackId;
    auto* clip = findMidiClipById(edit, argValue(args, "clipId").toString(), &trackId);

    if (clip == nullptr)
        return rejectedResult("rejected.not_found", "No MIDI clip with that id.");

    const auto recipe = ComposeEngine::getRecipe(*clip);

    auto readback = makeObject();
    setProp(readback, "clipId", clip->itemID.toString());
    setProp(readback, "trackId", trackId);
    setProp(readback, "hasRecipe", recipe.hasRecipe);
    setProp(readback, "kind", recipe.kind);
    setProp(readback, "noteHash", recipe.noteHash);
    setProp(readback, "manualEdits", recipe.manualEdits);
    setProp(readback, "noteCount", clip->getSequence().getNumNotes());

    if (recipe.hasRecipe) {
        setProp(readback, "args", recipe.args);
        setProp(readback, "currentNoteHash", ComposeEngine::noteHash(ComposeEngine::notesFromClip(*clip)));
    }

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handleComposeUpdateRecipe(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    juce::String trackId;
    auto* clip = findMidiClipById(edit, argValue(args, "clipId").toString(), &trackId);

    if (clip == nullptr)
        return rejectedResult("rejected.not_found", "No MIDI clip with that id.");

    const auto recipe = ComposeEngine::getRecipe(*clip);

    if (! recipe.hasRecipe)
        return rejectedResult("rejected.no_op", "The clip has no stored recipe.");

    const bool force = hasArg(args, "force") && static_cast<bool>(argValue(args, "force"));
    juce::String error;

    if (! ComposeEngine::updateRecipe(*clip, argValue(args, "patch"), force, error)) {
        auto result = rejectedResult("compose.manual_edits_exist", error);
        addWarning(result, "compose.manual_edits_exist", error, "patch");
        return result;
    }

    session.notifySessionMutated();

    const auto updated = ComposeEngine::getRecipe(*clip);
    auto readback = makeObject();
    setProp(readback, "clipId", clip->itemID.toString());
    setProp(readback, "kind", updated.kind);
    setProp(readback, "noteCount", clip->getSequence().getNumNotes());
    setProp(readback, "noteHash", updated.noteHash);
    setProp(readback, "manualEdits", updated.manualEdits);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("compose.updateRecipe"));
    result.readback = readback;
    return result;
}

CommandResult handleComposeDetachRecipe(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    juce::String trackId;
    auto* clip = findMidiClipById(edit, argValue(args, "clipId").toString(), &trackId);

    if (clip == nullptr)
        return rejectedResult("rejected.not_found", "No MIDI clip with that id.");

    undo::beginTransaction(edit, "Detach Compose Recipe");

    if (! ComposeEngine::detachRecipe(*clip, &edit.getUndoManager()))
        return rejectedResult("rejected.no_op", "The clip has no stored recipe.");

    session.notifySessionMutated();

    auto readback = makeObject();
    setProp(readback, "clipId", clip->itemID.toString());
    setProp(readback, "hasRecipe", false);
    setProp(readback, "noteCount", clip->getSequence().getNumNotes());

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("compose.detachRecipe"));
    result.readback = readback;
    return result;
}

namespace {

/** Temporarily re-enables plugins bypassed by Low Latency Mode for an offline render. */
struct LowLatencyRenderScope final {
    LowLatencyRenderScope(PluginHostManager& hostToUse, te::Edit& editToRender)
        : host(hostToUse)
    {
        host.suspendLowLatencyBypass(editToRender);
    }

    ~LowLatencyRenderScope() { host.resumeLowLatencyBypass(); }

    PluginHostManager& host;
};

} // namespace

CommandResult handleAnalysisMeasureEdit(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    if (session.isRecording())
        return rejectedResult("rejected.busy", "Stop recording before you export.");

    const auto rangeResolution = analysisRangeFromArgs(edit, args);

    if (! rangeResolution.isOk())
        return badArgsResult(rangeResolution.errorMessage, rangeResolution.errorField);

    const auto range = rangeResolution.range;
    const bool includeTracks = ! hasArg(args, "includeTracks")
                               || static_cast<bool>(argValue(args, "includeTracks"));
    const bool async = hasArg(args, "async") && static_cast<bool>(argValue(args, "async"));

    auto runMeasure = [&session, &edit, range, includeTracks]() -> CommandResult {
        const LowLatencyRenderScope renderScope(session.getPluginHostManager(), edit);
        const auto report = analysis::measureEdit(edit, range, includeTracks);

        CommandResult result;
        result.status = "applied";
        result.readback = report.toVar();
        return result;
    };

    if (async) {
        if (session.isRenderClaimed())
            return rejectedResult("rejected.busy", "A render is already running. Wait for it or cancel it.");

        juce::String copyError;
        auto renderEdit = makeRenderEditCopy(session, &copyError);

        if (renderEdit == nullptr)
            return rejectedResult("rejected.runtime", copyError);

        auto* renderEditPointer = renderEdit.get();

        return service.startBackgroundJob(
            "analysis.measureEdit", "measureEdit", true,
            [renderEditPointer, range, includeTracks]() -> CommandResult {
                const auto report = analysis::measureEdit(*renderEditPointer, range, includeTracks);
                CommandResult result;
                result.status = "applied";
                result.readback = report.toVar();
                return result;
            },
            std::move(renderEdit));
    }

    RenderClaimScope renderClaim(session);

    if (! renderClaim.isHeld())
        return rejectedResult("rejected.busy", "A render is already running. Wait for it or cancel it.");

    return runMeasure();
}

CommandResult handleAnalysisEvaluate(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    if (session.isRecording())
        return rejectedResult("rejected.busy", "Stop recording before you export.");

    analysis::MeasurementReport report;

    if (hasArg(args, "file")) {
        const auto path = argValue(args, "file").toString();

        if (! commands::hasAudioFileExtension(path))
            return badArgsResult("file must be an audio file (.wav, .aif, .aiff, .flac, .mp3, .ogg, .m4a).", "file");

        juce::File file(path);

        if (! juce::File::isAbsolutePath(path))
            file = juce::File::getCurrentWorkingDirectory().getChildFile(path);

        if (! file.existsAsFile())
            return rejectedResult("rejected.not_found", "No file at " + file.getFullPathName());

        const auto measurement = analysis::measureFile(file);

        if (! measurement.ok)
            return rejectedResult("rejected.bad_args", measurement.error);

        report.source = file.getFullPathName();
        report.sampleRate = measurement.sampleRate;
        report.numChannels = measurement.numChannels;
        report.durationSeconds = measurement.durationSeconds;
        report.master.id = "master";
        report.master.name = "File";
        report.master.metrics = measurement.metrics;
    } else {
        const auto rangeResolution = analysisRangeFromArgs(edit, args);

        if (! rangeResolution.isOk())
            return badArgsResult(rangeResolution.errorMessage, rangeResolution.errorField);

        RenderClaimScope renderClaim(session);

        if (! renderClaim.isHeld())
            return rejectedResult("rejected.busy", "A render is already running. Wait for it or cancel it.");

        const LowLatencyRenderScope renderScope(session.getPluginHostManager(), edit);
        report = analysis::measureEdit(edit, rangeResolution.range, false);
    }

    std::vector<juce::String> checkIds;

    if (auto* checks = argValue(args, "checks").getArray())
        for (const auto& check : *checks)
            checkIds.push_back(check.toString());

    analysis::CheckOptions options;

    if (hasArg(args, "truePeakCeilingDb"))
        options.truePeakCeilingDb = static_cast<double>(argValue(args, "truePeakCeilingDb"));
    if (hasArg(args, "loudnessTargetLufs"))
        options.loudnessTargetLufs = static_cast<double>(argValue(args, "loudnessTargetLufs"));
    if (hasArg(args, "loudnessToleranceLu"))
        options.loudnessToleranceLu = static_cast<double>(argValue(args, "loudnessToleranceLu"));
    if (hasArg(args, "minimumCorrelation"))
        options.minimumCorrelation = static_cast<double>(argValue(args, "minimumCorrelation"));

    const auto checks = analysis::evaluate(report, checkIds, options);
    juce::Array<juce::var> checkArray;
    int failed = 0;

    for (const auto& check : checks) {
        checkArray.add(check.toVar());

        if (! check.pass)
            ++failed;
    }

    auto readback = makeObject();
    setProp(readback, "passed", static_cast<int>(checks.size()) - failed);
    setProp(readback, "failed", failed);
    setProp(readback, "checks", juce::var(checkArray));
    setProp(readback, "integratedLufs", report.master.metrics.integratedLufs);
    setProp(readback, "truePeakDb", report.master.metrics.truePeakDb);
    setProp(readback, "loudnessRangeLu", report.master.metrics.loudnessRangeLu);
    setProp(readback, "correlation", report.master.metrics.correlation);

    juce::Array<juce::var> spectrum;
    for (const double band : report.master.metrics.spectrumDb)
        spectrum.add(band);
    setProp(readback, "spectrumDb", juce::var(spectrum));

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handleAnalysisLintScore(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    LintOptions options;

    if (hasArg(args, "key") && argValue(args, "key").toString().isNotEmpty())
        options.key = argValue(args, "key").toString();

    if (auto* trackIds = argValue(args, "trackIds").getArray())
        for (const auto& trackId : *trackIds)
            options.trackIds.add(trackId.toString());

    if (hasArg(args, "startBar") || hasArg(args, "endBar")) {
        const int startBar = hasArg(args, "startBar") ? static_cast<int>(argValue(args, "startBar")) : 1;
        const int endBar = hasArg(args, "endBar") ? static_cast<int>(argValue(args, "endBar")) : startBar + 7;
        options.startBeat = beatForBar(edit, startBar);
        options.endBeat = beatForBar(edit, endBar + 1);
    } else {
        options.startBeat = hasArg(args, "startBeat")
                                ? static_cast<double>(argValue(args, "startBeat"))
                                : 0.0;
        options.endBeat = hasArg(args, "endBeat")
                              ? static_cast<double>(argValue(args, "endBeat"))
                              : 0.0;
    }

    const auto report = lintScore(edit, options);

    CommandResult result;
    result.status = "applied";
    result.readback = report.toVar();
    return result;
}

CommandResult buildMaskingResult(const analysis::MeasurementReport& report)
{
    if (report.tracks.size() < 2) {
        CommandResult result;
        result.status = "applied";
        auto readback = makeObject();
        setProp(readback, "pairs", juce::var(juce::Array<juce::var>()));
        setProp(readback, "trackCount", static_cast<int>(report.tracks.size()));
        result.readback = readback;
        return result;
    }

    struct PairInfo {
        std::size_t a = 0;
        std::size_t b = 0;
        double overlap = 0.0;
        juce::Array<juce::var> hotBands;
        bool lowMud = false;
    };

    // Silent tracks all share the same noise floor spectrum, so their pairwise
    // overlap reads as 1.0 and would bury the real competing pairs. Masking only
    // considers tracks that measured gated loudness.
    std::vector<std::size_t> audible;
    audible.reserve(report.tracks.size());

    for (std::size_t i = 0; i < report.tracks.size(); ++i)
        if (report.tracks[i].metrics.integratedLufs > -70.0)
            audible.push_back(i);

    std::vector<PairInfo> pairs;
    const auto& bands = analysis::kSpectrumCentresHz;

    for (std::size_t a = 0; a < audible.size(); ++a) {
        for (std::size_t b = a + 1; b < audible.size(); ++b) {
            const std::size_t i = audible[a];
            const std::size_t j = audible[b];
            PairInfo info;
            info.a = i;
            info.b = j;
            double numerator = 0.0;
            double denominator = 0.0;
            bool lowA = false;
            bool lowB = false;

            for (std::size_t band = 0; band < bands.size(); ++band) {
                const double aDb = report.tracks[i].metrics.spectrumDb[band];
                const double bDb = report.tracks[j].metrics.spectrumDb[band];
                const double aPower = std::pow(10.0, aDb / 10.0);
                const double bPower = std::pow(10.0, bDb / 10.0);
                numerator += std::min(aPower, bPower);
                denominator += std::max(aPower, bPower);

                if (bands[band] < 160.0 && aDb > -45.0)
                    lowA = true;
                if (bands[band] < 160.0 && bDb > -45.0)
                    lowB = true;

                if (std::min(aDb, bDb) > -58.0 && std::abs(aDb - bDb) < 12.0) {
                    auto* bandObject = new juce::DynamicObject();
                    bandObject->setProperty("centreHz", bands[band]);
                    bandObject->setProperty("aDb", aDb);
                    bandObject->setProperty("bDb", bDb);
                    info.hotBands.add(juce::var(bandObject));
                }
            }

            info.overlap = denominator > 0.0 ? numerator / denominator : 0.0;
            info.lowMud = lowA && lowB;
            pairs.push_back(std::move(info));
        }
    }

    std::sort(pairs.begin(), pairs.end(), [](const PairInfo& left, const PairInfo& right) {
        return left.overlap > right.overlap;
    });

    juce::Array<juce::var> pairArray;

    for (const auto& pair : pairs) {
        if (pairArray.size() >= 12)
            break;

        juce::StringArray bandLabels;
        double lowest = 1.0e9;
        double highest = 0.0;

        for (const auto& band : pair.hotBands) {
            const double centre = static_cast<double>(band.getProperty("centreHz", 0.0));
            lowest = std::min(lowest, centre);
            highest = std::max(highest, centre);
            bandLabels.add(juce::String(static_cast<int>(centre)) + " Hz");
        }

        juce::String suggestion = "Tracks overlap in level but not in a shared band.";

        if (! bandLabels.isEmpty()) {
            suggestion = "Both tracks share energy around " + juce::String(static_cast<int>(lowest))
                         + " to " + juce::String(static_cast<int>(highest))
                         + " Hz. Trim one by 2 to 3 dB or cut the shared band with an EQ.";
        }

        if (pair.lowMud)
            suggestion << " Low band mud below 160 Hz: high-pass one of the two tracks.";

        auto* object = new juce::DynamicObject();
        object->setProperty("trackA", report.tracks[pair.a].name);
        object->setProperty("trackAId", report.tracks[pair.a].id);
        object->setProperty("trackB", report.tracks[pair.b].name);
        object->setProperty("trackBId", report.tracks[pair.b].id);
        object->setProperty("overlapScore", pair.overlap);
        object->setProperty("hotBands", juce::var(pair.hotBands));
        object->setProperty("lowMud", pair.lowMud);
        object->setProperty("suggestion", suggestion);
        pairArray.add(juce::var(object));
    }

    auto readback = makeObject();
    setProp(readback, "pairs", juce::var(pairArray));
    setProp(readback, "trackCount", static_cast<int>(report.tracks.size()));

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handleAnalysisMasking(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    if (session.isRecording())
        return rejectedResult("rejected.busy", "Stop recording before you export.");

    const auto rangeResolution = analysisRangeFromArgs(edit, args);

    if (! rangeResolution.isOk())
        return badArgsResult(rangeResolution.errorMessage, rangeResolution.errorField);

    const auto range = rangeResolution.range;
    const bool async = hasArg(args, "async") && static_cast<bool>(argValue(args, "async"));

    // Optional focus: only compare the requested tracks, so a busy session does
    // not bury the pair an agent asked about under unrelated overlap.
    juce::StringArray wanted;

    if (auto* trackIds = argValue(args, "trackIds").getArray())
        for (const auto& trackId : *trackIds)
            wanted.add(trackId.toString());

    if (async) {
        if (session.isRenderClaimed())
            return rejectedResult("rejected.busy", "A render is already running. Wait for it or cancel it.");

        juce::String copyError;
        auto renderEdit = makeRenderEditCopy(session, &copyError);

        if (renderEdit == nullptr)
            return rejectedResult("rejected.runtime", copyError);

        auto* renderEditPointer = renderEdit.get();

        return service.startBackgroundJob(
            "analysis.masking", "masking", true,
            [renderEditPointer, range, wanted]() -> CommandResult {
                const auto report = analysis::measureEdit(*renderEditPointer, range, true, {},
                                                          wanted.isEmpty() ? nullptr : &wanted);
                return buildMaskingResult(report);
            },
            std::move(renderEdit));
    }

    RenderClaimScope renderClaim(session);

    if (! renderClaim.isHeld())
        return rejectedResult("rejected.busy", "A render is already running. Wait for it or cancel it.");

    const LowLatencyRenderScope renderScope(session.getPluginHostManager(), edit);
    const auto report = analysis::measureEdit(edit, range, true, {},
                                              wanted.isEmpty() ? nullptr : &wanted);
    return buildMaskingResult(report);
}

CommandResult handleAnalysisRenderEvidence(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    if (session.isRecording())
        return rejectedResult("rejected.busy", "Stop recording before you export.");

    EvidenceOptions options;

    if (hasArg(args, "startBeat"))
        options.startBeat = static_cast<double>(argValue(args, "startBeat"));
    else if (hasArg(args, "start")) {
        double beat = 0.0;

        if (! resolveBeatPosition(edit, argValue(args, "start"), beat))
            return badArgsResult("start is not a valid position", "start");

        options.startBeat = beat;
    }

    const juce::String endField = hasArg(args, "endBeat") ? "endBeat" : "end";

    if (hasArg(args, "endBeat"))
        options.endBeat = static_cast<double>(argValue(args, "endBeat"));
    else if (hasArg(args, "end")) {
        double beat = 0.0;

        if (! resolveBeatPosition(edit, argValue(args, "end"), beat))
            return badArgsResult("end is not a valid position", "end");

        options.endBeat = beat;
    }

    if (! std::isfinite(options.startBeat) || ! std::isfinite(options.endBeat))
        return badArgsResult(endField + " must be a finite number.", endField);

    if (options.endBeat <= options.startBeat)
        return badArgsResult("endBeat must be later than startBeat", "endBeat");

    juce::String rangeError;

    if (! validateAnalysisRangeSeconds(edit, options.startBeat, options.endBeat, endField, rangeError))
        return badArgsResult(rangeError, endField);

    const auto folderText = argValue(args, "outputFolder").toString();

    if (folderText.isNotEmpty())
    {
        if (! resolveAgentOutputPath(folderText, options.outputFolder))
            return outsideAgentOutputResult("analysis.renderEvidence", "outputFolder");
    }
    else
    {
        options.outputFolder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                   .getChildFile("KantusEvidence");
    }

    options.prefix = hasArg(args, "prefix") ? argValue(args, "prefix").toString()
                                            : juce::String("evidence");
    if (! isSafeFileStem(options.prefix))
        return badArgsResult("prefix must be a plain file name without folders, colons or dots", "prefix");
    options.includeSpectrogram = ! hasArg(args, "includeSpectrogram")
                                 || static_cast<bool>(argValue(args, "includeSpectrogram"));
    options.includeWaveform = ! hasArg(args, "includeWaveform")
                              || static_cast<bool>(argValue(args, "includeWaveform"));
    options.includeAudition = hasArg(args, "includeAudition")
                              && static_cast<bool>(argValue(args, "includeAudition"));

    if (hasArg(args, "compareTo") && argValue(args, "compareTo").toString().isNotEmpty()) {
        const auto comparePath = argValue(args, "compareTo").toString();

        if (! juce::File(comparePath).getFileExtension().equalsIgnoreCase(".json"))
            return badArgsResult("compareTo must be a .json metrics file.", "compareTo");

        options.compareMetrics = juce::File(comparePath);
    }

    const bool async = hasArg(args, "async") && static_cast<bool>(argValue(args, "async"));

    if (async) {
        if (session.isRenderClaimed())
            return rejectedResult("rejected.busy", "A render is already running. Wait for it or cancel it.");

        juce::String copyError;
        auto renderEdit = makeRenderEditCopy(session, &copyError);

        if (renderEdit == nullptr)
            return rejectedResult("rejected.runtime", copyError);

        auto* renderEditPointer = renderEdit.get();

        return service.startBackgroundJob(
            "analysis.renderEvidence", options.outputFolder.getFullPathName(), true,
            [renderEditPointer, options]() -> CommandResult {
                const auto evidence = renderEvidence(*renderEditPointer, options);
                auto readback = evidence.toVar();
                if (! evidence.ok) {
                    auto result = rejectedResult("rejected.no_op", evidence.error);
                    result.readback = readback;
                    return result;
                }
                CommandResult result;
                result.status = "applied_verified";
                result.applied.add(appliedEntry("analysis.renderEvidence"));
                result.readback = readback;
                return result;
            },
            std::move(renderEdit));
    }

    RenderClaimScope renderClaim(session);

    if (! renderClaim.isHeld())
        return rejectedResult("rejected.busy", "A render is already running. Wait for it or cancel it.");

    const LowLatencyRenderScope renderScope(session.getPluginHostManager(), edit);
    const auto evidence = renderEvidence(edit, options);
    auto readback = evidence.toVar();

    if (! evidence.ok) {
        auto result = rejectedResult("rejected.no_op", evidence.error);
        result.readback = readback;
        return result;
    }

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("analysis.renderEvidence"));
    result.readback = readback;
    return result;
}

CommandResult handleSessionArrangementSheet(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    SheetOptions options;
    options.startBar = hasArg(args, "startBar") ? static_cast<int>(argValue(args, "startBar")) : 1;
    options.endBar = hasArg(args, "endBar") ? static_cast<int>(argValue(args, "endBar")) : 0;

    if (auto* trackIds = argValue(args, "trackIds").getArray())
        for (const auto& trackId : *trackIds)
            options.trackIds.add(trackId.toString());

    const auto sheet = arrangementSheet(edit, options);

    auto readback = makeObject();
    setProp(readback, "markdown", sheet.markdown);
    setProp(readback, "json", sheet.json);
    setProp(readback, "characters", sheet.markdown.length());

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handleSessionScoreSheet(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    SheetOptions options;
    options.startBar = hasArg(args, "startBar") ? static_cast<int>(argValue(args, "startBar")) : 1;
    options.endBar = hasArg(args, "endBar") ? static_cast<int>(argValue(args, "endBar")) : 0;

    if (auto* trackIds = argValue(args, "trackIds").getArray())
        for (const auto& trackId : *trackIds)
            options.trackIds.add(trackId.toString());

    const auto sheet = scoreSheet(edit, options);

    auto readback = makeObject();
    setProp(readback, "markdown", sheet.markdown);
    setProp(readback, "json", sheet.json);
    setProp(readback, "characters", sheet.markdown.length());

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handleUiScreenshot(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    const auto pathText = argValue(args, "path").toString();
    juce::File file;

    if (pathText.isEmpty()) {
        file = juce::File::getSpecialLocation(juce::File::tempDirectory)
                   .getChildFile("KantusScreenshot_" + juce::String(juce::Time::currentTimeMillis())
                                 + ".png");
    } else if (! resolveAgentOutputPath(pathText, file)) {
        return outsideAgentOutputResult("ui.screenshot", "path");
    }

    file.getParentDirectory().createDirectory();
    const int width = hasArg(args, "width")
                          ? juce::jlimit(320, 7680, static_cast<int>(argValue(args, "width")))
                          : 1440;
    const int height = hasArg(args, "height")
                           ? juce::jlimit(240, 4320, static_cast<int>(argValue(args, "height")))
                           : 900;
    const float scale = hasArg(args, "scale")
                            ? juce::jlimit(1.0f, 4.0f, static_cast<float>(argValue(args, "scale")))
                            : 1.0f;

    if (! session.captureScreenshot(file, width, height, scale)) {
        CommandResult result;
        result.status = "runtime";
        result.stateClass = "runtime";
        result.errorCode = "runtime.no_ui";
        result.errorMessage = "No UI is attached to capture a screenshot.";
        return result;
    }

    auto readback = makeObject();
    setProp(readback, "path", file.getFullPathName());
    setProp(readback, "width", width);
    setProp(readback, "height", height);
    setProp(readback, "scale", scale);
    setProp(readback, "bytes", file.existsAsFile() ? file.getSize() : 0);
    setProp(readback, "undoDepth",
            static_cast<int>(session.getEdit().getUndoManager().getUndoDescriptions().size()));

    CommandResult result;
    result.status = "applied";
    result.stateClass = "runtime";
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

CommandResult handleStateSummary(CommandService& service, const juce::var&)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    auto summary = makeObject();
    setProp(summary, "revision", static_cast<juce::int64>(service.getRevision()));
    setProp(summary, "undoDepth", undoDepthOf(edit));
    setProp(summary, "redoDepth", redoDepthOf(edit));

    auto tempo = makeObject();
    setProp(tempo, "bpm", session.getBpm());
    int numerator = 4;
    int denominator = 4;
    session.getTimeSignature(numerator, denominator);
    setProp(tempo, "timeSignatureNumerator", numerator);
    setProp(tempo, "timeSignatureDenominator", denominator);
    setProp(summary, "tempo", tempo);

    auto cycle = makeObject();
    const auto loopRange = edit.getTransport().getLoopRange();
    setProp(cycle, "enabled", session.isCycleEnabled());
    setProp(cycle, "startBeat", edit.tempoSequence.toBeats(loopRange.getStart()).inBeats());
    setProp(cycle, "endBeat", edit.tempoSequence.toBeats(loopRange.getEnd()).inBeats());
    setProp(summary, "cycle", cycle);

    auto tracks = makeArray();
    auto& controller = session.getProjectController();

    for (auto* track : te::getAudioTracks(edit))
    {
        if (track == nullptr)
            continue;

        auto entry = makeObject();
        setProp(entry, "id", track->itemID.toString());
        setProp(entry, "index", te::getAudioTracks(edit).indexOf(track));
        setProp(entry, "name", track->getName());
        setProp(entry, "color", formatTrackColour(controller.getTrackColour(*track, 0)));
        const auto kind = ProjectController::isAuxBusTrack(*track)
                              ? juce::String("bus")
                              : (ProjectController::isMidiTrack(*track) ? juce::String("midi")
                                                                        : juce::String("audio"));
        setProp(entry, "kind", kind);
        setProp(entry, "muted", static_cast<bool>(track->state.getProperty(te::IDs::mute)));
        setProp(entry, "soloed", static_cast<bool>(track->state.getProperty(te::IDs::solo)));
        setProp(entry, "armed", controller.isTrackArmed(*track));
        setProp(entry, "clipCount", track->getClips().size());

        int pluginCount = 0;

        for (auto* plugin : track->pluginList)
        {
            if (plugin == nullptr
                || dynamic_cast<te::VolumeAndPanPlugin*>(plugin) != nullptr
                || dynamic_cast<te::LevelMeterPlugin*>(plugin) != nullptr
                || komites::isListenerPlugin(plugin))
                continue;

            ++pluginCount;
        }

        setProp(entry, "pluginCount", pluginCount);
        addToArray(tracks, entry);
    }

    setProp(summary, "tracks", tracks);

    auto markers = makeArray();
    int pluginTotal = 0;

    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr)
            pluginTotal += track->pluginList.size();

    const auto markerList = MarkerController::getMarkers(edit);

    for (const auto& marker : markerList)
    {
        auto entry = makeObject();
        setProp(entry, "id", marker.markerId);
        setProp(entry, "name", marker.name);
        setProp(entry, "kind", marker.kind == MarkerController::Kind::flag ? "marker" : "section");
        setProp(entry, "startBeat", marker.startBeat);
        setProp(entry, "lengthBeats", marker.lengthBeats);
        addToArray(markers, entry);
    }

    setProp(summary, "markers", markers);
    setProp(summary, "trackCount", tracks.getArray() != nullptr ? tracks.getArray()->size() : 0);
    setProp(summary, "markerCount", markers.getArray() != nullptr ? markers.getArray()->size() : 0);
    setProp(summary, "pluginCount", pluginTotal);
    int clipTotal = 0;

    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr)
            clipTotal += track->getClips().size();

    setProp(summary, "clipCount", clipTotal);
    setProp(summary, "warnings", makeArray());

    CommandResult result;
    result.status = "applied";
    result.readback = summary;
    return result;
}

CommandResult handleHistoryUndo(CommandService& service, const juce::var& args)
{
    int steps = hasArg(args, "steps") ? static_cast<int>(argValue(args, "steps")) : 1;

    if (steps < 1)
        return badArgsResult("steps must be at least 1", "steps");

    // Without force an agent undo only reverts steps the agent made. A step the human made stops it,
    // so the agent cannot revert the user's work by accident. force keeps the old position-only undo.
    const bool force = hasArg(args, "force") && static_cast<bool>(argValue(args, "force"));

    auto& session = service.getSession();
    auto& edit = session.getEdit();
    auto& undoManager = edit.getUndoManager();
    auto& controller = session.getProjectController();

    // Undo would end the owner's recording.
    if (session.isRecording())
        return rejectedResult("rejected.busy", "Stop recording first.");

    int undone = 0;
    juce::String stopReason;
    juce::String blockingLabel;

    while (undone < steps && undoManager.canUndo())
    {
        if (! force && ! service.isNewestUndoStepAgents())
        {
            blockingLabel = undoManager.getUndoDescription();
            stopReason = "The newest undo step (" + blockingLabel
                         + ") was not made by the agent. Pass force: true to undo it anyway.";
            break;
        }

        // The undone step stays in the agent's ledger, so redoing it makes it the agent's again.
        // The controller also re-projects volume/pan parameters from the reverted state.
        if (! controller.undo())
            break;

        ++undone;
    }

    if (undone == 0 && stopReason.isNotEmpty())
    {
        auto readback = makeObject();
        setProp(readback, "undoLabel", blockingLabel);
        setProp(readback, "undoDepth", undoDepthOf(edit));
        setProp(readback, "redoDepth", redoDepthOf(edit));

        auto result = rejectedResult("rejected.unsafe", stopReason);
        result.readback = readback;
        return result;
    }

    if (undone == 0)
        return rejectedResult("rejected.nothing_to_undo", "There is no undo step to reverse.");

    auto readback = makeObject();
    setProp(readback, "undone", undone);
    setProp(readback, "undoDepth", undoDepthOf(edit));
    setProp(readback, "redoDepth", redoDepthOf(edit));

    CommandResult result;
    result.status = "applied";
    result.applied.add(appliedEntry("history.undo"));

    if (stopReason.isNotEmpty())
    {
        setProp(readback, "undoLabel", blockingLabel);
        addWarning(result, "rejected.unsafe", stopReason, "steps");
    }

    result.readback = readback;
    return result;
}

CommandResult handleHistoryRedo(CommandService& service, const juce::var& args)
{
    int steps = hasArg(args, "steps") ? static_cast<int>(argValue(args, "steps")) : 1;

    if (steps < 1)
        return badArgsResult("steps must be at least 1", "steps");

    auto& session = service.getSession();
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();

    if (session.isRecording())
        return rejectedResult("rejected.busy", "Stop recording first.");

    int redone = 0;

    // A redone step keeps its name, so a redone agent step is the agent's again and a redone
    // human step stays the human's. The ledger needs no update here. The controller also
    // re-projects volume/pan parameters from the replayed state.
    while (redone < steps && controller.redo())
        ++redone;

    if (redone == 0)
        return rejectedResult("rejected.nothing_to_redo", "There is no redo step to replay.");

    auto readback = makeObject();
    setProp(readback, "redone", redone);
    setProp(readback, "undoDepth", undoDepthOf(edit));
    setProp(readback, "redoDepth", redoDepthOf(edit));

    CommandResult result;
    result.status = "applied";
    result.applied.add(appliedEntry("history.redo"));
    result.readback = readback;
    return result;
}

CommandResult handleSessionCheckout(CommandService& service, const juce::var&)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    auto readback = makeObject();
    setProp(readback, "revision", static_cast<juce::int64>(service.getRevision()));
    setProp(readback, "undoDepth", undoDepthOf(edit));
    setProp(readback, "format", "tracktion-edit-xml");
    setProp(readback, "xml", edit.state.createCopy().toXmlString());

    const auto projectFile = session.getSessionSafety().getProjectFile();

    if (projectFile != juce::File{})
        setProp(readback, "projectPath", projectFile.getFullPathName());

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

bool mergeStateTree(juce::ValueTree target,
                    const juce::ValueTree& source,
                    juce::UndoManager& manager)
{
    if (! target.isValid() || ! source.isValid() || target.getType() != source.getType())
        return false;

    for (int i = target.getNumProperties(); --i >= 0;)
    {
        const auto name = target.getPropertyName(i);

        if (! source.hasProperty(name))
            target.removeProperty(name, &manager);
    }

    for (int i = 0; i < source.getNumProperties(); ++i)
    {
        const auto name = source.getPropertyName(i);
        const auto value = source.getProperty(name);

        if (! target.hasProperty(name) || target.getProperty(name) != value)
            target.setProperty(name, value, &manager);
    }

    juce::Array<int> matchedTargetIndices;
    std::vector<juce::ValueTree> desiredChildren;
    desiredChildren.reserve(static_cast<std::size_t>(source.getNumChildren()));

    for (int i = 0; i < source.getNumChildren(); ++i)
    {
        const auto sourceChild = source.getChild(i);
        const bool sourceHasId = sourceChild.hasProperty("id");
        int match = -1;

        for (int j = 0; j < target.getNumChildren(); ++j)
        {
            if (matchedTargetIndices.contains(j))
                continue;

            const auto targetChild = target.getChild(j);

            if (targetChild.getType() != sourceChild.getType())
                continue;

            if (sourceHasId)
            {
                if (! targetChild.hasProperty("id")
                    || targetChild.getProperty("id").toString() != sourceChild.getProperty("id").toString())
                    continue;
            }
            else if (targetChild.hasProperty("id"))
            {
                continue;
            }

            match = j;
            break;
        }

        if (match < 0)
        {
            auto copy = sourceChild.createCopy();
            target.appendChild(copy, &manager);
            desiredChildren.push_back(copy);
        }
        else
        {
            matchedTargetIndices.add(match);
            auto targetChild = target.getChild(match);
            mergeStateTree(targetChild, sourceChild, manager);
            desiredChildren.push_back(targetChild);
        }
    }

    // Remove target children that no source child matched. Added copies were
    // appended after the original children, so match by identity instead.
    for (int j = target.getNumChildren(); --j >= 0;)
    {
        bool keep = false;

        for (const auto& desired : desiredChildren)
            if (target.getChild(j) == desired)
            {
                keep = true;
                break;
            }

        if (! keep)
            target.removeChild(j, &manager);
    }

    for (std::size_t i = 0; i < desiredChildren.size(); ++i)
    {
        const int currentIndex = target.indexOf(desiredChildren[i]);
        const int wantedIndex = static_cast<int>(i);

        if (currentIndex >= 0 && currentIndex != wantedIndex)
            target.moveChild(currentIndex, wantedIndex, &manager);
    }

    return true;
}

CommandResult handleSessionCommit(CommandService& service, const juce::var& args)
{
    // The whole Edit tree is merged, so the caller must prove it checked the tree out.
    if (! service.getCallExpectedRevision().has_value())
        return badArgsResult("session.commit requires expectedRevision from session.checkout",
                             "expectedRevision");

    const auto xmlText = argValue(args, "xml").toString();

    if (xmlText.isEmpty())
        return badArgsResult("xml is required", "xml");

    auto root = juce::XmlDocument::parse(xmlText);

    if (root == nullptr || ! root->hasTagName("EDIT"))
        return rejectedResult("rejected.bad_xml",
                              "session.commit needs a complete <EDIT> state document.");

    const auto incoming = juce::ValueTree::fromXml(*root);

    if (! incoming.isValid() || ! incoming.hasType("EDIT"))
        return rejectedResult("rejected.bad_xml", "The XML could not be read as an Edit state.");

    auto& session = service.getSession();
    auto& edit = session.getEdit();
    auto& undoManager = edit.getUndoManager();
    const auto revisionBefore = service.getRevision();
    const auto historyBefore = undo::makeHistoryPositionSignature(undoManager);
    undo::beginTransaction(edit, "Session Commit");
    mergeStateTree(edit.state, incoming, undoManager);
    settleDocumentRevision(session, revisionBefore, historyBefore);

    auto readback = makeObject();
    setProp(readback, "revision", static_cast<juce::int64>(service.getRevision()));
    setProp(readback, "undoDepth", undoDepthOf(edit));
    setProp(readback, "xmlBytes", static_cast<int>(xmlText.getNumBytesAsUTF8()));

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("session.commit"));
    result.readback = readback;
    return result;
}

double clipStartBeatAt(const te::Edit& edit, const te::Clip& clip)
{
    return edit.tempoSequence.toBeats(clip.getPosition().getStart()).inBeats();
}

double clipLengthBeatAt(const te::Edit& edit, const te::Clip& clip)
{
    return edit.tempoSequence.toBeats(clip.getPosition().getEnd()).inBeats()
           - clipStartBeatAt(edit, clip);
}

CommandResult markerResultToCommand(const MarkerController::Result& result,
                                    const char* commandId)
{
    if (! result.ok)
        return controllerRejection("rejected.bad_args", result.message);

    auto entry = appliedEntry(commandId);
    setProp(entry, "markerId", result.markerId);

    auto readback = makeObject();
    setProp(readback, "markerId", result.markerId);
    setProp(readback, "startBeat", result.startBeat);
    setProp(readback, "name", result.message);

    CommandResult commandResult;
    commandResult.status = "applied_verified";
    commandResult.applied.add(entry);
    commandResult.readback = readback;
    return commandResult;
}

CommandResult handleClipCreateAudio(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    auto* track = findAudioTrackById(edit, argValue(args, "trackId").toString());

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No audio track with that id.");

    const auto path = argValue(args, "file").toString();

    if (path.isEmpty())
        return badArgsResult("file is required", "file");

    juce::File file(path);

    if (! juce::File::isAbsolutePath(path))
        file = juce::File::getCurrentWorkingDirectory().getChildFile(path);

    if (! file.existsAsFile())
        return rejectedResult("rejected.not_found", "No file at " + file.getFullPathName());

    double startBeat = 0.0;
    juce::String positionError;

    if (hasArg(args, "start"))
    {
        if (! resolveBeatPosition(edit, argValue(args, "start"), startBeat, &positionError))
            return badArgsResult(positionError, "start");
    }
    else if (hasArg(args, "startBeat"))
    {
        startBeat = static_cast<double>(argValue(args, "startBeat"));
    }

    if (! std::isfinite(startBeat) || startBeat < 0.0)
        return badArgsResult("start must be zero or greater", "start");

    auto* clip = session.getProjectController().importAudioFile(*track, file, startBeat);

    if (clip == nullptr)
        return badArgsResult("the engine could not import the audio file", "file");

    if (hasArg(args, "name") && argValue(args, "name").toString().trim().isNotEmpty())
        clip->setName(argValue(args, "name").toString().trim());

    auto entry = appliedEntry("clip.createAudio");
    setProp(entry, "clipId", clip->itemID.toString());

    auto readback = makeObject();
    setProp(readback, "clipId", clip->itemID.toString());
    setProp(readback, "trackId", track->itemID.toString());
    setProp(readback, "startBeat", clipStartBeatAt(edit, *clip));
    setProp(readback, "lengthBeats", clipLengthBeatAt(edit, *clip));

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleClipMove(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findAnyClipById(edit, argValue(args, "clipId").toString());

    if (clip == nullptr)
        return rejectedResult("rejected.not_found", "No clip with that id.");

    double beat = 0.0;
    juce::String positionError;

    if (hasArg(args, "start"))
    {
        if (! resolveBeatPosition(edit, argValue(args, "start"), beat, &positionError))
            return badArgsResult(positionError, "start");
    }
    else
    {
        beat = static_cast<double>(argValue(args, "startBeat"));
    }

    if (! std::isfinite(beat) || beat < 0.0)
        return badArgsResult("startBeat must be zero or greater", "startBeat");

    undo::beginTransaction(edit, "Move Region");
    RegionController::moveTo(*clip, beat);

    auto entry = appliedEntry("clip.move");
    setProp(entry, "clipId", clip->itemID.toString());

    auto readback = makeObject();
    setProp(readback, "clipId", clip->itemID.toString());
    setProp(readback, "startBeat", clipStartBeatAt(edit, *clip));
    setProp(readback, "lengthBeats", clipLengthBeatAt(edit, *clip));

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleClipTrim(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findAnyClipById(edit, argValue(args, "clipId").toString());

    if (clip == nullptr)
        return rejectedResult("rejected.not_found", "No clip with that id.");

    const double lengthBeats = static_cast<double>(argValue(args, "lengthBeats"));

    if (! std::isfinite(lengthBeats) || lengthBeats <= 0.0)
        return badArgsResult("lengthBeats must be positive", "lengthBeats");

    const double lengthBefore = clip->getLengthInBeats().inBeats();
    undo::beginTransaction(edit, "Trim Region");
    clip->setEnd(edit.tempoSequence.toTime(
                     te::BeatPosition::fromBeats(clipStartBeatAt(edit, *clip) + lengthBeats)),
                 true);
    PatternRegion::lengthChanged(*clip, lengthBefore);

    auto entry = appliedEntry("clip.trim");
    setProp(entry, "clipId", clip->itemID.toString());

    auto readback = makeObject();
    setProp(readback, "clipId", clip->itemID.toString());
    setProp(readback, "startBeat", clipStartBeatAt(edit, *clip));
    setProp(readback, "lengthBeats", clipLengthBeatAt(edit, *clip));

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleClipSplit(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findAnyClipById(edit, argValue(args, "clipId").toString());

    if (clip == nullptr)
        return rejectedResult("rejected.not_found", "No clip with that id.");

    double atBeat = 0.0;
    juce::String positionError;

    if (hasArg(args, "at"))
    {
        if (! resolveBeatPosition(edit, argValue(args, "at"), atBeat, &positionError))
            return badArgsResult(positionError, "at");
    }
    else
    {
        atBeat = static_cast<double>(argValue(args, "atBeat"));
    }

    if (! std::isfinite(atBeat))
        return badArgsResult("atBeat must be a number", "atBeat");

    auto* clipTrack = dynamic_cast<te::ClipTrack*>(clip->getTrack());

    if (clipTrack == nullptr)
        return rejectedResult("rejected.bad_args", "The clip has no editable track.");

    const auto leftId = clip->itemID.toString();
    undo::beginTransaction(edit, "Split Region");
    auto* right = clipTrack->splitClip(*clip, edit.tempoSequence.toTime(te::BeatPosition::fromBeats(atBeat)));

    if (right == nullptr)
        return badArgsResult("the split point must be inside the clip", "atBeat");


    auto entry = appliedEntry("clip.split");
    setProp(entry, "clipId", leftId);
    setProp(entry, "rightClipId", right->itemID.toString());

    auto readback = makeObject();
    setProp(readback, "leftClipId", leftId);
    setProp(readback, "rightClipId", right->itemID.toString());
    setProp(readback, "atBeat", atBeat);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleClipJoin(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    juce::Array<te::Clip*> clips;
    if (const auto* ids = argValue(args, "clipIds").getArray())
        for (const auto& id : *ids) {
            auto* clip = findAnyClipById(edit, id.toString());
            if (clip == nullptr)
                return rejectedResult("rejected.not_found", "No region matches clipId '" + id.toString() + "'.");
            clips.addIfNotAlreadyThere(clip);
        }

    const auto joined = service.getSession().getProjectController().joinClips(clips);
    if (joined.problem.isNotEmpty())
        return rejectedResult("rejected.not_possible", joined.problem);

    juce::Array<juce::var> regions;
    for (const auto& id : joined.regions)
        regions.add(id.toString());

    auto readback = makeObject();
    setProp(readback, "clipIds", regions);
    auto entry = appliedEntry("clip.join");
    setProp(entry, "clipIds", regions);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleClipDelete(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findAnyClipById(edit, argValue(args, "clipId").toString());

    if (clip == nullptr)
        return rejectedResult("rejected.not_found", "No clip with that id.");

    const auto clipId = clip->itemID.toString();
    auto* ownerTrack = clip->getTrack();
    const auto trackId = ownerTrack != nullptr ? ownerTrack->itemID.toString() : juce::String();
    undo::beginTransaction(edit, "Delete Region");
    clip->removeFromParent();

    auto entry = appliedEntry("clip.delete");
    setProp(entry, "clipId", clipId);

    auto readback = makeObject();
    setProp(readback, "clipId", clipId);
    setProp(readback, "trackId", trackId);
    setProp(readback, "deleted", findAnyClipById(edit, clipId) == nullptr);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleMidiRemoveNotes(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findMidiClipById(edit, argValue(args, "clipId").toString());

    if (clip == nullptr)
        return rejectedResult("rejected.not_found", "No MIDI clip with that id.");

    auto& sequence = clip->getSequence();
    std::vector<int> pitches;

    if (auto* array = argValue(args, "pitches").getArray())
        for (const auto& value : *array)
            pitches.push_back(static_cast<int>(value));

    if (pitches.empty() && ! hasArg(args, "all"))
        return badArgsResult("pitches is required", "pitches");

    const bool removeAll = static_cast<bool>(argValue(args, "all"));
    std::vector<te::MidiNote*> notesToRemove;

    for (auto* note : sequence.getNotes())
    {
        if (note == nullptr)
            continue;

        if (removeAll
            || std::find(pitches.begin(), pitches.end(), note->getNoteNumber()) != pitches.end())
            notesToRemove.push_back(note);
    }

    if (notesToRemove.empty())
        return rejectedResult("rejected.not_found", "No matching notes were found.");

    auto& undoManager = edit.getUndoManager();
    undo::beginTransaction(edit, "Remove MIDI Notes");

    for (auto* note : notesToRemove)
        sequence.removeNote(*note, &undoManager);

    service.getSession().getProjectController().syncAliasGroup(*clip, &undoManager);

    auto entry = appliedEntry("midi.removeNotes");
    setProp(entry, "clipId", clip->itemID.toString());
    setProp(entry, "removed", static_cast<int>(notesToRemove.size()));

    auto readback = makeObject();
    setProp(readback, "clipId", clip->itemID.toString());
    setProp(readback, "noteCount", sequence.getNumNotes());
    setProp(readback, "removed", static_cast<int>(notesToRemove.size()));

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleMidiTranspose(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findMidiClipById(edit, argValue(args, "clipId").toString());

    if (clip == nullptr)
        return rejectedResult("rejected.not_found", "No MIDI clip with that id.");

    const int semitones = static_cast<int>(argValue(args, "semitones"));
    auto& undoManager = edit.getUndoManager();
    undo::beginTransaction(edit, "Transpose MIDI Notes");
    int changed = 0;

    for (auto* note : clip->getSequence().getNotes())
    {
        if (note == nullptr)
            continue;

        const int pitch = juce::jlimit(0, 127, note->getNoteNumber() + semitones);

        if (pitch != note->getNoteNumber())
        {
            note->setNoteNumber(pitch, &undoManager);
            ++changed;
        }
    }

    service.getSession().getProjectController().syncAliasGroup(*clip, &undoManager);

    auto entry = appliedEntry("midi.transpose");
    setProp(entry, "clipId", clip->itemID.toString());
    setProp(entry, "semitones", semitones);

    auto readback = makeObject();
    setProp(readback, "clipId", clip->itemID.toString());
    setProp(readback, "changed", changed);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleMidiQuantize(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* clip = findMidiClipById(edit, argValue(args, "clipId").toString());

    if (clip == nullptr)
        return rejectedResult("rejected.not_found", "No MIDI clip with that id.");

    const double gridBeats = static_cast<double>(argValue(args, "gridBeats"));

    if (! std::isfinite(gridBeats) || gridBeats <= 0.0)
        return badArgsResult("gridBeats must be positive", "gridBeats");

    auto& undoManager = edit.getUndoManager();
    undo::beginTransaction(edit, "Quantize MIDI Notes");

    for (auto* note : clip->getSequence().getNotes())
    {
        if (note == nullptr)
            continue;

        const double start = note->getStartBeat().inBeats();
        const double quantized = std::round(start / gridBeats) * gridBeats;
        note->setStartAndLength(te::BeatPosition::fromBeats(std::max(0.0, quantized)),
                                note->getLengthBeats(),
                                &undoManager);
    }

    service.getSession().getProjectController().syncAliasGroup(*clip, &undoManager);

    auto entry = appliedEntry("midi.quantize");
    setProp(entry, "clipId", clip->itemID.toString());
    setProp(entry, "gridBeats", gridBeats);

    auto readback = makeObject();
    setProp(readback, "clipId", clip->itemID.toString());
    setProp(readback, "noteCount", clip->getSequence().getNumNotes());

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleMidiClean(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const auto clipId = argValue(args, "clipId").toString();
    juce::String trackId;
    auto* clip = findMidiClipById(edit, clipId, &trackId);

    if (clip == nullptr)
        return rejectedResult("rejected.not_found", "No MIDI clip with that id.");

    if ((hasArg(args, "quantizeStrength") || hasArg(args, "swing")) && ! hasArg(args, "gridBeats"))
        return badArgsResult("gridBeats is required to quantize.", "gridBeats");

    const bool hasRemoveShort = hasArg(args, "removeShorterThanMs");
    const bool hasGrid = hasArg(args, "gridBeats");
    const bool hasOverlaps = hasArg(args, "resolveOverlaps");
    const bool hasVelMin = hasArg(args, "velocityMin");
    const bool hasVelMax = hasArg(args, "velocityMax");
    const bool hasVelSmooth = hasArg(args, "velocitySmooth");
    const bool hasPitchBend = hasArg(args, "pitchBendThresholdCents");

    if (! hasRemoveShort && ! hasGrid && ! hasOverlaps && ! hasVelMin && ! hasVelMax
        && ! hasVelSmooth && ! hasPitchBend)
        return badArgsResult("Give at least one cleaning option.");

    const int velocityMin = hasVelMin ? static_cast<int>(argValue(args, "velocityMin")) : 1;
    const int velocityMax = hasVelMax ? static_cast<int>(argValue(args, "velocityMax")) : 127;

    if (velocityMin > velocityMax)
        return badArgsResult("velocityMin must not be above velocityMax.");

    struct CleanNote {
        int pitch = 60;
        double startBeat = 0.0;
        double lengthBeats = 0.0;
        int velocity = 100;
        int colour = 0;
        bool muted = false;
        double durationSeconds = 0.0;
        int originalVelocity = 100;
        bool alive = true;
    };

    std::vector<CleanNote> notes;
    auto& sequence = clip->getSequence();
    notes.reserve(static_cast<std::size_t>(sequence.getNumNotes()));

    for (auto* note : sequence.getNotes()) {
        if (note == nullptr)
            continue;

        CleanNote clean;
        clean.pitch = note->getNoteNumber();
        clean.startBeat = note->getStartBeat().inBeats();
        clean.lengthBeats = note->getLengthBeats().inBeats();
        clean.velocity = note->getVelocity();
        clean.colour = note->getColour();
        clean.muted = note->isMute();
        clean.durationSeconds = note->getEditTimeRange(*clip).getLength().inSeconds();
        clean.originalVelocity = clean.velocity;
        notes.push_back(clean);
    }

    int removedShort = 0;
    int quantized = 0;
    int trimmed = 0;
    int merged = 0;
    int overlapsRemoved = 0;
    int velocitiesChanged = 0;
    int pitchBendsRemoved = 0;
    std::vector<te::MidiControllerEvent*> droppedPitchBends;

    // 1. Short notes.
    if (hasRemoveShort) {
        const double minSeconds = static_cast<double>(argValue(args, "removeShorterThanMs")) / 1000.0;

        for (auto& note : notes) {
            if (note.durationSeconds < minSeconds) {
                note.alive = false;
                ++removedShort;
            }
        }

        notes.erase(std::remove_if(notes.begin(), notes.end(),
                                   [](const CleanNote& note) { return ! note.alive; }),
                    notes.end());
    }

    // 2. Quantize.
    if (hasGrid) {
        const double gridBeats = static_cast<double>(argValue(args, "gridBeats"));
        const double strength = hasArg(args, "quantizeStrength")
                                    ? static_cast<double>(argValue(args, "quantizeStrength"))
                                    : 1.0;
        const double swing = hasArg(args, "swing")
                                 ? static_cast<double>(argValue(args, "swing"))
                                 : 0.0;

        for (auto& note : notes) {
            const auto k = static_cast<juce::int64>(std::llround(note.startBeat / gridBeats));
            double target = static_cast<double>(k) * gridBeats;

            if ((k % 2) != 0)
                target += swing * gridBeats * 0.5;

            const double newStart = std::max(0.0, note.startBeat + strength * (target - note.startBeat));

            if (std::abs(newStart - note.startBeat) > 1e-6)
                ++quantized;

            note.startBeat = newStart;
        }
    }

    // 3. Overlaps, per pitch only.
    if (hasOverlaps) {
        const auto mode = argValue(args, "resolveOverlaps").toString();
        std::map<int, std::vector<std::size_t>> byPitch;

        for (std::size_t i = 0; i < notes.size(); ++i)
            byPitch[notes[i].pitch].push_back(i);

        for (auto& pitchGroup : byPitch) {
            auto& indices = pitchGroup.second;
            std::stable_sort(indices.begin(), indices.end(),
                             [&notes](std::size_t a, std::size_t b) {
                                 if (std::abs(notes[a].startBeat - notes[b].startBeat) > 1e-9)
                                     return notes[a].startBeat < notes[b].startBeat;
                                 if (notes[a].velocity != notes[b].velocity)
                                     return notes[a].velocity < notes[b].velocity;
                                 return a < b;
                             });

            if (mode == "merge") {
                std::size_t i = 0;

                while (i + 1 < indices.size()) {
                    auto& a = notes[indices[i]];
                    std::size_t next = i + 1;

                    while (next < indices.size()) {
                        auto& b = notes[indices[next]];

                        if (a.startBeat + a.lengthBeats > b.startBeat + 1e-6) {
                            const double aEnd = a.startBeat + a.lengthBeats;
                            const double bEnd = b.startBeat + b.lengthBeats;
                            a.lengthBeats = std::max(aEnd, bEnd) - a.startBeat;
                            a.velocity = std::max(a.velocity, b.velocity);
                            a.muted = a.muted && b.muted;
                            b.alive = false;
                            ++merged;
                            ++next;
                        } else {
                            break;
                        }
                    }

                    i = next;
                }
            } else {
                for (std::size_t i = 0; i + 1 < indices.size(); ++i) {
                    auto& a = notes[indices[i]];
                    auto& b = notes[indices[i + 1]];

                    if (! a.alive || ! b.alive)
                        continue;

                    if (a.startBeat + a.lengthBeats > b.startBeat + 1e-6) {
                        const double newLength = b.startBeat - a.startBeat;

                        if (newLength < 1.0 / 64.0) {
                            a.alive = false;
                            ++overlapsRemoved;
                        } else {
                            a.lengthBeats = newLength;
                            ++trimmed;
                        }
                    }
                }
            }
        }

        notes.erase(std::remove_if(notes.begin(), notes.end(),
                                   [](const CleanNote& note) { return ! note.alive; }),
                    notes.end());
    }

    // 4. Velocity range.
    if (hasVelMin || hasVelMax)
        for (auto& note : notes)
            note.velocity = juce::jlimit(velocityMin, velocityMax, note.velocity);

    // 5. Velocity smoothing.
    if (hasVelSmooth && ! notes.empty()) {
        const double smooth = static_cast<double>(argValue(args, "velocitySmooth"));
        double sum = 0.0;

        for (const auto& note : notes)
            sum += static_cast<double>(note.velocity);

        const double mean = sum / static_cast<double>(notes.size());

        for (auto& note : notes) {
            const auto smoothed = static_cast<int>(
                std::llround(static_cast<double>(note.velocity)
                             + smooth * (mean - static_cast<double>(note.velocity))));
            note.velocity = juce::jlimit(1, 127, smoothed);
        }
    }

    for (const auto& note : notes)
        if (note.velocity != note.originalVelocity)
            ++velocitiesChanged;

    // 6. Pitch bends.
    if (hasPitchBend) {
        const double threshold = static_cast<double>(argValue(args, "pitchBendThresholdCents"))
                                 / 200.0 * 8191.0;
        std::vector<te::MidiControllerEvent*> pitchEvents;

        for (auto* controller : sequence.getControllerEvents())
            if (controller != nullptr
                && controller->getType() == te::MidiControllerEvent::pitchWheelType)
                pitchEvents.push_back(controller);

        std::stable_sort(pitchEvents.begin(), pitchEvents.end(),
                         [](const te::MidiControllerEvent* a, const te::MidiControllerEvent* b) {
                             return a->getBeatPosition().inBeats() < b->getBeatPosition().inBeats();
                         });

        int lastKept = 8192;

        for (auto* controller : pitchEvents) {
            const int value = controller->getControllerValue();

            if (std::abs(value - lastKept) > threshold
                || (value == 8192 && lastKept != 8192)) {
                lastKept = value;
            } else {
                droppedPitchBends.push_back(controller);
                ++pitchBendsRemoved;
            }
        }
    }

    const bool notesChanged = removedShort > 0 || quantized > 0 || trimmed > 0 || merged > 0
                              || overlapsRemoved > 0 || velocitiesChanged > 0;

    if (! notesChanged && pitchBendsRemoved == 0)
        return rejectedResult("rejected.no_op", "Nothing to clean.");

    auto& undoManager = edit.getUndoManager();
    undo::beginTransaction(edit, "Clean MIDI Notes");

    if (! droppedPitchBends.empty()) {
        auto& currentSequence = clip->getSequence();

        for (auto* controller : droppedPitchBends)
            currentSequence.removeControllerEvent(*controller, &undoManager);
    }

    if (notesChanged) {
        std::vector<MidiBatchNote> batchNotes;
        batchNotes.reserve(notes.size());

        for (const auto& note : notes) {
            MidiBatchNote batchNote;
            batchNote.pitch = note.pitch;
            batchNote.startBeat = note.startBeat;
            batchNote.lengthBeats = note.lengthBeats;
            batchNote.velocity = note.velocity;
            batchNote.colour = note.colour;
            batchNote.muted = note.muted;
            batchNotes.push_back(batchNote);
        }

        MidiBatchWriteOptions options;
        options.replaceNotes = true;
        options.replaceControllers = false;
        options.keepSysex = true;
        writeMidiBatchToClip(*clip, batchNotes, {}, options, &undoManager);
    }

    session.getProjectController().syncAliasGroup(*clip, &undoManager);

    auto entry = appliedEntry("midi.clean");
    setProp(entry, "clipId", clipId);
    setProp(entry, "removedShort", removedShort);
    setProp(entry, "quantized", quantized);
    setProp(entry, "trimmed", trimmed);
    setProp(entry, "merged", merged);
    setProp(entry, "overlapsRemoved", overlapsRemoved);
    setProp(entry, "velocitiesChanged", velocitiesChanged);
    setProp(entry, "pitchBendsRemoved", pitchBendsRemoved);

    auto readback = makeObject();
    setProp(readback, "clipId", clipId);
    setProp(readback, "trackId", trackId);
    setProp(readback, "noteCount", clip->getSequence().getNumNotes());
    setProp(readback, "removedShort", removedShort);
    setProp(readback, "quantized", quantized);
    setProp(readback, "trimmed", trimmed);
    setProp(readback, "merged", merged);
    setProp(readback, "overlapsRemoved", overlapsRemoved);
    setProp(readback, "velocitiesChanged", velocitiesChanged);
    setProp(readback, "pitchBendsRemoved", pitchBendsRemoved);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleTempoAdd(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();

    if (! hasArg(args, "at") && ! hasArg(args, "beat"))
        return badArgsResult("at is required", "at");

    double beat = 0.0;
    juce::String positionError;

    if (! resolveBeatPosition(edit,
                              hasArg(args, "at") ? argValue(args, "at")
                                                 : [&] {
                                                       auto position = makeObject();
                                                       setProp(position, "beat", argValue(args, "beat"));
                                                       return position;
                                                   }(),
                              beat,
                              &positionError))
        return badArgsResult(positionError, "at");

    const double bpm = static_cast<double>(argValue(args, "bpm"));

    if (! TempoMapController::isValidBpm(bpm))
        return badArgsResult("bpm must be within 20 and 300", "bpm");

    TempoMapController tempoMap(edit);
    const auto result = tempoMap.setTempoAtBeat(beat, bpm,
                                                hasArg(args, "curve")
                                                    ? std::optional<float>(static_cast<float>(argValue(args, "curve")))
                                                    : std::nullopt);

    if (! result.ok)
        return controllerRejection("rejected.bad_args", result.message);

    auto readback = makeObject();
    setProp(readback, "startBeat", beat);
    setProp(readback, "bpm", tempoMap.getBpmAtBeat(beat));
    setProp(readback, "merged", result.merged);

    CommandResult commandResult;
    commandResult.status = "applied_verified";
    commandResult.applied.add(appliedEntry("tempo.add"));
    commandResult.readback = readback;
    return commandResult;
}

CommandResult handleTempoSet(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    TempoMapController tempoMap(edit);
    int index = hasArg(args, "index") ? static_cast<int>(argValue(args, "index")) : -1;
    double beat = 0.0;

    // Only a bpm: set the song's first tempo, the one a "set the tempo to 96" means.
    if (index < 0 && ! hasArg(args, "at") && ! hasArg(args, "beat"))
        index = 0;

    if (index < 0)
    {
        juce::String positionError;
        const auto position = hasArg(args, "at")
                                  ? argValue(args, "at")
                                  : [&] {
                                        auto value = makeObject();
                                        setProp(value, "beat", argValue(args, "beat"));
                                        return value;
                                    }();

        if (! resolveBeatPosition(edit, position, beat, &positionError))
            return badArgsResult(positionError, "at");

        index = tempoMap.findTempoIndexAtBeat(beat);
    }

    const double bpm = static_cast<double>(argValue(args, "bpm"));

    if (! TempoMapController::isValidBpm(bpm))
        return badArgsResult("bpm must be within 20 and 300", "bpm");

    const auto result = tempoMap.setTempoAtIndex(index, bpm,
                                                  hasArg(args, "curve")
                                                      ? std::optional<float>(static_cast<float>(argValue(args, "curve")))
                                                      : std::nullopt);

    if (! result.ok)
        return controllerRejection("rejected.bad_args", result.message);

    const auto points = tempoMap.getTempoPoints();

    if (index >= 0 && index < static_cast<int>(points.size()))
        beat = points[static_cast<std::size_t>(index)].startBeat;

    auto readback = makeObject();
    setProp(readback, "index", index);
    setProp(readback, "startBeat", beat);
    setProp(readback, "bpm", tempoMap.getBpmAtBeat(beat));

    CommandResult commandResult;
    commandResult.status = "applied_verified";
    commandResult.applied.add(appliedEntry("tempo.set"));
    commandResult.readback = readback;
    return commandResult;
}

CommandResult handleTempoRemove(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    TempoMapController tempoMap(edit);
    int index = hasArg(args, "index") ? static_cast<int>(argValue(args, "index")) : -1;

    if (index < 0)
    {
        double beat = 0.0;
        juce::String positionError;
        const auto position = hasArg(args, "at")
                                  ? argValue(args, "at")
                                  : [&] {
                                        auto value = makeObject();
                                        setProp(value, "beat", argValue(args, "beat"));
                                        return value;
                                    }();

        if (! resolveBeatPosition(edit, position, beat, &positionError))
            return badArgsResult(positionError, "at");

        index = tempoMap.findTempoIndexAtBeat(beat);
    }

    const auto result = tempoMap.removeTempoPoint(index);

    if (! result.ok)
        return controllerRejection("rejected.bad_args", result.message);

    auto readback = makeObject();
    setProp(readback, "index", result.pointIndex);
    setProp(readback, "remaining", tempoMap.getNumTempoPoints());

    CommandResult commandResult;
    commandResult.status = "applied_verified";
    commandResult.applied.add(appliedEntry("tempo.remove"));
    commandResult.readback = readback;
    return commandResult;
}

CommandResult handleTempoSignatureAdd(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    double beat = 0.0;
    juce::String positionError;

    if (! resolveBeatPosition(edit,
                              hasArg(args, "at") ? argValue(args, "at")
                                                 : [&] {
                                                       auto position = makeObject();
                                                       setProp(position, "bar", argValue(args, "bar"));
                                                       return position;
                                                   }(),
                              beat,
                              &positionError))
        return badArgsResult(positionError, "at");

    const int numerator = static_cast<int>(argValue(args, "numerator"));
    const int denominator = static_cast<int>(argValue(args, "denominator"));

    if (! TempoMapController::isValidNumerator(numerator))
        return badArgsResult("numerator must be within 1 and 32", "numerator");

    if (! TempoMapController::isValidDenominator(denominator))
        return badArgsResult("denominator must be 1, 2, 4, 8, 16 or 32", "denominator");

    TempoMapController tempoMap(edit);
    const auto result = tempoMap.setSignatureAtBeat(beat, numerator, denominator);

    if (! result.ok)
        return controllerRejection("rejected.bad_args", result.message);

    auto readback = makeObject();
    setProp(readback, "startBeat", beat);
    setProp(readback, "numerator", numerator);
    setProp(readback, "denominator", denominator);
    setProp(readback, "merged", result.merged);

    CommandResult commandResult;
    commandResult.status = "applied_verified";
    commandResult.applied.add(appliedEntry("tempo.signatureAdd"));
    commandResult.readback = readback;
    return commandResult;
}

CommandResult handleCycleSet(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    double startBeat = 0.0;
    double endBeat = 0.0;
    juce::String positionError;

    if (! resolveBeatPosition(edit, argValue(args, "start"), startBeat, &positionError))
        return badArgsResult(positionError, "start");

    if (! resolveBeatPosition(edit, argValue(args, "end"), endBeat, &positionError))
        return badArgsResult(positionError, "end");

    std::optional<bool> enabled;

    if (hasArg(args, "enabled"))
        enabled = static_cast<bool>(argValue(args, "enabled"));

    const auto result = CycleController::setRange(edit, &session.getSessionSafety(),
                                                  startBeat, endBeat, enabled);

    if (! result.ok)
        return controllerRejection("rejected.bad_args", result.message);

    auto readback = makeObject();
    setProp(readback, "startBeat", result.startBeat);
    setProp(readback, "endBeat", result.endBeat);
    setProp(readback, "enabled", result.enabled);

    CommandResult commandResult;
    commandResult.status = "applied";
    commandResult.applied.add(appliedEntry("cycle.set"));
    commandResult.readback = readback;
    return commandResult;
}

CommandResult handleCycleToggle(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const bool enabled = hasArg(args, "enabled")
                             ? static_cast<bool>(argValue(args, "enabled"))
                             : ! session.isCycleEnabled();

    if (! session.setCycleEnabled(enabled))
        return rejectedResult("rejected.busy", "Stop recording first.");

    const auto loop = edit.getTransport().getLoopRange();

    auto readback = makeObject();
    setProp(readback, "enabled", session.isCycleEnabled());
    setProp(readback, "startBeat", edit.tempoSequence.toBeats(loop.getStart()).inBeats());
    setProp(readback, "endBeat", edit.tempoSequence.toBeats(loop.getEnd()).inBeats());

    CommandResult result;
    result.status = "applied";
    result.applied.add(appliedEntry("cycle.toggle"));
    result.readback = readback;
    return result;
}

CommandResult handlePunchGet(CommandService& service, const juce::var&)
{
    auto& edit = service.getSession().getEdit();
    const auto settings = PunchController::getSettings(edit);

    auto readback = makeObject();
    setProp(readback, "enabled", settings.enabled);
    setProp(readback, "startBeat", settings.startBeat);
    setProp(readback, "endBeat", settings.endBeat);
    setProp(readback, "allowQuickPunchIn", settings.allowQuickPunchIn);

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handlePunchSetAllowQuickPunchIn(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const bool enabled = hasArg(args, "enabled")
                             ? static_cast<bool>(argValue(args, "enabled"))
                             : ! PunchController::getAllowQuickPunchIn(edit);

    PunchController::setAllowQuickPunchIn(edit, &session.getSessionSafety(), enabled);
    session.notifySessionMutated();

    auto readback = makeObject();
    setProp(readback, "allowQuickPunchIn", PunchController::getAllowQuickPunchIn(edit));

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("punch.setAllowQuickPunchIn"));
    result.readback = readback;
    return result;
}

CommandResult handleMarkerRename(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    return markerResultToCommand(MarkerController::rename(edit,
                                                           static_cast<int>(argValue(args, "markerId")),
                                                           argValue(args, "name").toString()),
                                 "marker.rename");
}

CommandResult handleMarkerSetColor(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    const auto argb = static_cast<juce::uint32>(static_cast<juce::int64>(argValue(args, "argb")));
    return markerResultToCommand(MarkerController::setColor(edit,
                                                             static_cast<int>(argValue(args, "markerId")),
                                                             argb),
                                 "marker.setColor");
}

CommandResult handleMarkerSetNotes(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    return markerResultToCommand(MarkerController::setNotes(edit,
                                                             static_cast<int>(argValue(args, "markerId")),
                                                             argValue(args, "text").toString()),
                                 "marker.setNotes");
}

CommandResult handleMarkerGotoNumber(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    const auto result = MarkerController::gotoByNumber(edit,
                                                       static_cast<int>(argValue(args, "number")));

    if (! result.ok)
        return rejectedResult("rejected.not_found", result.message);

    auto readback = makeObject();
    setProp(readback, "markerId", result.markerId);
    setProp(readback, "positionBeat", currentPlayheadBeat(edit));

    CommandResult commandResult;
    commandResult.status = "applied";
    commandResult.applied.add(appliedEntry("marker.gotoByNumber"));
    commandResult.readback = readback;
    return commandResult;
}

CommandResult handleMarkerSetLaneVisible(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    const auto result = MarkerController::setLaneVisible(edit,
                                                         static_cast<bool>(argValue(args, "visible")));

    if (! result.ok)
        return controllerRejection("rejected.bad_args", result.message);

    auto readback = makeObject();
    setProp(readback, "visible", MarkerController::isLaneVisible(edit));

    CommandResult commandResult;
    commandResult.status = "applied_verified";
    commandResult.applied.add(appliedEntry("marker.setLaneVisible"));
    commandResult.readback = readback;
    return commandResult;
}

CommandResult handleMarkerMove(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    double beat = 0.0;
    juce::String positionError;

    if (hasArg(args, "start"))
    {
        if (! resolveBeatPosition(edit, argValue(args, "start"), beat, &positionError))
            return badArgsResult(positionError, "start");
    }
    else
    {
        beat = static_cast<double>(argValue(args, "startBeat"));
    }

    if (! std::isfinite(beat))
        return badArgsResult("startBeat must be a finite number", "startBeat");

    return markerResultToCommand(MarkerController::move(edit,
                                                         static_cast<int>(argValue(args, "markerId")),
                                                         beat),
                                 "marker.move");
}

CommandResult handleMarkerResize(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    const double lengthBeats = static_cast<double>(argValue(args, "lengthBeats"));

    if (! std::isfinite(lengthBeats))
        return badArgsResult("lengthBeats must be a finite number", "lengthBeats");

    const int markerId = static_cast<int>(argValue(args, "markerId"));
    auto result = markerResultToCommand(MarkerController::resize(edit, markerId, lengthBeats), "marker.resize");

    // An edge between two sections goes to a bar line, so the length can differ from what was asked.
    for (const auto& marker : MarkerController::getMarkers(edit))
        if (marker.markerId == markerId && result.readback.isObject())
            setProp(result.readback, "lengthBeats", marker.lengthBeats);

    return result;
}

CommandResult handleMarkerRemove(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    return markerResultToCommand(MarkerController::remove(edit,
                                                           static_cast<int>(argValue(args, "markerId"))),
                                 "marker.remove");
}

CommandResult handleMarkerGoto(CommandService& service, const juce::var& args, bool forward)
{
    auto& edit = service.getSession().getEdit();
    const double playheadBeat = currentPlayheadBeat(edit);
    const double fromBeat = hasArg(args, "fromBeat")
                                ? static_cast<double>(argValue(args, "fromBeat"))
                                : playheadBeat;
    const auto result = forward ? MarkerController::gotoNext(edit, fromBeat)
                                : MarkerController::gotoPrevious(edit, fromBeat);

    if (! result.ok)
        return rejectedResult("rejected.not_found", result.message);

    auto readback = makeObject();
    setProp(readback, "markerId", result.markerId);
    setProp(readback, "positionBeat", currentPlayheadBeat(edit));

    CommandResult commandResult;
    commandResult.status = "applied";
    commandResult.applied.add(appliedEntry(forward ? "marker.gotoNext" : "marker.gotoPrevious"));
    commandResult.readback = readback;
    return commandResult;
}

CommandResult handleMarkerCycleTo(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const auto result = MarkerController::cycleToMarker(edit,
                                                         &session.getSessionSafety(),
                                                         static_cast<int>(argValue(args, "markerId")));

    if (! result.ok)
        return controllerRejection("rejected.bad_args", result.message);

    auto readback = MarkerController::toJson(edit);
    juce::ignoreUnused(readback);

    auto cycleReadback = makeObject();
    setProp(cycleReadback, "markerId", result.markerId);
    setProp(cycleReadback, "startBeat", result.startBeat);
    setProp(cycleReadback, "enabled", session.isCycleEnabled());

    CommandResult commandResult;
    commandResult.status = "applied_verified";
    commandResult.applied.add(appliedEntry("marker.cycleToMarker"));
    commandResult.readback = cycleReadback;
    return commandResult;
}

CommandResult handleMarkerList(CommandService& service, const juce::var&)
{
    auto& edit = service.getSession().getEdit();
    const auto json = MarkerController::toJson(edit);

    auto readback = makeObject();
    setProp(readback, "markerTrackPresent", argValue(json, "markerTrackPresent"));
    setProp(readback, "count", argValue(json, "count"));
    setProp(readback, "markers", argValue(json, "markers"));

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

//==============================================================================
// Chord track commands.
//==============================================================================

CommandResult handleChordAdd(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    double beat = 0.0;
    juce::String positionError;

    if (! resolveBeatPosition(edit,
                              hasArg(args, "start") ? argValue(args, "start")
                                                    : [&] {
                                                          auto position = makeObject();
                                                          setProp(position, "bar", argValue(args, "bar"));
                                                          return position;
                                                      }(),
                              beat,
                              &positionError))
        return badArgsResult(positionError, "start");

    const auto name = argValue(args, "name").toString().trim();

    if (name.isEmpty())
        return badArgsResult("name is required", "name");

    const double lengthBeats = hasArg(args, "lengthBeats")
                                   ? static_cast<double>(argValue(args, "lengthBeats"))
                                   : static_cast<double>(beatsPerBarAtBeat(edit, beat));

    auto* chord = ChordController::addChord(edit, name, beat, lengthBeats);

    if (chord == nullptr)
        return badArgsResult("the engine could not add the chord", "name");

    // A chord in a lane that is hidden looks like nothing happened.
    MarkerController::setGlobalTracksVisible(edit, true);

    const auto chordId = chord->itemID.toString();

    auto entry = appliedEntry("chord.add");
    setProp(entry, "chordId", chordId);

    auto readback = makeObject();
    setProp(readback, "chordId", chordId);
    setProp(readback, "name", name);
    setProp(readback, "startBeat", beat);
    setProp(readback, "lengthBeats", lengthBeats);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handleChordWrite(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    const auto text = argValue(args, "chords").toString();
    const auto line = ChordLine::read(text);

    if (! line.has_value())
        return badArgsResult("chords must be chord names, such as \"Am Dm7 F G\" or \"C | Am F | G\"", "chords");

    const int bar = juce::jmax(1, static_cast<int>(argValue(args, "bar")));
    const auto whole = line->filling(static_cast<int>(argValue(args, "bars")));

    if (! whole.write(edit, bar, "Write Chords"))
        return badArgsResult("the engine could not add the chords", "chords");

    // Chords in a lane that is hidden look like nothing happened.
    MarkerController::setGlobalTracksVisible(edit, true);

    auto readback = makeObject();
    setProp(readback, "chords", whole.toText());
    setProp(readback, "firstBar", bar);
    setProp(readback, "lastBar", bar + whole.getNumBars() - 1);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("chord.write"));
    result.readback = readback;
    return result;
}

CommandResult handleChordRepeat(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    const auto& sequence = edit.tempoSequence;
    const auto barStart = [&](const char* name, int after) {
        return tempoGrid::beatForBarNumber(sequence, static_cast<int>(argValue(args, name)) + after);
    };
    const double start = barStart("fromBar", 0), end = barStart("toBar", 1), at = barStart("atBar", 0), until = barStart("untilBar", 1);

    if (end <= start || until <= at)
        return badArgsResult("toBar must not come before fromBar, nor untilBar before atBar", "toBar");
    if (! ChordController::repeatChords(edit, start, end, at, until))
        return badArgsResult("there are no chords in those bars", "fromBar");

    MarkerController::setGlobalTracksVisible(edit, true);

    auto readback = makeObject();
    setProp(readback, "firstBar", argValue(args, "atBar"));
    setProp(readback, "lastBar", argValue(args, "untilBar"));

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("chord.repeat"));
    result.readback = readback;
    return result;
}

CommandResult handleChordSet(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    const auto chordId = hasArg(args, "chordId") ? argValue(args, "chordId").toString()
                                                 : argValue(args, "clipId").toString();
    const auto id = te::EditItemID::fromString(chordId);

    if (id.isInvalid())
        return rejectedResult("rejected.not_found", "No chord with that id.");

    const double length = hasArg(args, "lengthBeats")
                              ? static_cast<double>(argValue(args, "lengthBeats"))
                              : -1.0;

    if (! ChordController::setChord(edit, id, argValue(args, "name").toString(), length))
        return rejectedResult("rejected.not_found", "No chord with that id.");

    auto readback = makeObject();
    setProp(readback, "chordId", chordId);
    setProp(readback, "name", argValue(args, "name").toString());

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("chord.set"));
    result.readback = readback;
    return result;
}

CommandResult handleChordRemove(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    const auto chordId = hasArg(args, "chordId") ? argValue(args, "chordId").toString()
                                                 : argValue(args, "clipId").toString();
    const auto id = te::EditItemID::fromString(chordId);

    if (id.isInvalid())
        return rejectedResult("rejected.not_found", "No chord with that id.");

    if (! ChordController::removeChord(edit, id))
        return rejectedResult("rejected.not_found", "No chord with that id.");

    auto readback = makeObject();
    setProp(readback, "chordId", chordId);
    setProp(readback, "removed", true);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("chord.remove"));
    result.readback = readback;
    return result;
}

CommandResult handleChordList(CommandService& service, const juce::var&)
{
    auto& edit = service.getSession().getEdit();
    const auto json = ChordController::toJson(edit);

    auto readback = makeObject();
    setProp(readback, "hasChordTrack", argValue(json, "hasChordTrack"));
    setProp(readback, "chords", argValue(json, "chords"));

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

juce::var builtInCatalogEntry(const juce::String& name,
                              const juce::String& xmlTypeName,
                              const juce::String& category,
                              const juce::String& kind)
{
    auto entry = makeObject();
    setProp(entry, "id", "builtin:" + xmlTypeName);
    setProp(entry, "name", name);
    setProp(entry, "type", "builtin");
    setProp(entry, "xmlTypeName", xmlTypeName);
    setProp(entry, "category", category);
    setProp(entry, "kind", kind);
    return entry;
}

CommandResult handlePluginListCatalog(CommandService& service, const juce::var&)
{
    auto& session = service.getSession();
    auto& host = session.getPluginHostManager();

    auto builtIns = makeArray();

    for (const auto& effect : effectPickerCatalog())
        addToArray(builtIns, builtInCatalogEntry(effect.displayName, effect.xmlTypeName,
                                                 effect.category, "effect"));

    addToArray(builtIns, builtInCatalogEntry("Kantus Synth", StarterInstrumentPlugin::xmlTypeName,
                                             "Kantus", "instrument"));
    addToArray(builtIns, builtInCatalogEntry("Quick Sampler", QuickSamplerPlugin::xmlTypeName,
                                             "Kantus", "instrument"));

    auto vst3 = makeArray();

    auto addDescriptions = [&vst3](const juce::Array<juce::PluginDescription>& descriptions,
                                   const juce::String& kind) {
        for (const auto& description : descriptions)
        {
            auto entry = makeObject();
            setProp(entry, "id", description.createIdentifierString());
            setProp(entry, "name", description.name);
            setProp(entry, "manufacturer", description.manufacturerName);
            setProp(entry, "type", "vst3");
            setProp(entry, "kind", kind);
            setProp(entry, "uniqueId", static_cast<juce::int64>(description.uniqueId));
            setProp(entry, "fileOrIdentifier", description.fileOrIdentifier);
            addToArray(vst3, entry);
        }
    };

    addDescriptions(host.getAvailableInstruments(), "instrument");
    addDescriptions(host.getAvailableEffects(), "effect");

    auto readback = makeObject();
    setProp(readback, "builtIns", builtIns);
    setProp(readback, "vst3", vst3);
    setProp(readback, "builtInCount", builtIns.getArray() != nullptr ? builtIns.getArray()->size() : 0);
    setProp(readback, "vst3Count", vst3.getArray() != nullptr ? vst3.getArray()->size() : 0);

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handlePluginInsert(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    auto& host = session.getPluginHostManager();

    auto* targetTrack = findTrackById(edit, argValue(args, "trackId").toString());
    auto* audioTrack = dynamic_cast<te::AudioTrack*>(targetTrack);
    auto* folderTrack = dynamic_cast<te::FolderTrack*>(targetTrack);

    if (targetTrack == nullptr || (audioTrack == nullptr && (folderTrack == nullptr || ! folderTrack->isSubmixFolder())))
        return rejectedResult("rejected.not_found", "No track or summing stack with that id.");

    const auto type = argValue(args, "type").toString();
    const int insertIndex = hasArg(args, "insertIndex")
                                ? static_cast<int>(argValue(args, "insertIndex"))
                                : -1;
    te::Plugin::Ptr installed;

    if (type == "builtin")
    {
        const auto xmlTypeName = hasArg(args, "xmlTypeName")
                                     ? argValue(args, "xmlTypeName").toString()
                                     : argValue(args, "id").toString().fromFirstOccurrenceOf("builtin:", false, false);

        if (xmlTypeName.isEmpty())
            return badArgsResult("xmlTypeName is required", "xmlTypeName");

        installed = audioTrack != nullptr
                        ? host.insertBuiltInOnTrack(*audioTrack, xmlTypeName, insertIndex)
                        : host.insertBuiltInOnTrack(*folderTrack, xmlTypeName, insertIndex);
    }
    else if (type == "vst3")
    {
        const auto wantedId = argValue(args, "id").toString();
        const auto wantedName = argValue(args, "name").toString();
        const auto wantedUniqueId = hasArg(args, "uniqueId")
                                        ? static_cast<juce::int64>(argValue(args, "uniqueId"))
                                        : 0;
        juce::PluginDescription description;
        bool found = false;

        auto search = [&](const juce::Array<juce::PluginDescription>& descriptions) {
            for (const auto& candidate : descriptions)
            {
                if ((wantedId.isNotEmpty() && candidate.createIdentifierString() == wantedId)
                    || (wantedUniqueId != 0 && static_cast<juce::int64>(candidate.uniqueId) == wantedUniqueId)
                    || (wantedName.isNotEmpty() && candidate.name == wantedName))
                {
                    description = candidate;
                    found = true;
                    break;
                }
            }
        };

        search(host.getAvailableInstruments());

        if (! found)
            search(host.getAvailableEffects());

        if (! found)
            return rejectedResult("rejected.not_found", "No installed VST3 matches that id or name.");

        installed = audioTrack != nullptr
                        ? host.insertVst3OnTrack(*audioTrack, description, insertIndex)
                        : host.insertVst3OnTrack(*folderTrack, description, insertIndex);
    }
    else
    {
        return badArgsResult("type must be builtin or vst3", "type");
    }

    if (installed == nullptr)
        return badArgsResult("the engine could not insert the plugin", "type");

    auto entry = appliedEntry("plugin.insert");
    setProp(entry, "pluginId", installed->itemID.toString());

    auto& pluginList = audioTrack != nullptr ? audioTrack->pluginList : folderTrack->pluginList;
    auto readback = makeObject();
    setProp(readback, "pluginId", installed->itemID.toString());
    setProp(readback, "trackId", targetTrack->itemID.toString());
    setProp(readback, "name", installed->getDisplayName());
    setProp(readback, "type", installed->getPluginType());
    setProp(readback, "slotIndex", pluginList.indexOf(installed.get()));

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

CommandResult handlePluginListParams(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* plugin = findPluginById(edit, argValue(args, "pluginId").toString());

    if (plugin == nullptr)
        return rejectedResult("rejected.not_found", "No plugin with that id.");

    auto parameters = makeArray();
    const auto list = plugin->getAutomatableParameters();

    for (int i = 0; i < list.size(); ++i)
    {
        auto* parameter = list[i];

        if (parameter == nullptr)
            continue;

        auto entry = makeObject();
        setProp(entry, "id", parameter->paramID);
        setProp(entry, "name", parameter->getParameterName());
        setProp(entry, "label", parameter->getLabel());
        setProp(entry, "value", static_cast<double>(parameter->getCurrentValue()));
        setProp(entry, "normalised", static_cast<double>(parameter->getCurrentNormalisedValue()));
        setProp(entry, "displayText", parameter->getCurrentValueAsString());
        setProp(entry, "minimum", static_cast<double>(parameter->getValueRange().getStart()));
        setProp(entry, "maximum", static_cast<double>(parameter->getValueRange().getEnd()));
        setProp(entry, "numSteps", parameter->getNumberOfStates());
        setProp(entry, "isDiscrete", parameter->isDiscrete());

        if (const auto defaultValue = parameter->getDefaultValue())
            setProp(entry, "defaultValue", static_cast<double>(*defaultValue));

        addToArray(parameters, entry);
    }

    auto readback = makeObject();
    setProp(readback, "pluginId", plugin->itemID.toString());
    setProp(readback, "name", plugin->getDisplayName());
    setProp(readback, "parameters", parameters);

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

te::AutomatableParameter* findPluginParameter(te::Plugin& plugin, const juce::String& id)
{
    return findParameterInPlugin(plugin, id);
}

CommandResult handlePluginSetParams(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* plugin = findPluginById(edit, argValue(args, "pluginId").toString());

    if (plugin == nullptr)
        return rejectedResult("rejected.not_found", "No plugin with that id.");

    auto* params = argValue(args, "params").getArray();

    if (params == nullptr || params->isEmpty())
        return badArgsResult("params must contain at least one entry", "params");

    // Validate every item before any transaction opens, so a bad list changes nothing.
    std::vector<SetPluginParametersAction::Change> changes;

    for (const auto& item : *params)
    {
        auto* object = item.getDynamicObject();

        if (object == nullptr)
            return badArgsResult("each parameter must be an object", "params");

        const auto id = object->getProperty("id").toString();
        auto* parameter = findPluginParameter(*plugin, id);

        if (parameter == nullptr)
            return badArgsResult("unknown parameter '" + id + "'", "params.id");

        SetPluginParametersAction::Change change;
        change.pluginId = plugin->itemID;
        change.parameterId = parameter->paramID.isNotEmpty() ? parameter->paramID : id;
        change.oldNormalised = parameter->getCurrentNormalisedValue();

        if (object->hasProperty("normalised"))
            change.newNormalised = static_cast<float>(object->getProperty("normalised"));
        else if (object->hasProperty("value"))
            change.newNormalised = parameter->valueRange.convertTo0to1(
                static_cast<float>(object->getProperty("value")));
        else
            return badArgsResult("value or normalised is required", "params.value");

        change.newNormalised = juce::jlimit(0.0f, 1.0f, change.newNormalised);
        changes.push_back(change);
    }

    undo::beginTransaction(edit, "Set Plugin Parameters");
    edit.getUndoManager().perform(new SetPluginParametersAction(edit, std::move(changes)));
    auto appliedParams = makeArray();

    for (const auto& item : *params)
    {
        auto* object = item.getDynamicObject();

        if (object == nullptr)
            continue;

        auto* parameter = findPluginParameter(*plugin, object->getProperty("id").toString());

        if (parameter == nullptr)
            continue;

        auto entry = makeObject();
        setProp(entry, "id", parameter->paramID);
        setProp(entry, "value", static_cast<double>(parameter->getCurrentValue()));
        setProp(entry, "displayText", parameter->getCurrentValueAsString());
        addToArray(appliedParams, entry);
    }

    auto readback = makeObject();
    setProp(readback, "pluginId", plugin->itemID.toString());
    setProp(readback, "values", appliedParams);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("plugin.setParams"));
    result.readback = readback;
    return result;
}

CommandResult handlePluginBypass(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* plugin = findPluginById(edit, argValue(args, "pluginId").toString());

    if (plugin == nullptr)
        return rejectedResult("rejected.not_found", "No plugin with that id.");

    const bool enabled = static_cast<bool>(argValue(args, "enabled"));
    undo::beginTransaction(edit, enabled ? "Enable Plugin" : "Bypass Plugin");
    plugin->setEnabled(enabled);

    auto readback = makeObject();
    setProp(readback, "pluginId", plugin->itemID.toString());
    setProp(readback, "enabled", plugin->isEnabled());
    setProp(readback, "bypassed", ! plugin->isEnabled());

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("plugin.bypass"));
    result.readback = readback;
    return result;
}

CommandResult handlePluginRemove(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    auto* plugin = findPluginById(edit, argValue(args, "pluginId").toString());

    if (plugin == nullptr)
        return rejectedResult("rejected.not_found", "No plugin with that id.");

    if (const auto why = partOfTheTrack(*plugin); why.isNotEmpty())
        return rejectedResult("rejected.unsafe", why);

    const auto pluginId = plugin->itemID.toString();
    const auto name = plugin->getDisplayName();
    undo::beginTransaction(edit, "Remove Plugin");

    // Drop a key bus and its send while the plugin still exists, inside the remove
    // transaction, so undo restores the plugin and its key assignment together
    // (plan 22 item 2H-M02).
    PluginHostManager::cleanupSidechainForDeletedPlugin(edit, *plugin);
    plugin->deleteFromParent();

    auto readback = makeObject();
    setProp(readback, "pluginId", pluginId);
    setProp(readback, "name", name);
    setProp(readback, "removed", findPluginById(edit, pluginId) == nullptr);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("plugin.remove"));
    result.readback = readback;
    return result;
}

CommandResult handlePluginListPresets(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto* plugin = findPluginById(session.getEdit(), argValue(args, "pluginId").toString());

    if (plugin == nullptr)
        return rejectedResult("rejected.not_found", "No plugin with that id.");

    const int limit = hasArg(args, "limit") ? static_cast<int>(argValue(args, "limit")) : 50;
    const int offset = hasArg(args, "offset") ? static_cast<int>(argValue(args, "offset")) : 0;

    if (limit < 1 || limit > 200)
        return badArgsResult("limit must be between 1 and 200", "limit");

    if (offset < 0)
        return badArgsResult("offset must be zero or more", "offset");

    const auto listing = session.getPluginHostManager().listPresetsForPlugin(*plugin,
                                                                            argValue(args, "query").toString(),
                                                                            argValue(args, "category").toString(),
                                                                            limit,
                                                                            offset);
    auto presets = makeArray();

    for (const auto& entry : listing.entries)
    {
        auto item = makeObject();
        setProp(item, "presetId", entry.presetId);
        setProp(item, "name", entry.name);
        setProp(item, "category", entry.category);
        setProp(item, "bank", entry.bank);
        setProp(item, "source", entry.source);
        setProp(item, "format", entry.format);
        setProp(item, "loadable", entry.loadable);
        addToArray(presets, item);
    }

    auto readback = makeObject();
    setProp(readback, "pluginId", plugin->itemID.toString());
    setProp(readback, "presets", presets);
    setProp(readback, "totalCount", listing.totalCount);
    setProp(readback, "offset", offset);
    setProp(readback, "limit", limit);

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handlePluginLoadPreset(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto* plugin = findPluginById(session.getEdit(), argValue(args, "pluginId").toString());

    if (plugin == nullptr)
        return rejectedResult("rejected.not_found", "No plugin with that id.");

    const auto presetId = argValue(args, "presetId").toString().trim();
    auto& host = session.getPluginHostManager();
    const auto entry = host.findPresetForPlugin(*plugin, presetId);

    if (! entry)
        return rejectedResult("rejected.not_found", "No preset with that id.");

    // rejected.unsupported does not exist in this service, so a preset that only the plugin's own
    // browser can open is refused as bad_args with the reason in the message.
    if (! entry->loadable)
        return badArgsResult("This preset opens only in the plugin's own browser.", "presetId");

    juce::String error;

    if (! host.loadPresetOnPlugin(*plugin, presetId, &error))
        return rejectedResult("rejected.bad_args", error.isNotEmpty() ? error : juce::String("The preset could not be loaded."));

    auto readback = makeObject();
    setProp(readback, "pluginId", plugin->itemID.toString());
    setProp(readback, "presetId", entry->presetId);
    setProp(readback, "name", entry->name);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("plugin.loadPreset"));
    result.readback = readback;
    return result;
}

/** One parsed library for the library commands. A throwaway instance re-parsed every
    .kpatch file on each call; refresh() only rescans when a patches folder changed. */
PatchLibrary& commandPatchLibrary()
{
    static PatchLibrary library;
    library.refresh();
    return library;
}

CommandResult handleLibraryListPatches(CommandService& service, const juce::var& args)
{
    juce::ignoreUnused(service);
    const auto category = argValue(args, "category").toString();
    const auto query = argValue(args, "query").toString();
    const auto trackType = argValue(args, "trackType").toString();

    auto& library = commandPatchLibrary();
    const auto matches = library.listPatches(category, query, trackType);

    auto patches = makeArray();

    for (const auto* info : matches) {
        if (info == nullptr)
            continue;

        auto item = makeObject();
        setProp(item, "patchId", info->id);
        setProp(item, "name", info->name);
        setProp(item, "category", info->category);
        setProp(item, "subcategory", info->subcategory);
        setProp(item, "trackType", info->trackType);
        setProp(item, "engine", info->preferredKind);

        auto tags = makeArray();
        for (const auto& tag : info->tags)
            addToArray(tags, tag);
        setProp(item, "tags", tags);

        addToArray(patches, item);
    }

    auto readback = makeObject();
    setProp(readback, "patches", patches);
    setProp(readback, "totalCount", static_cast<int>(matches.size()));

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handleLibraryLoadPatch(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();

    const auto trackId = argValue(args, "trackId").toString();
    auto* track = findAudioTrackById(edit, trackId);

    if (track == nullptr)
        return rejectedResult("rejected.not_found", "No track with id " + trackId);

    if (ProjectController::isAuxBusTrack(*track) && ! hasArg(args, "patchId"))
        return badArgsResult("patchId is required", "patchId");

    auto& library = commandPatchLibrary();
    const auto* patch = library.findPatch(argValue(args, "patchId").toString());

    if (patch == nullptr)
        return rejectedResult("rejected.not_found", "No patch with that id.");

    juce::String error;

    if (! library.loadPatchInto(edit, *track, *patch, &error))
        return rejectedResult("rejected.bad_args",
                              error.isNotEmpty() ? error : juce::String("The patch could not be loaded."));

    auto readback = makeObject();
    setProp(readback, "trackId", track->itemID.toString());
    setProp(readback, "patchId", patch->id);
    setProp(readback, "name", patch->name);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("library.loadPatch"));
    result.readback = readback;
    return result;
}

CommandResult handleCommentAdd(CommandService& service, const juce::var& args)
{
    auto& session = service.getSession();
    auto& edit = session.getEdit();
    const auto body = argValue(args, "body").toString();

    if (body.trim().isEmpty())
        return badArgsResult("body is required", "body");

    CommentStore store(edit, CommentStore::pathForSession(session));
    CommentStore::Anchor anchor;
    const auto anchorVar = argValue(args, "anchor");

    if (anchorVar.isObject())
    {
        anchor.kind = argValue(anchorVar, "kind").toString().isNotEmpty()
                          ? argValue(anchorVar, "kind").toString()
                          : juce::String("timeline");
        anchor.trackId = argValue(anchorVar, "trackId").toString();
        anchor.clipId = argValue(anchorVar, "clipId").toString();
        anchor.startBeat = static_cast<double>(argValue(anchorVar, "startBeat"));
        anchor.endBeat = static_cast<double>(argValue(anchorVar, "endBeat"));

        if (auto* tuples = argValue(anchorVar, "noteTuples").getArray())
        {
            for (const auto& tupleVar : *tuples)
            {
                if (auto* tuple = tupleVar.getArray(); tuple != nullptr && tuple->size() == 3)
                    anchor.noteTuples.push_back({
                        static_cast<int>(tuple->getUnchecked(0)),
                        static_cast<int>(tuple->getUnchecked(1)),
                        static_cast<int>(tuple->getUnchecked(2))
                    });
            }
        }
    }

    if (anchor.kind == "notes" && anchor.noteTuples.empty() && anchor.clipId.isNotEmpty())
    {
        if (auto* midi = findMidiClipById(edit, anchor.clipId))
        {
            for (auto* note : midi->getSequence().getNotes())
            {
                if (note == nullptr)
                    continue;

                anchor.noteTuples.push_back({
                    juce::roundToInt(note->getStartBeat().inBeats() * 960.0),
                    juce::roundToInt(note->getLengthBeats().inBeats() * 960.0),
                    note->getNoteNumber()
                });
            }
        }
    }

    const auto id = store.add(body, argValue(args, "author").toString(), anchor);
    // CommentStore::add returns an empty id when the comments file cannot be saved (A3-10).
    if (id.isEmpty())
        return rejectedResult("rejected.runtime", "The comment could not be saved.");
    const auto* stored = store.find(id);

    auto readback = makeObject();
    setProp(readback, "id", id);
    setProp(readback, "status", stored != nullptr ? stored->status : juce::String("open"));
    setProp(readback, "anchorState", stored != nullptr ? stored->anchorState : juce::String("exact"));

    if (stored != nullptr)
        LoopbackServer::queueEvent("comment.added", CommentStore::commentToVar(*stored));

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("comment.add"));
    result.readback = readback;
    return result;
}

CommandResult handleCommentList(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    CommentStore store(edit, CommentStore::pathForSession(service.getSession()));
    const auto filter = hasArg(args, "filter") ? argValue(args, "filter").toString()
                                               : juce::String("all");

    auto comments = makeArray();

    for (const auto& comment : store.list(filter))
        addToArray(comments, CommentStore::commentToVar(comment));

    auto readback = makeObject();
    setProp(readback, "filter", filter);
    setProp(readback, "count", comments.getArray() != nullptr ? comments.getArray()->size() : 0);
    setProp(readback, "comments", comments);

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult handleCommentReply(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    CommentStore store(edit, CommentStore::pathForSession(service.getSession()));
    const auto id = argValue(args, "id").toString();

    if (! store.reply(id, argValue(args, "author").toString(), argValue(args, "body").toString()))
        return rejectedResult("rejected.not_found", "No comment with id " + id);

    auto readback = makeObject();
    setProp(readback, "id", id);
    setProp(readback, "replied", true);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("comment.reply"));
    result.readback = readback;
    return result;
}

CommandResult handleCommentResolve(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    CommentStore store(edit, CommentStore::pathForSession(service.getSession()));
    const auto id = argValue(args, "id").toString();

    if (! store.resolve(id))
        return rejectedResult("rejected.not_found", "No comment with id " + id);

    auto payload = makeObject();
    setProp(payload, "id", id);
    setProp(payload, "status", "resolved");
    LoopbackServer::queueEvent("comment.resolved", payload);

    auto readback = makeObject();
    setProp(readback, "id", id);
    setProp(readback, "status", "resolved");

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("comment.resolve"));
    result.readback = readback;
    return result;
}

CommandResult handleCommentReopen(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    CommentStore store(edit, CommentStore::pathForSession(service.getSession()));
    const auto id = argValue(args, "id").toString();

    if (! store.reopen(id))
        return rejectedResult("rejected.not_found", "No comment with id " + id);

    auto readback = makeObject();
    setProp(readback, "id", id);
    setProp(readback, "status", "open");

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("comment.reopen"));
    result.readback = readback;
    return result;
}

CommandResult handleCommentDelete(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    CommentStore store(edit, CommentStore::pathForSession(service.getSession()));
    const auto id = argValue(args, "id").toString();

    if (! store.remove(id))
        return rejectedResult("rejected.not_found", "No comment with id " + id);

    auto readback = makeObject();
    setProp(readback, "id", id);
    setProp(readback, "deleted", true);

    CommandResult result;
    result.status = "applied_verified";
    result.applied.add(appliedEntry("comment.delete"));
    result.readback = readback;
    return result;
}

juce::String destructiveSummary(const CommandService& service,
                                const juce::String& id,
                                const juce::var& args)
{
    auto& edit = service.getSession().getEdit();

    if (id == "kantus.project.newFromTemplate")
    {
        const auto source = hasArg(args, "template") ? argValue(args, "template").toString()
                                                     : argValue(args, "path").toString();
        return "Replace the open project with a new one from the template \"" + source + "\".";
    }

    if (id == "track.delete")
    {
        const auto trackId = argValue(args, "trackId").toString();

        if (auto* track = findTrackById(edit, trackId))
        {
            auto* audioTrack = dynamic_cast<te::AudioTrack*>(track);
            const auto clipCount = audioTrack != nullptr
                                       ? audioTrack->getClips().size()
                                       : 0;
            int pluginCount = 0;

            for (auto* plugin : track->pluginList)
            {
                if (plugin == nullptr
                    || dynamic_cast<te::VolumeAndPanPlugin*>(plugin) != nullptr
                    || dynamic_cast<te::LevelMeterPlugin*>(plugin) != nullptr
                || komites::isListenerPlugin(plugin))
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

CommandResult handleBatchApply(CommandService& service, const juce::var& args)
{
    auto* operations = argValue(args, "ops").getArray();

    if (operations == nullptr || operations->isEmpty())
        return badArgsResult("ops must contain at least one op", "ops");

    struct PlannedStep {
        const CommandSpec* spec = nullptr;
        juce::String op;
        juce::var args;
    };

    std::vector<PlannedStep> planned;
    planned.reserve(static_cast<std::size_t>(operations->size()));

    for (int i = 0; i < operations->size(); ++i)
    {
        const auto path = "ops[" + juce::String(i) + "]";
        auto* entry = operations->getUnchecked(i).getDynamicObject();

        if (entry == nullptr)
            return badArgsResult("each op must be an object", path);

        const auto op = entry->getProperty("op").toString().trim();

        if (op.isEmpty())
            return badArgsResult("op is required", path + ".op");

        const auto* spec = [&op]() -> const CommandSpec* {
            for (const auto& candidate : CommandService::specs())
                if (candidate.id == op)
                    return &candidate;

            return nullptr;
        }();

        if (spec == nullptr)
            return rejectedResult("rejected.unknown_op",
                                  path + ": unknown op '" + op + "'");

        // Every step must be a document change or a read, so a failed batch can roll it back.
        // Runtime and session state (transport, tool, project save), history or nested batch ops,
        // and commands that write outside the undo history are not part of the batch's transaction,
        // so they are refused before any step runs.
        if (! spec->undoable)
            return rejectedResult("rejected.batch_op_not_undoable",
                                  "ops[" + juce::String(i) + "] (" + op
                                      + ") writes outside the undo history and cannot run in batch.apply");

        const bool rollbackable = spec->safetyClass == "read"
                                  || (spec->stateClass == "document"
                                      && op != "batch.apply"
                                      && op != "history.undo"
                                      && op != "history.redo"
                                      && op != "session.commit");

        if (! rollbackable)
            return badArgsResult("ops[" + juce::String(i) + "] (" + op
                                     + ") cannot run inside batch.apply because it cannot be rolled back",
                                 path + ".op");

        auto opArgs = entry->hasProperty("args") ? entry->getProperty("args") : makeObject();

        if (! opArgs.isObject() || opArgs.isArray())
            return badArgsResult("args must be an object", path + ".args");

        ValidationError validationError;

        if (! validateArguments(opArgs, spec->argumentSchema, validationError))
            return badArgsResult(validationError.message,
                                 path + (validationError.path.isNotEmpty()
                                             ? "." + validationError.path
                                             : juce::String()));

        planned.push_back({ spec, op, opArgs });
    }

    if (! service.wasConfirmedCall())
    {
        juce::StringArray summaries;

        for (const auto& step : planned)
        {
            if (step.spec->safetyClass != "destructive")
                continue;

            const auto summary = destructiveSummary(service, step.op, step.args);

            if (summary.isNotEmpty())
                summaries.add(summary);
        }

        if (! summaries.isEmpty())
        {
            const auto summary = summaries.joinIntoString(" ");

            auto readback = makeObject();
            setProp(readback, "summary", summary);
            setProp(readback, "requiresConfirmation", true);

            CommandResult result;
            result.status = "needs_confirmation";
            result.errorCode = "rejected.unsafe";
            result.errorMessage = "Confirmation required: " + summary;
            result.readback = readback;
            return result;
        }
    }

    if (service.isDryRunCall())
    {
        CommandResult result;
        result.status = "applied";
        auto results = makeArray();

        for (const auto& step : planned)
        {
            auto entry = makeObject();
            setProp(entry, "op", step.op);
            setProp(entry, "args", step.args);
            setProp(entry, "status", "would_apply");
            addToArray(results, entry);
            result.applied.add(entry);
        }

        auto readback = makeObject();
        setProp(readback, "dryRun", true);
        setProp(readback, "count", static_cast<int>(planned.size()));
        setProp(readback, "results", results);
        setProp(readback, "summary", "The batch would run; nothing was written.");
        result.readback = readback;
        return result;
    }

    const auto labelValue = argValue(args, "label").toString().trim();
    const auto label = labelValue.isNotEmpty() ? labelValue : juce::String("Batch");

    auto& edit = service.getSession().getEdit();
    auto& undoManager = edit.getUndoManager();
    const auto historyBefore = undo::makeHistoryPositionSignature(undoManager);
    undo::beginBatchTransaction(edit, label);

    undo::BatchScope batchScope;
    auto& session = service.getSession();
    const auto batchRevisionBefore = service.getRevision();
    auto results = makeArray();
    CommandResult result;

    for (int i = 0; i < static_cast<int>(planned.size()); ++i)
    {
        const auto& step = planned[static_cast<std::size_t>(i)];
        const auto stepResult = service.execute(step.op, step.args, {}, std::nullopt, false, true);

        if (stepResult.status == "rejected" || stepResult.status == "needs_confirmation")
        {
            service.getSession().getProjectController().undoCurrentTransactionOnly();

            auto readback = makeObject();
            setProp(readback, "failingStep", i);
            setProp(readback, "path", "ops[" + juce::String(i) + "]");
            setProp(readback, "op", step.op);
            setProp(readback, "stepErrorCode", stepResult.errorCode);
            setProp(readback, "stepError", stepResult.errorMessage);

            // The rollback must return the history to where the batch began. If it did not,
            // the document may be half changed, so say so instead of reporting a clean rejection.
            if (undo::makeHistoryPositionSignature(undoManager) != historyBefore)
            {
                auto partial = rejectedResult("rejected.batch_partial_rollback",
                                              "Batch step " + juce::String(i) + " (" + step.op
                                                  + ") failed and the batch could not be fully rolled back. "
                                                    "Re-read state.get before you plan again.");
                partial.readback = readback;
                return partial;
            }

            // The rollback put the document back as it was, so it keeps the revision it had.
            // The undo notifications of the steps and of the rollback are flushed first, so
            // none of them moves the revision after this.
            session.flushPendingDocumentChanges();
            session.rewindDocumentRevision(batchRevisionBefore);

            const auto code = stepResult.errorCode.isNotEmpty()
                                  ? stepResult.errorCode
                                  : juce::String("rejected.batch_step_failed");
            auto rejected = rejectedResult(code,
                                           "Batch step " + juce::String(i) + " (" + step.op
                                               + ") failed: " + stepResult.errorMessage);
            rejected.readback = readback;
            return rejected;
        }

        for (const auto& applied : stepResult.applied)
            result.applied.add(applied);

        for (const auto& warning : stepResult.warnings)
            result.warnings.add(warning);

        auto entry = makeObject();
        setProp(entry, "op", step.op);
        setProp(entry, "status", stepResult.status);
        setProp(entry, "readback", stepResult.readback);
        addToArray(results, entry);
    }

    settleDocumentRevision(session, batchRevisionBefore, historyBefore);

    result.status = "applied_verified";

    auto readback = makeObject();
    setProp(readback, "label", label);
    setProp(readback, "count", static_cast<int>(planned.size()));
    setProp(readback, "results", results);
    result.readback = readback;
    return result;
}

} // namespace

//==============================================================================
// Render job storage
//==============================================================================

struct CommandService::Impl final : public AudioSession::BackgroundWork {
    struct RenderJob {
        juce::String id;
        juce::String op;
        juce::String path;
        juce::int64 startedAtMs = 0;
        std::atomic<float> progress { 0.0f };
        std::atomic<bool> running { true };
        std::atomic<bool> cancelRequested { false };
        std::atomic<juce::int64> finishedAtMs { 0 };
        bool cancelled = false;
        bool success = false;
        juce::String error;
        juce::String finalPath;
        double turnedDownDb = 0.0;
        juce::Array<juce::var> files;
        juce::var resultReadback;
        std::shared_ptr<te::Edit> ownedEdit;
        std::thread thread;
        // Lets cancelAndJoinAll wake a worker that waits on the message thread.
        std::optional<te::ScopedThreadExitStatusEnabler> exitStatus;
        bool holdsRenderClaim = false;

        juce::String stateFor(bool isRunning) const
        {
            return isRunning ? juce::String("running")
                             : (cancelled ? juce::String("cancelled")
                                          : (success ? juce::String("succeeded")
                                                     : juce::String("failed")));
        }

        double progressFor(bool isRunning) const
        {
            return isRunning ? static_cast<double>(progress.load(std::memory_order_relaxed))
                             : (success ? 1.0
                                        : static_cast<double>(progress.load(std::memory_order_relaxed)));
        }

        juce::int64 elapsedMsFor(bool isRunning) const
        {
            const auto end = isRunning ? juce::Time::currentTimeMillis()
                                       : finishedAtMs.load(std::memory_order_relaxed);
            return std::max<juce::int64>(0, end - startedAtMs);
        }
    };

    static constexpr std::size_t maxFinishedJobs = 32;
    static constexpr juce::int64 finishedJobRetentionMs = 10 * 60 * 1000;

    ~Impl() override
    {
        // A worker finishing during shutdown must not call back into a session that may
        // already be gone, so flip the lifetime token before joining.
        aliveToken->store(false, std::memory_order_release);
        // The worker holds a shared_ptr to its job, so a job destructor must never
        // join its own thread. Cancel and join here, on the owning thread, before jobs die.
        cancelAndJoinAll();
    }

    void cancelAndWaitForEditWork() override
    {
        cancelAndJoinAll();
    }

    /** Signals every render worker to exit, joins it and releases what it could not hand back. */
    void cancelAndJoinAll()
    {
        std::map<juce::String, std::shared_ptr<RenderJob>> pending;

        {
            const juce::ScopedLock lockGuard(lock);
            pending = jobs;
        }

        for (auto& entry : pending) {
            auto& job = entry.second;
            if (job == nullptr || !job->thread.joinable())
                continue;

            te::signalThreadShouldExit(job->thread.get_id());
            job->thread.join();
            job->exitStatus.reset();

            if (job->running.exchange(false, std::memory_order_acq_rel)) {
                job->success = false;
                job->error = "Render cancelled because the project was replaced or Kantus is closing";
            }
        }

        MessageThreadRenderStatus::releaseOrphans();
    }

    /** Joins a finished job's thread and forgets it. Never call while holding lock. */
    void retireJob(const juce::String& id, const std::shared_ptr<RenderJob>& expected)
    {
        if (expected != nullptr && expected->thread.joinable()) {
            expected->thread.join();
            expected->exitStatus.reset();
        }

        const juce::ScopedLock lockGuard(lock);
        const auto found = jobs.find(id);

        if (found != jobs.end() && (expected == nullptr || found->second == expected))
            jobs.erase(found);
    }

    /** Retires jobs finished more than ten minutes ago and keeps at most 32 finished jobs. */
    void pruneFinishedJobs()
    {
        std::vector<std::pair<juce::String, std::shared_ptr<RenderJob>>> toRetire;
        const auto now = juce::Time::currentTimeMillis();

        {
            const juce::ScopedLock lockGuard(lock);
            std::vector<std::pair<juce::int64, std::pair<juce::String, std::shared_ptr<RenderJob>>>> finished;

            for (const auto& entry : jobs) {
                const auto& job = entry.second;

                if (job == nullptr || job->running.load(std::memory_order_acquire))
                    continue;

                const auto endedAt = job->finishedAtMs.load(std::memory_order_relaxed);

                if (endedAt > 0 && now - endedAt >= finishedJobRetentionMs)
                    toRetire.push_back({ entry.first, job });
                else
                    finished.push_back({ endedAt, entry });
            }

            std::sort(finished.begin(), finished.end(),
                      [](const auto& left, const auto& right) {
                          return left.first < right.first;
                      });

            if (finished.size() > maxFinishedJobs) {
                const auto extra = finished.size() - maxFinishedJobs;

                for (std::size_t i = 0; i < extra; ++i)
                    toRetire.push_back(finished[i].second);
            }
        }

        for (const auto& entry : toRetire)
            retireJob(entry.first, entry.second);
    }

    // A stored result remembers the op it answered, so a reused requestId cannot replay another op.
    struct StoredResult {
        juce::String op;
        CommandResult result;
        std::size_t bytes = 0;
    };

    static constexpr std::size_t maxIdempotentEntries = 512;
    // Read results are never stored: session.checkout is a full edit XML, and a long agent
    // session would pin hundreds of them. Mutating results are small and bound to 16 MB.
    static constexpr std::size_t maxIdempotentBytes = 16u * 1024u * 1024u;

    juce::CriticalSection lock;
    std::shared_ptr<std::atomic<bool>> aliveToken = std::make_shared<std::atomic<bool>>(true);
    std::map<juce::String, std::shared_ptr<RenderJob>> jobs;
    std::map<juce::String, StoredResult> idempotentResults;
    std::deque<juce::String> idempotentOrder; // insertion order, oldest first
    std::size_t idempotentBytes = 0;

    // Names (newestUndoStepId) of the undo steps the agent's own commands made, oldest first.
    // history.undo only steps back over these unless force is passed. Bounded by the largest
    // undo history limit (SessionSafety::applyUndoHistoryLimit clamps it to 1000).
    static constexpr std::size_t maxAgentStepIds = 1000;
    std::deque<juce::String> agentStepIds;
    std::atomic<bool> lastCallOffMessageThread { false };
    bool dryRunCall = false;
    bool confirmedCall = false;
    std::optional<std::uint64_t> callExpectedRevision;
    int nextJobNumber = 1;
};

//==============================================================================
// CommandService
//==============================================================================

CommandService::CommandService(AudioSession& sessionToDrive)
    : impl(std::make_unique<Impl>()),
      session(sessionToDrive)
{
    session.addListener(this);
    session.addBackgroundWork(impl.get());
}

CommandService::~CommandService()
{
    // Unregister before impl is destroyed, so the session never calls into a dead service.
    session.removeListener(this);
    session.removeBackgroundWork(impl.get());
}

void CommandService::onEditReplaced(te::Edit&)
{
    resetPerEditState();
}

void CommandService::resetPerEditState()
{
    const juce::ScopedLock lockGuard(impl->lock);
    impl->idempotentResults.clear();
    impl->idempotentOrder.clear();
    impl->idempotentBytes = 0;
    impl->agentStepIds.clear();
}

const std::vector<CommandSpec>& CommandService::specs()
{
    static const std::vector<CommandSpec> catalog = buildSpecs();
    return catalog;
}

const CommandSpec* CommandService::findSpec(const juce::String& id)
{
    static const std::unordered_map<juce::String, const CommandSpec*> index = [] {
        std::unordered_map<juce::String, const CommandSpec*> map;
        const auto& all = specs();
        map.reserve(all.size());
        for (const auto& spec : all)
            map.emplace(spec.id, &spec);
        return map;
    }();

    const auto it = index.find(id);
    return it != index.end() ? it->second : nullptr;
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

    list.push_back({ "state.summary", "Session Summary", "read", "document",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleStateSummary(service, args);
                     } });

    list.push_back({ "history.undo", "Undo", "reversible", "document",
                     objectSchema({ { "steps", integerSchema(1, 100) }, { "force", booleanSchema() } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleHistoryUndo(service, args);
                     } });

    list.push_back({ "history.redo", "Redo", "reversible", "document",
                     objectSchema({ { "steps", integerSchema(1, 100) } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleHistoryRedo(service, args);
                     } });

    list.push_back({ "transport.play", "Play", "runtime", "runtime",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleTransportPlay(service, args);
                     } });

    list.push_back({ "transport.stop", "Stop", "runtime", "runtime",
                     objectSchema({ { "returnToStart", booleanSchema() } }),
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

    list.push_back({ "track.setColor", "Set Track Colour", "reversible", "document",
                     objectSchema({
                                      { "trackId", stringSchema(1) },
                                      { "color", stringSchema(1) }
                                  },
                                  { "trackId", "color" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleTrackSetColor(service, args);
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
                     withAnyOf(objectSchema({
                                   { "trackId", stringSchema(1) },
                                   { "name", stringSchema(1) },
                                   { "start", positionUnionSchema() },
                                   { "startBeat", numberSchema(0.0) },
                                   { "lengthBars", integerSchema(1) },
                                   { "lengthBeats", numberSchema(0.001) }
                               },
                               { "trackId" }),
                               { requiredBranch({ "start", "lengthBars" }),
                                 requiredBranch({ "start", "lengthBeats" }),
                                 requiredBranch({ "startBeat", "lengthBars" }),
                                 requiredBranch({ "startBeat", "lengthBeats" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleClipCreateMidi(service, args);
                     } });

    list.push_back({ "clip.createAlias", "Create Alias Clip", "reversible", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) },
                                      { "startBeat", numberSchema(0.0) }
                                  },
                                  { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleClipCreateAlias(service, args);
                     } });

    list.push_back({ "clip.convertAliasToReal", "Convert Alias to Real Copy", "reversible", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) }
                                  },
                                  { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleClipConvertAlias(service, args);
                     } });

    list.push_back({ "record.captureLastTake", "Capture Last Take", "reversible", "document",
                     objectSchema({
                                      { "trackId", stringSchema(1) }
                                  }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleRecordCaptureLastTake(service, args);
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
                                      { "semitones", integerSchema(-96, 96) }
                                  },
                                  { "semitones" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleRegionSetTranspose(service, args);
                     } });

    list.push_back({ "region.setMidiParams", "Set MIDI Region Parameters", "reversible", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) },
                                      { "clipIds", arraySchema(stringSchema(1)) },
                                      { "quantize", stringSchema(1) },
                                      { "quantizeStrength", integerSchema(0, 100) },
                                      { "velocity", integerSchema(-99, 99) },
                                      { "delayTicks", integerSchema(-1920, 1920) }
                                  }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleRegionSetMidiParams(service, args);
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

    list.push_back({ "region.setMute", "Mute or Unmute Regions", "reversible", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) },
                                      { "clipIds", arraySchema(stringSchema(1)) },
                                      { "muted", booleanSchema() }
                                  },
                                  { "muted" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleRegionSetMute(service, args);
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
                                                             1, 20000) }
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
                                   { "volumeDb", numberSchema(-100.0, 24.0) },
                                   { "pan", numberSchema(-5.0, 5.0) },
                                   { "mute", booleanSchema() },
                                   { "solo", booleanSchema() },
                                   { "arm", booleanSchema() },
                                   { "monitor", booleanSchema() },
                                   { "sendDb", numberSchema(-60.0, 12.0) },
                                   { "sendIndex", integerSchema(0, 63) }
                               },
                               { "trackId" }),
                               { requiredBranch({ "volumeDb" }),
                                 requiredBranch({ "pan" }),
                                 requiredBranch({ "mute" }),
                                 requiredBranch({ "solo" }),
                                 requiredBranch({ "arm" }),
                                 requiredBranch({ "monitor" }),
                                 requiredBranch({ "sendDb" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMixerSet(service, args);
                     } });

    list.push_back({ "mixer.setTrim", "Set Pre-Fader Trim", "reversible", "document",
                     objectSchema({
                                      { "trackId", stringSchema(1) },
                                      { "master", booleanSchema() },
                                      { "trimDb", numberSchema(-24.0, 24.0) }
                                  },
                                  { "trimDb" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMixerSetTrim(service, args);
                     } });

    list.push_back({ "mixer.setDimSolo", "Set Dim Solo", "reversible", "document",
                     objectSchema({
                                      { "enabled", booleanSchema() },
                                      { "dimDb", numberSchema(-24.0, -3.0) }
                                  },
                                  { "enabled" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMixerSetDimSolo(service, args);
                     } });

    list.push_back({ "automation.setTrackMode", "Set Track Automation Mode", "reversible", "session",
                     objectSchema({
                                      { "trackId", stringSchema(1) },
                                      { "mode", enumSchema("string", { "off", "read", "touch", "latch", "write" }) }
                                  },
                                  { "trackId", "mode" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleAutomationSetTrackMode(service, args);
                     } });

    list.push_back({ "automation.getTrackMode", "Get Track Automation Mode", "read", "session",
                     objectSchema({
                                      { "trackId", stringSchema(1) }
                                  },
                                  { "trackId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleAutomationGetTrackMode(service, args);
                     } });

    list.push_back({ "automation.addPoint", "Add Automation Point", "reversible", "document",
                     objectSchema({
                                      { "trackId", stringSchema(1) },
                                      { "parameterId", stringSchema(1) },
                                      { "beat", numberSchema(0.0) },
                                      { "normalized", numberSchema(0.0, 1.0) },
                                      { "value", numberSchema() }
                                  },
                                  { "trackId", "parameterId", "beat" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleAutomationAddPoint(service, args);
                     } });

    list.push_back({ "automation.clear", "Clear Automation", "reversible", "document",
                     objectSchema({
                                      { "trackId", stringSchema(1) },
                                      { "parameterId", stringSchema(1) }
                                  },
                                  { "trackId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleAutomationClear(service, args);
                     } });

    list.push_back({ "automation.regionSetPoints", "Set Region Automation", "reversible", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) },
                                      { "parameterId", stringSchema(1) },
                                      { "points", arraySchema(objectSchema({
                                                                  { "beat", numberSchema(0.0) },
                                                                  { "value", numberSchema(0.0, 1.0) },
                                                                  { "curve", numberSchema(-1.0, 1.0) }
                                                              },
                                                              { "beat", "value" }),
                                                              1, 20000) }
                                  },
                                  { "clipId", "parameterId", "points" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleAutomationSetRegionPoints(service, args);
                     } });

    list.push_back({ "automation.convertScope", "Convert Automation Scope", "reversible", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) },
                                      { "parameterId", stringSchema(1) },
                                      { "from", enumSchema("string", { "region", "track" }) },
                                      { "to", enumSchema("string", { "region", "track" }) }
                                  },
                                  { "clipId", "parameterId", "from", "to" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleAutomationConvertScope(service, args);
                     } });

    list.push_back({ "snapshot.save", "Save Mix Snapshot", "reversible", "document",
                     objectSchema({
                                      { "name", stringSchema(1) },
                                      { "lufs", numberSchema() }
                                  },
                                  { "name" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSnapshotSave(service, args);
                     } });

    list.push_back({ "snapshot.recall", "Recall Mix Snapshot", "reversible", "document",
                     objectSchema({
                                      { "name", stringSchema(1) },
                                      { "loudnessMatch", booleanSchema() },
                                      { "reference", stringSchema(1) }
                                  },
                                  { "name" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSnapshotRecall(service, args);
                     } });

    list.push_back({ "snapshot.list", "List Mix Snapshots", "read", "document",
                     objectSchema({}),
                     [](CommandService& service, const juce::var&)
                     {
                         return handleSnapshotList(service, {});
                     } });

    list.push_back({ "snapshot.delete", "Delete Mix Snapshot", "reversible", "document",
                     objectSchema({
                                      { "name", stringSchema(1) }
                                  },
                                  { "name" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSnapshotDelete(service, args);
                     } });

    list.push_back({ "snapshot.toggleAb", "Toggle Snapshot A/B", "reversible", "document",
                     objectSchema({
                                      { "snapshotA", stringSchema(1) },
                                      { "snapshotB", stringSchema(1) },
                                      { "loudnessMatch", booleanSchema() }
                                  },
                                  { "snapshotA", "snapshotB" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSnapshotToggleAb(service, args);
                     } });

    list.push_back({ "ui.highlight", "Highlight Range", "read", "runtime",
                     objectSchema({
                                      { "trackId", stringSchema(1) },
                                      { "startBeat", numberSchema(0.0) },
                                      { "endBeat", numberSchema(0.0) },
                                      { "label", stringSchema(1) },
                                      { "ttlMs", integerSchema(200, 60000) }
                                  },
                                  { "startBeat", "endBeat" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleUiHighlight(service, args);
                     } });

    list.push_back({ "ui.clearHighlight", "Clear Highlight", "read", "runtime",
                     objectSchema({}),
                     [](CommandService& service, const juce::var&)
                     {
                         return handleUiClearHighlight(service, {});
                     } });

    // A section is a stretch of the song the players read; a marker is only a flag at one place.
    list.push_back({ "marker.add", "Add Section or Marker", "reversible", "document",
                     withAnyOf(objectSchema({
                                   { "name", stringSchema(1) },
                                   { "kind", enumSchema("string", { "section", "marker" }) },
                                   { "beat", numberSchema(0.0) },
                                   { "bar", integerSchema(1) },
                                   { "tick", integerSchema(0, 959) },
                                   { "seconds", numberSchema(0.0) },
                                   { "position", positionUnionSchema() }
                               },
                               { "name" }),
                               { requiredBranch({ "name", "beat" }),
                                 requiredBranch({ "name", "bar" }),
                                 requiredBranch({ "name", "seconds" }),
                                 requiredBranch({ "name", "position" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMarkerAdd(service, args);
                     } });

    list.push_back({ "render.export", "Render Export", "expensive", "runtime",
                     objectSchema({
                                      { "range", enumSchema("string", { "cycle", "song", "selection" }) },
                                      { "format", enumSchema("string", { "wav", "aiff", "flac", "mp3",
                                                                          "m4a", "aac" }) },
                                      { "bitDepth", intEnumSchema({ 8, 16, 24, 32 }) },
                                      { "sampleRate", numberSchema(8000.0, 192000.0) },
                                      { "dither", enumSchema("string", { "none", "tpdf", "powr1", "powr2",
                                                                          "powr3" }) },
                                      { "bitrateKbps", intEnumSchema({ 128, 192, 256, 320 }) },
                                      { "vbr", booleanSchema() },
                                      { "path", stringSchema(1) },
                                      { "startSeconds", numberSchema(0.0, 7200.0) },
                                      { "endSeconds", numberSchema(0.0, 7200.0) }
                                  },
                                  { "range", "format", "path" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return service.startRenderCommand(args);
                     } });

    list.push_back({ "render.cancel", "Cancel Render", "read", "runtime",
                     objectSchema({ { "jobId", stringSchema(1) } }, { "jobId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return service.cancelRenderCommand(args);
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

    list.push_back({ "job.status", "Job Status", "read", "runtime",
                     objectSchema({
                                      { "jobId", stringSchema(1) }
                                  },
                                  { "jobId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return service.getRenderStatusCommand(args);
                     } });

    list.push_back({ "job.cancel", "Cancel Job", "read", "runtime",
                     objectSchema({ { "jobId", stringSchema(1) } }, { "jobId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return service.cancelRenderCommand(args);
                     } });

    list.push_back({ "job.list", "List Jobs", "read", "runtime",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return service.listJobsCommand(args);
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

    list.push_back({ "analysis.measureEdit", "Measure Project", "read", "document",
                     objectSchema({
                                      { "start", positionUnionSchema() },
                                      { "startBeat", numberSchema(0.0, kMaxAnalysisBeatField) },
                                      { "end", positionUnionSchema() },
                                      { "endBeat", numberSchema(0.0, kMaxAnalysisBeatField) },
                                      { "includeTracks", booleanSchema() },
                                      { "async", booleanSchema() }
                                  }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleAnalysisMeasureEdit(service, args);
                     } });

    list.push_back({ "analysis.evaluate", "Evaluate Checks", "read", "document",
                     objectSchema({
                                      { "file", stringSchema(1) },
                                      { "checks", arraySchema(stringSchema(1)) },
                                      { "truePeakCeilingDb", numberSchema(-60.0, 0.0) },
                                      { "loudnessTargetLufs", numberSchema(-60.0, 0.0) },
                                      { "loudnessToleranceLu", numberSchema(0.0) },
                                      { "minimumCorrelation", numberSchema(-1.0, 1.0) },
                                      { "start", positionUnionSchema() },
                                      { "startBeat", numberSchema(0.0, kMaxAnalysisBeatField) },
                                      { "end", positionUnionSchema() },
                                      { "endBeat", numberSchema(0.0, kMaxAnalysisBeatField) }
                                  }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleAnalysisEvaluate(service, args);
                     } });

    list.push_back({ "analysis.lintScore", "Lint Score", "read", "document",
                     objectSchema({
                                      { "key", stringSchema(1) },
                                      { "trackIds", arraySchema(stringSchema(1)) },
                                      { "startBar", integerSchema(1) },
                                      { "endBar", integerSchema(1) },
                                      { "startBeat", numberSchema(0.0) },
                                      { "endBeat", numberSchema(0.0) }
                                  }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleAnalysisLintScore(service, args);
                     } });

    list.push_back({ "analysis.masking", "Measure Masking", "read", "document",
                     objectSchema({
                                      { "start", positionUnionSchema() },
                                      { "startBeat", numberSchema(0.0, kMaxAnalysisBeatField) },
                                      { "end", positionUnionSchema() },
                                      { "endBeat", numberSchema(0.0, kMaxAnalysisBeatField) },
                                      { "trackIds", arraySchema(stringSchema(1)) },
                                      { "async", booleanSchema() }
                                  }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleAnalysisMasking(service, args);
                     } });

    list.push_back({ "analysis.renderEvidence", "Render Evidence Images", "read", "document",
                     objectSchema({
                                      { "outputFolder", stringSchema(1) },
                                      { "prefix", stringSchema(1) },
                                      { "start", positionUnionSchema() },
                                      { "startBeat", numberSchema(0.0, kMaxAnalysisBeatField) },
                                      { "end", positionUnionSchema() },
                                      { "endBeat", numberSchema(0.0, kMaxAnalysisBeatField) },
                                      { "includeSpectrogram", booleanSchema() },
                                      { "includeWaveform", booleanSchema() },
                                      { "includeAudition", booleanSchema() },
                                      { "compareTo", stringSchema(1) },
                                      { "async", booleanSchema() }
                                  }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleAnalysisRenderEvidence(service, args);
                     } });

    list.push_back({ "compose.progression", "Compose Progression", "reversible", "document",
                     withAnyOf(objectSchema({
                                              { "trackId", stringSchema(1) },
                                              { "start", positionUnionSchema() },
                                              { "startBeat", numberSchema(0.0) },
                                              { "key", stringSchema(1) },
                                              { "progression", arraySchema(stringSchema(1), 1, 64) },
                                              { "beatsPerChord", numberSchema(0.25, 64.0) },
                                              { "voicing", enumSchema("string", { "lead", "keys", "triads", "bass" }) },
                                              { "perform", enumSchema("string", { "block", "strum", "arp" }) },
                                              { "strumMs", numberSchema(0.0) },
                                              { "humanize", numberSchema(0.0, 1.0) },
                                              { "seed", integerSchema(0) },
                                              { "octave", integerSchema(0, 8) },
                                              { "name", stringSchema(1) },
                                              { "syncChordTrack", booleanSchema() }
                                          }),
                                          { requiredBranch({ "trackId", "start" }),
                                            requiredBranch({ "trackId", "startBeat" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleComposeClip(service, args, "progression");
                     } });

    list.push_back({ "compose.drumGrid", "Compose Drum Grid", "reversible", "document",
                     withAnyOf(objectSchema({
                                              { "trackId", stringSchema(1) },
                                              { "start", positionUnionSchema() },
                                              { "startBeat", numberSchema(0.0) },
                                              { "lines", arraySchema(objectSchema({
                                                                        { "instrument", stringSchema(1) },
                                                                        { "pitch", integerSchema(0, 127) },
                                                                        { "grid", stringSchema(1) }
                                                                    },
                                                                    { "grid" }),
                                                                    1) },
                                              { "drums", objectSchema({}, {}, true) },
                                              { "stepBeats", numberSchema(0.03125) },
                                              { "swing", numberSchema(0.0, 1.0) },
                                              { "humanize", numberSchema(0.0, 1.0) },
                                              { "seed", integerSchema(0) },
                                              { "name", stringSchema(1) }
                                          }),
                                          { requiredBranch({ "trackId", "start" }),
                                            requiredBranch({ "trackId", "startBeat" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleComposeClip(service, args, "drumGrid");
                     } });

    list.push_back({ "compose.euclid", "Compose Euclidean Rhythm", "reversible", "document",
                     withAnyOf(objectSchema({
                                              { "trackId", stringSchema(1) },
                                              { "start", positionUnionSchema() },
                                              { "startBeat", numberSchema(0.0) },
                                              { "pulses", integerSchema(0, 256) },
                                              { "steps", integerSchema(1, 256) },
                                              { "rotation", integerSchema(0) },
                                              { "pitch", integerSchema(0, 127) },
                                              { "instrument", stringSchema(1) },
                                              { "velocity", integerSchema(1, 127) },
                                              { "stepBeats", numberSchema(0.03125) },
                                              { "channel", integerSchema(1, 16) },
                                              { "name", stringSchema(1) }
                                          }),
                                          { requiredBranch({ "trackId", "start" }),
                                            requiredBranch({ "trackId", "startBeat" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleComposeClip(service, args, "euclid");
                     } });

    list.push_back({ "compose.seq", "Compose Step Sequence", "reversible", "document",
                     withAnyOf(objectSchema({
                                              { "trackId", stringSchema(1) },
                                              { "start", positionUnionSchema() },
                                              { "startBeat", numberSchema(0.0) },
                                              { "key", stringSchema(1) },
                                              { "pattern", stringSchema(1) },
                                              { "octave", integerSchema(0, 8) },
                                              { "stepBeats", numberSchema(0.03125) },
                                              { "gateBeats", numberSchema(0.03125) },
                                              { "velocity", integerSchema(1, 127) },
                                              { "channel", integerSchema(1, 16) },
                                              { "humanize", numberSchema(0.0, 1.0) },
                                              { "seed", integerSchema(0) },
                                              { "name", stringSchema(1) }
                                          }),
                                          { requiredBranch({ "trackId", "start", "pattern" }),
                                            requiredBranch({ "trackId", "startBeat", "pattern" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleComposeClip(service, args, "seq");
                     } });

    list.push_back({ "compose.automationShape", "Bake Automation Shape", "reversible", "document",
                     objectSchema({
                                      { "trackId", stringSchema(1) },
                                      { "parameterId", stringSchema(1) },
                                      { "shape", enumSchema("string", { "sine", "triangle", "rampUp", "rampDown",
                                                                        "perlin", "step" }) },
                                      { "start", positionUnionSchema() },
                                      { "startBeat", numberSchema(0.0) },
                                      { "end", positionUnionSchema() },
                                      { "endBeat", numberSchema(0.0) },
                                      { "cycles", numberSchema(0.01) },
                                      { "minValue", numberSchema(0.0, 1.0) },
                                      { "maxValue", numberSchema(0.0, 1.0) },
                                      { "points", integerSchema(2, 1024) },
                                      { "steps", integerSchema(2, 128) },
                                      { "seed", integerSchema(0) },
                                      { "replace", booleanSchema() }
                                  },
                                  { "trackId", "parameterId", "shape" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleComposeAutomationShape(service, args);
                     } });

    list.push_back({ "compose.getRecipe", "Read Compose Recipe", "read", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) }
                                  },
                                  { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleComposeGetRecipe(service, args);
                     } });

    list.push_back({ "compose.updateRecipe", "Update Compose Recipe", "reversible", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) },
                                      { "patch", objectSchema({}, {}, true) },
                                      { "force", booleanSchema() }
                                  },
                                  { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleComposeUpdateRecipe(service, args);
                     } });

    list.push_back({ "compose.detachRecipe", "Detach Compose Recipe", "destructive", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) }
                                  },
                                  { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleComposeDetachRecipe(service, args);
                     } });

    list.push_back({ "session.arrangementSheet", "Arrangement Sheet", "read", "document",
                     objectSchema({
                                      { "startBar", integerSchema(1) },
                                      { "endBar", integerSchema(1) },
                                      { "trackIds", arraySchema(stringSchema(1)) }
                                  }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSessionArrangementSheet(service, args);
                     } });

    list.push_back({ "session.scoreSheet", "Score Sheet", "read", "document",
                     objectSchema({
                                      { "startBar", integerSchema(1) },
                                      { "endBar", integerSchema(1) },
                                      { "trackIds", arraySchema(stringSchema(1)) }
                                  }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSessionScoreSheet(service, args);
                     } });

    list.push_back({ "ui.screenshot", "Capture Screenshot", "read", "runtime",
                     objectSchema({
                                      { "path", stringSchema(1) },
                                      { "width", integerSchema(320, 7680) },
                                      { "height", integerSchema(240, 4320) },
                                      { "scale", numberSchema(1.0, 4.0) }
                                  }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleUiScreenshot(service, args);
                     } });

    list.push_back({ "tool.get", "Get Arrange Tool", "read", "session",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleToolGet(service, args);
                     } });

    list.push_back({ "tool.set", "Set Arrange Tool", "runtime", "session",
                     objectSchema({
                                      { "primary", enumSchema("string", { "pointer", "pencil", "eraser",
                                                                          "scissors", "join", "mute",
                                                                          "solo", "marquee", "fade" }) },
                                      { "secondary", enumSchema("string", { "pointer", "pencil", "eraser",
                                                                            "scissors", "join", "mute",
                                                                            "solo", "marquee", "fade" }) }
                                  }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleToolSet(service, args);
                     } });

    list.push_back({ "arrange.getState", "Get Arrange State", "read", "session",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleArrangeGetState(service, args);
                     } });

    list.push_back({ "arrange.setDragMode", "Set Drag Mode", "runtime", "session",
                     objectSchema({
                                      { "mode", enumSchema("string", { "overlap", "noOverlap", "xFade",
                                                                        "shuffleLeft", "shuffleRight" }) }
                                  },
                                  { "mode" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleArrangeSetDragMode(service, args);
                     } });

    list.push_back({ "arrange.setSnap", "Set Snap Division", "runtime", "session",
                     objectSchema({
                                      { "division", enumSchema("string", { "smart", "bar", "beat", "1/8",
                                                                            "1/16", "1/32", "1/8T", "1/16T",
                                                                            "ticks", "off" }) },
                                      { "relative", booleanSchema() }
                                  }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleArrangeSetSnap(service, args);
                     } });

    list.push_back({ "project.save", "Save Project", "reversible", "session",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleProjectSave(service, args);
                     } });

    list.push_back({ "session.checkout", "Check Out Edit XML", "read", "document",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSessionCheckout(service, args);
                     } });

    list.push_back({ "session.commit", "Commit Edit XML", "reversible", "document",
                     objectSchema({ { "xml", stringSchema(1) } }, { "xml" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleSessionCommit(service, args);
                     } });

    list.push_back({ "batch.apply", "Apply Batch", "reversible", "document",
                     objectSchema({
                                      { "label", stringSchema(1) },
                                      { "ops", arraySchema(objectSchema({
                                                               { "op", stringSchema(1) },
                                                               { "args", objectSchema({}, {}, true) }
                                                           },
                                                           { "op" }),
                                                           1, 500) }
                                  },
                                  { "ops" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleBatchApply(service, args);
                     },
                     true });

    list.push_back({ "clip.createAudio", "Create Audio Clip", "reversible", "document",
                     withAnyOf(objectSchema({
                                   { "trackId", stringSchema(1) },
                                   { "file", stringSchema(1) },
                                   { "name", stringSchema(1) },
                                   { "start", positionUnionSchema() },
                                   { "startBeat", numberSchema(0.0) }
                               },
                               { "trackId", "file" }),
                               { requiredBranch({ "start" }),
                                 requiredBranch({ "startBeat" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleClipCreateAudio(service, args);
                     } });

    list.push_back({ "clip.move", "Move Clip", "reversible", "document",
                     withAnyOf(objectSchema({
                                   { "clipId", stringSchema(1) },
                                   { "start", positionUnionSchema() },
                                   { "startBeat", numberSchema(0.0) }
                               },
                               { "clipId" }),
                               { requiredBranch({ "start" }),
                                 requiredBranch({ "startBeat" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleClipMove(service, args);
                     } });

    list.push_back({ "clip.trim", "Trim Clip", "reversible", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) },
                                      { "lengthBeats", numberSchema(0.001) }
                                  },
                                  { "clipId", "lengthBeats" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleClipTrim(service, args);
                     } });

    list.push_back({ "clip.split", "Split Clip", "reversible", "document",
                     withAnyOf(objectSchema({
                                   { "clipId", stringSchema(1) },
                                   { "at", positionUnionSchema() },
                                   { "atBeat", numberSchema(0.0) }
                               },
                               { "clipId" }),
                               { requiredBranch({ "at" }),
                                 requiredBranch({ "atBeat" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleClipSplit(service, args);
                     } });

    list.push_back({ "clip.join", "Join Regions", "reversible", "document",
                     objectSchema({ { "clipIds", arraySchema(stringSchema(1), 2) } }, { "clipIds" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleClipJoin(service, args);
                     } });

    list.push_back({ "clip.delete", "Delete Clip", "destructive", "document",
                     objectSchema({ { "clipId", stringSchema(1) } }, { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleClipDelete(service, args);
                     } });

    list.push_back({ "midi.removeNotes", "Remove MIDI Notes", "reversible", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) },
                                      { "pitches", arraySchema(integerSchema(0, 127)) },
                                      { "all", booleanSchema() }
                                  },
                                  { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMidiRemoveNotes(service, args);
                     } });

    list.push_back({ "midi.transpose", "Transpose MIDI Notes", "reversible", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) },
                                      { "semitones", integerSchema(-48, 48) }
                                  },
                                  { "clipId", "semitones" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMidiTranspose(service, args);
                     } });

    list.push_back({ "midi.quantize", "Quantize MIDI Notes", "reversible", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) },
                                      { "gridBeats", numberSchema(0.0001) }
                                  },
                                  { "clipId", "gridBeats" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMidiQuantize(service, args);
                     } });

    list.push_back({ "midi.clean", "Clean MIDI Notes", "reversible", "document",
                     objectSchema({
                                      { "clipId", stringSchema(1) },
                                      { "removeShorterThanMs", numberSchema(1.0, 1000.0) },
                                      { "gridBeats", numberSchema(0.0001) },
                                      { "quantizeStrength", numberSchema(0.0, 1.0) },
                                      { "swing", numberSchema(0.0, 1.0) },
                                      { "resolveOverlaps", enumSchema("string", { "trim", "merge" }) },
                                      { "velocityMin", integerSchema(1, 127) },
                                      { "velocityMax", integerSchema(1, 127) },
                                      { "velocitySmooth", numberSchema(0.0, 1.0) },
                                      { "pitchBendThresholdCents", numberSchema(0.0, 200.0) }
                                  },
                                  { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMidiClean(service, args);
                     } });

    list.push_back({ "tempo.add", "Add Tempo Change", "reversible", "document",
                     withAnyOf(objectSchema({
                                   { "bpm", numberSchema(20.0, 300.0) },
                                   { "curve", numberSchema(-1.0, 1.0) },
                                   { "at", positionUnionSchema() },
                                   { "beat", numberSchema(0.0) }
                               },
                               { "bpm" }),
                               { requiredBranch({ "at" }),
                                 requiredBranch({ "beat" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleTempoAdd(service, args);
                     } });

    list.push_back({ "tempo.set", "Set Tempo Change", "reversible", "document",
                     objectSchema({
                                   { "bpm", numberSchema(20.0, 300.0) },
                                   { "curve", numberSchema(-1.0, 1.0) },
                                   { "index", integerSchema(0) },
                                   { "at", positionUnionSchema() },
                                   { "beat", numberSchema(0.0) }
                               },
                               { "bpm" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleTempoSet(service, args);
                     } });

    list.push_back({ "tempo.remove", "Remove Tempo Change", "reversible", "document",
                     withAnyOf(objectSchema({
                                   { "index", integerSchema(0) },
                                   { "at", positionUnionSchema() },
                                   { "beat", numberSchema(0.0) }
                               }),
                               { requiredBranch({ "index" }),
                                 requiredBranch({ "at" }),
                                 requiredBranch({ "beat" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleTempoRemove(service, args);
                     } });

    list.push_back({ "tempo.signatureAdd", "Add Time Signature", "reversible", "document",
                     withAnyOf(objectSchema({
                                   { "numerator", integerSchema(1, 32) },
                                   { "denominator", intEnumSchema({ 1, 2, 4, 8, 16, 32 }) },
                                   { "at", positionUnionSchema() },
                                   { "bar", integerSchema(1) }
                               },
                               { "numerator", "denominator" }),
                               { requiredBranch({ "at" }),
                                 requiredBranch({ "bar" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleTempoSignatureAdd(service, args);
                     } });

    list.push_back({ "cycle.set", "Set Cycle Range", "runtime", "runtime",
                     objectSchema({
                                      { "start", positionUnionSchema() },
                                      { "end", positionUnionSchema() },
                                      { "enabled", booleanSchema() }
                                  },
                                  { "start", "end" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleCycleSet(service, args);
                     } });

    list.push_back({ "cycle.toggle", "Toggle Cycle", "runtime", "runtime",
                     objectSchema({ { "enabled", booleanSchema() } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleCycleToggle(service, args);
                     } });

    list.push_back({ "punch.get", "Get Punch Settings", "read", "runtime",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePunchGet(service, args);
                     } });

    list.push_back({ "punch.setAllowQuickPunchIn", "Allow Quick Punch-In", "runtime", "document",
                     objectSchema({ { "enabled", booleanSchema() } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePunchSetAllowQuickPunchIn(service, args);
                     },
                     false,
                     false });

    list.push_back({ "marker.rename", "Rename Section or Marker", "reversible", "document",
                     objectSchema({
                                      { "markerId", integerSchema(1) },
                                      { "name", stringSchema(1) }
                                  },
                                  { "markerId", "name" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMarkerRename(service, args);
                     } });

    list.push_back({ "marker.setColor", "Set Section or Marker Colour", "reversible", "document",
                     objectSchema({
                                      { "markerId", integerSchema(1) },
                                      { "argb", integerSchema(0) }
                                  },
                                  { "markerId", "argb" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMarkerSetColor(service, args);
                     } });

    list.push_back({ "marker.setNotes", "Set Section or Marker Notes", "reversible", "document",
                     objectSchema({
                                      { "markerId", integerSchema(1) },
                                      { "text", stringSchema(0) }
                                  },
                                  { "markerId", "text" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMarkerSetNotes(service, args);
                     } });

    list.push_back({ "marker.gotoByNumber", "Go to Section or Marker", "runtime", "runtime",
                     objectSchema({ { "number", integerSchema(1, 9) } }, { "number" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMarkerGotoNumber(service, args);
                     } });

    list.push_back({ "marker.setLaneVisible", "Show or Hide Sections", "reversible", "document",
                     objectSchema({ { "visible", booleanSchema() } }, { "visible" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMarkerSetLaneVisible(service, args);
                     } });

    list.push_back({ "marker.move", "Move Section or Marker", "reversible", "document",
                     withAnyOf(objectSchema({
                                   { "markerId", integerSchema(1) },
                                   { "start", positionUnionSchema() },
                                   { "startBeat", numberSchema(0.0) }
                               },
                               { "markerId" }),
                               { requiredBranch({ "start" }),
                                 requiredBranch({ "startBeat" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMarkerMove(service, args);
                     } });

    list.push_back({ "marker.resize", "Set Section Length", "reversible", "document",
                     objectSchema({
                                      { "markerId", integerSchema(1) },
                                      { "lengthBeats", numberSchema(0.0) }
                                  },
                                  { "markerId", "lengthBeats" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMarkerResize(service, args);
                     } });

    list.push_back({ "marker.remove", "Remove Section or Marker", "reversible", "document",
                     objectSchema({ { "markerId", integerSchema(1) } }, { "markerId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMarkerRemove(service, args);
                     } });

    list.push_back({ "marker.gotoNext", "Go to Next Section or Marker", "runtime", "runtime",
                     objectSchema({ { "fromBeat", numberSchema(0.0) } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMarkerGoto(service, args, true);
                     } });

    list.push_back({ "marker.gotoPrevious", "Go to Previous Section or Marker", "runtime", "runtime",
                     objectSchema({ { "fromBeat", numberSchema(0.0) } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMarkerGoto(service, args, false);
                     } });

    list.push_back({ "marker.cycleToMarker", "Cycle a Section", "runtime", "runtime",
                     objectSchema({ { "markerId", integerSchema(1) } }, { "markerId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMarkerCycleTo(service, args);
                     } });

    list.push_back({ "marker.list", "List Sections and Markers", "read", "document",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleMarkerList(service, args);
                     } });

    list.push_back({ "chord.add", "Add Chord", "reversible", "document",
                     withAnyOf(objectSchema({
                                   { "name", stringSchema(1) },
                                   { "start", positionUnionSchema() },
                                   { "bar", integerSchema(1) },
                                   { "lengthBeats", numberSchema(0.25) }
                               },
                               { "name" }),
                               { requiredBranch({ "start" }),
                                 requiredBranch({ "bar" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleChordAdd(service, args);
                     } });

    list.push_back({ "chord.write", "Write Chords", "reversible", "document",
                     objectSchema({ { "chords", stringSchema(1) },
                                    { "bar", integerSchema(1) },
                                    { "bars", integerSchema(1) } },
                                  { "chords", "bar" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleChordWrite(service, args);
                     } });

    list.push_back({ "chord.repeat", "Repeat Chords", "reversible", "document",
                     objectSchema({ { "fromBar", integerSchema(1) },
                                    { "toBar", integerSchema(1) },
                                    { "atBar", integerSchema(1) },
                                    { "untilBar", integerSchema(1) } },
                                  { "fromBar", "toBar", "atBar", "untilBar" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleChordRepeat(service, args);
                     } });

    list.push_back({ "chord.set", "Set Chord", "reversible", "document",
                     objectSchema({
                                      { "chordId", stringSchema(1) },
                                      { "clipId", stringSchema(1) },
                                      { "name", stringSchema(1) },
                                      { "lengthBeats", numberSchema(0.25) }
                                  },
                                  { "name" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleChordSet(service, args);
                     } });

    list.push_back({ "chord.remove", "Remove Chord", "reversible", "document",
                     objectSchema({
                                      { "chordId", stringSchema(1) },
                                      { "clipId", stringSchema(1) }
                                  }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleChordRemove(service, args);
                     } });

    list.push_back({ "chord.list", "List Chords", "read", "document",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleChordList(service, args);
                     } });

    list.push_back({ "plugin.listCatalog", "List Plugins", "read", "document",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePluginListCatalog(service, args);
                     } });

    list.push_back({ "plugin.insert", "Insert Plugin", "reversible", "document",
                     objectSchema({
                                      { "trackId", stringSchema(1) },
                                      { "type", enumSchema("string", { "builtin", "vst3" }) },
                                      { "xmlTypeName", stringSchema(1) },
                                      { "id", stringSchema(1) },
                                      { "name", stringSchema(1) },
                                      { "uniqueId", integerSchema(0) },
                                      { "insertIndex", integerSchema(-1) }
                                  },
                                  { "trackId", "type" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePluginInsert(service, args);
                     } });

    list.push_back({ "plugin.listParams", "List Plugin Parameters", "read", "document",
                     objectSchema({ { "pluginId", stringSchema(1) } }, { "pluginId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePluginListParams(service, args);
                     } });

    list.push_back({ "plugin.setParams", "Set Plugin Parameters", "reversible", "document",
                     objectSchema({
                                      { "pluginId", stringSchema(1) },
                                      { "params", arraySchema(objectSchema({
                                                                  { "id", stringSchema(1) },
                                                                  { "value", numberSchema() },
                                                                  { "normalised", numberSchema(0.0, 1.0) }
                                                              },
                                                              { "id" }),
                                                              1) }
                                  },
                                  { "pluginId", "params" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePluginSetParams(service, args);
                     } });

    list.push_back({ "plugin.listPresets", "List Plugin Presets", "read", "document",
                     objectSchema({
                                      { "pluginId", stringSchema(1) },
                                      { "query", stringSchema(0) },
                                      { "category", stringSchema(0) },
                                      { "limit", integerSchema(1, 200) },
                                      { "offset", integerSchema(0) }
                                  },
                                  { "pluginId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePluginListPresets(service, args);
                     } });

    list.push_back({ "plugin.loadPreset", "Load Plugin Preset", "reversible", "document",
                     objectSchema({
                                      { "pluginId", stringSchema(1) },
                                      { "presetId", stringSchema(1) }
                                  },
                                  { "pluginId", "presetId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePluginLoadPreset(service, args);
                     } });

    list.push_back({ "plugin.bypass", "Bypass Plugin", "reversible", "document",
                     objectSchema({
                                      { "pluginId", stringSchema(1) },
                                      { "enabled", booleanSchema() }
                                  },
                                  { "pluginId", "enabled" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePluginBypass(service, args);
                     } });

    list.push_back({ "plugin.remove", "Remove Plugin", "destructive", "document",
                     objectSchema({ { "pluginId", stringSchema(1) } }, { "pluginId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePluginRemove(service, args);
                     } });

    list.push_back({ "library.listPatches", "List Channel Strip Patches", "read", "document",
                     objectSchema({
                                      { "category", stringSchema(0) },
                                      { "query", stringSchema(0) },
                                      { "trackType", stringSchema(0) }
                                  },
                                  {}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleLibraryListPatches(service, args);
                     } });

    list.push_back({ "library.loadPatch", "Load Channel Strip Patch", "reversible", "document",
                     objectSchema({
                                      { "trackId", stringSchema(1) },
                                      { "patchId", stringSchema(1) },
                                      { "preserveClips", booleanSchema() }
                                  },
                                  { "trackId", "patchId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleLibraryLoadPatch(service, args);
                     } });

    list.push_back({ "comment.add", "Add Comment", "reversible", "document",
                     objectSchema({
                                      { "body", stringSchema(1) },
                                      { "author", stringSchema(0) },
                                      { "anchor", objectSchema({}, {}, true) }
                                  },
                                  { "body" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleCommentAdd(service, args);
                     },
                     false,
                     false });

    list.push_back({ "comment.list", "List Comments", "read", "document",
                     objectSchema({
                                      { "filter", enumSchema("string", { "all", "open", "resolved" }) }
                                  }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleCommentList(service, args);
                     } });

    list.push_back({ "comment.reply", "Reply to Comment", "reversible", "document",
                     objectSchema({
                                      { "id", stringSchema(1) },
                                      { "body", stringSchema(1) },
                                      { "author", stringSchema(0) }
                                  },
                                  { "id", "body" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleCommentReply(service, args);
                     },
                     false,
                     false });

    list.push_back({ "comment.resolve", "Resolve Comment", "reversible", "document",
                     objectSchema({ { "id", stringSchema(1) } }, { "id" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleCommentResolve(service, args);
                     },
                     false,
                     false });

    list.push_back({ "comment.reopen", "Reopen Comment", "reversible", "document",
                     objectSchema({ { "id", stringSchema(1) } }, { "id" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleCommentReopen(service, args);
                     },
                     false,
                     false });

    list.push_back({ "comment.delete", "Delete Comment", "reversible", "document",
                     objectSchema({ { "id", stringSchema(1) } }, { "id" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleCommentDelete(service, args);
                     },
                     false,
                     false });

    // Stream-owned command modules. Each one appends its specs here, so routine
    // stream work never edits this shared file.
    appendLibrarySpecs(list);
    appendPluginHostingSpecs(list);
    appendEngineMaintenanceSpecs(list);
    appendChordIdSpecs(list);
    appendAudioToMidiSpecs(list);
    appendWorkflowSpecs(list);
    appendSmartControlSpecs(list);
    appendKomitesLiveSpecs(list);
    appendArrangementSpecs(list);
    appendSoundSpecs(list);
    appendRehearsalSpecs(list);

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
    impl->dryRunCall = dryRun;
    impl->confirmedCall = confirmed;
    impl->callExpectedRevision = expectedRevision;

    if (requestId.isNotEmpty())
    {
        juce::String storedOp;
        std::optional<CommandResult> stored;

        {
            const juce::ScopedLock lockGuard(impl->lock);
            const auto found = impl->idempotentResults.find(requestId);

            if (found != impl->idempotentResults.end())
            {
                storedOp = found->second.op;
                stored = found->second.result;
            }
        }

        if (stored.has_value())
        {
            if (storedOp == id)
                return *stored;

            auto result = rejectedResult("rejected.bad_args",
                                         "requestId was already used for " + storedOp);
            const auto* reusedSpec = findSpec(id);
            result.requestId = requestId;
            result.stateClass = reusedSpec != nullptr ? reusedSpec->stateClass : juce::String("document");
            result.revision = currentRevision();
            result.undoDepth = undoDepthOf(session.getEdit());
            result.redoDepth = redoDepthOf(session.getEdit());
            return result;
        }
    }

    auto remember = [this, &requestId, &id, dryRun](const CommandResult& result) {
        if (requestId.isEmpty() || dryRun || result.status == "needs_confirmation"
            || isTransientErrorCode(result.errorCode))
            return;

        // Reads are not remembered: replaying one has no side effect to prevent, and
        // session.checkout alone can pin a full edit XML per request.
        const auto* cachedSpec = findSpec(id);

        if (cachedSpec == nullptr || cachedSpec->safetyClass == "read")
            return;

        const auto storedBytes = static_cast<std::size_t>(
            juce::JSON::toString(result.toVar()).getNumBytesAsUTF8())
                                 + static_cast<std::size_t>(requestId.getNumBytesAsUTF8());

        // A single result larger than the whole budget would evict everything and still not fit.
        if (storedBytes > Impl::maxIdempotentBytes)
            return;

        const juce::ScopedLock lockGuard(impl->lock);

        const auto existing = impl->idempotentResults.find(requestId);

        if (existing != impl->idempotentResults.end())
        {
            impl->idempotentBytes -= existing->second.bytes;
            impl->idempotentResults.erase(existing);
        }
        else
        {
            impl->idempotentOrder.push_back(requestId);
        }

        // Oldest first, so a long session keeps the newest retries.
        while (!impl->idempotentOrder.empty()
               && (impl->idempotentOrder.size() > Impl::maxIdempotentEntries
                   || impl->idempotentBytes + storedBytes > Impl::maxIdempotentBytes))
        {
            const auto oldest = impl->idempotentOrder.front();
            impl->idempotentOrder.pop_front();

            const auto found = impl->idempotentResults.find(oldest);

            if (found != impl->idempotentResults.end())
            {
                impl->idempotentBytes -= found->second.bytes;
                impl->idempotentResults.erase(found);
            }
        }

        impl->idempotentResults[requestId] = { id, result, storedBytes };
        impl->idempotentBytes += storedBytes;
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

    if (dryRun && spec->safetyClass != "read" && ! spec->handlesDryRun)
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

    // A document change is one undo step (its notification is flushed below) or, when it made
    // none, one explicit bump. Batches settle once for the whole batch, so inner ops skip this.
    const bool settlesDocument = spec->stateClass == "document"
                                 && spec->safetyClass != "read"
                                 && ! dryRun
                                 && ! undo::isBatchActive();

    // L7: the undo step a top-level document command or batch.apply makes belongs to the agent.
    // history.undo and history.redo manage the ledger themselves. The history position before
    // the handler also tells settleDocumentRevision whether anything changed at all.
    const bool recordsAgentStep = settlesDocument && spec->id != "history.undo" && spec->id != "history.redo";
    const auto historyBefore = settlesDocument
                                   ? undo::makeHistoryPositionSignature(session.getEdit().getUndoManager())
                                   : juce::String();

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

    if (settlesDocument
        && (result.status == "applied" || result.status == "applied_verified"))
        settleDocumentRevision(session, revisionNow, historyBefore);

    if (recordsAgentStep
        && (result.status == "applied" || result.status == "applied_verified"))
        recordAgentCommand(historyBefore);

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

bool CommandService::isInBatch() const
{
    return undo::isBatchActive();
}

void CommandService::recordAgentCommand(const juce::String& historyBefore)
{
    auto& undoManager = session.getEdit().getUndoManager();

    if (undo::makeHistoryPositionSignature(undoManager) == historyBefore || ! undoManager.canUndo())
        return;

    const auto stepId = newestUndoStepId(undoManager);
    const juce::ScopedLock lockGuard(impl->lock);

    if (std::find(impl->agentStepIds.begin(), impl->agentStepIds.end(), stepId) != impl->agentStepIds.end())
        return;

    impl->agentStepIds.push_back(stepId);

    while (impl->agentStepIds.size() > Impl::maxAgentStepIds)
        impl->agentStepIds.pop_front();
}

bool CommandService::isNewestUndoStepAgents() const
{
    // Membership, not position: a human undo and redo that brings an agent step back to the top
    // makes it undoable by the agent again (same name), which is intended. A step the human made
    // has a name the ledger never saw. Names of steps that left the history are never reused.
    const auto stepId = newestUndoStepId(session.getEdit().getUndoManager());

    if (stepId.isEmpty())
        return false;

    const juce::ScopedLock lockGuard(impl->lock);
    return undo::isRequestTitle(stepId)
           || std::find(impl->agentStepIds.begin(), impl->agentStepIds.end(), stepId) != impl->agentStepIds.end();
}

bool CommandService::isDryRunCall() const
{
    return impl->dryRunCall;
}

bool CommandService::wasConfirmedCall() const
{
    return impl->confirmedCall;
}

std::uint64_t CommandService::getRevision() const
{
    return currentRevision();
}

std::size_t CommandService::idempotentCacheEntriesForTest() const
{
    const juce::ScopedLock lockGuard(impl->lock);
    return impl->idempotentResults.size();
}

std::size_t CommandService::idempotentCacheBytesForTest() const
{
    const juce::ScopedLock lockGuard(impl->lock);
    return impl->idempotentBytes;
}

std::size_t CommandService::backgroundJobCountForTest() const
{
    const juce::ScopedLock lockGuard(impl->lock);
    return impl->jobs.size();
}

std::size_t CommandService::unjoinedBackgroundThreadsForTest() const
{
    const juce::ScopedLock lockGuard(impl->lock);
    std::size_t count = 0;

    for (const auto& entry : impl->jobs)
        if (entry.second != nullptr && entry.second->thread.joinable())
            ++count;

    return count;
}

std::optional<std::uint64_t> CommandService::getCallExpectedRevision() const
{
    return impl->callExpectedRevision;
}

std::uint64_t CommandService::currentRevision() const
{
    // The document revision lives in the session, so /command and /mcp agree.
    session.flushPendingDocumentChanges();
    return session.getDocumentRevision();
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

    if (edit.getTransport().isRecording())
        return rejectedResult("rejected.busy", "Stop recording before you export.");

    impl->pruneFinishedJobs();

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

    if (requestedRange.has_value()) {
        const double rangeSeconds = requestedRange->getLength().inSeconds();
        const double limitSeconds = maxAnalysisRangeSeconds(edit);

        if (! std::isfinite(rangeSeconds) || rangeSeconds > limitSeconds)
            return badArgsResult("the render range is too long; it may be at most "
                                     + juce::String(juce::roundToInt(limitSeconds))
                                     + " seconds.",
                                 rangeName == "selection" && hasArg(args, "endSeconds")
                                     ? "endSeconds"
                                     : "range");
    }

    const auto formatName = argValue(args, "format").toString();
    ExportSettings::Format format = ExportSettings::Format::wav;

    if (formatName == "wav")       format = ExportSettings::Format::wav;
    else if (formatName == "aiff") format = ExportSettings::Format::aiff;
    else if (formatName == "flac") format = ExportSettings::Format::flac;
    else if (formatName == "mp3")  format = ExportSettings::Format::mp3;
    else if (formatName == "m4a" || formatName == "aac")
        format = ExportSettings::Format::aacM4a;
    else return badArgsResult("format must be wav, aiff, flac, mp3 or m4a", "format");

    const int bitDepth = hasArg(args, "bitDepth")
                             ? static_cast<int>(argValue(args, "bitDepth"))
                             : 24;

    if (format == ExportSettings::Format::flac && (bitDepth == 8 || bitDepth == 32))
        return badArgsResult("flac supports 16 or 24 bit", "bitDepth");

    if (format == ExportSettings::Format::aacM4a && bitDepth != 16)
        return badArgsResult("m4a encodes 16 bit audio", "bitDepth");

    const auto path = argValue(args, "path").toString();

    if (path.isEmpty())
        return badArgsResult("path is required", "path");

    juce::File destination;

    if (! resolveAgentOutputPath(path, destination))
        return outsideAgentOutputResult("render.export", "path");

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

    if (hasArg(args, "sampleRate"))
        settings.sampleRate = static_cast<double>(argValue(args, "sampleRate"));

    if (hasArg(args, "bitrateKbps"))
        settings.mp3BitrateKbps = static_cast<int>(argValue(args, "bitrateKbps"));

    if (hasArg(args, "vbr"))
        settings.vbr = static_cast<bool>(argValue(args, "vbr"));

    const auto ditherName = argValue(args, "dither").toString().trim().toLowerCase();

    if (ditherName == "tpdf")
        settings.ditherMode = ExportSettings::DitherMode::tpdf;
    else if (ditherName == "powr1" || ditherName == "pow-r 1")
        settings.ditherMode = ExportSettings::DitherMode::powr1;
    else if (ditherName == "powr2" || ditherName == "pow-r 2")
        settings.ditherMode = ExportSettings::DitherMode::powr2;
    else if (ditherName == "powr3" || ditherName == "pow-r 3")
        settings.ditherMode = ExportSettings::DitherMode::powr3;

    settings.dither = settings.ditherMode != ExportSettings::DitherMode::none
                      && settings.bitDepth <= 16;

    const auto resolvedRange = ExportController(edit).resolveRange(requestedRange);

    // One render at a time across the session, shared with the UI bounce and the async export.
    if (! session.tryClaimRender())
        return rejectedResult("rejected.busy", "A render is already running. Wait for it or cancel it.");

    std::shared_ptr<Impl::RenderJob> job;
    juce::String jobId;

    {
        const juce::ScopedLock lockGuard(impl->lock);
        jobId = "render-" + juce::String(impl->nextJobNumber++);
        job = std::make_shared<Impl::RenderJob>();
        job->id = jobId;
        job->op = "render.export";
        job->path = destination.getFullPathName();
        job->startedAtMs = juce::Time::currentTimeMillis();
        job->holdsRenderClaim = true;
        impl->jobs[jobId] = job;
    }

    auto* editPointer = &edit;
    auto* sessionPointer = &session;

    // The worker waits on the gate until its exit status is registered, so a cancel is never lost.
    auto startGate = std::make_shared<juce::WaitableEvent>();

    try
    {
        job->thread = std::thread([job, startGate, editPointer, sessionPointer, settings, destination]() {
            startGate->wait();

            ExportController exporter(*editPointer);
            const auto outcome = exporter.exportTo(
                destination,
                settings,
                [job](float progress) {
                    job->progress.store(juce::jlimit(0.0f, 1.0f, progress),
                                        std::memory_order_relaxed);
                },
                [job] {
                    return job->cancelRequested.load(std::memory_order_acquire)
                           || (te::isCurrentThreadSupplyingExitStatus()
                               && te::shouldCurrentThreadExit());
                });

            const bool cancelled = job->cancelRequested.load(std::memory_order_acquire)
                                   || outcome.error == "Export cancelled"
                                   || (te::isCurrentThreadSupplyingExitStatus()
                                       && te::shouldCurrentThreadExit());

            if (cancelled) {
                job->cancelled = true;
                job->success = false;
                job->error = "Render cancelled.";

                for (const auto& file : outcome.files)
                    if (file.existsAsFile())
                        file.deleteFile();

                if (destination.existsAsFile())
                    destination.deleteFile();

                job->files.clear();
            } else {
                job->success = outcome.success;
                job->error = outcome.error;

                for (const auto& file : outcome.files)
                    job->files.add(file.getFullPathName());

                if (outcome.success) {
                    job->finalPath = destination.getFullPathName();
                    job->turnedDownDb = outcome.turnedDownDb;
                    job->progress.store(1.0f, std::memory_order_relaxed);
                }
            }

            if (job->holdsRenderClaim) {
                sessionPointer->releaseRenderClaim();
                job->holdsRenderClaim = false;
            }

            job->finishedAtMs.store(juce::Time::currentTimeMillis(),
                                    std::memory_order_relaxed);
            job->running.store(false, std::memory_order_release);
        });

        job->exitStatus.emplace(job->thread.get_id());
        startGate->signal();
    }
    catch (const std::exception& exception)
    {
        job->running.store(false, std::memory_order_release);

        if (job->holdsRenderClaim) {
            session.releaseRenderClaim();
            job->holdsRenderClaim = false;
        }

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
    impl->pruneFinishedJobs();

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
    const auto state = job->stateFor(running);

    auto readback = makeObject();
    setProp(readback, "jobId", jobId);
    setProp(readback, "op", job->op);
    setProp(readback, "state", state);
    setProp(readback, "progress", job->progressFor(running));
    setProp(readback, "path", job->path);
    setProp(readback, "elapsedMs", job->elapsedMsFor(running));
    setProp(readback, "success", ! running && job->success && ! job->cancelled);
    setProp(readback, "cancelled", ! running && job->cancelled);
    setProp(readback, "error", running ? juce::String() : job->error);

    if (! running && job->success && ! job->cancelled)
    {
        setProp(readback, "finalPath", job->finalPath);
        if (job->turnedDownDb > 0.0)
            setProp(readback, "turnedDownDb", job->turnedDownDb);
        setProp(readback, "files", juce::var(job->files));
        if (! job->resultReadback.isVoid())
            setProp(readback, "result", job->resultReadback);
    }

    CommandResult result;
    result.status = "runtime";
    result.readback = readback;

    // A finished job's status is delivered once; its thread is joined and the record
    // is released so a long session does not keep thread handles or result readbacks.
    if (! running)
        impl->retireJob(jobId, job);

    return result;
}

CommandResult CommandService::cancelRenderCommand(const juce::var& args)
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

    if (! job->running.load(std::memory_order_acquire))
        return rejectedResult("rejected.no_op", "The render job has already finished.");

    job->cancelRequested.store(true, std::memory_order_release);

    if (job->thread.joinable())
        te::signalThreadShouldExit(job->thread.get_id());

    auto readback = makeObject();
    setProp(readback, "jobId", jobId);
    setProp(readback, "state", "cancelling");

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

CommandResult CommandService::listJobsCommand(const juce::var&)
{
    std::vector<std::pair<juce::int64, std::shared_ptr<Impl::RenderJob>>> entries;

    {
        const juce::ScopedLock lockGuard(impl->lock);

        for (const auto& entry : impl->jobs)
            if (entry.second != nullptr)
                entries.push_back({ entry.second->startedAtMs, entry.second });
    }

    std::stable_sort(entries.begin(), entries.end(),
                     [](const auto& a, const auto& b) { return a.first < b.first; });

    auto jobsArray = makeArray();

    for (const auto& entry : entries) {
        const auto& job = entry.second;
        const bool running = job->running.load(std::memory_order_acquire);
        auto item = makeObject();
        setProp(item, "jobId", job->id);
        setProp(item, "op", job->op);
        setProp(item, "state", job->stateFor(running));
        setProp(item, "progress", job->progressFor(running));
        setProp(item, "path", job->path);
        setProp(item, "elapsedMs", job->elapsedMsFor(running));
        addToArray(jobsArray, item);
    }

    auto readback = makeObject();
    setProp(readback, "jobs", jobsArray);

    CommandResult result;
    result.status = "runtime";
    result.readback = readback;
    return result;
}

CommandResult CommandService::startBackgroundJob(const juce::String& opName,
                                                 const juce::String& pathLabel,
                                                 bool claimRender,
                                                 std::function<CommandResult()> work,
                                                 std::shared_ptr<te::Edit> ownedEdit)
{
    return startBackgroundJob(opName, pathLabel, claimRender,
                              [work = std::move(work)](const BackgroundJobContext&) {
                                  return work();
                              },
                              std::move(ownedEdit));
}

std::shared_ptr<te::Edit> CommandService::createRenderEditCopy(juce::String* error)
{
    return makeRenderEditCopy(session, error);
}

CommandResult CommandService::startBackgroundJob(const juce::String& opName,
                                                 const juce::String& pathLabel,
                                                 bool claimRender,
                                                 std::function<CommandResult(const BackgroundJobContext&)> work,
                                                 std::shared_ptr<te::Edit> ownedEdit)
{
    impl->pruneFinishedJobs();

    if (claimRender && ! session.tryClaimRender())
        return rejectedResult("rejected.busy", "A render is already running. Wait for it or cancel it.");

    if (claimRender)
        session.getPluginHostManager().suspendLowLatencyBypass(session.getEdit());

    std::shared_ptr<Impl::RenderJob> job;
    juce::String jobId;

    {
        const juce::ScopedLock lockGuard(impl->lock);
        jobId = "job-" + juce::String(impl->nextJobNumber++);
        job = std::make_shared<Impl::RenderJob>();
        job->id = jobId;
        job->op = opName;
        job->path = pathLabel;
        job->startedAtMs = juce::Time::currentTimeMillis();
        job->holdsRenderClaim = claimRender;
        job->ownedEdit = std::move(ownedEdit);
        impl->jobs[jobId] = job;
    }

    auto* sessionPointer = &session;
    auto aliveToken = impl->aliveToken;
    auto startGate = std::make_shared<juce::WaitableEvent>();
    // A result that changes the song later belongs to the request that asked for it.
    const int aurisRequest = session.getAurisRequests().changing();

    try
    {
        job->thread = std::thread([job, startGate, sessionPointer, claimRender, aliveToken, aurisRequest,
                                   work = std::move(work)]() {
            startGate->wait();

            CommandResult outcome;
            try
            {
                BackgroundJobContext context;
                context.cancelFlag = &job->cancelRequested;
                context.cancelled = [job] {
                    if (job->cancelRequested.load(std::memory_order_acquire))
                        return true;
                    if (te::isCurrentThreadSupplyingExitStatus() && te::shouldCurrentThreadExit())
                        return true;
                    if (auto* thread = juce::Thread::getCurrentThread())
                        return thread->threadShouldExit();
                    return false;
                };
                context.setProgress = [job](float progress) {
                    job->progress.store(juce::jlimit(0.0f, 1.0f, progress),
                                        std::memory_order_relaxed);
                };

                if (aurisRequest != 0)
                    context.runForRequest = [sessionPointer, aurisRequest](const std::function<void()>& change) {
                        const AurisRequests::Step step(sessionPointer->getAurisRequests(), aurisRequest);
                        change();
                    };

                outcome = work(context);
            }
            catch (const std::exception& exception)
            {
                outcome = rejectedResult("rejected.runtime", exception.what());
            }
            catch (...)
            {
                outcome = rejectedResult("rejected.runtime", "Background job failed.");
            }

            const bool cancelled = job->cancelRequested.load(std::memory_order_acquire)
                                   || (te::isCurrentThreadSupplyingExitStatus()
                                       && te::shouldCurrentThreadExit())
                                   || outcome.errorCode == "rejected.cancelled";

            if (cancelled) {
                job->cancelled = true;
                job->success = false;
                job->error = outcome.errorMessage.isNotEmpty() ? outcome.errorMessage
                                                               : juce::String("Cancelled.");
            } else {
                job->success = (outcome.status == "applied" || outcome.status == "applied_verified" || outcome.status == "runtime");
                job->error = outcome.errorMessage;
            }

            job->resultReadback = outcome.readback;
            if (job->success)
                job->progress.store(1.0f, std::memory_order_relaxed);

            if (job->holdsRenderClaim) {
                if (claimRender)
                    juce::MessageManager::callAsync([sessionPointer, aliveToken]() {
                        if (aliveToken->load(std::memory_order_acquire))
                            sessionPointer->getPluginHostManager().resumeLowLatencyBypass();
                    });
                sessionPointer->releaseRenderClaim();
                job->holdsRenderClaim = false;
            }

            job->finishedAtMs.store(juce::Time::currentTimeMillis(),
                                    std::memory_order_relaxed);
            job->running.store(false, std::memory_order_release);
        });

        job->exitStatus.emplace(job->thread.get_id());
        startGate->signal();
    }
    catch (const std::exception& exception)
    {
        job->running.store(false, std::memory_order_release);

        if (job->holdsRenderClaim) {
            if (claimRender)
                session.getPluginHostManager().resumeLowLatencyBypass();
            session.releaseRenderClaim();
            job->holdsRenderClaim = false;
        }

        {
            const juce::ScopedLock lockGuard(impl->lock);
            impl->jobs.erase(jobId);
        }

        return rejectedResult("rejected.busy",
                              juce::String("Could not start the background job: ") + exception.what());
    }

    auto entry = appliedEntry(opName);
    setProp(entry, "jobId", jobId);

    auto readback = makeObject();
    setProp(readback, "jobId", jobId);
    setProp(readback, "state", "running");
    setProp(readback, "progress", 0.0);

    CommandResult result;
    result.status = "applied";
    result.applied.add(entry);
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
