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
    { "EQ",       ChannelEqPlugin::xmlTypeName,       "EQ",         "Eight bands to shape the tone, with a curve you drag" },
    { "Dynamics", ChannelDynamicsPlugin::xmlTypeName, "Dynamics",   "Gate, compressor and limiter" },
    { "Limiter",   MasterLimiterPlugin::xmlTypeName,   "Dynamics",   "Keeps every peak under a ceiling" },
    { "De-Esser",         "airwindows_debess",                "Dynamics",   "Softens sharp s sounds in a voice" },
    { "Filter",    StudioFilterPlugin::xmlTypeName,    "Filter",     "Takes the lows, the highs or a band away" },
    { "Reverb",    StudioReverbPlugin::xmlTypeName,    "Reverb",     "Room, plate, hall, chamber, shimmer or a space of your own" },
    { "Tape Delay",       TapeDelayPlugin::xmlTypeName,       "Delay",      "Echoes in time with the song, like an old tape machine" },
    { "Modulation",StudioModulationPlugin::xmlTypeName,"Modulation", "Chorus, ensemble, phaser and tremolo" },
    { "Drive",     StudioDrivePlugin::xmlTypeName,     "Saturation", "Warmth and grit from tube, tape, console or bitcrush" },
    { "Pitch Shift",      te::PitchShiftPlugin::xmlTypeName,  "Pitch",      "Moves the pitch up or down" },
    { "Tuner and Gain",  UtilityTunerPlugin::xmlTypeName,    "Imaging",    "Tuner, gain, width, mono and polarity" },
    { "Loudness Meter",     StudioMeterPlugin::xmlTypeName,     "Metering",   "Shows how loud it is, in LUFS and in peaks" },
    { "Test Tone",  StudioOscillatorPlugin::xmlTypeName,"Utility",    "A steady tone or noise to check your speakers" }
};

const std::vector<BuiltInEffectInfo> kKantusMidiEffects {
    { "Arpeggiator",     KantusArpeggiatorPlugin::xmlTypeName,   "MIDI effect", "Plays the notes you hold one after the other" },
    { "One-Finger Chords",   KantusChordTriggerPlugin::xmlTypeName,  "MIDI effect", "Turns each note into a chord" },
    { "Transpose", KantusMidiTransposerPlugin::xmlTypeName,"MIDI effect", "Moves the notes, and keeps them in a scale" },
    { "Note Repeat",   KantusNoteRepeaterPlugin::xmlTypeName,  "MIDI effect", "Repeats each note in time with the song" },
    { "Randomize",      KantusRandomizerPlugin::xmlTypeName,    "MIDI effect", "Changes pitch and loudness a little from note to note" },
    { "Velocity", KantusVelocityProcessorPlugin::xmlTypeName, "MIDI effect", "How hard you play, and how loud that sounds" },
    { "Controller Map",        KantusModifierPlugin::xmlTypeName,      "MIDI effect", "Sends one controller on as another" },
    { "Controller LFO",       KantusModulatorPlugin::xmlTypeName,     "MIDI effect", "Moves a controller up and down in time with the song" }
};

/** The Tracktion built-ins exposed under the Tracktion group (plan 22, F-06). Tracktion
    Reverb, Delay, Compressor and Equaliser stay out: the in-house Studio Reverb, Tape Delay,
    Channel Dynamics and Channel EQ cover them.

    Impulse Response is declared in the pinned engine and the host registers its type
    (PluginHostManager::registerBuiltInPluginTypes), so the picker can create it. */
const std::vector<BuiltInEffectInfo> kTracktionEffects {
    { "Chorus",           te::ChorusPlugin::xmlTypeName,              "Simple", "A simple chorus" },
    { "Phaser",           te::PhaserPlugin::xmlTypeName,              "Simple", "A simple phaser" },
    { "Reverb Space", te::ImpulseResponsePlugin::xmlTypeName,     "Simple", "The sound of a room, from a file" },
    { "Low Pass",         te::LowPassPlugin::xmlTypeName,             "Simple", "A simple filter that takes the highs away" }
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
      "EQ, Dynamics, De-Esser, Reverb and Tape Delay",
      { ChannelEqPlugin::xmlTypeName,
        ChannelDynamicsPlugin::xmlTypeName,
        "airwindows_debess",
        StudioReverbPlugin::xmlTypeName,
        TapeDelayPlugin::xmlTypeName } },
    { "Broadcast PodMic",
      "Filter, EQ, Dynamics and De-Esser",
      { StudioFilterPlugin::xmlTypeName,
        ChannelEqPlugin::xmlTypeName,
        ChannelDynamicsPlugin::xmlTypeName,
        "airwindows_debess" } },
    { "Drum Bus",
      "Drive, Dynamics, EQ and Reverb",
      { StudioDrivePlugin::xmlTypeName,
        ChannelDynamicsPlugin::xmlTypeName,
        ChannelEqPlugin::xmlTypeName,
        StudioReverbPlugin::xmlTypeName } },
    { "Bass Polish",
      "Drive, Dynamics and EQ",
      { StudioDrivePlugin::xmlTypeName,
        ChannelDynamicsPlugin::xmlTypeName,
        ChannelEqPlugin::xmlTypeName } },
    { "Electric Piano",
      "Chorus, EQ, Reverb and Tape Delay",
      { StudioModulationPlugin::xmlTypeName,
        ChannelEqPlugin::xmlTypeName,
        StudioReverbPlugin::xmlTypeName,
        TapeDelayPlugin::xmlTypeName } },
    { "Mix Bus Glue",
      "Drive, EQ, Dynamics and Limiter",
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
            *error = "This plugin cannot load a reverb space.";
        return false;
    }

    if (! file.existsAsFile()) {
        if (error != nullptr)
            *error = "This file is gone.";
        return false;
    }

    const auto extension = file.getFileExtension().toLowerCase();

    if (extension != ".wav" && extension != ".flac") {
        if (error != nullptr)
            *error = "Use a WAV or FLAC file.";
        return false;
    }

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));

    if (reader == nullptr || reader->lengthInSamples <= 0) {
        if (error != nullptr)
            *error = "This file could not be read.";
        return false;
    }

    constexpr juce::int64 kMaxIrSamples = 48000ll * 60ll;
    constexpr int kMaxIrChannels = 8;

    if (reader->numChannels == 0 || reader->numChannels > kMaxIrChannels
        || reader->lengthInSamples > kMaxIrSamples) {
        if (error != nullptr)
            *error = "This file is too long or has too many channels.";
        return false;
    }

    juce::AudioBuffer<float> buffer(static_cast<int>(reader->numChannels),
                                    static_cast<int>(reader->lengthInSamples));

    if (! reader->read(&buffer, 0, buffer.getNumSamples(), 0, true, true)) {
        if (error != nullptr)
            *error = "This file could not be read.";
        return false;
    }

    undo::beginTransaction(plugin.edit, "Load Reverb Space");

    // The buffer overload stores the impulse as FLAC in the plugin state, which is what
    // reloads it after a project load, so a WAV source survives a save and reload.
    if (! ir->loadImpulseResponse(std::move(buffer), reader->sampleRate,
                                  static_cast<int>(reader->bitsPerSample))) {
        if (error != nullptr)
            *error = "This file could not be loaded.";
        return false;
    }

    ir->name = file.getFileNameWithoutExtension();
    return true;
}

} // namespace kantus
