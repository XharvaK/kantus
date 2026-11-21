#include "engine/ExportController.h"

#include "engine/Mp3Encoder.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <memory>

namespace kantus {
namespace {

constexpr double kFallbackSampleRate = 48000.0;
constexpr double kFallbackBeats = 16.0;

bool writeAudioBuffer(const juce::File& destination,
                      const juce::AudioBuffer<float>& buffer,
                      double sampleRate,
                      ExportSettings::Format format,
                      int bitDepth,
                      juce::String* error)
{
    if (buffer.getNumSamples() <= 0) {
        if (error != nullptr)
            *error = "Nothing to write";
        return false;
    }

    if (format == ExportSettings::Format::mp3) {
        return audio::Mp3Encoder::encodeBuffer(buffer, sampleRate, destination,
                                               audio::Mp3Encoder::Options{}, error);
    }

    std::unique_ptr<juce::AudioFormat> audioFormat;
    int bits = bitDepth;

    switch (format) {
        case ExportSettings::Format::wav:
            audioFormat = std::make_unique<juce::WavAudioFormat>();
            break;
        case ExportSettings::Format::aiff:
            audioFormat = std::make_unique<juce::AiffAudioFormat>();
            bits = juce::jlimit(8, 32, bits);
            break;
        case ExportSettings::Format::flac:
            audioFormat = std::make_unique<juce::FlacAudioFormat>();
            bits = bits <= 16 ? 16 : 24;
            break;
        case ExportSettings::Format::mp3:
            break;
    }

    if (audioFormat == nullptr) {
        if (error != nullptr)
            *error = "Unsupported format";
        return false;
    }

    const auto temp = destination.getSiblingFile(destination.getFileName() + ".tmp");
    temp.deleteFile();
    auto stream = temp.createOutputStream();
    if (stream == nullptr || !stream->openedOk()) {
        if (error != nullptr)
            *error = "Could not open the target file";
        return false;
    }

    std::unique_ptr<juce::OutputStream> output(std::move(stream));
    auto writer = audioFormat->createWriterFor(output,
                                               juce::AudioFormatWriterOptions()
                                                   .withSampleRate(sampleRate)
                                                   .withNumChannels(buffer.getNumChannels())
                                                   .withBitsPerSample(bits));
    if (writer == nullptr) {
        temp.deleteFile();
        if (error != nullptr)
            *error = "Could not create the audio writer";
        return false;
    }

    const bool written = writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
    writer.reset();
    output.reset();

    if (!written) {
        temp.deleteFile();
        if (error != nullptr)
            *error = "Could not write the audio data";
        return false;
    }

    destination.deleteFile();
    if (!temp.moveFileTo(destination)) {
        temp.deleteFile();
        if (error != nullptr)
            *error = "Could not publish the output file";
        return false;
    }

    return true;
}

void applyTpdfDither(juce::AudioBuffer<float>& buffer, int bitDepth)
{
    if (bitDepth > 16)
        return;

    juce::Random random(0x4b616e74u);
    const float lsb = 1.0f / static_cast<float>(1 << 15);
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
        auto* samples = buffer.getWritePointer(ch);
        for (int i = 0; i < buffer.getNumSamples(); ++i) {
            const float noise = (random.nextFloat() - random.nextFloat()) * lsb;
            samples[i] = juce::jlimit(-1.0f, 1.0f, samples[i] + noise);
        }
    }
}

} // namespace

ExportController::ExportController(te::Edit& editToUse)
    : edit(editToUse)
{
}

juce::String ExportController::formatExtension(ExportSettings::Format format)
{
    switch (format) {
        case ExportSettings::Format::wav: return ".wav";
        case ExportSettings::Format::aiff: return ".aiff";
        case ExportSettings::Format::flac: return ".flac";
        case ExportSettings::Format::mp3: return ".mp3";
    }
    return ".wav";
}

juce::String ExportController::formatName(ExportSettings::Format format)
{
    switch (format) {
        case ExportSettings::Format::wav: return "WAV";
        case ExportSettings::Format::aiff: return "AIFF";
        case ExportSettings::Format::flac: return "FLAC";
        case ExportSettings::Format::mp3: return "MP3";
    }
    return "WAV";
}

