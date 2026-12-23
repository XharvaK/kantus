#include "tests/Walkthrough.h"

#include "engine/AgentBridgeClient.h"
#include "engine/AppPaths.h"
#include "engine/AudioToMidiEngine.h"
#include "engine/AudioSession.h"
#include "engine/CommandService.h"
#include "engine/HeardTempo.h"
#include "engine/KomitesEngineService.h"
#include "engine/PatchLibrary.h"
#include "engine/SoundPreviews.h"
#include "tests/CommandMonkey.h"
#include "tests/FakeKomitesEngine.h"
#include "tests/HangWatch.h"
#include "ui/AskLineComponent.h"
#include "ui/MainComponent.h"
#include "ui/NormaLookAndFeel.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <iostream>
#include <mutex>
#include <regex>
#include <set>
#include <typeinfo>

namespace kantus::tests {

namespace {

void say(const juce::String& line)
{
    std::cout << line << std::endl;
}

/** The sound card: calls the session in real time and lets the microphone hear a WAV file. */
class SimulatedSoundCard final : private juce::Thread {
public:
    explicit SimulatedSoundCard(AudioSession& sessionToDrive)
        : juce::Thread("Simulated sound card"), session(sessionToDrive)
    {
    }

    ~SimulatedSoundCard() override { stopThread(2000); }

    bool start()
    {
        juce::String error;
        if (! session.startHostedAudio(kRate, kBlock, &error)) {
            say("FAIL sound card: " + error);
            return false;
        }

        startThread(juce::Thread::Priority::highest);
        return true;
    }

    bool hear(const juce::File& file)
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        const std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
        if (reader == nullptr || reader->sampleRate != kRate)
            return false;

        juce::AudioBuffer<float> next(static_cast<int>(reader->numChannels),
                                      static_cast<int>(reader->lengthInSamples));
        reader->read(&next, 0, next.getNumSamples(), 0, true, true);

        const std::lock_guard sl(lock);
        microphone = std::move(next);
        position = 0;
        return true;
    }

    /** Everything that comes out from now on is kept, for at most so many seconds. */
    void startTape(double seconds)
    {
        const std::lock_guard sl(lock);
        tape.setSize(2, static_cast<int>(seconds * kRate));
        tape.clear();
        taped = 0;
    }

    /** Writes what startTape kept. */
    bool writeTape(const juce::File& file)
    {
        const std::lock_guard sl(lock);
        file.deleteFile();
        std::unique_ptr<juce::OutputStream> stream(file.createOutputStream());
        if (stream == nullptr)
            return false;
        juce::WavAudioFormat wav;
        auto writer = wav.createWriterFor(stream, juce::AudioFormatWriterOptions().withSampleRate(kRate).withNumChannels(2).withBitsPerSample(24));
        const bool written = writer != nullptr && writer->writeFromAudioSampleBuffer(tape, 0, taped);
        tape.setSize(2, 0);
        taped = 0;
        return written;
    }

    /** The loudest sample that came out since the last call. */
    float takePeak() { return peak.exchange(0.0f); }

    /** How many blocks since the last call had samples that are no numbers. */
    int takeBroken() { return broken.exchange(0); }

private:
    void run() override
    {
        juce::AudioBuffer<float> buffer(2, kBlock);
        juce::MidiBuffer midi;
        const auto begin = juce::Time::getMillisecondCounterHiRes();

        for (juce::int64 block = 0; ! threadShouldExit(); ++block) {
            buffer.clear();
            {
                const std::lock_guard sl(lock);
                const int left = microphone.getNumSamples() - position;
                if (const int n = juce::jmin(left, kBlock); n > 0) {
                    buffer.copyFrom(0, 0, microphone, 0, position, n);
                    position += n;
                }
            }

            midi.clear();
            session.processHostedBlock(buffer, midi);
            {
                const std::lock_guard sl(lock);
                if (const int n = juce::jmin(kBlock, tape.getNumSamples() - taped); n > 0) {
                    for (int channel = 0; channel < 2; ++channel)
                        tape.copyFrom(channel, taped, buffer, channel, 0, n);
                    taped += n;
                }
            }
            for (int channel = 0; channel < 2; ++channel) {
                const auto* samples = buffer.getReadPointer(channel);
                if (! std::all_of(samples, samples + kBlock, [](float sample) { return std::isfinite(sample); }))
                    ++broken;
            }
            peak = juce::jmax(peak.load(), buffer.getMagnitude(0, kBlock));

            const auto due = begin + 1000.0 * static_cast<double>(block + 1) * kBlock / kRate;
            if (const auto ahead = due - juce::Time::getMillisecondCounterHiRes(); ahead > 1.0)
                wait(static_cast<int>(ahead));
        }
    }

    static constexpr double kRate = 48000.0;
    static constexpr int kBlock = 480;

    AudioSession& session;
    std::mutex lock;
    juce::AudioBuffer<float> microphone;
    int position = 0;
    juce::AudioBuffer<float> tape;
    int taped = 0;
    std::atomic<float> peak { 0.0f };
    std::atomic<int> broken { 0 };
};

class WalkWindow final : public juce::DocumentWindow {
public:
    WalkWindow(MainComponent* content, int width, int height)
        : DocumentWindow("Kantus", juce::Colours::black, DocumentWindow::allButtons)
    {
        setUsingNativeTitleBar(true);
        setContentOwned(content, true);
        setContentComponentSize(width, height);
        setTopLeftPosition(0, 40);
        setVisible(true);
        toFront(true);
    }

    void closeButtonPressed() override {}
};

class Walker final {
public:
    Walker(AudioSession& sessionToUse, MainComponent& mainView, SimulatedSoundCard& soundCard,
           const juce::File& outputFolder)
        : session(sessionToUse), main(mainView), card(soundCard), out(outputFolder)
    {
    }

    int walk(const juce::var& steps, const juce::File& scriptFolder)
    {
        int failures = 0;
        int number = 0;

        for (const auto& step : *steps.getArray()) {
            ++number;
            const auto started = juce::Time::getMillisecondCounterHiRes();
            const auto problem = take(step, scriptFolder);
            pump(step.hasProperty("shot") || step.hasProperty("list") ? 1 : 120);

            const auto label = juce::String(number).paddedLeft(' ', 3) + "  "
                               + juce::JSON::toString(step, true).substring(0, 160);
            if (problem.isNotEmpty())
                ++failures;

            say((problem.isEmpty() ? "ok   " : "FAIL ") + label
                + (problem.isEmpty() ? juce::String() : "  -> " + problem)
                + "  (" + juce::String(juce::Time::getMillisecondCounterHiRes() - started, 0) + " ms)");
        }

        return failures;
    }

private:
    static void pump(int milliseconds)
    {
        juce::MessageManager::getInstance()->runDispatchLoopUntil(milliseconds);
    }

