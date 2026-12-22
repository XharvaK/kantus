#include "engine/SmartControls.h"

#include "engine/AutomaticKnobs.h"
#include "engine/DrumMachineKitController.h"
#include "engine/ProjectController.h"
#include "engine/TrackStacks.h"
#include "engine/UndoScope.h"
#include "engine/UserSettingsStore.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace kantus {

namespace {

const juce::Identifier kSmartControlsState { "SMARTCONTROLS" };
const juce::Identifier kMacroNode { "MACRO" };
const juce::Identifier kMappingNode { "MAPPING" };

const juce::Identifier kIndexProp { "index" };
const juce::Identifier kNameProp { "name" };
const juce::Identifier kValueProp { "value" };
const juce::Identifier kParameterIdProp { "parameterId" };
const juce::Identifier kPluginIdProp { "pluginId" };
const juce::Identifier kMinProp { "min" };
const juce::Identifier kMaxProp { "max" };
const juce::Identifier kCurveProp { "curve" };
const juce::Identifier kEnabledProp { "enabled" };

juce::String defaultMacroName(int index)
{
    return "Knob " + juce::String(index);
}

bool isValidMacroIndex(int index) noexcept
{
    return index >= 1 && index <= SmartControls::kMacroCount;
}

float clamp01(float value) noexcept
{
    return std::isfinite(value) ? juce::jlimit(0.0f, 1.0f, value) : 0.0f;
}

juce::ValueTree findMacroNode(const juce::ValueTree& state, int index)
{
    for (int child = 0; child < state.getNumChildren(); ++child) {
        const auto node = state.getChild(child);
        if (node.hasType(kMacroNode) && static_cast<int>(node.getProperty(kIndexProp, 0)) == index)
            return node;
    }
    return {};
}

juce::ValueTree ensureMacroNode(te::Track& track, int index, juce::UndoManager* undoManager)
{
    auto state = track.state.getChildWithName(kSmartControlsState);
    if (! state.isValid())
        state = track.state.getOrCreateChildWithName(kSmartControlsState, undoManager);

    auto node = findMacroNode(state, index);
    if (! node.isValid()) {
        node = juce::ValueTree(kMacroNode);
        node.setProperty(kIndexProp, index, nullptr);
        node.setProperty(kNameProp, defaultMacroName(index), nullptr);
        node.setProperty(kValueProp, 0.5, nullptr);
        state.addChild(node, -1, undoManager);
    }

    return node;
}

SmartControlMapping readMapping(const juce::ValueTree& node)
{
    SmartControlMapping mapping;
    mapping.parameterId = node.getProperty(kParameterIdProp).toString();
    mapping.pluginId = node.getProperty(kPluginIdProp).toString();
    mapping.minNormalised = clamp01(static_cast<float>(static_cast<double>(node.getProperty(kMinProp, 0.0))));
    mapping.maxNormalised = clamp01(static_cast<float>(static_cast<double>(node.getProperty(kMaxProp, 1.0))));
    mapping.curve = clamp01(static_cast<float>(static_cast<double>(node.getProperty(kCurveProp, 0.5))));
    mapping.enabled = static_cast<bool>(node.getProperty(kEnabledProp, true));
    return mapping;
}

void writeMapping(juce::ValueTree node, const SmartControlMapping& mapping,
                  juce::UndoManager* undoManager)
{
    node.setProperty(kParameterIdProp, mapping.parameterId, undoManager);
    node.setProperty(kPluginIdProp, mapping.pluginId, undoManager);
    node.setProperty(kMinProp, static_cast<double>(clamp01(mapping.minNormalised)), undoManager);
    node.setProperty(kMaxProp, static_cast<double>(clamp01(mapping.maxNormalised)), undoManager);
    node.setProperty(kCurveProp, static_cast<double>(clamp01(mapping.curve)), undoManager);
    node.setProperty(kEnabledProp, mapping.enabled, undoManager);
}

void applyValueToMappings(te::Edit& edit, te::Track& track, int index, float value)
{
    auto node = findMacroNode(track.state.getChildWithName(kSmartControlsState), index);
    if (! node.isValid())
        return;

    for (int child = 0; child < node.getNumChildren(); ++child) {
        const auto mappingNode = node.getChild(child);
        if (! mappingNode.hasType(kMappingNode))
            continue;

        const auto mapping = readMapping(mappingNode);
        if (! mapping.enabled || mapping.parameterId.isEmpty())
            continue;

        auto* parameter = SmartControls::findParameter(edit, mapping.parameterId, mapping.pluginId);
        if (parameter == nullptr)
            continue;

        const float shaped = SmartControls::applyCurve(value, mapping.curve);
        const float target = clamp01(mapping.minNormalised
                                     + (mapping.maxNormalised - mapping.minNormalised) * shaped);
        parameter->setNormalisedParameter(target, juce::sendNotificationSync);
    }
}

juce::var macroToJson(const SmartControlMacro& macro)
{
    auto object = std::make_unique<juce::DynamicObject>();
    object->setProperty("index", macro.index);
    object->setProperty("name", macro.name);
    object->setProperty("value", static_cast<double>(macro.value));
    object->setProperty("shows", macro.text);
    object->setProperty("turns", macro.target);
    object->setProperty("automatic", macro.automatic);
    object->setProperty("off", macro.off);

    juce::Array<juce::var> mappings;
    for (const auto& mapping : macro.mappings) {
        auto entry = std::make_unique<juce::DynamicObject>();
        entry->setProperty("parameterId", mapping.parameterId);
        entry->setProperty("pluginId", mapping.pluginId);
        entry->setProperty("min", static_cast<double>(mapping.minNormalised));
        entry->setProperty("max", static_cast<double>(mapping.maxNormalised));
        entry->setProperty("curve", static_cast<double>(mapping.curve));
        entry->setProperty("enabled", mapping.enabled);
        mappings.add(juce::var(entry.release()));
    }

    object->setProperty("mappings", juce::var(mappings));
    return juce::var(object.release());
}

bool readPatchMacro(const juce::var& entry, SmartControlMacro& macro){
    auto* object = entry.getDynamicObject();
    if (object == nullptr)
        return false;

    macro.index = static_cast<int>(object->getProperty("index"));
    if (! isValidMacroIndex(macro.index))
        return false;

    const auto name = object->getProperty("name").toString().trim();
    macro.name = name.isNotEmpty() ? name : defaultMacroName(macro.index);
    macro.value = clamp01(static_cast<float>(static_cast<double>(object->getProperty("value"))));

    if (const auto* mappings = object->getProperty("mappings").getArray())
        for (const auto& item : *mappings) {
            auto* mappingObject = item.getDynamicObject();
            if (mappingObject == nullptr)
                continue;

            SmartControlMapping mapping;
            mapping.parameterId = mappingObject->getProperty("parameterId").toString();
            mapping.pluginId = mappingObject->getProperty("pluginId").toString();
            mapping.minNormalised = clamp01(static_cast<float>(
                static_cast<double>(mappingObject->getProperty("min"))));
            mapping.maxNormalised = clamp01(static_cast<float>(
                static_cast<double>(mappingObject->getProperty("max"))));
            mapping.curve = clamp01(static_cast<float>(
                static_cast<double>(mappingObject->getProperty("curve"))));
            const auto enabledValue = mappingObject->getProperty("enabled");
            mapping.enabled = enabledValue.isVoid() ? true : static_cast<bool>(enabledValue);

            if (mapping.parameterId.isNotEmpty())
                macro.mappings.push_back(mapping);
        }

    return true;
}

te::AutomatableParameter* findParameterInList(te::PluginList& list,
                                              const juce::String& parameterId,
                                              const juce::String& pluginId,
                                              te::VolumeAndPanPlugin* vol)
{
    if (pluginId.isNotEmpty()) {
        for (auto* plugin : list) {
            if (plugin == nullptr || plugin->itemID.toString() != pluginId)
                continue;
            for (auto* parameter : plugin->getAutomatableParameters())
                if (parameter != nullptr && parameter->paramID == parameterId)
                    return parameter;
        }
    }

    if (vol != nullptr) {
        if (vol->volParam != nullptr && vol->volParam->paramID == parameterId)
            return vol->volParam.get();
        if (vol->panParam != nullptr && vol->panParam->paramID == parameterId)
            return vol->panParam.get();
    }

    for (auto* plugin : list) {
        if (plugin == nullptr)
            continue;
        for (auto* parameter : plugin->getAutomatableParameters())
            if (parameter != nullptr && parameter->paramID == parameterId)
                return parameter;
    }

    return nullptr;
}

te::AutomatableParameter* findParameterOnTrack(te::Track& track,
                                               const juce::String& parameterId,
                                               const juce::String& pluginId = {})
{
    if (auto* audioTrack = dynamic_cast<te::AudioTrack*>(&track))
        return findParameterInList(audioTrack->pluginList, parameterId, pluginId,
                                   audioTrack->getVolumePlugin());

    if (auto* folderTrack = dynamic_cast<te::FolderTrack*>(&track))
        return findParameterInList(folderTrack->pluginList, parameterId, pluginId,
                                   folderTrack->getVolumePlugin());

    return nullptr;
}

/** Where the knob would have to stand for the setting it turns, or nothing when it turns several. */
std::optional<float> positionOf(te::Edit& edit, const std::vector<SmartControlMapping>& mappings)
{
    if (mappings.size() != 1 || ! mappings.front().enabled)
        return std::nullopt;

    const auto& mapping = mappings.front();
    const float span = mapping.maxNormalised - mapping.minNormalised;
    auto* parameter = SmartControls::findParameter(edit, mapping.parameterId, mapping.pluginId);
    if (parameter == nullptr || std::abs(span) < 1.0e-4f)
        return std::nullopt;

    const float shaped = clamp01((parameter->getCurrentNormalisedValue() - mapping.minNormalised) / span);
    return clamp01(std::pow(shaped, 1.0f / std::pow(2.0f, (0.5f - clamp01(mapping.curve)) * 4.0f)));
}

bool hasMappings(te::Track& track, int index)
{
    const auto node = findMacroNode(track.state.getChildWithName(kSmartControlsState), index);
    for (int child = 0; child < node.getNumChildren(); ++child)
        if (node.getChild(child).hasType(kMappingNode)
            && node.getChild(child).getProperty(kParameterIdProp).toString().isNotEmpty())
            return true;

    return false;
}

bool setMacroValueWithUndo(te::Edit& edit, te::Track& track, int index,
                           float normalisedValue, juce::UndoManager* undoManager)
{
    if (index < 1 || index > SmartControls::kMacroCount)
        return false;

    const float value = clamp01(normalisedValue);
    if (! hasMappings(track, index))
        return automatic_knobs::forTrack(track)[static_cast<std::size_t>(index - 1)].turnTo(value);

    auto node = ensureMacroNode(track, index, undoManager);
    node.setProperty(kValueProp, static_cast<double>(value), undoManager);

    applyValueToMappings(edit, track, index, value);

    if (auto* audioTrack = dynamic_cast<te::AudioTrack*>(&track))
        SmartControls::syncNativeMacro(*audioTrack, index, value);

    return true;
}

} // namespace

