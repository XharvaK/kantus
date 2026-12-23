#include "ui/StemSeparationWindow.h"

#include "engine/AudioSession.h"
#include "engine/KomitesEngineService.h"

#include <cmath>

namespace kantus {

namespace {

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

constexpr int kJobTimerHz = 5;

} // namespace

StemSeparationWindow::PaintCounters& StemSeparationWindow::paintCountersForTest() noexcept
{
    static PaintCounters counters;
    return counters;
}

namespace {

juce::File findSidecarScript()
{
    const auto relative = juce::File::getCurrentWorkingDirectory()
                              .getChildFile("sidecar")
                              .getChildFile("stem-engine")
                              .getChildFile("stem_engine.py");

    if (relative.existsAsFile())
        return relative;

    const auto besideExe = juce::File::getSpecialLocation(juce::File::currentExecutableFile)
                               .getParentDirectory()
                               .getChildFile("sidecar")
                               .getChildFile("stem-engine")
                               .getChildFile("stem_engine.py");

    if (besideExe.existsAsFile())
        return besideExe;

    return relative;
}

juce::File findPython(const juce::File& script, AudioSession& session)
{
    const auto venv = script.getParentDirectory()
                          .getChildFile(".venv")
                          .getChildFile("Scripts")
                          .getChildFile("python.exe");

    if (venv.existsAsFile())
        return venv;

    const auto fromEnvironment = juce::SystemStats::getEnvironmentVariable("KANTUS_PYTHON", {});
    if (fromEnvironment.isNotEmpty())
        return juce::File(fromEnvironment);

    // GAP-9: fall back to the Komites Live engine's configured Python.
    if (auto* service = session.getKomitesService())
    {
        const auto fromKomites = service->getSettings().pythonExe;

        if (fromKomites.existsAsFile())
            return fromKomites;
    }

    return {};
}

/** U4-09: one sidecar client lives for the session, across jobs and window closes, so the
    loaded Demucs model is reused until the idle timeout quits the sidecar. */
struct SharedStemClientHolder {
    std::unique_ptr<StemSeparationClient> client;
    te::Edit* edit = nullptr;
    juce::File python;
    juce::File script;
    juce::String model;
};

SharedStemClientHolder& sharedStemClientHolder()
{
    static SharedStemClientHolder holder;
    return holder;
}

} // namespace

StemSeparationWindow::StemSeparationWindow(AudioSession& sessionToUse,
                                           NormaLookAndFeel& lookAndFeel,
                                           std::function<void()> onChangedCallback)
    : session(sessionToUse),
      laf(lookAndFeel),
      onChanged(std::move(onChangedCallback))
{
    setSize(juce::roundToInt(norma::core::space::s48 * 9.5f),
            juce::roundToInt(norma::core::space::s48 * 6.5f));

    scriptPath = findSidecarScript();
    pythonPath = findPython(scriptPath, session);
    outputDir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                    .getChildFile("Kantus")
                    .getChildFile("Stems");

    summary.setFont(laf.makeFont(norma::core::text::body));
    summary.setJustificationType(juce::Justification::topLeft);
    summary.setMinimumHorizontalScale(1.0f);
    summary.setText("Kantus splits the cycle, or the whole song when the cycle is off, and puts every part on a new track.",
                    juce::dontSendNotification);
    addAndMakeVisible(summary);

    auto prepareLabel = [this](juce::Label& label, const juce::String& text) {
        label.setText(text, juce::dontSendNotification);
        label.setFont(laf.makeFont(norma::core::text::label));
        label.setJustificationType(juce::Justification::centredLeft);
        label.setMinimumHorizontalScale(1.0f);
        addAndMakeVisible(label);
    };
    prepareLabel(presetLabel, "Into");
    prepareLabel(modelLabel, "Quality");
    prepareLabel(outputLabel, "Saved in");
    prepareLabel(outputPath, {});
    prepareLabel(setupLabel, {});

    presetBox.setTitle("Into");
    presetBox.addItem("Voice and the rest", 1);
    presetBox.addItem("Voice, drums, bass and the rest", 2);
    presetBox.addItem("Voice, drums, bass, piano, guitar and the rest", 3);
    presetBox.setSelectedId(2, juce::dontSendNotification);
    addAndMakeVisible(presetBox);

    // The six-part split has one model only, so the choice is greyed out there.
    presetBox.onChange = [this] { modelBox.setEnabled(presetBox.getSelectedId() != 3); };

    modelBox.setTitle("Quality");
    modelBox.addItem("Good", 1);
    modelBox.addItem("Better, four times slower", 2);
    modelBox.setSelectedId(1, juce::dontSendNotification);
    addAndMakeVisible(modelBox);

    choosePythonButton.onClick = [this] { choosePython(); };
    chooseOutputButton.onClick = [this] { chooseOutputFolder(); };
    addChildComponent(choosePythonButton);
    addAndMakeVisible(chooseOutputButton);

    startButton.onClick = [this] { startSeparation(); };
    cancelButton.onClick = [this] { cancelSeparation(); };
    cancelButton.setEnabled(false);
    choosePythonButton.setTooltip("The python.exe that has the splitter's packages");
    addAndMakeVisible(startButton);
    addAndMakeVisible(cancelButton);

    status.setFont(laf.makeFont(norma::core::text::label));
    addAndMakeVisible(status);

    progressBar.setPercentageDisplay(true);
    addChildComponent(progressBar);

    applyThemeColours();
    refreshPathLabels();
}

void StemSeparationWindow::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void StemSeparationWindow::applyThemeColours()
{
    const auto& theme = laf.theme();

    for (auto* label : { &summary, &outputPath, &setupLabel })
        label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_primary));

    for (auto* label : { &outputLabel, &presetLabel, &modelLabel })
        label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));

    laf.makeMain(startButton);

    status.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_tertiary));
}

