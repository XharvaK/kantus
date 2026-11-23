#include "tests/AuditRenderSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/ExportController.h"
#include "engine/FreezeController.h"
#include "engine/ProjectController.h"
#include "engine/RegionController.h"
#include "engine/RenderThreading.h"
#include "ui/MainComponent.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <atomic>
#include <cmath>
#include <functional>
#include <memory>
#include <optional>

namespace kantus::tests {
namespace {

namespace te = tracktion;

constexpr double kAuditSampleRate = 48000.0;
constexpr double kAuditWaitLimitMs = 30000.0;

bool writeAuditToneWav(const juce::File& file, double durationSec)
{
    const int numSamples = static_cast<int>(kAuditSampleRate * durationSec);
    juce::AudioBuffer<float> buffer(2, numSamples);

    for (int i = 0; i < numSamples; ++i) {
        const float sample = 0.2f * static_cast<float>(std::sin(
            juce::MathConstants<double>::twoPi * 440.0 * static_cast<double>(i) / kAuditSampleRate));
        buffer.setSample(0, i, sample);
        buffer.setSample(1, i, sample);
    }

    file.deleteFile();
    auto output = file.createOutputStream();
    if (output == nullptr || !output->openedOk())
        return false;

    std::unique_ptr<juce::OutputStream> stream(std::move(output));
    juce::WavAudioFormat wav;
    const auto options = juce::AudioFormatWriterOptions()
                             .withSampleRate(kAuditSampleRate)
                             .withNumChannels(2)
                             .withBitsPerSample(16);
    auto writer = wav.createWriterFor(stream, options);
    if (writer == nullptr)
        return false;

    return writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
}

/** Runs the message loop until done() is true or the time limit passes. */
bool pumpUntil(const std::function<bool()>& done, double limitMs)
{
    auto* messageManager = juce::MessageManager::getInstance();
    const double deadline = juce::Time::getMillisecondCounterHiRes() + limitMs;

    while (!done() && juce::Time::getMillisecondCounterHiRes() < deadline)
        messageManager->runDispatchLoopUntil(20);

    return done();
}

void pumpFor(double milliseconds)
{
    auto* messageManager = juce::MessageManager::getInstance();
    const double deadline = juce::Time::getMillisecondCounterHiRes() + milliseconds;

    while (juce::Time::getMillisecondCounterHiRes() < deadline)
        messageManager->runDispatchLoopUntil(10);
}

ExportSettings makeOneBeatWavSettings()
{
    ExportSettings settings;
    settings.format = ExportSettings::Format::wav;
    settings.bitDepth = 16;
    settings.rangeMode = ExportSettings::RangeMode::selection;
    settings.useNumericRange = true;
    settings.rangeStartBeat = 0.0;
    settings.rangeEndBeat = 1.0;
    settings.includeMaster = false;
    return settings;
}

/** Runs an export on a juce::Thread, so the render status is taken from a worker. */
class AuditExportWorker final : public juce::Thread {
public:
    AuditExportWorker(te::Edit& editToExport, const juce::File& destinationFile)
        : juce::Thread("Audit H1 export"),
          edit(editToExport),
          destination(destinationFile)
    {
    }

    void run() override
    {
        ExportController exporter(edit);
        outcome = exporter.exportTo(destination, makeOneBeatWavSettings());
        finished.store(true, std::memory_order_release);
    }

    te::Edit& edit;
    juce::File destination;
    ExportOutcome outcome;
    std::atomic<bool> finished { false };
};

/** Cancels its own render through the thread exit signal once the first block has rendered,
    which is the state in which a worker can no longer hand its render graph back. */
class AuditCancelledExportWorker final : public juce::Thread {
public:
    AuditCancelledExportWorker(te::Edit& editToExport, const juce::File& destinationFile)
        : juce::Thread("Audit32 4.3 cancelled export"),
          edit(editToExport),
          destination(destinationFile)
    {
    }

    void run() override
    {
        ExportController exporter(edit);
        auto settings = makeOneBeatWavSettings();
        settings.rangeStartBeat = 0.0;
        settings.rangeEndBeat = 64.0;
        settings.includeMaster = true;

        outcome = exporter.exportTo(destination,
                                    settings,
                                    [this](float progress) {
                                        if (progress > 0.0f)
                                            signalThreadShouldExit();
                                    },
                                    [this] { return threadShouldExit(); });
        finished.store(true, std::memory_order_release);
    }

