#pragma once

#include "engine/AurisRequests.h"
#include "ui/AurisCard.h"

#include <juce_core/juce_core.h>

#include <functional>
#include <vector>

namespace kantus {

class ArrangeTimelineComponent;
class AudioSession;

/**
    The window's side of Auris's requests: runs what Auris asks for as part of the request, shows
    the result on the card and in the timeline, and takes it back, brings it back or plays the
    song without it. Message thread only.
*/
class AurisWork final {
public:
    /** What the window does for it. */
    struct Window {
        std::function<void()> refresh;               ///< the song changed under the views
        std::function<void(const juce::String& trackId)> selectTrack;
        std::function<bool()> isConversationOpen;
        std::function<void()> placeCard;             ///< the card has new content
        std::function<void(bool hearing)> showVeil;  ///< "Hear it before" started or ended
        std::function<void(const juce::String&)> notice;
    };

    AurisWork(AudioSession& session, AurisCard& card, ArrangeTimelineComponent* arrange, Window window);
    ~AurisWork();

    AurisWork(const AurisWork&) = delete;
    AurisWork& operator=(const AurisWork&) = delete;

    //------------------------------------------------------------------ the turn
    /** The owner sent a request. */
    void requestSent(const juce::String& words);
    void turnChanged(bool running);
    void answered(const juce::String& question, const juce::String& reply, bool failed);
    /** What Auris should know with the next request, and hears once. */
    juce::StringArray takeNotes();

    /** Runs one command for Auris. Deleting something recorded waits for the owner's yes. */
    juce::var run(const juce::String& op, const juce::var& args);

    //------------------------------------------------------------------ the result
    /** One Undo: a whole request, or one step of the owner's. */
    void undo();
    void redo();
    void takeBack();
    void bringBack();
    /** Says so when a recording is running. */
    bool refusesWhileRecording();
    /** The owner is happy with it: the card and the marks go. */
    void accept();
    void decideDeletion(bool shouldDelete);
    void cycleChangedBars();

    void hearBefore();
    /** Brings the change back. With `compare`, the playhead returns to the changed bars. The views
        and the card follow with the next tick, because a change may be about to land. */
    void leaveBefore(bool compare = false);
    bool isHearingBefore() const noexcept { return hearing; }

    /** Shows what is true now, when something changed since. The window calls it a few times a
        second, so many changes in a row cost one look at the song. */
    void tick();
    void update();
    void songReplaced();

    int getShownRequest() const noexcept { return shown; }

private:
    struct Deletion {
        int requestId = 0;
        juce::String op;
        juce::var args;
        juce::StringArray names;
    };

    juce::String makeSignature() const;
    AurisCard::Answer describe(const AurisRequests::Result& result) const;
    AurisCard::Answer describeQuestion() const;
    void showCard(AurisCard::Answer answer);
    void changed(int requestId);
    void showPlace(const AurisCard::Row& row);
    std::pair<double, double> changedRange() const;

    AudioSession& session;
    AurisRequests& requests;
    AurisCard& card;
    ArrangeTimelineComponent* arrange = nullptr;
    Window window;

    int shown = 0;
    bool turnRunning = false;
    bool cardOpen = false;
    bool accepted = false;
    bool dirty = false;
    bool viewsAreOld = false;
    juce::String signature;
    juce::String question;
    juce::String reply;
    bool replyFailed = false;
    std::vector<Deletion> deletions;
    juce::StringArray notes;

    bool hearing = false;
    bool startedPlaying = false;
    std::pair<double, double> heardRange;
};

} // namespace kantus
