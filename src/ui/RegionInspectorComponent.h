#pragma once

#include "engine/AudioSession.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>
#include <vector>

namespace kantus {

class NormaLookAndFeel;

/**
    Logic style Region inspector: the parameters of the selected region or
    regions, shown above the channel strips in the Inspector pane.

    Audio regions show name, gain, transpose, fades and looping. MIDI regions
    show name, position and looping. Every edit applies to the whole selection
    as one undo step and then calls the change callback so the session, the
    arrange view and the window title follow.
*/
class RegionInspectorComponent final : public juce::Component {
public:
    RegionInspectorComponent(AudioSession& session,
                             NormaLookAndFeel& lookAndFeel,
                             std::function<void()> onChangedCallback);
    ~RegionInspectorComponent() override = default;

    /** Points the card at the current arrange selection. */
    void setClips(const juce::Array<te::Clip*>& clips);
    void clearClips();

    bool hasClips() const noexcept { return !clipIds.empty(); }
    int getClipCount() const noexcept { return static_cast<int>(clipIds.size()); }

    /** Re-reads values after an external edit or undo. Skipped while a control is held. */
    void refreshValues();

    bool isEditing() const noexcept;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    /** Height the card needs at the current look and feel scale. */
    int preferredHeight() const;

    /** Visible row captions (Gain, Transpose, Fade In, Fade Out), for self-tests of the wording. */
    juce::StringArray getRowCaptionsForTest() const;
    juce::String getTransposeCaptionTooltipForTest() { return transposeLabel.getTooltip(); }

private:
    void applyThemeColours();
    std::vector<te::Clip*> resolveClips() const;
    void applyGain(bool startTransaction);
    void applyFades(bool startTransaction);
    void applyTranspose();
    void applyLoop();
    void applyRename();
    void beginGesture(const juce::String& label);
    void finishEdit();

    AudioSession& session;
    NormaLookAndFeel& laf;
    std::function<void()> onChanged;

    te::Edit* edit = nullptr;
    std::vector<te::EditItemID> clipIds;
    bool updating = false;
    bool gestureActive = false;

    juce::Label headerLabel;
    juce::Label typeLabel;
    juce::Label nameLabel;
    juce::Label gainLabel;
    juce::Label transposeLabel;
    juce::Label fadeInLabel;
    juce::Label fadeOutLabel;
    juce::Slider gainSlider;
    juce::Slider transposeSlider;
    juce::Slider fadeInSlider;
    juce::Slider fadeOutSlider;
    juce::TextButton loopButton;
    juce::Label timingLabel;
    juce::Label emptyLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RegionInspectorComponent)
};

} // namespace kantus
