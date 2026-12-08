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
            // K1.5: a followed onset on a backbeat carries no kick or snare weight at all.
            if (nearBeat(inBar, 1.0) || nearBeat(inBar, 3.0))
                backbeatLight = backbeatLight && o.kick == 0.0f && o.snare == 0.0f;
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
    bool looseOk = true;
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
        // K1.5: a take whose kick and snare offsets spread over 25 ms is loose. It is not centred, so its
        // median is no pocket to measure; it must come out with a take pocket of 0.
        if (choice.pocketSpreadMs > 25.0) {
            looseOk = looseOk && choice.pocketCentreMs == 0.0;
            detail << style << " loose take (spread " << juce::String(choice.pocketSpreadMs, 1) << " ms, left uncentred), ";
            continue;
        }
        std::nth_element(offsets.begin(), offsets.begin() + static_cast<std::ptrdiff_t>(offsets.size() / 2), offsets.end());
        const double median = offsets[offsets.size() / 2];
        worstCentre = std::max(worstCentre, std::abs(median));
        detail << style << " " << juce::String(median, 1) << " ms (take pocket " << juce::String(choice.pocketCentreMs, 1) << "), ";
    }
    check("K1 corpus drummers sit centred on the grid with Feel at 0, and a loose take is left uncentred (median kick and snare offset: "
              + detail.trimCharactersAtEnd(", ") + ")",
          worstCentre <= 6.0 && looseOk);
}

//==============================================================================
// K1.5: Follow moves kicks only, from every source. Both drummers judge strong beats, pushes and
// bass sixteenths with one helper (engine/StrongBeats.h), the pocket skips loose takes, and the
// chorus boost keeps to the headroom under 127.

std::vector<Note> bassNotes()
{
    std::vector<Note> notes;
    for (int bar = 0; bar < 2; ++bar)
        for (const double b : { 0.0, 1.0, 1.5, 2.0, 3.0, 3.5 })
            notes.push_back({ bar * 4.0 + b, b < 2.0 ? 36 : 43, 0.45 });
    return notes;
}

// Chords on every beat, three notes and a fourth on the strong beats. The backbeats are louder, so
// the median velocity stays soft and the old reader would have marked them as dynamic peaks.
void addChordsWithLouderBackbeats(te::AudioTrack& track)
{
    std::vector<Note> notes;
    for (int bar = 0; bar < 2; ++bar)
        for (const double b : { 0.0, 1.0, 2.0, 3.0 }) {
            const double beat = bar * 4.0 + b;
            for (const int p : { 60, 64, 67 })
                notes.push_back({ beat, p, 0.9 });
            if (std::fmod(b, 2.0) < 0.5)
                notes.push_back({ beat, 72, 0.9 });
        }
    auto* clip = addClip(track, "Electric Piano Chords", 0.0, 8.0, notes);
    if (clip != nullptr)
        for (auto* n : clip->getSequence().getNotes())
            if (std::fmod(n->getStartBeat().inBeats(), 2.0) > 0.5)
                n->setVelocity(124, nullptr);
}

void checkFollowChordSnares(const CheckFn& check)
{
    // A chord part's loud backbeats are snare marks (the bass and the accent map read them), its strong
    // beats are kicks, and no onset is both.
    KomitesTruthFixture fixture(1);
    auto* track = fixture.track(0);
    addChordsWithLouderBackbeats(*track);

    const auto onsets = BandContextBuilder::rhythmFromTrack(fixture.get(), track->itemID, 0.0, 8.0, frameFor(8.0), nullptr);
    int backbeatSnares = 0, strongKicks = 0;
    bool snaresOnBackbeatsOnly = true, neverBoth = true;
    for (const auto& o : onsets) {
        const double inBar = std::fmod(o.gridBeat, 4.0);
        const bool backbeat = nearBeat(inBar, 1.0) || nearBeat(inBar, 3.0);
        if (o.snare > 0.0f) {
            snaresOnBackbeatsOnly = snaresOnBackbeatsOnly && backbeat;
            backbeatSnares += backbeat && o.snare >= 0.5f ? 1 : 0;
        }
        if ((nearBeat(inBar, 0.0) || nearBeat(inBar, 2.0)) && o.kick > 0.0f)
            ++strongKicks;
        neverBoth = neverBoth && ! (o.kick > 0.0f && o.snare > 0.0f);
    }
    check("Follow: a chord part marks its loud backbeats as snares and its strong beats as kicks, never both "
          "(onsets " + describe(onsets) + ")",
          backbeatSnares == 4 && strongKicks == 4 && snaresOnBackbeatsOnly && neverBoth);
}

