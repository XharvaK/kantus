#include "tests/StudioDspSelfTests.h"

#include "dsp/MidiFxPlugins.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioFilterPlugin.h"
#include "dsp/StudioMeterPlugin.h"
#include "dsp/StudioModulationPlugin.h"
#include "dsp/StudioOscillatorPlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/TapeDelayPlugin.h"
#include "engine/AudioSession.h"
#include "engine/BuiltInEffects.h"
#include "engine/BuiltInPluginPresets.h"
#include "engine/CommandService.h"
#include "engine/DrummerGenerator.h"
#include "engine/PatchLibrary.h"
#include "engine/PlayerController.h"
#include "engine/PluginHostManager.h"
#include "engine/ProjectController.h"
#include "tests/RtAllocationProbe.h"
#include "ui/NewTracksDialog.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/BuiltInPluginViews.h"
#include "ui/views/KantusSynthEditorView.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <set>
#include <vector>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kSampleRate = 48000.0;
constexpr int kBlockSize = 512;
constexpr int kMiddleC = 60;

const te::PluginInitialisationInfo kInitInfo {
    te::TimePosition::fromSeconds(0.0), kSampleRate, kBlockSize
};

bool isFiniteBuffer(const juce::AudioBuffer<float>& buffer)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            if (! std::isfinite(buffer.getSample(channel, i)))
                return false;

    return true;
}

bool isExactSilence(const juce::AudioBuffer<float>& buffer)
{
    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            if (buffer.getSample(channel, i) != 0.0f)
                return false;

    return true;
}

float peakOf(const juce::AudioBuffer<float>& buffer)
{
    float peak = 0.0f;

    for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
        peak = juce::jmax(peak, buffer.getMagnitude(channel, 0, buffer.getNumSamples()));

    return peak;
}

juce::AudioBuffer<float> makeSine(int numSamples, float frequency, float amplitude)
{
    juce::AudioBuffer<float> buffer(2, numSamples);
    const double increment = juce::MathConstants<double>::twoPi * frequency / kSampleRate;

    for (int i = 0; i < numSamples; ++i) {
        const auto value = static_cast<float>(amplitude * std::sin(increment * static_cast<double>(i)));
        buffer.setSample(0, i, value);
        buffer.setSample(1, i, value);
    }

    return buffer;
}

void fillSine(juce::AudioBuffer<float>& buffer, float frequency, float amplitude)
{
    const double increment = juce::MathConstants<double>::twoPi * frequency / kSampleRate;

    for (int i = 0; i < buffer.getNumSamples(); ++i) {
        const auto value = static_cast<float>(amplitude * std::sin(increment * static_cast<double>(i)));

        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            buffer.setSample(channel, i, value);
    }
}

void render(te::Plugin& plugin, juce::AudioBuffer<float>& buffer, te::MidiMessageArray* midi = nullptr)
{
    te::MidiMessageArray localMidi;
    auto& midiBuffer = midi != nullptr ? *midi : localMidi;
    const te::TimeRange range(te::TimePosition::fromSeconds(0.0),
                              te::TimePosition::fromSeconds(static_cast<double>(buffer.getNumSamples())
                                                            / kSampleRate));
    te::PluginRenderContext context(&buffer, 0, buffer.getNumSamples(), &midiBuffer, 0.0, range,
                                    true, false, false, false);
    plugin.applyToBuffer(context);
}

void setParameter(te::Plugin& plugin, const juce::String& parameterID, float value)
{
    if (auto parameter = plugin.getAutomatableParameterByID(parameterID))
        parameter->setParameter(value, juce::sendNotificationSync);
}

te::Plugin::Ptr createPlugin(te::Edit& edit, const char* xmlTypeName)
{
    return edit.getPluginCache().createNewPlugin(xmlTypeName, {});
}

int countNoteOns(const te::MidiMessageArray& midi)
{
    int count = 0;

    for (const auto& message : midi)
        if (message.isNoteOn(false))
            ++count;

    return count;
}

int countNoteOffs(const te::MidiMessageArray& midi)
{
    int count = 0;

    for (const auto& message : midi)
        if (message.isNoteOff(true))
            ++count;

    return count;
}

std::vector<int> noteOnNumbers(const te::MidiMessageArray& midi)
{
    std::vector<int> notes;

    for (const auto& message : midi)
        if (message.isNoteOn(false))
            notes.push_back(message.getNoteNumber());

    return notes;
}

/** Sets the edit tempo for one scope and restores it on exit, so a test never leaks
    tempo state into the shared session. */
struct ScopedEditTempo {
    ScopedEditTempo(te::Edit& target, double bpm)
        : edit(target),
          previous(edit.tempoSequence.getTempo(0) != nullptr
                       ? edit.tempoSequence.getTempo(0)->getBpm()
                       : 120.0)
    {
        if (auto* tempo = edit.tempoSequence.getTempo(0))
            tempo->setBpm(bpm);
    }

    ~ScopedEditTempo()
    {
        if (auto* tempo = edit.tempoSequence.getTempo(0))
            tempo->setBpm(previous);
    }

    ScopedEditTempo(const ScopedEditTempo&) = delete;
    ScopedEditTempo& operator=(const ScopedEditTempo&) = delete;

    te::Edit& edit;
    double previous = 120.0;
};

int arpNoteOnsAtTempo(te::Edit& edit, double bpm)
{
    auto plugin = createPlugin(edit, KantusArpeggiatorPlugin::xmlTypeName);
    auto* arpeggiator = dynamic_cast<KantusArpeggiatorPlugin*>(plugin.get());

    if (arpeggiator == nullptr)
        return -1;

    ScopedEditTempo tempo(edit, bpm);
    arpeggiator->baseClassInitialise(kInitInfo);
    setParameter(*arpeggiator, "mode", 0.0f);          // Up
    setParameter(*arpeggiator, "rate", 2.0f);          // 1/8
    setParameter(*arpeggiator, "octaveRange", 1.0f);
    setParameter(*arpeggiator, "gatePct", 50.0f);
    setParameter(*arpeggiator, "swingPct", 50.0f);
    setParameter(*arpeggiator, "velocityMode", 0.0f);
    setParameter(*arpeggiator, "latch", 0.0f);
    arpeggiator->reset();

    int noteOns = 0;
    const int blocks = juce::roundToInt(2.0 * kSampleRate / static_cast<double>(kBlockSize));
    juce::AudioBuffer<float> audio(2, kBlockSize);

    for (int block = 0; block < blocks; ++block) {
        audio.clear();
        te::MidiMessageArray midi;

        if (block == 0)
            midi.addMidiMessage(juce::MidiMessage::noteOn(1, kMiddleC, static_cast<juce::uint8>(100)), 0.0, {});

        render(*arpeggiator, audio, &midi);
        noteOns += countNoteOns(midi);
    }

    arpeggiator->baseClassDeinitialise();
    return noteOns;
}

int tapeDelayEchoSampleAtTempo(te::Edit& edit, double bpm)
{
    auto plugin = createPlugin(edit, TapeDelayPlugin::xmlTypeName);

    if (plugin == nullptr)
        return -1;

    ScopedEditTempo tempo(edit, bpm);
    setParameter(*plugin, "syncDivision", 6.0f);       // 1/4
    setParameter(*plugin, "timeMs", 375.0f);
    setParameter(*plugin, "feedback", 0.0f);
    setParameter(*plugin, "lowCutHz", 20.0f);
    setParameter(*plugin, "highCutHz", 20000.0f);
    setParameter(*plugin, "pingPong", 0.0f);
    setParameter(*plugin, "wowFlutter", 0.0f);
    setParameter(*plugin, "ducking", 0.0f);
    setParameter(*plugin, "saturation", 0.0f);
    setParameter(*plugin, "mix", 100.0f);
    plugin->baseClassInitialise(kInitInfo);

    juce::AudioBuffer<float> audio(2, kBlockSize);
    audio.clear();
    render(*plugin, audio);

    // The delay time is smoothed from its initial value; reset now that the first block
    // has read the edit tempo, so the impulse sees the settled target.
    plugin->reset();

    const int totalSamples = static_cast<int>(kSampleRate);
    int written = 0;
    int peakIndex = -1;
    float peak = 0.0f;
    bool impulseSent = false;

    while (written < totalSamples) {
        audio.clear();

        if (! impulseSent) {
            audio.setSample(0, 0, 0.5f);
            audio.setSample(1, 0, 0.5f);
            impulseSent = true;
        }

        const auto before = written;
        render(*plugin, audio);

        for (int i = 0; i < audio.getNumSamples(); ++i) {
            const float value = std::abs(audio.getSample(0, i));

            if (value > peak) {
                peak = value;
                peakIndex = before + i;
            }
        }

        written += audio.getNumSamples();
    }

    plugin->baseClassDeinitialise();
    return peak > 1.0e-4f ? peakIndex : -1;
}

int tremoloPeriodSamplesAtTempo(te::Edit& edit, double bpm)
{
    auto plugin = createPlugin(edit, StudioModulationPlugin::xmlTypeName);

    if (plugin == nullptr)
        return -1;

    ScopedEditTempo tempo(edit, bpm);
    setParameter(*plugin, "mode", 3.0f);               // Tremolo
    setParameter(*plugin, "sync", 1.0f);
    setParameter(*plugin, "syncDivision", 0.0f);       // 1/4
    setParameter(*plugin, "depth", 100.0f);
    setParameter(*plugin, "feedback", 0.0f);
    setParameter(*plugin, "warmth", 0.0f);
    setParameter(*plugin, "stereoPhase", 0.0f);
    setParameter(*plugin, "mix", 100.0f);
    plugin->baseClassInitialise(kInitInfo);
    plugin->reset();

    const int totalSamples = static_cast<int>(4.0 * kSampleRate);
    std::vector<float> output;
    output.reserve(static_cast<std::size_t>(totalSamples));
    juce::AudioBuffer<float> audio(2, kBlockSize);

    while (static_cast<int>(output.size()) < totalSamples) {
        audio.clear();
        std::fill(audio.getWritePointer(0), audio.getWritePointer(0) + audio.getNumSamples(), 1.0f);
        std::fill(audio.getWritePointer(1), audio.getWritePointer(1) + audio.getNumSamples(), 1.0f);
        render(*plugin, audio);

        for (int i = 0; i < audio.getNumSamples(); ++i)
            output.push_back(audio.getSample(0, i));
    }

    plugin->baseClassDeinitialise();

    // The tremolo envelope swings between 0 and 1 and crosses 0.5 once per period going up.
    std::vector<int> risingCrossings;
    bool above = false;

    for (int i = 0; i < static_cast<int>(output.size()); ++i) {
        const bool nowAbove = output[static_cast<std::size_t>(i)] > 0.5f;

        if (nowAbove && ! above)
            risingCrossings.push_back(i);

        above = nowAbove;
    }

    // Skip the first crossing so the filter warm-up does not bias the interval.
    if (risingCrossings.size() < 3)
        return -1;

    double totalGap = 0.0;

    for (std::size_t i = 2; i < risingCrossings.size(); ++i)
        totalGap += static_cast<double>(risingCrossings[i] - risingCrossings[i - 1]);

    return juce::roundToInt(totalGap / static_cast<double>(risingCrossings.size() - 2));
}

int scaleSnappedNoteFor(te::Edit& edit, int inputNote, float semitones, float scale, float rootKey)
{
    auto plugin = createPlugin(edit, KantusMidiTransposerPlugin::xmlTypeName);

    if (plugin == nullptr)
        return -1;

    plugin->baseClassInitialise(kInitInfo);
    setParameter(*plugin, "semitones", semitones);
    setParameter(*plugin, "rootKey", rootKey);
    setParameter(*plugin, "scaleSnap", scale);
    setParameter(*plugin, "velMin", 1.0f);
    setParameter(*plugin, "velMax", 127.0f);

    juce::AudioBuffer<float> audio(2, kBlockSize);
    audio.clear();
    te::MidiMessageArray midi;
    midi.addMidiMessage(juce::MidiMessage::noteOn(1, inputNote, static_cast<juce::uint8>(100)), 0.0, {});
    render(*plugin, audio, &midi);

    const auto notes = noteOnNumbers(midi);
    plugin->baseClassDeinitialise();

    return notes.empty() ? -1 : notes.front();
}

/** Runs one transposer across a held note, changes a parameter mid-hold, then releases the
    key. Returns every note-off number the plugin emitted after the change. */
std::vector<int> noteOffsAfterMidHoldChange(te::Edit& edit, float firstSemitones,
                                            float secondSemitones, float scale)
{
    auto plugin = createPlugin(edit, KantusMidiTransposerPlugin::xmlTypeName);

    if (plugin == nullptr)
        return {};

    plugin->baseClassInitialise(kInitInfo);
    setParameter(*plugin, "semitones", firstSemitones);
    setParameter(*plugin, "rootKey", 0.0f);
    setParameter(*plugin, "scaleSnap", 0.0f);
    setParameter(*plugin, "velMin", 1.0f);
    setParameter(*plugin, "velMax", 127.0f);

    juce::AudioBuffer<float> audio(2, kBlockSize);

    {
        audio.clear();
        te::MidiMessageArray midi;
        midi.addMidiMessage(juce::MidiMessage::noteOn(1, kMiddleC, static_cast<juce::uint8>(100)), 0.0, {});
        render(*plugin, audio, &midi);
    }

    setParameter(*plugin, "semitones", secondSemitones);
    setParameter(*plugin, "scaleSnap", scale);

    std::vector<int> offs;
    {
        audio.clear();
        te::MidiMessageArray midi;
        midi.addMidiMessage(juce::MidiMessage::noteOff(1, kMiddleC), 0.0, {});
        render(*plugin, audio, &midi);

        for (const auto& message : midi)
            if (message.isNoteOff(true))
                offs.push_back(message.getNoteNumber());
    }

    plugin->baseClassDeinitialise();
    return offs;
}

