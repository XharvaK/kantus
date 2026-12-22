#include "engine/MixSnapshotController.h"

#include "dsp/TrimProcessor.h"
#include "engine/AutomationController.h"
#include "engine/KomitesPlugins.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"

#include <cmath>

namespace kantus {

namespace {

const juce::Identifier kSnapshotsNode("KANTUS_MIX_SNAPSHOTS");
const juce::Identifier kSnapshotNode("SNAPSHOT");
const juce::Identifier kNameProperty("name");
const juce::Identifier kLufsProperty("lufs");
const juce::Identifier kActiveProperty("kantusActiveMixSnapshot");
const juce::Identifier kTrackNode("TRACK");
const juce::Identifier kMasterNode("MASTER");
const juce::Identifier kPluginNode("PLUGIN");
const juce::Identifier kParamNode("PARAM");
const juce::Identifier kIdProperty("id");
const juce::Identifier kVolumeProperty("volume");
const juce::Identifier kPanProperty("pan");
const juce::Identifier kTrimProperty("trimDb");
const juce::Identifier kMuteProperty("mute");
const juce::Identifier kSoloProperty("solo");
const juce::Identifier kEnabledProperty("enabled");
const juce::Identifier kValueProperty("value");

bool isSnapshotInternalPlugin(const te::Plugin* plugin)
{
    return dynamic_cast<const te::VolumeAndPanPlugin*>(plugin) != nullptr
           || dynamic_cast<const te::LevelMeterPlugin*>(plugin) != nullptr
           || dynamic_cast<const te::AuxSendPlugin*>(plugin) != nullptr
           || dynamic_cast<const te::AuxReturnPlugin*>(plugin) != nullptr
           || dynamic_cast<const TrimPlugin*>(plugin) != nullptr
           || komites::isListenerPlugin(plugin);
}

/** One undoable parameter sweep, local to snapshot recall. */
class SnapshotParameterAction final : public juce::UndoableAction {
public:
    struct Change {
        te::AutomatableParameter* parameter = nullptr;
        float oldNormalised = 0.0f;
        float newNormalised = 0.0f;
    };

    explicit SnapshotParameterAction(std::vector<Change> changesToApply)
        : changes(std::move(changesToApply))
    {
    }

    bool perform() override
    {
        for (auto& change : changes)
            if (change.parameter != nullptr)
                change.parameter->setNormalisedParameter(change.newNormalised,
                                                         juce::dontSendNotification);
        return true;
    }

    bool undo() override
    {
        for (auto& change : changes)
            if (change.parameter != nullptr)
                change.parameter->setNormalisedParameter(change.oldNormalised,
                                                         juce::dontSendNotification);
        return true;
    }