bool SmartControls::isControllableTrack(te::Track& track)
{
    if (te::TrackList::isFixedTrack(track.state))
        return false;

    if (auto* folder = dynamic_cast<te::FolderTrack*>(&track))
        return TrackStacks::isStackFolder(folder);

    if (auto* audio = dynamic_cast<te::AudioTrack*>(&track))
        return ! TrackStacks::isConductorTrack(audio)
            && ! DrumMachineKitController::isPadTrack(*audio)
            && ! DrumMachineKitController::isConductor(*audio)
            && ! audio->state.hasProperty(juce::Identifier("kantusSidechainKeyFor"));

    return false;
}

const juce::Identifier& SmartControls::stateType()
{
    return kSmartControlsState;
}

std::vector<SmartControlMacro> SmartControls::readMacros(te::Track& track)
{
    std::vector<SmartControlMacro> macros;
    macros.reserve(static_cast<std::size_t>(kMacroCount));

    const auto state = track.state.getChildWithName(kSmartControlsState);
    const auto automatic = automatic_knobs::forTrack(track);

    for (int index = 1; index <= kMacroCount; ++index) {
        SmartControlMacro macro;
        macro.index = index;
        macro.name = defaultMacroName(index);
        macro.value = 0.5f;
        bool hasOwnName = false;

        const auto node = findMacroNode(state, index);

        if (node.isValid()) {
            const auto name = node.getProperty(kNameProp).toString().trim();
            hasOwnName = name.isNotEmpty() && name != macro.name;
            if (hasOwnName)
                macro.name = name;

            macro.value = clamp01(static_cast<float>(
                static_cast<double>(node.getProperty(kValueProp, 0.5))));

            for (int child = 0; child < node.getNumChildren(); ++child) {
                const auto mappingNode = node.getChild(child);
                if (mappingNode.hasType(kMappingNode)) {
                    auto mapping = readMapping(mappingNode);
                    if (mapping.parameterId.isNotEmpty())
                        macro.mappings.push_back(std::move(mapping));
                }
            }
        }

        macro.customised = hasOwnName || ! macro.mappings.empty();

        if (macro.mappings.empty()) {
            const auto& knob = automatic[static_cast<std::size_t>(index - 1)];
            macro.automatic = knob.isUsed();
            macro.unused = ! knob.isUsed();
            if (knob.isUsed()) {
                macro.usualName = knob.name;
                if (! hasOwnName)
                    macro.name = knob.name;
                macro.value = knob.position();
                macro.off = knob.isOff();
                macro.centred = knob.centred;
                macro.neutral = knob.neutral;
                macro.text = knob.text();
                macro.target = knob.target();
            }
        } else {
            juce::StringArray targets;
            te::AutomatableParameter* first = nullptr;
            for (const auto& mapping : macro.mappings)
                if (auto* parameter = findParameter(track.edit, mapping.parameterId, mapping.pluginId)) {
                    first = first == nullptr ? parameter : first;
                    targets.add(parameter->getPluginAndParamName());
                }

            macro.unused = first == nullptr;
            macro.target = targets.joinIntoString("; ");
            if (first != nullptr && ! hasOwnName)
                macro.name = first->getParameterName();
            // A knob on one setting stands where the setting does, whoever moved it last.
            if (const auto position = positionOf(track.edit, macro.mappings);
                position.has_value() && std::abs(*position - macro.value) > 0.005f)
                macro.value = *position;
            if (targets.size() == 1)
                macro.text = first->getCurrentValueAsString().trim();
            if (macro.text.isEmpty() && first != nullptr)
                macro.text = juce::String(juce::roundToInt(macro.value * 100.0f)) + " %";
        }

        macros.push_back(std::move(macro));
    }

    return macros;
}

