#include "dsp/MidiFxPlugins.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

constexpr double kMidiSampleRateFallback = 48000.0;

const double kArpRateBeats[] = {
    1.0,              // 1/4
    2.0 / 3.0,        // 1/4T
    0.5,              // 1/8
    1.0 / 3.0,        // 1/8T
    0.75,             // 1/8D
    0.25,             // 1/16
    1.0 / 6.0,        // 1/16T
    0.375,            // 1/16D
    0.125,            // 1/32
    1.0 / 12.0,       // 1/32T
    3.0 / 16.0        // 1/32D
};

/** Semitone intervals of the transposer scales, aligned with getScaleNames(). */
const int kScalePatterns[KantusMidiTransposerPlugin::kNumScales][7] = {
    { 0, 2, 4, 5, 7, 9, 11 },   // Major
    { 0, 2, 3, 5, 7, 8, 10 },   // Natural Minor
    { 0, 2, 3, 5, 7, 9, 10 },   // Dorian
    { 0, 2, 4, 5, 7, 9, 10 },   // Mixolydian
    { 0, 3, 5, 7, 10 },         // Minor Pentatonic
    { 0, 2, 4, 7, 9 },          // Major Pentatonic
    { 0, 2, 4, 5, 7, 9, 11 }    // reserved (Major) - index 0 is Off
};

const int kScaleToneCounts[KantusMidiTransposerPlugin::kNumScales] = { 7, 7, 7, 7, 5, 5, 7 };

struct VoicingDef {
    int count = 1;
    int intervals[6] = { 0, 0, 0, 0, 0, 0 };
};

const VoicingDef kVoicings[KantusChordTriggerPlugin::kNumVoicings] = {
    { 1, { 0 } },                     // Off
    { 3, { 0, 4, 7 } },               // Major
    { 3, { 0, 3, 7 } },               // Minor
    { 4, { 0, 4, 7, 11 } },           // Maj7
    { 4, { 0, 3, 7, 10 } },           // Min7
    { 4, { 0, 4, 7, 10 } },           // Dom7
    { 5, { 0, 3, 7, 10, 14 } },       // Neo-Soul Min9
    { 5, { 0, 4, 7, 11, 14 } },       // Maj9
    { 5, { 0, 7, 12, 16, 19 } },      // Gospel Spread
    { 3, { 0, 2, 7 } },               // Sus2
    { 3, { 0, 5, 7 } },               // Sus4
    { 3, { 0, 7, 12 } },              // Power 5th
    { 2, { 0, 12 } }                  // Octave Double
};

const int kMajorScale[] = { 0, 2, 4, 5, 7, 9, 11 };

juce::StringArray noteNamesC()
{
    return { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
}

} // namespace

//==============================================================================
// KantusMidiFxBase
//==============================================================================
void KantusMidiFxBase::initialise(const te::PluginInitialisationInfo& info)
{
    midiSampleRate = (std::isfinite(info.sampleRate) && info.sampleRate >= 8000.0)
                         ? info.sampleRate
                         : kMidiSampleRateFallback;
    midiBlockSize = juce::jmax(32, info.blockSizeSamples);
}

void KantusMidiFxBase::deinitialise()
{
}

void KantusMidiFxBase::applyToBuffer(const te::PluginRenderContext& fc)
{
    if (! isEnabled())
        return;

    juce::ScopedNoDenormals noDenormals;

    auto* midi = fc.bufferForMidiMessages;

    if (midi == nullptr || midiSampleRate <= 0.0)
        return;

    const int numSamples = juce::jmax(1, fc.bufferNumSamples);
    processMidiBuffer(*midi, numSamples, static_cast<double>(numSamples) / midiSampleRate);
}

void KantusMidiFxBase::flushPluginStateToValueTree()
{
    te::Plugin::flushPluginStateToValueTree();
}

void KantusMidiFxBase::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    // Each MIDI effect restores its own cached parameters; the base has none.
    juce::ignoreUnused(v);
}

//==============================================================================
// KantusArpeggiatorPlugin
//==============================================================================
const char* KantusArpeggiatorPlugin::xmlTypeName = "kantusArpeggiator";

juce::ValueTree KantusArpeggiatorPlugin::create()
{
    return te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
}

juce::StringArray KantusArpeggiatorPlugin::getModeNames()
{
    return { "Up", "Down", "Up & Down", "Played Order", "Random", "Chord Repeat" };
}

juce::StringArray KantusArpeggiatorPlugin::getRateNames()
{
    return { "1/4", "1/4T", "1/8", "1/8T", "1/8D", "1/16", "1/16T", "1/16D",
             "1/32", "1/32T", "1/32D" };
}

juce::StringArray KantusArpeggiatorPlugin::getVelocityModeNames()
{
    return { "As Played", "Fixed" };
}

