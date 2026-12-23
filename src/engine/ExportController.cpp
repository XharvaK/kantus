#include "engine/ExportController.h"

#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/DrumMachineKitController.h"
#include "engine/MediaFoundationAudio.h"
#include "engine/GeneralMidi.h"
#include "engine/LeadInPlayback.h"
#include "engine/MarkerController.h"
#include "engine/MidiSequenceBatch.h"
#include "engine/MidiSongImport.h"
#include "engine/Mp3Encoder.h"
#include "engine/RenderThreading.h"
#include "engine/UndoScope.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <utility>
#include <vector>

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

/** One time signature span of the edit. Quarter beats at the span start are summed from the
    signatures before it, so mixed meters add up exactly. */
struct MeterSegment {
    double startEngine = 0.0;
    double startQuarter = 0.0;
    int denominator = 4;
};

std::vector<MeterSegment> meterSegmentsOf(const te::TempoSequence& sequence)
{
    std::vector<MeterSegment> segments;
    const int count = sequence.getNumTimeSigs();

    for (int i = 0; i < count; ++i) {
        const auto* signature = sequence.getTimeSig(i);

        if (signature == nullptr)
            continue;

        MeterSegment segment;
        segment.startEngine = signature->getStartBeat().inBeats();
        segment.denominator = juce::jmax(1, static_cast<int>(signature->denominator.get()));

        if (! segments.empty() && std::abs(segments.back().startEngine - segment.startEngine) < 1.0e-9)
            segments.back() = segment;
        else
            segments.push_back(segment);
    }

    if (segments.empty())
        segments.push_back(MeterSegment {});

    if (segments.front().startEngine > 0.0) {
        MeterSegment origin;
        origin.denominator = segments.front().denominator;
        segments.insert(segments.begin(), origin);
    }

    for (std::size_t i = 1; i < segments.size(); ++i) {
        const auto& previous = segments[i - 1];
        const double engineSpan = segments[i].startEngine - previous.startEngine;
        segments[i].startQuarter = previous.startQuarter
                                   + engineSpan * 4.0 / static_cast<double>(previous.denominator);
    }

    return segments;
}

bool everyMeterIsQuarter(const te::TempoSequence& sequence)
{
    const int count = sequence.getNumTimeSigs();

    for (int i = 0; i < count; ++i)
        if (const auto* signature = sequence.getTimeSig(i))
            if (signature->denominator.get() != 4)
                return false;

    return true;
}

struct MeterLookup {
    bool allQuarter = true;
    std::vector<MeterSegment> segments;

    explicit MeterLookup(const te::TempoSequence& sequence)
        : allQuarter(everyMeterIsQuarter(sequence))
    {
        if (! allQuarter)
            segments = meterSegmentsOf(sequence);
    }

    double toQuarter(double engineBeat) const
    {
        if (! std::isfinite(engineBeat) || allQuarter)
            return engineBeat;

        std::size_t index = 0;
        for (std::size_t i = 0; i < segments.size(); ++i)
            if (segments[i].startEngine <= engineBeat + 1.0e-12)
                index = i;

        const auto& segment = segments[index];
        return segment.startQuarter
               + (engineBeat - segment.startEngine) * 4.0 / static_cast<double>(segment.denominator);
    }

