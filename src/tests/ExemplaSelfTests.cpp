#include "tests/ExemplaSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/BandContext.h"
#include "engine/CommandService.h"
#include "engine/DrummerGenerator.h"
#include "engine/ExemplaLibrary.h"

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
    // 1. Exempla library loads all 227 drum cards and omits Turkish content (W0-9).
    {
        const auto& lib = ExemplaLibrary::shared();
        const int drumCards = lib.cardCount("Drums");
        const bool noTurkish = lib.findDrumStyle("turkishpop") == nullptr
                              && lib.findDrumStyle("turkish") == nullptr;

        check("Exempla_LoadsAllDrumsCardsAndBlocks loaded with >= 220 drum cards (got "
                  + juce::String(drumCards) + ")",
              lib.isLoaded() && drumCards >= 220 && noTurkish);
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

    // 6. player.listStyles exposes headline styles and Exempla catalog, omitting Turkish.
    {
        CommandService service(session);
        const auto listed = service.execute("player.listStyles", juce::var());
        const auto types = vget(listed.readback, "types").getArray();

        bool hasHeadlines = false;
        bool hasCatalog = false;
        bool noTurkish = true;

        if (types != nullptr) {
            for (const auto& entry : *types) {
                if (vget(entry, "type").toString() != "drummer")
                    continue;
                juce::StringArray ids;
                if (auto* styles = vget(entry, "styles").getArray()) {
                    for (const auto& s : *styles) {
                        const auto id = vget(s, "id").toString();
                        ids.add(id);
                        if (id.containsIgnoreCase("turkish"))
                            noTurkish = false;
                    }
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
              hasHeadlines && hasCatalog && noTurkish);
    }
}

} // namespace kantus::tests
