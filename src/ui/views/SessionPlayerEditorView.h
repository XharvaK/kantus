#pragma once

#include "engine/AudioSession.h"
#include "engine/PlayerController.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <vector>

namespace kantus {

/**
    Editor for any Session Player region (Drummer, Bass or Keys). Every control reads the
    recipe through PlayerController and writes back with PlayerController::setParams, so each
    change is one undo step and regenerates the region and the players that follow it.
*/
class SessionPlayerEditorView final : public juce::Component {
public:
    SessionPlayerEditorView(AudioSession& session, te::MidiClip& clip, NormaLookAndFeel& laf,
                            std::function<void()> onChanged = {});
    ~SessionPlayerEditorView() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

    /** Every control shows the recipe's current value. */
    void refreshFromClip();

    /** True while the region still exists in the session's current Edit. */
    bool hasClip() const;

    //==============================================================================
    // Test hooks.
    juce::String getPlayerType() const;
    int getStyleCount() const;
    int getControlCount() const;
    int getDrummerChoiceCount() const;
    bool isEditable() const;
    bool setStyleForTest(const juce::String& styleId);
    void setXYForTest(double complexity, double intensity);
    bool setControlForTest(const juce::String& key, const juce::var& v);
    void newSeedForTest();
    void convertForTest();
    bool xyAxisLabelsClearForTest() const;
    int xyAxisLabelCountForTest() const;
    void setPadSideForTest(int side);

private:
    enum class Kind { slider, integer, toggle, combo };

    class PadComponent;
    class PreviewComponent;
    struct Control;
    struct StyleInfo;

    Control& addControl(Kind kind, const juce::String& key, const juce::String& label,
                        double minimum, double maximum, bool bottom);
    Control* findControl(const juce::String& key) const;

    void addChoice(Control& control, const juce::String& label, const juce::var& value);
    void selectChoice(Control& control, const juce::var& value);
    void rebuildFollowItems(Control& control, const juce::var& current);

    void applyParams(const juce::var& params);
    void pushControl(const Control& control, const juce::var& value);
    void pushStyle(const juce::String& styleId);
    void pushXY(double complexity, double intensity);
    void pushSeed();
    void convertNow();
    void setControlsEnabled(bool enabled);
    void applyThemeColours();

    /** The region in the session's current Edit, or nullptr once it is deleted or the Edit is replaced. */
    te::MidiClip* resolveClip() const;

    AudioSession& session;
    te::EditItemID clipId;
    NormaLookAndFeel& laf;
    std::function<void()> onChanged;
    juce::String playerType;
    juce::String playerDisplayName;
    bool editable = true;

    std::vector<StyleInfo> styles;
    std::vector<int> drummerValues;   // drummer box item n holds drummerValues[n - 1]

    juce::Label title;
    juce::Label styleLabel;
    juce::ComboBox styleBox;
    juce::Label description;
    juce::Label drummerLabel;
    juce::ComboBox drummerBox;
    std::unique_ptr<PadComponent> pad;
    std::unique_ptr<PreviewComponent> preview;
    std::vector<std::unique_ptr<Control>> controls;
    juce::TextButton newSeed { "New Seed" };
    juce::TextButton convert { "Convert to MIDI" };
    juce::Label hint;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SessionPlayerEditorView)
};

} // namespace kantus