    double toBeat(double quarter) const
    {
        if (allQuarter || segments.empty())
            return quarter;

        const auto* here = &segments.front();
        for (const auto& segment : segments)
            if (segment.startQuarter <= quarter + 1.0e-12)
                here = &segment;
        return here->startEngine + (quarter - here->startQuarter) * static_cast<double>(here->denominator) / 4.0;
    }
};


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

    if (!temp.replaceFileIn(destination)) {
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
                                   const RenderTracks& tracks,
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
    params.usePlugins = true;
    params.useMasterPlugins = includeMasterPlugins;
    params.canRenderInMono = false;
    params.checkNodesForAudio = false;

    destination.deleteFile();
    const AudioSession::ScopedOfflineRenderGuard singleThreadRender;
    bool cancelled = false;
    juce::String taskError;
    {
        std::unique_ptr<te::Renderer::RenderTask> task;
        try {
            // A stem still needs the tracks that feed it: sidechain sources, their pre-fader key
            // buses and multi-out source tracks. They render muted, so they are in the graph but
            // never heard in the stem.
            task = makeRenderTask("Kantus export", tracks, params, true);
            if (task == nullptr) {
                if (error != nullptr)
                    *error = te::isCurrentThreadSupplyingExitStatus() && te::shouldCurrentThreadExit()
                                 ? "Export cancelled" : "The track is no longer in the song.";
                return false;
            }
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

namespace {
/** The gain that keeps `peak` whole in the file asked for. A 32-bit float WAV holds any peak, and
    a normalized file gets its level elsewhere. */
float gainThatFits(const ExportSettings& settings, float peak)
{
    const bool holdsAnything = settings.format == ExportSettings::Format::wav && settings.bitDepth == 32;

    if (holdsAnything || settings.normalizePeak || settings.loudnessTargetLufs.has_value()
        || ! std::isfinite(peak) || peak <= 1.0f)
        return 1.0f;

    return juce::Decibels::decibelsToGain(-0.1f) / peak;
}

double turnedDownDb(float gain)
{
    return gain < 1.0f ? -juce::Decibels::gainToDecibels(static_cast<double>(gain)) : 0.0;
}
} // namespace

bool ExportController::prepareBuffer(juce::AudioBuffer<float>& buffer,
                                     double sampleRate,
                                     const ExportSettings& settings,
                                     float gain) const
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
            double gainDb = target - measurements.integratedLufs;
            const double ceiling = settings.peakCeilingDb <= 0.0 ? settings.peakCeilingDb : -1.0;
            if (measurements.truePeakDb > -120.0) {
                const double projectedTruePeakDb = measurements.truePeakDb + gainDb;
                if (projectedTruePeakDb > ceiling)
                    gainDb -= (projectedTruePeakDb - ceiling);
            }

            buffer.applyGain(static_cast<float>(juce::Decibels::decibelsToGain(gainDb)));
        }
    } else if (settings.normalizePeak && peak > 1.0e-6f) {
        const float ceiling = static_cast<float>(juce::Decibels::decibelsToGain(
            juce::jlimit(-30.0, 0.0, settings.peakCeilingDb)));
        buffer.applyGain(ceiling / peak);
    } else if (gain != 1.0f) {
        buffer.applyGain(gain);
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
                                            const ExportSettings& settings,
                                            bool measureOutput)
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

    if (measureOutput) {
        const auto measured = analysis::measureFile(destination);
        outcome.measured = measured.ok;
        if (measured.ok)
            outcome.metrics = measured.metrics;
    }

    return outcome;
}

