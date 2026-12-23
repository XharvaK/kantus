#pragma once

#include "engine/PartFit.h"
#include "engine/PartWriter.h"
#include "engine/PlayAsQueue.h"
#include "ui/LaneNote.h"

#include <juce_core/juce_core.h>

#include <functional>
#include <vector>

namespace kantus {

class ArrangeTimelineComponent;
class AudioSession;

/**
    The window's side of the parts Magenta writes: which ones are on their way and which bars no
    longer fit the song, as notes on the lanes, and what the buttons for them do. Message thread only.
*/
class MagentaParts final {
public:
    using Misfit = komites::PartFit::Misfit;

    /** What the window does for it. */
    struct Window {
        std::function<void()> refresh; ///< the song changed under the views
        std::function<void(const juce::String& trackId, const juce::String& folderId)> showTake;
        std::function<void(const juce::String& message, const juce::String& action, std::function<void()>)> notice;
        std::function<void()> play;
    };

    MagentaParts(AudioSession& session, ArrangeTimelineComponent* arrange, Window window);
    ~MagentaParts();

    MagentaParts(const MagentaParts&) = delete;
    MagentaParts& operator=(const MagentaParts&) = delete;

    /** The window calls it a few times a second; it looks at the song only when that changed. */
    void tick();

    /** The bars that no longer fit and are not being written already. */
    const std::vector<Misfit>& getMisfits() const noexcept { return misfits; }
    std::vector<Misfit> getMisfits(const juce::String& trackId) const;

    /** Writes the bars again, and takes out those that are to be silent now. */
    void update(const std::vector<Misfit>& which);
    /** They still fit: the marks go, the music stays. */
    void keep(const std::vector<Misfit>& which);
    /** "Update Electric Bass", "Update 3 parts", or "Silence Rhodes". Empty for none. */
    juce::String getUpdateLabel(const std::vector<Misfit>& which) const;
    /** The same where the player is known: "Update bars 5 to 8", "Update 3 places", "Silence bar 4". */
    juce::String getUpdateLabelForPlayer(const juce::String& trackId) const;

    /** Test seam: looks at the song now. */
    void lookForTest() { look(); }

private:
    void look();
    void showNotes();
    void showNoteMenu(const LaneNote& note, juce::Point<int> screenPosition);
    void bandStarted(const komites::PartWriter::Band& band);
    void partFinished(const komites::PartWriter::Finished& done);
    void partHeld(const komites::PartWriter::Finished& ready);
    void playedAs(const PlayAsQueue::Finished& done);
    juce::String nameOf(const juce::String& trackId) const;

    AudioSession& session;
    ArrangeTimelineComponent* arrange = nullptr;
    Window window;
    std::vector<Misfit> all, misfits;
    std::uint64_t seenRevision = 0;
    bool looked = false;

    JUCE_DECLARE_WEAK_REFERENCEABLE(MagentaParts)
};

} // namespace kantus
