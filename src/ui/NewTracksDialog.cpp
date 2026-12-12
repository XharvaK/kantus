#include "ui/NewTracksDialog.h"

#include "ui/KantusIcons.h"
#include "ui/KomitesUiModel.h"
#include "ui/TextFit.h"

#include <cmath>
#include <cstdint>
#include <iterator>

namespace kantus {
namespace {

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

// The sheet geometry fixed by the brief, expressed on the Norma 8 point grid.
constexpr int kSheetWidth = static_cast<int>(norma::core::space::s32 * 20.0f);   // 640
constexpr int kSheetHeight = static_cast<int>(norma::core::space::s20 * 21.0f);  // 420
constexpr int kCardWidth = static_cast<int>(norma::core::space::s8 * 17.0f);     // 136
constexpr int kCardHeight = static_cast<int>(norma::core::space::s48 * 2.0f);    // 96

constexpr int kKindCardCount = 4;
constexpr int kMinTrackCount = 1;
constexpr int kMaxTrackCount = 16;
// Komites preset picker: a 28 px preset row, with a small-caps family header above the first.
constexpr int kPresetRowHeight = static_cast<int>(norma::core::space::s24 + norma::core::space::s4);

/** The three audio input patches the sheet offers. The request carries the id. */
struct AudioPatchSpec {
    const char* name;
    const char* id;
};

constexpr AudioPatchSpec kAudioPatches[] = {
    { "Dry", "dry" },
    { "Broadcast Dynamic Vocal", "broadcast" },
    { "Clean Guitar", "cleanGuitar" },
};

/** The Aux / Bus source choices. The request carries the id. */
struct BusSourceSpec {
    const char* name;
    const char* id;
};

constexpr BusSourceSpec kBusSources[] = {
    { "Selected Tracks", "selected" },
    { "All Tracks", "all" },
    { "None", "none" },
};

constexpr int kAudioPatchCount = static_cast<int>(std::size(kAudioPatches));
constexpr int kBusSourceCount = static_cast<int>(std::size(kBusSources));

/** Radio groups must differ per segmented control so the buttons never steal each other's state. */
int nextRadioGroupId() noexcept
{
    static int next = 200;
    return ++next;
}

int indexOfId(const juce::StringArray& ids, const juce::String& id)
{
    for (int i = 0; i < ids.size(); ++i)
        if (ids[i] == id)
            return i;

    return -1;
}

juce::String idAt(const juce::StringArray& ids, int index)
{
    return juce::isPositiveAndBelow(index, ids.size()) ? ids[index] : juce::String();
}

int indexOfAudioPatch(const juce::String& id)
{
    for (int i = 0; i < kAudioPatchCount; ++i)
        if (id == kAudioPatches[i].id)
            return i;

    return 0;
}

int indexOfBusSource(const juce::String& id)
{
    for (int i = 0; i < kBusSourceCount; ++i)
        if (id == kBusSources[i].id)
            return i;

    return 0;
}

/** Adds a combo's items from a display list and selects the entry that matches id. */
void fillCombo(juce::ComboBox& box,
               const juce::StringArray& names,
               const juce::StringArray& ids,
               const juce::String& selectedId,
               const juce::String& emptyText)
{
    box.clear(juce::dontSendNotification);

    if (names.isEmpty()) {
        box.addItem(emptyText, 1);
        box.setSelectedId(1, juce::dontSendNotification);
        box.setEnabled(false);
        return;
    }

    for (int i = 0; i < names.size(); ++i)
        box.addItem(names[i], i + 1);

    const int index = indexOfId(ids, selectedId);
    box.setSelectedId(juce::isPositiveAndBelow(index, names.size()) ? index + 1 : 1,
                      juce::dontSendNotification);
}

} // namespace

//==============================================================================
/** One of the four track kind cards. Selected cards carry an accent_fill frame. */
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

    void applyThemeColoursChanged() { repaint(); }

protected:
    void paintButton(juce::Graphics& g,
                     bool shouldDrawButtonAsHighlighted,
                     bool shouldDrawButtonAsDown) override
    {
        const auto& t = laf.theme();
        const auto bounds = getLocalBounds().toFloat().reduced(norma::core::border::width * 0.5f);
        const float radius = norma::core::radius::md;

        g.setColour(NormaLookAndFeel::colour(t.surface_raised));
        g.fillRoundedRectangle(bounds, radius);

        if (isCardSelected()) {
            // Selected: surface_raised under an accent_fill frame, exactly as the sheet reads.
        } else if (shouldDrawButtonAsDown) {
            g.setColour(NormaLookAndFeel::colour(t.state_selected));
            g.fillRoundedRectangle(bounds, radius);
        } else if (shouldDrawButtonAsHighlighted || isMouseOverOrDragging()) {
            g.setColour(NormaLookAndFeel::colour(t.state_hover));
            g.fillRoundedRectangle(bounds, radius);
        }

        g.setColour(NormaLookAndFeel::colour(isCardSelected() ? t.accent_fill : t.line_edge));
        g.drawRoundedRectangle(bounds, radius, norma::core::border::width);

        if (hasKeyboardFocus(true)) {
            g.setColour(NormaLookAndFeel::colour(t.line_ring));
            g.drawRoundedRectangle(bounds.reduced(norma::core::focus::offset), radius,
                                   norma::core::focus::width);
        }

        const float pad = norma::core::space::s16;
        const float badgeSide = norma::core::space::s24;
        const auto badge = juce::Rectangle<float>(bounds.getX() + pad,
                                                  bounds.getY() + norma::core::space::s12,
                                                  badgeSide, badgeSide);
        g.setColour(NormaLookAndFeel::colour(laf.daw().*colourToken));
        g.fillRoundedRectangle(badge, norma::core::radius::sm);

        const auto iconArea = badge.reduced(norma::core::space::s6);
        g.setColour(NormaLookAndFeel::colour(t.accent_onFill));
        g.fillPath(makeKantusIconPath(icon, iconArea));

        const float textWidth = bounds.getWidth() - pad * 2.0f;
        const auto titleArea = juce::Rectangle<float>(bounds.getX() + pad,
                                                      badge.getBottom() + norma::core::space::s6,
                                                      textWidth,
                                                      norma::core::text::strong.lineHeight);
        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.setFont(laf.makeFont(norma::core::text::strong));
        text_fit::drawSingleLine(g, title, titleArea.toNearestInt(),
                                 juce::Justification::centredLeft);

        const auto subtitleArea = juce::Rectangle<float>(titleArea.getX(),
                                                         titleArea.getBottom(),
                                                         textWidth,
                                                         norma::core::text::meta.lineHeight);
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::meta));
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
/** The Komites preset list: families as small-caps headers, then one 28 px row per preset.
    Arrow keys move between presets and skip the headers; the whole list is one Tab stop. */