ExportOutcome ExportController::exportTo(const juce::File& destination,
                                         const ExportSettings& settings,
                                         const std::function<void(float)>& progress,
                                         const std::function<bool()>& shouldCancel)
{
    ExportOutcome outcome;
    if (edit.getTransport().isRecording()) {
        outcome.error = "Stop recording before you export.";
        return outcome;
    }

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
    // A limited export renders only the named tracks, so the rest of the edit costs nothing.
    const auto tracks = settings.onlyTracks.isEmpty() ? RenderTracks::wholeSong() : RenderTracks(settings.onlyTracks);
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

    const float gain = gainThatFits(settings, buffer.getMagnitude(0, buffer.getNumSamples()));
    if (!prepareBuffer(buffer, sourceRate, settings, gain)) {
        outcome.error = "Could not prepare the audio for delivery";
        return outcome;
    }

    if (progress)
        progress(0.8f);

    outcome = writeSingle(destination, buffer, sourceRate, settings);
    outcome.turnedDownDb = turnedDownDb(gain);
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
    if (edit.getTransport().isRecording()) {
        outcome.error = "Stop recording before you export.";
        return outcome;
    }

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

    // Written down first, on the message thread: a track may go while the others are rendered.
    struct RenderedStem {
        te::EditItemID track;
        juce::String name;
        int index = 0;
        juce::File file;
    };
    std::vector<RenderedStem> stems;
    bool hasTracks = false;
    if (! analysis::runOnMessageThread([&] {
            int index = 0;
            for (auto* track : te::getAudioTracks(edit)) {
                hasTracks = true;
                // A conductor is the kit's MIDI source, not an instrument; its stem is silence.
                if (DrumMachineKitController::hasRenderableContent(*track)
                    && ! (DrumMachineKitController::isConductor(*track) && ! trackHasInstrument(*track)))
                    stems.push_back({ track->itemID, track->getName(), index, {} });
                ++index;
            }
            // The snare rolls and cymbal swells are on no track, so they get a stem without one.
            if (hasTracks && LeadInPlayback::hasSounds(edit))
                stems.push_back({ {}, "Lead-ins", index, {} });
        })) {
        outcome.error = "Export cancelled";
        return outcome;
    }
    if (! hasTracks) {
        outcome.error = "No tracks to export";
        return outcome;
    }

    const auto tempRoot = juce::File::getSpecialLocation(juce::File::tempDirectory)
                              .getChildFile("KantusStems_" + juce::String(juce::Time::currentTimeMillis()));
    tempRoot.createDirectory();

    // Every stem is rendered before the first is written: the loudest of them decides how far all
    // of them are turned down.
    float loudest = 0.0f;

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    constexpr float renderShare = 0.9f;
    const auto totalStems = static_cast<float>(stems.size());
    for (std::size_t done = 0; done < stems.size(); ++done) {
        auto& stem = stems[done];
        if (shouldCancel && shouldCancel()) {
            outcome.error = "Export cancelled";
            tempRoot.deleteRecursively();
            return outcome;
        }

        const auto tempWav = tempRoot.getChildFile("stem_" + juce::String(stem.index) + ".wav");
        juce::String error;
        const auto stemProgress = [&progress, done, totalStems](float p) {
            if (progress)
                progress(renderShare * (static_cast<float>(done) + p) / totalStems);
        };
        const auto renderLeadIns = [&] {
            const double deviceRate = edit.engine.getDeviceManager().getSampleRate();
            const double rate = settings.sampleRate > 7000.0 ? settings.sampleRate
                                                             : (deviceRate > 7000.0 ? deviceRate : kFallbackSampleRate);
            bool written = false;
            const bool ran = analysis::runOnMessageThread([&] { written = LeadInPlayback::writeSounds(edit, range, rate, tempWav); });
            if (! ran || ! written)
                error = ran ? "Could not be written" : "Export cancelled";
            return ran && written;
        };
        if (!(stem.track.isValid() ? renderRange(range, juce::Array<te::EditItemID> { stem.track }, false,
                                                 settings.sampleRate,
                                                 tempWav, &error, stemProgress, shouldCancel)
                                   : renderLeadIns())) {
            outcome.error = stem.name + ": " + error;
            tempRoot.deleteRecursively();
            return outcome;
        }

        std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(tempWav));
        if (reader == nullptr || reader->lengthInSamples <= 0) {
            outcome.error = "Could not read a stem render";
            tempRoot.deleteRecursively();
            return outcome;
        }

        std::vector<juce::Range<float>> levels(static_cast<std::size_t>(reader->numChannels));
        reader->readMaxLevels(0, reader->lengthInSamples, levels.data(), static_cast<int>(levels.size()));
        for (const auto& level : levels)
            loudest = juce::jmax(loudest, -level.getStart(), level.getEnd());

        stem.file = tempWav;
    }

    const float gain = gainThatFits(settings, loudest);

    for (const auto& stem : stems) {
        if (shouldCancel && shouldCancel()) {
            outcome.error = "Export cancelled";
            tempRoot.deleteRecursively();
            return outcome;
        }

        juce::AudioBuffer<float> buffer;
        double sourceRate = kFallbackSampleRate;
        {
            std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(stem.file));
            if (reader == nullptr) {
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

        stem.file.deleteFile();

        auto stemSettings = settings;
        stemSettings.stems = false;
        if (!prepareBuffer(buffer, sourceRate, stemSettings, gain)) {
            outcome.error = "Could not prepare a stem";
            tempRoot.deleteRecursively();
            return outcome;
        }

        juce::String safeName = juce::File::createLegalFileName(stem.name);
        safeName = safeName.trim();
        while (safeName.endsWithChar('.') || safeName.endsWithChar(' '))
            safeName = safeName.dropLastCharacters(1);
        safeName = safeName.trim();
        if (safeName.isEmpty())
            safeName = "Track " + juce::String(stem.index + 1);

        const auto file = folder.getChildFile(juce::String(stem.index + 1).paddedLeft('0', 2)
                                              + " " + safeName + formatExtension(settings.format));
        auto one = writeSingle(file, buffer, sourceRate, stemSettings, false);
        if (!one.success) {
            outcome.error = one.error;
            tempRoot.deleteRecursively();
            return outcome;
        }

        outcome.files.push_back(file);

        if (progress)
            progress(renderShare + (1.0f - renderShare) * static_cast<float>(outcome.files.size())
                                       / totalStems);
    }

    tempRoot.deleteRecursively();
    if (progress)
        progress(1.0f);
    outcome.turnedDownDb = turnedDownDb(gain);
    outcome.success = ! outcome.files.empty();
    if (outcome.success && ! outcome.files.empty()) {
        const auto measured = analysis::measureFile(outcome.files.back());
        outcome.measured = measured.ok;
        if (measured.ok)
            outcome.metrics = measured.metrics;
    }
    if (!outcome.success && outcome.error.isEmpty())
        outcome.error = "No audio to export";
    return outcome;
}

