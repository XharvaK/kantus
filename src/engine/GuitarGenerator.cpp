#include "engine/GuitarGenerator.h"

#include "engine/ExemplaLibrary.h"
#include "engine/PhaseWarp.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace kantus {

namespace {

constexpr std::array<int, 6> kStandardTuning { 40, 45, 50, 55, 59, 64 }; // E1-A1-D2-G2-B2-E3 (C3=60)

struct GuitarStyleSpec
{
    const char* id;
    const char* name;
    const char* description;
    int gmProgram;
    double defaultPalmMute;
    bool fingerstyle;
    bool powerChord;
    const char* cell; // 16-step pattern: D down, U up, X chuck, M mute, A finger-arp, . rest, ~ hold
};

const std::array<GuitarStyleSpec, 8>& builtinGuitarStyles()
{
    static const std::array<GuitarStyleSpec, 8> table {{
        { "acousticStrum", "Acoustic Strum",
          "Classic campfire and studio steel-string down/up strum with backbeat chucks.",
          25, 0.15, false, false, "D...D.U..UD.U.D." },
        { "fingerpick", "Acoustic Fingerpick",
          "Travis-style thumb-and-finger arpeggio across chord strings.",
          25, 0.05, true, false, "A.A.A.A.A.A.A.A." },
        { "cleanFunk", "Clean Funk Chank",
          "Crisp 16th percussive strat chords with dead-string chucks and upbeat snaps.",
          27, 0.30, false, false, "D.X.U.X.D.X.U.UD" },
        { "jazzArchtop", "Jazz Archtop Comping",
          "Warm Freddie Green four-feel and syncopated Drop-3 shell comping.",
          26, 0.25, false, false, "D...D...D..UD..." },
        { "rockPower", "Rock Power Chords",
          "Driving 8th-note open-fifth rhythm chords with tight palm-muted pushes.",
          29, 0.55, false, true, "D.M.D.M.D.M.D.U." },
        { "metalPalmMute", "Metal Palm-Mute Chug",
          "Tight 16th-note palm-muted fifths with accented open chord punches.",
          30, 0.88, false, true, "D.MMM.D.MMM.D.MM" },
        { "nylonBossa", "Nylon Bossa Finger",
          "Syncopated plucked nylon-string samba/bossa bass + upper triad pinch.",
          24, 0.05, true, false, "A..A..A.A..A.A.." },
        { "indieArp", "Indie Clean Arpeggio",
          "Chiming clean arpeggiated picking locked to the 8th/16th pulse.",
          25, 0.10, true, false, "A.A.A.A.A.A.A.A." }
    }};
    return table;
}

bool isBuiltinStyle(const juce::String& id)
{
    for (const auto& s : builtinGuitarStyles())
        if (id == s.id)
            return true;
    return false;
}

const GuitarStyleSpec& styleSpecFor(const juce::String& id)
{
    for (const auto& s : builtinGuitarStyles())
        if (id == s.id)
            return s;
    return builtinGuitarStyles().front();
}

bool isChordTonePc(int pc, const ChordSpan& chord) noexcept
{
    const int nPc = ((pc % 12) + 12) % 12;
    for (int iv : chord.intervals)
        if (((chord.rootPc + iv) % 12 + 12) % 12 == nPc)
            return true;
    return false;
}

struct GuitarFretShape
{
    std::vector<int> pitches; // sorted ascending, 1 per string max
    double meanFret = 0.0;
    int openCount = 0;
};

std::vector<GuitarFretShape> buildGuitarCandidates(const ChordSpan& chord,
                                                   int capo,
                                                   bool powerChordOnly)
{
    const int rootPc = ((chord.rootPc % 12) + 12) % 12;
    const int fifthPc = (rootPc + chord.fifth()) % 12;
    std::vector<GuitarFretShape> out;

    if (powerChordOnly) {
        // Low-string 5th power shapes (roots on strings 0 or 1, E or A).
        for (int baseStr = 0; baseStr <= 1; ++baseStr) {
            const int open0 = kStandardTuning[static_cast<std::size_t>(baseStr)] + capo;
            const int fret = ((rootPc - (open0 % 12)) + 12) % 12;
            for (int fBase : { fret, fret <= 3 ? fret + 12 : fret }) {
                if (fBase > 14) continue;
                const int p0 = open0 + fBase;
                const int p1 = kStandardTuning[static_cast<std::size_t>(baseStr + 1)] + capo + fBase + 2;
                const int p2 = kStandardTuning[static_cast<std::size_t>(baseStr + 2)] + capo + fBase + 2;
                out.push_back({ { p0, p1, p2 }, static_cast<double>(fBase), fBase == 0 ? 1 : 0 });
            }
        }
        if (! out.empty())
            return out;
    }

    // Search playable box positions (anchorFret 0..11, 5-fret span, max 1 note per string).
    for (int anchorFret = 0; anchorFret <= 10; anchorFret += 2) {
        GuitarFretShape shape;
        double fretSum = 0.0;
        int frettedCount = 0;
        bool hasRoot = false;
        bool hasThird = false;

        for (int s = 0; s < 6; ++s) {
            const int openMidi = kStandardTuning[static_cast<std::size_t>(s)] + capo;
            int chosenFret = -1;

            // Check open string first on low anchor positions.
            if (anchorFret <= 3 && isChordTonePc(openMidi, chord)) {
                chosenFret = 0;
            } else {
                const int minF = juce::jmax(1, anchorFret);
                const int maxF = juce::jmin(15, anchorFret + 4);
                for (int f = minF; f <= maxF; ++f) {
                    const int p = openMidi + f;
                    if (! isChordTonePc(p, chord))
                        continue;
                    if (s == 0 && ((p % 12) != chord.anchorPc()))
                        continue;
                    chosenFret = f;
                    break;
                }
            }

            if (chosenFret < 0)
                continue;

            const int pitch = openMidi + chosenFret;
            shape.pitches.push_back(pitch);
            if ((pitch % 12) == rootPc) hasRoot = true;
            if ((pitch % 12) == ((rootPc + chord.third()) % 12)) hasThird = true;
            if (chosenFret == 0) {
                ++shape.openCount;
            } else {
                fretSum += static_cast<double>(chosenFret);
                ++frettedCount;
            }
        }

        if (shape.pitches.size() >= 3 && (hasRoot || hasThird)) {
            shape.meanFret = frettedCount > 0 ? fretSum / static_cast<double>(frettedCount) : 0.0;
            out.push_back(std::move(shape));
        }
    }

    // Guarantee a playable 4-string upper Drop shape if box search missed an exotic chord.
    if (out.empty()) {
        std::vector<int> fallback;
        int prev = kStandardTuning[1] + capo;
        for (int iv : chord.intervals) {
            int p = prev - (prev % 12) + ((chord.rootPc + iv) % 12);
            while (p < kStandardTuning[0] + capo || p <= prev)
                p += 12;
            if (p <= 84) {
                fallback.push_back(p);
                prev = p;
            }
            if (fallback.size() >= 4)
                break;
        }
        if (fallback.size() < 2) {
            const int r = kStandardTuning[0] + capo + ((rootPc - ((kStandardTuning[0] + capo) % 12) + 12) % 12);
            fallback = { r, r + (fifthPc == 6 ? 6 : 7), r + 12 };
        }
        out.push_back({ std::move(fallback), 3.0, 0 });
    }

    return out;
}

struct PhraseGuitarChord
{
    double startBeat = 0.0;
    double endBeat = 4.0;
    GuitarFretShape shape;
};

std::vector<PhraseGuitarChord> solveGuitarPhraseVoicings(const BandContext& context,
                                                         double wStart,
                                                         double wEnd,
                                                         int capo,
                                                         bool powerChordOnly)
{
    struct HStep { double s; double e; const ChordSpan* chord; };
    std::vector<HStep> steps;
    for (const auto& c : context.chords) {
        if (c.noChord || c.endBeat <= wStart + 1.0e-5 || c.startBeat >= wEnd - 1.0e-5)
            continue;
        const double cs = juce::jmax(wStart, c.startBeat);
        const double ce = juce::jmin(wEnd, c.endBeat);
        if (! steps.empty() && steps.back().chord->rootPc == c.rootPc
            && steps.back().chord->intervals == c.intervals
            && std::abs(steps.back().e - cs) < 0.05) {
            steps.back().e = ce;
            continue;
        }
        steps.push_back({ cs, ce, &c });
    }
    if (steps.empty())
        return {};

    std::vector<std::vector<GuitarFretShape>> candPerStep(steps.size());
    for (std::size_t t = 0; t < steps.size(); ++t)
        candPerStep[t] = buildGuitarCandidates(*steps[t].chord, capo, powerChordOnly);

    std::vector<std::vector<double>> dpCost(steps.size());
    std::vector<std::vector<int>> dpPrev(steps.size());
    dpCost[0].resize(candPerStep[0].size());
    dpPrev[0].assign(candPerStep[0].size(), -1);
    for (std::size_t j = 0; j < candPerStep[0].size(); ++j) {
        const auto& s = candPerStep[0][j];
        dpCost[0][j] = std::abs(s.meanFret - 3.0) - static_cast<double>(s.openCount) * 0.8;
    }

    for (std::size_t t = 1; t < steps.size(); ++t) {
        dpCost[t].assign(candPerStep[t].size(), 1.0e9);
        dpPrev[t].assign(candPerStep[t].size(), 0);
        for (std::size_t j = 0; j < candPerStep[t].size(); ++j) {
            for (std::size_t i = 0; i < candPerStep[t - 1].size(); ++i) {
                const auto& a = candPerStep[t - 1][i];
                const auto& b = candPerStep[t][j];
                double cost = std::abs(b.meanFret - a.meanFret) * 2.0 - static_cast<double>(b.openCount) * 0.6;
                const std::size_t shared = std::min(a.pitches.size(), b.pitches.size());
                for (std::size_t k = 0; k < shared; ++k)
                    cost += std::abs(b.pitches[k] - a.pitches[k]) * 0.25;
                const double total = dpCost[t - 1][i] + cost;
                if (total < dpCost[t][j] - 1.0e-9) {
                    dpCost[t][j] = total;
                    dpPrev[t][j] = static_cast<int>(i);
                }
            }
        }
    }

    int bestIdx = 0;
    double bestVal = 1.0e12;
    for (std::size_t j = 0; j < dpCost.back().size(); ++j) {
        if (dpCost.back()[j] < bestVal) {
            bestVal = dpCost.back()[j];
            bestIdx = static_cast<int>(j);
        }
    }

    std::vector<PhraseGuitarChord> solved(steps.size());
    for (int t = static_cast<int>(steps.size()) - 1; t >= 0; --t) {
        solved[static_cast<std::size_t>(t)] = {
            steps[static_cast<std::size_t>(t)].s,
            steps[static_cast<std::size_t>(t)].e,
            candPerStep[static_cast<std::size_t>(t)][static_cast<std::size_t>(bestIdx)]
        };
        bestIdx = dpPrev[static_cast<std::size_t>(t)][static_cast<std::size_t>(bestIdx)];
    }
    return solved;
}

const GuitarFretShape* lookupGuitarShape(const std::vector<PhraseGuitarChord>& solved, double beat) noexcept
{
    for (const auto& sc : solved)
        if (beat >= sc.startBeat - 0.02 && beat < sc.endBeat - 0.01)
            return &sc.shape;
    return nullptr;
}

bool isBarInFill(const BandContext& context, double barStart, double barLength) noexcept
{
    const double barEnd = barStart + barLength;
    for (const auto& span : context.decisions.fillSpans)
        if (span.endBeat > barStart + 0.05 && span.startBeat < barEnd - 0.05)
            return true;
    return false;
}

void emitStrummedChord(std::vector<PlayerEvent>& outEvents,
                       const std::vector<int>& pitches,
                       double startBeat,
                       double noteLen,
                       int baseVel,
                       bool upstroke,
                       double strumTotalMs,
                       bool palmMute,
                       double bpm,
                       int channel,
                       double regionLength)
{
    if (pitches.empty())
        return;

    const int n = static_cast<int>(pitches.size());
    const double perStringBeats = (n > 1)
                                      ? players::msToBeats(strumTotalMs / static_cast<double>(n - 1), bpm)
                                      : 0.0;
    const double actualLen = palmMute ? juce::jlimit(0.05, 0.25, noteLen * 0.45) : noteLen;
    const juce::String art = palmMute ? "palmMute" : (upstroke ? "upstroke" : "downstroke");

    for (int i = 0; i < n; ++i) {
        const int pitchIdx = upstroke ? (n - 1 - i) : i;
        const double onset = startBeat + static_cast<double>(i) * perStringBeats;
        if (onset >= regionLength - 0.01)
            continue;

        int v = baseVel - i * 2 + (upstroke ? -6 : 0);
        if (palmMute)
            v -= 6;

        PlayerEvent ev;
        ev.kind = PlayerEvent::Kind::note;
        ev.pitch = pitches[static_cast<std::size_t>(pitchIdx)];
        ev.startBeats = onset;
        ev.lengthBeats = juce::jmin(actualLen, juce::jmax(0.03, regionLength - onset));
        ev.velocity = juce::jlimit(26, 124, v);
        ev.channel = channel;
        ev.articulation = art;
        outEvents.push_back(std::move(ev));
    }
}

double readDouble(const juce::var& v, const char* k, double fb)
{
    if (v.isObject() && v.hasProperty(juce::Identifier(k)))
        return static_cast<double>(v.getProperty(juce::Identifier(k), fb));
    return fb;
}

int readInt(const juce::var& v, const char* k, int fb)
{
    if (v.isObject() && v.hasProperty(juce::Identifier(k)))
        return static_cast<int>(v.getProperty(juce::Identifier(k), fb));
    return fb;
}

bool readBool(const juce::var& v, const char* k, bool fb)
{
    if (v.isObject() && v.hasProperty(juce::Identifier(k)))
        return static_cast<bool>(v.getProperty(juce::Identifier(k), fb));
    return fb;
}

juce::String readString(const juce::var& v, const char* k, const juce::String& fb)
{
    if (v.isObject() && v.hasProperty(juce::Identifier(k))) {
        const auto s = v.getProperty(juce::Identifier(k), fb).toString();
        if (s.isNotEmpty())
            return s;
    }
    return fb;
}

} // namespace

