#include "ui/NotesPaneComponent.h"

#include "engine/LoopbackServer.h"
#include "engine/TempoGrid.h"
#include "ui/ListEditorModel.h"
#include "ui/tokens/norma_core.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace kantus {

namespace {

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

juce::uint32 statusColour(const norma::kantus::ThemeColors& theme, const CommentStore::Comment& comment)
{
    if (comment.status == "resolved")
        return theme.status_done;

    if (comment.anchorState == "lost")
        return theme.status_failed;

    return theme.status_working;
}

/** Default confirmation: an async dialog. onConfirm runs only when the user chooses the confirm button. */
void showConfirmation(const juce::String& title,
                      const juce::String& message,
                      const juce::String& confirmText,
                      std::function<void()> onConfirm)
{
    const auto options = juce::MessageBoxOptions()
        .withIconType(juce::MessageBoxIconType::QuestionIcon)
        .withTitle(title)
        .withMessage(message)
        .withButton(confirmText, 1)
        .withButton("Cancel", 0);

    juce::AlertWindow::showAsync(options, [onConfirm = std::move(onConfirm)](int result) {
        if (result == 1 && onConfirm)
            onConfirm();
    });
}

// A transparent hit zone over a button drawn smaller than the 24 px minimum target.
// Releasing over the zone clicks the button.
class ActionHitZone final : public juce::Component,
                            public juce::SettableTooltipClient {
public:
    explicit ActionHitZone(juce::Button& buttonToClick)
        : target(buttonToClick)
    {
        setTooltip(target.getTooltip());
    }

    void mouseUp(const juce::MouseEvent& event) override
    {
        if (target.isEnabled() && getLocalBounds().contains(event.getPosition()))
            target.triggerClick();
    }

private:
    juce::Button& target;
};

} // namespace

NotesPaneComponent::NotesPaneComponent(te::Edit& editToUse, NormaLookAndFeel& lookAndFeel)
    : edit(&editToUse),
      laf(lookAndFeel)
{
    titleLabel.setText("Comments", juce::dontSendNotification);
    titleLabel.setFont(laf.makeFont(norma::core::text::label));
    addAndMakeVisible(titleLabel);

    countLabel.setFont(laf.makeFont(norma::core::text::label));
    countLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(countLabel);

    auto setupFilter = [this](juce::TextButton& button, Filter target) {
        button.setClickingTogglesState(true);
        button.setRadioGroupId(7310);
        button.setConnectedEdges(juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
        button.onClick = [this, target] { setFilter(target); };
        addAndMakeVisible(button);
    };

    setupFilter(openButton, Filter::open);
    setupFilter(resolvedButton, Filter::resolved);
    setupFilter(allButton, Filter::all);
    openButton.setToggleState(true, juce::dontSendNotification);

    listBox.setRowHeight(px(norma::core::space::s48 * 1.5f));
    listBox.setColour(juce::ListBox::backgroundColourId, juce::Colour());
    listBox.setColour(juce::ListBox::outlineColourId, juce::Colour());
    listBox.setOutlineThickness(0);
    addAndMakeVisible(listBox);

    replyButton.setTooltip("Answer the selected comment with the text below");
    resolveButton.setTooltip("Mark the selected comment as done, or open it again");
    deleteButton.setTooltip("Delete the selected comment");
    replyButton.onClick = [this] { replyFromComposer(); };
    resolveButton.onClick = [this] {
        const auto* comment = selectedComment();

        if (comment == nullptr)
            return;

        if (comment->status == "resolved")
            reopenSelected();
        else
            resolveSelected();
    };
    deleteButton.onClick = [this] { deleteSelected(); };

    // The action zones go behind the buttons, so the buttons keep their clicks in their drawn area.
    actionHitZones[0] = std::make_unique<ActionHitZone>(replyButton);
    actionHitZones[1] = std::make_unique<ActionHitZone>(resolveButton);
    actionHitZones[2] = std::make_unique<ActionHitZone>(deleteButton);
    for (auto& zone : actionHitZones)
        addAndMakeVisible(*zone);

    addAndMakeVisible(replyButton);
    addAndMakeVisible(resolveButton);
    addAndMakeVisible(deleteButton);

    composer.setMultiLine(true, true);
    composer.setReturnKeyStartsNewLine(true);
    composer.setFont(laf.makeFont(norma::core::text::body));
    composer.onTextChange = [this] { updateButtonStates(); };
    addAndMakeVisible(composer);

    composer.addKeyListener(this);

    addButton.setEnabled(false);
    addButton.setTooltip("Add a comment with the text in the box.");
    addButton.onClick = [this] { submitComposer(); };
    addAndMakeVisible(addButton);

    confirmAction = showConfirmation;

    applyThemeColours();
    updateButtonStates();
    refresh();
}

NotesPaneComponent::~NotesPaneComponent()
{
    composer.removeKeyListener(this);
}

void NotesPaneComponent::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void NotesPaneComponent::applyThemeColours()
{
    const auto& theme = laf.theme();

    titleLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_tertiary));
    countLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_tertiary));

    for (auto* button : { &openButton, &resolvedButton, &allButton }) {
        button->setColour(juce::TextButton::buttonColourId,
                          NormaLookAndFeel::colour(theme.surface_raised));
        button->setColour(juce::TextButton::buttonOnColourId,
                          NormaLookAndFeel::colour(theme.accent_fill));
        button->setColour(juce::TextButton::textColourOffId,
                          NormaLookAndFeel::colour(theme.text_secondary));
        button->setColour(juce::TextButton::textColourOnId,
                          NormaLookAndFeel::colour(theme.accent_onFill));
    }

    styleButton(replyButton, false);
    styleButton(resolveButton, false);
    styleButton(deleteButton, false);
    styleButton(addButton, true);

    composer.setColour(juce::TextEditor::backgroundColourId,
                       NormaLookAndFeel::colour(theme.surface_sunken));
    composer.setColour(juce::TextEditor::textColourId,
                       NormaLookAndFeel::colour(theme.text_primary));
    composer.setColour(juce::TextEditor::outlineColourId,
                       NormaLookAndFeel::colour(theme.line_edge));
    composer.setColour(juce::TextEditor::focusedOutlineColourId,
                       NormaLookAndFeel::colour(theme.line_ring));
    composer.setColour(juce::TextEditor::highlightColourId,
                       NormaLookAndFeel::colour(theme.accent_fill));
    composer.setTextToShowWhenEmpty("Add a comment", NormaLookAndFeel::colour(theme.text_tertiary));
}

