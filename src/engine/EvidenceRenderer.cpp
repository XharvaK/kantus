#include "engine/EvidenceRenderer.h"

#include "engine/AudioAnalysis.h"
#include "engine/DrumMachineKitController.h"
#include "ui/tokens/kantus.hpp"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_graphics/juce_graphics.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace kantus {

namespace {

constexpr double kMinFrequencyHz = 30.0;
constexpr double kMaxFrequencyHz = 16000.0;
constexpr double kSpectrogramFloorDb = -92.0;
constexpr double kSpectrogramCeilingDb = -8.0;
constexpr int kFftOrder = 10;
constexpr int kFftSize = 1 << kFftOrder;
constexpr int kImageWidth = 1600;
constexpr int kSpectrogramHeight = 820;
constexpr int kPlotLeft = 72;
constexpr int kPlotTop = 28;
constexpr int kPlotRight = 28;
constexpr int kPlotBottom = 64;

bool trackHasInstrument(const te::AudioTrack& track)
{
    for (auto* plugin : track.pluginList)
        if (plugin != nullptr && plugin->isSynth())
            return true;

    return false;
}

juce::Colour token(std::uint32_t argb)
{
    return juce::Colour(argb);
}

juce::Font evidenceFont(float height, bool bold = false)
{
    return juce::Font(juce::FontOptions().withHeight(height).withStyleFlags(
        bold ? juce::Font::bold : juce::Font::plain));
}

/** Viridis-like ramp used for the spectrogram intensity. */
juce::Colour viridis(float value)
{
    static const std::array<juce::Colour, 6> stops {
        juce::Colour(0xff440154), juce::Colour(0xff414487), juce::Colour(0xff2a788e),
        juce::Colour(0xff22a884), juce::Colour(0xff7ad151), juce::Colour(0xfffde725)
    };

    const float clamped = juce::jlimit(0.0f, 1.0f, value);
    const float position = clamped * static_cast<float>(stops.size() - 1);
    const int index = juce::jlimit(0, static_cast<int>(stops.size()) - 2,
                                   static_cast<int>(std::floor(position)));
    const float fraction = position - static_cast<float>(index);
    return stops[static_cast<std::size_t>(index)].interpolatedWith(
        stops[static_cast<std::size_t>(index) + 1], fraction);
}

bool loadWav(const juce::File& file, juce::AudioBuffer<float>& buffer, double& sampleRate)
{
    juce::AudioFormatManager manager;
    manager.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(manager.createReaderFor(file));

    if (reader == nullptr)
        return false;

    const auto length = static_cast<juce::int64>(reader->lengthInSamples);
    const int channels = juce::jlimit(1, 2, static_cast<int>(reader->numChannels));

    if (length <= 0 || length > static_cast<juce::int64>(48000) * 300)
        return false;

    buffer.setSize(channels, static_cast<int>(length));
    reader->read(&buffer, 0, static_cast<int>(length), 0, true, true);
    sampleRate = reader->sampleRate;
    return true;
}

void drawBarBeatGrid(juce::Graphics& g,
                     const juce::Rectangle<float>& plot,
                     te::Edit& edit,
                     double startBeat,
                     double endBeat,
                     bool withLabels)
{
    if (endBeat <= startBeat)
        return;

    const auto startTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto endTime = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(endBeat));
    const double duration = std::max(1.0e-6, (endTime - startTime).inSeconds());
    const auto text = token(norma::kantus::dark_standard::text_tertiary);

    for (int beat = static_cast<int>(std::floor(startBeat)); beat <= static_cast<int>(std::ceil(endBeat));
         ++beat) {
        const auto time = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(static_cast<double>(beat)));
        const double seconds = (time - startTime).inSeconds();

        if (seconds < 0.0 || seconds > duration)
            continue;