te::TimeRange ExportController::resolveRange(const std::optional<te::TimeRange>& requested) const
{
    if (requested.has_value() && requested->getLength() > te::TimeDuration::fromSeconds(0.0))
        return *requested;

    if (const auto loop = edit.getTransport().getLoopRange();
        loop.getLength() > te::TimeDuration::fromSeconds(0.0) && edit.getTransport().looping.get())
        return loop;

    if (edit.getLength() > te::TimeDuration::fromSeconds(0.0))
        return { te::TimePosition::fromSeconds(0.0), edit.getLength() };

    const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(kFallbackBeats));
    return { te::TimePosition::fromSeconds(0.0), end };
}

te::TimeRange ExportController::resolveRange(const ExportSettings& settings) const
{
    if (settings.range.has_value() && settings.range->getLength() > te::TimeDuration::fromSeconds(0.0))
        return *settings.range;

    if (settings.rangeMode == ExportSettings::RangeMode::cycle) {
        if (const auto loop = edit.getTransport().getLoopRange();
            loop.getLength() > te::TimeDuration::fromSeconds(0.0))
            return loop;
    }

    if (settings.rangeMode == ExportSettings::RangeMode::wholeSong) {
        if (edit.getLength() > te::TimeDuration::fromSeconds(0.0))
            return { te::TimePosition::fromSeconds(0.0), edit.getLength() };

        const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(kFallbackBeats));
        return { te::TimePosition::fromSeconds(0.0), end };
    }

    return resolveRange(settings.range);
}

bool ExportController::renderRange(const te::TimeRange& range,
                                   const juce::Array<te::Track*>& tracks,
                                   bool includeMasterPlugins,
                                   double sampleRate,
                                   const juce::File& destination,
                                   juce::String* error,
                                   const std::function<void(float)>& renderProgress,
                                   const std::function<bool()>& shouldCancel) const
{
    if (tracks.isEmpty()) {
        if (error != nullptr)
            *error = "No tracks to render";
        return false;
    }

    if (shouldCancel && shouldCancel()) {
        if (error != nullptr)
            *error = "Export cancelled";
        return false;
    }

    const te::Edit::ScopedRenderStatus scopedRender(edit, true);

    te::Renderer::Parameters params(edit);
    params.destFile = destination;
    params.audioFormat = edit.engine.getAudioFileFormatManager().getWavFormat();
    params.bitDepth = 24;
    params.sampleRateForAudio = sampleRate > 7000.0 ? sampleRate : kFallbackSampleRate;
    params.blockSizeForAudio = 512;
    params.time = range;
    params.tracksToDo = te::toBitSet(tracks);
    params.usePlugins = true;
    params.useMasterPlugins = includeMasterPlugins;
    params.canRenderInMono = false;
    params.checkNodesForAudio = false;

    destination.deleteFile();
    bool cancelled = false;
    juce::String taskError;
    {
        te::Renderer::RenderTask task("Kantus export", params, nullptr, nullptr);
        float lastReported = -1.0f;
        while (task.runJob() == juce::ThreadPoolJob::jobNeedsRunningAgain) {
            if (shouldCancel && shouldCancel()) {
                task.signalJobShouldExit();
                cancelled = true;
                break;
            }
            if (renderProgress) {
                const float p = juce::jlimit(0.0f, 1.0f, task.getCurrentTaskProgress());
                if (p > lastReported + 0.005f) {
                    renderProgress(p);
                    lastReported = p;
                }
            }
        }
        taskError = task.errorMessage;
        if (!cancelled && renderProgress)
            renderProgress(1.0f);
    }

    if (cancelled) {
        destination.deleteFile();
        if (error != nullptr)
            *error = "Export cancelled";
        return false;
    }

    if (!destination.existsAsFile() || destination.getSize() <= 44) {
        if (error != nullptr)
            *error = taskError.isNotEmpty() ? taskError : "Render produced no audio";
        return false;
    }

    return true;
}

