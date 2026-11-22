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