        const float x = plot.getX() + static_cast<float>(seconds / duration) * plot.getWidth();
        const auto bars = edit.tempoSequence.toBarsAndBeats(time);
        const bool barLine = bars.getWholeBeats() == 0;
        g.setColour(barLine ? token(norma::kantus::dark_standard::line_edge).withAlpha(0.55f)
                            : token(norma::kantus::dark_standard::line_divider));
        g.drawVerticalLine(juce::roundToInt(x), plot.getY(), plot.getBottom());

        if (withLabels && barLine) {
            g.setColour(text);
            g.setFont(evidenceFont(11.0f));
            g.drawText(juce::String(bars.bars + 1),
                       juce::Rectangle<float>(x + 4.0f, plot.getBottom() + 4.0f, 40.0f, 16.0f),
                       juce::Justification::centredLeft);
        }
    }
}

juce::File writeSpectrogram(te::Edit& edit,
                            const juce::AudioBuffer<float>& buffer,
                            double sampleRate,
                            double startBeat,
                            double endBeat,
                            const juce::File& dest)
{
    const int numSamples = buffer.getNumSamples();

    if (numSamples <= 0 || sampleRate <= 0.0)
        return {};

    juce::Image image(juce::Image::ARGB, kImageWidth, kSpectrogramHeight, true);

    const juce::Rectangle<float> plot(static_cast<float>(kPlotLeft),
                                      static_cast<float>(kPlotTop),
                                      static_cast<float>(kImageWidth - kPlotLeft - kPlotRight),
                                      static_cast<float>(kSpectrogramHeight - kPlotTop - kPlotBottom));
    const int plotWidth = static_cast<int>(plot.getWidth());
    const int plotHeight = static_cast<int>(plot.getHeight());

    juce::dsp::FFT fft(kFftOrder);
    std::vector<float> window(static_cast<std::size_t>(kFftSize));
    double windowSum = 0.0;

    for (int i = 0; i < kFftSize; ++i) {
        window[static_cast<std::size_t>(i)] =
            0.5f - 0.5f * static_cast<float>(std::cos(2.0 * juce::MathConstants<double>::pi
                                                      * static_cast<double>(i)
                                                      / static_cast<double>(kFftSize - 1)));
        windowSum += window[static_cast<std::size_t>(i)];
    }

    const double windowGain = std::max(1.0, windowSum);
    std::vector<float> fftData(static_cast<std::size_t>(kFftSize) * 2, 0.0f);

    std::vector<int> binIndex(static_cast<std::size_t>(plotHeight));
    std::vector<float> binFraction(static_cast<std::size_t>(plotHeight));

    for (int y = 0; y < plotHeight; ++y) {
        const double t = 1.0 - static_cast<double>(y) / static_cast<double>(juce::jmax(1, plotHeight - 1));
        const double frequency = kMinFrequencyHz * std::pow(kMaxFrequencyHz / kMinFrequencyHz, t);
        const double exactBin = frequency * static_cast<double>(kFftSize) / sampleRate;
        const int index = juce::jlimit(1, kFftSize / 2 - 2, static_cast<int>(std::floor(exactBin)));
        binIndex[static_cast<std::size_t>(y)] = index;
        binFraction[static_cast<std::size_t>(y)] = static_cast<float>(exactBin - std::floor(exactBin));
    }

    const int numChannels = buffer.getNumChannels();

    // JUCE draws into an offscreen image through a deferred backend, so the
    // graphics context must end before the image is written to disk.
    {
        juce::Graphics g(image);
        g.fillAll(token(norma::kantus::dark_standard::surface_sunken));
        g.setColour(token(norma::kantus::dark_standard::surface_base));
        g.fillRect(plot);
    }

    {
        for (int x = 0; x < plotWidth; ++x) {
            const int centre = juce::jlimit(0, juce::jmax(0, numSamples - 1),
                                            static_cast<int>(static_cast<double>(x)
                                                             / static_cast<double>(juce::jmax(1, plotWidth - 1))
                                                             * static_cast<double>(numSamples - 1)));
            const int start = centre - kFftSize / 2;
            std::fill(fftData.begin(), fftData.end(), 0.0f);

            for (int i = 0; i < kFftSize; ++i) {
                const int sample = start + i;

                if (sample < 0 || sample >= numSamples)
                    continue;

                float value = 0.0f;

                for (int channel = 0; channel < numChannels; ++channel)
                    value += buffer.getSample(channel, sample);

                value /= static_cast<float>(numChannels);
                fftData[static_cast<std::size_t>(i)] = value * window[static_cast<std::size_t>(i)];
            }

            fft.performFrequencyOnlyForwardTransform(fftData.data(), true);

            for (int y = 0; y < plotHeight; ++y) {
                const int index = binIndex[static_cast<std::size_t>(y)];
                const float fraction = binFraction[static_cast<std::size_t>(y)];
                const float magnitude = fftData[static_cast<std::size_t>(index)] * (1.0f - fraction)
                                        + fftData[static_cast<std::size_t>(index + 1)] * fraction;
                const double amplitude = static_cast<double>(magnitude) * 2.0 / windowGain;
                const double db = juce::Decibels::gainToDecibels(amplitude, kSpectrogramFloorDb);
                const float intensity = static_cast<float>((db - kSpectrogramFloorDb)
                                                           / (kSpectrogramCeilingDb - kSpectrogramFloorDb));
                image.setPixelAt(static_cast<int>(plot.getX()) + x,
                                 static_cast<int>(plot.getY()) + y,
                                 viridis(intensity));
            }
        }
    }

    {
        juce::Graphics g(image);
        const auto text = token(norma::kantus::dark_standard::text_secondary);
        const auto accent = token(norma::kantus::dark_standard::accent_text);

        drawBarBeatGrid(g, plot, edit, startBeat, endBeat, true);

        static const std::array<double, 7> kFrequencyTicks { 30.0, 100.0, 300.0, 1000.0, 3000.0,
                                                              10000.0, 16000.0 };
        g.setFont(evidenceFont(11.0f));

        for (const double frequency : kFrequencyTicks) {
            const double t = std::log(frequency / kMinFrequencyHz) / std::log(kMaxFrequencyHz
                                                                              / kMinFrequencyHz);
            const float y = plot.getBottom() - static_cast<float>(t) * plot.getHeight();
            g.setColour(token(norma::kantus::dark_standard::line_divider));
            g.drawHorizontalLine(juce::roundToInt(y), plot.getX(), plot.getRight());
            g.setColour(text);
            const auto label = frequency >= 1000.0
                                   ? juce::String(frequency / 1000.0, frequency >= 10000.0 ? 0 : 0) + "k"
                                   : juce::String(static_cast<int>(frequency));
            g.drawText(label + " Hz",
                       juce::Rectangle<float>(4.0f, y - 8.0f, static_cast<float>(kPlotLeft) - 10.0f, 16.0f),
                       juce::Justification::centredRight);
        }

        g.setColour(accent);
        g.setFont(evidenceFont(13.0f, true));
        g.drawText("Spectrogram 30 Hz to 16 kHz",
                   juce::Rectangle<float>(static_cast<float>(kPlotLeft),
                                          static_cast<float>(kPlotTop) - 24.0f,
                                          plot.getWidth(),
                                          20.0f),
                   juce::Justification::centredLeft);
        g.setColour(text);
        g.setFont(evidenceFont(11.0f));
        g.drawText("bar",
                   juce::Rectangle<float>(plot.getRight() - 40.0f, plot.getBottom() + 4.0f, 36.0f, 16.0f),
                   juce::Justification::centredRight);

        g.setColour(token(norma::kantus::dark_standard::line_edge));
        g.drawRect(plot, 1.0f);
    }

    dest.deleteFile();
    juce::FileOutputStream stream(dest);

    if (! stream.openedOk())
        return {};

    juce::PNGImageFormat png;
    return png.writeImageToStream(image, stream) ? dest : juce::File();
}

