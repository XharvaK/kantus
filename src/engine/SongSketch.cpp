#include "engine/SongSketch.h"

#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/KomitesController.h"
#include "engine/MarkerController.h"
#include "engine/MediaFoundationAudio.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace kantus {

namespace {

constexpr double kSoundFrameSeconds = 0.02;
constexpr double kSoundFloorDb = -50.0;
constexpr double kSoundRangeDb = 35.0;
constexpr double kRangePadBefore = 0.15;
constexpr double kRangePadAfter = 0.30;
constexpr double kMinimumTrimSeconds = 0.25;
const juce::Identifier silenceCutId("kantusSilenceCut");

int nearestBeatIndex(const std::vector<double>& beats, double timeSeconds)
{
    if (beats.empty())
        return -1;

    int best = 0;
    double bestDistance = std::abs(beats.front() - timeSeconds);
    for (int i = 1; i < static_cast<int>(beats.size()); ++i) {
        const double distance = std::abs(beats[static_cast<std::size_t>(i)] - timeSeconds);
        if (distance < bestDistance) {
            bestDistance = distance;
            best = i;
        }
    }
    return best;
}

void rebuildDownbeats(BeatGridAnalysis& grid)
{
    grid.downbeatSeconds.clear();
    if (grid.beatSeconds.empty())
        return;

    const int step = std::max(1, grid.numerator);
    const int anchor = nearestBeatIndex(grid.beatSeconds, grid.firstDownbeatSeconds);
    if (anchor < 0)
        return;

    for (int i = anchor; i < static_cast<int>(grid.beatSeconds.size()); i += step)
        grid.downbeatSeconds.push_back(grid.beatSeconds[static_cast<std::size_t>(i)]);
    for (int i = anchor - step; i >= 0; i -= step)
        grid.downbeatSeconds.push_back(grid.beatSeconds[static_cast<std::size_t>(i)]);

    std::sort(grid.downbeatSeconds.begin(), grid.downbeatSeconds.end());
}

bool hasStarterDemoProperty(const te::Clip& clip)
{
    return static_cast<bool>(clip.state.getProperty("kantusStarterDemo", false));
}

} // namespace

juce::Range<double> SongSketch::findSoundRange(const juce::AudioBuffer<float>& audio, double sampleRate)
{
    const int numSamples = audio.getNumSamples();
    const int numChannels = audio.getNumChannels();
    if (numSamples <= 0 || numChannels <= 0 || sampleRate <= 0.0)
        return { 0.0, 0.0 };

    const int frameSamples = std::max(1, static_cast<int>(std::lround(sampleRate * kSoundFrameSeconds)));
    const int numFrames = (numSamples + frameSamples - 1) / frameSamples;
    if (numFrames <= 0)
        return { 0.0, 0.0 };

    std::vector<double> frameRms(static_cast<std::size_t>(numFrames), 0.0);
    double loudest = 0.0;

    for (int frame = 0; frame < numFrames; ++frame) {
        const int start = frame * frameSamples;
        const int count = std::min(frameSamples, numSamples - start);
        if (count <= 0)
            continue;

        double sumSquares = 0.0;
        for (int i = start; i < start + count; ++i) {
            double mono = 0.0;
            for (int channel = 0; channel < numChannels; ++channel)
                mono += static_cast<double>(audio.getSample(channel, i));
            mono /= static_cast<double>(numChannels);
            sumSquares += mono * mono;
        }
        const double rms = std::sqrt(sumSquares / static_cast<double>(count));
        frameRms[static_cast<std::size_t>(frame)] = rms;
        loudest = std::max(loudest, rms);
    }

    const double floorRms = std::pow(10.0, kSoundFloorDb / 20.0);
    const double relativeRms = loudest * std::pow(10.0, -kSoundRangeDb / 20.0);
    const double threshold = std::max(floorRms, relativeRms);

    int first = -1;
    int last = -1;
    for (int frame = 0; frame < numFrames; ++frame) {
        if (frameRms[static_cast<std::size_t>(frame)] > threshold) {
            if (first < 0)
                first = frame;
            last = frame;
        }
    }

    if (first < 0)
        return { 0.0, 0.0 };

    const double totalSeconds = static_cast<double>(numSamples) / sampleRate;
    const double firstStart = static_cast<double>(first * frameSamples) / sampleRate;
    const double lastEnd = static_cast<double>(std::min(numSamples, (last + 1) * frameSamples)) / sampleRate;
    const double startSeconds = std::max(0.0, firstStart - kRangePadBefore);
    const double endSeconds = std::min(totalSeconds, lastEnd + kRangePadAfter);
    if (endSeconds <= startSeconds)
        return { 0.0, 0.0 };

    return { startSeconds, endSeconds };
}