bool ExportController::prepareBuffer(juce::AudioBuffer<float>& buffer,
                                     double sampleRate,
                                     const ExportSettings& settings) const
{
    if (buffer.getNumSamples() <= 0)
        return false;

    const float peak = buffer.getMagnitude(0, buffer.getNumSamples());
    if (!std::isfinite(peak))
        return false;

    if (settings.loudnessTargetLufs.has_value()) {
        analysis::SignalAnalyzer analyzer(sampleRate, buffer.getNumChannels());
        analyzer.processBlock(buffer);
        const auto measurements = analyzer.finish();
        if (measurements.integratedLufs > -99.0) {
            const double target = *settings.loudnessTargetLufs;
            float gain = static_cast<float>(juce::Decibels::decibelsToGain(target - measurements.integratedLufs));

            analysis::SignalAnalyzer peakAnalyzer(sampleRate, buffer.getNumChannels());
            juce::AudioBuffer<float> temporary = buffer;
            temporary.applyGain(gain);
            peakAnalyzer.processBlock(temporary);
            const auto peakMeasurements = peakAnalyzer.finish();
            const double ceiling = settings.peakCeilingDb <= 0.0 ? settings.peakCeilingDb : -1.0;
            if (peakMeasurements.truePeakDb > ceiling)
                gain *= static_cast<float>(juce::Decibels::decibelsToGain(ceiling - peakMeasurements.truePeakDb));

            buffer.applyGain(gain);
        }
    } else if (settings.normalizePeak && peak > 1.0e-6f) {
        const float ceiling = static_cast<float>(juce::Decibels::decibelsToGain(
            juce::jlimit(-30.0, 0.0, settings.peakCeilingDb)));
        buffer.applyGain(ceiling / peak);
    }

    if (settings.dither)
        applyTpdfDither(buffer, settings.bitDepth);

    return true;
}

ExportOutcome ExportController::writeSingle(const juce::File& destination,
                                            const juce::AudioBuffer<float>& buffer,
                                            double sampleRate,
                                            const ExportSettings& settings)
{
    ExportOutcome outcome;
    juce::String error;
    if (!writeAudioBuffer(destination, buffer, sampleRate, settings.format, settings.bitDepth, &error)) {
        outcome.error = error;
        return outcome;
    }

    outcome.success = true;
    outcome.files.push_back(destination);

    const auto measured = analysis::measureFile(destination);
    outcome.measured = measured.ok;
    if (measured.ok)
        outcome.metrics = measured.metrics;

    return outcome;
}

ExportOutcome ExportController::exportTo(const juce::File& destination,
                                         const ExportSettings& settings,
                                         const std::function<void(float)>& progress,
                                         const std::function<bool()>& shouldCancel)
{
    ExportOutcome outcome;
    if (shouldCancel && shouldCancel()) {
        outcome.error = "Export cancelled";
        return outcome;
    }

    const auto range = resolveRange(settings);

    const auto tempRoot = juce::File::getSpecialLocation(juce::File::tempDirectory)
                              .getChildFile("KantusExport_" + juce::String(juce::Time::currentTimeMillis()));
    tempRoot.createDirectory();
    const auto tempWav = tempRoot.getChildFile("render.wav");

    juce::String error;
    const auto tracks = te::getAllTracks(edit);
    const auto renderProgress = [&progress](float p) {
        if (progress)
            progress(p * 0.6f);
    };
    if (!renderRange(range, tracks, settings.includeMaster, settings.sampleRate, tempWav, &error,
                     renderProgress, shouldCancel)) {
        outcome.error = error;
        tempRoot.deleteRecursively();
        return outcome;
    }

    if (shouldCancel && shouldCancel()) {
        outcome.error = "Export cancelled";
        tempRoot.deleteRecursively();
        return outcome;
    }

    if (progress)
        progress(0.6f);

    juce::AudioBuffer<float> buffer;
    double sourceRate = settings.sampleRate > 7000.0 ? settings.sampleRate : kFallbackSampleRate;
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(tempWav));
        if (reader == nullptr || reader->lengthInSamples <= 0) {
            outcome.error = "Could not read the render";
            tempRoot.deleteRecursively();
            return outcome;
        }

        sourceRate = reader->sampleRate;
        buffer.setSize(static_cast<int>(reader->numChannels),
                       static_cast<int>(reader->lengthInSamples),
                       false, true, false);
        if (!reader->read(&buffer, 0, buffer.getNumSamples(), 0, true, true)) {
            outcome.error = "Could not read the render";
            tempRoot.deleteRecursively();
            return outcome;
        }
    }

    tempRoot.deleteRecursively();

    if (!prepareBuffer(buffer, sourceRate, settings)) {
        outcome.error = "Could not prepare the audio for delivery";
        return outcome;
    }

    if (progress)
        progress(0.8f);

    outcome = writeSingle(destination, buffer, sourceRate, settings);
    if (progress)
        progress(1.0f);
    return outcome;
}

