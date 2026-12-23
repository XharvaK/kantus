#include "engine/VolumeShape.h"

#include "engine/AutomationController.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace kantus {

namespace {

using Point = AutomationController::Point;

constexpr double kEps = 1.0e-4;
/** A step in the volume takes this long, so it doesn't click. */
constexpr double kStepSeconds = 0.03;
/** How long a fade out stays silent when nothing plays after it: echoes and reverb end there. */
constexpr double kSilentTailBeats = 8.0;

te::AutomatableParameter* volumeOf(te::Edit& edit, te::AudioTrack* track)
{
    auto* plugin = track != nullptr ? track->getVolumePlugin() : edit.getMasterVolumePlugin().get();
    return plugin != nullptr ? plugin->volParam.get() : nullptr;
}

double stepBeats(const te::Edit& edit, double startBeat, double endBeat)
{
    const double bps = edit.tempoSequence.getBpmAt(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat))) / 60.0;
    return std::min(kStepSeconds * bps, (endBeat - startBeat) / 4.0);
}

/** A curve that is switched off would leave the change silent. */
void makeItPlay(AutomationController& automation, te::AudioTrack* track)
{
    if (track != nullptr && ! automation.isAutomationPlaybackActive(*track))
        automation.setTrackMode(*track, AutomationController::Mode::read);
}

bool playsAfter(te::Edit& edit, te::AudioTrack* only, double beat)
{
    for (auto* track : te::getAudioTracks(edit))
        if (track != nullptr && (only == nullptr || track == only))
            for (auto* clip : track->getClips())
                if (clip != nullptr && edit.tempoSequence.toBeats(clip->getPosition().getEnd()).inBeats() > beat + 0.01)
                    return true;
    return false;
}

} // namespace

bool VolumeShape::isDrawn(te::Edit& edit, te::AudioTrack* track)
{
    auto* volume = volumeOf(edit, track);
    return volume != nullptr && volume->getCurve().getNumPoints() > 0;
}

std::vector<VolumeShape::LinePoint> VolumeShape::songLine(te::Edit& edit)
{
    std::vector<LinePoint> line;
    auto* volume = volumeOf(edit, nullptr);
    if (volume == nullptr || volume->getCurve().getNumPoints() == 0)
        return line;
    double musicEnd = 0.0;
    for (auto* track : te::getAudioTracks(edit))
        for (auto* clip : track->getClips())
            musicEnd = std::max(musicEnd, edit.tempoSequence.toBeats(clip->getPosition().getEnd()).inBeats());

    const AutomationController automation(edit);
    float loudest = 0.0f;
    for (const auto& point : automation.getPoints(*volume)) {
        if (musicEnd > 0.0 && point.beat > musicEnd + kEps)
            break;
        line.push_back({ point.beat, point.value });
        loudest = std::max(loudest, point.value);
    }
    if (line.empty() || line.back().beat < musicEnd - kEps) {
        line.push_back({ musicEnd, automation.valueAt(*volume, musicEnd) });
        loudest = std::max(loudest, line.back().height);
    }
    for (auto& point : line)
        point.height = loudest > 0.0f ? point.height / loudest : 0.0f;
    return line;
}

VolumeShape::Result VolumeShape::flatten(te::Edit& edit, te::AudioTrack* track)
{
    auto* volume = volumeOf(edit, track);
    if (volume == nullptr || ! isDrawn(edit, track))
        return { false, "It has one volume all along already." };
    undo::beginTransaction(edit, "Remove Volume Curve");
    AutomationController(edit).clear(*volume);
    volume->updateFromAttachedValue();
    return { true, {} };
}

