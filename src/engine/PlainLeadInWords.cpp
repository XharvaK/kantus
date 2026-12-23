#include "engine/PlainReaders.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <regex>

/** Plain requests about what happens right before a section: "build up to the chorus", "stop everything
    for a beat before the drop", "add a riser", "no snare roll before the bridge". */
namespace kantus::plain {

namespace {

/** The parts of a lead-in by the names section.leadIn uses, "buildUp" among them, and how long each is
    asked to be; below zero when nobody said. */
using Parts = std::vector<std::pair<juce::String, double>>;

/** Takes "for a beat", "4 bar", "over the last 2 bars" out of the words. "Before bar 9" is a place. */
std::optional<double> takeLength(juce::String& words, const SongFacts& facts)
{
    static const std::regex length("(^| )((?:for|over|lasting|during|of|with|in|on) )?((?:last|whole|full|single|final) )*(?:(half|\\d+) )?(?:(?:whole|full|single) )?(bar|beat)s?(?: (?:long|of))?(?= |$)(?! \\d)");
    std::smatch match;
    const auto text = words.toStdString();
    if (! std::regex_search(text, match, length))
        return {};
    const bool counted = match[4].matched;
    const juce::String before(match[2].str());
    // "The beat stops" is about the drums.
    if (! counted && ! match[3].matched && ! before.startsWith("for") && ! before.startsWith("over"))
        return {};
    const double count = ! counted ? 1.0 : match[4].str() == "half" ? 0.5 : juce::String(match[4].str()).getDoubleValue();
    words = join(split(juce::String(match.prefix().str() + " " + match.suffix().str())));
    return count * (match[5].str() == "bar" ? facts.beatsPerBar : 1.0);
}

/** "Everything except the vocals": takes the exception out of the words. False when it names nobody. */
bool takeException(juce::String& words, const SongFacts& facts, std::vector<Track>& playOn)
{
    static const std::regex except(" (?:except(?: for)?|but(?: not| for| keep)?|apart from|other than|besides|without stopping) (.+?)(?= (?:right before|just before|before|into|for|over) |$)");
    static const std::regex goesOn(" (?:while|and let|and keep|but let|but keep|and|but) (.+?) (?:plays? on|goes on|go on|keeps? (?:going|playing|singing)|continues?|going|playing|singing|ringing)(?= (?:right before|just before|before|into|for|over) |$)");
    for (const auto* pattern : { &goesOn, &except }) {
        std::smatch match;
        const auto text = words.toStdString();
        if (! std::regex_search(text, match, *pattern))
            continue;
        playOn = Finder(facts).tracksFor(juce::String(match[1].str()));
        words = join(split(juce::String(match.prefix().str() + " " + match.suffix().str())));
        return ! playOn.empty();
    }
    return true;
}

/** What one piece of the sentence asks for, or nothing. */
juce::String partCalled(const juce::String& words, bool hasLength)
{
    static const juce::String everything = "(?:it|everything|everyone|everybody|all|it all|song|music|band|whole band|whole song|full band|players|all players|all tracks|instruments|all instruments)";
    static const std::vector<std::pair<const char*, juce::String>> kinds {
        { "tape", "(?:tape|vinyl|record|turntable|dj)(?: machine)? ?(?:stops?|brakes?|slow ?downs?)(?: effect)?|(?:stop|slow) tape(?: down)?|slow " + everything + " down like tape" },
        { "roll", "(?:snare |drum |snare drum )(?:rolls?|rush|builds?|build ?ups?)|roll (?:on )?(?:snare|drums?|snare drum)" },
        { "sweep", "(?:filter|high pass|highpass|hi pass|low cut)(?: filter)?(?: (?:sweeps?|rises?|risers?|up|build|build up|out|effect))*"
                   "|sweep(?: (?:filter|lows|low end|" + everything + "))?(?: (?:up|out|away))?"
                   "|filter (?:lows|low end|mix|whole mix|" + everything + ")(?: (?:out|up|away))?|(?:cut|take|filter|sweep) (?:out )?(?:lows|low end)(?: (?:out|away))?" },
        { "swell", "(?:(?:noise|white noise|cymbal|crash|reversed?|synth|cymbals) )*(?:risers?|rise|swells?|uplifters?|whoosh|woosh)"
                   "|reversed? (?:cymbals?|crash)|cymbal roll|rising (?:noise|sound)|white noise|noise sweep" },
        { "buildUp", "(?:builds?|building|build ?ups?|transitions?|lead ?in|lead up|ramps?)(?: (?:energy|tension|excitement|intensity|momentum|things|" + everything + "))?(?: up)?"
                     "|(?:more |some )?(?:tension|suspense)|build up (?:energy|tension|excitement|intensity|" + everything + ")|(?:energy|tension|" + everything + ") (?:builds?|ramps?)(?: up)?" },
        { "stop", "(?:full |dead |hard |complete |total )?(?:stops?|pause|gap|silence|rest|blackout|breath|breather)|(?:stop|pause|silence|mute|kill) " + everything
                      + "(?: out)?|(?:drop|cut|take|pull) (?:out " + everything + "|" + everything + " out)|" + everything
                      + " (?:stops?|drops? out|cuts? out|goes silent|go silent|pauses?|is silent|be silent|rests?)" },
    };
    for (const auto& [part, pattern] : kinds)
        if (fits(words, pattern))
            return part;
    // Without a length this could as well take the music before the section away.
    return hasLength && fits(words, "(?:drop|cut|take out) " + everything) ? juce::String("stop") : juce::String();
}

/** "A big 2 bar snare roll and a stop". Empty when a word of it is something else. */
Parts partsCalled(juce::String words, const SongFacts& facts)
{
    static const juce::StringArray fillers { "add", "put", "make", "do", "have", "play", "create", "insert", "use", "start", "let", "with", "try", "bring", "throw", "take",
                                             "in", "another", "big", "bigger", "nice", "good", "great", "short", "long", "little", "quick", "huge", "classic", "proper", "small",
                                             "slow", "fast", "dramatic", "epic", "some", "sudden", "brief", "tight", "then", "of", "there", "is", "should", "be", "needs", "its", "on" };
    Parts parts;
    words = replaceAll(words, " (?:and then|and|then|plus|with|followed by) ", "|");
    for (auto piece : juce::StringArray::fromTokens(words, "|", {})) {
        const auto length = takeLength(piece, facts);
        auto left = split(piece);
        while (left.size() > 1 && partCalled(join(left), length.has_value()).isEmpty() && fillers.contains(left[0]))
            left.remove(0);
        const auto part = partCalled(join(left), length.has_value());
        if (part.isEmpty())
            return {};
        parts.emplace_back(part, length.value_or(-1.0));
    }
    return parts;
}

juce::String nameOfPart(const juce::String& part)
{
    static const std::map<juce::String, juce::String> names { { "buildUp", "build up" }, { "roll", "snare roll" }, { "sweep", "filter sweep" },
                                                              { "swell", "cymbal swell" }, { "tape", "tape stop" }, { "stop", "stop" } };
    const auto found = names.find(part);
    return found != names.end() ? found->second : part;
}

juce::StringArray namesOfParts(const Parts& parts, const juce::String& article)
{
    juce::StringArray names;
    for (const auto& [part, length] : parts)
        names.addIfNotAlreadyThere(article + nameOfPart(part));
    return names;
}

juce::String andList(const juce::StringArray& names)
{
    return names.size() < 2 ? names[0] : names.joinIntoString(", ", 0, names.size() - 1) + " and " + names[names.size() - 1];
}

/** The parts that "build up" stands for. */
juce::StringArray singleParts(const juce::String& part)
{
    return part == "buildUp" ? juce::StringArray { "roll", "sweep", "swell" } : juce::StringArray { part };
}

bool hasPart(const Section& section, const juce::String& part)
{
    const auto single = singleParts(part);
    return std::all_of(single.begin(), single.end(), [&section](const juce::String& one) { return section.leadIn.contains(one); });
}

/** Where it leads to: sections by their names, or the one that starts at a bar. */
struct Target {
    std::vector<std::size_t> places;
    juce::String problem; ///< the place is known, but nothing can lead there
};

Target targetCalled(const juce::String& place, const SongFacts& facts)
{
    if (fits(place, "(?:very )?end(?: of song)?|song ends|end of (?:song|track)"))
        return { {}, "Nothing comes after the end of the song, so nothing can lead there. Try \"fade out at the end\"." };
    if (const auto bar = fits(place, "bar (\\d+)"); bar && bar[1].getIntValue() >= 1 && bar[1].getIntValue() < 10000) {
        const double beat = facts.beatForBar(bar[1].getIntValue());
        for (std::size_t i = 0; i < facts.sections.size(); ++i)
            if (std::abs(facts.sections[i].startBeat - beat) < 0.01)
                return { { i }, {} };
        return { {}, "No section starts at bar " + bar[1] + ", and it is always a section that something leads into. Try \"start the chorus at bar " + bar[1] + "\" first." };
    }
    if (fits(place, "next (?:section|part)|next 1|what comes next"))
        for (std::size_t i = 0; i < facts.sections.size(); ++i)
            if (facts.sections[i].startBeat > facts.playheadBeat + 0.01)
                return { { i }, {} };
    return { placesFor(place, facts), {} };
}

Request request(const Parts& parts, const Target& target, const std::vector<Track>& playOn, const SongFacts& facts)
{
    if (target.problem.isNotEmpty())
        return nothingKnown(target.problem);

    // Nothing comes before the start of the song.
    std::vector<std::size_t> places;
    std::copy_if(target.places.begin(), target.places.end(), std::back_inserter(places),
                 [&facts](std::size_t place) { return facts.sections[place].startBeat > 0.01; });
    if (places.empty())
        return nothingToDo("The song starts with " + facts.sections[target.places.front()].name + ", so nothing can lead into it.");

    const bool asUsual = std::all_of(parts.begin(), parts.end(), [](const auto& part) { return part.second < 0.0; });
    const bool there = std::all_of(places.begin(), places.end(), [&](std::size_t place) {
        return std::all_of(parts.begin(), parts.end(), [&](const auto& part) { return hasPart(facts.sections[place], part.first); });
    });
    const bool onlyStops = parts.size() == 1 && parts.front().first == "stop";
    const auto the = theSections(places, facts);
    if (asUsual && there && playOn.empty())
        return nothingToDo(onlyStops ? "Everything stops before " + the + " already."
                                     : capital(andList(namesOfParts(parts, "a "))) + (parts.size() > 1 ? " lead" : " leads") + " into " + the + " already.");

    std::vector<PlainRequest::Step> steps;
    for (const auto place : places) {
        auto args = object({ { "markerId", facts.sections[place].id } });
        for (const auto& [part, beats] : parts)
            args.getDynamicObject()->setProperty(part, beats);
        if (! playOn.empty()) {
            juce::Array<juce::var> ids;
            for (const auto& track : playOn)
                ids.add(track.id);
            args.getDynamicObject()->setProperty("playsThrough", ids);
        }
        steps.push_back({ "section.leadIn", args });
    }

    const auto lengthOf = [&facts](double beats) {
        const double bars = beats / facts.beatsPerBar;
        const bool inBars = bars > 0.99 && std::abs(bars - std::round(bars)) < 0.01;
        const double count = inBars ? bars : beats;
        return std::abs(count - 0.5) < 0.01 ? juce::String("half a beat") : plainNumber(count) + (inBars ? " bar" : " beat") + (std::abs(count - 1.0) < 0.01 ? "" : "s");
    };
    const auto except = playOn.empty() ? juce::String() : ", except " + listOf(namesOf(playOn));
    const auto names = sectionNames(places, facts);
    if (onlyStops) {
        const auto length = parts.front().second > 0.0 ? " for " + lengthOf(parts.front().second) : juce::String();
        return change("Stop everything" + length + " before " + names + except, "Everything" + except + (except.isEmpty() ? "" : ",") + " stops" + length + " before " + the + " now.",
                      std::move(steps));
    }
    juce::StringArray pieces;
    for (const auto& [part, beats] : parts)
        pieces.add(nameOfPart(part) + (beats > 0.0 ? " of " + lengthOf(beats) : juce::String()));
    return change(capital(andList(pieces)) + " before " + names + except,
                  capital(andList(namesOfParts(parts, "a "))) + (parts.size() > 1 ? " lead" : " leads") + " into " + the + " now.", std::move(steps));
}

/** "No snare roll before the chorus", "take the build up off". */
Request takeOff(const juce::String& s, const SongFacts& facts)
{
    auto caught = fits(s, "(?:remove|delete|take off|take out|take away|get rid of|clear|cancel|turn off|undo|no|no more|dont|do not|without) (.+)");
    if (! caught)
        caught = fits(s, "(?:take|turn|leave) (.+?) (?:off|out|away)");
    if (! caught)
        if (const auto split = fits(s, "(?:take|turn|leave) (.+?) (?:off|out|away) ((?:before|into|from|to|of|in) .+)"))
            caught.parts = { s, split[1] + " " + split[2] };
    if (! caught)
        return {};

    auto what = caught[1];
    std::vector<std::size_t> places;
    if (const auto placed = fits(what, "(.+?)(?: (?:right|just|up|leading))* (?:before|into|from|of|to|in|for|at) (.+)")) {
        const auto target = targetCalled(placed[2], facts);
        if (target.places.empty())
            return {};
        what = placed[1];
        places = target.places;
    }

    const bool all = static_cast<bool>(fits(what, "lead ?ins?|any lead ?ins?|all lead ?ins?|transitions?"));
    juce::StringArray wanted { "roll", "sweep", "swell", "tape", "stop" };
    juce::String name = "lead-in";
    if (! all) {
        const auto parts = partsCalled(what, facts);
        if (parts.empty())
            return {};
        wanted.clear();
        for (const auto& [part, length] : parts)
            wanted.addArray(singleParts(part));
        name = andList(namesOfParts(parts, {}));
    }

    const auto has = [&](std::size_t place) {
        return std::any_of(wanted.begin(), wanted.end(), [&](const juce::String& part) { return facts.sections[place].leadIn.contains(part); });
    };
    const bool named = ! places.empty();
    if (! named)
        for (std::size_t i = 0; i < facts.sections.size(); ++i)
            places.push_back(i);
    const auto asked = places;
    std::erase_if(places, [&](std::size_t place) { return ! has(place); });
    if (places.empty())
        return nothingToDo("There is no " + name + " before " + (named ? theSections(asked, facts) : juce::String("any section")) + ".");

    std::vector<PlainRequest::Step> steps;
    for (const auto place : places) {
        auto args = object({ { "markerId", facts.sections[place].id } });
        for (const auto& part : wanted)
            args.getDynamicObject()->setProperty(part, 0.0);
        steps.push_back({ "section.leadIn", args });
    }
    return change("Take the " + name + " before " + sectionNames(places, facts) + " off", "There is no " + name + " before " + theSections(places, facts) + " now.", std::move(steps));
}

} // namespace

Request leadIn(const juce::String& sentence, const SongFacts& facts)
{
    // An empty section between two others is another matter.
    if (facts.sections.empty() || facts.beatForBar == nullptr || fits(sentence, ".*\\b(?:(?:build ?up|build|new|transition) section|empty|room)\\b.*"))
        return {};
    if (auto off = takeOff(sentence, facts))
        return off;

    auto s = sentence;
    std::vector<Track> playOn;
    if (! takeException(s, facts, playOn))
        return {};

    const auto sectionAfter = [&facts](const juce::String& name) -> std::optional<std::size_t> {
        const auto here = placesFor(name, facts);
        return here.size() == 1 && here.front() + 1 < facts.sections.size() ? std::optional<std::size_t>(here.front() + 1) : std::nullopt;
    };

    // "Stop on the last beat of the verse".
    if (const auto end = fits(s, "(.+?) (?:on|in|for|at|over|during) (?:very )?(?:last|final) (?:(half|\\d+) )?(beat|bar)s? of (.+)"))
        if (const auto next = sectionAfter(end[4])) {
            auto parts = partsCalled(end[1], facts);
            const double count = end.has(2) ? (end[2] == "half" ? 0.5 : end[2].getDoubleValue()) : 1.0;
            for (auto& [part, length] : parts)
                length = length < 0.0 ? count * (end[3] == "bar" ? facts.beatsPerBar : 1.0) : length;
            return parts.empty() ? Request() : request(parts, { { *next }, {} }, playOn, facts);
        }

    // "Lead into the chorus". A lead is also a sound, so this is the only way it is a lead-in.
    if (const auto leads = fits(s, "leads? (?:up )?(?:into|in to|to) (.+)"); leads && ! fits(leads[1], ".+ (?:with|using|by) .+"))
        if (const auto target = targetCalled(leads[1], facts); ! target.places.empty())
            return request({ { "buildUp", -1.0 } }, target, playOn, facts);

    // "Let the chorus drop".
    if (const auto drops = fits(s, "(?:(?:let|make|have) (.+?)|(.+?) should) (?:really )?drop|drop into (.+)"))
        if (const auto target = targetCalled(drops[1] + drops[2] + drops[3], facts); ! target.places.empty())
            return request({ { "buildUp", -1.0 }, { "stop", -1.0 } }, target, playOn, facts);

    struct Reading {
        juce::String what, place;
        bool leadsTo = false; ///< "to" and "for" say less than "before" and "into"
    };
    std::vector<Reading> readings;
    if (const auto a = fits(s, "(?:lead|go|get|move|come|transition) (?:up )?(?:into|in to|to) (.+?) (?:with|using|by) (.+)"))
        readings.push_back({ a[2], a[1] });
    if (const auto b = fits(s, "(.+?) (?:needs?|gets?|should have|should get|could use|wants?|has|have) (.+)"))
        readings.push_back({ b[2], b[1] });
    if (const auto c = fits(s, "(?:right |just )?before (.+)")) {
        const auto words = split(c[1]);
        for (int i = 1; i < words.size(); ++i)
            readings.push_back({ words.joinIntoString(" ", i), words.joinIntoString(" ", 0, i) });
    }
    const auto words = split(s);
    for (int i = 1; i + 1 < words.size(); ++i) {
        const auto& link = words[i];
        if (! juce::StringArray { "before", "into", "to", "for", "at" }.contains(link))
            continue;
        auto what = words;
        what.removeRange(i, what.size());
        while (what.size() > 1 && juce::StringArray { "right", "just", "leading", "going", "up", "in", "directly", "shortly", "that", "goes", "leads" }.contains(what[what.size() - 1])
               && partCalled(join(what), false).isEmpty())
            what.remove(what.size() - 1);
        readings.push_back({ join(what), words.joinIntoString(" ", i + 1), link == "to" || link == "for" });
        if (link == "at" && ! fits(readings.back().place, "(?:very )?end(?: of song)?"))
            readings.pop_back();
    }

    for (auto& reading : readings) {
        // "Before the chorus for a beat": the length may come last, and so may what it is made of.
        auto place = reading.place;
        Parts madeOf;
        if (const auto with = fits(place, "(.+?) (?:with|using) (.+)")) {
            madeOf = partsCalled(with[2], facts);
            if (madeOf.empty())
                continue;
            place = with[1];
        }
        const auto lengthLast = takeLength(place, facts);
        const auto target = targetCalled(place, facts);
        if (target.places.empty() && target.problem.isEmpty())
            continue;
        auto parts = partsCalled(reading.what, facts);
        if (parts.empty()) // "drop everything" is a stop when a length comes with it
            if (lengthLast.has_value())
                parts = partsCalled(reading.what + " for " + plainNumber(*lengthLast) + " beats", facts);
        if (parts.empty())
            continue;
        if (! madeOf.empty()) {
            if (parts.size() == 1 && parts.front().first == "buildUp")
                parts.clear();
            parts.insert(parts.end(), madeOf.begin(), madeOf.end());
        }
        if (reading.leadsTo && fits(reading.what, ".*(?:noise|tension|suspense)")) // in the chorus, more likely
            continue;
        if (reading.leadsTo && std::any_of(parts.begin(), parts.end(), [](const auto& part) { return part.first == "sweep" || part.first == "stop" || part.first == "tape"; }))
            continue;
        if (lengthLast.has_value())
            for (auto& [part, length] : parts)
                length = length < 0.0 ? *lengthLast : length;
        if (std::any_of(parts.begin(), parts.end(), [](const auto& part) { return part.second > 64.0; }))
            continue;
        return request(parts, target, playOn, facts);
    }

    // Without a place it leads to what comes next.
    if (const auto here = fits(s, "(?:add |put |make |play |do |insert )?(?:\\d+ (?:bar|beat)s? )?(riser|cymbal swell|noise riser|reverse cymbal|snare roll|drum roll|filter sweep|tape stop)(?: here| in)?")) {
        const auto parts = partsCalled(s.endsWith(" here") ? s.dropLastCharacters(5) : s, facts);
        const auto next = targetCalled("next section", facts);
        if (parts.size() == 1 && ! next.places.empty())
            return request(parts, next, playOn, facts);
    }
    return {};
}

} // namespace kantus::plain
