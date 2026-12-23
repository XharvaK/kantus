#include "ui/FinishSongWindow.h"

#include "engine/MessageStallWatch.h"
#include "engine/ProjectController.h"
#include "engine/UndoScope.h"

#include <cmath>

namespace kantus {

namespace {

namespace space = norma::core::space;

constexpr double kHeardDb = 1.0; // a smaller move of a fader is not worth one
constexpr int kMostRows = 10;

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

} // namespace

//==============================================================================
class FinishSongWindow::Worker final : public juce::Thread {
public:
    Worker(FinishSongWindow& window, Job jobToDo, te::TimeRange rangeToHear, double targetLufs,
           std::shared_ptr<std::atomic<bool>> cancelFlag)
        : juce::Thread("KantusFinishSong"),
          session(window.session), safeWindow(&window), job(jobToDo), range(rangeToHear), target(targetLufs),
          cancel(std::move(cancelFlag))
    {
    }

    void run() override
    {
        std::vector<TrackGainProposal> moves;
        MasteringPlan plan;
        auto& edit = session.getEdit();

        if (job == Job::levels) {
            moves = GainStaging::propose(edit, range, -18.0, -1.0, cancel.get());
            std::erase_if(moves, [](const auto& move) { return std::abs(move.deltaDb) < kHeardDb; });
        }

        if (moves.empty() && ! cancel->load(std::memory_order_acquire))
            plan = MasteringAssistant::buildPlan(edit, range, "clean", target, cancel.get());

        session.releaseRenderClaim();
        done.store(true, std::memory_order_release);

        juce::MessageManager::callAsync([window = safeWindow, flag = cancel, moves = std::move(moves), plan,
                                         levels = job == Job::levels]() mutable {
            const ScopedMessageTask task("analysis reply");
            if (window != nullptr && ! flag->load(std::memory_order_acquire))
                window->heard(std::move(moves), std::move(plan), levels);
        });
    }

