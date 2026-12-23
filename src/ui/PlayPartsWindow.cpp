#include "ui/PlayPartsWindow.h"

#include "engine/AudioSession.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace kantus {

namespace {

namespace space = norma::core::space;
namespace size = norma::core::size;

constexpr int kMostRows = 9;

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

} // namespace

//==============================================================================
juce::Array<te::EditItemID> PlayPartsWindow::regionsOf(te::AudioTrack& track)
{
    juce::Array<te::EditItemID> ids;
    for (auto* clip : track.getClips())
        if (auto* notes = dynamic_cast<te::MidiClip*>(clip);
            notes != nullptr && ! notes->isMuted() && notes->getSequence().getNumNotes() > 0)
            ids.add(notes->itemID);
    return ids;
}

PlayPartsWindow::PlayPartsWindow(AudioSession& sessionToUse, NormaLookAndFeel& lookAndFeel,
                                 const juce::Array<te::EditItemID>& regions, std::function<void()> onChangedCallback)
    : session(sessionToUse), laf(lookAndFeel), onChanged(std::move(onChangedCallback))
{
    for (auto* track : te::getAudioTracks(session.getEdit())) {
        auto part = std::make_unique<Part>();
        AudioImitation::Suggestion suggestion;
        int mostNotes = 0;

        for (auto* clip : track->getClips()) {
            auto* notes = dynamic_cast<te::MidiClip*>(clip);
            if (notes == nullptr || ! regions.contains(notes->itemID))
                continue;
            part->regions.push_back(std::make_unique<AudioImitation>(session, notes->itemID));
            // The fullest region says best what the part is.
            if (const int count = notes->getSequence().getNumNotes(); count > mostNotes) {
                mostNotes = count;
                suggestion = AudioImitation::suggestFor(*notes);
            }
        }
        if (part->regions.empty())
            continue;

        part->name = track->getName();
        part->source = suggestion.source;
        part->tick.setButtonText(part->name);
        part->tick.setTooltip("Untick a part to leave it as it is.");
        part->tick.setToggleState(! track->isMuted(true), juce::dontSendNotification);
        part->tick.onClick = [this] { refresh(); };
        part->words.setFont(laf.makeFont(norma::core::text::body));
        NormaLookAndFeel::makeField(part->words);
        part->words.setTitle("Play " + part->name + " as");
        part->words.setText(suggestion.prompt, juce::dontSendNotification);
        part->words.setSelectAllWhenFocused(true);
        part->words.onTextChange = [this] { refresh(); };
        part->words.onReturnKey = [this] {
            if (playButton.isEnabled())
                play();
        };
        part->words.onEscapeKey = [this] { closeButton.triggerClick(); };
        part->state.setFont(laf.makeFont(norma::core::text::label));
        part->state.setBorderSize({});
        part->state.setJustificationType(juce::Justification::centredRight);
        rows.addAndMakeVisible(part->tick);
        rows.addAndMakeVisible(part->words);
        rows.addAndMakeVisible(part->state);

        for (auto& region : part->regions)
            region->onFinished = [this, owner = part.get(), one = region.get()](juce::String error) { landed(*owner, *one, error); };
        parts.push_back(std::move(part));
    }

    intro.setText("Magenta plays each part as the instrument beside it, on a new track under it.", juce::dontSendNotification);
    intro.setFont(laf.makeFont(norma::core::text::body));
    status.setFont(laf.makeFont(norma::core::text::label));
    for (auto* label : { &intro, &status }) {
        label->setBorderSize({});
        label->setMinimumHorizontalScale(1.0f);
        addAndMakeVisible(*label);
    }

    viewport.setViewedComponent(&rows, false);
    viewport.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport);

    muteToggle.setToggleState(true, juce::dontSendNotification);
    muteToggle.setTooltip("So you hear the new instruments alone. Unmute a region to hear both.");
    addAndMakeVisible(muteToggle);

    playButton.onClick = [this] { play(); };
    closeButton.onClick = [this] {
        if (running)
            stop();
        else if (auto* window = findParentComponentOfClass<juce::DialogWindow>())
            window->closeButtonPressed();
    };
    addAndMakeVisible(playButton);
    addAndMakeVisible(closeButton);

    const int shownRows = juce::jlimit(1, kMostRows, getNumParts());
    setSize(px(space::s48 * 12.5f), 2 * px(space::s16) + px(space::s20) + px(space::s8) + shownRows * rowHeight() + px(space::s8)
                                        + px(size::controlMd) + px(space::s8) + px(space::s16) + px(space::s16) + px(size::controlMd));
    refresh();
    startTimerHz(10);
}

PlayPartsWindow::~PlayPartsWindow()
{
    stopTimer();
    waiting.clear();
    for (auto& part : parts)
        for (auto& region : part->regions)
            region->cancel();
}

