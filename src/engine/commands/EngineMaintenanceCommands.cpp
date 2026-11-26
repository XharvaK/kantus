#include "engine/commands/CommandModules.h"

#include "engine/commands/CommandSchemaHelpers.h"

namespace kantus {

namespace {

using namespace commands;

/** H-03 (R21 P21): the node player worker count is a session setting. 0 keeps every CPU,
    which is the shipped default until the Owner's measurement approves a cap. */
CommandResult handleSetAudioThreads(CommandService& service, const juce::var& args)
{
    if (! hasArg(args, "count"))
        return badArgsResult("count is required", "count");

    auto& session = service.getSession();
    const int count = static_cast<int>(argValue(args, "count"));
    session.setAudioThreadCount(count);

    auto readback = makeObject();
    setProp(readback, "audioThreads", session.getAudioThreadCountSetting());
    setProp(readback, "effectiveAudioThreads", session.getAudioThreadCount());
    setProp(readback, "applies", "at the next playback start");

    CommandResult result;
    result.status = "applied";
    result.readback = readback;
    return result;
}

} // namespace

// engine maintenance commands such as autosave and freeze.
void appendEngineMaintenanceSpecs(std::vector<CommandSpec>& list)
{
    using namespace commands;

    list.push_back({ "session.setAudioThreads", "Set Audio Thread Count", "runtime", "session",
                     objectSchema({ { "count", integerSchema(0, 256) } }, { "count" }),
                     [](CommandService& service, const juce::var& args) {
                         return handleSetAudioThreads(service, args);
                     },
                     false, false });
}

} // namespace kantus
