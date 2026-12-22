#include "ui/views/KomitesJamView.h"

#include "engine/AudioSession.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesPresets.h"
#include "engine/ProjectController.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace kantus::komites {

namespace {

int px (float value) noexcept
{
    return static_cast<int> (std::lround (value));
}

/** The player's style in its own words: the style text, else its preset's prompt. */
juce::String jamStyleWords (const KomitesController::PlayerState& state)
{
    if (state.styleText.isNotEmpty())
        return state.styleText;

    if (const auto* preset = KomitesPresets::find (state.presetId))
        return preset->prompt;

    return "Magenta player";
}

juce::String middleDot()
{
    return juce::String::fromUTF8 (" \xc2\xb7 ");
}

juce::String minusSign()
{
    return juce::String::fromUTF8 ("\xe2\x88\x92");
}

juce::String ellipsis()
{
    return juce::String::fromUTF8 ("\xe2\x80\xa6");
}

juce::String solidDot()
{
    return juce::String::fromUTF8 ("\xe2\x97\x8f");
}

juce::String hollowDot()
{
    return juce::String::fromUTF8 ("\xe2\x97\x8b");
}

juce::Colour colourOf (std::uint32_t token)
{
    return NormaLookAndFeel::colour (token);
}

juce::String memoryText() { return "Kantus keeps the last 2 minutes until you stop."; }
juce::String emptyText() { return "To jam, add a Magenta player."; }

void joinSegments (juce::Button& left, juce::Button& middle, juce::Button& right)
{
    left.setConnectedEdges (juce::Button::ConnectedOnRight);
    middle.setConnectedEdges (juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
    right.setConnectedEdges (juce::Button::ConnectedOnLeft);
}

} // namespace

//==================================================================================================
struct KomitesJamView::Impl final
{
    Impl (KomitesJamView& owner, AudioSession& audioSession, NormaLookAndFeel& lookAndFeel);
    ~Impl();

    static constexpr int kBins = 120;
    static constexpr double kWindowSeconds = 120.0;
    static constexpr double kMinKeepSeconds = 1.0;

    /** One player: its words, its lane and the buttons for its part. */
    struct PlayerRow
    {
        te::EditItemID id;
        juce::String name, style, role;
        KomitesEngineService::PlayerLiveState live = KomitesEngineService::PlayerLiveState::off;
        std::vector<float> peaks;

        std::array<std::unique_ptr<juce::TextButton>, 3> roleButtons;
        juce::Rectangle<int> bounds, nameBounds, detailBounds, laneBounds;
    };

    juce::Array<te::AudioTrack*> findPlayers() const;
    void refreshNow();
    void syncRows (const juce::Array<te::AudioTrack*>& players);
    void styleButtons();
    void styleSegment (juce::TextButton& button, bool on);
    void layoutAll();
    int neededHeight() const;
    void paintAll (juce::Graphics& g);
    void paintLane (juce::Graphics& g, juce::Rectangle<int> bounds,
                    const std::vector<float>& values, juce::Colour colour);
    void paintRowWords (juce::Graphics& g, juce::Rectangle<int> name, juce::Rectangle<int> detail,
                        const juce::String& title, const juce::String& state, juce::Colour stateColour,
                        const juce::String& words);
    void paintAxis (juce::Graphics& g);
    void notify (const juce::String& text);
    bool keepNow();
    void applyRole (te::EditItemID player, ui::RoleToggle which);
    void applySpan (int index);
    juce::String heardText (bool& any) const;
    double spanSeconds() const;
    juce::String spanWord() const;
    /** What Keep takes now: the chosen span, or all there is when less has played. */
    double keepSeconds() const { return std::min (spanSeconds(), seconds); }
    bool keepsAll() const { return seconds < spanSeconds(); }

    KomitesJamView& view;
    AudioSession& session;
    NormaLookAndFeel& laf;

    std::vector<std::unique_ptr<PlayerRow>> rows;
    juce::String youText;
    bool youAny = false;
    std::vector<float> youPeaks;
    double seconds = 0.0;

