#include "ui/MasteringWindow.h"

#include "engine/AudioSession.h"
#include "engine/MessageStallWatch.h"
#include "engine/ProjectController.h"

#include <cmath>

namespace kantus {

class MasteringWindow::WorkerThread final : public juce::Thread {
public:
    WorkerThread(AudioSession* sessionIn,
                 te::TimeRange rangeIn,
                 std::shared_ptr<std::atomic<bool>> aliveIn,
                 std::shared_ptr<std::atomic<std::uint64_t>> reqCounterIn,
                 std::uint64_t requestIdIn,
                 std::shared_ptr<std::atomic<bool>> cancelIn,
                 std::shared_ptr<std::atomic<bool>> doneIn,
                 juce::Component::SafePointer<MasteringWindow> safeThisIn)
        : juce::Thread("KantusMasteringWorker"),
          sessionPtr(sessionIn),
          actualRange(rangeIn),
          alive(std::move(aliveIn)),
          reqCounter(std::move(reqCounterIn)),
          requestId(requestIdIn),
          cancel(std::move(cancelIn)),
          done(std::move(doneIn)),
          safeThis(safeThisIn)
    {
    }

    void run() override
    {
        MasteringPlan built;
        if (! threadShouldExit()
            && alive->load(std::memory_order_acquire)
            && ! cancel->load(std::memory_order_acquire)
            && reqCounter->load(std::memory_order_acquire) == requestId) {
            built = MasteringAssistant::buildPlan(sessionPtr->getEdit(), actualRange, "clean", -14.0, cancel.get());
        }
        sessionPtr->releaseRenderClaim();
        done->store(true, std::memory_order_release);

        if (! threadShouldExit()
            && alive->load(std::memory_order_acquire)
            && juce::MessageManager::getInstanceWithoutCreating() != nullptr) {
            juce::MessageManager::callAsync([safeThis = safeThis,
                                             alive = alive,
                                             reqCounter = reqCounter,
                                             requestId = requestId,
                                             built = std::move(built)]() mutable {
                const ScopedMessageTask task("analysis reply");
                if (safeThis == nullptr || ! alive->load(std::memory_order_acquire)
                    || reqCounter->load(std::memory_order_acquire) != requestId)
                    return;

                safeThis->analysing = false;
                safeThis->plan = std::move(built);
                safeThis->analyseButton.setEnabled(true);
                safeThis->applyButton.setEnabled(safeThis->plan.valid);
                safeThis->refreshLabels();
            });
        }
    }

private:
    AudioSession* sessionPtr = nullptr;
    te::TimeRange actualRange;
    std::shared_ptr<std::atomic<bool>> alive;
    std::shared_ptr<std::atomic<std::uint64_t>> reqCounter;
    std::uint64_t requestId = 0;
    std::shared_ptr<std::atomic<bool>> cancel;
    std::shared_ptr<std::atomic<bool>> done;
    juce::Component::SafePointer<MasteringWindow> safeThis;
};

MasteringWindow::MasteringWindow(AudioSession& sessionToUse,
                                 NormaLookAndFeel& lookAndFeel,
                                 std::function<void()> onChangedCallback)
    : session(sessionToUse),
      laf(lookAndFeel),
      onChanged(std::move(onChangedCallback))
{
    setSize(juce::roundToInt(norma::core::space::s48 * 10.5f),
            juce::roundToInt(norma::core::space::s48 * 7.5f));

    title.setText("Mastering Assistant", juce::dontSendNotification);
    title.setFont(laf.makeFont(norma::core::text::title));
    addAndMakeVisible(title);

    auto setupLabel = [this](juce::Label& label) {
        label.setFont(laf.makeFont(norma::core::text::body));
        label.setJustificationType(juce::Justification::topLeft);
        addAndMakeVisible(label);
    };
    setupLabel(inputLabel);
    setupLabel(predictedLabel);

    status.setFont(laf.makeFont(norma::core::text::label));
    addAndMakeVisible(status);

    analyseButton.onClick = [this] { analyse(); };
    applyButton.onClick = [this] { apply(); };
    removeButton.onClick = [this] { remove(); };
    applyButton.setEnabled(false);
    addAndMakeVisible(analyseButton);
    addAndMakeVisible(applyButton);
    addAndMakeVisible(removeButton);

    applyThemeColours();
    refreshLabels();
    session.addBackgroundWork(this);
}

MasteringWindow::~MasteringWindow()
{
    aliveToken->store(false, std::memory_order_release);
    activeRequestId->fetch_add(1, std::memory_order_acq_rel);
    cancelAndWaitForEditWork();
    session.removeBackgroundWork(this);
}

void MasteringWindow::cancelAndWaitForEditWork()
{
    cancelRequested->store(true, std::memory_order_release);
    if (workerThread != nullptr) {
        workerThread->signalThreadShouldExit();
        const auto deadline = juce::Time::getMillisecondCounter() + 5000u;
        while ((workerThread->isThreadRunning() || ! workerDone->load(std::memory_order_acquire))
               && static_cast<juce::int32>(deadline - juce::Time::getMillisecondCounter()) > 0) {
            if (auto* mm = juce::MessageManager::getInstanceWithoutCreating())
                mm->runDispatchLoopUntil(5);
            else
                juce::Thread::sleep(5);
        }
        workerThread->stopThread(1000);
        workerThread.reset();
    }
    analysing = false;
    analyseButton.setEnabled(true);
    applyButton.setEnabled(plan.valid);
    removeButton.setEnabled(MasteringAssistant::isApplied(session.getEdit()));
}

void MasteringWindow::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void MasteringWindow::applyThemeColours()
{
    const auto& theme = laf.theme();

    title.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_primary));

    for (auto* label : { &inputLabel, &predictedLabel })
        label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));

    status.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_tertiary));
}