void NotesPaneComponent::setEdit(te::Edit& newEdit)
{
    edit = &newEdit;
    pendingAnchor.reset();
    refresh();
}

void NotesPaneComponent::setCommentsFile(const juce::File& file)
{
    commentsFile = file;
    refresh();
}

juce::File NotesPaneComponent::getCommentsFile() const
{
    if (commentsFile != juce::File{})
        return commentsFile;

    if (edit == nullptr)
        return {};

    return CommentStore::pathForEdit(*edit);
}

void NotesPaneComponent::refresh()
{
    const auto previousId = getCommentIdAt(listBox.getSelectedRow());

    visible.clear();

    if (edit != nullptr)
    {
        CommentStore store(*edit, getCommentsFile());
        visible = store.list(filterName());
    }

    suppressJump = true;
    listBox.updateContent();

    const int row = previousId.isNotEmpty() ? indexOfComment(previousId) : -1;
    listBox.selectRow(row);
    suppressJump = false;

    countLabel.setText(juce::String(getVisibleCommentCount()), juce::dontSendNotification);
    updateButtonStates();
    repaint();
}

void NotesPaneComponent::setFilter(Filter newFilter)
{
    filter = newFilter;

    openButton.setToggleState(filter == Filter::open, juce::dontSendNotification);
    resolvedButton.setToggleState(filter == Filter::resolved, juce::dontSendNotification);
    allButton.setToggleState(filter == Filter::all, juce::dontSendNotification);

    refresh();
}

juce::String NotesPaneComponent::filterName() const
{
    switch (filter)
    {
        case Filter::open: return "open";
        case Filter::resolved: return "resolved";
        case Filter::all: break;
    }

    return "all";
}

juce::String NotesPaneComponent::getCommentIdAt(int row) const
{
    if (row < 0 || row >= static_cast<int>(visible.size()))
        return {};

    return visible[static_cast<std::size_t>(row)].id;
}

