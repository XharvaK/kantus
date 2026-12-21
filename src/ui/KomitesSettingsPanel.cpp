#include "ui/KomitesSettingsPanel.h"

#include "ui/KomitesUiModel.h"
#include "ui/TextFit.h"

#include "ui/tokens/norma_core.hpp"

#include <array>
#include <cmath>

namespace kantus::komites {

namespace {

using norma::core::space::s2;
using norma::core::space::s4;
using norma::core::space::s6;
using norma::core::space::s8;
using norma::core::space::s12;
using norma::core::space::s16;
using norma::core::space::s24;
using norma::core::space::s32;
using norma::core::space::s48;

int px(float value)
{
    return static_cast<int>(std::lround(value));
}

juce::String okGlyph() { return juce::String::fromUTF8("\xe2\x9c\x93"); }
juce::String failGlyph() { return juce::String::fromUTF8("\xe2\x9c\x95"); }
juce::String needGlyph() { return "!"; }

} // namespace

//==============================================================================
struct KomitesSettingsPanel::Impl
{
    Impl(KomitesSettingsPanel& ownerRef, KomitesEngineService& serviceRef, NormaLookAndFeel& lafRef)
        : owner(ownerRef), service(serviceRef), laf(lafRef)
    {
    }

    struct PathRow {
        juce::String id;
        juce::Label label;
        juce::Label value;
        juce::Label glyph;
        juce::TextButton choose { "Choose..." };
    };

    KomitesSettingsPanel& owner;
    KomitesEngineService& service;
    NormaLookAndFeel& laf;

    juce::Label engineHeading;
    juce::Label playersHeading;
    std::array<PathRow, 6> pathRows;

    juce::Label voicesLabel;
    juce::TextButton voiceOne { "1" };
    juce::TextButton voiceTwo { "2" };
    juce::Label rowsLabel;
    juce::TextButton rowsOne { "1" };
    juce::TextButton rowsTwo { "2" };
    juce::ToggleButton startToggle { "Start Magenta when a song uses it" };
    juce::ToggleButton hardwareMonitoringToggle { "I listen to myself on my audio interface" };
    juce::Label hardwareMonitoringDesc;
    juce::ToggleButton evenOutToggle { "Even out how loud I play" };
    juce::Label evenOutDesc;

    juce::Label logLabel;
    juce::Label logValue;
    juce::Label logGlyph;
    juce::TextButton logChoose { "Choose..." };

    juce::Label statusLine;
    juce::TextButton checkBtn { "Check" };
    juce::TextButton doneBtn { "Done" };

    std::unique_ptr<juce::FileChooser> chooser;
    std::array<ui::SettingsField, 6> fields {};
    bool checking = false;
    bool showingResult = false;
    double checkStartedMs = 0.0;

    KomitesSettingsCounters counters;
    KomitesEngineService::Status lastPolledStatus;
    bool hasPolledStatus = false;
    juce::String lastStatusText;
    ui::Tone lastStatusTone = ui::Tone::neutral;
    bool hasStatusText = false;
    int pollHz = 1;

    void applyPollRate()
    {
        const int wanted = checking ? 4 : 1;

        if (wanted == pollHz)
            return;

        pollHz = wanted;
        owner.startTimerHz (pollHz);
    }

