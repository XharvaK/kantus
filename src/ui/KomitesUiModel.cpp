#include "ui/KomitesUiModel.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace kantus::komites::ui {

namespace {

juce::String utf8 (const char* text) { return juce::String::fromUTF8 (text); }

const juce::String& separator()
{
    static const juce::String text = utf8 (" \xc2\xb7 ");
    return text;
}

juce::String liveGlyph()     { return utf8 ("\xe2\x97\x8f"); } // ●
juce::String waitingGlyph()  { return utf8 ("\xe2\x97\x90"); } // ◐
juce::String lateGlyph()     { return utf8 ("\xe2\x96\xb2"); } // ▲
juce::String stoppedGlyph()  { return utf8 ("\xe2\x9c\x95"); } // ✕
juce::String offGlyph()      { return utf8 ("\xe2\x97\x8b"); } // ○
juce::String compedGlyph()   { return utf8 ("\xe2\x9c\x93"); } // ✓
juce::String takesGlyph()    { return utf8 ("\xe2\x96\xb6"); } // ▶
juce::String nothingGlyph()  { return utf8 ("\xe2\x97\x87"); } // ◇
juce::String frozenGlyph()   { return utf8 ("\xe2\x96\xa0"); } // ■
juce::String inCompGlyph()   { return utf8 ("\xe2\x98\x85"); } // ★
juce::String enDash()        { return utf8 ("\xe2\x80\x93"); } // –

Badge makeBadge (const juce::String& glyph, const juce::String& text, Tone tone,
                 const juce::String& tooltip)
{
    Badge badge;
    badge.glyph = glyph;
    badge.text = text;
    badge.tone = tone;
    badge.tooltip = tooltip;
    return badge;
}

bool isAnchored (Control control)
{
    return control == Control::follow || control == Control::style
        || control == Control::roleStrength || control == Control::range;
}

bool isIntegerControl (Control control)
{
    return control == Control::range || control == Control::styleDetail;
}

} // namespace

//==================================================================================================
Pill pillFor (const KomitesEngineService::Status& status, std::uint64_t recentLateFrames)
{
    Pill pill;
    // "Komites", not "Komites Live": the short words let the whole Control Bar fit 1280 px.
    // `words` keeps the full form for Settings and the tooltip.
    const auto prefix = juce::String ("Komites") + separator();
    const auto longPrefix = juce::String ("Komites Live") + separator();

    switch (status.state)
    {
        case KomitesEngineService::State::notSetUp:
            pill.badge = makeBadge (offGlyph(), prefix + "not set up", Tone::neutral, status.message);
            pill.words = longPrefix + "not set up";
            pill.action = PillAction::openSettings;
            break;

        case KomitesEngineService::State::stopped:
            if (status.message.isNotEmpty())
            {
                // The reason is the tooltip: the whole message, not a two-word summary.
                pill.badge = makeBadge (stoppedGlyph(), prefix + "stopped", Tone::failed, status.message);
                pill.words = longPrefix + "stopped" + separator() + shortReason (status.message);
                pill.action = PillAction::retry;
            }
            else
            {
                pill.badge = makeBadge (offGlyph(), prefix + "off", Tone::neutral, status.message);
                pill.words = longPrefix + "off";
                pill.action = PillAction::start;
            }
            break;

        case KomitesEngineService::State::starting:
        {
            const auto percent = juce::jlimit (0, 100, juce::roundToInt (status.progress * 100.0f));
            pill.badge = makeBadge (waitingGlyph(),
                                    prefix + "starting " + juce::String (percent) + "%",
                                    Tone::waiting, status.message);
            pill.words = longPrefix + "starting" + separator() + juce::String (percent) + "%";
            pill.action = PillAction::showStatus;
            break;
        }

        case KomitesEngineService::State::restarting:
            pill.badge = makeBadge (waitingGlyph(),
                                    prefix + "retry in "
                                        + juce::String (juce::roundToInt (status.retryInSeconds)) + " s",
                                    Tone::waiting, status.message);
            pill.words = longPrefix + "restarting in "
                         + juce::String (juce::roundToInt (status.retryInSeconds)) + " s";
            pill.action = PillAction::showStatus;
            break;

        case KomitesEngineService::State::ready:
            if (recentLateFrames > 0)
            {
                const auto late = juce::String (recentLateFrames)
                                  + (recentLateFrames == 1 ? " late frame" : " late frames");
                pill.badge = makeBadge (lateGlyph(), prefix + late, Tone::warning, status.message);
                pill.words = longPrefix + late;
            }
            else
            {
                const auto frameMs = status.p95FrameMs > 0.0f ? status.p95FrameMs : status.frameMs;
                const auto ms = juce::String (juce::roundToInt (frameMs)) + " ms";
                pill.badge = makeBadge (liveGlyph(), prefix + ms, Tone::live, status.message);
                pill.words = longPrefix + "ready" + separator() + ms;
            }
            pill.action = PillAction::showStatus;
            break;
    }

    if (pill.badge.tooltip.isEmpty())
        pill.badge.tooltip = pill.words;

    return pill;
}

