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
                 double targetLufsIn,
                 std::shared_ptr<std::atomic<bool>> aliveIn,
                 std::shared_ptr<std::atomic<std::uint64_t>> reqCounterIn,
                 std::uint64_t requestIdIn,
                 std::shared_ptr<std::atomic<bool>> cancelIn,
                 std::shared_ptr<std::atomic<bool>> doneIn,
                 juce::Component::SafePointer<MasteringWindow> safeThisIn)
        : juce::Thread("KantusMasteringWorker"),
          sessionPtr(sessionIn),
          actualRange(rangeIn),
          targetLufs(targetLufsIn),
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
            built = MasteringAssistant::buildPlan(sessionPtr->getEdit(), actualRange, "clean", targetLufs, cancel.get());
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
    double targetLufs = -14.0;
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
    setSize(juce::roundToInt(norma::core::space::s48 * 9.0f),
            juce::roundToInt(norma::core::space::s48 * 5.5f));

    loudnessLabel.setText("How loud", juce::dontSendNotification);
    loudnessLabel.setFont(laf.makeFont(norma::core::text::label));
    addAndMakeVisible(loudnessLabel);
    // Each id is its loudness in LUFS, without the minus sign.
    loudnessBox.setTitle("How loud");
    loudnessBox.addItem("Open and natural (-16 LUFS)", 16);
    loudnessBox.addItem("As loud as streaming (-14 LUFS)", 14);
    loudnessBox.addItem("Loud (-10 LUFS)", 10);
    loudnessBox.setSelectedId(14, juce::dontSendNotification);
    loudnessBox.onChange = [this] {
        // What was suggested was for the other loudness.
        if (plan.valid || analysing)
            analyse();
    };
    addAndMakeVisible(loudnessBox);

    summary.setFont(laf.makeFont(norma::core::text::body));
    details.setFont(laf.makeFont(norma::core::text::label));
    status.setFont(laf.makeFont(norma::core::text::label));
    for (auto* label : { &summary, &details, &status }) {
        label->setJustificationType(juce::Justification::topLeft);
        label->setMinimumHorizontalScale(1.0f);
        addAndMakeVisible(*label);
    }

    analyseButton.onClick = [this] { analyse(); };
    applyButton.onClick = [this] { apply(); };
    removeButton.onClick = [this] { remove(); };
    applyButton.setEnabled(false);
    addAndMakeVisible(analyseButton);
    addAndMakeVisible(applyButton);
    addAndMakeVisible(removeButton);

    applyThemeColours();
    refreshLabels();
    resized();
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

    loudnessLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));
    summary.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_primary));
    details.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));
    status.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_tertiary));
    // First it listens, then there is something to use.
    laf.makeMain(plan.valid ? applyButton : analyseButton);
    NormaLookAndFeel::makePlain(plan.valid ? analyseButton : applyButton);
}

void MasteringWindow::analyse()
{
    if (! workerDone->load(std::memory_order_acquire))
        cancelAndWaitForEditWork();

    if (! session.tryClaimRender()) {
        status.setText("Wait until the bounce is done.", juce::dontSendNotification);
        return;
    }

    const auto range = session.getProjectController().getDefaultExportRange();
    const auto actualRange = range.has_value()
                                 ? *range
                                 : te::TimeRange(te::TimePosition::fromSeconds(0.0),
                                                 te::TimePosition::fromSeconds(0.0)
                                                     + session.getEdit().getLength());

    const double targetLufs = -static_cast<double>(loudnessBox.getSelectedId());
    const auto requestId = activeRequestId->fetch_add(1, std::memory_order_acq_rel) + 1;
    cancelRequested->store(false, std::memory_order_release);
    workerDone->store(false, std::memory_order_release);
    analysing = true;
    analyseButton.setEnabled(false);
    applyButton.setEnabled(false);
    // Remove must not edit the same Edit the worker is rendering.
    removeButton.setEnabled(false);
    status.setText("Listening to the song...", juce::dontSendNotification);

    auto* sessionPtr = &session;
    auto alive = aliveToken;
    auto reqCounter = activeRequestId;
    auto cancel = cancelRequested;
    auto done = workerDone;
    juce::Component::SafePointer<MasteringWindow> safeThis(this);

    workerThread = std::make_unique<WorkerThread>(
        sessionPtr, actualRange, targetLufs, alive, reqCounter, requestId, cancel, done, safeThis);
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
        status.setText("Done. Undo takes it back.", juce::dontSendNotification);
        if (onChanged)
            onChanged();
    } else {
        status.setText(error.isNotEmpty() ? error : "It could not be put on the song.",
                       juce::dontSendNotification);
    }
}

void MasteringWindow::remove()
{
    session.getEdit().getUndoManager().beginNewTransaction("Remove Mastering");
    const bool removed = MasteringAssistant::removePlan(session.getEdit());
    plan = {};
    refreshLabels();
    status.setText(removed ? "The mastering is off." : "There is no mastering to take off.",
                   juce::dontSendNotification);

    if (removed && onChanged)
        onChanged();
}

void MasteringWindow::refreshLabels()
{
    applyThemeColours();

    if (plan.valid) {
        summary.setText("The song is at " + juce::String(plan.inputLufs, 1) + " LUFS now. With this it comes out at "
                            + juce::String(plan.predictedLufs, 1) + " LUFS.",
                        juce::dontSendNotification);
        details.setText(MasteringAssistant::describe(plan), juce::dontSendNotification);
        status.setText("Nothing has changed yet.", juce::dontSendNotification);
    } else {
        summary.setText("Kantus listens to the cycle, or to the whole song when the cycle is off. Then it suggests "
                        "the tone and the loudness of the finished song.",
                        juce::dontSendNotification);
        details.setText({}, juce::dontSendNotification);
        status.setText({}, juce::dontSendNotification);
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
    laf.placeButtons(area.removeFromBottom(juce::roundToInt(norma::core::size::controlMd)),
                     { &applyButton, &analyseButton, &removeButton });
    area.removeFromBottom(juce::roundToInt(norma::core::space::s8));
    status.setBounds(area.removeFromBottom(juce::roundToInt(norma::core::space::s20)));
    auto choice = area.removeFromTop(juce::roundToInt(norma::core::size::controlMd));
    loudnessLabel.setBounds(choice.removeFromLeft(laf.fittedWidth(loudnessLabel) + juce::roundToInt(norma::core::space::s8)));
    loudnessBox.setBounds(choice);
    area.removeFromTop(juce::roundToInt(norma::core::space::s12));
    summary.setBounds(area.removeFromTop(juce::roundToInt(norma::core::space::s32 + norma::core::space::s8)));
    details.setBounds(area);
}

} // namespace kantus
