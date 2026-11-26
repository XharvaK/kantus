#include "engine/BassGenerator.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <limits>
#include <string>
#include <vector>

namespace kantus {

namespace {

constexpr double kEps = 1.0e-6;
constexpr double kInf = std::numeric_limits<double>::max();
constexpr int kStepsPerBeat = 4;
/** R20 BA6: a slide travels back to the note over this window (UNVERIFIED tuning). */
constexpr double kSlideTimeMs = 80.0;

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
    std::vector<std::string> tier0;
    std::vector<std::string> tier1;
    std::vector<std::string> tier2;
    std::string turn;
    std::vector<FillShape> fills;
};

const std::vector<StyleSpec>& styleTable()
{
    static const std::vector<StyleSpec> table = {
        { "rockFinger", "Rock Finger",
          "Eighth-note finger picking that locks to the kick. Rock and hard rock.",
          33, 3.0, 0.55, false, false, false,
          { "R-------R-------", "R-------R---R---" },
          { "R-R-R-R-R-R-R-R-", "R-R-R-R-R-R-5-O-", "R---R-R-R---R-R-" },
          { "R-RxR-R-R-RxR-5-", "R-R-O-R-R-R-5-A-", "R--RR-R-R--RR-A-" },
          "R-R-R-R-R-S-S-A-",
          { walkUp, octavePickup } },

        { "indiePick", "Indie Pick",
          "Picked eighths with a light touch and octave lifts. Indie and alt rock.",
          34, 1.0, 0.35, false, false, false,
          { "R---R---R---R---", "R-------R---R---" },
          { "R-R-R-R-R-R-R-R-", "R-R-R-R-O-R-R-R-" },
          { "RRR-RRR-RRR-R-O-", "R-RRR-RRR-RRO-R-" },
          "R-R-R-R-O-O-S-A-",
          { walkUp, octavePickup } },

        { "popModern", "Modern Pop",
          "Round roots and octaves with long notes and a few lifts. Radio pop.",
          33, 2.0, 0.75, false, false, false,
          { "R-----R-----R---", "R---------------" },
          { "R-----R-----R-R-", "R-----R---R-R---" },
          { "R--R--R-R--R--5-", "R-----RxR---O-A-" },
          "R-----R---S-S-A-",
          { walkUp, chromaticRun } },

        { "funkSlap", "Funk Slap",
          "Slapped and popped funk with dead notes and space for the snare. Funk.",
          36, 0.0, 0.30, true, false, false,
          { "R-...x.R..R.O...", "R-.....R.R..O..." },
          { "R-.xO.xRx.R.O.xR", "R-.R..xOR-.xO.R." },
          { "R-xRO.xRxR.xO.xA", "RxRxO-xRR.xRO-xA" },
          "R-.xO.xRS.S.S.A.",
          { walkUp, chromaticRun, funkPush } },

        { "motownSoul", "Motown Soul",
          "Melodic soul line with thirds, fifths and sevenths. Motown and Stax.",
          33, 2.0, 0.70, true, false, false,
          { "R-----R-5-------", "R-------R-----R-" },
          { "R-----3-5-----A-", "R--R--5-R--3--A-" },
          { "R-.R3-5-RxS-3-A-", "R--35-RO-7-5-A--" },
          "R-3-5-O-7-5-3-A-",
          { walkUp, chromaticRun, arpDown } },

        { "uprightJazz", "Upright Jazz",
          "Walking quarter-note upright line that lands on each chord. Jazz.",
          32, -4.0, 0.50, false, false, true,
          {}, {}, {},
          "",
          { walkUp, chromaticRun } },

        { "discoOctave", "Disco Octave",
          "Driving octave-jumping eighths with a push. Disco and dance.",
          33, 0.0, 0.25, false, false, false,
          { "R---O---R---O---", "R-O-R-O-R-O-R-O-" },
          { "R-O-R-O-R-O-R-O-", "RRO-R-O-RRO-R-O-" },
          { "RRO-RRO-RRO-R-OA", "R-OxR-OxR-OxR-O5" },
          "R-O-R-O-R-O-S-A-",
          { walkUp, octavePickup, funkPush } },

        { "synth808", "808 Sub",
          "Long glided sub bass with octave hits. Hip hop and electronic.",
          38, 0.0, 0.95, false, true, false,
          { "R---------------", "R-------R-------" },
          { "R-------R-----R-", "R-----R-------R-" },
          { "R-----R-O--R--R-", "R--R--R-----O-R-" },
          "R-----R---R-O-R-",
          { octavePickup } },

        { "balladSustain", "Ballad",
          "Long sustained roots and fifths with soft approaches. Slow songs.",
          33, 4.0, 0.95, false, false, false,
          { "R---------------", "R-------5-------" },
          { "R-------R-----S-", "R-----5-R-------" },
          { "R-----5-R---3-A-", "R-------5---S-A-" },
          "R-------5-S-S-A-",
          { walkUp, arpDown } },

        { "reggaeOneDrop", "Reggae One Drop",
          "Laid-back one drop with the line landing late on beat three. Reggae.",
          33, 8.0, 0.60, false, false, false,
          { "R-----..5-----..", "R-------........" },
          { "R--3--..5-R-....", "..R-3-5-..R---.." },
          { "R-.R3.5.-.O-5-3-", "..R-R-3-5-..A-.." },
          "R-.3-.5-O-7-5-A-",
          { walkUp, arpDown } },

        { "countryTwoBeat", "Country Two-Beat",
          "Simple root and fifth two beat walk with pedal notes. Country and folk.",
          33, 1.0, 0.50, false, false, false,
          { "R-------F-------", "R-------5-------" },
          { "R---F---R---F---", "R---5---R---F---" },
          { "R---F---R---F-S-", "R---F---R-S-S-A-" },
          "R---F---R-S-S-A-",
          { walkUp, octavePickup } },

        { "latinTumbao", "Latin Tumbao",
          "Syncopated tumbao with anticipated notes ahead of the chord. Latin.",
          32, -2.0, 0.80, false, false, false,
          { "R-----5-----N---", "R-------R-------" },
          { "......5-----N---", "......5-----N-5-" },
          { "..R-..5-..R-N-5-", "R-..R-5-..R-N---" },
          "......5---S-A---",
          { walkUp, chromaticRun } },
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

/** Tones an upright walk steps through: root, third, fifth, sixth and the seventh
    (minor over a dominant or minor chord, major over a plain major chord). */
bool isWalkingTone (const ChordSpan& chord, int pc) noexcept
{
    const int relative = pcOf (pc - chord.rootPc);
    const int third = chord.third();
    const int fifth = chord.fifth();
    const int seventh = chord.seventh();

    if (relative == 0 || relative == fifth || relative == 9)
        return true;

    if (third >= 0 && relative == third)
        return true;

    if (seventh >= 0)
        return relative == seventh;

    return relative == (third == 4 ? 11 : 10);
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
    std::string cell;
};

struct GridCell
{
    char role = '.';                  // '.' rest, '-' sustain, otherwise a role character
    int fillIndex = 0;
    bool fill = false;
    bool pickup = false;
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
    bool presetPitch = false;         // walking notes come with their pitch and length
    bool approach = false;
    bool passing = false;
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
    int beatsPerBar = 4;
    int stepsPerBar = 16;
    int totalSteps = 64;
    int numBars = 4;
    std::vector<BarPlan> bars;
    std::vector<GridCell> grid;
    std::vector<int> anchors;         // one per chord span, parallel to ctx.chords
};

int absBarOf (const Plan& p, int bar) noexcept
{
    return p.ctx.regionStartBar + bar;
}

int barOfBeat (const Plan& p, double beat) noexcept
{
    return juce::jmax (0, static_cast<int> (std::floor ((beat + 1.0e-6) / p.beatsPerBar)));
}

int barStepOf (const Plan& p, double beat) noexcept
{
    const int step = static_cast<int> (std::llround (beat * kStepsPerBeat));
    return ((step % p.stepsPerBar) + p.stepsPerBar) % p.stepsPerBar;
}

void planBars (Plan& p)
{
    const auto& r = p.request;
    const auto& style = *p.style;

    p.bars.assign (static_cast<std::size_t> (p.numBars), BarPlan());

    for (int b = 0; b < p.numBars; ++b)
    {
        auto& bp = p.bars[static_cast<std::size_t> (b)];
        const int absBar = absBarOf (p, b);
        const double barBeat = p.ctx.barStart (b);
        const double energy = p.ctx.energyAt (barBeat + 0.01);
        const auto* section = p.ctx.sectionAt (barBeat + 0.01);

        bp.cx = clampUnit (r.complexity + (energy - 0.5) * 0.35);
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

            if (drawUnit (p.seed, "tier", absBar / 4, 0, "tier") < 0.5)
                tier = neighbour;
        }

        bp.tier = tier;
        bp.turn = (b % 4 == 3) || p.ctx.isTransitionBar (b);
        bp.fillBar = bp.turn && r.fills > 0.15
                     && drawUnit (p.seed, "fill", absBar, 0, "fill") < 0.35 + 0.65 * r.fills;

        if (style.walking)
            continue;

        if (bp.turn)
        {
            bp.cell = style.turn;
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
            bp.fillBeats = juce::jmin (p.beatsPerBar, r.fills < 0.45 ? 1 : 2);
            bp.pickup = r.fills >= 0.8;
            bp.fillStep = (r.fillComplexity < 0.5 && bp.fillShape != funkPush) ? 2 : 1;
        }
    }
}

//==============================================================================
// Groove grid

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
            return step == 8 ? '5' : 'R';

        return role;
    }

