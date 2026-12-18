#include "engine/commands/CommandModules.h"

#include "engine/AudioSession.h"
#include "engine/RehearsalController.h"
#include "engine/commands/CommandSchemaHelpers.h"

namespace kantus {

namespace {

using namespace commands;

juce::String stateName(RehearsalController::State state)
{
    switch (state) {
        case RehearsalController::State::idle: return "idle";
        case RehearsalController::State::starting: return "starting";
        case RehearsalController::State::rehearsing: return "rehearsing";
        case RehearsalController::State::finishing: return "finishing";
    }

    return "idle";
}

juce::var stringArrayVar(const juce::StringArray& values)
{
    auto array = makeArray();
    for (const auto& value : values)
        addToArray(array, value);
    return array;
}

juce::var rehearsalStatusReadback(const RehearsalController& controller)
{
    const auto status = controller.getStatus();
    auto readback = makeObject();
    setProp(readback, "state", stateName(status.state));
    setProp(readback, "startBeat", status.startBeat);
    setProp(readback, "endBeat", status.endBeat);
    setProp(readback, "lap", status.lap);
    setProp(readback, "fraction", status.fraction);
    setProp(readback, "pendingKeep", status.pendingKeep);
    setProp(readback, "markedLap", status.markedLap);
    setProp(readback, "inputTrackIds", stringArrayVar(status.inputTrackIds));
    setProp(readback, "playerTrackIds", stringArrayVar(status.playerTrackIds));

    if (status.last.has_value()) {
        auto last = makeObject();
        setProp(last, "reason", status.last->reason);
        setProp(last, "keptLap", status.last->keptLap);
        setProp(last, "laps", status.last->laps);
        setProp(last, "tracksSelected", status.last->tracksSelected);
        setProp(readback, "last", last);
    }

    return readback;
}

RehearsalController* rehearsalsOf(CommandService& service)
{
    return service.getSession().getRehearsalController();
}

CommandResult notReady()
{
    return rejectedResult("rejected.not_ready", "The rehearsal controller is not available.");
}

CommandResult controllerError(const RehearsalController::Result& outcome)
{
    return rejectedResult("rejected." + outcome.error, outcome.message);
}

juce::var sectionSchema()
{
    juce::Array<juce::var> forms;
    forms.add(stringSchema(1));
    forms.add(integerSchema(1));

    auto schema = makeObject();
    setProp(schema, "anyOf", juce::var(forms));
    return schema;
}

CommandResult handleRehearseStart(CommandService& service, const juce::var& args)
{
    auto* controller = rehearsalsOf(service);
    if (controller == nullptr)
        return notReady();

    RehearsalController::SpanRequest request;

    if (hasArg(args, "section"))
        request.section = argValue(args, "section").toString();
    if (hasArg(args, "startBeat"))
        request.startBeat = static_cast<double>(argValue(args, "startBeat"));
    if (hasArg(args, "endBeat"))
        request.endBeat = static_cast<double>(argValue(args, "endBeat"));
    if (auto* trackIds = argValue(args, "trackIds").getArray())
        for (const auto& trackId : *trackIds)
            request.trackIds.add(trackId.toString());

    const auto outcome = controller->start(request);
    if (! outcome.ok)
        return controllerError(outcome);

    CommandResult result;
    result.status = "runtime";
    result.readback = rehearsalStatusReadback(*controller);
    return result;
}

CommandResult handleRehearseKeep(CommandService& service, const juce::var& args)
{
    auto* controller = rehearsalsOf(service);
    if (controller == nullptr)
        return notReady();

    const bool keepRolling = hasArg(args, "keepRolling")
                                 && static_cast<bool>(argValue(args, "keepRolling"));
    int lap = 0;
    bool pending = false;
    const auto outcome = controller->keep(keepRolling, &lap, &pending);
    if (! outcome.ok)
        return controllerError(outcome);

    auto readback = rehearsalStatusReadback(*controller);
    setProp(readback, "lap", lap);
    setProp(readback, "pending", pending);

    CommandResult result;
    result.status = "runtime";
    result.readback = readback;
    return result;
}

CommandResult handleRehearseStatus(CommandService& service, const juce::var& args)
{
    juce::ignoreUnused(args);
    auto* controller = rehearsalsOf(service);
    if (controller == nullptr)
        return notReady();

    CommandResult result;
    result.status = "runtime";
    result.readback = rehearsalStatusReadback(*controller);
    return result;
}

} // namespace

void appendRehearsalSpecs(std::vector<CommandSpec>& list)
{
    list.push_back({ "rehearse.start", "Start Rehearsal", "runtime", "runtime",
                     objectSchema({ { "section", sectionSchema() },
                                    { "startBeat", numberSchema(0.0) },
                                    { "endBeat", numberSchema(0.0) },
                                    { "trackIds", arraySchema(stringSchema(1)) } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleRehearseStart(service, args);
                     } });

    list.push_back({ "rehearse.keep", "Keep Rehearsal Lap", "runtime", "runtime",
                     objectSchema({ { "keepRolling", booleanSchema() } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleRehearseKeep(service, args);
                     } });

    list.push_back({ "rehearse.status", "Rehearsal Status", "read", "runtime",
                     objectSchema({}),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleRehearseStatus(service, args);
                     } });
}

} // namespace kantus
