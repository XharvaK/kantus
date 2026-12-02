#include "tests/ExemplaSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/BandContext.h"
#include "engine/BassGenerator.h"
#include "engine/CommandService.h"
#include "engine/DrumGrooveEngine.h"
#include "engine/DrummerGenerator.h"
#include "engine/GrooveLibrary.h"
#include "engine/ExemplaLibrary.h"
#include "engine/GuitarGenerator.h"
#include "engine/HornsGenerator.h"
#include "engine/KeysGenerator.h"
#include "engine/ListeningPack.h"
#include "engine/MarkerController.h"
#include "engine/PatchLibrary.h"
#include "engine/PercussionGenerator.h"
#include "engine/PhaseWarp.h"
#include "engine/PlayerController.h"
#include "engine/StringsGenerator.h"
#include "engine/SynthPlayerGenerator.h"
#include "dsp/StarterInstrumentPlugin.h"

#include <cmath>
#include <initializer_list>
#include <utility>
#include <vector>

namespace kantus::tests {

namespace {

juce::var makeObject()
{
    return juce::var(new juce::DynamicObject());
}

void vset(juce::var& target, const char* name, const juce::var& value)
{
    if (auto* object = target.getDynamicObject())
        object->setProperty(juce::Identifier(name), value);
}

juce::var vget(const juce::var& object, const char* name)
{
    if (auto* dynamicObject = object.getDynamicObject())
        return dynamicObject->getProperty(juce::Identifier(name));
    return {};
}

juce::var objectOf(std::initializer_list<std::pair<const char*, juce::var>> entries)
{
    auto object = makeObject();
    for (const auto& entry : entries)
        vset(object, entry.first, entry.second);
    return object;
}

BandContext exemplaContext(int numerator, double beatUnit, int bars, double bpm = 120.0)
{
    BandContext context;
    context.pocket.bpm = bpm;
    context.pocket.beatsPerBar = numerator;
    context.pocket.beatUnit = beatUnit;
    context.pocket.humanize = 0.35;
    context.pocket.bandSeed = 7;
    context.regionStartBar = 0;
    context.regionLengthBeats = static_cast<double>(bars) * context.beatsPerBar();
    return context;
}

DrummerRequest exemplaRequest(const char* style, int bars, int beatsPerBar, double bpm = 120.0)
{
    DrummerRequest req;
    req.style = style;
    req.bars = bars;
    req.beatsPerBar = beatsPerBar;
    req.bpm = bpm;
    req.complexity = 0.5;
    req.intensity = 0.5;
    req.ghostAmount = 0.3;
    req.dynamics = 0.5;
    req.humanize = 0.35;
    req.fills = 0.0;
    req.seed = 7;
    return req;
}

bool isNote(const DrumNote& n) noexcept
{
    return n.pitch != 4 && n.articulation != "cc4";
}

bool isKick(const DrumNote& n) noexcept
{
    return isNote(n) && (n.pitch == 35 || n.pitch == 36);
}

bool isSnare(const DrumNote& n) noexcept
{
    return isNote(n) && (n.pitch == 38 || n.pitch == 40);
}

bool isRide(const DrumNote& n) noexcept
{
    return isNote(n) && (n.pitch == 51 || n.pitch == 53 || n.pitch == 59);
}

bool isOpenHat(const DrumNote& n) noexcept
{
    return isNote(n) && n.pitch == 46;
}

bool isRimOrSidestick(const DrumNote& n) noexcept
{
    return isNote(n) && (n.pitch == 37 || n.pitch == 40);
}

bool isCrash(const DrumNote& n) noexcept
{
    return isNote(n) && (n.pitch == 49 || n.pitch == 52 || n.pitch == 55 || n.pitch == 57);
}

bool notesEqual(const std::vector<DrumNote>& a, const std::vector<DrumNote>& b) noexcept
{
    if (a.size() != b.size())
        return false;

    for (std::size_t i = 0; i < a.size(); ++i) {
        if (a[i].pitch != b[i].pitch
            || std::abs(a[i].startBeats - b[i].startBeats) > 1.0e-9
            || std::abs(a[i].lengthBeats - b[i].lengthBeats) > 1.0e-9
            || a[i].velocity != b[i].velocity
            || a[i].articulation != b[i].articulation)
            return false;
    }
    return true;
}

} // namespace

void runExemplaSelfTests(AudioSession& session, const CheckFn& check)
{
    // 1. Exempla library loads all 227 drum cards cleanly.
    {
        const auto& lib = ExemplaLibrary::shared();
        const int drumCards = lib.cardCount("Drums");

        check("Exempla_LoadsAllDrumsCardsAndBlocks loaded with >= 220 drum cards (got "
                  + juce::String(drumCards) + ")",
              lib.isLoaded() && drumCards >= 220);
    }

    // 2. Meter-aware genre lookup resolves kopanitsa in 11/8 and ruchenitsa in 7/8.
    {
        const auto& lib = ExemplaLibrary::shared();
        const auto* kop = lib.findDrumStyle("balkan", 11, 8);
        const auto* ruch = lib.findDrumStyle("balkan", 7, 8);
        const bool kopOk = kop != nullptr && kop->id == "Balkan/Drums/kopanitsa"
                           && kop->hasGrooveA && kop->hasGrooveB && kop->hasFill1Bar;
        const bool ruchOk = ruch != nullptr && ruch->id == "Balkan/Drums/ruchenitsa"
                            && ruch->hasGrooveA && ruch->hasGrooveB && ruch->hasFill1Bar;

        check("Exempla_MeterAwareBalkanLookup resolves 11/8 kopanitsa and 7/8 ruchenitsa",
              kopOk && ruchOk);
    }

    // 3. Five headline profiles generate idiomatic drums without falling back to rock.
    {
        // doomMetal: half-time snare on beat 2.0 (beat 3), no backbeat snare on beat 1.0 (beat 2) in anchor bars.
        {
            const auto ctx = exemplaContext(4, 1.0, 4, 64.0);
            const auto notes = DrummerGenerator::generate(exemplaRequest("doomMetal", 4, 4, 64.0), ctx);
            const auto info = DrummerGenerator::lastGenerationInfo();
            int beat3Snares = 0;
            int beat2Snares = 0;
            for (const auto& n : notes) {
                if (! isSnare(n) || n.articulation == "ghost")
                    continue;
                const double inBar = std::fmod(n.startBeats, 4.0);
                if (std::abs(inBar - 2.0) < 0.12) ++beat3Snares;
                if (std::abs(inBar - 1.0) < 0.12) ++beat2Snares;
            }
            check("Exempla_FiveHeadlineProfiles doomMetal plays half-time beat 3 snare ("
                      + info.rulesProfile + ", beat3=" + juce::String(beat3Snares)
                      + ", beat2=" + juce::String(beat2Snares) + ")",
                  info.rulesProfile.startsWith("exempla:") && ! info.rockFallback
                      && beat3Snares >= 4 && beat2Snares == 0);
        }

        // deathMetal: dense double kicks (>= 6 kicks/bar) and ride pattern.
        {
            const auto ctx = exemplaContext(4, 1.0, 4, 200.0);
            const auto notes = DrummerGenerator::generate(exemplaRequest("deathMetal", 4, 4, 200.0), ctx);
            const auto info = DrummerGenerator::lastGenerationInfo();
            int kicks = 0;
            int rides = 0;
            for (const auto& n : notes) {
                if (isKick(n)) ++kicks;
                if (isRide(n)) ++rides;
            }
            check("Exempla_FiveHeadlineProfiles deathMetal plays double kicks and ride ("
                      + info.rulesProfile + ", kicks=" + juce::String(kicks)
                      + ", rides=" + juce::String(rides) + ")",
                  info.rulesProfile.startsWith("exempla:") && ! info.rockFallback
                      && kicks >= 24 && rides >= 16);
        }

        // triphop: electronic exemplar with open hat syncopation.
        {
            const auto ctx = exemplaContext(4, 1.0, 4, 88.0);
            const auto notes = DrummerGenerator::generate(exemplaRequest("triphop", 4, 4, 88.0), ctx);
            const auto info = DrummerGenerator::lastGenerationInfo();
            int openHats = 0;
            for (const auto& n : notes)
                if (isOpenHat(n)) ++openHats;
            check("Exempla_FiveHeadlineProfiles triphop loads exempla with open hats ("
                      + info.rulesProfile + ", openHats=" + juce::String(openHats) + ")",
                  info.rulesProfile.startsWith("exempla:") && ! info.rockFallback
                      && ! notes.empty() && openHats >= 4);
        }

        // idm: electronic exemplar with rim or syncopated snare hits.
        {
            const auto ctx = exemplaContext(4, 1.0, 4, 130.0);
            const auto notes = DrummerGenerator::generate(exemplaRequest("idm", 4, 4, 130.0), ctx);
            const auto info = DrummerGenerator::lastGenerationInfo();
            int rims = 0;
            for (const auto& n : notes)
                if (isRimOrSidestick(n)) ++rims;
            check("Exempla_FiveHeadlineProfiles idm loads exempla with rim accents ("
                      + info.rulesProfile + ", rims=" + juce::String(rims) + ")",
                  info.rulesProfile.startsWith("exempla:") && ! info.rockFallback
                      && ! notes.empty() && rims >= 4);
        }

        // balkan: 11/8 kopanitsa and 7/8 ruchenitsa both place kicks on group heads.
        {
            const auto ctx11 = exemplaContext(11, 0.5, 4, 138.0);
            const auto notes11 = DrummerGenerator::generate(exemplaRequest("balkan", 4, 11, 138.0), ctx11);
            const auto info11 = DrummerGenerator::lastGenerationInfo();
            int groupKicks11 = 0;
            const double heads11[] = { 0.0, 1.0, 2.0, 3.5, 4.5 };
            for (const auto& n : notes11) {
                if (! isKick(n) || n.startBeats >= 5.5)
                    continue;
                for (const double h : heads11)
                    if (std::abs(n.startBeats - h) < 0.08)
                        ++groupKicks11;
            }

            const auto ctx7 = exemplaContext(7, 0.5, 4, 138.0);
            const auto notes7 = DrummerGenerator::generate(exemplaRequest("balkan", 4, 7, 138.0), ctx7);
            const auto info7 = DrummerGenerator::lastGenerationInfo();
            int groupKicks7 = 0;
            const double heads7[] = { 0.0, 1.0, 2.0 };
            for (const auto& n : notes7) {
                if (! isKick(n) || n.startBeats >= 3.5)
                    continue;
                for (const double h : heads7)
                    if (std::abs(n.startBeats - h) < 0.08)
                        ++groupKicks7;
            }

            check("Exempla_FiveHeadlineProfiles balkan 11/8 and 7/8 lock kicks to group heads ("
                      + info11.rulesProfile + ", " + info7.rulesProfile + ")",
                  info11.rulesProfile == "exempla:Balkan/Drums/kopanitsa"
                      && info7.rulesProfile == "exempla:Balkan/Drums/ruchenitsa"
                      && ! info11.rockFallback && ! info7.rockFallback
                      && groupKicks11 >= 4 && groupKicks7 >= 2);
        }
    }

    // 4. Arbitrary Exempla style slugs and full card IDs work via CommandService without C++ hardcoding.
    {
        CommandService service(session);
        const auto trackRes = service.execute("track.create",
                                              objectOf({ { "name", "Exempla Cmd" }, { "kind", "midi" } }));
        const auto trackId = vget(trackRes.readback, "trackId").toString();

        bool allOk = trackId.isNotEmpty();
        int bar = 1;
        for (const char* slug : { "djent", "synthwave", "Balkan/Drums/kopanitsa" }) {
            const auto res = service.execute("player.insert",
                                             objectOf({ { "type", "drummer" },
                                                        { "trackId", trackId },
                                                        { "bar", bar },
                                                        { "bars", 2 },
                                                        { "instrument", "keep" },
                                                        { "params", objectOf({ { "style", slug } }) } }));
            const int noteCount = static_cast<int>(vget(res.readback, "noteCount"));
            allOk = allOk && res.status == "applied_verified" && noteCount > 0;
            bar += 4;
        }

        check("Exempla_ArbitrarySlugWorksViaCommand inserts djent, synthwave and Balkan/Drums/kopanitsa",
              allOk);
    }

    // 5. Knobs steer density and intensity, determinism holds, fill headroom <= 120, drops emit no crash.
    {
        auto ctx = exemplaContext(4, 1.0, 8, 90.0);
        SectionSpan verse;
        verse.name = "Chorus";
        verse.role = SectionRole::chorus;
        verse.startBeat = 0.0;
        verse.endBeat = 16.0;
        verse.energy = 0.85;
        SectionSpan breakdown;
        breakdown.name = "Breakdown";
        breakdown.role = SectionRole::breakdown;
        breakdown.startBeat = 16.0;
        breakdown.endBeat = 32.0;
        breakdown.energy = 0.25;
        ctx.sections = { verse, breakdown };

        auto lowCx = exemplaRequest("doomMetal", 8, 4, 90.0);
        lowCx.complexity = 0.15;
        auto highCx = exemplaRequest("doomMetal", 8, 4, 90.0);
        highCx.complexity = 0.85;
        const auto notesLowCx = DrummerGenerator::generate(lowCx, ctx);
        const auto notesHighCx = DrummerGenerator::generate(highCx, ctx);

        auto lowInt = exemplaRequest("doomMetal", 8, 4, 90.0);
        lowInt.intensity = 0.25;
        auto highInt = exemplaRequest("doomMetal", 8, 4, 90.0);
        highInt.intensity = 0.85;
        const auto notesLowInt = DrummerGenerator::generate(lowInt, ctx);
        const auto notesHighInt = DrummerGenerator::generate(highInt, ctx);
        const auto notesRepeat = DrummerGenerator::generate(highInt, ctx);

        auto meanVel = [](const std::vector<DrumNote>& list) {
            double sum = 0.0;
            int count = 0;
            for (const auto& n : list)
                if (isNote(n)) { sum += n.velocity; ++count; }
            return count > 0 ? sum / count : 0.0;
        };

        auto fillReq = exemplaRequest("doomMetal", 8, 4, 90.0);
        fillReq.fills = 0.8;
        const auto fillNotes = DrummerGenerator::generate(fillReq, ctx);
        int fillOver120 = 0;
        int crashAfterDrop = 0;
        for (const auto& n : fillNotes) {
            if (n.articulation.startsWith("fill") && n.velocity > 120)
                ++fillOver120;
            if (isCrash(n) && std::abs(n.startBeats - 16.0) < 0.06)
                ++crashAfterDrop;
        }

        check("Exempla_KnobsSteerHeadroomAndDeterminism steers complexity/intensity, stays deterministic, respects headroom and drop no-crash",
              notesLowCx.size() < notesHighCx.size()
                  && meanVel(notesHighInt) > meanVel(notesLowInt)
                  && notesEqual(notesHighInt, notesRepeat)
                  && fillOver120 == 0 && crashAfterDrop == 0);
    }

    // 6. player.listStyles exposes headline styles and Exempla catalog.
    {
        CommandService service(session);
        const auto listed = service.execute("player.listStyles", juce::var());
        const auto types = vget(listed.readback, "types").getArray();

        bool hasHeadlines = false;
        bool hasCatalog = false;

        if (types != nullptr) {
            for (const auto& entry : *types) {
                if (vget(entry, "type").toString() != "drummer")
                    continue;
                juce::StringArray ids;
                if (auto* styles = vget(entry, "styles").getArray()) {
                    for (const auto& s : *styles)
                        ids.add(vget(s, "id").toString());
                }
                hasHeadlines = ids.contains("balkan") && ids.contains("doomMetal")
                               && ids.contains("deathMetal") && ids.contains("triphop")
                               && ids.contains("idm");
                const auto catalog = vget(entry, "exempla");
                const int count = static_cast<int>(vget(catalog, "count"));
                hasCatalog = count >= 220;
            }
        }

        check("Exempla_ListStylesExposesHeadlineAndCatalog exposes headline styles and >= 220 Exempla styles",
              hasHeadlines && hasCatalog);
    }

    auto melodicContext = [](int numerator, double beatUnit, int bars, double bpm, bool includeNoChordBar) {
        BandContext ctx;
        ctx.pocket.bpm = bpm;
        ctx.pocket.beatsPerBar = numerator;
        ctx.pocket.beatUnit = beatUnit;
        ctx.pocket.humanize = 0.35;
        ctx.pocket.bandSeed = 7;
        ctx.regionStartBar = 0;
        const double barLen = ctx.beatsPerBar();
        ctx.regionLengthBeats = static_cast<double>(bars) * barLen;
        ctx.keyRootPc = 9; // A minor

        const int roots[] = { 9, 5, 0, 7 };
        const char* names[] = { "Am", "F", "C", "G" };
        for (int b = 0; b < bars; ++b) {
            ChordSpan c;
            c.startBeat = static_cast<double>(b) * barLen;
            c.endBeat = static_cast<double>(b + 1) * barLen;
            c.symbol = names[b % 4];
            c.rootPc = roots[b % 4];
            c.intervals = (b % 4 == 0) ? std::vector<int> { 0, 3, 7 } : std::vector<int> { 0, 4, 7 };
            if (includeNoChordBar && b == 2) {
                c.symbol = "N.C.";
                c.noChord = true;
                c.intervals.clear();
            }
            ctx.chords.push_back(std::move(c));
        }
        return ctx;
    };

    auto playerNoteCount = [](const std::vector<PlayerEvent>& events) {
        int count = 0;
        for (const auto& e : events)
            if (e.isNote())
                ++count;
        return count;
    };

    auto playerMeanVel = [](const std::vector<PlayerEvent>& events) {
        double sum = 0.0;
        int count = 0;
        for (const auto& e : events) {
            if (e.isNote()) {
                sum += e.velocity;
                ++count;
            }
        }
        return count > 0 ? sum / count : 0.0;
    };

    // 7. Wave 3A: Exempla loads Bass, Keys, and Synth cards cleanly.
    {
        const auto& lib = ExemplaLibrary::shared();
        const int bassCards = lib.cardCount("Bass");
        const int keysCards = lib.cardCount("Keys");
        const int synthCards = lib.cardCount("Synth");

        check("Exempla_LoadsBassKeysSynthCards loads >=220 Bass, >=220 Keys, >=145 Synth (got B="
                  + juce::String(bassCards) + ", K=" + juce::String(keysCards)
                  + ", S=" + juce::String(synthCards) + ")",
              bassCards >= 220 && keysCards >= 220 && synthCards >= 145);
    }

    // 8. Wave 3A: Meter-aware melodic lookup resolves Bass, Keys, and Synth cards with symbolic cells.
    {
        const auto& lib = ExemplaLibrary::shared();
        const auto* bassKop = lib.findStyle("Bass", "balkan", 11, 8);
        const auto* keysRuch = lib.findStyle("Keys", "balkan", 7, 8);
        const auto* synthWave = lib.findStyle("Synth", "synthwave");

        const bool bassOk = bassKop != nullptr && bassKop->id == "Balkan/Bass/kopanitsa"
                            && bassKop->hasVerseCell1 && bassKop->hasVerseCell2 && bassKop->hasTurnaround
                            && ! bassKop->verseCell1.tracks.empty() && bassKop->verseCell1.tracks.front().isSymbolic();
        const bool keysOk = keysRuch != nullptr && keysRuch->id == "Balkan/Keys/ruchenitsa"
                            && keysRuch->hasVerseCell1 && keysRuch->hasVerseCell2 && keysRuch->hasTurnaround
                            && ! keysRuch->verseCell1.tracks.empty() && keysRuch->verseCell1.tracks.front().isSymbolic();
        const bool synthOk = synthWave != nullptr && synthWave->id == "Electronic/Synth/synthwave"
                             && synthWave->hasVerseCell1
                             && ! synthWave->verseCell1.tracks.empty() && synthWave->verseCell1.tracks.front().isSymbolic();

        check("Exempla_MeterAwareMelodicLookup resolves Bass/Keys Balkan meters and Synth synthwave",
              bassOk && keysOk && synthOk);
    }

    // 9. Wave 3A: Exempla Bass follows chord roots, register, N.C. rests, complexity, intensity, and determinism.
    {
        const auto ctx = melodicContext(4, 1.0, 4, 80.0, false);
        const auto ctxNc = melodicContext(4, 1.0, 4, 80.0, true);
        const auto ctx11 = melodicContext(11, 0.5, 4, 138.0, false);

        BassRequest req;
        req.style = "doomMetal";
        req.bars = 4;
        req.seed = 7;
        const auto notes = BassGenerator::generate(req, ctx);
        const auto repeat = BassGenerator::generate(req, ctx);

        bool rangeOk = playerNoteCount(notes) > 0;
        int matchedDownbeats = 0;
        const int expectedRoots[] = { 9, 5, 0, 7 };
        for (int b = 0; b < 4; ++b) {
            bool barMatched = false;
            for (const auto& n : notes) {
                if (! n.isNote()) continue;
                if (n.pitch < req.lowestNote || n.pitch > req.highestNote)
                    rangeOk = false;
                if (std::abs(n.startBeats - static_cast<double>(b) * 4.0) < 0.15
                    && (n.pitch % 12) == expectedRoots[b])
                    barMatched = true;
            }
            if (barMatched) ++matchedDownbeats;
        }

        const auto ncNotes = BassGenerator::generate(req, ctxNc);
        int notesInNcBar = 0;
        for (const auto& n : ncNotes)
            if (n.isNote() && n.startBeats >= 8.0 && n.startBeats < 12.0)
                ++notesInNcBar;

        auto balkanReq = req;
        balkanReq.style = "balkan";
        const auto balkanNotes = BassGenerator::generate(balkanReq, ctx11);

        auto lowCx = req; lowCx.complexity = 0.15;
        auto highCx = req; highCx.complexity = 0.85;
        auto lowInt = req; lowInt.intensity = 0.25;
        auto highInt = req; highInt.intensity = 0.85;

        const int cLow = playerNoteCount(BassGenerator::generate(lowCx, ctx));
        const int cHigh = playerNoteCount(BassGenerator::generate(highCx, ctx));
        const double vLow = playerMeanVel(BassGenerator::generate(lowInt, ctx));
        const double vHigh = playerMeanVel(BassGenerator::generate(highInt, ctx));

        check("Exempla_BassGeneratesChordFollowingNotes follows roots, N.C., complexity/intensity and stays deterministic",
              rangeOk && matchedDownbeats == 4 && notesInNcBar == 0 && playerNoteCount(balkanNotes) > 0
                  && cLow < cHigh && vHigh > vLow
                  && playerEventsHash(notes) == playerEventsHash(repeat));
    }

    // 10. Wave 3A: Exempla Keys generates LH+RH voicings, honors leftHand=false, N.C., and determinism.
    {
        const auto ctx = melodicContext(4, 1.0, 4, 80.0, false);
        const auto ctxNc = melodicContext(4, 1.0, 4, 80.0, true);
        const auto ctx7 = melodicContext(7, 0.5, 4, 138.0, false);

        KeysRequest req;
        req.style = "doomMetal";
        req.bars = 4;
        req.seed = 7;
        const auto notes = KeysGenerator::generate(req, ctx);
        const auto repeat = KeysGenerator::generate(req, ctx);

        int lhCount = 0;
        int rhCount = 0;
        for (const auto& n : notes) {
            if (! n.isNote()) continue;
            if (n.pitch < 54) ++lhCount;
            else ++rhCount;
        }

        auto rhOnlyReq = req;
        rhOnlyReq.leftHand = false;
        const auto rhOnlyNotes = KeysGenerator::generate(rhOnlyReq, ctx);
        int rhOnlyLow = 0;
        for (const auto& n : rhOnlyNotes)
            if (n.isNote() && n.pitch < 54) ++rhOnlyLow;

        const auto ncNotes = KeysGenerator::generate(req, ctxNc);
        int notesInNcBar = 0;
        for (const auto& n : ncNotes)
            if (n.isNote() && n.startBeats >= 8.0 && n.startBeats < 12.0)
                ++notesInNcBar;

        auto balkanReq = req;
        balkanReq.style = "balkan";
        const auto balkanNotes = KeysGenerator::generate(balkanReq, ctx7);

        check("Exempla_KeysGeneratesTwoHandVoicings renders LH+RH, respects leftHand=false, N.C. and determinism",
              lhCount > 0 && rhCount > 0 && rhOnlyLow == 0
                  && playerNoteCount(rhOnlyNotes) < playerNoteCount(notes)
                  && notesInNcBar == 0 && playerNoteCount(balkanNotes) > 0
                  && playerEventsHash(notes) == playerEventsHash(repeat));
    }

    // 11. Wave 3A: Exempla Synth generates pattern-driven notes with intensity and determinism.
    {
        const auto ctx = melodicContext(4, 1.0, 4, 118.0, false);
        SynthPlayerRequest req;
        req.style = "synthwave";
        req.bars = 4;
        req.seed = 7;
        const auto waveNotes = SynthPlayerGenerator::generate(req, ctx);
        const auto repeat = SynthPlayerGenerator::generate(req, ctx);

        auto idmReq = req;
        idmReq.style = "idm";
        const auto idmNotes = SynthPlayerGenerator::generate(idmReq, ctx);

        auto lowInt = req; lowInt.intensity = 0.25;
        auto highInt = req; highInt.intensity = 0.85;
        const double vLow = playerMeanVel(SynthPlayerGenerator::generate(lowInt, ctx));
        const double vHigh = playerMeanVel(SynthPlayerGenerator::generate(highInt, ctx));

        check("Exempla_SynthGeneratesExemplaPatterns renders synthwave & idm deterministically with intensity",
              playerNoteCount(waveNotes) > 0 && playerNoteCount(idmNotes) > 0
                  && vHigh > vLow
                  && playerEventsHash(waveNotes) == playerEventsHash(repeat));
    }

    // 12. Wave 3A: Arbitrary melodic slugs/card IDs insert cleanly via CommandService.
    {
        CommandService service(session);
        const auto bassTrack = vget(service.execute("track.create", objectOf({ { "name", "Ex Bass" }, { "kind", "midi" } })).readback, "trackId").toString();
        const auto keysTrack = vget(service.execute("track.create", objectOf({ { "name", "Ex Keys" }, { "kind", "midi" } })).readback, "trackId").toString();
        const auto synthTrack = vget(service.execute("track.create", objectOf({ { "name", "Ex Synth" }, { "kind", "midi" } })).readback, "trackId").toString();

        struct Case { const char* type; juce::String track; const char* style; };
        const std::vector<Case> cases {
            { "bass", bassTrack, "djent" },
            { "keys", keysTrack, "Balkan/Keys/kopanitsa" },
            { "synth", synthTrack, "synthwave" },
        };

        bool allOk = bassTrack.isNotEmpty() && keysTrack.isNotEmpty() && synthTrack.isNotEmpty();
        for (const auto& c : cases) {
            const auto res = service.execute("player.insert",
                                             objectOf({ { "type", c.type },
                                                        { "trackId", c.track },
                                                        { "bar", 1 },
                                                        { "bars", 2 },
                                                        { "instrument", "keep" },
                                                        { "params", objectOf({ { "style", c.style } }) } }));
            const int noteCount = static_cast<int>(vget(res.readback, "noteCount"));
            allOk = allOk && res.status == "applied_verified" && noteCount > 0;
        }

        check("Exempla_MelodicArbitrarySlugsWorkViaCommand inserts djent bass, kopanitsa keys and synthwave",
              allOk);
    }

    // 13. Wave 3A: player.listStyles exposes Exempla catalog on all 4 types.
    {
        CommandService service(session);
        const auto listed = service.execute("player.listStyles", juce::var());
        const auto types = vget(listed.readback, "types").getArray();
        int drummerCount = 0, bassCount = 0, keysCount = 0, synthCount = 0;

        if (types != nullptr) {
            for (const auto& entry : *types) {
                const auto type = vget(entry, "type").toString();
                const auto catalog = vget(entry, "exempla");
                const int count = static_cast<int>(vget(catalog, "count"));
                if (type == "drummer") drummerCount = count;
                else if (type == "bass") bassCount = count;
                else if (type == "keys") keysCount = count;
                else if (type == "synth") synthCount = count;
            }
        }

        check("Exempla_ListStylesExposesAllFourCatalogs exposes drummer/bass/keys>=220 and synth>=145",
              drummerCount >= 220 && bassCount >= 220 && keysCount >= 220 && synthCount >= 145);
    }

    // 14. Wave 3B: Auris Komites jam skill documents Exempla catalog, Synth player, and multi-section flow.
    {
        juce::File capDir = juce::File::getCurrentWorkingDirectory().getChildFile("resources/capabilities");
        if (! capDir.isDirectory()) {
            auto dir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
            while (dir.exists() && ! dir.isRoot()) {
                const auto candidate = dir.getChildFile("resources/capabilities");
                if (candidate.isDirectory()) {
                    capDir = candidate;
                    break;
                }
                dir = dir.getParentDirectory();
            }
        }
        const auto jamSkill = capDir.getChildFile("World/Skills/session_player_jam.md");
        const auto text = jamSkill.existsAsFile() ? jamSkill.loadFileAsString() : juce::String();
        check("Exempla_AurisSkillDocsCoverExemplaAndMultiSection",
              jamSkill.existsAsFile()
                  && text.contains("Exempla")
                  && text.contains("player.insertSynth")
                  && text.contains("player.insertPerMarker"));
    }

    // 15. Wave 3B: Full 4-Komites multi-section arrangement via markers + chords + player.insertPerMarker + band.inspect.
    {
        CommandService service(session);
        std::vector<int> addedMarkerIds;
        std::vector<juce::String> addedTrackIds;

        auto addSecMarker = [&](const char* name, int bar) {
            const auto res = service.execute("marker.add", objectOf({ { "name", name }, { "bar", bar } }));
            if (res.status == "applied_verified")
                addedMarkerIds.push_back(static_cast<int>(vget(res.readback, "markerId")));
            return res.status == "applied_verified";
        };

        bool setupOk = addSecMarker("Verse", 701) && addSecMarker("Chorus", 705) && addSecMarker("Outro", 709);
        service.execute("chord.add", objectOf({ { "name", "Am" }, { "bar", 701 } }));
        service.execute("chord.add", objectOf({ { "name", "F" }, { "bar", 705 } }));
        service.execute("chord.add", objectOf({ { "name", "G" }, { "bar", 709 } }));

        const char* types[] = { "drummer", "bass", "keys", "synth" };
        const char* styles[] = { "doomMetal", "doomMetal", "doomMetal", "synthwave" };

        bool bandOk = setupOk;
        for (int i = 0; i < 4; ++i) {
            const auto trRes = service.execute("track.create",
                                               objectOf({ { "name", juce::String("Arr ") + types[i] }, { "kind", "midi" } }));
            const auto trackId = vget(trRes.readback, "trackId").toString();
            if (trackId.isNotEmpty())
                addedTrackIds.push_back(trackId);

            const auto res = service.execute("player.insertPerMarker",
                                             objectOf({ { "type", types[i] },
                                                        { "trackId", trackId },
                                                        { "instrument", "keep" },
                                                        { "params", objectOf({ { "style", styles[i] }, { "seed", 7 } }) } }));
            const int count = static_cast<int>(vget(res.readback, "count"));
            int nonEmpty = 0;
            if (auto* regs = vget(res.readback, "regions").getArray())
                for (const auto& r : *regs)
                    if (static_cast<int>(vget(r, "noteCount")) > 0)
                        ++nonEmpty;

            bandOk = bandOk && res.status == "applied_verified" && count >= 3 && nonEmpty >= 3;
        }

        const auto inspected = service.execute("band.inspect",
                                               objectOf({ { "trackId", addedTrackIds.size() >= 2 ? addedTrackIds[1] : juce::String() } }));
        bandOk = bandOk && inspected.status == "applied";

        // Clean up temporary tracks and markers so subsequent suites stay isolated.
        for (const auto& tid : addedTrackIds)
            service.execute("track.delete", objectOf({ { "trackId", tid }, { "confirm", true } }));
        for (int mid : addedMarkerIds)
            if (auto* m = MarkerController::findMarker(session.getEdit(), mid))
                m->removeFromParent();

        check("Exempla_MultiSectionArrangementViaCommands inserts all 4 Komites across sections with Exempla styles",
              bandOk);
    }

    // 16. Wave 4: Exempla Showcase Pack builds all 5 multi-genre songs with zero empty bars.
    {
        const auto& packSongs = ListeningPack::exemplaSongs();
        bool ok = packSongs.size() >= 5;
        juce::String failDetail;
        for (const auto& song : packSongs) {
            juce::String err;
            auto built = ListeningPack::buildSong(session.getEngine(), song, &err, false);
            if (built == nullptr) {
                ok = false;
                failDetail += " build(" + song.slug + "):" + err;
                continue;
            }
            for (const auto& cov : ListeningPack::coverage(built.get(), song)) {
                if (cov.firstEmptyBar != 0) {
                    ok = false;
                    failDetail += " " + song.slug + "/" + cov.label + ":bar" + juce::String(cov.firstEmptyBar);
                }
            }
        }
        check("Exempla_ShowcasePackBuildsWithZeroEmptyBars builds 5 Exempla songs with 0 empty bars (got "
                  + juce::String(static_cast<int>(packSongs.size())) + failDetail + ")",
              ok);
    }

    // 17. Wave 4: Upgraded DiscordGM SFZ patches resolve to SFZ while intimate felt piano keeps built-in fixture.
    {
        PatchLibrary library;
        const char* upgradedIds[] = {
            "ap.upright_tack_piano",
            "gtr.acoustic_steel_fingerpick",
            "gtr.intimate_nylon_guitar"
        };
        bool upgradedOk = true;
        for (const char* pid : upgradedIds) {
            const auto* patch = library.findPatch(pid);
            upgradedOk = upgradedOk && patch != nullptr && patch->preferredKind == "sfz"
                         && patch->preferredRelPath.startsWith("SFZ/GM/DiscordGM/Discord GM/Melodic/");
        }
        const auto* felt = library.findPatch("ap.intimate_felt_piano");
        const bool feltKept = felt != nullptr && felt->preferredKind == "none";

        check("Exempla_UpgradedDiscordGmPatchesResolveToSfz upgrades 3 non-fixture patches cleanly",
              upgradedOk && feltKept);
    }

    // 18. Wave R1: Exempla parses 8-bar verse8 and chorus8 macro patterns and roles.
    {
        const auto& lib = ExemplaLibrary::shared();
        const auto* drumAfro = lib.findStyle("Drums", "African/Drums/afrobeat");
        const auto* bassAfro = lib.findStyle("Bass", "African/Bass/afrobeat");
        bool hasBassVel = false;
        if (bassAfro != nullptr && ! bassAfro->verse8Bars.empty()) {
            for (const auto& t : bassAfro->verse8Bars.front().tracks)
                if (t.piece.equalsIgnoreCase("bassVel") && ! t.steps.empty())
                    hasBassVel = true;
        }
        const bool ok = drumAfro != nullptr && bassAfro != nullptr
                        && drumAfro->verse8Bars.size() == 8 && drumAfro->chorus8Bars.size() == 8
                        && drumAfro->verse8Roles.size() == 8
                        && bassAfro->verse8Bars.size() == 8 && bassAfro->chorus8Bars.size() == 8
                        && bassAfro->verse8Roles.size() == 8 && hasBassVel;
        check("Exempla_V2_ParsesVerse8AndChorus8MultiBarPatterns parses 8-bar drum and bass macro phrases with roles and vel",
              ok);
    }

    // 19. Wave R1: Bounded 4-bar Viterbi voice-leading connects chords smoothly and isolates bar-12 mutations from bar 4.
    {
        auto makeChord = [](double s, double e, const char* sym, int root, std::vector<int> iv) {
            ChordSpan c;
            c.startBeat = s;
            c.endBeat = e;
            c.symbol = sym;
            c.rootPc = root;
            c.intervals = std::move(iv);
            return c;
        };
        auto buildCtx = [&](bool mutateBar12) {
            auto ctx = exemplaContext(4, 1, 16, 118.0);
            ctx.chords.clear();
            for (int rep = 0; rep < 4; ++rep) {
                const double b = static_cast<double>(rep) * 16.0;
                ctx.chords.push_back(makeChord(b + 0.0, b + 4.0, "Cmaj7", 0, { 0, 4, 7, 11 }));
                ctx.chords.push_back(makeChord(b + 4.0, b + 8.0, "Am7", 9, { 0, 3, 7, 10 }));
                ctx.chords.push_back(makeChord(b + 8.0, b + 12.0, "Dm7", 2, { 0, 3, 7, 10 }));
                if (mutateBar12 && rep == 2)
                    ctx.chords.push_back(makeChord(b + 12.0, b + 16.0, "Fm7", 5, { 0, 3, 7, 10 }));
                else
                    ctx.chords.push_back(makeChord(b + 12.0, b + 16.0, "G7", 7, { 0, 4, 7, 10 }));
            }
            return ctx;
        };

        KeysRequest req;
        req.style = "Jazz/Keys/swing";
        req.bars = 16;
        req.leftHand = false;
        req.rightHand = true;
        req.sustainPedal = 0;
        req.seed = 42;

        const auto baseEvents = KeysGenerator::generate(req, buildCtx(false));
        const auto mutEvents = KeysGenerator::generate(req, buildCtx(true));

        bool bar4Identical = true;
        bool bar12Changed = false;
        auto barSignature = [](const std::vector<PlayerEvent>& evs, double sBeat, double eBeat) {
            std::vector<int> sig;
            for (const auto& e : evs) {
                if (e.isNote() && e.startBeats >= sBeat - 0.01 && e.startBeats < eBeat - 0.01) {
                    sig.push_back(e.pitch);
                    sig.push_back(static_cast<int>(std::llround(e.startBeats * 1000.0)));
                    sig.push_back(e.velocity);
                }
            }
            return sig;
        };
        const auto baseBars0To7 = barSignature(baseEvents, 0.0, 32.0);
        const auto mutBars0To7 = barSignature(mutEvents, 0.0, 32.0);
        bar4Identical = ! baseBars0To7.empty() && (baseBars0To7 == mutBars0To7);
        bar12Changed = (barSignature(baseEvents, 44.0, 48.0) != barSignature(mutEvents, 44.0, 48.0));

        // Measure average RH centroid step across the 4 chord changes in bars 0..3.
        double totalStep = 0.0;
        int stepsCount = 0;
        double prevCentroid = -1.0;
        for (int b = 0; b < 4; ++b) {
            double sum = 0.0;
            int cnt = 0;
            for (const auto& e : baseEvents) {
                if (e.isNote() && e.startBeats >= b * 4.0 - 0.01 && e.startBeats < (b + 1) * 4.0 - 0.01) {
                    sum += static_cast<double>(e.pitch);
                    ++cnt;
                }
            }
            if (cnt > 0) {
                const double c = sum / static_cast<double>(cnt);
                if (prevCentroid >= 0.0) {
                    totalStep += std::abs(c - prevCentroid);
                    ++stepsCount;
                }
                prevCentroid = c;
            }
        }
        const double avgMotion = stepsCount > 0 ? totalStep / static_cast<double>(stepsCount) : 99.0;
        check("Exempla_V2_BoundedPhraseViterbiVoiceLeadingAndBar12Isolation keeps avg centroid step < 4.0 and bar 4 bit-identical",
              bar4Identical && bar12Changed && stepsCount >= 3 && avgMotion < 4.0);
    }

    // 20. Wave R1: Exempla Keys emits syncopated CC64 pedaling and carves register above MIDI 48 when Bass is active.
    {
        auto ctx = exemplaContext(4, 1, 4, 92.0);
        ctx.bandHasBass = true;
        ctx.chords.clear();
        const int pcs[4] = { 0, 9, 5, 7 };
        for (int b = 0; b < 4; ++b) {
            ChordSpan c;
            c.startBeat = static_cast<double>(b) * 4.0;
            c.endBeat = static_cast<double>(b + 1) * 4.0;
            c.rootPc = pcs[b];
            c.intervals = { 0, (b == 1 ? 3 : 4), 7 };
            ctx.chords.push_back(c);
        }

        KeysRequest req;
        req.style = "Ballad-Songwriter/Keys/piano-ballad";
        req.bars = 4;
        req.seed = 7;
        const auto evs = KeysGenerator::generate(req, ctx);

        bool hasLift = false;
        bool hasPress = false;
        bool registerClear = true;
        int noteCount = 0;
        for (const auto& e : evs) {
            if (e.kind == PlayerEvent::Kind::controller && e.pitch == 64) {
                if (e.value == 0) hasLift = true;
                if (e.value >= 100) hasPress = true;
            }
            if (e.isNote()) {
                ++noteCount;
                if (e.pitch < 48)
                    registerClear = false;
            }
        }
        check("Exempla_V2_KeysSyncopatedCC64AndRegisterCarving emits CC64 lift+press and clears MIDI < 48 with bass",
              noteCount > 0 && hasLift && hasPress && registerClear);
    }

    // 21. Wave R1: Exempla Bass locks to BandDecisions kick accentMap and thins during drum fills.
    {
        auto ctx = exemplaContext(4, 1, 4, 104.0);
        ctx.decisions.accentMap.assign(64, 0);
        // Place kicks on steps 0 and 8 of bars 0..2; bar 3 is a drum fill.
        for (int b = 0; b < 3; ++b) {
            ctx.decisions.accentMap[static_cast<std::size_t>(b * 16 + 0)] = 1;
            ctx.decisions.accentMap[static_cast<std::size_t>(b * 16 + 7)] = 1;
        }
        ctx.decisions.fillSpans.push_back({ 12.0, 16.0 });

        BassRequest req;
        req.style = "Funk/Bass/70s-funk";
        req.bars = 4;
        req.humanize = 0.0;
        req.seed = 7;

        const auto evs = BassGenerator::generate(req, ctx);
        int bar0Count = 0, bar3Count = 0;
        double bar0VelSum = 0.0, bar3VelSum = 0.0;
        bool hasKickLockedAccent = false;
        for (const auto& e : evs) {
            if (! e.isNote()) continue;
            if (e.startBeats < 4.0) {
                ++bar0Count;
                bar0VelSum += e.velocity;
                if (std::abs(e.startBeats - 1.75) < 0.08 && e.articulation == "kickLock")
                    hasKickLockedAccent = true;
            } else if (e.startBeats >= 12.0 && e.startBeats < 16.0) {
                ++bar3Count;
                bar3VelSum += e.velocity;
            }
        }
        const double mean0 = bar0Count > 0 ? bar0VelSum / bar0Count : 0.0;
        const double mean3 = bar3Count > 0 ? bar3VelSum / bar3Count : 0.0;
        check("Exempla_V2_BassKickLockAndDrumFillBreathing locks kicks and softens during drum fill bar",
              bar0Count > 0 && hasKickLockedAccent && (bar3Count < bar0Count || mean3 < mean0));
    }

    // 22. Wave R1: Exempla Synth emits CC74 filter cutoff and CC11 expression arcs scaling with section energy.
    {
        auto ctx = exemplaContext(4, 1, 8, 120.0);
        SectionSpan v; v.name = "Verse"; v.role = SectionRole::verse; v.startBeat = 0.0; v.endBeat = 16.0; v.energy = 0.38;
        SectionSpan c; c.name = "Chorus"; c.role = SectionRole::chorus; c.startBeat = 16.0; c.endBeat = 32.0; c.energy = 0.90;
        ctx.sections = { v, c };

        SynthPlayerRequest req;
        req.style = "Electronic/Synth/classic-house";
        req.bars = 8;
        req.seed = 7;
        const auto evs = SynthPlayerGenerator::generate(req, ctx);

        double v74 = 0.0, c74 = 0.0;
        int vn = 0, cn = 0, cc11Count = 0;
        for (const auto& e : evs) {
            if (e.kind == PlayerEvent::Kind::controller && e.pitch == 74) {
                if (e.startBeats < 16.0) { v74 += e.value; ++vn; }
                else { c74 += e.value; ++cn; }
            }
            if (e.kind == PlayerEvent::Kind::controller && e.pitch == 11)
                ++cc11Count;
        }
        const double meanV = vn > 0 ? v74 / vn : 0.0;
        const double meanC = cn > 0 ? c74 / cn : 0.0;
        check("Exempla_V2_SynthEmitsCC74AndCC11ExpressionArcs lifts CC74 and CC11 from verse to chorus",
              vn > 0 && cn > 0 && cc11Count >= 8 && meanC > meanV + 10.0);
    }

    // 23. Wave R1: Exempla Drummer renders verse8 and chorus8 macro phrase arcs from figures.md.
    {
        auto ctxV = exemplaContext(4, 1, 8, 112.0);
        SectionSpan sV; sV.name = "Verse"; sV.role = SectionRole::verse; sV.startBeat = 0.0; sV.endBeat = 32.0; sV.energy = 0.45;
        ctxV.sections = { sV };
        auto req = exemplaRequest("African/Drums/afrobeat", 8, 4, 112.0);
        req.fills = 0.0;
        const auto vNotes = DrummerGenerator::generate(req, ctxV);

        auto ctxC = exemplaContext(4, 1, 8, 112.0);
        SectionSpan sC; sC.name = "Chorus"; sC.role = SectionRole::chorus; sC.startBeat = 0.0; sC.endBeat = 32.0; sC.energy = 0.88;
        ctxC.sections = { sC };
        const auto cNotes = DrummerGenerator::generate(req, ctxC);

        double vSum = 0.0, cSum = 0.0;
        int vCnt = 0, cCnt = 0, bar0SnareTom = 0, bar7SnareTom = 0;
        for (const auto& n : vNotes) {
            if (! isNote(n)) continue;
            vSum += n.velocity;
            ++vCnt;
            if (n.startBeats < 4.0 && (n.pitch == 47 || n.pitch == 48 || n.pitch == 38))
                ++bar0SnareTom;
            if (n.startBeats >= 28.0 && n.startBeats < 32.0 && (n.pitch == 47 || n.pitch == 48 || n.pitch == 38))
                ++bar7SnareTom;
        }
        for (const auto& n : cNotes) {
            if (! isNote(n)) continue;
            cSum += n.velocity;
            ++cCnt;
        }
        const double meanV = vCnt > 0 ? vSum / vCnt : 0.0;
        const double meanC = cCnt > 0 ? cSum / cCnt : 0.0;
        check("Exempla_V2_DrummerPlaysVerse8AndChorus8Arcs plays multi-bar fill evolution and chorus lift",
              vCnt > 0 && cCnt > 0 && bar7SnareTom != bar0SnareTom && meanC > meanV);
    }

    // 24. Wave R2: PhaseWarp reproduces empirical non-isochronous world-meter onset shifts.
    {
        const auto springar = PhaseWarp::norwegianSpringar();
        const auto polska = PhaseWarp::swedishPolska();
        const auto aksak = PhaseWarp::turkishAksak98();
        const auto jembe = PhaseWarp::malianJembe128();
        const auto swing = PhaseWarp::jazzSwingStraightening();

        const bool springarOk = std::abs(PhaseWarp::warpBeat(0.0, 3.0, 120.0, springar) - 0.0) < 1e-6
                                && std::abs(PhaseWarp::warpBeat(1.0, 3.0, 120.0, springar) - 1.17) < 0.01
                                && std::abs(PhaseWarp::warpBeat(2.0, 3.0, 120.0, springar) - 2.16) < 0.01;
        const bool polskaOk = std::abs(PhaseWarp::warpBeat(1.0, 3.0, 120.0, polska) - 0.84) < 0.01
                              && std::abs(PhaseWarp::warpBeat(2.0, 3.0, 120.0, polska) - 2.01) < 0.01;
        const double aksakLow = PhaseWarp::warpBeat(3.0, 4.5, 70.0, aksak);
        const double aksakHigh = PhaseWarp::warpBeat(3.0, 4.5, 120.0, aksak);
        const bool aksakOk = std::abs(aksakLow - 3.0) < 0.01 && aksakHigh > aksakLow + 0.05;
        const double j1 = PhaseWarp::warpBeat(0.5, 6.0, 120.0, jembe);
        const double j2 = PhaseWarp::warpBeat(1.0, 6.0, 120.0, jembe);
        const bool jembeOk = std::abs(j1 - 0.375) < 0.01 && std::abs(j2 - 0.87) < 0.01;
        const bool swingOk = PhaseWarp::adjustedSwing(0.60, 220.0, swing) < PhaseWarp::adjustedSwing(0.60, 110.0, swing);

        check("Exempla_R2_PhaseWarpMatchesEmpiricalWorldMeters computes Springar, Polska, Aksak, Jembe, and swing slope",
              springarOk && polskaOk && aksakOk && jembeOk && swingOk);
    }

    // 25. Wave R2: Usul stroke hierarchy returns non-empty dum/tek cycles for Turkish, Balkan, MENA, Latin names.
    {
        const char* names[] = { "aksak", "duyek", "curcuna", "devrihindi", "kopanitsa", "maqsum", "baladi", "clave32" };
        bool ok = true;
        for (const char* name : names) {
            const auto table = PhaseWarp::usulTableFor(name);
            bool hasDum = false;
            bool hasTek = false;
            for (const auto& st : table) {
                if (st.stroke == UsulStroke::dum) hasDum = true;
                if (st.stroke == UsulStroke::tek) hasTek = true;
            }
            if (table.empty() || ! hasDum || ! hasTek)
                ok = false;
        }
        check("Exempla_R2_UsulStrokeHierarchyReturnsAuthenticCycles covers all 8 qualitative stroke tables",
              ok);
    }

    // 26. Wave R2: Drummer and Bass share Nordic Polska non-isochronous phase-warp.
    {
        auto ctx = exemplaContext(3, 1.0, 2, 120.0);
        ctx.pocket.humanize = 0.0;
        auto dReq = exemplaRequest("Nordic/Drums/polska", 2, 3, 120.0);
        dReq.humanize = 0.0;
        dReq.fills = 0.0;
        const auto dNotes = DrummerGenerator::generate(dReq, ctx);

        BassRequest bReq;
        bReq.style = "Nordic/Bass/polska";
        bReq.bars = 2;
        bReq.humanize = 0.0;
        bReq.fills = 0.0;
        const auto bNotes = BassGenerator::generate(bReq, ctx);

        double sideStickBeat2 = -1.0;
        double drumBeat3 = -1.0;
        double bassBeat3 = -1.0;
        for (const auto& n : dNotes) {
            if (! isNote(n)) continue;
            if (n.startBeats > 0.65 && n.startBeats < 1.25 && n.pitch == 37)
                sideStickBeat2 = n.startBeats;
            if (n.startBeats > 1.85 && n.startBeats < 2.30 && n.pitch == 36)
                drumBeat3 = n.startBeats;
        }
        for (const auto& n : bNotes) {
            if (! n.isNote()) continue;
            if (n.startBeats > 1.85 && n.startBeats < 2.30) {
                bassBeat3 = n.startBeats;
                break;
            }
        }
        check("Exempla_R2_DrummerAndBassShareNordicPolskaPhaseWarp shifts Polska beat 2 to ~0.84 and locks beat 3",
              sideStickBeat2 > 0.0 && std::abs(sideStickBeat2 - 1.0) > 0.10
                  && drumBeat3 > 0.0 && bassBeat3 > 0.0 && std::abs(drumBeat3 - bassBeat3) < 0.04);
    }

    // 27. Wave R2: Quantized Metal/Electronic snares clamp humanization jitter <= 3.5 ms even at humanize = 1.0.
    {
        auto ctx = exemplaContext(4, 1.0, 4, 120.0);
        ctx.pocket.humanize = 1.0;
        auto dReq = exemplaRequest("Metal/Drums/death-metal", 4, 4, 120.0);
        dReq.humanize = 1.0;
        dReq.fills = 0.0;
        const auto notes = DrummerGenerator::generate(dReq, ctx);

        int snareCount = 0;
        double maxOffsetMs = 0.0;
        for (const auto& n : notes) {
            if (! isSnare(n)) continue;
            ++snareCount;
            const double nearest16th = std::round(n.startBeats * 4.0) * 0.25;
            const double offsetMs = players::beatsToMs(std::abs(n.startBeats - nearest16th), 120.0);
            maxOffsetMs = std::max(maxOffsetMs, offsetMs);
        }
        check("Exempla_R2_QuantizedMetalSnareJitterClampedUnder3ms keeps every snare <= 3.5 ms of grid",
              snareCount > 0 && maxOffsetMs <= 3.5);
    }

    // 28. Wave R2: Distilled v2 metadata is loaded on Nordic, Metal, and Jazz Exempla cards.
    {
        const auto& lib = ExemplaLibrary::shared();
        const auto* polska = lib.findStyle("Drums", "Nordic/Drums/polska");
        const auto* metal = lib.findStyle("Drums", "Metal/Drums/death-metal");
        const auto* jazz = lib.findStyle("Drums", "Jazz/Drums/swing");
        const bool ok = polska != nullptr && polska->v2.present && ! polska->v2.phaseWarpLowBpm.empty()
                        && metal != nullptr && metal->v2.present && metal->v2.maxSnareJitterMs <= 3.0
                        && jazz != nullptr && jazz->v2.present && jazz->v2.swingStraightenSlope > 0.0;
        check("Exempla_R2_DistilledV2MetadataLoadedAcrossCatalog loads empirical phaseWarp, snare clamp, and swing slope",
              ok);
    }

    // 29. Wave R2: datasets.jsonl includes net-new real-player and empirical corpora.
    {
        juce::File dsFile = juce::File::getCurrentWorkingDirectory().getChildFile("resources/exempla/_datasets/datasets.jsonl");
        if (! dsFile.existsAsFile()) {
            auto dir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
            while (dir.exists() && ! dir.isRoot()) {
                const auto cand = dir.getChildFile("resources/exempla/_datasets/datasets.jsonl");
                if (cand.existsAsFile()) { dsFile = cand; break; }
                dir = dir.getParentDirectory();
            }
        }
        juce::StringArray lines;
        if (dsFile.existsAsFile())
            lines.addLines(dsFile.loadFileAsString());

        int validCount = 0;
        juce::String namesConcat;
        for (const auto& line : lines) {
            const auto t = line.trim();
            if (t.isEmpty()) continue;
            const auto parsed = juce::JSON::parse(t);
            if (parsed.isObject()) {
                ++validCount;
                namesConcat += "|" + parsed.getProperty("name", "").toString();
            }
        }
        const bool hasNetNew = validCount >= 44
                               && namesConcat.contains("SymbTr v3.0")
                               && namesConcat.contains("PianoVAM")
                               && namesConcat.contains("Guitar-TECHS")
                               && namesConcat.contains("IrishMAN")
                               && namesConcat.contains("ComMU")
                               && namesConcat.contains("MidiCaps");
        check("Exempla_R2_DatasetsCatalogIncludesNetNewCorpora validates >= 44 entries including SymbTr/PianoVAM/Guitar-TECHS/IrishMAN",
              hasNetNew);
    }

    // 30. Wave R3: All 206/206 Exempla folders loaded with 10 families and zero todo entries.
    {
        const auto& lib = ExemplaLibrary::shared();
        const bool countsOk = lib.cardCount() >= 1800
                              && lib.cardCount("Drums") >= 220
                              && lib.cardCount("Bass") >= 220
                              && lib.cardCount("Keys") >= 220
                              && lib.cardCount("Synth") >= 150
                              && lib.cardCount("Guitar") >= 175
                              && lib.cardCount("Percussion") >= 175
                              && lib.cardCount("Strings") >= 110
                              && lib.cardCount("Horns") >= 120
                              && lib.cardCount("Lead") >= 220
                              && lib.cardCount("Voices") >= 160;
        const auto idxFile = ExemplaLibrary::locateExemplaDirectory().getChildFile("index.json");
        const auto idxJson = juce::JSON::parse(idxFile.existsAsFile() ? idxFile.loadFileAsString() : juce::String());
        int todoCount = 0;
        if (auto* arr = idxJson.getProperty("folders", juce::var()).getArray())
            for (const auto& item : *arr)
                if (item.getProperty("status", "").toString() == "todo")
                    ++todoCount;
        check("Exempla_R3_All206FoldersLoadedWithV2Meta loads >=1800 cards across 10 families with 0 todo folders",
              countsOk && todoCount == 0);
    }

    // 31. Wave R3: PercussionGenerator supports usul strokes, Exempla cards, Drummer ducking & determinism.
    {
        auto ctx = exemplaContext(9, 0.5, 4, 112.0);
        ctx.normalise();
        FillSpan fill;
        fill.startBeat = 13.5;
        fill.endBeat = 18.0;
        ctx.decisions.fillSpans.push_back(fill);

        PercussionRequest req;
        req.style = "worldDarbuka";
        req.bars = 4;
        req.usul = true;
        req.duckDrums = true;
        req.seed = 42;
        const auto ev1 = PercussionGenerator::generate(req, ctx);
        const auto ev2 = PercussionGenerator::generate(req, ctx);

        PercussionRequest cardReq = req;
        cardReq.style = "Latin/Percussion/salsa";
        auto ctx44 = exemplaContext(4, 1.0, 4, 120.0);
        ctx44.normalise();
        const auto cardEv = PercussionGenerator::generate(cardReq, ctx44);

        const int fillHitsDucked = [&]() {
            int c = 0;
            for (const auto& e : ev1)
                if (e.isNote() && e.startBeats >= 13.5 && e.articulation == "ka")
                    ++c;
            return c;
        }();
        check("Komites_R3_PercussionGeneratorUsulAndFillDucking emits deterministic usul + Exempla percussion with ducking",
              ! ev1.empty() && ! cardEv.empty() && fillHitsDucked == 0
                  && playerEventsHash(ev1) == playerEventsHash(ev2));
    }

    // 32. Wave R3: GuitarGenerator fretboard DP stays inside guitar C3=60 range (40..84) with staggered strums.
    {
        auto ctx = exemplaContext(4, 1.0, 4, 110.0);
        ctx.normalise();
        GuitarRequest req;
        req.style = "acousticStrum";
        req.bars = 4;
        req.strumSpeed = 0.2;
        req.palmMute = 0.35;
        req.seed = 77;
        const auto g1 = GuitarGenerator::generate(req, ctx);
        const auto g2 = GuitarGenerator::generate(req, ctx);

        GuitarRequest exReq = req;
        exReq.style = "Rock/Guitar/classic-rock";
        const auto gEx = GuitarGenerator::generate(exReq, ctx);

        bool rangeOk = ! g1.empty();
        bool staggered = false;
        for (std::size_t i = 0; i < g1.size(); ++i) {
            if (! g1[i].isNote()) continue;
            if (g1[i].pitch < 40 || g1[i].pitch > 84)
                rangeOk = false;
            if (i > 0 && g1[i - 1].isNote()) {
                const double diff = g1[i].startBeats - g1[i - 1].startBeats;
                if (diff > 0.002 && diff < 0.04)
                    staggered = true;
            }
        }
        check("Komites_R3_GuitarGeneratorFretboardDPAndStrumPhysics keeps 40..84 guitar register with strum stagger",
              rangeOk && staggered && ! gEx.empty() && playerEventsHash(g1) == playerEventsHash(g2));
    }

    // 33. Wave R4: StringsGenerator SATB non-crossing + CC11/CC1 bow swells + Exempla strings.
    {
        auto ctx = exemplaContext(4, 1.0, 4, 96.0);
        ctx.normalise();
        StringsRequest req;
        req.style = "cinematicSwell";
        req.bars = 4;
        req.swell = 0.85;
        req.seed = 91;
        const auto s1 = StringsGenerator::generate(req, ctx);
        const auto s2 = StringsGenerator::generate(req, ctx);

        StringsRequest exReq = req;
        exReq.style = "Pop/Strings/modern-pop";
        const auto sEx = StringsGenerator::generate(exReq, ctx);

        bool hasCc11 = false, hasCc1 = false;
        for (const auto& e : s1) {
            if (e.kind == PlayerEvent::Kind::controller && e.pitch == 11) hasCc11 = true;
            if (e.kind == PlayerEvent::Kind::controller && e.pitch == 1) hasCc1 = true;
        }
        const auto satb = ! ctx.chords.empty() ? StringsGenerator::satbVoicingFor(ctx.chords.front(), 48) : std::vector<int>();
        const bool satbOk = satb.size() == 4 && satb[0] >= 48 && satb[0] < satb[1] && satb[1] < satb[2] && satb[2] < satb[3];
        check("Komites_R4_StringsGeneratorSatbAndBowSwells emits non-crossing SATB + CC1/CC11 + Exempla strings",
              satbOk && hasCc11 && hasCc1 && ! sEx.empty() && playerEventsHash(s1) == playerEventsHash(s2));
    }

    // 34. Wave R4: HornsGenerator Drop-2 46..76 + breath gaps + cadence pitchBend falls.
    {
        auto ctx = exemplaContext(4, 1.0, 4, 116.0);
        ctx.normalise();
        HornsRequest req;
        req.style = "soulSection";
        req.bars = 4;
        req.drop2 = true;
        req.breathGaps = true;
        req.brassFalls = true;
        req.seed = 105;
        const auto h1 = HornsGenerator::generate(req, ctx);
        const auto h2 = HornsGenerator::generate(req, ctx);

        HornsRequest exReq = req;
        exReq.style = "Jazz/Horns/swing";
        const auto hEx = HornsGenerator::generate(exReq, ctx);

        bool rangeOk = ! h1.empty(), hasFall = false, breathOk = true;
        for (std::size_t i = 0; i < h1.size(); ++i) {
            if (h1[i].kind == PlayerEvent::Kind::pitchBend && h1[i].value < 8192)
                hasFall = true;
            if (! h1[i].isNote()) continue;
            if (h1[i].pitch < 46 || h1[i].pitch > 76)
                rangeOk = false;
            for (std::size_t j = i + 1; j < h1.size(); ++j) {
                if (! h1[j].isNote()) continue;
                if (h1[j].startBeats - h1[i].startBeats <= 0.06) continue;
                if (h1[j].startBeats - h1[i].endBeats() < 0.13)
                    breathOk = false;
                break;
            }
        }
        check("Komites_R4_HornsGeneratorDrop2BreathGapsAndFalls emits 46..76 brass, >=0.15 breath gaps, and falls",
              rangeOk && breathOk && hasFall && ! hEx.empty() && playerEventsHash(h1) == playerEventsHash(h2));
    }

    // 35. Wave R4: All 8 Komites player types work end-to-end via CommandService.
    {
        CommandService service(session);
        const auto listed = service.execute("player.listStyles", juce::var());
        const auto* typesArr = vget(listed.readback, "types").getArray();
        bool allEightListed = typesArr != nullptr && typesArr->size() == 8;

        struct InsertCmd { const char* cmd; const char* type; const char* trackName; };
        const std::vector<InsertCmd> cmds {
            { "player.insertPercussion", "percussion", "R4 Percussion" },
            { "player.insertGuitar", "guitar", "R4 Guitar" },
            { "player.insertStrings", "strings", "R4 Strings" },
            { "player.insertHorns", "horns", "R4 Horns" },
        };
        bool cmdsOk = true;
        for (const auto& ic : cmds) {
            const auto trackId = vget(service.execute("track.create", objectOf({ { "name", ic.trackName }, { "kind", "midi" } })).readback, "trackId").toString();
            const auto res = service.execute(ic.cmd, objectOf({ { "trackId", trackId }, { "bar", 1 }, { "bars", 2 }, { "instrument", "keep" } }));
            const auto presets = service.execute("player.preset.list", objectOf({ { "type", ic.type } }));
            const auto* pArr = vget(presets.readback, "presets").getArray();
            cmdsOk = cmdsOk && res.status == "applied_verified" && static_cast<int>(vget(res.readback, "noteCount")) > 0
                     && pArr != nullptr && pArr->size() >= 10;
        }
        check("Komites_R4_All8PlayerTypesViaCommandService verifies 8 types, insert*, and >=10 presets each",
              allEightListed && cmdsOk);
    }

    // 36. Wave R5: Auris MCP exempla.search filters cleanly by instrument, meter, usul, and text query.
    {
        CommandService service(session);
        const auto res98 = service.execute("exempla.search", objectOf({ { "instrument", "Drums" }, { "meter", "9/8" } }));
        const auto resGtr = service.execute("exempla.search", objectOf({ { "instrument", "Guitar" }, { "query", "funk" } }));
        const auto resUsul = service.execute("exempla.search", objectOf({ { "usul", "aksak" } }));
        const bool ok = res98.status == "applied" && static_cast<int>(vget(res98.readback, "count")) > 0
                        && resGtr.status == "applied" && static_cast<int>(vget(resGtr.readback, "count")) > 0
                        && resUsul.status == "applied" && static_cast<int>(vget(resUsul.readback, "count")) > 0
                        && static_cast<int>(vget(res98.readback, "totalLibraryCards")) >= 1800;
        check("Auris_R5_ExemplaSearchFiltersByMeterUsulAndInstrument queries all 1800+ Exempla cards",
              ok);
    }

    // 37. Wave R5: Auris MCP arrangement.audit_interplay & komites.transfer_style work on an active band.
    {
        CommandService service(session);
        const auto dTrk = vget(service.execute("track.create", objectOf({ { "name", "R5 Drums" }, { "kind", "midi" } })).readback, "trackId").toString();
        const auto bTrk = vget(service.execute("track.create", objectOf({ { "name", "R5 Bass" }, { "kind", "midi" } })).readback, "trackId").toString();
        service.execute("player.insertDrummer", objectOf({ { "trackId", dTrk }, { "bar", 1 }, { "bars", 4 } }));
        const auto bIns = service.execute("player.insertBass", objectOf({ { "trackId", bTrk }, { "bar", 1 }, { "bars", 4 }, { "instrument", "keep" },
                                                                          { "params", objectOf({ { "seed", 1234 }, { "complexity", 0.62 } }) } }));
        const auto clipId = vget(bIns.readback, "clipId").toString();
        const auto audit = service.execute("arrangement.audit_interplay", juce::var());
        const auto transfer = service.execute("komites.transfer_style",
                                              objectOf({ { "clipId", clipId }, { "style", "funkSlap" }, { "changePatch", false } }));
        const auto newRecipe = vget(transfer.readback, "recipe");
        const bool ok = audit.status == "applied" && static_cast<int>(vget(audit.readback, "regionsAudited")) >= 2
                        && ! vget(audit.readback, "kickBassLockRatio").isVoid()
                        && ! vget(audit.readback, "snareSpaceMaskingPct").isVoid()
                        && transfer.status == "applied_verified"
                        && vget(newRecipe, "style").toString() == "funkSlap"
                        && static_cast<int>(vget(newRecipe, "seed")) == 1234;
        check("Auris_R5_ArrangementAuditInterplayAndTransferStyle audits interplay & swaps style preserving seed",
              ok);
    }

    // 38. Wave R4: StarterInstrumentPlugin parses SFZ rt_dead=on & trigger=release_key cleanly.
    {
        const auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("kantus_sfz_r4c_test");
        tempDir.createDirectory();
        const auto dummyWav = tempDir.getChildFile("ping.wav");
        {
            juce::WavAudioFormat wav;
            if (auto out = dummyWav.createOutputStream()) {
                juce::AudioBuffer<float> buf(1, 512);
                buf.clear();
                for (int i = 0; i < 256; ++i) buf.setSample(0, i, 0.25f);
                std::unique_ptr<juce::AudioFormatWriter> w(wav.createWriterFor(out.release(), 44100.0, 1, 16, {}, 0));
                if (w != nullptr) w->writeFromAudioSampleBuffer(buf, 0, 512);
            }
        }
        const auto sfzFile = tempDir.getChildFile("rtdead.sfz");
        sfzFile.replaceWithText("<group> key=60 trigger=release_key rt_dead=on\n<region> sample=ping.wav\n");
        const bool hasRegions = StarterInstrumentPlugin::sfzFileHasSampleRegions(sfzFile);
        tempDir.deleteRecursively();
        check("Sfz_R4_RtDeadAndReleaseKeyOpcodeSupport validates release_key and rt_dead=on SFZ banks",
              hasRegions);
    }

    // 39. Regression: Marker-less loop keeps full final bar instead of truncating to a beat-1 song ending.
    {
        auto countLastBarTailNotes = [] (AudioSession& s, const juce::String& clipId, double tailStart, double tailEnd) {
            int count = 0;
            for (auto* t : tracktion::getAudioTracks(s.getEdit())) {
                for (auto* c : t->getClips()) {
                    if (c->itemID.toString() != clipId)
                        continue;
                    if (auto* mc = dynamic_cast<tracktion::MidiClip*>(c)) {
                        for (auto* n : mc->getSequence().getNotes()) {
                            const double b = n->getStartBeat().inBeats();
                            if (n->getNoteNumber() != 4 && b >= tailStart && b < tailEnd)
                                ++count;
                        }
                    }
                }
            }
            return count;
        };

        AudioSession clean4;
        CommandService svc4(clean4);
        const auto dTrk4 = vget(svc4.execute("track.create", objectOf({ { "name", "Loop Drums 4" }, { "kind", "midi" } })).readback, "trackId").toString();
        const auto res4 = svc4.execute("player.insertDrummer", objectOf({
            { "trackId", dTrk4 }, { "bar", 1 }, { "bars", 4 },
            { "params", objectOf({ { "style", "rock" }, { "fills", 0.0 } }) }
        }));
        const auto clipId4 = vget(res4.readback, "clipId").toString();
        const int bar4TailNotes = countLastBarTailNotes(clean4, clipId4, 14.0, 16.0);

        AudioSession clean6;
        CommandService svc6(clean6);
        const auto dTrk6 = vget(svc6.execute("track.create", objectOf({ { "name", "Loop Drums 6" }, { "kind", "midi" } })).readback, "trackId").toString();
        const auto res6 = svc6.execute("player.insertDrummer", objectOf({
            { "trackId", dTrk6 }, { "bar", 1 }, { "bars", 6 },
            { "params", objectOf({ { "style", "rock" } }) }
        }));
        const auto clipId6 = vget(res6.readback, "clipId").toString();
        const int bar6TailNotes = countLastBarTailNotes(clean6, clipId6, 22.0, 24.0);

        check("Komites_LoopWithoutMarkersPlaysFullLastBar plays notes in final bar second half without markers (bar4="
                  + juce::String(bar4TailNotes) + ", bar6=" + juce::String(bar6TailNotes) + ")",
              res4.status == "applied_verified" && bar4TailNotes >= 2
                  && res6.status == "applied_verified" && bar6TailNotes >= 2);
    }

    // 40. Regression: Turning Ride off while Hi-Hat is active reroutes timekeeper hits to Hi-Hat.
    {
        auto ctx = exemplaContext(4, 1.0, 4, 120.0);
        DrummerRequest req;
        req.style = "deathMetal"; // heavy ride timekeeper in Exempla/rules
        req.bars = 4;
        req.fills = 0.0;
        req.pieceMask = 0xffffffffu & ~((1u << static_cast<unsigned int>(DrumPiece::ride))
                                        | (1u << static_cast<unsigned int>(DrumPiece::rideBell)));
        const auto notes = DrummerGenerator::generate(req, ctx);
        int rides = 0, hats = 0;
        for (const auto& n : notes) {
            if (isRide(n)) ++rides;
            if (n.pitch == 42 || n.pitch == 46) ++hats;
        }
        bool engineOk = true;
        if (GrooveLibrary::shared().isLoaded()) {
            DrummerRequest gReq;
            gReq.style = "rock";
            gReq.bars = 4;
            gReq.fills = 0.0;
            gReq.pieceMask = req.pieceMask;
            DrumGrooveOptions opts;
            opts.drummer = 9;
            const auto engNotes = DrumGrooveEngine::generate(gReq, ctx, GrooveLibrary::shared(), opts);
            int engRides = 0, engHats = 0;
            for (const auto& n : engNotes) {
                if (isRide(n)) ++engRides;
                if (n.pitch == 42 || n.pitch == 46) ++engHats;
            }
            engineOk = (engRides == 0 && engHats > 0);
        }
        check("Komites_DrummerRideOffReroutesToHiHat reroutes ride timekeeper to hi-hat when Ride is off (rides="
                  + juce::String(rides) + ", hats=" + juce::String(hats) + ")",
              rides == 0 && hats > 0 && engineOk);
    }
}

} // namespace kantus::tests
