#include "engine/SmartTempo.h"

namespace kantus {

std::optional<SmartTempo::Analysis> SmartTempo::analyseOnsets(
    const std::vector<double>& onsetSeconds, int beatsPerBar,
    const std::vector<double>* strengths)
{
    juce::ignoreUnused(onsetSeconds, beatsPerBar, strengths);
    return std::nullopt;
}

std::optional<SmartTempo::Analysis> SmartTempo::analyseTransients(
    const std::vector<FlexController::Transient>& transients, int beatsPerBar)
{
    juce::ignoreUnused(transients, beatsPerBar);
    return std::nullopt;
}

std::optional<SmartTempo::Analysis> SmartTempo::analyseClip(te::WaveAudioClip& clip,
                                                            int beatsPerBar)
{
    juce::ignoreUnused(clip, beatsPerBar);
    return std::nullopt;
}

bool SmartTempo::applyProjectTempo(te::Edit& edit, const Analysis& analysis,
                                   juce::String* error)
{
    juce::ignoreUnused(edit, analysis);

    if (error != nullptr)
        *error = "Smart Tempo is not implemented yet.";

    return false;
}

bool SmartTempo::conformClip(te::WaveAudioClip& clip, const Analysis& analysis,
                             juce::String* error)
{
    juce::ignoreUnused(clip, analysis);

    if (error != nullptr)
        *error = "Smart Tempo is not implemented yet.";

    return false;
}

juce::var SmartTempo::toVar(const Analysis& analysis)
{
    juce::ignoreUnused(analysis);
    return {};
}

} // namespace kantus
