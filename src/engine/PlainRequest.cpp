#include "engine/PlainRequest.h"

#include "engine/ArrangementController.h"
#include "engine/AudioSession.h"
#include "engine/BuiltInEffects.h"
#include "engine/ChordController.h"
#include "engine/ChordLine.h"
#include "engine/CommandService.h"
#include "engine/ComposeEngine.h"
#include "engine/KomitesController.h"
#include "engine/KomitesPresets.h"
#include "engine/MarkerController.h"
#include "engine/PartWriter.h"
#include "engine/PatchLibrary.h"
#include "engine/ProjectController.h"
#include "engine/TempoGrid.h"
#include "engine/UndoScope.h"
#include "engine/commands/CommandSchemaHelpers.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioFilterPlugin.h"
#include "dsp/StudioModulationPlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/TapeDelayPlugin.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <regex>
#include <set>

namespace kantus {

namespace te = tracktion;

namespace {

using commands::makeObject;
using commands::setProp;
using Track = SongFacts::Track;
using Section = SongFacts::Section;
using Request = std::optional<PlainRequest>;

//==============================================================================
// Reading: lower case, numbers as digits, no polite words, no articles.

/** The parts of a sentence that a pattern caught; part 0 is the whole sentence. */
struct Caught {
    std::vector<juce::String> parts;
    explicit operator bool() const noexcept { return ! parts.empty(); }
    const juce::String& operator[](std::size_t index) const { return parts[index]; }
    bool has(std::size_t index) const { return parts[index].isNotEmpty(); }
};

/** Every pattern is compiled once. Message thread only. */
const std::regex& compiled(const char* pattern)
{
    static std::map<juce::String, std::regex> all;
    auto found = all.find(pattern);
    if (found == all.end())
        found = all.emplace(pattern, std::regex(pattern, std::regex::ECMAScript | std::regex::optimize)).first;
    return found->second;
}

/** The whole sentence has to fit the pattern. */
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

juce::String withoutArticles(const juce::String& text)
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
juce::String sameWord(const juce::String& word)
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

juce::String capital(const juce::String& text)
{
    return text.substring(0, 1).toUpperCase() + text.substring(1);
}

//==============================================================================
/** Finds what the words name in the song. */
class Finder final {
public:
    explicit Finder(const SongFacts& factsToUse) : facts(factsToUse) {}

    /** Every track the words name: "drums and bass", "it", "guitars". Empty when one of them is unknown. */
    std::vector<Track> tracksFor(const juce::String& words) const
    {
        std::vector<Track> result;
        for (auto part : juce::StringArray::fromTokens(words.replace(" and ", "&"), "&", {})) {
            const auto found = oneName(part.trim());
            if (found.empty())
                return {};
            for (const auto& track : found)
                if (std::none_of(result.begin(), result.end(), [&](const Track& other) { return other.id == track.id; }))
                    result.push_back(track);
        }
        return result;
    }

    std::optional<Section> sectionFor(const juce::String& words) const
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

private:
    std::vector<Track> oneName(juce::String words) const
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

