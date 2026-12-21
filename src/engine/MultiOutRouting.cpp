#include "engine/MultiOutRouting.h"

#include "engine/UndoScope.h"

#include <algorithm>

namespace kantus {

namespace te = tracktion;

namespace {

const juce::Identifier kSourceProperty { "kantusMultiOutSource" };
const juce::Identifier kBusProperty { "kantusMultiOutBus" };
const juce::Identifier kRackProperty { "kantusMultiOutRack" };

constexpr const char* kAddLabel = "Add Instrument Output Tracks";
constexpr const char* kRemoveLabel = "Remove Instrument Outputs";

juce::String busDisplayName(const MultiOutBus& bus)
{
    if (bus.index == 0)
        return "Main";

    return "Bus " + juce::String(bus.index + 1);
}

bool isReturnTrackFor(const te::AudioTrack& track, const juce::String& pluginId)
{
    return track.state.getProperty(kSourceProperty).toString() == pluginId
           && track.state.hasProperty(kBusProperty);
}

} // namespace

const juce::Identifier& MultiOutRouting::sourceProperty()
{
    return kSourceProperty;
}

const juce::Identifier& MultiOutRouting::busProperty()
{
    return kBusProperty;
}

std::vector<MultiOutBus> MultiOutRouting::outputBuses(const te::Plugin& plugin)
{
    std::vector<MultiOutBus> buses;
    const auto layout = plugin.getBusses();
    int channel = 0;
    int busIndex = 0;

    for (const auto& configured : layout.outputs) {
        const int numChannels = configured.getNumChannels();

        if (numChannels <= 0) {
            ++busIndex;
            continue;
        }

        MultiOutBus bus;
        bus.index = busIndex;
        bus.firstChannel = channel + 1;
        bus.numChannels = numChannels;
        bus.name = busIndex == 0 ? juce::String("Main")
                                 : ("Bus " + juce::String(busIndex + 1));

        buses.push_back(bus);
        channel += numChannels;
        ++busIndex;
    }

    return buses;
}

bool MultiOutRouting::isMultiOutInstrument(const te::Plugin& plugin)
{
    return outputBuses(plugin).size() > 1;
}

te::RackType::Ptr MultiOutRouting::findRackForPlugin(const te::Plugin& plugin)
{
    auto rack = te::RackType::findRackTypeContaining(plugin);

    if (rack == nullptr)
        return {};

    if (rack->state.getProperty(kRackProperty).toString() != plugin.itemID.toString())
        return {};

    return rack;
}

te::Plugin* MultiOutRouting::findPlugin(te::Edit& edit, const juce::String& pluginId)
{
    const auto wanted = te::EditItemID::fromString(pluginId);

    if (wanted.isInvalid())
        return nullptr;

    for (auto* plugin : edit.getPluginCache().getPlugins())
        if (plugin != nullptr && plugin->itemID == wanted)
            return plugin;

    for (auto* rack : edit.getRackList().getTypes())
        if (rack != nullptr)
            for (auto* plugin : rack->getPlugins())
                if (plugin != nullptr && plugin->itemID == wanted)
                    return plugin;

    return nullptr;
}

std::vector<te::AudioTrack*> MultiOutRouting::findReturnTracks(te::Edit& edit,
                                                               const juce::String& pluginId)
{
    std::vector<te::AudioTrack*> tracks;

    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && isReturnTrackFor(*track, pluginId))
            tracks.push_back(track);

    std::sort(tracks.begin(), tracks.end(), [](const te::AudioTrack* a, const te::AudioTrack* b) {
        return static_cast<int>(a->state.getProperty(kBusProperty))
               < static_cast<int>(b->state.getProperty(kBusProperty));
    });

    return tracks;
}

