#include "tests/KomitesTruthSelfTests.h"

#include "engine/BandContextBuilder.h"
#include "engine/ComposeEngine.h"
#include "engine/DrumGrooveEngine.h"
#include "engine/DrummerGenerator.h"
#include "engine/GrooveLibrary.h"
#include "engine/PlayerController.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <set>
#include <vector>

namespace kantus::tests {

namespace {

class KomitesTruthHeadlessBehaviour final : public te::EngineBehaviour
{
public:
    bool autoInitialiseDeviceManager() override { return false; }
};

/** Borrows the running engine, or builds a headless one, for an Edit with `tracks` audio tracks. */
class KomitesTruthFixture
{
public:
    explicit KomitesTruthFixture(int tracks = 2)
    {
        auto engines = te::Engine::getEngines();
        if (! engines.isEmpty()) {
            edit = te::Edit::createSingleTrackEdit(*engines.getFirst());
        } else {
            engine = std::make_unique<te::Engine>(juce::String("KantusKomitesTruthSelfTest"), nullptr,
                                                  std::make_unique<KomitesTruthHeadlessBehaviour>());
            edit = te::Edit::createSingleTrackEdit(*engine);
        }
        edit->ensureNumberOfAudioTracks(tracks);
    }

    te::Edit& get() { return *edit; }
    te::AudioTrack* track(int index) { return te::getAudioTracks(*edit)[index]; }

private:
    std::unique_ptr<te::Engine> engine;
    std::unique_ptr<te::Edit> edit;
};

struct Note { double beat; int pitch; double length; };

te::MidiClip* addClip(te::AudioTrack& track, const juce::String& name, double startBeat, double endBeat,
                      const std::vector<Note>& notes)
{
    auto& edit = track.edit;
    const auto start = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
    const auto end = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(endBeat));
    auto* clip = track.insertMIDIClip(name, te::TimeRange(start, end), nullptr).get();
    if (clip != nullptr)
        for (const auto& n : notes)
            clip->getSequence().addNote(n.pitch, te::BeatPosition::fromBeats(n.beat - startBeat),
                                        te::BeatDuration::fromBeats(n.length), 96, 0, nullptr);
    return clip;
}

BandContext frameFor(double beats)
{
    BandContext frame;
    frame.regionLengthBeats = beats;
    frame.pocket.bpm = 120.0;
    frame.pocket.beatsPerBar = 4;
    frame.pocket.beatUnit = 1.0;
    frame.pocket.humanize = 0.0;
    return frame;
}

bool nearBeat(double a, double b) { return std::abs(a - b) < 0.05; }

juce::String describe(const std::vector<RhythmOnset>& onsets)
{
    juce::String text;
    for (const auto& o : onsets)
        text << juce::String(o.gridBeat, 2) << (o.kick > 0.0f ? "k" : "") << (o.snare > 0.0f ? "s" : "") << " ";
    return text.trim();
}

void checkFollowRoles(const CheckFn& check)
{
    // A bass line: quarter and eighth notes in the low register.
    {
        KomitesTruthFixture fixture(1);
        auto* track = fixture.track(0);
        std::vector<Note> notes;
        for (int bar = 0; bar < 2; ++bar)
            for (const double b : { 0.0, 1.0, 1.5, 2.0, 3.0, 3.5 })
                notes.push_back({ bar * 4.0 + b, b < 2.0 ? 36 : 43, 0.45 });
        addClip(*track, "Bass Line", 0.0, 8.0, notes);

        FollowRole role = FollowRole::none;
        const auto onsets = BandContextBuilder::rhythmFromTrack(fixture.get(), track->itemID, 0.0, 8.0,
                                                               frameFor(8.0), nullptr, &role);
        bool strongKicks = true, backbeatLight = true;
        for (const auto& o : onsets) {
            const double inBar = std::fmod(o.gridBeat, 4.0);
            if (nearBeat(inBar, 0.0) || nearBeat(inBar, 2.0))
                strongKicks = strongKicks && o.kick >= 0.7f;
            if (nearBeat(inBar, 1.0) || nearBeat(inBar, 3.0))
                backbeatLight = backbeatLight && o.kick <= 0.3f;
        }
        check("K1 Follow reads a low single line as a bass line, kicks on 1 and 3, the backbeat left to the snare (role "
                  + juce::String(followRoleName(role)) + ", onsets " + describe(onsets) + ")",
              role == FollowRole::bass && strongKicks && backbeatLight && ! onsets.empty());
    }

    // A chord part: the same triad stabbed on every eighth for a bar, then a new chord.
    {
        KomitesTruthFixture fixture(1);
        auto* track = fixture.track(0);
        std::vector<Note> notes;
        for (int step = 0; step < 16; ++step) {
            const double beat = step * 0.5;
            const bool second = beat >= 4.0;
            for (const int p : second ? std::vector<int> { 65, 69, 72 } : std::vector<int> { 60, 64, 67 })
                notes.push_back({ beat, p, 0.4 });
        }
        addClip(*track, "Electric Piano Chords", 0.0, 8.0, notes);

        FollowRole role = FollowRole::none;
        const auto onsets = BandContextBuilder::rhythmFromTrack(fixture.get(), track->itemID, 0.0, 8.0,
                                                               frameFor(8.0), nullptr, &role);
        const bool onlyChanges = onsets.size() == 2 && nearBeat(onsets[0].gridBeat, 0.0) && nearBeat(onsets[1].gridBeat, 4.0);
        check("K1 Follow reads stabbed chords as chord changes: kicks only where the chord changes, not on every stab (role "
                  + juce::String(followRoleName(role)) + ", onsets " + describe(onsets) + ")",
              role == FollowRole::chords && onlyChanges);
    }

    // A melody: single notes above the bass register, with a rest before the second phrase.
    {
        KomitesTruthFixture fixture(1);
        auto* track = fixture.track(0);
        addClip(*track, "Melody", 0.0, 8.0,
                { { 0.0, 72, 0.5 }, { 0.5, 74, 0.5 }, { 1.0, 76, 0.5 }, { 1.5, 77, 0.5 }, { 2.0, 79, 1.0 },
                  { 4.0, 79, 0.5 }, { 4.5, 77, 0.5 }, { 5.0, 76, 0.5 }, { 5.5, 74, 0.5 }, { 6.0, 72, 1.5 } });

        FollowRole role = FollowRole::none;
        const auto onsets = BandContextBuilder::rhythmFromTrack(fixture.get(), track->itemID, 0.0, 8.0,
                                                               frameFor(8.0), nullptr, &role);
        check("K1 Follow reads a high single line as a melody and marks only its phrase starts (role "
                  + juce::String(followRoleName(role)) + ", onsets " + describe(onsets) + ")",
              role == FollowRole::melody && onsets.size() <= 3);
    }
}

void checkKickOrSnareNeverBoth(const CheckFn& check)
{
    KomitesTruthFixture fixture(1);
    auto* track = fixture.track(0);
    std::vector<Note> notes;
    // Accented chord hits on beats 2 and 4 and changes on 1: the old reader made these kick and snare at once.
    for (int bar = 0; bar < 2; ++bar)
        for (const double b : { 0.0, 1.0, 2.0, 3.0 })
            for (const int p : { 60 + bar * 5, 64 + bar * 5, 67 + bar * 5 })
                notes.push_back({ bar * 4.0 + b, p, 0.9 });
    auto* clip = addClip(*track, "Comping", 0.0, 8.0, notes);
    if (clip != nullptr) // louder backbeats
        for (auto* n : clip->getSequence().getNotes())
            if (std::fmod(n->getStartBeat().inBeats(), 2.0) > 0.5)
                n->setVelocity(124, nullptr);

    const auto onsets = BandContextBuilder::rhythmFromTrack(fixture.get(), track->itemID, 0.0, 8.0, frameFor(8.0), nullptr);
    bool never = true;
    for (const auto& o : onsets)
        never = never && ! (o.kick > 0.0f && o.snare > 0.0f);
    check("K1 a followed note becomes a kick or a snare, never both (onsets " + describe(onsets) + ")", never);
}

void checkRulesDrummerBlends(const CheckFn& check)
{
    // A followed chord part with changes on every half bar, at Lock 100%: the rules drummer keeps
    // its own kick on 1 and adds no kick on the backbeat (the old engine replaced the pattern).
    KomitesTruthFixture fixture(1);
    auto* track = fixture.track(0);
    std::vector<Note> notes;
    const int roots[] { 60, 65, 67, 62, 60, 65, 67, 62 };
    for (int half = 0; half < 8; ++half)
        for (const int i : { 0, 4, 7 })
            notes.push_back({ half * 2.0, roots[half] + i, 1.8 });
    addClip(*track, "Pad", 0.0, 16.0, notes);

    auto context = frameFor(16.0);
    context.followRhythm = BandContextBuilder::rhythmFromTrack(fixture.get(), track->itemID, 0.0, 16.0, context, nullptr,
                                                               &context.followRole);
    context.hasFollowTrack = true;

    DrummerRequest request;
    request.style = "rock";
    request.bars = 4;
    request.seed = 99;
    request.fills = 0.0;
    request.followStrength = 1.0;
    request.complexity = 0.5;
    const auto drums = DrummerGenerator::generate(request, context);

    int kicksOnOne = 0, kicksOnBackbeat = 0;
    for (const auto& n : drums) {
        if (n.muted || (n.pitch != 35 && n.pitch != 36))
            continue;
        // Measured from the nearest bar line, so a kick played a hair early still counts as beat 1.
        const double inBar = std::fmod(n.startBeats + 0.12, 4.0) - 0.12;
        kicksOnOne += std::abs(inBar) < 0.12 ? 1 : 0;
        kicksOnBackbeat += (std::abs(inBar - 1.0) < 0.12 || std::abs(inBar - 3.0) < 0.12) ? 1 : 0;
    }
    check("K1 at Lock 100% the rules drummer blends a followed chord part into its own pattern (kicks on 1: "
              + juce::String(kicksOnOne) + " of 4 bars, on the backbeat: " + juce::String(kicksOnBackbeat) + ")",
          kicksOnOne >= 4 && kicksOnBackbeat == 0);
}

void checkDefaultProgression(const CheckFn& check)
{
    KomitesTruthFixture fixture(1);
    auto* track = fixture.track(0);
    auto* self = addClip(*track, "Bass Region", 0.0, 32.0, {});

    BandContextBuilder::Options options;
    options.playerType = "bass";
    options.self = self;
    options.style = "pop";
    const auto context = BandContextBuilder::build(fixture.get(), 0.0, 32.0, options);

    juce::StringArray symbols;
    std::set<int> roots;
    for (const auto& c : context.chords) {
        symbols.add(c.symbol);
        roots.insert(c.rootPc);
    }
    check("K1 with no chords anywhere the band plays an 8-bar default progression, not one tonic chord ("
              + symbols.joinIntoString(" ") + "; source " + context.chordsSource + ")",
          context.chordsDefaultProgression && context.chords.size() == 8 && roots.size() >= 4
              && symbols.joinIntoString(" ") == "C G Am F C G F G" && context.chordsSource.startsWith("default"));

    options.style = "jazz";
    const auto jazz = BandContextBuilder::build(fixture.get(), 0.0, 32.0, options);
    check("K1 the default progression follows the style family (jazz starts "
              + (jazz.chords.empty() ? juce::String("nothing") : jazz.chords.front().symbol) + ")",
          ! jazz.chords.empty() && jazz.chords.front().symbol == "Dm7");
}

void checkChordalSourceTrack(const CheckFn& check)
{
    KomitesTruthFixture fixture(2);
    auto* keysTrack = fixture.track(0);
    auto* playerTrack = fixture.track(1);
    keysTrack->setName("Electric Piano Chords");
    std::vector<Note> notes;
    const std::vector<std::vector<int>> chords { { 60, 64, 67 }, { 65, 69, 72 }, { 67, 71, 74 }, { 57, 60, 64 } };
    for (int bar = 0; bar < 4; ++bar)
        for (const double b : { 0.0, 1.5, 2.5 })
            for (const int p : chords[static_cast<std::size_t>(bar)])
                notes.push_back({ bar * 4.0 + b, p, 0.9 });
    addClip(*keysTrack, "EP", 0.0, 16.0, notes);
    auto* self = addClip(*playerTrack, "Bass Region", 0.0, 16.0, {});

    BandContextBuilder::Options options;
    options.playerType = "bass";
    options.self = self;
    const auto context = BandContextBuilder::build(fixture.get(), 0.0, 16.0, options);

    juce::StringArray symbols;
    for (const auto& c : context.chords)
        symbols.add(c.symbol);
    check("K1 with no Chord track the band reads the chords a hand-played chordal part already plays ("
              + symbols.joinIntoString(" ") + "; source " + context.chordsSource + ")",
          ! context.chordsDefaultProgression && context.chordsSource == "Electric Piano Chords"
              && context.chords.size() >= 4 && context.chords.front().rootPc == 0);
}

void checkChordParser(const CheckFn& check)
{
    struct Case { const char* symbol; std::vector<int> intervals; };
    const std::vector<Case> cases {
        { "Cm7(b5)", { 0, 3, 6, 10 } }, { "Cm7b5", { 0, 3, 6, 10 } },
        { "C+7", { 0, 4, 8, 10 } },      { "C7#5", { 0, 4, 8, 10 } },  { "Caug7", { 0, 4, 8, 10 } },
        { "C7b5", { 0, 4, 6, 10 } },     { "C9sus4", { 0, 5, 7, 10, 14 } }, { "C7sus", { 0, 5, 7, 10 } },
        { "C7sus4", { 0, 5, 7, 10 } },   { "C7(b9)", { 0, 4, 7, 10, 13 } },
        { "Cmaj7", { 0, 4, 7, 11 } },    { "Cm7", { 0, 3, 7, 10 } },  { "C7", { 0, 4, 7, 10 } },
        { "Cdim", { 0, 3, 6 } },         { "Csus4", { 0, 5, 7 } },
    };
    juce::StringArray wrong;
    for (const auto& c : cases) {
        const auto parsed = ComposeEngine::parseChordSymbol(c.symbol);
        auto got = parsed.has_value() ? parsed->intervals : std::vector<int> {};
        std::sort(got.begin(), got.end());
        auto want = c.intervals;
        std::sort(want.begin(), want.end());
        if (got != want)
            wrong.add(c.symbol);
    }
    const auto degree = ComposeEngine::parseChordSymbol(juce::String("C") + juce::String::fromUTF8("\xC2\xB0"));
    const bool degreeOk = degree.has_value() && degree->intervals == std::vector<int> { 0, 3, 6 };
    if (! degreeOk)
        wrong.add("C-degree");
    check("K1 the chord parser reads half-diminished, augmented sevenths, altered fifths and sus extensions ("
              + juce::String(static_cast<int>(cases.size()) + 1 - wrong.size()) + " of "
              + juce::String(static_cast<int>(cases.size()) + 1) + " right"
              + (wrong.isEmpty() ? juce::String() : ", wrong: " + wrong.joinIntoString(" ")) + ")",
          wrong.isEmpty());
}

void checkPerMarkerWithoutMarkers(const CheckFn& check)
{
    KomitesTruthFixture fixture(1);
    auto* track = fixture.track(0);
    PlayerController::Settings settings;
    settings.request.style = "rock";
    settings.bars = 4;
    const int created = track != nullptr ? PlayerController::insertDrummerRegionsPerMarker(fixture.get(), *track, settings) : 0;

    int bars = 0;
    juce::String engine;
    for (auto* t : te::getAudioTracks(fixture.get()))
        for (auto* clip : t->getClips())
            if (auto* midi = dynamic_cast<te::MidiClip*>(clip); midi != nullptr && PlayerController::isPlayerRegion(*midi)) {
                const auto recipe = PlayerController::getRecipe(*midi);
                bars = static_cast<int>(recipe["bars"]);
                engine = recipe["engine"].toString();
            }
    check("K1 Insert Drummer per Marker with no markers makes one 8-bar region on the corpus-first engine (created "
              + juce::String(created) + ", bars " + juce::String(bars) + ", engine " + engine + ")",
          created == 1 && bars == 8 && engine == "auto");
}

void checkNoChordsIsVisible(const CheckFn& check)
{
    KomitesTruthFixture fixture(1);
    auto* track = fixture.track(0);
    juce::String text;
    if (track != nullptr) {
        PlayerController::InsertOptions options;
        options.type = "bass";
        options.startBeat = 0.0;
        options.bars = 2;
        options.params = juce::var(new juce::DynamicObject());
        options.params.getDynamicObject()->setProperty("style", "rockFinger");
        options.params.getDynamicObject()->setProperty("followTrackId", "");
        if (auto* clip = PlayerController::insertRegion(*track, options))
            text = PlayerController::explain(*clip)["text"].toString();
    }
    check("K1 a bass region with no chords anywhere says so in its why line (\"" + text + "\")",
          text.contains("No Chord track yet") && text.contains("by default"));
}

void checkPocketCentred(const CheckFn& check)
{
    const auto& library = GrooveLibrary::shared();
    if (! library.isLoaded()) {
        check("K1 pocket centring skipped: the groove library is not loaded in this run", true);
        return;
    }

    BandContext context = frameFor(32.0);
    context.pocket.bpm = 100.0;
    context.pocket.humanize = 0.5;
    context.pocket.bandSeed = 7;

    double worstCentre = 0.0;
    juce::String detail;
    for (const char* style : { "rock", "funk", "pop" }) {
        DrummerRequest request;
        request.style = style;
        request.bars = 8;
        request.seed = 4242;
        request.fills = 0.0;
        request.humanize = 0.5;
        request.feel = 0.0;
        DrumGrooveChoice choice;
        const auto notes = DrumGrooveEngine::generate(request, context, library, {}, &choice);

        std::vector<double> offsets;
        for (const auto& n : notes) {
            if (n.muted || (n.pitch != 36 && n.pitch != 38 && n.pitch != 35 && n.pitch != 40))
                continue;
            const double grid = std::round(n.startBeats * 4.0) / 4.0;
            offsets.push_back((n.startBeats - grid) * 60000.0 / context.pocket.bpm);
        }
        if (offsets.size() < 8)
            continue;
        std::nth_element(offsets.begin(), offsets.begin() + static_cast<std::ptrdiff_t>(offsets.size() / 2), offsets.end());
        const double median = offsets[offsets.size() / 2];
        worstCentre = std::max(worstCentre, std::abs(median));
        detail << style << " " << juce::String(median, 1) << " ms (take pocket " << juce::String(choice.pocketCentreMs, 1) << "), ";
    }
    check("K1 corpus drummers sit centred on the grid with Feel at 0 (median kick and snare offset: "
              + detail.trimCharactersAtEnd(", ") + ")",
          worstCentre <= 6.0);
}

} // namespace

void runKomitesTruthSelfTests(const CheckFn& check)
{
    checkFollowRoles(check);
    checkKickOrSnareNeverBoth(check);
    checkRulesDrummerBlends(check);
    checkDefaultProgression(check);
    checkChordalSourceTrack(check);
    checkChordParser(check);
    checkPerMarkerWithoutMarkers(check);
    checkNoChordsIsVisible(check);
    checkPocketCentred(check);
}

} // namespace kantus::tests