int PlayPartsWindow::numTicked() const
{
    return static_cast<int>(std::count_if(parts.begin(), parts.end(), [](const auto& part) { return part->tick.getToggleState(); }));
}

//==============================================================================
void PlayPartsWindow::play()
{
    // Some are ready, and only wait for a word because they would take a Redo.
    if (running) {
        for (auto& part : parts)
            for (auto& region : part->regions)
                if (region->isHeld())
                    region->land();
        refresh();
        return;
    }

    int count = 0;
    secondsToPlay = secondsPlayed = 0.0;
    timeLeft.restart();
    for (auto& part : parts) {
        part->problem.clear();
        part->wanted = 0;
        if (! part->tick.getToggleState())
            continue;
        ++count;
        for (auto& region : part->regions) {
            const auto* clip = te::findClipForID(session.getEdit(), region->getClipId());
            waiting.push_back({ part.get(), region.get(), clip != nullptr ? clip->getPosition().getLength().inSeconds() : 0.0 });
            secondsToPlay += waiting.back().seconds;
            ++part->wanted;
        }
    }
    if (waiting.empty())
        return;

    const auto title = waiting.size() > 1 ? undo::makeRunTitle(session.getEdit().getUndoManager(),
                                                               count > 1 ? "Play " + juce::String(count) + " Parts" : juce::String("Play a Part"))
                                          : juce::String();
    for (auto& turn : waiting)
        turn.region->setUndoTitle(title);

    running = true;
    playedThisRound = 0;
    nextTurn();
    refresh();
}

/** One at a time: Magenta plays them one by one anyway, and each has to be heard first. */
void PlayPartsWindow::nextTurn()
{
    secondsPlayed += current.seconds;
    current = {};
    while (current.region == nullptr && ! waiting.empty()) {
        const auto turn = waiting.front();
        waiting.pop_front();

        AudioImitation::Settings settings;
        settings.source = turn.part->source;
        settings.prompt = turn.part->words.getText().trim();
        settings.muteRecording = muteToggle.getToggleState();
        juce::String error;
        if (turn.region->start(settings, error)) {
            current = turn;
        } else {
            turn.part->problem = error;
            --turn.part->wanted;
            secondsPlayed += turn.seconds;
        }
    }
}

void PlayPartsWindow::landed(Part& part, AudioImitation& region, const juce::String& error)
{
    --part.wanted;
    if (error.isNotEmpty()) {
        part.problem = error;
    } else {
        if (part.wanted <= 0)
            ++playedThisRound;
        // A part in several regions stays one part.
        for (auto& other : part.regions)
            other->useTrack(region.getTrackId());
        countTakes();
        if (onChanged)
            onChanged();
    }
}

void PlayPartsWindow::stop()
{
    if (! running)
        return;
    waiting.clear();
    current = {};
    for (auto& part : parts) {
        for (auto& region : part->regions)
            region->cancel();
        part->wanted = 0;
    }
    running = false;
    said = playedThisRound == 0 ? juce::String("Stopped. Nothing was added.") : juce::String("Stopped. What was ready stays.");
    saidIsProblem = false;
    refresh();
}

double PlayPartsWindow::roundDone() const
{
    const double now = current.region != nullptr ? juce::jmax(0.0, current.region->getProgress()) * current.seconds : 0.0;
    return secondsToPlay > 0.0 ? (secondsPlayed + now) / secondsToPlay : 0.0;
}

void PlayPartsWindow::finishRound()
{
    running = false;
    current = {};
    const auto failed = std::find_if(parts.begin(), parts.end(), [](const auto& part) { return part->problem.isNotEmpty(); });
    saidIsProblem = failed != parts.end();
    said = saidIsProblem ? (*failed)->name + ": " + (*failed)->problem
                         : playedThisRound == 1 ? juce::String("Done. Play the song, or try again for another take.")
                                                : juce::String("Done. Play the song, or try again for other takes.");
}

bool PlayPartsWindow::countTakes()
{
    bool changed = false;
    for (auto& part : parts) {
        int takes = 0;
        for (const auto& region : part->regions)
            takes = juce::jmax(takes, region->countTakesInSong());
        changed = std::exchange(part->takes, takes) != takes || changed;
    }
    return changed;
}

void PlayPartsWindow::timerCallback()
{
    const bool changed = countTakes();
    if (! running) {
        if (changed) {
            // The last line spoke of what an Undo has just taken back, or a Redo brought back.
            said.clear();
            saidIsProblem = false;
            refresh();
        }
        return;
    }

    if (current.region != nullptr && (! current.region->isRunning() || current.region->isReady()))
        nextTurn();
    if (current.region == nullptr && waiting.empty()
        && std::none_of(parts.begin(), parts.end(), [](const auto& part) { return part->wanted > 0; }))
        finishRound();
    refresh();
}

