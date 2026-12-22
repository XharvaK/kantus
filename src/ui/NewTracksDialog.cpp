#include "ui/NewTracksDialog.h"

#include "ui/KantusIcons.h"
#include "ui/KomitesUiModel.h"
#include "ui/TextFit.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>

namespace kantus {
namespace {

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

constexpr int kSheetWidth = static_cast<int>(norma::core::space::s48 * 16.0f);   // 768
constexpr int kSheetHeight = static_cast<int>(norma::core::space::s20 * 32.0f);  // 640
constexpr int kTallSheetHeight = static_cast<int>(norma::core::space::s20 * 37.0f); // 740, where the window has room
constexpr int kCardHeight = static_cast<int>(norma::core::space::s48 * 2.0f);    // 96
constexpr int kKindCardCount = 4;
constexpr int kMaxTrackCount = 16;
constexpr int kStatusPollMs = 250;

struct Choice {
    const char* label;
    const char* id;
};

constexpr Choice kBusSources[] = {
    { "The selected track", "selected" },
    { "Every track", "all" },
    { "Nothing yet", "none" },
};

// The last one stands in for a part that isn't here.
constexpr Choice kKomitesRoles[] = {
    { "Bass", "bass" },
    { "Drums", "drums" },
    { "Chords and melody", "other" },
    { "Bass and drums", "bass+drums" },
    { "Bass, chords and melody", "bass+other" },
    { "Drums, chords and melody", "drums+other" },
    { "The whole band", "bass+drums+other" },
    { "Whatever fits", "" },
};

template <std::size_t size>
juce::StringArray labelsOf(const Choice (&choices)[size])
{
    juce::StringArray labels;
    for (const auto& choice : choices)
        labels.add(choice.label);
    return labels;
}

template <std::size_t size>
int indexOfId(const Choice (&choices)[size], const juce::String& id, int otherwise)
{
    for (std::size_t i = 0; i < size; ++i)
        if (id == choices[i].id)
            return static_cast<int>(i);
    return otherwise;
}

/** Radio groups must differ per segmented control so the buttons never steal each other's state. */
int nextRadioGroupId() noexcept
{
    static int next = 200;
    return ++next;
}

/** Splits a card title into at most `maxLines` word-wrapped lines that fit `maxWidth`. */
juce::StringArray wrapTitleLines(const juce::String& text, const juce::Font& font,
                                 float maxWidth, int maxLines)
{
    juce::StringArray words;
    words.addTokens(text, " ", "");
    words.removeEmptyStrings();

    juce::StringArray lines;
    juce::String current;

    for (const auto& word : words) {
        const auto candidate = current.isEmpty() ? word : current + " " + word;

        if (current.isNotEmpty() && text_fit::widthOf(font, candidate) > maxWidth) {
            lines.add(current);
            current = word;
        } else {
            current = candidate;
        }
    }

    if (current.isNotEmpty())
        lines.add(current);

    if (lines.isEmpty())
        lines.add(text);

    while (lines.size() > maxLines) {
        const auto last = lines[lines.size() - 1];
        lines.remove(lines.size() - 1);
        lines.set(lines.size() - 1, lines[lines.size() - 1] + " " + last);
    }

    return lines;
}

} // namespace

//==============================================================================
/** One of the four track kind cards. The selected one carries a 2 px accent_fill frame. */
class NewTracksDialog::KindCard final : public juce::Button {
public:
    KindCard(NormaLookAndFeel& lookAndFeel,
             const juce::String& cardTitle,
             const juce::String& cardSubtitle,
             KantusIcon cardIcon,
             std::uint32_t norma::kantus::DawColors::* dawToken)
        : juce::Button(cardTitle),
          laf(lookAndFeel),
          title(cardTitle),
          subtitle(cardSubtitle),
          icon(cardIcon),
          colourToken(dawToken)
    {
        setClickingTogglesState(false);
        setWantsKeyboardFocus(true);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }

    void setCardSelected(bool shouldBeSelected)
    {
        if (getToggleState() == shouldBeSelected)
            return;

        setToggleState(shouldBeSelected, juce::dontSendNotification);
        repaint();
    }

    bool isCardSelected() const noexcept { return getToggleState(); }

