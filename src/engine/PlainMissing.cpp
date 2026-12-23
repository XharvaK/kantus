#include "engine/PlainReaders.h"

#include <algorithm>

/** Plain requests that name something the song doesn't have. */
namespace kantus::plain {

namespace {

constexpr int kPretendId = -1;

juce::String withArticle(const juce::String& name)
{
    return (juce::String("aeiou").containsChar(name.toLowerCase()[0]) ? "an " : "a ") + name.toLowerCase();
}

/** Whether the words would be plain if this were in the song. */
bool readsWith(const SongFacts& facts, const SentenceReader& read)
{
    return read(facts).has_value();
}

/** The section the words name, when the song lacks it; the facts get it, at the end of the song. */
juce::String addMissingSection(const juce::String& s, SongFacts& facts)
{
    Caught caught;
    for (const auto* one : { "intro", "verse", "pre chorus", "prechorus", "chorus", "hook", "bridge", "breakdown", "interlude", "outro", "ending", "drop", "break" }) {
        // "Intro 8 bars" is no eighth intro.
        const auto found = fits(s, ".*?\\b(?:(first|second|third|fourth|1st|2nd|3rd|4th|last) )?(" + juce::String(one) + ")(?:e?s)?(?: (\\d)(?! bars?))?\\b.*");
        if (found && ! Finder(facts).sectionFor(found[1] + (found.has(1) ? " " : "") + found[2] + (found.has(3) ? " " + found[3] : juce::String())).has_value()) {
            caught = found;
            break;
        }
    }
    if (! caught)
        return {};

    const auto kind = capital(caught[2]);
    const bool anyOfThem = std::any_of(facts.sections.begin(), facts.sections.end(),
                                       [&](const Section& section) { return containsAll(nameWords(section.name), nameWords(kind)); });
    const auto name = kind + (caught.has(3) ? " " + caught[3] : juce::String());
    const int howMany = anyOfThem && ! caught.has(3) ? 3 : 1; // enough for a fourth one
    for (int i = 0; i < howMany; ++i) {
        const double start = facts.sections.empty() ? 0.0 : facts.sections.back().endBeat;
        facts.sections.push_back({ kPretendId - i, name, start, start + 8.0 * facts.beatsPerBar });
        for (auto& track : facts.tracks) {
            track.inSections.resize(facts.sections.size());
            track.inSections.back() = { true, true, false, 1 };
        }
    }

    if (anyOfThem)
        return caught.has(3) ? "There is no " + name + " in the song." : "There is no " + caught[1] + " " + kind + " in the song.";
    return "There is no " + name + " in the song yet.";
}

/** The instrument the words name, when no track fits it; the facts get one. */
juce::String addMissingTrack(const juce::String& s, SongFacts& facts, const SentenceReader& read)
{
    const auto caught = fits(s, ".*?\\b(vocals?|voice|guitars?|bass|drums?|piano|keys|organ|strings|violin|viola|cello|flute|sax|saxophone|trumpet|horns|brass|"
                                "synth|pad|choir|percussion|shaker|claps|tambourine|rhodes|harp)\\b.*");
    if (! caught)
        return {};

    // Several fit one word, and none of them is selected.
    std::vector<Track> fitting;
    for (const auto& track : facts.tracks)
        if (containsAll(nameWords(track.name), nameWords(caught[1])) || containsAll(nameWords(track.plays), nameWords(caught[1])))
            fitting.push_back(track);
    if (fitting.size() == 1)
        return {};
    if (fitting.size() > 1) {
        facts.selectedTrackId = fitting.front().id;
        juce::StringArray names = namesOf(fitting);
        constexpr int kMost = 4;
        names.removeRange(kMost, names.size());
        const auto last = names[names.size() - 1];
        names.remove(names.size() - 1);
        return "Which one: " + names.joinIntoString(", ") + " or " + last + "? Say its name, or click it first.";
    }

    Track track;
    track.id = juce::String(kPretendId);
    track.name = nameWords(caught[1]).contains("vocal") ? juce::String("Vocals") : capital(caught[1]);
    track.hasAudio = track.hasNotes = true;
    track.inSections.assign(facts.sections.size(), { true, true, false, 1 });
    track.endBeat = juce::jmax(1.0, facts.musicEndBeat);
    facts.tracks.push_back(track);
    if (! readsWith(facts, read))
        facts.tracks.back().player = true;

    return "There " + juce::String(several(track.name) ? "are" : "is") + " no " + track.name.toLowerCase() + " in the song yet.";
}

} // namespace

Request whatIsMissing(const juce::String& s, const SongFacts& facts, const SentenceReader& read,
                      const std::function<bool(const juce::String& words)>& works)
{
    const auto answer = [&](const juce::String& says, const juce::String& name) {
        const auto hint = name == "Vocals" ? juce::String("record vocals") : "add " + (several(name) ? name.toLowerCase() : withArticle(name));
        return nothingKnown(says + (says.endsWith(" yet.") && works(hint) ? " Try \"" + hint + "\"." : juce::String()));
    };

    auto withSection = facts;
    const auto noSection = addMissingSection(s, withSection);
    if (noSection.isNotEmpty() && readsWith(withSection, read))
        return answer(noSection, withSection.sections.back().name);

    auto withTrack = facts;
    const auto noTrack = addMissingTrack(s, withTrack, read);
    if (noTrack.isNotEmpty() && readsWith(withTrack, read))
        return answer(noTrack, withTrack.tracks.back().name);

    if (noSection.isNotEmpty() && addMissingTrack(s, withSection, read).isNotEmpty() && readsWith(withSection, read))
        return answer(noTrack, withTrack.tracks.back().name);
    return {};
}

} // namespace kantus::plain
