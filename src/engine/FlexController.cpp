#include "engine/FlexController.h"
#include "engine/UndoScope.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <mutex>

namespace kantus {
namespace {

const juce::Identifier kFlexModeProperty("kantusFlexMode");

struct CacheEntry {
    juce::int64 modified = 0;
    std::vector<FlexController::Transient> transients;
};

std::mutex& cacheMutex()
{
    static std::mutex mutex;
    return mutex;
}

std::map<juce::String, CacheEntry>& cache()
{
    static std::map<juce::String, CacheEntry> entries;
    return entries;
}

FlexController::Mode modeFromClip(const te::WaveAudioClip& clip)
{
    const auto stored = clip.state.getProperty(kFlexModeProperty).toString();
    return FlexController::modeFromString(stored);
}

double swingOffset(double beat, double swing, bool triplet)
{
    const double subdivision = triplet ? 1.0 / 3.0 : 0.5;
    const double position = beat / subdivision;
    const double fraction = position - std::floor(position);
    if (fraction < 0.5)
        return beat;
    return beat + swing * subdivision * 0.5;
}

} // namespace

juce::String FlexController::modeToString(Mode mode)
{
    switch (mode) {
        case Mode::off: return "off";
        case Mode::monophonic: return "monophonic";
        case Mode::polyphonic: return "polyphonic";
        case Mode::slicing: return "slicing";
        case Mode::speed: return "speed";
    }
    return "off";
}

FlexController::Mode FlexController::modeFromString(const juce::String& text)
{
    const auto lower = text.trim().toLowerCase();
    if (lower == "monophonic") return Mode::monophonic;
    if (lower == "polyphonic") return Mode::polyphonic;
    if (lower == "slicing") return Mode::slicing;
    if (lower == "speed") return Mode::speed;
    return Mode::off;
}

te::TimeStretcher::Mode FlexController::engineMode(Mode mode)
{
    switch (mode) {
        case Mode::off:
        case Mode::speed:
            return te::TimeStretcher::disabled;
        case Mode::monophonic:
            return te::TimeStretcher::rubberbandMelodic;
        case Mode::polyphonic:
            return te::TimeStretcher::rubberbandMelodic;
        case Mode::slicing:
            return te::TimeStretcher::rubberbandPercussive;
    }
    return te::TimeStretcher::disabled;
}

FlexController::Mode FlexController::getMode(const te::WaveAudioClip& clip)
{
    return modeFromClip(clip);
}

bool FlexController::setMode(te::WaveAudioClip& clip, Mode mode)
{
    auto& um = clip.edit.getUndoManager();
    undo::beginTransaction(clip.edit, "Set Flex Mode");

    clip.state.setProperty(kFlexModeProperty, modeToString(mode), &um);
    clip.setTimeStretchMode(engineMode(mode));

    if (mode == Mode::speed) {
        clip.setAutoTempo(false);
        clip.setAutoPitch(false);
    } else if (mode != Mode::off) {
        clip.setAutoTempo(true);
    }

    return true;
}

bool FlexController::setAutoTempo(te::WaveAudioClip& clip, bool shouldFollowTempo)
{
    undo::beginTransaction(clip.edit, "Set Auto Tempo");
    clip.setAutoTempo(shouldFollowTempo);
    return true;
}

std::vector<FlexController::Transient> FlexController::detectTransients(const te::WaveAudioClip& clip,
                                                                        double riseDb,
                                                                        double minimumGapSeconds)
{
    auto file = juce::File(clip.state.getProperty(juce::Identifier("kantusSourceFile")).toString()); if (!file.existsAsFile()) file = clip.getOriginalFile(); if (!file.existsAsFile()) file = clip.getAudioFile().getFile();
    return detectTransientsInFile(file, riseDb, minimumGapSeconds);
}

std::vector<FlexController::Transient> FlexController::detectTransientsInFile(const juce::File& file,
                                                                              double riseDb,
                                                                              double minimumGapSeconds)
{
    if (!file.existsAsFile())
        return {};

    const auto modified = file.getLastModificationTime().toMilliseconds();
    const auto key = file.getFullPathName() + "|" + juce::String(riseDb, 3) + "|"
                     + juce::String(minimumGapSeconds, 4);

    {
        const std::lock_guard<std::mutex> lock(cacheMutex());
        const auto found = cache().find(key);
        if (found != cache().end() && found->second.modified == modified)
            return found->second.transients;
    }

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples <= 0) {
        return {};
    }