    juce::TextButton endButton { "Stop jamming" };
    juce::TextButton newPlayerButton;
    juce::Rectangle<int> headerBounds, headerRuleBounds, titleBounds, badgeBounds, emptyTextBounds;

    juce::Rectangle<int> cardBounds, lanesBounds, axisBounds;
    juce::Rectangle<int> youBounds, youNameBounds, youDetailBounds, youLaneBounds;

    std::array<juce::TextButton, 3> spanButtons;
    juce::ToggleButton tempoToggle { "Use its tempo for the song" };
    juce::Rectangle<int> keepLabelBounds, keepMetaBounds;

    int spanIndex = 0;
    juce::String lastNotice;
    bool refreshing = false;
    bool tempoChosen = false; // someone clicked the box

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Impl)
};

//==================================================================================================
KomitesJamView::Impl::Impl (KomitesJamView& owner, AudioSession& audioSession,
                            NormaLookAndFeel& lookAndFeel)
    : view (owner), session (audioSession), laf (lookAndFeel)
{
    static constexpr std::array<const char*, 3> spanNames { "30 s", "1 min", "2 min" };

    for (size_t i = 0; i < spanButtons.size(); ++i)
    {
        spanButtons[i].setButtonText (spanNames[i]);
        spanButtons[i].onClick = [this, i] { applySpan (static_cast<int> (i)); };
        view.addAndMakeVisible (spanButtons[i]);
    }

    joinSegments (spanButtons[0], spanButtons[1], spanButtons[2]);
    tempoToggle.onClick = [this] { tempoChosen = true; };
    view.addAndMakeVisible (tempoToggle);

    endButton.onClick = [this]
    {
        if (view.onJamEnded != nullptr)
            view.onJamEnded();
    };
    view.addAndMakeVisible (endButton);

    newPlayerButton.setButtonText ("New player" + ellipsis());
    newPlayerButton.onClick = [this]
    {
        if (view.onNewPlayer != nullptr)
            view.onNewPlayer();
    };
    view.addAndMakeVisible (newPlayerButton);

    view.startTimerHz (15);
}

KomitesJamView::Impl::~Impl()
{
    view.stopTimer();
}

//==================================================================================================
juce::Array<te::AudioTrack*> KomitesJamView::Impl::findPlayers() const
{
    auto* controller = session.getKomitesController();

    if (controller == nullptr)
        return {};

    auto players = controller->getJamPlayers();

    // Nobody is live (the engine is off, say): the player the tab was opened with.
    if (players.isEmpty() && view.trackId.isValid())
        if (auto* track = dynamic_cast<te::AudioTrack*> (te::findTrackForID (session.getEdit(), view.trackId)))
            if (KomitesController::isPlayerTrack (*track))
                players.add (track);

    return players;
}

void KomitesJamView::Impl::syncRows (const juce::Array<te::AudioTrack*>& players)
{
    bool same = static_cast<int> (rows.size()) == players.size();

    for (int i = 0; same && i < players.size(); ++i)
        same = rows[static_cast<size_t> (i)]->id == players.getUnchecked (i)->itemID;

    if (same)
        return;

    rows.clear();

    for (auto* track : players)
    {
        auto row = std::make_unique<PlayerRow>();
        row->id = track->itemID;

        static constexpr std::array<const char*, 3> names { "Bass", "Drums", "Other" };

        for (size_t i = 0; i < names.size(); ++i)
        {
            auto button = std::make_unique<juce::TextButton> (names[i]);
            button->onClick = [this, id = row->id, i] { applyRole (id, static_cast<ui::RoleToggle> (i)); };
            view.addAndMakeVisible (*button);
            row->roleButtons[i] = std::move (button);
        }

        joinSegments (*row->roleButtons[0], *row->roleButtons[1], *row->roleButtons[2]);
        rows.push_back (std::move (row));
    }

    styleButtons();
}