bool SongSketch::trimClipToSound(te::WaveAudioClip& clip, juce::Range<double> soundInClip)
{
    const auto pos = clip.getPosition();
    const double currentLength = pos.getLength().inSeconds();
    if (currentLength <= 0.0 || ! std::isfinite(currentLength))
        return false;

    const double rangeStart = std::max(0.0, soundInClip.getStart());
    const double rangeEnd = std::min(currentLength, soundInClip.getEnd());
    if (! std::isfinite(rangeStart) || ! std::isfinite(rangeEnd))
        return false;

    const double keptLength = rangeEnd - rangeStart;
    if (keptLength <= 1.0e-6)
        return false;

    const double removed = currentLength - keptLength;
    if (removed < kMinimumTrimSeconds - 1.0e-9)
        return false;

    const double oldStart = pos.getStart().inSeconds();
    clip.setStart(te::TimePosition::fromSeconds(oldStart + rangeStart), true, true);
    clip.setLength(te::TimeDuration::fromSeconds(keptLength), true);
    clip.state.setProperty(silenceCutId, getSilenceCut(clip) + rangeStart, &clip.edit.getUndoManager());
    return true;
}

double SongSketch::getSilenceCut(const te::Clip& clip)
{
    const double seconds = clip.state.getProperty(silenceCutId, 0.0);
    return std::isfinite(seconds) ? std::max(0.0, seconds) : 0.0;
}

bool SongSketch::isBlankForSketch(const te::Edit& edit, te::EditItemID ignoreClip)
{
    for (auto* track : te::getAllTracks(edit))
        if (track != nullptr && komites::KomitesController::isPlayerTrack(*track))
            return false;

    for (auto* clipTrack : te::getClipTracks(edit)) {
        if (clipTrack == nullptr)
            continue;

        for (auto* clip : clipTrack->getClips()) {
            if (clip == nullptr)
                continue;
            if (ignoreClip.isValid() && clip->itemID == ignoreClip)
                continue;
            if (! hasStarterDemoProperty(*clip))
                return false;
        }
    }

    return ArrangementController::getSections(edit).empty();
}

AudioToMidiResult SongSketch::withTempoFactor(const AudioToMidiResult& base,
                                              double factor,
                                              const AudioToMidiOptions& options)
{
    if (! base.beatGrid.ok || base.resolvedMode == AudioToMidiMode::polyphonic)
        return base;

    const bool doubleIt = std::abs(factor - 2.0) < 1.0e-9;
    const bool halfIt = std::abs(factor - 0.5) < 1.0e-9;
    if (! doubleIt && ! halfIt)
        return base;

    AudioToMidiResult result = base;
    auto& grid = result.beatGrid;

    if (doubleIt) {
        grid.bpm *= 2.0;
        std::vector<double> newBeats;
        if (! grid.beatSeconds.empty()) {
            newBeats.reserve(grid.beatSeconds.size() * 2 - 1);
            for (std::size_t i = 0; i < grid.beatSeconds.size(); ++i) {
                if (i > 0)
                    newBeats.push_back(0.5 * (grid.beatSeconds[i - 1] + grid.beatSeconds[i]));
                newBeats.push_back(grid.beatSeconds[i]);
            }
        }
        grid.beatSeconds = std::move(newBeats);
    } else {
        grid.bpm *= 0.5;
        if (! grid.beatSeconds.empty()) {
            const int nearest = nearestBeatIndex(grid.beatSeconds, grid.firstDownbeatSeconds);
            const int parity = std::max(0, nearest) % 2;
            std::vector<double> newBeats;
            newBeats.reserve((grid.beatSeconds.size() + 1) / 2);
            for (std::size_t i = static_cast<std::size_t>(parity); i < grid.beatSeconds.size(); i += 2)
                newBeats.push_back(grid.beatSeconds[i]);
            grid.beatSeconds = std::move(newBeats);
        }
    }

    rebuildDownbeats(grid);
    return AudioToMidiEngine::refinalise(result, options);
}

