#include "ui/GainStagingWindow.h"

#include "engine/AudioSession.h"
#include "engine/MessageStallWatch.h"
#include "engine/ProjectController.h"

#include <cmath>

namespace kantus {

namespace {

constexpr float kRowsPerWheelUnit = 8.0f;

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

int proposalRowHeight() noexcept
{
    return px(norma::core::space::s24);
}

} // namespace

class GainStagingWindow::WorkerThread final : public juce::Thread {
public:
    WorkerThread(AudioSession* sessionIn,
                 te::TimeRange rangeIn,
                 std::shared_ptr<std::atomic<bool>> aliveIn,
                 std::shared_ptr<std::atomic<std::uint64_t>> reqCounterIn,
                 std::uint64_t requestIdIn,
                 std::shared_ptr<std::atomic<bool>> cancelIn,
                 std::shared_ptr<std::atomic<bool>> doneIn,
                 juce::Component::SafePointer<GainStagingWindow> safeThisIn)
        : juce::Thread("KantusGainStagingWorker"),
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
        std::vector<TrackGainProposal> result;
        if (! threadShouldExit()
            && alive->load(std::memory_order_acquire)
            && ! cancel->load(std::memory_order_acquire)
            && reqCounter->load(std::memory_order_acquire) == requestId) {
            result = GainStaging::propose(sessionPtr->getEdit(), actualRange, -18.0, -1.0, cancel.get());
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
                                             result = std::move(result)]() mutable {
                const ScopedMessageTask task("analysis reply");
                if (safeThis == nullptr || ! alive->load(std::memory_order_acquire)
                    || reqCounter->load(std::memory_order_acquire) != requestId)
                    return;

                safeThis->analysing = false;
                safeThis->proposals = std::move(result);
                safeThis->firstVisibleProposal = 0;
                safeThis->analyseButton.setEnabled(true);
                safeThis->applyButton.setEnabled(! safeThis->proposals.empty());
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
    juce::Component::SafePointer<GainStagingWindow> safeThis;
};

GainStagingWindow::GainStagingWindow(AudioSession& sessionToUse,
                                     NormaLookAndFeel& lookAndFeel,
                                     std::function<void()> onChangedCallback)
    : session(sessionToUse),
      laf(lookAndFeel),
      onChanged(std::move(onChangedCallback))
{
    setSize(juce::roundToInt(norma::core::space::s48 * 10.5f),
            juce::roundToInt(norma::core::space::s48 * 8.0f));

    title.setText("Balance the levels", juce::dontSendNotification);
    title.setFont(laf.makeFont(norma::core::text::title));
    addAndMakeVisible(title);

    summary.setFont(laf.makeFont(norma::core::text::body));
    summary.setJustificationType(juce::Justification::topLeft);
    addAndMakeVisible(summary);

    status.setFont(laf.makeFont(norma::core::text::label));
    addAndMakeVisible(status);

    analyseButton.onClick = [this] { analyse(); };
    applyButton.onClick = [this] { apply(); };
    applyButton.setEnabled(false);
    addAndMakeVisible(analyseButton);
    addAndMakeVisible(applyButton);

    applyThemeColours();
    refreshLabels();
    session.addBackgroundWork(this);
}

GainStagingWindow::~GainStagingWindow()
{
    aliveToken->store(false, std::memory_order_release);
    activeRequestId->fetch_add(1, std::memory_order_acq_rel);
    cancelAndWaitForEditWork();
    session.removeBackgroundWork(this);
}

void GainStagingWindow::cancelAndWaitForEditWork()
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
}

void GainStagingWindow::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void GainStagingWindow::applyThemeColours()
{
    const auto& theme = laf.theme();

    title.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_primary));
    summary.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));
    status.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_tertiary));
}

