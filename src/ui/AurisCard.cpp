#include "ui/AurisCard.h"

#include "ui/KantusIcons.h"
#include "ui/TextFit.h"

#include <cmath>

namespace kantus {

namespace {

int px(float value) noexcept { return static_cast<int>(value); }

constexpr float kPad = norma::core::space::s20;
constexpr float kMarkIndent = norma::core::size::iconLg + norma::core::space::s8;
constexpr float kRowHeight = norma::core::size::controlMd;
constexpr float kRowGap = norma::core::space::s4;
constexpr const char* kUndoKey = "Ctrl Z";

int footerHeight() { return px(norma::core::size::controlMd + 2.0f * norma::core::space::s12); }

float headHeight() { return norma::core::font::lineHeight::sm + norma::core::space::s4; }

} // namespace

AurisCard::AurisCard(NormaLookAndFeel& lookAndFeel) : laf(lookAndFeel)
{
    setComponentID("kantus.aurisCard");
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(false);
    setMouseClickGrabsKeyboardFocus(false);

    const auto run = [](const std::function<void()>& callback) {
        if (callback)
            callback();
    };

    closeButton.onClick = [this, run] {
        dismiss();
        run(onClosed);
    };
    againButton.onClick = [this, run] {
        dismiss();
        run(onAskAgain);
    };
    // With changes on it the card stays: the conversation has no "Sounds good".
    conversationButton.onClick = [this, run] {
        if (answer.kind == Kind::talk)
            dismiss();

        run(onWholeConversation);
    };
    goodButton.onClick = [this, run] { run(onSoundsGood); };
    undoButton.onClick = [this, run] { run(onUndo); };
    bringBackButton.onClick = [this, run] { run(onBringBack); };
    beforeButton.onClick = [this, run] { run(onHearBefore); };
    deleteButton.onClick = [this] {
        if (onDecided)
            onDecided(true);
    };
    keepButton.onClick = [this] {
        if (onDecided)
            onDecided(false);
    };

    goodButton.setTooltip("Keeps the change and takes the magenta marks away");
    beforeButton.setTooltip("Plays the song as it was, until you click");
    keepButton.setTooltip("Nothing is deleted");
    deleteButton.setTooltip("Undo brings them back");

    for (auto* button : { &closeButton, &againButton, &conversationButton, &goodButton, &undoButton, &bringBackButton,
                          &beforeButton, &deleteButton, &keepButton }) {
        button->setWantsKeyboardFocus(false);
        button->setMouseClickGrabsKeyboardFocus(false);
        addChildComponent(*button);
    }

    applyColours();
    setVisible(false);
}

AurisCard::~AurisCard()
{
    setLookAndFeel(nullptr);
}

juce::TextButton& AurisCard::getButton(Action action)
{
    switch (action) {
        case Action::close:        return closeButton;
        case Action::again:        return againButton;
        case Action::conversation: return conversationButton;
        case Action::soundsGood:   return goodButton;
        case Action::undo:         return undoButton;
        case Action::bringBack:    return bringBackButton;
        case Action::hearBefore:   return beforeButton;
        case Action::deleteThem:   return deleteButton;
        case Action::keepThem:     break;
    }

    return keepButton;
}

void AurisCard::applyColours()
{
    for (auto* button : { &againButton, &goodButton }) {
        button->setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(laf.daw().ai_fill));
        button->setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(laf.daw().ai_onFill));
    }
}

void AurisCard::lookAndFeelChanged()
{
    applyColours();
    repaint();
}

void AurisCard::show(Answer newAnswer)
{
    answer = std::move(newAnswer);
    hoveredRow = -1;

    const bool done = answer.kind == Kind::done;
    const bool takenBack = answer.kind == Kind::takenBack;
    againButton.setVisible(answer.failed && ! takenBack);
    goodButton.setVisible(done && ! answer.failed);
    undoButton.setVisible(done);
    undoButton.setButtonText(answer.undoLabel);
    beforeButton.setVisible(done && ! answer.failed && answer.canHearBefore);
    bringBackButton.setVisible(takenBack && answer.canBringBack);
    closeButton.setVisible(answer.kind == Kind::talk || takenBack || (done && answer.failed));
    deleteButton.setVisible(answer.kind == Kind::question);
    deleteButton.setButtonText(answer.asksAboutOne ? "Delete it" : "Delete them");
    keepButton.setVisible(answer.kind == Kind::question);
    keepButton.setButtonText(answer.asksAboutOne ? "Keep it" : "Keep them");
    conversationButton.setVisible(! answer.conversationOpen && answer.kind != Kind::question);

    setTitle(answer.headline.isNotEmpty() ? answer.headline : juce::String("Auris"));
    setVisible(true);
    resized();
    repaint();
}

