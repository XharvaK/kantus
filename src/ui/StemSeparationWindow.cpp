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
    setSize(juce::roundToInt(norma::core::space::s48 * 11.0f),
            juce::roundToInt(norma::core::space::s48 * 8.5f));

    scriptPath = findSidecarScript();
    pythonPath = findPython(scriptPath, session);
    outputDir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                    .getChildFile("Kantus")
                    .getChildFile("Stems");

    title.setText("Separate Stems (Demucs)", juce::dontSendNotification);
    title.setFont(laf.makeFont(norma::core::text::title));
    addAndMakeVisible(title);

    auto setupLabel = [this](juce::Label& label) {
        label.setFont(laf.makeFont(norma::core::text::label));
        label.setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(label);
    };
    setupLabel(pythonLabel);
    setupLabel(scriptLabel);
    setupLabel(outputLabel);
    setupLabel(presetLabel);
    setupLabel(modelLabel);

    presetBox.addItem("2 stems (vocals, instrumental)", 1);
    presetBox.addItem("4 stems (drums, bass, other, vocals)", 2);
    presetBox.addItem("6 stems (adds piano, guitar)", 3);
    presetBox.setSelectedId(2, juce::dontSendNotification);
    addAndMakeVisible(presetBox);

    modelBox.addItem("htdemucs", 1);
    modelBox.addItem("htdemucs_ft (fine-tuned, slower)", 2);
    modelBox.setSelectedId(1, juce::dontSendNotification);
    addAndMakeVisible(modelBox);

    choosePythonButton.onClick = [this] { choosePython(); };
    chooseOutputButton.onClick = [this] { chooseOutputFolder(); };
    addAndMakeVisible(choosePythonButton);
    addAndMakeVisible(chooseOutputButton);

    startButton.onClick = [this] { startSeparation(); };
    cancelButton.onClick = [this] { cancelSeparation(); };
    cancelButton.setEnabled(false);
    addAndMakeVisible(startButton);
    addAndMakeVisible(cancelButton);

    status.setFont(laf.makeFont(norma::core::text::label));
    addAndMakeVisible(status);

    progressBar.setPercentageDisplay(true);
    addAndMakeVisible(progressBar);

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

    title.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_primary));

    for (auto* label : { &pythonLabel, &scriptLabel, &outputLabel, &presetLabel, &modelLabel })
        label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(theme.text_secondary));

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
    title.setBounds(area.removeFromTop(px(norma::core::space::s32)));
    area.removeFromTop(px(norma::core::space::s8));

    auto pathRow = area.removeFromTop(px(norma::core::space::s24));
    pythonLabel.setBounds(pathRow.removeFromLeft(px(norma::core::space::s48 * 5.2f)));
    choosePythonButton.setBounds(pathRow.removeFromRight(px(norma::core::space::s48 * 2.2f)));

    area.removeFromTop(px(norma::core::space::s4));

    auto scriptRow = area.removeFromTop(px(norma::core::space::s24));
    scriptLabel.setBounds(scriptRow);

    area.removeFromTop(px(norma::core::space::s4));

    auto outputRow = area.removeFromTop(px(norma::core::space::s24));
    outputLabel.setBounds(outputRow.removeFromLeft(px(norma::core::space::s48 * 5.2f)));
    chooseOutputButton.setBounds(outputRow.removeFromRight(px(norma::core::space::s48 * 2.2f)));

    area.removeFromTop(px(norma::core::space::s8));

    auto presetRow = area.removeFromTop(px(norma::core::space::s24));
    presetLabel.setBounds(presetRow.removeFromLeft(px(norma::core::space::s48 * 1.2f)));
    presetBox.setBounds(presetRow);

    area.removeFromTop(px(norma::core::space::s4));

    auto modelRow = area.removeFromTop(px(norma::core::space::s24));
    modelLabel.setBounds(modelRow.removeFromLeft(px(norma::core::space::s48 * 1.2f)));
    modelBox.setBounds(modelRow);

    area.removeFromTop(px(norma::core::space::s8));
    progressBar.setBounds(area.removeFromTop(px(norma::core::space::s16)));
    area.removeFromTop(px(norma::core::space::s8));
    status.setBounds(area.removeFromTop(px(norma::core::space::s24)));

    auto buttons = area.removeFromBottom(px(norma::core::size::controlMd));
    startButton.setBounds(buttons.removeFromLeft(px(norma::core::space::s48 * 1.3f)));
    buttons.removeFromLeft(px(norma::core::space::s8));
    cancelButton.setBounds(buttons.removeFromLeft(px(norma::core::space::s48 * 1.5f)));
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
        return fail("Python executable not found. Run sidecar/stem-engine/setup.ps1, "
                    "set KANTUS_PYTHON, or choose python.exe.");
    }

    if (! scriptPath.existsAsFile()) {
        return fail("Stem sidecar script not found: " + scriptPath.getFullPathName());
    }

    if (! outputDir.createDirectory()) {
        return fail("Could not create the stem output folder: " + outputDir.getFullPathName());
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
        safeThis->progressBar.repaint();
        safeThis->stopTimer();
        safeThis->setStatus(result.success
                                ? "Imported " + juce::String(result.files.size())
                                      + " stem track(s)."
                                : (result.error.isNotEmpty() ? result.error
                                                             : juce::String("Stem separation failed.")));

        if (result.success && safeThis->onChanged)
            safeThis->onChanged();
    });

    juce::String startError;

    if (! client->start(pythonPath, scriptPath, preset, outputDir, &startError)) {
        return fail(startError.isNotEmpty() ? startError : "Could not start the stem sidecar.");
    }

    progress = 0.0;
    progressBar.repaint();
    startButton.setEnabled(false);
    cancelButton.setEnabled(true);
    setStatus("Separating. The model stays loaded for five minutes after the job.");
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
    progressBar.repaint();
    setStatus("Cancelled. Temporary stems were removed.");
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
        "Choose the stem output folder",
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
    pythonLabel.setText("Python  " + (pythonPath.existsAsFile()
                                          ? pythonPath.getFullPathName()
                                          : juce::String("not found (setup.ps1 or KANTUS_PYTHON)")),
                        juce::dontSendNotification);
    scriptLabel.setText("Sidecar  " + (scriptPath.existsAsFile()
                                           ? scriptPath.getFullPathName()
                                           : juce::String("not found: ") + scriptPath.getFullPathName()),
                        juce::dontSendNotification);
    outputLabel.setText("Output  " + outputDir.getFullPathName(), juce::dontSendNotification);

    if (! pythonPath.existsAsFile() || ! scriptPath.existsAsFile())
        setStatus("Set up the Demucs sidecar before running a separation.");
}

void StemSeparationWindow::setStatus(const juce::String& text)
{
    status.setText(text, juce::dontSendNotification);
}

} // namespace kantus