    if (melody < 0.6)
    {
        if (role == 'A' || role == 'S')
            return drawUnit (p.seed, "melody", absBar, step, "melody") < 0.5 ? '5' : 'R';

        return role;
    }

    if (melody >= 0.8 && tier == 2 && role == 'R' && (step == 6 || step == 14)
        && drawUnit (p.seed, "riff", absBar, step, "riff") < 0.25)
        return drawUnit (p.seed, "riff", absBar, step, "riffPick") < 0.5 ? '3' : '5';

    return role;
}

void writeCells (Plan& p)
{
    for (int b = 0; b < p.numBars; ++b)
    {
        const auto& bp = p.bars[static_cast<std::size_t> (b)];
        const int absBar = absBarOf (p, b);

        for (int s = 0; s < p.stepsPerBar; ++s)
        {
            const int g = b * p.stepsPerBar + s;

            if (g >= p.totalSteps)
                break;

            char role = bp.cell[static_cast<std::size_t> (s % 16)];
            role = melodyRole (p, role, absBar, s, bp.tier);

            if (role == 'R' && s > 0 && s % 4 == 2
                && drawUnit (p.seed, "octavePop", absBar, s, "octavePop") < p.request.octaves * 0.5)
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

        const int absBar = absBarOf (p, g / p.stepsPerBar);

        if (drawUnit (p.seed, "ghostExtra", absBar, s, "ghostExtra") < p.request.ghostsAndMutes * 0.6)
        {
            GridCell cell;
            cell.role = 'x';
            p.grid[static_cast<std::size_t> (g)] = cell;
        }
    }
}

void buildGrid (Plan& p)
{
    p.grid.assign (static_cast<std::size_t> (p.totalSteps + p.stepsPerBar + 16), GridCell());

    if (p.style->walking)
        return;

    writeCells (p);

    for (int b = 0; b < p.numBars; ++b)
        if (p.bars[static_cast<std::size_t> (b)].fillBar)
            writeFill (p, b);

    addGhostExtras (p);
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
        notes.push_back (n);
    }

    return notes;
}