void StemSeparationWindow::releaseSharedClient()
{
    auto& holder = sharedStemClientHolder();
    holder.client.reset();
    holder.edit = nullptr;
}

StemSeparationWindow::~StemSeparationWindow()
{
    // An open file window lets messages through while it closes, so it goes while everything is there.
    chooser.reset();
    stopTimer();

    // U4-09 / A6-20: keep the shared client alive; closing the window only starts its
    // idle countdown so the model can be reused if the window opens again.
    if (client != nullptr)
        client->panelClosed();
}

void StemSeparationWindow::paint(juce::Graphics& g)
{
    g.fillAll(NormaLookAndFeel::colour(laf.theme().surface_chrome));
}

void StemSeparationWindow::resized()
{
    auto area = getLocalBounds().reduced(px(norma::core::space::s16));
    const int row = px(norma::core::size::controlMd);
    const int gap = px(norma::core::space::s8);

    laf.placeButtons(area.removeFromBottom(row), { &startButton, &cancelButton, &choosePythonButton });
    summary.setBounds(area.removeFromTop(px(norma::core::space::s20 * 2.0f)));
    area.removeFromTop(gap);

    if (setupLabel.isVisible())
        setupLabel.setBounds(area.removeFromTop(px(norma::core::space::s48)));

    const auto next = [&](juce::Label& label) {
        auto line = area.removeFromTop(row);
        area.removeFromTop(gap);
        label.setBounds(line.removeFromLeft(px(norma::core::space::s48 * 1.5f)));
        return line;
    };
    presetBox.setBounds(next(presetLabel));
    modelBox.setBounds(next(modelLabel));
    auto folder = next(outputLabel);
    chooseOutputButton.setBounds(folder.removeFromRight(laf.fittedWidth(chooseOutputButton) + gap));
    outputPath.setBounds(folder);

    status.setBounds(area.removeFromTop(px(norma::core::space::s20)));
    progressBar.setBounds(area.removeFromTop(px(norma::core::space::s16)));
}

