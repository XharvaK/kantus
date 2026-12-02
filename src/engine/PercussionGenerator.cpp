#include "engine/PercussionGenerator.h"

#include "engine/ExemplaLibrary.h"
#include "engine/PhaseWarp.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace kantus {

namespace {

struct PercussionStyleSpec
{
    const char* id;
    const char* name;
    const char* description;
    const char* usulName;
    int lowNote;
    int midNote;
    int highNote;
    int ghostNote;
};

const std::array<PercussionStyleSpec, 6>& builtinPercStyles()
{
    static const std::array<PercussionStyleSpec, 6> table {{
        { "latinConga", "Latin Conga & Clave",
          "Syncopated 3:2 tumbao conga groove with high clave and shaker bed.",
          "clave32", 64, 63, 75, 62 },
        { "worldDarbuka", "MENA Darbuka & Riq",
          "Dum-tek-ka Arabic and Turkish hand-drum cycle with bright riq jingles.",
          "maqsum", 61, 60, 54, 62 },
        { "africanTimeline", "West African Djembe & Bell",
          "12/8 and 4/4 polyrhythmic bell timeline anchored by open djembe slaps.",
          "clave32", 64, 63, 56, 62 },
        { "balkanTapan", "Balkan Tapan & Darbuka",
          "Asymmetric aksak bass-head and rim accent patterns for 7/8, 9/8, and 11/8.",
          "kopanitsa", 61, 60, 54, 62 },
        { "celticBodhran", "Celtic Bodhran & Bones",
          "Tip-and-heel frame-drum lilt built for 6/8 jigs, 3/4 airs, and reels.",
          "devrihindi", 61, 60, 70, 54 },
        { "shakerTambourine", "Studio Shaker & Tambourine",
          "Alternating-hand 16th shaker pocket layered with crisp backbeat tambourine.",
          "duyek", 70, 54, 82, 69 }
    }};
    return table;
}

bool isBuiltinStyle(const juce::String& id)
{
    for (const auto& s : builtinPercStyles())
        if (id == s.id)
            return true;
    return false;
}

const PercussionStyleSpec& styleSpecFor(const juce::String& id)
{
    for (const auto& s : builtinPercStyles())
        if (id == s.id)
            return s;
    return builtinPercStyles().front();
}

struct PieceNoteRole
{
    int gmPitch = 63;
    bool isLow = false;
    bool isMidBackbeat = false;
};

PieceNoteRole mapExemplaPercussionPiece(const juce::String& rawPiece) noexcept
{
    const auto p = rawPiece.trim().toLowerCase();
    // Low bass-head percussion strokes
    if (p == "congabass" || p == "congaopen" || p == "cajonbass" || p == "djembebass"
        || p == "darbukadum" || p == "mirwasdum" || p == "dholbass" || p == "tapanlow"
        || p == "surdo" || p == "dunun" || p == "bodhran" || p == "timpani" || p == "tar")
        return { 64, true, false };

    // Mid-register slap / rim / tek strokes (subject to snare backbeat ducking)
    if (p == "congaslap" || p == "congamute" || p == "bongoHigh" || p == "bongohigh"
        || p == "bongolow" || p == "cajonslap" || p == "djembeslap" || p == "djembetone"
        || p == "darbukatek" || p == "mirwastek" || p == "dholtreble" || p == "tapanhigh"
        || p == "snare" || p == "snarefield" || p == "timbal" || p == "timbale"
        || p == "repinique" || p == "tabl" || p == "framedrum" || p == "bendir")
        return { 62, false, true };

    // Claps / clava / metallic bell / agogo
    if (p == "clap") return { 39, false, true };
    if (p == "clave") return { 75, false, false };
    if (p == "cowbell" || p == "cencerro") return { 56, false, false };
    if (p == "agogo") return { 67, false, false };
    if (p == "tri") return { 81, false, false };
    if (p == "tambourine" || p == "riq" || p == "def" || p == "pandeiro" || p == "tamborim")
        return { 54, false, false };
    if (p == "cabasa") return { 69, false, false };
    if (p == "guiro") return { 73, false, false };
    if (p == "cuica") return { 78, false, false };
    if (p == "castanets") return { 76, false, true };
    return { 70, false, false }; // maracas / shaker / default high pulse
}

bool isBarInFill(const BandContext& context, double barStart, double barLength) noexcept
{
    const double barEnd = barStart + barLength;
    for (const auto& span : context.decisions.fillSpans)
        if (span.endBeat > barStart + 0.05 && span.startBeat < barEnd - 0.05)
            return true;
    return false;
}

bool snareCollidesAtStep(const BandContext& context, int bar, int step16, double straightBeat) noexcept
{
    const auto& map = context.decisions.accentMap;
    if (! map.empty()) {
        const int idx = bar * 16 + juce::jlimit(0, 15, step16);
        if (idx >= 0 && static_cast<std::size_t>(idx) < map.size()
            && map[static_cast<std::size_t>(idx)] == 2)
            return true;
    }
    return context.snareAt(straightBeat, 0.12) >= 0.5f;
}

std::vector<PlayerEvent> renderFromExemplaCard(const ExemplaCard& card,
                                               const PercussionRequest& request,
                                               const BandContext& context)
{
    const double barLength = juce::jmax(0.5, context.beatsPerBar());
    const int numBars = juce::jmax(1, static_cast<int>(std::ceil(context.regionLengthBeats / barLength - 1.0e-6)));
    const double bpm = context.pocket.bpm > 10.0 ? context.pocket.bpm : 120.0;
    const auto pw = PhaseWarp::fromExemplaV2(card.v2);
    const std::uint32_t streamSeed = players::stream(request.seed, players::tag("percussion.ex"));

    std::vector<PlayerEvent> events;
    events.reserve(static_cast<std::size_t>(numBars) * 32);

    for (int bar = 0; bar < numBars; ++bar) {
        if (static_cast<std::size_t>(bar) < context.decisions.layOut.size()
            && context.decisions.layOut[static_cast<std::size_t>(bar)])
            continue;

        const double barStart = static_cast<double>(bar) * barLength;
        if (barStart >= context.regionLengthBeats - 0.01)
            break;

        const int absBar = context.regionStartBar + bar;
        const double energy = context.energyAt(barStart + 0.5 * barLength);
        const bool inFill = isBarInFill(context, barStart, barLength);
        const bool isChorus = BandContext::isChorusLevel(energy);

        const ExemplaPattern* pat = nullptr;
        if (isChorus && ! card.chorus8Bars.empty())
            pat = &card.chorus8Bars[static_cast<std::size_t>(absBar % static_cast<int>(card.chorus8Bars.size()))];
        else if (! isChorus && ! card.verse8Bars.empty())
            pat = &card.verse8Bars[static_cast<std::size_t>(absBar % static_cast<int>(card.verse8Bars.size()))];
        else if ((bar % 4) == 3 && card.hasFill1Bar && request.fills >= 0.25)
            pat = &card.fill1Bar;
        else if (card.hasGrooveB && (isChorus || (bar % 2 == 1 && request.complexity >= 0.6)))
            pat = &card.grooveB;
        else if (card.hasGrooveA)
            pat = &card.grooveA;

        if (pat == nullptr)
            continue;

        const double stepBeats = pat->stepBeats > 0.0 ? pat->stepBeats : 0.25;
        const int stepsInBar = juce::jmax(1, static_cast<int>(std::llround(barLength / stepBeats)));

        for (const auto& track : pat->tracks) {
            if (track.steps.empty())
                continue;

            const auto role = mapExemplaPercussionPiece(track.piece);
            const int nSteps = static_cast<int>(track.steps.size());

            for (int s = 0; s < stepsInBar; ++s) {
                const int level = track.steps[static_cast<std::size_t>(s % nSteps)];
                if (level <= 0)
                    continue;

                const double straightBeat = barStart + static_cast<double>(s) * stepBeats;
                if (straightBeat >= context.regionLengthBeats - 0.01)
                    break;

                if (s > 0 && request.complexity < 0.45 && level <= 5) {
                    const double keep = juce::jlimit(0.20, 0.95, 0.25 + request.complexity * 1.45);
                    if (players::unit(streamSeed, static_cast<std::uint32_t>(absBar),
                                      static_cast<std::uint32_t>(s * 13 + role.gmPitch)) >= keep)
                        continue;
                }

                if (inFill && s > 0 && level < 8)
                    continue;

                const int step16 = juce::jlimit(0, 15, static_cast<int>(std::llround(static_cast<double>(s) * stepBeats * 4.0)));
                const bool snareHit = role.isMidBackbeat && snareCollidesAtStep(context, bar, step16, straightBeat);
                if (snareHit && level <= 6)
                    continue;

                const double warpedBeat = (! pw.lowBpmAnchors.empty())
                                              ? PhaseWarp::warpBeat(straightBeat, barLength, bpm, pw)
                                              : straightBeat;
                const double extraMs = context.residualMs("hat", static_cast<std::int64_t>(absBar) * 32 + s)
                                       * request.humanize;
                const double playedBeat = juce::jmax(0.0, context.performedBeat(warpedBeat, extraMs, request.humanize > 1.0e-9));
                if (playedBeat >= context.regionLengthBeats - 0.01)
                    continue;

                const int handOffset = (s % 2 == 1) ? -5 : 3;
                int vel = 36 + level * 8 + handOffset + juce::roundToInt((request.intensity - 0.5) * 30.0);
                if (snareHit)
                    vel -= 12;
                vel = juce::jlimit(24, 124, vel);

                PlayerEvent ev;
                ev.kind = PlayerEvent::Kind::note;
                ev.pitch = role.gmPitch;
                ev.startBeats = playedBeat;
                ev.lengthBeats = juce::jmin(0.22, stepBeats * 0.85);
                ev.velocity = vel;
                ev.channel = request.channel;
                ev.articulation = role.isLow ? "dum" : (role.isMidBackbeat ? "tek" : "pulse");
                events.push_back(std::move(ev));
            }
        }
    }

    return events;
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

PercussionRequest PercussionGenerator::normalised(const PercussionRequest& request)
{
    PercussionRequest r = request;
    const bool valid = isBuiltinStyle(r.style) || ExemplaLibrary::shared().hasStyle("Percussion", r.style);
    if (! valid)
        r.style = "latinConga";
    r.bars = juce::jlimit(1, 512, r.bars);
    r.complexity = juce::jlimit(0.0, 1.0, r.complexity);
    r.density = juce::jlimit(0.0, 1.0, r.density);
    r.intensity = juce::jlimit(0.0, 1.0, r.intensity);
    r.dynamics = juce::jlimit(0.0, 1.0, r.dynamics);
    r.fills = juce::jlimit(0.0, 1.0, r.fills);
    r.feel = juce::jlimit(-1.0, 1.0, r.feel);
    r.humanize = juce::jlimit(0.0, 1.0, r.humanize);
    r.channel = juce::jlimit(1, 16, r.channel);
    return r;
}

PercussionRequest PercussionGenerator::defaultsForStyle(const juce::String& styleId)
{
    PercussionRequest r;
    const auto n = normalised(PercussionRequest { styleId });
    r.style = n.style;
    r.channel = 10;
    return r;
}

juce::StringArray PercussionGenerator::styleIds()
{
    juce::StringArray ids;
    for (const auto& s : builtinPercStyles())
        ids.add(s.id);
    return ids;
}

juce::String PercussionGenerator::styleDisplayName(const juce::String& styleId)
{
    if (! isBuiltinStyle(styleId))
        if (const auto* card = ExemplaLibrary::shared().findStyle("Percussion", styleId))
            return card->style;
    return styleSpecFor(styleId).name;
}

juce::String PercussionGenerator::styleDescription(const juce::String& styleId)
{
    if (! isBuiltinStyle(styleId))
        if (const auto* card = ExemplaLibrary::shared().findStyle("Percussion", styleId))
            return card->skeleton.isNotEmpty() ? card->skeleton : card->genre + " " + card->style;
    return styleSpecFor(styleId).description;
}

int PercussionGenerator::gmProgramForStyle(const juce::String&)
{
    return 0;
}

juce::var PercussionGenerator::requestToVar(const PercussionRequest& request)
{
    const auto r = normalised(request);
    auto* o = new juce::DynamicObject();
    o->setProperty("style", r.style);
    o->setProperty("bars", r.bars);
    o->setProperty("complexity", r.complexity);
    o->setProperty("density", r.density);
    o->setProperty("intensity", r.intensity);
    o->setProperty("dynamics", r.dynamics);
    o->setProperty("fills", r.fills);
    o->setProperty("usul", r.usul);
    o->setProperty("duckDrums", r.duckDrums);
    o->setProperty("feel", r.feel);
    o->setProperty("humanize", r.humanize);
    o->setProperty("seed", static_cast<juce::int64>(r.seed));
    o->setProperty("channel", r.channel);
    return juce::var(o);
}

PercussionRequest PercussionGenerator::requestFromVar(const juce::var& value)
{
    PercussionRequest d;
    if (! value.isObject())
        return normalised(d);
    d.style = readString(value, "style", d.style);
    d.bars = readInt(value, "bars", d.bars);
    d.complexity = readDouble(value, "complexity", d.complexity);
    d.density = readDouble(value, "density", d.density);
    d.intensity = readDouble(value, "intensity", d.intensity);
    d.dynamics = readDouble(value, "dynamics", d.dynamics);
    d.fills = readDouble(value, "fills", d.fills);
    d.usul = readBool(value, "usul", d.usul);
    d.duckDrums = readBool(value, "duckDrums", d.duckDrums);
    d.feel = readDouble(value, "feel", d.feel);
    d.humanize = readDouble(value, "humanize", d.humanize);
    d.seed = static_cast<juce::uint32>(readInt(value, "seed", static_cast<int>(d.seed)));
    d.channel = readInt(value, "channel", d.channel);
    return normalised(d);
}

std::vector<PlayerEvent> PercussionGenerator::generate(const PercussionRequest& requestIn,
                                                       const BandContext& contextIn)
{
    const auto request = normalised(requestIn);
    BandContext context = contextIn;
    context.normalise();
    if (context.regionLengthBeats <= 1.0e-6)
        return {};

    std::vector<PlayerEvent> events;
    if (! isBuiltinStyle(request.style)) {
        if (const auto* card = ExemplaLibrary::shared().findStyle(
                "Percussion", request.style, contextIn.pocket.beatsPerBar, contextIn.meterDenominator())) {
            events = renderFromExemplaCard(*card, request, context);
        }
    } else {
        const auto& spec = styleSpecFor(request.style);
        const auto table = PhaseWarp::usulTableFor(spec.usulName);
        const double barLength = juce::jmax(0.5, context.beatsPerBar());
        const int numBars = juce::jmax(1, static_cast<int>(std::ceil(context.regionLengthBeats / barLength - 1.0e-6)));
        const double bpm = context.pocket.bpm > 10.0 ? context.pocket.bpm : 120.0;
        const juce::String usulId(spec.usulName);
        const auto pw = (usulId == "kopanitsa" || usulId == "maqsum")
                            ? PhaseWarpProfile {}
                            : PhaseWarp::turkishAksak98();
        const std::uint32_t streamSeed = players::stream(request.seed, players::tag("perc.builtin"));
        const double stepUnit = (context.meterDenominator() == 8) ? 0.5 : 0.25;
        const int cycleLen = usulId == "clave32" ? 16 : juce::jmax(5, static_cast<int>(std::llround(barLength / stepUnit)));

        for (int bar = 0; bar < numBars; ++bar) {
            if (static_cast<std::size_t>(bar) < context.decisions.layOut.size()
                && context.decisions.layOut[static_cast<std::size_t>(bar)])
                continue;

            const double barStart = static_cast<double>(bar) * barLength;
            const int absBar = context.regionStartBar + bar;
            const bool inFill = isBarInFill(context, barStart, barLength);

            for (const auto& u : table) {
                const int step = u.step % cycleLen;
                const double straightBeat = barStart + static_cast<double>(step) * stepUnit;
                if (straightBeat >= barStart + barLength - 0.01 || straightBeat >= context.regionLengthBeats - 0.01)
                    break;

                if (request.duckDrums && inFill && step > 0 && u.stroke == UsulStroke::ka)
                    continue;

                if ((request.complexity < 0.4 || request.density < 0.3) && step > 0 && u.stroke == UsulStroke::ka)
                    continue;

                int pitch = spec.midNote;
                juce::String art = "tek";
                if (u.stroke == UsulStroke::dum) { pitch = spec.lowNote; art = "dum"; }
                else if (u.stroke == UsulStroke::bell) { pitch = spec.highNote; art = "bell"; }
                else if (u.stroke == UsulStroke::ka) { pitch = spec.ghostNote; art = "ka"; }

                const double warpedBeat = (! pw.lowBpmAnchors.empty() && context.pocket.beatsPerBar == 9)
                                              ? PhaseWarp::warpBeat(straightBeat, barLength, bpm, pw)
                                              : straightBeat;
                const double extraMs = context.residualMs("hat", static_cast<std::int64_t>(absBar) * 32 + step) * request.humanize;
                const double playedBeat = juce::jmax(0.0, context.performedBeat(warpedBeat, extraMs, request.humanize > 1.0e-9));
                if (playedBeat >= context.regionLengthBeats - 0.01)
                    continue;

                const int baseU = request.usul ? u.velMean : 84;
                const int vel = juce::jlimit(28, 124,
                    baseU + juce::roundToInt((request.intensity - 0.5) * 28.0));

                PlayerEvent ev;
                ev.kind = PlayerEvent::Kind::note;
                ev.pitch = pitch;
                ev.startBeats = playedBeat;
                ev.lengthBeats = juce::jmin(0.20, stepUnit * 0.85);
                ev.velocity = vel;
                ev.channel = request.channel;
                ev.articulation = art;
                events.push_back(std::move(ev));
            }

            // Light continuous shaker/riq 8th pulse scaled cleanly by complexity
            if (request.complexity >= 0.45) {
                const int pulseSteps = juce::jmax(1, static_cast<int>(std::llround(barLength * 2.0)));
                for (int p = 0; p < pulseSteps; ++p) {
                    const double sb = barStart + static_cast<double>(p) * 0.5;
                    if (sb >= context.regionLengthBeats - 0.01)
                        break;
                    if (players::unit(streamSeed, static_cast<std::uint32_t>(absBar), static_cast<std::uint32_t>(p + 7)) > request.complexity + 0.2)
                        continue;
                    PlayerEvent sh;
                    sh.kind = PlayerEvent::Kind::note;
                    sh.pitch = spec.highNote;
                    sh.startBeats = juce::jmax(0.0, context.performedBeat(sb, 0.0, request.humanize > 1.0e-9));
                    sh.lengthBeats = 0.16;
                    sh.velocity = juce::jlimit(32, 92, 52 + ((p % 2 == 0) ? 10 : -8) + juce::roundToInt(request.intensity * 18.0));
                    sh.channel = request.channel;
                    sh.articulation = "shaker";
                    events.push_back(std::move(sh));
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
    return events;
}

} // namespace kantus