//==============================================================================
// Pass 1: anchors. One register per chord span, chosen before any draw.

bool anyStyleIs (const StyleSpec& style, std::initializer_list<const char*> ids) noexcept
{
    for (const char* id : ids)
        if (std::string (style.id) == id)
            return true;

    return false;
}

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
// Band lock: follow the drummer's kicks (section 9)

/** True when gridBeat carries a followed snare on an odd beat of the bar, the backbeat. */
bool backbeatSnareAt (const Plan& p, double gridBeat) noexcept
{
    const double inBar = std::fmod (gridBeat, static_cast<double> (p.beatsPerBar));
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

    const auto kicks = p.ctx.kicksIn (0.0, p.regionLength);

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
            // The second hit of a kick double never creates or keeps a full note.
            if (nearest != nullptr)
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

        if (nearest != nullptr)
        {
            nearest->straight = grid;
            nearest->locked = true;
            nearest->kickBeat = kick.beat;
            continue;
        }

        if (drawUnit (p.seed, "kickAdd", absBar, step, "kickAdd") < r.followStrength * static_cast<double> (kick.kick))
        {
            Note n;
            n.straight = grid;
            n.role = (r.melody >= 0.6 && step % 4 == 2) ? '5' : 'R';
            n.locked = true;
            n.kickAdded = true;
            n.kickBeat = kick.beat;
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

            if (drawUnit (p.seed, "thin", n.absBar, step, "thin") < (r.followStrength - 0.6) * 1.5)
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

//==============================================================================
// uprightJazz walking generator (section 6). Replaces the cells for that style.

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
    (void) p;
    return n;
}

std::vector<Note> walkingNotes (const Plan& p)
{
    std::vector<Note> notes;
    const auto& spans = p.ctx.chords;
    const int low = p.request.lowestNote;
    const int high = p.request.highestNote;
    const int count = static_cast<int> (spans.size());
    int previous = p.anchors.empty() ? low + 7 : p.anchors.front();
    int direction = 1;

    for (int b = 0; b < p.numBars; ++b)
    {
        const auto& bp = p.bars[static_cast<std::size_t> (b)];
        const int absBar = absBarOf (p, b);
        const double barStart = p.ctx.barStart (b);
        const double nextBarStart = barStart + p.beatsPerBar;
        const int nextBarIndex = spanIndexAt (spans, juce::jmin (nextBarStart, spans.back().endBeat - kEps));
        const int nextBarAnchor = p.anchors[static_cast<std::size_t> (nextBarIndex)];
        const bool nextBarChange = p.ctx.chordChangesAt (nextBarStart, 0.01);

        // Tier 0: half notes on beats 1 and 3.
        if (bp.tier == 0)
        {
            for (int k = 0; k < p.beatsPerBar; k += 2)
            {
                const double t = barStart + k;

                if (t >= p.regionLength - kEps)
                    break;

                const int index = spanIndexAt (spans, t);
                const ChordSpan& chord = spans[static_cast<std::size_t> (index)];
                const int anchor = p.anchors[static_cast<std::size_t> (index)];
                int pitch = anchor;
                const char* articulation = "root";

                if (k == 2)
                {
                    if (nextBarChange && drawUnit (p.seed, "walk", absBar, k, "halfApproach") < 0.5)
                    {
                        pitch = approachPitch (nextBarAnchor, previous, ApproachKind::chromatic,
                                               drawUnit (p.seed, "walk", absBar, k, "side"), low, high);
                        articulation = "approach";
                    }
                    else if (p.request.melody < 0.3)
                    {
                        pitch = anchor;
                    }
                    else
                    {
                        pitch = closestPitch (pcOf (chord.rootPc + chord.fifth()), previous, low, high);
                    }
                }

                Note n = walkingNote (p, t, pitch, 2.0, articulation, absBar);
                n.approach = std::string (articulation) == "approach";
                notes.push_back (n);
                previous = pitch;
            }

            continue;
        }

        // Tiers 1 and 2: one note per beat.
        for (int k = 0; k < p.beatsPerBar; ++k)
        {
            const double t = barStart + k;

            if (t >= p.regionLength - kEps)
                break;

            const int index = spanIndexAt (spans, t);
            const ChordSpan& chord = spans[static_cast<std::size_t> (index)];
            const int anchor = p.anchors[static_cast<std::size_t> (index)];
            const bool nextChangeOnBeat = index + 1 < count
                                          && std::abs (spans[static_cast<std::size_t> (index)].endBeat - (t + 1.0)) < kEps;

            // Triplet rake before beat 3 (tier 2 only).
            if (bp.tier == 2 && k == 2 && drawUnit (p.seed, "rake", absBar, 0, "rake") < 0.18
                && drawUnit (p.seed, "rake", absBar, 0, "rakeSide") < 0.5)
                notes.push_back (walkingNote (p, t - 1.0 / 3.0, previous, 0.08, "ghost", absBar));

            if (std::abs (chord.startBeat - t) < kEps)
            {
                notes.push_back (walkingNote (p, t, anchor, 1.0, "root", absBar));
                previous = anchor;
                direction = 1;
                continue;
            }

            if (nextChangeOnBeat)
            {
                const int nextAnchor = p.anchors[static_cast<std::size_t> (index + 1)];
                const double choice = drawUnit (p.seed, "walk", absBar, k, "approachKind");
                int pitch = nextAnchor;

                if (choice < 0.45)
                    pitch = intoRange (nextAnchor - 1, low, high);
                else if (choice < 0.80)
                    pitch = intoRange (nextAnchor + 1, low, high);
                else
                    pitch = closestPitch (pcOf (nextAnchor + 7), previous, low, high);

                notes.push_back (walkingNote (p, t, pitch, 1.0, "approach", absBar));
                previous = pitch;
                continue;
            }

            // Middle beats walk chord and scale tones in one direction. The direction only turns
            // at either edge of the octave above the chord root, so a static chord walks by step
            // instead of ping-ponging between the root and its neighbour.
            const int windowTop = juce::jmin (anchor + 12, high);

            if (previous <= anchor)
                direction = 1;
            else if (previous >= windowTop)
                direction = -1;

            int pitch = previous + direction;

            for (int distance = 1; distance <= 12; ++distance)
            {
                const int candidate = previous + direction * distance;

                if (candidate < low || candidate > high)
                    break;

                if (isWalkingTone (chord, pcOf (candidate)))
                {
                    pitch = candidate;
                    break;
                }
            }

            pitch = juce::jlimit (low, high, pitch);

            if (pitch == previous)
                pitch = intoRange (previous + direction * 2, low, high);

            if (bp.tier == 2 && k == p.beatsPerBar - 1
                && drawUnit (p.seed, "walk", absBar, k, "skip") < 0.12)
            {
                const int skipTarget = nextBarAnchor;
                const int first = intoRange (skipTarget - 2, low, high);
                const int second = intoRange (skipTarget - 1, low, high);
                notes.push_back (walkingNote (p, t, first, 0.5, "passing", absBar));
                notes.push_back (walkingNote (p, t + 0.5, second, 0.5, "approach", absBar));
                previous = second;
                continue;
            }

            notes.push_back (walkingNote (p, t, pitch, 1.0, "passing", absBar));
            previous = pitch;
        }

        // Triplet rake before beat 1 of the next bar (tier 2 only).
        if (bp.tier == 2 && drawUnit (p.seed, "rake", absBar, 1, "rake") < 0.18
            && drawUnit (p.seed, "rake", absBar, 1, "rakeSide") >= 0.5)
            notes.push_back (walkingNote (p, nextBarStart - 1.0 / 3.0, previous, 0.08, "ghost", absBar));
    }

    return notes;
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
            const double kickResidualMs = players::beatsToMs (n.kickBeat - n.straight, p.bpm);
            const double ownMs = std::sqrt (1.0 - rho * rho) * sigmaBassMs (humanize)
                                 * drawNormal (p.seed, "kickTiming", n.absBar,
                                               barStepOf (p, n.straight), "kickTiming");
            const double residualMs = weight
                                      * juce::jlimit (-residualLimitMs, residualLimitMs,
                                                      rho * kickResidualMs + ownMs);
            n.performed = n.kickBeat + players::msToBeats (p.style->pocketMs + residualMs, p.bpm);
            continue;
        }

        const int step = barStepOf (p, n.straight);
        const double residual = drawNormal (p.seed, "timing", n.absBar, step, "timing") * (1.0 + 3.0 * r.humanize);
        n.performed = p.ctx.performedBeat (n.straight, p.style->pocketMs + residual);
    }
}

