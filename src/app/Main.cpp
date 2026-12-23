#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/SoundFontLoader.h"
#include "engine/Profiling.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/TempoGrid.h"
#include "app/CommandLineMain.h"
#include "app/McpServerMain.h"
#include "app/PerfBench.h"
#include "app/Vst3ScanWorkerMain.h"
#include "engine/AudioAnalysis.h"
#include "engine/AppPaths.h"
#include "engine/AudioSession.h"
#include "engine/ExitGuard.h"
#include "engine/KomitesEngineClient.h"
#include "engine/KomitesEngineService.h"
#include "engine/CapabilityExporter.h"
#include "engine/LoopbackServer.h"
#include "engine/MelodyneSupport.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#if KANTUS_BUILD_TESTS
#include "tests/TempoSelfTests.h"
#include "tests/SessionSafetySelfTests.h"
#include "tests/CommandWiringSelfTests.h"
#include "tests/CycleTakeSelfTests.h"
#include "tests/RecordArrangeSelfTests.h"
#include "tests/RegionSelfTests.h"
#include "tests/StudioPolishSelfTests.h"
#include "tests/StudioDspSelfTests.h"
#include "tests/Phase2UiSelfTests.h"
#include "tests/ComposerSelfTests.h"
#include "tests/Pass1DefectSelfTests.h"
#include "tests/ControlBarSelfTests.h"
#include "tests/M2SelfTests.h"
#include "tests/MidiExportSelfTests.h"
#include "tests/P4ArrangeSelfTests.h"
#include "tests/P4ComposerSelfTests.h"
#include "tests/P4DockSelfTests.h"
#include "tests/NightDataSelfTests.h"
#include "tests/NightExportSelfTests.h"
#include "tests/NightCommandsSelfTests.h"
#include "tests/NightEngineSelfTests.h"
#include "tests/NightPlayerSelfTests.h"
#include "tests/NightSessionSelfTests.h"
#include "tests/NightDspSelfTests.h"
#include "tests/NightShellSelfTests.h"
#include "tests/NightEditorsSelfTests.h"
#include "tests/NightMixerSelfTests.h"
#include "tests/NightDialogsSelfTests.h"
#include "tests/NightArrangeSelfTests.h"
#include "tests/NightComposeSelfTests.h"
#include "tests/NightA2mSelfTests.h"
#include "tests/NightComposerSelfTests.h"
#include "tests/NightAnalysisSelfTests.h"
#include "tests/P4MixerSelfTests.h"
#include "tests/P4PluginSelfTests.h"
#include "tests/RetireLoadSelfTests.h"
#include "tests/EssentialsSelfTests.h"
#include "tests/LibrarySelfTests.h"
#include "tests/QuickSamplerSelfTests.h"
#include "tests/CommandServiceSelfTests.h"
#include "tests/PerfDspSelfTests.h"
#include "tests/RenderHashSelfTests.h"
#include "tests/PerfUiSelfTests.h"
#include "tests/AirwindowsCatalogSelfTests.h"
#include "tests/ContentHealthSelfTests.h"
#include "tests/ContentLayoutSelfTests.h"
#include "tests/HostingSelfTests.h"
#include "tests/FreezeSelfTests.h"
#include "tests/ChordIdSelfTests.h"
#include "tests/WorkflowSelfTests.h"
#include "tests/SmartControlsSelfTests.h"
#include "tests/Phase2SelfTests.h"
#include "tests/Phase3SelfTests.h"
#include "tests/Phase4SelfTests.h"
#include "tests/Phase5SelfTests.h"
#include "tests/Phase6SelfTests.h"
#include "tests/Phase65SelfTests.h"
#include "tests/RtSafetySelfTests.h"
#include "tests/AuditFixSelfTests.h"
#include "tests/AuditLoopbackSelfTests.h"
#include "tests/AuditTempoSelfTests.h"
#include "tests/AuditBatchSelfTests.h"
#include "tests/AuditRenderSelfTests.h"
#include "tests/AuditAgentSelfTests.h"
#include "tests/AuditMusicSelfTests.h"
#include "tests/AuditPunchSelfTests.h"
#include "tests/StudioBasicsSelfTests.h"
#include "tests/AudioToMidiNotesSelfTests.h"
#include "tests/UxArrangeSelfTests.h"
#include "tests/ArrangementSelfTests.h"
#include "tests/AurisSelfTests.h"
#include "tests/RehearsalSelfTests.h"
#include "tests/SketchSelfTests.h"
#include "tests/LiveProtocolSelfTests.h"
#include "tests/LiveTimingSelfTests.h"
#include "tests/LiveCaptureSelfTests.h"
#include "tests/LiveConvertSelfTests.h"
#include "tests/LiveJamSelfTests.h"
#include "tests/LiveImitateSelfTests.h"
#include "tests/LastTakeSelfTests.h"
#include "tests/LiveWriteSelfTests.h"
#include "tests/LiveServiceSelfTests.h"
#include "tests/LiveUiSelfTests.h"
#include "tests/FirstStepsSelfTests.h"
#include "tests/LeadInSelfTests.h"
#include "tests/RecordOverSelfTests.h"
#include "tests/RoundTripSelfTests.h"
#include "tests/PlainRequestSelfTests.h"
#include "tests/StepGridSelfTests.h"
#include "tests/LiveUiJamSelfTests.h"
#include "tests/LiveUiMainSelfTests.h"
#include "tests/LiveUiArrangeSelfTests.h"
#include "tests/LiveGpuCheck.h"
#include "tests/DspContractSelfTests.h"
#include "tests/PatchRulesSelfTests.h"
#endif
#include "engine/AudioToMidiBenchmark.h"
#include "engine/UndoScope.h"
#if KANTUS_BUILD_TESTS
#include "tests/AuditBatchFSelfTests.h"
#include "tests/Walkthrough.h"
#include "tests/AuditLowSelfTests.h"
#include "tests/DmdSpikeSelfTests.h"
#include "tests/McpSelfTests.h"
#include "tests/StemSelfTests.h"
#include "tests/ScannerSelfTests.h"
#include "tests/UiSelfTests.h"
#include "tests/UxSelfTests.h"
#include "tests/W0SelfTests.h"
#include "tests/PluginDetachSelfTests.h"
#include "tests/CraftCheckSelfTests.h"
#include "tests/UxAuditArrangeSelfTests.h"
#include "tests/UxAuditMainSelfTests.h"
#include "tests/UxAuditEditorsSelfTests.h"
#include "tests/UxAuditMixerSelfTests.h"
#include "tests/AskLineSelfTests.h"
#include "tests/SpokenRequestSelfTests.h"
#include "tests/NextStepsSelfTests.h"
#include "tests/PartFitSelfTests.h"
#include "tests/SoundListSelfTests.h"
#include "tests/BigSongSelfTests.h"
#include "tests/SaidAndHeardSelfTests.h"
#include "tests/AurisWorkSelfTests.h"
#include "tests/UxAuditDialogsSelfTests.h"
#include "tests/UxAuditPluginsSelfTests.h"
#include "tests/UxAuditModulesSelfTests.h"
#include "tests/UxAuditShellSelfTests.h"
#include "tests/UxAuditAutomationLaneSelfTests.h"
#include "tests/UxAuditAppearanceSelfTests.h"
#include "tests/UxAuditSafetySelfTests.h"
#include "tests/UxAuditLabelsArrangeSelfTests.h"
#include "tests/UxAuditLabelsMainSelfTests.h"
#include "tests/UxAuditLabelsMixerSelfTests.h"
#include "tests/UxAuditParityPianoSelfTests.h"
#include "tests/UxAuditParityListSelfTests.h"
#include "tests/UxAuditParityArrangeSelfTests.h"
#include "tests/UxAuditParityMainSelfTests.h"
#include "tests/UxAuditCraftLafSelfTests.h"
#include "tests/UxAuditCraftArrangeSelfTests.h"
#include "tests/UxAuditCraftMainSelfTests.h"
#include "tests/UxAuditCraftStripsSelfTests.h"
#endif
#include "ui/AppearanceSettings.h"
#include "ui/FrameProbe.h"
#include "ui/StemSeparationWindow.h"
#include "ui/WindowChrome.h"
#include "ui/craft/CraftCheck.h"
#if KANTUS_BUILD_TESTS
#include "tests/SoundFontSelfTests.h"
#include "tests/CommandMonkey.h"
#include "tests/DamagedFilesSelfTests.h"
#include "tests/MidiSongImportSelfTests.h"
#include "tests/InstrumentSoundSelfTests.h"
#include "tests/CapabilityDriftSelfTests.h"
#include "tests/AudioToMidiSelfTests.h"
#endif
#include "ui/MainComponent.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <array>
#include <cstdio>
#include <cstring>
#include <thread>
#include <vector>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
 #include <dwmapi.h>
#endif