class NewTracksDialog::PresetPicker final : public juce::Component {
public:
    explicit PresetPicker(NewTracksDialog& dialogRef) : dialog(dialogRef)
    {
        setWantsKeyboardFocus(true);

        for (const auto& group : komites::ui::presetGroups()) {
            familyHeaders.add(group.family);

            Row header;
            header.family = group.family;
            header.familyHeader = true;
            rows.add(header);

            for (auto* preset : group.presets) {
                Row row;
                row.family = group.family;
                row.preset = preset;
                rows.add(row);
            }
        }
    }

    void paint(juce::Graphics& g) override
    {
        const auto& t = dialog.laf.theme();
        g.fillAll(NormaLookAndFeel::colour(t.surface_sunken));

        const int firstRow = scrollPixels / kPresetRowHeight;
        const int lastRow = juce::jmin(rows.size() - 1,
                                       (scrollPixels + getHeight()) / kPresetRowHeight);

        for (int i = juce::jmax(0, firstRow); i <= lastRow; ++i) {
            const auto& row = rows.getReference(i);
            auto rect = juce::Rectangle<int>(0, i * kPresetRowHeight - scrollPixels,
                                             getWidth(), kPresetRowHeight);

            if (row.familyHeader) {
                g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
                g.setFont(dialog.laf.makeFont(norma::core::text::meta));
                text_fit::drawSingleLine(g, row.family.toUpperCase(),
                                         rect.reduced(px(norma::core::space::s8), 0),
                                         juce::Justification::centredLeft);
                continue;
            }

            if (i == selectedRow) {
                g.setColour(NormaLookAndFeel::colour(t.surface_raised));
                g.fillRect(rect);
                g.setColour(NormaLookAndFeel::colour(t.accent_fill));
                g.fillRect(rect.getX(), rect.getY(), px(norma::core::border::width), rect.getHeight());
            }

            g.setColour(NormaLookAndFeel::colour(i == selectedRow ? t.text_primary : t.text_secondary));
            g.setFont(dialog.laf.makeFont(norma::core::text::label));
            text_fit::drawSingleLine(g, juce::String(row.preset->label),
                                     rect.reduced(px(norma::core::space::s8), 0),
                                     juce::Justification::centredLeft, true);
        }

        if (hasKeyboardFocus(true)) {
            g.setColour(NormaLookAndFeel::colour(t.accent_fill));
            g.drawRect(getLocalBounds(), px(norma::core::focus::width));
        }
    }

    void resized() override
    {
        scrollPixels = juce::jlimit(0, maxScroll(), scrollPixels);
        ensureSelectionVisible();
    }

    bool keyPressed(const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::upKey || key == juce::KeyPress::downKey) {
            moveSelection(key == juce::KeyPress::upKey ? -1 : 1);
            return true;
        }

        return false;
    }

    void mouseDown(const juce::MouseEvent& event) override
    {
        grabKeyboardFocus();
        const int row = rowAtY(event.y);

        if (juce::isPositiveAndBelow(row, rows.size()) && rows[row].preset != nullptr)
            setSelectedRow(row, true);
    }

    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel) override
    {
        const int step = juce::roundToInt(-wheel.deltaY * static_cast<float>(kPresetRowHeight * 2));
        scrollBy(step);
    }

    int getRowForPreset(const juce::String& presetId) const
    {
        for (int i = 0; i < rows.size(); ++i)
            if (rows[i].preset != nullptr && presetId == rows[i].preset->id)
                return i;

        return -1;
    }

    bool selectPreset(const juce::String& presetId)
    {
        const int row = getRowForPreset(presetId);

        if (row < 0)
            return false;

        setSelectedRow(row, false);
        return true;
    }

    juce::StringArray familyHeaders;

private:
    struct Row {
        juce::String family;
        const komites::KomitesPreset* preset = nullptr;
        bool familyHeader = false;
    };

    int contentHeight() const noexcept { return rows.size() * kPresetRowHeight; }
    int maxScroll() const noexcept { return juce::jmax(0, contentHeight() - getHeight()); }

    int rowAtY(int y) const noexcept
    {
        const int row = (y + scrollPixels) / kPresetRowHeight;
        return juce::isPositiveAndBelow(row, rows.size()) ? row : -1;
    }

    void scrollBy(int delta)
    {
        const int next = juce::jlimit(0, maxScroll(), scrollPixels + delta);

        if (next != scrollPixels) {
            scrollPixels = next;
            repaint();
        }
    }

    void ensureSelectionVisible()
    {
        if (selectedRow < 0 || getHeight() <= 0)
            return;

        const int top = selectedRow * kPresetRowHeight;

        if (top < scrollPixels)
            scrollBy(top - scrollPixels);
        else if (top + kPresetRowHeight > scrollPixels + getHeight())
            scrollBy(top + kPresetRowHeight - scrollPixels - getHeight());
    }

    void setSelectedRow(int row, bool notify)
    {
        selectedRow = row;
        ensureSelectionVisible();
        repaint();

        if (notify && juce::isPositiveAndBelow(row, rows.size()))
            if (const auto* preset = rows[row].preset)
                dialog.selectKomitesPreset(preset->id, false);
    }

    void moveSelection(int delta)
    {
        int row = selectedRow < 0 ? (delta > 0 ? 0 : rows.size() - 1) : selectedRow;

        for (row += delta; row >= 0 && row < rows.size(); row += delta) {
            if (rows[row].preset != nullptr) {
                setSelectedRow(row, true);
                return;
            }
        }
    }

    juce::Array<Row> rows;
    int selectedRow = -1;
    int scrollPixels = 0;
    NewTracksDialog& dialog;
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
        const int pad = px(norma::core::space::s16);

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

        if (count > 5) {
            const int gapY = px(norma::core::space::s4);
            const int rowH = std::max(1, (getHeight() - gapY) / 2);
            const int topCount = (count + 1) / 2;
            layoutRow(0, topCount, 0, rowH);
            layoutRow(topCount, count, rowH + gapY, std::max(1, getHeight() - (rowH + gapY)));
        } else {
            layoutRow(0, count, 0, getHeight());
        }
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
/** The sheet's primary action: solid_fill with solid_onFill text, quiet when disabled. */
class NewTracksDialog::PrimaryButton final : public juce::TextButton {
public:
    PrimaryButton(NormaLookAndFeel& lookAndFeel, const juce::String& text)
        : juce::TextButton(text),
          laf(lookAndFeel)
    {
        setWantsKeyboardFocus(true);
    }