    te::Edit& edit;
    juce::File destination;
    ExportOutcome outcome;
    std::atomic<bool> finished { false };
};

/** Owns a FreezeController on the session Edit, the way MainComponent does. */
class AuditFreezeOwner final : public AudioSession::BackgroundWork {
public:
    explicit AuditFreezeOwner(te::Edit& editToFreeze)
        : controller(std::make_unique<FreezeController>(editToFreeze))
    {
    }

    void cancelAndWaitForEditWork() override
    {
        ++cancelCalls;
        controller.reset();
    }

    std::unique_ptr<FreezeController> controller;
    int cancelCalls = 0;
};

/** Records whether the Edit was still the old one when the cancel callback ran. */
class AuditOrderRecorder final : public AudioSession::BackgroundWork {
public:
    AuditOrderRecorder(AudioSession& sessionRef, const te::Edit& oldEditRef)
        : session(sessionRef), oldEdit(oldEditRef)
    {
    }

    void cancelAndWaitForEditWork() override
    {
        ++cancelCalls;
        sawOldEditInstalled = (&session.getEdit() == &oldEdit);
    }

    AudioSession& session;
    const te::Edit& oldEdit;
    int cancelCalls = 0;
    bool sawOldEditInstalled = false;
};

juce::var makeAuditObject()
{
    return juce::var(new juce::DynamicObject());
}

void setAuditProp(juce::var& target, const char* name, const juce::var& value)
{
    if (auto* object = target.getDynamicObject())
        object->setProperty(name, value);
}

juce::var getAuditProp(const juce::var& object, const char* name)
{
    if (auto* dynamicObject = object.getDynamicObject())
        return dynamicObject->getProperty(name);
    return {};
}

} // namespace

void runAuditRenderSelfTests(AudioSession& session, const CheckFn& check)
{
    const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("KantusAuditRender_" + juce::String(juce::Time::currentTimeMillis()));
    tempDir.createDirectory();
    const juce::File toneWav = tempDir.getChildFile("AuditTone.wav");
    const bool toneOk = writeAuditToneWav(toneWav, 0.5);

    // Audit H1: a worker-thread render takes the render status on the message thread.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        edit->getUndoManager().clearUndoHistory();
        ProjectController pc(session.getEngine(), *edit);
        auto* track = pc.addAudioTrack("Audit Tone");
        const bool clipOk = track != nullptr && toneOk && pc.importAudioFile(*track, toneWav, 0.0) != nullptr;

        const juce::File destination = tempDir.getChildFile("AuditH1.wav");
        destination.deleteFile();

        AuditExportWorker worker(*edit, destination);
        worker.startThread(juce::Thread::Priority::normal);

        const bool finished = pumpUntil([&worker] { return worker.finished.load(std::memory_order_acquire); },
                                        kAuditWaitLimitMs);
        if (!finished)
            worker.signalThreadShouldExit();

        worker.waitForThreadToExit(-1);
        MessageThreadRenderStatus::releaseOrphans();

        const bool onMessageThread = MessageThreadRenderStatus::lastAcquireRanOnMessageThreadForTest();
        const bool notRendering = !edit->isRendering();
        const bool orphansClear = MessageThreadRenderStatus::getOrphanCountForTest() == 0;
        const bool fileOk = destination.existsAsFile() && destination.getSize() > 44;
        const bool ok = clipOk && finished && worker.outcome.success && fileOk
                        && onMessageThread && notRendering && orphansClear;

        check("Audit H1 worker render takes the render status on the message thread"
                  + (ok ? juce::String()
                        : juce::String(" clip=") + juce::String(static_cast<int>(clipOk))
                              + " finished=" + juce::String(static_cast<int>(finished))
                              + " success=" + juce::String(static_cast<int>(worker.outcome.success))
                              + " error=" + worker.outcome.error
                              + " fileOk=" + juce::String(static_cast<int>(fileOk))
                              + " onMessageThread=" + juce::String(static_cast<int>(onMessageThread))
                              + " notRendering=" + juce::String(static_cast<int>(notRendering))
                              + " orphans=" + juce::String(MessageThreadRenderStatus::getOrphanCountForTest())),
              ok);
    }

