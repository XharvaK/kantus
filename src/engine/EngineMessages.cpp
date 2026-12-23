#include "engine/EngineMessages.h"

#include <utility>

namespace kantus {

EngineMessages::EngineMessages(Sink whereTo) : sink(std::make_shared<Sink>(std::move(whereTo))) {}

juce::String EngineMessages::inPlainWords(const juce::String& message)
{
    static const std::pair<const char*, const char*> known[] = {
        { "disk space is getting dangerously low", "The disk is almost full, so Kantus stopped the recording. Free some space, then record again." },
        { "Couldn't add the new recording", "The recording could not be put into the song." },
        { "Recording is only possible", "No track is ready to record. Press R on a track, then press Record." },
        { "To record in loop mode", "The cycle is too short to record in. Make it longer, or turn Cycle off." },
        { "Can't play in loop mode", "The cycle is too short to play. Make it longer, or turn Cycle off." },
        { "Can't change tracks whilst recording", "Stop recording first." },
        { "Can't add any more clips", "This track is full. Put the rest on another track." },
        { "add this kind of plugin", "This plugin can't go there." },
        { "Couldn't render, as the selected region was empty", "There is nothing to export there." },
        { "problem creating the MIDI comp", "The takes could not be joined." },
    };
    for (const auto& [part, plain] : known)
        if (message.containsIgnoreCase(part))
            return plain;
    return message.trim();
}

void EngineMessages::showInfoMessage(const juce::String& message) { pass(message); }
void EngineMessages::showWarningMessage(const juce::String& message) { pass(message); }

void EngineMessages::showWarningAlert(const juce::String& title, const juce::String& message)
{
    pass(message.trim().isNotEmpty() ? message : title);
}

void EngineMessages::pass(const juce::String& message)
{
    const auto plain = inPlainWords(message);
    if (plain.isEmpty())
        return;

    if (juce::MessageManager::existsAndIsCurrentThread()) {
        if (*sink)
            (*sink)(plain);
        return;
    }

    // The engine, and what listens to it, may be gone by the time the message arrives.
    juce::MessageManager::callAsync([weak = std::weak_ptr<Sink>(sink), plain] {
        if (const auto still = weak.lock(); still != nullptr && *still)
            (*still)(plain);
    });
}

} // namespace kantus