SmartControlMacro SmartControls::readMacro(te::Track& track, int index)
{
    const auto macros = readMacros(track);
    const int position = juce::jlimit(1, kMacroCount, index) - 1;
    return macros[static_cast<std::size_t>(position)];
}

juce::var SmartControls::toJson(te::Track& track)
{
    auto object = std::make_unique<juce::DynamicObject>();
    object->setProperty("trackId", track.itemID.toString());
    object->setProperty("name", track.getName());
    object->setProperty("kind", track.isFolderTrack() ? "stack"
                             : (track.isAudioTrack() ? "audio" : "other"));

    juce::Array<juce::var> macros;
    for (const auto& macro : readMacros(track))
        macros.add(macroToJson(macro));

    object->setProperty("macros", juce::var(macros));
    return juce::var(object.release());
}

juce::var SmartControls::tracksToJson(te::Edit& edit)
{
    juce::Array<juce::var> tracks;

    for (auto* track : te::getAllTracks(edit))
        if (track != nullptr && isControllableTrack(*track))
            tracks.add(toJson(*track));

    auto object = std::make_unique<juce::DynamicObject>();
    object->setProperty("tracks", juce::var(tracks));
    object->setProperty("count", tracks.size());
    return juce::var(object.release());
}

bool SmartControls::setMacroName(te::Edit& edit, te::Track& track, int index,
                                 const juce::String& name, bool asOwnTransaction)
{
    if (! isValidMacroIndex(index))
        return false;

    if (asOwnTransaction)
        undo::beginTransaction(edit, "Rename Knob " + juce::String(index));

    auto node = ensureMacroNode(track, index, &edit.getUndoManager());
    const auto trimmed = name.trim();
    node.setProperty(kNameProp, trimmed.isNotEmpty() ? trimmed : defaultMacroName(index),
                     &edit.getUndoManager());

    if (asOwnTransaction)
        undo::sealOpenTransaction(edit);

    return true;
}