KantusArpeggiatorPlugin::KantusArpeggiatorPlugin(te::PluginCreationInfo info)
    : KantusMidiFxBase(info)
{
    auto* um = getUndoManager();

    const auto modeToString = [](float value) {
        return getModeNames()[juce::jlimit(0, kNumModes - 1, juce::roundToInt(value))];
    };
    const auto modeFromString = [](const juce::String& text) {
        const int index = getModeNames().indexOf(text.trim(), true);
        return static_cast<float>(index >= 0 ? index : 0);
    };
    const auto rateToString = [](float value) {
        return getRateNames()[juce::jlimit(0, kNumRates - 1, juce::roundToInt(value))];
    };
    const auto rateFromString = [](const juce::String& text) {
        const int index = getRateNames().indexOf(text.trim(), true);
        return static_cast<float>(index >= 0 ? index : 0);
    };
    const auto velocityToString = [](float value) {
        return getVelocityModeNames()[juce::jlimit(0, 1, juce::roundToInt(value))];
    };
    const auto velocityFromString = [](const juce::String& text) {
        return text.containsIgnoreCase("fixed") ? 1.0f : 0.0f;
    };
    const auto formatPercent = [](float value) { return juce::String(juce::roundToInt(value)) + " %"; };
    const auto formatOnOff = [](float value) { return value >= 0.5f ? juce::String("Latched")
                                                                     : juce::String("Off"); };

    modeValue.referTo(state, juce::Identifier("mode"), um, 0.0f);
    modeParam = addParam("mode", "Mode", juce::NormalisableRange<float> { 0.0f, 5.0f, 1.0f },
                         modeToString, modeFromString);
    modeParam->attachToCurrentValue(modeValue);

    rateValue.referTo(state, juce::Identifier("rate"), um, 5.0f);
    rateParam = addParam("rate", "Rate", juce::NormalisableRange<float> { 0.0f, 10.0f, 1.0f },
                         rateToString, rateFromString);
    rateParam->attachToCurrentValue(rateValue);

    octaveRangeValue.referTo(state, juce::Identifier("octaveRange"), um, 1.0f);
    octaveRangeParam = addParam("octaveRange", "Octave Range", juce::NormalisableRange<float> { 1.0f, 4.0f, 1.0f },
                                [](float value) { return juce::String(juce::roundToInt(value)); },
                                [](const juce::String& text) { return juce::jlimit(1.0f, 4.0f, text.getFloatValue()); });
    octaveRangeParam->attachToCurrentValue(octaveRangeValue);

    gateValue.referTo(state, juce::Identifier("gatePct"), um, 80.0f);
    gateParam = addParam("gatePct", "Gate", juce::NormalisableRange<float> { 10.0f, 110.0f, 1.0f },
                         formatPercent,
                         [](const juce::String& text) { return juce::jlimit(10.0f, 110.0f, text.getFloatValue()); });
    gateParam->attachToCurrentValue(gateValue);

    swingValue.referTo(state, juce::Identifier("swingPct"), um, 50.0f);
    swingParam = addParam("swingPct", "Swing", juce::NormalisableRange<float> { 50.0f, 75.0f, 1.0f },
                          formatPercent,
                          [](const juce::String& text) { return juce::jlimit(50.0f, 75.0f, text.getFloatValue()); });
    swingParam->attachToCurrentValue(swingValue);

    velocityModeValue.referTo(state, juce::Identifier("velocityMode"), um, 0.0f);
    velocityModeParam = addParam("velocityMode", "Velocity", juce::NormalisableRange<float> { 0.0f, 1.0f, 1.0f },
                                 velocityToString, velocityFromString);
    velocityModeParam->attachToCurrentValue(velocityModeValue);

    fixedVelocityValue.referTo(state, juce::Identifier("fixedVelocity"), um, 100.0f);
    fixedVelocityParam = addParam("fixedVelocity", "Fixed Velocity",
                                  juce::NormalisableRange<float> { 1.0f, 127.0f, 1.0f },
                                  [](float value) { return juce::String(juce::roundToInt(value)); },
                                  [](const juce::String& text) { return juce::jlimit(1.0f, 127.0f, text.getFloatValue()); });
    fixedVelocityParam->attachToCurrentValue(fixedVelocityValue);

    latchValue.referTo(state, juce::Identifier("latch"), um, 0.0f);
    latchParam = addParam("latch", "Latch", juce::NormalisableRange<float> { 0.0f, 1.0f, 1.0f },
                          formatOnOff,
                          [](const juce::String& text) { return text.containsIgnoreCase("latch") ? 1.0f : 0.0f; });
    latchParam->attachToCurrentValue(latchValue);
}

KantusArpeggiatorPlugin::~KantusArpeggiatorPlugin()
{
    notifyListenersOfDeletion();
}

void KantusArpeggiatorPlugin::setTempoBpm(double bpm) noexcept
{
    tempoBpm.store(std::isfinite(bpm) && bpm > 0.0 ? juce::jlimit(20.0, 300.0, bpm) : 120.0,
                   std::memory_order_relaxed);
}

void KantusArpeggiatorPlugin::applyToBuffer(const te::PluginRenderContext& fc)
{
    // The arp rate is always tempo-synced, so the edit tempo is read here, inside the
    // render call, and never from the message thread.
    if (isEnabled())
        setTempoBpm(editTempoBpmAt(fc));

    KantusMidiFxBase::applyToBuffer(fc);
}

void KantusArpeggiatorPlugin::reset()
{
    clearHeldNotes();
    pendingCount = 0;
    stepIndex = 0;
    octaveStep = 0;
    bounceForward = true;
    swingStepParity = 0;
    samplesToNextStep = 0.0;
}

void KantusArpeggiatorPlugin::midiPanic()
{
    reset();
}

void KantusArpeggiatorPlugin::flushPluginStateToValueTree()
{
    KantusMidiFxBase::flushPluginStateToValueTree();
}

void KantusArpeggiatorPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v, modeValue, rateValue, octaveRangeValue, gateValue, swingValue,
                                     velocityModeValue, fixedVelocityValue, latchValue);

    for (auto* parameter : getAutomatableParameters())
        parameter->updateFromAttachedValue();
}

//==============================================================================
int KantusArpeggiatorPlugin::findHeldIndex(int note, int channel) const noexcept
{
    for (int i = 0; i < heldCount; ++i)
        if (held[static_cast<std::size_t>(i)].note == note
            && held[static_cast<std::size_t>(i)].channel == channel)
            return i;

    return -1;
}

bool KantusArpeggiatorPlugin::isHeld(int note, int channel) const noexcept
{
    return findHeldIndex(note, channel) >= 0;
}

