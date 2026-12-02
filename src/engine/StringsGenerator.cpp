#include "engine/StringsGenerator.h"

#include "engine/ExemplaLibrary.h"
#include "engine/PhaseWarp.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace kantus {

namespace {

struct StringsStyleSpec
{
    const char* id;
    const char* name;
    const char* description;
    int gmProgram;
    double defaultPizzicato;
    double defaultSwell;
    bool soloCello;
    const char* cell; // 16 steps: H long hold, Q quarter pulse, E eighth pizzicato, . rest
};

const std::array<StringsStyleSpec, 5>& builtinStringsStyles()
{
    static const std::array<StringsStyleSpec, 5> table {{
        { "chamberQuartet", "Chamber Quartet",
          "Intimate 4-part SATB string quartet with classical part-writing and gentle swells.",
          40, 0.0, 0.55, false, "H.......H......." },
        { "popStringPad", "Pop String Ensemble",
          "Warm modern studio string ensemble pad that blooms across choruses.",
          48, 0.0, 0.65, false, "H..............."},
        { "cinematicSwell", "Cinematic Swell",
          "Broad symphonic crescendo arches with expressive CC11/CC1 bow blooms.",
          48, 0.0, 0.90, false, "H.......Q......." },
        { "pizzicatoBed", "Pizzicato Bed",
          "Dry plucked chamber bed locked cleanly to the chord grid.",
          45, 0.95, 0.15, false, "E.E.E.E.E.E.E.E." },
        { "celloSolo", "Lyrical Cello Solo",
          "Expressive baritone cello counter-line and octave sustain anchor.",
          42, 0.0, 0.75, true, "H.......Q...Q..." }
    }};
    return table;
}

bool isBuiltinStyle(const juce::String& id)
{
    for (const auto& s : builtinStringsStyles())
        if (id == s.id)
            return true;
    return false;
}

const StringsStyleSpec& styleSpecFor(const juce::String& id)
{
    for (const auto& s : builtinStringsStyles())
        if (id == s.id)
            return s;
    return builtinStringsStyles().front();
}

int closestInRange(int pc, int target, int low, int high) noexcept
{
    const int npc = ((pc % 12) + 12) % 12;
    int best = juce::jlimit(low, high, 48 + npc);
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

struct SatbVoicing
{
    std::array<int, 4> voices; // 0 Cello, 1 Viola, 2 Violin II, 3 Violin I
};

std::vector<SatbVoicing> buildSatbCandidates(const ChordSpan& chord, int lowFloor)
{
    const int rootPc = ((chord.rootPc % 12) + 12) % 12;
    const int thirdSemi = chord.third() >= 0 ? chord.third() : 7;
    const int thirdPc = (rootPc + thirdSemi) % 12;
    const int fifthPc = (rootPc + chord.fifth()) % 12;
    const int seventhSemi = chord.seventh();
    const int colorPc = (seventhSemi > 0) ? ((rootPc + seventhSemi) % 12) : rootPc;

    const int bassFloor = juce::jlimit(36, 55, lowFloor);
    const std::array<int, 3> topPcs { thirdPc, fifthPc, colorPc };
    const std::array<std::array<int, 3>, 6> perms {{
        {{ 0, 1, 2 }}, {{ 0, 2, 1 }}, {{ 1, 0, 2 }},
        {{ 1, 2, 0 }}, {{ 2, 0, 1 }}, {{ 2, 1, 0 }}
    }};

    std::vector<SatbVoicing> cands;
    for (int celloAnchor : { bassFloor + 4, bassFloor + 12 }) {
        const int cello = closestInRange(chord.anchorPc(), celloAnchor, bassFloor, 60);
        for (const auto& p : perms) {
            const int viola = closestInRange(topPcs[static_cast<std::size_t>(p[0])], cello + 7, cello + 3, 72);
            const int v2 = closestInRange(topPcs[static_cast<std::size_t>(p[1])], viola + 5, viola + 2, 79);
            const int v1 = closestInRange(topPcs[static_cast<std::size_t>(p[2])], v2 + 5, v2 + 2, 86);
            if (cello < viola && viola < v2 && v2 < v1 && (v1 - cello) <= 34)
                cands.push_back({ { cello, viola, v2, v1 } });
        }
    }

    if (cands.empty()) {
        const int r = closestInRange(rootPc, juce::jmax(48, bassFloor), bassFloor, 60);
        cands.push_back({ { r, r + 7, r + 12, r + 16 } });
    }
    return cands;
}

double satbTransitionCost(const SatbVoicing& a, const SatbVoicing& b) noexcept
{
    double cost = 0.0;
    for (std::size_t v = 0; v < 4; ++v)
        cost += static_cast<double>(std::abs(b.voices[v] - a.voices[v]));

    // Penalize parallel fifths (7) and parallel octaves/unisons (0) across voice pairs
    for (std::size_t i = 0; i < 4; ++i) {
        for (std::size_t j = i + 1; j < 4; ++j) {
            const int ivA = ((a.voices[j] - a.voices[i]) % 12 + 12) % 12;
            const int ivB = ((b.voices[j] - b.voices[i]) % 12 + 12) % 12;
            const int moveA = b.voices[i] - a.voices[i];
            const int moveB = b.voices[j] - a.voices[j];
            if (moveA != 0 && moveB != 0 && (moveA * moveB) > 0) {
                if ((ivA == 7 && ivB == 7) || (ivA == 0 && ivB == 0))
                    cost += 24.0;
            }
        }
    }
    return cost;
}

struct PhraseSatb
{
    double startBeat = 0.0;
    double endBeat = 4.0;
    SatbVoicing voicing;
};

std::vector<PhraseSatb> solveStringsPhraseSatb(const BandContext& context,
                                               double winStart,
                                               double winEnd,
                                               int lowFloor)
{
    std::vector<ChordSpan> spans;
    for (const auto& c : context.chords) {
        if (c.noChord) continue;
        if (c.endBeat <= winStart + 0.02 || c.startBeat >= winEnd - 0.02) continue;
        spans.push_back(c);
    }
    if (spans.empty())
        return {};

    std::vector<std::vector<SatbVoicing>> cands(spans.size());
    for (std::size_t t = 0; t < spans.size(); ++t)
        cands[t] = buildSatbCandidates(spans[t], lowFloor);

    const std::size_t N = spans.size();
    std::vector<std::vector<double>> dpCost(N);
    std::vector<std::vector<int>> dpPrev(N);

    dpCost[0].resize(cands[0].size(), 0.0);
    dpPrev[0].resize(cands[0].size(), -1);
    for (std::size_t j = 0; j < cands[0].size(); ++j)
        dpCost[0][j] = std::abs(cands[0][j].voices[3] - 74) * 0.3;

    for (std::size_t t = 1; t < N; ++t) {
        dpCost[t].assign(cands[t].size(), 1.0e12);
        dpPrev[t].assign(cands[t].size(), 0);
        for (std::size_t j = 0; j < cands[t].size(); ++j) {
            for (std::size_t i = 0; i < cands[t - 1].size(); ++i) {
                const double total = dpCost[t - 1][i] + satbTransitionCost(cands[t - 1][i], cands[t][j]);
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

    std::vector<PhraseSatb> out(N);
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

const SatbVoicing* lookupSatb(const std::vector<PhraseSatb>& solved, double beat) noexcept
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

void emitBowSwell(std::vector<PlayerEvent>& events,
                  double startBeat,
                  double durBeats,
                  double swellAmount,
                  int channel,
                  double regionLength)
{
    if (swellAmount <= 0.05 || durBeats < 0.75)
        return;

    const int steps = juce::jlimit(3, 8, static_cast<int>(std::floor(durBeats * 2.0)));
    for (int i = 0; i <= steps; ++i) {
        const double frac = static_cast<double>(i) / static_cast<double>(steps);
        const double b = startBeat + frac * durBeats * 0.92;
        if (b >= regionLength - 0.01)
            break;

        const double arch = std::sin(frac * juce::MathConstants<double>::pi);
        const int cc11 = juce::jlimit(48, 127,
            juce::roundToInt(74.0 + (arch - 0.35) * 48.0 * swellAmount));
        const int cc1 = juce::jlimit(20, 115,
            juce::roundToInt(36.0 + arch * 54.0 * swellAmount));

        PlayerEvent ev11;
        ev11.kind = PlayerEvent::Kind::controller;
        ev11.pitch = 11;
        ev11.value = cc11;
        ev11.startBeats = b;
        ev11.lengthBeats = 0.0;
        ev11.velocity = 0;
        ev11.channel = channel;
        events.push_back(std::move(ev11));

        PlayerEvent ev1;
        ev1.kind = PlayerEvent::Kind::controller;
        ev1.pitch = 1;
        ev1.value = cc1;
        ev1.startBeats = b;
        ev1.lengthBeats = 0.0;
        ev1.velocity = 0;
        ev1.channel = channel;
        events.push_back(std::move(ev1));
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

std::vector<int> StringsGenerator::satbVoicingFor(const ChordSpan& chord, int lowFloor)
{
    const auto cands = buildSatbCandidates(chord, lowFloor);
    const auto& v = cands.front().voices;
    return { v[0], v[1], v[2], v[3] };
}

StringsRequest StringsGenerator::normalised(const StringsRequest& request)
{
    StringsRequest r = request;
    const bool valid = isBuiltinStyle(r.style) || ExemplaLibrary::shared().hasStyle("Strings", r.style);
    if (! valid)
        r.style = "popStringPad";
    r.bars = juce::jlimit(1, 512, r.bars);
    r.complexity = juce::jlimit(0.0, 1.0, r.complexity);
    r.intensity = juce::jlimit(0.0, 1.0, r.intensity);
    r.dynamics = juce::jlimit(0.0, 1.0, r.dynamics);
    r.swell = juce::jlimit(0.0, 1.0, r.swell);
    r.pizzicato = juce::jlimit(0.0, 1.0, r.pizzicato);
    r.feel = juce::jlimit(-1.0, 1.0, r.feel);
    r.humanize = juce::jlimit(0.0, 1.0, r.humanize);
    r.channel = juce::jlimit(1, 16, r.channel);
    return r;
}

StringsRequest StringsGenerator::defaultsForStyle(const juce::String& styleId)
{
    StringsRequest r;
    const auto n = normalised(StringsRequest { styleId });
    r.style = n.style;
    if (isBuiltinStyle(r.style)) {
        const auto& spec = styleSpecFor(r.style);
        r.pizzicato = spec.defaultPizzicato;
        r.swell = spec.defaultSwell;
    }
    return r;
}

juce::StringArray StringsGenerator::styleIds()
{
    juce::StringArray ids;
    for (const auto& s : builtinStringsStyles())
        ids.add(s.id);
    return ids;
}

juce::String StringsGenerator::styleDisplayName(const juce::String& styleId)
{
    if (! isBuiltinStyle(styleId))
        if (const auto* card = ExemplaLibrary::shared().findStyle("Strings", styleId))
            return card->style;
    return styleSpecFor(styleId).name;
}

juce::String StringsGenerator::styleDescription(const juce::String& styleId)
{
    if (! isBuiltinStyle(styleId))
        if (const auto* card = ExemplaLibrary::shared().findStyle("Strings", styleId))
            return card->skeleton.isNotEmpty() ? card->skeleton : card->genre + " " + card->style;
    return styleSpecFor(styleId).description;
}

int StringsGenerator::gmProgramForStyle(const juce::String& styleId)
{
    if (! isBuiltinStyle(styleId)) {
        const auto s = styleId.toLowerCase();
        if (s.contains("pizz") || s.contains("ostinato"))
            return 45;
        if (s.contains("cello") || s.contains("chamber"))
            return 42;
        if (s.contains("solo") || s.contains("violin") || s.contains("fiddle"))
            return 40;
        return 48;
    }
    return styleSpecFor(styleId).gmProgram;
}

juce::var StringsGenerator::requestToVar(const StringsRequest& request)
{
    const auto r = normalised(request);
    auto* o = new juce::DynamicObject();
    o->setProperty("style", r.style);
    o->setProperty("bars", r.bars);
    o->setProperty("complexity", r.complexity);
    o->setProperty("intensity", r.intensity);
    o->setProperty("dynamics", r.dynamics);
    o->setProperty("swell", r.swell);
    o->setProperty("pizzicato", r.pizzicato);
    o->setProperty("followChords", r.followChords);
    o->setProperty("feel", r.feel);
    o->setProperty("humanize", r.humanize);
    o->setProperty("seed", static_cast<juce::int64>(r.seed));
    o->setProperty("channel", r.channel);
    return juce::var(o);
}

StringsRequest StringsGenerator::requestFromVar(const juce::var& value)
{
    StringsRequest d;
    if (! value.isObject())
        return normalised(d);
    d.style = readString(value, "style", d.style);
    d.bars = readInt(value, "bars", d.bars);
    d.complexity = readDouble(value, "complexity", d.complexity);
    d.intensity = readDouble(value, "intensity", d.intensity);
    d.dynamics = readDouble(value, "dynamics", d.dynamics);
    d.swell = readDouble(value, "swell", d.swell);
    d.pizzicato = readDouble(value, "pizzicato", d.pizzicato);
    d.followChords = readBool(value, "followChords", d.followChords);
    d.feel = readDouble(value, "feel", d.feel);
    d.humanize = readDouble(value, "humanize", d.humanize);
    d.seed = static_cast<juce::uint32>(readInt(value, "seed", static_cast<int>(d.seed)));
    d.channel = readInt(value, "channel", d.channel);
    return normalised(d);
}

std::vector<PlayerEvent> StringsGenerator::generate(const StringsRequest& requestIn,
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
                                  ? ExemplaLibrary::shared().findStyle("Strings", request.style,
                                                                       contextIn.pocket.beatsPerBar,
                                                                       contextIn.meterDenominator())
                                  : nullptr;

    const double barLength = juce::jmax(0.5, context.beatsPerBar());
    const int numBars = juce::jmax(1, static_cast<int>(std::ceil(context.regionLengthBeats / barLength - 1.0e-6)));
    const double bpm = context.pocket.bpm > 10.0 ? context.pocket.bpm : 120.0;
    const auto pw = (card != nullptr) ? PhaseWarp::fromExemplaV2(card->v2) : PhaseWarpProfile {};
    const int bassFloor = 48; // register clearance above Bass player
    const bool isPizz = (request.pizzicato >= 0.55)
                        || (card != nullptr && (card->style.containsIgnoreCase("pizz") || card->style.containsIgnoreCase("ostinato")));

    std::vector<PlayerEvent> events;
    events.reserve(static_cast<std::size_t>(numBars) * 20);

    std::vector<PhraseSatb> phraseSatb;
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
            phraseSatb = solveStringsPhraseSatb(context, wStart, wEnd, bassFloor);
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
            else if ((bar % 4) == 3 && card->hasTurnaround)
                pat = &card->turnaround;
            else if (card->hasVerseCell2 && (isChorus || (bar % 2 == 1 && request.complexity >= 0.5)))
                pat = &card->verseCell2;
            else if (card->hasVerseCell1)
                pat = &card->verseCell1;

            if (pat == nullptr)
                continue;

            const ExemplaPatternTrack* strTrack = nullptr;
            const ExemplaPatternTrack* velTrack = nullptr;
            for (const auto& t : pat->tracks) {
                if (t.piece.startsWithIgnoreCase("strings") && t.isSymbolic() && strTrack == nullptr)
                    strTrack = &t;
                else if (t.piece.equalsIgnoreCase("stringsVel"))
                    velTrack = &t;
            }
            if (strTrack == nullptr || strTrack->tokens.empty())
                continue;

            const double stepBeats = pat->stepBeats > 0.0 ? pat->stepBeats : 0.25;
            const int stepsInBar = juce::jmax(1, static_cast<int>(std::llround(barLength / stepBeats)));
            const int nPat = static_cast<int>(strTrack->tokens.size());
            const bool monoTag = strTrack->tag.equalsIgnoreCase("mono");
            const bool open5Tag = strTrack->tag.equalsIgnoreCase("open5");

            for (int s = 0; s < stepsInBar; ++s) {
                const int srcIdx = s % nPat;
                const auto& tok = strTrack->tokens[static_cast<std::size_t>(srcIdx)];
                if (tok == "." || tok == "~")
                    continue;

                const double straightBeat = barStart + static_cast<double>(s) * stepBeats;
                if (straightBeat >= context.regionLengthBeats - 0.01)
                    break;

                const auto& chord = context.chordAt(straightBeat);
                if (chord.noChord)
                    continue;

                const auto* satb = lookupSatb(phraseSatb, straightBeat);
                std::vector<int> voices = satb != nullptr
                                              ? std::vector<int>(satb->voices.begin(), satb->voices.end())
                                              : satbVoicingFor(chord, bassFloor);
                if (monoTag)
                    voices = { voices.back() };
                else if (open5Tag)
                    voices = { voices[0], voices[1], voices[3] };

                int spanSteps = 1;
                for (int look = s + 1; look < stepsInBar; ++look) {
                    if (strTrack->tokens[static_cast<std::size_t>(look % nPat)] != "~")
                        break;
                    ++spanSteps;
                }
                double noteLen = isPizz ? 0.16 : juce::jmax(0.18, static_cast<double>(spanSteps) * stepBeats * (inFill ? 0.85 : 0.96));
                noteLen = juce::jmin(noteLen, context.regionLengthBeats - straightBeat);

                const int lv = (velTrack != nullptr && ! velTrack->steps.empty())
                                   ? juce::jmax(1, velTrack->steps[static_cast<std::size_t>(srcIdx % static_cast<int>(velTrack->steps.size()))])
                                   : 5;
                const int baseVel = juce::jlimit(34, 118,
                    36 + lv * 8 + juce::roundToInt((request.intensity - 0.5) * 26.0 + (energy - 0.5) * 16.0));

                const double warpedBeat = (! pw.lowBpmAnchors.empty())
                                              ? PhaseWarp::warpBeat(straightBeat, barLength, bpm, pw)
                                              : straightBeat;
                const double extraMs = context.residualMs("keys", static_cast<std::int64_t>(absBar) * 32 + s) * request.humanize;
                const double playedBeat = juce::jmax(0.0, context.performedBeat(warpedBeat, extraMs, request.humanize > 1.0e-9));
                if (playedBeat >= context.regionLengthBeats - 0.01)
                    continue;

                const juce::String art = isPizz ? "pizzicato" : "sustain";
                for (std::size_t vi = 0; vi < voices.size(); ++vi) {
                    PlayerEvent ev;
                    ev.kind = PlayerEvent::Kind::note;
                    ev.pitch = voices[vi];
                    ev.startBeats = playedBeat;
                    ev.lengthBeats = juce::jmin(noteLen, juce::jmax(0.05, context.regionLengthBeats - playedBeat));
                    ev.velocity = juce::jlimit(32, 120, baseVel + (vi == voices.size() - 1 ? 4 : 0));
                    ev.channel = request.channel;
                    ev.articulation = art;
                    events.push_back(std::move(ev));
                }

                if (! isPizz)
                    emitBowSwell(events, playedBeat, noteLen, request.swell, request.channel, context.regionLengthBeats);
            }
        } else {
            const auto& spec = styleSpecFor(request.style);
            const double stepBeats = 0.25;
            const int stepsInBar = juce::jmax(1, static_cast<int>(std::llround(barLength / stepBeats)));

            // Emit sustained chord events across each harmonic span in the bar for smooth bowed styles
            if (! isPizz && ! spec.soloCello) {
                const auto& chord = context.chordAt(barStart + 0.01);
                if (! chord.noChord) {
                    const auto* satb = lookupSatb(phraseSatb, barStart + 0.01);
                    const auto voices = satb != nullptr
                                            ? std::vector<int>(satb->voices.begin(), satb->voices.end())
                                            : satbVoicingFor(chord, bassFloor);
                    const double extraMs = context.residualMs("keys", static_cast<std::int64_t>(absBar) * 32) * request.humanize;
                    const double playedBeat = juce::jmax(0.0, context.performedBeat(barStart, extraMs, request.humanize > 1.0e-9));
                    const double noteLen = juce::jmin(barLength * (inFill ? 0.86 : 0.96), juce::jmax(0.1, context.regionLengthBeats - playedBeat));
                    const int baseVel = juce::jlimit(36, 114,
                        66 + juce::roundToInt((request.intensity - 0.5) * 30.0 + (energy - 0.5) * 18.0));

                    for (std::size_t vi = 0; vi < voices.size(); ++vi) {
                        PlayerEvent ev;
                        ev.kind = PlayerEvent::Kind::note;
                        ev.pitch = voices[vi];
                        ev.startBeats = playedBeat;
                        ev.lengthBeats = noteLen;
                        ev.velocity = juce::jlimit(34, 118, baseVel + (vi == 3 ? 5 : 0));
                        ev.channel = request.channel;
                        ev.articulation = "sustain";
                        events.push_back(std::move(ev));
                    }
                    emitBowSwell(events, playedBeat, noteLen, request.swell, request.channel, context.regionLengthBeats);
                }
            } else {
                for (int s = 0; s < stepsInBar; ++s) {
                    const char sym = spec.cell[s % 16];
                    if (sym == '.')
                        continue;

                    const double straightBeat = barStart + static_cast<double>(s) * stepBeats;
                    if (straightBeat >= context.regionLengthBeats - 0.01)
                        break;

                    const auto& chord = context.chordAt(straightBeat);
                    if (chord.noChord)
                        continue;

                    const auto* satb = lookupSatb(phraseSatb, straightBeat);
                    const auto voices = satb != nullptr
                                            ? std::vector<int>(satb->voices.begin(), satb->voices.end())
                                            : satbVoicingFor(chord, bassFloor);
                    const double extraMs = context.residualMs("keys", static_cast<std::int64_t>(absBar) * 32 + s) * request.humanize;
                    const double playedBeat = juce::jmax(0.0, context.performedBeat(straightBeat, extraMs, request.humanize > 1.0e-9));
                    if (playedBeat >= context.regionLengthBeats - 0.01)
                        continue;

                    const int vel = juce::jlimit(38, 116,
                        74 + ((s % 4 == 0) ? 10 : 0) + juce::roundToInt((request.intensity - 0.5) * 26.0 + (energy - 0.5) * 14.0));

                    if (spec.soloCello) {
                        const int celloPitch = voices[0] - (voices[0] >= 54 ? 12 : 0);
                        const double dur = juce::jmin(sym == 'H' ? 1.85 : 0.90, context.regionLengthBeats - playedBeat);
                        PlayerEvent ev;
                        ev.kind = PlayerEvent::Kind::note;
                        ev.pitch = juce::jlimit(36, 62, celloPitch);
                        ev.startBeats = playedBeat;
                        ev.lengthBeats = dur;
                        ev.velocity = vel;
                        ev.channel = request.channel;
                        ev.articulation = "sustain";
                        events.push_back(std::move(ev));
                        emitBowSwell(events, playedBeat, dur, request.swell, request.channel, context.regionLengthBeats);
                    } else {
                        for (int p : voices) {
                            PlayerEvent ev;
                            ev.kind = PlayerEvent::Kind::note;
                            ev.pitch = p;
                            ev.startBeats = playedBeat;
                            ev.lengthBeats = juce::jmin(0.16, context.regionLengthBeats - playedBeat);
                            ev.velocity = vel;
                            ev.channel = request.channel;
                            ev.articulation = "pizzicato";
                            events.push_back(std::move(ev));
                        }
                    }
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

    // Prevent overlapping notes on identical pitch
    for (std::size_t i = 0; i < events.size(); ++i) {
        if (! events[i].isNote()) continue;
        for (std::size_t j = i + 1; j < events.size(); ++j) {
            if (! events[j].isNote() || events[j].pitch != events[i].pitch) continue;
            if (events[j].startBeats >= events[i].endBeats() - 0.005) break;
            events[i].lengthBeats = juce::jmax(0.05, events[j].startBeats - events[i].startBeats - 0.02);
            break;
        }
    }

    return events;
}

} // namespace kantus
