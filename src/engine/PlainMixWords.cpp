#include "engine/PlainReaders.h"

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

/** Plain requests about how it sounds: louder, wider, warmer, wetter, fading out. */
namespace kantus::plain {

using commands::setProp;

namespace {

bool isLittle(const juce::String& amount) { return juce::StringArray { "bit", "little", "slightly", "touch", "tiny bit" }.contains(amount); }

/** Louder or quieter, by how much, and who. */
struct Louder {
    juce::String target;
    double byDb = 0.0; ///< below zero for quieter
};

std::optional<Louder> louderWords(const juce::String& s)
{
    static const juce::String amounts = "(?: (bit|little|lot))?(?: by)?(?: (\\d+(?:\\.\\d+)?)(?: db)?)?";
    static const auto after = "(?:make |turn |bring |put |push |pull |let |have )?(.+?) (?:be |play |get )?(?:(bit|little|slightly|much|lot|way|too) )?(?:(?:by )?(\\d+(?:\\.\\d+)?) db )?"
                              "(louder|quieter|softer|up|down|loud|quiet|soft)" + amounts;
    static const auto before = "(turn up|turn down|bring up|bring down|raise|lower|more|less) (.+?)" + amounts;
    juce::String target, way, amount, number;

    if (const auto lost = fits(s, "(?:i )?(?:cant|cannot|can not|can hardly|can barely|dont) (?:really |even )?hear (.+?)(?: enough| well| properly)?"))
        return Louder { lost[1], 3.0 };

    if (const auto a = fits(s, after)) {
        const bool complaint = a[2] == "too";
        if (complaint == (a[4] == "loud" || a[4] == "quiet" || a[4] == "soft")) {
            target = replaceAll(a[1], " (is|are)$", "");
            way = complaint ? (a[4] == "loud" ? "down" : "up") : a[4];
            amount = (complaint ? juce::String() : a[2]) + a[5];
            number = a.has(3) ? a[3] : a[6];
        }
    }
    if (target.isEmpty())
        if (const auto b = fits(s, before)) {
            way = b[1].endsWith("up") || b[1] == "raise" || b[1] == "more" ? "up" : "down";
            target = b[2];
            amount = b[3];
            number = b[4];
        }

    const double by = number.isNotEmpty() ? number.getDoubleValue() : isLittle(amount) ? 1.5 : amount.isNotEmpty() ? 6.0 : 3.0;
    if (target.isEmpty() || by <= 0.0 || by > 40.0)
        return {};
    return Louder { target, way == "louder" || way == "up" ? by : -by };
}

juce::String louderText(double byDb) { return plainNumber(std::abs(byDb)) + " dB " + (byDb > 0.0 ? "louder" : "quieter"); }

} // namespace

/** The fader of the Stereo Out: "master volume -3", "turn the master down". */
static Request masterVolume(const juce::String& s, const SongFacts& facts)
{
    const juce::String who = "(?:master|main|output|stereo out)(?: (?:volume|fader|level))?";
    double to = 0.0;
    if (const auto exact = fits(s, ("(?:set |put |turn )?" + who + "(?: to| at)? (minus |-)?(\\d+(?:\\.\\d+)?)(?: db)?").toRawUTF8()))
        to = (exact.has(1) ? -1.0 : 1.0) * exact[2].getDoubleValue();
    else if (const auto louder = louderWords(s); louder.has_value() && fits(louder->target, who.toRawUTF8()))
        to = facts.masterVolumeDb + louder->byDb;
    else
        return {};

    if (facts.songFades)
        return nothingToDo("The song's volume is drawn along the song. Say \"make the whole song quieter\" to move all of it.");
    to = juce::jlimit(-60.0, 6.0, to);
    const auto text = plainNumber(to) + " dB";
    return change("Set the master volume to " + text, "The master volume is at " + text + ".",
                  { { "mixer.set", object({ { "trackId", "master" }, { "volumeDb", to } }) } });
}

Request loudness(const juce::String& s, const SongFacts& facts)
{
    if (auto master = masterVolume(s, facts))
        return master;

    if (const auto to = fits(s, "(?:set |put )?(.+?)(?: volume| fader| level)?(?: to| at) (minus |-)?(\\d+(?:\\.\\d+)?) db")) {
        const auto tracks = Finder(facts).tracksFor(to[1]);
        const double level = (to.has(2) ? -1.0 : 1.0) * to[3].getDoubleValue();
        if (tracks.size() != 1 || level > 12.0)
            return {};
        const auto text = plainNumber(level) + " dB";
        return change("Set " + tracks[0].name + " to " + text, tracks[0].name + (several(tracks) ? " are at " : " is at ") + text + ".",
                      { { "mixer.set", object({ { "trackId", tracks[0].id }, { "volumeDb", level } }) } });
    }

    const auto louder = louderWords(s);
    if (! louder.has_value())
        return {};
    const auto text = louderText(louder->byDb);

    // Everything down is one knob. Everything up is what mastering is for.
    if (isWholeSong(louder->target)) {
        if (louder->byDb > 0.0)
            return {};
        return change("Make the whole song " + text, "The whole song is " + text + ".",
                      { { "mixer.setTrim", object({ { "master", true }, { "trimDb", juce::jlimit(-24.0, 24.0, facts.masterTrimDb + louder->byDb) } }) } });
    }

    const auto tracks = Finder(facts).tracksFor(louder->target);
    if (tracks.empty())
        return {};
    std::vector<PlainRequest::Step> steps;
    for (const auto& track : tracks) {
        // Where the volume is drawn along the song, the fader follows the drawing.
        if (track.volumeDrawn)
            steps.push_back({ "mixer.setTrim", object({ { "trackId", track.id }, { "trimDb", juce::jlimit(-24.0, 24.0, track.trimDb + louder->byDb) } }) });
        else
            steps.push_back({ "mixer.set", object({ { "trackId", track.id }, { "volumeDb", juce::jlimit(-100.0, 12.0, track.volumeDb + louder->byDb) } }) });
    }
    const auto names = listOf(namesOf(tracks));
    return change("Make " + names + " " + text, names + areOrIs(tracks) + text + ".", std::move(steps));
}

Request loudnessInSections(const juce::String& s, const SongFacts& facts)
{
    if (facts.sections.empty())
        return {};
    juce::String words = s, where;
    if (const auto split = fits(s, "(.+) (?:in|during|for|at|through) (.+)")) {
        words = split[1];
        where = split[2];
    }
    const auto louder = louderWords(words);
    if (! louder.has_value())
        return {};

    // "Make the chorus louder" is everyone in it.
    const bool everyone = where.isEmpty() || isWholeSong(louder->target);
    const auto places = placesFor(where.isEmpty() ? louder->target : where, facts);
    const auto tracks = everyone ? std::vector<Track> {} : Finder(facts).tracksFor(louder->target);
    if (places.empty() || (! everyone && tracks.empty()) || (where.isEmpty() && ! Finder(facts).tracksFor(louder->target).empty()))
        return {};

    std::vector<PlainRequest::Step> steps;
    for (const auto place : places) {
        const auto args = object({ { "markerId", facts.sections[place].id }, { "byDb", louder->byDb } });
        if (everyone)
            steps.push_back({ "level.change", args });
        for (const auto& track : tracks) {
            auto own = args.clone();
            setProp(own, "trackId", track.id);
            steps.push_back({ "level.change", own });
        }
    }
    const auto text = louderText(louder->byDb);
    if (everyone)
        return change("Make " + sectionNames(places, facts) + " " + text, capital(theSections(places, facts)) + (places.size() > 1 ? " are " : " is ") + text + " now.",
                      std::move(steps));
    const auto names = listOf(namesOf(tracks));
    return change("Make " + names + " " + text + " in " + sectionNames(places, facts), names + areOrIs(tracks) + text + " in " + theSections(places, facts) + " now.",
                  std::move(steps));
}

Request fade(const juce::String& s, const SongFacts& facts)
{
    // One volume all along again.
    if (const auto flat = fits(s, "(?:(?:no|remove|delete|undo|clear|get rid of|take off|take away|take out|without) (?:all |every |any )?(?:fades?(?: ?(?:in|out)s?)?|volume (?:curves?|automation|changes))"
                                  "|take (?:fades?(?: ?(?:in|out))?) (?:off|away|out)|(?:dont|do not) fade(?: (?:in|out))?|flatten volume)"
                                  "(?: (?:at|in|over|during) (?:end|start|beginning))?(?: (?:of|on|from|off|in|for|to))?(?: (.+))?")) {
        const auto who = flat[1];
        const bool song = who.isEmpty() ? facts.songFades : isWholeSong(who);
        if (song)
            return facts.songFades ? change("Take the fades off the song", "The song has one volume all along now.", { { "level.flat", object({}) } })
                                   : Request(nothingToDo("The song has no fades."));
        const auto tracks = Finder(facts).tracksFor(who.isEmpty() ? juce::String("it") : who);
        std::vector<PlainRequest::Step> steps;
        std::vector<Track> drawn;
        for (const auto& track : tracks)
            if (track.volumeDrawn) {
                steps.push_back({ "level.flat", object({ { "trackId", track.id } }) });
                drawn.push_back(track);
            }
        if (steps.empty())
            return tracks.empty() ? (who.isEmpty() ? Request(nothingToDo("The song has no fades.")) : Request())
                                  : Request(nothingToDo(listOf(namesOf(tracks)) + (several(tracks) ? " have" : " has") + " one volume all along already."));
        const auto names = listOf(namesOf(drawn));
        return change("Take the volume curve off " + names, names + (several(drawn) ? " have" : " has") + " one volume all along now.", std::move(steps));
    }

    if (! s.contains("fade"))
        return {};
    const auto caught = fits(s, "(?:(?:add|do|make|let|have|put|end|finish|start|begin) )?(?:(?:song|with) )?(?:(.+?) )??fades? (?:(.+?) )??(in|out)(?: (.+))?");
    if (! caught)
        return {};
    auto who = (caught[1] + " " + caught[2]).trim();
    auto where = caught[4];
    const Finder finder(facts);
    if (const auto placed = fits(where, "(?:(?:of |on |to )?(.+?) )??(?:at|over|in|during|for|across|through) (.+)")) {
        if (placed.has(1))
            who = placed[1];
        where = placed[2];
    } else if (where.isNotEmpty()) {
        const auto named = replaceAll(where, "^(of|on|to) ", "");
        if (isWholeSong(named) || ! finder.tracksFor(named).empty()) {
            who = named;
            where.clear();
        }
    }

    const bool in = caught[3] == "in";
    const bool song = who.isEmpty() || who == "it" || isWholeSong(who);
    const auto tracks = song ? std::vector<Track> {} : finder.tracksFor(who);
    if (! song && tracks.size() != 1)
        return {};
    const auto name = song ? juce::String("the song") : tracks[0].name;

    auto args = object({ { "direction", in ? "in" : "out" } });
    if (! song)
        setProp(args, "trackId", tracks[0].id);
    juce::String there;

    const auto bars = fits(where, "(?:(first|last) )?(\\d+) bars?(?: of song)?");
    const auto range = fits(where, "bars? (\\d+) (?:to|and) (?:bar )?(\\d+)");
    // A fade at the end is over the last bars, not over all of the last section.
    const bool atTheEnd = static_cast<bool>(fits(where, "(?:very )?end(?: of song)?"));
    const auto places = where.isEmpty() || bars || range || atTheEnd ? std::vector<std::size_t> {} : placesFor(where, facts);
    if (juce::StringArray { "start", "beginning", "end", "very end", "ending", "end of song", "start of song", "beginning of song" }.contains(where) && places.size() != 1)
        where.clear();
    // "At the start" is the first bars, not the whole first section.
    const bool edge = juce::StringArray { "start", "beginning", "start of song", "beginning of song" }.contains(where);

    if (places.size() == 1 && ! edge) {
        setProp(args, "markerId", facts.sections[places[0]].id);
        there = theSections(places, facts);
    } else if (range) {
        const int first = range[1].getIntValue(), last = range[2].getIntValue();
        if (first < 1 || last < first || last > 9999)
            return {};
        setProp(args, "startBeat", facts.beatForBar(first));
        setProp(args, "endBeat", facts.beatForBar(last + 1));
        there = barsText(first, last);
    } else if (where.isEmpty() || edge || bars) {
        const double start = song ? 0.0 : tracks[0].startBeat, end = song ? facts.musicEndBeat : tracks[0].endBeat;
        if (end <= start + 0.01)
            return nothingToDo("There is nothing to fade " + juce::String(in ? "in" : "out") + " yet.");
        const int firstBar = facts.barForBeat(start + 0.001), lastBar = facts.barForBeat(end - 0.01);
        const int length = juce::jlimit(1, lastBar - firstBar + 1, bars ? bars[2].getIntValue() : 4);
        const int from = in ? firstBar : lastBar - length + 1, to = from + length - 1;
        setProp(args, "startBeat", facts.beatForBar(from));
        setProp(args, "endBeat", facts.beatForBar(to + 1));
        there = barsText(from, to);
    } else {
        return {};
    }
    const juce::String way = in ? " in" : " out";
    return change("Fade" + way + " " + name + " over " + there, capital(name) + (! song && several(tracks) ? " fade" : " fades") + way + " over " + there + " now.",
                  { { "level.fade", args } });
}

//==============================================================================
namespace {

struct EffectWords {
    const char* words;
    const char* name;    ///< in a sentence
    const char* command; ///< what effect.amount calls it
    const char* type;
};

const EffectWords kAmounts[] {
    { "reverb|space|room|hall", "reverb", "reverb", StudioReverbPlugin::xmlTypeName },
    { "echo|echoes|delay", "echo", "echo", TapeDelayPlugin::xmlTypeName },
    { "chorus effect", "chorus", "chorus", StudioModulationPlugin::xmlTypeName },
    { "distortion|drive|overdrive|saturation|grit|fuzz", "drive", "drive", StudioDrivePlugin::xmlTypeName },
    { "compression|compressor", "compression", "compression", ChannelDynamicsPlugin::xmlTypeName },
};

} // namespace

Request effectAmount(const juce::String& s, const SongFacts& facts)
{
    const EffectWords* effect = nullptr;
    juce::String amount, target;

    if (const auto pressed = fits(s, "(?:compress|squash|squeeze) (.+?)(?: (?:bit|little|lot|more|harder))*")) {
        effect = &kAmounts[4];
        amount = "more";
        target = pressed[1];
    } else if (const auto wet = fits(s, "(?:make )?(.+?) (?:(?:is|are|sounds|sound) )?(?:(?:bit|little|much|lot|way) )?(drier|dryer|wetter|dry|too wet|too dry)")) {
        effect = &kAmounts[0];
        amount = wet[2] == "dry" ? "none" : wet[2] == "wetter" || wet[2] == "too dry" ? "more" : "less";
        target = wet[1];
    } else if (const auto first = fits(s, "(?:make )?(drier|dryer|wetter|dry) (.+)")) {
        effect = &kAmounts[0];
        amount = first[1] == "wetter" ? "more" : first[1] == "dry" ? "none" : "less";
        target = first[2];
    }
    for (const auto& one : kAmounts) {
        if (effect != nullptr)
            break;
        const auto words = "(?:" + juce::String(one.words) + ")";
        static const juce::String little = "(?:(?:bit|little|lot|lots|much|way|of|even) )*";
        const auto on = juce::String("(?: (?:to|on|for|in|from|off|of|onto)+ (.+))?");
        if (const auto more = fits(s, "(?:add |give |put |use |with |make )?" + little + "(more|less) " + words + on)) {
            amount = more[1];
            target = more[2];
        } else if (const auto turned = fits(s, "(?:turn|bring) (?:(up|down) " + words + "|" + words + " (up|down))" + on)) {
            amount = (turned[1] + turned[2]) == "up" ? "more" : "less";
            target = turned[3];
        } else if (const auto off = fits(s, "(?:no|remove|delete|take off|take out|take away|lose|without|get rid of|turn off|kill|stop) (?:all )?" + words + on)) {
            amount = "none";
            target = off[1];
        } else if (const auto away = fits(s, "(?:take|turn) " + words + " (?:off|out|away)" + on)) {
            amount = "none";
            target = away[1];
        } else if (const auto off = fits(s, "(?:take|get|pull) (?:all )?" + words + " (?:off of|off|out of|away from|from) (.+)")) {
            amount = "none";
            target = off[1];
        } else if (const auto much = fits(s, "(?:there is |theres |has )?too much " + words + on)) {
            amount = "less";
            target = much[1];
        } else if (const auto has = fits(s, "(.+?) (?:has|have) too much " + words)) {
            amount = "less";
            target = has[1];
        } else {
            continue;
        }
        effect = &one;
    }
    if (effect == nullptr)
        return {};

    const auto tracks = Finder(facts).tracksFor(target.isEmpty() ? juce::String("it") : target);
    if (tracks.empty())
        return {};
    const auto has = [effect](const Track& track) { return track.effects.contains(effect->type); };
    const auto names = listOf(namesOf(tracks));
    const juce::String name = effect->name;
    const auto have = juce::String(several(tracks) ? " have " : " has ");

    std::vector<PlainRequest::Step> steps;
    bool adds = true;
    for (const auto& track : tracks) {
        // It may come through a bus, for others as well.
        if (! has(track) && track.hasSends && name != "compression")
            return {};
        adds = adds && ! has(track);
        if (has(track) || amount == "more")
            steps.push_back({ "effect.amount", object({ { "trackId", track.id }, { "effect", effect->command }, { "amount", amount } }) });
    }
    if (steps.empty())
        return nothingToDo(names + have + "no " + name + ".");
    if (amount == "more" && adds)
        return change("Add " + name + " to " + names, names + have + name + " now.", std::move(steps));
    if (amount == "none")
        return change("Take the " + name + " off " + names, names + have + "no " + name + " now.", std::move(steps));
    return change(capital(amount) + " " + name + " on " + names, names + have + amount + " " + name + " now.", std::move(steps));
}

Request tone(const juce::String& s, const SongFacts& facts)
{
    struct Tone {
        const char* to;      ///< what tone.change calls it
        const char* says;    ///< "Make the bass warmer"
        const char* words;   ///< what people ask for
        const char* faults;  ///< what people complain about
    };
    static const Tone tones[] {
        { "brighter", "brighter", "brighter|crisper|airier|shinier|more bright|more crisp|more airy|less dull|less dark", "dark|dull|muffled" },
        { "darker", "darker", "darker|duller|mellower|more mellow|less bright", "bright" },
        { "warmer", "warmer", "warmer|more warm|less cold|less sterile", "cold|sterile" },
        { "fuller", "fuller", "fuller|fatter|thicker|beefier|deeper|more full|more fat|less thin", "thin|tinny|weak" },
        { "thinner", "thinner", "thinner|leaner|less fat|less thick", "fat|thick" },
        { "clearer", "clearer", "clearer|cleaner|more clear|more present|more defined|cut through|cut through more|stand out|stand out more", "unclear|buried" },
        { "less_muddy", "less muddy", "less muddy|less cloudy|less murky", "muddy|cloudy|murky" },
        { "less_boomy", "less boomy", "less boomy|less heavy|less rumbly", "boomy|bassy|rumbly" },
        { "less_boxy", "less boxy", "less boxy|less nasal|less honky", "boxy|nasal|honky" },
        { "less_harsh", "less harsh", "less harsh|less sharp|less shrill|less piercing|less sibilant|smoother", "harsh|sharp|shrill|piercing|sibilant" },
    };
    struct Range {
        const char* words;
        const char* more;
        const char* less;
    };
    static const Range ranges[] {
        { "bass|low|lows|low end|low frequencies|bottom|bottom end|sub|sub bass|body|weight", "fuller", "less_boomy" },
        { "treble|high|highs|high end|high frequencies|top|top end|air|sparkle|brightness|shine", "brighter", "darker" },
        { "presence|clarity|definition", "clearer", nullptr },
        { "warmth", "warmer", nullptr },
        { "mid|mids|midrange|middle|mud", nullptr, "less_muddy" },
        { "sharpness|harshness|sibilance", nullptr, "less_harsh" },
    };

    juce::String to, says, target, amount;
    static const juce::String much = "(?:(bit|little|slightly|lot|much|way) )?";
    for (const auto& one : tones) {
        if (const auto asked = fits(s, "(?:make |let |have )?(.+?) (?:sound |be |feel )?" + much + "(?:" + one.words + ")")) {
            target = asked[1];
            amount = asked[2];
        } else if (const auto fault = fits(s, "(.+?) (?:is|are|sounds?|feels?) (?:(bit|little|much|way) )?(?:(?:too|very|so) )?(?:" + juce::String(one.faults) + ")")) {
            target = fault[1];
            amount = fault[2];
        } else {
            continue;
        }
        to = one.to;
        says = one.says;
        break;
    }

    if (to.isEmpty() && (fits(s, "(?:(?:cut|remove|take out|take away|roll off|filter out|filter|clean up|get rid of|lose) )?(?:all )?"
                                 "(?:rumble|low cut|high pass|lows|low end|low frequencies|sub|sub bass|bass)(?: .*)?")
                         || s.startsWith("high pass ") || s.startsWith("low cut "))) {
        const auto asked = fits(s, "(?:(cut|remove|take out|take away|roll off|filter out|filter|clean up|get rid of|lose|high pass|low cut) )?(?:all )?"
                                   "(?:(rumble|low cut|high pass|lows|low end|low frequencies|sub|sub bass|bass)(?: (?:on|of|from|in|under|for|to) )?)?(.*)");
        // "The bass" alone is a track.
        if (asked && (asked.has(1) || asked[2] == "rumble" || asked[2] == "low cut" || asked[2] == "high pass")
            && (asked.has(2) || asked[1] == "high pass" || asked[1] == "low cut") && (asked[2] != "bass" || asked.has(3))) {
            to = "cut_lows";
            target = asked[3];
        }
    }

    for (const auto& range : ranges) {
        if (to.isNotEmpty())
            break;
        const auto words = "(?:" + juce::String(range.words) + ")";
        juce::String way;
        if (const auto some = fits(s, "(?:add |give |put |make )?(?:(bit|little|lot|much) )?(?:of )?(more|less) " + words + " (?:in|on|to|for|from) (.+)")) {
            way = some[2];
            amount = some[1];
            target = some[3];
        } else if (const auto given = fits(s, "(?:give|add) (.+?) (?:(bit|little|lot) )?(more|less) " + words)) {
            way = given[3];
            amount = given[2];
            target = given[1];
        } else if (const auto turned = fits(s, "(boost|raise|turn up|bring up|add|lift|cut|reduce|lower|turn down|take out|take|remove|roll off|tame|get rid of) " + words + " (?:in|on|to|for|from|of|off|out of) (.+)")) {
            way = juce::StringArray { "boost", "raise", "turn up", "bring up", "add", "lift" }.contains(turned[1]) ? "more" : "less";
            target = turned[2];
        } else {
            continue;
        }
        const auto* wanted = way == "more" ? range.more : range.less;
        if (wanted == nullptr)
            return {};
        to = wanted;
        for (const auto& one : tones)
            if (to == one.to)
                says = one.says;
    }
    if (to.isEmpty())
        return {};

    const auto tracks = Finder(facts).tracksFor(target.isEmpty() ? juce::String("it") : target);
    if (tracks.empty())
        return {};
    std::vector<PlainRequest::Step> steps;
    for (const auto& track : tracks) {
        auto args = object({ { "trackId", track.id }, { "to", to } });
        if (amount.isNotEmpty())
            setProp(args, "amountDb", isLittle(amount) ? 1.5 : 6.0);
        steps.push_back({ "tone.change", args });
    }
    const auto names = listOf(namesOf(tracks));
    if (to == "cut_lows")
        return change("Cut the rumble under " + names, "The rumble under " + names + " is gone.", std::move(steps));
    const auto how = (isLittle(amount) ? "a bit " : amount.isNotEmpty() ? "much " : "") + says;
    return change("Make " + names + " " + how, names + areOrIs(tracks) + how + " now.", std::move(steps));
}

Request makeRoom(const juce::String& s, const SongFacts& facts)
{
    juce::String who, whom;
    if (const auto ducked = fits(s, "(?:side chain|sidechain|duck) (.+?) (?:to|with|under|from|by|against|behind|when|whenever|off) (.+?)(?: plays?| hits?| sings?)?")) {
        who = ducked[1];
        whom = ducked[2];
    } else if (const auto dips = fits(s, "(?:make |let |have )?(.+?) (?:duck|ducks|dip|dips|pump|pumps|make room|makes room)(?: (?:under|to|with|when|whenever|for|behind) (.+?))(?: plays?| hits?| sings?)?")) {
        who = dips[1];
        whom = dips[2];
    } else if (const auto room = fits(s, "make (?:some )?(?:room|space) for (.+?) in (.+)")) {
        who = room[2];
        whom = room[1];
    } else {
        return {};
    }
    const Finder finder(facts);
    auto by = finder.tracksFor(whom);
    if (by.empty() && nameWords(whom).contains("kick"))
        by = finder.tracksFor("drums");
    const auto tracks = finder.tracksFor(who);
    if (tracks.empty() || by.size() != 1 || std::any_of(tracks.begin(), tracks.end(), [&](const Track& track) { return track.id == by[0].id; }))
        return {};
    std::vector<PlainRequest::Step> steps;
    for (const auto& track : tracks)
        steps.push_back({ "mix.duck", object({ { "trackId", track.id }, { "byTrackId", by[0].id } }) });
    const auto names = listOf(namesOf(tracks));
    return change("Let " + names + " make room for " + by[0].name,
                  names + (several(tracks) ? " dip" : " dips") + " whenever " + by[0].name + (several(by) ? " play now." : " plays now."), std::move(steps));
}

//==============================================================================
Request muteOrSolo(const juce::String& s, const SongFacts& facts)
{
    const auto setAll = [&facts](const char* what, bool on, const juce::String& says, const juce::String& done) -> Request {
        std::vector<PlainRequest::Step> steps;
        for (const auto& track : facts.tracks)
            if ((juce::String(what) == "mute" ? track.muted : track.soloed) != on)
                steps.push_back({ "mixer.set", object({ { "trackId", track.id }, { what, on } }) });
        return steps.empty() ? nothingToDo(juce::String("No track is ") + (juce::String(what) == "mute" ? "muted." : "soloed."))
                             : change(says, done, std::move(steps));
    };

    if (fits(s, "(?:unsolo|solo off|no solo|solo nothing|stop solo|clear solo)(?: everything| all| all tracks)?|turn off (?:all |every )?solos?|turn (?:all )?solos? off|hear everything|play everything"))
        return setAll("solo", false, "Turn every solo off", "You hear every track again.");
    if (fits(s, "unmute (?:everything|all|all tracks|every track)|(?:no mutes|clear mutes)"))
        return setAll("mute", false, "Unmute every track", "No track is muted.");

    if (const auto others = fits(s, "(?:mute|silence|turn off) (?:everything|everyone|everybody|all|all tracks|every track|all others)(?: else)?"
                                    "(?: (?:except|but|besides|apart from|other than)(?: for)? (.+))?")) {
        const auto stay = others.has(1) ? Finder(facts).tracksFor(others[1]) : std::vector<Track> {};
        if (others.has(1) && stay.empty())
            return {};
        std::vector<PlainRequest::Step> steps;
        for (const auto& track : facts.tracks) {
            const bool stays = std::any_of(stay.begin(), stay.end(), [&](const Track& other) { return other.id == track.id; });
            if (track.muted == stays)
                steps.push_back({ "mixer.set", object({ { "trackId", track.id }, { "mute", ! stays } }) });
        }
        const auto but = stay.empty() ? juce::String() : " but " + listOf(namesOf(stay));
        return steps.empty() ? nothingToDo("Everything" + but + " is muted already.")
                             : change("Mute everything" + but, "Everything" + but + " is muted.", std::move(steps));
    }

    // Not heard because it is muted.
    if (const auto lost = fits(s, "(?:i )?(?:cant|cannot|can not|dont) (?:even )?hear (.+)")) {
        const auto tracks = Finder(facts).tracksFor(lost[1]);
        if (tracks.empty() || ! std::all_of(tracks.begin(), tracks.end(), [](const Track& track) { return track.muted; }))
            return {};
        return muteOrSolo("unmute " + lost[1], facts);
    }

    juce::String what, target;
    bool on = true;
    if (const auto a = fits(s, "(mute|unmute|solo|unsolo|silence) (.+)")) {
        what = a[1].endsWith("solo") ? "solo" : "mute";
        on = ! a[1].startsWith("un");
        target = a[2];
    } else if (const auto b = fits(s, "(?:hear |play |listen to )?only (.+)")) {
        what = "solo";
        target = b[1];
    } else if (const auto away = fits(s, "(?:take|leave|cut|pull) (.+?) out(?: of song| of mix)?")) {
        what = "mute";
        target = away[1];
    } else if (const auto without = fits(s, "(?:no|without|lose|leave out|take out) (.+?)(?: for now)?")) {
        what = "mute";
        target = without[1];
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
    // "30 left" says the number first.
    if (const auto turned = fits(s, "(pan|move|put|send|set) (.+?)(?: (?:to|on|in|at|by))? (\\d+)(?: %| percent)?(?: to)? (left|right)"))
        return pan(turned[1] + " " + turned[2] + " " + turned[4] + " " + turned[3], facts);

    if (! fits(s, "(?:pan|move|put|send|set|turn|go|play|record) .+")) {
        if (const auto turned = fits(s, "(.+?)(?: (?:to|on|in|at|by))? (\\d+)(?: ?%| percent)?(?: to)? (left|right)"))
            return pan("pan " + turned[1] + " " + turned[3] + " " + turned[2], facts);
        if (const auto side = fits(s, "(.+?) (?:is |are |should be |goes |go )?((?:(?:to|on|in|more to|far|hard|all way|bit) )*(?:left|right|centre|center|middle)(?: \\d+)?)"))
            return pan("pan " + side[1] + " " + side[2].replace("more to", "bit"), facts);
    }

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
                              : juce::String(std::abs(amount) >= 0.999 ? "all the way " : "") + caught[3]
                                    + (caught.has(4) && std::abs(amount) < 0.999 ? ", " + juce::String(juce::roundToInt(std::abs(amount) * 100.0)) + " %" : juce::String());
    return change("Pan " + names + " " + where, names + areOrIs(tracks)
                      + (centre ? "in the centre." : "on the " + caught[3] + "."), std::move(steps));
}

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
    // "Send the vocals to the reverb" goes to that bus. Without one the track gets its own.
    if (const auto send = fits(s, "send (.+?) to (.+?)(?: bus)?")) {
        const auto tracks = Finder(facts).tracksFor(send[1]);
        if (tracks.empty())
            return {};
        for (const auto& bus : facts.buses)
            if (containsAll(nameWords(bus.name), nameWords(send[2]))) {
                std::vector<PlainRequest::Step> steps;
                for (const auto& track : tracks)
                    steps.push_back({ "mixer.set", object({ { "trackId", track.id }, { "sendIndex", bus.number }, { "sendDb", -12.0 } }) });
                const auto names = listOf(namesOf(tracks));
                return change("Send " + names + " to " + bus.name, names + (several(tracks) ? " go to " : " goes to ") + bus.name + " too.", std::move(steps));
            }
        return fits(send[2], "reverb|echo|delay") ? effect("add " + send[2] + " to " + send[1], facts) : Request();
    }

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

} // namespace kantus::plain
