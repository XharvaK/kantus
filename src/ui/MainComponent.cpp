#include "ui/MainComponent.h"

#include "engine/MessageStallWatch.h"
#include "engine/AppPaths.h"
#include "engine/Profiling.h"
#include "ui/FrameProbe.h"
#include "ui/ProjectFileNames.h"
#include "ui/RecentProjects.h"
#include "ui/UiSettingsFile.h"
#include "ui/UndoHistoryWindow.h"
#include "ui/AurisWork.h"
#include "ui/MagentaParts.h"
#include "ui/NextSteps.h"
#include "ui/HearBeforeVeil.h"
#include "ui/WindowChrome.h"
#include "ui/WindowChromeUtils.h"
#include "dsp/ChannelDynamicsProcessor.h"
#include "dsp/ChannelEqProcessor.h"
#include "dsp/MasterLimiterProcessor.h"
#include "dsp/QuickSamplerPlugin.h"
#include "dsp/StarterInstrumentPlugin.h"
#include "dsp/UtilityTunerProcessor.h"
#include "engine/CycleController.h"
#include "engine/CommandService.h"
#include "engine/SongSketch.h"
#include "engine/SketchController.h"
#include "engine/AudioToMidiWorkflow.h"
#include "engine/CapabilityExporter.h"
#include "engine/CommentStore.h"
#include "engine/ChordController.h"
#include "engine/ScreensetStore.h"
#include "engine/LibraryCatalog.h"
#include "engine/LoopbackServer.h"
#include "engine/UserSettingsStore.h"
#include "engine/MarkerController.h"
#include "engine/SpokenRequest.h"
#include "engine/MixSnapshotController.h"
#include "engine/DrumMachineKitController.h"
#include "engine/KomitesController.h"
#include "engine/KomitesEngineService.h"
#include "engine/KomitesPresets.h"
#include "engine/PatchLibrary.h"
#include "engine/PatternKit.h"
#include "engine/MultiOutRouting.h"
#include "engine/PluginHostManager.h"
#include "engine/commands/CommandSchemaHelpers.h"
#include "engine/ArrangementController.h"
#include "engine/AutomationController.h"
#include "engine/ExportController.h"
#include "engine/MidiSongImport.h"
#include "engine/FreezeController.h"
#include "engine/GainStaging.h"
#include "engine/MelodyneSupport.h"
#include "engine/ProjectController.h"
#include "engine/RenderThreading.h"
#include "engine/UndoScope.h"
#include "ui/EssentialsWindow.h"
#include "ui/BounceDialog.h"
#include "ui/ComposerComponent.h"
#include "ui/MusicalTypingWindow.h"
#include "engine/AgentBridgeClient.h"
#include "ui/AskLineComponent.h"
#include "ui/AurisCard.h"
#include "ui/AurisSettings.h"
#include "ui/FinishSongWindow.h"
#include "ui/HumToBandDialog.h"
#include "ui/PlayPartsWindow.h"
#include "ui/RecordingDialog.h"
#include "ui/NotesPaneComponent.h"
#include "ui/PluginManagerWindow.h"
#include "ui/RegionInspectorComponent.h"
#include "ui/SoundPicker.h"
#include "ui/StemSeparationWindow.h"
#include "ui/TunerWindow.h"
#include "ui/views/AudioTrackEditorView.h"
#include "ui/PatternEditor.h"
#include "engine/PunchController.h"
#include "engine/RecordController.h"
#include "engine/RehearsalController.h"
#include "engine/TakeController.h"
#include "engine/TempoGrid.h"
#include "engine/SmartControls.h"
#include "engine/TempoMapController.h"
#include "ui/KantusIcons.h"
#include "ui/KeyCommandsWindow.h"
#include "ui/KnobReadout.h"
#include "ui/SmartControlsPanel.h"
#include "ui/KomitesSettingsPanel.h"
#include "ui/KomitesUiModel.h"
#include "ui/TextFit.h"
#include "ui/views/KomitesJamView.h"
#include "ui/views/KomitesPlayerEditorView.h"
#include "ui/views/SectionBandView.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <cmath>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #ifndef WIN32_LEAN_AND_MEAN
  #define WIN32_LEAN_AND_MEAN
 #endif
 #include <windows.h>
 #include <dwmapi.h>
#endif

namespace kantus {

namespace startup_settings {

bool reopenLastProject(const juce::File& settingsFile)
{
    const auto section = UserSettingsStore::readChildCopy(settingsFile, "Startup");
    if (section == nullptr)
        return true;

    return section->getBoolAttribute("reopenLastProject", true);
}

bool setReopenLastProject(const juce::File& settingsFile, bool enabled)
{
    return UserSettingsStore::updateChild(settingsFile, "Startup", [enabled](juce::XmlElement& section) {
        section.setAttribute("reopenLastProject", enabled);
    });
}

juce::String songBeingOpened(const juce::File& settingsFile)
{
    const auto section = UserSettingsStore::readChildCopy(settingsFile, "Startup");
    return section == nullptr ? juce::String() : section->getStringAttribute("songBeingOpened");
}

bool setSongBeingOpened(const juce::File& settingsFile, const juce::String& path)
{
    return UserSettingsStore::updateChild(settingsFile, "Startup", [&path](juce::XmlElement& section) {
        if (path.isEmpty())
            section.removeAttribute("songBeingOpened");
        else
            section.setAttribute("songBeingOpened", path);
    });
}

} // namespace startup_settings

namespace midi_follow {

bool isOn(const juce::File& settingsFile)
{
    const auto section = UserSettingsStore::readChildCopy(settingsFile, "LiveMidi");
    if (section == nullptr)
        return true;

    return section->getBoolAttribute("followSelection", true);
}

bool setOn(const juce::File& settingsFile, bool on)
{
    return UserSettingsStore::updateChild(settingsFile, "LiveMidi", [on](juce::XmlElement& section) {
        section.setAttribute("followSelection", on);
    });
}

} // namespace midi_follow

namespace review_comments {

bool isShown(const juce::File& settingsFile)
{
    const auto section = UserSettingsStore::readChildCopy(settingsFile, "ReviewComments");
    if (section == nullptr)
        return false;

    return section->getBoolAttribute("show", false);
}

bool setShown(const juce::File& settingsFile, bool shown)
{
    return UserSettingsStore::updateChild(settingsFile, "ReviewComments", [shown](juce::XmlElement& section) {
        section.setAttribute("show", shown);
    });
}

} // namespace review_comments

namespace {

class ContentCapabilityExportThread final : public juce::Thread,
                                          private juce::DeletedAtShutdown {
public:
    static void startOnce(const juce::File& root)
    {
        static std::atomic<bool> launched { false };
        if (launched.exchange(true, std::memory_order_acq_rel))
            return;

        if (juce::MessageManager::getInstanceWithoutCreating() == nullptr)
            return;

        auto* worker = new ContentCapabilityExportThread(root);
        worker->startThread(juce::Thread::Priority::low);
    }

    ~ContentCapabilityExportThread() override
    {
        stopThread(3000);
    }

private:
    explicit ContentCapabilityExportThread(juce::File rootToExport)
        : juce::Thread("KantusCapabilityExport"),
          root(std::move(rootToExport))
    {
    }

    void run() override
    {
        if (! threadShouldExit())
            CapabilityExporter::exportContent(root);
    }

    juce::File root;
};

/** A label with the shortcut its command shows in the registry, for example "Mixer (X)". */
juce::String labelWithShortcut(const commands::CommandRegistry& registry,
                               const juce::String& label,
                               const juce::String& commandId)
{
    const auto shortcut = registry.shortcutText(commandId);
    return shortcut.isEmpty() ? label : label + " (" + shortcut + ")";
}

/** The caption of a simple LCD field. A caption that does not fit is dropped, never cut to a code. */
juce::String simpleLcdCaption(const juce::String& fieldId)
{
    if (fieldId == "time")
        return "Clock";
    if (fieldId == "tempo")
        return "Tempo";
    if (fieldId == "signature")
        return "Time";
    if (fieldId == "position")
        return "Bar and beat";
    return {};
}

juce::String fittedLcdCaption(const juce::String& caption, const juce::Font& font, int width)
{
    return juce::GlyphArrangement::getStringWidth(font, caption) > static_cast<float>(width)
               ? juce::String()
               : caption;
}

int px(float v) noexcept
{
    return static_cast<int>(std::lround(v));
}

bool isSafeOverviewSegment(const juce::String& segment)
{
    if (segment.isEmpty() || segment == "." || segment == "..")
        return false;

    for (int i = 0; i < segment.length(); ++i) {
        const auto ch = segment[i];
        const bool ok = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')
                        || (ch >= '0' && ch <= '9') || ch == '_' || ch == '.' || ch == '-';
        if (! ok)
            return false;
    }

    return true;
}

juce::var makeBridgeReply(const juce::String& status,
                          const juce::String& code = {},
                          const juce::String& message = {})
{
    auto obj = juce::var(new juce::DynamicObject());
    auto* d = obj.getDynamicObject();
    d->setProperty("status", status);
    if (code.isNotEmpty())
        d->setProperty("errorCode", code);
    if (message.isNotEmpty())
        d->setProperty("errorMessage", message);
    return obj;
}

juce::var writeOverviewCapability(const juce::File& root, const juce::var& args)
{
    auto* argsObj = args.getDynamicObject();
    auto rawPath = argsObj != nullptr ? argsObj->getProperty("path").toString().trim() : juce::String();
    const auto text = argsObj != nullptr ? argsObj->getProperty("text").toString() : juce::String();

    if (rawPath.containsChar('\\') || rawPath.startsWithChar('/'))
        return makeBridgeReply("rejected", "bad_path", "Overview path must be relative inside VST3/<Vendor>/<Plugin>/Overview.md.");

    if (rawPath.startsWith("Capabilities/"))
        rawPath = rawPath.substring(13);

    const auto segments = juce::StringArray::fromTokens(rawPath, "/", "");
    if (segments.size() != 4 || segments[0] != "VST3" || segments[3] != "Overview.md"
        || ! isSafeOverviewSegment(segments[1]) || ! isSafeOverviewSegment(segments[2])) {
        return makeBridgeReply("rejected", "bad_path", "Overview path must match VST3/<Vendor>/<Plugin>/Overview.md.");
    }

    const auto bytes = static_cast<juce::int64>(text.getNumBytesAsUTF8());
    if (text.trim().isEmpty() || bytes > 32 * 1024)
        return makeBridgeReply("rejected", "bad_text", "Overview text must be 1 to 32768 bytes.");

    const auto target = root.getChildFile("VST3").getChildFile(segments[1]).getChildFile(segments[2]).getChildFile("Overview.md");
    if (! target.getParentDirectory().createDirectory().wasOk() || ! target.replaceWithText(text))
        return makeBridgeReply("rejected", "io_error", "Could not write Overview.md.");

    auto reply = makeBridgeReply("applied");
    reply.getDynamicObject()->setProperty("path", segments.joinIntoString("/"));
    reply.getDynamicObject()->setProperty("bytes", bytes);
    return reply;
}

void attachEvidencePngs(juce::var& resultVar, const juce::String& op)
{
    auto* rootObj = resultVar.getDynamicObject();
    if (rootObj == nullptr)
        return;

    const auto statusText = rootObj->getProperty("status").toString();
    if (! statusText.startsWith("applied"))
        return;

    auto* readback = rootObj->getProperty("readback").getDynamicObject();
    if (readback == nullptr)
        return;

    struct Candidate { const char* prop; juce::String fallbackName; };
    const Candidate candidates[] = {
        { "path", op == "ui.screenshot" ? juce::String("screenshot.png") : juce::String("evidence.png") },
        { "spectrogramPng", "spectrogram.png" },
        { "waveformPng", "waveform.png" },
    };

    constexpr juce::int64 kMaxTotalPngBytes = 6LL * 1024LL * 1024LL;
    juce::int64 totalBytes = 0;
    juce::Array<juce::var> pngList;
    juce::String firstBase64;

    for (const auto& candidate : candidates) {
        const auto filePath = readback->getProperty(candidate.prop).toString().trim();
        if (filePath.isEmpty())
            continue;

        const juce::File file(filePath);
        if (! file.existsAsFile())
            continue;

        juce::MemoryBlock bytes;
        if (! file.loadFileAsData(bytes) || bytes.getSize() == 0)
            continue;

        if (totalBytes + static_cast<juce::int64>(bytes.getSize()) > kMaxTotalPngBytes)
            continue;

        totalBytes += static_cast<juce::int64>(bytes.getSize());
        const auto encoded = juce::Base64::toBase64(bytes.getData(), bytes.getSize());
        if (firstBase64.isEmpty())
            firstBase64 = encoded;

        auto item = juce::var(new juce::DynamicObject());
        item.getDynamicObject()->setProperty("name", file.getFileName().isNotEmpty() ? file.getFileName() : candidate.fallbackName);
        item.getDynamicObject()->setProperty("png_base64", encoded);
        pngList.add(item);
    }

    if (firstBase64.isNotEmpty())
        rootObj->setProperty("png_base64", firstBase64);
    if (! pngList.isEmpty())
        rootObj->setProperty("pngs", juce::var(pngList));
}

// Arrange minimums and bottom dock sizes. The dock gives up height before the arrange does.
constexpr float kMinArrangeHeight = norma::core::space::s48 * 4.0f + norma::core::space::s8; // 200 px
constexpr float kMinArrangeWidth = norma::core::space::s48 * 6.0f + norma::core::space::s32; // 320 px
constexpr float kDefaultDockHeight = norma::core::space::s48 * 8.75f;                        // 420 px
constexpr float kMinDockHeight = norma::core::space::s48 * 2.0f;                             // 96 px
constexpr float kLeastTypedDb = -60.0f; // of the master volume
constexpr float kMostTypedDb = 6.0f;
constexpr float kDockSplitterHeight = norma::core::space::s24;                               // divider hit zone

const juce::Identifier kBottomDockNode { "KANTUS_BOTTOM_DOCK" };
const juce::Identifier kBottomDockHeightProp { "height" };

// The dock height is view state kept with the Edit, as the right pane width is. It is not an undoable edit.
int readBottomDockHeight(const te::Edit& edit)
{
    const auto node = edit.state.getChildWithName(kBottomDockNode);
    if (!node.isValid())
        return px(kDefaultDockHeight);
    return static_cast<int>(node.getProperty(kBottomDockHeightProp, px(kDefaultDockHeight)));
}

void writeBottomDockHeight(te::Edit& edit, int height)
{
    auto node = edit.state.getChildWithName(kBottomDockNode);
    if (!node.isValid()) {
        node = juce::ValueTree(kBottomDockNode);
        edit.state.addChild(node, -1, nullptr);
    }
    node.setProperty(kBottomDockHeightProp, height, nullptr);
}

// "a.wav", "a.wav and b.mid", "a.wav, b.mid and c.mid".
juce::String joinNamesWithAnd(const juce::StringArray& names)
{
    if (names.size() <= 1)
        return names.joinIntoString({});
    return names.joinIntoString(", ", 0, names.size() - 1) + " and " + names[names.size() - 1];
}

/** Screenshot fixture only: writes a short amplitude shaped sine to a wav file and reports
    whether the writer flushed and the file exists (plan 22 item 2H-M01). */
bool writeScreenshotSineWav(const juce::File& file, float freqHz, double seconds)
{
    constexpr double sr = 48000.0;
    const int samples = static_cast<int>(sr * seconds);
    juce::AudioBuffer<float> buf(1, samples);
    auto* dst = buf.getWritePointer(0);

    for (int i = 0; i < samples; ++i) {
        const double env = 0.45
                           + 0.45
                                 * std::sin(2.0 * juce::MathConstants<double>::pi * 1.5
                                            * static_cast<double>(i) / sr);
        dst[i] = static_cast<float>(0.35 * env
                                    * std::sin(2.0 * juce::MathConstants<double>::pi
                                               * static_cast<double>(freqHz)
                                               * static_cast<double>(i) / sr));
    }

    juce::WavAudioFormat wav;
    file.deleteFile();
    std::unique_ptr<juce::OutputStream> out = file.createOutputStream();

    if (out == nullptr)
        return false;

    bool wrote = false;
    {
        const auto opts = juce::AudioFormatWriterOptions()
                              .withSampleRate(sr)
                              .withNumChannels(1)
                              .withBitsPerSample(16);

        if (auto writer = wav.createWriterFor(out, opts))
            wrote = writer->writeFromAudioSampleBuffer(buf, 0, samples) && writer->flush();
    }

    // The writer closes the stream when it goes out of scope above, so this checks the
    // finished file rather than assuming the write reached the disk.
    return wrote && file.existsAsFile() && file.getSize() > 0;
}

/** Screenshot fixture only: a hummed phrase with the things that trip a transcriber - a scoop
    into a note, vibrato on the long notes, and one note sung twice with a short dip between. */
bool writeScreenshotHumWav(const juce::File& file)
{
    struct SungNote { int midi; double seconds; bool joinNext; };
    const SungNote phrase[] { { 57, 0.50, false }, { 59, 0.35, true }, { 60, 0.75, false },
                              { 60, 0.40, false }, { 62, 0.40, true }, { 64, 0.95, false },
                              { 62, 0.40, true }, { 60, 1.10, false } };

    constexpr double sr = 48000.0;
    constexpr double leadIn = 0.4;
    double total = leadIn + 0.5;
    for (const auto& n : phrase)
        total += n.seconds + (n.joinNext ? 0.0 : 0.06);

    juce::AudioBuffer<float> buf(1, static_cast<int>(sr * total));
    buf.clear();
    auto* dst = buf.getWritePointer(0);
    juce::Random noise(20261207);
    for (int i = 0; i < buf.getNumSamples(); ++i)
        dst[i] = 0.002f * (noise.nextFloat() * 2.0f - 1.0f);

    const double twoPi = juce::MathConstants<double>::twoPi;
    double phase = 0.0;
    double t = leadIn;
    for (const auto& n : phrase) {
        const int start = static_cast<int>(t * sr);
        const int count = static_cast<int>(n.seconds * sr);
        for (int k = 0; k < count && start + k < buf.getNumSamples(); ++k) {
            const double local = static_cast<double>(k) / sr;
            double cents = 0.0;
            if (local < 0.08)
                cents -= 90.0 * (1.0 - local / 0.08);                       // scoop up into the note
            if (n.seconds > 0.6 && local > 0.2)
                cents += 40.0 * std::sin(twoPi * 5.5 * (local - 0.2));      // vibrato on long notes
            const double hz = 440.0 * std::pow(2.0, (n.midi - 69 + cents / 100.0) / 12.0);
            phase += twoPi * hz / sr;
            const double attack = std::min(1.0, local / 0.03);
            const double release = n.joinNext ? 1.0 : std::min(1.0, (n.seconds - local) / 0.05);
            const double amp = 0.3 * attack * release;
            dst[start + k] += static_cast<float>(amp * (std::sin(phase) + 0.45 * std::sin(2.0 * phase)
                                                        + 0.2 * std::sin(3.0 * phase) + 0.08 * std::sin(4.0 * phase)));
        }
        t += n.seconds + (n.joinNext ? 0.0 : 0.06);
    }

    juce::WavAudioFormat wav;
    file.deleteFile();
    std::unique_ptr<juce::OutputStream> out = file.createOutputStream();
    if (out == nullptr)
        return false;

    bool wrote = false;
    {
        const auto opts = juce::AudioFormatWriterOptions().withSampleRate(sr).withNumChannels(1).withBitsPerSample(16);
        if (auto writer = wav.createWriterFor(out, opts))
            wrote = writer->writeFromAudioSampleBuffer(buf, 0, buf.getNumSamples()) && writer->flush();
    }
    return wrote && file.existsAsFile() && file.getSize() > 0;
}


class DetachedPaneWindow final : public juce::DocumentWindow {
public:
    DetachedPaneWindow(const juce::String& title,
                       juce::Colour bg,
                       bool darkTitleBar,
                       juce::Component& nonOwnedContent,
                       int defaultW,
                       int defaultH,
                       juce::LookAndFeel& lookAndFeel,
                       juce::KeyListener& shortcuts,
                       bool show,
                       std::function<void()> onCloseCallback)
        : juce::DocumentWindow(title, bg, juce::DocumentWindow::allButtons),
          onClose(std::move(onCloseCallback))
    {
        setLookAndFeel(&lookAndFeel);
        addKeyListener(&shortcuts);
        setUsingNativeTitleBar(true);
        setContentNonOwned(&nonOwnedContent, false);
        setResizable(true, true);
        centreWithSize(defaultW, defaultH);
        setVisible(show); // the tests make windows too, and nobody should see those
        window_chrome::setTitleBarDark(*this, darkTitleBar);
    }

    ~DetachedPaneWindow() override
    {
        clearContentComponent();
        setLookAndFeel(nullptr);
    }

    void closeButtonPressed() override
    {
        if (onClose)
            onClose();
    }

    bool keyPressed(const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::escapeKey) {
            closeButtonPressed();
            return true;
        }
        return juce::DocumentWindow::keyPressed(key);
    }

private:
    std::function<void()> onClose;
};

/** Every small window of Kantus: the system's title bar in Kantus's colours. Escape closes it. */
class ToolWindow final : public juce::DialogWindow {
public:
    ToolWindow(const juce::String& title, juce::Colour background, std::function<void()> onCloseCallback)
        : juce::DialogWindow(title, background, true, true),
          onClose(std::move(onCloseCallback))
    {
        setUsingNativeTitleBar(true);
    }

    void closeButtonPressed() override
    {
        if (onClose)
            onClose();
    }

    bool keyPressed(const juce::KeyPress& key) override
    {
        if (key == juce::KeyPress::escapeKey) {
            closeButtonPressed();
            return true;
        }
        return juce::DialogWindow::keyPressed(key);
    }

    std::function<void()> onActivated;

protected:
    void activeWindowStatusChanged() override
    {
        juce::DialogWindow::activeWindowStatusChanged();
        if (isActiveWindow() && onActivated)
            onActivated();
    }

private:
    std::function<void()> onClose;
};

/** One line of the shortcut sheet: a category heading or a command with its keys. */
struct ShortcutSheetRow {
    bool isHeader = false;
    bool isPlaceholder = false;
    juce::String id;    // Command id for command rows.
    juce::String left;  // Category name or command label.
    juce::String right; // Every shortcut of the command, joined with ", ".
};

/** Scrollable list of sheet rows. The owning sheet sets its width and rows. */
class ShortcutSheetList final : public juce::Component {
public:
    explicit ShortcutSheetList(NormaLookAndFeel& lookAndFeel) : laf(lookAndFeel) {}

    void setRows(std::vector<ShortcutSheetRow> newRows)
    {
        rows = std::move(newRows);
        contentHeight = 0;
        for (const auto& row : rows)
            contentHeight += rowHeight(row);
        repaint();
    }

    int getContentHeight() const noexcept { return contentHeight; }

    int getCommandRowCount() const
    {
        return static_cast<int>(std::count_if(rows.begin(), rows.end(),
                                              [](const ShortcutSheetRow& row) { return !row.isHeader; }));
    }

    juce::String getShortcutTextForId(const juce::String& commandId) const
    {
        for (const auto& row : rows)
            if (! row.isHeader && row.id == commandId)
                return row.right;
        return {};
    }

    void paint(juce::Graphics& g) override
    {
        const auto& t = laf.theme();
        int y = 0;

        for (const auto& row : rows) {
            const juce::Rectangle<int> rowRect(0, y, getWidth(), rowHeight(row));
            y += rowHeight(row);

            if (row.isHeader) {
                g.setColour(NormaLookAndFeel::colour(t.text_primary));
                g.setFont(laf.makeFont(norma::core::text::strong));
                g.drawText(row.left, rowRect, juce::Justification::centredLeft);
                continue;
            }

            const auto keysFont = laf.makeFont(norma::core::text::label);
            const int keysWidth = juce::jmin(getWidth() / 2,
                                             static_cast<int>(std::ceil(text_fit::widthOf(keysFont, row.right)))
                                                 + px(norma::core::space::s12));
            auto labelArea = rowRect;
            const auto keysArea = labelArea.removeFromRight(keysWidth);

            g.setColour(NormaLookAndFeel::colour(row.isPlaceholder ? t.text_tertiary : t.text_secondary));
            g.setFont(laf.makeFont(norma::core::text::label));
            g.drawFittedText(row.left, labelArea.withTrimmedRight(px(norma::core::space::s12)),
                             juce::Justification::centredLeft, 1);

            g.setColour(NormaLookAndFeel::colour(row.isPlaceholder ? t.text_disabled : t.accent_text));
            g.setFont(keysFont);
            g.drawFittedText(row.right, keysArea.withTrimmedRight(px(norma::core::space::s6)),
                             juce::Justification::centredRight, 1);
        }
    }

private:
    static int rowHeight(const ShortcutSheetRow& row) noexcept
    {
        return px(row.isHeader ? norma::core::space::s24 : norma::core::space::s20);
    }

    NormaLookAndFeel& laf;
    std::vector<ShortcutSheetRow> rows;
    int contentHeight = 0;
};

/** Searchable, scrollable command and shortcut sheet built from the command registry. */
class ShortcutSheetComponent final : public juce::Component,
                                     private juce::KeyListener {
public:
    ShortcutSheetComponent(const commands::CommandRegistry& registry, NormaLookAndFeel& lookAndFeel)
        : commandRegistry(registry), laf(lookAndFeel), list(lookAndFeel)
    {
        setSize(px(norma::core::space::s48 * 16.0f), px(norma::core::space::s48 * 13.0f));

        searchBox.setFont(laf.makeFont(norma::core::text::body));
        NormaLookAndFeel::makeField(searchBox);
        ShortcutSheetComponent::lookAndFeelChanged();
        searchBox.onTextChange = [this] { rebuildRows(); };
        searchBox.addKeyListener(this);
        addAndMakeVisible(searchBox);

        changeButton.onClick = [this] {
            if (onChangeKeys)
                onChangeKeys();
        };
        addAndMakeVisible(changeButton);

        viewport.setViewedComponent(&list, false);
        viewport.setScrollBarsShown(true, false);
        addAndMakeVisible(viewport);

        rebuildRows();
        resized();
    }

    /** Opens the window where the keys are changed. */
    std::function<void()> onChangeKeys;

    void lookAndFeelChanged() override
    {
        searchBox.setTextToShowWhenEmpty("Search commands", NormaLookAndFeel::colour(laf.theme().text_tertiary));
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto& t = laf.theme();
        g.fillAll(NormaLookAndFeel::colour(t.surface_chrome));

        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::label));
        const auto paletteKey = commandRegistry.shortcutText("kantus.view.commandPalette");
        g.drawText("A command without a key runs from its menu or from the ask line"
                       + (paletteKey.isEmpty() ? juce::String() : " (" + paletteKey + ")") + ".",
                   hintBounds, juce::Justification::centredLeft);

        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.fillRect(separatorBounds);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(px(norma::core::space::s20), px(norma::core::space::s16));
        auto top = area.removeFromTop(px(norma::core::size::controlMd));
        laf.placeButtons(top, { &changeButton });
        searchBox.setBounds(top.withRight(changeButton.getX() - px(norma::core::space::s8)));
        area.removeFromTop(px(norma::core::space::s4));
        hintBounds = area.removeFromTop(px(norma::core::space::s20));
        area.removeFromTop(px(norma::core::space::s8));
        separatorBounds = area.removeFromTop(px(norma::core::border::width));
        area.removeFromTop(px(norma::core::space::s12));
        viewport.setBounds(area);
        updateListLayout();
    }

    /** Puts the keyboard in the search field. */
    void focusSearch() { searchBox.grabKeyboardFocus(); }

    /** Number of command rows currently listed, for the self-tests. */
    int getCommandRowCountForTest() const { return list.getCommandRowCount(); }
    juce::String getShortcutTextForIdForTest(const juce::String& commandId) const
    {
        return list.getShortcutTextForId(commandId);
    }

    bool keyPressed(const juce::KeyPress& key) override { return closeOnEscape(key); }

private:
    bool keyPressed(const juce::KeyPress& key, juce::Component*) override { return closeOnEscape(key); }

    bool closeOnEscape(const juce::KeyPress& key)
    {
        if (!(key == juce::KeyPress::escapeKey))
            return false;

        // Close after the key event returns: the window owns this sheet.
        juce::Component::SafePointer<ShortcutSheetComponent> safeThis(this);
        juce::MessageManager::callAsync([safeThis] {
            if (safeThis == nullptr)
                return;
            if (auto* window = safeThis->findParentComponentOfClass<juce::DialogWindow>())
                window->closeButtonPressed();
        });
        return true;
    }

    void updateListLayout()
    {
        // The scrollbar's place is kept free, so it never covers the keys.
        list.setSize(viewport.getWidth() - viewport.getScrollBarThickness(), list.getContentHeight());
    }

    void rebuildRows()
    {
        const auto filter = searchBox.getText().trim();
        std::vector<ShortcutSheetRow> rows;

        juce::StringArray categories;
        for (const auto& spec : commandRegistry.all())
            categories.addIfNotAlreadyThere(spec.category);

        for (const auto& category : categories) {
            std::vector<ShortcutSheetRow> commandRows;

            for (const auto& spec : commandRegistry.all()) {
                if (spec.category != category)
                    continue;

                juce::StringArray keys;
                for (const auto& shortcut : commandRegistry.effectiveShortcuts(spec.id))
                    keys.add(commands::CommandRegistry::keyPressToText(shortcut));
                const auto keysText = keys.joinIntoString(" or ");

                if (filter.isNotEmpty()
                    && !spec.label.containsIgnoreCase(filter)
                    && !category.containsIgnoreCase(filter)
                    && !keysText.containsIgnoreCase(filter))
                    continue;

                ShortcutSheetRow row;
                row.id = spec.id;
                row.left = spec.label;
                row.right = keysText;
                row.isPlaceholder = spec.execute == nullptr;
                commandRows.push_back(std::move(row));
            }

            if (commandRows.empty())
                continue;

            ShortcutSheetRow header;
            header.isHeader = true;
            header.left = category;
            rows.push_back(std::move(header));
            rows.insert(rows.end(), commandRows.begin(), commandRows.end());
        }

        list.setRows(std::move(rows));
        updateListLayout();
    }

    const commands::CommandRegistry& commandRegistry;
    NormaLookAndFeel& laf;
    ShortcutSheetList list;
    juce::TextEditor searchBox;
    juce::TextButton changeButton { "Change shortcuts..." };
    juce::Viewport viewport;
    juce::Rectangle<int> hintBounds;
    juce::Rectangle<int> separatorBounds;
};

/** Small About card. */
class AboutKantusComponent final : public juce::Component {
public:
    explicit AboutKantusComponent(NormaLookAndFeel& lookAndFeel) : laf(lookAndFeel)
    {
        setSize(px(norma::core::space::s48 * 9.5f), px(norma::core::space::s48 * 3.0f));
    }

    void paint(juce::Graphics& g) override
    {
        const auto& t = laf.theme();
        g.fillAll(NormaLookAndFeel::colour(t.surface_chrome));

        auto area = getLocalBounds().reduced(px(norma::core::space::s24));
        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.setFont(laf.makeFont(norma::core::text::title));
        g.drawText("Kantus", area.removeFromTop(px(norma::core::space::s32)), juce::Justification::centredLeft);

        g.setColour(NormaLookAndFeel::colour(t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawText("Version 0.1.0", area.removeFromTop(px(norma::core::space::s20)), juce::Justification::centredLeft);

        area.removeFromTop(px(norma::core::space::s8));
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawFittedText("A music studio where Magenta plays with you and Auris does what you ask.\n"
                         "Made with JUCE 9, Tracktion Engine, Magenta RealTime and Norma.",
                         area, juce::Justification::topLeft, 4);
    }

private:
    NormaLookAndFeel& laf;
};

/** MIDI input switches, one row of 24 px each. JUCE's selector draws its MIDI rows at 22 px. */
class MidiInputRowsComponent final : public juce::Component {
public:
    MidiInputRowsComponent(juce::AudioDeviceManager& manager, NormaLookAndFeel& lookAndFeel)
        : deviceManager(manager), laf(lookAndFeel)
    {
        MidiInputRowsComponent::lookAndFeelChanged();
        heading.setText("MIDI keyboards", juce::dontSendNotification);
        heading.setFont(lookAndFeel.makeFont(norma::core::text::label));
        addAndMakeVisible(heading);

        noInputsLabel.setText("No MIDI keyboards found", juce::dontSendNotification);
        noInputsLabel.setFont(lookAndFeel.makeFont(norma::core::text::label));
        addChildComponent(noInputsLabel);

        for (const auto& device : juce::MidiInput::getAvailableDevices()) {
            auto row = std::make_unique<juce::ToggleButton>(device.name);
            row->setToggleState(deviceManager.isMidiInputDeviceEnabled(device.identifier), juce::dontSendNotification);
            row->onClick = [this, identifier = device.identifier, button = row.get()] {
                deviceManager.setMidiInputDeviceEnabled(identifier, button->getToggleState());
            };
            addAndMakeVisible(*row);
            rows.push_back(std::move(row));
        }
        noInputsLabel.setVisible(rows.empty());
    }

    void lookAndFeelChanged() override
    {
        for (auto* label : { &heading, &noInputsLabel })
            label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(laf.theme().text_secondary));
    }

    /** Heading plus one row per device; an empty list still takes one row for its notice. */
    int getPreferredHeight() const
    {
        return px(norma::core::space::s24) * (1 + juce::jmax(1, static_cast<int>(rows.size())));
    }

    void resized() override
    {
        const int rowH = px(norma::core::space::s24);
        auto area = getLocalBounds();
        heading.setBounds(area.removeFromTop(rowH));
        if (rows.empty())
            noInputsLabel.setBounds(area.removeFromTop(rowH));
        for (auto& row : rows)
            row->setBounds(area.removeFromTop(rowH));
    }

private:
    juce::AudioDeviceManager& deviceManager;
    NormaLookAndFeel& laf;
    juce::Label heading;
    juce::Label noInputsLabel;
    std::vector<std::unique_ptr<juce::ToggleButton>> rows;
};

/** JUCE's own words in the audio settings and the text fields' menu, in the words Kantus uses. */
void usePlainWordsForJuce()
{
    juce::LocalisedStrings::setCurrentMappings(new juce::LocalisedStrings(
        "language: English\n"
        "countries: us gb\n"
        "\n"
        "\"Audio device type:\" = \"Driver\"\n"
        "\"Device:\" = \"Audio interface\"\n"
        "\"Output:\" = \"Output\"\n"
        "\"Input:\" = \"Input\"\n"
        "\"Active output channels:\" = \"Outputs in use\"\n"
        "\"Active input channels:\" = \"Inputs in use\"\n"
        "\"Sample rate:\" = \"Sample rate\"\n"
        "\"Audio buffer size:\" = \"Buffer\"\n"
        "\"MIDI Output:\" = \"MIDI goes out to\"\n"
        "\"none\" = \"Nothing\"\n"
        "\"Test\" = \"Play a tone\"\n"
        "\"Control Panel\" = \"Driver settings\"\n"
        "\"Plays a test tone\" = \"Plays a short tone, to hear that it works\"\n"
        "\"Opens the device's own control panel\" = \"Opens the settings of the interface's own driver\"\n"
        "\"Reset Device\" = \"Restart the interface\"\n"
        "\"(no audio output channels found)\" = \"(no outputs)\"\n"
        "\"(no audio input channels found)\" = \"(no inputs)\"\n"
        "\"Error when trying to open audio device!\" = \"The audio interface did not open\"\n",
        false));
}

/** Shared Audio and MIDI settings panel used by the dialog and the screenshot harness. */
class SettingsPanelComponent final : public juce::Component {
public:
    SettingsPanelComponent(juce::AudioDeviceManager& manager, NormaLookAndFeel& lookAndFeel)
        : laf(lookAndFeel),
          deviceManager(manager),
          selector(manager, 0, 32, 1, 32, false, true, true, false),
          midiRows(manager, lookAndFeel)
    {
        setLookAndFeel(&laf);
        selector.setLookAndFeel(&laf);
        addAndMakeVisible(selector);
        addAndMakeVisible(midiRows);
        setSize(px(norma::core::space::s48 * 12.0f), px(norma::core::space::s48 * 10.5f));
    }

    ~SettingsPanelComponent() override
    {
        selector.setLookAndFeel(nullptr);
        setLookAndFeel(nullptr);
    }

    void paint(juce::Graphics& g) override
    {
        const auto& t = laf.theme();
        g.fillAll(NormaLookAndFeel::colour(t.surface_chrome));
        auto area = getLocalBounds().reduced(px(norma::core::space::s16));

        const bool hasOutput = deviceManager.getCurrentAudioDevice() != nullptr;
        auto statusRow = area.removeFromTop(px(norma::core::space::s24));
        const float dotSize = norma::core::space::s6;
        g.setColour(NormaLookAndFeel::colour(hasOutput ? t.status_done : t.status_failed));
        g.fillEllipse(static_cast<float>(statusRow.getX()),
                      static_cast<float>(statusRow.getCentreY()) - dotSize * 0.5f,
                      dotSize, dotSize);
        g.setColour(NormaLookAndFeel::colour(t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawText(hasOutput ? "Sound is ready. What you change here works at once."
                             : "No sound comes out yet. Choose your audio interface below.",
                   statusRow.withTrimmedLeft(px(norma::core::space::s12)),
                   juce::Justification::centredLeft);

        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.fillRect(area.getX(), area.getY() + px(norma::core::space::s2),
                   area.getWidth(), px(norma::core::border::width));
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(px(norma::core::space::s16));
        area.removeFromTop(px(norma::core::space::s24) + px(norma::core::space::s6));
        selector.setBounds(area.withHeight(std::max(area.getHeight(), selector.getHeight())));
        placeMidiRows();

        // JUCE sizes each selector label from the font it measured at attach time, so
        // some labels end up narrower than the font they draw with. Widen each label to
        // its measured text, keeping its right edge against the drop-down.
        auto widen = [](auto&& self, juce::Component& parent) -> void {
            for (auto* child : parent.getChildren()) {
                if (child == nullptr)
                    continue;

                if (auto* label = dynamic_cast<juce::Label*>(child)) {
                    const auto text = label->getText();
                    if (text.isNotEmpty()) {
                        const auto needed = juce::GlyphArrangement::getStringWidthInt(label->getFont(), text)
                                            + label->getBorderSize().getLeftAndRight();
                        auto bounds = label->getBounds();
                        if (bounds.getWidth() < needed) {
                            const auto right = bounds.getRight();
                            bounds.setX(std::max(0, right - needed));
                            bounds.setWidth(right - bounds.getX());
                            label->setBounds(bounds);
                        }
                    }
                }

                self(self, *child);
            }
        };
        widen(widen, *this);
    }

    /** The selector is as tall as the interface needs; the keyboards follow it. */
    void childBoundsChanged(juce::Component* child) override
    {
        if (child == &selector)
            placeMidiRows();
    }

private:
    void placeMidiRows()
    {
        const int pad = px(norma::core::space::s16);
        // JUCE writes "<< Nothing >>" for no device.
        const auto sayNothing = [](juce::Component* control) {
            auto* box = dynamic_cast<juce::ComboBox*>(control);
            if (box == nullptr || box->indexOfItemId(-1) < 0)
                return;
            const bool chosen = box->getSelectedId() == -1;
            box->changeItemText(-1, "Nothing");
            if (chosen)
                box->setText("Nothing", juce::dontSendNotification);
        };
        for (auto* child : selector.getChildren()) {
            sayNothing(child);
            for (auto* control : child->getChildren())
                sayNothing(control);
        }

        midiRows.setBounds(pad, selector.getBottom() + px(norma::core::space::s8), getWidth() - 2 * pad,
                           midiRows.getPreferredHeight());
        if (const int wanted = midiRows.getBottom() + pad; wanted != getHeight())
            setSize(getWidth(), wanted);
    }

    NormaLookAndFeel& laf;
    juce::AudioDeviceManager& deviceManager;
    juce::AudioDeviceSelectorComponent selector;
    MidiInputRowsComponent midiRows;
};

} // namespace

/** What the typing keys play: an instrument's name, or what to do when there is none. */
static juce::String typingTargetName(const te::AudioTrack* track)
{
    return track != nullptr && ProjectController::isMidiTrack(*track) ? track->getName()
                                                                      : juce::String("Select an instrument");
}

/** "Bass", "Bass and Keys", "Bass, Keys and Drums", or "5 players". */
static juce::String joinNames(const juce::StringArray& names)
{
    if (names.size() > 3)
        return juce::String(names.size()) + " players";

    if (names.size() < 2)
        return names[0];

    auto first = names;
    first.removeRange(names.size() - 1, 1);
    return first.joinIntoString(", ") + " and " + names[names.size() - 1];
}

/** Non-blocking notice above the arrange area. Closes on Close, on a click or after a short timeout. */
class NoticeBanner final : public juce::Component,
                           private juce::Timer {
public:
    explicit NoticeBanner(NormaLookAndFeel& lookAndFeel) : laf(lookAndFeel)
    {
        closeBtn.setButtonText("Close");
        closeBtn.setWantsKeyboardFocus(false);
        closeBtn.setMouseClickGrabsKeyboardFocus(false);
        closeBtn.onClick = [this] {
            // The device notice stays closed until its text changes (MainComponent checks this).
            if (stickyNotice && onStickyClosed)
                onStickyClosed(message);
            dismiss();
        };
        addAndMakeVisible(closeBtn);
        actionBtn.setWantsKeyboardFocus(false);
        actionBtn.setMouseClickGrabsKeyboardFocus(false);
        actionBtn.onClick = [this] {
            auto action = pendingAction;
            if (! stickyNotice)
                dismiss();
            if (action)
                action();
        };
        addChildComponent(actionBtn);
        setWantsKeyboardFocus(false);
        setVisible(false);
    }

    /** Shows the message, replacing any notice already on screen, and restarts the timeout. */
    void show(const juce::String& newMessage)
    {
        show(newMessage, {}, {});
    }

    /** Shows the message with an optional action button that runs its action and closes the notice. */
    void show(const juce::String& newMessage,
              const juce::String& actionLabel,
              std::function<void()> action)
    {
        showMessage(newMessage, actionLabel, std::move(action), false);
    }

    /** Shows a notice that stays up until dismiss() is called, without the auto-hide timer. */
    void showSticky(const juce::String& newMessage,
                    const juce::String& actionLabel,
                    std::function<void()> action)
    {
        showMessage(newMessage, actionLabel, std::move(action), true);
    }

    bool isSticky() const noexcept { return stickyNotice; }
    void clickCloseForTest()
    {
        if (closeBtn.onClick)
            closeBtn.onClick();
    }
    /** Called with the text when the owner closes a sticky notice. */
    std::function<void(const juce::String&)> onStickyClosed;
    const juce::String& getMessage() const noexcept { return message; }

    void dismiss()
    {
        stopTimer();
        stickyNotice = false;
        pendingAction = {};
        actionBtn.setVisible(false);
        setVisible(false);
    }

    void paint(juce::Graphics& g) override
    {
        const auto& t = laf.theme();
        const auto box = getLocalBounds().toFloat().reduced(norma::core::border::width * 0.5f);
        const float radius = norma::core::radius::md;

        g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
        g.fillRoundedRectangle(box, radius);
        g.setColour(NormaLookAndFeel::colour(t.line_edge));
        g.drawRoundedRectangle(box, radius, norma::core::border::width);

        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.setFont(laf.makeFont(norma::core::text::body));
        g.drawFittedText(message, textBounds(), juce::Justification::centredLeft, 1);
    }

    void resized() override
    {
        auto buttons = getLocalBounds().reduced(px(norma::core::space::s4));
        closeBtn.setBounds(buttons.removeFromRight(closeButtonWidth()));
        if (actionBtn.isVisible()) {
            buttons.removeFromRight(px(norma::core::space::s4));
            actionBtn.setBounds(buttons.removeFromRight(actionButtonWidth()));
        }
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        if (! stickyNotice)
            dismiss();
    }

private:
    static constexpr int noticeTimeoutMs = 6000;

    void showMessage(const juce::String& newMessage,
                     const juce::String& actionLabel,
                     std::function<void()> action,
                     bool sticky)
    {
        message = newMessage;
        stickyNotice = sticky;
        pendingAction = (action != nullptr && actionLabel.isNotEmpty()) ? std::move(action)
                                                                        : std::function<void()>{};
        actionBtn.setButtonText(actionLabel);
        actionBtn.setVisible(pendingAction != nullptr);
        setSize(preferredWidth(), px(norma::core::size::controlLg));
        setVisible(true);
        toFront(false);
        if (stickyNotice)
            stopTimer();
        else
            startTimer(noticeTimeoutMs);
        resized();
        repaint();
    }

    int closeButtonWidth() const noexcept { return px(norma::core::space::s48 * 2.0f); }

    int actionButtonWidth() const
    {
        if (! actionBtn.isVisible())
            return 0;

        const int textWidth = juce::GlyphArrangement::getStringWidthInt(laf.makeFont(norma::core::text::label),
                                                                        actionBtn.getButtonText());
        return juce::jmax(px(norma::core::space::s48 * 2.0f),
                          textWidth + px(norma::core::space::s16) * 2);
    }

    int buttonAreaWidth() const
    {
        int width = closeButtonWidth();
        if (actionBtn.isVisible())
            width += actionButtonWidth() + px(norma::core::space::s4);
        return width;
    }

    int preferredWidth() const
    {
        const int pad = px(norma::core::space::s16);
        const int maxWidth = px(norma::core::space::s48 * 24.0f);
        const int textWidth = juce::GlyphArrangement::getStringWidthInt(laf.makeFont(norma::core::text::body), message);
        return juce::jmin(maxWidth, pad + textWidth + pad + buttonAreaWidth());
    }

    juce::Rectangle<int> textBounds() const
    {
        return getLocalBounds().withTrimmedRight(buttonAreaWidth()).reduced(px(norma::core::space::s16), 0);
    }

    void timerCallback() override
    {
        if (! stickyNotice)
            dismiss();
    }

    NormaLookAndFeel& laf;
    juce::TextButton closeBtn;
    juce::TextButton actionBtn;
    juce::String message;
    std::function<void()> pendingAction;
    bool stickyNotice = false;
};

class BounceProgressThread final : public juce::ThreadWithProgressWindow {
public:
    BounceProgressThread(ExportController& exporterToUse,
                         const ExportSettings& settingsToUse,
                         bool stemsToUse,
                         const juce::File& destinationToUse)
        : juce::ThreadWithProgressWindow("Bouncing...", true, true),
          exporter(exporterToUse),
          settings(settingsToUse),
          stems(stemsToUse),
          destination(destinationToUse)
    {
        setStatusMessage(stems ? "Writing one file per track" : "Writing the file");
    }

    void run() override
    {
        auto onProgress = [this](float p) {
            setProgress(static_cast<double>(p));
        };
        auto onCancel = [this]() {
            return threadShouldExit();
        };
        outcome = stems ? exporter.exportStems(destination, settings, onProgress, onCancel)
                        : exporter.exportTo(destination, settings, onProgress, onCancel);
    }

    ExportController& exporter;
    ExportSettings settings;
    bool stems = false;
    juce::File destination;
    ExportOutcome outcome;
};

/** Lets an Edit swap or quit stop a bounce before the Edit it renders is destroyed. */
class BounceBackgroundWork final : public AudioSession::BackgroundWork {
public:
    explicit BounceBackgroundWork(juce::ThreadWithProgressWindow& threadToStop)
        : thread(threadToStop)
    {
    }

    void cancelAndWaitForEditWork() override
    {
        thread.signalThreadShouldExit();
        thread.stopThread(5000);
    }

private:
    juce::ThreadWithProgressWindow& thread;
};

ControlBarOutputMeter::ControlBarOutputMeter(AudioSession& sessionToUse, NormaLookAndFeel& lookAndFeel)
    : session(sessionToUse),
      laf(lookAndFeel)
{
    setInterceptsMouseClicks(false, false);
    startTimerHz(30);
}

void ControlBarOutputMeter::timerCallback()
{
    // Only consume the master levels while the meter can be painted, as before (U4-20).
    if (! isShowing())
        return;

    const auto [left, right] = session.getMasterPeaks();
    updateShownLevels(left, right);
}

void ControlBarOutputMeter::updateShownLevels(float left, float right)
{
    const float l = juce::jlimit(0.0f, 1.0f, left);
    const float r = juce::jlimit(0.0f, 1.0f, right);

    if (l == counters.shownL && r == counters.shownR)
        return;

    counters.shownL = l;
    counters.shownR = r;
    ++counters.repaints;
    repaint();
}

void ControlBarOutputMeter::paint(juce::Graphics& g)
{
    ++counters.paints;
    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto bounds = getLocalBounds().toFloat();

    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRoundedRectangle(bounds, norma::core::radius::xs);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.drawRoundedRectangle(bounds.reduced(norma::core::border::width * 0.5f),
                           norma::core::radius::xs,
                           norma::core::border::width);

    auto inner = bounds.reduced(norma::core::space::s4);
    const auto labelArea = inner.removeFromLeft(norma::core::space::s16);
    const float gap = norma::core::border::width;
    const float barW = juce::jmax(norma::core::border::width,
                                  (inner.getWidth() - gap) * 0.5f);

    auto drawBar = [&](float x, float level) {
        auto bar = juce::Rectangle<float>(x, inner.getY(), barW, inner.getHeight());
        g.setColour(NormaLookAndFeel::colour(t.surface_base));
        g.fillRect(bar);
        const float clamped = juce::jlimit(0.0f, 1.0f, level);
        if (clamped <= 0.0001f)
            return;
        g.setColour(NormaLookAndFeel::colour(clamped > 0.98f ? d.meterClip
                                                             : (clamped > 0.8f ? d.meterWarn : d.meterSafe)));
        g.fillRect(bar.withTop(bar.getBottom() - bar.getHeight() * clamped));
    };

    drawBar(inner.getX(), counters.shownL);
    drawBar(inner.getX() + barW + gap, counters.shownR);

    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::label, true));
    g.drawFittedText("Out", labelArea.toNearestInt(), juce::Justification::centredLeft, 1);
}

/** Divider between the arrange and the bottom dock. Drag it to resize the dock, or focus it and press Up or Down. */
class DockSplitter final : public juce::Component {
public:
    std::function<void()> onDragStart;
    std::function<void(int distanceFromDragStart)> onDragTo;
    std::function<void(int dividerDeltaY)> onNudge;

    explicit DockSplitter(NormaLookAndFeel& lookAndFeel) : laf(lookAndFeel)
    {
        setWantsKeyboardFocus(true);
        setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
    }

    void paint(juce::Graphics& g) override
    {
        const int lineH = px(norma::core::border::width);
        g.setColour(NormaLookAndFeel::colour(laf.theme().line_divider));
        g.fillRect(0, (getHeight() - lineH) / 2, getWidth(), lineH);
    }

    void mouseDown(const juce::MouseEvent&) override
    {
        if (onDragStart != nullptr)
            onDragStart();
    }

    void mouseDrag(const juce::MouseEvent& event) override
    {
        if (onDragTo != nullptr)
            onDragTo(event.getDistanceFromDragStartY());
    }

    bool keyPressed(const juce::KeyPress& key) override
    {
        const int step = px(norma::core::space::s8);
        if (key.getKeyCode() == juce::KeyPress::upKey) {
            if (onNudge != nullptr)
                onNudge(-step);
            return true;
        }
        if (key.getKeyCode() == juce::KeyPress::downKey) {
            if (onNudge != nullptr)
                onNudge(step);
            return true;
        }
        return false;
    }

private:
    NormaLookAndFeel& laf;
};

MainComponent::MainComponent(AudioSession& audioSession, Appearance appearance)
    : session(audioSession)
{
    laf.setAppearance(appearance);
    appearanceChoice = appearance == Appearance::light ? AppearanceChoice::light : AppearanceChoice::dark;
    setLookAndFeel(&laf);
    // Alerts, progress windows and callouts without a parent take the default look.
    juce::LookAndFeel::setDefaultLookAndFeel(&laf);
    usePlainWordsForJuce();
    // Everything in the window is painted by this component or an opaque child.
    setOpaque(true);
    setWantsKeyboardFocus(true);
    setupCommands();
    setupControls();
    setupSubViews();
    applyReviewCommentsShown();
    applyThemeColours();

    setupAskLine();

    menuModel = std::make_unique<menus::MainMenuModel>(commandRegistry, [this] { refreshAfterCommand(); });
    menuModel->setRecentProjectsProvider([] { return recent_projects::load(ui_settings::file()); });
    menuModel->onRecentProjectChosen([this](const juce::File& project) { openRecentProject(project); });
    menuModel->onClearRecentProjects([this] { commandRegistry.invoke("kantus.file.clearRecentProjects"); });
    menuBar.setModel(menuModel.get());
    menuBar.setComponentID("kantus.menuBar");
    menuBar.setLookAndFeel(&laf);
    addAndMakeVisible(menuBar);

    songNameLabel.setComponentID("kantus.songName");
    songNameLabel.setInterceptsMouseClicks(false, false);
    songNameLabel.setJustificationType(juce::Justification::centredRight);
    songNameLabel.setMinimumHorizontalScale(1.0f);
    addAndMakeVisible(songNameLabel);
    volumeLabel.setText("Volume", juce::dontSendNotification);
    volumeLabel.setInterceptsMouseClicks(false, false);
    volumeLabel.setMinimumHorizontalScale(1.0f);
    addChildComponent(volumeLabel);

    tooltipWindow = std::make_unique<juce::TooltipWindow>(this, 700);
    tooltipWindow->setLookAndFeel(&laf);

    controlBarConfig = ControlBarModel::StateStore::read(session.getEdit().state);
    if (!ControlBarModel::StateStore::readIfPresent(session.getEdit().state).has_value())
        controlBarConfig = ControlBarModel::StateStore::readUserDefault();
    // Komites Live is part of every bar; the headless default set keeps the Logic defaults.
    controlBarConfig.setEnabled("komitesLive", true);
    syncFromSession();
    setSize(px(norma::core::space::s48 * 30.0f), px(norma::core::space::s48 * 18.75f));
    lastSafetyTickMs = juce::Time::currentTimeMillis();
    updateWindowTitle();
    session.addListener(this);
    session.addBackgroundWork(this);
    session.setScreenshotProvider([this](const juce::File& file, int width, int height, float scale) {
        return renderToPng(file, width, height, scale);
    });
    MidiLearnController::instance().load();
    MidiLearnController::install(session);
    session.setKnobOverride([this](const AudioSession::MidiLearnEvent& event) {
        return handleKomitesKnobEvent(event);
    });
    MidiLearnController::instance().setSelectedTrack([this]() -> te::Track* { return getSelectedTrack(); });
    MidiLearnController::instance().onKeyboardKnobTurned = [this](te::Track& track, int index) { showKeyboardKnob(track, index); };
    knobReadout = std::make_unique<KnobReadout>(laf);
    addChildComponent(*knobReadout);
    noticeBanner = std::make_unique<NoticeBanner>(laf);
    noticeBanner->onStickyClosed = [this](const juce::String& text) {
        if (text == rehearsalStripText) {
            rehearsalStripClosed = true;
        } else if (text == keepBarText) {
            keepBarClosed = true;
            playedPassIds.clear();
            lookForPassesUntilMs = 0;
        } else {
            audioDeviceNoticeClosedText = text;
        }
    };
    addChildComponent(*noticeBanner);
    session.getSketchController().onSketchReady = [this](te::EditItemID readyClipId) {
        if (auto* clip = te::findClipForID(session.getEdit(), readyClipId))
            if (auto* wave = dynamic_cast<te::WaveAudioClip*>(clip))
                openSongSketchWindow(wave);
    };
    juce::Desktop::getInstance().addFocusChangeListener(this);
    startTimerHz(30);

    // X2-01 + X2-02: defer library scans and capability export until after the first window shows.
    juce::MessageManager::callAsync([safeThis = juce::Component::SafePointer<MainComponent>(this)] {
        if (safeThis == nullptr)
            return;

        safeThis->ensureLibraryRowsLoaded();

        const auto capabilitiesRoot = CapabilityExporter::defaultRoot();
        const auto builtInFolder = capabilitiesRoot.getChildFile("BuiltIn");
        if (builtInFolder.getNumberOfChildFiles(juce::File::findFiles, "*.md") == 0)
            CapabilityExporter::exportBuiltIns(safeThis->session.getEngine(), capabilitiesRoot);

        ContentCapabilityExportThread::startOnce(capabilitiesRoot);
    });
}

MainComponent::MainComponent(AudioSession& audioSession, AppearanceChoice choice)
    : MainComponent(audioSession, appearance_settings::resolve(choice, appearance_settings::isSystemDark()))
{
    appearanceChoice = choice;
    updateDarkModeListener();
}

MainComponent::~MainComponent()
{
    // An open file window lets messages through while it closes, so it goes while everything is there.
    projectFileChooser.reset();
    // A window that waits for an answer draws with this window's look, and nobody can answer it now.
    while (juce::Component::SafePointer<juce::Component> open = juce::Component::getCurrentlyModalComponent()) {
        if (auto* window = dynamic_cast<juce::DocumentWindow*>(open.getComponent()))
            window->closeButtonPressed();
        if (open != nullptr) {
            open->exitModalState(0);
            open->setVisible(false);
        }
    }
    if (startup_settings::songBeingOpened(ui_settings::file()).isNotEmpty())
        startup_settings::setSongBeingOpened(ui_settings::file(), {}); // closed by hand, not by a bad song
    // Stop new alerts and callouts from resolving to this window's look while it is torn down.
    juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
    juce::Desktop::getInstance().removeDarkModeSettingListener(this);
    juce::Desktop::getInstance().removeFocusChangeListener(this);
    if (keyWindow != nullptr)
        keyWindow->removeKeyListener(this);
    session.setKnobOverride({});
    MidiLearnController::instance().setSelectedTrack({});
    MidiLearnController::instance().onKeyboardKnobTurned = {};
    session.setScreenshotProvider({});
    session.setAudioSettingsWindowOpen(false);
    stopTimer();
    session.removeListener(this);
    session.removeBackgroundWork(this);
    session.getSketchController().onSketchReady = {};
    if (auto* writer = session.getPartWriter())
        writer->onFinished = writer->onHeld = {};
    audioEditorWindow.reset();
    closeRecordingWindow();
    dockedKomitesPlayerView.reset();
    dockedJamViewport.setViewedComponent(nullptr, false);
    dockedJamView.reset();
    dockedSectionsViewport.setViewedComponent(nullptr, false);
    dockedSectionBandView.reset();
    dockedAudioView.reset();
    stemSeparationWindow.reset();
    StemSeparationWindow::releaseSharedClient();
    freezeController.reset();
    tooltipWindow.reset();
    menuBar.setModel(nullptr);
    mixerPopOutWindow.reset();
    pianoRollPopOutWindow.reset();
    builtInPluginWindow.reset();
    shortcutsWindow.reset();
    aboutWindow.reset();
    settingsWindow.reset();
    komitesSettingsWindow.reset();
    settingsPreview.reset();
    screenshotOverlay.reset();
    inlineEqOverlayView.reset();
    commandRegistry.onBeforeCommand = nullptr;
    aurisWork.reset();
    hearBeforeVeil.reset();
    nextSteps.reset();
    if (arrangeView != nullptr) {
        arrangeView->getUpdateLabel = nullptr;
        arrangeView->onUpdateParts = nullptr;
    }
    magentaParts.reset();
    spokenRequest.reset();
    askLine.reset();
    aurisCard.reset();
    arrangeView.reset();
    inspectorTrackStrip.reset();
    inspectorMasterStrip.reset();
    mixerView.reset();
    pianoRollView.reset();
    menuModel.reset();
    setLookAndFeel(nullptr);
}

void MainComponent::applyThemeColours()
{
    const auto& t = laf.theme();
    songNameLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
    volumeLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
    const auto& d = laf.daw();

    playBtn.setActiveColors(t.solid_fill, t.solid_onFill);
    recordBtn.setActiveColors(d.record, t.solid_onFill);
    cycleBtn.setActiveColors(d.cycle, t.solid_onFill);
    clickBtn.setActiveColors(t.accent_fill, t.accent_onFill);
    lowLatencyBtn.setActiveColors(t.accent_fill, t.accent_onFill);
    libraryBtn.setActiveColors(t.accent_fill, t.accent_onFill);
    inspectorBtn.setActiveColors(t.accent_fill, t.accent_onFill);
    mixerBtn.setActiveColors(t.accent_fill, t.accent_onFill);
    editorBtn.setActiveColors(t.accent_fill, t.accent_onFill);
    listEditorsBtn.setActiveColors(t.accent_fill, t.accent_onFill);


    komitesPillBtn.setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(t.surface_raised));
    komitesPillBtn.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_secondary));
    lastKomitesPillText.clear();
    lastKomitesPillTone = -1;
    updateKomitesPill();

    snapshotBtn.setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(t.surface_raised));
    snapshotBtn.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_secondary));

    for (auto* btn : { &replaceBtn, &punchBtn, &countInBtn }) {
        btn->setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.accent_fill));
        btn->setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.accent_onFill));
    }

    librarySearch.setTextToShowWhenEmpty("Search sounds", NormaLookAndFeel::colour(t.text_tertiary));
    librarySearch.setColour(juce::TextEditor::backgroundColourId, juce::Colour());
    librarySearch.setColour(juce::TextEditor::outlineColourId, juce::Colour());
    librarySearch.setColour(juce::TextEditor::focusedOutlineColourId, NormaLookAndFeel::colour(t.line_ring));
    librarySearch.setColour(juce::TextEditor::textColourId, NormaLookAndFeel::colour(t.text_primary));
    librarySearch.setColour(juce::TextEditor::highlightColourId, NormaLookAndFeel::colour(t.accent_fill));
    librarySearch.setColour(juce::TextEditor::highlightedTextColourId, NormaLookAndFeel::colour(t.accent_onFill));

    for (auto* btn : { &bottomMixerTabBtn, &bottomEditorTabBtn }) {
        // One segmented control: the selected segment sits raised, the other recedes.
        btn->setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(t.surface_sunken));
        btn->setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.surface_raised));
        btn->setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.text_primary));
        btn->setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_secondary));
    }
    for (auto* btn : { &bottomPlayerTabBtn, &bottomJamTabBtn, &bottomSectionsTabBtn, &bottomAudioTabBtn }) {
        btn->setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(t.surface_sunken));
        btn->setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.surface_raised));
        btn->setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.text_primary));
        btn->setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_secondary));
    }
}

std::vector<juce::ResizableWindow*> MainComponent::topLevelToolWindows() const
{
    // Every modeless top-level window this component owns. A new window belongs here so
    // the appearance refresh reaches it too.
    return {
        undoHistoryWindow.get(), mixerPopOutWindow.get(), pianoRollPopOutWindow.get(), tunerWindow.get(),
        settingsWindow.get(), komitesSettingsWindow.get(), builtInPluginWindow.get(), patternEditorWindow.get(),
        keyCommandsWindow.get(), shortcutsWindow.get(), aboutWindow.get(), customizeWindow.get(),
        essentialsWindow.get(), audioEditorWindow.get(), stemSeparationWindow.get(),
        humToBandWindow.get(), bounceWindow.get(), finishSongWindow.get(), soundWindow.get(),
        pluginManagerWindow.get()
    };
}

void MainComponent::applyAppearance(Appearance newAppearance)
{
    laf.setAppearance(newAppearance);
    sendLookAndFeelChange();
    applyThemeColours();
    laf.refreshFixedColours(*this);

    // The background and the title bar of every window follow the theme.
    const auto chrome = NormaLookAndFeel::colour(laf.theme().surface_chrome);
    const bool dark = laf.isDark();
    window_chrome::setTitleBarDark(*this, dark);

    if (auto* window = dynamic_cast<juce::DocumentWindow*>(getTopLevelComponent()))
        window->setBackgroundColour(chrome);

    for (auto* window : topLevelToolWindows()) {
        if (window != nullptr) {
            window->setBackgroundColour(chrome);
            applyKantusWindowChrome(*window, laf);
            window->sendLookAndFeelChange();
            laf.refreshFixedColours(*window);
            window->repaint();
        }
    }

    pluginEditorWindows.refreshAppearance();

    repaint();
}

void MainComponent::setAppearanceChoice(AppearanceChoice choice, bool persist)
{
    appearanceChoice = choice;

    if (persist)
        appearance_settings::saveUserChoice(choice);

    updateDarkModeListener();
    applyAppearance(appearance_settings::resolve(choice, appearance_settings::isSystemDark()));
}

void MainComponent::updateDarkModeListener()
{
    auto& desktop = juce::Desktop::getInstance();
    desktop.removeDarkModeSettingListener(this);

    if (appearanceChoice == AppearanceChoice::system)
        desktop.addDarkModeSettingListener(this);
}

void MainComponent::darkModeSettingChanged()
{
    if (appearanceChoice == AppearanceChoice::system)
        applyAppearance(appearance_settings::resolve(appearanceChoice, appearance_settings::isSystemDark()));
}

void MainComponent::setLoopbackServer(LoopbackServer* server)
{
    loopbackServer = server;
    updateAurisState();
}

void MainComponent::setupAskLine()
{
    askLine = std::make_unique<AskLineComponent>(session, commandRegistry, laf);
    addAndMakeVisible(*askLine);
    addChildComponent(askLine->getList());

    askLine->onAsk = [this](const juce::String& words) { sendToAuris(words, {}); };
    askLine->onEscape = [this] { closeAurisAnswer(); };
    askLine->onListPlaced = [this] { placeNoticeBanner(); };
    askLine->getList().understand = [this](const juce::String& words) {
        auto* track = getSelectedTrack();
        auto facts = SongFacts::of(session, track != nullptr ? track->itemID.toString() : juce::String());
        if (arrangeView != nullptr)
        {
            facts.selectedRegions.emplace();
            for (const auto* clip : arrangeView->getSelectedClipsSnapshot())
                facts.selectedRegions->push_back({ clip->itemID.toString(), clip->getStartBeat().inBeats() });
            facts.takesSelected = arrangeView->hasSelectedTakeFolder();
        }
        return PlainRequest::understand(words, facts);
    };
    askLine->getList().onRequest = [this](const PlainRequest& request) { doPlainRequest(request); };
    askLine->getList().examples = [this] {
        std::vector<CommandSearchList::Example> examples;
        if (session.isRecording() || (aurisCard != nullptr && aurisCard->isVisible()))
            return examples;

        auto* track = getSelectedTrack();
        const auto facts = SongFacts::of(session, track != nullptr ? track->itemID.toString() : juce::String());
        if (const auto& auris = askLine->getAurisState(); auris.connected && ! auris.switchedOff && auris.mayChange)
            examples.push_back({ facts.tracks.empty() ? "Write a verse and a chorus in E minor" : "What does this song need?", true });

        const int howMany = 5 - static_cast<int>(examples.size());
        for (const auto& words : PlainRequest::examplesFor(facts, howMany, examplesTurn++)) {
            const auto request = PlainRequest::understand(words, facts);
            examples.push_back({ words, request.has_value() && request->usesMagenta });
        }
        return examples;
    };
    askLine->onStop = [this] {
        if (composerView != nullptr)
            composerView->stopTurn();
    };
    askLine->onAnswer = [this] {
        if (! isComposerPaneOpen())
            toggleComposerPane();
    };
    askLine->onSettings = [this](juce::Component& source) { showAurisMenu(source); };
    setUpSpokenRequest();
    setUpMagentaParts();
    setUpNextSteps();
    askLine->onKeyboardFree = [this] {
        if (arrangeView != nullptr && arrangeView->isShowing())
            arrangeView->grabKeyboardFocus();
    };
    askLine->getList().onCommandRun = [this](const juce::String& id) {
        // A setting that only shows as a tick in a menu says what it is now.
        if (const auto* spec = commandRegistry.find(id); spec != nullptr && spec->isChecked && spec->category != "View")
            showNotice(commandRegistry.displayLabel(id) + (commandRegistry.isChecked(id) ? " is on." : " is off."));
    };
    askLine->getList().onTrackChosen = [this](int trackIndex) {
        selectTrack(trackIndex);
        if (arrangeView != nullptr)
            arrangeView->setSelectedTrackIndex(trackIndex);
    };
    askLine->getList().onPluginChosen = [this](const juce::String& xmlTypeName) {
        if (auto* track = getSelectedTrack())
            session.getPluginHostManager().insertBuiltInOnTrack(*track, xmlTypeName);
        else
            showNotice("Select a track first. The plugin goes on it.");
    };

    aurisCard = std::make_unique<AurisCard>(laf);
    addChildComponent(*aurisCard);
    aurisCard->onWholeConversation = [this] {
        if (! isComposerPaneOpen())
            toggleComposerPane();
    };
    aurisCard->onAskAgain = [this] {
        if (composerView != nullptr)
            composerView->retryLastPrompt();
    };

    if (composerView != nullptr) {
        composerView->setMode(auris_settings::mayChange(ui_settings::file()) ? ComposerComponent::Mode::readWrite
                                                                             : ComposerComponent::Mode::readOnly,
                              agentBridge != nullptr);
        composerView->onSettingsRequested = [this](juce::Component& source) { showAurisMenu(source); };
        composerView->onTurnChanged = [this] {
            if (! composerView->isTurnRunning())
                aurisActivity.clear();

            if (aurisWork != nullptr)
                aurisWork->turnChanged(composerView->isTurnRunning());

            updateAurisState();
        };
        composerView->onTurnFinished = [this](const ComposerComponent::TurnResult& result) {
            aurisWork->answered(result.question, auris_words::plainText(result.reply), result.failed);
        };
    }

    setUpAurisWork();

    if (arrangeView != nullptr) {
        arrangeView->onStart = [this](StartAction action, juce::Component& source) { startSong(action, source); };
        auto& start = arrangeView->getStartScreen();
        start.setKeyFor(StartAction::hum, commandRegistry.shortcutText("kantus.record.sketch"));
        start.setKeyFor(StartAction::describe, commandRegistry.shortcutText("kantus.auris.ask"));
        start.setKeyFor(StartAction::open, commandRegistry.shortcutText("kantus.file.openProject"));
    }

    updateAurisState();
}

void MainComponent::updateAurisState()
{
    if (askLine == nullptr || composerView == nullptr)
        return;

    AurisState state;
    state.connected = agentBridge != nullptr && agentBridge->isConnected();
    state.switchedOff = composerView->getMode() == ComposerComponent::Mode::stopped;
    state.mayChange = composerView->getMode() == ComposerComponent::Mode::readWrite;
    state.working = composerView->isTurnRunning();
    state.asking = composerView->isQuestionOpen();
    state.workingSeconds = agentBridge != nullptr ? agentBridge->getActiveTurnElapsedSeconds() : 0.0;
    state.activity = aurisActivity;
    askLine->setAurisState(state);

    const bool here = state.connected && ! state.switchedOff;

    if (arrangeView != nullptr)
        arrangeView->getStartScreen().setAurisHere(here);
}

void MainComponent::sendToAuris(const juce::String& words, const juce::StringArray& payloads)
{
    if (composerView == nullptr || aurisCard == nullptr)
        return;

    aurisActivity.clear();

    if (! composerView->sendPromptFromApp(words, payloads))
        showNotice(composerView->isTurnRunning() ? "Auris is still working on the last request."
                                                 : "Auris isn't connected.");
}

void MainComponent::doPlainRequest(const PlainRequest& request)
{
    if (aurisWork != nullptr && aurisWork->isHearingBefore()) {
        aurisWork->leaveBefore();
        aurisWork->tick();
    }

    juce::StringArray tracksBefore;
    for (auto* track : te::getAudioTracks(session.getEdit()))
        tracksBefore.add(track->itemID.toString());

    const auto problem = request.run(session, [this](const juce::String& id, const juce::var& args) {
        const auto trackId = args["trackId"].toString();
        // A window that works on a track opens for the one the words are about.
        const auto tracks = te::getAudioTracks(session.getEdit());
        for (int i = 0; i < tracks.size(); ++i)
            if (trackId.isNotEmpty() && tracks[i]->itemID.toString() == trackId) {
                selectTrack(i);
                if (arrangeView != nullptr)
                    arrangeView->setSelectedTrackIndex(i);
            }

        if (const auto* several = args["trackIds"].getArray(); several != nullptr && id == "kantus.komites.playParts") {
            juce::Array<te::EditItemID> regions;
            for (auto* track : tracks)
                if (several->contains(track->itemID.toString()))
                    regions.addArray(PlayPartsWindow::regionsOf(*track));
            openPlayPartsWindow(regions);
            return ! regions.isEmpty();
        }

        if (const auto name = args["name"].toString(); id == "kantus.file.saveAs" && name.isNotEmpty()) {
            saveProjectAsInteractive(name);
            return true;
        }

        const bool done = commandRegistry.invoke(id);
        // "on a tuba": the window has that written in it.
        if (const auto as = args["as"].toString(); done && as.isNotEmpty() && recordingDialog != nullptr)
            recordingDialog->getGeneratedPanel().setPrompt(as);
        return done;
    });

    if (request.undoName.isEmpty()) {
        syncFromSession();

        if (problem.isNotEmpty())
            showNotice(problem);
        else if (request.done.isNotEmpty())
            showNotice(request.done);

        return;
    }

    refreshAfterCommand();

    if (problem.isNotEmpty()) {
        showNotice(problem);
        return;
    }

    // What was added is what the next words are about.
    juce::Array<te::AudioTrack*> added;
    for (auto* track : te::getAudioTracks(session.getEdit()))
        if (! tracksBefore.contains(track->itemID.toString()))
            added.add(track);

    if (! added.isEmpty()) {
        const int index = te::getAudioTracks(session.getEdit()).indexOf(added.getFirst());
        selectTrack(index);

        if (arrangeView != nullptr) {
            arrangeView->showTrack(index);
        }
    }

    if (request.usesMagenta && ! added.isEmpty()) {
        juce::StringArray names;
        bool live = false;

        for (auto* track : added) {
            names.add(track->getName());
            live = live || session.getProjectController().isTrackMonitoring(*track);

            // The notice about its writing is there already.
            if (auto* writer = session.getPartWriter(); writer != nullptr && writer->getStatus(track->itemID.toString()).has_value())
                return;
        }

        if (! live) {
            showNotice(names.joinIntoString(", ", 0, names.size() - 1) + (names.size() > 1 ? " and " : "") + names[names.size() - 1]
                           + (names.size() > 1 ? " are in the song. " : " is in the song. ")
                           + "Magenta is not running, so nothing is written yet.");
            return;
        }

        showNotice(names.joinIntoString(", ", 0, names.size() - 1) + (names.size() > 1 ? " and " : "") + names[names.size() - 1]
                       + (names.size() > 1 ? " will play. Press Play to hear them." : " will play. Press Play to hear it."),
                   "Play", [this] { commandRegistry.invoke("kantus.transport.togglePlay"); });
        return;
    }

    showNotice(request.done, "Undo", [this, name = request.undoName] {
        // Later changes are not this button's to undo.
        if (session.getProjectController().getUndoDescription() == name)
            commandRegistry.invoke("kantus.edit.undo");
        else
            showNotice("The song has changed since then. Undo goes back one step at a time.");
    });
}

bool MainComponent::closeAurisAnswer()
{
    if (aurisWork != nullptr && aurisWork->isHearingBefore()) {
        aurisWork->leaveBefore(true);
        aurisWork->tick();
        return true;
    }

    if (aurisCard == nullptr || ! aurisCard->isVisible() || aurisCard->getAnswer().kind == AurisCard::Kind::question)
        return false;

    auto& good = aurisCard->getButton(AurisCard::Action::soundsGood);
    auto& close = aurisCard->getButton(AurisCard::Action::close);

    if (const auto& press = good.isVisible() ? good.onClick : close.onClick)
        press();

    return true;
}

void MainComponent::setUpAurisWork()
{
    AurisWork::Window window;
    window.refresh = [this] { refreshAfterCommand(); };
    window.isConversationOpen = [this] { return isComposerPaneOpen(); };
    window.placeCard = [this] { placeAurisCard(); };
    window.showVeil = [this](bool show) { showHearBeforeVeil(show); };
    window.notice = [this](const juce::String& words) { showNotice(words); };
    window.selectTrack = [this](const juce::String& trackId) {
        const auto tracks = te::getAudioTracks(session.getEdit());

        for (int i = 0; i < tracks.size(); ++i) {
            if (tracks[i] == nullptr || tracks[i]->itemID.toString() != trackId)
                continue;

            selectTrack(i);

            if (arrangeView != nullptr) {
                arrangeView->showTrack(i);
            }
        }
    };
    aurisWork = std::make_unique<AurisWork>(session, *aurisCard, arrangeView.get(), std::move(window));

    hearBeforeVeil = std::make_unique<HearBeforeVeil>(laf);
    addChildComponent(*hearBeforeVeil);
    hearBeforeVeil->onLeave = [this] {
        aurisWork->leaveBefore(true);
        aurisWork->tick();
    };

    // Play and Stop work on the song as it was. Everything else is meant for the song as it is.
    commandRegistry.onBeforeCommand = [this](const juce::String& id) {
        if (aurisWork == nullptr || ! aurisWork->isHearingBefore() || id == "kantus.transport.togglePlay"
            || id == "kantus.transport.stop")
            return;

        aurisWork->leaveBefore();
        aurisWork->tick();
    };

    if (composerView == nullptr)
        return;

    composerView->onRequestSent = [this](const juce::String& words) { aurisWork->requestSent(words); };
    composerView->onCollectContext = [this] { return aurisContext(); };
    composerView->onHearBeforeRequested = [this] { aurisWork->hearBefore(); };
    composerView->onUndoAllRequested = [this] { aurisWork->takeBack(); };
    composerView->onCycleChangedRequested = [this] { aurisWork->cycleChangedBars(); };
}

void MainComponent::showAurisDemo(const juce::String& mode)
{
    if (askLine != nullptr) {
        AurisState state;
        state.connected = true;
        askLine->setAurisState(state);
    }

    auto& demo = session.getEdit();

    if (mode == "ask-deletion") {
        const auto dir = makeScreenshotTempDir("auris");
        const auto wav = dir.getChildFile("Vocal " + dir.getParentDirectory().getFileName() + ".wav");
        auto* track = getTrackAt(0);

        if (track != nullptr && writeScreenshotSineWav(wav, 196.0f, 8.0))
            if (auto* clip = session.getProjectController().importAudioFile(*track, wav, 0.0)) {
                clip->setName("Vocal Take 3");

                if (auto* audio = dynamic_cast<te::AudioClipBase*>(clip); audio != nullptr && arrangeView != nullptr)
                    arrangeView->prewarmClipThumbnailSync(audio->getAudioFile().getFile());
            }
    }

    const auto run = [this](const juce::String& op, std::initializer_list<juce::NamedValueSet::NamedValue> args) {
        auto object = std::make_unique<juce::DynamicObject>();

        for (const auto& arg : args)
            object->setProperty(arg.name, arg.value);

        aurisWork->run(op, juce::var(object.release()));
    };
    const juce::String words("Give the verse a softer second half and bring the piano down a little");
    aurisWork->requestSent(words);
    te::Clip* recording = nullptr;
    bool wroteNotes = false;

    for (auto* track : te::getAudioTracks(demo)) {
        if (track == nullptr)
            continue;

        const auto trackId = track->itemID.toString();

        for (auto* clip : track->getClips())
            if (recording == nullptr && dynamic_cast<te::WaveAudioClip*>(clip) != nullptr)
                recording = clip;

        if (! ProjectController::isMidiTrack(*track) || std::exchange(wroteNotes, true))
            continue;

        for (auto* clip : track->getClips()) {
            if (auto* midi = dynamic_cast<te::MidiClip*>(clip)) {
                run("midi.transpose", { { "clipId", midi->itemID.toString() }, { "semitones", -12 } });
                run("clip.createMidi", { { "trackId", trackId }, { "name", "Soft ending" },
                                         { "startBeat", midi->getEditBeatRange().getEnd().inBeats() + 4.0 },
                                         { "lengthBeats", 8.0 } });
                break;
            }
        }

        run("mixer.set", { { "trackId", trackId }, { "volumeDb", -8.0 } });
    }

    if (mode == "ask-deletion" && recording != nullptr)
        run("clip.delete", { { "clipId", recording->itemID.toString() } });

    aurisWork->answered(words, "The second half plays an octave lower, and there is a short ending after it.", false);
    refreshAfterCommand();

    if (mode == "ask-before")
        aurisWork->hearBefore();
}

juce::StringArray MainComponent::aurisContext()
{
    auto context = aurisWork->takeNotes();
    auto& currentEdit = session.getEdit();
    auto& controller = session.getProjectController();

    if (arrangeView != nullptr) {
        if (! arrangeView->getSelectedClipsSnapshot().isEmpty() && composerView->onResolveContext)
            context.add(composerView->onResolveContext("selected_regions").payload);

        if (arrangeView->hasSelectedTakeFolder())
            if (auto* track = te::findAudioTrackForID(currentEdit, arrangeView->getSelectedTakeFolderTrackId()))
                if (const auto folder = controller.getTakeFolder(*track, arrangeView->getSelectedTakeFolderId()))
                    context.add("Selected part: " + track->getName() + ", "
                                + barsFor(currentEdit, folder->startBeat, folder->endBeat).toLowerCase()
                                + " (takes: " + juce::String(static_cast<int>(folder->takes.size())) + ", track id "
                                + track->itemID.toString() + ", take folder id " + folder->id + ")");

        if (const int sectionId = arrangeView->getSelectedSectionId(); sectionId != 0)
            for (const auto& section : ArrangementController::getSections(currentEdit))
                if (section.markerId == sectionId)
                    context.add("Selected section: " + section.name + ", "
                                + barsFor(currentEdit, section.startBeat, section.endBeat).toLowerCase()
                                + " (marker id " + juce::String(sectionId) + ")");
    }

    if (auto* track = getSelectedTrack())
        context.add("Selected track: " + track->getName() + " (track id " + track->itemID.toString() + ")");

    if (currentEdit.getTransport().looping.get() && composerView->onResolveContext)
        context.add(composerView->onResolveContext("cycle_range").payload);

    const double playhead = currentEdit.tempoSequence.toBeats(currentEdit.getTransport().getPosition()).inBeats();
    context.add("Playhead: " + barsFor(currentEdit, playhead, playhead + 0.01).toLowerCase());
    return context;
}

void MainComponent::showHearBeforeVeil(bool show)
{
    if (hearBeforeVeil == nullptr)
        return;

    hearBeforeVeil->setVisible(show);

    // The veil covers this window. The others show the song too, and could change it.
    for (auto* window : topLevelToolWindows())
        if (window != nullptr)
            window->setEnabled(! show);

    if (show) {
        placeHearBeforeVeil();

        if (hearBeforeVeil->isShowing())
            hearBeforeVeil->grabKeyboardFocus();
    } else if (arrangeView != nullptr && arrangeView->isShowing()) {
        arrangeView->grabKeyboardFocus();
    }

    syncFromSession();
}

void MainComponent::placeHearBeforeVeil()
{
    if (hearBeforeVeil == nullptr || ! hearBeforeVeil->isVisible())
        return;

    hearBeforeVeil->setBounds(getLocalBounds());
    hearBeforeVeil->setBand(askLine != nullptr && askLine->isVisible()
                                ? askLine->getBounds()
                                : getLocalBounds().removeFromBottom(px(norma::core::space::s48)));
    hearBeforeVeil->toFront(false);
}

void MainComponent::placeAurisCard()
{
    if (aurisCard == nullptr || askLine == nullptr || ! aurisCard->isVisible())
        return;

    const auto pill = getLocalArea(askLine.get(), askLine->getPillBounds());
    const int margin = px(norma::core::space::s12);
    const int width = juce::jmin(px(norma::core::space::s48 * 14.0f), getWidth() - 2 * margin);
    const int bottom = askLine->getY() - margin;
    const int height = aurisCard->preferredHeight(width, bottom - controlBarBounds.getBottom() - margin);
    const int x = juce::jlimit(margin, juce::jmax(margin, getWidth() - margin - width), pill.getX());
    aurisCard->setBounds(x, bottom - height, width, height);
    aurisCard->toFront(false);
}

void MainComponent::setAurisMayChange(bool shouldAllow)
{
    auris_settings::setMayChange(ui_settings::file(), shouldAllow);

    if (composerView != nullptr)
        composerView->setMode(shouldAllow ? ComposerComponent::Mode::readWrite : ComposerComponent::Mode::readOnly, true);
}

void MainComponent::disconnectAuris()
{
    if (composerView != nullptr)
        composerView->setMode(ComposerComponent::Mode::stopped, true);

    if (agentBridge != nullptr)
        agentBridge->disconnect();

    updateAurisState();
}

void MainComponent::connectAuris()
{
    if (composerView != nullptr)
        composerView->setMode(auris_settings::mayChange(ui_settings::file()) ? ComposerComponent::Mode::readWrite
                                                                             : ComposerComponent::Mode::readOnly, true);

    if (agentBridge != nullptr)
        agentBridge->connect(AgentBridgeConfig::load());

    updateAurisState();
}

juce::String MainComponent::describeLocalProgram() const
{
    if (loopbackServer == nullptr
        || (! loopbackServer->hasWriteGrant() && loopbackServer->getConnectedClientCount() == 0
            && loopbackServer->getLastClientName().isEmpty()))
        return {};

    const auto name = loopbackServer->getLastClientName();
    return (name.isNotEmpty() ? name : juce::String("Another program on this PC"))
           + (loopbackServer->hasWriteGrant() ? " may change the song" : " only looks at the song");
}

//==============================================================================
void MainComponent::startSong(StartAction action, juce::Component& source)
{
    switch (action) {
        case StartAction::hum: commandRegistry.invoke("kantus.record.sketch"); break;
        case StartAction::describe: askAuris(); break;
        case StartAction::record: startWithRecording(); break;
        case StartAction::jam: startWithJam(); break;
        case StartAction::open: showOpenOrImportMenu(source); break;
    }
}

void MainComponent::startWithRecording()
{
    if (! commandRegistry.invoke("kantus.track.newAudio"))
        return;

    if (auto* track = getSelectedTrack()) {
        session.getProjectController().setTrackArmed(*track, true);
        refreshAfterCommand();
        showNotice("Ready. Press " + commandRegistry.shortcutText("kantus.transport.toggleRecord") + " to record.");
    }
}

void MainComponent::startWithJam()
{
    auto* service = session.getKomitesService();

    if (service == nullptr) {
        showNotice("Magenta isn't set up yet.");
        return;
    }

    // The players hear a track that is armed, so the jam starts with one of yours.
    if (te::getAudioTracks(session.getEdit()).isEmpty() && commandRegistry.invoke("kantus.track.newAudio"))
        if (auto* track = getSelectedTrack()) {
            track->setName("You");
            session.getProjectController().setTrackArmed(*track, true);
            refreshAfterCommand();
        }

    if (! service->isJam())
        commandRegistry.invoke("kantus.komites.jam");

    if (auto* controller = session.getKomitesController();
        controller != nullptr && controller->getPlayerTracks().isEmpty())
        commandRegistry.invoke("kantus.komites.newPlayer");
}

void MainComponent::showOpenOrImportMenu(juce::Component& source)
{
    if (headlessDialogMode) {
        noteDialogRequest("start.openOrImport");
        return;
    }

    juce::PopupMenu menu;
    menu.addItem(1, "Open a Song...");
    menu.addItem(2, "Import Audio or MIDI...");

    constexpr int firstRecent = 100;
    const auto recents = recent_projects::load(ui_settings::file());

    if (! recents.isEmpty()) {
        menu.addSectionHeader("Recent songs");

        for (int i = 0; i < recents.size(); ++i)
            menu.addItem(firstRecent + i, recents[i].getFileNameWithoutExtension(), recents[i].existsAsFile());
    }

    juce::Component::SafePointer<MainComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&source),
                       [safeThis, recents](int result) {
                           if (safeThis == nullptr || result == 0)
                               return;

                           if (result >= firstRecent)
                               safeThis->openRecentProject(recents[result - firstRecent]);
                           else
                               safeThis->commandRegistry.invoke(result == 1 ? "kantus.file.openProject"
                                                                            : "kantus.file.import");
                       });
}

void MainComponent::updateKomitesPill()
{
    auto* service = session.getKomitesService();

    if (service == nullptr)
        return;

    const auto status = service->getStatus();
    const auto now = juce::Time::currentTimeMillis();

    if (lastKomitesLateSampleMs == 0 || now - lastKomitesLateSampleMs >= 10000
        || status.lateFrames < lastKomitesLateFrames) {
        lastKomitesLateFrames = status.lateFrames;
        lastKomitesLateSampleMs = now;
    }

    recentKomitesLateFrames = status.lateFrames > lastKomitesLateFrames
                                  ? status.lateFrames - lastKomitesLateFrames
                                  : 0;

    const auto pill = komites::ui::pillFor(status, recentKomitesLateFrames);
    const int tone = static_cast<int>(pill.badge.tone);

    if (pill.badge.full() == lastKomitesPillText && tone == lastKomitesPillTone)
        return;

    lastKomitesPillText = pill.badge.full();
    lastKomitesPillTone = tone;
    komitesPillBtn.setButtonText(lastKomitesPillText);
    const auto baseTooltip = pill.badge.tooltip.isNotEmpty() ? pill.badge.tooltip : lastKomitesPillText;
    komitesPillBtn.setTooltip(baseTooltip);

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    juce::Colour textColour = NormaLookAndFeel::colour(t.text_secondary);

    switch (pill.badge.tone) {
        case komites::ui::Tone::live: textColour = NormaLookAndFeel::colour(d.ai_text); break;
        case komites::ui::Tone::waiting: textColour = NormaLookAndFeel::colour(t.status_working); break;
        case komites::ui::Tone::warning: textColour = NormaLookAndFeel::colour(t.status_blocked); break;
        case komites::ui::Tone::failed: textColour = NormaLookAndFeel::colour(t.status_failed); break;
        case komites::ui::Tone::recording: textColour = NormaLookAndFeel::colour(d.record); break;
        case komites::ui::Tone::neutral: break;
    }

    const auto raised = NormaLookAndFeel::colour(t.surface_raised);
    komitesPillBtn.setColour(juce::TextButton::buttonColourId,
                             pill.badge.tone == komites::ui::Tone::neutral
                                 ? raised
                                 : raised.interpolatedWith(textColour, 0.14f));
    komitesPillBtn.setColour(juce::TextButton::textColourOffId, textColour);
}

void MainComponent::showKomitesPillMenu()
{
    auto* service = session.getKomitesService();

    if (service == nullptr)
        return;

    const auto pill = komites::ui::pillFor(service->getStatus(), recentKomitesLateFrames);
    auto* selected = getSelectedTrack();
    const bool playerSelected = selected != nullptr && komites::KomitesController::isPlayerTrack(*selected);
    const auto selectedTrackId = playerSelected ? selected->itemID.toString() : juce::String();
    const bool selectedLive = playerSelected
                              && service->getLiveState(selectedTrackId)
                                     == komites::KomitesEngineService::PlayerLiveState::live;

    juce::PopupMenu menu;
    menu.addSectionHeader(pill.badge.full());
    menu.addItem(1, "Stop Magenta");
    menu.addItem(2, "Selected player starts over", selectedLive);
    if (playerSelected)
        menu.addItem(4, "Try another version of " + selected->getName());
    menu.addSeparator();
    menu.addItem(5, session.isPlaying() ? "Jam (stop the song first)" : "Jam", ! session.isPlaying(), service->isJam());
    menu.addItem(3, "Magenta Settings...");

    juce::Component::SafePointer<MainComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&komitesPillBtn),
                       [safeThis, selectedTrackId](int result) {
                           if (safeThis == nullptr || result == 0)
                               return;

                           auto* komitesService = safeThis->session.getKomitesService();

                           if (komitesService == nullptr)
                               return;

                           if (result == 1)
                               komitesService->stopEngine();
                           else if (result == 5)
                               safeThis->toggleJam();
                           else if (result == 2 && selectedTrackId.isNotEmpty())
                               komitesService->freshStart(selectedTrackId);
                           else if (result == 4 && selectedTrackId.isNotEmpty()) {
                               if (auto* track = dynamic_cast<te::AudioTrack*>(
                                       te::findTrackForID(safeThis->session.getEdit(),
                                                          te::EditItemID::fromString(selectedTrackId))))
                                   safeThis->varyPlayer(*track);
                           } else if (result == 3)
                               safeThis->openKomitesSettings();

                           safeThis->updateKomitesPill();
                       });
}

void MainComponent::openSoundWindow(te::AudioTrack& track)
{
    auto* controller = session.getKomitesController();
    const auto state = controller != nullptr ? controller->getState(track) : std::nullopt;
    if (! state.has_value())
        return;

    if (headlessDialogMode) {
        noteDialogRequest("sound");
        return;
    }

    soundWindow.reset();
    juce::Component::SafePointer<MainComponent> safeThis(this);
    const auto trackId = track.itemID;
    auto* content = new SoundWindow(session, laf, track.getName(), state->presetId);
    content->setLookAndFeel(&laf);
    content->onUse = [safeThis, trackId](const juce::String& soundId) {
        if (safeThis != nullptr)
            safeThis->giveSound(trackId, soundId);
    };
    content->onAskForSound = [safeThis, trackId] {
        if (safeThis != nullptr)
            if (auto* at = te::findAudioTrackForID(safeThis->session.getEdit(), trackId))
                if (const auto now = safeThis->session.getKomitesController()->getState(*at))
                    return now->toSound(at->getName());
        return komites::KomitesPreset {};
    };
    soundWindow = openToolWindow("Sound of " + track.getName(), content, [this] { soundWindow.reset(); }, true);
}

/** The track takes the sound's name too, when it still had the name of the one before. */
void MainComponent::giveSound(te::EditItemID trackId, const juce::String& soundId)
{
    auto& edit = session.getEdit();
    auto* controller = session.getKomitesController();
    auto* track = te::findAudioTrackForID(edit, trackId);
    const auto* sound = komites::KomitesPresets::find(soundId);
    auto state = track != nullptr && controller != nullptr ? controller->getState(*track) : std::nullopt;
    if (! state.has_value() || sound == nullptr)
        return;

    const bool hadItsName = komites::KomitesController::isNamedAfterItsSound(*track, *state);
    state->useSound(*sound);

    undo::beginTransaction(edit, "Change Sound");
    {
        undo::BatchScope batch;
        controller->setState(*track, *state, komites::KomitesController::Undo::newStep, "Change Sound");
        if (hadItsName)
            session.getProjectController().renameTrack(*track, sound->label);
    }
    edit.getUndoManager().setCurrentTransactionName("Change Sound");
    undo::sealOpenTransaction(edit);
    refreshAfterCommand();
}

bool MainComponent::varyPlayer(te::AudioTrack& track)
{
    auto* controller = session.getKomitesController();
    auto* service = session.getKomitesService();

    if (controller == nullptr || service == nullptr
        || ! komites::KomitesController::isPlayerTrack(track))
        return false;

    auto state = controller->getState(track);

    if (! state.has_value())
        return false;

    // While it plays its takes, another version is another take, beside the one at the playhead.
    if (! session.getProjectController().isTrackMonitoring(track) && ! service->isJam()) {
        auto place = komites::PartWriter::currentPlace(session.getEdit());
        const double beat = session.getEdit().tempoSequence.toBeats(session.getEdit().getTransport().getPosition()).inBeats();

        for (const auto& folder : session.getProjectController().getTakeFolders(track))
            if (beat >= folder.startBeat - 0.01 && beat < folder.endBeat)
                place = komites::PartWriter::placeBetween(session.getEdit(), folder.startBeat, folder.endBeat);

        if (place.has_value()) {
            writePart(track, *place);
            return true;
        }
    }

    const auto rolled = komites::ui::rollNudge(komitesVaryRandom);

    for (std::size_t i = 0; i < rolled.size(); ++i)
        state->nudge[i] = rolled[i];

    controller->setState(track, *state, komites::KomitesController::Undo::newStep, "Try Another Version");
    service->freshStart(track.itemID.toString());
    updateKomitesPill();
    return true;
}

bool MainComponent::handleKomitesKnobEvent(const AudioSession::MidiLearnEvent& event)
{
    if (event.isNote)
        return handleKomitesPadEvent(event);

    const auto knob = komites::ui::knobForController(event.number);

    if (!knob.has_value())
        return false;

    auto* track = getSelectedTrack();
    auto* controller = session.getKomitesController();

    if (track == nullptr || controller == nullptr || !komites::KomitesController::isPlayerTrack(*track))
        return false;

    const auto now = juce::Time::currentTimeMillis();
    const bool newGesture = lastKnobTrackId != track->itemID.toString() || now - lastKnobEventMs > 600;
    lastKnobTrackId = track->itemID.toString();
    lastKnobEventMs = now;

    auto state = controller->getState(*track);

    if (!state.has_value())
        return false;

    if (komites::ui::applyKnob(*state, *knob, event.value)) {
        controller->setState(*track, *state,
                             newGesture ? komites::KomitesController::Undo::gestureStart
                                        : komites::KomitesController::Undo::gestureContinue);
    } else {
        const auto normalized = static_cast<float>(juce::jlimit(0, 127, event.value)) / 127.0f;

        if (newGesture)
            session.getEdit().getUndoManager().beginNewTransaction("Magenta Knob");

        switch (*knob) {
            case komites::ui::Knob::blend:
                break;

            case komites::ui::Knob::volume:
                session.getProjectController().setTrackVolumeNormalized(*track, normalized);
                break;

            case komites::ui::Knob::send:
                if (auto* send = track->pluginList.findFirstPluginOfType<te::AuxSendPlugin>())
                    session.getProjectController().setAuxSendGainDb(
                        *send, juce::jmap(normalized, 0.0f, 1.0f, -100.0f, 6.0f));
                break;
        }
    }

    if (arrangeView != nullptr)
        arrangeView->refreshFromEdit();

    return true;
}

bool MainComponent::handleKomitesPadEvent(const AudioSession::MidiLearnEvent& event)
{
    // The Launchkey Mini MK3's Drum-mode pads, bottom row left to right, on MIDI channel 10.
    const int note = event.number;
    const bool isPad = note == 36 || note == 37 || note == 38 || note == 39 || note == 44
                       || note == 45 || note == 46 || note == 47;

    if (event.channel != 10 || ! isPad)
        return false;

    if (note == 39 && event.value != 0) {
        const auto* rehearsal = session.getRehearsalController();
        const auto* service = session.getKomitesService();
        if ((rehearsal != nullptr && rehearsal->isActive())
            || (service != nullptr && service->isJam() && dockedJamView != nullptr)
            || ! playedPassIds.isEmpty()) {
            keepNow();
            return true;
        }
    }

    auto* controller = session.getKomitesController();

    if (controller == nullptr)
        return false;

    auto* player = getSelectedTrack();

    if (player == nullptr || !komites::KomitesController::isPlayerTrack(*player)) {
        auto* service = session.getKomitesService();
        player = service != nullptr && service->isJam() ? resolveJamPlayer() : nullptr;
    }

    if (player == nullptr || !komites::KomitesController::isPlayerTrack(*player))
        return false;

    // Both halves of a pad press are consumed, so MIDI Learn never sees half of one.
    if (event.value == 0)
        return true;

    auto& project = session.getProjectController();
    auto refresh = [this] {
        if (arrangeView != nullptr)
            arrangeView->refreshFromEdit();

        syncFromSession();
        repaint();
    };

    switch (note) {
        case 36:
            project.clickTrackMonitoring(*player, !project.isTrackMonitoring(*player));
            refresh();
            return true;

        case 37:
            project.clickTrackArmed(*player, !project.isTrackArmed(*player));
            refresh();
            return true;

        case 38:
            if (auto state = controller->getState(*player)) {
                state->tacet = !state->tacet;
                controller->setState(*player, *state, komites::KomitesController::Undo::newStep);
                refresh();
                return true;
            }
            return false;

        case 39:
            keepPasses({ player->itemID.toString() });
            return true;

        case 44:
            if (session.isPlaying())
                return false;

            toggleJam();
            return true;

        case 45:
        case 46:
            {
                const auto folders = project.getTakeFolders(*player);

                if (folders.empty())
                    return false;

                const bool selected = project.selectAdjacentTake(*player, folders.back().id,
                                                                 note == 45 ? -1 : 1);

                if (selected)
                    refresh();

                return selected;
            }

        default:
            break;
    }

    return false;
}

void MainComponent::showAurisMenu(juce::Component& source)
{
    if (headlessDialogMode) {
        noteDialogRequest("auris.settings");
        return;
    }

    enum Choice { mayChange = 1, suggestNext, conversation, askAgain, clearConversation, getHex, copyDetails, connect, disconnect,
                  localMayChange, localDisconnect };

    const bool connected = agentBridge != nullptr && agentBridge->isConnected();
    const bool switchedOff = composerView != nullptr
                             && composerView->getMode() == ComposerComponent::Mode::stopped;

    juce::PopupMenu menu;
    menu.addSectionHeader("Auris");
    menu.addItem(mayChange, "Auris May Change the Song", composerView != nullptr && ! switchedOff,
                 composerView != nullptr && composerView->getMode() == ComposerComponent::Mode::readWrite);
    menu.addItem(suggestNext, "Suggest What to Do Next", nextSteps != nullptr, nextSteps != nullptr && nextSteps->isEnabled());
    menu.addSeparator();
    menu.addItem(conversation, "Conversation with Auris (Alt+C)", true, isComposerPaneOpen());
    menu.addItem(askAgain, "Ask the Last Thing Again", composerView != nullptr && connected && composerView->canAskAgain());
    menu.addItem(clearConversation, "Clear the Conversation", composerView != nullptr && composerView->hasConversation());
    menu.addSeparator();

    // Installed since the last look, talking works from here on.
    if (spokenRequest != nullptr) {
        showTalkState();

        if (! spokenRequest->isInstalled())
            menu.addItem(getHex, "Get Hex, to Talk to Auris...");
    }

    menu.addItem(copyDetails, "Copy Details for Troubleshooting", composerView != nullptr);
    menu.addItem(connect, "Connect Again");
    menu.addItem(disconnect, "Disconnect Auris", ! switchedOff);

    if (const auto local = describeLocalProgram(); local.isNotEmpty()) {
        menu.addSectionHeader(local);
        menu.addItem(localMayChange, "Let It Change the Song", true, loopbackServer->hasWriteGrant());
        menu.addItem(localDisconnect, "Disconnect It");
    }

    juce::Component::SafePointer<MainComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&source),
                       [safeThis](int result) {
                           if (safeThis == nullptr || result == 0)
                               return;

                           auto* composer = safeThis->composerView.get();
                           auto* server = safeThis->loopbackServer;

                           switch (result) {
                               case mayChange:
                                   if (composer != nullptr)
                                       safeThis->setAurisMayChange(composer->getMode() != ComposerComponent::Mode::readWrite);
                                   break;
                               case suggestNext:
                                   if (auto* next = safeThis->nextSteps.get()) {
                                       next->setEnabled(! next->isEnabled());
                                       auris_settings::setSuggestsNext(ui_settings::file(), next->isEnabled());
                                   }
                                   break;
                               case conversation: safeThis->toggleComposerPane(); break;
                               case askAgain:
                                   if (composer != nullptr)
                                       composer->retryLastPrompt();
                                   break;
                               case clearConversation:
                                   if (composer != nullptr)
                                       composer->clearConversation();
                                   break;
                               case getHex: juce::URL(HexSpeechToText::downloadPage).launchInDefaultBrowser(); break;
                               case copyDetails:
                                   if (composer != nullptr)
                                       juce::SystemClipboard::copyTextToClipboard(composer->diagnosticsText());
                                   break;
                               case connect: safeThis->connectAuris(); break;
                               case disconnect: safeThis->disconnectAuris(); break;
                               case localMayChange:
                                   if (server != nullptr && server->hasWriteGrant())
                                       server->setWriteGrant(false);
                                   else
                                       safeThis->requestAllowAgentWrite();
                                   break;
                               case localDisconnect: safeThis->revokeAgentAndStop(); break;
                               default: break;
                           }
                       });
}

void MainComponent::requestAllowAgentWrite()
{
    if (loopbackServer == nullptr)
        return;

    // Write access is granted only by the confirmation answer, never by opening the menu.
    if (headlessDialogMode) {
        noteDialogRequest("agent.allowWrite");
        return;
    }

    juce::Component::SafePointer<MainComponent> safeThis(this);
    juce::AlertWindow::showAsync(juce::MessageBoxOptions()
                                     .withIconType(juce::MessageBoxIconType::WarningIcon)
                                     .withTitle("Let the other program change the song?")
                                     .withMessage("It can then edit this song on its own until you disconnect it or close Kantus.")
                                     .withButton("Yes, allow changes", 1)
                                     .withButton("Cancel", 0),
                                 [safeThis](int result) {
                                     if (safeThis != nullptr)
                                         safeThis->handleAllowWriteAnswer(result);
                                 });
}

void MainComponent::handleAllowWriteAnswer(int result)
{
    if (result == 1 && loopbackServer != nullptr)
        loopbackServer->setWriteGrant(true);

    updateAurisState();
}

void MainComponent::revokeAgentAndStop()
{
    if (loopbackServer == nullptr)
        return;

    loopbackServer->setWriteGrant(false);
    session.stop();
    session.panicSilence();

    // Stopping the server closes every attached agent. Starting it again listens
    // read-only, so an agent has to reconnect and still cannot write.
    loopbackServer->stop();
    loopbackServer->start();
    updateAurisState();
}

void MainComponent::showSnapshotMenu()
{
    MixSnapshotController snapshots(session.getEdit());
    juce::PopupMenu menu;
    menu.addSectionHeader("Saved mixes");
    const auto active = snapshots.getActiveName();
    const auto list = snapshots.list();

    int itemId = 1;

    for (const auto& snapshot : list) {
        juce::String label = snapshot.name;

        if (snapshot.hasLufs)
            label << "  (" << juce::String(snapshot.lufs, 1) << " LUFS)";

        menu.addItem(itemId++, label, true, snapshot.name == active);
    }

    if (list.empty())
        menu.addItem(1, "No saved mixes yet", false, false);

    menu.addSeparator();
    const int saveAId = 1001;
    const int saveBId = 1002;
    const int abId = 1003;
    menu.addItem(saveAId, "Save as Mix A");
    menu.addItem(saveBId, "Save as Mix B");
    menu.addItem(abId, "Switch Mix A and B", snapshots.has("A") && snapshots.has("B"));

    juce::Component::SafePointer<MainComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&snapshotBtn),
                       [safeThis, list, active](int result) {
                           if (safeThis == nullptr || result == 0)
                               return;

                           if (result == 1001 || result == 1002)
                               safeThis->saveMix(result == 1001 ? "A" : "B");
                           else if (result == 1003)
                               safeThis->switchMixes();
                           else if (result > 0 && result <= static_cast<int>(list.size()))
                               MixSnapshotController(safeThis->session.getEdit()).recall(list[static_cast<std::size_t>(result - 1)].name);

                           safeThis->updateSnapshotPill();
                           safeThis->refreshAfterCommand();
                       });
}

void MainComponent::updateSnapshotPill()
{
    MixSnapshotController snapshots(session.getEdit());
    const auto active = snapshots.has(snapshots.getActiveName()) ? snapshots.getActiveName() : juce::String();
    snapshotBtn.setButtonText(active.isNotEmpty() ? ("Mix " + active) : "A/B");

    if (active.isEmpty())
        snapshotBtn.setTooltip("Save two mixes and compare them.");
    else if (isPairOfMixes())
        snapshotBtn.setTooltip("Mix " + active + " is on. Click to hear Mix " + (active == "A" ? "B" : "A") + ".");
    else
        snapshotBtn.setTooltip("Mix " + active + " is on. Click to see the saved mixes.");
}

/** Just A and B, so that a click can only mean the other one. */
bool MainComponent::isPairOfMixes()
{
    MixSnapshotController snapshots(session.getEdit());
    return snapshots.has("A") && snapshots.has("B") && snapshots.list().size() == 2;
}

void MainComponent::saveMix(const juce::String& name)
{
    MixSnapshotController snapshots(session.getEdit());
    if (! snapshots.save(name))
        return;

    // The button that switches is there from the first saved mix on.
    if (! controlBarConfig.isEnabled("snapshots")) {
        auto config = controlBarConfig;
        config.setEnabled("snapshots", true);
        setControlBarConfig(config);
    }
    updateSnapshotPill();

    const juce::String other = name == "A" ? "B" : "A";
    if (snapshots.has(other))
        showNotice("Mix " + name + " remembers the mix as it is now.", "Hear Mix " + other,
                   [this] { commandRegistry.invoke("kantus.mix.snapshotToggleAb"); });
    else
        showNotice("Mix " + name + " remembers the mix as it is now. Change it and save it as Mix " + other + " to compare the two.");
}

void MainComponent::switchMixes()
{
    MixSnapshotController snapshots(session.getEdit());
    const auto before = snapshots.getActiveName();
    const bool changed = snapshots.has(before) && ! snapshots.isAsSaved(before);
    if (! snapshots.toggleAb("A", "B", true))
        return;

    updateSnapshotPill();
    refreshAfterCommand();

    const auto now = snapshots.getActiveName();
    showNotice("Mix " + now + " is on." + (changed ? " Undo brings back what you changed in Mix " + before + "." : juce::String()),
               juce::String("Hear Mix ") + (now == "A" ? "B" : "A"),
               [this] { commandRegistry.invoke("kantus.mix.snapshotToggleAb"); });
}

void MainComponent::setControlBarConfig(const ControlBarModel::Config& config)
{
    controlBarConfig = config;
    ControlBarModel::StateStore::write(session.getEdit().state, controlBarConfig);
    resized();
    repaint(controlBarBounds);
}

juce::Component* MainComponent::getFocusTargetForTest(const juce::String& name)
{
    if (name == "library") return &libraryBtn;
    if (name == "librarySearch") return &librarySearch;
    if (name == "libraryPreview") return &libraryPreviewBtn;
    if (name == "bottomMixerTab") return &bottomMixerTabBtn;
    if (name == "bottomPianoRollTab") return &bottomEditorTabBtn;
    if (name == "bottomJamTab") return &bottomJamTabBtn;
    if (name == "tuner") return &tunerBtn;
    if (name == "more") return &moreControlsBtn;
    return nullptr;
}

juce::Rectangle<int> MainComponent::getControlBarItemBounds(const juce::String& id) const
{
    for (const auto& slot : controlBarSlots) {
        if (slot.id == id && slot.visible)
            return slot.bounds;
    }
    return {};
}

te::AudioTrack* MainComponent::getTrackAt(int trackIndex) const
{
    const auto tracks = te::getAudioTracks(session.getEdit());

    if (trackIndex >= 0 && trackIndex < tracks.size())
        return tracks.getUnchecked(trackIndex);
    return nullptr;
}

te::AudioTrack* MainComponent::getSelectedTrack() const
{
    return getTrackAt(selectedTrackIndex);
}

void MainComponent::scanVst3Plugins()
{
    auto& host = session.getPluginHostManager();
    if (host.isScanning())
        return;

    scanVst3Btn.setButtonText("Looking for plugins...");
    juce::Component::SafePointer<MainComponent> safeThis(this);
    host.startAsyncScan([safeThis](int count, bool done) {
        if (safeThis == nullptr)
            return;
        if (done) {
            safeThis->scanVst3Btn.setButtonText("Get more sounds (" + juce::String(count) + ")");
            safeThis->rebuildLibraryRows();
            safeThis->syncFromSession();
        } else {
            safeThis->scanVst3Btn.setButtonText("Looking for plugins (" + juce::String(count) + ")...");
        }
    });
}

void MainComponent::refreshAfterCommand()
{
    const ScopedMessageTask task("refresh views");
    KANTUS_ZONE("Main refreshAfterCommand");
    struct RefreshGuard {
        bool& flag;
        bool prev = false;
        explicit RefreshGuard(bool& f) : flag(f), prev(f) { flag = true; }
        ~RefreshGuard() { flag = prev; }
    } guard(inRefreshAfterCommand);

    if (arrangeView != nullptr)
        arrangeView->refreshFromEdit();
    if (mixerView != nullptr)
        mixerView->refreshTracks();
    if (pianoRollView != nullptr)
        pianoRollView->refreshFromClip();
    // Undo, redo and agent edits change regions behind the inspector and the audio editor
    // (overnight audit U2-08, U2-09). Both skip while the user is dragging their controls.
    if (regionInspector != nullptr)
        regionInspector->refreshValues();
    if (dockedAudioView != nullptr)
        dockedAudioView->refreshFromClip();

    updatePaneButtonStates();

    syncFromSession();
    updateWindowTitle();
}

void MainComponent::setupCommands()
{
    for (auto spec : commands::makeCoreCommandCatalog())
        commandRegistry.add(std::move(spec));

    auto bind = [this](const juce::String& id,
                       std::function<void()> execute,
                       std::function<bool()> isEnabled = {},
                       std::function<bool()> isChecked = {}) {
        commandRegistry.bind(id, std::move(execute), std::move(isEnabled), std::move(isChecked));
    };

    auto selectedTrackEnabled = [this] { return getSelectedTrack() != nullptr; };
    auto unfrozenTrackSelected = [this] {
        auto* track = getSelectedTrack();
        return track != nullptr && !FreezeController::isFrozen(*track);
    };
    auto frozenTrackSelected = [this] {
        auto* track = getSelectedTrack();
        return track != nullptr && FreezeController::isFrozen(*track);
    };
    auto automationParameterActive = [this] {
        auto* track = getSelectedTrack();
        if (arrangeView == nullptr || track == nullptr)
            return false;

        AutomationController automation(session.getEdit());
        return automation.getActiveAutomationParameter(*track).parameter != nullptr;
    };
    auto bothSnapshotsExist = [this] {
        MixSnapshotController snapshots(session.getEdit());
        return snapshots.has("A") && snapshots.has("B");
    };

    // File
    bind("kantus.file.newProject", [this] { newProject(); });
    bind("kantus.file.openProject", [this] { openProjectInteractive(); });
    bind("kantus.file.save", [this] { saveProjectInteractive(); });
    bind("kantus.file.saveAs", [this] { saveProjectAsInteractive(); });
    bind("kantus.file.import", [this] { importFilesInteractive(); });
    bind("kantus.file.exportWav", [this] { exportWavInteractive(); });
    bind("kantus.file.roughMix", [this] { runRoughMix(); });
    bind("kantus.file.exportMidi", [this] {
        if (headlessDialogMode) {
            noteDialogRequest("kantus.file.exportMidi");
            return;
        }

        te::EditItemID onlyTrack;

        if (auto* track = getSelectedTrack())
            if (ProjectController::isMidiTrack(*track))
                onlyTrack = track->itemID;

        projectFileChooser = std::make_unique<juce::FileChooser>(
            "Export MIDI",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                .getChildFile("Kantus.mid"),
            "*.mid");

        juce::Component::SafePointer<MainComponent> safeThis(this);

        projectFileChooser->launchAsync(
            juce::FileBrowserComponent::saveMode
                | juce::FileBrowserComponent::canSelectFiles
                | juce::FileBrowserComponent::warnAboutOverwriting,
            [safeThis, onlyTrack](const juce::FileChooser& chooser) {
                if (safeThis == nullptr)
                    return;

                auto target = chooser.getResult();
                if (target == juce::File{})
                    return;

                if (! target.hasFileExtension("mid"))
                    target = target.withFileExtension("mid");

                ExportController exporter(safeThis->session.getEdit());
                juce::String error;
                const bool written = exporter.exportMidi(target, std::nullopt, onlyTrack, &error);

                juce::AlertWindow::showAsync(
                    juce::MessageBoxOptions()
                        .withIconType(written ? juce::MessageBoxIconType::InfoIcon
                                              : juce::MessageBoxIconType::WarningIcon)
                        .withTitle(written ? "MIDI saved" : "MIDI not saved")
                        .withMessage(written ? ("Saved " + target.getFullPathName())
                                             : (error.isNotEmpty()
                                                    ? error
                                                    : juce::String("The MIDI file could not be saved.")))
                        .withButton("OK", 1),
                    nullptr);
            });
    });
    bind("kantus.file.quit", [this] { requestApplicationQuit(); });
    bind("kantus.file.clearRecentProjects", [this] {
        recent_projects::clear(ui_settings::file());
        if (menuModel != nullptr)
            menuModel->refresh();
    });
    bind("kantus.file.toggleReopenLast",
         [this] {
             const auto file = ui_settings::file();
             startup_settings::setReopenLastProject(file, ! startup_settings::reopenLastProject(file));
             if (menuModel != nullptr)
                 menuModel->refresh();
         },
         {},
         [this] { return startup_settings::reopenLastProject(ui_settings::file()); });
    bind("kantus.record.toggleMidiFollowsSelection",
         [this] {
             const auto file = ui_settings::file();
             const bool on = ! midi_follow::isOn(file);
             midi_follow::setOn(file, on);
             auto& controller = session.getProjectController();
             if (on)
                 controller.followSelectedTrackWithKeyboard(getTrackAt(selectedTrackIndex));
             else
                 controller.followSelectedTrackWithKeyboard(nullptr);
             if (menuModel != nullptr)
                 menuModel->refresh();
         },
         {},
         [this] { return midi_follow::isOn(ui_settings::file()); });

    // Edit
    // A passing notice tells of the last change, which is about to be gone.
    const auto dropPassingNotice = [this] {
        if (noticeBanner != nullptr && noticeBanner->isVisible() && ! noticeBanner->isSticky())
            noticeBanner->dismiss();
    };
    bind("kantus.edit.undo",
         [this, dropPassingNotice] { dropPassingNotice(); aurisWork->undo(); },
         [this] { return session.getProjectController().canUndo(); });
    bind("kantus.edit.redo",
         [this, dropPassingNotice] { dropPassingNotice(); aurisWork->redo(); },
         [this] { return session.getProjectController().canRedo(); });
    commandRegistry.bindLabel("kantus.edit.undo", [this] {
        const auto name = session.getEdit().getTransport().isRecording() ? juce::String("Record")
                                                                         : session.getEdit().getUndoManager().getUndoDescription();
        return name.isEmpty() ? juce::String("Undo") : "Undo " + name;
    });
    commandRegistry.bindLabel("kantus.edit.redo", [this] {
        const auto name = session.getEdit().getUndoManager().getRedoDescription();
        return name.isEmpty() ? juce::String("Redo") : "Redo " + name;
    });

    auto requireArrange = [this] { return arrangeView != nullptr; };
    auto selectionEnabled = [this] {
        return arrangeView != nullptr && arrangeView->hasSelectedClips();
    };

    // The Edit menu acts on the editor that last had keyboard focus. With the
    // piano roll focused, Cut, Copy, Paste, Delete, Select All, Repeat and Mute
    // act on notes, and Join, Loop, Cycle to Selection, Duplicate, Split and
    // Normalize are disabled.
    auto notPianoRollEditing = [this] { return !isPianoRollEditFocused(); };
    auto arrangeSelectionEnabled = [notPianoRollEditing, selectionEnabled] {
        return notPianoRollEditing() && selectionEnabled();
    };
    auto cutCopyEnabled = [this, selectionEnabled] {
        if (isPianoRollEditFocused())
            return pianoRollView->hasNoteSelection();
        return selectionEnabled();
    };
    // Delete also acts on a selected take folder or take lane, which is not a region selection.
    auto deleteEnabled = [this, cutCopyEnabled] {
        return cutCopyEnabled()
               || (!isPianoRollEditFocused() && arrangeView != nullptr && arrangeView->hasSelectedTakeFolder());
    };

    const auto selectedRecording = [this]() -> te::WaveAudioClip* {
        auto* track = getSelectedTrack();
        return arrangeView != nullptr && track != nullptr ? arrangeView->findPrimaryWaveClipOnTrack(*track) : nullptr;
    };
    bind("kantus.edit.convertAudio", [this, selectedRecording] { openRecordingWindow(selectedRecording(), false); },
         [selectedRecording] { return selectedRecording() != nullptr; });

    // The selected MIDI region, or the one at the playhead, or the first on the track.
    const auto selectedNotes = [this]() -> te::MidiClip* {
        auto* track = getSelectedTrack();
        if (arrangeView == nullptr || track == nullptr)
            return nullptr;
        const auto selected = arrangeView->getSelectedClipsSnapshot();
        te::MidiClip *here = nullptr, *first = nullptr;
        for (auto* clip : track->getClips()) {
            auto* notes = dynamic_cast<te::MidiClip*>(clip);
            if (notes == nullptr || notes->getSequence().getNumNotes() == 0)
                continue;
            if (selected.contains(notes))
                return notes;
            if (here == nullptr && notes->getEditTimeRange().contains(session.getEdit().getTransport().getPosition()))
                here = notes;
            if (first == nullptr)
                first = notes;
        }
        return here != nullptr ? here : first;
    };
    // Regions selected on several tracks are a band.
    bind("kantus.komites.playNotes", [this, selectedNotes] {
             if (const auto parts = getSelectedParts(); ! parts.isEmpty())
                 openPlayPartsWindow(parts);
             else
                 openRecordingWindow(selectedNotes(), false);
         },
         [selectedNotes] { return selectedNotes() != nullptr; });
    const auto allParts = [this] {
        juce::Array<te::EditItemID> regions;
        for (auto* track : te::getAudioTracks(session.getEdit()))
            regions.addArray(PlayPartsWindow::regionsOf(*track));
        return regions;
    };
    bind("kantus.komites.playParts", [this, allParts] {
             const auto parts = getSelectedParts();
             openPlayPartsWindow(parts.isEmpty() ? allParts() : parts);
         },
         [allParts] { return ! allParts().isEmpty(); });

    bind("kantus.edit.normalizeClip", [this] {
        if (arrangeView == nullptr)
            return;

        for (auto* clip : arrangeView->getSelectedClipsSnapshot()) {
            if (auto* wave = dynamic_cast<te::WaveAudioClip*>(clip)) {
                const auto result = GainStaging::normalizeClip(*wave, std::nullopt, -1.0, -1.0);

                if (result.success)
                    refreshAfterCommand();
                else
                    noteDialogRequest("edit.normalizeFailed", "The region could not be normalized.");

                break;
            }
        }
    }, arrangeSelectionEnabled);

    bind("kantus.edit.cut",
         [this] {
             if (isPianoRollEditFocused()) {
                 pianoRollView->cutSelection();
                 return;
             }
             arrangeView->cutSelection();
             refreshAfterCommand();
         },
         cutCopyEnabled);
    bind("kantus.edit.copy",
         [this] {
             if (isPianoRollEditFocused())
                 pianoRollView->copySelection();
             else
                 arrangeView->copySelection();
         },
         cutCopyEnabled);
    bind("kantus.edit.paste",
         [this] {
             if (isPianoRollEditFocused()) {
                 pianoRollView->pasteAtPlayhead();
                 return;
             }
             arrangeView->pasteAtPlayhead();
             refreshAfterCommand();
         },
         [this] {
             if (isPianoRollEditFocused())
                 return pianoRollView->canPaste();
             return arrangeView != nullptr && session.getProjectController().hasClipClipboard();
         });
    bind("kantus.edit.duplicate",
         [this] { arrangeView->duplicateSelection(); refreshAfterCommand(); },
         arrangeSelectionEnabled);
    bind("kantus.edit.delete",
         [this] {
             if (isPianoRollEditFocused()) {
                 pianoRollView->deleteSelection();
                 return;
             }
             arrangeView->deleteSelection();
             refreshAfterCommand();
         },
         deleteEnabled);
    bind("kantus.edit.splitAtPlayhead",
         [this] { arrangeView->splitAtPlayhead(); refreshAfterCommand(); },
         [notPianoRollEditing, requireArrange] { return notPianoRollEditing() && requireArrange(); });
    bind("kantus.edit.selectAll",
         [this] {
             if (isPianoRollEditFocused()) {
                 pianoRollView->selectAll();
                 return;
             }
             arrangeView->selectAllClips();
         },
         [this] {
             if (isPianoRollEditFocused())
                 return pianoRollView->hasAnyNotes();
             return arrangeView != nullptr && !te::getAudioTracks(session.getEdit()).isEmpty();
         });
    bind("kantus.edit.joinRegions",
         [this] { arrangeView->joinSelection(); refreshAfterCommand(); },
         arrangeSelectionEnabled);
    bind("kantus.tool.menu", [this] { arrangeView->showToolMenu(false); }, requireArrange);
    bind("kantus.edit.repeatRegions",
         [this] {
             if (isPianoRollEditFocused()) {
                 pianoRollView->repeatSelection();
                 return;
             }
             arrangeView->repeatSelection();
             refreshAfterCommand();
         },
         cutCopyEnabled);
    bind("kantus.edit.toggleMuteRegions",
         [this] {
             if (isPianoRollEditFocused()) {
                 pianoRollView->toggleMuteSelection();
                 return;
             }
             arrangeView->toggleMuteSelection();
             refreshAfterCommand();
         },
         cutCopyEnabled);
    bind("kantus.edit.toggleLoopRegions",
         [this] { arrangeView->toggleLoopSelection(); refreshAfterCommand(); },
         arrangeSelectionEnabled);
    bind("kantus.edit.cycleToSelection",
         [this] { arrangeView->setCycleToSelection(); refreshAfterCommand(); },
         arrangeSelectionEnabled);
    bind("kantus.edit.quantize",
         [this] {
             if (pianoRollView != nullptr && showBottomPane && activeBottomTab == BottomTab::editor)
                 pianoRollView->quantizeSelection();
         },
         [this] { return pianoRollView != nullptr && showBottomPane && activeBottomTab == BottomTab::editor; });

    // Track
    auto selectNewTrack = [this](te::AudioTrack* track) {
        if (track == nullptr)
            return;
        const auto tracks = te::getAudioTracks(session.getEdit());
        selectTrack(tracks.indexOf(track));
    };

    bind("kantus.track.new", [this] { arrangeView->requestNewTracks(); });
    bind("kantus.track.duplicate", [this] {
        arrangeView->duplicateSelectedTrackSettings();
        refreshAfterCommand();
    });
    bind("kantus.track.newAudio", [this, selectNewTrack] {
        auto& edit = session.getEdit();
        edit.getUndoManager().beginNewTransaction("New Audio Track");
        auto* track = session.getProjectController().addAudioTrack("Audio " + juce::String(te::getAudioTracks(edit).size() + 1));
        selectNewTrack(track);
        refreshAfterCommand();
    });
    bind("kantus.track.newMidi", [this, selectNewTrack] {
        auto& edit = session.getEdit();
        edit.getUndoManager().beginNewTransaction("New Instrument Track");
        selectNewTrack(addInstrumentTrack({}));
        refreshAfterCommand();
    });
    bind("kantus.track.newQuickSampler", [this, selectNewTrack] {
        auto& edit = session.getEdit();
        edit.getUndoManager().beginNewTransaction("Add Quick Sampler Track");
        auto* track = session.getProjectController().addMidiTrack(
            "Sampler " + juce::String(te::getAudioTracks(edit).size() + 1));

        const auto sampler = track != nullptr ? session.getPluginHostManager().insertBuiltInOnTrack(
                                                    *track, QuickSamplerPlugin::xmlTypeName, 0)
                                              : nullptr;

        selectNewTrack(track);
        refreshAfterCommand();
        // It makes no sound until it has one to play.
        if (sampler != nullptr && ! headlessDialogMode)
            openPluginEditor(*sampler);
    });
    bind("kantus.track.newAuxBus", [this, selectNewTrack] {
        auto& edit = session.getEdit();
        const int bus = session.getProjectController().allocateNextAuxBusNumber();
        edit.getUndoManager().beginNewTransaction("New Bus");
        auto* track = session.getProjectController().addAuxBusTrack("Bus " + juce::String(bus + 1), bus);
        selectNewTrack(track);
        refreshAfterCommand();
    }, [this] {
        // Every aux bus number in use: the allocator would hand out a duplicate.
        return ChannelStripComponent::countAuxBusesInUse(session.getEdit()) < ChannelStripComponent::kMaxAuxBusCount;
    });
    bind("kantus.track.delete",
         [this] {
             if (auto* track = getSelectedTrack()) {
                 session.getEdit().getUndoManager().beginNewTransaction("Delete Track");
                 session.getProjectController().deleteTrack(*track);
                 refreshAfterCommand();
             }
         },
         selectedTrackEnabled);
    bind("kantus.track.rename",
         [this] {
             if (headlessDialogMode) {
                 noteDialogRequest("kantus.track.rename");
                 return;
             }
             if (arrangeView != nullptr)
                 arrangeView->beginInlineRenameSelectedTrack();
         },
         selectedTrackEnabled);

    auto saveSelectedTrackPatch = [this](bool channelStrip) {
        auto* track = getSelectedTrack();
        if (track == nullptr)
            return;

        auto args = commands::makeObject();
        commands::setProp(args, "trackId", track->itemID.toString());
        commands::setProp(args, "name", track->getName());

        CommandService service(session);
        const auto result = service.execute(channelStrip ? "kantus.library.saveChannelStrip"
                                                         : "kantus.library.savePatch",
                                            args);

        auto* readback = result.readback.getDynamicObject();
        const auto path = readback != nullptr
                              ? readback->getProperty(juce::Identifier("path")).toString()
                              : juce::String();

        if (result.status.startsWith("applied") && path.isNotEmpty()) {
            rebuildLibraryRows(false);
            showNotice("Saved " + (channelStrip ? juce::String("effects") : juce::String("sound"))
                       + " to " + path);
        } else {
            showNotice("The sound could not be saved.");
        }
    };

    bind("kantus.library.savePatch", [saveSelectedTrackPatch] { saveSelectedTrackPatch(false); },
         selectedTrackEnabled);
    bind("kantus.library.saveChannelStrip", [saveSelectedTrackPatch] { saveSelectedTrackPatch(true); },
         selectedTrackEnabled);

    bind("kantus.track.toggleMute",
         [this] {
             if (auto* track = getSelectedTrack()) {
                 // As the M button does: a drum kit is silenced as a whole.
                 auto& controller = session.getProjectController();
                 controller.setTrackMuted(*track, ! controller.isTrackMuted(*track));
                 refreshAfterCommand();
             }
         },
         selectedTrackEnabled,
         [this] { auto* track = getSelectedTrack(); return track != nullptr && session.getProjectController().isTrackMuted(*track); });
    bind("kantus.track.toggleSolo",
         [this] {
             if (auto* track = getSelectedTrack()) {
                 auto& controller = session.getProjectController();
                 controller.setTrackSoloed(*track, ! controller.isTrackSoloed(*track));
                 refreshAfterCommand();
             }
         },
         selectedTrackEnabled,
         [this] { auto* track = getSelectedTrack(); return track != nullptr && session.getProjectController().isTrackSoloed(*track); });
    bind("kantus.track.toggleArm",
         [this] {
             if (auto* track = getSelectedTrack()) {
                 const bool armed = session.getProjectController().isTrackArmed(*track);
                 session.getProjectController().clickTrackArmed(*track, !armed);
                 refreshAfterCommand();
             }
         },
         selectedTrackEnabled,
         [this] { auto* track = getSelectedTrack(); return track != nullptr && session.getProjectController().isTrackArmed(*track); });
    bind("kantus.track.toggleInputMonitor",
         [this] {
             if (auto* track = getSelectedTrack()) {
                 const bool monitoring = session.getProjectController().isTrackMonitoring(*track);
                 session.getProjectController().clickTrackMonitoring(*track, !monitoring);
                 refreshAfterCommand();
             }
         },
         selectedTrackEnabled,
         [this] { auto* track = getSelectedTrack(); return track != nullptr && session.getProjectController().isTrackMonitoring(*track); });

    // Navigate
    bind("kantus.navigate.returnToStart", [this] { session.rewindToStart(); syncFromSession(); });
    bind("kantus.navigate.previousBar",
         [this] { arrangeView->stepPlayheadByBars(-1); syncFromSession(); },
         requireArrange);
    bind("kantus.navigate.nextBar",
         [this] { arrangeView->stepPlayheadByBars(1); syncFromSession(); },
         requireArrange);
    bind("kantus.navigate.zoomIn", [this] { arrangeView->zoomHorizontal(1.25); }, requireArrange);
    bind("kantus.navigate.zoomOut", [this] { arrangeView->zoomHorizontal(0.8); }, requireArrange);
    bind("kantus.navigate.zoomToSelection", [this] { arrangeView->zoomToSelection(); }, requireArrange);
    bind("kantus.navigate.zoomToSong", [this] { arrangeView->showWholeSong(); }, requireArrange);

    // Transport and record
    bind("kantus.transport.togglePlay",
         [this] { session.togglePlay(); syncFromSession(); },
         {},
         [this] { return session.isPlaying(); });
    bind("kantus.transport.stop", [this] { session.stop(); syncFromSession(); });
    bind("kantus.transport.toggleRecord",
         [this] { session.toggleRecord(selectedTrackIndex); syncFromSession(); },
         {},
         [this] { return session.isRecording(); });
    bind("kantus.record.discard",
         [this] {
             if (session.discardRecording()
                 && (LastTake::canKeepNotes(session)
                     || LastTake::hasNewAudio(session, LastTake::trackForAudio(session, getSelectedTrack()))))
                 showNotice("Recording thrown away. Shift+R brings back its last minute.");
             syncFromSession();
         },
         [this] { return session.isDiscardableRecordActive(); });
    bind("kantus.record.retry",
         [this] { session.retryRecording(); syncFromSession(); },
         [this] { return session.isDiscardableRecordActive(); });
    bind("kantus.record.rehearse",
         [this] {
             auto* rehearsal = session.getRehearsalController();
             if (rehearsal == nullptr)
                 return;

             if (rehearsal->isActive()) {
                 session.stop();
                 syncFromSession();
                 return;
             }

             startRehearsalForMarker(arrangeView != nullptr ? arrangeView->getSelectedSectionId() : 0);
         },
         {},
         [this] {
             auto* rehearsal = session.getRehearsalController();
             return rehearsal != nullptr && rehearsal->isActive();
         });
    bind("kantus.record.markRehearsalLap",
         [this] {
             auto* rehearsal = session.getRehearsalController();
             if (rehearsal == nullptr)
                 return;

             int lap = 0;
             const auto result = rehearsal->keep(true, &lap);
             if (! result.ok) {
                 if (result.message.isNotEmpty())
                     showNotice(result.message);
                 return;
             }

             showNotice("Marked lap " + juce::String(lap)
                        + ". Play on. When you stop, this lap is the take.");
         },
         [this] {
             auto* rehearsal = session.getRehearsalController();
             return rehearsal != nullptr
                    && rehearsal->getStatus().state == RehearsalController::State::rehearsing;
         });
    bind("kantus.record.sketch",
         [this] {
             auto& sketch = session.getSketchController();
             if (sketch.isActive()) {
                 sketch.stopTake();
                 return;
             }
             const auto result = sketch.start(selectedTrackIndex);
             noticeAfterHumStart(result.ok, result.message);
         },
         {},
         [this] { return session.getSketchController().isActive(); });
    bind("kantus.record.captureLastTake",
         [this] { keepNow(); });
    bind("kantus.record.writePart",
         [this] { writePartHere(); },
         [this] {
             auto* track = getSelectedTrack();
             return track != nullptr && komites::KomitesController::isPlayerTrack(*track);
         });
    bind("kantus.transport.toggleCycle",
         [this] { toggleCycle(); },
         {},
         [this] { return session.isCycleEnabled(); });
    bind("kantus.transport.toggleMetronome",
         [this] { session.toggleMetronome(); syncFromSession(); },
         {},
         [this] { return session.isMetronomeEnabled(); });
    bind("kantus.transport.toggleMetronomeEmphasis",
         [this] { session.setMetronomeEmphasiseBars(!session.isMetronomeEmphasisingBars()); syncFromSession(); },
         {},
         [this] { return session.isMetronomeEmphasisingBars(); });
    bind("kantus.transport.toggleMetronomeRecordingOnly",
         [this] { session.setMetronomeRecordingOnly(!session.isMetronomeRecordingOnly()); syncFromSession(); },
         {},
         [this] { return session.isMetronomeRecordingOnly(); });
    bind("kantus.transport.toggleLowLatency",
         [this] { session.toggleLowLatencyMode(); syncFromSession(); },
         {},
         [this] { return session.isLowLatencyEnabled(); });
    bind("kantus.transport.panic", [this] { session.panicSilence(); syncFromSession(); });
    bind("kantus.transport.setTempo", [this] { beginLcdEdit(LcdEditTarget::tempo); });
    bind("kantus.transport.setTimeSignature", [this] { beginLcdEdit(LcdEditTarget::signature); });
    bind("kantus.transport.typePosition", [this] { beginLcdEdit(LcdEditTarget::position); });
    bind("kantus.transport.addTempoChange",
         [this] { if (arrangeView != nullptr) arrangeView->addTempoChangeAtPlayhead(); },
         requireArrange);
    bind("kantus.transport.addTimeSignatureChange",
         [this] { if (arrangeView != nullptr) arrangeView->addSignatureChangeAtPlayhead(); },
         requireArrange);

    // Tempo map commands are argument bearing. Registering them here makes them
    // discoverable; the no argument fallback is rejected by the controller without
    // touching the map, and agents dispatch them through applyCommand with arguments.
    for (const auto& id : TempoMapController::getCommandIds()) {
        bind(id, [this, id] {
            const auto result = TempoMapController::applyCommand(session.getEdit(), id, juce::var());
            if (result.ok)
                refreshAfterCommand();
        });
    }

    // Cycle range commands are argument bearing. Registering them keeps them
    // discoverable; callers dispatch them through CycleController::applyCommand.
    for (const auto& id : CycleController::getCommandIds()) {
        bind(id, [this, id] {
            const auto result = CycleController::applyCommand(session, id, juce::var());
            if (result.ok)
                refreshAfterCommand();
        });
    }

    // Take folder and overlap recording commands (next/previous/toggleExpand/flatten
    // operate on the selected track and folder; argument-bearing commands also bind cleanly).
    for (const auto& id : TakeController::getCommandIds()) {
        bind(id, [this, id] {
            juce::var args;
            if (id == "kantus.take.next"
                || id == "kantus.take.previous"
                || id == "kantus.take.toggleExpand"
                || id == "kantus.take.flatten") {
                auto obj = std::make_unique<juce::DynamicObject>();
                obj->setProperty("trackIndex", selectedTrackIndex);
                if (arrangeView != nullptr && arrangeView->getSelectedTakeFolderId().isNotEmpty())
                    obj->setProperty("folderId", arrangeView->getSelectedTakeFolderId());
                args = juce::var(obj.release());
            }
            const auto result = TakeController::applyCommand(session, id, args);
            if (result.ok)
                refreshAfterCommand();
        });
    }

    // Record path, punch and count-in commands. Argument-bearing commands are
    // discoverable through the registry and dispatched through their controllers.
    for (const auto& id : RecordController::getCommandIds()) {
        bind(id, [this, id] {
            juce::var args;
            if (id == "kantus.record.setInput") {
                auto obj = std::make_unique<juce::DynamicObject>();
                obj->setProperty("trackIndex", selectedTrackIndex);
                args = juce::var(obj.release());
            }
            const auto result = RecordController::applyCommand(session, id, args);
            if (result.ok)
                refreshAfterCommand();
        });
    }

    for (const auto& id : PunchController::getCommandIds()) {
        bind(id, [this, id] {
            const auto result = PunchController::applyCommand(session, id, juce::var());
            if (result.ok)
                refreshAfterCommand();
        });
    }

    bind("kantus.punch.setLocatorsBySelection", [this] {
        if (arrangeView != nullptr)
            arrangeView->setPunchToSelection();
    });
    bind("kantus.record.settings", [this] { showRecordSettings(); });

    // Rename, move and delete act on the last flag at or before the playhead; the sections have
    // their own lane for that. Cycle takes whichever of the two is nearest.
    auto nearestBefore = [this](const std::vector<MarkerController::MarkerInfo>& markers) {
        const double playhead = session.getEdit().tempoSequence
                                    .toBeats(session.getEdit().getTransport().getPosition()).inBeats();
        MarkerController::MarkerInfo chosen = markers.front();
        for (const auto& marker : markers)
            if (marker.startBeat <= playhead + 1.0e-4)
                chosen = marker;
        return chosen;
    };
    auto applyMarkerCommand = [this](const juce::String& id, const juce::var& args) {
        const auto result = MarkerController::applyCommand(session, id, args);
        if (result.ok)
            refreshAfterCommand();
        else if (result.message.isNotEmpty())
            showNotice(result.message);
    };
    auto hasFlags = [this] { return ! MarkerController::getFlags(session.getEdit()).empty(); };
    auto hasSections = [this] { return ! MarkerController::getSectionMarkers(session.getEdit()).empty(); };

    for (const auto& id : MarkerController::getCommandIds()) {
        if (id == "kantus.marker.add") {
            bind(id, [this, id, applyMarkerCommand] {
                auto args = std::make_unique<juce::DynamicObject>();
                args->setProperty("kind", "marker");
                // The new flag has to show, so the lanes above the tracks open with it.
                MarkerController::setGlobalTracksVisible(session.getEdit(), true);
                applyMarkerCommand(id, juce::var(args.release()));
            });
            continue;
        }

        if (id == "kantus.marker.resize") {
            bind(id, [this] {
                auto& edit = session.getEdit();
                const double playhead = edit.tempoSequence.toBeats(edit.getTransport().getPosition()).inBeats();
                const auto sections = MarkerController::getSectionMarkers(edit);
                int chosen = -1;
                for (int i = 0; i < static_cast<int>(sections.size()); ++i)
                    if (sections[static_cast<std::size_t>(i)].startBeat < playhead - 1.0e-4)
                        chosen = i;

                if (chosen < 0) {
                    showNotice(sections.empty() ? "This song has no sections yet."
                                                : "Put the playhead after the start of the section first.");
                    return;
                }

                const bool last = chosen + 1 == static_cast<int>(sections.size());
                const auto result = last ? MarkerController::moveLastSectionEnd(edit, playhead)
                                         : MarkerController::moveBoundary(
                                               edit, sections[static_cast<std::size_t>(chosen) + 1].markerId, playhead);
                if (result.ok) {
                    session.notifySessionMutated();
                    refreshAfterCommand();
                } else {
                    showNotice(result.message);
                }
            }, hasSections);
            continue;
        }

        const bool needsFlag = id == "kantus.marker.rename" || id == "kantus.marker.move"
                               || id == "kantus.marker.remove";
        bind(id, [this, id, needsFlag, nearestBefore, applyMarkerCommand] {
            juce::var args;
            if (needsFlag || id == "kantus.marker.cycleToMarker") {
                const auto markers = needsFlag ? MarkerController::getFlags(session.getEdit())
                                               : MarkerController::getMarkers(session.getEdit());
                if (markers.empty()) {
                    showNotice(needsFlag ? "This song has no markers yet."
                                         : "This song has no sections or markers yet.");
                    return;
                }
                const auto chosen = nearestBefore(markers);
                if (id == "kantus.marker.rename") {
                    if (headlessDialogMode) {
                        noteDialogRequest("kantus.marker.rename");
                        return;
                    }
                    promptForMarkerRename(chosen.markerId);
                    return;
                }
                auto obj = std::make_unique<juce::DynamicObject>();
                obj->setProperty("markerId", chosen.markerId);
                if (id == "kantus.marker.move")
                    obj->setProperty("startBeat", session.getEdit().tempoSequence
                                                      .toBeats(session.getEdit().getTransport().getPosition()).inBeats());
                args = juce::var(obj.release());
            }
            applyMarkerCommand(id, args);
        }, needsFlag ? std::function<bool()>(hasFlags) : std::function<bool()>{});
    }

    for (int markerNumber = 1; markerNumber <= 9; ++markerNumber) {
        bind("kantus.marker.goto" + juce::String(markerNumber), [this, markerNumber] {
            if (MarkerController::gotoByNumber(session.getEdit(), markerNumber).ok)
                refreshAfterCommand();
        });
    }

    bind("kantus.view.toggleMarkerLane", [this] {
        const bool visible = MarkerController::isLaneVisible(session.getEdit());
        if (MarkerController::setLaneVisible(session.getEdit(), ! visible).ok)
            refreshAfterCommand();
    });

    bind("kantus.view.toggleGlobalTracks", [this] {
        auto& edit = session.getEdit();
        MarkerController::setGlobalTracksVisible(edit, ! MarkerController::areGlobalTracksVisible(edit));
        if (arrangeView != nullptr) {
            arrangeView->refreshFromEdit();
            arrangeView->resized();
            arrangeView->repaint();
        }
    });

    bind("kantus.view.screensets", [this] { showScreensetsMenu(); });
    bind("kantus.edit.undoHistory", [this] { showUndoHistoryWindow(); });

    auto isFullScreen = [this] {
        return juce::Desktop::getInstance().getKioskModeComponent() == getTopLevelComponent();
    };
    bind("kantus.view.fullScreen",
         [this, isFullScreen] {
             auto& desktop = juce::Desktop::getInstance();
             if (isFullScreen())
                 desktop.setKioskModeComponent(nullptr);
             else
                 desktop.setKioskModeComponent(getTopLevelComponent(), false);
         },
         // Only a window on screen can fill it; a headless view (tests, screenshots) has no peer.
         [this] { return getPeer() != nullptr; },
         isFullScreen);
    commandRegistry.bindLabel("kantus.view.fullScreen", [isFullScreen] {
        return isFullScreen() ? juce::String("Leave Full Screen") : juce::String("Full Screen");
    });

    for (int index = 1; index <= ScreensetStore::kCount; ++index) {
        bind("kantus.view.screenset" + juce::String(index),
             [this, index] { selectScreenset(index); },
             {},
             [this, index] { return currentScreensetIndex == index; });
    }

    bind("kantus.view.catchPlayhead",
         [this] {
             if (arrangeView != nullptr)
                 arrangeView->setCatchPlayhead(!arrangeView->isCatchPlayheadEnabled());
         },
         {},
         [this] { return arrangeView != nullptr && arrangeView->isCatchPlayheadEnabled(); });

    bind("kantus.view.appearanceSystem",
         [this] { setAppearanceChoice(AppearanceChoice::system, true); },
         {},
         [this] { return appearanceChoice == AppearanceChoice::system; });
    bind("kantus.view.appearanceDark",
         [this] { setAppearanceChoice(AppearanceChoice::dark, true); },
         {},
         [this] { return appearanceChoice == AppearanceChoice::dark; });
    bind("kantus.view.appearanceLight",
         [this] { setAppearanceChoice(AppearanceChoice::light, true); },
         {},
         [this] { return appearanceChoice == AppearanceChoice::light; });

    auto reviewCommentsEnabled = [this] { return review_comments::isShown(ui_settings::file()); };
    bind("kantus.comment.addAtSelection", [this] {
        if (rightPane == nullptr || ! review_comments::isShown(ui_settings::file()))
            return;

        rightPane->openPane(RightPaneHost::Pane::notes);

        if (auto* notes = rightPane->getNotesPane())
            notes->focusComposerForNewComment();

        updatePaneButtonStates();
    }, reviewCommentsEnabled);

    bind("kantus.comment.togglePane", [this] {
        if (rightPane == nullptr || ! review_comments::isShown(ui_settings::file()))
            return;

        if (rightPane->getActivePane() == RightPaneHost::Pane::notes)
            rightPane->closePane();
        else
            rightPane->openPane(RightPaneHost::Pane::notes);

        updatePaneButtonStates();
    }, reviewCommentsEnabled);

    // Mix
    auto insertBuiltIn = [this](const juce::String& xmlType, const juce::String& transactionLabel) {
        if (auto* track = getSelectedTrack()) {
            session.getEdit().getUndoManager().beginNewTransaction(transactionLabel);
            const auto inserted = session.getPluginHostManager().insertBuiltInOnTrack(*track, xmlType);
            refreshAfterCommand();
            // Whoever adds an effect wants to set it.
            if (inserted != nullptr && ! headlessDialogMode)
                openPluginEditor(*inserted);
        }
    };

    bind("kantus.mix.insertEq",
         [this, insertBuiltIn] { insertBuiltIn(ChannelEqPlugin::xmlTypeName, "Add EQ"); },
         selectedTrackEnabled);
    bind("kantus.mix.insertDynamics",
         [this, insertBuiltIn] { insertBuiltIn(ChannelDynamicsPlugin::xmlTypeName, "Add Dynamics"); },
         selectedTrackEnabled);
    bind("kantus.mix.insertTuner",
         [this, insertBuiltIn] { insertBuiltIn(UtilityTunerPlugin::xmlTypeName, "Add Tuner"); },
         selectedTrackEnabled);
    bind("kantus.mix.insertMelodyne", [this] {
        // A selected audio clip gets Melodyne's ARA editor. Without a clip
        // selection, keep the normal VST3 insert workflow as the fallback.
        te::AudioClipBase* targetClip = nullptr;
        if (arrangeView != nullptr) {
            for (auto* clip : arrangeView->getSelectedClipsSnapshot()) {
                if (auto* audio = dynamic_cast<te::AudioClipBase*>(clip)) {
                    targetClip = audio;
                    break;
                }
            }
        }

        if (targetClip != nullptr) {
            juce::String error;
            if (MelodyneSupport::applyARAToClip(session.getPluginHostManager(),
                                                *targetClip, error)) {
                refreshAfterCommand();
                return;
            }

            noteDialogRequest("melodyne.araFailed");
            if (!headlessDialogMode) {
                juce::AlertWindow::showAsync(
                    juce::MessageBoxOptions()
                        .withIconType(juce::MessageBoxIconType::WarningIcon)
                        .withTitle("Melodyne did not open this recording")
                        .withMessage(error)
                        .withButton("OK", 1),
                    nullptr);
            }
            return;
        }

        if (auto* track = getSelectedTrack()) {
            const auto plugin = MelodyneSupport::insertAsInsert(session.getPluginHostManager(), *track);

            if (plugin != nullptr) {
                refreshAfterCommand();
            } else {
                noteDialogRequest("melodyne.notInstalled");

                if (!headlessDialogMode) {
                    juce::AlertWindow::showAsync(
                        juce::MessageBoxOptions()
                            .withIconType(juce::MessageBoxIconType::InfoIcon)
                            .withTitle("Melodyne is not installed")
                            .withMessage("Kantus found no Melodyne among the plugins on this computer. "
                                         "Install its VST3 version and start Kantus again.")
                            .withButton("OK", 1),
                        nullptr);
                }
            }
        }
    }, [this] {
        // It corrects the pitch of recordings; a track of notes has none.
        const auto* track = getSelectedTrack();
        return track != nullptr && track->state["kantusTrackKind"].toString() != "midi";
    });
    bind("kantus.mix.insertMasterLimiter",
         [this] {
             auto& edit = session.getEdit();
             auto inserted = session.getPluginHostManager().insertBuiltInOnMaster(
                 edit, MasterLimiterPlugin::xmlTypeName);
             refreshAfterCommand();
             if (inserted != nullptr && ! headlessDialogMode)
                 openPluginEditor(*inserted);
         });
    bind("kantus.mix.scanVst3", [this] { scanVst3Plugins(); }, [this] { return !session.getPluginHostManager().isScanning(); });
    bind("kantus.plugin.addOutputs", [this] {
        auto* track = getSelectedTrack();
        if (track == nullptr)
            return;

        te::Plugin* instrument = nullptr;
        for (auto* plugin : track->pluginList)
            if (plugin != nullptr && plugin->isSynth()) {
                instrument = plugin;
                break;
            }

        if (instrument == nullptr)
            return;

        auto args = commands::makeObject();
        commands::setProp(args, "pluginId", instrument->itemID.toString());
        CommandService service(session);
        service.execute("plugin.outputs.add", args, {}, std::nullopt, false, true);
        refreshAfterCommand();
    }, selectedTrackEnabled);

    bind("kantus.plugin.removeOutputs", [this] {
        auto* track = getSelectedTrack();
        if (track == nullptr)
            return;

        const auto sourceId = track->state.getProperty(MultiOutRouting::sourceProperty()).toString();
        if (sourceId.isEmpty())
            return;

        auto args = commands::makeObject();
        commands::setProp(args, "pluginId", sourceId);
        CommandService service(session);
        service.execute("plugin.outputs.remove", args, {}, std::nullopt, false, true);
        refreshAfterCommand();
    }, selectedTrackEnabled);

    bind("kantus.plugin.loadImpulse", [this] {
        auto* track = getSelectedTrack();
        if (track == nullptr)
            return;

        auto* impulse = track->pluginList.findFirstPluginOfType<te::ImpulseResponsePlugin>();
        if (impulse == nullptr)
            return;

        auto chooser = std::make_shared<juce::FileChooser>("Load a reverb space", juce::File{},
                                                           "*.wav;*.flac");
        const auto pluginId = impulse->itemID.toString();
        juce::Component::SafePointer<MainComponent> safeThis(this);
        chooser->launchAsync(juce::FileBrowserComponent::openMode
                                 | juce::FileBrowserComponent::canSelectFiles,
                             [safeThis, chooser, pluginId](const juce::FileChooser& fc) {
            if (safeThis == nullptr)
                return;

            const auto file = fc.getResult();
            if (!file.existsAsFile())
                return;

            auto args = commands::makeObject();
            commands::setProp(args, "pluginId", pluginId);
            commands::setProp(args, "filePath", file.getFullPathName());
            CommandService service(safeThis->session);
            service.execute("plugin.ir.load", args, {}, std::nullopt, false, true);
            safeThis->refreshAfterCommand();
        });
    }, selectedTrackEnabled);

    bind("kantus.plugin.manager", [this] {
        if (pluginManagerWindow != nullptr) {
            pluginManagerWindow->toFront(true);
            return;
        }

        auto content = std::make_unique<PluginManagerWindow>(session.getPluginHostManager(), laf);
        content->setSize(juce::roundToInt(norma::core::space::s48 * 24.0f),
                         juce::roundToInt(norma::core::space::s48 * 15.0f));

        pluginManagerWindow = openToolWindow("Plugins", content.release(), [this] { pluginManagerWindow.reset(); }, true);
    });
    bind("kantus.mix.setMasterVolume", [this] { beginLcdEdit(LcdEditTarget::volume); });

    // View
    bind("kantus.view.commandPalette", [this] {
        if (askLine != nullptr)
            askLine->browseCommands();
    });
    bind("kantus.view.toggleLibrary",
         [this] { toggleLibraryPane(); },
         {},
         [this] { return showLibrary; });
    bind("kantus.view.toggleInspector",
         [this] { toggleInspectorPane(); },
         {},
         [this] { return isInspectorVisible(); });
    bind("kantus.view.toggleMixer",
         [this] { toggleMixerPane(); },
         {},
         [this] { return showBottomPane && activeBottomTab == BottomTab::mixer; });
    bind("kantus.view.togglePianoRoll",
         [this] { toggleEditorPane(); },
         {},
         [this] { return showBottomPane && activeBottomTab == BottomTab::editor; });
    bind("kantus.view.customizeControlBar", [this] { showCustomizeControlBar(); });
    bind("kantus.view.composer", [this] { toggleComposerPane(); });
    bind("kantus.view.toggleReviewComments",
         [this] {
             const auto file = ui_settings::file();
             review_comments::setShown(file, ! review_comments::isShown(file));
             applyReviewCommentsShown();
             if (menuModel != nullptr)
                 menuModel->refresh();
         },
         {},
         [this] { return review_comments::isShown(ui_settings::file()); });
    bind("kantus.view.smartControls",
         [this] {
             if (rightPane == nullptr)
                 return;
             if (rightPane->getActivePane() == RightPaneHost::Pane::smartControls)
                 rightPane->closePane();
             else
                 rightPane->openPane(RightPaneHost::Pane::smartControls);
         },
         {},
         [this] { return rightPane != nullptr && rightPane->getActivePane() == RightPaneHost::Pane::smartControls; });
    bind("kantus.pattern.edit", [this] { showPatternEditor(); });
    bind("kantus.pattern.new", [this] {
        // On the selected instrument, or on a new drum kit when none is selected.
        auto* track = getTrackAt(selectedTrackIndex);
        const bool isInstrument = track != nullptr && ProjectController::isMidiTrack(*track) && ! komites::KomitesController::isPlayerTrack(*track);
        newPattern(isInstrument ? track : nullptr, {});
    });
    bind("kantus.view.musicalTyping", [this] { toggleMusicalTyping(); });
    bind("kantus.view.toggleLists",
         [this] { toggleRightPane(); },
         {},
         [this] { return isRightPaneVisible(); });
    bind("kantus.view.automation",
         [this] {
             if (arrangeView != nullptr)
                 arrangeView->setAutomationVisible(!arrangeView->isAutomationVisible());
         },
         requireArrange,
         [this] { return arrangeView != nullptr && arrangeView->isAutomationVisible(); });
    bind("kantus.automation.showLane", [this] {
        if (arrangeView != nullptr)
            arrangeView->setAutomationVisible(!arrangeView->isAutomationVisible());
    }, requireArrange);
    bind("kantus.automation.addPoint", [this] {
        if (auto* track = getSelectedTrack()) {
            AutomationController automation(session.getEdit());
            const auto ref = automation.getActiveAutomationParameter(*track);
            if (ref.parameter != nullptr) {
                const auto position = session.getEdit().getTransport().getPosition();
                const double beat = te::toBeats(position, session.getEdit().tempoSequence).inBeats();
                automation.addPoint(*ref.parameter, beat, ref.parameter->getCurrentNormalisedValue());
                if (arrangeView != nullptr)
                    arrangeView->repaint();
            }
        }
    }, automationParameterActive);
    bind("kantus.automation.clear", [this] {
        if (auto* track = getSelectedTrack()) {
            AutomationController automation(session.getEdit());
            automation.clearAll(*track);
            if (arrangeView != nullptr)
                arrangeView->repaint();
        }
    }, requireArrange);
    bind("kantus.automation.setMode", [this] {
        if (auto* track = getSelectedTrack()) {
            AutomationController automation(session.getEdit());
            const auto current = automation.getTrackMode(*track);
            AutomationController::Mode next = AutomationController::Mode::read;
            switch (current) {
                case AutomationController::Mode::off: next = AutomationController::Mode::read; break;
                case AutomationController::Mode::read: next = AutomationController::Mode::touch; break;
                case AutomationController::Mode::touch: next = AutomationController::Mode::latch; break;
                case AutomationController::Mode::latch: next = AutomationController::Mode::write; break;
                case AutomationController::Mode::write: next = AutomationController::Mode::off; break;
            }
            automation.setTrackMode(*track, next);
            if (arrangeView != nullptr)
                arrangeView->repaint();
        }
    });
    bind("kantus.mixer.dimSolo", [this] {
        auto& controller = session.getProjectController();
        controller.setDimSolo(! controller.isDimSoloEnabled(), controller.getDimSoloDb());
        refreshAfterCommand();
    });
    bind("kantus.mix.snapshotSaveA", [this] { saveMix("A"); });
    bind("kantus.mix.snapshotSaveB", [this] { saveMix("B"); });
    bind("kantus.mix.snapshotToggleAb", [this] { switchMixes(); }, bothSnapshotsExist);
    bind("kantus.track.chordEditor", [this] {
        if (arrangeView != nullptr)
            arrangeView->beginTypingChords(
                session.getEdit().tempoSequence.toBeats(session.getEdit().getTransport().getPosition()).inBeats());
    });
    bind("kantus.track.freeze", [this] {
        if (auto* track = getSelectedTrack())
            freezeTrackInBackground(*track);
    }, unfrozenTrackSelected);
    bind("kantus.track.unfreeze", [this] {
        if (auto* track = getSelectedTrack())
            unfreezeTrack(*track);
    }, frozenTrackSelected);
    bind("kantus.track.cancelFreeze", [this] {
        if (freezeController != nullptr && freezeController->isRunning()) {
            freezeController->cancelFreeze();
            refreshAfterCommand();
        }
    }, [this] { return freezeController != nullptr && freezeController->isRunning(); });
    bind("kantus.view.toggleTuner", [this] { toggleTuner(); });
    auto showEssentials = [this](bool healthTab) {
        if (essentialsWindow != nullptr) {
            essentialsWindow->toFront(true);
            if (healthTab) {
                if (auto* content = dynamic_cast<EssentialsWindow*>(essentialsWindow->getContentComponent()))
                    content->showContentHealth();
            }
            return;
        }

        EssentialsWindow::Options options;
        options.lookAndFeel = &laf;
        options.openLinks = !headlessDialogMode;
        options.openScript = !headlessDialogMode;
        juce::Component::SafePointer<MainComponent> safeThis(this);
        options.onInstallCompleted = [safeThis] {
            if (safeThis == nullptr)
                return;
            safeThis->scanVst3Plugins();
            const auto capabilitiesRoot = CapabilityExporter::defaultRoot();
            CapabilityExporter::exportContent(capabilitiesRoot);
            if (safeThis->agentBridge != nullptr)
                safeThis->agentBridge->setCapabilitiesDirectory(capabilitiesRoot);
            safeThis->patchLibrary.reload();
            safeThis->rebuildLibraryRows();
            safeThis->repaint();
        };

        auto content = std::make_unique<EssentialsWindow>(options);
        content->setSize(juce::roundToInt(norma::core::space::s48 * 13.0f),
                         juce::roundToInt(norma::core::space::s48 * 11.0f));
        auto* contentPtr = content.get();

        essentialsWindow = openToolWindow("Get sounds and plugins", content.release(),
                                          [this] { essentialsWindow.reset(); }, true);
        juce::Component::SafePointer<EssentialsWindow> safeContent(contentPtr);
        if (auto* window = dynamic_cast<ToolWindow*>(essentialsWindow.get()))
            window->onActivated = [safeContent] {
                if (safeContent != nullptr)
                    safeContent->refreshInstalledStates();
            };

        if (healthTab)
            contentPtr->showContentHealth();
    };
    bind("kantus.help.essentials", [showEssentials] { showEssentials(false); });
    bind("kantus.library.health", [showEssentials] { showEssentials(true); });
    bind("kantus.mix.finishSong", [this] {
        if (headlessDialogMode) {
            noteDialogRequest("finishSong");
            return;
        }

        if (finishSongWindow != nullptr) {
            finishSongWindow->toFront(true);
            return;
        }

        juce::Component::SafePointer<MainComponent> safeThis(this);
        auto* content = new FinishSongWindow(session, laf, [safeThis] {
            if (safeThis != nullptr)
                safeThis->refreshAfterCommand();
        });
        content->setLookAndFeel(&laf);
        finishSongWindow = openToolWindow("Balance and master", content, [this] { finishSongWindow.reset(); });
        content->listen();
    });
    bind("kantus.mix.separateStems", [this] { openStemSeparationWindow(); });
    bind("kantus.view.searchLibrary", [this] { focusLibrarySearch(); });    bind("kantus.view.clearLibrarySearch", [this] {
        librarySearch.clear();
        updateLibraryFilter();
    });

    // Window
    bind("kantus.window.mixerPopOut", [this] { popOutMixerWindow(); }, {}, [this] { return mixerPopOutWindow != nullptr; });
    bind("kantus.window.pianoRollPopOut", [this] { popOutPianoRollWindow(); }, {},
         [this] { return pianoRollPopOutWindow != nullptr; });
    bind("kantus.window.audioMidiSettings", [this] { openAudioMidiSettings(); });
    bind("kantus.komites.settings", [this] { openKomitesSettings(); });
    bind("kantus.komites.newPlayer",
         [this] { openNewTracksSheet(NewTracksRequest::Kind::komitesPlayer); },
         [this] { return session.getKomitesService() != nullptr; });
    bind("kantus.auris.ask", [this] { askAuris(); });
    bind("kantus.auris.settings", [this] {
        if (askLine != nullptr)
            showAurisMenu(*askLine);
    });
    bind("kantus.komites.jam", [this] { toggleJam(); },
         [this] { return session.getKomitesService() != nullptr && ! session.isPlaying(); },
         [this] {
             auto* service = session.getKomitesService();
             return service != nullptr && service->isJam();
         });
    bind("kantus.komites.sound",
         [this] {
             if (auto* track = getSelectedTrack();
                 track != nullptr && komites::KomitesController::isPlayerTrack(*track))
                 openSoundWindow(*track);
         },
         [this] {
             auto* track = getSelectedTrack();
             return track != nullptr && komites::KomitesController::isPlayerTrack(*track);
         });
    bind("kantus.komites.vary",
         [this] {
             if (auto* track = getSelectedTrack();
                 track != nullptr && komites::KomitesController::isPlayerTrack(*track))
                 varyPlayer(*track);
         },
         [this] {
             auto* track = getSelectedTrack();
             return track != nullptr && komites::KomitesController::isPlayerTrack(*track);
         });
    bind("kantus.audio.setDevice", [this] { openAudioMidiSettings(); });
    bind("kantus.audio.setSampleRate", [this] { openAudioMidiSettings(); });
    bind("kantus.audio.setBufferSize", [this] { openAudioMidiSettings(); });

    // Help
    bind("kantus.help.keyCommands", [this] { showKeyCommandsWindow(); });
    bind("kantus.help.keyboardShortcuts", [this] { showKeyboardShortcutsWindow(); });
    bind("kantus.help.about", [this] { showAboutWindow(); });
}

void MainComponent::loadSavedKeyMappings()
{
    // J-02: restore saved key remaps once every command is registered and bound. The
    // application calls this on startup; self-tests construct the view without it, so
    // their default-key assertions never depend on the developer's settings file.
    if (const auto stored = UserSettingsStore::readChildCopy(ui_settings::file(), "KEY_MAPPINGS");
        stored != nullptr)
    {
        auto object = std::make_unique<juce::DynamicObject>();

        for (auto* entry : stored->getChildIterator())
            if (entry->hasTagName("MAPPING"))
                object->setProperty(entry->getStringAttribute("command"),
                                    entry->getStringAttribute("key"));

        commandRegistry.importKeyMappings(juce::var(object.release()));
    }
}

void MainComponent::showPatternEditor(te::Clip* wanted)
{
    if (wanted == nullptr && arrangeView != nullptr)
        for (auto* clip : arrangeView->getSelectedClipsSnapshot())
            if (clip != nullptr && PatternRegion::isPatternClip(*clip)) {
                wanted = clip;
                break;
            }

    // With none selected: the selected track's one at the playhead or its only one, else the only
    // one at the playhead, else the only one in the song.
    if (wanted == nullptr && patternEditorWindow == nullptr) {
        const auto playhead = session.getEdit().getTransport().getPosition();
        const auto* selected = getTrackAt(selectedTrackIndex);
        juce::Array<te::Clip*> here, all, atPlayhead;
        for (auto* track : te::getAudioTracks(session.getEdit()))
            for (auto* clip : track->getClips())
                if (clip != nullptr && PatternRegion::isPatternClip(*clip)) {
                    const bool playsNow = clip->getEditTimeRange().contains(playhead);
                    all.add(clip);
                    if (playsNow)
                        atPlayhead.add(clip);
                    if (track == selected) {
                        here.add(clip);
                        if (playsNow)
                            wanted = clip;
                    }
                }
        for (const auto* group : { &here, &atPlayhead, &all })
            if (wanted == nullptr && group->size() == 1)
                wanted = group->getFirst();
    }

    if (wanted == nullptr || ! PatternRegion::isPatternClip(*wanted)) {
        if (patternEditorWindow != nullptr)
            patternEditorWindow->toFront(true);
        else
            showNotice("Select a pattern first, or choose Track > New Pattern.");
        return;
    }

    const auto clipId = wanted->itemID.toString();
    if (patternEditorWindow != nullptr) {
        if (auto* open = dynamic_cast<PatternEditor*>(patternEditorWindow->getContentComponent());
            open != nullptr && open->getClipId() == clipId) {
            patternEditorWindow->toFront(true);
            return;
        }
        patternEditorWindow.reset();
    }

    auto* content = new PatternEditor(session, laf, clipId);
    const juce::Component::SafePointer<MainComponent> safeThis(this);
    const juce::Component::SafePointer<PatternEditor> safeContent(content);
    content->onSongChanged = [this] { refreshAfterCommand(); };
    content->onHear = [this](te::AudioTrack& track, int note, int velocity) { playNoteOnTrack(track, note, velocity); };
    content->onGone = [safeThis, safeContent] {
        // Another region may have its window here by now.
        if (safeThis != nullptr && safeContent != nullptr)
            safeThis->patternEditorWindow.reset();
    };
    content->onTurnIntoNotes = [this](const juce::String& id) {
        auto args = commands::makeObject();
        commands::setProp(args, "clipId", id);
        // It is the same part, so it keeps its name.
        if (const auto* region = te::findClipForID(session.getEdit(), te::EditItemID::fromString(id)))
            commands::setProp(args, "name", region->getName());
        CommandService service(session);
        const auto result = service.execute("kantus.pattern.toMidi", args, {}, std::nullopt, false, true);
        patternEditorWindow.reset();
        refreshAfterCommand();

        const auto newId = te::EditItemID::fromString(result.readback["clipId"].toString());
        if (auto* notes = dynamic_cast<te::MidiClip*>(te::findClipForID(session.getEdit(), newId))) {
            arrangeView->selectSingleClip(newId);
            showPianoRollFor(*notes);
        }
    };

    auto* track = wanted->getTrack();
    patternEditorWindow = openToolWindow(track != nullptr ? "Pattern on " + track->getName() : juce::String("Pattern"),
                                         content, [this] { patternEditorWindow.reset(); }, true);
    content->getGrid().grabKeyboardFocus();
}

void MainComponent::showPianoRollFor(te::MidiClip& clip)
{
    if (pianoRollView != nullptr)
        pianoRollView->setTargetClip(&clip);
    showBottomPane = true;
    activeBottomTab = BottomTab::editor;
    updatePaneButtonStates();
    resized();
    repaint();
}

void MainComponent::newPattern(te::AudioTrack* track, std::optional<double> wantedBeat)
{
    auto& edit = session.getEdit();
    auto& sequence = edit.tempoSequence;
    te::MidiClip* clip = nullptr;
    {
        undo::beginBatchTransaction(edit, "New Pattern");
        undo::BatchScope batch;
        const bool isNewTrack = track == nullptr;
        if (isNewTrack)
            track = PatternKit::addDrumTrack(session);
        if (track == nullptr)
            return;

        // At the bar of the playhead, or in the first place after it that is free.
        const double playhead = sequence.toBeats(edit.getTransport().getPosition()).inBeats();
        double start = wantedBeat.value_or(tempoGrid::beatForBarNumber(sequence, tempoGrid::barNumberForBeat(sequence, playhead)));
        double next = std::numeric_limits<double>::max();
        auto clips = track->getClips();
        std::sort(clips.begin(), clips.end(), [](const te::Clip* a, const te::Clip* b) { return a->getStartBeat() < b->getStartBeat(); });
        for (auto* other : clips) {
            const double from = other->getStartBeat().inBeats(), to = other->getEndBeat().inBeats();
            if (to <= start + 1.0e-6)
                continue;
            if (from <= start + 1.0e-6)
                start = to;
            else
                next = std::min(next, from);
        }

        const int bar = tempoGrid::barNumberForBeat(sequence, start + 1.0e-6);
        const double beatsPerBar = tempoGrid::beatForBarNumber(sequence, bar + 1) - tempoGrid::beatForBarNumber(sequence, bar);
        const double length = std::min(4.0 * beatsPerBar, next - start);

        auto pattern = PatternKit::playsDrums(*track) || isNewTrack ? PatternKit::drumRows(track) : PatternKit::keyRows(PatternKit::keyOf(edit));
        PatternKit::setBars(pattern, 1, beatsPerBar);
        clip = PatternRegion::createClip(edit, *track, start, length, "Pattern", pattern);
    }
    undo::beginUnnamedTransaction(edit);

    selectTrack(te::getAudioTracks(edit).indexOf(track));
    refreshAfterCommand();
    if (clip != nullptr) {
        arrangeView->selectSingleClip(clip->itemID);
        showPatternEditor(clip);
    }
}

void MainComponent::playNoteOnTrack(te::AudioTrack& track, int note, int velocity)
{
    track.playGuideNote(note, te::MidiChannel(1), velocity, true, false, true);

    const juce::Component::SafePointer<MainComponent> safeThis(this);
    juce::Timer::callAfterDelay(350, [safeThis, trackId = track.itemID] {
        if (safeThis == nullptr)
            return;
        if (auto* resolved = te::findAudioTrackForID(safeThis->session.getEdit(), trackId))
            resolved->turnOffGuideNotes();
    });
}

std::unique_ptr<juce::DialogWindow> MainComponent::openToolWindow(const juce::String& title,
                                                                 juce::Component* content,
                                                                 std::function<void()> onClosed,
                                                                 bool resizable)
{
    auto window = std::make_unique<ToolWindow>(title, NormaLookAndFeel::colour(laf.theme().surface_chrome),
                                               std::move(onClosed));
    window->setLookAndFeel(&laf);
    window->setContentOwned(content, true);
    window->addKeyListener(this);
    window->setResizable(resizable, false);
    window->centreAroundComponent(this, window->getWidth(), window->getHeight());
    // The tests make windows too, and nobody should see those.
    if (! headlessDialogMode)
        window->setVisible(true);
    applyKantusWindowChrome(*window, laf);
    return window;
}

void MainComponent::showKeyCommandsWindow()
{
    if (keyCommandsWindow != nullptr) {
        keyCommandsWindow->toFront(true);
        return;
    }

    auto* sheet = new KeyCommandsWindow(commandRegistry, ui_settings::file(), laf);
    sheet->onMappingsChanged = [this] {
        if (menuModel != nullptr)
            menuModel->refresh();
    };

    const int width = px(norma::core::space::s48 * 18.0f);
    const int height = px(norma::core::space::s48 * 12.0f);
    sheet->setSize(width, height);

    keyCommandsWindow = openToolWindow("Change shortcuts", sheet, [this] { keyCommandsWindow.reset(); }, true);
    keyCommandsWindow->removeKeyListener(this); // here a key is something to choose
}

void MainComponent::showKeyboardShortcutsWindow()
{
    if (shortcutsWindow != nullptr) {
        shortcutsWindow->toFront(true);
        return;
    }

    auto* sheet = new ShortcutSheetComponent(commandRegistry, laf);
    sheet->setLookAndFeel(&laf);
    sheet->onChangeKeys = [this] { showKeyCommandsWindow(); };

    shortcutsWindow = openToolWindow("Shortcuts", sheet, [this] { shortcutsWindow.reset(); }, true);
    sheet->focusSearch();
}

int MainComponent::getShortcutSheetRowCountForTest()
{
    ShortcutSheetComponent sheet(commandRegistry, laf);
    return sheet.getCommandRowCountForTest();
}

juce::String MainComponent::getShortcutSheetShortcutForTest(const juce::String& commandId)
{
    ShortcutSheetComponent sheet(commandRegistry, laf);
    return sheet.getShortcutTextForIdForTest(commandId);
}

void MainComponent::setToolWindowForTest(const juce::String& id, std::unique_ptr<juce::DialogWindow> window)
{
    if (id == "settings") settingsWindow = std::move(window);
    else if (id == "komitesSettings") komitesSettingsWindow = std::move(window);
    else if (id == "builtInPlugin") builtInPluginWindow = std::move(window);
    else if (id == "patternEditor") patternEditorWindow = std::move(window);
    else if (id == "keyCommands") keyCommandsWindow = std::move(window);
    else if (id == "shortcuts") shortcutsWindow = std::move(window);
    else if (id == "about") aboutWindow = std::move(window);
    else if (id == "customize") customizeWindow = std::move(window);
    else if (id == "essentials") essentialsWindow = std::move(window);
    else if (id == "audioEditor") audioEditorWindow = std::move(window);
    else if (id == "stemSeparation") stemSeparationWindow = std::move(window);
    else if (id == "humToBand") humToBandWindow = std::move(window);
    else if (id == "bounce") bounceWindow = std::move(window);
    else if (id == "finishSong") finishSongWindow = std::move(window);
    else if (id == "sound") soundWindow = std::move(window);
    else if (id == "pluginManager") pluginManagerWindow = std::move(window);
}

bool MainComponent::hasToolWindowForTest(const juce::String& id) const noexcept
{
    if (id == "settings") return settingsWindow != nullptr;
    if (id == "komitesSettings") return komitesSettingsWindow != nullptr;
    if (id == "builtInPlugin") return builtInPluginWindow != nullptr;
    if (id == "patternEditor") return patternEditorWindow != nullptr;
    if (id == "keyCommands") return keyCommandsWindow != nullptr;
    if (id == "shortcuts") return shortcutsWindow != nullptr;
    if (id == "about") return aboutWindow != nullptr;
    if (id == "customize") return customizeWindow != nullptr;
    if (id == "essentials") return essentialsWindow != nullptr;
    if (id == "audioEditor") return audioEditorWindow != nullptr;
    if (id == "stemSeparation") return stemSeparationWindow != nullptr;
    if (id == "humToBand") return humToBandWindow != nullptr;
    if (id == "bounce") return bounceWindow != nullptr;
    if (id == "finishSong") return finishSongWindow != nullptr;
    if (id == "sound") return soundWindow != nullptr;
    if (id == "pluginManager") return pluginManagerWindow != nullptr;
    return false;
}

void MainComponent::promptForMarkerRename(int markerId)
{
    auto* marker = MarkerController::findMarker(session.getEdit(), markerId);
    if (marker == nullptr)
        return;

    auto* window = new juce::AlertWindow("Rename marker", "What should this marker be called?",
                                         juce::MessageBoxIconType::NoIcon);
    window->addTextEditor("name", marker->getName(), "Name");
    window->addButton("Rename", 1, juce::KeyPress(juce::KeyPress::returnKey));
    window->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));

    juce::Component::SafePointer<MainComponent> safeThis(this);
    juce::Component::SafePointer<juce::AlertWindow> safeWindow(window);
    auto* field = window->getTextEditor("name");
    window->enterModalState(true, juce::ModalCallbackFunction::create(
        [safeThis, safeWindow, markerId](int result) {
            if (safeThis == nullptr || result != 1)
                return;
            auto args = std::make_unique<juce::DynamicObject>();
            args->setProperty("markerId", markerId);
            args->setProperty("name", safeWindow != nullptr ? safeWindow->getTextEditorContents("name")
                                                             : juce::String());
            const auto applied = MarkerController::applyCommand(safeThis->session, "kantus.marker.rename",
                                                                juce::var(args.release()));
            if (applied.ok)
                safeThis->refreshAfterCommand();
            else if (applied.message.isNotEmpty())
                safeThis->showNotice(applied.message);
        }), true);

    // The window gives the keyboard to its first button.
    if (field->isShowing())
        field->grabKeyboardFocus();
}

void MainComponent::showAboutWindow()
{
    if (aboutWindow != nullptr) {
        aboutWindow->toFront(true);
        return;
    }

    auto* about = new AboutKantusComponent(laf);
    about->setLookAndFeel(&laf);

    aboutWindow = openToolWindow("About Kantus", about, [this] { aboutWindow.reset(); });
}

void MainComponent::setupControls()
{
    auto configureButton = [this](juce::Button& btn, const juce::String& tooltip) {
        btn.setTooltip(tooltip);
        btn.setWantsKeyboardFocus(true);
        addAndMakeVisible(btn);
    };

    auto configureControlBarToggle = [&configureButton](juce::Button& btn, const juce::String& tooltip) {
        btn.setClickingTogglesState(true);
        configureButton(btn, tooltip);
    };

    configureControlBarToggle(libraryBtn, labelWithShortcut(commandRegistry, "Library", "kantus.view.toggleLibrary"));
    configureControlBarToggle(inspectorBtn, labelWithShortcut(commandRegistry, "Inspector", "kantus.view.toggleInspector"));
    configureControlBarToggle(mixerBtn, labelWithShortcut(commandRegistry, "Mixer", "kantus.view.toggleMixer"));
    configureControlBarToggle(editorBtn, labelWithShortcut(commandRegistry, "Piano Roll", "kantus.view.togglePianoRoll"));
    configureControlBarToggle(listEditorsBtn, "Events, markers, tempo and time signature as lists");
    libraryBtn.onClick = [this] { toggleLibraryPane(); };
    inspectorBtn.onClick = [this] { toggleInspectorPane(); };
    mixerBtn.onClick = [this] { toggleMixerPane(); };
    editorBtn.onClick = [this] { toggleEditorPane(); };
    listEditorsBtn.onClick = [this] {
        toggleRightPane();
        updatePaneButtonStates();
    };

    komitesPillBtn.setComponentID("kantus.komitesLive");
    komitesPillBtn.setTooltip("Magenta");
    komitesPillBtn.onClick = [this] {
        auto* service = session.getKomitesService();

        if (service == nullptr)
            return;

        const auto pill = komites::ui::pillFor(service->getStatus(), recentKomitesLateFrames);

        switch (pill.action) {
            case komites::ui::PillAction::start:
                service->ensureStarted();
                break;
            case komites::ui::PillAction::retry:
                service->retry();
                break;
            case komites::ui::PillAction::openSettings:
                openKomitesSettings();
                break;
            case komites::ui::PillAction::showStatus:
                showKomitesPillMenu();
                break;
            case komites::ui::PillAction::none:
                break;
        }

        updateKomitesPill();
    };
    addAndMakeVisible(komitesPillBtn);

    snapshotBtn.setComponentID("kantus.mixSnapshots");
    snapshotBtn.setTooltip("Save two mixes and compare them.");
    snapshotBtn.onClick = [this] {
        if (isPairOfMixes())
            switchMixes();
        else
            showSnapshotMenu();
    };
    addChildComponent(snapshotBtn);

    configureButton(rewindBtn, labelWithShortcut(commandRegistry, "Back one bar", "kantus.navigate.previousBar"));
    configureButton(forwardBtn, labelWithShortcut(commandRegistry, "Forward one bar", "kantus.navigate.nextBar"));
    configureButton(playBtn, labelWithShortcut(commandRegistry, "Play or stop", "kantus.transport.togglePlay"));
    configureButton(stopBtn, "Stop. Click again to go to the start");
    configureButton(recordBtn, labelWithShortcut(commandRegistry, "Record", "kantus.transport.toggleRecord"));
    configureButton(cycleBtn, labelWithShortcut(commandRegistry, "Cycle", "kantus.transport.toggleCycle"));
    configureButton(clickBtn, labelWithShortcut(commandRegistry, "Metronome", "kantus.transport.toggleMetronome"));
    configureButton(lowLatencyBtn, "Low latency: rests the slow plugins while you record");
    configureButton(replaceBtn, "Replace: new recordings replace what is under them");
    configureButton(punchBtn, "Autopunch: record only between the two Autopunch points");
    configureButton(countInBtn, "Count in before recording. Click to choose how long.");

    moreControlsBtn.setTooltip("More buttons");
    moreControlsBtn.setWantsKeyboardFocus(true);
    moreControlsBtn.onClick = [this] { showControlBarOverflowMenu(); };
    moreControlsBtn.addMouseListener(this, false);
    addChildComponent(moreControlsBtn);

    dockSplitter = std::make_unique<DockSplitter>(laf);
    dockSplitter->onDragStart = [this] { dockHeightAtDragStart = bottomPaneBounds.getHeight(); };
    dockSplitter->onDragTo = [this](int distance) {
        storeBottomDockHeight(juce::jmin(dockMaxHeight, dockHeightAtDragStart - distance));
    };
    dockSplitter->onNudge = [this](int dividerDeltaY) { moveDockSplitter(dividerDeltaY); };
    addChildComponent(*dockSplitter);

    playBtn.setActiveIcon(KantusIcon::pause);

    rewindBtn.onClick = [this] {
        commandRegistry.invoke("kantus.navigate.previousBar");
        syncFromSession();
    };
    forwardBtn.onClick = [this] {
        commandRegistry.invoke("kantus.navigate.nextBar");
        syncFromSession();
    };
    playBtn.onClick = [this] {
        session.togglePlay();
        syncFromSession();
    };
    stopBtn.onClick = [this] {
        session.stop();
        syncFromSession();
    };
    recordBtn.onClick = [this] {
        session.toggleRecord(selectedTrackIndex);
        syncFromSession();
    };
    cycleBtn.onClick = [this] { toggleCycle(); };
    clickBtn.onClick = [this] {
        session.toggleMetronome();
        syncFromSession();
    };
    clickBtn.addMouseListener(this, false);
    lowLatencyBtn.onClick = [this] {
        session.toggleLowLatencyMode();
        syncFromSession();
    };

    tunerBtn.setTooltip("Tuner");
    tunerBtn.setWantsKeyboardFocus(true);
    tunerBtn.onClick = [this] { commandRegistry.invoke("kantus.view.toggleTuner"); };
    addChildComponent(tunerBtn);
    tunerBtn.addMouseListener(this, false);

    for (auto* btn : { &replaceBtn, &punchBtn, &countInBtn })
        btn->setClickingTogglesState(false);

    // Right-click anywhere on the bar, buttons included, opens the Customize menu as in Logic.
    for (juce::Component* c : std::initializer_list<juce::Component*> {
             &libraryBtn, &inspectorBtn, &mixerBtn, &editorBtn, &rewindBtn, &forwardBtn, &playBtn, &stopBtn,
             &recordBtn, &cycleBtn, &lowLatencyBtn, &replaceBtn, &punchBtn, &countInBtn,
             &masterVolumeSlider, &listEditorsBtn })
        c->addMouseListener(this, false);

    replaceBtn.onClick = [this] {
        commandRegistry.invoke("kantus.record.toggleReplace");
        syncFromSession();
    };
    punchBtn.onClick = [this] {
        commandRegistry.invoke("kantus.punch.toggle");
        syncFromSession();
    };
    countInBtn.onClick = [this] {
        commandRegistry.invoke("kantus.record.toggleCountIn");
        syncFromSession();
    };

    masterVolumeSlider.setRange(0.0, 1.0, 0.001);
    masterVolumeSlider.setDoubleClickReturnValue(true, static_cast<double>(te::decibelsToVolumeFaderPosition(0.0f)));
    masterVolumeSlider.setWantsKeyboardFocus(true);
    updateMasterVolumeTooltip();
    masterVolumeSlider.onDragStart = [this] {
        // One undo step for the whole drag.
        session.getEdit().getUndoManager().beginNewTransaction("Set Master Volume");
        masterVolumeGestureOpen = true;
    };
    masterVolumeSlider.onValueChange = [this] {
        if (masterVolumeGestureOpen) {
            session.getProjectController().setMasterVolumeNormalized(static_cast<float>(masterVolumeSlider.getValue()));
        } else {
            // A change without a drag is its own undo step.
            session.getEdit().getUndoManager().beginNewTransaction("Set Master Volume");
            session.getProjectController().setMasterVolumeNormalized(static_cast<float>(masterVolumeSlider.getValue()));
            refreshAfterCommand();
        }
        updateMasterVolumeTooltip();
    };
    masterVolumeSlider.onDragEnd = [this] {
        masterVolumeGestureOpen = false;
        syncFromSession();
    };
    addAndMakeVisible(masterVolumeSlider);

    outputMeter = std::make_unique<ControlBarOutputMeter>(session, laf);
    outputMeter->addMouseListener(this, false);
    addChildComponent(*outputMeter);

    // Footer Sound & Plugin Library Manager link button
    scanVst3Btn.setButtonText("Get more sounds...");
    scanVst3Btn.setWantsKeyboardFocus(true);
    scanVst3Btn.setTooltip("Get free sounds and plugins for Kantus");
    scanVst3Btn.onClick = [this] { commandRegistry.invoke("kantus.help.essentials"); };
    addChildComponent(scanVst3Btn);

    // Real library search field. The painted well and magnifier stay behind it.
    // Holds keyboard focus while the Library list is in use, so Up, Down and Return reach the rows.
    libraryKeyTarget.setWantsKeyboardFocus(true);
    libraryKeyTarget.setInterceptsMouseClicks(false, false);
    libraryKeyTarget.onKeyPressed = [this](const juce::KeyPress& key) { return handleLibraryListKey(key); };
    addChildComponent(libraryKeyTarget);

    librarySearch.setWantsKeyboardFocus(true);
    librarySearch.setTooltip(labelWithShortcut(commandRegistry, "Find a sound by name", "kantus.view.searchLibrary"));
    librarySearch.setFont(laf.makeFont(norma::core::text::body));
    librarySearch.setJustification(juce::Justification::centredLeft);
    librarySearch.onTextChange = [this] {
        cancelLibraryArrowLoad();
        libraryScrollOffset = 0;
        if (librarySf2BrowserActive)
            updateLibrarySf2Filter();
        else
            updateLibraryFilter();
    };
    librarySearch.onEscapeKey = [this] {
        if (librarySearch.getText().isNotEmpty()) {
            librarySearch.clear();
            if (librarySf2BrowserActive)
                updateLibrarySf2Filter();
            else
                updateLibraryFilter();
        } else if (librarySf2BrowserActive) {
            closeLibrarySf2Browser();
        }
    };
    addChildComponent(librarySearch);

    clearSearchBtn.setWantsKeyboardFocus(true);
    clearSearchBtn.setTooltip("Show every sound again");
    clearSearchBtn.onClick = [this] {
        commandRegistry.invoke("kantus.view.clearLibrarySearch");
        librarySearch.grabKeyboardFocus();
    };
    addChildComponent(clearSearchBtn);

    libraryViewBox.addItemList({ "Instruments", "Effects", "Loops", "All" }, 1);
    libraryViewBox.setSelectedId(4, juce::dontSendNotification);
    libraryViewBox.setTooltip("Library view");
    libraryViewBox.onChange = [this] {
        if (librarySf2BrowserActive)
            closeLibrarySf2Browser();
        const int id = libraryViewBox.getSelectedId();
        libraryView = id == 1 ? LibraryManifest::LibraryView::instruments
                      : id == 2 ? LibraryManifest::LibraryView::effects
                      : id == 3 ? LibraryManifest::LibraryView::loops
                                : LibraryManifest::LibraryView::all;
        libraryCategory = "All";
        libraryScrollOffset = 0;
        refreshLibraryCategories();
        updateLibraryFilter();
    };
    addChildComponent(libraryViewBox);

    libraryLinkToggle.setTooltip("Show the sounds that fit the selected track");
    libraryLinkToggle.setToggleState(libraryLinkToSelection, juce::dontSendNotification);
    libraryLinkToggle.onClick = [this] {
        libraryLinkToSelection = libraryLinkToggle.getToggleState();
        if (libraryLinkToSelection && !librarySf2BrowserActive)
            updateLibraryViewForSelection();
    };
    addChildComponent(libraryLinkToggle);

    libraryCategoryBox.setTooltip("Kind of sound");
    libraryCategoryBox.onChange = [this] {
        libraryScrollOffset = 0;
        if (librarySf2BrowserActive) {
            librarySf2Category = libraryCategoryBox.getText();
            updateLibrarySf2Filter();
        } else {
            libraryCategory = libraryCategoryBox.getText();
            updateLibraryFilter();
        }
    };
    addChildComponent(libraryCategoryBox);
    refreshLibraryCategories();

    libraryPreviewBtn.setWantsKeyboardFocus(true);
    libraryPreviewBtn.setTooltip("Load the selected sound on the selected track and play a note.");
    libraryPreviewBtn.onClick = [this] { previewSelectedLibraryRow(); };
    addChildComponent(libraryPreviewBtn);

    updateLibraryFilter();

    // Bottom pane header controls (unified single-bar segmented tabs)
    bottomMixerTabBtn.setButtonText(labelWithShortcut(commandRegistry, "Mixer", "kantus.view.toggleMixer"));
    bottomMixerTabBtn.setWantsKeyboardFocus(true);
    bottomEditorTabBtn.setWantsKeyboardFocus(true);
    bottomEditorTabBtn.setButtonText(labelWithShortcut(commandRegistry, "Piano Roll", "kantus.view.togglePianoRoll"));
    bottomJamTabBtn.setButtonText("Jam");
    bottomSectionsTabBtn.setButtonText("Sections");
    for (auto* btn : { &bottomMixerTabBtn, &bottomEditorTabBtn, &bottomPlayerTabBtn, &bottomJamTabBtn,
                       &bottomSectionsTabBtn, &bottomAudioTabBtn }) {
        btn->setWantsKeyboardFocus(true);
        addChildComponent(btn);
    }
    bottomMixerTabBtn.setConnectedEdges(juce::Button::ConnectedOnRight);
    bottomEditorTabBtn.setConnectedEdges(juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
    bottomPlayerTabBtn.setConnectedEdges(juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
    bottomJamTabBtn.setConnectedEdges(juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
    bottomSectionsTabBtn.setConnectedEdges(juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
    bottomAudioTabBtn.setConnectedEdges(juce::Button::ConnectedOnLeft);

    bottomMixerTabBtn.onClick = [this] {
        activeBottomTab = BottomTab::mixer;
        updatePaneButtonStates();
        resized();
        repaint();
    };
    bottomEditorTabBtn.onClick = [this] {
        activeBottomTab = BottomTab::editor;
        updatePaneButtonStates();
        resized();
        repaint();
    };
    bottomPlayerTabBtn.onClick = [this] {
        if (auto* track = getSelectedTrack();
            track != nullptr && komites::KomitesController::isPlayerTrack(*track))
            openKomitesPlayerEditor(*track);
    };
    bottomJamTabBtn.onClick = [this] {
        if (!jamTabActive) {
            toggleJam();
            return;
        }

        activeBottomTab = BottomTab::jam;
        updatePaneButtonStates();
        resized();
        repaint();
    };
    bottomSectionsTabBtn.onClick = [this] {
        openSectionsTab(arrangeView != nullptr ? arrangeView->getSelectedSectionId() : 0);
    };
    bottomAudioTabBtn.onClick = [this] {
        if (dockedAudioView == nullptr || !dockedAudioView->isAudioRegion()) {
            te::WaveAudioClip* foundAudio = nullptr;
            if (auto* tr = getSelectedTrack()) {
                for (auto* c : tr->getClips()) {
                    if (auto* ac = dynamic_cast<te::WaveAudioClip*>(c)) {
                        foundAudio = ac;
                        break;
                    }
                }
            }
            if (foundAudio != nullptr)
                openAudioEditor(foundAudio);
        }
        activeBottomTab = BottomTab::audioTrack;
        updatePaneButtonStates();
        resized();
        repaint();
    };


    dockedJamViewport.setScrollBarsShown(true, false);
    addChildComponent(dockedJamViewport);

    dockedSectionsViewport.setScrollBarsShown(true, false);
    addChildComponent(dockedSectionsViewport);
}

void MainComponent::setupSubViews()
{
    auto& edit = session.getEdit();
    auto& host = session.getPluginHostManager();
    auto& controller = session.getProjectController();

    // Arrange Timeline View
    arrangeView = std::make_unique<ArrangeTimelineComponent>(edit, controller, laf);
    arrangeView->setAudioSession(&session);
    arrangeView->setShortcutTextProvider([this](const juce::String& id) { return commandRegistry.shortcutText(id); });
    arrangeView->onNotice = [this](const juce::String& message) { showNotice(message); };
    arrangeView->onRehearseSection = [this](int markerId) { startRehearsalForMarker(markerId); };
    arrangeView->onPlayFrom = [this](double beat) { playFrom(beat); };
    arrangeView->onSectionSelected = [this](int markerId) {
        if (dockedSectionBandView != nullptr)
            dockedSectionBandView->setSelectedSection(markerId);
    };
    arrangeView->onShowBandForSection = [this](int markerId) { openSectionsTab(markerId); };
    arrangeView->onNewTracksRequested = [this] { openNewTracksSheet(); };
    arrangeView->setKomitesController(session.getKomitesController());
    arrangeView->onKomitesPlayerHeaderDoubleClicked = [this](te::AudioTrack& track) {
        openKomitesPlayerEditor(track);
    };
    arrangeView->onTrackSelected = [this](int trackIdx) {
        selectTrack(trackIdx);
    };
    arrangeView->onClipDoubleClicked = [this](te::Clip* clip) {
        if (auto* midiClip = dynamic_cast<te::MidiClip*>(clip)) {
            if (PatternRegion::isPatternClip(*midiClip))
                showPatternEditor(midiClip);
            else
                showPianoRollFor(*midiClip);
            return;
        }
        if (auto* audioClip = dynamic_cast<te::WaveAudioClip*>(clip))
            openAudioEditor(audioClip);
    };
    arrangeView->onNewPatternRequested = [this](te::AudioTrack& track, double beat) { newPattern(&track, beat); };
    arrangeView->onEditChanged = [this] {
        syncFromSession();
        updateWindowTitle();
    };
    arrangeView->onCycleToggleRequested = [this] { toggleCycle(); };
    arrangeView->onCycleRangeChanged = [this](double startBeat, double endBeat, std::optional<bool> enabled) {
        auto args = std::make_unique<juce::DynamicObject>();
        args->setProperty("startBeat", startBeat);
        args->setProperty("endBeat", endBeat);
        if (enabled.has_value())
            args->setProperty("enabled", *enabled);
        if (const auto result = CycleController::applyCommand(session, "kantus.cycle.setRange", juce::var(args.release()));
            result.errorCode == "recording")
            showNotice(result.message);
        syncFromSession();
    };
    arrangeView->onPunchRangeChanged = [this](double startBeat,
                                              double endBeat,
                                              std::optional<bool> enabled) {
        auto& edit = session.getEdit();
        PunchController::setRange(edit, &session.getSessionSafety(), startBeat, endBeat);

        if (enabled.has_value())
            PunchController::setEnabled(edit, &session.getSessionSafety(), *enabled);

        syncFromSession();
    };
    arrangeView->onTakeSelectRequested = [this](int trackIdx, const juce::String& folderId, int takeIndex) {
        auto args = std::make_unique<juce::DynamicObject>();
        args->setProperty("trackIndex", trackIdx);
        args->setProperty("folderId", folderId);
        args->setProperty("takeIndex", takeIndex);
        const auto result = TakeController::applyCommand(session, "kantus.take.selectActive", juce::var(args.release()));
        if (result.ok)
            refreshAfterCommand();
    };
    arrangeView->onTakeFolderExpandRequested = [this](int trackIdx, const juce::String& folderId, bool expanded) {
        auto args = std::make_unique<juce::DynamicObject>();
        args->setProperty("trackIndex", trackIdx);
        args->setProperty("folderId", folderId);
        args->setProperty("expanded", expanded);
        const auto result = TakeController::applyCommand(session, "kantus.take.toggleExpand", juce::var(args.release()));
        if (result.ok)
            refreshAfterCommand();
    };
    arrangeView->onTakeFolderFlattenRequested = [this](int trackIdx, const juce::String& folderId) {
        auto args = std::make_unique<juce::DynamicObject>();
        args->setProperty("trackIndex", trackIdx);
        args->setProperty("folderId", folderId);
        const auto result = TakeController::applyCommand(session, "kantus.take.flatten", juce::var(args.release()));
        if (result.ok)
            refreshAfterCommand();
    };
    arrangeView->onAudioToMidiRequested = [this](te::WaveAudioClip* clip, AudioToMidiMode mode) {
        openRecordingWindow(clip, true, mode);
    };
    arrangeView->onSongSketchRequested = [this](te::WaveAudioClip* clip) { openSongSketchWindow(clip); };
    arrangeView->onGeneratedAudioRequested = [this](te::Clip* clip) {
        if (const auto parts = getSelectedParts(); clip != nullptr && parts.contains(clip->itemID))
            openPlayPartsWindow(parts);
        else
            openRecordingWindow(clip, false);
    };
    arrangeView->onWritePartRequested = [this](te::AudioTrack& track, const komites::PartWriter::Place& place) {
        writePart(track, place);
    };
    arrangeView->onFreezeRequested = [this](te::AudioTrack& track, bool freeze) {
        if (freeze)
            freezeTrackInBackground(track);
        else
            unfreezeTrack(track);
    };
    addAndMakeVisible(*arrangeView);

    rightPane = std::make_unique<RightPaneHost>(edit, controller, laf);
    rightPane->setDocumentRevisionProvider([this] { return session.getDocumentRevision(); });

    agentBridge = std::make_unique<AgentBridgeClient>();
    composerView = std::make_unique<ComposerComponent>(*agentBridge, laf);
    composerView->onCloseRequested = [this] { closeComposerPane(); };
    composerView->onModeChanged = [this](ComposerComponent::Mode mode) {
        noteComposerMode(static_cast<int>(mode));
        updateAurisState();
    };
    composerView->onEntityPillClicked = [this](const juce::String& target) {
        if (arrangeView != nullptr)
            arrangeView->highlightTargetForAgent(target);
    };
    composerView->onResolveContext = [this](const juce::String& kind) -> ComposerComponent::ResolvedContext {
        auto& currentEdit = session.getEdit();
        auto& tempo = currentEdit.tempoSequence;
        const int numBeats = juce::jmax(1, tempo.getTimeSigAt(tracktion::TimePosition::fromSeconds(0.0)).numerator.get());

        const auto beatToBar1 = [numBeats](double beats) {
            return juce::jmax(1, static_cast<int>(std::floor(beats / static_cast<double>(numBeats))) + 1);
        };

        if (kind == "selected_regions") {
            const auto selected = arrangeView != nullptr ? arrangeView->getSelectedClipsSnapshot()
                                                         : juce::Array<te::Clip*>{};
            if (selected.isEmpty())
                return { "Selection (nothing selected)", "Selected regions: none." };

            int minBar = 999999;
            int maxBar = 1;
            juce::StringArray lines;

            for (int i = 0; i < selected.size(); ++i) {
                auto* clip = selected[i];
                if (clip == nullptr)
                    continue;

                const double startBeat = tempo.toBeats(clip->getPosition().getStart()).inBeats();
                const double endBeat = tempo.toBeats(clip->getPosition().getEnd()).inBeats();
                const int startBar = beatToBar1(startBeat);
                const int endBar = juce::jmax(startBar, beatToBar1(juce::jmax(startBeat, endBeat - 0.001)));
                minBar = juce::jmin(minBar, startBar);
                maxBar = juce::jmax(maxBar, endBar);

                if (lines.size() < 6) {
                    const auto trackName = clip->getTrack() != nullptr ? clip->getTrack()->getName() : juce::String("Track");
                    lines.add(trackName + " / " + clip->getName() + " (Bars "
                              + juce::String(startBar) + "-" + juce::String(endBar) + ", clip id "
                              + clip->itemID.toString() + ")");
                }
            }

            const juce::String chip = selected.size() == 1 && selected.getFirst() != nullptr
                                          ? selected.getFirst()->getName() + " (Bars " + juce::String(minBar) + "-" + juce::String(maxBar) + ")"
                                          : juce::String(selected.size()) + " regions (Bars " + juce::String(minBar) + "-" + juce::String(maxBar) + ")";
            return { chip, "Selected regions: " + lines.joinIntoString("; ") };
        }

        if (kind == "cycle_range") {
            auto& transport = currentEdit.getTransport();
            const auto loop = transport.getLoopRange();
            const double startBeat = tempo.toBeats(loop.getStart()).inBeats();
            const double endBeat = tempo.toBeats(loop.getEnd()).inBeats();
            const int startBar = beatToBar1(startBeat);
            const int endBar = juce::jmax(startBar, beatToBar1(juce::jmax(startBeat, endBeat - 0.001)));
            const bool looping = transport.looping.get();
            const juce::String chip = looping
                                          ? "Cycle Bars " + juce::String(startBar) + "-" + juce::String(endBar)
                                          : "Cycle (off)";
            const juce::String payload = "Cycle range: " + juce::String(looping ? "active" : "inactive")
                                         + ", Bars " + juce::String(startBar) + "-" + juce::String(endBar)
                                         + " (beats " + juce::String(startBeat, 1) + " to " + juce::String(endBeat, 1) + ")";
            return { chip, payload };
        }

        if (kind == "open_comments") {
            CommentStore store(currentEdit, CommentStore::pathForSession(session));
            store.load();
            const auto open = store.list("open");
            if (open.empty())
                return { "Comments (0 open)", "Open comments: none." };

            juce::StringArray lines;
            for (const auto& c : open) {
                if (lines.size() >= 6)
                    break;

                const int bar = beatToBar1(c.anchor.startBeat);
                lines.add("Bar " + juce::String(bar) + " [" + c.author + "]: " + c.body.substring(0, 72));
            }

            return { "Open comments (" + juce::String(static_cast<int>(open.size())) + ")",
                     "Open comments (" + juce::String(static_cast<int>(open.size())) + "): " + lines.joinIntoString(" | ") };
        }

        const auto tracks = te::getAudioTracks(currentEdit);
        const double bpm = tempo.getBpmAt(tracktion::TimePosition::fromSeconds(0.0));
        const int sigDen = tempo.getTimeSigAt(tracktion::TimePosition::fromSeconds(0.0)).denominator.get();
        const int playBar = beatToBar1(tempo.toBeats(currentEdit.getTransport().getPosition()).inBeats());
        const auto rev = CommandService(session).getRevision();
        juce::StringArray trackNames;
        for (auto* tr : tracks)
            if (tr != nullptr && trackNames.size() < 8)
                trackNames.add(tr->getName());

        const juce::String chip = "Session (" + juce::String(tracks.size()) + " tracks)";
        const juce::String payload = "Session summary: rev " + juce::String(rev)
                                     + ", " + juce::String(bpm, 1) + " BPM, "
                                     + juce::String(numBeats) + "/" + juce::String(sigDen)
                                     + ", playhead Bar " + juce::String(playBar)
                                     + ", tracks: " + trackNames.joinIntoString(", ");
        return { chip, payload };
    };
    rightPane->setComposerComponent(composerView.get());

    agentBridge->setToolHandler([this](const juce::String& op, const juce::var& args) {
        if (composerView != nullptr && composerView->getMode() == ComposerComponent::Mode::stopped)
            return makeBridgeReply("rejected.mode", "studio_stopped", "Auris is stopped.");

        if (op == "capabilities.writeOverview")
            return writeOverviewCapability(CapabilityExporter::defaultRoot(), args);

        // Kantus is the authority: a remote packet never writes while the pane is in RO or STOP.
        const bool readOnlyOp = AgentBridgeClient::isReadOnlyBridgeOp(op);

        if (! readOnlyOp && composerView != nullptr
            && composerView->getMode() != ComposerComponent::Mode::readWrite) {
            composerView->notifyWriteBlockedInReadOnly(op);
            return makeBridgeReply("rejected.mode", "read_only", "Auris may only look and answer.");
        }

        if (const auto words = auris_words::activityFor(op); words.isNotEmpty() && words != aurisActivity) {
            aurisActivity = words;
            updateAurisState();
        }

        auto resultVar = readOnlyOp || aurisWork == nullptr
                             ? CommandService(session).execute(op, args, "agent").toVar()
                             : aurisWork->run(op, args);
        if (op == "ui.screenshot" || op == "analysis.renderEvidence")
            attachEvidencePngs(resultVar, op);
        return resultVar;
    });

    agentBridge->setCapabilitiesDirectory(CapabilityExporter::defaultRoot());
    if (! session.isHeadlessSession()) {
        if (const auto config = AgentBridgeConfig::load(); config.enabled)
            agentBridge->connect(config);
    }

    rightPane->onNotice = [this](const juce::String& message) { showNotice(message); };
    rightPane->getSelectedClips = [this] {
        return arrangeView != nullptr ? arrangeView->getSelectedClipsSnapshot()
                                      : juce::Array<te::Clip*>{};
    };
    rightPane->getShownNotes = [this] { return pianoRollView != nullptr ? pianoRollView->getTargetClip() : nullptr; };
    rightPane->onStateChanged = [this](RightPaneHost::Pane, int) {
        updatePaneButtonStates();
        resized();
        repaint();
    };
    rightPane->onJumpToComment = [this](double startBeat, const juce::String& clipId) {
        if (arrangeView != nullptr)
            arrangeView->revealCommentAnchor(startBeat, clipId);
    };
    if (auto* knobs = rightPane->getSmartControlsPanel())
        knobs->onStatus = [this](const juce::String& text) { showNotice(text); };
    rightPane->onCommentsChanged = [this] {
        if (arrangeView != nullptr)
            arrangeView->refreshComments();
    };

    if (auto* notes = rightPane->getNotesPane()) {
        notes->setAnchorProvider([this]() -> CommentStore::Anchor {
            auto& currentEdit = session.getEdit();
            CommentStore::Anchor anchor;
            anchor.kind = "timeline";
            auto& transport = currentEdit.getTransport();
            anchor.startBeat = currentEdit.tempoSequence.toBeats(transport.getPosition()).inBeats();
            anchor.endBeat = anchor.startBeat;

            if (arrangeView != nullptr) {
                const auto selected = arrangeView->getSelectedClipsSnapshot();

                if (! selected.isEmpty()) {
                    if (auto* clip = selected.getFirst()) {
                        anchor.clipId = clip->itemID.toString();
                        anchor.startBeat = currentEdit.tempoSequence.toBeats(clip->getPosition().getStart()).inBeats();
                        anchor.endBeat = currentEdit.tempoSequence.toBeats(clip->getPosition().getEnd()).inBeats();

                        if (auto* track = clip->getTrack())
                            anchor.trackId = track->itemID.toString();

                        if (auto* midi = dynamic_cast<te::MidiClip*>(clip)) {
                            auto& sequence = midi->getSequence();

                            for (auto* note : sequence.getNotes()) {
                                if (note == nullptr)
                                    continue;

                                anchor.noteTuples.push_back({
                                    juce::roundToInt(note->getStartBeat().inBeats() * 960.0),
                                    juce::roundToInt(note->getLengthBeats().inBeats() * 960.0),
                                    note->getNoteNumber()
                                });
                            }

                            anchor.kind = anchor.noteTuples.empty() ? "clip" : "notes";
                        } else {
                            anchor.kind = "clip";
                        }

                        return anchor;
                    }
                }

                if (transport.looping.get()) {
                    const auto loop = transport.getLoopRange();
                    anchor.startBeat = currentEdit.tempoSequence.toBeats(loop.getStart()).inBeats();
                    anchor.endBeat = currentEdit.tempoSequence.toBeats(loop.getEnd()).inBeats();
                }
            }

            if (auto* track = getTrackAt(selectedTrackIndex))
                anchor.trackId = track->itemID.toString();

            return anchor;
        });
    }

    if (arrangeView != nullptr)
        arrangeView->onCommentPinClicked = [this](const juce::String& commentId) {
            if (rightPane != nullptr)
                rightPane->showComment(commentId);
        };

    addChildComponent(*rightPane);

    // Inspector Dual Channel Strips (Selected Track + Stereo Out)
    inspectorTrackStrip = std::make_unique<ChannelStripComponent>(edit, host, controller, laf, false);
    inspectorTrackStrip->onNotice = [this](const juce::String& message) { showNotice(message); };
    inspectorTrackStrip->setTrack(getTrackAt(selectedTrackIndex));
    inspectorTrackStrip->setSelected(true);
    inspectorTrackStrip->onOpenPluginEditor = [this](te::Plugin& plugin) {
        openPluginEditor(plugin);
    };
    inspectorTrackStrip->onTrackValueChanged = [this] {
        if (mixerView != nullptr)
            mixerView->syncControlValuesFromEdit();
        if (arrangeView != nullptr)
            arrangeView->syncTrackControlsFromEdit();
        updateWindowTitle();
    };
    inspectorTrackStrip->onTrackStateChanged = [this] {
        if (arrangeView != nullptr)
            arrangeView->refreshFromEdit();
        if (mixerView != nullptr)
            mixerView->refreshTracks();
        syncFromSession();
    };
    addAndMakeVisible(*inspectorTrackStrip);

    inspectorMasterStrip = std::make_unique<ChannelStripComponent>(edit, host, controller, laf, true);
    inspectorMasterStrip->onNotice = [this](const juce::String& message) { showNotice(message); };
    inspectorMasterStrip->onOpenMaster = [this] { commandRegistry.invoke("kantus.mix.finishSong"); };
    inspectorMasterStrip->onOpenPluginEditor = [this](te::Plugin& plugin) {
        openPluginEditor(plugin);
    };
    inspectorMasterStrip->onTrackValueChanged = [this] {
        if (mixerView != nullptr)
            mixerView->syncControlValuesFromEdit();
        updateWindowTitle();
    };
    inspectorMasterStrip->onTrackStateChanged = [this] {
        if (mixerView != nullptr)
            mixerView->refreshTracks();
        syncFromSession();
    };
    addAndMakeVisible(*inspectorMasterStrip);

    // Region inspector card: the parameters of the selected arrange regions.
    regionInspector = std::make_unique<RegionInspectorComponent>(session, laf, [this] {
        session.notifySessionMutated();
        updateWindowTitle();
        if (arrangeView != nullptr)
            arrangeView->repaint();
    });
    regionInspector->onNotice = [this](const juce::String& message) { showNotice(message); };
    addChildComponent(*regionInspector);

    // Docked / Pop-out Mixer View
    mixerView = std::make_unique<MixerViewComponent>(edit, host, controller, laf);
    mixerView->onNotice = [this](const juce::String& message) { showNotice(message); };
    mixerView->onOpenMaster = [this] { commandRegistry.invoke("kantus.mix.finishSong"); };
    mixerView->setShortcutTextProvider([this](const juce::String& id) { return commandRegistry.shortcutText(id); });
    mixerView->setTrackSelectedCallback([this](int trackIdx) {
        selectTrack(trackIdx);
    });
    mixerView->setOpenPluginEditorCallback([this](te::Plugin& plugin) {
        openPluginEditor(plugin);
    });
    mixerView->setPopOutCallback([this] {
        popOutMixerWindow();
    });
    addChildComponent(*mixerView);

    session.onProblem = [safeThis = juce::Component::SafePointer<MainComponent>(this)](const juce::String& message) {
        if (safeThis != nullptr)
            safeThis->showNotice(message);
    };
    session.getProjectController().onWaitsForRecording = [safeThis = juce::Component::SafePointer<MainComponent>(this)] {
        if (safeThis != nullptr)
            safeThis->showNotice("Stop recording first.");
    };

    // Docked / Pop-out Piano Roll View
    pianoRollView = std::make_unique<PianoRollComponent>(edit, laf);
    pianoRollView->setProjectController(&session.getProjectController());
    pianoRollView->onNotesChanged = [this] { refreshAfterCommand(); };
    pianoRollView->setShortcutTextProvider([this](const juce::String& id) { return commandRegistry.shortcutText(id); });
    pianoRollView->setPopOutCallback([this] {
        popOutPianoRollWindow();
    });
    pianoRollView->setPreviewNoteCallback([this](int midiNote, int velocity) {
        if (auto* t = getTrackAt(selectedTrackIndex)) {
            if (velocity > 0)
                t->playGuideNote(midiNote, te::MidiChannel(1), velocity, true, false, true);
            else
                t->turnOffGuideNotes();
        }
    });
    addChildComponent(*pianoRollView);

    updatePaneButtonStates();
}

void MainComponent::selectTrack(int trackIndex)
{
    const auto tracks = te::getAudioTracks(session.getEdit());
    if (tracks.isEmpty())
        return;

    selectedTrackIndex = std::clamp(trackIndex, 0, tracks.size() - 1);
    auto* track = tracks.getUnchecked(selectedTrackIndex);

    // A kit pad is played from the conductor, so the keyboard follows the kit.
    if (track != nullptr)
        session.getProjectController().prepareLiveMidiForTrack(*track);

    if (midi_follow::isOn(ui_settings::file()))
        session.getProjectController().followSelectedTrackWithKeyboard(track);

    // Musical Typing follows the selected track only while the palette is open.
    if (musicalTyping != nullptr && musicalTyping->isOpen()) {
        session.setMusicalTypingTargetTrack(track);
        musicalTyping->setTargetTrackName(typingTargetName(track));
    }

    // The Jam tab falls back to the most recently selected player this session.
    if (track != nullptr && komites::KomitesController::isPlayerTrack(*track))
        lastKomitesPlayerId = track->itemID;

    if (rightPane != nullptr && track != nullptr)
        if (auto* knobs = rightPane->getSmartControlsPanel())
            knobs->selectTrack(track->itemID.toString());

    if (inspectorTrackStrip != nullptr) {
        inspectorTrackStrip->setTrack(track);
        inspectorTrackStrip->setSelected(true);
    }
    if (arrangeView != nullptr && arrangeView->getSelectedTrackIndex() != selectedTrackIndex) {
        arrangeView->setSelectedTrackIndex(selectedTrackIndex);
    }
    if (mixerView != nullptr) {
        mixerView->setSelectedTrackIndex(selectedTrackIndex);
    }
    if (pianoRollView != nullptr && track != nullptr) {
        if (ProjectController::isMidiTrack(*track))
            pianoRollView->setTargetTrack(track);
    }

    if (!headlessDialogMode && showBottomPane && activeBottomTab == BottomTab::sessionPlayer
        && track != nullptr && komites::KomitesController::isPlayerTrack(*track)) {
        if (dockedKomitesPlayerView == nullptr
            || dockedKomitesPlayerView->getTrackId() != track->itemID)
            openKomitesPlayerEditorImpl(*track);
    }

    if (libraryLinkToSelection)
        updateLibraryViewForSelection();

    updatePaneButtonStates();
    repaint(inspectorBounds);
}

void MainComponent::applyLibraryPatch(int patchIndex)
{
    if (libraryRows.empty())
        return;

    const int rowIndex = juce::jlimit(0, static_cast<int>(libraryRows.size()) - 1, patchIndex);
    selectedPatchIndex = rowIndex;
    applyLibraryRow(libraryRows[static_cast<std::size_t>(rowIndex)]);
}

bool MainComponent::canArrowLoadLibraryOnSelectedTrack() const
{
    auto* track = getSelectedTrack();
    return track != nullptr
           && ProjectController::isMidiTrack(*track)
           && ! komites::KomitesController::isPlayerTrack(*track)
           && ! ProjectController::isAuxBusTrack(*track);
}

void MainComponent::scheduleLibraryArrowLoad(bool sf2, int row)
{
    cancelLibraryArrowLoad();
    libraryArrowLoadPending = true;
    libraryArrowLoadSf2 = sf2;
    libraryArrowLoadRow = row;
    const int generation = ++libraryArrowLoadGeneration;

    juce::Component::SafePointer<MainComponent> safeThis(this);
    libraryArrowLoadTimer.callback = [safeThis, generation] {
        if (safeThis == nullptr || safeThis->libraryArrowLoadGeneration != generation)
            return;

        safeThis->runLibraryArrowLoad();
    };
    libraryArrowLoadTimer.start(150);
}

void MainComponent::cancelLibraryArrowLoad()
{
    libraryArrowLoadTimer.stop();
    libraryArrowLoadPending = false;
    libraryArrowLoadSf2 = false;
    libraryArrowLoadRow = -1;
    ++libraryArrowLoadGeneration;
}

void MainComponent::runLibraryArrowLoad()
{
    if (! libraryArrowLoadPending)
        return;

    const bool sf2 = libraryArrowLoadSf2;
    const int row = libraryArrowLoadRow;
    cancelLibraryArrowLoad();

    if (! showLibrary || ! canArrowLoadLibraryOnSelectedTrack())
        return;

    if (sf2) {
        if (librarySf2BrowserActive && row >= 0
            && row < static_cast<int>(librarySf2VisibleIndices.size()))
            applySf2PresetFromBrowser(row);
        return;
    }

    if (librarySf2BrowserActive || row < 0
        || row >= static_cast<int>(libraryRows.size()))
        return;

    const auto& libraryRow = libraryRows[static_cast<std::size_t>(row)];

    if (libraryRow.isInstrument || libraryRow.kind == LibraryItemKind::instrument
        || libraryRow.kind == LibraryItemKind::drumKit)
        applyLibraryPatch(row);
}

void MainComponent::flushLibraryArrowLoadForTest()
{
    runLibraryArrowLoad();
}

bool MainComponent::loadLibraryRowOnNewTrack(int rowIndex)
{
    if (rowIndex < 0 || rowIndex >= static_cast<int>(libraryRows.size()))
        return false;

    const auto& row = libraryRows[static_cast<std::size_t>(rowIndex)];
    const bool instrumentLike = row.isInstrument
                                || row.kind == LibraryItemKind::instrument
                                || row.kind == LibraryItemKind::drumKit;
    auto& edit = session.getEdit();
    auto& project = session.getProjectController();

    undo::beginBatchTransaction(edit, "New Track with This Sound");
    undo::BatchScope scope;

    auto* track = instrumentLike
                      ? project.addMidiTrack(row.name.isNotEmpty() ? row.name : juce::String("Instrument"))
                      : project.addAudioTrack(row.name.isNotEmpty() ? row.name : juce::String("Audio"));

    if (track == nullptr)
        return false;

    const auto tracks = te::getAudioTracks(edit);
    selectTrack(tracks.indexOf(track));
    selectedPatchIndex = rowIndex;

    if (! applyLibraryRow(row))
        return false;

    return true;
}

void MainComponent::showLibraryRowMenu(int rowIndex)
{
    if (rowIndex < 0 || rowIndex >= static_cast<int>(libraryRows.size()))
        return;

    juce::Component::SafePointer<MainComponent> safeThis(this);
    juce::PopupMenu menu;
    menu.addSectionHeader(libraryRows[static_cast<std::size_t>(rowIndex)].name);
    menu.addItem(1, "New Track with This Sound");
    menu.addItem(2, "Replace the Sound");
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                       [safeThis, rowIndex](int result) {
                           if (safeThis == nullptr)
                               return;

                           if (result == 1)
                               safeThis->loadLibraryRowOnNewTrack(rowIndex);
                           else if (result == 2)
                               safeThis->applyLibraryPatch(rowIndex);
                       });
}

void MainComponent::setLibraryViewForTest(const juce::String& view)
{
    ensureLibraryRowsLoaded();
    if (librarySf2BrowserActive)
        closeLibrarySf2Browser();

    const auto lower = view.trim().toLowerCase();
    libraryView = lower == "instruments" ? LibraryManifest::LibraryView::instruments
                  : lower == "effects"   ? LibraryManifest::LibraryView::effects
                  : lower == "loops"     ? LibraryManifest::LibraryView::loops
                                         : LibraryManifest::LibraryView::all;
    const int viewId = libraryView == LibraryManifest::LibraryView::instruments ? 1
                       : libraryView == LibraryManifest::LibraryView::effects ? 2
                       : libraryView == LibraryManifest::LibraryView::loops  ? 3
                                                                            : 4;
    libraryViewBox.setSelectedId(viewId, juce::dontSendNotification);
    libraryCategory = "All";
    libraryScrollOffset = 0;
    refreshLibraryCategories();
    updateLibraryFilter();
}

juce::String MainComponent::getLibraryViewForTest() const
{
    switch (libraryView) {
        case LibraryManifest::LibraryView::instruments: return "Instruments";
        case LibraryManifest::LibraryView::effects:     return "Effects";
        case LibraryManifest::LibraryView::loops:       return "Loops";
        case LibraryManifest::LibraryView::all:         return "All";
    }

    return "All";
}

void MainComponent::selectLibraryRowForTest(int rowIndex)
{
    ensureLibraryRowsLoaded();
    if (rowIndex < 0 || rowIndex >= static_cast<int>(libraryRows.size()))
        return;

    selectedPatchIndex = rowIndex;
    updateLibraryPreviewState();
    repaint(libraryBounds);
}

bool MainComponent::applyLibrarySelectionForTest()
{
    ensureLibraryRowsLoaded();
    if (selectedPatchIndex < 0 || selectedPatchIndex >= static_cast<int>(libraryRows.size()))
        return false;

    return applyLibraryRow(libraryRows[static_cast<std::size_t>(selectedPatchIndex)]);
}
juce::File MainComponent::getContentRoot() const
{
    const auto documents = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    const auto primary = documents.getChildFile("Kantus").getChildFile("Content");

    if (primary.isDirectory())
        return primary;

    // Windows may redirect "Documents" to OneDrive while the content script and
    // the user still use %USERPROFILE%\Documents. Keep the downloaded content
    // visible in that case instead of silently scanning an empty known folder.
    const auto legacy = juce::File::getSpecialLocation(juce::File::userHomeDirectory)
                            .getChildFile("Documents")
                            .getChildFile("Kantus")
                            .getChildFile("Content");

    if (legacy.isDirectory())
        return legacy;

    return primary;
}

void MainComponent::ensureLibraryRowsLoaded()
{
    if (!libraryRowsLoaded)
        rebuildLibraryRows();
}

void MainComponent::rebuildLibraryRows(bool lookForFiles)
{
    std::vector<LibraryRow> fileRows;
    if (! lookForFiles && libraryRowsLoaded)
        std::copy_if(libraryRows.begin(), libraryRows.end(), std::back_inserter(fileRows), [](const LibraryRow& row) { return row.manifestId.isNotEmpty(); });
    else
        lookForFiles = true;

    libraryRowsLoaded = true;
    libraryRows.clear();

    const auto& catalog = getLibraryPatchCatalog();
    for (int i = 0; i < static_cast<int>(catalog.size()); ++i) {
        LibraryRow row;
        row.name = catalog[static_cast<std::size_t>(i)].name;
        // Fold starter catalog rows into unified Library categories without stray duplicates.
        row.category = catalog[static_cast<std::size_t>(i)].isInstrument ? "Acoustic Pianos" : "Voice";
        row.isInstrument = catalog[static_cast<std::size_t>(i)].isInstrument;
        row.kind = row.isInstrument ? LibraryItemKind::instrument : LibraryItemKind::patch;
        if (i <= 2) {
            row.vocalChainIndex = i;
            row.subtitle = "Vocal chain";
        } else {
            row.starterPreset = catalog[static_cast<std::size_t>(i)].starterPreset;
            row.subtitle = "Starter instrument";
        }
        libraryRows.push_back(std::move(row));
    }

    contentRoot = getContentRoot();

    // Picks up patches saved since the last build without re-parsing an unchanged library.
    patchLibrary.refresh();

    for (const auto& patch : patchLibrary.allPatches()) {
        LibraryRow row;
        row.name = patch.name;
        row.category = patch.category;
        row.subtitle = patch.subcategory
                       + (patch.tags.isEmpty() ? juce::String() : (" " + patch.tags.joinIntoString(" ")));
        row.kpatchId = patch.id;
        row.isKpatch = true;
        const bool isInst = (patch.trackType == "instrument" || patch.trackType == "drummer");
        row.isInstrument = isInst;
        row.kind = (patch.trackType == "drummer") ? LibraryItemKind::drumKit
                   : (isInst ? LibraryItemKind::instrument : LibraryItemKind::patch);
        libraryRows.push_back(std::move(row));
    }

    if (lookForFiles)
        fileRows = readLibraryFiles();
    libraryRows.insert(libraryRows.end(), std::make_move_iterator(fileRows.begin()), std::make_move_iterator(fileRows.end()));

    for (const auto& desc : session.getPluginHostManager().getAvailableInstruments()) {
        LibraryRow row;
        row.name = desc.name;
        row.subtitle = desc.manufacturerName.isNotEmpty() ? desc.manufacturerName : juce::String("VST3");
        row.category = "VST3 Instruments";
        row.pluginId = desc.fileOrIdentifier;
        row.isInstrument = true;
        row.kind = LibraryItemKind::instrument;
        row.vst3Description = desc;
        libraryRows.push_back(std::move(row));
    }

    if (selectedPatchIndex >= static_cast<int>(libraryRows.size()))
        selectedPatchIndex = 0;

    refreshLibraryCategories();

    if (libraryLinkToSelection)
        updateLibraryViewForSelection();
}

std::vector<MainComponent::LibraryRow> MainComponent::readLibraryFiles()
{
    std::vector<LibraryRow> rows;
    const auto manifestFile = AppPaths::roamingDir().getChildFile("library.json");

    if (!manifestFile.existsAsFile()) {
        libraryManifest.scanContentRoot(contentRoot);
        libraryManifest.saveToFile(manifestFile);
    } else if (!libraryManifest.loadFromFile(manifestFile)) {
        libraryManifest = LibraryManifest{};
        libraryManifest.scanContentRoot(contentRoot);
        libraryManifest.saveToFile(manifestFile);
    } else {
        // Pick up content downloaded after the first run. Ids are stable, so a
        // rescan adds new items and leaves existing rows alone. An unchanged content
        // root is skipped by its directory stamp and saves nothing.
        const auto before = static_cast<int>(libraryManifest.items().size());
        const auto stampBefore = libraryManifest.scanStamp();
        const auto added = libraryManifest.scanContentRoot(contentRoot);

        if (added > 0 || static_cast<int>(libraryManifest.items().size()) != before
            || libraryManifest.scanStamp() != stampBefore)
            libraryManifest.saveToFile(manifestFile);
    }

    for (const auto& item : LibraryManifest::visibleLibraryItems(libraryManifest.items())) {
        LibraryRow row;
        row.name = LibraryManifest::cleanDisplayName(item.name);
        row.subtitle = item.category;
        row.category = (item.kind == LibraryItemKind::loop)
                           ? item.category
                           : juce::String("Sample Banks (SFZ / SF2)");
        row.manifestId = item.id;
        row.pluginId = item.pluginId;
        row.filePath = contentRoot.getChildFile(item.relativePath).getFullPathName();
        row.missing = item.relativePath.isNotEmpty() && !juce::File(row.filePath).exists();
        row.isInstrument = item.kind == LibraryItemKind::instrument
                           || item.kind == LibraryItemKind::drumKit;
        row.kind = item.kind;
        rows.push_back(std::move(row));
    }

    return rows;
}

void MainComponent::offerTrackFor(const LibraryRow& row, bool instrument)
{
    showNotice("\"" + row.name + "\" needs an " + (instrument ? "instrument" : "audio") + " track.", "Add one", [this, row, instrument] {
        auto& edit = session.getEdit();
        undo::beginBatchTransaction(edit, instrument ? "New Instrument Track" : "New Audio Track");
        undo::BatchScope batch;
        auto* track = instrument ? session.getProjectController().addMidiTrack() : session.getProjectController().addAudioTrack();
        if (track == nullptr)
            return;
        selectTrack(te::getAudioTracks(edit).indexOf(track));
        applyLibraryRow(row);
        refreshAfterCommand();
    });
}

bool MainComponent::applyLibraryRow(const LibraryRow& row)
{
    auto* track = getTrackAt(selectedTrackIndex);
    if (track == nullptr) {
        offerTrackFor(row, row.isInstrument);
        return false;
    }

    if (row.isKpatch) {
        const auto* patch = patchLibrary.findPatch(row.kpatchId);
        if (patch == nullptr)
            return false;

        const bool isBusOrMaster = (patch->trackType == "bus" || patch->trackType == "master");
        const bool isInst = (patch->trackType == "instrument" || patch->trackType == "drummer");
        const bool trackIsBus = ProjectController::isAuxBusTrack(*track);
        const bool trackIsMidi = ProjectController::isMidiTrack(*track);

        if (isInst && !trackIsMidi) {
            offerTrackFor(row, true);
            return false;
        }
        if (patch->trackType == "audio" && (trackIsMidi || trackIsBus)) {
            offerTrackFor(row, false);
            return false;
        }
        if (isBusOrMaster && trackIsMidi) {
            showNotice("\"" + patch->name + "\" is for a bus or an audio track. Select one, then choose it again.");
            return false;
        }

        juce::String error;
        if (!patchLibrary.loadPatchInto(session.getEdit(), *track, *patch, &error)) {
            showNotice(error.isNotEmpty() ? error : ("\"" + patch->name + "\" couldn't be loaded."));
            return false;
        }
        if (isInst)
            session.getProjectController().nameTrackAfterSound(*track, patch->name);
        syncFromSession();
        repaint(libraryBounds);
        return true;
    }

    const bool instrumentLike = row.isInstrument
                                || row.kind == LibraryItemKind::instrument
                                || row.kind == LibraryItemKind::drumKit;
    const bool effectLike = ! instrumentLike
                            && (row.kind == LibraryItemKind::patch
                                || row.kind == LibraryItemKind::samplePack);
    const bool targetIsMidi = ProjectController::isMidiTrack(*track);

    // Replace Mode's type rule: an instrument only lands on a Software Instrument track and an
    // effects patch only on an audio track. A loop imports to either.
    if (instrumentLike && ! targetIsMidi) {
        offerTrackFor(row, true);
        return false;
    }
    if (effectLike && targetIsMidi) {
        offerTrackFor(row, false);
        return false;
    }

    if (row.missing) {
        noteDialogRequest("library.missing." + row.manifestId,
                          "\"" + row.name + "\" is missing from disk.");
        return false;
    }

    // One load is one undo step, including the insert and every setting the patch writes.
    std::optional<undo::BatchScope> batchScope;

    if (! undo::isBatchActive()) {
        undo::beginBatchTransaction(session.getEdit(), "Load Sound");
        batchScope.emplace();
    }
    PatchLibrary::forgetSoundOnTrack(*track);

    auto& host = session.getPluginHostManager();

    if (row.vocalChainIndex >= 0) {
        // Vocal audio chain patches
        auto* eq = track->pluginList.findFirstPluginOfType<ChannelEqPlugin>();
        if (eq == nullptr) {
            if (auto p = host.insertBuiltInOnTrack(*track, ChannelEqPlugin::xmlTypeName))
                eq = dynamic_cast<ChannelEqPlugin*>(p.get());
        }
        auto* dyn = track->pluginList.findFirstPluginOfType<ChannelDynamicsPlugin>();
        if (dyn == nullptr) {
            if (auto p = host.insertBuiltInOnTrack(*track, ChannelDynamicsPlugin::xmlTypeName))
                dyn = dynamic_cast<ChannelDynamicsPlugin*>(p.get());
        }

        if (eq != nullptr) {
            eq->resetBands();
            ChannelEqPlugin::Band lowCut;
            lowCut.enabled = true;
            lowCut.type = ChannelEqPlugin::LowCut;
            lowCut.freqHz = (row.vocalChainIndex == 0) ? 95.0f
                                                      : (row.vocalChainIndex == 1 ? 75.0f : 110.0f);
            lowCut.q = 0.707f;
            eq->setBand(0, lowCut);

            ChannelEqPlugin::Band air;
            air.enabled = true;
            air.type = ChannelEqPlugin::HighShelf;
            air.freqHz = 9500.0f;
            air.gainDb = (row.vocalChainIndex == 0) ? 3.2f
                                                   : (row.vocalChainIndex == 1 ? 1.4f : 0.8f);
            air.q = 0.707f;
            eq->setBand(7, air);
        }

        if (dyn != nullptr) {
            dyn->setGateEnabled(row.vocalChainIndex == 2);
            dyn->setCompEnabled(true);
            dyn->setThresholdDb(row.vocalChainIndex == 2 ? -22.0f : -18.0f);
            dyn->setRatio(row.vocalChainIndex == 2 ? 4.0f : 3.0f);
            dyn->setLimiterEnabled(true);
        }
    } else if (row.vst3Description.has_value()) {
        juce::Array<te::Plugin*> oldInstruments;
        for (auto* p : track->pluginList) {
            if (p != nullptr && p->isSynth())
                oldInstruments.add(p);
        }
        if (host.insertVst3OnTrack(*track, *row.vst3Description, 0) != nullptr) {
            for (auto* oldInst : oldInstruments) {
                if (oldInst != nullptr && track->pluginList.contains(oldInst))
                    oldInst->deleteFromParent();
            }
        }
    } else if (row.starterPreset >= 0) {
        auto* starter = track->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>();
        if (starter == nullptr) {
            if (auto p = host.insertBuiltInOnTrack(*track, StarterInstrumentPlugin::xmlTypeName, 0))
                starter = dynamic_cast<StarterInstrumentPlugin*>(p.get());
        }
        if (starter != nullptr) {
            starter->clearSfz();
            starter->setPreset(row.starterPreset);
        }
    } else {
        const juce::File file(row.filePath);
        const auto ext = file.getFileExtension().toLowerCase();

        if (ext == ".sfz") {
            auto* starter = track->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>();
            if (starter == nullptr) {
                if (auto p = host.insertBuiltInOnTrack(*track, StarterInstrumentPlugin::xmlTypeName, 0))
                    starter = dynamic_cast<StarterInstrumentPlugin*>(p.get());
            }
            if (starter == nullptr) {
                noteDialogRequest("library.sfzFailed." + row.manifestId,
                                  "The SFZ instrument \"" + row.name + "\" could not be loaded.");
            } else if (headlessDialogMode) {
                if (!starter->loadSfzFile(file))
                    noteDialogRequest("library.sfzFailed." + row.manifestId,
                                      "The SFZ instrument \"" + row.name + "\" could not be loaded.");
            } else {
                const auto manifestId = row.manifestId;
                const auto rowName = row.name;
                juce::Component::SafePointer<MainComponent> safeThis(this);
                const bool started = starter->loadSfzFileAsync(file, [safeThis, manifestId, rowName](bool loaded) {
                    if (safeThis == nullptr)
                        return;

                    if (!loaded)
                        safeThis->noteDialogRequest("library.sfzFailed." + manifestId,
                                                    "The SFZ instrument \"" + rowName + "\" could not be loaded.");

                    safeThis->syncFromSession();
                    safeThis->repaint();
                });
                if (!started)
                    noteDialogRequest("library.sfzFailed." + manifestId,
                                      "The SFZ instrument \"" + rowName + "\" could not be loaded.");
            }
        } else if (ext == ".sf2") {
            auto* existing = track->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>();
            auto starter = existing != nullptr
                               ? te::Plugin::Ptr(existing)
                               : host.insertBuiltInOnTrack(*track,
                                                           StarterInstrumentPlugin::xmlTypeName,
                                                           0);

            if (starter != nullptr)
                chooseSf2Preset(file, starter);
        } else if (ext == ".mid" || ext == ".midi") {
            const auto result = MidiSongImport::import(session.getProjectController(), file, track,
                                                       session.getEdit().tempoSequence.toBeats(
                                                           session.getEdit().getTransport().getPosition()).inBeats());
            if (! result.ok)
                noteDialogRequest("library.midiFailed." + row.manifestId,
                                  "The MIDI file \"" + row.name + "\" could not be imported.");
            else if (result.message.isNotEmpty())
                showNotice(result.message);
        } else if (ext == ".wav" || ext == ".aiff" || ext == ".aif" || ext == ".flac"
                   || ext == ".mp3" || ext == ".ogg") {
            const double beat = session.getEdit().tempoSequence.toBeats(
                session.getEdit().getTransport().getPosition()).inBeats();
            if (session.getProjectController().importAudioFile(*track, file, beat) == nullptr)
                noteDialogRequest("library.audioFailed." + row.manifestId,
                                  "The audio file \"" + row.name + "\" could not be imported.");
        } else if (row.pluginId.isNotEmpty()) {
            noteDialogRequest("library.pluginRequired." + row.manifestId,
                              "\"" + row.name + "\" needs a plug-in that is not installed.");
        }
    }

    syncFromSession();
    repaint(libraryBounds);
    return true;
}

void MainComponent::chooseSf2Preset(const juce::File& sf2File, te::Plugin::Ptr starter)
{
    juce::String error;
    const auto presets = soundfont::readPresetInfo(sf2File, &error);

    if (presets.empty()) {
        noteDialogRequest("library.sf2Failed." + sf2File.getFileName());

        if (!headlessDialogMode) {
            juce::AlertWindow::showAsync(
                juce::MessageBoxOptions()
                    .withIconType(juce::MessageBoxIconType::WarningIcon)
                    .withTitle("The SoundFont could not be read")
                    .withMessage(error.isNotEmpty() ? error : "This file has no sounds in it.")
                    .withButton("OK", 1),
                nullptr);
        }
        return;
    }

    auto loadPreset = [starter, sf2File](int presetIndex) {
        if (auto* instrument = dynamic_cast<StarterInstrumentPlugin*>(starter.get()))
            instrument->loadSf2FileAsync(sf2File, presetIndex, {});
    };

    // Headless callers (tests, command bridges) take the first preset.
    if (headlessDialogMode) {
        loadPreset(0);
        return;
    }

    if (!showLibrary) {
        showLibrary = true;
        updatePaneButtonStates();
    }

    // Load the default (or active) preset immediately in the background and open
    // the inline SoundFont preset browser in the Library pane instead of a giant PopupMenu.
    if (auto* instrument = dynamic_cast<StarterInstrumentPlugin*>(starter.get())) {
        const bool alreadyShowingFile = instrument->isSf2Loaded()
                                        && instrument->getLoadedSfzFile() == sf2File;
        if (!alreadyShowingFile) {
            juce::Component::SafePointer<MainComponent> safeThis(this);
            instrument->loadSf2FileAsync(sf2File, 0, [safeThis](bool) {
                if (safeThis != nullptr) {
                    safeThis->syncFromSession();
                    safeThis->repaint();
                }
            });
        }
    }

    openLibrarySf2Browser(sf2File, LibraryManifest::cleanDisplayName(sf2File.getFileNameWithoutExtension()), starter);
}

juce::String MainComponent::sf2GmCategoryForPreset(const soundfont::PresetInfo& preset)
{
    if (preset.bank >= 120)
        return "Drum Kits";

    static const std::array<const char*, 16> kGmFamilies {
        "Piano", "Chromatic", "Organ", "Guitar",
        "Bass", "Strings", "Ensemble", "Brass",
        "Reed", "Pipe", "Synth Lead", "Synth Pad",
        "Synth SFX", "Ethnic", "Percussive", "SFX"
    };
    const int family = std::clamp(preset.program / 8, 0, 15);
    return kGmFamilies[static_cast<std::size_t>(family)];
}

void MainComponent::openLibrarySf2Browser(const juce::File& sf2File,
                                          const juce::String& bankTitle,
                                          te::Plugin::Ptr starter)
{
    juce::String error;
    librarySf2AllPresets = soundfont::readPresetInfo(sf2File, &error);
    if (librarySf2AllPresets.empty())
        return;

    std::sort(librarySf2AllPresets.begin(), librarySf2AllPresets.end(),
              [](const soundfont::PresetInfo& a, const soundfont::PresetInfo& b) {
                  if (a.bank != b.bank)
                      return a.bank < b.bank;
                  if (a.program != b.program)
                      return a.program < b.program;
                  return a.index < b.index;
              });

    librarySf2BrowserActive = true;
    librarySf2File = sf2File;
    librarySf2BankTitle = bankTitle;
    librarySf2Category = "All Sounds";
    libraryScrollOffset = 0;
    hoveredSf2Row = -1;

    static const juce::StringArray kCategoryOrder {
        "Piano", "Chromatic", "Organ", "Guitar", "Bass", "Strings", "Ensemble",
        "Brass", "Reed", "Pipe", "Synth Lead", "Synth Pad", "Synth SFX",
        "Ethnic", "Percussive", "SFX", "Drum Kits"
    };
    juce::StringArray presentCategories;
    for (const auto& cat : kCategoryOrder) {
        for (const auto& preset : librarySf2AllPresets) {
            if (sf2GmCategoryForPreset(preset) == cat) {
                presentCategories.add(cat);
                break;
            }
        }
    }

    libraryCategoryBox.clear(juce::dontSendNotification);
    libraryCategoryBox.addItem("All Sounds", 1);
    for (int i = 0; i < presentCategories.size(); ++i)
        libraryCategoryBox.addItem(presentCategories[i], i + 2);
    libraryCategoryBox.setSelectedId(1, juce::dontSendNotification);

    int activePresetIdx = 0;
    if (auto* instrument = dynamic_cast<StarterInstrumentPlugin*>(starter.get())) {
        if (instrument->isSf2Loaded() && instrument->getLoadedSfzFile() == sf2File)
            activePresetIdx = std::max(0, instrument->getLoadedSf2Preset());
    }

    librarySearch.setText({}, false);
    librarySearch.setTextToShowWhenEmpty("Search sounds", NormaLookAndFeel::colour(laf.theme().text_tertiary));
    updateLibrarySf2Filter();

    selectedSf2PresetRow = 0;
    for (int vis = 0; vis < static_cast<int>(librarySf2VisibleIndices.size()); ++vis) {
        const auto& preset = librarySf2AllPresets[static_cast<std::size_t>(librarySf2VisibleIndices[static_cast<std::size_t>(vis)])];
        if (preset.index == activePresetIdx) {
            selectedSf2PresetRow = vis;
            ensureLibraryRowVisible(vis, static_cast<int>(librarySf2VisibleIndices.size()));
            break;
        }
    }

    resized();
    repaint();
}

void MainComponent::closeLibrarySf2Browser()
{
    cancelLibraryArrowLoad();

    if (!librarySf2BrowserActive)
        return;

    librarySf2BrowserActive = false;
    librarySf2File = juce::File();
    librarySf2BankTitle.clear();
    librarySf2AllPresets.clear();
    librarySf2VisibleIndices.clear();
    librarySf2RowBounds.clear();
    librarySf2BackBarBounds = {};
    libraryScrollOffset = 0;
    hoveredSf2Row = -1;

    librarySearch.setText({}, false);
    librarySearch.setTextToShowWhenEmpty("Search sounds", NormaLookAndFeel::colour(laf.theme().text_tertiary));
    refreshLibraryCategories();
    updateLibraryFilter();
}

void MainComponent::updateLibrarySf2Filter()
{
    cancelLibraryArrowLoad();
    const auto query = librarySearch.getText().trim().toLowerCase();
    librarySf2VisibleIndices.clear();

    for (int i = 0; i < static_cast<int>(librarySf2AllPresets.size()); ++i) {
        const auto& preset = librarySf2AllPresets[static_cast<std::size_t>(i)];
        const auto gmCat = sf2GmCategoryForPreset(preset);

        if (librarySf2Category != "All Sounds" && librarySf2Category != "All"
            && !gmCat.equalsIgnoreCase(librarySf2Category))
            continue;

        if (query.isNotEmpty()) {
            const auto code = juce::String(preset.bank).paddedLeft('0', 3)
                              + ":" + juce::String(preset.program).paddedLeft('0', 3);
            if (!preset.name.toLowerCase().contains(query)
                && !code.toLowerCase().contains(query)
                && !gmCat.toLowerCase().contains(query))
                continue;
        }

        librarySf2VisibleIndices.push_back(i);
    }

    if (librarySf2VisibleIndices.empty())
        selectedSf2PresetRow = -1;
    else
        selectedSf2PresetRow = juce::jlimit(0, static_cast<int>(librarySf2VisibleIndices.size()) - 1,
                                            std::max(0, selectedSf2PresetRow));

    clearSearchBtn.setVisible(showLibrary && !query.isEmpty());
    resized();
    repaint();
}

void MainComponent::applySf2PresetFromBrowser(int filteredIndex)
{
    if (!librarySf2BrowserActive || filteredIndex < 0
        || filteredIndex >= static_cast<int>(librarySf2VisibleIndices.size()))
        return;

    auto* track = getTrackAt(selectedTrackIndex);
    if (track == nullptr || !ProjectController::isMidiTrack(*track)) {
        showNotice("This sound needs an instrument track. Select one first.");
        return;
    }
    PatchLibrary::forgetSoundOnTrack(*track);

    auto& host = session.getPluginHostManager();
    auto* existing = track->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>();
    auto starterPtr = existing != nullptr
                          ? te::Plugin::Ptr(existing)
                          : host.insertBuiltInOnTrack(*track, StarterInstrumentPlugin::xmlTypeName, 0);
    auto* starter = dynamic_cast<StarterInstrumentPlugin*>(starterPtr.get());
    if (starter == nullptr)
        return;

    selectedSf2PresetRow = filteredIndex;
    const int rawIndex = librarySf2VisibleIndices[static_cast<std::size_t>(filteredIndex)];
    const auto& preset = librarySf2AllPresets[static_cast<std::size_t>(rawIndex)];

    if (headlessDialogMode) {
        starter->loadSf2File(librarySf2File, preset.index);
        syncFromSession();
        repaint(libraryBounds);
        return;
    }

    juce::Component::SafePointer<MainComponent> safeThis(this);
    starter->loadSf2FileAsync(librarySf2File, preset.index, [safeThis](bool loaded) {
        if (safeThis == nullptr)
            return;
        if (!loaded)
            safeThis->showNotice("This sound could not be loaded.");
        safeThis->syncFromSession();
        safeThis->repaint(safeThis->libraryBounds);
    });
    repaint(libraryBounds);
}

void MainComponent::ensureLibraryRowVisible(int visiblePosition, int totalCount)
{
    if (visiblePosition < 0 || totalCount <= 0) {
        libraryScrollOffset = 0;
        return;
    }

    const int slots = std::max(1, libraryVisibleSlotCount);
    const int maxOffset = std::max(0, totalCount - slots);
    if (visiblePosition < libraryScrollOffset)
        libraryScrollOffset = visiblePosition;
    else if (visiblePosition >= libraryScrollOffset + slots)
        libraryScrollOffset = visiblePosition - slots + 1;
    libraryScrollOffset = juce::jlimit(0, maxOffset, libraryScrollOffset);
}

LibraryManifest::LibraryRowView MainComponent::makeLibraryRowView(const LibraryRow& row) const
{
    LibraryManifest::LibraryRowView view;
    view.name = row.name;
    view.category = row.category;
    view.subtitle = row.subtitle;
    view.kind = row.kind;
    view.isInstrument = row.isInstrument;
    view.missing = row.missing;
    return view;
}

void MainComponent::refreshLibraryCategories()
{
    std::vector<LibraryManifest::LibraryRowView> views;
    views.reserve(libraryRows.size());
    for (const auto& row : libraryRows)
        views.push_back(makeLibraryRowView(row));

    juce::StringArray items { "All" };
    items.addArray(LibraryManifest::libraryCategories(views, libraryView));

    libraryCategoryBox.clear(juce::dontSendNotification);
    for (int i = 0; i < items.size(); ++i)
        libraryCategoryBox.addItem(items[i], i + 1);

    int selected = items.indexOf(libraryCategory, true);
    if (selected < 0) {
        libraryCategory = "All";
        selected = 0;
    }

    libraryCategoryBox.setSelectedId(selected + 1, juce::dontSendNotification);

    // Build structured left-column categories in display order for the two-column Miller browser.
    const auto& d = laf.daw();
    libraryCategories.clear();
    int totalInView = 0;
    std::vector<std::pair<juce::String, int>> counts;
    auto addCount = [&](const juce::String& catName) {
        for (auto& kv : counts) {
            if (kv.first.equalsIgnoreCase(catName)) {
                ++kv.second;
                return;
            }
        }
        counts.emplace_back(catName, 1);
    };
    for (std::size_t i = 0; i < libraryRows.size(); ++i) {
        if (LibraryManifest::libraryRowIsInView(views[i], libraryView)) {
            ++totalInView;
            if (libraryRows[i].category.isNotEmpty())
                addCount(libraryRows[i].category);
        }
    }

    auto dotForCategory = [&](const juce::String& name) -> std::uint32_t {
        if (name.containsIgnoreCase("Voice") || name.containsIgnoreCase("Vocal"))
            return d.track_audio;
        if (name.containsIgnoreCase("Mix") || name.containsIgnoreCase("Bus"))
            return d.track_bus;
        return d.track_midi;
    };

    libraryCategories.push_back({ "All", totalInView, laf.theme().accent_fill });
    for (const auto& kcat : patchLibrary.categories()) {
        for (const auto& kv : counts) {
            if (kv.first.equalsIgnoreCase(kcat.first) && kv.second > 0) {
                libraryCategories.push_back({ kv.first, kv.second, dotForCategory(kv.first) });
                break;
            }
        }
    }
    for (const auto& kv : counts) {
        const bool alreadyAdded = std::any_of(libraryCategories.begin(), libraryCategories.end(),
                                              [&](const LibraryCategoryEntry& e) {
                                                  return e.name.equalsIgnoreCase(kv.first);
                                              });
        if (!alreadyAdded && kv.second > 0)
            libraryCategories.push_back({ kv.first, kv.second, dotForCategory(kv.first) });
    }
}

void MainComponent::updateLibraryViewForSelection()
{
    if (! libraryLinkToSelection)
        return;

    auto* track = getSelectedTrack();
    if (track == nullptr)
        return;

    const bool isMidi = ProjectController::isMidiTrack(*track);
    bool isDrummerOrKit = DrumMachineKitController::findKitForTrack(*track) != nullptr;

    if (! isDrummerOrKit && isMidi) {
        for (auto* clip : track->getClips()) {
            if (auto* midi = dynamic_cast<te::MidiClip*>(clip)) {
            }
        }
    }

    const auto target = LibraryManifest::libraryViewForTrack(isMidi, isDrummerOrKit);
    libraryView = target.view;
    libraryCategory = target.category;

    const int viewId = libraryView == LibraryManifest::LibraryView::instruments ? 1
                       : libraryView == LibraryManifest::LibraryView::effects ? 2
                       : libraryView == LibraryManifest::LibraryView::loops  ? 3
                                                                            : 4;
    libraryViewBox.setSelectedId(viewId, juce::dontSendNotification);
    refreshLibraryCategories();
    updateLibraryFilter();
}

void MainComponent::updateLibraryFilter()
{
    cancelLibraryArrowLoad();
    const auto query = librarySearch.getText().trim().toLowerCase();
    std::vector<LibraryManifest::LibraryRowView> views;
    views.reserve(libraryRows.size());

    for (const auto& row : libraryRows)
        views.push_back(makeLibraryRowView(row));

    visibleLibraryPatches = LibraryManifest::filterLibraryRows(views, libraryView, libraryCategory, query);

    if (visibleLibraryPatches.empty() && !query.isEmpty())
        selectedPatchIndex = -1;
    else if (selectedPatchIndex < 0 && !visibleLibraryPatches.empty())
        selectedPatchIndex = visibleLibraryPatches.front();

    clearSearchBtn.setVisible(showLibrary && !query.isEmpty());
    updateLibraryPreviewState();
    resized();
    repaint();
}

void MainComponent::focusLibrarySearch()
{
    if (!showLibrary) {
        showLibrary = true;
        updateLibraryViewForSelection();
        updatePaneButtonStates();
        resized();
    }

    librarySearch.setVisible(true);
    librarySearch.grabKeyboardFocus();
    librarySearch.selectAll();
}

juce::String MainComponent::getLibraryPreviewBlockReason() const
{
    if (librarySf2BrowserActive) {
        if (selectedSf2PresetRow < 0
            || selectedSf2PresetRow >= static_cast<int>(librarySf2VisibleIndices.size()))
            return "Select a sound to hear it.";

        const auto* track = getTrackAt(selectedTrackIndex);
        if (track == nullptr || !ProjectController::isMidiTrack(*track))
            return "Select an instrument track to hear it.";

        return {};
    }

    if (selectedPatchIndex < 0 || selectedPatchIndex >= static_cast<int>(libraryRows.size()))
        return "Select an instrument sound to hear it.";

    const auto& row = libraryRows[static_cast<std::size_t>(selectedPatchIndex)];
    if (!row.isInstrument || row.missing)
        return "Select an instrument sound to hear it.";

    const auto* track = getTrackAt(selectedTrackIndex);
    if (track == nullptr || !ProjectController::isMidiTrack(*track))
        return "Select an instrument track to hear it.";

    return {};
}

void MainComponent::updateLibraryPreviewState()
{
    const auto reason = getLibraryPreviewBlockReason();
    libraryPreviewBtn.setEnabled(reason.isEmpty());
    libraryPreviewBtn.setTooltip(reason.isEmpty() ? "Load the selected sound on the selected track and play a note."
                                                  : reason);
}

void MainComponent::previewSelectedLibraryRow()
{
    if (getLibraryPreviewBlockReason().isNotEmpty())
        return;

    if (librarySf2BrowserActive) {
        applySf2PresetFromBrowser(selectedSf2PresetRow);
    } else {
        // The selected patch goes onto the selected track, as a click does, and a note plays through it.
        const auto row = libraryRows[static_cast<std::size_t>(selectedPatchIndex)];
        applyLibraryRow(row);
    }

    auto* track = getTrackAt(selectedTrackIndex);

    if (track == nullptr)
        return;

    // A drum kit has no middle C: its snare says more.
    playNoteOnTrack(*track, PatternKit::playsDrums(*track) ? 38 : 60, 100);
}

bool MainComponent::handleLibraryListKey(const juce::KeyPress& key)
{
    if (!showLibrary)
        return false;

    if (librarySf2BrowserActive) {
        if (key == juce::KeyPress::escapeKey || key == juce::KeyPress::backspaceKey) {
            closeLibrarySf2Browser();
            return true;
        }

        if (librarySf2VisibleIndices.empty())
            return false;

        if (key.getKeyCode() == juce::KeyPress::returnKey) {
            cancelLibraryArrowLoad();
            if (selectedSf2PresetRow >= 0)
                applySf2PresetFromBrowser(selectedSf2PresetRow);
            return true;
        }

        if (key.getModifiers().isAnyModifierKeyDown())
            return false;

        if (key.getKeyCode() == juce::KeyPress::upKey || key.getKeyCode() == juce::KeyPress::downKey) {
            const int step = key.getKeyCode() == juce::KeyPress::downKey ? 1 : -1;
            const int last = static_cast<int>(librarySf2VisibleIndices.size()) - 1;
            const int next = selectedSf2PresetRow < 0 ? 0 : juce::jlimit(0, last, selectedSf2PresetRow + step);
            selectedSf2PresetRow = next;
            ensureLibraryRowVisible(next, static_cast<int>(librarySf2VisibleIndices.size()));
            resized();
            repaint(libraryBounds);
            cancelLibraryArrowLoad();

            if (canArrowLoadLibraryOnSelectedTrack() && next >= 0
                && next < static_cast<int>(librarySf2VisibleIndices.size()))
                scheduleLibraryArrowLoad(true, next);

            return true;
        }

        return false;
    }

    if (visibleLibraryPatches.empty() || selectedPatchIndex < 0)
        return false;

    const auto found = std::find(visibleLibraryPatches.begin(), visibleLibraryPatches.end(), selectedPatchIndex);
    const int position = found == visibleLibraryPatches.end()
                             ? -1
                             : static_cast<int>(found - visibleLibraryPatches.begin());

    if (key.getKeyCode() == juce::KeyPress::returnKey) {
        cancelLibraryArrowLoad();
        const bool replace = key.getModifiers().isCtrlDown()
                             || key.getModifiers().isCommandDown();

        if (replace)
            applyLibraryPatch(selectedPatchIndex);
        else
            loadLibraryRowOnNewTrack(selectedPatchIndex);

        return true;
    }

    if (key.getModifiers().isAnyModifierKeyDown())
        return false;

    if (key.getKeyCode() == juce::KeyPress::upKey || key.getKeyCode() == juce::KeyPress::downKey) {
        const int step = key.getKeyCode() == juce::KeyPress::downKey ? 1 : -1;
        const int last = static_cast<int>(visibleLibraryPatches.size()) - 1;
        const int next = position < 0 ? 0 : juce::jlimit(0, last, position + step);
        selectedPatchIndex = visibleLibraryPatches[static_cast<std::size_t>(next)];
        ensureLibraryRowVisible(next, static_cast<int>(visibleLibraryPatches.size()));
        resized();
        repaint(libraryBounds);
        cancelLibraryArrowLoad();

        if (canArrowLoadLibraryOnSelectedTrack()
            && selectedPatchIndex >= 0
            && selectedPatchIndex < static_cast<int>(libraryRows.size())) {
            const auto& row = libraryRows[static_cast<std::size_t>(selectedPatchIndex)];

            if (row.isInstrument || row.kind == LibraryItemKind::instrument
                || row.kind == LibraryItemKind::drumKit)
                scheduleLibraryArrowLoad(false, selectedPatchIndex);
        }

        return true;
    }

    return false;
}

void MainComponent::updateLibraryHover(juce::Point<int> position)
{
    if (librarySf2BrowserActive) {
        int hovered = -1;
        if (showLibrary && libraryBounds.contains(position)) {
            for (int i = 0; i < static_cast<int>(librarySf2RowBounds.size()); ++i) {
                if (librarySf2RowBounds[static_cast<std::size_t>(i)].contains(position)) {
                    hovered = i;
                    break;
                }
            }
        }
        if (hovered != hoveredSf2Row) {
            hoveredSf2Row = hovered;
            repaint(libraryBounds);
        }
        return;
    }

    int hovered = -1;
    int hoveredCat = -1;
    if (showLibrary && libraryBounds.contains(position)) {
        for (int i = 0; i < static_cast<int>(libraryCategoryRowBounds.size()); ++i) {
            if (libraryCategoryRowBounds[static_cast<std::size_t>(i)].contains(position)) {
                hoveredCat = i;
                break;
            }
        }
        for (int i = 0; i < static_cast<int>(libraryRowBounds.size()); ++i) {
            if (libraryRowBounds[static_cast<std::size_t>(i)].contains(position)) {
                hovered = i;
                break;
            }
        }
    }

    if (hovered != hoveredLibraryRow || hoveredCat != hoveredCategoryRow) {
        hoveredLibraryRow = hovered;
        hoveredCategoryRow = hoveredCat;
        repaint(libraryBounds);
    }
}

int MainComponent::getVisibleLibraryRowCountForTest() const noexcept
{
    const_cast<MainComponent*>(this)->ensureLibraryRowsLoaded();
    return static_cast<int>(visibleLibraryPatches.size());
}

void MainComponent::setLibraryCategoryFilterForTest(const juce::String& category)
{
    ensureLibraryRowsLoaded();
    libraryCategory = category;
    int itemId = 1;

    for (int i = 1; i <= libraryCategoryBox.getNumItems(); ++i)
        if (libraryCategoryBox.getItemText(i).equalsIgnoreCase(category)) {
            itemId = i;
            break;
        }

    libraryCategoryBox.setSelectedId(itemId, juce::dontSendNotification);
    updateLibraryFilter();
}

bool MainComponent::previewLibraryRowForTest(int rowIndex)
{
    ensureLibraryRowsLoaded();
    if (rowIndex < 0 || rowIndex >= static_cast<int>(libraryRows.size()))
        return false;

    selectedPatchIndex = rowIndex;
    updateLibraryPreviewState();
    previewSelectedLibraryRow();
    return true;
}

juce::String MainComponent::getLcdCaptionForTest(const juce::String& fieldId)
{
    const auto font = laf.makeFont(norma::core::text::label).withExtraKerningFactor(0.08f);
    return fittedLcdCaption(simpleLcdCaption(fieldId), font, lcdFieldBounds(fieldId).getWidth());
}

bool MainComponent::handleLibraryListKeyForTest(const juce::KeyPress& key)
{
    ensureLibraryRowsLoaded();
    return handleLibraryListKey(key);
}

bool MainComponent::isFileDropHintForTest(const juce::StringArray& files)
{
    fileDragEnter(files, 0, 0);
    const bool hint = fileDropActive;
    fileDragExit(files);
    return hint;
}

void MainComponent::setMenuPreviewForScreenshot(const juce::String& menuName)
{
    menuPreviewIndex = -1;
    if (menuModel == nullptr)
        return;

    const auto names = menuModel->getMenuBarNames();
    for (int i = 0; i < names.size(); ++i) {
        if (names[i].equalsIgnoreCase(menuName)) {
            menuPreviewIndex = i;
            menuPreviewHighlight = (names[i] == "File") ? 2 : 1;
            break;
        }
    }
    repaint();
}

void MainComponent::openPluginEditor(te::Plugin& plugin)
{
    if (inlineEqOverlayView != nullptr) {
        inlineEqOverlayView.reset();
        resized();
        repaint();
    }

    builtInPluginWindow.reset();
    auto* shortcutListener = static_cast<juce::KeyListener*>(this);
    if (auto win = createBuiltInEditorWindow(plugin, laf, this, [this] {
            builtInPluginWindow.reset();
            syncFromSession();
        }, shortcutListener)) {
        builtInPluginWindow = std::move(win);
        return;
    }

    if (!pluginEditorWindows.openPluginEditorWindow(plugin, laf, shortcutListener))
        showNotice(plugin.getName() + " has no editor window.");
}

namespace {

/** The sound a new software instrument starts with. */
juce::String starterSoundName()
{
    return StarterInstrumentPlugin::getPresetNames()[0];
}

CardChoice soundCard(const PatchInfo& patch)
{
    // What the sound is like, without the words that are in its name already.
    static const juce::StringArray notWords { "sf2", "freepats", "ep", "fm", "min9", "trigger", "vocal" };
    juce::StringArray words;
    if (! patch.name.containsIgnoreCase(patch.subcategory))
        words.add(patch.subcategory.toLowerCase());
    for (const auto& tag : patch.tags)
        if (! patch.name.containsIgnoreCase(tag) && ! words.joinIntoString(" ").contains(tag) && ! notWords.contains(tag))
            words.add(tag == "lofi" ? juce::String("lo-fi") : tag == "eighty" ? juce::String("eighties") : tag);

    const auto detail = words.joinIntoString(", ", 0, 4);
    return { patch.id, soundGroupName(patch.category), patch.name,
             detail.substring(0, 1).toUpperCase() + detail.substring(1) };
}

} // namespace

void MainComponent::openNewTracksSheet(NewTracksRequest::Kind initialKind)
{
    NewTracksOptions options;
    options.initialKind = initialKind;
    options.forJam = session.getKomitesService() != nullptr && session.getKomitesService()->isJam();

    options.sounds.push_back({ {}, soundGroupName("Electric Pianos"), starterSoundName(),
                               "Built in, ready at once" });
    for (const auto* patch : patchLibrary.listPatches({}, {}, "instrument"))
        options.sounds.push_back(soundCard(*patch));
    for (const auto* patch : patchLibrary.listPatches({}, {}, "audio")) {
        auto card = soundCard(*patch);
        card.group.clear();
        options.voiceEffects.push_back(std::move(card));
    }

    const int inputs = session.getProjectController().getHardwareInputChannelCount();
    for (const bool stereo : { false, true })
        for (int channel = 0; channel + (stereo ? 1 : 0) < inputs; channel += stereo ? 2 : 1)
            options.inputs.push_back({ ProjectController::describeTrackInput({ channel, stereo }), channel + 1, stereo });

    // The window goes a moment after this one when Kantus closes.
    juce::Component::SafePointer<MainComponent> safeThis(this);

    options.session = &session;
    if (auto* service = session.getKomitesService()) {
        options.getKomitesStatus = [this, safeThis]() -> KomitesSheetStatus {
            KomitesSheetStatus out;
            if (auto* svc = safeThis != nullptr ? session.getKomitesService() : nullptr) {
                out.engine = svc->getStatus();
                out.maxVoices = std::max(1, svc->getSettings().voices);
                if (auto* kc = session.getKomitesController()) {
                    for (auto* t : kc->getPlayerTracks()) {
                        if (t != nullptr
                            && svc->getLiveState(t->itemID.toString())
                                   == komites::KomitesEngineService::PlayerLiveState::live)
                            ++out.activeVoices;
                    }
                }
            }
            return out;
        };
        options.onStartKomitesEngine = [this, safeThis] {
            if (auto* svc = safeThis != nullptr ? session.getKomitesService() : nullptr)
                svc->ensureStarted();
        };
        options.onOpenKomitesSettings = [safeThis] {
            if (safeThis != nullptr)
                safeThis->openKomitesSettings();
        };
    }

    NewTracksDialog::launch(this, laf, std::move(options),
                            [safeThis](const NewTracksRequest& request) {
                                if (safeThis != nullptr)
                                    safeThis->applyNewTracksRequest(request);
                            });
}

bool MainComponent::loadPatchOnTrack(te::AudioTrack& track, const juce::String& patchId)
{
    const auto* patch = patchLibrary.findPatch(patchId);
    if (patch == nullptr)
        return false;

    juce::String error;
    const bool loaded = patchLibrary.loadPatchInto(session.getEdit(), track, *patch, &error);
    if (! loaded && error.isNotEmpty())
        showNotice(error);
    return loaded;
}

te::AudioTrack* MainComponent::addInstrumentTrack(const juce::String& patchId)
{
    auto& controller = session.getProjectController();
    auto* track = controller.addMidiTrack();
    if (track == nullptr)
        return nullptr;

    const auto* patch = patchLibrary.findPatch(patchId);
    if (patch == nullptr || ! loadPatchOnTrack(*track, patchId)) {
        session.getPluginHostManager().insertBuiltInOnTrack(*track, StarterInstrumentPlugin::xmlTypeName, 0);
        patch = nullptr;
    }
    controller.nameTrackAfterSound(*track, patch != nullptr ? patch->name : starterSoundName());
    return track;
}

void MainComponent::applyNewTracksRequest(const NewTracksRequest& request)
{
    auto& edit = session.getEdit();
    auto& controller = session.getProjectController();

    switch (request.kind) {
        case NewTracksRequest::Kind::instrument: {
            const int count = juce::jlimit(1, 16, request.trackCount);
            undo::beginBatchTransaction(edit, count > 1 ? "New Instrument Tracks" : "New Instrument Track");
            undo::BatchScope batch;

            te::AudioTrack* last = nullptr;
            for (int i = 0; i < count; ++i)
                if (auto* track = addInstrumentTrack(request.patchId))
                    last = track;
            if (last != nullptr)
                selectTrack(te::getAudioTracks(edit).indexOf(last));
            break;
        }

        case NewTracksRequest::Kind::audio: {
            undo::beginBatchTransaction(edit, "New Audio Track");
            undo::BatchScope batch;
            auto* track = controller.addAudioTrack();

            if (track != nullptr) {
                // Input first, then arm and monitor, so the track is armed on the input the sheet
                // chose. (The old code passed the interface's name as a Tracktion device name,
                // matched nothing, and left the new track armed with no input.)
                const ProjectController::TrackInput chosenInput { juce::jmax(0, request.inputChannel - 1),
                                                                  request.stereoInput };
                if (! controller.setTrackInput(*track, chosenInput))
                    showNotice("Could not connect "
                               + ProjectController::describeTrackInput(chosenInput)
                               + " on this audio device. Choose another input after the track is created.");
                if (request.recordEnable)
                    controller.setTrackArmed(*track, true);
                if (request.inputMonitoring)
                    controller.setTrackMonitoring(*track, true);

                loadPatchOnTrack(*track, request.audioPatchId);
                selectTrack(te::getAudioTracks(edit).indexOf(track));
            }
            break;
        }

        case NewTracksRequest::Kind::komitesPlayer: {
            auto* komitesController = session.getKomitesController();
            const auto create = [&](const juce::String& presetId, const juce::String& prompt, const juce::String& role) {
                auto* track = komitesController != nullptr
                              ? komitesController->createPlayer(
                                    presetId, {},
                                    [&](komites::KomitesController::PlayerState& state) {
                                        if (prompt.isNotEmpty() && prompt != state.styleText)
                                            state.useWords(prompt);
                                        state.role = role;

                                        if (request.komitesListenPreset != 0) {
                                            juce::Array<komites::ui::ListenSource> sources;
                                            for (auto* at : te::getAudioTracks(edit)) {
                                                if (at == nullptr)
                                                    continue;
                                                komites::ui::ListenSource src;
                                                src.trackId = at->itemID.toString();
                                                src.name = at->getName();
                                                src.isPlayer = komites::KomitesController::isPlayerTrack(*at);
                                                src.isLive = controller.isTrackMonitoring(*at);
                                                sources.add(src);
                                            }
                                            auto preset = komites::ui::ListenPreset::everythingElse;
                                            if (request.komitesListenPreset == 1)
                                                preset = komites::ui::ListenPreset::liveOnly;
                                            else if (request.komitesListenPreset == 2)
                                                preset = komites::ui::ListenPreset::recordedOnly;
                                            else if (request.komitesListenPreset == 3)
                                                preset = komites::ui::ListenPreset::nothing;
                                            state.listensTo = komites::ui::listensToFor(preset, sources);
                                        }
                                    })
                              : nullptr;

                if (track != nullptr && request.komitesStartLive)
                    controller.setTrackMonitoring(*track, true);

                return track;
            };

            const auto prompt = request.komitesStylePrompt.trim();
            te::AudioTrack* track = nullptr;
            juce::StringArray added;

            if (request.komitesDrumsAndBass) {
                undo::beginTransaction(edit, "New Drums and Bass");
                undo::BatchScope batch; // both players in one undo step

                for (const auto& pick : drumsAndBassPicks(request.komitesPresetId)) {
                    const juce::String presetId(pick.preset->id);
                    track = create(presetId, presetId == request.komitesPresetId ? prompt : juce::String(), pick.role);

                    if (track != nullptr)
                        added.add(track->itemID.toString());
                }

                edit.getUndoManager().setCurrentTransactionName("New Drums and Bass");
            } else {
                track = create(request.komitesPresetId, prompt, request.komitesRole);

                if (track != nullptr)
                    added.add(track->itemID.toString());
            }

            if (track != nullptr) {
                selectTrack(te::getAudioTracks(edit).indexOf(track));

                if (request.openKomitesEditor)
                    openKomitesPlayerEditor(*track);

                undo::sealOpenTransaction(edit);

                if (auto* writer = session.getPartWriter(); writer != nullptr && ! request.komitesStartLive)
                    if (const auto band = writer->writeBand(added); band.error.isNotEmpty())
                        showNotice(band.error);
            }
            break;
        }

        case NewTracksRequest::Kind::bus: {
            static const juce::StringArray effectIds { "room", "plate", "delay" };
            const int effect = effectIds.indexOf(request.busEffect);

            undo::beginBatchTransaction(edit, "New Bus");
            undo::BatchScope batch;
            auto* selected = getSelectedTrack();
            auto* bus = ChannelStripComponent::addBus(edit, controller, effect);
            if (bus == nullptr)
                break;
            const int number = ChannelStripComponent::busNumberOf(*bus);

            for (auto* track : te::getAudioTracks(edit))
                if (! ProjectController::isAuxBusTrack(*track)
                    && (request.busSource == "all" || (request.busSource == "selected" && track == selected)))
                    controller.addSend(*track, number, -12.0f);

            selectTrack(te::getAudioTracks(edit).indexOf(bus));
            break;
        }

    }

    refreshAfterCommand();
}

void MainComponent::noteComposerMode(int mode)
{
    // Kantus owns the authority state. A remote packet never writes while the pane is in
    // read only or stopped, and the transport stops if the agent started it.
    if (mode == static_cast<int>(ComposerComponent::Mode::stopped)) {
        auto& transport = session.getEdit().getTransport();

        if (transport.isPlaying()) {
            transport.stop(false, false);
            transport.setPosition(te::TimePosition::fromSeconds(0.0));
        }
    }
}

void MainComponent::toggleMusicalTyping()
{
    if (musicalTyping == nullptr) {
        musicalTyping = std::make_unique<MusicalTypingWindow>(session, laf);
        musicalTyping->onClosed = [this] {
            session.setMusicalTypingActive(false, nullptr);
        };
    }

    if (musicalTyping->isOpen()) {
        musicalTyping->close();
        return;
    }

    const auto* track = getSelectedTrack();
    session.setMusicalTypingActive(true, track);
    musicalTyping->setTargetTrackName(typingTargetName(track));
    musicalTyping->showOver(this);
}

void MainComponent::closeComposerPane()
{
    if (rightPane == nullptr)
        return;

    rightPane->closePane();
    updatePaneButtonStates();
    resized();
    repaint();
}

bool MainComponent::isComposerPaneOpen() const
{
    return rightPane != nullptr && rightPane->getActivePane() == RightPaneHost::Pane::composer;
}

void MainComponent::toggleComposerPane()
{
    if (rightPane == nullptr)
        return;

    if (rightPane->getActivePane() == RightPaneHost::Pane::composer) {
        rightPane->closePane();
    } else {
        if (rightPane->getPaneWidth() < RightPaneHost::State::kComposerDefaultWidth)
            rightPane->setPaneWidth(RightPaneHost::State::kComposerDefaultWidth);

        rightPane->openPane(RightPaneHost::Pane::composer);

        if (composerView != nullptr)
            composerView->focusInput();
    }

    updatePaneButtonStates();
    resized();
    repaint();
}

void MainComponent::askAuris()
{
    if (askLine != nullptr)
        askLine->focusInput();

    // Still held a moment later, the key talks.
    if (spokenRequest != nullptr)
        spokenRequest->press();
}

void MainComponent::setUpSpokenRequest()
{
    spokenRequest = std::make_unique<SpokenRequest>(session, std::make_unique<HexSpeechToText>());
    spokenRequest->isKeyDown = [this] {
        if (askLine->isMicrophoneHeld())
            return true;

        for (const auto& key : commandRegistry.effectiveShortcuts("kantus.auris.ask"))
            if (juce::KeyPress::isKeyCurrentlyDown(key.getKeyCode()))
                return true;

        return false;
    };
    spokenRequest->onChange = [this] { showTalkState(); };
    spokenRequest->onWords = [this](const juce::String& words) { askLine->takeSpokenWords(words); };
    spokenRequest->onProblem = [this](const juce::String& problem) {
        if (spokenRequest->isInstalled())
            showNotice(problem);
        else
            showNotice(problem, "Get Hex", [] { juce::URL(HexSpeechToText::downloadPage).launchInDefaultBrowser(); });
    };
    askLine->onForgetSpoken = [this] { spokenRequest->cancel(); };
    askLine->onMicrophonePressed = [this] { spokenRequest->press(); };
    showTalkState();
}

void MainComponent::setUpNextSteps()
{
    NextSteps::Studio studio;
    studio.signature = [this] { return undo::makeHistoryPositionSignature(session.getEdit().getUndoManager()); };
    studio.picture = [this] { return SongPicture::take(session.getEdit(), session.getProjectController()); };
    studio.isBusy = [this] {
        const auto* writer = session.getPartWriter();
        const bool windowOpen = humToBandDialog != nullptr || recordingDialog != nullptr; // it has its own buttons
        return windowOpen || session.isPlaying() || session.isRecording() || (writer != nullptr && writer->getNumParts() > 0);
    };
    studio.isAurisTalking = [this] {
        return (composerView != nullptr && composerView->isTurnRunning()) || (aurisCard != nullptr && aurisCard->isVisible());
    };
    studio.isAurisHere = [this] {
        const auto& state = askLine->getAurisState();
        return state.connected && ! state.switchedOff && state.mayChange;
    };
    studio.barsFor = [this](double startBeat, double endBeat) { return barsFor(session.getEdit(), startBeat, endBeat); };
    studio.partsToUpdate = [this] { return magentaParts->getUpdateLabel(magentaParts->getMisfits()); };
    studio.tempoLabel = [this](const juce::String& regionId) { return recordingTempo.labelFor(session.getEdit(), regionId); };
    studio.changed = [this] {
        juce::StringArray labels;

        for (const auto& step : nextSteps->getShown())
            labels.add(step.label);

        askLine->setNextSteps(labels);
    };
    nextSteps = std::make_unique<NextSteps>(std::move(studio));
    nextSteps->setEnabled(auris_settings::suggestsNext(ui_settings::file()));

    askLine->onNextStep = [this](int index) {
        const auto shown = nextSteps->getShown();

        if (! juce::isPositiveAndBelow(index, static_cast<int>(shown.size())))
            return;

        nextSteps->choose(shown[static_cast<std::size_t>(index)]);
        doNextStep(shown[static_cast<std::size_t>(index)]);
    };
}

void MainComponent::doNextStep(const NextStep& step)
{
    if (step.what == NextStep::Do::ask) {
        sendToAuris(step.words, {});
        return;
    }

    if (step.what == NextStep::Do::band || step.what == NextStep::Do::plain) {
        if (const auto request = PlainRequest::understand(step.what == NextStep::Do::band ? "add drums and bass" : step.words,
                                                          SongFacts::of(session, {})); request.has_value() && ! request->nothingToDo)
            doPlainRequest(*request);
        return;
    }

    if (step.what == NextStep::Do::chords) {
        const auto* clip = te::findClipForID(session.getEdit(), te::EditItemID::fromString(step.regionId));
        if (clip == nullptr)
            return;
        auto* arguments = new juce::DynamicObject();
        arguments->setProperty("clipId", step.regionId);
        arguments->setProperty("write", true);
        PlainRequest request;
        request.says = request.undoName = "Write Down the Chords";
        request.done = "The chords of " + clip->getName() + " are in the Chords lane.";
        request.steps = { { "kantus.chord.detect", juce::var(arguments) } };
        doPlainRequest(request);
        return;
    }

    if (step.what == NextStep::Do::tempo) {
        if (recordingTempo.apply(session.getEdit(), step.regionId)) {
            refreshAfterCommand();
            showNotice(TempoMapController(session.getEdit()).getNumTempoPoints() > 1 ? "The song follows your recording now, bar by bar."
                                                                                   : "The song follows your recording now.");
        }
        return;
    }

    if (step.what == NextStep::Do::update) {
        magentaParts->update(magentaParts->getMisfits());
        return;
    }

    std::vector<te::AudioTrack*> tracks;

    for (auto* track : te::getAudioTracks(session.getEdit()))
        if (track != nullptr && step.trackIds.contains(track->itemID.toString()))
            tracks.push_back(track);

    if (tracks.empty())
        return;

    if (step.what == NextStep::Do::write) {
        if (tracks.size() == 1) {
            writePart(*tracks.front(), placeFor(step));
            return;
        }

        if (auto* writer = session.getPartWriter())
            if (const auto band = writer->writeBand(step.trackIds, placeFor(step)); band.trackIds.isEmpty())
                showNotice(band.error);
        return;
    }

    auto& track = *tracks.front();
    const int index = te::getAudioTracks(session.getEdit()).indexOf(&track);
    selectTrack(index);

    if (arrangeView != nullptr)
        arrangeView->showTrack(index);

    if (step.what == NextStep::Do::recordAgain) {
        session.setPositionBeats(step.startBeat);
        commandRegistry.invoke("kantus.transport.toggleRecord");
        return;
    }

    if (step.what == NextStep::Do::playParts) {
        juce::Array<te::EditItemID> regions;
        for (auto* one : tracks)
            regions.addArray(PlayPartsWindow::regionsOf(*one));
        openPlayPartsWindow(regions);
        return;
    }

    if (step.what == NextStep::Do::toNotes || step.what == NextStep::Do::otherSound) {
        openRecordingWindow(te::findClipForID(session.getEdit(), te::EditItemID::fromString(step.regionId)),
                            step.what == NextStep::Do::toNotes);
        return;
    }

    const auto folderId = step.regionId.fromFirstOccurrenceOf("/", false, false);
    session.getProjectController().setTakeFolderExpanded(track, folderId, true);

    if (arrangeView != nullptr) {
        arrangeView->setSelectedTakeFolderId(track.itemID, folderId);
        arrangeView->refreshFromEdit();
    }
}

komites::PartWriter::Place MainComponent::placeFor(const NextStep& step) const
{
    auto place = komites::PartWriter::placeBetween(session.getEdit(), step.startBeat, step.endBeat);

    if (place.name == "Range")
        place.name = step.placeName;

    return place;
}

void MainComponent::showTalkState()
{
    using Talk = AskLineComponent::Talk;
    using State = SpokenRequest::State;
    const auto state = spokenRequest->getState();
    askLine->setTalk(state == State::listening          ? Talk::listening
                     : state == State::writing          ? Talk::writing
                     : spokenRequest->isInstalled()     ? Talk::ready
                                                        : Talk::unavailable,
                     spokenRequest->getLevel());
}

void MainComponent::openKomitesPlayerEditor(te::AudioTrack& track)
{
    if (headlessDialogMode) {
        noteDialogRequest("komitesPlayerEditor");
        return;
    }

    openKomitesPlayerEditorImpl(track);
}

void MainComponent::openKomitesPlayerEditorImpl(te::AudioTrack& track)
{
    dockedKomitesPlayerView.reset();

    juce::Component::SafePointer<MainComponent> safeThis(this);
    dockedKomitesPlayerView = std::make_unique<komites::KomitesPlayerEditorView>(session, track, laf);
    dockedKomitesPlayerView->onPlayerChanged = [safeThis] {
        if (safeThis == nullptr)
            return;

        if (safeThis->arrangeView != nullptr)
            safeThis->arrangeView->refreshFromEdit();

        safeThis->repaint();
    };
    dockedKomitesPlayerView->onNotice = [safeThis](const juce::String& message) {
        if (safeThis != nullptr)
            safeThis->showNotice(message);
    };
    dockedKomitesPlayerView->onAnotherVersion = [safeThis](const juce::String& trackId) {
        if (safeThis != nullptr)
            if (auto* at = te::findAudioTrackForID(safeThis->session.getEdit(), te::EditItemID::fromString(trackId)))
                safeThis->varyPlayer(*at);
    };
    dockedKomitesPlayerView->onChooseSound = [safeThis](const juce::String& trackId) {
        if (safeThis != nullptr)
            if (auto* at = te::findAudioTrackForID(safeThis->session.getEdit(), te::EditItemID::fromString(trackId)))
                safeThis->openSoundWindow(*at);
    };
    dockedKomitesPlayerView->getUpdateLabel = [safeThis](const juce::String& trackId) {
        return safeThis != nullptr && safeThis->magentaParts != nullptr ? safeThis->magentaParts->getUpdateLabelForPlayer(trackId)
                                                                       : juce::String();
    };
    dockedKomitesPlayerView->onUpdate = [safeThis](const juce::String& trackId) {
        if (safeThis != nullptr && safeThis->magentaParts != nullptr)
            safeThis->magentaParts->update(safeThis->magentaParts->getMisfits(trackId));
    };
    updateAurisState();
    dockedKomitesPlayerView->setLookAndFeel(&laf);
    addChildComponent(*dockedKomitesPlayerView);

    showBottomPane = true;
    activeBottomTab = BottomTab::sessionPlayer;
    updatePaneButtonStates();
    resized();
    repaint();
}

void MainComponent::openSectionsTab(int markerId)
{
    if (dockedSectionBandView == nullptr)
    {
        dockedSectionsViewport.setViewedComponent(nullptr, false);
        dockedSectionBandView = std::make_unique<komites::SectionBandView>(session, laf);

        juce::Component::SafePointer<MainComponent> safeThis(this);
        dockedSectionBandView->onSectionSelected = [safeThis](int id) {
            if (safeThis == nullptr)
                return;

            if (safeThis->arrangeView != nullptr)
                safeThis->arrangeView->selectSection(id);

            safeThis->repaint();
        };
        dockedSectionBandView->onChanged = [safeThis] {
            if (safeThis == nullptr)
                return;

            if (safeThis->arrangeView != nullptr)
                safeThis->arrangeView->refreshFromEdit();

            safeThis->syncFromSession();
            safeThis->repaint();
        };
        dockedSectionBandView->onNotice = [safeThis](const juce::String& message) {
            if (safeThis != nullptr)
                safeThis->showNotice(message);
        };
        dockedSectionBandView->onPlayFrom = [safeThis](double beat) {
            if (safeThis != nullptr)
                safeThis->playFrom(beat);
        };
        dockedSectionBandView->onRehearseSection = [safeThis](int id) {
            if (safeThis != nullptr)
                safeThis->startRehearsalForMarker(id);
        };
        dockedSectionBandView->setLookAndFeel(&laf);
        dockedSectionsViewport.setViewedComponent(dockedSectionBandView.get(), false);
    }

    if (markerId > 0)
    {
        dockedSectionBandView->setSelectedSection(markerId);

        if (arrangeView != nullptr)
            arrangeView->selectSection(markerId);
    }

    showBottomPane = true;
    activeBottomTab = BottomTab::sections;
    updatePaneButtonStates();
    resized();
    repaint();
}

bool MainComponent::isSectionsTabVisibleForTest() const noexcept
{
    return showBottomPane && activeBottomTab == BottomTab::sections
           && dockedSectionBandView != nullptr;
}

void MainComponent::freezeTrackInBackground(te::AudioTrack& track)
{
    // A running freeze owns the controller. Replacing it would stop that worker.
    if (freezeController != nullptr && freezeController->isRunning()) {
        showNotice("Kantus is freezing another track. Wait until it is done, or choose Stop Freezing in the Track menu.");
        return;
    }

    if (session.isRecording()) {
        showNotice("Stop recording first.");
        return;
    }

    // A frozen player can't be live: take it off live before its audio is rendered.
    const bool isPlayer = komites::KomitesController::isPlayerTrack(track);
    if (isPlayer)
        if (auto* controller = session.getKomitesController()) {
            undo::beginTransaction(track.edit, "Play the Takes");
            controller->takeOffLiveForFreeze(track);
        }
    showNotice("Freezing " + track.getName() + "...");

    if (freezeController == nullptr)
        freezeController = std::make_unique<FreezeController>(session.getEdit());

    juce::Component::SafePointer<MainComponent> safeThis(this);
    const auto name = track.getName();
    freezeController->freezeAsync(track, true, false,
                                  [safeThis, name](bool ok, juce::String error) {
                                      if (safeThis == nullptr)
                                          return;

                                      safeThis->refreshAfterCommand();

                                      safeThis->showNotice(ok ? name + " is frozen now."
                                                           : error.isNotEmpty() ? error
                                                                                : "Could not freeze " + name + ".");
                                  });
}

void MainComponent::unfreezeTrack(te::AudioTrack& track)
{
    if (freezeController != nullptr && freezeController->isRunning()) {
        showNotice("Kantus is freezing another track. Wait until it is done, or choose Stop Freezing in the Track menu.");
        return;
    }

    if (freezeController == nullptr)
        freezeController = std::make_unique<FreezeController>(session.getEdit());

    freezeController->unfreezeTrack(track);
    refreshAfterCommand();
}

void MainComponent::writePart(te::AudioTrack& track, const komites::PartWriter::Place& place)
{
    auto* writer = session.getPartWriter();

    if (writer == nullptr)
        return;

    juce::String error;
    showNotice(writer->write(track, place, error)
                   ? track.getName() + " is writing " + komites::PartWriter::phraseFor(place) + "."
                   : error);
}

void MainComponent::writePartHere()
{
    auto* track = getSelectedTrack();

    if (track == nullptr || !komites::KomitesController::isPlayerTrack(*track))
        return;

    if (const auto place = komites::PartWriter::currentPlace(session.getEdit()))
        writePart(*track, *place);
    else
        showNotice("Add a section, set a cycle or record something first.");
}

void MainComponent::setUpMagentaParts()
{
    MagentaParts::Window window;
    window.refresh = [this] {
        if (arrangeView != nullptr)
            arrangeView->refreshFromEdit();

        syncFromSession();
    };
    window.showTake = [this](const juce::String& trackId, const juce::String& folderId) {
        if (arrangeView != nullptr)
            arrangeView->setSelectedTakeFolderId(te::EditItemID::fromString(trackId), folderId);
    };
    window.notice = [this](const juce::String& message, const juce::String& action, std::function<void()> act) {
        if (action.isEmpty())
            showNotice(message);
        else
            showNotice(message, action, std::move(act));
    };
    window.play = [this] {
        if (! session.isPlaying())
            commandRegistry.invoke("kantus.transport.togglePlay");
    };
    magentaParts = std::make_unique<MagentaParts>(session, arrangeView.get(), std::move(window));

    if (arrangeView != nullptr) {
        arrangeView->getUpdateLabel = [this](const juce::String& trackId) { return magentaParts->getUpdateLabelForPlayer(trackId); };
        arrangeView->onUpdateParts = [this](const juce::String& trackId) { magentaParts->update(magentaParts->getMisfits(trackId)); };
    }
}

te::AudioTrack* MainComponent::resolveJamPlayer() const
{
    auto* controller = session.getKomitesController();

    if (controller == nullptr)
        return nullptr;

    auto isPlayer = [](te::AudioTrack* track) {
        return track != nullptr && komites::KomitesController::isPlayerTrack(*track);
    };

    if (auto* selected = getSelectedTrack(); isPlayer(selected))
        return selected;

    if (lastKomitesPlayerId.isValid()) {
        auto* remembered = dynamic_cast<te::AudioTrack*>(
            te::findTrackForID(session.getEdit(), lastKomitesPlayerId));

        if (isPlayer(remembered))
            return remembered;
    }

    const auto players = controller->getPlayerTracks();
    return players.isEmpty() ? nullptr : players.getUnchecked(0);
}

void MainComponent::toggleJam()
{
    auto* service = session.getKomitesService();

    if (service == nullptr)
        return;

    if (service->isJam()) {
        endJam();
        return;
    }

    if (session.isPlaying())
        return;

    service->setJam(true);
    openJamImpl(resolveJamPlayer());
}

void MainComponent::openJamImpl(te::AudioTrack* player)
{
    dockedJamViewport.setViewedComponent(nullptr, false);
    dockedJamView.reset();

    const auto playerId = player != nullptr ? player->itemID : te::EditItemID();
    dockedJamView = std::make_unique<komites::KomitesJamView>(session, laf, playerId);

    juce::Component::SafePointer<MainComponent> safeThis(this);
    dockedJamView->onJamEnded = [safeThis] {
        if (safeThis != nullptr)
            safeThis->endJam();
    };
    dockedJamView->onNewPlayer = [safeThis] {
        if (safeThis != nullptr)
            safeThis->openNewTracksSheet(NewTracksRequest::Kind::komitesPlayer);
    };
    dockedJamView->onNotice = [safeThis](const juce::String& message) {
        if (safeThis != nullptr)
            safeThis->showNotice(message);
    };
    dockedJamView->onHeightChanged = [safeThis] {
        if (safeThis != nullptr)
            safeThis->resized();
    };
    dockedJamView->onChanged = [safeThis] {
        if (safeThis == nullptr)
            return;

        if (safeThis->arrangeView != nullptr)
            safeThis->arrangeView->refreshFromEdit();

        safeThis->syncFromSession();
        safeThis->repaint();
    };
    dockedJamView->setLookAndFeel(&laf);
    dockedJamViewport.setViewedComponent(dockedJamView.get(), false);

    if (player != nullptr) {
        lastKomitesPlayerId = player->itemID;
        if (! session.getProjectController().isTrackMonitoring(*player))
            session.getProjectController().clickTrackMonitoring(*player, true);
    }

    jamTabActive = true;
    showBottomPane = true;
    activeBottomTab = BottomTab::jam;
    updatePaneButtonStates();
    resized();
    repaint();
}

void MainComponent::endJam()
{
    if (auto* service = session.getKomitesService())
        service->setJam(false);

    closeJamTab();
}

void MainComponent::closeJamTab()
{
    if (!jamTabActive && dockedJamView == nullptr && activeBottomTab != BottomTab::jam)
        return;

    jamTabActive = false;
    dockedJamViewport.setViewedComponent(nullptr, false);
    dockedJamView.reset();

    if (activeBottomTab == BottomTab::jam)
        activeBottomTab = dockedKomitesPlayerView != nullptr ? BottomTab::sessionPlayer
                                                             : BottomTab::mixer;

    updatePaneButtonStates();
    resized();
    repaint();
}

void MainComponent::followJamState()
{
    auto* service = session.getKomitesService();

    if (service == nullptr)
        return;

    if (!service->isJam()) {
        if (jamTabActive)
            closeJamTab();

        return;
    }

    // Jam started from the command, the MCP tool or a pad: the tab follows it.
    if (!jamTabActive)
        openJamImpl(resolveJamPlayer());

    // The first player of the jam, or another one when that player is gone.
    if (dockedJamView != nullptr && te::findTrackForID(session.getEdit(), dockedJamView->getPlayerId()) == nullptr)
        if (auto* player = resolveJamPlayer())
            dockedJamView->setPlayer(player->itemID);

    if (session.isPlaying()) {
        service->setJam(false);
        closeJamTab();
    }
}

bool MainComponent::hasKomitesPlayerEditorForTest() const noexcept
{
    return dockedKomitesPlayerView != nullptr;
}

te::EditItemID MainComponent::getKomitesPlayerEditorTrackIdForTest() const noexcept
{
    return dockedKomitesPlayerView != nullptr ? dockedKomitesPlayerView->getTrackId() : te::EditItemID();
}

void MainComponent::openKomitesPlayerEditorForTest(te::AudioTrack& track)
{
    openKomitesPlayerEditorImpl(track);
}

bool MainComponent::handleKomitesKnobForTest(int controllerNumber, int value)
{
    AudioSession::MidiLearnEvent event;
    event.number = controllerNumber;
    event.value = value;
    return handleKomitesKnobEvent(event);
}

bool MainComponent::handleKomitesNoteForTest(int channel, int note, int velocity)
{
    AudioSession::MidiLearnEvent event;
    event.isNote = true;
    event.channel = channel;
    event.number = note;
    event.value = velocity;
    return handleKomitesKnobEvent(event);
}

void MainComponent::runJamFollowTickForTest()
{
    followJamState();
}

void MainComponent::openAudioEditor(te::WaveAudioClip* audioClip)
{
    if (audioClip == nullptr)
        return;

    if (headlessDialogMode) {
        noteDialogRequest("audioEditor");
        return;
    }

    audioEditorWindow.reset();
    dockedAudioView.reset();

    juce::Component::SafePointer<MainComponent> safeThis(this);
    dockedAudioView = std::make_unique<AudioTrackEditorView>(session.getEdit(), *audioClip, laf);
    dockedAudioView->onRegionChanged = [safeThis] {
        if (safeThis != nullptr) {
            if (safeThis->arrangeView != nullptr)
                safeThis->arrangeView->refreshFromEdit();
            if (safeThis->regionInspector != nullptr)
                safeThis->regionInspector->refreshValues();
            safeThis->syncFromSession();
            safeThis->repaint();
        }
    };
    dockedAudioView->onAudioToMidiRequested = [safeThis](te::WaveAudioClip* clip) {
        if (safeThis != nullptr)
            safeThis->openRecordingWindow(clip, false);
    };
    dockedAudioView->setLookAndFeel(&laf);
    addChildComponent(*dockedAudioView);

    showBottomPane = true;
    activeBottomTab = BottomTab::audioTrack;
    updatePaneButtonStates();
    resized();
    repaint();
}

void MainComponent::openStemSeparationWindow()
{
    if (headlessDialogMode) {
        noteDialogRequest("stemSeparation");
        return;
    }

    if (stemSeparationWindow != nullptr) {
        stemSeparationWindow->toFront(true);
        return;
    }

    juce::Component::SafePointer<MainComponent> safeThis(this);
    auto* content = new StemSeparationWindow(session, laf, [safeThis] {
        if (safeThis != nullptr)
            safeThis->refreshAfterCommand();
    });
    content->setLookAndFeel(&laf);

    stemSeparationWindow = openToolWindow("Split audio into stems", content, [this] { stemSeparationWindow.reset(); });
}

void MainComponent::openSongSketchWindow(te::WaveAudioClip* clip)
{
    if (clip == nullptr)
        return;

    closeRecordingWindow();

    juce::Component::SafePointer<MainComponent> safeThis(this);
    auto* content = new HumToBandDialog(session, clip->itemID, AudioToMidiMode::melodyMonophonic, laf,
                                        [safeThis] {
                                            if (safeThis != nullptr)
                                                safeThis->refreshAfterCommand();
                                        },
                                        true,
                                        ! headlessDialogMode);
    content->setLookAndFeel(&laf);
    content->onHumAgain = [safeThis, clipId = clip->itemID] {
        // The window can't close from inside its own button.
        juce::MessageManager::callAsync([safeThis, clipId] {
            if (safeThis != nullptr)
                safeThis->humAgain(clipId);
        });
    };
    humToBandDialog = content;

    if (headlessDialogMode) {
        noteDialogRequest("humToBand");
        headlessHumToBandDialog.reset(content);
        return;
    }

    showRecordingWindow("Make a song from your hum", content);
}

void MainComponent::humAgain(te::EditItemID oldHum)
{
    closeRecordingWindow();
    const auto result = session.getSketchController().startAgain(oldHum);
    noticeAfterHumStart(result.ok, result.message);
}

void MainComponent::noticeAfterHumStart(bool listening, const juce::String& problem)
{
    if (listening)
        showNotice("Listening. Hum your idea, then press Shift+V or Space to stop.");
    else if (problem.isNotEmpty())
        showNotice(problem);
}

void MainComponent::openRecordingWindow(te::Clip* clip, bool midiSection, AudioToMidiMode midiMode)
{
    const bool notes = dynamic_cast<te::MidiClip*>(clip) != nullptr;
    if (! notes && dynamic_cast<te::WaveAudioClip*>(clip) == nullptr)
        return;

    closeRecordingWindow();

    juce::Component::SafePointer<MainComponent> safeThis(this);
    auto* content = new RecordingDialog(session, clip->itemID,
                                        midiSection ? RecordingDialog::Section::midi
                                                    : RecordingDialog::Section::generatedAudio,
                                        midiMode, laf,
                                        [safeThis] {
                                            if (safeThis != nullptr) {
                                                safeThis->refreshAfterCommand();
                                                safeThis->selectNewInstrumentTake();
                                            }
                                        },
                                        ! headlessDialogMode);
    content->setLookAndFeel(&laf);
    recordingDialog = content;

    if (headlessDialogMode) {
        noteDialogRequest("recording");
        headlessRecordingDialog.reset(content);
        return;
    }

    const auto name = clip->getName();
    const juce::String title = notes ? "Play It with Magenta" : "Convert Audio";
    showRecordingWindow(name.isNotEmpty() ? title + ": " + name : title, content);
    content->takeFocus();
}

juce::Array<te::EditItemID> MainComponent::getSelectedParts() const
{
    juce::Array<te::EditItemID> regions;
    juce::Array<te::Track*> tracks;
    if (arrangeView != nullptr)
        for (auto* clip : arrangeView->getSelectedClipsSnapshot())
            if (auto* notes = dynamic_cast<te::MidiClip*>(clip); notes != nullptr && notes->getSequence().getNumNotes() > 0) {
                regions.add(notes->itemID);
                tracks.addIfNotAlreadyThere(notes->getTrack());
            }
    if (tracks.size() < 2)
        regions.clear();
    return regions;
}

void MainComponent::openPlayPartsWindow(const juce::Array<te::EditItemID>& regions)
{
    if (regions.isEmpty())
        return;

    closeRecordingWindow();
    juce::Component::SafePointer<MainComponent> safeThis(this);
    auto* content = new PlayPartsWindow(session, laf, regions, [safeThis] {
        if (safeThis != nullptr)
            safeThis->refreshAfterCommand();
    });
    content->setLookAndFeel(&laf);
    playPartsWindow = content;

    if (headlessDialogMode) {
        noteDialogRequest("playParts");
        headlessPlayPartsWindow.reset(content);
        return;
    }

    showRecordingWindow("Play the parts with Magenta", content);
}

void MainComponent::selectNewInstrumentTake()
{
    if (recordingDialog == nullptr || recordingDialog->getSection() != RecordingDialog::Section::generatedAudio)
        return;

    const auto& imitation = recordingDialog->getGeneratedPanel().getImitation();

    for (auto* track : te::getAudioTracks(session.getEdit()))
        if (track->itemID.toString() == imitation.getTrackId()) {
            selectTrack(te::getAudioTracks(session.getEdit()).indexOf(track));
            if (arrangeView != nullptr) {
                arrangeView->selectSingleClip({}); // the recording is no longer what is selected
                arrangeView->setSelectedTakeFolderId(track->itemID, imitation.getFolderId());
            }
            return;
        }
}

void MainComponent::closeRecordingWindow()
{
    humToBandDialog = nullptr;
    recordingDialog = nullptr;
    playPartsWindow = nullptr;
    headlessPlayPartsWindow.reset();
    humToBandWindow.reset();
    headlessHumToBandDialog.reset();
    headlessRecordingDialog.reset();
}

void MainComponent::showRecordingWindow(const juce::String& title, juce::Component* content)
{
    humToBandWindow = openToolWindow(title, content, [this] { closeRecordingWindow(); }, true);
    humToBandWindow->removeKeyListener(this); // it records and plays by itself
}

void MainComponent::toggleTuner()
{
    if (tunerWindow != nullptr) {
        tunerWindow.reset();
        return;
    }

    // The selected track's input, or the first one when that track has none.
    juce::Component::SafePointer<MainComponent> safeThis(this);
    auto chooseInput = [safeThis] {
        ProjectController::TrackInput input;
        if (safeThis != nullptr)
            if (auto* track = safeThis->getSelectedTrack())
                input = safeThis->session.getProjectController().getTrackInput(*track);
        return input.isNone() ? ProjectController::TrackInput { 0, false } : input;
    };

    tunerWindow = openToolWindow("Tuner", new TunerComponent(session, laf, chooseInput),
                                 [this] { tunerWindow.reset(); });
}

void MainComponent::popOutMixerWindow()
{
    if (mixerView == nullptr)
        return;

    if (mixerPopOutWindow != nullptr) {
        putMixerBack();
        return;
    }

    removeChildComponent(mixerView.get());
    mixerView->setEmbeddedLeftInset(0);
    mixerView->setInOwnWindow(true);
    mixerView->setVisible(true);

    const int winW = px(norma::core::space::s48 * 18.0f);
    const int winH = px(norma::core::space::s48 * 11.5f);

    mixerPopOutWindow = std::make_unique<DetachedPaneWindow>(
        juce::String::fromUTF8("Kantus \xc2\xb7 Mixer"),
        NormaLookAndFeel::colour(laf.theme().surface_chrome),
        laf.isDark(),
        *mixerView,
        winW,
        winH,
        laf,
        static_cast<juce::KeyListener&>(*this),
        ! headlessDialogMode,
        [this] { putMixerBack(); });

    if (showBottomPane && activeBottomTab == BottomTab::mixer)
        showBottomPane = false;

    updatePaneButtonStates();
    resized();
    repaint();
}

juce::Component* MainComponent::getMixerViewForTest() const noexcept { return mixerView.get(); }
juce::Component* MainComponent::getPianoRollViewForTest() const noexcept { return pianoRollView.get(); }

void MainComponent::putMixerBack()
{
    mixerPopOutWindow.reset();
    if (mixerView != nullptr) {
        mixerView->setInOwnWindow(false);
        addChildComponent(*mixerView);
    }
    showBottomPane = true;
    activeBottomTab = BottomTab::mixer;
    updatePaneButtonStates();
    resized();
    repaint();
}

void MainComponent::popOutPianoRollWindow()
{
    if (pianoRollView == nullptr)
        return;

    if (pianoRollPopOutWindow != nullptr) {
        putPianoRollBack();
        return;
    }

    removeChildComponent(pianoRollView.get());
    pianoRollView->setInOwnWindow(true);
    pianoRollView->setVisible(true);

    const int winW = px(norma::core::space::s48 * 20.0f);
    const int winH = px(norma::core::space::s48 * 12.0f);

    pianoRollPopOutWindow = std::make_unique<DetachedPaneWindow>(
        juce::String::fromUTF8("Kantus \xc2\xb7 Piano Roll"),
        NormaLookAndFeel::colour(laf.theme().surface_chrome),
        laf.isDark(),
        *pianoRollView,
        winW,
        winH,
        laf,
        static_cast<juce::KeyListener&>(*this),
        ! headlessDialogMode,
        [this] { putPianoRollBack(); });

    if (showBottomPane && activeBottomTab == BottomTab::editor)
        showBottomPane = false;

    updatePaneButtonStates();
    resized();
    repaint();
}

void MainComponent::putPianoRollBack()
{
    pianoRollPopOutWindow.reset();
    if (pianoRollView != nullptr) {
        pianoRollView->setInOwnWindow(false);
        addChildComponent(*pianoRollView);
    }
    showBottomPane = true;
    activeBottomTab = BottomTab::editor;
    updatePaneButtonStates();
    resized();
    repaint();
}

void MainComponent::saveProjectInteractive()
{
    // Ctrl+S saves the main project file in place when it has one, otherwise Save As.
    saveProjectThen(nullptr);
}

void MainComponent::saveProjectAsInteractive(const juce::String& name)
{
    juce::Component::SafePointer<MainComponent> safeThis(this);
    promptForSaveTarget([safeThis](const juce::File& target) {
        if (safeThis != nullptr)
            safeThis->performSaveToFile(target, true, nullptr);
    }, name);
}

void MainComponent::promptForSaveTarget(std::function<void(const juce::File&)> onChosen, const juce::String& name)
{
    if (headlessDialogMode) {
        noteDialogRequest("kantus.file.saveAs");
        return;
    }

    projectFileChooser = std::make_unique<juce::FileChooser>(
        "Save Song",
        project_files::suggestedTarget(session.getSessionSafety().getProjectFile(),
                                       recent_projects::projectsFolder(ui_settings::file()), name),
        juce::String("*") + project_files::extension);

    projectFileChooser->launchAsync(
        project_files::saveWindowFlags,
        [onChosen = std::move(onChosen)](const juce::FileChooser& chooser) {
            if (chooser.getResult() == juce::File{})
                return; // cancelled: the caller must not continue

            const auto target = project_files::targetFor(chooser.getResult());

            const bool nonEmptyExisting = target.existsAsFile()
                                          || (target.isDirectory()
                                              && target.getNumberOfChildFiles(
                                                     juce::File::findFilesAndDirectories, "*") > 0);
            if (! nonEmptyExisting || ! onChosen) {
                if (onChosen)
                    onChosen(target);
                return;
            }

            const auto options = juce::MessageBoxOptions()
                .withIconType(juce::MessageBoxIconType::QuestionIcon)
                .withTitle("Replace this song?")
                .withMessage("A file or folder named \"" + target.getFileName()
                             + "\" is already there.")
                .withButton("Replace", 1)
                .withButton("Cancel", 0);

            juce::AlertWindow::showAsync(options, [onChosen = std::move(onChosen), target](int result) {
                if (result == 1 && onChosen)
                    onChosen(target);
            });
        });
}

void MainComponent::saveProjectThen(std::function<void()> onSuccess)
{
    const auto existing = session.getSessionSafety().getProjectFile();
    if (existing != juce::File{}) {
        performSaveToFile(existing, true, std::move(onSuccess));
        return;
    }

    juce::Component::SafePointer<MainComponent> safeThis(this);
    promptForSaveTarget([safeThis, onSuccess = std::move(onSuccess)](const juce::File& target) {
        if (safeThis != nullptr)
            safeThis->performSaveToFile(target, true, onSuccess);
    });
}

void MainComponent::waitForPendingSaveForTest()
{
    session.getSessionSafety().waitForAutosaveWrite();
    if (auto* mm = juce::MessageManager::getInstanceWithoutCreating())
        mm->runDispatchLoopUntil(50);
}

void MainComponent::performSaveToFile(const juce::File& target, bool markSaved, std::function<void()> onSuccess)
{
    const ScopedMessageTask task("save project");
    auto& safety = session.getSessionSafety();

    const bool isPlainEdit = !target.isDirectory() && target.hasFileExtension("tracktionedit");
    const auto previousProject = safety.getProjectFile();
    const auto settingsFile = ui_settings::file();

    auto postWriteTask = [target, previousProject, settingsFile, markSaved]() {
        if (markSaved) {
            if (previousProject != target)
                SessionSafety::deleteAutosaveForProject(previousProject);

            // They were copied into the saved song.
            if (previousProject == juce::File{})
                CommentStore::setAsideUnsavedSong();

            SessionSafety::deleteAutosaveForProject(target);
            const auto untitled = SessionSafety::getAutosaveFileForProject({});
            if (untitled != juce::File{} && untitled != SessionSafety::getAutosaveFileForProject(target))
                SessionSafety::deleteAutosaveForProject({});
        }
        recent_projects::add(settingsFile, target);
    };

    juce::Component::SafePointer<MainComponent> safeThis(this);
    auto onComplete = [safeThis, target, onSuccess = std::move(onSuccess)](bool ok) mutable {
        if (safeThis == nullptr)
            return;

        if (!ok) {
            safeThis->showSaveFailure(target);
            return;
        }

        // SessionSafety completes the session update only when the save still belongs
        // to the current Edit/session; the title and views follow whatever state is left.
        safeThis->updateWindowTitle();
        safeThis->repaint();

        if (onSuccess)
            onSuccess();
    };

    if (!safety.requestManualSave(target, isPlainEdit, markSaved,
                                  std::move(postWriteTask), std::move(onComplete))) {
        showSaveFailure(target);
    }
}

void MainComponent::showSaveFailure(const juce::File& target)
{
    juce::AlertWindow::showAsync(
        juce::MessageBoxOptions()
            .withIconType(juce::MessageBoxIconType::WarningIcon)
            .withTitle("Not saved")
            .withMessage("Kantus could not save the song here:\n\n" + target.getFullPathName()
                         + "\n\nThe song you saved before is unchanged.")
            .withButton("OK", 1),
        nullptr);
}

juce::String MainComponent::getProjectDisplayName() const
{
    const auto file = session.getSessionSafety().getProjectFile();
    return file != juce::File{} ? file.getFileNameWithoutExtension()
                                : juce::String(SessionSafety::kUntitledProjectName);
}

void MainComponent::confirmDiscardChanges(const juce::String& actionLabel, std::function<void()> onProceed)
{
    auto& safety = session.getSessionSafety();
    if (!safety.isDirty()) {
        if (onProceed)
            onProceed();
        return;
    }

    if (headlessDialogMode) {
        noteDialogRequest("kantus.prompt.unsavedChanges");
        return;
    }

    juce::Component::SafePointer<MainComponent> safeThis(this);
    const auto options = juce::MessageBoxOptions()
        .withIconType(juce::MessageBoxIconType::QuestionIcon)
        .withTitle("Unsaved changes")
        .withMessage("Save changes to \"" + getProjectDisplayName() + "\" before " + actionLabel + "?")
        .withButton("Save", 1)
        .withButton("Don't save", 2)
        .withButton("Cancel", 0);

    juce::AlertWindow::showAsync(options, [safeThis, onProceed = std::move(onProceed)](int result) {
        if (safeThis == nullptr)
            return;

        if (result == 1) {
            safeThis->saveProjectThen(onProceed);
        } else if (result == 2) {
            // Keep the document dirty and its autosave until the new document replaces it;
            // a cancelled chooser or a failed open leaves the current project intact.
            if (onProceed)
                onProceed();
        }
        // 0 (Cancel) and -1 (dismissed) keep the session as it is.
    });
}

void MainComponent::startEmptySong()
{
    const ScopedDocumentRefresh guard(inDocumentRefresh);
    // Stop freezes, exports and render jobs before the tracks they read are deleted.
    session.cancelAllBackgroundWork();
    session.getProjectController().resetToEmptyProject(session.getPluginHostManager(),
                                                       ProjectController::FirstTracks::none);
    session.forgetWhatWasPlayed();
    session.getSessionSafety().markClean();
    refreshViewsAfterDocumentChange(true);
}

void MainComponent::newProject()
{
    juce::Component::SafePointer<MainComponent> safeThis(this);
    confirmDiscardChanges("starting a new one", [safeThis] {
        if (safeThis == nullptr)
            return;

        auto& safety = safeThis->session.getSessionSafety();
        // Any save still in flight belongs to the old document.
        safety.bumpSessionGeneration();
        safeThis->startEmptySong();
        // The new document has replaced the old one: drop the outgoing autosave and baseline.
        safety.discardUnsavedChanges();
        safety.setProjectFile({});
        safety.markClean();
        safeThis->controlBarConfig = ControlBarModel::StateStore::readUserDefault();
        safeThis->controlBarConfig.setEnabled("komitesLive", true);
        ControlBarModel::StateStore::write(safeThis->session.getEdit().state,
                                           safeThis->controlBarConfig);
        safeThis->refreshViewsAfterDocumentChange(true);
        safeThis->updateWindowTitle();
    });
}

void MainComponent::chooseAndOpenProject()
{
    if (headlessDialogMode) {
        noteDialogRequest("kantus.file.openProject");
        return;
    }

    projectFileChooser = std::make_unique<juce::FileChooser>(
        "Open song",
        recent_projects::projectsFolder(ui_settings::file()),
        "*.kantus;*.tracktionedit");

    juce::Component::SafePointer<MainComponent> safeThis(this);
    projectFileChooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectDirectories,
        [safeThis](const juce::FileChooser& chooser) {
            if (safeThis == nullptr)
                return;
            const auto target = chooser.getResult();
            if (target == juce::File{})
                return;

            safeThis->openProjectFile(target);
        });
}

std::unique_ptr<te::Edit> MainComponent::replaceDocumentEdit(std::unique_ptr<te::Edit> loaded)
{
    const ScopedDocumentRefresh guard(inDocumentRefresh);
    return session.replaceEdit(std::move(loaded));
}

juce::StringArray MainComponent::noticesForOpenedSong()
{
    juce::StringArray notices { session.getProjectController().getLoadedFormatWarning(),
                                session.getProjectController().getMissingReferencesNotice() };
    if (! review_comments::isShown(ui_settings::file())) {
        auto& edit = session.getEdit();
        CommentStore commentStore(edit, CommentStore::pathForEdit(edit));
        commentStore.load();
        notices.add(hiddenReviewCommentsNotice(static_cast<int>(commentStore.getAll().size())));
    }
    notices.removeEmptyStrings();
    return notices;
}

bool MainComponent::openProjectFile(const juce::File& target)
{
    const ScopedMessageTask task("open project");
    if (auto loaded = session.getProjectController().loadProjectBundle(target)) {
        auto& safety = session.getSessionSafety();
        // The load succeeded, so the outgoing document is really being replaced now.
        if (safety.isDirty())
            safety.discardUnsavedChanges();
        const auto outgoing = replaceDocumentEdit(std::move(loaded));
        safety.setProjectFile(target);
        safety.markClean();
        recent_projects::add(ui_settings::file(), target);
        refreshViewsAfterDocumentChange(true);

        if (const auto notices = noticesForOpenedSong(); ! notices.isEmpty())
            showNotice(notices.joinIntoString("\n"));

        const auto recovery = SessionSafety::findRecovery(target);
        if (recovery.isValid())
            promptForRecovery(recovery, nullptr);
        return true;
    }

    showNotice("Could not open " + target.getFileName() + ". This song stays open.");
    return false;
}

void MainComponent::openRecentProject(const juce::File& target)
{
    if (! target.exists()) {
        recent_projects::remove(ui_settings::file(), target);
        showNotice("Could not find " + target.getFileName() + ". It is no longer in Open Recent.");
        return;
    }

    juce::Component::SafePointer<MainComponent> safeThis(this);
    confirmDiscardChanges("opening another song", [safeThis, target] {
        if (safeThis != nullptr)
            safeThis->openProjectFile(target);
    });
}

void MainComponent::openProjectInteractive()
{
    juce::Component::SafePointer<MainComponent> safeThis(this);
    confirmDiscardChanges("opening another song", [safeThis] {
        if (safeThis != nullptr)
            safeThis->chooseAndOpenProject();
    });
}

std::unique_ptr<juce::AlertWindow> MainComponent::createRecoveryWindow(const SessionSafety::RecoveryInfo& info)
{
    const auto when = info.autosaveTime.formatted("%d %B, %H:%M").trimCharactersAtStart("0");
    const auto what = info.hasProjectFile
                          ? "Kantus kept a newer copy of \"" + info.projectFile.getFileNameWithoutExtension() + "\", from " + when + "."
                          : "Kantus kept a song that was never saved, from " + when + ".";

    auto window = std::make_unique<juce::AlertWindow>("Bring back unsaved work?",
                                                      what + "\n\nIf you throw it away, it goes to the Recycle Bin.",
                                                      juce::MessageBoxIconType::QuestionIcon);
    window->addButton("Bring it back", 1, juce::KeyPress(juce::KeyPress::returnKey), juce::KeyPress(juce::KeyPress::escapeKey));
    window->addButton("Throw it away", 2);
    return window;
}

void MainComponent::promptForRecovery(const SessionSafety::RecoveryInfo& info, std::function<void()> afterChoice)
{
    if (recoveryPromptActive)
        return;

    recoveryPromptActive = true;

    juce::Component::SafePointer<MainComponent> safeThis(this);
    const auto projectName = info.hasProjectFile ? info.projectFile.getFileNameWithoutExtension()
                                                 : juce::String(SessionSafety::kUntitledProjectName);

    createRecoveryWindow(info).release()->enterModalState(true, juce::ModalCallbackFunction::create(
        [safeThis, info, projectName, afterChoice = std::move(afterChoice)](int result) {
            if (safeThis == nullptr)
                return;

            safeThis->recoveryPromptActive = false;

            if (result == 1) {
                if (! safeThis->recoverAutosave(info))
                    safeThis->showNotice("Could not open " + projectName + ". This song stays open.");
            } else if (result == 2 && ! info.autosaveFile.moveToTrash()) {
                // It stays where it is, so Kantus asks again next time.
                safeThis->showNotice("The unsaved copy couldn't be moved to the Recycle Bin. Kantus asks again next time.");
            }

            if (afterChoice)
                afterChoice();
        }), true);
}

bool MainComponent::recoverAutosave(const SessionSafety::RecoveryInfo& info)
{
    auto loaded = session.getProjectController().loadProjectBundle(info.autosaveFile);
    if (loaded == nullptr)
        return false;

    const auto outgoing = replaceDocumentEdit(std::move(loaded));
    session.getSessionSafety().setProjectFile(info.projectFile);
    session.getSessionSafety().markEdited();
    if (info.hasProjectFile)
        recent_projects::add(ui_settings::file(), info.projectFile);
    refreshViewsAfterDocumentChange(true);
    updateWindowTitle();

    if (const auto notices = noticesForOpenedSong(); ! notices.isEmpty())
        showNotice(notices.joinIntoString("\n"));
    return true;
}

void MainComponent::checkForRecoveryOnStartup()
{
    const auto pending = SessionSafety::findPendingStartupRecovery();
    if (pending.isValid())
        promptForRecovery(pending, nullptr);
}

void MainComponent::reopenLastProjectOnStartup()
{
    if (SessionSafety::findPendingStartupRecovery().isValid())
        return;

    if (! startup_settings::reopenLastProject(ui_settings::file()))
        return;

    const auto recents = recent_projects::load(ui_settings::file());
    if (recents.isEmpty())
        return;

    const auto target = recents.getFirst();
    if (! target.exists())
        return; // moved or deleted: start as usual, without an error at launch

    const auto projectName = target.getFileNameWithoutExtension();
    const auto settings = ui_settings::file();

    if (startup_settings::songBeingOpened(settings) == target.getFullPathName()) {
        startup_settings::setSongBeingOpened(settings, {});
        showNotice("Kantus closed unexpectedly while it opened " + projectName
                   + ", so it starts with an empty song this time. File > Open Recent opens it again.");
        return;
    }

    startup_settings::setSongBeingOpened(settings, target.getFullPathName());
    // Its sound starts a moment later, and that can go wrong too.
    juce::Component::SafePointer<MainComponent> safeThis(this);
    juce::Timer::callAfterDelay(5000, [safeThis, settings] {
        if (safeThis != nullptr)
            startup_settings::setSongBeingOpened(settings, {});
    });

    if (openProjectFile(target) && noticesForOpenedSong().isEmpty())
        showNotice("Opened " + projectName + ". Ctrl+N starts a new song.");
}

void MainComponent::requestApplicationQuit()
{
    if (quitPromptActive)
        return;

    // The change belongs in the song, whatever is playing right now.
    if (aurisWork != nullptr) {
        aurisWork->leaveBefore();
        aurisWork->tick();
    }

    auto& safety = session.getSessionSafety();

    if (!safety.isDirty()) {
        safety.markSessionClean();
        performApplicationQuit();
        return;
    }

    quitPromptActive = true;

    if (headlessDialogMode) {
        quitPromptActive = false;
        noteDialogRequest("kantus.prompt.quit");
        return;
    }

    juce::Component::SafePointer<MainComponent> safeThis(this);
    const auto options = juce::MessageBoxOptions()
        .withIconType(juce::MessageBoxIconType::QuestionIcon)
        .withTitle("Unsaved changes")
        .withMessage("Save changes to \"" + getProjectDisplayName() + "\" before closing?")
        .withButton("Save", 1)
        .withButton("Don't save", 2)
        .withButton("Cancel", 0);

    juce::AlertWindow::showAsync(options, [safeThis](int result) {
        if (safeThis == nullptr)
            return;

        safeThis->quitPromptActive = false;

        if (result == 1) {
            safeThis->saveProjectThen([safeThis] {
                if (safeThis == nullptr)
                    return;
                safeThis->session.getSessionSafety().markSessionClean();
                safeThis->performApplicationQuit();
            });
        } else if (result == 2) {
            safeThis->session.getSessionSafety().discardUnsavedChanges();
            safeThis->performApplicationQuit();
        }
    });
}

void MainComponent::performApplicationQuit()
{
    // Cancel and join any active freeze before unlinking files: a running render still owns
    // its output file, and deleting it under the worker leaves a half-written freeze behind.
    if (freezeController != nullptr) {
        freezeController->cancelFreeze();
        freezeController.reset();
    }

    if (!headlessDialogMode)
        FreezeController::cleanOrphanedFiles(session.getEdit());

    if (applicationQuitAction != nullptr) {
        applicationQuitAction();
        return;
    }

    if (auto* app = juce::JUCEApplication::getInstance())
        app->quit();
}

void MainComponent::noteDialogRequest(const juce::String& requestId, const juce::String& noticeMessage)
{
    if (!dialogRequests.contains(requestId))
        dialogRequests.add(requestId);

    if (noticeMessage.isNotEmpty())
        showNotice(noticeMessage);
}

void MainComponent::showNotice(const juce::String& message)
{
    lastNoticeText = message;
    currentNoticeAction = nullptr;

    if (headlessDialogMode || noticeBanner == nullptr || message.isEmpty())
        return;

    noticeBanner->show(message);
    placeNoticeBanner();
}

void MainComponent::showNotice(const juce::String& message,
                               const juce::String& actionLabel,
                               std::function<void()> action)
{
    lastNoticeText = message;
    currentNoticeAction = action;

    if (headlessDialogMode || noticeBanner == nullptr || message.isEmpty())
        return;

    noticeBanner->show(message, actionLabel, std::move(action));
    placeNoticeBanner();
}

bool MainComponent::runNoticeActionForTest()
{
    auto action = std::move(currentNoticeAction);
    currentNoticeAction = nullptr;
    if (action == nullptr)
        return false;
    action();
    return true;
}

juce::String MainComponent::getNoticeTextForTest() const
{
    if (noticeBanner != nullptr && noticeBanner->isVisible())
        return noticeBanner->getMessage();

    return lastNoticeText;
}

void MainComponent::keepRehearsalLap()
{
    auto* rehearsal = session.getRehearsalController();
    if (rehearsal == nullptr)
        return;

    int lap = 0;
    bool pending = false;
    const auto result = rehearsal->keep(false, &lap, &pending);
    if (! result.ok) {
        if (result.message.isNotEmpty())
            showNotice(result.message);
        return;
    }

    if (pending)
        showNotice("Keeping this lap when it ends. Press Shift+R again to keep it now.");
    else
        showNotice("Keeping lap " + juce::String(lap) + ".");

    syncFromSession();
}

void MainComponent::playFrom(double beat)
{
    auto& edit = session.getEdit();
    if (session.isRecording())
        return;
    edit.getTransport().setPosition(edit.tempoSequence.toTime(te::BeatPosition::fromBeats(juce::jmax(0.0, beat))));
    if (! edit.getTransport().isPlaying())
        session.togglePlay();
    syncFromSession();
}

void MainComponent::startRehearsalForMarker(int markerId)
{
    auto* rehearsal = session.getRehearsalController();
    if (rehearsal == nullptr)
        return;

    RehearsalController::SpanRequest request;
    request.markerId = markerId;
    request.preferredTrackIndex = selectedTrackIndex;
    const auto result = rehearsal->start(request);
    if (! result.ok && result.message.isNotEmpty())
        showNotice(result.message);
    syncFromSession();
}

void MainComponent::showKeepBar(const juce::String& text, bool withKeepAction)
{
    lastNoticeText = text;

    if (headlessDialogMode || noticeBanner == nullptr || text.isEmpty())
        return;

    if (withKeepAction) {
        juce::Component::SafePointer<MainComponent> safeThis(this);
        noticeBanner->showSticky(text, "Keep", [safeThis] {
            if (safeThis != nullptr)
                safeThis->keepNow();
        });
    } else {
        noticeBanner->showSticky(text, {}, {});
    }

    placeNoticeBanner();
}

void MainComponent::keepNow()
{
    if (auto* rehearsal = session.getRehearsalController(); rehearsal != nullptr && rehearsal->isActive()) {
        keepRehearsalLap();
        return;
    }

    if (auto* service = session.getKomitesService();
        service != nullptr && service->isJam() && dockedJamView != nullptr) {
        dockedJamView->keepNow();
        return;
    }

    // What was played since Play was last pressed: the players that played, and you.
    auto* selected = getSelectedTrack();
    const bool notesInRoll = LastTake::hasNewNotes(session);
    auto* notesTrack = LastTake::canKeepNotes(session) ? LastTake::trackForNotes(session, selected) : nullptr;
    auto* audioTrack = LastTake::trackForAudio(session, selected);
    const bool audioInRoll = LastTake::hasNewAudio(session, audioTrack);
    playedAudio = false;

    if (! audioInRoll)
        audioTrack = nullptr;

    if (const auto players = playersSincePlay(); ! players.isEmpty()) {
        playedPassIds.clear();
        keepPasses(players, notesInRoll ? notesTrack : nullptr, audioTrack,
                   (notesInRoll && notesTrack == nullptr)
                       || (audioInRoll && audioTrack == nullptr && ! notesInRoll));
        return;
    }

    if (notesInRoll && notesTrack == nullptr && audioTrack == nullptr) {
        showNotice("Arm or select the track you played on, then keep it.");
        return;
    }

    if (notesTrack == nullptr && selected != nullptr && komites::KomitesController::isPlayerTrack(*selected)) {
        keepPasses({ selected->itemID.toString() });
        return;
    }

    if (notesInRoll && notesTrack != nullptr && audioTrack != nullptr) {
        keepPasses({}, notesTrack, audioTrack); // you sang and played
        return;
    }

    // What you sang with the music comes before the notes you tried after Stop.
    auto* target = audioTrack != nullptr && ! notesInRoll ? audioTrack
                   : notesTrack != nullptr                ? notesTrack
                                                          : selected;
    auto args = juce::var(new juce::DynamicObject());
    if (target != nullptr
        && (LastTake::trackForNotes(session, target) == target || LastTake::trackForAudio(session, target) == target))
        args.getDynamicObject()->setProperty("trackId", target->itemID.toString());

    CommandService service(session);
    const auto result = service.execute("record.captureLastTake", args);
    if (result.status != "rejected")
        showNotice("Kept what you played." + keepAgainHint());
    else if (const auto silent = silentPlayersSincePlay(); ! silent.isEmpty())
        showNotice(joinNames(silent) + " made no sound since you pressed Play.");
    else
        showNotice(result.errorMessage == LastTake::alreadyInSong ? result.errorMessage
                                                                  : juce::String("There is nothing to keep yet."));
    syncFromSession();
}

juce::String MainComponent::keepAgainHint()
{
    return LastTake::canKeepNotes(session) ? " Press Shift+R again for what you played after Stop."
                                           : juce::String();
}

juce::StringArray MainComponent::playersSincePlay()
{
    juce::StringArray ids;
    auto* controller = session.getKomitesController();
    const auto roll = session.getLastRoll();

    // A recording writes the armed players' takes by itself.
    if (controller == nullptr || ! roll.has_value() || session.isRecording())
        return ids;

    for (auto* track : controller->getPlayerTracks())
        if (track != nullptr && controller->getPassSeconds(*track) >= 2.0
            && controller->getPassEndedAt(*track) >= roll->startedAt)
            ids.add(track->itemID.toString());

    return ids;
}

juce::StringArray MainComponent::silentPlayersSincePlay()
{
    juce::StringArray names;
    auto* controller = session.getKomitesController();
    const auto roll = session.getLastRoll();

    if (controller == nullptr || ! roll.has_value() || session.isRecording())
        return names;

    for (auto* track : controller->getPlayerTracks())
        if (track != nullptr && controller->hasPassToKeep(*track) && controller->getPassSeconds(*track) <= 0.0
            && controller->getPassEndedAt(*track) >= roll->startedAt)
            names.add(track->getName());

    return names;
}

void MainComponent::keepPasses(const juce::StringArray& trackIds, te::AudioTrack* notesTrack,
                               te::AudioTrack* audioTrack, bool yoursHasNoTrack)
{
    auto* controller = session.getKomitesController();

    if (controller == nullptr)
        return;

    auto& edit = session.getEdit();
    juce::StringArray kept;
    juce::String error;
    bool keptYours = false;

    {
        std::optional<undo::BatchScope> batch; // every player's take and yours in one undo step

        if (trackIds.size() > 1 || notesTrack != nullptr || audioTrack != nullptr) {
            undo::beginTransaction(edit, "Keep Last Pass");
            batch.emplace();
        }

        for (const auto& id : trackIds) {
            auto* track = te::findAudioTrackForID(edit, te::EditItemID::fromString(id));
            juce::String folderId;

            if (track == nullptr || ! controller->keepLast(*track, error, &folderId))
                continue;

            kept.add(track->getName());

            if (arrangeView != nullptr && folderId.isNotEmpty())
                arrangeView->setSelectedTakeFolderId(track->itemID, folderId);
        }

        if (notesTrack != nullptr)
            keptYours = LastTake::keepNotes(session, *notesTrack).ok;

        if (audioTrack != nullptr)
            keptYours = LastTake::keepAudio(session, *audioTrack).ok || keptYours;
    }

    if (kept.isEmpty() && ! keptYours) {
        showNotice(error == "nothing_played" ? "Nothing played yet." : "It could not be kept.");
        return;
    }

    undo::sealOpenTransaction(edit);

    if (arrangeView != nullptr)
        arrangeView->refreshFromEdit();

    syncFromSession();
    const auto text = kept.isEmpty() ? juce::String("Kept what you played.")
                                     : "Kept a take of " + joinNames(kept)
                                           + (keptYours ? ", and what you played." : ".");
    showNotice(text + (yoursHasNoTrack ? " Your own playing isn't in it: select its track and press Shift+R again."
                                       : keepAgainHint()));
}

void MainComponent::updateKeepBar()
{
    updateRehearsalStrip();

    auto* controller = session.getKomitesController();
    auto* service = session.getKomitesService();
    const auto* rehearsal = session.getRehearsalController();
    const auto* writer = session.getPartWriter();
    const bool rehearsing = rehearsal != nullptr && rehearsal->isActive();
    const bool playing = session.isPlaying();
    const auto now = juce::Time::currentTimeMillis();
    session.getLastRoll(); // a look often enough to notice a jump of the playhead

    if (controller == nullptr || service == nullptr)
        return;

    // A live pass is offered once the transport stops. A rehearsal keeps its own laps, and a
    // part being written only pauses playback for a moment.
    if (playing || rehearsing) {
        playedPassIds.clear();
        playedAudio = false;
        lookForPassesUntilMs = 0;
    } else if (wasPlayingForKeepBar && (writer == nullptr || ! writer->hasPausedPlayback())) {
        lookForPassesUntilMs = now + 1500;

        if (! controller->getPlayerTracks().isEmpty())
            if (const auto* track = LastTake::trackForAudio(session, getSelectedTrack()))
                playedAudio = LastTake::hasNewAudio(session, track);
    }

    wasPlayingForKeepBar = playing && ! rehearsing;

    if (lookForPassesUntilMs != 0) {
        playedPassIds = playersSincePlay();

        if (now >= lookForPassesUntilMs)
            lookForPassesUntilMs = 0;
    }

    juce::StringArray names;

    for (int i = playedPassIds.size(); --i >= 0;) {
        auto* track = te::findAudioTrackForID(session.getEdit(), te::EditItemID::fromString(playedPassIds[i]));

        if (track != nullptr && controller->hasPassToKeep(*track))
            names.insert(0, track->getName());
        else
            playedPassIds.remove(i); // kept another way, or its player is gone
    }

    if (rehearsing)
        return; // the rehearsal's line holds the bar

    juce::String text;
    bool canKeep = true;

    if (service->isJam() && dockedJamView != nullptr)
        text = dockedJamView->getKeepBarText(canKeep);
    else if (! names.isEmpty())
        text = (! playedAudio && ! LastTake::hasNewNotes(session) ? joinNames(names)
                : names.size() > 3                                ? joinNames(names) + " and you"
                                                                  : names.joinIntoString(", ") + " and you")
               + " just played" + juce::String::fromUTF8(" \xc2\xb7 ") + "Shift+R keeps";

    if (text.isEmpty()) {
        if (keepBarText.isNotEmpty() && noticeBanner != nullptr && noticeBanner->isSticky()
            && noticeBanner->getMessage() == keepBarText)
            noticeBanner->dismiss();

        keepBarText.clear();
        keepBarClosed = false;
        return;
    }

    if (keepBarClosed)
        return;

    // Another notice may hold the banner for a moment; the bar comes back once it is hidden.
    const bool bannerNeedsShowing = noticeBanner == nullptr || ! noticeBanner->isVisible();

    if (text != keepBarText || (! headlessDialogMode && bannerNeedsShowing)) {
        keepBarText = text;
        showKeepBar(text, canKeep);
    }
}

void MainComponent::updateRehearsalStrip()
{
    auto* rehearsal = session.getRehearsalController();
    if (rehearsal == nullptr)
        return;

    const auto status = rehearsal->getStatus();
    const bool active = rehearsal->isActive();

    if (! active) {
        if (! rehearsalStripActive)
            return;

        rehearsalStripActive = false;
        rehearsalStripClosed = false;
        rehearsalStripText.clear();
        if (noticeBanner != nullptr && noticeBanner->isSticky())
            noticeBanner->dismiss();

        if (status.last.has_value()) {
            const auto& last = *status.last;
            if (last.reason == "keep") {
                showNotice("Kept lap " + juce::String(last.keptLap) + " of "
                           + juce::String(last.laps) + ". Playing it back.");
            } else if (last.reason == "stop" && last.keptLap > 0) {
                showNotice("Rehearsal stopped. Lap " + juce::String(last.keptLap)
                           + " is the active take.");
            }
        }

        return;
    }

    rehearsalStripActive = true;

    juce::String spanName = "the cycle range";
    const auto sections = ArrangementController::getSections(session.getEdit());
    for (const auto& section : sections) {
        if (std::abs(section.startBeat - status.startBeat) <= 1.0e-6
            && std::abs(section.endBeat - status.endBeat) <= 1.0e-6) {
            spanName = section.name;
            break;
        }
    }

    const auto dot = juce::String::fromUTF8(" \xc2\xb7 ");
    juce::String text;
    bool withKeepAction = true;

    if (status.state == RehearsalController::State::starting) {
        text = "Counting in.";
    } else if (status.state == RehearsalController::State::finishing) {
        text = "Keeping the take.";
        withKeepAction = false;
    } else if (status.state == RehearsalController::State::rehearsing) {
        if (status.lap <= 0) {
            text = "Rehearsing " + spanName + ". Count-in.";
        } else if (status.pendingKeep) {
            text = "Rehearsing " + spanName + dot + "keeping lap "
                   + juce::String(status.lap) + " when it ends";
        } else {
            text = "Rehearsing " + spanName + dot + "lap " + juce::String(status.lap);
            if (status.lap == 1)
                for (auto* track : te::getAudioTracks(session.getEdit()))
                    if (track != nullptr && track->itemID.toString() == status.playsOnTrackId)
                        text += dot + track->getName() + " plays on";
            text += dot + "Shift+R keeps, Alt+Shift+R marks";
            if (status.markedLap > 0)
                text += dot + "lap " + juce::String(status.markedLap) + " marked";
        }
    } else {
        return;
    }

    if (rehearsalStripClosed)
        return;

    // Another notice may hold the banner for a moment; the strip comes back once it is hidden.
    const bool bannerNeedsShowing = noticeBanner == nullptr || ! noticeBanner->isVisible();
    if (text != rehearsalStripText || (! headlessDialogMode && bannerNeedsShowing)) {
        rehearsalStripText = text;
        showKeepBar(text, withKeepAction);
    }
}

void MainComponent::updateAudioDeviceNotice()
{
    AudioDeviceState state = AudioDeviceState::ok;
    AudioDeviceSnapshot saved;
    AudioDeviceSnapshot actual;

    if (forcedAudioDeviceState.has_value()) {
        state = *forcedAudioDeviceState;
        saved = forcedSavedAudioDevice;
        actual = forcedActualAudioDevice;
    } else if (! session.isHeadlessSession()) {
        state = session.getAudioDeviceState();
        if (state != AudioDeviceState::ok) {
            AudioDeviceSettings(AudioDeviceSettings::getDefaultFile()).load(saved);
            actual = AudioDeviceSettings::snapshotFromManager(session.getJuceDeviceManager());
        }
    }

    const auto text = audioDeviceNoticeText(state, saved, actual);
    const bool shouldShow = state != AudioDeviceState::ok && text.isNotEmpty();

    if (shouldShow && text == audioDeviceNoticeClosedText) {
        // Closed by the owner: stay closed until the state or the devices change.
        audioDeviceNoticeActive = false;
        audioDeviceNoticeShownText.clear();
    } else if (shouldShow) {
        audioDeviceNoticeClosedText.clear();
        if (! audioDeviceNoticeActive || audioDeviceNoticeShownText != text
            || noticeBanner == nullptr || ! noticeBanner->isVisible() || ! noticeBanner->isSticky()) {
            audioDeviceNoticeActive = true;
            audioDeviceNoticeShownText = text;
            lastNoticeText = text;

            if (noticeBanner != nullptr) {
                juce::Component::SafePointer<MainComponent> safeThis(this);
                noticeBanner->showSticky(text, "Audio and MIDI settings", [safeThis] {
                    if (safeThis != nullptr)
                        safeThis->commandRegistry.invoke("kantus.window.audioMidiSettings");
                });
                placeNoticeBanner();
            }
        }
    } else if (audioDeviceNoticeActive || audioDeviceNoticeClosedText.isNotEmpty()) {
        audioDeviceNoticeClosedText.clear();
        audioDeviceNoticeActive = false;
        audioDeviceNoticeShownText.clear();
        if (noticeBanner != nullptr && noticeBanner->isSticky())
            noticeBanner->dismiss();
    }
}

void MainComponent::setAudioDeviceStateOverrideForTest(std::optional<AudioDeviceState> state,
                                                       const AudioDeviceSnapshot& saved,
                                                       const AudioDeviceSnapshot& actual)
{
    forcedAudioDeviceState = state;
    forcedSavedAudioDevice = saved;
    forcedActualAudioDevice = actual;
}

void MainComponent::closeNoticeBannerForTest()
{
    if (noticeBanner != nullptr)
        noticeBanner->clickCloseForTest();
}

bool MainComponent::isAudioDeviceNoticeShowingForTest() const
{
    return noticeBanner != nullptr && noticeBanner->isVisible() && noticeBanner->isSticky();
}

juce::String MainComponent::getAudioDeviceNoticeTextForTest() const
{
    return noticeBanner != nullptr ? noticeBanner->getMessage() : juce::String();
}

void MainComponent::placeNoticeBanner()
{
    if (noticeBanner == nullptr)
        return;

    const auto area = arrangeBounds.isEmpty() ? getLocalBounds() : arrangeBounds;
    auto box = noticeBanner->getBounds();
    box.setX(area.getCentreX() - box.getWidth() / 2);
    // The list above the ask line comes first; the message stands on top of it.
    const int floor = askLine != nullptr && askLine->isListOpen() ? juce::jmin(area.getBottom(), askLine->getList().getY()) : area.getBottom();
    box.setY(floor - px(norma::core::space::s16) - box.getHeight());
    noticeBanner->setBounds(box);
    noticeBanner->toFront(false);
}

void MainComponent::showKeyboardKnob(te::Track& track, int index)
{
    if (knobReadout == nullptr)
        return;

    if (auto* knobs = rightPane != nullptr ? rightPane->getSmartControlsPanel() : nullptr; knobs != nullptr && knobs->isShowing()) {
        knobs->refresh();
        return;
    }

    const auto macro = SmartControls::readMacro(track, index);
    knobReadout->show(macro.name, macro.text, macro.value, macro.centred, arrangeBounds.isEmpty() ? getLocalBounds() : arrangeBounds);
}

void MainComponent::updateMasterVolumeTooltip()
{
    const float db = te::volumeFaderPositionToDB(static_cast<float>(masterVolumeSlider.getValue()));
    masterVolumeSlider.setTooltip("Master volume: " + juce::Decibels::toString(db, 1));
}

bool MainComponent::isPianoRollEditFocused() const
{
    return lastEditorFocus == EditorFocus::pianoRoll
           && pianoRollView != nullptr
           && showBottomPane
           && activeBottomTab == BottomTab::editor;
}

void MainComponent::globalFocusChanged(juce::Component* focusedComponent)
{
    // Only the two arrange and piano roll editors change the Edit menu target.
    // Focus on the menu bar or a button keeps the last editor.
    if (focusedComponent == nullptr)
        return;

    if (pianoRollView != nullptr
        && (focusedComponent == pianoRollView.get() || pianoRollView->isParentOf(focusedComponent))) {
        lastEditorFocus = EditorFocus::pianoRoll;
    } else if (arrangeView != nullptr
               && (focusedComponent == arrangeView.get() || arrangeView->isParentOf(focusedComponent))) {
        lastEditorFocus = EditorFocus::arrange;
    }
}

void MainComponent::refreshViewsAfterDocumentChange(bool selectFirstTrack)
{
    const ScopedMessageTask task("refresh views");
    struct Guard {
        bool& flag;
        bool prev = false;
        explicit Guard(bool& f) : flag(f), prev(f) { flag = true; }
        ~Guard() { flag = prev; }
    } guard(inRefreshAfterCommand);

    // A passing notice, and its Undo, are about the song before.
    if (noticeBanner != nullptr && noticeBanner->isVisible() && ! noticeBanner->isSticky())
        noticeBanner->dismiss();
    currentNoticeAction = nullptr;

    inlineEqOverlayView.reset();
    builtInPluginWindow.reset();
    tunerWindow.reset();
    finishSongWindow.reset();
    soundWindow.reset();
    patternEditorWindow.reset();

    auto& newEdit = session.getEdit();
    if (arrangeView != nullptr)
        arrangeView->setEdit(newEdit);
    if (inspectorTrackStrip != nullptr)
        inspectorTrackStrip->setEdit(newEdit);
    if (inspectorMasterStrip != nullptr)
        inspectorMasterStrip->setEdit(newEdit);
    if (mixerView != nullptr)
        mixerView->setEdit(newEdit);
    if (pianoRollView != nullptr)
        pianoRollView->setEdit(newEdit);
    if (rightPane != nullptr)
        rightPane->setEdit(newEdit);

    inspectorAsked = false;
    controlBarConfig = ControlBarModel::StateStore::read(newEdit.state);
    controlBarConfig.setEnabled("komitesLive", true);
    closeJamTab();
    resized();

    if (selectFirstTrack)
        selectTrack(0);

    syncFromSession();
    if (libraryRowsLoaded)
        updateLibraryViewForSelection();
}

int MainComponent::menuBarWidth()
{
    int width = 0;

    if (menuModel != nullptr) {
        const auto names = menuModel->getMenuBarNames();

        for (int i = 0; i < names.size(); ++i)
            width += laf.getMenuBarItemWidth(menuBar, i, names[i]);
    }

    return width;
}

void MainComponent::updateWindowTitle()
{
    auto& safety = session.getSessionSafety();
    const auto title = safety.getDocumentTitle();
    if (title == lastWindowTitle)
        return;

    lastWindowTitle = title;
    const auto name = safety.hasProjectFile() ? safety.getProjectFile().getFileNameWithoutExtension()
                                              : juce::String("New song");
    songNameLabel.setText(name + juce::String::fromUTF8(" \xc2\xb7 ")
                              + (! safety.hasProjectFile() ? "not saved yet" : safety.isDirty() ? "not saved" : "saved"),
                          juce::dontSendNotification);
    setName(title);

    if (auto* top = getTopLevelComponent())
        if (auto* window = dynamic_cast<juce::DocumentWindow*>(top))
            window->setName(title);
}

void MainComponent::exportWavInteractive()
{
    if (headlessDialogMode) {
        noteDialogRequest("kantus.file.exportWav");
        noteDialogRequest("bounce");
        return;
    }

    if (bounceWindow != nullptr) {
        bounceWindow->toFront(true);
        return;
    }

    juce::Component::SafePointer<MainComponent> safeThis(this);
    const bool cycleEnabled = session.isCycleEnabled();
    const auto cycleRangeText = cycleEnabled ? BounceDialog::cycleBarSpanText(session.getEdit())
                                             : juce::String();
    auto* content = new BounceDialog(laf, cycleEnabled, cycleRangeText,
                                     [safeThis](const ExportSettings& settings, bool stems) {
                                         if (safeThis != nullptr)
                                             safeThis->runBounce(settings, stems);
                                     });
    content->setLookAndFeel(&laf);
    content->beatAtBar = [safeThis](int bar) {
        if (safeThis == nullptr)
            return (bar - 1) * 4.0;
        const auto& sequence = safeThis->session.getEdit().tempoSequence;
        return sequence.toBeats(sequence.toTime(te::tempo::BarsAndBeats { bar - 1, te::BeatDuration() })).inBeats();
    };

    bounceWindow = openToolWindow("Bounce", content, [this] { bounceWindow.reset(); });
}

void MainComponent::runBounce(const ExportSettings& settings, bool stems)
{
    if (bounceWindow != nullptr)
        bounceWindow.reset();

    if (session.getEdit().getTransport().isRecording()) {
        showNotice("Stop recording before you bounce.");
        return;
    }

    // Resolve "Selected region" at the moment of the bounce, before the file
    // chooser can outlive the selection.
    ExportSettings effective = settings;

    if (effective.rangeMode == ExportSettings::RangeMode::selection
        && ! effective.useNumericRange && ! effective.range.has_value()
        && arrangeView != nullptr) {
        const auto clips = arrangeView->getSelectedClipsSnapshot();
        bool first = true;
        te::TimePosition start;
        te::TimePosition end;

        for (auto* clip : clips) {
            if (clip == nullptr)
                continue;

            const auto position = clip->getPosition();

            if (first) {
                start = position.getStart();
                end = position.getEnd();
                first = false;
            } else {
                start = std::min(start, position.getStart());
                end = std::max(end, position.getEnd());
            }
        }

        if (! first)
            effective.range = te::TimeRange(start, end);
    }

    const auto extension = ExportController::formatExtension(effective.format);
    const auto projectBundle = session.getSessionSafety().getProjectFile();
    const auto suggested = suggestedBounceFile(projectBundle, extension);
    if (projectBundle != juce::File{})
        suggested.getParentDirectory().createDirectory();

    projectFileChooser = std::make_unique<juce::FileChooser>(
        stems ? "Choose a folder for the files" : "Bounce " + ExportController::formatName(effective.format),
        stems ? suggested.getParentDirectory() : suggested,
        stems ? juce::String() : "*" + extension);

    juce::Component::SafePointer<MainComponent> safeThis(this);
    const auto chooserFlags = stems
                                  ? (juce::FileBrowserComponent::saveMode
                                     | juce::FileBrowserComponent::canSelectDirectories)
                                  : (juce::FileBrowserComponent::saveMode
                                     | juce::FileBrowserComponent::canSelectFiles
                                     | juce::FileBrowserComponent::warnAboutOverwriting);

    projectFileChooser->launchAsync(chooserFlags, [safeThis, effective, stems, extension](const juce::FileChooser& chooser) {
        if (safeThis == nullptr)
            return;

        auto target = chooser.getResult();
        if (target == juce::File{})
            return;

        if (!stems && !target.hasFileExtension(extension))
            target = target.withFileExtension(extension);

        safeThis->runBounceToTarget(effective, stems, target);
    });
}

void MainComponent::runBounceToTarget(const ExportSettings& effective,
                                      bool stems,
                                      const juce::File& target)
{
    if (session.getEdit().getTransport().isRecording()) {
        showNotice("Stop recording before you bounce.");
        return;
    }

    // One render at a time: the agent's render and the async export share this claim.
    if (! session.tryClaimRender()) {
        showNotice("A bounce is already running. Wait for it or stop it.");
        return;
    }

    // The render runs on the progress thread, never on the message thread.
    ExportController exporter(session.getEdit());
    BounceProgressThread thread(exporter, effective, stems, target);
    BounceBackgroundWork work(thread);
    session.addBackgroundWork(&work);
    const bool completed = thread.runThread();
    session.removeBackgroundWork(&work);
    const ExportOutcome outcome = thread.outcome;

    session.releaseRenderClaim();
    MessageThreadRenderStatus::releaseOrphans();

    if (! completed)
        return;

    announceBounceOutcome(outcome);
}

juce::File MainComponent::suggestedBounceFile(const juce::File& projectBundle,
                                              const juce::String& extension)
{
    auto ext = extension;
    if (ext.isNotEmpty() && ! ext.startsWithChar('.'))
        ext = "." + ext;

    if (projectBundle != juce::File{}) {
        const auto name = projectBundle.getFileNameWithoutExtension();
        return projectBundle.getChildFile("Bounces").getChildFile(name + ext);
    }

    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
        .getChildFile("Kantus-Bounce" + ext);
}

ExportSettings MainComponent::roughMixSettings()
{
    ExportSettings settings;
    settings.format = ExportSettings::Format::mp3;
    settings.bitDepth = 24;
    settings.mp3BitrateKbps = 320;
    settings.vbr = false;
    settings.sampleRate = 0.0;
    settings.normalizePeak = true;
    settings.peakCeilingDb = -1.0;
    settings.loudnessTargetLufs = std::nullopt;
    settings.dither = false;
    settings.ditherMode = ExportSettings::DitherMode::none;
    settings.stems = false;
    settings.rangeMode = ExportSettings::RangeMode::wholeSong;
    return settings;
}

juce::File MainComponent::roughMixFile(const juce::File& projectBundle, const juce::Time& time)
{
    const auto stamp = time.formatted("%Y-%m-%d %H%M");

    if (projectBundle != juce::File{}) {
        const auto name = projectBundle.getFileNameWithoutExtension();
        return projectBundle.getChildFile("Bounces")
            .getChildFile(name + " - Rough Mix " + stamp + ".mp3");
    }

    return suggestedBounceFile({}, ".mp3").getParentDirectory()
        .getChildFile("Kantus Rough Mix " + stamp + ".mp3");
}

void MainComponent::runRoughMix()
{
    if (session.getEdit().getTransport().isRecording()) {
        showNotice("Stop recording before you bounce.");
        return;
    }

    const auto target = roughMixFile(session.getSessionSafety().getProjectFile(),
                                     juce::Time::getCurrentTime());
    target.getParentDirectory().createDirectory();
    runBounceToTarget(roughMixSettings(), false, target);
}

void MainComponent::announceBounceOutcome(const ExportOutcome& outcome)
{
    if (!outcome.success) {
        showNotice("Bounce failed. "
                   + (outcome.error.isNotEmpty() ? outcome.error : juce::String("The bounce did not finish.")));
        return;
    }

    juce::String message = outcome.files.size() == 1 ? juce::String("Bounce complete.")
                                                     : "Bounce complete, " + juce::String(static_cast<int>(outcome.files.size())) + " files.";
    // Of several files only the last is measured, which says nothing about the song.
    if (outcome.measured && outcome.files.size() == 1) {
        message << " Its loudness is " << juce::String(outcome.metrics.integratedLufs, 1)
                << " LUFS, its highest peak " << juce::String(outcome.metrics.truePeakDb, 1)
                << " dB.";
    }

    if (outcome.turnedDownDb >= 0.05)
        message << (outcome.files.size() == 1 ? " Turned down " : " All turned down ")
                << juce::String(outcome.turnedDownDb, 1) << " dB, so no peak is cut off.";

    if (! outcome.files.empty()) {
        const juce::File first = outcome.files.front();
        showNotice(message, "Show in Explorer", [first] { first.revealToUser(); });
    } else {
        showNotice(message);
    }
}

void MainComponent::applyReviewCommentsShown()
{
    const bool shown = screenshotReviewCommentsShown || review_comments::isShown(ui_settings::file());
    if (rightPane != nullptr)
        rightPane->setReviewCommentsShown(shown);
    if (arrangeView != nullptr)
        arrangeView->setCommentPinsShown(shown);
    updatePaneButtonStates();
}

juce::String MainComponent::hiddenReviewCommentsNotice(int count)
{
    if (count <= 0)
        return {};
    if (count == 1)
        return "1 comment is hidden. View > Comments shows it.";
    return juce::String(count) + " comments are hidden. View > Comments shows them.";
}

void MainComponent::updatePaneButtonStates()
{
    libraryBtn.setToggleState(showLibrary, juce::dontSendNotification);
    const bool inspectorShown = isInspectorVisible();
    inspectorBtn.setToggleState(inspectorShown, juce::dontSendNotification);
    mixerBtn.setToggleState((showBottomPane && activeBottomTab == BottomTab::mixer) || mixerPopOutWindow != nullptr,
                            juce::dontSendNotification);
    editorBtn.setToggleState((showBottomPane && activeBottomTab == BottomTab::editor) || pianoRollPopOutWindow != nullptr,
                             juce::dontSendNotification);
    listEditorsBtn.setToggleState(rightPane != nullptr && rightPane->getActivePane() == RightPaneHost::Pane::lists,
                                  juce::dontSendNotification);

    scanVst3Btn.setVisible(showLibrary);
    librarySearch.setVisible(showLibrary);
    libraryViewBox.setVisible(showLibrary);
    libraryCategoryBox.setVisible(showLibrary && librarySf2BrowserActive);
    libraryLinkToggle.setVisible(showLibrary);
    libraryPreviewBtn.setVisible(showLibrary);
    clearSearchBtn.setVisible(showLibrary && librarySearch.getText().trim().isNotEmpty());
    libraryKeyTarget.setVisible(showLibrary);
    updateLibraryPreviewState();

    if (inspectorTrackStrip != nullptr)
        inspectorTrackStrip->setVisible(inspectorShown);
    if (inspectorMasterStrip != nullptr)
        inspectorMasterStrip->setVisible(inspectorShown);

    bottomMixerTabBtn.setVisible(showBottomPane);
    bottomEditorTabBtn.setVisible(showBottomPane);
    bottomPlayerTabBtn.setVisible(showBottomPane);
    bottomJamTabBtn.setVisible(showBottomPane && jamTabActive);
    bottomSectionsTabBtn.setVisible(showBottomPane);
    bottomAudioTabBtn.setVisible(showBottomPane);
    bottomMixerTabBtn.setToggleState(activeBottomTab == BottomTab::mixer, juce::dontSendNotification);
    bottomEditorTabBtn.setToggleState(activeBottomTab == BottomTab::editor, juce::dontSendNotification);
    bottomPlayerTabBtn.setToggleState(activeBottomTab == BottomTab::sessionPlayer, juce::dontSendNotification);
    bottomJamTabBtn.setToggleState(activeBottomTab == BottomTab::jam, juce::dontSendNotification);
    bottomSectionsTabBtn.setToggleState(activeBottomTab == BottomTab::sections, juce::dontSendNotification);
    auto* playerTabTrack = getSelectedTrack();
    const bool hasKomitesSelection = playerTabTrack != nullptr
                                     && komites::KomitesController::isPlayerTrack(*playerTabTrack);
    bottomPlayerTabBtn.setEnabled(hasKomitesSelection);
    bottomPlayerTabBtn.setTooltip(hasKomitesSelection ? juce::String()
                                                      : juce::String("Select a Magenta player"));
    bottomAudioTabBtn.setToggleState(activeBottomTab == BottomTab::audioTrack, juce::dontSendNotification);

    if (mixerView != nullptr && mixerPopOutWindow == nullptr)
        mixerView->setVisible(showBottomPane && activeBottomTab == BottomTab::mixer);
    if (pianoRollView != nullptr && pianoRollPopOutWindow == nullptr)
        pianoRollView->setVisible(showBottomPane && activeBottomTab == BottomTab::editor);
    if (dockedKomitesPlayerView != nullptr)
        dockedKomitesPlayerView->setVisible(showBottomPane && activeBottomTab == BottomTab::sessionPlayer);
    dockedJamViewport.setVisible(showBottomPane && activeBottomTab == BottomTab::jam
                                 && dockedJamView != nullptr);
    dockedSectionsViewport.setVisible(showBottomPane && activeBottomTab == BottomTab::sections
                                      && dockedSectionBandView != nullptr);
    if (dockedAudioView != nullptr)
        dockedAudioView->setVisible(showBottomPane && activeBottomTab == BottomTab::audioTrack);
}

void MainComponent::syncFromSession()
{
    const ScopedMessageTask task("sync session");
    const bool playing = session.isPlaying();
    const bool recording = session.isRecording();
    const bool cycling = session.isCycleEnabled();
    const bool click = session.isMetronomeEnabled();
    const bool llm = session.isLowLatencyEnabled();

    playBtn.setToggleState(playing, juce::dontSendNotification);

    recordBtn.setToggleState(recording, juce::dontSendNotification);

    cycleBtn.setToggleState(cycling, juce::dontSendNotification);

    clickBtn.setToggleState(click, juce::dontSendNotification);

    lowLatencyBtn.setToggleState(llm, juce::dontSendNotification);

    replaceBtn.setToggleState(session.isReplaceRecording(), juce::dontSendNotification);
    replaceBtn.setTooltip(session.isReplaceRecording()
                              ? "Replace is on. New recordings replace the regions under them."
                              : "Replace is off. New recordings leave the regions under them alone.");
    punchBtn.setToggleState(session.isPunchEnabled(), juce::dontSendNotification);

    const auto countIn = session.getCountInMode();
    countInBtn.setToggleState(!countIn.isOff(), juce::dontSendNotification);
    const auto countInKey = commandRegistry.shortcutText("kantus.record.toggleCountIn");
    countInBtn.setTooltip("Count-in: "
                          + (countIn.isOff() ? juce::String("off.") : countIn.toString() + ".")
                          + " Click to toggle, right-click for values"
                          + (countInKey.isEmpty() ? juce::String(".") : ", " + countInKey + " toggles."));

    if (auto masterVol = session.getEdit().getMasterVolumePlugin()) {
        if (!masterVolumeSlider.isMouseButtonDown())
            masterVolumeSlider.setValue(masterVol->getSliderPos(), juce::dontSendNotification);
        updateMasterVolumeTooltip();
    }

    const auto tracks = te::getAudioTracks(session.getEdit());
    if (!tracks.isEmpty()) {
        selectedTrackIndex = std::clamp(selectedTrackIndex, 0, tracks.size() - 1);
    }

    if (inspectorTrackStrip != nullptr) {
        inspectorTrackStrip->setTrack(getTrackAt(selectedTrackIndex));
        inspectorTrackStrip->refreshFromTrack();
    }
    if (inspectorMasterStrip != nullptr)
        inspectorMasterStrip->refreshFromTrack();

    if (mixerView != nullptr)
        mixerView->setSelectedTrackIndex(selectedTrackIndex);
    if (arrangeView != nullptr)
        arrangeView->setSelectedTrackIndex(selectedTrackIndex);

    // The first track brings the Inspector, and the last one takes it along.
    if (! inspectorBounds.isEmpty() != isInspectorVisible() && ! getLocalBounds().isEmpty()) {
        updatePaneButtonStates();
        resized();
        repaint();
    }

    updateWindowTitle();
    repaint(controlBarBounds);
    if (showLibrary)
        repaint(libraryBounds);
    if (! inspectorBounds.isEmpty())
        repaint(inspectorBounds);
    if (showBottomPane)
        repaint(bottomPaneBounds);
}

void MainComponent::onSessionMutated()
{
    auto* mm = juce::MessageManager::getInstanceWithoutCreating();
    if (mm == nullptr || !mm->isThisTheMessageThread())
        return;

    cycleBtn.setToggleState(session.isCycleEnabled(), juce::dontSendNotification);
    updateWindowTitle();
    repaint(controlBarBounds);
    if (arrangeView != nullptr)
        arrangeView->repaint();

    // X2-19: coalesce a structural UI refresh after agent/loopback mutations unless we are
    // already inside refreshAfterCommand or document replacement.
    if (!inRefreshAfterCommand && !inDocumentRefresh && !pendingExternalRefresh) {
        pendingExternalRefresh = true;
        juce::MessageManager::callAsync([safeThis = juce::Component::SafePointer<MainComponent>(this)] {
            if (safeThis == nullptr)
                return;
            safeThis->pendingExternalRefresh = false;
            if (!safeThis->inRefreshAfterCommand && !safeThis->inDocumentRefresh)
                safeThis->refreshAfterCommand();
        });
    }
}

void MainComponent::onUiHighlightChanged()
{
    if (arrangeView == nullptr)
        return;

    const auto& highlight = session.getUiHighlight();
    arrangeView->setUiHighlightOverlay(highlight.active, highlight.trackId,
                                       highlight.startBeat, highlight.endBeat,
                                       highlight.label);
}

void MainComponent::cancelAndWaitForEditWork()
{
    // The Session Player, Jam and Audio editors resolve regions through the outgoing Edit; close them first.
    audioEditorWindow.reset();
    closeRecordingWindow();
    // The stem panel's shared sidecar client was made for the outgoing Edit (U4-09).
    stemSeparationWindow.reset();
    StemSeparationWindow::releaseSharedClient();
    dockedKomitesPlayerView.reset();
    dockedJamViewport.setViewedComponent(nullptr, false);
    dockedJamView.reset();
    dockedSectionsViewport.setViewedComponent(nullptr, false);
    dockedSectionBandView.reset();
    jamTabActive = false;
    dockedAudioView.reset();

    // Destroying the controller cancels its freeze worker and waits for it to exit.
    freezeController.reset();

    // The Undo History window listens to the outgoing Edit's UndoManager; drop it before the swap.
    undoHistoryWindow.reset();
}

void MainComponent::onEditReplaced(te::Edit&)
{
    if (aurisWork != nullptr)
        aurisWork->songReplaced();

    if (nextSteps != nullptr)
        nextSteps->songReplaced();

    recordingTempo.forget();

    lastRegionInspectorClipIds.clear();
    hasControlBarTimerState = false;
    hasControlBarReadout = false;
    hasControlBarLcdState = false;
    lastControlBarReadout.clear();
    lastControlBarMidiActivity.clear();
    // The editors hold an EditItemID from the old Edit; they cannot resolve into the new one.
    audioEditorWindow.reset();
    closeRecordingWindow();
    dockedKomitesPlayerView.reset();
    dockedJamViewport.setViewedComponent(nullptr, false);
    dockedJamView.reset();
    dockedSectionsViewport.setViewedComponent(nullptr, false);
    dockedSectionBandView.reset();
    jamTabActive = false;
    lastKomitesPlayerId = te::EditItemID();
    dockedAudioView.reset();
    freezeController.reset();

    if (regionInspector != nullptr)
        regionInspector->clearClips();

    // X2-03: openProjectFile and newProject do this themselves, once, when they are done.
    if (!inDocumentRefresh)
        refreshViewsAfterDocumentChange(true);
    showLegacyLowLatencyNotice();
}

void MainComponent::showLegacyLowLatencyNotice()
{
    if (!session.hasLegacyLowLatencyNotice() || headlessDialogMode)
        return;

    auto& notice = session.getLegacyLowLatencyNotice();
    juce::StringArray names;
    for (const auto& name : notice.pluginNames)
        names.add(name);
    const auto message = "These plugins were off when the song was saved. Low Latency Mode may have turned them off.\n\n"
                         + names.joinIntoString("\n")
                         + "\n\nOne Undo takes this back.";

    juce::Component::SafePointer<MainComponent> safeThis(this);
    juce::AlertWindow::showAsync(
        juce::MessageBoxOptions()
            .withIconType(juce::MessageBoxIconType::WarningIcon)
            .withTitle("Turn these plugins on again?")
            .withMessage(message)
            .withButton("Turn on", 1)
            .withButton("Keep", 0),
        [safeThis](int result) {
            if (safeThis == nullptr)
                return;
            if (result == 1)
                safeThis->session.reEnableLegacyLowLatencyPlugins();
            else
                safeThis->session.dismissLegacyLowLatencyNotice();
        });
}

void MainComponent::toggleLibraryPane()
{
    showLibrary = !showLibrary;

    if (! showLibrary)
        cancelLibraryArrowLoad();

    // Link to Selection applies as the browser opens, not only on the next track click.
    if (showLibrary) {
        ensureLibraryRowsLoaded();
        updateLibraryViewForSelection();
    }

    updatePaneButtonStates();
    resized();
    repaint();
}

bool MainComponent::isInspectorVisible() const
{
    return showInspector && (inspectorAsked || ! te::getAudioTracks(session.getEdit()).isEmpty());
}

void MainComponent::toggleInspectorPane()
{
    showInspector = ! isInspectorVisible();
    inspectorAsked = showInspector;
    updatePaneButtonStates();
    resized();
    repaint();
}

void MainComponent::toggleMixerPane()
{
    if (mixerPopOutWindow != nullptr) {
        putMixerBack();
        return;
    }

    if (showBottomPane && activeBottomTab == BottomTab::mixer) {
        showBottomPane = false;
    } else {
        showBottomPane = true;
        activeBottomTab = BottomTab::mixer;
    }
    updatePaneButtonStates();
    resized();
    repaint();
}

void MainComponent::selectNewRecording()
{
    // What was just recorded is what the next step is about: its name, Quantize, its notes.
    const bool recording = session.isRecording();
    if (recording == wasRecordingForSelection)
        return;
    wasRecordingForSelection = recording;

    std::vector<te::EditItemID> regions, fresh;
    for (auto* track : te::getAudioTracks(session.getEdit())) {
        if (track == nullptr || komites::KomitesController::isPlayerTrack(*track))
            continue;
        for (const auto* clip : track->getClips())
            if (clip != nullptr && ! ProjectController::isTakeCompClip(*clip)) {
                regions.push_back(clip->itemID);
                if (std::find(regionsBeforeRecording.begin(), regionsBeforeRecording.end(), clip->itemID) == regionsBeforeRecording.end())
                    fresh.push_back(clip->itemID);
            }
    }

    if (recording)
        regionsBeforeRecording = std::move(regions);
    else if (fresh.size() == 1 && arrangeView != nullptr)
        arrangeView->selectSingleClip(fresh.front());
}

void MainComponent::aimPianoRoll(const juce::Array<te::Clip*>& selected)
{
    if (pianoRollView == nullptr)
        return;

    if (selected.size() == 1)
        if (auto* notes = dynamic_cast<te::MidiClip*>(selected.getFirst()); notes != nullptr && ! PatternRegion::isPatternClip(*notes)) {
            if (pianoRollView->getTargetClip() != notes)
                pianoRollView->setTargetClip(notes);
            return;
        }

    if (auto* track = getSelectedTrack(); track != nullptr && pianoRollView->getTargetClip() == nullptr && ProjectController::isMidiTrack(*track))
        pianoRollView->setTargetTrack(track);
}

void MainComponent::toggleEditorPane()
{
    if (pianoRollPopOutWindow != nullptr) {
        pianoRollPopOutWindow->closeButtonPressed();
        showBottomPane = true;
        activeBottomTab = BottomTab::editor;
    } else if (showBottomPane && activeBottomTab == BottomTab::editor) {
        showBottomPane = false;
    } else {
        showBottomPane = true;
        activeBottomTab = BottomTab::editor;
    }
    updatePaneButtonStates();
    resized();
    repaint();
}

void MainComponent::toggleRightPane()
{
    if (rightPane == nullptr)
        return;

    if (rightPane->getActivePane() == RightPaneHost::Pane::none)
        rightPane->openPane(RightPaneHost::Pane::lists);
    else
        rightPane->closePane();

    updatePaneButtonStates();
    resized();
    repaint();
}

void MainComponent::openKomitesSettings()
{
    if (komitesSettingsWindow != nullptr) {
        komitesSettingsWindow->toFront(true);
        return;
    }

    auto* service = session.getKomitesService();

    if (service == nullptr)
        return;

    auto* panel = new komites::KomitesSettingsPanel(*service, laf);
    panel->setLookAndFeel(&laf);

    panel->onDone = [safeThis = juce::Component::SafePointer<MainComponent>(this)] {
        juce::MessageManager::callAsync([safeThis] {
            if (safeThis != nullptr && safeThis->komitesSettingsWindow != nullptr)
                safeThis->komitesSettingsWindow->closeButtonPressed();
        });
    };
    komitesSettingsWindow = openToolWindow("Magenta settings", panel, [this] {
            komitesSettingsWindow.reset();
            updateKomitesPill();
        }, true);
}

void MainComponent::openAudioMidiSettings()
{
    if (settingsWindow != nullptr) {
        settingsWindow->toFront(true);
        return;
    }

    auto* panel = new SettingsPanelComponent(session.getJuceDeviceManager(), laf);
    panel->setLookAndFeel(&laf);
    session.setAudioSettingsWindowOpen(true);

    settingsWindow = openToolWindow("Audio and MIDI settings", panel, [this] {
            session.setAudioSettingsWindowOpen(false);
            settingsWindow.reset();
            syncFromSession();
        }, true);
}

namespace {

// Record Settings in a call-out from the Record button. Each change applies as it is made; there is no OK button.
class RecordSettingsPanel final : public juce::Component {
public:
    struct Row {
        juce::String key;
        juce::String label;
        juce::StringArray items;
        int selected = 0;
    };

    RecordSettingsPanel(NormaLookAndFeel& lookAndFeel,
                        const std::vector<Row>& rows,
                        std::function<void(const juce::String&, int)> onChanged)
        : laf(lookAndFeel),
          onChange(std::move(onChanged))
    {
        setLookAndFeel(&laf);

        heading.setFont(laf.makeFont(norma::core::text::heading));
        heading.setText("Recording settings", juce::dontSendNotification);
        heading.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(laf.theme().text_primary));
        addAndMakeVisible(heading);

        for (const auto& row : rows) {
            keys.add(row.key);

            auto* label = labels.add(new juce::Label({}, row.label));
            label->setFont(laf.makeFont(norma::core::text::label));
            label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(laf.theme().text_secondary));
            addAndMakeVisible(label);

            labelWidth = std::max(labelWidth, laf.fittedWidth(*label));
            for (const auto& item : row.items)
                boxWidth = std::max(boxWidth, text_fit::widthOf(laf.makeFont(norma::core::text::label), item));

            const int index = boxes.size();
            auto* box = boxes.add(new juce::ComboBox(row.key));
            box->setTitle(row.label);
            box->addItemList(row.items, 1);
            box->setSelectedItemIndex(row.selected, juce::dontSendNotification);
            box->onChange = [this, index] {
                if (onChange)
                    onChange(keys[index], boxes[index]->getSelectedItemIndex());
            };
            addAndMakeVisible(box);
        }

        const int pad = px(norma::core::space::s12);
        const int gap = px(norma::core::space::s8);
        const int headingH = px(norma::core::font::lineHeight::lg);
        const int rowH = px(norma::core::size::controlMd);
        const int rowCount = static_cast<int>(rows.size());
        // Room for the longest choice, the arrow and the box's own margins.
        setSize(2 * pad + labelWidth + gap + static_cast<int>(std::ceil(boxWidth)) + px(norma::core::space::s48),
                2 * pad + headingH + gap + rowCount * (rowH + gap));
    }

    ~RecordSettingsPanel() override
    {
        setLookAndFeel(nullptr);
    }

    void paint(juce::Graphics& g) override
    {
        g.fillAll(NormaLookAndFeel::colour(laf.theme().surface_overlay));
    }

    void resized() override
    {
        const int gap = px(norma::core::space::s8);
        const int rowH = px(norma::core::size::controlMd);

        auto area = getLocalBounds().reduced(px(norma::core::space::s12));
        heading.setBounds(area.removeFromTop(px(norma::core::font::lineHeight::lg)));
        area.removeFromTop(gap);

        for (int i = 0; i < boxes.size(); ++i) {
            auto row = area.removeFromTop(rowH);
            labels[i]->setBounds(row.removeFromLeft(labelWidth));
            row.removeFromLeft(gap);
            boxes[i]->setBounds(row);
            area.removeFromTop(gap);
        }
    }

private:
    NormaLookAndFeel& laf;
    std::function<void(const juce::String&, int)> onChange;
    juce::Label heading;
    juce::StringArray keys;
    juce::OwnedArray<juce::Label> labels;
    juce::OwnedArray<juce::ComboBox> boxes;
    int labelWidth = 0;
    float boxWidth = 0.0f;
};

} // namespace

void MainComponent::showRecordSettings()
{
    if (headlessDialogMode) {
        noteDialogRequest("kantus.record.settings");
        return;
    }

    auto& controller = session.getProjectController();
    const auto& edit = session.getEdit();

    const juce::StringArray audioModes { "Keep both as takes", "Replace", "On a new track" };
    const juce::StringArray midiModes { "Keep both as takes", "Add to the notes", "Replace", "On a new track" };
    const juce::StringArray countInModes { "Off", "1 bar", "2 bars", "3 bars", "4 bars",
                                           "5 bars", "6 bars", "1 beat", "2 beats" };
    const juce::StringArray onOff { "Off", "On" };

    auto audioIndex = [&] {
        const auto mode = controller.getOverlapAudioMode();
        if (mode == ProjectController::OverlapRecordingMode::replace)
            return 1;
        if (mode == ProjectController::OverlapRecordingMode::newTrack)
            return 2;
        return 0;
    }();
    auto midiIndex = [&] {
        const auto mode = controller.getOverlapMidiMode();
        if (mode == ProjectController::OverlapRecordingMode::merge)
            return 1;
        if (mode == ProjectController::OverlapRecordingMode::replace)
            return 2;
        if (mode == ProjectController::OverlapRecordingMode::newTrack)
            return 3;
        return 0;
    }();
    const auto countIn = session.getCountInMode();
    int countInIndex = 0;
    if (countIn.kind == RecordController::CountInMode::Kind::bars)
        countInIndex = juce::jlimit(1, 6, countIn.bars);
    else if (countIn.kind == RecordController::CountInMode::Kind::beats)
        countInIndex = countIn.beats >= 2 ? 8 : 7;

    const std::vector<RecordSettingsPanel::Row> rows {
        { "audioOverlap", "When I record over audio", audioModes, audioIndex },
        { "midiOverlap", "When I record over MIDI", midiModes, midiIndex },
        { "countIn", "Count-in", countInModes, countInIndex },
        { "replace", "Always replace", onOff, session.isReplaceRecording() ? 1 : 0 },
        { "autoInput", "Hear armed tracks", onOff,
          RecordController::isAutoInputMonitoringEnabled(edit) ? 1 : 0 },
    };

    juce::Component::SafePointer<MainComponent> safeThis(this);
    auto panel = std::make_unique<RecordSettingsPanel>(
        laf, rows,
        [safeThis](const juce::String& key, int index) {
            if (auto* main = safeThis.getComponent())
                main->applyRecordSetting(key, index);
        });

    juce::Component* anchor = recordBtn.isShowing() ? static_cast<juce::Component*>(&recordBtn)
                                                    : static_cast<juce::Component*>(this);
    juce::CallOutBox::launchAsynchronously(std::move(panel), *anchor, nullptr);
}

void MainComponent::applyRecordSetting(const juce::String& key, int index)
{
    const char* audioValues[] = { "takeFolder", "replace", "newTrack" };
    const char* midiValues[] = { "takeFolder", "merge", "replace", "newTrack" };

    auto setOverlap = [this](const juce::String& commandId, const char* mode) {
        auto obj = std::make_unique<juce::DynamicObject>();
        obj->setProperty("mode", mode);
        TakeController::applyCommand(session, commandId, juce::var(obj.release()));
    };

    if (key == "audioOverlap") {
        setOverlap("kantus.record.setOverlapAudio", audioValues[juce::jlimit(0, 2, index)]);
    } else if (key == "midiOverlap") {
        setOverlap("kantus.record.setOverlapMidi", midiValues[juce::jlimit(0, 3, index)]);
    } else if (key == "countIn") {
        juce::String countInText = "off";
        if (index >= 1 && index <= 6)
            countInText = juce::String(index) + " bars";
        else if (index == 7)
            countInText = "1 beat";
        else if (index == 8)
            countInText = "2 beats";

        auto countInArgs = std::make_unique<juce::DynamicObject>();
        countInArgs->setProperty("mode", countInText);
        RecordController::applyCommand(session, "kantus.record.setCountIn", juce::var(countInArgs.release()));
    } else if (key == "replace") {
        auto replaceArgs = std::make_unique<juce::DynamicObject>();
        replaceArgs->setProperty("enabled", index == 1);
        RecordController::applyCommand(session, "kantus.record.toggleReplace", juce::var(replaceArgs.release()));
    } else if (key == "autoInput") {
        auto autoArgs = std::make_unique<juce::DynamicObject>();
        autoArgs->setProperty("enabled", index == 1);
        RecordController::applyCommand(session, "kantus.record.setAutoInputMonitoring", juce::var(autoArgs.release()));
    }

    syncFromSession();
}

bool MainComponent::keyPressed(const juce::KeyPress& key)
{
    // While the list above the ask line is open, the line owns the keyboard: printable single keys
    // must not reach the global command shortcuts (NRM-ACC-012). Ctrl+Space and the like still do.
    if (askLine != nullptr && askLine->isListOpen() && ! key.getModifiers().isAnyModifierKeyDown())
    {
        if (key == juce::KeyPress::escapeKey)
            askLine->leave();

        return false;
    }

    const bool textEditing = dynamic_cast<juce::TextEditor*>(juce::Component::getCurrentlyFocusedComponent()) != nullptr;

    if (key == juce::KeyPress::escapeKey) {
        if (inlineEqOverlayView != nullptr) {
            inlineEqOverlayView.reset();
            resized();
            repaint();
            return true;
        }
        if (builtInPluginWindow != nullptr) {
            builtInPluginWindow.reset();
            return true;
        }
        if (settingsWindow != nullptr) {
            session.setAudioSettingsWindowOpen(false);
            settingsWindow.reset();
            return true;
        }
        return closeAurisAnswer();
    }

    const auto mods = key.getModifiers();
    const int kc = key.getKeyCode();

    // Window menu bar: F10 focuses it, Alt plus the menu mnemonic opens a menu. The letters stay
    // clear of the Alt shortcuts (Alt+V tries another version, Alt+C opens the conversation).
    if (kc == juce::KeyPress::F10Key && !mods.isCommandDown()) {
        menuBar.showMenu(0);
        return true;
    }
    if (mods.isAltDown() && !mods.isCommandDown() && !mods.isShiftDown()) {
        static const juce::String kMenuMnemonics("FETNRGMIWH");
        const int menuIndex = kMenuMnemonics.indexOfChar(juce::CharacterFunctions::toUpperCase(key.getTextCharacter()));
        if (menuIndex >= 0) {
            menuBar.showMenu(menuIndex);
            return true;
        }
    }

    // One dispatcher for every named command. While a text field owns the
    // keyboard, printable single keys stay in the field (NRM-ACC-012).
    if (commandRegistry.handleKeyPress(key, !textEditing))
        return true;

    return false;
}

void MainComponent::parentHierarchyChanged()
{
    auto* window = getTopLevelComponent();
    if (window == this || window == keyWindow.getComponent())
        return;
    if (keyWindow != nullptr)
        keyWindow->removeKeyListener(this);
    keyWindow = window;
    window->addKeyListener(this);
}

bool MainComponent::keyPressed(const juce::KeyPress& key, juce::Component* originatingComponent)
{
    if (originatingComponent == keyWindow.getComponent()) {
        const auto* focused = juce::Component::getCurrentlyFocusedComponent();
        return (focused == nullptr || focused == originatingComponent) && keyPressed(key);
    }

    const bool textEditing = dynamic_cast<juce::TextEditor*>(juce::Component::getCurrentlyFocusedComponent()) != nullptr;
    const auto isUndoOrRedo = [](const commands::CommandSpec& spec) {
        return spec.id == "kantus.edit.undo" || spec.id == "kantus.edit.redo";
    };

    // A small window in front keeps its single keys. Those with Ctrl or Alt (save, undo, play)
    // work as in the main window, except where they would edit the regions behind it.
    if (dynamic_cast<juce::ResizableWindow*>(originatingComponent) != nullptr
        && dynamic_cast<DetachedPaneWindow*>(originatingComponent) == nullptr
        && commandRegistry.handleKeyPress(key, false, [&](const commands::CommandSpec& spec) {
               return spec.category != "Edit" || (isUndoOrRedo(spec) && ! textEditing);
           }))
        return true;

    if (textEditing)
        return false;

    const bool controlLike = dynamic_cast<juce::Button*>(originatingComponent) != nullptr
                             || dynamic_cast<juce::Slider*>(originatingComponent) != nullptr
                             || dynamic_cast<juce::ComboBox*>(originatingComponent) != nullptr;

    // Enter belongs to the focused control; Escape and arrows stay in its field.
    if (key == juce::KeyPress::returnKey && controlLike)
        return false;

    // Space drives user-remapped commands first, then falls back to transport togglePlay
    // even while a button or slider owns focus.
    if (key.getKeyCode() == juce::KeyPress::spaceKey && !key.getModifiers().isAnyModifierKeyDown()) {
        if (commandRegistry.handleKeyPress(key, true))
            return true;
        commandRegistry.invoke("kantus.transport.togglePlay");
        return true;
    }

    // In a view, global and navigation commands go through the registry first.
    // Edit-category keys stay with the view so region and note editing keep
    // their own context: Delete, Ctrl+C, L, U and the arrow keys. Undo and Redo
    // always go through the registry, which refreshes every view, including a
    // piano roll or mixer popped out into its own window.
    const bool viewContext = dynamic_cast<ArrangeTimelineComponent*>(originatingComponent) != nullptr
                             || dynamic_cast<PianoRollComponent*>(originatingComponent) != nullptr
                             || dynamic_cast<MixerViewComponent*>(originatingComponent) != nullptr
                             || dynamic_cast<ChannelStripComponent*>(originatingComponent) != nullptr
                             || dynamic_cast<DetachedPaneWindow*>(originatingComponent) != nullptr;
    if (viewContext) {
        const bool handled = commandRegistry.handleKeyPress(
            key, true, [&](const commands::CommandSpec& spec) { return spec.category != "Edit" || isUndoOrRedo(spec); });
        if (handled)
            return true;
    }

    return false;
}

void MainComponent::installShortcutGuard(juce::Component& root)
{
    for (auto* child : root.getChildren()) {
        if (child == nullptr)
            continue;

        const bool isView = dynamic_cast<ArrangeTimelineComponent*>(child) != nullptr
                            || dynamic_cast<PianoRollComponent*>(child) != nullptr
                            || dynamic_cast<MixerViewComponent*>(child) != nullptr
                            || dynamic_cast<ChannelStripComponent*>(child) != nullptr;

        if (isView
            || dynamic_cast<juce::Button*>(child) != nullptr
            || dynamic_cast<juce::Slider*>(child) != nullptr
            || dynamic_cast<juce::ComboBox*>(child) != nullptr) {
            child->removeKeyListener(this);
            child->addKeyListener(this);
        }

        installShortcutGuard(*child);
    }
}

void MainComponent::mouseDown(const juce::MouseEvent& event)
{
    cancelLibraryArrowLoad();

    if (event.eventComponent == &countInBtn && event.mods.isPopupMenu()) {
        showCountInMenu();
        return;
    }

    if (event.eventComponent == &clickBtn && event.mods.isPopupMenu()) {
        juce::PopupMenu menu;
        menu.addItem(1, "Accent the First Beat", true, session.isMetronomeEmphasisingBars());
        menu.addItem(2, "Only While Recording", true, session.isMetronomeRecordingOnly());

        juce::Component::SafePointer<MainComponent> safeThis(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&clickBtn),
                           [safeThis](int result) {
                               if (safeThis == nullptr || result == 0)
                                   return;
                               safeThis->commandRegistry.invoke(result == 1
                                                                     ? "kantus.transport.toggleMetronomeEmphasis"
                                                                     : "kantus.transport.toggleMetronomeRecordingOnly");
                           });
        return;
    }

    const auto pos = event.getEventRelativeTo(this).getPosition();

    if (event.mods.isPopupMenu() && controlBarBounds.contains(pos)) {
        showControlBarContextMenu();
        return;
    }

    if (event.eventComponent != this)
        return;

    if (lcdEditor != nullptr)
        commitLcdEdit(true);

    if (lcdMenuHitBounds().contains(pos)) {
        showLcdMenu();
        return;
    }

    if (lcdTempoBounds.contains(pos)) {
        lcdDragTarget = LcdDragTarget::tempo;
        lcdDragStartY = pos.y;
        lcdDragStartValue = session.getBpm();
        lcdDragMoved = false;
        return;
    }

    if (lcdFieldBounds("position").contains(pos)) {
        lcdDragTarget = LcdDragTarget::position;
        lcdDragStartY = pos.y;
        lcdDragStartValue = session.getEdit().tempoSequence.toBeats(
                                session.getEdit().getTransport().getPosition()).inBeats();
        lcdDragMoved = false;
        return;
    }

    if (lcdSignatureBounds.contains(pos)) {
        beginLcdEdit(LcdEditTarget::signature);
        return;
    }

    if (showLibrary && libraryBounds.contains(pos)) {
        if (librarySf2BrowserActive) {
            if (librarySf2BackBarBounds.contains(pos)) {
                closeLibrarySf2Browser();
                libraryKeyTarget.grabKeyboardFocus();
                return;
            }
            for (int vis = 0; vis < static_cast<int>(librarySf2RowBounds.size()); ++vis) {
                if (librarySf2RowBounds[static_cast<std::size_t>(vis)].contains(pos)) {
                    libraryKeyTarget.grabKeyboardFocus();
                    applySf2PresetFromBrowser(vis);
                    return;
                }
            }
            return;
        }

        for (int i = 0; i < static_cast<int>(libraryCategoryRowBounds.size())
                             && i < static_cast<int>(libraryCategories.size()); ++i) {
            if (libraryCategoryRowBounds[static_cast<std::size_t>(i)].contains(pos)) {
                libraryKeyTarget.grabKeyboardFocus();
                libraryCategory = libraryCategories[static_cast<std::size_t>(i)].name;
                libraryScrollOffset = 0;
                for (int itemIdx = 1; itemIdx <= libraryCategoryBox.getNumItems(); ++itemIdx) {
                    if (libraryCategoryBox.getItemText(itemIdx - 1).equalsIgnoreCase(libraryCategory)) {
                        libraryCategoryBox.setSelectedId(itemIdx, juce::dontSendNotification);
                        break;
                    }
                }
                updateLibraryFilter();
                return;
            }
        }

        for (int i = 0; i < static_cast<int>(libraryRowBounds.size()); ++i) {
            if (libraryRowBounds[static_cast<std::size_t>(i)].contains(pos)) {
                libraryKeyTarget.grabKeyboardFocus();

                if (event.mods.isPopupMenu()) {
                    selectedPatchIndex = i;
                    showLibraryRowMenu(i);
                } else {
                    applyLibraryPatch(i);
                }

                return;
            }
        }
    }

}

void MainComponent::mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    const auto pos = event.getEventRelativeTo(this).getPosition();
    if (!showLibrary || !libraryBounds.contains(pos)) {
        juce::Component::mouseWheelMove(event, wheel);
        return;
    }

    if (!librarySf2BrowserActive && libraryCategoryListBounds.contains(pos)) {
        const int totalCats = static_cast<int>(libraryCategories.size());
        const int maxCatOff = std::max(0, totalCats - std::max(1, libraryCategoryVisibleSlotCount));
        if (maxCatOff > 0 && std::abs(wheel.deltaY) >= 1.0e-4f) {
            const int step = wheel.deltaY > 0.0f ? -3 : 3;
            const int next = juce::jlimit(0, maxCatOff, libraryCategoryScrollOffset + step);
            if (next != libraryCategoryScrollOffset) {
                libraryCategoryScrollOffset = next;
                resized();
                repaint(libraryBounds);
            }
        }
        return;
    }

    const int totalCount = librarySf2BrowserActive
                               ? static_cast<int>(librarySf2VisibleIndices.size())
                               : static_cast<int>(visibleLibraryPatches.size());
    const int slots = std::max(1, libraryVisibleSlotCount);
    const int maxOffset = std::max(0, totalCount - slots);
    if (maxOffset <= 0 || std::abs(wheel.deltaY) < 1.0e-4f)
        return;

    const int step = wheel.deltaY > 0.0f ? -3 : 3;
    const int next = juce::jlimit(0, maxOffset, libraryScrollOffset + step);
    if (next != libraryScrollOffset) {
        libraryScrollOffset = next;
        resized();
        repaint(libraryBounds);
    }
}

void MainComponent::mouseDrag(const juce::MouseEvent& event)
{
    if (lcdDragTarget == LcdDragTarget::none || event.eventComponent != this)
        return;

    const int deltaY = lcdDragStartY - event.getPosition().y;
    if (std::abs(deltaY) < 2)
        return;

    lcdDragMoved = true;

    if (lcdDragTarget == LcdDragTarget::tempo) {
        if (!lcdDragTransactionOpen) {
            session.getEdit().getUndoManager().beginNewTransaction("Set Tempo");
            lcdDragTransactionOpen = true;
        }
        if (! session.setBpm(juce::jlimit(20.0, 300.0, lcdDragStartValue + deltaY * 0.25)))
            showNotice("Stop recording first.");
    } else {
        session.setPositionBeats(juce::jmax(0.0, lcdDragStartValue + deltaY * 0.25));
    }

    syncFromSession();
    repaint(controlBarBounds);
}

void MainComponent::mouseUp(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
    if (lcdDragTarget == LcdDragTarget::none)
        return;

    const auto target = lcdDragTarget;
    const bool moved = lcdDragMoved;
    lcdDragTarget = LcdDragTarget::none;
    lcdDragMoved = false;
    lcdDragTransactionOpen = false;

    if (!moved) {
        if (target == LcdDragTarget::tempo)
            beginLcdEdit(LcdEditTarget::tempo);
        else if (target == LcdDragTarget::position)
            beginLcdEdit(LcdEditTarget::position);
    }
}

void MainComponent::resized()
{
    auto area = getLocalBounds();
    const int gap4 = px(norma::core::space::s4);
    const int gap8 = px(norma::core::space::s8);
    const int gap12 = px(norma::core::space::s12);
    const int ctrlMd = px(norma::core::size::controlMd);
    const int rowH = px(norma::core::size::row);

    // In-window menu bar above the control bar (File, Edit, Track, ...).
    menuBarBounds = area.removeFromTop(px(norma::core::size::controlMd));
    // The song's name takes what the menus leave, and is cut before they are.
    const int nameWidth = juce::jlimit(0, px(norma::core::space::s48 * 6.0f),
                                       menuBarBounds.getWidth() - menuBarWidth() - gap12);
    menuBar.setBounds(menuBarBounds.withTrimmedRight(nameWidth));
    songNameLabel.setFont(laf.makeFont(norma::core::text::label));
    songNameLabel.setBounds(menuBarBounds.withLeft(menuBarBounds.getRight() - nameWidth).withTrimmedRight(gap8));

    // Top Control Bar. ControlBarModel owns the layout: view buttons pinned to
    // both edges, the transport, LCD and mode buttons as one cluster with the
    // LCD centred on the window, collapsing in a fixed order at narrow widths.
    const int controlBarH = px(norma::core::size::bar + norma::core::space::s12);
    controlBarBounds = area.removeFromTop(controlBarH);
    auto bar = controlBarBounds.reduced(gap12, px(norma::core::space::s6));

    const auto barLayout = ControlBarModel::layout(bar.getWidth(), bar.getHeight(), controlBarConfig);
    hiddenControlBarItems = barLayout.hidden;
    controlBarSlots.clear();
    controlBarSlots.reserve(barLayout.slots.size());
    for (const auto& slot : barLayout.slots) {
        auto translated = slot;
        if (slot.visible) {
            // Buttons keep the standard control height, centred in the taller bar.
            translated.bounds = slot.bounds.translated(bar.getX(), bar.getY())
                                    .withSizeKeepingCentre(slot.bounds.getWidth(), std::min(ctrlMd, bar.getHeight()));
        } else {
            translated.bounds = {};
        }
        controlBarSlots.push_back(translated);
    }

    auto slotBounds = [this](const juce::String& id) {
        for (const auto& slot : controlBarSlots) {
            if (slot.id == id && slot.visible)
                return slot.bounds;
        }
        return juce::Rectangle<int>{};
    };
    auto placeButton = [&slotBounds](juce::Component& button, const juce::String& id) {
        const auto bounds = slotBounds(id);
        button.setVisible(!bounds.isEmpty());
        button.setBounds(bounds);
    };

    placeButton(libraryBtn, "library");
    placeButton(inspectorBtn, "inspector");
    placeButton(editorBtn, "editor");
    placeButton(mixerBtn, "mixer");
    placeButton(rewindBtn, "rewind");
    placeButton(forwardBtn, "forward");
    placeButton(stopBtn, "stop");
    placeButton(playBtn, "play");
    placeButton(recordBtn, "record");
    placeButton(cycleBtn, "cycle");
    placeButton(replaceBtn, "replace");
    placeButton(punchBtn, "punch");
    placeButton(lowLatencyBtn, "lowLatency");
    placeButton(tunerBtn, "tuner");
    placeButton(countInBtn, "countIn");
    placeButton(clickBtn, "metronome");
    {
        auto volume = slotBounds("masterVolume");
        volumeLabel.setFont(laf.makeFont(norma::core::text::label));
        volumeLabel.setVisible(! volume.isEmpty());
        volumeLabel.setBounds(volume.removeFromLeft(juce::jmin(volume.getWidth(), laf.fittedWidth(volumeLabel))));
        masterVolumeSlider.setVisible(! volume.isEmpty());
        masterVolumeSlider.setBounds(volume);
    }
    const bool showOutputMeter = controlBarConfig.isEnabled("outputMeter");
    if (outputMeter != nullptr) {
        const auto meterBounds = showOutputMeter ? slotBounds("outputMeter") : juce::Rectangle<int>{};
        outputMeter->setVisible(!meterBounds.isEmpty());
        outputMeter->setBounds(meterBounds);
    }
    if (showOutputMeter) {
        masterVolumeSlider.setVisible(false);
        volumeLabel.setVisible(false);
    }

    placeButton(listEditorsBtn, "listEditors");
    placeButton(komitesPillBtn, "komitesLive");
    placeButton(snapshotBtn, "snapshots");
    placeButton(moreControlsBtn, "more");
    applyControlBarSegments();

    lcdBounds = barLayout.lcdBounds.translated(bar.getX(), bar.getY());
    lcdFields.clear();
    for (const auto& field : barLayout.lcdFields)
        lcdFields.push_back({ field.id, field.bounds.translated(bar.getX(), bar.getY()) });

    // LCD hit boxes belong to layout so click to edit works before the first paint.
    lcdTempoBounds = lcdFieldBounds("tempo");
    lcdSignatureBounds = lcdFieldBounds("signature");

    // Leading collapsible Library pane (two-column Miller layout at 384 px on wide windows)
    if (showLibrary) {
        const int libW = getWidth() >= 1000
                             ? px(norma::core::space::s48 * 8.0f)
                             : px(norma::core::space::s48 * 5.0f + norma::core::space::s12);
        libraryBounds = area.removeFromLeft(libW);

        auto libInner = libraryBounds.reduced(gap12, gap8);
        libInner.removeFromTop(px(norma::core::space::s24)
                               + px(norma::core::space::s6));
        librarySearchBounds = libInner.removeFromTop(px(norma::core::space::s32));
        auto searchEditorBounds = librarySearchBounds;
        if (librarySearch.getText().trim().isNotEmpty())
            clearSearchBtn.setBounds(searchEditorBounds.removeFromRight(px(norma::core::space::s48))
                                         .reduced(px(norma::core::space::s2)));
        else
            clearSearchBtn.setBounds({});
        librarySearch.setBounds(searchEditorBounds);
        librarySearch.setIndents(px(norma::core::space::s24 + norma::core::space::s6), 0);

        libInner.removeFromTop(px(norma::core::space::s6));
        auto filterRow = libInner.removeFromTop(ctrlMd);
        if (librarySf2BrowserActive) {
            const int viewW = (filterRow.getWidth() - gap4) * 44 / 100;
            libraryViewBox.setBounds(filterRow.removeFromLeft(viewW));
            filterRow.removeFromLeft(gap4);
            libraryCategoryBox.setBounds(filterRow);
        } else {
            libraryViewBox.setBounds(filterRow);
            libraryCategoryBox.setBounds({});
        }

        libInner.removeFromTop(px(norma::core::space::s6));
        libraryLinkToggle.setBounds(libInner.removeFromTop(px(norma::core::size::controlSm)));
        libInner.removeFromTop(px(norma::core::space::s6));

        if (librarySf2BrowserActive) {
            librarySf2BackBarBounds = libInner.removeFromTop(px(norma::core::size::controlSm));
            libInner.removeFromTop(gap4);
        } else {
            librarySf2BackBarBounds = {};
            libInner.removeFromTop(px(norma::core::font::lineHeight::xs) + gap4);
        }

        // The footer is cut from the list area first, so no row can sit under its buttons.
        auto bottomRow = libInner.removeFromBottom(ctrlMd);
        libInner.removeFromBottom(gap8);

        if (librarySf2BrowserActive) {
            libraryCategoryListBounds = {};
            libraryCategoryRowBounds.clear();
            libraryListBounds = libInner;
            libraryVisibleSlotCount = std::max(1, libraryListBounds.getHeight() / rowH);
            libraryRowBounds.assign(libraryRows.size(), {});
            const int totalSf2 = static_cast<int>(librarySf2VisibleIndices.size());
            const int maxOff = std::max(0, totalSf2 - libraryVisibleSlotCount);
            libraryScrollOffset = juce::jlimit(0, maxOff, libraryScrollOffset);
            auto listSlice = libraryListBounds;
            if (totalSf2 > libraryVisibleSlotCount)
                listSlice.removeFromRight(gap8);

            librarySf2RowBounds.assign(static_cast<std::size_t>(totalSf2), {});
            for (int vis = libraryScrollOffset; vis < totalSf2; ++vis) {
                if (listSlice.getHeight() < rowH)
                    break;
                librarySf2RowBounds[static_cast<std::size_t>(vis)] = listSlice.removeFromTop(rowH);
            }
        } else {
            librarySf2RowBounds.clear();
            const int catColW = juce::jlimit(px(norma::core::space::s48 * 2.5f + norma::core::space::s8),
                                             std::max(1, libInner.getWidth() * 38 / 100),
                                             px(norma::core::space::s48 * 2.5f + norma::core::space::s16));
            libraryCategoryListBounds = libInner.removeFromLeft(catColW);
            libInner.removeFromLeft(px(norma::core::space::s6));
            libraryListBounds = libInner;

            libraryCategoryVisibleSlotCount = std::max(1, libraryCategoryListBounds.getHeight() / rowH);
            const int totalCats = static_cast<int>(libraryCategories.size());
            const int maxCatOff = std::max(0, totalCats - libraryCategoryVisibleSlotCount);
            libraryCategoryScrollOffset = juce::jlimit(0, maxCatOff, libraryCategoryScrollOffset);
            auto catSlice = libraryCategoryListBounds;
            libraryCategoryRowBounds.assign(static_cast<std::size_t>(totalCats), {});
            for (int c = libraryCategoryScrollOffset; c < totalCats; ++c) {
                if (catSlice.getHeight() < rowH)
                    break;
                libraryCategoryRowBounds[static_cast<std::size_t>(c)] = catSlice.removeFromTop(rowH);
            }

            libraryVisibleSlotCount = std::max(1, libraryListBounds.getHeight() / rowH);
            const int totalVis = static_cast<int>(visibleLibraryPatches.size());
            const int maxOff = std::max(0, totalVis - libraryVisibleSlotCount);
            libraryScrollOffset = juce::jlimit(0, maxOff, libraryScrollOffset);
            auto listSlice = libraryListBounds;
            if (totalVis > libraryVisibleSlotCount)
                listSlice.removeFromRight(gap8);

            libraryRowBounds.assign(libraryRows.size(), {});
            for (int vis = libraryScrollOffset; vis < totalVis; ++vis) {
                if (listSlice.getHeight() < rowH)
                    break;
                const int patchIndex = visibleLibraryPatches[static_cast<std::size_t>(vis)];
                libraryRowBounds[static_cast<std::size_t>(patchIndex)] = listSlice.removeFromTop(rowH);
            }
        }

        libraryPreviewBtn.setBounds(bottomRow.removeFromLeft(px(norma::core::space::s48 * 1.6f)));
        bottomRow.removeFromLeft(px(norma::core::space::s4));
        scanVst3Btn.setBounds(bottomRow);
    } else {
        libraryBounds = {};
        librarySearchBounds = {};
        libraryCategoryListBounds = {};
        libraryListBounds = {};
        librarySf2BackBarBounds = {};
        clearSearchBtn.setBounds({});
        libraryCategoryRowBounds.clear();
        libraryRowBounds.clear();
        librarySf2RowBounds.clear();
    }

    libraryKeyTarget.setBounds(showLibrary ? libraryBounds : juce::Rectangle<int>());

    // Leading collapsible Inspector pane (256 px contract, Region card + two channel strips)
    inspectorBtn.setToggleState(isInspectorVisible(), juce::dontSendNotification);
    if (isInspectorVisible()) {
        const int inspW = px(norma::core::space::s48 * 5.0f + norma::core::space::s16);
        inspectorBounds = area.removeFromLeft(inspW);

        auto insp = inspectorBounds.reduced(gap8, gap8);
        insp.removeFromTop(px(norma::core::font::lineHeight::size3xl + norma::core::space::s4));

        const int minStripH = px(norma::core::space::s48 * 5.0f);
        const bool hasRegion = regionInspector != nullptr && regionInspector->hasClips();
        const int preferredRegionH = regionInspector != nullptr ? regionInspector->preferredHeight() : 0;

        // The strips get at least half of the Inspector's height; the Region card keeps its
        // preferred height when it fits above them and gives way when it cannot.
        const int stripFloorH = juce::jmax(minStripH, insp.getHeight() / 2);
        int regionH = preferredRegionH;

        if (hasRegion && preferredRegionH > 0)
            regionH = juce::jmin(preferredRegionH,
                                juce::jmax(0, insp.getHeight() - gap8 - stripFloorH));

        if (hasRegion && regionH >= px(norma::core::space::s32)) {
            regionInspector->setBounds(insp.removeFromTop(regionH));
            insp.removeFromTop(gap8);
            regionInspector->setVisible(true);
        } else if (regionInspector != nullptr) {
            regionInspector->setBounds({});
            regionInspector->setVisible(false);
        }

        // Logic's Inspector: the selected track's strip beside its Stereo Out strip, each
        // taking the full remaining height. The output strip no longer costs height.
        const int stripGap = px(norma::core::space::s8);
        const int columnW = juce::jmax(0, (insp.getWidth() - stripGap) / 2);
        auto trackColumn = insp.removeFromLeft(columnW);
        insp.removeFromLeft(juce::jmin(stripGap, insp.getWidth()));
        auto masterColumn = insp;

        if (inspectorTrackStrip != nullptr) {
            inspectorTrackStrip->setBounds(trackColumn);
            inspectorTrackStrip->setVisible(true);
        }
        if (inspectorMasterStrip != nullptr) {
            inspectorMasterStrip->setBounds(masterColumn);
            inspectorMasterStrip->setVisible(true);
        }
    } else {
        inspectorBounds = {};
        for (auto* strip : { inspectorTrackStrip.get(), inspectorMasterStrip.get() })
            if (strip != nullptr)
                strip->setVisible(false);

        if (regionInspector != nullptr) {
            regionInspector->setBounds({});
            regionInspector->setVisible(false);
        }
    }

    // The ask line stands under everything but the Library and the Inspector.
    if (askLine != nullptr)
        askLine->setBounds(area.removeFromBottom(AskLineComponent::preferredHeight()));

    // Collapsible Bottom Pane with unified single 34 px header bar across Mixer / Piano Roll / Session Player / Audio Track.
    const int splitterH = px(kDockSplitterHeight);
    const int dockMinH = px(kMinDockHeight);
    const int dockBarH = px(norma::core::space::s32 + norma::core::space::s2);
    dockMaxHeight = area.getHeight() - splitterH - px(kMinArrangeHeight);
    const bool dockShown = showBottomPane && dockMaxHeight >= dockMinH;

    if (dockShown) {
        const int bottomH = juce::jlimit(dockMinH, dockMaxHeight, readBottomDockHeight(session.getEdit()));
        bottomPaneBounds = area.removeFromBottom(bottomH);
        dockSplitterBounds = area.removeFromBottom(splitterH);

        auto bottomBar = bottomPaneBounds.withHeight(dockBarH).reduced(gap12, gap4);
        const int ctrlSm = px(norma::core::size::controlSm);
        bottomMixerTabBtn.setVisible(true);
        bottomEditorTabBtn.setVisible(true);
        bottomPlayerTabBtn.setVisible(true);
        bottomJamTabBtn.setVisible(jamTabActive);
        bottomSectionsTabBtn.setVisible(true);
        bottomAudioTabBtn.setVisible(true);
        bottomMixerTabBtn.setBounds(bottomBar.removeFromLeft(px(norma::core::space::s48 * 2.0f - norma::core::space::s8)).withSizeKeepingCentre(px(norma::core::space::s48 * 2.0f - norma::core::space::s8), ctrlSm));
        bottomEditorTabBtn.setBounds(bottomBar.removeFromLeft(px(norma::core::space::s48 * 2.0f + norma::core::space::s8)).withSizeKeepingCentre(px(norma::core::space::s48 * 2.0f + norma::core::space::s8), ctrlSm));
        bottomPlayerTabBtn.setBounds(bottomBar.removeFromLeft(px(norma::core::space::s48 * 2.0f + norma::core::space::s12)).withSizeKeepingCentre(px(norma::core::space::s48 * 2.0f + norma::core::space::s12), ctrlSm));
        if (jamTabActive)
            bottomJamTabBtn.setBounds(bottomBar.removeFromLeft(px(norma::core::space::s48 * 1.5f)).withSizeKeepingCentre(px(norma::core::space::s48 * 1.5f), ctrlSm));
        bottomSectionsTabBtn.setBounds(bottomBar.removeFromLeft(px(norma::core::space::s48 * 2.0f)).withSizeKeepingCentre(px(norma::core::space::s48 * 2.0f), ctrlSm));
        bottomAudioTabBtn.setBounds(bottomBar.removeFromLeft(px(norma::core::space::s48 * 2.0f - norma::core::space::s4)).withSizeKeepingCentre(px(norma::core::space::s48 * 2.0f - norma::core::space::s4), ctrlSm));
        const int tabsRightX = bottomAudioTabBtn.getRight();

        auto dockContent = bottomPaneBounds.withTrimmedTop(dockBarH);
        if (mixerView != nullptr && mixerPopOutWindow == nullptr) {
            mixerView->setEmbeddedLeftInset(tabsRightX - bottomPaneBounds.getX() + gap8);
            mixerView->setBounds(bottomPaneBounds);
        } else if (mixerView != nullptr) {
            mixerView->setEmbeddedLeftInset(0);
        }
        if (pianoRollView != nullptr && pianoRollPopOutWindow == nullptr)
            pianoRollView->setBounds(dockContent);
        // The player's header is the tab row, like the mixer's.
        if (dockedKomitesPlayerView != nullptr) {
            dockedKomitesPlayerView->setEmbeddedLeftInset(tabsRightX - bottomPaneBounds.getX());
            dockedKomitesPlayerView->setBounds(bottomPaneBounds);
        }
        if (dockedJamView != nullptr) {
            dockedJamViewport.setBounds(dockContent);
            const int vpW = std::max(dockContent.getWidth() - dockedJamViewport.getScrollBarThickness(), 680);
            const int vpH = std::max(dockContent.getHeight(), dockedJamView->getNeededHeight());
            dockedJamView->setBounds(0, 0, vpW, vpH);
        } else {
            dockedJamViewport.setBounds({});
        }
        if (dockedSectionBandView != nullptr) {
            dockedSectionsViewport.setBounds(dockContent);
            const int vpW = std::max(dockContent.getWidth() - dockedSectionsViewport.getScrollBarThickness(), 680);
            const int vpH = std::max(dockContent.getHeight(), px(norma::core::space::s48 * 9.0f));
            dockedSectionBandView->setBounds(0, 0, vpW, vpH);
        } else {
            dockedSectionsViewport.setBounds({});
        }
        if (dockedAudioView != nullptr)
            dockedAudioView->setBounds(dockContent);

        for (auto* tabBtn : { &bottomMixerTabBtn, &bottomEditorTabBtn, &bottomPlayerTabBtn,
                              &bottomJamTabBtn, &bottomSectionsTabBtn, &bottomAudioTabBtn })
            tabBtn->toFront(false);
    } else {
        bottomPaneBounds = {};
        dockSplitterBounds = {};
        bottomMixerTabBtn.setVisible(false);
        bottomEditorTabBtn.setVisible(false);
        bottomPlayerTabBtn.setVisible(false);
        bottomJamTabBtn.setVisible(false);
        bottomSectionsTabBtn.setVisible(false);
        bottomAudioTabBtn.setVisible(false);
        dockedJamViewport.setBounds({});
        dockedSectionsViewport.setBounds({});
    }

    if (dockSplitter != nullptr) {
        dockSplitter->setBounds(dockSplitterBounds);
        dockSplitter->setVisible(dockShown);
    }
    // In a window of their own they are always visible, whatever this window shows.
    if (mixerView != nullptr && mixerPopOutWindow == nullptr && mixerView->getParentComponent() == this)
        mixerView->setVisible(dockShown && activeBottomTab == BottomTab::mixer);
    if (pianoRollView != nullptr && pianoRollPopOutWindow == nullptr && pianoRollView->getParentComponent() == this)
        pianoRollView->setVisible(dockShown && activeBottomTab == BottomTab::editor);
    if (dockedKomitesPlayerView != nullptr)
        dockedKomitesPlayerView->setVisible(dockShown && activeBottomTab == BottomTab::sessionPlayer);
    dockedJamViewport.setVisible(dockShown && activeBottomTab == BottomTab::jam
                                 && dockedJamView != nullptr);
    dockedSectionsViewport.setVisible(dockShown && activeBottomTab == BottomTab::sections
                                      && dockedSectionBandView != nullptr);
    if (dockedAudioView != nullptr)
        dockedAudioView->setVisible(dockShown && activeBottomTab == BottomTab::audioTrack);

    // Right pane (Lists) sits between the workspace and the bottom pane edge.
    // The right pane narrows before the arrange drops below its minimum width, and hides when too narrow.
    if (rightPane != nullptr && rightPane->isVisible()) {
        const int paneMin = RightPaneHost::State::minWidthFor(rightPane->getActivePane());
        const int paneW = juce::jmin(juce::jlimit(paneMin,
                                                  RightPaneHost::State::kMaxWidth,
                                                  rightPane->getPaneWidth()),
                                     area.getWidth() - px(kMinArrangeWidth));
        if (paneW >= paneMin)
            rightPane->setBounds(area.removeFromRight(paneW));
        else
            rightPane->setBounds({});
    } else if (rightPane != nullptr) {
        rightPane->setBounds({});
    }

    // Center Arrange Workspace
    arrangeBounds = area;
    if (arrangeView != nullptr)
        arrangeView->setBounds(arrangeBounds);

    // Optional inline EQ editor overlay card (used by --view eq and quick inline inspect)
    if (inlineEqOverlayView != nullptr) {
        const int eqW = std::min(px(norma::core::space::s48 * 14.0f), arrangeBounds.getWidth() - gap12 * 2);
        const int eqH = std::min(px(norma::core::space::s48 * 9.0f), arrangeBounds.getHeight() - gap12 * 2);
        const auto overlayBox = arrangeBounds.withSizeKeepingCentre(eqW, eqH);
        inlineEqOverlayFrameBounds = overlayBox.expanded(px(norma::core::space::s2));
        inlineEqOverlayView->setBounds(overlayBox);
        inlineEqOverlayView->toFront(false);
    } else {
        inlineEqOverlayFrameBounds = {};
    }

    placeNoticeBanner();

    if (settingsPreview != nullptr) {
        const int panelW = std::min(px(norma::core::space::s48 * 12.0f), arrangeBounds.getWidth() - gap12 * 2);
        const int panelH = std::min(px(norma::core::space::s48 * 10.5f), arrangeBounds.getHeight() - gap12 * 2);
        settingsPreview->setBounds(arrangeBounds.withSizeKeepingCentre(panelW, panelH));
        settingsPreview->toFront(false);
    }

    if (screenshotOverlay != nullptr) {
        const int overlayW = screenshotOverlaySize.x > 0 ? screenshotOverlaySize.x : arrangeBounds.getWidth();
        const int overlayH = screenshotOverlaySize.y > 0 ? screenshotOverlaySize.y : arrangeBounds.getHeight();
        screenshotOverlay->setBounds(arrangeBounds.withSizeKeepingCentre(
            std::min(overlayW, arrangeBounds.getWidth() - gap12 * 2),
            std::min(overlayH, arrangeBounds.getHeight() - gap12 * 2)));
        screenshotOverlay->toFront(false);
    }

    // Predictable Tab order, in reading order: control bar, Library, Inspector, arrange canvas, dock.
    int focusOrder = 1;
    for (auto* btn : std::initializer_list<juce::Component*> {
             &libraryBtn, &inspectorBtn, &editorBtn, &mixerBtn,
             &rewindBtn, &forwardBtn, &stopBtn, &playBtn, &recordBtn, &cycleBtn,
             &replaceBtn, &punchBtn, &lowLatencyBtn, &countInBtn, &clickBtn, &tunerBtn,
             &masterVolumeSlider, &listEditorsBtn, &komitesPillBtn, &snapshotBtn, &moreControlsBtn })
        btn->setExplicitFocusOrder(focusOrder++);

    for (auto* c : std::initializer_list<juce::Component*> {
             &librarySearch, &clearSearchBtn, &libraryCategoryBox, &libraryKeyTarget, &libraryPreviewBtn,
             &scanVst3Btn })
        c->setExplicitFocusOrder(focusOrder++);

    if (inspectorTrackStrip != nullptr)
        inspectorTrackStrip->setExplicitFocusOrder(40);
    if (inspectorMasterStrip != nullptr)
        inspectorMasterStrip->setExplicitFocusOrder(41);
    if (arrangeView != nullptr)
        arrangeView->setExplicitFocusOrder(60);
    if (dockSplitter != nullptr)
        dockSplitter->setExplicitFocusOrder(70);
    bottomMixerTabBtn.setExplicitFocusOrder(75);
    bottomEditorTabBtn.setExplicitFocusOrder(76);
    bottomPlayerTabBtn.setExplicitFocusOrder(77);
    bottomAudioTabBtn.setExplicitFocusOrder(78);
    if (mixerView != nullptr)
        mixerView->setExplicitFocusOrder(80);
    if (pianoRollView != nullptr)
        pianoRollView->setExplicitFocusOrder(90);

    if (askLine != nullptr) {
        askLine->setExplicitFocusOrder(95);
        askLine->placeList();
        placeAurisCard();
        askLine->getList().toFront(false);
    }

    placeHearBeforeVeil();

    installShortcutGuard(*this);
}

void MainComponent::paint(juce::Graphics& g)
{
    FrameProbe::get().beginPaint();
    const auto& t = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(t.surface_base));

    const auto clip = g.getClipBounds();

    // The menu row runs to the window's edge, under the song's name.
    g.setColour(NormaLookAndFeel::colour(t.surface_chrome));
    g.fillRect(menuBarBounds);

    if (clip.intersects(controlBarBounds))
        paintControlBar(g, controlBarBounds);
    if (showLibrary && clip.intersects(libraryBounds))
        paintLibraryPane(g, libraryBounds);
    if (! inspectorBounds.isEmpty() && clip.intersects(inspectorBounds))
        paintInspectorPane(g, inspectorBounds);
    if (showBottomPane && !bottomPaneBounds.isEmpty() && clip.intersects(bottomPaneBounds))
        paintBottomPane(g, bottomPaneBounds);
}

void MainComponent::paintOverChildren(juce::Graphics& g)
{
    const auto& t = laf.theme();

    // Open-menu preview for the screenshot harness. It paints through the same
    // LookAndFeel methods as a real popup menu, so the row rhythm and colours match.
    if (menuPreviewIndex >= 0 && menuModel != nullptr) {
        const auto names = menuModel->getMenuBarNames();
        if (menuPreviewIndex < names.size()) {
            auto menu = menuModel->getMenuForIndex(menuPreviewIndex, names[menuPreviewIndex]);

            struct PreviewRow {
                juce::String text;
                juce::String shortcut;
                bool separator = false;
                bool enabled = true;
                bool ticked = false;
                bool subMenu = false;
                int height = 0;
            };

            std::vector<PreviewRow> rows;
            int width = px(norma::core::space::s48 * 5.0f);
            int height = px(norma::core::space::s8);
            juce::PopupMenu::MenuItemIterator iterator(menu);
            while (iterator.next()) {
                const auto& item = iterator.getItem();
                int idealWidth = 0;
                int idealHeight = 0;
                laf.getIdealPopupMenuItemSize(item.text,
                                              item.isSeparator,
                                              px(norma::core::size::controlMd),
                                              idealWidth,
                                              idealHeight);
                PreviewRow row;
                row.text = item.text;
                row.shortcut = item.shortcutKeyDescription;
                row.separator = item.isSeparator;
                row.enabled = item.isEnabled;
                row.ticked = item.isTicked;
                row.subMenu = item.subMenu != nullptr;
                row.height = idealHeight;
                rows.push_back(row);
                width = std::max(width, idealWidth);
                height += idealHeight;
            }

            int x = menuBarBounds.getX();
            for (int i = 0; i < menuPreviewIndex; ++i)
                x += laf.getMenuBarItemWidth(menuBar, i, names[i]);
            const int y = menuBarBounds.getBottom();

            g.saveState();
            g.addTransform(juce::AffineTransform::translation(static_cast<float>(x), static_cast<float>(y)));
            laf.drawPopupMenuBackground(g, width, height);

            int rowY = px(norma::core::space::s4);
            int rowIndex = 0;
            for (const auto& row : rows) {
                const auto rowRect = juce::Rectangle<int>(px(norma::core::space::s4),
                                                          rowY,
                                                          width - px(norma::core::space::s8),
                                                          row.height);
                const bool highlighted = !row.separator
                                         && row.enabled
                                         && rowIndex == menuPreviewHighlight;
                laf.drawPopupMenuItem(g,
                                      rowRect,
                                      row.separator,
                                      row.enabled,
                                      highlighted,
                                      row.ticked,
                                      row.subMenu,
                                      row.text,
                                      row.shortcut,
                                      nullptr,
                                      nullptr);
                rowY += row.height;
                if (!row.separator)
                    ++rowIndex;
            }

            g.restoreState();
        }
    }

    if (inlineEqOverlayView != nullptr && !inlineEqOverlayFrameBounds.isEmpty()) {
        g.setColour(NormaLookAndFeel::colour(t.line_edge));
        g.drawRoundedRectangle(inlineEqOverlayFrameBounds.toFloat(),
                               norma::core::radius::md,
                               norma::core::border::width);
    }

    if (debugTooltip) {
        const auto anchor = clickBtn.getBounds();
        const int tipW = px(norma::core::space::s48 * 7.0f);
        const int tipH = px(norma::core::space::s48);
        const int tipX = juce::jlimit(px(norma::core::space::s8),
                                      getWidth() - tipW - px(norma::core::space::s8),
                                      anchor.getCentreX() - tipW / 2);
        const int tipY = controlBarBounds.getBottom() + px(norma::core::space::s8);
        g.saveState();
        g.addTransform(juce::AffineTransform::translation(static_cast<float>(tipX), static_cast<float>(tipY)));
        laf.drawTooltip(g, clickBtn.getTooltip(), tipW, tipH);
        g.restoreState();
    }

    // Region focus ring: only shown in the explicit --view focus inspection mode.
    if (debugFocusRing) {
        g.setColour(NormaLookAndFeel::colour(t.line_ring));
        g.drawRoundedRectangle(inspectorBounds.toFloat().reduced(static_cast<float>(px(norma::core::border::width))),
                               norma::core::radius::sm,
                               norma::core::focus::width);
        FrameProbe::get().endPaint();
        return;
    }

    if (fileDropActive) {
        const auto dropArea = getLocalBounds().toFloat().reduced(norma::core::space::s2);
        g.setColour(NormaLookAndFeel::colour(t.state_hover));
        g.fillRoundedRectangle(dropArea, norma::core::radius::sm);
        g.setColour(NormaLookAndFeel::colour(t.accent_fill));
        g.drawRoundedRectangle(dropArea, norma::core::radius::sm, norma::core::focus::width);
        g.setFont(laf.makeFont(norma::core::text::strong));
        g.drawFittedText("Drop audio or MIDI here",
                         getLocalBounds().reduced(px(norma::core::space::s12)),
                         juce::Justification::centred,
                         1);
    }
    FrameProbe::get().endPaint();
}

bool MainComponent::isInterestedInFileDrag(const juce::StringArray& files)
{
    for (const auto& path : files) {
        const auto ext = juce::File(path).getFileExtension().toLowerCase();
        if (ArrangeTimelineComponent::isSupportedDropExtension(ext))
            return true;
    }
    return false;
}

void MainComponent::fileDragEnter(const juce::StringArray& files, int, int)
{
    // The hint and the highlight appear only for files Kantus can import.
    fileDropActive = isInterestedInFileDrag(files);
    repaint();
}

void MainComponent::fileDragExit(const juce::StringArray&)
{
    fileDropActive = false;
    repaint();
}

void MainComponent::openFirstRecording(const juce::File& original, const juce::File& importFile,
                                       std::optional<juce::Point<int>> droppedAt)
{
    auto& edit = session.getEdit();
    auto& project = session.getProjectController();

    const auto canTakeIt = [](te::Track* track) -> te::AudioTrack* {
        auto* audio = dynamic_cast<te::AudioTrack*>(track);
        return audio != nullptr && audio->getClips().isEmpty() && ! ProjectController::isMidiTrack(*audio)
                       && ! ProjectController::isAuxBusTrack(*audio) && ! komites::KomitesController::isPlayerTrack(*audio)
                   ? audio
                   : nullptr;
    };

    // The empty audio track it was dropped on, else the selected one, else an empty Vocals track.
    te::AudioTrack* target = nullptr;
    if (droppedAt.has_value() && arrangeBounds.contains(*droppedAt))
        target = canTakeIt(arrangeView->getTrackAt(arrangeView->getLocalPoint(this, *droppedAt)));
    if (target == nullptr)
        target = canTakeIt(getSelectedTrack());
    for (auto* track : te::getAudioTracks(edit))
        if (target == nullptr && track != nullptr && track->getName() == "Vocals")
            target = canTakeIt(track);
    if (target == nullptr)
        target = project.addAudioTrack(original.getFileNameWithoutExtension());

    auto* imported = target != nullptr ? project.importAudioFile(*target, importFile, 0.0) : nullptr;
    auto* clip = dynamic_cast<te::WaveAudioClip*>(imported);
    if (clip == nullptr) {
        showNotice("Could not import " + original.getFileName() + ".");
        return;
    }

    juce::AudioBuffer<float> audio;
    double rate = 0.0;
    juce::String extractError;
    const bool read = AudioToMidiWorkflow::extractClipAudio(edit, *clip, audio, rate, extractError);
    const auto range = read ? SongSketch::findSoundRange(audio, rate) : juce::Range<double>(0.0, 0.0);
    const bool silent = range.getLength() <= 1.0e-9;
    if (! silent)
        SongSketch::trimClipToSound(*clip, range);

    undo::sealOpenTransaction(edit);
    session.flushPendingDocumentChanges();
    refreshAfterCommand();

    if (silent) {
        showNotice(original.getFileName() + " is silent.");
        return;
    }

    openSongSketchWindow(clip);
}

void MainComponent::openSketchForDroppedClip(te::EditItemID clipId)
{
    auto& edit = session.getEdit();
    auto* clip = dynamic_cast<te::WaveAudioClip*>(te::findClipForID(edit, clipId));
    if (clip == nullptr)
        return;

    juce::AudioBuffer<float> audio;
    double rate = 0.0;
    juce::String extractError;
    const bool read = AudioToMidiWorkflow::extractClipAudio(edit, *clip, audio, rate, extractError);
    const auto range = read ? SongSketch::findSoundRange(audio, rate) : juce::Range<double>(0.0, 0.0);
    if (range.getLength() > 1.0e-9) {
        undo::beginTransaction(edit, "Trim Silence");
        bool trimmed = false;
        {
            undo::BatchScope batch;
            trimmed = SongSketch::trimClipToSound(*clip, range);
        }
        if (trimmed) {
            undo::sealOpenTransaction(edit);
            session.flushPendingDocumentChanges();
            refreshAfterCommand();
        } else {
            undo::beginTransaction(edit, {});
        }
    }

    openSongSketchWindow(clip);
}

void MainComponent::filesDropped(const juce::StringArray& files, int x, int y)
{
    fileDropActive = false;
    repaint();
    importFiles(files, juce::Point<int>(x, y));
}

void MainComponent::importFilesInteractive()
{
    if (headlessDialogMode) {
        noteDialogRequest("kantus.file.import");
        return;
    }

    projectFileChooser = std::make_unique<juce::FileChooser>(
        "Import audio or MIDI",
        juce::File::getSpecialLocation(juce::File::userMusicDirectory),
        "*.wav;*.aiff;*.aif;*.flac;*.mp3;*.m4a;*.aac;*.ogg;*.oga;*.caf;*.w64;*.mid;*.midi");

    juce::Component::SafePointer<MainComponent> safeThis(this);
    projectFileChooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles
            | juce::FileBrowserComponent::canSelectMultipleItems,
        [safeThis](const juce::FileChooser& chooser) {
            juce::StringArray files;
            for (const auto& file : chooser.getResults())
                files.add(file.getFullPathName());

            if (safeThis != nullptr && ! files.isEmpty())
                safeThis->importFiles(files, std::nullopt);
        });
}

QuickSamplerPlugin* MainComponent::findSamplerAt(juce::Point<int> pos)
{
    const auto samplerOf = [](te::Track* track) {
        return track != nullptr ? track->pluginList.findFirstPluginOfType<QuickSamplerPlugin>() : nullptr;
    };

    for (auto* under = getComponentAt(pos); under != nullptr; under = under->getParentComponent())
        if (auto* strip = dynamic_cast<ChannelStripComponent*>(under))
            return samplerOf(strip->getTrack());

    if (arrangeView == nullptr || ! arrangeBounds.contains(pos))
        return nullptr;

    const auto local = arrangeView->getLocalPoint(this, pos);
    auto* sampler = samplerOf(arrangeView->getTrackAt(local));
    const bool onHeader = local.x < arrangeView->getTimelineCanvasBounds().getX();
    return sampler != nullptr && (onHeader || ! sampler->hasSample()) ? sampler : nullptr;
}

void MainComponent::loadDroppedSample(QuickSamplerPlugin& sampler, const juce::File& original)
{
    juce::String problem;
    const auto sound = SongSketch::convertForImport(session, original, &problem);

    undo::beginTransaction(session.getEdit(), "Load Sample");
    if (! sound.existsAsFile() || ! sampler.loadSampleFile(sound)) {
        showNotice(problem.isNotEmpty() ? problem : "Could not load " + original.getFileName() + ".");
        return;
    }

    undo::sealOpenTransaction(session.getEdit());
    refreshAfterCommand();
    if (! headlessDialogMode)
        openPluginEditor(sampler);
}

void MainComponent::importFiles(const juce::StringArray& given, std::optional<juce::Point<int>> droppedAt)
{
    auto files = given;

    // A sound dropped on a Quick Sampler is for the sampler to play.
    if (files.size() == 1 && droppedAt.has_value()
        && ArrangeTimelineComponent::isSupportedAudioDropExtension(juce::File(files[0]).getFileExtension())
        && juce::File(files[0]).existsAsFile())
        if (auto* sampler = findSamplerAt(*droppedAt)) {
            loadDroppedSample(*sampler, juce::File(files[0]));
            return;
        }

    // One short recording in an empty song is an idea to build on, so Kantus offers to make the song
    // from it. Anything longer is a finished recording and only lands on a track.
    constexpr double kLongestIdeaSeconds = 120.0;
    if (files.size() == 1 && arrangeView != nullptr) {
        const juce::File original(files[0]);
        if (original.existsAsFile()
            && ArrangeTimelineComponent::isSupportedAudioDropExtension(original.getFileExtension())
            && SongSketch::isBlankForSketch(session.getEdit())) {
            juce::String convertError;
            const auto importFile = SongSketch::convertForImport(session, original, &convertError);
            if (importFile == juce::File {} || ! importFile.existsAsFile()) {
                showNotice(convertError.isNotEmpty() ? convertError : "Could not import " + original.getFileName() + ".");
                return;
            }

            if (te::AudioFile(session.getEngine(), importFile).getLength() <= kLongestIdeaSeconds) {
                openFirstRecording(original, importFile, droppedAt);
                return;
            }
            files.set(0, importFile.getFullPathName());
        }
    }

    // Files Kantus cannot import at all, by type or because they are gone, are named in a notice.
    juce::StringArray refused;
    int importable = 0;
    for (const auto& path : files) {
        const juce::File file(path);
        if (ArrangeTimelineComponent::isSupportedDropExtension(file.getFileExtension()) && file.existsAsFile())
            ++importable;
        else
            refused.add(file.getFileName());
    }

    if (arrangeView == nullptr)
        return;

    if (importable == 0) {
        if (refused.size() > 0)
            showNotice("Could not import " + refused.joinIntoString(", ") + ". Kantus imports audio and MIDI files.");
        return;
    }

    juce::StringArray failedFiles;
    int accepted = 0;

    if (! droppedAt.has_value()) {
        // From the menu: an empty selected track takes the first file, so no region is ever covered.
        const double playheadBeat = te::toBeats(session.getEdit().getTransport().getPosition(),
                                                session.getEdit().tempoSequence).inBeats();
        auto* selected = getSelectedTrack();
        auto* target = selected != nullptr && selected->getClips().isEmpty()
                               && ! komites::KomitesController::isPlayerTrack(*selected)
                               && ! ProjectController::isAuxBusTrack(*selected)
                           ? selected
                           : nullptr;
        accepted = arrangeView->importFiles(files, target, playheadBeat, failedFiles);
    } else if (arrangeBounds.contains(*droppedAt)) {
        accepted = arrangeView->handleFileDrop(files, arrangeView->getLocalPoint(this, *droppedAt), failedFiles);
    } else {
        // Dropped on the mixer, inspector, library or transport: use the playhead
        // position on the first visible lane so the musical position still lands
        // where the user was working.
        const auto canvas = arrangeView->getTimelineCanvasBounds();
        const double playheadBeat = te::toBeats(session.getEdit().getTransport().getPosition(),
                                                session.getEdit().tempoSequence).inBeats();
        const int xInCanvas = juce::roundToInt(arrangeView->getBeatXInCanvas(playheadBeat));
        const juce::Point<int> dropPoint { juce::jlimit(canvas.getX(), canvas.getRight(), xInCanvas),
                                           canvas.getY() + juce::roundToInt(norma::core::space::s16) };
        accepted = arrangeView->handleFileDrop(files, dropPoint, failedFiles);
    }

    if (accepted > 0)
        refreshAfterCommand();

    juce::StringArray sentences;
    if (refused.size() > 0)
        sentences.add("Could not import " + refused.joinIntoString(", ") + ". Kantus imports audio and MIDI files.");
    if (!failedFiles.isEmpty()) {
        juce::StringArray failedNames;
        for (const auto& path : failedFiles)
            failedNames.add(juce::File(path).getFileName());
        sentences.add("Could not import " + joinNamesWithAnd(failedNames) + ".");
    } else if (accepted < importable) {
        const int failed = importable - accepted;
        sentences.add("Could not import " + juce::String(failed) + (failed == 1 ? " file." : " files."));
    }

    if (sentences.isEmpty() && files.size() == 1 && accepted == 1) {
        const juce::File dropped(files[0]);
        const auto ids = arrangeView->getLastDroppedClipIds();
        auto* clip = ids.size() == 1
                         ? dynamic_cast<te::WaveAudioClip*>(te::findClipForID(session.getEdit(), ids.front()))
                         : nullptr;
        if (clip != nullptr
            && ArrangeTimelineComponent::isSupportedAudioDropExtension(dropped.getFileExtension())
            && clip->getPosition().getLength().inSeconds() <= 600.0) {
            const auto clipId = clip->itemID;
            juce::Component::SafePointer<MainComponent> safeThis(this);
            showNotice("Build a song sketch from \"" + dropped.getFileNameWithoutExtension() + "\"?",
                       "Make a song from it",
                       [safeThis, clipId] {
                           if (safeThis != nullptr)
                               safeThis->openSketchForDroppedClip(clipId);
                       });
            return;
        }
    }

    sentences.addArray(arrangeView->getLastImportMessages());
    if (!sentences.isEmpty())
        showNotice(sentences.joinIntoString(" "));
}

juce::Rectangle<int> MainComponent::controlBarReadoutBounds() const
{
    auto bounds = lcdFieldBounds("position");
    const auto timeBounds = lcdFieldBounds("time");

    if (bounds.isEmpty())
        bounds = timeBounds;
    else if (! timeBounds.isEmpty())
        bounds = bounds.getUnion(timeBounds);

    if (bounds.isEmpty())
        bounds = lcdBounds;

    if (bounds.isEmpty())
        return {};

    return bounds.expanded(px(norma::core::border::width)).getIntersection(controlBarBounds);
}

void MainComponent::updateControlBarTimerState()
{
    // Play/record changes are rare and can touch any part of the bar; the moving readout
    // repaints only its own LCD fields and the meter repaints itself (U4-20).
    const bool playing = session.isPlaying();
    const bool recording = session.isRecording();

    if (! hasControlBarTimerState || playing != lastControlBarPlaying
        || recording != lastControlBarRecording) {
        // "Press R to record" has been done.
        if (recording && ! lastControlBarRecording && noticeBanner != nullptr && noticeBanner->isVisible()
            && ! noticeBanner->isSticky() && noticeBanner->getMessage().endsWith("Press R to record."))
            noticeBanner->dismiss();

        hasControlBarTimerState = true;
        lastControlBarPlaying = playing;
        lastControlBarRecording = recording;
        ++controlBarTimerCounters.wholeBarRepaints;
        repaint(controlBarBounds);
    }

    int num = 4;
    int den = 4;
    session.getTimeSignature(num, den);
    const double bpm = session.getBpm();
    const bool tempoOrSigChanged = ! hasControlBarLcdState
                                   || std::abs(bpm - lastControlBarBpm) >= 0.005
                                   || num != lastControlBarTimeSigNum
                                   || den != lastControlBarTimeSigDen;

    const double posSeconds = session.getPositionSeconds();
    const bool posChanged = ! hasControlBarReadout
                            || std::abs(posSeconds - lastControlBarPositionSeconds) > 1.0e-9
                            || tempoOrSigChanged;
    if (posChanged) {
        const auto readout = session.getBarsBeatsTicksString() + "|"
                             + ControlBarModel::formatTime(posSeconds);
        const bool readoutChanged = ! hasControlBarReadout || readout != lastControlBarReadout;
        hasControlBarReadout = true;
        lastControlBarPositionSeconds = posSeconds;
        if (readoutChanged) {
            lastControlBarReadout = readout;

            const auto bounds = controlBarReadoutBounds();

            if (! bounds.isEmpty()) {
                ++controlBarTimerCounters.readoutRepaints;
                controlBarTimerCounters.lastReadoutRepaint = bounds;
                repaint(bounds);
            }
        }
    }

    // The LCD's other fields read the tempo and signature at the playhead and the last MIDI
    // input: a tempo map, a signature change or a played note repaints the LCD.
    const auto midiActivity = session.getLastMidiActivity();

    if (tempoOrSigChanged || midiActivity != lastControlBarMidiActivity) {
        const bool first = ! hasControlBarLcdState;
        hasControlBarLcdState = true;
        lastControlBarBpm = bpm;
        lastControlBarTimeSigNum = num;
        lastControlBarTimeSigDen = den;
        lastControlBarMidiActivity = midiActivity;

        if (!first && !lcdBounds.isEmpty()) {
            ++controlBarTimerCounters.lcdRepaints;
            repaint(lcdBounds);
        }
    }
}

void MainComponent::paintControlBar(juce::Graphics& g, juce::Rectangle<int> area)
{
    const auto& t = laf.theme();
    g.setColour(NormaLookAndFeel::colour(t.surface_chrome));
    g.fillRect(area);

    // Subtle hairline separating the control bar from the workspace below.
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(area.getX(), area.getBottom() - px(norma::core::border::width),
               area.getWidth(), px(norma::core::border::width));

    paintLcdReadout(g, lcdBounds);

    const float freezeProgress = getFreezeProgressForDisplay();

    if (freezeProgress >= 0.0f) {
        const int barHeight = px(norma::core::border::width * 3.0f);
        auto bar = area.removeFromBottom(barHeight).toFloat();

        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRect(bar);
        g.setColour(NormaLookAndFeel::colour(t.accent_fill));
        g.fillRect(bar.withWidth(bar.getWidth() * juce::jlimit(0.0f, 1.0f, freezeProgress)));
    }
}

float MainComponent::getFreezeProgressForDisplay() const noexcept
{
    if (freezeController == nullptr || ! freezeController->isRunning())
        return -1.0f;

    return freezeController->getProgress();
}

juce::Rectangle<int> MainComponent::lcdMenuHitBounds() const
{
    const auto field = lcdFieldBounds("menu");
    if (field.isEmpty())
        return {};

    // A 24 px target centred on the chevron. Where it would reach the field to its left, the
    // edge stops at the midpoint of the gap between them, and the zone runs further right.
    const int target = px(norma::core::space::s24);
    int leftEdge = field.getCentreX() - target / 2;
    int neighbourRight = lcdBounds.getX();
    for (const auto& other : lcdFields) {
        if (other.id != "menu" && other.bounds.getRight() <= field.getX())
            neighbourRight = juce::jmax(neighbourRight, other.bounds.getRight());
    }
    leftEdge = juce::jmax(leftEdge, (neighbourRight + field.getX()) / 2);
    return { leftEdge, lcdBounds.getY(), target, lcdBounds.getHeight() };
}

void MainComponent::setBottomDockHeightForTest(int height)
{
    storeBottomDockHeight(height);
}

void MainComponent::storeBottomDockHeight(int height)
{
    // Only the minimum is enforced here. resized() fits the dock to the room it has, and the
    // callers that move the splitter cap the height at dockMaxHeight.
    writeBottomDockHeight(session.getEdit(), juce::jmax(px(kMinDockHeight), height));
    resized();
    repaint();
}

void MainComponent::moveDockSplitter(int dividerDeltaY)
{
    if (bottomPaneBounds.isEmpty())
        return;
    storeBottomDockHeight(juce::jmin(dockMaxHeight, bottomPaneBounds.getHeight() - dividerDeltaY));
}

juce::PopupMenu MainComponent::buildControlBarOverflowMenu() const
{
    juce::PopupMenu menu;
    for (int i = 0; i < hiddenControlBarItems.size(); ++i) {
        const auto& id = hiddenControlBarItems[i];
        const auto* spec = ControlBarModel::findSpec(id);
        // Master Volume and the Output Meter have no button to press, so their rows show without an action.
        const bool hasAction = id != "masterVolume" && id != "outputMeter";
        menu.addItem(i + 1, spec != nullptr ? spec->label : id, hasAction);
    }
    return menu;
}

void MainComponent::showControlBarOverflowMenu()
{
    const auto items = hiddenControlBarItems;
    juce::Component::SafePointer<MainComponent> safeThis(this);
    buildControlBarOverflowMenu().showMenuAsync(
        juce::PopupMenu::Options().withTargetComponent(&moreControlsBtn),
        [safeThis, items](int result) {
            if (safeThis == nullptr || result < 1 || result > items.size())
                return;
            safeThis->runControlBarItem(items[result - 1]);
        });
}

void MainComponent::runControlBarItem(const juce::String& id)
{
    // Pressing the control's own button runs the command it runs on the bar.
    if (auto* button = controlBarButtonFor(id))
        button->triggerClick();
}

juce::Button* MainComponent::controlBarButtonFor(const juce::String& id)
{
    if (id == "library") return &libraryBtn;
    if (id == "inspector") return &inspectorBtn;
    if (id == "editor") return &editorBtn;
    if (id == "mixer") return &mixerBtn;
    if (id == "rewind") return &rewindBtn;
    if (id == "forward") return &forwardBtn;
    if (id == "stop") return &stopBtn;
    if (id == "play") return &playBtn;
    if (id == "record") return &recordBtn;
    if (id == "cycle") return &cycleBtn;
    if (id == "replace") return &replaceBtn;
    if (id == "punch") return &punchBtn;
    if (id == "lowLatency") return &lowLatencyBtn;
    if (id == "countIn") return &countInBtn;
    if (id == "metronome") return &clickBtn;
    if (id == "tuner") return &tunerBtn;
    if (id == "listEditors") return &listEditorsBtn;
    if (id == "komitesLive") return &komitesPillBtn;
    if (id == "snapshots") return &snapshotBtn;
    return nullptr;
}

juce::Rectangle<int> MainComponent::lcdFieldBounds(const juce::String& id) const
{
    for (const auto& field : lcdFields) {
        if (field.id == id)
            return field.bounds;
    }
    return {};
}

void MainComponent::paintLcdReadout(juce::Graphics& g, juce::Rectangle<int> area)
{
    if (area.isEmpty())
        return;

    using norma::core::TextRole;
    namespace nc = norma::core;
    const auto& t = laf.theme();
    const auto& d = laf.daw();
    const auto rf = area.toFloat();

    // Logic's LCD: a flat, near-black recessed well with light, regular-weight numerals.
    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRoundedRectangle(rf, nc::radius::md);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.drawRoundedRectangle(rf.reduced(nc::border::width * 0.5f), nc::radius::md, nc::border::width);

    const auto bigFont = laf.makeFont(TextRole { nc::text::title.fontSize, nc::text::title.lineHeight,
                                                 nc::font::weight::regular });
    const auto valueFont = laf.makeFont(TextRole { nc::text::heading.fontSize, nc::text::heading.lineHeight,
                                                   nc::font::weight::regular });
    const auto labelFont = laf.makeFont(nc::text::label);
    const int labelH = px(nc::text::meta.lineHeight);

    auto rows = [&](juce::Rectangle<int> field) {
        auto inner = field.reduced(0, px(nc::space::s2));
        auto label = inner.removeFromBottom(labelH);
        return std::make_pair(inner, label);
    };

    auto drawSimple = [&](const juce::String& id, const juce::String& value, const juce::String& label,
                          bool editing) {
        const auto field = lcdFieldBounds(id);
        if (field.isEmpty())
            return;
        auto [valueRow, labelRow] = rows(field);
        if (!editing) {
            g.setColour(NormaLookAndFeel::colour(t.text_primary));
            g.setFont(valueFont);
            g.drawFittedText(value, valueRow, juce::Justification::centredBottom, 1, 1.0f);
        }
        // A caption that does not fit is dropped; the tooltip still names the field.
        const auto shown = fittedLcdCaption(label, labelFont, labelRow.getWidth());
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.setFont(labelFont);
        g.drawText(shown, labelRow, juce::Justification::centred, false);
    };

    // Dividers between fields (the menu field is set apart by its own chevron).
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    for (const auto& field : lcdFields) {
        if (field.id == "menu" || field.bounds.getRight() >= lcdFieldBounds("menu").getX() - px(nc::space::s4))
            continue;
        g.fillRect(field.bounds.getRight(), field.bounds.getY() + px(nc::space::s6),
                   px(nc::border::width), field.bounds.getHeight() - px(nc::space::s12));
    }

    // Position: three-digit bar with dim leading zeros, as on Logic's LCD.
    if (const auto field = lcdFieldBounds("position"); !field.isEmpty()) {
        const auto parts = ControlBarModel::splitBeats(session.getBarsBeatsTicksString());
        const bool full = controlBarConfig.lcdMode == ControlBarModel::LcdMode::beats;
        struct Piece {
            juce::String text;
            std::uint32_t colour;
        };
        std::vector<Piece> pieces {
            { parts.barPadding, t.text_disabled },
            { parts.bar, t.text_primary },
            { ".", t.text_tertiary },
            { parts.beat, t.text_primary },
        };
        if (full) {
            pieces.push_back({ ".", t.text_tertiary });
            pieces.push_back({ parts.division, t.text_primary });
            pieces.push_back({ ".", t.text_tertiary });
            pieces.push_back({ parts.tick, t.text_primary });
        }

        auto [valueRow, labelRow] = rows(field);
        const float dotGap = static_cast<float>(px(nc::space::s4));
        float total = 0.0f;
        for (const auto& piece : pieces)
            total += juce::GlyphArrangement::getStringWidth(bigFont, piece.text) + (piece.text == "." ? dotGap : 0.0f);
        float x = static_cast<float>(field.getCentreX()) - total * 0.5f;
        for (const auto& piece : pieces) {
            const float w = juce::GlyphArrangement::getStringWidth(bigFont, piece.text);
            const auto box = juce::Rectangle<float>(x, static_cast<float>(valueRow.getY()),
                                                    w, static_cast<float>(valueRow.getHeight()));
            g.setFont(bigFont);
            g.setColour(NormaLookAndFeel::colour(piece.colour));
            g.drawText(piece.text, box, juce::Justification::centredBottom, false);
            x += w + (piece.text == "." ? dotGap : 0.0f);
        }
        g.setFont(labelFont);
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.drawText(fittedLcdCaption(simpleLcdCaption("position"), labelFont, labelRow.getWidth()),
                   labelRow, juce::Justification::centred, false);
    }

    // Time
    drawSimple("time", ControlBarModel::formatTime(session.getPositionSeconds()), simpleLcdCaption("time"), false);

    // Tempo: whole tempos read without decimals, as in Logic.
    {
        const double bpm = session.getBpm();
        const bool whole = std::abs(bpm - std::round(bpm)) < 0.005;
        const bool editing = lcdEditor != nullptr && lcdEditTarget == LcdEditTarget::tempo;
        drawSimple("tempo", whole ? juce::String(juce::roundToInt(bpm)) : juce::String(bpm, 2),
                   simpleLcdCaption("tempo"), editing);
    }

    // Time signature
    {
        int num = 4;
        int den = 4;
        session.getTimeSignature(num, den);
        const bool editing = lcdEditor != nullptr && lcdEditTarget == LcdEditTarget::signature;
        drawSimple("signature", juce::String(num) + "/" + juce::String(den),
                   simpleLcdCaption("signature"), editing);
    }

    // MIDI activity (Custom mode)
    if (const auto field = lcdFieldBounds("midi"); !field.isEmpty()) {
        const juce::String midi = session.getLastMidiActivity();
        auto [valueRow, labelRow] = rows(field);
        g.setColour(NormaLookAndFeel::colour(midi.isNotEmpty() ? d.track_midi : t.text_disabled));
        g.setFont(laf.makeFont(nc::text::label));
        g.drawFittedText(midi.isNotEmpty() ? midi : "--", valueRow, juce::Justification::centredBottom, 1, 1.0f);
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.setFont(labelFont);
        g.drawFittedText("MIDI in", labelRow, juce::Justification::centred, 1, 1.0f);
    }

    // Display menu chevron
    if (const auto field = lcdFieldBounds("menu"); !field.isEmpty()) {
        const float icon = nc::size::iconSm;
        const auto box = field.toFloat().withSizeKeepingCentre(icon, icon);
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.strokePath(makeKantusIconPath(KantusIcon::chevronDown, box),
                     juce::PathStrokeType(nc::border::width * 1.5f, juce::PathStrokeType::curved,
                                          juce::PathStrokeType::rounded));
    }
}

void MainComponent::applyControlBarSegments()
{
    // Logic groups its buttons in capsules; neighbours in one capsule share edges.
    std::vector<std::pair<juce::String, juce::Component*>> items {
        { "library", &libraryBtn }, { "inspector", &inspectorBtn }, { "editor", &editorBtn }, { "mixer", &mixerBtn },
        { "rewind", &rewindBtn }, { "forward", &forwardBtn }, { "stop", &stopBtn }, { "play", &playBtn },
        { "record", &recordBtn }, { "cycle", &cycleBtn }, { "replace", &replaceBtn }, { "punch", &punchBtn },
        { "lowLatency", &lowLatencyBtn }, { "countIn", &countInBtn },
        { "metronome", &clickBtn }, { "tuner", &tunerBtn },
        { "masterVolume", &masterVolumeSlider },
        { "outputMeter", outputMeter.get() }, { "listEditors", &listEditorsBtn },
        { "komitesLive", &komitesPillBtn }, 
        { "snapshots", &snapshotBtn }
    };

    auto componentFor = [&items](const juce::String& id) -> juce::Component* {
        for (auto& [itemId, comp] : items) {
            if (itemId == id)
                return comp;
        }
        return nullptr;
    };

    // Capsule index per visible item, in catalog order.
    std::vector<std::pair<juce::String, int>> visibleOrder;
    int capsule = -1;
    auto lastGroup = ControlBarModel::Group::viewLeft;
    bool first = true;
    for (const auto& spec : ControlBarModel::catalog()) {
        auto* comp = componentFor(spec.id);
        if (comp == nullptr || !comp->isVisible())
            continue;
        if (first || spec.group != lastGroup || spec.capsuleBreakBefore)
            ++capsule;
        first = false;
        lastGroup = spec.group;
        visibleOrder.push_back({ spec.id, capsule });
    }

    for (std::size_t i = 0; i < visibleOrder.size(); ++i) {
        const bool joinLeft = i > 0 && visibleOrder[i - 1].second == visibleOrder[i].second;
        const bool joinRight = i + 1 < visibleOrder.size() && visibleOrder[i + 1].second == visibleOrder[i].second;
        auto* comp = componentFor(visibleOrder[i].first);
        if (auto* icon = dynamic_cast<VectorIconButton*>(comp)) {
            using Seg = VectorIconButton::SegmentPos;
            icon->setSegmentPosition(joinLeft && joinRight ? Seg::middle
                                     : joinLeft             ? Seg::right
                                     : joinRight            ? Seg::left
                                                            : Seg::standalone);
        } else if (auto* text = dynamic_cast<juce::TextButton*>(comp)) {
            text->setConnectedEdges((joinLeft ? juce::Button::ConnectedOnLeft : 0)
                                    | (joinRight ? juce::Button::ConnectedOnRight : 0));
        }
    }
}

void MainComponent::showLcdMenu()
{
    juce::PopupMenu menu;
    const auto modes = ControlBarModel::allLcdModes();
    for (std::size_t i = 0; i < modes.size(); ++i)
        menu.addItem(static_cast<int>(i) + 1, ControlBarModel::lcdModeName(modes[i]), true,
                     controlBarConfig.lcdMode == modes[i]);
    menu.addSeparator();
    menu.addItem(100, "Choose Top Bar Buttons...");

    juce::Component::SafePointer<MainComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(localAreaToGlobal(lcdFieldBounds("menu"))),
                       [safeThis, modes](int result) {
                           if (safeThis == nullptr || result == 0)
                               return;
                           if (result == 100) {
                               safeThis->showCustomizeControlBar();
                               return;
                           }
                           auto config = safeThis->controlBarConfig;
                           config.lcdMode = modes[static_cast<std::size_t>(result - 1)];
                           safeThis->setControlBarConfig(config);
                       });
}

void MainComponent::showControlBarContextMenu()
{
    juce::PopupMenu menu;
    menu.addItem(1, "Choose Top Bar Buttons...");
    juce::Component::SafePointer<MainComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options(), [safeThis](int result) {
        if (safeThis != nullptr && result == 1)
            safeThis->showCustomizeControlBar();
    });
}

namespace {

/** Customize Control Bar and Display: Logic's four columns, applied live. */
class CustomizeControlBarComponent final : public juce::Component {
public:
    CustomizeControlBarComponent(NormaLookAndFeel& lookAndFeel,
                                 ControlBarModel::Config initial,
                                 std::function<void(const ControlBarModel::Config&)> onChangeCallback)
        : laf(lookAndFeel), original(std::move(initial)), current(original), onChange(std::move(onChangeCallback))
    {
        for (const auto& spec : ControlBarModel::catalog()) {
            auto toggle = std::make_unique<juce::ToggleButton>(spec.label);
            toggle->setComponentID(spec.id);
            toggle->onClick = [this, raw = toggle.get()] {
                current.setEnabled(raw->getComponentID(), raw->getToggleState());
                push();
            };
            addAndMakeVisible(*toggle);
            toggles.push_back({ spec.group, std::move(toggle) });
        }

        const auto modes = ControlBarModel::allLcdModes();
        for (std::size_t i = 0; i < modes.size(); ++i)
            lcdMode.addItem(ControlBarModel::lcdModeName(modes[i]), static_cast<int>(i) + 1);
        lcdMode.onChange = [this, modes] {
            const int index = lcdMode.getSelectedId() - 1;
            if (index >= 0 && index < static_cast<int>(modes.size())) {
                current.lcdMode = modes[static_cast<std::size_t>(index)];
                push();
            }
        };
        addAndMakeVisible(lcdMode);

        applyDefaults.onClick = [this] {
            current = ControlBarModel::Config::defaults();
            refresh();
            push();
        };
        revert.onClick = [this] {
            current = original;
            refresh();
            push();
        };
        saveDefault.onClick = [this] {
            ControlBarModel::StateStore::writeUserDefault(current);
        };
        addAndMakeVisible(applyDefaults);
        addAndMakeVisible(revert);
        addAndMakeVisible(saveDefault);
        laf.makeMain(saveDefault);
        saveDefault.setTooltip("New songs start with these buttons too");
        applyDefaults.setTooltip("The buttons Kantus came with");

        refresh();
        setSize(px(norma::core::space::s48 * 13.0f), px(norma::core::space::s48 * 6.5f));
    }

    void paint(juce::Graphics& g) override
    {
        const auto& t = laf.theme();
        g.fillAll(NormaLookAndFeel::colour(t.surface_chrome));
        g.setFont(laf.makeFont(norma::core::text::strong));
        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        for (std::size_t i = 0; i < headers.size(); ++i)
            g.drawText(headers[i], headerBounds[i], juce::Justification::centredLeft, true);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(px(norma::core::space::s16));
        auto footer = area.removeFromBottom(px(norma::core::size::controlMd));
        laf.placeButtons(footer, { &saveDefault, &revert, &applyDefaults });
        area.removeFromBottom(px(norma::core::space::s12));

        const int columnW = area.getWidth() / 4;
        const int rowH = px(norma::core::size::controlSm);
        const ControlBarModel::Group order[] { ControlBarModel::Group::viewLeft, ControlBarModel::Group::transport,
                                               ControlBarModel::Group::modes };
        juce::Rectangle<int> columns[4];
        for (int c = 0; c < 4; ++c) {
            columns[c] = area.withX(area.getX() + columnW * c).withWidth(columnW - px(norma::core::space::s8));
            headerBounds[static_cast<std::size_t>(c)] = columns[c].removeFromTop(rowH);
            columns[c].removeFromTop(px(norma::core::space::s4));
        }

        // Column 1 View (left and right view buttons), 2 Transport, 3 Display, 4 Modes and Functions.
        for (auto& [group, toggle] : toggles) {
            int c = group == order[1] ? 1 : (group == order[2] ? 3 : 0);
            toggle->setBounds(columns[c].removeFromTop(rowH));
        }
        lcdMode.setBounds(columns[2].removeFromTop(px(norma::core::size::controlMd)));
    }

private:
    static int px(float value) { return static_cast<int>(std::lround(value)); }

    void refresh()
    {
        for (auto& entry : toggles)
            entry.second->setToggleState(current.isEnabled(entry.second->getComponentID()), juce::dontSendNotification);
        const auto modes = ControlBarModel::allLcdModes();
        for (std::size_t i = 0; i < modes.size(); ++i) {
            if (modes[i] == current.lcdMode)
                lcdMode.setSelectedId(static_cast<int>(i) + 1, juce::dontSendNotification);
        }
    }

    void push()
    {
        if (onChange)
            onChange(current);
    }

    NormaLookAndFeel& laf;
    ControlBarModel::Config original;
    ControlBarModel::Config current;
    std::function<void(const ControlBarModel::Config&)> onChange;
    std::vector<std::pair<ControlBarModel::Group, std::unique_ptr<juce::ToggleButton>>> toggles;
    juce::ComboBox lcdMode;
    juce::TextButton applyDefaults { "Back to normal" };
    juce::TextButton saveDefault { "Always like this" };
    juce::TextButton revert { "Undo changes" };
    const std::array<juce::String, 4> headers { "View", "Transport", "Display", "Modes" };
    std::array<juce::Rectangle<int>, 4> headerBounds {};
};

} // namespace

void MainComponent::showCustomizeControlBar()
{
    if (headlessDialogMode) {
        noteDialogRequest("customizeControlBar");
        return;
    }
    if (customizeWindow != nullptr) {
        customizeWindow->toFront(true);
        return;
    }

    juce::Component::SafePointer<MainComponent> safeThis(this);
    auto* content = new CustomizeControlBarComponent(laf, controlBarConfig, [safeThis](const ControlBarModel::Config& c) {
        if (safeThis != nullptr)
            safeThis->setControlBarConfig(c);
    });
    content->setLookAndFeel(&laf);

    customizeWindow = openToolWindow("Choose top bar buttons", content, [this] { customizeWindow.reset(); });
}

void MainComponent::paintLibraryPane(juce::Graphics& g, juce::Rectangle<int> area)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();
    g.setColour(NormaLookAndFeel::colour(d.pane_library));
    g.fillRect(area);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(area.getRight() - px(norma::core::border::width), area.getY(),
               px(norma::core::border::width), area.getHeight());

    auto* selTrack = getTrackAt(selectedTrackIndex);
    auto* activeStarter = selTrack != nullptr
                              ? selTrack->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>()
                              : nullptr;
    const bool loadingBank = activeStarter != nullptr && activeStarter->isSfzLoadInProgress();
    const juce::String pendingBankName = loadingBank ? activeStarter->getPendingBankDisplayName() : juce::String();
    const juce::File loadedBankFile = (activeStarter != nullptr && activeStarter->isSfzLoaded())
                                          ? activeStarter->getLoadedSfzFile()
                                          : juce::File();
    const int loadedSf2Preset = (activeStarter != nullptr && activeStarter->isSf2Loaded())
                                    ? activeStarter->getLoadedSf2Preset()
                                    : -1;
    const int loadedStarterPreset = (activeStarter != nullptr && !activeStarter->isSfzLoaded())
                                        ? activeStarter->getPreset()
                                        : -1;

    auto inner = area.reduced(px(norma::core::space::s12), px(norma::core::space::s8));

    // Header row: title plus visible patch count (or live async load indicator).
    auto header = inner.removeFromTop(px(norma::core::space::s24));
    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::heading));
    g.drawText(librarySf2BrowserActive ? "SoundFont Sounds" : "Library",
               header.removeFromLeft(header.getWidth() * 3 / 5),
               juce::Justification::centredLeft);
    if (loadingBank) {
        g.setColour(NormaLookAndFeel::colour(t.accent_text));
        g.setFont(laf.makeFont(norma::core::text::label));
        const int pct = static_cast<int>(std::lround(std::clamp(activeStarter->getSfzLoadProgress(), 0.0f, 1.0f) * 100.0f));
        g.drawText("Loading " + juce::String(pct) + " %", header, juce::Justification::centredRight);
    } else {
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::label));
        const int visibleCount = librarySf2BrowserActive
                                     ? static_cast<int>(librarySf2VisibleIndices.size())
                                     : static_cast<int>(visibleLibraryPatches.size());
        const int totalCount = librarySf2BrowserActive
                                   ? static_cast<int>(librarySf2AllPresets.size())
                                   : static_cast<int>(libraryRows.size());
        const juce::String unit = " sounds";
        const juce::String countText = (visibleCount == totalCount)
                                           ? juce::String(totalCount) + unit
                                           : juce::String(visibleCount) + " of " + juce::String(totalCount);
        g.drawText(countText, header, juce::Justification::centredRight);
    }

    inner.removeFromTop(px(norma::core::space::s6));

    // Search well. The real TextEditor sits on top with a transparent background.
    const bool searchLaidOut = ! librarySearchBounds.isEmpty();
    auto searchBox = (searchLaidOut ? librarySearchBounds
                                    : inner.removeFromTop(px(norma::core::space::s32))).toFloat();
    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRoundedRectangle(searchBox, norma::core::radius::sm);
    g.setColour(NormaLookAndFeel::colour(librarySearch.hasKeyboardFocus(true) ? t.line_ring : t.line_edge));
    g.drawRoundedRectangle(searchBox.reduced(px(norma::core::border::width) * 0.5f),
                           norma::core::radius::sm,
                           librarySearch.hasKeyboardFocus(true) ? norma::core::focus::width
                                                                : norma::core::border::width);

    const auto searchIcon = juce::Rectangle<float>(searchBox.getX() + norma::core::space::s8,
                                                   searchBox.getCentreY() - norma::core::size::iconSm * 0.5f,
                                                   norma::core::size::iconSm,
                                                   norma::core::size::iconSm);
    g.setColour(NormaLookAndFeel::colour(librarySearch.hasKeyboardFocus(true) ? t.text_primary : t.text_tertiary));
    g.strokePath(makeKantusIconPath(KantusIcon::search, searchIcon),
                 juce::PathStrokeType(norma::core::border::width,
                                      juce::PathStrokeType::curved,
                                      juce::PathStrokeType::rounded));

    // Advance past the search bar, single compact View|Category row, and Link toggle.
    if (searchLaidOut)
        inner.removeFromTop(px(norma::core::space::s32));
    inner.removeFromTop(px(norma::core::space::s6));
    inner.removeFromTop(px(norma::core::size::controlMd));
    inner.removeFromTop(px(norma::core::space::s6));
    inner.removeFromTop(px(norma::core::size::controlSm));
    inner.removeFromTop(px(norma::core::space::s6));

    auto drawScrollbar = [&](int totalCount, int slots) {
        if (totalCount <= slots || slots <= 0 || libraryListBounds.isEmpty())
            return;
        auto track = libraryListBounds.withLeft(libraryListBounds.getRight() - px(norma::core::space::s4));
        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRoundedRectangle(track.toFloat(), norma::core::radius::xs);
        const float ratio = static_cast<float>(slots) / static_cast<float>(totalCount);
        const float thumbH = std::max(static_cast<float>(px(norma::core::space::s20)),
                                      track.getHeight() * ratio);
        const float scrollFrac = static_cast<float>(libraryScrollOffset)
                                 / static_cast<float>(std::max(1, totalCount - slots));
        const float thumbY = track.getY() + scrollFrac * (track.getHeight() - thumbH);
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.fillRoundedRectangle(juce::Rectangle<float>(static_cast<float>(track.getX()),
                                                      thumbY,
                                                      static_cast<float>(track.getWidth()),
                                                      thumbH),
                               norma::core::radius::xs);
    };

    if (librarySf2BrowserActive) {
        const auto backRect = !librarySf2BackBarBounds.isEmpty()
                                  ? librarySf2BackBarBounds
                                  : inner.removeFromTop(px(norma::core::size::controlSm));
        g.setColour(NormaLookAndFeel::colour(t.surface_raised));
        g.fillRoundedRectangle(backRect.toFloat(), norma::core::radius::sm);
        g.setColour(NormaLookAndFeel::colour(t.line_edge));
        g.drawRoundedRectangle(backRect.toFloat().reduced(px(norma::core::border::width) * 0.5f),
                               norma::core::radius::sm, norma::core::border::width);

        auto labelArea = backRect.reduced(px(norma::core::space::s8), 0);
        g.setColour(NormaLookAndFeel::colour(t.accent_text));
        g.setFont(laf.makeFont(norma::core::text::label, true));
        g.drawText("< Library", labelArea.removeFromLeft(px(norma::core::space::s48 + norma::core::space::s12)),
                   juce::Justification::centredLeft);
        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.setFont(laf.makeFont(norma::core::text::strong));
        text_fit::drawSingleLine(g, librarySf2BankTitle, labelArea, juce::Justification::centredRight, true);

        inner.removeFromTop(px(norma::core::space::s4));

        if (librarySf2VisibleIndices.empty()) {
            auto empty = inner.reduced(px(norma::core::space::s4), 0);
            g.setColour(NormaLookAndFeel::colour(t.text_primary));
            g.setFont(laf.makeFont(norma::core::text::strong));
            g.drawFittedText("No sound matches", empty.removeFromTop(px(norma::core::space::s24)),
                             juce::Justification::centredLeft, 1);
            empty.removeFromTop(px(norma::core::space::s4));
            g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
            g.setFont(laf.makeFont(norma::core::text::body));
            g.drawFittedText("Try another kind, or clear the search.",
                             empty.removeFromTop(px(norma::core::space::s32)),
                             juce::Justification::topLeft, 2);
            return;
        }

        const bool fileIsLoaded = (loadedBankFile == librarySf2File);
        for (int vis = 0; vis < static_cast<int>(librarySf2RowBounds.size()); ++vis) {
            const auto row = librarySf2RowBounds[static_cast<std::size_t>(vis)];
            if (row.isEmpty())
                continue;

            const int rawIdx = librarySf2VisibleIndices[static_cast<std::size_t>(vis)];
            const auto& preset = librarySf2AllPresets[static_cast<std::size_t>(rawIdx)];
            const bool isSel = (vis == selectedSf2PresetRow);
            const bool isLoadedPreset = fileIsLoaded && (preset.index == loadedSf2Preset);

            if (!isSel && vis == hoveredSf2Row) {
                g.setColour(NormaLookAndFeel::colour(t.state_hover));
                g.fillRoundedRectangle(row.toFloat(), norma::core::radius::sm);
            }
            if (isSel) {
                g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
                g.fillRoundedRectangle(row.toFloat(), norma::core::radius::sm);
                g.setColour(NormaLookAndFeel::colour(t.line_edge));
                g.drawRoundedRectangle(row.toFloat().reduced(px(norma::core::border::width) * 0.5f),
                                       norma::core::radius::sm, norma::core::border::width);
                g.setColour(NormaLookAndFeel::colour(t.accent_fill));
                g.fillRoundedRectangle(juce::Rectangle<float>(static_cast<float>(row.getX()),
                                                              static_cast<float>(row.getY()) + norma::core::space::s6,
                                                              norma::core::focus::width,
                                                              static_cast<float>(row.getHeight()) - norma::core::space::s12),
                                       norma::core::radius::xs);
            }

            const float dotSize = norma::core::space::s6;
            const auto dotRect = juce::Rectangle<float>(row.getX() + norma::core::space::s8,
                                                        row.getCentreY() - dotSize * 0.5f,
                                                        dotSize, dotSize);
            g.setColour(NormaLookAndFeel::colour(isLoadedPreset ? t.accent_text : d.track_midi));
            g.fillEllipse(dotRect);

            const auto code = juce::String(preset.bank).paddedLeft('0', 3)
                              + ":" + juce::String(preset.program).paddedLeft('0', 3);

            g.setColour(NormaLookAndFeel::colour(isSel || isLoadedPreset ? t.text_primary : t.text_secondary));
            g.setFont(laf.makeFont(norma::core::text::body));
            text_fit::drawSingleLine(g, preset.name,
                                     row.reduced(px(norma::core::space::s20), 0)
                                         .withTrimmedRight(px(norma::core::space::s48 + norma::core::space::s8)),
                                     juce::Justification::centredLeft, true);

            g.setColour(NormaLookAndFeel::colour(isLoadedPreset ? t.accent_text : t.text_tertiary));
            g.setFont(laf.makeFont(norma::core::text::label, true));
            g.drawText(code,
                       row.reduced(px(norma::core::space::s8), 0),
                       juce::Justification::centredRight);
        }

        drawScrollbar(static_cast<int>(librarySf2VisibleIndices.size()), libraryVisibleSlotCount);
        return;
    }

    // Section label above the two-column Category | Patch lists.
    auto section = inner.removeFromTop(px(norma::core::font::lineHeight::xs));
    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::label).withExtraKerningFactor(0.06f));
    if (!libraryCategoryListBounds.isEmpty()) {
        g.drawText("Kind", section.withLeft(libraryCategoryListBounds.getX()).withRight(libraryCategoryListBounds.getRight()),
                   juce::Justification::centredLeft);
        g.drawText("Sound", section.withLeft(libraryListBounds.getX()).withRight(libraryListBounds.getRight()),
                   juce::Justification::centredLeft);
    } else {
        g.drawText("Sounds", section, juce::Justification::centredLeft);
    }
    inner.removeFromTop(px(norma::core::space::s4));

    if (!libraryCategoryListBounds.isEmpty()) {
        const int sepX = libraryCategoryListBounds.getRight() + px(norma::core::space::s2);
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.fillRect(sepX, libraryCategoryListBounds.getY(),
                   px(norma::core::border::width), libraryCategoryListBounds.getHeight());

        for (int i = 0; i < static_cast<int>(libraryCategoryRowBounds.size())
                             && i < static_cast<int>(libraryCategories.size()); ++i) {
            const auto cRect = libraryCategoryRowBounds[static_cast<std::size_t>(i)];
            if (cRect.isEmpty())
                continue;
            const auto& cat = libraryCategories[static_cast<std::size_t>(i)];
            const bool isCatSel = libraryCategory.equalsIgnoreCase(cat.name)
                                  || (libraryCategory.isEmpty() && cat.name == "All");

            if (!isCatSel && i == hoveredCategoryRow) {
                g.setColour(NormaLookAndFeel::colour(t.state_hover));
                g.fillRoundedRectangle(cRect.toFloat(), norma::core::radius::sm);
            }
            if (isCatSel) {
                g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
                g.fillRoundedRectangle(cRect.toFloat(), norma::core::radius::sm);
                g.setColour(NormaLookAndFeel::colour(t.accent_fill));
                g.fillRoundedRectangle(juce::Rectangle<float>(static_cast<float>(cRect.getX()),
                                                              static_cast<float>(cRect.getY()) + norma::core::space::s6,
                                                              norma::core::focus::width,
                                                              static_cast<float>(cRect.getHeight()) - norma::core::space::s12),
                                       norma::core::radius::xs);
            }

            const float dotSize = norma::core::space::s4 + norma::core::space::s2;
            const auto dotR = juce::Rectangle<float>(cRect.getX() + norma::core::space::s6,
                                                     cRect.getCentreY() - dotSize * 0.5f,
                                                     dotSize, dotSize);
            g.setColour(NormaLookAndFeel::colour(cat.dotToken != 0 ? cat.dotToken : t.accent_fill));
            g.fillEllipse(dotR);

            const auto countText = juce::String(cat.count);
            const auto countFont = laf.makeFont(norma::core::text::label);
            const int countPad = px(norma::core::space::s4);
            const int countGap = px(norma::core::space::s8);
            const int countW = juce::GlyphArrangement::getStringWidthInt(countFont, countText);
            const int countReserve = std::max(px(norma::core::space::s24), countPad + countW + countGap);

            g.setColour(NormaLookAndFeel::colour(isCatSel ? t.text_primary : t.text_secondary));
            g.setFont(laf.makeFont(isCatSel ? norma::core::text::strong : norma::core::text::label));
            text_fit::drawSingleLine(g, soundGroupName(cat.name),
                                     cRect.withTrimmedLeft(px(norma::core::space::s16)).withTrimmedRight(countReserve),
                                     juce::Justification::centredLeft, true);

            g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
            g.setFont(countFont);
            g.drawText(countText,
                       cRect.reduced(countPad, 0),
                       juce::Justification::centredRight);
        }
    }

    if (visibleLibraryPatches.empty()) {
        auto empty = (libraryListBounds.isEmpty() ? inner : libraryListBounds).reduced(px(norma::core::space::s4), 0);
        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.setFont(laf.makeFont(norma::core::text::strong));
        g.drawFittedText("No sound matches", empty.removeFromTop(px(norma::core::space::s24)),
                         juce::Justification::centredLeft, 1);
        empty.removeFromTop(px(norma::core::space::s4));
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::body));
        const int total = static_cast<int>(libraryRows.size());
        const juce::String hint = "Clear the search field to see all " + juce::String(total)
                                  + (total == 1 ? " sound." : " sounds.");
        g.drawFittedText(hint,
                         empty.removeFromTop(px(norma::core::space::s32)),
                         juce::Justification::topLeft, 2);
    }

    auto* soundTrack = getTrackAt(selectedTrackIndex);
    const auto soundOnTrack = soundTrack != nullptr ? PatchLibrary::soundOnTrack(*soundTrack) : juce::String();

    for (int patchIndex : visibleLibraryPatches) {
        if (patchIndex < 0 || patchIndex >= static_cast<int>(libraryRowBounds.size())
            || patchIndex >= static_cast<int>(libraryRows.size()))
            continue;

        const auto row = libraryRowBounds[static_cast<std::size_t>(patchIndex)];
        if (row.isEmpty())
            continue;

        const auto& libraryRow = libraryRows[static_cast<std::size_t>(patchIndex)];
        const juce::File rowFile(libraryRow.filePath);
        const bool isSf2Bank = libraryRow.filePath.endsWithIgnoreCase(".sf2");
        const bool isRowActive = soundOnTrack.isNotEmpty()
                                     ? libraryRow.kpatchId == soundOnTrack
                                     : (libraryRow.starterPreset >= 0 && libraryRow.starterPreset == loadedStarterPreset)
                                           || (libraryRow.filePath.isNotEmpty() && loadedBankFile == rowFile);
        const bool isRowLoading = loadingBank && libraryRow.filePath.isNotEmpty()
                                  && rowFile.getFileNameWithoutExtension() == pendingBankName;

        const bool isSel = (patchIndex == selectedPatchIndex);
        if (!isSel && patchIndex == hoveredLibraryRow) {
            g.setColour(NormaLookAndFeel::colour(t.state_hover));
            g.fillRoundedRectangle(row.toFloat(), norma::core::radius::sm);
        }
        if (isSel) {
            g.setColour(NormaLookAndFeel::colour(t.surface_overlay));
            g.fillRoundedRectangle(row.toFloat(), norma::core::radius::sm);
            g.setColour(NormaLookAndFeel::colour(t.line_edge));
            g.drawRoundedRectangle(row.toFloat().reduced(px(norma::core::border::width) * 0.5f),
                                   norma::core::radius::sm, norma::core::border::width);
            g.setColour(NormaLookAndFeel::colour(t.accent_fill));
            g.fillRoundedRectangle(juce::Rectangle<float>(static_cast<float>(row.getX()),
                                                          static_cast<float>(row.getY()) + norma::core::space::s6,
                                                          norma::core::focus::width,
                                                          static_cast<float>(row.getHeight()) - norma::core::space::s12),
                                   norma::core::radius::xs);
        }

        const float dotSize = norma::core::space::s6;
        const auto dotRect = juce::Rectangle<float>(row.getX() + norma::core::space::s8,
                                                    row.getCentreY() - dotSize * 0.5f,
                                                    dotSize, dotSize);
        g.setColour(NormaLookAndFeel::colour(isRowActive ? t.accent_text
                                                         : (libraryRow.isInstrument ? d.track_midi : d.track_audio)));
        g.fillEllipse(dotRect);

        // Only what matters for the choice: a sound says nothing about the engine behind it.
        juce::String tag;
        std::uint32_t tagColour = t.text_tertiary;

        if (isRowLoading) {
            tag = "Loading";
            tagColour = t.accent_text;
        } else if (libraryRow.missing) {
            tag = "Missing";
            tagColour = d.meterClip;
        } else if (isSf2Bank && libraryRow.isInstrument) {
            tag = "Open";
        } else if (libraryRow.kind == LibraryItemKind::midiFile) {
            tag = "MIDI";
        }

        const auto metaFont = laf.makeFont(norma::core::text::label);
        const int tagReserve = tag.isEmpty() ? px(norma::core::space::s8)
                                             : juce::GlyphArrangement::getStringWidthInt(metaFont, tag) + px(norma::core::space::s16);

        g.setColour(NormaLookAndFeel::colour(isSel || isRowActive ? t.text_primary : t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::body));
        text_fit::drawSingleLine(g, libraryRow.name,
                                 row.withTrimmedLeft(px(norma::core::space::s20))
                                     .withTrimmedRight(tagReserve),
                                 juce::Justification::centredLeft, true);

        g.setColour(NormaLookAndFeel::colour(tagColour));
        g.setFont(metaFont);
        g.drawText(tag,
                   row.reduced(px(norma::core::space::s8), 0),
                   juce::Justification::centredRight);
    }

    drawScrollbar(static_cast<int>(visibleLibraryPatches.size()), libraryVisibleSlotCount);
}

void MainComponent::paintInspectorPane(juce::Graphics& g, juce::Rectangle<int> area)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();
    g.setColour(NormaLookAndFeel::colour(d.pane_inspector));
    g.fillRect(area);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(area.getRight() - px(norma::core::border::width), area.getY(),
               px(norma::core::border::width), area.getHeight());

    auto insp = area.reduced(px(norma::core::space::s8), px(norma::core::space::s8));
    auto header = insp.removeFromTop(px(norma::core::font::lineHeight::size3xl));
    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.setFont(laf.makeFont(norma::core::text::heading));
    g.drawText("Inspector", header.removeFromTop(px(norma::core::font::lineHeight::md)), juce::Justification::centredLeft);

    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::label));
    const juce::String trackName = session.getTrackName(selectedTrackIndex);
    text_fit::drawSingleLine(g, trackName.isNotEmpty() ? trackName : juce::String("No track"), header,
                             juce::Justification::centredLeft, false);
}

void MainComponent::paintBottomPane(juce::Graphics& g, juce::Rectangle<int> area)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();

    g.setColour(NormaLookAndFeel::colour(d.pane_dock));
    g.fillRect(area);
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(area.getX(), area.getY(), area.getWidth(), px(norma::core::border::width));

    auto bar = area.removeFromTop(px(norma::core::space::s32 + norma::core::space::s2));
    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    g.fillRect(bar.getX(), bar.getBottom() - px(norma::core::border::width),
               bar.getWidth(), px(norma::core::border::width));

    if (activeBottomTab == BottomTab::sessionPlayer && dockedKomitesPlayerView == nullptr) {
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::body));
        g.drawText("Select a Magenta player to see it here.",
                   area, juce::Justification::centred);
    } else if (activeBottomTab == BottomTab::audioTrack && dockedAudioView == nullptr) {
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::body));
        g.drawText("Double-click an audio region to see its waveform, gain and fades here.",
                   area, juce::Justification::centred);
    }
}

void MainComponent::beginLcdEdit(LcdEditTarget target)
{
    if (target == LcdEditTarget::none)
        return;

    if (target == LcdEditTarget::volume) {
        const auto position = session.getEdit().getMasterVolumePlugin()->getSliderPos();
        // Over the slider, or in the middle of the bar when there is no room for one.
        const auto slider = masterVolumeSlider.isVisible() ? masterVolumeSlider.getBounds() : controlBarBounds;
        openLcdEditor(target, juce::String(juce::jmax(kLeastTypedDb, te::volumeFaderPositionToDB(position)), 1) + " dB",
                      slider.withSizeKeepingCentre(px(norma::core::space::s48 * 1.5f), px(norma::core::space::s24)));
        return;
    }

    auto bounds = (target == LcdEditTarget::tempo)
                      ? lcdTempoBounds
                      : (target == LcdEditTarget::signature ? lcdSignatureBounds
                                                            : lcdFieldBounds("position"));
    if (bounds.isEmpty()) {
        // The LCD mode hides this field. Beats & Project shows position, tempo and signature.
        if (controlBarConfig.lcdMode != ControlBarModel::LcdMode::beatsAndProject) {
            auto config = controlBarConfig;
            config.lcdMode = ControlBarModel::LcdMode::beatsAndProject;
            setControlBarConfig(config);
            bounds = (target == LcdEditTarget::tempo)
                         ? lcdTempoBounds
                         : (target == LcdEditTarget::signature ? lcdSignatureBounds
                                                               : lcdFieldBounds("position"));
        }
        if (bounds.isEmpty())
            return;
    }

    int num = 4;
    int den = 4;
    session.getTimeSignature(num, den);

    juce::String text;
    if (target == LcdEditTarget::tempo)
        text = juce::String(session.getBpm(), 2);
    else if (target == LcdEditTarget::signature)
        text = juce::String(num) + "/" + juce::String(den);
    else
        text = session.getBarsBeatsTicksString();

    openLcdEditor(target, text, bounds);
}

void MainComponent::openLcdEditor(LcdEditTarget target, const juce::String& text, juce::Rectangle<int> bounds)
{
    lcdEditor = std::make_unique<juce::TextEditor>();
    lcdEditor->setFont(laf.makeFont(norma::core::text::label, true));
    lcdEditor->setJustification(juce::Justification::centred);
    lcdEditor->setInputRestrictions(target == LcdEditTarget::position ? 24 : target == LcdEditTarget::volume ? 9
                                    : target == LcdEditTarget::tempo ? 6 : 5);
    lcdEditor->setText(text, false);
    lcdEditor->selectAll();
    lcdEditor->setBounds(bounds.expanded(px(norma::core::space::s4), px(norma::core::space::s2)));
    lcdEditor->setColour(juce::TextEditor::backgroundColourId,
                         NormaLookAndFeel::colour(laf.theme().surface_raised));
    lcdEditor->setColour(juce::TextEditor::textColourId,
                         NormaLookAndFeel::colour(laf.theme().text_primary));
    lcdEditor->setColour(juce::TextEditor::outlineColourId,
                         NormaLookAndFeel::colour(laf.theme().line_edge));
    lcdEditor->setColour(juce::TextEditor::focusedOutlineColourId,
                         NormaLookAndFeel::colour(laf.theme().accent_fill));

    lcdEditTarget = target;

    juce::Component::SafePointer<MainComponent> safeThis(this);
    lcdEditor->onReturnKey = [safeThis] {
        if (safeThis != nullptr)
            safeThis->commitLcdEdit(true);
    };
    lcdEditor->onEscapeKey = [safeThis] {
        if (safeThis != nullptr)
            safeThis->commitLcdEdit(false);
    };
    // Clicking away accepts the typed value, as Logic does. The commit is deferred because it
    // destroys the editor, which must not happen inside the editor's own focus callback.
    lcdEditor->onFocusLost = [safeThis] {
        juce::MessageManager::callAsync([safeThis] {
            if (safeThis != nullptr)
                safeThis->commitLcdEdit(true);
        });
    };

    addAndMakeVisible(*lcdEditor);
    lcdEditor->grabKeyboardFocus();
    repaint(controlBarBounds);
}

void MainComponent::setLcdEditTextForTest(const juce::String& text)
{
    if (lcdEditor != nullptr)
        lcdEditor->setText(text, false);
}

bool MainComponent::loseLcdEditFocusForTest()
{
    // Commits as the focus-lost handler does, without waiting for the message loop.
    if (lcdEditor == nullptr || lcdEditor->onFocusLost == nullptr)
        return false;

    commitLcdEdit(true);
    return true;
}

juce::String MainComponent::getTooltip()
{
    if (lcdFieldBounds("time").contains(lastMousePosition))
        return "Where the playhead is, in hours, minutes and seconds.";
    if (lcdTempoBounds.contains(lastMousePosition))
        return "Click to type a tempo. Drag up or down to change it.";
    if (lcdFieldBounds("position").contains(lastMousePosition))
        return "Click to type a position. Drag up or down to change it.";
    if (lcdSignatureBounds.contains(lastMousePosition))
        return "Click to type a time signature.";
    return {};
}

void MainComponent::mouseMove(const juce::MouseEvent& event)
{
    if (event.eventComponent == this) {
        lastMousePosition = event.getPosition();
        updateLibraryHover(lastMousePosition);
    }
}

void MainComponent::mouseExit(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
    lastMousePosition = { -1, -1 };
    updateLibraryHover(lastMousePosition);
}

void MainComponent::commitLcdEdit(bool apply)
{
    if (lcdEditor == nullptr)
        return;

    const auto target = lcdEditTarget;
    const juce::String text = lcdEditor->getText().trim();
    // Closing the editor takes focus away; that must not commit a second time.
    lcdEditor->onFocusLost = nullptr;
    lcdEditor.reset();
    lcdEditTarget = LcdEditTarget::none;

    if (!apply || target == LcdEditTarget::none) {
        repaint(controlBarBounds);
        return;
    }

    auto& edit = session.getEdit();
    int num = 4;
    int den = 4;
    session.getTimeSignature(num, den);

    // Input that cannot be used leaves the value as it is and says why.
    const auto rejectInput = [this](const juce::String& message) {
        showNotice(message);
        repaint(controlBarBounds);
    };

    if (target == LcdEditTarget::volume) {
        const auto number = text.upToFirstOccurrenceOf("dB", false, true).replaceCharacter(',', '.').trim();
        const float db = number.getFloatValue();
        if (! number.containsAnyOf("0123456789") || ! number.containsOnly("+-.0123456789") || db < kLeastTypedDb || db > kMostTypedDb) {
            rejectInput("Type a volume from " + juce::String(kLeastTypedDb, 0) + " to +" + juce::String(kMostTypedDb, 0) + " dB.");
            return;
        }

        edit.getUndoManager().beginNewTransaction("Set Master Volume");
        session.getProjectController().setMasterVolumeNormalized(te::decibelsToVolumeFaderPosition(db));
        updateMasterVolumeTooltip();
        refreshAfterCommand();
        return;
    }

    TempoMapController map(edit);
    const double beat = edit.tempoSequence.toBeats(edit.getTransport().getPosition()).inBeats();

    TempoMapController::Result result;
    bool parsed = false;

    if (target == LcdEditTarget::tempo) {
        const double bpm = text.getDoubleValue();
        const bool wellFormed = text.isNotEmpty() && text.containsOnly("0123456789.");
        if (!wellFormed || bpm < TempoMapController::kMinBpm || bpm > TempoMapController::kMaxBpm) {
            rejectInput("Type a tempo between " + juce::String(TempoMapController::kMinBpm, 0) + " and "
                        + juce::String(TempoMapController::kMaxBpm, 0) + " BPM.");
            return;
        }

        result = map.setTempoAtIndex(map.getGoverningTempoIndexAtBeat(beat), bpm);
        parsed = true;
    } else if (target == LcdEditTarget::position) {
        const double beatUnit = 4.0 / juce::jmax(1, den);
        const bool wellFormed = text.isNotEmpty() && text.containsOnly("0123456789 .,:|");

        auto parts = juce::StringArray::fromTokens(text, " .,:|", "");
        parts.removeEmptyStrings();

        const int bar = parts.size() >= 1 ? parts[0].getIntValue() : 0;
        const int beatInBar = parts.size() > 1 ? parts[1].getIntValue() : 1;
        const int division = parts.size() > 2 ? parts[2].getIntValue() : 1;
        const int tick = parts.size() > 3 ? parts[3].getIntValue() : 0;
        const bool inRange = wellFormed && parts.size() >= 1 && parts.size() <= 4
                             && bar >= 1
                             && beatInBar >= 1 && beatInBar <= num
                             && division >= 1 && division <= 4
                             && tick >= 0 && tick <= 959;
        if (!inRange) {
            rejectInput("Type a position such as 5.2.1.0, with a beat from 1 to " + juce::String(num)
                        + ", a division from 1 to 4 and a tick from 0 to 959.");
            return;
        }

        const double beats = static_cast<double>(bar - 1) * juce::jmax(1, num) * beatUnit
                             + static_cast<double>(beatInBar - 1) * beatUnit
                             + static_cast<double>(division - 1) * beatUnit * 0.25
                             + static_cast<double>(tick) / 960.0 * beatUnit * 0.25;
        session.setPositionBeats(beats);
        // The playhead stays only while recording, and says so itself: there is no result to report.
        result.ok = true;
        parsed = true;
    } else {
        const auto parts = juce::StringArray::fromTokens(text, "/ xX", "");
        const int numerator = parts.size() == 2 ? parts[0].getIntValue() : 0;
        const int denominator = parts.size() == 2 ? parts[1].getIntValue() : 0;
        const bool inRange = parts.size() == 2
                             && numerator >= TempoMapController::kMinNumerator
                             && numerator <= TempoMapController::kMaxNumerator
                             && TempoMapController::isValidDenominator(denominator);
        if (!inRange) {
            rejectInput("Type a time signature such as 4/4, with a numerator from 1 to "
                        + juce::String(TempoMapController::kMaxNumerator)
                        + " and a denominator of 1, 2, 4, 8, 16 or 32.");
            return;
        }

        result = map.setSignatureAtIndex(map.getGoverningSignatureIndexAtBeat(beat), numerator, denominator);
        parsed = true;
    }

    if (parsed && !result.ok)
        showNotice(result.message);

    if (arrangeView != nullptr)
        arrangeView->refreshFromEdit();

    session.notifySessionMutated();
    syncFromSession();
    repaint();
}

void MainComponent::timerCallback(){
    const auto nowMs = juce::Time::currentTimeMillis();

    {
        auto& sketch = session.getSketchController();
        const bool sketchActive = sketch.isActive();
        if (lastSketchActive && ! sketchActive) {
            const auto status = sketch.getStatus();
            if (status.lastCode != "ready" && status.lastMessage.isNotEmpty())
                showNotice(status.lastMessage);
        }
        lastSketchActive = sketchActive;
    }

    updateKeepBar();

    if (!headlessDialogMode && nowMs - lastAudioReconnectPollMs >= 2000) {
        lastAudioReconnectPollMs = nowMs;
        session.pollAudioDeviceReconnect();
    }

    if (!headlessDialogMode) {
        if (const auto audioNotice = session.consumeAudioNotice(); audioNotice.isNotEmpty())
            showNotice(audioNotice);
    }

    if (nowMs - lastAudioDeviceNoticeCheckMs >= 1000) {
        lastAudioDeviceNoticeCheckMs = nowMs;
        updateAudioDeviceNotice();
    }

    // Autosave and the dirty title marker run once per second; the meters run at 30 Hz.
    if (nowMs - lastKomitesPillTickMs >= 250) {
        lastKomitesPillTickMs = nowMs;
        updateKomitesPill();
        // The bridge connects and drops on its own thread; Ask Auris follows within 250 ms
        // (the view ignores an unchanged state).
        updateAurisState();

        if (aurisWork != nullptr)
            aurisWork->tick();

        if (magentaParts != nullptr)
            magentaParts->tick();

        // A drag changes the song many times a second, and is no finished work until it ends.
        if (nextSteps != nullptr && ! juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown())
            nextSteps->tick();
    }

    // The Jam tab follows the service and the transport within one tick.
    followJamState();
    if (nowMs - lastSafetyTickMs >= 1000) {
        lastSafetyTickMs = nowMs;
        // While the song plays as it was, the copy on disk keeps the change.
        if (aurisWork == nullptr || ! aurisWork->isHearingBefore())
            session.getSessionSafety().requestAutosave(nowMs);

        updateWindowTitle();
        updateAurisState();
        updateSnapshotPill();
    }

    // The Region inspector follows the arrange selection at about 8 Hz, without
    // fighting a control the user is holding or a name being typed.
    if (nowMs - lastRegionPollMs >= 120) {
        lastRegionPollMs = nowMs;

        auto& edit = session.getEdit();
        for (auto* track : te::getAudioTracks(edit))
            if (track != nullptr && track->state.getChildWithName(SmartControls::stateType()).isValid())
                SmartControls::followNativeMacros(edit, *track);

        selectNewRecording();
        if (regionInspector != nullptr && arrangeView != nullptr) {
            auto selected = arrangeView->getSelectedClipsSnapshot();
            juce::Array<te::EditItemID> ids;
            for (auto* clip : selected)
                if (clip != nullptr)
                    ids.add(clip->itemID);

            aimPianoRoll(ids != lastRegionInspectorClipIds ? selected : juce::Array<te::Clip*>());

            if (ids != lastRegionInspectorClipIds) {
                lastRegionInspectorClipIds = ids;
                const bool hadRegion = regionInspector->hasClips();
                const int oldHeight = regionInspector->getHeight();
                regionInspector->setClips(std::move(selected));
                const int newHeight = regionInspector->hasClips()
                                          ? regionInspector->preferredHeight()
                                          : 0;

                if (hadRegion != regionInspector->hasClips() || oldHeight != newHeight)
                    resized();
            }
        }
    }

    std::array<float, AudioSession::kMaxInputMeterChannels> hwInPeaks {};
    std::array<bool, AudioSession::kMaxInputMeterChannels> hwInClipped {};
    session.consumeHardwareInputPeaks(hwInPeaks, hwInClipped);

    const auto [masterL, masterR] = session.getMasterPeaks();

    if (! inspectorBounds.isEmpty() && inspectorTrackStrip != nullptr) {
        if (auto* selectedAudio = inspectorTrackStrip->getTrack()) {
            const auto reading = session.readTrackInputLevel(*selectedAudio, hwInPeaks, hwInClipped);
            inspectorTrackStrip->setInputMeterLevels(reading.peakL, reading.peakR, reading.clipped,
                                                     reading.active, reading.stereo);
        } else {
            inspectorTrackStrip->setInputMeterLevels(0.0f, 0.0f, false, false, false);
        }
    }
    if (! inspectorBounds.isEmpty() && inspectorMasterStrip != nullptr) {
        inspectorMasterStrip->setMeterLevels(masterL, masterR, 0.0f);
    }
    if (mixerView != nullptr && mixerView->isVisible()) {
        mixerView->updateMeters(session, hwInPeaks, hwInClipped, masterL, masterR);
    }
    if (arrangeView != nullptr && arrangeView->isVisible()) {
        arrangeView->updateTrackInputPeaks(session, hwInPeaks, hwInClipped);
    }

    updateControlBarTimerState();

    if (showLibrary) {
        if (auto* track = getTrackAt(selectedTrackIndex)) {
            if (auto* starter = track->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>()) {
                if (starter->isSfzLoadInProgress())
                    repaint(libraryBounds);
            }
        }
    }
}

juce::File MainComponent::makeScreenshotTempDir(const juce::String& tag)
{
    if (! screenshotTempRoot.isDirectory())
    {
        // One unique root per process, so two screenshot runs can never reuse a stale wav
        // or thumbnail cache entry (plan 22 item 2H-M01). The engine temp manager nests a pid
        // folder per launch, which grows past the Windows path limit after many runs and
        // makes wav creation fail intermittently, so the short system temp path is used.
        screenshotTempRoot = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                 .getChildFile("KantusScreenshotRun")
                                 .getChildFile(juce::Uuid().toString());
        screenshotTempRoot.createDirectory();
    }

    const auto dir = screenshotTempRoot.getChildFile(tag);
    dir.createDirectory();
    return dir;
}

void MainComponent::cleanupScreenshotTemp()
{
    if (screenshotTempRoot.isDirectory())
        screenshotTempRoot.deleteRecursively();

    screenshotTempRoot = juce::File();
}

void MainComponent::configureForScreenshotView(const juce::String& viewMode)
{
    const juce::String mode = viewMode.trim().toLowerCase();

    if (screenshotReviewCommentsShown) {
        screenshotReviewCommentsShown = false;
        applyReviewCommentsShown();
    }

    inlineEqOverlayView.reset();
    settingsPreview.reset();
    screenshotOverlay.reset();
    komitesScreenshotService.reset();
    screenshotOverlaySize = { 0, 0 };
    forcedAudioDeviceState.reset();
    if (audioDeviceNoticeActive) {
        audioDeviceNoticeActive = false;
        audioDeviceNoticeShownText.clear();
        if (noticeBanner != nullptr && noticeBanner->isSticky())
            noticeBanner->dismiss();
    }
    keepBarText.clear();
    if (noticeBanner != nullptr && noticeBanner->isSticky())
        noticeBanner->dismiss();
    debugFocusRing = false;
    debugTooltip = false;
    menuPreviewIndex = -1;

    if (mode == "tempo") {
        // Screenshot demo: a short version of the example map from the tempo brief
        // (meter first, then tempo, so bar numbers stay in reading order).
        MarkerController::setGlobalTracksVisible(session.getEdit(), true);
        TempoMapController map(session.getEdit());
        const int bar5 = static_cast<int>(map.getBeatForBarNumber(5));
        map.setSignatureAtBeat(static_cast<double>(bar5), 3, 4);
        const int bar9 = static_cast<int>(map.getBeatForBarNumber(9));
        map.setSignatureAtBeat(static_cast<double>(bar9), 4, 4);
        map.setTempoAtBeat(static_cast<double>(bar5), 100.0);
        map.setTempoAtBeat(static_cast<double>(bar9), 128.0);
        session.notifySessionMutated();

        if (arrangeView != nullptr)
            arrangeView->refreshFromEdit();

        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
    } else if (mode == "arrange34") {
        // The default arrange demo in 3/4 from bar 1, so the bar zebra can be
        // checked against real three beat bars.
        MarkerController::setGlobalTracksVisible(session.getEdit(), true);
        TempoMapController map(session.getEdit());
        map.setSignatureAtBeat(0.0, 3, 4);
        session.notifySessionMutated();

        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        if (arrangeView != nullptr)
            arrangeView->refreshFromEdit();
    } else if (mode == "mixer") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = true;
        activeBottomTab = BottomTab::mixer;
        selectTrack(0);
    } else if (mode == "input-meter") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = true;
        activeBottomTab = BottomTab::mixer;
        auto& pc = session.getProjectController();
        auto* vocal = getTrackAt(0);
        if (vocal != nullptr) {
            pc.setTrackInput(*vocal, { 0, false });
            pc.setTrackArmed(*vocal, true);
            pc.setTrackMonitoring(*vocal, false);
        }
        auto* guitar = pc.addAudioTrack("Guitar Stereo");
        if (guitar != nullptr) {
            pc.setTrackInput(*guitar, { 0, true });
            pc.setTrackArmed(*guitar, false);
            pc.setTrackMonitoring(*guitar, true);
        }
        selectTrack(0);
        updatePaneButtonStates();
        resized();
        syncFromSession();
        if (inspectorTrackStrip != nullptr)
            inspectorTrackStrip->setInputMeterLevels(0.25f, 0.25f, false, true, false);
        if (mixerView != nullptr) {
            mixerView->refreshTracks();
            if (auto* vocalStrip = mixerView->getStripForAudioTrackForTest(vocal))
                vocalStrip->setInputMeterLevels(0.25f, 0.25f, false, true, false);
            if (auto* guitarStrip = mixerView->getStripForAudioTrackForTest(guitar))
                guitarStrip->setInputMeterLevels(0.65f, 0.42f, true, true, true);
        }
    } else if (mode == "pianoroll" || mode == "editor") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = true;
        activeBottomTab = BottomTab::editor;
        selectTrack(1);
    } else if (mode == "eq") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        if (auto* vocalTrack = getTrackAt(0)) {
            if (auto* eq = vocalTrack->pluginList.findFirstPluginOfType<ChannelEqPlugin>()) {
                inlineEqOverlayView = std::make_unique<ChannelEqEditorView>(*eq, laf);
                addAndMakeVisible(*inlineEqOverlayView);
            }
        }
    } else if (mode == "ask") {
        // Auris is there and some words are typed, so the list offers Auris and the commands.
        if (askLine != nullptr) {
            AurisState state;
            state.connected = true;
            askLine->setAurisState(state);
            askLine->setTextForTest("add track");
        }
    } else if (mode == "ask-next") {
        if (askLine != nullptr) {
            AurisState state;
            state.connected = true;
            askLine->setAurisState(state);
            askLine->setTalk(AskLineComponent::Talk::ready);
            askLine->setNextSteps({ "Compare the 4 takes", "Add bass and drums", "Tighten the timing" });
        }
    } else if (mode == "ask-listening") {
        if (askLine != nullptr) {
            AurisState state;
            state.connected = true;
            askLine->setAurisState(state);
            askLine->setTalk(AskLineComponent::Talk::listening, 0.6f);
        }
    } else if (mode == "ask-answer" || mode == "ask-deletion" || mode == "ask-before") {
        showAurisDemo(mode);
    } else if (mode == "ask-working") {
        if (askLine != nullptr) {
            AurisState state;
            state.connected = true;
            state.working = true;
            state.workingSeconds = 12.0;
            state.activity = auris_words::activityFor("library.search");
            askLine->setAurisState(state);
        }
    } else if (mode == "palette") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);

        if (askLine != nullptr)
            askLine->browseCommands();
    } else if (mode == "composer") {
        // Screenshot demo: the composer pane in RW with desk note, user prompt, tool group, and rich markdown reply.
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);

        if (rightPane != nullptr)
            rightPane->openPane(RightPaneHost::Pane::composer);

        if (composerView != nullptr) {
            composerView->setMode(ComposerComponent::Mode::readWrite, false);
            // A fixed time, so two renders of this mode match pixel for pixel.
            ComposerComponent::setTimestampOverrideForScreenshot("12:30");
            composerView->appendProactiveNoteForTest(
                "Autosave check: session revision 2 is open with 2 tracks; electric piano comp sits across Bars 1-5.");
            composerView->appendUserMessageForTest(
                "Give me a warm bassline for bars 1 to 8, and note the EQ settings.");
            composerView->beginToolGroupForTest({ "chord.list", "library.listPatches",
                                                  "library.loadPatch", "midi.addNotes" });
            composerView->endToolGroupForTest();
            composerView->appendAgentMessageForTest(
                "## Bass Pocket Plan\n\n"
                "Loaded **Fingered Studio P-Bass** on `Track 3` and wrote a root-fifth line for Bars 1-8 "
                "with *space* on beat 3:\n\n"
                "- High-pass filter at `45 Hz` (12 dB/oct) so the kick owns the sub floor.\n"
                "- Gentle `2 dB` shelf warm-up around `140 Hz`.\n\n"
                "1. Audition against the electric piano comp on Bars 1-5.\n"
                "2. Loop Bars 5-8 if you want a walking turnaround fill.\n\n"
                "```\nC2 . G2 . | A1 . E2 . | F1 . C2 . | G1 . D2 .\n```");
            ComposerComponent::setTimestampOverrideForScreenshot({});
        }

        resized();
    } else if (mode == "markers") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        MarkerController::setGlobalTracksVisible(session.getEdit(), true);

        auto markers = MarkerController::getMarkers(session.getEdit());

        if (markers.size() < 3) {
            MarkerController::add(session.getEdit(), "Intro", 0.0, 4.0);
            MarkerController::add(session.getEdit(), "Verse", 8.0, 8.0);
            MarkerController::add(session.getEdit(), "Chorus", 20.0, 8.0);
            markers = MarkerController::getSectionMarkers(session.getEdit());
        }

        const auto flag = MarkerController::add(session.getEdit(), "Guitar comes in", 10.0, 0.0,
                                                MarkerController::Kind::flag);
        MarkerController::add(session.getEdit(), "Fill", 24.0, 0.0, MarkerController::Kind::flag);

        const std::array<juce::uint32, 3> colours {
            laf.daw().cycle, laf.daw().record, laf.daw().track_midi
        };

        for (std::size_t i = 0; i < markers.size() && i < 3; ++i) {
            MarkerController::setColor(session.getEdit(), markers[i].markerId, colours[i]);
            MarkerController::setNotes(session.getEdit(), markers[i].markerId,
                                       i == 0 ? "Opening ambience\nNo drums" : "Section note");
        }

        if (! markers.empty() && arrangeView != nullptr) {
            arrangeView->setSelectedMarkerIdForTest(flag.markerId);
            arrangeView->refreshFromEdit();
        }
    } else if (mode == "sections") {
        // Arrangement sections with the second one selected, as a click selects it.
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        auto& edit = session.getEdit();
        MarkerController::setGlobalTracksVisible(edit, true);

        while (MarkerController::getMarkers(edit).size() < 3)
            MarkerController::appendSection(edit);

        const auto markers = MarkerController::getMarkers(edit);
        const std::array<juce::uint32, 3> colours {
            laf.daw().cycle, laf.daw().record, laf.daw().track_midi
        };

        for (std::size_t i = 0; i < markers.size() && i < 3; ++i)
            MarkerController::setColor(edit, markers[i].markerId, colours[i]);

        if (markers.size() >= 2 && arrangeView != nullptr) {
            arrangeView->refreshFromEdit();
            arrangeView->setSelectedSectionIdForTest(markers[1].markerId);
        }
    } else if (mode == "comments") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        screenshotReviewCommentsShown = true;
        applyReviewCommentsShown();

        auto& edit = session.getEdit();
        const auto commentsPath = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                      .getChildFile("KantusScreenshots")
                                      .getChildFile("comments.jsonl");
        commentsPath.getParentDirectory().createDirectory();
        commentsPath.deleteFile();
        CommentStore::setOverridePathForTests(commentsPath);

        CommentStore store(edit, commentsPath);

        CommentStore::Anchor timeline;
        timeline.kind = "timeline";
        timeline.startBeat = 1.0;
        timeline.endBeat = 5.0;
        const auto firstId = store.add("Leave the count-in breathy here.", "Owner", timeline);
        store.reply(firstId, "Owner", "Agreed, keep the room sound.");

        te::Clip* demoClip = nullptr;
        te::AudioTrack* demoTrack = nullptr;

        for (auto* track : te::getAudioTracks(edit)) {
            if (! track->getClips().isEmpty()) {
                demoTrack = track;
                demoClip = track->getClips().getFirst();
                break;
            }
        }

        if (demoClip != nullptr && demoTrack != nullptr) {
            CommentStore::Anchor clipAnchor;
            clipAnchor.kind = "clip";
            clipAnchor.trackId = demoTrack->itemID.toString();
            clipAnchor.clipId = demoClip->itemID.toString();
            clipAnchor.startBeat = edit.tempoSequence.toBeats(demoClip->getPosition().getStart()).inBeats();
            clipAnchor.endBeat = edit.tempoSequence.toBeats(demoClip->getPosition().getEnd()).inBeats();
            store.add("Tighten the comp here.", "Owner", clipAnchor);
        }

        CommentStore::Anchor resolvedAnchor;
        resolvedAnchor.kind = "timeline";
        resolvedAnchor.startBeat = 14.0;
        resolvedAnchor.endBeat = 18.0;
        const auto resolvedId = store.add("Old take kept for reference.", "Owner", resolvedAnchor);
        store.resolve(resolvedId);

        if (arrangeView != nullptr)
            arrangeView->refreshComments();

        if (rightPane != nullptr) {
            rightPane->openPane(RightPaneHost::Pane::notes);

            if (auto* notes = rightPane->getNotesPane()) {
                notes->setFilter(NotesPaneComponent::Filter::all);
                notes->refresh();
                notes->selectCommentById(firstId);
            }
        }
    } else if (mode == "punch") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);

        auto& edit = session.getEdit();
        auto& transport = edit.getTransport();
        const auto cycleStart = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(4.0));
        const auto cycleEnd = edit.tempoSequence.toTime(te::BeatPosition::fromBeats(12.0));
        transport.setLoopRange({ cycleStart, cycleEnd });
        transport.looping = true;

        PunchController::setRange(edit, nullptr, 8.0, 16.0);
        PunchController::setEnabled(edit, nullptr, true);
        PunchController::setAllowQuickPunchIn(edit, nullptr, true);

        if (arrangeView != nullptr)
            arrangeView->refreshFromEdit();

        if (rightPane != nullptr)
            rightPane->closePane();
    } else if (mode == "automation") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);

        auto& edit = session.getEdit();
        AutomationController automation(edit);

        if (auto* first = getTrackAt(0)) {
            automation.setTrackMode(*first, AutomationController::Mode::touch);
            if (auto* volume = first->getVolumePlugin()) {
                if (volume->volParam != nullptr) {
                    automation.clear(*volume->volParam);
                    automation.addPoint(*volume->volParam, 0.0, 0.72f);
                    automation.addPoint(*volume->volParam, 4.0, 0.62f);
                    automation.addPoint(*volume->volParam, 8.0, 0.80f);
                    automation.addPoint(*volume->volParam, 12.0, 0.58f);
                }
            }
        }

        if (auto* second = getTrackAt(1)) {
            automation.setTrackMode(*second, AutomationController::Mode::latch);
            if (auto* volume = second->getVolumePlugin()) {
                if (volume->volParam != nullptr) {
                    automation.clear(*volume->volParam);
                    automation.addPoint(*volume->volParam, 0.0, 0.52f);
                    automation.addPoint(*volume->volParam, 6.0, 0.74f);
                    automation.addPoint(*volume->volParam, 10.0, 0.66f);
                }
                if (volume->panParam != nullptr)
                    automation.setActiveAutomationParameter(*second, volume->panParam->paramID);
            }
        }

        if (auto* third = getTrackAt(2))
            automation.setTrackMode(*third, AutomationController::Mode::off);

        if (arrangeView != nullptr) {
            arrangeView->setAutomationVisible(true);
            arrangeView->setAutomationScope(ArrangeTimelineComponent::AutomationScope::track);
            arrangeView->refreshFromEdit();
        }
    } else if (mode == "snapshots") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = true;
        activeBottomTab = BottomTab::mixer;
        selectTrack(0);

        auto& edit = session.getEdit();
        MixSnapshotController snapshots(edit);
        snapshots.save("A", -14.0);
        snapshots.recall("A");

        if (auto* first = getTrackAt(0)) {
            if (auto* volume = first->getVolumePlugin()) {
                if (volume->volParam != nullptr)
                    session.getProjectController().setTrackVolumeNormalized(*first, 0.62f);
            }
        }

        snapshots.save("B", -17.0);
        snapshots.toggleAb("A", "B", true);

        controlBarConfig.setEnabled("snapshots", true);
        ControlBarModel::StateStore::write(edit.state, controlBarConfig);
        updateSnapshotPill();
        resized();
        repaint();
    } else if (mode == "library") {
        showLibrary = true;
        showInspector = true;
        showBottomPane = false;
        selectTrack(1);
        setLibraryViewForTest("Instruments");
        updatePaneButtonStates();
    } else if (mode == "library-sf2") {
        showLibrary = true;
        showInspector = true;
        showBottomPane = false;
        selectTrack(1);
        updatePaneButtonStates();
        for (const auto& row : libraryRows) {
            if (row.filePath.endsWithIgnoreCase(".sf2") && juce::File(row.filePath).existsAsFile()) {
                openLibrarySf2Browser(juce::File(row.filePath), row.name, nullptr);
                break;
            }
        }
    } else if (mode == "smart-controls") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);

        if (rightPane != nullptr)
            rightPane->openPane(RightPaneHost::Pane::smartControls);
    } else if (mode == "lists" || mode.startsWith("lists-")) {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;

        auto& edit = session.getEdit();
        TempoMapController map(edit);

        if (mode == "lists-tempo" || mode == "lists-signature")
            MarkerController::setGlobalTracksVisible(edit, true);

        if (map.getNumTempoPoints() == 1) {
            map.setTempoAtBeat(16.0, 126.0);
            map.setTempoAtBeat(32.0, 118.0);
        }

        if (map.getNumSignaturePoints() == 1) {
            const double bar9 = map.getBeatForBarNumber(9);
            map.setSignatureAtBeat(bar9, 3, 4);
            // Five 3/4 bars later the 4/4 returns on a bar line.
            map.setSignatureAtBeat(map.getBeatForBarNumber(14), 4, 4);
        }

        if (MarkerController::getMarkers(edit).empty()) {
            MarkerController::add(edit, "Intro", 0.0);
            MarkerController::add(edit, "Verse", 16.0);
            MarkerController::add(edit, "Chorus", 32.0);
        }

        selectTrack(1);

        te::EditItemID demoMidiClip;

        if (arrangeView != nullptr) {
            for (auto* track : te::getAudioTracks(edit)) {
                for (auto* clip : track->getClips()) {
                    if (dynamic_cast<te::MidiClip*>(clip) != nullptr) {
                        demoMidiClip = clip->itemID;
                        break;
                    }
                }
            }

            arrangeView->refreshFromEdit();
        }

        if (rightPane != nullptr) {
            rightPane->openPane(RightPaneHost::Pane::lists);
            if (mode == "lists-marker")
                rightPane->showListTab(1);
            else if (mode == "lists-tempo")
                rightPane->showListTab(2);
            else if (mode == "lists-signature")
                rightPane->showListTab(3);
            else if (mode == "lists-regions") {
                rightPane->showListTab(0);
                rightPane->showListRegions();
            } else if (demoMidiClip.isValid())
                rightPane->showListEventsForClip(demoMidiClip);
        }
    } else if (mode == "markers") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        auto& edit = session.getEdit();
        if (MarkerController::getMarkers(edit).empty()) {
            MarkerController::add(edit, "Intro", 0.0);
            MarkerController::add(edit, "Verse", 16.0);
            MarkerController::add(edit, "Chorus", 32.0);
        }
        if (arrangeView != nullptr)
            arrangeView->refreshFromEdit();
        if (rightPane != nullptr)
            rightPane->openPane(RightPaneHost::Pane::lists);
        if (rightPane != nullptr)
            rightPane->showListTab(1);
    } else if (mode == "chords") {
        // Screenshot demo: the chord lane above the tracks.
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);

        auto& edit = session.getEdit();
        MarkerController::setGlobalTracksVisible(edit, true);
        if (ChordController::getChords(edit).empty()) {
            ChordController::addChord(edit, "Am", 0.0, 4.0);
            ChordController::addChord(edit, "F", 4.0, 4.0);
            ChordController::addChord(edit, "C", 8.0, 4.0);
            ChordController::addChord(edit, "G", 12.0, 4.0);
        }
        session.notifySessionMutated();

        if (arrangeView != nullptr)
            arrangeView->refreshFromEdit();
    } else if (mode == "library-empty") {
        showLibrary = true;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        setLibraryViewForTest("All");
        librarySearch.setText("no such patch");
        updateLibraryFilter();
    } else if (mode == "focus") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        debugFocusRing = true;
    } else if (mode == "tooltip") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        debugTooltip = true;
    } else if (mode == "customize" || mode.startsWith("lcd-") || mode == "controlbar-all") {
        // Control bar demos: the Customize dialog, each LCD display mode, every item enabled.
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        auto config = mode == "controlbar-all" ? ControlBarModel::Config::allEnabled()
                                               : ControlBarModel::Config::defaults();
        if (mode == "lcd-beatstime")
            config.lcdMode = ControlBarModel::LcdMode::beatsAndTime;
        else if (mode == "lcd-beats")
            config.lcdMode = ControlBarModel::LcdMode::beats;
        else if (mode == "lcd-time")
            config.lcdMode = ControlBarModel::LcdMode::time;
        else if (mode == "lcd-custom")
            config.lcdMode = ControlBarModel::LcdMode::custom;
        controlBarConfig = config;
        if (mode == "customize") {
            settingsPreview = std::make_unique<CustomizeControlBarComponent>(laf, controlBarConfig,
                                                                             [](const ControlBarModel::Config&) {});
            addAndMakeVisible(*settingsPreview);
        }
    } else if (mode == "settings") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        settingsPreview = std::make_unique<SettingsPanelComponent>(session.getJuceDeviceManager(), laf);
        addAndMakeVisible(*settingsPreview);
    } else if (mode == "empty" || mode == "pianoroll-empty") {
        auto& edit = session.getEdit();
        juce::Array<te::Track*> toDelete;
        for (auto* track : te::getAllTracks(edit)) {
            if (track != nullptr && !te::TrackList::isFixedTrack(track->state))
                toDelete.add(track);
        }
        for (int i = toDelete.size() - 1; i >= 0; --i)
            edit.deleteTrack(toDelete.getUnchecked(i));

        showLibrary = false;
        showInspector = true;
        showBottomPane = (mode == "pianoroll-empty");
        activeBottomTab = BottomTab::editor;
        selectedTrackIndex = 0;
        refreshAfterCommand();
    } else if (mode == "menu") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        setMenuPreviewForScreenshot("File");
    } else if (mode == "cycle") {
        auto args = std::make_unique<juce::DynamicObject>();
        args->setProperty("startBeat", 0.0);
        args->setProperty("endBeat", 16.0);
        args->setProperty("enabled", true);
        CycleController::applyCommand(session, "kantus.cycle.setRange", juce::var(args.release()));
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
    } else if (mode == "takes" || mode == "takes-expanded" || mode == "takes-menu") {
        auto& edit = session.getEdit();
        auto& pc = session.getProjectController();
        te::AudioTrack* audTrack = nullptr;
        te::AudioTrack* midiTrack = nullptr;
        for (auto* tr : te::getAudioTracks(edit)) {
            if (tr == nullptr || ProjectController::isAuxBusTrack(*tr))
                continue;
            if (ProjectController::isMidiTrack(*tr) && midiTrack == nullptr)
                midiTrack = tr;
            else if (!ProjectController::isMidiTrack(*tr) && audTrack == nullptr)
                audTrack = tr;
        }
        if (audTrack == nullptr)
            audTrack = pc.addAudioTrack("Audio 1 - Vocals");
        if (midiTrack == nullptr)
            midiTrack = pc.addMidiTrack("MIDI 2 - Synth");

        auto clearTrackClips = [](te::AudioTrack* tr) {
            if (tr == nullptr)
                return;
            juce::Array<te::Clip::Ptr> toRemove;
            for (auto* c : tr->getClips()) {
                if (c != nullptr)
                    toRemove.add(te::Clip::Ptr(c));
            }
            for (auto& c : toRemove)
                c->removeFromParent();
        };
        clearTrackClips(audTrack);
        clearTrackClips(midiTrack);

        const auto tempDir = makeScreenshotTempDir("takes");
        bool takeWavsReady = false;

        juce::String f1;
        if (audTrack != nullptr) {
            const juce::File w1 = tempDir.getChildFile("Take1.wav");
            const juce::File w2 = tempDir.getChildFile("Take2.wav");
            const juce::File w3 = tempDir.getChildFile("Take3.wav");
            const juce::File w4 = tempDir.getChildFile("Chorus1.wav");
            const juce::File w5 = tempDir.getChildFile("Chorus2.wav");
            takeWavsReady = writeScreenshotSineWav(w1, 220.0f, 8.0)
                            && writeScreenshotSineWav(w2, 330.0f, 8.0)
                            && writeScreenshotSineWav(w3, 440.0f, 8.0)
                            && writeScreenshotSineWav(w4, 293.0f, 4.0)
                            && writeScreenshotSineWav(w5, 523.0f, 4.0)
                            && w1.existsAsFile() && w2.existsAsFile() && w3.existsAsFile()
                            && w4.existsAsFile() && w5.existsAsFile();

            f1 = pc.addTakeToRegionFolder(*audTrack, {}, { "Take 1", w1, {}, 0, 0.0, 16.0 },
                                          ProjectController::TakeFolderKind::audio);
            pc.addTakeToRegionFolder(*audTrack, f1, { "Take 2", w2, {}, 0, 0.0, 16.0 },
                                     ProjectController::TakeFolderKind::audio);
            pc.addTakeToRegionFolder(*audTrack, f1, { "Take 3", w3, {}, 0, 0.0, 16.0 },
                                     ProjectController::TakeFolderKind::audio);

            if (mode == "takes-menu") {
                pc.selectActiveTake(*audTrack, f1, 1);
            } else {
                pc.applyQuickSwipeComp(*audTrack, f1, 0, 0.0, 6.0);
                pc.applyQuickSwipeComp(*audTrack, f1, 1, 6.0, 12.0);
                pc.applyQuickSwipeComp(*audTrack, f1, 2, 12.0, 16.0);
            }
            if (mode == "takes-expanded")
                pc.setTakeFolderExpanded(*audTrack, f1, true);

            const juce::String f2 = pc.addTakeToRegionFolder(*audTrack, {}, { "Take 1", w4, {}, 0, 20.0, 8.0 },
                                                             ProjectController::TakeFolderKind::audio);
            pc.addTakeToRegionFolder(*audTrack, f2, { "Take 2", w5, {}, 0, 20.0, 8.0 },
                                     ProjectController::TakeFolderKind::audio);
        }

        if (midiTrack != nullptr) {
            auto makePhrase = [](std::initializer_list<int> pitches) {
                te::MidiList ml;
                double beat = 0.5;
                for (int p : pitches) {
                    ml.addNote(p, te::BeatPosition::fromBeats(beat),
                               te::BeatDuration::fromBeats(1.25), 100, 0, nullptr);
                    beat += 2.0;
                }
                return ml.state.createCopy();
            };
            const juce::String mf = pc.addTakeToRegionFolder(
                *midiTrack, {}, { "Take 1", {}, makePhrase({ 60, 64, 67, 72, 71, 67, 64, 60 }), 8, 0.0, 16.0 },
                ProjectController::TakeFolderKind::midi);
            pc.addTakeToRegionFolder(
                *midiTrack, mf, { "Take 2", {}, makePhrase({ 62, 65, 69, 74, 72, 69, 65, 62 }), 8, 0.0, 16.0 },
                ProjectController::TakeFolderKind::midi);
            pc.addTakeToRegionFolder(
                *midiTrack, mf, { "Take 3", {}, makePhrase({ 64, 67, 71, 76, 74, 71, 67, 64 }), 8, 0.0, 16.0 },
                ProjectController::TakeFolderKind::midi);
            pc.selectActiveTake(*midiTrack, mf, 1);
        }

        auto cycleArgs = std::make_unique<juce::DynamicObject>();
        cycleArgs->setProperty("startBeat", 0.0);
        cycleArgs->setProperty("endBeat", 16.0);
        cycleArgs->setProperty("enabled", true);
        CycleController::applyCommand(session, "kantus.cycle.setRange", juce::var(cycleArgs.release()));

        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        refreshAfterCommand();
        if (arrangeView != nullptr) {
            if (takeWavsReady)
                arrangeView->prewarmTakeThumbnailsSync();
            arrangeView->setSelectedTakeFolderId(audTrack != nullptr ? audTrack->itemID : te::EditItemID{}, f1);
            if (mode == "takes-menu" && audTrack != nullptr && f1.isNotEmpty())
                arrangeView->setTakeMenuPreviewFolderId(audTrack->itemID, f1);
            else
                arrangeView->setTakeMenuPreviewFolderId({}, {});
        }
    } else if (mode == "region" || mode == "region-midi") {
        // Region inspector card: an audio region with gain and fades, or the
        // demo MIDI region where the card shows the MIDI state.
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);

        if (mode == "region") {
            const auto dir = makeScreenshotTempDir("region");
            // The import copies by file name into the shared project audio folder, so a fixed
            // name collides between runs and the clip can be skipped. One name per run keeps
            // the import deterministic (plan 22 item 2H-M01).
            const auto wav = dir.getChildFile("Vocal Take "
                                              + dir.getParentDirectory().getFileName() + ".wav");
            const bool wavReady = writeScreenshotSineWav(wav, 196.0f, 8.0);

            if (wavReady) {
                if (auto* track = getTrackAt(0)) {
                    if (auto* clip = session.getProjectController().importAudioFile(*track, wav, 0.0)) {
                        clip->setName("Vocal Take 3");

                        if (auto* audio = dynamic_cast<te::AudioClipBase*>(clip)) {
                            session.getProjectController().setClipFades(*audio, 0.18, 0.6);

                            // The import copies the file, so the thumbnail is filled from the
                            // clip's own source before the capture (plan 22 item 2H-M01).
                            if (arrangeView != nullptr)
                                arrangeView->prewarmClipThumbnailSync(audio->getAudioFile().getFile());
                        }

                        if (arrangeView != nullptr) {
                            arrangeView->selectSingleClip(clip->itemID);
                            arrangeView->repaint();
                        }
                    }
                }
            }
        } else if (arrangeView != nullptr) {
            // Select the MIDI track the same way a click on its header does, then the region.
            const auto tracks = te::getAudioTracks(session.getEdit());
            if (tracks.size() > 1) {
                selectTrack(1);

                if (auto* track = getTrackAt(1)) {
                    const auto& clips = track->getClips();
                    if (!clips.isEmpty())
                        arrangeView->selectSingleClip(clips.getFirst()->itemID);
                }
            }
        }
    } else if (mode == "tools") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);

        if (arrangeView != nullptr) {
            arrangeView->setPrimaryTool(ArrangeTool::pencil);
            arrangeView->setSecondaryTool(ArrangeTool::scissors);
        }
    } else if (mode == "headers") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;

        auto tracks = te::getAudioTracks(session.getEdit());

        if (! tracks.isEmpty()) {
            session.getProjectController().setTrackColour(*tracks[0], 0xff3366aau);

            if (tracks.size() > 1) {
                session.getProjectController().setTrackProtected(*tracks[1], true);
                session.getProjectController().setTrackPowered(*tracks[2 < tracks.size() ? 2 : 1], false);
            }

            selectTrack(0);
        }

        if (arrangeView != nullptr)
            arrangeView->refreshFromEdit();
    } else if (mode == "library-v2") {
        ensureLibraryRowsLoaded();
        showLibrary = true;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        librarySearch.clear();
        // With Link to Selection on, opening the browser lands on the selected track's view.
        updateLibraryViewForSelection();
        arrangeView->refreshFromEdit();
    } else if (mode == "history") {
        // Screenshot demo: three named tempo edits give the Undo History steps to list. The
        // screenshot path captures only this component, so the list is drawn as a panel, the
        // same way as the Bounce dialog.
        TempoMapController map(session.getEdit());
        map.setTempoAtBeat(static_cast<double>(map.getBeatForBarNumber(5)), 100.0);
        map.setTempoAtBeat(static_cast<double>(map.getBeatForBarNumber(9)), 128.0);
        map.setTempoAtBeat(static_cast<double>(map.getBeatForBarNumber(13)), 92.0);
        session.notifySessionMutated();

        if (arrangeView != nullptr)
            arrangeView->refreshFromEdit();

        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        settingsPreview = std::make_unique<UndoHistoryWindow>(session.getEdit(), laf);
        addAndMakeVisible(*settingsPreview);
    } else if (mode == "bounce") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        settingsPreview = std::make_unique<BounceDialog>(
            laf, true, [](const ExportSettings&, bool) {});
        addAndMakeVisible(*settingsPreview);
    } else if (mode == "komites-jam") {
        // Screenshot demo: Vocal monitoring Input 1, one bass player, Jam on with 90 s of
        // synthetic history, and the Jam tab open.
        auto& edit = session.getEdit();
        auto& pc = session.getProjectController();
        auto* service = session.getKomitesService();
        auto* controller = session.getKomitesController();

        if (service != nullptr) {
            komites::KomitesEngineService::Status status;
            status.state = komites::KomitesEngineService::State::ready;
            status.p95FrameMs = 29.0f;
            service->setStatusOverrideForScreenshot(status);
        }

        const auto starterTracks = te::getAudioTracks(edit);

        for (auto* track : starterTracks)
            if (track != nullptr)
                pc.deleteTrack(*track);

        if (auto* vocal = pc.addAudioTrack("Vocal")) {
            ProjectController::seedTrackInput(*vocal, { 0, false });
            pc.setTrackMonitoring(*vocal, true);
        }

        te::AudioTrack* player = controller != nullptr ? controller->createPlayer("bass_slap") : nullptr;

        if (player != nullptr && controller != nullptr) {
            if (service != nullptr)
                service->setLiveStateOverrideForScreenshot(
                    player->itemID.toString(),
                    komites::KomitesEngineService::PlayerLiveState::live);

            constexpr double rate = 48000.0;
            const int samples = static_cast<int>(std::lround(90.0 * rate));
            juce::AudioBuffer<float> input(2, samples);
            juce::AudioBuffer<float> output(2, samples);

            for (int i = 0; i < samples; ++i) {
                const double t = static_cast<double>(i) / rate;
                // A jam as it sounds: sung phrases of about 6 s with breaths between them, and
                // a bass that answers each phrase a beat late and rests when the voice does.
                const double phrase = std::fmod(t, 8.0);
                const float singing = phrase < 6.0 ? static_cast<float>(std::sin(juce::MathConstants<double>::pi * phrase / 6.0)) : 0.0f;
                const float notes = 0.6f + 0.4f * static_cast<float>(std::abs(std::sin(t * 2.3)));
                const float vocal = 0.35f * singing * notes * static_cast<float>(
                    std::sin(juce::MathConstants<double>::twoPi * 196.0 * t)
                    + 0.35 * std::sin(juce::MathConstants<double>::twoPi * 392.0 * t));
                const double answer = std::fmod(t + 7.5, 8.0);
                const float playing = answer < 6.5 ? 1.0f : 0.05f;
                const float pluck = static_cast<float>(std::exp(-3.0 * std::fmod(t, 0.5)));
                const float bass = 0.32f * playing * (0.35f + 0.65f * pluck)
                                   * static_cast<float>(std::sin(juce::MathConstants<double>::twoPi * 82.4 * t));

                input.setSample(0, i, 0.55f * vocal);
                input.setSample(1, i, 0.55f * vocal);
                output.setSample(0, i, 0.70f * bass);
                output.setSample(1, i, 0.70f * bass);
            }

            controller->injectJamHistoryForTesting(*player, input, output, rate);

            if (service != nullptr)
                service->setJam(true);

            selectTrack(te::getAudioTracks(edit).indexOf(player));
            openJamImpl(player);

            if (dockedJamView != nullptr) {
                dockedJamView->refreshForTesting();
                const juce::ScopedValueSetter<bool> showBar(headlessDialogMode, false);
                updateKeepBar();
            }
        }

        if (arrangeView != nullptr)
            arrangeView->refreshFromEdit();

        showLibrary = false;
        showInspector = true;
        showBottomPane = true;
        lastKomitesPillText.clear();
        lastKomitesPillTone = -1;
        updateKomitesPill();
    } else if (mode == "komites" || mode == "komites-all-settings" || mode == "komites-frozen") {
        // Screenshot demo: three ordinary tracks with short regions, two players, the bass
        // player's dock tab open and the pill reporting a ready engine.
        auto& edit = session.getEdit();
        auto& pc = session.getProjectController();
        auto* service = session.getKomitesService();
        auto* controller = session.getKomitesController();

        if (service != nullptr) {
            komites::KomitesEngineService::Status status;
            status.state = komites::KomitesEngineService::State::ready;
            status.p95FrameMs = 29.0f;
            service->setStatusOverrideForScreenshot(status);
        }

        const auto starterTracks = te::getAudioTracks(edit);

        for (auto* track : starterTracks)
            if (track != nullptr)
                pc.deleteTrack(*track);

        const auto audioDir = makeScreenshotTempDir("komites-audio");
        const char* names[] { "Drums", "Keys", "Vocal" };
        const float freqs[] { 82.0f, 293.0f, 440.0f };

        for (int i = 0; i < 3; ++i) {
            if (auto* track = pc.addAudioTrack(names[i])) {
                const auto wav = audioDir.getChildFile(juce::String(names[i]) + " "
                                                       + audioDir.getParentDirectory().getFileName()
                                                       + ".wav");
                if (writeScreenshotSineWav(wav, freqs[i], 3.0))
                    if (auto* clip = pc.importAudioFile(*track, wav, 0.0))
                        clip->setName(names[i]);
            }
        }

        te::AudioTrack* bass = controller != nullptr ? controller->createPlayer("bass_slap") : nullptr;

        if (controller != nullptr)
            if (auto* preset = komites::KomitesPresets::firstForRole("other"))
                controller->createPlayer(preset->id);

        if (bass != nullptr) {
            pc.setTrackMonitoring(*bass, true);

            // L4: three sections, the bass resting in the Intro and walking in the Verse, a clip
            // it should sound like (under a fixed folder, so the name on screen never changes),
            // and the playhead inside the Verse.
            for (int i = 0; i < 3; ++i)
                MarkerController::appendSection(edit);

            MarkerController::setGlobalTracksVisible(edit, true);

            if (auto state = controller->getState(*bass)) {
                const auto markers = MarkerController::getMarkers(edit);

                for (const auto& marker : markers) {
                    komites::KomitesController::SectionStyle section;
                    section.markerId = marker.markerId;
                    section.tacet = marker.name == "Intro";
                    section.styleText = marker.name == "Verse" ? juce::String("walking upright bass, warm")
                                                               : juce::String();

                    if (section.tacet || section.styleText.isNotEmpty())
                        state->sections.add(section);
                }

                const auto clipDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                         .getChildFile("KantusScreenshotFixtures")
                                         .getChildFile("komites");
                clipDir.createDirectory();
                const auto clipWav = clipDir.getChildFile("Funk bass groove.wav");

                if (clipWav.existsAsFile() || writeScreenshotSineWav(clipWav, 110.0f, 4.0)) {
                    state->styleClip = clipWav.getFullPathName();
                    state->clipWeight = 0.35f;
                }

                controller->setState(*bass, *state);
            }

            // Three takes in the Verse, the newest one in use.
            juce::String folderId;
            for (int i = 0; i < 3; ++i) {
                const auto wav = audioDir.getChildFile("Bass take " + juce::String(i + 1) + ".wav");
                if (writeScreenshotSineWav(wav, 65.0f + 8.0f * static_cast<float>(i), 16.0)) {
                    ProjectController::TakeInfo take { "Take " + juce::String(i + 1), wav, {}, 0, 32.0, 32.0, {} };
                    folderId = pc.addTakeToRegionFolder(*bass, folderId, take, ProjectController::TakeFolderKind::audio, true, true);
                }
            }

            session.setPositionBeats(4.0 * 10.0);

            // L5: the bass frozen, so the badge reads Frozen and Live is off.
            if (mode == "komites-frozen") {
                auto args = juce::var(new juce::DynamicObject());
                args.getDynamicObject()->setProperty("trackId", bass->itemID.toString());
                args.getDynamicObject()->setProperty("on", true);
                controller->applyCommand("live.freeze", args);
            }

            if (service != nullptr)
                service->setLiveStateOverrideForScreenshot(
                    bass->itemID.toString(),
                    komites::KomitesEngineService::PlayerLiveState::live);

            selectTrack(te::getAudioTracks(edit).indexOf(bass));
            openKomitesPlayerEditorImpl(*bass);

            if (dockedKomitesPlayerView != nullptr) {
                dockedKomitesPlayerView->setAllSettingsOpen(mode == "komites-all-settings");
                dockedKomitesPlayerView->refreshForTesting();
            }
        }

        if (arrangeView != nullptr)
            arrangeView->refreshFromEdit();

        showLibrary = false;
        showInspector = true;
        showBottomPane = true;
        lastKomitesPillText.clear();
        lastKomitesPillTone = -1;
        updateKomitesPill();
    } else if (mode == "section-band") {
        // Screenshot demo: two Komites players, three named sections with chords in the
        // Chorus, bass rest and style in the Intro, drums High in the Verse, Sections tab open
        // on the Chorus.
        auto& edit = session.getEdit();
        auto& pc = session.getProjectController();
        auto* service = session.getKomitesService();
        auto* controller = session.getKomitesController();

        if (service != nullptr) {
            komites::KomitesEngineService::Status status;
            status.state = komites::KomitesEngineService::State::ready;
            status.p95FrameMs = 29.0f;
            service->setStatusOverrideForScreenshot(status);
        }

        const auto starterTracks = te::getAudioTracks(edit);
        for (auto* track : starterTracks)
            if (track != nullptr)
                pc.deleteTrack(*track);

        const auto audioDir = makeScreenshotTempDir("section-band-audio");
        const char* names[] { "Drums", "Keys", "Vocal" };
        const float freqs[] { 82.0f, 293.0f, 440.0f };

        for (int i = 0; i < 3; ++i) {
            if (auto* track = pc.addAudioTrack(names[i])) {
                const auto wav = audioDir.getChildFile(juce::String(names[i]) + " "
                                                       + audioDir.getParentDirectory().getFileName()
                                                       + ".wav");
                if (writeScreenshotSineWav(wav, freqs[i], 3.0))
                    if (auto* clip = pc.importAudioFile(*track, wav, 0.0))
                        clip->setName(names[i]);
            }
        }

        te::AudioTrack* bass = controller != nullptr ? controller->createPlayer("bass_slap") : nullptr;
        te::AudioTrack* drums = controller != nullptr ? controller->createPlayer("drums_funk") : nullptr;

        for (const auto& leftover : MarkerController::getMarkers(edit))
            MarkerController::remove(edit, leftover.markerId);

        const auto introMarker = MarkerController::add(edit, "Intro", 0.0, 16.0);
        const auto verseMarker = MarkerController::add(edit, "Verse", 16.0, 32.0);
        const auto chorusMarker = MarkerController::add(edit, "Chorus", 48.0, 32.0);

        MarkerController::setGlobalTracksVisible(edit, true);

        if (chorusMarker.ok) {
            ChordController::addChord(edit, "Am", 48.0, 8.0);
            ChordController::addChord(edit, "F", 56.0, 8.0);
            ChordController::addChord(edit, "C", 64.0, 8.0);
            ChordController::addChord(edit, "G", 72.0, 8.0);
        }

        if (bass != nullptr) {
            pc.setTrackMonitoring(*bass, true);

            if (auto state = controller->getState(*bass)) {
                if (introMarker.ok) {
                    komites::KomitesController::SectionStyle section;
                    section.markerId = introMarker.markerId;
                    section.styleText = "half-time, sparse, soft";
                    section.tacet = true;
                    state->sections.add(section);
                }

                controller->setState(*bass, *state, komites::KomitesController::Undo::newStep,
                                     "Screenshot");
            }
        }

        if (drums != nullptr) {
            pc.setTrackMonitoring(*drums, true);

            if (auto state = controller->getState(*drums)) {
                if (verseMarker.ok) {
                    komites::KomitesController::SectionStyle section;
                    section.markerId = verseMarker.markerId;
                    section.energy = 2;
                    state->sections.add(section);
                }

                controller->setState(*drums, *state, komites::KomitesController::Undo::newStep,
                                     "Screenshot");
            }
        }

        session.setPositionBeats(52.0);

        if (arrangeView != nullptr)
            arrangeView->refreshFromEdit();

        openSectionsTab(chorusMarker.ok ? chorusMarker.markerId : 0);

        if (dockedSectionBandView != nullptr)
            dockedSectionBandView->refreshForTesting();

        if (arrangeView != nullptr && chorusMarker.ok)
            arrangeView->selectSection(chorusMarker.markerId);

        showLibrary = false;
        showInspector = true;
        showBottomPane = true;
        lastKomitesPillText.clear();
        lastKomitesPillTone = -1;
        updateKomitesPill();
    } else if (mode == "komites-states") {
        // Screenshot demo: one player per header state, plus the late-frame pill.
        auto& edit = session.getEdit();
        auto& pc = session.getProjectController();
        auto* service = session.getKomitesService();
        auto* controller = session.getKomitesController();

        if (service != nullptr) {
            komites::KomitesEngineService::Status status;
            status.state = komites::KomitesEngineService::State::ready;
            status.p95FrameMs = 29.0f;
            status.lateFrames = 3;
            service->setStatusOverrideForScreenshot(status);
        }

        const auto starterTracks = te::getAudioTracks(edit);

        for (auto* track : starterTracks)
            if (track != nullptr)
                pc.deleteTrack(*track);

        auto* waiting = controller != nullptr ? controller->createPlayer("bass_slap") : nullptr;
        auto* falling = controller != nullptr ? controller->createPlayer("keys_rhodes") : nullptr;
        auto* capturing = controller != nullptr ? controller->createPlayer("drums_funk") : nullptr;
        auto* playsTakes = controller != nullptr ? controller->createPlayer("gtr_funk") : nullptr;

        if (service != nullptr) {
            if (waiting != nullptr)
                service->setLiveStateOverrideForScreenshot(
                    waiting->itemID.toString(),
                    komites::KomitesEngineService::PlayerLiveState::waiting);
            if (falling != nullptr)
                service->setLiveStateOverrideForScreenshot(
                    falling->itemID.toString(),
                    komites::KomitesEngineService::PlayerLiveState::live);
            if (capturing != nullptr)
                service->setLiveStateOverrideForScreenshot(
                    capturing->itemID.toString(),
                    komites::KomitesEngineService::PlayerLiveState::live);
            if (playsTakes != nullptr)
                service->setLiveStateOverrideForScreenshot(
                    playsTakes->itemID.toString(),
                    komites::KomitesEngineService::PlayerLiveState::off);
        }

        if (capturing != nullptr)
            pc.setTrackArmed(*capturing, true);

        if (playsTakes != nullptr) {
            const auto takesDir = makeScreenshotTempDir("komites-takes");
            const auto w1 = takesDir.getChildFile("Kept 1 " + takesDir.getParentDirectory().getFileName() + ".wav");
            const auto w2 = takesDir.getChildFile("Kept 2 " + takesDir.getParentDirectory().getFileName() + ".wav");

            if (writeScreenshotSineWav(w1, 196.0f, 4.0) && writeScreenshotSineWav(w2, 247.0f, 4.0)) {
                const auto folder = pc.addTakeToRegionFolder(*playsTakes, {},
                                                            { "Take 1", w1, {}, 0, 0.0, 8.0 },
                                                            ProjectController::TakeFolderKind::audio);
                pc.addTakeToRegionFolder(*playsTakes, folder,
                                         { "Take 2", w2, {}, 0, 0.0, 8.0 },
                                         ProjectController::TakeFolderKind::audio);
            }
        }

        if (waiting != nullptr)
            selectTrack(te::getAudioTracks(edit).indexOf(waiting));

        if (arrangeView != nullptr)
            arrangeView->refreshFromEdit();

        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        lastKomitesLateFrames = 0;
        lastKomitesLateSampleMs = juce::Time::currentTimeMillis();
        lastKomitesPillText.clear();
        lastKomitesPillTone = -1;
        updateKomitesPill();
    } else if (mode == "komites-settings") {
        // Screenshot demo: the settings page with three paths set to existing temp folders.
        const auto settingsDir = makeScreenshotTempDir("komites-settings");
        const auto settingsFile = settingsDir.getChildFile("KomitesLive.xml");
        komitesScreenshotService = std::make_unique<komites::KomitesEngineService>(
            session.getEngine(), settingsFile);

        // The paths are on screen, so they live under a fixed folder (not the run's unique
        // one): two renders of this view then compare pixel for pixel.
        const auto shownDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                  .getChildFile("KantusScreenshotFixtures")
                                  .getChildFile("komites-settings");
        auto settings = komitesScreenshotService->getSettings();
        settings.portDir = shownDir.getChildFile("MagentaRealtime");
        settings.modelDir = shownDir.getChildFile("Model");
        settings.musicCocaDir = shownDir.getChildFile("MusicCoCa");
        settings.pythonExe = {};
        settings.serverScript = {};
        settings.cacheDir = {};

        for (const auto& folder : { settings.portDir, settings.modelDir, settings.musicCocaDir })
            folder.createDirectory();

        komitesScreenshotService->setSettings(settings);

        auto panel = std::make_unique<komites::KomitesSettingsPanel>(*komitesScreenshotService, laf);
        screenshotOverlaySize = { panel->getWidth(), panel->getHeight() };
        screenshotOverlay = std::move(panel);
        addAndMakeVisible(*screenshotOverlay);

        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
    } else if (mode == "komites-pill") {
        // Screenshot demo: just the control bar with the pill starting at 40%.
        if (auto* service = session.getKomitesService()) {
            komites::KomitesEngineService::Status status;
            status.state = komites::KomitesEngineService::State::starting;
            status.progress = 0.4f;
            service->setStatusOverrideForScreenshot(status);
        }

        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        lastKomitesPillText.clear();
        lastKomitesPillTone = -1;
        updateKomitesPill();
    } else if (mode == "synth-editor") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(1);
        if (auto* track = getTrackAt(1)) {
            auto starter = track->pluginList.findFirstPluginOfType<StarterInstrumentPlugin>();
            if (starter == nullptr) {
                if (auto p = session.getPluginHostManager().insertBuiltInOnTrack(*track, StarterInstrumentPlugin::xmlTypeName, 0))
                    starter = dynamic_cast<StarterInstrumentPlugin*>(p.get());
            }
            if (starter != nullptr) {
                if (auto editor = createBuiltInEditorComponent(*starter, laf)) {
                    screenshotOverlaySize = { editor->getWidth(), editor->getHeight() };
                    screenshotOverlay = std::move(editor);
                    addAndMakeVisible(*screenshotOverlay);
                }
            }
        }
    } else if (mode == "studio-filter") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        if (auto* track = getTrackAt(0)) {
            if (auto p = session.getPluginHostManager().insertBuiltInOnTrack(*track, "kantusStudioFilter")) {
                if (auto editor = createBuiltInEditorComponent(*p, laf)) {
                    screenshotOverlaySize = { editor->getWidth(), editor->getHeight() };
                    screenshotOverlay = std::move(editor);
                    addAndMakeVisible(*screenshotOverlay);
                }
            }
        }
    } else if (mode == "new-tracks") {
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
        NewTracksOptions options;
        options.getKomitesStatus = []() -> KomitesSheetStatus {
            KomitesSheetStatus st;
            st.engine.state = komites::KomitesEngineService::State::ready;
            st.engine.p95FrameMs = 29.0f;
            st.activeVoices = 1;
            st.maxVoices = 2;
            return st;
        };
        auto dlg = std::make_unique<NewTracksDialog>(std::move(options), laf, [](const NewTracksRequest&) {});
        dlg->selectKindForTest(NewTracksRequest::Kind::komitesPlayer);
        dlg->selectKomitesPresetForTest("bass_slap");
        screenshotOverlaySize = { dlg->getWidth(), dlg->getHeight() };
        screenshotOverlay = std::move(dlg);
        addAndMakeVisible(*screenshotOverlay);
    } else if (mode == "generated-audio" || mode == "generated-audio-busy" || mode == "audio-to-midi") {
        // Screenshot demo: the Convert Audio window on a hummed phrase, in either section.
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);

        const auto dir = makeScreenshotTempDir("hum");
        const auto wav = dir.getChildFile("Hum Idea " + dir.getParentDirectory().getFileName() + ".wav");
        if (writeScreenshotHumWav(wav)) {
            if (auto* track = getTrackAt(0)) {
                if (auto* clip = session.getProjectController().importAudioFile(*track, wav, 0.0)) {
                    clip->setName("Hum Idea");
                    const bool asMidi = mode == "audio-to-midi";
                    auto dlg = std::make_unique<RecordingDialog>(
                        session, clip->itemID,
                        asMidi ? RecordingDialog::Section::midi : RecordingDialog::Section::generatedAudio,
                        AudioToMidiMode::melodyMonophonic, laf);
                    if (asMidi)
                        dlg->getMidiPanel()->waitForAnalysis();
                    if (mode == "generated-audio-busy")
                        dlg->getGeneratedPanel().showProgressForScreenshot(0.42);
                    screenshotOverlaySize = { dlg->getWidth(), dlg->getHeight() };
                    screenshotOverlay = std::move(dlg);
                    addAndMakeVisible(*screenshotOverlay);
                }
            }
        }
    } else if (mode == "hum-to-band" || mode == "hum-fine-tune") {
        // Screenshot demo: Song Sketch on a hummed phrase, analysed before capture.
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);

        const auto dir = makeScreenshotTempDir("hum");
        const auto wav = dir.getChildFile("Hum Idea " + dir.getParentDirectory().getFileName() + ".wav");
        if (writeScreenshotHumWav(wav)) {
            if (auto* track = getTrackAt(0)) {
                if (auto* clip = session.getProjectController().importAudioFile(*track, wav, 0.0)) {
                    clip->setName("Hum Idea");
                    auto dlg = std::make_unique<HumToBandDialog>(session, clip->itemID,
                                                                 AudioToMidiMode::melodyMonophonic, laf,
                                                                 std::function<void()> {}, true, false);
                    dlg->startAnalysis();
                    dlg->waitForAnalysis();
                    dlg->pressFeelChipForTest(1);
                    dlg->setFineTuneOpen(mode == "hum-fine-tune");
                    screenshotOverlaySize = { dlg->getWidth(), dlg->getHeight() };
                    screenshotOverlay = std::move(dlg);
                    addAndMakeVisible(*screenshotOverlay);
                }
            }
        }
    } else if (mode == "convert-audio" || mode == "convert-audio-notes") {
        // Screenshot demo: both sections of Convert Audio on a hummed phrase.
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);

        const auto dir = makeScreenshotTempDir("convert");
        const auto wav = dir.getChildFile("Hum Idea " + dir.getParentDirectory().getFileName() + ".wav");
        if (writeScreenshotHumWav(wav)) {
            if (auto* track = getTrackAt(0)) {
                if (auto* clip = session.getProjectController().importAudioFile(*track, wav, 0.0)) {
                    clip->setName("Hum Idea");
                    auto dlg = std::make_unique<RecordingDialog>(
                        session, clip->itemID,
                        mode == "convert-audio-notes" ? RecordingDialog::Section::midi
                                                      : RecordingDialog::Section::generatedAudio,
                        AudioToMidiMode::melodyMonophonic, laf, std::function<void()> {}, false);
                    if (auto* notes = dlg->getMidiPanel()) {
                        notes->startAnalysis();
                        notes->waitForAnalysis();
                    }
                    screenshotOverlaySize = { dlg->getWidth(), dlg->getHeight() };
                    screenshotOverlay = std::move(dlg);
                    addAndMakeVisible(*screenshotOverlay);
                }
            }
        }
    } else if (mode == "alert") {
        // Screenshot demo: a real AlertWindow with the default look and feel, added as a child so
        // the component capture sees the same alert box the app shows in a desktop window.
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);

        auto alert = std::make_unique<juce::AlertWindow>(
            "Not saved",
            "Kantus could not save the song here:\n\n"
                + juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                      .getChildFile("Kantus").getChildFile("Song.kantus").getFullPathName()
                + "\n\nThe song you saved before is unchanged.",
            juce::MessageBoxIconType::WarningIcon);
        alert->setAlwaysOnTop(false);
        alert->addButton("OK", 1);
        screenshotOverlaySize = { alert->getWidth(), alert->getHeight() };
        screenshotOverlay = std::move(alert);
        addAndMakeVisible(*screenshotOverlay);
    } else if (mode == "device-notice") {
        // Screenshot demo: the saved MOTU is missing, so the sticky fallback notice shows.
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);

        AudioDeviceSnapshot saved;
        saved.deviceType = "ASIO";
        saved.inputDevice = "MOTU M Series";
        saved.outputDevice = "MOTU M Series";
        saved.sampleRate = 48000.0;
        saved.bufferSize = 128;

        AudioDeviceSnapshot actual;
        actual.deviceType = "Windows Audio";
        actual.inputDevice = "Microphone (Realtek(R) Audio)";
        actual.outputDevice = "Speakers (Realtek(R) Audio)";
        actual.sampleRate = 48000.0;
        actual.bufferSize = 480;

        setAudioDeviceStateOverrideForTest(AudioDeviceState::fallback, saved, actual);
        updateAudioDeviceNotice();
    } else if (mode == "arrange") {
        // The classic arrange demo keeps the global Tempo/Signature/Marker/Chord lanes in view.
        MarkerController::setGlobalTracksVisible(session.getEdit(), true);
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
    } else if (mode == "arrange-default") {
        // The new default: Global Tracks hidden until G is pressed.
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
    } else {
        // Default "arrange" view
        showLibrary = false;
        showInspector = true;
        showBottomPane = false;
        selectTrack(0);
    }

    if (arrangeView != nullptr && regionInspector != nullptr) {
        regionInspector->setClips(arrangeView->getSelectedClipsSnapshot());
    }

    updatePaneButtonStates();
    resized();
    // The Global Tracks fixtures change the ruler height before the first layout; setBounds alone
    // does not call resized() when the outer rect is unchanged.
    if (arrangeView != nullptr)
        arrangeView->resized();
    syncFromSession();
}

bool MainComponent::renderToPng(const juce::File& outFile, int width, int height, float scale)
{
    const auto img = renderToImage(width, height, scale);

    if (auto parent = outFile.getParentDirectory(); parent != juce::File{})
        parent.createDirectory();

    juce::FileOutputStream stream(outFile);
    if (!stream.openedOk())
        return false;

    stream.setPosition(0);
    stream.truncate();
    juce::PNGImageFormat png;
    return png.writeImageToStream(img, stream);
}

juce::Image MainComponent::renderToImage(int width, int height, float scale, double* paintMs)
{
    const float safeScale = juce::jlimit(1.0f, 4.0f, scale);
    const bool hasPeer = getPeer() != nullptr;

    const auto savedBounds = getBounds();
    const bool savedShowLibrary = showLibrary;
    const bool savedShowInspector = showInspector;
    const bool savedShowBottomPane = showBottomPane;
    const auto savedBottomTab = activeBottomTab;
    const int savedSelectedTrack = selectedTrackIndex;

    const int renderWidth = hasPeer ? getWidth() : width;
    const int renderHeight = hasPeer ? getHeight() : height;
    const int imageWidth = std::max(1, static_cast<int>(std::lround(static_cast<float>(renderWidth) * safeScale)));
    const int imageHeight = std::max(1, static_cast<int>(std::lround(static_cast<float>(renderHeight) * safeScale)));

    // Never resize a live window. The offscreen harness has no peer, so it can lay
    // the component out at the requested size and restore it afterwards.
    if (!hasPeer) {
        setBounds(0, 0, renderWidth, renderHeight);
        resized();
        syncFromSession();
    }

    juce::Image img(juce::Image::ARGB, imageWidth, imageHeight, true);
    {
        const auto paintStart = juce::Time::getHighResolutionTicks();
        juce::Graphics g(img);
        if (safeScale != 1.0f)
            g.addTransform(juce::AffineTransform::scale(safeScale));
        paintEntireComponent(g, false);
        if (paintMs != nullptr)
            *paintMs = juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks() - paintStart) * 1000.0;
    }

    if (!hasPeer) {
        setBounds(savedBounds);
        showLibrary = savedShowLibrary;
        showInspector = savedShowInspector;
        showBottomPane = savedShowBottomPane;
        activeBottomTab = savedBottomTab;
        selectedTrackIndex = savedSelectedTrack;
        updatePaneButtonStates();
        resized();
    }

    return img;
}

void MainComponent::showCountInMenu()
{
    juce::PopupMenu menu;
    const auto mode = session.getCountInMode();
    menu.addItem(1, "Off", true, mode.isOff());
    menu.addSeparator();
    for (int bars = 1; bars <= RecordController::kMaxBars; ++bars) {
        menu.addItem(100 + bars,
                     juce::String(bars) + (bars == 1 ? " bar" : " bars"),
                     true,
                     mode.kind == RecordController::CountInMode::Kind::bars && mode.bars == bars);
    }
    menu.addSeparator();
    menu.addItem(201, "1 beat", true,
                 mode.kind == RecordController::CountInMode::Kind::beats && mode.beats == 1);
    menu.addItem(202, "2 beats", true,
                 mode.kind == RecordController::CountInMode::Kind::beats && mode.beats == 2);

    juce::Component::SafePointer<MainComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&countInBtn),
                       [safeThis](int result) {
                           if (safeThis == nullptr || result == 0)
                               return;
                           const juce::String modeText = MainComponent::countInModeTextForMenuId(result);

                           auto obj = std::make_unique<juce::DynamicObject>();
                           obj->setProperty("mode", modeText);
                           RecordController::applyCommand(safeThis->session,
                                                          "kantus.record.setCountIn",
                                                          juce::var(obj.release()));
                           safeThis->syncFromSession();
                       });
}

juce::String MainComponent::countInModeTextForMenuId(int result)
{
    if (result >= 101 && result <= 100 + RecordController::kMaxBars) {
        const int bars = result - 100;
        return juce::String(bars) + (bars == 1 ? " bar" : " bars");
    }
    if (result == 201)
        return "1 beat";
    if (result == 202)
        return "2 beats";
    return "off";
}

void MainComponent::captureScreenset(int index, bool withUndoStep)
{
    Screenset screenset;
    screenset.inspectorOpen = showInspector;
    screenset.mixerOpen = isMixerVisible();
    screenset.pianoRollOpen = isPianoRollVisible();
    screenset.rightPane = isRightPaneVisible() ? "visible" : "hidden";
    screenset.zoom = arrangeView != nullptr ? arrangeView->getPixelsPerBeat() : 1.0;
    screenset.scrollBeats = arrangeView != nullptr ? arrangeView->getScrollBeats() : 0.0;
    ScreensetStore::save(session.getEdit(), index, screenset, withUndoStep);
}

void MainComponent::applyScreenset(const Screenset& screenset)
{
    if (screenset.inspectorOpen != showInspector) {
        showInspector = screenset.inspectorOpen;
        updatePaneButtonStates();
        resized();
        repaint();
    }

    if (screenset.mixerOpen != isMixerVisible())
        toggleMixerPane();

    if (screenset.pianoRollOpen != isPianoRollVisible())
        toggleEditorPane();

    if ((screenset.rightPane == "visible") != isRightPaneVisible())
        toggleRightPane();

    if (arrangeView != nullptr)
        arrangeView->setViewState(screenset.zoom, screenset.scrollBeats);
}

void MainComponent::selectScreenset(int index)
{
    // As in Logic: the layout on screen is stored in the current screenset first, then the
    // target is recalled, or created from the layout on screen when it is still empty.
    // Looking at the song another way is nothing to undo.
    if (currentScreensetIndex > 0)
        captureScreenset(currentScreensetIndex, false);

    const auto stored = ScreensetStore::load(session.getEdit(), index);
    if (stored.has_value()) {
        applyScreenset(*stored);
    } else {
        captureScreenset(index, false);
        showNotice("Screen layout " + juce::String(index) + " is how the screen looks now. The key " + juce::String(index) + " brings it back.");
    }

    currentScreensetIndex = index;
    repaint();
}

void MainComponent::showScreensetsMenu()
{
    juce::PopupMenu menu;
    menu.addSectionHeader("Save how the screen looks as");

    for (int index = 1; index <= ScreensetStore::kCount; ++index)
        menu.addItem(index, "Screen Layout " + juce::String(index), true, ScreensetStore::has(session.getEdit(), index));

    // Under the View menu, where the command is.
    int x = 0;
    const auto names = menuModel->getMenuBarNames();
    for (int i = 0; i < names.size() && names[i] != "View"; ++i)
        x += laf.getMenuBarItemWidth(menuBar, i, names[i]);

    juce::Component::SafePointer<MainComponent> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options()
                           .withTargetComponent(this)
                           .withTargetScreenArea(menuBar.getScreenBounds().withTrimmedLeft(x).withWidth(1)),
                       [safeThis](int index) {
        if (safeThis == nullptr || index <= 0)
            return;

        safeThis->captureScreenset(index, true);
        safeThis->currentScreensetIndex = index;
        safeThis->showNotice("Screen layout " + juce::String(index) + " is how the screen looks now. The key "
                             + juce::String(index) + " brings it back.");
    });
}

void MainComponent::toggleCycle()
{
    if (! session.toggleCycle())
        showNotice("Stop recording first.");
    syncFromSession();
    updateWindowTitle();
}

void MainComponent::showUndoHistoryWindow()
{
    if (undoHistoryWindow != nullptr) {
        undoHistoryWindow->setVisible(true);
        undoHistoryWindow->toFront(true);
        return;
    }

    auto* history = new UndoHistoryWindow(session.getEdit(), laf);
    history->onJumped = [this] { refreshAfterCommand(); };
    history->refuses = [this] { return aurisWork->refusesWhileRecording(); };
    undoHistoryWindow = openToolWindow("Undo history", history, [this] {
        if (undoHistoryWindow != nullptr)
            undoHistoryWindow->setVisible(false);
    }, true);
}

} // namespace kantus

