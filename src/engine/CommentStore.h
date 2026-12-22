#pragma once

#include <juce_core/juce_core.h>
#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <vector>

namespace kantus {

namespace te = tracktion;

class AudioSession;

/**
    Append-style anchored comment store in comments.jsonl.

    A comment anchors to a bar range, a track, a clip, or the notes inside a MIDI
    clip. The resolver compares the stored note tuples against the live edit and
    reports exact, moved or lost, so a comment survives ordinary editing.
*/
class CommentStore final {
public:
    struct Anchor {
        juce::String kind = "timeline"; // timeline, track, clip, notes
        juce::String trackId;
        juce::String clipId;
        double startBeat = 0.0;
        double endBeat = 0.0;
        std::vector<std::array<int, 3>> noteTuples; // startTick, lenTick, pitch
        juce::String anchorHash;
    };

    struct Reply {
        juce::String author;
        juce::String body;
        juce::String createdAtIso;
    };

    struct Comment {
        juce::String id;
        juce::String createdAtIso;
        juce::String author;
        juce::String body;
        juce::String status = "open";
        Anchor anchor;
        juce::String anchorState = "exact";
        std::vector<Reply> replies;
    };

    CommentStore(te::Edit& edit, juce::File path);

    static juce::File pathForSession(const AudioSession& session,
                                     const juce::File& overridePath = {});
    static juce::File pathForEdit(const te::Edit& edit);
    /** The comments of a song without a file belong to it alone: the next one starts with none.
        They stay beside it as "unsaved.comments.previous.jsonl" until this happens again. */
    static void setAsideUnsavedSong();
    static void setOverridePathForTests(const juce::File& path);
    static juce::File getOverridePathForTests();

    bool load();
    bool save() const;

    const std::vector<Comment>& getAll() const noexcept;
    std::vector<Comment> list(const juce::String& filter) const;
    const Comment* find(const juce::String& id) const;

    juce::String add(const juce::String& body,
                     const juce::String& author,
                     const Anchor& anchor);
    bool reply(const juce::String& id, const juce::String& author, const juce::String& body);
    bool resolve(const juce::String& id);
    bool reopen(const juce::String& id);
    bool remove(const juce::String& id);

    /** Recomputes anchorState for every comment against the live edit. */
    void resolveAnchors();

    juce::var toJson() const;
    static juce::var commentToVar(const Comment& comment);

    const juce::File& getPath() const noexcept { return file; }

private:
    te::Edit& edit;
    juce::File file;
    std::vector<Comment> comments;

    void resolveOne(Comment& comment) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CommentStore)
};

} // namespace kantus