    static juce::String textOf(juce::Component& c)
    {
        if (auto* button = dynamic_cast<juce::Button*>(&c); button != nullptr && button->getButtonText().isNotEmpty())
            return button->getButtonText();
        if (auto* label = dynamic_cast<juce::Label*>(&c))
            return label->getText();
        if (auto* editor = dynamic_cast<juce::TextEditor*>(&c))
            return editor->getText();
        if (auto* box = dynamic_cast<juce::ComboBox*>(&c))
            return box->getText();
        return {};
    }

    static juce::String focusName()
    {
        auto* focused = juce::Component::getCurrentlyFocusedComponent();
        return focused == nullptr ? juce::String("nothing") : titleOf(*focused);
    }

    static juce::String titleOf(juce::Component& c)
    {
        if (c.getTitle().isNotEmpty())
            return c.getTitle();
        if (auto* handler = c.getAccessibilityHandler(); handler != nullptr && handler->getTitle().isNotEmpty())
            return handler->getTitle();
        return c.getName();
    }

    static std::vector<juce::Component*> windowsFrontToBack()
    {
        std::vector<juce::Component*> windows;
        auto& desktop = juce::Desktop::getInstance();
        for (int i = desktop.getNumComponents(); --i >= 0;)
            if (auto* c = desktop.getComponent(i); c->isVisible() && ! c->getBounds().isEmpty())
                windows.push_back(c);
        return windows;
    }

    static void collect(juce::Component& c, std::vector<juce::Component*>& found)
    {
        if (! c.isVisible() || c.getBounds().isEmpty())
            return;
        found.push_back(&c);
        for (auto* child : c.getChildren())
            collect(*child, found);
    }

    static bool isOnTop(juce::Component& c)
    {
        auto* top = c.getTopLevelComponent();
        auto* hit = top->getComponentAt(top->getLocalPoint(&c, c.getLocalBounds().getCentre()));
        return hit != nullptr && (hit == &c || c.isParentOf(hit) || hit->isParentOf(&c));
    }

    /** The nth visible control with this text: the exact words first, then a control that contains them. */
    static juce::Component* find(const juce::String& text, int nth)
    {
        for (const bool exact : { true, false }) {
            int seen = 0;
            for (auto* window : windowsFrontToBack()) {
                std::vector<juce::Component*> all;
                collect(*window, all);
                for (auto* c : all) {
                    const auto shown = textOf(*c), title = titleOf(*c);
                    const bool matches = exact ? shown == text || title == text
                                               : shown.containsIgnoreCase(text) || title.containsIgnoreCase(text);
                    if (matches && isOnTop(*c) && seen++ == nth)
                        return c;
                }
            }
        }

        return nullptr;
    }

    static juce::ModifierKeys modifiersOf(const juce::var& step)
    {
        int flags = 0;
        if (step["ctrl"])
            flags |= juce::ModifierKeys::ctrlModifier;
        if (step["shift"])
            flags |= juce::ModifierKeys::shiftModifier;
        if (step["alt"])
            flags |= juce::ModifierKeys::altModifier;
        return juce::ModifierKeys(flags);
    }

    /** One press at a place in a window, dragged to a second place when there is one. */
    static juce::String press(juce::Component& window, juce::Point<float> from, std::optional<juce::Point<float>> to,
                              const juce::var& step)
    {
        const juce::Component::SafePointer<juce::Component> safeWindow(&window);
        if (window.getPeer() == nullptr)
            return "that window has no place on the screen";

        const auto keys = modifiersOf(step);
        const auto button = keys.withFlags(step["right"] ? juce::ModifierKeys::rightButtonModifier
                                                         : juce::ModifierKeys::leftButtonModifier);
        const auto send = [&](juce::Point<float> at, juce::ModifierKeys mods) {
            if (safeWindow == nullptr || safeWindow->getPeer() == nullptr)
                return;
            juce::ModifierKeys::currentModifiers = mods;
            safeWindow->getPeer()->handleMouseEvent(juce::MouseInputSource::InputSourceType::mouse, at, mods, 1.0f, 0.0f,
                                                    juce::Time::currentTimeMillis());
        };

        for (int i = step["double"] ? 2 : 1; --i >= 0;) {
            send(from, keys);
            send(from, button);

            if (to.has_value()) {
                for (int part = 1; part <= 12; ++part) {
                    pump(12);
                    send(from + (*to - from) * (static_cast<float>(part) / 12.0f), button);
                }
            } else if (const int hold = step["hold"]; hold > 0) {
                pump(hold);
            }

            send(to.value_or(from), keys);
        }

        juce::ModifierKeys::currentModifiers = {};
        return {};
    }

    static juce::String click(const juce::var& step)
    {
        auto* target = find(step["click"].toString(), step["nth"]);
        if (target == nullptr)
            return "nothing with this text can be clicked";
        if (! target->isEnabled())
            return "it is there but can't be used";

        auto* window = target->getTopLevelComponent();
        return press(*window, window->getLocalPoint(target, target->getLocalBounds().getCentre()).toFloat(), {}, step);
    }

    juce::String pressAt(const juce::var& step) const
    {
        const auto place = [](const juce::var& v) {
            return juce::Point<float>(static_cast<float>(v[0]), static_cast<float>(v[1]));
        };

        auto* window = main.getTopLevelComponent();
        std::optional<juce::Point<float>> to;
        if (step.hasProperty("to"))
            to = place(step["to"]);
        return press(*window, place(step["at"]), to, step);
    }

    /** A MIDI keyboard that is plugged in the first time it is played. */
    juce::String playKeyboard(const juce::Array<juce::var>& notes)
    {
        constexpr const char* name = "Walk Keyboard";
        auto& devices = session.getEngine().getDeviceManager();
        const auto find = [&]() -> te::MidiInputDevice* {
            for (const auto& device : devices.getMidiInDevices())
                if (device != nullptr && device->getName() == name)
                    return device.get();
            return nullptr;
        };
        if (find() == nullptr) {
            session.getProjectController().setPreferredMidiInputNameForTest(name);
            [[maybe_unused]] const auto made = devices.createVirtualMidiDevice(name);
            for (int i = 0; i < 100 && find() == nullptr; ++i)
                pump(10);
            pump(200);
            // Without a sound card the session doesn't hear of new devices by itself.
            session.getProjectController().reapplyTrackInputs();
        }
        auto* keyboard = find();
        if (keyboard == nullptr)
            return "no keyboard";
        if (! keyboard->isEnabled())
            keyboard->setEnabled(true);

        struct Event { double at; juce::MidiMessage message; };
        std::vector<Event> events;
        double at = 0.0;
        for (const auto& note : notes) {
            const int pitch = note[0], velocity = note[1];
            if (pitch < 0) // the pedal: -64 with 127 or 0
                events.push_back({ at, juce::MidiMessage::controllerEvent(1, -pitch, velocity) });
            else {
                events.push_back({ at, juce::MidiMessage::noteOn(1, pitch, static_cast<juce::uint8>(velocity)) });
                events.push_back({ at + static_cast<double>(note[2]), juce::MidiMessage::noteOff(1, pitch) });
            }
            at += static_cast<double>(note[3]);
        }
        std::stable_sort(events.begin(), events.end(), [](const Event& a, const Event& b) { return a.at < b.at; });

        const auto start = juce::Time::getMillisecondCounterHiRes();
        for (const auto& event : events) {
            while (juce::Time::getMillisecondCounterHiRes() - start < event.at)
                pump(1);
            auto message = event.message;
            session.simulateMidiMessageForTest(message);
            keyboard->handleIncomingMidiMessage(message, keyboard->getMPESourceID());
        }
        return {};
    }

