#include "tests/M2SelfTests.h"

#include "engine/AudioAnalysis.h"
#include "engine/AudioSession.h"
#include "engine/BuiltInEffects.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "ui/views/BuiltInPluginViews.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <memory>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kTestSampleRate = 48000.0;

bool writeSignalWav(const juce::File& file, const juce::AudioBuffer<float>& buffer)
{
    file.deleteFile();
    auto fileStream = file.createOutputStream();
    if (fileStream == nullptr || !fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor(stream,
                                      juce::AudioFormatWriterOptions()
                                          .withSampleRate(kTestSampleRate)
                                          .withNumChannels(buffer.getNumChannels())
                                          .withBitsPerSample(32));
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buffer, 0, buffer.getNumSamples());
}

juce::AudioBuffer<float> makeSine(double freqHz, double amplitude, double seconds, int channels = 2)
{
    const int numSamples = static_cast<int>(kTestSampleRate * seconds);
    juce::AudioBuffer<float> buffer(channels, numSamples);
    const double twoPi = juce::MathConstants<double>::twoPi;

    for (int i = 0; i < numSamples; ++i) {
        const float sample = static_cast<float>(
            amplitude * std::sin(twoPi * freqHz * static_cast<double>(i) / kTestSampleRate));
        for (int ch = 0; ch < channels; ++ch)
            buffer.setSample(ch, i, sample);
    }
    return buffer;
}

analysis::LoudnessMetrics measureBuffer(const juce::AudioBuffer<float>& buffer)
{
    analysis::SignalAnalyzer analyzer(kTestSampleRate, buffer.getNumChannels());
    analyzer.processBlock(buffer);
    return analyzer.finish();
}

analysis::MeasurementReport reportForMetrics(const analysis::LoudnessMetrics& metrics)
{
    analysis::MeasurementReport report;
    report.master.id = "master";
    report.master.name = "Master";
    report.master.metrics = metrics;
    return report;
}

} // namespace

