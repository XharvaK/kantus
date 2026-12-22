#include "ui/CardPicker.h"

#include "ui/TextFit.h"

#include <algorithm>
#include <cmath>

namespace kantus {
namespace {

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

constexpr int kCardHeight = static_cast<int>(norma::core::space::s24 + norma::core::space::s20); // 44
constexpr int kWidestCard = static_cast<int>(norma::core::space::s48 * 5.0f);                    // 240
constexpr int kGap = static_cast<int>(norma::core::space::s6);

} // namespace

//==============================================================================
class CardPicker::Card final : public juce::Button {
public:
    Card(CardPicker& owner, CardChoice cardChoice)
        : juce::Button(cardChoice.title), choice(std::move(cardChoice)), picker(owner)
    {
        setWantsKeyboardFocus(false); // the arrow keys belong to the whole grid
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        setTooltip(choice.detail.isEmpty() ? choice.title : choice.title + ": " + choice.detail);
        onClick = [this] {
            picker.grabKeyboardFocus();
            picker.pick(choice.id);
        };
    }

    void mouseDoubleClick(const juce::MouseEvent&) override
    {
        if (picker.onAccept)
            picker.onAccept();
    }

    const CardChoice choice;

private:
    void paintButton(juce::Graphics& g, bool highlighted, bool down) override
    {
        const auto& laf = picker.laf;
        const auto& t = laf.theme();
        const bool isChosen = picker.chosen == choice.id;
        const auto area = getLocalBounds().toFloat().reduced(norma::core::border::width);

        g.setColour(NormaLookAndFeel::colour(isChosen ? t.surface_raised : t.surface_sunken));
        g.fillRoundedRectangle(area, norma::core::radius::sm);
        if (! isChosen && (highlighted || down)) {
            g.setColour(NormaLookAndFeel::colour(down ? t.state_selected : t.state_hover));
            g.fillRoundedRectangle(area, norma::core::radius::sm);
        }
        g.setColour(NormaLookAndFeel::colour(! isChosen                          ? t.line_divider
                                             : picker.hasKeyboardFocus(false) ? t.line_ring
                                                                              : t.accent_fill));
        g.drawRoundedRectangle(area, norma::core::radius::sm,
                               isChosen ? norma::core::focus::width : norma::core::border::width);

        auto inner = getLocalBounds().reduced(px(norma::core::space::s8), px(norma::core::space::s4));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.setColour(NormaLookAndFeel::colour(isChosen ? t.text_primary : t.text_secondary));
        text_fit::drawSingleLine(g, choice.title, inner.removeFromTop(inner.getHeight() / 2),
                                 juce::Justification::centredLeft, true);
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        text_fit::drawSingleLine(g, choice.detail, inner, juce::Justification::centredLeft, false);
    }

    CardPicker& picker;
};

//==============================================================================
class CardPicker::Pill final : public juce::TextButton {
public:
    Pill(CardPicker& owner, const juce::String& group) : juce::TextButton(group), picker(owner)
    {
        setWantsKeyboardFocus(true);
        onClick = [this] { picker.showGroup(getButtonText()); };
    }