AudioToMidiResult SongSketch::withDownbeatShift(const AudioToMidiResult& base,
                                                int beats,
                                                const AudioToMidiOptions& options)
{
    if (! base.beatGrid.ok || base.resolvedMode == AudioToMidiMode::polyphonic)
        return base;
    if (beats == 0)
        return base;

    AudioToMidiResult result = base;
    auto& grid = result.beatGrid;

    const double bpm = grid.bpm > 20.0 && std::isfinite(grid.bpm) ? grid.bpm : 120.0;
    const double secondsPerBeat = 60.0 / bpm;
    double newDownbeat = grid.firstDownbeatSeconds;

    if (grid.beatSeconds.empty()) {
        newDownbeat += static_cast<double>(beats) * secondsPerBeat;
    } else {
        const int count = static_cast<int>(grid.beatSeconds.size());
        const int nearest = nearestBeatIndex(grid.beatSeconds, grid.firstDownbeatSeconds);
        const int target = nearest + beats;
        if (target < 0)
            newDownbeat = grid.beatSeconds.front() + static_cast<double>(target) * secondsPerBeat;
        else if (target >= count)
            newDownbeat = grid.beatSeconds.back()
                          + static_cast<double>(target - (count - 1)) * secondsPerBeat;
        else
            newDownbeat = grid.beatSeconds[static_cast<std::size_t>(target)];
    }

    if (newDownbeat < -1.0e-9 || newDownbeat > base.audioDurationSeconds + 1.0e-9)
        return base;

    grid.firstDownbeatSeconds = std::clamp(newDownbeat,
                                           0.0,
                                           std::max(0.0, base.audioDurationSeconds));
    rebuildDownbeats(grid);
    return AudioToMidiEngine::refinalise(result, options);
}