void checkFollowKickOrSnare(const CheckFn& check)
{
    // A drum part with kick and snare, a chord part and a bass line. A drum part's snares come through as
    // snare marks, its kicks as kicks; the bass line writes no snare; no onset from any source is both.
    KomitesTruthFixture fixture(3);
    auto* drums = fixture.track(0);
    auto* chords = fixture.track(1);
    auto* bass = fixture.track(2);

    std::vector<Note> drumNotes;
    for (int bar = 0; bar < 2; ++bar) {
        drumNotes.push_back({ bar * 4.0, 36, 0.2 });
        drumNotes.push_back({ bar * 4.0 + 2.0, 36, 0.2 });
        drumNotes.push_back({ bar * 4.0 + 1.0, 38, 0.2 });
        drumNotes.push_back({ bar * 4.0 + 3.0, 38, 0.2 });
    }
    addClip(*drums, "Drums", 0.0, 8.0, drumNotes);
    addChordsWithLouderBackbeats(*chords);
    addClip(*bass, "Bass Line", 0.0, 8.0, bassNotes());

    int total = 0, both = 0, drumSnares = 0, drumKicks = 0, bassSnares = 0;
    for (auto* track : { drums, chords, bass }) {
        const auto onsets = BandContextBuilder::rhythmFromTrack(fixture.get(), track->itemID, 0.0, 8.0, frameFor(8.0), nullptr);
        for (const auto& o : onsets) {
            ++total;
            both += (o.kick > 0.0f && o.snare > 0.0f) ? 1 : 0;
            const double inBar = std::fmod(o.gridBeat, 4.0);
            if (track == drums) {
                drumSnares += ((nearBeat(inBar, 1.0) || nearBeat(inBar, 3.0)) && o.snare >= 0.6f) ? 1 : 0;
                drumKicks += ((nearBeat(inBar, 0.0) || nearBeat(inBar, 2.0)) && o.kick >= 0.55f) ? 1 : 0;
            }
            if (track == bass)
                bassSnares += o.snare > 0.0f ? 1 : 0;
        }
    }
    check("Follow: a followed onset is a kick or a snare, never both; a drum part's snares come through (drum "
          "part, chord part, bass line; " + juce::String(total) + " onsets, " + juce::String(both) + " both, drum snares "
              + juce::String(drumSnares) + "/4, drum kicks " + juce::String(drumKicks) + "/4, bass snares "
              + juce::String(bassSnares) + ")",
          total > 0 && both == 0 && drumSnares == 4 && drumKicks == 4 && bassSnares == 0);
}

void checkFollowStoredGrouping(const CheckFn& check)
{
    KomitesTruthFixture fixture(1);
    auto* track = fixture.track(0);
    addClip(*track, "Bass Line", 0.0, 8.0, bassNotes());

    // A region built by the builder stores the even grouping of 4/4 (four quarter pulses) for every bar.
    // That must not make beats 2 and 4 strong: only the downbeat and beat 3 are.
    BandContext frame = frameFor(8.0);
    frame.pocket.groupStarts.assign(2, std::vector<double> { 0.0, 1.0, 2.0, 3.0 });
    FollowRole role = FollowRole::none;
    const auto onsets = BandContextBuilder::rhythmFromTrack(fixture.get(), track->itemID, 0.0, 8.0, frame, nullptr, &role);

    // A backbeat bass note is an onset with no kick weight (K1.5), so a kick on beat 2 or 4 would show up
    // as a weighted onset on a backbeat. The strong ones must still come through as kicks.
    int strongOnsets = 0;
    bool quietBackbeats = true, strongKicks = true;
    for (const auto& o : onsets) {
        const double inBar = std::fmod(o.gridBeat, 4.0);
        if (nearBeat(inBar, 1.0) || nearBeat(inBar, 3.0))
            quietBackbeats = quietBackbeats && o.kick == 0.0f;
        if (nearBeat(inBar, 0.0) || nearBeat(inBar, 2.0)) {
            ++strongOnsets;
            strongKicks = strongKicks && o.kick >= 0.7f;
        }
    }
    check("Follow: a stored 4/4 grouping does not make beats 2 and 4 strong (role " + juce::String(followRoleName(role))
              + ", onsets " + describe(onsets) + ")",
          role == FollowRole::bass && strongOnsets > 0 && quietBackbeats && strongKicks);
}

/** Where a kick (pitch 36) sits at beat, within a tolerance. */
bool kickNear(const std::vector<DrumNote>& notes, double beat)
{
    for (const auto& n : notes)
        if (! n.muted && n.pitch == 36 && std::abs(n.startBeats - beat) < 0.12)
            return true;
    return false;
}

