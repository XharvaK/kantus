#include "ui/views/KomitesJamView.h"

#include "engine/AudioSession.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesPresets.h"
#include "engine/ProjectController.h"
#include "engine/SmartTempo.h"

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
        return juce::String::fromUTF8 (preset->prompt);

    return "Komites player";
}

juce::String historyLabelText()
{
    return "Always listening: the last 2 minutes";
}

juce::String historyMetaText()
{
    return "the last 2 minutes are kept until you close Kantus";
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

} // namespace

//==================================================================================================
struct KomitesJamView::Impl final
{
    Impl (KomitesJamView& owner, AudioSession& audioSession, NormaLookAndFeel& lookAndFeel);
    ~Impl();

    static constexpr int kBins = 120;
    static constexpr double kWindowSeconds = 120.0;
    static constexpr double kMinKeepSeconds = 1.0;

    te::AudioTrack* findTrack() const;
    void buildCurrent();
    void updateComponents();
    void layoutAll();
    void paintAll (juce::Graphics& g);
    void paintLane (juce::Graphics& g, juce::Rectangle<int> bounds,
                    const std::vector<float>& values, juce::Colour colour);
    void paintHistory (juce::Graphics& g);
    void refreshNow();
    void notify (const juce::String& text);
    bool keepNow();
    void applyRole (ui::RoleToggle which);
    void applySpan (int index);
    juce::String monitoredText (bool& any) const;
    juce::String roleWord() const;
    juce::String spanWord() const;
    double spanSeconds() const;
    te::WaveAudioClip* findJamInputClip() const;

    struct Current
    {
        bool active = false;
        juce::String name, style, role;
        KomitesEngineService::PlayerLiveState live = KomitesEngineService::PlayerLiveState::off;
        juce::String youText;
        bool youAny = false;
        KomitesController::JamOverview overview;
    };

    Current current;

    KomitesJamView& view;
    AudioSession& session;
    NormaLookAndFeel& laf;

    // Header
    juce::TextButton endButton { "End Jam" };
    juce::TextButton newPlayerButton;
    juce::Rectangle<int> headerBounds, headerRuleBounds, titleBounds, badgeBounds;
    juce::Rectangle<int> emptyTextBounds;

    // You and Player rows
    std::array<juce::TextButton, 3> roleButtons;
    juce::Rectangle<int> youRowBounds, playerRowBounds;
    juce::Rectangle<int> youLabelBounds, youTextBounds, youMetaBounds;
    juce::Rectangle<int> playerLabelBounds, playerTextBounds, liveBounds, roleBounds;
    std::array<juce::Rectangle<int>, 3> roleButtonBounds;

    // History
    juce::Rectangle<int> historyLabelBounds, historyMetaBounds;
    juce::Rectangle<int> youLaneBounds, playerLaneBounds, laneOverviewBounds, axisBounds;
    juce::Rectangle<int> historyRegion;

    // Keep
    std::array<juce::TextButton, 3> spanButtons;
    juce::TextButton keepButton;
    juce::ToggleButton tempoToggle { "Set the project tempo from the jam" };
    juce::Rectangle<int> keepRowBounds, keepLabelBounds, keepMetaBounds;
    std::array<juce::Rectangle<int>, 3> spanButtonBounds;
    juce::Rectangle<int> keepButtonBounds, tempoBounds;

    int spanIndex = 0;
    juce::String lastNotice;

    // Change tracking, so only what moved repaints.
    bool lastActive = false;
    bool hasRefreshed = false;
    bool lastCanKeep = false;
    int lastSpanIndex = -1;
    juce::Rectangle<int> lastLayoutBounds;
    juce::String lastYouText, lastName, lastStyle, lastRole;
    int lastLive = -1;
    double lastSeconds = -1.0;
    std::uint64_t lastInputHash = 0, lastOutputHash = 0;
    bool refreshing = false;
    bool coloursDirty = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Impl)
};