    juce::StringArray getTitleLines() const
    {
        const auto bounds = getLocalBounds().toFloat().reduced(norma::core::border::width * 0.5f);
        const float textWidth = std::max(1.0f, bounds.getWidth() - norma::core::space::s12 * 2.0f);
        return wrapTitleLines(title, laf.makeFont(norma::core::text::strong), textWidth, 2);
    }

protected:
    void paintButton(juce::Graphics& g,
                     bool shouldDrawButtonAsHighlighted,
                     bool shouldDrawButtonAsDown) override
    {
        const auto& t = laf.theme();
        const auto dawColour = NormaLookAndFeel::colour(laf.daw().*colourToken);
        const bool selected = isCardSelected();
        const auto bounds = getLocalBounds().toFloat().reduced(norma::core::border::width);
        const float radius = norma::core::radius::md;

        g.setColour(NormaLookAndFeel::colour(selected ? t.surface_raised : t.surface_base));
        g.fillRoundedRectangle(bounds, radius);

        if (! selected) {
            if (shouldDrawButtonAsDown) {
                g.setColour(NormaLookAndFeel::colour(t.state_selected));
                g.fillRoundedRectangle(bounds, radius);
            } else if (shouldDrawButtonAsHighlighted || isMouseOverOrDragging()) {
                g.setColour(NormaLookAndFeel::colour(t.state_hover));
                g.fillRoundedRectangle(bounds, radius);
            }
        }

        if (selected) {
            // Each kind in its own ink, so that a chosen Magenta player looks like one.
            g.setColour(dawColour);
            g.drawRoundedRectangle(bounds, radius, norma::core::focus::width);
        } else {
            g.setColour(NormaLookAndFeel::colour(t.line_divider));
            g.drawRoundedRectangle(bounds, radius, norma::core::border::width);
        }

        if (hasKeyboardFocus(true)) {
            g.setColour(NormaLookAndFeel::colour(t.line_ring));
            g.drawRoundedRectangle(bounds.reduced(norma::core::focus::offset), radius,
                                   norma::core::focus::width);
        }

        const float pad = norma::core::space::s12;
        const float badgeSide = norma::core::size::controlMd;
        const auto badge = juce::Rectangle<float>(bounds.getX() + pad,
                                                  bounds.getY() + norma::core::space::s12,
                                                  badgeSide, badgeSide);
        g.setColour(dawColour.withAlpha(0.18f));
        g.fillRoundedRectangle(badge, norma::core::radius::sm);
        g.setColour(dawColour);
        g.drawRoundedRectangle(badge.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::sm, norma::core::border::width);

        const auto iconArea = badge.reduced(norma::core::space::s6);
        const auto iconPath = makeKantusIconPath(icon, iconArea);
        g.setColour(dawColour);
        if (isKantusIconFilled(icon)) {
            g.fillPath(iconPath);
        } else {
            g.strokePath(iconPath, juce::PathStrokeType(norma::core::border::width * 1.6f,
                                                        juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::rounded));
        }

        const float textWidth = std::max(1.0f, bounds.getWidth() - pad * 2.0f);
        const float titleLineHeight = norma::core::text::strong.lineHeight;
        const auto titleLines = getTitleLines();
        const float titleTop = badge.getBottom() + norma::core::space::s8;

        g.setColour(NormaLookAndFeel::colour(selected ? t.text_primary : t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::strong));

        for (int line = 0; line < titleLines.size(); ++line) {
            const auto lineArea = juce::Rectangle<int>(
                juce::roundToInt(bounds.getX() + pad),
                juce::roundToInt(titleTop + titleLineHeight * static_cast<float>(line)),
                juce::roundToInt(textWidth),
                juce::roundToInt(titleLineHeight));
            text_fit::drawSingleLine(g, titleLines[line], lineArea,
                                     juce::Justification::centredLeft);
        }

        const float subTop = titleTop + titleLineHeight * static_cast<float>(titleLines.size());
        const auto subtitleArea = juce::Rectangle<float>(bounds.getX() + pad,
                                                         subTop,
                                                         textWidth,
                                                         norma::core::text::label.lineHeight);
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::label));
        text_fit::drawSingleLine(g, subtitle, subtitleArea.toNearestInt(),
                                 juce::Justification::centredLeft);
    }

private:
    NormaLookAndFeel& laf;
    juce::String title;
    juce::String subtitle;
    KantusIcon icon;
    std::uint32_t norma::kantus::DawColors::* colourToken;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KindCard)
};

//==============================================================================
/** A row of joined buttons where exactly one is lit, as Logic's segmented controls read. */
class NewTracksDialog::SegmentControl final : public juce::Component {
public:
    SegmentControl(NormaLookAndFeel& lookAndFeel, juce::StringArray segmentLabels, int radioGroup)
        : laf(lookAndFeel),
          groupId(radioGroup)
    {
        setLabels(segmentLabels);
    }

    void setLabels(const juce::StringArray& segmentLabels)
    {
        buttons.clear();
        labels = segmentLabels;

        for (int i = 0; i < labels.size(); ++i) {
            auto button = std::make_unique<juce::TextButton>(labels[i]);
            button->setClickingTogglesState(true);
            button->setRadioGroupId(groupId, juce::dontSendNotification);
            button->setWantsKeyboardFocus(true);

            button->onClick = [this, i] { select(i, true); };
            addAndMakeVisible(*button);
            buttons.push_back(std::move(button));
        }

        selected = 0;
        applyThemeColours();
        select(0, false);
        resized();
    }

    void select(int index, bool notify)
    {
        if (buttons.empty())
            return;

        const int clamped = juce::jlimit(0, static_cast<int>(buttons.size()) - 1, index);
        const bool changed = clamped != selected;
        selected = clamped;

        for (int i = 0; i < static_cast<int>(buttons.size()); ++i)
            buttons[static_cast<std::size_t>(i)]->setToggleState(i == selected,
                                                                 juce::dontSendNotification);

        if (notify && changed && onChange)
            onChange(selected);
    }

    int getSelected() const noexcept { return selected; }

    void applyThemeColours()
    {
        const auto& t = laf.theme();

        for (auto& button : buttons) {
            button->setColour(juce::TextButton::buttonColourId,
                              NormaLookAndFeel::colour(t.surface_raised));
            button->setColour(juce::TextButton::buttonOnColourId,
                              NormaLookAndFeel::colour(t.accent_fill));
            button->setColour(juce::TextButton::textColourOffId,
                              NormaLookAndFeel::colour(t.text_secondary));
            button->setColour(juce::TextButton::textColourOnId,
                              NormaLookAndFeel::colour(t.accent_onFill));
        }
    }

