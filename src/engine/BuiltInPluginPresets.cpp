#include "engine/BuiltInPluginPresets.h"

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
#include "engine/UndoScope.h"

#include <tracktion_engine/tracktion_engine.h>

#include <array>

namespace kantus {

namespace te = tracktion;

namespace {

struct PresetTable {
    juce::String xmlTypeName;
    std::vector<BuiltInPluginPreset> presets;
};

struct ChannelEqPreset {
    const char* name;
    const char* category;
    std::array<ChannelEqPlugin::Band, ChannelEqPlugin::numBands> bands;
};

struct ChannelDynamicsPreset {
    const char* name;
    const char* category;
    ChannelDynamicsPlugin::Params params;
};

struct MasterLimiterPreset {
    const char* name;
    const char* category;
    MasterLimiterPlugin::Params params;
};

struct UtilityTunerPreset {
    const char* name;
    const char* category;
    float gainDb;
    float width;
    bool mono;
    bool invert;
};

const std::vector<ChannelEqPreset>& getChannelEqPresets()
{
    using Band = ChannelEqPlugin::Band;
    static const std::vector<ChannelEqPreset> table {
        { "Flat Reset", "Utility", {{
            { false, ChannelEqPlugin::LowCut,   80.0f,    0.0f, 0.71f },
            { true,  ChannelEqPlugin::LowShelf, 100.0f,   0.0f, 0.71f },
            { true,  ChannelEqPlugin::Peak,     250.0f,   0.0f, 1.0f },
            { true,  ChannelEqPlugin::Peak,     600.0f,   0.0f, 1.0f },
            { true,  ChannelEqPlugin::Peak,     1500.0f,  0.0f, 1.0f },
            { true,  ChannelEqPlugin::Peak,     3500.0f,  0.0f, 1.0f },
            { true,  ChannelEqPlugin::HighShelf,8000.0f,  0.0f, 0.71f },
            { false, ChannelEqPlugin::HighCut,  18000.0f, 0.0f, 0.71f }
        }} },
        { "Vocal Presence", "Vocals", {{
            { true,  ChannelEqPlugin::LowCut,   95.0f,    0.0f, 0.71f },
            { true,  ChannelEqPlugin::LowShelf, 140.0f,  -1.5f, 0.71f },
            { true,  ChannelEqPlugin::Peak,     280.0f,  -2.5f, 1.6f },
            { true,  ChannelEqPlugin::Peak,     850.0f,  -1.0f, 1.2f },
            { true,  ChannelEqPlugin::Peak,     3200.0f, +2.8f, 1.1f },
            { true,  ChannelEqPlugin::Peak,     6200.0f, +1.5f, 1.4f },
            { true,  ChannelEqPlugin::HighShelf,10500.0f,+3.2f, 0.71f },
            { false, ChannelEqPlugin::HighCut,  18000.0f, 0.0f, 0.71f }
        }} },
        { "Broadcast PodMic", "Vocals", {{
            { true,  ChannelEqPlugin::LowCut,   85.0f,    0.0f, 0.71f },
            { true,  ChannelEqPlugin::LowShelf, 150.0f,  +2.0f, 0.71f },
            { true,  ChannelEqPlugin::Peak,     320.0f,  -3.2f, 1.8f },
            { true,  ChannelEqPlugin::Peak,     900.0f,  -1.2f, 1.2f },
            { true,  ChannelEqPlugin::Peak,     3600.0f, +2.6f, 1.2f },
            { true,  ChannelEqPlugin::Peak,     7500.0f, +1.4f, 1.5f },
            { true,  ChannelEqPlugin::HighShelf,11000.0f,+2.0f, 0.71f },
            { true,  ChannelEqPlugin::HighCut,  16500.0f, 0.0f, 0.71f }
        }} },
        { "De-Mud Warmth", "Cleanup", {{
            { true,  ChannelEqPlugin::LowCut,   60.0f,    0.0f, 0.71f },
            { true,  ChannelEqPlugin::LowShelf, 110.0f,  +1.5f, 0.71f },
            { true,  ChannelEqPlugin::Peak,     240.0f,  -3.5f, 1.5f },
            { true,  ChannelEqPlugin::Peak,     520.0f,  -2.0f, 1.3f },
            { true,  ChannelEqPlugin::Peak,     1800.0f, +0.8f, 1.0f },
            { true,  ChannelEqPlugin::Peak,     4500.0f, +1.2f, 1.0f },
            { true,  ChannelEqPlugin::HighShelf,9000.0f, +1.8f, 0.71f },
            { false, ChannelEqPlugin::HighCut,  18000.0f, 0.0f, 0.71f }
        }} },
        { "Kick Punch", "Drums", {{
            { true,  ChannelEqPlugin::LowCut,   32.0f,    0.0f, 0.71f },
            { true,  ChannelEqPlugin::LowShelf, 62.0f,   +3.5f, 0.85f },
            { true,  ChannelEqPlugin::Peak,     180.0f,  -2.5f, 1.4f },
            { true,  ChannelEqPlugin::Peak,     380.0f,  -4.0f, 1.8f },
            { true,  ChannelEqPlugin::Peak,     1500.0f,  0.0f, 1.0f },
            { true,  ChannelEqPlugin::Peak,     3800.0f, +3.0f, 1.2f },
            { true,  ChannelEqPlugin::HighShelf,8500.0f, -1.5f, 0.71f },
            { true,  ChannelEqPlugin::HighCut,  12000.0f, 0.0f, 0.71f }
        }} },
        { "Snare Crack", "Drums", {{
            { true,  ChannelEqPlugin::LowCut,   90.0f,    0.0f, 0.71f },
            { true,  ChannelEqPlugin::LowShelf, 180.0f,  +2.5f, 0.8f },
            { true,  ChannelEqPlugin::Peak,     420.0f,  -3.0f, 1.6f },
            { true,  ChannelEqPlugin::Peak,     900.0f,  -1.5f, 1.2f },
            { true,  ChannelEqPlugin::Peak,     2600.0f, +2.5f, 1.1f },
            { true,  ChannelEqPlugin::Peak,     5200.0f, +3.2f, 1.2f },
            { true,  ChannelEqPlugin::HighShelf,9500.0f, +2.0f, 0.71f },
            { false, ChannelEqPlugin::HighCut,  18000.0f, 0.0f, 0.71f }
        }} },
        { "Bass Tight & Growl", "Bass", {{
            { true,  ChannelEqPlugin::LowCut,   36.0f,    0.0f, 0.71f },
            { true,  ChannelEqPlugin::LowShelf, 85.0f,   +2.8f, 0.71f },
            { true,  ChannelEqPlugin::Peak,     220.0f,  -2.2f, 1.4f },
            { true,  ChannelEqPlugin::Peak,     750.0f,  +1.5f, 1.1f },
            { true,  ChannelEqPlugin::Peak,     1600.0f, +2.2f, 1.2f },
            { true,  ChannelEqPlugin::Peak,     3200.0f, -1.5f, 1.0f },
            { true,  ChannelEqPlugin::HighShelf,6000.0f, -3.0f, 0.71f },
            { true,  ChannelEqPlugin::HighCut,  9000.0f,  0.0f, 0.71f }
        }} },
        { "Acoustic Air & Body", "Keys", {{
            { true,  ChannelEqPlugin::LowCut,   65.0f,    0.0f, 0.71f },
            { true,  ChannelEqPlugin::LowShelf, 120.0f,  +1.2f, 0.71f },
            { true,  ChannelEqPlugin::Peak,     260.0f,  -2.0f, 1.4f },
            { true,  ChannelEqPlugin::Peak,     650.0f,  -0.8f, 1.1f },
            { true,  ChannelEqPlugin::Peak,     2200.0f, +1.2f, 1.0f },
            { true,  ChannelEqPlugin::Peak,     4800.0f, +1.8f, 1.1f },
            { true,  ChannelEqPlugin::HighShelf,10000.0f,+3.5f, 0.71f },
            { false, ChannelEqPlugin::HighCut,  18000.0f, 0.0f, 0.71f }
        }} },
        { "Telephone Radio", "Effect", {{
            { true,  ChannelEqPlugin::LowCut,   420.0f,   0.0f, 1.1f },
            { true,  ChannelEqPlugin::LowShelf, 480.0f,  -6.0f, 0.71f },
            { true,  ChannelEqPlugin::Peak,     1100.0f, +4.5f, 1.4f },
            { true,  ChannelEqPlugin::Peak,     1900.0f, +3.0f, 1.6f },
            { true,  ChannelEqPlugin::Peak,     2800.0f,  0.0f, 1.0f },
            { true,  ChannelEqPlugin::Peak,     4000.0f, -4.0f, 1.0f },
            { true,  ChannelEqPlugin::HighShelf,3200.0f, -8.0f, 0.71f },
            { true,  ChannelEqPlugin::HighCut,  3400.0f,  0.0f, 1.1f }
        }} },
        { "Master Smile Air", "Master", {{
            { true,  ChannelEqPlugin::LowCut,   28.0f,    0.0f, 0.71f },
            { true,  ChannelEqPlugin::LowShelf, 70.0f,   +1.2f, 0.71f },
            { true,  ChannelEqPlugin::Peak,     240.0f,  -0.8f, 1.1f },
            { true,  ChannelEqPlugin::Peak,     700.0f,   0.0f, 1.0f },
            { true,  ChannelEqPlugin::Peak,     2500.0f, +0.6f, 0.9f },
            { true,  ChannelEqPlugin::Peak,     5500.0f, +0.8f, 1.0f },
            { true,  ChannelEqPlugin::HighShelf,11500.0f,+1.8f, 0.71f },
            { false, ChannelEqPlugin::HighCut,  19000.0f, 0.0f, 0.71f }
        }} }
    };
    return table;
}

const std::vector<ChannelDynamicsPreset>& getChannelDynamicsPresets()
{
    static const std::vector<ChannelDynamicsPreset> table {
        { "Vocal Smooth",        "Vocals", { false, -52.0f, true, -20.0f, 3.0f,  12.0f, 110.0f, 2.5f, true, -1.0f } },
        { "Broadcast PodMic",    "Vocals", { true,  -44.0f, true, -22.0f, 3.8f,  8.0f,  95.0f,  4.0f, true, -1.0f } },
        // K2: instrument presets leave the limiter off; the master's safety limiter catches peaks.
        { "Drum Bus Glue",       "Drums",  { false, -54.0f, true, -14.0f, 2.4f,  28.0f, 140.0f, 1.8f, false, -0.8f } },
        { "Snare Snap",          "Drums",  { true,  -38.0f, true, -16.0f, 4.5f,  14.0f, 75.0f,  3.0f, false, -1.0f } },
        { "Bass Lock",           "Bass",   { false, -55.0f, true, -18.0f, 4.0f,  16.0f, 130.0f, 2.8f, false, -1.0f } },
        { "Acoustic Leveler",    "Keys",   { false, -56.0f, true, -22.0f, 2.2f,  22.0f, 180.0f, 1.5f, false, -1.0f } },
        { "Parallel Crush",      "Drums",  { false, -60.0f, true, -28.0f, 10.0f, 2.5f,  60.0f,  6.5f, false, -1.0f } },
        { "Transparent Safety",  "Master", { false, -60.0f, true, -10.0f, 1.6f,  35.0f, 200.0f, 0.5f, true, -1.0f } }
    };
    return table;
}

const std::vector<MasterLimiterPreset>& getMasterLimiterPresets()
{
    static const std::vector<MasterLimiterPreset> table {
        { "Streaming -1.0 dBTP",  "Master",    { -1.0f, 2.0f,  80.0f } },
        { "Club / CD -0.3 dBTP",  "Master",    { -0.3f, 1.5f,  45.0f } },
        { "Broadcast -2.0 dBTP",  "Broadcast", { -2.0f, 2.5f, 120.0f } },
        { "Fast Transient Brick", "Drums",     { -0.8f, 1.0f,  30.0f } },
        { "Transparent Polish",   "Mastering", { -1.2f, 3.0f, 150.0f } }
    };
    return table;
}

const std::vector<UtilityTunerPreset>& getUtilityTunerPresets()
{
    static const std::vector<UtilityTunerPreset> table {
        { "Unity Stereo",  "Utility", 0.0f, 1.0f, false, false },
        { "Mono Check",    "Utility", 0.0f, 1.0f, true,  false },
        { "Wide Stereo",   "Imaging", 0.0f, 1.45f,false, false },
        { "Phase Invert",  "Utility", 0.0f, 1.0f, false, true  }
    };
    return table;
}

const std::vector<PresetTable>& getTable()
{
    static const std::vector<PresetTable> table = {
        { StudioReverbPlugin::xmlTypeName,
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

        { TapeDelayPlugin::xmlTypeName,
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

        { StudioModulationPlugin::xmlTypeName,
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

        { StudioFilterPlugin::xmlTypeName,
          {
              { "Vocal HPF 100 Hz", "Vocals",
                { { "mode", 1.0f }, { "slope", 0.0f }, { "cutoffHz", 100.0f }, { "resonance", 8.0f }, { "drive", 0.0f }, { "mix", 100.0f } } },
              { "Warm Roll-Off", "Tone",
                { { "mode", 0.0f }, { "slope", 0.0f }, { "cutoffHz", 5200.0f }, { "resonance", 12.0f }, { "drive", 15.0f }, { "mix", 100.0f } } },
              { "Telephone Band", "Effect",
                { { "mode", 2.0f }, { "slope", 1.0f }, { "cutoffHz", 1350.0f }, { "resonance", 38.0f }, { "drive", 28.0f }, { "mix", 100.0f } } },
              { "Lo-Fi Radio", "Effect",
                { { "mode", 2.0f }, { "slope", 0.0f }, { "cutoffHz", 1100.0f }, { "resonance", 22.0f }, { "drive", 45.0f }, { "mix", 100.0f } } },
              { "Resonant Synth Sweep", "Synth",
                { { "mode", 0.0f }, { "slope", 1.0f }, { "cutoffHz", 1400.0f }, { "resonance", 68.0f }, { "drive", 25.0f }, { "mix", 100.0f } } },
              { "Sub Bass Isolator", "Bass",
                { { "mode", 0.0f }, { "slope", 1.0f }, { "cutoffHz", 180.0f }, { "resonance", 24.0f }, { "drive", 20.0f }, { "mix", 100.0f } } },
              { "Harshness Notch 4 kHz", "Repair",
                { { "mode", 3.0f }, { "slope", 1.0f }, { "cutoffHz", 4000.0f }, { "resonance", 45.0f }, { "drive", 0.0f }, { "mix", 85.0f } } },
              { "Club Low-Pass 650 Hz", "Transition",
                { { "mode", 0.0f }, { "slope", 1.0f }, { "cutoffHz", 650.0f }, { "resonance", 32.0f }, { "drive", 10.0f }, { "mix", 100.0f } } },
          } },

        { StudioDrivePlugin::xmlTypeName,
          {
              { "Warm Tube Grit", "Tube",
                { { "mode", 0.0f }, { "drive", 34.0f }, { "toneHz", 9500.0f }, { "lowCutHz", 50.0f }, { "outputDb", -1.5f }, { "mix", 100.0f } } },
              { "Tape Bus Glue", "Tape",
                { { "mode", 1.0f }, { "drive", 24.0f }, { "toneHz", 12500.0f }, { "lowCutHz", 30.0f }, { "outputDb", 0.0f }, { "mix", 100.0f } } },
              { "Console Channel", "Console",
                { { "mode", 2.0f }, { "drive", 28.0f }, { "toneHz", 15000.0f }, { "lowCutHz", 35.0f }, { "outputDb", 0.5f }, { "mix", 100.0f } } },
              { "Bass Harmonic Growl", "Bass",
                { { "mode", 0.0f }, { "drive", 52.0f }, { "toneHz", 4200.0f }, { "lowCutHz", 90.0f }, { "outputDb", -2.5f }, { "mix", 72.0f } } },
              { "Vocal Edge", "Vocals",
                { { "mode", 1.0f }, { "drive", 30.0f }, { "toneHz", 11000.0f }, { "lowCutHz", 110.0f }, { "outputDb", -1.0f }, { "mix", 45.0f } } },
              { "MPC 12-Bit", "Bitcrush",
                { { "mode", 3.0f }, { "drive", 32.0f }, { "toneHz", 8500.0f }, { "lowCutHz", 45.0f }, { "outputDb", 0.0f }, { "mix", 100.0f } } },
              { "Retro 8-Bit", "Bitcrush",
                { { "mode", 3.0f }, { "drive", 68.0f }, { "toneHz", 5500.0f }, { "lowCutHz", 60.0f }, { "outputDb", -2.0f }, { "mix", 100.0f } } },
              { "Subtle Mix Harmonic", "Master",
                { { "mode", 2.0f }, { "drive", 16.0f }, { "toneHz", 16500.0f }, { "lowCutHz", 25.0f }, { "outputDb", 0.0f }, { "mix", 60.0f } } },
          } },

        { "airwindows_debess",
          {
              { "Gentle Vocal",    "Vocals", { { "intense", 0.25f }, { "sharp", 0.45f }, { "depth", 0.50f }, { "filter", 0.55f }, { "sense", 0.0f } } },
              { "Crisp PodMic",    "Vocals", { { "intense", 0.36f }, { "sharp", 0.55f }, { "depth", 0.52f }, { "filter", 0.60f }, { "sense", 0.0f } } },
              { "Bright Sibilance","Vocals", { { "intense", 0.48f }, { "sharp", 0.65f }, { "depth", 0.60f }, { "filter", 0.68f }, { "sense", 0.0f } } },
              { "Heavy Tame",      "Repair", { { "intense", 0.68f }, { "sharp", 0.72f }, { "depth", 0.75f }, { "filter", 0.50f }, { "sense", 0.0f } } },
          } },

        { te::PitchShiftPlugin::xmlTypeName,
          {
              { "Unity (0 st)",       "Utility", { { "semitones up",  0.0f } } },
              { "Octave Down (-12)",  "Bass",    { { "semitones up", -12.0f } } },
              { "Octave Up (+12)",    "Lead",    { { "semitones up",  12.0f } } },
              { "Fifth Up (+7)",      "Harmony", { { "semitones up",  7.0f } } },
              { "Fourth Down (-5)",   "Harmony", { { "semitones up", -5.0f } } },
              { "Deep Formant (-3)",  "Vocals",  { { "semitones up", -3.0f } } },
          } },

        { StudioMeterPlugin::xmlTypeName,
          {
              { "Streaming -14 LUFS", "Master",    { { "targetLufs", 0.0f } } },
              { "Broadcast -16 LUFS", "Broadcast", { { "targetLufs", 1.0f } } },
              { "Club -9 LUFS",       "Club",      { { "targetLufs", 2.0f } } },
          } },

        { StudioOscillatorPlugin::xmlTypeName,
          {
              { "1 kHz -18 dBFS Cal", "Calibration", { { "waveform", 0.0f }, { "frequencyHz", 1000.0f }, { "levelDb", -18.0f } } },
              { "440 Hz Tuning A",    "Tuning",      { { "waveform", 0.0f }, { "frequencyHz",  440.0f }, { "levelDb", -18.0f } } },
              { "Pink Noise Check",   "Calibration", { { "waveform", 4.0f }, { "frequencyHz", 1000.0f }, { "levelDb", -20.0f } } },
              { "Sub 60 Hz Check",    "Sub",         { { "waveform", 0.0f }, { "frequencyHz",   60.0f }, { "levelDb", -16.0f } } },
          } },

        { KantusArpeggiatorPlugin::xmlTypeName,
          {
              { "Classic 1/8 Up",         "Keys",  { { "mode", 0.0f }, { "rate", 3.0f }, { "octaveRange", 2.0f }, { "gatePct", 75.0f }, { "swingPct", 50.0f }, { "velocityMode", 0.0f }, { "latch", 0.0f } } },
              { "Plucked 1/16 Up-Down",   "Synth", { { "mode", 2.0f }, { "rate", 6.0f }, { "octaveRange", 2.0f }, { "gatePct", 45.0f }, { "swingPct", 50.0f }, { "velocityMode", 0.0f }, { "latch", 0.0f } } },
              { "Swung 1/8T Groove",      "Groove",{ { "mode", 3.0f }, { "rate", 4.0f }, { "octaveRange", 1.0f }, { "gatePct", 65.0f }, { "swingPct", 62.0f }, { "velocityMode", 0.0f }, { "latch", 0.0f } } },
              { "Ambient 3-Octave Shimmer","Pad",  { { "mode", 4.0f }, { "rate", 3.0f }, { "octaveRange", 3.0f }, { "gatePct", 95.0f }, { "swingPct", 50.0f }, { "velocityMode", 0.0f }, { "latch", 1.0f } } },
              { "Chord Repeat 1/16",      "Synth", { { "mode", 5.0f }, { "rate", 6.0f }, { "octaveRange", 1.0f }, { "gatePct", 55.0f }, { "swingPct", 50.0f }, { "velocityMode", 1.0f }, { "fixedVelocity", 100.0f }, { "latch", 0.0f } } },
              { "Rolling Bass 1/16",      "Bass",  { { "mode", 0.0f }, { "rate", 6.0f }, { "octaveRange", 1.0f }, { "gatePct", 72.0f }, { "swingPct", 50.0f }, { "velocityMode", 1.0f }, { "fixedVelocity", 110.0f }, { "latch", 0.0f } } },
          } },

        { KantusChordTriggerPlugin::xmlTypeName,
          {
              { "Off (Bypass)",        "Utility", { { "voicing", 0.0f }, { "smartDiatonic", 0.0f }, { "spread", 0.0f }, { "strumMs", 0.0f } } },
              { "Pop Triads (C Major)","Pop",     { { "voicing", 1.0f }, { "rootKey", 0.0f }, { "smartDiatonic", 1.0f }, { "spread", 0.0f }, { "strumMs", 0.0f } } },
              { "Neo-Soul Rhodes",     "Soul",    { { "voicing", 8.0f }, { "rootKey", 0.0f }, { "smartDiatonic", 1.0f }, { "spread", 1.0f }, { "strumMs", 18.0f } } },
              { "Open Jazz 7ths",      "Jazz",    { { "voicing", 5.0f }, { "rootKey", 0.0f }, { "smartDiatonic", 1.0f }, { "spread", 2.0f }, { "strumMs", 12.0f } } },
              { "Lush 9th Pad",        "Pad",     { { "voicing", 7.0f }, { "rootKey", 0.0f }, { "smartDiatonic", 1.0f }, { "spread", 2.0f }, { "strumMs", 24.0f } } },
              { "Fifths Power",        "Rock",    { { "voicing", 3.0f }, { "rootKey", 0.0f }, { "smartDiatonic", 0.0f }, { "spread", 0.0f }, { "strumMs", 0.0f } } },
          } },

        { KantusMidiTransposerPlugin::xmlTypeName,
          {
              { "Identity (0 st)",      "Utility", { { "semitones",  0.0f }, { "scaleSnap", 0.0f }, { "velMin", 1.0f }, { "velMax", 127.0f } } },
              { "Octave Down (-12)",    "Range",   { { "semitones", -12.0f }, { "scaleSnap", 0.0f }, { "velMin", 1.0f }, { "velMax", 127.0f } } },
              { "Octave Up (+12)",      "Range",   { { "semitones",  12.0f }, { "scaleSnap", 0.0f }, { "velMin", 1.0f }, { "velMax", 127.0f } } },
              { "Snap C Major",         "Scale",   { { "semitones",  0.0f }, { "rootKey", 0.0f }, { "scaleSnap", 1.0f }, { "velMin", 1.0f }, { "velMax", 127.0f } } },
              { "Snap A Minor",         "Scale",   { { "semitones",  0.0f }, { "rootKey", 9.0f }, { "scaleSnap", 2.0f }, { "velMin", 1.0f }, { "velMax", 127.0f } } },
              { "Snap C Minor Pentatonic","Scale", { { "semitones",  0.0f }, { "rootKey", 0.0f }, { "scaleSnap", 4.0f }, { "velMin", 1.0f }, { "velMax", 127.0f } } },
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

std::vector<NamedPresetMeta> BuiltInPluginPresets::listPresetMeta(const juce::String& xmlTypeName)
{
    std::vector<NamedPresetMeta> out;

    if (xmlTypeName == ChannelEqPlugin::xmlTypeName) {
        for (const auto& p : getChannelEqPresets())
            out.push_back({ p.name, p.category });
        return out;
    }
    if (xmlTypeName == ChannelDynamicsPlugin::xmlTypeName) {
        for (const auto& p : getChannelDynamicsPresets())
            out.push_back({ p.name, p.category });
        return out;
    }
    if (xmlTypeName == MasterLimiterPlugin::xmlTypeName) {
        for (const auto& p : getMasterLimiterPresets())
            out.push_back({ p.name, p.category });
        return out;
    }
    if (xmlTypeName == UtilityTunerPlugin::xmlTypeName) {
        for (const auto& p : getUtilityTunerPresets())
            out.push_back({ p.name, p.category });
        return out;
    }

    for (const auto& p : getPresets(xmlTypeName))
        out.push_back({ p.name, p.category });

    return out;
}

bool BuiltInPluginPresets::applyPreset(te::Plugin& plugin, const juce::String& presetName, bool createUndoTransaction)
{
    const auto trimmed = presetName.trim();
    if (trimmed.isEmpty())
        return false;

    if (auto* eq = dynamic_cast<ChannelEqPlugin*>(&plugin)) {
        for (const auto& p : getChannelEqPresets()) {
            if (trimmed.equalsIgnoreCase(p.name)) {
                if (createUndoTransaction)
                    undo::beginTransaction(plugin.edit, "Load Preset " + juce::String(p.name));
                for (int b = 0; b < ChannelEqPlugin::numBands; ++b)
                    eq->setBand(b, p.bands[static_cast<std::size_t>(b)]);
                return true;
            }
        }
        return false;
    }

    if (auto* dyn = dynamic_cast<ChannelDynamicsPlugin*>(&plugin)) {
        for (const auto& p : getChannelDynamicsPresets()) {
            if (trimmed.equalsIgnoreCase(p.name)) {
                if (createUndoTransaction)
                    undo::beginTransaction(plugin.edit, "Load Preset " + juce::String(p.name));
                dyn->setParams(p.params);
                return true;
            }
        }
        return false;
    }

    if (auto* lim = dynamic_cast<MasterLimiterPlugin*>(&plugin)) {
        for (const auto& p : getMasterLimiterPresets()) {
            if (trimmed.equalsIgnoreCase(p.name)) {
                if (createUndoTransaction)
                    undo::beginTransaction(plugin.edit, "Load Preset " + juce::String(p.name));
                lim->setParams(p.params);
                return true;
            }
        }
        return false;
    }

    if (auto* util = dynamic_cast<UtilityTunerPlugin*>(&plugin)) {
        for (const auto& p : getUtilityTunerPresets()) {
            if (trimmed.equalsIgnoreCase(p.name)) {
                if (createUndoTransaction)
                    undo::beginTransaction(plugin.edit, "Load Preset " + juce::String(p.name));
                util->setGainDb(p.gainDb);
                util->setWidth(p.width);
                util->setMonoSum(p.mono);
                util->setPolarityInvert(p.invert);
                return true;
            }
        }
        return false;
    }

    const auto xmlType = plugin.state.getProperty(te::IDs::type).toString();
    for (const auto& p : getPresets(xmlType)) {
        if (trimmed.equalsIgnoreCase(p.name)) {
            if (createUndoTransaction)
                undo::beginTransaction(plugin.edit, "Load Preset " + juce::String(p.name));
            for (const auto& pv : p.values) {
                te::AutomatableParameter::Ptr found = plugin.getAutomatableParameterByID(pv.paramID);
                if (found == nullptr) {
                    for (auto* candidate : plugin.getAutomatableParameters()) {
                        if (candidate != nullptr && candidate->paramID == pv.paramID) {
                            found = candidate;
                            break;
                        }
                    }
                }
                if (found != nullptr) {
                    const auto r = found->valueRange.getRange();
                    found->setParameter(juce::jlimit(r.getStart(), r.getEnd(), pv.value),
                                        juce::sendNotificationSync);
                }
            }
            return true;
        }
    }

    return false;
}

bool BuiltInPluginPresets::channelDynamicsPresetGate(const juce::String& presetName, bool& gateEnabled)
{
    for (const auto& preset : getChannelDynamicsPresets()) {
        if (presetName.equalsIgnoreCase(preset.name)) {
            gateEnabled = preset.params.gateEnabled;
            return true;
        }
    }

    return false;
}

} // namespace kantus