std::vector<int> GuitarGenerator::fretboardVoicingFor(const ChordSpan& chord, int capo, bool powerChordOnly)
{
    const auto cands = buildGuitarCandidates(chord, juce::jlimit(0, 7, capo), powerChordOnly);
    if (cands.empty())
        return { 40, 47, 52 };
    return cands.front().pitches;
}

GuitarRequest GuitarGenerator::normalised(const GuitarRequest& request)
{
    GuitarRequest r = request;
    const bool valid = isBuiltinStyle(r.style) || ExemplaLibrary::shared().hasStyle("Guitar", r.style);
    if (! valid)
        r.style = "acousticStrum";
    r.bars = juce::jlimit(1, 512, r.bars);
    r.complexity = juce::jlimit(0.0, 1.0, r.complexity);
    r.intensity = juce::jlimit(0.0, 1.0, r.intensity);
    r.dynamics = juce::jlimit(0.0, 1.0, r.dynamics);
    r.fills = juce::jlimit(0.0, 1.0, r.fills);
    r.strumSpeed = juce::jlimit(0.0, 1.0, r.strumSpeed);
    r.palmMute = juce::jlimit(0.0, 1.0, r.palmMute);
    r.capo = juce::jlimit(0, 7, r.capo);
    r.feel = juce::jlimit(-1.0, 1.0, r.feel);
    r.humanize = juce::jlimit(0.0, 1.0, r.humanize);
    r.channel = juce::jlimit(1, 16, r.channel);
    return r;
}