juce::File writeWaveform(const juce::AudioBuffer<float>& master,
                         double masterRate,
                         const std::vector<std::pair<juce::String, juce::AudioBuffer<float>>>& tracks,
                         const juce::File& dest)
{
    const int rowCount = 1 + static_cast<int>(tracks.size());
    constexpr int rowHeight = 104;
    constexpr int labelWidth = 156;
    const int height = juce::jlimit(160, 1600, 36 + rowCount * rowHeight);

    juce::Image image(juce::Image::ARGB, kImageWidth, height, true);

    // JUCE draws into an offscreen image through a deferred backend, so the
    // graphics context must end before the image is written to disk.
    {
        juce::Graphics g(image);
        g.fillAll(token(norma::kantus::dark_standard::surface_sunken));

        const auto text = token(norma::kantus::dark_standard::text_secondary);
        const auto accent = token(norma::kantus::dark_standard::accent_text);
        const auto line = token(norma::kantus::dark_standard::line_divider);

        struct Row {
            juce::String name;
            const juce::AudioBuffer<float>* buffer;
            juce::Colour colour;
        };

        std::vector<Row> rows;
        rows.push_back({ "Master", &master, accent });

        static const std::array<std::uint32_t, 4> kTrackColours {
            norma::kantus::dark_standard::daw.track_audio,
            norma::kantus::dark_standard::daw.track_midi,
            norma::kantus::dark_standard::daw.track_bus,
            norma::kantus::dark_standard::daw.track_stack
        };

        for (std::size_t i = 0; i < tracks.size(); ++i)
            rows.push_back({ tracks[i].first, &tracks[i].second,
                             token(kTrackColours[i % kTrackColours.size()]) });

        g.setFont(evidenceFont(13.0f, true));
        g.setColour(text);
        g.drawText("Waveform", juce::Rectangle<int>(16, 8, 240, 20), juce::Justification::centredLeft);

        for (std::size_t r = 0; r < rows.size(); ++r) {
            const int top = 36 + static_cast<int>(r) * rowHeight;
            const juce::Rectangle<int> plot(labelWidth, top + 10, kImageWidth - labelWidth - 24,
                                            rowHeight - 20);
            const auto& buffer = *rows[r].buffer;
            const int numSamples = buffer.getNumSamples();

            g.setColour(juce::Colour(0x14000000));
            g.fillRect(plot);
            g.setColour(line);
            g.drawHorizontalLine(plot.getCentreY(), static_cast<float>(plot.getX()),
                                 static_cast<float>(plot.getRight()));

            if (numSamples > 0) {
                const int channels = buffer.getNumChannels();
                const float centre = static_cast<float>(plot.getCentreY());
                const float halfHeight = static_cast<float>(plot.getHeight()) * 0.5f - 2.0f;

                for (int x = 0; x < plot.getWidth(); ++x) {
                    const int from = static_cast<int>(static_cast<double>(x)
                                                      / static_cast<double>(plot.getWidth())
                                                      * numSamples);
                    const int to = juce::jlimit(from + 1, numSamples,
                                                static_cast<int>(static_cast<double>(x + 1)
                                                                 / static_cast<double>(plot.getWidth())
                                                                 * numSamples));
                    float peak = 0.0f;

                    for (int channel = 0; channel < channels; ++channel) {
                        const auto range = buffer.findMinMax(channel, from, to - from);
                        peak = std::max(peak, std::max(std::abs(range.getStart()),
                                                       std::abs(range.getEnd())));
                    }

                    peak = juce::jlimit(0.0f, 1.0f, peak);
                    g.setColour(rows[r].colour.withAlpha(0.85f));
                    g.drawVerticalLine(plot.getX() + x, centre - peak * halfHeight,
                                       centre + peak * halfHeight);
                }
            }

            g.setColour(text);
            g.setFont(evidenceFont(12.0f));
            g.drawText(rows[r].name, juce::Rectangle<int>(16, top + 10, labelWidth - 24, rowHeight - 20),
                       juce::Justification::centredLeft);
        }
    }

    juce::ignoreUnused(masterRate);

    dest.deleteFile();
    juce::FileOutputStream stream(dest);

    if (! stream.openedOk())
        return {};

    juce::PNGImageFormat png;
    return png.writeImageToStream(image, stream) ? dest : juce::File();
}