int transposedNoteFor(const char* xmlTypeName, int inputNote, float semitones, te::Edit& edit)
{
    auto plugin = createPlugin(edit, xmlTypeName);

    if (plugin == nullptr)
        return -1;

    plugin->baseClassInitialise(kInitInfo);
    setParameter(*plugin, "semitones", semitones);
    setParameter(*plugin, "rootKey", 0.0f);
    setParameter(*plugin, "scaleSnap", 0.0f);
    setParameter(*plugin, "velMin", 1.0f);
    setParameter(*plugin, "velMax", 127.0f);

    juce::AudioBuffer<float> audio(2, kBlockSize);
    audio.clear();
    te::MidiMessageArray midi;
    midi.addMidiMessage(juce::MidiMessage::noteOn(1, inputNote, static_cast<juce::uint8>(100)), 0.0, {});
    render(*plugin, audio, &midi);

    const auto notes = noteOnNumbers(midi);
    plugin->baseClassDeinitialise();

    return notes.empty() ? -1 : notes.front();
}

//==============================================================================
void testInstantiation(te::Edit& edit, const CheckFn& check)
{
    struct Entry {
        const char* typeName;
        const char* label;
    };

    const Entry entries[] = {
        { StudioReverbPlugin::xmlTypeName, "StudioReverb" },
        { TapeDelayPlugin::xmlTypeName, "TapeDelay" },
        { StudioModulationPlugin::xmlTypeName, "StudioModulation" },
        { KantusArpeggiatorPlugin::xmlTypeName, "Arpeggiator" },
        { KantusChordTriggerPlugin::xmlTypeName, "ChordTrigger" },
        { KantusMidiTransposerPlugin::xmlTypeName, "MidiTransposer" },
    };

    for (const auto& entry : entries) {
        auto plugin = createPlugin(edit, entry.typeName);
        const bool ok = plugin != nullptr
                        && plugin->getPluginType() == juce::String(entry.typeName)
                        && plugin->getVendor() == "Kantus"
                        && plugin->getName().isNotEmpty()
                        && plugin->getShortName(8).isNotEmpty();

        check(juce::String("StudioDsp_Instantiates_") + entry.label, ok);
    }
}

void testEffectSilentInAndSineOut(te::Edit& edit, const char* xmlTypeName, const juce::String& label,
                                  const CheckFn& check)
{
    auto plugin = createPlugin(edit, xmlTypeName);

    if (plugin == nullptr) {
        check("StudioDsp_" + label + "_Instantiation", false);
        return;
    }

    plugin->baseClassInitialise(kInitInfo);

    juce::AudioBuffer<float> silent(2, kBlockSize);
    silent.clear();
    render(*plugin, silent);
    const bool silentOk = isFiniteBuffer(silent) && isExactSilence(silent);

    auto sine = makeSine(kBlockSize, 440.0f, 0.35f);
    render(*plugin, sine);
    const bool sineOk = isFiniteBuffer(sine) && peakOf(sine) > 1.0e-4f;

    plugin->baseClassDeinitialise();

    check("StudioDsp_" + label + "_ExactSilenceAndSinePass", silentOk && sineOk);
}

//==============================================================================
void testReverbModesAndPresets(te::Edit& edit, const CheckFn& check)
{
    auto plugin = createPlugin(edit, StudioReverbPlugin::xmlTypeName);

    if (plugin == nullptr) {
        check("StudioDsp_Reverb_Instantiation", false);
        return;
    }

    plugin->baseClassInitialise(kInitInfo);

    bool modesFinite = true;

    for (int mode = 0; mode < StudioReverbPlugin::kNumModes; ++mode) {
        setParameter(*plugin, "mode", static_cast<float>(mode));
        plugin->reset();
        auto buffer = makeSine(kBlockSize, 330.0f, 0.3f);
        render(*plugin, buffer);
        modesFinite = modesFinite && isFiniteBuffer(buffer);
    }

    check("StudioDsp_Reverb_AllModesStayFinite", modesFinite);

    const auto& presets = BuiltInPluginPresets::getPresets(StudioReverbPlugin::xmlTypeName);
    bool countOk = presets.size() == 18u;
    bool complete = true;
    bool presetsFinite = true;

    for (const auto& preset : presets) {
        if (preset.values.size() != 11u)
            complete = false;

        for (const auto& value : preset.values) {
            if (plugin->getAutomatableParameterByID(value.paramID) == nullptr)
                complete = false;

            setParameter(*plugin, value.paramID, value.value);
        }

        plugin->reset();
        auto buffer = makeSine(kBlockSize, 220.0f, 0.4f);
        render(*plugin, buffer);
        presetsFinite = presetsFinite && isFiniteBuffer(buffer);
    }

    check("StudioDsp_Reverb_18CompletePresetsStayFinite", countOk && complete && presetsFinite);

    plugin->baseClassDeinitialise();
}

void testReverbTailDecay(te::Edit& edit, const CheckFn& check)
{
    auto plugin = createPlugin(edit, StudioReverbPlugin::xmlTypeName);

    if (plugin == nullptr) {
        check("StudioDsp_ReverbTail_Instantiation", false);
        return;
    }

    plugin->baseClassInitialise(kInitInfo);

    const float decaySeconds = 1.0f;
    setParameter(*plugin, "mode", 0.0f);
    setParameter(*plugin, "preDelayMs", 0.0f);
    setParameter(*plugin, "decaySec", decaySeconds);
    setParameter(*plugin, "size", 40.0f);
    setParameter(*plugin, "dampingHz", 18000.0f);
    setParameter(*plugin, "lowCutHz", 20.0f);
    setParameter(*plugin, "highCutHz", 20000.0f);
    setParameter(*plugin, "modDepth", 0.0f);
    setParameter(*plugin, "width", 100.0f);
    setParameter(*plugin, "dryPct", 0.0f);
    setParameter(*plugin, "wetPct", 100.0f);
    plugin->reset();

    juce::AudioBuffer<float> impulse(2, kBlockSize);
    impulse.clear();
    impulse.setSample(0, 0, 0.9f);
    impulse.setSample(1, 0, 0.9f);
    render(*plugin, impulse);

    const int tailBlocks = juce::roundToInt((static_cast<double>(decaySeconds) + 2.0) * kSampleRate
                                            / static_cast<double>(kBlockSize));
    float lastPeak = 0.0f;
    bool finite = true;

    for (int block = 0; block < tailBlocks; ++block) {
        juce::AudioBuffer<float> silence(2, kBlockSize);
        silence.clear();
        render(*plugin, silence);
        finite = finite && isFiniteBuffer(silence);

        if (block >= tailBlocks - 4)
            lastPeak = juce::jmax(lastPeak, peakOf(silence));
    }

    check("StudioDsp_ReverbTailDecaysBelowMinus60dB", finite && lastPeak < 1.0e-3f);

    plugin->baseClassDeinitialise();
}

//==============================================================================
void testReverbImpulseMode(te::Edit& edit, const CheckFn& check)
{
    auto plugin = createPlugin(edit, StudioReverbPlugin::xmlTypeName);
    auto* reverb = dynamic_cast<StudioReverbPlugin*>(plugin.get());

    if (reverb == nullptr) {
        check("StudioDsp_ReverbIrMode_Instantiation", false);
        return;
    }

    reverb->baseClassInitialise(kInitInfo);
    const bool loaded = reverb->loadBundledImpulseResponse();

    setParameter(*reverb, "mode", 5.0f);               // IR Studio
    setParameter(*reverb, "preDelayMs", 0.0f);
    setParameter(*reverb, "size", 50.0f);
    setParameter(*reverb, "dryPct", 0.0f);
    setParameter(*reverb, "wetPct", 100.0f);
    reverb->reset();

    // The impulse response loads on a background thread; a headless render waits for it.
    reverb->waitForImpulseResponse(2000);

    juce::AudioBuffer<float> impulse(2, kBlockSize);
    impulse.clear();
    impulse.setSample(0, 0, 0.9f);
    impulse.setSample(1, 0, 0.9f);
    render(*reverb, impulse);

    bool finite = isFiniteBuffer(impulse);

    for (int block = 0; block < 64; ++block) {
        juce::AudioBuffer<float> silence(2, kBlockSize);
        silence.clear();
        render(*reverb, silence);
        finite = finite && isFiniteBuffer(silence);
    }

    const bool hasIr = reverb->hasImpulseResponse();
    reverb->baseClassDeinitialise();

    // The bundled resources/impulses WAV must load, and IR processing must stay
    // finite (the convolution engine builds its partitions on a background thread).
    check("StudioDsp_ReverbIrModeLoadsBundledImpulseAndStaysFinite", loaded && hasIr && finite);
}

//==============================================================================
void testTapeDelayFeedbackBound(te::Edit& edit, const CheckFn& check)
{
    auto plugin = createPlugin(edit, TapeDelayPlugin::xmlTypeName);

    if (plugin == nullptr) {
        check("StudioDsp_TapeDelay_Instantiation", false);
        return;
    }

    plugin->baseClassInitialise(kInitInfo);

    setParameter(*plugin, "syncDivision", 0.0f);
    setParameter(*plugin, "timeMs", 250.0f);
    setParameter(*plugin, "feedback", 96.0f);
    setParameter(*plugin, "lowCutHz", 200.0f);
    setParameter(*plugin, "highCutHz", 4000.0f);
    setParameter(*plugin, "pingPong", 0.0f);
    setParameter(*plugin, "wowFlutter", 40.0f);
    setParameter(*plugin, "ducking", 0.0f);
    setParameter(*plugin, "saturation", 100.0f);
    setParameter(*plugin, "mix", 100.0f);
    plugin->reset();

    const int blocks = juce::roundToInt(30.0 * kSampleRate / static_cast<double>(kBlockSize));
    float maximum = 0.0f;
    bool finite = true;

    juce::AudioBuffer<float> buffer(2, kBlockSize);

    for (int block = 0; block < blocks; ++block) {
        fillSine(buffer, 220.0f, 0.8f);
        render(*plugin, buffer);
        finite = finite && isFiniteBuffer(buffer);
        maximum = juce::jmax(maximum, peakOf(buffer));
    }

    check("StudioDsp_TapeDelay96PercentFeedbackStaysBounded",
          finite && std::isfinite(maximum) && maximum < 8.0f && maximum > 0.01f);

    plugin->baseClassDeinitialise();
}

//==============================================================================
void testArpeggiator(te::Edit& edit, const CheckFn& check)
{
    auto plugin = createPlugin(edit, KantusArpeggiatorPlugin::xmlTypeName);
    auto* arpeggiator = dynamic_cast<KantusArpeggiatorPlugin*>(plugin.get());

    if (arpeggiator == nullptr) {
        check("StudioDsp_Arpeggiator_Instantiation", false);
        return;
    }

    arpeggiator->baseClassInitialise(kInitInfo);
    arpeggiator->setTempoBpm(120.0);
    setParameter(*arpeggiator, "mode", 0.0f);          // Up
    setParameter(*arpeggiator, "rate", 5.0f);          // 1/16
    setParameter(*arpeggiator, "octaveRange", 1.0f);
    setParameter(*arpeggiator, "gatePct", 80.0f);
    setParameter(*arpeggiator, "swingPct", 50.0f);
    setParameter(*arpeggiator, "velocityMode", 0.0f);
    setParameter(*arpeggiator, "latch", 0.0f);
    arpeggiator->reset();

    int noteOns = 0;
    int noteOffs = 0;
    const int blocks = juce::roundToInt(2.0 * kSampleRate / static_cast<double>(kBlockSize));

    juce::AudioBuffer<float> audio(2, kBlockSize);

    for (int block = 0; block < blocks; ++block) {
        audio.clear();
        te::MidiMessageArray midi;

        if (block == 0)
            midi.addMidiMessage(juce::MidiMessage::noteOn(1, kMiddleC, static_cast<juce::uint8>(100)), 0.0, {});

        render(*arpeggiator, audio, &midi);
        noteOns += countNoteOns(midi);
        noteOffs += countNoteOffs(midi);
    }

    // Release the key and give the last scheduled note-off a block to flush.
    {
        audio.clear();
        te::MidiMessageArray midi;
        midi.addMidiMessage(juce::MidiMessage::noteOff(1, kMiddleC), 0.0, {});
        render(*arpeggiator, audio, &midi);
        noteOns += countNoteOns(midi);
        noteOffs += countNoteOffs(midi);

        audio.clear();
        te::MidiMessageArray flushMidi;
        render(*arpeggiator, audio, &flushMidi);
        noteOns += countNoteOns(flushMidi);
        noteOffs += countNoteOffs(flushMidi);
    }

    arpeggiator->baseClassDeinitialise();

    check("StudioDsp_ArpeggiatorSixteenthsAt120Bpm", noteOns >= 6 && noteOffs >= 6 && noteOffs <= noteOns);
}

