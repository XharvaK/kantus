#include "engine/MasteringAssistant.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "engine/AudioAnalysis.h"
#include "engine/UndoScope.h"

#include <cmath>

namespace kantus {
namespace {

const juce::Identifier kMasteringProperty("kantusMasteringAssistant");
const juce::Identifier kMasteringGainProperty("kantusMasteringGainDb");

bool isPlanPlugin(const te::Plugin& plugin)
{
    return static_cast<bool>(plugin.state.getProperty(kMasteringProperty, false));
}

void tagPlanPlugin(te::Plugin& plugin, juce::UndoManager* um)
{
    plugin.state.setProperty(kMasteringProperty, true, um);
}

} // namespace

MasteringPlan MasteringAssistant::buildPlan(te::Edit& edit,
                                            te::TimeRange range,
                                            const juce::String& character,
                                            double targetLufs,
                                            const std::atomic<bool>* cancelFlag)
{
    MasteringPlan plan;
    plan.character = character;

    const auto report = analysis::measureEdit(edit, range, false, {}, nullptr, cancelFlag);
    const auto& master = report.master.metrics;
    if (master.integratedLufs <= -99.0)
        return plan;

    plan.inputLufs = master.integratedLufs;
    plan.inputTruePeak = master.truePeakDb;
    plan.loudnessRange = master.loudnessRangeLu;
    plan.ceilingDb = -1.0f;

    plan.gainDb = static_cast<float>(juce::jlimit(-12.0, 12.0, targetLufs - master.integratedLufs));

    // A small tilt only when the top and bottom are far apart. Bounded on purpose.
    const double tilt = juce::jlimit(-1.5, 1.5, (master.loudnessRangeLu - 8.0) * 0.15);
    plan.tiltDb = static_cast<float>(tilt);

    if (master.loudnessRangeLu > 9.0) {
        plan.compressThresholdDb = -20.0f;
        plan.compressRatio = character.equalsIgnoreCase("punch") ? 2.5f : 2.0f;
    } else {
        plan.compressThresholdDb = -16.0f;
        plan.compressRatio = 1.5f;
    }

    double predictedLufs = master.integratedLufs + plan.gainDb;
    double predictedTruePeak = master.truePeakDb + plan.gainDb;
    if (predictedTruePeak > plan.ceilingDb) {
        const double reduction = predictedTruePeak - plan.ceilingDb;
        plan.gainDb -= static_cast<float>(reduction);
        predictedLufs -= reduction;
        predictedTruePeak -= reduction;
    }

    plan.predictedLufs = predictedLufs;
    plan.predictedTruePeak = predictedTruePeak;
    plan.valid = true;
    return plan;
}

bool MasteringAssistant::isApplied(const te::Edit& edit)
{
    for (auto* plugin : edit.getMasterPluginList().getPlugins())
        if (plugin != nullptr && isPlanPlugin(*plugin))
            return true;
    return false;
}

bool MasteringAssistant::removePlan(te::Edit& edit)
{
    bool removed = false;
    auto& um = edit.getUndoManager();

    // A plan owns both the tagged master plugins and the master gain it added.
    // Remove the gain first so Remove and a repeated Apply are idempotent.
    const double appliedGain = static_cast<double>(edit.state.getProperty(kMasteringGainProperty, 0.0));

    if (std::abs(appliedGain) > 1.0e-9) {
        if (auto master = edit.getMasterVolumePlugin()) {
            master->setVolumeDb(master->getVolumeDb() - static_cast<float>(appliedGain));
            edit.state.removeProperty(kMasteringGainProperty, &um);
            removed = true;
        }
    }

    for (auto* plugin : edit.getMasterPluginList().getPlugins()) {
        if (plugin != nullptr && isPlanPlugin(*plugin)) {
            plugin->deleteFromParent();
            removed = true;
        }
    }
    return removed;
}

bool MasteringAssistant::applyPlan(te::Edit& edit,
                                   PluginHostManager& host,
                                   const MasteringPlan& plan,
                                   juce::String* error)
{
    if (!plan.valid) {
        if (error != nullptr)
            *error = "The plan has no valid measurement";
        return false;
    }

    auto& um = edit.getUndoManager();
    undo::beginTransaction(edit, "Apply Mastering Assistant");

    removePlan(edit);

    auto eqPlugin = host.insertBuiltInOnMaster(edit, ChannelEqPlugin::xmlTypeName, -1, false);
    auto* eq = dynamic_cast<ChannelEqPlugin*>(eqPlugin.get());
    if (eq == nullptr) {
        if (error != nullptr)
            *error = "Could not insert the mastering EQ";
        return false;
    }

    eq->resetBands();
    if (std::abs(plan.tiltDb) > 0.01f) {
        ChannelEqPlugin::Band low;
        low.enabled = true;
        low.type = ChannelEqPlugin::LowShelf;
        low.freqHz = 120.0f;
        low.gainDb = -plan.tiltDb;
        low.q = 0.707f;
        eq->setBand(0, low);

        ChannelEqPlugin::Band high;
        high.enabled = true;
        high.type = ChannelEqPlugin::HighShelf;
        high.freqHz = 8000.0f;
        high.gainDb = plan.tiltDb;
        high.q = 0.707f;
        eq->setBand(7, high);
    }
    tagPlanPlugin(*eq, &um);

    auto dynamicsPlugin = host.insertBuiltInOnMaster(edit, ChannelDynamicsPlugin::xmlTypeName, -1, false);
    auto* dynamics = dynamic_cast<ChannelDynamicsPlugin*>(dynamicsPlugin.get());
    if (dynamics == nullptr) {
        if (error != nullptr)
            *error = "Could not insert the mastering compressor";
        return false;
    }

    dynamics->setCompEnabled(true);
    dynamics->setThresholdDb(plan.compressThresholdDb);
    dynamics->setRatio(plan.compressRatio);
    dynamics->setLimiterEnabled(true);
    dynamics->setCeilingDb(plan.ceilingDb);
    tagPlanPlugin(*dynamics, &um);

    if (auto master = edit.getMasterVolumePlugin()) {
        master->setVolumeDb(master->getVolumeDb() + plan.gainDb);
        edit.state.setProperty(kMasteringGainProperty, plan.gainDb, &um);
    }

    return true;
}

juce::var MasteringAssistant::toVar(const MasteringPlan& plan)
{
    auto* object = new juce::DynamicObject();
    object->setProperty("valid", plan.valid);
    object->setProperty("character", plan.character);
    object->setProperty("inputLufs", plan.inputLufs);
    object->setProperty("inputTruePeak", plan.inputTruePeak);
    object->setProperty("loudnessRange", plan.loudnessRange);
    object->setProperty("gainDb", plan.gainDb);
    object->setProperty("tiltDb", plan.tiltDb);
    object->setProperty("compressThresholdDb", plan.compressThresholdDb);
    object->setProperty("compressRatio", plan.compressRatio);
    object->setProperty("ceilingDb", plan.ceilingDb);
    object->setProperty("predictedLufs", plan.predictedLufs);
    object->setProperty("predictedTruePeak", plan.predictedTruePeak);
    return juce::var(object);
}

} // namespace kantus
