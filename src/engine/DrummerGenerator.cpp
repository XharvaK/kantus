#include "engine/DrummerGenerator.h"

#include "engine/DrumFillPlan.h"
#include "engine/DrumGrooveEngine.h"
#include "engine/DrumMap.h"
#include "engine/ExemplaLibrary.h"
#include "engine/GrooveStats.h"
#include "engine/PhaseWarp.h"
#include "engine/StrongBeats.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numeric>
#include <set>
#include <tuple>
#include <utility>
#include <vector>

namespace kantus {

namespace {

// ---------------------------------------------------------------------------
// Kit notes and small numeric helpers. Draws come from BandContext.h
// (players::unit, normal and stream), keyed by musical coordinates.
// ---------------------------------------------------------------------------

constexpr int kKickPitch = 36;
constexpr int kSnarePitch = 38;
constexpr int kClapPitch = 39;
constexpr int kTomLowPitch = 43;
constexpr int kTomMidPitch = 47;
constexpr int kTomHighPitch = 50;
constexpr int kDrumChannel = 10;
constexpr int kControllerPitch = 4;
constexpr int kTicksPerBeat = 480;
constexpr double kEpsilon = 1e-6;
constexpr double kLimbWindowMs = 15.0;
constexpr double kReboundWindowMs = 120.0;
constexpr double kDriftShare = 0.7;

/** Receipt of the last generate() call on this thread, for inspect and tests. */
thread_local DrummerGenerationInfo gLastGenerationInfo;

double clamp01 (double value) noexcept
{
    return juce::jlimit (0.0, 1.0, value);
}

bool sameGrid (double a, double b) noexcept
{
    return std::abs (a - b) < kEpsilon;
}

bool containsPosition (const std::vector<double>& positions, double value) noexcept
{
    for (double position : positions)
        if (sameGrid (position, value))
            return true;

    return false;
}

/** Position inside its beat, in beats: 0 on the beat, 0.25 on the e, 0.5 on the and. */
double fractionOf (double position) noexcept
{
    return position - std::floor (position + kEpsilon);
}

bool isOffbeatEighth (double positionInBar) noexcept
{
    const double index = positionInBar * 2.0;
    const auto rounded = std::llround (index);

    return std::abs (index - static_cast<double> (rounded)) < kEpsilon
           && (rounded % 2) != 0;
}

/** Position in 1/480 beat ticks inside the bar, the slot coordinate of every draw. */
int slotTickOf (double positionInBar) noexcept
{
    return static_cast<int> (std::llround (positionInBar * static_cast<double> (kTicksPerBeat)));
}

/** Intensity is effort, never track volume. It moves velocity and ornament density. */
int intensityShift (double intensity, double amount) noexcept
{
    return juce::roundToInt ((intensity - 0.5) * 30.0 * amount);
}

// ---------------------------------------------------------------------------
// Style vocabulary. Every timing figure is in beats of the written bar.
// ---------------------------------------------------------------------------

std::vector<double> eAndASlots()
{
    return { 0.25, 0.75, 1.25, 1.75, 2.25, 2.75, 3.25, 3.75 };
}

std::vector<double> offBeatSixteenths()
{
    return { 0.25, 0.5, 0.75, 1.25, 1.5, 1.75, 2.25, 2.5, 2.75, 3.25, 3.5, 3.75 };
}

/** N3: the key a bar's groove skeleton draws use. An anchor bar keys by its section figure, so the anchor
    bars of one section repeat their figure; every other bar keys by its absolute bar, as before. */
std::uint32_t skeletonDrawKey (const std::vector<PhraseBar>& plan, const BandContext& context, int bar) noexcept
{
    if (bar >= 0 && static_cast<std::size_t> (bar) < plan.size()
        && plan[static_cast<std::size_t> (bar)].role == PhraseRole::anchor)
        return plan[static_cast<std::size_t> (bar)].figureKey;

    return static_cast<std::uint32_t> (context.regionStartBar + bar);
}

struct StyleProfile
{
    juce::String id;

    std::vector<double> kick;
    std::vector<double> kickVariation;
    std::vector<double> snare;
    std::vector<double> snareComp;
    std::vector<double> ghostSlots;
    std::vector<double> hatAccents;

    int hatSubdivision = 2;            // hits per beat, 1 quarter, 2 eighths, 4 sixteenths
    bool ridePattern = false;
    bool clapBackbeat = false;
    bool offbeatHatsOnly = false;
    bool allowSixteenthHats = true;
    bool weightedGhosts = false;       // rock and funk weight the ghosts by 16th position
    bool tripletFills = false;         // shuffle and jazz fills use the 1/12 beat grid
    bool fallback = false;             // true when the style has no profile and rock answered
    bool openOffbeatHats = false;      // A3-07: every offbeat eighth is an open hat
    bool clapWithSnare = false;        // A3-07: a clap layers every backbeat snare
    bool rideOnOffbeats = false;       // A3-07: a ride marks every offbeat eighth
    bool hatRolls = false;             // A3-07: a hat roll closes the last window of each bar
    int hatRollRate = 32;              // notes per quarter: 24 or 32
    double hatRollWindow = 0.5;        // beats the roll spans: 0.25 or 0.5
    int hatRollDelta = 24;             // v_i = v0 + delta * i / n

    int kickVelocity = 110;
    int snareVelocity = 104;
    int hatAccentVelocity = 86;
    int hatNormalVelocity = 68;
    int rideAccentVelocity = 84;
    int rideNormalVelocity = 66;
    int clapVelocity = 104;