    void resized() override
    {
        const int count = static_cast<int>(buttons.size());

        if (count == 0)
            return;

        const auto font = laf.makeFont(norma::core::text::label);
        const int pad = px(norma::core::space::s12);

        auto layoutRow = [&](int startIdx, int endIdx, int y, int h) {
            const int n = endIdx - startIdx;
            if (n <= 0)
                return;

            std::vector<float> minW(static_cast<std::size_t>(n), 1.0f);
            float totalMin = 0.0f;
            for (int i = 0; i < n; ++i) {
                minW[static_cast<std::size_t>(i)] = text_fit::widthOf(font, labels[startIdx + i])
                                                    + static_cast<float>(pad);
                totalMin += minW[static_cast<std::size_t>(i)];
            }

            const float totalAvail = static_cast<float>(std::max(1, getWidth()));
            float x = 0.0f;
            for (int i = 0; i < n; ++i) {
                const float share = (totalMin > 0.0f)
                                        ? (totalAvail * (minW[static_cast<std::size_t>(i)] / totalMin))
                                        : (totalAvail / static_cast<float>(n));
                const int intX = static_cast<int>(std::lround(x));
                const int intEnd = (i + 1 == n) ? getWidth() : static_cast<int>(std::lround(x + share));
                auto* btn = buttons[static_cast<std::size_t>(startIdx + i)].get();
                btn->setConnectedEdges((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                                       | (i + 1 < n ? juce::Button::ConnectedOnRight : 0));
                btn->setBounds(intX, y, std::max(1, intEnd - intX), h);
                x += share;
            }
        };

        layoutRow(0, count, 0, getHeight());
    }

    std::function<void(int)> onChange;

private:
    NormaLookAndFeel& laf;
    int groupId = 0;
    juce::StringArray labels;
    std::vector<std::unique_ptr<juce::TextButton>> buttons;
    int selected = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SegmentControl)
};

//==============================================================================
/** The modal card the sheet lives in. It owns the sheet and deletes itself once dismissed. */
class NewTracksSheetWindow final : public juce::DialogWindow {
public:
    NewTracksSheetWindow(juce::Colour background,
                         std::unique_ptr<NewTracksDialog> content,
                         juce::Component* centreAround)
        : juce::DialogWindow("New track", background, true, true)
    {
        setUsingNativeTitleBar(false);
        setTitleBarButtonsRequired(0, false);
        setTitleBarHeight(0);
        setResizable(false, false);
        setContentOwned(content.release(), true);
        centreAroundComponent(centreAround, getWidth(), getHeight());
    }

    ~NewTracksSheetWindow() override
    {
        clearContentComponent();
    }

    void closeButtonPressed() override
    {
        dismiss();
    }

    void dismiss()
    {
        if (dismissed)
            return;

        dismissed = true;

        if (isCurrentlyModal())
            exitModalState(0);

        setVisible(false);

        juce::MessageManager::callAsync([safe = juce::Component::SafePointer<juce::Component>(this)] {
            if (safe != nullptr)
                delete safe.getComponent();
        });
    }

private:
    bool dismissed = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NewTracksSheetWindow)
};

//==============================================================================
NewTracksDialog::NewTracksDialog(NewTracksOptions optionsIn,
                                 NormaLookAndFeel& lookAndFeel,
                                 std::function<void(const NewTracksRequest&)> acceptCallback)
    : laf(lookAndFeel),
      options(std::move(optionsIn)),
      onAccept(std::move(acceptCallback)),
      komitesPicker(options.session, lookAndFeel),
      soundPicker(lookAndFeel),
      voicePicker(lookAndFeel),
      busPicker(lookAndFeel)
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);
    request.kind = options.initialKind;
    request.komitesStartLive = options.forJam;
    request.openKomitesEditor = ! options.forJam;

    buildKindCards();

    createButton = std::make_unique<juce::TextButton>("Add");
    createButton->onClick = [this] { accept(); };
    createButton->addShortcut(juce::KeyPress(juce::KeyPress::returnKey));
    addAndMakeVisible(*createButton);

    cancelButton.onClick = [this] { dismissContainingWindow(); };
    cancelButton.addShortcut(juce::KeyPress(juce::KeyPress::escapeKey));
    addAndMakeVisible(cancelButton);

    drumsAndBassButton.setTooltip("Adds two players at once, one for drums and one for bass. "
                                  "The one you picked plays too.");
    drumsAndBassButton.onClick = [this] {
        auto both = request;
        both.komitesDrumsAndBass = true;
        accept(both);
    };

    buildKomitesPage();
    buildInstrumentPage();
    buildAudioPage();
    buildBusPage();
    for (auto* picker : { &komitesPicker.getCards(), &soundPicker, &voicePicker, &busPicker })
        picker->onAccept = [this] { accept(); };

    refreshKomitesEngineStatus();
    setKind(request.kind);
    setSize(kSheetWidth, kSheetHeight);

    if (options.getKomitesStatus)
        startTimer(kStatusPollMs);
}

NewTracksDialog::~NewTracksDialog()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void NewTracksDialog::launch(juce::Component* parent,
                             NormaLookAndFeel& laf,
                             NewTracksOptions options,
                             std::function<void(const NewTracksRequest&)> onAccept)
{
    auto content = std::make_unique<NewTracksDialog>(std::move(options), laf, std::move(onAccept));
    juce::Component::SafePointer<NewTracksDialog> sheet(content.get());

    if (parent != nullptr)
        content->setSize(kSheetWidth, juce::jlimit(kSheetHeight, kTallSheetHeight,
                                                   parent->getHeight() - static_cast<int>(norma::core::space::s48 * 2.0f)));

    auto* window = new NewTracksSheetWindow(NormaLookAndFeel::colour(laf.theme().surface_overlay),
                                            std::move(content),
                                            parent);
    window->setLookAndFeel(&laf);
    window->setVisible(true);
    window->enterModalState(true, nullptr, false);
    if (sheet != nullptr)
        sheet->focusPicker(); // the arrow keys pick straight away
}