namespace {

constexpr int kMidiTicksPerQuarter = 960;
constexpr int kMidiDrumChannel = 10;
constexpr double kMidiQuarterEpsilon = 1.0e-9;
constexpr double kMidiMinimumNoteBeats = 0.00001;

const juce::Identifier kMidiTransposeProp { "kantusMidiTranspose" };
const juce::Identifier kMidiVelocityProp { "kantusMidiVelocity" };
const juce::Identifier kMidiDelayProp { "kantusMidiDelayTicks" };

/** The channel of a pitched track by its place among the exported pitched tracks: 1 to 16, never the drum channel. */
int pitchedChannelFor(int pitchedIndex)
{
    static constexpr std::array<int, 15> channels { 1, 2, 3, 4, 5, 6, 7, 8, 9, 11, 12, 13, 14, 15, 16 };
    return channels[static_cast<std::size_t>(pitchedIndex) % channels.size()];
}

/** Ties at one tick keep this order: meta events first, then note-offs (so a repeated pitch retriggers),
    then controllers and pitch bends, then note-ons. The end of track comes last. */
enum MidiOrder {
    metaOrder = 0,
    noteOffOrder = 1,
    controllerOrder = 2,
    noteOnOrder = 3,
    endOrder = 4
};

struct TimedMessage {
    int tick = 0;
    int order = metaOrder;
    juce::MidiMessage message;
};

/** Maps quarter beats from the edit start to ticks of the file, which starts at the export range start. */
struct MidiTickMap {
    double startQuarter = 0.0;
    double endQuarter = 0.0;

    int tickOf(double quarter) const
    {
        return juce::jmax(0, static_cast<int>(std::lround((quarter - startQuarter) * kMidiTicksPerQuarter)));
    }

    int endTick() const
    {
        return tickOf(endQuarter);
    }

    bool contains(double quarter) const
    {
        return quarter >= startQuarter - kMidiQuarterEpsilon && quarter < endQuarter - kMidiQuarterEpsilon;
    }
};

/** Quarter beat of an engine beat as the region plays it. A region delay moves the event by the same
    seconds the engine's playback uses, and never before the file start. */
double playedQuarter(const te::Edit& edit, const MeterLookup& meters, double engineBeat, double delaySeconds)
{
    if (delaySeconds == 0.0)
        return meters.toQuarter(engineBeat);

    const double seconds = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(engineBeat)).inSeconds()
                           + delaySeconds;
    const double shifted = juce::jmax(0.0, seconds);
    return meters.toQuarter(edit.tempoSequence.toBeats(te::TimePosition::fromSeconds(shifted)).inBeats());
}

