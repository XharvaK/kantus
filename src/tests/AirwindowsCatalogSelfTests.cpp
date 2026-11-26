#include "tests/AirwindowsCatalogSelfTests.h"

#include "engine/BuiltInEffects.h"
#include "engine/CommandService.h"
#include "engine/commands/CommandSchemaHelpers.h"

#include "ui/views/BuiltInPluginViews.h"

#include <set>

namespace kantus::tests {

namespace {

namespace te = tracktion;

using commands::makeObject;
using commands::setProp;
using commands::argValue;

te::AudioTrack* findTrackForTest(te::Edit& edit, const juce::String& trackId)
{
    const auto wanted = te::EditItemID::fromString(trackId);

    if (wanted.isInvalid())
        return nullptr;

    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && track->itemID == wanted)
            return track;

    return nullptr;
}

juce::String createMidiTrack(CommandService& service, const juce::String& name)
{
    auto args = makeObject();
    setProp(args, "name", name);
    setProp(args, "kind", "midi");
    return argValue(service.execute("track.create", args).readback, "trackId").toString();
}

juce::var pluginInsertArgs(const juce::String& trackId, const juce::String& xmlType)
{
    auto args = makeObject();
    setProp(args, "trackId", trackId);
    setProp(args, "type", "builtin");
    setProp(args, "xmlTypeName", xmlType);
    return args;
}

int pluginCountOnTrack(te::Edit& edit, const juce::String& trackId)
{
    if (auto* track = findTrackForTest(edit, trackId))
        return static_cast<int>(track->pluginList.size());

    return -1;
}

const char* kHiddenTracktionTypes[] { "reverb", "delay", "compressor", "4bandEq" };

} // namespace

void runAirwindowsCatalogSelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();

    //==============================================================================
    // F-06: the Tracktion group.

    {
        const auto& group = tracktionEffects();
        std::set<juce::String> ids;

        bool fieldsOk = group.size() == 4;

        for (const auto& effect : group)
        {
            fieldsOk = fieldsOk && effect.category == "Tracktion"
                       && effect.displayName.isNotEmpty()
                       && effect.shortHint.isNotEmpty()
                       && effect.xmlTypeName.isNotEmpty();
            ids.insert(effect.xmlTypeName);
        }

        fieldsOk = fieldsOk && static_cast<int>(ids.size()) == static_cast<int>(group.size());

        check("F-06 the Tracktion group lists four effects under its own category", fieldsOk);

        bool resolves = true;
        for (const auto& effect : group)
            resolves = resolves && findBuiltInEffect(effect.xmlTypeName) != nullptr;

        check("F-06 findBuiltInEffect returns each exposed Tracktion type", resolves);

        juce::StringArray excluded;
        for (const auto& hidden : kHiddenTracktionTypes)
        {
            if (findBuiltInEffect(hidden) != nullptr)
                excluded.add(hidden);
        }

        check("F-06 Tracktion Reverb, Delay, Compressor and Equaliser stay out of the group: "
                  + (excluded.isEmpty() ? juce::String("complete") : excluded.joinIntoString(", ")),
              excluded.isEmpty());
    }

    // Insert each exposed type through the command service, then undo it.
    {
        CommandService service(session);
        const auto trackId = createMidiTrack(service, "F-06 Tracktion Group Track");

        juce::StringArray failures;

        for (const auto& effect : tracktionEffects())
        {
            const auto before = pluginCountOnTrack(edit, trackId);
            const auto inserted = service.execute("plugin.insert",
                                                  pluginInsertArgs(trackId, effect.xmlTypeName));
            const auto after = pluginCountOnTrack(edit, trackId);

            const auto undone = service.execute("history.undo", juce::var());
            const auto restored = pluginCountOnTrack(edit, trackId);

            if (inserted.status != "applied" || after != before + 1
                || undone.status != "applied" || restored != before)
            {
                failures.add(effect.displayName + " insert=" + inserted.status
                             + " undo=" + undone.status + " before=" + juce::String(before)
                             + " after=" + juce::String(after) + " restored=" + juce::String(restored));
                continue;
            }

            NormaLookAndFeel laf;
            auto plugin = edit.getPluginCache().createNewPlugin(effect.xmlTypeName, {});
            auto editor = plugin != nullptr ? createBuiltInEditorComponent(*plugin, laf) : nullptr;

            if (editor == nullptr)
                failures.add(effect.displayName + " has no editor panel");
        }

        auto deleteArgs = makeObject();
        setProp(deleteArgs, "trackId", trackId);
        juce::ignoreUnused(service.execute("track.delete", deleteArgs, {}, {}, false, true));

        check("F-06 each Tracktion effect inserts, undoes and shows a panel: "
                  + (failures.isEmpty() ? juce::String("complete") : failures.joinIntoString("; ")),
              failures.isEmpty());
    }
}

} // namespace kantus::tests
