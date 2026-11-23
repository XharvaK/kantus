#include "tests/W0SelfTests.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/MasterLimiterProcessor.h"
#include "engine/AudioSession.h"
#include "engine/AudioDeviceSettings.h"
#include "engine/LowLatencyMigration.h"
#include "engine/LibraryCatalog.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "engine/SessionSafety.h"
#include "engine/SessionStateSerializer.h"
#include "ui/MainComponent.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <cmath>
#include <array>
#include <memory>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kTrimTestSampleRate = 48000.0;

/** Test-only plugin with a real reported latency and an audible gain change.
    Low Latency Mode bypasses it, which must not leak into saved projects or renders. */
class TestGainLatencyPlugin final : public te::Plugin {
public:
    static const char* xmlTypeName;

    static juce::ValueTree create()
    {
        juce::ValueTree v(te::IDs::PLUGIN);
        v.setProperty(te::IDs::type, xmlTypeName, nullptr);
        return v;
    }

    explicit TestGainLatencyPlugin(te::PluginCreationInfo info)
        : te::Plugin(info)
    {
    }

    juce::String getName() const override { return "Test Gain Latency"; }
    juce::String getPluginType() override { return xmlTypeName; }
    juce::String getShortName(int) override { return "TGL"; }
    juce::String getVendor() override { return "Kantus Tests"; }
    juce::String getSelectableDescription() override { return "Test Gain Latency Plugin"; }
    BusLayout getBusses() const override { return BusLayout::singleStereoInOut(); }
    int getNumOutputChannelsGivenInputs(int channels) override { return juce::jlimit(1, 2, channels); }
    double getLatencySeconds() override { return 0.020; }

    void initialise(const te::PluginInitialisationInfo&) override {}
    void deinitialise() override {}
    void reset() override {}

    void applyToBuffer(const te::PluginRenderContext& fc) override
    {
        if (fc.destBuffer == nullptr || !isEnabled())
            return;

        fc.destBuffer->applyGain(fc.bufferStartSample, fc.bufferNumSamples, 0.5f);
    }
};

const char* TestGainLatencyPlugin::xmlTypeName = "kantusTestGainLatency";

bool writeTestToneWav(const juce::File& file, float freqHz, double durationSec)
{
    const int numSamples = static_cast<int>(kTrimTestSampleRate * durationSec);
    juce::AudioBuffer<float> buffer(2, numSamples);
    const double twoPi = juce::MathConstants<double>::twoPi;

    for (int i = 0; i < numSamples; ++i) {
        const float sample = 0.25f * static_cast<float>(
            std::sin(twoPi * static_cast<double>(freqHz) * static_cast<double>(i) / kTrimTestSampleRate));
        buffer.setSample(0, i, sample);
        buffer.setSample(1, i, sample);
    }

    file.deleteFile();
    auto fileStream = file.createOutputStream();
    if (fileStream == nullptr || !fileStream->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(fileStream));
    juce::WavAudioFormat wav;
    auto writer = wav.createWriterFor(stream,
                                      juce::AudioFormatWriterOptions()
                                          .withSampleRate(kTrimTestSampleRate)
                                          .withNumChannels(2)
                                          .withBitsPerSample(24));
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
}

std::unique_ptr<juce::AudioBuffer<float>> readWav(const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();

    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (reader == nullptr || reader->lengthInSamples <= 0)
        return {};

    auto buffer = std::make_unique<juce::AudioBuffer<float>>(
        static_cast<int>(reader->numChannels), static_cast<int>(reader->lengthInSamples));
    if (!reader->read(buffer.get(), 0, buffer->getNumSamples(), 0, true, true))
        return {};

    return buffer;
}

bool buffersMatch(const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
{
    if (a.getNumChannels() != b.getNumChannels() || a.getNumSamples() != b.getNumSamples())
        return false;

    for (int ch = 0; ch < a.getNumChannels(); ++ch) {
        for (int i = 0; i < a.getNumSamples(); ++i) {
            if (std::abs(a.getSample(ch, i) - b.getSample(ch, i)) > 1.0e-7f)
                return false;
        }
    }

    return true;
}

void disablePluginWithoutUndo(te::Plugin& plugin)
{
    plugin.state.setProperty(te::IDs::enabled, false, nullptr);
}

bool anyPluginDisabled(const te::Edit& edit)
{
    for (auto* plugin : te::getAllPlugins(edit, true)) {
        if (plugin != nullptr && !plugin->isEnabled())
            return true;
    }
    return false;
}

float peakDb(const juce::AudioBuffer<float>& buffer)
{
    float peak = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        peak = std::max(peak, buffer.getMagnitude(ch, 0, buffer.getNumSamples()));

    return juce::Decibels::gainToDecibels(peak, -100.0f);
}

float truePeak4x(const juce::AudioBuffer<float>& buffer)
{
    float peak = 0.0f;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
        const auto* samples = buffer.getReadPointer(ch);
        const int numSamples = buffer.getNumSamples();
        for (int i = 1; i < numSamples; ++i) {
            const float xm2 = samples[std::max(0, i - 3)];
            const float xm1 = samples[std::max(0, i - 2)];
            const float x0 = samples[i - 1];
            const float x1 = samples[i];

            for (int step = 1; step <= 3; ++step) {
                const float t = static_cast<float>(step) * 0.25f;
                const float t2 = t * t;
                const float t3 = t2 * t;
                const float value = 0.5f * ((2.0f * x0)
                                            + (-xm1 + x1) * t
                                            + (2.0f * xm1 - 5.0f * x0 + 4.0f * x1 - xm2) * t2
                                            + (-xm1 + 3.0f * x0 - 3.0f * x1 + xm2) * t3);
                peak = std::max(peak, std::abs(value));
            }
        }
    }
    return peak;
}

juce::File findRepoFile(const juce::String& relativePath)
{
    auto dir = juce::File::getCurrentWorkingDirectory();
    for (int i = 0; i < 6; ++i) {
        const auto candidate = dir.getChildFile(relativePath);
        if (candidate.exists())
            return candidate;
        dir = dir.getParentDirectory();
    }
    return {};
}

