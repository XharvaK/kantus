#include "dsp/MidiFxPlugins.h"
#include "dsp/PluginParameterDetach.h"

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

/** Note-offs and all-notes-off / all-sound-off: the events captureInput never drops. */
bool releasesNotes(const juce::MidiMessage& message) noexcept
{
    return message.isNoteOff(true) || message.isAllNotesOff() || message.isAllSoundOff();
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

    // Reserved here so captureInput never grows the scratch on the audio thread.
    inputScratch.reserve(kMidiEventCapacity);
}

void KantusMidiFxBase::deinitialise()
{
}

void KantusMidiFxBase::applyToBuffer(const te::PluginRenderContext& fc)
{
    // Spec section 1: a zero-sample block returns at once and moves no clock, counter, tempo or note state.
    if (! isEnabled() || fc.bufferNumSamples <= 0)
        return;

    juce::ScopedNoDenormals noDenormals;

    const int numSamples = fc.bufferNumSamples;

    currentBlockEditTimeSeconds = fc.editTime.getStart().inSeconds();
    currentBlockIsPlaying = fc.isPlaying;
    currentBlockStartSamples = runningSampleCount;
    runningSampleCount += numSamples;

    auto* midi = fc.bufferForMidiMessages;

    if (midi == nullptr || midiSampleRate <= 0.0)
        return;

    onBlockStart(fc);

    if (panicRequested.exchange(false, std::memory_order_acq_rel)) {
        // Keep the non-note events and drop the note events, then release every note this plugin holds.
        const bool allNotesOff = midi->isAllNotesOff;
        inputScratch.clear();
        const int n = juce::jmin(kMidiEventCapacity, midi->size());
        for (int i = 0; i < n; ++i)
            if (! (*midi)[i].isNoteOnOrOff())
                inputScratch.addMidiMessage((*midi)[i], {});
        midi->clear();
        for (int i = 0; i < inputScratch.size(); ++i)
            midi->addMidiMessage(inputScratch[i], {});
        releaseAllNotes(midi, 0.0);
        midi->isAllNotesOff = allNotesOff;
        return;
    }

    processMidiBuffer(*midi, numSamples, static_cast<double>(numSamples) / midiSampleRate);
}

void KantusMidiFxBase::captureInput(te::MidiMessageArray& midi)
{
    inputScratch.clear();
    const int total = midi.size();

    // Note-offs still to come. Every other event may take a slot only if the slots left after it
    // can still hold all of them, so a full scratch sheds note-ons, never note-offs.
    int noteOffsAhead = 0;

    for (int i = 0; i < total; ++i)
        if (releasesNotes(midi[i]))
            ++noteOffsAhead;

    for (int i = 0; i < total; ++i) {
        const auto& message = midi[i];
        const int freeSlots = kMidiEventCapacity - inputScratch.size();

        if (releasesNotes(message)) {
            --noteOffsAhead;

            if (freeSlots > 0)
                inputScratch.addMidiMessage(message, {});
            else
                droppedNoteOffCount.fetch_add(1, std::memory_order_relaxed);
        } else if (freeSlots - 1 >= noteOffsAhead) {
            inputScratch.addMidiMessage(message, {});
        } else if (message.isNoteOn(false)) {
            droppedNoteOnCount.fetch_add(1, std::memory_order_relaxed);
        }
    }

    midi.clear();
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
    return { "Up", "Down", "Up and Down", "As Played", "Random", "Chord Repeat" };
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
    const auto formatOnOff = [](float value) { return value >= 0.5f ? juce::String("Held")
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
                          [](const juce::String& text) { return text.containsIgnoreCase("held") || text.containsIgnoreCase("latch") ? 1.0f : 0.0f; });
    latchParam->attachToCurrentValue(latchValue);
}

KantusArpeggiatorPlugin::~KantusArpeggiatorPlugin()
{
    // Detach before the CachedValue members are destroyed (see PluginParameterDetach.h).
    detachParametersFromCachedValues(*this);
    notifyListenersOfDeletion();
}

void KantusArpeggiatorPlugin::setTempoBpm(double bpm) noexcept
{
    tempoBpm.store(std::isfinite(bpm) && bpm > 0.0 ? juce::jlimit(20.0, 300.0, bpm) : 120.0,
                   std::memory_order_relaxed);
}