juce::String shortReason (const juce::String& message)
{
    if (message.containsIgnoreCase ("out of memory"))
        return "GPU memory";

    if (message.containsIgnoreCase ("stopped three times"))
        return "after 3 tries";

    return "engine error";
}


//==================================================================================================
Badge trackStateFor (const TrackFacts& facts)
{
    using LiveState = KomitesEngineService::PlayerLiveState;

    if (facts.frozen)
        return makeBadge (frozenGlyph(), "Frozen", Tone::neutral, "Unfreeze to play live");

    if (facts.live == LiveState::waiting)
        return makeBadge (waitingGlyph(), "Waiting", Tone::waiting,
                          "Plays its takes until the engine is free");

    if (facts.live == LiveState::live && facts.fallingBehind)
        return makeBadge (lateGlyph(), "Falling behind", Tone::warning,
                          "Another app may be using the GPU");

    if (facts.live == LiveState::live && facts.capturing)
    {
        const auto take = facts.capturingTake > 0 ? facts.capturingTake : facts.takeCount + 1;
        return makeBadge (liveGlyph(), juce::String ("Live") + separator() + "take " + juce::String (take),
                          Tone::live, "R on: every pass is a take");
    }

    if (facts.live == LiveState::live && facts.takeHeard)
        return makeBadge (takesGlyph(), "Plays its take", Tone::neutral,
                          "Live again after the take. Press R and Record to play over it");

    if (facts.live == LiveState::live && facts.listensToNothing)
        return makeBadge (nothingGlyph(), "Listening to nothing", Tone::neutral,
                          "Plays from the style alone");

    if (facts.live == LiveState::live)
        return makeBadge (liveGlyph(), "Live", Tone::live, "I on: you hear it play now");

    if (facts.comped)
    {
        const auto count = facts.takeCount;
        return makeBadge (compedGlyph(),
                          juce::String ("Comped") + separator() + juce::String (count)
                              + (count == 1 ? " take" : " takes"),
                          Tone::neutral, {});
    }

    if (facts.takeCount > 0)
        return makeBadge (takesGlyph(), "Plays takes", Tone::neutral, "I off: plays what you kept");

    return makeBadge (offGlyph(), "No takes yet", Tone::neutral, "Turn on I to hear it play");
}

//==================================================================================================
juce::StringArray roleGlyphs (const juce::String& role)
{
    juce::StringArray glyphs;

    if (role.isEmpty())
    {
        glyphs.add ("A");
        return glyphs;
    }

    for (const auto& part : juce::StringArray::fromTokens (role, "+", ""))
    {
        if (part == "bass")
            glyphs.add ("B");
        else if (part == "drums")
            glyphs.add ("D");
        else if (part == "other")
            glyphs.add ("O");
    }

    return glyphs;
}

