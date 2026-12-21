#include "engine/GainStaging.h"

#include "engine/AudioAnalysis.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"

#include <cmath>

namespace kantus {
namespace {

double dbGainToScale(double db)
{
    return std::pow(10.0, db / 20.0);
}

} // namespace

ClipNormalizeResult GainStaging::normalizeClip(te::WaveAudioClip& clip,
                                                std::optional<double> targetLufs,
                                                double targetPeakDb,
                                                double ceilingDb)
{
    auto file = juce::File(clip.state.getProperty(juce::Identifier("kantusSourceFile")).toString()); if (!file.existsAsFile()) file = clip.getOriginalFile();
    if (!file.existsAsFile()) {
        ClipNormalizeResult result;
        result.error = "Source file not found";
        return result;
    }

    return normalizeClip(clip, file, targetLufs, targetPeakDb, ceilingDb);
}

ClipNormalizeResult GainStaging::normalizeClip(te::WaveAudioClip& clip,
                                                const juce::File& file,
                                                std::optional<double> targetLufs,
                                                double targetPeakDb,
                                                double ceilingDb)
{
    ClipNormalizeResult result;
    if (!file.existsAsFile()) {
        result.error = "Source file not found";
        return result;
    }

    const auto measured = analysis::measureFile(file);
    if (!measured.ok) {
        result.error = measured.error;
        return result;
    }

    // The clip gain is part of what the listener hears. Include it so a second
    // normalize computes the same target instead of adding the delta again.
    const double currentGainDb = static_cast<double>(clip.getGainDB());
    const double currentLufs = measured.metrics.integratedLufs + currentGainDb;
    const double currentPeakDb = measured.metrics.samplePeakDb + currentGainDb;

    double targetGainDb = currentGainDb;

    if (targetLufs.has_value() && currentLufs > -99.0)
        targetGainDb += *targetLufs - currentLufs;
    else
        targetGainDb += targetPeakDb - currentPeakDb;

    const double predictedTruePeak = measured.metrics.truePeakDb + targetGainDb;
    if (predictedTruePeak > ceilingDb)
        targetGainDb -= predictedTruePeak - ceilingDb;

    if (!std::isfinite(targetGainDb))
        targetGainDb = currentGainDb;

    targetGainDb = juce::jlimit(-60.0, 24.0, targetGainDb);
    result.gainDb = static_cast<float>(targetGainDb);
    result.predictedPeakDb = static_cast<float>(measured.metrics.samplePeakDb + targetGainDb);
    result.predictedTruePeakDb = static_cast<float>(measured.metrics.truePeakDb + targetGainDb);

    undo::beginTransaction(clip.edit, "Normalize Region");
    clip.setGainDB(static_cast<float>(targetGainDb));
    result.success = true;
    return result;
}

std::vector<TrackGainProposal> GainStaging::propose(te::Edit& edit,
                                                    te::TimeRange range,
                                                    double targetLufs,
                                                    double ceilingDb,
                                                    const std::atomic<bool>* cancelFlag)
{
    std::vector<TrackGainProposal> proposals;
    const auto report = analysis::measureEdit(edit, range, true, {}, nullptr, cancelFlag);

    for (const auto& bus : report.tracks) {
        if (bus.metrics.integratedLufs <= -99.0)
            continue;

        TrackGainProposal proposal;
        proposal.trackId = te::EditItemID::fromVar(bus.id);
        proposal.name = bus.name;
        proposal.integratedLufs = bus.metrics.integratedLufs;
        proposal.truePeakDb = bus.metrics.truePeakDb;

        double delta = targetLufs - bus.metrics.integratedLufs;
        delta = juce::jlimit(-18.0, 18.0, delta);

        const double predictedPeak = bus.metrics.truePeakDb + delta;
        if (predictedPeak > ceilingDb) {
            delta -= predictedPeak - ceilingDb;
            proposal.clipped = true;
        }

        proposal.deltaDb = delta;
        proposal.predictedLufs = bus.metrics.integratedLufs + delta;
        proposal.predictedTruePeakDb = bus.metrics.truePeakDb + delta;
        proposals.push_back(proposal);
    }

    return proposals;
}

bool GainStaging::apply(te::Edit& edit, const std::vector<TrackGainProposal>& proposals)
{
    if (proposals.empty())
        return false;

    undo::beginTransaction(edit, "Balance the Levels");

    for (const auto& proposal : proposals) {
        auto* track = dynamic_cast<te::AudioTrack*>(te::findTrackForID(edit, proposal.trackId));
        if (track == nullptr)
            continue;

        if (auto* volume = track->getVolumePlugin()) {
            const float newDb = volume->getVolumeDb() + static_cast<float>(proposal.deltaDb);
            const float position = juce::jlimit(0.0f, 1.0f, te::decibelsToVolumeFaderPosition(newDb));
            volume->setSliderPos(position);
        }
    }

    return true;
}

juce::var GainStaging::toVar(const std::vector<TrackGainProposal>& proposals)
{
    juce::Array<juce::var> array;
    for (const auto& proposal : proposals) {
        auto* object = new juce::DynamicObject();
        object->setProperty("trackId", proposal.trackId.toString());
        object->setProperty("name", proposal.name);
        object->setProperty("integratedLufs", proposal.integratedLufs);
        object->setProperty("truePeakDb", proposal.truePeakDb);
        object->setProperty("deltaDb", proposal.deltaDb);
        object->setProperty("predictedLufs", proposal.predictedLufs);
        object->setProperty("predictedTruePeakDb", proposal.predictedTruePeakDb);
        object->setProperty("clipped", proposal.clipped);
        array.add(juce::var(object));
    }
    return juce::var(array);
}

} // namespace kantus
