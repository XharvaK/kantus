#include "engine/PlainReaders.h"

#include "engine/KomitesController.h"
#include "engine/KomitesPresets.h"
#include "engine/commands/CommandSchemaHelpers.h"

#include <algorithm>
#include <functional>
#include <regex>

/** Plain requests about tracks and who plays them. */
namespace kantus::plain {

using commands::setProp;

namespace {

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

/** What an instrument is called in the words that describe a sound. */
juce::String soundWordFor(const Track& track)
{
    struct Kind { const char* plays; const char* word; };
    static const Kind kinds[] {
        { "Percussion", "percussion" }, { "Drums", "drum kit" }, { "Bass", "bass" }, { "Keys", "electric piano" }, { "Guitar", "guitar" },
        { "Horns", "horns" }, { "Synth", "synth" }, { "Mallets", "vibraphone" },
    };
    for (const auto& kind : kinds)
        if (track.plays.containsIgnoreCase(kind.plays))
            return kind.word;
    return {};
}

/** The part with its new words: written again where it is there already, for a player that doesn't
    play along live anyway. */
void writeAgain(const Track& track, const SongFacts& facts, std::vector<PlainRequest::Step>& steps, bool& writes)
{
    if (! facts.magentaWrites || track.live || track.endBeat <= track.startBeat)
        return;
    steps.push_back({ "live.write", object({ { "trackId", track.id }, { "changed", true } }) });
    writes = true;
}

} // namespace

/** "change the bass to slap bass", "make the keys a dreamy music box". */
Request otherSound(const juce::String& s, const SongFacts& facts)
{
    // A name may hold any of these small words: every place to split the sentence gets its turn.
    const auto rest = fits(s, "(?:change|switch|swap|replace|turn|make|give|set) (.+)");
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
        std::vector<PlainRequest::Step> steps { { "live.set", object({ { "trackId", tracks[0].id }, { "preset", sound->id } }) } };
        bool writes = false;
        writeAgain(tracks[0], facts, steps, writes);
        auto request = change("Change the sound of " + tracks[0].name + " to " + sound->label,
                              tracks[0].name + (several(tracks) ? " play " : " plays ") + sound->label + (writes ? juce::String(" now. Magenta writes the part again.") : juce::String(" now.")),
                              std::move(steps));
        request.usesMagenta = writes;
        return request;
    }
    return {};
}

