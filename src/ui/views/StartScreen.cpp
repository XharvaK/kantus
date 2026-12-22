#include "ui/views/StartScreen.h"

#include "ui/TextFit.h"

#include <array>

namespace kantus {

namespace {

int px(float value) noexcept { return static_cast<int>(value); }

struct CardSpec {
    StartAction action;
    KantusIcon icon;
    const char* id;
    const char* title;
    const char* words;
    const char* button;
};

constexpr const char* kWithoutAuris = "A few words will do, such as \"a slow funk groove\". Auris isn't connected, so keep it short.";

const std::array<CardSpec, 5> kCards { {
    { StartAction::hum, KantusIcon::audioWaveform, "hum", "Hum or beatbox",
      "Sing the idea into the mic. Kantus finds the tempo and chords, and Magenta plays the band.",
      "Start humming" },
    { StartAction::describe, KantusIcon::pencil, "describe", "Describe it",
      "Say what you want to hear. Auris sets the tempo, chords and sections, and Magenta plays them.",
      "Write it" },
    { StartAction::record, KantusIcon::record, "record", "Record first",
      "One audio track, ready to record. Arrange it later.", "Add a track" },
    { StartAction::jam, KantusIcon::people, "jam", "Jam",
      "Play, and Magenta answers you live. Keep the parts you like.", "Start jamming" },
    { StartAction::open, KantusIcon::folder, "open", "Bring something in",
      "A song you saved, a voice memo, or any audio file. You can also drop it here.", "Open or import" },
} };

constexpr float kGap = norma::core::space::s20;
constexpr float kPad = norma::core::space::s20;
constexpr float kTile = norma::core::size::bar + norma::core::space::s4;
constexpr float kBigWidth = norma::core::space::s48 * 7.0f + norma::core::space::s8;
constexpr float kBigHeight = norma::core::space::s48 * 4.0f + norma::core::space::s8;
constexpr float kSmallWidth = norma::core::space::s48 * 5.0f + norma::core::space::s20;
constexpr float kSmallHeight = norma::core::space::s48 * 4.0f + norma::core::space::s16;
constexpr float kRowHeight = norma::core::space::s48 + norma::core::space::s16;
constexpr float kRowWidth = norma::core::space::s48 * 12.0f;
constexpr float kHeadHeight = norma::core::font::lineHeight::size3xl + norma::core::space::s4
                              + norma::core::font::lineHeight::lg + norma::core::space::s24;

/** Running text a step larger than the body, from the same scale. */
constexpr norma::core::TextRole kLead { norma::core::font::size::lg, norma::core::font::lineHeight::lg,
                                        norma::core::font::weight::regular };

} // namespace

class StartScreen::Card final : public juce::Component {
public:
    Card(const CardSpec& specToUse, NormaLookAndFeel& lookAndFeel) : spec(specToUse), laf(lookAndFeel), words(spec.words)
    {
        setComponentID(juce::String("kantus.start.") + spec.id);
        setInterceptsMouseClicks(false, true);
        button.setButtonText(spec.button);
        button.setComponentID(getComponentID() + ".button");
        addAndMakeVisible(button);
        applyColours();
    }

    void applyColours()
    {
        const auto& t = laf.theme();
        const auto& d = laf.daw();
        const bool magenta = spec.action == StartAction::hum || spec.action == StartAction::describe;
        const bool plain = spec.action == StartAction::open;
        button.setColour(juce::TextButton::buttonColourId,
                         NormaLookAndFeel::colour(magenta ? d.ai_fill : plain ? t.surface_raised : t.accent_fill));
        button.setColour(juce::TextButton::textColourOffId,
                         NormaLookAndFeel::colour(magenta ? d.ai_onFill : plain ? t.text_primary : t.accent_onFill));
    }

    void setMode(Mode newMode)
    {
        mode = newMode;
        // With only the buttons left, each one has to name its way in.
        button.setButtonText(mode == Mode::buttons ? spec.title : spec.button);
    }

    int buttonWidth() const { return laf.fittedWidth(button); }

    void setWords(const juce::String& newWords)
    {
        words = newWords;
        repaint();
    }

    void resized() override
    {
        auto area = getLocalBounds();
        const int control = px(norma::core::size::controlLg);

        if (mode == Mode::buttons) {
            button.setBounds(area);
            return;
        }

        if (mode == Mode::rows) {
            auto row = area.reduced(px(norma::core::space::s16), 0);
            button.setBounds(row.removeFromRight(buttonWidth()).withSizeKeepingCentre(buttonWidth(), control));
            return;
        }

        auto inside = area.reduced(px(kPad));
        button.setBounds(inside.removeFromBottom(control).withWidth(buttonWidth()));
    }

    void paint(juce::Graphics& g) override
    {
        if (mode == Mode::buttons)
            return;

        const auto& t = laf.theme();
        const auto box = getLocalBounds().toFloat().reduced(norma::core::border::width * 0.5f);
        g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
        g.fillRoundedRectangle(box, norma::core::radius::lg);
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.drawRoundedRectangle(box, norma::core::radius::lg, norma::core::border::width);

        if (mode == Mode::rows)
            paintRow(g);
        else
            paintCard(g);
    }