juce::String toggleRole (const juce::String& role, RoleToggle which)
{
    if (which == RoleToggle::autoRole)
        return {};

    auto bass = roleHas (role, RoleToggle::bass);
    auto drums = roleHas (role, RoleToggle::drums);
    auto other = roleHas (role, RoleToggle::other);

    switch (which)
    {
        case RoleToggle::bass:  bass = ! bass; break;
        case RoleToggle::drums: drums = ! drums; break;
        case RoleToggle::other: other = ! other; break;
        case RoleToggle::autoRole: return {};
    }

    juce::StringArray parts;

    if (bass)
        parts.add ("bass");

    if (drums)
        parts.add ("drums");

    if (other)
        parts.add ("other");

    return parts.joinIntoString ("+");
}

bool roleHas (const juce::String& role, RoleToggle which)
{
    if (which == RoleToggle::autoRole)
        return role.isEmpty();

    const auto name = which == RoleToggle::bass ? "bass"
                    : which == RoleToggle::drums ? "drums" : "other";

    return juce::StringArray::fromTokens (role, "+", "").contains (name);
}

juce::String styleLine (const KomitesController::PlayerState& state)
{
    if (const auto* preset = KomitesPresets::find (state.presetId))
    {
        if (state.styleText.isEmpty() || state.styleText == preset->prompt)
            return juce::String ("Komites") + separator() + preset->label;

        return juce::String ("Komites") + separator() + state.styleText;
    }

    if (state.styleText.isNotEmpty())
        return juce::String ("Komites") + separator() + state.styleText;

    return "Komites player";
}

//==================================================================================================
const std::array<ControlSpec, 10>& allControls()
{
    static const std::array<ControlSpec, 10> specs {{
        { Control::follow, "follow", "Follow", "How closely it plays off what it hears", 0.0f, 3.0f, 0.6f },
        { Control::style, "style", "Style", "How firmly it keeps to the style", 0.0f, 4.0f, 1.4f },
        { Control::variation, "variation", "Variation", "How far each pass strays", 0.6f, 1.4f, 1.0f },
        { Control::mirror, "mirror", "Mirror", "Leans toward the style it hears, or away from it", -1.0f, 1.0f, 0.0f },
        { Control::roleStrength, "roleStrength", "Role strength", "How strictly it keeps to its part", 0.0f, 6.0f, 3.6f },
        { Control::range, "range", "Range", "How many choices it weighs for each note", 5.0f, 100.0f, 30.0f },
        { Control::tightness, "tightness", "Tightness", "How hard Tighter style pulls toward the preset", -1.0f, 1.0f, -0.7f },
        { Control::memory, "memory", "Memory", "How much it leans on its own recent playing", 0.5f, 1.0f, 1.0f },
        { Control::styleDetail, "styleDetail", "Style detail", "Loose to exact: how much of the style it uses", 1.0f, 12.0f, 6.0f },
        { Control::interact, "interact", "Interact", "How much the player makes room for you. It turns down a little while your live input plays.", 0.0f, 1.0f, 0.6f },
    }};

    return specs;
}

const ControlSpec& specFor (Control control)
{
    return allControls()[static_cast<size_t> (control)];
}

float toPercent (Control control, float value)
{
    const auto& spec = specFor (control);
    const auto clamped = juce::jlimit (spec.minValue, spec.maxValue, value);

    if (isAnchored (control))
    {
        if (clamped <= spec.defaultValue)
            return 50.0f * (clamped - spec.minValue) / (spec.defaultValue - spec.minValue);

        return 50.0f + 50.0f * (clamped - spec.defaultValue) / (spec.maxValue - spec.defaultValue);
    }

    return 100.0f * (clamped - spec.minValue) / (spec.maxValue - spec.minValue);
}

float fromPercent (Control control, float percent)
{
    const auto& spec = specFor (control);
    const auto clamped = juce::jlimit (0.0f, 100.0f, percent);

    float value;

    if (isAnchored (control))
    {
        if (clamped <= 50.0f)
            value = spec.minValue + (clamped / 50.0f) * (spec.defaultValue - spec.minValue);
        else
            value = spec.defaultValue + ((clamped - 50.0f) / 50.0f) * (spec.maxValue - spec.defaultValue);
    }
    else
    {
        value = spec.minValue + (clamped / 100.0f) * (spec.maxValue - spec.minValue);
    }

    if (isIntegerControl (control))
        return static_cast<float> (juce::roundToInt (juce::jlimit (spec.minValue, spec.maxValue, value)));

    return value;
}