void MasteringWindow::analyse()
{
    if (! workerDone->load(std::memory_order_acquire))
        cancelAndWaitForEditWork();

    if (! session.tryClaimRender()) {
        status.setText("Another render is already running.", juce::dontSendNotification);
        return;
    }

    const auto range = session.getProjectController().getDefaultExportRange();
    const auto actualRange = range.has_value()
                                 ? *range
                                 : te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                                 te::TimePosition::fromSeconds(0.0)
                                                     + session.getEdit().getLength());

    const auto requestId = activeRequestId->fetch_add(1, std::memory_order_acq_rel) + 1;
    cancelRequested->store(false, std::memory_order_release);
    workerDone->store(false, std::memory_order_release);
    analysing = true;
    analyseButton.setEnabled(false);
    applyButton.setEnabled(false);
    // Remove must not edit the same Edit the worker is rendering.
    removeButton.setEnabled(false);
    status.setText("Analyzing mix...", juce::dontSendNotification);

    auto* sessionPtr = &session;
    auto alive = aliveToken;
    auto reqCounter = activeRequestId;
    auto cancel = cancelRequested;
    auto done = workerDone;
    juce::Component::SafePointer<MasteringWindow> safeThis(this);

    workerThread = std::make_unique<WorkerThread>(
        sessionPtr, actualRange, alive, reqCounter, requestId, cancel, done, safeThis);
    workerThread->startThread();
}

void MasteringWindow::waitForAnalysisForTest(int timeoutMs)
{
    const auto deadline = juce::Time::getMillisecondCounter() + static_cast<juce::uint32>(juce::jmax(1, timeoutMs));
    while (analysing && static_cast<juce::int32>(deadline - juce::Time::getMillisecondCounter()) > 0) {
        if (auto* mm = juce::MessageManager::getInstanceWithoutCreating())
            mm->runDispatchLoopUntil(10);
        else
            juce::Thread::sleep(10);
    }
}

