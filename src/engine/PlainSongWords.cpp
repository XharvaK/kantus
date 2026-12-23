#include "engine/PlainReaders.h"

#include "engine/ChordDetector.h"
#include "engine/ChordLine.h"
#include "engine/ComposeEngine.h"
#include "engine/commands/CommandSchemaHelpers.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <regex>
#include <set>

/** Plain requests about the song itself: places, chords, keys, bars and sections. */
namespace kantus::plain {

using commands::makeObject;
using commands::setProp;

namespace {

struct Spot {
    double beat = 0.0;
    juce::String name;
};

/** "bar 9", "the chorus", "the start", "the last 4 bars". `atEnd`: the end of the music is a place too. */
std::optional<Spot> spotCalled(const juce::String& place, const SongFacts& facts, bool atEnd)
{
    if (juce::StringArray { "start", "beginning", "top", "begin" }.contains(place))
        return Spot { 0.0, "the start" };
    if (atEnd && juce::StringArray { "end", "end of song", "last bar" }.contains(place) && facts.musicEndBeat > 0.0)
        return Spot { facts.musicEndBeat, "the end" };
    if (const auto last = fits(place, "last (\\d+) bars?"); last && last[1].getIntValue() >= 1 && facts.musicEndBeat > 0.0) {
        const int bar = juce::jmax(1, facts.barForBeat(facts.musicEndBeat - 0.001) - last[1].getIntValue() + 1);
        return Spot { facts.beatForBar(bar), "bar " + juce::String(bar) };
    }
    if (const auto bar = fits(place, "(?:bar )?(\\d+)"); bar && bar[1].getIntValue() >= 1 && bar[1].getIntValue() < 10000)
        return Spot { facts.beatForBar(bar[1].getIntValue()), "bar " + bar[1] };
    if (const auto section = Finder(facts).sectionFor(place))
        return Spot { section->startBeat, section->name };
    return {};
}

} // namespace

Request moveRegions(const juce::String& s, const SongFacts& facts)
{
    static constexpr const char* kThese = "(?:this|it|that|these|them|those|selection|this region|region|regions|these regions|selected regions?)";
    const bool someRegions = facts.selectedRegions.has_value() && ! facts.selectedRegions->empty();
    if (someRegions || facts.takesSelected) {
        const auto what = ! someRegions ? "takes" : facts.selectedRegions->size() > 1 ? "regions" : "region";
        if (fits(s, juce::String("(?:delete|remove|erase|get rid of) ") + kThese)) {
            auto request = action(juce::String("Delete the selected ") + what, { { "kantus.edit.delete", {}, true } });
            request.asksFirst = true;
            return request;
        }
        if (someRegions && fits(s, juce::String("(?:duplicate|repeat|copy) ") + kThese))
            return action(juce::String("Duplicate the selected ") + what, { { "kantus.edit.duplicate", {}, true } });
    }

    auto caught = fits(s, juce::String("(move|shift|drag|put|copy|duplicate|paste) ") + kThese + " (?:over )?(?:to|at|into|in) (.+)|(?:put|move) " + kThese + " (here)");
    if (! caught)
        return {};
    const bool copies = caught[1] == "copy" || caught[1] == "duplicate" || caught[1] == "paste";
    const auto place = caught[2] + caught[3];
    const auto spot = place == "here" || place == "playhead" ? std::optional<Spot>(Spot { facts.playheadBeat, "the playhead" }) : spotCalled(place, facts, true);
    if (! spot.has_value() || ! facts.selectedRegions.has_value())
        return {};
    const auto& regions = *facts.selectedRegions;
    if (regions.empty() && facts.takesSelected) {
        const auto* section = sectionHere(facts);
        const auto name = section == nullptr && facts.sections.empty() ? juce::String() : (section != nullptr ? *section : facts.sections.front()).name.toLowerCase();
        return nothingKnown("Takes go along with their section or bars. Try \"" + (name.isEmpty() ? juce::String("copy bars 1 to 4 to bar 9") : "copy the " + name + " to the end") + "\".");
    }
    if (regions.empty())
        return nothingKnown("Click the region first, then say it again.");
    const auto which = regions.size() == 1 ? juce::String("the selected region") : "the " + juce::String(static_cast<int>(regions.size())) + " selected regions";
    if (copies)
        return action("Copy " + which + " to " + spot->name, { { "kantus.edit.copy", {}, true }, { "transport.setPosition", atBeat(spot->beat) }, { "kantus.edit.paste", {}, true } });

    double first = regions.front().startBeat;
    for (const auto& region : regions)
        first = juce::jmin(first, region.startBeat);
    if (std::abs(first - spot->beat) < 0.001)
        return nothingToDo(capital(which) + (regions.size() == 1 ? " is" : " are") + " there already.");
    std::vector<PlainRequest::Step> steps;
    for (const auto& region : regions)
        steps.push_back({ "clip.move", object({ { "clipId", region.id }, { "startBeat", spot->beat + region.startBeat - first } }) });
    return change("Move " + which + " to " + spot->name, capital(which) + (regions.size() == 1 ? " is" : " are") + " at " + spot->name + " now.", std::move(steps));
}

Request goSomewhere(const juce::String& s, const SongFacts& facts)
{
    juce::String place;
    bool play = false, record = false;
    std::vector<Track> toRecord;
    if (const auto a = fits(s, "(?:go |jump |skip |take me |move |back )(?:back )?to (.+)")) {
        place = a[1];
    } else if (const auto b = fits(s, "(?:play|start|start playing|go|play it|play song)?(?: ?from) (.+)")) {
        place = b[1];
        play = true;
    } else if (const auto again = fits(s, "(?:record|start recording)(?: me| it| again)? (?:from|at|over|in|during) (.+)")) {
        place = again[1];
        record = true;
    } else if (const auto one = fits(s, "(?:record|sing|start recording) (.+?)(?: again)? (?:from|at|over|in|during) (.+)")) {
        toRecord = Finder(facts).tracksFor(one[1]);
        if (toRecord.size() != 1 || toRecord[0].player)
            return {};
        place = one[2];
        record = true;
    } else if (const auto c = fits(s, "play (.+)")) {
        place = c[1];
        play = true;
    } else if (fits(s, "bar \\d+")) {
        place = s;
    } else {
        return {};
    }

    const auto spot = spotCalled(place, facts, ! play);
    if (! spot.has_value())
        return {};

    std::vector<PlainRequest::Step> steps { { "transport.setPosition", atBeat(spot->beat) } };
    if (! toRecord.empty())
        steps.push_back({ "mixer.set", object({ { "trackId", toRecord[0].id }, { "arm", true } }) });
    if (play)
        steps.push_back({ "transport.play", makeObject() });
    if (record)
        steps.push_back({ "kantus.transport.toggleRecord", {}, true });
    return action((play ? juce::String("Play from ") : ! record ? juce::String("Go to ") : "Record " + (toRecord.empty() ? juce::String() : toRecord[0].name + " ") + "from ") + spot->name,
                  std::move(steps));
}

Request loop(const juce::String& s, const SongFacts& facts)
{
    if (fits(s, "(?:stop looping|stop loop|stop cycling|loop off|cycle off|no loop|turn off loop|turn loop off|turn off cycle|turn cycle off)"))
        return action("Turn the cycle off", { { "cycle.toggle", object({ { "enabled", false } }) } });
    if (fits(s, "(?:loop on|cycle on|turn on loop|turn loop on|turn on cycle|turn cycle on)"))
        return action("Turn the cycle on", { { "cycle.toggle", object({ { "enabled", true } }) } });

    const auto caught = fits(s, "(?:loop|cycle|repeat) (.+)");
    if (! caught)
        return {};
    double start = 0.0, end = 0.0;
    juce::String name;
    if (const auto bars = fits(caught[1], "(?:from )?(?:bars? )?(\\d+)(?: (?:to|through|until|and) (?:bar )?(\\d+))?")) {
        const int first = bars[1].getIntValue();
        const int last = bars.has(2) ? bars[2].getIntValue() : first;
        if (first < 1 || last < first || last > 9999)
            return {};
        start = facts.beatForBar(first);
        end = facts.beatForBar(last + 1);
        name = first == last ? "bar " + juce::String(first) : "bars " + juce::String(first) + " to " + juce::String(last);
    } else if (const auto section = Finder(facts).sectionFor(caught[1])) {
        start = section->startBeat;
        end = section->endBeat;
        name = section->name;
    }
    if (end <= start)
        return {};
    return action("Cycle " + name, { { "cycle.set", object({ { "start", atBeat(start) }, { "end", atBeat(end) }, { "enabled", true } }) } });
}

//==============================================================================
/** "chords C Am F G", "add the chords Dm G", "Am F C G in the chorus", "chords A minor, F at bar 9". */
Request chords(const juce::String& typed, const SongFacts& facts)
{
    // "Verse chords Am F" and "chords in the chorus: F G Am" say the place first.
    static const std::regex placeFirst("(?:(?:please|write|add|put|use|set|play|make|change|the) )*(?:(.+?) chords?|chords? (?:in|for|of|to|at|on) (?:the )?(.+?))(?: (?:are|is|to|now))?:? ?((?: |:).+)", std::regex::icase);
    std::smatch named;
    const auto sentence = split(typed.trim().trimCharactersAtEnd(".!")).joinIntoString(" ").toStdString();
    if (std::regex_match(sentence, named, placeFirst)) {
        auto line = juce::String(named[3].str()).trimCharactersAtStart(": ").trim();
        auto place = juce::String(named[1].str() + named[2].str());
        // Where the place ends and the chords begin is for the sections to say.
        const auto all = split(place + " " + line);
        for (int i = split(place).size(); i < all.size(); ++i)
            if (const auto where = readable(all.joinIntoString(" ", 0, i).trimCharactersAtEnd(":"));
                meantSection(where, facts, false).has_value() || fits(where, "bars? \\d+(?: (?:to|and) (?:bar )?\\d+)?"))
                if (const auto rest = all.joinIntoString(" ", i); ChordLine::read(rest).has_value())
                    return chords("chords " + rest + " in " + where, facts);
    }

    // "Make the chorus F G Em Am".
    static const std::regex bare("(?:(?:please|now|ok|okay|then) )*(?:make|change|set|let) (.+)", std::regex::icase);
    if (std::regex_match(sentence, named, bare)) {
        const auto all = split(juce::String(named[1].str()));
        for (int i = 1; i < all.size(); ++i)
            if (const auto where = readable(all.joinIntoString(" ", 0, i)); meantSection(where, facts, false).has_value()) {
                const auto rest = juce::String(std::regex_replace(all.joinIntoString(" ", i).toStdString(), std::regex("^(?:(?:to|be|play|go|say|as) )+", std::regex::icase), ""));
                if (const auto line = ChordLine::read(rest); line.has_value() && line->getNumChords() > 1)
                    return chords("chords " + rest + " in " + where, facts);
            }
    }

    static const std::regex opening("(?:(?:please|ok|okay|now|and|then|so|auris|kantus|can you|could you|let's|lets) )*"
                                    "(?:(add|append|continue with|go on with|use|play|set|write|put|make|change) )?"
                                    "(?:(?:to|the|these|those|some|a|an|my|our|down) )*(?:(new|next|more) )?"
                                    "(?:(?:chord progression|progression|chords|chord)\\b(?: (?:are|is|to|now))*:?)?\\s*(.*)",
                                    std::regex::icase);
    std::smatch match;
    const auto raw = split(typed.trim().trimCharactersAtEnd(".!")).joinIntoString(" ").toStdString();
    if (! std::regex_match(raw, match, opening))
        return {};

    const auto verb = juce::String(match[1].str()).toLowerCase();
    const auto which = juce::String(match[2].str()).toLowerCase();
    auto rest = juce::String(match[3].str()).trim();
    const auto lead = juce::String(raw).dropLastCharacters(rest.length()).toLowerCase();
    const bool announced = lead.contains("chord") || lead.contains("progression");

    // Where: "at bar 9", "in bars 5 to 8", "in the chorus", "here". Else where the playhead is, or
    // after the last chord for "add" and "more".
    int bar = 0, bars = 0;
    static const std::regex place("(.*?\\S) (?:at|from|in|on|for|over|to|into|under|during) (?:the )?(.+)", std::regex::icase);
    std::smatch where;
    const auto rawRest = rest.toStdString();
    if (std::regex_match(rawRest, where, place)) {
        rest = where[1].str();
        const auto named = readable(juce::String(where[2].str()));
        if (const auto range = fits(named, "bars? (\\d+)(?: (?:to|and) (?:bar )?(\\d+))?")) {
            bar = range[1].getIntValue();
            bars = range.has(2) ? range[2].getIntValue() - bar + 1 : 0;
            if (bar < 1 || (range.has(2) && bars < 1))
                return {};
        } else if (const auto section = Finder(facts).sectionFor(named)) {
            bar = facts.barForBeat(section->startBeat);
            bars = juce::jmax(1, facts.barForBeat(section->endBeat - 0.01) - bar + 1);
        } else if (named == "cycle" && facts.cycleOn) {
            bar = facts.barForBeat(facts.cycleStartBeat);
            bars = juce::jmax(1, facts.barForBeat(facts.cycleEndBeat - 0.01) - bar + 1);
        } else {
            return {};
        }
    } else if (rest.endsWithIgnoreCase(" here")) {
        rest = rest.dropLastCharacters(5);
        bar = facts.barForBeat(facts.playheadBeat);
    }

    const auto line = ChordLine::read(rest);
    // Without the word "chords" a letter or two could mean anything.
    if (! line.has_value()
        || (! announced && line->getNumChords() < (juce::String("ABCDEFG").containsChar(rest[0]) ? 2 : 3)))
        return {};

    if (bar == 0) {
        const bool goesOn = verb == "add" || verb == "append" || verb.contains("with") || which == "next" || which == "more";
        const bool inCycle = facts.cycleOn && facts.playheadBeat >= facts.cycleStartBeat - 0.001
                             && facts.playheadBeat < facts.cycleEndBeat;
        const double beat = goesOn ? facts.nextChordBeat : inCycle ? facts.cycleStartBeat : facts.playheadBeat;
        bar = facts.barForBeat(beat + 0.001);
        if (goesOn && facts.beatForBar(bar) < beat - 0.001)
            ++bar;
    }

    const auto whole = line->filling(bars);
    const int lastBar = bar + whole.getNumBars() - 1;
    const auto text = line->toText();
    const auto there = lastBar > bar ? "bars " + juce::String(bar) + " to " + juce::String(lastBar) : "bar " + juce::String(bar);
    auto args = object({ { "chords", text }, { "bar", bar } });
    if (bars > 0)
        setProp(args, "bars", bars);
    return change("Write " + text + " in " + there, capital(there) + (lastBar > bar ? " are " : " is ") + text + " now.",
                  { { "chord.write", args } });
}

namespace {

/** The chords that sound between two beats, in their order. */
juce::StringArray chordsBetween(const SongFacts& facts, double startBeat, double endBeat)
{
    juce::StringArray names;
    for (const auto& chord : facts.chords)
        if (chord.startBeat < endBeat - 0.01 && chord.startBeat + chord.lengthBeats > startBeat + 0.01)
            names.add(chord.name);
    return names;
}

} // namespace

/** "repeat the chords", "same chords in the chorus", "keep the chords going until bar 16". */
Request repeatChords(const juce::String& s, const SongFacts& facts)
{
    static constexpr const char* kChords = "(?:chords|chord progression|progression)";

    // "Use the verse chords in the bridge", "the bridge has the same chords as the verse".
    juce::String source, target;
    if (const auto e = fits(s, juce::String("(?:use |put |play |write )?same ") + kChords + " (?:as|like|from) (?:in )?(.+?) (?:in|for|to|into|over) (.+)")) {
        source = e[1];
        target = e[2];
    } else if (const auto d = fits(s, juce::String("(?:use |put |play |write )?same ") + kChords + " (?:in|for|over) (.+?) (?:as|like) (?:in )?(.+)")) {
        target = d[1];
        source = d[2];
    } else if (const auto a = fits(s, juce::String("(?:use |put |play |copy |write |repeat |take )?(?:same )?(.+?) ") + kChords + " (?:in|for|to|into|over|on|under)(?: also)? (.+?)(?: (?:too|also|as well))?")) {
        source = a[1];
        target = a[2];
    } else if (const auto b = fits(s, juce::String("(?:use |put |play |copy |write |repeat |take )?(?:same )?") + kChords + " (?:of|from|in) (.+?) (?:in|for|to|into|over|under) (.+?)(?: (?:too|also|as well))?")) {
        source = b[1];
        target = b[2];
    } else if (const auto c = fits(s, juce::String("(?:give |make |let )?(.+?) (?:has |have |gets |get |should have |uses |use |with |play |plays )?same ") + kChords + " (?:as|like|of|from) (?:in )?(.+)")) {
        target = c[1];
        source = c[2];
    }
    if (source.isNotEmpty() && ! juce::StringArray { "last", "those", "these", "same", "new", "more" }.contains(source)) {
        const auto from = meantSection(source, facts, false);
        const auto to = meantSection(target, facts, false);
        if (from.has_value() && to.has_value() && from->id != to->id) {
            if (chordsBetween(facts, from->startBeat, from->endBeat).isEmpty())
                return nothingToDo("There are no chords in " + called(*from, facts) + " to copy.");
            const auto [first, last] = barsOf(*from, facts);
            const auto [at, until] = barsOf(*to, facts);
            return change("Use the chords of " + called(*from, facts) + " in " + called(*to, facts), called(*to, facts) + " has the chords of " + called(*from, facts) + " now.",
                          { { "chord.repeat", object({ { "fromBar", first }, { "toBar", last }, { "atBar", at }, { "untilBar", until } }) } });
        }
    }

    static const auto again = juce::String("(?:repeat|loop|continue|copy) (?:last |same )?") + kChords
                              + "(?: again)?(?: (to|until|till|through|in|into|for|over) (.+))?";
    static const auto same = juce::String("(?:use |put |play |add |write )?(?:same |those |last )") + kChords
                             + "(?: again)?(?: (to|until|till|through|in|into|for|over) (.+))?";
    static const auto going = juce::String("(?:keep|go on with) ") + kChords + "(?: going)?(?: (to|until|till|through|in|into|for|over) (.+))?";
    auto caught = fits(s, again.toRawUTF8());
    if (! caught)
        caught = fits(s, same.toRawUTF8());
    if (! caught)
        caught = fits(s, going.toRawUTF8());
    if (! caught)
        return {};
    if (facts.nextChordBeat <= facts.chordRowBeat)
        return nothingToDo("There are no chords to repeat yet. Write some first, such as \"chords Am F C G\".");

    const int from = facts.barForBeat(facts.chordRowBeat + 0.001), to = facts.barForBeat(facts.nextChordBeat - 0.01);
    int at = to + 1, until = 0;

    if (caught.has(2)) {
        const auto place = caught[2];
        if (const auto bar = fits(place, "bars? (\\d+)"); bar && ! juce::StringArray { "in", "into", "for", "over" }.contains(caught[1])) {
            until = bar[1].getIntValue();
        } else if (const auto range = fits(place, "bars? (\\d+) (?:to|and) (?:bar )?(\\d+)")) {
            at = range[1].getIntValue();
            until = range[2].getIntValue();
        } else if (const auto section = meantSection(place, facts, false)) {
            at = facts.barForBeat(section->startBeat + 0.001);
            until = facts.barForBeat(section->endBeat - 0.01);
        } else if (place == "end" || place == "end of song") {
            until = facts.barForBeat(facts.musicEndBeat - 0.01);
        } else {
            return {};
        }
    } else {
        // To the end of their section, else as far as the music goes, else once more.
        double end = facts.musicEndBeat;
        for (const auto& section : facts.sections)
            if (facts.nextChordBeat > section.startBeat + 0.001 && facts.nextChordBeat < section.endBeat - 0.001)
                end = section.endBeat;
        until = facts.barForBeat(end - 0.01);
        if (until < at)
            until = to + (to - from + 1);
    }
    if (at < 1 || until < at || until > 9999)
        return {};
    const auto there = until > at ? "bars " + juce::String(at) + " to " + juce::String(until) : "bar " + juce::String(at);
    return change("Repeat the chords in " + there, "The chords go on in " + there + ".",
                  { { "chord.repeat", object({ { "fromBar", from }, { "toBar", to }, { "atBar", at }, { "untilBar", until } }) } });
}

/** "copy bars 1 to 4 to bar 9", "repeat bars 5 to 8 at the end", "copy bar 4 into the chorus". */
Request copyBars(const juce::String& s, const SongFacts& facts)
{
    const auto caught = fits(s, "(?:copy|duplicate|repeat|paste|play|put) bars? (\\d+)(?: (?:to|through|until|and) (?:bar )?(\\d+))?(?: again)?"
                                " (?:to|at|on|from|in|into|for|as|after) (.+)");
    if (! caught)
        return {};
    const int from = caught[1].getIntValue(), to = caught.has(2) ? caught[2].getIntValue() : from;
    if (from < 1 || to < from || to > 9999)
        return {};
    const bool after = s.contains(" after ");
    int at = 0;
    if (const auto bar = fits(caught[3], "bar (\\d+)"))
        at = bar[1].getIntValue() + (after ? 1 : 0);
    else if (juce::StringArray { "end", "very end", "end of song" }.contains(caught[3]))
        at = facts.barForBeat(juce::jmax(facts.musicEndBeat, facts.beatForBar(to + 1)) - 0.01) + 1;
    else if (const auto section = meantSection(caught[3], facts, false))
        at = facts.barForBeat((after ? section->endBeat : section->startBeat) + 0.001);
    if (at < 1)
        return {};
    const auto which = to > from ? "bars " + juce::String(from) + " to " + juce::String(to) : "bar " + juce::String(from);
    if (at > from && at <= to)
        return nothingToDo("A copy of " + which + " can't start in bar " + juce::String(at) + ", in the middle of it.");
    if (facts.hasMusic && ! facts.hasMusic(facts.beatForBar(from), facts.beatForBar(to + 1)))
        return nothingToDo("Nothing plays in " + which + ".");
    const int length = to - from + 1;
    const bool makesRoom = facts.hasMusic && facts.hasMusic(facts.beatForBar(at), facts.beatForBar(at + length));
    return change("Copy " + which + " to bar " + juce::String(at)
                      + (makesRoom ? ", and move what is there " + (length > 1 ? juce::String(length) + " bars" : juce::String("1 bar")) + " later" : juce::String()),
                  capital(which) + (to > from ? " play" : " plays") + " again from bar " + juce::String(at) + " now.",
                  { { "bars.copy", object({ { "fromBar", from }, { "toBar", to }, { "atBar", at } }) } });
}

//==============================================================================
namespace {

/** "a minor", "in F# major", "Bb": read from what was typed, where "a" is no article. */
std::optional<std::pair<int, bool>> keyIn(const juce::String& typed)
{
    static const std::regex pattern("(?:^|[^a-z#])([a-g])\\s*(#|-?sharp|-?flat|b)?\\s*-?\\s*(major|minor|maj|min)\\b", std::regex::icase);
    std::smatch match;
    const auto text = typed.toStdString();
    if (! std::regex_search(text, match, pattern))
        return {};
    const auto sign = juce::String(match[2].str()).toLowerCase();
    const auto letter = juce::String(match[1].str()).toUpperCase();
    const int root = ComposeEngine::noteNameToPitchClass(letter + (sign.isEmpty() ? "" : sign == "#" || sign.contains("sharp") ? "#" : "b"));
    if (root < 0)
        return {};
    return std::pair<int, bool> { root, juce::String(match[3].str()).toLowerCase().startsWith("min") };
}

/** "in E" at the end says the keynote and leaves major or minor to the music. */
std::optional<int> keynoteIn(const juce::String& typed)
{
    static const std::regex pattern(".*\\bin (?:the )?(?:key (?:of )?)?([a-g])\\s*(#|-?sharp|-?flat|b)?(?: (?:for|over|at|from|starting) .+)?[.!?\\s]*", std::regex::icase);
    std::smatch match;
    const auto text = typed.toStdString();
    if (! std::regex_match(text, match, pattern))
        return {};
    const auto sign = juce::String(match[2].str()).toLowerCase();
    const int root = ComposeEngine::noteNameToPitchClass(juce::String(match[1].str()).toUpperCase() + (sign.isEmpty() ? "" : sign == "#" || sign.contains("sharp") ? "#" : "b"));
    return root < 0 ? std::nullopt : std::optional<int>(root);
}

int wrapped(int pitchClass) { return ((pitchClass % 12) + 12) % 12; }
int majorKeynoteOf(int root, bool minor) { return wrapped(minor ? root + 3 : root); }

juce::String keyName(int root, bool minor)
{
    return pitchNameInKey(wrapped(root), majorKeynoteOf(root, minor)) + (minor ? " minor" : " major");
}

} // namespace

Request questions(const juce::String& s, const SongFacts& facts)
{
    if (fits(s, "(?:(?:what|whats|which|tell me|show me)(?: is| are)? )?(?:song )?key(?: (?:is|are) (?:this|song|it|we|that))?(?: in)?(?: of song| of this)?|what is it in|(?:what|which) key (?:is|are) .+")) {
        if (facts.keyRoot < 0)
            return nothingToDo("Kantus hears the key from the chords, and there are none yet.");
        return nothingToDo("The song is in " + keyName(facts.keyRoot, facts.keyIsMinor) + ", going by its chords.");
    }

    // Where, how long, how fast, who.
    if (fits(s, "where am i|where are we|(?:what|which) bar (?:is this|am i in|are we in)|where is playhead|wheres playhead")) {
        const auto* here = sectionHere(facts);
        return nothingToDo("You are at bar " + juce::String(facts.barForBeat(facts.playheadBeat + 0.001)) + (here != nullptr ? ", in " + here->name : juce::String()) + ".");
    }
    auto length = fits(s, "how (?:long|many bars) (?:is|are|does|has) (.+?)(?: have| last| go on)?");
    if (! length)
        length = fits(s, "how many bars (?:are )?(?:in|has) (.+)|length of (.+)");
    if (const auto one = length ? meantSection(length[1] + (length.parts.size() > 2 ? length[2] : juce::String()), facts) : std::nullopt) {
        const auto [first, last] = barsOf(*one, facts);
        return nothingToDo(called(*one, facts) + " is " + juce::String(last - first + 1) + (last > first ? " bars long, " : " bar long, ") + barsText(first, last) + ".");
    }
    if (fits(s, "how long is (?:song|it|this|whole song)|(?:whats|what is) (?:length of song|song length)|song length|length of song|how many bars(?: (?:is|are|has|does|in) (?:there|it|this|we|song|this song|whole song)(?: have)?)?")) {
        if (facts.musicEndBeat <= 0.0 || facts.secondsForBeat == nullptr)
            return nothingToDo("The song is empty.");
        const int seconds = juce::roundToInt(facts.secondsForBeat(facts.musicEndBeat)), bars = facts.barForBeat(facts.musicEndBeat - 0.001);
        return nothingToDo("The song is " + juce::String(seconds / 60) + ":" + juce::String(seconds % 60).paddedLeft('0', 2) + " long, " + juce::String(bars) + (bars == 1 ? " bar." : " bars."));
    }
    if (fits(s, "(?:whats|what is|what|which) (?:tempo|bpm|speed)(?: (?:is (?:this|it|song)|of song|are we at))?|how fast is (?:it|this|song)|what bpm is it"))
        return nothingToDo("The tempo is " + plainNumber(facts.tempo) + ".");
    const auto playingIn = [&facts](const std::vector<std::size_t>& places) {
        juce::StringArray names;
        for (const auto& track : facts.tracks)
            if (std::any_of(places.begin(), places.end(), [&](std::size_t place) { return place < track.inSections.size() && track.inSections[place].sounds; }))
                names.add(track.name);
        return names;
    };
    if (const auto who = fits(s, "(?:who|what|whats|who is|what is|which (?:tracks|instruments|players)) (?:(?:is|are) )?(?:plays |play |playing )?(?:in|during) (.+)"); who && ! isWholeSong(who[1]))
        if (const auto places = placesFor(who[1], facts); ! places.empty()) {
            const auto names = playingIn(places);
            return nothingToDo(names.isEmpty() ? "Nobody plays in " + theSections(places, facts) + "."
                                               : capital(theSections(places, facts)) + ": " + listOf(names) + ".");
        }
    if (fits(s, "(?:whats|what is) in (?:this )?song|(?:describe|sum up|explain) (?:this )?song|tell me about (?:this )?song|what do (?:we|i) have(?: so far)?|who plays(?: in song)?|(?:list|show|name) (?:all )?(?:tracks|instruments|players)")) {
        if (facts.tracks.empty())
            return nothingToDo("The song is empty. Try \"make me a chill beat\".");
        juce::StringArray names, sections;
        for (const auto& track : facts.tracks)
            names.add(track.name);
        for (const auto& one : facts.sections)
            sections.add(one.name);
        return nothingToDo(listOf(names) + ". " + (sections.isEmpty() ? juce::String() : sections.joinIntoString(", ") + ". ") + plainNumber(facts.tempo) + " BPM"
                           + (facts.keyRoot >= 0 ? ", " + keyName(facts.keyRoot, facts.keyIsMinor) : juce::String()) + ".");
    }

    if (fits(s, "(?:what|which|whats)(?: is)?(?: this| current)? chord(?: (?:is|plays)(?: (?:this|that|it|here|now|playing))?(?: (?:now|here|playing))?)?"))
        for (const auto& chord : facts.chords)
            if (facts.playheadBeat >= chord.startBeat - 0.001 && facts.playheadBeat < chord.startBeat + chord.lengthBeats - 0.001)
                return nothingToDo("The chord at bar " + juce::String(facts.barForBeat(facts.playheadBeat + 0.001)) + " is " + chord.name + ".");

    auto asked = fits(s, "(?:(?:what|which|whats|tell me|show me|name|list)(?: is| are)?) (?:chords?)(?: (?:is|are|do)(?: (?:this|these|those|here|there|it|i|we)(?: (?:have|play|use))?)?)?(?: (?:in|of|for|here|at)(?: (.+))?)?");
    if (! asked)
        asked = fits(s, "(?:what|which|whats)(?: is| are) (?:these |this |those )?chords?(?: (?:in|of|for|here|at)(?: (.+))?)?");
    if (! asked)
        return {};
    if (facts.chords.empty())
        return nothingToDo("There are no chords yet. Write some, such as \"chords Am F C G\".");

    const Section* where = sectionHere(facts);
    std::optional<Section> named;
    if (asked.has(1) && ! isWholeSong(asked[1])) {
        named = meantSection(asked[1], facts);
        if (! named.has_value())
            return {};
        where = &*named;
    }
    auto names = chordsBetween(facts, where != nullptr ? where->startBeat : 0.0, where != nullptr ? where->endBeat : 1.0e9);
    if (names.isEmpty())
        return nothingToDo("There are no chords in the " + where->name + ".");
    constexpr int kMost = 16;
    const bool more = names.size() > kMost;
    names.removeRange(kMost, names.size());
    return nothingToDo((where != nullptr ? called(*where, facts) + ": " : juce::String("The chords: ")) + join(names) + (more ? " and so on" : ""));
}

Request oneChord(const juce::String& typed, const SongFacts& facts)
{
    static const std::regex pattern("(?:please )?(?:change|make|set|turn|switch|put|replace) (?:the |this |that )?"
                                    "(?:(first|second|third|fourth|fifth|sixth|seventh|eighth|last|\\d+(?:st|nd|rd|th)) )?chord"
                                    "(?: (?:here|(?:at|in|on) bar (\\d+)|(?:of|in) (?:the )?(.+?)))?(?: (?:to|into|be|as|with|a|an))* (\\S+(?: (?:major|minor|seven)(?: seven)?)?)",
                                    std::regex::icase);
    std::smatch match;
    const auto text = split(typed.trim().trimCharactersAtEnd(".!")).joinIntoString(" ").toStdString();
    if (! std::regex_match(text, match, pattern))
        return {};
    auto line = ChordLine::read(juce::String(match[4].str()));
    if (! line.has_value() || line->getNumChords() != 1)
        return {};
    const auto wanted = line->bars[0][0];
    const auto order = juce::String(match[1].str()).toLowerCase();
    const int bar = juce::String(match[2].str()).getIntValue();
    const auto place = readable(juce::String(match[3].str()));

    const SongFacts::Chord* chord = nullptr;
    if (bar > 0) {
        const double start = facts.beatForBar(bar), end = facts.beatForBar(bar + 1);
        for (const auto& one : facts.chords)
            if (chord == nullptr && one.startBeat < end - 0.01 && one.startBeat + one.lengthBeats > start + 0.01)
                chord = &one;
        if (chord == nullptr)
            return change("Write " + wanted + " in bar " + juce::String(bar), "Bar " + juce::String(bar) + " is " + wanted + " now.",
                          { { "chord.write", object({ { "chords", wanted }, { "bar", bar } }) } });
    } else {
        // The second one of the section it is about, else of the song.
        const Section* where = sectionHere(facts);
        std::optional<Section> named;
        if (place.isNotEmpty() && ! isWholeSong(place)) {
            named = meantSection(place, facts);
            if (! named.has_value())
                return {};
            where = &*named;
        }
        std::vector<const SongFacts::Chord*> there;
        for (const auto& one : facts.chords)
            if (where == nullptr || (one.startBeat < where->endBeat - 0.01 && one.startBeat + one.lengthBeats > where->startBeat + 0.01))
                there.push_back(&one);
        if (order.isEmpty()) {
            for (const auto* one : there)
                if (facts.playheadBeat >= one->startBeat - 0.001 && facts.playheadBeat < one->startBeat + one->lengthBeats - 0.001)
                    chord = one;
        } else {
            const juce::StringArray names { "first", "second", "third", "fourth", "fifth", "sixth", "seventh", "eighth" };
            const int index = order == "last" ? static_cast<int>(there.size()) - 1 : names.contains(order) ? names.indexOf(order) : order.getIntValue() - 1;
            if (index >= 0 && index < static_cast<int>(there.size()))
                chord = there[static_cast<std::size_t>(index)];
        }
        if (chord == nullptr)
            return {};
    }
    const auto where = " in bar " + juce::String(facts.barForBeat(chord->startBeat + 0.001));
    if (chord->name == wanted)
        return nothingToDo("The chord" + where + " is " + wanted + " already.");
    return change("Change " + chord->name + where + " to " + wanted, wanted + " is" + where + " now.",
                  { { "chord.set", object({ { "chordId", chord->id }, { "name", wanted } }) } });
}

Request chordIdea(const juce::String& typed, const juce::String& s, const SongFacts& facts)
{
    /** Steps above the keynote with what follows the root: "8:maj7" in A minor is Fmaj7. */
    struct Progression {
        const char* mood;
        bool minor;
        const char* steps;
    };
    static const Progression progressions[] {
        { "any", true, "0:m 8: 3: 10:" },
        { "any", false, "0: 7: 9:m 5:" },
        { "any", false, "0: 9:m 5: 7:" },
        { "any", true, "0:m 10: 8: 10:" },
        { "any", false, "0: 5: 9:m 7:" },
        { "any", true, "0:m 5:m 8: 7:" },
        { "happy", false, "0: 5: 7: 5:" },
        { "happy", false, "0: 7: 9:m 5:" },
        { "happy", false, "0: 4:m 5: 7:" },
        { "sad", true, "0:m 8: 3: 10:" },
        { "sad", true, "0:m 5:m 8: 7:" },
        { "sad", true, "0:m 7:m 8: 5:m" },
        { "sad", false, "0: 4:m 9:m 5:m" },
        { "dark", true, "0:m 1: 0:m 10:m" },
        { "dark", true, "0:m 8: 5:m 7:" },
        { "dark", true, "0:m 7:m 8: 7:" },
        { "epic", true, "0:m 8: 3: 10:" },
        { "epic", true, "8: 10: 0:m 3:" },
        { "epic", true, "0:m 10: 8: 10:" },
        { "dreamy", false, "0:maj7 5:maj7 0:maj7 5:maj7" },
        { "dreamy", false, "5:maj7 4:m7 9:m7 0:maj7" },
        { "dreamy", true, "0:m7 8:maj7 3:maj7 10:" },
        { "jazz", false, "2:m7 7:7 0:maj7 9:m7" },
        { "jazz", false, "0:maj7 9:m7 2:m7 7:7" },
        { "jazz", true, "2:m7b5 7:7 0:m7 0:m7" },
        { "jazz", false, "4:m7 9:7 2:m7 7:7" },
        { "soul", false, "5:maj7 4:m7 2:m7 0:maj7" },
        { "soul", true, "0:m7 5:m7 8:maj7 7:7" },
        { "soul", false, "0:maj7 4:7 9:m7 5:maj7" },
        { "lofi", false, "2:m7 7:7 4:m7 9:m7" },
        { "lofi", false, "5:maj7 4:m7 9:m7 7:" },
        { "lofi", true, "0:m7 5:m7 10:7 3:maj7" },
        { "blues", false, "0:7 0:7 0:7 0:7 5:7 5:7 0:7 0:7 7:7 5:7 0:7 7:7" },
        { "rock", false, "0: 10: 5: 0:" },
        { "rock", true, "0:m 10: 8: 10:" },
        { "rock", false, "0: 5: 7: 0:" },
        { "dance", true, "0:m 8: 3: 10:" },
        { "dance", true, "0:m 3: 10: 5:" },
        { "dance", true, "8: 10: 0:m 0:m" },
        { "funk", true, "0:m7 5:7 0:m7 5:7" },
        { "funk", false, "0:7 5:7 0:7 7:7" },
        { "latin", true, "0:m 10: 8: 7:" },
        { "latin", true, "0:m 5:m 7:7 0:m" },
        { "gospel", false, "0: 0:7 5: 5:m" },
        { "gospel", false, "5: 7: 4:m7 9:m7" },
    };
    static const std::map<juce::String, juce::String> moods {
        { "happy", "happy" }, { "cheerful", "happy" }, { "joyful", "happy" }, { "bright", "happy" }, { "uplifting", "happy" }, { "hopeful", "happy" }, { "sunny", "happy" }, { "pop", "any" }, { "catchy", "any" },
        { "simple", "any" }, { "easy", "any" },
        { "sad", "sad" }, { "melancholic", "sad" }, { "emotional", "sad" }, { "melancholy", "sad" }, { "moody", "sad" }, { "lonely", "sad" }, { "bittersweet", "sad" }, { "ballad", "sad" }, { "heartbreak", "sad" },
        { "dark", "dark" }, { "scary", "dark" }, { "mysterious", "dark" }, { "tense", "dark" }, { "metal", "dark" }, { "trap", "dark" }, { "drill", "dark" },
        { "epic", "epic" }, { "cinematic", "epic" }, { "heroic", "epic" }, { "anthem", "epic" }, { "big", "epic" },
        { "dreamy", "dreamy" }, { "ambient", "dreamy" }, { "romantic", "dreamy" }, { "love", "dreamy" }, { "floating", "dreamy" }, { "soft", "dreamy" },
        { "jazz", "jazz" }, { "jazzy", "jazz" }, { "swing", "jazz" }, { "bossa", "jazz" }, { "nova", "jazz" },
        { "soul", "soul" }, { "soulful", "soul" }, { "rnb", "soul" }, { "r&b", "soul" }, { "neo", "soul" }, { "smooth", "soul" },
        { "lofi", "lofi" }, { "lo", "lofi" }, { "fi", "lofi" }, { "chill", "lofi" }, { "mellow", "lofi" }, { "relaxed", "lofi" }, { "hip", "lofi" }, { "hop", "lofi" },
        { "blues", "blues" }, { "bluesy", "blues" }, { "rock", "rock" }, { "punk", "rock" }, { "indie", "rock" }, { "country", "rock" }, { "folk", "any" },
        { "house", "dance" }, { "dance", "dance" }, { "techno", "dance" }, { "edm", "dance" }, { "disco", "dance" }, { "trance", "dance" }, { "electronic", "dance" },
        { "funk", "funk" }, { "funky", "funk" }, { "latin", "latin" }, { "spanish", "latin" }, { "flamenco", "latin" }, { "salsa", "latin" }, { "turkish", "latin" }, { "gospel", "gospel" },
    };

    // "12 bar blues" is a progression by its name.
    const auto said = replaceAll(s, "^((?:.* )?)(?:12|twelve) bar blues", "$1blues chords");
    if (! fits(said, "(?:.* )?(?:chords|progressions?|chord ideas?)(?: .*)?"))
        return {};

    // Where, if someone says: "in the chorus". A key is said with the same word.
    auto words = said;
    std::optional<Section> named;
    if (const auto place = fits(said, "(.+) (?:in|for|to|at|over) (.+)"))
        if ((named = meantSection(place[2], facts)).has_value())
            words = place[1];
    const auto key = keyIn(typed);
    const auto keynote = key.has_value() ? std::optional<int>(key->first) : keynoteIn(typed);

    juce::String mood = "any";
    for (const auto& word : split(words)) {
        if (const auto found = moods.find(word); found != moods.end()) {
            if (mood == "any")
                mood = found->second;
        } else if (! juce::StringArray { "write", "add", "give", "make", "suggest", "new", "other", "different", "another", "change", "try", "use", "put", "need", "me", "us", "chord", "chords",
                                         "progression", "progressions", "for", "song", "songs", "with", "in", "of", "like", "something", "that", "which", "sounds", "sound", "feels", "feel", "is", "are", "very", "really",
                                         "nice", "good", "more", "bit", "idea", "ideas", "set", "few", "to", "feeling", "vibe", "mood", "play", "it", "track", "tune", "key", "here", "them", "these", "those", "1" }.contains(word)
                   && ! (keynote.has_value() && fits(word, "[a-g](?:#|b)?|sharp|flat|major|minor|maj|min|[a-g]#?(?:major|minor)"))) {
            return {};
        }
    }

    // "The chords are good" asks for nothing.
    if (mood == "any" && ! keynote.has_value() && fits(words, ".*\\b(?:is|are|sounds?|feels?)\\b.*"))
        return {};

    const bool minorOnly = key.has_value() && key->second, majorOnly = key.has_value() && ! key->second;
    const auto spelled = [&](const Progression& one) {
        // The song's key, or the one with the same notes that this needs.
        int root = one.minor ? 9 : 0;
        if (keynote.has_value())
            root = *keynote;
        else if (facts.keyRoot >= 0)
            root = wrapped(facts.keyRoot + (facts.keyIsMinor == one.minor ? 0 : one.minor ? 9 : 3));
        juce::StringArray names;
        for (const auto& step : split(one.steps))
            names.add(pitchNameInKey(wrapped(root + step.upToFirstOccurrenceOf(":", false, false).getIntValue()), majorKeynoteOf(root, one.minor))
                      + step.fromFirstOccurrenceOf(":", false, false));
        return names;
    };
    std::vector<juce::StringArray> ideas;
    for (const auto* wanted : { mood.toRawUTF8(), "any" }) {
        for (const auto& one : progressions)
            if (juce::String(one.mood) == wanted && ! (one.minor ? majorOnly : minorOnly))
                ideas.push_back(spelled(one));
        if (! ideas.empty())
            break;
    }
    if (ideas.empty())
        return {};

    const Section* where = named.has_value() ? &*named : sectionHere(facts);
    const bool inCycle = ! named.has_value() && facts.cycleOn && facts.playheadBeat >= facts.cycleStartBeat - 0.001 && facts.playheadBeat < facts.cycleEndBeat;
    int bar = facts.barForBeat(facts.playheadBeat + 0.001), bars = 0;
    if (inCycle) {
        bar = facts.barForBeat(facts.cycleStartBeat + 0.001);
        bars = facts.barForBeat(facts.cycleEndBeat - 0.01) - bar + 1;
    } else if (where != nullptr) {
        const auto [first, last] = barsOf(*where, facts);
        bar = first;
        bars = last - first + 1;
    }

    // Asked again, the one after what is there.
    const auto there = chordsBetween(facts, facts.beatForBar(bar), facts.beatForBar(bar + juce::jmax(bars, 1)) + 64.0);
    std::size_t next = 0;
    for (std::size_t i = 0; i < ideas.size(); ++i) {
        auto same = there;
        same.removeRange(ideas[i].size(), same.size());
        if (same == ideas[i])
            next = (i + 1) % ideas.size();
    }
    const auto text = join(ideas[next]);
    const int lastBar = bar + juce::jmax(bars, ideas[next].size()) - 1;
    auto args = object({ { "chords", text }, { "bar", bar } });
    if (bars > 0)
        setProp(args, "bars", bars);
    const auto place = barsText(bar, lastBar);
    return change("Write " + text + " in " + place, capital(place) + " are " + text + " now. Ask again for others.", { { "chord.write", args } });
}

Request otherKey(const juce::String& typed, const juce::String& s, const SongFacts& facts)
{
    const Finder finder(facts);
    // Regions move. Takes stay as they were played, and Magenta's parts can be written again.
    std::vector<Track> stay;
    bool playersStay = false;
    for (const auto& track : facts.tracks)
        if (track.hasTakes && ! track.plays.contains("Drums") && ! track.plays.contains("Percussion")) {
            if (track.player)
                playersStay = true;
            else
                stay.push_back(track);
        }
    const auto rest = (stay.empty() ? juce::String() : " The takes of " + listOf(namesOf(stay)) + " stay as you played them.")
                      + (playersStay ? " Magenta's parts can be updated now." : "");
    auto wanted = keyIn(typed);
    // "Put it in G" keeps major or minor.
    const bool keynoteOnly = ! wanted.has_value() && fits(s, "(?:put|play|do|sing|move|transpose|bring|take|change) (?:it|song|this|everything) in(?:to)? (?:key of )?[a-g](?:#|b| sharp| flat)?");
    if (keynoteOnly)
        if (const auto root = keynoteIn(typed.replace(" into ", " in ", true)))
            wanted = std::pair<int, bool> { *root, facts.keyRoot >= 0 && facts.keyIsMinor };
    if (wanted.has_value()
        && (keynoteOnly || (fits(s, "(?:(?:change|set|move|transpose|put|switch|bring|take|play|make|shift) )?(?:whole )?(?:it |song |everything )?(?:into |in |to )?(?:(?:song )?key(?: of song)?(?: (?:is|to|of|into|in|should be))* )?"
                   "(?:to |in |into )?(?:[a-g](?:#|b)? ?)?(?:(?:sharp|flat) )?(?:major|minor|maj|min)")
        && (s.contains("key") || fits(s, "(?:move|transpose|put|play|shift|bring|take|song (?:in|to|into)) .+"))))) {
        const auto name = keyName(wanted->first, wanted->second);
        if (facts.keyRoot < 0)
            return nothingToDo("There are no chords yet to move to " + name + ". Try \"chords in " + name + "\".");
        const int to = majorKeynoteOf(wanted->first, wanted->second), from = majorKeynoteOf(facts.keyRoot, facts.keyIsMinor);
        int by = wrapped(to - from);
        if (by > 6)
            by -= 12;
        if (by == 0)
            return nothingToDo("The song is in " + keyName(facts.keyRoot, facts.keyIsMinor) + " already"
                               + (wanted->first == facts.keyRoot ? "." : ", which has the same notes as " + name + "."));
        return change("Move the song to " + name, "The song is in " + name + " now." + rest, { { "song.transpose", object({ { "semitones", by } }) } });
    }

    // How far, and which way.
    static const juce::String far = "(?:(?:(\\d+) )?(semitones?|half steps?|half tones?|whole steps?|whole tones?|tones?|steps?|keys?|octaves?)|(\\d+))";
    juce::String who, way, number, unit;
    if (const auto a = fits(s, "(?:transpose|pitch|shift|move|take|bring|put|play|turn) (?:(.+?) )??(up|down)(?: by)? " + far)) {
        if (a.has(4) || fits(s, "(?:transpose|pitch) .+")) { // "turn the bass up 3" is about its volume
            who = a[1];
            way = a[2];
            number = a[3] + a[5];
            unit = a[4];
        }
    } else if (const auto b = fits(s, "(raise|lower|transpose|pitch up|pitch down|drop|lift|bump up|bump down) (?:(.+?) )??(?:by )?" + far)) {
        if (b.has(4) || b[1] == "transpose") {
            who = b[2];
            way = b[1] == "lower" || b[1] == "drop" || b[1].endsWith("down") ? "down" : "up";
            number = b[3] + b[5];
            unit = b[4];
        }
    } else if (const auto c = fits(s, "(?:make |play |put |sing |move )?(?:(.+?) )??" + far + " (higher|lower|up|down)")) {
        if (c.has(3)) {
            who = c[1];
            way = c[5] == "higher" || c[5] == "up" ? "up" : "down";
            number = c[2] + c[4];
            unit = c[3];
        }
    } else if (const auto hard = fits(s, "(?:(?:it|this|song|key|melody|its|that)(?: is)? )?too (high|low)(?: for (?:me|us|my voice|singer))?(?: to sing)?")) {
        way = hard[1] == "high" ? "down" : "up";
        number = "2";
        unit = "semitones";
    } else if (const auto d = fits(s, "(up|down) " + far)) {
        if (d.has(3)) {
            way = d[1];
            number = d[2] + d[4];
            unit = d[3];
        }
    }
    if (way.isEmpty())
        return {};
    const int each = unit.startsWith("octave") ? 12 : unit.startsWith("whole") || unit.startsWith("tone") ? 2 : 1;
    const int semitones = (number.isEmpty() ? 1 : number.getIntValue()) * each * (way == "up" ? 1 : -1);
    if (semitones == 0 || std::abs(semitones) > 24)
        return {};
    const int size = std::abs(semitones);
    const auto text = size % 12 == 0 ? (size == 12 ? juce::String("an octave") : juce::String(size / 12) + " octaves")
                                     : juce::String(size) + (size == 1 ? " semitone" : " semitones");
    const juce::String higher = way == "up" ? " higher" : " lower";

    // Drums have no key, so "it" is the song then.
    if (who == "it" || who == "this")
        if (const auto it = finder.tracksFor(who); it.empty() || it[0].plays.contains("Drums") || it[0].plays.contains("Percussion"))
            who.clear();

    if (who.isEmpty() || isWholeSong(who) || who == "key" || who == "key of song") {
        const bool named = facts.keyRoot >= 0 && size % 12 != 0;
        const auto name = named ? keyName(facts.keyRoot + semitones, facts.keyIsMinor) : juce::String();
        return change("Move the song " + way + " " + text + (named ? ", to " + name : juce::String()),
                      "The song is " + text + higher + " now" + (named ? ", in " + name : juce::String()) + "." + rest,
                      { { "song.transpose", object({ { "semitones", semitones } }) } });
    }
    const auto tracks = finder.tracksFor(who);
    if (tracks.empty())
        return {};
    std::vector<PlainRequest::Step> steps;
    for (const auto& track : tracks)
        steps.push_back({ "song.transpose", object({ { "semitones", semitones }, { "trackId", track.id } }) });
    const auto names = listOf(namesOf(tracks));
    return change("Move " + names + " " + way + " " + text, names + areOrIs(tracks) + text + higher + " now.", std::move(steps));
}

//==============================================================================
/** Room for more, or less of it: whole bars on every track. */
Request moreOrFewerBars(const juce::String& s, const SongFacts& facts)
{
    const auto count = [](int bars) { return juce::String(bars) + (bars == 1 ? " bar" : " bars"); };
    const auto lengthOf = [&facts](const Section& section) {
        const auto [first, last] = barsOf(section, facts);
        return last - first + 1;
    };
    const auto insertAt = [&](int bar, int bars) -> Request {
        if (bar < 1 || bar > 9999 || bars < 1 || bars > 256)
            return {};
        return change("Insert " + juce::String(bars) + (bars == 1 ? " empty bar" : " empty bars") + " at bar " + juce::String(bar),
                      count(bars) + (bars == 1 ? " is" : " are") + " empty from bar " + juce::String(bar) + ". What was there moved later.",
                      { { "bars.insert", object({ { "atBar", bar }, { "bars", bars } }) } });
    };
    const auto longer = [&](const Section& section, int bars) -> Request {
        if (bars < 1 || bars > 256)
            return {};
        const auto now = lengthOf(section) + bars;
        return change("Make " + called(section, facts) + " " + count(bars) + " longer",
                      section.name + " is " + count(now) + " long now. The new " + (bars == 1 ? "bar is" : "bars are") + " empty.",
                      { { "bars.insert", object({ { "atBar", barsOf(section, facts).second + 1 }, { "bars", bars }, { "markerId", section.id } }) } });
    };
    const auto cut = [&](int first, int last, const juce::String& says, const juce::String& done) -> Request {
        if (first < 1 || last < first || last > 9999)
            return {};
        auto request = change(says, done, { { "bars.delete", object({ { "fromBar", first }, { "toBar", last } }) } });
        request.asksFirst = true;
        return request;
    };
    const auto shorter = [&](const Section& section, int bars) -> Request {
        const auto [first, last] = barsOf(section, facts);
        const int now = last - first + 1 - bars;
        if (bars < 1)
            return {};
        if (now < 1)
            return nothingToDo(section.name + " has only " + count(last - first + 1) + ".");
        return cut(last - bars + 1, last, "Make " + called(section, facts) + " " + count(bars) + " shorter", section.name + " is " + count(now) + " long now.");
    };

    // New bars.
    if (const auto more = fits(s, "(?:add|insert|put|make room for|leave|make) (?:(\\d+) )?(?:more |empty |new |extra )*bars? "
                                  "(?:(?:(at|before|from|after|in front of) )?bar (\\d+)|(here)|(?:right )?(before|after|to|in|into|at end of) (.+))")) {
        const int bars = more.has(1) ? more[1].getIntValue() : 1;
        if (more.has(3))
            return insertAt(more[3].getIntValue() + (more[2] == "after" ? 1 : 0), bars);
        if (more.has(4))
            return insertAt(facts.barForBeat(facts.playheadBeat + 0.001), bars);
        const auto section = meantSection(more[6], facts);
        if (! section.has_value())
            return {};
        if (more[5] == "before")
            return insertAt(barsOf(*section, facts).first, bars);
        if (more[5] == "after")
            return insertAt(barsOf(*section, facts).second + 1, bars);
        return longer(*section, bars);
    }

    // How long a section is.
    if (const auto by = fits(s, "(?:make |let |have )?(.+?) (?:be )?(?:by )?(\\d+) bars? (longer|shorter)")) {
        const auto section = meantSection(by[1], facts);
        return ! section.has_value() ? Request() : by[3] == "longer" ? longer(*section, by[2].getIntValue()) : shorter(*section, by[2].getIntValue());
    }
    if (const auto by = fits(s, "(extend|lengthen|shorten|trim) (.+?) by (\\d+) bars?")) {
        const auto section = meantSection(by[2], facts);
        return ! section.has_value() ? Request() : by[1] == "extend" || by[1] == "lengthen" ? longer(*section, by[3].getIntValue()) : shorter(*section, by[3].getIntValue());
    }
    if (const auto to = fits(s, "(?:(?:make|set|let|have|extend|shorten|trim|cut) )?(.+?) (?:should be |be |to |is )?(\\d+) bars?(?: long)?");
        to && (s.endsWith(" long") || fits(s, "(?:make|set|let|have|extend|shorten|trim|cut) .+|.+ should be .+"))) {
        const auto section = meantSection(to[1], facts);
        const int wanted = to[2].getIntValue();
        if (! section.has_value() || wanted < 1 || wanted > 256)
            return {};
        const int now = lengthOf(*section);
        return wanted == now ? Request(nothingToDo(section->name + " is " + count(now) + " long already."))
               : wanted > now ? longer(*section, wanted - now)
                              : shorter(*section, now - wanted);
    }
    auto half = fits(s, "(?:(?:make|let|have) )?(.+?) (?:be )?(?:(?:bit|little|lot|much) )?(?:shorter|half as long|half length|half size)");
    if (! half)
        half = fits(s, "(?:cut|split|shorten|trim) (.+?)(?: in half| to half| by half)?");
    const auto anyPart = [&facts](bool last) { return facts.sections.empty() ? juce::String() : (last ? facts.sections.back() : facts.sections.front()).name.toLowerCase(); };
    if (half && s.contains("short") && (isWholeSong(half[1]) || half[1] == "it"))
        return nothingKnown("Which part? Try \"" + (facts.sections.empty() ? juce::String("delete bars 5 to 8") : "make the " + anyPart(true) + " shorter") + "\" or \"end the song after bar 32\".");
    if (half && (s.contains("half") || s.contains("short")))
        if (const auto section = meantSection(half[1], facts)) {
            const int now = lengthOf(*section);
            return now < 2 ? Request(nothingToDo(section->name + " is only one bar long.")) : shorter(*section, now / 2);
        }
    auto twice = fits(s, "(?:(?:make|let|have) )?(.+?) (?:be )?(?:(?:bit|little|lot|much) )?(?:longer|twice as long|2 times as long|double length)");
    if (! twice)
        twice = fits(s, "(?:extend|lengthen) (.+)");
    if (twice && s.contains("longer") && (isWholeSong(twice[1]) || twice[1] == "it"))
        return nothingKnown("Which part? Try " + (facts.sections.empty() ? juce::String("\"copy bars 1 to 4 to the end\"") : "\"play the " + anyPart(true) + " twice\" or \"copy the " + anyPart(false) + " to the end\"") + ".");
    if (twice)
        if (const auto section = meantSection(twice[1], facts))
            return change("Play " + called(*section, facts) + " twice", section->name + " is twice as long now, with its music repeated.",
                          { { "section.double", object({ { "markerId", section->id } }) } });

    // Fewer bars.
    constexpr const char* kCut = "(?:delete|remove|cut|cut out|take out|erase|get rid of|drop)";
    if (const auto range = fits(s, juce::String(kCut) + " bars? (\\d+)(?: (?:to|through|until|and) (?:bar )?(\\d+))?")) {
        const int first = range[1].getIntValue(), last = range.has(2) ? range[2].getIntValue() : first;
        const auto which = barsText(first, last);
        return cut(first, last, "Delete " + which, capital(which) + (last > first ? " are" : " is") + " gone. What came after moved up.");
    }
    const int endBar = facts.barForBeat(juce::jmax(facts.musicEndBeat, facts.sections.empty() ? 0.0 : facts.sections.back().endBeat) - 0.01);
    if (const auto edge = fits(s, juce::String(kCut) + " (first|last) (?:(\\d+) )?bars?(?: (?:of|from|in) (.+))?")) {
        const int bars = edge.has(2) ? edge[2].getIntValue() : 1;
        std::pair<int, int> whole { 1, endBar };
        juce::String of;
        if (edge.has(3) && ! isWholeSong(edge[3])) {
            const auto section = meantSection(edge[3], facts);
            if (! section.has_value())
                return {};
            whole = barsOf(*section, facts);
            of = " of " + called(*section, facts);
        }
        if (bars < 1 || bars >= whole.second - whole.first + 1)
            return {};
        const int first = edge[1] == "first" ? whole.first : whole.second - bars + 1;
        const auto which = barsText(first, first + bars - 1);
        return cut(first, first + bars - 1, "Delete " + which + of.replace(" of ", ", in "), capital(which) + (bars > 1 ? " are" : " is") + " gone" + (edge[1] == "first" || of.isNotEmpty() ? ". What came after moved up." : "."));
    }

    // Where the song ends.
    int from = 0;
    if (const auto here = fits(s, "(?:end|stop|finish|cut|cut off) song (?:here|at playhead)|" + juce::String(kCut) + " everything (?:after this|after here|from here|after playhead|from here on)|song ends here"))
        from = facts.barForBeat(facts.playheadBeat - 0.001) + (facts.playheadBeat < 0.001 ? 0 : 1);
    else if (const auto at = fits(s, "(?:end|stop|finish|cut|cut off) song (after|at) (.+)|" + juce::String(kCut) + " everything (after|from) (.+)")) {
        const auto place = at[2] + at[4];
        const bool after = (at[1] + at[3]) == "after";
        if (const auto bar = fits(place, "bar (\\d+)(?: on)?"))
            from = bar[1].getIntValue() + (after ? 1 : 0);
        else if (const auto section = meantSection(place, facts, false))
            from = after ? barsOf(*section, facts).second + 1 : barsOf(*section, facts).first;
    } else {
        return {};
    }
    if (from <= 1)
        return {};
    if (from > endBar)
        return nothingToDo("Nothing plays from bar " + juce::String(from) + " on.");
    return cut(from, endBar, "Delete " + barsText(from, endBar) + ", so the song ends after bar " + juce::String(from - 1), "The song ends after bar " + juce::String(from - 1) + " now.");
}

//==============================================================================
Request section(const juce::String& s, const SongFacts& facts)
{
    // A new part of the song goes where such a part belongs. Music at the playhead without a section
    // of its own is the exception: then the words name it.
    if (const auto added = fits(s, "(?:(?:add|put|insert|make|create|new|write)|(?=another|1 more))(?: ?(new|another|1 more|second|third))?(?: (\\d+) bars?)?(?: (new|empty))? "
                                   "(intro|verse|pre chorus|prechorus|chorus|hook|bridge|break|breakdown|build|build up|drop|solo|interlude|outro|ending)(?: (\\d+))?(?: section)?");
        added && ! facts.sections.empty() && (sectionHere(facts) != nullptr || facts.hasMusic == nullptr || ! facts.hasMusic(facts.playheadBeat, facts.playheadBeat + facts.beatsPerBar))) {
        const auto name = capital(added[4]) + (added.has(5) ? " " + added[5] : juce::String());
        for (auto old = facts.sections.rbegin(); old != facts.sections.rend(); ++old)
            if (nameWords(old->name) == nameWords(name) || (! added.has(5) && containsAll(nameWords(old->name), nameWords(added[4]))))
                return change("Copy " + called(*old, facts) + " to the end", old->name + " is at the end as well now.",
                              { { "section.copy", object({ { "markerId", old->id }, { "beforeMarkerId", 0 } }) } });
        const bool first = added[4] == "intro";
        const int bars = added.has(2) ? added[2].getIntValue() : first || juce::StringArray { "outro", "ending", "break", "build", "build up", "pre chorus", "prechorus" }.contains(added[4]) ? 4 : 8;
        if (bars < 1 || bars > 64)
            return {};
        const auto length = juce::String(bars) + (bars == 1 ? " bar" : " bars");
        return change("Make room for " + name + ", " + length + ", at the " + (first ? "start" : "end"), name + " is there, " + length.replace(" ", " empty ") + ".",
                      { { "section.insert", object({ { "beforeMarkerId", first ? facts.sections.front().id : 0 }, { "lengthBeats", bars * facts.beatsPerBar } }) },
                        { "marker.rename", object({ { "markerId", "$new" }, { "name", name } }) } });
    }

    auto caught = fits(s, "(?:this is|call this|name this|mark this as|mark this|start|begin|add|new)(?: new)? "
                                "(intro|verse|pre chorus|prechorus|chorus|hook|bridge|break|breakdown|build|build up|drop|solo|interlude|outro|ending)"
                                "(?: (\\d+))?(?: here)?(?: (?:at|from|in) bar (\\d+))?");
    if (! caught)
        caught = fits(s, "(intro|verse|pre chorus|prechorus|chorus|hook|bridge|break|breakdown|build|build up|drop|solo|interlude|outro|ending)"
                         "(?: (\\d+))? (?:starts|begins|goes)(?: here)?(?: (?:at|from|in) bar (\\d+))?");
    if (! caught)
        caught = fits(s, "(intro|verse|pre chorus|prechorus|chorus|hook|bridge|break|breakdown|build|build up|drop|solo|interlude|outro|ending)"
                         "(?: (\\d+))? (?:at|from) bar (\\d+)");
    std::optional<Section> after;
    if (! caught) {
        caught = fits(s, "(?:put|add|start|insert|make)(?: new)? "
                         "(intro|verse|pre chorus|prechorus|chorus|hook|bridge|break|breakdown|build|build up|drop|solo|interlude|outro|ending)"
                         "(?: (\\d+))? (?:right )?after (.+)");
        if (! caught)
            return {};
        after = Finder(facts).sectionFor(caught[3]);
        // A section already there would have to move, and that is more than starting one.
        if (! after.has_value()
            || std::any_of(facts.sections.begin(), facts.sections.end(),
                           [&](const Section& other) { return std::abs(other.startBeat - after->endBeat) < 0.001; }))
            return {};
    }
    const int bar = after.has_value() ? facts.barForBeat(after->endBeat)
                    : caught.has(3)   ? caught[3].getIntValue()
                                      : facts.barForBeat(facts.playheadBeat);
    if (bar < 1)
        return {};
    const auto name = capital(caught[1]) + (caught.has(2) ? " " + caught[2] : juce::String());
    return change("Start the section \"" + name + "\" at bar " + juce::String(bar), name + " starts at bar " + juce::String(bar) + ".",
                  { { "marker.add", object({ { "name", name }, { "kind", "section" }, { "bar", bar } }) } });
}

/** Who plays where, and how much: "no drums in the intro", "only the keys in the verse", "bring the
    bass in at the chorus", "make the chorus bigger", "drums calmer in the verses". */
Request whoPlays(const juce::String& typed, const juce::String& readableWords, const SongFacts& facts)
{
    if (facts.sections.empty())
        return {};
    // "just" at the start is a filler everywhere else.
    const auto s = typed.trim().startsWithIgnoreCase("just ") ? "only " + readableWords : readableWords;
    const Finder finder(facts);
    const auto listed = [&facts](const std::vector<std::size_t>& places) { return sectionNames(places, facts); };
    const auto the = [&facts](const std::vector<std::size_t>& places) { return theSections(places, facts); };
    const auto at = [](const Track& track, std::size_t place) {
        return place < track.inSections.size() ? track.inSections[place] : Track::InSection {};
    };
    const auto step = [&facts](const Track& track, std::size_t place, bool rests) {
        return PlainRequest::Step { "track.rest", object({ { "trackId", track.id }, { "markerId", facts.sections[place].id }, { "rests", rests } }) };
    };
    const auto isEveryone = [](const juce::String& who) {
        return juce::StringArray { "everyone", "everybody", "everything", "all", "band", "whole band", "full band", "all of them", "players",
                                   "all players", "every player", "all instruments" }.contains(who);
    };
    // Magenta writes for a player that has nothing there yet.
    const auto playThere = [&](const Track& track, std::size_t place, std::vector<PlainRequest::Step>& steps, bool& writes) {
        const auto now = at(track, place);
        if (now.rests || (now.hasMusic && ! now.sounds))
            steps.push_back(step(track, place, false));
        if (facts.magentaWrites && track.player && ! track.live && ! now.hasMusic) {
            steps.push_back({ "live.write", object({ { "trackId", track.id }, { "section", static_cast<int>(place) + 1 } }) });
            writes = true;
        }
    };
    const auto withMagenta = [](PlainRequest request, bool writes) {
        request.usesMagenta = writes;
        return Request(std::move(request));
    };

    // Bigger or calmer.
    static const juce::String more = "bigger|fuller|busier|stronger|heavier|wilder|harder|hit harder|hits harder|more energetic|more intense|more powerful|more driving|more exciting|more epic";
    static const juce::String less = "calmer|simpler|smaller|softer|sparser|lighter|gentler|emptier|less busy|less energetic|less intense|more relaxed|more intimate|more minimal|more open|more laid back";
    static const auto level = "(?:much |bit |little |lot |even |slightly )?(" + more + "|" + less + ")";
    static const auto levelIn = "(?:make |let |have )?(.+?) (?:play |plays |feel |sound |be |get )?" + level + " (?:in|during|for) (.+)";
    static const auto levelOf = "(?:make |let |have )(.+?) (?:feel |sound |be |get )?" + level;
    juce::String who, where, way;
    if (const auto stripped = fits(s, "strip (?:back |down )?(.+?)(?: (?:back|down))?"); stripped && ! stripped[1].startsWith("back") && ! stripped[1].startsWith("down")) {
        way = "calmer";
        where = juce::StringArray { "it", "this", "things", "everything" }.contains(stripped[1]) ? juce::String("this section") : stripped[1];
    } else if (const auto a = fits(s, levelIn.toRawUTF8())) {
        who = a[1];
        way = a[2];
        where = a[3];
    } else if (const auto b = fits(s, levelOf.toRawUTF8())) {
        where = b[1];
        way = b[2];
    } else if (const auto c = fits(s, "(?:add |put |give )?(?:bit |little |lot )?(more|less) energy (?:in|into|to|for|during) (.+)")) {
        way = c[1] == "more" ? "bigger" : "calmer";
        where = c[2];
    } else if (const auto d = fits(s, "(?:give|add) (.+?) (?:bit |little |lot )?(more|less) energy")) {
        way = d[2] == "more" ? "bigger" : "calmer";
        where = d[1];
    }
    static const auto wayFirst = level + " (.+?) (?:in|during|for) (.+)";
    if (const auto e = way.isEmpty() ? fits(s, wayFirst.toRawUTF8()) : Caught()) {
        way = e[1];
        who = e[2];
        where = e[3];
    }
    if (way.isNotEmpty()) {
        const auto places = placesFor(where, facts);
        const auto tracks = who.isEmpty() || isEveryone(who) ? facts.tracks : finder.tracksFor(who);
        const bool up = juce::StringArray::fromTokens(more, "|", {}).contains(way);
        std::vector<PlainRequest::Step> steps;
        std::set<juce::String> changed;
        bool written = false, anyone = false;
        for (const auto& track : tracks) {
            if (! track.player) {
                if (who.isNotEmpty() && ! isEveryone(who))
                    return {}; // a recording has no energy to set
                continue;
            }
            for (const auto place : places) {
                const auto now = at(track, place);
                const int wanted = juce::jlimit(0, 2, now.energy + (up ? 1 : -1));
                anyone = anyone || ! now.rests;
                if (now.rests || wanted == now.energy)
                    continue;
                static const char* const words[] { "low", "med", "high" };
                steps.push_back({ "live.sectionStyle", object({ { "trackId", track.id }, { "section", static_cast<int>(place) + 1 }, { "energy", words[wanted] } }) });
                changed.insert(track.id);
                written = written || (now.hasMusic && ! track.live);
            }
        }
        const bool everyone = who.isEmpty() || isEveryone(who);
        const auto players = everyone ? juce::String("The players") : listOf(namesOf(tracks));
        const bool many = everyone || several(tracks);
        if (steps.empty()) {
            if (! anyone)
                return {};
            // What would make it bigger or calmer still: one more player there, or one less.
            juce::String hint;
            juce::StringArray playing;
            for (const auto& track : facts.tracks)
                if (std::any_of(places.begin(), places.end(), [&](std::size_t place) { return at(track, place).sounds; }))
                    playing.add(track.name);
            if (up)
                hint = juce::String("add ") + (playing.joinIntoString(" ").containsIgnoreCase("clap") ? "a tambourine" : "claps") + " in " + the(places);
            else if (playing.size() > 1)
                hint = "no " + playing[playing.size() - 1] + " in " + the(places);
            return nothingToDo(players + (many ? " are" : " is") + " as " + (up ? "full" : "calm") + " as " + (many ? "they get" : "it gets")
                               + " in " + the(places) + " already." + (hint.isNotEmpty() ? " Try \"" + hint + "\"." : juce::String()));
        }
        const auto how = juce::String(up ? "fuller" : "calmer");
        return change(everyone ? "Make " + listed(places) + (up ? " bigger" : " calmer") : "Let " + players + " play " + how + " in " + listed(places),
                      players + (many ? " play " : " plays ") + how + " in " + the(places) + " now."
                          + (written ? juce::String(" Press Update to hear it in what is already written.") : juce::String()),
                      std::move(steps));
    }

    // Who comes in where: silent in every section before.
    auto enter = fits(s, "(?:bring|let|have) (.+?) (?:come )?in (?:at|on|from|with|in) (.+)");
    if (! enter)
        enter = fits(s, "bring in (.+?) (?:at|on|from|with|in) (.+)");
    if (! enter)
        enter = fits(s, "(?:let |have |make )?(.+?) (?:come in|comes in|enter|enters|join|joins|start|starts|begin|begins)(?: playing)? (?:at|on|from|with|in) (.+)");
    if (! enter)
        enter = fits(s, "(?:no|without|keep out|leave out|wait with) (.+?) (?:until|before|till) (.+)");
    if (enter && ! s.contains(" back ")) {
        const auto tracks = finder.tracksFor(enter[1]);
        const auto section = meantSection(enter[2], facts, false);
        if (tracks.empty() || ! section.has_value())
            return {};
        const auto place = static_cast<std::size_t>(std::find_if(facts.sections.begin(), facts.sections.end(),
                                                                 [&](const Section& other) { return other.id == section->id; }) - facts.sections.begin());
        std::vector<PlainRequest::Step> steps;
        bool writes = false;
        for (const auto& track : tracks) {
            for (std::size_t before = 0; before < place; ++before)
                if (const auto now = at(track, before); now.sounds || (track.player && ! now.rests))
                    steps.push_back(step(track, before, true));
            playThere(track, place, steps, writes);
        }
        const auto names = listOf(namesOf(tracks));
        const std::vector<std::size_t> there { place };
        if (steps.empty())
            return nothingToDo(names + (several(tracks) ? " come" : " comes") + " in at " + the(there) + " already.");
        return withMagenta(change("Bring " + names + " in at " + listed(there), names + (several(tracks) ? " come" : " comes") + " in at " + the(there) + " now.",
                                  std::move(steps)), writes);
    }

    // Only these.
    auto only = fits(s, "(?:play )?(?:only|just|nothing but) (.+?) (?:play |plays )?(?:in|during|for|at) (.+)");
    if (only) {
        who = only[1];
        where = only[2];
    } else if ((only = fits(s, "(.+?) (?:only|alone) (?:in|during|for|at) (.+)"))) {
        who = only[1];
        where = only[2];
    } else if ((only = fits(s, "(?:make |play |do )?(.+?) (?:with )?(?:only|just|nothing but) (.+)"))) {
        where = only[1];
        who = only[2];
    } else if ((only = fits(s, "(?:start|begin|open) with (?:only |just )?(.+?)(?: alone| only)?"))) {
        where = "start";
        who = only[1];
    }
    if (only) {
        const auto tracks = finder.tracksFor(who);
        const auto places = placesFor(where, facts);
        if (tracks.empty() || places.empty())
            return {};
        std::vector<PlainRequest::Step> steps;
        bool writes = false;
        for (const auto& track : facts.tracks) {
            const bool plays = std::any_of(tracks.begin(), tracks.end(), [&](const Track& other) { return other.id == track.id; });
            for (const auto place : places) {
                if (plays)
                    playThere(track, place, steps, writes);
                else if (const auto now = at(track, place); now.sounds || (track.player && ! now.rests))
                    steps.push_back(step(track, place, true));
            }
        }
        const auto names = listOf(namesOf(tracks));
        if (steps.empty())
            return nothingToDo("Only " + names + (several(tracks) ? " play in " : " plays in ") + the(places) + " already.");
        return withMagenta(change("Play only " + names + " in " + listed(places), "Only " + names + (several(tracks) ? " play in " : " plays in ") + the(places) + " now.",
                                  std::move(steps)), writes);
    }

    // Out.
    auto out = fits(s, "(?:no|mute|silence|cut|drop|skip|remove|lose|leave out|take out|without) (.+?) (?:in|during|for|from|of) (.+)");
    if (! out)
        out = fits(s, "(?:take|leave|keep|cut|drop|pull) (.+?) out (?:of|in|during|for|from) (.+)");
    if (! out)
        out = fits(s, "(?:let |have |make )?(.+?) (?:rest|rests|pause|pauses|silent|out|off|be silent|is silent|are silent|stay silent|stays silent|stay out|stays out|"
                      "drop out|drops out|lay out|lays out|sit out|sits out|should not play|shouldnt play|do not play|dont play|does not play|doesnt play|"
                      "should be silent|should rest) (?:in |during |for |of )?(.+)");
    if (out) {
        who = out[1];
        where = out[2];
    } else if ((out = fits(s, "(?:make |play |do )?(.+?) (?:without|with no|has no|should have no) (.+)"))) {
        where = out[1];
        who = out[2];
    }
    if (out) {
        const auto tracks = finder.tracksFor(who);
        const auto places = placesFor(where, facts);
        std::vector<PlainRequest::Step> steps;
        for (const auto& track : tracks)
            for (const auto place : places)
                if (const auto now = at(track, place); now.sounds || (track.player && ! now.rests))
                    steps.push_back(step(track, place, true));
        const auto names = listOf(namesOf(tracks));
        if (steps.empty())
            return tracks.empty() || places.empty() ? Request()
                                                    : Request(nothingToDo(names + (several(tracks) ? " are" : " is") + " silent in " + the(places) + " already."));
        return change("Leave " + names + " out of " + listed(places), names + (several(tracks) ? " are" : " is") + " silent in " + the(places) + " now.",
                      std::move(steps));
    }

    // Back in.
    auto back = fits(s, "(?:bring|put|get|let|have) (.+?) (?:play |come )?back (?:in|into|for|to|during) (.+)");
    if (! back)
        back = fits(s, "(?:bring back|unmute) (.+?) (?:in|into|for|to|during) (.+)");
    if (! back)
        back = fits(s, "(?:let |have )?(.+?) (?:play|plays|back|is back|are back|come back|comes back)(?: again)? (?:in|during|for) (.+)");
    if (back) {
        const auto places = placesFor(back[2], facts);
        const bool everyone = isEveryone(back[1]);
        const auto tracks = everyone ? facts.tracks : finder.tracksFor(back[1]);
        std::vector<PlainRequest::Step> steps;
        bool writes = false;
        for (const auto& track : tracks)
            for (const auto place : places)
                if (const auto now = at(track, place); ! everyone || now.rests || (now.hasMusic && ! now.sounds))
                    playThere(track, place, steps, writes);
        const auto names = everyone ? juce::String("everyone") : listOf(namesOf(tracks));
        // Someone who is there but has nothing to play there is another matter.
        if (steps.empty())
            return ! tracks.empty() && ! places.empty()
                           && std::all_of(tracks.begin(), tracks.end(), [&](const Track& track) {
                                  return std::all_of(places.begin(), places.end(), [&](std::size_t place) { return everyone || at(track, place).sounds; });
                              })
                       ? Request(nothingToDo(capital(names) + (! everyone && several(tracks) ? " play in " : " plays in ") + the(places) + " already."))
                       : Request();
        return withMagenta(change("Let " + names + " play in " + listed(places), capital(names) + (! everyone && several(tracks) ? " play in " : " plays in ") + the(places) + " now.",
                                  std::move(steps)), writes);
    }
    return {};
}

namespace {

struct Bars {
    double startBeat = 0.0, endBeat = 0.0;
    juce::String name; ///< "bar 8", "the last bar of Verse"
};

/** "bar 8", "bars 5 to 8", "the last 2 beats of the verse", "4 bars" from the playhead on. */
std::optional<Bars> barsCalled(const juce::String& words, const SongFacts& facts)
{
    const auto between = [&facts](int first, int last) {
        return Bars { facts.beatForBar(first), facts.beatForBar(last + 1), barsText(first, last) };
    };
    if (const auto range = fits(words, "bars? (\\d+)(?: (?:to|and|until|through) (?:bar )?(\\d+))?")) {
        const int first = range[1].getIntValue(), last = range.has(2) ? range[2].getIntValue() : first;
        return first >= 1 && last >= first && last < 10000 ? std::optional<Bars>(between(first, last)) : std::nullopt;
    }
    if (const auto part = fits(words, "(?:very )?(first|last|final) (?:(\\d+) )?(bar|beat)s?(?: (?:of|in) (.+))?")) {
        const int count = part.has(2) ? part[2].getIntValue() : 1;
        const double length = count * (part[3] == "bar" ? facts.beatsPerBar : 1.0);
        double from = 0.0, to = facts.musicEndBeat;
        juce::String where = "the song";
        if (part.has(4) && ! isWholeSong(part[4])) {
            const auto section = meantSection(part[4], facts, false);
            if (! section.has_value())
                return {};
            from = section->startBeat;
            to = section->endBeat;
            where = called(*section, facts);
        }
        if (count < 1 || length > to - from + 0.01)
            return {};
        const bool first = part[1] == "first";
        const auto name = juce::String(first ? "the first " : "the last ") + (count > 1 ? juce::String(count) + " " : juce::String()) + part[3] + (count > 1 ? "s" : "") + " of " + where;
        return first ? Bars { from, from + length, name } : Bars { to - length, to, name };
    }
    if (const auto before = fits(words, "(?:(?:last )?(?:(\\d+) )?(bar|beat)s? )?(?:right |just )?before (.+)")) {
        const auto section = meantSection(before[3], facts, false);
        const int count = before.has(1) ? before[1].getIntValue() : 1;
        const double length = count * (before[2] == "beat" ? 1.0 : facts.beatsPerBar);
        if (! section.has_value() || count < 1 || section->startBeat < length - 0.01)
            return {};
        const auto name = juce::String("the last ") + (count > 1 ? juce::String(count) + " " : juce::String()) + (before[2] == "beat" ? "beat" : "bar") + (count > 1 ? "s" : "")
                          + " before " + called(*section, facts);
        return Bars { section->startBeat - length, section->startBeat, name };
    }
    if (const auto next = fits(words, "(?:next )?(\\d+) bars?")) {
        const int first = facts.barForBeat(facts.playheadBeat + 0.001), count = next[1].getIntValue();
        return count >= 1 && count <= 256 ? std::optional<Bars>(between(first, first + count - 1)) : std::nullopt;
    }
    return {};
}

} // namespace

Request whoPlaysInBars(const juce::String& s, const SongFacts& facts)
{
    if (facts.beatForBar == nullptr || facts.barForBeat == nullptr)
        return {};
    const Finder finder(facts);
    const auto steps = [](const std::vector<Track>& tracks, const Bars& bars, bool rests) {
        std::vector<PlainRequest::Step> all;
        for (const auto& track : tracks)
            if (track.startBeat < bars.endBeat - 0.01 && track.endBeat > bars.startBeat + 0.01)
                all.push_back({ "track.rest", object({ { "trackId", track.id }, { "startBeat", bars.startBeat }, { "endBeat", bars.endBeat }, { "rests", rests } }) });
        return all;
    };

    // Who comes in at a bar: silent before it.
    auto enter = fits(s, "(?:bring|let|have|make) (.+?) (?:come )?in (?:at|on|from) bar (\\d+)");
    if (! enter)
        enter = fits(s, "bring in (.+?) (?:at|on|from) bar (\\d+)");
    if (! enter)
        enter = fits(s, "(?:let |have |make )?(.+?) (?:come in|comes in|enter|enters|join|joins|start|starts|begin|begins)(?: playing)? (?:at|on|from) bar (\\d+)");
    if (! enter)
        enter = fits(s, "(?:no|without|keep out|leave out|wait with) (.+?) (?:until|before|till) bar (\\d+)");
    if (enter && ! s.contains(" back ")) {
        const auto tracks = finder.tracksFor(enter[1]);
        const int bar = enter[2].getIntValue();
        if (tracks.empty() || bar < 1 || bar >= 10000)
            return {};
        const auto names = listOf(namesOf(tracks));
        const Bars before { 0.0, facts.beatForBar(bar), {} };
        auto rests = steps(tracks, before, true);
        if (rests.empty())
            return nothingToDo(names + (several(tracks) ? " don't" : " doesn't") + " play before bar " + juce::String(bar) + " anyway.");
        return change("Bring " + names + " in at bar " + juce::String(bar), names + (several(tracks) ? " come" : " comes") + " in at bar " + juce::String(bar) + " now.", std::move(rests));
    }

    // "Drop the bass on bar 1" wants the bass there, so "drop" takes fewer words after it.
    juce::String who, where;
    bool rests = true;
    if (const auto a = fits(s, "(?:no|mute|silence|cut|skip|remove|lose|leave out|take out|without) (.+?) (?:in|during|for|on|over) (.+)")) {
        who = a[1];
        where = a[2];
    } else if (const auto b = fits(s, "drop (.+?) (?:in|during|for|over) (.+)")) {
        who = b[1];
        where = b[2];
    } else if (const auto c = fits(s, "(?:take|leave|keep|cut|drop|pull) (.+?) out (?:of|in|during|for|on|over) (.+)")) {
        who = c[1];
        where = c[2];
    } else if (const auto d = fits(s, "(?:let |have |make )?(.+?) (?:rest|rests|pause|pauses|silent|out|off|be silent|is silent|are silent|stay silent|stays silent|stay out|stays out|"
                                      "drop out|drops out|lay out|lays out|sit out|sits out|stop|stops) (?:in|during|for|on|over) (.+)")) {
        who = d[1];
        where = d[2];
    } else if (const auto from = fits(s, "(?:no|mute|silence|cut|remove|leave out|take out|without) (.+?) from (bars? .+)")) {
        who = from[1];
        where = from[2];
    } else if (const auto back = fits(s, "(?:bring|put|get|let|have|make) (.+?) (?:play |come )?(?:back )?(?:in|into|during|for|over) (.+)|(?:bring back|unmute) (.+?) (?:in|into|during|for|over) (.+)")) {
        who = back[1] + back[3];
        where = back[2] + back[4];
        rests = false;
        if (! fits(s, ".*\\b(?:play|back|unmute)\\b.*"))
            return {};
    }
    // "Mute the drums before the chorus": the bar before it, when nobody says how long.
    if (who.isEmpty() || ! barsCalled(where, facts).has_value())
        if (const auto before = fits(s, "(?:mute|silence|cut|drop|stop|leave out|take out) (.+?) (?:for )?((?:(?:last )?(?:\\d+ )?(?:bar|beat)s? )?(?:right |just )?before .+)"
                                        "|(?:let |have |make )?(.+?) (?:rests?|pauses?|drops? out|cuts? out|stops?|(?:is |are |be |stays? )?silent) (?:for )?((?:(?:last )?(?:\\d+ )?(?:bar|beat)s? )?(?:right |just )?before .+)")) {
            who = before[1] + before[3];
            where = before[2] + before[4];
            rests = true;
        }
    if (who.isEmpty())
        return {};
    const auto bars = barsCalled(where, facts);
    const auto tracks = finder.tracksFor(who);
    if (! bars.has_value() || tracks.empty())
        return {};
    const auto names = listOf(namesOf(tracks));
    auto all = steps(tracks, *bars, rests);
    if (all.empty())
        return nothingToDo(names + (several(tracks) ? " have" : " has") + " nothing to play in " + bars->name + ".");
    if (! rests)
        return change("Let " + names + " play in " + bars->name, names + (several(tracks) ? " play" : " plays") + " in " + bars->name + " now.", std::move(all));
    return change("Leave " + names + " out of " + bars->name, names + (several(tracks) ? " are" : " is") + " silent in " + bars->name + " now.", std::move(all));
}

/** Sections with their music: copied, moved, played twice, or a new one between two others. */
Request arrange(const juce::String& s, const SongFacts& facts)
{
    if (facts.sections.empty())
        return {};
    const auto called = [&facts](const Section& section) { return plain::called(section, facts); };
    const auto meant = [&facts](const juce::String& words) { return meantSection(words, facts); };

    // A place between two sections: the id of the one that follows it, 0 at the end of the song.
    struct Place {
        int before = 0;
        juce::String says;
    };
    const auto placeOf = [&](const juce::String& side, const juce::String& neighbour, const juce::String& edge) -> std::optional<Place> {
        if (edge.isNotEmpty())
            return edge == "end" ? Place { 0, "to the end" } : Place { facts.sections.front().id, "to the start" };
        const auto found = meant(neighbour);
        if (! found.has_value())
            return {};
        if (side == "before")
            return Place { found->id, "before " + called(*found) };
        const auto here = std::find_if(facts.sections.begin(), facts.sections.end(), [&](const Section& other) { return other.id == found->id; });
        return Place { std::next(here) == facts.sections.end() ? 0 : std::next(here)->id, "after " + called(*found) };
    };
    constexpr const char* kPlace = "(?:right )?(?:(?:to )?(after|before) (.+)|(?:to|at|for|as) (?:very )?(end|start|beginning)(?: of song)?)";
    static const auto copyWords = juce::String("(?:copy|duplicate|repeat) (.+?) ") + kPlace;
    static const auto anotherWords = juce::String("(?:put|add|play|insert) (?:another|1 more|copy of|second) (.+?) ") + kPlace;
    static const auto againWords = juce::String("(?:put|add|play) (.+?) (?:again|once more|1 more time) ") + kPlace;
    static const auto moveWords = juce::String("(?:move|shift) (.+?) ") + kPlace;
    static const auto newWords = juce::String("(?:put|add|start|insert|make room for|make)(?: new| empty)?(?: (\\d+) bars?)?(?: new| empty)? "
                                              "(intro|verse|pre chorus|prechorus|chorus|hook|bridge|break|breakdown|build|build up|drop|solo|interlude|outro|ending)"
                                              "(?: (\\d+))?(?: section)? ") + kPlace;

    for (const auto* words : { &copyWords, &anotherWords, &againWords })
        if (const auto caught = fits(s, words->toRawUTF8())) {
            const auto what = meant(caught[1]);
            const auto place = placeOf(caught[2], caught[3], caught[4]);
            if (! what.has_value() || ! place.has_value())
                return {};
            return change("Copy " + called(*what) + " " + place->says, what->name + " is " + place->says.replace("to the", "at the") + " as well now.",
                          { { "section.copy", object({ { "markerId", what->id }, { "beforeMarkerId", place->before } }) } });
        }

    // "Start with the chorus", "put the chorus first", "swap the verse and the chorus".
    const auto move = [](const Section& what, int before) {
        return PlainRequest::Step { "section.move", object({ { "markerId", what.id }, { "beforeMarkerId", before } }) };
    };
    auto edge = fits(s, "(?:start|begin|open)(?: song)? with (.+)|(?:put|place|play|have) (.+?) (?:first|at (?:very )?(?:start|beginning|front)(?: of song)?)|(.+?) (?:comes|goes|should be|should come) first");
    const bool toFront = static_cast<bool>(edge);
    if (! edge)
        edge = fits(s, "(?:end|finish|close)(?: song)? with (.+)|(?:put|place|play|have) (.+?) (?:last|at (?:very )?end(?: of song)?)|(.+?) (?:comes|goes|should be|should come) last");
    if (edge)
        if (const auto what = meant(edge[1] + edge[2] + edge[3])) {
            if (what->id == (toFront ? facts.sections.front().id : facts.sections.back().id))
                return nothingToDo(called(*what) + " comes " + (toFront ? "first" : "last") + " already.");
            return change("Move " + called(*what) + (toFront ? " to the start" : " to the end"), what->name + " comes " + (toFront ? "first" : "last") + " now.",
                          { move(*what, toFront ? facts.sections.front().id : 0) });
        }
    if (const auto two = fits(s, "(?:swap|switch|exchange|trade)(?: places of| order of)? (.+?) (?:and|with|for) (.+?)(?: around)?")) {
        const auto one = meantSection(two[1], facts, false), other = meantSection(two[2], facts, false);
        const auto placeInSong = [&facts](const Section& section) {
            return std::find_if(facts.sections.begin(), facts.sections.end(), [&](const Section& each) { return each.id == section.id; });
        };
        if (one.has_value() && other.has_value() && one->id != other->id) {
            auto early = placeInSong(*one), late = placeInSong(*other);
            if (late < early)
                std::swap(early, late);
            const int afterLate = std::next(late) == facts.sections.end() ? 0 : std::next(late)->id;
            std::vector<PlainRequest::Step> steps { move(*late, early->id) };
            if (std::next(early) != late)
                steps.push_back(move(*early, afterLate));
            return change("Swap " + called(*early) + " and " + called(*late), late->name + " comes before " + early->name + " now.", std::move(steps));
        }
    }

    if (const auto caught = fits(s, moveWords.toRawUTF8())) {
        const auto what = meant(caught[1]);
        const auto place = placeOf(caught[2], caught[3], caught[4]);
        if (! what.has_value() || ! place.has_value() || place->before == what->id)
            return {};
        return change("Move " + called(*what) + " " + place->says, what->name + " is " + place->says.replace("to the", "at the") + " now.",
                      { { "section.move", object({ { "markerId", what->id }, { "beforeMarkerId", place->before } }) } });
    }

    auto twice = fits(s, "(?:play|repeat|do) (.+?) (?:twice|2 times)");
    if (! twice)
        twice = fits(s, "(?:double|duplicate) (.+)");
    if (twice) {
        const auto what = meant(twice[1]);
        if (! what.has_value())
            return {};
        return change("Play " + called(*what) + " twice", what->name + " is twice as long now, with its music repeated.",
                      { { "section.double", object({ { "markerId", what->id } }) } });
    }

    if (const auto caught = fits(s, newWords.toRawUTF8())) {
        const auto place = placeOf(caught[4], caught[5], caught[6]);
        const auto name = capital(caught[2]) + (caught.has(3) ? " " + caught[3] : juce::String());
        // "Put the chorus after the bridge" may mean the chorus that is there.
        if (! place.has_value()
            || std::any_of(facts.sections.begin(), facts.sections.end(),
                           [&](const Section& other) { return nameWords(other.name) == nameWords(name); }))
            return {};
        const int bars = caught.has(1) ? caught[1].getIntValue() : 8;
        if (bars < 1 || bars > 64)
            return {};
        return change("Make room for " + name + ", " + juce::String(bars) + (bars == 1 ? " bar" : " bars") + ", " + place->says.replace("to the", "at the"),
                      name + " is there, " + juce::String(bars) + (bars == 1 ? " empty bar." : " empty bars."),
                      { { "section.insert", object({ { "beforeMarkerId", place->before }, { "lengthBeats", bars * facts.beatsPerBar } }) },
                        { "marker.rename", object({ { "markerId", "$new" }, { "name", name } }) } });
    }
    return {};
}

} // namespace kantus::plain