namespace {

namespace te = tracktion;

void writeConsoleLine(const juce::String& text)
{
#if JUCE_WINDOWS
    const juce::String line = text + "\n";
    const auto utf8 = line.toUTF8();
    const DWORD len = static_cast<DWORD>(std::strlen(utf8.getAddress()));

    HANDLE hOut = GetStdHandle(STD_OUTPUT_HANDLE);
    if (hOut == INVALID_HANDLE_VALUE || hOut == nullptr || GetFileType(hOut) == FILE_TYPE_UNKNOWN) {
        if (AttachConsole(ATTACH_PARENT_PROCESS)) {
            hOut = CreateFileA("CONOUT$", GENERIC_WRITE, FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
            if (hOut != INVALID_HANDLE_VALUE) {
                DWORD written = 0;
                WriteFile(hOut, utf8.getAddress(), len, &written, nullptr);
                CloseHandle(hOut);
                return;
            }
        }
    } else {
        DWORD written = 0;
        WriteFile(hOut, utf8.getAddress(), len, &written, nullptr);
    }
#else
    std::fwrite(text.toRawUTF8(), 1, text.getNumBytesAsUTF8(), stdout);
    std::fputc('\n', stdout);
#endif
}

#if KANTUS_BUILD_TESTS
bool writeTestSineWav(const juce::File& file, float freqHz, double durationSec = 1.0)
{
    constexpr double kSampleRate = 48000.0;
    const int numSamples = static_cast<int>(kSampleRate * durationSec);
    juce::AudioBuffer<float> buf(2, numSamples);
    const double twoPi = juce::MathConstants<double>::twoPi;

    for (int i = 0; i < numSamples; ++i) {
        const float sample = 0.25f * static_cast<float>(std::sin(twoPi * static_cast<double>(freqHz) * static_cast<double>(i) / kSampleRate));
        buf.setSample(0, i, sample);
        buf.setSample(1, i, sample);
    }

    file.deleteFile();
    auto fileStream = file.createOutputStream();
    if (fileStream == nullptr || !fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    juce::WavAudioFormat wav;
    const auto writerOptions = juce::AudioFormatWriterOptions()
                                   .withSampleRate(kSampleRate)
                                   .withNumChannels(2)
                                   .withBitsPerSample(16);
    auto writer = wav.createWriterFor(stream, writerOptions);
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buf, 0, numSamples);
}

bool isBufferFinite(const juce::AudioBuffer<float>& buf) noexcept
{
    for (int ch = 0; ch < buf.getNumChannels(); ++ch) {
        const float* data = buf.getReadPointer(ch);
        for (int i = 0; i < buf.getNumSamples(); ++i) {
            if (!std::isfinite(data[i]))
                return false;
        }
    }
    return true;
}

bool isBufferExactSilence(const juce::AudioBuffer<float>& buf) noexcept
{
    for (int ch = 0; ch < buf.getNumChannels(); ++ch) {
        const float* data = buf.getReadPointer(ch);
        for (int i = 0; i < buf.getNumSamples(); ++i) {
            if (data[i] != 0.0f)
                return false;
        }
    }
    return true;
}
#endif

int runFlexProbe()
{
    writeConsoleLine("Kantus Flex Probe");
    writeConsoleLine("=================");

    te::Engine engine(kantus::AppPaths::createPropertyStorage("Kantus Flex Probe"), nullptr, nullptr);
    const auto modes = te::TimeStretcher::getPossibleModes(engine, true);
    writeConsoleLine("Available modes: " + juce::String(modes.size()));
    for (const auto& mode : modes)
        writeConsoleLine("  " + mode);

    const auto defaultName = te::TimeStretcher::getNameOfMode(te::TimeStretcher::defaultMode);
    writeConsoleLine("Default mode: " + defaultName);

    bool allRendered = true;
    for (const float ratio : { 0.75f, 1.25f }) {
        te::TimeStretcher stretcher;
        stretcher.initialise(48000.0, 256, 2, te::TimeStretcher::defaultMode, {}, false);
        if (!stretcher.isInitialised()) {
            writeConsoleLine("  ratio " + juce::String(ratio, 2) + ": backend unavailable");
            allRendered = false;
            continue;
        }

        stretcher.setSpeedAndPitch(ratio, 0.0f);
        std::array<float, 256> inLeft {};
        std::array<float, 256> inRight {};
        std::array<float, 256> outLeft {};
        std::array<float, 256> outRight {};
        float* inChannels[2] { inLeft.data(), inRight.data() };
        float* outChannels[2] { outLeft.data(), outRight.data() };

        double phase = 0.0;
        double energy = 0.0;
        for (int block = 0; block < 96; ++block) {
            for (int i = 0; i < 256; ++i) {
                const float value = 0.25f * static_cast<float>(
                    std::sin(juce::MathConstants<double>::twoPi * 440.0 * phase / 48000.0));
                inLeft[static_cast<std::size_t>(i)] = value;
                inRight[static_cast<std::size_t>(i)] = value;
                phase += 1.0;
            }

            stretcher.processData(inChannels, 256, outChannels);
            for (int i = 0; i < 256; ++i)
                energy += std::abs(outLeft[static_cast<std::size_t>(i)])
                          + std::abs(outRight[static_cast<std::size_t>(i)]);
        }

        const int latency = stretcher.getLatencySamples();
        const bool ok = energy > 1.0;
        if (!ok)
            allRendered = false;
        writeConsoleLine("  ratio " + juce::String(ratio, 2)
                         + ": latency " + juce::String(latency) + " samples, energy "
                         + juce::String(energy, 2) + (ok ? " (ok)" : " (silent)"));
    }

    writeConsoleLine(allRendered ? "Flex probe passed." : "Flex probe failed.");
    return allRendered ? 0 : 1;
}

juce::File resolveCliFile(const juce::String& path)
{
    return juce::File::getCurrentWorkingDirectory().getChildFile(path);
}

int runVst3ScanCommand()
{
    kantus::AudioSession session(false);
    auto& host = session.getPluginHostManager();

    std::atomic<bool> done { false };
    int found = 0;
    host.startAsyncScan([&done, &found](int count, bool complete) {
        found = count;
        if (complete)
            done.store(true, std::memory_order_release);
    });

    auto* mm = juce::MessageManager::getInstance();
    const auto deadline = juce::Time::getMillisecondCounter() + 120000;
    while (! done.load(std::memory_order_acquire)
           && juce::Time::getMillisecondCounter() < deadline) {
        mm->runDispatchLoopUntil(50);
    }

    const bool finished = done.load(std::memory_order_acquire);
    writeConsoleLine("Scan " + juce::String(finished ? "complete" : "timed out")
                     + ": " + juce::String(found) + " plugins");

    auto printList = [](const juce::Array<juce::PluginDescription>& descriptions) {
        for (const auto& description : descriptions) {
            writeConsoleLine("  " + description.name
                             + " | " + description.pluginFormatName
                             + " | instrument=" + juce::String(static_cast<int>(description.isInstrument))
                             + " | ara=" + juce::String(static_cast<int>(description.hasARAExtension))
                             + " | " + description.fileOrIdentifier);
        }
    };

    printList(host.getAvailableInstruments());
    printList(host.getAvailableEffects());
    return finished ? 0 : 1;
}

int runExportCapabilitiesCommand(const juce::StringArray& args)
{
    const int flagIndex = args.indexOf("--export-capabilities");
    if (flagIndex < 0 || flagIndex + 1 >= args.size()) {
        writeConsoleLine("Usage: Kantus --export-capabilities <folder>");
        return 2;
    }

    // No rescan: this writes what the capability cache already holds.
    kantus::AudioSession session(false);
    return kantus::CapabilityExporter::runExportCommand(
        session.getEngine(),
        resolveCliFile(args[flagIndex + 1]),
        kantus::PluginHostManager::getCapabilityCacheFile(),
        [](const juce::String& line) { writeConsoleLine(line); });
}

int runMelodyneStatusCommand()
{
    kantus::AudioSession session(false);
    const auto status = kantus::MelodyneSupport::probe(session.getPluginHostManager());
    writeConsoleLine(juce::JSON::toString(kantus::MelodyneSupport::toVar(status), true));
    return status.araAvailable ? 0 : 1;
}

int runAraFactoryProbe()
{
    kantus::AudioSession session(false);
    auto& host = session.getPluginHostManager();
    const auto description = kantus::MelodyneSupport::findPlugin(host, true);

    if (! description.hasARAExtension) {
        writeConsoleLine("No ARA Melodyne found");
        return 1;
    }

    juce::ARAFactoryResult result;
    session.getEngine().getPluginManager().pluginFormatManager.createARAFactoryAsync(
        description, [&result](juce::ARAFactoryResult factory) {
            result = std::move(factory);
        });

    writeConsoleLine(result.araFactory.get() != nullptr ? "ARA factory loaded" : "ARA factory failed");
    writeConsoleLine("error: " + result.errorMessage);
    return result.araFactory.get() != nullptr ? 0 : 1;
}

int runAraProbe(const juce::StringArray& args)
{
    const int index = args.indexOf("--ara-probe");
    if (index < 0 || index + 1 >= args.size()) {
        writeConsoleLine("Missing WAV file after --ara-probe");
        return 2;
    }

    const juce::File file = resolveCliFile(args[index + 1]);
    if (! file.existsAsFile()) {
        writeConsoleLine("Missing file: " + file.getFullPathName());
        return 2;
    }

    kantus::AudioSession session(false);
    auto* track = session.getProjectController().addAudioTrack("ARA Probe");
    if (track == nullptr) {
        writeConsoleLine("Could not create the probe track");
        return 1;
    }

    auto clipPtr = track->insertWaveClip(
        "ARA Vocal",
        file,
        te::ClipPosition { { te::TimePosition::fromSeconds(0.0),
                             te::TimePosition::fromSeconds(8.0) }, {} },
        false);

    auto* clip = clipPtr.get();
    if (clip == nullptr) {
        writeConsoleLine("Could not create the probe clip");
        return 1;
    }

    const bool useInsert = args.contains("--insert");
    juce::String error;
    bool applied = false;

    if (useInsert) {
        applied = kantus::MelodyneSupport::insertAsInsert(
                      session.getPluginHostManager(), *track) != nullptr;
    } else {
        applied = kantus::MelodyneSupport::applyARAToClip(
            session.getPluginHostManager(), *clip, error,
            args.contains("--show"));
    }

    writeConsoleLine("Melodyne " + juce::String(useInsert ? "insert" : "ARA")
                     + " applied: " + juce::String(static_cast<int>(applied)));
    writeConsoleLine("clip uses ARA: " + juce::String(static_cast<int>(clip->isUsingARA())));

    if (const auto proxy = clip->getARAProxy()) {
        writeConsoleLine("proxy valid: " + juce::String(static_cast<int>(proxy->isValid()))
                         + ", playback regions: " + juce::String(proxy->getNumPlaybackRegions())
                         + ", archive ID: " + proxy->getDocumentArchiveID()
                         + ", source ID: " + proxy->getAudioSourcePersistentID()
                         + ", analysing: " + juce::String(static_cast<int>(proxy->isAnalysingContent())));
    } else {
        writeConsoleLine("proxy: none");
    }

    if (! applied)
        writeConsoleLine("error: " + error);

    // Let Melodyne finish its analysis before the session is torn down.
    if (auto proxy = clip->getARAProxy()) {
        auto* mm = juce::MessageManager::getInstance();
        const auto deadline = juce::Time::getMillisecondCounter() + 15000;
        while (proxy->isAnalysingContent()
               && juce::Time::getMillisecondCounter() < deadline) {
            mm->runDispatchLoopUntil(50);
        }

        writeConsoleLine("analysis finished: "
                         + juce::String(static_cast<int>(! proxy->isAnalysingContent())));
    }

    // Render a short section through the ARA playback renderer.
    bool exported = false;
    bool exportedAudible = false;
    if (applied) {
        const auto wav = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("KantusAraProbe.wav");
        wav.deleteFile();

        const auto range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                         te::TimePosition::fromSeconds(2.0));
        kantus::ProjectController::ExportOptions options;
        options.range = range;

        bool exportDone = false;
        kantus::ProjectController::ExportResult exportResult;
        session.getProjectController().exportWavAsync(
            wav, options, [&exportDone, &exportResult](const auto& result) {
                exportResult = result;
                exportDone = true;
            });

        auto* mm = juce::MessageManager::getInstance();
        const auto deadline = juce::Time::getMillisecondCounter() + 120000;
        while (! exportDone && juce::Time::getMillisecondCounter() < deadline)
            mm->runDispatchLoopUntil(20);

        exported = exportDone && exportResult.success;

        if (exported) {
            juce::AudioFormatManager formats;
            formats.registerBasicFormats();
            std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(wav));
            if (reader != nullptr && reader->lengthInSamples > 0) {
                juce::AudioBuffer<float> buffer(static_cast<int>(reader->numChannels),
                                                static_cast<int>(reader->lengthInSamples));
                if (reader->read(&buffer, 0, buffer.getNumSamples(), 0, true, true))
                    exportedAudible = buffer.getMagnitude(0, buffer.getNumSamples()) > 1.0e-4f;
            }
        }

        wav.deleteFile();
    }

    writeConsoleLine("playback export=" + juce::String(static_cast<int>(exported))
                     + " audible=" + juce::String(static_cast<int>(exportedAudible)));

    const bool saveOnly = args.contains("--save-only");
    bool saved = false;

    if (applied && saveOnly) {
        const auto bundle = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("KantusAraProbeBundle");
        bundle.deleteRecursively();
        saved = session.getProjectController().saveProjectBundle(bundle);

        if (saved)
            writeConsoleLine("saved bundle: " + bundle.getFullPathName());
    }

    clip->tearDownARA();
    clip = nullptr;
    clipPtr = nullptr;
    session.prepareForShutdown();
    writeConsoleLine("session prepared for shutdown");

    return applied && exported && exportedAudible && (! saveOnly || saved) ? 0 : 1;
}

