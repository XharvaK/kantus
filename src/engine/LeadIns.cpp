#include "engine/LeadIns.h"

#include "engine/MarkerController.h"
#include "engine/TempoGrid.h"
#include "engine/UndoScope.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace kantus {

namespace {

const juce::Identifier kLevelProp { "kantusLeadLevel" };
const juce::Identifier kThroughProp { "kantusLeadThrough" };

constexpr double kBeatEps = 1.0e-4;
constexpr double kShortestPartSeconds = 0.1;     // anything shorter is a click, not a lead-in
constexpr double kFastestStrokesSeconds = 0.055; // a roll is no faster than two hands

const juce::Identifier& beatsProp(LeadInPart part)
{
    static const std::array<juce::Identifier, 5> props { "kantusLeadStop", "kantusLeadRoll", "kantusLeadSweep",
                                                         "kantusLeadSwell", "kantusLeadTape" };
    return props[static_cast<std::size_t>(part)];
}

double cleanBeats(const juce::var& stored)
{
    const double beats = stored.isVoid() ? 0.0 : static_cast<double>(stored);
    return std::isfinite(beats) && beats > kBeatEps ? std::min(beats, LeadIns::kLongestBeats) : 0.0;
}

double cleanLevel(double db)
{
    return std::isfinite(db) ? juce::jlimit(-24.0, 12.0, db) : 0.0;
}

LeadIn readFrom(const te::MarkerClip& marker)
{
    LeadIn leadIn;
    for (const auto part : kLeadInParts)
        leadIn[part] = cleanBeats(marker.state.getProperty(beatsProp(part)));
    leadIn.levelDb = cleanLevel(static_cast<double>(marker.state.getProperty(kLevelProp, 0.0)));

    for (const auto& id : juce::StringArray::fromTokens(marker.state.getProperty(kThroughProp).toString(), " ", {}))
        if (const auto item = te::EditItemID::fromString(id); item.isValid())
            leadIn.playsThrough.push_back(item);
    return leadIn;
}

double startBeatOf(const te::Edit& edit, const te::MarkerClip& marker)
{
    return edit.tempoSequence.toBeats(marker.getPosition().getStart()).inBeats();
}

const te::MarkerClip* findSection(const te::Edit& edit, int markerId)
{
    const auto* marker = MarkerController::findMarker(edit, markerId);
    return marker != nullptr && MarkerController::kindOf(*marker) == MarkerController::Kind::section ? marker : nullptr;
}

/** In a bar of eighths felt in threes, such as 6/8, a beat to stop on is three of them. */
bool isFeltInThrees(const te::Edit& edit, const te::MarkerClip& section)
{
    const auto before = juce::jmax(0.0, startBeatOf(edit, section) - 0.01);
    const auto& signature = edit.tempoSequence.getTimeSigAt(te::BeatPosition::fromBeats(before));
    return signature.denominator >= 8 && signature.numerator > 3 && signature.numerator % 3 == 0;
}

/** How far apart the strokes are: a roll doubles its speed as the section comes nearer. */
double strokeStep(double beat, double from, double length)
{
    const double passed = (beat - from) / length;
    const double slowest = length >= 7.5 ? 1.0 : length >= 2.5 ? 0.5 : 0.25;
    if (passed < 0.5 - kBeatEps)
        return slowest;
    if (passed < 0.75 - kBeatEps)
        return std::max(0.25, slowest * 0.5);
    const double lastPart = std::min(length * 0.125, 2.0);
    return beat < from + length - lastPart - kBeatEps ? 0.25 : 0.125;
}

std::vector<LeadIns::Stroke> layOutRoll(const te::Edit& edit, double from, double target, double end)
{
    const auto secondsAt = [&edit](double beat) {
        return edit.tempoSequence.toTime(te::BeatPosition::fromBeats(beat)).inSeconds();
    };

    std::vector<LeadIns::Stroke> strokes;
    const double length = target - from;
    const double lastSecond = secondsAt(end) - 0.04;

    for (double beat = from; beat < end - kBeatEps && strokes.size() < 4096;) {
        const double seconds = secondsAt(beat);
        if (seconds > lastSecond)
            break;

        const double passed = (beat - from) / length;
        const double place = beat - std::floor(beat + kBeatEps);
        const double accent = place < 0.01 ? 0.08 : std::abs(place - 0.5) < 0.01 ? 0.02 : -0.04;
        strokes.push_back({ seconds, juce::jlimit(0.0, 1.0, std::pow(passed, 1.3) + accent) });

        double step = strokeStep(beat, from, length);
        while (step < 1.0 && secondsAt(beat + step) - seconds < kFastestStrokesSeconds)
            step *= 2.0;
        beat += step;
    }
    return strokes;
}

juce::String joinWords(const juce::StringArray& words)
{
    if (words.size() < 2)
        return words.joinIntoString({});
    return words.joinIntoString(", ", 0, words.size() - 1) + " and " + words[words.size() - 1];
}

} // namespace