    const SongFacts& facts;
};

/** "Drums and Bass are", "Drums are", but "Bass is". */
bool several(const juce::String& name)
{
    return name.endsWithIgnoreCase("s") && ! name.endsWithIgnoreCase("ss");
}

bool several(const std::vector<Track>& tracks)
{
    return tracks.size() > 1 || (tracks.size() == 1 && several(tracks[0].name));
}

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

/** Moves something without changing the song, so it has no undo step. */
PlainRequest action(const juce::String& says, std::vector<PlainRequest::Step> steps)
{
    auto request = change(says, {}, std::move(steps));
    request.undoName.clear();
    return request;
}

//==============================================================================
Request tempo(const juce::String& s, const SongFacts& facts)
{
    double bpm = 0.0;
    if (const auto to = fits(s, "(?:set |change |put |make )?(?:song )?(?:tempo|bpm|speed)(?: to| at| is)? (\\d+(?:\\.\\d+)?)(?: bpm)?"))
        bpm = to[1].getDoubleValue();
    else if (const auto bare = fits(s, "(?:set |make |play |go |change )?(?:it |song )?(?:to |at )?(\\d+(?:\\.\\d+)?) (?:bpm|beats per minute)"))
        bpm = bare[1].getDoubleValue();
    else if (const auto by = fits(s, "(?:tempo |speed )?(up|down|faster|slower|speed up|slow down)(?: by)? (\\d+)(?: bpm)?");
             by && (s.contains("tempo") || s.contains("bpm") || s.contains("speed") || s.contains("faster") || s.contains("slow")))
        bpm = facts.tempo + (by[1] == "up" || by[1] == "faster" || by[1] == "speed up" ? 1.0 : -1.0) * by[2].getDoubleValue();
    else if (const auto feel = fits(s, "(?:make |play |go |song |tempo )?(?:it |song )?(?:(bit|little|slightly|much|lot|way) )?"
                                       "(faster|slower|speed it up|speed up|slow it down|slow down)(?: (bit|little|slightly|lot))?")) {
        const auto amount = feel[1] + feel[3];
        const double share = juce::StringArray { "bit", "little", "slightly" }.contains(amount) ? 0.03
                             : amount.isNotEmpty()                                              ? 0.12
                                                                                                : 0.06;
        const double step = juce::jmax(1.0, std::round(facts.tempo * share));
        bpm = std::round(facts.tempo) + (feel[2] == "faster" || feel[2].startsWith("speed") ? step : -step);
    }

    if (bpm < 20.0 || bpm > 300.0)
        return {};
    const auto number = plainNumber(bpm);
    auto args = object({ { "bpm", bpm } });
    const auto from = facts.tempoFromBar > 1 ? " from bar " + juce::String(facts.tempoFromBar) : juce::String();
    if (facts.tempoIndex > 0)
        setProp(args, "index", facts.tempoIndex);
    return change("Set the tempo" + from + " to " + number, "The tempo" + from + " is " + number + ".", { { "tempo.set", args } });
}

Request timeSignature(const juce::String& s)
{
    auto caught = fits(s, "(?:set |change |use )?(?:time signature |meter |time )?(?:to |in )?(\\d+)/(2|4|8|16)(?: time)?");
    if (! caught)
        caught = fits(s, "(?:set |change |use )?(?:time signature |meter )(?:to |in )?(\\d+) (4|8)(?: time)?");
    if (! caught)
        caught = fits(s, "(?:set |change |use )?(?:to |in )?(\\d+) (4|8) time");
    if (! caught || caught[1].getIntValue() < 1 || caught[1].getIntValue() > 32)
        return {};
    const auto text = caught[1] + "/" + caught[2];
    return change("Set the time signature to " + text, "The time signature is " + text + ".",
                  { { "tempo.signatureAdd", object({ { "numerator", caught[1].getIntValue() },
                                                     { "denominator", caught[2].getIntValue() },
                                                     { "bar", 1 } }) } });
}

Request loudness(const juce::String& s, const SongFacts& facts)
{
    const char* const amounts = "(?: (bit|little|lot))?(?: by)?(?: (\\d+(?:\\.\\d+)?)(?: db)?)?";
    juce::String target, way, amount, number;

    if (const auto a = fits(s, (juce::String("(?:make |turn |bring |put |push |pull )?(.+?) (?:(bit|little|slightly|much|lot|way|too) )?"
                                             "(louder|quieter|softer|up|down|loud|quiet|soft)") + amounts).toRawUTF8())) {
        const bool complaint = a[2] == "too";
        if (complaint == (a[3] == "loud" || a[3] == "quiet" || a[3] == "soft")) {
            target = replaceAll(a[1], " (is|are)$", "");
            way = complaint ? (a[3] == "loud" ? "down" : "up") : a[3];
            amount = (complaint ? juce::String() : a[2]) + a[4];
            number = a[5];
        }
    }
    if (target.isEmpty()) {
        if (const auto b = fits(s, (juce::String("(turn up|turn down|bring up|bring down|raise|lower|more|less) (.+?)") + amounts).toRawUTF8())) {
            way = b[1].endsWith("up") || b[1] == "raise" || b[1] == "more" ? "up" : "down";
            target = b[2];
            amount = b[3];
            number = b[4];
        }
    }
    if (target.isEmpty()) {
        if (const auto c = fits(s, "(?:set |put )?(.+?)(?: volume| fader| level)?(?: to| at) (minus |-)?(\\d+(?:\\.\\d+)?) db")) {
            const auto tracks = Finder(facts).tracksFor(c[1]);
            const double level = (c.has(2) ? -1.0 : 1.0) * c[3].getDoubleValue();
            if (tracks.size() != 1 || level > 12.0)
                return {};
            const auto text = plainNumber(level) + " dB";
            return change("Set " + tracks[0].name + " to " + text, tracks[0].name + (several(tracks) ? " are at " : " is at ") + text + ".",
                          { { "mixer.set", object({ { "trackId", tracks[0].id }, { "volumeDb", level } }) } });
        }
        return {};
    }

    const auto tracks = Finder(facts).tracksFor(target);
    if (tracks.empty())
        return {};

    const bool up = way == "louder" || way == "up";
    const double by = number.isNotEmpty()                                                      ? number.getDoubleValue()
                      : juce::StringArray { "bit", "little", "slightly" }.contains(amount)     ? 1.5
                      : amount.isNotEmpty()                                                    ? 6.0
                                                                                               : 3.0;
    if (by <= 0.0 || by > 40.0)
        return {};

    std::vector<PlainRequest::Step> steps;
    for (const auto& track : tracks)
        steps.push_back({ "mixer.set", object({ { "trackId", track.id },
                                                { "volumeDb", juce::jlimit(-100.0, 12.0, track.volumeDb + (up ? by : -by)) } }) });
    const auto names = listOf(namesOf(tracks));
    const auto text = plainNumber(by) + " dB " + (up ? "louder" : "quieter");
    return change("Make " + names + " " + text, names + (several(tracks) ? " are " : " is ") + text + ".", std::move(steps));
}

Request muteOrSolo(const juce::String& s, const SongFacts& facts)
{
    const auto setAll = [&facts](const char* what, bool on, const juce::String& says, const juce::String& done) -> Request {
        std::vector<PlainRequest::Step> steps;
        for (const auto& track : facts.tracks)
            if ((juce::String(what) == "mute" ? track.muted : track.soloed) != on)
                steps.push_back({ "mixer.set", object({ { "trackId", track.id }, { what, on } }) });
        return steps.empty() ? Request() : Request(change(says, done, std::move(steps)));
    };

    if (fits(s, "(?:unsolo|solo off|no solo|stop solo|clear solo)(?: everything| all| all tracks)?|turn off (?:all |every )?solos?|turn (?:all )?solos? off|hear everything|play everything"))
        return setAll("solo", false, "Turn every solo off", "You hear every track again.");
    if (fits(s, "unmute (?:everything|all|all tracks|every track)|(?:no mutes|clear mutes)"))
        return setAll("mute", false, "Unmute every track", "No track is muted.");

    juce::String what, target;
    bool on = true;
    if (const auto a = fits(s, "(mute|unmute|solo|unsolo|silence) (.+)")) {
        what = a[1].endsWith("solo") ? "solo" : "mute";
        on = ! a[1].startsWith("un");
        target = a[2];
    } else if (const auto b = fits(s, "(?:hear |play |listen to )?only (.+)")) {
        what = "solo";
        target = b[1];
    } else if (const auto c = fits(s, "(?:turn |switch )?(.+?) (off|on)")) {
        what = "mute";
        on = c[2] == "off";
        target = c[1];
    } else if (const auto d = fits(s, "(?:turn |switch )(off|on) (.+)")) {
        what = "mute";
        on = d[1] == "off";
        target = d[2];
    } else {
        return {};
    }

    const auto tracks = Finder(facts).tracksFor(target);
    if (tracks.empty())
        return {};
    std::vector<PlainRequest::Step> steps;
    for (const auto& track : tracks)
        steps.push_back({ "mixer.set", object({ { "trackId", track.id }, { what.toRawUTF8(), on } }) });
    const auto names = listOf(namesOf(tracks));
    const auto are = juce::String(several(tracks) ? " are " : " is ");
    if (what == "mute")
        return change((on ? "Mute " : "Unmute ") + names, names + are + (on ? "muted." : "back."), std::move(steps));
    return change((on ? "Solo " : "Unsolo ") + names, on ? "You hear only " + names + "." : names + are + "no longer solo.",
                  std::move(steps));
}

Request pan(const juce::String& s, const SongFacts& facts)
{
    const auto caught = fits(s, "(?:pan|move|put|send|set) (.+?)(?: (?:to|on|in))?(?: (hard|far|all way|bit|little|slightly))?(?: to)? "
                                "(left|right|center|centre|middle)(?: (?:by )?(\\d+)(?: %)?)?");
    if (! caught)
        return {};
    const auto tracks = Finder(facts).tracksFor(caught[1]);
    if (tracks.empty())
        return {};
    const bool centre = caught[3] != "left" && caught[3] != "right";
    double amount = caught.has(4)                                                                 ? caught[4].getDoubleValue() / 100.0
                    : juce::StringArray { "bit", "little", "slightly" }.contains(caught[2])       ? 0.25
                    : caught.has(2)                                                               ? 1.0
                                                                                                  : 0.5;
    amount = centre ? 0.0 : juce::jlimit(0.0, 1.0, amount) * (caught[3] == "left" ? -1.0 : 1.0);
    std::vector<PlainRequest::Step> steps;
    for (const auto& track : tracks)
        steps.push_back({ "mixer.set", object({ { "trackId", track.id }, { "pan", amount } }) });
    const auto names = listOf(namesOf(tracks));
    const auto where = centre ? juce::String("to the centre")
                              : juce::String(std::abs(amount) >= 0.999 ? "all the way " : "") + caught[3];
    return change("Pan " + names + " " + where, names + (several(tracks) ? " are " : " is ")
                      + (centre ? "in the centre." : "on the " + caught[3] + "."), std::move(steps));
}

Request goSomewhere(const juce::String& s, const SongFacts& facts)
{
    juce::String place;
    bool play = false;
    if (const auto a = fits(s, "(?:go |jump |skip |take me |move |back )(?:back )?to (.+)")) {
        place = a[1];
    } else if (const auto b = fits(s, "(?:play|start|start playing|go|play it|play song)?(?: ?from) (.+)")) {
        place = b[1];
        play = true;
    } else if (const auto c = fits(s, "play (.+)")) {
        place = c[1];
        play = true;
    } else if (fits(s, "bar \\d+")) {
        place = s;
    } else {
        return {};
    }

    double beat = 0.0;
    juce::String name;
    if (juce::StringArray { "start", "beginning", "top", "begin" }.contains(place)) {
        name = "the start";
    } else if (const auto bar = fits(place, "(?:bar )?(\\d+)"); bar && bar[1].getIntValue() >= 1 && bar[1].getIntValue() < 10000) {
        beat = facts.beatForBar(bar[1].getIntValue());
        name = "bar " + bar[1];
    } else if (const auto section = Finder(facts).sectionFor(place)) {
        beat = section->startBeat;
        name = section->name;
    } else {
        return {};
    }

    std::vector<PlainRequest::Step> steps { { "transport.setPosition", atBeat(beat) } };
    if (play)
        steps.push_back({ "transport.play", makeObject() });
    return action((play ? "Play from " : "Go to ") + name, std::move(steps));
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

std::optional<Section> meantSection(const juce::String& words, const SongFacts& facts, bool herePlease);

/** "repeat the chords", "same chords in the chorus", "keep the chords going until bar 16". */
Request repeatChords(const juce::String& s, const SongFacts& facts)
{
    static constexpr const char* kChords = "(?:chords|chord progression|progression)";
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
Request effect(const juce::String& s, const SongFacts& facts)
{
    struct Effect { const char* words; const char* name; const char* type; };
    const Effect effects[] {
        { "reverb|space|room|hall", "reverb", StudioReverbPlugin::xmlTypeName },
        { "echo|delay", "echo", TapeDelayPlugin::xmlTypeName },
        { "eq|equalizer|equaliser", "an EQ", ChannelEqPlugin::xmlTypeName },
        { "compression|compressor|dynamics", "compression", ChannelDynamicsPlugin::xmlTypeName },
        { "chorus effect|chorus|phaser|tremolo|modulation", "chorus", StudioModulationPlugin::xmlTypeName },
        { "distortion|drive|overdrive|saturation|grit", "drive", StudioDrivePlugin::xmlTypeName },
        { "filter", "a filter", StudioFilterPlugin::xmlTypeName },
    };
    for (const auto& entry : effects) {
        const auto pattern = "(?:add |put |insert |give )(?:(?:bit|little|lot|more) )?(?:of )?(?:" + juce::String(entry.words)
                             + ")(?: (?:to|on) (.+))?";
        auto caught = fits(s, pattern.toRawUTF8());
        if (! caught) {
            const auto turned = "(?:give |put )(.+?)(?: in)?(?: (?:bit|little|lot|more|of))*" + juce::String(" (?:") + entry.words + ")";
            caught = fits(s, turned.toRawUTF8());
        }
        if (! caught)
            continue;
        // "Add chorus" alone is a part of the song, not an effect.
        if (! caught.has(1) && s.contains("chorus") && ! s.contains("effect"))
            return {};
        const auto tracks = Finder(facts).tracksFor(caught.has(1) ? caught[1] : juce::String("it"));
        if (tracks.empty())
            return {};
        std::vector<PlainRequest::Step> steps;
        for (const auto& track : tracks)
            steps.push_back({ "plugin.insert", object({ { "trackId", track.id }, { "type", "builtin" }, { "xmlTypeName", entry.type } }) });
        const auto names = listOf(namesOf(tracks));
        return change("Add " + juce::String(entry.name) + " to " + names, names + (several(tracks) ? " have " : " has ") + entry.name + " now.",
                      std::move(steps));
    }
    return {};
}

Request section(const juce::String& s, const SongFacts& facts)
{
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

/** A section's name. With two of one name, the bar tells which. */
juce::String called(const Section& section, const SongFacts& facts)
{
    const auto same = std::count_if(facts.sections.begin(), facts.sections.end(),
                                    [&](const Section& other) { return nameWords(other.name) == nameWords(section.name); });
    return same > 1 ? section.name + " (bar " + juce::String(facts.barForBeat(section.startBeat)) + ")" : section.name;
}

/** The section people mean: where the playhead is, or the first of that name. */
std::optional<Section> meantSection(const juce::String& words, const SongFacts& facts, bool herePlease = true)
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

/** "the intro", "every chorus", "both verses", "the intro and the bridge", "the start". Empty when
    one of them is unknown. In song order, as places in the list of sections. */
std::vector<std::size_t> placesFor(const juce::String& words, const SongFacts& facts)
{
    std::set<std::size_t> places;
    for (auto part : juce::StringArray::fromTokens(words.replace(" and ", "&"), "&", {})) {
        part = part.trim();
        if (juce::StringArray { "start", "beginning", "start of song", "beginning of song" }.contains(part) && ! facts.sections.empty()) {
            places.insert(0);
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

/** Who plays where, and how much: "no drums in the intro", "only the keys in the verse", "bring the
    bass in at the chorus", "make the chorus bigger", "drums calmer in the verses". */
Request whoPlays(const juce::String& typed, const juce::String& readableWords, const SongFacts& facts)
{
    if (facts.sections.empty())
        return {};
    // "just" at the start is a filler everywhere else.
    const auto s = typed.trim().startsWithIgnoreCase("just ") ? "only " + readableWords : readableWords;
    const Finder finder(facts);
    const auto listed = [&facts](const std::vector<std::size_t>& places) {
        juce::StringArray names;
        for (const auto place : places)
            names.add(called(facts.sections[place], facts));
        return listOf(names);
    };
    const auto the = [&](const std::vector<std::size_t>& places) {
        const auto name = listed(places);
        return (facts.sections[places.front()].name.containsAnyOf("0123456789") ? "" : "the ") + name;
    };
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
    static const juce::String more = "bigger|fuller|busier|stronger|heavier|wilder|more energetic|more intense|more powerful|more driving|more exciting|more epic";
    static const juce::String less = "calmer|smaller|softer|sparser|lighter|gentler|emptier|less busy|less energetic|less intense|more relaxed|more intimate|more minimal|more open|more laid back";
    static const auto level = "(?:much |bit |little |lot |even |slightly )?(" + more + "|" + less + ")";
    static const auto levelIn = "(?:make |let |have )?(.+?) (?:play |plays |feel |sound |be |get )?" + level + " (?:in|during|for) (.+)";
    static const auto levelOf = "(?:make |let |have )(.+?) (?:feel |sound |be |get )?" + level;
    juce::String who, where, way;
    if (const auto a = fits(s, levelIn.toRawUTF8())) {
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
        if (steps.empty())
            return anyone ? Request(nothingToDo(players + (many ? " are" : " is") + " as " + (up ? "full" : "calm") + " as " + (many ? "they get" : "it gets")
                                                + " in " + the(places) + " already."))
                          : Request();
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
        enter = fits(s, "(.+?) (?:come in|comes in|enter|enters|join|joins|start|starts|begin|begins)(?: playing)? (?:at|on|from|with|in) (.+)");
    if (! enter)
        enter = fits(s, "(?:no|without|keep out|leave out|wait with) (.+?) (?:until|before|till) (.+)");
    if (enter && ! s.contains(" back ")) {
        const auto tracks = finder.tracksFor(enter[1]);
        const auto section = meantSection(enter[2], facts, false);
        if (tracks.empty() || ! section.has_value())
            return {};
        const auto place = static_cast<std::size_t>(std::find_if(facts.sections.begin(), facts.sections.end(),
                                                                 [&](const Section& other) { return other.id == section->id; }) - facts.sections.begin());
        if (place == 0)
            return {};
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

/** Sections with their music: copied, moved, played twice, or a new one between two others. */
Request arrange(const juce::String& s, const SongFacts& facts)
{
    if (facts.sections.empty())
        return {};
    const auto called = [&facts](const Section& section) { return kantus::called(section, facts); };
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
    static const auto newWords = juce::String("(?:put|add|start|insert|make)(?: new| empty)?(?: (\\d+) bars?)?(?: new| empty)? "
                                              "(intro|verse|pre chorus|prechorus|chorus|hook|bridge|break|breakdown|build|build up|drop|solo|interlude|outro|ending)"
                                              "(?: (\\d+))? ") + kPlace;

    for (const auto* words : { &copyWords, &anotherWords, &againWords })
        if (const auto caught = fits(s, words->toRawUTF8())) {
            const auto what = meant(caught[1]);
            const auto place = placeOf(caught[2], caught[3], caught[4]);
            if (! what.has_value() || ! place.has_value())
                return {};
            return change("Copy " + called(*what) + " " + place->says, what->name + " is " + place->says.replace("to the", "at the") + " as well now.",
                          { { "section.copy", object({ { "markerId", what->id }, { "beforeMarkerId", place->before } }) } });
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

Request rename(const juce::String& typed, const juce::String& s, const SongFacts& facts)
{
    const auto caught = fits(s, "(?:rename|call|name) (.+?)(?: (?:to|as))? (.+)");
    if (! caught || ! (s.startsWith("rename") || s.contains(" it ") || s.contains("this ") || s.contains("track")))
        return {};
    for (const auto& pattern : { "(?:rename) (.+?) (?:to|as) (.+)", "(?:call|name) (it|this|this track|track) (.+)" }) {
        const auto parts = fits(s, pattern);
        if (! parts)
            continue;
        // The new name keeps its capitals.
        const auto last = juce::jmax(0, typed.length() - parts[2].length());
        auto name = typed.substring(last).equalsIgnoreCase(parts[2]) ? typed.substring(last) : parts[2];
        const auto tracks = Finder(facts).tracksFor(parts[1]);
        if (const auto section = Finder(facts).sectionFor(parts[1]); tracks.empty() && section.has_value())
            return change("Rename " + section->name + " at bar " + juce::String(facts.barForBeat(section->startBeat)) + " to " + capital(name),
                          "It is called " + capital(name) + " now.",
                          { { "marker.rename", object({ { "markerId", section->id }, { "name", capital(name) } }) } });
        if (tracks.size() != 1)
            return {};
        return change("Rename " + tracks[0].name + " to " + capital(name), "It is called " + capital(name) + " now.",
                      { { "track.rename", object({ { "trackId", tracks[0].id }, { "name", capital(name) } }) } });
    }
    return {};
}

//==============================================================================
/** The Magenta sound with exactly this name; the user's own go first. */
const komites::KomitesPreset* soundCalled(const juce::String& words)
{
    const auto wanted = nameWords(words);
    if (wanted.isEmpty())
        return nullptr;
    for (const auto* sound : komites::KomitesPresets::own())
        if (nameWords(sound->label) == wanted)
            return sound;
    for (int i = 0; i < komites::KomitesPresets::count(); ++i)
        if (const auto& sound = komites::KomitesPresets::all()[i]; nameWords(sound.label) == wanted)
            return &sound;
    return nullptr;
}

/** "change the bass to slap bass", "make the keys a dreamy music box". */
Request otherSound(const juce::String& s, const SongFacts& facts)
{
    // A name may hold any of these small words: every place to split the sentence gets its turn.
    const auto rest = fits(s, "(?:change|switch|swap|turn|make|give|set) (.+)");
    if (! rest)
        return {};
    const auto words = split(rest[1]);
    for (int i = 1; i < words.size(); ++i) {
        auto who = words.joinIntoString(" ", 0, i);
        auto what = replaceAll(words.joinIntoString(" ", i), "^(to|into|for|with|play|play like|sound like|be) ", "");
        for (const auto* tail : { " sounds", " sound", "s" })
            if (who.endsWith(tail) && Finder(facts).tracksFor(who).empty())
                who = who.dropLastCharacters(juce::String(tail).length());
        const auto* sound = soundCalled(what.endsWith(" sound") ? what.dropLastCharacters(6) : what);
        if (sound == nullptr)
            continue;
        const auto tracks = Finder(facts).tracksFor(who);
        if (tracks.size() != 1 || ! tracks[0].player)
            continue;
        auto request = change("Change the sound of " + tracks[0].name + " to " + sound->label, tracks[0].name + " plays " + sound->label + " now.",
                              { { "live.set", object({ { "trackId", tracks[0].id }, { "preset", sound->id } }) } });
        return request;
    }
    return {};
}

/** "a chill beat", "funky bass and keys at 96 bpm", "a band": Magenta players with a style. */
Request players(const juce::String& s, const SongFacts& facts)
{
    struct Instrument { const char* words; const char* instrument; const char* family; const char* name; };
    static const Instrument instruments[] {
        { "drum|drums|drummer|beat|beats|drumbeat", "drums", nullptr, "drums" },
        { "percussion|percussionist|congas|shaker", nullptr, "Percussion", "percussion" },
        { "bass|bassline|bassist", "bass", nullptr, "bass" },
        { "keys|keyboard|keyboards|rhodes", "keys", nullptr, "keys" },
        { "guitar|guitars|guitarist", "guitar", nullptr, "guitar" },
        { "horns|horn|brass|trumpet|sax|saxophone", nullptr, "Horns", "horns" },
        { "synth|synths|synthesizer", nullptr, "Synth", "synth" },
        { "marimba|vibraphone|vibes|kalimba|mallets", nullptr, "Mallets", "mallets" },
    };

    auto text = s;
    double bpm = 0.0;
    std::smatch match;
    const auto raw = text.toStdString();
    static const std::regex tempoWords("(?: (?:at|in|with))? (\\d+) bpm");
    if (std::regex_search(raw, match, tempoWords)) {
        bpm = juce::String(match[1].str()).getDoubleValue();
        text = juce::String(std::regex_replace(raw, tempoWords, ""));
    }

    // "a bass that follows the drums": the drums are there already, and players hear them anyway.
    bool related = false;
    if (const auto relation = fits(text, "(.+?) (?:(?:that|which|who|to|and) )?"
                                         "(?:(?:follow|match|support|answer)(?:s|es|ing)?|"
                                         "(?:lock|go|play|fit|sit|work)(?:s|es|ed|ing)?(?: (?:in|along|together|nicely|tightly|well|closely|right))*"
                                         " (?:to|with|under|behind|around|on)) (.+)")) {
        if (! juce::StringArray { "song", "rest", "everything", "band", "music", "others", "me", "us", "chords", "groove", "what is there" }
                  .contains(relation[2])
            && Finder(facts).tracksFor(relation[2]).empty())
            return {};
        text = relation[1];
        related = true;
    }

    auto words = split(text);
    const juce::StringArray verbs { "add", "make", "create", "new", "build", "start", "bring", "put", "get", "play", "generate" };
    const bool asked = related || (! words.isEmpty() && verbs.contains(words[0]));
    while (! words.isEmpty() && verbs.contains(words[0]))
        words.remove(0);

    // A sound by its name. One word, such as "marimba", says as much about the style.
    if (const auto* sound = asked && ! related ? soundCalled(join(words)) : nullptr;
        sound != nullptr && (sound->own || nameWords(sound->label).size() > 1)) {
        auto args = object({ { "players", juce::Array<juce::var> { object({ { "preset", sound->id } }) } }, { "mode", "add" } });
        if (bpm >= 30.0 && bpm <= 300.0)
            setProp(args, "tempo", bpm);
        auto request = change("Add Magenta " + sound->label + (bpm > 0.0 ? ", at " + plainNumber(bpm) + " BPM" : juce::String()), {},
                              { { "live.band", args } });
        request.usesMagenta = true;
        return request;
    }

    // "Make the drums tighter" is about the drums that are there.
    if (s.startsWith("make ")) {
        auto rest = words;
        for (const auto* compared : { "bigger", "fuller", "busier", "smaller", "calmer", "softer", "lighter", "stronger", "better", "tighter", "looser", "warmer", "brighter", "darker" })
            rest.removeString(compared);
        if (rest.size() < words.size() && ! rest.isEmpty() && ! Finder(facts).tracksFor(join(rest)).empty())
            return {};
    }

    // Words that place or limit the part need someone who understands the song.
    for (const auto& word : words)
        if (juce::StringArray { "to", "on", "over", "under", "after", "before", "until", "except", "without", "but", "if",
                                "when", "then", "from", "bar", "bars", "every", "only", "no", "not", "less", "more", "minor", "major",
                                "key", "chord", "chords", "copy", "same", "audio", "midi", "record", "recording", "chorus", "verse", "bridge", "intro",
                                "outro", "track", "tracks", "region", "mute", "unmute", "solo", "unsolo", "turn", "pan",
                                "delete", "remove", "rename", "loop", "cycle", "move", "go", "stop", "undo", "set", "change", "fix",
                                "write", "why", "what", "how", "who", "where", "which", "does", "do", "should", "tell", "explain", "fill", "pattern", "quieter", "louder", "is", "are" }.contains(word))
            return {};

    juce::Array<juce::var> list;
    juce::StringArray names, style;
    const auto addInstrument = [&](const Instrument& instrument) {
        if (names.contains(instrument.name))
            return;
        const auto* preset = instrument.family != nullptr ? komites::KomitesPresets::firstForFamily(instrument.family) : nullptr;
        if (instrument.instrument == nullptr && preset == nullptr)
            return;
        list.add(preset != nullptr ? object({ { "preset", preset->id } }) : object({ { "instrument", instrument.instrument } }));
        names.add(instrument.name);
    };

    bool band = false;
    for (const auto& word : words) {
        const auto* found = std::find_if(std::begin(instruments), std::end(instruments), [&](const Instrument& instrument) {
            return juce::StringArray::fromTokens(instrument.words, "|", {}).contains(word);
        });
        if (found != std::end(instruments)) {
            addInstrument(*found);
            // The instrument's own sound belongs to the style: "sax", not only horns.
            if (juce::StringArray { "rhodes", "trumpet", "sax", "saxophone", "congas", "shaker", "marimba", "vibraphone", "vibes", "kalimba" }.contains(word))
                style.add(word);
        } else if (juce::StringArray { "band", "song", "groove", "something", "music", "jam", "rhythm", "backing" }.contains(word)) {
            band = true;
        } else if (! juce::StringArray { "with", "and", "for", "me", "us", "in", "of", "style", "feel", "kind", "type", "player", "players",
                                         "line", "part", "that", "plays", "playing", "like", "another", "it", "live",
                                         "magenta", "sounding", "very", "really", "nice", "cool", "good", "electric", "piano", "section" }.contains(word)) {
            style.add(word);
        } else if (word == "piano" && ! words.contains("electric")) {
            return {};
        } else if (word == "electric" && words.contains("piano")) {
            addInstrument(instruments[3]);
            style.add("electric piano");
        }
    }

    if (names.isEmpty() && band && (style.size() > 0 || words.contains("band") || words.contains("groove")))
        for (const int index : { 0, 2, 3 })
            if (index != 3 || ! words.contains("groove"))
                addInstrument(instruments[index]);

    if (list.isEmpty() || style.size() > 5 || (! asked && style.isEmpty()) || (! asked && style.size() > 3))
        return {};

    const auto feel = join(style);
    auto args = object({ { "players", juce::var(list) }, { "mode", "add" } });
    if (feel.isNotEmpty())
        setProp(args, "feel", feel);
    if (bpm >= 30.0 && bpm <= 300.0)
        setProp(args, "tempo", bpm);

    auto says = "Add Magenta " + listOf(names);
    if (feel.isNotEmpty())
        says << ", " << feel;
    if (bpm > 0.0)
        says << ", at " << plainNumber(bpm) << " BPM";
    auto request = change(says, {}, { { "live.band", args } });
    request.usesMagenta = true;
    request.isGuess = ! asked;
    return request;
}

Request newTrack(const juce::String& s, const SongFacts& facts)
{
    const auto audioTrack = [](const juce::String& name, bool armed) {
        std::vector<PlainRequest::Step> steps { { "track.create", object({ { "name", name }, { "kind", "audio" } }) } };
        if (armed)
            steps.push_back({ "mixer.set", object({ { "trackId", "$new" }, { "arm", true } }) });
        return change("Add an audio track \"" + name + "\"" + (armed ? ", ready to record" : ""),
                      name + (several(name) ? " are " : " is ") + (armed ? "ready. Press R to record." : "there."), std::move(steps));
    };

    if (const auto record = fits(s, "record (?:new )?(vocals?|voice|singing|guitar|bass|piano|keys|sax|violin|percussion|harmony|mic|microphone)")) {
        const auto what = nameWords(record[1])[0];
        return audioTrack(what == "vocal" ? "Vocals" : what == "mic" || what == "microphone" ? "Audio" : capital(record[1]), true);
    }
    if (const auto audio = fits(s, "(?:add |new |create |make )(?:new )?(?:(vocals?|voice|singing|mic|microphone|audio|recording|(?:.+) audio)(?: track)?|(guitar|vocals?|voice) track)")) {
        const auto what = nameWords((audio[1] + audio[2]).replace(" audio", ""))[0];
        return audioTrack(what == "vocal" ? "Vocals" : what == "guitar" ? "Guitar"
                          : juce::StringArray { "mic", "microphone", "audio", "recording" }.contains(what) ? "Audio" : capital(what), true);
    }

    if (const auto sound = fits(s, "(?:add |new |create |make |load )(?:new )?(.+?)(?: track| instrument| sound)?"); sound && facts.findSound)
        if (const auto found = facts.findSound(sound[1])) {
            std::vector<PlainRequest::Step> steps { { "track.create", object({ { "name", found->name }, { "kind", "midi" } }) },
                                                    { "library.loadPatch", object({ { "trackId", "$new" }, { "patchId", found->id } }) } };
            return change("Add an instrument track: " + found->name, found->name + " is ready. Play it on your keyboard, or use this one: View > Musical Typing.",
                          std::move(steps));
        }
    return {};
}

//==============================================================================
Request menuCommand(const juce::String& s, const SongFacts& facts)
{
    struct Phrase { const char* pattern; const char* command; const char* says; };
    static const Phrase phrases[] {
        { "play|start|start playing|play it|play song|hit play", "kantus.transport.togglePlay", "Play" },
        { "stop|pause|stop playing|stop it", "kantus.transport.stop", "Stop" },
        { "record|start recording|rec|hit record", "kantus.transport.toggleRecord", "Record" },
        { "undo|undo that|undo it|take that back|take it back|go back one step", "kantus.edit.undo", "Undo" },
        { "redo|redo that|redo it", "kantus.edit.redo", "Redo" },
        { "save|save it|save song|save this", "kantus.file.save", "Save the song" },
        { "new song|start new song|start over", "kantus.file.newProject", "Start a new song" },
        { "open|open song|open another song|load song", "kantus.file.openProject", "Open a song" },
        { "import|import audio|import file|import midi|add file|open file", "kantus.file.import", "Import audio or MIDI" },
        { "bounce|bounce it|bounce song|export|export it|export song|render|render it|render song|make wav|save as wav", "kantus.file.exportWav", "Bounce the song" },
        { "mp3|make mp3|quick mp3|bounce mp3|export mp3|bounce to mp3|export to mp3|save as mp3|send me mp3", "kantus.file.roughMix", "Make a quick MP3 of the song" },
        { "master|master it|master song|master this|finish song|make song louder|make everything louder", "kantus.mix.finishSong", "Balance and master the song" },
        { "balance|balance levels|balance mix|balance it|level tracks|mix it|mix song", "kantus.mix.finishSong", "Balance and master the song" },
        { "tune|tune up|tune guitar|tune bass|tuner|open tuner", "kantus.view.toggleTuner", "Open the tuner" },
        { "hum|hum song|hum it|hum tune|hum melody|i have tune|i have melody|i have idea|i have song idea|let me hum", "kantus.record.sketch", "Hum a song" },
        { "jam|jam with me|start jam|start jamming|open jam", "kantus.komites.jam", "Jam with Magenta" },
        { "split stems|split into stems|separate stems|remove vocals|take out vocals|take vocals out|split audio|separate vocals", "kantus.mix.separateStems", "Split the audio into stems" },
        { "keep that|keep it|keep what i played|keep what i just played|capture that|capture it|save that take", "kantus.record.captureLastTake", "Keep what you just played" },
        { "try another|try another version|another version|another 1|different 1|something else|try something else", "kantus.komites.vary", "Try another version" },
        { "change sound|change its sound|other sound|another sound|different sound|try another sound|show sounds|sounds", "kantus.komites.sound", "Change the sound of the Magenta track" },
        { "new pattern|add pattern|make pattern|drum pattern|add drum pattern|new drum pattern|make drum pattern|step sequencer|open step sequencer|drum grid|drum machine|program drums|write drums", "kantus.pattern.new", "Make a new pattern" },
        { "rewind", "kantus.navigate.returnToStart", "Go to the start" },
        { "audio settings|sound settings|midi settings|change audio interface", "kantus.window.audioMidiSettings", "Open the audio settings" },
        { "no sound|i hear nothing|i cant hear anything|there is no sound|why is there no sound", "kantus.window.audioMidiSettings", "Check the audio settings" },
        { "show mixer|open mixer|hide mixer|close mixer", "kantus.view.toggleMixer", "Show or hide the mixer" },
        { "show library|open library|hide library|close library", "kantus.view.toggleLibrary", "Show or hide the Library" },
        { "show piano roll|open piano roll|close piano roll|edit notes", "kantus.view.togglePianoRoll", "Show or hide the piano roll" },
        { "add comment|leave comment|leave note|write comment", "kantus.comment.addAtSelection", "Add a comment here" },
        { "shortcuts|show shortcuts|keyboard shortcuts|which keys are there", "kantus.help.keyboardShortcuts", "Show the shortcuts" },
        { "rehearse|let me rehearse|practise|practice", "kantus.record.rehearse", "Rehearse the cycle" },
    };

    for (const auto& phrase : phrases)
        if (juce::StringArray::fromTokens(phrase.pattern, "|", {}).contains(s))
            return action(phrase.says, { { phrase.command, {}, true } });

    if (const auto click = fits(s, "(?:turn |switch )?(?:(on|off) )?(?:metronome|click|click track)(?: (on|off))?")) {
        const auto wanted = click[1] + click[2];
        if (wanted == "on" || wanted == "off")
            return (wanted == "on") != facts.metronomeOn
                       ? Request(action(wanted == "on" ? "Turn the metronome on" : "Turn the metronome off", { { "kantus.transport.toggleMetronome", {}, true } }))
                       : Request();
    }
    return {};
}

/** The kind of instrument on a track: the player's, or that of the sound it was given. */
juce::String whatItPlays(AudioSession& session, te::AudioTrack& track)
{
    if (auto* players = session.getKomitesController())
        if (const auto state = players->getState(track)) {
            const auto* preset = komites::KomitesPresets::find(state->presetId);
            return (preset != nullptr ? juce::String(preset->family) + " " : juce::String()) + (state->role == "other" ? juce::String() : state->role);
        }
    const auto sound = PatchLibrary::soundOnTrack(track);
    const auto* patch = sound.isNotEmpty() ? PatchLibrary::shared().findPatch(sound) : nullptr;
    return patch != nullptr ? patch->category + " " + patch->subcategory : juce::String();
}

void addWhatPlaysWhere(AudioSession& session, SongFacts& facts)
{
    if (facts.sections.empty())
        return;

    auto& edit = session.getEdit();
    auto& project = session.getProjectController();
    const auto markers = MarkerController::getSectionMarkers(edit);
    std::size_t index = 0;

    for (auto* track : te::getAudioTracks(edit)) {
        if (track == nullptr)
            continue;
        auto& entry = facts.tracks[index++];
        entry.inSections.resize(facts.sections.size());
        entry.live = entry.player && project.isTrackMonitoring(*track);
        const auto mark = [&](double startBeat, double endBeat, bool sounds) {
            for (std::size_t i = 0; i < facts.sections.size(); ++i)
                if (std::min(endBeat, facts.sections[i].endBeat) - std::max(startBeat, facts.sections[i].startBeat) > 0.01) {
                    entry.inSections[i].hasMusic = true;
                    entry.inSections[i].sounds = entry.inSections[i].sounds || sounds;
                }
        };

        for (auto* clip : track->getClips())
            if (clip != nullptr && ! ProjectController::isTakeCompClip(*clip))
                mark(edit.tempoSequence.toBeats(clip->getPosition().getStart()).inBeats(),
                     edit.tempoSequence.toBeats(clip->getPosition().getEnd()).inBeats(), ! clip->isMuted());
        for (const auto& folder : project.getTakeFolders(*track)) {
            for (const auto& take : folder.takes)
                mark(take.startBeat, take.startBeat + take.lengthBeats, false);
            for (const auto& segment : folder.compSegments)
                mark(segment.startBeat, segment.endBeat, true);
        }

        if (! entry.player)
            continue;
        const auto state = komites::KomitesController::PlayerState::fromValueTree(
            track->state.getChildWithName(komites::KomitesController::kStateNode));
        for (std::size_t i = 0; i < markers.size() && i < entry.inSections.size(); ++i) {
            entry.inSections[i].energy = komites::KomitesController::energyAt(state, markers[i]);
            for (const auto& section : state.sections)
                if (section.markerId == markers[i].markerId)
                    entry.inSections[i].rests = section.tacet;
        }
    }
}

} // namespace

//==============================================================================
SongFacts SongFacts::of(AudioSession& session, const juce::String& selectedTrackId)
{
    SongFacts facts;
    auto& edit = session.getEdit();
    const auto& sequence = edit.tempoSequence;
    facts.selectedTrackId = selectedTrackId;
    facts.playheadBeat = sequence.toBeats(edit.getTransport().getPosition()).inBeats();
    for (int i = 0; i < sequence.getNumTempos(); ++i)
        if (const double from = sequence.getTempo(i)->getStartBeat().inBeats(); from <= facts.playheadBeat + 0.001) {
            facts.tempo = sequence.getTempo(i)->getBpm();
            facts.tempoIndex = i;
            facts.tempoFromBar = tempoGrid::barNumberForBeat(sequence, from + 0.001);
        }
    facts.metronomeOn = session.isMetronomeEnabled();
    if (const auto* writer = session.getPartWriter())
        facts.magentaWrites = writer->canWrite();
    facts.cycleOn = edit.getTransport().looping;
    if (facts.cycleOn) {
        const auto range = edit.getTransport().getLoopRange();
        facts.cycleStartBeat = sequence.toBeats(range.getStart()).inBeats();
        facts.cycleEndBeat = sequence.toBeats(range.getEnd()).inBeats();
    }

    for (auto* track : te::getAudioTracks(edit)) {
        if (track == nullptr)
            continue;
        Track entry;
        entry.id = track->itemID.toString();
        entry.name = track->getName();
        entry.player = komites::KomitesController::isPlayerTrack(*track);
        entry.muted = track->isMuted(false);
        entry.soloed = track->isSolo(false);
        if (auto* volume = track->getVolumePlugin()) {
            entry.volumeDb = volume->getVolumeDb();
            entry.pan = volume->getPan();
        }
        entry.plays = whatItPlays(session, *track);
        facts.tracks.push_back(std::move(entry));
    }

    for (const auto& marker : MarkerController::getSectionMarkers(edit))
        facts.sections.push_back({ marker.markerId, marker.name, marker.startBeat, marker.startBeat + marker.lengthBeats });
    addWhatPlaysWhere(session, facts);

    const auto chordRow = ChordController::lastRow(edit);
    facts.chordRowBeat = chordRow.first;
    facts.nextChordBeat = chordRow.second;
    auto& controller = session.getProjectController();
    for (const auto* track : te::getAudioTracks(edit)) {
        for (const auto* clip : track->getClips())
            if (! ProjectController::isTakeCompClip(*clip))
                facts.musicEndBeat = juce::jmax(facts.musicEndBeat, sequence.toBeats(clip->getPosition().getEnd()).inBeats());
        for (const auto& folder : controller.getTakeFolders(*track))
            facts.musicEndBeat = juce::jmax(facts.musicEndBeat, folder.endBeat);
    }
    facts.hasMusic = [&edit, &controller](double from, double to) { return ArrangementController::hasMusic(edit, controller, from, to); };
    facts.beatsPerBar = juce::jmax(1.0, tempoGrid::beatForBarNumber(sequence, 2) - tempoGrid::beatForBarNumber(sequence, 1));

    facts.beatForBar = [&sequence](int bar) { return tempoGrid::beatForBarNumber(sequence, bar); };
    facts.barForBeat = [&sequence](double beat) { return tempoGrid::barNumberForBeat(sequence, beat); };
    facts.findSound = [](const juce::String& words) -> std::optional<Sound> {
        const auto wanted = nameWords(words);
        const PatchInfo* best = nullptr;
        int bestScore = 0;
        for (const auto& patch : PatchLibrary::shared().allPatches()) {
            if (patch.trackType == "audio")
                continue;
            const auto name = nameWords(patch.name);
            auto wide = name;
            wide.addArray(nameWords(patch.category));
            wide.addArray(nameWords(patch.subcategory));
            const int score = containsAll(name, wanted) ? 100 - name.size() : containsAll(wide, wanted) ? 50 - name.size() : 0;
            if (score > bestScore) {
                bestScore = score;
                best = &patch;
            }
        }
        return best != nullptr ? std::optional<Sound>(Sound { best->id, best->name }) : std::nullopt;
    };
    return facts;
}

std::optional<PlainRequest> PlainRequest::understand(const juce::String& words, const SongFacts& facts)
{
    const auto typed = words.trim();
    if (typed.isEmpty() || typed.length() > 120)
        return {};
    const auto s = readable(typed);
    if (s.isEmpty())
        return {};

    // From the narrowest to the widest reading.
    if (auto request = menuCommand(s, facts))
        return request;
    if (auto request = tempo(s, facts))
        return request;
    if (auto request = timeSignature(s))
        return request;
    if (auto request = copyBars(s, facts))
        return request;
    if (auto request = repeatChords(s, facts))
        return request;
    if (auto request = chords(typed, facts))
        return request;
    if (auto request = loop(s, facts))
        return request;
    if (auto request = effect(s, facts))
        return request;
    if (auto request = section(s, facts))
        return request;
    if (auto request = arrange(s, facts))
        return request;
    if (auto request = whoPlays(typed, s, facts))
        return request;
    if (auto request = pan(s, facts))
        return request;
    if (auto request = muteOrSolo(s, facts))
        return request;
    if (auto request = loudness(s, facts))
        return request;
    if (auto request = goSomewhere(s, facts))
        return request;
    if (auto request = otherSound(s, facts))
        return request;
    if (auto request = rename(typed, s, facts))
        return request;
    if (auto request = newTrack(s, SongFacts()))
        return request;
    if (auto request = players(s, facts))
        return request;
    return newTrack(s, facts);
}

juce::String PlainRequest::run(AudioSession& session, const std::function<bool(const juce::String&)>& runMenuCommand) const
{
    auto& edit = session.getEdit();
    const bool changesSong = undoName.isNotEmpty();
    std::unique_ptr<undo::BatchScope> batch;
    if (changesSong) {
        undo::beginBatchTransaction(edit, undoName);
        batch = std::make_unique<undo::BatchScope>();
    }

    juce::String problem;
    juce::var made;
    for (const auto& step : steps) {
        if (step.isMenuCommand) {
            if (runMenuCommand == nullptr || ! runMenuCommand(step.id))
                problem = "This does not work right now.";
        } else {
            auto args = step.args.clone();
            for (const auto* id : { "trackId", "markerId" })
                if (args[id].toString() == "$new")
                    setProp(args, id, made);
            CommandService service(session);
            const auto result = service.execute(step.id, args, {}, std::nullopt, false, true);
            if (result.status == "rejected" || result.status == "needs_confirmation")
                problem = result.errorMessage.isNotEmpty() ? result.errorMessage : juce::String("This does not work right now.");
            if (step.id == "track.create")
                made = result.readback["trackId"];
            else if (step.id == "section.insert")
                made = result.readback["markerId"];
        }
        if (problem.isNotEmpty())
            break;
    }

    batch.reset();
    if (changesSong) {
        if (problem.isNotEmpty())
            session.getProjectController().undoCurrentTransactionOnly();
        undo::beginUnnamedTransaction(edit);
    }
    return problem;
}

juce::StringArray PlainRequest::examplesFor(const SongFacts& facts, int howMany, int turn)
{
    juce::StringArray wanted;
    const auto canDo = [&facts](const juce::String& words) {
        const auto request = understand(words, facts);
        return request.has_value() && ! request->nothingToDo;
    };

    if (facts.tracks.empty()) {
        wanted = { "Make me a chill beat", "A slow funk groove at 92 BPM", "Chords Am F C G", "Record vocals", "Tempo 92", "Add a piano", "Let me hum a tune" };
    } else {
        const auto sounds = [](const Track& track, std::size_t place) { return place < track.inSections.size() && track.inSections[place].sounds; };
        const auto isShort = [](const juce::String& name) { return name.isNotEmpty() && name.length() <= 24; };
        const auto firstOf = [&](const std::function<bool(const Track&)>& matches) -> juce::String {
            for (const auto& track : facts.tracks)
                if (isShort(track.name) && matches(track))
                    return track.name;
            return {};
        };
        const auto named = [&](const Section& section) {
            return (section.name.containsAnyOf("0123456789") ? "" : "the ") + section.name;
        };
        const auto player = firstOf([](const Track& track) { return track.player; });
        const auto recording = firstOf([](const Track& track) { return ! track.player; });
        const auto anyone = recording.isNotEmpty() ? recording : player;

        if (player.isEmpty() && anyone.isNotEmpty())
            wanted.add("Add a bass that follows " + anyone);

        // Who could rest, where others go on: from the start of the song.
        for (std::size_t place = 0; place < facts.sections.size() && wanted.size() < 2; ++place) {
            const auto playing = std::count_if(facts.tracks.begin(), facts.tracks.end(), [&](const Track& track) { return sounds(track, place); });
            const auto who = firstOf([&](const Track& track) { return sounds(track, place); });
            if (playing > 1 && who.isNotEmpty() && isShort(facts.sections[place].name)) {
                wanted.add("No " + who + " in " + named(facts.sections[place]));
                break;
            }
        }
        // Bigger where it can still grow, from the end of the song, where choruses are.
        juce::String size;
        for (const auto* way : { "bigger", "calmer" })
            for (auto section = facts.sections.rbegin(); section != facts.sections.rend() && size.isEmpty(); ++section)
                if (const auto words = "Make " + named(*section) + " " + way; isShort(section->name) && canDo(words))
                    size = words;
        if (size.isNotEmpty())
            wanted.add(size);
        if (facts.sections.empty())
            wanted.add("The verse starts here");
        if (facts.nextChordBeat <= 0.0)
            wanted.add("Chords Am F C G");
        if (anyone.isNotEmpty()) {
            wanted.add(anyone + " a bit louder");
            wanted.add("Add reverb to " + anyone);
        }
        if (! facts.sections.empty()) {
            wanted.add("Loop " + named(facts.sections.front()));
            wanted.add("Copy " + named(facts.sections.back()) + " to the end");
        } else {
            wanted.add("Loop bars 1 to 4");
        }
        wanted.add("Tempo " + plainNumber(std::round(facts.tempo) + 4.0));
        wanted.add("Master my song");
    }

    juce::StringArray works;
    for (const auto& words : wanted)
        if (canDo(words))
            works.addIfNotAlreadyThere(words);

    constexpr int alwaysThere = 2;
    juce::StringArray result;
    for (int i = 0; i < works.size() && result.size() < howMany; ++i) {
        const int others = works.size() - alwaysThere;
        result.add(works[i < alwaysThere || others <= 0 ? i : alwaysThere + (i - alwaysThere + turn * juce::jmax(1, howMany - alwaysThere)) % others]);
    }
    return result;
}

} // namespace kantus