int runAraLoadProbe(const juce::StringArray& args)
{
    const int index = args.indexOf("--ara-load");
    if (index < 0 || index + 1 >= args.size()) {
        writeConsoleLine("Missing project bundle after --ara-load");
        return 2;
    }

    const juce::File bundle = resolveCliFile(args[index + 1]);
    kantus::AudioSession session(false);
    auto edit = session.getProjectController().loadProjectBundle(bundle);

    if (edit == nullptr) {
        writeConsoleLine("Could not load: " + bundle.getFullPathName());
        return 1;
    }

    edit->getARADocument().getPimpl();

    bool found = false;
    bool usesAra = false;
    bool proxyValid = false;
    int regions = 0;

    for (auto* track : te::getAudioTracks(*edit)) {
        for (auto* candidate : track->getClips()) {
            auto* audio = dynamic_cast<te::AudioClipBase*>(candidate);
            if (audio == nullptr)
                continue;

            found = true;
            usesAra = audio->isUsingARA();

            const auto sourceFile = audio->getAudioFile().getFile();
            writeConsoleLine("source=" + sourceFile.getFullPathName()
                             + " exists="
                             + juce::String(static_cast<int>(sourceFile.existsAsFile())));

            if (usesAra) {
                auto proxy = audio->getARAProxy();
                if (proxy == nullptr) {
                    audio->loadARAState();
                    proxy = audio->getARAProxy();
                }

                proxyValid = proxy != nullptr && proxy->isValid();
                regions = proxy != nullptr ? proxy->getNumPlaybackRegions() : 0;
                audio->tearDownARA();
            }

            break;
        }

        if (found)
            break;
    }

    writeConsoleLine("loaded clip found=" + juce::String(static_cast<int>(found))
                     + " usesARA=" + juce::String(static_cast<int>(usesAra))
                     + " proxyValid=" + juce::String(static_cast<int>(proxyValid))
                     + " regions=" + juce::String(regions));

    edit.reset();
    session.prepareForShutdown();
    return found && usesAra && proxyValid ? 0 : 1;
}

int runSf2Probe(const juce::StringArray& args)
{
    const int index = args.indexOf("--sf2-probe");
    if (index < 0 || index + 1 >= args.size()) {
        writeConsoleLine("Missing file after --sf2-probe");
        return 2;
    }

    const juce::File file = resolveCliFile(args[index + 1]);
    const int presetIndex = (index + 2 < args.size()) ? args[index + 2].getIntValue() : 0;

    juce::String error;
    const auto names = kantus::soundfont::readPresetNames(file, &error);

    writeConsoleLine("SoundFont: " + file.getFullPathName());
    writeConsoleLine("Presets: " + juce::String(names.size())
                     + (error.isEmpty() ? juce::String {} : " (" + error + ")"));

    for (int i = 0; i < juce::jmin(5, names.size()); ++i)
        writeConsoleLine("  [" + juce::String(i) + "] " + names[i]);

    kantus::soundfont::Preset preset;
    if (! kantus::soundfont::loadPreset(file, presetIndex, preset, error, nullptr)) {
        writeConsoleLine("Load failed: " + error);
        return 1;
    }

    int c4Matches = 0;
    int uniqueBuffers = 0;
    std::vector<const juce::AudioBuffer<float>*> seenBuffers;
    for (const auto& zone : preset.zones) {
        if (zone.loKey <= 60 && zone.hiKey >= 60 && zone.loVel <= 100 && zone.hiVel >= 100)
            ++c4Matches;

        const auto* buffer = zone.audio.get();
        if (buffer != nullptr
            && std::find(seenBuffers.begin(), seenBuffers.end(), buffer) == seenBuffers.end()) {
            seenBuffers.push_back(buffer);
            ++uniqueBuffers;
        }
    }

    writeConsoleLine("Loaded [" + juce::String(preset.listIndex) + "] "
                     + juce::String(preset.bank) + ":" + juce::String(preset.program)
                     + " " + preset.name + ", zones " + juce::String(preset.zones.size())
                     + ", C4/vel100 matches " + juce::String(c4Matches)
                     + ", unique samples " + juce::String(uniqueBuffers));


    for (int i = 0; i < juce::jmin(8, static_cast<int>(preset.zones.size())); ++i) {
        const auto& zone = preset.zones[static_cast<std::size_t>(i)];
        writeConsoleLine("  zone " + juce::String(i)
                         + " keys " + juce::String(zone.loKey) + "-" + juce::String(zone.hiKey)
                         + " vel " + juce::String(zone.loVel) + "-" + juce::String(zone.hiVel)
                         + " root " + juce::String(zone.rootKey)
                         + " frames " + juce::String(zone.audio != nullptr
                                                          ? zone.audio->getNumSamples() : 0)
                         + " rate " + juce::String(zone.sampleRate, 0)
                         + " modes " + juce::String(zone.sampleModes)
                         + " loop " + (zone.loop ? "on " + juce::String(zone.loopStart)
                                                       + "-" + juce::String(zone.loopEnd)
                                                 : "off")
                         + " tune " + juce::String(zone.tuneCents, 1) + "c"
                         + " gain " + juce::String(zone.gainLinear, 3));
    }

    return 0;
}

int runMeasureCommand(const juce::StringArray& args)
{
    const int index = args.indexOf("--measure");
    if (index + 1 >= args.size()) {
        writeConsoleLine("Missing file after --measure");
        return 2;
    }

    const juce::File file = resolveCliFile(args[index + 1]);
    const auto measurement = kantus::analysis::measureFile(file);
    const auto json = measurement.toJson();

    const int jsonIndex = args.indexOf("--json");
    if (jsonIndex >= 0 && jsonIndex + 1 < args.size()) {
        const juce::File out = resolveCliFile(args[jsonIndex + 1]);
        if (!out.replaceWithText(json)) {
            writeConsoleLine("Could not write " + out.getFullPathName());
            return 1;
        }
        writeConsoleLine("Wrote measurement: " + out.getFullPathName());
    } else {
        writeConsoleLine(json);
    }

    if (!measurement.ok) {
        writeConsoleLine("Measurement failed: " + measurement.error);
        return 1;
    }

    return 0;
}

/** The repo root: the first folder above the executable that holds CMakeLists.txt and src. */
juce::File findRepoRoot()
{
    auto dir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();

    for (int depth = 0; depth < 12 && dir.isDirectory(); ++depth) {
        if (dir.getChildFile("CMakeLists.txt").existsAsFile() && dir.getChildFile("src").isDirectory())
            return dir;
        dir = dir.getParentDirectory();
    }

    return {};
}

juce::String gitShortHash(const juce::File& repo)
{
    if (! repo.isDirectory())
        return "unknown";

    juce::ChildProcess process;
    const juce::StringArray command { "git", "-C", repo.getFullPathName(), "rev-parse", "--short", "HEAD" };
    if (! process.start(command))
        return "unknown";

    const auto hash = process.readAllProcessOutput().trim();
    process.waitForProcessToFinish(10000);
    return hash.isNotEmpty() ? hash : juce::String("unknown");
}

int runEvaluateCommand(const juce::StringArray& args)
{
    const int index = args.indexOf("--evaluate");
    if (index + 1 >= args.size()) {
        writeConsoleLine("Missing file after --evaluate");
        return 2;
    }

    juce::StringArray requested;
    const int checksIndex = args.indexOf("--checks");
    if (checksIndex >= 0 && checksIndex + 1 < args.size())
        requested.addTokens(args[checksIndex + 1], ",", "");

    std::vector<juce::String> checkIds;
    for (const auto& id : requested)
        if (id.trim().isNotEmpty())
            checkIds.push_back(id.trim());

    const juce::File file = resolveCliFile(args[index + 1]);
    const auto measurement = kantus::analysis::measureFile(file);
    if (!measurement.ok) {
        writeConsoleLine("Measurement failed: " + measurement.error);
        return 1;
    }

    kantus::analysis::MeasurementReport report;
    report.master.id = "master";
    report.master.name = "Master";
    report.master.metrics = measurement.metrics;
    report.sampleRate = measurement.sampleRate;
    report.numChannels = measurement.numChannels;
    report.durationSeconds = measurement.durationSeconds;

    kantus::analysis::CheckOptions options;
    const int targetIndex = args.indexOf("--loudness");
    if (targetIndex >= 0 && targetIndex + 1 < args.size())
        options.loudnessTargetLufs = args[targetIndex + 1].getDoubleValue();
    const int ceilingIndex = args.indexOf("--ceiling");
    if (ceilingIndex >= 0 && ceilingIndex + 1 < args.size())
        options.truePeakCeilingDb = args[ceilingIndex + 1].getDoubleValue();

    const auto results = kantus::analysis::evaluate(report, checkIds, options);
    writeConsoleLine(kantus::analysis::formatChecksAsJsonLines(results));
    writeConsoleLine(kantus::analysis::formatChecksSummary(results));

    for (const auto& result : results)
        if (!result.pass && result.severity == "error")
            return 1;

    return 0;
}