    const CardSpec& spec;
    juce::TextButton button;
    juce::String keyText;
    juce::String words;

private:
    void paintTile(juce::Graphics& g, juce::Rectangle<float> tile) const
    {
        const auto& t = laf.theme();
        const auto& d = laf.daw();
        const bool magenta = spec.action == StartAction::hum || spec.action == StartAction::describe;
        const bool plain = spec.action == StartAction::open;
        const auto ink = NormaLookAndFeel::colour(magenta ? d.ai_text : plain ? t.text_primary : t.accent_text);

        // The tile is the ink at a quarter strength, so it reads as the same colour.
        constexpr float tileAlpha = 0.24f;
        g.setColour(plain ? NormaLookAndFeel::colour(t.surface_raised)
                          : NormaLookAndFeel::colour(magenta ? d.track_player : d.track_audio)
                                .withMultipliedAlpha(tileAlpha));
        g.fillRoundedRectangle(tile, norma::core::radius::md);

        const auto path = makeKantusIconPath(spec.icon, tile.withSizeKeepingCentre(tile.getWidth() * 0.5f,
                                                                                   tile.getHeight() * 0.5f));
        g.setColour(ink);

        if (isKantusIconFilled(spec.icon))
            g.fillPath(path);
        else
            g.strokePath(path, juce::PathStrokeType(norma::core::space::s2, juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));
    }

    void paintCard(juce::Graphics& g) const
    {
        const auto& t = laf.theme();
        auto inside = getLocalBounds().reduced(px(kPad));
        auto head = inside.removeFromTop(px(kTile));
        paintTile(g, head.removeFromLeft(px(kTile)).toFloat());
        head.removeFromLeft(px(norma::core::space::s12));

        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.setFont(laf.makeFont(norma::core::text::title));
        text_fit::drawSingleLine(g, spec.title, head, juce::Justification::centredLeft);

        inside.removeFromTop(px(norma::core::space::s12));
        g.setColour(NormaLookAndFeel::colour(t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::body));
        g.drawFittedText(words, inside.withBottom(button.getY() - px(norma::core::space::s4)),
                         juce::Justification::topLeft, 3, 1.0f);

        if (keyText.isNotEmpty()) {
            const auto font = laf.makeFont(norma::core::text::label);
            const int width = juce::GlyphArrangement::getStringWidthInt(font, keyText) + px(norma::core::space::s12);
            const auto cap = juce::Rectangle<int>(button.getRight() + px(norma::core::space::s12), button.getY(),
                                                  width, button.getHeight())
                                 .withSizeKeepingCentre(width, px(norma::core::space::s20));
            g.setColour(NormaLookAndFeel::colour(t.surface_raised));
            g.fillRoundedRectangle(cap.toFloat(), norma::core::radius::xs);
            g.setColour(NormaLookAndFeel::colour(t.text_secondary));
            g.setFont(font);
            g.drawText(keyText, cap, juce::Justification::centred, false);
        }
    }

    void paintRow(juce::Graphics& g) const
    {
        const auto& t = laf.theme();
        auto row = getLocalBounds().reduced(px(norma::core::space::s16), px(norma::core::space::s8));
        const int tile = px(norma::core::size::controlLg);
        paintTile(g, row.removeFromLeft(tile).withSizeKeepingCentre(tile, tile).toFloat());
        row.removeFromLeft(px(norma::core::space::s12));
        row.setRight(button.getX() - px(norma::core::space::s12));

        auto lines = row.withSizeKeepingCentre(row.getWidth(), px(norma::core::font::lineHeight::md
                                                                  + norma::core::font::lineHeight::sm));
        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.setFont(laf.makeFont(norma::core::text::strong));
        text_fit::drawSingleLine(g, spec.title, lines.removeFromTop(px(norma::core::font::lineHeight::md)),
                                 juce::Justification::centredLeft);
        g.setColour(NormaLookAndFeel::colour(t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::label));
        // A row has room for the first sentence.
        text_fit::drawSingleLine(g, words.upToFirstOccurrenceOf(". ", false, false).trimCharactersAtEnd("."),
                                 lines, juce::Justification::centredLeft);
    }

