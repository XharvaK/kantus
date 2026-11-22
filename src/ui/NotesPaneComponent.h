#pragma once

#include "engine/CommentStore.h"

#include "ui/NormaLookAndFeel.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace kantus {

namespace te = tracktion;

/**
    The Notes tab of the right pane: anchored comments, their replies and
    resolve state.

    The component reads comments.jsonl on every refresh, so a comment added by
    a command or another window appears here without a shared cache. Selecting a
    row calls onJump with the comment, which the host turns into a playhead move
    and an arrange selection.
*/
class NotesPaneComponent final : public juce::Component,
                                 private juce::ListBoxModel,
                                 private juce::KeyListener {
public:
    enum class Filter { open, resolved, all };

    NotesPaneComponent(te::Edit& edit, NormaLookAndFeel& lookAndFeel);
    ~NotesPaneComponent() override;

    void setEdit(te::Edit& newEdit);
    /** Empty means the project bundle or the single edit sibling file. */
    void setCommentsFile(const juce::File& file);
    juce::File getCommentsFile() const;

    void refresh();
    void setFilter(Filter newFilter);
    Filter getFilter() const noexcept { return filter; }

    int getVisibleCommentCount() const noexcept { return static_cast<int>(visible.size()); }
    juce::String getCommentIdAt(int row) const;
    const std::vector<CommentStore::Comment>& getVisibleComments() const noexcept { return visible; }
    int getSelectedRow() const noexcept;

    bool selectCommentById(const juce::String& id);
    bool selectRowForTest(int row);
    bool addComment(const juce::String& body);
    bool replySelected(const juce::String& body);
    /** Replies to the selected note with the composer text, then clears the composer. */
    bool replyFromComposer();
    juce::String getComposerText() const { return composer.getText(); }
    void setComposerTextForTest(const juce::String& text) { composer.setText(text, true); }
    /** Hit zone of an action button in component coordinates: 0 reply, 1 resolve, 2 delete. */
    juce::Rectangle<int> getActionHitBoundsForTest(int index) const;
    bool resolveSelected();
    bool reopenSelected();
    /** Asks the user to confirm, then removes the selected note only when they confirm (no undo for notes).
        Returns false when no note is selected. */
    bool deleteSelected();

    /** Shows the confirmation for deleteSelected. The default is an async AlertWindow that calls
        onConfirm only when the user chooses confirmText. Tests replace it so no window opens. */
    std::function<void(const juce::String& title,
                       const juce::String& message,
                       const juce::String& confirmText,
                       std::function<void()> onConfirm)> confirmAction;

    /** Captures the anchor now and focuses the composer, so Shift+C is one gesture. */
    void focusComposerForNewComment();
    void setAnchorProvider(std::function<CommentStore::Anchor()> provider);

    std::function<void(const CommentStore::Comment&)> onJump;
    std::function<void()> onChanged;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void lookAndFeelChanged() override;

private:
    void applyThemeColours();
    int getNumRows() override;
    void paintListBoxItem(int rowNumber,
                          juce::Graphics& g,
                          int width,
                          int height,
                          bool rowIsSelected) override;
    void selectedRowsChanged(int lastRowSelected) override;
    void returnKeyPressed(int lastRowSelected) override;
    bool keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent) override;

    juce::String filterName() const;
    int indexOfComment(const juce::String& id) const;
    const CommentStore::Comment* selectedComment() const;
    CommentStore::Anchor anchorForNewComment() const;
    void jumpToRow(int row);
    bool removeComment(const juce::String& id);
    void updateButtonStates();
    void submitComposer();
    void styleButton(juce::TextButton& button, bool primary);

    te::Edit* edit = nullptr;
    NormaLookAndFeel& laf;

    juce::File commentsFile;
    Filter filter = Filter::open;
    std::vector<CommentStore::Comment> visible;
    std::function<CommentStore::Anchor()> anchorProvider;
    std::optional<CommentStore::Anchor> pendingAnchor;
    bool suppressJump = false;

    juce::Label titleLabel;
    juce::Label countLabel;
    juce::TextButton openButton { "Open" };
    juce::TextButton resolvedButton { "Resolved" };
    juce::TextButton allButton { "All" };
    juce::ListBox listBox { "Comments", this };
    juce::TextButton replyButton { "Reply" };
    juce::TextButton resolveButton { "Resolve" };
    juce::TextButton deleteButton { "Delete" };
    juce::TextEditor composer;
    juce::TextButton addButton { "Add" };
    /** Transparent 24 px hit zones over the 20 px action buttons: reply, resolve, delete. */
    std::array<std::unique_ptr<juce::Component>, 3> actionHitZones;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NotesPaneComponent)
};

} // namespace kantus
