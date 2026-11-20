#pragma once

#include "engine/PlayerController.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace kantus {

/** Compact Drummer region editor: style, feel, fills and a one-bar pattern preview. */
class DrummerEditorView final : public juce::Component {
public:
    DrummerEditorView(te::MidiClip& clip, NormaLookAndFeel& laf,
                      std::function<void()> onChanged = {});

    void paint(juce::Graphics& g) override;
    void resized() override;

    void refreshFromClip();

    int getControlCount() const noexcept;
    void setSeedForTest(juce::uint32 seed);

private:
    struct ControlRow;

    void push(const juce::String& name, const juce::var& value);
    void paintPreview(juce::Graphics& g, juce::Rectangle<int> area);

    te::MidiClip& clip;
    NormaLookAndFeel& laf;
    std::function<void()> onChanged;

    juce::Label title;
    juce::Label styleLabel;
    juce::ComboBox styleBox;
    std::vector<std::unique_ptr<ControlRow>> rows;
    juce::TextButton newSeed { "New Seed" };
    juce::TextButton convert { "Convert to MIDI" };
    juce::Label hint;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DrummerEditorView)
};

} // namespace kantus