bool SmartControls::mapParameter(te::Edit& edit, te::Track& track, int index,
                                 const SmartControlMapping& mapping)
{
    if (! isValidMacroIndex(index) || mapping.parameterId.isEmpty())
        return false;

    if (findParameter(edit, mapping.parameterId, mapping.pluginId) == nullptr)
        return false;

    SmartControlMapping stored = mapping;
    stored.minNormalised = clamp01(stored.minNormalised);
    stored.maxNormalised = clamp01(stored.maxNormalised);
    stored.curve = clamp01(stored.curve);

    undo::beginTransaction(edit, "Choose for Knob " + juce::String(index));
    auto* undoManager = &edit.getUndoManager();
    const bool isFirst = ! hasMappings(track, index);
    auto node = ensureMacroNode(track, index, undoManager);

    // The knob starts where the setting stands, so choosing one changes nothing you hear.
    if (isFirst)
        if (const auto position = positionOf(edit, { stored }))
            node.setProperty(kValueProp, static_cast<double>(*position), undoManager);

    juce::ValueTree existing;
    for (int child = 0; child < node.getNumChildren(); ++child) {
        const auto candidate = node.getChild(child);
        if (! candidate.hasType(kMappingNode))
            continue;

        if (candidate.getProperty(kParameterIdProp).toString() == stored.parameterId
            && candidate.getProperty(kPluginIdProp).toString() == stored.pluginId) {
            existing = candidate;
            break;
        }
    }

    if (! existing.isValid()) {
        existing = juce::ValueTree(kMappingNode);
        writeMapping(existing, stored, nullptr);
        node.addChild(existing, -1, undoManager);
    } else {
        writeMapping(existing, stored, undoManager);
    }

    undo::sealOpenTransaction(edit);
    return true;
}

bool SmartControls::unmapParameter(te::Edit& edit, te::Track& track, int index,
                                   const juce::String& parameterId)
{
    if (! isValidMacroIndex(index) || parameterId.isEmpty())
        return false;

    auto node = findMacroNode(track.state.getChildWithName(kSmartControlsState), index);
    if (! node.isValid())
        return false;

    undo::beginTransaction(edit, "Clear for Knob " + juce::String(index));
    auto* undoManager = &edit.getUndoManager();
    bool removed = false;

    for (int child = node.getNumChildren() - 1; child >= 0; --child) {
        const auto candidate = node.getChild(child);
        if (candidate.hasType(kMappingNode)
            && candidate.getProperty(kParameterIdProp).toString() == parameterId) {
            node.removeChild(child, undoManager);
            removed = true;
        }
    }

    undo::sealOpenTransaction(edit);
    return removed;
}

bool SmartControls::clearMacro(te::Edit& edit, te::Track& track, int index)
{
    if (! isValidMacroIndex(index))
        return false;

    auto node = findMacroNode(track.state.getChildWithName(kSmartControlsState), index);
    if (! node.isValid())
        return false;

    undo::beginTransaction(edit, "Clear Knob " + juce::String(index));
    node.getParent().removeChild(node, &edit.getUndoManager());
    undo::sealOpenTransaction(edit);
    return true;
}

void SmartControls::beginGesture(te::Edit& edit, te::Track& track, int index)
{
    undo::beginTransaction(edit, turnName(track, index));
}

juce::String SmartControls::turnName(te::Track& track, int index)
{
    return "Turn " + readMacro(track, index).name;
}

bool SmartControls::turn(te::Edit& edit, te::Track& track, int index, float normalisedValue)
{
    if (! isValidMacroIndex(index))
        return false;

    if (! hasMappings(track, index)
        && automatic_knobs::forTrack(track)[static_cast<std::size_t>(index - 1)].isOff()
        && ! automatic_knobs::bringEffect(track, index))
        return false;

    return setMacroValue(edit, track, index, normalisedValue);
}

bool SmartControls::setMacroValue(te::Edit& edit, te::Track& track, int index,
                                  float normalisedValue)
{
    return setMacroValueWithUndo(edit, track, index, normalisedValue, &edit.getUndoManager());
}

bool SmartControls::setMacroValueLive(te::Edit& edit, te::Track& track, int index,
                                      float normalisedValue)
{
    return setMacroValueWithUndo(edit, track, index, normalisedValue, nullptr);
}

void SmartControls::endGesture(te::Edit& edit)
{
    undo::sealOpenTransaction(edit);
}

bool SmartControls::applyMacroOnce(te::Edit& edit, te::Track& track, int index,
                                   float normalisedValue, const juce::String& label)
{
    if (! isValidMacroIndex(index))
        return false;

    undo::beginTransaction(edit, label.trim().isNotEmpty() ? label.trim() : turnName(track, index));
    const bool applied = turn(edit, track, index, normalisedValue);
    undo::sealOpenTransaction(edit);
    return applied;
}