juce::String KomitesJamView::Impl::heardText (bool& any) const
{
    juce::StringArray parts;
    auto& project = session.getProjectController();

    if (auto* controller = session.getKomitesController())
        for (auto* track : controller->getJamInputTracks())
            parts.add (track->getName() + middleDot()
                       + project.describeTrackInput (project.getTrackInput (*track)));

    any = ! parts.isEmpty();

    if (any)
        return parts.joinIntoString (", ");

    auto* service = session.getKomitesService();

    return service != nullptr && service->getSettings().hardwareMonitoring
               ? juce::String ("The players hear nothing. Press R on a track so they hear it.")
               : juce::String ("The players hear nothing. Press I on a track so they hear it.");
}

double KomitesJamView::Impl::spanSeconds() const
{
    static constexpr double spans[] { 30.0, 60.0, 120.0 };
    return spans[juce::jlimit (0, 2, spanIndex)];
}

juce::String KomitesJamView::Impl::spanWord() const
{
    static const char* const words[] { "30 s", "1 min", "2 min" };
    return words[juce::jlimit (0, 2, spanIndex)];
}

//==================================================================================================
void KomitesJamView::Impl::refreshNow()
{
    if (refreshing)
        return;

    const juce::ScopedValueSetter<bool> guard (refreshing, true);

    // With nothing in the song yet, the jam is what sets its tempo.
    if (! tempoChosen)
    {
        const auto tracks = te::getAudioTracks (session.getEdit());
        tempoToggle.setToggleState (std::none_of (tracks.begin(), tracks.end(), [] (auto* track) { return ! track->getClips().isEmpty(); }),
                                    juce::dontSendNotification);
    }

    const auto rowCount = rows.size();
    const auto players = findPlayers();
    syncRows (players);

    auto* controller = session.getKomitesController();
    auto* service = session.getKomitesService();

    bool wordsChanged = rowCount != rows.size();
    auto set = [&wordsChanged] (auto& value, auto next)
    {
        wordsChanged = wordsChanged || value != next;
        value = std::move (next);
    };

    KomitesController::JamBand band;

    if (controller != nullptr)
        band = controller->getJamBand (players, kBins);

    bool any = false;
    set (youText, heardText (any));
    set (youAny, any);

    for (int i = 0; i < players.size(); ++i)
    {
        auto& row = *rows[static_cast<size_t> (i)];
        const auto& track = *players.getUnchecked (i);
        const auto state = controller->getState (track);

        set (row.name, track.getName());
        set (row.style, state ? jamStyleWords (*state) : juce::String ("Magenta player"));
        set (row.role, state ? state->role : juce::String());

        if (service != nullptr)
            set (row.live, service->getLiveState (track.itemID.toString()));

        for (size_t part = 0; part < row.roleButtons.size(); ++part)
            styleSegment (*row.roleButtons[part], ui::roleHas (row.role, static_cast<ui::RoleToggle> (part)));
    }

    bool lanesChanged = youPeaks != band.input || ! juce::approximatelyEqual (seconds, band.seconds);

    for (size_t i = 0; i < rows.size(); ++i)
    {
        lanesChanged = lanesChanged || rows[i]->peaks != band.players[i];
        rows[i]->peaks = std::move (band.players[i]);
    }

    youPeaks = std::move (band.input);
    seconds = band.seconds;

    const bool hasPlayers = ! rows.empty();

    for (auto& button : spanButtons)
        button.setVisible (hasPlayers);

    tempoToggle.setVisible (hasPlayers);

    if (rowCount != rows.size())
    {
        layoutAll();

        if (view.onHeightChanged != nullptr)
            view.onHeightChanged();
    }

    if (wordsChanged)
        view.repaint();
    else if (lanesChanged)
        view.repaint (lanesBounds);
}

void KomitesJamView::Impl::styleSegment (juce::TextButton& button, bool on)
{
    const auto& theme = laf.theme();
    button.setToggleState (on, juce::dontSendNotification);
    button.setColour (juce::TextButton::buttonColourId, colourOf (on ? theme.accent_fill : theme.surface_base));
    button.setColour (juce::TextButton::buttonOnColourId, colourOf (theme.accent_fill));
    button.setColour (juce::TextButton::textColourOffId, colourOf (on ? theme.accent_onFill : theme.text_secondary));
    button.setColour (juce::TextButton::textColourOnId, colourOf (theme.accent_onFill));
}