//==================================================================================================
KomitesJamView::Impl::Impl (KomitesJamView& owner, AudioSession& audioSession,
                            NormaLookAndFeel& lookAndFeel)
    : view (owner), session (audioSession), laf (lookAndFeel)
{
    newPlayerButton.setButtonText ("New Komites Player" + ellipsis());

    const std::array<const char*, 3> roleNames { "Bass", "Drums", "Other" };
    const std::array<const char*, 3> spanNames { "30 s", "1 min", "2 min" };

    for (size_t i = 0; i < roleButtons.size(); ++i)
    {
        roleButtons[i].setButtonText (roleNames[i]);
        roleButtons[i].setClickingTogglesState (false);
        view.addAndMakeVisible (roleButtons[i]);
    }

    roleButtons[0].setConnectedEdges (juce::Button::ConnectedOnRight);
    roleButtons[1].setConnectedEdges (juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
    roleButtons[2].setConnectedEdges (juce::Button::ConnectedOnLeft);

    roleButtons[0].onClick = [this] { applyRole (ui::RoleToggle::bass); };
    roleButtons[1].onClick = [this] { applyRole (ui::RoleToggle::drums); };
    roleButtons[2].onClick = [this] { applyRole (ui::RoleToggle::other); };

    for (size_t i = 0; i < spanButtons.size(); ++i)
    {
        spanButtons[i].setButtonText (spanNames[i]);
        spanButtons[i].setClickingTogglesState (false);
        spanButtons[i].onClick = [this, i] { applySpan (static_cast<int> (i)); };
        view.addAndMakeVisible (spanButtons[i]);
    }

    spanButtons[0].setConnectedEdges (juce::Button::ConnectedOnRight);
    spanButtons[1].setConnectedEdges (juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
    spanButtons[2].setConnectedEdges (juce::Button::ConnectedOnLeft);

    keepButton.setColour (juce::TextButton::buttonColourId,
                          colourOf (laf.theme().accent_fill));
    keepButton.setColour (juce::TextButton::buttonOnColourId,
                          colourOf (laf.theme().accent_fill));
    keepButton.setColour (juce::TextButton::textColourOffId,
                          colourOf (laf.theme().accent_onFill));
    keepButton.setColour (juce::TextButton::textColourOnId,
                          colourOf (laf.theme().accent_onFill));
    keepButton.onClick = [this] { keepNow(); };
    view.addAndMakeVisible (keepButton);

    tempoToggle.onClick = [this] { refreshNow(); };
    view.addAndMakeVisible (tempoToggle);

    endButton.onClick = [this]
    {
        if (view.onJamEnded != nullptr)
            view.onJamEnded();
    };
    view.addAndMakeVisible (endButton);

    newPlayerButton.onClick = [this]
    {
        if (view.onNewPlayer != nullptr)
            view.onNewPlayer();
    };
    view.addAndMakeVisible (newPlayerButton);

    view.startTimerHz (15);
    refreshNow();
}

KomitesJamView::Impl::~Impl()
{
    view.stopTimer();
}

//==================================================================================================
te::AudioTrack* KomitesJamView::Impl::findTrack() const
{
    if (! view.trackId.isValid())
        return nullptr;

    return dynamic_cast<te::AudioTrack*> (te::findTrackForID (session.getEdit(), view.trackId));
}

void KomitesJamView::Impl::buildCurrent()
{
    current = Current();

    auto* track = findTrack();
    auto* controller = session.getKomitesController();

    if (track == nullptr || controller == nullptr || ! KomitesController::isPlayerTrack (*track))
        return;

    current.active = true;
    current.name = track->getName();

    if (const auto state = controller->getState (*track))
    {
        current.role = state->role;
        current.style = jamStyleWords (*state);
    }
    else
    {
        current.style = "Komites player";
    }

    if (auto* service = session.getKomitesService())
        current.live = service->getLiveState (track->itemID.toString());

    current.overview = controller->getJamOverview (*track, kBins);
    current.youText = monitoredText (current.youAny);
}

juce::String KomitesJamView::Impl::monitoredText (bool& any) const
{
    any = false;

    juce::StringArray parts;
    auto& project = session.getProjectController();
    auto* service = session.getKomitesService();
    const bool hardwareMonitoring = service != nullptr
                                    && service->getSettings().hardwareMonitoring;

    for (auto* track : te::getAudioTracks (session.getEdit()))
    {
        if (track == nullptr || KomitesController::isPlayerTrack (*track))
            continue;

        if (! project.isTrackMonitoring (*track)
            && ! (hardwareMonitoring && project.isTrackArmed (*track)))
            continue;

        parts.add (track->getName() + middleDot()
                   + project.describeTrackInput (project.getTrackInput (*track)));
    }

    any = ! parts.isEmpty();

    if (any)
        return parts.joinIntoString (", ");

    return hardwareMonitoring
               ? juce::String ("Nothing heard. Arm a track (R) for the players to hear it.")
               : juce::String ("Nothing monitored. Turn on I on a track to be heard.");
}

juce::String KomitesJamView::Impl::roleWord() const
{
    if (ui::roleHas (current.role, ui::RoleToggle::bass))
        return "Bass";
    if (ui::roleHas (current.role, ui::RoleToggle::drums))
        return "Drums";
    if (ui::roleHas (current.role, ui::RoleToggle::other))
        return "Other";

    return "Auto";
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
void KomitesJamView::Impl::updateComponents()
{
    const bool active = current.active;

    if (active)
    {
        const bool canKeep = current.overview.seconds >= kMinKeepSeconds;
        keepButton.setButtonText ("Keep " + spanWord());
        keepButton.setEnabled (canKeep);
        keepButton.setTooltip (canKeep ? juce::String() : juce::String ("Nothing played yet"));

        for (size_t i = 0; i < spanButtons.size(); ++i)
            spanButtons[i].setToggleState (static_cast<int> (i) == spanIndex,
                                           juce::dontSendNotification);

        const auto& theme = laf.theme();
        auto styleSegment = [this, &theme] (juce::TextButton& button, bool on)
        {
            const bool changed = coloursDirty || button.getToggleState() != on;
            button.setToggleState (on, juce::dontSendNotification);

            if (! changed)
                return;

            button.setColour (juce::TextButton::buttonColourId,
                              colourOf (on ? theme.accent_fill : theme.surface_base));
            button.setColour (juce::TextButton::buttonOnColourId, colourOf (theme.accent_fill));
            button.setColour (juce::TextButton::textColourOffId,
                              colourOf (on ? theme.accent_onFill : theme.text_secondary));
            button.setColour (juce::TextButton::textColourOnId, colourOf (theme.accent_onFill));
        };

        for (size_t i = 0; i < roleButtons.size(); ++i)
        {
            styleSegment (roleButtons[i],
                          ui::roleHas (current.role, static_cast<ui::RoleToggle> (i)));
            roleButtons[i].setVisible (true);
        }

        for (size_t i = 0; i < spanButtons.size(); ++i)
        {
            styleSegment (spanButtons[i], static_cast<int> (i) == spanIndex);
            spanButtons[i].setVisible (true);
        }

        keepButton.setVisible (true);
        tempoToggle.setVisible (true);
        newPlayerButton.setVisible (false);

        if (coloursDirty)
        {
            endButton.setColour (juce::TextButton::buttonColourId, colourOf (theme.surface_raised));
            endButton.setColour (juce::TextButton::textColourOffId, colourOf (theme.text_secondary));
            newPlayerButton.setColour (juce::TextButton::buttonColourId, colourOf (theme.surface_raised));
            newPlayerButton.setColour (juce::TextButton::textColourOffId, colourOf (theme.text_secondary));
        }
    }
    else
    {
        for (auto& button : roleButtons)
            button.setVisible (false);
        for (auto& button : spanButtons)
            button.setVisible (false);

        keepButton.setVisible (false);
        tempoToggle.setVisible (false);
        newPlayerButton.setVisible (true);
    }

    if (coloursDirty)
    {
        const auto& theme = laf.theme();
        endButton.setColour (juce::TextButton::buttonColourId, colourOf (theme.surface_raised));
        endButton.setColour (juce::TextButton::textColourOffId, colourOf (theme.text_secondary));
        newPlayerButton.setColour (juce::TextButton::buttonColourId, colourOf (theme.surface_raised));
        newPlayerButton.setColour (juce::TextButton::textColourOffId, colourOf (theme.text_secondary));
        coloursDirty = false;
    }
}

//==================================================================================================
void KomitesJamView::Impl::layoutAll()
{
    auto area = view.getLocalBounds();

    headerBounds = area.removeFromTop (px (norma::core::size::bar));
    headerRuleBounds = headerBounds.removeFromBottom (px (norma::core::border::width));

    auto header = headerBounds.reduced (px (norma::core::space::s16), 0);
    titleBounds = header.removeFromLeft (px (norma::core::space::s48 * 1.2f));
    endButton.setBounds (header.removeFromRight (px (norma::core::space::s48 * 1.75f))
                             .withSizeKeepingCentre (px (norma::core::space::s48 * 1.75f),
                                                     px (norma::core::size::controlMd)));
    badgeBounds = header.withTrimmedLeft (px (norma::core::space::s12));

    auto body = area.reduced (px (norma::core::space::s16), px (norma::core::space::s12));

    if (! current.active)
    {
        emptyTextBounds = body.removeFromTop (px (norma::core::text::body.lineHeight * 2.0f));
        body.removeFromTop (px (norma::core::space::s8));
        newPlayerButton.setBounds (body.removeFromTop (px (norma::core::size::controlMd))
                                       .removeFromLeft (px (norma::core::space::s48 * 4.0f)));
        return;
    }

    const int labelW = px (norma::core::space::s48 * 2.5f);

    youRowBounds = body.removeFromTop (px (norma::core::text::body.lineHeight + norma::core::space::s4
                                           + norma::core::text::meta.lineHeight));
    body.removeFromTop (px (norma::core::space::s12));
    playerRowBounds = body.removeFromTop (px (norma::core::size::controlMd));
    body.removeFromTop (px (norma::core::space::s16));
    historyLabelBounds = body.removeFromTop (px (norma::core::text::label.lineHeight));
    {
        // The note follows the label on the same line, a gap after the label's own width.
        const auto labelFont = laf.makeFont (norma::core::text::label);
        const int labelTextW = (int) std::ceil (juce::GlyphArrangement::getStringWidth (
            labelFont, historyLabelText()));
        historyMetaBounds = historyLabelBounds.withTrimmedLeft (labelTextW + px (norma::core::space::s12));
    }
    body.removeFromTop (px (norma::core::space::s8));
    youLaneBounds = body.removeFromTop (px (norma::core::space::s32 + norma::core::space::s4));
    body.removeFromTop (px (norma::core::space::s4));
    playerLaneBounds = body.removeFromTop (px (norma::core::space::s32 + norma::core::space::s4));
    axisBounds = body.removeFromTop (px (norma::core::size::controlSm)).withTrimmedLeft (labelW);
    body.removeFromTop (px (norma::core::space::s12));
    keepRowBounds = body.removeFromTop (px (norma::core::size::controlMd));
    body.removeFromTop (px (norma::core::space::s8));
    keepMetaBounds = body.removeFromTop (px (norma::core::text::meta.lineHeight));

    historyRegion = youLaneBounds.getUnion (playerLaneBounds).getUnion (axisBounds);

    auto you = youRowBounds;
    youLabelBounds = you.removeFromLeft (labelW);
    youTextBounds = you.removeFromTop (px (norma::core::text::body.lineHeight
                                           + norma::core::space::s4));
    youMetaBounds = you;

    auto player = playerRowBounds;
    playerLabelBounds = player.removeFromLeft (labelW);
    roleBounds = player.removeFromRight (px (norma::core::space::s48 * 3.0f));
    liveBounds = player.removeFromRight (px (norma::core::space::s48 * 1.5f));
    playerTextBounds = player;

    roleBounds = roleBounds.withSizeKeepingCentre (roleBounds.getWidth(),
                                                  px (norma::core::size::controlMd));

    for (size_t i = 0; i < roleButtonBounds.size(); ++i)
    {
        roleButtonBounds[i] = roleBounds.withX (roleBounds.getX()
                                                + roleBounds.getWidth() * static_cast<int> (i) / 3)
                                           .withWidth (roleBounds.getWidth() / 3);
        roleButtons[i].setBounds (roleButtonBounds[i]);
    }

    laneOverviewBounds = youLaneBounds.getUnion (playerLaneBounds).withTrimmedLeft (labelW);

    auto keep = keepRowBounds;
    keepLabelBounds = keep.removeFromLeft (labelW);

    for (size_t i = 0; i < spanButtonBounds.size(); ++i)
    {
        auto segment = keep.removeFromLeft (px (norma::core::space::s48));
        spanButtonBounds[i] = segment.withSizeKeepingCentre (segment.getWidth(),
                                                             px (norma::core::size::controlMd));
        spanButtons[i].setBounds (spanButtonBounds[i]);
    }

    keep.removeFromLeft (px (norma::core::space::s8));
    keepButtonBounds = keep.removeFromLeft (px (norma::core::space::s48 * 2.5f))
                           .withSizeKeepingCentre (px (norma::core::space::s48 * 2.5f),
                                                   px (norma::core::size::controlMd));
    keepButton.setBounds (keepButtonBounds);

    keep.removeFromLeft (px (norma::core::space::s12));
    tempoBounds = keep.withSizeKeepingCentre (keep.getWidth(),
                                              px (norma::core::size::controlMd));
    tempoToggle.setBounds (tempoBounds);
}

//==================================================================================================
void KomitesJamView::Impl::paintLane (juce::Graphics& g, juce::Rectangle<int> bounds,
                                      const std::vector<float>& values, juce::Colour colour)
{
    if (values.empty() || bounds.isEmpty())
        return;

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

void KomitesJamView::Impl::paintHistory (juce::Graphics& g)
{
    const auto& theme = laf.theme();
    const auto& daw = laf.daw();

    g.setFont (laf.makeFont (norma::core::text::label));
    g.setColour (colourOf (theme.text_secondary));
    g.drawText (historyLabelText(), historyLabelBounds,
                juce::Justification::centredLeft, true);

    g.setFont (laf.makeFont (norma::core::text::meta));
    g.setColour (colourOf (theme.text_tertiary));
    g.drawText (historyMetaText(), historyMetaBounds,
                juce::Justification::centredLeft, true);

    g.setFont (laf.makeFont (norma::core::text::meta));
    g.setColour (colourOf (theme.text_secondary));
    g.drawText ("You", youLaneBounds.withTrimmedRight (youLaneBounds.getWidth()
                                                       - px (norma::core::space::s48 * 2.5f)),
                juce::Justification::centredLeft, true);
    g.drawText (roleWord(), playerLaneBounds.withTrimmedRight (
                                playerLaneBounds.getWidth()
                                - px (norma::core::space::s48 * 2.5f)),
                juce::Justification::centredLeft, true);

    auto lanes = youLaneBounds.getUnion (playerLaneBounds);
    const double fraction = juce::jlimit (0.0, 1.0, spanSeconds() / kWindowSeconds);
    const int shadeW = px (static_cast<float> (laneOverviewBounds.getWidth() * fraction));
    g.setColour (colourOf (theme.accent_fill).withAlpha (0.16f));
    g.fillRect (juce::Rectangle<int> (laneOverviewBounds.getRight() - shadeW,
                                      lanes.getY(), shadeW, lanes.getHeight()));

    // A hairline down each lane's middle, so the span before the jam began still reads as a lane.
    g.setColour (colourOf (theme.line_divider));
    for (const auto& lane : { youLaneBounds, playerLaneBounds })
        g.fillRect (laneOverviewBounds.getX(), lane.getCentreY(), laneOverviewBounds.getWidth(),
                    juce::jmax (1, px (norma::core::border::width)));

    paintLane (g, youLaneBounds.withTrimmedLeft (px (norma::core::space::s48 * 2.5f)),
               current.overview.input, colourOf (theme.text_secondary));
    paintLane (g, playerLaneBounds.withTrimmedLeft (px (norma::core::space::s48 * 2.5f)),
               current.overview.output, colourOf (daw.track_player));

    // The axis uses the mono meta face so the minus signs and digits line up.
    g.setFont (laf.makeFont (norma::core::text::meta, true));
    g.setColour (colourOf (theme.text_tertiary));

    struct Tick { double seconds; juce::String label; };
    const juce::String minus = minusSign();
    const std::array<Tick, 5> ticks { Tick { -120.0, minus + "2:00" },
                                      Tick { -90.0, minus + "1:30" },
                                      Tick { -60.0, minus + "1:00" },
                                      Tick { -30.0, minus + "0:30" },
                                      Tick { 0.0, "now" } };

    for (const auto& tick : ticks)
    {
        const int x = axisBounds.getX()
                      + px (static_cast<float> (axisBounds.getWidth())
                            * static_cast<float> ((tick.seconds + kWindowSeconds) / kWindowSeconds));
        const int w = px (norma::core::space::s48);
        auto label = juce::Rectangle<int> (x - w / 2, axisBounds.getY(), w, axisBounds.getHeight());

        if (label.getX() < axisBounds.getX())
            label.setX (axisBounds.getX());

        if (label.getRight() > axisBounds.getRight())
            label.setRight (axisBounds.getRight());

        g.drawText (tick.label, label, juce::Justification::centred, false);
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

    g.setFont (laf.makeFont (norma::core::text::label));
    g.setColour (colourOf (theme.status_working));
    g.drawText (solidDot() + " Jamming" + middleDot() + "transport stopped", badgeBounds,
                juce::Justification::centredLeft, true);

    if (! current.active)
    {
        g.setFont (laf.makeFont (norma::core::text::body));
        g.setColour (colourOf (theme.text_tertiary));
        g.drawText ("Jam needs a Komites player.", emptyTextBounds,
                    juce::Justification::centredLeft, true);
        return;
    }

    // Wrap You / Player summary and the 2-minute History in rounded surface_base cards.
    auto drawCard = [&theme] (juce::Graphics& gfx, juce::Rectangle<int> bounds)
    {
        if (bounds.isEmpty())
            return;
        const auto f = bounds.toFloat().expanded (static_cast<float> (px (norma::core::space::s8)),
                                                  static_cast<float> (px (norma::core::space::s6)));
        gfx.setColour (colourOf (theme.surface_base));
        gfx.fillRoundedRectangle (f, norma::core::radius::md);
        gfx.setColour (colourOf (theme.line_divider));
        gfx.drawRoundedRectangle (f, norma::core::radius::md, norma::core::border::width);
    };

    drawCard (g, youRowBounds.getUnion (playerRowBounds));
    drawCard (g, historyLabelBounds.getUnion (historyRegion));

    g.setFont (laf.makeFont (norma::core::text::label));
    g.setColour (colourOf (theme.text_secondary));
    g.drawText ("You", youLabelBounds, juce::Justification::centredLeft, true);
    g.drawText ("Player", playerLabelBounds, juce::Justification::centredLeft, true);

    g.setFont (laf.makeFont (norma::core::text::body));
    g.setColour (colourOf (current.youAny ? theme.text_primary : theme.text_tertiary));
    g.drawText (current.youText, youTextBounds, juce::Justification::centredLeft, true);

    g.setFont (laf.makeFont (norma::core::text::meta));
    g.setColour (colourOf (theme.text_tertiary));
    g.drawText ("hum, sing, play", youMetaBounds, juce::Justification::centredLeft, true);

    g.setFont (laf.makeFont (norma::core::text::body));
    g.setColour (colourOf (theme.text_primary));
    g.drawText (current.name + middleDot() + current.style, playerTextBounds,
                juce::Justification::centredLeft, true);

    const auto liveColour = current.live == KomitesEngineService::PlayerLiveState::live
                                ? colourOf (theme.status_done)
                                : (current.live == KomitesEngineService::PlayerLiveState::waiting
                                       ? colourOf (theme.status_working)
                                       : colourOf (theme.text_tertiary));
    juce::String liveText = hollowDot() + " off";

    if (current.live == KomitesEngineService::PlayerLiveState::live)
        liveText = solidDot() + " live";
    else if (current.live == KomitesEngineService::PlayerLiveState::waiting)
        liveText = hollowDot() + " waiting";

    g.setFont (laf.makeFont (norma::core::text::label));
    g.setColour (liveColour);
    g.drawText (liveText, liveBounds, juce::Justification::centredLeft, true);

    paintHistory (g);

    g.setFont (laf.makeFont (norma::core::text::label));
    g.setColour (colourOf (theme.text_secondary));
    g.drawText ("Keep the last", keepLabelBounds, juce::Justification::centredLeft, true);

    g.setFont (laf.makeFont (norma::core::text::meta));
    g.setColour (colourOf (theme.text_tertiary));
    g.drawText ("Your part and the player's land at the playhead as two new tracks, "
                "the player's as a take you can comp.",
                keepMetaBounds, juce::Justification::topLeft, true);
}

//==================================================================================================
void KomitesJamView::Impl::refreshNow()
{
    if (refreshing)
        return;

    const juce::ScopedValueSetter<bool> guard (refreshing, true);

    buildCurrent();

    auto peakHash = [](const std::vector<float>& peaks) {
        std::uint64_t hash = 1469598103934665603ull ^ static_cast<std::uint64_t> (peaks.size());

        for (const float peak : peaks) {
            hash ^= static_cast<std::uint64_t> (std::lround (peak * 1.0e6f));
            hash *= 1099511628211ull;
        }

        return hash;
    };

    const std::uint64_t inputHash = peakHash (current.overview.input);
    const std::uint64_t outputHash = peakHash (current.overview.output);
    const bool activeChanged = current.active != lastActive;
    const bool rowsChanged = activeChanged || current.youText != lastYouText
                             || current.name != lastName || current.style != lastStyle
                             || current.role != lastRole;
    const bool historyChanged = current.overview.seconds != lastSeconds
                                || inputHash != lastInputHash
                                || outputHash != lastOutputHash;
    const bool liveChanged = static_cast<int> (current.live) != lastLive;

    const bool canKeep = current.overview.seconds >= kMinKeepSeconds;
    const bool componentsDirty = ! hasRefreshed || rowsChanged || activeChanged || liveChanged
                                 || canKeep != lastCanKeep || spanIndex != lastSpanIndex
                                 || coloursDirty;
    const auto viewBounds = view.getLocalBounds();
    const bool layoutDirty = ! hasRefreshed || activeChanged || rowsChanged
                             || viewBounds != lastLayoutBounds;

    lastActive = current.active;
    hasRefreshed = true;
    lastCanKeep = canKeep;
    lastSpanIndex = spanIndex;
    lastLayoutBounds = viewBounds;
    lastYouText = current.youText;
    lastName = current.name;
    lastStyle = current.style;
    lastRole = current.role;
    lastLive = static_cast<int> (current.live);
    lastSeconds = current.overview.seconds;
    lastInputHash = inputHash;
    lastOutputHash = outputHash;

    if (componentsDirty)
        updateComponents();
    if (layoutDirty)
        layoutAll();

    if (activeChanged)
    {
        view.repaint();
        return;
    }

    if (rowsChanged)
        view.repaint (youRowBounds.getUnion (playerRowBounds));

    if (historyChanged)
        view.repaint (historyRegion);

    if (liveChanged && ! rowsChanged)
        view.repaint (liveBounds);
}

void KomitesJamView::Impl::notify (const juce::String& text)
{
    lastNotice = text;

    if (view.onNotice != nullptr)
        view.onNotice (text);
}

void KomitesJamView::Impl::applyRole (ui::RoleToggle which)
{
    if (auto* track = findTrack())
        if (auto* controller = session.getKomitesController())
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
    refreshNow();
}

te::WaveAudioClip* KomitesJamView::Impl::findJamInputClip() const
{
    te::AudioTrack* above = nullptr;

    for (auto* track : te::getAudioTracks (session.getEdit()))
    {
        if (track == nullptr)
            continue;

        if (track->itemID == view.trackId)
            break;

        if (track->getName() == "Jam input")
            above = track;
    }

    if (above == nullptr)
        return nullptr;

    for (auto* clip : above->getClips())
        if (auto* wave = dynamic_cast<te::WaveAudioClip*> (clip))
            return wave;

    return nullptr;
}

bool KomitesJamView::Impl::keepNow()
{
    if (! current.active)
        return false;

    auto* track = findTrack();
    auto* controller = session.getKomitesController();

    if (track == nullptr || controller == nullptr)
        return false;

    const double seconds = spanSeconds();
    juce::String error;

    if (! controller->keepJam (*track, seconds, error))
    {
        juce::String message;

        if (error == "nothing_played")
            message = "Nothing played yet. Play or sing, then keep.";
        else if (error == "too_short")
            message = "Only " + juce::String (static_cast<int> (std::floor (current.overview.seconds)))
                      + " s played so far.";
        else
            message = error;

        notify (message);
        refreshNow();
        return false;
    }

    juce::String message = "Kept the last " + spanWord() + " of the jam";

    if (tempoToggle.getToggleState())
    {
        bool found = false;

        if (auto* clip = findJamInputClip())
        {
            if (const auto analysis = SmartTempo::analyseClip (*clip, 4))
                found = analysis->ok && SmartTempo::applyProjectTempo (session.getEdit(), *analysis);
        }

        if (! found)
            message += middleDot() + "no steady tempo found";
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
}

KomitesJamView::~KomitesJamView() = default;

void KomitesJamView::setPlayer (te::EditItemID playerId)
{
    if (trackId == playerId)
        return;

    trackId = playerId;
    impl->refreshNow();
}

double KomitesJamView::getKeepSeconds() const noexcept
{
    return impl->spanSeconds();
}

bool KomitesJamView::keepNow()
{
    return impl->keepNow();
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

    impl->coloursDirty = true;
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
    return impl->current.active;
}

juce::String KomitesJamView::getYouTextForTesting() const
{
    return impl->current.youText;
}

juce::String KomitesJamView::getPlayerTextForTesting() const
{
    if (! impl->current.active)
        return {};

    return impl->current.name + middleDot() + impl->current.style;
}

juce::String KomitesJamView::getEmptyTextForTesting() const
{
    return impl->current.active ? juce::String() : juce::String ("Jam needs a Komites player.");
}

juce::String KomitesJamView::getHistoryMetaTextForTesting() const
{
    return historyMetaText();
}

bool KomitesJamView::isNewPlayerButtonVisibleForTesting() const
{
    return impl->newPlayerButton.isVisible();
}

juce::String KomitesJamView::getKeepButtonTextForTesting() const
{
    return impl->keepButton.getButtonText();
}

juce::String KomitesJamView::getLastNoticeForTesting() const
{
    return impl->lastNotice;
}

void KomitesJamView::setKeepSecondsForTesting (double seconds)
{
    int index = 0;

    if (seconds >= 90.0)
        index = 2;
    else if (seconds >= 45.0)
        index = 1;

    impl->applySpan (index);
}

void KomitesJamView::setTempoToggleForTesting (bool on)
{
    impl->tempoToggle.setToggleState (on, juce::dontSendNotification);
    impl->refreshNow();
}

bool KomitesJamView::clickKeepForTesting()
{
    return impl->keepNow();
}

const KomitesController::JamOverview& KomitesJamView::getOverviewForTesting() const
{
    return impl->current.overview;
}

int KomitesJamView::getOverviewBinsForTesting() const noexcept
{
    return static_cast<int> (impl->current.overview.input.size());
}

juce::StringArray KomitesJamView::getRowLabelTextsForTesting() const
{
    juce::StringArray labels;

    if (impl->current.active)
    {
        labels.add ("You");
        labels.add ("Player");
    }

    return labels;
}

std::vector<juce::Rectangle<int>> KomitesJamView::getRowLabelBoundsForTesting() const
{
    std::vector<juce::Rectangle<int>> bounds;

    if (impl->current.active)
    {
        bounds.push_back (impl->youLabelBounds);
        bounds.push_back (impl->playerLabelBounds);
    }

    return bounds;
}

void KomitesJamView::refreshForTesting()
{
    impl->refreshNow();
}

} // namespace kantus::komites