/** Tempo and meter events of the conductor (track 0). Events before the range start are kept only as the
    state in force at tick 0. */
void placeConductorEvents(std::vector<TimedMessage>& out,
                          std::vector<std::pair<double, juce::MidiMessage>> events,
                          const MidiTickMap& ticks)
{
    std::stable_sort(events.begin(), events.end(),
                     [](const auto& a, const auto& b) { return a.first < b.first; });

    const juce::MidiMessage* carried = nullptr;
    bool hasEventAtStart = false;

    for (const auto& [quarter, message] : events) {
        if (quarter < ticks.startQuarter - kMidiQuarterEpsilon) {
            carried = &message;
        } else if (ticks.contains(quarter)) {
            const int tick = ticks.tickOf(quarter);
            hasEventAtStart = hasEventAtStart || tick == 0;
            out.push_back({ tick, metaOrder, message });
        }
    }

    if (carried != nullptr && ! hasEventAtStart)
        out.push_back({ 0, metaOrder, *carried });
}

/** The conductor: a tempo at every tempo change, in quarter BPM, and a time signature at every meter change. */
std::vector<TimedMessage> conductorEvents(const te::Edit& edit, const MeterLookup& meterLookup,
                                          const MidiTickMap& ticks)
{
    std::vector<std::pair<double, juce::MidiMessage>> tempos;
    for (int i = 0; i < edit.tempoSequence.getNumTempos(); ++i) {
        const auto* tempo = edit.tempoSequence.getTempo(i);
        if (tempo == nullptr || tempo->getBpm() <= 0.0)
            continue;

        // The tempo is quarter BPM whatever the meter (an engine beat in x/8 is an eighth), so the
        // meta event is one quarter in microseconds.
        const int microseconds = juce::roundToInt(60000000.0 / tempo->getBpm());
        tempos.emplace_back(meterLookup.toQuarter(tempo->getStartBeat().inBeats()),
                            juce::MidiMessage::tempoMetaEvent(microseconds));
    }

    std::vector<std::pair<double, juce::MidiMessage>> meters;
    for (int i = 0; i < edit.tempoSequence.getNumTimeSigs(); ++i) {
        const auto* signature = edit.tempoSequence.getTimeSig(i);
        if (signature == nullptr)
            continue;

        // A signature at the same beat as the next one is replaced by it, as the engine does.
        if (i + 1 < edit.tempoSequence.getNumTimeSigs()) {
            const auto* next = edit.tempoSequence.getTimeSig(i + 1);
            if (next != nullptr
                && std::abs(next->getStartBeat().inBeats() - signature->getStartBeat().inBeats()) < kMidiQuarterEpsilon)
                continue;
        }

        meters.emplace_back(meterLookup.toQuarter(signature->getStartBeat().inBeats()),
                            juce::MidiMessage::timeSignatureMetaEvent(signature->numerator.get(),
                                                                      signature->denominator.get()));
    }

    std::vector<TimedMessage> out;
    placeConductorEvents(out, std::move(tempos), ticks);
    placeConductorEvents(out, std::move(meters), ticks);
    return out;
}

/** The names of the sections, where they start. */
void addSectionEvents(std::vector<TimedMessage>& out, const te::Edit& edit, const MeterLookup& meters, const MidiTickMap& ticks)
{
    for (const auto& section : MarkerController::getSectionMarkers(edit))
        if (const double quarter = meters.toQuarter(section.startBeat); ticks.contains(quarter))
            out.push_back({ ticks.tickOf(quarter), metaOrder, juce::MidiMessage::textMetaEvent(6, section.name) });
}

/** Which instrument the track is, and how loud and where when its fader says anything else than usual.
    A volume that moves along the song goes along, in steps a mixer can't hear. */
