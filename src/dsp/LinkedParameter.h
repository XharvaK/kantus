#pragma once

#include <tracktion_engine/tracktion_engine.h>

#include <atomic>
#include <cmath>
#include <functional>
#include <optional>
#include <utility>

namespace kantus {

namespace te = tracktion;

/**
    An automatable parameter for an effect that keeps its settings in atomics of its own.

    The effect's setting stays the one truth. Automation writes the atomic straight from the audio
    thread; a knob, a MIDI controller or Auris goes through the effect's own setter, so Undo and
    the saved song work as they do for the effect's window; and follow() brings the parameter along
    when the effect changes the setting itself.
*/
class LinkedParameter final : public te::AutomatableParameter {
public:
    struct Link {
        /** Reads the effect's setting. Any thread. */
        std::function<float()> read;
        /** Stores a value from automation. Audio thread: no locks, no allocation, no state tree. */
        std::function<void(float)> automate;
        /** The effect's own setter, which also writes the song. Message thread. */
        std::function<void(float)> set;
    };

    LinkedParameter(const juce::String& id, const juce::String& name, te::Plugin& owner,
                    juce::NormalisableRange<float> range, float defaultValueToUse,
                    std::function<juce::String(float)> toText, Link linkToUse)
        : te::AutomatableParameter(id, name, owner, std::move(range)),
          link(std::move(linkToUse)),
          defaultValue(defaultValueToUse)
    {
        valueToStringFunction = std::move(toText);
        stringToValueFunction = [](const juce::String& text) { return text.getFloatValue(); };
        follow();
    }

    ~LinkedParameter() override { notifyListenersOfDeletion(); }

    std::optional<float> getDefaultValue() const override { return defaultValue; }

    /** Takes over the effect's present setting without writing it back. Message thread. */
    void follow()
    {
        if (link.read == nullptr)
            return;

        const float value = link.read();
        if (juce::exactlyEqual(value, getCurrentValue()))
            return;

        const juce::ScopedValueSetter<bool> quiet(following, true);
        setParameter(value, juce::dontSendNotification);
    }

    /** Lets go of the effect. A parameter can outlive it, held by a lane or a mapping. */
    void disconnect() { link = {}; }

private:
    void parameterChanged(float value, bool byAutomation) override
    {
        if (byAutomation) {
            if (link.automate != nullptr)
                link.automate(value);
        } else if (! following && link.set != nullptr) {
            link.set(value);
        }
    }

    Link link;
    float defaultValue = 0.0f;
    bool following = false; // message thread only

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LinkedParameter)
};

/** The usual case: a setting in one atomic. Make it in the effect's constructor, once its settings
    are loaded, and hand it to addAutomatableParameter. */
inline te::AutomatableParameter::Ptr makeLinkedParameter(te::Plugin& plugin, const juce::String& id, const juce::String& name,
                                                         juce::NormalisableRange<float> range, float defaultValue,
                                                         std::function<juce::String(float)> toText,
                                                         std::atomic<float>& setting, std::function<void(float)> set)
{
    return new LinkedParameter(id, name, plugin, std::move(range), defaultValue, std::move(toText),
                               { [&setting] { return setting.load(std::memory_order_relaxed); },
                                 [&setting](float value) { setting.store(value, std::memory_order_relaxed); },
                                 std::move(set) });
}

/** Brings every linked parameter to the effect's present settings. Message thread. */
inline void followLinkedSettings(te::Plugin& plugin)
{
    for (auto* parameter : plugin.getAutomatableParameters())
        if (auto* linked = dynamic_cast<LinkedParameter*>(parameter))
            linked->follow();
}

/** Call it first in the effect's destructor. */
inline void disconnectLinkedParameters(te::Plugin& plugin)
{
    for (auto* parameter : plugin.getAutomatableParameters())
        if (auto* linked = dynamic_cast<LinkedParameter*>(parameter))
            linked->disconnect();
}

/** True for an effect whose settings live in atomics, not in the engine's parameters. */
inline bool hasLinkedParameters(te::Plugin& plugin)
{
    for (auto* parameter : plugin.getAutomatableParameters())
        if (dynamic_cast<LinkedParameter*>(parameter) != nullptr)
            return true;

    return false;
}

namespace parameter_text {

inline juce::String decibels(float value)
{
    return (value > 0.0f ? "+" : "") + juce::String(value, 1) + " dB";
}

inline juce::String hertz(float value)
{
    return value >= 1000.0f ? juce::String(value / 1000.0f, 1) + " kHz" : juce::String(juce::roundToInt(value)) + " Hz";
}

inline juce::String milliseconds(float value)
{
    return juce::String(value, value < 10.0f ? 1 : 0) + " ms";
}

} // namespace parameter_text

/** Equal steps to the ear: each part of the knob multiplies the value. For frequencies and times. */
inline juce::NormalisableRange<float> makeEvenRange(float lowest, float highest)
{
    const float ratio = highest / lowest;
    return { lowest, highest,
             [ratio](float start, float, float position) { return start * std::pow(ratio, position); },
             [ratio](float start, float, float value) { return std::log(juce::jmax(start, value) / start) / std::log(ratio); } };
}

} // namespace kantus
