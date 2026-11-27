#include "engine/SmartControls.h"

namespace kantus {

namespace {
const juce::Identifier kSmartControlsState { "SMARTCONTROLS" };
}

const juce::Identifier& SmartControls::stateType()
{
    return kSmartControlsState;
}

std::vector<SmartControlMacro> SmartControls::readMacros(te::Track&)
{
    return {};
}

SmartControlMacro SmartControls::readMacro(te::Track&, int index)
{
    SmartControlMacro macro;
    macro.index = index;
    return macro;
}

juce::var SmartControls::tracksToJson(te::Edit&)
{
    return {};
}

juce::var SmartControls::toJson(te::Track&)
{
    return {};
}

bool SmartControls::setMacroName(te::Edit&, te::Track&, int, const juce::String&)
{
    return false;
}

bool SmartControls::mapParameter(te::Edit&, te::Track&, int, const SmartControlMapping&)
{
    return false;
}

bool SmartControls::unmapParameter(te::Edit&, te::Track&, int, const juce::String&)
{
    return false;
}

bool SmartControls::clearMacro(te::Edit&, te::Track&, int)
{
    return false;
}

void SmartControls::beginGesture(te::Edit&, te::Track&, int)
{
}

bool SmartControls::setMacroValue(te::Edit&, te::Track&, int, float)
{
    return false;
}

void SmartControls::endGesture(te::Edit&)
{
}

bool SmartControls::applyMacroOnce(te::Edit&, te::Track&, int, float, const juce::String&)
{
    return false;
}

float SmartControls::applyCurve(float normalisedValue, float) noexcept
{
    return juce::jlimit(0.0f, 1.0f, normalisedValue);
}

te::AutomatableParameter* SmartControls::findParameter(te::Edit&, const juce::String&,
                                                       const juce::String&)
{
    return nullptr;
}

te::Track* SmartControls::findTrackById(te::Edit&, const juce::String&)
{
    return nullptr;
}

bool SmartControls::ensureNativeMacros(te::AudioTrack&)
{
    return false;
}

bool SmartControls::syncNativeMacro(te::AudioTrack&, int, float)
{
    return false;
}

int SmartControls::followNativeMacros(te::Edit&, te::Track&)
{
    return 0;
}

juce::var SmartControls::toPatchVar(te::Track&)
{
    return {};
}

bool SmartControls::applyPatchVar(te::Edit&, te::Track&, const juce::var&, bool)
{
    return false;
}

} // namespace kantus
