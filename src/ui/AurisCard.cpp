#include "ui/AurisCard.h"

#include "ui/KantusIcons.h"

#include <cmath>

namespace kantus {

namespace {

int px(float value) noexcept { return static_cast<int>(value); }

constexpr float kPad = norma::core::space::s20;
constexpr float kReplyIndent = norma::core::size::iconLg + norma::core::space::s8;

int footerHeight() { return px(norma::core::size::controlMd + 2.0f * norma::core::space::s12); }

int headHeight() { return px(norma::core::font::lineHeight::sm + norma::core::space::s4); }

} // namespace

AurisCard::AurisCard(NormaLookAndFeel& lookAndFeel) : laf(lookAndFeel)
{
    setComponentID("kantus.aurisCard");
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(false);
    setMouseClickGrabsKeyboardFocus(false);

    closeButton.onClick = [this] {
        dismiss();
        if (onClosed)
            onClosed();
    };
    againButton.onClick = [this] {
        dismiss();
        if (onAskAgain)
            onAskAgain();
    };
    conversationButton.onClick = [this] {
        dismiss();
        if (onWholeConversation)
            onWholeConversation();
    };

    for (auto* button : { &closeButton, &againButton, &conversationButton }) {
        button->setWantsKeyboardFocus(false);
        button->setMouseClickGrabsKeyboardFocus(false);
        addAndMakeVisible(*button);
    }

    applyColours();
    setVisible(false);
}

AurisCard::~AurisCard()
{
    setLookAndFeel(nullptr);
}

void AurisCard::applyColours()
{
    againButton.setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(laf.daw().ai_fill));
    againButton.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(laf.daw().ai_onFill));
}

void AurisCard::lookAndFeelChanged()
{
    applyColours();
    repaint();
}

void AurisCard::show(Answer newAnswer)
{
    answer = std::move(newAnswer);
    againButton.setVisible(answer.failed);
    setVisible(true);
    resized();
    repaint();
}

void AurisCard::dismiss()
{
    setVisible(false);
}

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

juce::TextLayout AurisCard::questionLayout(float width) const
{
    return layoutFor(answer.question, laf.makeFont(norma::core::text::heading), laf.theme().text_primary, width);
}

juce::TextLayout AurisCard::replyLayout(float width) const
{
    return layoutFor(answer.reply, laf.makeFont(norma::core::text::body), laf.theme().text_primary, width);
}

int AurisCard::preferredHeight(int width, int maxHeight) const
{
    const float inner = static_cast<float>(width) - 2.0f * kPad;
    const float text = questionLayout(inner).getHeight() + norma::core::space::s16
                       + juce::jmax(norma::core::size::iconLg, replyLayout(inner - kReplyIndent).getHeight());
    return juce::jmin(maxHeight, px(2.0f * norma::core::space::s16) + headHeight()
                                     + static_cast<int>(std::ceil(text)) + footerHeight());
}

void AurisCard::resized()
{
    auto row = getLocalBounds().removeFromBottom(footerHeight()).reduced(px(kPad), px(norma::core::space::s12));
    conversationButton.setBounds(row.removeFromRight(laf.fittedWidth(conversationButton)));

    if (againButton.isVisible()) {
        againButton.setBounds(row.removeFromLeft(laf.fittedWidth(againButton)));
        row.removeFromLeft(px(norma::core::space::s8));
    }

    closeButton.setBounds(row.removeFromLeft(laf.fittedWidth(closeButton)));
}

void AurisCard::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    const auto box = getLocalBounds().toFloat().reduced(norma::core::border::width * 0.5f);
    g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
    g.fillRoundedRectangle(box, norma::core::radius::lg);
    g.setColour(NormaLookAndFeel::colour(t.line_edge));
    g.drawRoundedRectangle(box, norma::core::radius::lg, norma::core::border::width);

    auto area = getLocalBounds();
    const auto footer = area.removeFromBottom(footerHeight());
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(footer.withHeight(px(norma::core::border::width)).reduced(px(norma::core::space::s8), 0));

    area = area.reduced(px(kPad), px(norma::core::space::s16));
    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::label));
    g.drawText("You asked", area.removeFromTop(headHeight()), juce::Justification::topLeft, false);

    // Text past the edge belongs to the conversation, so the card never paints over its buttons.
    juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(area);

    auto text = area.toFloat();
    const auto question = questionLayout(text.getWidth());
    question.draw(g, text);
    text.removeFromTop(question.getHeight() + norma::core::space::s16);

    const auto mark = text.removeFromLeft(kReplyIndent).withSize(norma::core::size::iconLg, norma::core::size::iconLg);
    drawAurisMark(g, mark, laf, ! answer.failed);
    replyLayout(text.getWidth()).draw(g, text);
}

} // namespace kantus