float SmartControls::applyCurve(float normalisedValue, float curve) noexcept
{
    const float value = clamp01(normalisedValue);
    const float exponent = std::pow(2.0f, (0.5f - clamp01(curve)) * 4.0f);
    return std::pow(value, exponent);
}

te::AutomatableParameter* SmartControls::findParameter(te::Edit& edit,
                                                       const juce::String& parameterId,
                                                       const juce::String& pluginId)
{
    if (parameterId.isEmpty())
        return nullptr;

    for (auto* plugin : te::getAllPlugins(edit, false)) {
        if (plugin == nullptr)
            continue;

        if (pluginId.isNotEmpty() && plugin->itemID.toString() != pluginId)
            continue;

        for (auto* parameter : plugin->getAutomatableParameters())
            if (parameter != nullptr && parameter->paramID == parameterId)
                return parameter;
    }

    return nullptr;
}

te::Track* SmartControls::findTrackById(te::Edit& edit, const juce::String& trackId)
{
    if (trackId.isEmpty())
        return nullptr;

    for (auto* track : te::getAllTracks(edit))
        if (track != nullptr && track->itemID.toString() == trackId)
            return track;

    return nullptr;
}

bool SmartControls::ensureNativeMacros(te::AudioTrack& track)
{
    auto& list = track.getMacroParameterListForWriting();
    auto macros = list.getMacroParameters();

    while (macros.size() < kMacroCount) {
        auto* created = list.createMacroParameter();
        if (created == nullptr)
            break;

        created->macroName = defaultMacroName(macros.size() + 1);
        macros = list.getMacroParameters();
    }

    return list.getMacroParameters().size() >= kMacroCount;
}

bool SmartControls::syncNativeMacro(te::AudioTrack& track, int index, float normalisedValue)
{
    if (! isValidMacroIndex(index))
        return false;

    if (! ensureNativeMacros(track))
        return false;

    const auto macros = track.getMacroParameters();
    if (index > macros.size())
        return false;

    macros[index - 1]->setNormalisedParameter(clamp01(normalisedValue), juce::sendNotificationSync);
    return true;
}

int SmartControls::followNativeMacros(te::Edit& edit, te::Track& track)
{
    auto* audioTrack = dynamic_cast<te::AudioTrack*>(&track);
    if (audioTrack == nullptr)
        return 0;

    auto* list = audioTrack->getMacroParameterList();
    if (list == nullptr)
        return 0;

    int applied = 0;
    const auto nativeMacros = list->getMacroParameters();
    const auto state = track.state.getChildWithName(kSmartControlsState);

    for (int position = 0; position < nativeMacros.size() && position < kMacroCount; ++position) {
        auto native = nativeMacros[position];
        if (native == nullptr || ! native->isAutomationActive())
            continue;

        // An automatic knob has no lane of its own: its effect's setting has one.
        if (! hasMappings(track, position + 1))
            continue;

        const float nativeValue = clamp01(native->getCurrentNormalisedValue());
        const float stored = static_cast<float>(static_cast<double>(findMacroNode(state, position + 1).getProperty(kValueProp, 0.5)));
        if (std::abs(nativeValue - stored) < 1.0e-4f)
            continue;

        // Apply native macro automation without polluting UndoManager at timer rate.
        setMacroValueLive(edit, track, position + 1, nativeValue);
        ++applied;
    }

    return applied;
}

juce::var SmartControls::toPatchVar(te::Track& track)
{
    juce::Array<juce::var> macros;
    bool any = false;

    for (const auto& macro : readMacros(track)) {
        // An automatic knob isn't written down: the next track has its own effects to turn.
        if (macro.customised) {
            any = true;
            macros.add(macroToJson(macro));
        }
    }

    if (! any)
        return {};

    auto object = std::make_unique<juce::DynamicObject>();
    object->setProperty("macros", juce::var(macros));
    return juce::var(object.release());
}

bool SmartControls::applyPatchVar(te::Edit& edit, te::Track& track, const juce::var& patch,
                                  bool replaceExisting)
{
    auto* object = patch.getDynamicObject();
    if (object == nullptr)
        return false;

    const auto* entries = object->getProperty("macros").getArray();
    if (entries == nullptr || entries->isEmpty())
        return false;

    undo::beginTransaction(edit, "Load Knobs");
    auto* undoManager = &edit.getUndoManager();
    bool applied = false;

    for (const auto& entry : *entries) {
        SmartControlMacro macro;
        if (! readPatchMacro(entry, macro))
            continue;

        // Patches from before the automatic knobs hold all eight, most of them empty.
        if (macro.mappings.empty() && macro.name == defaultMacroName(macro.index)) {
            const auto old = findMacroNode(track.state.getChildWithName(kSmartControlsState), macro.index);
            if (old.isValid() && replaceExisting)
                old.getParent().removeChild(old, undoManager);
            continue;
        }

        auto node = ensureMacroNode(track, macro.index, undoManager);
        node.setProperty(kNameProp, macro.name, undoManager);

        for (int child = node.getNumChildren() - 1; child >= 0; --child)
            if (node.getChild(child).hasType(kMappingNode) && replaceExisting)
                node.removeChild(child, undoManager);

        for (const auto& mapping : macro.mappings) {
            // A patch moves between tracks, so resolve the parameter strictly on the target
            // track (never falling back across unrelated Edit tracks).
            auto* parameter = findParameterOnTrack(track, mapping.parameterId, mapping.pluginId);

            if (parameter == nullptr)
                continue;

            auto stored = mapping;
            if (const auto owner = parameter->getOwnerID(); owner.isValid())
                stored.pluginId = owner.toString();

            auto mappingNode = juce::ValueTree(kMappingNode);
            writeMapping(mappingNode, stored, nullptr);
            node.addChild(mappingNode, -1, undoManager);
        }

        applied = macro.mappings.empty() || setMacroValue(edit, track, macro.index, macro.value) || applied;
    }

    undo::sealOpenTransaction(edit);
    return applied;
}

