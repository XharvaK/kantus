#include "tests/CommandMonkey.h"

#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/MarkerController.h"
#include "engine/ProjectController.h"
#include "engine/SongRepair.h"
#include "engine/UndoScope.h"

#include <cmath>
#include <iostream>
#include <map>
#include <optional>
#include <vector>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #define PSAPI_VERSION 2
 #include <windows.h>
 #include <psapi.h>
#endif

namespace kantus::tests {

double memoryInUse()
{
   #if JUCE_WINDOWS
    PROCESS_MEMORY_COUNTERS_EX counters {};
    if (GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters), sizeof(counters)))
        return static_cast<double>(counters.PrivateUsage) / (1024.0 * 1024.0);
   #endif
    return 0.0;
}

namespace te = tracktion;

namespace {

/** Values that fit a command's schema, with ids of things that are in the song. */
class ValueMaker final {
public:
    ValueMaker(AudioSession& sessionToUse, juce::Random& randomToUse) : session(sessionToUse), random(randomToUse) {}

    juce::var argumentsFor(const CommandSpec& spec) { return valueFor(spec.argumentSchema, {}, 0); }

private:
    juce::var pick(const juce::Array<juce::var>& list) { return list.isEmpty() ? juce::var() : list[random.nextInt(list.size())]; }

    juce::var idFor(const juce::String& name)
    {
        auto& edit = session.getEdit();
        juce::Array<juce::var> ids;
        const auto isAbout = [&name](const char* thing) { return name.containsIgnoreCase(thing); };

        if (isAbout("marker") || name == "section") {
            for (const auto& marker : MarkerController::getMarkers(edit))
                ids.add(marker.markerId);
            if (name.startsWith("before"))
                ids.add(0);
        } else if (isAbout("clip") || isAbout("region")) {
            for (auto* track : te::getAudioTracks(edit))
                for (auto* clip : track->getClips())
                    ids.add(clip->itemID.toString());
        } else if (isAbout("plugin")) {
            for (auto* plugin : te::getAllPlugins(edit, false))
                ids.add(plugin->itemID.toString());
        } else if (isAbout("track") || name == "listensTo" || name == "stackId") {
            for (auto* track : te::getAudioTracks(edit))
                ids.add(track->itemID.toString());
        }
        return pick(ids);
    }

    juce::var textFor(const juce::String& name)
    {
        static const std::map<juce::String, juce::Array<juce::var>> known {
            { "chords", { "Am F C G", "C | Dm G", "Em" } },     { "symbol", { "Am", "G7", "Bb" } },
            { "key", { "A minor", "C major", "Eb" } },          { "style", { "funky", "slow jazz brushes", "" } },
            { "role", { "bass", "drums", "keys" } },            { "instrument", { "bass", "drums", "guitar" } },
            { "xmlTypeName", { "4bandEq", "reverb", "delay", "compressor", "volume" } },
            { "parameterId", { "volume", "pan", "level" } },    { "pattern", { "x...x...x...x...", "x.x.x.x." } },
            { "color", { "#ff8800", "4488cc" } },               { "colour", { "#ff8800", "4488cc" } },
        };
        if (const auto found = known.find(name); found != known.end())
            return pick(found->second);
        static const juce::Array<juce::var> words { "Big Part", "Verse", "x", "", "A name that is a good deal longer than any label in the window has room for", "C" };
        return pick(words);
    }

    juce::var numberFor(const juce::var& schema, bool whole)
    {
        const bool hasLow = schema.hasProperty("minimum"), hasHigh = schema.hasProperty("maximum");
        double low = hasLow ? static_cast<double>(schema["minimum"]) : hasHigh ? static_cast<double>(schema["maximum"]) - 32.0 : 0.0;
        double high = hasHigh ? static_cast<double>(schema["maximum"]) : low + 32.0;
        if (random.nextInt(4) == 0)
            high = low;
        else if (random.nextInt(8) == 0)
            low = high;
        const double value = low + random.nextDouble() * (high - low);
        if (whole)
            return static_cast<int>(std::lround(value));
        return random.nextBool() ? std::round(value) : value;
    }

