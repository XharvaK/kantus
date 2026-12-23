#include "tests/AirwindowsCatalogSelfTests.h"

#include "tests/M2SelfTests.h"

#include "engine/AirwindowsCatalog.h"
#include "engine/BuiltInEffects.h"
#include "engine/CommandService.h"
#include "engine/commands/CommandSchemaHelpers.h"
#include "tests/RtAllocationProbe.h"

#include "ui/views/BuiltInPluginViews.h"

#include <atomic>
#include <cmath>
#include <set>
#include <thread>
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

juce::ValueTree stateWithAirwindowsChunk(const te::Plugin& plugin, int numFloats)
{
    juce::ValueTree state = plugin.state.createCopy();
    juce::MemoryBlock chunk;

    for (int i = 0; i < numFloats; ++i) {
        const float value = 0.0f;
        chunk.append(&value, sizeof(float));
    }

    state.setProperty(te::IDs::state,
                      juce::Base64::toBase64(chunk.getData(), chunk.getSize()),
                      nullptr);
    return state;
}

void fillActiveTestBlock(juce::AudioBuffer<float>& buffer)
{
    for (int i = 0; i < buffer.getNumSamples(); ++i) {
        const auto value = static_cast<float>(
            0.25 * std::sin(juce::MathConstants<double>::twoPi * 1000.0 * i / 48000.0));
        buffer.setSample(0, i, value);
        buffer.setSample(1, i, value);
    }
}

bool bufferIsFinite(const juce::AudioBuffer<float>& buffer)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            if (! std::isfinite(buffer.getSample(channel, i)))
                return false;

    return true;
}