void KantusArpeggiatorPlugin::onBlockStart(const te::PluginRenderContext& fc)
{
    // The arp rate is always tempo-synced: the tempo map is walked from the block's editTime,
    // the way Tracktion's LFO modifier does it, so no tempo-sequence lookup allocates or locks.
    tempoPosition.set(fc.editTime.getStart());
    setTempoBpm(tempoPosition.getTempo());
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
    requestMidiPanic();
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

    if (heldCount >= kMaxHeldNotes) {
        countDroppedNoteOns(1);
        return;
    }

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
    juce::ignoreUnused(midi, velocity, timeSeconds);

    // triggerStep reserves this slot before it sends the note-on, so the queue is never full here.
    // Releasing the oldest pending note-off early instead would push a note-off out.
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

    // Reserve the note-off slots before any note-on goes out: a full queue skips the step, so a
    // note-on never sounds without its note-off and no pending note-off is pushed out.
    const int slotsNeeded = mode == 5 ? heldCount : 1;

    if (pendingCount + slotsNeeded > kMaxPendingOffs) {
        countDroppedNoteOns(slotsNeeded);
        return;
    }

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
    if (mode == 0 || mode == 1 || mode == 2) {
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
    }

    switch (mode) {
        case 1: { // Down
            const int octaves = juce::jmax(1, octaveRange);
            orderedIndex = pitchOrder[static_cast<std::size_t>(heldCount - 1 - (stepIndex % heldCount))];
            octave = (octaves - 1) - ((stepIndex / heldCount) % octaves);
            ++stepIndex;
            break;
        }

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

    // Snapshot input messages chronologically using pre-allocated storage so same-block
    // Note-On + Note-Off always process in true timeline order without RT allocation.
    const bool allNotesOff = midi.isAllNotesOff;
    captureInput(midi);
    if (allNotesOff)
        releaseAllNotes(&midi, 0.0);
    const int inputCount = inputScratch.size();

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

    auto runSlice = [&](double sliceSamples, double startSample) {
        if (sliceSamples <= 0.0)
            return;

        if (heldCount == 0 && pendingCount == 0) {
            samplesToNextStep = 0.0;
            swingStepParity = 0;
            return;
        }

        double cursor = startSample;
        double remaining = sliceSamples;
        int guard = 0;

        while (remaining > 1.0e-6 && guard++ < 512) {
            if (heldCount == 0 && pendingCount == 0) {
                samplesToNextStep = 0.0;
                swingStepParity = 0;
                break;
            }

            double nextEvent = heldCount > 0 ? samplesToNextStep : remaining + 1.0;
            int offIndex = -1;

            for (int i = 0; i < pendingCount; ++i) {
                if (pendingOffs[static_cast<std::size_t>(i)].samplesUntil < nextEvent) {
                    nextEvent = pendingOffs[static_cast<std::size_t>(i)].samplesUntil;
                    offIndex = i;
                }
            }

            if (nextEvent > remaining) {
                advanceCounters(remaining);
                remaining = 0.0;
                break;
            }

            const double delta = juce::jmax(0.0, nextEvent);
            advanceCounters(delta);
            cursor += delta;
            remaining -= delta;

            const double eventTime = cursor / midiSampleRate;

            if (offIndex >= 0) {
                releasePending(midi, offIndex, eventTime);
            } else if (heldCount > 0) {
                triggerStep(midi, eventTime, mode, octaveRange, stepSamples, gatePct, velocityMode, fixedVelocity);
                samplesToNextStep += nextStepLength();
            }
        }
    };

    double blockCursor = 0.0;

    for (int i = 0; i < inputCount; ++i) {
        const auto message = inputScratch[i];
        const double msgSample = juce::jlimit(blockCursor, static_cast<double>(numSamples),
                                              message.getTimeStamp() * midiSampleRate);
        runSlice(msgSample - blockCursor, blockCursor);
        blockCursor = msgSample;

        if (message.isNoteOn(false)) {
            const bool wasEmpty = (heldCount == 0);

            if (latch && physicalHeldCount <= 0 && heldCount > 0)
                heldCount = 0;

            addHeldNote(message.getNoteNumber(), message.getFloatVelocity(), message.getChannel());
            ++physicalHeldCount;

            if (wasEmpty && heldCount > 0)
                samplesToNextStep = 0.0;
        } else if (message.isNoteOff(true)) {
            --physicalHeldCount;

            if (physicalHeldCount < 0)
                physicalHeldCount = 0;

            if (! latch)
                removeHeldNote(message.getNoteNumber(), message.getChannel());
        } else if (message.isAllNotesOff() || message.isAllSoundOff()) {
            releaseAllNotes(&midi, message.getTimeStamp());
            midi.addMidiMessage(message, {});
        } else {
            midi.addMidiMessage(message, {});
        }
    }

    runSlice(static_cast<double>(numSamples) - blockCursor, blockCursor);

    if (midi.size() > 1)
        midi.sortByTimestamp();

    midi.isAllNotesOff = allNotesOff;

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
    // Detach before the CachedValue members are destroyed (see PluginParameterDetach.h).
    detachParametersFromCachedValues(*this);
    notifyListenersOfDeletion();
}

void KantusChordTriggerPlugin::reset()
{
    activeCount = 0;
    pendingStrumCount = 0;
}

void KantusChordTriggerPlugin::midiPanic()
{
    requestMidiPanic();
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
    int bestDiff = 0;
    int bestAbs = 128;

    for (const int interval : kMajorScale) {
        const int diff = ((interval - relative + 18) % 12) - 6;
        const int absDiff = std::abs(diff);

        if (absDiff < bestAbs || (absDiff == bestAbs && diff < bestDiff)) {
            bestAbs = absDiff;
            bestDiff = diff;
        }
    }

    return juce::jlimit(0, 127, note + bestDiff);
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

    // Snapshot incoming messages chronologically so same-block Note-On + Note-Off always
    // process in timeline order, then flush any scheduled strum notes and append results.
    const bool allNotesOff = midi.isAllNotesOff;
    captureInput(midi);
    if (allNotesOff)
        releaseAllNotes(&midi, 0.0);
    const int inputCount = inputScratch.size();

    flushStrumQueue(midi, numSamplesClamped, safeBlockSeconds);

    for (int i = 0; i < inputCount; ++i) {
        const auto message = inputScratch[i];

        if (message.isNoteOn(false)) {
            const int inputNote = message.getNoteNumber();
            const int channel = message.getChannel();

            const int existing = findChord(inputNote, channel);

            if (existing >= 0)
                releaseChord(midi, existing, message.getTimeStamp(), 0);

            if (voicing <= 0) {
                midi.addMidiMessage(message, {});
                continue;
            }

            std::array<int, kMaxChordNotes> notes {};
            const int count = buildChord(inputNote, voicing, rootKey, smartDiatonic, spread, notes);

            if (count <= 0)
                continue;

            // Full: the new chord is dropped and counted. Releasing the oldest chord here would
            // push its note-offs out early.
            if (activeCount >= kMaxActiveNotes) {
                countDroppedNoteOns(1);
                continue;
            }

            auto& chord = activeChords[static_cast<std::size_t>(activeCount++)];
            chord.inputNote = inputNote;
            chord.channel = channel;
            chord.count = 0;

            const auto velocity = static_cast<juce::uint8>(
                juce::jlimit(1, 127, static_cast<int>(message.getVelocity())));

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
                    chord.notes[static_cast<std::size_t>(chord.count++)] = notes[static_cast<std::size_t>(k)];
                } else if (pendingStrumCount < kMaxStrumNotes) {
                    auto& entry = pendingStrum[static_cast<std::size_t>(pendingStrumCount++)];
                    entry.inputNote = inputNote;
                    entry.channel = channel;
                    entry.note = notes[static_cast<std::size_t>(k)];
                    entry.velocity = static_cast<int>(velocity);
                    entry.samplesUntil = (at - safeBlockSeconds) * midiSampleRate;
                    chord.notes[static_cast<std::size_t>(chord.count++)] = notes[static_cast<std::size_t>(k)];
                } else {
                    // No room for this strummed note: it is not recorded in the chord, so its
                    // note-off is never owed. Counted as a dropped note-on.
                    countDroppedNoteOns(1);
                }
            }
        } else if (message.isNoteOff(true)) {
            const int existing = findChord(message.getNoteNumber(), message.getChannel());

            if (existing >= 0) {
                releaseChord(midi, existing, message.getTimeStamp(), 0);
                cancelStrumFor(message.getNoteNumber(), message.getChannel());
            } else {
                cancelStrumFor(message.getNoteNumber(), message.getChannel());
                midi.addMidiMessage(message, {});
            }
        } else if (message.isAllNotesOff() || message.isAllSoundOff()) {
            releaseAllNotes(&midi, message.getTimeStamp());
            midi.addMidiMessage(message, {});
        } else {
            midi.addMidiMessage(message, {});
        }
    }

    // Order the whole buffer so the plugin downstream sees a monotonic sequence.
    if (midi.size() > 1)
        midi.sortByTimestamp();

    midi.isAllNotesOff = allNotesOff;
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
    for (auto& ch : activeOutNote)
        ch.fill(-1);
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
    // Detach before the CachedValue members are destroyed (see PluginParameterDetach.h).
    detachParametersFromCachedValues(*this);
    notifyListenersOfDeletion();
}

void KantusMidiTransposerPlugin::reset()
{
    for (auto& ch : activeOutNote)
        ch.fill(-1);
}

void KantusMidiTransposerPlugin::midiPanic()
{
    requestMidiPanic();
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
    int bestDiff = 0;
    int bestAbs = 128;

    for (int i = 0; i < toneCount; ++i) {
        const int diff = ((pattern[i] - relative + 18) % 12) - 6;
        const int absDiff = std::abs(diff);

        if (absDiff < bestAbs || (absDiff == bestAbs && diff < bestDiff)) {
            bestAbs = absDiff;
            bestDiff = diff;
        }
    }

    return juce::jlimit(0, 127, note + bestDiff);
}

