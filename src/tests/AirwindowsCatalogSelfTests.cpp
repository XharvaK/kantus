#include "tests/AirwindowsCatalogSelfTests.h"

#include "tests/M2SelfTests.h"

#include "engine/AirwindowsCatalog.h"
#include "engine/BuiltInEffects.h"
#include "engine/CommandService.h"
#include "engine/commands/CommandSchemaHelpers.h"

#include "ui/views/BuiltInPluginViews.h"

#include <cmath>
#include <set>
#include <vector>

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

/** Creates a plugin of the given type and processes 256 silent samples through it.
    peakOut receives the largest absolute output sample. */
bool renderSilence(te::Edit& edit, const juce::String& xmlType, float& peakOut)
{
    peakOut = 0.0f;

    auto plugin = edit.getPluginCache().createNewPlugin(xmlType, {});

    if (plugin == nullptr)
        return false;

    te::PluginInitialisationInfo info;
    info.startTime = te::TimePosition::fromSeconds(0.0);
    info.sampleRate = 48000.0;
    info.blockSizeSamples = 256;
    plugin->baseClassInitialise(info);

    juce::AudioBuffer<float> buffer(2, 256);
    buffer.clear();

    te::MidiMessageArray midi;
    const te::TimeRange range(te::TimePosition::fromSeconds(0.0),
                              te::TimePosition::fromSeconds(256.0 / 48000.0));
    te::PluginRenderContext context(&buffer, 0, buffer.getNumSamples(), &midi, 0.0, range,
                                    true, false, false, false);
    plugin->applyToBuffer(context);

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            peakOut = juce::jmax(peakOut, std::abs(buffer.getSample(channel, i)));

    plugin->baseClassDeinitialise();
    return true;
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

        bool fieldsOk = group.size() == 3;

        for (const auto& effect : group)
        {
            fieldsOk = fieldsOk && effect.category == "Tracktion"
                       && effect.displayName.isNotEmpty()
                       && effect.shortHint.isNotEmpty()
                       && effect.xmlTypeName.isNotEmpty();
            ids.insert(effect.xmlTypeName);
        }

        fieldsOk = fieldsOk && static_cast<int>(ids.size()) == static_cast<int>(group.size());

        check("F-06 the Tracktion group lists the registered effects under its own category", fieldsOk);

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

            const bool insertedOk = inserted.status == "applied"
                                    || inserted.status == "applied_verified";

            if (! insertedOk || after != before + 1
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

    //==============================================================================
    // F-07: the Airwindows catalogue.

    {
        const auto& catalog = airwindowsCatalog();

        std::set<juce::String> ids;
        juce::StringArray categoryProblems;
        int approvedCount = 0;

        for (const auto& effect : catalog)
        {
            ids.insert(effect.id);

            if (effect.approved)
                ++approvedCount;

            if (effect.id.isEmpty() || effect.displayName.isEmpty() || effect.category.isEmpty())
                categoryProblems.add(effect.id.isEmpty() ? juce::String("<empty id>") : effect.id);
        }

        check("F-07 the catalogue holds the thirty proposed effects",
              catalog.size() == 30 && ids.size() == catalog.size());
        check("F-07 every catalogue id, display name and category is filled: "
                  + (categoryProblems.isEmpty() ? juce::String("complete")
                                                : categoryProblems.joinIntoString(", ")),
              categoryProblems.isEmpty());
        check("F-07 nothing is approved until the Owner approves it", approvedCount == 0);
        check("F-07 findAirwindowsEffect round trips",
              ! catalog.empty() && findAirwindowsEffect(catalog.front().id) == &catalog.front()
                  && findAirwindowsEffect("airwindows_not_in_the_catalogue") == nullptr);
    }

    {
        juce::StringArray failures;
        constexpr float silencePeak = 1.0e-4f;

        for (const auto& effect : airwindowsCatalog())
        {
            float peak = 0.0f;

            if (! renderSilence(edit, effect.id, peak) || peak > silencePeak)
                failures.add(effect.displayName + " peak=" + juce::String(peak, 9));
        }

        check("F-07 every catalogue id creates a plugin and processes silence to silence: "
                  + (failures.isEmpty() ? juce::String("complete") : failures.joinIntoString("; ")),
              failures.isEmpty());
    }

    {
        juce::StringArray visible;
        for (const auto& effect : airwindowsCatalog())
            if (findBuiltInEffect(effect.id) != nullptr)
                visible.add(effect.id);

        check("F-07 the picker hides unapproved ids: "
                  + (visible.isEmpty() ? juce::String("complete") : visible.joinIntoString(", ")),
              visible.isEmpty());
        check("F-07 no unapproved Airwindows row reaches the picker catalog",
              approvedAirwindowsEffects().empty()
                  && effectPickerCatalog().size()
                         == allNativeEffects().size() + tracktionEffects().size());
        check("F-07 DeBess stays the native De-Esser",
              findBuiltInEffect("airwindows_debess") != nullptr
                  && findAirwindowsEffect("airwindows_debess") == nullptr);
    }
}

} // namespace kantus::tests