int NotesPaneComponent::getSelectedRow() const noexcept
{
    return listBox.getSelectedRow();
}

int NotesPaneComponent::indexOfComment(const juce::String& id) const
{
    for (std::size_t i = 0; i < visible.size(); ++i)
        if (visible[i].id == id)
            return static_cast<int>(i);

    return -1;
}

bool NotesPaneComponent::selectCommentById(const juce::String& id)
{
    int row = indexOfComment(id);

    if (row < 0 && filter != Filter::all)
    {
        filter = Filter::all;
        openButton.setToggleState(false, juce::dontSendNotification);
        resolvedButton.setToggleState(false, juce::dontSendNotification);
        allButton.setToggleState(true, juce::dontSendNotification);
        refresh();
        row = indexOfComment(id);
    }

    if (row < 0)
        return false;

    suppressJump = true;
    listBox.selectRow(row);
    suppressJump = false;
    updateButtonStates();
    return true;
}

bool NotesPaneComponent::selectRowForTest(int row)
{
    if (row < 0 || row >= static_cast<int>(visible.size()))
        return false;

    suppressJump = true;
    listBox.selectRow(row);
    suppressJump = false;
    jumpToRow(row);
    return true;
}

const CommentStore::Comment* NotesPaneComponent::selectedComment() const
{
    const int row = listBox.getSelectedRow();

    if (row < 0 || row >= static_cast<int>(visible.size()))
        return nullptr;

    return &visible[static_cast<std::size_t>(row)];
}

CommentStore::Anchor NotesPaneComponent::anchorForNewComment() const
{
    if (pendingAnchor.has_value())
        return *pendingAnchor;

    if (anchorProvider)
        return anchorProvider();

    return {};
}

bool NotesPaneComponent::addComment(const juce::String& body)
{
    if (edit == nullptr || body.trim().isEmpty())
        return false;

    const auto anchor = anchorForNewComment();

    CommentStore store(*edit, getCommentsFile());
    const auto id = store.add(body.trim(), "Owner", anchor);
    // An empty id means the comments file could not be saved (A3-10): keep the draft and
    // the anchor so the owner can try again.
    if (id.isEmpty())
        return false;
    pendingAnchor.reset();

    if (const auto* stored = store.find(id))
        LoopbackServer::queueEvent("comment.added", CommentStore::commentToVar(*stored));

    refresh();
    selectCommentById(id);

    if (onChanged)
        onChanged();

    return true;
}

bool NotesPaneComponent::replySelected(const juce::String& body)
{
    const auto* comment = selectedComment();

    if (edit == nullptr || comment == nullptr || body.trim().isEmpty())
        return false;

    const auto id = comment->id;

    CommentStore store(*edit, getCommentsFile());

    if (! store.reply(id, "Owner", body.trim()))
        return false;

    refresh();
    selectCommentById(id);

    if (onChanged)
        onChanged();

    return true;
}

bool NotesPaneComponent::replyFromComposer()
{
    if (! replySelected(composer.getText()))
        return false;

    composer.clear();
    updateButtonStates();
    return true;
}

bool NotesPaneComponent::resolveSelected()
{
    const auto* comment = selectedComment();

    if (edit == nullptr || comment == nullptr)
        return false;

    const auto id = comment->id;

    CommentStore store(*edit, getCommentsFile());

    if (! store.resolve(id))
        return false;

    auto payload = juce::var(new juce::DynamicObject());
    payload.getDynamicObject()->setProperty("id", id);
    payload.getDynamicObject()->setProperty("status", "resolved");
    LoopbackServer::queueEvent("comment.resolved", payload);

    refresh();
    selectCommentById(id);

    if (onChanged)
        onChanged();

    return true;
}

bool NotesPaneComponent::reopenSelected()
{
    const auto* comment = selectedComment();

    if (edit == nullptr || comment == nullptr)
        return false;

    const auto id = comment->id;

    CommentStore store(*edit, getCommentsFile());

    if (! store.reopen(id))
        return false;

    refresh();
    selectCommentById(id);

    if (onChanged)
        onChanged();

    return true;
}

