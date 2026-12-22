#include "engine/CommentStore.h"

#include "engine/AppPaths.h"
#include "engine/AudioSession.h"
#include "engine/SessionSafety.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <unordered_set>

namespace kantus {

namespace {

juce::var makeObject()
{
    return juce::var(new juce::DynamicObject());
}

void setProp(juce::var& target, const char* name, const juce::var& value)
{
    if (auto* object = target.getDynamicObject())
        object->setProperty(name, value);
}

juce::var getProp(const juce::var& source, const char* name)
{
    if (auto* object = source.getDynamicObject())
        return object->getProperty(name);

    return {};
}

juce::String nowIso()
{
    return juce::Time::getCurrentTime().toISO8601(true);
}

juce::File defaultCommentsFile()
{
    return AppPaths::roamingDir()
        .getChildFile("comments")
        .getChildFile("unsaved.comments.jsonl");
}

juce::CriticalSection& overrideLock()
{
    static juce::CriticalSection lock;
    return lock;
}

juce::File& overridePath()
{
    static juce::File path;
    return path;
}

using NoteTuple = std::array<int, 3>;

std::vector<NoteTuple> noteTuplesFor(const te::MidiClip& clip)
{
    std::vector<NoteTuple> tuples;

    for (auto* note : clip.getSequence().getNotes())
    {
        if (note == nullptr)
            continue;

        tuples.push_back({ juce::roundToInt(note->getStartBeat().inBeats() * 960.0),
                           juce::roundToInt(note->getLengthBeats().inBeats() * 960.0),
                           note->getNoteNumber() });
    }

    std::sort(tuples.begin(), tuples.end());
    return tuples;
}

juce::String makeAnchorHash(const CommentStore::Anchor& anchor)
{
    juce::String source;
    source << anchor.kind << '|' << anchor.trackId << '|' << anchor.clipId << '|'
           << juce::String(anchor.startBeat, 6) << '|' << juce::String(anchor.endBeat, 6);

    for (const auto& tuple : anchor.noteTuples)
        source << '|' << tuple[0] << ',' << tuple[1] << ',' << tuple[2];

    juce::uint64 hash = 1469598103934665603ull;
    const auto* bytes = reinterpret_cast<const unsigned char*>(source.toRawUTF8());
    const auto length = source.getNumBytesAsUTF8();

    for (int i = 0; i < length; ++i) {
        hash ^= bytes[i];
        hash *= 1099511628211ull;
    }

    return juce::String::toHexString(static_cast<juce::int64>(hash));
}

} // namespace

CommentStore::CommentStore(te::Edit& editToUse, juce::File path)
    : edit(editToUse),
      file(std::move(path))
{
    load();
    resolveAnchors();
}

juce::File CommentStore::pathForSession(const AudioSession& session,
                                        const juce::File& overridePathIn)
{
    if (overridePathIn != juce::File{})
        return overridePathIn;

    {
        const juce::ScopedLock lock(overrideLock());

        if (overridePath() != juce::File{})
            return overridePath();
    }

    const auto projectFile = session.getSessionSafety().getProjectFile();

    if (projectFile != juce::File{})
    {
        if (projectFile.isDirectory())
            return projectFile.getChildFile("comments.jsonl");

        return projectFile.getSiblingFile(projectFile.getFileNameWithoutExtension()
                                          + ".comments.jsonl");
    }

    return defaultCommentsFile();
}

void CommentStore::setAsideUnsavedSong()
{
    const auto comments = defaultCommentsFile();
    if (comments.existsAsFile())
        comments.moveFileTo(comments.getSiblingFile("unsaved.comments.previous.jsonl"));
}

juce::File CommentStore::pathForEdit(const te::Edit& edit)
{
    {
        const juce::ScopedLock lock(overrideLock());

        if (overridePath() != juce::File{})
            return overridePath();
    }

    const auto projectFile = edit.editFileRetriever();

    if (projectFile != juce::File{})
    {
        if (projectFile.isDirectory())
            return projectFile.getChildFile("comments.jsonl");

        const auto parent = projectFile.getParentDirectory();

        if (parent.getFileName().endsWithIgnoreCase(".kantus")
            && projectFile.getFileName().equalsIgnoreCase("project.tracktionedit"))
            return parent.getChildFile("comments.jsonl");

        return projectFile.getSiblingFile(projectFile.getFileNameWithoutExtension()
                                          + ".comments.jsonl");
    }

    return defaultCommentsFile();
}

void CommentStore::setOverridePathForTests(const juce::File& path)
{
    const juce::ScopedLock lock(overrideLock());
    overridePath() = path;
}

juce::File CommentStore::getOverridePathForTests()
{
    const juce::ScopedLock lock(overrideLock());
    return overridePath();
}

bool CommentStore::load()
{
    comments.clear();

    if (! file.existsAsFile())
        return true;

    juce::StringArray lines;
    lines.addLines(file.loadFileAsString());

    for (const auto& line : lines)
    {
        if (line.trim().isEmpty())
            continue;

        juce::var parsed;

        if (juce::JSON::parse(line, parsed).failed() || ! parsed.isObject())
            continue;

        Comment comment;
        comment.id = getProp(parsed, "id").toString();
        comment.createdAtIso = getProp(parsed, "createdAtIso").toString();
        comment.author = getProp(parsed, "author").toString();
        comment.body = getProp(parsed, "body").toString();
        comment.status = getProp(parsed, "status").toString();
        comment.anchorState = getProp(parsed, "anchorState").toString();

        const auto anchor = getProp(parsed, "anchor");
        comment.anchor.kind = getProp(anchor, "kind").toString();
        comment.anchor.trackId = getProp(anchor, "trackId").toString();
        comment.anchor.clipId = getProp(anchor, "clipId").toString();
        comment.anchor.startBeat = static_cast<double>(getProp(anchor, "startBeat"));
        comment.anchor.endBeat = static_cast<double>(getProp(anchor, "endBeat"));
        comment.anchor.anchorHash = getProp(anchor, "anchorHash").toString();

        if (auto* tuples = getProp(anchor, "noteTuples").getArray())
        {
            for (const auto& tupleVar : *tuples)
            {
                if (auto* tuple = tupleVar.getArray(); tuple != nullptr && tuple->size() == 3)
                    comment.anchor.noteTuples.push_back({
                        static_cast<int>(tuple->getUnchecked(0)),
                        static_cast<int>(tuple->getUnchecked(1)),
                        static_cast<int>(tuple->getUnchecked(2))
                    });
            }
        }

        if (auto* replies = getProp(parsed, "replies").getArray())
        {
            for (const auto& replyVar : *replies)
            {
                Reply reply;
                reply.author = getProp(replyVar, "author").toString();
                reply.body = getProp(replyVar, "body").toString();
                reply.createdAtIso = getProp(replyVar, "createdAtIso").toString();
                comment.replies.push_back(std::move(reply));
            }
        }

        if (comment.id.isNotEmpty())
            comments.push_back(std::move(comment));
    }

    return true;
}

bool CommentStore::save() const
{
    const auto parent = file.getParentDirectory();

    if (! parent.isDirectory() && parent.createDirectory().failed())
        return false;

    juce::StringArray lines;

    for (const auto& comment : comments)
        lines.add(juce::JSON::toString(commentToVar(comment), true));

    const auto temp = file.getSiblingFile(file.getFileName() + ".tmp");

    if (! temp.replaceWithText(lines.joinIntoString("\n") + "\n"))
        return false;

    if (! temp.replaceFileIn(file)) {
        temp.deleteFile();
        return false;
    }

    return true;
}

const std::vector<CommentStore::Comment>& CommentStore::getAll() const noexcept
{
    return comments;
}

std::vector<CommentStore::Comment> CommentStore::list(const juce::String& filter) const
{
    std::vector<Comment> result;
    const auto wanted = filter.trim().toLowerCase();

    for (const auto& comment : comments)
    {
        if (wanted == "open" && comment.status != "open")
            continue;
        if (wanted == "resolved" && comment.status != "resolved")
            continue;

        result.push_back(comment);
    }

    return result;
}

const CommentStore::Comment* CommentStore::find(const juce::String& id) const
{
    for (const auto& comment : comments)
        if (comment.id == id)
            return &comment;

    return nullptr;
}

juce::String CommentStore::add(const juce::String& body,
                               const juce::String& author,
                               const Anchor& anchor)
{
    Comment comment;
    comment.id = juce::Uuid().toDashedString();
    comment.createdAtIso = nowIso();
    comment.author = author.isNotEmpty() ? author : juce::String("Owner");
    comment.body = body;
    comment.status = "open";
    comment.anchor = anchor;

    if (comment.anchor.noteTuples.size() > 240)
        comment.anchor.noteTuples.resize(240);

    comment.anchor.anchorHash = makeAnchorHash(comment.anchor);
    comment.anchorState = "exact";
    resolveOne(comment);
    comments.push_back(comment);

    if (! save()) {
        comments.pop_back();
        return {};
    }

    return comment.id;
}

bool CommentStore::reply(const juce::String& id,
                         const juce::String& author,
                         const juce::String& body)
{
    for (auto& comment : comments)
    {
        if (comment.id != id)
            continue;

        Reply reply;
        reply.author = author.isNotEmpty() ? author : juce::String("Owner");
        reply.body = body;
        reply.createdAtIso = nowIso();
        comment.replies.push_back(std::move(reply));
        return save();
    }

    return false;
}

bool CommentStore::resolve(const juce::String& id)
{
    for (auto& comment : comments)
    {
        if (comment.id != id)
            continue;

        comment.status = "resolved";
        return save();
    }

    return false;
}

bool CommentStore::reopen(const juce::String& id)
{
    for (auto& comment : comments)
    {
        if (comment.id != id)
            continue;

        comment.status = "open";
        return save();
    }

    return false;
}

bool CommentStore::remove(const juce::String& id)
{
    const auto before = comments.size();
    comments.erase(std::remove_if(comments.begin(), comments.end(),
                                  [&id](const Comment& comment) { return comment.id == id; }),
                   comments.end());

    if (comments.size() == before)
        return false;

    return save();
}

void CommentStore::resolveOne(Comment& comment) const
{
    comment.anchorState = "lost";

    if (comment.anchor.clipId.isNotEmpty())
    {
        auto* clip = te::findClipForID(edit, te::EditItemID::fromString(comment.anchor.clipId));

        if (clip == nullptr)
            return;

        const double clipStart = edit.tempoSequence.toBeats(clip->getPosition().getStart()).inBeats();
        const double clipEnd = edit.tempoSequence.toBeats(clip->getPosition().getEnd()).inBeats();

        if (comment.anchor.kind == "notes")
        {
            auto* midi = dynamic_cast<te::MidiClip*>(clip);

            if (midi == nullptr)
                return;

            auto live = noteTuplesFor(*midi);
            auto stored = comment.anchor.noteTuples;
            std::sort(stored.begin(), stored.end());

            if (stored.empty())
            {
                comment.anchorState = "exact";
                comment.anchor.startBeat = clipStart;
                comment.anchor.endBeat = clipEnd;
                return;
            }

            auto rangeFor = [&comment, clipStart](const std::vector<NoteTuple>& tuples,
                                                  int offsetTicks) {
                int minTick = tuples.front()[0] + offsetTicks;
                int maxTick = tuples.front()[0] + tuples.front()[1] + offsetTicks;

                for (const auto& tuple : tuples)
                {
                    minTick = std::min(minTick, tuple[0] + offsetTicks);
                    maxTick = std::max(maxTick, tuple[0] + tuple[1] + offsetTicks);
                }

                comment.anchor.startBeat = clipStart + static_cast<double>(minTick) / 960.0;
                comment.anchor.endBeat = clipStart + static_cast<double>(maxTick) / 960.0;
            };

            if (live == stored)
            {
                comment.anchorState = "exact";
                rangeFor(stored, 0);
                return;
            }

            // Find the uniform tick offset that keeps the most stored notes
            // E2-04: index live notes by (length, pitch) and hash full live tuples so candidate delta
            // scoring is near-linear instead of O((stored * live)^2).
            int bestDelta = 0;
            int bestMatches = 0;
            int bestDistance = 0;

            struct TupleHash {
                std::size_t operator()(const NoteTuple& t) const noexcept
                {
                    const auto h1 = static_cast<std::uint64_t>(static_cast<std::uint32_t>(t[0]));
                    const auto h2 = static_cast<std::uint64_t>(static_cast<std::uint32_t>(t[1]));
                    const auto h3 = static_cast<std::uint64_t>(static_cast<std::uint32_t>(t[2]));
                    std::uint64_t h = h1 * 0x9e3779b97f4a7c15ull;
                    h ^= (h2 + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2));
                    h ^= (h3 + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2));
                    return static_cast<std::size_t>(h);
                }
            };

            std::map<std::pair<int, int>, std::vector<int>> liveStartsByLenPitch;
            std::unordered_set<NoteTuple, TupleHash> liveSet;
            liveSet.reserve(live.size() * 2 + 1);

            for (const auto& liveTuple : live) {
                liveStartsByLenPitch[{ liveTuple[1], liveTuple[2] }].push_back(liveTuple[0]);
                liveSet.insert(liveTuple);
            }

            std::unordered_set<int> testedDeltas;
            testedDeltas.reserve(stored.size() * 4 + 8);
            const int storedCount = static_cast<int>(stored.size());

            for (const auto& storedTuple : stored) {
                const auto byLP = liveStartsByLenPitch.find({ storedTuple[1], storedTuple[2] });
                if (byLP == liveStartsByLenPitch.end())
                    continue;

                for (const int liveStart : byLP->second) {
                    const int delta = liveStart - storedTuple[0];
                    if (! testedDeltas.insert(delta).second)
                        continue;

                    int matches = 0;
                    for (const auto& candidate : stored) {
                        if (liveSet.count({ candidate[0] + delta, candidate[1], candidate[2] }) > 0)
                            ++matches;
                    }

                    if (matches > bestMatches
                        || (matches == bestMatches && matches > 0
                            && std::abs(delta) < bestDistance)) {
                        bestMatches = matches;
                        bestDistance = std::abs(delta);
                        bestDelta = delta;

                        if (bestMatches == storedCount && bestDistance == 0)
                            break;
                    }
                }

                if (bestMatches == storedCount && bestDistance == 0)
                    break;
            }

            if (bestMatches <= 0)
                return;

            comment.anchorState = "moved";
            rangeFor(stored, bestDelta);
            return;
        }

