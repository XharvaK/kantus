#include "engine/ListeningPack.h"
#include "engine/PhraseBank.h"

#include "engine/BandContextBuilder.h"
#include "engine/ChordController.h"
#include "engine/ExportController.h"
#include "engine/MarkerController.h"
#include "engine/PlayerBeatMap.h"
#include "engine/PlayerController.h"
#include "engine/RenderThreading.h"
#include "engine/SessionPlayerPatch.h"
#include "engine/TempoMapController.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <optional>

namespace kantus {

namespace {

using Pack = ListeningPack;

constexpr double kBeatEpsilon = 1.0e-6;
constexpr double kRenderLimitMs = 40.0 * 60.0 * 1000.0;
constexpr double kRenderSampleRate = 44100.0;

Pack::MeterSpan meter(int from, int to, int numerator, int denominator, const char* groups = "")
{
    Pack::MeterSpan span;
    span.fromBar = from;
    span.toBar = to;
    span.numerator = numerator;
    span.denominator = denominator;
    span.groups = groups;
    return span;
}

Pack::TempoSpan tempo(int fromBar, double bpm)
{
    Pack::TempoSpan span;
    span.fromBar = fromBar;
    span.bpm = bpm;
    return span;
}

Pack::Section section(const char* name, int bars, std::initializer_list<const char*> chords)
{
    Pack::Section out;
    out.name = name;
    out.bars = bars;
    for (const auto* chord : chords)
        out.chords.add(chord);
    return out;
}

using Settings = std::vector<std::pair<juce::String, double>>;

/** A player span. An empty nominal means the table names the engine style itself. */
Pack::PlayerSpan span(int from, int to, const char* style, const char* nominal = "",
                      int lowNote = 0, int highNote = 0, Settings settings = {})
{
    Pack::PlayerSpan out;
    out.fromBar = from;
    out.toBar = to;
    out.style = style;
    out.nominal = juce::String(nominal).isEmpty() ? juce::String(style) : juce::String(nominal);
    out.lowNote = lowNote;
    out.highNote = highNote;
    out.settings = std::move(settings);
    return out;
}

Pack::Player player(const char* type, const char* persona, std::vector<Pack::PlayerSpan> spans)
{
    Pack::Player out;
    out.type = type;
    out.persona = persona;
    out.spans = std::move(spans);
    return out;
}

juce::String typeLabel(const juce::String& type)
{
    if (type == "drummer") return "Drums";
    if (type == "percussion") return "Percussion";
    if (type == "bass") return "Bass";
    if (type == "keys") return "Keys";
    if (type == "guitar") return "Guitar";
    if (type == "synth") return "Synth";
    if (type == "strings") return "Strings";
    if (type == "horns") return "Horns";
    return type;
}

/** The lane label used in the check names and in ratings.md, for example "Drums pop (Mason)". */
juce::String laneLabel(const Pack::Player& lane)
{
    juce::StringArray chain;
    for (const auto& part : lane.spans)
        if (! chain.contains(part.nominal))
            chain.add(part.nominal);

    juce::String label = typeLabel(lane.type) + " " + chain.joinIntoString(" then ");
    if (lane.persona.isNotEmpty())
        label += " (" + lane.persona + ")";
    return label;
}

std::vector<Pack::Song> buildSongs()
{
    std::vector<Pack::Song> songs;

    // 1. Glass Skyline: core pop with a pre-chorus pedal.
    {
        Pack::Song song;
        song.number = 1;
        song.title = "Glass Skyline";
        song.slug = "glass_skyline";
        song.genre = "Pop, 118 BPM, 4/4";
        song.tempo = { tempo(1, 118.0) };
        song.meter = { meter(1, 32, 4, 4) };
        song.sections = {
            section("Intro", 4, { "C", "G", "Am", "F" }),
            section("Verse", 8, { "C", "G", "Am", "F" }),
            section("Pre-Chorus", 4, { "Dm", "F", "G", "G" }),
            section("Chorus", 8, { "C", "G/B", "Am7", "F" }),
            section("Bridge", 4, { "Am", "F", "C", "G" }),
            section("Outro", 4, { "F", "G", "C", "C" }),
        };
        song.players = {
            player("drummer", "Mason", { span(1, 32, "pop") }),
            player("bass", "Nolan", { span(1, 32, "popModern", "", 28, 52) }),
            player("keys", "Elena", { span(1, 32, "blockChords", "", 48, 79) }),
            player("keys", "Sora", { span(1, 32, "synthPad", "", 55, 84) }),
        };
        songs.push_back(song);
    }

    // 2. Velvet Pocket: funk sixteenths.
    {
        Pack::Song song;
        song.number = 2;
        song.title = "Velvet Pocket";
        song.slug = "velvet_pocket";
        song.genre = "Funk, 98 BPM, 4/4";
        song.tempo = { tempo(1, 98.0) };
        song.meter = { meter(1, 32, 4, 4) };
        song.sections = {
            section("Intro", 4, { "Em9", "Em9", "A13", "A13" }),
            section("Verse", 8, { "Em9", "Em9", "A13", "A13" }),
            section("Chorus", 8, { "Cmaj9", "B7#9", "Em9", "A13" }),
            section("Breakdown", 4, { "Em9" }),
            section("Chorus 2", 6, { "Cmaj9", "B7#9", "Em9", "A13" }),
            section("Outro", 2, { "A13", "Em9" }),
        };
        song.players = {
            player("drummer", "Devon", { span(1, 32, "funk") }),
            player("bass", "Tasha", { span(1, 32, "funkSlap", "", 28, 55) }),
            player("keys", "Marcus", { span(1, 32, "rhodesGroove", "", 52, 81) }),
        };
        songs.push_back(song);
    }

    // 3. Midnight Turnaround: walking bass and a tempo change at bar 17.
    {
        Pack::Song song;
        song.number = 3;
        song.title = "Midnight Turnaround";
        song.slug = "midnight_turnaround";
        song.genre = "Jazz, 132 then 152 BPM, 4/4 swing";
        song.tempo = { tempo(1, 132.0), tempo(17, 152.0) };
        song.meter = { meter(1, 32, 4, 4) };
        const std::initializer_list<const char*> head {
            "Dm7", "G7", "Cmaj7", "Cmaj7", "Fm7", "Bb7", "Ebmaj7", "A7alt"
        };
        song.sections = {
            section("Intro", 4, { "Dm7", "G7", "Cmaj7", "A7b9" }),
            section("Head A", 8, head),
            section("Bridge B", 8, { "Am7", "D7", "Gmaj7", "Gmaj7", "Gm7", "C7", "Fmaj7", "A7" }),
            section("Solo A'", 8, head),
            section("Tag", 4, { "Dm7", "G7", "Cmaj9", "Cmaj9" }),
        };
        song.players = {
            player("drummer", "Clara", { span(1, 32, "jazz") }),
            player("bass", "Arthur", { span(1, 32, "uprightJazz", "", 28, 57) }),
            player("keys", "Julian", { span(1, 32, "jazzComp", "", 52, 79) }),
        };
        songs.push_back(song);
    }

    // 4. Winter Window: ballad in 6/8.
    {
        Pack::Song song;
        song.number = 4;
        song.title = "Winter Window";
        song.slug = "winter_window";
        song.genre = "Ballad, 72 BPM (dotted quarter 48), 6/8 in 3+3";
        song.tempo = { tempo(1, 72.0) };
        song.meter = { meter(1, 32, 6, 8, "3+3") };
        song.sections = {
            section("Intro", 4, { "G", "D/F#", "Em7", "Cmaj9" }),
            section("Verse", 8, { "G", "D/F#", "Em7", "C", "Am7", "G/B", "C", "Dsus4" }),
            section("Chorus", 8, { "G", "Bm7", "Em7", "Cmaj9" }),
            section("Bridge", 8, { "Em7", "C", "G", "D", "Am7", "Bm7", "C", "D" }),
            section("Outro", 4, { "Cmaj9", "D", "Gmaj9", "Gmaj9" }),
        };
        song.players = {
            player("drummer", "Clara", { span(1, 32, "ballad") }),
            player("bass", "Arthur", { span(1, 32, "balladSustain", "", 28, 52) }),
            player("keys", "Elena", { span(1, 32, "balladArpeggios", "", 43, 84) }),
        };
        songs.push_back(song);
    }

    // 5. Kopanitsa Dawn: Balkan 11/8 and 7/8.
    {
        Pack::Song song;
        song.number = 5;
        song.title = "Kopanitsa Dawn";
        song.slug = "kopanitsa_dawn";
        song.genre = "Balkan folk, 138 BPM, 11/8 and 7/8";
        song.tempo = { tempo(1, 138.0) };
        song.meter = {
            meter(1, 16, 11, 8, "2+2+3+2+2"),
            meter(17, 24, 7, 8, "2+2+3"),
            meter(25, 32, 11, 8, "2+2+3+2+2"),
        };
        song.sections = {
            section("Intro", 4, { "D", "Eb", "D", "Cm" }),
            section("Theme A", 12, { "D", "Eb", "D", "Cm" }),
            section("Dance B", 8, { "Gm", "F", "Eb", "D" }),
            section("Finale A'", 8, { "D", "Eb", "C", "A7", "D", "Gm", "A7", "D" }),
        };
        song.players = {
            player("drummer", "Kerem", { span(1, 32, "rock", "balkan") }),
            player("bass", "Nolan", { span(1, 32, "indiePick", "folkDronePluck", 26, 50) }),
            player("keys", "Elena", { span(1, 32, "balladPiano", "folkLeadAccordion", 38, 86) }),
        };
        songs.push_back(song);
    }

    // 6. Skewed Horizon: alternating 7/8, 7/8, 4/4 and a 5/4 outro.
    {
        Pack::Song song;
        song.number = 6;
        song.title = "Skewed Horizon";
        song.slug = "skewed_horizon";
        song.genre = "Prog rock, 126 BPM, alternating meters";
        song.tempo = { tempo(1, 126.0) };
        song.meter = {
            meter(1, 8, 4, 4),
            meter(9, 10, 7, 8, "2+2+3"),
            meter(11, 11, 4, 4),
            meter(12, 13, 7, 8, "2+2+3"),
            meter(14, 14, 4, 4),
            meter(15, 16, 7, 8, "2+2+3"),
            meter(17, 17, 4, 4),
            meter(18, 19, 7, 8, "2+2+3"),
            meter(20, 28, 4, 4),
            meter(29, 32, 5, 4, "3+2"),
        };
        song.sections = {
            section("Intro", 4, { "Em", "C", "D", "Bm" }),
            section("Verse", 4, { "Em", "C", "D", "Bm" }),
            section("Riff", 12, { "Em", "Em", "G/D", "Em", "Em", "G/D", "C", "C", "D/F#", "C", "C", "D/F#" }),
            section("Chorus", 8, { "C", "D", "Em", "G" }),
            section("Outro", 4, { "Am", "Bm", "C", "Em" }),
        };
        song.players = {
            player("drummer", "Kerem", { span(1, 32, "rock") }),
            player("bass", "Nolan", { span(1, 32, "indiePick", "", 28, 55) }),
            player("keys", "Marcus", { span(1, 32, "rhodesGroove", "", 52, 81) }),
            player("synth", "", { span(1, 32, "arpUp") }),
        };
        songs.push_back(song);
    }

    // 7. Phase Drift: trip-hop into IDM, with the polymeter build.
    {
        Pack::Song song;
        song.number = 7;
        song.title = "Phase Drift";
        song.slug = "phase_drift";
        song.genre = "Trip-hop into IDM, 92 BPM, 4/4";
        song.tempo = { tempo(1, 92.0) };
        song.meter = { meter(1, 32, 4, 4) };
        song.sections = {
            section("Intro", 4, { "Fm9", "DbMaj7", "Bbm9", "C7b9" }),
            section("Verse", 8, { "Fm9", "DbMaj7", "Bbm9", "C7b9" }),
            section("Polymeter Build", 8, { "Fm9" }),
            section("Drop", 8, { "Fm9", "Eb", "DbMaj7", "C7alt" }),
            section("Outro", 4, { "DbMaj7", "Fm9", "Fm9", "Fm9" }),
        };
        song.players = {
            player("drummer", "Vex", {
                span(1, 20, "hiphop", "triphop"),
                span(21, 28, "electronic", "idm"),
                span(29, 32, "hiphop", "triphop"),
            }),
            player("bass", "Zara", { span(1, 32, "synth808", "", 24, 48) }),
            player("keys", "Sora", { span(1, 32, "synthPad", "", 53, 84) }),
            player("synth", "Sora", { span(1, 32, "padPulses") }),
        };
        songs.push_back(song);
    }

    // 8. Iron Cathedral: doom into death metal with no guitar, tempo change and odd bars.
    {
        Pack::Song song;
        song.number = 8;
        song.title = "Iron Cathedral";
        song.slug = "iron_cathedral";
        song.genre = "Doom into melodic death metal, 84 and 168 BPM";
        song.tempo = { tempo(1, 84.0), tempo(13, 168.0), tempo(29, 84.0) };
        song.meter = {
            meter(1, 11, 4, 4),
            meter(12, 12, 6, 4),
            meter(13, 21, 4, 4),
            meter(22, 22, 7, 8, "2+2+3"),
            meter(23, 23, 4, 4),
            meter(24, 24, 7, 8, "2+2+3"),
            meter(25, 32, 4, 4),
        };
        song.sections = {
            section("Doom Intro", 4, { "C#5", "D5", "C#5", "G5" }),
            section("Doom Verse", 8, { "C#5", "D5", "C#5", "G5" }),
            section("Fast Riff", 8, { "C#5", "E5", "D5", "B5" }),
            section("Odd Riff", 4, { "C#5", "A5", "G#5", "D5" }),
            section("Blast Chorus", 4, { "C#m", "A", "E", "B" }),
            section("Doom Outro", 4, { "D5", "C#5", "C#5", "C#5" }),
        };
        song.players = {
            player("drummer", "Tor", {
                span(1, 12, "rock", "doomMetal", 0, 0, { { "humanize", 0.2 }, { "fills", 0.5 } }),
                span(13, 28, "rock", "deathMetal", 0, 0, { { "humanize", 0.2 }, { "fills", 0.6 } }),
                span(29, 32, "rock", "doomMetal", 0, 0, { { "humanize", 0.2 }, { "fills", 0.5 } }),
            }),
            player("bass", "Nolan", { span(1, 32, "rockFinger", "metalRiffBass", 23, 43) }),
            player("keys", "Sora", {
                span(1, 12, "synthPad", "choirDark", 38, 58),
                span(29, 32, "synthPad", "choirDark", 38, 58),
            }),
            player("synth", "Sora", { span(13, 28, "sequencedBass", "metalSynthLead") }),
        };
        songs.push_back(song);
    }

    // Per-song limits, recorded in ratings.md so Doc hears them as written.
    songs[0].limits = { "None." };
    songs[1].limits = { "None." };
    songs[2].limits = {
        "Tempo change at bar 17 is expressed as a tempo point on the beat.",
        "Solo A' has no chord list in the table, so the Head A progression is used.",
        "Swing comes from the jazz drummer and jazzComp defaults; no separate swing setting."
    };
    songs[3].limits = {
        "Tempo is 72 quarter note BPM, which is the table's dotted quarter at 48.",
        "Each 6/8 bar is three beats, so the 3+3 grouping is the meter's own pulse."
    };
    songs[4].limits = {
        "Theme A uses the D Eb D Cm cycle; the table gives an A7 cadence without bar positions, so no A7 bar is placed.",
        "The 11/8 and 7/8 groups come from the meter; the balkan drummer is played by rock, whose odd meter layer is shared by all styles."
    };
    songs[5].limits = {
        "Every 7/8 and 4/4 bar of the alternating riff is a meter change on a whole beat, so the whole cycle is expressed.",
        "Each bar of the riff is its own player region because the meter changes every bar.",
        "Bar 6 of the verse is silent for the Rhodes: rhodesGroove clears every hit that lands on a followed snare (applyFollowWeights), and the rock snare covers that bar. Open issue, not fixed by this pack."
    };
    songs[6].limits = {
        "NOT EXPRESSED: the 5 sixteenth polymeter ostinato in bars 13 to 20. The synth plays padPulses in 4/4 there.",
        "Drums: triphop is played by hiphop and idm by electronic, as the fallback table says.",
        "The CC74 filter sweep in the polymeter build is not written; the padPulses style has its own LFO."
    };
    songs[7].limits = {
        "Bar 12 is 6/4 as written; the tempo steps to 168 at bar 13 and back to 84 at bar 29.",
        "Doom and death drums are the rock style with heavier humanize and fill settings."
    };

    return songs;
}

const std::vector<Pack::Song>& songList()
{
    static const std::vector<Pack::Song> songs = buildSongs();
    return songs;
}

/** Splits one span into runs that share a meter, so each run is one region. */
struct Run
{
    int fromBar = 1;
    int toBar = 1;
};

std::vector<Run> meterRuns(const Pack::Song& song, const Pack::PlayerSpan& spanToSplit)
{
    std::vector<Run> runs;
    auto meterOf = [&song](int bar) {
        for (const auto& m : song.meter)
            if (bar >= m.fromBar && bar <= m.toBar)
                return std::pair<int, int>(m.numerator, m.denominator);
        return std::pair<int, int>(4, 4);
    };

    int bar = spanToSplit.fromBar;
    while (bar <= spanToSplit.toBar) {
        int end = bar;
        while (end + 1 <= spanToSplit.toBar && meterOf(end + 1) == meterOf(bar))
            ++end;
        runs.push_back({ bar, end });
        bar = end + 1;
    }
    return runs;
}

juce::var regionParams(const Pack::Player& lane, const Pack::PlayerSpan& part, int seed)
{
    auto* object = new juce::DynamicObject();
    object->setProperty("style", part.style);
    // A fixed seed keeps every wave's render identical; an unseeded region draws a random one.
    object->setProperty("seed", seed);

    for (const auto& setting : part.settings)
        object->setProperty(setting.first, setting.second);

    if (lane.type == "bass" && part.lowNote > 0) {
        object->setProperty("lowestNote", juce::jlimit(23, 36, part.lowNote));
        object->setProperty("highestNote", juce::jlimit(43, 64, part.highNote));
    }

    if (lane.type == "keys" && part.lowNote > 0) {
        // The left hand sits above the register floor, the right hand below its ceiling.
        object->setProperty("leftPosition", juce::jlimit(36, 57, part.lowNote + 8));
        object->setProperty("rightPosition", juce::jlimit(55, 79, part.highNote - 10));
        object->setProperty("registerTop", part.highNote);
    }

    return juce::var(object);
}

bool onWholeBeat(double beat)
{
    return std::abs(beat - std::round(beat)) < kBeatEpsilon;
}

/** Bar starts in engine beats. Call it once the meter is set, so each bar converts on the meter it sits in. */
std::vector<double> engineBarStarts(const te::Edit& edit, const std::vector<double>& quarterStarts)
{
    std::vector<double> engineStarts;
    engineStarts.reserve(quarterStarts.size());
    for (const double quarter : quarterStarts)
        engineStarts.push_back(playerbeats::quarterToEngine(edit.tempoSequence, quarter));
    return engineStarts;
}

/** True when a note sounds at any point in [fromBeat, toBeat), in engine beats: it starts before the end and ends after the start. */
bool trackHasNoteIn(te::Edit& edit, te::AudioTrack& track, double fromBeat, double toBeat)
{
    for (auto* clip : track.getClips()) {
        auto* midi = dynamic_cast<te::MidiClip*>(clip);
        if (midi == nullptr)
            continue;

        const double clipStart = edit.tempoSequence.toBeats(midi->getPosition().getStart()).inBeats();
        const double clipEnd = edit.tempoSequence.toBeats(midi->getPosition().getEnd()).inBeats();
        if (clipEnd <= fromBeat + kBeatEpsilon || clipStart >= toBeat - kBeatEpsilon)
            continue;

        for (auto* note : midi->getSequence().getNotes()) {
            const double noteStart = clipStart + note->getStartBeat().inBeats();
            const double noteEnd = noteStart + note->getLengthBeats().inBeats();
            if (noteStart < toBeat - kBeatEpsilon && noteEnd > fromBeat + kBeatEpsilon)
                return true;
        }
    }

    return false;
}

/** The bars (1-based) each role lays out on purpose, read from the band decisions of the whole song.
    drums is the drums' rests (layOut), bass the bass rests (layOutBass). Keys and synth never rest. */
struct LaidOutBars
{
    std::vector<int> drums;
    std::vector<int> bass;
};

LaidOutBars layOutBarsOf(te::Edit& edit, int bars)
{
    const auto info = PlayerController::inspectBand(edit, 0.0, bars);
    const auto decisions = info.getProperty("decisions", {});

    const auto barsOf = [&decisions, bars](const char* key) {
        std::vector<int> laidOut;
        const auto list = decisions.getProperty(key, {});

        for (int index = 0; index < list.size() && index < bars; ++index)
            if (static_cast<bool>(list[index]))
                laidOut.push_back(index + 1);

        return laidOut;
    };

    return { barsOf("layOut"), barsOf("layOutBass") };
}

/** Runs one WAV export on a worker thread and pumps the message loop until it ends or the limit passes. */
class ListeningRenderThread final : public juce::Thread
{
public:
    ListeningRenderThread(te::Edit& editToRender, const juce::File& destination)
        : juce::Thread("Listening pack render"),
          edit(editToRender),
          file(destination)
    {
    }