bool sourceTreeContains(const juce::String& needle, const juce::String& skipRelativePath = {})
{
    const auto srcDir = findRepoFile("src");
    if (!srcDir.isDirectory())
        return false;

    const auto files = srcDir.findChildFiles(juce::File::findFiles | juce::File::ignoreHiddenFiles,
                                             true, "*.cpp;*.h;*.hpp");
    for (const auto& file : files) {
        if (skipRelativePath.isNotEmpty()
            && file.getRelativePathFrom(srcDir).replaceCharacter('\\', '/').startsWith(skipRelativePath))
            continue;

        if (file.loadFileAsString().contains(needle))
            return true;
    }

    return false;
}

bool fileContains(const juce::String& relativePath, const juce::String& needle)
{
    const auto file = findRepoFile(relativePath);
    return file.existsAsFile() && file.loadFileAsString().contains(needle);
}

bool processMidiBlock(StarterInstrumentPlugin& instrument,
                      const juce::MidiMessage& message,
                      juce::AudioBuffer<float>* output = nullptr)
{
    constexpr int blockSize = 256;
    juce::AudioBuffer<float> buffer(2, blockSize);
    buffer.clear();
    te::MidiMessageArray midi;
    midi.addMidiMessage(message, 0.0, {});
    const auto range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                     te::TimePosition::fromSeconds(0.05));
    te::PluginRenderContext context(&buffer, 0, blockSize, &midi, 0.0, range,
                                    true, false, false, false);
    instrument.applyToBuffer(context);
    if (output != nullptr)
        *output = std::move(buffer);
    return true;
}

bool createToneClip(ProjectController& controller, te::Edit& edit, const juce::File& toneFile)
{
    juce::ignoreUnused(edit);
    auto* track = controller.addAudioTrack("Tone Bed");
    if (track == nullptr || !toneFile.existsAsFile())
        return false;

    track->insertWaveClip("Tone",
                          toneFile,
                          te::ClipPosition { { te::TimePosition::fromSeconds(0.0),
                                               te::TimePosition::fromSeconds(0.5) },
                                             {} },
                          false);
    return true;
}

} // namespace