void assignVelocity (const Plan& p, std::vector<Note>& notes)
{
    const auto& r = p.request;
    const double spread = 0.45 + 0.55 * r.dynamics;
    int lastBar = -1;

    for (auto& n : notes)
    {
        const int bar = juce::jlimit (0, p.numBars - 1, barOfBeat (p, n.straight));
        const int step = barStepOf (p, n.straight);
        const bool firstOfBar = bar != lastBar;
        lastBar = bar;

        if (n.dead)
        {
            n.velocity = 22 + static_cast<int> (std::floor (drawUnit (p.seed, "ghostVel", n.absBar, step, "ghostVel") * 17.0));
            continue;
        }

        double accent = 0.0;

        if (step == 0) accent += 10.0;
        else if (step == 8) accent += 4.0;
        else if (step == 4 || step == 12) accent += 1.0;

        if (step % 2 == 1) accent -= 9.0;
        else if (step % 4 == 2) accent -= 5.0;

        double velocity = 66.0 + 44.0 * p.bars[static_cast<std::size_t> (bar)].ix + accent * spread;

        if (n.locked) velocity += 3.0;
        if (n.approach) velocity -= 4.0;
        if (n.passing) velocity -= 3.0;
        if (bar % 4 == 3) velocity += 2.0;

        velocity += std::round (drawNormal (p.seed, "velocity", n.absBar, step, "velocity") * (2.0 + 4.0 * r.humanize));

        if (firstOfBar)
        {
            if (bar == 0 && p.ctx.previousRegionEndedWithFill)
                velocity += 10.0;

            if (p.ctx.isSectionStartBar (bar))
                velocity += 8.0;
        }

        n.velocity = juce::jlimit (1, 127, static_cast<int> (velocity));
    }
}