ExportOutcome ExportController::exportStems(const juce::File& folder,
                                            const ExportSettings& settings,
                                            const std::function<void(float)>& progress,
                                            const std::function<bool()>& shouldCancel)
{
    ExportOutcome outcome;
    if (shouldCancel && shouldCancel()) {
        outcome.error = "Export cancelled";
        return outcome;
    }

    if (!folder.createDirectory().wasOk() && !folder.isDirectory()) {
        outcome.error = "Could not create the stems folder";
        return outcome;
    }

    const auto range = resolveRange(settings);
    const auto audioTracks = te::getAudioTracks(edit);
    if (audioTracks.isEmpty()) {
        outcome.error = "No tracks to export";
        return outcome;
    }

    const auto tempRoot = juce::File::getSpecialLocation(juce::File::tempDirectory)
                              .getChildFile("KantusStems_" + juce::String(juce::Time::currentTimeMillis()));
    tempRoot.createDirectory();

    const int totalTracks = audioTracks.size();
    int index = 0;
    int exported = 0;
    for (auto* track : audioTracks) {
        if (shouldCancel && shouldCancel()) {
            outcome.error = "Export cancelled";
            tempRoot.deleteRecursively();
            return outcome;
        }

        if (track == nullptr || track->getClips().isEmpty()) {
            ++index;
            if (progress)
                progress(static_cast<float>(index) / static_cast<float>(totalTracks));
            continue;
        }

        const auto tempWav = tempRoot.getChildFile("stem_" + juce::String(index) + ".wav");
        juce::String error;
        const auto stemProgress = [&progress, index, totalTracks](float p) {
            if (progress)
                progress((static_cast<float>(index) + p * 0.8f) / static_cast<float>(totalTracks));
        };
        if (!renderRange(range, { track }, false,
                         settings.sampleRate > 7000.0 ? settings.sampleRate : kFallbackSampleRate,
                         tempWav, &error, stemProgress, shouldCancel)) {
            outcome.error = error;
            tempRoot.deleteRecursively();
            return outcome;
        }

        juce::AudioBuffer<float> buffer;
        double sourceRate = kFallbackSampleRate;
        {
            juce::AudioFormatManager formats;
            formats.registerBasicFormats();
            std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(tempWav));
            if (reader == nullptr || reader->lengthInSamples <= 0) {
                outcome.error = "Could not read a stem render";
                tempRoot.deleteRecursively();
                return outcome;
            }
            sourceRate = reader->sampleRate;
            buffer.setSize(static_cast<int>(reader->numChannels),
                           static_cast<int>(reader->lengthInSamples),
                           false, true, false);
            reader->read(&buffer, 0, buffer.getNumSamples(), 0, true, true);
        }

        auto stemSettings = settings;
        stemSettings.stems = false;
        if (!prepareBuffer(buffer, sourceRate, stemSettings)) {
            outcome.error = "Could not prepare a stem";
            tempRoot.deleteRecursively();
            return outcome;
        }

        juce::String safeName = track->getName().retainCharacters(
            "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -_");
        safeName = safeName.trim();
        if (safeName.isEmpty())
            safeName = "Track";

        const auto file = folder.getChildFile(juce::String(index + 1).paddedLeft('0', 2)
                                              + " " + safeName + formatExtension(settings.format));
        auto one = writeSingle(file, buffer, sourceRate, stemSettings);
        if (!one.success) {
            outcome.error = one.error;
            tempRoot.deleteRecursively();
            return outcome;
        }

        outcome.files.push_back(file);
        outcome.metrics = one.metrics;
        outcome.measured = one.measured;
        ++exported;
        ++index;

        if (progress)
            progress(static_cast<float>(index) / static_cast<float>(audioTracks.size()));
    }

    tempRoot.deleteRecursively();
    outcome.success = exported > 0;
    if (!outcome.success && outcome.error.isEmpty())
        outcome.error = "No audio to export";
    return outcome;
}