    void paintButton(juce::Graphics& g,
                     bool shouldDrawButtonAsHighlighted,
                     bool shouldDrawButtonAsDown) override
    {
        const auto& t = laf.theme();
        const auto bounds = getLocalBounds().toFloat().reduced(norma::core::border::width * 0.5f);
        const float radius = norma::core::radius::sm;
        const bool enabled = isEnabled();

        g.setColour(NormaLookAndFeel::colour(enabled ? t.solid_fill : t.surface_chrome));
        g.fillRoundedRectangle(bounds, radius);

        if (enabled) {
            if (shouldDrawButtonAsDown) {
                g.setColour(NormaLookAndFeel::colour(t.state_selected));
                g.fillRoundedRectangle(bounds, radius);
            } else if (shouldDrawButtonAsHighlighted || isMouseOverOrDragging()) {
                g.setColour(NormaLookAndFeel::colour(t.state_hover));
                g.fillRoundedRectangle(bounds, radius);
            }
        }

        const bool focused = hasKeyboardFocus(true);
        g.setColour(NormaLookAndFeel::colour(focused ? t.line_ring : t.line_edge));
        g.drawRoundedRectangle(bounds, radius,
                               focused ? norma::core::focus::width : norma::core::border::width);

        g.setColour(NormaLookAndFeel::colour(enabled ? t.solid_onFill : t.text_disabled));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawFittedText(getButtonText(),
                         getLocalBounds().reduced(px(norma::core::space::s6), 0),
                         juce::Justification::centred, 1);
    }

private:
    NormaLookAndFeel& laf;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PrimaryButton)
};

//==============================================================================
/** The modal card the sheet lives in. It owns the sheet and deletes itself once dismissed. */
class NewTracksSheetWindow final : public juce::DialogWindow {
public:
    NewTracksSheetWindow(juce::Colour background,
                         std::unique_ptr<NewTracksDialog> content,
                         juce::Component* centreAround)
        : juce::DialogWindow("New Tracks", background, true, true)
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

        // The sheet's own buttons are still on the stack while this runs, so free the window once
        // the message returns.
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
      onAccept(std::move(acceptCallback))
{
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);

    request.regionBars = 8;
    request.loopWithCycle = true;
    request.openSessionPlayerEditor = true;
    request.openKomitesEditor = true;
    request.trackCount = kMinTrackCount;
    request.inputChannel = 1;
    request.stereoInput = false;
    request.inputMonitoring = false;
    request.recordEnable = false;

    buildKindCards();
    buildSessionPlayerPage();
    buildKomitesPage();
    buildInstrumentPage();
    buildAudioPage();
    buildBusPage();

    createButton = std::make_unique<PrimaryButton>(laf, "Create");
    createButton->onClick = [this] { accept(); };
    createButton->addShortcut(juce::KeyPress(juce::KeyPress::returnKey));
    addAndMakeVisible(*createButton);

    cancelButton.setWantsKeyboardFocus(true);
    cancelButton.onClick = [this] { cancel(); };
    cancelButton.addShortcut(juce::KeyPress(juce::KeyPress::escapeKey));
    addAndMakeVisible(cancelButton);

    // Defaults: the first offered role and style, no patch, dry input, the selected tracks as a
    // bus source, and no bus effect. Empty option lists leave the ids empty, which only disables
    // the kinds that cannot work without them.
    request.playerRole = idAt(options.playerRoleIds, 0);
    request.styleId = idAt(options.genreIds, 0);
    request.patchId = idAt(options.patchIds, 0);
    request.audioPatchId = kAudioPatches[0].id;
    request.busSource = kBusSources[0].id;
    request.busEffect = idAt(options.busEffectIds, 0);

    syncSessionPlayerPage();
    syncKomitesPage();
    syncInstrumentPage();
    syncAudioPage();
    syncBusPage();

    applyThemeColours();
    setKind(request.kind);
    setSize(kSheetWidth, kSheetHeight);
    updateCreateState();
}

NewTracksDialog::~NewTracksDialog()
{
    setLookAndFeel(nullptr);
}

//==============================================================================
void NewTracksDialog::launch(juce::Component* parent,
                             NormaLookAndFeel& laf,
                             NewTracksOptions options,
                             std::function<void(const NewTracksRequest&)> onAccept)
{
    auto content = std::make_unique<NewTracksDialog>(std::move(options), laf, std::move(onAccept));
    content->setLookAndFeel(&laf);

    auto* window = new NewTracksSheetWindow(NormaLookAndFeel::colour(laf.theme().surface_overlay),
                                            std::move(content),
                                            parent);
    window->setLookAndFeel(&laf);
    window->setVisible(true);
    window->enterModalState(true, nullptr, false);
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
        { "Komites", "Plays live with you", KantusIcon::play,
          &norma::kantus::DawColors::track_player, NewTracksRequest::Kind::komitesPlayer },
        { "Software Instrument", "Play a patch", KantusIcon::pianoRoll,
          &norma::kantus::DawColors::track_midi, NewTracksRequest::Kind::instrument },
        { "Audio", "Record an input", KantusIcon::record,
          &norma::kantus::DawColors::track_audio, NewTracksRequest::Kind::audio },
        { "Aux / Bus", "Send and return", KantusIcon::mixer,
          &norma::kantus::DawColors::track_bus, NewTracksRequest::Kind::bus },
    };

    for (int i = 0; i < kKindCardCount; ++i) {
        const auto& spec = specs[i];
        auto card = std::make_unique<KindCard>(laf, spec.title, spec.subtitle, spec.icon, spec.dawToken);
        const auto kind = spec.kind;
        card->onClick = [this, kind] { setKind(kind); };
        addAndMakeVisible(*card);
        kindCardKinds[static_cast<std::size_t>(i)] = kind;
        kindCards[static_cast<std::size_t>(i)] = std::move(card);
    }
}

//==============================================================================
void NewTracksDialog::addCaption(juce::Label& label, const juce::String& text)
{
    label.setText(text, juce::dontSendNotification);
    label.setFont(laf.makeFont(norma::core::text::meta));
    label.setJustificationType(juce::Justification::centredLeft);
    label.setMinimumHorizontalScale(1.0f);
    addAndMakeVisible(label);
}

