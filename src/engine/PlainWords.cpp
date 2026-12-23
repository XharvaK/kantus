#include "engine/PlainWords.h"

#include "engine/commands/CommandSchemaHelpers.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <regex>
#include <set>

namespace kantus::plain {

using commands::makeObject;
using commands::setProp;

//==============================================================================
// Reading: lower case, numbers as digits, no polite words, no articles.

namespace {

/** Every pattern is compiled once. Message thread only. */
const std::regex& compiled(const char* pattern)
{
    static std::map<juce::String, std::regex> all;
    auto found = all.find(pattern);
    if (found == all.end())
        found = all.emplace(pattern, std::regex(pattern, std::regex::ECMAScript | std::regex::optimize)).first;
    return found->second;
}

} // namespace

Caught fits(const juce::String& sentence, const char* pattern)
{
    Caught caught;
    std::smatch match;
    const auto text = sentence.toStdString();
    if (std::regex_match(text, match, compiled(pattern)))
        for (const auto& part : match)
            caught.parts.push_back(juce::String(part.str()).trim());
    return caught;
}

namespace {

int smallNumber(const juce::String& word)
{
    static const juce::StringArray names { "zero", "one", "two", "three", "four", "five", "six", "seven", "eight",
                                           "nine", "ten", "eleven", "twelve", "thirteen", "fourteen", "fifteen",
                                           "sixteen", "seventeen", "eighteen", "nineteen" };
    return names.indexOf(word);
}

int tensNumber(const juce::String& word)
{
    static const juce::StringArray names { "twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty", "ninety" };
    const int index = names.indexOf(word);
    return index < 0 ? -1 : (index + 2) * 10;
}

/** "ninety two", "one twenty" and "one hundred and five" as digits. */
juce::StringArray withDigits(const juce::StringArray& words)
{
    juce::StringArray result;
    for (int i = 0; i < words.size();) {
        const int first = smallNumber(words[i]) >= 0 ? smallNumber(words[i]) : tensNumber(words[i]);
        if (first < 0) {
            result.add(words[i++]);
            continue;
        }

        int value = first;
        bool openTens = tensNumber(words[i]) >= 0;
        ++i;
        while (i < words.size()) {
            const int small = smallNumber(words[i]);
            const int tens = tensNumber(words[i]);
            if (words[i] == "hundred" && value > 0 && value < 10) {
                value *= 100;
                openTens = false;
            } else if (words[i] == "and" && value >= 100 && value % 100 == 0 && i + 1 < words.size()
                       && (smallNumber(words[i + 1]) > 0 || tensNumber(words[i + 1]) > 0)) {
                // "one hundred and five": the number goes on.
            } else if (tens > 0 && value > 0 && value < 10) {
                value = value * 100 + tens; // "one twenty"
                openTens = true;
            } else if (tens > 0 && value >= 100 && value % 100 == 0) {
                value += tens;
                openTens = true;
            } else if (small > 0 && ((openTens && small < 10) || (value >= 100 && value % 100 == 0))) {
                value += small;
                openTens = false;
            } else {
                break;
            }
            ++i;
        }
        result.add(juce::String(value));
    }
    return result;
}

} // namespace

juce::String join(const juce::StringArray& words) { return words.joinIntoString(" "); }

juce::StringArray split(const juce::String& text)
{
    auto words = juce::StringArray::fromTokens(text, " ", {});
    words.removeEmptyStrings();
    return words;
}

juce::String replaceAll(const juce::String& text, const char* pattern, const char* with)
{
    return juce::String(std::regex_replace(text.toStdString(), compiled(pattern), with));
}

static juce::String withoutArticles(const juce::String& text)
{
    auto words = split(text);
    for (int i = words.size(); --i >= 0;)
        if (juce::StringArray { "the", "a", "an", "my", "our", "some" }.contains(words[i]))
            words.remove(i);
    return join(words);
}

juce::String readable(const juce::String& typed)
{
    auto text = typed.toLowerCase().replace(juce::String::fromUTF8("\xe2\x80\x99"), "'").removeCharacters("'\"");
    text = replaceAll(text, "[,;]", " and ");
    text = replaceAll(text, "[!?]", " ");
    text = replaceAll(text, "\\.(\\s|$)", " ");
    text = replaceAll(text, "(\\d)\\s*-\\s*(\\d)", "$1 to $2");
    text = replaceAll(text, "([a-z])-([a-z])", "$1 $2");
    text = replaceAll(text, "(\\d)\\s*(bpm|db|%)", "$1 $2");
    text = join(withDigits(split(text)));
    text = replaceAll(text, "\\band( and)+\\b", "and");

    juce::String before;
    while (text != before) {
        before = text;
        text = replaceAll(text, "^(please|hey|hi|ok|okay|yes|auris|kantus|so|well|now|and|then|let me|can you|could you|would you|"
                                "will you|can we|could we|i want you to|i want to|id like you to|id like to|"
                                "i would like to|lets|let us|just|quickly) ", "");
        text = replaceAll(text, "^(i want|id like|i would like|i need|we need|give me|give us|make me|make us) ", "add ");
        text = replaceAll(text, " (please|thanks|thank you|now|for me|for us|again)$", "");
    }
    return withoutArticles(text);
}

/** One word for the words people use for the same thing. */
static juce::String sameWord(const juce::String& word)
{
    static const std::map<juce::String, juce::String> same {
        { "voice", "vocal" }, { "voices", "vocal" }, { "singer", "vocal" }, { "singing", "vocal" },
        { "drummer", "drum" }, { "beat", "drum" }, { "beats", "drum" }, { "bassline", "bass" }, { "bassist", "bass" },
        { "keyboard", "key" }, { "keyboards", "key" }, { "guitarist", "guitar" },
    };
    if (const auto found = same.find(word); found != same.end())
        return found->second;
    return word.length() > 3 && word.endsWithChar('s') && ! word.endsWith("ss") ? word.dropLastCharacters(1) : word;
}

juce::StringArray nameWords(const juce::String& name)
{
    auto words = split(withoutArticles(replaceAll(name.toLowerCase().removeCharacters("'\""), "[^a-z0-9#]+", " ")));
    for (auto& word : words)
        word = sameWord(word);
    return words;
}

bool containsAll(const juce::StringArray& name, const juce::StringArray& wanted)
{
    for (const auto& word : wanted)
        if (! name.contains(word))
            return false;
    return ! wanted.isEmpty();
}

juce::String listOf(const juce::StringArray& names)
{
    if (names.size() < 2)
        return names[0];
    auto firsts = names;
    firsts.remove(firsts.size() - 1);
    return firsts.joinIntoString(", ") + " and " + names[names.size() - 1];
}

juce::String plainNumber(double value)
{
    return juce::String(value, std::abs(value - std::round(value)) < 0.005 ? 0 : 1);
}

juce::String barsText(int first, int last)
{
    return last > first ? "bars " + juce::String(first) + " to " + juce::String(last) : "bar " + juce::String(first);
}

juce::String capital(const juce::String& text)
{
    return text.substring(0, 1).toUpperCase() + text.substring(1);
}

//==============================================================================
std::vector<Track> Finder::tracksFor(const juce::String& words) const
{
    std::vector<Track> result;
    for (auto part : juce::StringArray::fromTokens(words.replace(" and ", "&"), "&", {})) {
        const auto found = oneName(replaceAll(part.trim(), "^(both|all)(?: of)? (?=.)", ""));
        if (found.empty())
            return {};
        for (const auto& track : found)
            if (std::none_of(result.begin(), result.end(), [&](const Track& other) { return other.id == track.id; }))
                result.push_back(track);
    }
    return result;
}

std::optional<Section> Finder::sectionFor(const juce::String& words) const
{
    const auto caught = fits(words, "(?:(first|second|third|fourth|last|next|this|1st|2nd|3rd|4th) )?(.+?)(?: section| part)?(?: (\\d+))?");
    if (! caught || facts.sections.empty())
        return {};

    if (caught[1] == "this" && (caught[2] == "section" || caught[2] == "part")) {
        for (const auto& section : facts.sections)
            if (facts.playheadBeat >= section.startBeat - 0.001 && facts.playheadBeat < section.endBeat - 0.001)
                return section;
        return {};
    }

    // "Verse 2" may be a section's whole name, or the second one called "Verse".
    if (caught.has(3))
        for (const auto& section : facts.sections)
            if (nameWords(section.name) == nameWords(caught[2] + " " + caught[3]))
                return section;

    std::vector<Section> named;
    const auto wanted = nameWords(caught[2]);
    for (const auto& section : facts.sections)
        if (containsAll(nameWords(section.name), wanted))
            named.push_back(section);
    if (named.empty())
        return {};

    const juce::StringArray order { "first", "second", "third", "fourth", "1st", "2nd", "3rd", "4th" };
    int which = caught.has(3) ? caught[3].getIntValue() - 1 : order.indexOf(caught[1]) >= 0 ? order.indexOf(caught[1]) % 4 : -1;
    if (caught[1] == "last")
        which = static_cast<int>(named.size()) - 1;
    if (which >= 0)
        return which < static_cast<int>(named.size()) ? std::optional<Section>(named[static_cast<std::size_t>(which)]) : std::nullopt;

    // Several with one name: the next one from here.
    for (const auto& section : named)
        if (section.startBeat > facts.playheadBeat + 0.001)
            return section;
    return named.front();
}

std::vector<Track> Finder::oneName(juce::String words) const
{
    const auto selected = std::find_if(facts.tracks.begin(), facts.tracks.end(),
                                       [this](const Track& track) { return track.id == facts.selectedTrackId; });
    if (juce::StringArray { "it", "this", "that", "track", "this track", "that track", "selected track" }.contains(words))
        return selected != facts.tracks.end() ? std::vector<Track> { *selected } : std::vector<Track> {};

    const auto exact = nameWords(words);
    std::vector<Track> found;
    for (const auto& track : facts.tracks)
        if (nameWords(track.name) == exact)
            found.push_back(track);
    if (found.empty()) {
        words = replaceAll(words, " (track|tracks|part|parts|player|channel)$", "");
        for (const auto& track : facts.tracks)
            if (containsAll(nameWords(track.name), nameWords(words)))
                found.push_back(track);
    }
    if (found.empty()) {
        for (const auto& track : facts.tracks)
            if (containsAll(nameWords(track.plays), nameWords(words)))
                found.push_back(track);
    }

    // One word for several tracks means them all only in the plural; else the selected one of them.
    const bool plural = words.endsWithChar('s') && ! words.endsWith("ss");
    if (found.size() > 1 && ! plural) {
        if (selected != facts.tracks.end()
            && std::any_of(found.begin(), found.end(), [&](const Track& track) { return track.id == selected->id; }))
            return { *selected };
        return {};
    }
    return found;
}

/** "Drums and Bass are", "Drums are", but "Bass is". */
bool several(const juce::String& name)
{
    return name.endsWithIgnoreCase("s") && ! name.endsWithIgnoreCase("ss") && ! name.endsWithIgnoreCase("chorus");
}

bool several(const std::vector<Track>& tracks)
{
    return tracks.size() > 1 || (tracks.size() == 1 && several(tracks[0].name));
}

juce::String areOrIs(const std::vector<Track>& tracks) { return several(tracks) ? " are " : " is "; }

juce::StringArray namesOf(const std::vector<Track>& tracks)
{
    juce::StringArray names;
    for (const auto& track : tracks)
        names.add(track.name);
    return names;
}

juce::var object(std::initializer_list<std::pair<const char*, juce::var>> properties)
{
    auto result = makeObject();
    for (const auto& [name, value] : properties)
        setProp(result, name, value);
    return result;
}

juce::var atBeat(double beat) { return object({ { "beat", beat } }); }

PlainRequest change(const juce::String& says, const juce::String& done, std::vector<PlainRequest::Step> steps)
{
    PlainRequest request;
    request.says = says;
    request.done = done;
    request.undoName = says;
    request.steps = std::move(steps);
    return request;
}

/** What was asked is so already, or can't be: a sentence says it, and nothing happens. */
PlainRequest nothingToDo(const juce::String& says)
{
    PlainRequest request;
    request.says = says;
    request.nothingToDo = true;
    return request;
}

PlainRequest nothingKnown(const juce::String& says)
{
    auto request = nothingToDo(says);
    request.aurisMayKnow = true;
    return request;
}

/** Moves something without changing the song, so it has no undo step. */
PlainRequest action(const juce::String& says, std::vector<PlainRequest::Step> steps)
{
    auto request = change(says, {}, std::move(steps));
    request.undoName.clear();
    return request;
}

//==============================================================================
juce::String called(const Section& section, const SongFacts& facts)
{
    const auto same = std::count_if(facts.sections.begin(), facts.sections.end(),
                                    [&](const Section& other) { return nameWords(other.name) == nameWords(section.name); });
    return same > 1 ? section.name + " (bar " + juce::String(facts.barForBeat(section.startBeat)) + ")" : section.name;
}

std::optional<Section> meantSection(const juce::String& words, const SongFacts& facts, bool herePlease)
{
    auto found = Finder(facts).sectionFor(words);
    if (! found.has_value() || fits(words, "(?:first|second|third|fourth|last|next|this|1st|2nd|3rd|4th) .+|.+ \\d+"))
        return found;
    std::optional<Section> first;
    for (const auto& section : facts.sections) {
        if (! containsAll(nameWords(section.name), nameWords(words)))
            continue;
        if (herePlease && facts.playheadBeat >= section.startBeat - 0.001 && facts.playheadBeat < section.endBeat - 0.001)
            return section;
        if (! first.has_value())
            first = section;
    }
    return first.has_value() ? first : found;
}

std::vector<std::size_t> placesFor(const juce::String& words, const SongFacts& facts)
{
    std::set<std::size_t> places;
    for (auto part : juce::StringArray::fromTokens(words.replace(" and ", "&"), "&", {})) {
        part = part.trim();
        if (juce::StringArray { "start", "beginning", "start of song", "beginning of song" }.contains(part) && ! facts.sections.empty()) {
            places.insert(0);
            continue;
        }
        if (juce::StringArray { "end", "end of song", "last section", "last part" }.contains(part) && ! facts.sections.empty()) {
            places.insert(facts.sections.size() - 1);
            continue;
        }
        if (fits(part, "(?:every|each|all) (?:sections?|parts?)")) {
            for (std::size_t i = 0; i < facts.sections.size(); ++i)
                places.insert(i);
            continue;
        }
        const auto all = fits(part, "(?:every|each|all|both|all of|both of) (.+)");
        auto name = all ? all[1] : part;
        const auto plural = fits(name, "(verse|chorus|bridge|hook|solo|break|drop)(?:e?s)");
        if (plural)
            name = plural[1];
        if (all || plural) {
            bool any = false;
            for (std::size_t i = 0; i < facts.sections.size(); ++i)
                if (containsAll(nameWords(facts.sections[i].name), nameWords(name))) {
                    places.insert(i);
                    any = true;
                }
            if (! any)
                return {};
            continue;
        }
        const auto found = meantSection(part, facts);
        if (! found.has_value())
            return {};
        for (std::size_t i = 0; i < facts.sections.size(); ++i)
            if (facts.sections[i].id == found->id)
                places.insert(i);
    }
    return { places.begin(), places.end() };
}

juce::String sectionNames(const std::vector<std::size_t>& places, const SongFacts& facts)
{
    juce::StringArray names;
    for (const auto place : places)
        names.add(called(facts.sections[place], facts));
    return listOf(names);
}

juce::String theSections(const std::vector<std::size_t>& places, const SongFacts& facts)
{
    const auto name = sectionNames(places, facts);
    return (facts.sections[places.front()].name.containsAnyOf("0123456789") ? "" : "the ") + name;
}

std::pair<int, int> barsOf(const Section& section, const SongFacts& facts)
{
    const int first = facts.barForBeat(section.startBeat + 0.001);
    return { first, juce::jmax(first, facts.barForBeat(section.endBeat - 0.01)) };
}

const Section* sectionHere(const SongFacts& facts)
{
    for (const auto& section : facts.sections)
        if (facts.playheadBeat >= section.startBeat - 0.001 && facts.playheadBeat < section.endBeat - 0.001)
            return &section;
    return nullptr;
}

bool isWholeSong(const juce::String& words)
{
    return juce::StringArray { "song", "whole song", "everything", "all", "it all", "all of it", "music", "mix", "whole mix", "whole thing",
                               "all tracks", "every track", "track list", "everybody", "everyone" }.contains(words);
}

} // namespace kantus::plain