    juce::String key(const juce::String& description) const
    {
        const auto keyPress = juce::KeyPress::createFromDescription(description);
        if (! keyPress.isValid())
            return "not a key";

        auto* focused = juce::Component::getCurrentlyFocusedComponent();
        // Without a focused control Windows gives the key to the window in front.
        auto* front = juce::TopLevelWindow::getActiveTopLevelWindow();
        auto* peer = focused != nullptr ? focused->getPeer() : front != nullptr ? front->getPeer() : main.getPeer();
        if (peer == nullptr)
            return "no window takes keys";

        juce::ModifierKeys::currentModifiers = keyPress.getModifiers();
        const bool used = peer->handleKeyPress(keyPress);
        juce::ModifierKeys::currentModifiers = {};
        return used ? juce::String() : "nobody used this key";
    }

    static juce::String type(const juce::String& text)
    {
        auto* editor = dynamic_cast<juce::TextEditor*>(juce::Component::getCurrentlyFocusedComponent());
        if (editor == nullptr)
            return "no field has the focus";
        editor->insertTextAtCaret(text);
        return {};
    }

    static juce::String chooseItem(const juce::String& text)
    {
        for (auto* window : windowsFrontToBack()) {
            if (! juce::String(typeid(*window).name()).contains("MenuWindow"))
                continue;

            std::vector<juce::Component*> all;
            collect(*window, all);
            for (auto* c : all) {
                auto* handler = c->getAccessibilityHandler();
                if (handler == nullptr || handler->getRole() != juce::AccessibilityRole::menuItem
                    || handler->getTitle() != text)
                    continue;
                return handler->getActions().invoke(juce::AccessibilityActionType::press)
                               || handler->getActions().invoke(juce::AccessibilityActionType::showMenu)
                           ? juce::String()
                           : "this item can't be used now";
            }
        }

        return "no open menu has this item";
    }

    juce::String picture(const juce::String& name) const
    {
        juce::Rectangle<int> area;
        auto windows = windowsFrontToBack();
        std::reverse(windows.begin(), windows.end());
        for (auto* window : windows)
            area = area.getUnion(window->getScreenBounds());

        juce::Image image(juce::Image::RGB, area.getWidth(), area.getHeight(), true, juce::SoftwareImageType());
        {
            juce::Graphics g(image);
            for (auto* window : windows) {
                const auto place = window->getScreenBounds() - area.getPosition();
                g.drawImageAt(window->createComponentSnapshot(window->getLocalBounds()), place.getX(), place.getY());
                if (window != main.getTopLevelComponent()) {
                    // Windows draws the title bar, so a snapshot leaves it out: a caption stands in for it.
                    auto frame = place;
                    if (auto* titled = dynamic_cast<juce::DocumentWindow*>(window);
                        titled != nullptr && titled->isUsingNativeTitleBar()) {
                        const auto bar = place.withHeight(24).translated(0, -24);
                        g.setColour(juce::Colours::black);
                        g.fillRect(bar);
                        g.setColour(juce::Colours::lightgrey);
                        g.setFont(juce::Font(juce::FontOptions(14.0f)));
                        g.drawText(window->getName(), bar.reduced(8, 0), juce::Justification::centredLeft);
                        frame = place.getUnion(bar);
                    }
                    g.setColour(juce::Colours::grey);
                    g.drawRect(frame.expanded(1), 1);
                }
            }
        }

        const auto file = out.getChildFile(name + ".png");
        file.deleteFile();
        juce::FileOutputStream stream(file);
        return stream.openedOk() && juce::PNGImageFormat().writeImageToStream(image, stream) ? juce::String()
                                                                                           : "the picture was not written";
    }

    juce::String listControls(const juce::String& name) const
    {
        juce::StringArray lines { "The keyboard goes to: " + focusName() };
        for (auto* window : windowsFrontToBack()) {
            lines.add("== " + window->getName() + " " + window->getScreenBounds().toString());
            std::vector<juce::Component*> all;
            collect(*window, all);
            for (auto* c : all) {
                const auto text = textOf(*c), title = titleOf(*c);
                if (text.isEmpty() && title.isEmpty())
                    continue;
                lines.add((c->isEnabled() ? "  " : "- ") + (text.isNotEmpty() ? "\"" + text + "\"" : juce::String())
                          + (title.isNotEmpty() && title != text ? " [" + title + "]" : juce::String()) + "  "
                          + window->getLocalArea(c, c->getLocalBounds()).toString()
                          + (isOnTop(*c) ? "" : "  covered"));
            }
        }

        return out.getChildFile(name + ".txt").replaceWithText(lines.joinIntoString("\n")) ? juce::String()
                                                                                        : "the list was not written";
    }