/** The same player, asked to play in another way or once more. */
Request playDifferently(const juce::String& s, const SongFacts& facts)
{
    struct Manner {
        const char* words;    ///< what people say
        const char* style;    ///< what the player is told
        const char* says;     ///< "Let the bass play busier"
        const char* replaces; ///< what it was told before that this takes back
    };
    static const Manner manners[] {
        { "busier|more busy|busy|more active|more complex|more notes|too simple|too empty|too sparse", "busy, many notes", "busier", "simple, sparse" },
        { "simpler|more simple|simple|less busy|sparser|sparse|more minimal|minimal|less complex|calmer|emptier|fewer notes|less notes|too busy|too full|too much|too complex", "simple, sparse", "simpler", "busy, many notes" },
        { "tighter|tight|more tight|more precise|more in time|too loose|too sloppy|sloppy", "tight, precise", "tighter", "loose, laid-back" },
        { "looser|loose|more loose|laid back|more laid back|lazier|more relaxed|relaxed|too tight|too stiff|too mechanical|too robotic|more human", "loose, laid-back", "looser", "tight, precise" },
        { "punchier|punchy|more punchy|harder|hard|heavier|heavy|stronger|more powerful|more aggressive|aggressive|hard hitting|hit harder|too soft|too weak", "punchy, hard-hitting", "punchier", "soft, gentle" },
        { "softer|soft|gentler|gentle|more gentle|lighter|light|more delicate|too hard|too heavy|too aggressive", "soft, gentle", "softer", "punchy, hard-hitting" },
        { "livelier|more lively|more energetic|energetic|wilder|wild|crazier|more exciting|too boring|boring", "energetic, lively", "livelier", "simple, sparse" },
        { "more melodic|melodic", "melodic", "more melodic", "" },
        { "groovier|groovy|more groovy|more groove", "groovy", "groovier", "" },
        { "bouncier|bouncy|more bouncy|more bounce", "bouncy", "bouncier", "" },
        { "funkier|more funky|more funk", "funky", "funkier", "" },
        { "jazzier|more jazzy", "jazzy", "jazzier", "" },
        { "bluesier|more bluesy", "bluesy", "bluesier", "" },
        { "dreamier|more dreamy", "dreamy", "dreamier", "" },
        { "dirtier|grittier|more gritty|more dirty", "gritty, dirty", "grittier", "" },
        { "swing|swinging|more swing|swing more", "swinging", "with more swing", "straight, no swing" },
        { "straight|straighter|more straight|less swing|without swing", "straight, no swing", "straighter", "swinging" },
        { "with brushes|brushes", "played with brushes", "with brushes", "" },
        { "with sticks|sticks", "played with sticks", "with sticks", "played with brushes" },
        { "with mallets|mallets", "played with soft mallets", "with mallets", "played with brushes" },
        { "with rimshots|rimshots|side stick|with side stick|cross stick|with cross stick", "side stick, rimshots", "with the side stick", "" },
        { "fingerstyle|with fingers|with his fingers|with their fingers", "fingerstyle", "fingerstyle", "picked" },
        { "with pick|picked|with plectrum", "picked", "with a pick", "fingerstyle" },
        { "walking|walk|walking bass|walking line", "walking", "a walking line", "" },
        { "palm muted|palm mute|muted", "palm muted", "palm muted", "" },
        { "arpeggios|arpeggiated|in arpeggios", "arpeggiated", "in arpeggios", "" },
        { "octaves|in octaves", "in octaves", "in octaves", "" },
        { "long notes|longer notes|sustained|held notes", "long sustained notes", "longer notes", "short staccato notes" },
        { "short notes|shorter notes|staccato", "short staccato notes", "shorter notes", "long sustained notes" },
    };
    static const juce::StringArray genres { "jazz", "jazzy", "funk", "funky", "rock", "pop", "soul", "soulful", "gospel", "reggae", "dub", "disco", "house", "techno", "trap", "drill", "hip hop", "boom bap",
                                            "lo fi", "lofi", "latin", "bossa nova", "samba", "salsa", "afrobeat", "metal", "punk", "country", "folk", "blues", "bluesy", "ambient", "cinematic", "motown",
                                            "electronic", "acoustic", "electric", "vintage", "retro", "80s", "70s", "60s", "90s", "synthwave", "drum and bass", "garage", "shuffle", "swing", "indie",
                                            "grunge", "ska", "new wave", "808", "909", "drum machine", "neo soul", "r&b", "rnb", "balkan", "turkish", "arabic", "indian", "african", "brazilian", "cuban", "military", "marching" };
    const Finder finder(facts);
    const auto playersCalled = [&](const juce::String& words) -> std::vector<Track> {
        auto tracks = finder.tracksFor(words);
        // "The drums" when a recording has that name as well: the players among them.
        if (std::any_of(tracks.begin(), tracks.end(), [](const Track& track) { return ! track.player; }))
            return {};
        return tracks;
    };

    //==============================================================================
    // Once more.
    {
        static const juce::String another = "(?:another|other|different|new|1 more|fresh|second|alternative|better)";
        static const juce::String take = "(?:take|version|try|go|variation|idea|1)";
        static const juce::String verb = "(?:(?:add|do|write|play|try|take|make|get|generate) )?";
        juce::String who, where;
        bool once = false;
        if (const auto a = fits(s, verb + another + " " + take + "(?: (?:of|for|on|from|with) (.+))?")) {
            once = true;
            who = a[1];
        } else if (const auto b = fits(s, verb + another + " (.+?) (?:" + take.substring(3, take.length() - 1).replace("|1", "") + "|part|line|pattern)")) {
            once = ! playersCalled(b[1]).empty();
            who = b[1];
        } else if (const auto c = fits(s, "(?:try |do |play |write |add )?(?:something|anything) (?:else|different|new|better|other)(?: (?:of|for|on|with|from|in) (.+))?")) {
            once = true;
            who = c[1];
        } else if (const auto d = fits(s, "(?:write|rewrite|redo|retry|regenerate|try|roll) (.+?)(?: (?:once more|1 more time|over|part again))?")) {
            once = ! playersCalled(d[1]).empty() || (fits(d[1], "(.+) (?:in|for) (.+)") && s.startsWith("re"));
            who = d[1];
        } else if (const auto e = fits(s, "(?:i )?(?:dont|do not) like (?:what )?(.+?)(?: (?:play|plays|part|line))?")) {
            once = ! playersCalled(e[1]).empty();
            who = e[1];
        } else if (fits(s, "(?:try|do|play|write)(?: (?:it|that|this))? (?:again|once more|1 more time|over)")) {
            once = true;
        } else if (const auto g = fits(s, "(?:try |play |write |give me |make )?different (.+)")) {
            once = ! playersCalled(g[1]).empty();
            who = g[1];
        } else if (const auto f = fits(s, "(?:make|play|try|do) (.+?) (?:different|differently|another way|other way)")) {
            once = ! playersCalled(f[1]).empty();
            who = f[1];
        }
        if (once) {
            std::optional<Section> section;
            if (const auto placed = fits(who, "(?:(.+) )?(?:in|for) (.+)"))
                if ((section = meantSection(placed[2], facts)).has_value())
                    who = placed[1];
            const auto tracks = playersCalled(who.isEmpty() ? juce::String("it") : who);
            if (tracks.empty())
                return {};
            std::vector<PlainRequest::Step> steps;
            for (const auto& track : tracks) {
                auto args = object({ { "trackId", track.id } });
                if (section.has_value())
                    for (std::size_t i = 0; i < facts.sections.size(); ++i)
                        if (facts.sections[i].id == section->id)
                            setProp(args, "section", static_cast<int>(i) + 1);
                steps.push_back({ "live.write", args });
            }
            const auto* here = sectionHere(facts);
            const auto place = section.has_value() ? called(*section, facts) : facts.cycleOn ? juce::String("the cycle") : here != nullptr ? called(*here, facts) : juce::String();
            const auto names = listOf(namesOf(tracks));
            auto request = change("Write another take of " + names + (place.isNotEmpty() ? " in " + place : juce::String()), "Magenta writes another take of " + names + ".", std::move(steps));
            request.undoName.clear(); // the take makes its own undo step when it is there
            request.usesMagenta = true;
            return request;
        }
    }

    //==============================================================================
    // In another way.
    const auto told = [&](const std::vector<Track>& tracks, const juce::String& how, const std::function<juce::String(const Track&)>& style) -> Request {
        std::vector<PlainRequest::Step> steps;
        bool writes = false;
        for (const auto& track : tracks) {
            const auto words = style(track);
            if (words == track.style) {
                // It was told so already: another take is what is left.
                if (facts.magentaWrites && ! track.live) {
                    steps.push_back({ "live.write", object({ { "trackId", track.id } }) });
                    writes = true;
                }
                continue;
            }
            steps.push_back({ "live.set", object({ { "trackId", track.id }, { "style", words } }) });
            writeAgain(track, facts, steps, writes);
        }
        const auto names = listOf(namesOf(tracks));
        if (steps.empty())
            return nothingToDo(names + (several(tracks) ? " are" : " is") + " told to play " + how + " already.");
        auto request = change("Let " + names + " play " + how, names + (several(tracks) ? " play " : " plays ") + how + " now." + (writes ? " Magenta writes the part again." : ""), std::move(steps));
        request.usesMagenta = writes;
        return request;
    };
    const auto inManner = [&](const std::vector<Track>& tracks, const Manner& manner) {
        return told(tracks, manner.says, [&manner](const Track& track) {
            auto words = juce::StringArray::fromTokens(track.style, ",", {});
            words.trim();
            for (const auto& old : juce::StringArray::fromTokens(manner.replaces, ",", {}))
                words.removeString(old.trim(), true);
            for (const auto& one : juce::StringArray::fromTokens(manner.style, ",", {}))
                words.addIfNotAlreadyThere(one.trim(), true);
            words.removeEmptyStrings();
            return words.joinIntoString(", ");
        });
    };
    const auto inGenre = [&](const std::vector<Track>& tracks, const juce::String& genre) {
        const bool instrument = tracks.size() == 1 && genre.containsWholeWord(soundWordFor(tracks[0]).fromLastOccurrenceOf(" ", false, false));
        return told(tracks, instrument ? "like " + genre : genre, [&](const Track& track) {
            const auto word = soundWordFor(track);
            if (word.isEmpty())
                return genre + ", " + track.style;
            return genre.containsWholeWord(word) || instrument ? genre : genre + " " + word;
        });
    };

    static const juce::String little = "(?:(?:bit|little|slightly|much|lot|even|way) )*";
    for (const auto& manner : manners) {
        const auto words = "(?:" + juce::String(manner.words) + ")";
        auto caught = fits(s, "(?:make|let|have|get|tell|play) (.+?) (?:(?:play|sound|be|feel|go|to play|with) )?" + little + words);
        if (! caught)
            caught = fits(s, "(.+?) (?:should (?:play|be|sound)|(?:is|are|sounds?|plays?)|needs? to (?:play|be)) " + little + words);
        if (! caught)
            caught = fits(s, "(.+?) (?:with )?" + words);
        if (! caught && juce::String(manner.words).contains("more "))
            caught = fits(s, "(?:(?:put|add|give|use) )?" + little + "(?=more )" + words + " (?:on|for|in|to|from) (.+)");
        if (caught)
            if (const auto tracks = playersCalled(caught[1]); ! tracks.empty())
                return inManner(tracks, manner);
        // "More groove", "a bit funkier": who is selected, or who else "it" is.
        if (fits(s, "(?:(?:add|it needs|needs) )?" + little + "(?=more |[a-z]+ier$)" + words))
            if (const auto tracks = playersCalled("it"); ! tracks.empty())
                return inManner(tracks, manner);
        // "Use brushes": whoever that is for.
        if (juce::String(manner.style).contains("played with") || juce::String(manner.style).contains("side stick")) {
            if (const auto tool = fits(s, "(?:use|play|try|play with|add) " + words + "(?: (?:on|for|with|in) (.+))?")) {
                std::vector<Track> tracks;
                if (tool.has(1)) {
                    tracks = playersCalled(tool[1]);
                } else {
                    for (const auto& track : facts.tracks)
                        if (track.player && soundWordFor(track) == "drum kit")
                            tracks.push_back(track);
                }
                if (tracks.size() == 1)
                    return inManner(tracks, manner);
            }
        }
    }

    // "Tighten the drums."
    if (const auto tighten = fits(s, "(?:tighten|tighten up|fix|correct|fix timing of|fix timing on|fix rhythm of) (.+)"))
        if (const auto tracks = playersCalled(tighten[1] == "timing" || tighten[1] == "rhythm" ? juce::String("it") : tighten[1]); ! tracks.empty() && ! s.startsWith("fix it"))
            return inManner(tracks, manners[2]);

    if (const auto loosen = fits(s, "(?:humanize|humanise|loosen|loosen up) (.+)"))
        if (const auto tracks = playersCalled(loosen[1]); ! tracks.empty())
            return inManner(tracks, manners[3]);

    if (const auto swing = fits(s, "(swing|shuffle|straighten|straighten out) (.+)")) {
        const auto wanted = juce::String(swing[1].startsWith("straighten") ? "straight" : "swing");
        if (const auto tracks = playersCalled(swing[2]); ! tracks.empty())
            for (const auto& manner : manners)
                if (juce::StringArray::fromTokens(manner.words, "|", {})[0] == wanted)
                    return inManner(tracks, manner);
    }

    // "Change the drums to something jazzy", "make the bass more reggae", "replace the bass with a walking bass".
    auto other = fits(s, "(?:change|turn|switch|make|swap|replace) (.+?) (?:to|into|for|with|by|sound like|play like|play) (?:something|someone|anything)? ?(?:(?:more|bit|little|lot|much|way|very|really|like|that is) )*(.+)");
    if (! other)
        other = fits(s, "(?:make|let|have) (.+?) (?:(?:sound|be|feel|play) )?(?:(?:more|bit|little|lot|much|way|very|really|like) )*(.+)");
    // "Make a beat like boom bap" is a new one.
    if (other && ! fits(s, "make (?:beat|groove|bassline) .+")) {
        // A name may be longer than one word: every place to split the sentence gets its turn.
        const auto all = split(fits(s, "\\S+ (.+)")[1]);
        for (int i = all.size() - 1; i >= 1; --i) {
            const auto tracks = playersCalled(all.joinIntoString(" ", 0, i));
            if (tracks.empty())
                continue;
            const auto rest = all.joinIntoString(" ", i);
            const bool replaced = fits(s, "(?:change|turn|switch|swap|replace) .+") && fits(rest, "(?:to|into|for|with|by) .+");
            const bool open = replaced && fits(rest, "\\S+ (?:something|anything) .+");
            const auto wanted = replaceAll(rest, "^(?:(?:to|into|for|with|by|sound|play|be|feel|like|something|anything|someone|more|bit|little|lot|much|way|very|really|that is) )+", "");
            if (wanted.isEmpty() || split(wanted).size() > 5)
                return {};
            for (const auto& manner : manners)
                if (juce::StringArray::fromTokens(manner.words, "|", {}).contains(wanted) || juce::StringArray::fromTokens(manner.words, "|", {}).contains("more " + wanted))
                    return inManner(tracks, manner);
            const auto word = tracks.size() == 1 ? soundWordFor(tracks[0]).fromLastOccurrenceOf(" ", false, false) : juce::String();
            // A known style, the same instrument in another kind, or words after "something".
            if (genres.contains(wanted) || open || (replaced && word.isNotEmpty() && wanted.containsWholeWord(word)))
                return inGenre(tracks, wanted);
            return {};
        }
    }
    return {};
}