    void run() override
    {
        ExportController exporter(edit);

        ExportSettings settings;
        settings.format = ExportSettings::Format::wav;
        settings.bitDepth = 24;
        settings.rangeMode = ExportSettings::RangeMode::wholeSong;
        settings.sampleRate = kRenderSampleRate;
        settings.includeMaster = true;

        const auto cancel = [this] { return threadShouldExit(); };
        outcome = stems ? exporter.exportStems(file, settings, {}, cancel) : exporter.exportTo(file, settings, {}, cancel);
        finished.store(true, std::memory_order_release);
    }

    te::Edit& edit;
    juce::File file;
    bool stems = false; // true: one WAV per track inside the folder `file`
    ExportOutcome outcome;
    std::atomic<bool> finished { false };
};

/** Returns the duration of a WAV in seconds, or -1 when it cannot be read. */
double wavSeconds(const juce::File& file)
{
    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (reader == nullptr || reader->sampleRate <= 0.0)
        return -1.0;

    return static_cast<double>(reader->lengthInSamples) / reader->sampleRate;
}

juce::String plainHeader(const juce::String& wave, const juce::String& commit)
{
    return "- **Wave:** `" + wave + "`  |  **Commit:** `" + commit + "`  |  **Date:** `"
           + juce::Time::getCurrentTime().formatted("%Y-%m-%d") + "`  |  **Listener:** `Doc`";
}

/** The sound label of one player row: the patch kind and name the lane actually loaded. */
juce::String soundLabel(const PlayerPatchResult* patch)
{
    if (patch == nullptr || patch->kind.isEmpty() || patch->kind == "skipped")
        return "sound: not loaded for this check";

    if (patch->kind == "sfz")
        return "sound: SFZ " + patch->name;

    if (patch->kind == "sf2")
        return "sound: SF2 " + patch->name;

    if (patch->kind == "vst3")
        return "sound: VST3 " + patch->name;

    if (patch->kind == "builtIn")
        return "sound: built-in preset " + patch->name + " (content missing)";

    if (patch->kind == "kept")
        return "sound: kept " + patch->name + " (the track's own plugin)";

    return "sound: none (no instrument could be added)";
}

juce::String ratingsDocument(const juce::String& wave, const juce::String& commit,
                             const std::vector<juce::String>& songSections, int loadedLanes, int fallbackLanes)
{
    juce::String text;
    text << "# Kantus Listening Check (ratings.md)\n\n";
    text << plainHeader(wave, commit) << "\n";
    text << "- **Score Scale:** `5` = release-ready musical feel; `4` = solid, minor tweak only; "
            "`3` = playable but mechanical or slightly off-pocket; `2` = clashes/wrong feel; `1` = broken/silent.\n";
    text << "- **Listen for:** the 'Listen For', 'Sounds Like' and 'Most Likely Failure' items of "
            "47_LISTENING_RUBRIC_VERIFIED.md, under the same song numbers.\n";
    text << "- **Sound:** " << juce::String(loadedLanes) << " of " << juce::String(loadedLanes + fallbackLanes)
         << " lanes loaded installed content; " << juce::String(fallbackLanes)
         << " fell back to built-in presets (check the sound label on each player row before scoring).\n\n";

    for (const auto& part : songSections)
        text << part << "\n";

    return text;
}

} // namespace

const std::vector<ListeningPack::Song>& ListeningPack::songs()
{
    return songList();
}

const std::vector<ListeningPack::Song>& ListeningPack::k3aSongs(bool played)
{
    // K3a blind A/B (report 73 section 10): the same five 32-bar songs, once with the report-57
    // style for each genre and player ("sketch") and once with the phrase bank ("played").
    struct GenreSong {
        const char* genre; const char* title; const char* slug; double bpm;
        std::initializer_list<const char*> intro, verse, chorus, outro;
        const char* drums; const char* bass; const char* keys; const char* guitar;
        int keysLow, keysHigh;
    };
    static const auto build = [](bool usePlayed) {
        const GenreSong table[] = {
            { "pop", "Paper Lanterns", "paper_lanterns", 100.0,
              { "C", "G", "Am", "F" }, { "C", "G", "Am", "F" }, { "F", "G", "C", "Am" }, { "F", "G", "C", "C" },
              "pop", "popModern", "blockChords", "acousticStrum", 48, 79 },
            { "rock", "Gravel Road", "gravel_road", 126.0,
              { "E", "D", "A", "E" }, { "E", "D", "A", "E" }, { "A", "B", "E", "C#m" }, { "A", "B", "E", "E" },
              "rock", "rockFinger", "rhythmicChords", "rockPower", 48, 79 },
            { "funk_soul", "Brass Tacks", "brass_tacks", 98.0,
              { "Dm7", "G7", "Dm7", "G7" }, { "Dm7", "Dm7", "G7", "G7" }, { "Bbmaj7", "A7", "Dm7", "G7" }, { "Dm7", "G7", "Dm7", "Dm7" },
              "funk", "funkSlap", "rhodesGroove", "cleanFunk", 50, 81 },
            { "jazz", "Late Tram", "late_tram", 150.0,
              { "Gm7", "C7", "Fmaj7", "D7" }, { "Gm7", "C7", "Fmaj7", "Dm7" }, { "Bbmaj7", "Bbm7", "Am7", "D7" }, { "Gm7", "C7", "Fmaj7", "Fmaj7" },
              "jazz", "uprightJazz", "jazzComp", "jazzArchtop", 52, 79 },
            { "bossa", "Salt Window", "salt_window", 128.0,
              { "Cmaj7", "Dm7", "G7", "Cmaj7" }, { "Cmaj7", "A7", "Dm7", "G7" }, { "Fmaj7", "Fm7", "Em7", "A7" }, { "Dm7", "G7", "Cmaj7", "Cmaj7" },
              "bossa", "latinTumbao", "jazzComp", "nylonBossa", 52, 79 },
        };
        std::vector<Song> list;
        int number = 1;
        for (const auto& g : table) {
            Song song;
            song.number = number++;
            song.title = g.title;
            song.slug = g.slug;
            song.genre = juce::String(PhraseBank::displayName(g.genre)) + ", " + juce::String(juce::roundToInt(g.bpm)) + " BPM, 4/4";
            song.tempo = { tempo(1, g.bpm) };
            song.meter = { meter(1, 32, 4, 4) };
            Pack::Section intro, verse1, chorus, verse2, outro;
            intro.name = "Intro"; intro.bars = 4; for (auto* c : g.intro) intro.chords.add(c);
            verse1.name = "Verse"; verse1.bars = 8; for (auto* c : g.verse) verse1.chords.add(c);
            chorus.name = "Chorus"; chorus.bars = 8; for (auto* c : g.chorus) chorus.chords.add(c);
            verse2 = verse1;
            outro.name = "Outro"; outro.bars = 4; for (auto* c : g.outro) outro.chords.add(c);
            song.sections = { intro, verse1, chorus, verse2, outro };
            const auto styleFor = [&](const char* role, const char* sketchStyle) {
                return usePlayed ? PhraseBank::styleId(role, g.genre) : juce::String(sketchStyle);
            };
            const auto lane = [&](const char* type, const char* role, const char* sketchStyle, int lo, int hi) {
                Pack::Player out;
                out.type = type;
                out.persona = usePlayed ? "Played" : "Sketch";
                Pack::PlayerSpan s;
                s.fromBar = 1; s.toBar = 32;
                s.style = styleFor(role, sketchStyle);
                s.nominal = s.style;
                s.lowNote = lo; s.highNote = hi;
                out.spans = { s };
                return out;
            };
            song.players = {
                lane("drummer", "drums", g.drums, 0, 0),
                lane("bass", "bass", g.bass, 28, 52),
                lane("keys", "keys", g.keys, g.keysLow, g.keysHigh),
                lane("guitar", "guitar", g.guitar, 0, 0),
            };
            song.limits = { usePlayed ? "Phrase bank (K3a)." : "Report-57 styles; bossa bass uses Latin Tumbao (no bossa bass style)." };
            list.push_back(std::move(song));
        }
        return list;
    };
    static const std::vector<Song> playedList = build(true);
    static const std::vector<Song> sketchList = build(false);
    return played ? playedList : sketchList;
}

const std::vector<ListeningPack::Song>& ListeningPack::exemplaSongs()
{
    static const std::vector<Song> list = [] {
        std::vector<Song> songs;

        // 1. Kopanitsa Dawn Exempla: Balkan 11/8 and 7/8 powered directly by Exempla cards.
        {
            Song song;
            song.number = 1;
            song.title = "Kopanitsa Dawn Exempla";
            song.slug = "kopanitsa_exempla";
            song.genre = "Balkan Exempla, 138 BPM, 11/8 and 7/8";
            song.tempo = { tempo(1, 138.0) };
            song.meter = {
                meter(1, 8, 11, 8, "2+2+3+2+2"),
                meter(9, 16, 7, 8, "2+2+3"),
            };
            song.sections = {
                section("Intro", 4, { "D", "Eb", "D", "Cm" }),
                section("Theme A", 4, { "D", "Eb", "D", "Cm" }),
                section("Dance B", 4, { "Gm", "F", "Eb", "D" }),
                section("Finale", 4, { "D", "Gm", "A7", "D" }),
            };
            song.players = {
                player("drummer", "Exempla Balkan", { span(1, 16, "balkan") }),
                player("bass", "Exempla Balkan", { span(1, 16, "balkan", "", 26, 50) }),
                player("keys", "Exempla Balkan", { span(1, 16, "balkan", "", 38, 86) }),
            };
            song.limits = { "None." };
            songs.push_back(std::move(song));
        }

        // 2. Iron Cathedral Exempla: Doom into Death Metal.
        {
            Song song;
            song.number = 2;
            song.title = "Iron Cathedral Exempla";
            song.slug = "iron_cathedral_exempla";
            song.genre = "Doom into Death Metal Exempla, 84 and 168 BPM, 4/4";
            song.tempo = { tempo(1, 84.0), tempo(9, 168.0) };
            song.meter = { meter(1, 16, 4, 4) };
            song.sections = {
                section("Doom Intro", 4, { "C#5", "D5", "C#5", "G5" }),
                section("Doom Verse", 4, { "C#5", "D5", "C#5", "G5" }),
                section("Death Chorus", 4, { "C#m", "A", "E", "B" }),
                section("Death Outro", 4, { "D5", "C#5", "C#5", "C#5" }),
            };
            song.players = {
                player("drummer", "Exempla Metal", {
                    span(1, 8, "doomMetal", "", 0, 0, { { "humanize", 0.2 }, { "fills", 0.5 } }),
                    span(9, 16, "deathMetal", "", 0, 0, { { "humanize", 0.2 }, { "fills", 0.6 } }),
                }),
                player("bass", "Exempla Metal", {
                    span(1, 8, "doomMetal", "", 23, 48),
                    span(9, 16, "deathMetal", "", 23, 48),
                }),
                player("keys", "Exempla Metal", { span(1, 16, "doomMetal", "", 38, 72) }),
            };
            song.limits = { "None." };
            songs.push_back(std::move(song));
        }

        // 3. Phase Drift Exempla: Trip-Hop into IDM.
        {
            Song song;
            song.number = 3;
            song.title = "Phase Drift Exempla";
            song.slug = "phase_drift_exempla";
            song.genre = "Trip-Hop into IDM Exempla, 92 BPM, 4/4";
            song.tempo = { tempo(1, 92.0) };
            song.meter = { meter(1, 16, 4, 4) };
            song.sections = {
                section("Intro", 4, { "Fm9", "DbMaj7", "Bbm9", "C7b9" }),
                section("Verse", 4, { "Fm9", "DbMaj7", "Bbm9", "C7b9" }),
                section("Drop", 4, { "Fm9", "Eb", "DbMaj7", "C7alt" }),
                section("Outro", 4, { "DbMaj7", "Fm9", "Fm9", "Fm9" }),
            };
            song.players = {
                player("drummer", "Exempla Electronic", {
                    span(1, 8, "triphop"),
                    span(9, 12, "idm"),
                    span(13, 16, "triphop"),
                }),
                player("bass", "Exempla Electronic", {
                    span(1, 8, "triphop", "", 26, 50),
                    span(9, 12, "idm", "", 26, 50),
                    span(13, 16, "triphop", "", 26, 50),
                }),
                player("keys", "Exempla Electronic", { span(1, 16, "triphop", "", 45, 84) }),
                player("synth", "Exempla Electronic", { span(9, 16, "idm") }),
            };
            song.limits = { "None." };
            songs.push_back(std::move(song));
        }

        // 4. Neon Midnight Exempla: Synthwave 4-Komites arrangement.
        {
            Song song;
            song.number = 4;
            song.title = "Neon Midnight Exempla";
            song.slug = "neon_midnight_exempla";
            song.genre = "Synthwave Exempla, 118 BPM, 4/4";
            song.tempo = { tempo(1, 118.0) };
            song.meter = { meter(1, 16, 4, 4) };
            song.sections = {
                section("Intro", 4, { "Am", "F", "C", "G" }),
                section("Verse", 4, { "Am", "F", "C", "G" }),
                section("Chorus", 4, { "F", "G", "Am", "Em" }),
                section("Outro", 4, { "F", "G", "Am", "Am" }),
            };
            song.players = {
                player("drummer", "Exempla Synthwave", { span(1, 16, "synthwave") }),
                player("bass", "Exempla Synthwave", { span(1, 16, "synthwave", "", 28, 52) }),
                player("keys", "Exempla Synthwave", { span(1, 16, "synthwave", "", 45, 84) }),
                player("synth", "Exempla Synthwave", { span(1, 16, "synthwave") }),
            };
            song.limits = { "None." };
            songs.push_back(std::move(song));
        }

        // 5. Bosphorus Ensemble Exempla: full 8-Komites band across Turkish 9/8 Aksak & 4/4 Pop.
        {
            Song song;
            song.number = 5;
            song.title = "Bosphorus Ensemble Exempla";
            song.slug = "bosphorus_ensemble_exempla";
            song.genre = "Turkish Pop 9/8 Aksak Full 8-Komites Band, 112 BPM";
            song.tempo = { tempo(1, 112.0) };
            song.meter = {
                meter(1, 8, 9, 8, "2+2+2+3"),
                meter(9, 16, 4, 4),
            };
            song.sections = {
                section("Verse A", 4, { "Am", "G", "F", "E7" }),
                section("Verse B", 4, { "Am", "Dm", "F", "E7" }),
                section("Chorus A", 4, { "Am", "F", "C", "G" }),
                section("Chorus B", 4, { "Dm", "Am", "E7", "Am" }),
            };
            song.players = {
                player("drummer", "Exempla Drummer", { span(1, 8, "turkishpop"), span(9, 16, "pop") }),
                player("percussion", "Komites Percussion", { span(1, 8, "worldDarbuka"), span(9, 16, "shakerTambourine") }),
                player("bass", "Exempla Bass", { span(1, 8, "turkishPop", "", 28, 52), span(9, 16, "popModern", "", 28, 52) }),
                player("keys", "Exempla Keys", { span(1, 8, "turkishPop", "", 45, 81), span(9, 16, "blockChords", "", 45, 81) }),
                player("guitar", "Komites Guitar", { span(1, 8, "nylonBossa"), span(9, 16, "acousticStrum") }),
                player("synth", "Komites Synth", { span(1, 16, "arpUp") }),
                player("strings", "Komites Strings", { span(1, 8, "chamberQuartet"), span(9, 16, "popStringPad") }),
                player("horns", "Komites Horns", { span(1, 8, "balkanBrass"), span(9, 16, "soulSection") }),
            };
            song.limits = { "None." };
            songs.push_back(std::move(song));
        }

        return songs;
    }();

    return list;
}

int ListeningPack::totalBars(const Song& song)
{
    int bars = 0;
    for (const auto& section : song.sections)
        bars += section.bars;
    return bars;
}

std::vector<double> ListeningPack::barStartBeats(const Song& song)
{
    std::vector<double> starts;
    double beat = 0.0;
    starts.push_back(beat);

    for (int bar = 1; bar <= totalBars(song); ++bar) {
        int numerator = 4;
        int denominator = 4;
        for (const auto& m : song.meter)
            if (bar >= m.fromBar && bar <= m.toBar) {
                numerator = m.numerator;
                denominator = m.denominator;
            }

        beat += static_cast<double>(numerator) * 4.0 / static_cast<double>(denominator);
        starts.push_back(beat);
    }

    return starts;
}

juce::StringArray ListeningPack::fallbackLabels(const Song& song)
{
    juce::StringArray labels;

    for (const auto& lane : song.players)
        for (const auto& part : lane.spans)
            if (part.nominal != part.style) {
                const auto label = "fallback: " + part.nominal + " played by " + part.style;
                if (! labels.contains(label))
                    labels.add(label);
            }

    return labels;
}

std::unique_ptr<te::Edit> ListeningPack::buildSong(te::Engine& engine, const Song& song, juce::String* error,
                                                   bool loadInstruments, std::vector<PlayerPatchResult>* lanePatches)
{
    auto fail = [error](const juce::String& message) -> std::unique_ptr<te::Edit> {
        if (error != nullptr)
            *error = message;
        return nullptr;
    };

    if (lanePatches != nullptr)
        lanePatches->clear();

    if (totalBars(song) <= 0)
        return fail("song has no bars");

    auto edit = te::Edit::createSingleTrackEdit(engine);
    if (edit == nullptr)
        return fail("could not create an edit");

    edit->ensureNumberOfAudioTracks(static_cast<int>(song.players.size()));
    const auto starts = barStartBeats(song);

    // The band seed decides fills and layouts across players. An unseeded edit draws a random one
    // the first time a region is made, so every song gets its own fixed seed before any region.
    BandContextBuilder::setBandSeed(*edit, static_cast<juce::uint32>(0x4c50u + song.number * 7919u), nullptr);

    TempoMapController tempoMap(*edit);

    // Meter first. A point wherever the meter differs from the bar before. Each bar start is read in engine
    // beats from the sequence as it stands, so every change lands on the engine beat its bar starts at.
    int previousNumerator = 4;
    int previousDenominator = 4;
    for (int bar = 1; bar <= totalBars(song); ++bar) {
        int numerator = 4;
        int denominator = 4;
        for (const auto& m : song.meter)
            if (bar >= m.fromBar && bar <= m.toBar) {
                numerator = m.numerator;
                denominator = m.denominator;
            }

        if (bar > 1 && numerator == previousNumerator && denominator == previousDenominator)
            continue;

        if (bar == 1 && numerator == 4 && denominator == 4) {
            previousNumerator = numerator;
            previousDenominator = denominator;
            continue;
        }

        const double engineBeat = playerbeats::quarterToEngine(edit->tempoSequence,
                                                               starts[static_cast<std::size_t>(bar - 1)]);
        if (! onWholeBeat(engineBeat))
            return fail("meter change at bar " + juce::String(bar) + " is not on a whole beat");

        const auto result = (bar == 1) ? tempoMap.setSignatureAtIndex(0, numerator, denominator)
                                       : tempoMap.setSignatureAtBeat(engineBeat, numerator, denominator);
        if (! result.ok)
            return fail("meter at bar " + juce::String(bar) + ": " + result.message);

        previousNumerator = numerator;
        previousDenominator = denominator;
    }

    // Every meter change is set, so the bar starts convert to engine beats for everything placed below.
    const auto engineStarts = engineBarStarts(*edit, starts);

    // Tempo: the first point is the song tempo at beat 0, later points sit on their bar.
    for (std::size_t i = 0; i < song.tempo.size(); ++i) {
        const auto& point = song.tempo[i];
        const double beat = engineStarts[static_cast<std::size_t>(point.fromBar - 1)];
        const auto result = (i == 0) ? tempoMap.setTempoAtIndex(0, point.bpm)
                                     : tempoMap.setTempoAtBeat(beat, point.bpm);
        if (! result.ok)
            return fail("tempo at bar " + juce::String(point.fromBar) + ": " + result.message);
    }

    // Markers: one per form section, sized to its bars.
    for (const auto& section : song.sections) {
        const int firstBar = 1 + [&song, &section] {
            int bars = 0;
            for (const auto& other : song.sections) {
                if (&other == &section)
                    break;
                bars += other.bars;
            }
            return bars;
        }();

        const double startBeat = engineStarts[static_cast<std::size_t>(firstBar - 1)];
        const double endBeat = engineStarts[static_cast<std::size_t>(firstBar - 1 + section.bars)];
        const auto result = MarkerController::add(*edit, section.name, startBeat, endBeat - startBeat);
        if (! result.ok)
            return fail("marker " + section.name + ": " + result.message);
    }

    // Chords: one per bar, cycling the section's pattern.
    ChordController::ensureChordTrack(*edit, true);
    int sectionFirstBar = 1;
    for (const auto& section : song.sections) {
        for (int offset = 0; offset < section.bars; ++offset) {
            const int bar = sectionFirstBar + offset;
            const double startBeat = engineStarts[static_cast<std::size_t>(bar - 1)];
            const double lengthBeats = engineStarts[static_cast<std::size_t>(bar)] - startBeat;
            const auto chord = section.chords[offset % juce::jmax(1, section.chords.size())];

            if (ChordController::addChord(*edit, chord, startBeat, lengthBeats, true) == nullptr)
                return fail("chord " + chord + " at bar " + juce::String(bar) + " was not accepted");
        }
        sectionFirstBar += section.bars;
    }

    // Players: one track per lane. The sound is picked first, then the regions are generated.
    const auto tracks = te::getAudioTracks(*edit);
    if (tracks.size() < static_cast<int>(song.players.size()))
        return fail("could not create one track per player");

    for (std::size_t laneIndex = 0; laneIndex < song.players.size(); ++laneIndex) {
        const auto& lane = song.players[laneIndex];
        auto* track = tracks.getUnchecked(static_cast<int>(laneIndex));
        track->setName(laneLabel(lane));
        PlayerPatchResult patch;
        if (loadInstruments)
            patch = SessionPlayerPatch::apply(*track, lane.type, lane.spans.front().style, false);
        else
            patch.kind = "skipped";

        if (lanePatches != nullptr)
            lanePatches->push_back(patch);

        for (std::size_t spanIndex = 0; spanIndex < lane.spans.size(); ++spanIndex) {
            const auto& part = lane.spans[spanIndex];

            // N4b: every meter run of one lane span reads the same seed. A run is one region, so a meter split
            // must not reseed the lane: the figure a section plays depends on the span, not on where a region starts.
            const int seed = song.number * 1009 + static_cast<int>(laneIndex) * 101 + (static_cast<int>(spanIndex) + 1) * 7;
            for (const auto& run : meterRuns(song, part)) {
                PlayerController::InsertOptions options;
                options.type = lane.type;
                options.startBeat = engineStarts[static_cast<std::size_t>(run.fromBar - 1)];
                options.bars = run.toBar - run.fromBar + 1;
                options.params = regionParams(lane, part, seed);
                options.name = laneLabel(lane);
                options.deferRegenerate = true;

                juce::String insertError;
                if (PlayerController::insertRegion(*track, options, &insertError) == nullptr)
                    return fail(lane.type + " region at bar " + juce::String(run.fromBar) + ": " + insertError);
            }
        }
    }

    // N1: the band membership a region reads (keys and synth for the bass, the bass and drums for the
    // rests) only covers the regions that exist when it is generated. Now every lane is in the edit, so
    // each region is generated once more, in lane order, the same call player.regenerate makes. The
    // seeds stay in the region params, so the pass is deterministic.
    for (std::size_t laneIndex = 0; laneIndex < song.players.size(); ++laneIndex) {
        auto* track = tracks.getUnchecked(static_cast<int>(laneIndex));
        for (auto* clip : track->getClips())
            if (auto* midi = dynamic_cast<te::MidiClip*>(clip))
                PlayerController::regenerate(*midi, {}, false);
    }

    return edit;
}

std::vector<ListeningPack::LaneCoverage> ListeningPack::coverage(te::Edit* edit, const Song& song)
{
    std::vector<LaneCoverage> lanes;
    const auto starts = barStartBeats(song);
    const auto tracks = (edit != nullptr) ? te::getAudioTracks(*edit) : juce::Array<te::AudioTrack*>();
    const auto laidOut = (edit != nullptr) ? layOutBarsOf(*edit, totalBars(song)) : LaidOutBars();
    const auto engineStarts = (edit != nullptr) ? engineBarStarts(*edit, starts) : std::vector<double>();

    for (std::size_t laneIndex = 0; laneIndex < song.players.size(); ++laneIndex) {
        const auto& lane = song.players[laneIndex];
        LaneCoverage result;
        result.label = laneLabel(lane);

        const bool hasTrack = edit != nullptr && static_cast<int>(laneIndex) < tracks.size();

        if (hasTrack) {
            juce::StringArray sources;
            for (auto* clip : tracks.getUnchecked(static_cast<int>(laneIndex))->getClips())
                if (auto* midi = dynamic_cast<te::MidiClip*>(clip))
                    if (PlayerController::isPlayerRegion(*midi))
                        sources.addIfNotAlreadyThere(
                            PlayerController::getRecipe(*midi).getProperty("lastSource", "rules").toString());
            result.source = sources.joinIntoString("+");
        }

        for (const auto& part : lane.spans) {
            for (int bar = part.fromBar; bar <= part.toBar; ++bar) {
                ++result.barsChecked;

                bool hasNote = false;
                if (hasTrack) {
                    const double from = engineStarts[static_cast<std::size_t>(bar - 1)];
                    const double to = engineStarts[static_cast<std::size_t>(bar)];
                    hasNote = trackHasNoteIn(*edit, *tracks.getUnchecked(static_cast<int>(laneIndex)), from, to);
                }

                if (hasNote)
                    continue;

                // Each lane counts only the rests of its own role (N1): drums and bass rest, keys and synth never do.
                const auto& restBars = (lane.type == "drummer" || lane.type == "percussion")
                                           ? laidOut.drums
                                           : (lane.type == "bass" ? laidOut.bass : std::vector<int>());
                if (std::find(restBars.begin(), restBars.end(), bar) != restBars.end())
                    ++result.layOutBars;
                else if (result.firstEmptyBar == 0)
                    result.firstEmptyBar = bar;
            }
        }

        lanes.push_back(result);
    }

    return lanes;
}

juce::String ListeningPack::playerRatingsRows(const Song& song, const std::vector<PlayerPatchResult>& lanes)
{
    juce::String text;
    text << "| Player (persona) | Sound | Score (1 to 5) | Action |\n| --- | --- | --- | --- |\n";
    for (std::size_t laneIndex = 0; laneIndex < song.players.size(); ++laneIndex) {
        const auto* patch = laneIndex < lanes.size() ? &lanes[laneIndex] : nullptr;
        text << "| " << laneLabel(song.players[laneIndex]) << " | " << soundLabel(patch)
             << " | Score: `[ ] / 5` | `[ ] Keep  [ ] Re-roll  [ ] Tune` |\n";
    }
    text << "\n";
    return text;
}

juce::var ListeningPack::planJson(const Song& song)
{
    auto* root = new juce::DynamicObject();
    root->setProperty("number", song.number);
    root->setProperty("title", song.title);
    root->setProperty("slug", song.slug);
    root->setProperty("genre", song.genre);

    juce::Array<juce::var> barStarts;
    for (const double beat : barStartBeats(song))
        barStarts.add(juce::var(beat));
    root->setProperty("barStarts", juce::var(barStarts));

    juce::Array<juce::var> sections;
    juce::Array<juce::var> chords;
    int firstBar = 1;
    for (const auto& section : song.sections) {
        auto* object = new juce::DynamicObject();
        object->setProperty("name", section.name);
        object->setProperty("firstBar", firstBar);
        object->setProperty("bars", section.bars);
        sections.add(juce::var(object));

        // One chord per bar, the section pattern cycled through the section, as buildSong places them.
        for (int offset = 0; offset < section.bars; ++offset)
            chords.add(juce::var(section.chords.isEmpty()
                                     ? juce::String()
                                     : section.chords[offset % section.chords.size()]));

        firstBar += section.bars;
    }
    root->setProperty("sections", juce::var(sections));
    root->setProperty("chords", juce::var(chords));

    juce::Array<juce::var> meters;
    for (const auto& meter : song.meter) {
        auto* object = new juce::DynamicObject();
        object->setProperty("from", meter.fromBar);
        object->setProperty("to", meter.toBar);
        object->setProperty("num", meter.numerator);
        object->setProperty("den", meter.denominator);
        object->setProperty("groups", meter.groups);
        meters.add(juce::var(object));
    }
    root->setProperty("meters", juce::var(meters));

    juce::Array<juce::var> tempos;
    for (const auto& point : song.tempo) {
        auto* object = new juce::DynamicObject();
        object->setProperty("from", point.fromBar);
        object->setProperty("bpm", point.bpm);
        tempos.add(juce::var(object));
    }
    root->setProperty("tempos", juce::var(tempos));

    juce::Array<juce::var> lanes;
    for (std::size_t laneIndex = 0; laneIndex < song.players.size(); ++laneIndex) {
        const auto& lane = song.players[laneIndex];

        juce::Array<juce::var> spans;
        for (const auto& part : lane.spans) {
            auto* object = new juce::DynamicObject();
            object->setProperty("from", part.fromBar);
            object->setProperty("to", part.toBar);
            object->setProperty("style", part.style);
            object->setProperty("nominal", part.nominal);
            object->setProperty("low", part.lowNote);
            object->setProperty("high", part.highNote);
            spans.add(juce::var(object));
        }

        auto* object = new juce::DynamicObject();
        object->setProperty("type", lane.type);
        object->setProperty("persona", lane.persona);
        object->setProperty("label", laneLabel(lane));
        // The conductor is track 0 of the song's MIDI file, so lane i is track i + 1.
        object->setProperty("midiTrack", static_cast<int>(laneIndex) + 1);
        object->setProperty("spans", juce::var(spans));
        lanes.add(juce::var(object));
    }
    root->setProperty("lanes", juce::var(lanes));

    return juce::var(root);
}

int ListeningPack::renderPack(te::Engine& engine, const juce::File& outDir, const juce::String& wave,
                              const juce::String& commit, const std::function<void(const juce::String&)>& log)
{
    auto say = [&log](const juce::String& line) {
        if (log)
            log(line);
    };

    if (! outDir.createDirectory()) {
        say("Could not create " + outDir.getFullPathName());
        return 1;
    }

    int failures = 0;
    int loadedLanes = 0;
    int fallbackLanes = 0;
    std::vector<juce::String> sections;

    const auto& selectedSongs = wave.containsIgnoreCase("k3a-played") ? k3aSongs(true)
                              : wave.containsIgnoreCase("k3a-sketch") ? k3aSongs(false)
                              : wave.containsIgnoreCase("exempla") ? exemplaSongs() : songs();
    for (const auto& song : selectedSongs) {
        const juce::String base = juce::String(song.number).paddedLeft('0', 2) + "_" + song.slug;
        const juce::String name = "Song " + juce::String(song.number) + " " + song.title;
        say("Building " + name);

        juce::String error;
        std::vector<PlayerPatchResult> lanePatches;
        // KANTUS_PACK_MIDI_ONLY=1 writes the MIDI and plan only, with no instrument loaded and no WAV:
        // the same notes in seconds, for tuning against the MIDI measures of the audit.
        const bool midiOnly = juce::SystemStats::getEnvironmentVariable("KANTUS_PACK_MIDI_ONLY", {}).isNotEmpty();
        auto edit = buildSong(engine, song, &error, ! midiOnly, &lanePatches);
        if (edit == nullptr) {
            say("  build failed: " + error);
            ++failures;
            continue;
        }

        for (const auto& patch : lanePatches) {
            if (patch.kind == "sfz" || patch.kind == "sf2" || patch.kind == "vst3")
                ++loadedLanes;
            else
                ++fallbackLanes;
        }

        juce::String section = "## Song " + juce::String(song.number) + ": " + song.title + " (" + song.genre + ")\n\n";
        section << "Files: `" << base << ".wav`, `" << base << ".mid`\n\n";
        section << "Form: ";
        juce::StringArray formParts;
        for (const auto& s : song.sections)
            formParts.add(s.name + "(" + juce::String(s.bars) + ")");
        section << formParts.joinIntoString(", ") << "\n\n";

        for (const auto& lane : coverage(edit.get(), song)) {
            const bool ok = lane.firstEmptyBar == 0;
            const juce::String laid = lane.layOutBars > 0 ? " (" + juce::String(lane.layOutBars) + " bars laid out by the band)" : juce::String();
            // A played style that fell back to the rules says so here, where a missing bank would show.
            const juce::String from = lane.source.isNotEmpty() ? ", from " + lane.source : juce::String();
            say("  " + lane.label + (ok ? ": every bar sounds" : ": first empty bar " + juce::String(lane.firstEmptyBar)) + laid + from);
            if (! ok)
                ++failures;
        }

        const auto mid = outDir.getChildFile(base + ".mid");
        juce::String midiError;
        ExportController midiExporter(*edit);
        const bool midiOk = midiExporter.exportMidi(mid, std::nullopt, {}, &midiError);
        if (! midiOk) {
            say("  MIDI export failed: " + midiError);
            ++failures;
        }

        const auto wav = outDir.getChildFile(base + ".wav");
        auto* messageManager = juce::MessageManager::getInstance();
        bool wavOk = false;

        if (! midiOnly) {
            const double started = juce::Time::getMillisecondCounterHiRes();
            ListeningRenderThread worker(*edit, wav);
            worker.startThread(juce::Thread::Priority::normal);

            const double deadline = started + kRenderLimitMs;
            while (! worker.finished.load(std::memory_order_acquire) && juce::Time::getMillisecondCounterHiRes() < deadline)
                messageManager->runDispatchLoopUntil(20);

            if (! worker.finished.load(std::memory_order_acquire))
                worker.signalThreadShouldExit();

            worker.waitForThreadToExit(-1);
            MessageThreadRenderStatus::releaseOrphans();

            const double wallSeconds = (juce::Time::getMillisecondCounterHiRes() - started) / 1000.0;
            wavOk = worker.outcome.success && wav.existsAsFile();
            const double seconds = wavOk ? wavSeconds(wav) : -1.0;

            if (! wavOk) {
                say("  WAV render failed: " + (worker.outcome.error.isNotEmpty() ? worker.outcome.error : juce::String("timed out")));
                ++failures;
            } else {
                say("  wrote " + wav.getFileName() + " (" + juce::String(wav.getSize()) + " bytes, "
                    + juce::String(seconds, 1) + " s of audio, rendered in " + juce::String(wallSeconds, 1) + " s)");
            }
        }

        if (midiOk)
            say("  wrote " + mid.getFileName() + " (" + juce::String(mid.getSize()) + " bytes)");

        // N6c tool: KANTUS_PACK_STEMS=1 also writes one WAV per lane (before master plugins) into
        // <base>_stems, so the analyser can show which part makes a section loud or soft.
        if (wavOk && juce::SystemStats::getEnvironmentVariable("KANTUS_PACK_STEMS", {}).isNotEmpty()) {
            const auto stemDir = outDir.getChildFile(base + "_stems");
            stemDir.deleteRecursively();
            stemDir.createDirectory();
            ListeningRenderThread stemWorker(*edit, stemDir);
            stemWorker.stems = true;
            stemWorker.startThread(juce::Thread::Priority::normal);
            const double stemDeadline = juce::Time::getMillisecondCounterHiRes() + kRenderLimitMs * 4;
            while (! stemWorker.finished.load(std::memory_order_acquire) && juce::Time::getMillisecondCounterHiRes() < stemDeadline)
                messageManager->runDispatchLoopUntil(20);
            if (! stemWorker.finished.load(std::memory_order_acquire))
                stemWorker.signalThreadShouldExit();
            stemWorker.waitForThreadToExit(-1);
            MessageThreadRenderStatus::releaseOrphans();
            if (stemWorker.outcome.success)
                say("  wrote " + juce::String(static_cast<int>(stemWorker.outcome.files.size())) + " stems to " + stemDir.getFileName());
            else
                say("  stem render failed: " + (stemWorker.outcome.error.isNotEmpty() ? stemWorker.outcome.error : juce::String("timed out")));
        }

        const auto planFile = outDir.getChildFile(base + "_plan.json");
        if (planFile.replaceWithText(juce::JSON::toString(planJson(song)))) {
            say("  wrote " + planFile.getFileName());
        } else {
            say("  plan write failed: " + planFile.getFullPathName());
            ++failures;
        }

        section << playerRatingsRows(song, lanePatches);

        const auto fallbacks = fallbackLabels(song);
        if (fallbacks.isEmpty())
            section << "Fallbacks: none.\n\n";
        else {
            section << "Fallbacks:\n";
            for (const auto& label : fallbacks)
                section << "- `" << label << "`\n";
            section << "\n";
        }

        section << "Limits:\n";
        for (const auto& limit : song.limits)
            section << "- " << limit << "\n";
        section << "\n";

        sections.push_back(section);
        say("  done " + name);

        edit.reset();
    }

    outDir.getChildFile("ratings.md").replaceWithText(ratingsDocument(wave, commit, sections, loadedLanes, fallbackLanes));
    say("Wrote " + outDir.getChildFile("ratings.md").getFullPathName());

    return failures == 0 ? 0 : 1;
}

} // namespace kantus