juce::String formatValue (Control control, float value)
{
    switch (control)
    {
        case Control::mirror:
            if (value == 0.0f)
                return "Off";

            return juce::String (value < 0.0f ? "Away " : "Toward ")
                 + juce::String (juce::roundToInt (std::abs (value) * 100.0f)) + "%";

        case Control::styleDetail:
            return juce::String (juce::roundToInt (value)) + " of 12";

        case Control::range:
            return juce::String (juce::roundToInt (value));

        default:
            return juce::String (juce::roundToInt (toPercent (control, value))) + "%";
    }
}

float getValue (const KomitesController::PlayerState& state, Control control)
{
    switch (control)
    {
        case Control::follow:       return state.follow;
        case Control::style:        return state.styleAmount;
        case Control::variation:    return state.variation;
        case Control::mirror:       return state.mirror;
        case Control::roleStrength: return state.roleStrength;
        case Control::range:        return static_cast<float> (state.range);
        case Control::tightness:    return state.coarseStyle;
        case Control::memory:       return state.memory;
        case Control::styleDetail:  return static_cast<float> (state.styleLevels);
        case Control::interact:     return state.interact;
    }

    return 0.0f;
}

void setValue (KomitesController::PlayerState& state, Control control, float value)
{
    const auto& spec = specFor (control);
    const auto clamped = juce::jlimit (spec.minValue, spec.maxValue, value);

    switch (control)
    {
        case Control::follow:       state.follow = clamped; break;
        case Control::style:        state.styleAmount = clamped; break;
        case Control::variation:    state.variation = clamped; break;
        case Control::mirror:       state.mirror = clamped; break;
        case Control::roleStrength: state.roleStrength = clamped; break;
        case Control::range:        state.range = juce::roundToInt (clamped); break;
        case Control::tightness:
            state.coarseStyle = clamped;
            if (state.styleLink)
                state.fineStyle = clamped;
            break;
        case Control::memory:       state.memory = clamped; break;
        case Control::styleDetail:  state.styleLevels = juce::roundToInt (clamped); break;
        case Control::interact:     state.interact = clamped; break;
    }
}

//==================================================================================================
juce::String energyChoiceLabel (int energy)
{
    switch (energy)
    {
        case 0:  return "Low";
        case 1:  return "Med";
        case 2:  return "High";
        default: return "Auto (from the section name)";
    }
}

juce::String energyButtonText (int energy, const juce::String& sectionName)
{
    static constexpr const char* names[] { "Low", "Med", "High" };

    if (energy < 0)
        return juce::String ("Energy: Auto (")
             + names[juce::jlimit (0, 2, KomitesController::autoEnergyForSectionName (sectionName))]
             + ")";

    return juce::String ("Energy: ") + names[juce::jlimit (0, 2, energy)];
}

//==================================================================================================
float wanderSeconds (Wander wander)
{
    switch (wander)
    {
        case Wander::off:  return 0.0f;
        case Wander::slow: return 4.0f;
        case Wander::fast: return 1.0f;
    }

    return 0.0f;
}

Wander wanderFor (float seconds)
{
    if (seconds <= 0.0f)
        return Wander::off;

    if (seconds >= 2.5f)
        return Wander::slow;

    return Wander::fast;
}

int listenFirstFrames (int bars, double bpm, int beatsPerBar)
{
    if (bars <= 0 || beatsPerBar <= 0 || bpm <= 0.0)
        return 0;

    const auto seconds = static_cast<double> (bars) * static_cast<double> (beatsPerBar) * 60.0 / bpm;
    return juce::roundToInt (seconds * 25.0);
}

