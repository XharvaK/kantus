#pragma once

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>

#include <memory>
#include <functional>

namespace kantus {

namespace te = tracktion;

class ProjectController;

/** One right pane at a time, with its width stored in the project. */
class RightPaneHost final : public juce::Component {
public:
    enum class Pane { none, lists, notes, files };

    struct State {
        Pane active = Pane::none;
        int width = 280;

        static constexpr int kMinWidth = 200;
        static constexpr int kMaxWidth = 560;
        static constexpr int kDefaultWidth = 280;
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
    void openPane(Pane pane);
    void closePane();
    void showListTab(int tabIndex);
    /** Shows the selected clip's events in the Event tab (screenshot demos). */
    void showListEventsForClip(te::EditItemID clipId);
    Pane getActivePane() const noexcept { return state.active; }
    int getPaneWidth() const noexcept { return state.width; }

    /** Clips selected in Arrange, used by the Event tab's display level. */
    std::function<juce::Array<te::Clip*>()> getSelectedClips;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

    std::function<void(Pane, int)> onStateChanged;

private:
    te::Edit* edit = nullptr;
    ProjectController* projectController = nullptr;
    NormaLookAndFeel& laf;
    State state;

    class ListEditors;
    std::unique_ptr<ListEditors> listEditors;
    juce::TextButton closeButton { "Close" };
    bool resizingWidth = false;

    void syncFromProject();
    void persist();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RightPaneHost)
};

} // namespace kantus