    juce::String take(const juce::var& step, const juce::File& scriptFolder)
    {
        if (step.hasProperty("shot"))
            return picture(step["shot"].toString());
        if (step.hasProperty("list"))
            return listControls(step["list"].toString());
        if (step.hasProperty("click"))
            return click(step);
        if (step.hasProperty("at"))
            return pressAt(step);
        if (step.hasProperty("key"))
            return key(step["key"].toString());
        if (step.hasProperty("type"))
            return type(step["type"].toString());
        if (step.hasProperty("item"))
            return chooseItem(step["item"].toString());

        if (step.hasProperty("run"))
            return main.getCommandRegistry().invoke(step["run"].toString()) ? juce::String()
                                                                           : "the command did nothing";

        if (step.hasProperty("do")) {
            CommandService service(session);
            // "trackId": "selected" stands for the track that is selected now.
            auto with = step["with"].clone();
            if (with["trackId"].toString() == "selected") {
                const auto tracks = te::getAudioTracks(session.getEdit());
                if (const auto* track = tracks[main.getSelectedTrackIndexForTest()])
                    with.getDynamicObject()->setProperty("trackId", track->itemID.toString());
            }
            const auto result = service.execute(step["do"].toString(), with, {}, {}, false, true);
            if (static_cast<bool>(step["show"]))
                std::cout << "      " << juce::JSON::toString(result.readback, true) << std::endl;
            return result.errorCode.isEmpty() ? juce::String() : result.errorMessage;
        }

        if (step.hasProperty("mic"))
            return card.hear(scriptFolder.getChildFile(step["mic"].toString())) ? juce::String()
                                                                                : "not a 48 kHz recording";

        if (step.hasProperty("cc")) {
            const auto& values = *step["cc"].getArray();
            for (int i = 1; i < values.size(); ++i) {
                session.simulateMidiMessageForTest(juce::MidiMessage::controllerEvent(1, values[0], values[i]));
                session.processMidiLearnQueueForTest();
            }
            return {};
        }

        if (step.hasProperty("play"))
            return playKeyboard(*step["play"].getArray());

        if (step.hasProperty("drop")) {
            juce::StringArray files;
            for (const auto& file : *step["drop"].getArray())
                files.add(scriptFolder.getChildFile(file.toString()).getFullPathName());
            if (! main.isInterestedInFileDrag(files))
                return "the window doesn't take these files";
            const auto at = step["on"].isArray() ? juce::Point<int>(step["on"][0], step["on"][1])
                                                 : main.getLocalBounds().getCentre();
            main.filesDropped(files, at.x, at.y);
            return {};
        }

        if (step.hasProperty("save")) {
            const auto song = out.getChildFile(step["save"].toString()).withFileExtension("kantus");
            main.saveToFileForTest(song, true);
            return song.exists() ? juce::String() : "nothing was saved";
        }

        if (step.hasProperty("open"))
            return main.openProjectFileForTest(out.getChildFile(step["open"].toString()).withFileExtension("kantus"))
                       ? juce::String() : "it did not open";

        if (step.hasProperty("damaged"))
            return openDamaged(out.getChildFile(step["of"].toString()).withFileExtension("kantus"), step["damaged"], step["seed"]);

        if (step.hasProperty("damagedSettings"))
            return startWithDamagedSettings(step["damagedSettings"], step["seed"]);

        if (step.hasProperty("auris")) {
            main.getAgentBridgeForTest().injectLineForTest(juce::JSON::toString(step["auris"], true));
            return {};
        }

        if (step.hasProperty("hear"))
            return hear(scriptFolder.getChildFile(step["hear"].toString()), step["notes"]);

        if (step.hasProperty("tempos"))
            return tempos(scriptFolder.getChildFile(step["tempos"].toString()), step["several"]);

        if (step.hasProperty("magenta"))
            return step["magenta"].toString() == "real" ? startRealMagenta() : startMagenta();

        if (step.hasProperty("commands")) {
            float loudestOfAll = 0.0f;
            const auto listen = [this, &loudestOfAll, turn = 0]() mutable {
                pump(++turn % 10 == 0 ? 80 : 8);
                const float loudest = card.takePeak();
                loudestOfAll = juce::jmax(loudestOfAll, loudest);
                return card.takeBroken() > 0 ? juce::String("the sound is no number")
                       : loudest > 2.0f      ? "the sound is far too loud"
                                             : juce::String();
            };
            const auto result = runCommandMonkey(session, step["commands"], step["seed"], true,
                                                 step["playing"] ? std::function<juce::String()>(listen) : std::function<juce::String()>());
            say("      " + juce::String(result.ran) + " ran, " + juce::String(result.refused) + " were refused, " + juce::String(result.undone) + " were undone and done again");
            if (step["playing"])
                say("      the loudest it got was " + juce::Decibels::toString(juce::Decibels::gainToDecibels(loudestOfAll)));
            for (const auto& problem : result.problems)
                say("      PROBLEM " + problem);
            return result.problems.isEmpty() ? juce::String() : juce::String(result.problems.size()) + " kinds left something behind";
        }

        if (step.hasProperty("recording"))
            return everyCommandWhileRecording(step["recording"], juce::jmax(1, static_cast<int>(step["of"])), step["cycle"]);

        if (step.hasProperty("ask")) {
            juce::StringArray lines;
            lines.addLines(scriptFolder.getChildFile(step["ask"].toString()).loadFileAsString());
            auto& line = main.getAskLine();
            for (const auto& words : lines) {
                if (words.trim().isEmpty())
                    continue;
                line.setTextForTest(words);
                const auto& rows = line.getList().filteredItems();
                say("      " + words.paddedRight(' ', 44) + (rows.empty() ? "- " + line.getList().footerText()
                                                            : (rows.front().kind == CommandSearchList::Kind::request ? "* " : "  ") + rows.front().label));
            }
            line.setTextForTest({});
            return {};
        }

        if (step.hasProperty("memory")) {
            say("      " + juce::String(memoryInUse(), 0) + " MB in use");
            return {};
        }

        if (step.hasProperty("monkey"))
            return monkey(step["monkey"], step["seed"], scriptFolder);

        if (step.hasProperty("sounds"))
            return makeSounds(step["sounds"], step["only"]);

        if (step.hasProperty("tape")) {
            const int length = step.getProperty("for", 8000);
            card.startTape(length / 1000.0);
            pump(length + 50);
            return card.writeTape(out.getChildFile(step["tape"].toString() + ".wav")) ? juce::String() : "the tape was not written";
        }

        if (step.hasProperty("sound"))
            return checkSound(step["sound"]);

        if (step.hasProperty("state"))
            return out.getChildFile(step["state"].toString() + ".json")
                           .replaceWithText(juce::JSON::toString(CommandService(session).getState()))
                       ? juce::String()
                       : "the state was not written";

        if (step.hasProperty("wait")) {
            pump(step["wait"]);
            return {};
        }

        if (step.hasProperty("until")) {
            const auto deadline = juce::Time::getMillisecondCounter()
                                  + static_cast<juce::uint32>(static_cast<int>(step.getProperty("for", 10000)));
            const auto isThere = [&] {
                const auto* target = find(step["until"].toString(), 0);
                return target != nullptr && target->isEnabled();
            };
            while (! isThere()) {
                if (juce::Time::getMillisecondCounter() > deadline)
                    return "it never showed";
                pump(50);
            }
            return {};
        }

        return step.hasProperty("note") ? juce::String() : "not a step";
    }

    juce::String checkSound(bool expected)
    {
        card.takePeak();
        pump(700);
        const auto level = card.takePeak();
        return (level > 0.001f) == expected ? juce::String()
                                            : "the loudest sample was " + juce::String(level, 5);
    }

    /** Prints what Kantus finds in a sung recording. */
    static juce::String hear(const juce::File& file, bool withNotes)
    {
        const auto found = AudioToMidiEngine::transcribeAudioFile(file);
        if (! found.ok)
            return found.error;

        const auto& grid = found.beatGrid;
        juce::StringArray chords, downbeats;
        for (const auto& chord : found.inferredChords)
            chords.add(chord.name + "@" + juce::String(chord.startBeat, 1));
        for (const double at : grid.downbeatSeconds)
            downbeats.add(juce::String(at, 2));
        say("      " + file.getFileNameWithoutExtension() + ": " + juce::String(grid.bpm, 2) + " bpm, "
            + juce::String(grid.numerator) + "/" + juce::String(grid.denominator) + ", "
            + found.keyEstimate.displayName + " (" + juce::String(found.keyEstimate.confidence, 2) + "), "
            + juce::String(static_cast<int>(found.notes.size())) + " notes, bars at " + downbeats.joinIntoString(" ")
            + ", " + chords.joinIntoString(" "));

        if (withNotes) {
            juce::StringArray notes;
            for (const auto& note : found.notes)
                notes.add(juce::String(note.startSeconds, 3) + "+" + juce::String(note.durationSeconds, 3) + ":" + juce::String(note.pitch));
            say("      notes " + notes.joinIntoString(" "));
        }
        return {};
    }