    // Audit M8: cancelling a render job that waits on the message thread returns and does not deadlock.
    {
        AudioSession renderSession(false);
        CommandService renderService(renderSession);

        auto args = makeAuditObject();
        setAuditProp(args, "range", "selection");
        setAuditProp(args, "format", "wav");
        setAuditProp(args, "bitDepth", 16);
        setAuditProp(args, "path", tempDir.getChildFile("AuditM8.wav").getFullPathName());
        setAuditProp(args, "startSeconds", 0.0);
        setAuditProp(args, "endSeconds", 0.2);

        const auto started = renderService.execute("render.export", args, "audit-m8-render");
        const auto jobId = getAuditProp(started.readback, "jobId").toString();

        // Deliberately no message pumping: the worker's render waits on the message thread here.
        renderSession.cancelAllBackgroundWork();

        pumpFor(200.0);

        auto statusArgs = makeAuditObject();
        setAuditProp(statusArgs, "jobId", jobId);
        const auto status = renderService.execute("render.status", statusArgs);
        const auto state = getAuditProp(status.readback, "state").toString();

        const bool notRendering = !renderSession.getEdit().isRendering();
        const bool orphansClear = MessageThreadRenderStatus::getOrphanCountForTest() == 0;
        const bool jobStopped = jobId.isNotEmpty() && state != "running";
        const bool ok = started.status == "applied" && notRendering && orphansClear && jobStopped;

        check("Audit M8 cancelling a render job blocked on the message thread does not deadlock"
                  + (ok ? juce::String()
                        : juce::String(" started=") + started.status
                              + " state=" + state
                              + " notRendering=" + juce::String(static_cast<int>(notRendering))
                              + " orphans=" + juce::String(MessageThreadRenderStatus::getOrphanCountForTest())),
              ok);
    }

    // Audit32 4.3: a cancelled render hands its task to the message thread, so the render graph
    // and its plugin instances are never destroyed on the worker that is being asked to exit.
    const juce::File longTone = tempDir.getChildFile("Audit32LongTone.wav");
    const bool longToneOk = writeAuditToneWav(longTone, 60.0);

    // 1. ExportController driven by a juce::Thread.
    {
        MessageThreadRenderStatus::resetRenderTaskStatsForTest();

        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        edit->getUndoManager().clearUndoHistory();
        ProjectController pc(session.getEngine(), *edit);
        auto* track = pc.addAudioTrack("Audit32 4.3 Cancelled Export");
        const bool clipOk = track != nullptr && longToneOk
                            && pc.importAudioFile(*track, longTone, 0.0) != nullptr;

        const juce::File destination = tempDir.getChildFile("Audit32CancelledExport.wav");
        AuditCancelledExportWorker worker(*edit, destination);
        worker.startThread(juce::Thread::Priority::normal);

        const bool finished = pumpUntil([&worker] { return worker.finished.load(std::memory_order_acquire); },
                                        kAuditWaitLimitMs);
        if (!finished)
            worker.signalThreadShouldExit();

        worker.waitForThreadToExit(-1);
        MessageThreadRenderStatus::releaseOrphans();

        const int destroyed = MessageThreadRenderStatus::getDestroyedRenderTaskCountForTest();
        const bool onMessageThread = MessageThreadRenderStatus::didLastRenderTaskDestructionRunOnMessageThreadForTest();
        const bool orphansClear = MessageThreadRenderStatus::getOrphanedRenderTaskCountForTest() == 0;
        const bool ok = clipOk && finished && destroyed == 1 && onMessageThread && orphansClear;

        check("Audit32 4.3 a cancelled export destroys its render task on the message thread"
                  + (ok ? juce::String()
                        : juce::String(" clip=") + juce::String(static_cast<int>(clipOk))
                              + " finished=" + juce::String(static_cast<int>(finished))
                              + " destroyed=" + juce::String(destroyed)
                              + " onMessageThread=" + juce::String(static_cast<int>(onMessageThread))
                              + " orphans=" + juce::String(MessageThreadRenderStatus::getOrphanedRenderTaskCountForTest())
                              + " error=" + worker.outcome.error),
              ok);
    }

