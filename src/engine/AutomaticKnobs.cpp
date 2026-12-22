#include "engine/AutomaticKnobs.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioFilterPlugin.h"
#include "dsp/StudioMeterPlugin.h"
#include "dsp/StudioModulationPlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/TapeDelayPlugin.h"
#include "engine/KomitesController.h"
#include "engine/ProjectController.h"

#include <cmath>
#include <initializer_list>

namespace kantus::automatic_knobs {

namespace {

te::PluginList* effectsOf(te::Track& track)
{
    if (auto* audio = dynamic_cast<te::AudioTrack*>(&track))
        return &audio->pluginList;
    if (auto* folder = dynamic_cast<te::FolderTrack*>(&track))
        return &folder->pluginList;
    return nullptr;
}

/** The first of its kind that is on, else the first one. */
te::Plugin* findPlugin(te::PluginList& effects, const juce::String& type)
{
    te::Plugin* bypassed = nullptr;
    for (auto* plugin : effects) {
        if (plugin == nullptr || plugin->getPluginType() != type)
            continue;
        if (plugin->isEnabled())
            return plugin;
        if (bypassed == nullptr)
            bypassed = plugin;
    }
    return bypassed;
}

/** Points a knob at a setting. The two ends are in the setting's own unit. */
bool point(Knob& knob, te::Plugin* plugin, te::AutomatableParameter* parameter, float atZero, float atOne)
{
    if (plugin == nullptr || parameter == nullptr)
        return false;

    const auto& range = parameter->valueRange;
    const auto normalised = [&range](float value) {
        return juce::jlimit(0.0f, 1.0f, range.convertTo0to1(range.getRange().clipValue(value)));
    };
    knob.plugin = plugin;
    knob.parameter = parameter;
    knob.atZero = normalised(atZero);
    knob.atOne = normalised(atOne);
    return true;
}

bool pointAt(Knob& knob, te::Plugin* plugin, const juce::String& id, float atZero, float atOne)
{
    return plugin != nullptr && point(knob, plugin, plugin->getAutomatableParameterByID(id).get(), atZero, atOne);
}

/** A setting of someone else's instrument, by the words such settings usually carry. */
te::AutomatableParameter* findByName(te::Plugin& plugin, std::initializer_list<const char*> words)
{
    const auto settings = plugin.getAutomatableParameters();
    juce::StringArray names;
    for (auto* setting : settings)
        names.add(setting != nullptr ? setting->getParameterName().trim() : juce::String());

    for (const auto* word : words) {
        if (const int exact = names.indexOf(word, true); exact >= 0)
            return settings[exact];
        for (int i = 0; i < names.size(); ++i)
            if (names[i].containsIgnoreCase(word))
                return settings[i];
    }
    return nullptr;
}

/** The track's send to a bus that holds one of these effects. */
te::AuxSendPlugin* findSendTo(te::Edit& edit, te::PluginList& effects, std::initializer_list<const char*> types)
{
    for (auto* plugin : effects) {
        auto* send = dynamic_cast<te::AuxSendPlugin*>(plugin);
        if (send == nullptr)
            continue;

        for (auto* track : te::getAudioTracks(edit)) {
            bool isItsBus = false;
            bool hasEffect = false;
            for (auto* other : track->pluginList) {
                if (other == nullptr)
                    continue;
                if (const auto* back = dynamic_cast<te::AuxReturnPlugin*>(other))
                    isItsBus = isItsBus || back->busNumber == send->getBusNumber();
                for (const auto* type : types)
                    hasEffect = hasEffect || other->getPluginType() == type;
            }
            if (isItsBus && hasEffect)
                return send;
        }
    }
    return nullptr;
}

/** An effect goes where a mix engineer would put it: tone first, space last. */
int placeInChain(te::Plugin& plugin)
{
    const juce::StringArray order { StudioFilterPlugin::xmlTypeName, StudioDrivePlugin::xmlTypeName,
                                    ChannelEqPlugin::xmlTypeName, ChannelDynamicsPlugin::xmlTypeName,
                                    StudioModulationPlugin::xmlTypeName, TapeDelayPlugin::xmlTypeName,
                                    StudioReverbPlugin::xmlTypeName };
    return order.indexOf(plugin.getPluginType());
}

bool endsTheChain(te::Plugin& plugin)
{
    return dynamic_cast<te::VolumeAndPanPlugin*>(&plugin) != nullptr || dynamic_cast<te::LevelMeterPlugin*>(&plugin) != nullptr
           || dynamic_cast<te::AuxSendPlugin*>(&plugin) != nullptr || dynamic_cast<StudioMeterPlugin*>(&plugin) != nullptr;
}

} // namespace

bool Knob::isOff() const
{
    return isUsed() && (parameter == nullptr || plugin == nullptr || ! plugin->isEnabled());
}

float Knob::position() const
{
    if (parameter == nullptr || std::abs(atOne - atZero) < 1.0e-6f)
        return neutral;

    return juce::jlimit(0.0f, 1.0f, (parameter->getCurrentNormalisedValue() - atZero) / (atOne - atZero));
}

juce::String Knob::text() const
{
    if (! isUsed())
        return {};
    if (isOff())
        return "Off";
    if (showsTravel)
        return juce::String(juce::roundToInt(position() * 100.0f)) + " %";

    return parameter->getCurrentValueAsString().trim();
}

juce::String Knob::target() const
{
    return parameter != nullptr && plugin != nullptr ? plugin->getName() + ", " + parameter->getParameterName() : juce::String();
}

bool Knob::turnTo(float newPosition) const
{
    if (parameter == nullptr || ! std::isfinite(newPosition))
        return false;

    parameter->setNormalisedParameter(atZero + (atOne - atZero) * juce::jlimit(0.0f, 1.0f, newPosition), juce::sendNotificationSync);
    return true;
}

std::array<Knob, kCount> forTrack(te::Track& track)
{
    std::array<Knob, kCount> knobs;
    auto* found = effectsOf(track);
    if (found == nullptr)
        return knobs;
    auto& effects = *found;

    const auto place = [&knobs](int number, const char* name, const char* effectType, float neutral) -> Knob& {
        auto& knob = knobs[static_cast<std::size_t>(number - 1)];
        knob.name = name;
        knob.effectType = effectType;
        knob.neutral = neutral;
        return knob;
    };
    const auto equaliser = [&](int number, const char* name, const char* id) {
        auto& knob = place(number, name, ChannelEqPlugin::xmlTypeName, 0.5f);
        knob.centred = true;
        pointAt(knob, findPlugin(effects, ChannelEqPlugin::xmlTypeName), id, -12.0f, 12.0f);
    };

    auto* audioTrack = dynamic_cast<te::AudioTrack*>(&track);
    const bool isInstrument = audioTrack != nullptr && ProjectController::isMidiTrack(*audioTrack)
                              && ! komites::KomitesController::isPlayerTrack(*audioTrack);

    if (isInstrument) {
        te::Plugin* instrument = nullptr;
        for (auto* plugin : effects)
            if (plugin != nullptr && plugin->isSynth()) {
                instrument = plugin;
                break;
            }

        auto& brightness = place(1, "Brightness", StudioFilterPlugin::xmlTypeName, 1.0f);
        Knob attack, release;

        if (dynamic_cast<StarterInstrumentPlugin*>(instrument) != nullptr) {
            pointAt(brightness, instrument, "cutoffHz", 300.0f, 18000.0f);
            pointAt(attack, instrument, "envAttack", 0.1f, 4.0f);
            pointAt(release, instrument, "envRelease", 0.1f, 4.0f);
        } else if (instrument != nullptr) {
            const auto whole = [instrument](Knob& knob, te::AutomatableParameter* setting) {
                if (setting != nullptr)
                    point(knob, instrument, setting, setting->getValueRange().getStart(), setting->getValueRange().getEnd());
            };
            whole(brightness, findByName(*instrument, { "Cutoff", "Brightness", "Filter Freq" }));
            whole(attack, findByName(*instrument, { "AEG Attack", "Amp EG Attack", "Amp Env Attack", "Amp Attack", "Attack" }));
            whole(release, findByName(*instrument, { "AEG Release", "Amp EG Release", "Amp Env Release", "Amp Release", "Release" }));
        }

        if (brightness.parameter == nullptr)
            pointAt(brightness, findPlugin(effects, StudioFilterPlugin::xmlTypeName), "cutoffHz", 300.0f, 18000.0f);

        const auto keepOwn = [&knobs](int number, const char* name, Knob& knob) {
            if (knob.parameter == nullptr)
                return;
            knob.name = name;
            if (const auto standard = knob.parameter->getDefaultValue(); standard.has_value()
                && std::abs(knob.atOne - knob.atZero) > 1.0e-6f)
                knob.neutral = juce::jlimit(0.0f, 1.0f, (knob.parameter->valueRange.convertTo0to1(*standard) - knob.atZero)
                                                            / (knob.atOne - knob.atZero));
            knobs[static_cast<std::size_t>(number - 1)] = knob;
        };
        keepOwn(2, "Attack", attack);
        keepOwn(3, "Release", release);
        equaliser(4, "Low", "b1_gain");
    } else {
        pointAt(place(1, "Drive", StudioDrivePlugin::xmlTypeName, 0.0f), findPlugin(effects, StudioDrivePlugin::xmlTypeName),
                "drive", 0.0f, 100.0f);
        pointAt(place(2, "Movement", StudioModulationPlugin::xmlTypeName, 0.0f),
                findPlugin(effects, StudioModulationPlugin::xmlTypeName), "mix", 0.0f, 100.0f);
        equaliser(3, "Low", "b1_gain");
        equaliser(4, "Mid", "b4_gain");
    }

    equaliser(5, "High", "b6_gain");

    // Further round means more of it, so the threshold goes down.
    auto& compression = place(6, "Compress", ChannelDynamicsPlugin::xmlTypeName, 0.0f);
    compression.showsTravel = true;
    pointAt(compression, findPlugin(effects, ChannelDynamicsPlugin::xmlTypeName), "thresholdDb", 0.0f, -40.0f);

    const auto space = [&](int number, const char* name, const char* own, const char* ownId, const char* older, const char* olderId,
                           std::initializer_list<const char*> onABus) {
        auto& knob = place(number, name, own, 0.0f);
        if (pointAt(knob, findPlugin(effects, own), ownId, 0.0f, 60.0f) || pointAt(knob, findPlugin(effects, older), olderId, 0.0f, 0.6f))
            return;
        if (auto* send = findSendTo(track.edit, effects, onABus))
            point(knob, send, send->gain.get(), 0.0f, te::decibelsToVolumeFaderPosition(0.0f));
    };
    space(7, "Echo", TapeDelayPlugin::xmlTypeName, "mix", te::DelayPlugin::xmlTypeName, "mix proportion",
          { TapeDelayPlugin::xmlTypeName, te::DelayPlugin::xmlTypeName });
    space(8, "Reverb", StudioReverbPlugin::xmlTypeName, "wetPct", te::ReverbPlugin::xmlTypeName, "wet level",
          { StudioReverbPlugin::xmlTypeName, te::ReverbPlugin::xmlTypeName, te::ImpulseResponsePlugin::xmlTypeName });

    return knobs;
}

bool bringEffect(te::Track& track, int number)
{
    auto* effects = effectsOf(track);
    if (effects == nullptr || number < 1 || number > kCount)
        return false;

    const auto find = [&track, number] { return forTrack(track)[static_cast<std::size_t>(number - 1)]; };
    const auto knob = find();
    if (! knob.isUsed())
        return false;

    if (knob.plugin != nullptr) {
        if (! knob.plugin->isEnabled())
            knob.plugin->setEnabled(true);
        return true;
    }

    auto plugin = track.edit.getPluginCache().createNewPlugin(te::createValueTree(te::IDs::PLUGIN, te::IDs::type, knob.effectType));
    if (plugin == nullptr)
        return false;
    plugin->initialiseFully();

    const int rank = placeInChain(*plugin);
    int index = effects->size();
    for (int i = 0; i < effects->size(); ++i)
        if (auto* other = (*effects)[i]; other != nullptr && (placeInChain(*other) > rank || endsTheChain(*other))) {
            index = i;
            break;
        }

    const auto inserted = effects->insertPlugin(plugin->state, index);
    if (inserted == nullptr || ! effects->contains(inserted.get()))
        return false;

    // It comes in unheard: the turn that brought it decides how much of it there is.
    find().turnTo(knob.neutral);
    return true;
}

} // namespace kantus::automatic_knobs