//==============================================================================
// MIDI Learn

namespace {

constexpr const char* kMidiLearnTag = "MIDI_LEARN";
constexpr const char* kKeyboardKnobsTag = "KEYBOARD_KNOBS";
constexpr const char* kMidiBindingTag = "BINDING";

bool isTrackTarget(const juce::String& target)
{
    return target == "smart" || target == "fader" || target == "mute" || target == "solo";
}

juce::String bindingKindText(bool isNote)
{
    return isNote ? "note" : "cc";
}

bool isValidBinding(const MidiLearnBinding& binding, juce::String* error)
{
    auto fail = [error](const juce::String& message) {
        if (error != nullptr)
            *error = message;

        return false;
    };

    if (! MidiLearnController::isValidTarget(binding.target))
        return fail("'" + binding.target + "' is not a MIDI Learn target.");

    if (isTrackTarget(binding.target) && binding.trackId.isEmpty())
        return fail("A track is required for the " + binding.target + " target.");

    if (binding.macro < 1 || binding.macro > SmartControls::kMacroCount)
        return fail("The macro must be between 1 and 8.");

    if (binding.number < 0 || binding.number > 127)
        return fail("The controller or note number must be between 0 and 127.");

    if (binding.channel < 0 || binding.channel > 16)
        return fail("The MIDI channel must be between 0 (any) and 16.");

    return true;
}

MidiLearnBinding bindingFromJson(const juce::var& value)
{
    MidiLearnBinding binding;
    auto* object = value.getDynamicObject();

    if (object == nullptr)
        return binding;

    binding.id = object->getProperty("id").toString();
    binding.target = object->getProperty("target").toString();
    binding.trackId = object->getProperty("trackId").toString();
    binding.macro = static_cast<int>(object->getProperty("macro"));
    binding.channel = static_cast<int>(object->getProperty("channel"));
    binding.isNote = object->getProperty("kind").toString() == "note";
    binding.number = static_cast<int>(object->getProperty("number"));
    return binding;
}

void applyMidiLearnBinding(AudioSession& session, const MidiLearnBinding& binding,
                           const AudioSession::MidiLearnEvent& event)
{
    auto& edit = session.getEdit();
    const float value = juce::jlimit(0.0f, 1.0f, static_cast<float>(event.value) / 127.0f);
    const bool on = event.isNote || event.value >= 64;

    if (binding.target == "transport.play") {
        if ((event.isNote || on) && ! session.isPlaying())
            session.togglePlay();

        return;
    }

    if (binding.target == "transport.stop") {
        if (on)
            session.stop(false);

        return;
    }

    if (binding.target == "transport.record") {
        if (on)
            session.toggleRecord();

        return;
    }

    auto* track = SmartControls::findTrackById(edit, binding.trackId);
    if (track == nullptr)
        return;

    if (binding.target == "fader") {
        if (auto* audioTrack = dynamic_cast<te::AudioTrack*>(track))
            session.getProjectController().setTrackVolumeNormalized(*audioTrack, value);
        else if (auto* folderTrack = dynamic_cast<te::FolderTrack*>(track))
            session.getProjectController().setStackVolumeNormalized(*folderTrack, value);

        return;
    }

    auto& controller = session.getProjectController();
    const bool isMute = binding.target == "mute";
    const bool current = isMute ? controller.isTrackMuted(*track)
                                : controller.isTrackSoloed(*track);
    const bool desired = event.isNote ? ! current : on;

    if (isMute)
        controller.setTrackMuted(*track, desired);
    else
        controller.setTrackSoloed(*track, desired);
}

} // namespace

bool MidiLearnMap::add(const MidiLearnBinding& binding, juce::String* error)
{
    if (! isValidBinding(binding, error))
        return false;

    for (const auto& existing : bindingList)
        if (existing.target == binding.target && existing.trackId == binding.trackId
            && existing.macro == binding.macro && existing.isNote == binding.isNote
            && existing.number == binding.number && existing.channel == binding.channel) {
            if (error != nullptr)
                *error = "That controller already drives this target.";

            return false;
        }

    MidiLearnBinding stored = binding;

    if (stored.id.isEmpty())
        stored.id = "ml-" + juce::String(nextId++);

    bindingList.push_back(std::move(stored));

    if (error != nullptr)
        error->clear();

    return true;
}

bool MidiLearnMap::remove(const juce::String& id)
{
    const auto found = std::find_if(bindingList.begin(), bindingList.end(),
                                    [&id](const MidiLearnBinding& binding) {
                                        return binding.id == id;
                                    });

    if (found == bindingList.end())
        return false;

    bindingList.erase(found);
    return true;
}

void MidiLearnMap::clear() noexcept
{
    bindingList.clear();
}

int MidiLearnMap::matching(const AudioSession::MidiLearnEvent& event,
                           std::vector<const MidiLearnBinding*>& out) const
{
    out.clear();

    if (event.isNote && event.value == 0)
        return 0;

    for (const auto& binding : bindingList) {
        if (binding.channel != 0 && binding.channel != event.channel)
            continue;

        if (binding.isNote != event.isNote || binding.number != event.number)
            continue;

        out.push_back(&binding);
    }

    return static_cast<int>(out.size());
}