    void showState()
    {
        const auto& t = picker.laf.theme();
        const bool shown = getButtonText() == picker.shownGroup;
        setColour(buttonColourId, NormaLookAndFeel::colour(shown ? t.accent_fill : t.surface_raised));
        setColour(textColourOffId, NormaLookAndFeel::colour(shown ? t.accent_onFill : t.text_secondary));
    }

private:
    CardPicker& picker;
};

//==============================================================================
CardPicker::CardPicker(NormaLookAndFeel& lookAndFeel) : laf(lookAndFeel)
{
    setWantsKeyboardFocus(true);
    viewport.setViewedComponent(&grid, false);
    viewport.setScrollBarsShown(true, false);
    addAndMakeVisible(viewport);
}

CardPicker::~CardPicker() = default;

void CardPicker::lookAndFeelChanged()
{
    for (auto& pill : pills)
        pill->showState();
    repaint();
}

void CardPicker::setChoices(std::vector<CardChoice> choices)
{
    cards.clear();
    pills.clear();
    groups.clear();

    for (auto& choice : choices) {
        if (choice.group.isNotEmpty())
            groups.addIfNotAlreadyThere(choice.group);
        cards.push_back(std::make_unique<Card>(*this, std::move(choice)));
        grid.addAndMakeVisible(*cards.back());
    }

    if (groups.size() > 1) {
        juce::StringArray names { "All" };
        names.addArray(groups);
        for (const auto& name : names) {
            pills.push_back(std::make_unique<Pill>(*this, name));
            addAndMakeVisible(*pills.back());
        }
    }

    showGroup({});
}

void CardPicker::showGroup(const juce::String& group)
{
    shownGroup = groups.contains(group) ? group : juce::String("All");
    for (auto& card : cards)
        card->setVisible(shownGroup == "All" || card->choice.group == shownGroup);
    resized();
    repaint();
}

bool CardPicker::choose(const juce::String& id)
{
    const auto found = std::find_if(cards.begin(), cards.end(), [&](const auto& card) { return card->choice.id == id; });
    if (found == cards.end())
        return false;

    chosen = id;
    if (! (*found)->isVisible())
        showGroup({});
    bringIntoSight();
    grid.repaint();
    return true;
}

void CardPicker::pick(const juce::String& id)
{
    if (choose(id) && onChoose)
        onChoose(id);
}

std::vector<CardPicker::Card*> CardPicker::shownCards() const
{
    std::vector<Card*> shown;
    for (const auto& card : cards)
        if (card->isVisible())
            shown.push_back(card.get());
    return shown;
}

int CardPicker::columns() const
{
    return std::max(1, (viewport.getMaximumVisibleWidth() + kGap) / (kWidestCard - px(norma::core::space::s16)));
}

void CardPicker::bringIntoSight()
{
    for (const auto* card : shownCards()) {
        if (card->choice.id != chosen)
            continue;
        const int top = viewport.getViewPositionY();
        const int y = card->getY() < top ? card->getY()
                      : card->getBottom() > top + viewport.getMaximumVisibleHeight()
                          ? card->getBottom() - viewport.getMaximumVisibleHeight()
                          : top;
        viewport.setViewPosition(0, y);
    }
}

bool CardPicker::keyPressed(const juce::KeyPress& key)
{
    const int step = key == juce::KeyPress::leftKey    ? -1
                     : key == juce::KeyPress::rightKey ? 1
                     : key == juce::KeyPress::upKey    ? -columns()
                     : key == juce::KeyPress::downKey  ? columns()
                                                       : 0;
    const auto shown = shownCards();
    if (step == 0 || shown.empty())
        return false;

    int at = -1;
    for (int i = 0; i < static_cast<int>(shown.size()); ++i)
        if (shown[static_cast<std::size_t>(i)]->choice.id == chosen)
            at = i;

    const int next = at < 0 ? 0 : at + step;
    if (juce::isPositiveAndBelow(next, static_cast<int>(shown.size())))
        pick(shown[static_cast<std::size_t>(next)]->choice.id);
    return true;
}

void CardPicker::paint(juce::Graphics&)
{
    // The theme may have changed since the last picture.
    for (auto& pill : pills)
        pill->showState();
}

void CardPicker::resized()
{
    auto area = getLocalBounds();
    const int pillHeight = px(norma::core::size::controlSm);
    const int pillGap = px(norma::core::space::s4);

    if (! pills.empty()) {
        int x = 0, y = 0;
        for (auto& pill : pills) {
            const auto font = laf.getTextButtonFont(*pill, pillHeight);
            const int width = std::max(px(norma::core::space::s32),
                                       juce::roundToInt(text_fit::widthOf(font, pill->getButtonText())) + px(norma::core::space::s16));
            if (x > 0 && x + width > area.getWidth()) {
                x = 0;
                y += pillHeight + pillGap;
            }
            pill->setBounds(x, y, std::min(width, area.getWidth()), pillHeight);
            pill->showState();
            x += width + pillGap;
        }
        area.removeFromTop(y + pillHeight + px(norma::core::space::s8));
    }

    viewport.setBounds(area);
    layoutCards();
    bringIntoSight();
}

void CardPicker::layoutCards()
{
    const auto shown = shownCards();
    const auto place = [&] {
        const int count = columns();
        const int width = std::max(1, viewport.getMaximumVisibleWidth());
        const int rows = (static_cast<int>(shown.size()) + count - 1) / count;
        grid.setSize(width, std::max(0, rows * (kCardHeight + kGap) - kGap));
        for (int i = 0; i < static_cast<int>(shown.size()); ++i) {
            const int left = (i % count) * (width + kGap) / count;
            const int right = (i % count + 1) * (width + kGap) / count - kGap;
            shown[static_cast<std::size_t>(i)]->setBounds(left, (i / count) * (kCardHeight + kGap), right - left, kCardHeight);
        }
    };

    place();
    place(); // once more, because the scroll bar may have taken some of the width
}

} // namespace kantus