//==============================================================================
void NewTracksDialog::buildKindCards()
{
    struct CardSpec {
        const char* title;
        const char* subtitle;
        KantusIcon icon;
        std::uint32_t norma::kantus::DawColors::* dawToken;
        NewTracksRequest::Kind kind;
    };

    const CardSpec specs[kKindCardCount] = {
        { "Magenta player", "Plays with you", KantusIcon::komitesSpark,
          &norma::kantus::DawColors::track_player, NewTracksRequest::Kind::komitesPlayer },
        { "Software instrument", "Play it on your keys", KantusIcon::pianoRoll,
          &norma::kantus::DawColors::track_midi, NewTracksRequest::Kind::instrument },
        { "Audio", "Record yourself", KantusIcon::audioWaveform,
          &norma::kantus::DawColors::track_audio, NewTracksRequest::Kind::audio },
        { "Bus", "Share one effect", KantusIcon::busRouting,
          &norma::kantus::DawColors::track_bus, NewTracksRequest::Kind::bus },
    };

    for (std::size_t i = 0; i < kindCards.size(); ++i) {
        const auto& spec = specs[i];
        kindCards[i] = std::make_unique<KindCard>(laf, spec.title, spec.subtitle, spec.icon, spec.dawToken);
        kindCards[i]->onClick = [this, kind = spec.kind] {
            setKind(kind);
            focusPicker();
        };
        addAndMakeVisible(*kindCards[i]);
        kindCardKinds[i] = spec.kind;
    }
}

void NewTracksDialog::addToPage(NewTracksRequest::Kind kind, juce::Component& component)
{
    addChildComponent(component);
    pages[static_cast<std::size_t>(kind)].push_back(&component);
}

void NewTracksDialog::addCaption(NewTracksRequest::Kind kind, juce::Label& label, const juce::String& text)
{
    label.setText(text, juce::dontSendNotification);
    label.setFont(laf.makeFont(norma::core::text::label));
    label.setJustificationType(juce::Justification::centredLeft);
    label.setMinimumHorizontalScale(1.0f);
    captions.push_back(&label);
    addToPage(kind, label);
}

void NewTracksDialog::buildKomitesPage()
{
    constexpr auto page = NewTracksRequest::Kind::komitesPlayer;

    komitesActionBtn.onClick = [this] {
        if (komitesStatus.engine.state == komites::KomitesEngineService::State::notSetUp) {
            if (options.onOpenKomitesSettings)
                options.onOpenKomitesSettings();
        } else if (options.onStartKomitesEngine) {
            options.onStartKomitesEngine();
            refreshKomitesEngineStatus();
        }
    };
    addChildComponent(komitesActionBtn);

    komitesPicker.onChoose = [this](const juce::String& id) { selectKomitesPreset(id); };
    addToPage(page, komitesPicker);

    addCaption(page, komitesPromptLabel, "What should it play?");
    komitesStyleEditor.setMultiLine(false);
    komitesStyleEditor.onTextChange = [this] {
        request.komitesStylePrompt = komitesStyleEditor.getText();
        updateCreateState();
    };
    komitesStyleEditor.onReturnKey = [this] { accept(); };
    addToPage(page, komitesStyleEditor);

    addCaption(page, komitesRoleLabel, "Its part");
    komitesRoleBox.setTitle("Its part");
    komitesRoleBox.addItemList(labelsOf(kKomitesRoles), 1);
    komitesRoleBox.onChange = [this] { request.komitesRole = kKomitesRoles[juce::jmax(0, komitesRoleBox.getSelectedItemIndex())].id; };
    addToPage(page, komitesRoleBox);

    addCaption(page, komitesListenLabel, "What does it hear?");
    komitesListenBox.addItem("Everything else", 1);
    komitesListenBox.addItem("My inputs only", 2);
    komitesListenBox.addItem("Recorded tracks", 3);
    komitesListenBox.addItem("Nothing", 4);
    komitesListenBox.setSelectedId(1, juce::dontSendNotification);
    komitesListenBox.onChange = [this] {
        request.komitesListenPreset = juce::jlimit(0, 3, komitesListenBox.getSelectedId() - 1);

        // A part is written to what is recorded. Your inputs can only be followed live.
        if (request.komitesListenPreset == 1)
            komitesStartSegments->select(1, true);
    };
    addToPage(page, komitesListenBox);

    addCaption(page, komitesStartLabel, "It starts by");
    komitesStartSegments = std::make_unique<SegmentControl>(laf, juce::StringArray { "Writing its part", "Playing live" },
                                                           nextRadioGroupId());
    komitesStartSegments->select(request.komitesStartLive ? 1 : 0, false);
    komitesStartSegments->onChange = [this](int index) { request.komitesStartLive = index == 1; };
    addToPage(page, *komitesStartSegments);

    komitesOpenToggle.setToggleState(request.openKomitesEditor, juce::dontSendNotification);
    komitesOpenToggle.onClick = [this] { request.openKomitesEditor = komitesOpenToggle.getToggleState(); };
    addToPage(page, komitesOpenToggle);

    addToPage(page, drumsAndBassButton);

    for (const auto& group : komites::ui::presetGroups())
        if (group.family == "Bass" && ! group.presets.isEmpty())
            selectKomitesPreset(group.presets.getFirst()->id);
}