void KomitesJamView::Impl::styleButtons()
{
    const auto& theme = laf.theme();

    for (auto* button : { &endButton, &newPlayerButton })
    {
        button->setColour (juce::TextButton::buttonColourId, colourOf (theme.surface_raised));
        button->setColour (juce::TextButton::textColourOffId, colourOf (theme.text_secondary));
    }

    for (size_t i = 0; i < spanButtons.size(); ++i)
        styleSegment (spanButtons[i], static_cast<int> (i) == spanIndex);

    for (auto& row : rows)
        for (size_t part = 0; part < row->roleButtons.size(); ++part)
            styleSegment (*row->roleButtons[part], ui::roleHas (row->role, static_cast<ui::RoleToggle> (part)));
}

//==================================================================================================
namespace {

const int kLaneHeight = px (norma::core::space::s32 + norma::core::space::s4);
const int kLaneGap = px (norma::core::space::s6);
const int kWordsWidth = px (norma::core::space::s48 * 4.0f);
const int kPartWidth = px (norma::core::space::s48 * 3.0f);

} // namespace

int KomitesJamView::Impl::neededHeight() const
{
    return px (norma::core::size::bar) + px (norma::core::space::s12) * 3
           + (static_cast<int> (rows.size()) + 1) * (kLaneHeight + kLaneGap)
           + px (norma::core::size::controlSm) + px (norma::core::size::controlMd)
           + px (norma::core::space::s8) + px (norma::core::text::label.lineHeight)
           + px (norma::core::space::s8);
}

void KomitesJamView::Impl::layoutAll()
{
    auto area = view.getLocalBounds();
    const int control = px (norma::core::size::controlMd);

    headerBounds = area.removeFromTop (px (norma::core::size::bar));
    headerRuleBounds = headerBounds.removeFromBottom (px (norma::core::border::width));

    auto header = headerBounds.reduced (px (norma::core::space::s16), 0);
    titleBounds = header.removeFromLeft (px (norma::core::space::s48 * 1.2f));

    auto placeRight = [&] (juce::TextButton& button)
    {
        const int w = laf.fittedWidth (button);
        button.setBounds (header.removeFromRight (w).withSizeKeepingCentre (w, control));
        header.removeFromRight (px (norma::core::space::s8));
    };

    placeRight (endButton);

    if (! rows.empty())
        placeRight (newPlayerButton);

    badgeBounds = header.withTrimmedLeft (px (norma::core::space::s12));

    auto body = area.reduced (px (norma::core::space::s16), px (norma::core::space::s12));

    if (rows.empty())
    {
        emptyTextBounds = body.removeFromTop (px (norma::core::text::body.lineHeight * 1.5f));
        body.removeFromTop (px (norma::core::space::s8));
        const int w = laf.fittedWidth (newPlayerButton);
        newPlayerButton.setBounds (body.removeFromTop (control).removeFromLeft (w));
        return;
    }

    cardBounds = body.withHeight ((static_cast<int> (rows.size()) + 1) * (kLaneHeight + kLaneGap)
                                  + px (norma::core::size::controlSm));

    auto placeRow = [&] (juce::Rectangle<int>& name, juce::Rectangle<int>& detail, juce::Rectangle<int>& lane)
    {
        auto row = body.removeFromTop (kLaneHeight);
        body.removeFromTop (kLaneGap);

        auto words = row.removeFromLeft (kWordsWidth).withTrimmedRight (px (norma::core::space::s12));
        const int nameHeight = px (norma::core::text::body.lineHeight);
        const int detailHeight = px (norma::core::text::label.lineHeight);
        words = words.withSizeKeepingCentre (words.getWidth(), std::min (words.getHeight(), nameHeight + detailHeight));
        name = words.removeFromTop (nameHeight);
        detail = words;

        const auto part = row.removeFromRight (kPartWidth);
        lane = row.withTrimmedRight (px (norma::core::space::s12));
        return part;
    };

    placeRow (youNameBounds, youDetailBounds, youLaneBounds);

    for (auto& row : rows)
    {
        const auto part = placeRow (row->nameBounds, row->detailBounds, row->laneBounds)
                              .withSizeKeepingCentre (kPartWidth, control);

        for (int i = 0; i < 3; ++i)
            row->roleButtons[static_cast<size_t> (i)]->setBounds (
                part.withX (part.getX() + part.getWidth() * i / 3).withWidth (part.getWidth() / 3));
    }

    axisBounds = body.removeFromTop (px (norma::core::size::controlSm))
                     .withX (youLaneBounds.getX()).withWidth (youLaneBounds.getWidth());
    lanesBounds = youLaneBounds.getUnion (rows.back()->laneBounds);
    body.removeFromTop (px (norma::core::space::s12));

    auto keep = body.removeFromTop (control);
    keepLabelBounds = keep.removeFromLeft (kWordsWidth);

    for (auto& button : spanButtons)
        button.setBounds (keep.removeFromLeft (px (norma::core::space::s48)));

    keep.removeFromLeft (px (norma::core::space::s16));
    tempoToggle.setBounds (keep);

    body.removeFromTop (px (norma::core::space::s8));
    keepMetaBounds = body.removeFromTop (px (norma::core::text::label.lineHeight)).withTrimmedLeft (kWordsWidth);
}