//==============================================================================
Request wholeTrack(const juce::String& s, const SongFacts& facts)
{
    const Finder finder(facts);

    // "play the bells on a muted trumpet": the last word says it is an instrument.
    static const juce::String instrument = "(?:piano|keys|keyboard|rhodes|wurlitzer|organ|clavinet|clav|harpsichord|celesta|accordion|harmonica|synth|synthesizer|pad|lead|bass|guitar|ukulele|banjo|mandolin|sitar|"
                                           "harp|violin|viola|cello|fiddle|strings|orchestra|choir|voice|trumpet|trombone|tuba|horn|flugelhorn|brass|sax|saxophone|clarinet|oboe|bassoon|flute|recorder|piccolo|bagpipe|whistle|"
                                           "vibraphone|vibes|marimba|xylophone|glockenspiel|kalimba|bell|music box|steel drum|steel pan|timpani|drum|kit|percussion|conga|bongo|tabla|theremin)s?";
    static const juce::String anInstrument = "((?:.+ )?" + instrument + ")";
    // With the instrument named there is nothing left to ask.
    const auto playedAs = [&](const std::vector<Track>& tracks, const juce::String& as, bool both) -> Request {
        if (tracks.size() != 1 || tracks[0].player)
            return {};
        const auto& name = tracks[0].name;
        if (! tracks[0].hasAudio && ! tracks[0].hasNotes)
            return nothingToDo("There is nothing on " + name + " yet.");
        auto args = object({ { "trackId", tracks[0].id }, { "as", as } });
        if (both)
            setProp(args, "keepOriginal", true);
        auto request = both ? change("Have Magenta double " + name + " as " + as, "Magenta plays along with " + name + " as " + as + ", on a new track.", { { "live.playAs", args } })
                            : change("Have Magenta play " + name + " as " + as, "Magenta plays " + name + " as " + as + ", on a new track.", { { "live.playAs", args } });
        request.undoName.clear(); // the new track makes its own undo step when it is there
        request.usesMagenta = true;
        return request;
    };
    if (const auto both = fits(s, "(?:double|layer|thicken) (.+?) (?:with|on|by|as) " + anInstrument))
        if (auto request = playedAs(finder.tracksFor(both[1]), both[2], true))
            return request;
    if (const auto both = fits(s, "(?:add|put) " + anInstrument + " (?:that |which |to |and )?(?:(?:doubles?|doubling|copies|copying|follows|following) (?:notes of |melody of )?|"
                                  "(?:plays?|playing) (?:same|same (?:notes|thing|part|line|melody)|along) (?:as|like|with) )(.+)"))
        if (finder.tracksFor(both[2]).size() == 1 && ! s.contains("follow"))
            if (auto request = playedAs(finder.tracksFor(both[2]), both[1], true))
                return request;

    if (const auto copy = fits(s, "(?:duplicate|copy|clone|double|make copy of|make duplicate of) (.+?)(?: track)?")) {
        const auto tracks = finder.tracksFor(copy[1]);
        if (tracks.size() != 1)
            return {};
        return change("Duplicate " + tracks[0].name, "The copy is right below " + tracks[0].name + ".", { { "track.duplicate", object({ { "trackId", tracks[0].id } }) } });
    }

    if (const auto gone = fits(s, "(?:delete|remove|erase|get rid of|throw away|throw out) (.+)")) {
        auto tracks = finder.tracksFor(gone[1]);
        if (fits(gone[1], "(?:all |every )?(?:empty|unused) tracks?")) {
            tracks.clear();
            for (const auto& track : facts.tracks)
                if (! track.player && ! track.hasNotes && ! track.hasAudio && track.endBeat <= track.startBeat)
                    tracks.push_back(track);
            if (tracks.empty())
                return nothingToDo("No track is empty.");
        }
        std::vector<PlainRequest::Step> steps;
        for (const auto& track : tracks)
            steps.push_back({ "track.delete", object({ { "trackId", track.id } }) });
        const auto names = listOf(namesOf(tracks));
        if (! steps.empty()) {
            auto request = change("Delete the track" + juce::String(tracks.size() > 1 ? "s " : " ") + names, names + (several(tracks) ? " are" : " is") + " gone.", std::move(steps));
            request.asksFirst = true;
            return request;
        }
        // A section goes with its music.
        const auto section = meantSection(gone[1], facts);
        if (! section.has_value())
            return {};
        const auto [first, last] = barsOf(*section, facts);
        auto request = change("Delete " + called(*section, facts) + " with its music, " + barsText(first, last), section->name + " is gone. What came after moved up.",
                              { { "bars.delete", object({ { "fromBar", first }, { "toBar", last } }) } });
        request.asksFirst = true;
        return request;
    }

    static const juce::String grids = "(?: (?:to|on|in|onto) (?:grid|beat|time|1/(4|8|16|32)(?: notes?)?|(4|8|16|32)(?:th|ths|nd|nds)?(?: notes?)?|(quarter|eighth|sixteenth|16th|8th)s?(?: notes?)?))?";
    auto grid = fits(s, "(?:quantize|quantise|tighten|tighten up|snap|line up|put) (.+?)" + grids);
    if (grid && s.startsWith("put ") && ! fits(s, "put .+ (?:on|in|onto) (?:grid|time)"))
        grid = {};
    if (! grid)
        grid = fits(s, "(?:fix|correct|tighten|tighten up) (?:timing|rhythm)(?: (?:of|on|in) (.+?))?" + grids);
    if (! grid && juce::StringArray { "quantize", "quantise" }.contains(s))
        grid = fits("it", "(it)()()()");
    if (grid) {
        const auto tracks = finder.tracksFor(grid.has(1) ? grid[1] : juce::String("it"));
        if (tracks.size() == 1 && ! tracks[0].hasNotes && ! tracks[0].hasAudio && ! tracks[0].player)
            return nothingToDo("There are no notes on " + tracks[0].name + " yet.");
        if (tracks.empty() || std::any_of(tracks.begin(), tracks.end(), [](const Track& track) { return ! track.hasNotes; }))
            return {};
        const auto name = grid[2] + grid[3] + grid[4];
        const auto wanted = name.startsWith("4") || name.startsWith("quarter") ? "1/4" : name.startsWith("8") || name.startsWith("eighth") ? "1/8" : name.startsWith("32") ? "1/32" : "1/16";
        std::vector<PlainRequest::Step> steps;
        for (const auto& track : tracks)
            steps.push_back({ "track.quantize", object({ { "trackId", track.id }, { "grid", wanted } }) });
        const auto names = listOf(namesOf(tracks));
        return change("Put the notes of " + names + " on a " + wanted + " grid", "The notes of " + names + " are on the grid.", std::move(steps));
    }

    if (const auto heard = fits(s, "(?:find|detect|get|hear|figure out|work out) chords?(?: (?:in|of|from|on|for) (.+))?")) {
        const auto tracks = finder.tracksFor(heard.has(1) ? heard[1] : juce::String("it"));
        if (tracks.size() != 1 || tracks[0].notesRegionId.isEmpty())
            return {};
        return change("Write down the chords of " + tracks[0].name, "The chords of " + tracks[0].name + " are in the Chords lane.",
                      { { "kantus.chord.detect", object({ { "clipId", tracks[0].notesRegionId }, { "write", true } }) } });
    }

    // Windows that work on one recording. `as` is what it should sound like, where that was said.
    const auto window = [&](const juce::String& who, const char* command, const juce::String& says, const juce::String& as = {}) -> Request {
        const auto tracks = finder.tracksFor(who);
        if (tracks.size() != 1 || (! tracks[0].hasAudio && (tracks[0].hasNotes || tracks[0].player)))
            return {};
        if (! tracks[0].hasAudio)
            return nothingToDo((tracks[0].takesNotes ? "There is nothing on " : "There is no recording on ") + tracks[0].name + " yet.");
        return action(says + tracks[0].name, { { command, object({ { "trackId", tracks[0].id }, { "as", as } }), true } });
    };
    // Notes have nothing to be written down, but Magenta can play them.
    const auto isPart = [](const Track& track) { return ! track.player && ! track.hasAudio && track.hasNotes; };
    const auto byMagenta = [&](const juce::String& who, const juce::String& as = {}) -> Request {
        auto tracks = finder.tracksFor(who);
        const bool all = tracks.empty() && fits(who, "(?:everything|it all|all|them|them all|all of (?:it|them)|whole (?:song|thing|band|file|arrangement)|(?:all )?(?:midi|midi parts|midi tracks|midi regions|midi file|parts|tracks|instruments))");
        if (all) {
            tracks = facts.tracks;
            std::erase_if(tracks, [&](const Track& track) { return ! isPart(track); });
            if (tracks.empty())
                return nothingToDo("There are no MIDI parts in the song yet.");
        }
        if (tracks.empty() || ! std::all_of(tracks.begin(), tracks.end(), isPart))
            return {};
        if (tracks.size() == 1)
            return action("Play It with Magenta: " + tracks[0].name, { { "kantus.komites.playNotes", object({ { "trackId", tracks[0].id }, { "as", as } }), true } });
        juce::Array<juce::var> ids;
        for (const auto& track : tracks)
            ids.add(track.id);
        return action("Play the parts with Magenta: " + (all ? juce::String("all ") + juce::String(tracks.size()) : listOf(namesOf(tracks))),
                      { { "kantus.komites.playParts", object({ { "trackIds", ids } }), true } });
    };
    if (const auto real = fits(s, "(?:play|have|let|make|turn) (.+?) (?:with|by|on|through|into) (?:magenta|(?:a )?real instruments?|real audio|audio)"))
        if (auto request = byMagenta(real[1]))
            return request;
    if (const auto real = fits(s, "(?:have|let) magenta play (.+)"))
        if (auto request = byMagenta(real[1]))
            return request;

    if (const auto notes = fits(s, "(?:turn|convert|change|make|transcribe) (.+?)(?: (?:into|to|as|in) (?:notes|midi|midi notes|piano roll|instrument|another instrument|something else|chords))?");
        notes && (s.startsWith("transcribe") || fits(s, ".+ (?:into|to|as|in) \\S+(?: \\S+)?")))
        if (auto request = window(notes[1], "kantus.edit.convertAudio", "Open Convert Audio for "))
            return request;
    // "Let a cello play the guitar part."
    if (const auto by = fits(s, "(?:let|have|make) " + anInstrument + " (?:play|sing|take|do) (.+?)(?: part| line| melody| notes)?"); by && finder.tracksFor(by[1]).empty())
        if (auto request = playedAs(finder.tracksFor(by[2]), by[1], false))
            return request;
    if (const auto to = fits(s, "give (.+?) (?:part |line |melody |notes )?to " + anInstrument); to && finder.tracksFor(to[2]).empty())
        if (auto request = playedAs(finder.tracksFor(to[1]), to[2], false))
            return request;
    // "Turn the guitar into a saxophone", "make the piano sound like a harp". Notes get the sound
    // from the library where there is one: that is there at once.
    auto into = fits(s, "(?:turn|change|convert|transform|switch|swap|replace|exchange) (.+?) (?:into|to|for|with|by) " + anInstrument);
    if (! into)
        into = fits(s, "(?:make|let|have|add) (.+?) (?:to )?(?:(?:sound|play) (?:more |just )?(?:like|as)|be(?:come)?) " + anInstrument);
    if (into && into[2] != "lead") {
        const auto tracks = finder.tracksFor(into[1]);
        if (tracks.size() == 1 && tracks[0].takesNotes && ! tracks[0].hasAudio && facts.findSound)
            if (const auto found = facts.findSound(into[2]))
                return change("Change the sound of " + tracks[0].name + " to " + found->name, tracks[0].name + (several(tracks) ? " play " : " plays ") + found->name + " now.",
                              { { "library.loadPatch", object({ { "trackId", tracks[0].id }, { "patchId", found->id } }) } });
        if (auto request = playedAs(tracks, into[2], false))
            return request;
    }
    if (const auto on = fits(s, "(?:(?:have|let) magenta )?(?:play|use|have|hear) (.+?) (?:on|with|as|like|through|played on|played by) ((?:.+ )?" + instrument + "|another instrument|different instrument)")) {
        const auto as = on[2].endsWith(" instrument") ? juce::String() : on[2];
        if (as.isNotEmpty())
            if (auto request = playedAs(finder.tracksFor(on[1]), as, false))
                return request;
        if (auto request = window(on[1], "kantus.edit.convertAudio", "Open Convert Audio for ", as))
            return request;
        if (auto request = byMagenta(on[1], as))
            return request;
    }
    if (const auto pitch = fits(s, "(?:tune|autotune|auto tune|pitch correct|fix pitch of|fix tuning of|correct pitch of|open melodyne (?:on|for)) (.+)"))
        return window(pitch[1], "kantus.mix.insertMelodyne", "Open Melodyne for ");
    if (const auto stems = fits(s, "(?:separate|split) (.+?)(?: (?:into|to) (?:stems|parts))"))
        return window(stems[1], "kantus.mix.separateStems", "Split into stems: ");
    if (const auto freeze = fits(s, "(freeze|unfreeze) (.+)")) {
        const auto tracks = finder.tracksFor(freeze[2]);
        if (tracks.size() != 1)
            return {};
        return action(capital(freeze[1]) + " " + tracks[0].name, { { "kantus.track." + freeze[1], object({ { "trackId", tracks[0].id } }), true } });
    }
    return {};
}

