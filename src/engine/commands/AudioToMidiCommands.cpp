#include "engine/commands/CommandModules.h"

#include "engine/AudioSession.h"
#include "engine/AudioToMidiEngine.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/commands/CommandSchemaHelpers.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_events/juce_events.h>
#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace kantus {

namespace {

namespace te = tracktion;

AudioToMidiMode parseModeArg(const juce::var& args)
{
    const auto modeStr = commands::argValue(args, "mode").toString().trim().toLowerCase();
    if (modeStr == "melody" || modeStr == "hum")
        return AudioToMidiMode::melodyMonophonic;
    if (modeStr == "bass")
        return AudioToMidiMode::bassMonophonic;
    if (modeStr == "polyphonic" || modeStr == "chords")
        return AudioToMidiMode::polyphonic;
    if (modeStr == "drums" || modeStr == "percussion")
        return AudioToMidiMode::drumsPercussion;
    return AudioToMidiMode::autoDetect;
}

juce::String modeToString(AudioToMidiMode mode)
{
    switch (mode) {
        case AudioToMidiMode::melodyMonophonic: return "melody";
        case AudioToMidiMode::bassMonophonic: return "bass";
        case AudioToMidiMode::polyphonic: return "polyphonic";
        case AudioToMidiMode::drumsPercussion: return "drums";
        default: return "auto";
    }
}

bool boolArg(const juce::var& args, const char* name, bool defaultValue)
{
    const auto v = commands::argValue(args, name);
    return v.isBool() ? static_cast<bool>(v) : defaultValue;
}

double numArg(const juce::var& args, const char* name, double defaultValue)
{
    const auto v = commands::argValue(args, name);
    return commands::isNumericVar(v) ? static_cast<double>(v) : defaultValue;
}

struct ResolvedSource
{
    te::WaveAudioClip* waveClip = nullptr;
    juce::File audioFile;
    juce::AudioBuffer<float> buffer;
    double sampleRate = 0.0;
};

struct AudioInputInfo
{
    juce::String clipIdText;
    juce::String filePathText;
    double durationSeconds = 0.0;
    bool sourceMissing = false;
};

bool inspectAudioInput(CommandService& service,
                       const juce::var& args,
                       AudioInputInfo& info,
                       CommandResult& errResult)
{
    auto& edit = service.getSession().getEdit();
    info.clipIdText = commands::argValue(args, "clipId").toString().trim();
    info.filePathText = commands::argValue(args, "filePath").toString().trim();

    if (info.clipIdText.isEmpty() && info.filePathText.isEmpty()) {
        errResult = commands::badArgsResult("clipId or filePath is required.", "clipId");
        return false;
    }

    if (info.filePathText.isNotEmpty() && ! commands::hasAudioFileExtension(info.filePathText)) {
        errResult = commands::badArgsResult("filePath must be an audio file (.wav, .aif, .aiff, .flac, .mp3, .ogg, .m4a).", "filePath");
        return false;
    }

    if (info.clipIdText.isNotEmpty()) {
        const auto id = te::EditItemID::fromString(info.clipIdText);
        auto* clip = id.isInvalid() ? nullptr : te::findClipForID(edit, id);
        auto* wave = dynamic_cast<te::WaveAudioClip*>(clip);
        if (wave == nullptr) {
            errResult = commands::rejectedResult("rejected.not_found",
                                                 "No audio clip matches clipId '" + info.clipIdText + "'.");
            return false;
        }

        const auto pos = wave->getPosition();
        info.durationSeconds = std::max(0.0, pos.getLength().inSeconds());
        const auto original = wave->getOriginalFile();
        const auto audioFile = wave->getAudioFile().getFile();
        info.sourceMissing = ! original.existsAsFile() && ! audioFile.existsAsFile();
        return true;
    }

    juce::File file = juce::File::getCurrentWorkingDirectory().getChildFile(info.filePathText);
    if (! file.existsAsFile())
        file = juce::File(info.filePathText);

    if (! file.existsAsFile()) {
        errResult = commands::rejectedResult("rejected.not_found",
                                             "Audio file does not exist: " + info.filePathText);
        return false;
    }

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    if (std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
        reader != nullptr && reader->sampleRate > 0.0)
        info.durationSeconds = static_cast<double>(reader->lengthInSamples) / reader->sampleRate;

    return true;
}

bool resolveAudioInput(te::Edit* edit,
                       const juce::var& args,
                       ResolvedSource& out,
                       CommandResult& errResult,
                       const std::function<bool()>& shouldAbort = {})
{
    const auto clipIdText = commands::argValue(args, "clipId").toString().trim();
    const auto filePathText = commands::argValue(args, "filePath").toString().trim();

    if (clipIdText.isEmpty() && filePathText.isEmpty()) {
        errResult = commands::badArgsResult("clipId or filePath is required.", "clipId");
        return false;
    }

    if (filePathText.isNotEmpty() && ! commands::hasAudioFileExtension(filePathText)) {
        errResult = commands::badArgsResult("filePath must be an audio file (.wav, .aif, .aiff, .flac, .mp3, .ogg, .m4a).", "filePath");
        return false;
    }

    if (clipIdText.isNotEmpty()) {
        if (edit == nullptr) {
            errResult = commands::rejectedResult("rejected.runtime", "The project state is not available.");
            return false;
        }

        const auto id = te::EditItemID::fromString(clipIdText);
        auto* clip = id.isInvalid() ? nullptr : te::findClipForID(*edit, id);
        auto* wave = dynamic_cast<te::WaveAudioClip*>(clip);
        if (wave == nullptr) {
            errResult = commands::rejectedResult("rejected.not_found",
                                                 "No audio clip matches clipId '" + clipIdText + "'.");
            return false;
        }
        out.waveClip = wave;
        juce::String extractErr;
        if (! AudioToMidiWorkflow::extractClipAudio(*edit, *wave, out.buffer, out.sampleRate,
                                                    extractErr, shouldAbort)) {
            errResult = commands::rejectedResult("rejected.runtime",
                                                 extractErr.isNotEmpty()
                                                     ? extractErr
                                                     : juce::String("Failed to extract audio from clip."));
            return false;
        }
        return true;
    }

    out.audioFile = juce::File::getCurrentWorkingDirectory().getChildFile(filePathText);
    if (! out.audioFile.existsAsFile())
        out.audioFile = juce::File(filePathText);

    if (! out.audioFile.existsAsFile()) {
        errResult = commands::rejectedResult("rejected.not_found",
                                             "Audio file does not exist: " + filePathText);
        return false;
    }

    return true;
}

AudioToMidiResult runPerception(const ResolvedSource& src,
                                const AudioToMidiOptions& opts,
                                const std::function<bool()>& shouldAbort = {},
                                const std::function<void(float)>& progress = {})
{
    if (src.waveClip != nullptr)
        return AudioToMidiEngine::transcribeBuffer(src.buffer, src.sampleRate, opts,
                                                   nullptr, shouldAbort, progress);
    return AudioToMidiEngine::transcribeAudioFile(src.audioFile, opts, nullptr, shouldAbort, progress);
}

te::WaveAudioClip* findLiveWaveClip(CommandService& service, const juce::var& args)
{
    const auto clipIdText = commands::argValue(args, "clipId").toString().trim();
    if (clipIdText.isEmpty())
        return nullptr;

    auto& edit = service.getSession().getEdit();
    const auto id = te::EditItemID::fromString(clipIdText);
    auto* found = id.isInvalid() ? nullptr : te::findClipForID(edit, id);
    return dynamic_cast<te::WaveAudioClip*>(found);
}

CommandResult runAudioCommand(CommandService& service,
                              const juce::var& args,
                              const AudioToMidiOptions& opts,
                              const juce::String& opName,
                              const std::function<CommandResult(const AudioToMidiResult&)>& finish)
{
    AudioInputInfo info;
    CommandResult errResult;
    if (! inspectAudioInput(service, args, info, errResult))
        return errResult;

    const bool async = boolArg(args, "async", false);

    if (! async) {
        if (! info.sourceMissing && info.durationSeconds > 30.0)
            return commands::badArgsResult("Pass async: true for takes longer than 30 seconds.", "async");

        ResolvedSource src;
        if (! resolveAudioInput(&service.getSession().getEdit(), args, src, errResult))
            return errResult;

        const double actualDuration = src.waveClip != nullptr && src.sampleRate > 0.0
                                          ? static_cast<double>(src.buffer.getNumSamples()) / src.sampleRate
                                          : info.durationSeconds;
        if (actualDuration > 30.0)
            return commands::badArgsResult("Pass async: true for takes longer than 30 seconds.", "async");

        const auto res = runPerception(src, opts);
        if (! res.ok)
            return commands::rejectedResult("rejected.runtime", res.error);
        return finish(res);
    }

    if (service.getSession().isRenderClaimed())
        return commands::rejectedResult("rejected.busy", "A render is already running. Wait for it or cancel it.");

    std::shared_ptr<te::Edit> renderEdit;
    if (info.clipIdText.isNotEmpty()) {
        juce::String copyError;
        renderEdit = service.createRenderEditCopy(&copyError);
        if (renderEdit == nullptr)
            return commands::rejectedResult("rejected.runtime",
                                            copyError.isNotEmpty()
                                                ? copyError
                                                : juce::String("The project state could not be copied."));
    }

    auto* renderEditPointer = renderEdit.get();
    const juce::var argsCopy = args;
    return service.startBackgroundJob(
        opName,
        info.clipIdText.isNotEmpty() ? info.clipIdText : info.filePathText,
        true,
        [renderEditPointer, argsCopy, opts, finish](const BackgroundJobContext& context) -> CommandResult {
            const auto isCancelled = [&context] { return context.cancelled && context.cancelled(); };
            if (context.setProgress)
                context.setProgress(0.01f);

            ResolvedSource src;
            CommandResult resolveError;
            if (! resolveAudioInput(renderEditPointer, argsCopy, src, resolveError, isCancelled)) {
                if (isCancelled())
                    return commands::rejectedResult("rejected.cancelled", "Cancelled");
                return resolveError;
            }

            if (isCancelled())
                return commands::rejectedResult("rejected.cancelled", "Cancelled");
            if (context.setProgress)
                context.setProgress(0.12f);

            const auto res = runPerception(src, opts, isCancelled, [&context](float progress) {
                if (context.setProgress)
                    context.setProgress(0.12f + 0.80f * juce::jlimit(0.0f, 1.0f, progress));
            });
            if (isCancelled())
                return commands::rejectedResult("rejected.cancelled", "Cancelled");
            if (! res.ok)
                return commands::rejectedResult("rejected.runtime", res.error);

            if (context.setProgress)
                context.setProgress(0.94f);

            CommandResult finalResult;
            bool didFinish = false;
            const bool ran = runOnMessageThreadForJob([&] {
                finalResult = finish(res);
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

juce::var buildCommonReadback(const AudioToMidiResult& res, const AudioToMidiApplyReceipt* receipt)
{
    auto readback = commands::makeObject();
    commands::setProp(readback, "ok", res.ok);
    commands::setProp(readback, "resolvedMode", modeToString(res.resolvedMode));
    commands::setProp(readback, "backend", res.backend);
    commands::setProp(readback, "usedOnnx", res.usedOnnx);
    commands::setProp(readback, "usedDirectMl", res.usedDirectMl);
    commands::setProp(readback, "elapsedMs", res.elapsedMs);
    commands::setProp(readback, "audioDurationSeconds", res.audioDurationSeconds);
    commands::setProp(readback, "diagnosis", res.diagnosis);
    commands::setProp(readback, "voicedFraction", res.voicedFraction);

    auto suggestion = commands::makeObject();
    commands::setProp(suggestion, "mode", modeToString(res.suggestion.mode));
    commands::setProp(suggestion, "reason", res.suggestion.reason);
    commands::setProp(readback, "suggestion", suggestion);

    auto conditioning = commands::makeObject();
    commands::setProp(conditioning, "channelUsed", res.conditioning.channelUsed);
    commands::setProp(conditioning, "gainDb", res.conditioning.gainDb);
    commands::setProp(conditioning, "peakDbfs", res.conditioning.peakDbfs);
    commands::setProp(conditioning, "clippedFraction", res.conditioning.clippedFraction);
    commands::setProp(readback, "conditioning", conditioning);

    auto beatGrid = commands::makeObject();
    commands::setProp(beatGrid, "ok", res.beatGrid.ok);
    commands::setProp(beatGrid, "bpm", res.beatGrid.bpm);
    commands::setProp(beatGrid, "confidence", res.beatGrid.confidence);
    commands::setProp(beatGrid, "numerator", res.beatGrid.numerator);
    commands::setProp(beatGrid, "denominator", res.beatGrid.denominator);
    commands::setProp(beatGrid, "beatCount", static_cast<int>(res.beatGrid.beatSeconds.size()));
    commands::setProp(beatGrid, "backend", res.beatGrid.backend);
    commands::setProp(readback, "beatGrid", beatGrid);

    auto key = commands::makeObject();
    commands::setProp(key, "displayName", res.keyEstimate.displayName);
    commands::setProp(key, "tonicPc", res.keyEstimate.tonicPc);
    commands::setProp(key, "modeName", res.keyEstimate.modeName);
    commands::setProp(key, "confidence", res.keyEstimate.confidence);
    commands::setProp(readback, "key", key);

    auto chords = commands::makeArray();
    for (const auto& c : res.inferredChords) {
        auto cObj = commands::makeObject();
        commands::setProp(cObj, "name", c.name);
        commands::setProp(cObj, "startBeat", c.startBeat);
        commands::setProp(cObj, "endBeat", c.endBeat);
        commands::setProp(cObj, "confidence", c.confidence);
        commands::addToArray(chords, cObj);
    }
    commands::setProp(readback, "chords", chords);
    commands::setProp(readback, "noteCount", static_cast<int>(res.notes.size()));

    auto notePreview = commands::makeArray();
    const int previewCount = std::min<int>(32, static_cast<int>(res.notes.size()));
    for (int i = 0; i < previewCount; ++i) {
        const auto& n = res.notes[static_cast<std::size_t>(i)];
        auto nObj = commands::makeObject();
        commands::setProp(nObj, "pitch", n.pitch);
        commands::setProp(nObj, "velocity", n.velocity);
        commands::setProp(nObj, "startBeat", n.startBeat);
        commands::setProp(nObj, "lengthBeats", n.lengthBeats);
        commands::setProp(nObj, "startSeconds", n.startSeconds);
        commands::setProp(nObj, "durationSeconds", n.durationSeconds);
        commands::setProp(nObj, "pitchBendPoints", static_cast<int>(n.pitchBendCents.size()));
        commands::addToArray(notePreview, nObj);
    }
    commands::setProp(readback, "notesPreview", notePreview);

    if (receipt != nullptr)
        commands::setProp(readback, "applied", receipt->toVar());

    return readback;
}

CommandResult handleAudioToMidi(CommandService& service, const juce::var& args)
{
    const bool dryRun = service.isDryRunCall() || boolArg(args, "dryRun", false);

    AudioToMidiOptions opts;
    opts.mode = parseModeArg(args);
    opts.preferOnnx = boolArg(args, "preferOnnx", true);
    opts.snapToBeatGrid = boolArg(args, "snapToBeatGrid", false);
    opts.quantizeStrength = std::clamp(numArg(args, "quantizeStrength", 0.0), 0.0, 1.0);
    opts.extractPitchBends = boolArg(args, "extractPitchBends", true);
    opts.sensitivity = std::clamp(numArg(args, "sensitivity", 0.5), 0.0, 1.0);
    opts.noteSplit = std::clamp(numArg(args, "noteSplit", 0.5), 0.0, 1.0);
    opts.harmonyGenre = commands::argValue(args, "harmonyGenre").toString().isNotEmpty()
                            ? commands::argValue(args, "harmonyGenre").toString()
                            : juce::String("pop");

    const auto finish = [servicePtr = &service, args, opts, dryRun](const AudioToMidiResult& res) -> CommandResult {
        const bool writeMidi = boolArg(args, "writeMidi", true) && ! dryRun;

        AudioToMidiApplyReceipt receipt;
        if (writeMidi) {
            AudioToMidiApplyOptions applyOpts;
            applyOpts.writeMidi = true;
            applyOpts.writePitchBends = boolArg(args, "writePitchBends", opts.extractPitchBends);
            applyOpts.quantizeStrength = opts.snapToBeatGrid ? opts.quantizeStrength : 0.0;
            applyOpts.targetTrackId = commands::argValue(args, "targetTrackId").toString();
            applyOpts.bandGenre = opts.harmonyGenre;
            applyOpts.asyncInstrumentLoad = juce::MessageManager::existsAndIsCurrentThread()
                                            && ! boolArg(args, "syncInstrumentLoad", false);
            applyOpts.undoLabel = "Audio to MIDI";

            receipt = AudioToMidiWorkflow::applyToEdit(servicePtr->getSession(),
                                                       findLiveWaveClip(*servicePtr, args), res, applyOpts);
            if (! receipt.ok)
                return commands::rejectedResult("rejected.runtime", receipt.error);
        } else {
            receipt.ok = true;
            receipt.noteCount = static_cast<int>(res.notes.size());
            receipt.summary = dryRun ? "Dry run complete; nothing written."
                                     : "Analysis complete; writeMidi was false.";
        }

        auto readback = buildCommonReadback(res, &receipt);
        commands::setProp(readback, "dryRun", dryRun);
        if (writeMidi && juce::MessageManager::existsAndIsCurrentThread() && ! boolArg(args, "syncInstrumentLoad", false))
            commands::setProp(readback, "instrumentLoading", true);

        auto entry = commands::makeObject();
        commands::setProp(entry, "op", "audio.toMidi");
        commands::setProp(entry, "noteCount", receipt.noteCount);
        commands::setProp(entry, "writeMidi", writeMidi);

        CommandResult out;
        out.status = writeMidi ? "applied_verified" : "applied";
        out.applied.add(entry);
        out.readback = readback;
        return out;
    };

    return runAudioCommand(service, args, opts, "audio.toMidi", finish);
}

CommandResult handleExtractTempoAndChords(CommandService& service, const juce::var& args)
{
    const bool dryRun = service.isDryRunCall() || boolArg(args, "dryRun", false);

    AudioToMidiOptions opts;
    opts.mode = parseModeArg(args);
    opts.preferOnnx = boolArg(args, "preferOnnx", true);
    opts.inferChords = true;
    opts.harmonyGenre = commands::argValue(args, "harmonyGenre").toString().isNotEmpty()
                            ? commands::argValue(args, "harmonyGenre").toString()
                            : juce::String("pop");

    const auto finish = [servicePtr = &service, args, opts, dryRun](const AudioToMidiResult& res) -> CommandResult {
        const bool applyTempo = boolArg(args, "applyTempo", true) && ! dryRun;
        const bool applyChords = boolArg(args, "applyChords", true) && ! dryRun;

        AudioToMidiApplyReceipt receipt;
        if (applyTempo || applyChords) {
            AudioToMidiApplyOptions applyOpts;
            applyOpts.writeMidi = false;
            applyOpts.applyTempo = applyTempo;
            applyOpts.rubatoTempoMap = boolArg(args, "rubatoTempoMap", false);
            applyOpts.applyChords = applyChords;
            applyOpts.bandGenre = opts.harmonyGenre;
            applyOpts.asyncInstrumentLoad = juce::MessageManager::existsAndIsCurrentThread()
                                            && ! boolArg(args, "syncInstrumentLoad", false);
            applyOpts.undoLabel = "Extract Tempo and Chords";

            receipt = AudioToMidiWorkflow::applyToEdit(servicePtr->getSession(),
                                                       findLiveWaveClip(*servicePtr, args), res, applyOpts);
            if (! receipt.ok)
                return commands::rejectedResult("rejected.runtime", receipt.error);
        } else {
            receipt.ok = true;
            receipt.summary = "Dry run complete; nothing written.";
        }

        auto readback = buildCommonReadback(res, &receipt);
        commands::setProp(readback, "dryRun", dryRun);

        auto entry = commands::makeObject();
        commands::setProp(entry, "op", "audio.extractTempoAndChords");
        commands::setProp(entry, "tempoPointsWritten", receipt.tempoPointsWritten);
        commands::setProp(entry, "chordsWritten", receipt.chordsWritten);

        CommandResult out;
        out.status = (applyTempo || applyChords) ? "applied_verified" : "applied";
        out.applied.add(entry);
        out.readback = readback;
        return out;
    };

    return runAudioCommand(service, args, opts, "audio.extractTempoAndChords", finish);
}

CommandResult handleHumToBand(CommandService& service, const juce::var& args)
{
    const bool dryRun = service.isDryRunCall() || boolArg(args, "dryRun", false);

    AudioToMidiOptions opts;
    opts.mode = parseModeArg(args);
    opts.preferOnnx = boolArg(args, "preferOnnx", true);
    opts.snapToBeatGrid = boolArg(args, "snapToBeatGrid", false);
    opts.quantizeStrength = std::clamp(numArg(args, "quantizeStrength", 0.0), 0.0, 1.0);
    opts.extractPitchBends = true;
    opts.inferChords = true;
    opts.sensitivity = std::clamp(numArg(args, "sensitivity", 0.5), 0.0, 1.0);
    opts.noteSplit = std::clamp(numArg(args, "noteSplit", 0.5), 0.0, 1.0);
    opts.harmonyGenre = commands::argValue(args, "genre").toString().isNotEmpty()
                            ? commands::argValue(args, "genre").toString()
                            : juce::String("pop");

    const auto finish = [servicePtr = &service, args, opts, dryRun](const AudioToMidiResult& res) -> CommandResult {
        AudioToMidiApplyReceipt receipt;
        if (! dryRun) {
            AudioToMidiApplyOptions applyOpts;
            applyOpts.writeMidi = boolArg(args, "writeMidi", true);
            applyOpts.writePitchBends = boolArg(args, "writePitchBends", true);
            applyOpts.quantizeStrength = opts.snapToBeatGrid ? opts.quantizeStrength : 0.0;
            // Project tempo by default: a hum's detected tempo is often off by half or double.
            applyOpts.applyTempo = boolArg(args, "applyTempo", false);
            applyOpts.rubatoTempoMap = boolArg(args, "rubatoTempoMap", false);
            applyOpts.applyChords = boolArg(args, "applyChords", true);
            applyOpts.buildBackingBand = true;
            applyOpts.bandGenre = opts.harmonyGenre;
            applyOpts.asyncInstrumentLoad = juce::MessageManager::existsAndIsCurrentThread()
                                            && ! boolArg(args, "syncInstrumentLoad", false);
            applyOpts.undoLabel = "Hum to Band";

            if (const auto* instArr = commands::argValue(args, "instruments").getArray()) {
                for (const auto& item : *instArr) {
                    const auto s = item.toString().trim();
                    if (s.isNotEmpty())
                        applyOpts.bandInstruments.add(s);
                }
            }

            receipt = AudioToMidiWorkflow::applyToEdit(servicePtr->getSession(),
                                                       findLiveWaveClip(*servicePtr, args), res, applyOpts);
            if (! receipt.ok)
                return commands::rejectedResult("rejected.runtime", receipt.error);
        } else {
            receipt.ok = true;
            receipt.noteCount = static_cast<int>(res.notes.size());
            receipt.summary = "Dry run complete; nothing written.";
        }

        auto readback = buildCommonReadback(res, &receipt);
        commands::setProp(readback, "dryRun", dryRun);
        if (! dryRun && juce::MessageManager::existsAndIsCurrentThread() && ! boolArg(args, "syncInstrumentLoad", false))
            commands::setProp(readback, "instrumentLoading", true);

        auto entry = commands::makeObject();
        commands::setProp(entry, "op", "audio.humToBand");
        commands::setProp(entry, "midiClipId", receipt.midiClipId);
        commands::setProp(entry, "bandTrackCount", receipt.bandTrackIds.size());

        CommandResult out;
        out.status = dryRun ? "applied" : "applied_verified";
        out.applied.add(entry);
        out.readback = readback;
        return out;
    };

    return runAudioCommand(service, args, opts, "audio.humToBand", finish);
}

} // namespace

void appendAudioToMidiSpecs(std::vector<CommandSpec>& list)
{
    using namespace commands;

    list.push_back({ "audio.toMidi", "Audio to MIDI", "reversible", "document",
                     withAnyOf(
                         objectSchema({ { "clipId", stringSchema(1) },
                                        { "filePath", stringSchema(1) },
                                        { "mode", enumSchema("string", { "auto", "melody", "bass", "polyphonic", "drums" }) },
                                        { "preferOnnx", booleanSchema() },
                                        { "snapToBeatGrid", booleanSchema() },
                                        { "quantizeStrength", numberSchema(0.0, 1.0) },
                                        { "extractPitchBends", booleanSchema() },
                                        { "sensitivity", numberSchema(0.0, 1.0) },
                                        { "noteSplit", numberSchema(0.0, 1.0) },
                                        { "writeMidi", booleanSchema() },
                                        { "writePitchBends", booleanSchema() },
                                        { "targetTrackId", stringSchema(1) },
                                        { "harmonyGenre", stringSchema(1) },
                                        { "syncInstrumentLoad", booleanSchema() },
                                        { "async", booleanSchema() },
                                        { "dryRun", booleanSchema() } },
                                      {}),
                         { requiredBranch({ "clipId" }), requiredBranch({ "filePath" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleAudioToMidi(service, args);
                     },
                     true });

    list.push_back({ "audio.extractTempoAndChords", "Extract Tempo and Chords", "reversible", "document",
                     withAnyOf(
                         objectSchema({ { "clipId", stringSchema(1) },
                                        { "filePath", stringSchema(1) },
                                        { "mode", enumSchema("string", { "auto", "melody", "bass", "polyphonic", "drums" }) },
                                        { "preferOnnx", booleanSchema() },
                                        { "applyTempo", booleanSchema() },
                                        { "rubatoTempoMap", booleanSchema() },
                                        { "applyChords", booleanSchema() },
                                        { "harmonyGenre", stringSchema(1) },
                                        { "syncInstrumentLoad", booleanSchema() },
                                        { "async", booleanSchema() },
                                        { "dryRun", booleanSchema() } },
                                      {}),
                         { requiredBranch({ "clipId" }), requiredBranch({ "filePath" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleExtractTempoAndChords(service, args);
                     },
                     true });

    auto bandInstrumentsSchema = arraySchema(stringSchema(1), 1);
    setProp(bandInstrumentsSchema, "description",
            "Band picks: drums, bass, drums+bass, keys or guitar; other names play keys. "
            "An empty or omitted list means drums and bass.");

    list.push_back({ "audio.humToBand", "Hum to Band", "reversible", "document",
                     withAnyOf(
                         objectSchema({ { "clipId", stringSchema(1) },
                                        { "filePath", stringSchema(1) },
                                        { "mode", enumSchema("string", { "auto", "melody", "bass", "polyphonic", "drums" }) },
                                        { "preferOnnx", booleanSchema() },
                                        { "genre", stringSchema(1) },
                                        { "instruments", bandInstrumentsSchema },
                                        { "applyTempo", booleanSchema() },
                                        { "rubatoTempoMap", booleanSchema() },
                                        { "applyChords", booleanSchema() },
                                        { "writeMidi", booleanSchema() },
                                        { "writePitchBends", booleanSchema() },
                                        { "snapToBeatGrid", booleanSchema() },
                                        { "quantizeStrength", numberSchema(0.0, 1.0) },
                                        { "sensitivity", numberSchema(0.0, 1.0) },
                                        { "noteSplit", numberSchema(0.0, 1.0) },
                                        { "syncInstrumentLoad", booleanSchema() },
                                        { "async", booleanSchema() },
                                        { "dryRun", booleanSchema() } },
                                      {}),
                         { requiredBranch({ "clipId" }), requiredBranch({ "filePath" }) }),
                     [](CommandService& service, const juce::var& args)
                     {
                         return handleHumToBand(service, args);
                     },
                     true });
}

} // namespace kantus