GuitarRequest GuitarGenerator::defaultsForStyle(const juce::String& styleId)
{
    GuitarRequest r;
    const auto n = normalised(GuitarRequest { styleId });
    r.style = n.style;
    if (isBuiltinStyle(r.style))
        r.palmMute = styleSpecFor(r.style).defaultPalmMute;
    return r;
}

juce::StringArray GuitarGenerator::styleIds()
{
    juce::StringArray ids;
    for (const auto& s : builtinGuitarStyles())
        ids.add(s.id);
    return ids;
}

juce::String GuitarGenerator::styleDisplayName(const juce::String& styleId)
{
    if (! isBuiltinStyle(styleId))
        if (const auto* card = ExemplaLibrary::shared().findStyle("Guitar", styleId))
            return card->style;
    return styleSpecFor(styleId).name;
}

juce::String GuitarGenerator::styleDescription(const juce::String& styleId)
{
    if (! isBuiltinStyle(styleId))
        if (const auto* card = ExemplaLibrary::shared().findStyle("Guitar", styleId))
            return card->skeleton.isNotEmpty() ? card->skeleton : card->genre + " " + card->style;
    return styleSpecFor(styleId).description;
}

int GuitarGenerator::gmProgramForStyle(const juce::String& styleId)
{
    if (! isBuiltinStyle(styleId)) {
        const auto s = styleId.toLowerCase();
        if (s.contains("metal") || s.contains("thrash") || s.contains("death") || s.contains("djent"))
            return 30;
        if (s.contains("rock") || s.contains("punk"))
            return 29;
        if (s.contains("jazz"))
            return 26;
        if (s.contains("bossa") || s.contains("nylon") || s.contains("flamenco"))
            return 24;
        if (s.contains("funk") || s.contains("soul") || s.contains("reggae"))
            return 27;
        return 25;
    }
    return styleSpecFor(styleId).gmProgram;
}