/** A followed bass line: one onset per entry (beat, kick weight), in beat order. */
void addBassOnsets(BandContext& context, const std::vector<std::pair<double, float>>& onsets)
{
    context.followRole = FollowRole::bass;
    context.hasFollowTrack = true;
    for (const auto& [beat, weight] : onsets) {
        RhythmOnset onset;
        onset.beat = beat;
        onset.gridBeat = beat;
        onset.offsetMs = 0.0;
        onset.kick = weight;
        onset.velocity = 100;
        context.followRhythm.push_back(onset);
    }
}

void checkFollowStrongKickFourFour(const CheckFn& check)
{
    // A followed bass note on beat 3 of every bar, at full weight and full Lock. The style's own pattern
    // (hip hop) has no kick there, so the kick must come from the follow.
    const int bars = 8;
    BandContext context = frameFor(bars * 4.0);
    context.pocket.bandSeed = 7;
    std::vector<std::pair<double, float>> onsets;
    for (int bar = 0; bar < bars; ++bar)
        onsets.emplace_back(bar * 4.0 + 2.0, 1.0f);
    addBassOnsets(context, onsets);

    DrummerRequest request;
    request.style = "hiphop";
    request.bars = bars;
    request.beatsPerBar = 4;
    request.bpm = 120.0;
    request.complexity = 0.5;
    request.intensity = 0.5;
    request.humanize = 0.0;
    request.feel = 0.0;
    request.fills = 0.0;
    request.followStrength = 1.0;
    request.seed = 99;
    const auto drums = DrummerGenerator::generate(request, context);

    int placed = 0;
    for (int bar = 0; bar < bars; ++bar)
        placed += kickNear(drums, bar * 4.0 + 2.0) ? 1 : 0;
    check("Follow: a followed strong-beat bass note gets its kick in 4/4 (rules drummer, " + juce::String(placed)
              + " of " + juce::String(bars) + " bars)",
          placed == bars);
}

void checkFollowStrongKickSixEight(const CheckFn& check)
{
    // In 6/8 the strong beats are the bar and the second dotted quarter (1.5). The pattern places no kick there.
    const int bars = 4;
    BandContext context;
    context.pocket.bpm = 120.0;
    context.pocket.beatsPerBar = 6;
    context.pocket.beatUnit = 0.5;
    context.pocket.humanize = 0.0;
    context.pocket.bandSeed = 7;
    context.regionStartBar = 0;
    context.regionLengthBeats = bars * 3.0;
    std::vector<std::pair<double, float>> onsets;
    for (int bar = 0; bar < bars; ++bar)
        onsets.emplace_back(bar * 3.0 + 1.5, 1.0f);
    addBassOnsets(context, onsets);

    DrummerRequest request;
    request.style = "rock";
    request.bars = bars;
    request.beatsPerBar = 3;   // quarter note beats per bar, as the player sets it for 6/8
    request.bpm = 120.0;
    request.complexity = 0.5;
    request.intensity = 0.5;
    request.humanize = 0.0;
    request.feel = 0.0;
    request.fills = 0.0;
    request.followStrength = 1.0;
    request.seed = 99;
    const auto drums = DrummerGenerator::generate(request, context);

    int placed = 0;
    for (int bar = 0; bar < bars; ++bar)
        placed += kickNear(drums, bar * 3.0 + 1.5) ? 1 : 0;
    check("Follow: a followed strong-beat bass note gets its kick in 6/8 (rules drummer, " + juce::String(placed)
              + " of " + juce::String(bars) + " bars)",
          placed == bars);
}

void checkFollowSixteenthBass(const CheckFn& check)
{
    // Bass sixteenths on 1e and 3e: neither strong, a push, a backbeat nor beside a snare. Each one may add
    // a kick at Lock 0.9 and none at Lock 0.4.
    const int bars = 8;
    auto kicksOnSixteenths = [bars](double lock) {
        BandContext context = frameFor(bars * 4.0);
        context.pocket.bandSeed = 7;
        std::vector<std::pair<double, float>> onsets;
        for (int bar = 0; bar < bars; ++bar) {
            onsets.emplace_back(bar * 4.0 + 0.25, 0.32f);
            onsets.emplace_back(bar * 4.0 + 2.25, 0.32f);
        }
        addBassOnsets(context, onsets);

        DrummerRequest request;
        request.style = "rock";
        request.bars = bars;
        request.beatsPerBar = 4;
        request.bpm = 120.0;
        request.complexity = 0.5;
        request.intensity = 0.5;
        request.humanize = 0.0;
        request.feel = 0.0;
        request.fills = 0.0;
        request.followStrength = lock;
        request.seed = 99;
        const auto drums = DrummerGenerator::generate(request, context);

        int count = 0;
        for (const auto& n : drums) {
            if (n.muted || n.pitch != 36)
                continue;
            const double inBar = std::fmod(n.startBeats, 4.0);
            count += (std::abs(inBar - 0.25) < 0.05 || std::abs(inBar - 2.25) < 0.05) ? 1 : 0;
        }
        return count;
    };

    const int high = kicksOnSixteenths(0.9);
    const int low = kicksOnSixteenths(0.4);
    check("Follow: a Lock 0.9 bass sixteenth adds a kick, the same note at Lock 0.4 does not (sixteenth kicks "
              + juce::String(high) + " at Lock 0.9, " + juce::String(low) + " at Lock 0.4)",
          high > 0 && low == 0);
}