int listenFirstBars (int frames, double bpm, int beatsPerBar)
{
    constexpr int candidates[] { 0, 1, 2, 4 };

    int best = 0;
    int bestDistance = std::abs (frames);

    for (const auto bars : candidates)
    {
        const auto distance = std::abs (frames - listenFirstFrames (bars, bpm, beatsPerBar));

        if (distance < bestDistance)
        {
            best = bars;
            bestDistance = distance;
        }
    }

    return best;
}

std::array<int, 3> rollNudge (juce::Random& random)
{
    return { random.nextInt (1024), random.nextInt (1024), random.nextInt (1024) };
}

std::array<StripCell, 12> styleStrip (const juce::Array<int>& tokens, int styleLevels)
{
    std::array<StripCell, 12> cells {};

    for (int i = 0; i < 12; ++i)
    {
        auto& cell = cells[static_cast<size_t> (i)];
        cell.token = i < tokens.size() ? tokens[i] : -1;
        cell.active = i < styleLevels;
    }

    return cells;
}

juce::String headroomLine (float p95FrameMs, double blockMs, double liveRoundTripMs,
                           std::uint64_t lateFrames)
{
    constexpr double leadMs = 240.0;

    const auto raw = leadMs - static_cast<double> (p95FrameMs) - blockMs - liveRoundTripMs;
    const auto roundedDown = static_cast<int> (std::floor (raw / 10.0)) * 10;

    return juce::String (juce::jmax (0, roundedDown)) + " ms ahead of the beat" + separator()
         + juce::String (lateFrames) + (lateFrames == 1 ? " late frame" : " late frames");
}

juce::Array<StyleChip> styleChips (const juce::String& role)
{
    struct ChipSpec { const char* label; const char* prompt; };

    static const std::array<ChipSpec, 5> bassChips {{
        { "Motown",       "motown bass guitar, round, melodic" },
        { "Synth bass",   "analog synth bass, deep, driving" },
        { "Upright jazz", "jazz upright double bass, walking" },
        { "808",          "808 bass, sub, trap" },
        { "Reggae",       "reggae bass, laid back, round" },
    }};

    static const std::array<ChipSpec, 5> drumsChips {{
        { "Funk kit",  "funk drum kit, tight, syncopated" },
        { "Boom bap",  "boom bap hip hop drums, dusty" },
        { "Brushes",   "jazz drums with brushes, swinging" },
        { "Afrobeat",  "afrobeat drum kit, polyrhythmic" },
        { "Breakbeat", "breakbeat drum kit, chopped" },
    }};

    static const std::array<ChipSpec, 5> otherChips {{
        { "Rhodes",      "rhodes electric piano, warm, melodic" },
        { "Clav",        "funky clavinet, wah, rhythmic" },
        { "Funk guitar", "clean funk electric guitar, rhythmic" },
        { "Synth pad",   "warm synth pad, evolving, ambient" },
        { "Oud",         "oud, middle eastern, plucked" },
    }};

    const auto firstPart = role.upToFirstOccurrenceOf ("+", false, false);
    const auto& chips = firstPart == "drums" ? drumsChips
                      : firstPart == "other" ? otherChips : bassChips;

    juce::Array<StyleChip> result;

    for (const auto& chip : chips)
        result.add ({ chip.label, chip.prompt });

    return result;
}

//==================================================================================================
juce::Array<ListenRow> listenRows (const juce::Array<ListenSource>& sources,
                                   const juce::StringArray& listensTo)
{
    juce::Array<ListenRow> rows;
    const auto everyNonPlayer = listensTo.isEmpty();

    for (const auto& source : sources)
    {
        ListenRow row;
        row.trackId = source.trackId;
        row.name = source.name;

        if (source.isLive)
            row.note = "live mic";
        else if (source.isPlayer)
            row.note = "player";

        row.on = everyNonPlayer ? ! source.isPlayer : listensTo.contains (source.trackId);
        rows.add (row);
    }

    return rows;
}