#if KANTUS_BUILD_TESTS
int runHeadlessSelfTest(const juce::StringArray& args)
{
    writeConsoleLine("Kantus Headless Self-Test Suite (Silent / No Live Audio Opened)");
    writeConsoleLine("===============================================================");

    int passed = 0;
    int failed = 0;

    auto check = [&](const juce::String& name, bool ok) {
        if (ok) {
            ++passed;
            writeConsoleLine("  [PASS] " + name);
        } else {
            ++failed;
            writeConsoleLine("  [FAIL] " + name);
        }
    };

    // Focused runs: --self-test-suite=hosting,renderhash runs only the named test files.
    // kbuild.ps1 -TestFilter passes this next to --self-test, so the suite stays the same.
    juce::StringArray onlySuites;
    for (const auto& arg : args)
        if (arg.startsWith("--self-test-suite="))
            onlySuites.addTokens(arg.fromFirstOccurrenceOf("=", false, false), ",", {});
    onlySuites.trim();
    onlySuites.removeEmptyStrings();

    if (! onlySuites.isEmpty())
        writeConsoleLine("Focused suites: " + onlySuites.joinIntoString(", "));

    auto focusedPending = onlySuites;
    bool focusedMatched = false;

    // A-25: each suite's wall time, from its shouldRun to the next one, printed slowest first at the end.
    struct SuiteTime {
        juce::String name;
        double ms = 0.0;
    };
    std::vector<SuiteTime> suiteTimes;
    juce::String currentSuite;
    double currentSuiteStart = 0.0;
    auto closeSuite = [&] {
        if (currentSuite.isNotEmpty())
            suiteTimes.push_back({ currentSuite, juce::Time::getMillisecondCounterHiRes() - currentSuiteStart });
        currentSuite.clear();
    };

    // Each suite starts with an empty undo history, as it does when run alone: a full run
    // otherwise fills the Edit's capped history and checks of "one more undo step" see none.
    kantus::AudioSession* suiteSession = nullptr;

    auto shouldRun = [&](const juce::String& suiteName) {
        if (! onlySuites.isEmpty()) {
            if (! focusedPending.contains(suiteName))
                return false;

            focusedPending.removeString(suiteName);
            focusedMatched = true;
        }

        if (suiteSession != nullptr)
            kantus::undo::clearHistory(suiteSession->getEdit());

        closeSuite();
        currentSuite = suiteName;
        currentSuiteStart = juce::Time::getMillisecondCounterHiRes();
        return true;
    };

    kantus::AppPaths::ScopedTestSandbox testSandbox;

    // Drain async Komites stop threads before JUCE statics/MessageManager begin teardown.
    struct KomitesClientDrain {
        ~KomitesClientDrain() { kantus::komites::KomitesEngineClient::drainCleanupForShutdown(); }
    } komitesClientDrain;

    kantus::AudioSession session(false);
    suiteSession = &session;

    // Suites that speak MCP leave a CommandService bound to this session in the MCP
    // state map; drop it before the session dies, or the map's exit-time destructor
    // unregisters background work from a destroyed session.
    struct McpStateReset {
        kantus::AudioSession& target;
        ~McpStateReset() { kantus::resetMcpProtocolState(target); }
    } mcpStateReset{ session };

    // The stem panel's shared sidecar client is made for this session's Edit; end it before
    // the session dies, not at exit-time static destruction (U4-09).
    struct StemClientRelease {
        ~StemClientRelease() { kantus::StemSeparationWindow::releaseSharedClient(); }
    } stemClientRelease;

    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    auto& host = session.getPluginHostManager();

    // Fast iteration on one phase. The phase suites are self-contained enough to
    // run against a fresh session, so `--self-test-phase5` skips the older ones.
    if (args.contains("--self-test-phase5")) {
        kantus::tests::runPhase5SelfTests(session, check);
        writeConsoleLine("---------------------------------------------------------------");
        writeConsoleLine("Self-Test Summary: " + juce::String(passed) + " passed, "
                          + juce::String(failed) + " failed.");
        return (failed == 0) ? 0 : 1;
    }

    if (args.contains("--self-test-phase6")) {
        kantus::tests::runPhase6SelfTests(session, check);
        writeConsoleLine("---------------------------------------------------------------");
        writeConsoleLine("Self-Test Summary: " + juce::String(passed) + " passed, "
                          + juce::String(failed) + " failed.");
        return (failed == 0) ? 0 : 1;
    }

    if (args.contains("--self-test-instruments")) {
        kantus::tests::runInstrumentSoundSelfTests(session, check);
        kantus::tests::runContentLayoutSelfTests(session, check);
        writeConsoleLine("---------------------------------------------------------------");
        writeConsoleLine("Self-Test Summary: " + juce::String(passed) + " passed, "
                          + juce::String(failed) + " failed.");
        return (failed == 0) ? 0 : 1;
    }

    if (args.contains("--self-test-dmd")) {
        kantus::tests::runDmdSpikeSelfTests(session, check);
        writeConsoleLine("---------------------------------------------------------------");
        writeConsoleLine("Self-Test Summary: " + juce::String(passed) + " passed, "
                          + juce::String(failed) + " failed.");
        return (failed == 0) ? 0 : 1;
    }

    if (args.contains("--self-test-renderhash")) {
        kantus::tests::runRenderHashSelfTests(session, check);
        writeConsoleLine("---------------------------------------------------------------");
        writeConsoleLine("Self-Test Summary: " + juce::String(passed) + " passed, "
                          + juce::String(failed) + " failed.");
        return (failed == 0) ? 0 : 1;
    }

    check("Headless AudioSession initialized with playInStopEnabled == false",
          !edit.playInStopEnabled.get());

    // 1. Built-in DSP & StarterInstrumentPlugin audio/MIDI processing + idle exact silence
    {
        constexpr int kBlockSize = 256;
        constexpr double kSampleRate = 48000.0;
        const te::PluginInitialisationInfo initInfo {
            te::TimePosition::fromSeconds(0.0), kSampleRate, kBlockSize
        };
        const te::TimeRange editRange(te::TimePosition::fromSeconds(0.0),
                                      te::TimePosition::fromSeconds(static_cast<double>(kBlockSize) / kSampleRate));

        auto testEffectPlugin = [&](const char* xmlType, const juce::String& label) {
            auto plugin = edit.getPluginCache().createNewPlugin(xmlType, {});
            if (plugin == nullptr) {
                check(label + " instantiation", false);
                return;
            }
            plugin->baseClassInitialise(initInfo);

            // Silent input -> must emit exact 0.0f silence
            juce::AudioBuffer<float> silentBuf(2, kBlockSize);
            silentBuf.clear();
            te::MidiMessageArray emptyMidi;
            te::PluginRenderContext silentCtx(&silentBuf, 0, kBlockSize, &emptyMidi, 0.0, editRange, true, false, false, false);
            plugin->applyToBuffer(silentCtx);
            const bool silentOk = isBufferFinite(silentBuf) && isBufferExactSilence(silentBuf);

            // Active 440 Hz sine input -> finite non-zero output
            juce::AudioBuffer<float> activeBuf(2, kBlockSize);
            for (int i = 0; i < kBlockSize; ++i) {
                const float s = 0.35f * std::sin(2.0f * juce::MathConstants<float>::pi * 440.0f * static_cast<float>(i) / static_cast<float>(kSampleRate));
                activeBuf.setSample(0, i, s);
                activeBuf.setSample(1, i, s);
            }
            te::PluginRenderContext activeCtx(&activeBuf, 0, kBlockSize, &emptyMidi, 0.0, editRange, true, false, false, false);
            plugin->applyToBuffer(activeCtx);
            const bool activeOk = isBufferFinite(activeBuf) && activeBuf.getMagnitude(0, kBlockSize) > 1.0e-4f;

            plugin->baseClassDeinitialise();
            check(label + " exact silence on idle + finite active processing", silentOk && activeOk);
        };

        testEffectPlugin(kantus::ChannelEqPlugin::xmlTypeName, "ChannelEqPlugin");
        testEffectPlugin(kantus::ChannelDynamicsPlugin::xmlTypeName, "ChannelDynamicsPlugin");
        testEffectPlugin(kantus::UtilityTunerPlugin::xmlTypeName, "UtilityTunerPlugin");

        // StarterInstrumentPlugin: idle exact silence, then NoteOn -> finite audio across all 4 presets
        auto synthPtr = edit.getPluginCache().createNewPlugin(kantus::StarterInstrumentPlugin::xmlTypeName, {});
        auto* synth = dynamic_cast<kantus::StarterInstrumentPlugin*>(synthPtr.get());
        if (synth != nullptr) {
            synth->baseClassInitialise(initInfo);

            juce::AudioBuffer<float> idleBuf(2, kBlockSize);
            idleBuf.clear();
            te::MidiMessageArray idleMidi;
            te::PluginRenderContext idleCtx(&idleBuf, 0, kBlockSize, &idleMidi, 0.0, editRange, true, false, false, false);
            synth->applyToBuffer(idleCtx);
            const bool idleSilent = isBufferFinite(idleBuf) && isBufferExactSilence(idleBuf);

            bool allPresetsActive = true;
            for (int p = 0; p < kantus::StarterInstrumentPlugin::kNumBuiltInPresets; ++p) {
                synth->setPreset(p);
                synth->reset();
                juce::AudioBuffer<float> noteBuf(2, kBlockSize);
                noteBuf.clear();
                te::MidiMessageArray noteMidi;
                const int testNote = (p == 3) ? 36 : 60; // C1 kick for Drum Kit, C4 for melodic presets
                noteMidi.addMidiMessage(juce::MidiMessage::noteOn(1, testNote, static_cast<juce::uint8>(100)), 0.0, {});
                te::PluginRenderContext noteCtx(&noteBuf, 0, kBlockSize, &noteMidi, 0.0, editRange, true, false, false, false);
                synth->applyToBuffer(noteCtx);
                if (!isBufferFinite(noteBuf) || noteBuf.getMagnitude(0, kBlockSize) <= 1.0e-4f)
                    allPresetsActive = false;
            }
            synth->baseClassDeinitialise();
            check("StarterInstrumentPlugin exact idle silence + 4 presets synthesis", idleSilent && allPresetsActive);
        } else {
            check("StarterInstrumentPlugin instantiation", false);
        }
    }

    // 2. ProjectController Track CRUD + Undo/Redo
    {
        const int initialCount = te::getAudioTracks(edit).size();
        auto* addedAudio = controller.addAudioTrack("Vox Double");
        auto* addedMidi = controller.addMidiTrack("Lead Synth");
        auto* addedBus = controller.addAuxBusTrack("Bus 1 - Hall", 0);

        const bool crudAdded = (addedAudio != nullptr && addedMidi != nullptr && addedBus != nullptr)
                               && kantus::ProjectController::isMidiTrack(*addedMidi)
                               && kantus::ProjectController::isAuxBusTrack(*addedBus)
                               && (te::getAudioTracks(edit).size() == initialCount + 3);

        juce::Array<te::Track*> stackMembers;
        stackMembers.add(addedAudio);
        auto* stack = controller.createTrackStack(stackMembers, true, "Vocal Stack");
        const bool stackOk = (stack != nullptr && stack->isSubmixFolder());

        const bool undoOk = controller.canUndo() && controller.undo();
        const bool redoOk = controller.canRedo() && controller.redo();
        check("ProjectController Track CRUD (Audio/MIDI/AuxBus/Stack) + Undo/Redo",
              crudAdded && stackOk && undoOk && redoOk);
    }

    // 3. Vocal Take Folder creation, Quick Swipe Comping, and Flatten
    juce::File tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("KantusSelfTest_" + juce::String(juce::Time::currentTimeMillis()));
    tempDir.createDirectory();
    {
        const juce::File take1Wav = tempDir.getChildFile("Take1.wav");
        const juce::File take2Wav = tempDir.getChildFile("Take2.wav");
        const bool wavsCreated = writeTestSineWav(take1Wav, 220.0f, 2.0)
                                 && writeTestSineWav(take2Wav, 440.0f, 2.0);

        auto* compTestTrack = controller.addAudioTrack("Comp Test Vocal");
        if (compTestTrack != nullptr && wavsCreated) {
            controller.addTakeToFolder(*compTestTrack, take1Wav, 0.0, 4.0, "Take 1");
            controller.addTakeToFolder(*compTestTrack, take2Wav, 0.0, 4.0, "Take 2");
            controller.applyQuickSwipeComp(*compTestTrack, 0, 0.0, 2.0);
            controller.applyQuickSwipeComp(*compTestTrack, 1, 2.0, 4.0);

            const int takeCount = controller.getTakeCount(*compTestTrack);
            const auto segs = controller.getCompSegments(*compTestTrack);
            const bool compOk = (takeCount == 2 && segs.size() >= 2);
            const bool flattenOk = controller.flattenTakeFolder(*compTestTrack, 0.010)
                                   && !compTestTrack->getClips().isEmpty();
            check("Vocal Take Folder + Quick Swipe Comping + Flatten with crossfades",
                  compOk && flattenOk);
        } else {
            check("Vocal Take Folder setup", false);
        }
    }

    // 4. PluginHostManager Low Latency Mode bypass & restore
    {
        session.getEngine().getPluginManager().createBuiltInType<te::LatencyPlugin>();
        auto* vocalTrack = te::getAudioTracks(edit).getFirst();
        auto latPtr = (vocalTrack != nullptr)
                          ? host.insertBuiltInOnTrack(*vocalTrack, te::LatencyPlugin::xmlTypeName)
                          : te::Plugin::Ptr{};
        auto* latPlugin = dynamic_cast<te::LatencyPlugin*>(latPtr.get());
        if (latPlugin != nullptr)
            latPlugin->latencyTimeSeconds = 0.025f; // 25 ms > 5 ms LLM threshold

        host.setLowLatencyMode(edit, true, 0.005);
        const bool llmOn = host.isLowLatencyModeEnabled()
                           && (host.getBypassedPluginCount() == 1)
                           && (latPlugin != nullptr && !latPlugin->isEnabled());

        host.setLowLatencyMode(edit, false);
        const bool llmOff = !host.isLowLatencyModeEnabled()
                            && (host.getBypassedPluginCount() == 0)
                            && (latPlugin != nullptr && latPlugin->isEnabled());

        if (latPlugin != nullptr)
            latPlugin->deleteFromParent();

        check("PluginHostManager Low Latency Mode (>5ms bypass and restore)", llmOn && llmOff);
    }

    // 5. Project Bundle (.kantus) Save/Load Round-Trip & Offline WAV Export
    {
        const juce::File bundleDir = tempDir.getChildFile("TestSession.kantus");
        const bool saved = controller.saveProjectBundle(bundleDir);
        const bool bundleFileExists = bundleDir.getChildFile("project.tracktionedit").existsAsFile();

        auto reloadedEdit = controller.loadProjectBundle(bundleDir);
        const bool reloadedOk = (reloadedEdit != nullptr)
                                && (te::getAudioTracks(*reloadedEdit).size() == te::getAudioTracks(edit).size());

        const juce::File outWav = tempDir.getChildFile("Bounce.wav");
        const auto bounceRange = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                               te::TimePosition::fromSeconds(1.0));
        const bool exported = controller.exportWav(outWav, bounceRange);
        const bool wavValid = exported && outWav.existsAsFile() && (outWav.getSize() > 1024);

        check("ProjectBundle (.kantus) save/load round-trip & offline WAV export",
              saved && bundleFileExists && reloadedOk && wavValid);
    }

    // 6. Session safety: autosave, atomic writes, recovery, dirty state, undo depth
    if (shouldRun("session-safety")) kantus::tests::runSessionSafetySelfTests(session, tempDir.getChildFile("SessionSafety"), check);

    // 6b. W0 hotfix wave suite
    if (shouldRun("w0")) kantus::tests::runW0SelfTests(session, tempDir.getChildFile("W0"), check);

    // 6c. W1-FIX3 plugin create and destroy cycles (parameter detach before CachedValue teardown)
    if (shouldRun("plugin-detach")) kantus::tests::runPluginDetachSelfTests(session, check);

    // 6c. Native SoundFont 2 loader
    if (shouldRun("sound-font")) kantus::tests::runSoundFontSelfTests(session, tempDir.getChildFile("SoundFont"), check);
    if (shouldRun("instrument-sound")) kantus::tests::runInstrumentSoundSelfTests(session, check);

    tempDir.deleteRecursively();

    // 7. Tempo and time signature map (new file: src/tests/TempoSelfTests.cpp)
    if (shouldRun("tempo")) kantus::tests::runTempoSelfTests(session.getEngine(), check);

    // 8. UX and UI checks
    if (shouldRun("ux")) kantus::tests::runUxSelfTests(session, check);
    if (shouldRun("ui")) kantus::tests::runUiSelfTests(check);

    // 9. W3b command wiring (runs last: New Project resets the session)
    if (shouldRun("command-wiring")) kantus::tests::runCommandWiringSelfTests(session, check);

    // 10. W4 cycle strip and take folder suite
    if (shouldRun("cycle-take")) kantus::tests::runCycleTakeSelfTests(session, check);

    // 11. M1 record and arrange suite
    if (shouldRun("record-arrange")) kantus::tests::runRecordArrangeSelfTests(session, check);

    // 11b. Region parameters behind the Region inspector
    if (shouldRun("region")) kantus::tests::runRegionSelfTests(session, check);

    // 11b-2. Phase 1 studio polish: editor layout, region mute, section arranging
    if (shouldRun("studio-polish")) kantus::tests::runStudioPolishSelfTests(session, check);

    // 11b-3. Phase 3 studio DSP: reverb, tape delay, modulation and MIDI FX
    if (shouldRun("studio-dsp")) kantus::tests::runStudioDspSelfTests(session, check);

    // 11b-4. Phase 2 UI components: New Tracks sheet, Musical Typing, audio region editor
    if (shouldRun("phase2-ui")) kantus::tests::runPhase2UiSelfTests(session, check);

    // 11b-5. Phase 5 composer and bridge
    if (shouldRun("composer")) kantus::tests::runComposerSelfTests(session, check);

    // 11c. Parity Pass 2 defect regression suite
    if (shouldRun("pass1-defect")) kantus::tests::runPass1DefectSelfTests(session, check);

    // 12. Control bar rework suite (Logic default layout, centred LCD, customize)
    if (shouldRun("control-bar")) kantus::tests::runControlBarSelfTests(session, check);

    // 13. M2 sound, mix, automation, freeze, loudness, bounce, and control bar follow-ups
    {
        const juce::File m2TempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                         .getChildFile("KantusM2SelfTest_" + juce::String(juce::Time::currentTimeMillis()));
        m2TempDir.createDirectory();
        if (shouldRun("m2")) kantus::tests::runM2SelfTests(session, m2TempDir, check);
        m2TempDir.deleteRecursively();
    }

    // 14. Out-of-process VST3 scanner and the Library manifest
    if (shouldRun("scanner")) kantus::tests::runScannerSelfTests(check);
    if (shouldRun("library")) kantus::tests::runLibrarySelfTests(check);



    // 16. Kantus Essentials: pack list, detection, page and installer dry run
    if (shouldRun("essentials")) kantus::tests::runEssentialsSelfTests(check);

    // 17. M4c Demucs stem sidecar client (no Python, torch or GPU needed)
    if (shouldRun("stem")) kantus::tests::runStemSelfTests(check);

    // 18. M2b Quick Sampler voices, loop points, slicing and missing sample suite
    if (shouldRun("quick-sampler")) kantus::tests::runQuickSamplerSelfTests(check);

    // 19. M5 engine command service and JSON envelope
    if (shouldRun("command-service")) kantus::tests::runCommandServiceSelfTests(session, check);

    // 20. M5 MCP stdio protocol, tool schemas and read-only guard
    if (shouldRun("mcp")) kantus::tests::runMcpSelfTests(session, check);

    // 21. Phase 2 loopback server, batch spine and command palette
    if (shouldRun("phase2")) kantus::tests::runPhase2SelfTests(session, check);

    // 22. Phase 3 marker, comment and punch models
    if (shouldRun("phase3")) kantus::tests::runPhase3SelfTests(session, check);

    // 23. Phase 4 automation, trim layer and mix snapshots
    if (shouldRun("phase4")) kantus::tests::runPhase4SelfTests(session, check);

    // 24. Phase 5 compose DSL, score linter, sheets, evidence and screenshot
    if (shouldRun("phase5")) kantus::tests::runPhase5SelfTests(session, check);

    // 25. Phase 6 arrange ergonomics, capture, headers and delivery
    if (shouldRun("phase6")) kantus::tests::runPhase6SelfTests(session, check);

    // 26. RT-01 real-time callback safety
    if (shouldRun("rt-safety")) kantus::tests::runRtSafetySelfTests(session, check);

    // 27. Code audit: unsaved-changes detection
    if (shouldRun("audit-fix")) kantus::tests::runAuditFixSelfTests(session, check);

    // 28. Code audit: loopback event thread safety
    if (shouldRun("audit-loopback")) kantus::tests::runAuditLoopbackSelfTests(session, check);

    // 29. Code audit: tempo edits keep automation on the beat
    if (shouldRun("audit-tempo")) kantus::tests::runAuditTempoSelfTests(session, check);

    // 29b. UX audit against Logic Pro: arrange, main window, editors, mixer, dialogs, plugins, craft check
    if (shouldRun("ux-audit-arrange")) kantus::tests::runUxAuditArrangeSelfTests(session, check);
    if (shouldRun("ux-audit-main")) kantus::tests::runUxAuditMainSelfTests(session, check);
    if (shouldRun("ux-audit-editors")) kantus::tests::runUxAuditEditorsSelfTests(session, check);
    if (shouldRun("ux-audit-mixer")) kantus::tests::runUxAuditMixerSelfTests(session, check);
    if (shouldRun("ask-line")) kantus::tests::runAskLineSelfTests(session, check);
    if (shouldRun("hold-to-talk")) kantus::tests::runSpokenRequestSelfTests(session, check);
    if (shouldRun("next-steps")) kantus::tests::runNextStepsSelfTests(session, check);
    if (shouldRun("auris-work")) kantus::tests::runAurisWorkSelfTests(session, check);
    if (shouldRun("ux-audit-dialogs")) kantus::tests::runUxAuditDialogsSelfTests(session, check);
    if (shouldRun("ux-audit-plugins")) kantus::tests::runUxAuditPluginsSelfTests(session, check);
    if (shouldRun("craft-check")) kantus::tests::runCraftCheckSelfTests(session, check);
    if (shouldRun("ux-audit-modules")) kantus::tests::runUxAuditModulesSelfTests(check);
    if (shouldRun("ux-audit-shell")) kantus::tests::runUxAuditShellSelfTests(session, check);
    if (shouldRun("ux-audit-automation-lane")) kantus::tests::runUxAuditAutomationLaneSelfTests(session, check);
    if (shouldRun("ux-audit-appearance")) kantus::tests::runUxAuditAppearanceSelfTests(session, check);
    if (shouldRun("ux-audit-safety")) kantus::tests::runUxAuditSafetySelfTests(session, check);
    if (shouldRun("ux-audit-labels-arrange")) kantus::tests::runUxAuditLabelsArrangeSelfTests(session, check);
    if (shouldRun("ux-audit-labels-main")) kantus::tests::runUxAuditLabelsMainSelfTests(session, check);
    if (shouldRun("ux-audit-labels-mixer")) kantus::tests::runUxAuditLabelsMixerSelfTests(session, check);
    if (shouldRun("ux-audit-parity-piano")) kantus::tests::runUxAuditParityPianoSelfTests(session, check);
    if (shouldRun("ux-audit-parity-list")) kantus::tests::runUxAuditParityListSelfTests(session, check);
    if (shouldRun("ux-audit-parity-arrange")) kantus::tests::runUxAuditParityArrangeSelfTests(session, check);
    if (shouldRun("ux-audit-parity-main")) kantus::tests::runUxAuditParityMainSelfTests(session, check);
    if (shouldRun("ux-audit-craft-laf")) kantus::tests::runUxAuditCraftLafSelfTests(session, check);
    if (shouldRun("ux-audit-craft-arrange")) kantus::tests::runUxAuditCraftArrangeSelfTests(session, check);
    if (shouldRun("ux-audit-craft-main")) kantus::tests::runUxAuditCraftMainSelfTests(session, check);
    if (shouldRun("ux-audit-craft-strips")) kantus::tests::runUxAuditCraftStripsSelfTests(session, check);

    // 31. Code audit: atomic batch.apply
    if (shouldRun("audit-batch")) kantus::tests::runAuditBatchSelfTests(session, check);

    // 32. Code audit: agent contract
    if (shouldRun("audit-agent")) kantus::tests::runAuditAgentSelfTests(session, check);

    // 33. Code audit: musical correctness fixes
    if (shouldRun("audit-music")) kantus::tests::runAuditMusicSelfTests(session, check);

    // 34. Code audit: Quick Punch pre-roll
    if (shouldRun("audit-punch")) kantus::tests::runAuditPunchSelfTests(session, check);

    // 34b. Report 58 wave S1: track inputs, take delete, take level hint
    if (shouldRun("studio-basics")) kantus::tests::runStudioBasicsSelfTests(session, check);

    // 35. Code audit: low findings
    if (shouldRun("audit-low")) kantus::tests::runAuditLowSelfTests(session, check);

    // 36. Phase 6.5A: plugin presets
    if (shouldRun("phase65")) kantus::tests::runPhase65SelfTests(session, check);

    // 37. DMD spike: drum machine kit topology
    if (shouldRun("dmd-spike")) kantus::tests::runDmdSpikeSelfTests(session, check);

    // 38. Code audit: Latch, Write and record pass identity
    if (shouldRun("audit-batch-f")) kantus::tests::runAuditBatchFSelfTests(session, check);

    // 39. Phase 0 render-hash null tests, then the scaffolding suites
    if (shouldRun("render-hash")) kantus::tests::runRenderHashSelfTests(session, check);
    if (shouldRun("perf-dsp")) kantus::tests::runPerfDspSelfTests(session, check);
    if (shouldRun("perf-ui")) kantus::tests::runPerfUiSelfTests(session, check);
    if (shouldRun("airwindows-catalog")) kantus::tests::runAirwindowsCatalogSelfTests(session, check);
    if (shouldRun("content-health")) kantus::tests::runContentHealthSelfTests(check);
    if (shouldRun("content-layout")) kantus::tests::runContentLayoutSelfTests(session, check);
    if (shouldRun("hosting")) kantus::tests::runHostingSelfTests(session, check);
    if (shouldRun("freeze")) kantus::tests::runFreezeSelfTests(session, check);
    if (shouldRun("chord-id")) kantus::tests::runChordIdSelfTests(session, check);
    if (shouldRun("workflow")) kantus::tests::runWorkflowSelfTests(session, check);
    if (shouldRun("smart-controls")) kantus::tests::runSmartControlsSelfTests(session, check);
    if (shouldRun("midi-export")) kantus::tests::runMidiExportSelfTests(check);
    if (shouldRun("retire-load")) kantus::tests::runRetireLoadSelfTests(session, check);
    if (shouldRun("audio-to-midi")) kantus::tests::runAudioToMidiSelfTests(session, check);
    if (shouldRun("a2m-notes")) kantus::tests::runAudioToMidiNotesSelfTests(session, check);
    if (shouldRun("ux-arrange")) kantus::tests::runUxArrangeSelfTests(session, check);
    if (shouldRun("arrangement")) kantus::tests::runArrangementSelfTests(session, check);
    if (shouldRun("auris")) kantus::tests::runAurisSelfTests(session, check);
    if (shouldRun("rehearsal")) kantus::tests::runRehearsalSelfTests(session, check);
    if (shouldRun("sketch")) kantus::tests::runSketchSelfTests(session, check);
    if (shouldRun("p4-arrange")) kantus::tests::runP4ArrangeSelfTests(session, check);
    if (shouldRun("p4-plugins")) kantus::tests::runP4PluginSelfTests(session, check);
    if (shouldRun("p4-mixer")) kantus::tests::runP4MixerSelfTests(session, check);
    if (shouldRun("p4-composer")) kantus::tests::runP4ComposerSelfTests(session, check);
    if (shouldRun("p4-dock")) kantus::tests::runP4DockSelfTests(session, check);
    if (shouldRun("night-data")) kantus::tests::runNightDataSelfTests(session, check);
    if (shouldRun("night-export")) kantus::tests::runNightExportSelfTests(session, check);
    if (shouldRun("night-commands")) kantus::tests::runNightCommandsSelfTests(session, check);
    if (shouldRun("night-engine")) kantus::tests::runNightEngineSelfTests(session, check);
    if (shouldRun("night-player")) kantus::tests::runNightPlayerSelfTests(session, check);
    if (shouldRun("night-session")) kantus::tests::runNightSessionSelfTests(session, check);
    if (shouldRun("night-dsp")) kantus::tests::runNightDspSelfTests(session, check);
    if (shouldRun("night-shell")) kantus::tests::runNightShellSelfTests(session, check);
    if (shouldRun("night-editors")) kantus::tests::runNightEditorsSelfTests(session, check);
    if (shouldRun("night-mixer")) kantus::tests::runNightMixerSelfTests(session, check);
    if (shouldRun("night-dialogs")) kantus::tests::runNightDialogsSelfTests(session, check);
    if (shouldRun("night-arrange")) kantus::tests::runNightArrangeSelfTests(session, check);
    if (shouldRun("night-compose")) kantus::tests::runNightComposeSelfTests(session, check);
    if (shouldRun("night-a2m")) kantus::tests::runNightA2mSelfTests(session, check);
    if (shouldRun("night-composer")) kantus::tests::runNightComposerSelfTests(session, check);
    if (shouldRun("night-analysis")) kantus::tests::runNightAnalysisSelfTests(session, check);
    if (shouldRun("live-protocol")) kantus::tests::runLiveProtocolSelfTests(check);
    if (shouldRun("live-timing")) kantus::tests::runLiveTimingSelfTests(check);
    if (shouldRun("live-sections")) kantus::tests::runLiveSectionsSelfTests(check);
    if (shouldRun("live-capture")) kantus::tests::runLiveCaptureSelfTests(session, check);
    if (shouldRun("live-convert")) kantus::tests::runLiveConvertSelfTests(session, check);
    if (shouldRun("live-jam")) kantus::tests::runLiveJamSelfTests(session, check);
    if (shouldRun("live-service")) kantus::tests::runLiveServiceSelfTests(session, check);
    if (shouldRun("live-imitate")) kantus::tests::runLiveImitateSelfTests(check);
    if (shouldRun("live-write")) kantus::tests::runLiveWriteSelfTests(check);
    if (shouldRun("part-fit")) kantus::tests::runPartFitSelfTests(check);
    if (shouldRun("sounds")) kantus::tests::runSoundListSelfTests(check);
    if (shouldRun("said-and-heard")) kantus::tests::runSaidAndHeardSelfTests(check);
    if (shouldRun("big-song")) kantus::tests::runBigSongSelfTests(check);
    if (shouldRun("last-take")) kantus::tests::runLastTakeSelfTests(check);
    if (shouldRun("live-ui")) {
        kantus::tests::runLiveUiSelfTests(session, check);
        kantus::tests::runLiveUiMainSelfTests(session, check);
        kantus::tests::runLiveUiJamSelfTests(session, check);
        kantus::tests::runLiveUiArrangeSelfTests(session, check);
    }
    if (shouldRun("sung-rhythm")) kantus::tests::runSungRhythmSelfTests(check);
    if (shouldRun("first-steps")) kantus::tests::runFirstStepsSelfTests(check);
    if (shouldRun("lead-ins")) kantus::tests::runLeadInSelfTests(check);
    if (shouldRun("record-over")) kantus::tests::runRecordOverSelfTests(check);
    if (shouldRun("round-trip")) kantus::tests::runRoundTripSelfTests(check);
    if (shouldRun("plain-request")) kantus::tests::runPlainRequestSelfTests(check);
    if (shouldRun("random-commands")) kantus::tests::runRandomCommandSelfTests(check);
    if (shouldRun("damaged-files")) kantus::tests::runDamagedFilesSelfTests(session, check);
    if (shouldRun("midi-import")) kantus::tests::runMidiSongImportSelfTests(check);
    if (shouldRun("step-grid")) kantus::tests::runStepGridSelfTests(check);
    if (shouldRun("patch-rules")) kantus::tests::runPatchRulesSelfTests(check);
    if (shouldRun("dsp-contract")) kantus::tests::runDspContractSelfTests(session, check);

    // Auris capability files name only commands and parameters that exist
    if (shouldRun("capability-drift")) kantus::tests::runCapabilityDriftSelfTests(check);

    // Code audit suites that replace the session Edit run after every other suite.
    // 30. Code audit: render threading, Edit replacement and shutdown
    if (shouldRun("audit-render")) kantus::tests::runAuditRenderSelfTests(session, check);

    if (! onlySuites.isEmpty() && ! focusedMatched) {
        writeConsoleLine("No self-test suite matched: " + onlySuites.joinIntoString(", "));
        return 2;
    }

    closeSuite();
    std::sort(suiteTimes.begin(), suiteTimes.end(),
              [](const SuiteTime& a, const SuiteTime& b) { return a.ms > b.ms; });
    double suiteTotalMs = 0.0;
    for (const auto& suite : suiteTimes)
        suiteTotalMs += suite.ms;

    writeConsoleLine("---------------------------------------------------------------");
    writeConsoleLine("Suite times, slowest first (" + juce::String(suiteTimes.size()) + " suites, "
                     + juce::String(suiteTotalMs / 1000.0, 1) + " s):");
    for (const auto& suite : suiteTimes)
        writeConsoleLine("  " + suite.name.paddedRight(' ', 28) + juce::String(suite.ms / 1000.0, 2) + " s");

    writeConsoleLine("---------------------------------------------------------------");
    writeConsoleLine("Self-Test Summary: " + juce::String(passed) + " passed, " + juce::String(failed) + " failed.");
    return (failed == 0) ? 0 : 1;
}
#else
int runHeadlessSelfTest(const juce::StringArray&)
{
    writeConsoleLine("Self-tests are built in KantusTests.exe (configure with -DKANTUS_BUILD_TESTS=ON or scripts/build.ps1 -Dev / -Tests).");
    return 2;
}
#endif

