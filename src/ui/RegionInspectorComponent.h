#pragma once

#include "engine/AudioSession.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <functional>
#include <memory>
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
    ~RegionInspectorComponent() override;

    /** Something to tell the user. */
    std::function<void(const juce::String& message)> onNotice;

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
    /** Hit zone of the Loop toggle in component coordinates (at least 24 px each way). */
    juce::Rectangle<int> getLoopToggleHitBoundsForTest() const;
    /** Width and height of the value box of a row: 0 gain, 1 transpose, 2 fade in, 3 fade out. */
    juce::Rectangle<int> getValueBoxSizeForTest(int index) const;
    /** The widest transpose value text, which must fit the transpose value box. */
    juce::String getTransposeValueTextForTest() const;

    // MIDI card hooks
    bool isMidiCardForTest() const noexcept;
    /** The displayed value text of a MIDI row: 0 Quantize, 1 Q-Strength, 2 Transpose,
        3 Velocity, 4 Delay. */
    juce::String getMidiRowTextForTest(int row);
    /** Which MIDI rows show the mixed-value star: 0 Quantize, 1 Q-Strength, 2 Transpose,
        3 Velocity, 4 Delay. */
    bool isMidiRowMixedForTest(int row) const;
    void setTransposeSemitonesForTest(int value);

private:
    class HitPad;

    void applyThemeColours();
    std::vector<te::Clip*> resolveClips() const;
    void applyGain(bool startTransaction);
    void applyFades(bool startTransaction);
    void applyTranspose();
    void applyMidiParams(int row, bool startTransaction);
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
    std::unique_ptr<HitPad> loopHitPad;
    juce::Label timingLabel;
    juce::Label emptyLabel;

    // MIDI region rows
    juce::Label quantizeLabel;
    juce::Label strengthLabel;
    juce::Label velocityLabel;
    juce::Label delayLabel;
    juce::Label loopRowLabel;
    juce::ComboBox quantizeBox;
    juce::Slider strengthSlider;
    juce::Slider velocitySlider;
    juce::Slider delaySlider;
    bool midiCard = false;
    bool midiMixed[5] = { false, false, false, false, false };
    int quantizeMixedId = 100;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RegionInspectorComponent)
};

} // namespace kantus
