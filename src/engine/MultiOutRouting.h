#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <vector>

namespace kantus {

namespace te = tracktion;

/** One audio output bus of an instrument, in the order the plugin declares it. */
struct MultiOutBus {
    int index = 0;        /**< 0 is the main bus, 1 the first extra bus. */
    int firstChannel = 0; /**< 1-based rack output pin of the bus' first channel. */
    int numChannels = 0;
    juce::String name;
};

/** G-02 multi-output instrument hosting through one te::RackType.

    A plugin that declares more than one audio output bus is wrapped in one rack whose
    output pins mirror the plugin's output channels. The instrument track keeps a
    RackInstance that returns the main bus; every extra bus gets its own return track whose
    RackInstance maps that bus' channels. The whole add and the whole remove are one undo
    step each, labelled "Add Instrument Output Tracks" and "Remove Instrument Outputs".
*/
class MultiOutRouting final {
public:
    /** State property naming the instrument a return track belongs to. */
    static const juce::Identifier& sourceProperty();

    /** State property holding the 1-based bus index of a return track. */
    static const juce::Identifier& busProperty();

    /** Output buses of the plugin, main bus first. A bus with no channel requirement is skipped. */
    static std::vector<MultiOutBus> outputBuses(const te::Plugin& plugin);

    /** True when the plugin declares more than one audio output bus. */
    static bool isMultiOutInstrument(const te::Plugin& plugin);

    /** The rack this module created for the plugin, or nullptr. */
    static te::RackType::Ptr findRackForPlugin(const te::Plugin& plugin);

    /** Finds a plugin on a track or inside any rack type, by itemID text. */
    static te::Plugin* findPlugin(te::Edit& edit, const juce::String& pluginId);

    /** Return tracks this module created for the plugin, in bus order. */
    static std::vector<te::AudioTrack*> findReturnTracks(te::Edit& edit, const juce::String& pluginId);

    /** Wraps the instrument and adds one return track per extra bus as one undo step. */
    static bool addInstrumentOutputs(te::Edit& edit, te::Plugin& plugin, juce::String* error);

    /** Deletes the return tracks and puts the bare plugin back on its track as one undo step. */
    static bool removeInstrumentOutputs(te::Edit& edit, te::Plugin& plugin, juce::String* error);

private:
    MultiOutRouting() = delete;
};

} // namespace kantus