juce::var GuitarGenerator::requestToVar(const GuitarRequest& request)
{
    const auto r = normalised(request);
    auto* o = new juce::DynamicObject();
    o->setProperty("style", r.style);
    o->setProperty("bars", r.bars);
    o->setProperty("complexity", r.complexity);
    o->setProperty("intensity", r.intensity);
    o->setProperty("dynamics", r.dynamics);
    o->setProperty("fills", r.fills);
    o->setProperty("strumSpeed", r.strumSpeed);
    o->setProperty("palmMute", r.palmMute);
    o->setProperty("capo", r.capo);
    o->setProperty("followChords", r.followChords);
    o->setProperty("feel", r.feel);
    o->setProperty("humanize", r.humanize);
    o->setProperty("seed", static_cast<juce::int64>(r.seed));
    o->setProperty("channel", r.channel);
    return juce::var(o);
}

GuitarRequest GuitarGenerator::requestFromVar(const juce::var& value)
{
    GuitarRequest d;
    if (! value.isObject())
        return normalised(d);
    d.style = readString(value, "style", d.style);
    d.bars = readInt(value, "bars", d.bars);
    d.complexity = readDouble(value, "complexity", d.complexity);
    d.intensity = readDouble(value, "intensity", d.intensity);
    d.dynamics = readDouble(value, "dynamics", d.dynamics);
    d.fills = readDouble(value, "fills", d.fills);
    d.strumSpeed = readDouble(value, "strumSpeed", d.strumSpeed);
    d.palmMute = readDouble(value, "palmMute", d.palmMute);
    d.capo = readInt(value, "capo", d.capo);
    d.followChords = readBool(value, "followChords", d.followChords);
    d.feel = readDouble(value, "feel", d.feel);
    d.humanize = readDouble(value, "humanize", d.humanize);
    d.seed = static_cast<juce::uint32>(readInt(value, "seed", static_cast<int>(d.seed)));
    d.channel = readInt(value, "channel", d.channel);
    return normalised(d);
}