void GainStagingWindow::analyse()
{
    if (! workerDone->load(std::memory_order_acquire))
        cancelAndWaitForEditWork();

    if (! session.tryClaimRender()) {
        status.setText("A bounce is already running.", juce::dontSendNotification);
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
    status.setText("Listening to every track...", juce::dontSendNotification);

    auto* sessionPtr = &session;
    auto alive = aliveToken;
    auto reqCounter = activeRequestId;
    auto cancel = cancelRequested;
    auto done = workerDone;
    juce::Component::SafePointer<GainStagingWindow> safeThis(this);

    workerThread = std::make_unique<WorkerThread>(
        sessionPtr, actualRange, alive, reqCounter, requestId, cancel, done, safeThis);
    workerThread->startThread();
}

void GainStagingWindow::waitForAnalysisForTest(int timeoutMs)
{
    const auto deadline = juce::Time::getMillisecondCounter() + static_cast<juce::uint32>(juce::jmax(1, timeoutMs));
    while (analysing && static_cast<juce::int32>(deadline - juce::Time::getMillisecondCounter()) > 0) {
        if (auto* mm = juce::MessageManager::getInstanceWithoutCreating())
            mm->runDispatchLoopUntil(10);
        else
            juce::Thread::sleep(10);
    }
}

void GainStagingWindow::apply()
{
    if (proposals.empty())
        return;

    const int count = static_cast<int>(proposals.size());

    if (GainStaging::apply(session.getEdit(), proposals)) {
        proposals.clear();
        firstVisibleProposal = 0;
        applyButton.setEnabled(false);
        // refreshLabels() rewrites the status line, so the result text comes after it.
        refreshLabels();
        status.setText("Changed " + juce::String(count)
                           + (count == 1 ? " fader." : " faders."),
                       juce::dontSendNotification);

        if (onChanged)
            onChanged();
    } else {
        status.setText("The faders could not be changed.", juce::dontSendNotification);
    }
}

void GainStagingWindow::refreshLabels()
{
    if (proposals.empty()) {
        summary.setText("Kantus listens to the cycle or the whole song and suggests where each fader should be.",
                        juce::dontSendNotification);
        status.setText("Aims at -18 LUFS per track, peaks under -1 dB. Nothing has changed yet.",
                       juce::dontSendNotification);
    } else {
        summary.setText(juce::String(static_cast<int>(proposals.size()))
                            + (proposals.size() == 1 ? " track heard." : " tracks heard.")
                            + " Aims at -18 LUFS, peaks under -1 dB.",
                        juce::dontSendNotification);
        status.setText("Only suggestions so far. One Undo takes them all back.",
                       juce::dontSendNotification);
    }

    clampFirstVisibleProposal();
    repaint();
}

void GainStagingWindow::clampFirstVisibleProposal()
{
    const int visibleRows = juce::jmax(1, rowsBounds.getHeight() / proposalRowHeight());
    const int maxFirst = juce::jmax(0, static_cast<int>(proposals.size()) - visibleRows);
    firstVisibleProposal = juce::jlimit(0, maxFirst, firstVisibleProposal);
}

void GainStagingWindow::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    if (wheel.deltaY == 0.0f)
        return;

    const int rows = juce::jmax(1, juce::roundToInt(std::abs(wheel.deltaY) * kRowsPerWheelUnit));
    firstVisibleProposal += wheel.deltaY > 0.0f ? -rows : rows;
    clampFirstVisibleProposal();
    repaint();
}

void GainStagingWindow::paint(juce::Graphics& g)
{
    const auto& theme = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(theme.surface_chrome));

    if (proposals.empty() || rowsBounds.isEmpty())
        return;

    const int rowHeight = proposalRowHeight();
    const auto nameFont = laf.makeFont(norma::core::text::body);
    const auto detailFont = laf.makeFont(norma::core::text::label);

    auto area = rowsBounds;

    for (int index = firstVisibleProposal; index < static_cast<int>(proposals.size()); ++index) {
        if (area.getHeight() < rowHeight)
            break;

        const auto& proposal = proposals[static_cast<std::size_t>(index)];

        auto row = area.removeFromTop(rowHeight).reduced(0, px(norma::core::space::s2));
        g.setColour(NormaLookAndFeel::colour(theme.surface_sunken));
        g.fillRoundedRectangle(row.toFloat(), norma::core::radius::sm);

        auto textArea = row.reduced(px(norma::core::space::s8), 0);
        g.setFont(nameFont);
        g.setColour(NormaLookAndFeel::colour(theme.text_primary));
        g.drawText(proposal.name.isNotEmpty() ? proposal.name : juce::String("Track"),
                   textArea, juce::Justification::centredLeft, true);

        const auto detail = juce::String(proposal.integratedLufs, 1) + " to "
                            + juce::String(proposal.predictedLufs, 1) + " LUFS  "
                            + (proposal.deltaDb >= 0.0 ? "+" : "")
                            + juce::String(proposal.deltaDb, 1) + " dB"
                            + (proposal.clipped ? "  (ceiling)" : "");

        g.setFont(detailFont);
        g.setColour(NormaLookAndFeel::colour(proposal.clipped ? theme.accent_fill
                                                              : theme.text_secondary));
        g.drawText(detail, textArea, juce::Justification::centredRight, true);
    }
}

void GainStagingWindow::resized()
{
    auto area = getLocalBounds().reduced(px(norma::core::space::s16));
    title.setBounds(area.removeFromTop(px(norma::core::space::s32)));
    area.removeFromTop(px(norma::core::space::s8));
    summary.setBounds(area.removeFromTop(px(norma::core::space::s24)));
    area.removeFromTop(px(norma::core::space::s8));
    status.setBounds(area.removeFromBottom(px(norma::core::space::s24)));

    auto buttons = area.removeFromBottom(px(norma::core::size::controlMd));
    area.removeFromBottom(px(norma::core::space::s8));
    analyseButton.setBounds(buttons.removeFromLeft(px(norma::core::space::s48 * 2.0f)));
    buttons.removeFromLeft(px(norma::core::space::s8));
    applyButton.setBounds(buttons.removeFromLeft(px(norma::core::space::s48 * 1.5f)));

    rowsBounds = area;
    clampFirstVisibleProposal();
}

} // namespace kantus