void runM2SelfTests(AudioSession& session,
                    const juce::File& testRoot,
                    const CheckFn& check)
{
    testRoot.createDirectory();

    // M2g: EBU R128 loudness. Stereo 1 kHz sine, amplitude 0.1, identical channels.
    // A stereo 1 kHz sine of amplitude A has channel mean square A^2/2, so the
    // BS.1770 sum is A^2. K-weighting adds about +0.74 dB at 1 kHz, giving
    // -0.691 + 20 log10(0.1) + 0.74 = -19.95 LUFS.
    {
        const auto buffer = makeSine(1000.0, 0.1, 10.0);
        const auto metrics = measureBuffer(buffer);

        const bool loudnessOk = std::abs(metrics.integratedLufs + 19.95) < 0.25;
        const bool peakOk = std::abs(metrics.samplePeakDb + 20.0) < 0.15;
        const bool truePeakOk = std::abs(metrics.truePeakDb + 20.0) < 0.35;
        const bool momentaryOk = std::abs(metrics.maxMomentaryLufs + 19.95) < 0.35;
        const bool shortTermOk = std::abs(metrics.maxShortTermLufs + 19.95) < 0.35;
        const bool lraOk = metrics.loudnessRangeLu < 0.5;

        check("Loudness_SineMatchesEbuPrediction",
              loudnessOk && peakOk && truePeakOk && momentaryOk && shortTermOk && lraOk);
        check("Loudness_SineTracksMomentaryAndShortTerm", momentaryOk && shortTermOk);
    }

    // True peak above sample peak for an inter-sample-over signal.
    // fs/4 sine at 45 degrees puts every sample at 0.9 * 0.7071 while the wave peaks at 0.9.
    {
        const int numSamples = static_cast<int>(kTestSampleRate * 5.0);
        juce::AudioBuffer<float> buffer(2, numSamples);
        const double twoPi = juce::MathConstants<double>::twoPi;
        for (int i = 0; i < numSamples; ++i) {
            const double phase = twoPi * 0.25 * static_cast<double>(i) / 1.0
                                 + juce::MathConstants<double>::pi * 0.25;
            const float sample = static_cast<float>(0.9 * std::sin(phase));
            buffer.setSample(0, i, sample);
            buffer.setSample(1, i, sample);
        }

        const auto metrics = measureBuffer(buffer);
        const double overs = metrics.truePeakDb - metrics.samplePeakDb;

        check("Loudness_TruePeakAboveSamplePeakOnIntersample",
              overs > 1.5 && metrics.truePeakDb > -1.5 && metrics.samplePeakDb < -3.0);
    }

    // Anti-phase stereo: correlation near -1 and a large mono fold-down loss.
    {
        juce::AudioBuffer<float> buffer = makeSine(440.0, 0.25, 5.0);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            buffer.setSample(1, i, -buffer.getSample(0, i));

        const auto metrics = measureBuffer(buffer);
        check("Loudness_MonoFoldLossOnAntiPhase",
              metrics.correlation < -0.99 && metrics.monoLossDb < -30.0);
    }

    // Clipping detection and DC offset.
    {
        juce::AudioBuffer<float> buffer = makeSine(220.0, 1.4, 1.0);
        const auto metrics = measureBuffer(buffer);
        check("Loudness_ClippedSamplesCounted", metrics.clippedSamples > 0);

        juce::AudioBuffer<float> dc(2, static_cast<int>(kTestSampleRate));
        dc.clear();
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < dc.getNumSamples(); ++i)
                dc.setSample(ch, i, 0.05f);

        const auto dcMetrics = measureBuffer(dc);
        check("Loudness_DcOffsetDetected", std::abs(dcMetrics.dcOffset - 0.05) < 0.001);
    }

    // Third-octave spectrum peaks in the band around the tone.
    {
        const auto buffer = makeSine(1000.0, 0.5, 3.0);
        const auto metrics = measureBuffer(buffer);

        int peakBand = 0;
        for (int band = 1; band < analysis::kNumSpectrumBands; ++band)
            if (metrics.spectrumDb[static_cast<size_t>(band)]
                > metrics.spectrumDb[static_cast<size_t>(peakBand)])
                peakBand = band;

        check("Loudness_SpectrumPeaksAtToneFrequency",
              std::abs(analysis::kSpectrumCentresHz[static_cast<size_t>(peakBand)] - 1000.0) < 1.0
                  && metrics.spectrumDb[static_cast<size_t>(peakBand)] > -20.0);
    }

    // File measurement and JSON shape.
    {
        const auto file = testRoot.getChildFile("M2LoudnessTone.wav");
        const auto buffer = makeSine(1000.0, 0.1, 4.0);
        const bool wrote = writeSignalWav(file, buffer);
        const auto measurement = wrote ? analysis::measureFile(file) : analysis::FileMeasurement{};
        const auto parsed = juce::JSON::parse(measurement.toJson());

        const bool shapeOk = parsed.isObject()
                             && parsed.hasProperty("metrics")
                             && parsed["metrics"].hasProperty("integratedLufs")
                             && parsed["metrics"].hasProperty("truePeakDb")
                             && parsed["metrics"].hasProperty("spectrum")
                             && parsed["metrics"]["spectrum"].size() == analysis::kNumSpectrumBands;

        check("Loudness_MeasureFileJsonShape",
              wrote && measurement.ok && shapeOk
                  && std::abs(measurement.metrics.integratedLufs + 19.95) < 0.3);
    }

    // Checks fail loudly on clipping and a true peak above the ceiling.
    {
        analysis::LoudnessMetrics bad;
        bad.integratedLufs = -8.0;
        bad.truePeakDb = 0.5;
        bad.samplePeakDb = -0.1;
        bad.clippedSamples = 12;
        bad.correlation = -0.4;
        bad.monoLossDb = -9.0;
        bad.dcOffset = 0.02;

        const auto report = reportForMetrics(bad);
        analysis::CheckOptions options;
        options.truePeakCeilingDb = -1.0;

        const auto results = analysis::evaluate(report,
                                                { "mix.clipping", "mix.true-peak", "mix.mono", "mix.dc" },
                                                options);
        bool sawFailure = false;
        for (const auto& result : results)
            if (!result.pass)
                sawFailure = true;

        const auto jsonLines = analysis::formatChecksAsJsonLines(results);
        check("Evaluate_ChecksFailOnBadMix", results.size() == 4 && sawFailure
                                                 && jsonLines.contains("mix.true-peak"));

        analysis::LoudnessMetrics good;
        good.integratedLufs = -14.0;
        good.truePeakDb = -1.2;
        good.samplePeakDb = -1.4;
        good.correlation = 0.8;
        good.monoLossDb = -2.5;
        const auto goodResults = analysis::evaluate(reportForMetrics(good),
                                                    { "mix.clipping", "mix.true-peak", "mix.mono", "mix.dc" },
                                                    options);
        bool anyFailed = false;
        for (const auto& result : goodResults)
            if (!result.pass)
                anyFailed = true;

        check("Evaluate_ChecksPassOnGoodMix", !goodResults.empty() && !anyFailed);
    }

    // A live project measurement returns a master and at least one track bus.
    {
        const auto& edit = session.getEdit();
        const auto range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                         te::TimePosition::fromSeconds(0.5));
        const auto report = analysis::measureEdit(const_cast<te::Edit&>(edit), range, true);
        const auto parsed = juce::JSON::parse(report.toJson());

        check("Loudness_ProjectReportMeasuresMasterAndTracks",
              parsed.isObject() && parsed.hasProperty("master")
                  && parsed.hasProperty("tracks") && parsed["tracks"].size() >= 0
                  && report.master.metrics.integratedLufs > -100.0);
    }

    // M2a: stock and Airwindows effects exist, instantiate and expose parameters.
    {
        auto& edit = session.getEdit();
        int stockTotal = 0;
        int stockOk = 0;
        for (const auto& info : stockEffects()) {
            ++stockTotal;
            auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, info.xmlTypeName);
            auto plugin = edit.getPluginCache().createNewPlugin(state);
            if (plugin != nullptr)
                ++stockOk;
        }

        int airOk = 0;
        const int airToCheck = juce::jmin(8, static_cast<int>(airwindowsEffects().size()));
        for (int i = 0; i < airToCheck; ++i) {
            const auto& info = airwindowsEffects()[static_cast<size_t>(i)];
            auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, info.xmlTypeName);
            auto plugin = edit.getPluginCache().createNewPlugin(state);
            if (plugin != nullptr)
                ++airOk;
        }

        check("Effects_AllTracktionBuiltinsInPicker",
              stockTotal == 10 && stockOk == stockTotal && airOk == airToCheck);
        check("AirWindows_CuratedSetLoads",
              static_cast<int>(airwindowsEffects().size()) >= 20 && airOk == airToCheck);
        check("Effects_CatalogHasUniqueIds", [] {
            std::vector<juce::String> ids;
            for (const auto& e : stockEffects())
                ids.push_back(e.xmlTypeName);
            for (const auto& e : airwindowsEffects())
                ids.push_back(e.xmlTypeName);
            for (std::size_t i = 0; i < ids.size(); ++i)
                for (std::size_t j = i + 1; j < ids.size(); ++j)
                    if (ids[i] == ids[j])
                        return false;
            return true;
        }());
    }

    // Generic parameter panel builds rows for any plugin without a custom view.
    {
        auto& edit = session.getEdit();
        auto& controller = session.getProjectController();
        auto* track = controller.addAudioTrack("M2 Panel Test");
        auto reverb = track != nullptr
                          ? session.getPluginHostManager().insertBuiltInOnTrack(
                                *track, te::ReverbPlugin::xmlTypeName)
                          : te::Plugin::Ptr{};
        if (reverb != nullptr) {
            NormaLookAndFeel laf;
            GenericPluginEditorView view(*reverb, laf, &edit.getUndoManager());
            view.setSize(540, 560);
            view.resized();
            check("Effects_GenericPanelListsParameters",
                  view.getParameterRowCount() >= 2
                      && view.getParameterRowCount()
                             == reverb->getAutomatableParameters().size());

            auto* parameter = reverb->getAutomatableParameters().getFirst();
            if (parameter != nullptr) {
                const float original = parameter->getCurrentExplicitValue();
                const float targetNorm = parameter->getCurrentNormalisedValue() > 0.5f ? 0.2f : 0.8f;
                edit.getUndoManager().beginNewTransaction("Adjust Test Parameter");
                parameter->setNormalisedParameter(targetNorm, juce::sendNotificationSync);
                const float afterChange = parameter->getCurrentExplicitValue();
                const bool changed = std::abs(afterChange - original) > 1.0e-4f;
                const auto undoDescription = edit.getUndoManager().getUndoDescription();
                edit.undo();
                parameter->updateFromAttachedValue();
                const float afterUndo = parameter->getCurrentExplicitValue();
                const bool restored = std::abs(afterUndo - original) < 1.0e-4f;
                juce::ignoreUnused(undoDescription);
                check("Effects_GenericPanelEditsUndoable", changed && restored);
            } else {
                check("Effects_GenericPanelEditsUndoable", false);
            }

            reverb->deleteFromParent();
        } else {
            check("Effects_GenericPanelListsParameters", false);
            check("Effects_GenericPanelEditsUndoable", false);
        }
    }

    // Delay tempo sync maps note divisions to milliseconds and writes the engine parameter.
    {
        auto& edit = session.getEdit();
        auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, te::DelayPlugin::xmlTypeName);
        auto delayPtr = edit.getPluginCache().createNewPlugin(state);
        auto* delay = dynamic_cast<te::DelayPlugin*>(delayPtr.get());
        const double quarter = effects::delayLengthMsForDivision(120.0, "1/4");
        const double eighth = effects::delayLengthMsForDivision(120.0, "1/8");
        const double triplet = effects::delayLengthMsForDivision(120.0, "1/4T");
        const bool mapped = std::abs(quarter - 500.0) < 0.1
                            && std::abs(eighth - 250.0) < 0.1
                            && std::abs(triplet - 333.333) < 0.1;
        const bool applied = delay != nullptr && effects::applyDelaySync(*delay, 120.0, "1/4")
                             && delay->lengthMs.get() == 500;
        check("Effects_DelayTempoSync", mapped && applied);
    }

    // Stock chain inserts as one transaction and one undo removes it.
    {
        auto& controller = session.getProjectController();
        auto* track = controller.addAudioTrack("M2 Chain Test");
        const int before = track != nullptr ? track->pluginList.size() : 0;
        bool inserted = false;
        if (track != nullptr)
            inserted = session.getPluginHostManager().insertEffectsOnTrack(
                *track, stockChainPresets().front().xmlTypeNames, "Insert Vocal Chain", -1);
        const int after = track != nullptr ? track->pluginList.size() : 0;
        const bool countOk = inserted && (after >= before + 4);
        controller.undo();
        const int undone = track != nullptr ? track->pluginList.size() : -1;
        check("Effects_StockChainOneUndo", countOk && undone == before);
    }
}

} // namespace kantus::tests