//==================================================================================================
void KomitesJamView::Impl::paintLane (juce::Graphics& g, juce::Rectangle<int> bounds,
                                      const std::vector<float>& values, juce::Colour colour)
{
    // A hairline, so the time before someone played still reads as a lane.
    g.setColour (colourOf (laf.theme().line_divider));
    g.fillRect (bounds.getX(), bounds.getCentreY(), bounds.getWidth(),
                juce::jmax (1, px (norma::core::border::width)));

    g.setColour (colour);
    const int count = static_cast<int> (values.size());

    for (int b = 0; b < count; ++b)
    {
        const float peak = juce::jlimit (0.0f, 1.0f, values[static_cast<size_t> (b)]);

        if (peak <= 0.0f)
            continue;

        // Levels in dB from -48 to 0 dBFS, so a part played at -24 dB reads at half height.
        const float level = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (peak, -48.0f) + 48.0f) / 48.0f);
        const int x1 = bounds.getX() + bounds.getWidth() * b / count;
        const int x2 = bounds.getX() + bounds.getWidth() * (b + 1) / count;
        const int h = juce::jmax (2, px (level * static_cast<float> (bounds.getHeight())));
        g.fillRect (x1, bounds.getCentreY() - h / 2, juce::jmax (1, x2 - x1 - 1), h);
    }
}

void KomitesJamView::Impl::paintRowWords (juce::Graphics& g, juce::Rectangle<int> name,
                                          juce::Rectangle<int> detail, const juce::String& title,
                                          const juce::String& state, juce::Colour stateColour,
                                          const juce::String& words)
{
    const auto& theme = laf.theme();
    g.setFont (laf.makeFont (norma::core::text::body));
    g.setColour (colourOf (theme.text_primary));
    g.drawText (title, name, juce::Justification::centredLeft, true);

    const auto font = laf.makeFont (norma::core::text::label);
    g.setFont (font);

    if (state.isNotEmpty())
    {
        const int w = static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (font, state)));
        g.setColour (stateColour);
        g.drawText (state, detail.removeFromLeft (w), juce::Justification::centredLeft, false);
        detail.removeFromLeft (px (norma::core::space::s6));
    }

    g.setColour (colourOf (theme.text_tertiary));
    g.drawText (words, detail, juce::Justification::centredLeft, true);
}