//==============================================================================
bool LeadIn::isEmpty() const noexcept
{
    return std::none_of(beats.begin(), beats.end(), [](double length) { return length > 0.0; });
}

LeadIn LeadIns::get(const te::Edit& edit, int markerId)
{
    const auto* section = findSection(edit, markerId);
    return section != nullptr ? readFrom(*section) : LeadIn {};
}

bool LeadIns::hasAny(const te::Edit& edit)
{
    for (const auto& section : MarkerController::getSectionMarkers(edit))
        if (! get(edit, section.markerId).isEmpty())
            return true;
    return false;
}

juce::String LeadIns::whyNot(const te::Edit& edit, int markerId)
{
    const auto* section = findSection(edit, markerId);
    if (section == nullptr)
        return "That section no longer exists.";
    if (startBeatOf(edit, *section) <= kBeatEps)
        return "The song starts with " + section->getName() + ", so nothing can lead into it.";
    return {};
}

LeadIns::Result LeadIns::set(te::Edit& edit, int markerId, const LeadIn& leadIn)
{
    auto* section = const_cast<te::MarkerClip*>(findSection(edit, markerId));
    if (section == nullptr)
        return { false, "noSuchSection", "That section no longer exists." };
    if (edit.getTransport().isRecording())
        return { false, "recording", "Stop recording first." };
    if (! leadIn.isEmpty())
        if (const auto reason = whyNot(edit, markerId); reason.isNotEmpty())
            return { false, "startsTheSong", reason };

    auto wanted = leadIn;
    for (auto& beats : wanted.beats)
        beats = cleanBeats(beats);
    wanted.levelDb = cleanLevel(wanted.levelDb);
    if (wanted.isEmpty())
        wanted = {};
    if (wanted == readFrom(*section))
        return { true, {}, {} };

    undo::beginTransaction(edit, wanted.isEmpty() ? "Remove Lead-In" : "Lead-In");
    auto& um = edit.getUndoManager();
    auto& state = section->state;

    for (const auto part : kLeadInParts) {
        if (wanted.has(part))
            state.setProperty(beatsProp(part), wanted[part], &um);
        else
            state.removeProperty(beatsProp(part), &um);
    }

    if (juce::exactlyEqual(wanted.levelDb, 0.0))
        state.removeProperty(kLevelProp, &um);
    else
        state.setProperty(kLevelProp, wanted.levelDb, &um);

    juce::StringArray through;
    for (const auto& id : wanted.playsThrough)
        through.addIfNotAlreadyThere(id.toString());
    if (through.isEmpty())
        state.removeProperty(kThroughProp, &um);
    else
        state.setProperty(kThroughProp, through.joinIntoString(" "), &um);

    return { true, {}, {} };
}

//==============================================================================
double LeadIns::barBeatsBefore(const te::Edit& edit, int markerId)
{
    const auto* section = findSection(edit, markerId);
    if (section == nullptr)
        return 4.0;
    const int bar = tempoGrid::barNumberForBeat(edit.tempoSequence, juce::jmax(0.0, startBeatOf(edit, *section) - 0.01));
    const double length = tempoGrid::beatForBarNumber(edit.tempoSequence, bar + 1) - tempoGrid::beatForBarNumber(edit.tempoSequence, bar);
    return length > kBeatEps ? length : 4.0;
}

double LeadIns::usualBeats(const te::Edit& edit, int markerId, LeadInPart part)
{
    const auto* section = findSection(edit, markerId);
    const bool threes = section != nullptr && isFeltInThrees(edit, *section);
    switch (part) {
        case LeadInPart::stop: return threes ? 3.0 : 1.0;
        case LeadInPart::tape: return threes ? 3.0 : 2.0;
        case LeadInPart::roll:
        case LeadInPart::sweep:
        case LeadInPart::swell: break;
    }
    return 2.0 * barBeatsBefore(edit, markerId);
}