void assignArticulations (std::vector<Note>& notes)
{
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

void assignSlides (const Plan& p, std::vector<Note>& notes)
{
    const double slides = p.request.slides;

    for (std::size_t i = 1; i < notes.size(); ++i)
    {
        const auto& prev = notes[i - 1];
        auto& n = notes[i];

        if (n.dead || prev.dead || n.presetPitch)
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
                                 [regionEnd] (const Note& n) { return n.performed >= regionEnd - kEps; }),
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

            const double inBar = std::fmod (onset.gridBeat, static_cast<double> (p.beatsPerBar));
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

        const double barEnd = (barOfBeat (p, notes[i].performed) + 1) * static_cast<double> (p.beatsPerBar);
        ends[i] = juce::jmin (ends[i], barEnd - players::msToBeats (25.0, p.bpm));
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
        const double end = keptEnds[i];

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

        const double nextStart = i + 1 < kept.size() ? kept[i + 1].performed : kInf;
        const double rampStart = start - players::msToBeats (1.0, p.bpm);
        const double rampEnd = start + players::msToBeats (kSlideTimeMs, p.bpm);
        const double cut = juce::jmin (rampEnd, nextStart - players::msToBeats (1.0, p.bpm));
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
        atEnd.startBeats = end;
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

juce::StringArray BassGenerator::styleIds()
{
    juce::StringArray ids;

    for (const auto& spec : styleTable())
        ids.add (spec.id);

    return ids;
}

juce::String BassGenerator::styleDisplayName (const juce::String& styleId)
{
    return juce::String (styleFor (styleId).name);
}

juce::String BassGenerator::styleDescription (const juce::String& styleId)
{
    return juce::String (styleFor (styleId).description);
}

int BassGenerator::gmProgramForStyle (const juce::String& styleId)
{
    return styleFor (styleId).gm;
}

int BassGenerator::grooveCellCount (const juce::String& styleId, int tier)
{
    (void) styleId;
    (void) tier;
    return 0;
}

BassRequest BassGenerator::normalised (const BassRequest& request)
{
    BassRequest r = request;

    if (! isKnownStyle (r.style))
        r.style = "rockFinger";

    r.bars = juce::jlimit (1, 64, r.bars);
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
    r.style = isKnownStyle (styleId) ? styleId : juce::String ("rockFinger");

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

    if (value.isString())
        return static_cast<bool> (value);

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

    r.followChords = readBool (value, "followChords", r.followChords);
    r.emitKeyswitches = readBool (value, "emitKeyswitches", r.emitKeyswitches);
    r.pickupHits = readBool (value, "pickupHits", r.pickupHits);

    return normalised (r);
}

std::vector<BassApproachPlan> BassGenerator::planApproaches (const BassRequest& request,
                                                               const BandContext& context)
{
    (void) request;
    (void) context;
    return {};
}

std::vector<PlayerEvent> BassGenerator::generate (const BassRequest& requestIn, const BandContext& contextIn)
{
    Plan p;
    p.request = normalised (requestIn);
    p.ctx = contextIn;
    p.ctx.normalise();

    if (! p.request.followChords)
        p.ctx.chords = { p.ctx.tonicChord (0.0, p.ctx.regionLengthBeats) };

    p.ctx.normalise();

    // The chord after the region joins the spans, so turnarounds, approaches and walks lead
    // into what really comes next. No note is placed in it: every pass stops at the region end.
    if (p.request.followChords && p.ctx.hasNextChord)
        p.ctx.chords.push_back (p.ctx.nextChord);

    p.regionLength = p.ctx.regionLengthBeats;

    if (p.regionLength <= kEps)
        return {};

    p.bpm = juce::jmax (20.0, p.ctx.pocket.bpm);
    p.beatsPerBar = juce::jmax (1, p.ctx.pocket.beatsPerBar);
    p.stepsPerBar = p.beatsPerBar * kStepsPerBeat;
    p.totalSteps = juce::jmax (1, static_cast<int> (std::ceil (p.regionLength * kStepsPerBeat - 1.0e-6)));
    p.numBars = p.ctx.numBars();
    p.seed = p.request.seed;
    p.style = &styleFor (p.request.style);

    p.anchors = computeAnchors (p.ctx.chords, p.request.lowestNote, p.request.highestNote);
    planBars (p);
    buildGrid (p);

    std::vector<Note> notes = p.style->walking ? walkingNotes (p) : notesFromGrid (p);

    if (p.request.lockMode != "off")
        applyBandLock (p, notes);

    std::stable_sort (notes.begin(), notes.end(), [] (const Note& a, const Note& b) { return a.straight < b.straight; });

    resolvePitches (p, notes);
    assignTiming (p, notes);
    assignVelocity (p, notes);
    assignArticulations (notes);
    assignLengths (p, notes);
    assignLegato (p, notes);
    assignSlides (p, notes);

    return finishEvents (p, notes);
}

} // namespace kantus