    /** Prints the tempo Kantus gives a song for each recording in a folder. */
    static juce::String tempos(const juce::File& folder, bool several)
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        auto files = folder.findChildFiles(juce::File::findFiles, false, "*.wav");
        files.sort();
        for (const auto& file : files) {
            const std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
            if (reader == nullptr)
                return "cannot read " + file.getFileName();
            juce::AudioBuffer<float> audio(2, static_cast<int>(reader->lengthInSamples));
            reader->read(&audio, 0, audio.getNumSamples(), 0, true, true);
            const auto tempo = findHeardTempo(audio, reader->sampleRate, 4, several);
            juce::StringArray beats;
            for (const double beat : AudioToMidiEngine::analyseBeatGrid(audio, reader->sampleRate, {}).beatSeconds)
                beats.add(juce::String(beat, 3));
            say("      " + file.getFileNameWithoutExtension() + ": "
                + (tempo.has_value() ? juce::String(tempo->bpm, 2) + " bpm, " + juce::String(tempo->beatsPerBar) + "/4, first bar at " + juce::String(tempo->firstBarSeconds, 3)
                                           + (tempo->barSeconds.empty() ? juce::String() : ", wanders over " + juce::String(static_cast<int>(tempo->barSeconds.size())) + " bars")
                                     : juce::String("not steady"))
                + ", beats " + beats.joinIntoString(" "));
        }
        return {};
    }

    /** Magenta that only plays back what it hears, without a graphics card. */
    /** Loading and compiling the model takes a minute or two. */
    juce::String startRealMagenta()
    {
        using State = komites::KomitesEngineService::State;
        auto* service = session.getKomitesService();
        if (service == nullptr)
            return "there is no Magenta in this session";

        service->ensureStarted();
        const auto deadline = juce::Time::getMillisecondCounter() + 240000u;
        while (service->getStatus().state != State::ready) {
            const auto status = service->getStatus();
            if (status.state == State::notSetUp || status.state == State::stopped || juce::Time::getMillisecondCounter() > deadline)
                return "Magenta is not ready: " + status.message;
            pump(200);
        }
        return {};
    }

    //==============================================================================
    /** What opens a file window, the web, a device, a connection or the real engine. */
    static bool reachesOutside(const juce::String& words)
    {
        static const std::regex outside("open|import|load|browse|locate|file[.]save|save as|^ *save *$|bounce|export|explorer|folder|download|hex|install|connect|"
                                        "scan|settings|quit|get |stems|choose|mp3|website|new song|recent|plugins",
                                        std::regex::icase | std::regex::optimize);
        return std::regex_search(words.toStdString(), outside);
    }

    static bool mayTouch(juce::Component& target)
    {
        for (auto* c = &target; c != nullptr; c = c->getParentComponent())
            if ((c == &target || dynamic_cast<juce::TopLevelWindow*>(c) != nullptr || dynamic_cast<juce::Button*>(c) != nullptr)
                && reachesOutside(textOf(*c) + " " + titleOf(*c)))
                return false;
        if (auto* hint = dynamic_cast<juce::TooltipClient*>(&target); hint != nullptr && hint->getTooltip().containsIgnoreCase("choose one"))
            return false; // a drop area opens a file window when it is clicked
        return true;
    }

    static bool isMenu(juce::Component& window) { return juce::String(typeid(window).name()).contains("MenuWindow"); }

    /** What the newest undo step changed in the song's data, in a few words. */
    struct ChangeLog final : juce::ValueTree::Listener {
        juce::ValueTree song;
        juce::StringArray what;
        juce::UndoManager* history = nullptr;
        juce::int64 step = 0;

        void follow(const juce::ValueTree& state)
        {
            what.clear();
            if (song == state)
                return;
            song.removeListener(this);
            song = state;
            song.addListener(this);
        }
        void note(const juce::String& words)
        {
            // A change is heard of before it is in the history, so the last one belongs to the new step.
            if (const auto now = history->getTimeOfUndoTransaction().toMilliseconds(); std::exchange(step, now) != now && what.size() > 1)
                what.removeRange(0, what.size() - 1);
            if (what.size() >= 8)
                what.remove(what.size() - 1);
            what.addIfNotAlreadyThere(words);
        }
        void valueTreePropertyChanged(juce::ValueTree& tree, const juce::Identifier& name) override { note(tree.getType() + "." + name); }
        void valueTreeChildAdded(juce::ValueTree& parent, juce::ValueTree& child) override { note(parent.getType() + " + " + child.getType()); }
        void valueTreeChildRemoved(juce::ValueTree& parent, juce::ValueTree& child, int) override { note(parent.getType() + " - " + child.getType()); }
        void valueTreeChildOrderChanged(juce::ValueTree& parent, int, int) override { note(parent.getType() + " sorted"); }
        ~ChangeLog() override { song.removeListener(this); }
    };