void AurisCard::dismiss()
{
    setVisible(false);
}

//==============================================================================
juce::TextLayout AurisCard::layoutFor(const juce::String& text, juce::Font font, std::uint32_t argb, float width) const
{
    juce::AttributedString attributed;
    attributed.setWordWrap(juce::AttributedString::byWord);
    attributed.setJustification(juce::Justification::topLeft);
    attributed.append(text, font, NormaLookAndFeel::colour(argb));

    juce::TextLayout layout;
    layout.createLayout(attributed, juce::jmax(1.0f, width));
    return layout;
}

float AurisCard::layoutBody(juce::Graphics* g, juce::Rectangle<float> area,
                            std::vector<juce::Rectangle<int>>* rowBounds) const
{
    const auto& t = laf.theme();
    const float top = area.getY();
    const auto label = laf.makeFont(norma::core::text::label);
    const auto body = laf.makeFont(norma::core::text::body);
    const auto heading = laf.makeFont(norma::core::text::heading);

    const auto text = [&](const juce::String& words, const juce::Font& font, std::uint32_t colour, float indent) {
        const auto layout = layoutFor(words, font, colour, area.getWidth() - indent);

        if (g != nullptr)
            layout.draw(*g, area.withTrimmedLeft(indent));

        area.removeFromTop(layout.getHeight());
    };
    const auto gap = [&](float height) { area.removeFromTop(height); };

    if (answer.question.isNotEmpty()) {
        const auto head = area.removeFromTop(headHeight());

        if (g != nullptr) {
            g->setColour(NormaLookAndFeel::colour(t.text_tertiary));
            g->setFont(label);
            g->drawText("You asked", head, juce::Justification::topLeft, false);
        }

        text(answer.question, answer.headline.isEmpty() ? heading : body, t.text_primary, 0.0f);
        gap(norma::core::space::s16);
    }

    // Auris speaks next to the mark, in a headline when something changed.
    if (g != nullptr)
        drawAurisMark(*g, area.withSize(norma::core::size::iconLg, norma::core::size::iconLg), laf, ! answer.failed);

    const float spoken = area.getY();

    if (answer.headline.isNotEmpty())
        text(answer.headline, heading, t.text_primary, kMarkIndent);
    else
        text(answer.reply, body, t.text_primary, kMarkIndent);

    gap(juce::jmax(0.0f, norma::core::size::iconLg - (area.getY() - spoken)));

    if (! answer.rows.empty()) {
        gap(norma::core::space::s8);
        const int shown = juce::jmin(maxRows, static_cast<int>(answer.rows.size()));
        float chipWidth = 0.0f;

        for (int i = 0; i < shown; ++i)
            chipWidth = juce::jmax(chipWidth, juce::GlyphArrangement::getStringWidth(
                                                  label, answer.rows[static_cast<std::size_t>(i)].place));

        chipWidth = std::ceil(chipWidth) + 2.0f * norma::core::space::s12;

        for (int i = 0; i < shown; ++i) {
            const auto& row = answer.rows[static_cast<std::size_t>(i)];
            auto line = area.removeFromTop(kRowHeight);
            area.removeFromTop(kRowGap);

            if (rowBounds != nullptr)
                rowBounds->push_back(line.toNearestInt());

            if (g == nullptr)
                continue;

            if (i == hoveredRow) {
                g->setColour(NormaLookAndFeel::colour(t.state_hover));
                g->fillRoundedRectangle(line.expanded(norma::core::space::s6, 0.0f), norma::core::radius::sm);
            }

            const auto chip = line.removeFromLeft(chipWidth).reduced(0.0f, norma::core::space::s2);
            g->setColour(NormaLookAndFeel::colour(t.surface_raised));
            g->fillRoundedRectangle(chip, chip.getHeight() * 0.5f);
            g->setFont(label);
            g->setColour(NormaLookAndFeel::colour(t.text_primary));
            g->drawText(row.place, chip, juce::Justification::centred, false);

            line.removeFromLeft(norma::core::space::s12);
            const auto tag = line.removeFromRight(std::ceil(juce::GlyphArrangement::getStringWidth(label, row.tag)));
            line.removeFromRight(norma::core::space::s12);
            g->setColour(NormaLookAndFeel::colour(row.tag == "Magenta" ? laf.daw().ai_text : t.text_tertiary));
            g->drawText(row.tag, tag, juce::Justification::centredRight, false);

            g->setFont(body);
            g->setColour(NormaLookAndFeel::colour(t.text_primary));
            text_fit::drawSingleLine(*g, row.text, line.toNearestInt(), juce::Justification::centredLeft, true);
        }

        if (const int more = static_cast<int>(answer.rows.size()) - shown; more > 0)
            text("and " + juce::String(more) + " more", label, t.text_tertiary, 0.0f);
    }

    if (answer.note.isNotEmpty()) {
        gap(norma::core::space::s8);
        text(answer.note, body, t.text_secondary, answer.rows.empty() ? kMarkIndent : 0.0f);
    }

    if (answer.headline.isNotEmpty() && answer.reply.isNotEmpty()) {
        gap(norma::core::space::s8);
        text(answer.reply, body, t.text_secondary, answer.rows.empty() ? kMarkIndent : 0.0f);
    }

    return area.getY() - top;
}