namespace {

const juce::StringArray& roleGenreNames(const NewTracksOptions& o, const juce::String& role)
{
    if (role == "percussion" && ! o.percussionGenreNames.isEmpty()) return o.percussionGenreNames;
    if (role == "bass" && ! o.bassGenreNames.isEmpty())             return o.bassGenreNames;
    if (role == "keys" && ! o.keysGenreNames.isEmpty())             return o.keysGenreNames;
    if (role == "guitar" && ! o.guitarGenreNames.isEmpty())         return o.guitarGenreNames;
    if (role == "synth" && ! o.synthGenreNames.isEmpty())           return o.synthGenreNames;
    if (role == "strings" && ! o.stringsGenreNames.isEmpty())       return o.stringsGenreNames;
    if (role == "horns" && ! o.hornsGenreNames.isEmpty())           return o.hornsGenreNames;
    if (role == "section" && ! o.sectionGenreNames.isEmpty())       return o.sectionGenreNames;
    if (role == "drummer" && ! o.drummerGenreNames.isEmpty())       return o.drummerGenreNames;
    return o.genreNames;
}

const juce::StringArray& roleGenreIds(const NewTracksOptions& o, const juce::String& role)
{
    if (role == "percussion" && ! o.percussionGenreIds.isEmpty()) return o.percussionGenreIds;
    if (role == "bass" && ! o.bassGenreIds.isEmpty())             return o.bassGenreIds;
    if (role == "keys" && ! o.keysGenreIds.isEmpty())             return o.keysGenreIds;
    if (role == "guitar" && ! o.guitarGenreIds.isEmpty())         return o.guitarGenreIds;
    if (role == "synth" && ! o.synthGenreIds.isEmpty())           return o.synthGenreIds;
    if (role == "strings" && ! o.stringsGenreIds.isEmpty())       return o.stringsGenreIds;
    if (role == "horns" && ! o.hornsGenreIds.isEmpty())           return o.hornsGenreIds;
    if (role == "section" && ! o.sectionGenreIds.isEmpty())       return o.sectionGenreIds;
    if (role == "drummer" && ! o.drummerGenreIds.isEmpty())       return o.drummerGenreIds;
    return o.genreIds;
}

} // namespace

void NewTracksDialog::buildSessionPlayerPage()
{
    addCaption(roleLabel, "Player");
    addCaption(styleLabel, "Style");
    addCaption(lengthLabel, "Length");
    addCaption(playerPatchLabel, "Patch");

    roleSegments = std::make_unique<SegmentControl>(laf, options.playerRoleNames, nextRadioGroupId());
    roleSegments->onChange = [this](int index) {
        request.playerRole = idAt(options.playerRoleIds, index);
        const auto& names = roleGenreNames(options, request.playerRole);
        const auto& ids = roleGenreIds(options, request.playerRole);
        request.styleId = idAt(ids, 0);
        fillCombo(styleBox, names, ids, request.styleId, "No styles");
        syncSessionPlayerPage();
        updateCreateState();
    };
    addAndMakeVisible(*roleSegments);

    fillCombo(styleBox,
              roleGenreNames(options, request.playerRole),
              roleGenreIds(options, request.playerRole),
              request.styleId,
              "No styles");
    styleBox.onChange = [this] {
        const auto& ids = roleGenreIds(options, request.playerRole);
        request.styleId = idAt(ids, styleBox.getSelectedId() - 1);
        updateCreateState();
    };
    addAndMakeVisible(styleBox);

    lengthSegments = std::make_unique<SegmentControl>(laf,
                                                      juce::StringArray { "4 Bars", "8 Bars" },
                                                      nextRadioGroupId());
    lengthSegments->onChange = [this](int index) {
        request.regionBars = index == 0 ? 4 : 8;
    };
    addAndMakeVisible(*lengthSegments);

    fillCombo(playerPatchBox, options.patchNames, options.patchIds, request.patchId, "No patches");
    playerPatchBox.onChange = [this] {
        request.patchId = idAt(options.patchIds, playerPatchBox.getSelectedId() - 1);
    };
    addAndMakeVisible(playerPatchBox);

    loopToggle.setWantsKeyboardFocus(true);
    loopToggle.onClick = [this] { request.loopWithCycle = loopToggle.getToggleState(); };
    addAndMakeVisible(loopToggle);

    openEditorToggle.setWantsKeyboardFocus(true);
    openEditorToggle.onClick = [this] {
        request.openSessionPlayerEditor = openEditorToggle.getToggleState();
    };
    addAndMakeVisible(openEditorToggle);
}

juce::File NewTracksDialog::komitesPreviewDir()
{
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
        .getChildFile("Kantus").getChildFile("komites").getChildFile("previews");
}

void NewTracksDialog::buildKomitesPage()
{
    komitesPicker = std::make_unique<PresetPicker>(*this);
    addAndMakeVisible(*komitesPicker);

    komitesAuditionLabel.setJustificationType(juce::Justification::centredLeft);
    komitesAuditionLabel.setMinimumHorizontalScale(1.0f);
    addAndMakeVisible(komitesAuditionLabel);

    komitesPreviewBtn.setWantsKeyboardFocus(true);
    komitesPreviewBtn.onClick = [this] {
        const auto* preset = komites::KomitesPresets::find(request.komitesPresetId);
        if (preset == nullptr)
            return;

        if (auto preview = komites::ui::previewFile(komitesPreviewDir(), *preset))
            if (options.playPreviewFile)
                options.playPreviewFile(*preview);
    };
    addAndMakeVisible(komitesPreviewBtn);

    komitesOpenToggle.setWantsKeyboardFocus(true);
    komitesOpenToggle.onClick = [this] {
        request.openKomitesEditor = komitesOpenToggle.getToggleState();
    };
    addAndMakeVisible(komitesOpenToggle);

    // Default: the first Bass preset.
    juce::String defaultId;

    for (const auto& group : komites::ui::presetGroups()) {
        if (group.family == "Bass" && ! group.presets.isEmpty()) {
            defaultId = group.presets.getFirst()->id;
            break;
        }
    }

    if (defaultId.isEmpty() && komites::KomitesPresets::count() > 0)
        defaultId = komites::KomitesPresets::all()[0].id;

    request.komitesPresetId = defaultId;
    selectKomitesPreset(defaultId, true);
}

bool NewTracksDialog::selectKomitesPreset(const juce::String& presetId, bool updateList)
{
    if (komitesPicker == nullptr || komitesPicker->getRowForPreset(presetId) < 0)
        return false;

    request.komitesPresetId = presetId;

    if (updateList)
        komitesPicker->selectPreset(presetId);

    syncKomitesPage();
    updateCreateState();
    return true;
}

void NewTracksDialog::syncKomitesPage()
{
    const auto* preset = komites::KomitesPresets::find(request.komitesPresetId);

    if (preset == nullptr) {
        komitesAuditionLabel.setText({}, juce::dontSendNotification);
        komitesPreviewBtn.setEnabled(false);
        komitesPreviewBtn.setTooltip("No preview yet");
        komitesOpenToggle.setToggleState(request.openKomitesEditor, juce::dontSendNotification);
        return;
    }

    komitesAuditionLabel.setText(komites::ui::auditionLine(*preset), juce::dontSendNotification);

    const auto preview = komites::ui::previewFile(komitesPreviewDir(), *preset);
    komitesPreviewBtn.setEnabled(preview.has_value());
    komitesPreviewBtn.setTooltip(preview.has_value() ? "Play the preset's preview"
                                                     : "No preview yet");
    komitesOpenToggle.setToggleState(request.openKomitesEditor, juce::dontSendNotification);
}