void KantusMidiTransposerPlugin::releaseAllNotes(te::MidiMessageArray* midi, double timeSeconds)
{
    for (int ch = 0; ch < 16; ++ch) {
        for (int n = 0; n < 128; ++n) {
            const int out = activeOutNote[static_cast<std::size_t>(ch)][static_cast<std::size_t>(n)];

            if (out >= 0 && midi != nullptr)
                midi->addMidiMessage(juce::MidiMessage::noteOff(ch + 1, out), timeSeconds, {});

            activeOutNote[static_cast<std::size_t>(ch)][static_cast<std::size_t>(n)] = -1;
        }
    }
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

    const bool allNotesOff = midi.isAllNotesOff;
    captureInput(midi);
    if (allNotesOff)
        releaseAllNotes(&midi, 0.0);
    const int inputCount = inputScratch.size();

    for (int i = 0; i < inputCount; ++i) {
        auto message = inputScratch[i];

        if (message.isNoteOn(false)) {
            const int chIdx = juce::jlimit(0, 15, message.getChannel() - 1);
            const int inputNote = juce::jlimit(0, 127, message.getNoteNumber());
            const int prevOut = activeOutNote[static_cast<std::size_t>(chIdx)][static_cast<std::size_t>(inputNote)];

            if (prevOut >= 0) {
                midi.addMidiMessage(juce::MidiMessage::noteOff(chIdx + 1, prevOut),
                                    message.getTimeStamp(), {});
            }

            const int outputNote = transposeNote(inputNote);
            activeOutNote[static_cast<std::size_t>(chIdx)][static_cast<std::size_t>(inputNote)] = outputNote;
            message.setNoteNumber(outputNote);
            message.setVelocity(static_cast<float>(juce::jlimit(lowVelocity, highVelocity,
                                                                static_cast<int>(message.getVelocity())))
                                / 127.0f);
            midi.addMidiMessage(message, {});
        } else if (message.isNoteOff(true)) {
            const int chIdx = juce::jlimit(0, 15, message.getChannel() - 1);
            const int inputNote = juce::jlimit(0, 127, message.getNoteNumber());
            const int remembered = activeOutNote[static_cast<std::size_t>(chIdx)][static_cast<std::size_t>(inputNote)];
            const int outputNote = remembered >= 0 ? remembered : transposeNote(inputNote);
            activeOutNote[static_cast<std::size_t>(chIdx)][static_cast<std::size_t>(inputNote)] = -1;
            message.setNoteNumber(outputNote);
            midi.addMidiMessage(message, {});
        } else if (message.isAllNotesOff() || message.isAllSoundOff()) {
            releaseAllNotes(&midi, message.getTimeStamp());
            midi.addMidiMessage(message, {});
        } else {
            midi.addMidiMessage(message, {});
        }
    }

    midi.isAllNotesOff = allNotesOff;
}

//==============================================================================
// KantusNoteRepeaterPlugin
//==============================================================================
const char* KantusNoteRepeaterPlugin::xmlTypeName = "kantusNoteRepeater";

namespace {

/** Beats per step, aligned with KantusNoteRepeaterPlugin::getRateNames(). */
const double kRepeaterRateBeats[] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };

} // namespace

juce::ValueTree KantusNoteRepeaterPlugin::create()
{
    return te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
}

juce::StringArray KantusNoteRepeaterPlugin::getRateNames()
{
    return { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
}

KantusNoteRepeaterPlugin::KantusNoteRepeaterPlugin(te::PluginCreationInfo info)
    : KantusMidiFxBase(info)
{
    auto* um = getUndoManager();

    const auto rateToString = [](float value) {
        return getRateNames()[juce::jlimit(0, kNumRates - 1, juce::roundToInt(value))];
    };
    const auto rateFromString = [](const juce::String& text) {
        const int index = getRateNames().indexOf(text.trim(), true);
        return static_cast<float>(index >= 0 ? index : 0);
    };
    const auto formatPercent = [](float value) { return juce::String(juce::roundToInt(value)) + " %"; };

    rateValue.referTo(state, juce::Identifier("rate"), um, 1.0f);
    rateParam = addParam("rate", "Rate", juce::NormalisableRange<float> { 0.0f, 5.0f, 1.0f },
                         rateToString, rateFromString);
    rateParam->attachToCurrentValue(rateValue);

    repeatsValue.referTo(state, juce::Identifier("repeats"), um, 3.0f);
    repeatsParam = addParam("repeats", "Repeats", juce::NormalisableRange<float> { 1.0f, 8.0f, 1.0f },
                            [](float value) { return juce::String(juce::roundToInt(value)); },
                            [](const juce::String& text) { return juce::jlimit(1.0f, 8.0f, text.getFloatValue()); });
    repeatsParam->attachToCurrentValue(repeatsValue);

    gateValue.referTo(state, juce::Identifier("gate"), um, 50.0f);
    gateParam = addParam("gate", "Gate", juce::NormalisableRange<float> { 10.0f, 100.0f, 1.0f },
                         formatPercent,
                         [](const juce::String& text) { return juce::jlimit(10.0f, 100.0f, text.getFloatValue()); });
    gateParam->attachToCurrentValue(gateValue);

    decayValue.referTo(state, juce::Identifier("decay"), um, 0.0f);
    decayParam = addParam("decay", "Decay", juce::NormalisableRange<float> { 0.0f, 100.0f, 1.0f },
                          formatPercent,
                          [](const juce::String& text) { return juce::jlimit(0.0f, 100.0f, text.getFloatValue()); });
    decayParam->attachToCurrentValue(decayValue);
}

KantusNoteRepeaterPlugin::~KantusNoteRepeaterPlugin()
{
    // Detach before the CachedValue members are destroyed (see PluginParameterDetach.h).
    detachParametersFromCachedValues(*this);
    notifyListenersOfDeletion();
}

void KantusNoteRepeaterPlugin::setTempoBpm(double bpm) noexcept
{
    tempoBpm.store(std::isfinite(bpm) && bpm > 0.0 ? juce::jlimit(20.0, 300.0, bpm) : 120.0,
                   std::memory_order_relaxed);
}

void KantusNoteRepeaterPlugin::onBlockStart(const te::PluginRenderContext& fc)
{
    tempoPosition.set(fc.editTime.getStart());
    setTempoBpm(tempoPosition.getTempo());
}

void KantusNoteRepeaterPlugin::reset()
{
    eventCount = 0;
}

void KantusNoteRepeaterPlugin::midiPanic()
{
    requestMidiPanic();
}

void KantusNoteRepeaterPlugin::flushPluginStateToValueTree()
{
    KantusMidiFxBase::flushPluginStateToValueTree();
}

void KantusNoteRepeaterPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v, rateValue, repeatsValue, gateValue, decayValue);

    for (auto* parameter : getAutomatableParameters())
        parameter->updateFromAttachedValue();
}

