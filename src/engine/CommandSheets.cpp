#include "engine/CommandSheets.h"

#include "engine/CapabilityExporter.h"
#include "engine/KomitesPresets.h"
#include "engine/McpToolCatalog.h"

#include <algorithm>
#include <unordered_map>

namespace kantus {

namespace {

constexpr const char* kFolder = "Commands";
constexpr const char* kIndexFile = "INDEX.md";

struct Note {
    const char* id;
    const char* words;
};

// Only what a name and its fields can't say: what happens, what comes back, what to do next.
constexpr Note kNotes[] = {
    { "live.create", "Adds one Magenta player: an audio track whose part Magenta plays. Give a preset from the list below or one the user saved (live.status names those), or a role with a style in plain words. It makes the track and nothing sounds yet: write a part with live.write, or let it play live with live.set." },
    { "live.band", "Sets up a whole band in one step: players, tempo, sections, chords and one feel for all of them. The best start for \"make me a song like this\". update_or_create changes the players that fit and adds the missing ones; add always adds. chords are bars from bar 1, such as \"Dm7 | Bbmaj7 | Gm7 | A7 Dm7\", and are not repeated. sections are made only in a song that has none. The players it makes or changes write their parts at once, one after the other, for the whole song or for the cycle while it is on; they land as takes, and live.arrange right after still counts. live true lets them play along live instead, two at most. onlyIn, a list of markerIds, has new players play and write only in those sections, such as claps in the chorus." },
    { "live.set", "Changes how a player plays. preset gives it another sound from the list below, or one the user saved (live.status names those); the other values then change that. style is free text about instrument, playing and mood. live turns the player on or off while the song plays. follow says how closely it answers what it hears, variation how much it strays, styleAmount how firmly it keeps to its style. listensTo names the tracks it hears; an empty list means the whole song." },
    { "live.sectionStyle", "Gives a player another style in one section, or silence with tacet. clear takes the section's entry away again." },
    { "live.arrange", "Does what live.sectionStyle does for many sections and players at once, as one step. Use it for the shape of a whole song: who plays where, and how. Written parts keep playing as they were until live.write with changed true." },
    { "live.write", "Has the player write its part for a section, the cycle or a beat range, in the background, faster than playing it. Answers at once; the finished part lands on the player's track as a take. Writing again adds another take beside the first. style plays this one take in other words and leaves the player as it is: write twice with two styles for two versions to compare. changed true, without a place and with or without a trackId, writes just the bars that no longer fit since chords, styles, energy or tempo changed: use it after such a change to parts that are written. live.status tells how far it is. cancel stops it." },
    { "live.playAs", "Has Magenta play something that is in the song already as another instrument, with the same notes and timing: a hum as a saxophone, a beatbox as a drum kit, a MIDI piano as a string quartet. as says what in plain words, such as \"tenor saxophone, breathy\". It plays every region of trackId that sounds, or only clipId. Answers at once; the result lands on a new track under the old one, whose regions are muted then unless keepOriginal is true. closeness from 0 to 1 says how closely it stays to the original, 0.5 without it. A MIDI part waits until the song stops playing. live.status tells how far it is under playingAs. cancel stops it." },
    { "live.keepLast", "Keeps what the player just played as a take: the last pass, or the newest complete lap of a cycle." },
    { "live.toMidi", "Turns a player's take into notes on a new MIDI track. Without clipId it takes the player's active take." },
    { "live.freeze", "Fixes a player's part as audio, so it no longer needs Magenta. on: false makes it a player again." },
    { "live.jam", "Lets the players answer the user's live input while the song is stopped." },
    { "live.jamKeep", "Keeps the last seconds of a jam in one step: what the user played on their track, and each player's answer as a take. Without trackId it keeps every player that jams, without seconds all there is, up to two minutes." },
    { "live.status", "Says whether Magenta is ready, every player's track, preset, style and state, and the sounds the user saved. Read it before promising sound." },

    { "section.list", "Every section with its markerId, name, start and end, in song order." },
    { "section.move", "Moves a section with all its music in front of another one. beforeMarkerId 0 means the end of the song." },
    { "section.copy", "Copies a section with all its music to a place in front of another one. beforeMarkerId 0 means the end of the song." },
    { "section.delete", "Deletes a section and its music, and closes the gap. When it holds recordings, Kantus asks the user first." },
    { "section.insert", "Opens an empty section, with silence on every track." },
    { "section.double", "Repeats a section right after itself, as one longer section." },
    { "section.leadIn", "What happens right before a section starts, on top of the music: roll is a snare roll that speeds up, sweep filters the low end away, swell is a cymbal that swells, buildUp is those three together, tape slows the music down to a standstill, stop silences everything until the section starts. Each is a length in beats that ends at the section: -1 the usual length, 0 takes it off, and one that isn't named stays as it is. playsThrough lists the trackIds that play on through it. It belongs to the section and moves with it; no region changes. Nothing can lead into the section that starts the song. section.list says what is there under leadIn." },
    { "bars.copy", "Plays the bars fromBar to toBar again from atBar on, on every track, with their chords. Empty bars there are filled; music that is there moves later to make room. For a whole section use section.copy." },
    { "bars.insert", "Opens empty bars at atBar on every track; what follows moves later. The section around that place gets longer. When atBar is where a section ends, give its markerId to make that one longer." },
    { "bars.delete", "Takes the bars fromBar to toBar out on every track, with their chords, and closes the gap. When they hold recordings, Kantus asks the user first. To make a section shorter, delete its last bars." },
    { "track.rest", "Silences one track in a section (markerId) or between two beats, or lets it play there again with rests false. Regions are cut and muted, takes stay, nothing is deleted. A Magenta player then also rests there live and in what it writes." },
    { "section.split", "Cuts one section in two at a beat. The music stays where it is." },
    { "marker.add", "kind section (the default) names a stretch of the song that the players read, such as Verse. kind marker puts a flag at one place, a note for the user that nothing reads as structure." },
    { "marker.list", "Sections and flags together, in song order. kind says which is which." },
    { "marker.move", "Moves a flag, or a section's start. The music stays where it is; section.move takes the music along." },
    { "marker.resize", "Sets a section's length. A flag has none." },
    { "marker.remove", "Removes a flag, or a section's name and edges. The music stays." },
    { "marker.cycleToMarker", "Sets the cycle to a section, or from a flag to whatever comes next." },

    { "rehearse.start", "Loops a section with the band live and records the user's armed tracks on every lap. Only when the user asked for it: it starts recording." },
    { "rehearse.keep", "Keeps the lap that just ended as the active take on every track and stops. keepRolling marks it and goes on." },

    { "audio.toMidi", "Turns a recording into notes. mode melody or bass for one voice at a time, polyphonic for chords, drums for beats. With writeMidi false it only tells what it heard. Runs in the background: read job.status with the jobId it answers." },
    { "audio.extractTempoAndChords", "Hears a recording's tempo and chords and can set them for the song. Runs in the background: read job.status." },
    { "audio.humToBand", "Turns a hum into notes with chords and MIDI parts under it. For a band that Magenta plays, use audio.songSketch." },
    { "audio.songSketch", "Makes a song from a hum, a beatbox (kind: beat) or a voice memo: tempo, key, chords, sections and Magenta players around it, who write their parts at once. feel is the mood in plain words. Runs in the background: read job.status." },
    { "kantus.tempo.analyze", "A quick tempo from the hits in a recording, for drums and other clear beats. apply clip stretches the recording to the song's tempo. For anything sung or played, use audio.extractTempoAndChords." },
    { "kantus.chord.detect", "Hears the chords in a region, notes or audio. With write they go onto the chord track; without it they are only told." },
    { "chord.repeat", "Plays the chords of the bars fromBar to toBar again from atBar on, over and over up to and including untilBar, over the chords that are there." },
    { "chord.write", "Writes a row of chords from a bar on, over what is there: \"Am Dm7 F G\" is one a bar, \"C | Am F | G\" puts two in the second bar. bars repeats the row until it is that many bars long, such as the length of a section. Use it for more than one chord. Magenta players and the composing commands follow the chords." },
    { "chord.add", "Writes one chord on the chord track, such as Am7 or F#m, wherever it starts. It lasts one bar unless lengthBeats says otherwise, and takes the place of what was there." },
    { "chord.set", "Gives a chord another name, and with lengthBeats another length. A longer one takes the place of what it reaches over." },
    { "tempo.set", "Changes the song's tempo, or the tempo change at index." },

    { "job.status", "How far a background job is, and its result when it is done." },
    { "render.export", "Bounces the song or the cycle to a file in the background: read render.status with the jobId. Only when the user asked for it." },
    { "project.save", "Saves the song. Only when the user asked for it: Kantus keeps its own safety copies." },
    { "record.captureLastTake", "Keeps what the user just played on a MIDI track though nothing was recording." },
    { "batch.apply", "Runs several commands in order. If one fails, none of them happened. Later ops can use what earlier ones made." },
    { "history.undo", "Takes back your own last steps. The user's steps stay unless force is true, and then only when they asked for it." },
    { "history.redo", "Brings back what history.undo took away." },
    { "snapshot.save", "Remembers the mix under a name. Kantus already lets the user hear the song as it was before your request, so this is only for mixes they want to keep." },
    { "snapshot.toggleAb", "Switches between two saved mixes at matched loudness." },

    { "mixer.set", "Volume, pan, mute, solo, record arm, monitoring and sends of one track, or with trackId \"master\" the volume of the whole song. A track whose volume is automated keeps its fader: use mixer.setTrim there." },
    { "mixer.setTrim", "Makes a track louder or softer before its fader, so its volume automation stays as it is." },
    { "level.change", "Makes a track louder or softer in one section (markerId) or between two beats, as points on its volume curve. Without trackId the whole song." },
    { "level.fade", "Fades a track in from silence or out to it, over a section or between two beats. Without trackId the whole song, such as the last four or eight bars." },
    { "level.flat", "Takes the fades and level changes off a track, or without trackId off the whole song. The fader stays where it is." },
    { "tone.change", "Makes a track brighter, darker, warmer, fuller, thinner, clearer or less muddy, boomy, boxy or harsh with its EQ, or cuts the rumble under it (cut_lows). Adds an EQ when it has none. amountDb is 3 unless you say so." },
    { "effect.amount", "More or less of a reverb, an echo, a chorus, drive or compression on a track, or none. more adds the effect when it isn't there." },
    { "mix.duck", "Makes a track dip whenever another one plays, such as the bass under the kick: a compressor that listens to that track." },
    { "song.transpose", "Moves the whole song up or down in semitones: notes, recordings in regions, and the chords. Drums stay, and so do takes, which readback names; have the Magenta players write again (live.write changed). With trackId only that track." },
    { "track.duplicate", "Copies a track with its sound, regions, takes and volume curve onto a new one below it. withMusic false: only the sound and the settings." },
    { "track.quantize", "Moves a track's notes onto a grid when they play. The notes stay as they were played." },
    { "library.loadPatch", "Loads a complete sound on a track: instrument, effects and sends. The regions stay." },
    { "midi.clean", "Tidies played notes: drops the very short ones, fixes overlaps, moves them towards the grid. Only on the user's playing when they asked for it." },
    { "region.setMidiParams", "Quantize, velocity and delay as a setting of the region. The notes themselves stay as played." },
    { "clip.createAudio", "Puts an audio file from this computer on a track." },
    { "clip.join", "Makes one region of two or more on the same track: notes as they play, with their loops, and recordings as one new audio file without the track's effects. clipIds in the answer names what is there now." },
    { "track.delete", "Deletes a track with everything on it. When it holds recordings, Kantus asks the user first." },
    { "clip.delete", "Deletes a region. When it is a recording, Kantus asks the user first." },

    { "state.summary", "The song in short: tempo, key, tracks and what is playing. The best first look." },
    { "state.get", "The song in full, with every track, region and id. Long: read state.summary first." },
    { "session.arrangementSheet", "Who plays in which section, as a table." },
    { "session.scoreSheet", "The notes and chords, bar by bar." },
    { "analysis.measureEdit", "Loudness, true peak and clipping of the song or a part of it." },
    { "analysis.masking", "Where two tracks cover each other, by frequency." },
    { "analysis.lintScore", "Checks written notes for range, muddy low chords and flat velocities." },
    { "analysis.renderEvidence", "Pictures and numbers of how a part sounds: spectrogram, waveform and balance." },
    { "ui.highlight", "Points at bars or tracks in the song for the user. Changes nothing." },
};

// Not for Auris: they swap the whole song or its raw file, or set up this computer.
constexpr const char* kNotForAuris[] = {
    "schema.list", "command.list", "session.checkout", "session.commit", "session.setAudioThreads",
    "kantus.project.newFromTemplate", "kantus.midiLearn.arm", "kantus.midiLearn.bind",
    "kantus.midiLearn.clear", "kantus.midiLearn.list", "plugin.rescan", "plugin.hide", "plugin.enable",
};

juce::var propertyOf(const juce::var& source, const char* name)
{
    auto* object = source.getDynamicObject();
    return object != nullptr ? object->getProperty(name) : juce::var();
}

const juce::NamedValueSet* fieldsOf(const juce::var& schema)
{
    auto* fields = propertyOf(schema, "properties").getDynamicObject();
    return fields != nullptr ? &fields->getProperties() : nullptr;
}

/** A place in the song: the one object shape that comes back all over the commands. */
bool isPlace(const juce::var& schema)
{
    const auto* fields = fieldsOf(schema);
    return fields != nullptr && fields->size() == 4 && fields->contains("bar") && fields->contains("beat")
           && fields->contains("tick") && fields->contains("seconds");
}

juce::String numberText(const juce::var& value)
{
    const double number = static_cast<double>(value);
    if (std::abs(number - std::round(number)) < 1.0e-9 && std::abs(number) < 1.0e15)
        return juce::String(static_cast<juce::int64>(std::llround(number)));
    return juce::String(number);
}

juce::String rangeText(const juce::var& schema)
{
    const auto low = propertyOf(schema, "minimum");
    const auto high = propertyOf(schema, "maximum");

    if (! low.isVoid() && ! high.isVoid())
        return " from " + numberText(low) + " to " + numberText(high);
    if (! low.isVoid())
        return ", " + numberText(low) + " or more";
    if (! high.isVoid())
        return ", " + numberText(high) + " at most";
    return {};
}

juce::String typeText(const juce::var& schema)
{
    if (isPlace(schema))
        return "a place";

    if (const auto* options = propertyOf(schema, "enum").getArray()) {
        juce::StringArray words;
        for (const auto& option : *options)
            words.add("`" + option.toString() + "`");
        return "one of " + words.joinIntoString(", ");
    }

    const auto type = propertyOf(schema, "type").toString();

    if (type == "string")
        return "text";
    if (type == "integer")
        return "whole number" + rangeText(schema);
    if (type == "number")
        return "number" + rangeText(schema);
    if (type == "boolean")
        return "true or false";
    if (type == "array")
        return "list of " + typeText(propertyOf(schema, "items"));
    if (type == "object")
        return fieldsOf(schema) != nullptr && fieldsOf(schema)->size() > 0 ? "object, below" : "object";

    // A choice of shapes, such as a section by name or by number.
    if (const auto* forms = propertyOf(schema, "anyOf").getArray()) {
        juce::StringArray words;
        for (const auto& form : *forms)
            words.addIfNotAlreadyThere(typeText(form));
        return words.joinIntoString(", or ");
    }

    return "anything";
}

juce::StringArray namesIn(const juce::var& list)
{
    juce::StringArray names;
    if (const auto* items = list.getArray())
        for (const auto& item : *items)
            names.add(item.toString());
    return names;
}

/** The fields of one object, then those of the objects inside it: "players[].style". */
void addFields(juce::StringArray& lines, const juce::var& schema, const juce::String& prefix)
{
    const auto* fields = fieldsOf(schema);
    if (fields == nullptr)
        return;

    const auto required = namesIn(propertyOf(schema, "required"));

    for (const auto& field : *fields) {
        const auto name = field.name.toString();
        const auto& type = field.value;
        juce::String line = "- `" + prefix + name + "`" + (required.contains(name) ? " (needed)" : "")
                            + ": " + typeText(type);

        if (const auto words = propertyOf(type, "description").toString(); words.isNotEmpty())
            line << ". " << words.trimCharactersAtEnd(".");

        lines.add(line);

        if (isPlace(type))
            continue;

        const bool list = propertyOf(type, "type").toString() == "array";
        const auto inner = list ? propertyOf(type, "items") : type;
        if (propertyOf(inner, "type").toString() == "object" && ! isPlace(inner))
            addFields(lines, inner, prefix + name + (list ? "[]." : "."));
    }
}

/** "Give `clipId` or `filePath`.", for a command that takes one of several fields. */
juce::String choiceText(const juce::var& schema)
{
    const auto needed = namesIn(propertyOf(schema, "required"));
    juce::StringArray choices;

    if (const auto* branches = propertyOf(schema, "anyOf").getArray())
        for (const auto& branch : *branches) {
            auto names = namesIn(propertyOf(branch, "required"));
            for (const auto& name : needed)
                names.removeString(name);
            for (auto& name : names)
                name = "`" + name + "`";
            if (! names.isEmpty())
                choices.addIfNotAlreadyThere(names.joinIntoString(" with "));
        }

    return choices.size() > 1 ? "Give " + choices.joinIntoString(", or ") + "." : juce::String();
}

juce::String pageFor(const CommandSpec& spec)
{
    juce::String text = "## " + spec.id + "\n\n";
    const auto note = CommandSheets::noteFor(spec.id);
    text << (note.isNotEmpty() ? note : spec.label + ".") << " Call it with `" << CommandSheets::toolFor(spec) << "`.";

    if (const auto choice = choiceText(spec.argumentSchema); choice.isNotEmpty())
        text << " " << choice;

    juce::StringArray lines;
    addFields(lines, spec.argumentSchema, {});

    if (! lines.isEmpty())
        text << "\n\n" << lines.joinIntoString("\n");

    return text + "\n\n";
}

juce::String presetList()
{
    juce::String text = "## The presets\n\nUse the id as `preset`. The words are the style it starts with.\n\n";

    for (int i = 0; i < komites::KomitesPresets::count(); ++i) {
        const auto& preset = komites::KomitesPresets::all()[i];
        text << "- `" << preset.id << "`: " << preset.label << ", " << (preset.role.isEmpty() ? juce::String("any part") : preset.role) << ". "
             << juce::String(preset.prompt) << "\n";
    }

    return text + "\n";
}

juce::String fileNameFor(const mcp::ToolDefinition& tool)
{
    return tool.title.replaceCharacter(' ', '_') + ".md";
}

constexpr const char* kHowTo =
    "# What Kantus can do\n\n"
    "Every command, by group. Read the page of a group before you use it: it has the fields. "
    "These pages come from Kantus itself, so they are always right; older notes may not be.\n\n"
    "- Every page says which tool calls a command: `kantus_read`, `kantus_analyze` or `kantus_act`. The command goes in `op`, its fields in `params`.\n"
    "- Everything you change for one request is one Undo for the user. Kantus marks what changed, lists it, and lets them hear the song as it was before. So don't save a snapshot first, and don't list every step yourself.\n"
    "- Work that lands later, such as a part Magenta writes, still belongs to the request that started it.\n"
    "- Deleting a recording waits for the user's yes. Kantus asks them; you don't have to.\n"
    "- A place is an object: `{\"bar\": 9}`, `{\"bar\": 9, \"beat\": 3}` or `{\"seconds\": 12.5}`. Bars, and beats in a bar, count from 1. A beat alone, and fields such as `startBeat`, count from 0 at the start of the song.\n"
    "- A `trackId`, `clipId` or `markerId` comes from `state.summary`, `state.get`, `section.list` or `live.status`. Never guess one.\n\n";

} // namespace

juce::String CommandSheets::noteFor(const juce::String& commandId)
{
    for (const auto& note : kNotes)
        if (commandId == note.id)
            return note.words;

    return {};
}

juce::String CommandSheets::toolFor(const CommandSpec& spec)
{
    if (spec.id.startsWith("analysis.") || spec.id == "ui.screenshot")
        return "kantus_analyze";

    // These two stop work and point at things: "read" only in that the song stays as it is.
    if (spec.safetyClass == "read" && ! spec.id.endsWith(".cancel") && ! spec.id.startsWith("ui."))
        return "kantus_read";

    return "kantus_act";
}

bool CommandSheets::isForAuris(const CommandSpec& spec)
{
    for (const auto* id : kNotForAuris)
        if (spec.id == id)
            return false;

    return ! (spec.id.startsWith("kantus.") && CommandService::findSpec(spec.id.substring(7)) != nullptr);
}

std::vector<CommandSheets::Sheet> CommandSheets::build()
{
    std::vector<Sheet> pages;
    juce::String index = kHowTo;
    index << "## The groups\n\n";

    for (const auto& tool : mcp::toolDefinitions()) {
        juce::String commands;
        juce::StringArray names;

        for (const auto& op : tool.ops) {
            const auto* spec = CommandService::findSpec(op);
            if (spec == nullptr || ! isForAuris(*spec))
                continue;

            commands << pageFor(*spec);
            names.add("`" + op + "`");
        }

        if (names.isEmpty())
            continue;

        // The description covers the whole group, so it would promise what is held back.
        juce::String page = "# " + tool.title + "\n\n";
        if (names.size() == static_cast<int>(tool.ops.size()))
            page << tool.description << "\n\n";
        page << commands;

        if (tool.name == "kantus.live")
            page << presetList();

        index << "- `Commands/" << fileNameFor(tool) << "`: " << names.joinIntoString(", ") << "\n";
        pages.push_back({ fileNameFor(tool), page.trimEnd() + "\n" });
    }

    pages.insert(pages.begin(), Sheet { kIndexFile, index });
    return pages;
}

void CommandSheets::write(const juce::File& capabilitiesRoot)
{
    const auto folder = capabilitiesRoot.getChildFile(kFolder);
    if (! folder.createDirectory().wasOk())
        return;

    juce::StringArray current;
    for (const auto& sheet : build()) {
        current.add(sheet.fileName);
        const auto file = folder.getChildFile(sheet.fileName);
        if (! file.existsAsFile() || file.loadFileAsString() != sheet.text)
            file.replaceWithText(sheet.text, false, false, "\n");
    }

    for (const auto& file : folder.findChildFiles(juce::File::findFiles, false, "*.md"))
        if (! current.contains(file.getFileName()))
            file.deleteFile();
}

} // namespace kantus