    const int blockSize = juce::jmax(64, juce::roundToInt(reader->sampleRate * 0.002));
    juce::AudioBuffer<float> buffer(juce::jmax(1, static_cast<int>(reader->numChannels)), blockSize);
    std::vector<double> envelopes;
    envelopes.reserve(static_cast<std::size_t>(reader->lengthInSamples / blockSize + 1));

    juce::int64 position = 0;
    while (position < reader->lengthInSamples) {
        const int wanted = static_cast<int>(std::min<juce::int64>(blockSize, reader->lengthInSamples - position));
        if (wanted <= 0)
            break;

        buffer.clear();
        reader->read(&buffer, 0, wanted, position, true, true);

        double sum = 0.0;
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
            const auto* samples = buffer.getReadPointer(ch);
            for (int i = 0; i < wanted; ++i)
                sum += static_cast<double>(samples[i]) * static_cast<double>(samples[i]);
        }
        envelopes.push_back(std::sqrt(sum / static_cast<double>(juce::jmax(1, buffer.getNumChannels() * wanted))));
        position += wanted;
    }

    std::vector<Transient> transients;
    if (envelopes.empty())
        return transients;

    const double blockSeconds = static_cast<double>(blockSize) / reader->sampleRate;
    double previous = envelopes.front();
    double lastTime = -1.0e9;

    for (std::size_t i = 1; i < envelopes.size(); ++i) {
        const double current = envelopes[i];
        if (current <= 1.0e-5) {
            previous = current;
            continue;
        }

        const double previousDb = juce::Decibels::gainToDecibels(previous, -100.0);
        const double currentDb = juce::Decibels::gainToDecibels(current, -100.0);
        const double rise = currentDb - previousDb;
        const double time = static_cast<double>(i) * blockSeconds;

        if (rise >= riseDb && time - lastTime >= minimumGapSeconds) {
            transients.push_back({ time, juce::jlimit(0.0, 1.0, rise / 30.0) });
            lastTime = time;
        }

        previous = current;
    }

    {
        const std::lock_guard<std::mutex> lock(cacheMutex());
        cache()[key] = { modified, transients };
    }

    return transients;
}

std::vector<FlexController::MarkerInfo> FlexController::getMarkers(const te::WaveAudioClip& clip)
{
    std::vector<MarkerInfo> result;
    const auto& markers = clip.getWarpTimeManager().getMarkers();
    result.reserve(static_cast<std::size_t>(markers.size()));

    for (int i = 0; i < markers.size(); ++i) {
        if (auto* marker = markers[i]) {
            result.push_back({ i,
                               marker->sourceTime.inSeconds(),
                               marker->warpTime.inSeconds() });
        }
    }
    return result;
}

int FlexController::addMarker(te::WaveAudioClip& clip, double sourceSeconds, double warpSeconds)
{
    undo::beginTransaction(clip.edit, "Add Flex Marker");
    return clip.getWarpTimeManager().insertMarker(
        te::WarpMarker(te::TimePosition::fromSeconds(juce::jmax(0.0, sourceSeconds)),
                       te::TimePosition::fromSeconds(juce::jmax(0.0, warpSeconds))));
}

bool FlexController::moveMarker(te::WaveAudioClip& clip, int index, double warpSeconds,
                                bool beginTransaction)
{
    const auto& markers = clip.getWarpTimeManager().getMarkers();
    if (index < 0 || index >= markers.size())
        return false;

    if (beginTransaction)
        undo::beginTransaction(clip.edit, "Move Flex Marker");

    clip.getWarpTimeManager().moveMarker(index,
                                         te::TimePosition::fromSeconds(juce::jmax(0.0, warpSeconds)));
    return true;
}