    void styleButton(juce::TextButton& button)
    {
        button.setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(laf.theme().surface_raised));
        button.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(laf.theme().accent_fill));
        button.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(laf.theme().text_primary));
        button.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(laf.theme().accent_onFill));
    }

    void styleLabel(juce::Label& label, const juce::String& text, juce::Colour colour,
                    norma::core::TextRole role)
    {
        label.setText(text, juce::dontSendNotification);
        label.setFont(laf.makeFont(role));
        label.setColour(juce::Label::textColourId, colour);
        label.setMinimumHorizontalScale(0.55f);
    }

    /** One line, cut in the middle so the drive and the last folder both show. */
    static void setPathText(juce::Label& label, const juce::String& full)
    {
        if (full.isEmpty()) {
            label.setText("Not set", juce::dontSendNotification);
            return;
        }

        const auto width = static_cast<float>(label.getWidth() - label.getBorderSize().getLeftAndRight());
        label.setText(width > 0.0f ? text_fit::middleEllipsis(full, label.getFont(), width) : full,
                      juce::dontSendNotification);
    }

    void refreshRows()
    {
        const auto& t = laf.theme();
        fields = ui::settingsFields(service.getSettings());

        for (std::size_t i = 0; i < fields.size(); ++i) {
            auto& row = pathRows[i];
            const auto& field = fields[i];

            row.id = field.id;
            row.label.setText(field.label, juce::dontSendNotification);
            setPathText(row.value, field.value);
            row.value.setColour(juce::Label::textColourId,
                                NormaLookAndFeel::colour(field.value.isEmpty() ? t.text_tertiary
                                                                               : t.text_secondary));

            if (field.value.isEmpty()) {
                // Every engine path is needed to start; an unset one says so.
                const juce::String need = "Magenta needs this to start";
                row.glyph.setText(needGlyph(), juce::dontSendNotification);
                row.glyph.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.status_blocked));
                row.label.setTooltip(need);
                row.value.setTooltip(need);
            } else if (field.ok) {
                row.glyph.setText(okGlyph(), juce::dontSendNotification);
                row.glyph.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.status_done));
                row.label.setTooltip({});
                row.value.setTooltip(field.value);
            } else {
                const juce::String problem = (field.isFolder ? "This folder is not there: "
                                                             : "This file is not there: ") + field.value;
                row.glyph.setText(failGlyph(), juce::dontSendNotification);
                row.glyph.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.status_failed));
                row.label.setTooltip(problem);
                row.value.setTooltip(problem);
            }
        }

        const auto& settings = service.getSettings();
        const auto logPath = settings.logFile.getFullPathName();
        setPathText(logValue, logPath);
        logValue.setTooltip(logPath);
        logValue.setColour(juce::Label::textColourId,
                            NormaLookAndFeel::colour(logPath.isEmpty() ? t.text_tertiary
                                                                      : t.text_secondary));

        if (logPath.isEmpty()) {
            logGlyph.setText({}, juce::dontSendNotification);
        } else if (settings.logFile.existsAsFile()) {
            logGlyph.setText(okGlyph(), juce::dontSendNotification);
            logGlyph.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.status_done));
        } else {
            logGlyph.setText(failGlyph(), juce::dontSendNotification);
            logGlyph.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.status_failed));
        }
    }

    void refreshPlayers()
    {
        const auto& settings = service.getSettings();
        voiceOne.setToggleState(settings.voices <= 1, juce::dontSendNotification);
        voiceTwo.setToggleState(settings.voices > 1, juce::dontSendNotification);
        rowsOne.setToggleState(settings.rows <= 1, juce::dontSendNotification);
        rowsTwo.setToggleState(settings.rows > 1, juce::dontSendNotification);
        startToggle.setToggleState(settings.startAtLaunch, juce::dontSendNotification);
        hardwareMonitoringToggle.setToggleState(settings.hardwareMonitoring,
                                                juce::dontSendNotification);
        evenOutToggle.setToggleState(settings.evenOutLevel, juce::dontSendNotification);
    }

    void refreshStatus(bool force = false)
    {
        if (showingResult)
        {
            if (service.getStatus().state == KomitesEngineService::State::ready)
                return;

            showingResult = false;
            force = true;
        }

        ++counters.statusQueries;
        const auto status = service.getStatus();

        // The idle tick polls; when the whole status is unchanged, skip the pill strings.
        const bool statusSame = hasPolledStatus
                                && status.state == lastPolledStatus.state
                                && status.progress == lastPolledStatus.progress
                                && status.frameMs == lastPolledStatus.frameMs
                                && status.p95FrameMs == lastPolledStatus.p95FrameMs
                                && status.lateFrames == lastPolledStatus.lateFrames
                                && status.retryInSeconds == lastPolledStatus.retryInSeconds
                                && status.message == lastPolledStatus.message;

        lastPolledStatus = status;
        hasPolledStatus = true;

        if (statusSame && ! force)
            return;

        ++counters.pillBuilds;
        const auto pill = ui::pillFor(status, 0);
        // Settings has room for the full words; the Control Bar pill uses the short form.
        const auto text = pill.badge.glyph.isEmpty() ? pill.words : pill.badge.glyph + " " + pill.words;

        if (! force && hasStatusText && text == lastStatusText && pill.badge.tone == lastStatusTone)
            return;

        lastStatusText = text;
        lastStatusTone = pill.badge.tone;
        hasStatusText = true;
        ++counters.statusTextUpdates;
        statusLine.setText(text, juce::dontSendNotification);
    }

    void applyPath(const juce::String& fieldId, const juce::File& file)
    {
        auto settings = service.getSettings();

        if (fieldId == "pythonExe")
            settings.pythonExe = file;
        else if (fieldId == "serverScript")
            settings.serverScript = file;
        else if (fieldId == "portDir")
            settings.portDir = file;
        else if (fieldId == "modelDir")
            settings.modelDir = file;
        else if (fieldId == "musicCocaDir")
            settings.musicCocaDir = file;
        else if (fieldId == "cacheDir")
            settings.cacheDir = file;
        else if (fieldId == "logFile")
            settings.logFile = file;
        else
            return;

        showingResult = false;
        service.setSettings(settings);
        refreshRows();
        refreshStatus(true);
    }

    void choosePath(const juce::String& fieldId)
    {
        const auto fieldList = ui::settingsFields(service.getSettings());
        const ui::SettingsField* field = nullptr;

        for (const auto& candidate : fieldList)
            if (candidate.id == fieldId)
                field = &candidate;

        const bool isFolder = field != nullptr ? field->isFolder : fieldId != "pythonExe"
                                                                     && fieldId != "serverScript"
                                                                     && fieldId != "logFile";
        auto start = field != nullptr && field->value.isNotEmpty() ? juce::File(field->value)
                                                                 : juce::File();
        if (!isFolder && start.getFullPathName().isNotEmpty())
            start = start.getParentDirectory();
        if (start == juce::File() || !start.exists())
            start = juce::File::getSpecialLocation(juce::File::userHomeDirectory);

        auto browserFlags = juce::FileBrowserComponent::openMode
                             | (isFolder ? juce::FileBrowserComponent::canSelectDirectories
                                         : juce::FileBrowserComponent::canSelectFiles);
        auto wildcard = fieldId == "pythonExe" ? juce::String("*.exe") : juce::String("*");

        chooser = std::make_unique<juce::FileChooser>(
            field != nullptr ? "Choose " + field->label : juce::String("Choose"),
            start, wildcard, fieldId == "serverScript" || fieldId == "pythonExe");
        juce::Component::SafePointer<KomitesSettingsPanel> safeOwner(&owner);
        auto* self = this;
        chooser->launchAsync(browserFlags, [safeOwner, self, fieldId](const juce::FileChooser& chooserResult) {
            const auto file = chooserResult.getResult();
            if (safeOwner != nullptr && file != juce::File())
                self->applyPath(fieldId, file);
        });
    }

    void applyStartAtLaunch(bool on)
    {
        auto settings = service.getSettings();
        settings.startAtLaunch = on;
        service.setSettings(settings);
        refreshPlayers();
    }

    void applyHardwareMonitoring(bool on)
    {
        auto settings = service.getSettings();
        settings.hardwareMonitoring = on;
        service.setSettings(settings);
        refreshPlayers();
    }

    void applyEvenOutLevel(bool on)
    {
        auto settings = service.getSettings();
        settings.evenOutLevel = on;
        service.setSettings(settings);
        refreshPlayers();
    }

    void applyVoices(int voices)
    {
        auto settings = service.getSettings();
        settings.voices = juce::jlimit(1, 2, voices);
        showingResult = false;
        service.setSettings(settings);
        refreshPlayers();
        refreshStatus(true);
    }

    void applyRows(int rows)
    {
        auto settings = service.getSettings();
        settings.rows = juce::jlimit(1, 2, rows);
        showingResult = false;
        service.setSettings(settings);
        refreshPlayers();
        refreshStatus(true);
    }

    void build()
    {
        const auto& t = laf.theme();

        styleLabel(engineHeading, "Magenta", NormaLookAndFeel::colour(t.text_tertiary),
                   norma::core::text::label);
        styleLabel(playersHeading, "Players", NormaLookAndFeel::colour(t.text_tertiary),
                   norma::core::text::label);
        host().addAndMakeVisible(engineHeading);
        host().addAndMakeVisible(playersHeading);

        for (auto& row : pathRows) {
            styleLabel(row.label, {}, NormaLookAndFeel::colour(t.text_secondary),
                       norma::core::text::body);
            styleLabel(row.value, {}, NormaLookAndFeel::colour(t.text_tertiary),
                       norma::core::text::body);
            row.value.setMinimumHorizontalScale(1.0f);
            styleLabel(row.glyph, {}, NormaLookAndFeel::colour(t.text_tertiary),
                       norma::core::text::body);
            row.glyph.setJustificationType(juce::Justification::centred);

            styleButton(row.choose);
            host().addAndMakeVisible(row.label);
            host().addAndMakeVisible(row.value);
            host().addAndMakeVisible(row.glyph);
            host().addAndMakeVisible(row.choose);
        }

        styleLabel(voicesLabel, "Players live at once", NormaLookAndFeel::colour(t.text_secondary),
                   norma::core::text::body);
        styleLabel(rowsLabel, "Quick style changes", NormaLookAndFeel::colour(t.text_secondary),
                   norma::core::text::body);
        styleButton(voiceOne);
        styleButton(voiceTwo);
        styleButton(rowsOne);
        styleButton(rowsTwo);
        voiceTwo.setTooltip("Two players can play live at the same time. "
                            "Magenta restarts.");
        rowsTwo.setTooltip("With 2, \"Hold the style tighter\" works while a player plays. It takes more graphics memory. "
                           "With two players live at once, it waits until one stops.");

        for (auto* button : { &voiceOne, &voiceTwo, &rowsOne, &rowsTwo })
            button->setClickingTogglesState(false);

        voiceOne.onClick = [this] { applyVoices(1); };
        voiceTwo.onClick = [this] { applyVoices(2); };
        rowsOne.onClick = [this] { applyRows(1); };
        rowsTwo.onClick = [this] { applyRows(2); };
        startToggle.setColour(juce::ToggleButton::textColourId,
                              NormaLookAndFeel::colour(t.text_secondary));
        startToggle.setColour(juce::ToggleButton::tickColourId,
                              NormaLookAndFeel::colour(t.accent_fill));
        startToggle.setColour(juce::ToggleButton::tickDisabledColourId,
                              NormaLookAndFeel::colour(t.text_tertiary));
        startToggle.onClick = [this] { applyStartAtLaunch(startToggle.getToggleState()); };
        startToggle.setTooltip("Magenta gets ready as soon as you open a song with a Magenta player");

        styleLabel(hardwareMonitoringDesc,
                   "You hear yourself from the interface, so Kantus does not play you back. The players still hear you.",
                   NormaLookAndFeel::colour(t.text_tertiary), norma::core::text::label);
        styleLabel(evenOutDesc,
                   "Off: the players hear your loud and soft playing as it is. On: Kantus evens out your "
                   "level for them.",
                   NormaLookAndFeel::colour(t.text_tertiary), norma::core::text::label);

        for (auto* toggle : { &hardwareMonitoringToggle, &evenOutToggle })
        {
            toggle->setColour(juce::ToggleButton::textColourId,
                              NormaLookAndFeel::colour(t.text_secondary));
            toggle->setColour(juce::ToggleButton::tickColourId,
                              NormaLookAndFeel::colour(t.accent_fill));
            toggle->setColour(juce::ToggleButton::tickDisabledColourId,
                              NormaLookAndFeel::colour(t.text_tertiary));
        }

        hardwareMonitoringToggle.onClick = [this]
        {
            applyHardwareMonitoring(hardwareMonitoringToggle.getToggleState());
        };
        evenOutToggle.onClick = [this] { applyEvenOutLevel(evenOutToggle.getToggleState()); };

        host().addAndMakeVisible(voicesLabel);
        host().addAndMakeVisible(voiceOne);
        host().addAndMakeVisible(voiceTwo);
        host().addAndMakeVisible(rowsLabel);
        host().addAndMakeVisible(rowsOne);
        host().addAndMakeVisible(rowsTwo);
        host().addAndMakeVisible(startToggle);
        host().addAndMakeVisible(hardwareMonitoringToggle);
        host().addAndMakeVisible(hardwareMonitoringDesc);
        host().addAndMakeVisible(evenOutToggle);
        host().addAndMakeVisible(evenOutDesc);

        styleLabel(logLabel, "Log file", NormaLookAndFeel::colour(t.text_secondary),
                   norma::core::text::body);
        styleLabel(logValue, {}, NormaLookAndFeel::colour(t.text_tertiary),
                   norma::core::text::body);
        logValue.setMinimumHorizontalScale(1.0f);
        styleLabel(logGlyph, {}, NormaLookAndFeel::colour(t.text_tertiary),
                   norma::core::text::body);
        logGlyph.setJustificationType(juce::Justification::centred);
        styleButton(logChoose);
        host().addAndMakeVisible(logLabel);
        host().addAndMakeVisible(logValue);
        host().addAndMakeVisible(logGlyph);
        host().addAndMakeVisible(logChoose);

        styleLabel(statusLine, {}, NormaLookAndFeel::colour(t.text_secondary),
                   norma::core::text::body);
        styleButton(checkBtn);
        styleButton(doneBtn);
        checkBtn.onClick = [this] {
            const auto state = service.getStatus().state;

            if (state != KomitesEngineService::State::stopped
                && state != KomitesEngineService::State::notSetUp) {
                showingResult = false;
                refreshStatus(true);
                return;
            }

            checking = true;
            showingResult = false;
            checkStartedMs = juce::Time::getMillisecondCounterHiRes();
            checkBtn.setButtonText("Checking...");
            checkBtn.setEnabled(false);
            applyPollRate();
            service.ensureStarted();
        };
        doneBtn.onClick = [this] {
            if (owner.onDone)
                owner.onDone();
        };
        host().addAndMakeVisible(statusLine);
        host().addAndMakeVisible(checkBtn);
        host().addAndMakeVisible(doneBtn);

        // Choose buttons: the field id is stable, so the row can be resolved later.
        for (std::size_t i = 0; i < pathRows.size(); ++i) {
            pathRows[i].choose.onClick = [this, i] { choosePath(pathRows[i].id); };
        }
        logChoose.onClick = [this] { choosePath("logFile"); };

        refreshRows();
        refreshPlayers();
        refreshStatus();
    }

    void tick()
    {
        if (checking) {
            const auto status = service.getStatus();
            const double elapsed = (juce::Time::getMillisecondCounterHiRes() - checkStartedMs) / 1000.0;

            if (status.state == KomitesEngineService::State::ready) {
                const auto frameMs = status.p95FrameMs > 0.0f ? status.p95FrameMs : status.frameMs;
                statusLine.setText(ui::checkResultLine(true, elapsed, frameMs, status.vramBytes, {}),
                                   juce::dontSendNotification);
                checking = false;
                showingResult = true;
                checkBtn.setButtonText("Check");
                checkBtn.setEnabled(true);
                applyPollRate();
            } else if ((status.state == KomitesEngineService::State::stopped
                        || status.state == KomitesEngineService::State::notSetUp)
                       && status.message.isNotEmpty()) {
                statusLine.setText(ui::checkResultLine(false, elapsed, 0.0f, 0, status.message),
                                   juce::dontSendNotification);
                checking = false;
                showingResult = true;
                checkBtn.setButtonText("Check");
                checkBtn.setEnabled(true);
                applyPollRate();
            } else if (elapsed >= 180.0) {
                statusLine.setText(ui::checkResultLine(false, elapsed, 0.0f, 0, "timed out"),
                                   juce::dontSendNotification);
                checking = false;
                showingResult = true;
                checkBtn.setButtonText("Check");
                checkBtn.setEnabled(true);
                applyPollRate();
            }
        } else {
            refreshStatus();
        }

        applyPollRate();
    }

    juce::Component& host() { return owner; }
};