void KomitesJamView::Impl::paintAxis (juce::Graphics& g)
{
    // The mono face, so the minus signs and digits line up.
    g.setFont (laf.makeFont (norma::core::text::label, true));
    g.setColour (colourOf (laf.theme().text_tertiary));

    for (int step = 0; step <= 4; ++step)
    {
        const int secondsAgo = 120 - step * 30;
        const auto label = secondsAgo == 0
                               ? juce::String ("now")
                               : minusSign() + juce::String (secondsAgo / 60) + ":"
                                     + juce::String (secondsAgo % 60).paddedLeft ('0', 2);
        const int w = px (norma::core::space::s48);
        const int x = axisBounds.getX() + axisBounds.getWidth() * step / 4;
        const auto justification = step == 0 ? juce::Justification::centredLeft
                                 : step == 4 ? juce::Justification::centredRight
                                             : juce::Justification::centred;
        const int left = step == 0 ? x : step == 4 ? x - w : x - w / 2;
        g.drawText (label, left, axisBounds.getY(), w, axisBounds.getHeight(), justification, false);
    }
}

void KomitesJamView::Impl::paintAll (juce::Graphics& g)
{
    const auto& theme = laf.theme();
    const auto& daw = laf.daw();

    g.fillAll (colourOf (daw.pane_dock));

    g.setColour (colourOf (theme.surface_chrome));
    g.fillRect (headerBounds);
    g.setColour (colourOf (theme.line_divider));
    g.fillRect (headerRuleBounds);

    g.setFont (laf.makeFont (norma::core::text::heading));
    g.setColour (colourOf (theme.text_primary));
    g.drawText ("Jam", titleBounds, juce::Justification::centredLeft, true);

    {
        const auto font = laf.makeFont (norma::core::text::label);
        const auto badge = solidDot() + " Jamming" + middleDot() + "the song is stopped";
        auto area = badgeBounds;
        g.setFont (font);
        g.setColour (colourOf (theme.status_working));
        g.drawText (badge, area.removeFromLeft (static_cast<int> (std::ceil (juce::GlyphArrangement::getStringWidth (font, badge)))),
                    juce::Justification::centredLeft, true);
        area.removeFromLeft (px (norma::core::space::s16));
        g.setColour (colourOf (theme.text_tertiary));
        g.drawText (memoryText(), area, juce::Justification::centredLeft, true);
    }

    if (rows.empty())
    {
        g.setFont (laf.makeFont (norma::core::text::body));
        g.setColour (colourOf (theme.text_secondary));
        g.drawText (emptyText(), emptyTextBounds, juce::Justification::centredLeft, true);
        return;
    }

    {
        const auto card = cardBounds.toFloat().expanded (static_cast<float> (norma::core::space::s8),
                                                         static_cast<float> (norma::core::space::s4));
        g.setColour (colourOf (theme.surface_base));
        g.fillRoundedRectangle (card, norma::core::radius::md);
        g.setColour (colourOf (theme.line_divider));
        g.drawRoundedRectangle (card, norma::core::radius::md, norma::core::border::width);
    }

    // The part Keep takes.
    const int kept = px (static_cast<float> (lanesBounds.getWidth() * spanSeconds() / kWindowSeconds));
    g.setColour (colourOf (theme.accent_fill).withAlpha (0.16f));
    g.fillRect (lanesBounds.withLeft (lanesBounds.getRight() - kept));

    paintRowWords (g, youNameBounds, youDetailBounds, "You", {}, {}, youAny ? youText : juce::String ("hum, sing, play"));
    paintLane (g, youLaneBounds, youPeaks, colourOf (theme.accent_fill));

    if (! youAny)
    {
        g.setFont (laf.makeFont (norma::core::text::label));
        g.setColour (colourOf (theme.status_working));
        g.drawText (youText, youLaneBounds, juce::Justification::topLeft, true);
    }

    for (const auto& row : rows)
    {
        using Live = KomitesEngineService::PlayerLiveState;
        const auto state = row->live == Live::live ? solidDot() + " live"
                         : row->live == Live::waiting ? hollowDot() + " waiting"
                                                      : hollowDot() + " off";
        const auto colour = row->live == Live::live ? daw.ai_text
                          : row->live == Live::waiting ? theme.status_working
                                                       : theme.text_tertiary;
        paintRowWords (g, row->nameBounds, row->detailBounds, row->name, state, colourOf (colour), row->style);
        paintLane (g, row->laneBounds, row->peaks, colourOf (daw.track_player));
    }

    paintAxis (g);

    g.setFont (laf.makeFont (norma::core::text::label));
    g.setColour (colourOf (theme.text_secondary));
    g.drawText ("Keep the last", keepLabelBounds, juce::Justification::centredLeft, true);
    g.setColour (colourOf (theme.text_tertiary));
    g.drawText (rows.size() == 1 ? "Keep puts what you both played into the song, at the playhead."
                                 : "Keep puts what all of you played into the song, at the playhead.",
                keepMetaBounds, juce::Justification::centredLeft, true);
}