void KantusNoteRepeaterPlugin::scheduleEvent(const Event& event) noexcept
{
    if (eventCount >= kMaxEvents)
        return;

    events[static_cast<std::size_t>(eventCount++)] = event;
}

void KantusNoteRepeaterPlugin::cancelFutureOns(int inputNote, int channel, bool removeSoundingOffs) noexcept
{
    std::array<std::uint64_t, 64> cancelledPairs {};
    int cancelledCount = 0;

    for (int i = 0; i < eventCount; ++i) {
        const auto& event = events[static_cast<std::size_t>(i)];

        if (event.isNoteOn && event.inputNote == inputNote && event.channel == channel
            && cancelledCount < 64) {
            cancelledPairs[static_cast<std::size_t>(cancelledCount++)] = event.pairId;
        }
    }

    auto isCancelledPair = [&](std::uint64_t pairId) noexcept {
        for (int c = 0; c < cancelledCount; ++c)
            if (cancelledPairs[static_cast<std::size_t>(c)] == pairId)
                return true;
        return false;
    };

    int write = 0;

    for (int i = 0; i < eventCount; ++i) {
        const auto& event = events[static_cast<std::size_t>(i)];

        if (event.inputNote == inputNote && event.channel == channel
            && (event.isNoteOn || removeSoundingOffs || isCancelledPair(event.pairId)))
            continue;

        events[static_cast<std::size_t>(write++)] = event;
    }

    eventCount = write;
}

void KantusNoteRepeaterPlugin::flushEvents(te::MidiMessageArray& midi, int numSamples,
                                           double blockSeconds) noexcept
{
    if (eventCount == 0)
        return;

    const double blockSamples = static_cast<double>(juce::jmax(1, numSamples));
    int write = 0;

    for (int i = 0; i < eventCount; ++i) {
        auto event = events[static_cast<std::size_t>(i)];

        if (event.samplesUntil < blockSamples) {
            const double time = juce::jlimit(0.0, blockSeconds, event.samplesUntil / midiSampleRate);
            const auto message = event.isNoteOn
                                     ? juce::MidiMessage::noteOn(event.channel, event.note,
                                                                 static_cast<juce::uint8>(event.velocity))
                                     : juce::MidiMessage::noteOff(event.channel, event.note);
            midi.addMidiMessage(message, time, {});
        } else {
            event.samplesUntil -= blockSamples;
            events[static_cast<std::size_t>(write++)] = event;
        }
    }

    eventCount = write;
}

void KantusNoteRepeaterPlugin::releaseAllNotes(te::MidiMessageArray* midi, double timeSeconds)
{
    if (midi != nullptr)
        for (int i = 0; i < eventCount; ++i) {
            const auto& event = events[static_cast<std::size_t>(i)];

            if (! event.isNoteOn)
                midi->addMidiMessage(juce::MidiMessage::noteOff(event.channel, event.note),
                                     timeSeconds, {});
        }

    eventCount = 0;
}

void KantusNoteRepeaterPlugin::processMidiBuffer(te::MidiMessageArray& midi, int numSamples,
                                                 double blockSeconds)
{
    const int rateIndex = juce::jlimit(0, kNumRates - 1,
                                       juce::roundToInt(parameterValue(rateParam, 1.0f)));
    const int repeats = juce::jlimit(1, 8, juce::roundToInt(parameterValue(repeatsParam, 3.0f)));
    const float gatePct = juce::jlimit(10.0f, 100.0f, parameterValue(gateParam, 50.0f));
    const float decayPct = juce::jlimit(0.0f, 100.0f, parameterValue(decayParam, 0.0f));

    const double bpm = getTempoBpm();
    const double stepSamples = juce::jmax(8.0, kRepeaterRateBeats[rateIndex] * (60.0 / juce::jmax(20.0, bpm))
                                                   * midiSampleRate);
    const double gateSamples = stepSamples * static_cast<double>(gatePct) / 100.0;
    const int blockSamples = juce::jmax(1, numSamples);

    const auto emitNow = [](Event event, te::MidiMessageArray& target, double time) {
        const auto message = event.isNoteOn
                                 ? juce::MidiMessage::noteOn(event.channel, event.note,
                                                             static_cast<juce::uint8>(event.velocity))
                                 : juce::MidiMessage::noteOff(event.channel, event.note);
        target.addMidiMessage(message, time, {});
    };

    const bool allNotesOff = midi.isAllNotesOff;
    captureInput(midi);
    if (allNotesOff)
        releaseAllNotes(&midi, 0.0);
    const int inputCount = inputScratch.size();

    flushEvents(midi, blockSamples, blockSeconds);

    for (int i = 0; i < inputCount; ++i) {
        const auto message = inputScratch[i];

        if (message.isNoteOn(false)) {
            const int inputNote = message.getNoteNumber();
            const int channel = message.getChannel();
            const int velocity = static_cast<int>(message.getVelocity());
            const double inputTime = message.getTimeStamp();
            const double inputOffsetSamples = juce::jmax(0.0, inputTime * midiSampleRate);
            cancelFutureOns(inputNote, channel, true);

            // A stale note-off flushed into this block before the retrigger must not cut the new repeat short.
            for (int m = midi.size(); --m >= 0;) {
                const auto& out = midi[m];
                if (out.isNoteOff(true) && out.getNoteNumber() == inputNote
                    && out.getChannel() == channel && out.getTimeStamp() >= inputTime)
                    midi.remove(m);
            }

            for (int r = 0; r < repeats; ++r) {
                const double decayFactor = repeats > 1
                                               ? 1.0 - static_cast<double>(decayPct) / 100.0
                                                         * static_cast<double>(r)
                                                         / static_cast<double>(repeats - 1)
                                               : 1.0;
                const std::uint64_t pairId = nextPairId++;

                Event on;
                on.pairId = pairId;
                on.inputNote = inputNote;
                on.channel = channel;
                on.note = inputNote;
                on.velocity = juce::jlimit(1, 127, juce::roundToInt(static_cast<double>(velocity) * decayFactor));
                on.samplesUntil = inputOffsetSamples + static_cast<double>(r) * stepSamples;
                on.isNoteOn = true;

                Event off = on;
                off.samplesUntil = on.samplesUntil + gateSamples;
                off.isNoteOn = false;

                const bool onInBlock = on.samplesUntil < static_cast<double>(blockSamples);
                const bool offInBlock = off.samplesUntil < static_cast<double>(blockSamples);
                const int neededSlots = (onInBlock ? 0 : 1) + (offInBlock ? 0 : 1);

                // Reserve the queue room before the repeat goes out: when it is full, this repeat and
                // every later one are skipped as a whole pair, so no note-on sounds without its note-off.
                if (eventCount + neededSlots > kMaxEvents) {
                    countDroppedNoteOns(repeats - r);
                    break;
                }

                if (onInBlock)
                    emitNow(on, midi, on.samplesUntil / midiSampleRate);
                else {
                    on.samplesUntil -= static_cast<double>(blockSamples);
                    scheduleEvent(on);
                }

                if (offInBlock)
                    emitNow(off, midi, off.samplesUntil / midiSampleRate);
                else {
                    off.samplesUntil -= static_cast<double>(blockSamples);
                    scheduleEvent(off);
                }
            }
        } else if (message.isNoteOff(true)) {
            cancelFutureOns(message.getNoteNumber(), message.getChannel());
        } else if (message.isAllNotesOff() || message.isAllSoundOff()) {
            releaseAllNotes(&midi, message.getTimeStamp());
            midi.addMidiMessage(message, {});
        } else {
            midi.addMidiMessage(message, {});
        }
    }

    if (midi.size() > 1)
        midi.sortByTimestamp();

    midi.isAllNotesOff = allNotesOff;
}