std::vector<PlayerEvent> GuitarGenerator::generate(const GuitarRequest& requestIn,
                                                   const BandContext& contextIn)
{
    const auto request = normalised(requestIn);
    BandContext context = contextIn;
    context.normalise();
    if (context.regionLengthBeats <= 1.0e-6 || context.chords.empty())
        return {};

    context.fillNoChordSpans();
    if (! request.followChords) {
        auto tonic = context.chords.front();
        tonic.startBeat = 0.0;
        tonic.endBeat = context.regionLengthBeats;
        tonic.noChord = false;
        context.chords = { tonic };
        context.hasNextChord = false;
    } else if (context.hasNextChord) {
        context.chords.push_back(context.nextChord);
    }

    const ExemplaCard* card = ! isBuiltinStyle(request.style)
                                  ? ExemplaLibrary::shared().findStyle("Guitar", request.style,
                                                                       contextIn.pocket.beatsPerBar,
                                                                       contextIn.meterDenominator())
                                  : nullptr;

    const double barLength = juce::jmax(0.5, context.beatsPerBar());
    const int numBars = juce::jmax(1, static_cast<int>(std::ceil(context.regionLengthBeats / barLength - 1.0e-6)));
    const double bpm = context.pocket.bpm > 10.0 ? context.pocket.bpm : 120.0;
    const double strumTotalMs = 36.0 - 24.0 * request.strumSpeed; // 12..36 ms
    const auto pw = (card != nullptr) ? PhaseWarp::fromExemplaV2(card->v2) : PhaseWarpProfile {};
    const bool usePower = (card != nullptr)
                              ? (card->genre.equalsIgnoreCase("Metal") || card->style.containsIgnoreCase("rock")
                                 || card->style.containsIgnoreCase("punk"))
                              : styleSpecFor(request.style).powerChord;
    const std::uint32_t streamSeed = players::stream(request.seed, players::tag("guitar"));

    std::vector<PlayerEvent> events;
    events.reserve(static_cast<std::size_t>(numBars) * 32);

    std::vector<PhraseGuitarChord> phraseShapes;
    int activePhraseIdx = -1;

    for (int bar = 0; bar < numBars; ++bar) {
        const double barStart = static_cast<double>(bar) * barLength;
        if (barStart >= context.regionLengthBeats - 0.01)
            break;

        const int phraseIdx = bar / 4;
        if (phraseIdx != activePhraseIdx) {
            activePhraseIdx = phraseIdx;
            const double wStart = static_cast<double>(phraseIdx * 4) * barLength;
            const double wEnd = juce::jmin(context.regionLengthBeats, static_cast<double>((phraseIdx + 1) * 4) * barLength);
            phraseShapes = solveGuitarPhraseVoicings(context, wStart, wEnd, request.capo, usePower);
        }

        const int absBar = context.regionStartBar + bar;
        const double energy = context.energyAt(barStart + 0.5 * barLength);
        const bool inFill = isBarInFill(context, barStart, barLength);

        if (card != nullptr) {
            const bool isChorus = BandContext::isChorusLevel(energy);
            const ExemplaPattern* pat = nullptr;
            if (isChorus && ! card->chorus8Bars.empty())
                pat = &card->chorus8Bars[static_cast<std::size_t>(absBar % static_cast<int>(card->chorus8Bars.size()))];
            else if (! isChorus && ! card->verse8Bars.empty())
                pat = &card->verse8Bars[static_cast<std::size_t>(absBar % static_cast<int>(card->verse8Bars.size()))];
            else if ((bar % 4) == 3 && card->hasTurnaround && request.fills >= 0.15)
                pat = &card->turnaround;
            else if (card->hasVerseCell2 && (isChorus || (bar % 2 == 1 && request.complexity >= 0.55)))
                pat = &card->verseCell2;
            else if (card->hasVerseCell1)
                pat = &card->verseCell1;

            if (pat == nullptr)
                continue;

            const ExemplaPatternTrack* gtrTrack = nullptr;
            const ExemplaPatternTrack* velTrack = nullptr;
            for (const auto& t : pat->tracks) {
                if (t.piece.startsWithIgnoreCase("guitar") && t.isSymbolic() && gtrTrack == nullptr)
                    gtrTrack = &t;
                else if (t.piece.equalsIgnoreCase("guitarVel"))
                    velTrack = &t;
            }
            if (gtrTrack == nullptr || gtrTrack->tokens.empty())
                continue;

            const double stepBeats = pat->stepBeats > 0.0 ? pat->stepBeats : 0.25;
            const int stepsInBar = juce::jmax(1, static_cast<int>(std::llround(barLength / stepBeats)));
            const int nPat = static_cast<int>(gtrTrack->tokens.size());
            const bool open5Tag = gtrTrack->tag.equalsIgnoreCase("open5");
            const bool monoTag = gtrTrack->tag.equalsIgnoreCase("mono");

            for (int s = 0; s < stepsInBar; ++s) {
                const int srcIdx = s % nPat;
                const auto& tok = gtrTrack->tokens[static_cast<std::size_t>(srcIdx)];
                if (tok == "." || tok == "~")
                    continue;

                const double straightBeat = barStart + static_cast<double>(s) * stepBeats;
                if (straightBeat >= context.regionLengthBeats - 0.01)
                    break;

                if (inFill && s > 0 && (s % 4 != 0))
                    continue;

                const auto& chord = context.chordAt(straightBeat);
                if (chord.noChord)
                    continue;

                const int lv = (velTrack != nullptr && ! velTrack->steps.empty())
                                   ? juce::jmax(1, velTrack->steps[static_cast<std::size_t>(srcIdx % static_cast<int>(velTrack->steps.size()))])
                                   : 6;
                const int baseVel = juce::jlimit(36, 120,
                    38 + lv * 8 + juce::roundToInt((request.intensity - 0.5) * 28.0 + (energy - 0.5) * 14.0));

                const double warpedBeat = (! pw.lowBpmAnchors.empty())
                                              ? PhaseWarp::warpBeat(straightBeat, barLength, bpm, pw)
                                              : straightBeat;
                const double extraMs = context.residualMs("keys", static_cast<std::int64_t>(absBar) * 32 + s) * request.humanize;
                const double playedBeat = juce::jmax(0.0, context.performedBeat(warpedBeat, extraMs, request.humanize > 1.0e-9));
                if (playedBeat >= context.regionLengthBeats - 0.01)
                    continue;

                const auto* solvedShape = lookupGuitarShape(phraseShapes, straightBeat);
                if (tok == "x") {
                    const int chuckPitch = solvedShape != nullptr && ! solvedShape->pitches.empty()
                                               ? solvedShape->pitches[1 % solvedShape->pitches.size()]
                                               : 50 + request.capo;
                    PlayerEvent chuck;
                    chuck.kind = PlayerEvent::Kind::note;
                    chuck.pitch = chuckPitch;
                    chuck.startBeats = playedBeat;
                    chuck.lengthBeats = 0.05;
                    chuck.velocity = juce::jlimit(28, 62, baseVel - 32);
                    chuck.channel = request.channel;
                    chuck.articulation = "chuck";
                    events.push_back(std::move(chuck));
                    continue;
                }

                int spanSteps = 1;
                for (int look = s + 1; look < stepsInBar; ++look) {
                    if (gtrTrack->tokens[static_cast<std::size_t>(look % nPat)] != "~")
                        break;
                    ++spanSteps;
                }
                const double noteLen = juce::jmax(0.08, static_cast<double>(spanSteps) * stepBeats * 0.90);

                std::vector<int> pitches = solvedShape != nullptr ? solvedShape->pitches
                                                                  : fretboardVoicingFor(chord, request.capo, open5Tag || usePower);
                if (monoTag && ! pitches.empty())
                    pitches = { pitches[static_cast<std::size_t>(s % static_cast<int>(pitches.size()))] };
                else if (open5Tag && pitches.size() > 3)
                    pitches.resize(3);

                const bool upstroke = (s % 2 == 1) && (s % 4 != 0);
                const bool palmMuted = (request.palmMute >= 0.45) || (open5Tag && lv < 7);
                emitStrummedChord(events, pitches, playedBeat, noteLen, baseVel,
                                  upstroke, strumTotalMs, palmMuted, bpm, request.channel,
                                  context.regionLengthBeats);
            }
        } else {
            const auto& spec = styleSpecFor(request.style);
            const int cellLen = 16;
            const double stepBeats = 0.25;
            const int stepsInBar = juce::jmax(1, static_cast<int>(std::llround(barLength / stepBeats)));

            for (int s = 0; s < stepsInBar; ++s) {
                const char sym = spec.cell[s % cellLen];
                if (sym == '.' || sym == '~')
                    continue;

                const double straightBeat = barStart + static_cast<double>(s) * stepBeats;
                if (straightBeat >= context.regionLengthBeats - 0.01)
                    break;

                if (s > 0 && request.complexity < 0.4 && sym != 'D') {
                    if (players::unit(streamSeed, static_cast<std::uint32_t>(absBar), static_cast<std::uint32_t>(s + 11)) >= 0.4 + request.complexity)
                        continue;
                }
                if (inFill && s > 0 && (s % 4 != 0))
                    continue;

                const auto& chord = context.chordAt(straightBeat);
                if (chord.noChord)
                    continue;

                const auto* solvedShape = lookupGuitarShape(phraseShapes, straightBeat);
                const std::vector<int> pitches = solvedShape != nullptr ? solvedShape->pitches
                                                                        : fretboardVoicingFor(chord, request.capo, spec.powerChord);
                if (pitches.empty())
                    continue;

                const double extraMs = context.residualMs("keys", static_cast<std::int64_t>(absBar) * 32 + s) * request.humanize;
                const double playedBeat = juce::jmax(0.0, context.performedBeat(straightBeat, extraMs, request.humanize > 1.0e-9));
                if (playedBeat >= context.regionLengthBeats - 0.01)
                    continue;

                const int vel = juce::jlimit(36, 120,
                    78 + ((s % 4 == 0) ? 14 : 0) + juce::roundToInt((request.intensity - 0.5) * 30.0 + (energy - 0.5) * 14.0));

                if (sym == 'X') {
                    PlayerEvent chuck;
                    chuck.kind = PlayerEvent::Kind::note;
                    chuck.pitch = pitches[1 % pitches.size()];
                    chuck.startBeats = playedBeat;
                    chuck.lengthBeats = 0.05;
                    chuck.velocity = juce::jlimit(28, 60, vel - 30);
                    chuck.channel = request.channel;
                    chuck.articulation = "chuck";
                    events.push_back(std::move(chuck));
                } else if (sym == 'A' || spec.fingerstyle) {
                    const int pickIdx = (s % 4 == 0) ? 0 : static_cast<int>((s / 2) % pitches.size());
                    PlayerEvent ev;
                    ev.kind = PlayerEvent::Kind::note;
                    ev.pitch = pitches[static_cast<std::size_t>(pickIdx)];
                    ev.startBeats = playedBeat;
                    ev.lengthBeats = juce::jmin(0.45, context.regionLengthBeats - playedBeat);
                    ev.velocity = vel;
                    ev.channel = request.channel;
                    ev.articulation = "finger";
                    events.push_back(std::move(ev));
                } else {
                    const bool upstroke = (sym == 'U');
                    const bool muted = (sym == 'M') || (request.palmMute >= 0.65 && (s % 4 != 0));
                    emitStrummedChord(events, pitches, playedBeat, 0.42, vel,
                                      upstroke, strumTotalMs, muted, bpm, request.channel,
                                      context.regionLengthBeats);
                }
            }
        }
    }

    context.dropRestNotes(events);
    std::stable_sort(events.begin(), events.end(), [](const PlayerEvent& a, const PlayerEvent& b) {
        if (std::abs(a.startBeats - b.startBeats) > 1.0e-7)
            return a.startBeats < b.startBeats;
        return a.pitch < b.pitch;
    });

    // Prevent same-pitch note overlap within strummed chords / repeated strums
    for (std::size_t i = 0; i < events.size(); ++i) {
        if (! events[i].isNote()) continue;
        for (std::size_t j = i + 1; j < events.size(); ++j) {
            if (! events[j].isNote() || events[j].pitch != events[i].pitch) continue;
            if (events[j].startBeats >= events[i].endBeats() - 0.005) break;
            events[i].lengthBeats = juce::jmax(0.02, events[j].startBeats - events[i].startBeats - 0.01);
            break;
        }
    }

    return events;
}

} // namespace kantus