void NewTracksDialog::buildInstrumentPage()
{
    addCaption(instrumentPatchLabel, "Default Patch");
    addCaption(trackCountLabel, "Tracks");

    fillCombo(instrumentPatchBox, options.patchNames, options.patchIds, request.patchId, "No patches");
    instrumentPatchBox.onChange = [this] {
        request.patchId = idAt(options.patchIds, instrumentPatchBox.getSelectedId() - 1);
    };
    addAndMakeVisible(instrumentPatchBox);

    trackCountValue.setFont(laf.makeFont(norma::core::text::label));
    trackCountValue.setJustificationType(juce::Justification::centred);
    trackCountValue.setMinimumHorizontalScale(1.0f);
    addAndMakeVisible(trackCountValue);

    trackCountDown.setWantsKeyboardFocus(true);
    trackCountDown.setConnectedEdges(juce::Button::ConnectedOnRight);
    trackCountDown.setTooltip("One fewer track");
    trackCountDown.onClick = [this] { setTrackCount(request.trackCount - 1); };
    addAndMakeVisible(trackCountDown);

    trackCountUp.setWantsKeyboardFocus(true);
    trackCountUp.setConnectedEdges(juce::Button::ConnectedOnLeft);
    trackCountUp.setTooltip("One more track");
    trackCountUp.onClick = [this] { setTrackCount(request.trackCount + 1); };
    addAndMakeVisible(trackCountUp);

    libraryToggle.setWantsKeyboardFocus(true);
    libraryToggle.onClick = [this] { request.openLibraryPane = libraryToggle.getToggleState(); };
    addAndMakeVisible(libraryToggle);
}

void NewTracksDialog::buildAudioPage()
{
    addCaption(inputLabel, "Input");
    addCaption(inputModeLabel, "Channels");
    addCaption(audioPatchLabel, "Patch");

    juce::StringArray inputLabels;

    for (int i = 0; i < options.inputNames.size(); ++i)
        inputLabels.add(options.inputNames[i]);

    fillCombo(inputBox, inputLabels, {}, juce::String(), "No inputs");
    inputBox.onChange = [this] {
        request.inputChannel = juce::jmax(1, inputBox.getSelectedId());
        updateCreateState();
    };
    addAndMakeVisible(inputBox);

    inputModeSegments = std::make_unique<SegmentControl>(laf,
                                                         juce::StringArray { "Mono", "Stereo" },
                                                         nextRadioGroupId());
    inputModeSegments->onChange = [this](int index) { request.stereoInput = index == 1; };
    addAndMakeVisible(*inputModeSegments);

    juce::StringArray patchNames;
    juce::StringArray patchIds;

    for (const auto& patch : kAudioPatches) {
        patchNames.add(patch.name);
        patchIds.add(patch.id);
    }

    fillCombo(audioPatchBox, patchNames, patchIds, request.audioPatchId, "Dry");
    audioPatchBox.onChange = [this] {
        const int index = juce::jlimit(0, kAudioPatchCount - 1, audioPatchBox.getSelectedId() - 1);
        request.audioPatchId = kAudioPatches[index].id;
    };
    addAndMakeVisible(audioPatchBox);

    monitorToggle.setWantsKeyboardFocus(true);
    monitorToggle.onClick = [this] { request.inputMonitoring = monitorToggle.getToggleState(); };
    addAndMakeVisible(monitorToggle);

    recordToggle.setWantsKeyboardFocus(true);
    recordToggle.onClick = [this] { request.recordEnable = recordToggle.getToggleState(); };
    addAndMakeVisible(recordToggle);
}

void NewTracksDialog::buildBusPage()
{
    addCaption(busSourceLabel, "Source");
    addCaption(busEffectLabel, "Effect");

    juce::StringArray sourceNames;

    for (const auto& source : kBusSources)
        sourceNames.add(source.name);

    busSourceSegments = std::make_unique<SegmentControl>(laf, sourceNames, nextRadioGroupId());
    busSourceSegments->onChange = [this](int index) {
        const int clamped = juce::jlimit(0, kBusSourceCount - 1, index);
        request.busSource = kBusSources[clamped].id;
    };
    addAndMakeVisible(*busSourceSegments);

    fillCombo(busEffectBox, options.busEffectNames, options.busEffectIds, request.busEffect, "Empty");
    busEffectBox.onChange = [this] {
        request.busEffect = idAt(options.busEffectIds, busEffectBox.getSelectedId() - 1);
    };
    addAndMakeVisible(busEffectBox);
}

//==============================================================================
void NewTracksDialog::setKind(NewTracksRequest::Kind kind)
{
    request.kind = kind;

    for (int i = 0; i < kKindCardCount; ++i)
        kindCards[static_cast<std::size_t>(i)]->setCardSelected(kindCardKinds[static_cast<std::size_t>(i)] == kind);

    updatePageVisibility();
    updateCreateState();
    resized();
    repaint();
}

void NewTracksDialog::updatePageVisibility()
{
    const auto kind = request.kind;
    const bool sessionPlayer = kind == NewTracksRequest::Kind::sessionPlayer;
    const bool komitesPlayer = kind == NewTracksRequest::Kind::komitesPlayer;
    const bool instrument = kind == NewTracksRequest::Kind::instrument;
    const bool audio = kind == NewTracksRequest::Kind::audio;
    const bool bus = kind == NewTracksRequest::Kind::bus;

    roleLabel.setVisible(sessionPlayer);
    roleSegments->setVisible(sessionPlayer);
    styleLabel.setVisible(sessionPlayer);
    styleBox.setVisible(sessionPlayer);
    lengthLabel.setVisible(sessionPlayer);
    lengthSegments->setVisible(sessionPlayer);
    playerPatchLabel.setVisible(sessionPlayer);
    playerPatchBox.setVisible(sessionPlayer);
    loopToggle.setVisible(sessionPlayer);
    openEditorToggle.setVisible(sessionPlayer);

    komitesPicker->setVisible(komitesPlayer);
    komitesAuditionLabel.setVisible(komitesPlayer);
    komitesPreviewBtn.setVisible(komitesPlayer);
    komitesOpenToggle.setVisible(komitesPlayer);

    instrumentPatchLabel.setVisible(instrument);
    instrumentPatchBox.setVisible(instrument);
    trackCountLabel.setVisible(instrument);
    trackCountValue.setVisible(instrument);
    trackCountDown.setVisible(instrument);
    trackCountUp.setVisible(instrument);
    libraryToggle.setVisible(instrument);

    inputLabel.setVisible(audio);
    inputBox.setVisible(audio);
    inputModeLabel.setVisible(audio);
    inputModeSegments->setVisible(audio);
    audioPatchLabel.setVisible(audio);
    audioPatchBox.setVisible(audio);
    monitorToggle.setVisible(audio);
    recordToggle.setVisible(audio);

    busSourceLabel.setVisible(bus);
    busSourceSegments->setVisible(bus);
    busEffectLabel.setVisible(bus);
    busEffectBox.setVisible(bus);
}