    int getSizeInUnits() override
    {
        return static_cast<int>(changes.size()) * 16;
    }

private:
    std::vector<Change> changes;
};

void capturePluginState(juce::ValueTree& parent, te::Plugin& plugin, juce::UndoManager* um)
{
    juce::ValueTree node(kPluginNode);
    node.setProperty(kIdProperty, plugin.itemID.toString(), nullptr);
    node.setProperty(kEnabledProperty, plugin.isEnabled(), nullptr);

    for (auto* parameter : plugin.getAutomatableParameters()) {
        if (parameter == nullptr)
            continue;

        juce::ValueTree param(kParamNode);
        param.setProperty(kIdProperty, parameter->paramID, nullptr);
        param.setProperty(kValueProperty, static_cast<double>(parameter->getCurrentNormalisedValue()), nullptr);
        node.addChild(param, -1, nullptr);
    }

    parent.addChild(node, -1, um);
}

} // namespace

const juce::Identifier& MixSnapshotController::snapshotsNode()
{
    return kSnapshotsNode;
}

MixSnapshotController::MixSnapshotController(te::Edit& editToUse)
    : edit(editToUse)
{
}

const juce::ValueTree MixSnapshotController::findSnapshot(const juce::String& name) const
{
    const auto root = edit.state.getChildWithName(kSnapshotsNode);

    if (! root.isValid())
        return {};

    return root.getChildWithProperty(kNameProperty, name);
}

juce::ValueTree MixSnapshotController::findOrCreateSnapshot(const juce::String& name, juce::UndoManager* um)
{
    auto root = edit.state.getChildWithName(kSnapshotsNode);

    if (! root.isValid()) {
        root = juce::ValueTree(kSnapshotsNode);
        edit.state.addChild(root, -1, um);
    }

    auto snapshot = root.getChildWithProperty(kNameProperty, name);

    if (! snapshot.isValid()) {
        snapshot = juce::ValueTree(kSnapshotNode);
        snapshot.setProperty(kNameProperty, name, nullptr);
        root.addChild(snapshot, -1, um);
    }

    return snapshot;
}

bool MixSnapshotController::save(const juce::String& name, std::optional<double> lufs)
{
    const auto trimmed = name.trim();

    if (trimmed.isEmpty())
        return false;

    undo::beginTransaction(edit, "Save Mix " + trimmed);
    auto* um = &edit.getUndoManager();
    auto snapshot = findOrCreateSnapshot(trimmed, um);

    if (! snapshot.isValid())
        return false;

    snapshot.removeAllChildren(um);

    if (lufs.has_value())
        snapshot.setProperty(kLufsProperty, *lufs, um);
    else
        snapshot.removeProperty(kLufsProperty, um);

    for (auto* track : te::getAudioTracks(edit)) {
        if (track == nullptr)
            continue;

        juce::ValueTree trackNode(kTrackNode);
        trackNode.setProperty(kIdProperty, track->itemID.toString(), nullptr);

        if (auto* volume = track->getVolumePlugin()) {
            trackNode.setProperty(kVolumeProperty, static_cast<double>(volume->getSliderPos()), nullptr);
            trackNode.setProperty(kPanProperty, static_cast<double>(volume->getPan()), nullptr);
        }

        trackNode.setProperty(kTrimProperty, static_cast<double>(TrimPlugin::findOnTrack(*track) != nullptr
                                                                    ? TrimPlugin::findOnTrack(*track)->getTrimDb()
                                                                    : 0.0f),
                              nullptr);
        trackNode.setProperty(kMuteProperty, static_cast<bool>(track->state.getProperty(te::IDs::mute, false)), nullptr);
        trackNode.setProperty(kSoloProperty, static_cast<bool>(track->state.getProperty(te::IDs::solo, false))
                                                 || static_cast<bool>(track->state.getProperty("kantusDimSoloSoloed", false)),
                              nullptr);

        for (auto* plugin : track->pluginList) {
            if (plugin == nullptr || isSnapshotInternalPlugin(plugin))
                continue;

            capturePluginState(trackNode, *plugin, nullptr);
        }

        snapshot.addChild(trackNode, -1, um);
    }

    juce::ValueTree masterNode(kMasterNode);

    if (auto masterVolume = edit.getMasterVolumePlugin()) {
        masterNode.setProperty(kVolumeProperty, static_cast<double>(masterVolume->getSliderPos()), nullptr);
        masterNode.setProperty(kPanProperty, static_cast<double>(masterVolume->getPan()), nullptr);
    }

    if (auto* trim = [this]() -> TrimPlugin* {
            for (auto* plugin : edit.getMasterPluginList())
                if (auto* trimPlugin = dynamic_cast<TrimPlugin*>(plugin))
                    return trimPlugin;
            return nullptr;
        }()) {
        masterNode.setProperty(kTrimProperty, static_cast<double>(trim->getTrimDb()), nullptr);
    }

    snapshot.addChild(masterNode, -1, um);
    edit.state.setProperty(kActiveProperty, trimmed, um);
    return true;
}

bool MixSnapshotController::applySnapshot(const juce::ValueTree& snapshot, float loudnessOffsetDb)
{
    if (! snapshot.isValid())
        return false;

    ProjectController controller(edit.engine, edit);
    undo::beginTransaction(edit, "Switch to Mix " + snapshot.getProperty(kNameProperty).toString());
    undo::BatchScope batch;
    auto* um = &edit.getUndoManager();
    std::vector<SnapshotParameterAction::Change> parameterChanges;
    bool masterTrimApplied = false;

    for (const auto& trackNode : snapshot) {
        if (trackNode.hasType(kMasterNode)) {
            if (trackNode.hasProperty(kVolumeProperty))
                controller.setMasterVolumeNormalized(static_cast<float>(trackNode.getProperty(kVolumeProperty)));
            if (trackNode.hasProperty(kPanProperty))
                controller.setMasterPan(static_cast<float>(trackNode.getProperty(kPanProperty)));
            if (trackNode.hasProperty(kTrimProperty)) {
                controller.setMasterTrimDb(
                    static_cast<float>(trackNode.getProperty(kTrimProperty)) + loudnessOffsetDb, um);
                masterTrimApplied = true;
            }
            continue;
        }

        if (! trackNode.hasType(kTrackNode))
            continue;

        auto* track = te::findAudioTrackForID(edit,
                                              te::EditItemID::fromString(trackNode.getProperty(kIdProperty).toString()));

        if (track == nullptr)
            continue;

        if (trackNode.hasProperty(kVolumeProperty))
            controller.setTrackVolumeNormalized(*track,
                                                static_cast<float>(trackNode.getProperty(kVolumeProperty)));
        if (trackNode.hasProperty(kPanProperty))
            controller.setTrackPan(*track, static_cast<float>(trackNode.getProperty(kPanProperty)));
        if (trackNode.hasProperty(kTrimProperty))
            controller.setTrackTrimDb(*track, static_cast<float>(trackNode.getProperty(kTrimProperty)), um);
        if (trackNode.hasProperty(kMuteProperty))
            controller.setTrackMuted(*track, static_cast<bool>(trackNode.getProperty(kMuteProperty)));
        if (trackNode.hasProperty(kSoloProperty))
            controller.setTrackSoloed(*track, static_cast<bool>(trackNode.getProperty(kSoloProperty)));

        for (const auto& pluginNode : trackNode) {
            if (! pluginNode.hasType(kPluginNode))
                continue;

            auto plugin = te::findPluginForID(edit,
                                              te::EditItemID::fromString(pluginNode.getProperty(kIdProperty).toString()));

            if (plugin == nullptr)
                continue;

            if (pluginNode.hasProperty(kEnabledProperty))
                plugin->state.setProperty(te::IDs::enabled, static_cast<bool>(pluginNode.getProperty(kEnabledProperty)), um);

            for (const auto& paramNode : pluginNode) {
                if (! paramNode.hasType(kParamNode))
                    continue;

                const auto paramId = paramNode.getProperty(kIdProperty).toString();
                te::AutomatableParameter* target = nullptr;

                for (auto* parameter : plugin->getAutomatableParameters())
                    if (parameter != nullptr && parameter->paramID == paramId)
                        target = parameter;

                if (target == nullptr)
                    continue;

                SnapshotParameterAction::Change change;
                change.parameter = target;
                change.oldNormalised = target->getCurrentNormalisedValue();
                change.newNormalised = static_cast<float>(paramNode.getProperty(kValueProperty, 0.0));
                parameterChanges.push_back(change);
            }
        }
    }

    if (! parameterChanges.empty())
        um->perform(new SnapshotParameterAction(std::move(parameterChanges)));

    // A snapshot saved before Trim existed has no master trim node; still
    // apply the A/B offset so the comparison stays level matched.
    if (! masterTrimApplied && std::abs(loudnessOffsetDb) > 1.0e-4f)
        controller.setMasterTrimDb(controller.getMasterTrimDb() + loudnessOffsetDb, um);

    edit.state.setProperty(kActiveProperty, snapshot.getProperty(kNameProperty), um);
    return true;
}

bool MixSnapshotController::recall(const juce::String& name)
{
    const auto snapshot = findSnapshot(name);

    if (! snapshot.isValid())
        return false;

    return applySnapshot(snapshot);
}

bool MixSnapshotController::recallWithLoudnessMatch(const juce::String& name, const juce::String& reference)
{
    const auto snapshot = findSnapshot(name);

    if (! snapshot.isValid())
        return false;

    const auto referenceLufs = getSnapshotLufs(reference);
    const auto targetLufs = getSnapshotLufs(name);

    if (! referenceLufs.has_value() || ! targetLufs.has_value())
        return applySnapshot(snapshot);

    // The offset lands inside the recall transaction, so recalling and
    // matching is one undo step.
    return applySnapshot(snapshot, static_cast<float>(*referenceLufs - *targetLufs));
}

bool MixSnapshotController::toggleAb(const juce::String& snapshotA,
                                     const juce::String& snapshotB,
                                     bool loudnessMatch)
{
    const auto active = getActiveName();
    const auto target = (active == snapshotA) ? snapshotB : snapshotA;

    if (loudnessMatch) {
        // A is the fixed reference: B is matched to A, and going back to A
        // applies a zero offset, so the pair never swaps loudness targets.
        return recallWithLoudnessMatch(target, snapshotA);
    }

    return recall(target);
}

bool MixSnapshotController::remove(const juce::String& name)
{
    auto root = edit.state.getChildWithName(kSnapshotsNode);

    if (! root.isValid())
        return false;

    const auto snapshot = root.getChildWithProperty(kNameProperty, name);

    if (! snapshot.isValid())
        return false;

    undo::beginTransaction(edit, "Delete Mix " + name);
    root.removeChild(snapshot, &edit.getUndoManager());
    return true;
}

bool MixSnapshotController::rename(const juce::String& from, const juce::String& to)
{
    auto root = edit.state.getChildWithName(kSnapshotsNode);

    if (! root.isValid())
        return false;

    auto snapshot = root.getChildWithProperty(kNameProperty, from);

    if (! snapshot.isValid() || to.trim().isEmpty())
        return false;

    undo::beginTransaction(edit, "Rename Mix");
    snapshot.setProperty(kNameProperty, to.trim(), &edit.getUndoManager());
    return true;
}

std::vector<MixSnapshotController::SnapshotInfo> MixSnapshotController::list() const
{
    std::vector<SnapshotInfo> result;
    const auto root = edit.state.getChildWithName(kSnapshotsNode);

    if (! root.isValid())
        return result;

    for (const auto& snapshot : root) {
        if (! snapshot.hasType(kSnapshotNode))
            continue;

        SnapshotInfo info;
        info.name = snapshot.getProperty(kNameProperty).toString();

        if (snapshot.hasProperty(kLufsProperty)) {
            info.hasLufs = true;
            info.lufs = static_cast<double>(snapshot.getProperty(kLufsProperty));
        }

        result.push_back(std::move(info));
    }

    return result;
}

bool MixSnapshotController::has(const juce::String& name) const
{
    return findSnapshot(name).isValid();
}

std::optional<double> MixSnapshotController::getSnapshotLufs(const juce::String& name) const
{
    const auto snapshot = findSnapshot(name);

    if (! snapshot.isValid() || ! snapshot.hasProperty(kLufsProperty))
        return std::nullopt;

    return static_cast<double>(snapshot.getProperty(kLufsProperty));
}

juce::String MixSnapshotController::getActiveName() const
{
    return edit.state.getProperty(kActiveProperty).toString();
}

} // namespace kantus