int AurisCard::preferredHeight(int width, int maxHeight) const
{
    const juce::Rectangle<float> room(0.0f, 0.0f, static_cast<float>(width) - 2.0f * kPad, 1.0e6f);
    return juce::jmin(maxHeight, px(2.0f * norma::core::space::s16) + footerHeight()
                                     + static_cast<int>(std::ceil(layoutBody(nullptr, room, nullptr))));
}

juce::Rectangle<int> AurisCard::bodyArea() const
{
    return getLocalBounds().withTrimmedBottom(footerHeight()).reduced(px(kPad), px(norma::core::space::s16));
}

void AurisCard::resized()
{
    auto row = getLocalBounds().removeFromBottom(footerHeight()).reduced(px(kPad), px(norma::core::space::s12));

    if (conversationButton.isVisible())
        conversationButton.setBounds(row.removeFromRight(laf.fittedWidth(conversationButton)));

    undoKeyBounds = {};

    for (auto* button : { &deleteButton, &keepButton, &againButton, &goodButton, &bringBackButton, &undoButton,
                          &beforeButton, &closeButton }) {
        if (! button->isVisible())
            continue;

        button->setBounds(row.removeFromLeft(laf.fittedWidth(*button)));
        row.removeFromLeft(px(norma::core::space::s8));

        if (button == &undoButton && answer.undoKeyWorks) {
            const int width = juce::GlyphArrangement::getStringWidthInt(laf.makeFont(norma::core::text::label), kUndoKey)
                              + px(norma::core::space::s12);
            undoKeyBounds = row.removeFromLeft(width).withSizeKeepingCentre(width, px(norma::core::space::s20));
            row.removeFromLeft(px(norma::core::space::s12));
        }
    }

    rowRects.clear();
    layoutBody(nullptr, bodyArea().toFloat(), &rowRects);
}

//==============================================================================
int AurisCard::rowAt(juce::Point<int> position) const
{
    if (! bodyArea().contains(position))
        return -1;

    for (std::size_t i = 0; i < rowRects.size(); ++i)
        if (rowRects[i].contains(position))
            return answer.rows[i].beat >= 0.0 || answer.rows[i].trackId.isNotEmpty() ? static_cast<int>(i) : -1;

    return -1;
}

void AurisCard::setHoveredRow(int row)
{
    if (std::exchange(hoveredRow, row) == row)
        return;

    setMouseCursor(row >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    repaint();
}

void AurisCard::mouseMove(const juce::MouseEvent& event)
{
    setHoveredRow(rowAt(event.getPosition()));
}

void AurisCard::mouseExit(const juce::MouseEvent&)
{
    setHoveredRow(-1);
}

void AurisCard::mouseUp(const juce::MouseEvent& event)
{
    const int row = rowAt(event.getPosition());

    if (row >= 0 && ! event.mods.isPopupMenu() && event.mouseWasClicked() && onRowClicked)
        onRowClicked(Row(answer.rows[static_cast<std::size_t>(row)]));
}

void AurisCard::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    const auto box = getLocalBounds().toFloat().reduced(norma::core::border::width * 0.5f);
    g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
    g.fillRoundedRectangle(box, norma::core::radius::lg);
    g.setColour(NormaLookAndFeel::colour(t.line_edge));
    g.drawRoundedRectangle(box, norma::core::radius::lg, norma::core::border::width);

    const auto footer = getLocalBounds().removeFromBottom(footerHeight());
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(footer.withHeight(px(norma::core::border::width)).reduced(px(norma::core::space::s8), 0));

    if (! undoKeyBounds.isEmpty()) {
        g.setColour(NormaLookAndFeel::colour(t.surface_raised));
        g.fillRoundedRectangle(undoKeyBounds.toFloat(), norma::core::radius::xs);
        g.setColour(NormaLookAndFeel::colour(t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawText(kUndoKey, undoKeyBounds, juce::Justification::centred, false);
    }

    // Text past the edge belongs to the conversation, so the card never paints over its buttons.
    juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(bodyArea().expanded(px(norma::core::space::s8), 0));
    layoutBody(&g, bodyArea().toFloat(), nullptr);
}

} // namespace kantus
