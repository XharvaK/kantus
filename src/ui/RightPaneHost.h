#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <memory>
#include <functional>

namespace kantus {

namespace te = tracktion;

class ProjectController;
class NotesPaneComponent;
class SmartControlsPanel;

/** One right pane at a time, with its width stored in the project. */
class RightPaneHost final : public juce::Component {
public:
    enum class Pane { none, lists, notes, files, composer, smartControls };

    struct State {
        Pane active = Pane::none;
        int width = 340;

        static constexpr int kMinWidth = 200;
        static constexpr int kMaxWidth = 600;
        static constexpr int kDefaultWidth = 340;
        /** The composer pane is wider by default and never narrower than its input card. */
        static constexpr int kComposerDefaultWidth = 380;
        static constexpr int kComposerMinWidth = 300;

        static constexpr int minWidthFor(Pane pane) noexcept
        {
            return pane == Pane::composer ? kComposerMinWidth : kMinWidth;
        }
    };

    /** Pure project-backed state, used by the UI and by headless tests. */
    struct StateStore {
        static State read(te::Edit& edit);
        static void write(te::Edit& edit, const State& state);
        static State open(te::Edit& edit, Pane pane, int width);
        static State close(te::Edit& edit);
        static State setWidth(te::Edit& edit, int width);
        static juce::var toJson(const te::Edit& edit);
    };

    RightPaneHost(te::Edit& edit,
                  ProjectController& controller,
                  NormaLookAndFeel& laf);
    ~RightPaneHost() override;

    void setEdit(te::Edit& edit);
    /** Shows or hides the review-comment UI. The Notes pane opens again only when shown. */
    void setReviewCommentsShown(bool shown);
    /** Supplies the host session's monotonic document revision to the list refresh guard. */
    void setDocumentRevisionProvider(std::function<std::uint64_t()> provider);
    void openPane(Pane pane);
    void closePane();
    void setPaneWidth(int width);
    void showListTab(int tabIndex);
    /** Shows the selected clip's events in the Event tab (screenshot demos). */
    void showListEventsForClip(te::EditItemID clipId);
    /** Shows the Event tab at the regions level (screenshot demos). */
    void showListRegions();
    /** Opens the Notes pane and selects one comment by id. */
    void showComment(const juce::String& commentId);
    Pane getActivePane() const noexcept { return effectivePane(); }
    int getPaneWidth() const noexcept { return state.width; }
    NotesPaneComponent* getNotesPane() const noexcept;
    SmartControlsPanel* getSmartControlsPanel() const noexcept;

    /** The host owns the composer component; the pane only shows and sizes it. */
    void setComposerComponent(juce::Component* component);

    /** Clips selected in Arrange, used by the Event tab's display level. */
    std::function<juce::Array<te::Clip*>()> getSelectedClips;
    /** The region in the Piano Roll: the event list shows it when no other is selected. */
    std::function<te::MidiClip*()> getShownNotes;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

    std::function<void(Pane, int)> onStateChanged;
    /** Called when a comment is selected: reveal its beat and clip in Arrange. */
    std::function<void(double startBeat, const juce::String& clipId)> onJumpToComment;
    /** Called after a note is added, replied to, resolved or deleted. */
    std::function<void()> onCommentsChanged;
    /** Called with one sentence when a list edit is refused, such as moving the first tempo. */
    std::function<void(const juce::String&)> onNotice;

    /** Test hooks for the List Editors in-cell editor and column sort. */
    bool beginCellEditForTest(int rowNumber, int columnId);
    void setCellEditorTextForTest(const juce::String& text);
    bool commitCellEditForTest();
    void cancelCellEditForTest();
    bool isCellEditorShowingForTest() const;
    juce::String getCellEditorTooltipForTest() const;
    void clickHeaderForTest(int columnId);
    juce::String getRowTextForTest(int rowNumber, int columnId) const;
    /** Hit zone of the list splitter (the pane's left edge), in component coordinates. */
    juce::Rectangle<int> getSplitterHitBoundsForTest() const;
    bool isSplitterKeyboardStopForTest() const;
    /** Presses Up (true) or Down (false) on the splitter's keyboard stop. Returns true when it took the key. */
    bool pressSplitterKeyForTest(bool upKey);
    /** True when the List Editors Add and Delete buttons take keyboard focus. */
    bool buttonsWantKeyboardFocusForTest() const;
    /** Runs one List Editors timer pass without needing the pane to be showing; returns the
        rows it rebuilt or repainted (plan 22 item E-10). */
    int runListEditorTimerForTest();
    int getListEditorRowCountForTest() const;
    /** P4: how many times the List Editors rebuilt their row vector (a cheap guard skips it). */
    int getListBuildRowsCountForTest() const;

private:
    te::Edit* edit = nullptr;
    ProjectController* projectController = nullptr;
    NormaLookAndFeel& laf;
    State state;
    bool reviewCommentsShown = true;

    Pane effectivePane() const noexcept
    {
        return (! reviewCommentsShown && state.active == Pane::notes) ? Pane::none : state.active;
    }

    class ListEditors;
    std::unique_ptr<ListEditors> listEditors;
    std::unique_ptr<NotesPaneComponent> notesPane;
    std::unique_ptr<SmartControlsPanel> smartControlsPanel;
    juce::Component* composerContent = nullptr; // owned by MainComponent
    juce::TextButton closeButton { "Close" };
    juce::Rectangle<int> headerTitleBounds;
    int headerDividerY = 0;
    bool resizingWidth = false;

    class SplitterStop;
    std::unique_ptr<SplitterStop> splitter;
    std::function<std::uint64_t()> documentRevisionProvider;

    std::uint64_t documentRevision() const
    {
        return documentRevisionProvider ? documentRevisionProvider() : 0;
    }

    void syncFromProject();
    void persist();
    void updatePaneVisibility();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RightPaneHost)
};

} // namespace kantus