void addSoundEvents(std::vector<TimedMessage>& out, te::AudioTrack& track, int program, const MeterLookup& meters,
                    const MidiTickMap& ticks)
{
    if (program >= 0)
        out.push_back({ 0, controllerOrder, juce::MidiMessage::programChange(1, program) });

    auto* fader = track.getVolumePlugin();
    if (fader == nullptr || fader->volParam == nullptr)
        return;
    if (const int pan = juce::jlimit(0, 127, 64 + juce::roundToInt(fader->getPan() * 63.0f)); pan != 64)
        out.push_back({ 0, controllerOrder, juce::MidiMessage::controllerEvent(1, 10, pan) });

    // 100 is a fader that nobody moved.
    const auto valueOf = [](float position) {
        return juce::jlimit(0, 127, juce::roundToInt(100.0 * std::pow(10.0, te::volumeFaderPositionToDB(position) / 40.0)));
    };
    auto& curve = fader->volParam->getCurve();
    if (curve.getNumPoints() == 0 || curve.bypass.get()) {
        if (const int volume = valueOf(fader->volParam->getCurrentExplicitValue()); volume != 100)
            out.push_back({ 0, controllerOrder, juce::MidiMessage::controllerEvent(1, 7, volume) });
        return;
    }

    auto& tempo = track.edit.tempoSequence;
    int last = -1;
    for (double quarter = ticks.startQuarter; quarter < ticks.endQuarter; quarter += 0.125) {
        const auto time = tempo.toTime(te::BeatPosition::fromBeats(meters.toBeat(quarter)));
        if (const int volume = valueOf(te::getValueAt(*fader->volParam, time)); volume != last) {
            out.push_back({ ticks.tickOf(quarter), controllerOrder, juce::MidiMessage::controllerEvent(1, 7, volume) });
            last = volume;
        }
    }
}

/** The notes and controllers of one MIDI clip, on the channel given, at their file ticks. The playback
    offsets a region sets (transpose, velocity, delay) are applied as the playback applies them. */