    // 2. A freeze cancelled after its first block.
    {
        MessageThreadRenderStatus::resetRenderTaskStatsForTest();

        auto& projectController = session.getProjectController();
        auto* track = projectController.addAudioTrack("Audit32 4.3 Cancelled Freeze");
        const bool clipOk = track != nullptr && longToneOk
                            && projectController.importAudioFile(*track, longTone, 0.0) != nullptr;

        AuditFreezeOwner owner(session.getEdit());
        const bool started = clipOk && owner.controller->freezeAsync(*track, true, false, {});

        bool sawProgress = false;
        const double freezeDeadline = juce::Time::getMillisecondCounterHiRes() + 5000.0;
        while (started && !sawProgress
               && juce::Time::getMillisecondCounterHiRes() < freezeDeadline) {
            pumpFor(20.0);
            sawProgress = owner.controller != nullptr && owner.controller->getProgress() > 0.0f;
        }

        const bool wasRunning = owner.controller != nullptr && owner.controller->isRunning();
        if (owner.controller != nullptr)
            owner.controller.reset();

        MessageThreadRenderStatus::releaseOrphans();

        const int destroyed = MessageThreadRenderStatus::getDestroyedRenderTaskCountForTest();
        const bool onMessageThread = MessageThreadRenderStatus::didLastRenderTaskDestructionRunOnMessageThreadForTest();
        const bool orphansClear = MessageThreadRenderStatus::getOrphanedRenderTaskCountForTest() == 0;
        const bool ok = clipOk && started && sawProgress && wasRunning
                        && destroyed == 1 && onMessageThread && orphansClear;

        check("Audit32 4.3 a cancelled freeze destroys its render task on the message thread"
                  + (ok ? juce::String()
                        : juce::String(" clip=") + juce::String(static_cast<int>(clipOk))
                              + " started=" + juce::String(static_cast<int>(started))
                              + " progress=" + juce::String(static_cast<int>(sawProgress))
                              + " running=" + juce::String(static_cast<int>(wasRunning))
                              + " destroyed=" + juce::String(destroyed)
                              + " onMessageThread=" + juce::String(static_cast<int>(onMessageThread))),
              ok);
    }

    // 3. The async WAV export, cancelled through the export exit status.
    {
        MessageThreadRenderStatus::resetRenderTaskStatsForTest();

        auto& projectController = session.getProjectController();
        ProjectController::ExportOptions options;
        options.range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                      te::TimePosition::fromSeconds(180.0));
        const juce::File destination = tempDir.getChildFile("Audit32CancelledAsyncExport.wav");

        auto delivered = std::make_shared<std::atomic<bool>>(false);
        const bool started = projectController.exportWavAsync(destination, options,
                                                              [delivered](const ProjectController::ExportResult&) {
                                                                  delivered->store(true, std::memory_order_release);
                                                              });

        bool sawReport = false;
        const double exportDeadline = juce::Time::getMillisecondCounterHiRes() + 5000.0;
        while (started && !sawReport
               && juce::Time::getMillisecondCounterHiRes() < exportDeadline) {
            pumpFor(20.0);
            sawReport = projectController.getExportProgress() >= 0.05f;
        }

        // The progress mark is set just before the render task starts, so give it time to build.
        // The range is long enough that the task cannot finish before the cancel lands.
        if (sawReport)
            pumpFor(100.0);

        const bool wasRunning = projectController.isExportRunning();
        projectController.cancelExport();
        projectController.cancelAndWaitForExport();

        const int destroyed = MessageThreadRenderStatus::getDestroyedRenderTaskCountForTest();
        const bool onMessageThread = MessageThreadRenderStatus::didLastRenderTaskDestructionRunOnMessageThreadForTest();

        const double settleDeadline = juce::Time::getMillisecondCounterHiRes() + 5000.0;
        while (!delivered->load(std::memory_order_acquire)
               && juce::Time::getMillisecondCounterHiRes() < settleDeadline) {
            pumpFor(20.0);
        }

        const bool deliveredFlag = delivered->load(std::memory_order_acquire);

        // Cancelling rotates the liveness token, so the cancelled worker's late delivery is
        // dropped instead of touching the controller.
        const bool cancelledDeliveryDropped = ! deliveredFlag;
        const bool partialGone = ! destination.existsAsFile();