class FrameProbeWindow final : public juce::DocumentWindow {
public:
    FrameProbeWindow(const juce::String& name, juce::Colour backgroundColour)
        : DocumentWindow(name, backgroundColour, DocumentWindow::allButtons)
    {
    }

    void closeButtonPressed() override
    {
        if (auto* app = juce::JUCEApplication::getInstance()) {
            app->setApplicationReturnValue(1);
            app->quit();
        }
    }
};

/** Drives the frame-probe phases at 60 Hz and writes the JSON summary at the end. */
class FrameProbeRunner final : private juce::Timer {
public:
    FrameProbeRunner(kantus::AudioSession& audioSession,
                     kantus::MainComponent& mainView,
                     juce::DocumentWindow& probeWindow,
                     juce::String viewModeIn,
                     int widthIn,
                     int heightIn,
                     double secondsIn,
                     juce::File outputFile)
        : session(audioSession),
          view(mainView),
          window(probeWindow),
          viewMode(std::move(viewModeIn)),
          width(widthIn),
          height(heightIn),
          secondsPerPhase(secondsIn),
          outFile(std::move(outputFile))
    {
    }

    void begin()
    {
        startedMs = juce::Time::getMillisecondCounterHiRes();
        lastTickMs = startedMs;
        stage = Stage::settle;
        startTimerHz(60);
    }

private:
    enum class Stage { settle, idle, playhead, scroll, zoom, mixer, finishing };