juce::var metricsToVar(const analysis::LoudnessMetrics& metrics)
{
    auto* object = new juce::DynamicObject();
    object->setProperty("integratedLufs", metrics.integratedLufs);
    object->setProperty("maxMomentaryLufs", metrics.maxMomentaryLufs);
    object->setProperty("maxShortTermLufs", metrics.maxShortTermLufs);
    object->setProperty("loudnessRangeLu", metrics.loudnessRangeLu);
    object->setProperty("samplePeakDb", metrics.samplePeakDb);
    object->setProperty("truePeakDb", metrics.truePeakDb);
    object->setProperty("rmsDb", metrics.rmsDb);
    object->setProperty("crestDb", metrics.crestDb);
    object->setProperty("correlation", metrics.correlation);
    object->setProperty("stereoWidth", metrics.stereoWidth);
    object->setProperty("dcOffset", metrics.dcOffset);

    juce::Array<juce::var> spectrum;

    for (const double band : metrics.spectrumDb)
        spectrum.add(band);

    juce::Array<juce::var> centres;

    for (const double centre : analysis::kSpectrumCentresHz)
        centres.add(centre);

    object->setProperty("spectrumDb", juce::var(spectrum));
    object->setProperty("spectrumCentresHz", juce::var(centres));
    return juce::var(object);
}

