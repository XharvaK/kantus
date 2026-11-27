#include "engine/ExportController.h"

#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/DrumMachineKitController.h"
#include "engine/Mp3Encoder.h"
#include "engine/RenderThreading.h"
#include "engine/UndoScope.h"

#include <juce_audio_formats/juce_audio_formats.h>

#if JUCE_WINDOWS
 #include <windows.h>
 #include <mfapi.h>
 #include <mfidl.h>
 #include <mfreadwrite.h>
 #include <wrl/client.h>
#endif

#include <cmath>
#include <memory>

namespace kantus {
namespace {

constexpr double kFallbackSampleRate = 48000.0;
constexpr double kFallbackBeats = 16.0;

bool trackHasInstrument(const te::AudioTrack& track)
{
    for (auto* plugin : track.pluginList)
        if (plugin != nullptr && plugin->isSynth())
            return true;

    return false;
}

bool writeAacM4a(const juce::File& destination,
                 const juce::AudioBuffer<float>& buffer,
                 double sampleRate,
                 int bitrateKbps,
                 juce::String* error);

bool writeAudioBuffer(const juce::File& destination,
                      const juce::AudioBuffer<float>& buffer,
                      double sampleRate,
                      ExportSettings::Format format,
                      int bitDepth,
                      const ExportSettings* settings,
                      juce::String* error)
{
    if (buffer.getNumSamples() <= 0) {
        if (error != nullptr)
            *error = "Nothing to write";
        return false;
    }

    if (format == ExportSettings::Format::mp3) {
        audio::Mp3Encoder::Options options;

        if (settings != nullptr) {
            options.bitrateKbps = settings->mp3BitrateKbps;
            options.vbr = settings->vbr;
        }

        return audio::Mp3Encoder::encodeBuffer(buffer, sampleRate, destination, options, error);
    }

    if (format == ExportSettings::Format::aacM4a) {
        const int bitrate = settings != nullptr ? settings->mp3BitrateKbps : 256;
        return writeAacM4a(destination, buffer, sampleRate, bitrate, error);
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
        case ExportSettings::Format::aacM4a:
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
    auto writerOptions = juce::AudioFormatWriterOptions()
                             .withSampleRate(sampleRate)
                             .withNumChannels(buffer.getNumChannels())
                             .withBitsPerSample(bits);

    if (format == ExportSettings::Format::wav && bits == 32)
        writerOptions = writerOptions.withSampleFormat(
            juce::AudioFormatWriterOptions::SampleFormat::floatingPoint);

    auto writer = audioFormat->createWriterFor(output, writerOptions);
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

void applyDither(juce::AudioBuffer<float>& buffer, int bitDepth,
                 ExportSettings::DitherMode mode)
{
    if (bitDepth > 16 || mode == ExportSettings::DitherMode::none || bitDepth < 1)
        return;

    const int modeIndex = static_cast<int>(mode);
    juce::Random random(0x4b616e74u + static_cast<juce::uint32>(modeIndex));
    const double levels = static_cast<double>(1 << juce::jlimit(1, 16, bitDepth - 1));
    const double lsb = 1.0 / levels;

    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
        auto* samples = buffer.getWritePointer(ch);
        double error1 = 0.0;
        double error2 = 0.0;
        double error3 = 0.0;

        for (int i = 0; i < buffer.getNumSamples(); ++i) {
            const double noise = (random.nextDouble() - random.nextDouble()) * lsb;
            double shaped = 0.0;

            switch (mode) {
                case ExportSettings::DitherMode::powr1:
                    shaped = error1;
                    break;
                case ExportSettings::DitherMode::powr2:
                    shaped = error1 * 1.5 - error2 * 0.5;
                    break;
                case ExportSettings::DitherMode::powr3:
                    shaped = error1 * 2.0 - error2 * 1.0 + error3 * 0.3;
                    break;
                case ExportSettings::DitherMode::tpdf:
                case ExportSettings::DitherMode::none:
                    break;
            }

            const double desired = static_cast<double>(samples[i]) + shaped + noise;
            const double quantized = std::round(desired * levels) / levels;
            const double error = desired - quantized;
            error3 = error2;
            error2 = error1;
            error1 = error;
            samples[i] = static_cast<float>(juce::jlimit(-1.0, 1.0, quantized));
        }
    }
}

bool writeAacM4a(const juce::File& destination,
                 const juce::AudioBuffer<float>& buffer,
                 double sampleRate,
                 int bitrateKbps,
                 juce::String* error)
{
#if JUCE_WINDOWS
    using Microsoft::WRL::ComPtr;

    if (buffer.getNumSamples() <= 0 || sampleRate <= 0.0) {
        if (error != nullptr)
            *error = "Nothing to encode";
        return false;
    }

    const HRESULT comResult = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const bool comInitialised = SUCCEEDED(comResult);

    if (FAILED(comResult) && comResult != RPC_E_CHANGED_MODE) {
        if (error != nullptr)
            *error = "Media Foundation COM initialisation failed";
        return false;
    }

    const HRESULT mfResult = MFStartup(MF_VERSION);

    if (FAILED(mfResult)) {
        if (comInitialised)
            CoUninitialize();

        if (error != nullptr)
            *error = "Media Foundation startup failed";
        return false;
    }

    bool ok = false;
    juce::String failureText;
    const auto tempFile = destination.getSiblingFile(destination.getFileNameWithoutExtension()
                                                     + ".tmp.m4a");
    tempFile.deleteFile();
    {
        auto note = [&failureText](const char* step, HRESULT result) {
            if (FAILED(result) && failureText.isEmpty())
                failureText = juce::String(step) + " failed 0x"
                              + juce::String::toHexString(static_cast<int>(result));
        };

        ComPtr<IMFSinkWriter> writer;
        DWORD streamIndex = 0;
        HRESULT hr = MFCreateSinkWriterFromURL(tempFile.getFullPathName().toWideCharPointer(),
                                               nullptr, nullptr, &writer);
        note("CreateSinkWriter", hr);

        if (SUCCEEDED(hr)) {
            ComPtr<IMFMediaType> outputType;
            hr = MFCreateMediaType(&outputType);

            if (SUCCEEDED(hr)) {
                outputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
                outputType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_AAC);
                outputType->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
                outputType->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS,
                                      static_cast<UINT32>(juce::jlimit(1, 2, buffer.getNumChannels())));
                outputType->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,
                                      static_cast<UINT32>(std::lround(sampleRate)));
                outputType->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND,
                                      static_cast<UINT32>(juce::jmax(16, bitrateKbps) * 1000 / 8));
                outputType->SetUINT32(MF_MT_AAC_PAYLOAD_TYPE, 0);
                outputType->SetUINT32(MF_MT_AAC_AUDIO_PROFILE_LEVEL_INDICATION, 0x29);
                hr = writer->AddStream(outputType.Get(), &streamIndex);
            }
        }