void NewTracksDialog::updateCreateState()
{
    if (createButton != nullptr)
        createButton->setEnabled(createEnabled());
}

bool NewTracksDialog::createEnabled() const
{
    switch (request.kind) {
        case NewTracksRequest::Kind::sessionPlayer:
            // A Session Player needs the role that writes it and the style to write.
            return request.playerRole.isNotEmpty() && request.styleId.isNotEmpty();

        case NewTracksRequest::Kind::komitesPlayer:
            // A Komites player needs one of the offered presets.
            return komites::KomitesPresets::find(request.komitesPresetId) != nullptr;

        case NewTracksRequest::Kind::audio:
            // An audio track needs a hardware input; when the host offered no list, channel 1 is
            // the implied input and nothing is missing.
            return request.inputChannel >= 1
                   && (options.inputNames.isEmpty()
                       || request.inputChannel <= options.inputNames.size());

        case NewTracksRequest::Kind::instrument:
        case NewTracksRequest::Kind::bus:
            return true;
    }

    return false;
}

void NewTracksDialog::setTrackCount(int count)
{
    request.trackCount = juce::jlimit(kMinTrackCount, kMaxTrackCount, count);
    trackCountValue.setText(juce::String(request.trackCount), juce::dontSendNotification);
    trackCountDown.setEnabled(request.trackCount > kMinTrackCount);
    trackCountUp.setEnabled(request.trackCount < kMaxTrackCount);
}

//==============================================================================
void NewTracksDialog::syncSessionPlayerPage()
{
    const int roleIndex = indexOfId(options.playerRoleIds, request.playerRole);
    roleSegments->select(roleIndex >= 0 ? roleIndex : 0, false);

    const int styleIndex = indexOfId(roleGenreIds(options, request.playerRole), request.styleId);
    styleBox.setSelectedId(styleIndex >= 0 ? styleIndex + 1 : 1, juce::dontSendNotification);

    lengthSegments->select(request.regionBars == 4 ? 0 : 1, false);

    const int patchIndex = indexOfId(options.patchIds, request.patchId);
    playerPatchBox.setSelectedId(patchIndex >= 0 ? patchIndex + 1 : 1, juce::dontSendNotification);
    playerPatchBox.setEnabled(request.playerRole != "section" && options.patchNames.size() > 0);

    loopToggle.setToggleState(request.loopWithCycle, juce::dontSendNotification);
    openEditorToggle.setToggleState(request.openSessionPlayerEditor, juce::dontSendNotification);
}

void NewTracksDialog::syncInstrumentPage()
{
    int patchIndex = indexOfId(options.patchIds, request.patchId);
    if (request.patchId == "__auto__" || patchIndex < 0)
        patchIndex = std::max(0, indexOfId(options.patchIds, {}));
    instrumentPatchBox.setSelectedId(patchIndex + 1, juce::dontSendNotification);

    libraryToggle.setToggleState(request.openLibraryPane, juce::dontSendNotification);
    setTrackCount(request.trackCount);
}

void NewTracksDialog::syncAudioPage()
{
    inputBox.setSelectedId(juce::jmax(1, request.inputChannel), juce::dontSendNotification);
    inputModeSegments->select(request.stereoInput ? 1 : 0, false);

    audioPatchBox.setSelectedId(indexOfAudioPatch(request.audioPatchId) + 1,
                                juce::dontSendNotification);

    monitorToggle.setToggleState(request.inputMonitoring, juce::dontSendNotification);
    recordToggle.setToggleState(request.recordEnable, juce::dontSendNotification);
}

void NewTracksDialog::syncBusPage()
{
    busSourceSegments->select(indexOfBusSource(request.busSource), false);

    const int effectIndex = indexOfId(options.busEffectIds, request.busEffect);
    busEffectBox.setSelectedId(effectIndex >= 0 ? effectIndex + 1 : 1, juce::dontSendNotification);
}

//==============================================================================
void NewTracksDialog::accept()
{
    if (! createEnabled())
        return;

    if (onAccept)
        onAccept(request);

    dismissContainingWindow();
}

void NewTracksDialog::cancel()
{
    dismissContainingWindow();
}

void NewTracksDialog::dismissContainingWindow()
{
    if (auto* window = dynamic_cast<NewTracksSheetWindow*>(findParentComponentOfClass<juce::DialogWindow>()))
        window->dismiss();
}

void NewTracksDialog::acceptForTest()
{
    accept();
}

NewTracksRequest NewTracksDialog::getRequestForTest() const
{
    return request;
}

void NewTracksDialog::selectKindForTest(NewTracksRequest::Kind kind)
{
    setKind(kind);
}

bool NewTracksDialog::isCreateEnabledForTest() const
{
    return createEnabled();
}

bool NewTracksDialog::selectPlayerRoleForTest(const juce::String& roleId)
{
    const int index = indexOfId(options.playerRoleIds, roleId);

    if (index < 0)
        return false;

    request.playerRole = roleId;
    const auto& names = roleGenreNames(options, roleId);
    const auto& ids = roleGenreIds(options, roleId);
    request.styleId = idAt(ids, 0);
    fillCombo(styleBox, names, ids, request.styleId, "No styles");
    roleSegments->select(index, false);
    syncSessionPlayerPage();
    updateCreateState();
    return true;
}

NewTracksRequest::Kind NewTracksDialog::getKindCardKindForTest(int cardIndex) const
{
    if (! juce::isPositiveAndBelow(cardIndex, kKindCardCount))
        return request.kind;

    return kindCardKinds[static_cast<std::size_t>(cardIndex)];
}

void NewTracksDialog::selectKindCardForTest(int cardIndex)
{
    if (! juce::isPositiveAndBelow(cardIndex, kKindCardCount))
        return;

    if (auto* card = kindCards[static_cast<std::size_t>(cardIndex)].get())
        if (card->onClick)
            card->onClick();
}

juce::StringArray NewTracksDialog::getKomitesFamilyHeadersForTest() const
{
    return komitesPicker != nullptr ? komitesPicker->familyHeaders : juce::StringArray{};
}

bool NewTracksDialog::selectKomitesPresetForTest(const juce::String& presetId)
{
    return selectKomitesPreset(presetId, true);
}