        const bool inRange = std::abs(comment.anchor.startBeat - clipStart) < 0.01
                             && std::abs(comment.anchor.endBeat - clipEnd) < 0.01;
        comment.anchorState = inRange ? "exact" : "moved";
        comment.anchor.startBeat = clipStart;
        comment.anchor.endBeat = clipEnd;
        return;
    }

    // Timeline or track range: it can move but never be lost.
    comment.anchorState = "exact";
}

void CommentStore::resolveAnchors()
{
    for (auto& comment : comments)
        resolveOne(comment);
}

juce::var CommentStore::commentToVar(const Comment& comment)
{
    auto root = makeObject();
    setProp(root, "id", comment.id);
    setProp(root, "createdAtIso", comment.createdAtIso);
    setProp(root, "author", comment.author);
    setProp(root, "body", comment.body);
    setProp(root, "status", comment.status);
    setProp(root, "anchorState", comment.anchorState);

    auto anchor = makeObject();
    setProp(anchor, "kind", comment.anchor.kind);
    setProp(anchor, "trackId", comment.anchor.trackId);
    setProp(anchor, "clipId", comment.anchor.clipId);
    setProp(anchor, "startBeat", comment.anchor.startBeat);
    setProp(anchor, "endBeat", comment.anchor.endBeat);
    setProp(anchor, "anchorHash", comment.anchor.anchorHash);

    juce::Array<juce::var> tuples;

    for (const auto& tuple : comment.anchor.noteTuples)
    {
        juce::Array<juce::var> values;
        values.add(tuple[0]);
        values.add(tuple[1]);
        values.add(tuple[2]);
        tuples.add(juce::var(values));
    }

    setProp(anchor, "noteTuples", juce::var(tuples));
    setProp(root, "anchor", anchor);

    juce::Array<juce::var> replies;

    for (const auto& reply : comment.replies)
    {
        auto entry = makeObject();
        setProp(entry, "author", reply.author);
        setProp(entry, "body", reply.body);
        setProp(entry, "createdAtIso", reply.createdAtIso);
        replies.add(entry);
    }

    setProp(root, "replies", juce::var(replies));
    return root;
}

juce::var CommentStore::toJson() const
{
    juce::Array<juce::var> entries;

    for (const auto& comment : comments)
        entries.add(commentToVar(comment));

    auto root = makeObject();
    setProp(root, "count", entries.size());
    setProp(root, "comments", juce::var(entries));
    return root;
}

} // namespace kantus
