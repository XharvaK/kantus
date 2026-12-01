#include "engine/BassGenerator.h"
#include "engine/ExemplaLibrary.h"
#include "engine/ExemplaMelodicRenderer.h"
#include "engine/PlayerLfo.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <limits>
#include <map>
#include <string>
#include <vector>

namespace kantus {

namespace {

constexpr double kEps = 1.0e-6;
constexpr double kInf = std::numeric_limits<double>::max();
constexpr int kStepsPerBeat = 4;
/** R20 BA6: a slide travels back to the note over this window (UNVERIFIED tuning). */
constexpr double kSlideTimeMs = 80.0;
/** R20 section 10 neoSoul: the last eighth of a beat sits this late (UNVERIFIED tuning). */
constexpr double kNeoSoulLateMs = 18.0;

//==============================================================================
// Small numeric and pitch helpers

double clampUnit (double value) noexcept
{
    return juce::jlimit (0.0, 1.0, value);
}

int pcOf (int midi) noexcept
{
    return ((midi % 12) + 12) % 12;
}

int intoRange (int midi, int low, int high) noexcept
{
    while (midi < low) midi += 12;
    while (midi > high) midi -= 12;
    return midi;
}

/** Closest midi with the given pitch class to target inside [low, high]. Ties pick the lower. */
bool closestInRange (int pc, int target, int low, int high, int& result) noexcept
{
    bool found = false;
    int bestDistance = std::numeric_limits<int>::max();

    for (int m = low; m <= high; ++m)
    {
        if (pcOf (m) != pc)
            continue;

        const int distance = std::abs (m - target);

        if (distance < bestDistance)
        {
            bestDistance = distance;
            result = m;
            found = true;
        }
    }

    return found;
}

int closestPitch (int pc, int target, int low, int high) noexcept
{
    int result = target;

    if (! closestInRange (pc, target, low, high, result))
        result = intoRange (target, low, high);

    return result;
}

//==============================================================================
// Deterministic draws, keyed by musical coordinates only

double drawUnit (std::uint32_t seed, const char* facet, int a, int b, const char* key) noexcept
{
    return players::unit (players::stream (seed, players::tag (facet)),
                          static_cast<std::uint32_t> (a),
                          static_cast<std::uint32_t> (b),
                          players::tag (key));
}

double drawNormal (std::uint32_t seed, const char* facet, int a, int b, const char* key) noexcept
{
    return players::normal (players::stream (seed, players::tag (facet)),
                            static_cast<std::uint32_t> (a),
                            static_cast<std::uint32_t> (b),
                            players::tag (key));
}

//==============================================================================
// Style vocabulary

enum FillShape
{
    walkUp = 0,
    chromaticRun,
    octavePickup,
    funkPush,
    arpDown
};

/** R20 BA8: a groove cell carries its own resolution and length, so it is never indexed with
    s % 16. The curated cells are written as one 4/4 bar at four steps per beat (sixteen
    sixteenths); the meter mapping in cellRoleAt reads them for every bar length. */
struct GrooveCell
{
    GrooveCell() = default;
    GrooveCell (const char* text)
        : steps (text), length (static_cast<int> (std::strlen (text)))
    {
    }

    std::string steps;
    int stepsPerBeat = 4;
    int length = 16;
};

struct StyleSpec
{
    const char* id;
    const char* name;
    const char* description;
    int gm;
    double pocketMs;
    double legatoBias;
    bool snareSpace;
    bool glides;
    bool walking;
    std::vector<GrooveCell> tier0;
    std::vector<GrooveCell> tier1;
    std::vector<GrooveCell> tier2;
    std::string turn;
    std::vector<FillShape> fills;
    /** Walking styles: keep half notes whatever the section energy says (jazzTwoFeel). */
    bool twoFeel = false;
    /** W0-9: hidden from styleIds() and every list built on it. A named style still generates. */
    bool hidden = false;
};

const std::vector<StyleSpec>& styleTable()
{
    static const std::vector<StyleSpec> table = {
        { "rockFinger", "Rock Finger",
          "Eighth-note finger picking that locks to the kick. Rock and hard rock.",
          33, 3.0, 0.55, false, false, false,
          { "R-------R-------", "R-------R---R---", "R-----------R---",
            "R-------R-----R-", "R---------------", "R---R---R-------" },
          { "R-R-R-R-R-R-R-R-", "R-R-R-R-R-R-5-O-", "R---R-R-R---R-R-",
            "R-R-R-R-R-R-R-5-", "R-R-R---R-R-R---", "R-R-R-R-R---R-R-" },
          { "R-RxR-R-R-RxR-5-", "R-R-O-R-R-R-5-A-", "R--RR-R-R--RR-A-",
            "R-RO-R-R-R-RO-R-", "R-R-R-R-R-R-R-5-", "R-R-R-O-R-RxR-A-" },
          "R-R-R-R-R-S-S-A-",
          { walkUp, octavePickup } },

        { "indiePick", "Indie Pick",
          "Picked eighths with a light touch and octave lifts. Indie and alt rock.",
          34, 1.0, 0.35, false, false, false,
          { "R---R---R---R---", "R-------R---R---", "R---------------",
            "R-------R-------", "R---R-------R---", "R-----------R---" },
          { "R-R-R-R-R-R-R-R-", "R-R-R-R-O-R-R-R-", "R-R-R-R-R---R-R-",
            "R-R-R-R-R-R-O-R-", "R-R-R---R-R-R-O-", "R-R-R-R-R-R-R-5-" },
          { "RRR-RRR-RRR-R-O-", "R-RRR-RRR-RRO-R-", "RRR-R-R-RRR-R-A-",
            "R-R-RRR-R-R-R-O-", "R-RRR-R-R-RRR-5-", "RR-RRR-RR-RRR-A-" },
          "R-R-R-R-O-O-S-A-",
          { walkUp, octavePickup } },

        { "popModern", "Modern Pop",
          "Round roots and octaves with long notes and a few lifts. Radio pop.",
          33, 2.0, 0.75, false, false, false,
          { "R-----R-----R---", "R---------------", "R---------R-----",
            "R-----R---------", "R-------------R-", "R-------R-------" },
          { "R-----R-----R-R-", "R-----R---R-R---", "R-----R-----R---",
            "R---R-----R---R-", "R-----R-R-----R-", "R-----R-----R-O-" },
          { "R--R--R-R--R--5-", "R-----RxR---O-A-", "R--R--R---R-R-5-",
            "R-R---R-R---R-A-", "R--R--R-R--R--O-", "R-----R-R-O-R-5-" },
          "R-----R---S-S-A-",
          { walkUp, chromaticRun } },

        { "funkSlap", "Funk Slap",
          "Slapped and popped funk with dead notes and space for the snare. Funk.",
          36, 0.0, 0.30, true, false, false,
          { "R-...x.R..R.O...", "R-.....R.R..O...", "R-...x.R..R.....",
            "R-.......R..O...", "R-...x.....R.O..", "R-...x.R..R..O.." },
          { "R-.xO.xRx.R.O.xR", "R-.R..xOR-.xO.R.", "R-.xO.xRxR..O.xR",
            "Rx..x.RxR-.xO.R.", "R-.xO.xOR-.R..xR", "R-.xR.xRx.R.O.xR" },
          { "R-xRO.xRxR.xO.xA", "RxRxO-xRR.xRO-xA", "R-xRO.xRxR-xO.NA",
            "Rx.RxO-xRR-xO.RA", "R-xR-xORxRx.O-xA", "RxRxO.xR-xRxO-xA" },
          "R-.xO.xRS.S.S.A.",
          { walkUp, chromaticRun, funkPush } },

        { "motownSoul", "Motown Soul",
          "Melodic soul line with thirds, fifths and sevenths. Motown and Stax.",
          33, 2.0, 0.70, true, false, false,
          { "R-----R-5-------", "R-------R-----R-", "R-----R-------5-",
            "R---------R-----", "R-----R-----R---", "R-------R-5-----" },
          { "R-----3-5-----A-", "R-----5-R--3--A-", "R-----3---5---A-",
            "R-----5---R---A-", "R-----5-R---3-A-", "R-----3-R--5--A-" },
          { "R-.R3-5-RxS-3-A-", "R--35-RO-7-5-A--", "R-.R3-5-R-7-3-A-",
            "R--R3-5-RxS-5-A-", "R-.R3-RO-5-3-A--", "R--35-RxS-3-5-A-" },
          "R-3-5-O-7-5-3-A-",
          { walkUp, chromaticRun, arpDown } },

        { "uprightJazz", "Upright Jazz",
          "Walking quarter-note upright line that lands on each chord. Jazz.",
          32, -4.0, 0.50, false, false, true,
          {}, {}, {},
          "",
          { walkUp, chromaticRun } },

        { "jazzTwoFeel", "Jazz Two Feel",
          "Half note walking that stays two feel in every section. Jazz and ballads.",
          32, -4.0, 0.50, false, false, true,
          {}, {}, {},
          "",
          { walkUp, chromaticRun }, true },

        { "discoOctave", "Disco Octave",
          "Driving octave-jumping eighths with a push. Disco and dance.",
          33, 0.0, 0.25, false, false, false,
          { "R---O---R---O---", "R-O-R-O-R-O-R-O-", "R---O---R---O--O",
            "R---O---R-O-R---", "R-O-----R---O---", "R---O-O-R---O---" },
          { "R-O-R-O-R-O-R-O-", "RRO-R-O-RRO-R-O-", "R-O-R-O-RRO-R-O-",
            "R-ORO-R-R-O-RRO-", "R-O-RRO-R-O-R-O-", "R-O-R-O-R-O-RRO-" },
          { "RRO-RRO-RRO-R-OA", "R-OxR-OxR-OxR-O5", "RRO-R-OxRRO-R-OA",
            "R-OxRRO-R-OxR-O5", "RRO-xR-O-RRO-x-O", "R-OxR-O-RRO-x-OA" },
          "R-O-R-O-R-O-S-A-",
          { walkUp, octavePickup, funkPush } },

        { "synth808", "808 Sub",
          "Long glided sub bass with octave hits. Hip hop and electronic.",
          38, 0.0, 0.95, false, true, false,
          { "R---------------", "R-------R-------", "R-----------R---",
            "R-------R-----R-", "R-----R---------", "R-------------R-" },
          { "R-------R-----R-", "R-----R-------R-", "R-------R--R----",
            "R-----R-----R---", "R---R-------R---", "R-------R-O-----" },
          { "R-----R-O--R--R-", "R--R--R-----O-R-", "R-----R-O--R-O--",
            "R--R--R-O---R-R-", "R-O---R-----R-R-", "R--R--R-O--R--O-" },
          "R-----R---R-O-R-",
          { octavePickup } },

        { "pump", "Pump Bass",
          "Driving eighths with a CC11 ducking envelope. House, pop and electronic.",
          38, 0.0, 0.25, false, false, false,
          { "R-R-R-R-R-R-R-R-", "R-R-R-R-R-R-R---", "R---R-R-R---R-R-",
            "R-R-R---R-R-R---", "R-R-R-R-R---R-R-", "R---R-R-R-R-R---" },
          { "R-R-R-R-O-R-R-R-", "R-R-R-5-R-R-R-R-", "R-R-O-R-R-R-5-R-",
            "R-R-R-R-R-O-R-R-", "R-R-5-R-R-R-O-R-", "R-O-R-R-R-R-R-5-" },
          { "R-R-O-R-R-R-5-R-", "R-R-O-R-5-R-R-O-", "R-O-R-R-R-5-R-O-",
            "R-R-5-R-O-R-R-5-", "R-R-O-R-R-R-5-A-", "R-O-R-5-R-R-O-R-" },
          "R-R-R-O-5-5-A-A-",
          { walkUp, octavePickup, funkPush } },

        { "sequenced", "Sequenced Bass",
          "Short sixteenth arpeggios of root, octave and fifth. Electronic and synthwave.",
          38, 0.0, 0.15, false, false, false,
          { "R.5.R.5.R.5.R.5.", "R...5...R...5...", "R.5.R...R.5.R...",
            "R...R.5.R...R.5.", "R.5.R.5.R...R.5.", "R...5...R...5..." },
          { "R.5.O.5.R.5.O.5.", "R.5.R.O.R.5.R.O.", "O.5.R.5.O.5.R.5.",
            "R.O.R.5.R.O.R.5.", "R.5.O.R.R.5.O.R.", "R.O.5.R.R.O.5.R." },
          { "R5O5R5O5R5O5R5O5", "RO5RRO5RRO5RRO5R", "R5O5R5O5R5O5R5O5",
            "R5R5O5O5R5R5O5O5", "RO5RO5RO5RO5RO5R", "R5O5O5R5R5O5R5O5" },
          "R.5.O.5.R.5.O.5.",
          { walkUp, octavePickup } },

        { "neoSoul", "Neo Soul",
          "Sparse laid back soul with the last eighth of the beat behind. Neo soul and R and B.",
          33, 6.0, 0.65, true, false, false,
          { "R-----R-----R---", "R---------R-----", "R-----R-----R---",
            "R-------R-R-----", "R-----R---------", "R-------R-----R-" },
          { "R-----R-R-----R-", "R-----3-----R---", "R-----R-----5-R-",
            "R---R-----R---R-", "R-----R-R---R---", "R-----5-----R-R-" },
          { "R-.R--R-R---R-5-", "R-.R3-R---5-R-A-", "R--R--R-R-5-R---",
            "R-.R--5-R---3-A-", "R-.R--R-R---5-A-", "R--5--R-R-3-R-A-" },
          "R-----R-3-5-A---",
          { walkUp, chromaticRun, arpDown } },

        { "gospel", "Gospel",
          "Warm roots and thirds that walk up into every change. Gospel and soul.",
          33, 2.0, 0.70, true, false, false,
          { "R-------R-------", "R-----R---------", "R-------R---R---",
            "R---R-----------", "R-------R---R---", "R-----R-----R---" },
          { "R-----R-5---R---", "R---3-5---R-----", "R-----5-R---3---",
            "R---R-5---R-3---", "R-----3-5---R---", "R---5---R-3-----" },
          { "R-3-5-R-3-5-R-A-", "R-5-R-3-5-R-3-A-", "R-3-R-5-3-R-5-A-",
            "R-5-3-R-5-3-R-A-", "R-3-5-3-R-5-3-A-", "R-5-R-3-R-5-3-A-" },
          "R-3-5-R-3-5-A-A-",
          { walkUp, chromaticRun, arpDown } },

        { "afrobeat", "Afrobeat",
          "Syncopated sixteenth roots and fifths over a rolling groove. Afrobeat and highlife.",
          33, 1.0, 0.40, false, false, false,
          { "R--R--R---R--R--", "R---R--R--R-R---", "R--R-R---R--R---",
            "R---R--R-R---R--", "R-R---R--R--R---", "R--R---R--R-R---" },
          { "R--R-5-R--R-5-R-", "R-5--R--R-5--R--", "R--R-O--R--R-O--",
            "R-5--R--R-5-R---", "R--R-5---R--R-5-", "R-5-R--R-5-R--R-" },
          { "R-5R-5R-R-5R-5R-", "R5-R5-R-R5-R5-R-", "R-5R-5-R-5R-5-R-",
            "R5-R-R5-R5-R-R5-", "R-5-R5-R-5-R5-R-", "R5-R-5R-R5-R-5R-" },
          "R-5-R-5-R-5-R-A-",
          { walkUp, chromaticRun, funkPush } },

        { "balladSustain", "Ballad",
          "Long sustained roots and fifths with soft approaches. Slow songs.",
          33, 4.0, 0.95, false, false, false,
          { "R---------------", "R-------5-------", "R-----------5---",
            "R-------R-------", "R---------5-----", "R---------------" },
          { "R-------R-----S-", "R-----5-R-------", "R-------5---S---",
            "R-----R-------S-", "R-------R---3---", "R-----5-----S---" },
          { "R-----5-R---3-A-", "R-------5---S-A-", "R-----5-R---3-S-",
            "R---5---R---3-A-", "R-----5---S---A-", "R-----5-R-3---A-" },
          "R-------5-S-S-A-",
          { walkUp, arpDown } },

        { "reggaeOneDrop", "Reggae One Drop",
          "Laid-back one drop with the line landing late on beat three. Reggae.",
          33, 8.0, 0.60, false, false, false,
          { "R-----..5-----..", "R-------........", "R-------5-------",
            "R---..--5-----..", "R-------....5...", "R-----..5-------" },
          { "R--3--..5-R-....", "..R-3-5-..R---..", "R-----.5-R--3...",
            "..R---5-.R---5..", "R--3--..5---R...", "..R-3---..R---5." },
          { "R-.R3.5.-.O-5-3-", "..R-R-3-5-..A-..", "R-.R3-5.-.O-3-A-",
            "..R-3.5-.R-R-A..", "R-.R3.5.-.O-5-A-", "..R-R-3.5-.5-A.." },
          "R-.3-.5-O-7-5-A-",
          { walkUp, arpDown } },

        { "countryTwoBeat", "Country Two-Beat",
          "Simple root and fifth two beat walk with pedal notes. Country and folk.",
          33, 1.0, 0.50, false, false, false,
          { "R-------F-------", "R-------5-------", "R---F---R-------",
            "R-------F---R---", "R---5---F-------", "R-------F-----F-" },
          { "R---F---R---F---", "R---5---R---F---", "R---F---R---5---",
            "R---F---5---F---", "R---F---R---F-5-", "R---5---R---F---" },
          { "R---F---R---F-S-", "R---F---R-S-S-A-", "R---F---R---F-3-",
            "R---F---5---S-A-", "R---F---R---3-A-", "R---5---R---F-S-" },
          "R---F---R-S-S-A-",
          { walkUp, octavePickup } },

        { "latinTumbao", "Latin Tumbao",
          "Syncopated tumbao with anticipated notes ahead of the chord. Latin.",
          32, -2.0, 0.80, false, false, false,
          { "R-----5-----N---", "R-------R-------", "R-----5-----R---",
            "R---------5-N---", "R-----5-------N-", "R-------5---N---" },
          { "......5-----N---", "......5-----N-5-", "..R...5-----N---",
            "......5---R-N-5-", "..R...5-----N-5-", "......5--R--N---" },
          { "..R-..5-..R-N-5-", "R-..R-5-..R-N---", "..R-..5-R.R-N-5-",
            "R-..R-5-..R-5-N-", "..R-R-5-..R-N-5-", "R-..R-5-R..N-5-A" },
          "......5---S-A---",
          { walkUp, chromaticRun } },

        { "turkishPop", "Turkish Pop",
          "Straight pop line with root, fifths and a pickup into every aksak group. Turkish pop.",
          33, -1.0, 0.72, false, false, false,
          { "R-------R-------", "R-----5---R-----", "R---------R-----",
            "R-----5-------5-", "R---R-------R---", "R-------5---R---" },
          { "R---R---R---R---", "R-----5-R-----5-", "R---5---R---5---",
            "R-----5---R---A-", "R---R-----5-R---", "R-----5-R---R-5-" },
          { "R-5-R---5-R-A---", "R---5-R-5---R-A-", "R-5---R-5-R---A-",
            "R---5---R-5-R-A-", "R-5-R-5---R---A-", "R---R-5-R---5-A-" },
          "R-5-R-5-R-5-R-A-",
          { walkUp, octavePickup, chromaticRun }, false, true },   // W0-9: hidden (Doc's rule)
    };

    return table;
}

const StyleSpec& styleFor (const juce::String& id) noexcept
{
    for (const auto& spec : styleTable())
        if (id == spec.id)
            return spec;

    return styleTable().front();
}

bool isKnownStyle (const juce::String& id) noexcept
{
    for (const auto& spec : styleTable())
        if (id == spec.id)
            return true;

    return false;
}

bool anyStyleIs (const StyleSpec& style, std::initializer_list<const char*> ids) noexcept
{
    for (const char* id : ids)
        if (std::string (style.id) == id)
            return true;

    return false;
}

//==============================================================================
// R20 BA2 and BA3 planning weights: one named table.
//
// Every value here is UNVERIFIED. Report 20 gives them as starting points, to be tuned by A/B
// against the owner's takes; they are not measured from a corpus. Change them here only.

struct BassPlanTuning
{
    /** The five report columns: rock, motown, funk, jazz, country.
        Order: chromatic below, chromatic above, scale step, dominant (T+7 or T-5),
        octave (T+12 or T-12), enclosure. Each row sums to 1. */
    double approachWeights[5][6] = {
        { 0.15, 0.05, 0.30, 0.30, 0.20, 0.00 },   // rock
        { 0.30, 0.10, 0.25, 0.20, 0.10, 0.05 },   // motown
        { 0.25, 0.15, 0.15, 0.15, 0.20, 0.10 },   // funk
        { 0.30, 0.20, 0.15, 0.15, 0.00, 0.20 },   // jazz
        { 0.10, 0.00, 0.40, 0.40, 0.10, 0.00 }    // country
    };

    /** BA2 target: below this Melody the target is always the root, above it the draw below. */
    double targetMelodyFloor = 0.6;
    double targetWeights[3] = { 0.55, 0.225, 0.225 };  // root, third, fifth

    /** BA3 beat 1 chord tones, nearest to the trajectory: root, third, fifth. */
    double beatOneWeights[3] = { 0.70, 0.20, 0.10 };

    /** BA3 register pressure: this close to either end of the range, the line prefers to
        move away from the edge. */
    int registerMargin = 3;

    /** BA3 two feel: below both thresholds the bar plays half notes. */
    double twoFeelEnergy = 0.45;
    double twoFeelComplexity = 0.5;

    /** BA3 triplet skip pickup chance, multiplied by Complexity. */
    double skipPickupChance = 0.30;

    /** BA4 mutation chance per bar per kind, multiplied by Variation. */
    double mutationChance = 0.15;

    /** N4: a varied bar draws each of the four BA4 kinds at this chance, whatever Variation says, and
        changes at most variedMaxSteps notes (at least one, through the displace fallback). */
    double variedMutationChance = 0.5;
    int variedMaxSteps = 3;

    /** BA7 phrase arc depth in velocity units. */
    double phraseArcDepth = 4.0;