    juce::String monkey(int count, int seed, const juce::File& scriptFolder)
    {
        juce::Random random(seed);
        const auto pick = [&random](const auto& list) -> decltype(auto) { return list[static_cast<std::size_t>(random.nextInt(static_cast<int>(list.size())))]; };
        static const std::vector<juce::String> words {
            "tempo 92", "tempo 140", "a slow funk groove at 92 bpm", "add bass", "add a dreamy music box", "chords Am F C G", "chords C | Dm G",
            "verse from bar 1", "chorus from bar 5", "put a 4 bar bridge after the verse", "copy the verse to the end", "move the chorus before the verse",
            "play the verse twice", "rename the verse to Big Part", "add a piano", "record vocals", "mute the drums", "solo the bass", "turn off all solos",
            "drums a bit quieter", "pan the bass left", "add reverb to the vocals", "add an echo", "loop the verse", "loop bars 1 to 4", "stop looping",
            "3/4", "4/4", "go to bar 9", "back to the start", "undo", "redo", "try another", "change the bass to slap bass", "x", "Am7 | F", "-6", "12",
        };
        static const std::vector<juce::String> plainKeys { "escape", "escape", "return", "tab", "spacebar", "delete", "backspace", "cursor left",
                                                           "cursor right", "cursor up", "cursor down", "home", "end", "ctrl + z", "ctrl + shift + z" };
        std::vector<const commands::CommandSpec*> usual;
        for (const auto& command : main.getCommandRegistry().all())
            if (! command.needsArguments && ! command.id.startsWith("kantus.audio.") && ! reachesOutside(command.id + " " + command.label))
                usual.push_back(&command);

        const auto song = out.getChildFile("monkey").withFileExtension("kantus");
        int slow = 0;
        double memory = memoryInUse();
        std::set<juce::int64> nameless; // when each undo step without a name began
        ChangeLog changes;

        for (int turn = 1; turn <= count; ++turn) {
            if (const double now = memoryInUse(); now > memory + 150.0) {
                say("      MEMORY from " + juce::String(memory, 0) + " to " + juce::String(now, 0) + " MB");
                memory = now;
#ifdef __SANITIZE_ADDRESS__
                constexpr double most = 9000.0; // the memory checker keeps what was freed for a while
#else
                constexpr double most = 2500.0; // a sampled grand piano takes 1.3
#endif
                if (now > most)
                    return "it took more than " + juce::String(most / 1000.0, 1) + " GB of memory";
            }
            auto windows = windowsFrontToBack();
            if (windows.empty())
                return "every window is gone";
            const auto started = juce::Time::getMillisecondCounter();
            changes.history = &session.getEdit().getUndoManager();
            changes.follow(session.getEdit().state);
            const auto tell = [&](const juce::String& what) { say("      " + juce::String(turn).paddedLeft(' ', 4) + "  " + what); };
            const auto placeIn = [&random](juce::Component& window) {
                return juce::Point<float>(static_cast<float>(random.nextInt(juce::jmax(1, window.getWidth()))),
                                          static_cast<float>(random.nextInt(juce::jmax(1, window.getHeight()))));
            };
            const auto hit = [](juce::Component& window, juce::Point<float> at) { return window.getComponentAt(at.toInt()); };
            const auto keys = [&random] {
                auto* step = new juce::DynamicObject();
                for (const auto* name : { "ctrl", "shift", "alt" })
                    if (random.nextInt(8) == 0)
                        step->setProperty(name, true);
                return step;
            };

            auto* front = windows.front();
            auto* window = random.nextInt(4) == 0 ? pick(windows) : front;
            const int kind = random.nextInt(100);

            if (isMenu(*front) && random.nextInt(10) < 8) {
                std::vector<juce::Component*> all;
                for (auto* menu : windows)
                    if (isMenu(*menu))
                        collect(*menu, all);
                juce::StringArray items;
                for (auto* c : all)
                    if (auto* handler = c->getAccessibilityHandler();
                        handler != nullptr && handler->getRole() == juce::AccessibilityRole::menuItem && ! reachesOutside(handler->getTitle()))
                        items.add(handler->getTitle());
                if (items.isEmpty()) {
                    tell("escape from a menu");
                    key("escape");
                } else {
                    const auto item = items[random.nextInt(items.size())];
                    tell("item " + item);
                    chooseItem(item);
                }
            } else if (kind < 30) {
                std::vector<juce::Component*> all, usable;
                collect(*window, all);
                for (auto* c : all)
                    if ((dynamic_cast<juce::Button*>(c) != nullptr || dynamic_cast<juce::ComboBox*>(c) != nullptr
                         || dynamic_cast<juce::TextEditor*>(c) != nullptr || dynamic_cast<juce::Slider*>(c) != nullptr)
                        && c->isEnabled() && isOnTop(*c) && mayTouch(*c))
                        usable.push_back(c);
                if (! usable.empty()) {
                    auto* c = pick(usable);
                    tell("click \"" + textOf(*c) + "\" [" + titleOf(*c) + "] in " + window->getName());
                    press(*window, window->getLocalPoint(c, c->getLocalBounds().getCentre()).toFloat(), {}, {});
                }
            } else if (kind < 62) {
                const auto from = placeIn(*window);
                auto* c = hit(*window, from);
                const bool drags = kind >= 46;
                auto to = placeIn(*window);
                if (random.nextBool()) // most drags are short
                    to = from + (to - from) * 0.1f;
                auto* step = keys();
                const juce::var held(step);
                const bool writes = c != nullptr && dynamic_cast<juce::TextEditor*>(c) != nullptr;
                if (! drags && ! writes && random.nextInt(4) == 0)
                    step->setProperty("right", true);
                if (! drags && random.nextInt(6) == 0)
                    step->setProperty("double", true);
                if (c != nullptr && mayTouch(*c)) {
                    tell((drags ? "drag " + from.toString() + " to " + to.toString() : "press " + from.toString()) + " "
                         + juce::JSON::toString(held, true) + " on " + juce::String(typeid(*c).name()).fromLastOccurrenceOf("::", false, false)
                         + " in " + window->getName());
                    press(*window, from, drags ? std::optional<juce::Point<float>>(to) : std::nullopt, held);
                }
            } else if (kind < 80) {
                auto* focused = juce::Component::getCurrentlyFocusedComponent();
                if (focused == nullptr || mayTouch(*focused)) {
                    auto what = pick(plainKeys);
                    if (const auto* command = pick(usual); random.nextInt(3) > 0 && ! command->shortcuts.empty())
                        what = command->shortcuts.front().getTextDescription();
                    // The clipboard belongs to the person at this computer.
                    if (! (dynamic_cast<juce::TextEditor*>(focused) != nullptr && (what == "ctrl + C" || what == "ctrl + X"))) {
                        tell("key " + what);
                        key(what);
                    }
                }
            } else if (kind < 90) {
                const auto* command = pick(usual);
                tell("run " + command->id);
                main.getCommandRegistry().invoke(command->id);
            } else if (kind < 96) {
                const auto what = pick(words);
                tell("type " + what);
                if (dynamic_cast<juce::TextEditor*>(juce::Component::getCurrentlyFocusedComponent()) == nullptr || random.nextBool())
                    main.getCommandRegistry().invoke("kantus.auris.ask");
                pump(20);
                type(what);
                pump(60);
                key("return");
            } else if (kind < 97) {
                tell("save, start a new song and open the saved one");
                main.saveToFileForTest(song, true);
                pump(150);
                if (random.nextBool())
                    main.startEmptySong();
                main.openProjectFileForTest(song);
            } else if (kind < 98) {
                tell("the microphone hears something");
                card.hear(scriptFolder.getChildFile("hum.wav"));
            } else if (window != main.getTopLevelComponent()) {
                if (auto* titled = dynamic_cast<juce::DocumentWindow*>(window)) {
                    tell("close " + window->getName());
                    titled->closeButtonPressed();
                }
            }

            pump(random.nextInt(12) == 0 ? 400 : 15);
            if (auto& history = session.getEdit().getUndoManager(); history.canUndo() && history.getUndoDescription().isEmpty()
                && nameless.insert(history.getTimeOfUndoTransaction().toMilliseconds()).second)
                say("      NAMELESS undo step: " + changes.what.joinIntoString(", "));
            if (const auto took = juce::Time::getMillisecondCounter() - started; took > 2500) {
                ++slow;
                say("      SLOW " + juce::String(took) + " ms");
            }
        }

        return slow > 0 ? juce::String(slow) + " of them took longer than 2.5 s" : juce::String();
    }