void KantusArpeggiatorPlugin::addHeldNote(int note, float velocity, int channel) noexcept
{
    const int existing = findHeldIndex(note, channel);

    if (existing >= 0) {
        held[static_cast<std::size_t>(existing)].velocity = velocity;
        return;
    }

    if (heldCount >= kMaxHeldNotes)
        return;

    auto& entry = held[static_cast<std::size_t>(heldCount++)];
    entry.note = note;
    entry.velocity = velocity;
    entry.channel = channel;
    entry.order = orderCounter++;
}

void KantusArpeggiatorPlugin::removeHeldNote(int note, int channel) noexcept
{
    const int index = findHeldIndex(note, channel);

    if (index < 0)
        return;

    for (int i = index; i + 1 < heldCount; ++i)
        held[static_cast<std::size_t>(i)] = held[static_cast<std::size_t>(i + 1)];

    --heldCount;
}

void KantusArpeggiatorPlugin::advanceCounters(double samples) noexcept
{
    samplesToNextStep -= samples;

    for (int i = 0; i < pendingCount; ++i)
        pendingOffs[static_cast<std::size_t>(i)].samplesUntil -= samples;
}

void KantusArpeggiatorPlugin::scheduleNoteOff(te::MidiMessageArray& midi, int note, int velocity, int channel,
                                             double timeSeconds, double gateSamples) noexcept
{
    juce::ignoreUnused(velocity, midi, timeSeconds);

    if (pendingCount >= kMaxPendingOffs)
        return;

    auto& entry = pendingOffs[static_cast<std::size_t>(pendingCount++)];
    entry.note = note;
    entry.channel = channel;
    entry.samplesUntil = juce::jmax(1.0, gateSamples);
}

void KantusArpeggiatorPlugin::releasePending(te::MidiMessageArray& midi, int index, double timeSeconds) noexcept
{
    if (index < 0 || index >= pendingCount)
        return;

    const auto& entry = pendingOffs[static_cast<std::size_t>(index)];
    midi.addMidiMessage(juce::MidiMessage::noteOff(entry.channel, entry.note), timeSeconds, {});

    for (int i = index; i + 1 < pendingCount; ++i)
        pendingOffs[static_cast<std::size_t>(i)] = pendingOffs[static_cast<std::size_t>(i + 1)];

    --pendingCount;
}

void KantusArpeggiatorPlugin::releaseAllNotes(te::MidiMessageArray* midi, double timeSeconds)
{
    if (midi != nullptr)
        for (int i = 0; i < pendingCount; ++i) {
            const auto& entry = pendingOffs[static_cast<std::size_t>(i)];
            midi->addMidiMessage(juce::MidiMessage::noteOff(entry.channel, entry.note), timeSeconds, {});
        }

    pendingCount = 0;
    heldCount = 0;
    physicalHeldCount = 0;
}

void KantusArpeggiatorPlugin::triggerStep(te::MidiMessageArray& midi, double timeSeconds, int mode,
                                          int octaveRange, double stepSamples, float gatePct,
                                          int velocityMode, int fixedVelocity) noexcept
{
    if (heldCount == 0)
        return;

    const double gateSamples = stepSamples * juce::jlimit(10.0, 110.0, static_cast<double>(gatePct)) / 100.0;
    const int total = heldCount * juce::jlimit(1, 4, octaveRange);

    if (mode == 5) {
        for (int i = 0; i < heldCount; ++i) {
            const auto& source = held[static_cast<std::size_t>(i)];
            const int velocity = velocityMode == 0
                                     ? juce::jlimit(1, 127, juce::roundToInt(source.velocity * 127.0f))
                                     : fixedVelocity;
            midi.addMidiMessage(juce::MidiMessage::noteOn(source.channel, source.note,
                                                          static_cast<juce::uint8>(velocity)),
                                timeSeconds, {});
            scheduleNoteOff(midi, source.note, velocity, source.channel, timeSeconds, gateSamples);
        }

        return;
    }

    int orderedIndex = 0;
    int octave = 0;

    // Up, Down and Up & Down follow MIDI pitch. The order table lives on the stack, so the
    // audio thread never allocates. Equal pitches keep channel, then key-down order.
    std::array<int, kMaxHeldNotes> pitchOrder {};

    for (int i = 0; i < heldCount; ++i)
        pitchOrder[static_cast<std::size_t>(i)] = i;

    for (int i = 1; i < heldCount; ++i)
        for (int j = i; j > 0; --j) {
            const auto& current = held[static_cast<std::size_t>(pitchOrder[static_cast<std::size_t>(j)])];
            const auto& previous = held[static_cast<std::size_t>(pitchOrder[static_cast<std::size_t>(j - 1)])];

            if (current.note > previous.note
                || (current.note == previous.note && current.channel >= previous.channel))
                break;

            std::swap(pitchOrder[static_cast<std::size_t>(j)],
                      pitchOrder[static_cast<std::size_t>(j - 1)]);
        }

    switch (mode) {
        case 1: // Down
            orderedIndex = pitchOrder[static_cast<std::size_t>(heldCount - 1 - (stepIndex % heldCount))];
            octave = (stepIndex / heldCount) % juce::jmax(1, octaveRange);
            ++stepIndex;
            break;

        case 2: { // Up & Down
            const int cycle = juce::jmax(1, total * 2 - 2);
            const int position = stepIndex % cycle;
            const int sequence = position < total ? position : cycle - position;
            orderedIndex = pitchOrder[static_cast<std::size_t>(sequence % heldCount)];
            octave = (sequence / heldCount) % juce::jmax(1, octaveRange);
            ++stepIndex;

            if (stepIndex >= cycle)
                stepIndex = 0;

            break;
        }

        case 3: { // Played Order
            std::array<int, kMaxHeldNotes> order {};

            for (int i = 0; i < heldCount; ++i)
                order[static_cast<std::size_t>(i)] = i;

            for (int i = 1; i < heldCount; ++i)
                for (int j = i; j > 0; --j) {
                    if (held[static_cast<std::size_t>(order[static_cast<std::size_t>(j)])].order
                        >= held[static_cast<std::size_t>(order[static_cast<std::size_t>(j - 1)])].order)
                        break;

                    std::swap(order[static_cast<std::size_t>(j)], order[static_cast<std::size_t>(j - 1)]);
                }

            const int position = stepIndex % juce::jmax(1, total);
            orderedIndex = order[static_cast<std::size_t>(position % heldCount)];
            octave = (position / heldCount) % juce::jmax(1, octaveRange);
            ++stepIndex;
            break;
        }

        case 4: { // Random
            randomState = randomState * 1664525u + 1013904223u;
            const int position = static_cast<int>((randomState >> 16) % static_cast<std::uint32_t>(juce::jmax(1, total)));
            orderedIndex = position % heldCount;
            octave = (position / heldCount) % juce::jmax(1, octaveRange);
            break;
        }

        case 0: // Up
        default:
            orderedIndex = pitchOrder[static_cast<std::size_t>(stepIndex % heldCount)];
            octave = (stepIndex / heldCount) % juce::jmax(1, octaveRange);
            ++stepIndex;
            break;
    }

    if (stepIndex < 0)
        stepIndex = 0;

    const auto& source = held[static_cast<std::size_t>(juce::jlimit(0, heldCount - 1, orderedIndex))];
    const int velocity = velocityMode == 0
                             ? juce::jlimit(1, 127, juce::roundToInt(source.velocity * 127.0f))
                             : fixedVelocity;
    const int note = juce::jlimit(0, 127, source.note + 12 * juce::jlimit(0, 3, octave));

    midi.addMidiMessage(juce::MidiMessage::noteOn(source.channel, note, static_cast<juce::uint8>(velocity)),
                        timeSeconds, {});
    scheduleNoteOff(midi, note, velocity, source.channel, timeSeconds, gateSamples);
}