//==============================================================================
void PlayPartsWindow::refresh()
{
    bool held = false;
    for (auto& part : parts) {
        juce::String now, why;
        bool failed = false;
        if (running && part.get() == current.part) {
            const auto progress = current.region->getProgress();
            now = progress > 0.0 ? juce::String(juce::roundToInt(progress * 100.0)) + "%" : juce::String("Listening");
        } else if (running && part->wanted > 0) {
            const bool ready = std::any_of(part->regions.begin(), part->regions.end(), [](const auto& region) { return region->isReady(); });
            now = ready ? "Ready" : "Waiting";
        } else if (part->problem.isNotEmpty()) {
            now = "Not played";
            why = part->problem;
            failed = true;
        } else if (part->takes > 0) {
            now = part->takes == 1 ? juce::String("Done") : "Take " + juce::String(part->takes);
        }
        part->state.setText(now, juce::dontSendNotification);
        part->state.setTooltip(why);
        part->state.setColour(juce::Label::textColourId,
                              NormaLookAndFeel::colour(failed ? laf.theme().status_failed : laf.theme().text_secondary));
        part->tick.setEnabled(! running);
        part->words.setEnabled(! running && part->tick.getToggleState());
        for (const auto& region : part->regions)
            held = held || region->isHeld();
    }

    const int ticked = numTicked();
    const bool again = std::any_of(parts.begin(), parts.end(), [](const auto& part) { return part->takes > 0; });
    const bool wordless = std::any_of(parts.begin(), parts.end(), [](const auto& part) {
        return part->tick.getToggleState() && part->words.getText().trim().isEmpty();
    });
    juce::String text = said;
    if (running && held)
        text = "Ready. If you add them, you can't redo what you undid.";
    else if (running && current.region != nullptr)
        text = current.region->describe(current.part->name) + timeLeft.after(roundDone(), juce::Time::getMillisecondCounterHiRes());
    else if (running)
        text = "Adding them to the song.";
    else if (ticked == 0)
        text = "Tick the parts Magenta should play.";
    else if (wordless)
        text = "Say what each part should sound like.";
    else if (said.isEmpty())
        text = again ? "The new tracks are in the song. Try again for other takes." : "Nothing has changed yet.";
    const bool isProblem = ! running && saidIsProblem && text == said;
    status.setText(text, juce::dontSendNotification);
    status.setTooltip(isProblem ? text : juce::String());
    status.setColour(juce::Label::textColourId,
                     NormaLookAndFeel::colour(isProblem ? laf.theme().status_failed : laf.theme().text_secondary));

    playButton.setButtonText(held ? "Add them" : again && ! running ? "Try again" : ticked == 1 ? "Play it" : "Play them");
    playButton.setEnabled(running ? held : ticked > 0 && ! wordless);
    closeButton.setButtonText(running ? "Stop" : "Close");
    muteToggle.setEnabled(! running);
    applyThemeColours();
}

void PlayPartsWindow::applyThemeColours()
{
    intro.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(laf.theme().text_secondary));
    laf.makeMain(playButton, true);
}

void PlayPartsWindow::lookAndFeelChanged()
{
    refresh();
    repaint();
}

int PlayPartsWindow::rowHeight() const noexcept
{
    return px(size::controlMd) + px(space::s4);
}

void PlayPartsWindow::paint(juce::Graphics& g)
{
    g.fillAll(NormaLookAndFeel::colour(laf.theme().surface_chrome));
}

void PlayPartsWindow::resized()
{
    auto area = getLocalBounds().reduced(px(space::s16));
    auto footer = area.removeFromBottom(px(size::controlMd));
    laf.placeButtons(footer, { &playButton, &closeButton });
    area.removeFromBottom(px(space::s16));
    status.setBounds(area.removeFromBottom(px(space::s16)));
    area.removeFromBottom(px(space::s8));
    muteToggle.setBounds(area.removeFromBottom(px(size::controlMd)));
    area.removeFromBottom(px(space::s8));
    intro.setBounds(area.removeFromTop(px(space::s20)));
    area.removeFromTop(px(space::s8));

    viewport.setBounds(area);
    const bool scrolls = getNumParts() * rowHeight() > area.getHeight();
    rows.setSize(area.getWidth() - (scrolls ? viewport.getScrollBarThickness() + px(space::s4) : 0), getNumParts() * rowHeight());
    auto list = rows.getLocalBounds();
    for (auto& part : parts) {
        auto row = list.removeFromTop(rowHeight()).withTrimmedBottom(px(space::s4));
        part->tick.setBounds(row.removeFromLeft(px(space::s48 * 3.5f)));
        part->state.setBounds(row.removeFromRight(px(space::s48 * 1.6f)));
        row.removeFromLeft(px(space::s8));
        row.removeFromRight(px(space::s8));
        part->words.setBounds(row);
    }
}

} // namespace kantus