VolumeShape::Result VolumeShape::change(te::Edit& edit, te::AudioTrack* track, double startBeat, double endBeat, double byDb)
{
    auto* volume = volumeOf(edit, track);
    if (volume == nullptr)
        return { false, "This track has no volume." };
    if (startBeat < 0.0 || endBeat <= startBeat + kEps || ! std::isfinite(byDb) || std::abs(byDb) < 0.01)
        return { false, "The end must come after the start." };

    AutomationController automation(edit);
    const auto before = automation.getPoints(*volume);
    const double step = stepBeats(edit, startBeat, endBeat);
    const bool atStart = startBeat <= step; // the song starts with it, so there is nothing to step from
    const double from = atStart ? startBeat : startBeat + step, to = endBeat - step;
    bool changed = false;
    const auto louder = [&](float value) {
        const auto position = AutomationController::toParameterValue(*volume, value);
        const auto moved = juce::jlimit(0.0f, 1.0f, te::decibelsToVolumeFaderPosition(te::volumeFaderPositionToDB(position) + static_cast<float>(byDb)));
        changed = changed || std::abs(moved - position) > 1.0e-4f;
        return AutomationController::toNormalizedValue(*volume, moved);
    };
    const auto at = [&](double beat) { return automation.valueAt(*volume, beat); };

    std::vector<Point> points;
    for (const auto& point : before)
        if (point.beat < startBeat - kEps)
            points.push_back(point);
    if (! atStart)
        points.push_back({ startBeat, at(startBeat), 0.0f });
    points.push_back({ from, louder(at(from)), 0.0f });
    for (const auto& point : before)
        if (point.beat > from + kEps && point.beat < to - kEps)
            points.push_back({ point.beat, louder(point.value), point.curve });
    points.push_back({ to, louder(at(to)), 0.0f });
    points.push_back({ endBeat, at(endBeat), 0.0f });
    for (const auto& point : before)
        if (point.beat > endBeat + kEps)
            points.push_back(point);

    if (! changed)
        return { false, byDb > 0.0 ? "The fader can't go any higher." : "It is silent there already." };

    undo::beginTransaction(edit, "Change Volume");
    automation.setPoints(*volume, points);
    makeItPlay(automation, track);
    return { true, {} };
}

VolumeShape::Result VolumeShape::fade(te::Edit& edit, te::AudioTrack* track, double startBeat, double endBeat, bool in)
{
    auto* volume = volumeOf(edit, track);
    if (volume == nullptr)
        return { false, "This track has no volume." };
    if (startBeat < 0.0 || endBeat <= startBeat + kEps)
        return { false, "The end must come after the start." };

    AutomationController automation(edit);
    const auto before = automation.getPoints(*volume);
    const double step = stepBeats(edit, startBeat, endBeat), length = endBeat - startBeat;

    std::vector<double> beats;
    for (const double part : { 0.0, 0.1, 0.25, 0.5, 0.75, 0.9, 1.0 })
        beats.push_back(startBeat + part * length);
    for (const auto& point : before)
        if (point.beat > startBeat + kEps && point.beat < endBeat - kEps)
            beats.push_back(point.beat);
    std::sort(beats.begin(), beats.end());
    beats.erase(std::unique(beats.begin(), beats.end(), [](double a, double b) { return std::abs(a - b) < kEps; }), beats.end());

    // Between a straight line and an even fall in decibels: it is heard from the first bar to the last.
    const auto faded = [&](double beat) {
        const double there = juce::jlimit(0.0, 1.0, (beat - startBeat) / length);
        const double gain = std::pow(in ? there : 1.0 - there, 1.5);
        if (gain < 1.0e-4)
            return 0.0f;
        const auto position = AutomationController::toParameterValue(*volume, automation.valueAt(*volume, beat));
        const auto quieter = te::decibelsToVolumeFaderPosition(te::volumeFaderPositionToDB(position) + static_cast<float>(20.0 * std::log10(gain)));
        return AutomationController::toNormalizedValue(*volume, juce::jlimit(0.0f, 1.0f, quieter));
    };

    std::vector<Point> points;
    for (const auto& point : before)
        if (point.beat < startBeat - (in ? step : 0.0) - kEps)
            points.push_back(point);
    if (in && startBeat > step)
        points.push_back({ startBeat - step, automation.valueAt(*volume, startBeat - step), 0.0f });
    for (const double beat : beats)
        points.push_back({ beat, faded(beat), 0.0f });

    double back = endBeat;
    if (! in) {
        const double silent = playsAfter(edit, track, endBeat) ? 0.0 : kSilentTailBeats;
        if (silent > 0.0)
            points.push_back({ endBeat + silent, 0.0f, 0.0f });
        back = endBeat + silent + step;
        points.push_back({ back, automation.valueAt(*volume, back), 0.0f });
    }
    for (const auto& point : before)
        if (point.beat > back + kEps)
            points.push_back(point);

    undo::beginTransaction(edit, in ? "Fade In" : "Fade Out");
    automation.setPoints(*volume, points);
    makeItPlay(automation, track);
    return { true, {} };
}

} // namespace kantus
