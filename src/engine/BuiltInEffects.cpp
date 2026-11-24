#include "engine/BuiltInEffects.h"

#include <tracktion_engine/tracktion_engine.h>

namespace kantus {
namespace {

namespace te = tracktion;

const std::vector<BuiltInEffectInfo> kStockEffects {
    { "4-Band EQ", te::EqualiserPlugin::xmlTypeName, "Stock", "Gentle four band tone shaping" },
    { "Compressor", te::CompressorPlugin::xmlTypeName, "Stock", "Simple threshold compressor" },
    { "Delay", te::DelayPlugin::xmlTypeName, "Stock", "Feedback delay with mix" },
    { "Reverb", te::ReverbPlugin::xmlTypeName, "Stock", "Room and hall reverb" },
    { "Chorus", te::ChorusPlugin::xmlTypeName, "Stock", "Modulated chorus" },
    { "Phaser", te::PhaserPlugin::xmlTypeName, "Stock", "Swept phase effect" },
    { "Pitch Shift", te::PitchShiftPlugin::xmlTypeName, "Stock", "Semitone and cent shift" },
    { "Low Pass", te::LowPassPlugin::xmlTypeName, "Stock", "Resonant low pass filter" },
    { "Impulse Response", te::ImpulseResponsePlugin::xmlTypeName, "Stock", "Cabinet and space convolution" },
    { "Tone Generator", te::ToneGeneratorPlugin::xmlTypeName, "Stock", "Test tone and calibration" }
};

const std::vector<BuiltInEffectInfo> kKantusEffects {
    { "Studio Reverb", "kantusStudioReverb", "Kantus", "Room, plate, hall, chamber, shimmer and IR reverb" },
    { "Tape Delay", "kantusTapeDelay", "Kantus", "Tempo synced tape echo with wow, flutter and ducking" },
    { "Studio Modulation", "kantusModulation", "Kantus", "BBD chorus, string ensemble, phaser and tremolo" }
};

const std::vector<BuiltInEffectInfo> kKantusMidiEffects {
    { "Arpeggiator", "kantusArpeggiator", "MIDI", "Tempo synced arpeggiator with swing, gate and latch" },
    { "Chord Trigger", "kantusChordTrigger", "MIDI", "Single notes to voiced chords with diatonic snapping" },
    { "MIDI Transposer", "kantusMidiTransposer", "MIDI", "Semitone shift with scale snap and velocity window" }
};

const std::vector<BuiltInEffectInfo> kAirwindowsEffects {
    { "ADClip 7", "airwindows_adclip7", "Dynamics", "Soft clipper with AD smoothing" },
    { "Air", "airwindows_air", "EQ", "Adds high air without harshness" },
    { "Bass Drive", "airwindows_bassdrive", "Saturation", "Bass focused saturation" },
    { "Bit Glitter", "airwindows_glitter", "Saturation", "Lo fi bit and sample rate crunch" },
    { "Bite", "airwindows_bite", "Saturation", "Midrange edge and attitude" },
    { "Butter Comp 2", "airwindows_buttercomp2", "Dynamics", "Smooth bus compression" },
    { "Channel 6", "airwindows_channel6", "Console", "Console channel colour" },
    { "Crystal", "airwindows_crystal", "Saturation", "Bright harmonic exciter" },
    { "DeBess", "airwindows_debess", "Repair", "De esser" },
    { "Density", "airwindows_density", "Dynamics", "Density and glue" },
    { "Desk", "airwindows_desk", "Console", "Console desk colour" },
    { "Drum Slam", "airwindows_drumslam", "Dynamics", "Parallel drum compression" },
    { "EQ", "airwindows_eq", "EQ", "Musical tone control" },
    { "From Tape", "airwindows_fromtape", "Tape", "Tape playback colour" },
    { "Highpass", "airwindows_highpass", "EQ", "Clean high pass" },
    { "Iron Oxide 5", "airwindows_ironoxide5", "Tape", "Tape saturation" },
    { "Loud", "airwindows_loud", "Dynamics", "Loudness and density" },
    { "Melt", "airwindows_melt", "Saturation", "Softening saturation" },
    { "Purest Drive", "airwindows_purestdrive", "Saturation", "Minimal drive" },
    { "Purest Echo", "airwindows_purestecho", "Delay", "Simple echo" },
    { "Purest Squish", "airwindows_purestsquish", "Dynamics", "Gentle compression" },
    { "Purest Warm", "airwindows_purestwarm", "Saturation", "Warmth without mud" },
    { "Recurve", "airwindows_recurve", "EQ", "Curved tone shaping" },
    { "Slew 2", "airwindows_slew2", "Saturation", "Slew rate limiting colour" },
    { "Smooth", "airwindows_smooth", "Dynamics", "Level smoothing" },
    { "Tape Delay", "airwindows_tapedelay", "Delay", "Tape style delay" },
    { "To Tape 5", "airwindows_totape5", "Tape", "Record to tape colour" },
    { "Tremolo", "airwindows_tremolo", "Modulation", "Fluctuating amplitude modulation" },
    { "Voice Trick", "airwindows_voicetrick", "Vocal", "Vocal presence and body" },
    { "Wider", "airwindows_wider", "Stereo", "Mono safe stereo widening" }
};

const std::vector<StockChainPreset> kStockChains {
    { "Vocal",
      "Channel EQ, Compressor, Reverb send and Delay send",
      { te::EqualiserPlugin::xmlTypeName,
        te::CompressorPlugin::xmlTypeName,
        te::ReverbPlugin::xmlTypeName,
        te::DelayPlugin::xmlTypeName } }
};

} // namespace

const std::vector<BuiltInEffectInfo>& stockEffects()
{
    return kStockEffects;
}

const std::vector<BuiltInEffectInfo>& airwindowsEffects()
{
    return kAirwindowsEffects;
}

const std::vector<BuiltInEffectInfo>& kantusEffects()
{
    return kKantusEffects;
}

const std::vector<BuiltInEffectInfo>& kantusMidiEffects()
{
    return kKantusMidiEffects;
}

const BuiltInEffectInfo* findBuiltInEffect(const juce::String& xmlTypeName)
{
    for (const auto& effect : kStockEffects)
        if (effect.xmlTypeName == xmlTypeName)
            return &effect;
    for (const auto& effect : kAirwindowsEffects)
        if (effect.xmlTypeName == xmlTypeName)
            return &effect;
    for (const auto& effect : kKantusEffects)
        if (effect.xmlTypeName == xmlTypeName)
            return &effect;
    for (const auto& effect : kKantusMidiEffects)
        if (effect.xmlTypeName == xmlTypeName)
            return &effect;
    return nullptr;
}

const std::vector<StockChainPreset>& stockChainPresets()
{
    return kStockChains;
}

namespace effects {

double delayLengthMsForDivision(double bpm, const juce::String& division)
{
    if (bpm <= 0.0)
        return 0.0;

    juce::String text = division.trim().toLowerCase();
    bool triplet = false;
    bool dotted = false;
    if (text.endsWithChar('t')) {
        triplet = true;
        text = text.dropLastCharacters(1);
    } else if (text.endsWithChar('.')) {
        dotted = true;
        text = text.dropLastCharacters(1);
    }

    const int slash = text.indexOfChar('/');
    if (slash <= 0)
        return 0.0;

    const double numerator = text.substring(0, slash).getDoubleValue();
    const double denominator = text.substring(slash + 1).getDoubleValue();
    if (numerator <= 0.0 || denominator <= 0.0)
        return 0.0;

    const double beatMs = 60000.0 / bpm;
    double ms = beatMs * 4.0 * (numerator / denominator);
    if (triplet)
        ms *= 2.0 / 3.0;
    if (dotted)
        ms *= 1.5;
    return ms;
}

bool applyDelaySync(tracktion::DelayPlugin& delay, double bpm, const juce::String& division)
{
    const double ms = delayLengthMsForDivision(bpm, division);
    if (ms <= 0.0)
        return false;

    delay.lengthMs = juce::jlimit(1, 2000, juce::roundToInt(ms));
    return true;
}

} // namespace effects

} // namespace kantus
