#include "engine/commands/CommandModules.h"

#include "engine/AudioAnalysis.h"
#include "engine/ChordController.h"
#include "engine/ChordDetector.h"
#include "engine/commands/CommandSchemaHelpers.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_events/juce_events.h>
#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <functional>
#include <limits>
#include <memory>
#include <utility>
#include <vector>

namespace kantus {

namespace {

namespace te = tracktion;

struct TempFileGuard
{
    TempFileGuard()
    {
        file = juce::File::getSpecialLocation(juce::File::tempDirectory)
                   .getChildFile("kantus-chord-detect-"
                                 + juce::String::toHexString(juce::Time::currentTimeMillis())
                                 + "-" + juce::String(juce::Random::getSystemRandom().nextInt(100000))
                                 + ".wav");
    }

    ~TempFileGuard() { file.deleteFile(); }

    juce::File file;
};

double beatsPerBarAt(const te::Edit& edit, double beat)
{
    const auto& signature = edit.tempoSequence.getTimeSigAt(te::BeatPosition::fromBeats(beat));
    const double denom = juce::jmax(1, signature.denominator.get());
    return juce::jmax(1.0, static_cast<double>(signature.numerator.get()) * (4.0 / denom));
}

bool clipBeatRange(te::Edit& edit, te::Clip& clip, double& startBeat, double& endBeat)
{
    startBeat = edit.tempoSequence.toBeats(clip.getPosition().getStart()).inBeats();
    endBeat = edit.tempoSequence.toBeats(clip.getPosition().getEnd()).inBeats();
    return endBeat > startBeat;
}

bool readRange(const juce::var& args,
               double clipStartBeat,
               double clipEndBeat,
               double& rangeStartBeat,
               double& rangeEndBeat)
{
    rangeStartBeat = clipStartBeat;
    rangeEndBeat = clipEndBeat;

    const auto range = commands::argValue(args, "range");

    if (range.isObject()) {
        const auto start = commands::argValue(range, "startBeat");
        const auto end = commands::argValue(range, "endBeat");

        if (commands::isNumericVar(start))
            rangeStartBeat = static_cast<double>(start);

        if (commands::isNumericVar(end))
            rangeEndBeat = static_cast<double>(end);
    }

    if (! std::isfinite(rangeStartBeat) || ! std::isfinite(rangeEndBeat))
        return false;

    rangeStartBeat = juce::jmax(clipStartBeat, rangeStartBeat);
    rangeEndBeat = juce::jmin(clipEndBeat, rangeEndBeat);

    return rangeEndBeat > rangeStartBeat;
}

std::vector<ChordDetectorNote> collectMidiNotes(te::Edit& edit,
                                                te::MidiClip& clip,
                                                double rangeStartBeat,
                                                double rangeEndBeat)
{
    std::vector<ChordDetectorNote> notes;
    const auto pos = clip.getPosition();
    const double clipStartB = edit.tempoSequence.toBeats(pos.getStart()).inBeats();
    const double clipEndB = edit.tempoSequence.toBeats(pos.getEnd()).inBeats();

    if (clipEndB <= rangeStartBeat + 1.0e-6 || clipStartB >= rangeEndBeat - 1.0e-6)
        return notes;

    const auto& seq = clip.getSequence();
    const bool looping = clip.isLooping();
    const double loopStartB = looping ? clip.getLoopStartBeats().inBeats() : 0.0;
    const double loopLenB = looping ? clip.getLoopLengthBeats().inBeats() : 0.0;
    const double offsetB = clip.getOffsetInBeats().inBeats();

    auto appendNote = [&](const te::MidiNote& note, double absStart, double absEnd) {
        const double clampedStart = juce::jmax(rangeStartBeat, juce::jmax(clipStartB, absStart));
        const double clampedEnd = juce::jmin(rangeEndBeat, juce::jmin(clipEndB, absEnd));
        if (clampedEnd <= clampedStart + 1.0e-4)
            return;

        ChordDetectorNote detectorNote;
        detectorNote.startBeat = clampedStart - rangeStartBeat;
        detectorNote.lengthBeats = clampedEnd - clampedStart;
        detectorNote.pitch = note.getNoteNumber();
        detectorNote.velocity = juce::jlimit(0.0f, 1.0f,
                                             static_cast<float>(note.getVelocity()) / 127.0f);
        notes.push_back(detectorNote);
    };

    if (looping && loopLenB > 1.0e-4) {
        const double winStartInClip = juce::jmax(0.0, rangeStartBeat - clipStartB) + offsetB;
        const double winEndInClip = juce::jmin(clipEndB - clipStartB, rangeEndBeat - clipStartB) + offsetB;
        const int firstRep = static_cast<int>(std::floor((winStartInClip - loopStartB) / loopLenB));
        const int lastRep = static_cast<int>(std::ceil((winEndInClip - loopStartB) / loopLenB));

        for (int rep = juce::jmax(0, firstRep); rep <= lastRep; ++rep) {
            const double cycleStartInClip = rep * loopLenB;

            for (auto* note : seq.getNotes()) {
                if (note == nullptr || note->isMute())
                    continue;

                const double noteInLoop = note->getStartBeat().inBeats() - loopStartB;
                if (noteInLoop < -1.0e-4 || noteInLoop >= loopLenB - 1.0e-4)
                    continue;

                const double absStart = clipStartB + (cycleStartInClip - offsetB) + noteInLoop;
                const double maxLen = juce::jmin(note->getLengthBeats().inBeats(), loopLenB - noteInLoop);
                appendNote(*note, absStart, absStart + maxLen);
            }
        }
    } else {
        for (auto* note : seq.getNotes()) {
            if (note == nullptr || note->isMute())
                continue;

            const double absStart = clipStartB - offsetB + note->getStartBeat().inBeats();
            appendNote(*note, absStart, absStart + note->getLengthBeats().inBeats());
        }
    }

    return notes;
}

bool rangeHasTempoVariation(te::Edit& edit,
                            double rangeStartBeat,
                            double rangeEndBeat,
                            const te::TimeRange& timeRange)
{
    for (int i = 0; i < edit.tempoSequence.getNumTempos(); ++i) {
        if (auto* tempo = edit.tempoSequence.getTempo(i))
        {
            const double point = tempo->getStartBeat().inBeats();
            if (point > rangeStartBeat + 1.0e-6 && point < rangeEndBeat - 1.0e-6)
                return true;
        }
    }

    // A tempo curve between two points has no interior tempo start beat to trip the scan
    // above, so sample the range's BPM too.
    const double startBpm = edit.tempoSequence.getBpmAt(timeRange.getStart());
    for (int i = 1; i <= 8; ++i) {
        const double beat = rangeStartBeat
                            + (rangeEndBeat - rangeStartBeat) * static_cast<double>(i) / 8.0;
        const double bpm = edit.tempoSequence.getBpmAt(
            edit.tempoSequence.toTime(te::BeatPosition::fromBeats(beat)));
        if (std::abs(bpm - startBpm) > 1.0e-4)
            return true;
    }
    return false;
}

bool detectAudioClip(te::Edit& edit,
                     te::Clip& clip,
                     double rangeStartBeat,
                     double rangeEndBeat,
                     AudioChordResult& result,
                     juce::String& error,
                     const std::atomic<bool>* cancelFlag = nullptr,
                     const std::function<void(float)>& progress = {})
{
    auto* track = clip.getTrack();

    if (track == nullptr) {
        error = "The clip is not on a track.";
        return false;
    }

    const auto timeRange = te::TimeRange(
        edit.tempoSequence.toTime(te::BeatPosition::fromBeats(rangeStartBeat)),
        edit.tempoSequence.toTime(te::BeatPosition::fromBeats(rangeEndBeat)));

    constexpr double kSampleRate = 48000.0;
    const juce::int64 expectedSamples = te::toSamples(timeRange.getLength(), kSampleRate);
    const juce::int64 maxSamples = static_cast<juce::int64>(kSampleRate * 600.0);
    const int capacitySamples = static_cast<int>(std::min<juce::int64>(std::max<juce::int64>(expectedSamples, 512), maxSamples));

    juce::AudioBuffer<float> audio(2, capacitySamples);
    audio.clear();
    int writtenSamples = 0;

    juce::Array<te::Track*> tracks;
    tracks.add(track);

    if (! analysis::renderRangeToCallback(
            edit, tracks, false, timeRange,
            [&](const juce::AudioBuffer<float>& block, int blockSamples) {
                const int toCopy = std::min(blockSamples, capacitySamples - writtenSamples);
                if (toCopy <= 0)
                    return;
                const int copyChans = std::min(block.getNumChannels(), 2);
                for (int ch = 0; ch < copyChans; ++ch)
                    audio.copyFrom(ch, writtenSamples, block, ch, 0, toCopy);
                if (copyChans == 1)
                    audio.copyFrom(1, writtenSamples, block, 0, 0, toCopy);
                writtenSamples += toCopy;
                if (progress && expectedSamples > 0)
                    progress(0.05f + 0.65f * static_cast<float>(std::min<double>(
                                                                1.0, static_cast<double>(writtenSamples)
                                                                         / static_cast<double>(expectedSamples))));
            },
            kSampleRate, 512, cancelFlag)) {
        if (cancelFlag != nullptr && cancelFlag->load(std::memory_order_acquire)) {
            error = "Cancelled";
            return false;
        }
        error = "The offline render produced no audio.";
        return false;
    }

    if (cancelFlag != nullptr && cancelFlag->load(std::memory_order_acquire)) {
        error = "Cancelled";
        return false;
    }

    if (writtenSamples <= 0) {
        error = "The rendered audio is empty.";
        return false;
    }

    juce::AudioBuffer<float> trimmedAudio(audio.getArrayOfWritePointers(), 2, writtenSamples);
    const double beatsPerBar = beatsPerBarAt(edit, rangeStartBeat);
    const double lengthBeats = rangeEndBeat - rangeStartBeat;

    if (! rangeHasTempoVariation(edit, rangeStartBeat, rangeEndBeat, timeRange)) {
        AudioChordRequest request;
        request.audio = &trimmedAudio;
        request.sampleRate = kSampleRate;
        request.bpm = edit.tempoSequence.getBpmAt(timeRange.getStart());
        request.startBeat = rangeStartBeat;
        request.lengthBeats = lengthBeats;
        request.options.beatsPerBar = beatsPerBar;

        if (progress)
            progress(0.78f);
        result = AudioChordDetector::detect(request);
        if (progress)
            progress(1.0f);
        return ! result.chords.empty();
    }

    // With a tempo change inside the range, split the beat grid into the detector's segments and
    // map each segment's beat boundaries through the tempo map to the rendered audio. Each slice
    // is analysed at the local seconds-per-beat so later chords stay on the right audio.
    const double segmentLength = std::max(0.25, beatsPerBar * 0.5);
    std::vector<std::pair<double, double>> segments;

    for (double start = 0.0; start < lengthBeats - 1.0e-9; start += segmentLength) {
        const double end = std::min(lengthBeats, start + segmentLength);
        if (end - start < 0.25 && ! segments.empty()) {
            segments.back().second = end;
            break;
        }
        segments.emplace_back(start, end);
    }

    AudioChordResult combined;
    double weightedTuning = 0.0;
    int totalFrames = 0;

    for (std::size_t index = 0; index < segments.size(); ++index) {
        if (cancelFlag != nullptr && cancelFlag->load(std::memory_order_acquire)) {
            error = "Cancelled";
            return false;
        }

        const double beatStart = rangeStartBeat + segments[index].first;
        const double beatEnd = rangeStartBeat + segments[index].second;
        const auto segTimeStart = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(beatStart));
        const auto segTimeEnd = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(beatEnd));
        const double actualSeconds = std::max(1.0e-4, (segTimeEnd - segTimeStart).inSeconds());
        const int sampleStart = juce::jlimit(0, writtenSamples,
                                             static_cast<int>(std::llround(
                                                 (segTimeStart - timeRange.getStart()).inSeconds() * kSampleRate)));
        const int sampleEnd = juce::jlimit(0, writtenSamples,
                                           static_cast<int>(std::llround(
                                               (segTimeEnd - timeRange.getStart()).inSeconds() * kSampleRate)));