//==================================================================================================
void KomitesJamView::Impl::notify (const juce::String& text)
{
    lastNotice = text;

    if (view.onNotice != nullptr)
        view.onNotice (text);
}

void KomitesJamView::Impl::applyRole (te::EditItemID player, ui::RoleToggle which)
{
    auto* track = dynamic_cast<te::AudioTrack*> (te::findTrackForID (session.getEdit(), player));
    auto* controller = session.getKomitesController();

    if (track == nullptr || controller == nullptr)
        return;

    if (auto state = controller->getState (*track))
    {
        state->role = ui::toggleRole (state->role, which);
        controller->setState (*track, *state, KomitesController::Undo::newStep);

        if (view.onChanged != nullptr)
            view.onChanged();

        refreshNow();
    }
}

void KomitesJamView::Impl::applySpan (int index)
{
    spanIndex = juce::jlimit (0, 2, index);
    styleButtons();
    refreshNow();
    view.repaint();
}

bool KomitesJamView::Impl::keepNow()
{
    refreshNow();

    auto* controller = session.getKomitesController();

    if (rows.empty() || controller == nullptr)
        return false;

    if (seconds < kMinKeepSeconds)
    {
        notify ("Nothing played yet. Play or sing first.");
        return false;
    }

    const bool all = keepsAll();
    const double span = keepSeconds();
    juce::String error;
    KomitesController::KeptJam kept;

    if (! controller->keepJam (findPlayers(), span, error, &kept))
    {
        notify (error == "nothing_played" ? "Nothing played yet. Play or sing first."
                                          : "Kantus could not save the jam. Is the disk full?");
        refreshNow();
        return false;
    }

    auto message = all ? "Kept all " + juce::String (static_cast<int> (std::floor (span))) + " s of the jam"
                       : "Kept the last " + spanWord() + " of the jam";

    if (tempoToggle.getToggleState())
    {
        controller->giveSongTempoOf (kept, [safe = juce::Component::SafePointer<KomitesJamView> (&view), notice = view.onNotice,
                                            changed = view.onChanged, message] (double bpm, int beatsPerBar)
        {
            const auto text = message + middleDot()
                              + (bpm > 0.0 ? "the song follows it now, at " + juce::String (juce::roundToInt (bpm)) + " BPM"
                                                 + (beatsPerBar != 4 ? ", " + juce::String (beatsPerBar) + "/4" : juce::String())
                                           : juce::String ("no steady tempo in it"));

            if (safe != nullptr)
                safe->impl->notify (text);
            else if (notice != nullptr)
                notice (text);

            if (changed != nullptr)
                changed();

            if (safe != nullptr)
                safe->impl->refreshNow();
        });
        message += middleDot() + "finding its tempo...";
    }

    notify (message);

    if (view.onChanged != nullptr)
        view.onChanged();

    refreshNow();
    return true;
}

//==================================================================================================
KomitesJamView::KomitesJamView (AudioSession& session, NormaLookAndFeel& laf,
                                te::EditItemID playerId)
    : impl (std::make_unique<Impl> (*this, session, laf)), trackId (playerId)
{
    setOpaque (true);
    impl->styleButtons();
    impl->refreshNow();
}

KomitesJamView::~KomitesJamView() = default;

void KomitesJamView::setPlayer (te::EditItemID playerId)
{
    if (trackId == playerId)
        return;

    trackId = playerId;
    impl->refreshNow();
}

int KomitesJamView::getNeededHeight() const
{
    return impl->neededHeight();
}

double KomitesJamView::getKeepSeconds() const noexcept
{
    return impl->spanSeconds();
}