    void timerCallback() override
    {
        const double now = juce::Time::getMillisecondCounterHiRes();
        const double elapsedSeconds = std::max(0.0, (now - lastTickMs) / 1000.0);
        lastTickMs = now;

        if (stage == Stage::finishing)
            return;

        if (stage == Stage::settle) {
            if (now - startedMs >= 2000.0)
                startPhase(Stage::idle, now);
            return;
        }

        if (now - phaseStartMs >= secondsPerPhase * 1000.0) {
            auto& probe = kantus::FrameProbe::get();
            if (probe.isRecording())
                probe.stop();
            switch (stage) {
                case Stage::idle: startPhase(Stage::playhead, now); break;
                case Stage::playhead: startPhase(Stage::scroll, now); break;
                case Stage::scroll: startPhase(Stage::zoom, now); break;
                case Stage::zoom: startPhase(Stage::mixer, now); break;
                case Stage::mixer:
                case Stage::settle:
                case Stage::finishing:
                    finish();
                    break;
            }
            return;
        }

        switch (stage) {
            case Stage::idle:
                break;
            case Stage::playhead:
            case Stage::mixer:
                advancePlayhead(elapsedSeconds);
                break;
            case Stage::scroll:
                advanceScroll();
                break;
            case Stage::zoom:
                advanceZoom();
                break;
            case Stage::settle:
            case Stage::finishing:
                return;
        }

        view.repaint();
    }

    void startPhase(Stage next, double now)
    {
        stage = next;
        phaseStartMs = now;
        lastTickMs = now;

        auto& probe = kantus::FrameProbe::get();
        probe.start(phaseName(next));

        if (next == Stage::playhead || next == Stage::mixer)
            resetPlayhead();

        if (next == Stage::scroll) {
            scrollWrapBeat = kantus::tempoGrid::beatForBarNumber(session.getEdit().tempoSequence, 201);
            if (auto* arrange = view.getArrangeViewForTest())
                arrange->setScrollBeats(0.0);
        }

        if (next == Stage::zoom) {
            zoomTickInBlock = 0;
            zoomBlock = 0;
        }

        if (next == Stage::mixer && ! view.isMixerVisible())
            view.getCommandRegistry().invoke("kantus.view.toggleMixer");
    }

    static juce::String phaseName(Stage stage)
    {
        switch (stage) {
            case Stage::idle: return "idle";
            case Stage::playhead: return "playhead";
            case Stage::scroll: return "scroll";
            case Stage::zoom: return "zoom";
            case Stage::mixer: return "mixer";
            case Stage::settle:
            case Stage::finishing: break;
        }
        return {};
    }

