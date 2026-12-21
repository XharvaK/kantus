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

// Responsive sheet geometry on the Norma grid.
constexpr int kSheetWidth = static_cast<int>(norma::core::space::s48 * 16.0f);   // 768
constexpr int kSheetHeight = static_cast<int>(norma::core::space::s20 * 27.0f);  // 540
constexpr int kCardHeight = static_cast<int>(norma::core::space::s48 * 2.0f);    // 96
constexpr int kPresetCardHeight = static_cast<int>(norma::core::space::s24 + norma::core::space::s20); // 44
constexpr int kKindCardCount = 4;
constexpr int kMinTrackCount = 1;
constexpr int kMaxTrackCount = 16;
constexpr int kStatusPollMs = 250;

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

struct RoleSpec {
    const char* label;
    const char* role;
};

constexpr RoleSpec kKomitesRoles[] = {
    { "Bass", "bass" },
    { "Drums", "drums" },
    { "Other", "other" },
    { "Auto", "" },
};

constexpr int kAudioPatchCount = static_cast<int>(std::size(kAudioPatches));
constexpr int kBusSourceCount = static_cast<int>(std::size(kBusSources));
constexpr int kKomitesRoleCount = static_cast<int>(std::size(kKomitesRoles));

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

int indexOfKomitesRole(const juce::String& role)
{
    for (int i = 0; i < kKomitesRoleCount; ++i)
        if (role == kKomitesRoles[i].role)
            return i;

    return 3;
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
/** One of the four track kind cards. Selected cards carry a 2 px accent_fill frame and top bar. */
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
            g.setColour(NormaLookAndFeel::colour(t.accent_fill));
            g.drawRoundedRectangle(bounds, radius, norma::core::focus::width);
            g.fillRoundedRectangle(juce::Rectangle<float>(bounds.getX() + norma::core::space::s12,
                                                          bounds.getY() + norma::core::border::width,
                                                          std::max(0.0f, bounds.getWidth() - norma::core::space::s24),
                                                          norma::core::space::s2),
                                   norma::core::radius::xs);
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
/** Two-column scrollable preset grid for Komites (Magenta RealTime), filterable by family. */
class NewTracksDialog::PresetPicker final : public juce::Component {
public:
    explicit PresetPicker(NewTracksDialog& dialogRef) : dialog(dialogRef)
    {
        setWantsKeyboardFocus(true);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);

        for (const auto& group : komites::ui::presetGroups()) {
            familyHeaders.add(group.family);
            for (auto* preset : group.presets) {
                if (preset != nullptr)
                    allItems.push_back({ group.family, preset });
            }
        }

        setFamilyFilter("All");
    }

    void setFamilyFilter(const juce::String& family)
    {
        activeFamily = family.isEmpty() ? juce::String("All") : family;
        visibleItems.clear();
        for (const auto& item : allItems) {
            if (activeFamily == "All" || item.family == activeFamily)
                visibleItems.push_back(item);
        }

        selectedIndex = -1;
        for (int i = 0; i < static_cast<int>(visibleItems.size()); ++i) {
            if (visibleItems[static_cast<std::size_t>(i)].preset != nullptr
                && dialog.request.komitesPresetId == visibleItems[static_cast<std::size_t>(i)].preset->id) {
                selectedIndex = i;
                break;
            }
        }

        scrollPixels = juce::jlimit(0, maxScroll(), 0);
        ensureSelectionVisible();
        repaint();
    }

    const juce::String& getFamilyFilter() const noexcept { return activeFamily; }

    void paint(juce::Graphics& g) override
    {
        const auto& t = dialog.laf.theme();
        const auto& d = dialog.laf.daw();
        const auto bounds = getLocalBounds();
        const int gap = px(norma::core::space::s6);
        const int scrollW = maxScroll() > 0 ? px(norma::core::space::s6) : 0;
        const int gridW = std::max(1, bounds.getWidth() - (scrollW > 0 ? scrollW + gap : 0));
        const int colW = std::max(1, (gridW - gap) / 2);
        const int rowStride = kPresetCardHeight + gap;

        const int totalRows = (static_cast<int>(visibleItems.size()) + 1) / 2;
        const int firstRow = juce::jmax(0, scrollPixels / rowStride);
        const int lastRow = juce::jmin(totalRows - 1, (scrollPixels + bounds.getHeight()) / rowStride);

        const auto labelFont = dialog.laf.makeFont(norma::core::text::label);
        const auto metaFont = dialog.laf.makeFont(norma::core::text::label);
        const auto playerInk = NormaLookAndFeel::colour(d.track_player);

        for (int r = firstRow; r <= lastRow; ++r) {
            for (int c = 0; c < 2; ++c) {
                const int idx = r * 2 + c;
                if (idx >= static_cast<int>(visibleItems.size()))
                    break;

                const auto& item = visibleItems[static_cast<std::size_t>(idx)];
                if (item.preset == nullptr)
                    continue;

                const bool selected = idx == selectedIndex;
                const bool hovered = idx == hoveredIndex;
                const int x = c * (colW + gap);
                const int y = r * rowStride - scrollPixels;
                const auto card = juce::Rectangle<int>(x, y, colW, kPresetCardHeight).toFloat()
                                      .reduced(norma::core::border::width * 0.5f);

                g.setColour(NormaLookAndFeel::colour(selected ? t.surface_raised : t.surface_sunken));
                g.fillRoundedRectangle(card, norma::core::radius::sm);
                if (! selected && hovered) {
                    g.setColour(NormaLookAndFeel::colour(t.state_hover));
                    g.fillRoundedRectangle(card, norma::core::radius::sm);
                }

                g.setColour(NormaLookAndFeel::colour(selected ? t.accent_fill : t.line_divider));
                g.drawRoundedRectangle(card, norma::core::radius::sm,
                                       selected ? norma::core::focus::width : norma::core::border::width);

                auto inner = juce::Rectangle<int>(x, y, colW, kPresetCardHeight)
                                 .reduced(px(norma::core::space::s8), px(norma::core::space::s4));
                auto topRow = inner.removeFromTop(px(norma::core::text::label.lineHeight));

                const auto glyphs = komites::ui::roleGlyphs(item.preset->role);
                const int badgeSide = px(norma::core::size::iconMd);
                auto roleRect = topRow.removeFromRight(badgeSide).withSizeKeepingCentre(badgeSide, badgeSide);
                topRow.removeFromRight(px(norma::core::space::s4));

                g.setColour(playerInk.withAlpha(0.16f));
                g.fillRoundedRectangle(roleRect.toFloat(), norma::core::radius::xs);
                g.setColour(playerInk);
                g.drawRoundedRectangle(roleRect.toFloat().reduced(norma::core::border::width * 0.5f),
                                       norma::core::radius::xs, norma::core::border::width);
                g.setFont(metaFont);
                g.drawFittedText(glyphs.isEmpty() ? juce::String("A") : glyphs[0],
                                 roleRect, juce::Justification::centred, 1);

                g.setColour(NormaLookAndFeel::colour(selected ? t.text_primary : t.text_secondary));
                g.setFont(labelFont);
                text_fit::drawSingleLine(g, juce::String(item.preset->label), topRow,
                                         juce::Justification::centredLeft, true);

                g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
                g.setFont(metaFont);
                text_fit::drawSingleLine(g, juce::String(item.preset->prompt), inner,
                                         juce::Justification::centredLeft, false);
            }
        }

        if (scrollW > 0) {
            const int contentH = contentHeight();
            const auto track = juce::Rectangle<float>(static_cast<float>(bounds.getRight() - scrollW),
                                                      0.0f,
                                                      static_cast<float>(scrollW),
                                                      static_cast<float>(bounds.getHeight()));
            g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
            g.fillRoundedRectangle(track, norma::core::radius::xs);

            const float ratio = contentH > 0
                                    ? static_cast<float>(bounds.getHeight()) / static_cast<float>(contentH)
                                    : 1.0f;
            const float thumbH = std::max(norma::core::space::s20, track.getHeight() * ratio);
            const float scrollFrac = maxScroll() > 0
                                         ? static_cast<float>(scrollPixels) / static_cast<float>(maxScroll())
                                         : 0.0f;
            const float thumbY = (track.getHeight() - thumbH) * scrollFrac;
            g.setColour(NormaLookAndFeel::colour(t.line_edge));
            g.fillRoundedRectangle(juce::Rectangle<float>(track.getX(), thumbY, track.getWidth(), thumbH),
                                   norma::core::radius::xs);
        }

        if (hasKeyboardFocus(true)) {
            g.setColour(NormaLookAndFeel::colour(t.line_ring));
            g.drawRoundedRectangle(bounds.toFloat().reduced(norma::core::border::width * 0.5f),
                                   norma::core::radius::sm, norma::core::focus::width);
        }
    }

    void resized() override
    {
        scrollPixels = juce::jlimit(0, maxScroll(), scrollPixels);
        ensureSelectionVisible();
    }

    bool keyPressed(const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::leftKey) {
            moveSelection(-1);
            return true;
        }
        if (key == juce::KeyPress::rightKey) {
            moveSelection(1);
            return true;
        }
        if (key == juce::KeyPress::upKey) {
            moveSelection(-2);
            return true;
        }
        if (key == juce::KeyPress::downKey) {
            moveSelection(2);
            return true;
        }
        return false;
    }

    void mouseMove(const juce::MouseEvent& event) override
    {
        const int idx = indexAt(event.getPosition());
        if (idx != hoveredIndex) {
            hoveredIndex = idx;
            repaint();
        }
    }

    void mouseExit(const juce::MouseEvent&) override
    {
        if (hoveredIndex != -1) {
            hoveredIndex = -1;
            repaint();
        }
    }

    void mouseDown(const juce::MouseEvent& event) override
    {
        grabKeyboardFocus();
        const int idx = indexAt(event.getPosition());
        if (juce::isPositiveAndBelow(idx, static_cast<int>(visibleItems.size())))
            setSelectedIndex(idx, true);
    }

    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel) override
    {
        const int step = juce::roundToInt(-wheel.deltaY * static_cast<float>(kPresetCardHeight * 2));
        scrollBy(step);
    }

    bool hasPreset(const juce::String& presetId) const
    {
        for (const auto& item : allItems)
            if (item.preset != nullptr && presetId == item.preset->id)
                return true;
        return false;
    }

    bool selectPreset(const juce::String& presetId)
    {
        if (! hasPreset(presetId))
            return false;

        int found = -1;
        for (int i = 0; i < static_cast<int>(visibleItems.size()); ++i) {
            if (visibleItems[static_cast<std::size_t>(i)].preset != nullptr
                && presetId == visibleItems[static_cast<std::size_t>(i)].preset->id) {
                found = i;
                break;
            }
        }

        if (found < 0) {
            activeFamily = "All";
            visibleItems = allItems;
            for (int i = 0; i < static_cast<int>(visibleItems.size()); ++i) {
                if (visibleItems[static_cast<std::size_t>(i)].preset != nullptr
                    && presetId == visibleItems[static_cast<std::size_t>(i)].preset->id) {
                    found = i;
                    break;
                }
            }
        }

        if (found < 0)
            return false;

        setSelectedIndex(found, false);
        return true;
    }

    juce::StringArray familyHeaders;