bool NotesPaneComponent::deleteSelected()
{
    const auto* comment = selectedComment();

    if (edit == nullptr || comment == nullptr)
        return false;

    const auto id = comment->id;
    juce::Component::SafePointer<NotesPaneComponent> safeThis(this);

    // CommentStore has no undo, so the note is removed only after the user confirms.
    confirmAction("Delete comment",
                  "Delete this comment? You cannot undo this.",
                  "Delete",
                  [safeThis, id] {
                      if (safeThis != nullptr)
                          safeThis->removeComment(id);
                  });

    return true;
}

bool NotesPaneComponent::removeComment(const juce::String& id)
{
    if (edit == nullptr)
        return false;

    CommentStore store(*edit, getCommentsFile());

    if (! store.remove(id))
        return false;

    refresh();

    if (onChanged)
        onChanged();

    return true;
}

void NotesPaneComponent::focusComposerForNewComment()
{
    pendingAnchor = anchorForNewComment();
    composer.clear();
    addButton.setEnabled(false);
    composer.grabKeyboardFocus();
}

void NotesPaneComponent::setAnchorProvider(std::function<CommentStore::Anchor()> provider)
{
    anchorProvider = std::move(provider);
}

void NotesPaneComponent::submitComposer()
{
    if (addComment(composer.getText()))
    {
        composer.clear();
        updateButtonStates();
    }
}

void NotesPaneComponent::jumpToRow(int row)
{
    if (row < 0 || row >= static_cast<int>(visible.size()))
        return;

    if (onJump)
        onJump(visible[static_cast<std::size_t>(row)]);
}

void NotesPaneComponent::updateButtonStates()
{
    const auto* comment = selectedComment();
    const bool hasSelection = comment != nullptr;
    const bool hasText = composer.getText().trim().isNotEmpty();

    replyButton.setEnabled(hasSelection && hasText);
    resolveButton.setEnabled(hasSelection);
    deleteButton.setEnabled(hasSelection);
    addButton.setEnabled(hasText);
    resolveButton.setButtonText(hasSelection && comment->status == "resolved" ? "Open again" : "Done");
}

void NotesPaneComponent::styleButton(juce::TextButton& button, bool primary)
{
    const auto& theme = laf.theme();

    button.setColour(juce::TextButton::buttonColourId,
                     NormaLookAndFeel::colour(primary ? theme.accent_fill : theme.surface_raised));
    button.setColour(juce::TextButton::buttonOnColourId,
                     NormaLookAndFeel::colour(theme.accent_fill));
    button.setColour(juce::TextButton::textColourOffId,
                     NormaLookAndFeel::colour(primary ? theme.accent_onFill : theme.text_secondary));
    button.setColour(juce::TextButton::textColourOnId,
                     NormaLookAndFeel::colour(theme.accent_onFill));
}

void NotesPaneComponent::paint(juce::Graphics& g)
{
    const auto& theme = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(theme.surface_base));

    if (visible.empty() && ! listBox.getBounds().isEmpty())
    {
        g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::body));

        const auto message = filter == Filter::open ? juce::String("No open comments")
                                                    : filter == Filter::resolved
                                                          ? juce::String("Nothing is done yet")
                                                          : juce::String("No comments yet");
        g.drawFittedText(message, listBox.getBounds(), juce::Justification::centred, 1);
    }
}

void NotesPaneComponent::resized()
{
    auto area = getLocalBounds().reduced(px(norma::core::space::s8),
                                         px(norma::core::space::s6));
    const int gap = px(norma::core::space::s4);

    auto header = area.removeFromTop(px(norma::core::size::controlSm));
    titleLabel.setBounds(header.removeFromLeft(header.getWidth() / 2));
    countLabel.setBounds(header);

    area.removeFromTop(gap);

    auto filters = area.removeFromTop(px(norma::core::size::controlSm));

    if (filters.getWidth() > 0)
    {
        const int each = filters.getWidth() / 3;
        openButton.setBounds(filters.removeFromLeft(each));
        resolvedButton.setBounds(filters.removeFromLeft(each));
        allButton.setBounds(filters);
    }

    area.removeFromTop(gap);

    auto composerArea = area.removeFromBottom(px(norma::core::space::s48 * 1.35f));
    auto actions = area.removeFromBottom(px(norma::core::size::controlSm));
    area.removeFromBottom(gap);

    if (actions.getWidth() > 0)
    {
        const int each = actions.getWidth() / 3;
        const auto replyCell = actions.removeFromLeft(each);
        const auto resolveCell = actions.removeFromLeft(each);
        const auto deleteCell = actions;

        actionHitZones[0]->setBounds(replyCell);
        actionHitZones[1]->setBounds(resolveCell);
        actionHitZones[2]->setBounds(deleteCell);

        replyButton.setBounds(replyCell);
        resolveButton.setBounds(resolveCell);
        deleteButton.setBounds(deleteCell);
    }

    auto addSlot = composerArea.removeFromRight(px(norma::core::space::s48));
    composerArea.removeFromRight(gap);
    composer.setBounds(composerArea);
    addButton.setBounds(addSlot.withSizeKeepingCentre(addSlot.getWidth(),
                                                       px(norma::core::size::controlSm)));

    listBox.setBounds(area);
}