std::vector<SketchSection> SongSketch::proposeSections(const AudioToMidiResult& result)
{
    std::vector<SketchSection> sections;
    if (result.notes.empty()) {
        sections.push_back({ "Verse", 0, 1 });
        return sections;
    }

    const auto& grid = result.beatGrid;
    const double bpm = grid.bpm > 20.0 && std::isfinite(grid.bpm) ? grid.bpm : 120.0;
    const double fallbackBpm = bpm;
    const int numerator = std::max(1, grid.numerator);
    const double barLengthSeconds = std::max(1.0e-6, static_cast<double>(numerator) * 60.0 / bpm);
    const double firstDownbeat = std::isfinite(grid.firstDownbeatSeconds) ? grid.firstDownbeatSeconds : 0.0;

    double lastNoteEnd = 0.0;
    for (const auto& note : result.notes)
        lastNoteEnd = std::max(lastNoteEnd, note.startSeconds + std::max(0.0, note.durationSeconds));

    const double span = lastNoteEnd - firstDownbeat;
    const int numBars = std::max(1, static_cast<int>(std::ceil(span / barLengthSeconds - 1.0e-9)));

    struct BarInfo
    {
        bool hasNote = false;
        double pitchSum = 0.0;
        int noteCount = 0;
        double chordOverlap = 0.0;
        juce::String chord;
    };

    std::vector<BarInfo> bars(static_cast<std::size_t>(numBars));

    const auto barStartSeconds = [&](int bar) {
        return firstDownbeat + static_cast<double>(bar) * barLengthSeconds;
    };
    const auto barEndSeconds = [&](int bar) {
        return barStartSeconds(bar) + barLengthSeconds;
    };

    for (const auto& note : result.notes) {
        const double noteStart = note.startSeconds;
        const double noteEnd = note.startSeconds + std::max(0.0, note.durationSeconds);
        for (int bar = 0; bar < numBars; ++bar) {
            const double barStart = barStartSeconds(bar);
            const double barEnd = barEndSeconds(bar);
            const bool startsInBar = noteStart >= barStart - 1.0e-9 && noteStart < barEnd - 1.0e-9;
            const bool soundsInBar = noteEnd > barStart + 1.0e-9 && noteStart < barEnd - 1.0e-9;
            if (startsInBar || soundsInBar) {
                auto& info = bars[static_cast<std::size_t>(bar)];
                info.hasNote = true;
                info.pitchSum += static_cast<double>(note.pitch);
                ++info.noteCount;
            }
        }
    }

    for (const auto& chord : result.inferredChords) {
        if (chord.name.trim().isEmpty())
            continue;
        const double chordStart = AudioToMidiEngine::quarterBeatsToSeconds(chord.startBeat, grid, fallbackBpm);
        const double chordEnd = AudioToMidiEngine::quarterBeatsToSeconds(chord.endBeat, grid, fallbackBpm);
        if (chordEnd <= chordStart)
            continue;

        for (int bar = 0; bar < numBars; ++bar) {
            const double barStart = barStartSeconds(bar);
            const double barEnd = barEndSeconds(bar);
            const double overlap = std::min(barEnd, chordEnd) - std::max(barStart, chordStart);
            if (overlap <= 1.0e-9)
                continue;

            auto& info = bars[static_cast<std::size_t>(bar)];
            if (overlap > info.chordOverlap + 1.0e-12) {
                info.chordOverlap = overlap;
                info.chord = chord.name.trim();
            }
        }
    }

    int firstNoteBar = -1;
    for (int bar = 0; bar < numBars; ++bar) {
        if (bars[static_cast<std::size_t>(bar)].hasNote) {
            firstNoteBar = bar;
            break;
        }
    }

    if (firstNoteBar < 0) {
        sections.push_back({ "Intro", 0, numBars });
        return sections;
    }

    if (firstNoteBar > 0)
        sections.push_back({ "Intro", 0, firstNoteBar });

    const int restStart = firstNoteBar;
    const int restBars = numBars - restStart;

    int blockBars;
    if (restBars >= 16)
        blockBars = 8;
    else if (restBars >= 8)
        blockBars = 4;
    else
        blockBars = restBars;

    std::vector<int> blockSizes;
    if (restBars < 8) {
        blockSizes.push_back(restBars);
    } else {
        int pos = 0;
        while (pos < restBars) {
            const int remaining = restBars - pos;
            if (remaining <= blockBars) {
                if (! blockSizes.empty() && remaining < blockBars / 2)
                    blockSizes.back() += remaining;
                else
                    blockSizes.push_back(remaining);
                break;
            }
            blockSizes.push_back(blockBars);
            pos += blockBars;
        }
    }

    struct Block
    {
        int startBar = 0;
        int bars = 0;
        juce::String name;
    };

    std::vector<Block> blocks;
    int cursor = restStart;
    for (const int size : blockSizes) {
        blocks.push_back({ cursor, size, {} });
        cursor += size;
    }

    const auto blockMeanPitch = [&](const Block& block) {
        double sum = 0.0;
        int count = 0;
        for (int i = 0; i < block.bars; ++i) {
            const int bar = block.startBar + i;
            if (bar < 0 || bar >= numBars)
                continue;
            const auto& info = bars[static_cast<std::size_t>(bar)];
            sum += info.pitchSum;
            count += info.noteCount;
        }
        return count > 0 ? sum / static_cast<double>(count) : 0.0;
    };

    const auto isSimilar = [&](const Block& a, const Block& b) {
        const int shared = std::min(a.bars, b.bars);
        if (shared <= 0)
            return false;
        int same = 0;
        for (int i = 0; i < shared; ++i) {
            const int barA = a.startBar + i;
            const int barB = b.startBar + i;
            if (barA >= 0 && barA < numBars && barB >= 0 && barB < numBars
                && bars[static_cast<std::size_t>(barA)].chord
                       == bars[static_cast<std::size_t>(barB)].chord)
                ++same;
        }
        return same * 4 >= shared * 3;
    };

    const double firstVersePitch = blocks.empty() ? 0.0 : blockMeanPitch(blocks.front());

    for (std::size_t i = 0; i < blocks.size(); ++i) {
        auto& block = blocks[i];
        if (i == 0) {
            block.name = "Verse";
            continue;
        }

        int match = -1;
        for (std::size_t j = 0; j < i; ++j) {
            if (isSimilar(block, blocks[j])) {
                match = static_cast<int>(j);
                break;
            }
        }

        if (match >= 0) {
            const auto matchedName = blocks[static_cast<std::size_t>(match)].name;
            if (matchedName == "Verse" && blockMeanPitch(block) - firstVersePitch >= 2.0)
                block.name = "Chorus";
            else
                block.name = matchedName;
        } else {
            const bool isLast = i + 1 == blocks.size();
            if (isLast && block.bars < blockBars) {
                block.name = "Outro";
            } else {
                const bool hasChorus = std::any_of(blocks.begin(), blocks.begin() + static_cast<std::ptrdiff_t>(i),
                                                   [](const Block& b) { return b.name == "Chorus"; });
                block.name = hasChorus ? "Bridge" : "Chorus";
            }
        }
    }

    for (const auto& block : blocks) {
        if (! sections.empty() && sections.back().name == block.name
            && sections.back().startBar + sections.back().bars == block.startBar) {
            sections.back().bars += block.bars;
        } else {
            sections.push_back({ block.name, block.startBar, block.bars });
        }
    }

    return sections;
}