void testChordTrigger(te::Edit& edit, const CheckFn& check)
{
    auto plugin = createPlugin(edit, KantusChordTriggerPlugin::xmlTypeName);
    auto* chords = dynamic_cast<KantusChordTriggerPlugin*>(plugin.get());

    if (chords == nullptr) {
        check("StudioDsp_ChordTrigger_Instantiation", false);
        return;
    }

    chords->baseClassInitialise(kInitInfo);
    setParameter(*chords, "voicing", 1.0f);            // Major
    setParameter(*chords, "rootKey", 0.0f);
    setParameter(*chords, "smartDiatonic", 0.0f);
    setParameter(*chords, "spread", 0.0f);
    setParameter(*chords, "strumMs", 0.0f);
    chords->reset();

    juce::AudioBuffer<float> audio(2, kBlockSize);
    audio.clear();
    te::MidiMessageArray midi;
    midi.addMidiMessage(juce::MidiMessage::noteOn(1, kMiddleC, static_cast<juce::uint8>(100)), 0.0, {});
    render(*chords, audio, &midi);

    const auto notes = noteOnNumbers(midi);
    const bool hasRoot = std::find(notes.begin(), notes.end(), kMiddleC) != notes.end();
    const bool hasThird = std::find(notes.begin(), notes.end(), kMiddleC + 4) != notes.end();
    const bool hasFifth = std::find(notes.begin(), notes.end(), kMiddleC + 7) != notes.end();

    chords->baseClassDeinitialise();

    check("StudioDsp_ChordTriggerMajorAddsThirdAndFifth",
          notes.size() >= 3 && hasRoot && hasThird && hasFifth);
}

void testMidiTransposer(te::Edit& edit, const CheckFn& check)
{
    const int plusTwelve = transposedNoteFor(KantusMidiTransposerPlugin::xmlTypeName, kMiddleC, 12.0f, edit);
    const int plusTwo = transposedNoteFor(KantusMidiTransposerPlugin::xmlTypeName, kMiddleC, 2.0f, edit);

    // C4 is MIDI 60, so +12 is C5 (72) and +2 is D4 (62). The brief's
    // "+12 emits D4" reads as a one octave shift plus a tone; both checks
    // pin the exact semitone behaviour.
    check("StudioDsp_MidiTransposerPlus12EmitsC5", plusTwelve == 72);
    check("StudioDsp_MidiTransposerPlus2EmitsD4", plusTwo == 62);

    // 2F-03: the named scale must be the table row the names promise.
    const int majorE = scaleSnappedNoteFor(edit, 64, 0.0f, 1.0f, 0.0f);   // E in Major
    const int majorGSharp = scaleSnappedNoteFor(edit, 68, 0.0f, 1.0f, 0.0f); // G# in Major
    const int pentatonicF = scaleSnappedNoteFor(edit, 65, 0.0f, 6.0f, 0.0f); // F in Major Pentatonic
    check("StudioDsp_MidiTransposerScaleSnapUsesTheNamedScale",
          majorE == 64 && majorGSharp == 67 && pentatonicF == 64);

    // A held note keeps its transposed note-off when the parameters change mid-hold.
    const auto offsSemitones = noteOffsAfterMidHoldChange(edit, 7.0f, 2.0f, 0.0f);
    const auto offsScale = noteOffsAfterMidHoldChange(edit, 7.0f, 7.0f, 1.0f);
    const bool semitoneOffKeepsG = std::find(offsSemitones.begin(), offsSemitones.end(), 67)
                                   != offsSemitones.end()
                                   && std::find(offsSemitones.begin(), offsSemitones.end(), 62)
                                          == offsSemitones.end();
    const bool scaleOffKeepsG = std::find(offsScale.begin(), offsScale.end(), 67)
                                != offsScale.end();
    check("StudioDsp_MidiTransposerKeepsNoteOffsAfterParamChange", semitoneOffKeepsG && scaleOffKeepsG);
}

//==============================================================================
// 2F-02: Up, Down and Up & Down follow MIDI pitch, not key-down order.
void collectDescendants(juce::Component& root, std::vector<juce::Component*>& out)
{
    for (auto* child : root.getChildren()) {
        if (child == nullptr)
            continue;

        out.push_back(child);
        collectDescendants(*child, out);
    }
}

juce::ComboBox* findComboBoxWithItem(juce::Component& root, const juce::String& itemText)
{
    std::vector<juce::Component*> all;
    collectDescendants(root, all);

    for (auto* component : all)
        if (auto* box = dynamic_cast<juce::ComboBox*>(component))
            for (int i = 0; i < box->getNumItems(); ++i)
                if (box->getItemText(i) == itemText)
                    return box;

    return nullptr;
}

juce::TextButton* findTextButton(juce::Component& root, const juce::String& text)
{
    std::vector<juce::Component*> all;
    collectDescendants(root, all);

    for (auto* component : all)
        if (auto* button = dynamic_cast<juce::TextButton*>(component))
            if (button->getButtonText() == text)
                return button;

    return nullptr;
}

std::vector<int> collectArpStepNotes(te::Edit& edit, int mode,
                                     const std::vector<int>& heldNotes, int wantedSteps)
{
    auto plugin = createPlugin(edit, KantusArpeggiatorPlugin::xmlTypeName);
    auto* arpeggiator = dynamic_cast<KantusArpeggiatorPlugin*>(plugin.get());

    if (arpeggiator == nullptr)
        return {};

    arpeggiator->baseClassInitialise(kInitInfo);
    setParameter(*arpeggiator, "mode", static_cast<float>(mode));
    setParameter(*arpeggiator, "rate", 2.0f);          // 1/8
    setParameter(*arpeggiator, "octaveRange", 1.0f);
    setParameter(*arpeggiator, "gatePct", 50.0f);
    setParameter(*arpeggiator, "swingPct", 50.0f);
    setParameter(*arpeggiator, "velocityMode", 0.0f);
    setParameter(*arpeggiator, "latch", 0.0f);
    arpeggiator->reset();

    std::vector<int> steps;
    juce::AudioBuffer<float> audio(2, kBlockSize);
    const int maxBlocks = static_cast<int>(4.0 * kSampleRate / static_cast<double>(kBlockSize));

    for (int block = 0; block < maxBlocks && static_cast<int>(steps.size()) < wantedSteps; ++block) {
        audio.clear();
        te::MidiMessageArray midi;

        if (block == 0)
            for (const int note : heldNotes)
                midi.addMidiMessage(juce::MidiMessage::noteOn(1, note, static_cast<juce::uint8>(100)), 0.0, {});

        render(*arpeggiator, audio, &midi);

        for (const auto& message : midi)
            if (message.isNoteOn(false) && static_cast<int>(steps.size()) < wantedSteps)
                steps.push_back(message.getNoteNumber());
    }

    arpeggiator->baseClassDeinitialise();
    return steps;
}

void testArpeggiatorPitchOrder(te::Edit& edit, const CheckFn& check)
{
    const std::vector<int> held { 64, 60, 67 };
    const auto up = collectArpStepNotes(edit, 0, held, 3);
    const auto down = collectArpStepNotes(edit, 1, held, 3);
    const auto upDown = collectArpStepNotes(edit, 2, held, 3);

    const bool upSorted = up.size() == 3 && up[0] == 60 && up[1] == 64 && up[2] == 67;
    const bool downSorted = down.size() == 3 && down[0] == 67 && down[1] == 64 && down[2] == 60;
    const bool upDownSorted = upDown.size() == 3 && upDown[0] == 60 && upDown[1] == 64
                              && upDown[2] == 67;
    check("StudioDsp_ArpeggiatorSortsHeldNotesByPitch", upSorted && downSorted && upDownSorted);
}

void testArpeggiatorEditorControls(te::Edit& edit, const CheckFn& check)
{
    auto plugin = createPlugin(edit, KantusArpeggiatorPlugin::xmlTypeName);
    auto* arpeggiator = dynamic_cast<KantusArpeggiatorPlugin*>(plugin.get());

    if (arpeggiator == nullptr) {
        check("StudioDsp_ArpeggiatorEditorVelocityModeAndPanic", false);
        return;
    }

    NormaLookAndFeel laf;
    auto editor = createBuiltInEditorComponent(*plugin, laf);

    if (editor == nullptr) {
        check("StudioDsp_ArpeggiatorEditorVelocityModeAndPanic", false);
        return;
    }

    editor->setSize(560, 320);
    editor->resized();

    auto* velocityBox = findComboBoxWithItem(*editor, "Fixed");
    auto* panicButton = findTextButton(*editor, "Panic");
    const bool controlsPresent = velocityBox != nullptr && panicButton != nullptr
                                 && ! velocityBox->getBounds().isEmpty()
                                 && ! panicButton->getBounds().isEmpty()
                                 && editor->getLocalBounds().contains(velocityBox->getBounds())
                                 && editor->getLocalBounds().contains(panicButton->getBounds());

    bool velocityModeApplied = false;
    if (velocityBox != nullptr) {
        velocityBox->setSelectedId(2, juce::sendNotificationSync);
        if (auto param = arpeggiator->getAutomatableParameterByID("velocityMode"))
            velocityModeApplied = param->getCurrentValue() >= 0.5f;
    }

    arpeggiator->baseClassInitialise(kInitInfo);
    setParameter(*arpeggiator, "mode", 0.0f);
    setParameter(*arpeggiator, "rate", 2.0f);
    setParameter(*arpeggiator, "octaveRange", 1.0f);
    setParameter(*arpeggiator, "gatePct", 50.0f);
    setParameter(*arpeggiator, "fixedVelocity", 90.0f);
    setParameter(*arpeggiator, "latch", 0.0f);
    arpeggiator->reset();

    juce::AudioBuffer<float> audio(2, kBlockSize);
    int fixedVelocitySeen = -1;
    {
        audio.clear();
        te::MidiMessageArray midi;
        midi.addMidiMessage(juce::MidiMessage::noteOn(1, kMiddleC, static_cast<juce::uint8>(100)), 0.0, {});
        render(*arpeggiator, audio, &midi);

        for (const auto& message : midi)
            if (message.isNoteOn(false) && fixedVelocitySeen < 0)
                fixedVelocitySeen = static_cast<int>(message.getVelocity());
    }

    setParameter(*arpeggiator, "latch", 1.0f);
    arpeggiator->reset();
    int notesBeforePanic = 0;
    {
        audio.clear();
        te::MidiMessageArray midi;
        midi.addMidiMessage(juce::MidiMessage::noteOn(1, kMiddleC, static_cast<juce::uint8>(100)), 0.0, {});
        render(*arpeggiator, audio, &midi);
        for (const auto& message : midi)
            if (message.isNoteOn(false))
                ++notesBeforePanic;
    }

    if (panicButton != nullptr) {
        panicButton->onClick();
        juce::MessageManager::getInstance()->runDispatchLoopUntil(10);
    }

    int notesAfterPanic = 0;
    for (int block = 0; block < 48; ++block) {
        audio.clear();
        te::MidiMessageArray midi;
        render(*arpeggiator, audio, &midi);
        for (const auto& message : midi)
            if (message.isNoteOn(false))
                ++notesAfterPanic;
    }

    arpeggiator->baseClassDeinitialise();

    check("StudioDsp_ArpeggiatorEditorVelocityModeAndPanic",
          controlsPresent && velocityModeApplied && fixedVelocitySeen == 90
              && notesBeforePanic > 0 && notesAfterPanic == 0);
}

//==============================================================================
void testTempoFollowsEdit(te::Engine& engine, const CheckFn& check)
{
    auto edit = te::Edit::createSingleTrackEdit(engine);

    if (edit == nullptr) {
        check("StudioDsp_ArpeggiatorFollowsEditTempo", false);
        check("StudioDsp_TapeDelayFollowsEditTempo", false);
        check("StudioDsp_StudioModulationFollowsEditTempo", false);
        return;
    }

    const int arp90 = arpNoteOnsAtTempo(*edit, 90.0);
    const int arp150 = arpNoteOnsAtTempo(*edit, 150.0);
    check("StudioDsp_ArpeggiatorFollowsEditTempo",
          arp90 >= 5 && arp90 <= 7 && arp150 >= 9 && arp150 <= 11 && arp150 > arp90 + 2);

    const int delay90 = tapeDelayEchoSampleAtTempo(*edit, 90.0);
    const int delay150 = tapeDelayEchoSampleAtTempo(*edit, 150.0);
    const int expected90 = juce::roundToInt(60.0 / 90.0 * kSampleRate);
    const int expected150 = juce::roundToInt(60.0 / 150.0 * kSampleRate);
    check("StudioDsp_TapeDelayFollowsEditTempo",
          std::abs(delay90 - expected90) <= 64 && std::abs(delay150 - expected150) <= 64);

    const int period90 = tremoloPeriodSamplesAtTempo(*edit, 90.0);
    const int period150 = tremoloPeriodSamplesAtTempo(*edit, 150.0);
    const int expectedPeriod90 = juce::roundToInt(60.0 / 90.0 * kSampleRate);
    const int expectedPeriod150 = juce::roundToInt(60.0 / 150.0 * kSampleRate);
    check("StudioDsp_StudioModulationFollowsEditTempo",
          std::abs(period90 - expectedPeriod90) <= expectedPeriod90 / 50
              && std::abs(period150 - expectedPeriod150) <= expectedPeriod150 / 50);
}