        note("AddStream", hr);

        if (SUCCEEDED(hr)) {
            ComPtr<IMFMediaType> inputType;
            hr = MFCreateMediaType(&inputType);

            if (SUCCEEDED(hr)) {
                const UINT32 channels = static_cast<UINT32>(
                    juce::jlimit(1, 2, buffer.getNumChannels()));
                inputType->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
                inputType->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
                inputType->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
                inputType->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, channels);
                inputType->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,
                                     static_cast<UINT32>(std::lround(sampleRate)));
                inputType->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, channels * 2);
                inputType->SetUINT32(
                    MF_MT_AUDIO_AVG_BYTES_PER_SECOND,
                    static_cast<UINT32>(std::lround(sampleRate)) * channels * 2);
                hr = writer->SetInputMediaType(streamIndex, inputType.Get(), nullptr);
            }
        }

        note("SetInputMediaType", hr);

        if (SUCCEEDED(hr))
            hr = writer->BeginWriting();

        note("BeginWriting", hr);

        if (SUCCEEDED(hr)) {
            const int channels = juce::jlimit(1, 2, buffer.getNumChannels());
            const int framesPerBlock = 1024;
            const UINT32 bytesPerFrame = static_cast<UINT32>(channels * 2);

            // 100 ns units per sample, rounded rather than truncated: at
            // 44.1 kHz an integer divide drifts by about 0.33 percent.
            const auto sampleTime = [sampleRate](juce::int64 sample) {
                return static_cast<LONGLONG>(
                    std::llround(static_cast<double>(sample) * 10000000.0
                                 / juce::jmax(1.0, sampleRate)));
            };

            for (int start = 0; start < buffer.getNumSamples() && SUCCEEDED(hr);
                 start += framesPerBlock) {
                const int frames = juce::jmin(framesPerBlock, buffer.getNumSamples() - start);
                const DWORD bytes = static_cast<DWORD>(frames) * bytesPerFrame;
                ComPtr<IMFMediaBuffer> mediaBuffer;
                hr = MFCreateMemoryBuffer(bytes, &mediaBuffer);

                if (FAILED(hr))
                    break;

                BYTE* data = nullptr;
                hr = mediaBuffer->Lock(&data, nullptr, nullptr);

                if (FAILED(hr))
                    break;

                auto* samples = reinterpret_cast<juce::int16*>(data);

                for (int frame = 0; frame < frames; ++frame)
                    for (int channel = 0; channel < channels; ++channel) {
                        const float value = buffer.getSample(
                            juce::jmin(channel, buffer.getNumChannels() - 1), start + frame);
                        samples[frame * channels + channel] = static_cast<juce::int16>(
                            juce::jlimit(-32768, 32767,
                                         static_cast<int>(std::lround(value * 32767.0f))));
                    }

                mediaBuffer->Unlock();
                mediaBuffer->SetCurrentLength(bytes);

                ComPtr<IMFSample> sample;
                hr = MFCreateSample(&sample);

                if (SUCCEEDED(hr))
                    hr = sample->AddBuffer(mediaBuffer.Get());

                if (SUCCEEDED(hr))
                    hr = sample->SetSampleTime(sampleTime(start));

                if (SUCCEEDED(hr))
                    hr = sample->SetSampleDuration(sampleTime(frames));

                if (SUCCEEDED(hr))
                    hr = writer->WriteSample(streamIndex, sample.Get());
            }
        }

        if (SUCCEEDED(hr))
            hr = writer->Finalize();

        note("Finalize", hr);

        ok = SUCCEEDED(hr) && tempFile.existsAsFile() && tempFile.getSize() > 0;

        if (! ok && error != nullptr)
            *error = failureText.isNotEmpty() ? failureText
                                              : "Media Foundation could not encode the M4A file";
    }

    MFShutdown();

    if (comInitialised)
        CoUninitialize();

    if (ok) {
        destination.deleteFile();

        if (! tempFile.moveFileTo(destination)) {
            tempFile.deleteFile();
            destination.deleteFile();
            ok = false;

            if (error != nullptr)
                *error = "Could not publish the M4A file";
        }
    } else {
        tempFile.deleteFile();
    }

    return ok;
