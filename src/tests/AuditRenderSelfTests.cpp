#include "tests/AuditRenderSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/ExportController.h"
#include "engine/FreezeController.h"
#include "engine/ProjectController.h"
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

    tempDir.deleteRecursively();
}

} // namespace kantus::tests