/** Where the band plays with a recording: its sections, or as long as it lasts, in whole bars. */
static komites::PartWriter::Place placeOf(te::Edit& edit, const te::Clip& clip)
{
    const auto beatOf = [&edit](te::TimePosition time) { return edit.tempoSequence.toBeats(time).inBeats(); };
    const auto range = clip.getEditTimeRange();
    const double clipStart = beatOf(range.getStart()), clipEnd = beatOf(range.getEnd());
    double start = clipStart, end = clipEnd;
    bool hasSections = false;

    for (const auto& section : ArrangementController::getSections(edit))
        if (section.endBeat > clipStart + 0.1 && section.startBeat < clipEnd - 0.1) {
            start = hasSections ? std::min(start, section.startBeat) : section.startBeat;
            end = hasSections ? std::max(end, section.endBeat) : section.endBeat;
            hasSections = true;
        }

    const auto& signature = edit.tempoSequence.getTimeSigAt(te::BeatPosition::fromBeats(start));
    const double bar = signature.numerator.get() * 4.0 / std::max(1, static_cast<int>(signature.denominator.get()));
    start = bar * std::floor(start / bar + 1.0e-3);
    end = bar * std::ceil(end / bar - 1.0e-3);

    for (const auto& place : komites::PartWriter::placesFor(edit))
        if (place.name != "Cycle" && std::abs(place.startBeat - start) < 1.0e-3 && place.endBeat <= end + 1.0e-3
            && place.endBeat > end - bar)
            return { place.name, start, end, 0 };

    return { "Range", start, end, 0 };
}