private:
    struct Item {
        juce::String family;
        const komites::KomitesPreset* preset = nullptr;
    };

    int rowStride() const noexcept { return kPresetCardHeight + px(norma::core::space::s6); }
    int contentHeight() const noexcept
    {
        const int rows = (static_cast<int>(visibleItems.size()) + 1) / 2;
        if (rows <= 0)
            return 0;
        return rows * rowStride() - px(norma::core::space::s6);
    }
    int maxScroll() const noexcept { return juce::jmax(0, contentHeight() - getHeight()); }

    int indexAt(juce::Point<int> pos) const noexcept
    {
        const int gap = px(norma::core::space::s6);
        const int scrollW = maxScroll() > 0 ? px(norma::core::space::s6) : 0;
        const int gridW = std::max(1, getWidth() - (scrollW > 0 ? scrollW + gap : 0));
        if (pos.x < 0 || pos.x >= gridW || pos.y < 0 || pos.y >= getHeight())
            return -1;

        const int colW = std::max(1, (gridW - gap) / 2);
        const int col = pos.x < colW ? 0 : (pos.x >= colW + gap ? 1 : -1);
        if (col < 0)
            return -1;

        const int stride = rowStride();
        const int yAbs = pos.y + scrollPixels;
        const int row = yAbs / stride;
        if (yAbs % stride >= kPresetCardHeight)
            return -1;

        const int idx = row * 2 + col;
        return juce::isPositiveAndBelow(idx, static_cast<int>(visibleItems.size())) ? idx : -1;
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
        if (selectedIndex < 0 || getHeight() <= 0)
            return;

        const int row = selectedIndex / 2;
        const int top = row * rowStride();
        if (top < scrollPixels)
            scrollBy(top - scrollPixels);
        else if (top + kPresetCardHeight > scrollPixels + getHeight())
            scrollBy(top + kPresetCardHeight - scrollPixels - getHeight());
    }

    void setSelectedIndex(int idx, bool notify)
    {
        selectedIndex = idx;
        ensureSelectionVisible();
        repaint();

        if (notify && juce::isPositiveAndBelow(idx, static_cast<int>(visibleItems.size())))
            if (const auto* preset = visibleItems[static_cast<std::size_t>(idx)].preset)
                dialog.selectKomitesPreset(preset->id, false);
    }

    void moveSelection(int delta)
    {
        const int count = static_cast<int>(visibleItems.size());
        if (count == 0)
            return;

        const int start = selectedIndex < 0 ? 0 : selectedIndex;
        const int next = juce::jlimit(0, count - 1, start + delta);
        if (next != selectedIndex || selectedIndex < 0)
            setSelectedIndex(next, true);
    }

    std::vector<Item> allItems;
    std::vector<Item> visibleItems;
    juce::String activeFamily { "All" };
    int selectedIndex = -1;
    int hoveredIndex = -1;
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
/** The sheet's primary action, in the button's own colours, quiet when disabled. */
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

        g.setColour(enabled ? findColour(juce::TextButton::buttonColourId) : NormaLookAndFeel::colour(t.surface_chrome));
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
        if (focused || ! enabled) {
            g.setColour(NormaLookAndFeel::colour(focused ? t.line_ring : t.line_divider));
            g.drawRoundedRectangle(bounds, radius,
                                   focused ? norma::core::focus::width : norma::core::border::width);
        }

        g.setColour(enabled ? findColour(juce::TextButton::textColourOffId) : NormaLookAndFeel::colour(t.text_disabled));
        g.setFont(laf.makeFont(norma::core::text::strong));
        g.drawFittedText(getButtonText(),
                         getLocalBounds().reduced(px(norma::core::space::s8), 0),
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

    request.kind = options.initialKind;
    request.komitesStartLive = false;
    request.openKomitesEditor = true;
    request.trackCount = kMinTrackCount;
    request.inputChannel = 1;
    request.stereoInput = false;
    request.inputMonitoring = false;
    request.recordEnable = false;

    buildKindCards();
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

    drumsAndBassButton.setWantsKeyboardFocus(true);
    drumsAndBassButton.setTooltip("Makes two players at once, one for drums and one for bass. "
                                  "The style you picked plays its own part.");
    drumsAndBassButton.onClick = [this] {
        auto both = request;
        both.komitesDrumsAndBass = true;
        accept(both);
    };
    addChildComponent(drumsAndBassButton);

    request.patchId = idAt(options.patchIds, 0);
    request.audioPatchId = kAudioPatches[0].id;
    request.busSource = kBusSources[0].id;
    request.busEffect = idAt(options.busEffectIds, 0);

    syncKomitesPage();
    syncInstrumentPage();
    syncAudioPage();
    syncBusPage();

    refreshKomitesEngineStatus();
    applyThemeColours();
    setKind(request.kind);
    setSize(kSheetWidth, kSheetHeight);
    updateCreateState();

    if (options.getKomitesStatus)
        startTimer(kStatusPollMs);
}