#else
    juce::ignoreUnused(destination, buffer, sampleRate, bitrateKbps);

    if (error != nullptr)
        *error = "AAC M4A export needs Windows Media Foundation";

    return false;
#endif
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
        case ExportSettings::Format::aacM4a: return ".m4a";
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
        case ExportSettings::Format::aacM4a: return "M4A (AAC)";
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
    if (settings.useNumericRange && settings.rangeEndBeat > settings.rangeStartBeat) {
        const auto start = edit.tempoSequence.toTime(
            te::BeatPosition::fromBeats(juce::jmax(0.0, settings.rangeStartBeat)));
        const auto end = edit.tempoSequence.toTime(
            te::BeatPosition::fromBeats(juce::jmax(0.0, settings.rangeEndBeat)));
        return { start, end };
    }

    if (settings.range.has_value() && settings.range->getLength() > te::TimeDuration::fromSeconds(0.0))
        return *settings.range;

    if (settings.rangeMode == ExportSettings::RangeMode::selection)
        return resolveRange(settings.range);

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

    // Export runs on a worker, so the render status is taken on the message thread.
    const MessageThreadRenderStatus scopedRender(edit);
    if (!scopedRender.isHeld()) {
        if (error != nullptr)
            *error = "Export cancelled";
        return false;
    }

    // The offline graph evaluates clip region automation from the clips' own curves, so this
    // worker never changes the Edit's model. Tracktion still mirrors each automated parameter's
    // current value into its plugin property on the message thread, with no undo record, as it
    // does during playback. The parameter's base value is not touched.
    te::Renderer::Parameters params(edit);
    params.destFile = destination;
    params.audioFormat = edit.engine.getAudioFileFormatManager().getWavFormat();
    // 32-bit float keeps inter-sample overs above 0 dBFS for the final write.
    params.bitDepth = 32;
    const double deviceRate = edit.engine.getDeviceManager().getSampleRate();
    params.sampleRateForAudio = sampleRate > 7000.0
                                    ? sampleRate
                                    : (deviceRate > 7000.0 ? deviceRate : kFallbackSampleRate);
    params.blockSizeForAudio = 512;
    params.time = range;
    params.tracksToDo = te::toBitSet(tracks);
    params.usePlugins = true;
    params.useMasterPlugins = includeMasterPlugins;
    params.canRenderInMono = false;
    params.checkNodesForAudio = false;

    // A stem still needs the tracks that feed it: sidechain sources, their pre-fader key
    // buses and multi-out source tracks. They render muted, so they are in the graph but
    // never heard in the stem.
    juce::Array<te::EditItemID> stemIds;

    for (auto* track : tracks)
        if (track != nullptr)
            stemIds.add(track->itemID);

    const auto sourceIds = te::findStemSourceTracks(edit, stemIds);

    if (! sourceIds.isEmpty()) {
        auto withSources = tracks;

        for (const auto& id : sourceIds)
            if (auto* source = te::findTrackForID(edit, id))
                withSources.addIfNotAlreadyThere(source);

        params.tracksToDo = te::toBitSet(withSources);
        params.tracksToProcessWhileMuted = sourceIds;
    }

    destination.deleteFile();
    const AudioSession::ScopedOfflineRenderGuard singleThreadRender;
    bool cancelled = false;
    juce::String taskError;
    {
        std::unique_ptr<te::Renderer::RenderTask> task;
        try {
            task = std::make_unique<te::Renderer::RenderTask>("Kantus export", params, nullptr, nullptr);
            float lastReported = -1.0f;
            while (task->runJob() == juce::ThreadPoolJob::jobNeedsRunningAgain) {
                if (shouldCancel && shouldCancel()) {
                    task->signalJobShouldExit();
                    cancelled = true;
                    break;
                }
                if (renderProgress) {
                    const float p = juce::jlimit(0.0f, 1.0f, task->getCurrentTaskProgress());
                    if (p > lastReported + 0.005f) {
                        renderProgress(p);
                        lastReported = p;
                    }
                }
            }
            taskError = task->errorMessage;
            if (!cancelled && renderProgress)
                renderProgress(1.0f);
        } catch (const std::exception&) {
            // The message thread could not be reached because this worker is being asked to exit.
            cancelled = true;
        }

        // A cancelled worker cannot destroy the render graph itself: its node player has to go
        // back to the message thread, which this thread can no longer reach. releaseOrphans()
        // destroys the task there once the worker has been joined.
        MessageThreadRenderStatus::orphanRenderTask(std::move(task));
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

    const auto mode = settings.ditherMode != ExportSettings::DitherMode::none
                          ? settings.ditherMode
                          : (settings.dither ? ExportSettings::DitherMode::tpdf
                                             : ExportSettings::DitherMode::none);

    if (mode != ExportSettings::DitherMode::none)
        applyDither(buffer, settings.bitDepth, mode);

    return true;
}