void KantusArpeggiatorPlugin::processMidiBuffer(te::MidiMessageArray& midi, int numSamples, double blockSeconds)
{
    juce::ignoreUnused(blockSeconds);

    const int mode = juce::jlimit(0, kNumModes - 1,
                                  juce::roundToInt(parameterValue(modeParam, 0.0f)));
    const int rateIndex = juce::jlimit(0, kNumRates - 1,
                                       juce::roundToInt(parameterValue(rateParam, 5.0f)));
    const int octaveRange = juce::jlimit(1, 4, juce::roundToInt(parameterValue(octaveRangeParam, 1.0f)));
    const float gatePct = juce::jlimit(10.0f, 110.0f, parameterValue(gateParam, 80.0f));
    const float swingPct = juce::jlimit(50.0f, 75.0f, parameterValue(swingParam, 50.0f));
    const int velocityMode = juce::roundToInt(parameterValue(velocityModeParam, 0.0f));
    const int fixedVelocity = juce::jlimit(1, 127, juce::roundToInt(parameterValue(fixedVelocityParam, 100.0f)));
    const bool latch = parameterValue(latchParam, 0.0f) >= 0.5f;

    if (wasLatched && ! latch) {
        heldCount = 0;
        physicalHeldCount = 0;
    }

    wasLatched = latch;

    // Ingest the note events; every other message passes through untouched.
    for (int i = midi.size(); --i >= 0;) {
        const auto message = midi[static_cast<int>(i)];

        if (message.isNoteOn(false)) {
            if (latch && physicalHeldCount <= 0 && heldCount > 0)
                heldCount = 0;

            addHeldNote(message.getNoteNumber(), message.getFloatVelocity(), message.getChannel());
            ++physicalHeldCount;
            midi.remove(i);
        } else if (message.isNoteOff(true)) {
            --physicalHeldCount;

            if (physicalHeldCount < 0)
                physicalHeldCount = 0;

            if (! latch)
                removeHeldNote(message.getNoteNumber(), message.getChannel());

            midi.remove(i);
        } else if (message.isAllNotesOff() || message.isAllSoundOff()) {
            releaseAllNotes(&midi, message.getTimeStamp());
        }
    }

    const double bpm = getTempoBpm();
    const double secondsPerBeat = 60.0 / juce::jmax(20.0, bpm);
    const double stepSamples = juce::jmax(8.0, kArpRateBeats[rateIndex] * secondsPerBeat * midiSampleRate);
    const double swingAmount = juce::jlimit(0.0, 0.25, (static_cast<double>(swingPct) - 50.0) / 100.0);

    const auto nextStepLength = [this, stepSamples, swingAmount]() {
        const bool straight = (swingStepParity % 2) == 0;
        ++swingStepParity;
        return stepSamples * (straight ? (1.0 + swingAmount) : (1.0 - swingAmount));
    };

    if (samplesToNextStep < 0.0)
        samplesToNextStep = 0.0;

    int remaining = numSamples;
    int guard = 0;

    while (remaining > 0 && guard++ < 512) {
        double nextEvent = samplesToNextStep;
        int offIndex = -1;

        for (int i = 0; i < pendingCount; ++i)
            if (pendingOffs[static_cast<std::size_t>(i)].samplesUntil < nextEvent) {
                nextEvent = pendingOffs[static_cast<std::size_t>(i)].samplesUntil;
                offIndex = i;
            }

        if (nextEvent > static_cast<double>(remaining)) {
            advanceCounters(static_cast<double>(remaining));
            remaining = 0;
            break;
        }

        const int advance = juce::jmax(0, static_cast<int>(std::floor(nextEvent)));
        advanceCounters(static_cast<double>(advance));
        remaining -= advance;

        const double eventTime = static_cast<double>(numSamples - remaining) / midiSampleRate;

        if (offIndex >= 0) {
            releasePending(midi, offIndex, eventTime);
        } else {
            triggerStep(midi, eventTime, mode, octaveRange, stepSamples, gatePct, velocityMode, fixedVelocity);
            samplesToNextStep = nextStepLength();
        }
    }

    // Keep the arp locked to absolute time across blocks.
    samplesToNextStep = juce::jmax(0.0, samplesToNextStep);
}