    std::atomic<bool> done { false };

private:
    AudioSession& session;
    juce::Component::SafePointer<FinishSongWindow> safeWindow;
    Job job;
    te::TimeRange range;
    double target;
    std::shared_ptr<std::atomic<bool>> cancel;
};

//==============================================================================
FinishSongWindow::FinishSongWindow(AudioSession& sessionToUse, NormaLookAndFeel& lookAndFeel,
                                   std::function<void()> onChangedCallback)
    : session(sessionToUse), laf(lookAndFeel), onChanged(std::move(onChangedCallback))
{
    levelsTitle.setText("Levels", juce::dontSendNotification);
    masterTitle.setText("The whole song", juce::dontSendNotification);
    for (auto* title : { &levelsTitle, &masterTitle })
        title->setFont(laf.makeFont(norma::core::text::strong));
    for (auto* text : { &levelsText, &masterText })
        text->setFont(laf.makeFont(norma::core::text::body));
    status.setFont(laf.makeFont(norma::core::text::label));
    for (auto* label : { &levelsTitle, &levelsText, &masterTitle, &masterText, &status }) {
        label->setJustificationType(juce::Justification::topLeft);
        label->setMinimumHorizontalScale(1.0f);
        label->setBorderSize({});
        addAndMakeVisible(*label);
    }

    // Each id is its loudness in LUFS, without the minus sign.
    loudness.setTitle("How loud");
    loudness.addItem("Open and natural (-16 LUFS)", 16);
    loudness.addItem("As loud as streaming (-14 LUFS)", 14);
    loudness.addItem("Loud (-10 LUFS)", 10);
    loudness.setSelectedId(14, juce::dontSendNotification);
    loudness.onChange = [this] {
        // What was measured was for the other loudness.
        if (plan.valid)
            start(Job::master);
        else if (listening && moves.empty())
            start(levelsKnown ? Job::master : Job::levels);
    };
    addAndMakeVisible(loudness);

    finishButton.onClick = [this] {
        if (mastered) {
            if (auto* window = findParentComponentOfClass<juce::DialogWindow>())
                window->closeButtonPressed();
        } else if (levelsKnown)
            finish();
        else
            listen();
    };
    levelsButton.setTooltip("Moves the faders and leaves the master alone. Undo brings them back.");
    levelsButton.onClick = [this] { useLevels(); };
    takeOffButton.onClick = [this] { takeMasterOff(); };
    addAndMakeVisible(finishButton);
    addChildComponent(levelsButton);
    addChildComponent(takeOffButton);

    refresh();
    session.addBackgroundWork(this);
    startTimerHz(4);
}

FinishSongWindow::~FinishSongWindow()
{
    stopTimer();
    cancelAndWaitForEditWork();
    session.removeBackgroundWork(this);
}

void FinishSongWindow::cancelAndWaitForEditWork()
{
    if (cancel != nullptr)
        cancel->store(true, std::memory_order_release);

    if (worker != nullptr) {
        // It may be waiting for the message thread, so that has to go on meanwhile.
        const auto deadline = juce::Time::getMillisecondCounter() + 5000u;
        while (! worker->done.load(std::memory_order_acquire)
               && static_cast<juce::int32>(deadline - juce::Time::getMillisecondCounter()) > 0) {
            if (auto* mm = juce::MessageManager::getInstanceWithoutCreating())
                mm->runDispatchLoopUntil(5);
            else
                juce::Thread::sleep(5);
        }
        worker->stopThread(1000);
        worker.reset();
    }

    listening = false;
    finishing = false;
}

juce::String FinishSongWindow::songNow() const
{
    return undo::makeHistoryPositionSignature(session.getEdit().getUndoManager());
}

void FinishSongWindow::timerCallback()
{
    if (waiting) {
        if (! session.isPlaying() && ! session.isRecording()) {
            waiting = false;
            listen();
        }
        return;
    }

    // What was measured was another song: somebody changed it, or took these steps back.
    if (! listening && levelsKnown && songNow() != heardAt) {
        moves.clear();
        plan = {};
        levelsKnown = levelsMoved = mastered = false;
        songChanged = true;
        refresh();
    }
}

void FinishSongWindow::listen()
{
    if (listening)
        return;

    if (session.isPlaying() || session.isRecording()) {
        waiting = true;
        refresh();
        return;
    }

    start(Job::levels);
}

bool FinishSongWindow::start(Job job)
{
    const bool goOn = finishing;
    cancelAndWaitForEditWork();
    waiting = false;

    if (! session.tryClaimRender()) {
        refresh();
        status.setText("Wait until the bounce is done.", juce::dontSendNotification);
        return false;
    }

    const auto range = session.getProjectController().getDefaultExportRange().value_or(
        te::TimeRange(te::TimePosition(), session.getEdit().getLength()));

    if (job == Job::levels) {
        const auto tracks = te::getAudioTracks(session.getEdit());
        hasVoice = std::any_of(tracks.begin(), tracks.end(), [](auto* track) {
            return ! track->getClips().isEmpty() && GainStaging::placeOf(*track) == MixPlace::voice;
        });
        levelsMoved = false;
        moves.clear();
        levelsKnown = false;
        firstRow = 0;
    }
    plan = {};
    mastered = false;
    listening = true;
    songChanged = false;
    heardAt = songNow();
    finishing = goOn;
    cancel = std::make_shared<std::atomic<bool>>(false);
    worker = std::make_unique<Worker>(*this, job, range, -static_cast<double>(loudness.getSelectedId()), cancel);
    worker->startThread();
    refresh();
    return true;
}

void FinishSongWindow::heard(std::vector<TrackGainProposal> newMoves, MasteringPlan newPlan, bool levelsWereMeasured)
{
    listening = false;
    plan = std::move(newPlan);
    if (levelsWereMeasured) {
        moves = std::move(newMoves);
        levelsKnown = true;
    }

    const bool goOn = std::exchange(finishing, false);
    refresh();
    if (goOn && plan.valid)
        applyPlan();
}

void FinishSongWindow::finish()
{
    if (listening)
        return;

    if (moves.empty()) {
        applyPlan();
        return;
    }

    finishing = true;
    useLevels();
}

void FinishSongWindow::useLevels()
{
    if (listening || moves.empty())
        return;

    if (! GainStaging::apply(session.getEdit(), moves)) {
        finishing = false;
        status.setText("The faders could not be moved.", juce::dontSendNotification);
        return;
    }

    moves.clear();
    levelsMoved = true;
    if (onChanged)
        onChanged();
    // The master depends on the levels, so it is measured now.
    start(Job::master);
}

bool FinishSongWindow::applyPlan()
{
    if (! plan.valid)
        return false;

    juce::String error;
    if (! MasteringAssistant::applyPlan(session.getEdit(), session.getPluginHostManager(), plan, &error)) {
        status.setText(error.isNotEmpty() ? error : "The master could not be put on the song.", juce::dontSendNotification);
        return false;
    }

    mastered = true;
    heardAt = songNow();
    refresh();
    status.setText("Done. Undo takes it back.", juce::dontSendNotification);
    if (onChanged)
        onChanged();
    return true;
}

void FinishSongWindow::takeMasterOff()
{
    if (listening)
        return;

    undo::beginTransaction(session.getEdit(), "Take the Master Off");
    const bool removed = MasteringAssistant::removePlan(session.getEdit());
    mastered = false;
    heardAt = songNow();
    refresh();
    status.setText(removed ? "The master is off." : "There is no master to take off.", juce::dontSendNotification);
    if (removed && onChanged)
        onChanged();
}

//==============================================================================
void FinishSongWindow::refresh()
{
    const bool empty = levelsKnown && moves.empty() && ! plan.valid && ! listening;

    juce::String levels, master, now;
    if (waiting) {
        levels = "Kantus listens to the song when it has stopped, and then says which faders should move.";
    } else if (listening && ! levelsKnown) {
        levels = "Kantus is listening to every track.";
    } else if (! levelsKnown) {
        levels = songChanged ? "The song has changed since Kantus listened to it."
                             : "Kantus listens to every track and says which faders should move.";
    } else if (! moves.empty()) {
        levels = hasVoice ? "This puts the voice in front, drums and bass close behind it, and the rest around them."
                          : "This puts drums and bass in front, and the rest around them.";
        now = "Nothing has changed yet.";
    } else if (empty) {
        levels = "There is nothing to hear in the song yet.";
    } else {
        levels = levelsMoved ? "The faders have moved. Undo brings them back." : "The levels are right.";
    }

    if (plan.valid) {
        master = (mastered ? "It was at " : "It is at ") + juce::String(plan.inputLufs, 1)
                 + (mastered ? " LUFS and comes out at " : " LUFS now and will come out at ")
                 + juce::String(plan.predictedLufs, 1) + ". " + MasteringAssistant::describe(plan);
        now = levelsMoved ? "The master has not changed yet." : "Nothing has changed yet.";
    } else if (listening && levelsKnown) {
        master = "Kantus is listening to the whole song.";
    } else if (! moves.empty()) {
        master = "Kantus listens to it once the levels are right, and then sets its tone and loudness.";
    } else if (! empty) {
        master = "Then come the tone and the loudness of the finished song.";
    }

    levelsText.setText(levels, juce::dontSendNotification);
    masterText.setText(master, juce::dontSendNotification);
    status.setText(now, juce::dontSendNotification);

    finishButton.setButtonText(mastered ? "Close" : songChanged ? "Listen again" : ! levelsKnown || empty ? "Listen" : moves.empty() ? "Master it" : "Balance and master");
    finishButton.setEnabled(! listening && ! waiting && (! levelsKnown || ! moves.empty() || plan.valid));
    levelsButton.setVisible(! moves.empty());
    levelsButton.setEnabled(! listening);
    takeOffButton.setVisible(MasteringAssistant::isApplied(session.getEdit()));
    takeOffButton.setEnabled(! listening);

    applyThemeColours();
    fitHeight();
    resized();
    repaint();
}

void FinishSongWindow::applyThemeColours()
{
    const auto& t = laf.theme();
    for (auto* title : { &levelsTitle, &masterTitle })
        title->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_primary));
    for (auto* text : { &levelsText, &masterText })
        text->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
    status.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_tertiary));
    laf.makeMain(finishButton);
}