juce::var MidiLearnMap::toJson() const
{
    juce::Array<juce::var> entries;

    for (const auto& binding : bindingList) {
        auto entry = std::make_unique<juce::DynamicObject>();
        entry->setProperty("id", binding.id);
        entry->setProperty("target", binding.target);
        entry->setProperty("trackId", binding.trackId);
        entry->setProperty("macro", binding.macro);
        entry->setProperty("channel", binding.channel);
        entry->setProperty("kind", bindingKindText(binding.isNote));
        entry->setProperty("number", binding.number);
        entries.add(juce::var(entry.release()));
    }

    auto object = std::make_unique<juce::DynamicObject>();
    object->setProperty("bindings", juce::var(entries));
    object->setProperty("count", entries.size());
    return juce::var(object.release());
}

bool MidiLearnMap::fromJson(const juce::var& json, juce::String* error)
{
    auto* object = json.getDynamicObject();

    if (object == nullptr) {
        if (error != nullptr)
            *error = "The MIDI Learn document is not an object.";

        return false;
    }

    std::vector<MidiLearnBinding> loaded;
    const auto* entries = object->getProperty("bindings").getArray();

    if (entries != nullptr)
        for (const auto& entry : *entries) {
            auto binding = bindingFromJson(entry);
            juce::String entryError;

            if (! isValidBinding(binding, &entryError)) {
                if (error != nullptr)
                    *error = entryError;

                return false;
            }

            if (binding.id.isEmpty()) {
                binding.id = "ml-" + juce::String(nextId++);
            } else if (binding.id.startsWith("ml-")) {
                const int parsed = binding.id.fromFirstOccurrenceOf("ml-", false, false).getIntValue();
                if (parsed >= nextId)
                    nextId = parsed + 1;
            }

            loaded.push_back(std::move(binding));
        }

    bindingList = std::move(loaded);

    if (error != nullptr)
        error->clear();

    return true;
}

bool MidiLearnMap::save(const juce::File& settingsFile) const
{
    if (settingsFile == juce::File{})
        return false;

    return UserSettingsStore::updateChild(
        settingsFile, kMidiLearnTag, [this](juce::XmlElement& child) {
            child.deleteAllChildElements();
            child.setAttribute("version", 1);

            for (const auto& binding : bindingList) {
                auto* entry = child.createNewChildElement(kMidiBindingTag);
                entry->setAttribute("id", binding.id);
                entry->setAttribute("target", binding.target);
                entry->setAttribute("trackId", binding.trackId);
                entry->setAttribute("macro", binding.macro);
                entry->setAttribute("channel", binding.channel);
                entry->setAttribute("kind", bindingKindText(binding.isNote));
                entry->setAttribute("number", binding.number);
            }
        });
}

bool MidiLearnMap::load(const juce::File& settingsFile)
{
    if (settingsFile == juce::File{})
        return false;

    const auto child = UserSettingsStore::readChildCopy(settingsFile, kMidiLearnTag);

    if (child == nullptr) {
        bindingList.clear();
        return true;
    }

    std::vector<MidiLearnBinding> loaded;

    for (auto* entry : child->getChildIterator())
        if (entry->hasTagName(kMidiBindingTag)) {
            MidiLearnBinding binding;
            binding.id = entry->getStringAttribute("id");
            binding.target = entry->getStringAttribute("target");
            binding.trackId = entry->getStringAttribute("trackId");
            binding.macro = entry->getIntAttribute("macro", 1);
            binding.channel = entry->getIntAttribute("channel", 0);
            binding.isNote = entry->getStringAttribute("kind") == "note";
            binding.number = entry->getIntAttribute("number", 0);

            juce::String entryError;
            if (! isValidBinding(binding, &entryError))
                return false;

            if (binding.id.isEmpty()) {
                binding.id = "ml-" + juce::String(nextId++);
            } else if (binding.id.startsWith("ml-")) {
                const int parsed = binding.id.fromFirstOccurrenceOf("ml-", false, false).getIntValue();
                if (parsed >= nextId)
                    nextId = parsed + 1;
            }

            loaded.push_back(std::move(binding));
        }

    bindingList = std::move(loaded);
    return true;
}

MidiLearnController& MidiLearnController::instance()
{
    static MidiLearnController controller;
    return controller;
}

void MidiLearnController::setSettingsFile(const juce::File& file)
{
    settingsFile = file;
    loadedOnce = false;
    keyboardKnobsOn.reset();
}

juce::File MidiLearnController::getSettingsFile() const
{
    return settingsFile != juce::File{} ? settingsFile : UserSettingsStore::getDefaultFile();
}

bool MidiLearnController::load()
{
    loadedOnce = true;
    return map.load(getSettingsFile());
}

bool MidiLearnController::save()
{
    return map.save(getSettingsFile());
}

bool MidiLearnController::arm(const juce::String& target, const juce::String& trackId,
                              int macro, int channel, juce::String* error)
{
    if (! isValidTarget(target)) {
        if (error != nullptr)
            *error = "'" + target + "' is not a MIDI Learn target.";

        return false;
    }

    if (isTrackTarget(target) && trackId.isEmpty()) {
        if (error != nullptr)
            *error = "A track is required for the " + target + " target.";

        return false;
    }

    armedTarget = target;
    armedTrackId = trackId;
    armedMacro = juce::jlimit(1, SmartControls::kMacroCount, macro);
    armedChannel = juce::jlimit(0, 16, channel);
    armed = true;

    if (error != nullptr)
        error->clear();

    return true;
}