        if (sampleEnd - sampleStart < 64)
            continue;

        juce::AudioBuffer<float> slice(2, sampleEnd - sampleStart);
        slice.clear();
        for (int ch = 0; ch < 2; ++ch)
            slice.copyFrom(ch, 0, trimmedAudio, ch, sampleStart, slice.getNumSamples());

        const double segmentBeats = std::max(1.0e-3, beatEnd - beatStart);
        AudioChordRequest request;
        request.audio = &slice;
        request.sampleRate = kSampleRate;
        request.bpm = segmentBeats * 60.0 / actualSeconds;
        request.startBeat = beatStart;
        request.lengthBeats = segmentBeats;
        request.options.beatsPerBar = beatsPerBar;

        if (progress)
            progress(0.68f + 0.30f * static_cast<float>(index + 1)
                                 / static_cast<float>(std::max<std::size_t>(1, segments.size())));

        auto segmentResult = AudioChordDetector::detect(request);
        combined.chords.insert(combined.chords.end(),
                               segmentResult.chords.begin(), segmentResult.chords.end());
        weightedTuning += segmentResult.tuningCents
                          * static_cast<double>(std::max(1, segmentResult.framesAnalysed));
        totalFrames += segmentResult.framesAnalysed;
    }

    if (cancelFlag != nullptr && cancelFlag->load(std::memory_order_acquire)) {
        error = "Cancelled";
        return false;
    }