        // A fresh export after the cancel must still deliver: the rotated token is live. Use a
        // fresh session so the render covers its small starter project, not every track the
        // shared suite session has accumulated.
        AudioSession quickSession(false);
        auto& quickController = quickSession.getProjectController();
        auto secondDelivered = std::make_shared<std::atomic<bool>>(false);
        ProjectController::ExportOptions shortOptions;
        shortOptions.range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                           te::TimePosition::fromSeconds(0.5));
        const juce::File secondDestination = tempDir.getChildFile("Audit45AfterCancel.wav");
        const bool secondStarted = quickController.exportWavAsync(
            secondDestination, shortOptions,
            [secondDelivered](const ProjectController::ExportResult&) {
                secondDelivered->store(true, std::memory_order_release);
            });

        const double secondDeadline = juce::Time::getMillisecondCounterHiRes() + 15000.0;
        while (secondStarted && !secondDelivered->load(std::memory_order_acquire)
               && juce::Time::getMillisecondCounterHiRes() < secondDeadline) {
            pumpFor(20.0);
        }

        const bool secondDeliveredFlag = secondDelivered->load(std::memory_order_acquire);
        const bool orphansClear = MessageThreadRenderStatus::getOrphanedRenderTaskCountForTest() == 0;
        const bool ok = started && sawReport && wasRunning && destroyed == 1
                        && onMessageThread && orphansClear && cancelledDeliveryDropped
                        && partialGone && secondStarted && secondDeliveredFlag;

        check("Audit32 4.5 a cancelled async export stops its render and drops its late callback"
                  + (ok ? juce::String()
                        : juce::String(" started=") + juce::String(static_cast<int>(started))
                              + " progress=" + juce::String(static_cast<int>(sawReport))
                              + " running=" + juce::String(static_cast<int>(wasRunning))
                              + " destroyed=" + juce::String(destroyed)
                              + " onMessageThread=" + juce::String(static_cast<int>(onMessageThread))
                              + " delivered=" + juce::String(static_cast<int>(deliveredFlag))
                              + " partialGone=" + juce::String(static_cast<int>(partialGone))
                              + " secondStarted=" + juce::String(static_cast<int>(secondStarted))
                              + " exportRunning=" + juce::String(static_cast<int>(quickController.isExportRunning()))
                              + " orphans=" + juce::String(MessageThreadRenderStatus::getOrphanedRenderTaskCountForTest())
                              + " secondProgress=" + juce::String(quickController.getExportProgress(), 3)
                              + " secondFile=" + juce::String(static_cast<int>(secondDestination.existsAsFile()))
                              + " secondError=" + quickController.getLastExportResult().error
                              + " second=" + juce::String(static_cast<int>(secondDeliveredFlag))),
              ok);
    }

    // Audit H2: a freeze running on the session Edit is cancelled when the Edit is replaced.
    {
        auto& projectController = session.getProjectController();
        auto* track = projectController.addAudioTrack("Audit Freeze");
        const bool clipOk = track != nullptr && toneOk
                            && projectController.importAudioFile(*track, toneWav, 0.0) != nullptr;

        AuditFreezeOwner owner(session.getEdit());
        session.addBackgroundWork(&owner);

        const bool started = clipOk && owner.controller->freezeAsync(*track, true, false, {});

        auto replacement = te::Edit::createSingleTrackEdit(session.getEngine());
        replacement->getUndoManager().clearUndoHistory();
        auto* replacementPtr = replacement.get();
        session.replaceEdit(std::move(replacement));

        session.removeBackgroundWork(&owner);

        pumpFor(200.0);

        const bool controllerReset = owner.controller == nullptr && owner.cancelCalls == 1;
        const bool swapped = &session.getEdit() == replacementPtr;
        const bool ok = started && controllerReset && swapped;

        check("Audit H2 replaceEdit stops a running freeze"
                  + (ok ? juce::String()
                        : juce::String(" started=") + juce::String(static_cast<int>(started))
                              + " controllerReset=" + juce::String(static_cast<int>(controllerReset))
                              + " swapped=" + juce::String(static_cast<int>(swapped))),
              ok);
    }

    // Audit H2: background work is cancelled before the Edit is swapped. Runs last because it
    // replaces the session Edit.
    {
        auto replacement = te::Edit::createSingleTrackEdit(session.getEngine());
        replacement->getUndoManager().clearUndoHistory();
        auto* replacementPtr = replacement.get();

        AuditOrderRecorder recorder(session, session.getEdit());
        session.addBackgroundWork(&recorder);
        session.replaceEdit(std::move(replacement));
        session.removeBackgroundWork(&recorder);

        const bool ok = recorder.cancelCalls == 1
                        && recorder.sawOldEditInstalled
                        && &session.getEdit() == replacementPtr;

        check("Audit H2 replaceEdit cancels registered background work first"
                  + (ok ? juce::String()
                        : juce::String(" calls=") + juce::String(recorder.cancelCalls)
                              + " sawOld=" + juce::String(static_cast<int>(recorder.sawOldEditInstalled))),
              ok);
    }

    // Audit32 1.7: New Project cancels registered background work before it deletes tracks.
    {
        AudioSession projectSession(false);
        auto* track = projectSession.getProjectController().addAudioTrack("Audit32 New Project Track");
        const auto trackId = track != nullptr ? track->itemID : te::EditItemID();

        MainComponent view(projectSession);
        view.setSize(1200, 800);
        view.setHeadlessDialogMode(true);

        AuditOrderRecorder recorder(projectSession, projectSession.getEdit());
        projectSession.addBackgroundWork(&recorder);
        projectSession.getSessionSafety().markClean();

        // The session is clean, so the discard prompt proceeds at once.
        view.newProject();
        projectSession.removeBackgroundWork(&recorder);

        bool oldTrackGone = true;
        for (auto* remaining : te::getAllTracks(projectSession.getEdit()))
            oldTrackGone = oldTrackGone && remaining->itemID != trackId;

        const bool ok = track != nullptr && recorder.cancelCalls == 1 && oldTrackGone;
        check("Audit32 1.7 new project cancels background work before deleting tracks"
                  + (ok ? juce::String()
                        : juce::String(" calls=") + juce::String(recorder.cancelCalls)
                              + " oldTrackGone=" + juce::String(static_cast<int>(oldTrackGone))),
              ok);
    }

    // Audit32 4.5: a freeze callback queued before the controller is destroyed must not run.
    {
        auto edit = te::Edit::createSingleTrackEdit(session.getEngine());
        ProjectController pc(session.getEngine(), *edit);
        auto* track = pc.addAudioTrack("Audit45 Freeze Callback");

        auto controller = std::make_unique<FreezeController>(*edit);
        auto called = std::make_shared<std::atomic<bool>>(false);
        const bool started = track != nullptr
                             && controller->freezeAsync(*track, true, false,
                                                        [called](bool, juce::String) {
                                                            called->store(true, std::memory_order_release);
                                                        });

        // Wait without pumping: the worker's callback stays queued while the controller dies.
        for (int i = 0; i < 500 && controller->isRunning(); ++i)
            juce::Thread::sleep(10);

        controller.reset();
        pumpFor(200.0);

        check("Audit32 4.5 a destroyed freeze controller drops its queued callback",
              started && ! called->load(std::memory_order_acquire));
    }

    // Audit32 4.5: a freeze or export running at quit is cancelled and joined before cleanup.
    {
        AudioSession quitSession(false);
        MainComponent view(quitSession);
        view.setSize(1200, 800);
        view.setHeadlessDialogMode(true);

        auto& project = quitSession.getProjectController();
        auto* track = project.addMidiTrack("Audit45 Quit Freeze");
        bool clipOk = false;

        if (track != nullptr) {
            CommandService service(quitSession);
            auto args = makeAuditObject();
            setAuditProp(args, "trackId", track->itemID.toString());
            setAuditProp(args, "name", "Audit45 Long Region");
            setAuditProp(args, "startBeat", 0.0);
            setAuditProp(args, "lengthBeats", 600.0);
            clipOk = service.execute("clip.createMidi", args).status != "rejected";
        }

        view.selectTrackForTest(0);

        const auto& registry = view.getCommandRegistry();
        int quitRequests = 0;
        view.setApplicationQuitAction([&quitRequests] { ++quitRequests; });

        const bool freezeStarted = clipOk && registry.invoke("kantus.track.freeze");
        const bool wasRunning = view.getFreezeProgressForDisplay() >= 0.0f;

        quitSession.getSessionSafety().markClean();
        const bool quitRan = registry.invoke("kantus.file.quit");
        const bool stoppedBeforeQuit = view.getFreezeProgressForDisplay() < 0.0f;

        check("Audit32 4.5 quit cancels and joins a running freeze before cleanup"
                  + (freezeStarted && wasRunning && quitRan && stoppedBeforeQuit && quitRequests == 1
                         ? juce::String()
                         : juce::String(" clip=") + juce::String(static_cast<int>(clipOk))
                               + " started=" + juce::String(static_cast<int>(freezeStarted))
                               + " running=" + juce::String(static_cast<int>(wasRunning))
                               + " quit=" + juce::String(static_cast<int>(quitRan))
                               + " stopped=" + juce::String(static_cast<int>(stoppedBeforeQuit))
                               + " requests=" + juce::String(quitRequests)),
              freezeStarted && wasRunning && quitRan && stoppedBeforeQuit && quitRequests == 1);
    }

    // Audit32 4.5: markEdited alone makes autosave due, and Save As removes the old copy.
    {
        AudioSession saveSession(false);
        MainComponent view(saveSession);
        view.setSize(1200, 800);
        view.setHeadlessDialogMode(true);

        auto& safety = saveSession.getSessionSafety();
        const auto first = tempDir.getChildFile("Audit45First.kantus");
        const auto second = tempDir.getChildFile("Audit45Second.kantus");

        view.saveToFileForTest(first, true);
        safety.setAutosaveIntervalSeconds(0.0);
        safety.markEdited();

        const auto now = juce::Time::currentTimeMillis();
        // The interval setter clamps to one second, so ask at a moment past that window.
        const auto afterInterval = now + 2000;
        const bool dueFromMarkEdited = safety.isDirty() && safety.autosaveDue(afterInterval);
        const bool wroteFromMarkEdited = safety.runAutosave(afterInterval);

        const auto firstAutosave = SessionSafety::getAutosaveFileForProject(first);
        const bool copyBeforeSaveAs = SessionSafety::getAutosaveStateFile(firstAutosave).existsAsFile();

        view.saveToFileForTest(second, true);

        const bool copyGone = ! SessionSafety::getAutosaveStateFile(firstAutosave).existsAsFile();
        const bool switched = safety.getProjectFile() == second;
        const bool ok = dueFromMarkEdited && wroteFromMarkEdited && copyBeforeSaveAs
                        && copyGone && switched;

        check("Audit32 4.5 markEdited alone autosaves, and Save As removes the old autosave"
                  + (ok ? juce::String()
                        : juce::String(" due=") + juce::String(static_cast<int>(dueFromMarkEdited))
                              + " wrote=" + juce::String(static_cast<int>(wroteFromMarkEdited))
                              + " before=" + juce::String(static_cast<int>(copyBeforeSaveAs))
                              + " gone=" + juce::String(static_cast<int>(copyGone))
                              + " switched=" + juce::String(static_cast<int>(switched))),
              ok);
    }

    // Audit32 9.1: MIDI region parameters reach the playback sequence and the offline render,
    // while the stored notes stay untouched.
    {
        int renderCounter = 0;

        auto makeRegion = [&](te::Engine& engine, std::unique_ptr<te::Edit>& editOut,
                              ProjectController*& controllerOut) -> te::MidiClip* {
            editOut = te::Edit::createSingleTrackEdit(engine);
            auto* controller = new ProjectController(engine, *editOut);
            controllerOut = controller;
            auto* track = controller->addMidiTrack("Audit32 MIDI Render");

            if (track == nullptr)
                return nullptr;

            auto plugin = editOut->getPluginCache().createNewPlugin(te::FourOscPlugin::xmlTypeName, {});
            if (plugin != nullptr)
                track->pluginList.insertPlugin(plugin, 0, nullptr);

            const auto start = editOut->tempoSequence.toTime(te::BeatPosition::fromBeats(0.0));
            const auto end = editOut->tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
            return track->insertMIDIClip("Region", { start, end }, nullptr).get();
        };

        auto readSequence = [](te::MidiClip& clip) {
            return clip.getSequence().exportToPlaybackMidiSequence(clip, te::MidiList::TimeBase::beatsRaw, false);
        };

        // Transpose and velocity: the exported sequence changes, the stored note does not.
        {
            std::unique_ptr<te::Edit> edit;
            ProjectController* controller = nullptr;
            auto* clip = makeRegion(session.getEngine(), edit, controller);
            bool sequenceOk = false;
            bool storedOk = false;

            if (clip != nullptr) {
                clip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.07),
                                            te::BeatDuration::fromBeats(0.5), 50, 0, nullptr);
                RegionController::setTranspose(*clip, 2);
                RegionController::setMidiParams({ clip }, std::nullopt, std::nullopt, -99, std::nullopt);

                const auto sequence = readSequence(*clip);
                int noteNumber = -1;
                int velocity = -1;

                for (int i = 0; i < sequence.getNumEvents(); ++i)
                    if (auto* event = sequence.getEventPointer(i))
                        if (event->message.isNoteOn()) {
                            noteNumber = event->message.getNoteNumber();
                            velocity = event->message.getVelocity();
                            break;
                        }

                const auto* stored = clip->getSequence().getNotes().getFirst();
                sequenceOk = noteNumber == 62 && velocity == 1;
                storedOk = stored != nullptr && stored->getNoteNumber() == 60
                           && stored->getVelocity() == 50;
            }

            delete controller;
            check("Audit32 9.1 transpose and velocity apply to playback, not to the stored note",
                  sequenceOk && storedOk);
        }

        // Render: pitch from transpose, onset from delay after quantize, in both time bases.
        {
            auto render = [&](bool proxy,
                              std::optional<int> transpose,
                              std::optional<juce::String> quantize,
                              std::optional<int> strength,
                              std::optional<int> delay,
                              double& onset,
                              double& hz) -> bool {
                std::unique_ptr<te::Edit> edit;
                ProjectController* controller = nullptr;
                auto* clip = makeRegion(session.getEngine(), edit, controller);
                bool ok = false;

                if (clip != nullptr) {
                    clip->setUsesProxy(proxy);
                    clip->getSequence().addNote(60, te::BeatPosition::fromBeats(0.07),
                                                te::BeatDuration::fromBeats(0.5), 100, 0, nullptr);

                    if (transpose.has_value())
                        RegionController::setTranspose(*clip, *transpose);
                    if (quantize.has_value() || strength.has_value() || delay.has_value())
                        RegionController::setMidiParams({ clip }, quantize, strength, std::nullopt, delay);

                    const auto out = tempDir.getChildFile(
                        "audit32-midi-region-" + juce::String(proxy ? "s" : "b")
                        + juce::String(++renderCounter) + ".wav");
                    ProjectController::ExportOptions options;
                    options.range = te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                                  te::TimePosition::fromSeconds(1.0));

                    if (controller->exportWav(out, options).success) {
                        juce::AudioFormatManager formats;
                        formats.registerBasicFormats();
                        std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(out));

                        if (reader != nullptr && reader->lengthInSamples > 0) {
                            juce::AudioBuffer<float> buffer(1, static_cast<int>(reader->lengthInSamples));
                            reader->read(&buffer, 0, buffer.getNumSamples(), 0, true, false);

                            const auto* samples = buffer.getReadPointer(0);
                            int first = -1;
                            for (int i = 0; i < buffer.getNumSamples(); ++i)
                                if (std::abs(samples[i]) > 0.002f) {
                                    first = i;
                                    break;
                                }

                            if (first >= 0) {
                                onset = static_cast<double>(first) / reader->sampleRate;

                                const int window = juce::jmin(4096, buffer.getNumSamples() - first);
                                const int minLag = static_cast<int>(reader->sampleRate / 1200.0);
                                const int maxLag = static_cast<int>(reader->sampleRate / 80.0);
                                double best = 0.0;
                                int bestLag = 0;

                                for (int lag = minLag; lag <= maxLag && lag < window; ++lag) {
                                    double sum = 0.0;
                                    for (int i = 0; i + lag < window; ++i)
                                        sum += static_cast<double>(samples[first + i])
                                               * static_cast<double>(samples[first + i + lag]);

                                    if (sum > best) {
                                        best = sum;
                                        bestLag = lag;
                                    }
                                }

                                hz = bestLag > 0 ? reader->sampleRate / bestLag : 0.0;
                                ok = true;
                            }
                        }
                    }
                }

                delete controller;
                return ok;
            };

            for (int base = 0; base < 2; ++base) {
                const bool proxy = base == 0;
                double onset = 0.0;
                double hz = 0.0;

                const bool plain = render(proxy, std::nullopt, std::nullopt, std::nullopt, std::nullopt, onset, hz);
                const double plainOnset = onset;
                double transposedOnset = 0.0;
                double transposedHz = 0.0;
                const bool transposed = render(proxy, 2, std::nullopt, std::nullopt, std::nullopt,
                                               transposedOnset, transposedHz);
                double delayedOnset = 0.0;
                double delayedHz = 0.0;
                const bool delayed = render(proxy, std::nullopt, std::nullopt, std::nullopt, 480,
                                            delayedOnset, delayedHz);

                const bool pitchOk = plain && transposed
                                     && std::abs(hz - 261.6) < 15.0
                                     && std::abs(transposedHz - 293.7) < 18.0;
                const bool delayOk = delayed
                                     && std::abs((delayedOnset - plainOnset) - 0.25) < 0.02;

                check(juce::String("Audit32 9.1 transpose and delay render in the ")
                          + (proxy ? "seconds" : "beatsRaw") + " time base",
                      pitchOk && delayOk);
            }

            // Quantize strength 0.07 beats: 1/16 at 100 goes to 0.0, at 50 to 0.035.
            for (int base = 0; base < 2; ++base) {
                const bool proxy = base == 0;
                double fullOnset = 0.0;
                double fullHz = 0.0;
                double halfOnset = 0.0;
                double halfHz = 0.0;
                const bool full = render(proxy, std::nullopt, juce::String("1/16"), 100, std::nullopt,
                                         fullOnset, fullHz);
                const bool half = render(proxy, std::nullopt, juce::String("1/16"), 50, std::nullopt,
                                         halfOnset, halfHz);

                check(juce::String("Audit32 9.1 quantize strength 100 and 50 render in the ")
                          + (proxy ? "seconds" : "beatsRaw") + " time base",
                      full && half
                          && std::abs(fullOnset - 0.0) < 0.01
                          && std::abs(halfOnset - 0.0175) < 0.01);
            }
        }
    }

    tempDir.deleteRecursively();
}

} // namespace kantus::tests