    /** What a recording is worth most for: whatever else is pressed meanwhile, it ends up in the song. */
    juce::String everyCommandWhileRecording(int first, int every, bool cycle)
    {
        const auto song = out.getChildFile("recording").withFileExtension("kantus");
        main.saveToFileForTest(song, true);

        // These are meant to take the recording away.
        static const juce::StringArray takesAway { "kantus.edit.undo", "kantus.record.discard", "kantus.record.retry" };
        int lost = 0, number = 0;
        juce::String previous = "nothing";

        for (const auto& command : main.getCommandRegistry().all()) {
            if (command.needsArguments || command.id.startsWith("kantus.audio.") || reachesOutside(command.id + " " + command.label)
                || ++number % every != first % every)
                continue;

            main.openProjectFileForTest(song);
            pump(60);
            auto& transport = session.getEdit().getTransport();
            session.setCountInMode(RecordController::CountInMode::off());
            session.setCycleRangeBeats(0.0, 2.0);
            session.setCycleEnabled(cycle);
            session.setPositionBeats(0.0);
            std::set<te::EditItemID> before;
            for (auto* track : te::getAudioTracks(session.getEdit()))
                for (auto* clip : track->getClips())
                    before.insert(clip->itemID);

            session.toggleRecord(0);
            pump(600);
            const bool began = transport.isRecording();
            const bool enabled = main.getCommandRegistry().isEnabled(command.id);
            if (enabled)
                main.getCommandRegistry().invoke(command.id);
            pump(60);
            const bool goesOn = session.getEdit().getTransport().isRecording();
            pump(500);
            if (session.getEdit().getTransport().isRecording())
                session.stop();
            pump(150);

            // A lap of the cycle lasts a second here, and the takes of one folder count together.
            double seconds = 0.0;
            int regions = 0;
            for (auto* track : te::getAudioTracks(session.getEdit())) {
                for (auto* clip : track->getClips())
                    if (auto* wave = dynamic_cast<te::WaveAudioClip*>(clip); wave != nullptr && before.count(wave->itemID) == 0) {
                        ++regions;
                        seconds = juce::jmax(seconds, wave->getPosition().getLength().inSeconds());
                    }
            }
            const int takes = [this] {
                int count = 0;
                for (auto* track : te::getAudioTracks(session.getEdit()))
                    for (const auto& folder : session.getProjectController().getTakeFolders(*track))
                        count += static_cast<int>(folder.takes.size());
                return count;
            }();

            const auto found = juce::String(regions) + " regions, " + juce::String(takes) + " takes, " + juce::String(seconds, 2) + " s";
            const bool kept = regions > 0 && seconds > (goesOn && ! cycle ? 0.9 : 0.45);
            if (! began) {
                ++lost;
                say("      NOT BEGUN before " + command.id + ", after " + previous + " (" + session.getLastRecordStartError() + ")");
            }
            else if (enabled && ! kept && ! takesAway.contains(command.id)) {
                ++lost;
                say("      LOST by " + command.id + " (" + found + (goesOn ? ", it went on" : "") + ")");
            } else if (enabled && ! goesOn)
                say("      ended by " + command.id + " (" + found + ")");

            for (int i = 0; i < 2; ++i)
                key("escape");
            previous = command.id;
        }

        return lost > 0 ? juce::String(lost) + " commands lose a recording" : juce::String();
    }

    /** A few random things that a bad disk, another version or a hand could do to a song's file. */
    static juce::String damage(juce::XmlElement& song, juce::Random& random)
    {
        std::vector<std::pair<juce::XmlElement*, juce::XmlElement*>> all; // each with what holds it
        const std::function<void(juce::XmlElement&)> gather = [&](juce::XmlElement& parent) {
            for (auto* child : parent.getChildIterator()) {
                all.emplace_back(child, &parent);
                gather(*child);
            }
        };
        gather(song);
        if (all.empty())
            return {};

        auto [element, parent] = all[static_cast<std::size_t>(random.nextInt(static_cast<int>(all.size())))];
        const auto tag = element->getTagName();
        const int kind = random.nextInt(10);

        if (kind == 0) {
            parent->removeChildElement(element, true);
            return "without a " + tag;
        }
        if (kind == 1) {
            parent->addChildElement(new juce::XmlElement(*element));
            return "one more " + tag;
        }
        if (kind == 2) {
            auto& other = *all[static_cast<std::size_t>(random.nextInt(static_cast<int>(all.size())))].first;
            other.addChildElement(new juce::XmlElement(*element));
            return tag + " in " + other.getTagName();
        }
        if (element->getNumAttributes() == 0)
            return damage(song, random);

        const auto name = element->getAttributeName(random.nextInt(element->getNumAttributes()));
        if (kind == 3) {
            element->removeAttribute(name);
            return tag + " without " + name;
        }

        static const juce::StringArray values { "", "-1", "0", "1", "nan", "inf", "-1e30", "1e30", "99999999999999", "-7.5", "0.000001", "nothing", "\xe2\x99\xaa" };
        const auto value = values[random.nextInt(values.size())];
        element->setAttribute(name, value);
        return tag + "." + name + "=\"" + value + "\"";
    }

    /** Settings live in the sandbox that every test run gets, never in the user's own folder. */
    juce::String startWithDamagedSettings(int count, int seed)
    {
        const auto folder = AppPaths::roamingDir();
        if (! AppPaths::isSandboxed())
            return "the settings are not in the sandbox";

        std::vector<std::pair<juce::File, juce::String>> whole;
        for (const auto& file : folder.findChildFiles(juce::File::findFiles, false, "*.xml;*.json"))
            whole.emplace_back(file, file.loadFileAsString());

        juce::Random random(seed);
        for (int turn = 1; turn <= count; ++turn) {
            juce::StringArray what;
            for (const auto& [file, text] : whole) {
                auto now = text;
                const auto xml = file.hasFileExtension("xml") ? juce::parseXML(text) : nullptr;
                const int kind = random.nextInt(10);
                if (kind == 0) {
                    now = text.substring(0, random.nextInt(juce::jmax(1, text.length())));
                    what.add(file.getFileName() + " cut off");
                } else if (kind == 1) {
                    now = {};
                    what.add(file.getFileName() + " empty");
                } else if (xml != nullptr) {
                    for (int i = 1 + random.nextInt(8); --i >= 0;)
                        what.add(damage(*xml, random));
                    now = xml->toString();
                } else {
                    static const juce::StringArray pieces { "null", "-1", "1e30", "[]", "{}", "\"\"", "true", "nan", "," };
                    for (int i = 1 + random.nextInt(4); --i >= 0;) {
                        const int at = random.nextInt(juce::jmax(1, now.length()));
                        now = now.substring(0, at) + pieces[random.nextInt(pieces.size())] + now.substring(at + random.nextInt(12));
                    }
                    what.add(file.getFileName() + " garbled");
                }
                file.replaceWithText(now);
            }
            say("      " + juce::String(turn) + "  " + what.joinIntoString(", "));
            {
                AudioSession fresh(false);
                MainComponent view(fresh);
                view.setHeadlessDialogMode(true);
                view.setSize(1440, 900);
                view.startEmptySong();
                view.createComponentSnapshot(view.getLocalBounds());
                pump(30);
            }
        }

        for (const auto& [file, text] : whole)
            file.replaceWithText(text);
        return {};
    }