void MidiLearnController::disarm() noexcept
{
    armed = false;
}

bool MidiLearnController::bind(const MidiLearnBinding& binding, juce::String* error)
{
    if (! loadedOnce)
        load();

    const auto before = map.bindings().size();

    if (! map.add(binding, error))
        return false;

    if (map.bindings().size() > before) {
        lastAppliedId = map.bindings().back().id;
        save();
    }

    return true;
}

void MidiLearnController::processEvent(AudioSession& session,
                                       const AudioSession::MidiLearnEvent& event)
{
    if (const auto& overrideFn = session.getKnobOverride(); overrideFn && overrideFn(event))
        return;

    if (armed) {
        if (event.isNote && event.value == 0)
            return;

        MidiLearnBinding binding;
        binding.target = armedTarget;
        binding.trackId = armedTrackId;
        binding.macro = armedMacro;
        binding.channel = armedChannel > 0 ? armedChannel : event.channel;
        binding.isNote = event.isNote;
        binding.number = event.number;

        armed = false;

        juce::String error;
        if (map.add(binding, &error)) {
            lastAppliedId = map.bindings().back().id;
            save();
        }

        return;
    }

    std::vector<const MidiLearnBinding*> matches;
    map.matching(event, matches);

    if (matches.empty()) {
        turnSelectedTrack(session, event);
        return;
    }

    for (const auto* binding : matches) {
        if (binding == nullptr)
            continue;
        if (! binding->target.startsWith("transport."))
            undo::aboutToChange();
        if (binding->target != "smart")
            applyMidiLearnBinding(session, *binding, event);
        else if (auto* track = SmartControls::findTrackById(session.getEdit(), binding->trackId))
            turnFromKeyboard(session, *track, binding->macro, static_cast<float>(event.value) / 127.0f);
    }
}

bool MidiLearnController::areKeyboardKnobsOn() const
{
    if (! keyboardKnobsOn.has_value()) {
        const auto section = UserSettingsStore::readChildCopy(getSettingsFile(), kKeyboardKnobsTag);
        keyboardKnobsOn = section == nullptr || section->getBoolAttribute("on", true);
    }
    return *keyboardKnobsOn;
}

bool MidiLearnController::setKeyboardKnobsOn(bool on)
{
    keyboardKnobsOn = on;
    return UserSettingsStore::updateChild(getSettingsFile(), kKeyboardKnobsTag,
                                          [on](juce::XmlElement& section) { section.setAttribute("on", on); });
}

float MidiLearnController::approach(float knobBefore, float knobNow, float setting) noexcept
{
    const float before = clamp01(knobBefore);
    const float now = clamp01(knobNow);
    if (std::abs(before - setting) < 0.02f)
        return now;
    if (now > before)
        return clamp01(setting + (now - before) * (1.0f - setting) / (1.0f - before));
    if (now < before)
        return clamp01(setting - (before - now) * setting / before);
    return setting;
}

bool MidiLearnController::turnSelectedTrack(AudioSession& session, const AudioSession::MidiLearnEvent& event)
{
    const int index = event.number - kFirstKeyboardKnob + 1;
    if (event.isNote || ! isValidMacroIndex(index) || selectedTrack == nullptr)
        return false;

    auto& last = keyboardKnobs[static_cast<std::size_t>(index - 1)];
    const float before = last;
    const float now = clamp01(static_cast<float>(event.value) / 127.0f);
    last = now;

    // The first message only tells where the knob stands.
    auto* track = selectedTrack();
    if (before < 0.0f || track == nullptr || ! SmartControls::isControllableTrack(*track) || ! areKeyboardKnobsOn())
        return false;

    const auto macro = SmartControls::readMacro(*track, index);
    if (macro.unused)
        return false;

    turnFromKeyboard(session, *track, index, approach(before, now, macro.value));
    return true;
}

void MidiLearnController::turnFromKeyboard(AudioSession& session, te::Track& track, int index, float value)
{
    auto& edit = session.getEdit();
    const auto trackId = track.itemID.toString();
    const auto now = juce::Time::getMillisecondCounter();

    undo::aboutToChange();
    if (trackId != turningTrackId || index != turningIndex || now - turnedAtMs > 600)
        SmartControls::beginGesture(edit, track, index);
    turningTrackId = trackId;
    turningIndex = index;
    turnedAtMs = now;

    // A new effect rebuilds what is playing, which a take shouldn't have to go through.
    const bool turned = session.isRecording() ? SmartControls::setMacroValue(edit, track, index, value)
                                              : SmartControls::turn(edit, track, index, value);
    if (turned && onKeyboardKnobTurned)
        onKeyboardKnobTurned(track, index);
}

void MidiLearnController::install(AudioSession& session)
{
    auto& controller = MidiLearnController::instance();
    if (! controller.loadedOnce)
        controller.load();

    session.setMidiLearnEventSink([&session](const AudioSession::MidiLearnEvent& event) {
        MidiLearnController::instance().processEvent(session, event);
    });
    session.setMidiLearnCaptureEnabled(true);
}

bool MidiLearnController::isValidTarget(const juce::String& target)
{
    return target == "smart" || target == "fader" || target == "mute" || target == "solo"
           || target == "transport.play" || target == "transport.stop"
           || target == "transport.record";
}

} // namespace kantus