    juce::var valueFor(const juce::var& schema, const juce::String& name, int depth)
    {
        if (const auto* forms = schema["anyOf"].getArray(); forms != nullptr && ! forms->isEmpty())
            return valueFor((*forms)[random.nextInt(forms->size())], name, depth);
        if (const auto* options = schema["enum"].getArray(); options != nullptr && ! options->isEmpty())
            return pick(*options);

        const auto type = schema["type"].toString();
        if (type == "boolean")
            return name != "async" && random.nextBool();
        if ((type == "string" || type == "integer") && random.nextInt(12) > 0)
            if (const auto id = idFor(name); ! id.isVoid())
                return type == "string" ? juce::var(id.toString()) : id;
        if (type == "string")
            return textFor(name);
        if (type == "number" || type == "integer")
            return numberFor(schema, type == "integer");

        if (type == "array") {
            juce::Array<juce::var> items;
            const int least = juce::jmax(random.nextInt(5) == 0 ? 0 : 1, static_cast<int>(schema["minItems"]));
            for (int i = least + random.nextInt(3); --i >= 0;)
                items.add(valueFor(schema["items"], name.endsWith("s") ? name.dropLastCharacters(1) : name, depth + 1));
            return items;
        }

        auto* made = new juce::DynamicObject();
        const juce::var result(made);
        const auto* required = schema["required"].getArray();
        if (const auto* properties = schema["properties"].getDynamicObject(); properties != nullptr && depth < 5)
            for (const auto& property : properties->getProperties())
                if ((required != nullptr && required->contains(property.name.toString())) || random.nextInt(3) == 0)
                    made->setProperty(property.name, valueFor(property.value, property.name.toString(), depth + 1));
        return result;
    }

