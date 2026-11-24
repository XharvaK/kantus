#include "engine/BuiltInPluginPresets.h"

#include <tracktion_engine/tracktion_engine.h>

namespace kantus {

namespace te = tracktion;

namespace {

struct PresetTable {
    juce::String xmlTypeName;
    std::vector<BuiltInPluginPreset> presets;
};

float gainFromDb(float decibels)
{
    return juce::Decibels::decibelsToGain(decibels);
}

const std::vector<PresetTable>& getTable()
{
    // Parameter IDs and ranges come from the pinned engine: ReverbPlugin (Reverb.cpp),
    // CompressorPlugin (Compressor.cpp, ParameterWithStateValue), DelayPlugin (Delay.cpp)
    // and EqualiserPlugin (Equaliser.cpp, EQAutomatableParameter).
    static const std::vector<PresetTable> table = {
        { te::ReverbPlugin::xmlTypeName,
          {
              { "Small Room", "Room",
                { { "room size", 0.2f }, { "damping", 0.6f }, { "wet level", 0.25f },
                  { "dry level", 0.8f }, { "width", 1.0f }, { "mode", 0.0f } } },
              { "Plate", "Plate",
                { { "room size", 0.6f }, { "damping", 0.3f }, { "wet level", 0.35f },
                  { "dry level", 0.7f }, { "width", 1.0f }, { "mode", 0.0f } } },
              { "Large Hall", "Hall",
                { { "room size", 0.9f }, { "damping", 0.4f }, { "wet level", 0.4f },
                  { "dry level", 0.6f }, { "width", 1.0f }, { "mode", 0.0f } } },
              { "Ambient Wash", "Ambient",
                { { "room size", 0.85f }, { "damping", 0.5f }, { "wet level", 0.5f },
                  { "dry level", 0.5f }, { "width", 1.0f }, { "mode", 0.0f } } },
          } },

        // Tracktion stores the compressor ratio as 1/R: 0.5 is 2:1, 0.333 is 3:1 and 0.25 is 4:1,
        // so a smaller value compresses harder.
        { te::CompressorPlugin::xmlTypeName,
          {
              { "Glue", "Mix Bus",
                { { "threshold", gainFromDb(-12.0f) }, { "ratio", 0.5f }, { "attack", 30.0f },
                  { "release", 150.0f }, { "output gain", 0.0f }, { "input gain", 0.0f } } },
              { "Drum Punch", "Drums",
                { { "threshold", gainFromDb(-18.0f) }, { "ratio", 0.25f }, { "attack", 8.0f },
                  { "release", 90.0f }, { "output gain", 3.0f }, { "input gain", 0.0f } } },
              { "Vocal Level", "Vocals",
                { { "threshold", gainFromDb(-20.0f) }, { "ratio", 0.333f }, { "attack", 15.0f },
                  { "release", 120.0f }, { "output gain", 2.0f }, { "input gain", 0.0f } } },
          } },

        { te::DelayPlugin::xmlTypeName,
          {
              { "Slapback", "Short",
                { { "feedback", -20.0f }, { "mix proportion", 0.2f } } },
              { "Dotted Echo", "Echo",
                { { "feedback", -8.0f }, { "mix proportion", 0.3f } } },
              { "Long Wash", "Ambient",
                { { "feedback", -3.0f }, { "mix proportion", 0.45f } } },
          } },

        // Every preset sets all four band gains, so switching presets clears the bands the previous
        // preset raised instead of leaving them active.
        { te::EqualiserPlugin::xmlTypeName,
          {
              { "Air Lift", "Bright",
                { { "Low-pass gain", 0.0f }, { "Mid gain 1", 0.0f }, { "Mid gain 2", 0.0f },
                  { "High-pass freq", 10000.0f }, { "High-pass gain", 3.0f }, { "High-pass Q", 0.7f } } },
              { "Warm Low", "Warm",
                { { "Low-pass freq", 120.0f }, { "Low-pass gain", 3.0f }, { "Low-pass Q", 0.7f },
                  { "Mid gain 1", 0.0f }, { "Mid gain 2", 0.0f }, { "High-pass gain", 0.0f } } },
              { "Mid Scoop", "Scoop",
                { { "Low-pass freq", 80.0f }, { "Low-pass gain", 2.0f },
                  { "Mid freq 1", 800.0f }, { "Mid gain 1", -4.0f }, { "Mid Q 1", 1.0f },
                  { "Mid gain 2", 0.0f }, { "High-pass gain", 0.0f } } },
          } },

        // Phase 3 studio DSP suite. Every preset sets every parameter of its
        // plugin, so switching presets never leaves a previous value behind.
        { "kantusStudioReverb",
          {
              { "Tight Drum Room", "Drums",
                { { "mode", 0.0f }, { "preDelayMs", 6.0f }, { "decaySec", 0.45f }, { "size", 28.0f },
                  { "dampingHz", 12000.0f }, { "lowCutHz", 90.0f }, { "highCutHz", 16000.0f },
                  { "modDepth", 8.0f }, { "width", 95.0f }, { "dryPct", 100.0f }, { "wetPct", 14.0f } } },
              { "Lead Vocal Plate", "Vocals",
                { { "mode", 1.0f }, { "preDelayMs", 24.0f }, { "decaySec", 2.1f }, { "size", 60.0f },
                  { "dampingHz", 9000.0f }, { "lowCutHz", 120.0f }, { "highCutHz", 15000.0f },
                  { "modDepth", 30.0f }, { "width", 115.0f }, { "dryPct", 100.0f }, { "wetPct", 24.0f } } },
              { "Warm Rhodes Hall", "Keys",
                { { "mode", 2.0f }, { "preDelayMs", 30.0f }, { "decaySec", 3.4f }, { "size", 72.0f },
                  { "dampingHz", 5200.0f }, { "lowCutHz", 60.0f }, { "highCutHz", 11000.0f },
                  { "modDepth", 28.0f }, { "width", 120.0f }, { "dryPct", 100.0f }, { "wetPct", 26.0f } } },
              { "Intimate Wood Chamber", "Room",
                { { "mode", 3.0f }, { "preDelayMs", 12.0f }, { "decaySec", 1.1f }, { "size", 45.0f },
                  { "dampingHz", 6800.0f }, { "lowCutHz", 100.0f }, { "highCutHz", 9000.0f },
                  { "modDepth", 18.0f }, { "width", 80.0f }, { "dryPct", 100.0f }, { "wetPct", 20.0f } } },
              { "Snare Gated Room", "Drums",
                { { "mode", 0.0f }, { "preDelayMs", 4.0f }, { "decaySec", 0.32f }, { "size", 22.0f },
                  { "dampingHz", 14000.0f }, { "lowCutHz", 180.0f }, { "highCutHz", 17000.0f },
                  { "modDepth", 5.0f }, { "width", 70.0f }, { "dryPct", 100.0f }, { "wetPct", 30.0f } } },
              { "Lush Synth Shimmer", "Synth",
                { { "mode", 4.0f }, { "preDelayMs", 45.0f }, { "decaySec", 6.5f }, { "size", 88.0f },
                  { "dampingHz", 7500.0f }, { "lowCutHz", 150.0f }, { "highCutHz", 14000.0f },
                  { "modDepth", 45.0f }, { "width", 140.0f }, { "dryPct", 100.0f }, { "wetPct", 38.0f } } },
              { "100% Wet Aux Room", "Aux",
                { { "mode", 0.0f }, { "preDelayMs", 18.0f }, { "decaySec", 1.8f }, { "size", 55.0f },
                  { "dampingHz", 8500.0f }, { "lowCutHz", 60.0f }, { "highCutHz", 16000.0f },
                  { "modDepth", 22.0f }, { "width", 110.0f }, { "dryPct", 0.0f }, { "wetPct", 100.0f } } },
              { "100% Wet Aux Plate", "Aux",
                { { "mode", 1.0f }, { "preDelayMs", 26.0f }, { "decaySec", 2.6f }, { "size", 64.0f },
                  { "dampingHz", 7800.0f }, { "lowCutHz", 80.0f }, { "highCutHz", 15000.0f },
                  { "modDepth", 34.0f }, { "width", 125.0f }, { "dryPct", 0.0f }, { "wetPct", 100.0f } } },
              { "Small Bright Room", "Room",
                { { "mode", 0.0f }, { "preDelayMs", 2.0f }, { "decaySec", 0.6f }, { "size", 30.0f },
                  { "dampingHz", 16000.0f }, { "lowCutHz", 110.0f }, { "highCutHz", 19000.0f },
                  { "modDepth", 12.0f }, { "width", 100.0f }, { "dryPct", 100.0f }, { "wetPct", 16.0f } } },
              { "Dark Ambient Hall", "Ambient",
                { { "mode", 2.0f }, { "preDelayMs", 40.0f }, { "decaySec", 9.0f }, { "size", 95.0f },
                  { "dampingHz", 2800.0f }, { "lowCutHz", 40.0f }, { "highCutHz", 6500.0f },
                  { "modDepth", 35.0f }, { "width", 150.0f }, { "dryPct", 100.0f }, { "wetPct", 42.0f } } },
              { "Tiled Bathroom", "Room",
                { { "mode", 3.0f }, { "preDelayMs", 0.0f }, { "decaySec", 0.9f }, { "size", 18.0f },
                  { "dampingHz", 15500.0f }, { "lowCutHz", 220.0f }, { "highCutHz", 18500.0f },
                  { "modDepth", 6.0f }, { "width", 120.0f }, { "dryPct", 100.0f }, { "wetPct", 22.0f } } },
              { "Big Empty Warehouse", "Room",
                { { "mode", 2.0f }, { "preDelayMs", 55.0f }, { "decaySec", 7.5f }, { "size", 100.0f },
                  { "dampingHz", 4500.0f }, { "lowCutHz", 35.0f }, { "highCutHz", 8000.0f },
                  { "modDepth", 40.0f }, { "width", 145.0f }, { "dryPct", 100.0f }, { "wetPct", 35.0f } } },
              { "Vintage Plate", "Plate",
                { { "mode", 1.0f }, { "preDelayMs", 14.0f }, { "decaySec", 3.1f }, { "size", 70.0f },
                  { "dampingHz", 6200.0f }, { "lowCutHz", 140.0f }, { "highCutHz", 10500.0f },
                  { "modDepth", 38.0f }, { "width", 130.0f }, { "dryPct", 100.0f }, { "wetPct", 30.0f } } },
              { "Long Cathedral", "Hall",
                { { "mode", 2.0f }, { "preDelayMs", 70.0f }, { "decaySec", 12.5f }, { "size", 100.0f },
                  { "dampingHz", 5000.0f }, { "lowCutHz", 30.0f }, { "highCutHz", 12000.0f },
                  { "modDepth", 30.0f }, { "width", 150.0f }, { "dryPct", 100.0f }, { "wetPct", 40.0f } } },
              { "Short Slap Room", "Room",
                { { "mode", 0.0f }, { "preDelayMs", 0.0f }, { "decaySec", 0.28f }, { "size", 16.0f },
                  { "dampingHz", 13000.0f }, { "lowCutHz", 160.0f }, { "highCutHz", 16500.0f },
                  { "modDepth", 3.0f }, { "width", 85.0f }, { "dryPct", 100.0f }, { "wetPct", 18.0f } } },
              { "Studio Booth", "Room",
                { { "mode", 3.0f }, { "preDelayMs", 1.0f }, { "decaySec", 0.5f }, { "size", 10.0f },
                  { "dampingHz", 9000.0f }, { "lowCutHz", 200.0f }, { "highCutHz", 7500.0f },
                  { "modDepth", 7.0f }, { "width", 60.0f }, { "dryPct", 100.0f }, { "wetPct", 15.0f } } },
              { "Shimmer Air Pad", "Ambient",
                { { "mode", 4.0f }, { "preDelayMs", 60.0f }, { "decaySec", 10.0f }, { "size", 92.0f },
                  { "dampingHz", 10000.0f }, { "lowCutHz", 200.0f }, { "highCutHz", 17500.0f },
                  { "modDepth", 50.0f }, { "width", 150.0f }, { "dryPct", 100.0f }, { "wetPct", 45.0f } } },
              { "Chamber Strings", "Strings",
                { { "mode", 3.0f }, { "preDelayMs", 20.0f }, { "decaySec", 2.2f }, { "size", 62.0f },
                  { "dampingHz", 7200.0f }, { "lowCutHz", 80.0f }, { "highCutHz", 12500.0f },
                  { "modDepth", 24.0f }, { "width", 135.0f }, { "dryPct", 100.0f }, { "wetPct", 28.0f } } },
          } },

        { "kantusTapeDelay",
          {
              { "Vocal 1/4 Throw (Ducked)", "Vocal",
                { { "syncDivision", 6.0f }, { "timeMs", 375.0f }, { "feedback", 32.0f }, { "lowCutHz", 180.0f },
                  { "highCutHz", 9000.0f }, { "pingPong", 0.0f }, { "wowFlutter", 18.0f },
                  { "ducking", 65.0f }, { "saturation", 22.0f }, { "mix", 28.0f } } },
              { "Dotted-Eighth Guitar Edge", "Guitar",
                { { "syncDivision", 4.0f }, { "timeMs", 280.0f }, { "feedback", 40.0f }, { "lowCutHz", 320.0f },
                  { "highCutHz", 7500.0f }, { "pingPong", 0.0f }, { "wowFlutter", 12.0f },
                  { "ducking", 0.0f }, { "saturation", 30.0f }, { "mix", 30.0f } } },
              { "Vintage Slapback 95ms", "Guitar",
                { { "syncDivision", 0.0f }, { "timeMs", 95.0f }, { "feedback", 18.0f }, { "lowCutHz", 220.0f },
                  { "highCutHz", 6500.0f }, { "pingPong", 0.0f }, { "wowFlutter", 20.0f },
                  { "ducking", 0.0f }, { "saturation", 35.0f }, { "mix", 26.0f } } },
              { "Wide Ping-Pong Keys", "Keys",
                { { "syncDivision", 3.0f }, { "timeMs", 250.0f }, { "feedback", 42.0f }, { "lowCutHz", 140.0f },
                  { "highCutHz", 11000.0f }, { "pingPong", 1.0f }, { "wowFlutter", 15.0f },
                  { "ducking", 0.0f }, { "saturation", 15.0f }, { "mix", 32.0f } } },
              { "Dub Warm Tape Echo", "Dub",
                { { "syncDivision", 6.0f }, { "timeMs", 375.0f }, { "feedback", 78.0f }, { "lowCutHz", 250.0f },
                  { "highCutHz", 4200.0f }, { "pingPong", 0.0f }, { "wowFlutter", 45.0f },
                  { "ducking", 0.0f }, { "saturation", 55.0f }, { "mix", 40.0f } } },
              { "100% Wet Aux Delay", "Aux",
                { { "syncDivision", 3.0f }, { "timeMs", 250.0f }, { "feedback", 35.0f }, { "lowCutHz", 120.0f },
                  { "highCutHz", 8500.0f }, { "pingPong", 1.0f }, { "wowFlutter", 20.0f },
                  { "ducking", 0.0f }, { "saturation", 25.0f }, { "mix", 100.0f } } },
              { "Ambient 1/2 Tap", "Ambient",
                { { "syncDivision", 8.0f }, { "timeMs", 1000.0f }, { "feedback", 70.0f }, { "lowCutHz", 60.0f },
                  { "highCutHz", 5000.0f }, { "pingPong", 0.0f }, { "wowFlutter", 30.0f },
                  { "ducking", 20.0f }, { "saturation", 30.0f }, { "mix", 35.0f } } },
              { "Country Slapback", "Guitar",
                { { "syncDivision", 0.0f }, { "timeMs", 118.0f }, { "feedback", 12.0f }, { "lowCutHz", 260.0f },
                  { "highCutHz", 8000.0f }, { "pingPong", 0.0f }, { "wowFlutter", 10.0f },
                  { "ducking", 25.0f }, { "saturation", 20.0f }, { "mix", 24.0f } } },
              { "Modulated Lo-Fi Echo", "Lo-Fi",
                { { "syncDivision", 4.0f }, { "timeMs", 280.0f }, { "feedback", 55.0f }, { "lowCutHz", 600.0f },
                  { "highCutHz", 2600.0f }, { "pingPong", 0.0f }, { "wowFlutter", 80.0f },
                  { "ducking", 0.0f }, { "saturation", 70.0f }, { "mix", 38.0f } } },
              { "Tight Room Throw", "Room",
                { { "syncDivision", 5.0f }, { "timeMs", 250.0f }, { "feedback", 28.0f }, { "lowCutHz", 200.0f },
                  { "highCutHz", 12000.0f }, { "pingPong", 0.0f }, { "wowFlutter", 8.0f },
                  { "ducking", 45.0f }, { "saturation", 12.0f }, { "mix", 22.0f } } },
              { "Long Dub Wash", "Dub",
                { { "syncDivision", 6.0f }, { "timeMs", 375.0f }, { "feedback", 88.0f }, { "lowCutHz", 300.0f },
                  { "highCutHz", 3400.0f }, { "pingPong", 1.0f }, { "wowFlutter", 55.0f },
                  { "ducking", 0.0f }, { "saturation", 60.0f }, { "mix", 45.0f } } },
              { "Stereo Quarter Bounce", "Keys",
                { { "syncDivision", 3.0f }, { "timeMs", 250.0f }, { "feedback", 48.0f }, { "lowCutHz", 150.0f },
                  { "highCutHz", 10000.0f }, { "pingPong", 1.0f }, { "wowFlutter", 22.0f },
                  { "ducking", 35.0f }, { "saturation", 20.0f }, { "mix", 30.0f } } },
          } },

        { "kantusModulation",
          {
              { "Suitcase Rhodes Pan Tremolo", "Keys",
                { { "mode", 3.0f }, { "rateHz", 4.5f }, { "depth", 70.0f }, { "feedback", 0.0f },
                  { "warmth", 45.0f }, { "stereoPhase", 180.0f }, { "mix", 100.0f },
                  { "sync", 0.0f }, { "syncDivision", 0.0f } } },
              { "Classic Juno Chorus I", "Keys",
                { { "mode", 0.0f }, { "rateHz", 0.55f }, { "depth", 40.0f }, { "feedback", 8.0f },
                  { "warmth", 25.0f }, { "stereoPhase", 90.0f }, { "mix", 45.0f },
                  { "sync", 0.0f }, { "syncDivision", 0.0f } } },
              { "Lush Chorus I+II", "Synth",
                { { "mode", 1.0f }, { "rateHz", 0.35f }, { "depth", 75.0f }, { "feedback", 20.0f },
                  { "warmth", 40.0f }, { "stereoPhase", 120.0f }, { "mix", 60.0f },
                  { "sync", 0.0f }, { "syncDivision", 0.0f } } },
              { "Wurlitzer Vibrato", "Keys",
                { { "mode", 3.0f }, { "rateHz", 6.2f }, { "depth", 60.0f }, { "feedback", 0.0f },
                  { "warmth", 55.0f }, { "stereoPhase", 0.0f }, { "mix", 100.0f },
                  { "sync", 0.0f }, { "syncDivision", 0.0f } } },
              { "80s Clean Guitar Chorus", "Guitar",
                { { "mode", 0.0f }, { "rateHz", 0.9f }, { "depth", 55.0f }, { "feedback", 15.0f },
                  { "warmth", 20.0f }, { "stereoPhase", 90.0f }, { "mix", 50.0f },
                  { "sync", 0.0f }, { "syncDivision", 0.0f } } },
              { "Slow Phased Pad", "Pad",
                { { "mode", 2.0f }, { "rateHz", 0.18f }, { "depth", 80.0f }, { "feedback", 45.0f },
                  { "warmth", 65.0f }, { "stereoPhase", 150.0f }, { "mix", 55.0f },
                  { "sync", 0.0f }, { "syncDivision", 0.0f } } },
              { "Ensemble Strings Wide", "Strings",
                { { "mode", 1.0f }, { "rateHz", 0.28f }, { "depth", 85.0f }, { "feedback", 12.0f },
                  { "warmth", 50.0f }, { "stereoPhase", 180.0f }, { "mix", 65.0f },
                  { "sync", 0.0f }, { "syncDivision", 0.0f } } },
              { "Tape Flutter Chorus", "Lo-Fi",
                { { "mode", 0.0f }, { "rateHz", 3.1f }, { "depth", 30.0f }, { "feedback", 25.0f },
                  { "warmth", 80.0f }, { "stereoPhase", 60.0f }, { "mix", 40.0f },
                  { "sync", 0.0f }, { "syncDivision", 0.0f } } },
              { "Subtle Stereo Widener", "Stereo",
                { { "mode", 0.0f }, { "rateHz", 0.21f }, { "depth", 22.0f }, { "feedback", 0.0f },
                  { "warmth", 10.0f }, { "stereoPhase", 180.0f }, { "mix", 30.0f },
                  { "sync", 0.0f }, { "syncDivision", 0.0f } } },
              { "Fast Rotary Tremolo", "Rotary",
                { { "mode", 3.0f }, { "rateHz", 7.4f }, { "depth", 90.0f }, { "feedback", 0.0f },
                  { "warmth", 35.0f }, { "stereoPhase", 90.0f }, { "mix", 100.0f },
                  { "sync", 0.0f }, { "syncDivision", 0.0f } } },
              { "Deep Phase Sweep", "Pad",
                { { "mode", 2.0f }, { "rateHz", 0.6f }, { "depth", 100.0f }, { "feedback", 70.0f },
                  { "warmth", 20.0f }, { "stereoPhase", 180.0f }, { "mix", 70.0f },
                  { "sync", 0.0f }, { "syncDivision", 0.0f } } },
              { "BBD Chorus II", "Keys",
                { { "mode", 0.0f }, { "rateHz", 1.4f }, { "depth", 65.0f }, { "feedback", 30.0f },
                  { "warmth", 60.0f }, { "stereoPhase", 130.0f }, { "mix", 55.0f },
                  { "sync", 0.0f }, { "syncDivision", 1.0f } } },
          } },
    };

    return table;
}

} // namespace

const std::vector<BuiltInPluginPreset>& BuiltInPluginPresets::getPresets(const juce::String& xmlTypeName)
{
    static const std::vector<BuiltInPluginPreset> none;

    for (const auto& entry : getTable())
        if (entry.xmlTypeName == xmlTypeName)
            return entry.presets;

    return none;
}

} // namespace kantus