bool NewTracksDialog::selectKomitesPreset(const juce::String& presetId)
{
    const auto* preset = komites::KomitesPresets::find(presetId);
    if (preset == nullptr || ! komitesPicker.choose(presetId))
        return false;

    request.komitesPresetId = presetId;
    request.komitesStylePrompt = preset->prompt;
    request.komitesRole = preset->role;
    komitesStyleEditor.setText(request.komitesStylePrompt, juce::dontSendNotification);
    komitesRoleBox.setSelectedItemIndex(indexOfId(kKomitesRoles, request.komitesRole, static_cast<int>(std::size(kKomitesRoles)) - 1),
                                        juce::dontSendNotification);
    updateCreateState();
    return true;
}

void NewTracksDialog::buildInstrumentPage()
{
    constexpr auto page = NewTracksRequest::Kind::instrument;

    if (! options.sounds.empty())
        request.patchId = options.sounds.front().id;
    soundPicker.addSearch("Search the instruments");
    soundPicker.setChoices(options.sounds);
    soundPicker.choose(request.patchId);
    soundPicker.onChoose = [this](const juce::String& id) { request.patchId = id; };
    addToPage(page, soundPicker);

    addCaption(page, trackCountLabel, "How many");
    trackCountValue.setJustificationType(juce::Justification::centred);
    trackCountValue.setMinimumHorizontalScale(1.0f);
    addToPage(page, trackCountValue);

    trackCountDown.setConnectedEdges(juce::Button::ConnectedOnRight);
    trackCountDown.setTooltip("One fewer track");
    trackCountDown.onClick = [this] { setTrackCount(request.trackCount - 1); };
    addToPage(page, trackCountDown);

    trackCountUp.setConnectedEdges(juce::Button::ConnectedOnLeft);
    trackCountUp.setTooltip("One more track");
    trackCountUp.onClick = [this] { setTrackCount(request.trackCount + 1); };
    addToPage(page, trackCountUp);
    setTrackCount(1);
}

void NewTracksDialog::buildAudioPage()
{
    constexpr auto page = NewTracksRequest::Kind::audio;

    addCaption(page, inputLabel, "Input");
    for (int i = 0; i < static_cast<int>(options.inputs.size()); ++i)
        inputBox.addItem(options.inputs[static_cast<std::size_t>(i)].name, i + 1);
    if (options.inputs.empty())
        inputBox.setTextWhenNoChoicesAvailable("No inputs");
    inputBox.setEnabled(! options.inputs.empty());
    inputBox.setSelectedId(options.inputs.empty() ? 0 : 1, juce::dontSendNotification);
    inputBox.onChange = [this] {
        const int index = inputBox.getSelectedId() - 1;
        if (! juce::isPositiveAndBelow(index, static_cast<int>(options.inputs.size())))
            return;
        request.inputChannel = options.inputs[static_cast<std::size_t>(index)].channel;
        request.stereoInput = options.inputs[static_cast<std::size_t>(index)].stereo;
    };
    addToPage(page, inputBox);

    recordToggle.setToggleState(request.recordEnable, juce::dontSendNotification);
    recordToggle.onClick = [this] { request.recordEnable = recordToggle.getToggleState(); };
    addToPage(page, recordToggle);

    monitorToggle.onClick = [this] { request.inputMonitoring = monitorToggle.getToggleState(); };
    addToPage(page, monitorToggle);

    addCaption(page, voiceLabel, "Effects");
    std::vector<CardChoice> effects { { {}, {}, "No effects", "Just what the microphone hears" } };
    effects.insert(effects.end(), options.voiceEffects.begin(), options.voiceEffects.end());
    voicePicker.setChoices(std::move(effects));
    voicePicker.choose({});
    voicePicker.onChoose = [this](const juce::String& id) { request.audioPatchId = id; };
    addToPage(page, voicePicker);
}

void NewTracksDialog::buildBusPage()
{
    constexpr auto page = NewTracksRequest::Kind::bus;

    addCaption(page, busSourceLabel, "Gets sound from");
    request.busSource = kBusSources[0].id;
    busSourceSegments = std::make_unique<SegmentControl>(laf, labelsOf(kBusSources), nextRadioGroupId());
    busSourceSegments->onChange = [this](int index) { request.busSource = kBusSources[index].id; };
    addToPage(page, *busSourceSegments);

    addCaption(page, busEffectLabel, "Effect");
    busPicker.setChoices({ { "room", {}, "Room", "A studio room, for anything" },
                           { "plate", {}, "Plate", "Bright and long, for voices" },
                           { "delay", {}, "Tape delay", "Echoes in time with the song" },
                           { {}, {}, "Empty", "Add your own effects later" } });
    request.busEffect = "room";
    busPicker.choose(request.busEffect);
    busPicker.onChoose = [this](const juce::String& id) { request.busEffect = id; };
    addToPage(page, busPicker);
}

//==============================================================================
void NewTracksDialog::timerCallback()
{
    if (request.kind == NewTracksRequest::Kind::komitesPlayer)
        refreshKomitesEngineStatus();
}