    /** BA7 dead note velocity per style: base plus a uniform spread, clamped 1..127. */
    struct DeadVelocity { const char* style; double base; double spread; };
    DeadVelocity deadVelocity[12] = {
        { "rockFinger", 24.0, 14.0 },
        { "indiePick", 22.0, 12.0 },
        { "popModern", 20.0, 10.0 },
        { "funkSlap", 24.0, 18.0 },
        { "motownSoul", 18.0, 12.0 },
        { "uprightJazz", 14.0, 10.0 },
        { "discoOctave", 22.0, 12.0 },
        { "synth808", 20.0, 8.0 },
        { "balladSustain", 16.0, 8.0 },
        { "reggaeOneDrop", 16.0, 8.0 },
        { "countryTwoBeat", 20.0, 10.0 },
        { "latinTumbao", 20.0, 12.0 }
    };
};

const BassPlanTuning kBassPlanTuning {};

/** The report column a style reads. Styles without their own column use the nearest one. */
int approachColumnFor (const StyleSpec& style) noexcept
{
    if (anyStyleIs (style, { "rockFinger", "indiePick" }))
        return 0;

    if (anyStyleIs (style, { "motownSoul", "popModern", "balladSustain", "reggaeOneDrop" }))
        return 1;

    if (anyStyleIs (style, { "funkSlap", "discoOctave", "synth808", "latinTumbao" }))
        return 2;

    if (anyStyleIs (style, { "uprightJazz" }))
        return 3;

    return 4;
}

double deadVelocityBaseFor (const StyleSpec& style) noexcept
{
    for (const auto& row : kBassPlanTuning.deadVelocity)
        if (std::string (style.id) == row.style)
            return row.base;

    return 22.0;
}

double deadVelocitySpreadFor (const StyleSpec& style) noexcept
{
    for (const auto& row : kBassPlanTuning.deadVelocity)
        if (std::string (style.id) == row.style)
            return row.spread;

    return 12.0;
}

/** N4: the pop and rock family of spec 48 section 1 (Bass: popModern, rockFinger, indiePick, countryTwoBeat).
    They hold the dominant as a pedal through a pre-chorus. */
bool isPopRockBass (const StyleSpec& style) noexcept
{
    return anyStyleIs (style, { "popModern", "rockFinger", "indiePick", "countryTwoBeat" });
}

/** N4: velocity tiers a figure remembers. A repeated step keeps its stored tier, the note's own
    velocity moves only to the nearest edge of that tier. */
constexpr int kVelocityTiers = 4;

int velocityTierOf (int velocity) noexcept
{
    if (velocity < 40) return 0;
    if (velocity < 70) return 1;
    if (velocity < 100) return 2;
    return 3;
}

int velocityTierLow (int tier) noexcept
{
    static const int lows[kVelocityTiers] = { 1, 40, 70, 100 };
    return lows[juce::jlimit (0, kVelocityTiers - 1, tier)];
}

int velocityTierHigh (int tier) noexcept
{
    static const int highs[kVelocityTiers] = { 39, 69, 99, 127 };
    return highs[juce::jlimit (0, kVelocityTiers - 1, tier)];
}

/** Scale used by passing notes: dorian for minor chords, mixolydian for a dominant
    (major third with minor seventh), otherwise the major scale of the chord root. */
bool inScale (const ChordSpan& chord, int pc) noexcept
{
    static const int major[] = { 0, 2, 4, 5, 7, 9, 11 };
    static const int dorian[] = { 0, 2, 3, 5, 7, 9, 10 };
    static const int mixolydian[] = { 0, 2, 4, 5, 7, 9, 10 };

    const int relative = pcOf (pc - chord.rootPc);
    const int* scale = major;
    int count = 7;

    if (chord.third() == 3)
    {
        scale = dorian;
    }
    else if (chord.third() == 4 && chord.seventh() == 10)
    {
        scale = mixolydian;
    }

    for (int i = 0; i < count; ++i)
        if (scale[i] == relative)
            return true;

    return false;
}

//==============================================================================
// Role based pitch helpers

/** Pitch for a chord role (R O L 5 F 3 7 C). Walking and approach roles are handled by callers. */
int rolePitch (char role, const ChordSpan& chord, int anchor, int prev, int fillIndex, int low, int high) noexcept
{
    int pitch = anchor;

    switch (role)
    {
        case 'O':
            pitch = anchor + 12;
            if (pitch > high) pitch = anchor;
            break;

        case 'L':
            pitch = anchor - 12;
            if (pitch < low) pitch = anchor;
            break;

        case '5':
            pitch = closestPitch (pcOf (chord.rootPc + chord.fifth()), prev, low, high);
            break;

        case 'F':
            pitch = anchor - 5;
            if (pitch < low) pitch = anchor + 7;
            break;

        case '3':
        {
            const int third = chord.third();
            const int interval = third < 0 ? chord.fifth() : third;
            pitch = closestPitch (pcOf (chord.rootPc + interval), prev, low, high);
            break;
        }

        case '7':
        {
            const int seventh = chord.seventh();

            if (seventh < 0)
            {
                pitch = anchor + 12;
                if (pitch > high) pitch = anchor;
            }
            else
            {
                pitch = closestPitch (pcOf (chord.rootPc + seventh), prev, low, high);
            }
            break;
        }

        case 'C':
            pitch = anchor - (3 - fillIndex);
            break;

        default:
            break;
    }

    return intoRange (pitch, low, high);
}

/** Approach note into a target: chromatic (+/-1), diatonic (+/-2) or the fifth below. */
enum class ApproachKind { chromatic, diatonic, fifthBelow };

int approachPitch (int target, int prev, ApproachKind kind, double sideDraw, int low, int high) noexcept
{
    if (kind == ApproachKind::fifthBelow)
        return intoRange (target - 5, low, high);

    const int size = kind == ApproachKind::chromatic ? 1 : 2;
    int side = std::abs (target - size - prev) <= std::abs (target + size - prev) ? -1 : 1;

    if (sideDraw >= 0.7)
        side = -side;

    return intoRange (target + side * size, low, high);
}

/** One passing step from prev toward target, a chord scale step when one exists. */
int passingPitch (int prev, int target, const ChordSpan& chord, int low, int high) noexcept
{
    if (prev == target)
    {
        int step = prev - 2;

        if (step < low) step = prev + 2;
        if (step > high) step = prev - 1;
        if (step < low) step = prev + 1;

        return step;
    }

    const int direction = target > prev ? 1 : -1;

    for (int distance = 1; distance <= 2; ++distance)
    {
        const int candidate = prev + direction * distance;

        if (std::abs (candidate - prev) > std::abs (target - prev))
            break;

        if (candidate >= low && candidate <= high && inScale (chord, pcOf (candidate)))
            return candidate;
    }

    int candidate = prev + direction;

    if (candidate < low || candidate > high)
        candidate = prev - direction;

    return candidate;
}

//==============================================================================
// Region plan: controls per bar, tiers, variants and fills

/** N4: how a bar uses the figure memory. stated bars store their grid row as their section's figure,
    repeated bars play the stored figure again, and varied bars play it with 1 to 3 changed steps. */
enum class FigureUse { none, stated, repeated, varied };

struct BarPlan
{
    double cx = 0.5;
    double ix = 0.5;
    int tier = 0;
    bool turn = false;
    bool fillBar = false;
    bool pickup = false;
    int fillBeats = 0;
    int fillStep = 2;                 // subdivision in 16ths
    FillShape fillShape = walkUp;
    GrooveCell cell;