NewTracksDialog::~NewTracksDialog()
{
    stopTimer();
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
        { "Komites", "Live AI player (Magenta)", KantusIcon::komitesSpark,
          &norma::kantus::DawColors::track_player, NewTracksRequest::Kind::komitesPlayer },
        { "Software Instrument", "Synth or sampler", KantusIcon::pianoRoll,
          &norma::kantus::DawColors::track_midi, NewTracksRequest::Kind::instrument },
        { "Audio", "Record mic or line", KantusIcon::audioWaveform,
          &norma::kantus::DawColors::track_audio, NewTracksRequest::Kind::audio },
        { "Aux / Bus", "Send and return", KantusIcon::busRouting,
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
    label.setFont(laf.makeFont(norma::core::text::label));
    label.setJustificationType(juce::Justification::centredLeft);
    label.setMinimumHorizontalScale(1.0f);
    addAndMakeVisible(label);
}

juce::File NewTracksDialog::komitesPreviewDir()
{
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
        .getChildFile("Kantus").getChildFile("komites").getChildFile("previews");
}

void NewTracksDialog::buildKomitesPage()
{
    komitesActionBtn.setWantsKeyboardFocus(true);
    komitesActionBtn.onClick = [this] {
        const auto state = komitesStatus.engine.state;
        if (state == komites::KomitesEngineService::State::notSetUp) {
            if (options.onOpenKomitesSettings)
                options.onOpenKomitesSettings();
        } else if (options.onStartKomitesEngine) {
            options.onStartKomitesEngine();
            refreshKomitesEngineStatus();
        }
    };
    addChildComponent(komitesActionBtn);

    auto addFamilyPill = [this](const juce::String& family) {
        auto btn = std::make_unique<juce::TextButton>(family);
        btn->setClickingTogglesState(false);
        btn->setWantsKeyboardFocus(true);
        btn->onClick = [this, family] { applyKomitesFamilyFilter(family); };
        addAndMakeVisible(*btn);
        komitesFamilyButtons.push_back(std::move(btn));
    };

    addFamilyPill("All");
    for (const auto& group : komites::ui::presetGroups())
        addFamilyPill(group.family);

    komitesPicker = std::make_unique<PresetPicker>(*this);
    addAndMakeVisible(*komitesPicker);

    addCaption(komitesPromptLabel, "Style Prompt");

    komitesStyleEditor.setMultiLine(false);
    komitesStyleEditor.setReturnKeyStartsNewLine(false);
    komitesStyleEditor.setTextToShowWhenEmpty("Describe the instrument and groove for Magenta...",
                                              NormaLookAndFeel::colour(laf.theme().text_tertiary));
    komitesStyleEditor.onTextChange = [this] {
        request.komitesStylePrompt = komitesStyleEditor.getText();
        updateCreateState();
    };
    addAndMakeVisible(komitesStyleEditor);

    addCaption(komitesRoleLabel, "Role");

    juce::StringArray roleLabels;
    for (const auto& r : kKomitesRoles)
        roleLabels.add(r.label);
    komitesRoleSegments = std::make_unique<SegmentControl>(laf, roleLabels, nextRadioGroupId());
    komitesRoleSegments->onChange = [this](int index) {
        const int clamped = juce::jlimit(0, kKomitesRoleCount - 1, index);
        request.komitesRole = kKomitesRoles[clamped].role;
    };
    addAndMakeVisible(*komitesRoleSegments);

    addCaption(komitesListenLabel, "Listens to");
    komitesListenBox.addItem("Everything else", 1);
    komitesListenBox.addItem("Live inputs", 2);
    komitesListenBox.addItem("Recorded tracks", 3);
    komitesListenBox.addItem("Nothing", 4);
    komitesListenBox.setSelectedId(1, juce::dontSendNotification);
    komitesListenBox.onChange = [this] {
        request.komitesListenPreset = juce::jlimit(0, 3, komitesListenBox.getSelectedId() - 1);
    };
    addAndMakeVisible(komitesListenBox);

    komitesPreviewBtn.setWantsKeyboardFocus(true);
    komitesPreviewBtn.onClick = [this] {
        const auto* preset = komites::KomitesPresets::find(request.komitesPresetId);
        if (preset == nullptr)
            return;

        if (auto preview = komites::ui::previewFile(komitesPreviewDir(), *preset))
            if (options.playPreviewFile)
                options.playPreviewFile(*preview);
    };
    addChildComponent(komitesPreviewBtn);

    komitesStartLiveToggle.setWantsKeyboardFocus(true);
    komitesStartLiveToggle.onClick = [this] {
        request.komitesStartLive = komitesStartLiveToggle.getToggleState();
    };
    addAndMakeVisible(komitesStartLiveToggle);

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

void NewTracksDialog::applyKomitesFamilyFilter(const juce::String& family)
{
    activeKomitesFamily = family.isEmpty() ? juce::String("All") : family;
    if (komitesPicker != nullptr)
        komitesPicker->setFamilyFilter(activeKomitesFamily);
    applyThemeColours();
    repaint();
}

void NewTracksDialog::timerCallback()
{
    if (request.kind == NewTracksRequest::Kind::komitesPlayer && options.getKomitesStatus)
        refreshKomitesEngineStatus();
}

void NewTracksDialog::refreshKomitesEngineStatus()
{
    if (! options.getKomitesStatus) {
        hasKomitesStatus = false;
        komitesActionBtn.setVisible(false);
        return;
    }

    komitesStatus = options.getKomitesStatus();
    hasKomitesStatus = true;

    const bool showKomites = request.kind == NewTracksRequest::Kind::komitesPlayer;
    const auto state = komitesStatus.engine.state;
    const bool needsStart = state == komites::KomitesEngineService::State::stopped;
    const bool needsSettings = state == komites::KomitesEngineService::State::notSetUp;
    const bool canRetry = needsStart && komitesStatus.engine.message.isNotEmpty();

    if (needsSettings) {
        komitesActionBtn.setButtonText("Settings...");
        komitesActionBtn.setEnabled(options.onOpenKomitesSettings != nullptr);
    } else if (canRetry) {
        komitesActionBtn.setButtonText("Retry");
        komitesActionBtn.setEnabled(options.onStartKomitesEngine != nullptr);
    } else {
        komitesActionBtn.setButtonText("Start Engine");
        komitesActionBtn.setEnabled(options.onStartKomitesEngine != nullptr);
    }

    komitesActionBtn.setVisible(showKomites && (needsStart || needsSettings));
    if (showKomites)
        repaint(komitesBannerBounds);
}

bool NewTracksDialog::selectKomitesPreset(const juce::String& presetId, bool updateList)
{
    if (komitesPicker == nullptr || ! komitesPicker->hasPreset(presetId))
        return false;

    request.komitesPresetId = presetId;
    if (const auto* preset = komites::KomitesPresets::find(presetId)) {
        request.komitesStylePrompt = preset->prompt;
        request.komitesRole = preset->role;
    }

    if (updateList) {
        komitesPicker->selectPreset(presetId);
        activeKomitesFamily = komitesPicker->getFamilyFilter();
    }

    syncKomitesPage();
    applyThemeColours();
    updateCreateState();
    return true;
}

void NewTracksDialog::syncKomitesPage()
{
    komitesStyleEditor.setText(request.komitesStylePrompt, juce::dontSendNotification);
    if (komitesRoleSegments != nullptr)
        komitesRoleSegments->select(indexOfKomitesRole(request.komitesRole), false);
    komitesListenBox.setSelectedId(juce::jlimit(0, 3, request.komitesListenPreset) + 1,
                                   juce::dontSendNotification);
    komitesStartLiveToggle.setToggleState(request.komitesStartLive, juce::dontSendNotification);
    komitesOpenToggle.setToggleState(request.openKomitesEditor, juce::dontSendNotification);

    const auto* preset = komites::KomitesPresets::find(request.komitesPresetId);
    const bool hasPreview = preset != nullptr
                            && options.playPreviewFile != nullptr
                            && komites::ui::previewFile(komitesPreviewDir(), *preset).has_value();
    komitesPreviewBtn.setEnabled(hasPreview);
    komitesPreviewBtn.setVisible(request.kind == NewTracksRequest::Kind::komitesPlayer && hasPreview);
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
    updateCreateButtonLabel();
    updateCreateState();
    applyThemeColours();
    resized();
    repaint();
}

void NewTracksDialog::updateCreateButtonLabel()
{
    if (createButton == nullptr)
        return;

    switch (request.kind) {
        case NewTracksRequest::Kind::komitesPlayer: createButton->setButtonText("Create Player"); break;
        case NewTracksRequest::Kind::instrument: createButton->setButtonText("Create Instrument"); break;
        case NewTracksRequest::Kind::audio: createButton->setButtonText("Create Audio Track"); break;
        case NewTracksRequest::Kind::bus: createButton->setButtonText("Create Bus"); break;
    }
}

void NewTracksDialog::updatePageVisibility()
{
    const auto kind = request.kind;
    const bool komitesPlayer = kind == NewTracksRequest::Kind::komitesPlayer;
    const bool instrument = kind == NewTracksRequest::Kind::instrument;
    const bool audio = kind == NewTracksRequest::Kind::audio;
    const bool bus = kind == NewTracksRequest::Kind::bus;

    for (auto& btn : komitesFamilyButtons)
        btn->setVisible(komitesPlayer);
    komitesPicker->setVisible(komitesPlayer);
    drumsAndBassButton.setVisible(komitesPlayer);
    komitesPromptLabel.setVisible(komitesPlayer);
    komitesStyleEditor.setVisible(komitesPlayer);
    komitesRoleLabel.setVisible(komitesPlayer);
    komitesRoleSegments->setVisible(komitesPlayer);
    komitesListenLabel.setVisible(komitesPlayer);
    komitesListenBox.setVisible(komitesPlayer);
    komitesStartLiveToggle.setVisible(komitesPlayer);
    komitesOpenToggle.setVisible(komitesPlayer);

    const auto* preset = komites::KomitesPresets::find(request.komitesPresetId);
    const bool hasPreview = preset != nullptr
                            && options.playPreviewFile != nullptr
                            && komites::ui::previewFile(komitesPreviewDir(), *preset).has_value();
    komitesPreviewBtn.setVisible(komitesPlayer && hasPreview);

    if (komitesPlayer && hasKomitesStatus) {
        const auto state = komitesStatus.engine.state;
        const bool needsAction = state == komites::KomitesEngineService::State::stopped
                                 || state == komites::KomitesEngineService::State::notSetUp;
        komitesActionBtn.setVisible(needsAction);
    } else {
        komitesActionBtn.setVisible(false);
    }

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
        case NewTracksRequest::Kind::komitesPlayer:
            return komites::KomitesPresets::find(request.komitesPresetId) != nullptr
                   || request.komitesStylePrompt.trim().isNotEmpty();

        case NewTracksRequest::Kind::audio:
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
void NewTracksDialog::accept() { accept(request); }

void NewTracksDialog::accept(const NewTracksRequest& chosen)
{
    if (! createEnabled())
        return;

    if (onAccept)
        onAccept(chosen);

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

void NewTracksDialog::acceptForTest() { accept(); }
NewTracksRequest NewTracksDialog::getRequestForTest() const { return request; }
void NewTracksDialog::selectKindForTest(NewTracksRequest::Kind kind) { setKind(kind); }
bool NewTracksDialog::isCreateEnabledForTest() const { return createEnabled(); }

NewTracksRequest::Kind NewTracksDialog::getKindCardKindForTest(int cardIndex) const
{
    if (! juce::isPositiveAndBelow(cardIndex, kKindCardCount))
        return request.kind;
    return kindCardKinds[static_cast<std::size_t>(cardIndex)];
}

bool NewTracksDialog::isKindCardSelectedForTest(int cardIndex) const
{
    if (! juce::isPositiveAndBelow(cardIndex, kKindCardCount))
        return false;
    const auto* card = kindCards[static_cast<std::size_t>(cardIndex)].get();
    return card != nullptr && card->isCardSelected();
}

juce::StringArray NewTracksDialog::getKindCardTitleLinesForTest(int cardIndex) const
{
    if (! juce::isPositiveAndBelow(cardIndex, kKindCardCount))
        return {};
    const auto* card = kindCards[static_cast<std::size_t>(cardIndex)].get();
    return card != nullptr ? card->getTitleLines() : juce::StringArray {};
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

    for (auto* label : { &instrumentPatchLabel, &trackCountLabel, &inputLabel, &inputModeLabel,
                         &audioPatchLabel, &busSourceLabel, &busEffectLabel,
                         &komitesPromptLabel, &komitesRoleLabel, &komitesListenLabel }) {
        label->setFont(laf.makeFont(norma::core::text::label));
        label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
    }

    trackCountValue.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_primary));
    trackCountValue.setFont(laf.makeFont(norma::core::text::label));

    komitesStyleEditor.setFont(laf.makeFont(norma::core::text::label));
    komitesStyleEditor.setColour(juce::TextEditor::backgroundColourId,
                                 NormaLookAndFeel::colour(t.surface_sunken));
    komitesStyleEditor.setColour(juce::TextEditor::textColourId,
                                 NormaLookAndFeel::colour(t.text_primary));
    komitesStyleEditor.setColour(juce::TextEditor::outlineColourId,
                                 NormaLookAndFeel::colour(t.line_divider));
    komitesStyleEditor.setColour(juce::TextEditor::focusedOutlineColourId,
                                 NormaLookAndFeel::colour(t.line_ring));
    komitesStyleEditor.setTextToShowWhenEmpty("Describe the instrument and groove for Magenta...",
                                              NormaLookAndFeel::colour(t.text_tertiary));

    for (auto* toggle : { &libraryToggle, &monitorToggle, &recordToggle,
                          &komitesStartLiveToggle, &komitesOpenToggle }) {
        toggle->setColour(juce::ToggleButton::textColourId,
                          NormaLookAndFeel::colour(t.text_secondary));
    }

    for (auto* box : { &instrumentPatchBox, &inputBox, &audioPatchBox,
                       &busEffectBox, &komitesListenBox }) {
        box->setColour(juce::ComboBox::textColourId, NormaLookAndFeel::colour(t.text_primary));
        box->setColour(juce::ComboBox::backgroundColourId,
                       NormaLookAndFeel::colour(t.surface_raised));
        box->setColour(juce::ComboBox::outlineColourId, NormaLookAndFeel::colour(t.line_divider));
    }

    for (auto* button : { &trackCountDown, &trackCountUp, &cancelButton, &drumsAndBassButton,
                          &komitesPreviewBtn, &komitesActionBtn }) {
        button->setColour(juce::TextButton::buttonColourId,
                          NormaLookAndFeel::colour(t.surface_raised));
        button->setColour(juce::TextButton::textColourOffId,
                          NormaLookAndFeel::colour(t.text_secondary));
    }

    for (auto& btn : komitesFamilyButtons) {
        const bool isActive = btn->getButtonText() == activeKomitesFamily;
        btn->setColour(juce::TextButton::buttonColourId,
                       NormaLookAndFeel::colour(isActive ? t.accent_fill : t.surface_raised));
        btn->setColour(juce::TextButton::textColourOffId,
                       NormaLookAndFeel::colour(isActive ? t.accent_onFill : t.text_secondary));
    }

    if (createButton != nullptr) {
        // Magenta for a Magenta player, cyan for every track the user plays.
        const bool isPlayer = request.kind == NewTracksRequest::Kind::komitesPlayer;
        createButton->setColour(juce::TextButton::buttonColourId,
                                NormaLookAndFeel::colour(isPlayer ? laf.daw().ai_fill : t.accent_fill));
        createButton->setColour(juce::TextButton::textColourOffId,
                                NormaLookAndFeel::colour(isPlayer ? laf.daw().ai_onFill : t.accent_onFill));
    }

    for (auto& segment : { inputModeSegments.get(), busSourceSegments.get(), komitesRoleSegments.get() })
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

    g.setColour(NormaLookAndFeel::colour(t.surface_chrome));
    g.fillRoundedRectangle(bounds, norma::core::radius::md);
    g.setColour(NormaLookAndFeel::colour(t.line_edge));
    g.drawRoundedRectangle(bounds, norma::core::radius::md, norma::core::border::width);

    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::title));
    text_fit::drawSingleLine(g, "New Tracks", titleBounds, juce::Justification::centredLeft);

    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::label));
    text_fit::drawSingleLine(g, "Choose a track kind, then configure its settings.", subtitleBounds,
                             juce::Justification::centredLeft);

    // Recessed settings panel enclosing the active kind's controls.
    if (! settingsCardBounds.isEmpty()) {
        const auto cardF = settingsCardBounds.toFloat().reduced(norma::core::border::width * 0.5f);
        g.setColour(NormaLookAndFeel::colour(t.surface_base));
        g.fillRoundedRectangle(cardF, norma::core::radius::md);
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.drawRoundedRectangle(cardF, norma::core::radius::md, norma::core::border::width);
    }

    juce::String caption;
    switch (request.kind) {
        case NewTracksRequest::Kind::komitesPlayer: caption = "MAGENTA REALTIME PLAYER"; break;
        case NewTracksRequest::Kind::instrument: caption = "SOFTWARE INSTRUMENT SETTINGS"; break;
        case NewTracksRequest::Kind::audio: caption = "AUDIO TRACK SETTINGS"; break;
        case NewTracksRequest::Kind::bus: caption = "AUX / BUS SETTINGS"; break;
    }

    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::label));
    text_fit::drawSingleLine(g, caption, settingsCaptionBounds, juce::Justification::centredLeft);

    // Live Magenta RealTime engine status banner on the Komites page.
    if (request.kind == NewTracksRequest::Kind::komitesPlayer && ! komitesBannerBounds.isEmpty()) {
        const auto bf = komitesBannerBounds.toFloat().reduced(norma::core::border::width * 0.5f);
        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRoundedRectangle(bf, norma::core::radius::sm);
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.drawRoundedRectangle(bf, norma::core::radius::sm, norma::core::border::width);

        std::uint32_t dotToken = t.status_idle;
        const auto sep = juce::String::fromUTF8(" \xC2\xB7 ");
        juce::String text = "Magenta RealTime" + sep + "Engine status unavailable";
        float progress = -1.0f;

        if (hasKomitesStatus) {
            const auto& st = komitesStatus.engine;
            const int freeVoices = std::max(0, komitesStatus.maxVoices - komitesStatus.activeVoices);
            switch (st.state) {
                case komites::KomitesEngineService::State::ready: {
                    dotToken = t.status_done;
                    const float ms = st.p95FrameMs > 0.0f ? st.p95FrameMs : st.frameMs;
                    text = "Magenta RealTime" + sep + "Ready";
                    if (ms > 0.0f)
                        text += sep + juce::String(juce::roundToInt(ms)) + " ms";
                    text += sep + juce::String(freeVoices) + "/"
                            + juce::String(std::max(1, komitesStatus.maxVoices)) + " GPU voices free";
                    break;
                }
                case komites::KomitesEngineService::State::starting: {
                    dotToken = t.status_working;
                    const int pct = juce::jlimit(0, 100, juce::roundToInt(st.progress * 100.0f));
                    text = "Magenta RealTime" + sep + "Warming up " + juce::String(pct) + "%";
                    progress = juce::jlimit(0.0f, 1.0f, st.progress);
                    break;
                }
                case komites::KomitesEngineService::State::restarting: {
                    dotToken = t.status_working;
                    text = "Magenta RealTime" + sep + "Restarting in "
                           + juce::String(std::max(0, juce::roundToInt(st.retryInSeconds))) + " s";
                    break;
                }
                case komites::KomitesEngineService::State::notSetUp: {
                    dotToken = t.status_blocked;
                    text = "Magenta RealTime" + sep + "Not configured";
                    if (st.message.isNotEmpty())
                        text += sep + st.message;
                    break;
                }
                case komites::KomitesEngineService::State::stopped: {
                    if (st.message.isNotEmpty()) {
                        dotToken = t.status_failed;
                        text = "Magenta RealTime" + sep + "Stopped" + sep + komites::ui::shortReason(st.message);
                    } else {
                        dotToken = t.status_idle;
                        text = "Magenta RealTime" + sep + "Off" + sep
                               + "starts automatically when you create a player";
                    }
                    break;
                }
            }
        }

        auto inner = komitesBannerBounds.reduced(px(norma::core::space::s8), 0);
        if (komitesActionBtn.isVisible())
            inner.removeFromRight(komitesActionBtn.getWidth() + px(norma::core::space::s8));

        const float dotSide = norma::core::space::s8;
        const auto dotArea = inner.removeFromLeft(px(dotSide + norma::core::space::s4));
        g.setColour(NormaLookAndFeel::colour(dotToken));
        g.fillEllipse(dotArea.getX() + norma::core::space::s2,
                      dotArea.toFloat().getCentreY() - dotSide * 0.5f,
                      dotSide, dotSide);

        g.setColour(NormaLookAndFeel::colour(t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::label));
        text_fit::drawSingleLine(g, text, inner, juce::Justification::centredLeft);

        if (progress >= 0.0f) {
            const float barH = norma::core::space::s2;
            const auto track = juce::Rectangle<float>(bf.getX() + norma::core::space::s4,
                                                      bf.getBottom() - barH - norma::core::border::width,
                                                      std::max(0.0f, bf.getWidth() - norma::core::space::s8),
                                                      barH);
            g.setColour(NormaLookAndFeel::colour(t.surface_raised));
            g.fillRect(track);
            g.setColour(NormaLookAndFeel::colour(t.status_working));
            g.fillRect(track.withWidth(track.getWidth() * progress));
        }
    }

    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(px(norma::core::space::s16), settingsDividerY,
               getWidth() - px(norma::core::space::s32), px(norma::core::border::width));

    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::label));
    text_fit::drawSingleLine(g, "Enter creates, Esc cancels", hintBounds,
                             juce::Justification::centredLeft);
}