void StemSeparationWindow::timerCallback()
{
    ++paintCountersForTest().timerTicks;

    if (! simulatedJob && client == nullptr) {
        stopTimer();
        return;
    }

    // A real client always wins over the simulated test job.
    const bool running = (client != nullptr) ? client->isRunning() : simulatedRunning;
    const double newProgress = (client != nullptr) ? static_cast<double>(client->getProgress())
                                                   : simulatedProgress;

    if (newProgress != progress) {
        progress = newProgress;
        requestProgressRepaint();
    }

    progressBar.setVisible(running);

    if (running) {
        if (startButton.isEnabled())
            startButton.setEnabled(false);
        if (! cancelButton.isEnabled())
            cancelButton.setEnabled(true);
        return;
    }

    // The job ended: restore the controls once and stop the poll (P4 finding U3-15).
    if (! startButton.isEnabled())
        startButton.setEnabled(true);
    if (cancelButton.isEnabled())
        cancelButton.setEnabled(false);
    stopTimer();
}

void StemSeparationWindow::requestProgressRepaint()
{
    ++paintCountersForTest().progressRepaints;
    progressBar.repaint();
}

void StemSeparationWindow::setSimulatedJobForTests(bool running, double progressValue)
{
    simulatedJob = true;
    simulatedRunning = running;
    simulatedProgress = progressValue;

    if (running) {
        if (! isTimerRunning())
            startTimerHz(kJobTimerHz);
    }
}

bool StemSeparationWindow::isRunning() const
{
    return client != nullptr && client->isRunning();
}

bool StemSeparationWindow::startSeparation(juce::String* error)
{
    auto& holder = sharedStemClientHolder();

    if ((client != nullptr && client->isRunning())
        || (holder.client != nullptr && holder.edit == &session.getEdit()
            && holder.client->isRunning()))
        return false;

    auto fail = [this, error](const juce::String& message) {
        if (error != nullptr)
            *error = message;

        setStatus(message);
        return false;
    };

    if (! pythonPath.existsAsFile()) {
        return fail("Python is missing. Run setup.ps1 in Kantus's sidecar\\stem-engine folder, "
                    "or choose python.exe.");
    }

    if (! scriptPath.existsAsFile()) {
        return fail("The stem splitter is missing: " + scriptPath.getFullPathName());
    }

    if (! outputDir.createDirectory()) {
        return fail("This folder could not be made: " + outputDir.getFullPathName());
    }

    StemSeparationClient::Preset preset = StemSeparationClient::Preset::fourStems;

    if (presetBox.getSelectedId() == 1)
        preset = StemSeparationClient::Preset::twoStems;
    else if (presetBox.getSelectedId() == 3)
        preset = StemSeparationClient::Preset::sixStems;

    const auto modelName = modelBox.getSelectedId() == 2 ? juce::String ("htdemucs_ft")
                                                          : juce::String ("htdemucs");

    // U4-09: reuse the session's client across jobs; replace it only when its launch
    // identity (edit, Python, script or model) changes.
    if (holder.client == nullptr || holder.edit != &session.getEdit()
        || holder.python != pythonPath || holder.script != scriptPath
        || holder.model != modelName)
    {
        holder.client = std::make_unique<StemSeparationClient>(session.getEdit());
        holder.edit = &session.getEdit();
        holder.python = pythonPath;
        holder.script = scriptPath;
        holder.model = modelName;
    }

    client = holder.client.get();
    client->panelOpened();
    client->setModel(modelName);

    juce::Component::SafePointer<StemSeparationWindow> safeThis(this);
    client->onFinished([safeThis](StemSeparationClient::Result result) {
        if (safeThis == nullptr)
            return;

        safeThis->startButton.setEnabled(true);
        safeThis->cancelButton.setEnabled(false);
        safeThis->progress = result.success ? 1.0 : 0.0;
        safeThis->progressBar.setVisible(false);
        safeThis->stopTimer();
        safeThis->setStatus(result.success
                                ? "Done: " + juce::String(result.files.size())
                                      + " new tracks. Undo takes them back."
                                : (result.error.isNotEmpty() ? result.error
                                                             : juce::String("It did not work.")));

        if (result.success && safeThis->onChanged)
            safeThis->onChanged();
    });

    juce::String startError;

    if (! client->start(pythonPath, scriptPath, preset, outputDir, &startError)) {
        return fail(startError.isNotEmpty() ? startError : "The stem splitter did not start.");
    }

    progress = 0.0;
    progressBar.setVisible(true);
    startButton.setEnabled(false);
    cancelButton.setEnabled(true);
    setStatus("Splitting. This can take a few minutes.");
    startTimerHz(kJobTimerHz);
    return true;
}