/** "a chill beat", "funky bass and keys at 96 bpm", "a band": Magenta players with a style. */
Request players(const juce::String& s, const SongFacts& facts)
{
    struct Instrument { const char* words; const char* instrument; const char* family; const char* name; const char* preset = nullptr; const char* style = nullptr; const char* track = nullptr; };
    static const Instrument instruments[] {
        { "drum|drums|drummer|beat|beats|drumbeat", "drums", nullptr, "drums" },
        { "percussion|percussionist|congas", nullptr, "Percussion", "percussion" },
        { "bass|bassline|bassist", "bass", nullptr, "bass" },
        { "keys|keyboard|keyboards|rhodes", "keys", nullptr, "keys" },
        { "guitar|guitars|guitarist", "guitar", nullptr, "guitar" },
        { "horns|horn|brass", nullptr, "Horns", "horns" },
        { "sax|saxophone|saxophonist", nullptr, nullptr, "sax", "horn_sax" },
        { "synth|synths|synthesizer", nullptr, "Synth", "synth" },
        { "pad|pads", nullptr, nullptr, "pad", "keys_pad" },
        { "vibraphone|vibes|mallets", nullptr, "Mallets", "vibraphone" },
        // These have no sound of their own in the list: the nearest one, with its own words and name.
        { "claps|clap|handclaps", nullptr, "Percussion", "claps", nullptr, "crisp hand claps", "Claps" },
        { "snaps|fingersnaps", nullptr, "Percussion", "finger snaps", nullptr, "finger snaps", "Finger Snaps" },
        { "shaker|shakers", nullptr, "Percussion", "shaker", nullptr, "shaker, light percussion", "Shaker" },
        { "tambourine", nullptr, "Percussion", "tambourine", nullptr, "tambourine, light percussion", "Tambourine" },
        { "cowbell", nullptr, "Percussion", "cowbell", nullptr, "cowbell, percussion", "Cowbell" },
        { "hihat|hihats", "drums", nullptr, "hi-hats", nullptr, "tight hi-hats only, no kick, no snare", "Hi-Hats" },
        { "trumpet|trumpeter", nullptr, "Horns", "trumpet", nullptr, "solo trumpet", "Trumpet" },
        { "marimba", nullptr, "Mallets", "marimba", nullptr, "marimba", "Marimba" },
        { "kalimba", nullptr, "Mallets", "kalimba", nullptr, "kalimba, thumb piano", "Kalimba" },
    };

    auto text = replaceAll(replaceAll(s, "\\b(?:hi )?(hats?)\\b", "hi$1"), "\\bsynth (pads?)\\b", "$1");
    double bpm = 0.0;
    std::smatch match;
    const auto raw = text.toStdString();
    static const std::regex tempoWords("(?: (?:at|in|with))? (\\d+) bpm");
    if (std::regex_search(raw, match, tempoWords)) {
        bpm = juce::String(match[1].str()).getDoubleValue();
        text = juce::String(std::regex_replace(raw, tempoWords, ""));
    }

    // "Add claps in the chorus": there and nowhere else.
    std::vector<std::size_t> places;
    if (const auto placed = fits(text, "(.+) (?:in|for|during|at|to) (.+)"); placed && ! facts.sections.empty()) {
        places = placesFor(placed[2], facts);
        if (! places.empty())
            text = placed[1];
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

    const auto onlyThere = [&](juce::var& args) {
        if (places.empty())
            return;
        juce::Array<juce::var> only;
        for (const auto place : places)
            only.add(facts.sections[place].id);
        setProp(args, "onlyIn", juce::var(only));
    };

    // "Swing the drums" is about drums that are there.
    if (juce::StringArray { "swing", "shuffle", "straighten" }.contains(words[0]) && words.size() > 1
        && ! Finder(facts).tracksFor(words.joinIntoString(" ", 1)).empty())
        return {};

    // A sound by its name. One word, such as "marimba", says as much about the style.
    if (const auto* sound = asked && ! related ? soundCalled(join(words)) : nullptr;
        sound != nullptr && (sound->own || nameWords(sound->label).size() > 1)) {
        auto args = object({ { "players", juce::Array<juce::var> { object({ { "preset", sound->id } }) } }, { "mode", "add" } });
        if (bpm >= 30.0 && bpm <= 300.0)
            setProp(args, "tempo", bpm);
        onlyThere(args);
        auto request = change("Add Magenta " + sound->label + (bpm > 0.0 ? ", at " + plainNumber(bpm) + " BPM" : juce::String())
                                  + (places.empty() ? juce::String() : (bpm > 0.0 ? ", in " : " in ") + sectionNames(places, facts)), {},
                              { { "live.band", args } });
        request.usesMagenta = true;
        return request;
    }

    // "Make the drums tighter" is about drums that are there, even when they aren't.
    if (s.startsWith("make ")) {
        const bool instrument = std::any_of(std::begin(instruments), std::end(instruments), [&words](const Instrument& one) {
            return juce::StringArray::fromTokens(one.words, "|", {}).contains(words[0]);
        });
        if (instrument && words.size() > 1 && words[words.size() - 1].endsWith("er"))
            return {};
    }

    // Words that place or limit the part, or do something else with it, need someone who understands
    // the song. A solo is a way to play when it has a place or an instrument.
    const bool isSolo = words.size() > 1 && words[words.size() - 1] == "solo";
    if (isSolo)
        words.set(words.size() - 1, "lead");
    for (const auto& word : words)
        if (juce::StringArray { "end", "longer", "shorter", "save", "open", "close", "duplicate", "double", "color", "colour", "find", "tighten", "replace", "swap", "switch", "try", "take", "takes", "simpler", "punchier",
                                "here", "there", "last", "first", "else", "again", "quantize", "transpose", "tempo", "timing", "tune", "tuning", "fade", "split", "export", "import", "bounce", "cut", "paste", "version",
                                "different", "instead", "use", "call", "name", "show", "hide", "select", "zoom", "help", "freeze", "convert", "notes", "volume", "reverb", "echo", "mix", "master", "separate",
                                "bpm", "faster", "slower", "red", "blue", "green", "yellow", "orange", "purple", "pink", "white", "black", "about", "lyrics", "stems", "mp3", "wav", "file", "folder", "library",
                                "half", "twice", "octave", "semitone", "semitones", "up", "down", "left", "right", "off", "out", "tighter", "busier", "quantise", "record", "rewrite", "redo", "write", "to", "on", "over", "under", "after", "before", "until", "except", "without", "but", "if",
                                "when", "then", "from", "bar", "bars", "every", "only", "no", "not", "less", "more", "minor", "major",
                                "key", "chord", "chords", "copy", "same", "audio", "midi", "record", "recording", "chorus", "verse", "bridge", "intro",
                                "outro", "track", "tracks", "region", "mute", "unmute", "solo", "unsolo", "turn", "pan",
                                "delete", "remove", "rename", "loop", "cycle", "move", "go", "stop", "undo", "set", "change", "fix",
                                "write", "why", "what", "how", "who", "where", "which", "does", "do", "should", "tell", "explain", "fill", "pattern", "quieter", "louder", "is", "are",
                                "arm", "monitor", "check", "listen", "hear", "enhance", "boost", "tame", "level", "align", "sync", "slice", "chop", "sample", "trim", "reset", "restore", "clear", "erase", "keep", "hold",
                                "sharpen", "balance", "limit", "gate", "stretch", "reverse", "shift", "layer", "merge", "join", "group", "sound", "sounds", "loosen", "wider", "narrower", "mono", "stereo",
                                "let", "be", "minute", "minutes", "second", "seconds", "long", "length", "whats", "whos", "hows", "wheres",
                                "vocal", "vocals", "voice", "voices", "sing", "singing", "harmony", "harmonies", "straighten",
                                "come", "comes", "enter", "enters", "joins", "begins", "starts", "stops", "ends", "drops", "goes", "rests", "plays", "needs", "need", "has", "have" }.contains(word)
            || (word.length() > 5 && (word.endsWith("ize") || word.endsWith("ise"))))
            return {};

    juce::Array<juce::var> list;
    juce::StringArray names, style;
    const auto addInstrument = [&](const Instrument& instrument) {
        if (names.contains(instrument.name))
            return;
        const auto* preset = instrument.family != nullptr ? komites::KomitesPresets::firstForFamily(instrument.family) : nullptr;
        if (instrument.instrument == nullptr && preset == nullptr && instrument.preset == nullptr)
            return;
        if (instrument.preset != nullptr)
            preset = komites::KomitesPresets::find(instrument.preset);
        auto entry = preset != nullptr ? object({ { "preset", preset->id } }) : object({ { "instrument", instrument.instrument } });
        if (instrument.track != nullptr) {
            setProp(entry, "name", instrument.track);
            setProp(entry, "style", instrument.style);
        }
        list.add(entry);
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
            if (juce::StringArray { "rhodes", "congas" }.contains(word))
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
    if (feel.isNotEmpty())
        for (auto& entry : list)
            if (entry.hasProperty("style"))
                setProp(entry, "style", feel + ", " + entry["style"].toString());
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
    if (! places.empty()) {
        onlyThere(args);
        says << (feel.isNotEmpty() || bpm > 0.0 ? ", in " : " in ") << sectionNames(places, facts);
    }
    auto request = change(says, {}, { { "live.band", args } });
    request.usesMagenta = true;
    request.isGuess = ! asked;
    return request;
}

Request newTrack(const juce::String& typed, const juce::String& s, const SongFacts& facts)
{
    const auto title = [](const juce::String& words) {
        auto each = split(words);
        for (auto& word : each)
            word = capital(word);
        return join(each);
    };
    const auto audioTrack = [](const juce::String& name, bool armed) {
        std::vector<PlainRequest::Step> steps { { "track.create", object({ { "name", name }, { "kind", "audio" } }) } };
        if (armed)
            steps.push_back({ "mixer.set", object({ { "trackId", "$new" }, { "arm", true } }) });
        return change("Add an audio track \"" + name + "\"" + (armed ? ", ready to record" : ""),
                      name + (several(name) ? " are " : " is ") + (armed ? "ready. Press R to record." : "there."), std::move(steps));
    };

    static const juce::String moreVoices = "(?:backing|background|lead|double|harmony) (?:vocals?|voices?)|vocal harmon(?:y|ies)|harmonies|choir vocals";
    if (const auto record = fits(s, "(?:record|sing) (new |another |second )?(vocals?|voice|singing|guitar|bass|piano|keys|sax|violin|percussion|harmony|mic|microphone|" + moreVoices + ")(?: track)?")) {
        // "The vocals", "vocals again" and an empty track for them: the one that is there.
        const auto tracks = record.has(1) ? std::vector<Track> {} : Finder(facts).tracksFor(record[2]);
        const auto thatOne = fits(typed.toLowerCase(), ".*\\b(?:the|my|again|once more)\\b.*");
        if (tracks.size() == 1 && ! tracks[0].player && ! tracks[0].takesNotes && (thatOne || ! tracks[0].hasAudio)) {
            auto request = change("Get " + tracks[0].name + " ready to record", tracks[0].name + (several(tracks) ? " are " : " is ") + "ready. Press R to record.",
                                  { { "mixer.set", object({ { "trackId", tracks[0].id }, { "arm", true } }) } });
            request.undoName.clear(); // nothing in the song changes
            return request;
        }
        if (fits(record[2], moreVoices))
            return audioTrack(title(record[2]), true);
        const auto what = nameWords(record[2])[0];
        return audioTrack(what == "vocal" ? "Vocals" : what == "mic" || what == "microphone" ? "Audio" : capital(record[2]), true);
    }
    if (const auto more = fits(s, "(?:add |new |create |make )(" + moreVoices + ")(?: track)?"))
        return audioTrack(title(more[1]), true);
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

} // namespace kantus::plain