void NewTracksDialog::refreshKomitesEngineStatus()
{
    using State = komites::KomitesEngineService::State;

    hasKomitesStatus = options.getKomitesStatus != nullptr;
    if (hasKomitesStatus)
        komitesStatus = options.getKomitesStatus();

    const auto state = komitesStatus.engine.state;
    const bool needsSettings = state == State::notSetUp;
    const bool failed = state == State::stopped && komitesStatus.engine.message.isNotEmpty();
    komitesActionBtn.setButtonText(needsSettings ? "Settings..." : failed ? "Try again" : "Start Magenta");
    komitesActionBtn.setEnabled(needsSettings ? options.onOpenKomitesSettings != nullptr
                                              : options.onStartKomitesEngine != nullptr);
    komitesActionBtn.setVisible(hasKomitesStatus && request.kind == NewTracksRequest::Kind::komitesPlayer
                                && (needsSettings || state == State::stopped));
    repaint(komitesBannerBounds);
}

void NewTracksDialog::setKind(NewTracksRequest::Kind kind)
{
    request.kind = kind;

    for (std::size_t i = 0; i < kindCards.size(); ++i)
        kindCards[i]->setCardSelected(kindCardKinds[i] == kind);

    for (std::size_t i = 0; i < pages.size(); ++i)
        for (auto* component : pages[i])
            component->setVisible(i == static_cast<std::size_t>(kind));

    switch (kind) {
        case NewTracksRequest::Kind::komitesPlayer: createButton->setButtonText("Add player"); break;
        case NewTracksRequest::Kind::instrument: createButton->setButtonText("Add instrument"); break;
        case NewTracksRequest::Kind::audio: createButton->setButtonText("Add audio track"); break;
        case NewTracksRequest::Kind::bus: createButton->setButtonText("Add bus"); break;
    }

    refreshKomitesEngineStatus();
    updateCreateState();
    applyThemeColours();
    resized();
    repaint();
}

void NewTracksDialog::updateCreateState()
{
    createButton->setEnabled(isCreateEnabledForTest());
}

bool NewTracksDialog::isCreateEnabledForTest() const
{
    return request.kind != NewTracksRequest::Kind::komitesPlayer
           || komites::KomitesPresets::find(request.komitesPresetId) != nullptr
           || request.komitesStylePrompt.trim().isNotEmpty();
}

void NewTracksDialog::setTrackCount(int count)
{
    request.trackCount = juce::jlimit(1, kMaxTrackCount, count);
    trackCountValue.setText(juce::String(request.trackCount), juce::dontSendNotification);
    trackCountDown.setEnabled(request.trackCount > 1);
    trackCountUp.setEnabled(request.trackCount < kMaxTrackCount);
}

void NewTracksDialog::focusPicker()
{
    for (auto* picker : { &komitesPicker.getCards(), &soundPicker, &voicePicker, &busPicker })
        if (picker->isShowing())
            picker->grabKeyboardFocus();
}

//==============================================================================
void NewTracksDialog::accept() { accept(request); }

void NewTracksDialog::accept(const NewTracksRequest& chosen)
{
    if (! isCreateEnabledForTest())
        return;

    if (onAccept)
        onAccept(chosen);

    dismissContainingWindow();
}

void NewTracksDialog::dismissContainingWindow()
{
    if (auto* window = dynamic_cast<NewTracksSheetWindow*>(findParentComponentOfClass<juce::DialogWindow>()))
        window->dismiss();
}

NewTracksRequest::Kind NewTracksDialog::getKindCardKindForTest(int cardIndex) const
{
    return kindCardKinds[static_cast<std::size_t>(juce::jlimit(0, kKindCardCount - 1, cardIndex))];
}

bool NewTracksDialog::isKindCardSelectedForTest(int cardIndex) const
{
    return juce::isPositiveAndBelow(cardIndex, kKindCardCount)
           && kindCards[static_cast<std::size_t>(cardIndex)]->isCardSelected();
}

juce::StringArray NewTracksDialog::getKindCardTitleLinesForTest(int cardIndex) const
{
    return juce::isPositiveAndBelow(cardIndex, kKindCardCount)
               ? kindCards[static_cast<std::size_t>(cardIndex)]->getTitleLines()
               : juce::StringArray();
}

void NewTracksDialog::selectKindCardForTest(int cardIndex)
{
    if (juce::isPositiveAndBelow(cardIndex, kKindCardCount))
        kindCards[static_cast<std::size_t>(cardIndex)]->onClick();
}

//==============================================================================
void NewTracksDialog::lookAndFeelChanged()
{
    if (createButton != nullptr)
        applyThemeColours();
    repaint();
}