//==============================================================================
// KantusChordTriggerPlugin
//==============================================================================
const char* KantusChordTriggerPlugin::xmlTypeName = "kantusChordTrigger";

juce::ValueTree KantusChordTriggerPlugin::create()
{
    return te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
}

juce::StringArray KantusChordTriggerPlugin::getVoicingNames()
{
    return { "Off", "Major", "Minor", "Maj7", "Min7", "Dom7", "Neo-Soul Min9", "Maj9",
             "Gospel Spread", "Sus2", "Sus4", "Power 5th", "Octave Double" };
}

juce::StringArray KantusChordTriggerPlugin::getSpreadNames()
{
    return { "Close", "Drop-2", "Open" };
}

KantusChordTriggerPlugin::KantusChordTriggerPlugin(te::PluginCreationInfo info)
    : KantusMidiFxBase(info)
{
    auto* um = getUndoManager();

    const auto voicingToString = [](float value) {
        return getVoicingNames()[juce::jlimit(0, kNumVoicings - 1, juce::roundToInt(value))];
    };
    const auto voicingFromString = [](const juce::String& text) {
        const int index = getVoicingNames().indexOf(text.trim(), true);
        return static_cast<float>(index >= 0 ? index : 0);
    };
    const auto spreadToString = [](float value) {
        return getSpreadNames()[juce::jlimit(0, 2, juce::roundToInt(value))];
    };
    const auto spreadFromString = [](const juce::String& text) {
        const int index = getSpreadNames().indexOf(text.trim(), true);
        return static_cast<float>(index >= 0 ? index : 0);
    };
    const auto rootToString = [](float value) {
        return noteNamesC()[juce::jlimit(0, 11, juce::roundToInt(value))];
    };
    const auto rootFromString = [](const juce::String& text) {
        const int index = noteNamesC().indexOf(text.trim(), true);
        return static_cast<float>(index >= 0 ? index : 0);
    };
    const auto onOffToString = [](float value) { return value >= 0.5f ? juce::String("On")
                                                                       : juce::String("Off"); };
    const auto onOffFromString = [](const juce::String& text) {
        return text.containsIgnoreCase("on") ? 1.0f : 0.0f;
    };

    voicingValue.referTo(state, juce::Identifier("voicing"), um, 1.0f);
    voicingParam = addParam("voicing", "Voicing", juce::NormalisableRange<float> { 0.0f, 12.0f, 1.0f },
                            voicingToString, voicingFromString);
    voicingParam->attachToCurrentValue(voicingValue);

    rootKeyValue.referTo(state, juce::Identifier("rootKey"), um, 0.0f);
    rootKeyParam = addParam("rootKey", "Root Key", juce::NormalisableRange<float> { 0.0f, 11.0f, 1.0f },
                            rootToString, rootFromString);
    rootKeyParam->attachToCurrentValue(rootKeyValue);

    smartDiatonicValue.referTo(state, juce::Identifier("smartDiatonic"), um, 0.0f);
    smartDiatonicParam = addParam("smartDiatonic", "Smart Diatonic",
                                  juce::NormalisableRange<float> { 0.0f, 1.0f, 1.0f },
                                  onOffToString, onOffFromString);
    smartDiatonicParam->attachToCurrentValue(smartDiatonicValue);

    spreadValue.referTo(state, juce::Identifier("spread"), um, 0.0f);
    spreadParam = addParam("spread", "Spread", juce::NormalisableRange<float> { 0.0f, 2.0f, 1.0f },
                           spreadToString, spreadFromString);
    spreadParam->attachToCurrentValue(spreadValue);

    strumValue.referTo(state, juce::Identifier("strumMs"), um, 0.0f);
    strumParam = addParam("strumMs", "Strum", juce::NormalisableRange<float> { 0.0f, 60.0f, 1.0f },
                          [](float value) { return juce::String(value, 0) + " ms"; },
                          [](const juce::String& text) { return juce::jlimit(0.0f, 60.0f, text.getFloatValue()); });
    strumParam->attachToCurrentValue(strumValue);
}

KantusChordTriggerPlugin::~KantusChordTriggerPlugin()
{
    notifyListenersOfDeletion();
}

void KantusChordTriggerPlugin::reset()
{
    activeCount = 0;
    pendingStrumCount = 0;
}

void KantusChordTriggerPlugin::midiPanic()
{
    reset();
}

void KantusChordTriggerPlugin::flushPluginStateToValueTree()
{
    KantusMidiFxBase::flushPluginStateToValueTree();
}

void KantusChordTriggerPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v, voicingValue, rootKeyValue, smartDiatonicValue, spreadValue, strumValue);

    for (auto* parameter : getAutomatableParameters())
        parameter->updateFromAttachedValue();
}

