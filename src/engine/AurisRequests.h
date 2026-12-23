#pragma once

#include "engine/SongChanges.h"

#include <juce_core/juce_core.h>

#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <vector>

namespace kantus {

class AudioSession;

namespace undo {
class RequestScope;
}

/**
    What Auris was asked and what that did to the song.

    Every change Auris makes runs inside a Step. A step's undo entries carry the request's title,
    so one Undo takes the whole request back, and the song is compared before and after, so the
    result can be told in words. A part that Magenta finishes later joins the request it was asked
    in. Message thread only.
*/
class AurisRequests final {
public:
    explicit AurisRequests(AudioSession& session);
    ~AurisRequests();

    /** Starts a request with the owner's words, and ends the one before. */
    int begin(const juce::String& words);
    /** Auris has answered. What still follows closely belongs to it all the same: an answer can
        come before the last change, and Magenta's parts come later. */
    void end();
    /** The owner is happy with the last request: what Auris does from now on is a new one. */
    void settle() noexcept { unaskedId = 0; }
    /** The request Auris is working on, or 0. */
    int current() const noexcept { return openId; }
    /** The request whose change is being made right now, or 0. */
    int changing() const noexcept { return changingId; }
    /** The request a change belongs to: the running one, or one made for changes Auris starts
        without being asked here. Those that follow each other closely share one. */
    int idForChange();

    /** Everything done while it lives belongs to the request. Id 0 does nothing. */
    class Step final {
    public:
        Step(AurisRequests& requests, int requestId);
        ~Step();

        Step(const Step&) = delete;
        Step& operator=(const Step&) = delete;

    private:
        AurisRequests* owner = nullptr;
        int id = 0;
        int outerId = 0;
        int generation = 0;
        juce::String historyBefore;
        SongPicture before;
        std::unique_ptr<undo::RequestScope> scope;
    };

    enum class State {
        unchanged, ///< it changed nothing
        done,      ///< its changes are in the song
        takenBack, ///< undone, and Redo can bring it back
        gone       ///< undone, and the song went on from there
    };

    struct Result {
        juce::String words;
        State state = State::unchanged;
        std::vector<SongChange> changes;
        /** The owner's own later steps, which taking the request back undoes too. */
        int laterSteps = 0;
        /** What Magenta still makes for it: "Bass, Chorus" or "Hum as Saxophone". */
        juce::StringArray stillWriting;
    };

    std::optional<Result> resultOf(int requestId) const;
    /** Marks for the regions the request made or changed. Empty while it is taken back. */
    std::map<juce::String, RegionMark> regionMarks(int requestId) const;

    /** Undoes the request, and what the owner did after it. */
    bool takeBack(int requestId);
    /** Redoes what takeBack undid. */
    bool bringBack(int requestId);

    /** Recorded audio that this command would delete, by name. Auris may not do that without a
        yes. What Auris or Magenta made does not count: Undo has it. */
    juce::StringArray recordingsDeletedBy(const juce::String& op, const juce::var& args) const;

    /** Before anything changes the song on Auris's behalf. */
    std::function<void()> onBeforeStep;
    /** A step changed the song. */
    std::function<void(int requestId)> onChanged;

    /** Another song was opened. */
    void reset();

private:
    struct Request {
        int id = 0;
        juce::String words;
        juce::String title;
        SongChangeLog log;
        int undoneSteps = 0;
    };

    Request* find(int requestId) const;
    bool wasTakenBack(const Request& request) const;
    void collectDeletions(const juce::String& op, const juce::var& args, juce::StringArray& names) const;

    AudioSession& session;
    std::vector<std::unique_ptr<Request>> requests;
    std::set<juce::String> usedTitles;
    int nextId = 1;
    int openId = 0;
    int changingId = 0;
    int unaskedId = 0;
    double lastUnaskedMs = 0.0;
    int generation = 0;
};

} // namespace kantus