//==============================================================================
KomitesSettingsPanel::KomitesSettingsPanel(KomitesEngineService& service, NormaLookAndFeel& laf)
    : impl(std::make_unique<Impl>(*this, service, laf))
{
    setLookAndFeel(&laf);
    setSize(px(s48 * 13.3f), px(s48 * 13.4f));
    impl->build();
    startTimerHz(1);
}

KomitesSettingsPanel::~KomitesSettingsPanel()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void KomitesSettingsPanel::paint(juce::Graphics& g)
{
    const auto& t = impl->laf.theme();
    const auto bounds = getLocalBounds().toFloat();

    g.setColour(NormaLookAndFeel::colour(t.surface_chrome));
    g.fillRoundedRectangle(bounds, norma::core::radius::md);
    g.setColour(NormaLookAndFeel::colour(t.line_edge));
    g.drawRoundedRectangle(bounds.reduced(norma::core::border::width * 0.5f),
                           norma::core::radius::md, norma::core::border::width);
}

void KomitesSettingsPanel::resized()
{
    auto area = getLocalBounds().reduced(px(s16));
    const int headingH = px(s24);
    const int rowH = px(s32);
    const int labelW = px(s48 * 3.75f);
    const int chooseW = px(s48 * 2.0f);
    const int glyphW = px(s24);
    const int gap = px(s8);

    auto layoutPathRow = [&](juce::Rectangle<int> row, Impl::PathRow& widgets) {
        widgets.label.setBounds(row.removeFromLeft(labelW));
        widgets.choose.setBounds(row.removeFromRight(chooseW).reduced(0, px(s2)));
        row.removeFromRight(gap);
        widgets.glyph.setBounds(row.removeFromRight(glyphW));
        row.removeFromRight(gap);
        widgets.value.setBounds(row);
    };

    impl->engineHeading.setBounds(area.removeFromTop(headingH));

    for (auto& row : impl->pathRows) {
        layoutPathRow(area.removeFromTop(rowH), row);
        area.removeFromTop(px(s4));
    }

    area.removeFromTop(px(s12));
    impl->playersHeading.setBounds(area.removeFromTop(headingH));

    auto layoutSegmented = [&](juce::Rectangle<int> row, juce::Label& label,
                               juce::TextButton& first, juce::TextButton& second) {
        label.setBounds(row.removeFromLeft(labelW));
        first.setBounds(row.removeFromLeft(px(s48)).reduced(0, px(s2)));
        second.setBounds(row.removeFromLeft(px(s48)).reduced(0, px(s2)));
    };

    layoutSegmented(area.removeFromTop(rowH), impl->voicesLabel, impl->voiceOne, impl->voiceTwo);
    area.removeFromTop(px(s4));
    layoutSegmented(area.removeFromTop(rowH), impl->rowsLabel, impl->rowsOne, impl->rowsTwo);
    area.removeFromTop(px(s4));

    auto toggleRow = area.removeFromTop(px(s32));
    impl->startToggle.setBounds(toggleRow.removeFromLeft(labelW + px(s48 * 2.0f)));

    auto layoutToggleWithDescription = [&](juce::ToggleButton& toggle, juce::Label& description) {
        toggle.setBounds(area.removeFromTop(px(s32)).removeFromLeft(labelW + px(s48 * 2.0f)));
        description.setBounds(area.removeFromTop(px(norma::core::text::label.lineHeight)));
        area.removeFromTop(px(s8));
    };

    area.removeFromTop(px(s8));
    layoutToggleWithDescription(impl->hardwareMonitoringToggle, impl->hardwareMonitoringDesc);
    layoutToggleWithDescription(impl->evenOutToggle, impl->evenOutDesc);

    area.removeFromTop(px(s4));
    {
        auto row = area.removeFromTop(rowH);
        impl->logLabel.setBounds(row.removeFromLeft(labelW));
        impl->logChoose.setBounds(row.removeFromRight(chooseW).reduced(0, px(s2)));
        row.removeFromRight(gap);
        impl->logGlyph.setBounds(row.removeFromRight(glyphW));
        row.removeFromRight(gap);
        impl->logValue.setBounds(row);
    }

    auto footer = getLocalBounds().reduced(px(s16)).removeFromBottom(px(norma::core::size::controlMd));
    impl->doneBtn.setBounds(footer.removeFromRight(px(s48 * 2.0f)));
    footer.removeFromRight(gap);
    impl->checkBtn.setBounds(footer.removeFromRight(px(s48 * 2.0f)));
    footer.removeFromRight(gap);
    impl->statusLine.setBounds(footer);
    impl->refreshRows(); // paths are cut to the new widths
}