int KantusChordTriggerPlugin::snapToMajorScale(int note, int rootKey) noexcept
{
    const int relative = ((note - rootKey) % 12 + 12) % 12;
    int best = kMajorScale[0];
    int bestDistance = 128;

    for (const int interval : kMajorScale) {
        const int distance = std::abs(interval - relative);

        if (distance < bestDistance) {
            bestDistance = distance;
            best = interval;
        }
    }

    return juce::jlimit(0, 127, note + best - relative);
}

int KantusChordTriggerPlugin::buildChord(int inputNote, int voicing, int rootKey, bool smartDiatonic,
                                         int spread, std::array<int, kMaxChordNotes>& notes) const noexcept
{
    if (voicing <= 0 || voicing >= kNumVoicings)
        return 0;

    const auto& definition = kVoicings[voicing];
    int count = juce::jlimit(1, kMaxChordNotes - 2, definition.count);

    for (int i = 0; i < count; ++i) {
        int note = inputNote + definition.intervals[i];

        if (smartDiatonic)
            note = snapToMajorScale(note, rootKey);

        notes[static_cast<std::size_t>(i)] = note;
    }

    if (spread == 1 && count >= 3) {
        // Drop-2: the second highest voice drops an octave.
        int highestIndex = 0;
        int secondIndex = -1;

        for (int i = 1; i < count; ++i)
            if (notes[static_cast<std::size_t>(i)] > notes[static_cast<std::size_t>(highestIndex)]) {
                secondIndex = highestIndex;
                highestIndex = i;
            } else if (secondIndex < 0 || notes[static_cast<std::size_t>(i)] > notes[static_cast<std::size_t>(secondIndex)]) {
                secondIndex = i;
            }

        if (secondIndex >= 0)
            notes[static_cast<std::size_t>(secondIndex)] -= 12;
    } else if (spread == 2) {
        for (int i = 1; i < count; i += 2)
            notes[static_cast<std::size_t>(i)] += 12;
    }

    // Clamp and deduplicate, keeping the voicing order.
    std::array<int, kMaxChordNotes> unique {};
    int uniqueCount = 0;

    for (int i = 0; i < count; ++i) {
        const int note = juce::jlimit(0, 127, notes[static_cast<std::size_t>(i)]);
        bool duplicate = false;

        for (int j = 0; j < uniqueCount; ++j)
            if (unique[static_cast<std::size_t>(j)] == note)
                duplicate = true;

        if (! duplicate)
            unique[static_cast<std::size_t>(uniqueCount++)] = note;
    }

    notes = unique;
    return uniqueCount;
}

int KantusChordTriggerPlugin::findChord(int inputNote, int channel) const noexcept
{
    for (int i = 0; i < activeCount; ++i)
        if (activeChords[static_cast<std::size_t>(i)].inputNote == inputNote
            && activeChords[static_cast<std::size_t>(i)].channel == channel)
            return i;

    return -1;
}

void KantusChordTriggerPlugin::releaseChord(te::MidiMessageArray& midi, int index, double timeSeconds,
                                            int velocity) noexcept
{
    juce::ignoreUnused(velocity);

    if (index < 0 || index >= activeCount)
        return;

    const auto chord = activeChords[static_cast<std::size_t>(index)];

    for (int i = 0; i < chord.count; ++i)
        midi.addMidiMessage(juce::MidiMessage::noteOff(chord.channel, chord.notes[static_cast<std::size_t>(i)]),
                            timeSeconds, {});

    cancelStrumFor(chord.inputNote, chord.channel);

    for (int i = index; i + 1 < activeCount; ++i)
        activeChords[static_cast<std::size_t>(i)] = activeChords[static_cast<std::size_t>(i + 1)];

    --activeCount;
}

void KantusChordTriggerPlugin::releaseAllNotes(te::MidiMessageArray* midi, double timeSeconds)
{
    if (midi != nullptr)
        while (activeCount > 0)
            releaseChord(*midi, activeCount - 1, timeSeconds, 0);

    activeCount = 0;
    pendingStrumCount = 0;
}

void KantusChordTriggerPlugin::flushStrumQueue(te::MidiMessageArray& midi, int numSamples,
                                              double blockSeconds) noexcept
{
    if (pendingStrumCount == 0)
        return;

    const double blockSamples = static_cast<double>(juce::jmax(1, numSamples));
    int write = 0;

    for (int i = 0; i < pendingStrumCount; ++i) {
        auto entry = pendingStrum[static_cast<std::size_t>(i)];

        if (entry.samplesUntil < blockSamples) {
            const double time = juce::jlimit(0.0, blockSeconds, entry.samplesUntil / midiSampleRate);
            midi.addMidiMessage(juce::MidiMessage::noteOn(entry.channel, entry.note,
                                                          static_cast<juce::uint8>(entry.velocity)),
                                time, {});
        } else {
            entry.samplesUntil -= blockSamples;
            pendingStrum[static_cast<std::size_t>(write++)] = entry;
        }
    }

    pendingStrumCount = write;
}

void KantusChordTriggerPlugin::cancelStrumFor(int inputNote, int channel) noexcept
{
    int write = 0;

    for (int i = 0; i < pendingStrumCount; ++i) {
        const auto& entry = pendingStrum[static_cast<std::size_t>(i)];

        if (entry.inputNote == inputNote && entry.channel == channel)
            continue;

        pendingStrum[static_cast<std::size_t>(write++)] = entry;
    }

    pendingStrumCount = write;
}