std::vector<double> LeadIns::lengthsFor(const te::Edit& edit, int markerId, LeadInPart part)
{
    const double bar = barBeatsBefore(edit, markerId);
    const auto* section = findSection(edit, markerId);
    const bool threes = section != nullptr && isFeltInThrees(edit, *section);

    std::vector<double> lengths;
    if (part == LeadInPart::stop || part == LeadInPart::tape)
        lengths = threes ? std::vector<double> { 3.0, bar } : std::vector<double> { 1.0, 2.0, bar };
    else
        lengths = { bar, 2.0 * bar, 4.0 * bar, 8.0 * bar };

    std::sort(lengths.begin(), lengths.end());
    lengths.erase(std::unique(lengths.begin(), lengths.end(), [](double a, double b) { return std::abs(a - b) < kBeatEps; }),
                  lengths.end());
    std::erase_if(lengths, [](double length) { return length > kLongestBeats; });
    return lengths;
}

LeadIn LeadIns::buildUp(const te::Edit& edit, int markerId, double beats)
{
    LeadIn leadIn;
    for (const auto part : { LeadInPart::roll, LeadInPart::sweep, LeadInPart::swell })
        leadIn[part] = beats > 0.0 ? beats : usualBeats(edit, markerId, part);
    return leadIn;
}

bool LeadIns::isBuildUp(const LeadIn& leadIn)
{
    return leadIn.has(LeadInPart::roll) && leadIn.has(LeadInPart::sweep) && leadIn.has(LeadInPart::swell);
}

//==============================================================================
juce::String LeadIns::nameOf(LeadInPart part)
{
    switch (part) {
        case LeadInPart::stop: return "Stop";
        case LeadInPart::roll: return "Snare Roll";
        case LeadInPart::sweep: return "Filter Sweep";
        case LeadInPart::swell: return "Cymbal Swell";
        case LeadInPart::tape: return "Tape Stop";
    }
    return {};
}

juce::String LeadIns::idOf(LeadInPart part)
{
    switch (part) {
        case LeadInPart::stop: return "stop";
        case LeadInPart::roll: return "roll";
        case LeadInPart::sweep: return "sweep";
        case LeadInPart::swell: return "swell";
        case LeadInPart::tape: return "tape";
    }
    return {};
}

juce::String LeadIns::lengthInWords(const te::Edit& edit, int markerId, double beats)
{
    const double bars = beats / barBeatsBefore(edit, markerId);
    const auto counted = [](double count, const char* word) {
        const bool whole = std::abs(count - std::round(count)) < kBeatEps;
        return (whole ? juce::String(juce::roundToInt(count)) : juce::String(count, 2)) + " " + word
               + (std::abs(count - 1.0) < kBeatEps ? "" : "s");
    };
    if (bars > 1.0 - kBeatEps && std::abs(bars - std::round(bars)) < kBeatEps)
        return counted(bars, "bar");
    return std::abs(beats - 0.5) < kBeatEps ? juce::String("half a beat") : counted(beats, "beat");
}

juce::String LeadIns::describe(const te::Edit& edit, int markerId)
{
    return describe(edit, markerId, get(edit, markerId));
}

juce::String LeadIns::describe(const te::Edit& edit, int markerId, const LeadIn& leadIn)
{
    if (leadIn.isEmpty())
        return {};

    juce::StringArray pieces;
    auto left = leadIn;
    for (const auto part : { LeadInPart::roll, LeadInPart::sweep, LeadInPart::swell, LeadInPart::tape }) {
        const double beats = left[part];
        if (! (beats > 0.0))
            continue;
        juce::StringArray together;
        for (const auto other : { LeadInPart::roll, LeadInPart::sweep, LeadInPart::swell, LeadInPart::tape })
            if (std::abs(left[other] - beats) < kBeatEps) {
                together.add(nameOf(other).toLowerCase());
                left[other] = 0.0;
            }
        pieces.add(joinWords(together) + " over " + lengthInWords(edit, markerId, beats));
    }

    auto text = pieces.joinIntoString(", ");
    if (leadIn.has(LeadInPart::stop))
        text << (text.isEmpty() ? "stop for " : ", then a stop for ")
             << lengthInWords(edit, markerId, leadIn[LeadInPart::stop]);

    juce::StringArray through;
    for (const auto& id : leadIn.playsThrough)
        if (const auto* track = te::findTrackForID(edit, id))
            through.add(track->getName());
    // "Bass plays on", but "Vocals play on".
    const bool one = through.size() == 1 && (! through[0].endsWithIgnoreCase("s") || through[0].endsWithIgnoreCase("ss"));
    if (! through.isEmpty())
        text << ", while " << joinWords(through) << (one ? " plays on" : " play on");

    return text.substring(0, 1).toUpperCase() + text.substring(1);
}