ExportOutcome ExportController::writeSingle(const juce::File& destination,
                                            const juce::AudioBuffer<float>& buffer,
                                            double sampleRate,
                                            const ExportSettings& settings)
{
    ExportOutcome outcome;
    juce::String error;
    if (!writeAudioBuffer(destination, buffer, sampleRate, settings.format, settings.bitDepth,
                          &settings, &error)) {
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

    if (settings.rangeMode == ExportSettings::RangeMode::selection
        && ! settings.useNumericRange
        && (! settings.range.has_value()
            || settings.range->getLength() <= te::TimeDuration::fromSeconds(0.0))) {
        outcome.error = "Selected region export needs a timeline selection.";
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
    const double deviceRate = edit.engine.getDeviceManager().getSampleRate();
    double sourceRate = settings.sampleRate > 7000.0
                            ? settings.sampleRate
                            : (deviceRate > 7000.0 ? deviceRate : kFallbackSampleRate);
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

    if (settings.rangeMode == ExportSettings::RangeMode::selection
        && ! settings.useNumericRange
        && (! settings.range.has_value()
            || settings.range->getLength() <= te::TimeDuration::fromSeconds(0.0))) {
        outcome.error = "Selected region export needs a timeline selection.";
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

        if (track == nullptr || ! DrumMachineKitController::hasRenderableContent(*track)) {
            ++index;
            if (progress)
                progress(static_cast<float>(index) / static_cast<float>(totalTracks));
            continue;
        }

        // A conductor is the kit's MIDI source, not an instrument; its stem is silence.
        if (DrumMachineKitController::isConductor(*track) && ! trackHasInstrument(*track)) {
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
    const MessageThreadRenderStatus scopedRender(edit);
    if (!scopedRender.isHeld()) {
        if (error != nullptr)
            *error = "Export cancelled";
        return false;
    }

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
    const AudioSession::ScopedOfflineRenderGuard singleThreadRender;
    try {
        te::Renderer::RenderTask task("Kantus MIDI export", params, nullptr, nullptr);
        while (task.runJob() == juce::ThreadPoolJob::jobNeedsRunningAgain) {
        }

        if (!destination.existsAsFile() || destination.getSize() == 0) {
            if (error != nullptr)
                *error = task.errorMessage.isNotEmpty() ? task.errorMessage : "MIDI export failed";
            return false;
        }
    } catch (const std::exception&) {
        // The message thread could not be reached because this worker is being asked to exit.
        destination.deleteFile();
        if (error != nullptr)
            *error = "Export cancelled";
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

    undo::beginTransaction(edit, "Import MIDI");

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