void KantusChordTriggerPlugin::processMidiBuffer(te::MidiMessageArray& midi, int numSamples, double blockSeconds)
{
    const int voicing = juce::jlimit(0, kNumVoicings - 1, juce::roundToInt(parameterValue(voicingParam, 1.0f)));
    const int rootKey = juce::jlimit(0, 11, juce::roundToInt(parameterValue(rootKeyParam, 0.0f)));
    const bool smartDiatonic = parameterValue(smartDiatonicParam, 0.0f) >= 0.5f;
    const int spread = juce::jlimit(0, 2, juce::roundToInt(parameterValue(spreadParam, 0.0f)));
    const double strumSeconds = juce::jlimit(0.0, 0.060,
                                             static_cast<double>(parameterValue(strumParam, 0.0f)) / 1000.0);

    const int numSamplesClamped = juce::jmax(1, numSamples);
    const double safeBlockSeconds = juce::jmax(0.0, blockSeconds);

    // Notes scheduled by an earlier block go out first. Only the events that were already
    // in the buffer are ingested below; the flushed note-ons must not be harmonised again.
    const int inputCount = midi.size();
    flushStrumQueue(midi, numSamplesClamped, safeBlockSeconds);

    for (int i = inputCount; --i >= 0;) {
        const auto message = midi[static_cast<int>(i)];

        if (message.isNoteOn(false)) {
            const int inputNote = message.getNoteNumber();
            const int channel = message.getChannel();

            const int existing = findChord(inputNote, channel);

            if (existing >= 0)
                releaseChord(midi, existing, message.getTimeStamp(), 0);

            if (voicing <= 0)
                continue;

            midi.remove(i);

            std::array<int, kMaxChordNotes> notes {};
            const int count = buildChord(inputNote, voicing, rootKey, smartDiatonic, spread, notes);

            if (count <= 0)
                continue;

            if (activeCount < kMaxActiveNotes) {
                auto& chord = activeChords[static_cast<std::size_t>(activeCount++)];
                chord.inputNote = inputNote;
                chord.channel = channel;
                chord.count = count;
                chord.notes = notes;
            }

            const auto velocity = static_cast<juce::uint8>(
                juce::jlimit(1, 127, static_cast<int>(message.getVelocity())));

            // The strum is queued in samples across blocks; a 60 ms roll never clamps to
            // the block length. Notes land in timestamp order because every offset is
            // increasing and the buffer is sorted at the end.
            for (int k = 0; k < count; ++k) {
                const double offset = count > 1
                                          ? strumSeconds * static_cast<double>(k)
                                                / static_cast<double>(count - 1)
                                          : 0.0;
                const double at = message.getTimeStamp() + offset;

                if (at < safeBlockSeconds) {
                    midi.addMidiMessage(juce::MidiMessage::noteOn(channel,
                                                                  notes[static_cast<std::size_t>(k)],
                                                                  velocity),
                                        at, {});
                } else if (pendingStrumCount < kMaxStrumNotes) {
                    auto& entry = pendingStrum[static_cast<std::size_t>(pendingStrumCount++)];
                    entry.inputNote = inputNote;
                    entry.channel = channel;
                    entry.note = notes[static_cast<std::size_t>(k)];
                    entry.velocity = static_cast<int>(velocity);
                    entry.samplesUntil = (at - safeBlockSeconds) * midiSampleRate;
                }
            }
        } else if (message.isNoteOff(true)) {
            if (voicing <= 0)
                continue;

            const int existing = findChord(message.getNoteNumber(), message.getChannel());

            if (existing >= 0)
                releaseChord(midi, existing, message.getTimeStamp(), 0);

            // A key released mid-strum cancels the notes it has not sounded yet.
            cancelStrumFor(message.getNoteNumber(), message.getChannel());
            midi.remove(i);
        } else if (message.isAllNotesOff() || message.isAllSoundOff()) {
            releaseAllNotes(&midi, message.getTimeStamp());
        }
    }

    // Order the whole buffer so the plugin downstream sees a monotonic stream.
    midi.sortByTimestamp();
}

//==============================================================================
// KantusMidiTransposerPlugin
//==============================================================================
const char* KantusMidiTransposerPlugin::xmlTypeName = "kantusMidiTransposer";

juce::ValueTree KantusMidiTransposerPlugin::create()
{
    return te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
}

juce::StringArray KantusMidiTransposerPlugin::getScaleNames()
{
    return { "Off", "Major", "Natural Minor", "Dorian", "Mixolydian", "Minor Pentatonic",
             "Major Pentatonic" };
}