juce::Rectangle<int> NotesPaneComponent::getActionHitBoundsForTest(int index) const
{
    return actionHitZones[static_cast<std::size_t>(index)]->getBounds();
}

int NotesPaneComponent::getNumRows()
{
    return static_cast<int>(visible.size());
}

void NotesPaneComponent::paintListBoxItem(int rowNumber,
                                          juce::Graphics& g,
                                          int width,
                                          int height,
                                          bool rowIsSelected)
{
    if (rowNumber < 0 || rowNumber >= static_cast<int>(visible.size()))
        return;

    const auto& theme = laf.theme();
    const auto& comment = visible[static_cast<std::size_t>(rowNumber)];
    const int pad = px(norma::core::space::s4);

    auto row = juce::Rectangle<int>(0, 0, width, height).reduced(pad, px(norma::core::space::s2));

    if (rowIsSelected)
    {
        g.setColour(NormaLookAndFeel::colour(theme.surface_raised));
        g.fillRoundedRectangle(row.toFloat(), norma::core::radius::xs);
    }

    auto strip = row.removeFromLeft(px(norma::core::space::s4));
    g.setColour(NormaLookAndFeel::colour(statusColour(theme, comment)));
    g.fillRoundedRectangle(strip.toFloat().reduced(0.0f, static_cast<float>(px(norma::core::space::s2))),
                           norma::core::radius::xs);

    auto textArea = row.withTrimmedLeft(px(norma::core::space::s4));

    g.setColour(NormaLookAndFeel::colour(theme.text_primary));
    g.setFont(laf.makeFont(norma::core::text::strong));
    g.drawFittedText(comment.body,
                     textArea.removeFromTop(px(norma::core::font::lineHeight::md * 2)),
                     juce::Justification::topLeft,
                     2);

    // Where it belongs is only worth a word when it isn't where it was written.
    juce::StringArray meta { comment.author == "Owner" ? juce::String("You") : comment.author };

    if (comment.anchorState == "lost")
        meta.add("What it was about is gone");
    else if (edit != nullptr)
        meta.add(tempoGrid::describeBeat(edit->tempoSequence, comment.anchor.startBeat));

    if (comment.status == "resolved")
        meta.add("Done");

    if (! comment.replies.empty())
        meta.add(juce::String(static_cast<int>(comment.replies.size())) + (comment.replies.size() == 1 ? " reply" : " replies"));

    g.setColour(NormaLookAndFeel::colour(theme.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::label));
    g.drawFittedText(meta.joinIntoString(juce::String::fromUTF8(" \xc2\xb7 ")), textArea.removeFromTop(px(norma::core::font::lineHeight::sm)),
                     juce::Justification::topLeft, 1);
}

void NotesPaneComponent::selectedRowsChanged(int lastRowSelected)
{
    if (suppressJump)
        return;

    jumpToRow(lastRowSelected);
    updateButtonStates();
}

void NotesPaneComponent::returnKeyPressed(int lastRowSelected)
{
    jumpToRow(lastRowSelected);
}

bool NotesPaneComponent::keyPressed(const juce::KeyPress& key, juce::Component*)
{
    // Plain Return still starts a new line; Ctrl+Enter adds the note.
    const auto mods = key.getModifiers();
    const bool shortcut = mods.isCtrlDown() || mods.isCommandDown();

    if (shortcut && key.getKeyCode() == juce::KeyPress::returnKey)
    {
        if (addButton.isEnabled())
            submitComposer();

        return true;
    }

    return false;
}

} // namespace kantus