    AudioSession& session;
    juce::Random& random;
};

/** Where two states of the song differ. Playback and the window's own notes about itself are not the song. */
void findDifferences(const juce::ValueTree& a, const juce::ValueTree& b, const juce::String& path, juce::StringArray& found)
{
    static const juce::StringArray notTheSong { "TRANSPORT", "VIEWSTATE" };
    static const juce::StringArray notASetting { "lastSignificantChange", "kantusShowGlobalTracks", "projectID", "alwaysUseRelativePaths",
        // the engine's second note of a fader under a curve, made only where the curve is away from it at that moment
        "parameters" }; // the others: a clock, what the window shows, and what a file has for itself
    const bool isChord = a.getType().toString() == "PROGRESSIONITEM"; // the engine fills in its name when it is first read
    if (notTheSong.contains(a.getType().toString()))
        return;

    const auto here = path + "/" + a.getType().toString() + (a.hasProperty("name") ? "(" + a["name"].toString() + ")" : juce::String());
    juce::StringArray names;
    for (const auto* tree : { &a, &b })
        for (int i = 0; i < tree->getNumProperties(); ++i)
            names.addIfNotAlreadyThere(tree->getPropertyName(i).toString());
    const bool goesToATrack = a.getType().toString() == "DEVICE" && a.hasProperty("targetID"); // its number moves when tracks do
    for (const auto& name : names) {
        if (notASetting.contains(name) || ((isChord || goesToATrack) && name == "name"))
            continue;
        const auto was = a[juce::Identifier(name)], is = b[juce::Identifier(name)];
        if (was == is || was.toString() == is.toString())
            continue;
        const bool numbers = was.toString().containsOnly("0123456789.-e") && is.toString().containsOnly("0123456789.-e")
                             && was.toString().isNotEmpty() && is.toString().isNotEmpty();
        if (name == "bypass" && ! static_cast<bool>(was) && ! static_cast<bool>(is))
            continue; // not stored and stored as off are the same
        if (numbers && std::abs(was.toString().getDoubleValue() - is.toString().getDoubleValue()) < 1.0e-6)
            continue;
        found.add(here + "@" + name + ": \"" + was.toString().substring(0, 60) + "\" became \"" + is.toString().substring(0, 60) + "\"");
    }

    // Kantus places the players' own plugins and gives tracks their inputs by itself, outside the history.
    const auto childrenOf = [](const juce::ValueTree& tree) {
        static const juce::StringArray placedByKantus { "INPUTDEVICES", "PLUGIN:kantusKomitesTap", "PLUGIN:kantusKomitesPlayer" };
        std::pair<juce::StringArray, std::vector<juce::ValueTree>> result;
        for (const auto& child : tree) {
            const auto type = child.getType().toString() + (child.hasProperty("type") ? ":" + child["type"].toString() : juce::String());
            const bool emptyHolder = type == "MODIFIERASSIGNMENTS" && child.getNumChildren() == 0;
            if (! emptyHolder && ! placedByKantus.contains(type)) {
                result.first.add(type);
                result.second.push_back(child);
            }
        }
        return result;
    };
    const auto [typesA, inA] = childrenOf(a);
    const auto [typesB, inB] = childrenOf(b);
    if (typesA != typesB) {
        // Only from where they part.
        int same = 0;
        while (same < juce::jmin(typesA.size(), typesB.size()) && typesA[same] == typesB[same])
            ++same;
        const auto rest = [same](const juce::StringArray& types) { return types.joinIntoString(" ", juce::jmax(0, same - 1)); };
        found.add(here + ": [" + rest(typesA) + "] became [" + rest(typesB) + "]");
        return;
    }
    for (std::size_t i = 0; i < inA.size(); ++i)
        findDifferences(inA[i], inB[i], here, found);
}

/** A copy whose lists stand in a fixed order: opening a song puts its tracks after its lists and a
    track's regions before its plugins, by time. Tracks and plugins stay in theirs, because it counts. */
juce::ValueTree inOrder(const juce::ValueTree& tree)
{
    auto copy = juce::ValueTree(tree.getType());
    copy.copyPropertiesFrom(tree, nullptr);
    std::vector<juce::ValueTree> children(tree.begin(), tree.end());
    const auto place = [](const juce::ValueTree& t) {
        const bool counts = te::TrackList::isTrack(t) || t.hasType(te::IDs::PLUGIN);
        return counts ? t.getType().toString().fromLastOccurrenceOf("FOLDER", false, false)
                      : "~" + t.getType().toString() + (te::Clip::isClipState(t) ? t["id"].toString().paddedLeft('0', 12) : juce::String());
    };
    std::stable_sort(children.begin(), children.end(), [&](const juce::ValueTree& x, const juce::ValueTree& y) { return place(x) < place(y); });
    for (const auto& child : children)
        copy.appendChild(inOrder(child), nullptr);
    return copy;
}

/** The first of them, or nothing. */
juce::String differenceBetween(const juce::ValueTree& a, const juce::ValueTree& b, const juce::String& path)
{
    juce::StringArray found;
    findDifferences(a, b, path, found);
    return found[0];
}

/** Which track goes where: "Keys to Room, Strings to Room". */
juce::String outputsOf(te::Edit& edit)
{
    juce::StringArray all;
    for (auto* track : te::getAudioTracks(edit))
        if (auto* there = track->getOutput().getDestinationTrack())
            all.add(track->getName() + " to " + there->getName());
    return all.joinIntoString(", ");
}

/** A small song with something of everything, so that most commands have something to work on. */
void writeSomethingToWorkOn(AudioSession& session, CommandService& service)
{
    const auto run = [&service](const char* id, const juce::String& arguments) {
        return service.execute(id, juce::JSON::parse(arguments), {}, std::nullopt, false, true).readback;
    };
    run("live.band", R"({"players":[{"instrument":"bass"},{"instrument":"drums"}],"tempo":96,"sections":[{"name":"Verse","bars":4},{"name":"Chorus","bars":4}]})");
    run("chord.write", R"({"chords":"Am F C G","bar":1})");
    run("track.create", R"({"name":"Keys","kind":"instrument"})");
    run("track.create", R"({"name":"Strings","kind":"instrument"})");
    for (auto* track : te::getAudioTracks(session.getEdit())) {
        const auto id = track->itemID.toString();
        const auto clip = run("clip.createMidi", R"({"trackId":")" + id + R"(","startBeat":0,"lengthBeats":8,"name":"Riff"})")["clipId"].toString();
        run("midi.addNotes", R"({"clipId":")" + clip + R"(","notes":[{"pitch":57,"startBeat":0,"lengthBeats":1,"velocity":90},{"pitch":60,"startBeat":1,"lengthBeats":2,"velocity":70},{"pitch":64,"startBeat":1,"lengthBeats":2,"velocity":100}]})");
        run("clip.createAlias", R"({"clipId":")" + clip + R"(","startBeat":16})");
        run("kantus.pattern.create", R"({"trackId":")" + id + R"(","startBeat":24,"name":"Beat"})");
    }
    auto& project = session.getProjectController();
    if (auto* bus = project.addAuxBusTrack("Room", project.allocateNextAuxBusNumber()))
        for (auto* track : te::getAudioTracks(session.getEdit()))
            if (track->getName() == "Keys" || track->getName() == "Strings")
                track->getOutput().setOutputToTrack(bus);
    run("snapshot.save", R"({"name":"Verse"})");
    run("comment.add", R"({"body":"Louder here","author":"x"})");
}

} // namespace