bool FlexController::removeMarker(te::WaveAudioClip& clip, int index)
{
    const auto& markers = clip.getWarpTimeManager().getMarkers();
    if (index < 0 || index >= markers.size())
        return false;

    undo::beginTransaction(clip.edit, "Remove Flex Marker");
    clip.getWarpTimeManager().removeMarker(index);
    return true;
}

int FlexController::quantize(te::WaveAudioClip& clip,
                             double strength,
                             bool triplets,
                             double swing,
                             double riseDb,
                             double minimumGapSeconds)
{
    const auto transients = detectTransients(clip, riseDb, minimumGapSeconds);
    if (transients.empty())
        return 0;

    auto& manager = clip.getWarpTimeManager();
    undo::beginTransaction(clip.edit, "Quantize Flex Audio");

    const auto clipStart = clip.getPosition().getStart();
    const auto clipStartBeat = clip.edit.tempoSequence.toBeats(clipStart).inBeats();
    const auto startOfSource = clip.getPosition().getStartOfSource();
    const double sourceOffsetSeconds = clip.getPosition().getOffset().inSeconds();
    const double subdivision = triplets ? 1.0 / 3.0 : 0.25;
    const double amount = juce::jlimit(0.0, 1.0, strength);

    int added = 0;
    for (const auto& transient : transients) {
        // WarpTimeManager markers are clip-local. Transient times come from the
        // source file, so subtract the clip's trim offset and map through the
        // clip start instead of assuming the clip begins at source zero.
        const double localSourceSeconds = transient.seconds - sourceOffsetSeconds;
        if (localSourceSeconds < 0.0)
            continue;

        const auto source = te::TimePosition::fromSeconds(localSourceSeconds);
        const auto timelineTime = startOfSource
                                  + te::TimeDuration::fromSeconds(transient.seconds);
        const double currentBeat = clip.edit.tempoSequence.toBeats(timelineTime).inBeats();
        const double localBeat = currentBeat - clipStartBeat;
        const double targetBeat = clipStartBeat + std::round(localBeat / subdivision) * subdivision;
        const double swungBeat = swingOffset(targetBeat, juce::jlimit(0.0, 1.0, swing), triplets);
        const double finalBeat = currentBeat + (swungBeat - currentBeat) * amount;
        const auto target = clip.edit.tempoSequence.toTime(te::BeatPosition::fromBeats(finalBeat));
        const auto targetLocal = te::TimePosition::fromSeconds(
            target.inSeconds() - clipStart.inSeconds());

        if (manager.insertMarker(te::WarpMarker(source, targetLocal)) >= 0)
            ++added;
    }

    return added;
}

juce::var FlexController::toJson(const te::WaveAudioClip& clip)
{
    auto* object = new juce::DynamicObject();
    object->setProperty("mode", modeToString(getMode(clip)));
    object->setProperty("autoTempo", clip.getAutoTempo());
    object->setProperty("sourceLengthSeconds", clip.getSourceLength().inSeconds());
    object->setProperty("actualTimeStretchMode",
                        te::TimeStretcher::getNameOfMode(clip.getActualTimeStretchMode()));

    juce::Array<juce::var> markerArray;
    for (const auto& marker : getMarkers(clip)) {
        auto* entry = new juce::DynamicObject();
        entry->setProperty("index", marker.index);
        entry->setProperty("sourceSeconds", marker.sourceSeconds);
        entry->setProperty("warpSeconds", marker.warpSeconds);
        markerArray.add(juce::var(entry));
    }
    object->setProperty("markers", juce::var(markerArray));

    juce::Array<juce::var> transientArray;
    for (const auto& transient : detectTransients(clip)) {
        auto* entry = new juce::DynamicObject();
        entry->setProperty("seconds", transient.seconds);
        entry->setProperty("strength", transient.strength);
        transientArray.add(juce::var(entry));
    }
    object->setProperty("transients", juce::var(transientArray));

    return juce::var(object);
}

} // namespace kantus