    void resetPlayhead()
    {
        auto& edit = session.getEdit();
        auto& transport = edit.getTransport();
        const double firstBarBeat = kantus::tempoGrid::beatForBarNumber(edit.tempoSequence, 1);
        playheadSeconds = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(firstBarBeat)).inSeconds();
        transport.setPosition(te::TimePosition::fromSeconds(playheadSeconds));
        if (auto* arrange = view.getArrangeViewForTest())
            arrange->setCatchPlayhead(true);
    }

    void advancePlayhead(double elapsedSeconds)
    {
        playheadSeconds += elapsedSeconds;
        session.getEdit().getTransport().setPosition(te::TimePosition::fromSeconds(playheadSeconds));
    }

    void advanceScroll()
    {
        auto* arrange = view.getArrangeViewForTest();
        if (arrange == nullptr)
            return;

        const double pixelsPerBeat = std::max(1e-6, arrange->getPixelsPerBeat());
        double visibleWidth = static_cast<double>(arrange->getTimelineCanvasBounds().getWidth());
        if (visibleWidth <= 0.0)
            visibleWidth = static_cast<double>(arrange->getWidth());
        if (visibleWidth <= 0.0)
            return;

        const double before = arrange->getScrollBeats();
        double next = before + (visibleWidth / 30.0) / pixelsPerBeat;
        if (scrollWrapBeat > 0.0 && next >= scrollWrapBeat)
            next = 0.0;
        arrange->setScrollBeats(next);

        // The timeline clamps the scroll at its end: start over from bar 1 when it stops moving.
        if (next > 0.0 && arrange->getScrollBeats() <= before + 1.0e-9)
            arrange->setScrollBeats(0.0);
    }

    void advanceZoom()
    {
        auto* arrange = view.getArrangeViewForTest();
        if (arrange == nullptr)
            return;

        const double factor = (zoomBlock % 2 == 0) ? 1.1 : (1.0 / 1.1);
        arrange->zoomHorizontal(factor);
        if (++zoomTickInBlock >= 10) {
            zoomTickInBlock = 0;
            ++zoomBlock;
        }
    }

    void finish()
    {
        stopTimer();
        stage = Stage::finishing;

        auto& probe = kantus::FrameProbe::get();
        if (probe.isRecording())
            probe.stop();
        const auto& phases = probe.getPhases();

        auto extra = juce::DynamicObject::Ptr(new juce::DynamicObject());
        extra->setProperty("view", viewMode);
        extra->setProperty("width", width);
        extra->setProperty("height", height);

        double scale = 1.0;
        if (const auto* display = juce::Desktop::getInstance().getDisplays()
                                      .getDisplayForRect(window.getScreenBounds()))
            scale = display->scale;
        else if (auto* peer = window.getPeer())
            scale = peer->getPlatformScaleFactor();
        extra->setProperty("scale", scale);

        juce::String renderer = "unknown";
        if (auto* peer = window.getPeer()) {
            const auto engines = peer->getAvailableRenderingEngines();
            const int current = peer->getCurrentRenderingEngine();
            if (juce::isPositiveAndBelow(current, engines.size()))
                renderer = engines[current];
        }
        extra->setProperty("renderer", renderer);

        const auto root = kantus::FrameProbe::toJson(phases, juce::var(extra.get()));
        const auto json = juce::JSON::toString(root, true);
        const auto parent = outFile.getParentDirectory();
        if (! parent.isDirectory())
            parent.createDirectory();
        const bool wrote = outFile.replaceWithText(json);

        bool enoughFrames = true;
        for (const auto& phase : phases) {
            writeConsoleLine(phase.name + ": fps " + juce::String(phase.fps, 1)
                             + ", paint ms p50 " + juce::String(phase.paintMsP50, 2)
                             + " p95 " + juce::String(phase.paintMsP95, 2)
                             + " p99 " + juce::String(phase.paintMsP99, 2)
                             + " max " + juce::String(phase.paintMsMax, 2)
                             + ", slow frames " + juce::String(phase.slowFrames));
            if (phase.frames < 10)
                enoughFrames = false;
        }

        if (! wrote)
            writeConsoleLine("Failed to write frame probe: " + outFile.getFullPathName());

        view.cleanupScreenshotTemp();
        window.setVisible(false);

        const int code = wrote && enoughFrames ? 0 : 1;
        if (auto* app = juce::JUCEApplication::getInstance()) {
            app->setApplicationReturnValue(code);
            app->quit();
        }
    }

    kantus::AudioSession& session;
    kantus::MainComponent& view;
    juce::DocumentWindow& window;
    juce::String viewMode;
    int width = 1280;
    int height = 800;
    double secondsPerPhase = 8.0;
    juce::File outFile;

    Stage stage = Stage::settle;
    double startedMs = 0.0;
    double phaseStartMs = 0.0;
    double lastTickMs = 0.0;
    double playheadSeconds = 0.0;
    double scrollWrapBeat = 0.0;
    int zoomTickInBlock = 0;
    int zoomBlock = 0;
};

} // namespace

class KantusApplication final : public juce::JUCEApplication {
public:
    const juce::String getApplicationName() override { return "Kantus"; }
    const juce::String getApplicationVersion() override { return "0.1.0"; }
    bool moreThanOneInstanceAllowed() override
    {
        const auto args = getCommandLineParameterArray();
        // The scanner worker, the headless command line and the analysis and
        // screenshot modes are separate processes. Without this an open Kantus
        // window makes --self-test, --screenshot and --measure exit silently.
        return args.contains(kantus::PluginScanWorker::workerFlag)
               || args.contains(kantus::PluginScanWorker::harvestFlag)
               || args.contains("--export-capabilities")
               || kantus::isCommandLineRequest(args)
               || kantus::isMcpRequest(args)
               || args.contains("--self-test")
               || args.contains("--self-test-phase5")
               || args.contains("--self-test-phase6")
               || args.contains("--self-test-instruments")
               || args.contains("--self-test-dmd")
               || args.contains("--self-test-renderhash")
               || args.contains("--walk")
               || args.contains("--live-gpu-check")
               || args.contains("--imitate-check")
               || args.contains("--write-check")
               || args.contains("--screenshot")
               || args.contains("--frame-probe")
               || args.contains("--measure")
               || args.contains("--audio-to-midi")
               || args.contains("--perf-bench")
               || args.contains("--evaluate")
               || args.contains("--craft-check")
               || args.contains("--craft-diff")
               || args.contains("--list-devices")
               || args.contains("--audio-status")
               || args.contains("--scan-vst3")
               || args.contains("--melodyne-status")
               || args.contains("--ara-factory")
               || args.contains("--ara-probe")
               || args.contains("--ara-load")
               || args.contains("--sf2-probe")
               || args.contains("--flex-probe");
    }

