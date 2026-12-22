#include "engine/GainStaging.h"

#include "engine/AudioAnalysis.h"
#include "engine/KomitesController.h"
#include "engine/ProjectController.h"
#include "engine/TrackStacks.h"
#include "engine/UndoScope.h"

#include <cmath>
#include <map>

namespace kantus {
namespace {

constexpr double kTopOfFaderDb = 6.0;

bool hasWord(const juce::String& text, std::initializer_list<const char*> words)
{
    const auto tokens = juce::StringArray::fromTokens(text.toLowerCase(), " -_/,.()0123456789", "");
    for (const auto* word : words)
        for (const auto& token : tokens)
            if (token == word || token == juce::String(word) + "s")
                return true;
    return false;
}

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

MixPlace GainStaging::placeOf(te::AudioTrack& track)
{
    auto words = track.getName();

    if (komites::KomitesController::isPlayerTrack(track)) {
        const auto state = komites::KomitesController::PlayerState::fromValueTree(
            track.state.getChildWithName(komites::KomitesController::kStateNode));
        if (state.role == "bass")
            return MixPlace::bass;
        if (state.role.contains("drums"))
            return MixPlace::drums;
        if (hasWord(words, { "pad", "string", "choir", "ambient", "atmosphere", "texture", "drone" }))
            return MixPlace::behind;
        return MixPlace::around;
    }

    // "Bass drum" is a drum, "backing vocals" are no lead.
    if (hasWord(words, { "backing", "background", "bv", "pad", "string", "choir", "ambient", "atmosphere", "texture", "drone" }))
        return MixPlace::behind;
    if (hasWord(words, { "drum", "kit", "beat", "percussion", "perc", "kick", "snare", "hat", "tom", "cymbal", "shaker", "clap", "loop" }))
        return MixPlace::drums;
    if (hasWord(words, { "bass", "sub", "808" }))
        return MixPlace::bass;
    if (hasWord(words, { "voice", "vocal", "vox", "sing", "singer", "hum", "rap", "lead", "melody", "solo", "you" }))
        return MixPlace::voice;
    return MixPlace::around;
}

double GainStaging::levelOf(MixPlace place) noexcept
{
    switch (place) {
        case MixPlace::voice:  return 0.0;
        case MixPlace::drums:  return -1.5;
        case MixPlace::bass:   return -2.5;
        case MixPlace::around: return -5.0;
        case MixPlace::behind: return -8.0;
    }
    return 0.0;
}

std::vector<TrackGainProposal> GainStaging::propose(te::Edit& edit,
                                                    te::TimeRange range,
                                                    double targetLufs,
                                                    double ceilingDb,
                                                    const std::atomic<bool>* cancelFlag)
{
    std::vector<TrackGainProposal> proposals;
    const auto report = analysis::measureEdit(edit, range, true, {}, nullptr, cancelFlag);

    // The pads of a kit and the layers of a stack are balanced already: they move as one.
    struct Group {
        double energy = 0.0;
        double peakDb = -100.0;
        double faderDb = -100.0; ///< of its highest fader
        MixPlace place = MixPlace::around;
        std::vector<const analysis::BusMeasurement*> members;
    };
    std::vector<Group> groups;
    std::map<te::EditItemID, std::size_t> stacks;
    if (! analysis::runOnMessageThread([&] {
            for (const auto& bus : report.tracks) {
                auto* track = dynamic_cast<te::AudioTrack*>(te::findTrackForID(edit, te::EditItemID::fromVar(bus.id)));
                if (track == nullptr || bus.metrics.integratedLufs <= -99.0)
                    continue;

                auto* stack = TrackStacks::findMidiSummingStackForTrack(*track);
                std::size_t index = groups.size();
                if (stack != nullptr)
                    index = stacks.try_emplace(stack->itemID, index).first->second;
                if (index == groups.size()) {
                    groups.emplace_back();
                    groups.back().place = placeOf(*track);
                    if (stack != nullptr && hasWord(stack->getName(), { "drum", "kit", "beat" }))
                        groups.back().place = MixPlace::drums;
                }

                auto& group = groups[index];
                group.energy += std::pow(10.0, bus.metrics.integratedLufs / 10.0);
                group.peakDb = std::max(group.peakDb, bus.metrics.truePeakDb);
                if (auto* volume = track->getVolumePlugin())
                    group.faderDb = std::max(group.faderDb, static_cast<double>(volume->getVolumeDb()));
                group.members.push_back(&bus);
            }
        }, cancelFlag))
        return proposals;

    const auto moveOf = [targetLufs](const Group& group) {
        return targetLufs + levelOf(group.place) - 10.0 * std::log10(group.energy);
    };
    double tooHigh = 0.0;
    for (const auto& group : groups)
        tooHigh = std::max({ tooHigh, group.peakDb + moveOf(group) - ceilingDb, group.faderDb + moveOf(group) - kTopOfFaderDb });

    for (const auto& group : groups) {
        const double delta = moveOf(group) - tooHigh;

        for (const auto* bus : group.members) {
            TrackGainProposal proposal;
            proposal.trackId = te::EditItemID::fromVar(bus->id);
            proposal.name = bus->name;
            proposal.integratedLufs = bus->metrics.integratedLufs;
            proposal.truePeakDb = bus->metrics.truePeakDb;
            proposal.deltaDb = delta;
            proposal.predictedLufs = bus->metrics.integratedLufs + delta;
            proposal.predictedTruePeakDb = bus->metrics.truePeakDb + delta;
            proposals.push_back(proposal);
        }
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
        array.add(juce::var(object));
    }
    return juce::var(array);
}

} // namespace kantus