void checkFollowGrooveEngineStrongKick(const CheckFn& check)
{
    const auto& library = GrooveLibrary::shared();
    if (! library.isLoaded()) {
        check("Follow: groove engine strong-beat kick skipped: the groove library is not loaded in this run", true);
        return;
    }

    // The corpus engine serves 4/4 only, so the 6/8 case is covered by the rules drummer alone.
    const int bars = 16;
    BandContext context = frameFor(bars * 4.0);
    context.pocket.bpm = 100.0;
    context.pocket.humanize = 0.0;
    context.pocket.bandSeed = 7;
    std::vector<std::pair<double, float>> onsets;
    for (int bar = 0; bar < bars; ++bar)
        onsets.emplace_back(bar * 4.0 + 2.0, 1.0f);
    addBassOnsets(context, onsets);

    DrummerRequest request;
    request.style = "rock";
    request.bars = bars;
    request.beatsPerBar = 4;
    request.bpm = 100.0;
    request.complexity = 0.5;
    request.intensity = 0.5;
    request.humanize = 0.0;
    request.feel = 0.0;
    request.fills = 0.0;
    request.followStrength = 1.0;
    request.seed = 4242;
    DrumGrooveChoice choice;
    const auto notes = DrumGrooveEngine::generate(request, context, library, {}, &choice);

    int placed = 0;
    for (int bar = 0; bar < bars; ++bar)
        placed += kickNear(notes, bar * 4.0 + 2.0) ? 1 : 0;
    // The corpus adds a strong kick with the table weight of its slot (0.7 on beat 3), so most bars must have one.
    check("Follow: the groove engine gets a followed strong-beat bass note's kick in 4/4 (served "
              + juce::String(choice.served ? "yes" : "no") + ", " + juce::String(placed) + " of " + juce::String(bars) + " bars)",
          choice.served && placed >= bars / 2);
}

void checkPocketSpread(const CheckFn& check)
{
    // A loose take: kick and snare offsets spread over 40 ms around a median of 10 ms. Its median is no pocket.
    const std::vector<double> loose { -30.0, -20.0, -10.0, 0.0, 10.0, 20.0, 30.0, 40.0, 50.0 };
    double looseSpread = 0.0;
    const double looseCentre = DrumGrooveEngine::pocketCentreFor(loose, &looseSpread);

    // A tight take: the same median with a 10 ms spread, so the take is centred on it.
    const std::vector<double> tight { 0.0, 2.5, 5.0, 7.5, 10.0, 12.5, 15.0, 17.5, 20.0 };
    double tightSpread = 0.0;
    const double tightCentre = DrumGrooveEngine::pocketCentreFor(tight, &tightSpread);

    check("Follow: a take with a 40 ms spread is not centred, one with a 10 ms spread is (spreads "
              + juce::String(looseSpread, 1) + " and " + juce::String(tightSpread, 1) + " ms, centres "
              + juce::String(looseCentre, 1) + " and " + juce::String(tightCentre, 1) + " ms)",
          std::abs(looseSpread - 40.0) < 1.0e-6 && looseCentre == 0.0
              && std::abs(tightSpread - 10.0) < 1.0e-6 && std::abs(tightCentre - 10.0) < 1.0e-6);
}

void checkChorusHeadroom(const CheckFn& check)
{
    // A hit at 118 has 9 of the 63 steps of headroom under 127, so it gains at most 9/63 of the full boost.
    const double share = DrumGrooveEngine::chorusBoostShare(118);
    const double limit = (127.0 - 118.0) / 63.0;
    check("Follow: a chorus hit at velocity 118 gains at most (127-118)/63 of the full boost (share "
              + juce::String(share, 4) + ", limit " + juce::String(limit, 4) + ")",
          share <= limit + 1.0e-9 && DrumGrooveEngine::chorusBoostShare(64) >= 1.0 - 1.0e-9
              && DrumGrooveEngine::chorusBoostShare(127) <= 1.0e-9);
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
    checkFollowChordSnares(check);
    checkFollowKickOrSnare(check);
    checkFollowStoredGrouping(check);
    checkFollowStrongKickFourFour(check);
    checkFollowStrongKickSixEight(check);
    checkFollowSixteenthBass(check);
    checkFollowGrooveEngineStrongKick(check);
    checkPocketSpread(check);
    checkChorusHeadroom(check);
}

} // namespace kantus::tests