juce::StringArray toggleListen (const juce::Array<ListenSource>& sources,
                                const juce::StringArray& listensTo, const juce::String& trackId)
{
    juce::StringArray enabled;

    if (listensTo.isEmpty())
    {
        for (const auto& source : sources)
            if (! source.isPlayer)
                enabled.add (source.trackId);
    }
    else
    {
        enabled = listensTo;
    }

    if (enabled.contains (trackId))
        enabled.removeString (trackId);
    else
        enabled.add (trackId);

    juce::StringArray canonical;
    juce::StringArray everyNonPlayer;

    for (const auto& source : sources)
    {
        if (enabled.contains (source.trackId))
            canonical.add (source.trackId);

        if (! source.isPlayer)
            everyNonPlayer.add (source.trackId);
    }

    if (canonical.isEmpty())
    {
        juce::StringArray nothing;
        nothing.add (kListenNothing);
        return nothing;
    }

    if (canonical == everyNonPlayer)
        return {};

    return canonical;
}

juce::StringArray listensToFor (ListenPreset preset, const juce::Array<ListenSource>& sources)
{
    if (preset == ListenPreset::everythingElse)
        return {};

    if (preset == ListenPreset::nothing)
    {
        juce::StringArray nothing;
        nothing.add (kListenNothing);
        return nothing;
    }

    juce::StringArray ids;

    for (const auto& source : sources)
    {
        if (source.isPlayer)
            continue;

        if (preset == ListenPreset::recordedOnly && ! source.isLive)
            ids.add (source.trackId);
        else if (preset == ListenPreset::liveOnly && source.isLive)
            ids.add (source.trackId);
    }

    return ids;
}

juce::String listenPresetLabel (const juce::Array<ListenSource>& sources,
                                const juce::StringArray& listensTo)
{
    if (listensTo.isEmpty())
        return "Everything else";

    if (listensTo == listensToFor (ListenPreset::nothing, sources))
        return "Nothing";

    if (listensTo == listensToFor (ListenPreset::recordedOnly, sources))
        return "Recorded tracks";

    if (listensTo == listensToFor (ListenPreset::liveOnly, sources))
        return "Live inputs";

    return "Custom";
}

juce::String listenFootnote (bool liveSourceOn, double roundTripMs, bool evenOutLevel)
{
    const juce::String levelSentence = evenOutLevel ? "Level into the model is set for you."
                                                    : "Players hear your level as it is.";

    if (! liveSourceOn)
        return levelSentence;

    return juce::String ("Live mic round trip ")
         + juce::String (juce::roundToInt (roundTripMs)) + " ms, compensated. "
         + levelSentence;
}

//==================================================================================================
juce::Array<TakeRow> takeRows (const juce::Array<TakeFacts>& takes)
{
    auto newestFirst = takes;
    std::sort (newestFirst.begin(), newestFirst.end(),
               [] (const TakeFacts& a, const TakeFacts& b) { return a.number > b.number; });

    juce::Array<TakeRow> rows;

    for (const auto& take : newestFirst)
    {
        TakeRow row;
        row.title = juce::String ("Take ") + juce::String (take.number);

        if (take.capturing)
        {
            row.glyph = liveGlyph();
            row.note = "capturing";
            row.tone = Tone::recording;
        }
        else if (take.inComp)
        {
            row.glyph = inCompGlyph();
            row.note = "in the comp";
        }
        else
        {
            row.glyph = offGlyph();

            if (take.sectionName.isNotEmpty())
                row.note = juce::String ("kept, ") + take.sectionName.toLowerCase();
        }

        rows.add (row);
    }

    return rows;
}

juce::String takesTitle (bool cycling, const juce::String& sectionName, int firstBar, int lastBar)
{
    if (! cycling)
        return "Takes";

    auto title = juce::String ("Takes") + separator();

    if (sectionName.isNotEmpty())
        title += sectionName.toLowerCase() + " ";

    title += "cycle, bars " + juce::String (firstBar) + enDash() + juce::String (lastBar);
    return title;
}