void runW0SelfTests(AudioSession& session,
                    const juce::File& testRoot,
                    const std::function<void(const juce::String&, bool)>& check)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();
    auto& host = session.getPluginHostManager();
    auto& safety = session.getSessionSafety();

    testRoot.createDirectory();

    session.getEngine().getPluginManager().createBuiltInType<TestGainLatencyPlugin>();

    //==============================================================================
    // Item 1: Low Latency Mode must stay runtime-only.
    {
        auto* track = controller.addAudioTrack("LLM Save State");
        auto pluginPtr = (track != nullptr)
                             ? host.insertBuiltInOnTrack(*track, TestGainLatencyPlugin::xmlTypeName)
                             : te::Plugin::Ptr{};
        auto* testPlugin = dynamic_cast<TestGainLatencyPlugin*>(pluginPtr.get());
        if (testPlugin != nullptr)
            testPlugin->state.setProperty(te::IDs::enabled, true, nullptr);

        safety.markClean();
        const bool cleanBefore = !safety.isDirty();

        host.setLowLatencyMode(edit, true, 0.005);
        const bool bypassed = host.isLowLatencyModeEnabled()
                              && host.getBypassedPluginCount() >= 1
                              && testPlugin != nullptr
                              && !testPlugin->isEnabled();
        const bool cleanAfterToggle = !safety.isDirty();

        const juce::File bundle = testRoot.getChildFile("LLMState.kantus");
        const bool saved = controller.saveProjectBundle(bundle);

        bool enabledAfterReload = false;
        if (auto reloaded = controller.loadProjectBundle(bundle)) {
            for (auto* plugin : te::getAllPlugins(*reloaded, true)) {
                if (plugin != nullptr && plugin->getPluginType() == TestGainLatencyPlugin::xmlTypeName)
                    enabledAfterReload = plugin->isEnabled();
            }
        }

        const bool stillBypassedAfterSave = testPlugin == nullptr || !testPlugin->isEnabled();
        host.setLowLatencyMode(edit, false);
        if (testPlugin != nullptr) {
            const bool restored = testPlugin->isEnabled();
            testPlugin->deleteFromParent();
            juce::ignoreUnused(restored);
        }

        check("LowLatency_ToggleDoesNotChangeSavedPluginState",
              cleanBefore && bypassed && cleanAfterToggle && saved
                  && enabledAfterReload && stillBypassedAfterSave);
    }

    {
        auto* track = controller.addAudioTrack("LLM Render");
        const juce::File tone = testRoot.getChildFile("LLMRenderTone.wav");
        const bool toneOk = writeTestToneWav(tone, 330.0f, 1.0);
        if (toneOk && track != nullptr) {
            track->insertWaveClip("LLM Tone",
                                  tone,
                                  te::ClipPosition { { te::TimePosition::fromSeconds(0.0),
                                                       te::TimePosition::fromSeconds(0.5) },
                                                     {} },
                                  false);
        }

        host.insertBuiltInOnTrack(*track, TestGainLatencyPlugin::xmlTypeName);
        const auto range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                         te::TimePosition::fromSeconds(0.4));
        const juce::File dry = testRoot.getChildFile("LLMDry.wav");
        const juce::File wet = testRoot.getChildFile("LLMWet.wav");

        host.setLowLatencyMode(edit, false);
        const bool dryOk = controller.exportWav(dry, range);

        host.setLowLatencyMode(edit, true, 0.005);
        const bool bypassedDuringMode = host.getBypassedPluginCount() >= 1;
        const bool wetOk = controller.exportWav(wet, range);
        const bool restoredAfterRender = host.isLowLatencyModeEnabled()
                                         && host.getBypassedPluginCount() >= 1;

        bool sameAudio = false;
        if (dryOk && wetOk) {
            auto a = readWav(dry);
            auto b = readWav(wet);
            sameAudio = a != nullptr && b != nullptr && buffersMatch(*a, *b);
        }

        host.setLowLatencyMode(edit, false);
        check("LowLatency_ForcedOffDuringRender",
              toneOk && dryOk && bypassedDuringMode && wetOk && sameAudio && restoredAfterRender);
    }

    // Audit32 4.2: an async export holds the Low Latency bypass suspended from the message
    // thread, and the render guard inside the worker only nests, so the worker never writes
    // plugin state. Completion and cancel both restore the bypass on the message thread.
    {
        auto* track = controller.addAudioTrack("Audit32 4.2 Export Bypass");
        const juce::File tone = testRoot.getChildFile("Audit32ExportBypassTone.wav");
        const bool toneOk = writeTestToneWav(tone, 330.0f, 2.0);
        if (toneOk && track != nullptr) {
            track->insertWaveClip("Audit32 Bypass Tone",
                                  tone,
                                  te::ClipPosition { { te::TimePosition::fromSeconds(0.0),
                                                       te::TimePosition::fromSeconds(2.0) },
                                                     {} },
                                  false);
        }

        auto pluginPtr = track != nullptr
                             ? host.insertBuiltInOnTrack(*track, TestGainLatencyPlugin::xmlTypeName)
                             : te::Plugin::Ptr{};
        auto* latencyPlugin = dynamic_cast<TestGainLatencyPlugin*>(pluginPtr.get());
        if (latencyPlugin != nullptr)
            latencyPlugin->state.setProperty(te::IDs::enabled, true, nullptr);

        ProjectController::ExportOptions options;
        options.range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                      te::TimePosition::fromSeconds(1.5));
        auto* mm = juce::MessageManager::getInstance();

        host.setLowLatencyMode(edit, true, 0.005);
        const bool bypassedBeforeExport = host.getBypassedPluginCount() >= 1;
        host.resetLowLatencyBypassStatsForTest();

        const juce::File output = testRoot.getChildFile("Audit32ExportBypass.wav");
        bool completed = false;
        ProjectController::ExportResult asyncResult;
        const bool started = controller.exportWavAsync(output, options,
                                                       [&](const ProjectController::ExportResult& result) {
                                                           completed = true;
                                                           asyncResult = result;
                                                       });

        const bool suspendedDuringExport = started
                                           && host.isLowLatencyBypassSuspended()
                                           && host.getLowLatencyBypassSuspendDepthForTest() >= 1
                                           && host.getLowLatencyBypassStateWriteCountForTest() == 1
                                           && host.didLastLowLatencyBypassStateWriteRunOnMessageThreadForTest()
                                           && latencyPlugin != nullptr
                                           && latencyPlugin->isEnabled();

        const auto deadline = juce::Time::getMillisecondCounter() + 30000;
        while (!completed && juce::Time::getMillisecondCounter() < deadline)
            mm->runDispatchLoopUntil(20);
        while (controller.isExportRunning() && juce::Time::getMillisecondCounter() < deadline)
            mm->runDispatchLoopUntil(20);

        const bool restoredAfterCompletion = completed && asyncResult.success
                                             && !host.isLowLatencyBypassSuspended()
                                             && host.getLowLatencyBypassSuspendDepthForTest() == 0
                                             && host.getLowLatencyBypassStateWriteCountForTest() == 2
                                             && host.didLastLowLatencyBypassStateWriteRunOnMessageThreadForTest()
                                             && latencyPlugin != nullptr
                                             && !latencyPlugin->isEnabled();

        check("Audit32 4.2 async export suspends the bypass once and restores it on the message thread"
                  + (started && suspendedDuringExport && restoredAfterCompletion
                         ? juce::String()
                         : juce::String(" started=") + juce::String(static_cast<int>(started))
                               + " suspended=" + juce::String(static_cast<int>(suspendedDuringExport))
                               + " depth=" + juce::String(host.getLowLatencyBypassSuspendDepthForTest())
                               + " writes=" + juce::String(host.getLowLatencyBypassStateWriteCountForTest())
                               + " restored=" + juce::String(static_cast<int>(restoredAfterCompletion))
                               + " success=" + juce::String(static_cast<int>(asyncResult.success))),
              toneOk && bypassedBeforeExport && started && suspendedDuringExport
                  && restoredAfterCompletion);

        // Cancel path: the worker is stopped through its exit status, so its render task is
        // handed to the message thread as well. The bypass must still come back exactly once.
        host.setLowLatencyMode(edit, true, 0.005);
        host.resetLowLatencyBypassStatsForTest();

        const juce::File cancelledOutput = testRoot.getChildFile("Audit32ExportBypassCancel.wav");
        bool cancelCompleted = false;
        const bool cancelStarted = controller.exportWavAsync(cancelledOutput, options,
                                                             [&](const ProjectController::ExportResult&) {
                                                                 cancelCompleted = true;
                                                             });
        const bool suspendedBeforeCancel = cancelStarted && host.isLowLatencyBypassSuspended();

        controller.cancelExport();
        controller.cancelAndWaitForExport();

        const bool restoredAfterCancel = !host.isLowLatencyBypassSuspended()
                                         && host.getLowLatencyBypassSuspendDepthForTest() == 0
                                         && host.getLowLatencyBypassStateWriteCountForTest() == 2
                                         && host.didLastLowLatencyBypassStateWriteRunOnMessageThreadForTest()
                                         && latencyPlugin != nullptr
                                         && !latencyPlugin->isEnabled();

        // A pending delivery callback is dropped after the cancel rotates the liveness token,
        // so it can never resume the bypass a second time.
        const auto settleDeadline = juce::Time::getMillisecondCounter() + 500;
        while ((!cancelCompleted || controller.isExportRunning())
               && juce::Time::getMillisecondCounter() < settleDeadline) {
            mm->runDispatchLoopUntil(20);
        }

        const bool stillRestored = !host.isLowLatencyBypassSuspended()
                                   && host.getLowLatencyBypassSuspendDepthForTest() == 0
                                   && host.getLowLatencyBypassStateWriteCountForTest() == 2;

        host.setLowLatencyMode(edit, false);
        if (pluginPtr != nullptr)
            pluginPtr->deleteFromParent();

        check("Audit32 4.2 a cancelled async export restores the bypass on the message thread",
              toneOk && cancelStarted && suspendedBeforeCancel && restoredAfterCancel && stillRestored
                  && ! cancelCompleted);
    }

    {
        auto* track = controller.addAudioTrack("LLM Legacy");
        auto firstPtr = (track != nullptr)
                            ? host.insertBuiltInOnTrack(*track, TestGainLatencyPlugin::xmlTypeName)
                            : te::Plugin::Ptr{};
        auto secondPtr = (track != nullptr)
                             ? host.insertBuiltInOnTrack(*track, TestGainLatencyPlugin::xmlTypeName)
                             : te::Plugin::Ptr{};
        if (firstPtr != nullptr)
            disablePluginWithoutUndo(*firstPtr);
        if (secondPtr != nullptr)
            disablePluginWithoutUndo(*secondPtr);
        edit.state.removeProperty(LowLatencyMigration::getVersionProperty(), nullptr);

        const auto notice = LowLatencyMigration::scan(edit);
        const bool foundBoth = notice.pluginIds.size() == 2 && notice.pluginNames.size() == 2;
        const bool versionBefore = LowLatencyMigration::getFixVersion(edit) == 0;

        const bool reEnabled = LowLatencyMigration::reEnableAll(edit, notice);
        const bool allEnabled = !anyPluginDisabled(edit);
        const bool oneUndoStep = edit.getUndoManager().canUndo()
                                 && edit.getUndoManager().getUndoDescription()
                                        .containsIgnoreCase("Re-enable");

        if (edit.getUndoManager().canUndo())
            edit.undo();
        const bool undoRestoresDisabled = firstPtr == nullptr || !firstPtr->isEnabled();

        LowLatencyMigration::markFixed(edit);
        const bool versionAfter = LowLatencyMigration::getFixVersion(edit)
                                  == LowLatencyMigration::currentVersion;
        const auto secondScan = LowLatencyMigration::scan(edit);

        if (firstPtr != nullptr)
            firstPtr->deleteFromParent();
        if (secondPtr != nullptr)
            secondPtr->deleteFromParent();

        check("LowLatency_LegacyProjectNotice",
              foundBoth && versionBefore && reEnabled && allEnabled && oneUndoStep
                  && undoRestoresDisabled && versionAfter && !secondScan.shouldShow());
    }

    //==============================================================================
    // Item 10: stateRevision must follow ProjectController edits and undo/redo.
    {
        auto& undoManager = edit.getUndoManager();
        auto flushUndoChanges = [&undoManager] { undoManager.dispatchPendingMessages(); };

        const auto revStart = session.getStateRevision();
        auto* revisionTrack = controller.addAudioTrack("Revision Probe");
        flushUndoChanges();
        const auto revAfterTrack = session.getStateRevision();
        const bool trackBumped = revAfterTrack > revStart;

        auto eqPlugin = (revisionTrack != nullptr)
                            ? host.insertBuiltInOnTrack(*revisionTrack, "kantusChannelEq")
                            : te::Plugin::Ptr{};
        flushUndoChanges();
        const auto revAfterPlugin = session.getStateRevision();
        const bool pluginBumped = revAfterPlugin > revAfterTrack;

        controller.undo();
        flushUndoChanges();
        const auto revAfterUndo = session.getStateRevision();
        const bool undoBumped = revAfterUndo > revAfterPlugin;

        controller.redo();
        flushUndoChanges();
        const auto revAfterRedo = session.getStateRevision();
        const bool redoBumped = revAfterRedo > revAfterUndo;

        check("State_RevisionBumpsOnProjectControllerEdit",
              revisionTrack != nullptr && trackBumped && pluginBumped && undoBumped && redoBumped);
    }

    //==============================================================================
    // Item 13: master insert resolves by the explicit safety limiter role.
    {
        auto localEdit = te::Edit::createSingleTrackEdit(session.getEngine());
        bool roleMigrationOk = false;
        bool insertBeforeLimiter = false;

        if (localEdit != nullptr) {
            auto safetyPlugin = host.insertBuiltInOnMaster(*localEdit, ChannelDynamicsPlugin::xmlTypeName);
            if (safetyPlugin != nullptr) {
                PluginHostManager::tagSafetyLimiter(*safetyPlugin);
                auto& master = localEdit->getMasterPluginList();
                const int safetyIndex = master.getPlugins().indexOf(safetyPlugin.get());

                auto extra = host.insertBuiltInOnMaster(*localEdit, ChannelDynamicsPlugin::xmlTypeName,
                                                       safetyIndex + 1);
                auto eq = host.insertBuiltInOnMaster(*localEdit, "kantusChannelEq");
                const int eqIndex = (eq != nullptr) ? master.getPlugins().indexOf(eq.get()) : -1;

                insertBeforeLimiter = safetyIndex >= 0 && extra != nullptr
                                      && eqIndex == safetyIndex
                                      && PluginHostManager::isSafetyLimiter(*safetyPlugin);
            }

            auto legacyEdit = te::Edit::createSingleTrackEdit(session.getEngine());
            if (legacyEdit != nullptr) {
                auto legacyDyn = host.insertBuiltInOnMaster(*legacyEdit, ChannelDynamicsPlugin::xmlTypeName);
                const int tagged = PluginHostManager::tagLegacySafetyLimiter(*legacyEdit);
                roleMigrationOk = legacyDyn != nullptr && tagged == 1
                                  && PluginHostManager::isSafetyLimiter(*legacyDyn);
            }
        }

        check("Master_InsertGoesBeforeSafetyLimiterEvenWithExtraDynamics", insertBeforeLimiter);
        check("Master_LegacySafetyLimiterTagged", roleMigrationOk);
    }

    //==============================================================================
    // Item 12: lookahead master limiter with a true-peak ceiling.
    {
        auto pluginPtr = edit.getPluginCache().createNewPlugin(MasterLimiterPlugin::xmlTypeName, {});
        auto* limiter = dynamic_cast<MasterLimiterPlugin*>(pluginPtr.get());
        bool limitedOk = false;
        bool latencyOk = false;

        if (limiter != nullptr) {
            MasterLimiterPlugin::Params params;
            params.ceilingDb = -1.0f;
            params.lookaheadMs = 2.0f;
            params.releaseMs = 80.0f;
            limiter->setParams(params);

            const te::PluginInitialisationInfo initInfo {
                te::TimePosition::fromSeconds(0.0), 48000.0, 256
            };
            limiter->baseClassInitialise(initInfo);

            constexpr int numSamples = 4800;
            juce::AudioBuffer<float> buffer(2, numSamples);
            const double twoPi = juce::MathConstants<double>::twoPi;
            for (int i = 0; i < numSamples; ++i) {
                const float value = 0.95f * static_cast<float>(
                    std::sin(twoPi * 997.0 * static_cast<double>(i) / 48000.0));
                buffer.setSample(0, i, value);
                buffer.setSample(1, i, value);
            }

            te::MidiMessageArray midi;
            const auto range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                             te::TimePosition::fromSeconds(0.1));
            te::PluginRenderContext context(&buffer, 0, numSamples, &midi, 0.0, range,
                                            true, false, false, false);
            limiter->applyToBuffer(context);

            const float ceiling = juce::Decibels::decibelsToGain(-1.0f);
            const float measured = truePeak4x(buffer);
            limitedOk = measured <= ceiling + 0.006f;

            const double latency = limiter->getLatencySeconds();
            const int latencySamples = static_cast<int>(std::lround(latency * 48000.0));
            latencyOk = latency >= 0.001 && latency <= 0.005
                        && latencySamples >= 48 && latencySamples <= 240;

            limiter->baseClassDeinitialise();
        }

        check("MasterLimiter_TruePeakBelowCeiling", limitedOk);
        check("MasterLimiter_ReportsLatency", latencyOk);
        if (pluginPtr != nullptr)
            pluginPtr->deleteFromParent();
    }

    // Audit32 1.12: changing lookahead between blocks never reallocates the delay buffers.
    {
        auto pluginPtr = edit.getPluginCache().createNewPlugin(MasterLimiterPlugin::xmlTypeName, {});
        auto* limiter = dynamic_cast<MasterLimiterPlugin*>(pluginPtr.get());
        bool ok = false;

        if (limiter != nullptr) {
            MasterLimiterPlugin::Params params;
            params.ceilingDb = -1.0f;
            params.lookaheadMs = 2.0f;
            params.releaseMs = 80.0f;
            limiter->setParams(params);
            limiter->baseClassInitialise({ te::TimePosition::fromSeconds(0.0), 48000.0, 256 });

            const auto pointers = limiter->getBufferPointersForTest();
            const auto capacity = limiter->getBufferCapacityForTest();

            auto process = [limiter](float amplitude) {
                juce::AudioBuffer<float> buffer(2, 512);

                for (int i = 0; i < buffer.getNumSamples(); ++i) {
                    const auto value = amplitude * std::sin(juce::MathConstants<float>::twoPi * 997.0f
                                                            * static_cast<float>(i) / 48000.0f);
                    buffer.setSample(0, i, value);
                    buffer.setSample(1, i, value);
                }

                te::MidiMessageArray midi;
                const auto range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                                 te::TimePosition::fromSeconds(0.02));
                te::PluginRenderContext context(&buffer, 0, 512, &midi, 0.0, range,
                                                true, false, false, false);
                limiter->applyToBuffer(context);

                bool finite = true;

                for (int channel = 0; channel < 2; ++channel)
                    for (int i = 0; i < buffer.getNumSamples(); ++i)
                        finite = finite && std::isfinite(buffer.getSample(channel, i));

                return finite;
            };

            const bool first = process(0.95f);
            limiter->setLookaheadMs(5.0f);
            const bool second = process(0.95f);
            limiter->setLookaheadMs(1.0f);
            const bool third = process(0.95f);
            const auto after = limiter->getBufferPointersForTest();

            ok = first && second && third && capacity > 4
                 && after[0] == pointers[0] && after[1] == pointers[1] && after[2] == pointers[2]
                 && limiter->getBufferCapacityForTest() == capacity;
            limiter->baseClassDeinitialise();
        }

        check("Audit32 1.12 lookahead changes never reallocate the limiter buffers", ok);
        if (pluginPtr != nullptr)
            pluginPtr->deleteFromParent();
    }

    //==============================================================================
    // Item 8: no synchronous Tracktion freeze path inside Kantus.
    {
        const bool callsFreeze = sourceTreeContains("freezeTrackAsync(", "tests/")
                                 || sourceTreeContains("setFrozen(", "tests/");
        const bool guardPresent = sourceTreeContains("kantus-freeze-guard", "tests/");
        check("Freeze_NoSynchronousEngineFreezeCalls", !callsFreeze && guardPresent);
    }

    //==============================================================================
    // Item 7: a real stretch backend and the --flex-probe CLI.
    {
        auto modes = te::TimeStretcher::getPossibleModes(session.getEngine(), true);
        const bool rubberBand = modes.contains("RubberBand (Melodic)");
        const bool signalsmith = modes.contains("Signalsmith (Default)");

        auto renderAtRatio = [](float ratio) {
            te::TimeStretcher stretcher;
            stretcher.initialise(48000.0, 256, 2, te::TimeStretcher::rubberbandMelodic, {}, false);
            if (!stretcher.isInitialised())
                return false;

            stretcher.setSpeedAndPitch(ratio, 0.0f);
            std::array<float, 256> inLeft {};
            std::array<float, 256> inRight {};
            std::array<float, 256> outLeft {};
            std::array<float, 256> outRight {};
            float* inChannels[2] { inLeft.data(), inRight.data() };
            float* outChannels[2] { outLeft.data(), outRight.data() };

            double phase = 0.0;
            float energy = 0.0f;
            for (int block = 0; block < 96; ++block) {
                for (int i = 0; i < 256; ++i) {
                    const float value = 0.25f * static_cast<float>(
                        std::sin(juce::MathConstants<double>::twoPi * 440.0 * phase / 48000.0));
                    inLeft[static_cast<std::size_t>(i)] = value;
                    inRight[static_cast<std::size_t>(i)] = value;
                    phase += 1.0;
                }

                stretcher.processData(inChannels, 256, outChannels);
                for (int i = 0; i < 256; ++i) {
                    energy += std::abs(outLeft[static_cast<std::size_t>(i)]);
                    energy += std::abs(outRight[static_cast<std::size_t>(i)]);
                }
            }

            return energy > 1.0f;
        };

        const bool processes = renderAtRatio(0.75f) && renderAtRatio(1.25f);
        const bool hasProbe = sourceTreeContains("--flex-probe", "tests/");
        check("Stretch_BackendAvailable", rubberBand && signalsmith && processes && hasProbe);
    }

    //==============================================================================
    // Item 2: the Library row must name what it really loads.
    {
        const auto presetNames = StarterInstrumentPlugin::getPresetNames();
        const auto& catalog = getLibraryPatchCatalog();
        bool everyInstrumentRowHonest = true;
        for (const auto& entry : catalog) {
            if (!entry.isInstrument)
                continue;
            if (entry.starterPreset < 0 || entry.starterPreset >= presetNames.size()
                || juce::String(entry.name) != presetNames[entry.starterPreset]) {
                everyInstrumentRowHonest = false;
            }
        }

        check("Library_StudioGrandRowMatchesWhatLoads", everyInstrumentRowHonest);
    }

    //==============================================================================
    // Item 3: exactly one Library catalog, with no dead ProjectController copy.
    {
        const bool deadHeader = fileContains("src/engine/ProjectController.h", "LibraryPatchInfo")
                                || fileContains("src/engine/ProjectController.h", "applyLibraryPatch")
                                || fileContains("src/engine/ProjectController.h", "getLibraryPatches");
        const bool deadSource = fileContains("src/engine/ProjectController.cpp", "LibraryPatchInfo")
                                || fileContains("src/engine/ProjectController.cpp", "ProjectController::applyLibraryPatch")
                                || fileContains("src/engine/ProjectController.cpp", "ProjectController::getLibraryPatches");
        const bool uiUsesCatalog = fileContains("src/ui/MainComponent.cpp", "getLibraryPatchCatalog()");
        check("Library_SinglePatchCatalog", !deadHeader && !deadSource && uiUsesCatalog);
    }

    //==============================================================================
    // Item 4: SFZ failures are reported, kept in state and never open undo work.
    {
        auto* sfzTrack = controller.addAudioTrack("SFZ Failure");
        auto starterPtr = (sfzTrack != nullptr)
                              ? host.insertBuiltInOnTrack(*sfzTrack, StarterInstrumentPlugin::xmlTypeName)
                              : te::Plugin::Ptr{};
        auto* starter = dynamic_cast<StarterInstrumentPlugin*>(starterPtr.get());
        auto& um = edit.getUndoManager();
        const auto descriptionsBefore = um.getUndoDescriptions();

        const auto missingFile = testRoot.getChildFile("NoSuchInstrument.sfz");
        missingFile.deleteFile();
        const bool loadReturned = starter != nullptr && starter->loadSfzFile(missingFile);

        const auto descriptionsAfter = um.getUndoDescriptions();
        const bool noUndo = descriptionsAfter.size() == descriptionsBefore.size();
        const auto status = starter != nullptr ? starter->getLastSfzLoadStatus()
                                               : StarterInstrumentPlugin::SfzLoadStatus {};
        const bool reported = status.error.isNotEmpty() && status.missing
                              && status.path == missingFile.getFullPathName()
                              && starter->getSfzPath() == missingFile.getFullPathName()
                              && starter->isSfzMissing();

        const auto serialized = SessionStateSerializer::toJsonString(
            SessionStateSerializer::serializeSessionState(session), false);
        const bool inState = serialized.contains("\"sfzPath\"")
                             && serialized.contains("\"sfzMissing\"");

        check("Sfz_LoadFailureReportsAndAddsNoUndo", !loadReturned && noUndo && reported);
        check("Sfz_MissingFileKeptInStateAndFlagged", reported && inState
                                                        && starter->state.getProperty("sfzMissing"));

        if (starterPtr != nullptr)
            starterPtr->deleteFromParent();
    }

    //==============================================================================
    // Item 4b: SFZ includes and $macros, as used by the Salamander and Splendid
    // pianos. The main file has no <region> of its own; the regions and their
    // sample paths come from included files and #define values.
    {
        auto* sfzTrack = controller.addAudioTrack("SFZ Include");
        auto starterPtr = (sfzTrack != nullptr)
                              ? host.insertBuiltInOnTrack(*sfzTrack, StarterInstrumentPlugin::xmlTypeName)
                              : te::Plugin::Ptr{};
        auto* starter = dynamic_cast<StarterInstrumentPlugin*>(starterPtr.get());

        const auto root = testRoot.getChildFile("SfzInclude");
        root.createDirectory();
        const auto samples = root.getChildFile("Samples");
        samples.createDirectory();
        const bool sampleOk = writeTestToneWav(samples.getChildFile("tone.wav"), 440.0f, 0.2);

        root.getChildFile("macros.txt").replaceWithText("#define $VEL v1\n");
        root.getChildFile("regions.txt").replaceWithText(
            "<region> sample=$DIR/tone.$EXT pitch_keycenter=60 lokey=0 hikey=127\n");

        const auto mainSfz = root.getChildFile("main.sfz");
        mainSfz.replaceWithText(
            "#define $EXT wav\n"
            "#define $DIR Samples\n"
            "<group> #include \"macros.txt\" lovel=1 hivel=127 #include \"regions.txt\"\n");

        const bool loaded = sampleOk && starter != nullptr && starter->loadSfzFile(mainSfz);

        check("Sfz_IncludesAndMacrosLoad",
              loaded && starter != nullptr && starter->getSfzPath() == mainSfz.getFullPathName());

        if (starterPtr != nullptr)
            starterPtr->deleteFromParent();
    }

    //==============================================================================
    // Item 5: all velocity layers play, release triggers wait for note off, and
    // note-on uses the precomputed key table instead of scanning every region.
    {
        const te::PluginInitialisationInfo initInfo {
            te::TimePosition::fromSeconds(0.0), 48000.0, 256
        };

        const juce::File lowSample = testRoot.getChildFile("SfzLayerLow.wav");
        const juce::File highSample = testRoot.getChildFile("SfzLayerHigh.wav");
        const juce::File releaseSample = testRoot.getChildFile("SfzRelease.wav");
        const bool samplesOk = writeTestToneWav(lowSample, 220.0f, 0.2)
                               && writeTestToneWav(highSample, 440.0f, 0.2)
                               && writeTestToneWav(releaseSample, 660.0f, 0.2);

        auto makeInstrument = [&]() {
            auto plugin = edit.getPluginCache().createNewPlugin(StarterInstrumentPlugin::xmlTypeName, {});
            auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
            if (starter != nullptr)
                starter->baseClassInitialise(initInfo);
            return starter;
        };

        auto makeSfz = [&](const juce::String& fileName, const juce::String& body) {
            const auto file = testRoot.getChildFile(fileName);
            file.replaceWithText(body);
            return file;
        };

        bool velocityLayersOk = false;
        if (samplesOk) {
            const auto sfz = makeSfz("Layered.sfz",
                "<control> default_path=.\n"
                "<region> sample=SfzLayerLow.wav lokey=60 hikey=60 lovel=1 hivel=127\n"
                "<region> sample=SfzLayerHigh.wav lokey=60 hikey=60 lovel=64 hivel=127\n");
            if (auto* starter = makeInstrument()) {
                const bool loaded = starter->loadSfzFile(sfz);
                processMidiBlock(*starter, juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100)));
                velocityLayersOk = loaded && starter->getActiveVoiceCount() >= 2;
                starter->baseClassDeinitialise();
                starter->deleteFromParent();
            }
        }

        bool releaseTriggerOk = false;
        if (samplesOk) {
            const auto sfz = makeSfz("Release.sfz",
                "<control> default_path=.\n"
                "<region> sample=SfzRelease.wav lokey=60 hikey=60 trigger=release\n");
            if (auto* starter = makeInstrument()) {
                const bool loaded = starter->loadSfzFile(sfz);
                juce::AudioBuffer<float> noteOnOutput;
                processMidiBlock(*starter, juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100)),
                                 &noteOnOutput);
                const bool silentOnNoteOn = starter->getActiveVoiceCount() == 0
                                            && noteOnOutput.getMagnitude(0, noteOnOutput.getNumSamples()) < 1.0e-6f;
                processMidiBlock(*starter, juce::MidiMessage::noteOff(1, 60));
                releaseTriggerOk = loaded && silentOnNoteOn && starter->getActiveVoiceCount() >= 1;
                starter->baseClassDeinitialise();
                starter->deleteFromParent();
            }
        }

        bool lookupOk = false;
        if (samplesOk) {
            juce::String body("<control> default_path=.\n");
            for (int key = 20; key <= 40; ++key)
                body << "<region> sample=SfzLayerLow.wav lokey=" << key
                     << " hikey=" << key << " lovel=1 hivel=127\n";
            body << "<region> sample=SfzLayerLow.wav lokey=60 hikey=60 lovel=1 hivel=127\n";
            body << "<region> sample=SfzLayerHigh.wav lokey=60 hikey=60 lovel=64 hivel=127\n";
            const auto sfz = makeSfz("Lookup.sfz", body);
            if (auto* starter = makeInstrument()) {
                const bool loaded = starter->loadSfzFile(sfz);
                processMidiBlock(*starter, juce::MidiMessage::noteOn(1, 60, static_cast<juce::uint8>(100)));
                lookupOk = loaded && starter->getLastNoteOnRegionCandidates() == 2
                           && starter->getActiveVoiceCount() >= 2;
                starter->baseClassDeinitialise();
                starter->deleteFromParent();
            }
        }

        check("Sfz_VelocityLayersAllPlay", velocityLayersOk);
        check("Sfz_ReleaseTriggerFiresOnNoteOff", releaseTriggerOk);
        check("Sfz_NoteOnDoesNotScanRegions", lookupOk);
    }

    //==============================================================================
    // Item 6: SFZ decoding runs off the message thread with progress.
    {
        const juce::File sample = testRoot.getChildFile("SfzAsync.wav");
        const bool sampleOk = writeTestToneWav(sample, 330.0f, 0.5);
        juce::String body("<control> default_path=.\n");
        for (int key = 30; key < 80; ++key)
            body << "<region> sample=SfzAsync.wav lokey=" << key
                 << " hikey=" << key << " lovel=1 hivel=127\n";
        const auto sfz = testRoot.getChildFile("Async.sfz");
        sfz.replaceWithText(body);

        auto plugin = edit.getPluginCache().createNewPlugin(StarterInstrumentPlugin::xmlTypeName, {});
        auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());
        bool asyncOk = false;
        if (starter != nullptr && sampleOk) {
            starter->baseClassInitialise({ te::TimePosition::fromSeconds(0.0), 48000.0, 256 });

            bool done = false;
            bool callbackOk = false;
            bool success = false;
            auto* mm = juce::MessageManager::getInstance();
            const bool started = starter->loadSfzFileAsync(sfz, [&](bool loaded) {
                done = true;
                success = loaded;
                callbackOk = mm != nullptr && mm->isThisTheMessageThread();
            });

            const auto deadline = juce::Time::getMillisecondCounter() + 5000;
            while (!done && juce::Time::getMillisecondCounter() < deadline)
                mm->runDispatchLoopUntil(20);

            asyncOk = started && done && success && callbackOk
                      && starter->getLastSfzDecodeRanOffMessageThread()
                      && starter->isSfzLoaded()
                      && starter->getSfzLoadProgress() >= 1.0f;
            starter->baseClassDeinitialise();
        }

        check("Sfz_DecodeRunsOffMessageThread", asyncOk);
        if (plugin != nullptr)
            plugin->deleteFromParent();
    }

    //==============================================================================
    // Item 11: screenshots keep the live window layout, export runs in the background.
    {
        MainComponent view(session);
        view.setSize(1200, 800);
        const auto shot = testRoot.getChildFile("BoundsShot.png");
        const bool rendered = view.renderToPng(shot, 1440, 900, 1.0f);
        const bool boundsKept = view.getWidth() == 1200 && view.getHeight() == 800;
        check("Screenshot_DoesNotChangeWindowBounds", rendered && boundsKept && shot.existsAsFile());
    }

    {
        const juce::File tone = testRoot.getChildFile("AsyncExportTone.wav");
        const bool toneOk = writeTestToneWav(tone, 550.0f, 1.0);
        if (toneOk) {
            auto* track = controller.addAudioTrack("Async Export");
            if (track != nullptr) {
                track->insertWaveClip("Async Tone",
                                      tone,
                                      te::ClipPosition { { te::TimePosition::fromSeconds(0.0),
                                                           te::TimePosition::fromSeconds(0.5) },
                                                         {} },
                                      false);
            }
        }

        ProjectController::ExportOptions options;
        options.range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                      te::TimePosition::fromSeconds(0.4));
        const juce::File output = testRoot.getChildFile("AsyncExport.wav");
        bool callbackDone = false;
        bool callbackOnMessageThread = false;
        ProjectController::ExportResult asyncResult;
        auto* mm = juce::MessageManager::getInstance();
        const bool started = controller.exportWavAsync(output, options, [&](const ProjectController::ExportResult& result) {
            callbackDone = true;
            callbackOnMessageThread = mm != nullptr && mm->isThisTheMessageThread();
            asyncResult = result;
        });

        const auto deadline = juce::Time::getMillisecondCounter() + 30000;
        while (!callbackDone && juce::Time::getMillisecondCounter() < deadline)
            mm->runDispatchLoopUntil(20);
        while (controller.isExportRunning() && juce::Time::getMillisecondCounter() < deadline)
            mm->runDispatchLoopUntil(20);

        check("Export_RunsOffMessageThread",
              toneOk && started && callbackDone && callbackOnMessageThread
                  && asyncResult.success && output.existsAsFile()
                  && controller.didLastExportRunOffMessageThread());
    }

    //==============================================================================
    // Item 9: audio device setup persists, falls back once and reports real values.
    {
        const juce::File settingsFile = testRoot.getChildFile("audio-settings.xml");
        settingsFile.deleteFile();
        AudioDeviceSettings settings(settingsFile);

        AudioDeviceSnapshot saved;
        saved.deviceType = "Windows Audio";
        saved.inputDevice = "Microphone (USB)";
        saved.outputDevice = "Speakers (USB)";
        saved.sampleRate = 48000.0;
        saved.bufferSize = 256;
        const bool savedOk = settings.save(saved);

        AudioDeviceSnapshot loaded;
        const bool loadedOk = settings.load(loaded);
        const bool roundTrip = loaded.deviceType == saved.deviceType
                               && loaded.inputDevice == saved.inputDevice
                               && loaded.outputDevice == saved.outputDevice
                               && loaded.sampleRate == saved.sampleRate
                               && loaded.bufferSize == saved.bufferSize;
        check("Audio_StartsFromSavedSetup", savedOk && loadedOk && roundTrip);

        AudioDeviceInventory present;
        present.deviceTypes.add("Windows Audio");
        present.inputNames.add("Microphone (USB)");
        present.outputNames.add("Speakers (USB)");
        AudioDeviceInventory missing;
        missing.deviceTypes.add("Windows Audio");
        missing.outputNames.add("System Default");

        const bool presentOk = AudioDeviceSettings::unavailableReason(saved, present).isEmpty();
        const bool missingFlagged = AudioDeviceSettings::unavailableReason(saved, missing).isNotEmpty();
        const bool noticeOnce = settings.takeFallbackNoticeOnce()
                                && !settings.takeFallbackNoticeOnce();
        check("Audio_MissingDeviceFallsBackOnce",
              presentOk && missingFlagged && noticeOnce && loaded.isValid());

        const auto report = AudioDeviceSettings::formatRequestedVersusActual(128, 256, 44100.0, 48000.0);
        check("Audio_RequestedVersusActualBufferReported",
              report.contains("128") && report.contains("256")
                  && report.contains("44100") && report.contains("48000"));

        // A type-only snapshot must clear the previous type's device names;
        // keeping them makes JUCE look for a WASAPI device inside ASIO.
        juce::AudioDeviceManager::AudioDeviceSetup current;
        current.inputDeviceName = "Microphone (USB)";
        current.outputDeviceName = "Speakers (USB)";
        current.sampleRate = 44100.0;
        current.bufferSize = 512;

        AudioDeviceSnapshot typeOnly;
        typeOnly.deviceType = "ASIO";
        const auto switched = AudioDeviceSettings::buildSetup(current, typeOnly);
        const bool cleared = switched.inputDeviceName.isEmpty()
                             && switched.outputDeviceName.isEmpty()
                             && switched.sampleRate == 44100.0
                             && switched.bufferSize == 512;

        const auto restored = AudioDeviceSettings::buildSetup(current, saved);
        const bool copied = restored.inputDeviceName == saved.inputDevice
                            && restored.outputDeviceName == saved.outputDevice
                            && restored.sampleRate == saved.sampleRate
                            && restored.bufferSize == saved.bufferSize;

        check("Audio_TypeSwitchDropsStaleDeviceNames", cleared && copied);
    }

    //==============================================================================
    // Item 15: the stack notes must match the pinned JUCE version.
    {
        const bool stillJuce8 = fileContains("AGENTS.md", "JUCE 8");
        const bool saysJuce9 = fileContains("AGENTS.md", "JUCE 9.0.5");
        check("Docs_JuceVersionMatchesPinnedDependency", !stillJuce8 && saysJuce9);
    }

    //==============================================================================
    // Item 14: export range, peak normalize and TPDF dither.
    {
        const juce::File tone = testRoot.getChildFile("ExportTone.wav");
        const bool toneOk = writeTestToneWav(tone, 440.0f, 1.0);
        const bool trackOk = toneOk && createToneClip(controller, edit, tone);

        session.setCycleRangeBeats(4.0, 8.0);
        session.setCycleEnabled(true);
        const auto cycleRange = controller.getDefaultExportRange();
        const auto loopRange = edit.getTransport().getLoopRange();
        const bool cycleUsed = cycleRange.has_value()
                               && std::abs(cycleRange->getStart().inSeconds()
                                           - loopRange.getStart().inSeconds()) < 0.01
                               && std::abs(cycleRange->getEnd().inSeconds()
                                           - loopRange.getEnd().inSeconds()) < 0.01;

        const auto shortRange = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                              te::TimePosition::fromSeconds(0.4));

        ProjectController::ExportOptions normalizeOptions;
        normalizeOptions.range = shortRange;
        normalizeOptions.bitDepth = 24;
        normalizeOptions.normalize = true;
        normalizeOptions.normalizeCeilingDb = -1.0;
        const juce::File normalizedFile = testRoot.getChildFile("ExportNormalized.wav");
        const auto normalizeResult = controller.exportWav(normalizedFile, normalizeOptions);
        float normalizedPeakDb = -100.0f;
        if (auto buffer = readWav(normalizedFile))
            normalizedPeakDb = peakDb(*buffer);

        const bool normalizeHit = normalizeResult.success
                                  && normalizeResult.normalized
                                  && std::abs(normalizedPeakDb + 1.0f) <= 0.15f;

        ProjectController::ExportOptions dither16Options;
        dither16Options.range = shortRange;
        dither16Options.bitDepth = 16;
        dither16Options.dither = true;
        const juce::File dither16File = testRoot.getChildFile("ExportDither16.wav");
        const auto dither16Result = controller.exportWav(dither16File, dither16Options);

        ProjectController::ExportOptions plain24Options;
        plain24Options.range = shortRange;
        plain24Options.bitDepth = 24;
        plain24Options.dither = true;
        const juce::File plain24File = testRoot.getChildFile("ExportPlain24.wav");
        const auto plain24Result = controller.exportWav(plain24File, plain24Options);

        bool ditherChanged = false;
        if (auto a = readWav(dither16File)) {
            if (auto b = readWav(plain24File))
                ditherChanged = !buffersMatch(*a, *b);
        }

        const bool ditherOnly16 = dither16Result.success && dither16Result.dithered
                                  && plain24Result.success && !plain24Result.dithered;

        session.setCycleEnabled(false);
        check("Export_UsesCycleRangeWhenSet", trackOk && cycleUsed);
        check("Export_NormalizeHitsCeiling", normalizeHit);
        check("Export_DitherOnlyWhenReducingBitDepth", ditherOnly16 && ditherChanged);
    }
}

} // namespace kantus::tests