double numberFrom(const juce::var& object, const char* name)
{
    if (auto* dynamic = object.getDynamicObject())
        return static_cast<double>(dynamic->getProperty(name));

    return 0.0;
}

} // namespace

juce::var EvidenceResult::toVar() const
{
    auto* object = new juce::DynamicObject();
    object->setProperty("ok", ok);

    if (error.isNotEmpty())
        object->setProperty("error", error);

    if (spectrogramPng.existsAsFile())
        object->setProperty("spectrogramPng", spectrogramPng.getFullPathName());
    if (waveformPng.existsAsFile())
        object->setProperty("waveformPng", waveformPng.getFullPathName());
    if (auditionWav.existsAsFile())
        object->setProperty("auditionWav", auditionWav.getFullPathName());
    if (metricsJson.existsAsFile())
        object->setProperty("metricsJson", metricsJson.getFullPathName());

    object->setProperty("metrics", metrics);

    if (! metricsDelta.isVoid())
        object->setProperty("metricsDelta", metricsDelta);

    return juce::var(object);
}

EvidenceResult renderEvidence(te::Edit& edit, const EvidenceOptions& options)
{
    EvidenceResult result;

    if (! options.outputFolder.isDirectory() && ! options.outputFolder.createDirectory().wasOk()) {
        result.error = "Could not create the output folder.";
        return result;
    }

    if (options.endBeat <= options.startBeat) {
        result.error = "endBeat must be later than startBeat.";
        return result;
    }

    auto range = te::TimeRange(edit.tempoSequence.toTime(
                                   te::BeatPosition::fromBeats(std::max(0.0, options.startBeat))),
                               edit.tempoSequence.toTime(
                                   te::BeatPosition::fromBeats(options.endBeat)));

    if (range.getLength() <= te::TimeDuration::fromSeconds(0.0)) {
        result.error = "The requested range is empty.";
        return result;
    }

    const auto tempRoot = juce::File::getSpecialLocation(juce::File::tempDirectory)
                              .getChildFile("KantusEvidence_" + juce::String(juce::Time::currentTimeMillis()));
    tempRoot.createDirectory();
    const auto cleanup = [&tempRoot] { tempRoot.deleteRecursively(); };

    const auto prefix = options.prefix.isNotEmpty() ? options.prefix : juce::String("evidence");

    const auto masterWav = tempRoot.getChildFile("master.wav");
    const auto allTracks = te::getAllTracks(edit);

    if (! analysis::renderRangeToWav(edit, allTracks, true, range, masterWav)) {
        cleanup();
        result.error = "The offline render produced no audio.";
        return result;
    }

    juce::AudioBuffer<float> master;
    double sampleRate = 48000.0;

    if (! loadWav(masterWav, master, sampleRate)) {
        cleanup();
        result.error = "Could not read the rendered master.";
        return result;
    }

    std::vector<std::pair<juce::String, juce::AudioBuffer<float>>> trackBuffers;
    int trackIndex = 0;

    for (auto* track : te::getAudioTracks(edit)) {
        if (track == nullptr || ! DrumMachineKitController::hasRenderableContent(*track)
            || trackIndex >= 6)
            continue;

        // The conductor carries the kit's MIDI, not audio.
        if (DrumMachineKitController::isConductor(*track) && ! trackHasInstrument(*track))
            continue;

        const auto trackWav = tempRoot.getChildFile("track_" + juce::String(trackIndex) + ".wav");
        juce::AudioBuffer<float> buffer;
        double rate = sampleRate;

        if (analysis::renderRangeToWav(edit, { track }, false, range, trackWav)
            && loadWav(trackWav, buffer, rate))
            trackBuffers.emplace_back(track->getName(), std::move(buffer));

        ++trackIndex;
    }

    analysis::SignalAnalyzer analyzer(sampleRate, master.getNumChannels());
    analyzer.processBlock(master);
    const auto metrics = analyzer.finish();
    result.metrics = metricsToVar(metrics);

    if (options.includeWaveform) {
        const auto file = options.outputFolder.getChildFile(prefix + "_waveform.png");
        if (file.isAChildOf(options.outputFolder))
            result.waveformPng = writeWaveform(master, sampleRate, trackBuffers, file);
    }

    if (options.includeSpectrogram) {
        const auto file = options.outputFolder.getChildFile(prefix + "_spectrogram.png");
        if (file.isAChildOf(options.outputFolder))
            result.spectrogramPng = writeSpectrogram(edit, master, sampleRate, options.startBeat,
                                                     options.endBeat, file);
    }

    if (options.includeAudition) {
        const auto file = options.outputFolder.getChildFile(prefix + "_audition.wav");
        if (file.isAChildOf(options.outputFolder)) {
            result.auditionWav = file;
            result.auditionWav.deleteFile();
            masterWav.copyFileTo(result.auditionWav);
        }
    }

    const auto metricsFile = options.outputFolder.getChildFile(prefix + "_metrics.json");
    if (metricsFile.isAChildOf(options.outputFolder)) {
        result.metricsJson = metricsFile;
        result.metricsJson.replaceWithText(juce::JSON::toString(result.metrics, true));
    }

    if (options.compareMetrics.existsAsFile()) {
        const auto previous = juce::JSON::parse(options.compareMetrics.loadFileAsString());
        auto* delta = new juce::DynamicObject();
        delta->setProperty("integratedLufs", metrics.integratedLufs - numberFrom(previous, "integratedLufs"));
        delta->setProperty("truePeakDb", metrics.truePeakDb - numberFrom(previous, "truePeakDb"));
        delta->setProperty("loudnessRangeLu",
                           metrics.loudnessRangeLu - numberFrom(previous, "loudnessRangeLu"));
        delta->setProperty("correlation", metrics.correlation - numberFrom(previous, "correlation"));
        result.metricsDelta = juce::var(delta);
    }

    cleanup();

    result.ok = result.metricsJson.existsAsFile()
                && (! options.includeSpectrogram || result.spectrogramPng.existsAsFile())
                && (! options.includeWaveform || result.waveformPng.existsAsFile());

    if (! result.ok && result.error.isEmpty())
        result.error = "One or more evidence files could not be written.";

    return result;
}

} // namespace kantus