//==============================================================================
double LeadIns::Place::from() const noexcept
{
    double first = end();
    for (const double start : { roll, sweep, swell, tape })
        if (start >= 0.0)
            first = std::min(first, start);
    return first;
}

std::vector<LeadIns::Place> LeadIns::places(const te::Edit& edit)
{
    const auto secondsAt = [&edit](double beat) {
        return edit.tempoSequence.toTime(te::BeatPosition::fromBeats(beat)).inSeconds();
    };

    std::vector<Place> found;
    double floorBeat = 0.0;

    for (const auto& info : MarkerController::getSectionMarkers(edit)) {
        Place place;
        place.markerId = info.markerId;
        place.leadIn = get(edit, info.markerId);
        const auto& leadIn = place.leadIn;
        const double target = place.target = info.startBeat;
        if (leadIn.isEmpty() || target <= floorBeat + kBeatEps)
            continue;

        const double stopBeats = leadIn[LeadInPart::stop];
        const double end = stopBeats > 0.0 ? std::max(floorBeat, target - stopBeats) : target;
        if (stopBeats > 0.0)
            place.stop = end;

        // Two bars of roll with a stop on the last beat are two bars together. A part no longer than
        // the stop comes before it instead.
        const auto startOf = [&](LeadInPart part) {
            const double beats = leadIn[part];
            const double start = std::max(floorBeat, (beats > stopBeats + kBeatEps ? target : end) - beats);
            return beats > 0.0 && secondsAt(end) - secondsAt(start) >= kShortestPartSeconds ? start : -1.0;
        };

        place.roll = startOf(LeadInPart::roll);
        place.sweep = startOf(LeadInPart::sweep);
        place.swell = startOf(LeadInPart::swell);
        place.tape = startOf(LeadInPart::tape);

        found.push_back(std::move(place));
        floorBeat = target;
    }
    return found;
}

std::vector<LeadIns::Layout> LeadIns::layOut(const te::Edit& edit, bool withRolls)
{
    const auto secondsAt = [&edit](double beat) {
        return beat >= 0.0 ? edit.tempoSequence.toTime(te::BeatPosition::fromBeats(beat)).inSeconds() : -1.0;
    };

    std::vector<Layout> layouts;
    for (const auto& place : places(edit)) {
        Layout layout;
        layout.target = secondsAt(place.target);
        layout.stop = secondsAt(place.stop);
        layout.sweep = secondsAt(place.sweep);
        layout.tape = secondsAt(place.tape);
        layout.swell = secondsAt(place.swell);
        layout.levelDb = place.leadIn.levelDb;
        layout.playsThrough = place.leadIn.playsThrough;
        if (withRolls && place.roll >= 0.0) {
            const bool inOneWithTheStop = place.leadIn[LeadInPart::roll] > place.leadIn[LeadInPart::stop] + kBeatEps;
            layout.roll = layOutRoll(edit, place.roll, inOneWithTheStop ? place.target : place.end(), place.end());
        }
        layouts.push_back(std::move(layout));
    }
    return layouts;
}

//==============================================================================
LeadInWatcher::LeadInWatcher(te::Edit& editToWatch)
    : edit(te::makeSafeRef(editToWatch)), state(editToWatch.state), played(LeadIns::layOut(editToWatch))
{
    state.addListener(this);
}

LeadInWatcher::~LeadInWatcher()
{
    cancelPendingUpdate();
    state.removeListener(this);
}

void LeadInWatcher::look(const juce::ValueTree& changed)
{
    if (changed.hasType(te::IDs::MARKERCLIP) || changed.hasType(te::IDs::TEMPO) || changed.hasType(te::IDs::TIMESIG))
        triggerAsyncUpdate();
}

void LeadInWatcher::handleAsyncUpdate()
{
    if (edit == nullptr)
        return;
    auto now = LeadIns::layOut(*edit);
    if (now == played)
        return;
    played = std::move(now);
    edit->restartPlayback();
}

} // namespace kantus