void addClipEvents(std::vector<TimedMessage>& out, const te::Edit& edit, const MeterLookup& meters,
                   te::MidiClip& clip, int channel, const MidiTickMap& ticks, int& noteCount)
{
    const int transpose = static_cast<int>(clip.state.getProperty(kMidiTransposeProp, 0));
    const int velocityOffset = static_cast<int>(clip.state.getProperty(kMidiVelocityProp, 0));
    const int delayTicks = static_cast<int>(clip.state.getProperty(kMidiDelayProp, 0));

    double delaySeconds = 0.0;
    if (delayTicks != 0) {
        const auto clipStart = clip.getStartBeat();
        delaySeconds = (edit.tempoSequence.toTime(clipStart + te::BeatDuration::fromBeats(delayTicks / 960.0))
                        - edit.tempoSequence.toTime(clipStart)).inSeconds();
    }

    // The looped sequence holds every repetition of a looped region; a region that does not loop is its own.
    // Its beats already start at the loop, which MidiNote::getEditTimeRange would take off again.
    auto& sequence = clip.getSequenceLooped();
    const double contentStart = clip.getContentStartBeat().inBeats();
    const double regionStart = clip.getStartBeat().inBeats();
    const double regionEnd = clip.getEndBeat().inBeats();
    const auto playedBeat = [&](te::BeatPosition beat) {
        return clip.getQuantisation().roundBeatToNearest(te::BeatPosition::fromBeats(beat.inBeats() + contentStart)).inBeats();
    };

    struct Note {
        int pitch = 0;
        int velocity = 0;
        int offVelocity = 0;
        double startQuarter = 0.0;
        double endQuarter = 0.0;
    };

    std::vector<Note> notes;
    for (auto* note : sequence.getNotes()) {
        if (note->isMute() || note->getLengthBeats().inBeats() <= kMidiMinimumNoteBeats)
            continue;

        // Only what the region lets sound: a note is cut at its edges.
        const double noteBeat = playedBeat(note->getStartBeat());
        const double startBeat = juce::jmax(regionStart, noteBeat);
        const double endBeat = juce::jmin(regionEnd, noteBeat + note->getLengthBeats().inBeats());
        if (endBeat - startBeat <= kMidiMinimumNoteBeats)
            continue;

        Note entry;
        entry.pitch = transpose != 0 ? juce::jlimit(0, 127, note->getNoteNumber() + transpose) : note->getNoteNumber();
        entry.velocity = velocityOffset != 0 ? juce::jlimit(1, 127, note->getVelocity() + velocityOffset)
                                             : note->getVelocity();
        entry.offVelocity = note->getNoteOffVelocity();
        entry.startQuarter = playedQuarter(edit, meters, startBeat, delaySeconds);
        entry.endQuarter = playedQuarter(edit, meters, endBeat, delaySeconds);
        notes.push_back(entry);
    }

    // As the engine does: a note ends where the next note of the same pitch starts, so a repeat retriggers.
    std::sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) {
        return a.pitch != b.pitch ? a.pitch < b.pitch : a.startQuarter < b.startQuarter;
    });
    for (std::size_t i = 0; i + 1 < notes.size(); ++i)
        if (notes[i + 1].pitch == notes[i].pitch && notes[i + 1].startQuarter < notes[i].endQuarter)
            notes[i].endQuarter = notes[i + 1].startQuarter;

    for (const auto& note : notes) {
        if (! ticks.contains(note.startQuarter))
            continue;

        const int onTick = ticks.tickOf(note.startQuarter);
        const int offTick = ticks.tickOf(juce::jmin(note.endQuarter, ticks.endQuarter));
        if (offTick <= onTick)
            continue;

        out.push_back({ onTick, noteOnOrder,
                        juce::MidiMessage::noteOn(channel, note.pitch, static_cast<juce::uint8>(note.velocity)) });
        out.push_back({ offTick, noteOffOrder,
                        juce::MidiMessage::noteOff(channel, note.pitch, static_cast<juce::uint8>(note.offVelocity)) });
        ++noteCount;
    }

    const auto& controllers = sequence.getControllerEvents();
    for (int i = 0; i < controllers.size(); ++i) {
        const auto* controller = controllers.getUnchecked(i);
        const int type = controller->getType();
        const int value = controller->getControllerValue();
        double beat = playedBeat(controller->getBeatPosition());
        if (beat >= regionEnd)
            continue;
        if (beat < regionStart) {
            // The latest of its kind before the region holds when it starts.
            bool latest = true;
            for (int j = i + 1; latest && j < controllers.size(); ++j) {
                const auto* later = controllers.getUnchecked(j);
                latest = later->getType() != type || later->getMetadata() != controller->getMetadata()
                         || playedBeat(later->getBeatPosition()) > regionStart;
            }
            if (! latest)
                continue;
            beat = regionStart;
        }
        const double quarter = playedQuarter(edit, meters, beat, delaySeconds);
        if (! ticks.contains(quarter))
            continue;

        juce::MidiMessage message;
        if (juce::isPositiveAndBelow(type, 128)) {
            message = juce::MidiMessage::controllerEvent(channel, type, value >> 7);
        } else {
            switch (type) {
                case te::MidiControllerEvent::programChangeType:
                    message = juce::MidiMessage::programChange(channel, value >> 7);
                    break;
                case te::MidiControllerEvent::aftertouchType:
                    message = juce::MidiMessage::aftertouchChange(channel, controller->getMetadata(), value >> 7);
                    break;
                case te::MidiControllerEvent::pitchWheelType:
                    message = juce::MidiMessage::pitchWheel(channel, value);
                    break;
                case te::MidiControllerEvent::channelPressureType:
                    message = juce::MidiMessage::channelPressureChange(channel, value >> 7);
                    break;
                default:
                    continue;
            }
        }

        out.push_back({ ticks.tickOf(quarter), controllerOrder, message });
    }
}

/** The events of a track in file order. Equal ticks keep the order of MidiOrder. */
juce::MidiMessageSequence toMidiSequence(std::vector<TimedMessage> events)
{
    std::stable_sort(events.begin(), events.end(), [](const TimedMessage& a, const TimedMessage& b) {
        return a.tick != b.tick ? a.tick < b.tick : a.order < b.order;
    });

    juce::MidiMessageSequence sequence;
    for (const auto& event : events)
        sequence.addEvent(event.message, static_cast<double>(event.tick));
    return sequence;
}

} // namespace