//==============================================================================
namespace {

struct RowCursor {
    juce::Rectangle<int> area;
    int captionWidth = 0;
    int controlWidth = 0;

    juce::Rectangle<int> nextRow()
    {
        auto row = area.removeFromTop(px(norma::core::size::controlMd));
        area.removeFromTop(px(norma::core::space::s8));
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
    subtitleBounds = area.removeFromTop(px(norma::core::text::label.lineHeight));
    area.removeFromTop(px(norma::core::space::s12));

    auto cardsRow = area.removeFromTop(kCardHeight);
    const int cardGap = px(norma::core::space::s8);
    const int cardW = std::max(1, (cardsRow.getWidth() - cardGap * (kKindCardCount - 1)) / kKindCardCount);
    int cardX = cardsRow.getX();

    for (int i = 0; i < kKindCardCount; ++i) {
        const int w = (i + 1 == kKindCardCount) ? (cardsRow.getRight() - cardX) : cardW;
        kindCards[static_cast<std::size_t>(i)]->setBounds(cardX, cardsRow.getY(), w, kCardHeight);
        cardX += w + cardGap;
    }

    area.removeFromTop(px(norma::core::space::s12));

    auto footer = area.removeFromBottom(px(norma::core::size::controlLg));
    area.removeFromBottom(px(norma::core::space::s12));
    settingsDividerY = area.getBottom();
    area.removeFromBottom(px(norma::core::space::s12));

    const int primaryWidth = px(norma::core::space::s48 * 3.0f);
    const int cancelWidth = px(norma::core::space::s48 * 2.0f);
    createButton->setBounds(footer.removeFromRight(primaryWidth));
    footer.removeFromRight(px(norma::core::space::s8));
    if (request.kind == NewTracksRequest::Kind::komitesPlayer) {
        drumsAndBassButton.setBounds(footer.removeFromRight(px(norma::core::space::s48 * 4.0f)));
        footer.removeFromRight(px(norma::core::space::s8));
    }
    cancelButton.setBounds(footer.removeFromRight(cancelWidth));
    hintBounds = footer;

    settingsCardBounds = area;
    auto inner = settingsCardBounds.reduced(px(norma::core::space::s12));
    settingsCaptionBounds = inner.removeFromTop(px(norma::core::text::label.lineHeight));
    inner.removeFromTop(px(norma::core::space::s8));

    layoutKomitesPage(inner);
    layoutInstrumentPage(inner);
    layoutAudioPage(inner);
    layoutBusPage(inner);
}

void NewTracksDialog::layoutKomitesPage(juce::Rectangle<int> area)
{
    if (komitesPicker == nullptr)
        return;

    const int gap4 = px(norma::core::space::s4);
    const int gap6 = px(norma::core::space::s6);
    const int gap8 = px(norma::core::space::s8);
    const int ctrlSm = px(norma::core::size::controlSm);
    const int ctrlMd = px(norma::core::size::controlMd);

    // 1. Live Magenta RealTime status banner at top.
    komitesBannerBounds = area.removeFromTop(ctrlMd);
    auto bannerInner = komitesBannerBounds.reduced(gap4, px(norma::core::space::s2));
    komitesActionBtn.setBounds(bannerInner.removeFromRight(px(norma::core::space::s48 * 2.0f)));
    area.removeFromTop(gap6);

    // 2. Family filter pills (measured with the button font; wraps to a second row when narrow).
    komitesFilterRowBounds = area.removeFromTop(ctrlSm);
    int pillX = komitesFilterRowBounds.getX();
    int pillY = komitesFilterRowBounds.getY();
    for (auto& btn : komitesFamilyButtons) {
        const auto pillFont = laf.getTextButtonFont(*btn, ctrlSm);
        const int pillW = std::max(px(norma::core::space::s32),
                                   juce::roundToInt(text_fit::widthOf(pillFont, btn->getButtonText()))
                                       + px(norma::core::space::s16));
        if (pillX > komitesFilterRowBounds.getX() && pillX + pillW > komitesFilterRowBounds.getRight()) {
            pillX = komitesFilterRowBounds.getX();
            area.removeFromTop(gap4);
            const auto nextRow = area.removeFromTop(ctrlSm);
            pillY = nextRow.getY();
            komitesFilterRowBounds.setBottom(nextRow.getBottom());
        }
        btn->setBounds(pillX, pillY, std::min(pillW, komitesFilterRowBounds.getWidth()), ctrlSm);
        pillX += pillW + gap4;
    }
    area.removeFromTop(gap6);

    // 3. Footer toggles at bottom.
    auto toggleRow = area.removeFromBottom(ctrlSm);
    komitesStartLiveToggle.setBounds(toggleRow.removeFromLeft(px(norma::core::space::s48 * 3.0f)));
    toggleRow.removeFromLeft(gap8);
    komitesOpenToggle.setBounds(toggleRow.removeFromLeft(px(norma::core::space::s48 * 3.0f)));
    komitesPreviewBtn.setBounds(toggleRow.removeFromRight(px(norma::core::space::s48 * 2.2f)));
    area.removeFromBottom(gap6);

    // 4. Role + Listens To row.
    auto routingRow = area.removeFromBottom(ctrlSm);
    komitesRoleLabel.setBounds(routingRow.removeFromLeft(px(norma::core::space::s32 + norma::core::space::s4)));
    komitesRoleSegments->setBounds(routingRow.removeFromLeft(px(norma::core::space::s48 * 4.5f)));
    routingRow.removeFromLeft(px(norma::core::space::s16));
    komitesListenLabel.setBounds(routingRow.removeFromLeft(px(norma::core::space::s48 * 1.4f)));
    komitesListenBox.setBounds(routingRow);
    area.removeFromBottom(gap6);

    // 5. Editable Magenta Style Prompt row.
    auto promptRow = area.removeFromBottom(ctrlMd);
    komitesPromptLabel.setBounds(promptRow.removeFromLeft(px(norma::core::space::s48 * 1.9f)));
    promptRow.removeFromLeft(gap4);
    komitesStyleEditor.setBounds(promptRow);
    area.removeFromBottom(gap6);

    // 6. Scrollable 2-column preset grid takes the remaining space.
    komitesPicker->setBounds(area);
}

void NewTracksDialog::layoutInstrumentPage(juce::Rectangle<int> area)
{
    RowCursor rows { area,
                     px(norma::core::space::s48 * 2.4f),
                     std::min(px(norma::core::space::s48 * 8.0f), area.getWidth() - px(norma::core::space::s48 * 2.8f)) };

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
    const int capW = px(norma::core::space::s48 * 2.2f);
    const int modeW = px(norma::core::space::s48 * 2.8f);
    const int chanLabelW = px(norma::core::space::s48 * 1.4f);
    const int inputW = std::max(px(norma::core::space::s48 * 3.0f),
                                std::min(px(norma::core::space::s48 * 6.0f),
                                         area.getWidth() - capW - modeW - chanLabelW - px(norma::core::space::s32)));

    RowCursor rows { area, capW, inputW };

    const auto inputRow = rows.nextRow();
    inputLabel.setBounds(rows.caption(inputRow));
    auto inputControls = inputRow;
    inputControls.removeFromLeft(capW + px(norma::core::space::s8));
    inputBox.setBounds(inputControls.removeFromLeft(inputW));
    inputControls.removeFromLeft(px(norma::core::space::s12));
    inputModeLabel.setBounds(inputControls.removeFromLeft(chanLabelW));
    inputModeSegments->setBounds(inputControls.removeFromLeft(std::min(modeW, inputControls.getWidth())));

    const auto patchRow = rows.nextRow();
    audioPatchLabel.setBounds(rows.caption(patchRow));
    audioPatchBox.setBounds(rows.control(patchRow, inputW));

    auto togglesRow = rows.nextRow();
    togglesRow.removeFromLeft(capW + px(norma::core::space::s8));
    monitorToggle.setBounds(togglesRow.removeFromLeft(px(norma::core::space::s48 * 3.0f)));
    togglesRow.removeFromLeft(px(norma::core::space::s16));
    recordToggle.setBounds(togglesRow);
}

void NewTracksDialog::layoutBusPage(juce::Rectangle<int> area)
{
    const int capW = px(norma::core::space::s48 * 2.2f);
    const int ctrlW = std::min(px(norma::core::space::s48 * 8.0f),
                               std::max(px(norma::core::space::s48 * 3.0f), area.getWidth() - capW - px(norma::core::space::s16)));
    RowCursor rows { area, capW, ctrlW };

    const auto sourceRow = rows.nextRow();
    busSourceLabel.setBounds(rows.caption(sourceRow));
    busSourceSegments->setBounds(rows.control(sourceRow, ctrlW));

    const auto effectRow = rows.nextRow();
    busEffectLabel.setBounds(rows.caption(effectRow));
    busEffectBox.setBounds(rows.control(effectRow, ctrlW));
}

} // namespace kantus