//==============================================================================
// 2F-04: a 50 ms strum spans 256-sample blocks with monotonic timestamps.
std::vector<int> chordStrumTimesInSamples(te::Edit& edit)
{
    auto plugin = createPlugin(edit, KantusChordTriggerPlugin::xmlTypeName);
    auto* chords = dynamic_cast<KantusChordTriggerPlugin*>(plugin.get());

    if (chords == nullptr)
        return {};

    chords->baseClassInitialise({ te::TimePosition::fromSeconds(0.0), kSampleRate, 256 });
    setParameter(*chords, "voicing", 3.0f);           // Maj7, four notes
    setParameter(*chords, "rootKey", 0.0f);
    setParameter(*chords, "smartDiatonic", 0.0f);
    setParameter(*chords, "spread", 0.0f);
    setParameter(*chords, "strumMs", 50.0f);
    chords->reset();

    std::vector<int> times;
    juce::AudioBuffer<float> audio(2, 256);
    constexpr int kBlocks = 12;

    for (int block = 0; block < kBlocks; ++block) {
        audio.clear();
        te::MidiMessageArray midi;

        if (block == 0)
            midi.addMidiMessage(juce::MidiMessage::noteOn(1, kMiddleC, static_cast<juce::uint8>(100)), 0.0, {});

        const te::TimeRange range(te::TimePosition::fromSeconds(0.0),
                                  te::TimePosition::fromSeconds(256.0 / kSampleRate));
        te::PluginRenderContext context(&audio, 0, 256, &midi, 0.0, range, true, false, false, false);
        chords->applyToBuffer(context);

        for (const auto& message : midi)
            if (message.isNoteOn(false))
                times.push_back(block * 256
                                + juce::roundToInt(message.getTimeStamp() * kSampleRate));
    }

    chords->baseClassDeinitialise();
    return times;
}

void testChordTriggerStrumSpansBlocks(te::Edit& edit, const CheckFn& check)
{
    const auto times = chordStrumTimesInSamples(edit);
    const std::vector<int> expected { 0, 800, 1600, 2400 };  // 50 ms at 48 kHz

    bool matches = times.size() == expected.size();
    bool monotonic = true;

    for (std::size_t i = 0; matches && i < times.size(); ++i)
        matches = std::abs(times[i] - expected[i]) <= 2;

    for (std::size_t i = 1; i < times.size(); ++i)
        monotonic = monotonic && times[i] > times[i - 1];

    check("StudioDsp_ChordTriggerStrumSpansBlocks", matches && monotonic);

    // The cross-block queue must not allocate on the audio thread.
    auto plugin = createPlugin(edit, KantusChordTriggerPlugin::xmlTypeName);
    auto* chords = dynamic_cast<KantusChordTriggerPlugin*>(plugin.get());
    std::uint64_t allocations = 1;

    if (chords != nullptr) {
        chords->baseClassInitialise({ te::TimePosition::fromSeconds(0.0), kSampleRate, 256 });
        setParameter(*chords, "voicing", 3.0f);
        setParameter(*chords, "strumMs", 50.0f);
        chords->reset();
        juce::AudioBuffer<float> audio(2, 256);
        te::MidiMessageArray midi;
        midi.reserve(64);

        auto renderBlock = [&](bool startChord) {
            audio.clear();
            midi.clear();

            if (startChord)
                midi.addMidiMessage(juce::MidiMessage::noteOn(1, kMiddleC,
                                                              static_cast<juce::uint8>(100)),
                                    0.0, {});

            const te::TimeRange range(te::TimePosition::fromSeconds(0.0),
                                      te::TimePosition::fromSeconds(256.0 / kSampleRate));
            te::PluginRenderContext context(&audio, 0, 256, &midi, 0.0, range, true, false, false, false);
            chords->applyToBuffer(context);
        };

        // Warm every lazy path and the MIDI array capacity first, including one full strum
        // that crosses blocks.
        for (int block = 0; block < 4; ++block)
            renderBlock(block == 0);

        {
            ScopedAllocationCounter counter;

            for (int block = 0; block < 32; ++block)
                renderBlock(block == 0);

            allocations = counter.getCount();
        }

        chords->baseClassDeinitialise();
    }

    check("StudioDsp_ChordTriggerStrumAllocatesNothing", allocations == 0);
}

//==============================================================================
// 2F-05: the five added MIDI effects.
struct MidiFxHarness {
    MidiFxHarness(te::Plugin& target, int blockSizeIn)
        : plugin(target), blockSize(blockSizeIn), audio(2, blockSizeIn)
    {
    }

    template <typename Fill>
    te::MidiMessageArray renderBlock(Fill&& fill)
    {
        audio.clear();
        te::MidiMessageArray midi;
        fill(midi);
        const double blockSeconds = static_cast<double>(blockSize) / kSampleRate;
        const te::TimeRange range(te::TimePosition::fromSeconds(cursorSeconds),
                                  te::TimePosition::fromSeconds(cursorSeconds + blockSeconds));
        cursorSeconds += blockSeconds;
        te::PluginRenderContext context(&audio, 0, blockSize, &midi, 0.0, range, true, false, false, false);
        plugin.applyToBuffer(context);
        return midi;
    }

    te::Plugin& plugin;
    int blockSize = 512;
    juce::AudioBuffer<float> audio;
    double cursorSeconds = 0.0;
};

std::vector<int> absoluteTimesOf(const te::MidiMessageArray& midi, int blockIndex, int blockSize,
                                 bool noteOns)
{
    std::vector<int> times;

    for (const auto& message : midi)
        if (noteOns ? message.isNoteOn(false) : message.isNoteOff(true))
            times.push_back(blockIndex * blockSize
                            + juce::roundToInt(message.getTimeStamp() * kSampleRate));

    return times;
}

std::uint64_t midiFxAllocations(te::Plugin& plugin, bool feedNote, int blockSize)
{
    MidiFxHarness harness(plugin, blockSize);
    auto render = [&](bool withNote) {
        return harness.renderBlock([&](te::MidiMessageArray& midi) {
            if (withNote)
                midi.addMidiMessage(juce::MidiMessage::noteOn(1, kMiddleC,
                                                              static_cast<juce::uint8>(100)),
                                    0.0, {});
        });
    };

    for (int block = 0; block < 8; ++block)
        (void) render(block == 0 && feedNote);

    std::uint64_t allocations = 0;
    {
        ScopedAllocationCounter counter;

        for (int block = 0; block < 32; ++block)
            (void) render(block == 0 && feedNote);

        allocations = counter.getCount();
    }

    return allocations;
}

void testNewMidiEffects(te::Edit& edit, const CheckFn& check)
{
    const char* ids[] { "kantusNoteRepeater", "kantusRandomizer", "kantusVelocityProcessor",
                        "kantusModifier", "kantusModulator" };
    bool registered = true;

    for (const char* id : ids)
        registered = registered && findBuiltInEffect(id) != nullptr
                     && createKantusMidiEffect(edit, id) != nullptr;

    check("StudioDsp_NewMidiEffectsRegistered", registered);

    // Note Repeater: one key plays three repeats at 1/8 with a 50 percent gate.
    {
        auto plugin = createKantusMidiEffect(edit, "kantusNoteRepeater");
        std::vector<int> ons, offs;

        if (plugin != nullptr) {
            plugin->baseClassInitialise(kInitInfo);
            setParameter(*plugin, "rate", 1.0f);       // 1/8
            setParameter(*plugin, "repeats", 3.0f);
            setParameter(*plugin, "gate", 50.0f);
            setParameter(*plugin, "decay", 0.0f);
            plugin->reset();
            MidiFxHarness harness(*plugin, kBlockSize);
            constexpr int kBlocks = static_cast<int>(kSampleRate / kBlockSize) + 2;

            for (int block = 0; block < kBlocks; ++block) {
                const auto midi = harness.renderBlock([&](te::MidiMessageArray& buffer) {
                    if (block == 0)
                        buffer.addMidiMessage(juce::MidiMessage::noteOn(1, kMiddleC,
                                                                        static_cast<juce::uint8>(100)),
                                              0.0, {});
                });

                const auto blockOns = absoluteTimesOf(midi, block, kBlockSize, true);
                const auto blockOffs = absoluteTimesOf(midi, block, kBlockSize, false);
                ons.insert(ons.end(), blockOns.begin(), blockOns.end());
                offs.insert(offs.end(), blockOffs.begin(), blockOffs.end());
            }

            plugin->baseClassDeinitialise();
        }

        const std::vector<int> expectedOns { 0, 12000, 24000 };
        const std::vector<int> expectedOffs { 6000, 18000, 30000 };
        bool timesOk = ons.size() == expectedOns.size() && offs.size() == expectedOffs.size();

        for (std::size_t i = 0; timesOk && i < ons.size(); ++i)
            timesOk = std::abs(ons[i] - expectedOns[i]) <= 2
                      && std::abs(offs[i] - expectedOffs[i]) <= 2;

        check("StudioDsp_NoteRepeaterRepeatsAtTheRate", plugin != nullptr && timesOk);
    }

    // Randomizer: coordinate keyed, so the two block splits produce the same output.
    {
        auto collect = [&](int blockSize) {
            std::vector<std::pair<int, int>> result;
            auto plugin = createKantusMidiEffect(edit, "kantusRandomizer");

            if (plugin == nullptr)
                return result;

            plugin->baseClassInitialise(kInitInfo);
            setParameter(*plugin, "pitchRange", 12.0f);
            setParameter(*plugin, "velocityRange", 20.0f);
            setParameter(*plugin, "probability", 100.0f);
            setParameter(*plugin, "seed", 7.0f);
            plugin->reset();
            MidiFxHarness harness(*plugin, blockSize);
            const int blocks = (2 * static_cast<int>(kSampleRate)) / blockSize;
            const int positions[] { 0, 1000, 2500 };

            for (int block = 0; block < blocks; ++block) {
                const auto midi = harness.renderBlock([&](te::MidiMessageArray& buffer) {
                    for (const int position : positions) {
                        const int start = block * blockSize;

                        if (position >= start && position < start + blockSize)
                            buffer.addMidiMessage(juce::MidiMessage::noteOn(1, kMiddleC,
                                                                            static_cast<juce::uint8>(100)),
                                                  static_cast<double>(position - start) / kSampleRate, {});
                    }
                });

                for (const auto& message : midi)
                    if (message.isNoteOn(false))
                        result.emplace_back(message.getNoteNumber(),
                                            static_cast<int>(message.getVelocity()));
            }

            plugin->baseClassDeinitialise();
            return result;
        };

        const auto split256 = collect(256);
        const auto split512 = collect(512);
        bool inRange = split256.size() == 3;

        for (const auto& entry : split256)
            inRange = inRange && entry.first >= kMiddleC - 12 && entry.first <= kMiddleC + 12
                      && entry.second >= 80 && entry.second <= 120;

        check("StudioDsp_RandomizerIsDeterministicAcrossBlockSplits",
              split256.size() == 3 && split256 == split512 && inRange);

        auto probabilityOff = createKantusMidiEffect(edit, "kantusRandomizer");
        bool unchanged = false;

        if (probabilityOff != nullptr) {
            probabilityOff->baseClassInitialise(kInitInfo);
            setParameter(*probabilityOff, "probability", 0.0f);
            probabilityOff->reset();
            MidiFxHarness harness(*probabilityOff, kBlockSize);
            const auto midi = harness.renderBlock([](te::MidiMessageArray& buffer) {
                buffer.addMidiMessage(juce::MidiMessage::noteOn(1, kMiddleC,
                                                                static_cast<juce::uint8>(100)),
                                      0.0, {});
            });
            unchanged = midi.size() == 1 && midi[0].isNoteOn(false)
                        && midi[0].getNoteNumber() == kMiddleC
                        && static_cast<int>(midi[0].getVelocity()) == 100;
            probabilityOff->baseClassDeinitialise();
        }

        check("StudioDsp_RandomizerProbabilityZeroPassesThrough", unchanged);
    }

    // Velocity Processor: linear map, fixed output window and a harder curve.
    {
        auto velocityOut = [&](float inLow, float inHigh, float outLow, float outHigh,
                               float curve, int inputVelocity) {
            auto plugin = createKantusMidiEffect(edit, "kantusVelocityProcessor");

            if (plugin == nullptr)
                return -1;

            plugin->baseClassInitialise(kInitInfo);
            setParameter(*plugin, "inLow", inLow);
            setParameter(*plugin, "inHigh", inHigh);
            setParameter(*plugin, "outLow", outLow);
            setParameter(*plugin, "outHigh", outHigh);
            setParameter(*plugin, "curve", curve);
            plugin->reset();
            plugin->reset();
            MidiFxHarness harness(*plugin, kBlockSize);
            const auto midi = harness.renderBlock([&](te::MidiMessageArray& buffer) {
                buffer.addMidiMessage(juce::MidiMessage::noteOn(1, kMiddleC,
                                                                static_cast<juce::uint8>(inputVelocity)),
                                      0.0, {});
            });
            int result = -1;

            for (const auto& message : midi)
                if (message.isNoteOn(false))
                    result = static_cast<int>(message.getVelocity());

            plugin->baseClassDeinitialise();
            return result;
        };

        const int fixedWindow = velocityOut(1.0f, 127.0f, 100.0f, 100.0f, 0.0f, 30);
        const int linear = velocityOut(1.0f, 127.0f, 1.0f, 127.0f, 0.0f, 64);
        const int curved = velocityOut(1.0f, 127.0f, 1.0f, 127.0f, 50.0f, 64);
        check("StudioDsp_VelocityProcessorMapsAndShapes"
                  " fixed=" + juce::String(fixedWindow) + " linear=" + juce::String(linear)
                  + " curved=" + juce::String(curved),
              fixedWindow == 100 && linear == 64 && curved >= 30 && curved <= 34);
    }

    // Modifier: CC remap with scale and invert.
    {
        auto plugin = createKantusMidiEffect(edit, "kantusModifier");
        std::vector<std::pair<int, int>> controllers;

        if (plugin != nullptr) {
            plugin->baseClassInitialise(kInitInfo);
            setParameter(*plugin, "sourceCC", 1.0f);
            setParameter(*plugin, "targetCC", 11.0f);
            setParameter(*plugin, "scale", 100.0f);
            setParameter(*plugin, "invert", 0.0f);
            plugin->reset();
            MidiFxHarness harness(*plugin, kBlockSize);
            const auto midi = harness.renderBlock([](te::MidiMessageArray& buffer) {
                buffer.addMidiMessage(juce::MidiMessage::controllerEvent(1, 1, 64), 0.0, {});
                buffer.addMidiMessage(juce::MidiMessage::controllerEvent(1, 20, 64), 0.0, {});
            });

            for (const auto& message : midi)
                if (message.isController())
                    controllers.emplace_back(message.getControllerNumber(),
                                             message.getControllerValue());

            plugin->baseClassDeinitialise();
        }

        const bool remapped = controllers.size() == 2
                              && controllers[0].first == 11 && controllers[0].second == 64
                              && controllers[1].first == 20 && controllers[1].second == 64;

        auto inverted = createKantusMidiEffect(edit, "kantusModifier");
        int invertedValue = -1;

        if (inverted != nullptr) {
            inverted->baseClassInitialise(kInitInfo);
            setParameter(*inverted, "sourceCC", 1.0f);
            setParameter(*inverted, "targetCC", 11.0f);
            setParameter(*inverted, "scale", 50.0f);
            setParameter(*inverted, "invert", 1.0f);
            inverted->reset();
            MidiFxHarness harness(*inverted, kBlockSize);
            const auto midi = harness.renderBlock([](te::MidiMessageArray& buffer) {
                buffer.addMidiMessage(juce::MidiMessage::controllerEvent(1, 1, 64), 0.0, {});
            });

            for (const auto& message : midi)
                if (message.isController() && message.getControllerNumber() == 11)
                    invertedValue = message.getControllerValue();

            inverted->baseClassDeinitialise();
        }

        check("StudioDsp_ModifierRemapsScaleAndInvert",
              plugin != nullptr && remapped && invertedValue == 95);
    }

    // Modulator: tempo synced square LFO writes CC 11 at 2 Hz at 120 BPM.
    {
        auto plugin = createKantusMidiEffect(edit, "kantusModulator");
        std::vector<int> values;

        if (plugin != nullptr) {
            plugin->baseClassInitialise(kInitInfo);
            setParameter(*plugin, "ccNumber", 11.0f);
            setParameter(*plugin, "rate", 0.0f);       // 1/4
            setParameter(*plugin, "shape", 3.0f);      // Square
            setParameter(*plugin, "depth", 127.0f);
            plugin->reset();
            MidiFxHarness harness(*plugin, kBlockSize);
            const int blocks = (2 * static_cast<int>(kSampleRate)) / kBlockSize;

            for (int block = 0; block < blocks; ++block) {
                const auto midi = harness.renderBlock([](te::MidiMessageArray&) {});
                bool found = false;
                int value = -1;

                for (const auto& message : midi)
                    if (message.isController() && message.getControllerNumber() == 11) {
                        found = true;
                        value = message.getControllerValue();
                    }

                if (found)
                    values.push_back(value);
            }

            plugin->baseClassDeinitialise();
        }

        int transitions = 0;
        bool extremes = ! values.empty();
        bool noRepeats = true;

        for (std::size_t i = 0; i < values.size(); ++i) {
            extremes = extremes && (values[i] == 0 || values[i] == 127);

            if (i > 0 && values[i] == values[i - 1])
                noRepeats = false;

            if (i > 0 && ((values[i - 1] < 32 && values[i] > 96)
                          || (values[i - 1] > 96 && values[i] < 32)))
                ++transitions;
        }

        // 2 Hz over 2 s: four full periods, at least six level changes. Since 2026-12-08 the modulator
        // sends a CC only when its value changes (spec section 6), so a square sends one per edge,
        // not one per block.
        check("StudioDsp_ModulatorTempoSyncedSquareWritesCC",
              plugin != nullptr && values.size() >= 7 && extremes && noRepeats && transitions >= 6);
    }

    // Every added MIDI effect must be allocation free on the audio thread.
    {
        std::uint64_t allocations = 0;
        bool allCreated = true;

        for (const char* id : ids) {
            auto plugin = createKantusMidiEffect(edit, id);

            if (plugin == nullptr) {
                allCreated = false;
                continue;
            }

            plugin->baseClassInitialise(kInitInfo);
            plugin->reset();
            allocations += midiFxAllocations(*plugin, true, kBlockSize);
            plugin->baseClassDeinitialise();
        }

        check("StudioDsp_NewMidiEffectsApplyToBufferAllocateNothing",
              allCreated && allocations == 0);
    }
}