void StemSeparationWindow::cancelSeparation()
{
    if (client == nullptr)
        return;

    client->cancel();
    startButton.setEnabled(true);
    cancelButton.setEnabled(false);
    progress = 0.0;
    progressBar.setVisible(false);
    setStatus("Stopped. Nothing was added.");
}

void StemSeparationWindow::setPythonPathForTests(const juce::File& file)
{
    pythonPath = file;
    refreshPathLabels();
}

void StemSeparationWindow::setScriptPathForTests(const juce::File& file)
{
    scriptPath = file;
    refreshPathLabels();
}

void StemSeparationWindow::setOutputDirForTests(const juce::File& folder)
{
    outputDir = folder;
    refreshPathLabels();
}

void StemSeparationWindow::resolvePythonForTests()
{
    pythonPath = findPython(scriptPath, session);
    refreshPathLabels();
}

void StemSeparationWindow::choosePython()
{
    chooser = std::make_unique<juce::FileChooser>(
        "Choose python.exe",
        pythonPath.existsAsFile() ? pythonPath.getParentDirectory() : juce::File{},
        "*.exe");

    juce::Component::SafePointer<StemSeparationWindow> safeThis(this);
    chooser->launchAsync(juce::FileBrowserComponent::openMode
                             | juce::FileBrowserComponent::canSelectFiles,
                         [safeThis](const juce::FileChooser& fileChooser) {
                             if (safeThis == nullptr)
                                 return;

                             const auto file = fileChooser.getResult();
                             if (file.existsAsFile()) {
                                 safeThis->pythonPath = file;
                                 safeThis->refreshPathLabels();
                             }
                         });
}

void StemSeparationWindow::chooseOutputFolder()
{
    chooser = std::make_unique<juce::FileChooser>(
        "Choose a folder for the stems",
        outputDir.exists() ? outputDir : juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
        juce::String());

    juce::Component::SafePointer<StemSeparationWindow> safeThis(this);
    chooser->launchAsync(juce::FileBrowserComponent::openMode
                             | juce::FileBrowserComponent::canSelectDirectories,
                         [safeThis](const juce::FileChooser& fileChooser) {
                             if (safeThis == nullptr)
                                 return;

                             const auto folder = fileChooser.getResult();
                             if (folder.isDirectory()) {
                                 safeThis->outputDir = folder;
                                 safeThis->refreshPathLabels();
                             }
                         });
}

void StemSeparationWindow::refreshPathLabels()
{
    outputPath.setText(outputDir.getFullPathName(), juce::dontSendNotification);
    outputPath.setTooltip(outputDir.getFullPathName());

    // What the splitter itself needs shows only while something is missing.
    const bool ready = isSetUp();
    setupLabel.setText(ready ? juce::String()
                             : juce::String("The splitter isn't set up yet. Run setup.ps1 in Kantus's sidecar\\stem-engine "
                                            "folder once, or choose the python.exe that has it."),
                       juce::dontSendNotification);
    setupLabel.setVisible(! ready);
    choosePythonButton.setVisible(! ready);
    resized();
}

bool StemSeparationWindow::isSetUp() const
{
    return pythonPath.existsAsFile() && scriptPath.existsAsFile();
}

void StemSeparationWindow::setStatus(const juce::String& text)
{
    status.setText(text, juce::dontSendNotification);
}

} // namespace kantus