    double accentGap = 32.0;           // corpus accent to ghost gap, before the Dynamics scale
    double ghostBase = 0.4;            // ghost probability before Ghost Amount
    double compChance = 0.0;
    double openHatChance = 0.25;
    double velocityCorrelation = 0.6;
    double humanizeScale = 1.0;        // electronic is a programmed style and keeps a fifth
};

StyleProfile makeRock()
{
    StyleProfile s;
    s.id = "rock";
    s.kick = { 0.0, 2.0 };
    s.kickVariation = { 0.0, 1.5, 2.5 };
    s.snare = { 1.0, 3.0 };
    s.ghostSlots = offBeatSixteenths();
    s.hatAccents = { 0.0, 1.0, 2.0, 3.0 };
    s.weightedGhosts = true;
    s.kickVelocity = 110;
    s.snareVelocity = 104;
    s.hatAccentVelocity = 86;
    s.hatNormalVelocity = 68;
    s.accentGap = 70.0;
    s.ghostBase = 0.40;
    s.openHatChance = 0.25;
    return s;
}

StyleProfile makePop()
{
    StyleProfile s;
    s.id = "pop";
    s.kick = { 0.0, 2.0 };
    s.kickVariation = { 0.0, 1.5, 2.0 };
    s.snare = { 1.0, 3.0 };
    s.ghostSlots = eAndASlots();
    s.ghostSlots.insert (s.ghostSlots.end(), { 1.5, 2.5, 3.5 });
    s.hatAccents = { 0.5, 1.5, 2.5, 3.5 };   // pop hats push the off-beats
    s.kickVelocity = 106;
    s.snareVelocity = 100;
    s.hatAccentVelocity = 88;
    s.hatNormalVelocity = 64;
    s.accentGap = 66.0;
    s.ghostBase = 0.35;
    s.openHatChance = 0.35;
    s.velocityCorrelation = 0.4;
    return s;
}

StyleProfile makeFunk()
{
    StyleProfile s;
    s.id = "funk";
    s.kick = { 0.0, 1.75, 2.5 };
    s.kickVariation = { 0.0, 0.75, 1.75, 3.25 };
    s.snare = { 1.0, 3.0 };
    s.snareComp = { 2.25 };
    s.ghostSlots = offBeatSixteenths();
    s.hatAccents = { 0.0, 1.5, 2.5, 3.0 };
    s.hatSubdivision = 4;
    s.weightedGhosts = true;
    s.kickVelocity = 108;
    s.snareVelocity = 100;
    s.hatAccentVelocity = 82;
    s.hatNormalVelocity = 58;
    s.accentGap = 74.0;
    s.ghostBase = 0.55;
    s.compChance = 0.5;
    s.openHatChance = 0.2;
    s.velocityCorrelation = 0.3;
    return s;
}

StyleProfile makeJazz()
{
    StyleProfile s;
    s.id = "jazz";
    s.kick = { 0.0, 1.0, 2.0, 3.0 };   // feathered
    s.snareComp = { 1.6667, 2.6667, 3.6667 };
    s.ghostSlots = { 1.3333, 2.3333 };
    s.hatAccents = { 0.0, 2.0 };
    s.ridePattern = true;
    s.allowSixteenthHats = false;
    s.tripletFills = true;
    s.kickVelocity = 58;
    s.snareVelocity = 96;
    s.rideAccentVelocity = 82;
    s.rideNormalVelocity = 64;
    s.hatNormalVelocity = 66;
    s.accentGap = 64.0;
    s.ghostBase = 0.45;
    s.compChance = 0.5;
    s.velocityCorrelation = 0.9;
    s.openHatChance = 0.0;
    return s;
}

StyleProfile makeBallad()
{
    StyleProfile s;
    s.id = "ballad";
    s.kick = { 0.0, 2.0 };
    s.kickVariation = { 0.0, 2.5 };
    s.snare = { 1.0, 3.0 };
    s.ghostSlots = eAndASlots();
    s.ghostSlots.insert (s.ghostSlots.end(), { 1.5, 3.5 });
    s.hatAccents = { 0.0, 2.0 };
    s.hatSubdivision = 1;
    s.allowSixteenthHats = false;
    s.kickVelocity = 96;
    s.snareVelocity = 92;
    s.hatAccentVelocity = 70;
    s.hatNormalVelocity = 58;
    s.accentGap = 66.0;
    s.ghostBase = 0.22;
    s.openHatChance = 0.30;
    s.velocityCorrelation = 0.5;
    return s;
}

StyleProfile makePunk()
{
    StyleProfile s;
    s.id = "punk";
    s.kick = { 0.0, 1.0, 2.0, 3.0 };
    s.kickVariation = { 0.0, 2.0, 3.5 };
    s.snare = { 1.0, 3.0 };
    s.ghostSlots = { 3.5 };
    s.hatAccents = { 0.0, 0.5, 1.0, 1.5, 2.0, 2.5, 3.0, 3.5 };
    s.allowSixteenthHats = false;
    s.kickVelocity = 114;
    s.snareVelocity = 96;              // with the corpus gap, ghosts land in 22..42
    s.hatAccentVelocity = 92;
    s.hatNormalVelocity = 84;
    s.accentGap = 60.0;
    s.ghostBase = 0.12;
    s.openHatChance = 0.05;
    s.velocityCorrelation = 0.2;
    return s;
}

StyleProfile makeElectronic()
{
    StyleProfile s;
    s.id = "electronic";
    s.kick = { 0.0, 1.0, 2.0, 3.0 };
    s.kickVariation = { 0.0, 1.0, 2.0, 3.0, 3.5 };
    s.clapBackbeat = true;
    s.hatAccents = { 0.5, 1.5, 2.5, 3.5 };
    s.offbeatHatsOnly = true;
    s.allowSixteenthHats = false;
    s.kickVelocity = 116;
    s.clapVelocity = 104;
    s.hatAccentVelocity = 88;
    s.hatNormalVelocity = 72;
    s.accentGap = 56.0;
    s.ghostBase = 0.10;
    s.openHatChance = 0.5;
    s.velocityCorrelation = 0.0;
    s.humanizeScale = 0.2;
    return s;
}

StyleProfile makeGospel()
{
    // Gospel: 16th hats, heavy ghost snares, a kick that pushes the and of 2 and the 4.
    StyleProfile s;
    s.id = "gospel";
    s.kick = { 0.0, 2.5 };
    s.kickVariation = { 0.0, 1.75, 2.5, 3.5 };
    s.snare = { 1.0, 3.0 };
    s.snareComp = { 2.75 };
    s.ghostSlots = offBeatSixteenths();
    s.hatAccents = { 0.0, 1.5, 2.0, 3.5 };
    s.hatSubdivision = 4;
    s.weightedGhosts = true;
    s.kickVelocity = 112;
    s.snareVelocity = 104;
    s.hatAccentVelocity = 84;
    s.hatNormalVelocity = 60;
    s.accentGap = 72.0;
    s.ghostBase = 0.50;
    s.compChance = 0.45;
    s.openHatChance = 0.30;
    s.velocityCorrelation = 0.5;
    return s;
}

StyleProfile makeBlues()
{
    // Blues shuffle: even 8th hats here, the band swing bends them into the shuffle.
    StyleProfile s;
    s.id = "blues";
    s.kick = { 0.0, 2.0 };
    s.kickVariation = { 0.0, 1.5, 2.5 };
    s.snare = { 1.0, 3.0 };
    s.snareComp = { 2.5 };
    s.ghostSlots = eAndASlots();
    s.hatAccents = { 0.5, 1.5, 2.5, 3.5 };
    s.hatSubdivision = 2;
    s.allowSixteenthHats = false;
    s.tripletFills = true;
    s.kickVelocity = 106;
    s.snareVelocity = 100;
    s.hatAccentVelocity = 86;
    s.hatNormalVelocity = 66;
    s.accentGap = 70.0;
    s.ghostBase = 0.35;
    s.compChance = 0.6;
    s.openHatChance = 0.15;
    s.velocityCorrelation = 0.6;
    return s;
}

StyleProfile makeSoul()
{
    StyleProfile s;
    s.id = "soul";
    s.kick = { 0.0, 1.5, 2.5 };
    s.kickVariation = { 0.0, 2.0, 3.5 };
    s.snare = { 1.0, 3.0 };
    s.snareComp = { 2.25 };
    s.ghostSlots = offBeatSixteenths();
    s.hatAccents = { 0.0, 2.0 };
    s.kickVelocity = 104;
    s.snareVelocity = 100;
    s.hatAccentVelocity = 84;
    s.hatNormalVelocity = 62;
    s.accentGap = 66.0;
    s.ghostBase = 0.40;
    s.compChance = 0.4;
    s.openHatChance = 0.35;
    s.velocityCorrelation = 0.5;
    return s;
}

StyleProfile makeHipHop()
{
    StyleProfile s;
    s.id = "hiphop";
    s.kick = { 0.0, 2.5 };
    s.kickVariation = { 0.0, 1.5, 3.5 };
    s.snare = { 1.0, 3.0 };
    s.ghostSlots = eAndASlots();
    s.hatAccents = { 0.0, 2.0 };
    s.allowSixteenthHats = false;
    s.kickVelocity = 112;
    s.snareVelocity = 104;
    s.hatAccentVelocity = 86;
    s.hatNormalVelocity = 62;
    s.accentGap = 60.0;
    s.ghostBase = 0.30;
    s.openHatChance = 0.20;
    s.velocityCorrelation = 0.3;
    return s;
}

StyleProfile makeLatin()
{
    // Afrocuban: the tumbao kick, clave comps and offbeat hat accents.
    StyleProfile s;
    s.id = "latin";
    s.kick = { 0.0, 2.5 };
    s.kickVariation = { 0.0, 1.5 };
    s.snare = { 1.0, 3.0 };
    s.snareComp = { 1.5, 3.5 };
    s.ghostSlots = { 1.25, 2.25, 3.25 };
    s.hatAccents = { 0.5, 1.5, 2.5, 3.5 };
    s.allowSixteenthHats = false;
    s.kickVelocity = 104;
    s.snareVelocity = 98;
    s.hatAccentVelocity = 80;
    s.hatNormalVelocity = 62;
    s.accentGap = 64.0;
    s.ghostBase = 0.40;
    s.compChance = 0.6;
    s.openHatChance = 0.20;
    s.velocityCorrelation = 0.4;
    return s;
}

StyleProfile makeReggae()
{
    // One drop: the snare lands on beat 2, the hats push the offbeats.
    StyleProfile s;
    s.id = "reggae";
    s.kick = { 0.0, 2.0 };
    s.snare = { 2.0 };
    s.ghostSlots = { 1.5, 3.5 };
    s.hatAccents = { 0.5, 1.5, 2.5, 3.5 };
    s.allowSixteenthHats = false;
    s.kickVelocity = 108;
    s.snareVelocity = 96;
    s.hatAccentVelocity = 86;
    s.hatNormalVelocity = 60;
    s.accentGap = 60.0;
    s.ghostBase = 0.15;
    s.openHatChance = 0.10;
    s.velocityCorrelation = 0.2;
    return s;
}

StyleProfile makeCountry()
{
    StyleProfile s;
    s.id = "country";
    s.kick = { 0.0, 2.0 };
    s.kickVariation = { 0.0, 1.5, 2.5 };
    s.snare = { 1.0, 3.0 };
    s.ghostSlots = eAndASlots();
    s.hatAccents = { 0.0, 1.0, 2.0, 3.0 };
    s.kickVelocity = 104;
    s.snareVelocity = 98;
    s.hatAccentVelocity = 84;
    s.hatNormalVelocity = 64;
    s.accentGap = 64.0;
    s.ghostBase = 0.30;
    s.openHatChance = 0.20;
    s.velocityCorrelation = 0.5;
    return s;
}

StyleProfile makeShuffle()
{
    // Shuffle: even written eighths, the band swing bends them into the triplet lilt.
    StyleProfile s;
    s.id = "shuffle";
    s.kick = { 0.0, 2.0 };
    s.kickVariation = { 0.0, 1.5, 2.5 };
    s.snare = { 1.0, 3.0 };
    s.ghostSlots = eAndASlots();
    s.hatAccents = { 0.5, 1.5, 2.5, 3.5 };
    s.allowSixteenthHats = false;
    s.tripletFills = true;
    s.kickVelocity = 102;
    s.snareVelocity = 98;
    s.hatAccentVelocity = 84;
    s.hatNormalVelocity = 64;
    s.accentGap = 68.0;
    s.ghostBase = 0.34;
    s.compChance = 0.25;
    s.openHatChance = 0.15;
    s.velocityCorrelation = 0.6;
    return s;
}

StyleProfile makeHalfTimeRock()
{
    // Half time rock: the backbeat lands on beat 3 and the hats hold the eighths.
    StyleProfile s;
    s.id = "halftimerock";
    s.kick = { 0.0, 2.5 };
    s.kickVariation = { 0.0, 3.0 };
    s.snare = { 2.0 };
    s.ghostSlots = eAndASlots();
    s.hatAccents = { 0.0, 2.0 };
    s.allowSixteenthHats = false;
    s.kickVelocity = 112;
    s.snareVelocity = 106;
    s.hatAccentVelocity = 86;
    s.hatNormalVelocity = 66;
    s.accentGap = 72.0;
    s.ghostBase = 0.25;
    s.openHatChance = 0.20;
    s.velocityCorrelation = 0.5;
    return s;
}

StyleProfile makeMotown()
{
    // Motown: a pushing four, the kick on the and of 1 and the and of 2.
    StyleProfile s;
    s.id = "motown";
    s.kick = { 0.0, 1.5, 2.5 };
    s.kickVariation = { 0.0, 2.0, 3.5 };
    s.snare = { 1.0, 3.0 };
    s.snareComp = { 2.25 };
    s.ghostSlots = offBeatSixteenths();
    s.hatAccents = { 0.0, 1.5, 2.0, 3.5 };
    s.hatSubdivision = 2;
    s.allowSixteenthHats = false;
    s.kickVelocity = 106;
    s.snareVelocity = 102;
    s.hatAccentVelocity = 86;
    s.hatNormalVelocity = 66;
    s.accentGap = 66.0;
    s.ghostBase = 0.36;
    s.compChance = 0.4;
    s.openHatChance = 0.30;
    s.velocityCorrelation = 0.55;
    return s;
}

StyleProfile makeNeoSoul()
{
    // Neo soul: 16th hats, a broken kick and a comp on the and of 2.
    StyleProfile s;
    s.id = "neosoul";
    s.kick = { 0.0, 1.5, 2.5, 3.25 };
    s.kickVariation = { 0.0, 2.0, 3.5 };
    s.snare = { 1.0, 3.0 };
    s.snareComp = { 2.5 };
    s.ghostSlots = offBeatSixteenths();
    s.hatAccents = { 0.0, 2.0 };
    s.hatSubdivision = 4;
    s.weightedGhosts = true;
    s.kickVelocity = 100;
    s.snareVelocity = 96;
    s.hatAccentVelocity = 78;
    s.hatNormalVelocity = 58;
    s.accentGap = 64.0;
    s.ghostBase = 0.50;
    s.compChance = 0.35;
    s.openHatChance = 0.25;
    s.velocityCorrelation = 0.5;
    return s;
}

StyleProfile makeBossa()
{
    // Bossa: the surdo on the beat and the and of 2, a clave comp, soft 8th hats.
    StyleProfile s;
    s.id = "bossa";
    s.kick = { 0.0, 2.5 };
    s.kickVariation = { 0.0, 2.0 };
    s.snare = { 1.0, 3.0 };
    s.snareComp = { 1.5, 3.0 };
    s.ghostSlots = { 1.25, 2.25, 3.25 };
    s.hatAccents = { 0.5, 1.5, 2.5, 3.5 };
    s.allowSixteenthHats = false;
    s.kickVelocity = 96;
    s.snareVelocity = 90;
    s.hatAccentVelocity = 76;
    s.hatNormalVelocity = 58;
    s.accentGap = 60.0;
    s.ghostBase = 0.30;
    s.compChance = 0.6;
    s.openHatChance = 0.10;
    s.velocityCorrelation = 0.45;
    return s;
}

StyleProfile makeSamba()
{
    // Samba: a 16th hat feel, the surdo answers and the agogo comps.
    StyleProfile s;
    s.id = "samba";
    s.kick = { 0.0, 1.5, 2.5 };
    s.kickVariation = { 0.0, 2.0, 3.5 };
    s.snare = { 1.0, 3.0 };
    s.snareComp = { 1.5, 2.5 };
    s.ghostSlots = offBeatSixteenths();
    s.hatAccents = { 0.0, 1.0, 2.0, 3.0 };
    s.hatSubdivision = 4;
    s.weightedGhosts = true;
    s.kickVelocity = 104;
    s.snareVelocity = 96;
    s.hatAccentVelocity = 82;
    s.hatNormalVelocity = 60;
    s.accentGap = 62.0;
    s.ghostBase = 0.45;
    s.compChance = 0.5;
    s.openHatChance = 0.15;
    s.velocityCorrelation = 0.45;
    return s;
}

StyleProfile makeHouse()
{
    // A3-07: four on the floor, an open hat on every offbeat eighth and a clap on 2 and 4.
    StyleProfile s;
    s.id = "house";
    s.kick = { 0.0, 1.0, 2.0, 3.0 };
    s.kickVariation = { 0.0, 1.0, 2.0, 3.0 };
    s.clapBackbeat = true;
    s.hatAccents = { 0.5, 1.5, 2.5, 3.5 };
    s.hatSubdivision = 2;
    s.offbeatHatsOnly = true;
    s.openOffbeatHats = true;
    s.allowSixteenthHats = false;
    s.kickVelocity = 118;
    s.snareVelocity = 104;
    s.clapVelocity = 108;
    s.hatAccentVelocity = 84;
    s.hatNormalVelocity = 70;
    s.accentGap = 56.0;
    s.ghostBase = 0.05;
    s.openHatChance = 0.0;
    s.velocityCorrelation = 0.0;
    s.humanizeScale = 0.5;
    return s;
}

StyleProfile makeTechno()
{
    // A3-07: as house, with rides on the offbeats and 16th hats on top.
    StyleProfile s = makeHouse();
    s.id = "techno";
    s.offbeatHatsOnly = false;
    s.hatSubdivision = 4;
    s.allowSixteenthHats = true;
    s.rideOnOffbeats = true;
    s.rideAccentVelocity = 82;
    s.rideNormalVelocity = 70;
    s.hatAccentVelocity = 82;
    s.hatNormalVelocity = 64;
    return s;
}

StyleProfile makeTrap()
{
    // A3-07: a half time snare on beat 3, sparse 808 kicks and a hat roll in each bar.
    StyleProfile s;
    s.id = "trap";
    s.kick = { 0.0, 0.75, 2.5, 3.5 };
    s.kickVariation = { 0.0, 1.5, 2.5, 3.25 };
    s.snare = { 2.0 };
    s.clapWithSnare = true;
    s.hatAccents = { 0.0, 1.0, 2.0, 3.0 };
    s.hatSubdivision = 4;
    s.allowSixteenthHats = true;
    s.hatRolls = true;
    s.hatRollWindow = 0.5;
    s.hatRollRate = 32;
    s.kickVelocity = 118;
    s.snareVelocity = 104;
    s.clapVelocity = 102;
    s.hatAccentVelocity = 76;
    s.hatNormalVelocity = 62;
    s.accentGap = 56.0;
    s.ghostBase = 0.05;
    s.openHatChance = 0.1;
    s.velocityCorrelation = 0.1;
    s.humanizeScale = 0.25;
    return s;
}

StyleProfile makeBoomBap()
{
    // A3-07: a 16th swing pocket with a lazy kick and a snare on 2 and 4. The swing
    // amount itself comes from the region's swing value (style default 0.3, UNVERIFIED).
    StyleProfile s;
    s.id = "boombap";
    s.kick = { 0.0, 2.5, 3.5 };
    s.kickVariation = { 0.0, 1.5, 2.5 };
    s.snare = { 1.0, 3.0 };
    s.snareComp = { 2.75 };
    s.ghostSlots = eAndASlots();
    s.hatAccents = { 0.0, 2.0 };
    s.hatSubdivision = 2;
    s.allowSixteenthHats = false;
    s.kickVelocity = 112;
    s.snareVelocity = 104;
    s.hatAccentVelocity = 84;
    s.hatNormalVelocity = 64;
    s.accentGap = 62.0;
    s.ghostBase = 0.30;
    s.compChance = 0.35;
    s.openHatChance = 0.12;
    s.velocityCorrelation = 0.4;
    s.humanizeScale = 0.8;
    return s;
}

StyleProfile makeUkGarage()
{
    // A3-07: a 2 step kick and snare with swung 16th hats and a clap on the backbeat.
    StyleProfile s;
    s.id = "ukgarage";
    s.kick = { 0.0, 2.5 };
    s.kickVariation = { 0.0, 1.5, 3.5 };
    s.snare = { 1.0, 3.0 };
    s.clapWithSnare = true;
    s.hatAccents = { 0.5, 1.5, 2.5, 3.5 };
    s.hatSubdivision = 4;
    s.allowSixteenthHats = true;
    s.kickVelocity = 112;
    s.snareVelocity = 100;
    s.clapVelocity = 100;
    s.hatAccentVelocity = 80;
    s.hatNormalVelocity = 60;
    s.accentGap = 60.0;
    s.ghostBase = 0.18;
    s.openHatChance = 0.1;
    s.velocityCorrelation = 0.2;
    s.humanizeScale = 0.7;
    return s;
}

StyleProfile makeDrumAndBass()
{
    // A3-07: a breakbeat written at 170 BPM, kick on the and of 2 and 16th hats.
    StyleProfile s;
    s.id = "drumandbass";
    s.kick = { 0.0, 1.5, 2.75 };
    s.kickVariation = { 0.0, 2.5, 3.25 };
    s.snare = { 1.0, 3.0 };
    s.snareComp = { 2.5 };
    s.ghostSlots = eAndASlots();
    s.hatAccents = { 0.0, 1.5, 2.0, 3.5 };
    s.hatSubdivision = 4;
    s.allowSixteenthHats = true;
    s.kickVelocity = 116;
    s.snareVelocity = 104;
    s.hatAccentVelocity = 82;
    s.hatNormalVelocity = 62;
    s.accentGap = 60.0;
    s.ghostBase = 0.15;
    s.compChance = 0.3;
    s.openHatChance = 0.08;
    s.velocityCorrelation = 0.2;
    s.humanizeScale = 0.4;
    return s;
}

StyleProfile makeElectro()
{
    // A3-07: an 808 electro break, kick on 1 and the and of 2, claps on 2 and 4.
    StyleProfile s;
    s.id = "electro";
    s.kick = { 0.0, 1.5, 2.5 };
    s.kickVariation = { 0.0, 2.5, 3.5 };
    s.snare = { 1.0, 3.0 };
    s.clapWithSnare = true;
    s.hatAccents = { 0.0, 2.0 };
    s.hatSubdivision = 4;
    s.allowSixteenthHats = true;
    s.kickVelocity = 114;
    s.snareVelocity = 102;
    s.clapVelocity = 104;
    s.hatAccentVelocity = 84;
    s.hatNormalVelocity = 64;
    s.accentGap = 58.0;
    s.ghostBase = 0.10;
    s.openHatChance = 0.2;
    s.velocityCorrelation = 0.1;
    s.humanizeScale = 0.4;
    return s;
}

StyleProfile makeLoFi()
{
    // A3-07 and A3-05: a dusty boom bap pocket with softer velocities.
    StyleProfile s = makeBoomBap();
    s.id = "lofi";
    s.kickVelocity = 100;
    s.snareVelocity = 94;
    s.hatAccentVelocity = 72;
    s.hatNormalVelocity = 54;
    s.humanizeScale = 1.4;
    return s;
}

StyleProfile makeMinimal()
{
    // A3-07 and A3-05: four on the floor with one clap and a single offbeat hat.
    StyleProfile s = makeHouse();
    s.id = "minimal";
    s.kickVariation = { 0.0, 1.0, 2.0, 3.0 };
    s.hatAccentVelocity = 78;
    s.hatNormalVelocity = 64;
    s.openOffbeatHats = true;
    s.humanizeScale = 0.3;
    return s;
}

StyleProfile makeTurkishPop()
{
    // K-03: a straight Turkish pop feel with a strong davul like downbeat and a snare on
    // the aksak backbeat. The odd meter layer places every accent on the group starts.
    // Velocities are UNVERIFIED starting values, to be reviewed by the Owner by ear.
    StyleProfile s;
    s.id = "turkishpop";
    s.kick = { 0.0, 2.0 };
    s.kickVariation = { 0.0, 1.5, 2.5 };
    s.snare = { 1.0, 3.0 };
    s.ghostSlots = eAndASlots();
    s.hatAccents = { 0.0, 1.0, 2.0, 3.0 };
    s.kickVelocity = 112;
    s.snareVelocity = 106;
    s.hatAccentVelocity = 88;
    s.hatNormalVelocity = 66;
    s.accentGap = 72.0;
    s.ghostBase = 0.35;
    s.compChance = 0.2;
    s.openHatChance = 0.15;
    s.velocityCorrelation = 0.4;
    return s;
}

StyleProfile makeAfrobeat()
{
    StyleProfile s;
    s.id = "afrobeat";
    s.kick = { 0.0, 1.5, 2.75 };
    s.kickVariation = { 0.0, 0.75, 1.5, 2.75, 3.5 };
    s.snare = { 1.0, 3.0 };
    s.snareComp = { 0.75, 1.75, 2.25, 3.75 };
    s.ghostSlots = offBeatSixteenths();
    s.hatAccents = { 0.0, 0.75, 1.5, 2.25, 3.0 };
    s.hatSubdivision = 4;
    s.allowSixteenthHats = true;
    s.weightedGhosts = true;
    s.kickVelocity = 108;
    s.snareVelocity = 100;
    s.hatAccentVelocity = 84;
    s.hatNormalVelocity = 62;
    s.accentGap = 64.0;
    s.ghostBase = 0.45;
    s.compChance = 0.55;
    s.openHatChance = 0.25;
    s.velocityCorrelation = 0.45;
    return s;
}

StyleProfile makeDisco()
{
    StyleProfile s;
    s.id = "disco";
    s.kick = { 0.0, 1.0, 2.0, 3.0 };
    s.kickVariation = { 0.0, 1.0, 2.0, 3.0, 3.75 };
    s.snare = { 1.0, 3.0 };
    s.clapWithSnare = true;
    s.ghostSlots = eAndASlots();
    s.hatAccents = { 0.5, 1.5, 2.5, 3.5 };
    s.hatSubdivision = 4;
    s.openOffbeatHats = true;
    s.allowSixteenthHats = true;
    s.kickVelocity = 114;
    s.snareVelocity = 104;
    s.clapVelocity = 96;
    s.hatAccentVelocity = 86;
    s.hatNormalVelocity = 66;
    s.accentGap = 58.0;
    s.ghostBase = 0.15;
    s.openHatChance = 0.35;
    s.velocityCorrelation = 0.2;
    return s;
}

StyleProfile styleProfileFor (const juce::String& styleName)
{
    auto id = styleName.trim().toLowerCase();
    id.retainCharacters ("abcdefghijklmnopqrstuvwxyz0123456789");

    if (id == "dnb")
        id = "drumandbass";

    if (id == "pop")        return makePop();
    if (id == "funk")       return makeFunk();
    if (id == "jazz")       return makeJazz();
    if (id == "ballad")     return makeBallad();
    if (id == "punk")       return makePunk();
    if (id == "electronic") return makeElectronic();
    if (id == "house")      return makeHouse();
    if (id == "techno")     return makeTechno();
    if (id == "trap")       return makeTrap();
    if (id == "boombap")    return makeBoomBap();
    if (id == "ukgarage")   return makeUkGarage();
    if (id == "drumandbass") return makeDrumAndBass();
    if (id == "electro")    return makeElectro();
    if (id == "lofi")       return makeLoFi();
    if (id == "minimal")    return makeMinimal();
    if (id == "turkishpop") return makeTurkishPop();
    if (id == "afrobeat")   return makeAfrobeat();
    if (id == "disco")      return makeDisco();
    if (id == "gospel")     return makeGospel();
    if (id == "blues")      return makeBlues();
    if (id == "soul")       return makeSoul();
    if (id == "hiphop")     return makeHipHop();
    if (id == "latin")      return makeLatin();
    if (id == "reggae")     return makeReggae();
    if (id == "country")    return makeCountry();
    if (id == "shuffle")    return makeShuffle();
    if (id == "halftimerock") return makeHalfTimeRock();
    if (id == "motown")     return makeMotown();
    if (id == "neosoul")    return makeNeoSoul();
    if (id == "bossa")      return makeBossa();
    if (id == "samba")      return makeSamba();
    if (id == "rock")       return makeRock();

    auto fallback = makeRock();
    fallback.fallback = true;
    return fallback;
}

// ---------------------------------------------------------------------------
// Events before timing, velocity clamping and materialisation.
// ---------------------------------------------------------------------------

struct RawHit
{
    DrumPiece piece = DrumPiece::kick;
    int pitch = kKickPitch;
    double beat = 0.0;          // straight output beats until the performance pass
    double length = 0.25;
    int velocity = 100;
    bool swingable = true;
    bool fill = false;
    int hand = -1;              // 0 right, 1 left, -1 foot or a piece with no hand
    juce::String articulation;
};

struct FillSpan
{
    int bar = 0;                // groove bar that holds the fill
    double startOut = 0.0;      // output beats
    double lengthOut = 0.0;
    double stepOut = 0.5;       // output beats between fill hits
    bool heavy = false;
    bool phraseEnd = true;
    FillTier tier = FillTier::phrase;                          // N7B4: from the shared fill plan
    TransitionDirection direction = TransitionDirection::hold;
    int beats = 0;              // N7B4: the planned length in quarter beats
};

enum class FillShape
{
    snareBuild,
    descend,
    kickSnare,
    tomGroove
};

const char* fillShapeName (FillShape shape) noexcept
{
    switch (shape)
    {
        case FillShape::snareBuild: return "snareBuild";
        case FillShape::descend:    return "descend";
        case FillShape::kickSnare:  return "kickSnare";
        case FillShape::tomGroove:  return "tomGroove";
    }

    return "snareBuild";
}

double timeScaleFor (const DrummerRequest& request) noexcept
{
    // Half time wins when both flags are set.
    if (request.halfTime)   return 2.0;
    if (request.doubleTime) return 0.5;
    return 1.0;
}

int grooveBarsFor (const DrummerRequest& request) noexcept
{
    const double barLength = static_cast<double> (request.beatsPerBar);
    const double totalBeats = static_cast<double> (request.bars) * barLength;
    const double outputBarLength = barLength * timeScaleFor (request);

    return std::max (1, static_cast<int> (std::ceil (totalBeats / outputBarLength - kEpsilon)));
}

/** R20 I5: one complexity tier is a quarter of the 0..1 range. */
constexpr double kComplexityTier = 0.25;

bool barLaysOut (const BandContext& context, int bar) noexcept
{
    return bar >= 0 && static_cast<std::size_t> (bar) < context.decisions.layOut.size()
        && context.decisions.layOut[static_cast<std::size_t> (bar)];
}

/** The complexity the drummer plays in a bar: one tier lower when the bass or the keys
    own the fill there, so the drummer leaves room without a hard mute. */
double complexityForBar (const BandContext& context, int bar, double complexity) noexcept
{
    if (bar < 0 || bar >= static_cast<int> (context.decisions.fillOwner.size()))
        return complexity;

    const auto owner = context.decisions.fillOwner[static_cast<std::size_t> (bar)];

    if (owner == FillOwner::bass || owner == FillOwner::keys)
        return juce::jlimit (0.0, 1.0, complexity - kComplexityTier);

    return complexity;
}

int hatSubdivisionFor (const StyleProfile& style, double complexity, bool thin) noexcept
{
    int subdivision = style.hatSubdivision;

    // A3-07: an explicit low Hat Complexity thins a busy hat line.
    if (thin && complexity < 0.34 && subdivision > 2)
        subdivision = 2;

    if (style.allowSixteenthHats && complexity > 0.62)
        subdivision = std::max (subdivision, 4);

    if (subdivision == 1 && complexity > 0.7)
        subdivision = 2;

    return subdivision;
}

/** A3-07: a per piece complexity, or the global value when the key is -1. */
double pieceComplexity (double pieceValue, double global) noexcept
{
    return pieceValue >= 0.0 ? clamp01 (pieceValue) : global;
}

int gapUnits (const StyleProfile& style, double dynamics) noexcept
{
    return juce::roundToInt (style.accentGap * (0.8 + 0.2 * clamp01 (dynamics)));
}

/** Moeller contour for a closed hat: strong, weak, medium, weak on sixteenths; strong, weak on eighths. */
int hatContour (int subdivision, double position) noexcept
{
    const double fraction = fractionOf (position);
    int offset = 0;

    if (subdivision == 4)
    {
        if (sameGrid (fraction, 0.0))       offset = 14;
        else if (sameGrid (fraction, 0.25)) offset = -12;
        else if (sameGrid (fraction, 0.5))  offset = 2;
        else if (sameGrid (fraction, 0.75)) offset = -10;
    }
    else if (subdivision == 2)
    {
        if (sameGrid (fraction, 0.0))       offset = 10;
        else if (sameGrid (fraction, 0.5))  offset = -8;
    }

    // Beat one of the bar lands a little stronger.
    if (sameGrid (position, 0.0))
        offset += 4;

    return offset;
}

/** UNVERIFIED: brush taps sit under the stick backbeat by this many velocity units. */
constexpr int kBrushTapSoften = 10;

/** R20 DR9: brush taps replace the stick snare; auto chooses brushes for a ballad. */
bool brushUsesTaps (const DrummerRequest& request, const StyleProfile& style)
{
    return request.brushMode == "taps"
           || (request.brushMode == "auto" && style.id == "ballad");
}

/** R20 DR9: a brush sweep runs under the taps; auto adds it for a ballad only. */
bool brushUsesSweeps (const DrummerRequest& request, const StyleProfile& style)
{
    return request.brushMode == "sweep"
           || (request.brushMode == "auto" && style.id == "ballad");
}

/** Ghost likelihood by 16th position: a 1.0, e 0.8 and and 0.6 for rock and funk. */
double ghostWeight (const StyleProfile& style, double position) noexcept
{
    if (! style.weightedGhosts)
        return isOffbeatEighth (position) ? 1.0 : 0.7;

    const double fraction = fractionOf (position);

    if (sameGrid (fraction, 0.75)) return 1.0;   // a
    if (sameGrid (fraction, 0.25)) return 0.8;   // e
    if (sameGrid (fraction, 0.5))  return 0.6;   // and

    return 0.7;
}

/** Anticipation kicks on the e and a are softer, offbeat eighth kicks a little softer. */
int kickVelocityAt (const StyleProfile& style, const DrummerRequest& request, double position) noexcept
{
    const bool onBeat = sameGrid (fractionOf (position), 0.0);
    int velocity = style.kickVelocity + intensityShift (request.intensity, onBeat ? 1.0 : 0.75);

    const double fraction = fractionOf (position);

    if (sameGrid (fraction, 0.25) || sameGrid (fraction, 0.75))
        velocity -= 14;
    else if (sameGrid (fraction, 0.5))
        velocity -= 7;

    return velocity;
}

// ---------------------------------------------------------------------------
// Skeleton.
// ---------------------------------------------------------------------------

/** K1.5: one followed onset that may carry a kick in this bar, in groove beats of the bar. */
struct FollowedKick
{
    double position = 0.0;
    float weight = 0.0f;
    strongbeats::KickSlot slot = strongbeats::KickSlot::none;
};

void appendSkeleton (std::vector<RawHit>& hits,
                     const DrummerRequest& request,
                     const StyleProfile& style,
                     const BandContext& context,
                     const std::vector<PhraseBar>& plan,
                     int grooveBars)
{
    const double barLength = static_cast<double> (request.beatsPerBar);
    const double scale = timeScaleFor (request);
    const bool fourFour = request.beatsPerBar == 4;
    const bool brushTaps = brushUsesTaps (request, style);
    const int snareAccent = (brushTaps ? style.snareVelocity - kBrushTapSoften : style.snareVelocity)
                            + intensityShift (request.intensity, 1.0);
    const auto liftStream = players::stream (request.seed, players::tag ("drum.lift"));
    const auto compStream = players::stream (request.seed, players::tag ("drum.comp"));
    const auto openStream = players::stream (request.seed, players::tag ("drum.open"));
    const auto hatStream = players::stream (request.seed, players::tag ("drum.hatVariation"));

    // W0-2 (A5): one chord-stab crash per 4-bar phrase at most, tracked by absolute phrase.
    std::vector<std::uint32_t> stabbedPhrases;

    auto add = [&hits, scale] (DrumPiece piece, int pitch, double grooveBeat, double grooveLength,
                               int velocity, const char* articulation, bool swingable)
    {
        RawHit hit;
        hit.piece = piece;
        hit.pitch = pitch;
        hit.beat = grooveBeat * scale;
        hit.length = grooveLength * scale;
        hit.velocity = velocity;
        hit.swingable = swingable;
        hit.articulation = articulation;
        hits.push_back (hit);
    };

    for (int bar = 0; bar < grooveBars; ++bar)
    {
        if (barLaysOut (context, bar))
            continue;

        const double barStart = static_cast<double> (bar) * barLength;
        const bool variationBar = (bar % 2) == 1;
        const auto absBar = static_cast<std::uint32_t> (context.regionStartBar + bar);
        const auto drawBar = skeletonDrawKey (plan, context, bar);
        const double barComplexity = complexityForBar (context, bar, request.complexity);
        const double kickComplexity = pieceComplexity (request.kickComplexity, barComplexity);
        const double snareComplexity = pieceComplexity (request.snareComplexity, barComplexity);
        const double hatComplexity = pieceComplexity (request.hatComplexity, barComplexity);
        const int denom = context.meterDenominator();
        const bool compoundSixEight = denom == 8 && context.pocket.beatsPerBar == 6;
        const bool compoundTwelveEight = denom == 8 && context.pocket.beatsPerBar == 12;
        const bool threeFour = denom == 4 && context.pocket.beatsPerBar == 3;
        const int subdivision = (compoundSixEight || compoundTwelveEight)
                                    ? 2
                                    : hatSubdivisionFor (style, hatComplexity, request.hatComplexity >= 0.0);
        const double hatStep = 1.0 / static_cast<double> (subdivision);

        // Kick: two-bar variation, with dedicated 3/4, 6/8 and 12/8 skeletons.
        // A3-07: an explicit Kick Complexity under 0.5 thins the variation bar to the main
        // figure; -1 keeps the shipped two-bar variation.
        const bool thinKicks = request.kickComplexity >= 0.0 && request.kickComplexity < 0.5;
        std::vector<double> kicks = (variationBar && ! thinKicks) ? style.kickVariation : style.kick;

        if (kicks.empty())
            kicks = style.kick;

        if (compoundSixEight)
        {
            kicks = (variationBar && ! thinKicks && kickComplexity >= 0.4)
                        ? std::vector<double> { 0.0, 1.0 }
                        : std::vector<double> { 0.0 };
        }
        else if (compoundTwelveEight)
        {
            kicks = (variationBar && ! thinKicks && kickComplexity >= 0.4)
                        ? std::vector<double> { 0.0, 2.5, 3.0, 5.5 }
                        : std::vector<double> { 0.0, 3.0 };
        }
        else if (threeFour)
        {
            kicks = (variationBar && ! thinKicks && kickComplexity >= 0.45)
                        ? std::vector<double> { 0.0, 2.5 }
                        : std::vector<double> { 0.0 };
        }
        else if (! fourFour)
        {
            kicks.clear();
            kicks.push_back (0.0);

            if (barLength >= 4.0)
                kicks.push_back (std::floor (barLength * 0.5));
        }

        // Snare backbeat. Compound 6/8 and 12/8 place snare on dotted-quarter backbeats; 3/4 avoids beat 1 collision.
        // Read before Follow, so a followed kick never sits in a snare's window.
        std::vector<double> backbeats = style.snare;

        if (compoundSixEight)
        {
            backbeats = { 1.5 };
        }
        else if (compoundTwelveEight)
        {
            backbeats = { 1.5, 4.5 };
        }
        else if (threeFour)
        {
            backbeats = { 1.0 };
        }
        else if (! fourFour)
        {
            backbeats.clear();

            if (barLength >= 3.0)
                backbeats.push_back (1.0);

            if (barLength >= 2.0)
                backbeats.push_back (barLength - 1.0);
        }

        std::vector<double> snareSpots = backbeats;
        snareSpots.insert (snareSpots.end(), style.snareComp.begin(), style.snareComp.end());

        // Follow Track alignment: continuous blend between style kicks and followed onsets,
        // plus chord-stab cymbal/snare accents driven by followStrength.
        const double followStr = clamp01 (request.followStrength);
        if (! context.followRhythm.empty() && followStr > 0.0)
        {
            const auto followStream = players::stream (request.seed, players::tag ("drum.follow"));
            const double invScale = 1.0 / juce::jmax (0.25, scale);
            // K1.5: the same rule as the groove engine (strongbeats::followKickSlot). A followed
            // onset may carry a kick only on a strong beat or a push, or on a bass sixteenth at
            // Lock 0.75 and up, clear of the backbeat and of a snare's window.
            const auto meter = strongbeats::barOf (context, bar, barLength);
            const bool bassRole = context.followRole == FollowRole::bass;
            const auto nearSnare = [&snareSpots] (double position)
            {
                for (const double spot : snareSpots)
                    if (std::abs (position - spot) <= strongbeats::kSnareWindowBeats + kEpsilon)
                        return true;

                return false;
            };
            std::vector<FollowedKick> followed;

            for (const auto& onset : context.followRhythm)
            {
                const double rel = (onset.gridBeat - barStart * scale) * invScale;
                if (rel < -0.125 || rel >= barLength - 0.125)
                    continue;
                const double q = std::round (std::clamp (rel, 0.0, barLength - 0.25) * 4.0) / 4.0;
                const auto slot = strongbeats::followKickSlot (q, onset.kick, followStr, meter, bassRole, nearSnare (q));
                if (slot == strongbeats::KickSlot::none)
                    continue;
                if (std::none_of (followed.begin(), followed.end(), [q] (const FollowedKick& f) { return sameGrid (f.position, q); }))
                    followed.push_back ({ q, onset.kick, slot });
                if (followed.size() >= 5)
                    break;
            }

            if (! followed.empty())
            {
                // K1: Lock always blends the followed hits into the style's own kicks. There
                // is no cliff where the style's pattern is thrown away and replaced.
                {
                    for (auto& k : kicks)
                    {
                        if (sameGrid (k, 0.0))
                            continue;
                        for (const auto& f : followed)
                        {
                            if (std::abs (k - f.position) <= 0.25 + kEpsilon)
                            {
                                const auto slot = static_cast<std::uint32_t> (slotTickOf (k));
                                if (players::unit (followStream, drawBar, slot, players::tag ("snap")) < followStr)
                                    k = f.position;
                                break;
                            }
                        }
                    }

                    for (const auto& f : followed)
                    {
                        if (kicks.size() >= 5)
                            break;
                        if (containsPosition (kicks, f.position))
                            continue;
                        // K1.5: a strong beat or push keeps the blend weight of its kick; a bass
                        // sixteenth is added with the Lock itself, since its gate already passed.
                        const double chance = f.slot == strongbeats::KickSlot::strongOrPush
                                                  ? followStr * static_cast<double> (f.weight)
                                                  : followStr;
                        const auto slot = static_cast<std::uint32_t> (slotTickOf (f.position));
                        if (players::unit (followStream, drawBar, slot, players::tag ("add")) < chance)
                            kicks.push_back (f.position);
                    }
                }

                if (! containsPosition (kicks, 0.0))
                    kicks.insert (kicks.begin(), 0.0);
                std::sort (kicks.begin(), kicks.end());
            }

            // W0-2 (A5): a chord stab lands only on the downbeat of a 4-bar phrase start or a
            // section start, never on beats 2 and 4, and at most one per phrase.
            const std::uint32_t stabPhrase = absBar / 4u;
            const bool stabAnchor = absBar % 4u == 0u || context.isSectionStartBar (bar);
            const bool stabTaken = std::find (stabbedPhrases.begin(), stabbedPhrases.end(), stabPhrase)
                                   != stabbedPhrases.end();

            if (followStr >= 0.35 && barComplexity >= 0.3 && stabAnchor && ! stabTaken)
            {
                for (const auto& onset : context.followRhythm)
                {
                    // K1.5: only a followed cymbal stabs. A followed onset is never both a kick and a snare, so the old
                    // kick-and-snare test could not fire and is gone.
                    if (onset.cymbal < 0.55f)
                        continue;

                    const double rel = (onset.gridBeat - barStart * scale) * invScale;
                    if (rel < -0.05 || rel >= barLength - 0.1)
                        continue;

                    const double q = std::round (std::clamp (rel, 0.0, barLength - 0.25) * 4.0) / 4.0;
                    if (! sameGrid (q, 0.0))
                        continue;

                    const double outBeat = (barStart + q) * scale;
                    const bool nearCrash = std::any_of (hits.begin(), hits.end(), [outBeat] (const RawHit& h) {
                        return (h.piece == DrumPiece::crash || h.piece == DrumPiece::china)
                               && std::abs (h.beat - outBeat) < 0.5;
                    });
                    if (! nearCrash)
                    {
                        const auto slot = static_cast<std::uint32_t> (slotTickOf (q));
                        if (players::unit (followStream, drawBar, slot, players::tag ("stab")) < followStr)
                        {
                            add (DrumPiece::crash, request.crashNote, barStart + q, 0.85,
                                 juce::jlimit (75, 124, style.snareVelocity + intensityShift (request.intensity, 0.8)),
                                 "crash", false);
                            stabbedPhrases.push_back (stabPhrase);
                            break;
                        }
                    }
                }
            }
        }

        for (double position : kicks)
        {
            if (position >= barLength - kEpsilon)
                continue;

            add (DrumPiece::kick, kKickPitch, barStart + position, 0.25,
                 kickVelocityAt (style, request, position),
                 sameGrid (position, 0.0) ? "accent" : "normal", true);
        }

        // Four-bar variation: a seeded late pickup on the last bar of the phrase.
        if ((bar % 4) == 3 && barComplexity > 0.35)
        {
            const double lift = players::unit (liftStream, drawBar);
            const double pickupComplexity = request.kickComplexity >= 0.0 ? kickComplexity
                                                                          : request.complexity;

            if (lift < 0.35 + 0.5 * pickupComplexity)
                add (DrumPiece::kick, kKickPitch, barStart + barLength - 0.25, 0.2,
                     kickVelocityAt (style, request, barLength - 0.25), "normal", true);
        }

        for (double position : backbeats)
        {
            if (position >= barLength - kEpsilon)
                continue;

            add (DrumPiece::snare, kSnarePitch, barStart + position, 0.25, snareAccent,
                 brushTaps ? "brush.tap" : "accent", true);
        }

        // Comping accents, used by jazz and funk.
        for (double position : style.snareComp)
        {
            if (position >= barLength - kEpsilon)
                continue;

            const double chance = style.compChance * (0.35 + 0.9 * snareComplexity)
                                  * (0.4 + 0.6 * request.intensity);

            if (players::unit (compStream, drawBar, static_cast<std::uint32_t> (slotTickOf (position))) < chance)
                add (DrumPiece::snare, kSnarePitch, barStart + position, 0.22, snareAccent - 4,
                     brushTaps ? "brush.tap" : "accent", true);
        }

        // Ghost layer. Ghost Amount sets how often it appears, never how loud the accent is.
        // A ghost never lands on a backbeat or comping accent. A2-01: the count per two bar
        // chunk is set by the shared target function in applyGhostTarget(), not by a per slot
        // chance draw, so Ghost Amount means the same thing here as in the corpus engine.

        if (style.ridePattern && fourFour)
        {
            // Jazz ride pattern with the hi-hat foot on 2 and 4.
            const double ridePattern[] = { 0.0, 1.0, 2.0, 2.0 + 2.0 / 3.0, 3.0 };

            for (double position : ridePattern)
            {
                const bool accent = sameGrid (position, 0.0) || sameGrid (position, 2.0)
                                    || sameGrid (position, 3.0);

                add (DrumPiece::ride, request.rideNote, barStart + position, 0.3,
                     (accent ? style.rideAccentVelocity : style.rideNormalVelocity)
                         + intensityShift (request.intensity, accent ? 0.9 : 0.6),
                     accent ? "accent" : "ride", true);
            }

            for (double position : { 1.0, 3.0 })
                add (DrumPiece::hatPedal, request.pedalHatNote, barStart + position, 0.15,
                     style.hatNormalVelocity + 4, "pedal", false);
        }
        else
        {
            for (double position = 0.0; position < barLength - kEpsilon; position += hatStep)
            {
                if (style.offbeatHatsOnly && ! isOffbeatEighth (position))
                    continue;

                // A-06: a ballad closes the pedal on 2 and 4 instead of a stick hat.
                if (style.id == "ballad" && (sameGrid (position, 1.0) || sameGrid (position, 3.0)))
                {
                    add (DrumPiece::hatPedal, request.pedalHatNote, barStart + position, 0.15,
                         style.hatNormalVelocity + 4, "pedal", false);
                    continue;
                }

                const bool accent = containsPosition (style.hatAccents, position);
                const bool lastStep = position + hatStep >= barLength - kEpsilon;
                const bool openCandidate = (style.offbeatHatsOnly || request.hatOpenness > 0.55)
                                               ? isOffbeatEighth (position)
                                               : lastStep;
                const int slot = slotTickOf (position);
                // 2H-A09: Hat Openness scales the open hat share; 0.5 keeps the old amount.
                double openChance = style.openHatChance * (0.35 + 0.9 * request.intensity)
                                    * juce::jlimit (0.0, 1.0, request.hatOpenness * 2.0);
                if (request.hatOpenness > 0.55)
                    openChance = juce::jmax (openChance, (request.hatOpenness - 0.5) * 0.90);
                if (request.hatOpenness < 0.05)
                    openChance = 0.0;
                // A3-07: an electronic profile can open every offbeat eighth.
                const bool open = (style.openOffbeatHats && isOffbeatEighth (position) && request.hatOpenness >= 0.05)
                                  || (openCandidate
                                      && players::unit (openStream, drawBar, static_cast<std::uint32_t> (slot)) < openChance);

                const int base = (accent ? style.hatAccentVelocity : style.hatNormalVelocity)
                                 + intensityShift (request.intensity, accent ? 0.8 : 0.6);

                if (open)
                {
                    add (DrumPiece::hatOpen, request.openHatNote, barStart + position, 0.75,
                         base, "open", true);
                }
                else
                {
                    const int variation = juce::roundToInt (
                        players::normal (hatStream, drawBar, static_cast<std::uint32_t> (slot)) * 5.0);

                    add (DrumPiece::hatClosed, request.closedHatNote, barStart + position, 0.12,
                         base + hatContour (subdivision, position) + variation,
                         accent ? "accent" : "closed", true);
                }
            }
        }

        // A3-07: an electronic profile can mark every offbeat eighth with a ride.
        if (style.rideOnOffbeats)
        {
            for (double position = 0.5; position < barLength - kEpsilon; position += 1.0)
                add (DrumPiece::ride, request.rideNote, barStart + position, 0.3,
                     style.rideNormalVelocity + intensityShift (request.intensity, 0.6), "ride", true);
        }

        // A3-07: the hat roll closes the bar. It replaces the hats inside its window with a
        // 1/24 or 1/32 grid whose velocities rise by v_i = v0 + D * i / n.
        if (style.hatRolls && barLength >= 4.0)
        {
            const double window = request.hatRollWindow > 0.0 ? request.hatRollWindow : style.hatRollWindow;
            const int rate = (request.hatRollRate == 24 || request.hatRollRate == 32)
                                 ? request.hatRollRate : style.hatRollRate;
            const double startOut = (barStart + barLength - window) * scale;
            const double windowOut = window * scale;

            hits.erase (std::remove_if (hits.begin(), hits.end(), [startOut, windowOut, barStart, scale] (const RawHit& hit)
            {
                const bool hat = hit.piece == DrumPiece::hatClosed || hit.piece == DrumPiece::hatOpen;
                return hat && hit.beat >= barStart * scale - kEpsilon && hit.beat >= startOut - kEpsilon
                       && hit.beat < startOut + windowOut - kEpsilon;
            }), hits.end());

            const double stepOut = (4.0 / static_cast<double> (rate)) * scale;
            const int count = std::max (1, static_cast<int> (std::llround (windowOut / stepOut)));
            const int base = style.hatNormalVelocity + intensityShift (request.intensity, 0.5);
            const auto velocities = DrummerGenerator::hatRollVelocities (base, style.hatRollDelta, count);

            for (int i = 0; i < count; ++i)
            {
                RawHit roll;
                roll.piece = DrumPiece::hatClosed;
                roll.pitch = request.closedHatNote;
                roll.beat = startOut + static_cast<double> (i) * stepOut;
                roll.length = stepOut * 0.6;
                roll.velocity = velocities[static_cast<std::size_t> (i)];
                roll.swingable = false;
                roll.articulation = "hat.roll";
                hits.push_back (roll);
            }
        }

        // Electronic backbeat is a clap.
        if (style.clapBackbeat)
        {
            const std::vector<double> claps = fourFour ? std::vector<double> { 1.0, 3.0 } : backbeats;

            for (double position : claps)
                add (DrumPiece::clap, kClapPitch, barStart + position, 0.25,
                     style.clapVelocity + intensityShift (request.intensity, 0.9), "clap", true);
        }

        // A3-07: trap, garage and electro layer a clap on every backbeat snare.
        if (style.clapWithSnare)
        {
            for (double position : backbeats)
                if (position < barLength - kEpsilon)
                    add (DrumPiece::clap, kClapPitch, barStart + position, 0.25,
                         style.clapVelocity + intensityShift (request.intensity, 0.7), "clap", true);
        }
    }
}

// ---------------------------------------------------------------------------
// K-01: odd meter group layer.
// ---------------------------------------------------------------------------

/** The group starts of one bar. A context built by BandContextBuilder carries them; a
    hand built context without them falls back to the default grouping of its signature (spec 45
    Part C), the same one the builder stores for every bar, so the odd path is deterministic. */
std::vector<double> groupStartsFor (const BandContext& context, int bar)
{
    auto starts = context.groupStartsRelative (bar);

    if (! starts.empty())
        return starts;

    const auto variants = meters::groupingVariants (context.pocket.beatsPerBar,
                                                    context.meterDenominator());

    if (variants.empty())
        return { 0.0 };

    return variants.front();
}

/** The group that carries the backbeat: the last group start of the bar. 9/8 2+2+2+3 puts
    the snare on the last group (3), 3+2+2+2 on 3.5; 5/4 3+2 on 3, 2+3 on 2. The rotation of
    the grouping therefore rotates the backbeat with it instead of pinning beat 2 or 4. */
double backbeatGroupOf (const std::vector<double>& starts, double barLength) noexcept
{
    juce::ignoreUnused (barLength);
    return starts.empty() ? 0.0 : starts.back();
}

/** Kick, snare, hats, ghosts, percussion and brushes on the meter's group starts.

    The layer is shared by every style: the group positions come from the meter, the
    velocities and ghost density from the style. An odd meter therefore never falls back to
    the rock four beat skeleton, even for a style without a dedicated profile.
*/
void appendGroupedSkeleton (std::vector<RawHit>& hits,
                            const DrummerRequest& request,
                            const StyleProfile& style,
                            const BandContext& context,
                            const std::vector<PhraseBar>& plan,
                            int grooveBars)
{
    const double barLength = juce::jmax (0.25, context.beatsPerBar());
    const double scale = timeScaleFor (request);
    const int kickAccent = style.kickVelocity + intensityShift (request.intensity, 1.0);
    const int kickNormal = juce::jmax (1, style.kickVelocity - 10 + intensityShift (request.intensity, 0.8));
    const int snareAccent = style.snareVelocity + intensityShift (request.intensity, 1.0);
    const int hatAccent = style.hatAccentVelocity + intensityShift (request.intensity, 0.8);
    const int hatNormal = style.hatNormalVelocity + intensityShift (request.intensity, 0.6);
    const auto liftStream = players::stream (request.seed, players::tag ("drum.lift"));
    const auto openStream = players::stream (request.seed, players::tag ("drum.open"));
    const auto hatStream = players::stream (request.seed, players::tag ("drum.hatVariation"));
    const auto ghostStream = players::stream (request.seed, players::tag ("drum.ghostGroup"));
    const auto percStream = players::stream (request.seed, players::tag ("drum.percGroup"));

    auto add = [&hits, scale] (DrumPiece piece, int pitch, double grooveBeat, double grooveLength,
                               int velocity, const char* articulation, bool swingable)
    {
        RawHit hit;
        hit.piece = piece;
        hit.pitch = pitch;
        hit.beat = grooveBeat * scale;
        hit.length = grooveLength * scale;
        hit.velocity = velocity;
        hit.swingable = swingable;
        hit.articulation = articulation;
        hits.push_back (hit);
    };

    for (int bar = 0; bar < grooveBars; ++bar)
    {
        if (barLaysOut (context, bar))
            continue;

        const double barStart = static_cast<double> (bar) * barLength;
        const auto absBar = static_cast<std::uint32_t> (context.regionStartBar + bar);
        const auto drawBar = skeletonDrawKey (plan, context, bar);
        const auto starts = groupStartsFor (context, bar);
        const double backbeat = backbeatGroupOf (starts, barLength);
        const bool brushTaps = brushUsesTaps (request, style);
        const double openChance = request.hatOpenness < 0.05
                                    ? 0.0
                                    : juce::jmax (style.openHatChance * (0.35 + 0.9 * request.intensity)
                                                      * juce::jlimit (0.0, 1.0, request.hatOpenness * 2.0),
                                                  request.hatOpenness > 0.55 ? (request.hatOpenness - 0.5) * 0.90 : 0.0);

        // Odd-meter follow-rhythm kicks: align kicks with followed track onsets in output beats.
        // K1.5: the group starts already carry a kick, so an extra kick is a followed push (or a bass
        // sixteenth at Lock 0.75 and up) under the same rule as the regular meters.
        std::vector<double> extraFollowKicks;
        if (! context.followRhythm.empty() && request.followStrength > 0.0)
        {
            const double invScale = 1.0 / juce::jmax (0.25, scale);
            const double lock = juce::jlimit (0.0, 1.0, request.followStrength);
            const auto followStream = players::stream (request.seed, players::tag ("drum.oddFollow"));
            const auto meter = strongbeats::barOf (context, bar, barLength);
            const bool bassRole = context.followRole == FollowRole::bass;
            for (const auto& onset : context.followRhythm)
            {
                const double rel = (onset.gridBeat - barStart * scale) * invScale;
                if (rel < -0.125 || rel >= barLength - 0.125)
                    continue;
                // Neon 67 B: sixteenths, as the regular meters quantise (the eighth grid here lost every
                // sixteenth push and bass sixteenth).
                const double q = std::round (std::clamp (rel, 0.0, barLength - 0.25) * 4.0) / 4.0;
                const bool nearSnare = std::abs (q - backbeat) <= strongbeats::kSnareWindowBeats + kEpsilon;
                // In an odd meter a push can fall a sixteenth before the backbeat group's snare, which no
                // 4/4 push can reach; a Follow kick never lands in the snare's window.
                if (nearSnare)
                    continue;
                const auto kickSlot = strongbeats::followKickSlot (q, onset.kick, lock, meter, bassRole, nearSnare);
                if (kickSlot == strongbeats::KickSlot::none)
                    continue;
                if (! containsPosition (starts, q) && ! containsPosition (extraFollowKicks, q))
                {
                    // A strong beat or push keeps the blend weight of its kick, as in the regular meters; a
                    // bass sixteenth is added with the Lock itself, since its gate already passed.
                    const double chance = kickSlot == strongbeats::KickSlot::strongOrPush
                                              ? request.followStrength * static_cast<double> (onset.kick)
                                              : request.followStrength;
                    const auto slot = static_cast<std::uint32_t> (slotTickOf (q));
                    if (players::unit (followStream, drawBar, slot, players::tag ("oddKick")) < chance)
                        extraFollowKicks.push_back (q);
                }
            }
        }

        // Group starts: kick on every group except the backbeat group, a snare on the
        // backbeat group, an accented hat (or ride) on every group, a crash on the downbeat.
        for (double group : starts)
        {
            if (group >= barLength - kEpsilon)
                continue;

            const bool onBackbeat = sameGrid (group, backbeat);

            if (onBackbeat)
            {
                add (DrumPiece::snare, kSnarePitch, barStart + group, 0.25, snareAccent,
                     brushTaps ? "brush.tap" : "accent", true);
            }
            else
            {
                add (DrumPiece::kick, kKickPitch, barStart + group, 0.25,
                     sameGrid (group, 0.0) ? kickAccent : kickNormal,
                     sameGrid (group, 0.0) ? "accent" : "normal", true);
            }

            // N3: the downbeat crash sounds only where the phrase allows one; elsewhere the downbeat plays a hat.
            if (sameGrid (group, 0.0) && context.crashAllowedInBar (plan, bar))
            {
                add (DrumPiece::crash, request.crashNote, barStart + group, 1.0,
                     112 + juce::roundToInt (6.0 * clamp01 (request.intensity)), "crash", false);
            }
            else if (style.ridePattern)
            {
                add (DrumPiece::ride, request.rideNote, barStart + group, 0.3,
                     style.rideAccentVelocity + intensityShift (request.intensity, 0.8),
                     "accent", true);
            }
            else
            {
                const int slot = slotTickOf (group);
                const bool open = openChance > 0.0
                                  && players::unit (openStream, drawBar,
                                                    static_cast<std::uint32_t> (slot)) < openChance;

                if (open)
                    add (DrumPiece::hatOpen, request.openHatNote, barStart + group, 0.75,
                         hatAccent, "open", true);
                else
                    add (DrumPiece::hatClosed, request.closedHatNote, barStart + group, 0.12,
                         hatAccent, "accent", true);
            }

            // The tambourine marks the same group starts as the hands.
            if (request.percussion == "tambourine")
                add (DrumPiece::tambourine, 54, barStart + group, 0.1,
                     juce::jlimit (1, 127, hatAccent - 6), "percussion.tambourine", true);
        }

        for (double fk : extraFollowKicks)
            add (DrumPiece::kick, kKickPitch, barStart + fk, 0.25, kickNormal, "normal", true);

        // The eighth grid between the groups keeps the pulse flowing, unaccented.
        for (double position = 0.5; position < barLength - kEpsilon; position += 0.5)
        {
            if (containsPosition (starts, position))
                continue;

            const int slot = slotTickOf (position);

            if (style.ridePattern)
            {
                add (DrumPiece::ride, request.rideNote, barStart + position, 0.3,
                     style.rideNormalVelocity + intensityShift (request.intensity, 0.6), "ride", true);
            }
            else
            {
                const int variation = juce::roundToInt (
                    players::normal (hatStream, drawBar, static_cast<std::uint32_t> (slot)) * 5.0);

                add (DrumPiece::hatClosed, request.closedHatNote, barStart + position, 0.12,
                     hatNormal + variation, "closed", true);
            }

            if (request.percussion == "shaker")
                add (DrumPiece::shaker, 70, barStart + position, 0.1,
                     juce::jlimit (1, 127, hatNormal + intensityShift (request.intensity, 0.4)),
                     "percussion.shaker", true);
        }

        // Ghosts sit on the sixteenth offbeats inside each group, never on a group start
        // or on the backbeat group. Their count follows Ghost Amount, not a corpus table.
        for (double position = 0.25; position < barLength - kEpsilon; position += 0.5)
        {
            if (containsPosition (starts, position) || sameGrid (position, backbeat))
                continue;

            const double chance = style.ghostBase * (0.25 + 0.75 * clamp01 (request.ghostAmount))
                                  * (0.5 + 0.5 * clamp01 (request.intensity));

            if (players::unit (ghostStream, drawBar, static_cast<std::uint32_t> (slotTickOf (position))) >= chance)
                continue;

            const int velocity = juce::jlimit (18, 44,
                                               28 + juce::roundToInt (14.0 * clamp01 (request.ghostAmount)));
            add (DrumPiece::snareGhost, kSnarePitch, barStart + position, 0.08, velocity, "ghost", true);
        }

        if (style.clapWithSnare || style.clapBackbeat || request.percussion == "claps")
            add (DrumPiece::clap, kClapPitch, barStart + backbeat, 0.25,
                 style.clapVelocity + intensityShift (request.intensity, 0.9), "clap", true);

        // A brush layer taps the group starts in ballad odd-meter or when explicit taps mode is chosen.
        if (request.brushMode == "taps"
            || (request.brushMode == "auto" && request.style.equalsIgnoreCase ("ballad")))
            for (double group : starts)
                if (group < barLength - kEpsilon && ! sameGrid (group, backbeat))
                    add (DrumPiece::snare, kSnarePitch, barStart + group, 0.18,
                         snareAccent - kBrushTapSoften, "brush.tap", true);

        // A seeded pickup on the last group of the phrase keeps the aksak lilt alive.
        if ((bar % 4) == 3)
        {
            const double pickup = players::unit (liftStream, drawBar);

            if (pickup < 0.35 + 0.5 * clamp01 (request.complexity))
                add (DrumPiece::kick, kKickPitch, barStart + barLength - 0.25, 0.2,
                     kickNormal, "normal", true);
        }
    }
}

// ---------------------------------------------------------------------------
// A2-01 and A2-02: measured ghost count and measured velocities.
// ---------------------------------------------------------------------------

/** The first family of the style the corpus has, or -1. */
int rulesFamilyFor (const juce::String& style, const GrooveStats& stats)
{
    if (! stats.isBuilt())
        return -1;

    for (const auto& family : DrumGrooveEngine::familiesForStyle (style))
    {
        const int index = stats.familyIndex (family);

        if (index >= 0 && index < stats.numFamilies())
            return index;
    }

    return -1;
}

/** The kit's soft snare layer: the AVL map's ghost window. Ghost velocities stay inside it so
    a ghost always plays the softest sample (DrummerV2a_GhostVelocitiesHitSoftSampleLayer).
    UNVERIFIED bounds for other kits; tune with the kit calibration of A2-05. */
constexpr int kSoftGhostFloor = 20;
constexpr int kSoftGhostCeiling = 44;

/** 2H-A05: a velocity under this floor is inaudible, so a sparse slot falls back to the
    piece's pooled corpus level. UNVERIFIED floor; tune with the kit calibration. */
constexpr int kMeasuredVelocityFloor = 15;

/** A2-02: the ghost gap the corpus measures for the family, accent mean minus ghost mean.
    Falls back to the profile's own Dynamics scaled gap without a library. */
double measuredAccentGap (int family, const GrooveStats& stats, const StyleProfile& style, double dynamics)
{
    if (family >= 0)
    {
        const double accent = stats.snareAccentMean (family);
        const double ghost = stats.snareGhostMean (family);

        if (accent > 55.0 && ghost > 0.0 && accent - ghost > 20.0)
            return juce::jlimit (24.0, 96.0, accent - ghost);
    }

    return static_cast<double> (gapUnits (style, dynamics));
}

/** True when a live snare family hit sits within a 32nd of a groove beat. */
bool snareNearBeat (const std::vector<RawHit>& hits, double grooveBeat, double scale)
{
    const double outputBeat = grooveBeat * scale;

    for (const auto& hit : hits)
    {
        if (hit.piece != DrumPiece::snare && hit.piece != DrumPiece::snareGhost
            && hit.piece != DrumPiece::snareRim && hit.piece != DrumPiece::sideStick)
            continue;

        if (std::abs (hit.beat - outputBeat) <= 0.125 + kEpsilon)
            return true;
    }

    return false;
}

/**
    A2-01 (R20 DR3): the rules engine uses the same target function as the corpus engine on its
    own ghost slots. g0 is the count the style plays at Ghost Amount 0.5 (its own middle), g90
    the family's measured 90th percentile. The candidates are ranked by the style's slot weight
    and the seed, so the count is exact and the same request always gives the same ghosts.
*/
void applyGhostTarget (std::vector<RawHit>& hits,
                       const DrummerRequest& request,
                       const StyleProfile& style,
                       const BandContext& context,
                       const std::vector<PhraseBar>& phraseBars,
                       int grooveBars,
                       int family,
                       const GrooveStats& stats)
{
    struct Candidate
    {
        int bar = 0;
        double position = 0.0;
        double weight = 0.0;
        double rank = 0.0;
    };

    const double barLength = static_cast<double> (request.beatsPerBar);
    const double scale = timeScaleFor (request);
    // A3-07: Snare Complexity steers the ghost layer when the region sets it.
    const double snareComplexity = pieceComplexity (request.snareComplexity, request.complexity);
    const double baseChance = clamp01 (style.ghostBase * (0.55 + 0.9 * snareComplexity)
                                       * (0.8 + 0.4 * request.intensity)
                                       * (1.0 + 0.6 * clamp01 (request.variation)));
    const double amount = clamp01 (request.ghostAmount);
    const double g90 = family >= 0 ? stats.ghostCountQuantile (family, 0.9) : 0.0;
    const int ghostVelocity = juce::jlimit (kSoftGhostFloor, kSoftGhostCeiling,
                                            static_cast<int> (std::lround (
                                                static_cast<double> (style.snareVelocity)
                                                - measuredAccentGap (family, stats, style, request.dynamics))))
                             + intensityShift (request.intensity, 1.0);
    std::vector<Candidate> candidates;

    for (int bar = 0; bar < grooveBars; ++bar)
    {
        if (barLaysOut (context, bar))
            continue;

        for (double position : style.ghostSlots)
        {
            if (position >= barLength - kEpsilon)
                continue;

            if (containsPosition (style.snare, position) || containsPosition (style.snareComp, position))
                continue;

            // A ghost never lands within a 32nd of an existing snare or flam.
            if (snareNearBeat (hits, static_cast<double> (bar) * barLength + position, scale))
                continue;

            double weight = ghostWeight (style, position);

            // The slot right after a backbeat takes 0.3 of its usual weight.
            if (sameGrid (position, 1.25) || sameGrid (position, 3.25))
                weight *= 0.3;

            if (weight <= 1.0e-6)
                continue;

            // N3: an anchor bar keys its ghost draws by its figure, so anchor bars of one figure match.
            const auto drawBar = skeletonDrawKey (phraseBars, context, bar);
            const auto slot = static_cast<std::uint32_t> (slotTickOf (position));
            Candidate candidate;
            candidate.bar = bar;
            candidate.position = position;
            candidate.weight = weight;
            candidate.rank = std::pow (juce::jmax (1.0e-9, players::unit (request.seed, drawBar, slot,
                                                                          players::tag ("ghostAdd"))),
                                       1.0 / weight);
            candidates.push_back (candidate);
        }
    }

    // Two bar chunks, the span the corpus engine counts one phrase over.
    const int chunkBars = juce::jmax (1, static_cast<int> (std::lround (2.0 / scale)));
    const int chunks = (grooveBars + chunkBars - 1) / chunkBars;

    for (int chunk = 0; chunk < chunks; ++chunk)
    {
        const int firstBar = chunk * chunkBars;
        const int lastBar = juce::jmin (grooveBars, firstBar + chunkBars);
        std::vector<Candidate> pool;

        for (const auto& candidate : candidates)
            if (candidate.bar >= firstBar && candidate.bar < lastBar)
                pool.push_back (candidate);

        if (pool.empty())
            continue;

        const double g0 = static_cast<double> (std::lround (baseChance * 0.5 * static_cast<double> (pool.size())));
        const int target = static_cast<int> (std::lround (GrooveStats::ghostTarget (g0, g90, amount)));

        if (target <= 0)
            continue;

        std::sort (pool.begin(), pool.end(),
                   [] (const Candidate& a, const Candidate& b) { return a.rank > b.rank; });

        const auto pickCount = juce::jmin (target, static_cast<int> (pool.size()));

        for (int i = 0; i < pickCount; ++i)
        {
            const auto& candidate = pool[static_cast<std::size_t> (i)];
            RawHit hit;
            hit.piece = DrumPiece::snareGhost;
            hit.pitch = kSnarePitch;
            hit.beat = (static_cast<double> (candidate.bar) * barLength + candidate.position) * scale;
            hit.length = 0.16 * scale;
        // 2H-A09: the ghost family never reaches the accent band, even at full Intensity.
        hit.velocity = juce::jlimit (kSoftGhostFloor, 49, ghostVelocity);
            hit.swingable = true;
            hit.articulation = "ghost";
            hits.push_back (hit);
        }
    }
}

/**
    A2-02 (R20 S1): the rules engine takes its velocities from the measured tables, per slot
    and per piece: the corpus level and spread replace the profile's nominal for the kick and
    the hats and rides, so Intensity is the only remaining hand tuned offset. The snare keeps
    the two family model (accent and ghost) that the kit layers and the phase 1 acceptance
    tests pin (DrummerV2a_GhostVelocitiesHitSoftSampleLayer, Drummer_VelocityBimodalOnSnare):
    the corpus backbeat spread is wider than one kit layer, so sampling the snare would blur
    the accent and ghost families.
*/
void applyMeasuredVelocities (std::vector<RawHit>& hits,
                              const DrummerRequest& request,
                              const StyleProfile& style,
                              const BandContext& context,
                              int family,
                              const GrooveStats& stats)
{
    if (family < 0 || ! stats.isBuilt())
        return;

    const double barLength = static_cast<double> (request.beatsPerBar);
    const double scale = timeScaleFor (request);
    const double dynamics = clamp01 (request.dynamics);

    for (auto& hit : hits)
    {
        if (hit.fill)
            continue;

        GroovePiece piece = GroovePiece::hatClosed;
        double weight = 0.6;

        switch (hit.piece)
        {
            case DrumPiece::kick:      piece = GroovePiece::kick;       weight = 1.0; break;
            case DrumPiece::hatClosed: piece = GroovePiece::hatClosed;  break;
            case DrumPiece::hatOpen:   piece = GroovePiece::hatOpen;    break;
            case DrumPiece::ride:      piece = GroovePiece::ride;       break;
            case DrumPiece::rideBell:  piece = GroovePiece::rideBell;   break;
            default: continue;
        }

        if (stats.meanVelocity (family, piece) <= 0.0)
            continue;

        const double grooveBeat = hit.beat / scale;
        const int bar = static_cast<int> (std::floor ((grooveBeat + 1.0e-9) / barLength));
        const double inBar = grooveBeat - static_cast<double> (bar) * barLength;
        const int slot = ((static_cast<int> (std::llround (inBar * 4.0)) % 16) + 16) % 16;
        const auto absBar = static_cast<std::uint32_t> (context.regionStartBar + bar);
        const double u = players::unit (request.seed, absBar, static_cast<std::uint32_t> (slotTickOf (inBar)),
                                        players::tag ("rulesVel"));
        const int floor = kMeasuredVelocityFloor;

        // 2H-A05: a slot the corpus never plays has no quantiles, and a sparse slot can hold
        // one soft pickup, so its quantile falls under the audible floor. Both fall back to
        // the pooled piece level instead of writing an inaudible velocity.
        if (stats.pieceHitCount (family, piece, slot) <= 0)
        {
            hit.velocity = juce::jlimit (1, 127,
                                         static_cast<int> (std::lround (stats.meanVelocity (family, piece)
                                                                        + intensityShift (request.intensity, weight))));
            continue;
        }

        const double sampled = stats.sampleVelocity (family, piece, slot, u, 0.5, dynamics);

        if (sampled < static_cast<double> (floor))
        {
            hit.velocity = juce::jlimit (1, 127,
                                         static_cast<int> (std::lround (stats.meanVelocity (family, piece)
                                                                        + intensityShift (request.intensity, weight))));
            continue;
        }

        const double shaped = sampled + intensityShift (request.intensity, weight);
        hit.velocity = juce::jlimit (1, 127, static_cast<int> (std::lround (shaped)));
    }
}

double fillStepFor (const StyleProfile& style, double fills, double fillComplexity) noexcept
{
    // A-08: shuffle and jazz fills sit on the triplet grid. The unit is the triplet eighth
    // (1/3 beat), so every step below is a whole 1/12 of a beat and the busiest allowed
    // position is the triplet sixteenth.
    const double eighth = style.tripletFills ? (1.0 / 3.0) : 0.5;

    if (fills <= 0.33) return eighth;
    if (fills <= 0.66) return eighth * 0.5;
    return fillComplexity >= 0.6 ? eighth * 0.25 : eighth * 0.5;
}

/** N7B4: the group starts of an output bar that a fill snaps to. Only an odd meter, or a grouping that is not plain
    beats (6/8 as 3+3), snaps; a plain beat grouping keeps the beat rule. Group starts on the bar line are dropped. */
std::vector<double> fillSnapGroupsFor (const BandContext& context, int bar, double barLength)
{
    const auto groups = context.groupStartsInBar (bar);
    const double barStartBeat = static_cast<double> (bar) * barLength;
    const double barEndBeat = barStartBeat + barLength;
    std::vector<double> kept;

    for (const double group : groups)
        if (group >= barStartBeat - kEpsilon && group < barEndBeat - kEpsilon)
            kept.push_back (group);

    if (kept.size() < 2)
        return {};

    bool plain = kept.size() == static_cast<std::size_t> (std::lround (barLength));

    for (std::size_t i = 0; plain && i < kept.size(); ++i)
        plain = std::abs (kept[i] - (barStartBeat + static_cast<double> (i))) < kEpsilon;

    return plain ? std::vector<double> {} : kept;
}

std::vector<FillSpan> fillSpansFor (const DrummerRequest& request, const StyleProfile& style,
                                    const BandContext& context,
                                    const std::vector<PhraseBar>& plan,
                                    int grooveBars, double scale, double barLengthOverride = 0.0)
{
    std::vector<FillSpan> spans;

    if (request.fills <= 0.0)
        return spans;

    // K-01: an odd meter passes its real fractional bar length, so a fill always ends on
    // the next bar line instead of a rounded whole beat.
    const double barLength = barLengthOverride > 0.0 ? barLengthOverride
                                                     : static_cast<double> (request.beatsPerBar);
    const double step = fillStepFor (style, request.fills, request.fillComplexity);

    // N7B4: one pass over the output bars. The shared plan decides which bars fill and how much; this only places
    // the span. A grouped bar snaps its fill to a group start and runs to the bar line.
    for (int bar = 0; bar < grooveBars; ++bar)
    {
        const int outBar = static_cast<int> (std::floor (static_cast<double> (bar) * scale + 0.5));
        const auto decision = planFillForBar (context, plan, outBar, request.style, request.fills, request.seed);

        if (decision.tier == FillTier::none)
            continue;

        const double barEnd = static_cast<double> (bar + 1) * barLength;
        const auto groups = scale == 1.0 ? fillSnapGroupsFor (context, outBar, barLength) : std::vector<double> {};
        double startBeat = barEnd - static_cast<double> (decision.beats);

        if (! groups.empty())
        {
            const int k = static_cast<int> (groups.size());
            int index = k - 1;

            const bool transitionIntoSection = decision.tier == FillTier::transition
                                               && decision.direction != TransitionDirection::drop;

            if (transitionIntoSection)
                index = juce::jmax (1, decision.beats >= 3 && k >= 4 ? k - 3 : k - 2);

            startBeat = groups[static_cast<std::size_t> (index)];
        }
        else
        {
            const double snapped = std::max (step, std::floor (static_cast<double> (decision.beats) / step + 1e-6) * step);
            startBeat = barEnd - std::min (snapped, barLength - step * 0.5);
        }

        const double lengthBeats = barEnd - startBeat;

        if (lengthBeats <= 0.0 || startBeat < 0.0)
            continue;

        FillSpan span;
        span.bar = bar;
        span.startOut = startBeat * scale;
        span.lengthOut = lengthBeats * scale;
        span.stepOut = step * scale;
        span.heavy = decision.tier == FillTier::transition && decision.direction == TransitionDirection::lift;
        span.phraseEnd = true;
        span.tier = decision.tier;
        span.direction = decision.direction;
        span.beats = decision.beats;
        spans.push_back (span);
    }

    return spans;
}

FillShape chooseFillShape (const DrummerRequest& request, const StyleProfile& style, std::uint32_t absBar,
                           FillTier tier)
{
    // N7B4: a phrase picks from the snare build, and the kick and snare shape for rock and punk (not a sparse
    // budget). A transition keeps the full set.
    std::vector<FillShape> shapes { FillShape::snareBuild };

    if (tier == FillTier::phrase)
    {
        if ((style.id == "rock" || style.id == "punk") && fillBudgetFor (request.style) != FillBudget::sparse)
            shapes.push_back (FillShape::kickSnare);
    }
    else
    {
        shapes.push_back (FillShape::descend);

        // Fill complexity unlocks shapes: a tom groove above 0.35, and the kick and snare shape for rock and punk.
        if (request.fillComplexity >= 0.35)
            shapes.push_back (FillShape::tomGroove);

        if (request.fillComplexity >= 0.35 && (style.id == "rock" || style.id == "punk"))
            shapes.push_back (FillShape::kickSnare);
    }

    const double draw = players::unit (players::stream (request.seed, players::tag ("drum.fillShape")), absBar);
    const auto index = std::min (shapes.size() - 1,
                                 static_cast<std::size_t> (draw * static_cast<double> (shapes.size())));

    return shapes[index];
}

/** N7B4: a micro fill adds one snare on the last pulse before the bar line, two when the budget is active or standard
    and the fill amount reaches a half. The style's snare velocity less 20, and less 30 for the earlier one. A ballad
    plays a side stick. The groove stays. */
void appendMicroNotes (std::vector<RawHit>& hits, const DrummerRequest& request, const StyleProfile& style,
                       const FillSpan& span, double scale, double pulseBeats)
{
    const auto budget = fillBudgetFor (request.style);
    const bool two = (budget == FillBudget::active || budget == FillBudget::standard) && request.fills >= 0.5;
    const double pulseOut = pulseBeats * scale;
    const double barEnd = span.startOut + span.lengthOut;
    const bool ballad = style.id == "ballad";

    for (int k = 0; k < (two ? 2 : 1); ++k)
    {
        RawHit hit;
        hit.piece = ballad ? DrumPiece::sideStick : DrumPiece::snare;
        hit.pitch = ballad ? 37 : kSnarePitch;
        hit.beat = barEnd - static_cast<double> (k + 1) * pulseOut;
        hit.length = pulseOut * 0.85;
        hit.velocity = style.snareVelocity - 20 - 10 * k;
        hit.swingable = true;
        hit.fill = true;
        hit.hand = k % 2;
        hit.articulation = "fill.micro";
        hits.push_back (hit);
    }
}

/** N7B4: the drop gesture on the groove of its span. The hits ramp down from 0.78 to 0.45 across the span, the toms go,
    and the last pulse keeps only its kicks. A drop adds no notes and no crash. */
void applyDropToHits (std::vector<RawHit>& hits, const FillSpan& span, double scale, double pulseBeats)
{
    const double from = span.startOut;
    const double to = span.startOut + span.lengthOut;
    const double lastPulse = to - pulseBeats * scale;

    // The ramp runs over the drop window, the last planned beats of the bar, as the corpus drop does. A grouped
    // span may start after the window (at its last group), so its first hits keep their velocity.
    const double width = std::max (kEpsilon, static_cast<double> (span.beats) * scale);
    const double windowStart = to - width;

    hits.erase (std::remove_if (hits.begin(), hits.end(), [&] (RawHit& hit)
    {
        if (hit.fill || hit.beat < from - kEpsilon || hit.beat >= to - kEpsilon)
            return false;

        const bool tom = hit.piece == DrumPiece::tomHigh || hit.piece == DrumPiece::tomMid
                         || hit.piece == DrumPiece::tomLow;

        if (tom || (hit.beat >= lastPulse - kEpsilon && hit.piece != DrumPiece::kick))
            return true;

        const double position = juce::jlimit (0.0, 1.0, (hit.beat - windowStart) / width);
        hit.velocity = juce::jlimit (1, 127, juce::roundToInt (hit.velocity * (0.78 + (0.45 - 0.78) * position)));
        return false;
    }), hits.end());
}

void eraseHitsInsideFills (std::vector<RawHit>& hits, const std::vector<FillSpan>& spans)
{
    if (spans.empty())
        return;

    hits.erase (std::remove_if (hits.begin(), hits.end(), [&spans] (const RawHit& hit)
    {
        for (const auto& span : spans)
        {
            if (hit.beat >= span.startOut - kEpsilon && hit.beat < span.startOut + span.lengthOut - kEpsilon)
            {
                // The downbeat kick the fill starts on survives.
                if (hit.piece == DrumPiece::kick && std::abs (hit.beat - span.startOut) < kEpsilon)
                    return false;

                return true;
            }
        }

        return false;
    }), hits.end());
}

void appendFillNotes (std::vector<RawHit>& hits,
                      const DrummerRequest& request,
                      const StyleProfile& style,
                      const FillSpan& span,
                      FillShape shape,
                      double scale)
{
    const double grid = shape == FillShape::tomGroove
                            ? (style.tripletFills ? scale / 3.0 : 0.5 * scale)
                            : span.stepOut;
    const int count = std::max (1, static_cast<int> (std::floor (span.lengthOut / grid + 1e-6)));
    const int base = style.snareVelocity + intensityShift (request.intensity, 1.0);
    const juce::String shapeText (fillShapeName (shape));

    // A-08: sticking alternates right and left through the fill. The floor pass after
    // the performance pass leaves out a stroke the hand cannot reach in time.
    int handCursor = 0;

    for (int i = 0; i < count; ++i)
    {
        const double progress = count > 1 ? static_cast<double> (i) / static_cast<double> (count - 1) : 1.0;
        const double beat = span.startOut + static_cast<double> (i) * grid;

        // The fill rises toward its last note. A kickSnare fill drops its first kick.
        // N7A2: a fill note stays at or below 120 and at most 8 above the style's snare base, so the rise
        // is at most 26 units (it was 40 before N7A2).
        const int velocity = juce::jmin (base - 18 + juce::roundToInt (40.0 * progress) - (span.phraseEnd ? 0 : 6),
                                         juce::jmin (120, base + 8));

        DrumPiece piece = DrumPiece::snare;
        int pitch = kSnarePitch;
        juce::String part = "snare";
        bool emit = true;

        switch (shape)
        {
            case FillShape::snareBuild:
                if (count >= 3 && i == count - 2)
                {
                    piece = DrumPiece::tomHigh;
                    pitch = kTomHighPitch;
                    part = "tom";
                }
                else if (count >= 2 && i == count - 1)
                {
                    piece = DrumPiece::tomLow;
                    pitch = kTomLowPitch;
                    part = "tom";
                }
                break;

            case FillShape::descend:
            {
                const int stage = std::min (3, i / 2);

                if (stage == 1)
                {
                    piece = DrumPiece::tomHigh;
                    pitch = kTomHighPitch;
                    part = "tom";
                }
                else if (stage == 2)
                {
                    piece = DrumPiece::tomMid;
                    pitch = kTomMidPitch;
                    part = "tom";
                }
                else if (stage == 3)
                {
                    piece = DrumPiece::tomLow;
                    pitch = kTomLowPitch;
                    part = "tom";
                }
                break;
            }

            case FillShape::kickSnare:
                if ((i % 2) == 0)
                {
                    emit = i != 0;      // the kick on the first 16th is the surviving downbeat kick
                    piece = DrumPiece::kick;
                    pitch = kKickPitch;
                    part = "kick";
                }
                break;

            case FillShape::tomGroove:
            {
                const int cycle = i % 3;

                piece = cycle == 0 ? DrumPiece::tomHigh : (cycle == 1 ? DrumPiece::tomMid : DrumPiece::tomLow);
                pitch = cycle == 0 ? kTomHighPitch : (cycle == 1 ? kTomMidPitch : kTomLowPitch);
                part = "tom";
                break;
            }
        }

        if (emit)
        {
            RawHit hit;
            hit.piece = piece;
            hit.pitch = pitch;
            hit.beat = beat;
            hit.length = grid * 0.85;
            hit.velocity = velocity;
            hit.swingable = true;              // A-08: a fill follows the band's swing
            hit.fill = true;

            if (piece != DrumPiece::kick)
            {
                hit.hand = handCursor % 2;
                ++handCursor;
            }

            hit.articulation = "fill." + shapeText + "." + part
                               + (hit.hand == 0 ? ".R" : (hit.hand == 1 ? ".L" : ""));
            hits.push_back (hit);
        }

        // Tom groove: a kick under every beat.
        if (shape == FillShape::tomGroove && i > 0)
        {
            const double groove = beat / scale;

            if (sameGrid (groove, std::round (groove)))
            {
                RawHit kick;
                kick.piece = DrumPiece::kick;
                kick.pitch = kKickPitch;
                kick.beat = beat;
                kick.length = 0.25 * scale;
                kick.velocity = velocity;
                kick.swingable = true;
                kick.fill = true;
                kick.articulation = "fill." + shapeText + ".kick";
                hits.push_back (kick);
            }
        }
    }
}

struct ExemplaPieceMapping
{
    DrumPiece piece = DrumPiece::kick;
    int pitch = kKickPitch;
    double length = 0.25;
    bool isGhost = false;
    bool isHatOrRide = false;
};

ExemplaPieceMapping mapExemplaPiece (const juce::String& name, const DrummerRequest& request) noexcept
{
    if (name == "kick")        return { DrumPiece::kick, kKickPitch, 0.25, false, false };
    if (name == "snare")       return { DrumPiece::snare, kSnarePitch, 0.25, false, false };
    if (name == "snareGhost")  return { DrumPiece::snareGhost, kSnarePitch, 0.08, true, false };
    if (name == "rim" || name == "sideStick")
                               return { DrumPiece::sideStick, 37, 0.2, false, false };
    if (name == "snareRim")    return { DrumPiece::snareRim, 40, 0.25, false, false };
    if (name == "hatClosed")   return { DrumPiece::hatClosed, request.closedHatNote, 0.12, false, true };
    if (name == "hatOpen")     return { DrumPiece::hatOpen, request.openHatNote, 0.75, false, true };
    if (name == "hatPedal")    return { DrumPiece::hatPedal, request.pedalHatNote, 0.15, false, true };
    if (name == "ride")        return { DrumPiece::ride, request.rideNote, 0.3, false, true };
    if (name == "rideBell")    return { DrumPiece::rideBell, 53, 0.3, false, true };
    if (name == "crash")       return { DrumPiece::crash, request.crashNote, 1.0, false, false };
    if (name == "china")       return { DrumPiece::china, 52, 1.0, false, false };
    if (name == "clap")        return { DrumPiece::clap, kClapPitch, 0.25, false, false };
    if (name == "shaker")      return { DrumPiece::shaker, 70, 0.1, false, true };
    if (name == "tambourine")  return { DrumPiece::tambourine, 54, 0.1, false, true };
    if (name == "tomHigh")     return { DrumPiece::tomHigh, kTomHighPitch, 0.3, false, false };
    if (name == "tomMid")      return { DrumPiece::tomMid, kTomMidPitch, 0.3, false, false };
    if (name == "tomLow")      return { DrumPiece::tomLow, kTomLowPitch, 0.3, false, false };
    return { DrumPiece::other, kSnarePitch, 0.2, false, false };
}

double exemplaPieceComplexity (const DrummerRequest& request, DrumPiece piece) noexcept
{
    switch (piece)
    {
        case DrumPiece::kick:
            return pieceComplexity (request.kickComplexity, request.complexity);
        case DrumPiece::snare:
        case DrumPiece::snareGhost:
        case DrumPiece::snareRim:
        case DrumPiece::sideStick:
        case DrumPiece::rim:
            return pieceComplexity (request.snareComplexity, request.complexity);
        case DrumPiece::hatClosed:
        case DrumPiece::hatOpen:
        case DrumPiece::hatPedal:
        case DrumPiece::ride:
        case DrumPiece::rideBell:
            return pieceComplexity (request.hatComplexity, request.complexity);
        case DrumPiece::clap:
        case DrumPiece::shaker:
        case DrumPiece::tambourine:
            return pieceComplexity (request.percComplexity, request.complexity);
        default:
            return clamp01 (request.complexity);
    }
}

int exemplaHitVelocity (const ExemplaPieceMapping& mapped, int level, double intensity) noexcept
{
    const int clamped = juce::jlimit (1, 9, level);
    int base = 44 + clamped * 7;

    if (mapped.isGhost)
        base = 22 + clamped * 2;
    else if (mapped.isHatOrRide)
        base = 36 + clamped * 6;

    return juce::jlimit (18, 114, base + intensityShift (intensity, 0.7));
}

void appendExemplaSkeleton (std::vector<RawHit>& hits,
                            const DrummerRequest& request,
                            const ExemplaCard& card,
                            const BandContext& context,
                            const std::vector<PhraseBar>& plan,
                            int grooveBars,
                            double scale)
{
    const double barLength = juce::jmax (0.25, context.beatsPerBar());
    const auto cxStream = players::stream (request.seed, players::tag ("exempla.cx"));
    const auto ghostStream = players::stream (request.seed, players::tag ("exempla.ghost"));

    for (int bar = 0; bar < grooveBars; ++bar)
    {
        if (barLaysOut (context, bar))
            continue;

        const double barStart = static_cast<double> (bar) * barLength;
        const double energy = context.energyAt ((barStart + 0.5 * barLength) * scale);
        const PhraseRole role = (static_cast<std::size_t> (bar) < plan.size())
                                    ? plan[static_cast<std::size_t> (bar)].role
                                    : PhraseRole::anchor;
        const bool isChorus = BandContext::isChorusLevel (energy);
        const int absBar = context.regionStartBar + bar;
        const ExemplaPattern* chosen = nullptr;
        bool usingPhrase8 = false;

        if (isChorus && ! card.chorus8Bars.empty()) {
            chosen = &card.chorus8Bars[static_cast<std::size_t> (absBar % static_cast<int> (card.chorus8Bars.size()))];
            usingPhrase8 = true;
        } else if (! isChorus && ! card.verse8Bars.empty()) {
            chosen = &card.verse8Bars[static_cast<std::size_t> (absBar % static_cast<int> (card.verse8Bars.size()))];
            usingPhrase8 = true;
        }

        const bool useB = card.hasGrooveB && (isChorus || role == PhraseRole::varied);
        const auto& pat = chosen != nullptr ? *chosen : (useB ? card.grooveB : card.grooveA);
        const auto drawBar = skeletonDrawKey (plan, context, bar);

        auto emitPattern = [&] (const ExemplaPattern& source, bool extraOnly,
                                const ExemplaPattern* baseForDiff)
        {
            const double stepBeats = source.stepBeats;
            const int nSteps = source.totalSteps;

            for (const auto& track : source.tracks)
            {
                const auto mapped = mapExemplaPiece (track.piece, request);
                if (mapped.piece == DrumPiece::other)
                    continue;

                const double cx = exemplaPieceComplexity (request, mapped.piece);

                for (int s = 0; s < nSteps && static_cast<std::size_t> (s) < track.steps.size(); ++s)
                {
                    const int level = track.steps[static_cast<std::size_t> (s)];
                    if (level <= 0)
                        continue;

                    const double localBeat = static_cast<double> (s) * stepBeats;
                    if (localBeat >= barLength - kEpsilon)
                        continue;

                    if (extraOnly && baseForDiff != nullptr)
                    {
                        bool inBase = false;
                        for (const auto& bt : baseForDiff->tracks)
                            if (bt.piece == track.piece
                                && static_cast<std::size_t> (s) < bt.steps.size()
                                && bt.steps[static_cast<std::size_t> (s)] > 0)
                            {
                                inBase = true;
                                break;
                            }
                        if (inBase)
                            continue;
                    }

                    const auto slot = static_cast<std::uint32_t> (slotTickOf (localBeat))
                                      + static_cast<std::uint32_t> (static_cast<int> (mapped.piece) * 17);

                    if (mapped.isGhost)
                    {
                        const double ghostKeep = clamp01 (request.ghostAmount * 1.6);
                        if (players::unit (ghostStream, drawBar, slot) >= ghostKeep)
                            continue;
                    }
                    else if (extraOnly)
                    {
                        const double addProb = clamp01 ((cx - 0.5) * 2.0);
                        if (players::unit (cxStream, drawBar, slot, players::tag ("add")) >= addProb)
                            continue;
                    }
                    else if (cx < 0.5 && s > 0 && level <= 6)
                    {
                        const double dropProb = clamp01 ((0.5 - cx) * 1.4);
                        if (players::unit (cxStream, drawBar, slot, players::tag ("thin")) < dropProb)
                            continue;
                    }

                    RawHit hit;
                    hit.piece = mapped.piece;
                    hit.pitch = mapped.pitch;
                    hit.beat = (barStart + localBeat) * scale;
                    hit.length = mapped.length * scale;
                    hit.velocity = exemplaHitVelocity (mapped, level, request.intensity);
                    hit.swingable = true;
                    hit.articulation = mapped.isGhost ? "ghost"
                                     : (mapped.piece == DrumPiece::hatOpen ? "open"
                                     : (level >= 8 ? "accent" : "normal"));
                    hits.push_back (hit);
                }
            }
        };

        emitPattern (pat, false, nullptr);

        if (! usingPhrase8 && ! useB && card.hasGrooveB && clamp01 (request.complexity) > 0.5)
            emitPattern (card.grooveB, true, &card.grooveA);

        if (bar == 0 && context.crashAllowedInBar (plan, bar))
        {
            const bool hasCrash = std::any_of (hits.begin(), hits.end(), [barStart, scale] (const RawHit& h)
            {
                return h.piece == DrumPiece::crash && std::abs (h.beat - barStart * scale) < 0.05;
            });
            if (! hasCrash)
            {
                RawHit crash;
                crash.piece = DrumPiece::crash;
                crash.pitch = request.crashNote;
                crash.beat = barStart * scale;
                crash.length = 1.0 * scale;
                crash.velocity = 110 + juce::roundToInt (6.0 * request.intensity);
                crash.swingable = false;
                crash.articulation = "crash";
                hits.push_back (crash);
            }
        }
    }
}

bool appendExemplaFill (std::vector<RawHit>& hits,
                        const DrummerRequest& request,
                        const ExemplaCard& card,
                        const FillSpan& span,
                        double scale)
{
    if (! card.hasFill1Bar)
        return false;

    const auto& pat = card.fill1Bar;
    const double barBeats = static_cast<double> (pat.totalSteps) * pat.stepBeats;
    if (barBeats <= kEpsilon)
        return false;

    const double barEnd = span.startOut + span.lengthOut;
    const double barStart = barEnd - barBeats * scale;
    int emitted = 0;

    for (const auto& track : pat.tracks)
    {
        const auto mapped = mapExemplaPiece (track.piece, request);
        if (mapped.piece == DrumPiece::other || mapped.piece == DrumPiece::crash || mapped.piece == DrumPiece::china)
            continue;

        for (int s = 0; s < pat.totalSteps && static_cast<std::size_t> (s) < track.steps.size(); ++s)
        {
            const int level = track.steps[static_cast<std::size_t> (s)];
            if (level <= 0)
                continue;

            const double beat = barStart + static_cast<double> (s) * pat.stepBeats * scale;
            if (beat < span.startOut - kEpsilon || beat >= barEnd - kEpsilon)
                continue;

            const int vel = juce::jmin (120, exemplaHitVelocity (mapped, level, request.intensity) + 4);
            RawHit hit;
            hit.piece = mapped.piece;
            hit.pitch = mapped.pitch;
            hit.beat = beat;
            hit.length = mapped.length * scale;
            hit.velocity = vel;
            hit.swingable = true;
            hit.fill = true;
            hit.articulation = "fill.exempla";
            hits.push_back (hit);
            ++emitted;
        }
    }

    return emitted > 0;
}

// ---------------------------------------------------------------------------
// R20 DR8: percussion, a second layer over the kit.
// ---------------------------------------------------------------------------

/** The mode a bar plays: auto joins a section only once it lifts above verse level.
    UNVERIFIED thresholds: chorus energy is 0.85 and intro 0.30 in the default map. */
juce::String percussionModeForBar (const DrummerRequest& request, const BandContext& context,
                                   int bar, double barLength, double scale)
{
    const auto mode = request.percussion;

    if (mode != "auto")
        return mode;

    const double beat = (static_cast<double> (bar) + 0.5) * barLength * scale;
    const double energy = juce::jlimit (0.0, 1.0, context.energyAt (beat));

    if (energy >= 0.78)
        return "claps";

    if (energy >= 0.60)
        return "tambourine";

    return "off";
}

bool fillCoversBar (const std::vector<FillSpan>& fills, int bar)
{
    for (const auto& span : fills)
        if (span.bar == bar)
            return true;

    return false;
}

/** The velocity the hats play at a slot, so the shaker doubles the hat table instead of
    inventing a second dynamics curve. A slot without a hat takes the style contour. */
int hatVelocityAtSlot (const std::vector<RawHit>& hits, double beat, const StyleProfile& style)
{
    for (const auto& hit : hits)
        if ((hit.piece == DrumPiece::hatClosed || hit.piece == DrumPiece::hatOpen
             || hit.piece == DrumPiece::hatPedal)
            && std::abs (hit.beat - beat) < 1.0e-6)
            return hit.velocity;

    return style.hatNormalVelocity + hatContour (4, beat);
}

void appendPercussion (std::vector<RawHit>& hits, const DrummerRequest& request,
                       const StyleProfile& style, const BandContext& context,
                       double scale, const std::vector<FillSpan>& fills)
{
    const double barLength = static_cast<double> (request.beatsPerBar);
    const int grooveBars = grooveBarsFor (request);

    for (int bar = 0; bar < grooveBars; ++bar)
    {
        if (fillCoversBar (fills, bar))
            continue;

        const auto mode = percussionModeForBar (request, context, bar, barLength, scale);
        const double barStart = static_cast<double> (bar) * barLength;

        if (mode == "shaker")
        {
            // A3-07: Perc Complexity thins or fills the percussion layer. Without the key
            // (-1) the layer keeps its shipped 16th grid.
            const double percComplexity = pieceComplexity (request.percComplexity, request.complexity);
            const double step = request.percComplexity < 0.0
                                    ? 0.25
                                    : (percComplexity >= 0.66 ? 0.25
                                                              : (percComplexity >= 0.33 ? 0.5 : 1.0));

            for (double position = 0.0; position < barLength - kEpsilon; position += step)
            {
                const double beat = (barStart + position) * scale;

                RawHit hit;
                hit.piece = DrumPiece::shaker;
                hit.pitch = 70;                    // GM maracas, the shaker row
                hit.beat = beat;
                hit.length = 0.1 * scale;
                hit.velocity = juce::jlimit (1, 127, hatVelocityAtSlot (hits, beat, style)
                                                       + intensityShift (request.intensity, 0.4));
                hit.swingable = true;
                hit.articulation = "percussion.shaker";
                hits.push_back (hit);
            }
        }
        else if (mode == "tambourine")
        {
            const auto* section = context.sectionAt (barStart * scale);
            const bool chorus = section != nullptr && section->role == SectionRole::chorus;
            const double step = chorus ? 0.5 : 1.0;
            const double first = chorus ? 0.0 : 1.0;

            for (double position = first; position < barLength - kEpsilon; position += step)
            {
                if (! chorus && ! sameGrid (position, 1.0) && ! sameGrid (position, barLength - 1.0))
                    continue;

                RawHit hit;
                hit.piece = DrumPiece::tambourine;
                hit.pitch = 54;
                hit.beat = (barStart + position) * scale;
                hit.length = 0.12 * scale;
                hit.velocity = juce::jlimit (1, 127, style.snareVelocity - 6
                                                       + intensityShift (request.intensity, 0.6));
                hit.swingable = true;
                hit.articulation = "percussion.tambourine";
                hits.push_back (hit);
            }
        }
    }
}

/** Claps layer the backbeat behind the snare by a few milliseconds. They are added after
    the performance pass so the spread is the written one and does not drift with the kit. */
void appendClaps (std::vector<RawHit>& hits, const DrummerRequest& request,
                  const StyleProfile& style, const BandContext& context,
                  double scale, const std::vector<FillSpan>& fills)
{
    const double barLength = static_cast<double> (request.beatsPerBar);
    const int grooveBars = grooveBarsFor (request);
    const double bpm = juce::jmax (20.0, request.bpm);
    const auto spreadStream = players::stream (request.seed, players::tag ("drum.clapSpread"));

    for (int bar = 0; bar < grooveBars; ++bar)
    {
        if (fillCoversBar (fills, bar))
            continue;

        if (percussionModeForBar (request, context, bar, barLength, scale) != "claps")
            continue;

        const double barStart = static_cast<double> (bar) * barLength;
        std::vector<double> backbeats { 1.0, 3.0 };

        if (request.beatsPerBar != 4)
            backbeats = { 1.0, barLength - 1.0 };

        for (double position : backbeats)
        {
            if (position >= barLength - kEpsilon)
                continue;

            double base = (barStart + position) * scale;

            for (const auto& hit : hits)
                if (hit.piece == DrumPiece::snare && std::abs (hit.beat - base) < 0.1)
                {
                    base = hit.beat;
                    break;
                }

            const auto absBar = static_cast<juce::uint32> (context.regionStartBar + bar);
            const double u = players::unit (spreadStream, absBar,
                                            static_cast<juce::uint32> (slotTickOf (position)));

            RawHit hit;
            hit.piece = DrumPiece::clap;
            hit.pitch = kClapPitch;
            // UNVERIFIED: the clap sits 3 to 8 ms behind the snare, a session layer spread.
            hit.beat = base + players::msToBeats (3.0 + 5.0 * u, bpm);
            hit.length = 0.2 * scale;
            hit.velocity = juce::jlimit (1, 127, style.snareVelocity - 2
                                                   + intensityShift (request.intensity, 0.8));
            hit.swingable = false;
            hit.articulation = "percussion.clap";
            hits.push_back (hit);
        }
    }
}

// ---------------------------------------------------------------------------
// R20 DR9: brush sweeps.
// ---------------------------------------------------------------------------

/** A sweep runs under the taps on every beat. The brush ballad kit maps no sweep pad in
    the DrumMap, so the closest available articulation (the snare) plays it unless a pad
    note is supplied. */
void appendBrushSweeps (std::vector<RawHit>& hits, const DrummerRequest& request,
                        const StyleProfile& style, const BandContext& context, double scale)
{
    if (! brushUsesSweeps (request, style))
        return;

    const double barLength = static_cast<double> (request.beatsPerBar);
    const int grooveBars = grooveBarsFor (request);
    const bool mapped = request.sweepNote >= 0;
    const int pitch = mapped ? request.sweepNote : kSnarePitch;
    const auto piece = mapped ? DrumPiece::other : DrumPiece::snareGhost;

    for (int bar = 0; bar < grooveBars; ++bar)
    {
        if (barLaysOut (context, bar))
            continue;

        for (double position = 0.0; position < barLength - kEpsilon; position += 1.0)
        {
            const double outBeat = (static_cast<double> (bar) * barLength + position) * scale;
            if (! mapped)
            {
                const bool snareHere = std::any_of (hits.begin(), hits.end(), [outBeat] (const RawHit& h) {
                    return (h.piece == DrumPiece::snare || h.piece == DrumPiece::snareRim)
                           && std::abs (h.beat - outBeat) < 1.0e-4;
                });
                if (snareHere)
                    continue;
            }

            RawHit hit;
            hit.piece = piece;
            hit.pitch = pitch;
            hit.beat = outBeat;
            hit.length = 0.9 * scale;
            hit.velocity = mapped ? juce::jlimit (1, 127, style.hatNormalVelocity + 24
                                                              + intensityShift (request.intensity, 0.5))
                                  : juce::jlimit (20, 44, style.hatNormalVelocity / 2 + 6);
            hit.swingable = true;
            hit.articulation = "brush.sweep";
            hits.push_back (hit);
        }
    }
}

// ---------------------------------------------------------------------------
// R20 I3: the band's decided pushes.
// ---------------------------------------------------------------------------

/** A push plays a kick and a crash on the eighth before the section. The anticipation is
    measured in written beats, so half time keeps the same eighth, and the crash is the
    lead hand while the kick is the foot. */
// N3: the beat a decided push anticipates section i on. A push may crash here even though the
// bar is not a planned crash bar, because the crash is the push and lands on the section's first bar.
static double pushAnticipationBeat (const BandContext& context, std::size_t section)
{
    return context.sections[section].startBeat - (context.isOddMeter() ? context.pulseBeats() : 0.5);
}

void appendPushes (std::vector<RawHit>& hits,
                   const DrummerRequest& request,
                   const StyleProfile& style,
                   const BandContext& context,
                   double scale)
{
    const auto& pushes = context.decisions.pushIntoSection;

    for (std::size_t i = 0; i < context.sections.size() && i < pushes.size(); ++i)
    {
        if (! pushes[i])
            continue;

        // K-01: an odd meter anticipates by its own pulse (an eighth in 9/8, a quarter in
        // 5/4), not by a fixed eighth.
        const double anticipation = pushAnticipationBeat (context, i);

        if (anticipation < 0.0 || anticipation >= context.regionLengthBeats - kEpsilon
            || barLaysOut (context, context.barOf (anticipation)))
            continue;

        bool hasKick = false, hasCrash = false;

        for (const auto& hit : hits)
        {
            if (std::abs (hit.beat - anticipation) > 0.02)
                continue;

            hasKick = hasKick || hit.piece == DrumPiece::kick;
            hasCrash = hasCrash || hit.piece == DrumPiece::crash;
        }

        if (! hasKick)
        {
            RawHit kick;
            kick.piece = DrumPiece::kick;
            kick.pitch = kKickPitch;
            kick.beat = anticipation;
            kick.length = 0.25 * scale;
            kick.velocity = style.kickVelocity + intensityShift (request.intensity, 1.0);
            kick.swingable = true;
            kick.articulation = "push";
            hits.push_back (kick);
        }

        if (! hasCrash)
        {
            RawHit crash;
            crash.piece = DrumPiece::crash;
            crash.pitch = request.crashNote;
            crash.beat = anticipation;
            crash.length = 1.0 * scale;
            crash.velocity = 116 + juce::roundToInt (6.0 * clamp01 (request.intensity));
            crash.swingable = true;
            crash.articulation = "push";
            hits.push_back (crash);
        }
    }
}

// ---------------------------------------------------------------------------
// A3-09: per group pattern strings.
// ---------------------------------------------------------------------------

int patternGroupOfPiece (DrumPiece piece) noexcept
{
    switch (piece)
    {
        case DrumPiece::kick:
        case DrumPiece::snare:
        case DrumPiece::snareGhost:
        case DrumPiece::sideStick:
        case DrumPiece::snareRim:
        case DrumPiece::clap:       return 0;
        case DrumPiece::hatClosed:
        case DrumPiece::hatOpen:
        case DrumPiece::hatPedal:   return 1;
        case DrumPiece::crash:
        case DrumPiece::ride:
        case DrumPiece::rideBell:
        case DrumPiece::china:      return 2;
        case DrumPiece::tomLow:
        case DrumPiece::tomMid:
        case DrumPiece::tomHigh:    return 3;
        case DrumPiece::shaker:
        case DrumPiece::tambourine: return 4;
        default:                    return -1;
    }
}

DrumPiece pieceFromId (const juce::String& id)
{
    for (int i = 0; i < 20; ++i)
        if (drumPieceId (static_cast<DrumPiece> (i)) == id)
            return static_cast<DrumPiece> (i);

    return DrumPiece::other;
}

/** The piece a main cell plays when its pattern carries no piece id. */
DrumPiece defaultPatternPiece (int group, int cell, int cellsPerBar, double barLength)
{
    if (group == 0)
    {
        if (cellsPerBar > 0 && sameGrid (barLength, 4.0))
        {
            const double position = static_cast<double> (cell) * barLength / static_cast<double> (cellsPerBar);

            if (sameGrid (position, 1.0) || sameGrid (position, 3.0))
                return DrumPiece::snare;
        }

        return DrumPiece::kick;
    }

    if (group == 1) return DrumPiece::hatClosed;
    if (group == 2) return cell == 0 ? DrumPiece::crash : DrumPiece::ride;
    if (group == 3) return DrumPiece::tomMid;
    return DrumPiece::shaker;
}

int defaultPatternVelocity (int group, DrumPiece piece, const StyleProfile& style, const DrummerRequest& request)
{
    const int shift = intensityShift (request.intensity, group == 0 ? 1.0 : 0.6);

    switch (group)
    {
        case 0:  return (piece == DrumPiece::snare || piece == DrumPiece::clap ? style.snareVelocity
                                                                              : style.kickVelocity) + shift;
        case 1:  return style.hatNormalVelocity + shift;
        case 2:  return style.rideNormalVelocity + shift;
        case 3:  return style.snareVelocity + shift;
        default: return style.hatNormalVelocity + shift;
    }
}

/**
    A3-09 (R20 DR12): imposes the per group pattern on the generated hits. A `.` cell removes
    its group's hits, a `2` cell always plays and takes the table velocity, and a `1` cell
    plays with probability max(0, 2 * (complexity - 0.5)). A main cell with no generated hit
    gains one, so the corpus score's mains are forced, not just filtered.
*/
void applyPattern (std::vector<RawHit>& hits,
                   const DrummerRequest& request,
                   const StyleProfile& style,
                   const BandContext& context,
                   int grooveBars,
                   double scale)
{
    const auto& pattern = request.pattern;

    if (pattern.isEmpty() || std::abs (scale - 1.0) > 1.0e-9)
        return;

    const int cellsPerBar = pattern.cellsPerBar();
    const double barLength = static_cast<double> (request.beatsPerBar);

    if (cellsPerBar <= 0 || barLength <= 0.0)
        return;

    const int patternBars = juce::jmax (1, pattern.bars);
    const double complexity = clamp01 (request.complexity);
    const double probableChance = juce::jmax (0.0, 2.0 * (complexity - 0.5));
    const auto drawStream = players::stream (request.seed, players::tag ("drum.pattern"));
    const auto gm = DrumMap::generalMidi();

    auto symbolAt = [&pattern, cellsPerBar, patternBars] (int group, int bar, int cell) -> char
    {
        const auto& cells = pattern.cellStrings[group];

        if (cells.isEmpty())
            return '.';

        const int index = (bar % patternBars) * cellsPerBar + cell;

        return index >= 0 && index < cells.length() ? cells[index] : '.';
    };

    auto drawPasses = [&drawStream, &context, probableChance] (int group, int bar, int cell)
    {
        if (probableChance <= 0.0)
            return false;

        const auto absBar = static_cast<std::uint32_t> (context.regionStartBar + bar);
        const auto slot = static_cast<std::uint32_t> (group * 4096 + cell);

        return players::unit (drawStream, absBar, slot, players::tag ("patternProb")) < probableChance;
    };

    auto locate = [&] (const RawHit& hit, int& group, int& bar, int& cell)
    {
        group = patternGroupOfPiece (hit.piece);

        if (group < 0)
            return false;

        bar = static_cast<int> (std::floor (hit.beat / barLength + 1.0e-9));

        if (bar < 0 || bar >= grooveBars)
            return false;

        const double inBar = hit.beat - static_cast<double> (bar) * barLength;
        cell = juce::jlimit (0, cellsPerBar - 1,
                             static_cast<int> (std::llround (inBar * static_cast<double> (cellsPerBar) / barLength)));

        return true;
    };

    // Remove the off cells and the probable cells whose draw failed.
    hits.erase (std::remove_if (hits.begin(), hits.end(), [&] (const RawHit& hit)
    {
        int group = -1, bar = 0, cell = 0;

        if (! locate (hit, group, bar, cell))
            return false;

        const auto symbol = symbolAt (group, bar, cell);

        if (symbol == '.')
            return true;

        if (symbol == '1')
            return ! drawPasses (group, bar, cell);

        return false;
    }), hits.end());

    std::set<std::tuple<int, int, int>> present;

    for (const auto& hit : hits)
    {
        int group = -1, bar = 0, cell = 0;

        if (locate (hit, group, bar, cell))
            present.insert ({ bar, group, cell });
    }

    // Force every main cell and every probable cell whose draw passed.
    for (int bar = 0; bar < grooveBars; ++bar)
    {
        for (int group = 0; group < DrumPattern::groupCount; ++group)
        {
            for (int cell = 0; cell < cellsPerBar; ++cell)
            {
                const auto symbol = symbolAt (group, bar, cell);

                if (symbol == '.')
                    continue;

                if (symbol == '1' && ! drawPasses (group, bar, cell))
                    continue;

                if (present.count ({ bar, group, cell }) > 0)
                    continue;

                const int patternIndex = (bar % patternBars) * cellsPerBar + cell;
                auto piece = defaultPatternPiece (group, cell, cellsPerBar, barLength);

                if (patternIndex < pattern.pieces[group].size()
                    && pattern.pieces[group][patternIndex].isNotEmpty())
                {
                    const auto named = pieceFromId (pattern.pieces[group][patternIndex]);

                    if (named != DrumPiece::other && patternGroupOfPiece (named) == group)
                        piece = named;
                }

                int velocity = 0;

                if (patternIndex < static_cast<int> (pattern.velocities[group].size()))
                    velocity = pattern.velocities[group][static_cast<std::size_t> (patternIndex)];

                if (velocity <= 0)
                    velocity = defaultPatternVelocity (group, piece, style, request);

                RawHit hit;
                hit.piece = piece;
                hit.pitch = gm.noteFor (piece, -1);

                if (hit.pitch < 0)
                    continue;

                hit.beat = static_cast<double> (bar) * barLength
                           + static_cast<double> (cell) * barLength / static_cast<double> (cellsPerBar);
                hit.length = group == 1 ? 0.12 : 0.25;
                hit.velocity = velocity;
                hit.swingable = true;
                hit.articulation = symbol == '2' ? "pattern.main" : "pattern.probable";
                hits.push_back (hit);
            }
        }
    }

    // The mains take their table velocity, whether they were generated or forced.
    for (auto& hit : hits)
    {
        int group = -1, bar = 0, cell = 0;

        if (! locate (hit, group, bar, cell) || symbolAt (group, bar, cell) != '2')
            continue;

        const int patternIndex = (bar % patternBars) * cellsPerBar + cell;

        if (patternIndex < static_cast<int> (pattern.velocities[group].size()))
        {
            const int velocity = pattern.velocities[group][static_cast<std::size_t> (patternIndex)];

            if (velocity > 0)
                hit.velocity = velocity;
        }
    }
}

// ---------------------------------------------------------------------------
// Performance: timing, rebound, limbs.
// ---------------------------------------------------------------------------

bool correlatedVelocity (DrumPiece piece) noexcept
{
    return piece == DrumPiece::kick || piece == DrumPiece::snare
           || piece == DrumPiece::snareGhost || piece == DrumPiece::clap;
}

bool snareFamily (DrumPiece piece) noexcept
{
    return piece == DrumPiece::snare || piece == DrumPiece::snareGhost || piece == DrumPiece::snareRim;
}

/** S2 residual piece id: kick, snare or hat. Toms, crashes and pedals ride the hat curve. */
const char* residualPieceId (DrumPiece piece) noexcept
{
    switch (piece)
    {
        case DrumPiece::kick:      return "kick";
        case DrumPiece::snare:
        case DrumPiece::snareGhost:
        case DrumPiece::snareRim:
        case DrumPiece::sideStick:
        case DrumPiece::clap:      return "snare";
        default:                   return "hat";
    }
}

/** A2-02 (R20 S3): the measured lean is applied at this fraction of its size (UNVERIFIED). */
constexpr double kLeanDepth = 0.6;

void applyPerformanceTiming (std::vector<RawHit>& hits,
                             const DrummerRequest& request,
                             const BandContext& context,
                             const StyleProfile& style,
                             int family,
                             const GrooveStats& stats,
                             const ExemplaCard* exemplaCard)
{
    const double beatsPerBar = context.beatsPerBar();
    const double bpm = juce::jmax (20.0, request.bpm);
    const double humanize = clamp01 (request.humanize) * style.humanizeScale;
    const double feelMs = context.feelOffsetMs();
    const auto timingStream = players::stream (request.seed, players::tag ("drum.timing"));
    const bool hasPw = exemplaCard != nullptr && exemplaCard->v2.present;
    const PhaseWarpProfile pw = hasPw ? PhaseWarp::fromExemplaV2 (exemplaCard->v2) : PhaseWarpProfile {};

    // Absolute bar and slot of a hit, from its straight position (before any shift).
    auto slotKeyOf = [&context, beatsPerBar] (const RawHit& hit)
    {
        const double straight = juce::jmax (0.0, hit.beat);
        const int bar = static_cast<int> (std::floor ((straight + 1e-9) / beatsPerBar));
        const double inBar = straight - static_cast<double> (bar) * beatsPerBar;

        return std::pair<std::uint32_t, std::uint32_t> (
            static_cast<std::uint32_t> (context.regionStartBar + bar),
            static_cast<std::uint32_t> (slotTickOf (inBar)));
    };

    auto isHatOrRide = [] (DrumPiece piece)
    {
        return piece == DrumPiece::hatClosed || piece == DrumPiece::hatOpen
               || piece == DrumPiece::ride || piece == DrumPiece::rideBell;
    };

    // Slots that carry a snare hit. A hat or ride on the same slot is struck by the same
    // motion, so its residual follows the snare's draw (see the loop below).
    std::set<std::pair<std::uint32_t, std::uint32_t>> snareSlots;

    for (const auto& hit : hits)
        if (snareFamily (hit.piece))
            snareSlots.insert (slotKeyOf (hit));

    const auto snareCode = static_cast<std::uint32_t> (static_cast<int> (DrumPiece::snare));

    // A2-02: the measured detrended lean at a position in the beat, in milliseconds.
    auto leanAtQ = [&stats, family] (int q, DrumPiece piece)
    {
        if (family < 0 || ! stats.isBuilt())
            return 0.0;

        const GroovePiece groovePiece = piece == DrumPiece::kick ? GroovePiece::kick
                                       : (snareFamily (piece) ? GroovePiece::snare : GroovePiece::hatClosed);
        return juce::jlimit (-12.0, 12.0, stats.leanMsAtQ (family, groovePiece, q));
    };

    for (auto& hit : hits)
    {
        const double straight = juce::jmax (0.0, hit.beat);
        const int bar = static_cast<int> (std::floor ((straight + 1e-9) / beatsPerBar));
        const double inBar = straight - static_cast<double> (bar) * beatsPerBar;
        const auto absBar = static_cast<std::uint32_t> (context.regionStartBar + bar);
        const auto slot = static_cast<std::uint32_t> (slotTickOf (inBar));
        const auto pieceCode = static_cast<std::uint32_t> (static_cast<int> (hit.piece));

        // Swing or non-isochronous phase-warp from Exempla v2 metadata.
        double swung = straight;
        if (hasPw && ! pw.lowBpmAnchors.empty() && hit.swingable)
            swung = PhaseWarp::warpBeat (straight, beatsPerBar, bpm, pw);
        else if (hit.swingable)
            swung = context.swungBeat (straight);

        // Feel moves every piece the same way (positive is early). The snare leans a
        // little earlier still, so it never flams with the hats.
        const double leanMs = snareFamily (hit.piece) ? -3.0 * request.feel : 0.0;

        // Shared body drift, then the limb's own residual keyed by bar, slot and piece.
        // A hat or ride that shares a slot with a snare hit is coordinated with it: its
        // residual is 0.8 of the snare's draw plus 0.4 of its own, and it leads the snare
        // by 1.5 ms (the four limb rule: the hat sounds slightly before the snare).
        // 2H-A12: a programmed style's shared body drift follows the square of its humanize
        // scale, so the electronic style keeps a 0.04 share and its spread stays under 4 ms.
        const double driftMs = kDriftShare * style.humanizeScale * style.humanizeScale
                               * context.sharedDriftMs (bar, inBar);
        // The timekeeping limbs (closed hat, pedal hat, ride) are the steadiest, so their own
        // draw is scaled to 0.6. The corpus lag one of the hats is about +0.54; the full
        // independent residual dilutes it. Snare, kick, toms and other cymbals are unchanged.
        const bool timekeeper = hit.piece == DrumPiece::hatClosed || hit.piece == DrumPiece::hatPedal
                                || hit.piece == DrumPiece::ride;
        const double ownScale = timekeeper ? 0.6 : 1.0;
        const double ownDraw = ownScale * players::normal (timingStream, absBar, slot, pieceCode);
        const bool hatWithSnare = isHatOrRide (hit.piece) && snareSlots.count (std::pair<std::uint32_t, std::uint32_t> (absBar, slot)) > 0;

        // A2-02 (R20 S2): the S2 residual replaces the hand tuned limb jitter. White plus
        // pink, scaled by the measured sigma of the piece and keyed by the absolute sixteenth.
        // kResidualScale keeps the band that the S2 sigma adds on top of the shared drift
        // inside the Phase 1 humanize acceptance window (UNVERIFIED tuning, Owner A/B).
        // 2H-A09: the style's humanize scale also scales this residual, so a programmed
        // style stays tight at full Humanize.
        constexpr double kResidualScale = 0.85;
        // 2H-A11: the sixteenth index follows the meter's own bar length, so a 6/8 bar is
        // twelve steps and the residual does not repeat a different bar's pattern.
        const int barSteps = juce::jmax (1, static_cast<int> (std::lround (context.beatsPerBar() * 4.0)));
        const auto t16 = static_cast<std::int64_t> (absBar) * barSteps
                         + static_cast<std::int64_t> (std::llround (inBar * 4.0));
        const double pieceResidualMs = kResidualScale * ownScale * style.humanizeScale
                                       * context.residualMs (residualPieceId (hit.piece), t16);
        const double residual = hatWithSnare
            ? style.humanizeScale * (0.8 * kResidualScale * context.residualMs ("snare", t16)) + 0.4 * pieceResidualMs
            : pieceResidualMs;
        const double leadMs = hatWithSnare ? -1.5 : 0.0;

        // A2-02 (R20 S3): the measured sixteenth lean of the non accent kick and snare hits.
        // The measured per phrase means are applied at leanDepth of their size (UNVERIFIED),
        // and never to a hit on the beat itself.
        const int q = ((static_cast<int> (std::llround (inBar * 4.0)) % 4) + 4) % 4;
        const bool exactZeroHumanize = request.humanize <= 1.0e-9;
        const double sixteenthLeanMs = (q != 0 && (correlatedVelocity (hit.piece) || snareFamily (hit.piece)))
                                           ? kLeanDepth * leanAtQ (q, hit.piece)
                                           : 0.0;

        double v2PocketMs = 0.0;
        if (hasPw) {
            if (hit.piece == DrumPiece::kick)
                v2PocketMs = pw.pocketLowMs;
            else if (snareFamily (hit.piece))
                v2PocketMs = pw.pocketMidMs;
            else if (isHatOrRide (hit.piece))
                v2PocketMs = pw.pocketHighMs;
        }

        const double jitterPartMs = driftMs + leadMs + residual;
        double shiftMs = exactZeroHumanize
                             ? (-feelMs + leanMs + sixteenthLeanMs + v2PocketMs)
                             : (-feelMs + leanMs + sixteenthLeanMs + v2PocketMs + jitterPartMs);
        if (hasPw && snareFamily (hit.piece) && pw.maxSnareJitterMs < 9.5)
            shiftMs = PhaseWarp::clampSnareResidualMs (shiftMs, pw);

        hit.beat = juce::jmax (0.0, swung + players::msToBeats (shiftMs, bpm));

        // Velocity follows the same residual on the pieces that the body moves
        // together. Hats and cymbals keep no link to their timing.
        if (! hit.fill && style.velocityCorrelation > 0.0 && correlatedVelocity (hit.piece))
            hit.velocity += juce::roundToInt (ownDraw * 2.5 * humanize * style.velocityCorrelation);
    }
}

/** A-08: one hand never strikes two fill notes inside the named floor. The sticking pass
    alternates R and L; a stroke whose hand is still inside the floor is left out, so a
    fast fill thins to what a single hand can play instead of writing an impossible one. */
void applyFillStickingFloor (std::vector<RawHit>& hits, double bpm)
{
    if (hits.empty())
        return;

    std::vector<std::size_t> order (hits.size());
    std::iota (order.begin(), order.end(), std::size_t { 0 });

    std::stable_sort (order.begin(), order.end(), [&hits] (std::size_t a, std::size_t b)
    {
        return hits[a].beat < hits[b].beat;
    });

    double lastBeat[2] { -1.0e12, -1.0e12 };
    std::vector<std::size_t> dropped;

    for (const auto index : order)
    {
        const auto& hit = hits[index];

        if (! hit.fill || hit.hand < 0)
            continue;

        const double gapMs = (hit.beat - lastBeat[hit.hand]) * 60000.0 / juce::jmax (20.0, bpm);

        if (gapMs + 1.0e-9 < DrummerGenerator::fillHandFloorMs)
        {
            dropped.push_back (index);
            continue;
        }

        lastBeat[hit.hand] = hit.beat;
    }

    std::sort (dropped.rbegin(), dropped.rend());

    for (const auto index : dropped)
        hits.erase (hits.begin() + static_cast<std::ptrdiff_t> (index));
}

void applyReboundTaper (std::vector<RawHit>& hits, const DrummerRequest& request)
{
    const double bpm = juce::jmax (20.0, request.bpm);
    const int taper = juce::roundToInt (6.0 + 6.0 * clamp01 (request.humanize));

    std::vector<std::size_t> order (hits.size());
    std::iota (order.begin(), order.end(), std::size_t { 0 });

    std::stable_sort (order.begin(), order.end(), [&hits] (std::size_t a, std::size_t b)
    {
        if (hits[a].piece != hits[b].piece)
            return static_cast<int> (hits[a].piece) < static_cast<int> (hits[b].piece);

        return hits[a].beat < hits[b].beat;
    });

    for (std::size_t k = 1; k < order.size(); ++k)
    {
        auto& previous = hits[order[k - 1]];
        auto& current = hits[order[k]];

        if (previous.piece != current.piece || previous.fill || current.fill)
            continue;

        // A shaker and a tambourine follow the hat table, not the stick rebound.
        if (current.piece == DrumPiece::shaker || current.piece == DrumPiece::tambourine)
            continue;

        const double gapMs = (current.beat - previous.beat) * 60000.0 / bpm;

        if (gapMs < kReboundWindowMs)
            current.velocity -= taper;
    }
}

void enforceVelocityFamilies (std::vector<RawHit>& hits,
                              const DrummerRequest& request,
                              const StyleProfile& style)
{
    const int gap = gapUnits (style, request.dynamics);
    const int accent = style.snareVelocity + intensityShift (request.intensity, 1.0);
    const int ghostCeiling = accent - gap + 2;
    const int accentFloor = accent - gap + 8;

    for (auto& hit : hits)
    {
        if (hit.piece == DrumPiece::snareGhost)
            hit.velocity = std::min (hit.velocity, ghostCeiling);
        else if (hit.piece == DrumPiece::snare && ! hit.fill)
            hit.velocity = std::max (hit.velocity, accentFloor);
    }
}

bool isHandPiece (DrumPiece piece) noexcept
{
    switch (piece)
    {
        case DrumPiece::snare:
        case DrumPiece::snareGhost:
        case DrumPiece::sideStick:
        case DrumPiece::snareRim:
        case DrumPiece::clap:
        case DrumPiece::hatClosed:
        case DrumPiece::hatOpen:
        case DrumPiece::ride:
        case DrumPiece::rideBell:
        case DrumPiece::crash:
        case DrumPiece::china:
        case DrumPiece::tomLow:
        case DrumPiece::tomMid:
        case DrumPiece::tomHigh:
            return true;
        default:
            return false;
    }
}

bool isCrashOrTom (DrumPiece piece) noexcept
{
    return piece == DrumPiece::crash || piece == DrumPiece::tomLow
           || piece == DrumPiece::tomMid || piece == DrumPiece::tomHigh;
}

bool isHatOrRide (DrumPiece piece) noexcept
{
    return piece == DrumPiece::hatClosed || piece == DrumPiece::hatOpen
           || piece == DrumPiece::ride || piece == DrumPiece::rideBell;
}

/** Lower values go first when a window has too many hands: hats before the snare. */
int removalRank (DrumPiece piece) noexcept
{
    switch (piece)
    {
        case DrumPiece::hatClosed:   return 0;
        case DrumPiece::hatOpen:     return 1;
        case DrumPiece::ride:        return 2;
        case DrumPiece::rideBell:    return 3;
        case DrumPiece::snareGhost:  return 4;
        case DrumPiece::clap:        return 5;
        case DrumPiece::sideStick:   return 6;
        case DrumPiece::tomLow:
        case DrumPiece::tomMid:
        case DrumPiece::tomHigh:     return 7;
        case DrumPiece::china:       return 8;
        case DrumPiece::crash:       return 9;
        case DrumPiece::snare:
        case DrumPiece::snareRim:    return 10;
        default:                     return 11;
    }
}

double millisecondsOf (const RawHit& hit, double bpm) noexcept
{
    return hit.beat * 60000.0 / bpm;
}

/** A crash or tom takes the hat or ride at its slot, so the pedal hat is the only hat that stays. */
void applyCrashAndTomRule (std::vector<RawHit>& hits, std::vector<bool>& removed, double bpm)
{
    // E2-15: sort crash/tom ms once and test hats/rides via lower_bound.
    std::vector<double> crashOrTomMs;
    for (std::size_t c = 0; c < hits.size(); ++c)
        if (! removed[c] && isCrashOrTom (hits[c].piece))
            crashOrTomMs.push_back (millisecondsOf (hits[c], bpm));

    if (crashOrTomMs.empty())
        return;

    std::sort (crashOrTomMs.begin(), crashOrTomMs.end());

    for (std::size_t h = 0; h < hits.size(); ++h)
    {
        if (removed[h] || ! isHatOrRide (hits[h].piece))
            continue;

        const double t = millisecondsOf (hits[h], bpm);
        auto it = std::lower_bound (crashOrTomMs.begin(), crashOrTomMs.end(), t - kLimbWindowMs);
        if (it != crashOrTomMs.end() && std::abs (*it - t) <= kLimbWindowMs)
            removed[h] = true;
    }
}

/** At most two hand pieces in any 15 ms window. Hats and rides go first, then the rest by rank. */
void applyLimbWindow (std::vector<RawHit>& hits, std::vector<bool>& removed, double bpm)
{
    std::vector<std::size_t> hand;

    for (std::size_t i = 0; i < hits.size(); ++i)
        if (isHandPiece (hits[i].piece) && hits[i].articulation != "brush.sweep")
            hand.push_back (i);

    std::stable_sort (hand.begin(), hand.end(), [&hits] (std::size_t a, std::size_t b)
    {
        return hits[a].beat < hits[b].beat;
    });

    for (std::size_t a = 0; a < hand.size(); ++a)
    {
        if (removed[hand[a]])
            continue;

        const double startMs = millisecondsOf (hits[hand[a]], bpm);
        std::vector<std::size_t> window;

        for (std::size_t b = a; b < hand.size() && millisecondsOf (hits[hand[b]], bpm) <= startMs + kLimbWindowMs; ++b)
            if (! removed[hand[b]])
                window.push_back (hand[b]);

        while (window.size() > 2)
        {
            auto victim = window.begin();

            for (auto it = window.begin(); it != window.end(); ++it)
                if (removalRank (hits[*it].piece) <= removalRank (hits[*victim].piece))
                    victim = it;

            removed[*victim] = true;
            window.erase (victim);
        }
    }
}

void applyPieceMask (std::vector<RawHit>& hits, std::vector<bool>& removed,
                     const DrummerRequest& request)
{
    auto allowed = [&request] (DrumPiece p) noexcept {
        const auto bit = static_cast<unsigned int> (p);
        return bit >= 32u || ((request.pieceMask >> bit) & 1u) != 0u;
    };

    const bool rideAllowed = allowed (DrumPiece::ride);
    const bool hatClosedAllowed = allowed (DrumPiece::hatClosed);
    const bool hatOpenAllowed = allowed (DrumPiece::hatOpen);
    const bool hatAllowed = hatClosedAllowed || hatOpenAllowed;

    for (std::size_t i = 0; i < hits.size(); ++i)
    {
        if (removed[i])
            continue;

        if ((hits[i].piece == DrumPiece::ride || hits[i].piece == DrumPiece::rideBell)
            && ! rideAllowed && hatAllowed)
        {
            const bool wantOpen = (hits[i].piece == DrumPiece::rideBell && hatOpenAllowed && request.hatOpenness >= 0.45)
                                  || ! hatClosedAllowed;
            hits[i].piece = wantOpen ? DrumPiece::hatOpen : DrumPiece::hatClosed;
            hits[i].pitch = wantOpen ? request.openHatNote : request.closedHatNote;
            hits[i].articulation = wantOpen ? "hihat.open" : "hihat.closed";
            continue;
        }

        if ((hits[i].piece == DrumPiece::hatClosed || hits[i].piece == DrumPiece::hatOpen)
            && ! hatAllowed && rideAllowed)
        {
            hits[i].piece = DrumPiece::ride;
            hits[i].pitch = request.rideNote;
            hits[i].articulation = "ride.bow";
            continue;
        }

        // 2H-A09: the hit knows its piece, so a pitch the map does not name cannot mask it.
        if (! allowed (hits[i].piece))
            removed[i] = true;
    }
}

std::vector<DrumNote> materialise (const std::vector<RawHit>& hits,
                                   const std::vector<bool>& removed,
                                   double limitBeats,
                                   const DrumMap& map,
                                   double bpm)
{
    std::vector<DrumNote> notes;
    notes.reserve (hits.size() + 16);

    // A-06: a hi-hat controller move goes out five milliseconds before the note it shapes.
    const double leadBeats = 5.0 * juce::jmax (20.0, bpm) / 60000.0;

    auto addController = [&notes] (double beat, int value)
    {
        DrumNote note;
        note.pitch = kControllerPitch;
        note.startBeats = beat;
        note.lengthBeats = 0.0;
        note.velocity = value;
        note.channel = kDrumChannel;
        note.articulation = "cc4";
        notes.push_back (note);
    };

    // The hi-hat pedal starts closed. Each open hat sends the open value with the
    // note and the closed value on the next live closed hat, or after its length.
    addController (0.0, map.cc4Value (0.0));

    std::vector<double> closedBeats;

    for (std::size_t i = 0; i < hits.size(); ++i)
        if (! removed[i] && hits[i].piece == DrumPiece::hatClosed && hits[i].beat < limitBeats - 1e-9)
            closedBeats.push_back (hits[i].beat);

    std::sort (closedBeats.begin(), closedBeats.end());

    for (std::size_t i = 0; i < hits.size(); ++i)
    {
        if (removed[i] || hits[i].beat >= limitBeats - 0.01)
            continue;

        const auto& hit = hits[i];
        const double maxAvail = juce::jmax (0.01, limitBeats - hit.beat);

        DrumNote note;
        note.pitch = hit.pitch;
        note.startBeats = hit.beat;
        note.lengthBeats = hit.length <= 0.0 ? 0.0 : juce::jmin (maxAvail, std::max (0.03125, hit.length));
        // 2H-A11: every written hit stays audible; a sparse measured slot cannot fall under
        // the floor (UNVERIFIED floor, shared with the measured velocity fallback).
        note.velocity = juce::jlimit (kMeasuredVelocityFloor, 127, hit.velocity);
        note.channel = kDrumChannel;
        note.muted = false;
        note.articulation = hit.articulation;
        notes.push_back (note);

        if (hit.piece == DrumPiece::hatOpen)
        {
            addController (juce::jmax (0.0, hit.beat - leadBeats), map.cc4Value (1.0));

            const auto next = std::upper_bound (closedBeats.begin(), closedBeats.end(), hit.beat + 1e-9);

            if (next != closedBeats.end())
                addController (juce::jmax (0.0, *next - leadBeats), map.cc4Value (0.0));
            else if (hit.beat + hit.length < limitBeats - 1e-9)
                addController (juce::jmax (0.0, hit.beat + hit.length - leadBeats), map.cc4Value (0.0));
        }
    }

    std::stable_sort (notes.begin(), notes.end(), [] (const DrumNote& a, const DrumNote& b)
    {
        if (a.startBeats != b.startBeats)
            return a.startBeats < b.startBeats;

        if (a.pitch != b.pitch)
            return a.pitch < b.pitch;

        return a.articulation < b.articulation;
    });

    return notes;
}

DrummerRequest normalised (const DrummerRequest& input)
{
    DrummerRequest r = input;

    r.style = input.style.trim().toLowerCase();

    if (r.style.isEmpty())
        r.style = "rock";

    r.bars = juce::jlimit (1, kMaxPlayerBars, r.bars);
    r.beatsPerBar = juce::jlimit (1, 16, r.beatsPerBar);
    r.bpm = juce::jlimit (20.0, 400.0, r.bpm);
    r.complexity = clamp01 (r.complexity);
    r.intensity = clamp01 (r.intensity);
    r.ghostAmount = clamp01 (r.ghostAmount);
    r.dynamics = clamp01 (r.dynamics);
    r.feel = juce::jlimit (-1.0, 1.0, r.feel);
    r.humanize = clamp01 (r.humanize);
    r.swing = clamp01 (r.swing);
    r.fills = clamp01 (r.fills);
    r.fillComplexity = clamp01 (r.fillComplexity);
    r.followStrength = clamp01 (r.followStrength);
    r.variation = clamp01 (r.variation);
    r.hatOpenness = clamp01 (r.hatOpenness);
    r.kickComplexity = juce::jlimit (-1.0, 1.0, r.kickComplexity);
    r.snareComplexity = juce::jlimit (-1.0, 1.0, r.snareComplexity);
    r.hatComplexity = juce::jlimit (-1.0, 1.0, r.hatComplexity);
    r.percComplexity = juce::jlimit (-1.0, 1.0, r.percComplexity);
    r.hatRollWindow = (r.hatRollWindow == 0.25 || r.hatRollWindow == 0.5) ? r.hatRollWindow : 0.0;
    r.hatRollRate = (r.hatRollRate == 24 || r.hatRollRate == 32) ? r.hatRollRate : 0;

    const auto percussionId = input.percussion.trim().toLowerCase();
    r.percussion = (percussionId == "tambourine" || percussionId == "shaker"
                    || percussionId == "claps" || percussionId == "auto")
                       ? percussionId : juce::String ("off");

    const auto brushId = input.brushMode.trim().toLowerCase();
    r.brushMode = (brushId == "taps" || brushId == "sweep" || brushId == "auto")
                      ? brushId : juce::String ("off");

    r.sweepNote = (input.sweepNote >= 0 && input.sweepNote <= 127) ? input.sweepNote : -1;

    auto clampNote = [] (int value, int fallback)
    {
        return (value >= 0 && value <= 127) ? value : fallback;
    };

    r.crashNote = clampNote (r.crashNote, 49);
    r.rideNote = clampNote (r.rideNote, 51);
    r.openHatNote = clampNote (r.openHatNote, 46);
    r.closedHatNote = clampNote (r.closedHatNote, 42);
    r.pedalHatNote = clampNote (r.pedalHatNote, 44);

    return r;
}

} // namespace

std::vector<DrumNote> DrummerGenerator::generate (const DrummerRequest& rawRequest)
{
    const auto request = normalised (rawRequest);

    BandContext context;
    context.regionLengthBeats = static_cast<double> (request.bars) * static_cast<double> (request.beatsPerBar);
    context.regionStartBar = 0;
    context.pocket.bpm = request.bpm;
    context.pocket.beatsPerBar = request.beatsPerBar;
    context.pocket.beatUnit = 1.0;
    context.pocket.swing = request.swing;
    context.pocket.swingSixteenths = request.swingSixteenths;
    context.pocket.feel = request.feel;
    context.pocket.humanize = request.humanize;
    context.pocket.bandSeed = request.seed;

    return generate (request, context);
}

void DrummerGenerator::applySectionEnergy (std::vector<DrumNote>& notes, const BandContext& context,
                                           const DrummerRequest& request)
{
    if (context.sections.empty() || notes.empty())
        return;

    const auto sectionIndex = [&context] (const SectionSpan* section)
    {
        return section != nullptr ? static_cast<std::size_t> (section - context.sections.data()) : context.sections.size();
    };

    const auto isKitHit = [] (const DrumNote& note)
    {
        return note.pitch != 4 && note.articulation != "ghost" && note.articulation != "cc4"
               && ! note.articulation.startsWith ("percussion.");
    };

    // One factor per section, from the mean of its kit hits.
    std::vector<double> sums (context.sections.size(), 0.0);
    std::vector<int> counts (context.sections.size(), 0);

    for (const auto& note : notes)
    {
        const auto index = sectionIndex (context.sectionAt (note.startBeats));

        if (index < context.sections.size() && isKitHit (note))
        {
            sums[index] += note.velocity;
            ++counts[index];
        }
    }

    // N7A1: a bounded additive shift per section, not a multiplier. A multiplier pushed a chorus's accents
    // to 127 and left no headroom; the shift is at most 8 velocity points either way.
    const double intensityShift = (clamp01 (request.intensity) - 0.5) * 20.0;
    std::vector<double> shifts (context.sections.size(), 0.0);

    for (std::size_t i = 0; i < context.sections.size(); ++i)
        if (counts[i] > 0 && sums[i] > 0.0)
        {
            const double target = BandContext::levelForEnergy (context.sections[i].energy) + intensityShift;
            shifts[i] = juce::jlimit (-8.0, 8.0, target - sums[i] / counts[i]);
        }

    const bool openHatAllowed = ((request.pieceMask >> static_cast<unsigned int> (DrumPiece::hatOpen)) & 1u) != 0u;

    for (auto& note : notes)
    {
        const auto index = sectionIndex (context.sectionAt (note.startBeats));

        if (index >= context.sections.size() || ! isKitHit (note))
            continue;

        // N7A1: a raise never takes a hit above 118, so an accent keeps its headroom. Crashes and chinas
        // keep the full raise. A hit already above 118 stays where it was.
        const int original = note.velocity;
        int raised = original + juce::roundToInt (shifts[index]);
        const bool crashLike = note.pitch == 49 || note.pitch == 52 || note.pitch == 55 || note.pitch == 57;

        if (shifts[index] > 0.0 && ! crashLike)
            raised = juce::jmin (raised, juce::jmax (original, 118));

        note.velocity = juce::jlimit (1, 127, raised);

        // N6: the arc. A chorus-level section opens the hat on the offbeats of beats 2 and 4.
        const auto& section = context.sections[index];
        const double barLength = juce::jmax (1.0, context.beatsPerBar());
        const double inBar = std::fmod (note.startBeats, barLength);
        const double offbeat = inBar - std::floor (inBar);
        const auto beatInBar = static_cast<long long> (std::floor (inBar));

        if (openHatAllowed && BandContext::isChorusLevel (section.energy) && note.pitch == 42
            && std::abs (offbeat - 0.5) < 1.0e-3 && beatInBar % 2 == 1)
        {
            note.pitch = 46;
            note.articulation = "open";
        }
    }
}

std::vector<DrumNote> DrummerGenerator::generate (const DrummerRequest& rawRequest, const BandContext& context)
{
    const auto request = normalised (rawRequest);
    const bool oddMeter = context.isOddMeter();
    auto style = styleProfileFor (request.style);

    const ExemplaCard* exemplaCard = nullptr;
    if (style.fallback)
    {
        exemplaCard = ExemplaLibrary::shared().findDrumStyle (
            request.style, context.pocket.beatsPerBar, context.meterDenominator());
        if (exemplaCard != nullptr)
        {
            style.id = "exempla:" + exemplaCard->id;
            style.fallback = false;
            style.humanizeScale = exemplaCard->genre.equalsIgnoreCase ("Electronic") ? 0.22 : 1.0;
            style.tripletFills = (exemplaCard->feel.equalsIgnoreCase ("swing")
                                  || exemplaCard->feel.equalsIgnoreCase ("shuffle"));
        }
    }

    // K-01: an odd meter never plays the rock fallback. A style without a dedicated profile
    // gets the odd meter Turkish pop profile, marked not a fallback, so the group layer owns
    // the take and no warning claims a rock profile answered.
    if (oddMeter && style.fallback)
    {
        style = makeTurkishPop();
        style.id = "oddMeter";
        style.fallback = false;
    }

    const auto map = DrumMap::generalMidi();
    const double scale = timeScaleFor (request);
    const int grooveBars = grooveBarsFor (request);
    const double limitBeats = context.regionLengthBeats > 0.0
                                  ? context.regionLengthBeats
                                  : static_cast<double> (request.bars) * static_cast<double> (request.beatsPerBar);
    const double bpm = juce::jmax (20.0, request.bpm);
    const double fillBarLength = oddMeter ? juce::jmax (0.25, context.beatsPerBar()) : 0.0;
    const auto plan = context.phrasePlan(); // E2-14: compute phrasePlan once per generate
    const auto spans = fillSpansFor (request, style, context, plan, grooveBars, scale, fillBarLength);

    // Receipt for inspect and tests. An odd meter consults no corpus table, so it can never
    // report a corpus choice or a rock profile fallback.
    DrummerGenerationInfo info;
    info.oddMeter = oddMeter;
    info.rulesProfile = style.id;
    info.rockFallback = style.fallback;
    info.barLengthBeats = context.beatsPerBar();
    info.fallbackWarning = style.fallback
                               ? "style " + request.style + " falls back to the rock rules profile"
                               : juce::String();
    info.groupStarts = groupStartsFor (context, 0);

    for (const auto& span : spans)
        info.fillSpans.push_back ({ span.startOut, span.startOut + span.lengthOut });

    std::vector<RawHit> hits;
    hits.reserve (static_cast<std::size_t> (grooveBars) * 40 + 16);

    const auto& stats = GrooveStats::shared();
    const int family = oddMeter ? -1 : rulesFamilyFor (request.style, stats);

    bool playedExempla = false;
    if (exemplaCard != nullptr && exemplaCard->hasGrooveA)
    {
        const double patternBeats = static_cast<double> (exemplaCard->grooveA.totalSteps)
                                    * exemplaCard->grooveA.stepBeats;
        if (! oddMeter || std::abs (patternBeats - context.beatsPerBar()) < 0.05)
        {
            appendExemplaSkeleton (hits, request, *exemplaCard, context, plan, grooveBars, scale);
            info.corpusTablesUsed = false;
            playedExempla = true;
        }
    }

    if (! playedExempla && oddMeter)
    {
        appendGroupedSkeleton (hits, request, style, context, plan, grooveBars);
        info.corpusTablesUsed = false;
    }
    else if (! playedExempla)
    {
        appendSkeleton (hits, request, style, context, plan, grooveBars);
        applyMeasuredVelocities (hits, request, style, context, family, stats);
        applyGhostTarget (hits, request, style, context, plan, grooveBars, family, stats);
        info.corpusTablesUsed = family >= 0 && stats.isBuilt();
    }

    // The hi-hat foot closes on a fill's first beat when an open hat is still ringing.
    std::vector<RawHit> pedals;

    for (const auto& span : spans)
    {
        if (span.tier == FillTier::micro || (span.tier == FillTier::transition && span.direction == TransitionDirection::drop))
            continue;

        for (const auto& hit : hits)
        {
            if (hit.piece == DrumPiece::hatOpen
                && hit.beat < span.startOut - kEpsilon
                && hit.beat + hit.length > span.startOut + kEpsilon)
            {
                RawHit pedal;
                pedal.piece = DrumPiece::hatPedal;
                pedal.pitch = request.pedalHatNote;
                pedal.beat = span.startOut;
                pedal.length = 0.1 * scale;
                pedal.velocity = style.hatNormalVelocity;
                pedal.swingable = false;
                pedal.articulation = "pedal";
                pedals.push_back (pedal);
                break;
            }
        }
    }

    // N7B4: a phrase or a transition replaces the groove it covers. A micro keeps the groove, and a drop thins it.
    auto replacing = spans;
    replacing.clear();

    for (const auto& span : spans)
        if (span.tier == FillTier::phrase || (span.tier == FillTier::transition && span.direction != TransitionDirection::drop))
            replacing.push_back (span);

    eraseHitsInsideFills (hits, replacing);
    hits.insert (hits.end(), pedals.begin(), pedals.end());

    for (const auto& span : spans)
    {
        if (span.tier == FillTier::micro)
        {
            appendMicroNotes (hits, request, style, span, scale, context.pulseBeats());
            continue;
        }

        if (span.tier == FillTier::transition && span.direction == TransitionDirection::drop)
        {
            applyDropToHits (hits, span, scale, context.pulseBeats());
            continue;
        }

        if (! playedExempla || exemplaCard == nullptr
            || ! appendExemplaFill (hits, request, *exemplaCard, span, scale))
        {
            const auto shape = chooseFillShape (request, style,
                                                static_cast<std::uint32_t> (context.regionStartBar + span.bar), span.tier);
            appendFillNotes (hits, request, style, span, shape, scale);
        }

        // N7B4: a landing crash respects the crash rule of the bar it lands on (no crash after a drop).
        const int landingBar = static_cast<int> (std::floor (static_cast<double> (span.bar + 1) * scale + 0.5));
        const bool landingCrashAllowed = context.crashAllowedInBar (plan, landingBar);

        // A heavy fill ends with a crash on the next downbeat. A fill at the region end
        // sets nothing, because that crash would sit past the region. The odd meter group
        // layer already writes a downbeat crash, so the two are never doubled.
        if (span.heavy)
        {
            if (! landingCrashAllowed)
                continue;

            const double crashBeat = span.startOut + span.lengthOut;
            const bool alreadyCrashes = std::any_of (hits.begin(), hits.end(),
                                                     [crashBeat, &request] (const RawHit& hit)
                                                     {
                                                         return hit.piece == DrumPiece::crash
                                                                && hit.pitch == request.crashNote
                                                                && std::abs (hit.beat - crashBeat) < 1.0e-6;
                                                     });

            if (! alreadyCrashes)
            {
                RawHit crash;
                crash.piece = DrumPiece::crash;
                crash.pitch = request.crashNote;
                crash.beat = crashBeat;
                crash.length = 1.0 * scale;
                crash.velocity = 118 + juce::roundToInt (6.0 * request.intensity);
                crash.swingable = false;
                crash.articulation = "crash";
                hits.push_back (crash);
            }
        }
        else if (span.tier == FillTier::phrase && landingCrashAllowed)
        {
            // W0-2 (spec 38 10.2, GMD report 32): a fill that is not heavy lands on a crash
            // about 0.05 + 0.15 * fills of the time (about 10 percent at fills 0.35, 12 at 0.5).
            // The draw has its own stream and tag, so no existing stream shifts. The landing
            // never doubles a crash or china already within 0.25 beats. The piece mask and the
            // region end clamp run later over every hit, as they do for the heavy crash.
            const double crashBeat = span.startOut + span.lengthOut;
            const bool crashNearLanding = std::any_of (hits.begin(), hits.end(),
                                                       [crashBeat] (const RawHit& hit)
                                                       {
                                                           return (hit.piece == DrumPiece::crash
                                                                   || hit.piece == DrumPiece::china)
                                                                  && std::abs (hit.beat - crashBeat) <= 0.25 + 1.0e-9;
                                                       });
            const double chance = 0.05 + 0.15 * clamp01 (request.fills);
            const auto landingStream = players::stream (request.seed, players::tag ("drum.landingCrash"));
            const auto landingAbsBar = static_cast<std::uint32_t> (context.regionStartBar + span.bar);

            if (! crashNearLanding && crashBeat < limitBeats - 1.0e-9
                && players::unit (landingStream, landingAbsBar, static_cast<std::uint32_t> (span.bar),
                                  players::tag ("landingCrash")) < chance)
            {
                RawHit crash;
                crash.piece = DrumPiece::crash;
                crash.pitch = request.crashNote;
                crash.beat = crashBeat;
                crash.length = 1.0 * scale;
                crash.velocity = 110 + juce::roundToInt (6.0 * request.intensity);
                crash.swingable = false;
                crash.articulation = "crash";
                hits.push_back (crash);
            }
        }
    }

    // A region that follows a fill opens with a crash and a kick on the downbeat.
    if (context.previousRegionEndedWithFill)
    {
        // N7B4: the crash on the downbeat follows the crash rule of this region's first bar.
        if (context.crashAllowedInBar (plan, 0))
        {
            RawHit crash;
            crash.piece = DrumPiece::crash;
            crash.pitch = request.crashNote;
            crash.beat = 0.0;
            crash.length = 1.0 * scale;
            crash.velocity = 118 + juce::roundToInt (6.0 * request.intensity);
            crash.swingable = false;
            crash.articulation = "crash";
            hits.push_back (crash);
        }

        const bool hasDownbeatKick = std::any_of (hits.begin(), hits.end(), [] (const RawHit& hit)
        {
            return hit.piece == DrumPiece::kick && hit.beat < kEpsilon;
        });

        if (! hasDownbeatKick)
        {
            RawHit kick;
            kick.piece = DrumPiece::kick;
            kick.pitch = kKickPitch;
            kick.beat = 0.0;
            kick.length = 0.25 * scale;
            kick.velocity = style.kickVelocity + intensityShift (request.intensity, 1.0);
            kick.articulation = "accent";
            hits.push_back (kick);
        }
    }

    appendPushes (hits, request, style, context, scale);

    if (! oddMeter)
    {
        appendPercussion (hits, request, style, context, scale, spans);
        appendBrushSweeps (hits, request, style, context, scale);
    }

    // A3-09: a pattern filters and forces the written hits before the performance pass, so
    // a forced main cell still swings and breathes with the band. Claps are written early
    // when a pattern is on, so an off cell removes them too. A 16 cell pattern is written
    // for a 4/4 bar, so an odd meter keeps the group layer and ignores it.
    if (! request.pattern.isEmpty() && ! oddMeter)
    {
        appendClaps (hits, request, style, context, scale, spans);
        applyPattern (hits, request, style, context, grooveBars, scale);
    }

    applyPerformanceTiming (hits, request, context, style, family, stats, exemplaCard);
    applyFillStickingFloor (hits, bpm);
    applyReboundTaper (hits, request);
    enforceVelocityFamilies (hits, request, style);

    if (request.pattern.isEmpty() && ! oddMeter)
        appendClaps (hits, request, style, context, scale, spans);

    std::vector<bool> removed (hits.size(), false);

    for (std::size_t i = 0; i < hits.size(); ++i)
        if (hits[i].beat >= limitBeats - 1e-9)
            removed[i] = true;

    // N3: a crash sounds only at a section's first bar, the bar after a bigFill, or the song's last bar,
    // or on the anticipation of a decided push. This catches the fill landings and the region start
    // crash alike.
    {
        const double barLen = context.beatsPerBar();
        const auto& pushes = context.decisions.pushIntoSection;

        for (std::size_t i = 0; i < hits.size(); ++i)
        {
            if (removed[i] || hits[i].piece != DrumPiece::crash)
                continue;

            bool pushCrash = false;

            for (std::size_t section = 0; section < context.sections.size() && section < pushes.size(); ++section)
                pushCrash = pushCrash || (pushes[section] && std::abs (hits[i].beat - pushAnticipationBeat (context, section)) <= 0.02);

            if (! pushCrash && ! context.crashAllowedInBar (plan, static_cast<int> (std::floor (hits[i].beat / barLen + 1.0e-6))))
                removed[i] = true;
        }
    }

    applyPieceMask (hits, removed, request);
    applyCrashAndTomRule (hits, removed, bpm);
    applyLimbWindow (hits, removed, bpm);

    auto notes = materialise (hits, removed, limitBeats, map, bpm);
    applySectionEnergy (notes, context, request);
    gLastGenerationInfo = info;
    return notes;
}

DrummerGenerationInfo DrummerGenerator::lastGenerationInfo()
{
    return gLastGenerationInfo;
}

juce::String DrummerGenerator::notesToCanonicalText (const std::vector<DrumNote>& notes)
{
    juce::String text;
    text.preallocateBytes (static_cast<std::size_t> (notes.size()) * 48);

    for (const auto& note : notes)
    {
        const auto startMicroBeats = static_cast<juce::int64> (std::llround (note.startBeats * 100000.0));
        const auto lengthMicroBeats = static_cast<juce::int64> (std::llround (note.lengthBeats * 100000.0));

        text += juce::String (note.pitch) + "|"
              + juce::String (startMicroBeats) + "|"
              + juce::String (lengthMicroBeats) + "|"
              + juce::String (note.velocity) + "|"
              + juce::String (note.channel) + "|"
              + juce::String (note.muted ? 1 : 0) + "|"
              + note.articulation + "\n";
    }

    return text;
}

juce::String DrummerGenerator::goldenHash (const std::vector<DrumNote>& notes)
{
    static constexpr char digits[] = "0123456789abcdef";

    const auto text = notesToCanonicalText (notes);
    const auto* bytes = reinterpret_cast<const unsigned char*> (text.toRawUTF8());
    const auto numBytes = text.getNumBytesAsUTF8();

    std::uint64_t hash = 14695981039346656037ULL;

    for (std::size_t i = 0; i < numBytes; ++i)
    {
        hash ^= static_cast<std::uint64_t> (bytes[i]);
        hash *= 1099511628211ULL;
    }

    juce::String hex;
    hex.preallocateBytes (16);

    for (int shift = 60; shift >= 0; shift -= 4)
    {
        const auto digit = static_cast<int> ((hash >> shift) & 0xfu);
        hex += juce::String::charToString (static_cast<juce::juce_wchar> (digits[digit]));
    }

    return hex;
}

double DrummerGenerator::accentGapForStyle (const juce::String& style, double dynamics)
{
    const auto profile = styleProfileFor (style);
    return profile.accentGap * (0.8 + 0.2 * clamp01 (dynamics));
}

bool DrummerGenerator::isElectronicStyle (const juce::String& style)
{
    const auto id = style.trim().toLowerCase().retainCharacters ("abcdefghijklmnopqrstuvwxyz0123456789");

    // N7A4: electronic is a rules style, so the corpus refuses it and the rules profile plays it.
    if (id == "electronic" || id == "house" || id == "techno" || id == "trap" || id == "boombap"
        || id == "ukgarage" || id == "drumandbass" || id == "dnb" || id == "electro"
        || id == "lofi" || id == "minimal" || id == "triphop" || id == "idm")
        return true;

    const auto* card = ExemplaLibrary::shared().findDrumStyle (style);
    return card != nullptr && card->genre.equalsIgnoreCase ("Electronic");
}

std::vector<int> DrummerGenerator::hatRollVelocities (int startVelocity, int delta, int count)
{
    std::vector<int> velocities;

    if (count <= 0)
        return velocities;

    velocities.reserve (static_cast<std::size_t> (count));

    for (int i = 0; i < count; ++i)
    {
        const double value = static_cast<double> (startVelocity)
                             + static_cast<double> (delta) * static_cast<double> (i)
                                   / static_cast<double> (count);
        velocities.push_back (juce::jlimit (1, 127, static_cast<int> (std::llround (value))));
    }

    return velocities;
}

bool DrumPattern::isEmpty() const noexcept
{
    for (const auto& cells : cellStrings)
        if (cells.isNotEmpty())
            return false;

    return true;
}

int DrumPattern::cellsPerBar() const noexcept
{
    int length = -1;

    for (const auto& cells : cellStrings)
    {
        if (cells.isEmpty())
            continue;

        for (const auto character : cells)
            if (character != '.' && character != '1' && character != '2')
                return 0;

        if (length < 0)
            length = cells.length();
        else if (cells.length() != length)
            return 0;
    }

    if (length <= 0 || bars <= 0 || (length % bars) != 0)
        return 0;

    return length / bars;
}

DrumPattern DrumPattern::fromVar (const juce::var& pattern, juce::String* error)
{
    static const char* groupIds[groupCount] = { "kickSnare", "hats", "cymbals", "toms", "percussion" };

    DrumPattern result;
    auto* object = pattern.getDynamicObject();

    if (object == nullptr)
    {
        if (error != nullptr)
            *error = "a pattern must be an object";

        return {};
    }

    result.bars = juce::jlimit (1, 8, static_cast<int> (object->getProperty ("bars")));
    const auto groups = object->getProperty ("groups");
    const auto velocities = object->getProperty ("velocities");
    const auto pieces = object->getProperty ("pieces");

    for (int group = 0; group < groupCount; ++group)
    {
        if (auto* groupObject = groups.getDynamicObject())
            result.cellStrings[group] = groupObject->getProperty (groupIds[group]).toString();

        if (auto* velocityObject = velocities.getDynamicObject())
            if (auto* list = velocityObject->getProperty (groupIds[group]).getArray())
                for (const auto& value : *list)
                    result.velocities[group].push_back (juce::jlimit (0, 127, static_cast<int> (value)));

        if (auto* pieceObject = pieces.getDynamicObject())
            if (auto* list = pieceObject->getProperty (groupIds[group]).getArray())
                for (const auto& value : *list)
                    result.pieces[group].add (value.toString());
    }

    if (result.cellsPerBar() <= 0)
    {
        if (error != nullptr)
            *error = "pattern strings must share one length divisible by bars";

        return {};
    }

    const int cells = result.cellsPerBar() * result.bars;

    for (int group = 0; group < groupCount; ++group)
    {
        result.velocities[group].resize (static_cast<std::size_t> (cells), 0);

        while (result.pieces[group].size() < cells)
            result.pieces[group].add ({});

        while (result.pieces[group].size() > cells)
            result.pieces[group].remove (result.pieces[group].size() - 1);
    }

    return result;
}

juce::File DrummerGenerator::locatePatternsFile()
{
    auto directory = juce::File::getCurrentWorkingDirectory();

    for (int i = 0; i < 5; ++i)
    {
        const auto candidate = directory.getChildFile ("resources").getChildFile ("drummer")
                                         .getChildFile ("patterns.json");

        if (candidate.existsAsFile())
            return candidate;

        directory = directory.getParentDirectory();
    }

    return {};
}

DrumPattern DrummerGenerator::patternByName (const juce::String& family, const juce::String& name,
                                             juce::String* error)
{
    const auto file = locatePatternsFile();

    if (! file.existsAsFile())
    {
        if (error != nullptr)
            *error = "patterns.json not found";

        return {};
    }

    const auto parsed = juce::JSON::parse (file);
    auto* root = parsed.getDynamicObject();

    if (root == nullptr)
    {
        if (error != nullptr)
            *error = "patterns.json is unreadable";

        return {};
    }

    if (auto* families = root->getProperty ("families").getArray())
    {
        for (const auto& familyVar : *families)
        {
            auto* familyObject = familyVar.getDynamicObject();

            if (familyObject == nullptr
                || ! familyObject->getProperty ("family").toString().equalsIgnoreCase (family))
                continue;

            if (auto* patterns = familyObject->getProperty ("patterns").getArray())
            {
                for (const auto& patternVar : *patterns)
                {
                    auto* patternObject = patternVar.getDynamicObject();

                    if (patternObject == nullptr
                        || ! patternObject->getProperty ("name").toString().equalsIgnoreCase (name))
                        continue;

                    juce::String localError;
                    auto pattern = DrumPattern::fromVar (patternVar, &localError);

                    if (localError.isNotEmpty() && error != nullptr)
                        *error = localError;

                    return pattern;
                }
            }
        }
    }

    if (error != nullptr)
        *error = "pattern '" + name + "' not found in family '" + family + "'";

    return {};
}

bool DrummerGenerator::hasDedicatedProfile (const juce::String& style)
{
    const auto id = style.trim().toLowerCase().retainCharacters ("abcdefghijklmnopqrstuvwxyz0123456789");

    if (id == "rock" || id == "pop" || id == "funk" || id == "jazz" || id == "ballad"
        || id == "punk" || id == "electronic" || id == "gospel" || id == "blues"
        || id == "soul" || id == "hiphop" || id == "latin" || id == "reggae"
        || id == "country" || id == "shuffle" || id == "halftimerock" || id == "motown"
        || id == "neosoul" || id == "bossa" || id == "samba"
        || id == "afrobeat" || id == "disco"
        || id == "house" || id == "techno" || id == "trap" || id == "boombap"
        || id == "ukgarage" || id == "drumandbass" || id == "dnb" || id == "electro"
        || id == "lofi" || id == "minimal" || id == "turkishpop")
        return true;

    return ExemplaLibrary::shared().hasDrumStyle (style);
}

juce::var DrummerGenerator::presetToVar (const DrummerRequest& rawRequest)
{
    const auto request = normalised (rawRequest);

    auto* object = new juce::DynamicObject();
    object->setProperty ("style", request.style);
    object->setProperty ("bars", request.bars);
    object->setProperty ("beatsPerBar", request.beatsPerBar);
    object->setProperty ("bpm", request.bpm);
    object->setProperty ("complexity", request.complexity);
    object->setProperty ("intensity", request.intensity);
    object->setProperty ("ghostAmount", request.ghostAmount);
    object->setProperty ("dynamics", request.dynamics);
    object->setProperty ("feel", request.feel);
    object->setProperty ("humanize", request.humanize);
    object->setProperty ("swing", request.swing);
    object->setProperty ("swingSixteenths", request.swingSixteenths);
    object->setProperty ("fills", request.fills);
    object->setProperty ("fillComplexity", request.fillComplexity);
    object->setProperty ("followStrength", request.followStrength);
    object->setProperty ("variation", request.variation);
    object->setProperty ("hatOpenness", request.hatOpenness);
    object->setProperty ("kickComplexity", request.kickComplexity);
    object->setProperty ("snareComplexity", request.snareComplexity);
    object->setProperty ("hatComplexity", request.hatComplexity);
    object->setProperty ("percComplexity", request.percComplexity);
    object->setProperty ("hatRollWindow", request.hatRollWindow);
    object->setProperty ("hatRollRate", request.hatRollRate);
    object->setProperty ("pattern.kickSnare", request.pattern.cellStrings[0]);
    object->setProperty ("pattern.hats", request.pattern.cellStrings[1]);
    object->setProperty ("pattern.cymbals", request.pattern.cellStrings[2]);
    object->setProperty ("pattern.toms", request.pattern.cellStrings[3]);
    object->setProperty ("pattern.percussion", request.pattern.cellStrings[4]);
    object->setProperty ("percussion", request.percussion);
    object->setProperty ("brushMode", request.brushMode);
    object->setProperty ("sweepNote", request.sweepNote);
    object->setProperty ("pieceMask", static_cast<juce::int64> (request.pieceMask));
    object->setProperty ("seed", static_cast<juce::int64> (request.seed));
    object->setProperty ("halfTime", request.halfTime);
    object->setProperty ("doubleTime", request.doubleTime);
    object->setProperty ("crashNote", request.crashNote);
    object->setProperty ("rideNote", request.rideNote);
    object->setProperty ("openHatNote", request.openHatNote);
    object->setProperty ("closedHatNote", request.closedHatNote);
    object->setProperty ("pedalHatNote", request.pedalHatNote);

    return juce::var (object);
}

DrummerRequest DrummerGenerator::presetFromVar (const juce::var& preset)
{
    DrummerRequest request;
    const auto* object = preset.getDynamicObject();

    if (object == nullptr)
        return normalised (request);

    auto readString = [object] (const char* key, const juce::String& fallback)
    {
        const auto value = object->getProperty (juce::Identifier (key));
        return value.isString() ? value.toString() : fallback;
    };

    auto isNumber = [] (const juce::var& value)
    {
        return value.isInt() || value.isInt64() || value.isDouble() || value.isBool()
               || (value.isString() && value.toString().isNotEmpty()
                   && value.toString().containsOnly ("0123456789.-+eE"));
    };

    auto asDouble = [] (const juce::var& value)
    {
        return value.isString() ? value.toString().getDoubleValue() : static_cast<double> (value);
    };

    auto readDouble = [object, &isNumber, &asDouble] (const char* key, double fallback)
    {
        const auto value = object->getProperty (juce::Identifier (key));
        return isNumber (value) ? asDouble (value) : fallback;
    };

    auto readInt = [&readDouble] (const char* key, int fallback)
    {
        return juce::roundToInt (readDouble (key, static_cast<double> (fallback)));
    };

    auto readInt64 = [object, &isNumber, &asDouble] (const char* key, juce::int64 fallback)
    {
        const auto value = object->getProperty (juce::Identifier (key));

        if (value.isInt64())
            return static_cast<juce::int64> (value);

        if (isNumber (value))
            return static_cast<juce::int64> (asDouble (value));

        return fallback;
    };

    auto readBool = [object] (const char* key, bool fallback)
    {
        const auto value = object->getProperty (juce::Identifier (key));

        if (value.isBool())
            return static_cast<bool> (value);

        if (value.isInt() || value.isInt64() || value.isDouble())
            return static_cast<double> (value) != 0.0;

        if (value.isString()) {
            const auto text = value.toString().trim();
            if (text == "1" || text.equalsIgnoreCase ("true"))
                return true;
            if (text == "0" || text.equalsIgnoreCase ("false"))
                return false;
        }

        return fallback;
    };

    request.style = readString ("style", request.style);
    request.bars = readInt ("bars", request.bars);
    request.beatsPerBar = readInt ("beatsPerBar", request.beatsPerBar);
    request.bpm = readDouble ("bpm", request.bpm);
    request.complexity = readDouble ("complexity", request.complexity);
    request.intensity = readDouble ("intensity", request.intensity);
    request.ghostAmount = readDouble ("ghostAmount", request.ghostAmount);
    request.dynamics = readDouble ("dynamics", request.dynamics);
    request.feel = readDouble ("feel", request.feel);
    request.humanize = readDouble ("humanize", request.humanize);
    request.swing = readDouble ("swing", request.swing);
    request.swingSixteenths = readBool ("swingSixteenths", request.swingSixteenths);
    request.fills = readDouble ("fills", request.fills);
    request.fillComplexity = readDouble ("fillComplexity", request.fillComplexity);
    request.followStrength = readDouble ("followStrength", request.followStrength);
    request.variation = readDouble ("variation", request.variation);
    request.hatOpenness = readDouble ("hatOpenness", request.hatOpenness);
    request.kickComplexity = readDouble ("kickComplexity", request.kickComplexity);
    request.snareComplexity = readDouble ("snareComplexity", request.snareComplexity);
    request.hatComplexity = readDouble ("hatComplexity", request.hatComplexity);
    request.percComplexity = readDouble ("percComplexity", request.percComplexity);
    request.hatRollWindow = readDouble ("hatRollWindow", request.hatRollWindow);
    request.hatRollRate = readInt ("hatRollRate", request.hatRollRate);
    request.pattern.cellStrings[0] = readString ("pattern.kickSnare", {});
    request.pattern.cellStrings[1] = readString ("pattern.hats", {});
    request.pattern.cellStrings[2] = readString ("pattern.cymbals", {});
    request.pattern.cellStrings[3] = readString ("pattern.toms", {});
    request.pattern.cellStrings[4] = readString ("pattern.percussion", {});
    // The five recipe strings describe one bar of 16 cells; a named corpus pattern can
    // carry a two bar grid and its velocity table through DrumPattern directly.
    request.pattern.bars = 1;
    request.percussion = readString ("percussion", request.percussion);
    request.brushMode = readString ("brushMode", request.brushMode);
    request.sweepNote = readInt ("sweepNote", request.sweepNote);
    request.pieceMask = static_cast<juce::uint32> (readInt64 ("pieceMask", static_cast<juce::int64> (request.pieceMask)));
    request.seed = static_cast<juce::uint32> (readInt64 ("seed", static_cast<juce::int64> (request.seed)));
    request.halfTime = readBool ("halfTime", request.halfTime);
    request.doubleTime = readBool ("doubleTime", request.doubleTime);
    request.crashNote = readInt ("crashNote", request.crashNote);
    request.rideNote = readInt ("rideNote", request.rideNote);
    request.openHatNote = readInt ("openHatNote", request.openHatNote);
    request.closedHatNote = readInt ("closedHatNote", request.closedHatNote);
    request.pedalHatNote = readInt ("pedalHatNote", request.pedalHatNote);

    return normalised (request);
}

} // namespace kantus
