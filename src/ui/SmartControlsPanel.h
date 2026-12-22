#pragma once

#include "engine/SmartControls.h"
#include "ui/KantusKnob.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <cstdint>
#include <memory>
#include <vector>

namespace kantus {

namespace te = tracktion;

class ProjectController;

/**
    Norma panel with the eight Smart Control macros of one track or summing stack, laid out as on a
    small keyboard: two rows of four.

    The track chooser lists every track of the Edit, and the host moves it along with the selection. A knob gesture shares one undo
    transaction, so a drag across both mapped parameters reverts with a single undo.
    Values refresh from track state on a slow timer, so automation and agent commands
    show up while the pane is open.
*/
class SmartControlsPanel final : public juce::Component,
                                 private juce::Timer {
public:
    SmartControlsPanel(te::Edit& edit,
                       ProjectController& controller,
                       NormaLookAndFeel& lookAndFeel);
    ~SmartControlsPanel() override;

    void setEdit(te::Edit& edit);
    void refresh();
    void selectTrack(const juce::String& trackId);
    juce::String getSelectedTrackId() const;
    SmartControlMacro getSelectedMacro(int index) const;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;
    void timerCallback() override;

    /** Test hooks. */
    int getMacroCountForTest() const noexcept { return static_cast<int>(rows.size()); }
    juce::String getMacroNameForTest(int index) const;
    juce::String getMacroValueTextForTest(int index) const;
    void setMacroValueForTest(int index, float value);
    /** The knob's button, which opens its menu. */
    juce::Button* getMacroButtonForTest(int index) const;
    int getTrackChooserItemCountForTest() const noexcept { return trackChooser.getNumItems(); }
    juce::String getTrackChooserItemTextForTest(int index) const { return trackChooser.getItemText(index); }

    /** Message-thread counters for the timer repaint gate (P4 finding U-14). */
    struct PaintCounters {
        int paints = 0;
        int repaintRequests = 0;

        void reset() noexcept
        {
            paints = 0;
            repaintRequests = 0;
        }
    };
    static PaintCounters& paintCountersForTest() noexcept;

    /** One sentence for the host, such as a mapping that was refused. */
    std::function<void(const juce::String&)> onStatus;

private:
    /** The knob's name. A click opens what else the knob can do. */
    class NameButton final : public juce::Button {
    public:
        explicit NameButton(NormaLookAndFeel& lookAndFeel) : juce::Button({}), laf(lookAndFeel) {}
        void paintButton(juce::Graphics& g, bool highlighted, bool down) override;

    private:
        NormaLookAndFeel& laf;
    };

    struct MacroRow {
        MacroRow(int macroIndex, NormaLookAndFeel& laf) : index(macroIndex), knob(laf), name(laf) {}

        int index = 1;
        KantusKnob knob;
        NameButton name;
        juce::Label value;
        /** What the knob showed last. */
        SmartControlMacro macro;
    };

    void refreshTrackList();
    std::uint64_t computeTrackListSignature() const;
    void updateRow(MacroRow& row, const SmartControlMacro& macro);
    /** Redraws the panel once when something it shows has changed. */
    void noteWhatIsShown();
    te::Track* getSelectedTrack() const;
    void commitKnob(MacroRow& row);
    void openMacroMenu(MacroRow& row, juce::Component* anchor);
    void beginRenameMacro(MacroRow& row);
    void mouseDown(const juce::MouseEvent& event) override;
    void commitRenameMacro(bool apply);

    te::Edit* edit = nullptr;
    ProjectController* projectController = nullptr;
    NormaLookAndFeel& laf;
    juce::ComboBox trackChooser;
    juce::Label tracksLabel;
    juce::ToggleButton keyboardToggle;
    int dividerY = 0;
    /** A very low pane has no room for the line about the keyboard's knobs. */
    bool keyboardLineFits = true;
    std::vector<std::unique_ptr<MacroRow>> rows;
    std::vector<juce::String> trackIds;
    juce::String selectedTrackId;
    std::unique_ptr<juce::TextEditor> renameEditor;
    int renamingMacroIndex = -1;
    bool gestureActive = false;
    bool updating = false;
    /** The refresh state hash that last asked for a panel repaint (P4 finding U-14). */
    std::uint64_t refreshSignature = 0;
    bool hasRefreshSignature = false;
    std::uint64_t trackListSignature = 0;
    bool hasTrackListSignature = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SmartControlsPanel)
};

} // namespace kantus