    juce::String openDamaged(const juce::File& song, int count, int seed)
    {
        const auto whole = juce::parseXML(song.getChildFile("project.tracktionedit"));
        if (whole == nullptr)
            return "there is no such song";

        juce::Random random(seed);
        const auto broken = out.getChildFile("damaged.kantus");
        int opened = 0, problems = 0;
        broken.deleteRecursively();
        song.copyDirectoryTo(broken);

        for (int turn = 1; turn <= count; ++turn) {
            juce::XmlElement copy(*whole);
            juce::StringArray what;
            for (int i = 1 + random.nextInt(5); --i >= 0;)
                what.add(damage(copy, random));
            auto text = copy.toString();
            if (random.nextInt(20) == 0) {
                text = text.substring(0, random.nextInt(text.length()));
                what.add("cut off");
            }
            say("      " + juce::String(turn) + "  " + what.joinIntoString(", "));
            broken.getChildFile("project.tracktionedit").replaceWithText(text);

            const auto started = juce::Time::getMillisecondCounter();
            opened += main.openProjectFileForTest(broken) ? 1 : 0;
            pump(60);
            card.takePeak();
            card.takeBroken();
            session.togglePlay();
            pump(250);
            const float loudest = card.takePeak();
            const int noNumbers = card.takeBroken();
            session.stop();
            pump(20);

            for (auto* window : windowsFrontToBack())
                if (window->isCurrentlyModal())
                    window->exitModalState(0);

            const auto wrong = noNumbers > 0                                              ? juce::String("the sound is no number")
                               : loudest > 2.0f                                           ? juce::String("the sound is far too loud")
                               : juce::Time::getMillisecondCounter() - started > 4000 ? juce::String("it took very long")
                                                                                          : juce::String();
            if (wrong.isNotEmpty()) {
                ++problems;
                say("      PROBLEM " + juce::String(turn) + ": " + wrong);
            }
        }

        say("      " + juce::String(opened) + " of " + juce::String(count) + " opened");
        return problems == 0 ? juce::String() : juce::String(problems) + " of them went wrong";
    }

    juce::String makeSounds(int count, const juce::var& only)
    {
        SoundPreviews previews(session);
        const auto folder = out.getChildFile("Magenta sounds");
        folder.createDirectory();
        juce::StringArray problems;

        for (int i = 0; i < komites::KomitesPresets::count() && count > 0; ++i) {
            const auto& sound = komites::KomitesPresets::all()[i];
            const auto kept = folder.getChildFile(SoundPreviews::fileFor(sound).getFileName());
            if (kept.existsAsFile() || (only.isArray() && ! only.getArray()->contains(sound.id)))
                continue;

            --count;
            bool done = false;
            juce::String problem;
            const auto from = juce::Time::getMillisecondCounter();
            previews.make(sound, [&](juce::String error) {
                problem = error;
                done = true;
            });
            while (! done && juce::Time::getMillisecondCounter() - from < 120000u)
                pump(50);
            if (! done)
                problem = "it took too long";
            if (problem.isEmpty() && ! SoundPreviews::fileFor(sound).copyFileTo(kept))
                problem = "it was not kept";
            std::cout << "      " << sound.label << ": " << (problem.isEmpty() ? juce::String(juce::Time::getMillisecondCounter() - from) + " ms" : problem) << std::endl;
            if (problem.isNotEmpty())
                problems.add(sound.label + ": " + problem);
        }

        return problems.joinIntoString("; ");
    }

    juce::String startMagenta()
    {
        auto* service = session.getKomitesService();
        if (service == nullptr)
            return "there is no Magenta in this session";

        juce::String error;
        if (! service->startWithChannelsOnlyForTesting(error))
            return error;

        auto* client = service->getClient();
        if (client == nullptr
            || ! magenta.start(client->getMappingName(), client->getEventName(), client->getPipeName(), {}, error))
            return error;
        return {};
    }

    AudioSession& session;
    MainComponent& main;
    SimulatedSoundCard& card;
    juce::File out;
    FakeKomitesEngine magenta;
};

} // namespace

/** A thread that does not stop in time is ended by force. If it holds a lock of Windows right then, the
    program can never close, so a walk says where that happened. */
class ForcedStopLogger final : public juce::Logger {
public:
    ForcedStopLogger() : previous(getCurrentLogger()) { setCurrentLogger(this); }
    ~ForcedStopLogger() override { setCurrentLogger(previous); }

    int stops() const { return count; }

private:
    void logMessage(const juce::String& message) override
    {
        if (message.contains("killing thread by force")) {
            ++count;
            say("FORCED: a thread was ended by force:\n" + juce::SystemStats::getStackBacktrace());
        }
    }

    juce::Logger* previous;
    std::atomic<int> count { 0 };
};

int runWalkthrough(const juce::StringArray& args)
{
    const int index = args.indexOf("--walk");
    if (index < 0 || index + 2 >= args.size()) {
        say("Usage: KantusTests --walk <script.json> <output folder>");
        return 2;
    }

    const auto here = juce::File::getCurrentWorkingDirectory();
    const auto scriptFile = here.getChildFile(args[index + 1].unquoted());
    const auto out = here.getChildFile(args[index + 2].unquoted());
    const auto script = juce::JSON::parse(scriptFile);
    if (! script["steps"].isArray()) {
        say("The script has no steps: " + scriptFile.getFullPathName());
        return 2;
    }

    out.createDirectory();

    const AppPaths::ScopedTestSandbox sandbox;

    // Before everything else, so that they also see a song that does not let go when the window closes.
    const ForcedStopLogger forcedStops;
    const HangWatch hangWatch(script.hasProperty("hang") ? static_cast<int>(script["hang"]) : 40);
    AudioSession session(false);
    SimulatedSoundCard card(session);
    auto* view = new MainComponent(session, Appearance::dark);
    const int width = script["size"].isArray() ? static_cast<int>(script["size"][0]) : 1440;
    const int height = script["size"].isArray() ? static_cast<int>(script["size"][1]) : 900;
    auto window = std::make_unique<WalkWindow>(view, width, height);

    if (! card.start())
        return 1;

    view->startEmptySong();
    view->grabKeyboardFocus();
    if (! view->hasKeyboardFocus(true))
        say("Note: the window did not get the keyboard.");

    juce::MessageManager::getInstance()->runDispatchLoopUntil(600);
    const int failures = Walker(session, *view, card, out).walk(script["steps"], scriptFile.getParentDirectory());
    say(failures == 0 ? "Every step worked." : juce::String(failures) + " steps failed.");

    window.reset();
    return failures;
}

} // namespace kantus::tests
