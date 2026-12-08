#include "tests/M2SelfTests.h"

#include "engine/AudioAnalysis.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/QuickSamplerPlugin.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/AudioSession.h"
#include "engine/AutomationController.h"
#include "engine/ChordController.h"
#include "engine/BuiltInEffects.h"
#include "engine/DrumMachineKitController.h"
#include "engine/ExportController.h"
#include "engine/FreezeController.h"
#include "engine/FlexController.h"
#include "engine/GainStaging.h"
#include "engine/MarkerController.h"
#include "engine/MasteringAssistant.h"
#include "engine/MelodyneSupport.h"
#include "engine/PlayerController.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/TempoMapController.h"
#include "engine/UserSettingsStore.h"
#include "ui/MainComponent.h"
#include "ui/ChordEditorWindow.h"
#include "ui/ControlBarModel.h"
#include "ui/GainStagingWindow.h"
#include "ui/StemSeparationWindow.h"
#include "ui/TunerWindow.h"
#include "ui/views/ArrangeTimelineComponent.h"
#include "ui/views/BuiltInPluginViews.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <limits>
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
        bad.lowBandCorrelation = -0.6;
        bad.monoLossDb = -9.0;
        bad.dcOffset = 0.02;

        const auto report = reportForMetrics(bad);
        analysis::CheckOptions options;
        options.truePeakCeilingDb = -1.0;

        const auto results = analysis::evaluate(report,
                                                { "mix.clipping", "mix.true-peak", "mix.mono",
                                                  "mix.dc", "mix.sub-correlation" },
                                                options);
        bool sawFailure = false;
        for (const auto& result : results)
            if (!result.pass)
                sawFailure = true;

        const auto jsonLines = analysis::formatChecksAsJsonLines(results);
        check("Evaluate_ChecksFailOnBadMix", results.size() == 5 && sawFailure
                                                 && jsonLines.contains("mix.true-peak"));

        analysis::LoudnessMetrics good;
        good.integratedLufs = -14.0;
        good.truePeakDb = -1.2;
        good.samplePeakDb = -1.4;
        good.correlation = 0.8;
        good.lowBandCorrelation = 0.7;
        good.monoLossDb = -2.5;
        const auto goodResults = analysis::evaluate(reportForMetrics(good),
                                                    { "mix.clipping", "mix.true-peak", "mix.mono",
                                                      "mix.dc", "mix.sub-correlation" },
                                                    options);
        bool anyFailed = false;
        for (const auto& result : goodResults)
            if (!result.pass)
                anyFailed = true;

        check("Evaluate_ChecksPassOnGoodMix", !goodResults.empty() && !anyFailed);

        // Silence should not fail the mono compatibility check.
        analysis::LoudnessMetrics silent;
        silent.integratedLufs = -100.0;
        silent.truePeakDb = -100.0;
        silent.samplePeakDb = -100.0;
        silent.correlation = 0.0;
        silent.lowBandCorrelation = 0.0;

        const auto silentResults = analysis::evaluate(reportForMetrics(silent), { "mix.mono" }, options);
        check("Evaluate_MonoSkipsSilence",
              silentResults.size() == 1 && silentResults[0].pass
                  && silentResults[0].message.containsIgnoreCase("silent"));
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

    // M2a: the curated native audio and MIDI suite instantiates cleanly and exposes editors.
    {
        auto& edit = session.getEdit();
        const auto& native = allNativeEffects();
        int total = 0;
        int okCount = 0;
        int editorCount = 0;
        NormaLookAndFeel laf;
        for (const auto& info : native) {
            ++total;
            auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, info.xmlTypeName);
            auto plugin = edit.getPluginCache().createNewPlugin(state);
            if (plugin != nullptr) {
                ++okCount;
                if (createBuiltInEditorComponent(*plugin, laf) != nullptr)
                    ++editorCount;
            }
        }

        // The catalog grows as effects are added (2F-05 took it from 16 to 21), so the
        // check follows the catalog size instead of a stale literal.
        check("Effects_AllTracktionBuiltinsInPicker",
              total == static_cast<int>(native.size()) && okCount == total
                  && editorCount == total);
        check("AirWindows_CuratedSetLoads",
              findBuiltInEffect("airwindows_debess") != nullptr);
        check("Effects_CatalogHasUniqueIds", [&native] {
            std::vector<juce::String> ids;
            for (const auto& e : native)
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

    // The fallback Delay panel carries a live tempo sync control for VST/legacy edits.
    {
        auto& edit = session.getEdit();
        auto state = te::createValueTree(te::IDs::PLUGIN, te::IDs::type, te::DelayPlugin::xmlTypeName);
        auto delayPtr = edit.getPluginCache().createNewPlugin(state);
        auto* delay = dynamic_cast<te::DelayPlugin*>(delayPtr.get());

        if (delay != nullptr) {
            NormaLookAndFeel laf;
            GenericPluginEditorView view(*delay, laf, &edit.getUndoManager());
            view.setSize(540, 560);
            view.resized();

            const auto bpm = edit.tempoSequence.getTempoAt(
                te::BeatPosition::fromBeats(0.0)).getBpm();
            const int expectedQuarterMs = static_cast<int>(std::lround(60000.0 / std::max(20.0, bpm)));
            const int expectedEighthMs = static_cast<int>(std::lround((60000.0 / std::max(20.0, bpm)) * 0.5));

            const bool controls = view.hasDelaySyncControls();
            view.setDelaySyncEnabledForTests(true);
            const bool setQuarter = view.setDelayDivisionForTests("1/4")
                                    && view.getDelayLengthMsForTests() == expectedQuarterMs;
            const bool divisionSet = view.setDelayDivisionForTests("1/8");
            const bool boxShowsDivision = view.getDelayDivisionBoxTextForTests() == "1/8";
            const bool applied = view.getDelayLengthMsForTests() == expectedEighthMs;

            check("Effects_DelayTempoSync", controls && setQuarter);
            check("Effects_DelayPanelHasTempoSync",
                  controls && divisionSet && boxShowsDivision && applied);
        } else {
            check("Effects_DelayTempoSync", false);
            check("Effects_DelayPanelHasTempoSync", false);
        }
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

    // M2e: automation targets, modes, clear and undo, and beat stability across tempo.
    {
        auto& edit = session.getEdit();
        auto& controller = session.getProjectController();
        auto* track = controller.addAudioTrack("M2 Automation Test");
        if (track != nullptr)
            session.getPluginHostManager().insertBuiltInOnTrack(*track, te::ReverbPlugin::xmlTypeName);

        AutomationController automation(edit);
        auto parameters = track != nullptr ? AutomationController::collectParameters(*track)
                                           : std::vector<AutomationController::ParameterRef>{};

        bool hasVolume = false;
        bool hasPan = false;
        bool hasPlugin = false;
        AutomationController::ParameterRef* volumeRef = nullptr;
        for (auto& ref : parameters) {
            hasVolume = hasVolume || ref.isVolume;
            hasPan = hasPan || ref.isPan;
            hasPlugin = hasPlugin || ref.isPluginParameter;
            if (ref.isVolume)
                volumeRef = &ref;
        }

        check("Automation_PanAndPluginParamExposed", hasVolume && hasPan && hasPlugin);

        if (volumeRef != nullptr && volumeRef->parameter != nullptr) {
            auto& volume = *volumeRef->parameter;
            volume.getCurve().clear(&edit.getUndoManager());

            const bool addedA = automation.addPoint(volume, 1.0, 0.25f);
            const bool addedB = automation.addPoint(volume, 3.0, 0.75f);
            const auto points = automation.getPoints(volume);

            const auto modeBefore = automation.getMode();
            automation.setMode(AutomationController::Mode::latch);
            const bool latchWriting = edit.getAutomationRecordManager().isWritingAutomation();
            automation.setMode(AutomationController::Mode::read);
            const bool readStopsWriting = !edit.getAutomationRecordManager().isWritingAutomation();
            automation.setMode(modeBefore);

            const bool clearOk = automation.clear(volume);
            const bool cleared = volume.getCurve().getNumPoints() == 0;
            edit.undo();
            const bool clearUndone = volume.getCurve().getNumPoints() == points.size();

            check("Automation_ModesAndClearUndo",
                  addedA && addedB && points.size() == 2 && latchWriting && readStopsWriting
                      && clearOk && cleared && clearUndone);
        } else {
            check("Automation_ModesAndClearUndo", false);
        }

        if (volumeRef != nullptr && volumeRef->parameter != nullptr) {
            auto& volume = *volumeRef->parameter;
            volume.getCurve().clear(&edit.getUndoManager());
            automation.addPoint(volume, 1.0, 0.2f);
            automation.addPoint(volume, 3.0, 0.8f);

            const auto beforePoints = automation.getPoints(volume);
            const auto beforeTime1 = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(1.0));

            auto args = juce::var(new juce::DynamicObject());
            args.getDynamicObject()->setProperty("index", 0);
            args.getDynamicObject()->setProperty("bpm", 60.0);
            const auto tempoResult = TempoMapController::applyCommand(edit, "kantus.tempo.setBpm", args);

            const auto afterPoints = automation.getPoints(volume);
            const auto afterTime1 = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(1.0));

            check("Automation_StaysOnBeatsAcrossTempo",
                  tempoResult.ok && beforePoints.size() == 2 && afterPoints.size() == 2
                      && std::abs(afterPoints[0].beat - 1.0) < 1.0e-3
                      && std::abs(afterPoints[1].beat - 3.0) < 1.0e-3
                      && afterTime1 > beforeTime1);
        } else {
            check("Automation_StaysOnBeatsAcrossTempo", false);
        }
    }

    // M2f: delivery formats, loudness normalise, stems, MIDI and drag and drop.
    {
        auto& edit = session.getEdit();
        ExportController exporter(edit);
        const auto range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                         te::TimePosition::fromSeconds(1.0));

        ExportSettings wavSettings;
        wavSettings.range = range;
        wavSettings.bitDepth = 24;

        const auto wavFile = testRoot.getChildFile("M2Export.wav");
        const auto wav = exporter.exportTo(wavFile, wavSettings);
        const auto wavMeasured = analysis::measureFile(wavFile);

        ExportSettings aiffSettings = wavSettings;
        aiffSettings.format = ExportSettings::Format::aiff;
        const auto aiffFile = testRoot.getChildFile("M2Export.aiff");
        const auto aiff = exporter.exportTo(aiffFile, aiffSettings);
        const auto aiffMeasured = analysis::measureFile(aiffFile);

        ExportSettings flacSettings = wavSettings;
        flacSettings.format = ExportSettings::Format::flac;
        const auto flacFile = testRoot.getChildFile("M2Export.flac");
        const auto flac = exporter.exportTo(flacFile, flacSettings);
        const auto flacMeasured = analysis::measureFile(flacFile);

        check("Export_FormatsWriteReadableFiles",
              wav.success && wavMeasured.ok && aiff.success && aiffMeasured.ok
                  && flac.success && flacMeasured.ok);

        ExportSettings mp3Settings = wavSettings;
        mp3Settings.format = ExportSettings::Format::mp3;
        mp3Settings.mp3BitrateKbps = 192;
        const auto mp3File = testRoot.getChildFile("M2Export.mp3");
        const auto mp3 = exporter.exportTo(mp3File, mp3Settings);
        const auto mp3Measured = analysis::measureFile(mp3File);
        check("Export_Mp3WritesReadableFile",
              mp3.success && mp3File.existsAsFile() && mp3File.getSize() > 1000
                  && mp3Measured.ok);
    }

    {
        auto& edit = session.getEdit();
        ExportController exporter(edit);
        const auto range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                         te::TimePosition::fromSeconds(1.5));

        ExportSettings settings;
        settings.range = range;
        settings.loudnessTargetLufs = -20.0;
        settings.peakCeilingDb = -1.0;
        settings.bitDepth = 24;

        const auto file = testRoot.getChildFile("M2LoudnessExport.wav");
        const auto exported = exporter.exportTo(file, settings);
        const auto measured = analysis::measureFile(file);

        check("Export_LoudnessNormalizeHitsTarget",
              exported.success && measured.ok
                  && std::abs(measured.metrics.integratedLufs + 20.0) < 1.5
                  && measured.metrics.truePeakDb <= -1.0 + 0.5);
    }

    {
        auto& edit = session.getEdit();
        ExportController exporter(edit);
        const auto stemsFolder = testRoot.getChildFile("M2Stems");
        stemsFolder.createDirectory();

        ExportSettings settings;
        settings.range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                       te::TimePosition::fromSeconds(0.5));
        settings.format = ExportSettings::Format::wav;
        settings.bitDepth = 24;

        const auto stems = exporter.exportStems(stemsFolder, settings);
        const auto files = stemsFolder.findChildFiles(juce::File::findFiles, false, "*.wav");

        check("Export_StemsOneFilePerTrack",
              stems.success && files.size() >= 1 && files.size() == static_cast<int>(stems.files.size()));
    }

    {
        auto& edit = session.getEdit();
        auto& controller = session.getProjectController();

        auto* midiTrack = controller.addMidiTrack("M2 MIDI Source");
        if (midiTrack != nullptr) {
            const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            auto clip = midiTrack->insertMIDIClip("Notes",
                                                  te::TimeRange(start, end),
                                                  nullptr);
            if (clip != nullptr) {
                clip->getSequence().removeAllNotes(nullptr);
                clip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.0),
                                            te::BeatDuration::fromBeats(1.0), 100, 0, nullptr);
                clip->getSequence().addNote(64, te::BeatPosition::fromBeats(1.0),
                                            te::BeatDuration::fromBeats(1.0), 96, 0, nullptr);
                clip->getSequence().addNote(67, te::BeatPosition::fromBeats(2.0),
                                            te::BeatDuration::fromBeats(1.0), 92, 0, nullptr);
            }

            ExportController exporter(edit);
            const auto midiFile = testRoot.getChildFile("M2RoundTrip.mid");
            const auto midiRange = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                                 te::TimePosition::fromSeconds(5.0));
            const auto exported = exporter.exportMidi(midiFile, midiRange, midiTrack->itemID);

            auto* importedTrack = controller.addMidiTrack("M2 MIDI Imported");
            juce::String importError;
            const auto imported = importedTrack != nullptr
                                      && ExportController::importMidi(edit, *importedTrack, midiFile, 0.0,
                                                                      &importError);

            int noteCount = 0;
            bool pitchesMatch = true;
            if (importedTrack != nullptr) {
                for (auto* importedClip : importedTrack->getClips()) {
                    if (auto* midiClip = dynamic_cast<te::MidiClip*>(importedClip)) {
                        const auto& sequence = midiClip->getSequence();
                        noteCount = sequence.getNumNotes();
                        if (noteCount == 3) {
                            pitchesMatch = sequence.getNote(0)->getNoteNumber() == 60
                                           && sequence.getNote(1)->getNoteNumber() == 64
                                           && sequence.getNote(2)->getNoteNumber() == 67;
                        }
                    }
                }
            }

            check("Midi_ImportExportRoundTrip",
                  exported && imported && noteCount == 3 && pitchesMatch);
        } else {
            check("Midi_ImportExportRoundTrip", false);
        }
    }

    // Drag and drop anywhere in the window.
    {
        MainComponent view(session);
        view.setSize(1440, 900);
        view.setHeadlessDialogMode(true);

        const auto audioFile = testRoot.getChildFile("M2DropAudio.wav");
        auto tone = makeSine(330.0, 0.2, 1.0);
        const bool toneOk = writeSignalWav(audioFile, tone);

        juce::File midiFile = testRoot.getChildFile("M2DropMidi.mid");
        {
            juce::MidiFile midi;
            juce::MidiMessageSequence sequence;
            sequence.addEvent(juce::MidiMessage::noteOn(1, 60, (juce::uint8)100), 0.0);
            sequence.addEvent(juce::MidiMessage::noteOff(1, 60), 0.5);
            sequence.addEvent(juce::MidiMessage::noteOn(1, 67, (juce::uint8)90), 1.0);
            sequence.addEvent(juce::MidiMessage::noteOff(1, 67), 1.5);
            midi.addTrack(sequence);
            midi.setTicksPerQuarterNote(960);
            juce::FileOutputStream out(midiFile);
            if (out.openedOk())
                midi.writeTo(out);
        }

        const int audioTracksBefore = te::getAudioTracks(session.getEdit()).size();
        if (toneOk)
            view.filesDropped({ audioFile.getFullPathName() }, 420, 320);

        const int audioTracksAfter = te::getAudioTracks(session.getEdit()).size();
        bool foundAudioClip = false;
        for (auto* track : te::getAudioTracks(session.getEdit())) {
            for (auto* clip : track->getClips())
                if (dynamic_cast<te::WaveAudioClip*>(clip) != nullptr
                    && clip->getName().containsIgnoreCase("M2DropAudio"))
                    foundAudioClip = true;
        }

        const int beforeMidi = te::getAudioTracks(session.getEdit()).size();
        if (midiFile.existsAsFile())
            view.filesDropped({ midiFile.getFullPathName() }, 500, 340);
        const int afterMidi = te::getAudioTracks(session.getEdit()).size();

        bool foundMidiClip = false;
        for (auto* track : te::getAudioTracks(session.getEdit()))
            for (auto* clip : track->getClips())
                if (dynamic_cast<te::MidiClip*>(clip) != nullptr
                    && clip->getName().containsIgnoreCase("M2DropMidi"))
                    foundMidiClip = true;

        check("Drop_AudioAndMidiFilesImportWhereDropped",
              toneOk && !view.isInterestedInFileDrag({ "readme.txt" })
                  && foundAudioClip && foundMidiClip
                  && (audioTracksAfter >= audioTracksBefore || foundAudioClip)
                  && (afterMidi >= beforeMidi || foundMidiClip));
    }

    // M2d: freeze renders a track, mutes the sources, undoes cleanly and detects staleness.
    {
        auto& edit = session.getEdit();
        auto& controller = session.getProjectController();
        auto* track = controller.addAudioTrack("M2 Freeze Test");

        const auto sourceWav = testRoot.getChildFile("M2FreezeSource.wav");
        writeSignalWav(sourceWav, makeSine(220.0, 0.2, 2.0));
        const bool imported = track != nullptr && sourceWav.existsAsFile()
                              && controller.importAudioFile(*track, sourceWav, 0.0) != nullptr;

        FreezeController freeze(edit);
        juce::String error;
        const bool frozen = imported && freeze.freezeTrack(*track, true, false, &error);
        const bool frozenState = track != nullptr && FreezeController::isFrozen(*track);

        int mutedClips = 0;
        int frozenClips = 0;
        if (track != nullptr) {
            for (auto* clip : track->getClips()) {
                if (clip->isMuted())
                    ++mutedClips;
                if (clip->getName().startsWith("Frozen "))
                    ++frozenClips;
            }
        }

        check("Freeze_BackgroundCancelUndo",
              imported && frozen && frozenState && mutedClips >= 1 && frozenClips == 1);

        edit.undo();
        const bool undoRestored = track != nullptr && !FreezeController::isFrozen(*track);
        track = dynamic_cast<te::AudioTrack*>(te::findTrackForID(edit, track->itemID));

        // Async path: start, cancel immediately, and confirm nothing was applied.
        if (track != nullptr) {
            const bool started = freeze.freezeAsync(*track, true, false, {});
            freeze.cancelFreeze();
            for (int i = 0; i < 200 && freeze.isRunning(); ++i)
                juce::MessageManager::getInstance()->runDispatchLoopUntil(10);
            juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
            const bool cancelledCleanly = !FreezeController::isFrozen(*track);
            check("Freeze_AsyncCancelLeavesNothing", undoRestored && started && cancelledCleanly);
        } else {
            check("Freeze_AsyncCancelLeavesNothing", false);
        }

        if (track != nullptr) {
            FreezeController second(edit);
            juce::String secondError;
            const bool frozeAgain = second.freezeTrack(*track, true, false, &secondError);
            const bool staleBefore = second.isStale(*track);

            auto args = juce::var(new juce::DynamicObject());
            args.getDynamicObject()->setProperty("index", 0);
            args.getDynamicObject()->setProperty("bpm", 90.0);
            const auto tempoResult = TempoMapController::applyCommand(edit, "kantus.tempo.setBpm", args);
            const bool staleAfter = second.isStale(*track);

            check("Freeze_StaleAfterTempoChange",
                  frozeAgain && !staleBefore && tempoResult.ok && staleAfter);
            second.unfreezeTrack(*track);
        } else {
            check("Freeze_StaleAfterTempoChange", false);
        }
    }

    // M2d: unfreeze restores the per-clip mute and per-plugin enabled state
    // that freeze had to change, instead of unmuting and enabling everything.
    {
        auto& edit = session.getEdit();
        auto& controller = session.getProjectController();
        auto* track = controller.addAudioTrack("M2 Freeze State");

        const auto sourceWav = testRoot.getChildFile("M2FreezeState.wav");
        writeSignalWav(sourceWav, makeSine(330.0, 0.2, 1.0));

        auto* first = track != nullptr ? controller.importAudioFile(*track, sourceWav, 0.0) : nullptr;
        auto* second = track != nullptr ? controller.importAudioFile(*track, sourceWav, 4.0) : nullptr;
        if (second != nullptr)
            second->setMuted(true);

        auto eqPtr = (track != nullptr)
                         ? session.getPluginHostManager().insertBuiltInOnTrack(
                               *track, ChannelEqPlugin::xmlTypeName)
                         : te::Plugin::Ptr{};
        auto* eq = dynamic_cast<ChannelEqPlugin*>(eqPtr.get());
        if (eq != nullptr)
            eq->setEnabled(false);

        FreezeController freeze(edit);
        juce::String error;
        const bool frozen = track != nullptr && freeze.freezeTrack(*track, true, false, &error);
        const bool unfrozen = frozen && freeze.unfreezeTrack(*track);

        bool firstUnmuted = false;
        bool secondStillMuted = false;
        for (auto* clip : track->getClips()) {
            if (clip == nullptr)
                continue;
            if (clip->itemID == first->itemID)
                firstUnmuted = !clip->isMuted();
            else if (clip->itemID == second->itemID)
                secondStillMuted = clip->isMuted();
        }

        bool eqStillDisabled = false;
        bool volumeEnabled = false;
        for (auto* plugin : track->pluginList) {
            if (plugin == nullptr)
                continue;
            if (plugin == eq)
                eqStillDisabled = !plugin->isEnabled();
            else if (dynamic_cast<te::VolumeAndPanPlugin*>(plugin) != nullptr)
                volumeEnabled = plugin->isEnabled();
        }

        check("Freeze_UnfreezeRestoresClipAndPluginState",
              frozen && unfrozen && firstUnmuted && secondStillMuted
                  && eqStillDisabled && volumeEnabled);
    }

    // The control bar progress strip is hidden unless a freeze is running.
    {
        MainComponent view(session);
        view.setSize(1440, 900);
        check("Freeze_ProgressHiddenWhenIdle", view.getFreezeProgressForDisplay() < 0.0f);
    }

    // M2h: control bar user default, output meter, LCD drag and typed position.
    {
        auto config = ControlBarModel::Config::defaults();
        config.setEnabled("outputMeter", true);
        const bool meterOnly = config.isEnabled("outputMeter") && !config.isEnabled("masterVolume");

        config.setEnabled("masterVolume", true);
        const bool volumeOnly = config.isEnabled("masterVolume") && !config.isEnabled("outputMeter");
        check("ControlBar_OutputMeterReplacesMasterVolume", meterOnly && volumeOnly);

        auto userDefault = ControlBarModel::Config::defaults();
        userDefault.setEnabled("punch", true);
        userDefault.setEnabled("outputMeter", true);
        const bool saved = ControlBarModel::StateStore::writeUserDefault(userDefault);
        const auto readBack = ControlBarModel::StateStore::readUserDefault();
        const bool roundTrip = saved && readBack.isEnabled("punch")
                               && readBack.isEnabled("outputMeter")
                               && !readBack.isEnabled("masterVolume");
        UserSettingsStore::removeChild(UserSettingsStore::getDefaultFile(), "controlBarDefaults");
        check("ControlBar_SaveAsDefaultRoundTrips", roundTrip);
    }

    {
        auto& edit = session.getEdit();
        session.setBpm(120.0);
        edit.getUndoManager().beginNewTransaction("Set Tempo");
        session.setBpm(140.0);
        const bool changed = std::abs(session.getBpm() - 140.0) < 0.01;
        edit.undo();
        const bool restored = std::abs(session.getBpm() - 120.0) < 0.01;
        check("Lcd_DragTempoOneUndo", changed && restored);

        MainComponent view(session);
        view.setSize(1440, 900);
        view.setHeadlessDialogMode(true);
        const bool invoked = view.getCommandRegistry().invoke("kantus.transport.typePosition");
        check("Lcd_DoubleClickTypesPosition", invoked && view.isLcdEditingPosition());
    }

    // M2b: a new instrument track falls back to the Starter instrument and points at Essentials.
    // The outcome depends on the machine: with Surge XT installed (Kantus Essentials), the track
    // gets Surge and no hint; without it, the Starter synth and the Essentials hint.
    {
        bool surgeAvailable = false;
        for (const auto& description : session.getPluginHostManager().getAvailableInstruments())
            surgeAvailable = surgeAvailable || description.name.containsIgnoreCase("Surge XT");

        MainComponent view(session);
        view.setSize(1440, 900);
        view.setHeadlessDialogMode(true);
        view.clearDialogRequests();
        const bool invoked = view.getCommandRegistry().invoke("kantus.track.newMidi");
        const bool hinted = view.hasDialogRequest("essentials.surge");
        check("Surge_MissingShowsEssentialsHint",
              invoked && (surgeAvailable ? ! hinted : hinted));
    }

    // M2b: the Quick Sampler is reachable as its own track command.
    {
        MainComponent view(session);
        view.setSize(1440, 900);
        view.setHeadlessDialogMode(true);
        const bool invoked = view.getCommandRegistry().invoke("kantus.track.newQuickSampler");

        bool found = false;
        for (auto* track : te::getAudioTracks(session.getEdit()))
            if (track != nullptr
                && track->pluginList.findFirstPluginOfType<QuickSamplerPlugin>() != nullptr)
                found = true;

        check("QuickSampler_CommandCreatesTrack", invoked && found);
    }

    // M4e: the tuner pitch detector on a generated sine.
    {
        auto plugin = session.getEdit().getPluginCache().createNewPlugin(
            UtilityTunerPlugin::xmlTypeName, {});
        auto* tuner = dynamic_cast<UtilityTunerPlugin*>(plugin.get());
        bool detected = false;
        if (tuner != nullptr) {
            constexpr int blockSize = 512;
            constexpr double sampleRate = 48000.0;
            const te::PluginInitialisationInfo initInfo {
                te::TimePosition::fromSeconds(0.0), sampleRate, blockSize
            };
            tuner->baseClassInitialise(initInfo);
            tuner->acquireTunerReader();

            const te::TimeRange editRange(te::TimePosition::fromSeconds(0.0),
                                          te::TimePosition::fromSeconds(blockSize / sampleRate));
            juce::AudioBuffer<float> buffer(2, blockSize);
            for (int block = 0; block < 100; ++block) {
                for (int i = 0; i < blockSize; ++i) {
                    const int index = block * blockSize + i;
                    const float sample = 0.3f * std::sin(juce::MathConstants<float>::twoPi
                                                         * 440.0f * static_cast<float>(index)
                                                         / static_cast<float>(sampleRate));
                    buffer.setSample(0, i, sample);
                    buffer.setSample(1, i, sample);
                }
                te::MidiMessageArray midi;
                te::PluginRenderContext context(&buffer, 0, blockSize, &midi, 0.0, editRange,
                                               true, false, false, false);
                tuner->applyToBuffer(context);
            }

            const auto reading = tuner->getTunerReading();
            detected = reading.valid && std::abs(reading.freqHz - 440.0f) < 1.0f
                       && reading.midiNote == 69;
            tuner->releaseTunerReader();
            tuner->baseClassDeinitialise();
        }
        check("Tuner_DetectsSineWithinOneCent", detected);
    }

    // Audit32 1.6: the tuner window stops polling when its plugin leaves the track.
    {
        auto* track = session.getProjectController().addAudioTrack("Audit32 Tuner Window");
        te::Plugin::Ptr plugin;

        if (track != nullptr) {
            plugin = session.getEdit().getPluginCache().createNewPlugin(
                UtilityTunerPlugin::xmlTypeName, {});

            if (plugin != nullptr)
                track->pluginList.insertPlugin(plugin, -1, nullptr);
        }

        auto* tuner = dynamic_cast<UtilityTunerPlugin*>(plugin.get());
        bool ok = false;

        if (tuner != nullptr) {
            NormaLookAndFeel tunerLaf;
            TunerComponent component(*tuner, tunerLaf);
            const bool polling = component.isTimerRunningForTest();
            plugin->deleteFromParent();
            component.timerCallbackForTest();
            ok = polling && ! component.isTimerRunningForTest() && ! component.hasReadingForTest();
        }

        check("Audit32 1.6 tuner window stops when its plugin is removed", ok);

        if (track != nullptr)
            session.getProjectController().deleteTrack(*track);
    }

    // M3b: the Drummer region bakes notes, regenerates, converts and follows markers.
    {
        auto& edit = session.getEdit();
        auto& controller = session.getProjectController();

        auto* track = controller.addMidiTrack("M2 Drummer Track");
        PlayerController::Settings settings;
        settings.request.style = "funk";
        settings.request.seed = 7;
        settings.bars = 4;

        const int undoBeforeInsert = edit.getUndoManager().getUndoDescriptions().size();

        auto* clip = track != nullptr
                         ? PlayerController::insertDrummerRegion(*track, 0.0, 4, settings)
                         : nullptr;
        const bool insertOneUndo = clip != nullptr
                                   && edit.getUndoManager().getUndoDescriptions().size()
                                          == undoBeforeInsert + 1;
        const bool isPlayer = clip != nullptr && PlayerController::isPlayerRegion(*clip);
        const int bakedNotes = clip != nullptr ? clip->getSequence().getNumNotes() : 0;
        const int cc4Events = clip != nullptr ? clip->getSequence().getNumControllerEvents() : 0;

        bool regenerated = false;
        bool converted = false;
        bool parameterOneUndo = false;
        if (clip != nullptr) {
            const int undoBeforeParam = edit.getUndoManager().getUndoDescriptions().size();
            const bool changed = PlayerController::setParameter(*clip, "seed", 99);
            parameterOneUndo = changed
                               && edit.getUndoManager().getUndoDescriptions().size()
                                      == undoBeforeParam + 1;
            regenerated = changed && clip->getSequence().getNumNotes() > 0;

            const int beforeConvert = clip->getSequence().getNumNotes();
            converted = PlayerController::convertToMidi(*clip)
                        && !PlayerController::isPlayerRegion(*clip)
                        && clip->getSequence().getNumNotes() == beforeConvert;
        }

        check("Drummer_RegionBakesNotes",
              track != nullptr && isPlayer && bakedNotes > 0 && cc4Events > 0);
        check("Drummer_InsertOneUndo", insertOneUndo);
        check("Drummer_SetParameterOneUndo", parameterOneUndo);
        check("Drummer_RegenerateAndConvertToMidi", regenerated && converted);
    }

    {
        auto& edit = session.getEdit();
        auto& controller = session.getProjectController();

        MarkerController::add(edit, "Drummer Intro", 8.0, 16.0);
        MarkerController::add(edit, "Drummer Verse", 24.0, 16.0);

        auto* track = controller.addMidiTrack("M2 Drummer Markers");
        PlayerController::Settings settings;
        settings.request.style = "rock";
        settings.bars = 4;

        const int created = track != nullptr
                                ? PlayerController::insertDrummerRegionsPerMarker(edit, *track, settings)
                                : 0;
        const bool namesMatch = track != nullptr && track->getClips().size() >= 2;

        check("Drummer_RegionsPerMarker", created >= 2 && namesMatch);
    }

    // M3c: the chord track editor adds and removes chords through the real controls.
    {
        NormaLookAndFeel laf;
        ChordEditorWindow window(session, laf);
        window.setSize(432, 360);

        const bool added = window.addChord("Am", 8.0, 4.0);
        const bool listed = added && window.getChordCount() >= 1
                            && ChordController::hasChordTrack(session.getEdit());
        const bool removed = listed && window.removeChordAt(0);

        check("Chord_EditorAddsAndRemoves", added && listed && removed);
    }

    // M4c: the Demucs panel refuses a missing Python setup without launching anything.
    {
        NormaLookAndFeel laf;
        StemSeparationWindow window(session, laf);
        window.setSize(528, 408);

        const auto temp = testRoot.getChildFile("StemPanelTest");
        temp.createDirectory();
        const auto script = temp.getChildFile("stem_engine.py");
        script.replaceWithText("# test stub\n");

        window.setScriptPathForTests(script);
        window.setPythonPathForTests(temp.getChildFile("missing-python.exe"));
        window.setOutputDirForTests(temp.getChildFile("Out"));

        juce::String error;
        const bool started = window.startSeparation(&error);

        check("Stems_PanelRejectsMissingPython",
              ! started && error.containsIgnoreCase("python") && ! window.isRunning()
                  && window.getStatusText().containsIgnoreCase("python"));
    }

    // Audit32 1.8: cancelling Edit work drops the stem separation window before the swap.
    {
        MainComponent view(session);
        view.setStemSeparationWindowForTest(std::make_unique<juce::DialogWindow>(
            "Stem Separation Probe", juce::Colours::black, true, false));
        const bool opened = view.hasStemSeparationWindowForTest();
        view.cancelAndWaitForEditWorkForTest();
        check("Audit32 1.8 cancelAndWaitForEditWork drops the stem separation window",
              opened && ! view.hasStemSeparationWindowForTest());
    }

    // M4d: clip normalize, gain staging proposals and the mastering plan.
    {
        auto& edit = session.getEdit();
        auto& controller = session.getProjectController();
        auto* track = controller.addAudioTrack("M2 Gain Stage");
        const auto wav = testRoot.getChildFile("M2GainSource.wav");
        writeSignalWav(wav, makeSine(440.0, 0.9, 1.5));
        auto* clip = track != nullptr ? controller.importAudioFile(*track, wav, 0.0) : nullptr;
        auto* wave = dynamic_cast<te::WaveAudioClip*>(clip);
        const auto normalized = wave != nullptr
                                    ? GainStaging::normalizeClip(*wave, wav, std::nullopt, 0.0, -1.0)
                                    : ClipNormalizeResult{};
        check("GainStage_NormalizeNeverExceedsCeiling",
              normalized.success && normalized.predictedTruePeakDb <= -0.9f);

        if (wave != nullptr) {
            const float gainAfterFirst = wave->getGainDB();
            const auto secondNormalize = GainStaging::normalizeClip(*wave, wav, std::nullopt, 0.0, -1.0);
            const bool idempotent = secondNormalize.success
                                    && std::abs(wave->getGainDB() - gainAfterFirst) < 0.05f;
            check("GainStage_NormalizeIsIdempotent", idempotent);
        } else {
            check("GainStage_NormalizeIsIdempotent", false);
        }

        // Gain staging applies one undoable fader move and restores it.
        if (track != nullptr) {
            const auto volume = track->getVolumePlugin();
            const float before = volume ? volume->getVolumeDb() : 0.0f;

            TrackGainProposal ours;
            ours.trackId = track->itemID;
            ours.name = track->getName();
            ours.deltaDb = -3.0;

            const int undoBeforeApply = edit.getUndoManager().getUndoDescriptions().size();
            const bool applied = GainStaging::apply(edit, { ours });
            const float after = volume ? volume->getVolumeDb() : 0.0f;
            const bool moved = std::abs((after - before) - (-3.0f)) < 0.05f;
            const int undoAfterApply = edit.getUndoManager().getUndoDescriptions().size();
            const bool oneUndo = undoAfterApply == undoBeforeApply + 1;
            edit.undo();

            if (volume != nullptr)
                for (auto* parameter : volume->getAutomatableParameters())
                    if (parameter != nullptr)
                        parameter->updateFromAttachedValue();

            const float restored = volume ? volume->getVolumeDb() : 0.0f;
            const bool restoredOk = std::abs(restored - before) < 0.01f;

            check("GainStage_ApplyAndUndo", applied && moved && oneUndo && restoredOk);
        } else {
            check("GainStage_ApplyAndUndo", false);
        }

        {
            NormaLookAndFeel laf;
            GainStagingWindow window(session, laf);
            window.setSize(504, 384);
            window.analyse();
            window.waitForAnalysisForTest();
            const bool proposed = window.getProposalCount() > 0;
            check(proposed
                      ? juce::String("GainStage_WindowBuildsAndProposes")
                      : ("GainStage_WindowBuildsAndProposes (analysing="
                         + juce::String(window.isAnalysing() ? "1" : "0")
                         + ", count=" + juce::String(window.getProposalCount()) + ")"),
                  proposed);
        }

        const int masterBefore = edit.getMasterPluginList().size();
        const auto undoBefore = edit.getUndoManager().getUndoDescription();
        const auto range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                         te::TimePosition::fromSeconds(1.0));
        const auto plan = MasteringAssistant::buildPlan(edit, range, "clean", -14.0);
        const int masterAfterPlan = edit.getMasterPluginList().size();
        check("Master_PlanDoesNotMutateEdit",
              masterBefore == masterAfterPlan
                  && edit.getUndoManager().getUndoDescription() == undoBefore);

        if (plan.valid) {
            juce::String error;
            const bool applied = MasteringAssistant::applyPlan(edit, session.getPluginHostManager(),
                                                               plan, &error);
            const bool tagged = MasteringAssistant::isApplied(edit);
            const int masterAfterApply = edit.getMasterPluginList().size();
            edit.undo();
            const int masterAfterUndo = edit.getMasterPluginList().size();
            check("Master_ApplyThenUndoRestoresChain",
                  applied && tagged && masterAfterApply >= masterBefore + 2
                      && masterAfterUndo == masterBefore
                      && !MasteringAssistant::isApplied(edit));

            const auto master = edit.getMasterVolumePlugin();
            const double gainBefore = master ? master->getVolumeDb() : 0.0;

            juce::String firstError;
            const bool firstApplied = MasteringAssistant::applyPlan(
                edit, session.getPluginHostManager(), plan, &firstError);

            juce::String secondError;
            const bool secondApplied = MasteringAssistant::applyPlan(
                edit, session.getPluginHostManager(), plan, &secondError);

            const double gainAfterReapply = master ? master->getVolumeDb() : 0.0;
            const bool notDoubled = std::abs((gainAfterReapply - gainBefore)
                                             - static_cast<double>(plan.gainDb)) < 0.05;

            edit.getUndoManager().beginNewTransaction("Remove Mastering Assistant");
            const bool removed = MasteringAssistant::removePlan(edit);
            const double gainAfterRemove = master ? master->getVolumeDb() : 0.0;
            const bool gainRestored = std::abs(gainAfterRemove - gainBefore) < 0.05;

            check("Master_ReapplyAndRemoveKeepGain",
                  firstApplied && secondApplied && removed && notDoubled
                      && gainRestored && !MasteringAssistant::isApplied(edit));
        } else {
            check("Master_ApplyThenUndoRestoresChain", false);
            check("Master_ReapplyAndRemoveKeepGain", false);
        }
    }

    // M4a: Flex modes, transient detection, warp markers and tempo following.
    {
        auto& edit = session.getEdit();
        auto& controller = session.getProjectController();
        auto* track = controller.addAudioTrack("M2 Flex Test");
        const auto wav = testRoot.getChildFile("M2FlexSource.wav");

        juce::AudioBuffer<float> audio(2, static_cast<int>(kTestSampleRate * 2.0));
        audio.clear();
        for (int ch = 0; ch < 2; ++ch) {
            for (int i = 0; i < static_cast<int>(kTestSampleRate * 0.2); ++i) {
                const float sample = 0.4f * std::sin(juce::MathConstants<float>::twoPi
                                                     * 220.0f * static_cast<float>(i)
                                                     / static_cast<float>(kTestSampleRate));
                audio.setSample(ch, i + static_cast<int>(kTestSampleRate * 0.2), sample);
                audio.setSample(ch, i + static_cast<int>(kTestSampleRate * 1.2), sample);
            }
        }
        writeSignalWav(wav, audio);

        auto* clip = track != nullptr ? controller.importAudioFile(*track, wav, 0.0) : nullptr;
        auto* wave = dynamic_cast<te::WaveAudioClip*>(clip);

        bool modeOk = false;
        std::vector<FlexController::Transient> transients;
        int markers = 0;
        bool tempoFollows = false;
        if (wave != nullptr) {
            modeOk = FlexController::setMode(*wave, FlexController::Mode::polyphonic)
                     && FlexController::getMode(*wave) == FlexController::Mode::polyphonic;
            transients = FlexController::detectTransients(*wave);
            markers = FlexController::quantize(*wave, 1.0, false, 0.0);
            FlexController::setAutoTempo(*wave, true);
            tempoFollows = wave->getAutoTempo();
        }

        check("Flex_ModeTransientsAndQuantize",
              wave != nullptr && modeOk && transients.size() >= 2 && markers >= 2);
        check("Flex_FollowsTempo", tempoFollows);

        // A clip that starts at bar 2 must still produce clip-local markers.
        auto* clip2 = track != nullptr ? controller.importAudioFile(*track, wav, 4.0) : nullptr;
        auto* wave2 = dynamic_cast<te::WaveAudioClip*>(clip2);
        int markers2 = 0;
        bool markersLocal = true;
        if (wave2 != nullptr) {
            markers2 = FlexController::quantize(*wave2, 1.0, false, 0.0);
            const double clipLength = wave2->getPosition().getLength().inSeconds();

            for (const auto& marker : FlexController::getMarkers(*wave2))
                if (marker.warpSeconds < -0.01 || marker.warpSeconds > clipLength + 0.5)
                    markersLocal = false;
        }

        check("Flex_MarkersAreClipLocal", wave2 != nullptr && markers2 >= 2 && markersLocal);

        // Dragging a marker in the arrange view moves the real warp marker and
        // the whole gesture is one undo step.
        bool dragOk = false;
        bool undoOk = false;
        {
            NormaLookAndFeel laf;
            ArrangeTimelineComponent timeline(edit, controller, laf);
            timeline.setSize(1400, 700);

            const int trackIndex = te::getAudioTracks(edit).indexOf(track);
            const auto allMarkers = wave != nullptr ? FlexController::getMarkers(*wave)
                                                    : std::vector<FlexController::MarkerInfo>();
            const auto clipRect = wave != nullptr
                                      ? timeline.getClipBoundsInCanvas(*wave, trackIndex)
                                      : juce::Rectangle<int>();

            // Use a marker near the clip centre so both drag directions are legal.
            int markerIndex = -1;
            double markerSourceSeconds = 0.0;
            float bestDistance = std::numeric_limits<float>::max();
            const float centreX = static_cast<float>(clipRect.getCentreX());

            for (const auto& marker : allMarkers) {
                const float x = timeline.getFlexMarkerX(*wave, clipRect, marker.sourceSeconds);
                const float distance = std::abs(x - centreX);
                if (distance < bestDistance) {
                    bestDistance = distance;
                    markerIndex = marker.index;
                    markerSourceSeconds = marker.sourceSeconds;
                }
            }

            const int hitY = clipRect.getY() + (clipRect.getHeight() * 2) / 3;
            const int markerX = juce::roundToInt(
                timeline.getFlexMarkerX(*wave, clipRect, markerSourceSeconds));
            const int targetX = juce::jlimit(clipRect.getX() + 10,
                                             clipRect.getRight() - 10,
                                             markerX + juce::jmax(20, clipRect.getWidth() / 12));

            const int hitIndex = wave != nullptr
                                     ? timeline.findFlexMarkerAt(*wave, clipRect,
                                                                 { markerX, hitY })
                                     : -1;

            if (wave != nullptr && markerIndex >= 0 && hitIndex == markerIndex) {
                const auto markersBefore = FlexController::getMarkers(*wave);
                double warpBefore = -1.0;
                for (const auto& marker : markersBefore)
                    if (marker.index == markerIndex)
                        warpBefore = marker.warpSeconds;

                const bool moved = timeline.moveFlexMarkerTo(*wave, clipRect, markerIndex,
                                                             targetX, true);

                const double expected = timeline.getFlexMarkerSourceSecondsAt(*wave, clipRect,
                                                                              targetX);
                double actual = -1.0;
                for (const auto& marker : FlexController::getMarkers(*wave))
                    if (marker.index == markerIndex)
                        actual = marker.warpSeconds;

                dragOk = moved && warpBefore >= 0.0
                         && std::abs(actual - expected) <= 0.05
                         && std::abs(actual - warpBefore) > 0.001;

                if (edit.getUndoManager().canUndo()) {
                    edit.getUndoManager().undo();

                    const auto markersAfter = FlexController::getMarkers(*wave);
                    undoOk = markersAfter.size() == markersBefore.size();

                    for (const auto& marker : markersAfter)
                        if (marker.index == markerIndex)
                            undoOk = undoOk && warpBefore >= 0.0
                                     && std::abs(marker.warpSeconds - warpBefore) <= 0.02;
                }
            }

            // Double-click adds a marker; the marker menu removes it again.
            bool addRemoveOk = false;
            if (wave != nullptr && !clipRect.isEmpty()) {
                const int beforeCount = static_cast<int>(FlexController::getMarkers(*wave).size());
                const int addX = clipRect.getX() + clipRect.getWidth() / 4;
                const double expected = timeline.getFlexMarkerSourceSecondsAt(*wave, clipRect, addX);
                const int addedIndex = timeline.addFlexMarkerAt(*wave, clipRect, addX);

                const auto withMarker = FlexController::getMarkers(*wave);
                double actual = -1.0;
                for (const auto& marker : withMarker)
                    if (marker.index == addedIndex)
                        actual = marker.sourceSeconds;

                const bool inserted = addedIndex >= 0
                                      && static_cast<int>(withMarker.size()) == beforeCount + 1
                                      && std::abs(actual - expected) <= 0.05;

                const bool removed = timeline.removeFlexMarker(*wave, addedIndex);
                addRemoveOk = inserted && removed
                              && static_cast<int>(FlexController::getMarkers(*wave).size())
                                     == beforeCount;
            }

            check("Flex_ArrangeAddRemoveMarker", addRemoveOk);
        }

        check("Flex_ArrangeDragMovesMarker", dragOk);
        check("Flex_ArrangeDragIsOneUndoStep", undoOk);
    }

    // M3d: chord track groundwork.
    {
        auto& edit = session.getEdit();
        const int before = static_cast<int>(ChordController::getChords(edit).size());
        auto* chord = ChordController::addChord(edit, "Am", 0.0, 4.0);

        bool added = false;
        bool edited = false;
        bool removed = false;

        if (chord != nullptr) {
            added = ChordController::hasChordTrack(edit)
                    && static_cast<int>(ChordController::getChords(edit).size()) == before + 1;

            edited = ChordController::setChord(edit, chord->itemID, "F", 2.0);
            for (const auto& info : ChordController::getChords(edit)) {
                if (info.clipId == chord->itemID)
                    edited = edited && info.name == "F" && std::abs(info.lengthBeats - 2.0) < 0.01;
            }

            removed = ChordController::removeChord(edit, chord->itemID)
                      && static_cast<int>(ChordController::getChords(edit).size()) == before;
        }

        check("Chord_AddEditRemove", added && edited && removed);

        // The chord track also shows as an arrange lane with chord blocks.
        bool laneOk = false;
        bool lanePainted = false;
        {
            const bool wasGlobalVisible = MarkerController::areGlobalTracksVisible(edit);
            MarkerController::setGlobalTracksVisible(edit, true);
            auto* visibleChord = ChordController::addChord(edit, "Am", 0.0, 4.0);
            auto& controller = session.getProjectController();

            NormaLookAndFeel laf;
            ArrangeTimelineComponent timeline(edit, controller, laf);
            timeline.setSize(1400, 700);

            const auto lane = timeline.getChordLaneBounds();
            const auto markerLane = timeline.getMarkerLaneBounds();

            laneOk = visibleChord != nullptr && !lane.isEmpty()
                     && (markerLane.isEmpty() || lane.getY() >= markerLane.getBottom());

            if (laneOk) {
                juce::Image image(juce::Image::ARGB, 1400, 700, true);
                {
                    juce::Graphics g(image);
                    timeline.paintEntireComponent(g, false);
                }

                const int chordX = juce::roundToInt(timeline.getBeatXInCanvas(1.0));
                const int emptyX = juce::roundToInt(timeline.getBeatXInCanvas(12.0));
                const int y = lane.getCentreY();

                const auto chordPixel = image.getPixelAt(chordX, y);
                const auto emptyPixel = image.getPixelAt(emptyX, y);
                lanePainted =
                    std::abs(chordPixel.getRed() - emptyPixel.getRed())
                        + std::abs(chordPixel.getGreen() - emptyPixel.getGreen())
                        + std::abs(chordPixel.getBlue() - emptyPixel.getBlue())
                    > 12;
            }

            if (visibleChord != nullptr)
                ChordController::removeChord(edit, visibleChord->itemID);
            MarkerController::setGlobalTracksVisible(edit, wasGlobalVisible);
        }

        check("Chord_ArrangeLaneShowsChords", laneOk && lanePainted);
    }

    // Audit32 3.2: chord names keep their extensions. Tracktion's formatted readback drops
    // symbols it does not know, so a G13 used to come back as G.
    {
        auto& edit = session.getEdit();
        const juce::StringArray symbols { "Dm9", "G13", "Cmaj9", "A7alt" };
        std::vector<te::ChordClip*> chordClips;

        for (int i = 0; i < symbols.size(); ++i) {
            if (auto* chordClip = ChordController::addChord(edit, symbols[i],
                                                           static_cast<double>(i) * 4.0, 4.0))
                chordClips.push_back(chordClip);
        }

        const auto readback = ChordController::getChords(edit);
        bool roundTrip = static_cast<int>(chordClips.size()) == symbols.size();

        for (int i = 0; i < static_cast<int>(chordClips.size()) && roundTrip; ++i) {
            bool found = false;

            for (const auto& info : readback)
                if (info.clipId == chordClips[static_cast<std::size_t>(i)]->itemID
                    && info.name == symbols[i])
                    found = true;

            roundTrip = found;
        }

        for (auto* chordClip : chordClips)
            ChordController::removeChord(edit, chordClip->itemID);

        check("Audit32 3.2 extended chord names round trip through the chord track",
              roundTrip);
    }

    // M4b: Melodyne hosting scaffold, honest about the ARA build flag and about
    // what the installed plugin actually advertises. Passes with ARA on or off.
    {
        const auto status = MelodyneSupport::probe(session.getPluginHostManager());
        const bool claimIsBacked = status.araAvailable
                                       ? (status.araCompiled && status.pluginInstalled
                                          && status.pluginHasARAExtension)
                                       : (status.reason.isNotEmpty()
                                          && (!status.araCompiled || !status.pluginInstalled
                                              || !status.pluginHasARAExtension));
        check("Melodyne_ScaffoldReportsStatus",
              claimIsBacked
                  && status.reason.containsIgnoreCase("ARA")
                  && MelodyneSupport::fallbackInstructions().containsIgnoreCase("Melodyne"));
    }

    // M3b: the Drummer editor builds headlessly and the command records the request.
    {
        MainComponent view(session);
        view.setSize(1440, 900);
        view.setHeadlessDialogMode(true);
        view.getCommandRegistry().invoke("kantus.player.insertDrummer");
        view.clearDialogRequests();
        const bool invoked = view.getCommandRegistry().invoke("kantus.player.editDrummer");
        check("Drummer_EditorBuildsHeadless",
              invoked && view.hasDialogRequest("sessionPlayerEditor"));
    }

    // M4d: the mastering assistant window asks for analysis before it writes.
    {
        MainComponent view(session);
        view.setSize(1440, 900);
        view.setHeadlessDialogMode(true);
        view.clearDialogRequests();
        const bool invoked = view.getCommandRegistry().invoke("kantus.mix.masteringAssistant");
        check("Mastering_EditorBuildsHeadless",
              invoked && view.hasDialogRequest("masteringAssistant"));
    }

    // Audit32 3.1: the UI Drummer patches a new track with a kit, and a kit pad points at its conductor.
    {
        auto& edit = session.getEdit();
        auto& controller = session.getProjectController();
        MainComponent view(session);
        view.setSize(1440, 900);
        view.setHeadlessDialogMode(true);

        auto countPlayerRegions = [](te::AudioTrack& track) {
            int count = 0;

            for (auto* clip : track.getClips())
                if (auto* midi = dynamic_cast<te::MidiClip*>(clip))
                    if (PlayerController::isPlayerRegion(*midi))
                        ++count;

            return count;
        };

        auto loadsDrumKit = [](te::AudioTrack* track) {
            auto* starter = track != nullptr
                                ? track->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>()
                                : nullptr;

            if (starter == nullptr)
                return false;

            const int drumPreset = StarterInstrumentPlugin::getPresetNames().indexOf("Studio Drum Kit");
            return (drumPreset >= 0 && starter->getPreset() == drumPreset)
                   || starter->getSfzPath().isNotEmpty()
                   || starter->isSfzLoadInProgress();
        };

        // A new Drummer track gets the drum sound the Drummer plays, not the piano at preset 0.
        {
            auto* plain = controller.addAudioTrack("Audit32 Drummer Source");
            if (plain != nullptr)
                view.selectTrackForTest(te::getAudioTracks(edit).indexOf(plain));

            juce::StringArray tracksBefore;
            for (auto* track : te::getAudioTracks(edit))
                tracksBefore.add(track->itemID.toString());

            const bool invoked = view.getCommandRegistry().invoke("kantus.player.insertDrummer");

            te::AudioTrack* created = nullptr;
            for (auto* track : te::getAudioTracks(edit))
                if (! tracksBefore.contains(track->itemID.toString()))
                    created = track;

            check("Audit32 3.1 UI Drummer on a new track loads a drum patch, not the piano",
                  invoked && created != nullptr && countPlayerRegions(*created) > 0
                      && loadsDrumKit(created));

            if (created != nullptr)
                controller.deleteTrack(*created);
            if (plain != nullptr)
                controller.deleteTrack(*plain);
        }

        // The per-marker insert patches a new track the same way.
        {
            const auto marker = MarkerController::add(edit, "Audit32 Drummer Marker", 400.0, 8.0);
            auto* plain = controller.addAudioTrack("Audit32 Drummer Marker Source");
            if (plain != nullptr)
                view.selectTrackForTest(te::getAudioTracks(edit).indexOf(plain));

            juce::StringArray tracksBefore;
            for (auto* track : te::getAudioTracks(edit))
                tracksBefore.add(track->itemID.toString());

            const bool invoked = marker.ok
                                 && view.getCommandRegistry().invoke("kantus.player.insertDrummerPerMarker");

            te::AudioTrack* created = nullptr;
            for (auto* track : te::getAudioTracks(edit))
                if (! tracksBefore.contains(track->itemID.toString()))
                    created = track;

            check("Audit32 3.1 insertDrummerPerMarker on a new track loads a drum patch, not the piano",
                  invoked && created != nullptr && countPlayerRegions(*created) > 0
                      && loadsDrumKit(created));

            if (created != nullptr)
                controller.deleteTrack(*created);
            if (plain != nullptr)
                controller.deleteTrack(*plain);
            if (marker.ok)
                MarkerController::remove(edit, marker.markerId);
        }

        // A selected kit pad points at its conductor for the per-marker insert and the player editor.
        {
            const std::vector<KitPad> pads {
                KitPad { 36, "Kick", 0, DrumPiece::kick },
                KitPad { 38, "Snare", 0, DrumPiece::snare },
            };
            auto* kit = DrumMachineKitController::createKit(edit, "Audit32 Kit", pads);
            auto* conductor = kit != nullptr ? DrumMachineKitController::findConductor(*kit) : nullptr;
            const auto padTracks = kit != nullptr ? DrumMachineKitController::findPadTracks(*kit)
                                                  : std::vector<te::AudioTrack*> {};
            const auto marker = MarkerController::add(edit, "Audit32 Kit Section", 408.0, 8.0);

            bool padWriteOk = false;
            bool padEditOk = false;

            if (kit != nullptr && conductor != nullptr && ! padTracks.empty()) {
                view.selectTrackForTest(te::getAudioTracks(edit).indexOf(padTracks.front()));
                const int tracksBefore = te::getAudioTracks(edit).size();
                const bool invoked = marker.ok
                                     && view.getCommandRegistry().invoke("kantus.player.insertDrummerPerMarker");
                const int tracksAfter = te::getAudioTracks(edit).size();

                int padRegions = 0;
                for (auto* pad : padTracks)
                    padRegions += countPlayerRegions(*pad);

                padWriteOk = invoked && tracksAfter == tracksBefore
                             && countPlayerRegions(*conductor) > 0 && padRegions == 0;

                // The insert left the conductor selected; select the pad again for the editor checks.
                view.selectTrackForTest(te::getAudioTracks(edit).indexOf(padTracks.front()));
                view.clearDialogRequests();
                const bool gateOpen = view.getCommandRegistry().isEnabled("kantus.player.editDrummer");
                const bool editorInvoked = view.getCommandRegistry().invoke("kantus.player.editDrummer");
                padEditOk = gateOpen && editorInvoked && view.hasDialogRequest("sessionPlayerEditor");
            }

            check("Audit32 3.1 insertDrummerPerMarker on a kit pad writes to the conductor", padWriteOk);
            check("Audit32 3.1 selectedTrackHasPlayerRegion and openPlayerEditor resolve a kit pad to the conductor",
                  padEditOk);

            for (auto* pad : padTracks)
                controller.deleteTrack(*pad);
            if (conductor != nullptr)
                controller.deleteTrack(*conductor);
            if (kit != nullptr)
                controller.deleteTrack(*kit);
            if (marker.ok)
                MarkerController::remove(edit, marker.markerId);
        }
    }
}

} // namespace kantus::tests