//==============================================================================
// KantusRandomizerPlugin
//==============================================================================
const char* KantusRandomizerPlugin::xmlTypeName = "kantusRandomizer";

juce::ValueTree KantusRandomizerPlugin::create()
{
    return te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
}

KantusRandomizerPlugin::KantusRandomizerPlugin(te::PluginCreationInfo info)
    : KantusMidiFxBase(info)
{
    for (auto& ch : activeOutNote)
        ch.fill(-1);
    auto* um = getUndoManager();

    const auto formatInt = [](float value) { return juce::String(juce::roundToInt(value)); };
    const auto formatPercent = [](float value) { return juce::String(juce::roundToInt(value)) + " %"; };

    pitchRangeValue.referTo(state, juce::Identifier("pitchRange"), um, 0.0f);
    pitchRangeParam = addParam("pitchRange", "Pitch Range",
                               juce::NormalisableRange<float> { 0.0f, 24.0f, 1.0f },
                               formatInt,
                               [](const juce::String& text) { return juce::jlimit(0.0f, 24.0f, text.getFloatValue()); });
    pitchRangeParam->attachToCurrentValue(pitchRangeValue);

    velocityRangeValue.referTo(state, juce::Identifier("velocityRange"), um, 0.0f);
    velocityRangeParam = addParam("velocityRange", "Velocity Range",
                                  juce::NormalisableRange<float> { 0.0f, 64.0f, 1.0f },
                                  formatInt,
                                  [](const juce::String& text) { return juce::jlimit(0.0f, 64.0f, text.getFloatValue()); });
    velocityRangeParam->attachToCurrentValue(velocityRangeValue);

    probabilityValue.referTo(state, juce::Identifier("probability"), um, 100.0f);
    probabilityParam = addParam("probability", "Chance",
                                juce::NormalisableRange<float> { 0.0f, 100.0f, 1.0f },
                                formatPercent,
                                [](const juce::String& text) { return juce::jlimit(0.0f, 100.0f, text.getFloatValue()); });
    probabilityParam->attachToCurrentValue(probabilityValue);

    seedValue.referTo(state, juce::Identifier("seed"), um, 1.0f);
    seedParam = addParam("seed", "Seed", juce::NormalisableRange<float> { 0.0f, 999.0f, 1.0f },
                         formatInt,
                         [](const juce::String& text) { return juce::jlimit(0.0f, 999.0f, text.getFloatValue()); });
    seedParam->attachToCurrentValue(seedValue);
}

KantusRandomizerPlugin::~KantusRandomizerPlugin()
{
    // Detach before the CachedValue members are destroyed (see PluginParameterDetach.h).
    detachParametersFromCachedValues(*this);
    notifyListenersOfDeletion();
}

std::uint64_t KantusRandomizerPlugin::hash(std::uint64_t value) noexcept
{
    value += 0x9E3779B97F4A7C15ull;
    value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ull;
    value = (value ^ (value >> 27)) * 0x94D049BB133111EBull;
    return value ^ (value >> 31);
}

void KantusRandomizerPlugin::reset()
{
    for (auto& ch : activeOutNote)
        ch.fill(-1);
}

void KantusRandomizerPlugin::midiPanic()
{
    requestMidiPanic();
}

void KantusRandomizerPlugin::flushPluginStateToValueTree()
{
    KantusMidiFxBase::flushPluginStateToValueTree();
}

void KantusRandomizerPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v, pitchRangeValue, velocityRangeValue, probabilityValue, seedValue);

    for (auto* parameter : getAutomatableParameters())
        parameter->updateFromAttachedValue();
}

void KantusRandomizerPlugin::releaseAllNotes(te::MidiMessageArray* midi, double timeSeconds)
{
    for (int ch = 0; ch < 16; ++ch) {
        for (int n = 0; n < 128; ++n) {
            const int out = activeOutNote[static_cast<std::size_t>(ch)][static_cast<std::size_t>(n)];

            if (out >= 0 && midi != nullptr)
                midi->addMidiMessage(juce::MidiMessage::noteOff(ch + 1, out), timeSeconds, {});

            activeOutNote[static_cast<std::size_t>(ch)][static_cast<std::size_t>(n)] = -1;
        }
    }
}

void KantusRandomizerPlugin::processMidiBuffer(te::MidiMessageArray& midi, int numSamples,
                                               double blockSeconds)
{
    juce::ignoreUnused(numSamples, blockSeconds);

    const int pitchRange = juce::jlimit(0, 24, juce::roundToInt(parameterValue(pitchRangeParam, 0.0f)));
    const int velocityRange = juce::jlimit(0, 64, juce::roundToInt(parameterValue(velocityRangeParam, 0.0f)));
    const int probability = juce::jlimit(0, 100, juce::roundToInt(parameterValue(probabilityParam, 100.0f)));
    const std::uint64_t seed = static_cast<std::uint64_t>(
        juce::jlimit(0, 999, juce::roundToInt(parameterValue(seedParam, 1.0f))));
    const std::int64_t blockStartSamples = static_cast<std::int64_t>(
        std::llround(currentBlockEditTimeSeconds * midiSampleRate));

    const bool allNotesOff = midi.isAllNotesOff;
    captureInput(midi);
    if (allNotesOff)
        releaseAllNotes(&midi, 0.0);
    const int inputCount = inputScratch.size();

    for (int i = 0; i < inputCount; ++i) {
        auto message = inputScratch[i];

        if (message.isNoteOn(false)) {
            const int chIdx = juce::jlimit(0, 15, message.getChannel() - 1);
            const int inputNote = juce::jlimit(0, 127, message.getNoteNumber());
            const int prevOut = activeOutNote[static_cast<std::size_t>(chIdx)][static_cast<std::size_t>(inputNote)];

            if (prevOut >= 0) {
                midi.addMidiMessage(juce::MidiMessage::noteOff(chIdx + 1, prevOut),
                                    message.getTimeStamp(), {});
            }

            int outNote = inputNote;
            int outVelocity = juce::jlimit(1, 127, static_cast<int>(message.getVelocity()));

            // Coordinate key: edit timeline position, note, channel and seed. A different
            // block split cannot change the result because position comes from fc.editTime.
            const std::int64_t offsetSamples = static_cast<std::int64_t>(
                juce::jmax(0, juce::roundToInt(message.getTimeStamp() * midiSampleRate)));
            const std::uint64_t timelineSample = static_cast<std::uint64_t>(
                std::max<std::int64_t>(0, blockStartSamples + offsetSamples));
            const std::uint64_t key = timelineSample
                                      ^ (seed * 0x9E3779B97F4A7C15ull)
                                      ^ (static_cast<std::uint64_t>(inputNote + 1) << 32)
                                      ^ static_cast<std::uint64_t>(chIdx + 1);

            const std::uint64_t roll = hash(key + 1) % 100ull;

            if (static_cast<int>(roll) < probability) {
                if (pitchRange > 0) {
                    const int span = pitchRange * 2 + 1;
                    const int offset = static_cast<int>(hash(key + 2) % static_cast<std::uint64_t>(span))
                                       - pitchRange;
                    outNote = juce::jlimit(0, 127, inputNote + offset);
                }

                if (velocityRange > 0) {
                    const int span = velocityRange * 2 + 1;
                    const int offset = static_cast<int>(hash(key + 3) % static_cast<std::uint64_t>(span))
                                       - velocityRange;
                    outVelocity = juce::jlimit(1, 127, outVelocity + offset);
                }
            }

            activeOutNote[static_cast<std::size_t>(chIdx)][static_cast<std::size_t>(inputNote)] = outNote;
            message.setNoteNumber(outNote);
            message.setVelocity(static_cast<float>(outVelocity) / 127.0f);
            midi.addMidiMessage(message, {});
        } else if (message.isNoteOff(true)) {
            const int chIdx = juce::jlimit(0, 15, message.getChannel() - 1);
            const int inputNote = juce::jlimit(0, 127, message.getNoteNumber());
            const int remembered = activeOutNote[static_cast<std::size_t>(chIdx)][static_cast<std::size_t>(inputNote)];
            message.setNoteNumber(remembered >= 0 ? remembered : inputNote);
            activeOutNote[static_cast<std::size_t>(chIdx)][static_cast<std::size_t>(inputNote)] = -1;
            midi.addMidiMessage(message, {});
        } else if (message.isAllNotesOff() || message.isAllSoundOff()) {
            releaseAllNotes(&midi, message.getTimeStamp());
            midi.addMidiMessage(message, {});
        } else {
            midi.addMidiMessage(message, {});
        }
    }

    midi.isAllNotesOff = allNotesOff;
}