void KomitesSettingsPanel::timerCallback()
{
    impl->tick();
}

juce::StringArray KomitesSettingsPanel::getRowLabelsForTesting() const
{
    juce::StringArray labels;

    for (const auto& field : ui::settingsFields(impl->service.getSettings()))
        labels.add(field.label);

    return labels;
}

juce::String KomitesSettingsPanel::getRowValueForTesting(const juce::String& fieldId) const
{
    for (const auto& field : ui::settingsFields(impl->service.getSettings()))
        if (field.id == fieldId)
            return field.value;

    return {};
}

bool KomitesSettingsPanel::isRowOkForTesting(const juce::String& fieldId) const
{
    for (const auto& field : ui::settingsFields(impl->service.getSettings()))
        if (field.id == fieldId)
            return field.ok;

    return false;
}

void KomitesSettingsPanel::choosePathForTesting(const juce::String& fieldId, const juce::File& file)
{
    impl->applyPath(fieldId, file);
}

bool KomitesSettingsPanel::clickVoicesForTesting(int voices)
{
    auto& button = voices > 1 ? impl->voiceTwo : impl->voiceOne;

    if (! button.isEnabled())
        return false;

    button.triggerClick();
    juce::MessageManager::getInstance()->runDispatchLoopUntil(10);
    return true;
}

void KomitesSettingsPanel::clickCheckForTesting()
{
    impl->checkBtn.triggerClick();
    juce::MessageManager::getInstance()->runDispatchLoopUntil(10);
}

void KomitesSettingsPanel::setStartWithKantusForTesting(bool on)
{
    impl->startToggle.setToggleState(on, juce::dontSendNotification);
    impl->applyStartAtLaunch(on);
}

juce::String KomitesSettingsPanel::getStatusLineForTesting() const
{
    return impl->statusLine.getText();
}

void KomitesSettingsPanel::tickForTesting()
{
    impl->tick();
}

void KomitesSettingsPanel::setCheckingForTesting(bool checking)
{
    impl->checking = checking;
    impl->applyPollRate();
}

int KomitesSettingsPanel::getPollIntervalMsForTesting() const
{
    return getTimerInterval();
}

const KomitesSettingsCounters& KomitesSettingsPanel::getCountersForTesting() const noexcept
{
    return impl->counters;
}

void KomitesSettingsPanel::resetCountersForTesting() noexcept
{
    impl->counters = KomitesSettingsCounters();
}

} // namespace kantus::komites