//==============================================================================
// 2F-07: save a track as a user patch and load it back onto a new track.
struct ScopedUserPatchRoot {
    explicit ScopedUserPatchRoot(const juce::File& root)
    {
        PatchLibrary::setUserPatchesRootForTests(root);
    }

    ~ScopedUserPatchRoot()
    {
        PatchLibrary::setUserPatchesRootForTests({});
    }

    ScopedUserPatchRoot(const ScopedUserPatchRoot&) = delete;
    ScopedUserPatchRoot& operator=(const ScopedUserPatchRoot&) = delete;
};

std::vector<juce::String> savedChainTypes(te::AudioTrack& track)
{
    std::vector<juce::String> types;

    for (auto* plugin : track.pluginList) {
        if (plugin == nullptr)
            continue;

        const auto type = plugin->getPluginType();

        if (type == KantusArpeggiatorPlugin::xmlTypeName
            || type == StarterInstrumentPlugin::xmlTypeName
            || type == StudioFilterPlugin::xmlTypeName
            || type == StudioDrivePlugin::xmlTypeName)
            types.push_back(type);
    }

    return types;
}

void testSaveAsPatch(AudioSession& session, const CheckFn& check)
{
    const auto tempRoot = juce::File::getSpecialLocation(juce::File::tempDirectory)
                              .getChildFile("KantusSavePatchSelfTest_"
                                            + juce::String(juce::Time::currentTimeMillis()));
    tempRoot.createDirectory();
    ScopedUserPatchRoot rootGuard(tempRoot);

    auto& edit = session.getEdit();
    auto& ctrl = session.getProjectController();
    auto& host = session.getPluginHostManager();

    auto* source = ctrl.addMidiTrack("SavePatch Source");
    te::Plugin::Ptr arp, instrument, filter, drive;

    if (source != nullptr) {
        arp = host.insertBuiltInOnTrack(*source, KantusArpeggiatorPlugin::xmlTypeName);
        instrument = host.insertBuiltInOnTrack(*source, StarterInstrumentPlugin::xmlTypeName);
        filter = host.insertBuiltInOnTrack(*source, StudioFilterPlugin::xmlTypeName);
        drive = host.insertBuiltInOnTrack(*source, StudioDrivePlugin::xmlTypeName);
    }

    if (arp != nullptr) {
        setParameter(*arp, "mode", 1.0f);
        setParameter(*arp, "rate", 3.0f);
    }

    if (auto* starter = dynamic_cast<StarterInstrumentPlugin*>(instrument.get()))
        starter->setPreset(2);

    if (filter != nullptr) {
        setParameter(*filter, "cutoffHz", 900.0f);
        setParameter(*filter, "resonance", 42.0f);
    }

    if (drive != nullptr) {
        setParameter(*drive, "drive", 60.0f);
        setParameter(*drive, "mode", 2.0f);
    }

    const auto originalTypes = source != nullptr ? savedChainTypes(*source)
                                                 : std::vector<juce::String>{};

    CommandService service(session);

    auto makeSaveArgs = [&](const char* name) {
        juce::DynamicObject::Ptr args(new juce::DynamicObject());
        args->setProperty("trackId", source != nullptr ? source->itemID.toString() : juce::String());
        args->setProperty("name", name);
        args->setProperty("category", "Keys");
        juce::Array<juce::var> tags;
        tags.add("roundtrip");
        tags.add("test");
        args->setProperty("tags", juce::var(tags));
        return juce::var(args.get());
    };

    const auto saveResult = service.execute("kantus.library.savePatch",
                                            makeSaveArgs("Round Trip Keys"), "2f07-save");
    juce::String patchId;
    juce::String savedPath;

    if (auto* readback = saveResult.readback.getDynamicObject()) {
        patchId = readback->getProperty("patchId").toString();
        savedPath = readback->getProperty("path").toString();
    }

    PatchLibrary library;
    library.reload();
    const auto* patch = patchId.isNotEmpty() ? library.findPatch(patchId) : nullptr;
    const bool listedUnderUser = patch != nullptr
                                 && patch->category == "User"
                                 && patch->subcategory == "Keys"
                                 && patch->tags.contains("roundtrip")
                                 && juce::File(savedPath).isAChildOf(tempRoot);

    bool roundTripped = false;
    juce::String roundTripDetail;

    if (patch != nullptr) {
        auto* target = ctrl.addMidiTrack("SavePatch Target");
        juce::String error;
        const bool loaded = target != nullptr && library.loadPatchInto(edit, *target, *patch, &error);
        const auto loadedTypes = target != nullptr ? savedChainTypes(*target)
                                                   : std::vector<juce::String>{};

        auto* loadedArp = target != nullptr
                              ? target->pluginList.findFirstPluginOfType<KantusArpeggiatorPlugin>()
                              : nullptr;
        auto* loadedStarter = target != nullptr
                                  ? target->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>()
                                  : nullptr;
        auto* loadedFilter = target != nullptr
                                 ? target->pluginList.findFirstPluginOfType<StudioFilterPlugin>()
                                 : nullptr;
        auto* loadedDrive = target != nullptr
                                ? target->pluginList.findFirstPluginOfType<StudioDrivePlugin>()
                                : nullptr;

        const bool paramsMatch = loadedArp != nullptr && loadedStarter != nullptr
                                 && loadedFilter != nullptr && loadedDrive != nullptr
                                 && loadedArp->getAutomatableParameterByID("mode")->getCurrentValue() == 1.0f
                                 && loadedArp->getAutomatableParameterByID("rate")->getCurrentValue() == 3.0f
                                 && loadedStarter->getPreset() == 2
                                 && std::abs(loadedFilter->getAutomatableParameterByID("cutoffHz")->getCurrentValue() - 900.0f) < 0.01f
                                 && std::abs(loadedFilter->getAutomatableParameterByID("resonance")->getCurrentValue() - 42.0f) < 0.01f
                                 && std::abs(loadedDrive->getAutomatableParameterByID("drive")->getCurrentValue() - 60.0f) < 0.01f
                                 && loadedDrive->getAutomatableParameterByID("mode")->getCurrentValue() == 2.0f;

        auto fxOrder = [] (std::vector<juce::String> types) {
            types.erase(std::remove(types.begin(), types.end(),
                                    juce::String(StarterInstrumentPlugin::xmlTypeName)),
                        types.end());
            return types;
        };

        const bool sameFxOrder = fxOrder(originalTypes) == fxOrder(loadedTypes);
        const bool midiBeforeInstrument = loadedTypes.size() == 4
                                          && loadedTypes[0] == KantusArpeggiatorPlugin::xmlTypeName
                                          && loadedTypes[1] == StarterInstrumentPlugin::xmlTypeName;

        roundTripped = loaded && originalTypes.size() == 4 && sameFxOrder
                       && midiBeforeInstrument && paramsMatch;

        if (! roundTripped) {
            juce::String originalText, loadedText;
            for (const auto& t : originalTypes) originalText << t << ",";
            for (const auto& t : loadedTypes) loadedText << t << ",";
            roundTripDetail = " loaded=" + juce::String(static_cast<int>(loaded))
                              + " original=" + originalText
                              + " loadedTypes=" + loadedText
                              + " params=" + juce::String(static_cast<int>(paramsMatch))
                              + " arpMode=" + juce::String(loadedArp != nullptr && loadedArp->getAutomatableParameterByID("mode") != nullptr
                                                               ? loadedArp->getAutomatableParameterByID("mode")->getCurrentValue() : -1.0f)
                              + " preset=" + juce::String(loadedStarter != nullptr ? loadedStarter->getPreset() : -1)
                              + " cutoff=" + juce::String(loadedFilter != nullptr && loadedFilter->getAutomatableParameterByID("cutoffHz") != nullptr
                                                              ? loadedFilter->getAutomatableParameterByID("cutoffHz")->getCurrentValue() : -1.0f);
        }
    }

    check("StudioDsp_SavePatchRoundTripsInstrumentAndFx"
              " ok=" + juce::String(static_cast<int>(roundTripped))
              + " listed=" + juce::String(static_cast<int>(listedUnderUser))
              + " patch=" + patchId + roundTripDetail,
          saveResult.status == "applied_verified" && listedUnderUser && roundTripped);

    // Save Channel Strip: no instrument section, and loading keeps the target instrument.
    const auto stripResult = service.execute("kantus.library.saveChannelStrip",
                                             makeSaveArgs("Round Trip Strip"), "2f07-strip");
    juce::String stripId;

    if (auto* readback = stripResult.readback.getDynamicObject())
        stripId = readback->getProperty("patchId").toString();

    library.reload();
    const auto* stripPatch = stripId.isNotEmpty() ? library.findPatch(stripId) : nullptr;
    bool stripOk = false;

    if (stripPatch != nullptr) {
        auto* target = ctrl.addMidiTrack("Strip Target");
        auto keptInstrument = target != nullptr
                                  ? host.insertBuiltInOnTrack(*target, StarterInstrumentPlugin::xmlTypeName)
                                  : te::Plugin::Ptr{};

        if (auto* starter = dynamic_cast<StarterInstrumentPlugin*>(keptInstrument.get()))
            starter->setPreset(3);

        juce::String error;
        const bool loaded = target != nullptr && library.loadPatchInto(edit, *target, *stripPatch, &error);
        auto* surviving = target != nullptr
                              ? target->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>()
                              : nullptr;
        auto* stripFilter = target != nullptr
                                ? target->pluginList.findFirstPluginOfType<StudioFilterPlugin>()
                                : nullptr;
        auto* stripDrive = target != nullptr
                               ? target->pluginList.findFirstPluginOfType<StudioDrivePlugin>()
                               : nullptr;
        int synthCount = 0;

        if (target != nullptr)
            for (auto* plugin : target->pluginList)
                if (plugin != nullptr && plugin->isSynth())
                    ++synthCount;

        stripOk = loaded && stripPatch->instrumentFx.xmlType.isEmpty()
                  && surviving != nullptr && surviving->getPreset() == 3 && synthCount == 1
                  && stripFilter != nullptr && stripDrive != nullptr;
    }

    check("StudioDsp_SaveChannelStripKeepsTheTrackInstrument",
          stripResult.status == "applied_verified" && stripPatch != nullptr && stripOk);

    tempRoot.deleteRecursively();
}