bool MultiOutRouting::addInstrumentOutputs(te::Edit& edit, te::Plugin& plugin, juce::String* error)
{
    const auto fail = [error](const juce::String& message) {
        if (error != nullptr)
            *error = message;
        return false;
    };

    if (! isMultiOutInstrument(plugin))
        return fail("That plugin declares only one stereo output.");

    if (findRackForPlugin(plugin) != nullptr)
        return fail("That instrument already has its outputs separated.");

    auto* ownerTrack = dynamic_cast<te::AudioTrack*>(plugin.getOwnerTrack());

    if (ownerTrack == nullptr)
        return fail("The instrument must sit on a track before its outputs can be separated.");

    const auto buses = outputBuses(plugin);

    if (buses.size() < 2)
        return fail("That plugin declares only one stereo output.");

    const auto pluginId = plugin.itemID.toString();
    const int insertIndex = juce::jmax(0, ownerTrack->pluginList.indexOf(&plugin));

    undo::beginTransaction(edit, kAddLabel);

    auto& um = edit.getUndoManager();
    te::Plugin::Ptr pluginRef(&plugin);
    te::Plugin::Array plugins;
    plugins.add(pluginRef);

    auto rack = te::RackType::createTypeToWrapPlugins(plugins, edit);

    if (rack == nullptr)
        return fail("The instrument wrapper could not be created.");

    rack->state.setProperty(kRackProperty, pluginId, &um);
    rack->state.setProperty(kSourceProperty, pluginId, &um);

    // The wrapper starts with one output pin per output channel name. Make sure every
    // channel the bus layout declares has a pin and a connection from the plugin.
    for (const auto& bus : buses) {
        for (int channel = 0; channel < bus.numChannels; ++channel) {
            const int pin = bus.firstChannel + channel;

            while (rack->getOutputNames().size() <= pin)
                if (rack->addOutput(-1, "Output " + juce::String(pin)) < 0)
                    break;

            rack->addConnection(plugin.itemID, pin, {}, pin);
        }
    }

    // The instrument track returns the main bus only.
    auto mainInstance = ownerTrack->pluginList.insertPlugin(te::RackInstance::create(*rack),
                                                           insertIndex);
    auto* instance = dynamic_cast<te::RackInstance*>(mainInstance.get());

    if (instance == nullptr)
        return fail("The instrument wrapper instance could not be inserted.");

    const int rackAudioInputs = juce::jmax(0, rack->getInputNames().size() - 1);
    instance->setNumInputChannels(rackAudioInputs);

    for (int i = 0; i < rackAudioInputs; ++i)
        instance->setInputMapping(i, i + 1);

    instance->setNumOutputChannels(buses[0].numChannels);

    for (int channel = 0; channel < buses[0].numChannels; ++channel)
        instance->setOutputMapping(channel, buses[0].firstChannel + channel);

    // Every extra bus gets its own return track. Roll back created tracks and the rack on
    // mid-loop failure so no orphan tracks remain.
    std::vector<te::AudioTrack*> createdReturns;

    auto rollbackCreated = [&]() {
        for (auto* rt : createdReturns)
            if (rt != nullptr && te::containsTrack(edit, *rt))
                edit.deleteTrack(rt);

        instance->replaceRackWithPluginSequence(nullptr);
    };

    for (std::size_t busIndex = 1; busIndex < buses.size(); ++busIndex) {
        const auto& bus = buses[busIndex];

        auto returnTrack = edit.insertNewAudioTrack(te::TrackInsertPoint::getEndOfTracks(edit),
                                                    nullptr, true);

        if (returnTrack == nullptr) {
            rollbackCreated();
            return fail("The output return track could not be created.");
        }

        createdReturns.push_back(returnTrack.get());
        returnTrack->setName(plugin.getName() + " " + busDisplayName(bus));
        returnTrack->state.setProperty(kSourceProperty, pluginId, &um);
        returnTrack->state.setProperty(kBusProperty, bus.index, &um);

        auto returnInstance = returnTrack->pluginList.insertPlugin(te::RackInstance::create(*rack), 0);
        auto* mapped = dynamic_cast<te::RackInstance*>(returnInstance.get());

        if (mapped == nullptr) {
            rollbackCreated();
            return fail("The output return instance could not be inserted.");
        }

        mapped->setNumInputChannels(bus.numChannels);

        for (int channel = 0; channel < bus.numChannels; ++channel)
            mapped->setInputMapping(channel, -1);

        mapped->setNumOutputChannels(bus.numChannels);

        for (int channel = 0; channel < bus.numChannels; ++channel)
            mapped->setOutputMapping(channel, bus.firstChannel + channel);
    }

    return true;
}

bool MultiOutRouting::removeInstrumentOutputs(te::Edit& edit, te::Plugin& plugin, juce::String* error)
{
    const auto fail = [error](const juce::String& message) {
        if (error != nullptr)
            *error = message;
        return false;
    };

    auto rack = findRackForPlugin(plugin);

    if (rack == nullptr)
        return fail("That instrument has no separated outputs to remove.");

    const auto pluginId = plugin.itemID.toString();
    te::RackInstance* instance = nullptr;
    te::AudioTrack* sourceTrack = nullptr;

    for (auto* candidate : te::getRackInstancesInEditForType(*rack)) {
        auto* owner = candidate != nullptr ? candidate->getOwnerTrack() : nullptr;
        auto* audioTrack = dynamic_cast<te::AudioTrack*>(owner);

        if (audioTrack != nullptr && ! isReturnTrackFor(*audioTrack, pluginId)) {
            instance = candidate;
            sourceTrack = audioTrack;
            break;
        }
    }

    if (instance == nullptr || sourceTrack == nullptr)
        return fail("The instrument wrapper instance could not be found.");

    undo::beginTransaction(edit, kRemoveLabel);

    const auto returns = findReturnTracks(edit, pluginId);
    std::vector<te::EditItemID> returnIds;

    for (auto* track : returns)
        if (track != nullptr && te::containsTrack(edit, *track))
            returnIds.push_back(track->itemID);

    for (const auto& id : returnIds)
        for (auto* track : te::getAudioTracks(edit))
            if (track != nullptr && track->itemID == id) {
                edit.deleteTrack(track);
                break;
            }

    // Only one instance is left, so the plugin state keeps its itemID.
    instance->replaceRackWithPluginSequence(nullptr);
    return true;
}

} // namespace kantus
