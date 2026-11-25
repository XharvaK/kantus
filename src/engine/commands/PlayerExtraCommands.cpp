#include "engine/commands/CommandModules.h"

#include "engine/PlayerController.h"
#include "engine/commands/CommandSchemaHelpers.h"

namespace kantus {

namespace {

CommandResult handlePlayerUpgradeAll(CommandService& service, const juce::var&)
{
    auto& edit = service.getSession().getEdit();
    const bool dryRun = service.isDryRunCall();

    juce::StringArray upgradedIds;
    const int count = PlayerController::upgradeAll(edit, dryRun, &upgradedIds);

    auto readback = commands::makeObject();
    commands::setProp(readback, "count", count);
    commands::setProp(readback, "dryRun", dryRun);

    auto regions = commands::makeArray();
    for (const auto& id : upgradedIds)
        commands::addToArray(regions, id);
    commands::setProp(readback, "regions", regions);
    commands::setProp(readback, "summary",
                      dryRun ? juce::String("The upgrade would run; nothing was written.")
                             : juce::String("Session Players updated (")
                                   + juce::String(count) + " regions)");

    auto entry = commands::makeObject();
    commands::setProp(entry, "op", "player.upgradeAll");
    commands::setProp(entry, "count", count);

    CommandResult result;
    result.status = dryRun ? "applied" : "applied_verified";
    result.applied.add(entry);
    result.readback = readback;
    return result;
}

} // namespace

// Player commands beyond the core insert/regenerate set: upgrades, inspection and
// the player-owned extras added by the Session Player streams.
void appendPlayerExtraSpecs(std::vector<CommandSpec>& list)
{
    using namespace commands;

    list.push_back({ "player.upgradeAll", "Upgrade Session Player Regions", "reversible", "document",
                     objectSchema({ { "dryRun", booleanSchema() } }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handlePlayerUpgradeAll(service, args);
                     },
                     true });
}

} // namespace kantus