void FinishSongWindow::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

int FinishSongWindow::rowHeight() const noexcept
{
    return px(space::s24);
}

int FinishSongWindow::textHeight(const juce::Label& label) const
{
    juce::AttributedString words;
    words.append(label.getText().isNotEmpty() ? label.getText() : juce::String(" "), label.getFont());
    juce::TextLayout layout;
    layout.createLayout(words, static_cast<float>(px(space::s48 * 9.5f) - 2 * px(space::s16)));
    return px(std::ceil(layout.getHeight() / norma::core::text::body.lineHeight) * norma::core::text::body.lineHeight + space::s4);
}

void FinishSongWindow::fitHeight()
{
    const int rows = juce::jmin(kMostRows, static_cast<int>(moves.size()));
    setSize(px(space::s48 * 9.5f),
            2 * px(space::s16) + 2 * px(space::s8) + px(space::s16) + 2 * px(norma::core::size::controlMd) // the edges, the line and buttons below, the heading
                + px(space::s20) + textHeight(levelsText) + rows * rowHeight() + (rows > 0 ? px(space::s4) : 0)
                + px(space::s16) + px(space::s8) + textHeight(masterText));
}

void FinishSongWindow::resized()
{
    auto area = getLocalBounds().reduced(px(space::s16));
    laf.placeButtons(area.removeFromBottom(px(norma::core::size::controlMd)), { &finishButton, &levelsButton, &takeOffButton });
    area.removeFromBottom(px(space::s8));
    status.setBounds(area.removeFromBottom(px(space::s16)));
    area.removeFromBottom(px(space::s8));

    levelsTitle.setBounds(area.removeFromTop(px(space::s20)));
    levelsText.setBounds(area.removeFromTop(textHeight(levelsText)));
    rowsBounds = area.removeFromTop(juce::jmin(kMostRows, static_cast<int>(moves.size())) * rowHeight()
                                    + (moves.empty() ? 0 : px(space::s4)))
                     .withTrimmedTop(moves.empty() ? 0 : px(space::s4));
    area.removeFromTop(px(space::s16));

    auto heading = area.removeFromTop(px(norma::core::size::controlMd));
    masterTitle.setBounds(heading.removeFromLeft(px(space::s48 * 3.0f)).withTrimmedTop(px(space::s4)));
    loudness.setBounds(heading.removeFromRight(px(space::s48 * 5.25f)));
    area.removeFromTop(px(space::s8));
    masterText.setBounds(area);
}