bool ExportController::exportMidi(const juce::File& destination,
                                  std::optional<te::TimeRange> range,
                                  te::EditItemID onlyTrack,
                                  juce::String* error)
{
    const auto renderRange = resolveRange(range);
    const te::Edit::ScopedRenderStatus scopedRender(edit, true);

    te::Renderer::Parameters params(edit);
    params.destFile = destination;
    params.audioFormat = nullptr;
    params.createMidiFile = true;
    params.time = renderRange;
    if (onlyTrack.isValid()) {
        juce::Array<te::Track*> one;
        if (auto* track = te::findTrackForID(edit, onlyTrack))
            one.add(track);
        params.tracksToDo = te::toBitSet(one);
    } else {
        params.tracksToDo = te::toBitSet(te::getAllTracks(edit));
    }
    params.usePlugins = false;
    params.useMasterPlugins = false;
    params.checkNodesForAudio = false;

    destination.deleteFile();
    te::Renderer::RenderTask task("Kantus MIDI export", params, nullptr, nullptr);
    while (task.runJob() == juce::ThreadPoolJob::jobNeedsRunningAgain) {
    }

    if (!destination.existsAsFile() || destination.getSize() == 0) {
        if (error != nullptr)
            *error = task.errorMessage.isNotEmpty() ? task.errorMessage : "MIDI export failed";
        return false;
    }

    return true;
}

bool ExportController::importMidi(te::Edit& edit,
                                  te::AudioTrack& track,
                                  const juce::File& source,
                                  double startBeat,
                                  juce::String* error)
{
    if (!source.existsAsFile()) {
        if (error != nullptr)
            *error = "MIDI file not found";
        return false;
    }

    juce::FileInputStream input(source);
    if (!input.openedOk()) {
        if (error != nullptr)
            *error = "Could not open the MIDI file";
        return false;
    }

    juce::MidiFile midiFile;
    if (!midiFile.readFrom(input)) {
        if (error != nullptr)
            *error = "Could not parse the MIDI file";
        return false;
    }

    const int ticksPerQuarter = midiFile.getTimeFormat() > 0 ? midiFile.getTimeFormat() : 960;
    const double ticksPerBeat = static_cast<double>(ticksPerQuarter);

    struct NoteData {
        int pitch = 60;
        int velocity = 100;
        double startBeats = 0.0;
        double lengthBeats = 0.5;
    };

    std::vector<NoteData> notes;
    double endBeat = 0.0;

    for (int t = 0; t < midiFile.getNumTracks(); ++t) {
        const auto* midiTrack = midiFile.getTrack(t);
        if (midiTrack == nullptr)
            continue;

        auto sequence = *midiTrack;
        sequence.updateMatchedPairs();
        for (int i = 0; i < sequence.getNumEvents(); ++i) {
            auto* holder = sequence.getEventPointer(i);
            if (holder == nullptr || holder->noteOffObject == nullptr)
                continue;

            const auto message = holder->message;
            if (!message.isNoteOn())
                continue;

            NoteData note;
            note.pitch = message.getNoteNumber();
            note.velocity = juce::jlimit(1, 127, static_cast<int>(message.getVelocity()));
            note.startBeats = message.getTimeStamp() / ticksPerBeat;
            note.lengthBeats = juce::jmax(1.0 / 32.0,
                                          (holder->noteOffObject->message.getTimeStamp()
                                           - message.getTimeStamp()) / ticksPerBeat);
            endBeat = juce::jmax(endBeat, note.startBeats + note.lengthBeats);
            notes.push_back(note);
        }
    }

    if (notes.empty()) {
        if (error != nullptr)
            *error = "The MIDI file has no notes";
        return false;
    }

    const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(juce::jmax(0.0, startBeat)));
    const auto lengthTime = edit.tempoSequence.toTime(
                                te::BeatPosition::fromBeats(juce::jmax(0.0, startBeat) + endBeat))
                            - startTime;

    edit.getUndoManager().beginNewTransaction("Import MIDI");

    auto clip = track.insertMIDIClip(source.getFileNameWithoutExtension(),
                                     te::TimeRange(startTime, startTime + lengthTime),
                                     nullptr);
    if (clip == nullptr) {
        if (error != nullptr)
            *error = "Could not create a MIDI clip";
        return false;
    }

    auto& sequence = clip->getSequence();
    sequence.removeAllNotes(nullptr);
    for (const auto& note : notes) {
        sequence.addNote(note.pitch,
                         te::BeatPosition::fromBeats(juce::jmax(0.0, startBeat) + note.startBeats),
                         te::BeatDuration::fromBeats(note.lengthBeats),
                         note.velocity,
                         0,
                         nullptr);
    }

    return true;
}

} // namespace kantus