void NewTracksDialog::applyThemeColours()
{
    const auto& t = laf.theme();

    for (auto* label : captions) {
        label->setFont(laf.makeFont(norma::core::text::label));
        label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
    }
    trackCountValue.setFont(laf.makeFont(norma::core::text::label));
    trackCountValue.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_primary));

    komitesStyleEditor.setFont(laf.makeFont(norma::core::text::label));
    NormaLookAndFeel::makeField(komitesStyleEditor);
    komitesStyleEditor.setColour(juce::TextEditor::textColourId, NormaLookAndFeel::colour(t.text_primary));
    komitesStyleEditor.setTextToShowWhenEmpty("For example: warm upright bass, laid back",
                                              NormaLookAndFeel::colour(t.text_tertiary));

    for (auto* toggle : { &monitorToggle, &recordToggle, &komitesOpenToggle })
        toggle->setColour(juce::ToggleButton::textColourId, NormaLookAndFeel::colour(t.text_secondary));

    for (auto* box : { &inputBox, &komitesListenBox }) {
        box->setColour(juce::ComboBox::textColourId, NormaLookAndFeel::colour(t.text_primary));
        box->setColour(juce::ComboBox::backgroundColourId, NormaLookAndFeel::colour(t.surface_raised));
        box->setColour(juce::ComboBox::outlineColourId, NormaLookAndFeel::colour(t.line_divider));
    }

    for (auto* button : { &trackCountDown, &trackCountUp, &cancelButton, &drumsAndBassButton, &komitesActionBtn }) {
        button->setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(t.surface_raised));
        button->setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_secondary));
    }

    // Magenta for a Magenta player, cyan for every track the user plays.
    const bool isPlayer = request.kind == NewTracksRequest::Kind::komitesPlayer;
    createButton->setColour(juce::TextButton::buttonColourId,
                            NormaLookAndFeel::colour(isPlayer ? laf.daw().ai_fill : t.accent_fill));
    createButton->setColour(juce::TextButton::textColourOffId,
                            NormaLookAndFeel::colour(isPlayer ? laf.daw().ai_onFill : t.accent_onFill));

    busSourceSegments->applyThemeColours();
}

//==============================================================================
void NewTracksDialog::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    const auto bounds = getLocalBounds().toFloat().reduced(norma::core::border::width * 0.5f);

    g.setColour(NormaLookAndFeel::colour(t.surface_chrome));
    g.fillRoundedRectangle(bounds, norma::core::radius::md);
    g.setColour(NormaLookAndFeel::colour(t.line_edge));
    g.drawRoundedRectangle(bounds, norma::core::radius::md, norma::core::border::width);

    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::title));
    text_fit::drawSingleLine(g, "New track", titleBounds, juce::Justification::centredLeft);

    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::label));
    text_fit::drawSingleLine(g, "Who or what plays on it?", subtitleBounds, juce::Justification::centredLeft);
    text_fit::drawSingleLine(g, "Enter adds it, Esc closes", hintBounds, juce::Justification::centredLeft);

    if (request.kind == NewTracksRequest::Kind::komitesPlayer)
        paintKomitesBanner(g);
}

void NewTracksDialog::paintKomitesBanner(juce::Graphics& g)
{
    using State = komites::KomitesEngineService::State;

    const auto& t = laf.theme();
    const auto& status = komitesStatus.engine;
    const auto area = komitesBannerBounds.toFloat().reduced(norma::core::border::width * 0.5f);
    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRoundedRectangle(area, norma::core::radius::sm);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.drawRoundedRectangle(area, norma::core::radius::sm, norma::core::border::width);

    const auto sep = juce::String::fromUTF8(" \xC2\xB7 ");
    auto dot = t.status_idle;
    juce::String text = "Magenta is not available";
    float progress = -1.0f;

    if (hasKomitesStatus) {
        const int free = std::max(0, komitesStatus.maxVoices - komitesStatus.activeVoices);
        switch (status.state) {
            case State::ready:
                dot = laf.daw().ai_text;
                text = "Magenta is ready" + sep
                       + (free == 0   ? juce::String("no more players can play live")
                          : free == 1 ? juce::String("one more player can play live")
                                      : juce::String(free) + " players can play live");
                break;
            case State::starting:
                dot = t.status_working;
                progress = juce::jlimit(0.0f, 1.0f, status.progress);
                text = "Magenta is starting, " + juce::String(juce::roundToInt(progress * 100.0f)) + "%";
                break;
            case State::restarting:
                dot = t.status_working;
                text = "Magenta starts again in "
                       + juce::String(std::max(0, juce::roundToInt(status.retryInSeconds))) + " s";
                break;
            case State::notSetUp:
                dot = t.status_blocked;
                text = "Magenta isn't set up yet" + (status.message.isNotEmpty() ? sep + status.message : juce::String());
                break;
            case State::stopped:
                dot = status.message.isNotEmpty() ? t.status_failed : t.status_idle;
                text = status.message.isNotEmpty() ? "Magenta stopped: " + komites::ui::shortReason(status.message)
                                                   : "Magenta is off" + sep + "it starts when you add a player";
                break;
        }
    }

    auto inner = komitesBannerBounds.reduced(px(norma::core::space::s8), 0);
    if (komitesActionBtn.isVisible())
        inner.removeFromRight(komitesActionBtn.getWidth() + px(norma::core::space::s8));

    const float side = norma::core::space::s8;
    const auto dotArea = inner.removeFromLeft(px(side + norma::core::space::s4)).toFloat();
    g.setColour(NormaLookAndFeel::colour(dot));
    g.fillEllipse(dotArea.getX(), dotArea.getCentreY() - side * 0.5f, side, side);

    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    g.setFont(laf.makeFont(norma::core::text::label));
    text_fit::drawSingleLine(g, text, inner, juce::Justification::centredLeft);

    if (progress >= 0.0f) {
        auto track = area.reduced(norma::core::space::s4, norma::core::border::width).removeFromBottom(norma::core::space::s2);
        g.setColour(NormaLookAndFeel::colour(t.surface_raised));
        g.fillRect(track);
        g.setColour(NormaLookAndFeel::colour(t.status_working));
        g.fillRect(track.withWidth(track.getWidth() * progress));
    }
}