void FinishSongWindow::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    const int most = juce::jmax(0, static_cast<int>(moves.size()) - kMostRows);
    if (most == 0 || wheel.deltaY == 0.0f)
        return;
    firstRow = juce::jlimit(0, most, firstRow + (wheel.deltaY > 0.0f ? -1 : 1));
    repaint();
}

void FinishSongWindow::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(t.surface_chrome));

    auto area = rowsBounds;
    for (int i = firstRow; i < static_cast<int>(moves.size()) && area.getHeight() >= rowHeight(); ++i) {
        const auto& move = moves[static_cast<std::size_t>(i)];
        auto row = area.removeFromTop(rowHeight()).reduced(0, px(space::s2));
        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRoundedRectangle(row.toFloat(), norma::core::radius::sm);

        row.reduce(px(space::s8), 0);
        const auto amount = row.removeFromRight(px(space::s48 * 1.25f));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.drawText((move.deltaDb >= 0.0 ? "+" : "") + juce::String(move.deltaDb, 1) + " dB", amount,
                   juce::Justification::centredRight, true);
        g.setColour(NormaLookAndFeel::colour(t.text_secondary));
        g.drawText(move.deltaDb > 0.0 ? "louder" : "softer",
                   row.removeFromRight(px(space::s48 * 3.5f)), juce::Justification::centredRight, true);
        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.setFont(laf.makeFont(norma::core::text::body));
        g.drawText(move.name.isNotEmpty() ? move.name : juce::String("Track"), row, juce::Justification::centredLeft, true);
    }
}

void FinishSongWindow::waitForListeningForTest(int timeoutMs)
{
    const auto deadline = juce::Time::getMillisecondCounter() + static_cast<juce::uint32>(juce::jmax(1, timeoutMs));
    while (listening && static_cast<juce::int32>(deadline - juce::Time::getMillisecondCounter()) > 0)
        juce::MessageManager::getInstance()->runDispatchLoopUntil(10);
}

} // namespace kantus
