#include "engine/HornsGenerator.h"

#include "engine/ExemplaLibrary.h"
#include "engine/PhaseWarp.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace kantus {

namespace {

struct HornsStyleSpec
{
    const char* id;
    const char* name;
    const char* description;
    int gmProgram;
    bool defaultDrop2;
    const char* cell; // 16-step pattern: S short stab, L long swell/fall, . rest
};

const std::array<HornsStyleSpec, 5>& builtinHornsStyles()
{
    static const std::array<HornsStyleSpec, 5> table {{
        { "soulSection", "Soul Horn Section",
          "Classic Memphis/Motown punchy horn stabs and phrase-end swells.",
          61, true, "S..S....S...L..." },
        { "funkStabs", "Funk Horn Stabs",
          "Tight 16th syncopated brass punches locked to kick and backbeat.",
          61, false, "S..S..S...S..S.." },
        { "jazzBigBand", "Big Band Brass",
          "Drop-2 swing shout section figures with brass cadence falls.",
          61, true, "....S..S....L..." },
        { "latinBrass", "Latin Montuno Brass",
          "Clave-aware salsa trumpet and trombone punches.",
          61, false, "S..S..S..S..S..." },
        { "balkanBrass", "Balkan Brass Fanfare",
          "Energetic celebratory brass riffs supporting odd-meter melodies.",
          56, true, "S.S.S.L.S.S.S..." }
    }};
    return table;
}

bool isBuiltinStyle(const juce::String& id)
{
    for (const auto& s : builtinHornsStyles())
        if (id == s.id)
            return true;
    return false;
}

const HornsStyleSpec& styleSpecFor(const juce::String& id)
{
    for (const auto& s : builtinHornsStyles())
        if (id == s.id)
            return s;
    return builtinHornsStyles().front();
}

int closestInRange(int pc, int target, int low, int high) noexcept
{
    const int npc = ((pc % 12) + 12) % 12;
    int best = juce::jlimit(low, high, 54 + npc);
    int bestDist = 999;
    for (int oct = 0; oct <= 10; ++oct) {
        const int cand = oct * 12 + npc;
        if (cand < low || cand > high)
            continue;
        const int dist = std::abs(cand - target);
        if (dist < bestDist) {
            bestDist = dist;
            best = cand;
        }
    }
    return best;
}

struct HornVoicing
{
    std::vector<int> voices; // ascending: trombone, tenor/alto, trumpet1, (trumpet2)
};

std::vector<HornVoicing> buildHornCandidates(const ChordSpan& chord, bool drop2)
{
    const int rootPc = ((chord.rootPc % 12) + 12) % 12;
    const int thirdPc = (rootPc + (chord.third() >= 0 ? chord.third() : 4)) % 12;
    const int fifthPc = (rootPc + chord.fifth()) % 12;
    const int seventhSemi = chord.seventh();
    const int seventhPc = seventhSemi > 0 ? ((rootPc + seventhSemi) % 12) : ((rootPc + 2) % 12); // add 9 if triad

    std::vector<HornVoicing> out;
    for (int leadOct = 62; leadOct <= 74; leadOct += 3) {
        const int top = closestInRange(seventhPc, leadOct, 58, 76);
        int second = closestInRange(thirdPc, top - 3, 52, top - 2);
        int third = closestInRange(fifthPc, second - 4, 48, second - 2);
        int bottom = closestInRange(rootPc, third - 5, 46, third - 2);

        if (drop2 && top - second >= 2) {
            const int dropped = second - 12;
            if (dropped >= 46)
                second = dropped;
        }

        std::vector<int> v { bottom, third, second, top };
        std::sort(v.begin(), v.end());
        v.erase(std::unique(v.begin(), v.end()), v.end());
        if (v.size() >= 3 && v.front() >= 46 && v.back() <= 76)
            out.push_back({ std::move(v) });
    }

    if (out.empty())
        out.push_back({ { closestInRange(rootPc, 52, 46, 58), closestInRange(fifthPc, 59, 53, 66), closestInRange(thirdPc, 66, 60, 74) } });
    return out;
}

struct PhraseHornVoicing
{
    double startBeat = 0.0;
    double endBeat = 4.0;
    HornVoicing voicing;
};

std::vector<PhraseHornVoicing> solveHornPhraseVoicings(const BandContext& context,
                                                       double winStart,
                                                       double winEnd,
                                                       bool drop2)
{
    std::vector<ChordSpan> spans;
    for (const auto& c : context.chords) {
        if (c.noChord) continue;
        if (c.endBeat <= winStart + 0.02 || c.startBeat >= winEnd - 0.02) continue;
        spans.push_back(c);
    }
    if (spans.empty())
        return {};

    std::vector<std::vector<HornVoicing>> cands(spans.size());
    for (std::size_t t = 0; t < spans.size(); ++t)
        cands[t] = buildHornCandidates(spans[t], drop2);

    const std::size_t N = spans.size();
    std::vector<std::vector<double>> dpCost(N);
    std::vector<std::vector<int>> dpPrev(N);

    dpCost[0].resize(cands[0].size(), 0.0);
    dpPrev[0].resize(cands[0].size(), -1);
    for (std::size_t j = 0; j < cands[0].size(); ++j)
        dpCost[0][j] = std::abs(cands[0][j].voices.back() - 69) * 0.4;

    for (std::size_t t = 1; t < N; ++t) {
        dpCost[t].assign(cands[t].size(), 1.0e12);
        dpPrev[t].assign(cands[t].size(), 0);
        for (std::size_t j = 0; j < cands[t].size(); ++j) {
            for (std::size_t i = 0; i < cands[t - 1].size(); ++i) {
                const auto& a = cands[t - 1][i].voices;
                const auto& b = cands[t][j].voices;
                double cost = 0.0;
                const std::size_t shared = std::min(a.size(), b.size());
                for (std::size_t k = 0; k < shared; ++k)
                    cost += std::abs(b[k] - a[k]);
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

    std::vector<PhraseHornVoicing> out(N);
    for (int t = static_cast<int>(N) - 1; t >= 0; --t) {
        out[static_cast<std::size_t>(t)] = {
            spans[static_cast<std::size_t>(t)].startBeat,
            spans[static_cast<std::size_t>(t)].endBeat,
            cands[static_cast<std::size_t>(t)][static_cast<std::size_t>(bestIdx)]
        };
        bestIdx = dpPrev[static_cast<std::size_t>(t)][static_cast<std::size_t>(bestIdx)];
    }
    return out;
}

const HornVoicing* lookupHornVoicing(const std::vector<PhraseHornVoicing>& solved, double beat) noexcept
{
    for (const auto& s : solved)
        if (beat >= s.startBeat - 0.02 && beat < s.endBeat - 0.01)
            return &s.voicing;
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

void emitBrassFall(std::vector<PlayerEvent>& events,
                   double noteStart,
                   double noteDur,
                   int channel)
{
    if (noteDur < 0.65)
        return;

    const double fallStart = noteStart + noteDur * 0.58;
    const int steps = 4;
    for (int i = 0; i <= steps; ++i) {
        const double frac = static_cast<double>(i) / static_cast<double>(steps);
        PlayerEvent pb;
        pb.kind = PlayerEvent::Kind::pitchBend;
        pb.pitch = 0;
        pb.value = juce::jlimit(0, 16383, 8192 - juce::roundToInt(frac * 4600.0));
        pb.startBeats = fallStart + frac * (noteDur * 0.36);
        pb.lengthBeats = 0.0;
        pb.velocity = 0;
        pb.channel = channel;
        events.push_back(std::move(pb));
    }

    PlayerEvent resetPb;
    resetPb.kind = PlayerEvent::Kind::pitchBend;
    resetPb.pitch = 0;
    resetPb.value = 8192;
    resetPb.startBeats = noteStart + noteDur + 0.01;
    resetPb.lengthBeats = 0.0;
    resetPb.velocity = 0;
    resetPb.channel = channel;
    events.push_back(std::move(resetPb));
}

void emitHornSwell(std::vector<PlayerEvent>& events,
                   double startBeat,
                   double durBeats,
                   int channel)
{
    if (durBeats < 0.5)
        return;

    for (int i = 0; i < 4; ++i) {
        const double frac = static_cast<double>(i) / 3.0;
        PlayerEvent cc;
        cc.kind = PlayerEvent::Kind::controller;
        cc.pitch = 11;
        cc.value = juce::jlimit(58, 127, juce::roundToInt(78.0 + frac * 42.0));
        cc.startBeats = startBeat + frac * durBeats * 0.75;
        cc.lengthBeats = 0.0;
        cc.velocity = 0;
        cc.channel = channel;
        events.push_back(std::move(cc));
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

std::vector<int> HornsGenerator::hornVoicingFor(const ChordSpan& chord, bool drop2)
{
    const auto cands = buildHornCandidates(chord, drop2);
    return cands.front().voices;
}

HornsRequest HornsGenerator::normalised(const HornsRequest& request)
{
    HornsRequest r = request;
    const bool valid = isBuiltinStyle(r.style) || ExemplaLibrary::shared().hasStyle("Horns", r.style);
    if (! valid)
        r.style = "soulSection";
    r.bars = juce::jlimit(1, 512, r.bars);
    r.complexity = juce::jlimit(0.0, 1.0, r.complexity);
    r.intensity = juce::jlimit(0.0, 1.0, r.intensity);
    r.dynamics = juce::jlimit(0.0, 1.0, r.dynamics);
    r.fills = juce::jlimit(0.0, 1.0, r.fills);
    r.feel = juce::jlimit(-1.0, 1.0, r.feel);
    r.humanize = juce::jlimit(0.0, 1.0, r.humanize);
    r.channel = juce::jlimit(1, 16, r.channel);
    return r;
}

HornsRequest HornsGenerator::defaultsForStyle(const juce::String& styleId)
{
    HornsRequest r;
    const auto n = normalised(HornsRequest { styleId });
    r.style = n.style;
    if (isBuiltinStyle(r.style))
        r.drop2 = styleSpecFor(r.style).defaultDrop2;
    return r;
}

juce::StringArray HornsGenerator::styleIds()
{
    juce::StringArray ids;
    for (const auto& s : builtinHornsStyles())
        ids.add(s.id);
    return ids;
}

juce::String HornsGenerator::styleDisplayName(const juce::String& styleId)
{
    if (! isBuiltinStyle(styleId))
        if (const auto* card = ExemplaLibrary::shared().findStyle("Horns", styleId))
            return card->style;
    return styleSpecFor(styleId).name;
}

juce::String HornsGenerator::styleDescription(const juce::String& styleId)
{
    if (! isBuiltinStyle(styleId))
        if (const auto* card = ExemplaLibrary::shared().findStyle("Horns", styleId))
            return card->skeleton.isNotEmpty() ? card->skeleton : card->genre + " " + card->style;
    return styleSpecFor(styleId).description;
}

int HornsGenerator::gmProgramForStyle(const juce::String& styleId)
{
    if (! isBuiltinStyle(styleId)) {
        const auto s = styleId.toLowerCase();
        if (s.contains("balkan") || s.contains("mariachi") || s.contains("fanfare") || s.contains("trumpet"))
            return 56;
        if (s.contains("sax"))
            return 66;
        return 61;
    }
    return styleSpecFor(styleId).gmProgram;
}

juce::var HornsGenerator::requestToVar(const HornsRequest& request)
{
    const auto r = normalised(request);
    auto* o = new juce::DynamicObject();
    o->setProperty("style", r.style);
    o->setProperty("bars", r.bars);
    o->setProperty("complexity", r.complexity);
    o->setProperty("intensity", r.intensity);
    o->setProperty("dynamics", r.dynamics);
    o->setProperty("fills", r.fills);
    o->setProperty("drop2", r.drop2);
    o->setProperty("breathGaps", r.breathGaps);
    o->setProperty("brassFalls", r.brassFalls);
    o->setProperty("followChords", r.followChords);
    o->setProperty("feel", r.feel);
    o->setProperty("humanize", r.humanize);
    o->setProperty("seed", static_cast<juce::int64>(r.seed));
    o->setProperty("channel", r.channel);
    return juce::var(o);
}

HornsRequest HornsGenerator::requestFromVar(const juce::var& value)
{
    HornsRequest d;
    if (! value.isObject())
        return normalised(d);
    d.style = readString(value, "style", d.style);
    d.bars = readInt(value, "bars", d.bars);
    d.complexity = readDouble(value, "complexity", d.complexity);
    d.intensity = readDouble(value, "intensity", d.intensity);
    d.dynamics = readDouble(value, "dynamics", d.dynamics);
    d.fills = readDouble(value, "fills", d.fills);
    d.drop2 = readBool(value, "drop2", d.drop2);
    d.breathGaps = readBool(value, "breathGaps", d.breathGaps);
    d.brassFalls = readBool(value, "brassFalls", d.brassFalls);
    d.followChords = readBool(value, "followChords", d.followChords);
    d.feel = readDouble(value, "feel", d.feel);
    d.humanize = readDouble(value, "humanize", d.humanize);
    d.seed = static_cast<juce::uint32>(readInt(value, "seed", static_cast<int>(d.seed)));
    d.channel = readInt(value, "channel", d.channel);
    return normalised(d);
}

std::vector<PlayerEvent> HornsGenerator::generate(const HornsRequest& requestIn,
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
                                  ? ExemplaLibrary::shared().findStyle("Horns", request.style,
                                                                       contextIn.pocket.beatsPerBar,
                                                                       contextIn.meterDenominator())
                                  : nullptr;

    const double barLength = juce::jmax(0.5, context.beatsPerBar());
    const int numBars = juce::jmax(1, static_cast<int>(std::ceil(context.regionLengthBeats / barLength - 1.0e-6)));
    const double bpm = context.pocket.bpm > 10.0 ? context.pocket.bpm : 120.0;
    const auto pw = (card != nullptr) ? PhaseWarp::fromExemplaV2(card->v2) : PhaseWarpProfile {};

    std::vector<PlayerEvent> events;
    events.reserve(static_cast<std::size_t>(numBars) * 24);

    std::vector<PhraseHornVoicing> phraseVoicings;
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
            phraseVoicings = solveHornPhraseVoicings(context, wStart, wEnd, request.drop2);
        }

        const int absBar = context.regionStartBar + bar;
        const double energy = context.energyAt(barStart + 0.5 * barLength);
        const bool inFill = isBarInFill(context, barStart, barLength);
        const bool turnaroundBar = (bar % 4) == 3;

        if (card != nullptr) {
            const bool isChorus = BandContext::isChorusLevel(energy);
            const ExemplaPattern* pat = nullptr;
            if (isChorus && ! card->chorus8Bars.empty())
                pat = &card->chorus8Bars[static_cast<std::size_t>(absBar % static_cast<int>(card->chorus8Bars.size()))];
            else if (! isChorus && ! card->verse8Bars.empty())
                pat = &card->verse8Bars[static_cast<std::size_t>(absBar % static_cast<int>(card->verse8Bars.size()))];
            else if (turnaroundBar && card->hasTurnaround && request.fills >= 0.15)
                pat = &card->turnaround;
            else if (card->hasVerseCell2 && (isChorus || (bar % 2 == 1 && request.complexity >= 0.5)))
                pat = &card->verseCell2;
            else if (card->hasVerseCell1)
                pat = &card->verseCell1;

            if (pat == nullptr)
                continue;

            const ExemplaPatternTrack* hornTrack = nullptr;
            const ExemplaPatternTrack* velTrack = nullptr;
            for (const auto& t : pat->tracks) {
                if (t.piece.startsWithIgnoreCase("horns") && t.isSymbolic() && hornTrack == nullptr)
                    hornTrack = &t;
                else if (t.piece.equalsIgnoreCase("hornsVel"))
                    velTrack = &t;
            }
            if (hornTrack == nullptr || hornTrack->tokens.empty())
                continue;

            const double stepBeats = pat->stepBeats > 0.0 ? pat->stepBeats : 0.25;
            const int stepsInBar = juce::jmax(1, static_cast<int>(std::llround(barLength / stepBeats)));
            const int nPat = static_cast<int>(hornTrack->tokens.size());
            const bool monoTag = hornTrack->tag.equalsIgnoreCase("mono");

            for (int s = 0; s < stepsInBar; ++s) {
                const int srcIdx = s % nPat;
                const auto& tok = hornTrack->tokens[static_cast<std::size_t>(srcIdx)];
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

                const auto* solved = lookupHornVoicing(phraseVoicings, straightBeat);
                std::vector<int> voices = solved != nullptr ? solved->voices : hornVoicingFor(chord, request.drop2);
                if (monoTag)
                    voices = { voices.back() };

                int spanSteps = 1;
                for (int look = s + 1; look < stepsInBar; ++look) {
                    if (hornTrack->tokens[static_cast<std::size_t>(look % nPat)] != "~")
                        break;
                    ++spanSteps;
                }
                double dur = juce::jmax(0.14, static_cast<double>(spanSteps) * stepBeats * 0.88);
                dur = juce::jmin(dur, context.regionLengthBeats - straightBeat);

                const int accIdx = static_cast<int>(std::llround(straightBeat * 4.0));
                const bool kickOrSnareAccent = (accIdx >= 0 && accIdx < static_cast<int>(context.decisions.accentMap.size())
                                                && context.decisions.accentMap[static_cast<std::size_t>(accIdx)] > 0);
                const int lv = (velTrack != nullptr && ! velTrack->steps.empty())
                                   ? juce::jmax(1, velTrack->steps[static_cast<std::size_t>(srcIdx % static_cast<int>(velTrack->steps.size()))])
                                   : 6;
                const int vel = juce::jlimit(44, 126,
                    40 + lv * 8 + (kickOrSnareAccent ? 10 : 0)
                    + juce::roundToInt((request.intensity - 0.5) * 28.0 + (energy - 0.5) * 14.0));

                const double warpedBeat = (! pw.lowBpmAnchors.empty())
                                              ? PhaseWarp::warpBeat(straightBeat, barLength, bpm, pw)
                                              : straightBeat;
                const double extraMs = context.residualMs("keys", static_cast<std::int64_t>(absBar) * 32 + s) * request.humanize;
                const double playedBeat = juce::jmax(0.0, context.performedBeat(warpedBeat, extraMs, request.humanize > 1.0e-9));
                if (playedBeat >= context.regionLengthBeats - 0.01)
                    continue;

                const juce::String art = (dur < 0.35) ? "staccato" : "swell";
                for (std::size_t vi = 0; vi < voices.size(); ++vi) {
                    PlayerEvent ev;
                    ev.kind = PlayerEvent::Kind::note;
                    ev.pitch = voices[vi];
                    ev.startBeats = playedBeat;
                    ev.lengthBeats = juce::jmin(dur, juce::jmax(0.06, context.regionLengthBeats - playedBeat));
                    ev.velocity = juce::jlimit(42, 127, vel + (vi == voices.size() - 1 ? 4 : 0));
                    ev.channel = request.channel;
                    ev.articulation = art;
                    events.push_back(std::move(ev));
                }

                if (dur >= 0.5)
                    emitHornSwell(events, playedBeat, dur, request.channel);
                if (request.brassFalls && turnaroundBar && dur >= 0.65 && s >= stepsInBar / 2)
                    emitBrassFall(events, playedBeat, dur, request.channel);
            }
        } else {
            const auto& spec = styleSpecFor(request.style);
            const double stepBeats = 0.25;
            const int stepsInBar = juce::jmax(1, static_cast<int>(std::llround(barLength / stepBeats)));

            for (int s = 0; s < stepsInBar; ++s) {
                const char sym = spec.cell[s % 16];
                if (sym == '.')
                    continue;

                const double straightBeat = barStart + static_cast<double>(s) * stepBeats;
                if (straightBeat >= context.regionLengthBeats - 0.01)
                    break;
                if (inFill && s > 0 && (s % 4 != 0))
                    continue;

                const auto& chord = context.chordAt(straightBeat);
                if (chord.noChord)
                    continue;

                const auto* solved = lookupHornVoicing(phraseVoicings, straightBeat);
                const auto voices = solved != nullptr ? solved->voices : hornVoicingFor(chord, request.drop2);

                const double dur = (sym == 'L') ? juce::jmin(0.85, context.regionLengthBeats - straightBeat)
                                                : juce::jmin(0.18, context.regionLengthBeats - straightBeat);

                const int accIdx = static_cast<int>(std::llround(straightBeat * 4.0));
                const bool hasAccent = (accIdx >= 0 && accIdx < static_cast<int>(context.decisions.accentMap.size())
                                        && context.decisions.accentMap[static_cast<std::size_t>(accIdx)] > 0);
                const int vel = juce::jlimit(46, 126,
                    82 + (hasAccent ? 12 : 0) + juce::roundToInt((request.intensity - 0.5) * 28.0 + (energy - 0.5) * 14.0));

                const double extraMs = context.residualMs("keys", static_cast<std::int64_t>(absBar) * 32 + s) * request.humanize;
                const double playedBeat = juce::jmax(0.0, context.performedBeat(straightBeat, extraMs, request.humanize > 1.0e-9));
                if (playedBeat >= context.regionLengthBeats - 0.01)
                    continue;

                for (std::size_t vi = 0; vi < voices.size(); ++vi) {
                    PlayerEvent ev;
                    ev.kind = PlayerEvent::Kind::note;
                    ev.pitch = voices[vi];
                    ev.startBeats = playedBeat;
                    ev.lengthBeats = dur;
                    ev.velocity = juce::jlimit(44, 127, vel + (vi == voices.size() - 1 ? 5 : 0));
                    ev.channel = request.channel;
                    ev.articulation = (sym == 'L') ? "swell" : "staccato";
                    events.push_back(std::move(ev));
                }

                if (sym == 'L') {
                    emitHornSwell(events, playedBeat, dur, request.channel);
                    if (request.brassFalls && turnaroundBar)
                        emitBrassFall(events, playedBeat, dur, request.channel);
                }
            }
        }
    }

    context.dropRestNotes(events);
    std::stable_sort(events.begin(), events.end(), [](const PlayerEvent& a, const PlayerEvent& b) {
        if (std::abs(a.startBeats - b.startBeats) > 1.0e-7)
            return a.startBeats < b.startBeats;
        if (a.kind != b.kind)
            return static_cast<int>(a.kind) < static_cast<int>(b.kind);
        return a.pitch < b.pitch;
    });

    // Enforce mandatory breath gaps (>= 0.15 beats) before subsequent phrase/stab onsets
    if (request.breathGaps) {
        constexpr double kMinBreathGap = 0.15;
        for (std::size_t i = 0; i < events.size(); ++i) {
            if (! events[i].isNote()) continue;
            for (std::size_t j = i + 1; j < events.size(); ++j) {
                if (! events[j].isNote()) continue;
                // Distinct chord hit / onset (> 0.06 beats later)
                if (events[j].startBeats - events[i].startBeats <= 0.06)
                    continue;
                if (events[i].endBeats() > events[j].startBeats - kMinBreathGap) {
                    events[i].lengthBeats = juce::jmax(0.05, events[j].startBeats - events[i].startBeats - kMinBreathGap);
                }
                break;
            }
        }
    }

    return events;
}

} // namespace kantus