void MasteringWindow::apply()
{
    if (!plan.valid)
        return;

    juce::String error;
    if (MasteringAssistant::applyPlan(session.getEdit(), session.getPluginHostManager(), plan, &error)) {
        // refreshLabels() rewrites the status line, so the result text comes after it.
        refreshLabels();
        status.setText("Applied. " + juce::String(plan.predictedLufs, 1) + " LUFS predicted.",
                       juce::dontSendNotification);
        if (onChanged)
            onChanged();
    } else {
        status.setText(error.isNotEmpty() ? error : "Could not apply the plan",
                       juce::dontSendNotification);
    }
}

void MasteringWindow::remove()
{
    session.getEdit().getUndoManager().beginNewTransaction("Remove Mastering Assistant");
    const bool removed = MasteringAssistant::removePlan(session.getEdit());
    plan = {};
    refreshLabels();
    status.setText(removed ? "Mastering plugins and gain removed." : "Nothing to remove.",
                   juce::dontSendNotification);

    if (removed && onChanged)
        onChanged();
}

void MasteringWindow::refreshLabels()
{
    if (plan.valid) {
        inputLabel.setText("Input  " + juce::String(plan.inputLufs, 1) + " LUFS, true peak "
                               + juce::String(plan.inputTruePeak, 1) + " dBTP, LRA "
                               + juce::String(plan.loudnessRange, 1) + " LU",
                           juce::dontSendNotification);
        predictedLabel.setText("Plan  gain " + juce::String(plan.gainDb, 1) + " dB, tilt "
                                   + juce::String(plan.tiltDb, 1) + " dB, ratio "
                                   + juce::String(plan.compressRatio, 1) + ", ceiling "
                                   + juce::String(plan.ceilingDb, 1) + " dBTP\nPredicted "
                                   + juce::String(plan.predictedLufs, 1) + " LUFS, "
                                   + juce::String(plan.predictedTruePeak, 1) + " dBTP",
                               juce::dontSendNotification);
        status.setText("Plan ready. Nothing has changed yet.", juce::dontSendNotification);
    } else {
        inputLabel.setText("No measurement yet.", juce::dontSendNotification);
        predictedLabel.setText("Analyse the cycle or the whole song to build a plan.",
                               juce::dontSendNotification);
        status.setText("No AI, no cloud. Measurement plus rules.", juce::dontSendNotification);
    }

    applyButton.setEnabled(plan.valid);
    removeButton.setEnabled(MasteringAssistant::isApplied(session.getEdit()));
}

void MasteringWindow::paint(juce::Graphics& g)
{
    g.fillAll(NormaLookAndFeel::colour(laf.theme().surface_chrome));
}

void MasteringWindow::resized()
{
    auto area = getLocalBounds().reduced(juce::roundToInt(norma::core::space::s16));
    title.setBounds(area.removeFromTop(juce::roundToInt(norma::core::space::s32)));
    area.removeFromTop(juce::roundToInt(norma::core::space::s8));
    inputLabel.setBounds(area.removeFromTop(juce::roundToInt(norma::core::space::s24)));
    predictedLabel.setBounds(area.removeFromTop(juce::roundToInt(norma::core::space::s48)));
    status.setBounds(area.removeFromTop(juce::roundToInt(norma::core::space::s24)));

    auto buttons = area.removeFromBottom(juce::roundToInt(norma::core::size::controlMd));
    analyseButton.setBounds(buttons.removeFromLeft(juce::roundToInt(norma::core::space::s48 * 2.0f)));
    buttons.removeFromLeft(juce::roundToInt(norma::core::space::s8));
    applyButton.setBounds(buttons.removeFromLeft(juce::roundToInt(norma::core::space::s48 * 1.5f)));
    buttons.removeFromLeft(juce::roundToInt(norma::core::space::s8));
    removeButton.setBounds(buttons.removeFromLeft(juce::roundToInt(norma::core::space::s48 * 1.7f)));
}

} // namespace kantus
