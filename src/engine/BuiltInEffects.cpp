#include "engine/BuiltInEffects.h"

#include "engine/AirwindowsCatalog.h"
#include "engine/UndoScope.h"

#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/MasterLimiterProcessor.h"
#include "dsp/MidiFxPlugins.h"
#include "dsp/StudioDrivePlugin.h"
#include "dsp/StudioFilterPlugin.h"
#include "dsp/StudioMeterPlugin.h"
#include "dsp/StudioModulationPlugin.h"
#include "dsp/StudioOscillatorPlugin.h"
#include "dsp/StudioReverbPlugin.h"
#include "dsp/TapeDelayPlugin.h"
#include "dsp/UtilityTunerProcessor.h"

#include <tracktion_engine/tracktion_engine.h>

namespace kantus {
namespace {

namespace te = tracktion;

const std::vector<BuiltInEffectInfo> kKantusEffects {
    { "Channel EQ",       ChannelEqPlugin::xmlTypeName,       "EQ",         "8-band parametric EQ with 64-bin live FFT" },
    { "Channel Dynamics", ChannelDynamicsPlugin::xmlTypeName, "Dynamics",   "Gate, soft-knee compressor, and safety limiter" },
    { "Master Limiter",   MasterLimiterPlugin::xmlTypeName,   "Dynamics",   "Lookahead 4x true-peak brickwall limiter" },
    { "De-Esser",         "airwindows_debess",                "Dynamics",   "Transparent vocal sibilance suppressor" },
    { "Studio Filter",    StudioFilterPlugin::xmlTypeName,    "Filter",     "12/24 dB LP, HP, BP, and Notch resonant filter" },
    { "Studio Reverb",    StudioReverbPlugin::xmlTypeName,    "Reverb",     "Room, Plate, Hall, Chamber, Shimmer, and IR reverb" },
    { "Tape Delay",       TapeDelayPlugin::xmlTypeName,       "Delay",      "Tempo-synced tape echo with wow, flutter, and ducking" },
    { "Studio Modulation",StudioModulationPlugin::xmlTypeName,"Modulation", "BBD Chorus, Ensemble, 6-Stage Phaser, and Tremolo" },
    { "Studio Drive",     StudioDrivePlugin::xmlTypeName,     "Saturation", "Tube, Tape, Console, and Bitcrush harmonic drive" },
    { "Pitch Shift",      te::PitchShiftPlugin::xmlTypeName,  "Pitch",      "Real-time semitone and octave pitch shifter" },
    { "Utility & Tuner",  UtilityTunerPlugin::xmlTypeName,    "Imaging",    "Gain, polarity invert, stereo width, mono, and vocal tuner" },
    { "Studio Meter",     StudioMeterPlugin::xmlTypeName,     "Metering",   "Peak, RMS, LUFS loudness, and stereo phase correlation" },
    { "Test Oscillator",  StudioOscillatorPlugin::xmlTypeName,"Utility",    "Calibration tone & noise generator (starts muted)" }
};

const std::vector<BuiltInEffectInfo> kKantusMidiEffects {
    { "Arpeggiator",     KantusArpeggiatorPlugin::xmlTypeName,   "MIDI FX", "Tempo-synced arpeggiator with swing, gate, and latch" },
    { "Chord Trigger",   KantusChordTriggerPlugin::xmlTypeName,  "MIDI FX", "Single notes to voiced chords with diatonic snap" },
    { "MIDI Transposer", KantusMidiTransposerPlugin::xmlTypeName,"MIDI FX", "Semitone shift with scale snap and velocity window" },
    { "Note Repeater",   KantusNoteRepeaterPlugin::xmlTypeName,  "MIDI FX", "Tempo-synced note repeats with gate and velocity decay" },
    { "Randomizer",      KantusRandomizerPlugin::xmlTypeName,    "MIDI FX", "Deterministic pitch and velocity variation per note" },
    { "Velocity Processor", KantusVelocityProcessorPlugin::xmlTypeName, "MIDI FX", "Velocity window mapping with an exponential curve" },
    { "Modifier",        KantusModifierPlugin::xmlTypeName,      "MIDI FX", "CC remap with scale and polarity invert" },
    { "Modulator",       KantusModulatorPlugin::xmlTypeName,     "MIDI FX", "Tempo-synced LFO written as a CC stream" }
};

/** The Tracktion built-ins exposed under the Tracktion group (plan 22, F-06). Tracktion
    Reverb, Delay, Compressor and Equaliser stay out: the in-house Studio Reverb, Tape Delay,
    Channel Dynamics and Channel EQ cover them.

    Impulse Response is declared in the pinned engine and the host registers its type
    (PluginHostManager::registerBuiltInPluginTypes), so the picker can create it. */
const std::vector<BuiltInEffectInfo> kTracktionEffects {
    { "Chorus",           te::ChorusPlugin::xmlTypeName,              "Tracktion", "Classic Tracktion chorus" },
    { "Phaser",           te::PhaserPlugin::xmlTypeName,              "Tracktion", "Classic Tracktion phaser" },
    { "Impulse Response", te::ImpulseResponsePlugin::xmlTypeName,     "Tracktion", "Convolution reverb loaded from an impulse response file" },
    { "Low Pass",         te::LowPassPlugin::xmlTypeName,             "Tracktion", "Resonant Tracktion low pass filter" }
};

const std::vector<BuiltInEffectInfo>& buildCombinedCatalog()
{
    static const std::vector<BuiltInEffectInfo> all = [] {
        std::vector<BuiltInEffectInfo> v;
        v.reserve(kKantusEffects.size() + kKantusMidiEffects.size());
        v.insert(v.end(), kKantusEffects.begin(), kKantusEffects.end());
        v.insert(v.end(), kKantusMidiEffects.begin(), kKantusMidiEffects.end());
        return v;
    }();
    return all;
}

const std::vector<BuiltInEffectInfo>& buildPickerCatalog()
{
    static const std::vector<BuiltInEffectInfo> all = [] {
        std::vector<BuiltInEffectInfo> v;
        const auto& native = buildCombinedCatalog();
        v.reserve(native.size() + kTracktionEffects.size());
        v.insert(v.end(), native.begin(), native.end());
        v.insert(v.end(), kTracktionEffects.begin(), kTracktionEffects.end());

        // Approved Airwindows rows are appended here. approved is false for every catalogue
        // row until the Owner approves it, so this adds nothing yet.
        for (auto& effect : approvedAirwindowsEffects())
            v.push_back(std::move(effect));

        return v;
    }();
    return all;
}

const std::vector<StockChainPreset> kStockChains {
    { "Vocal",
      "Channel EQ, Channel Dynamics, De-Esser, Studio Reverb, and Tape Delay",
      { ChannelEqPlugin::xmlTypeName,
        ChannelDynamicsPlugin::xmlTypeName,
        "airwindows_debess",
        StudioReverbPlugin::xmlTypeName,
        TapeDelayPlugin::xmlTypeName } },
    { "Broadcast PodMic",
      "Studio Filter HPF, Channel EQ, Channel Dynamics, De-Esser",
      { StudioFilterPlugin::xmlTypeName,
        ChannelEqPlugin::xmlTypeName,
        ChannelDynamicsPlugin::xmlTypeName,
        "airwindows_debess" } },
    { "Drum Bus",
      "Studio Drive Console, Channel Dynamics, Channel EQ, Studio Reverb",
      { StudioDrivePlugin::xmlTypeName,
        ChannelDynamicsPlugin::xmlTypeName,
        ChannelEqPlugin::xmlTypeName,
        StudioReverbPlugin::xmlTypeName } },
    { "Bass Polish",
      "Studio Drive Tube, Channel Dynamics, Channel EQ",
      { StudioDrivePlugin::xmlTypeName,
        ChannelDynamicsPlugin::xmlTypeName,
        ChannelEqPlugin::xmlTypeName } },
    { "Electric Piano",
      "Studio Modulation Chorus, Channel EQ, Studio Reverb, Tape Delay",
      { StudioModulationPlugin::xmlTypeName,
        ChannelEqPlugin::xmlTypeName,
        StudioReverbPlugin::xmlTypeName,
        TapeDelayPlugin::xmlTypeName } },
    { "Mix Bus Glue",
      "Studio Drive Tape, Channel EQ, Channel Dynamics, Master Limiter",
      { StudioDrivePlugin::xmlTypeName,
        ChannelEqPlugin::xmlTypeName,
        ChannelDynamicsPlugin::xmlTypeName,
        MasterLimiterPlugin::xmlTypeName } }
};

} // namespace

const std::vector<BuiltInEffectInfo>& kantusEffects()
{
    return kKantusEffects;
}

const std::vector<BuiltInEffectInfo>& kantusMidiEffects()
{
    return kKantusMidiEffects;
}

const std::vector<BuiltInEffectInfo>& allNativeEffects()
{
    return buildCombinedCatalog();
}

const std::vector<BuiltInEffectInfo>& tracktionEffects()
{
    return kTracktionEffects;
}

const std::vector<BuiltInEffectInfo>& effectPickerCatalog()
{
    return buildPickerCatalog();
}

const BuiltInEffectInfo* findBuiltInEffect(const juce::String& xmlTypeName)
{
    for (const auto& effect : effectPickerCatalog())
        if (effect.xmlTypeName == xmlTypeName)
            return &effect;
    return nullptr;
}

te::Plugin::Ptr createKantusMidiEffect(te::Edit& edit, const juce::String& xmlTypeName)
{
    // The five newer MIDI effects are created directly from their class, so a caller does not
    // depend on the host type list. Registration with PluginHostManager is an integration
    // request tracked in the stream report.
    if (xmlTypeName == KantusNoteRepeaterPlugin::xmlTypeName)
        return new KantusNoteRepeaterPlugin({ edit, KantusNoteRepeaterPlugin::create(), true });

    if (xmlTypeName == KantusRandomizerPlugin::xmlTypeName)
        return new KantusRandomizerPlugin({ edit, KantusRandomizerPlugin::create(), true });

    if (xmlTypeName == KantusVelocityProcessorPlugin::xmlTypeName)
        return new KantusVelocityProcessorPlugin({ edit, KantusVelocityProcessorPlugin::create(), true });

    if (xmlTypeName == KantusModifierPlugin::xmlTypeName)
        return new KantusModifierPlugin({ edit, KantusModifierPlugin::create(), true });

    if (xmlTypeName == KantusModulatorPlugin::xmlTypeName)
        return new KantusModulatorPlugin({ edit, KantusModulatorPlugin::create(), true });

    for (const auto& info : kantusMidiEffects())
        if (info.xmlTypeName == xmlTypeName)
            return edit.getPluginCache().createNewPlugin(xmlTypeName, {});

    return {};
}

const std::vector<StockChainPreset>& stockChainPresets()
{
    return kStockChains;
}

bool loadImpulseResponseFile(te::Plugin& plugin, const juce::File& file, juce::String* error)
{
    auto* ir = dynamic_cast<te::ImpulseResponsePlugin*>(&plugin);

    if (ir == nullptr) {
        if (error != nullptr)
            *error = "That plugin is not an impulse response loader.";
        return false;
    }

    if (! file.existsAsFile()) {
        if (error != nullptr)
            *error = "No impulse response file at that path.";
        return false;
    }

    const auto extension = file.getFileExtension().toLowerCase();

    if (extension != ".wav" && extension != ".flac") {
        if (error != nullptr)
            *error = "Use a WAV or FLAC impulse response.";
        return false;
    }

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));

    if (reader == nullptr || reader->lengthInSamples <= 0) {
        if (error != nullptr)
            *error = "The impulse response could not be read.";
        return false;
    }

    constexpr juce::int64 kMaxIrSamples = 48000ll * 60ll;
    constexpr int kMaxIrChannels = 8;

    if (reader->numChannels == 0 || reader->numChannels > kMaxIrChannels
        || reader->lengthInSamples > kMaxIrSamples) {
        if (error != nullptr)
            *error = "The impulse response exceeds the supported channel or length limit.";
        return false;
    }

    juce::AudioBuffer<float> buffer(static_cast<int>(reader->numChannels),
                                    static_cast<int>(reader->lengthInSamples));

    if (! reader->read(&buffer, 0, buffer.getNumSamples(), 0, true, true)) {
        if (error != nullptr)
            *error = "The impulse response could not be read.";
        return false;
    }

    undo::beginTransaction(plugin.edit, "Load Impulse Response");

    // The buffer overload stores the impulse as FLAC in the plugin state, which is what
    // reloads it after a project load, so a WAV source survives a save and reload.
    if (! ir->loadImpulseResponse(std::move(buffer), reader->sampleRate,
                                  static_cast<int>(reader->bitsPerSample))) {
        if (error != nullptr)
            *error = "The impulse response could not be loaded.";
        return false;
    }

    ir->name = file.getFileNameWithoutExtension();
    return true;
}

} // namespace kantus