//==============================================================================
// KantusVelocityProcessorPlugin
//==============================================================================
const char* KantusVelocityProcessorPlugin::xmlTypeName = "kantusVelocityProcessor";

juce::ValueTree KantusVelocityProcessorPlugin::create()
{
    return te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
}

KantusVelocityProcessorPlugin::KantusVelocityProcessorPlugin(te::PluginCreationInfo info)
    : KantusMidiFxBase(info)
{
    auto* um = getUndoManager();

    const auto formatInt = [](float value) { return juce::String(juce::roundToInt(value)); };
    const auto formatCurve = [](float value) {
        return (value > 0.0f ? "+" : "") + juce::String(juce::roundToInt(value));
    };
    const auto velocityFromString = [](const juce::String& text) {
        return juce::jlimit(1.0f, 127.0f, text.getFloatValue());
    };

    inLowValue.referTo(state, juce::Identifier("inLow"), um, 1.0f);
    inLowParam = addParam("inLow", "Input Low", juce::NormalisableRange<float> { 1.0f, 127.0f, 1.0f },
                          formatInt, velocityFromString);
    inLowParam->attachToCurrentValue(inLowValue);

    inHighValue.referTo(state, juce::Identifier("inHigh"), um, 127.0f);
    inHighParam = addParam("inHigh", "Input High", juce::NormalisableRange<float> { 1.0f, 127.0f, 1.0f },
                           formatInt, velocityFromString);
    inHighParam->attachToCurrentValue(inHighValue);

    outLowValue.referTo(state, juce::Identifier("outLow"), um, 1.0f);
    outLowParam = addParam("outLow", "Output Low", juce::NormalisableRange<float> { 1.0f, 127.0f, 1.0f },
                           formatInt, velocityFromString);
    outLowParam->attachToCurrentValue(outLowValue);

    outHighValue.referTo(state, juce::Identifier("outHigh"), um, 127.0f);
    outHighParam = addParam("outHigh", "Output High", juce::NormalisableRange<float> { 1.0f, 127.0f, 1.0f },
                            formatInt, velocityFromString);
    outHighParam->attachToCurrentValue(outHighValue);

    curveValue.referTo(state, juce::Identifier("curve"), um, 0.0f);
    curveParam = addParam("curve", "Curve", juce::NormalisableRange<float> { -100.0f, 100.0f, 1.0f },
                          formatCurve,
                          [](const juce::String& text) { return juce::jlimit(-100.0f, 100.0f, text.getFloatValue()); });
    curveParam->attachToCurrentValue(curveValue);
}

KantusVelocityProcessorPlugin::~KantusVelocityProcessorPlugin()
{
    // Detach before the CachedValue members are destroyed (see PluginParameterDetach.h).
    detachParametersFromCachedValues(*this);
    notifyListenersOfDeletion();
}

void KantusVelocityProcessorPlugin::reset()
{
}

void KantusVelocityProcessorPlugin::midiPanic()
{
}

void KantusVelocityProcessorPlugin::flushPluginStateToValueTree()
{
    KantusMidiFxBase::flushPluginStateToValueTree();
}

void KantusVelocityProcessorPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v, inLowValue, inHighValue, outLowValue, outHighValue, curveValue);

    for (auto* parameter : getAutomatableParameters())
        parameter->updateFromAttachedValue();
}

void KantusVelocityProcessorPlugin::releaseAllNotes(te::MidiMessageArray* midi, double timeSeconds)
{
    juce::ignoreUnused(midi, timeSeconds);
}

void KantusVelocityProcessorPlugin::processMidiBuffer(te::MidiMessageArray& midi, int numSamples,
                                                      double blockSeconds)
{
    juce::ignoreUnused(numSamples, blockSeconds);

    if (midi.isEmpty())
        return;

    const int inLow = juce::jlimit(1, 127, juce::roundToInt(parameterValue(inLowParam, 1.0f)));
    const int inHigh = juce::jlimit(1, 127, juce::roundToInt(parameterValue(inHighParam, 127.0f)));
    const int outLow = juce::jlimit(1, 127, juce::roundToInt(parameterValue(outLowParam, 1.0f)));
    const int outHigh = juce::jlimit(1, 127, juce::roundToInt(parameterValue(outHighParam, 127.0f)));
    const float curve = juce::jlimit(-100.0f, 100.0f, parameterValue(curveParam, 0.0f));

    const int inputLow = juce::jmin(inLow, inHigh);
    const int inputHigh = juce::jmax(inLow, inHigh);
    const int outputLow = juce::jmin(outLow, outHigh);
    const int outputHigh = juce::jmax(outLow, outHigh);
    const bool linearCurve = (curve == 0.0f);
    const double exponent = linearCurve ? 1.0 : std::pow(2.0, static_cast<double>(curve) / 50.0);

    for (int i = 0; i < midi.size(); ++i) {
        auto& message = midi[i];

        if (! message.isNoteOn(false))
            continue;

        const int velocity = static_cast<int>(message.getVelocity());
        double t = inputHigh > inputLow
                       ? static_cast<double>(velocity - inputLow)
                             / static_cast<double>(inputHigh - inputLow)
                       : (velocity >= inputLow ? 1.0 : 0.0);
        t = juce::jlimit(0.0, 1.0, t);
        if (! linearCurve)
            t = std::pow(t, exponent);
        const int mapped = juce::jlimit(1, 127,
                                        juce::roundToInt(static_cast<double>(outputLow)
                                                         + t * static_cast<double>(outputHigh - outputLow)));
        message.setVelocity(static_cast<float>(mapped) / 127.0f);
    }
}