    // N4: the phrase role of the bar (from BandContext::phrasePlan) and its figure use.
    PhraseRole phraseRole = PhraseRole::anchor;
    std::uint32_t figureKey = 0;      // anchor bars: the section and parity key they share
    std::uint32_t anchorKey = 0;      // varied bars: the key of the figure they change
    FigureUse figure = FigureUse::none;
    int figureBar = -1;               // the region bar that states this bar's figure (stated bars: itself)
    /** N4: the absolute bar whose draws this figure bar uses: the section's first bar plus this bar's parity.
        Every meter span of a section is its own region, so a region that starts mid section draws the same
        figure as the spans before it. -1 when the bar is in no section. */
    int statedAbs = -1;
    bool pedal = false;               // pop or rock pre-chorus: the bass holds the dominant
    int pedalPitch = 0;
};

struct GridCell
{
    char role = '.';                  // '.' rest, '-' sustain, otherwise a role character
    int fillIndex = 0;
    bool fill = false;
    bool pickup = false;
};

/** N4: one figure note's pitch, kept as its chord degree (a role character) and its semitone offset
    from the anchor of its chord span. A repeated bar re-fits it to its own chord. */
struct FigurePitch
{
    char role = 'R';
    int semitones = 0;
};

/** N4: the figure a section's anchor bars of one key state. The grid row is the stated bar's row,
    so the steps, the lengths (sustains) and the degrees (role characters, resolved against each
    later chord) repeat. The velocity tiers are recorded after the velocity pass. */
struct FigureMemory
{
    bool stated = false;
    std::vector<GridCell> row;        // one cell per 16th step of the stated bar
    std::map<int, int> tierByStep;    // velocity tier of each played step of the stated bar
    std::map<int, FigurePitch> pitchByStep;  // degree and semitone offset from the anchor, per step
};

struct Note
{
    double straight = 0.0;            // region beats, straight grid (or the kick grid once locked)
    double rawLength = 0.25;          // written length in beats, before articulation
    char role = 'R';
    int fillIndex = 0;
    int absBar = 0;
    bool fill = false;
    bool pickup = false;
    bool dead = false;                // ghost or dead note ('x')
    bool locked = false;              // placed by the band lock, timed by the kick
    bool kickAdded = false;
    double kickBeat = 0.0;            // played beat of the kick that locked this note
    double kickResidualMs = 0.0;      // the kick's own unswung residual, 2H-A06
    bool presetPitch = false;         // walking notes come with their pitch and length
    bool approach = false;
    bool passing = false;
    bool push = false;                // R20 I3: a section push, pitched on the next root
    bool figure = false;              // N4: a stated or repeated anchor figure step, kept against the kick lock
    bool legato = false;
    bool slid = false;
    int slideSemitones = 1;           // signed: previous pitch minus target pitch
    bool deleted = false;
    int pitch = 60;
    double performed = 0.0;
    double length = 0.25;
    int velocity = 100;
    std::string articulation = "root";
};

struct Plan
{
    BassRequest request;
    BandContext ctx;
    const StyleSpec* style = nullptr;
    std::uint32_t seed = 1;
    double regionLength = 16.0;
    double bpm = 120.0;
    int beatsPerBar = 4;              // the context numerator, for section reads
    double barLength = 4.0;           // quarter note beats in one bar (R20 BA8)
    int barSteps = 16;                // sixteenth steps in one bar
    int stepsPerBar = 16;             // the grid, the same as barSteps
    int totalSteps = 64;
    int numBars = 4;
    bool compoundMeter = false;       // 6/8, 9/8, 12/8: dotted quarter pulses of six steps
    bool meterSkeleton = false;       // odd meters: a role skeleton per pulse (R20 BA8)
    std::vector<BarPlan> bars;
    std::vector<GridCell> grid;
    std::vector<int> anchors;         // one per chord span, parallel to ctx.chords
    std::vector<BassApproachPlan> approaches;  // R20 BA2 and BA3, one entry per target
    std::vector<PhraseBar> phrase;    // N4: the phrase plan, one entry per context bar
    std::map<std::uint32_t, FigureMemory> figures;  // N4: the figures this region has stated
};

int absBarOf (const Plan& p, int bar) noexcept
{
    return p.ctx.regionStartBar + bar;
}

/** K-02: a chord change or section start that falls inside a group moves to the next group
    start. The tolerance is one 64th of a beat; an odd meter only, so 4/4 output is unchanged. */
double alignedChangeBeatOf (const Plan& p, double beat) noexcept
{
    if (! p.ctx.isOddMeter())
        return beat;

    return p.ctx.nextGroupStartAtOrAfter (beat, 1.0e-3);
}

/** K-02: the meter pulse in quarter notes, the distance from the last allowed approach note
    to the change: an eighth in 9/8 and 7/8, a quarter in 5/4. */
double pulseBeatsOf (const Plan& p) noexcept
{
    return p.ctx.isOddMeter() ? p.ctx.pulseBeats() : 1.0;
}

/** R20 BA8 and 2H-A03: the bar length in quarter note beats, the same length the band
    context and the other players read. An x/8 meter counts eighths in the context, so a 6/8
    bar is three quarter beats and twelve sixteenth steps. */
double barLengthOf (const BandContext& ctx) noexcept
{
    return juce::jmax (0.25, ctx.beatsPerBar());
}

/** 6/8 and 12/8: dotted-quarter compound meters (9/8 uses 2+2+2+3 aksak rather than 3+3+3). */
bool isCompoundMeterOf (const BandContext& ctx) noexcept
{
    const double unit = ctx.pocket.beatUnit > 0.0 ? ctx.pocket.beatUnit : 1.0;
    return unit < 0.999 && (ctx.pocket.beatsPerBar == 6 || ctx.pocket.beatsPerBar == 12);
}

double barStartOf (const Plan& p, int bar) noexcept
{
    return static_cast<double> (bar) * p.barLength;
}

int barOfBeat (const Plan& p, double beat) noexcept
{
    return juce::jmax (0, static_cast<int> (std::floor ((beat + 1.0e-6) / p.barLength)));
}

int barStepOf (const Plan& p, double beat) noexcept
{
    const int step = static_cast<int> (std::llround (beat * kStepsPerBeat));
    return ((step % p.barSteps) + p.barSteps) % p.barSteps;
}

/** The context bar a bar of this plan belongs to. They differ only in x/8 meters, where this
    plan counts a bar of three quarter beats and the band context counts the numerator. */
int contextBarOf (const Plan& p, int bar) noexcept
{
    return p.ctx.barOf (barStartOf (p, bar) + 1.0e-3);
}

int spanIndexAt (const std::vector<ChordSpan>& spans, double beat) noexcept;

void planBars (Plan& p)
{
    const auto& r = p.request;
    const auto& style = *p.style;

    p.bars.assign (static_cast<std::size_t> (p.numBars), BarPlan());

    for (int b = 0; b < p.numBars; ++b)
    {
        auto& bp = p.bars[static_cast<std::size_t> (b)];
        const int absBar = absBarOf (p, b);
        const double barBeat = barStartOf (p, b);
        const double energy = p.ctx.energyAt (barBeat + 0.01);
        const auto* section = p.ctx.sectionAt (barBeat + 0.01);
        const int contextBar = contextBarOf (p, b);

        // N6c: energy moves the figure tier as far as the spec's sparse verse and driving chorus need.
        bp.cx = clampUnit (r.complexity + (energy - 0.5) * 0.9);
        bp.ix = clampUnit (r.intensity + (energy - 0.5) * 0.50);

        if (section != nullptr && section->role == SectionRole::breakdown)
            bp.cx = juce::jmin (bp.cx, 0.2);

        int tier = bp.cx < 0.34 ? 0 : (bp.cx < 0.67 ? 1 : 2);
        const double distanceLow = std::abs (bp.cx - 0.34);
        const double distanceHigh = std::abs (bp.cx - 0.67);

        if (distanceLow < 0.06 || distanceHigh < 0.06)
        {
            const bool nearLow = distanceLow <= distanceHigh;
            const int neighbour = nearLow ? (bp.cx < 0.34 ? 1 : 0) : (bp.cx < 0.67 ? 2 : 1);

            // N6c: the near-boundary draw is per section, so a section keeps one tier and its figure repeats.
            const int tierKey = (contextBar >= 0 && static_cast<std::size_t> (contextBar) < p.phrase.size())
                                    ? juce::jmax (0, p.phrase[static_cast<std::size_t> (contextBar)].sectionIndex)
                                    : absBar / 4;

            if (drawUnit (p.seed, "tier", tierKey, 0, "tier") < 0.5)
                tier = neighbour;
        }

        bp.tier = tier;
        bp.turn = (b % 4 == 3) || p.ctx.isTransitionBar (contextBar);

        // N4: the phrase role and the figure keys of this bar, from the shared phrase plan.
        if (contextBar >= 0 && static_cast<std::size_t> (contextBar) < p.phrase.size())
        {
            const auto& entry = p.phrase[static_cast<std::size_t> (contextBar)];
            bp.phraseRole = entry.role;
            bp.figureKey = entry.figureKey;
            bp.anchorKey = entry.anchorKey;
        }

        // N4: a pop or rock pre-chorus holds the dominant (the root of the section's last chord) as a pedal.
        if (section != nullptr && section->role == SectionRole::preChorus && isPopRockBass (style)
            && ! p.ctx.chords.empty())
        {
            const int lastSpan = spanIndexAt (p.ctx.chords, section->endBeat - 0.01);
            const int firstSpan = spanIndexAt (p.ctx.chords, section->startBeat + 0.01);
            bp.pedal = true;
            bp.pedalPitch = closestPitch (p.ctx.chords[static_cast<std::size_t> (lastSpan)].rootPc,
                                          p.anchors[static_cast<std::size_t> (firstSpan)], r.lowestNote, r.highestNote);
        }

        // R20 I5: when another player owns the bar, the bass simplifies one tier and leaves its
        // own fill out. A bass-owned bar keeps the full tier. Empty decisions change nothing.
        FillOwner owner = FillOwner::none;
        const auto& owners = p.ctx.decisions.fillOwner;

        if (contextBar >= 0 && contextBar < static_cast<int> (owners.size()))
            owner = owners[static_cast<std::size_t> (contextBar)];

        const bool anotherPlayerOwns = owner != FillOwner::none && owner != FillOwner::bass;

        if (anotherPlayerOwns)
            tier = juce::jmax (0, tier - 1);

        bp.fillBar = ! anotherPlayerOwns && bp.turn && r.fills > 0.15
                     && drawUnit (p.seed, "fill", absBar, 0, "fill") < 0.35 + 0.65 * r.fills;

        if (style.walking)
            continue;

        if (bp.turn)
        {
            bp.cell = GrooveCell (style.turn.c_str());
        }
        else
        {
            const auto& list = tier == 0 ? style.tier0 : (tier == 1 ? style.tier1 : style.tier2);
            const int n = static_cast<int> (list.size());
            const int aIndex = juce::jlimit (0, n - 1,
                                             static_cast<int> (drawUnit (p.seed, "pattern", b / 8, 0, "variantA") * n));
            const int index = ((b / 4) % 2 == 0) ? aIndex : (aIndex + 1) % n;
            bp.cell = list[static_cast<std::size_t> (index)];
        }

        if (bp.fillBar)
        {
            const int n = static_cast<int> (style.fills.size());
            const int pick = juce::jlimit (0, n - 1,
                                           static_cast<int> (drawUnit (p.seed, "fillShape", absBar, 0, "shape") * n));
            bp.fillShape = style.fills[static_cast<std::size_t> (pick)];
            bp.fillBeats = juce::jmin (juce::jmax (1, static_cast<int> (std::lround (p.barLength))),
                                       r.fills < 0.45 ? 1 : 2);
            bp.pickup = r.fills >= 0.8;
            bp.fillStep = (r.fillComplexity < 0.5 && bp.fillShape != funkPush) ? 2 : 1;
        }
    }
}

//==============================================================================
// Groove grid

/** The cell character at one of its own steps, wrapping only when a longer bar deliberately
    cycles the cell's beats (never a hidden 16 step modulo). */
char cellAt (const GrooveCell& cell, int step) noexcept
{
    if (cell.length <= 0 || cell.steps.empty())
        return '.';

    const int wrapped = ((step % cell.length) + cell.length) % cell.length;
    return cell.steps[static_cast<std::size_t> (wrapped)];
}

/** R20 BA8: one bar step of a cell in any meter. 4/4 and shorter simple meters read the cell
    as written. Compound meters stretch one cell beat over each dotted-quarter pulse. Longer
    simple meters cycle the cell's beats, and the caller adds the pulse skeleton. */
char cellRoleAt (const Plan& p, const GrooveCell& cell, int step) noexcept
{
    if (step < 0 || step >= p.barSteps)
        return '.';

    // The cell's own resolution: four steps per beat is the sixteenth grid, a cell written at
    // another resolution is read in proportion.
    const int resolution = cell.stepsPerBeat > 0 ? cell.stepsPerBeat : kStepsPerBeat;
    const auto cellStep = [resolution] (int barStep)
    {
        return barStep * resolution / kStepsPerBeat;
    };

    if (p.compoundMeter)
    {
        const int pulse = step / 6;
        const int inPulse = step % 6;
        const char role = cellAt (cell, cellStep (pulse * 4 + (inPulse * 4) / 6));

        // 2H-A03: (inPulse * 4) / 6 repeats cell positions 0 and 2 one sixteenth later.
        // The second hit is a sustain, not a retrigger of the note just played.
        if ((inPulse == 1 || inPulse == 4) && role != '.' && role != '-')
            return '-';

        return role;
    }

    if (p.barSteps <= 16)
        return cellAt (cell, cellStep (step));

    const int pulse = step / kStepsPerBeat;
    const int inPulse = step % kStepsPerBeat;
    return cellAt (cell, cellStep ((pulse % 4) * kStepsPerBeat + inPulse));
}

/** R20 BA8: the bar-level skeleton. Compound meters anchor every dotted-quarter pulse (root,
    fifth, root, fifth). Odd meters put the root on 1, the fifth on the secondary strong pulse
    and an approach on the last pulse. The skeleton owns those pulses; the cell keeps the rest. */
char meterSkeletonRole (const Plan& p, int step, char role) noexcept
{
    if (step == 0)
        return role == '.' || role == '-' ? 'R' : role;

    if (p.compoundMeter)
    {
        if (step % 6 != 0)
            return role;

        return (step / 6) % 2 == 0 ? 'R' : '5';
    }

    if (! p.meterSkeleton)
        return role;

    if (step % kStepsPerBeat != 0)
        return role;

    const int pulses = juce::jmax (1, static_cast<int> (std::ceil (p.barLength - 1.0e-6)));
    const int pulse = step / kStepsPerBeat;

    if (pulse == (pulses + 1) / 2)
        return '5';

    if (pulse == pulses - 1)
        return 'A';

    return role;
}

char melodyRole (const Plan& p, char role, int absBar, int step, int tier) noexcept
{
    const double melody = p.request.melody;

    if (melody < 0.2)
    {
        if (role == '5' || role == 'F' || role == '3' || role == '7' || role == 'A' || role == 'S')
            return 'R';

        if (role == 'O' && p.request.octaves < 0.5)
            return 'R';

        return role;
    }

    if (melody < 0.4)
    {
        if (role == '3' || role == '7' || role == 'A' || role == 'S')
            return step == p.barSteps / 2 ? '5' : 'R';

        return role;
    }

    if (melody < 0.6)
    {
        if (role == 'A' || role == 'S')
            return drawUnit (p.seed, "melody", absBar, step, "melody") < 0.5 ? '5' : 'R';

        return role;
    }

    if (melody >= 0.8 && tier == 2 && role == 'R' && step % 8 == 6
        && drawUnit (p.seed, "riff", absBar, step, "riff") < 0.25)
        return drawUnit (p.seed, "riff", absBar, step, "riffPick") < 0.5 ? '3' : '5';

    return role;
}

int figureDrawBar (const Plan& p, int bar) noexcept;

void writeCells (Plan& p)
{
    for (int b = 0; b < p.numBars; ++b)
    {
        const auto& bp = p.bars[static_cast<std::size_t> (b)];
        const int absBar = figureDrawBar (p, b);

        for (int s = 0; s < p.barSteps; ++s)
        {
            const int g = b * p.barSteps + s;

            if (g >= p.totalSteps)
                break;

            char role = cellRoleAt (p, bp.cell, s);
            role = melodyRole (p, role, absBar, s, bp.tier);
            role = meterSkeletonRole (p, s, role);

            // N6: a chorus-level bar plays more octave pops (the pops stay inside the planned register).
            const bool chorusBar = BandContext::isChorusLevel (p.ctx.energyAt (barStartOf (p, b) + 0.01));
            const double octaveChance = (p.request.octaves + (chorusBar ? 0.3 : 0.0)) * 0.5;

            if (role == 'R' && s > 0 && s % 4 == 2
                && drawUnit (p.seed, "octavePop", absBar, s, "octavePop") < octaveChance)
                role = 'O';

            p.grid[static_cast<std::size_t> (g)].role = role;
        }
    }
}

void writeFill (Plan& p, int b)
{
    const auto& bp = p.bars[static_cast<std::size_t> (b)];
    const int base = b * p.stepsPerBar;
    const int beatSteps = bp.fillBeats * kStepsPerBeat;
    const int start = juce::jmax (0, p.stepsPerBar - beatSteps);

    int step = bp.fillStep;

    if ((bp.fillShape == chromaticRun || bp.fillShape == octavePickup) && beatSteps / step < 3)
        step = 1;

    for (int s = start; s < p.stepsPerBar; ++s)
        p.grid[static_cast<std::size_t> (base + s)] = GridCell();

    std::vector<int> slots;

    for (int s = start; s < p.stepsPerBar; s += step)
        slots.push_back (s);

    const int n = static_cast<int> (slots.size());

    for (int k = 0; k < n; ++k)
    {
        char role = '.';
        int index = 0;

        switch (bp.fillShape)
        {
            case walkUp:
                role = k == n - 1 ? 'A' : 'S';
                break;

            case chromaticRun:
                if (n >= 3 && k >= n - 3)
                {
                    role = 'C';
                    index = k - (n - 3);
                }
                break;

            case octavePickup:
                if (n >= 3 && k >= n - 3)
                    role = k == n - 3 ? 'R' : (k == n - 2 ? 'O' : 'R');
                break;

            case funkPush:
                role = "5O7O"[k % 4];
                break;

            case arpDown:
                role = "O53A"[k % 4];
                break;
        }

        if (role != '.')
        {
            GridCell cell;
            cell.role = role;
            cell.fillIndex = index;
            cell.fill = true;
            p.grid[static_cast<std::size_t> (base + slots[static_cast<std::size_t> (k)])] = cell;
        }
    }

    if (bp.pickup && start >= 2)
    {
        GridCell cell;
        cell.role = 'S';
        cell.fill = true;
        cell.pickup = true;
        p.grid[static_cast<std::size_t> (base + start - 2)] = cell;
    }
}

/** Extra dead notes on empty 16th e and a steps that lead into an 8th note or a followed kick. */
void addGhostExtras (Plan& p)
{
    for (int g = 0; g + 1 < p.totalSteps; ++g)
    {
        const int s = g % p.stepsPerBar;

        if (s == 0 || s % 2 == 0)
            continue;

        if (p.grid[static_cast<std::size_t> (g)].role != '.')
            continue;

        const char next = p.grid[static_cast<std::size_t> (g + 1)].role;
        const bool leadsIn = (next != '.' && next != '-') || p.ctx.kickAt ((g + 1) * 0.25) > 0.5f;

        if (! leadsIn)
            continue;

        const int absBar = figureDrawBar (p, g / p.stepsPerBar);

        if (drawUnit (p.seed, "ghostExtra", absBar, s, "ghostExtra") < p.request.ghostsAndMutes * 0.6)
        {
            GridCell cell;
            cell.role = 'x';
            p.grid[static_cast<std::size_t> (g)] = cell;
        }
    }
}

/** R20 BA7: optional pickup hits into beats 2 and 4, on an empty eighth before each. */
void addPickupHits (Plan& p)
{
    if (! p.request.pickupHits)
        return;

    for (int b = 0; b < p.numBars; ++b)
    {
        const int absBar = figureDrawBar (p, b);
        const int base = b * p.stepsPerBar;

        for (int beat = 1; beat < static_cast<int> (std::lround (p.barLength)); beat += 2)
        {
            const int targetStep = beat * kStepsPerBeat;
            const int pickupStep = targetStep - 2;

            if (pickupStep < 2 || pickupStep >= p.stepsPerBar)
                continue;

            const char current = p.grid[static_cast<std::size_t> (base + pickupStep)].role;

            if (current != '.' && current != '-')
                continue;

            GridCell cell;
            cell.role = 'S';
            cell.pickup = true;
            p.grid[static_cast<std::size_t> (base + pickupStep)] = cell;
        }
    }
}

/** R20 I2: a fill preceded by a jump of at least this much section energy leaves its first half
    empty, so the drummer's fill has room. UNVERIFIED: report 20 names the behaviour, not a value. */
constexpr double kFillEnergyJumpForRest = 0.30;

/** Empties every grid cell in [from, to) region beats. */
void clearGridRange (Plan& p, double from, double to)
{
    const int first = juce::jmax (0, static_cast<int> (std::ceil (from * kStepsPerBeat - 1.0e-9)));
    const int last = juce::jmin (p.totalSteps,
                                 static_cast<int> (std::ceil (to * kStepsPerBeat - 1.0e-9)));

    for (int g = first; g < last; ++g)
        p.grid[static_cast<std::size_t> (g)] = GridCell();
}

/** R20 I2: a short ascending run that lands on the fill's end. The last note is an approach, so
    the pitch pass resolves it into whatever chord the landing sits on. */
void writeLeadRun (Plan& p, double from, double landing)
{
    clearGridRange (p, from, landing);

    const int landingStep = static_cast<int> (std::llround (landing * kStepsPerBeat));
    const int firstStep = juce::jmax (0, static_cast<int> (std::ceil (from * kStepsPerBeat - 1.0e-9)));
    const int lastStep = juce::jmin (p.totalSteps - 1, landingStep - 1);

    if (lastStep < firstStep)
        return;

    const int count = lastStep - firstStep + 1;

    for (int i = 0; i < count; ++i)
    {
        GridCell cell;
        cell.role = i == count - 1 ? 'A' : (i == 0 && count > 2 ? '5' : 'S');
        p.grid[static_cast<std::size_t> (firstStep + i)] = cell;
    }
}

/** R20 I2: read the drummer's fill spans. The bass rests the first half of a fill after a large
    energy jump, and elsewhere plays a lead run into the landing. Empty spans change nothing. */
void applyDrumFillSpans (Plan& p)
{
    for (const auto& span : p.ctx.decisions.fillSpans)
    {
        const double start = juce::jmax (0.0, span.startBeat);
        const double landing = juce::jmin (p.regionLength, span.endBeat);

        if (landing - start < 0.25)
            continue;

        const double jump = p.ctx.energyAt (landing + 0.01) - p.ctx.energyAt (start - 0.01);
        const bool largeJump = jump >= kFillEnergyJumpForRest;
        const double half = start + (landing - start) * 0.5;

        if (largeJump)
            clearGridRange (p, start, half);

        const double runStart = juce::jmax (landing - 1.0, largeJump ? half : start);
        writeLeadRun (p, juce::jmin (runStart, landing - 0.25), landing);
    }
}

/** R20 BA9 808: an empty eighth right after a played note repeats it, which turns the long
    sustained style into the stuttered 808. Fill bars are left to the fill writer. */
void addRepeats (Plan& p)
{
    if (p.request.repeats <= 0.0)
        return;

    for (int b = 0; b < p.numBars; ++b)
    {
        if (p.bars[static_cast<std::size_t> (b)].fillBar)
            continue;

        const int base = b * p.stepsPerBar;
        const int absBar = figureDrawBar (p, b);

        for (int s = 0; s + 2 < p.stepsPerBar; s += 2)
        {
            const char role = p.grid[static_cast<std::size_t> (base + s)].role;

            if (role == '.' || role == '-' || role == 'x' || role == 'A' || role == 'S'
                || role == 'N' || role == 'C')
                continue;

            const char next = p.grid[static_cast<std::size_t> (base + s + 2)].role;

            if (next != '.' && next != '-')
                continue;

            if (drawUnit (p.seed, "repeat", absBar, s, "repeat") >= p.request.repeats)
                continue;

            GridCell cell;
            cell.role = role;
            p.grid[static_cast<std::size_t> (base + s + 2)] = cell;
        }
    }
}

/** True when the drums rest this bar's bass (BandContext::decisions.layOutBass). */
bool bassLaidOutAt (const Plan& p, int bar) noexcept
{
    const int contextBar = contextBarOf (p, bar);
    return contextBar >= 0 && static_cast<std::size_t> (contextBar) < p.ctx.decisions.layOutBass.size()
           && p.ctx.decisions.layOutBass[static_cast<std::size_t> (contextBar)];
}

/** N4: a pop or rock pre-chorus bar keeps its figure's rhythm. A sparse figure (fewer than four played
    steps) becomes 8th note pulses on the pedal. Fill bars keep their own fill. */
void applyPedalRhythm (Plan& p)
{
    for (int b = 0; b < p.numBars; ++b)
    {
        const auto& bp = p.bars[static_cast<std::size_t> (b)];

        if (! bp.pedal || bp.fillBar)
            continue;

        const int base = b * p.stepsPerBar;
        int played = 0;

        for (int s = 0; s < p.stepsPerBar && base + s < p.totalSteps; ++s)
        {
            const char role = p.grid[static_cast<std::size_t> (base + s)].role;
            played += (role != '.' && role != '-') ? 1 : 0;
        }

        if (played >= 4)
            continue;

        for (int s = 0; s < p.stepsPerBar; ++s)
        {
            GridCell cell;

            if (base + s < p.totalSteps && s % 2 == 0)
                cell.role = 'R';

            p.grid[static_cast<std::size_t> (base + s)] = cell;
        }
    }
}

void copyFigureRow (Plan& p, int bar, const std::vector<GridCell>& row)
{
    const int base = bar * p.stepsPerBar;

    for (int s = 0; s < p.stepsPerBar && base + s < p.totalSteps; ++s)
        p.grid[static_cast<std::size_t> (base + s)] = row[static_cast<std::size_t> (s)];
}

/** N4: figure memory on the grid. The first anchor bar of each figure key in a section states its row
    (generated as before). Every later anchor bar with that key plays the stated row again, so its steps,
    sustains and degrees repeat, and each degree resolves against that bar's own chord. A varied bar plays
    its section's parity figure, and applyMutations changes 1 to 3 of its steps. Fill bars and bars the
    drums rest are left alone. */
void applyFigureMemory (Plan& p)
{
    for (int b = 0; b < p.numBars; ++b)
    {
        auto& bp = p.bars[static_cast<std::size_t> (b)];

        if (bp.figure == FigureUse::stated)
        {
            const int base = b * p.stepsPerBar;
            auto& memory = p.figures[bp.figureKey];
            memory.stated = true;
            memory.row.assign (static_cast<std::size_t> (p.stepsPerBar), GridCell());

            for (int s = 0; s < p.stepsPerBar && base + s < p.totalSteps; ++s)
                memory.row[static_cast<std::size_t> (s)] = p.grid[static_cast<std::size_t> (base + s)];
        }
        else if (bp.figure == FigureUse::repeated)
        {
            copyFigureRow (p, b, p.figures[bp.figureKey].row);
        }
        else if (bp.figure == FigureUse::varied)
        {
            copyFigureRow (p, b, p.figures[bp.anchorKey].row);
        }
    }
}

/** N4: the bar whose draws a figure bar uses. Stated, repeated and varied bars draw as their stated bar,
    so the same figure makes the same choices (approach, target, band lock). Other bars draw as themselves. */
int figureDrawBar (const Plan& p, int bar) noexcept
{
    if (bar < 0 || bar >= p.numBars)
        return absBarOf (p, juce::jmax (0, bar));

    const auto& bp = p.bars[static_cast<std::size_t> (bar)];
    const bool inFigure = bp.figure != FigureUse::none;

    if (inFigure && bp.statedAbs >= 0)
        return bp.statedAbs;

    if (inFigure && bp.figureBar >= 0)
        return absBarOf (p, bp.figureBar);

    return absBarOf (p, bar);
}

/** N4b: one stated figure as a var, so a later region of the same track can read it. The row, the tiers and the
    pitches of the figure are kept whole; the steps tell a bar length apart. */
juce::var figureMemoryToVar (const FigureMemory& memory, int steps)
{
    juce::Array<juce::var> row;

    for (const auto& cell : memory.row)
    {
        juce::Array<juce::var> item;
        item.add (static_cast<int> (cell.role));
        item.add (cell.fillIndex);
        item.add (cell.fill ? 1 : 0);
        item.add (cell.pickup ? 1 : 0);
        row.add (juce::var (item));
    }

    juce::Array<juce::var> tiers;

    for (const auto& [step, tier] : memory.tierByStep)
    {
        juce::Array<juce::var> item;
        item.add (step);
        item.add (tier);
        tiers.add (juce::var (item));
    }

    juce::Array<juce::var> pitches;

    for (const auto& [step, figure] : memory.pitchByStep)
    {
        juce::Array<juce::var> item;
        item.add (step);
        item.add (static_cast<int> (figure.role));
        item.add (figure.semitones);
        pitches.add (juce::var (item));
    }

    auto* object = new juce::DynamicObject();
    object->setProperty ("steps", steps);
    object->setProperty ("row", juce::var (row));
    object->setProperty ("tiers", juce::var (tiers));
    object->setProperty ("pitches", juce::var (pitches));
    return juce::var (object);
}

/** N4b: reads one carried figure back. False when it does not fit this region (another bar length, or a damaged
    entry), and the region then states its own figure as before. */
bool figureMemoryFromVar (const juce::var& value, int steps, FigureMemory& memory)
{
    const auto* object = value.getDynamicObject();

    if (object == nullptr || static_cast<int> (object->getProperty (juce::Identifier ("steps"))) != steps)
        return false;

    const auto* row = object->getProperty (juce::Identifier ("row")).getArray();

    if (row == nullptr || static_cast<int> (row->size()) != steps)
        return false;

    FigureMemory loaded;
    loaded.stated = true;

    for (const auto& item : *row)
    {
        const auto* cell = item.getArray();

        if (cell == nullptr || cell->size() != 4)
            return false;

        GridCell gridCell;
        gridCell.role = static_cast<char> (static_cast<int> (cell->getUnchecked (0)));
        gridCell.fillIndex = static_cast<int> (cell->getUnchecked (1));
        gridCell.fill = static_cast<int> (cell->getUnchecked (2)) != 0;
        gridCell.pickup = static_cast<int> (cell->getUnchecked (3)) != 0;
        loaded.row.push_back (gridCell);
    }

    if (const auto* tiers = object->getProperty (juce::Identifier ("tiers")).getArray())
        for (const auto& item : *tiers)
            if (const auto* pair = item.getArray(); pair != nullptr && pair->size() == 2)
                loaded.tierByStep[static_cast<int> (pair->getUnchecked (0))] = static_cast<int> (pair->getUnchecked (1));

    if (const auto* pitches = object->getProperty (juce::Identifier ("pitches")).getArray())
        for (const auto& item : *pitches)
            if (const auto* triple = item.getArray(); triple != nullptr && triple->size() == 3)
            {
                FigurePitch figure;
                figure.role = static_cast<char> (static_cast<int> (triple->getUnchecked (1)));
                figure.semitones = static_cast<int> (triple->getUnchecked (2));
                loaded.pitchByStep[static_cast<int> (triple->getUnchecked (0))] = figure;
            }

    memory = loaded;
    return true;
}

/** N4b: the key a figure is saved under in the memory: the hex of its figure key. */
juce::String figureKeyText (std::uint32_t key)
{
    return juce::String::toHexString (static_cast<juce::uint64> (key));
}

/** N4b: the carried figures of this region's bass (see BandContext::carriedFigures) become stated figures of the
    region before any bar plans. Their keys are taken as stated by an earlier bar (bar -1 here), so an anchor bar
    with one repeats it and a varied bar with one changes it, exactly as a bar of this region would. */
void loadCarriedFigures (Plan& p, std::map<std::uint32_t, int>& statedBar)
{
    const auto* root = p.ctx.carriedFigures.getDynamicObject();

    if (root == nullptr)
        return;

    const auto* bass = root->getProperty (juce::Identifier ("bass")).getDynamicObject();

    if (bass == nullptr)
        return;

    for (const auto& property : bass->getProperties())
    {
        FigureMemory memory;

        if (! figureMemoryFromVar (property.value, p.stepsPerBar, memory))
            continue;

        const auto key = static_cast<std::uint32_t> (property.name.toString().getHexValue64());
        p.figures[key] = memory;
        statedBar[key] = -1;
    }
}

/** N4b: every figure this region holds as stated, for the memory a later region reads. */
juce::var figuresVarOf (const Plan& p)
{
    auto* object = new juce::DynamicObject();

    for (const auto& [key, memory] : p.figures)
        if (memory.stated)
            object->setProperty (juce::Identifier (figureKeyText (key)), figureMemoryToVar (memory, p.stepsPerBar));

    return juce::var (object);
}

/** N4: decides every bar's figure use before any draw is made. The first anchor bar of each figure key
    in a section (not a fill, not laid out by the drums) states the figure, later anchors of that key
    repeat it, and a varied bar copies the figure of its section's parity once that figure is stated.
    Pop and rock pedal bars and walking styles are left to their own rules. */
void planFigureUses (Plan& p)
{
    if (p.style->walking)
        return;

    std::map<std::uint32_t, int> statedBar;
    loadCarriedFigures (p, statedBar);

    for (int b = 0; b < p.numBars; ++b)
    {
        auto& bp = p.bars[static_cast<std::size_t> (b)];
        bp.figure = FigureUse::none;
        bp.figureBar = -1;
        bp.statedAbs = -1;

        if (static_cast<std::size_t> (b) < p.phrase.size() && p.phrase[static_cast<std::size_t> (b)].sectionIndex >= 0)
        {
            const auto& phraseBar = p.phrase[static_cast<std::size_t> (b)];
            const int parity = ((phraseBar.barInSection % 2) + 2) % 2;
            bp.statedAbs = absBarOf (p, b) - phraseBar.barInSection + parity;
        }

        if (bp.fillBar || bp.anchorKey == 0 || bassLaidOutAt (p, b))
            continue;

        if (bp.phraseRole == PhraseRole::anchor)
        {
            const auto found = statedBar.find (bp.figureKey);

            if (found == statedBar.end())
            {
                statedBar[bp.figureKey] = b;
                bp.figure = FigureUse::stated;
                bp.figureBar = b;
            }
            else
            {
                bp.figure = FigureUse::repeated;
                bp.figureBar = found->second;
            }
        }
        else if (bp.phraseRole == PhraseRole::varied)
        {
            const auto found = statedBar.find (bp.anchorKey);

            if (found != statedBar.end())
            {
                bp.figure = FigureUse::varied;
                bp.figureBar = found->second;
            }
        }
    }
}

/** N4: the kicks the band lock reads. A repeated figure bar takes the kicks of its stated bar, shifted
    by whole bars, so the lock repeats with the figure even where the drummer's anchor bars differ. */
std::vector<RhythmOnset> figureKicks (const Plan& p, const std::vector<RhythmOnset>& kicks)
{
    std::vector<RhythmOnset> result;

    for (const auto& kick : kicks)
    {
        const int bar = barOfBeat (p, kick.gridBeat);
        const bool replaced = bar >= 0 && bar < p.numBars
                              && p.bars[static_cast<std::size_t> (bar)].figure == FigureUse::repeated;

        if (! replaced)
            result.push_back (kick);
    }

    for (int b = 0; b < p.numBars; ++b)
    {
        const auto& bp = p.bars[static_cast<std::size_t> (b)];

        if (bp.figure != FigureUse::repeated || bp.figureBar < 0)
            continue;

        const double shift = static_cast<double> (b - bp.figureBar) * p.barLength;

        for (const auto& kick : kicks)
        {
            if (barOfBeat (p, kick.gridBeat) != bp.figureBar)
                continue;

            RhythmOnset copy = kick;
            copy.gridBeat += shift;
            copy.beat += shift;
            result.push_back (copy);
        }
    }

    std::stable_sort (result.begin(), result.end(),
                      [] (const RhythmOnset& a, const RhythmOnset& c) { return a.beat < c.beat; });
    return result;
}

void buildGrid (Plan& p)
{
    p.grid.assign (static_cast<std::size_t> (p.totalSteps + p.stepsPerBar + 16), GridCell());

    if (p.style->walking)
        return;

    writeCells (p);
    addRepeats (p);

    for (int b = 0; b < p.numBars; ++b)
        if (p.bars[static_cast<std::size_t> (b)].fillBar)
            writeFill (p, b);

    addGhostExtras (p);
    addPickupHits (p);
    applyPedalRhythm (p);
    applyFigureMemory (p);
    applyDrumFillSpans (p);

    for (int b = 0; b < p.numBars; ++b)
    {
        const int contextBar = contextBarOf (p, b);
        if (contextBar >= 0 && static_cast<std::size_t> (contextBar) < p.ctx.decisions.layOutBass.size()
            && p.ctx.decisions.layOutBass[static_cast<std::size_t> (contextBar)])
            clearGridRange (p, barStartOf (p, b), barStartOf (p, b + 1));
    }
}

/** Turns the grid into note starts. Written length runs to the next step that is not a sustain. */
std::vector<Note> notesFromGrid (const Plan& p)
{
    std::vector<Note> notes;

    for (int g = 0; g < p.totalSteps; ++g)
    {
        const auto& cell = p.grid[static_cast<std::size_t> (g)];

        if (cell.role == '.' || cell.role == '-')
            continue;

        int next = g + 1;

        while (next < p.totalSteps && p.grid[static_cast<std::size_t> (next)].role == '-')
            ++next;

        Note n;
        n.straight = g * 0.25;
        n.rawLength = (next - g) * 0.25;
        n.role = cell.role;
        n.fillIndex = cell.fillIndex;
        n.fill = cell.fill;
        n.pickup = cell.pickup;
        n.dead = cell.role == 'x';
        n.absBar = absBarOf (p, g / p.stepsPerBar);

        // N4: a stated or repeated anchor figure step is kept against the kick lock.
        const int gridBar = juce::jlimit (0, p.numBars - 1, g / p.stepsPerBar);
        const auto figureUse = p.bars[static_cast<std::size_t> (gridBar)].figure;
        n.figure = figureUse == FigureUse::stated || figureUse == FigureUse::repeated;
        notes.push_back (n);
    }

    return notes;
}

//==============================================================================
// Pass 1: anchors. One register per chord span, chosen before any draw.

int spanIndexAt (const std::vector<ChordSpan>& spans, double beat) noexcept
{
    for (std::size_t i = 0; i < spans.size(); ++i)
        if (beat >= spans[i].startBeat - kEps && beat < spans[i].endBeat - kEps)
            return static_cast<int> (i);

    if (spans.empty())
        return 0;

    return beat < spans.front().startBeat ? 0 : static_cast<int> (spans.size()) - 1;
}

std::vector<int> computeAnchors (const std::vector<ChordSpan>& spans, int low, int high)
{
    std::vector<int> anchors;
    const int capped = high - 7;
    int previous = low + 7;

    for (std::size_t i = 0; i < spans.size(); ++i)
    {
        const int pc = spans[i].anchorPc();
        int anchor = 0;

        if (! closestInRange (pc, previous, low, capped, anchor))
            anchor = closestPitch (pc, previous, low, high);

        if (i > 0 && std::abs (anchor - previous) > 7)
        {
            int best = anchor;

            for (int alternative : { anchor - 12, anchor + 12 })
                if (alternative >= low && alternative <= capped
                    && std::abs (alternative - previous) < std::abs (best - previous))
                    best = alternative;

            anchor = best;
        }

        anchors.push_back (anchor);
        previous = anchor;
    }

    return anchors;
}
//==============================================================================
// R20 BA2: target-note planning. For every chord change the line picks a target T and the
// approach that resolves into it. The plan is drawn before any note exists, so the generator,
// the receipt and the tests all read the same values.

enum class ApproachType
{
    chromaticBelow = 0,
    chromaticAbove,
    scaleStep,
    dominant,
    octave,
    enclosure,
    none
};

const char* approachTypeId (ApproachType type) noexcept
{
    switch (type)
    {
        case ApproachType::chromaticBelow: return "chromaticBelow";
        case ApproachType::chromaticAbove: return "chromaticAbove";
        case ApproachType::scaleStep:      return "scaleStep";
        case ApproachType::dominant:       return "dominant";
        case ApproachType::octave:         return "octave";
        case ApproachType::enclosure:      return "enclosure";
        case ApproachType::none:           break;
    }

    return "none";
}

/** One draw from the style's BA2 column, by cumulative weight. */
ApproachType drawApproachType (const Plan& p, int absBar, int changeIndex) noexcept
{
    const auto& row = kBassPlanTuning.approachWeights[approachColumnFor (*p.style)];
    const double u = drawUnit (p.seed, "approachType", absBar, changeIndex, "approachType");
    double cumulative = 0.0;

    for (int i = 0; i < 6; ++i)
    {
        cumulative += row[i];

        if (u < cumulative)
            return static_cast<ApproachType> (i);
    }

    return ApproachType::none;
}

/** The root below the Melody floor, then root, third or fifth by the BA2 weights, placed
    nearest the line. A slash chord always targets its slash bass. */
int drawTargetPitch (const Plan& p, const ChordSpan& chord, int anchor, int reference, int absBar,
                     int changeIndex) noexcept
{
    if (p.request.melody < kBassPlanTuning.targetMelodyFloor || chord.bassPc >= 0)
        return anchor;

    const double u = drawUnit (p.seed, "target", absBar, changeIndex, "target");
    const double root = kBassPlanTuning.targetWeights[0];
    const double third = kBassPlanTuning.targetWeights[1];
    int pc = chord.rootPc;

    if (u >= root && u < root + third)
        pc = pcOf (chord.rootPc + (chord.third() < 0 ? chord.fifth() : chord.third()));
    else if (u >= root + third)
        pc = pcOf (chord.rootPc + chord.fifth());

    return closestPitch (pc, reference, p.request.lowestNote, p.request.highestNote);
}

/** A scale tone one step from the target, on the side nearest the line. */
int diatonicNeighbour (int target, int reference, const ChordSpan& chord, int low, int high) noexcept
{
    int best = 0;
    int bestDistance = std::numeric_limits<int>::max();

    for (int side : { -1, 1 })
    {
        for (int step = 1; step <= 2; ++step)
        {
            const int candidate = target + side * step;

            if (! inScale (chord, pcOf (candidate)))
                continue;

            const int distance = std::abs (candidate - reference);

            if (distance < bestDistance)
            {
                bestDistance = distance;
                best = candidate;
            }
        }
    }

    if (best == 0)
        best = target - 1;

    return intoRange (best, low, high);
}

int approachPitchFor (ApproachType type, int target, int reference, const ChordSpan& chord,
                      int low, int high, double sideDraw) noexcept
{
    switch (type)
    {
        case ApproachType::chromaticBelow:
            return intoRange (target - 1, low, high);

        case ApproachType::chromaticAbove:
            return intoRange (target + 1, low, high);

        case ApproachType::scaleStep:
        {
            const int diatonic = diatonicNeighbour (target, reference, chord, low, high);

            // Into a chord root a whole tone step becomes the leading tone below it: the
            // classic walk-in, and a semitone resolution instead of a whole tone.
            if (std::abs (diatonic - target) == 2 && pcOf (target) == chord.anchorPc())
                return intoRange (target - 1, low, high);

            return diatonic;
        }

        case ApproachType::dominant:
            return closestPitch (pcOf (target + 7), reference, low, high);

        case ApproachType::octave:
        {
            const int up = target + 12;
            const int down = target - 12;
            const bool upFits = up <= high;
            const bool downFits = down >= low;

            if (upFits && (! downFits || std::abs (up - reference) <= std::abs (down - reference)))
                return up;

            return downFits ? down : target;
        }

        case ApproachType::enclosure:
            return intoRange (target - 1, low, high);

        case ApproachType::none:
            break;
    }

    (void) chord;
    (void) sideDraw;
    return target;
}

/** The first note of an enclosure: a chromatic step above, or a scale step above. */
int enclosureFirstPitch (int target, int reference, const ChordSpan& chord, int low, int high,
                         double draw) noexcept
{
    int above = target + 1;

    if (draw < 0.5)
    {
        for (int step = 1; step <= 2; ++step)
        {
            if (inScale (chord, pcOf (target + step)))
            {
                above = target + step;
                break;
            }
        }
    }

    (void) reference;
    return intoRange (above, low, high);
}

void planWalkingTargets (Plan& p);

/** Fills p.approaches: one entry per chord change for the cell styles, one per bar for the
    walking style. Pure: no note is placed here. */
void planTargets (Plan& p)
{
    p.approaches.clear();

    if (p.style->walking)
    {
        planWalkingTargets (p);
        return;
    }

    const auto& spans = p.ctx.chords;
    const int count = static_cast<int> (spans.size());
    const int low = p.request.lowestNote;
    const int high = p.request.highestNote;
    int reference = p.anchors.empty() ? low + 7 : p.anchors.front();

    for (int i = 1; i < count; ++i)
    {
        const double rawChangeBeat = spans[static_cast<std::size_t> (i)].startBeat;
        const double changeBeat = alignedChangeBeatOf (p, rawChangeBeat);

        if (changeBeat <= kEps || changeBeat >= p.regionLength - kEps)
            continue;

        const ChordSpan& chord = spans[static_cast<std::size_t> (i)];
        // N4: a change inside a figure bar draws as the figure's stated bar, keyed by its place in the bar,
        // so a repeated figure gets the same target and approach.
        const int changeBar = barOfBeat (p, changeBeat);
        const int absBar = absBarOf (p, changeBar);
        const int drawIndex = i;

        BassApproachPlan plan;
        plan.changeBeat = changeBeat;
        plan.targetPitch = drawTargetPitch (p, chord, p.anchors[static_cast<std::size_t> (i)],
                                            reference, absBar, drawIndex);

        ApproachType type = ApproachType::none;

        if (p.request.melody >= 0.4)
            type = drawApproachType (p, absBar, drawIndex);

        plan.kind = approachTypeId (type);
        plan.approachPitch = approachPitchFor (type, plan.targetPitch, reference, chord, low, high,
                                               drawUnit (p.seed, "approachSide", absBar, drawIndex, "side"));

        if (type == ApproachType::enclosure)
            plan.firstPitch = enclosureFirstPitch (plan.targetPitch, reference, chord, low, high,
                                                   drawUnit (p.seed, "enclosure", absBar, drawIndex, "enclosure"));

        p.approaches.push_back (plan);
        reference = plan.targetPitch;
    }
}

/** Applies the BA2 plan to resolved notes: the change note lands on T, and the last note of
    the beat before it becomes the planned approach. A note that rings across the change is an
    anticipation and is left alone. */
void applyTargets (const Plan& p, std::vector<Note>& notes)
{
    const double pulse = pulseBeatsOf (p);

    for (const auto& plan : p.approaches)
    {
        // 2H-A06: a none plan means Melody asks for no approach, so no note is invented.
        if (plan.kind == "none")
            continue;

        const double change = plan.changeBeat;
        bool anyInWindow = false;
        bool pushInWindow = false;
        int slotIdx = -1;
        int windowNoteIdx = -1;
        int changeNoteIdx = -1;

        for (std::size_t idx = 0; idx < notes.size(); ++idx)
        {
            const auto& n = notes[idx];
            if (n.deleted || n.fill || n.dead)
                continue;

            // R20 I3: a section push already anticipates the next root, so the approach plan
            // leaves it alone and invents nothing over it.
            if (n.push)
            {
                if (n.straight >= change - pulse - kEps && n.straight < change - kEps)
                    pushInWindow = true;

                continue;
            }

            // A preset pitch (walking, triplet and gospel notes) is deliberate, never re-voiced,
            // but it still occupies the window so no extra approach is invented over it.
            if (n.presetPitch)
            {
                if (n.straight >= change - pulse - kEps && n.straight < change - kEps)
                    anyInWindow = true;

                continue;
            }

            if (changeNoteIdx < 0 && std::abs (n.straight - change) <= kEps)
                changeNoteIdx = static_cast<int> (idx);

            if (n.straight < change - pulse + kEps || n.straight >= change - kEps)
                continue;

            anyInWindow = true;

            if (windowNoteIdx < 0 || n.straight > notes[static_cast<std::size_t> (windowNoteIdx)].straight)
                windowNoteIdx = static_cast<int> (idx);

            if (n.straight + n.rawLength <= change + kEps)
                slotIdx = static_cast<int> (idx);
        }

        // K-02: the last pulse must carry the approach. If the cell note inside the pulse
        // rings over the change, it still becomes the approach and moves to the pulse start.
        if (slotIdx < 0 && p.ctx.isOddMeter() && windowNoteIdx >= 0)
            slotIdx = windowNoteIdx;

        if (changeNoteIdx >= 0)
        {
            notes[static_cast<std::size_t> (changeNoteIdx)].pitch = plan.targetPitch;
        }
        else if (p.ctx.isOddMeter())
        {
            // K-02: a change moved onto a group start gets its target note there, unless a
            // note already speaks at that beat.
            bool occupied = false;

            for (const auto& n : notes)
                if (! n.deleted && std::abs (n.straight - change) < 0.02)
                    occupied = true;

            if (! occupied)
            {
                Note target;
                target.straight = change;
                target.rawLength = juce::jmin (1.0, pulse);
                target.role = 'R';
                target.absBar = absBarOf (p, barOfBeat (p, change));
                target.pitch = plan.targetPitch;
                notes.push_back (target);
            }
        }

        if (pushInWindow && slotIdx < 0)
            continue;

        if (slotIdx >= 0)
        {
            const auto slotSizeT = static_cast<std::size_t> (slotIdx);

            // K-02: in an odd meter the approach speaks from the start of the last pulse,
            // so a cell note later inside that pulse moves to the pulse start.
            if (p.ctx.isOddMeter() && notes[slotSizeT].straight > change - pulse + kEps)
                notes[slotSizeT].straight = change - pulse;

            notes[slotSizeT].pitch = plan.approachPitch;
            notes[slotSizeT].approach = true;
            const double slotStraight = notes[slotSizeT].straight;
            const int slotAbsBar = notes[slotSizeT].absBar;

            if (plan.firstPitch != 0)
            {
                const double firstBeat = p.ctx.isOddMeter()
                                             ? slotStraight - juce::jmax (0.25, 0.5 * pulse)
                                             : slotStraight - 0.25;
                bool occupied = false;

                for (std::size_t otherIdx = 0; otherIdx < notes.size(); ++otherIdx)
                    if (otherIdx != slotSizeT && std::abs (notes[otherIdx].straight - firstBeat) < 0.01)
                        occupied = true;

                if (! occupied && firstBeat > change - pulse - kEps)
                {
                    Note enclosure;
                    enclosure.straight = firstBeat;
                    enclosure.rawLength = 0.25;
                    enclosure.role = 'A';
                    enclosure.absBar = slotAbsBar;
                    enclosure.approach = true;
                    enclosure.pitch = plan.firstPitch;
                    notes.push_back (enclosure);
                }
            }

            continue;
        }

        if (anyInWindow)
            continue;

        // Nothing in the last pulse: add the approach itself, on the last pulse before the
        // change. In 9/8 and 7/8 that is an eighth, in 5/4 a quarter. A 4/4 bar keeps the
        // shipped last eighth.
        Note added;
        added.straight = p.ctx.isOddMeter() ? change - pulse : change - 0.5;
        added.rawLength = p.ctx.isOddMeter() ? juce::jmax (0.25, pulse * 0.9) : 0.5;
        added.role = 'A';
        added.absBar = absBarOf (p, barOfBeat (p, change));
        added.approach = true;
        added.pitch = plan.approachPitch;

        if (plan.firstPitch != 0)
        {
            added.straight = p.ctx.isOddMeter() ? change - juce::jmax (0.25, 0.5 * pulse)
                                                : change - 0.25;
            added.rawLength = p.ctx.isOddMeter() ? juce::jmax (0.25, 0.5 * pulse) : 0.25;

            Note first = added;
            first.straight = p.ctx.isOddMeter() ? change - pulse : change - 0.5;
            first.pitch = plan.firstPitch;
            notes.push_back (first);
        }

        notes.push_back (added);
    }

    notes.erase (std::remove_if (notes.begin(), notes.end(),
                                 [] (const Note& n) { return n.deleted; }),
                 notes.end());

    std::stable_sort (notes.begin(), notes.end(),
                      [] (const Note& a, const Note& b) { return a.straight < b.straight; });
}


//==============================================================================
// Band lock: follow the drummer's kicks (section 9)

/** True when gridBeat carries a followed snare on an odd beat of the bar, the backbeat. */
bool backbeatSnareAt (const Plan& p, double gridBeat) noexcept
{
    const double inBar = std::fmod (gridBeat, p.barLength);
    const int beatIndex = static_cast<int> (std::llround (inBar));

    if (std::abs (inBar - beatIndex) > 1.0e-3 || beatIndex % 2 != 1)
        return false;

    for (const auto& onset : p.ctx.followRhythm)
        if (onset.snare > 0.6f && std::abs (onset.gridBeat - gridBeat) < 1.0e-3)
            return true;

    return false;
}

void applyBandLock (const Plan& p, std::vector<Note>& notes)
{
    const auto& r = p.request;

    if (p.ctx.followRhythm.empty() || r.followStrength <= 0.0)
        return;

    const auto kicks = figureKicks (p, p.ctx.kicksIn (0.0, p.regionLength));

    for (std::size_t k = 0; k < kicks.size(); ++k)
    {
        const auto& kick = kicks[k];
        const double grid = kick.gridBeat;
        const int absBar = absBarOf (p, barOfBeat (p, grid));
        const int step = barStepOf (p, grid);
        const bool rebound = k > 0 && players::beatsToMs (kick.beat - kicks[k - 1].beat, p.bpm) < 160.0;

        Note* nearest = nullptr;
        double best = kInf;

        for (auto& n : notes)
        {
            if (n.deleted || n.locked || n.dead)
                continue;

            const double distance = std::abs (n.straight - grid);

            if (distance <= 0.25 + kEps && distance < best)
            {
                best = distance;
                nearest = &n;
            }
        }

        if (rebound)
        {
            // The second hit of a kick double never creates or keeps a full note. N4: a figure step is kept,
            // because the kick before it may lie in a bar outside the figure and so differ between repeats.
            if (nearest != nullptr && ! nearest->figure)
            {
                if (r.ghostsAndMutes > 0.4)
                {
                    nearest->dead = true;
                    nearest->role = 'x';
                }
                else
                {
                    Note* previous = nullptr;

                    for (auto& n : notes)
                        if (! n.deleted && n.straight < nearest->straight - kEps
                            && (previous == nullptr || n.straight > previous->straight))
                            previous = &n;

                    if (previous != nullptr)
                        previous->rawLength = juce::jmax (previous->rawLength,
                                                          nearest->straight + nearest->rawLength - previous->straight);

                    nearest->deleted = true;
                }
            }

            continue;
        }

        // N4: a figure step keeps its stored 16th when a kick is within a 16th of it, so the figure repeats.
        if (nearest != nullptr && nearest->figure && std::abs (nearest->straight - grid) > kEps)
            continue;

        if (nearest != nullptr)
        {
            nearest->straight = grid;
            nearest->locked = true;
            nearest->kickBeat = kick.beat;
            nearest->kickResidualMs = kick.offsetMs;
            continue;
        }

        if (drawUnit (p.seed, "kickAdd", figureDrawBar (p, barOfBeat (p, grid)), step, "kickAdd")
            < r.followStrength * static_cast<double> (kick.kick))
        {
            Note n;
            n.straight = grid;
            n.role = (r.melody >= 0.6 && step % 4 == 2) ? '5' : 'R';
            n.locked = true;
            n.kickAdded = true;
            n.kickBeat = kick.beat;
            n.kickResidualMs = kick.offsetMs;
            n.absBar = absBar;
            notes.push_back (n);
        }
    }

    // Thinning: with a strong follow, drop some unlocked 16th e and a notes off the chord changes.
    if (r.followStrength > 0.6)
    {
        for (auto& n : notes)
        {
            if (n.deleted || n.locked || n.dead || n.fill)
                continue;

            const int step = barStepOf (p, n.straight);

            if (step % 2 == 0 || p.ctx.chordChangesAt (n.straight, 0.01))
                continue;

            if (drawUnit (p.seed, "thin", figureDrawBar (p, barOfBeat (p, n.straight)), step, "thin")
                < (r.followStrength - 0.6) * 1.5)
                n.deleted = true;
        }
    }

    notes.erase (std::remove_if (notes.begin(), notes.end(), [] (const Note& n) { return n.deleted; }),
                 notes.end());

    // R20 BA5: in funk a backbeat snare speaks alone unless the cell asks for a hit there, so a
    // note the lock added on one is never kept. Cell notes are untouched; kickOnly and off opt out.
    if (anyStyleIs (*p.style, { "funkSlap" }) && r.lockMode != "kickOnly" && r.lockMode != "off")
    {
        for (auto& n : notes)
        {
            if (! n.kickAdded || ! backbeatSnareAt (p, n.straight))
                continue;

            const int bar = barOfBeat (p, n.straight);
            const int step = barStepOf (p, n.straight);
            const char cellRole = p.grid[static_cast<std::size_t> (bar * p.stepsPerBar + step)].role;

            if (cellRole == '.' || cellRole == '-')
                n.deleted = true;
        }

        notes.erase (std::remove_if (notes.begin(), notes.end(), [] (const Note& n) { return n.deleted; }),
                     notes.end());
    }

    std::stable_sort (notes.begin(), notes.end(), [] (const Note& a, const Note& b) { return a.straight < b.straight; });

    // Kick added notes run up to the next note; locked notes are cut by the next note.
    for (std::size_t i = 0; i < notes.size(); ++i)
    {
        auto& n = notes[i];

        if (! n.locked)
            continue;

        const double limit = i + 1 < notes.size() ? notes[i + 1].straight - n.straight
                                                  : p.regionLength - n.straight;

        if (n.kickAdded)
            n.rawLength = juce::jmax (0.05, limit);
        else
            n.rawLength = juce::jmax (0.05, juce::jmin (n.rawLength, limit));
    }
}

//==============================================================================
// R20 BA9: 808 triplet repeats on the last beat of every four bar phrase.

/** Replaces the last beat of phrase-end bars with three root triplets. Fill bars keep their
    own fill. Empty triplets change nothing. */
void addTripletRepeats (Plan& p, std::vector<Note>& notes)
{
    if (p.request.triplets <= 0.0 || p.style->walking || p.ctx.chords.empty() || p.anchors.empty())
        return;

    for (int b = 0; b < p.numBars; ++b)
    {
        if (b % 4 != 3 || p.bars[static_cast<std::size_t> (b)].fillBar)
            continue;

        const int absBar = absBarOf (p, b);

        if (drawUnit (p.seed, "triplet", absBar, 0, "triplet") >= p.request.triplets)
            continue;

        const double barStart = barStartOf (p, b);
        const double barEnd = barStart + p.barLength;
        const double lastBeat = barEnd - 1.0;

        if (lastBeat <= barStart + kEps)
            continue;

        notes.erase (std::remove_if (notes.begin(), notes.end(),
                                     [lastBeat, barEnd] (const Note& n)
                                     {
                                         return ! n.fill && n.straight >= lastBeat - kEps
                                                && n.straight < barEnd - kEps;
                                     }),
                     notes.end());

        const int index = juce::jlimit (0, static_cast<int> (p.anchors.size()) - 1,
                                        spanIndexAt (p.ctx.chords,
                                                     juce::jmin (lastBeat,
                                                                 p.ctx.chords.back().endBeat - kEps)));
        const int pitch = p.anchors[static_cast<std::size_t> (index)];

        for (int k = 0; k < 3; ++k)
        {
            Note n;
            n.straight = lastBeat + static_cast<double> (k) / 3.0;
            n.rawLength = 1.0 / 3.0;
            n.role = 'R';
            n.absBar = absBar;
            n.presetPitch = true;
            n.pitch = pitch;
            n.articulation = "root";
            notes.push_back (n);
        }
    }

    notes.erase (std::remove_if (notes.begin(), notes.end(),
                                 [] (const Note& n) { return n.deleted; }),
                 notes.end());

    std::stable_sort (notes.begin(), notes.end(),
                      [] (const Note& a, const Note& b) { return a.straight < b.straight; });
}

//==============================================================================
// Pass 2: notes. Roles become pitches against the chord at each note.

void resolvePitches (const Plan& p, std::vector<Note>& notes)
{
    const auto& spans = p.ctx.chords;
    const int low = p.request.lowestNote;
    const int high = p.request.highestNote;
    const int count = static_cast<int> (spans.size());
    const bool chromaticStyle = anyStyleIs (*p.style, { "funkSlap", "motownSoul", "uprightJazz", "latinTumbao", "discoOctave" });
    const bool fifthStyle = anyStyleIs (*p.style, { "rockFinger", "indiePick", "countryTwoBeat" });
    int previous = -1;

    for (auto& n : notes)
    {
        if (n.presetPitch)
        {
            previous = n.pitch;
            continue;
        }

        const int index = spanIndexAt (spans, n.straight);
        const int nextIndex = index + 1 < count ? index + 1 : -1;
        int resolve = index;

        if (n.role == 'N' && nextIndex >= 0)
        {
            resolve = nextIndex;
        }
        else if (nextIndex >= 0)
        {
            const double change = spans[static_cast<std::size_t> (nextIndex)].startBeat;
            const double before = change - n.straight;

            if (before > -kEps && before <= 0.5 + kEps && n.straight + n.rawLength > change + kEps)
                resolve = nextIndex;
        }

        const ChordSpan& chord = spans[static_cast<std::size_t> (resolve)];
        const int anchor = p.anchors[static_cast<std::size_t> (resolve)];

        int target = p.anchors[static_cast<std::size_t> (index)];

        if (nextIndex >= 0 && spans[static_cast<std::size_t> (nextIndex)].startBeat - n.straight <= 2.0 + kEps)
            target = p.anchors[static_cast<std::size_t> (nextIndex)];

        const int reference = previous >= 0 ? previous : anchor;
        const int absBar = n.absBar;
        const int step = barStepOf (p, n.straight);
        int pitch = anchor;

        switch (n.role)
        {
            case 'A':
            {
                ApproachKind kind = ApproachKind::diatonic;

                if (p.request.melody >= 0.8 && chromaticStyle)
                    kind = ApproachKind::chromatic;
                else if (fifthStyle && p.request.melody < 0.7)
                    kind = ApproachKind::fifthBelow;

                pitch = approachPitch (target, reference, kind,
                                       drawUnit (p.seed, "approach", absBar, step, "approach"), low, high);
                n.approach = true;
                break;
            }

            case 'S':
                pitch = passingPitch (reference, target, chord, low, high);
                n.passing = true;
                break;

            case 'C':
                pitch = rolePitch ('C', chord, target, reference, n.fillIndex, low, high);
                break;

            case 'x':
                pitch = reference;
                break;

            default:
                // Fill anchors land on the target (the next chord's anchor), not on the current chord.
                pitch = rolePitch (n.role, chord, n.fill ? target : anchor, reference, 0, low, high);
                break;
        }

        n.pitch = intoRange (pitch, low, high);
        previous = n.pitch;
    }
}

/** R20 I3: on a decided section push the bass anticipates the section's own root on the last
    eighth before it. Empty decisions add nothing. */
void applySectionPushes (Plan& p, std::vector<Note>& notes)
{
    const auto& pushes = p.ctx.decisions.pushIntoSection;

    if (pushes.empty() || p.ctx.sections.empty() || p.ctx.chords.empty() || p.anchors.empty())
        return;

    const int count = juce::jmin (static_cast<int> (pushes.size()),
                                  static_cast<int> (p.ctx.sections.size()));

    for (int i = 1; i < count; ++i)
    {
        if (! pushes[static_cast<std::size_t> (i)])
            continue;

        const double start = p.ctx.sections[static_cast<std::size_t> (i)].startBeat;

        const double pushSpan = p.ctx.isOddMeter() ? p.ctx.pulseBeats() : 0.5;
        if (start <= pushSpan || start >= p.regionLength - 1.0e-6)
            continue;

        const double at = start - pushSpan;
        const int index = juce::jlimit (0, static_cast<int> (p.anchors.size()) - 1,
                                        spanIndexAt (p.ctx.chords,
                                                     juce::jmin (start, p.ctx.chords.back().endBeat - kEps)));

        // The push replaces a plain note on its step but never a fill or a kick-locked note.
        notes.erase (std::remove_if (notes.begin(), notes.end(),
                                     [at] (const Note& n)
                                     {
                                         return ! n.fill && ! n.locked
                                                && std::abs (n.straight - at) < 0.01;
                                     }),
                     notes.end());

        Note n;
        n.straight = at;
        n.rawLength = 0.5;
        n.role = 'R';
        n.absBar = absBarOf (p, barOfBeat (p, at));
        n.presetPitch = true;
        n.pitch = p.anchors[static_cast<std::size_t> (index)];
        n.push = true;
        n.articulation = "push";
        notes.push_back (n);
    }

    notes.erase (std::remove_if (notes.begin(), notes.end(),
                                 [] (const Note& n) { return n.deleted; }),
                 notes.end());

    std::stable_sort (notes.begin(), notes.end(),
                      [] (const Note& a, const Note& b) { return a.straight < b.straight; });
}

/** R20 section 10 gospel: the last beat of a bar that leads into a chord change becomes a
    chromatic walk-up into the new root. Fill bars keep their fill. */
void applyGospelWalkUps (Plan& p, std::vector<Note>& notes)
{
    if (! anyStyleIs (*p.style, { "gospel" }) || p.ctx.chords.empty() || p.anchors.empty())
        return;

    const int low = p.request.lowestNote;
    const int high = p.request.highestNote;

    for (int b = 0; b + 1 < p.numBars; ++b)
    {
        if (p.bars[static_cast<std::size_t> (b)].fillBar)
            continue;

        const double barStart = barStartOf (p, b);
        const double barEnd = barStart + p.barLength;

        if (! p.ctx.chordChangesAt (barEnd, 0.01) && (b % 4) != 3)
            continue;

        const double runStart = barEnd - 1.0;

        if (runStart < barStart + kEps)
            continue;

        const int index = juce::jlimit (0, static_cast<int> (p.anchors.size()) - 1,
                                        spanIndexAt (p.ctx.chords,
                                                     juce::jmin (barEnd,
                                                                 p.ctx.chords.back().endBeat - kEps)));
        const int target = p.anchors[static_cast<std::size_t> (index)];
        int start = target - 4;

        if (start < low)
            start = juce::jmin (high - 3, target + 1);

        notes.erase (std::remove_if (notes.begin(), notes.end(),
                                     [runStart, barEnd] (const Note& n)
                                     {
                                         return ! n.fill && n.straight >= runStart - kEps
                                                && n.straight < barEnd - kEps;
                                     }),
                     notes.end());

        for (int k = 0; k < 4; ++k)
        {
            Note n;
            n.straight = runStart + static_cast<double> (k) * 0.25;
            n.rawLength = 0.25;
            n.role = k == 3 ? 'A' : 'S';
            n.absBar = absBarOf (p, b);
            n.presetPitch = true;
            n.pitch = juce::jlimit (low, high, start + k);
            n.passing = k < 3;
            n.approach = k == 3;
            n.articulation = k == 3 ? "approach" : "passing";
            notes.push_back (n);
        }
    }

    notes.erase (std::remove_if (notes.begin(), notes.end(),
                                 [] (const Note& n) { return n.deleted; }),
                 notes.end());

    std::stable_sort (notes.begin(), notes.end(),
                      [] (const Note& a, const Note& b) { return a.straight < b.straight; });
}

//==============================================================================
// R20 BA3: Walking 2.0. Targets first, then the trajectory between them.
//
// beat 1 is a chord tone (root, third or fifth) nearest the trajectory, and the root on a
// chord change. beat 3 is a chord tone (third, fifth or seventh) moving toward the next
// beat 1. beat 2 is a passing tone between the two, chromatic when the gap is two semitones.
// beat 4 is the BA2 jazz column approach into the next beat 1. Two feel (half notes) at low
// energy and complexity, with a triplet skip pickup at 0.3 x Complexity; four feel otherwise.

struct WalkingBarPlan
{
    int beatOne = 0;
    int beatTwo = 0;
    int beatThree = 0;
    int beatFour = 0;
    std::vector<int> line;           // 2H-A07: one pitch per bar beat, any meter
    int firstPitch = 0;              // enclosure first note at beat 4
    int targetNext = 0;              // beat 1 of the next bar
    ApproachType approach = ApproachType::none;
    bool twoFeel = false;
    bool skipPickup = false;
    int skipFirst = 0;
    int skipSecond = 0;
};

/** A scale tone strictly between from and to, else the chromatic step. */
int passingBetween (int from, int to, const ChordSpan& chord, int low, int high) noexcept
{
    const int span = std::abs (to - from);

    if (span < 1)
        return from;

    const int direction = to > from ? 1 : -1;

    for (int distance = 1; distance < span; ++distance)
    {
        const int candidate = from + direction * distance;

        if (candidate >= low && candidate <= high && inScale (chord, pcOf (candidate)))
            return candidate;
    }

    return juce::jlimit (low, high, from + direction);
}

std::vector<WalkingBarPlan> planWalking (const Plan& p)
{
    const auto& spans = p.ctx.chords;
    const int low = p.request.lowestNote;
    const int high = p.request.highestNote;
    std::vector<WalkingBarPlan> plan (static_cast<std::size_t> (p.numBars));

    if (spans.empty())
        return plan;

    const double spanEnd = spans.back().endBeat - kEps;
    int direction = 1;
    int previous = p.anchors.empty() ? low + 7 : p.anchors.front();

    // Pass 1: beat 1 of every bar, so beat 4 can approach the next one.
    for (int b = 0; b < p.numBars; ++b)
    {
        auto& w = plan[static_cast<std::size_t> (b)];
        const double barStart = barStartOf (p, b);
        const int index = spanIndexAt (spans, juce::jmin (barStart, spanEnd));
        const ChordSpan& chord = spans[static_cast<std::size_t> (index)];
        const int absBar = absBarOf (p, b);
        const bool changeHere = b == 0 || p.ctx.chordChangesAt (barStart, 0.01);

        if (previous <= low + kBassPlanTuning.registerMargin)
            direction = 1;
        else if (previous >= high - kBassPlanTuning.registerMargin)
            direction = -1;

        if (changeHere)
        {
            // N4: beat 1 is a chord tone. A slash bass that is not a chord tone gives way to the root.
            const bool bassIsTone = chord.bassPc < 0
                                    || chord.hasInterval (pcOf (chord.bassPc - chord.rootPc));
            w.beatOne = bassIsTone ? p.anchors[static_cast<std::size_t> (index)]
                                   : closestPitch (chord.rootPc, p.anchors[static_cast<std::size_t> (index)], low, high);
        }
        else
        {
            const double u = drawUnit (p.seed, "walkBeatOne", absBar, 0, "walkBeatOne");
            const auto& weights = kBassPlanTuning.beatOneWeights;
            const int thirdPc = chord.third() < 0 ? chord.fifth() : chord.third();
            int pc = chord.rootPc;

            if (u >= weights[0] && u < weights[0] + weights[1])
                pc = pcOf (chord.rootPc + thirdPc);
            else if (u >= weights[0] + weights[1])
                pc = pcOf (chord.rootPc + chord.fifth());

            w.beatOne = closestPitch (pc, previous + direction * 2, low, high);

            if (w.beatOne == previous)
            {
                // Never repeat: take the nearest other chord tone in the direction of travel.
                int alternative = 0;
                int alternativeDistance = std::numeric_limits<int>::max();

                for (const int tonePc : chord.pitchClasses())
                {
                    const int candidate = closestPitch (tonePc, previous + direction * 3, low, high);

                    if (candidate == previous)
                        continue;

                    const int distance = std::abs (candidate - previous);

                    if (distance < alternativeDistance)
                    {
                        alternativeDistance = distance;
                        alternative = candidate;
                    }
                }

                if (alternative != 0)
                    w.beatOne = alternative;
            }
        }

        previous = w.beatOne;
    }

    // Pass 2: the beats between the targets.
    for (int b = 0; b < p.numBars; ++b)
    {
        auto& w = plan[static_cast<std::size_t> (b)];
        const double barStart = barStartOf (p, b);
        const int index = spanIndexAt (spans, juce::jmin (barStart, spanEnd));
        const int nextIndex = spanIndexAt (spans, juce::jmin (barStart + p.barLength, spanEnd));
        const ChordSpan& chord = spans[static_cast<std::size_t> (index)];
        const ChordSpan& nextChord = spans[static_cast<std::size_t> (nextIndex)];
        const int absBar = absBarOf (p, b);
        w.targetNext = b + 1 < p.numBars ? plan[static_cast<std::size_t> (b + 1)].beatOne
                                         : p.anchors[static_cast<std::size_t> (nextIndex)];

        const double energy = p.ctx.energyAt (barStart + 0.01);
        const auto* section = p.ctx.sectionAt (barStart + 0.01);
        const bool chorus = section != nullptr
                            && (section->role == SectionRole::chorus
                                || section->role == SectionRole::postChorus);
        w.twoFeel = ! chorus && energy < kBassPlanTuning.twoFeelEnergy
                    && p.bars[static_cast<std::size_t> (b)].cx < kBassPlanTuning.twoFeelComplexity;

        const int barBeats = juce::jmax (1, static_cast<int> (std::floor (p.barLength + 1.0e-6)));
        const bool isFourFour = (barBeats == 4 && std::abs (p.barLength - 4.0) <= 1.0e-3);

        if (! isFourFour)
            w.twoFeel = false;

        // R20 section 10: jazzTwoFeel stays in half notes whatever the section energy says.
        if (p.style->twoFeel && barBeats == 4)
            w.twoFeel = true;

        // 2H-A07: beat 3 is heard against the chord sounding at beat 3, so a two beat chord
        // change like | Dm7 G7 | uses the G7 tones, not the chord at the bar start.
        const ChordSpan& beatThreeChord = p.ctx.chordAt (barStart + 2.0);

        const int direction = w.targetNext >= w.beatOne ? 1 : -1;
        const int midpoint = (w.beatOne + w.targetNext) / 2;
        int best = 0;
        int bestDistance = std::numeric_limits<int>::max();

        for (const int interval : { beatThreeChord.third(), beatThreeChord.fifth(), beatThreeChord.seventh() })
        {
            if (interval < 0)
                continue;

            const int candidate = closestPitch (pcOf (beatThreeChord.rootPc + interval),
                                                midpoint + direction * 2, low, high);

            // Beat 2 is a passing tone strictly between beats 1 and 3, so beat 3 must be at
            // least two semitones away from beat 1.
            if (candidate == w.beatOne || std::abs (candidate - w.beatOne) < 2)
                continue;

            const int distance = std::abs (candidate - midpoint);

            if (distance < bestDistance)
            {
                bestDistance = distance;
                best = candidate;
            }
        }

        w.beatThree = best;

        if (w.beatThree == 0)
        {
            int candidate = closestPitch (pcOf (beatThreeChord.rootPc + beatThreeChord.fifth()),
                                          w.beatOne + direction * 3, low, high);

            if (candidate == w.beatOne)
                candidate = intoRange (w.beatOne + direction * 3, low, high);

            w.beatThree = candidate;
        }

        w.beatTwo = passingBetween (w.beatOne, w.beatThree, chord, low, high);

        if (w.beatTwo == w.beatOne)
            w.beatTwo = juce::jlimit (low, high, w.beatOne + direction);

        const int reference = w.beatThree;
        const double side = drawUnit (p.seed, "walkApproachSide", absBar, 3, "side");
        w.approach = drawApproachType (p, absBar, 3);
        w.beatFour = approachPitchFor (w.approach, w.targetNext, reference, nextChord, low, high, side);

        // Never repeat: an approach that landed on beat 3 moves to the other side of the target.
        if (w.beatFour == w.beatThree)
        {
            const int down = intoRange (w.targetNext - 5, low, high);
            const int up = intoRange (w.targetNext + 7, low, high);
            w.beatFour = down != w.beatThree ? down : up;

            if (w.beatFour == w.beatThree)
                w.beatFour = intoRange (w.targetNext - 1, low, high);
        }

        // 2H-A07: one pitch per beat of this bar in its own meter. A four beat bar keeps the
        // curated two feel and enclosure; every other meter walks its own beats and ends on
        // the approach into the next target.
        if (barBeats == 4)
        {
            w.line = { w.beatOne, w.beatTwo, w.beatThree, w.beatFour };
        }
        else
        {
            w.line.assign (static_cast<std::size_t> (barBeats), w.beatOne);
            int previousPitch = w.beatOne;
            const int walkDirection = w.targetNext >= w.beatOne ? 1 : -1;

            for (int i = 1; i + 1 < barBeats; ++i)
            {
                const auto& at = p.ctx.chordAt (barStart + static_cast<double> (i));
                int picked = 0;
                int pickedDistance = std::numeric_limits<int>::max();

                for (const int interval : { at.third(), at.fifth(), at.seventh() })
                {
                    if (interval < 0)
                        continue;

                    const int candidate = closestPitch (pcOf (at.rootPc + interval),
                                                        previousPitch + walkDirection * 2, low, high);

                    if (candidate == previousPitch)
                        continue;

                    const int distance = std::abs (candidate - previousPitch);

                    if (distance < pickedDistance)
                    {
                        pickedDistance = distance;
                        picked = candidate;
                    }
                }

                if (picked == 0)
                    picked = intoRange (previousPitch + walkDirection, low, high);

                w.line[static_cast<std::size_t> (i)] = picked;
                previousPitch = picked;
            }

            if (barBeats > 1)
            {
                const int approachReference = w.line[static_cast<std::size_t> (barBeats - 2)];
                w.beatFour = approachPitchFor (w.approach, w.targetNext, approachReference, nextChord,
                                               low, high,
                                               drawUnit (p.seed, "walkApproachSide", absBar, 3, "side2"));
                w.line[static_cast<std::size_t> (barBeats - 1)] = w.beatFour;
            }
        }

        if (w.firstPitch != 0)
            w.firstPitch = 0;

        if (barBeats == 4 && w.approach == ApproachType::enclosure)
            w.firstPitch = enclosureFirstPitch (w.targetNext, reference, nextChord, low, high,
                                                drawUnit (p.seed, "walkEnclosure", absBar, 3, "enclosure"));

        if (w.twoFeel)
        {
            w.skipPickup = drawUnit (p.seed, "walkSkip", absBar, 0, "walkSkip")
                           < kBassPlanTuning.skipPickupChance * p.request.complexity;

            if (w.skipPickup)
            {
                const int skipDirection = w.targetNext >= w.beatThree ? -1 : 1;
                w.skipFirst = intoRange (w.targetNext + skipDirection * 3, low, high);
                w.skipSecond = intoRange (w.targetNext + skipDirection, low, high);
            }
        }
    }

    return plan;
}

void planWalkingTargets (Plan& p)
{
    const auto plan = planWalking (p);

    for (int b = 0; b < p.numBars; ++b)
    {
        const int contextBar = contextBarOf (p, b);
        if (contextBar >= 0 && static_cast<std::size_t> (contextBar) < p.ctx.decisions.layOutBass.size()
            && p.ctx.decisions.layOutBass[static_cast<std::size_t> (contextBar)])
            continue;

        const auto& w = plan[static_cast<std::size_t> (b)];
        BassApproachPlan entry;
        entry.changeBeat = alignedChangeBeatOf (p, barStartOf (p, b + 1));
        entry.targetPitch = w.targetNext;
        entry.approachPitch = w.beatFour;
        entry.firstPitch = w.firstPitch;
        entry.kind = approachTypeId (w.approach);
        p.approaches.push_back (entry);
    }
}

Note walkingNote (const Plan& p, double straight, int pitch, double beats, const char* articulation, int absBar)
{
    Note n;
    n.straight = straight;
    n.rawLength = beats;
    n.pitch = pitch;
    n.presetPitch = true;
    n.articulation = articulation;
    n.dead = std::string (articulation) == "ghost";
    n.absBar = absBar;
    n.approach = std::string (articulation) == "approach";
    n.passing = std::string (articulation) == "passing";
    (void) p;
    return n;
}

std::vector<Note> walkingNotes (const Plan& p)
{
    const auto plan = planWalking (p);
    std::vector<Note> notes;

    for (int b = 0; b < p.numBars; ++b)
    {
        const int contextBar = contextBarOf (p, b);
        if (contextBar >= 0 && static_cast<std::size_t> (contextBar) < p.ctx.decisions.layOutBass.size()
            && p.ctx.decisions.layOutBass[static_cast<std::size_t> (contextBar)])
            continue;

        const auto& w = plan[static_cast<std::size_t> (b)];
        const double barStart = barStartOf (p, b);
        const double barEnd = barStart + p.barLength;
        const int absBar = absBarOf (p, b);

        auto add = [&] (double beat, int pitch, double length, const char* articulation)
        {
            if (beat < -kEps || beat >= p.regionLength - kEps)
                return;

            notes.push_back (walkingNote (p, beat, pitch, length, articulation, absBar));
        };

        // 2H-A07: a bar that is not 4/4 walks its own beat count, clipping the last note cleanly at barEnd.
        const int lineBeats = static_cast<int> (w.line.size());
        const bool isFourFour = (lineBeats == 4 && std::abs (p.barLength - 4.0) <= 1.0e-3);

        if (! isFourFour && lineBeats > 0)
        {
            for (int i = 0; i < lineBeats; ++i)
            {
                const double noteBeat = barStart + static_cast<double> (i);
                const double noteLen = juce::jmin (1.0, juce::jmax (0.25, barEnd - noteBeat));
                const char* articulation = i == 0 ? "root"
                                              : (i == lineBeats - 1 ? "approach" : "passing");
                add (noteBeat, w.line[static_cast<std::size_t> (i)], noteLen, articulation);
            }

            continue;
        }

        if (w.twoFeel)
        {
            add (barStart, w.beatOne, 2.0, "root");
            add (barStart + 2.0, w.beatThree, 2.0, "passing");

            if (w.skipPickup)
            {
                add (barEnd - 2.0 / 3.0, w.skipFirst, 1.0 / 3.0, "passing");
                add (barEnd - 1.0 / 3.0, w.skipSecond, 1.0 / 3.0, "approach");
            }

            continue;
        }

        add (barStart, w.beatOne, 1.0, "root");
        add (barStart + 1.0, w.beatTwo, 1.0, "passing");
        add (barStart + 2.0, w.beatThree, 1.0, "passing");

        if (w.firstPitch != 0)
        {
            add (barStart + 3.0, w.firstPitch, 0.5, "approach");
            add (barStart + 3.5, w.beatFour, 0.5, "approach");
        }
        else
        {
            add (barStart + 3.0, w.beatFour, 1.0, "approach");
        }
    }

    return notes;
}


/** N4: the pitch a figure note takes in a bar whose chord span is at beat. The degree picks the pitch
    class in that chord (root, fifth, third or seventh; a missing third falls back to the fifth, a missing
    seventh to the root an octave up) and the stored offset from the anchor picks its octave. Other notes
    keep the offset and step to the nearest scale tone. */
int figurePitchAt (const Plan& p, const FigurePitch& figure, double beat)
{
    const int index = spanIndexAt (p.ctx.chords, beat);
    const ChordSpan& chord = p.ctx.chords[static_cast<std::size_t> (index)];
    const int low = p.request.lowestNote;
    const int high = p.request.highestNote;
    const int target = p.anchors[static_cast<std::size_t> (index)] + figure.semitones;

    int pc = -1;

    switch (figure.role)
    {
        case 'R':
            pc = chord.anchorPc();
            break;

        case '5':
            pc = pcOf (chord.rootPc + chord.fifth());
            break;

        case '3':
            pc = pcOf (chord.rootPc + (chord.third() >= 0 ? chord.third() : chord.fifth()));
            break;

        case '7':
            if (chord.seventh() >= 0)
                pc = pcOf (chord.rootPc + chord.seventh());
            break;

        default:
            break;
    }

    if (pc >= 0)
        return closestPitch (pc, target, low, high);

    int pitch = intoRange (target, low, high);

    if (! inScale (chord, pcOf (pitch)))
    {
        for (const int nudge : { -1, 1 })
            if (inScale (chord, pcOf (pitch + nudge)) && pitch + nudge >= low && pitch + nudge <= high)
            {
                pitch += nudge;
                break;
            }
    }

    return pitch;
}

/** N4: the figure's pitches. The stated bar records each figure note's degree and its offset from its
    anchor after resolvePitches. Repeated and varied bars re-fit the recorded notes to their own chords
    (figurePitchAt), so a later bar with the same chord plays the same notes in the same octaves. */
void applyFigurePitches (Plan& p, std::vector<Note>& notes)
{
    for (int b = 0; b < p.numBars; ++b)
    {
        if (p.bars[static_cast<std::size_t> (b)].figure != FigureUse::stated)
            continue;

        auto& memory = p.figures[p.bars[static_cast<std::size_t> (b)].figureKey];
        const int absBar = absBarOf (p, b);

        for (const auto& n : notes)
            if (! n.deleted && n.figure && n.absBar == absBar)
            {
                const int index = spanIndexAt (p.ctx.chords, n.straight);
                FigurePitch figure;
                figure.role = n.role;
                figure.semitones = n.pitch - p.anchors[static_cast<std::size_t> (index)];
                memory.pitchByStep[barStepOf (p, n.straight)] = figure;
            }
    }

    for (int b = 0; b < p.numBars; ++b)
    {
        const auto& bp = p.bars[static_cast<std::size_t> (b)];

        if (bp.figure != FigureUse::repeated && bp.figure != FigureUse::varied)
            continue;

        const auto found = p.figures.find (bp.figure == FigureUse::varied ? bp.anchorKey : bp.figureKey);

        if (found == p.figures.end())
            continue;

        const int absBar = absBarOf (p, b);

        for (auto& n : notes)
        {
            if (n.deleted || n.kickAdded || n.fill || n.push || n.presetPitch || n.absBar != absBar)
                continue;

            const auto figure = found->second.pitchByStep.find (barStepOf (p, n.straight));

            if (figure != found->second.pitchByStep.end())
                n.pitch = figurePitchAt (p, figure->second, n.straight);
        }
    }
}

/** N4: a pop or rock pre-chorus plays its pedal pitch (the dominant, see planBars) on every note of the
    section that is not a fill or a section push, so the bass holds the dominant through the pre-chorus. */
void applyPreChorusPedal (const Plan& p, std::vector<Note>& notes)
{
    for (auto& n : notes)
    {
        if (n.deleted || n.fill || n.push)
            continue;

        const int bar = barOfBeat (p, n.straight);

        if (bar < 0 || bar >= p.numBars || ! p.bars[static_cast<std::size_t> (bar)].pedal)
            continue;

        n.pitch = p.bars[static_cast<std::size_t> (bar)].pedalPitch;
    }
}

/** N4: the velocity tiers of a figure. The stated bar records the tier of each played step after the
    velocity pass. Repeated and varied bars keep each recorded step inside its tier: the note's own
    velocity moves only to the nearest edge of that tier. */
void applyFigureTiers (Plan& p, std::vector<Note>& notes)
{
    for (int b = 0; b < p.numBars; ++b)
    {
        if (p.bars[static_cast<std::size_t> (b)].figure != FigureUse::stated)
            continue;

        auto& memory = p.figures[p.bars[static_cast<std::size_t> (b)].figureKey];
        const int absBar = absBarOf (p, b);

        for (const auto& n : notes)
            if (! n.deleted && ! n.dead && ! n.fill && n.absBar == absBar)
                memory.tierByStep[barStepOf (p, n.straight)] = velocityTierOf (n.velocity);
    }

    for (int b = 0; b < p.numBars; ++b)
    {
        const auto& bp = p.bars[static_cast<std::size_t> (b)];

        if (bp.figure != FigureUse::repeated && bp.figure != FigureUse::varied)
            continue;

        const auto found = p.figures.find (bp.figure == FigureUse::varied ? bp.anchorKey : bp.figureKey);

        if (found == p.figures.end())
            continue;

        const int absBar = absBarOf (p, b);

        for (auto& n : notes)
        {
            if (n.deleted || n.dead || n.fill || n.absBar != absBar)
                continue;

            const auto tier = found->second.tierByStep.find (barStepOf (p, n.straight));

            if (tier != found->second.tierByStep.end())
                n.velocity = juce::jlimit (velocityTierLow (tier->second), velocityTierHigh (tier->second), n.velocity);
        }
    }
}

/** N4: an anchor bar whose chord symbol already sounded in an earlier anchor bar of its section replays that
    bar's notes: the same steps, pitches, lengths, timing and velocity. When the chord after the bar differs
    from the chord after the reference, only the last approach note is re-fit to the new target. Fill bars,
    and the notes they hold, keep their own code. A bar with no earlier same-chord anchor keeps its figure. */
void applyFigureReplay (const Plan& p, std::vector<Note>& notes)
{
    if (p.style->walking || p.phrase.size() < static_cast<std::size_t> (p.numBars))
        return;

    const int low = p.request.lowestNote;
    const int high = p.request.highestNote;

    // The same chord: the same root, bass and intervals (the symbol is only a label).
    auto sameChord = [] (const ChordSpan& a, const ChordSpan& b)
    {
        return a.rootPc == b.rootPc && a.anchorPc() == b.anchorPc() && a.intervals == b.intervals;
    };

    auto replayable = [&p] (int bar)
    {
        const auto& bp = p.bars[static_cast<std::size_t> (bar)];
        return bp.phraseRole == PhraseRole::anchor && ! bp.fillBar && bp.figure != FigureUse::none
               && p.phrase[static_cast<std::size_t> (bar)].sectionIndex >= 0;
    };

    for (int b = 0; b < p.numBars; ++b)
    {
        if (! replayable (b))
            continue;

        const auto& target = p.ctx.chordAt (barStartOf (p, b));
        const int section = p.phrase[static_cast<std::size_t> (b)].sectionIndex;
        int ref = -1;

        for (int r = b - 1; r >= 0 && ref < 0; --r)
            if (replayable (r) && p.phrase[static_cast<std::size_t> (r)].sectionIndex == section
                && sameChord (p.ctx.chordAt (barStartOf (p, r)), target))
                ref = r;

        if (ref < 0)
            continue;

        const double refStart = barStartOf (p, ref);
        const double refEnd = refStart + p.barLength;
        const double tgtStart = barStartOf (p, b);
        const double tgtEnd = tgtStart + p.barLength;
        const double shift = tgtStart - refStart;

        std::vector<Note> copies;

        for (const auto& n : notes)
            if (! n.deleted && ! n.fill && n.straight >= refStart - kEps && n.straight < refEnd - kEps)
                copies.push_back (n);

        if (copies.empty())
            continue;

        // A reference that holds a note over its bar line is not replayed: the tie belongs to the bar that
        // plays it, and its hold would run into the next bar's own notes.
        bool crossesLine = false;

        for (const auto& n : copies)
            if (n.straight + n.rawLength > refEnd + 0.05)
                crossesLine = true;

        if (crossesLine)
            continue;

        // The target bar's own velocity by step, read before its notes are replaced.
        std::map<int, int> ownVelocityByStep;
        std::map<int, double> ownPerformedByStep;

        for (const auto& n : notes)
            if (! n.deleted && ! n.fill && n.straight >= tgtStart - kEps && n.straight < tgtEnd - kEps)
            {
                ownVelocityByStep[barStepOf (p, n.straight)] = n.velocity;
                ownPerformedByStep[barStepOf (p, n.straight)] = n.performed;
            }

        for (auto& n : notes)
            if (! n.fill && n.straight >= tgtStart - kEps && n.straight < tgtEnd - kEps)
                n.deleted = true;

        // Velocity: the copy keeps the reference note's tier, and the value inside it comes from the target
        // bar's own note on the same step, so the phrase arc of the target bar still shapes the velocity.
        for (auto& n : copies)
        {
            const int tier = velocityTierOf (n.velocity);
            const auto own = ownVelocityByStep.find (barStepOf (p, n.straight));

            if (own != ownVelocityByStep.end())
                n.velocity = juce::jlimit (velocityTierLow (tier), velocityTierHigh (tier), own->second);

            // Timing is the target bar's own feel on each step (humanise, laid back); the steps, pitches,
            // lengths and velocity tiers are the reference's.
            const auto ownTime = ownPerformedByStep.find (barStepOf (p, n.straight));
            n.straight += shift;
            n.performed = ownTime != ownPerformedByStep.end() ? ownTime->second : n.performed + shift;
            if (n.locked || n.kickAdded)
                n.kickBeat += shift;
            n.absBar = absBarOf (p, b);
        }

        // The chord after the bar decides the approach. When it differs from the chord after the reference, the
        // last approach note takes the approach planned for the change after this bar, and no other note moves.
        const double nextTgt = tgtEnd;

        if (! sameChord (p.ctx.chordAt (nextTgt), p.ctx.chordAt (refEnd)))
        {
            Note* approach = nullptr;

            for (auto& n : copies)
                if (n.approach && (approach == nullptr || n.straight > approach->straight))
                    approach = &n;

            const BassApproachPlan* planned = nullptr;

            for (const auto& plan : p.approaches)
                if (std::abs (plan.changeBeat - nextTgt) < kEps)
                    planned = &plan;

            if (approach != nullptr && planned != nullptr && planned->kind != "none")
                approach->pitch = planned->approachPitch;
        }

        notes.insert (notes.end(), copies.begin(), copies.end());
    }

    notes.erase (std::remove_if (notes.begin(), notes.end(), [] (const Note& n) { return n.deleted; }),
                 notes.end());
    std::stable_sort (notes.begin(), notes.end(),
                      [] (const Note& a, const Note& b) { return a.straight < b.straight; });
}

/** N4: true when a time position falls on an odd 16th step (the e or a of a beat). */
bool isOddSixteenth (double beats)
{
    const long step = std::lround (beats * 4.0);
    return std::abs (beats * 4.0 - static_cast<double> (step)) < 0.01 && (step % 2) != 0;
}

/** R20 BA4: deterministic per-bar mutations of the curated cells. Each of the four kinds is
    drawn at 0.15 x Variation per bar. Anchors (beat 1 and kick-locked notes) never mutate.
    N4: a varied bar draws the kinds at variedMutationChance whatever Variation says, and changes
    between one and variedMaxSteps notes. */
void applyMutations (const Plan& p, std::vector<Note>& notes)
{
    const double baseChance = kBassPlanTuning.mutationChance * clampUnit (p.request.variation);

    if (p.style->walking)
        return;

    const int low = p.request.lowestNote;
    const int high = p.request.highestNote;

    auto isAnchor = [&p] (const Note& n, double barStart)
    {
        return n.locked || std::abs (n.straight - barStart) < 0.01;
    };

    auto occupied = [&notes] (double beat)
    {
        for (const auto& n : notes)
            if (! n.deleted && std::abs (n.straight - beat) < 0.05)
                return true;

        return false;
    };

    for (int b = 0; b < p.numBars; ++b)
    {
        const int absBar = absBarOf (p, b);
        const double barStart = barStartOf (p, b);
        const double barEnd = barStart + p.barLength;
        const bool varied = p.bars[static_cast<std::size_t> (b)].figure == FigureUse::varied;
        const double chance = varied ? kBassPlanTuning.variedMutationChance : baseChance;
        // N4: a repeated bar draws its mutations as its stated bar does, so it copies the stated bar's
        // notes. A varied bar draws its own changes.
        const int drawBar = varied ? absBar : figureDrawBar (p, b);

        if (chance <= 0.0)
            continue;

        int changed = 0;
        auto roomLeft = [&changed, varied]
        {
            return ! varied || changed < kBassPlanTuning.variedMaxSteps;
        };

        std::vector<Note*> candidates;

        for (auto& n : notes)
            if (! n.deleted && ! n.fill && ! n.dead && ! n.push && ! isAnchor (n, barStart)
                && n.straight >= barStart - kEps && n.straight < barEnd - kEps)
                candidates.push_back (&n);

        // N4: a varied bar only moves notes that sit on odd 16th steps (the e and a of a beat), so
        // the structural 8th and beat notes (the fifth on a dotted-quarter pulse, the downbeats)
        // keep their place while the figure changes.
        std::vector<Note*> movable;

        for (auto* n : candidates)
            if (! varied || isOddSixteenth (n->straight))
                movable.push_back (n);

        // 1. Displace a non-anchor note by a 16th.
        if (roomLeft() && ! movable.empty()
            && drawUnit (p.seed, "mutate", drawBar, 0, "displace") < chance)
        {
            Note* note = movable[static_cast<std::size_t> (
                drawUnit (p.seed, "mutatePick", drawBar, 0, "displacePick") * static_cast<double> (movable.size()))];
            const double side = drawUnit (p.seed, "mutateSide", drawBar, 0, "displaceSide") < 0.5 ? -0.25 : 0.25;
            const double moved = note->straight + side;

            if (moved > barStart + 0.26 && moved < barEnd - 0.26 && ! occupied (moved))
            {
                note->straight = moved;
                ++changed;
            }
        }

        // 2. Octave-swap a non-root note.
        std::vector<Note*> swappable;

        for (auto* n : candidates)
            if (pcOf (n->pitch) != p.ctx.chordAt (n->straight).anchorPc())
                swappable.push_back (n);

        if (roomLeft() && ! swappable.empty()
            && drawUnit (p.seed, "mutate", drawBar, 1, "octave") < chance)
        {
            Note* note = swappable[static_cast<std::size_t> (
                drawUnit (p.seed, "mutatePick", drawBar, 1, "octavePick") * static_cast<double> (swappable.size()))];
            const int up = note->pitch + 12;
            const int down = note->pitch - 12;
            const bool upFits = up <= high;
            const bool downFits = down >= low;

            if (upFits || downFits)
            {
                note->pitch = upFits ? up : down;
                ++changed;
            }
        }

        // 3. Tie over a bar line: the last note of the bar is held across the line when the
        // next bar starts on the same pitch class. The anchor is merged into the tie so the
        // monophony pass does not clip the held note at the line.
        // N4: a varied bar keeps its notes inside the bar, so it never ties over the bar line.
        if (! varied && roomLeft() && drawUnit (p.seed, "mutate", drawBar, 3, "tie") < chance)
        {
            Note* nextAnchor = nullptr;

            for (auto& n : notes)
                if (! n.deleted && std::abs (n.straight - barEnd) < 0.05)
                    nextAnchor = &n;

            Note* last = nullptr;

            for (auto* n : candidates)
                if (last == nullptr || n->straight > last->straight)
                    last = n;

            if (last != nullptr && nextAnchor != nullptr && nextAnchor != last
                && pcOf (last->pitch) == pcOf (nextAnchor->pitch))
            {
                // Hold the anchor's own pitch through the line for a full beat, and clear the
                // notes inside that hold, so the monophony pass cannot clip the tie at the
                // line and the anchor keeps sounding through the next beat.
                const double holdBeats = 1.0;
                last->pitch = nextAnchor->pitch;
                last->rawLength = juce::jmax (last->rawLength,
                                              (nextAnchor->straight + holdBeats) - last->straight);

                for (auto& n : notes)
                    if (&n != last && ! n.deleted && ! n.fill && ! n.push
                        && n.straight >= nextAnchor->straight - 0.01
                        && n.straight < nextAnchor->straight + holdBeats - 0.01)
                        n.deleted = true;

                ++changed;
            }
        }

        // 4. Insert a dead note into a gap of more than two 16ths.
        if (roomLeft() && drawUnit (p.seed, "mutate", drawBar, 2, "dead") < chance)
        {
            std::vector<double> onsets;

            for (const auto& n : notes)
                if (! n.deleted && ! n.dead && n.straight >= barStart - kEps && n.straight < barEnd - kEps)
                    onsets.push_back (n.straight);

            std::sort (onsets.begin(), onsets.end());
            onsets.push_back (barEnd);

            for (std::size_t i = 0; i + 1 < onsets.size(); ++i)
            {
                if (onsets[i + 1] - onsets[i] <= 0.5 + kEps)
                    continue;

                const double deadBeat = onsets[i] + 0.25;
                bool occupied = false;

                for (const auto& n : notes)
                    if (! n.deleted && std::abs (n.straight - deadBeat) < 0.01)
                        occupied = true;

                if (occupied)
                    continue;

                int pitch = p.anchors.empty() ? low : p.anchors.front();

                for (const auto& n : notes)
                    if (! n.deleted && std::abs (n.straight - onsets[i]) < 0.05)
                        pitch = n.pitch;

                Note dead;
                dead.straight = deadBeat;
                dead.rawLength = 0.25;
                dead.role = 'x';
                dead.dead = true;
                dead.absBar = absBar;
                dead.pitch = pitch;
                notes.push_back (dead);
                ++changed;
                break;
            }
        }

        // N4: a varied bar changes at least one step. When none of the kinds fired, the first
        // candidate is displaced by a 16th (a separate draw, so the other kinds keep their own).
        if (varied && changed == 0 && ! movable.empty())
        {
            Note* note = movable[static_cast<std::size_t> (
                drawUnit (p.seed, "varyFallback", absBar, 0, "varyFallback") * static_cast<double> (movable.size()))];
            const double side = drawUnit (p.seed, "varyFallback", absBar, 1, "varyFallbackSide") < 0.5 ? -0.25 : 0.25;
            const double moved = note->straight + side;

            if (moved > barStart + 0.26 && moved < barEnd - 0.26 && ! occupied (moved))
            {
                note->straight = moved;
                ++changed;
            }
        }

        // A varied bar with no odd 16th note to move still changes one non-root note's octave.
        if (varied && changed == 0)
        {
            for (auto* n : swappable)
            {
                const int up = n->pitch + 12;
                const int down = n->pitch - 12;

                if (up <= high || down >= low)
                {
                    n->pitch = up <= high ? up : down;
                    ++changed;
                    break;
                }
            }
        }
    }

    notes.erase (std::remove_if (notes.begin(), notes.end(),
                                 [] (const Note& n) { return n.deleted; }),
                 notes.end());

    std::stable_sort (notes.begin(), notes.end(),
                      [] (const Note& a, const Note& b) { return a.straight < b.straight; });
}

//==============================================================================
// Timing, velocity, articulation, legato and slides (sections 7, 10, 11)

void assignTiming (const Plan& p, std::vector<Note>& notes)
{
    const auto& r = p.request;

    // R20 BA1: a kick lock is not a fixed flam. The note keeps the kick's own played time and
    // the style's pocket, then adds a residual that is partly the kick's own residual (rho 0.5)
    // and partly its own, so bass and kick breathe together without being glued. The whole
    // residual fades to nothing at Humanize 0, where T6 asks the bass to sit on the kick.
    // The sqrt ramp is an UNVERIFIED tuning, like the sigmas themselves.
    constexpr double rho = 0.5;
    constexpr double residualLimitMs = 12.0;
    const double humanize = clampUnit (r.humanize);
    const double weight = std::sqrt (humanize);

    for (auto& n : notes)
    {
        if (n.locked)
        {
            // 2H-A06: the onset carries the kick's unswung residual already; use that instead
            // of the swung distance, so a swung kick is not moved a second time.
            const double kickResidualMs = n.kickResidualMs;
            const double ownMs = std::sqrt (1.0 - rho * rho) * sigmaBassMs (humanize)
                                 * drawNormal (p.seed, "kickTiming", n.absBar,
                                               barStepOf (p, n.straight), "kickTiming");
            const double residualMs = weight
                                      * juce::jlimit (-residualLimitMs, residualLimitMs,
                                                      rho * kickResidualMs + ownMs);
            n.performed = juce::jmax (0.0, n.kickBeat + players::msToBeats (p.style->pocketMs + residualMs, p.bpm));
            continue;
        }

        const int step = barStepOf (p, n.straight);
        const double residual = drawNormal (p.seed, "timing", n.absBar, step, "timing") * (1.0 + 3.0 * r.humanize);
        n.performed = p.ctx.performedBeat (n.straight, p.style->pocketMs + residual);

        // R20 section 10 neoSoul: the last eighth of the beat sits behind the grid.
        if (anyStyleIs (*p.style, { "neoSoul" }) && step % kStepsPerBeat == 2)
            n.performed += players::msToBeats (kNeoSoulLateMs, p.bpm);
    }
}

void assignVelocity (const Plan& p, std::vector<Note>& notes)
{
    const auto& r = p.request;
    const double spread = 0.45 + 0.55 * r.dynamics;
    const double deadBase = deadVelocityBaseFor (*p.style);
    const double deadSpread = deadVelocitySpreadFor (*p.style);
    int lastBar = -1;

    for (auto& n : notes)
    {
        const int bar = juce::jlimit (0, p.numBars - 1, barOfBeat (p, n.straight));
        const int step = barStepOf (p, n.straight);
        const bool firstOfBar = bar != lastBar;
        lastBar = bar;

        if (n.dead)
        {
            // R20 BA7: the dead note velocity comes from the style's own table.
            n.velocity = juce::jlimit (1, 127, static_cast<int> (std::floor (deadBase
                                + drawUnit (p.seed, "ghostVel", n.absBar, step, "ghostVel") * deadSpread)));
            continue;
        }

        double accent = 0.0;
        const int barSteps = p.barSteps;

        if (step == 0) accent += 10.0;
        else if (step == barSteps / 2) accent += 4.0;
        else if (step == barSteps / 4 || step == (3 * barSteps) / 4) accent += 1.0;

        if (step % 2 == 1) accent -= 9.0;
        else if (step % 4 == 2) accent -= 5.0;

        double velocity = 66.0 + 44.0 * p.bars[static_cast<std::size_t> (bar)].ix + accent * spread;

        if (n.locked) velocity += 3.0;
        if (n.approach) velocity -= 4.0;
        if (n.passing) velocity -= 3.0;
        if (n.pickup) velocity -= 6.0;
        if (bar % 4 == 3) velocity += 2.0;

        // R20 BA7: the phrase arc, v += 4 x sin(pi x positionInPhrase), over four bar phrases.
        const double positionInPhrase = (static_cast<double> (bar % 4)
                                         + static_cast<double> (step) / static_cast<double> (juce::jmax (1, barSteps))) / 4.0;
        velocity += kBassPlanTuning.phraseArcDepth
                    * std::sin (juce::MathConstants<double>::pi * positionInPhrase);

        velocity += std::round (drawNormal (p.seed, "velocity", n.absBar, step, "velocity") * (2.0 + 4.0 * r.humanize));

        const auto& accentMap = p.ctx.decisions.accentMap;
        if (! accentMap.empty())
        {
            const int ctxSixteenthsPerBar = juce::jmax (1, static_cast<int> (std::lround (p.ctx.beatsPerBar() * 4.0)));
            const int ctxBar = p.ctx.barOf (n.straight + 1.0e-6);
            const double inCtxBar = n.straight - p.ctx.barStart (ctxBar);
            const int ctxStep = juce::jlimit (0, ctxSixteenthsPerBar - 1,
                                              static_cast<int> (std::llround (inCtxBar * 4.0)));
            const int idx = ctxBar * ctxSixteenthsPerBar + ctxStep;
            if (idx >= 0 && static_cast<std::size_t> (idx) < accentMap.size())
            {
                switch (accentMap[static_cast<std::size_t> (idx)])
                {
                    case 1: velocity += 6.0; break;
                    case 2: velocity += 4.0; break;
                    case 3: velocity += 10.0; break;
                    default: break;
                }
            }
        }

        if (firstOfBar)
        {
            if (bar == 0 && p.ctx.previousRegionEndedWithFill)
                velocity += 10.0;

            if (p.ctx.isSectionStartBar (contextBarOf (p, bar)))
                velocity += 8.0;
        }

        n.velocity = juce::jlimit (1, 127, static_cast<int> (velocity));
    }
}

/** R20 I4: the line tracks the drummer's measured bar velocity. Each bar's accepted notes are
    shifted onto that level and clamped inside plus or minus 8, so the accents inside the bar
    survive while the bar as a whole breathes with the drummer. Dead notes keep the style's own
    ghost table. Empty values change nothing. */
void applyDrumBarVelocity (const Plan& p, std::vector<Note>& notes)
{
    for (int bar = 0; bar < p.numBars; ++bar)
    {
        const double drumLevel = p.ctx.drumLevelAt (bar);
        std::vector<Note*> inBar;
        double sum = 0.0;

        for (auto& n : notes)
            if (! n.dead && n.straight >= barStartOf (p, bar) - kEps
                && n.straight < barStartOf (p, bar + 1) - kEps)
            {
                inBar.push_back (&n);
                sum += static_cast<double> (n.velocity);
            }

        if (inBar.empty())
            continue;

        // N6: a bar with no drum level (no drummer, or the drums rest it) follows its section energy: the bar's
        // notes move by the energy offset, so the bar's own shape stays.
        if (drumLevel <= 0.0)
        {
            const int offset = static_cast<int> (std::lround (p.ctx.energyVelocityOffset (bar)));

            for (auto* n : inBar)
                n->velocity = juce::jlimit (1, 127, n->velocity + offset);

            continue;
        }

        const double target = juce::jlimit (1.0, 127.0, drumLevel);
        const double delta = target - sum / static_cast<double> (inBar.size());
        const double low = juce::jmax (1.0, target - 8.0);
        const double high = juce::jmin (127.0, target + 8.0);

        for (auto* n : inBar)
            n->velocity = juce::jlimit (1, 127,
                                        static_cast<int> (std::lround (juce::jlimit (low, high,
                                                                                     static_cast<double> (n->velocity) + delta))));
    }
}

void assignArticulations (std::vector<Note>& notes){
    for (auto& n : notes)
    {
        if (n.dead)
            n.articulation = "ghost";
        else if (n.fill)
            n.articulation = "fill";
        else if (n.approach)
            n.articulation = "approach";
        else if (n.passing)
            n.articulation = "passing";
    }
}

void assignLengths (const Plan& p, std::vector<Note>& notes)
{
    const double blend = clampUnit (0.5 * p.request.phrasing + 0.5 * p.style->legatoBias);
    const double scale = 0.42 + 0.56 * blend;
    const double walkScale = 0.55 + 0.43 * clampUnit (p.request.phrasing);
    const double ghostBeats = juce::jlimit (players::msToBeats (30.0, p.bpm), players::msToBeats (45.0, p.bpm), 0.08);

    for (auto& n : notes)
    {
        if (n.dead)
            n.length = ghostBeats;
        else if (anyStyleIs (*p.style, { "sequenced" }))
            n.length = n.rawLength * juce::jlimit (0.1, 0.95, p.request.gate);
        else if (n.presetPitch)
            n.length = n.rawLength * walkScale;
        else
            n.length = n.rawLength * scale;
    }
}

void assignLegato (const Plan& p, std::vector<Note>& notes)
{
    if (p.style->legatoBias < 0.6)
        return;

    for (std::size_t i = 1; i < notes.size(); ++i)
    {
        auto& prev = notes[i - 1];
        auto& n = notes[i];

        if (n.dead || prev.dead || n.presetPitch)
            continue;

        if (std::abs (prev.straight + prev.rawLength - n.straight) > 0.01)
            continue;

        const int interval = std::abs (n.pitch - prev.pitch);

        if (interval < 1 || interval > 2)
            continue;

        if (drawUnit (p.seed, "legato", n.absBar, barStepOf (p, n.straight), "legato") < p.request.phrasing * 0.5)
        {
            n.legato = true;
            n.articulation = "legato";
            n.velocity = juce::jlimit (1, 127, static_cast<int> (std::round (n.velocity * 0.72)));
        }
    }
}

/** K-02: a note may not ring across a group boundary, except a deliberate legato tie that
    overhangs by at most kGroupTieOverhangBeats (UNVERIFIED, a musical tie amount). */
constexpr double kGroupTieOverhangBeats = 0.25;

void clipNotesToGroupBoundaries (const Plan& p, std::vector<Note>& notes)
{
    if (! p.ctx.isOddMeter())
        return;

    for (auto& n : notes)
    {
        if (n.deleted || n.dead)
            continue;

        const double boundary = p.ctx.nextGroupStartAtOrAfter (n.straight + 1.0e-6);
        const double maxEnd = boundary + kGroupTieOverhangBeats;

        if (boundary > n.straight + 1.0e-9 && n.straight + n.length > maxEnd)
            n.length = juce::jmax (0.05, maxEnd - n.straight);
    }
}

void assignSlides (const Plan& p, std::vector<Note>& notes)
{
    const double slides = p.request.slides;

    for (std::size_t i = 1; i < notes.size(); ++i)
    {
        const auto& prev = notes[i - 1];
        auto& n = notes[i];

        if (n.dead || prev.dead || n.presetPitch)
            continue;

        // K-02: an odd meter approach keeps its approach articulation; a slide would hide
        // the planned pickup from inspect and from the player's own why text.
        if (p.ctx.isOddMeter() && n.approach)
            continue;

        const int interval = std::abs (n.pitch - prev.pitch);
        const int maxInterval = p.style->glides ? 12 : 2;

        if (interval < 1 || interval > maxInterval)
            continue;

        const int step = barStepOf (p, n.straight);
        bool slid = false;

        if (p.style->glides)
        {
            slid = drawUnit (p.seed, "glide", n.absBar, step, "glide") < 0.4 + 0.6 * slides;
        }
        else
        {
            slid = slides > 0.2
                   && p.ctx.chordChangesAt (n.straight, 0.01)
                   && drawUnit (p.seed, "slide", n.absBar, step, "slide") < slides;
        }

        if (! slid)
            continue;

        n.slid = true;
        // A slide-in transition owns the articulation; it is not a legato hold, so the
        // monophony pass may shorten the previous note by the usual 12 ms.
        n.legato = false;
        // Signed so the bend start sits on the side the line comes from: a descending slide
        // starts above the target and an ascending slide below it.
        n.slideSemitones = prev.pitch - n.pitch;
        n.articulation = "slideIn";
    }
}

//==============================================================================
// Monophony, boundaries and output

/** R20 BA9: the request's LFO shape id to the shared enum. Unknown ids fall back to sine. */
PlayerLfoShape lfoShapeFromId (const juce::String& id) noexcept
{
    if (id == "triangle") return PlayerLfoShape::triangle;
    if (id == "saw") return PlayerLfoShape::saw;
    if (id == "square") return PlayerLfoShape::square;
    if (id == "random") return PlayerLfoShape::random;
    return PlayerLfoShape::sine;
}

/** R20 BA9: the request's LFO sync id to the shared enum. Unknown ids fall back to beats. */
PlayerLfoSync lfoSyncFromId (const juce::String& id) noexcept
{
    if (id == "region") return PlayerLfoSync::region;
    if (id == "chord") return PlayerLfoSync::chord;
    if (id == "free") return PlayerLfoSync::free;
    if (id == "random") return PlayerLfoSync::random;
    return PlayerLfoSync::beats;
}

/** N1: the bass's own rests. No bass note starts in a bar the band lays the bass out in, so a pickup
    or a walk the planner placed there is dropped. A note that rings into the rest bar is cut at its
    start. */
void applyBassRests (const Plan& p, std::vector<PlayerEvent>& events)
{
    const auto& rests = p.ctx.decisions.layOutBass;

    for (int b = 0; b < p.numBars; ++b)
    {
        const int contextBar = contextBarOf (p, b);
        if (contextBar < 0 || static_cast<std::size_t> (contextBar) >= rests.size()
            || ! rests[static_cast<std::size_t> (contextBar)])
            continue;

        const double from = barStartOf (p, b);
        const double to = juce::jmin (from + p.barLength, p.regionLength);

        for (auto& event : events)
            if (event.isNote() && event.startBeats < from - kEps && event.startBeats + event.lengthBeats > from + kEps)
                event.lengthBeats = from - event.startBeats;

        events.erase (std::remove_if (events.begin(), events.end(),
                                      [from, to] (const PlayerEvent& event)
                                      {
                                          return event.isNote() && event.startBeats >= from - kEps
                                                 && event.startBeats < to - kEps;
                                      }),
                      events.end());
    }
}

/** N1: a breakdown with no keys or synth in the band. The bass holds the chord root of each bar as
    one whole-bar note, in the low register (MIDI 28 to 40 where the range allows), and whatever it
    played in that bar is dropped. A note that rings into the bar is cut at the bar line. */
void applyBreakdownRoots (const Plan& p, std::vector<PlayerEvent>& events)
{
    for (int b = 0; b < p.numBars; ++b)
    {
        const int contextBar = contextBarOf (p, b);
        const auto& holds = p.ctx.decisions.bassHoldRoot;

        if (contextBar < 0 || static_cast<std::size_t> (contextBar) >= holds.size()
            || ! holds[static_cast<std::size_t> (contextBar)])
            continue;

        const double from = barStartOf (p, b);
        const double to = juce::jmin (from + p.barLength, p.regionLength);

        for (auto& event : events)
            if (event.isNote() && event.startBeats + event.lengthBeats > from + kEps && event.startBeats < to - kEps)
            {
                if (event.startBeats < from - kEps)
                    event.lengthBeats = from - event.startBeats;
            }

        events.erase (std::remove_if (events.begin(), events.end(),
                                      [from, to] (const PlayerEvent& event)
                                      {
                                          return event.isNote() && event.startBeats >= from - kEps
                                                 && event.startBeats < to - kEps;
                                      }),
                      events.end());

        const auto chord = p.ctx.chordAt (from);
        const int high = juce::jmin (40, p.request.highestNote);
        const int low = juce::jmin (p.request.lowestNote, high);

        PlayerEvent root;
        root.kind = PlayerEvent::Kind::note;
        root.pitch = closestPitch (pcOf (chord.anchorPc()), 34, low, high);
        root.startBeats = from;
        root.lengthBeats = to - from;
        root.velocity = 96;
        root.articulation = "root";
        events.push_back (root);
    }

    std::stable_sort (events.begin(), events.end(),
                      [] (const PlayerEvent& a, const PlayerEvent& b) { return a.startBeats < b.startBeats; });
}

std::vector<PlayerEvent> finishEvents (const Plan& p, std::vector<Note> notes)
{
    const double regionEnd = p.regionLength;
    const double twelveMs = players::msToBeats (12.0, p.bpm);
    const double thirtyMs = players::msToBeats (30.0, p.bpm);
    const juce::String slideMode = BassGenerator::effectiveSlideMode (p.request);
    const bool bendSlides = slideMode == "pitchBend";
    const bool overlapSlides = slideMode == "overlap";
    const int slideRange = BassGenerator::slideRangeFor (p.request);

    notes.erase (std::remove_if (notes.begin(), notes.end(),
                                 [regionEnd] (const Note& n) { return n.deleted || n.performed >= regionEnd - kEps; }),
                 notes.end());

    std::stable_sort (notes.begin(), notes.end(),
                      [] (const Note& a, const Note& b) { return a.performed < b.performed; });

    std::vector<double> ends;
    ends.reserve (notes.size());

    for (const auto& n : notes)
        ends.push_back (juce::jmin (regionEnd, n.performed + n.length));

    // Monophony: a note ends 12 ms before the next one, except a legato pair which may overlap
    // by 12 ms, and except an overlap slide, which holds the previous note 30 to 60 ms into the
    // next one so a mono instrument's portamento glides (R20 BA6).
    for (std::size_t i = 0; i + 1 < notes.size(); ++i)
    {
        const auto& next = notes[i + 1];

        if (overlapSlides && next.slid)
        {
            const double overlapMs = 30.0 + 30.0 * drawUnit (p.seed, "overlap", next.absBar,
                                                             barStepOf (p, next.straight), "overlap");
            ends[i] = juce::jmax (ends[i],
                                  juce::jmin (regionEnd,
                                              next.performed + players::msToBeats (overlapMs, p.bpm)));
            continue;
        }

        const double limit = next.legato ? next.performed + twelveMs : next.performed - twelveMs;
        ends[i] = juce::jmax (notes[i].performed, juce::jmin (ends[i], limit));
    }

    // Snare space: notes sounding across a backbeat snare end 12 ms before it (R20 BA5: the
    // lock mode decides, so every style can ask for it and kickOnly can drop it).
    const bool snareSpace = p.request.lockMode == "snareSpace"
                            || (p.request.lockMode == "auto" && p.style->snareSpace);

    if (snareSpace && ! p.ctx.followRhythm.empty() && p.request.followStrength > 0.0)
    {
        for (const auto& onset : p.ctx.followRhythm)
        {
            if (onset.snare <= 0.6f)
                continue;

            const double inBar = std::fmod (onset.gridBeat, p.barLength);
            const int beatIndex = static_cast<int> (std::llround (inBar));

            if (std::abs (inBar - beatIndex) > 1.0e-3 || beatIndex % 2 != 1)
                continue;

            for (std::size_t i = 0; i < notes.size(); ++i)
                if (notes[i].performed < onset.beat - kEps && ends[i] > onset.beat + kEps)
                    ends[i] = juce::jmax (notes[i].performed, onset.beat - twelveMs);
        }
    }

    // Fill notes end at least 25 ms before the bar line.
    for (std::size_t i = 0; i < notes.size(); ++i)
    {
        if (! notes[i].fill)
            continue;

        const double barEnd = barStartOf (p, barOfBeat (p, notes[i].performed) + 1);
        ends[i] = juce::jmin (ends[i], barEnd - players::msToBeats (25.0, p.bpm));
    }

    // K-02: the final word on group boundaries. A note may overhang by the short tie
    // allowance, never more. This runs after every other shortening pass so no later rule
    // can stretch a note back across a group line.
    if (p.ctx.isOddMeter())
    {
        for (std::size_t i = 0; i < notes.size(); ++i)
        {
            const double boundary = p.ctx.nextGroupStartAtOrAfter (notes[i].performed + 1.0e-6);

            if (boundary > notes[i].performed + 1.0e-9)
                ends[i] = juce::jmin (ends[i], boundary + kGroupTieOverhangBeats);
        }
    }

    std::vector<Note> kept;
    std::vector<double> keptEnds;

    for (std::size_t i = 0; i < notes.size(); ++i)
    {
        if (ends[i] - notes[i].performed < thirtyMs)
            continue;

        kept.push_back (notes[i]);
        keptEnds.push_back (ends[i]);
    }

    std::vector<PlayerEvent> events;
    const int channel = p.request.channel;
    bool anySlide = false;

    for (const auto& n : kept)
        if (n.slid)
            anySlide = true;

    if (bendSlides)
    {
        if (anySlide)
        {
            // R20 BA6: RPN 0 declares the wheel range before the first eased slide. A region
            // with no slide leaves the instrument's range untouched.
            auto addRpn = [&] (int controller, int controllerValue)
            {
                PlayerEvent e;
                e.kind = PlayerEvent::Kind::controller;
                e.pitch = controller;
                e.value = controllerValue;
                e.startBeats = 0.0;
                e.channel = channel;
                e.articulation = "rpn";
                events.push_back (e);
            };

            addRpn (101, 0);       // RPN MSB 0
            addRpn (100, 0);       // RPN LSB 0: pitch bend range
            addRpn (6, slideRange); // data entry MSB: semitones
            addRpn (38, 0);        // data entry LSB: cents
            addRpn (101, 127);     // RPN null
            addRpn (100, 127);
        }

        PlayerEvent reset;
        reset.kind = PlayerEvent::Kind::pitchBend;
        reset.startBeats = 0.0;
        reset.value = 8192;
        reset.channel = channel;
        reset.articulation = "reset";
        events.push_back (reset);
    }

    for (std::size_t i = 0; i < kept.size(); ++i)
    {
        const auto& n = kept[i];
        const double start = n.performed;
        if (start >= regionEnd - 0.01)
            continue;
        const double end = juce::jmin (regionEnd, keptEnds[i]);
        if (end - start < 0.01)
            continue;

        PlayerEvent note;
        note.kind = PlayerEvent::Kind::note;
        note.pitch = n.pitch;
        note.startBeats = start;
        note.lengthBeats = end - start;
        note.velocity = n.velocity;
        note.channel = channel;
        note.articulation = juce::String (n.articulation.c_str());
        events.push_back (note);

        if (! n.slid || ! bendSlides)
            continue;

        const double maxBendBeat = juce::jmax (0.0, regionEnd - 0.005);
        const double nextStart = i + 1 < kept.size() ? kept[i + 1].performed : kInf;
        const double rampStart = juce::jmax (0.0, start - players::msToBeats (1.0, p.bpm));
        const double rampEnd = start + players::msToBeats (kSlideTimeMs, p.bpm);
        const double cut = juce::jmin (maxBendBeat, juce::jmin (rampEnd, nextStart - players::msToBeats (1.0, p.bpm)));
        if (cut <= rampStart + 1.0e-5)
            continue;
        // The wheel range was declared with RPN 0 above: synth styles bend a full octave,
        // everything else the usual two semitones, or the recipe's own slideRange. The slide
        // starts at the signed interval and clamps to the nearest reachable bend when the
        // interval is wider than the range.
        const double semitonesPerUnit = 8192.0 / static_cast<double> (slideRange);
        const int bend = juce::jlimit (0, 16383,
                                       8192 + static_cast<int> (std::lround (semitonesPerUnit
                                                                             * n.slideSemitones)));

        PlayerEvent first;
        first.kind = PlayerEvent::Kind::pitchBend;
        first.startBeats = rampStart;
        first.value = bend;
        first.channel = channel;
        first.articulation = "slideIn";
        events.push_back (first);

        for (int k = 1; k <= 7; ++k)
        {
            const double at = rampStart + (rampEnd - rampStart) * k / 8.0;

            if (at >= cut - kEps)
                break;

            // Eased, not a straight line: the first eighth of the ramp already covers about a
            // quarter of the way back to centre, so the glide settles into the note.
            const double u = k / 8.0;
            const double eased = 1.0 - (1.0 - u) * (1.0 - u);

            PlayerEvent step;
            step.kind = PlayerEvent::Kind::pitchBend;
            step.startBeats = at;
            step.value = bend + static_cast<int> (std::lround ((8192 - bend) * eased));
            step.channel = channel;
            step.articulation = "slideIn";
            events.push_back (step);
        }

        PlayerEvent centre;
        centre.kind = PlayerEvent::Kind::pitchBend;
        centre.startBeats = cut;
        centre.value = 8192;
        centre.channel = channel;
        centre.articulation = "slideEnd";
        events.push_back (centre);

        PlayerEvent atEnd = centre;
        atEnd.startBeats = juce::jmin (maxBendBeat, end);
        events.push_back (atEnd);
    }

    if (p.request.emitKeyswitches)
    {
        juce::String previous;

        for (std::size_t i = 0; i < kept.size(); ++i)
        {
            const juce::String articulation (kept[i].articulation.c_str());

            if (articulation == previous)
                continue;

            previous = articulation;

            int pitch = 12;

            if (articulation == "legato") pitch = 15;
            else if (articulation == "ghost") pitch = 16;
            else if (articulation == "slideIn") pitch = 17;

            PlayerEvent key;
            key.kind = PlayerEvent::Kind::keyswitch;
            key.pitch = pitch;
            key.startBeats = juce::jmax (0.0, kept[i].performed - players::msToBeats (5.0, p.bpm));
            key.lengthBeats = players::msToBeats (5.0, p.bpm);
            key.velocity = 100;
            key.channel = channel;
            key.articulation = "keyswitch";
            events.push_back (key);
        }
    }

    // R20 BA9 pump: the CC11 ducking envelope e(phi) = 1 - A (1 - phi)^s, written at 1/32
    // over the beat phase phi. One point every 32nd note, no thinning, so the curve is exact.
    if (anyStyleIs (*p.style, { "pump" }))
    {
        constexpr double kCcStepBeats = 0.125;

        for (int step = 0; static_cast<double> (step) * kCcStepBeats < regionEnd - kEps; ++step)
        {
            const double beat = static_cast<double> (step) * kCcStepBeats;
            const double phi = beat - std::floor (beat + 1.0e-9);
            const double envelope = BassGenerator::pumpEnvelope (phi, p.request.pumpAmount,
                                                                 p.request.pumpShape);

            PlayerEvent cc;
            cc.kind = PlayerEvent::Kind::controller;
            cc.pitch = 11;
            cc.value = juce::jlimit (0, 127, static_cast<int> (std::lround (127.0 * envelope)));
            cc.startBeats = beat;
            cc.lengthBeats = kCcStepBeats;
            cc.channel = channel;
            cc.articulation = "pump";
            events.push_back (cc);
        }
    }

    // R20 BA9: optional CC74 LFO through the shared PlayerLfo, pure and coordinate keyed.
    if (p.request.lfoEnabled)
    {
        PlayerLfoSpec spec;
        spec.shape = lfoShapeFromId (p.request.lfoShape);
        spec.sync = lfoSyncFromId (p.request.lfoSync);
        spec.controller = p.request.lfoController;
        spec.channel = channel;
        spec.centre = p.request.lfoCentre;
        spec.depth = p.request.lfoDepth;
        spec.rate = p.request.lfoRate;
        spec.seed = p.seed;

        const auto lfo = playerLfoEvents (p.ctx, spec, 0.0, p.regionLength);
        events.insert (events.end(), lfo.begin(), lfo.end());
    }

    // RPN controllers go before everything at their beat, so the range is in force before the
    // reset bend and the first note. The rest keep the old order.
    auto rank = [] (const PlayerEvent& event)
    {
        if (event.kind == PlayerEvent::Kind::controller)
            return event.articulation == "rpn" ? 0 : 4;

        switch (event.kind)
        {
            case PlayerEvent::Kind::pitchBend: return 1;
            case PlayerEvent::Kind::keyswitch: return 2;
            case PlayerEvent::Kind::note:      return 3;
            case PlayerEvent::Kind::controller: return 4;
        }

        return 5;
    };

    std::stable_sort (events.begin(), events.end(),
                      [&rank] (const PlayerEvent& a, const PlayerEvent& b)
                      {
                          if (a.startBeats != b.startBeats)
                              return a.startBeats < b.startBeats;

                          const int rankA = rank (a);
                          const int rankB = rank (b);

                          if (rankA != rankB)
                              return rankA < rankB;

                          if (rankA == 0)
                              return false;   // RPNs keep the order they were written in

                          return a.pitch < b.pitch;
                      });

    return events;
}

} // namespace

//==============================================================================
// Public interface

juce::StringArray BassGenerator::styleIds (bool includeHidden)
{
    juce::StringArray ids;

    for (const auto& spec : styleTable())
        if (includeHidden || ! spec.hidden)
            ids.add (spec.id);

    return ids;
}

juce::String BassGenerator::styleDisplayName (const juce::String& styleId)
{
    if (! isKnownStyle (styleId))
        if (const auto* card = ExemplaLibrary::shared().findStyle ("Bass", styleId))
            return card->style;

    return juce::String (styleFor (styleId).name);
}

juce::String BassGenerator::styleDescription (const juce::String& styleId)
{
    if (! isKnownStyle (styleId))
        if (const auto* card = ExemplaLibrary::shared().findStyle ("Bass", styleId))
            return card->skeleton.isNotEmpty() ? card->skeleton : card->genre + " " + card->style;

    return juce::String (styleFor (styleId).description);
}

int BassGenerator::gmProgramForStyle (const juce::String& styleId)
{
    return styleFor (styleId).gm;
}

int BassGenerator::grooveCellCount (const juce::String& styleId, int tier)
{
    const auto& style = styleFor (styleId);
    const auto& list = tier <= 0 ? style.tier0 : (tier == 1 ? style.tier1 : style.tier2);
    return static_cast<int> (list.size());
}

double BassGenerator::pumpEnvelope (double phi, double amount, double shape) noexcept
{
    const double phase = juce::jlimit (0.0, 1.0, phi);
    const double depth = juce::jlimit (0.0, 1.0, amount);
    const double curve = juce::jlimit (0.25, 8.0, shape);
    return juce::jlimit (0.0, 1.0, 1.0 - depth * std::pow (1.0 - phase, curve));
}

BassRequest BassGenerator::normalised (const BassRequest& request)
{
    BassRequest r = request;

    if (! isKnownStyle (r.style) && ! ExemplaLibrary::shared().hasStyle ("Bass", r.style))
        r.style = "rockFinger";

    r.bars = juce::jlimit (1, kMaxPlayerBars, r.bars);
    r.complexity = clampUnit (r.complexity);
    r.intensity = clampUnit (r.intensity);
    r.dynamics = clampUnit (r.dynamics);
    r.melody = clampUnit (r.melody);
    r.octaves = clampUnit (r.octaves);
    r.phrasing = clampUnit (r.phrasing);
    r.slides = clampUnit (r.slides);
    r.ghostsAndMutes = clampUnit (r.ghostsAndMutes);
    r.fills = clampUnit (r.fills);
    r.fillComplexity = clampUnit (r.fillComplexity);
    r.followStrength = clampUnit (r.followStrength);
    r.variation = clampUnit (r.variation);
    r.swing = clampUnit (r.swing);
    r.gate = juce::jlimit (0.1, 0.95, r.gate);
    r.repeats = clampUnit (r.repeats);
    r.triplets = clampUnit (r.triplets);
    r.pumpAmount = clampUnit (r.pumpAmount);
    r.pumpShape = juce::jlimit (0.25, 8.0, r.pumpShape);
    r.lfoController = juce::jlimit (0, 127, r.lfoController);
    r.lfoCentre = juce::jlimit (0, 127, r.lfoCentre);
    r.lfoDepth = juce::jlimit (0, 127, r.lfoDepth);
    r.lfoRate = juce::jlimit (0.0, 64.0, r.lfoRate);
    r.humanize = clampUnit (r.humanize);
    r.feel = juce::jlimit (-1.0, 1.0, r.feel);
    r.lowestNote = juce::jlimit (23, 36, r.lowestNote);
    r.highestNote = juce::jmax (juce::jlimit (43, 64, r.highestNote), r.lowestNote + 12);
    r.channel = juce::jlimit (1, 16, r.channel);

    if (r.slideMode != "pitchBend" && r.slideMode != "studioBass" && r.slideMode != "overlap")
        r.slideMode = "pitchBend";

    r.slideRange = juce::jlimit (0, 24, r.slideRange);

    if (r.lockMode != "auto" && r.lockMode != "kickOnly"
        && r.lockMode != "snareSpace" && r.lockMode != "off")
        r.lockMode = "auto";

    // R20 BA9: the synth recipe keys. Unknown shape or sync ids fall back to the PlayerLfo defaults.
    if (r.lfoShape != "sine" && r.lfoShape != "triangle" && r.lfoShape != "saw"
        && r.lfoShape != "square" && r.lfoShape != "random")
        r.lfoShape = "sine";

    if (r.lfoSync != "region" && r.lfoSync != "chord" && r.lfoSync != "beats"
        && r.lfoSync != "free" && r.lfoSync != "random")
        r.lfoSync = "beats";

    return r;
}

juce::String BassGenerator::effectiveSlideMode (const BassRequest& request)
{
    const auto r = normalised (request);

    // R20 BA6: a studio bass patch can only use its slide keyswitch when the recipe says the
    // patch has one (emitKeyswitches). Otherwise the wheel does the slide.
    if (r.slideMode == "studioBass" && ! r.emitKeyswitches)
        return "pitchBend";

    return r.slideMode;
}

int BassGenerator::slideRangeFor (const BassRequest& request)
{
    const auto r = normalised (request);

    if (r.slideRange > 0)
        return juce::jlimit (1, 24, r.slideRange);

    // R20 BA6: the gliding synth styles declare an octave, everything else the usual wheel.
    return styleFor (r.style).glides ? 12 : 2;
}

BassRequest BassGenerator::defaultsForStyle (const juce::String& styleId)
{
    BassRequest r;
    const bool valid = isKnownStyle (styleId) || ExemplaLibrary::shared().hasStyle ("Bass", styleId);
    r.style = valid ? styleId : juce::String ("rockFinger");

    if (r.style == "funkSlap")
    {
        r.ghostsAndMutes = 0.55;
        r.octaves = 0.5;
        r.phrasing = 0.35;
    }
    else if (r.style == "indiePick")
    {
        r.phrasing = 0.4;
    }
    else if (r.style == "synth808")
    {
        r.phrasing = 0.95;
        r.slides = 0.5;
        r.octaves = 0.4;
        r.ghostsAndMutes = 0.0;
        r.repeats = 0.5;
        r.triplets = 0.4;
    }
    else if (r.style == "pump")
    {
        r.phrasing = 0.35;
        r.ghostsAndMutes = 0.1;
        r.pumpAmount = 0.6;
        r.pumpShape = 2.0;
    }
    else if (r.style == "sequenced")
    {
        r.melody = 0.7;
        r.octaves = 0.6;
        r.phrasing = 0.3;
        r.ghostsAndMutes = 0.0;
        r.gate = 0.5;
    }
    else if (r.style == "neoSoul")
    {
        r.melody = 0.75;
        r.phrasing = 0.6;
        r.slides = 0.2;
    }
    else if (r.style == "gospel")
    {
        r.melody = 0.8;
        r.phrasing = 0.55;
    }
    else if (r.style == "afrobeat")
    {
        r.melody = 0.55;
        r.octaves = 0.4;
        r.phrasing = 0.35;
        r.slides = 0.15;
    }
    else if (r.style == "jazzTwoFeel")
    {
        r.melody = 0.85;
        r.phrasing = 0.8;
        r.ghostsAndMutes = 0.25;
        r.complexity = 0.35;
    }
    else if (r.style == "balladSustain")
    {
        r.phrasing = 0.95;
        r.complexity = 0.3;
        r.ghostsAndMutes = 0.05;
    }
    else if (r.style == "uprightJazz")
    {
        r.melody = 0.85;
        r.phrasing = 0.8;
        r.ghostsAndMutes = 0.25;
    }
    else if (r.style == "discoOctave")
    {
        r.octaves = 0.9;
        r.phrasing = 0.4;
    }
    else if (r.style == "reggaeOneDrop")
    {
        r.melody = 0.7;
        r.phrasing = 0.6;
    }
    else if (r.style == "latinTumbao")
    {
        r.melody = 0.6;
    }
    else if (r.style == "motownSoul")
    {
        r.melody = 0.8;
        r.slides = 0.35;
    }
    else if (r.style == "countryTwoBeat")
    {
        r.melody = 0.45;
        r.slides = 0.1;
    }

    return r;
}

namespace {

bool readNumber (const juce::var& object, const char* key, double& out)
{
    const auto value = object.getProperty (juce::Identifier (key), juce::var());

    if (value.isInt() || value.isInt64() || value.isDouble() || value.isBool())
    {
        out = static_cast<double> (value);
        return true;
    }

    // A project XML round trip stores properties as text; read them back as numbers.
    if (value.isString() && value.toString().isNotEmpty()
        && value.toString().containsOnly ("0123456789.-+eE"))
    {
        out = value.toString().getDoubleValue();
        return true;
    }

    return false;
}

bool readBool (const juce::var& object, const char* key, bool fallback)
{
    const auto value = object.getProperty (juce::Identifier (key), juce::var());

    if (value.isBool() || value.isInt() || value.isInt64() || value.isDouble())
        return static_cast<bool> (value);

    // 2H-A06: an empty or unknown string keeps the fallback instead of reading as false.
    if (value.isString())
    {
        const auto text = value.toString().trim();

        if (text == "1" || text.equalsIgnoreCase ("true") || text.equalsIgnoreCase ("yes"))
            return true;

        if (text == "0" || text.equalsIgnoreCase ("false") || text.equalsIgnoreCase ("no"))
            return false;
    }

    return fallback;
}

} // namespace

juce::var BassGenerator::requestToVar (const BassRequest& request)
{
    auto* o = new juce::DynamicObject();
    o->setProperty ("style", request.style);
    o->setProperty ("bars", request.bars);
    o->setProperty ("complexity", request.complexity);
    o->setProperty ("intensity", request.intensity);
    o->setProperty ("dynamics", request.dynamics);
    o->setProperty ("melody", request.melody);
    o->setProperty ("octaves", request.octaves);
    o->setProperty ("phrasing", request.phrasing);
    o->setProperty ("lowestNote", request.lowestNote);
    o->setProperty ("highestNote", request.highestNote);
    o->setProperty ("slides", request.slides);
    // The recipe keeps its documented default of 2 (the generic wheel); the request stores 0
    // for "follow the style" and 1 or 3 to 24 when the recipe overrides it.
    o->setProperty ("slideMode", request.slideMode);
    o->setProperty ("slideRange", request.slideRange > 0 ? request.slideRange : 2);
    o->setProperty ("ghostsAndMutes", request.ghostsAndMutes);
    o->setProperty ("fills", request.fills);
    o->setProperty ("fillComplexity", request.fillComplexity);
    o->setProperty ("followChords", request.followChords);
    o->setProperty ("followStrength", request.followStrength);
    o->setProperty ("lockMode", request.lockMode);
    o->setProperty ("variation", request.variation);
    o->setProperty ("pickupHits", request.pickupHits);
    o->setProperty ("swing", request.swing);
    o->setProperty ("feel", request.feel);
    o->setProperty ("humanize", request.humanize);
    o->setProperty ("gate", request.gate);
    o->setProperty ("repeats", request.repeats);
    o->setProperty ("triplets", request.triplets);
    o->setProperty ("pumpAmount", request.pumpAmount);
    o->setProperty ("pumpShape", request.pumpShape);
    o->setProperty ("lfoEnabled", request.lfoEnabled);
    o->setProperty ("lfoShape", request.lfoShape);
    o->setProperty ("lfoSync", request.lfoSync);
    o->setProperty ("lfoController", request.lfoController);
    o->setProperty ("lfoCentre", request.lfoCentre);
    o->setProperty ("lfoDepth", request.lfoDepth);
    o->setProperty ("lfoRate", request.lfoRate);
    o->setProperty ("seed", static_cast<juce::int64> (request.seed));
    o->setProperty ("emitKeyswitches", request.emitKeyswitches);
    o->setProperty ("channel", request.channel);
    return juce::var (o);
}

BassRequest BassGenerator::requestFromVar (const juce::var& value)
{
    BassRequest r;

    if (! value.isObject())
        return normalised (r);

    const auto style = value.getProperty (juce::Identifier ("style"), juce::var());

    if (style.isString())
        r.style = style.toString();

    double x = 0.0;

    if (readNumber (value, "bars", x)) r.bars = static_cast<int> (std::lround (x));
    if (readNumber (value, "complexity", x)) r.complexity = x;
    if (readNumber (value, "intensity", x)) r.intensity = x;
    if (readNumber (value, "dynamics", x)) r.dynamics = x;
    if (readNumber (value, "melody", x)) r.melody = x;
    if (readNumber (value, "octaves", x)) r.octaves = x;
    if (readNumber (value, "phrasing", x)) r.phrasing = x;
    if (readNumber (value, "lowestNote", x)) r.lowestNote = static_cast<int> (std::lround (x));
    if (readNumber (value, "highestNote", x)) r.highestNote = static_cast<int> (std::lround (x));
    if (readNumber (value, "slides", x)) r.slides = x;
    if (readNumber (value, "ghostsAndMutes", x)) r.ghostsAndMutes = x;
    if (readNumber (value, "fills", x)) r.fills = x;
    if (readNumber (value, "fillComplexity", x)) r.fillComplexity = x;
    if (readNumber (value, "followStrength", x)) r.followStrength = x;
    if (readNumber (value, "variation", x)) r.variation = x;
    if (readNumber (value, "swing", x)) r.swing = x;
    if (readNumber (value, "feel", x)) r.feel = x;
    if (readNumber (value, "humanize", x)) r.humanize = x;
    if (readNumber (value, "seed", x)) r.seed = static_cast<juce::uint32> (static_cast<juce::int64> (x));
    if (readNumber (value, "channel", x)) r.channel = static_cast<int> (std::lround (x));
    if (readNumber (value, "gate", x)) r.gate = x;
    if (readNumber (value, "repeats", x)) r.repeats = x;
    if (readNumber (value, "triplets", x)) r.triplets = x;
    if (readNumber (value, "pumpAmount", x)) r.pumpAmount = x;
    else if (readNumber (value, "pump.amount", x) && x > 0.0) r.pumpAmount = x;
    if (readNumber (value, "pumpShape", x)) r.pumpShape = x;
    else if (readNumber (value, "pump.shape", x)) r.pumpShape = x;
    if (readNumber (value, "lfoController", x)) r.lfoController = static_cast<int> (std::lround (x));
    else if (readNumber (value, "lfo.cc", x)) r.lfoController = static_cast<int> (std::lround (x));
    if (readNumber (value, "lfoCentre", x)) r.lfoCentre = static_cast<int> (std::lround (x));
    if (readNumber (value, "lfoDepth", x)) r.lfoDepth = static_cast<int> (std::lround (x));
    else if (readNumber (value, "lfo.depth", x) && x > 0.0) {
        r.lfoDepth = static_cast<int> (std::lround (juce::jlimit (0.0, 1.0, x) * 63.0));
        r.lfoEnabled = true;
    }
    if (readNumber (value, "lfoRate", x)) r.lfoRate = x;
    else if (readNumber (value, "lfo.rate", x)) r.lfoRate = x;

    if (readNumber (value, "slideRange", x))
    {
        // 2 is the shipped default for every recipe and means the generic wheel, so it also
        // asks the style for its own range (12 on the gliding synth styles).
        const int range = static_cast<int> (std::lround (x));
        r.slideRange = range == 2 ? 0 : range;
    }

    const auto slideMode = value.getProperty (juce::Identifier ("slideMode"), juce::var());

    if (slideMode.isString())
        r.slideMode = slideMode.toString();

    const auto lockMode = value.getProperty (juce::Identifier ("lockMode"), juce::var());

    if (lockMode.isString())
        r.lockMode = lockMode.toString();

    const auto lfoShape = value.getProperty (juce::Identifier ("lfoShape"),
                                            value.getProperty (juce::Identifier ("lfo.shape"), juce::var()));

    if (lfoShape.isString())
        r.lfoShape = lfoShape.toString();

    const auto lfoSync = value.getProperty (juce::Identifier ("lfoSync"),
                                           value.getProperty (juce::Identifier ("lfo.sync"), juce::var()));

    if (lfoSync.isString())
        r.lfoSync = lfoSync.toString();

    r.followChords = readBool (value, "followChords", r.followChords);
    r.emitKeyswitches = readBool (value, "emitKeyswitches", r.emitKeyswitches);
    r.pickupHits = readBool (value, "pickupHits", r.pickupHits);
    r.lfoEnabled = readBool (value, "lfoEnabled", r.lfoEnabled);

    return normalised (r);
}

std::vector<PlayerEvent> BassGenerator::generate (const BassRequest& requestIn, const BandContext& contextIn,
                                                 juce::var* figuresOut)
{
    Plan p;
    p.request = normalised (requestIn);
    p.ctx = contextIn;
    p.ctx.normalise();

    if (! isKnownStyle (p.request.style))
    {
        if (const auto* card = ExemplaLibrary::shared().findStyle (
                "Bass", p.request.style, contextIn.pocket.beatsPerBar, contextIn.meterDenominator()))
            return renderExemplaBass (*card, p.request, contextIn);
    }

    // R20 B5: the bass follows the swing the band publishes. The recipe's own swing applies
    // only when the context carries none; a region's swing lock is resolved by the builder,
    // which always puts that region's swing into the context, so the lock is never overridden.
    if (p.ctx.pocket.swing <= 0.0 && p.request.swing > 0.0)
        p.ctx.pocket.swing = clampUnit (p.request.swing);

    if (! p.request.followChords)
        p.ctx.chords = { p.ctx.tonicChord (0.0, p.ctx.regionLengthBeats) };

    p.ctx.normalise();

    // The chord after the region joins the spans, so turnarounds, approaches and walks lead
    // into what really comes next. No note is placed in it: every pass stops at the region end.
    if (p.request.followChords && p.ctx.hasNextChord)
        p.ctx.chords.push_back (p.ctx.nextChord);

    // W0-7: an N.C. span gets the chord tones of its neighbour so the planning below runs on a
    // real voicing. No note is kept inside it (see BandContext::dropRestNotes).
    p.ctx.fillNoChordSpans();

    p.regionLength = p.ctx.regionLengthBeats;

    if (p.regionLength <= kEps)
        return {};

    p.bpm = juce::jmax (20.0, p.ctx.pocket.bpm);
    p.beatsPerBar = juce::jmax (1, p.ctx.pocket.beatsPerBar);
    p.barLength = barLengthOf (p.ctx);
    p.barSteps = juce::jmax (1, static_cast<int> (std::llround (p.barLength * kStepsPerBeat)));
    p.stepsPerBar = p.barSteps;
    p.totalSteps = juce::jmax (1, static_cast<int> (std::ceil (p.regionLength * kStepsPerBeat - 1.0e-6)));
    p.numBars = juce::jmax (1, static_cast<int> (std::ceil (p.regionLength / p.barLength - 1.0e-6)));
    p.compoundMeter = isCompoundMeterOf (p.ctx);
    p.meterSkeleton = ! p.compoundMeter && p.barSteps > 16;
    p.seed = p.request.seed;
    p.style = &styleFor (p.request.style);

    p.anchors = computeAnchors (p.ctx.chords, p.request.lowestNote, p.request.highestNote);
    p.phrase = p.ctx.phrasePlan();
    planBars (p);
    planFigureUses (p);
    planTargets (p);
    buildGrid (p);

    std::vector<Note> notes = p.style->walking ? walkingNotes (p) : notesFromGrid (p);

    if (p.request.lockMode != "off")
        applyBandLock (p, notes);

    addTripletRepeats (p, notes);

    std::stable_sort (notes.begin(), notes.end(), [] (const Note& a, const Note& b) { return a.straight < b.straight; });

    resolvePitches (p, notes);
    applyFigurePitches (p, notes);
    applyGospelWalkUps (p, notes);
    applySectionPushes (p, notes);

    if (! p.style->walking)
        applyTargets (p, notes);

    applyPreChorusPedal (p, notes);
    applyMutations (p, notes);
    assignTiming (p, notes);
    assignVelocity (p, notes);
    applyDrumBarVelocity (p, notes);
    applyFigureTiers (p, notes);
    applyFigureReplay (p, notes);
    assignArticulations (notes);
    assignLengths (p, notes);
    assignLegato (p, notes);
    clipNotesToGroupBoundaries (p, notes);
    assignSlides (p, notes);

    auto events = finishEvents (p, notes);
    applyBassRests (p, events);
    applyBreakdownRoots (p, events);
    p.ctx.dropRestNotes (events); // W0-7: the band rests in N.C. spans

    if (figuresOut != nullptr)
        *figuresOut = figuresVarOf (p);

    return events;
}

std::vector<BassApproachPlan> BassGenerator::planApproaches (const BassRequest& requestIn,
                                                            const BandContext& contextIn)
{
    Plan p;
    p.request = normalised (requestIn);
    p.ctx = contextIn;
    p.ctx.normalise();

    if (! p.request.followChords)
        p.ctx.chords = { p.ctx.tonicChord (0.0, p.ctx.regionLengthBeats) };

    p.ctx.normalise();

    if (p.request.followChords && p.ctx.hasNextChord)
        p.ctx.chords.push_back (p.ctx.nextChord);

    // W0-7: an N.C. span gets the chord tones of its neighbour so the planning below runs on a
    // real voicing. No note is kept inside it (see BandContext::dropRestNotes).
    p.ctx.fillNoChordSpans();

    p.regionLength = p.ctx.regionLengthBeats;

    if (p.regionLength <= kEps)
        return {};

    p.bpm = juce::jmax (20.0, p.ctx.pocket.bpm);
    p.beatsPerBar = juce::jmax (1, p.ctx.pocket.beatsPerBar);
    p.barLength = barLengthOf (p.ctx);
    p.barSteps = juce::jmax (1, static_cast<int> (std::llround (p.barLength * kStepsPerBeat)));
    p.stepsPerBar = p.barSteps;
    p.totalSteps = juce::jmax (1, static_cast<int> (std::ceil (p.regionLength * kStepsPerBeat - 1.0e-6)));
    p.numBars = juce::jmax (1, static_cast<int> (std::ceil (p.regionLength / p.barLength - 1.0e-6)));
    p.compoundMeter = isCompoundMeterOf (p.ctx);
    p.meterSkeleton = ! p.compoundMeter && p.barSteps > 16;
    p.seed = p.request.seed;
    p.style = &styleFor (p.request.style);

    p.anchors = computeAnchors (p.ctx.chords, p.request.lowestNote, p.request.highestNote);
    p.phrase = p.ctx.phrasePlan();
    planBars (p);
    planFigureUses (p);
    planTargets (p);

    return p.approaches;
}

} // namespace kantus