    combined.tuningCents = totalFrames > 0 ? weightedTuning / static_cast<double>(totalFrames) : 0.0;
    combined.framesAnalysed = totalFrames;
    result = std::move(combined);
    if (progress)
        progress(1.0f);
    return ! result.chords.empty();
}

juce::var qualityName(ChordQuality quality)
{
    const auto symbol = juce::String(chordQualitySymbol(quality));
    return symbol.isNotEmpty() ? symbol : juce::String("major");
}

CommandResult finishChordDetect(const juce::String& source,
                                double rangeStartBeat,
                                double rangeEndBeat,
                                bool effectiveWrite,
                                std::vector<DetectedChord> detected,
                                const AudioChordResult& audioResult,
                                const juce::String& actor,
                                te::Edit& edit)
{
    auto merged = mergeAdjacentChords(std::move(detected));

    auto chordsArray = commands::makeArray();

    for (const auto& chord : merged) {
        auto entry = commands::makeObject();
        commands::setProp(entry, "startBeat", chord.startBeat);
        commands::setProp(entry, "endBeat", chord.endBeat);
        commands::setProp(entry, "lengthBeats", chord.endBeat - chord.startBeat);
        commands::setProp(entry, "rootPc", chord.rootPc);
        commands::setProp(entry, "bassPc", chord.bassPc);
        commands::setProp(entry, "quality", qualityName(chord.quality));
        commands::setProp(entry, "name", chord.name);
        commands::setProp(entry, "confidence", chord.confidence);
        commands::addToArray(chordsArray, entry);
    }

    bool wroteChords = false;

    if (effectiveWrite && ! merged.empty()) {
        std::vector<ChordController::ChordInfo> infos;
        infos.reserve(merged.size());

        for (const auto& chord : merged) {
            ChordController::ChordInfo info;
            info.startBeat = chord.startBeat;
            info.lengthBeats = chord.endBeat - chord.startBeat;
            info.name = chord.name;
            info.heard = true;
            infos.push_back(info);
        }

        const auto undoLabel = actor == "auris"
                                   ? juce::String("Auris: Detect Chords")
                                   : juce::String("Detect Chords");
        wroteChords = ChordController::replaceChordsInRange(edit, infos, rangeStartBeat,
                                                            rangeEndBeat, undoLabel);

        if (! wroteChords)
            return commands::rejectedResult("rejected.runtime",
                                            "The chord track could not be updated.");
    }

    auto readback = commands::makeObject();
    commands::setProp(readback, "write", effectiveWrite);
    commands::setProp(readback, "dryRun", ! effectiveWrite);
    commands::setProp(readback, "source", source);
    commands::setProp(readback, "rangeStartBeat", rangeStartBeat);
    commands::setProp(readback, "rangeEndBeat", rangeEndBeat);
    commands::setProp(readback, "count", static_cast<int>(merged.size()));
    commands::setProp(readback, "chords", chordsArray);

    if (source == "audio") {
        commands::setProp(readback, "tuningCents", audioResult.tuningCents);
        commands::setProp(readback, "framesAnalysed", audioResult.framesAnalysed);
    }

    commands::setProp(readback, "summary",
                      (effectiveWrite ? juce::String("Detected and wrote ")
                                      : juce::String("Detected "))
                          + juce::String(static_cast<int>(merged.size()))
                          + " chord span" + (merged.size() == 1 ? "" : "s")
                          + (effectiveWrite ? "." : "; nothing was written."));

    auto applied = commands::makeObject();
    commands::setProp(applied, "op", "kantus.chord.detect");
    commands::setProp(applied, "count", static_cast<int>(merged.size()));
    commands::setProp(applied, "write", effectiveWrite);

    CommandResult result;
    result.status = effectiveWrite ? "applied_verified" : "applied";
    result.applied.add(applied);
    result.readback = readback;
    return result;
}