CommandMonkeyResult runCommandMonkey(AudioSession& session, int count, int seed, bool printEach,
                                     const std::function<juce::String()>& whilePlaying)
{
    // Files, rendering, listening to audio, playing, plugins outside Kantus, and other people's work.
    static const juce::StringArray leftOut { "analysis.", "audio.", "render.", "ui.", "project.", "kantus.project.", "kantus.library.", "library.",
                                             "kantus.chord.detect", "kantus.tempo.analyze", "plugin.rescan", "plugin.ir.", "session.checkout",
                                             "session.commit", "session.setAudioThreads", "record.", "rehearse.", "transport.", "history.",
                                             "job.", "live.jam", "live.keepLast", "live.freeze", "live.toMidi", "live.write", "kantus.midiLearn." };
    std::vector<const CommandSpec*> usable;
    for (const auto& spec : CommandService::specs())
        if (std::none_of(leftOut.begin(), leftOut.end(), [&spec](const juce::String& prefix) { return spec.id.startsWith(prefix); }))
            usable.push_back(&spec);

    juce::Random random(seed);
    ValueMaker values(session, random);
    CommandService service(session);
    auto& edit = session.getEdit();
    auto& history = edit.getUndoManager();
    CommandMonkeyResult result;
    juce::StringArray told;
    writeSomethingToWorkOn(session, service);

    for (int turn = 1; turn <= count; ++turn) {
        const auto& spec = *usable[static_cast<std::size_t>(random.nextInt(static_cast<int>(usable.size())))];
        const auto arguments = values.argumentsFor(spec);
        if (printEach)
            std::cout << "      " << turn << "  " << spec.id << " " << juce::JSON::toString(arguments, true).substring(0, 240) << std::endl;

        if (whilePlaying) {
            const auto someBeat = [&random] { return static_cast<double>(random.nextInt(40)); };
            if (! session.isPlaying() || random.nextInt(12) == 0)
                session.togglePlay();
            if (random.nextInt(6) == 0)
                session.setCycleEnabled(random.nextBool());
            if (random.nextInt(8) == 0)
                session.setCycleRangeBeats(someBeat(), someBeat());
            if (random.nextInt(8) == 0)
                service.execute("transport.setPosition", juce::JSON::parse("{\"beat\": " + juce::String(someBeat()) + "}"));

            const auto outcome = service.execute(spec.id, arguments, {}, std::nullopt, false, true);
            (outcome.errorCode.isEmpty() ? result.ran : result.refused)++;
            const auto listen = [&](const char* after) {
                if (const auto wrong = whilePlaying(); wrong.isNotEmpty() && ! told.contains(spec.id + wrong)) {
                    told.add(spec.id + wrong);
                    result.problems.add(spec.id + " " + juce::JSON::toString(arguments, true).substring(0, 200) + after + ": " + wrong);
                }
            };
            listen("");
            if (random.nextInt(3) == 0 && session.getProjectController().undo()) {
                ++result.undone;
                listen(", undone");
                if (random.nextBool()) {
                    session.getProjectController().redo();
                    listen(", done again");
                }
            }
            continue;
        }

        // Now and then the song is saved before and after, as it is while somebody works on it.
        const bool saved = random.nextInt(4) == 0;
        if (saved)
            edit.flushState();
        // Now and then there is something to redo, which only a change may take away.
        const bool tookBack = history.canUndo() && random.nextInt(4) == 0 && session.getProjectController().undo();
        const auto before = edit.state.createCopy();
        const auto wentTo = outputsOf(edit);
        const auto place = undo::makeHistoryPositionSignature(history);
        const auto outcome = service.execute(spec.id, arguments, {}, std::nullopt, false, true);
        const bool changed = undo::makeHistoryPositionSignature(history) != place;
        (outcome.errorCode.isEmpty() ? result.ran : result.refused)++;

        const auto complain = [&](const juce::String& what) {
            if (told.contains(spec.id + what.upToFirstOccurrenceOf(" ", false, false)))
                return;
            told.add(spec.id + what.upToFirstOccurrenceOf(" ", false, false));
            result.problems.add(spec.id + " " + juce::JSON::toString(arguments, true).substring(0, 200) + ": " + what);
        };

        const bool looksOnly = spec.safetyClass == "read" || outcome.errorCode.isNotEmpty();
        if (looksOnly && tookBack && ! history.canRedo())
            complain("forgot what could be redone");
        if (changed && spec.safetyClass == "read")
            complain("read but left an undo step \"" + history.getUndoDescription() + "\"");

        if (! changed) {
            const auto difference = differenceBetween(before, edit.state, {});
            if (outcome.errorCode.isNotEmpty() && difference.isNotEmpty())
                complain("refused but changed " + difference);
            else if (spec.safetyClass == "read" && difference.isNotEmpty())
                complain("read but changed " + difference);
            if (tookBack)
                session.getProjectController().redo();
            continue;
        }

        if (history.getUndoDescription().isEmpty())
            complain("nameless: the undo step says nothing");
        if (outcome.errorCode.isNotEmpty())
            complain("refused but left an undo step \"" + history.getUndoDescription() + "\", " + outcome.errorMessage);

        if (saved)
            edit.flushState();
        // The engine sorts moved regions a moment later, or an Undo before that does it. Half of the
        // time it has already happened.
        const bool settled = result.undone % 2 == 0;
        if (settled)
            undo::sealOpenTransaction(edit);
        const auto after = edit.state.createCopy();
        const auto goesTo = outputsOf(edit);
        int steps = 0;
        while (history.canUndo() && undo::makeHistoryPositionSignature(history) != place && steps < 20) {
            session.getProjectController().undo();
            ++steps;
        }
        if (steps != 1)
            complain("took " + juce::String(steps) + " undo steps");
        // Settings beside the tracks have no order, and the sort may have moved them.
        if (const auto difference = differenceBetween(inOrder(before), inOrder(edit.state), {}); difference.isNotEmpty())
            complain("undo left " + difference);
        if (const auto now = outputsOf(edit); now != wentTo)
            complain("undo sent tracks elsewhere: \"" + wentTo + "\" became \"" + now + "\"");
        for (int i = 0; i < steps; ++i)
            session.getProjectController().redo();
        if (const auto difference = settled ? differenceBetween(after, edit.state, {})
                                            : differenceBetween(inOrder(after), inOrder(edit.state), {});
            difference.isNotEmpty())
            complain("redo left " + difference);
        if (const auto now = outputsOf(edit); now != goesTo)
            complain("redo sent tracks elsewhere: \"" + goesTo + "\" became \"" + now + "\"");
        ++result.undone;
    }

    if (whilePlaying)
        return result;

    // Saved and opened again it is the same song.
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("KantusMonkey_" + juce::Uuid().toString());
    const auto bundle = folder.getChildFile("Song.kantus");
    folder.createDirectory();
    auto& project = session.getProjectController();
    if (! project.saveProjectBundle(bundle)) {
        result.problems.add("the song could not be saved");
    } else {
        const auto here = edit.state.createCopy();
        const auto goes = outputsOf(edit);
        if (auto looked = here.createCopy(); song_repair::putRight(looked) > 0)
            result.problems.add("a healthy song would be called damaged: " + differenceBetween(here, looked, {}));
        if (const auto opened = project.loadProjectBundle(bundle); opened == nullptr) {
            result.problems.add("the saved song could not be opened");
        } else {
            opened->flushState();
            juce::StringArray differences;
            findDifferences(inOrder(here), inOrder(opened->state), {}, differences);
            for (int i = 0; i < juce::jmin(12, differences.size()); ++i)
                result.problems.add("opened again, the song has other things in it: " + differences[i]);
            if (const auto now = outputsOf(*opened); now != goes)
                result.problems.add("opened again, tracks go elsewhere: \"" + goes + "\" became \"" + now + "\"");
        }
    }
    folder.deleteRecursively();
    return result;
}