bool ExportController::exportMidi(const juce::File& destination,
                                  std::optional<te::TimeRange> range,
                                  te::EditItemID onlyTrack,
                                  juce::String* error)
{
    if (edit.getTransport().isRecording()) {
        if (error != nullptr)
            *error = "Stop recording before you export.";
        return false;
    }

    const auto renderRange = resolveRange(range);

    const MeterLookup meterLookup(edit.tempoSequence);
    const MidiTickMap ticks {
        meterLookup.toQuarter(edit.tempoSequence.toBeats(renderRange.getStart()).inBeats()),
        meterLookup.toQuarter(edit.tempoSequence.toBeats(renderRange.getEnd()).inBeats())
    };

    // One part per audio track with notes inside the range, in track order.
    struct TrackPart {
        juce::String name;
        bool drum = false;
        int noteCount = 0;
        std::vector<TimedMessage> events;
    };

    std::vector<TrackPart> parts;
    for (auto* track : te::getAudioTracks(edit)) {
        if (onlyTrack.isValid() && track->itemID != onlyTrack)
            continue;

        std::vector<te::MidiClip*> clips;
        TrackPart part;
        for (auto* clip : track->getClips()) {
            if (auto* midi = dynamic_cast<te::MidiClip*>(clip)) {
                clips.push_back(midi);
            }
        }

        // Channel 1 for now: the channel depends on the drum rule and on the exported tracks before this one.
        for (auto* midi : clips)
            addClipEvents(part.events, edit, meterLookup, *midi, 1, ticks, part.noteCount);

        if (part.noteCount == 0)
            continue;

        const auto sound = GeneralMidi::of(*track);
        part.drum = sound.drums;
        part.name = track->getName();
        addSoundEvents(part.events, *track, sound.program, meterLookup, ticks);
        parts.push_back(std::move(part));
    }

    if (parts.empty()) {
        if (error != nullptr)
            *error = "No MIDI notes in the range to export";
        return false;
    }

    int pitchedIndex = 0;
    for (auto& part : parts) {
        const int channel = part.drum ? kMidiDrumChannel : pitchedChannelFor(pitchedIndex++);
        for (auto& event : part.events)
            if (! event.message.isMetaEvent())
                event.message.setChannel(channel);
    }

    juce::MidiFile midi;
    midi.setTicksPerQuarterNote(kMidiTicksPerQuarter);

    auto conductor = conductorEvents(edit, meterLookup, ticks);
    conductor.push_back({ 0, metaOrder, juce::MidiMessage::textMetaEvent(3, "Conductor") });
    addSectionEvents(conductor, edit, meterLookup, ticks);
    conductor.push_back({ ticks.endTick(), endOrder, juce::MidiMessage::endOfTrack() });
    midi.addTrack(toMidiSequence(std::move(conductor)));

    for (auto& part : parts) {
        part.events.push_back({ 0, metaOrder, juce::MidiMessage::textMetaEvent(3, part.name) });
        part.events.push_back({ ticks.endTick(), endOrder, juce::MidiMessage::endOfTrack() });
        midi.addTrack(toMidiSequence(std::move(part.events)));
    }

    const auto temp = destination.getSiblingFile(destination.getFileName() + ".tmp");
    temp.deleteFile();
    bool written = false;
    {
        juce::FileOutputStream output(temp);
        written = output.openedOk() && midi.writeTo(output, 1);
        output.flush();
    }

    if (! written) {
        temp.deleteFile();
        if (error != nullptr)
            *error = "Could not write the MIDI file";
        return false;
    }

    if (! temp.replaceFileIn(destination)) {
        temp.deleteFile();
        if (error != nullptr)
            *error = "Could not publish the MIDI file";
        return false;
    }

    return true;
}

bool ExportController::importMidi(te::Edit&,
                                  te::AudioTrack& track,
                                  const juce::File& source,
                                  double startBeat,
                                  juce::String* error)
{
    return MidiSongImport::mergeOnto(track, source, startBeat, error);
}

} // namespace kantus