void testEffectAllocatesNothing(te::Edit& edit, const char* xmlTypeName, const juce::String& label,
                                const CheckFn& check)
{
    auto plugin = createPlugin(edit, xmlTypeName);

    if (plugin == nullptr) {
        check("StudioDsp_" + label + "_AllocationInstantiation", false);
        return;
    }

    plugin->baseClassInitialise(kInitInfo);
    plugin->reset();

    juce::AudioBuffer<float> buffer(2, kBlockSize);
    fillSine(buffer, 440.0f, 0.4f);
    te::MidiMessageArray midi;

    // Warm up every lazy path (first block coefficient caches) before probing.
    for (int block = 0; block < 4; ++block)
        render(*plugin, buffer, &midi);

    std::uint64_t allocations = 0;

    {
        ScopedAllocationCounter counter;

        for (int block = 0; block < 32; ++block)
            render(*plugin, buffer, &midi);

        allocations = counter.getCount();
    }

    plugin->baseClassDeinitialise();

    check("StudioDsp_" + label + "_ApplyToBufferAllocatesNothing", allocations == 0);
}

//==============================================================================
// D-03: once the parameter smoothing has settled, the Studio Filter cutoff and
// its tan are a block constant, and the tanh drive denominator is shared by both
// channels. The Studio Drive tube shaper must hoist tanh(bias) and tanh(gain).
void testStudioFilterSteadyStateOps(te::Edit& edit, const CheckFn& check)
{
    auto plugin = createPlugin(edit, StudioFilterPlugin::xmlTypeName);

    if (plugin == nullptr) {
        check("StudioDsp_FilterCutoffTanCached", false);
        check("StudioDsp_FilterDriveTanhCached", false);
        return;
    }

    // Set before initialise so reset seeds the smoothers at the target value and
    // the steady state block starts with a settled cutoff and drive.
    setParameter(*plugin, "cutoffHz", 800.0f);
    setParameter(*plugin, "resonance", 30.0f);
    setParameter(*plugin, "drive", 25.0f);
    plugin->baseClassInitialise(kInitInfo);

    juce::AudioBuffer<float> buffer(2, kBlockSize);
    fillSine(buffer, 440.0f, 0.4f);
    render(*plugin, buffer);

    dspOpCounters().reset();
    fillSine(buffer, 440.0f, 0.4f);
    render(*plugin, buffer);

    const auto tanCalls = dspOpCounters().tanCalls.load(std::memory_order_relaxed);
    const auto tanhCalls = dspOpCounters().tanhCalls.load(std::memory_order_relaxed);
    plugin->baseClassDeinitialise();

    std::cout << "StudioDsp: filter tan calls in a settled " << kBlockSize
              << " sample block: " << tanCalls << " (limit 1), tanh calls: "
              << tanhCalls << " (limit " << 2u * static_cast<std::uint64_t>(kBlockSize) + 4u << ")\n";
    std::cout.flush();

    check("StudioDsp_FilterCutoffTanCached", tanCalls <= 1u);
    check("StudioDsp_FilterDriveTanhCached",
          tanhCalls <= 2u * static_cast<std::uint64_t>(kBlockSize) + 4u);
}

void testStudioDriveTubeTanhConstants(te::Edit& edit, const CheckFn& check)
{
    auto plugin = createPlugin(edit, StudioDrivePlugin::xmlTypeName);

    if (plugin == nullptr) {
        check("StudioDsp_DriveTubeTanhHoisted", false);
        return;
    }

    setParameter(*plugin, "mode", 0.0f);   // Tube
    setParameter(*plugin, "drive", 28.0f);
    plugin->baseClassInitialise(kInitInfo);

    juce::AudioBuffer<float> buffer(2, kBlockSize);
    fillSine(buffer, 440.0f, 0.4f);
    render(*plugin, buffer);

    dspOpCounters().reset();
    fillSine(buffer, 440.0f, 0.4f);
    render(*plugin, buffer);

    const auto tanhCalls = dspOpCounters().tanhCalls.load(std::memory_order_relaxed);
    plugin->baseClassDeinitialise();

    // The two shaped tanh calls per sample stay; tanh(bias) and tanh(gain) move
    // to one computation per block.
    const auto allowed = 2u * static_cast<std::uint64_t>(kBlockSize) + 8u;
    std::cout << "StudioDsp: drive tube tanh calls in a " << kBlockSize
              << " sample block: " << tanhCalls << " (limit " << allowed << ")\n";
    std::cout.flush();

    check("StudioDsp_DriveTubeTanhHoisted", tanhCalls <= allowed);
}

// D-06: the spectrum ring is a UI readout, so it must stop being written while
// no view is reading it.
void testChannelEqAnalyzerGate(te::Edit& edit, const CheckFn& check)
{
    auto plugin = createPlugin(edit, ChannelEqPlugin::xmlTypeName);
    auto* eq = dynamic_cast<ChannelEqPlugin*>(plugin.get());

    if (eq == nullptr) {
        check("StudioDsp_ChannelEq_AnalyzerOnWritesRing", false);
        check("StudioDsp_ChannelEq_AnalyzerOffWritesNoRing", false);
        return;
    }

    eq->setAnalyzerActive(true);
    plugin->baseClassInitialise(kInitInfo);

    juce::AudioBuffer<float> buffer(2, kBlockSize);
    fillSine(buffer, 440.0f, 0.3f);
    dspOpCounters().reset();
    render(*plugin, buffer);
    const auto writesWhileOn = dspOpCounters().spectrumRingWrites.load(std::memory_order_relaxed);

    eq->setAnalyzerActive(false);
    dspOpCounters().reset();
    fillSine(buffer, 440.0f, 0.3f);
    render(*plugin, buffer);
    const auto writesWhileOff = dspOpCounters().spectrumRingWrites.load(std::memory_order_relaxed);

    plugin->baseClassDeinitialise();

    std::cout << "StudioDsp: Channel EQ spectrum ring writes with the analyzer on: "
              << writesWhileOn << ", off: " << writesWhileOff << " (expected "
              << kBlockSize << " and 0)\n";
    std::cout.flush();

    check("StudioDsp_ChannelEq_AnalyzerOnWritesRing",
          writesWhileOn == static_cast<std::uint64_t>(kBlockSize));
    check("StudioDsp_ChannelEq_AnalyzerOffWritesNoRing", writesWhileOff == 0u);
}

// D-09: the Kantus Synth editor shows a Norma loading indicator while a bank
// decodes. The snapshot is written to the temp folder for the detail pass.
void testSynthLoadingIndicatorSnapshot(te::Edit& edit, const CheckFn& check)
{
    NormaLookAndFeel laf;
    auto plugin = createPlugin(edit, StarterInstrumentPlugin::xmlTypeName);
    auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin.get());

    if (starter == nullptr) {
        check("StudioDsp_SynthLoadingIndicatorRenders", false);
        return;
    }

    KantusSynthEditorView view(*starter, laf);
    view.setSize(960, 560);
    view.setLoadingIndicatorForTest(true, 0.42f);

    const auto image = view.createComponentSnapshot(view.getLocalBounds(), false, 1.0f);
    const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                            .getChildFile("KantusD09");
    folder.createDirectory();
    const auto file = folder.getChildFile("D09_LoadingIndicator.png");
    file.deleteFile();

    juce::FileOutputStream stream(file);
    juce::PNGImageFormat png;
    const bool written = stream.openedOk() && png.writeImageToStream(image, stream);

    std::cout << "D-09 indicator snapshot written: " << file.getFullPathName() << "\n";
    std::cout.flush();

    check("StudioDsp_SynthLoadingIndicatorRenders",
          written && image.getWidth() == 960 && image.getHeight() == 560);

    if (plugin != nullptr)
        plugin->deleteFromParent();
}

} // namespace