//==============================================================================
void NewTracksDialog::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void NewTracksDialog::applyThemeColours()
{
    const auto& t = laf.theme();

    for (auto* label : { &roleLabel, &styleLabel, &lengthLabel, &playerPatchLabel,
                         &instrumentPatchLabel, &trackCountLabel, &inputLabel, &inputModeLabel,
                         &audioPatchLabel, &busSourceLabel, &busEffectLabel,
                         &komitesAuditionLabel }) {
        label->setFont(laf.makeFont(norma::core::text::meta));
        label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
    }

    trackCountValue.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_primary));
    trackCountValue.setFont(laf.makeFont(norma::core::text::label));

    for (auto* toggle : { &loopToggle, &openEditorToggle, &libraryToggle, &monitorToggle,
                          &recordToggle, &komitesOpenToggle }) {
        toggle->setColour(juce::ToggleButton::textColourId,
                          NormaLookAndFeel::colour(t.text_secondary));
    }

    for (auto* box : { &styleBox, &playerPatchBox, &instrumentPatchBox, &inputBox,
                       &audioPatchBox, &busEffectBox }) {
        box->setColour(juce::ComboBox::textColourId, NormaLookAndFeel::colour(t.text_primary));
        box->setColour(juce::ComboBox::backgroundColourId,
                       NormaLookAndFeel::colour(t.surface_raised));
        box->setColour(juce::ComboBox::outlineColourId, NormaLookAndFeel::colour(t.line_edge));
    }

    for (auto* button : { &trackCountDown, &trackCountUp, &cancelButton, &komitesPreviewBtn }) {
        button->setColour(juce::TextButton::buttonColourId,
                          NormaLookAndFeel::colour(t.surface_raised));
        button->setColour(juce::TextButton::textColourOffId,
                          NormaLookAndFeel::colour(t.text_secondary));
    }

    if (createButton != nullptr) {
        createButton->setColour(juce::TextButton::buttonColourId,
                                NormaLookAndFeel::colour(t.solid_fill));
        createButton->setColour(juce::TextButton::textColourOffId,
                                NormaLookAndFeel::colour(t.solid_onFill));
    }

    for (auto& segment : { roleSegments.get(), lengthSegments.get(), inputModeSegments.get(),
                           busSourceSegments.get() })
        if (segment != nullptr)
            segment->applyThemeColours();

    for (auto& card : kindCards)
        if (card != nullptr)
            card->applyThemeColoursChanged();
}

//==============================================================================
void NewTracksDialog::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    const auto bounds = getLocalBounds().toFloat().reduced(norma::core::border::width * 0.5f);

    g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
    g.fillRoundedRectangle(bounds, norma::core::radius::lg);
    g.setColour(NormaLookAndFeel::colour(t.line_edge));
    g.drawRoundedRectangle(bounds, norma::core::radius::lg, norma::core::border::width);

    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::title));
    text_fit::drawSingleLine(g, "New Tracks", titleBounds, juce::Justification::centredLeft);

    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::meta));
    text_fit::drawSingleLine(g, "Choose a track kind, then its settings.", subtitleBounds,
                             juce::Justification::centredLeft);

    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(px(norma::core::space::s16), settingsDividerY,
               getWidth() - px(norma::core::space::s32), px(norma::core::border::width));

    juce::String caption;

    switch (request.kind) {
        case NewTracksRequest::Kind::sessionPlayer: caption = "Komites Settings"; break;
        case NewTracksRequest::Kind::komitesPlayer: caption = "Komites Settings"; break;
        case NewTracksRequest::Kind::instrument: caption = "Software Instrument Settings"; break;
        case NewTracksRequest::Kind::audio: caption = "Audio Settings"; break;
        case NewTracksRequest::Kind::bus: caption = "Aux / Bus Settings"; break;
    }

    g.setColour(NormaLookAndFeel::colour(t.text_secondary));
    g.setFont(laf.makeFont(norma::core::text::meta));
    text_fit::drawSingleLine(g, caption, settingsCaptionBounds, juce::Justification::centredLeft);

    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::meta));
    text_fit::drawSingleLine(g, "Enter creates, Esc cancels", hintBounds,
                             juce::Justification::centredLeft);
}

//==============================================================================
namespace {

/** One settings row: a caption column, then the controls. */
struct RowCursor {
    juce::Rectangle<int> area;
    int captionWidth = 0;
    int controlWidth = 0;

    juce::Rectangle<int> nextRow()
    {
        auto row = area.removeFromTop(px(norma::core::size::controlMd));
        area.removeFromTop(px(norma::core::space::s6));
        return row;
    }

    juce::Rectangle<int> caption(juce::Rectangle<int> row) const
    {
        auto copy = row;
        return copy.removeFromLeft(captionWidth);
    }

    juce::Rectangle<int> control(juce::Rectangle<int> row, int width) const
    {
        auto copy = row;
        copy.removeFromLeft(captionWidth);
        copy.removeFromLeft(px(norma::core::space::s8));
        return copy.removeFromLeft(width);
    }
};

} // namespace

void NewTracksDialog::resized()
{
    if (createButton == nullptr)
        return;

    auto area = getLocalBounds().reduced(px(norma::core::space::s16));

    titleBounds = area.removeFromTop(px(norma::core::text::title.lineHeight));
    subtitleBounds = area.removeFromTop(px(norma::core::text::meta.lineHeight));
    area.removeFromTop(px(norma::core::space::s12));

    auto cardsRow = area.removeFromTop(kCardHeight);
    const int cardGap = juce::jmax(px(norma::core::space::s8),
                                   (cardsRow.getWidth() - kKindCardCount * kCardWidth)
                                       / (kKindCardCount - 1));
    int cardX = cardsRow.getX();

    for (auto& card : kindCards) {
        card->setBounds(cardX, cardsRow.getY(), kCardWidth, kCardHeight);
        cardX += kCardWidth + cardGap;
    }

    area.removeFromTop(px(norma::core::space::s16));

    auto footer = area.removeFromBottom(px(norma::core::size::controlLg));
    area.removeFromBottom(px(norma::core::space::s12));
    settingsDividerY = area.getBottom();

    const int primaryWidth = px(norma::core::space::s48 * 2.5f);
    const int cancelWidth = px(norma::core::space::s48 * 2.0f);
    createButton->setBounds(footer.removeFromRight(primaryWidth));
    footer.removeFromRight(px(norma::core::space::s8));
    cancelButton.setBounds(footer.removeFromRight(cancelWidth));
    hintBounds = footer;

    area.removeFromTop(px(norma::core::space::s12));
    settingsCaptionBounds = area.removeFromTop(px(norma::core::text::meta.lineHeight));
    area.removeFromTop(px(norma::core::space::s8));

    const auto settingsArea = area;
    layoutSessionPlayerPage(settingsArea);
    layoutKomitesPage(settingsArea);
    layoutInstrumentPage(settingsArea);
    layoutAudioPage(settingsArea);
    layoutBusPage(settingsArea);
}