    void initialise(const juce::String&) override
    {
        KANTUS_ZONE("Startup initialise");

        // Keep a stack trace when a plugin or the engine crashes on shutdown.
        juce::SystemStats::setApplicationCrashHandler([](void*) {
            const auto trace = juce::SystemStats::getStackBacktrace();
            juce::File::getSpecialLocation(juce::File::tempDirectory)
                .getChildFile("kantus-crash.txt")
                .replaceWithText(trace);
        });

        const auto args = getCommandLineParameterArray();

        if (kantus::isMcpRequest(args)) {
            const int code = kantus::runMcpServerStandalone(args);
            setApplicationReturnValue(code);
            quit();
            return;
        }

        if (kantus::isCommandLineRequest(args)) {
            const int code = kantus::runCommandLine(args);
            setApplicationReturnValue(code);
            quit();
            return;
        }

        if (args.contains("--list-devices")) {
            writeConsoleLine(kantus::AudioSession::probeDevicesSilently());
            setApplicationReturnValue(0);
            quit();
            return;
        }

        if (args.contains("--audio-status")) {
            // Opens the saved audio setup for real, unlike --list-devices.
            kantus::AudioSession liveSession(true);
            writeConsoleLine(liveSession.listDevicesReport());
            writeConsoleLine("Active summary: " + liveSession.getActiveDeviceSummary());
            writeConsoleLine("Device report:  " + liveSession.getAudioDeviceReport());
            const bool open = liveSession.getJuceDeviceManager().getCurrentAudioDevice() != nullptr;
            writeConsoleLine(juce::String("Open:           ") + (open ? "yes" : "no"));
            setApplicationReturnValue(open ? 0 : 1);
            quit();
            return;
        }

        if (args.contains("--self-test") || args.contains("--self-test-phase5")
            || args.contains("--self-test-phase6") || args.contains("--self-test-instruments")
            || args.contains("--self-test-dmd")
            || args.contains("--self-test-renderhash")) {
            const int code = runHeadlessSelfTest(args);
            setApplicationReturnValue(code);
            quit();
            return;
        }

#if KANTUS_BUILD_TESTS
        if (args.contains("--walk")) {
            const int code = kantus::tests::runWalkthrough(args);
            setApplicationReturnValue(code);
            quit();
            return;
        }

        if (args.contains("--live-gpu-check") || args.contains("--imitate-check")
            || args.contains("--write-check")) {
            const int code = args.contains("--imitate-check") ? kantus::tests::runImitateCheck(args)
                             : args.contains("--write-check") ? kantus::tests::runWriteCheck(args)
                                                              : kantus::tests::runLiveGpuCheck(args);
            setApplicationReturnValue(code);
            quit();
            return;
        }
#endif

        if (args.contains("--flex-probe")) {
            const int code = runFlexProbe();
            setApplicationReturnValue(code);
            quit();
            return;
        }

        if (args.contains("--sf2-probe")) {
            const int code = runSf2Probe(args);
            setApplicationReturnValue(code);
            quit();
            return;
        }

        if (args.contains("--scan-vst3")) {
            const int code = runVst3ScanCommand();
            setApplicationReturnValue(code);
            quit();
            return;
        }

        if (args.contains("--melodyne-status")) {
            const int code = runMelodyneStatusCommand();
            setApplicationReturnValue(code);
            quit();
            return;
        }

        if (args.contains("--ara-factory")) {
            const int code = runAraFactoryProbe();
            setApplicationReturnValue(code);
            quit();
            return;
        }

        if (args.contains("--ara-probe")) {
            const int code = runAraProbe(args);
            setApplicationReturnValue(code);
            quit();
            return;
        }

        if (args.contains("--ara-load")) {
            const int code = runAraLoadProbe(args);
            setApplicationReturnValue(code);
            quit();
            return;
        }

        if (args.contains(kantus::PluginScanWorker::workerFlag)) {
            const int code = kantus::runVst3ScanWorker(args);
            setApplicationReturnValue(code);
            quit();
            return;
        }

        if (args.contains(kantus::PluginScanWorker::harvestFlag)) {
            const int code = kantus::runVst3HarvestWorker(args);
            setApplicationReturnValue(code);
            quit();
            return;
        }

        if (args.contains("--export-capabilities")) {
            const int code = runExportCapabilitiesCommand(args);
            setApplicationReturnValue(code);
            quit();
            return;
        }

        if (args.contains("--perf-bench")) {
            // P0: the audio, message-thread and UI baseline. Headless; opens no window.
            const int code = kantus::runPerfBench(args, [](const juce::String& line) { writeConsoleLine(line); },
                                                  gitShortHash(findRepoRoot()));
            setApplicationReturnValue(code);
            quit();
            return;
        }

        if (args.contains("--measure")) {
            const int code = runMeasureCommand(args);
            setApplicationReturnValue(code);
            quit();
            return;
        }

        if (args.contains("--audio-to-midi")) {
            const int code = kantus::AudioToMidiBenchmark::runCommand(
                args, [](const juce::String& line) { writeConsoleLine(line); });
            setApplicationReturnValue(code);
            quit();
            return;
        }

        if (args.contains("--craft-check") || args.contains("--craft-diff")) {
            const int code = kantus::craft::runCraftCheckCommand(
                args, [](const juce::String& line) { writeConsoleLine(line); });
            setApplicationReturnValue(code);
            quit();
            return;
        }

        if (args.contains("--evaluate")) {
            const int code = runEvaluateCommand(args);
            setApplicationReturnValue(code);
            quit();
            return;
        }

        const int probeIndex = args.indexOf("--frame-probe");
        if (probeIndex >= 0) {
            if (probeIndex + 1 >= args.size()) {
                writeConsoleLine("Missing path after --frame-probe");
                setApplicationReturnValue(2);
                quit();
                return;
            }

            juce::String viewMode = "arrange";
            const int viewIdx = args.indexOf("--view");
            if (viewIdx >= 0 && viewIdx + 1 < args.size())
                viewMode = args[viewIdx + 1];

            auto parseProbeSize = [&args](const juce::String& flag, int fallback, juce::String& error) {
                const int idx = args.indexOf(flag);
                if (idx < 0)
                    return fallback;
                if (idx + 1 >= args.size()) {
                    error = "Missing value after " + flag;
                    return 0;
                }
                const auto text = args[idx + 1].trim();
                if (text.isEmpty() || ! text.containsOnly("0123456789")) {
                    error = flag + " must be a positive integer, got '" + text + "'";
                    return 0;
                }
                const auto value = text.getLargeIntValue();
                if (value <= 0 || value > 8192) {
                    error = flag + " must be at most 8192";
                    return 0;
                }
                return static_cast<int>(value);
            };

            juce::String parseError;
            const int probeWidth = parseProbeSize("--width", 1280, parseError);
            const int probeHeight = parseProbeSize("--height", 800, parseError);

            double probeSeconds = 8.0;
            const int secondsIdx = args.indexOf("--seconds");
            if (secondsIdx >= 0) {
                if (secondsIdx + 1 >= args.size()) {
                    parseError = "Missing value after --seconds";
                } else {
                    const auto text = args[secondsIdx + 1].trim();
                    if (text.isEmpty() || ! text.containsOnly("0123456789.")) {
                        parseError = "--seconds must be a positive number, got '" + text + "'";
                    } else {
                        probeSeconds = text.getDoubleValue();
                        if (probeSeconds <= 0.0 || probeSeconds > 3600.0)
                            parseError = "--seconds must be between 0 and 3600";
                    }
                }
            }

            if (parseError.isNotEmpty()) {
                writeConsoleLine(parseError);
                setApplicationReturnValue(2);
                quit();
                return;
            }

            frameProbeSandbox = std::make_unique<kantus::AppPaths::ScopedTestSandbox>();
            session = std::make_unique<kantus::AudioSession>(false);
            auto view = std::make_unique<kantus::MainComponent>(*session, kantus::Appearance::dark);
            auto* viewPtr = view.get();
            viewPtr->configureForScreenshotView(viewMode);

            auto probeWindow = std::make_unique<FrameProbeWindow>(
                "Kantus Frame Probe",
                kantus::NormaLookAndFeel::colour(
                    kantus::paletteFor(kantus::Appearance::dark).theme.surface_chrome));
            probeWindow->setUsingNativeTitleBar(true);
            probeWindow->setContentOwned(view.release(), true);
            probeWindow->setContentComponentSize(probeWidth, probeHeight);
            probeWindow->centreWithSize(probeWindow->getWidth(), probeWindow->getHeight());
            probeWindow->setVisible(true);
            frameProbeWindow = std::move(probeWindow);

            const juce::File outFile = juce::File::getCurrentWorkingDirectory().getChildFile(
                args[probeIndex + 1]);
            frameProbeRunner = std::make_unique<FrameProbeRunner>(*session, *viewPtr, *frameProbeWindow,
                                                                  viewMode, probeWidth, probeHeight,
                                                                  probeSeconds, outFile);
            frameProbeRunner->begin();
            return;
        }

        const int shotIndex = args.indexOf("--screenshot");
        if (shotIndex >= 0) {
            if (shotIndex + 1 >= args.size()) {
                writeConsoleLine("Missing path after --screenshot");
                setApplicationReturnValue(2);
                quit();
                return;
            }
            juce::String viewMode = "arrange";
            const int viewIdx = args.indexOf("--view");
            if (viewIdx >= 0 && viewIdx + 1 < args.size())
                viewMode = args[viewIdx + 1];

            kantus::Appearance appearance = kantus::Appearance::dark;
            const int appearanceIdx = args.indexOf("--appearance");
            if (appearanceIdx >= 0 && appearanceIdx + 1 < args.size())
                appearance = kantus::appearanceFromName(args[appearanceIdx + 1]);

            // A picture reads nothing of the user's and leaves nothing behind.
            const kantus::AppPaths::ScopedTestSandbox sandbox;

            float scale = 1.0f;
            const int scaleIdx = args.indexOf("--scale");
            if (scaleIdx >= 0 && scaleIdx + 1 < args.size())
                scale = juce::jlimit(1.0f, 4.0f, args[scaleIdx + 1].getFloatValue());

            // Reject malformed sizes before any component or image is allocated, and cap both the
            // per-axis size and the scaled pixel count so a typo cannot exhaust memory.
            auto parseSize = [&args](const juce::String& flag, int fallback, int minimum,
                                     juce::String& error) {
                const int idx = args.indexOf(flag);
                if (idx < 0)
                    return fallback;

                if (idx + 1 >= args.size()) {
                    error = "Missing value after " + flag;
                    return 0;
                }

                const auto text = args[idx + 1].trim();
                if (text.isEmpty() || ! text.containsOnly("0123456789")) {
                    error = flag + " must be a positive integer, got '" + text + "'";
                    return 0;
                }

                const auto value = text.getLargeIntValue();
                if (value < minimum) {
                    error = flag + " must be at least " + juce::String(minimum);
                    return 0;
                }
                if (value > 8192) {
                    error = flag + " must be at most 8192";
                    return 0;
                }

                return static_cast<int>(value);
            };

            juce::String sizeError;
            int shotWidth = parseSize("--width", 1440, 1024, sizeError);
            int shotHeight = parseSize("--height", 900, 680, sizeError);

            if (sizeError.isEmpty()) {
                const auto scaledPixels = static_cast<juce::int64>(shotWidth)
                                          * static_cast<juce::int64>(shotHeight)
                                          * static_cast<juce::int64>(scale * scale);
                if (scaledPixels > 64000000)
                    sizeError = "--width/--height/--scale request " + juce::String(scaledPixels)
                                + " pixels; the limit is 64000000";
            }

            if (sizeError.isNotEmpty()) {
                writeConsoleLine(sizeError);
                setApplicationReturnValue(2);
                quit();
                return;
            }

            const juce::File outFile = juce::File::getCurrentWorkingDirectory().getChildFile(args[shotIndex + 1]);
            session = std::make_unique<kantus::AudioSession>(false);
            auto view = std::make_unique<kantus::MainComponent>(*session, appearance);
            view->configureForScreenshotView(viewMode);

            const int menuIdx = args.indexOf("--menu");
            const juce::String menuName = (menuIdx >= 0 && menuIdx + 1 < args.size())
                                              ? args[menuIdx + 1]
                                              : juce::String("File");
            if (viewMode.equalsIgnoreCase("menu"))
                view->setMenuPreviewForScreenshot(menuName);

            const bool ok = view->renderToPng(outFile, shotWidth, shotHeight, scale);
            view->cleanupScreenshotTemp();
            view.reset();
            session.reset();
            writeConsoleLine(ok ? ("Wrote screenshot (" + viewMode + "): " + outFile.getFullPathName())
                                : ("Failed to write screenshot: " + outFile.getFullPathName()));
            setApplicationReturnValue(ok ? 0 : 1);
            quit();
            return;
        }

        session = std::make_unique<kantus::AudioSession>(true);
        mainWindow = std::make_unique<MainWindow>(getApplicationName(), *session);

        if (auto* content = dynamic_cast<kantus::MainComponent*>(mainWindow->getContentComponent()))
            content->loadSavedKeyMappings();

        loopbackServer = std::make_unique<kantus::LoopbackServer>(*session);

        if (! loopbackServer->start())
            loopbackServer.reset();

        if (auto* content = dynamic_cast<kantus::MainComponent*>(mainWindow->getContentComponent()))
            content->setLoopbackServer(loopbackServer.get());

        // Komites Live starts with the app (Settings > startAtLaunch, on by default); only this
        // normal launch allows it, so self-tests and screenshots never start Python.
        if (auto* komites = session->getKomitesService())
            komites->allowAutoStart();

    }

    void shutdown() override
    {
        // The song is saved by now. Whatever does not let go must not keep the next Kantus from starting.
        kantus::ExitGuard::closeWithin(40000);

        frameProbeRunner.reset();
        frameProbeWindow.reset();

        if (loopbackServer != nullptr)
            loopbackServer->stop();

        loopbackServer.reset();
        mainWindow.reset();

        // Agents served over loopback leave a CommandService bound to this session in
        // the MCP state map; drop it while the session is still alive.
        if (session != nullptr)
            kantus::resetMcpProtocolState(*session);

        session.reset();
        frameProbeSandbox.reset();
        kantus::komites::KomitesEngineClient::drainCleanupForShutdown();
    }

    void systemRequestedQuit() override
    {
        if (mainWindow != nullptr)
            if (auto* content = dynamic_cast<kantus::MainComponent*>(mainWindow->getContentComponent())) {
                if (content->getCommandRegistry().invoke("kantus.file.quit"))
                    return;
                content->requestApplicationQuit();
                return;
            }

        quit();
    }

    class MainWindow final : public juce::DocumentWindow {
    public:
        MainWindow(const juce::String& name,
                   kantus::AudioSession& session,
                   kantus::AppearanceChoice choice = kantus::appearance_settings::loadUserChoice())
            : MainWindow(name, session, choice,
                         kantus::appearance_settings::resolve(choice,
                                                              kantus::appearance_settings::isSystemDark()))
        {
        }

        MainWindow(const juce::String& name,
                   kantus::AudioSession& session,
                   kantus::AppearanceChoice choice,
                   kantus::Appearance appearance)
            : DocumentWindow(name,
                             kantus::NormaLookAndFeel::colour(
                                 kantus::paletteFor(appearance).theme.surface_chrome),
                             DocumentWindow::allButtons)
        {
            KANTUS_ZONE("Startup main window");
            setUsingNativeTitleBar(true);
            setContentOwned(new kantus::MainComponent(session, choice), true);
            setResizable(true, true);
            setResizeLimits(1024, 680, 7680, 4320);
            centreWithSize(1440, 900);
            setVisible(true);
            // View > Appearance (default System) also sets the native title bar.
            kantus::window_chrome::setTitleBarDark(*this, kantus::isDarkAppearance(appearance));

            if (auto* content = dynamic_cast<kantus::MainComponent*>(getContentComponent())) {
                content->startEmptySong();
                content->checkForRecoveryOnStartup();
#if ! KANTUS_BUILD_TESTS
                content->reopenLastProjectOnStartup();
#endif
            }
        }

        void closeButtonPressed() override
        {
            // The workspace owns the unsaved changes prompt (Save / Do not save / Cancel).
            if (auto* content = dynamic_cast<kantus::MainComponent*>(getContentComponent())) {
                if (content->getCommandRegistry().invoke("kantus.file.quit"))
                    return;
                content->requestApplicationQuit();
                return;
            }

            JUCEApplication::getInstance()->systemRequestedQuit();
        }

    private:
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainWindow)
    };

private:
    std::unique_ptr<kantus::AudioSession> session;
    std::unique_ptr<kantus::LoopbackServer> loopbackServer;
    std::unique_ptr<MainWindow> mainWindow;
    std::unique_ptr<FrameProbeWindow> frameProbeWindow;
    std::unique_ptr<FrameProbeRunner> frameProbeRunner;
    std::unique_ptr<kantus::AppPaths::ScopedTestSandbox> frameProbeSandbox;
};

START_JUCE_APPLICATION(KantusApplication)