    NormaLookAndFeel& laf;
    Mode mode = Mode::cards;
};

//==============================================================================
StartScreen::StartScreen(NormaLookAndFeel& lookAndFeel) : laf(lookAndFeel)
{
    setComponentID("kantus.start");
    setInterceptsMouseClicks(false, true);

    for (const auto& spec : kCards) {
        auto card = std::make_unique<Card>(spec, laf);
        auto* source = card.get();
        card->button.onClick = [this, source] {
            if (onStart)
                onStart(source->spec.action, source->button);
        };
        addAndMakeVisible(*card);
        cards.push_back(std::move(card));
    }

    setAurisHere(false);
}

StartScreen::~StartScreen() = default;

StartScreen::Card& StartScreen::cardFor(StartAction action) const
{
    for (const auto& card : cards)
        if (card->spec.action == action)
            return *card;

    jassertfalse;
    return *cards.front();
}

juce::Button& StartScreen::getButton(StartAction action) const { return cardFor(action).button; }

juce::String StartScreen::getWordsFor(StartAction action) const { return cardFor(action).words; }

void StartScreen::setAurisHere(bool isHere)
{
    auto& card = cardFor(StartAction::describe);
    card.setWords(isHere ? card.spec.words : kWithoutAuris);
}

void StartScreen::setKeyFor(StartAction action, const juce::String& key)
{
    auto& card = cardFor(action);
    card.keyText = key.upToFirstOccurrenceOf(" or ", false, false).replace("+", " ");
    card.repaint();
}

void StartScreen::applyColours()
{
    for (auto& card : cards)
        card->applyColours();
}

void StartScreen::lookAndFeelChanged()
{
    applyColours();
    repaint();
}

void StartScreen::resized()
{
    const auto area = getLocalBounds().reduced(px(norma::core::space::s12));
    const int head = px(kHeadHeight);
    const int gap = px(kGap);
    const int cardsWidth = 3 * px(kSmallWidth) + 2 * gap;
    const int cardsHeight = head + px(kBigHeight) + gap + px(kSmallHeight);
    const int rowGap = px(norma::core::space::s8);
    const int rowsHeight = head + 5 * px(kRowHeight) + 4 * rowGap;

    mode = area.getWidth() >= cardsWidth && area.getHeight() >= cardsHeight ? Mode::cards
           : area.getWidth() >= px(norma::core::space::s48 * 7.0f) && area.getHeight() >= rowsHeight
               ? Mode::rows
               : Mode::buttons;

    for (auto& card : cards)
        card->setMode(mode);

    const auto placeHead = [this](juce::Rectangle<int>& block) {
        titleBounds = block.removeFromTop(px(norma::core::font::lineHeight::size3xl));
        block.removeFromTop(px(norma::core::space::s4));
        subtitleBounds = block.removeFromTop(px(norma::core::font::lineHeight::lg));
        block.removeFromTop(px(norma::core::space::s24));
    };

    if (mode == Mode::cards) {
        auto block = area.withSizeKeepingCentre(cardsWidth, cardsHeight);
        placeHead(block);
        auto top = block.removeFromTop(px(kBigHeight))
                       .withSizeKeepingCentre(2 * px(kBigWidth) + gap, px(kBigHeight));
        cardFor(StartAction::hum).setBounds(top.removeFromLeft(px(kBigWidth)));
        top.removeFromLeft(gap);
        cardFor(StartAction::describe).setBounds(top);
        block.removeFromTop(gap);

        for (const auto action : { StartAction::record, StartAction::jam, StartAction::open }) {
            cardFor(action).setBounds(block.removeFromLeft(px(kSmallWidth)));
            block.removeFromLeft(gap);
        }
    } else if (mode == Mode::rows) {
        auto block = area.withSizeKeepingCentre(juce::jmin(area.getWidth(), px(kRowWidth)), rowsHeight);
        placeHead(block);

        for (auto& card : cards) {
            card->setBounds(block.removeFromTop(px(kRowHeight)));
            block.removeFromTop(rowGap);
        }
    } else {
        // The title and one wrapped line of buttons, centred.
        const int control = px(norma::core::size::controlLg);
        std::vector<std::vector<Card*>> lines(1);
        int lineWidth = 0;

        for (auto& card : cards) {
            const int width = card->buttonWidth();

            if (! lines.back().empty() && lineWidth + rowGap + width > area.getWidth()) {
                lines.emplace_back();
                lineWidth = 0;
            }

            lineWidth += (lines.back().empty() ? 0 : rowGap) + width;
            lines.back().push_back(card.get());
        }

        const int buttonsHeight = static_cast<int>(lines.size()) * (control + rowGap) - rowGap;
        const bool titleFits = area.getHeight() >= head + buttonsHeight;
        auto block = area.withSizeKeepingCentre(area.getWidth(),
                                                juce::jmin(area.getHeight(), buttonsHeight + (titleFits ? head : 0)));
        titleBounds = {};
        subtitleBounds = {};

        if (titleFits)
            placeHead(block);

        for (const auto& line : lines) {
            int total = -rowGap;

            for (const auto* card : line)
                total += card->buttonWidth() + rowGap;

            auto row = block.removeFromTop(control).withSizeKeepingCentre(total, control);
            block.removeFromTop(rowGap);

            for (auto* card : line) {
                card->setBounds(row.removeFromLeft(card->buttonWidth()));
                row.removeFromLeft(rowGap);
            }
        }
    }

    for (auto& card : cards)
        card->resized();
}

void StartScreen::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::display));
    g.drawText("Start a song", titleBounds, juce::Justification::centred, false);
    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    g.setFont(laf.makeFont(kLead));
    g.drawText("Any of these gives you real tracks you can edit.", subtitleBounds, juce::Justification::centred, false);
}

} // namespace kantus
