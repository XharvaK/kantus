#include "engine/commands/CommandModules.h"

#include "engine/AudioAnalysis.h"
#include "engine/ChordController.h"
#include "engine/ChordDetector.h"
#include "engine/commands/CommandSchemaHelpers.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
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
    const double clipStart = edit.tempoSequence.toBeats(
        clip.getPosition().getStart() - clip.getPosition().getOffset()).inBeats();

    for (auto* note : clip.getSequence().getNotes()) {
        if (note == nullptr)
            continue;

        const double noteStart = clipStart + note->getStartBeat().inBeats();
        const double noteEnd = noteStart + note->getLengthBeats().inBeats();
        const double overlapStart = juce::jmax(noteStart, rangeStartBeat);
        const double overlapEnd = juce::jmin(noteEnd, rangeEndBeat);

        if (overlapEnd <= overlapStart)
            continue;

        ChordDetectorNote detectorNote;
        detectorNote.startBeat = overlapStart - rangeStartBeat;
        detectorNote.lengthBeats = overlapEnd - overlapStart;
        detectorNote.pitch = note->getNoteNumber();
        detectorNote.velocity = juce::jlimit(0.0f, 1.0f,
                                             static_cast<float>(note->getVelocity()) / 127.0f);
        notes.push_back(detectorNote);
    }

    return notes;
}

bool detectAudioClip(te::Edit& edit,
                     te::Clip& clip,
                     double rangeStartBeat,
                     double rangeEndBeat,
                     AudioChordResult& result,
                     juce::String& error)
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
            },
            kSampleRate, 512)) {
        error = "The offline render produced no audio.";
        return false;
    }

    if (writtenSamples <= 0) {
        error = "The rendered audio is empty.";
        return false;
    }

    juce::AudioBuffer<float> trimmedAudio(audio.getArrayOfWritePointers(), 2, writtenSamples);

    AudioChordRequest request;
    request.audio = &trimmedAudio;
    request.sampleRate = kSampleRate;
    request.bpm = edit.tempoSequence.getTempoAt(
        te::BeatPosition::fromBeats(rangeStartBeat)).getBpm();
    request.startBeat = rangeStartBeat;
    request.lengthBeats = rangeEndBeat - rangeStartBeat;
    request.options.beatsPerBar = beatsPerBarAt(edit, rangeStartBeat);

    result = AudioChordDetector::detect(request);
    return ! result.chords.empty();
}

juce::var qualityName(ChordQuality quality)
{
    const auto symbol = juce::String(chordQualitySymbol(quality));
    return symbol.isNotEmpty() ? symbol : juce::String("major");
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

    std::vector<DetectedChord> detected;
    AudioChordResult audioResult;
    juce::String detectionError;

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
    } else {
        if (! detectAudioClip(edit, *clip, rangeStartBeat, rangeEndBeat, audioResult,
                              detectionError))
            return commands::rejectedResult("rejected.runtime",
                                            detectionError.isNotEmpty()
                                                ? detectionError
                                                : juce::String("No chords were detected."));

        detected = audioResult.chords;
    }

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
            infos.push_back(info);
        }

        const auto undoLabel = commands::argValue(args, "actor").toString() == "auris"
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
                                    { "actor", stringSchema() } },
                                  { "clipId" }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleChordDetect(service, args);
                     },
                     true });
}

} // namespace kantus
