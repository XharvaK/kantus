#include "engine/MixSnapshotController.h"

#include "dsp/LinkedParameter.h"
#include "dsp/TrimProcessor.h"
#include "engine/AutomationController.h"
#include "engine/KomitesPlugins.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <array>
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
const juce::Identifier kSettingsNode("SETTINGS");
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

/** True for a property that belongs to the effect's place in the song, not to how it is set. */
bool isPlaceProperty(const juce::Identifier& name)
{
    static const std::array<juce::Identifier, 13> names {
        te::IDs::id, te::IDs::type, te::IDs::name, te::IDs::enabled, te::IDs::process, te::IDs::frozen,
        te::IDs::windowX, te::IDs::windowY, te::IDs::windowPos, juce::Identifier("windowLocked"),
        te::IDs::sidechainSourceID, te::IDs::quickParamName, te::IDs::parameters
    };
    return std::find(names.begin(), names.end(), name) != names.end();
}

/** One undoable parameter sweep, local to snapshot recall. It finds each effect by id every time,
    because deleting an effect and undoing that makes a new one. */
class SnapshotParameterAction final : public juce::UndoableAction {
public:
    struct Change {
        te::EditItemID pluginId;
        juce::String parameterId;
        float oldNormalised = 0.0f;
        float newNormalised = 0.0f;
    };

    SnapshotParameterAction(te::Edit& editToChange, std::vector<Change> changesToApply)
        : edit(editToChange), changes(std::move(changesToApply))
    {
    }

    bool perform() override
    {
        apply(true);
        return true;
    }

    bool undo() override
    {
        apply(false);
        return true;
    }

    int getSizeInUnits() override
    {
        return static_cast<int>(changes.size()) * 16;
    }

private:
    void apply(bool useNewValues)
    {
        for (const auto& change : changes)
            if (auto plugin = te::findPluginForID(edit, change.pluginId))
                if (auto parameter = plugin->getAutomatableParameterByID(change.parameterId))
                    parameter->setNormalisedParameter(useNewValues ? change.newNormalised : change.oldNormalised,
                                                      juce::dontSendNotification);
    }

    te::Edit& edit;
    std::vector<Change> changes;
};

/** The values of a saved mix against those of now. A value that went through a knob comes back a hair off. */
bool isSameSetting(const juce::ValueTree& saved, const juce::ValueTree& now)
{
    if (saved.getType() != now.getType() || saved.getNumChildren() != now.getNumChildren())
        return false;

    for (int i = 0; i < saved.getNumProperties(); ++i) {
        const auto name = saved.getPropertyName(i);
        const auto a = saved.getProperty(name), b = now.getProperty(name);
        const auto isNumber = [](const juce::var& value) {
            return value.isDouble() || value.isInt() || value.isInt64() || value.isBool()
                   || (value.isString() && value.toString().containsOnly("0123456789.-e") && value.toString().containsAnyOf("0123456789"));
        };
        if (isNumber(a) && isNumber(b)) {
            const double x = a.isBool() ? static_cast<double>(static_cast<bool>(a)) : a.toString().getDoubleValue();
            const double y = b.isBool() ? static_cast<double>(static_cast<bool>(b)) : b.toString().getDoubleValue();
            if (std::abs(x - y) > 1.0e-4 * std::max(1.0, std::abs(x)))
                return false;
        } else if (a.toString() != b.toString()) {
            return false;
        }
    }

    for (int i = 0; i < saved.getNumChildren(); ++i)
        if (! isSameSetting(saved.getChild(i), now.getChild(i)))
            return false;
    return true;
}

void capturePluginState(juce::ValueTree& parent, te::Plugin& plugin, juce::UndoManager* um)
{
    juce::ValueTree node(kPluginNode);
    node.setProperty(kIdProperty, plugin.itemID.toString(), nullptr);
    node.setProperty(kEnabledProperty, plugin.isEnabled(), nullptr);

    // The EQ, the compressor, the limiter and the gain effect: their switches and band shapes too.
    if (hasLinkedParameters(plugin)) {
        plugin.flushPluginStateToValueTree();
        juce::ValueTree settings(kSettingsNode);
        for (int i = 0; i < plugin.state.getNumProperties(); ++i) {
            const auto name = plugin.state.getPropertyName(i);
            if (! isPlaceProperty(name))
                settings.setProperty(name, plugin.state.getProperty(name), nullptr);
        }
        node.addChild(settings, -1, nullptr);
        parent.addChild(node, -1, um);
        return;
    }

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

std::vector<juce::ValueTree> MixSnapshotController::captureMix() const
{
    std::vector<juce::ValueTree> mix;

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

        mix.push_back(trackNode);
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

    mix.push_back(masterNode);
    return mix;
}

bool MixSnapshotController::isAsSaved(const juce::String& name) const
{
    auto saved = findSnapshot(name).createCopy();
    const auto mix = captureMix();
    // Levelled with the other mix, the master's trim is not the one that was saved.
    if (saved.hasProperty(kLufsProperty))
        saved.getChildWithName(kMasterNode).removeProperty(kTrimProperty, nullptr);
    return saved.isValid() && saved.getNumChildren() == static_cast<int>(mix.size())
           && std::equal(saved.begin(), saved.end(), mix.begin(), mix.end(),
                         [](const juce::ValueTree& a, const juce::ValueTree& b) { return isSameSetting(a, b); });
}

bool MixSnapshotController::save(const juce::String& name, std::optional<double> lufs)
{
    const auto trimmed = name.trim();

    if (trimmed.isEmpty())
        return false;

    const auto mix = captureMix();

    // Saving the same mix again is no step to undo.
    if (const auto known = findSnapshot(trimmed);
        known.isValid() && edit.state.getProperty(kActiveProperty).toString() == trimmed
        && known.hasProperty(kLufsProperty) == lufs.has_value()
        && (! lufs.has_value() || static_cast<double>(known.getProperty(kLufsProperty)) == *lufs)
        && std::equal(known.begin(), known.end(), mix.begin(), mix.end(),
                      [](const juce::ValueTree& a, const juce::ValueTree& b) { return a.isEquivalentTo(b); }))
        return true;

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

    for (const auto& node : mix)
        snapshot.addChild(node, -1, um);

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

            // The effect listens to its state and takes each value from there, also when it is undone.
            if (const auto settings = pluginNode.getChildWithName(kSettingsNode); settings.isValid())
                for (int i = 0; i < settings.getNumProperties(); ++i)
                    plugin->state.setProperty(settings.getPropertyName(i), settings.getProperty(settings.getPropertyName(i)), um);

            for (const auto& paramNode : pluginNode) {
                if (! paramNode.hasType(kParamNode))
                    continue;

                const auto paramId = paramNode.getProperty(kIdProperty).toString();
                const auto target = plugin->getAutomatableParameterByID(paramId);
                if (target == nullptr)
                    continue;

                SnapshotParameterAction::Change change;
                change.pluginId = plugin->itemID;
                change.parameterId = paramId;
                change.oldNormalised = target->getCurrentNormalisedValue();
                change.newNormalised = static_cast<float>(paramNode.getProperty(kValueProperty, 0.0));
                parameterChanges.push_back(change);
            }
        }
    }

    if (! parameterChanges.empty())
        um->perform(new SnapshotParameterAction(edit, std::move(parameterChanges)));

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