//==============================================================================
void runStudioDspSelfTests(AudioSession& session, const CheckFn& check)
{
    auto& edit = session.getEdit();

    testInstantiation(edit, check);

    testEffectSilentInAndSineOut(edit, StudioReverbPlugin::xmlTypeName, "StudioReverb", check);
    testEffectSilentInAndSineOut(edit, TapeDelayPlugin::xmlTypeName, "TapeDelay", check);
    testEffectSilentInAndSineOut(edit, StudioModulationPlugin::xmlTypeName, "StudioModulation", check);

    testReverbModesAndPresets(edit, check);
    testReverbTailDecay(edit, check);
    testReverbImpulseMode(edit, check);
    testTapeDelayFeedbackBound(edit, check);

    testArpeggiator(edit, check);
    testChordTrigger(edit, check);
    testMidiTransposer(edit, check);

    // 2F-04: chord strum crosses block boundaries.
    testChordTriggerStrumSpansBlocks(edit, check);

    // 2F-05: the five added MIDI effects.
    testNewMidiEffects(edit, check);

    // 2F-07: save a track as a user patch and load it back.
    testSaveAsPatch(session, check);

    // 2F-01: tempo sync follows the edit tempo.
    testTempoFollowsEdit(session.getEngine(), check);

    // 2F-02: pitch order and the velocity mode / panic controls.
    testArpeggiatorPitchOrder(edit, check);
    testArpeggiatorEditorControls(edit, check);

    testEffectAllocatesNothing(edit, StudioReverbPlugin::xmlTypeName, "StudioReverb", check);
    testEffectAllocatesNothing(edit, TapeDelayPlugin::xmlTypeName, "TapeDelay", check);
    testEffectAllocatesNothing(edit, StudioModulationPlugin::xmlTypeName, "StudioModulation", check);

    // 2F-01: the edit tempo read in applyToBuffer allocates nothing.
    testEffectAllocatesNothing(edit, KantusArpeggiatorPlugin::xmlTypeName, "Arpeggiator", check);
    testEffectAllocatesNothing(edit, KantusChordTriggerPlugin::xmlTypeName, "ChordTrigger", check);
    testEffectAllocatesNothing(edit, KantusMidiTransposerPlugin::xmlTypeName, "MidiTransposer", check);

    // D-03: settled Studio Filter and Studio Drive op counts.
    testStudioFilterSteadyStateOps(edit, check);
    testStudioDriveTubeTanhConstants(edit, check);

    // D-06: Channel EQ spectrum ring follows the analyzer flag.
    testChannelEqAnalyzerGate(edit, check);

    // D-09: Kantus Synth loading indicator snapshot.
    testSynthLoadingIndicatorSnapshot(edit, check);

    //==============================================================================
    // Pass 3 coverage: 16 native editors, muted Test Oscillator, Kantus Synth,
    // Session Player follow/presets, New Tracks proportional layout & migrated patches.
    {
        NormaLookAndFeel laf;
        const auto& all = allNativeEffects();
        std::set<juce::String> midiIds;
        for (const auto& info : kantusMidiEffects())
            midiIds.insert(info.xmlTypeName);

        int editorOkCount = 0;
        for (const auto& info : all) {
            auto plugin = createPlugin(edit, info.xmlTypeName.toRawUTF8());

            // The five newer MIDI effects are created through the shared factory until the
            // host registers their types.
            if (plugin == nullptr)
                plugin = createKantusMidiEffect(edit, info.xmlTypeName);

            auto editor = plugin != nullptr ? createBuiltInEditorComponent(*plugin, laf) : nullptr;
            if (editor != nullptr) {
                editor->setSize(std::max(360, editor->getWidth()), std::max(220, editor->getHeight()));
                editor->resized();
                if (editor->getWidth() >= 300 && editor->getHeight() >= 200)
                    ++editorOkCount;
            }
        }
        check("Pass3_AllNativeEffectsHaveEditors", editorOkCount == static_cast<int>(all.size()));

        testEffectAllocatesNothing(edit, StudioFilterPlugin::xmlTypeName, "StudioFilter", check);
        testEffectAllocatesNothing(edit, StudioDrivePlugin::xmlTypeName, "StudioDrive", check);
    }

    // Muted Test Oscillator: must be an effect (isSynth() == false), silent by default,
    // audible only while enabled, and return to exact silence on disable.
    {
        auto oscPtr = createPlugin(edit, StudioOscillatorPlugin::xmlTypeName);
        auto* osc = dynamic_cast<StudioOscillatorPlugin*>(oscPtr.get());
        bool ok = osc != nullptr && !osc->isSynth();
        if (osc != nullptr) {
            osc->baseClassInitialise(kInitInfo);
            juce::AudioBuffer<float> buf(2, kBlockSize);
            buf.clear();
            render(*osc, buf);
            const bool mutedDefault = isExactSilence(buf);

            if (auto en = osc->getAutomatableParameterByID("toneEnabled"))
                en->setParameter(1.0f, juce::sendNotificationSync);
            buf.clear();
            render(*osc, buf);
            const bool activeTone = isFiniteBuffer(buf) && peakOf(buf) > 1.0e-3f;

            if (auto en = osc->getAutomatableParameterByID("toneEnabled"))
                en->setParameter(0.0f, juce::sendNotificationSync);
            for (int b = 0; b < 24; ++b) {
                buf.clear();
                render(*osc, buf);
            }
            const bool mutedAgain = isExactSilence(buf);
            osc->baseClassDeinitialise();
            ok = ok && mutedDefault && activeTone && mutedAgain;
        }
        check("Pass3_StudioOscillatorMutedByDefaultAndTogglesCleanly", ok);
    }

    // Alchemy-inspired Kantus Synth: transform pad morph, cutoff parameter, audition queue.
    {
        auto synthPtr = createPlugin(edit, StarterInstrumentPlugin::xmlTypeName);
        auto* synth = dynamic_cast<StarterInstrumentPlugin*>(synthPtr.get());
        bool ok = synth != nullptr
                  && synth->getAutomatableParameterByID("cutoffHz") != nullptr
                  && synth->getAutomatableParameterByID("morphX") != nullptr
                  && synth->getAutomatableParameterByID("morphY") != nullptr;
        if (synth != nullptr) {
            synth->setPreset(2);
            synth->setTransformPad(1.0f, 0.75f);
            synth->baseClassInitialise(kInitInfo);
            synth->triggerAuditionNote(60, 0.85f, true);
            juce::AudioBuffer<float> buf(2, kBlockSize);
            buf.clear();
            render(*synth, buf);
            const bool auditionSound = isFiniteBuffer(buf) && peakOf(buf) > 1.0e-4f;
            synth->triggerAuditionNote(60, 0.0f, false);
            synth->resetSynthControls();
            synth->baseClassDeinitialise();
            ok = ok && auditionSound;
        }
        check("Pass3_KantusSynthTransformPadAndAudition", ok);
    }

    // Session Player Follow Track & Curated Presets for Drummer / Bass / Keys
    {
        auto& ctrl = session.getProjectController();
        auto* drummerTrack = ctrl.addMidiTrack("Pass3 Drummer");
        auto* bassTrack = ctrl.addMidiTrack("Pass3 Bass");
        auto* keysTrack = ctrl.addMidiTrack("Pass3 Keys");

        const auto dp = PlayerController::describePresets("drummer");
        const auto bp = PlayerController::describePresets("bass");
        const auto kp = PlayerController::describePresets("keyboard");
        const bool hasPresets = dp.isArray() && dp.size() >= 3
                                && bp.isArray() && bp.size() >= 3
                                && kp.isArray() && kp.size() >= 3;

        PlayerController::InsertOptions dOpts;
        dOpts.type = "drummer";
        dOpts.bars = 4;
        auto* dClip = drummerTrack != nullptr ? PlayerController::insertRegion(*drummerTrack, dOpts) : nullptr;
        bool presetApplied = false;
        if (dClip != nullptr) {
            const auto firstId = dp[0].getProperty("id", {}).toString();
            presetApplied = firstId.isNotEmpty() && PlayerController::applyPreset(*dClip, firstId);
        }

        // Drummer Follow Track shifts/aligns kicks toward explicit BandContext::followRhythm. With no role
        // read, only strong beats and pushes can take a Follow kick (strongbeats::followKickSlot), so the
        // onsets sit on sixteenth pushes: 1.75 before the half-bar strong beat at 2.0, and 3.75 before the
        // next downbeat.
        DrummerRequest req;
        req.style = "rock";
        req.bars = 4;
        req.seed = 42;
        BandContext noFollow;
        BandContext withFollow;
        for (double b : { 1.75, 3.75, 5.75 }) {
            RhythmOnset onset;
            onset.beat = b;
            onset.gridBeat = b;
            onset.kick = 1.0f;
            withFollow.followRhythm.push_back(onset);
        }
        const auto rawNotes = DrummerGenerator::generate(req, noFollow);
        const auto followNotes = DrummerGenerator::generate(req, withFollow);
        const bool followDiffers = !followNotes.empty()
                                   && (rawNotes.size() != followNotes.size()
                                       || DrummerGenerator::goldenHash(rawNotes) != DrummerGenerator::goldenHash(followNotes));
        juce::ignoreUnused(bassTrack, keysTrack);

        check("Pass3_SessionPlayerPresetsAndDrummerFollow",
              hasPresets && presetApplied && followDiffers);
    }

    // NewTracksDialog proportional Full Rhythm Section & per-role styles
    {
        NormaLookAndFeel laf;
        NewTracksOptions opts;
        opts.playerRoleNames = { "Drummer", "Bass Player", "Keyboard Player", "Full Rhythm Section" };
        opts.playerRoleIds = { "drummer", "bass", "keyboard", "section" };
        opts.drummerGenreNames = { "Rock Driving", "Pop Four-on-Floor" };
        opts.drummerGenreIds = { "rock", "pop" };
        opts.bassGenreNames = { "Root Groove" };
        opts.bassGenreIds = { "rock_root" };
        opts.keysGenreNames = { "Pop Triad Pads" };
        opts.keysGenreIds = { "pop_triads" };
        opts.sectionGenreNames = { "Modern Rock Trio" };
        opts.sectionGenreIds = { "rock" };
        opts.patchNames = { "Auto (Style Match)", "Studio Grand" };
        opts.patchIds = { "__auto__", "ap.studio_grand" };

        NewTracksDialog dlg(std::move(opts), laf, [](const NewTracksRequest&) {});
        dlg.setSize(680, 520);
        dlg.resized();
        dlg.selectKindForTest(NewTracksRequest::Kind::sessionPlayer);
        const bool selectedSection = dlg.selectPlayerRoleForTest("section");
        const auto req = dlg.getRequestForTest();
        check("Pass3_NewTracksFullRhythmSectionAndRoleStyles",
              selectedSection && req.playerRole == "section" && req.styleId == "rock"
                  && dlg.isCreateEnabledForTest());
    }

    // Migrated 86 .kpatch files: zero legacy 4bandEq/compressor/lowpass/non-DeBess airwindows,
    // and sample patches load cleanly onto tracks via PatchLibrary::loadPatchInto.
    {
        PatchLibrary library;
        const auto& patches = library.allPatches();
        bool legacyFree = patches.size() >= 80;
        for (const auto& p : patches) {
            for (const auto& fx : p.audioFx) {
                const auto& t = fx.xmlType;
                if (t.equalsIgnoreCase("4bandEq")
                    || t.equalsIgnoreCase("compressor")
                    || t.equalsIgnoreCase("lowpass")
                    || (t.startsWithIgnoreCase("airwindows_") && !t.equalsIgnoreCase("airwindows_debess"))) {
                    legacyFree = false;
                }
            }
        }

        auto& ctrl = session.getProjectController();
        auto* instTrack = ctrl.addMidiTrack("Pass3 Patch Inst");
        auto* busTrack = ctrl.addAudioTrack("Pass3 Patch Bus");
        const auto* epPatch = library.findPatch("ep.lo_fi_tape_keys");
        const auto* mixPatch = library.findPatch("mix.warm_tape_mix_bus");
        juce::String err1, err2;
        const bool loadedEp = instTrack != nullptr && epPatch != nullptr
                              && library.loadPatchInto(edit, *instTrack, *epPatch, &err1);
        const bool loadedMix = busTrack != nullptr && mixPatch != nullptr
                               && library.loadPatchInto(edit, *busTrack, *mixPatch, &err2);
        const bool hasFilterAndDrive = loadedEp && loadedMix
                                       && instTrack->pluginList.findFirstPluginOfType<StudioFilterPlugin>() != nullptr
                                       && busTrack->pluginList.findFirstPluginOfType<StudioDrivePlugin>() != nullptr;
        check("Pass3_KpatchMigratedAndLoadsNativeDsp", legacyFree && hasFilterAndDrive);
    }

    // S0.3: Chorus depth > 3 ms causes zero RT allocations, and ImpulseResponsePlugin
    // undo-to-empty clears wet convolution output.
    {
        auto chorusState = edit.getPluginCache().createNewPlugin(te::ChorusPlugin::xmlTypeName, {});
        auto* chorus = dynamic_cast<te::ChorusPlugin*>(chorusState.get());
        bool chorusZeroAlloc = false;
        if (chorus != nullptr) {
            chorus->baseClassInitialise(kInitInfo);
            juce::AudioBuffer<float> buf(2, kBlockSize);
            buf.clear();
            buf.setSample(0, 0, 0.5f);
            render(*chorus, buf);

            chorus->depthMs = 20.0f;
            ScopedAllocationCounter counter;
            render(*chorus, buf);
            chorusZeroAlloc = (counter.getCount() == 0);
            chorus->baseClassDeinitialise();
        }
        check("S03_ChorusDepth20msZeroRtAllocations", chorusZeroAlloc);

        auto& um = edit.getUndoManager();
        auto irPlugin = edit.getPluginCache().createNewPlugin(te::ImpulseResponsePlugin::xmlTypeName, {});
        auto* ir = dynamic_cast<te::ImpulseResponsePlugin*>(irPlugin.get());
        bool irClearedOnUndo = false;
        float tailWithIr = 0.0f;
        float tailAfterUndo = 0.0f;
        float directAfterUndo = 0.0f;
        bool stateRemoved = false;
        if (ir != nullptr) {
            ir->baseClassInitialise({ te::TimePosition::fromSeconds(0.0), kSampleRate, 256 });
            if (ir->mixParam != nullptr)
                ir->mixParam->setParameter(1.0f, juce::sendNotificationSync);

            um.beginNewTransaction("Load Delayed IR");
            juce::AudioBuffer<float> impulse(1, 128);
            impulse.clear();
            for (int s = 64; s < 96; ++s)
                impulse.setSample(0, s, 0.8f);
            ir->loadImpulseResponse(std::move(impulse), kSampleRate, 24);

            // juce::dsp::Convolution compiles on a background thread and swaps engines during
            // process() with a 50 ms CrossoverMixer transition; pump silent blocks until settled.
            juce::AudioBuffer<float> testBuf(2, 256);
            for (int settle = 0; settle < 24; ++settle) {
                if (settle < 4)
                    juce::Thread::sleep(15);
                testBuf.clear();
                render(*ir, testBuf);
            }

            testBuf.clear();
            testBuf.setSample(0, 0, 1.0f);
            testBuf.setSample(1, 0, 1.0f);
            render(*ir, testBuf);
            tailWithIr = testBuf.getMagnitude(0, 56, 128);

            um.undo();
            stateRemoved = ir->state.getProperty(te::IDs::irFileData).getBinaryData() == nullptr;

            for (int settle = 0; settle < 24; ++settle) {
                if (settle < 4)
                    juce::Thread::sleep(15);
                testBuf.clear();
                render(*ir, testBuf);
            }

            testBuf.clear();
            testBuf.setSample(0, 0, 1.0f);
            testBuf.setSample(1, 0, 1.0f);
            render(*ir, testBuf);
            tailAfterUndo = testBuf.getMagnitude(0, 56, 128);
            directAfterUndo = testBuf.getMagnitude(0, 0, 16);

            ir->baseClassDeinitialise();
            irClearedOnUndo = stateRemoved && tailWithIr > 0.02f
                              && tailAfterUndo < 0.005f
                              && tailAfterUndo < tailWithIr * 0.25f
                              && directAfterUndo > 0.2f;
        }
        check("S03_ImpulseResponseUndoClearsConvolution (tailWithIr="
                  + juce::String(tailWithIr, 4) + ", tailAfterUndo="
                  + juce::String(tailAfterUndo, 4) + ", directAfterUndo="
                  + juce::String(directAfterUndo, 4) + ", stateRemoved="
                  + juce::String(stateRemoved ? "yes" : "no") + ")",
              irClearedOnUndo);
    }

    // S1: MIDI FX forward chronological ordering, lock-free midiPanic, B-in-Major-Pentatonic wrap,
    // per-channel retrigger Note-Off, Randomizer fc.editTime determinism, StudioModulation 0-block tempo lag.
    {
        // 1. Same-block chronological Note-On + Note-Off across MIDI FX.
        auto makeSameBlockInput = [] {
            te::MidiMessageArray arr;
            arr.addMidiMessage(juce::MidiMessage::noteOn(1, 60, 0.8f), 10.0 / kSampleRate, {});
            arr.addMidiMessage(juce::MidiMessage::noteOff(1, 60), 40.0 / kSampleRate, {});
            return arr;
        };

        auto checkSameBlockCleanup = [&](const char* typeName, bool expectImmediateNoteOff) {
            auto plugin = createPlugin(edit, typeName);
            if (plugin == nullptr)
                return false;
            plugin->baseClassInitialise(kInitInfo);
            plugin->reset();
            if (juce::String(typeName) == KantusArpeggiatorPlugin::xmlTypeName) {
                setParameter(*plugin, "latch", 0.0f);
                setParameter(*plugin, "rate", 4.0f);
            } else if (juce::String(typeName) == KantusRandomizerPlugin::xmlTypeName) {
                setParameter(*plugin, "probability", 100.0f);
                setParameter(*plugin, "pitchRange", 0.0f);
            }
            juce::AudioBuffer<float> audio(2, kBlockSize);
            auto midi = makeSameBlockInput();
            const te::TimeRange range { te::TimePosition::fromSeconds(0.0),
                                          te::TimePosition::fromSeconds(static_cast<double>(kBlockSize) / kSampleRate) };
            te::PluginRenderContext rc(&audio, 0, kBlockSize, &midi, 0.0, range, true, false, false, false);
            plugin->applyToBuffer(rc);

            int firstOnIdx = -1, firstOffIdx = -1, netActive = 0;
            auto accumulate = [&](const te::MidiMessageArray& m, int baseIdx) {
                for (int i = 0; i < m.size(); ++i) {
                    const auto& msg = m[i];
                    if (msg.isNoteOn()) {
                        if (firstOnIdx < 0)
                            firstOnIdx = baseIdx + i;
                        ++netActive;
                    } else if (msg.isNoteOff()) {
                        if (firstOffIdx < 0)
                            firstOffIdx = baseIdx + i;
                        --netActive;
                    }
                }
            };
            accumulate(midi, 0);
            if (! expectImmediateNoteOff) {
                for (int b = 1; b <= 48; ++b) {
                    te::MidiMessageArray tail;
                    const double t0 = static_cast<double>(b * kBlockSize) / kSampleRate;
                    const double t1 = static_cast<double>((b + 1) * kBlockSize) / kSampleRate;
                    te::PluginRenderContext rc2(&audio, 0, kBlockSize, &tail, 0.0,
                                                { te::TimePosition::fromSeconds(t0), te::TimePosition::fromSeconds(t1) },
                                                true, false, false, false);
                    plugin->applyToBuffer(rc2);
                    accumulate(tail, b * 1000);
                }
            }
            plugin->baseClassDeinitialise();
            return firstOnIdx >= 0 && firstOffIdx > firstOnIdx && netActive == 0;
        };

        const bool sameBlockOk = checkSameBlockCleanup(KantusArpeggiatorPlugin::xmlTypeName, false)
                                 && checkSameBlockCleanup(KantusChordTriggerPlugin::xmlTypeName, false)
                                 && checkSameBlockCleanup(KantusNoteRepeaterPlugin::xmlTypeName, false)
                                 && checkSameBlockCleanup(KantusMidiTransposerPlugin::xmlTypeName, true)
                                 && checkSameBlockCleanup(KantusRandomizerPlugin::xmlTypeName, true);
        check("S1_MidiFxSameBlockNoteOnThenNoteOffChronological", sameBlockOk);

        // 2. Lock-free midiPanic() emits Note-Offs on the next block with 0 allocations.
        bool panicOk = true;
        juce::String panicFail;
        for (const char* typeName : { KantusArpeggiatorPlugin::xmlTypeName,
                                      KantusChordTriggerPlugin::xmlTypeName,
                                      KantusNoteRepeaterPlugin::xmlTypeName,
                                      KantusMidiTransposerPlugin::xmlTypeName,
                                      KantusRandomizerPlugin::xmlTypeName }) {
            auto plugin = createPlugin(edit, typeName);
            auto* midiFx = dynamic_cast<KantusMidiFxBase*>(plugin.get());
            if (plugin == nullptr || midiFx == nullptr) {
                panicOk = false;
                panicFail << typeName << "(null) ";
                continue;
            }
            plugin->baseClassInitialise(kInitInfo);
            plugin->reset();
            if (juce::String(typeName) == KantusArpeggiatorPlugin::xmlTypeName)
                setParameter(*plugin, "latch", 1.0f);
            else if (juce::String(typeName) == KantusRandomizerPlugin::xmlTypeName)
                setParameter(*plugin, "probability", 100.0f);

            juce::AudioBuffer<float> audio(2, kBlockSize);
            te::MidiMessageArray m0;
            m0.addMidiMessage(juce::MidiMessage::noteOn(1, 60, 0.8f), 0.0, {});
            const double blockSec = static_cast<double>(kBlockSize) / kSampleRate;
            te::PluginRenderContext rc0(&audio, 0, kBlockSize, &m0, 0.0,
                                        { te::TimePosition::fromSeconds(0.0), te::TimePosition::fromSeconds(blockSec) },
                                        true, false, false, false);
            plugin->applyToBuffer(rc0);

            midiFx->midiPanic();
            te::MidiMessageArray m1;
            m1.reserve(64);
            te::PluginRenderContext rc1(&audio, 0, kBlockSize, &m1, 0.0,
                                        { te::TimePosition::fromSeconds(blockSec), te::TimePosition::fromSeconds(blockSec * 2.0) },
                                        true, false, false, false);
            std::uint64_t allocs = 0;
            {
                ScopedAllocationCounter counter;
                plugin->applyToBuffer(rc1);
                allocs = counter.getCount();
            }
            bool sawNoteOff = false;
            for (const auto& msg : m1)
                if (msg.isNoteOff())
                    sawNoteOff = true;
            plugin->baseClassDeinitialise();
            if (allocs != 0 || ! sawNoteOff) {
                panicOk = false;
                panicFail << typeName << "(allocs=" << allocs << ",off=" << static_cast<int>(sawNoteOff) << ") ";
            }
        }
        check("S1_MidiFxLockFreePanicEmitsNoteOffNextBlock " + panicFail, panicOk);

        // 3. B-in-Major-Pentatonic wraps circularly to C (71 to 72, 59 to 60).
        const int wrap71 = scaleSnappedNoteFor(edit, 71, 0.0f, 6.0f, 0.0f);
        const int wrap59 = scaleSnappedNoteFor(edit, 59, 0.0f, 6.0f, 0.0f);
        check("S1_TransposerMajorPentatonicBWrapsToC (71 to " + juce::String(wrap71)
                  + ", 59 to " + juce::String(wrap59) + ")",
              wrap71 == 72 && wrap59 == 60);

        // 4. Per-channel retrigger emits Note-Off before Note-On on same channel, keeps other channel intact.
        {
            auto plugin = createPlugin(edit, KantusMidiTransposerPlugin::xmlTypeName);
            bool chOk = false;
            if (plugin != nullptr) {
                plugin->baseClassInitialise(kInitInfo);
                plugin->reset();
                juce::AudioBuffer<float> audio(2, kBlockSize);
                te::MidiMessageArray midi;
                midi.addMidiMessage(juce::MidiMessage::noteOn(1, 60, 0.8f), 0.0, {});
                midi.addMidiMessage(juce::MidiMessage::noteOn(2, 60, 0.8f), 5.0 / kSampleRate, {});
                midi.addMidiMessage(juce::MidiMessage::noteOn(1, 60, 0.9f), 20.0 / kSampleRate, {});
                midi.addMidiMessage(juce::MidiMessage::noteOff(2, 60), 30.0 / kSampleRate, {});
                midi.addMidiMessage(juce::MidiMessage::noteOff(1, 60), 40.0 / kSampleRate, {});
                const te::TimeRange range { te::TimePosition::fromSeconds(0.0),
                                              te::TimePosition::fromSeconds(static_cast<double>(kBlockSize) / kSampleRate) };
                te::PluginRenderContext rc(&audio, 0, kBlockSize, &midi, 0.0, range, true, false, false, false);
                plugin->applyToBuffer(rc);
                plugin->baseClassDeinitialise();

                int ch1Ons = 0, ch1Offs = 0, ch2Ons = 0, ch2Offs = 0;
                bool retriggerOffBeforeSecondOn = false;
                for (const auto& msg : midi) {
                    if (msg.getChannel() == 1) {
                        if (msg.isNoteOn()) {
                            ++ch1Ons;
                            if (ch1Ons == 2 && ch1Offs >= 1)
                                retriggerOffBeforeSecondOn = true;
                        } else if (msg.isNoteOff()) {
                            ++ch1Offs;
                        }
                    } else if (msg.getChannel() == 2) {
                        if (msg.isNoteOn()) ++ch2Ons;
                        else if (msg.isNoteOff()) ++ch2Offs;
                    }
                }
                chOk = ch1Ons == 2 && ch1Offs == 2 && ch2Ons == 1 && ch2Offs == 1 && retriggerOffBeforeSecondOn;
            }
            check("S1_TransposerPerChannelRetriggerNoteOff", chOk);
        }

        // 5. Randomizer fc.editTime determinism across differing preceding block counts.
        {
            auto pA = createPlugin(edit, KantusRandomizerPlugin::xmlTypeName);
            auto pB = createPlugin(edit, KantusRandomizerPlugin::xmlTypeName);
            bool randOk = false;
            if (pA != nullptr && pB != nullptr) {
                for (auto* p : { pA.get(), pB.get() }) {
                    p->baseClassInitialise(kInitInfo);
                    p->reset();
                    setParameter(*p, "seed", 42.0f);
                    setParameter(*p, "pitchRange", 12.0f);
                    setParameter(*p, "velocityRange", 30.0f);
                    setParameter(*p, "probability", 100.0f);
                }
                juce::AudioBuffer<float> audio(2, kBlockSize);
                for (int b = 0; b < 5; ++b) {
                    te::MidiMessageArray empty;
                    const double s0 = static_cast<double>(b * kBlockSize) / kSampleRate;
                    const double s1 = static_cast<double>((b + 1) * kBlockSize) / kSampleRate;
                    te::PluginRenderContext rcB(&audio, 0, kBlockSize, &empty, 0.0,
                                                { te::TimePosition::fromSeconds(s0), te::TimePosition::fromSeconds(s1) },
                                                true, false, false, false);
                    pB->applyToBuffer(rcB);
                }
                te::MidiMessageArray mA, mB;
                mA.addMidiMessage(juce::MidiMessage::noteOn(1, 60, 0.75f), 0.0, {});
                mB.addMidiMessage(juce::MidiMessage::noteOn(1, 60, 0.75f), 0.0, {});
                const te::TimeRange targetRange { te::TimePosition::fromSeconds(1.0),
                                                    te::TimePosition::fromSeconds(1.0 + static_cast<double>(kBlockSize) / kSampleRate) };
                te::PluginRenderContext rcA(&audio, 0, kBlockSize, &mA, 0.0, targetRange, true, false, false, false);
                te::PluginRenderContext rcB(&audio, 0, kBlockSize, &mB, 0.0, targetRange, true, false, false, false);
                pA->applyToBuffer(rcA);
                pB->applyToBuffer(rcB);
                pA->baseClassDeinitialise();
                pB->baseClassDeinitialise();
                randOk = mA.size() == 1 && mB.size() == 1
                         && mA[0].getNoteNumber() == mB[0].getNoteNumber()
                         && mA[0].getVelocity() == mB[0].getVelocity();
            }
            check("S1_RandomizerDeterminismUsesEditTime", randOk);
        }

        // 6. StudioModulation zero 1-block tempo lag in synced mode.
        {
            ScopedEditTempo tempoGuard(edit, 240.0);
            auto pA = createPlugin(edit, StudioModulationPlugin::xmlTypeName);
            auto pB = createPlugin(edit, StudioModulationPlugin::xmlTypeName);
            bool modOk = false;
            if (pA != nullptr && pB != nullptr) {
                for (auto* p : { pA.get(), pB.get() }) {
                    p->baseClassInitialise(kInitInfo);
                    p->reset();
                    setParameter(*p, "mode", 3.0f);
                    setParameter(*p, "sync", 1.0f);
                    setParameter(*p, "syncDivision", 3.0f);
                    setParameter(*p, "depth", 100.0f);
                }
                if (auto* modB = dynamic_cast<StudioModulationPlugin*>(pB.get()))
                    modB->setTempoBpm(240.0);
                juce::AudioBuffer<float> bufA(2, kBlockSize), bufB(2, kBlockSize);
                for (int c = 0; c < 2; ++c) {
                    for (int s = 0; s < kBlockSize; ++s) {
                        bufA.setSample(c, s, 0.5f);
                        bufB.setSample(c, s, 0.5f);
                    }
                }
                te::MidiMessageArray midi;
                const te::TimeRange range { te::TimePosition::fromSeconds(0.0),
                                              te::TimePosition::fromSeconds(static_cast<double>(kBlockSize) / kSampleRate) };
                te::PluginRenderContext rcA(&bufA, 0, kBlockSize, &midi, 0.0, range, true, false, false, false);
                te::PluginRenderContext rcB(&bufB, 0, kBlockSize, &midi, 0.0, range, true, false, false, false);
                pA->applyToBuffer(rcA);
                pB->applyToBuffer(rcB);
                float maxDiff = 0.0f;
                for (int c = 0; c < 2; ++c)
                    for (int s = 0; s < kBlockSize; ++s)
                        maxDiff = std::max(maxDiff, std::abs(bufA.getSample(c, s) - bufB.getSample(c, s)));
                pA->baseClassDeinitialise();
                pB->baseClassDeinitialise();
                modOk = maxDiff < 1.0e-5f;
            }
            check("S1_StudioModulationZeroOneBlockTempoLag", modOk);
        }
    }
}

} // namespace kantus::tests