KantusMidiTransposerPlugin::KantusMidiTransposerPlugin(te::PluginCreationInfo info)
    : KantusMidiFxBase(info)
{
    activeOutNote.fill(-1);
    auto* um = getUndoManager();

    const auto scaleToString = [](float value) {
        return getScaleNames()[juce::jlimit(0, kNumScales - 1, juce::roundToInt(value))];
    };
    const auto scaleFromString = [](const juce::String& text) {
        const int index = getScaleNames().indexOf(text.trim(), true);
        return static_cast<float>(index >= 0 ? index : 0);
    };
    const auto rootToString = [](float value) {
        return noteNamesC()[juce::jlimit(0, 11, juce::roundToInt(value))];
    };
    const auto rootFromString = [](const juce::String& text) {
        const int index = noteNamesC().indexOf(text.trim(), true);
        return static_cast<float>(index >= 0 ? index : 0);
    };

    semitonesValue.referTo(state, juce::Identifier("semitones"), um, 0.0f);
    semitonesParam = addParam("semitones", "Semitones", juce::NormalisableRange<float> { -24.0f, 24.0f, 1.0f },
                              [](float value) {
                                  const int amount = juce::roundToInt(value);
                                  return (amount > 0 ? "+" : "") + juce::String(amount) + " st";
                              },
                              [](const juce::String& text) { return juce::jlimit(-24.0f, 24.0f, text.getFloatValue()); });
    semitonesParam->attachToCurrentValue(semitonesValue);

    rootKeyValue.referTo(state, juce::Identifier("rootKey"), um, 0.0f);
    rootKeyParam = addParam("rootKey", "Root Key", juce::NormalisableRange<float> { 0.0f, 11.0f, 1.0f },
                            rootToString, rootFromString);
    rootKeyParam->attachToCurrentValue(rootKeyValue);

    scaleSnapValue.referTo(state, juce::Identifier("scaleSnap"), um, 0.0f);
    scaleSnapParam = addParam("scaleSnap", "Scale Snap", juce::NormalisableRange<float> { 0.0f, 6.0f, 1.0f },
                              scaleToString, scaleFromString);
    scaleSnapParam->attachToCurrentValue(scaleSnapValue);

    velMinValue.referTo(state, juce::Identifier("velMin"), um, 1.0f);
    velMinParam = addParam("velMin", "Velocity Min", juce::NormalisableRange<float> { 1.0f, 127.0f, 1.0f },
                           [](float value) { return juce::String(juce::roundToInt(value)); },
                           [](const juce::String& text) { return juce::jlimit(1.0f, 127.0f, text.getFloatValue()); });
    velMinParam->attachToCurrentValue(velMinValue);

    velMaxValue.referTo(state, juce::Identifier("velMax"), um, 127.0f);
    velMaxParam = addParam("velMax", "Velocity Max", juce::NormalisableRange<float> { 1.0f, 127.0f, 1.0f },
                           [](float value) { return juce::String(juce::roundToInt(value)); },
                           [](const juce::String& text) { return juce::jlimit(1.0f, 127.0f, text.getFloatValue()); });
    velMaxParam->attachToCurrentValue(velMaxValue);
}

KantusMidiTransposerPlugin::~KantusMidiTransposerPlugin()
{
    notifyListenersOfDeletion();
}

void KantusMidiTransposerPlugin::reset()
{
    activeOutNote.fill(-1);
}

void KantusMidiTransposerPlugin::midiPanic()
{
    activeOutNote.fill(-1);
}

void KantusMidiTransposerPlugin::flushPluginStateToValueTree()
{
    KantusMidiFxBase::flushPluginStateToValueTree();
}

void KantusMidiTransposerPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v, semitonesValue, rootKeyValue, scaleSnapValue, velMinValue, velMaxValue);

    for (auto* parameter : getAutomatableParameters())
        parameter->updateFromAttachedValue();
}

int KantusMidiTransposerPlugin::snapToScale(int note, int rootKey, int scale) noexcept
{
    if (scale <= 0 || scale >= kNumScales)
        return note;

    // Index 0 of the tables is Major and scale 1 is the first named scale (Major).
    const auto& pattern = kScalePatterns[scale - 1];
    const int toneCount = kScaleToneCounts[scale - 1];
    const int relative = ((note - rootKey) % 12 + 12) % 12;
    int best = pattern[0];
    int bestDistance = 128;

    for (int i = 0; i < toneCount; ++i) {
        const int distance = std::abs(pattern[i] - relative);

        if (distance < bestDistance) {
            bestDistance = distance;
            best = pattern[i];
        }
    }

    return juce::jlimit(0, 127, note + best - relative);
}

void KantusMidiTransposerPlugin::releaseAllNotes(te::MidiMessageArray* midi, double timeSeconds)
{
    juce::ignoreUnused(midi, timeSeconds);
    activeOutNote.fill(-1);
}

void KantusMidiTransposerPlugin::processMidiBuffer(te::MidiMessageArray& midi, int numSamples, double blockSeconds)
{
    juce::ignoreUnused(numSamples, blockSeconds);

    const int semitones = juce::jlimit(-24, 24, juce::roundToInt(parameterValue(semitonesParam, 0.0f)));
    const int rootKey = juce::jlimit(0, 11, juce::roundToInt(parameterValue(rootKeyParam, 0.0f)));
    const int scale = juce::jlimit(0, kNumScales - 1, juce::roundToInt(parameterValue(scaleSnapParam, 0.0f)));
    const int velocityMin = juce::jlimit(1, 127, juce::roundToInt(parameterValue(velMinParam, 1.0f)));
    const int velocityMax = juce::jlimit(1, 127, juce::roundToInt(parameterValue(velMaxParam, 127.0f)));
    const int lowVelocity = juce::jmin(velocityMin, velocityMax);
    const int highVelocity = juce::jmax(velocityMin, velocityMax);

    const auto transposeNote = [semitones, rootKey, scale](int note) {
        const int shifted = note + semitones;

        if (scale > 0)
            return snapToScale(shifted, rootKey, scale);

        return juce::jlimit(0, 127, shifted);
    };

    for (int i = 0; i < midi.size(); ++i) {
        auto& message = midi[i];

        if (message.isNoteOn(false)) {
            const int inputNote = message.getNoteNumber();
            const int outputNote = transposeNote(inputNote);
            activeOutNote[static_cast<std::size_t>(juce::jlimit(0, 127, inputNote))] = outputNote;
            message.setNoteNumber(outputNote);
            message.setVelocity(static_cast<juce::uint8>(juce::jlimit(lowVelocity, highVelocity,
                                                                       static_cast<int>(message.getVelocity()))));
        } else if (message.isNoteOff(true)) {
            const int inputNote = juce::jlimit(0, 127, message.getNoteNumber());
            const int remembered = activeOutNote[static_cast<std::size_t>(inputNote)];
            const int outputNote = remembered >= 0 ? remembered : transposeNote(inputNote);
            activeOutNote[static_cast<std::size_t>(inputNote)] = -1;
            message.setNoteNumber(outputNote);
        } else if (message.isAllNotesOff() || message.isAllSoundOff()) {
            activeOutNote.fill(-1);
        }
    }
}

} // namespace kantus