void NewTracksDialog::layoutSessionPlayerPage(juce::Rectangle<int> area)
{
    const bool twoRowRoles = options.playerRoleNames.size() > 5;
    const int captionWidth = px(norma::core::space::s48 * 2.6f);
    const int controlWidth = px(norma::core::space::s48 * 7.0f);
    const int fullRoleWidth = juce::jmax(controlWidth,
                                         area.getWidth() - captionWidth - px(norma::core::space::s8));
    const int narrowControlWidth = px(norma::core::space::s20 * 13.0f);
    const int gap = px(norma::core::space::s6);
    const int rowH = px(twoRowRoles ? norma::core::size::controlSm : norma::core::size::controlMd);

    auto takeRow = [&area, gap](int height) {
        auto r = area.removeFromTop(height);
        area.removeFromTop(gap);
        return r;
    };

    const int roleHeight = twoRowRoles
                               ? (px(norma::core::size::controlSm) * 2 + px(norma::core::space::s4))
                               : rowH;
    const auto roleRow = takeRow(roleHeight);
    roleLabel.setBounds(roleRow.withWidth(captionWidth).withHeight(px(norma::core::size::controlSm)));
    auto roleCtrlArea = roleRow;
    roleCtrlArea.removeFromLeft(captionWidth + px(norma::core::space::s8));
    roleSegments->setBounds(roleCtrlArea.withWidth(fullRoleWidth));

    const auto styleRow = takeRow(rowH);
    styleLabel.setBounds(styleRow.withWidth(captionWidth));
    auto styleCtrlArea = styleRow;
    styleCtrlArea.removeFromLeft(captionWidth + px(norma::core::space::s8));
    styleBox.setBounds(styleCtrlArea.withWidth(controlWidth));

    auto lengthRow = takeRow(rowH);
    lengthLabel.setBounds(lengthRow.withWidth(captionWidth));
    auto lengthControls = lengthRow;
    lengthControls.removeFromLeft(captionWidth);
    lengthControls.removeFromLeft(px(norma::core::space::s8));
    lengthSegments->setBounds(lengthControls.removeFromLeft(narrowControlWidth));
    lengthControls.removeFromLeft(px(norma::core::space::s16));
    loopToggle.setBounds(lengthControls);

    auto patchRow = takeRow(rowH);
    playerPatchLabel.setBounds(patchRow.withWidth(captionWidth));
    auto patchControls = patchRow;
    patchControls.removeFromLeft(captionWidth);
    patchControls.removeFromLeft(px(norma::core::space::s8));
    playerPatchBox.setBounds(patchControls.removeFromLeft(narrowControlWidth));
    patchControls.removeFromLeft(px(norma::core::space::s16));
    openEditorToggle.setBounds(patchControls);
}

void NewTracksDialog::layoutKomitesPage(juce::Rectangle<int> area)
{
    if (komitesPicker == nullptr)
        return;

    auto toggleRow = area.removeFromBottom(px(norma::core::size::controlSm));
    komitesOpenToggle.setBounds(toggleRow);

    area.removeFromBottom(px(norma::core::space::s4));

    auto lineRow = area.removeFromBottom(px(norma::core::size::controlSm));
    komitesPreviewBtn.setBounds(lineRow.removeFromRight(px(norma::core::space::s48 * 2.5f)));
    lineRow.removeFromRight(px(norma::core::space::s8));
    komitesAuditionLabel.setBounds(lineRow);

    area.removeFromBottom(px(norma::core::space::s4));
    komitesPicker->setBounds(area);
}

void NewTracksDialog::layoutInstrumentPage(juce::Rectangle<int> area)
{
    RowCursor rows { area,
                     px(norma::core::space::s48 * 2.6f),
                     px(norma::core::space::s48 * 7.0f) };

    const auto patchRow = rows.nextRow();
    instrumentPatchLabel.setBounds(rows.caption(patchRow));
    instrumentPatchBox.setBounds(rows.control(patchRow, rows.controlWidth));

    auto tracksRow = rows.nextRow();
    trackCountLabel.setBounds(rows.caption(tracksRow));
    auto stepper = tracksRow;
    stepper.removeFromLeft(rows.captionWidth);
    stepper.removeFromLeft(px(norma::core::space::s8));

    const int stepSide = px(norma::core::size::controlMd);
    const int valueWidth = px(norma::core::space::s48);
    trackCountDown.setBounds(stepper.removeFromLeft(stepSide));
    trackCountValue.setBounds(stepper.removeFromLeft(valueWidth));
    trackCountUp.setBounds(stepper.removeFromLeft(stepSide));
    stepper.removeFromLeft(px(norma::core::space::s16));
    libraryToggle.setBounds(stepper);
}

void NewTracksDialog::layoutAudioPage(juce::Rectangle<int> area)
{
    RowCursor rows { area,
                     px(norma::core::space::s48 * 2.6f),
                     px(norma::core::space::s20 * 13.0f) };
    const int modeWidth = px(norma::core::space::s48 * 3.0f);

    const auto inputRow = rows.nextRow();
    inputLabel.setBounds(rows.caption(inputRow));
    auto inputControls = inputRow;
    inputControls.removeFromLeft(rows.captionWidth);
    inputControls.removeFromLeft(px(norma::core::space::s8));
    inputBox.setBounds(inputControls.removeFromLeft(rows.controlWidth));
    inputControls.removeFromLeft(px(norma::core::space::s16));
    inputModeLabel.setBounds(inputControls.removeFromLeft(px(norma::core::space::s48 * 1.6f)));
    inputModeSegments->setBounds(inputControls.removeFromLeft(modeWidth));

    const auto patchRow = rows.nextRow();
    audioPatchLabel.setBounds(rows.caption(patchRow));
    audioPatchBox.setBounds(rows.control(patchRow, rows.controlWidth));

    auto togglesRow = rows.nextRow();
    togglesRow.removeFromLeft(rows.captionWidth);
    togglesRow.removeFromLeft(px(norma::core::space::s8));
    monitorToggle.setBounds(togglesRow.removeFromLeft(px(norma::core::space::s48 * 3.0f)));
    togglesRow.removeFromLeft(px(norma::core::space::s16));
    recordToggle.setBounds(togglesRow);
}

void NewTracksDialog::layoutBusPage(juce::Rectangle<int> area)
{
    RowCursor rows { area,
                     px(norma::core::space::s48 * 2.6f),
                     px(norma::core::space::s48 * 7.0f) };

    const auto sourceRow = rows.nextRow();
    busSourceLabel.setBounds(rows.caption(sourceRow));
    busSourceSegments->setBounds(rows.control(sourceRow, rows.controlWidth));

    const auto effectRow = rows.nextRow();
    busEffectLabel.setBounds(rows.caption(effectRow));
    busEffectBox.setBounds(rows.control(effectRow, rows.controlWidth));
}

} // namespace kantus