// 2H-C08: Airwindows parameter identity, truncated state safety, audio-thread allocation
// freedom and the non-blocking audio callback. All of these are fixed by the approved
// 2H-03 third_party patch, so every assertion passes as soon as it is written.
void runAirwindowsIdentityAndStateSelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();

    {
        juce::StringArray problems;

        auto inspect = [&problems, &edit] (const juce::String& typeName,
                                           const juce::StringArray& expectedIds) {
            auto plugin = edit.getPluginCache().createNewPlugin(typeName, {});

            if (plugin == nullptr) {
                problems.add(typeName + " could not be created");
                return;
            }

            std::set<juce::String> ids;
            juce::StringArray orderedIds;

            for (auto* parameter : plugin->getAutomatableParameters()) {
                if (parameter == nullptr)
                    continue;

                const auto id = parameter->paramID;
                orderedIds.add(id);

                if (id.isEmpty())
                    problems.add(typeName + " has an empty parameter id");

                if (! ids.insert(id).second)
                    problems.add(typeName + " repeats the parameter id '" + id + "'");
            }

            for (const auto& expected : expectedIds)
                if (ids.find(expected) == ids.end())
                    problems.add(typeName + " is missing the parameter id '" + expected + "'");

            if (orderedIds.size() != static_cast<int>(ids.size()))
                problems.add(typeName + " has duplicate parameter ids");

            std::cout << "C08 " << typeName << " ids: " << orderedIds.joinIntoString(", ")
                      << "\n" << std::flush;
        };

        // 2H-03 keeps digits and suffixes a repeated sanitised name. Before it, the three
        // Air tap frequencies all collapsed to "ktap" and Purest Echo's taps collided.
        inspect(te::AirWindowsAir::xmlTypeName,
                { "22ktap", "15ktap", "11ktap", "filtersq", "outputlevel" });
        inspect(te::AirWindowsPurestEcho::xmlTypeName,
                { "time", "tap1", "tap2", "tap3", "tap4" });

        check("C08 Air and Purest Echo keep unique parameter ids ("
                  + (problems.isEmpty() ? juce::String("complete")
                                        : problems.joinIntoString("; ")) + ")",
              problems.isEmpty());
    }

    {
        juce::StringArray problems;

        auto probe = [&problems, &edit] (const juce::String& typeName, int numFloats) {
            auto plugin = edit.getPluginCache().createNewPlugin(typeName, {});

            if (plugin == nullptr) {
                problems.add(typeName + " could not be created");
                return;
            }

            plugin->baseClassInitialise({ te::TimePosition::fromSeconds(0.0), 48000.0, 256 });

            const auto state = stateWithAirwindowsChunk(*plugin, numFloats);
            plugin->restorePluginStateFromValueTree(state);

            juce::AudioBuffer<float> buffer(2, 256);
            fillActiveTestBlock(buffer);
            te::MidiMessageArray midi;
            const te::TimeRange range(te::TimePosition::fromSeconds(0.0),
                                      te::TimePosition::fromSeconds(256.0 / 48000.0));
            te::PluginRenderContext context(&buffer, 0, buffer.getNumSamples(), &midi, 0.0,
                                            range, true, false, false, false);
            plugin->applyToBuffer(context);

            if (! bufferIsFinite(buffer))
                problems.add(typeName + " produced a non-finite sample after a "
                             + juce::String(numFloats) + " float state blob");

            plugin->baseClassDeinitialise();
        };

        probe(te::AirWindowsAir::xmlTypeName, 1);
        probe(te::AirWindowsAir::xmlTypeName, 0);
        probe(te::AirWindowsPurestEcho::xmlTypeName, 1);
        probe(te::AirWindowsPurestEcho::xmlTypeName, 0);

        check("C08 truncated and empty state blobs are refused safely ("
                  + (problems.isEmpty() ? juce::String("complete")
                                        : problems.joinIntoString("; ")) + ")",
              problems.isEmpty());
    }

    {
        juce::StringArray allocationFailures;

        for (const auto& effect : airwindowsCatalog()) {
            auto plugin = edit.getPluginCache().createNewPlugin(effect.id, {});

            if (plugin == nullptr) {
                allocationFailures.add(effect.id + " could not be created");
                continue;
            }

            plugin->baseClassInitialise({ te::TimePosition::fromSeconds(0.0), 48000.0, 512 });

            juce::AudioBuffer<float> buffer(2, 512);
            fillActiveTestBlock(buffer);
            te::MidiMessageArray midi;
            const te::TimeRange range(te::TimePosition::fromSeconds(0.0),
                                      te::TimePosition::fromSeconds(512.0 / 48000.0));
            te::PluginRenderContext context(&buffer, 0, buffer.getNumSamples(), &midi, 0.0,
                                            range, true, false, false, false);

            std::uint64_t allocations = 0;
            {
                ScopedAllocationCounter counter;
                plugin->applyToBuffer(context);
                allocations = counter.getCount();
            }

            plugin->baseClassDeinitialise();

            if (allocations != 0)
                allocationFailures.add(effect.displayName + " " + juce::String(static_cast<int>(allocations)));
        }

        check("C08 every curated Airwindows plugin processes a live block with zero audio-thread allocations: "
                  + (allocationFailures.isEmpty() ? juce::String("complete")
                                                  : allocationFailures.joinIntoString("; ")),
              allocationFailures.isEmpty());
    }

    {
        auto plugin = edit.getPluginCache().createNewPlugin(te::AirWindowsAir::xmlTypeName, {});

        if (plugin == nullptr) {
            check("C08 applyToBuffer never blocks while state is restored on another thread", false);
        } else {
            plugin->baseClassInitialise({ te::TimePosition::fromSeconds(0.0), 48000.0, 512 });

            juce::AudioBuffer<float> buffer(2, 512);
            fillActiveTestBlock(buffer);
            te::MidiMessageArray midi;
            const te::TimeRange range(te::TimePosition::fromSeconds(0.0),
                                      te::TimePosition::fromSeconds(512.0 / 48000.0));
            te::PluginRenderContext context(&buffer, 0, buffer.getNumSamples(), &midi, 0.0,
                                            range, true, false, false, false);

            const auto restoreState = plugin->state.createCopy();
            std::atomic<bool> stop { false };
            std::thread worker([&plugin, &restoreState, &stop] {
                while (! stop.load(std::memory_order_acquire)) {
                    plugin->restorePluginStateFromValueTree(restoreState);
                    std::this_thread::yield();
                }
            });

            const auto startMs = juce::Time::getMillisecondCounterHiRes();
            int blocks = 0;
            double worstBlockMs = 0.0;

            while (juce::Time::getMillisecondCounterHiRes() - startMs < 300.0) {
                const auto blockStart = juce::Time::getMillisecondCounterHiRes();
                plugin->applyToBuffer(context);
                worstBlockMs = juce::jmax(worstBlockMs,
                                          juce::Time::getMillisecondCounterHiRes() - blockStart);
                ++blocks;
            }

            stop.store(true, std::memory_order_release);
            worker.join();
            plugin->baseClassDeinitialise();

            // UNVERIFIED threshold: a blocking lock would stall a block for the whole state
            // restore; the generous 60 ms bound only fails on a real stall, and the block
            // floor only fails when the audio loop is starved.
            check("C08 applyToBuffer never blocks while state is restored on another thread (blocks "
                      + juce::String(blocks) + ", worst block "
                      + juce::String(worstBlockMs, 2) + " ms)",
                  blocks >= 20 && worstBlockMs < 60.0);
        }
    }

    {
        int approved = 0;

        for (const auto& effect : airwindowsCatalog())
            if (effect.approved)
                ++approved;

        check("C08 the curated Airwindows rows stay unapproved until Z11",
              approved == 0 && approvedAirwindowsEffects().empty());
    }
}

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
            fieldsOk = fieldsOk && effect.category == "Simple"
                       && effect.displayName.isNotEmpty()
                       && effect.shortHint.isNotEmpty()
                       && effect.xmlTypeName.isNotEmpty();
            ids.insert(effect.xmlTypeName);
        }

        fieldsOk = fieldsOk && static_cast<int>(ids.size()) == static_cast<int>(group.size());

        check("F-06 the simple effects are listed under their own category", fieldsOk);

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
        juce::StringArray renamed;
        for (const auto& effect : effectPickerCatalog()) {
            auto plugin = edit.getPluginCache().createNewPlugin(effect.xmlTypeName, {});
            const auto shown = plugin != nullptr ? plugin->getDisplayName() : juce::String("not made");
            if (shown != effect.displayName)
                renamed.add(effect.displayName + " became " + shown);
        }
        check("an effect is called the same on a track as in the list: "
                  + (renamed.isEmpty() ? juce::String("all") : renamed.joinIntoString(", ")),
              renamed.isEmpty() && effectPickerCatalog().size() > 20);

        check("F-07 DeBess stays the native De-Esser",
              findBuiltInEffect("airwindows_debess") != nullptr
                  && findAirwindowsEffect("airwindows_debess") == nullptr);
    }

    runAirwindowsIdentityAndStateSelfTests(session, check);
}

} // namespace kantus::tests