//==================================================================================================
juce::Array<PresetGroup> presetGroups()
{
    static const char* const familyOrder[] {
        "Bass", "Drums", "Percussion", "Keys", "Guitar",
        "Horns", "Synth", "Mallets", "World",
    };

    const auto* presets = KomitesPresets::all();
    const auto count = KomitesPresets::count();

    juce::Array<PresetGroup> groups;

    for (const auto* family : familyOrder)
    {
        PresetGroup group;
        group.family = family;

        for (int i = 0; i < count; ++i)
            if (juce::String (presets[i].family) == family)
                group.presets.add (&presets[i]);

        if (! group.presets.isEmpty())
            groups.add (group);
    }

    return groups;
}

juce::String auditionLine (const KomitesPreset& preset)
{
    return juce::String (preset.label) + separator() + preset.prompt;
}

std::optional<juce::File> previewFile (const juce::File& previewDir, const KomitesPreset& preset)
{
    const auto file = previewDir.getChildFile (juce::String (preset.id) + ".wav");

    if (file.existsAsFile())
        return file;

    return std::nullopt;
}

//==================================================================================================
std::optional<Knob> knobForController (int controllerNumber)
{
    if (controllerNumber < 21 || controllerNumber > 28)
        return std::nullopt;

    return static_cast<Knob> (controllerNumber - 21);
}

bool applyKnob (KomitesController::PlayerState& state, Knob knob, int controllerValue)
{
    const auto percent = static_cast<float> (juce::jlimit (0, 127, controllerValue)) / 127.0f * 100.0f;

    switch (knob)
    {
        case Knob::follow:
            setValue (state, Control::follow, fromPercent (Control::follow, percent));
            return true;

        case Knob::style:
            setValue (state, Control::style, fromPercent (Control::style, percent));
            return true;

        case Knob::variation:
            setValue (state, Control::variation, fromPercent (Control::variation, percent));
            return true;

        case Knob::roleStrength:
            setValue (state, Control::roleStrength, fromPercent (Control::roleStrength, percent));
            return true;

        case Knob::mirror:
            setValue (state, Control::mirror, fromPercent (Control::mirror, percent));
            return true;

        case Knob::blend:
        case Knob::volume:
        case Knob::send:
            return false;
    }

    return false;
}

bool isKeepLastPassKey (const juce::KeyPress& key)
{
    const auto code = key.getKeyCode();
    const auto mods = key.getModifiers();

    return (code == 'R' || code == 'r')
        && mods.isShiftDown()
        && ! mods.isCtrlDown()
        && ! mods.isAltDown()
        && ! mods.isCommandDown();
}

//==================================================================================================
std::array<SettingsField, 6> settingsFields (const KomitesEngineService::Settings& settings)
{
    const auto make = [] (const char* id, const char* label, const juce::File& file, bool isFolder)
    {
        SettingsField field;
        field.id = id;
        field.label = label;
        field.value = file.getFullPathName();
        field.ok = file.exists();
        field.isFolder = isFolder;
        return field;
    };

    return {{
        make ("pythonExe", "Python program", settings.pythonExe, false),
        make ("serverScript", "Engine script", settings.serverScript, false),
        make ("portDir", "Magenta RealTime folder", settings.portDir, true),
        make ("modelDir", "Model folder", settings.modelDir, true),
        make ("musicCocaDir", "MusicCoCa folder", settings.musicCocaDir, true),
        make ("cacheDir", "Cache folder", settings.cacheDir, true),
    }};
}

juce::String checkResultLine (bool ok, double startSeconds, float frameMs, std::uint64_t vramBytes,
                              const juce::String& message)
{
    if (! ok)
        return juce::String ("Could not start: ") + message;

    const auto gigabytes = static_cast<double> (vramBytes) / (1024.0 * 1024.0 * 1024.0);

    return juce::String ("Started in ") + juce::String (startSeconds, 1) + " s" + separator()
         + juce::String (juce::roundToInt (frameMs)) + " ms a frame" + separator()
         + juce::String (gigabytes, 1) + " GB";
}

} // namespace kantus::komites::ui