//==============================================================================
void NewTracksDialog::resized()
{
    if (createButton == nullptr)
        return;

    const int gap = px(norma::core::space::s8);
    auto area = getLocalBounds().reduced(px(norma::core::space::s16));
    titleBounds = area.removeFromTop(px(norma::core::text::title.lineHeight));
    subtitleBounds = area.removeFromTop(px(norma::core::text::label.lineHeight));
    area.removeFromTop(px(norma::core::space::s12));

    auto cards = area.removeFromTop(kCardHeight);
    const int cardWidth = (cards.getWidth() - gap * (kKindCardCount - 1)) / kKindCardCount;
    for (auto& card : kindCards) {
        card->setBounds(cards.removeFromLeft(cardWidth));
        cards.removeFromLeft(gap);
    }
    area.removeFromTop(px(norma::core::space::s16));

    auto footer = area.removeFromBottom(px(norma::core::size::controlLg));
    area.removeFromBottom(px(norma::core::space::s16));
    createButton->setBounds(footer.removeFromRight(px(norma::core::space::s48 * 3.0f)));
    footer.removeFromRight(gap);
    if (request.kind == NewTracksRequest::Kind::komitesPlayer) {
        drumsAndBassButton.setBounds(footer.removeFromRight(px(norma::core::space::s48 * 4.0f)));
        footer.removeFromRight(gap);
    }
    cancelButton.setBounds(footer.removeFromRight(px(norma::core::space::s48 * 2.0f)));
    hintBounds = footer;

    layoutKomitesPage(area);
    layoutInstrumentPage(area);
    layoutAudioPage(area);
    layoutBusPage(area);
}

void NewTracksDialog::layoutKomitesPage(juce::Rectangle<int> area)
{
    const int gap = px(norma::core::space::s8);
    const int row = px(norma::core::size::controlMd);

    komitesBannerBounds = area.removeFromTop(row);
    komitesActionBtn.setBounds(komitesBannerBounds.reduced(px(norma::core::space::s2))
                                   .removeFromRight(px(norma::core::space::s48 * 2.0f)));
    area.removeFromTop(gap);

    auto toggles = area.removeFromBottom(row);
    komitesStartLabel.setBounds(toggles.removeFromLeft(laf.fittedWidth(komitesStartLabel)));
    komitesStartSegments->setBounds(toggles.removeFromLeft(px(norma::core::space::s48 * 5.0f)));
    toggles.removeFromLeft(px(norma::core::space::s16));
    komitesOpenToggle.setBounds(toggles.removeFromLeft(px(norma::core::space::s48 * 3.0f)));
    area.removeFromBottom(gap);

    auto routing = area.removeFromBottom(row);
    komitesRoleLabel.setBounds(routing.removeFromLeft(laf.fittedWidth(komitesRoleLabel)));
    komitesRoleBox.setBounds(routing.removeFromLeft(px(norma::core::space::s48 * 5.0f)));
    routing.removeFromLeft(px(norma::core::space::s16));
    komitesListenLabel.setBounds(routing.removeFromLeft(laf.fittedWidth(komitesListenLabel)));
    komitesListenBox.setBounds(routing);
    area.removeFromBottom(gap);

    auto prompt = area.removeFromBottom(row);
    komitesPromptLabel.setBounds(prompt.removeFromLeft(laf.fittedWidth(komitesPromptLabel)));
    komitesStyleEditor.setBounds(prompt);
    area.removeFromBottom(gap);

    komitesPicker.setBounds(area);
}

void NewTracksDialog::layoutInstrumentPage(juce::Rectangle<int> area)
{
    const int side = px(norma::core::size::controlMd);
    auto count = area.removeFromBottom(side);
    trackCountLabel.setBounds(count.removeFromLeft(laf.fittedWidth(trackCountLabel)));
    trackCountDown.setBounds(count.removeFromLeft(side));
    trackCountValue.setBounds(count.removeFromLeft(px(norma::core::space::s32)));
    trackCountUp.setBounds(count.removeFromLeft(side));
    area.removeFromBottom(px(norma::core::space::s8));
    soundPicker.setBounds(area);
}

void NewTracksDialog::layoutAudioPage(juce::Rectangle<int> area)
{
    auto input = area.removeFromTop(px(norma::core::size::controlMd));
    inputLabel.setBounds(input.removeFromLeft(laf.fittedWidth(inputLabel)));
    inputBox.setBounds(input.removeFromLeft(px(norma::core::space::s48 * 4.0f)));
    input.removeFromLeft(px(norma::core::space::s16));
    recordToggle.setBounds(input.removeFromLeft(px(norma::core::space::s48 * 3.0f)));
    monitorToggle.setBounds(input);
    area.removeFromTop(px(norma::core::space::s12));

    voiceLabel.setBounds(area.removeFromTop(px(norma::core::text::label.lineHeight)));
    area.removeFromTop(px(norma::core::space::s6));
    voicePicker.setBounds(area);
}

void NewTracksDialog::layoutBusPage(juce::Rectangle<int> area)
{
    auto source = area.removeFromTop(px(norma::core::size::controlMd));
    busSourceLabel.setBounds(source.removeFromLeft(laf.fittedWidth(busSourceLabel)));
    busSourceSegments->setBounds(source.removeFromLeft(px(norma::core::space::s48 * 8.0f)));
    area.removeFromTop(px(norma::core::space::s12));

    busEffectLabel.setBounds(area.removeFromTop(px(norma::core::text::label.lineHeight)));
    area.removeFromTop(px(norma::core::space::s6));
    busPicker.setBounds(area);
}

} // namespace kantus