void runRandomCommandSelfTests(const std::function<void(const juce::String&, bool)>& check)
{
    // Kantus puts the plugin that lets a player listen on a track outside the undo history. An Undo
    // after that takes away what its step added, not whatever has moved into its place.
    {
        juce::UndoManager history;
        juce::ValueTree track("TRACK");
        const auto make = [](const char* name) { return juce::ValueTree("CLIP", { { "name", name } }); };
        const auto names = [&track] {
            juce::StringArray all;
            for (const auto& child : track)
                all.add(child["name"].toString());
            return all.joinIntoString("");
        };
        for (const auto* name : { "A", "B", "C" })
            track.appendChild(make(name), nullptr);

        history.beginNewTransaction();
        track.appendChild(make("D"), &history);
        track.addChild(make("x"), 0, nullptr);
        history.undo();
        const auto added = names();
        history.redo();
        const auto addedAgain = names();

        history.beginNewTransaction();
        track.removeChild(track.getChildWithName("CLIP").getSibling(2), &history); // B
        track.addChild(make("y"), 0, nullptr);
        history.undo();
        const auto removed = names();
        history.redo();
        const auto removedAgain = names();
        history.undo();

        history.beginNewTransaction();
        track.moveChild(2, 5, &history); // A behind D
        const auto moved = names();
        track.removeChild(0, nullptr);
        history.undo();
        const auto movedBack = names();
        check("Undo_TakesBackWhatItAddedWhenOthersCameOutsideTheHistory (" + added + " " + addedAgain + " " + removed + " " + removedAgain + ")",
              added == "xABC" && addedAgain == "xABCD" && removed == "yxABCD" && removedAgain == "yxACD");
        check("Undo_MovesTheSameChildBack (" + moved + " " + movedBack + ")", moved == "yxBCDA" && movedBack == "xABCD");
    }

    for (const int seed : { 104, 106 }) { // 106: a deleted track with a volume curve on a region comes back
        AudioSession session(false);
        session.getProjectController().resetToEmptyProject(session.getPluginHostManager());
        const auto result = runCommandMonkey(session, 900, seed, false);
        for (const auto& problem : result.problems)
            std::cout << "      " << problem << std::endl;
        check("Random_CommandsLeaveNothingBehindWhenUndone (seed " + juce::String(seed) + ": " + juce::String(result.ran) + " ran, "
                  + juce::String(result.undone) + " undone and done again)",
              result.problems.isEmpty() && result.undone > 100);
    }
}

} // namespace kantus::tests