//==============================================================================
// KantusModifierPlugin
//==============================================================================
const char* KantusModifierPlugin::xmlTypeName = "kantusModifier";

juce::ValueTree KantusModifierPlugin::create()
{
    return te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
}

KantusModifierPlugin::KantusModifierPlugin(te::PluginCreationInfo info)
    : KantusMidiFxBase(info)
{
    auto* um = getUndoManager();

    const auto formatInt = [](float value) { return juce::String(juce::roundToInt(value)); };
    const auto onOffToString = [](float value) { return value >= 0.5f ? juce::String("Invert")
                                                                      : juce::String("Normal"); };
    const auto onOffFromString = [](const juce::String& text) {
        return text.containsIgnoreCase("invert") ? 1.0f : 0.0f;
    };

    sourceCCValue.referTo(state, juce::Identifier("sourceCC"), um, 1.0f);
    sourceCCParam = addParam("sourceCC", "Source CC", juce::NormalisableRange<float> { 0.0f, 127.0f, 1.0f },
                             formatInt,
                             [](const juce::String& text) { return juce::jlimit(0.0f, 127.0f, text.getFloatValue()); });
    sourceCCParam->attachToCurrentValue(sourceCCValue);

    targetCCValue.referTo(state, juce::Identifier("targetCC"), um, 11.0f);
    targetCCParam = addParam("targetCC", "Target CC", juce::NormalisableRange<float> { 0.0f, 127.0f, 1.0f },
                             formatInt,
                             [](const juce::String& text) { return juce::jlimit(0.0f, 127.0f, text.getFloatValue()); });
    targetCCParam->attachToCurrentValue(targetCCValue);

    scaleValue.referTo(state, juce::Identifier("scale"), um, 100.0f);
    scaleParam = addParam("scale", "Scale", juce::NormalisableRange<float> { 0.0f, 200.0f, 1.0f },
                          [](float value) { return juce::String(juce::roundToInt(value)) + " %"; },
                          [](const juce::String& text) { return juce::jlimit(0.0f, 200.0f, text.getFloatValue()); });
    scaleParam->attachToCurrentValue(scaleValue);

    invertValue.referTo(state, juce::Identifier("invert"), um, 0.0f);
    invertParam = addParam("invert", "Polarity", juce::NormalisableRange<float> { 0.0f, 1.0f, 1.0f },
                           onOffToString, onOffFromString);
    invertParam->attachToCurrentValue(invertValue);
}

KantusModifierPlugin::~KantusModifierPlugin()
{
    // Detach before the CachedValue members are destroyed (see PluginParameterDetach.h).
    detachParametersFromCachedValues(*this);
    notifyListenersOfDeletion();
}

void KantusModifierPlugin::reset()
{
}

void KantusModifierPlugin::midiPanic()
{
}

void KantusModifierPlugin::flushPluginStateToValueTree()
{
    KantusMidiFxBase::flushPluginStateToValueTree();
}

void KantusModifierPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v, sourceCCValue, targetCCValue, scaleValue, invertValue);

    for (auto* parameter : getAutomatableParameters())
        parameter->updateFromAttachedValue();
}

void KantusModifierPlugin::releaseAllNotes(te::MidiMessageArray* midi, double timeSeconds)
{
    juce::ignoreUnused(midi, timeSeconds);
}

void KantusModifierPlugin::processMidiBuffer(te::MidiMessageArray& midi, int numSamples,
                                             double blockSeconds)
{
    juce::ignoreUnused(numSamples, blockSeconds);

    const int sourceCC = juce::jlimit(0, 127, juce::roundToInt(parameterValue(sourceCCParam, 1.0f)));
    const int targetCC = juce::jlimit(0, 127, juce::roundToInt(parameterValue(targetCCParam, 11.0f)));
    const float scale = juce::jlimit(0.0f, 200.0f, parameterValue(scaleParam, 100.0f));
    const bool invert = parameterValue(invertParam, 0.0f) >= 0.5f;

    for (int i = 0; i < midi.size(); ++i) {
        auto& message = midi[i];

        if (! message.isController() || message.getControllerNumber() != sourceCC)
            continue;

        int value = juce::jlimit(0, 127,
                                 juce::roundToInt(static_cast<double>(message.getControllerValue())
                                                  * static_cast<double>(scale) / 100.0));

        if (invert)
            value = 127 - value;

        const double time = message.getTimeStamp();
        const auto sourceId = message.mpeSourceID;
        auto remapped = juce::MidiMessage::controllerEvent(message.getChannel(), targetCC, value);
        remapped.setTimeStamp(time);
        message = te::MidiMessageWithSource(remapped, sourceId);
    }
}

//==============================================================================
// KantusModulatorPlugin
//==============================================================================
const char* KantusModulatorPlugin::xmlTypeName = "kantusModulator";

namespace {

/** Beats per cycle, aligned with KantusModulatorPlugin::getRateNames(). */
const double kModulatorRateBeats[] = { 1.0, 0.5, 0.75, 0.25, 2.0 };

/** CC grid: one point every 1/750 s (1.33 ms), whatever the buffer size. */
constexpr double kModulatorGridHz = 750.0;

} // namespace

juce::ValueTree KantusModulatorPlugin::create()
{
    return te::createValueTree(te::IDs::PLUGIN, te::IDs::type, xmlTypeName);
}

juce::StringArray KantusModulatorPlugin::getRateNames()
{
    return { "1/4", "1/8", "1/8D", "1/16", "1/2" };
}

juce::StringArray KantusModulatorPlugin::getShapeNames()
{
    return { "Sine", "Triangle", "Saw", "Square" };
}