SketchApplyReceipt SongSketch::applySongSketch(AudioSession& session,
                                               te::WaveAudioClip& clip,
                                               const AudioToMidiResult& result,
                                               const SketchApplyOptions& options)
{
    SketchApplyReceipt receipt;
    auto& edit = session.getEdit();
    receipt.firstSectionBeat = edit.tempoSequence.toBeats(clip.getPosition().getStart()).inBeats();

    if (! result.ok) {
        receipt.error = result.error.isNotEmpty() ? result.error : juce::String("Audio transcription failed.");
        return receipt;
    }

    const juce::String label = options.undoLabel.trim().isNotEmpty() ? options.undoLabel
                                                                     : juce::String("Song from a Hum");

    undo::beginTransaction(edit, label);
    {
        undo::BatchScope scope;

        if (options.replaceStarterDemo) {
            juce::Array<te::Clip*> demoClips;
            for (auto* clipTrack : te::getClipTracks(edit)) {
                if (clipTrack == nullptr)
                    continue;
                for (auto* c : clipTrack->getClips())
                    if (c != nullptr && hasStarterDemoProperty(*c))
                        demoClips.add(c);
            }
            for (auto* c : demoClips)
                c->removeFromParent();
        }

        AudioToMidiApplyOptions applyOpts = options.apply;
        applyOpts.undoLabel = label;
        // A beat is what the kit plays, so the mouth behind it goes silent. A hum stays, unless asked.
        applyOpts.notesReplaceRecording = ! options.muteMelody && result.resolvedMode == AudioToMidiMode::drumsPercussion;
        receipt.apply = AudioToMidiWorkflow::applyToEdit(session, &clip, result, applyOpts);

        if (receipt.apply.ok) {
            if (options.writeSections && ! options.sections.empty()
                && ArrangementController::getSections(edit).empty()) {
                const double downbeatBeat = std::max(0.0, receipt.apply.firstDownbeatProjectBeat);
                const auto& signature = edit.tempoSequence.getTimeSigAt(
                    te::BeatPosition::fromBeats(downbeatBeat));
                const double beatsPerBar = static_cast<double>(std::max(1, signature.numerator.get()))
                                           * 4.0
                                           / static_cast<double>(std::max(1, static_cast<int>(signature.denominator.get())));

                for (const auto& section : options.sections) {
                    const double startBeat = receipt.apply.firstDownbeatProjectBeat
                                             + static_cast<double>(section.startBar) * beatsPerBar;
                    const double lengthBeats = static_cast<double>(section.bars) * beatsPerBar;
                    const auto added = MarkerController::add(edit, section.name, startBeat, lengthBeats);
                    if (added.ok) {
                        if (receipt.sectionsWritten == 0)
                            receipt.firstSectionBeat = startBeat;
                        ++receipt.sectionsWritten;
                    }
                }
            }

            if (receipt.sectionsWritten > 0)
                MarkerController::setGlobalTracksVisible(edit, true);

            if (options.muteMelody && receipt.apply.midiTrackId.isNotEmpty()) {
                const auto trackId = te::EditItemID::fromString(receipt.apply.midiTrackId);
                for (auto* track : te::getAudioTracks(edit)) {
                    if (track != nullptr && track->itemID == trackId) {
                        session.getProjectController().setTrackMuted(*track, true);
                        break;
                    }
                }
            }
        }
    }
    undo::nameTransaction(edit, label);

    receipt.ok = receipt.apply.ok;
    receipt.error = receipt.apply.error;
    if (receipt.sectionsWritten == 0)
        receipt.firstSectionBeat = edit.tempoSequence.toBeats(clip.getPosition().getStart()).inBeats();

    if (receipt.ok && ! receipt.apply.bandTrackIds.isEmpty())
        if (auto* writer = session.getPartWriter())
            receipt.writing = writer->writeBand(receipt.apply.bandTrackIds, placeOf(edit, clip));

    return receipt;
}

juce::File SongSketch::convertForImport(AudioSession& session,
                                        const juce::File& source,
                                        juce::String* error)
{
    if (! isMediaFoundationAudioExtension(source.getFileExtension()))
        return source;

    auto folder = session.getImportedAudioFolder();
    if (folder == juce::File{}) {
        if (error != nullptr)
            *error = "Could not find an import folder.";
        return {};
    }

    folder.createDirectory();

    const auto stem = source.getFileNameWithoutExtension();
    auto destination = folder.getChildFile(stem + ".wav");
    for (int copy = 2; destination.existsAsFile() && copy < 100000; ++copy)
        destination = folder.getChildFile(stem + " " + juce::String(copy) + ".wav");

    if (! decodeToWav(source, destination, error))
        return {};

    return destination;
}

} // namespace kantus