bool KomitesJamView::keepNow()
{
    return impl->keepNow();
}

juce::String KomitesJamView::getKeepBarText (bool& canKeep) const
{
    canKeep = ! impl->rows.empty() && impl->seconds >= Impl::kMinKeepSeconds;

    if (impl->rows.empty())
        return {};

    const auto& rows = impl->rows;
    const auto who = rows.size() == 1 ? rows[0]->name
                   : rows.size() == 2 ? rows[0]->name + " and " + rows[1]->name
                                      : juce::String (rows.size()) + " players";

    return "Jamming with " + who
           + (! canKeep ? juce::String()
                        : middleDot() + (impl->keepsAll() ? juce::String ("Shift+R keeps it all")
                                                          : "Shift+R keeps the last " + impl->spanWord()));
}

void KomitesJamView::paint (juce::Graphics& g)
{
    impl->paintAll (g);
}

void KomitesJamView::resized()
{
    impl->layoutAll();
}

void KomitesJamView::lookAndFeelChanged()
{
    if (impl == nullptr)
        return;

    impl->styleButtons();
    impl->refreshNow();
    repaint();
}

void KomitesJamView::visibilityChanged()
{
    if (impl != nullptr && isVisible())
        impl->refreshNow();
}

void KomitesJamView::timerCallback()
{
    if (getParentComponent() != nullptr && ! isVisible())
        return;

    impl->refreshNow();
}

//==================================================================================================
bool KomitesJamView::hasPlayerForTesting() const noexcept
{
    return ! impl->rows.empty();
}

juce::String KomitesJamView::getYouTextForTesting() const
{
    return impl->youText;
}

juce::String KomitesJamView::getPlayerTextForTesting (int row) const
{
    if (! juce::isPositiveAndBelow (row, static_cast<int> (impl->rows.size())))
        return {};

    const auto& player = *impl->rows[static_cast<size_t> (row)];
    return player.name + middleDot() + player.style;
}

juce::String KomitesJamView::getEmptyTextForTesting() const
{
    return impl->rows.empty() ? emptyText() : juce::String();
}

juce::String KomitesJamView::getHistoryMetaTextForTesting() const
{
    return memoryText();
}

bool KomitesJamView::isNewPlayerButtonVisibleForTesting() const
{
    return impl->newPlayerButton.isVisible();
}

juce::String KomitesJamView::getLastNoticeForTesting() const
{
    return impl->lastNotice;
}

void KomitesJamView::setKeepSecondsForTesting (double seconds)
{
    impl->applySpan (seconds >= 90.0 ? 2 : seconds >= 45.0 ? 1 : 0);
}

void KomitesJamView::setTempoToggleForTesting (bool on)
{
    impl->tempoChosen = true;
    impl->tempoToggle.setToggleState (on, juce::dontSendNotification);
}

bool KomitesJamView::isTempoToggleOnForTesting() const noexcept
{
    return impl->tempoToggle.getToggleState();
}

bool KomitesJamView::clickKeepForTesting()
{
    return impl->keepNow();
}

const std::vector<float>& KomitesJamView::getLaneForTesting (int row) const
{
    return row == 0 ? impl->youPeaks : impl->rows[static_cast<size_t> (row - 1)]->peaks;
}

double KomitesJamView::getSecondsForTesting() const noexcept
{
    return impl->seconds;
}

juce::StringArray KomitesJamView::getRowLabelTextsForTesting() const
{
    juce::StringArray labels;

    if (! impl->rows.empty())
        labels.add ("You");

    for (const auto& row : impl->rows)
        labels.add (row->name);

    return labels;
}

std::vector<juce::Rectangle<int>> KomitesJamView::getRowLabelBoundsForTesting() const
{
    std::vector<juce::Rectangle<int>> bounds;

    if (! impl->rows.empty())
        bounds.push_back (impl->youNameBounds);

    for (const auto& row : impl->rows)
        bounds.push_back (row->nameBounds);

    return bounds;
}

void KomitesJamView::refreshForTesting()
{
    impl->refreshNow();
}

} // namespace kantus::komites