KantusModulatorPlugin::KantusModulatorPlugin(te::PluginCreationInfo info)
    : KantusMidiFxBase(info)
{
    auto* um = getUndoManager();

    const auto rateToString = [](float value) {
        return getRateNames()[juce::jlimit(0, kNumRates - 1, juce::roundToInt(value))];
    };
    const auto rateFromString = [](const juce::String& text) {
        const int index = getRateNames().indexOf(text.trim(), true);
        return static_cast<float>(index >= 0 ? index : 0);
    };
    const auto shapeToString = [](float value) {
        return getShapeNames()[juce::jlimit(0, kNumShapes - 1, juce::roundToInt(value))];
    };
    const auto shapeFromString = [](const juce::String& text) {
        const int index = getShapeNames().indexOf(text.trim(), true);
        return static_cast<float>(index >= 0 ? index : 0);
    };

    ccNumberValue.referTo(state, juce::Identifier("ccNumber"), um, 11.0f);
    ccNumberParam = addParam("ccNumber", "CC", juce::NormalisableRange<float> { 0.0f, 127.0f, 1.0f },
                             [](float value) { return juce::String(juce::roundToInt(value)); },
                             [](const juce::String& text) { return juce::jlimit(0.0f, 127.0f, text.getFloatValue()); });
    ccNumberParam->attachToCurrentValue(ccNumberValue);

    rateValue.referTo(state, juce::Identifier("rate"), um, 0.0f);
    rateParam = addParam("rate", "Rate", juce::NormalisableRange<float> { 0.0f, 4.0f, 1.0f },
                         rateToString, rateFromString);
    rateParam->attachToCurrentValue(rateValue);

    shapeValueCache.referTo(state, juce::Identifier("shape"), um, 0.0f);
    shapeParam = addParam("shape", "Shape", juce::NormalisableRange<float> { 0.0f, 3.0f, 1.0f },
                          shapeToString, shapeFromString);
    shapeParam->attachToCurrentValue(shapeValueCache);

    depthValue.referTo(state, juce::Identifier("depth"), um, 64.0f);
    depthParam = addParam("depth", "Depth", juce::NormalisableRange<float> { 0.0f, 127.0f, 1.0f },
                          [](float value) { return juce::String(juce::roundToInt(value)); },
                          [](const juce::String& text) { return juce::jlimit(0.0f, 127.0f, text.getFloatValue()); });
    depthParam->attachToCurrentValue(depthValue);
}

KantusModulatorPlugin::~KantusModulatorPlugin()
{
    // Detach before the CachedValue members are destroyed (see PluginParameterDetach.h).
    detachParametersFromCachedValues(*this);
    notifyListenersOfDeletion();
}

void KantusModulatorPlugin::setTempoBpm(double bpm) noexcept
{
    tempoBpm.store(std::isfinite(bpm) && bpm > 0.0 ? juce::jlimit(20.0, 300.0, bpm) : 120.0,
                   std::memory_order_relaxed);
}

void KantusModulatorPlugin::onBlockStart(const te::PluginRenderContext& fc)
{
    tempoPosition.set(fc.editTime.getStart());
    setTempoBpm(tempoPosition.getTempo());
    blockStartBeats = tempoPosition.getBeats().inBeats();
}

void KantusModulatorPlugin::reset()
{
    runningSampleCount = 0;
    lastSentCcValue = -1;
}

void KantusModulatorPlugin::midiPanic()
{
    reset();
}

void KantusModulatorPlugin::flushPluginStateToValueTree()
{
    KantusMidiFxBase::flushPluginStateToValueTree();
}

void KantusModulatorPlugin::restorePluginStateFromValueTree(const juce::ValueTree& v)
{
    te::copyPropertiesToCachedValues(v, ccNumberValue, rateValue, shapeValueCache, depthValue);

    for (auto* parameter : getAutomatableParameters())
        parameter->updateFromAttachedValue();
}

void KantusModulatorPlugin::releaseAllNotes(te::MidiMessageArray* midi, double timeSeconds)
{
    juce::ignoreUnused(midi, timeSeconds);
}

float KantusModulatorPlugin::shapeValue(int shape, float position) noexcept
{
    const float wrapped = position - std::floor(position);

    switch (shape) {
        case 1: // Triangle
            return 1.0f - 4.0f * std::abs(wrapped - 0.5f);
        case 2: // Saw
            return 2.0f * wrapped - 1.0f;
        case 3: // Square
            return wrapped < 0.5f ? 1.0f : -1.0f;
        case 0:
        default:
            return std::sin(juce::MathConstants<float>::twoPi * wrapped);
    }
}

void KantusModulatorPlugin::processMidiBuffer(te::MidiMessageArray& midi, int numSamples,
                                              double blockSeconds)
{
    juce::ignoreUnused(blockSeconds);

    const int ccNumber = juce::jlimit(0, 127, juce::roundToInt(parameterValue(ccNumberParam, 11.0f)));
    const int rateIndex = juce::jlimit(0, kNumRates - 1, juce::roundToInt(parameterValue(rateParam, 0.0f)));
    const int shape = juce::jlimit(0, kNumShapes - 1, juce::roundToInt(parameterValue(shapeParam, 0.0f)));
    const float depth = juce::jlimit(0.0f, 127.0f, parameterValue(depthParam, 64.0f));

    if (depth == 0.0f) {
        if (lastSentCcValue != 64) {
            lastSentCcValue = 64;
            midi.addMidiMessage(juce::MidiMessage::controllerEvent(1, ccNumber, 64), 0.0, {});
            if (midi.size() > 1)
                midi.sortByTimestamp();
        }
        return;
    }

    // The tempo of this block comes from onBlockStart.
    const double bpm = getTempoBpm();
    const double secondsPerBeat = 60.0 / juce::jmax(20.0, bpm);
    const double cycleBeats = juce::jmax(1.0e-4, kModulatorRateBeats[rateIndex]);

    // The song clock: the edit position while the transport plays, this plugin's own sample
    // count while it is stopped. Both are sample counts, so the grid never depends on block size.
    const double fs = midiSampleRate;
    const std::int64_t blockStart = currentBlockIsPlaying
                                        ? std::llround(currentBlockEditTimeSeconds * fs)
                                        : currentBlockStartSamples;
    const std::int64_t blockEnd = blockStart + numSamples;

    // Grid point k sits at k / kModulatorGridHz seconds, rounded to a whole sample. Walking the grid
    // by index keeps the same points whichever way the block is split.
    const double gridSamples = fs / kModulatorGridHz;
    std::int64_t index = std::max<std::int64_t>(0, static_cast<std::int64_t>(
                                                       std::floor(static_cast<double>(blockStart) / gridSamples)));

    for (;; ++index) {
        const std::int64_t gridSample = std::llround(static_cast<double>(index) * gridSamples);

        if (gridSample >= blockEnd)
            break;

        if (gridSample < blockStart)
            continue;

        // The phase follows beats: from the edit's beat position while playing, so a tempo change
        // bends the rate without a jump, and from the plugin's own clock while stopped.
        const double beats = currentBlockIsPlaying
                                 ? blockStartBeats + static_cast<double>(gridSample - blockStart) / fs / secondsPerBeat
                                 : static_cast<double>(gridSample) / fs / secondsPerBeat;
        const double cyclePosition = beats / cycleBeats;
        const float phase = static_cast<float>(cyclePosition - std::floor(cyclePosition));

        const float bipolar = shapeValue(shape, phase);
        const int value = juce::jlimit(0, 127,
                                       juce::roundToInt(63.5 + 63.5 * static_cast<double>(bipolar)
                                                                   * static_cast<double>(depth) / 127.0));

        if (value == lastSentCcValue)
            continue;

        lastSentCcValue = value;
        midi.addMidiMessage(juce::MidiMessage::controllerEvent(1, ccNumber, value),
                            static_cast<double>(gridSample - blockStart) / fs, {});
    }

    if (midi.size() > 1)
        midi.sortByTimestamp();
}

} // namespace kantus