CommandResult handleChordDetect(CommandService& service, const juce::var& args)
{
    auto& edit = service.getSession().getEdit();
    const auto clipIdText = commands::argValue(args, "clipId").toString();

    if (clipIdText.isEmpty())
        return commands::badArgsResult("clipId is required.", "clipId");

    const auto clipId = te::EditItemID::fromString(clipIdText);
    auto* clip = clipId.isInvalid() ? nullptr : te::findClipForID(edit, clipId);

    if (clip == nullptr)
        return commands::rejectedResult("rejected.not_found",
                                        "No clip matches clipId '" + clipIdText + "'.");

    double clipStartBeat = 0.0;
    double clipEndBeat = 0.0;

    if (! clipBeatRange(edit, *clip, clipStartBeat, clipEndBeat))
        return commands::rejectedResult("rejected.bad_args", "The clip has an empty beat range.");

    double rangeStartBeat = 0.0;
    double rangeEndBeat = 0.0;

    if (! readRange(args, clipStartBeat, clipEndBeat, rangeStartBeat, rangeEndBeat))
        return commands::badArgsResult("range must overlap the clip and end after it starts.",
                                       "range");

    auto* midiClip = dynamic_cast<te::MidiClip*>(clip);
    juce::String source = commands::argValue(args, "source").toString().toLowerCase();

    if (source.isEmpty())
        source = midiClip != nullptr ? "midi" : "audio";

    if (source == "midi" && midiClip == nullptr)
        return commands::badArgsResult("source is midi but the clip is not a MIDI clip.",
                                       "source");

    if (source != "midi" && source != "audio")
        return commands::badArgsResult("source must be midi or audio.", "source");

    const bool writeRequested = commands::argValue(args, "write").isBool()
                                    ? static_cast<bool>(commands::argValue(args, "write"))
                                    : false;
    const bool effectiveWrite = writeRequested && ! service.isDryRunCall();
    const juce::String actor = commands::argValue(args, "actor").toString();
    const bool async = commands::hasArg(args, "async")
                       && static_cast<bool>(commands::argValue(args, "async"));

    AudioChordResult audioResult;
    std::vector<DetectedChord> detected;

    if (source == "midi") {
        const auto notes = collectMidiNotes(edit, *midiClip, rangeStartBeat, rangeEndBeat);

        if (notes.empty())
            return commands::rejectedResult("rejected.not_found",
                                            "The range holds no MIDI notes to detect.");

        ChordDetectorOptions options;
        options.beatsPerBar = beatsPerBarAt(edit, rangeStartBeat);
        detected = MidiChordDetector::detect(notes, rangeEndBeat - rangeStartBeat, options);

        for (auto& chord : detected) {
            chord.startBeat += rangeStartBeat;
            chord.endBeat += rangeStartBeat;
        }

        return finishChordDetect(source, rangeStartBeat, rangeEndBeat, effectiveWrite,
                                 std::move(detected), audioResult, actor, edit);
    }

    const auto rangeTime = te::TimeRange(
        edit.tempoSequence.toTime(te::BeatPosition::fromBeats(rangeStartBeat)),
        edit.tempoSequence.toTime(te::BeatPosition::fromBeats(rangeEndBeat)));
    const double rangeSeconds = rangeTime.getLength().inSeconds();

    if (! async && rangeSeconds > 30.0)
        return commands::badArgsResult("Pass async: true for ranges longer than 30 seconds.", "async");

    if (! async) {
        juce::String detectionError;
        if (! detectAudioClip(edit, *clip, rangeStartBeat, rangeEndBeat, audioResult, detectionError))
            return commands::rejectedResult("rejected.runtime",
                                            detectionError.isNotEmpty()
                                                ? detectionError
                                                : juce::String("No chords were detected."));

        return finishChordDetect(source, rangeStartBeat, rangeEndBeat, effectiveWrite,
                                 audioResult.chords, audioResult, actor, edit);
    }

    if (service.getSession().isRenderClaimed())
        return commands::rejectedResult("rejected.busy", "A render is already running. Wait for it or cancel it.");

    juce::String copyError;
    auto renderEdit = service.createRenderEditCopy(&copyError);

    if (renderEdit == nullptr)
        return commands::rejectedResult("rejected.runtime",
                                        copyError.isNotEmpty()
                                            ? copyError
                                            : juce::String("The analysis project copy could not be prepared."));

    auto* renderEditPointer = renderEdit.get();
    auto* renderClip = te::findClipForID(*renderEditPointer, clipId);

    if (renderClip == nullptr)
        return commands::rejectedResult("rejected.runtime", "The clip is not available in the analysis copy.");

    return service.startBackgroundJob(
        "kantus.chord.detect", clipIdText, true,
        [renderEditPointer, renderClip, rangeStartBeat, rangeEndBeat, source, effectiveWrite,
         actor, servicePtr = &service](const BackgroundJobContext& context) -> CommandResult {
            const auto isCancelled = [&context] { return context.cancelled && context.cancelled(); };
            if (context.setProgress)
                context.setProgress(0.02f);

            AudioChordResult jobResult;
            juce::String detectionError;
            const bool detectedOk = detectAudioClip(
                *renderEditPointer, *renderClip, rangeStartBeat, rangeEndBeat, jobResult,
                detectionError, context.cancelFlag,
                [&context](float progress) {
                    if (context.setProgress)
                        context.setProgress(0.02f + 0.65f * juce::jlimit(0.0f, 1.0f, progress));
                });

            if (isCancelled())
                return commands::rejectedResult("rejected.cancelled", "Cancelled");

            if (! detectedOk)
                return commands::rejectedResult("rejected.runtime",
                                                detectionError.isNotEmpty()
                                                    ? detectionError
                                                    : juce::String("No chords were detected."));

            if (context.setProgress)
                context.setProgress(0.92f);

            CommandResult finalResult;
            bool didFinish = false;
            const bool ran = runOnMessageThreadForJob([&] {
                finalResult = finishChordDetect(source, rangeStartBeat, rangeEndBeat, effectiveWrite,
                                                jobResult.chords, jobResult, actor,
                                                servicePtr->getSession().getEdit());
                didFinish = true;
            }, context);

            if (! ran || ! didFinish)
                return commands::rejectedResult("rejected.cancelled", "Cancelled");

            if (context.setProgress)
                context.setProgress(1.0f);
            return finalResult;
        },
        std::move(renderEdit));
}

} // namespace

// Chord detection command. The command module is appended by CommandService::buildSpecs.
void appendChordIdSpecs(std::vector<CommandSpec>& list)
{
    using namespace commands;

    list.push_back({ "kantus.chord.detect", "Detect Chords", "reversible", "document",
                     objectSchema({ { "clipId", stringSchema(1) },
                                    { "source", enumSchema("string", { "midi", "audio" }) },
                                    { "range", objectSchema({ { "startBeat", numberSchema(0.0) },
                                                              { "endBeat", numberSchema(0.0) } }) },
                                    { "write", booleanSchema() },
                                    { "actor", stringSchema() },
                                    { "async", booleanSchema() } },
                                  { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleChordDetect(service, args);
                     },
                     true });
}

} // namespace kantus
