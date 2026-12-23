#pragma once

#include <tracktion_engine/tracktion_engine.h>

#include <functional>
#include <memory>

namespace kantus {

namespace te = tracktion;

/**
    What the sound engine has to tell the user. On its own it draws a speech bubble at the mouse,
    in its own words, for two seconds. Here it goes to Kantus's notice line in plain words.
*/
class EngineMessages final : public te::UIBehaviour {
public:
    using Sink = std::function<void(const juce::String&)>;

    explicit EngineMessages(Sink whereTo);

    /** The same thing said without the engine's words. A message it doesn't know stays as it is. */
    static juce::String inPlainWords(const juce::String& message);

    void showInfoMessage(const juce::String& message) override;
    void showWarningMessage(const juce::String& message) override;
    void showWarningAlert(const juce::String& title, const juce::String& message) override;

private:
    void pass(const juce::String& message);

    std::shared_ptr<Sink> sink;
};

} // namespace kantus
