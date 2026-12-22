#include "ui/SoundPicker.h"

#include "engine/AudioSession.h"
#include "ui/KomitesUiModel.h"

#include <cmath>

namespace kantus {

namespace {

namespace space = norma::core::space;

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

constexpr const char* kAtRest = "Listen plays a few bars. The first time, Magenta has to be on.";

} // namespace

//==============================================================================
SoundPicker::SoundPicker(AudioSession* session, NormaLookAndFeel& lookAndFeel) : laf(lookAndFeel), cards(lookAndFeel)
{
    cards.addSearch("Search the sounds");
    cards.onChoose = [this](const juce::String& id) {
        if (onChoose)
            onChoose(id);
    };
    cards.onAccept = [this] {
        if (onAccept)
            onAccept();
    };
    cards.onOwnMenu = [this](const juce::String& id) { showOwnMenu(id); };
    addAndMakeVisible(cards);

    if (session != nullptr) {
        previews = std::make_unique<SoundPreviews>(*session);
        previews->onChange = [this] { showListening(); };
        cards.onListen = [this](const juce::String& id) {
            if (const auto* sound = komites::KomitesPresets::find(id))
                previews->listen(*sound);
        };
        line = kAtRest;
    }

    nameField.setTitle("Name");
    nameField.setTextToShowWhenEmpty("Its name", NormaLookAndFeel::colour(laf.theme().text_tertiary));
    NormaLookAndFeel::makeField(nameField);
    nameField.onReturnKey = [this] { yesButton.onClick(); };
    nameField.onEscapeKey = [this] { endAsking(); };
    yesButton.onClick = [this] {
        const auto name = nameField.getText().trim();
        if (nameField.isVisible() && name.isEmpty()) {
            nameField.grabKeyboardFocus();
            return;
        }
        const auto run = answer;
        if (run != nullptr && run(name))
            endAsking();
    };
    noButton.onClick = [this] { endAsking(); };
    addChildComponent(nameField);
    addChildComponent(yesButton);
    addChildComponent(noButton);

    refresh();
}

SoundPicker::~SoundPicker() = default;

void SoundPicker::refresh()
{
    std::vector<CardChoice> choices;
    const auto add = [&](const komites::KomitesPreset& sound, const juce::String& family) {
        // "Oud, oud" says nothing: then the second line is its group.
        const bool sameWords = sound.prompt.equalsIgnoreCase(sound.label);
        choices.push_back({ sound.id, family, sound.label, sameWords ? family : sound.prompt, previews != nullptr, sound.own });
    };

    for (const auto* sound : komites::KomitesPresets::own())
        add(*sound, "Mine");
    for (const auto& group : komites::ui::presetGroups())
        for (const auto* sound : group.presets)
            add(*sound, group.family);
    cards.setChoices(std::move(choices));
}

void SoundPicker::say(const juce::String& text)
{
    line = text;
    repaint(lineBounds());
}

void SoundPicker::showListening()
{
    const auto state = previews->getState();
    cards.setListening(previews->getSoundId(), state == SoundPreviews::State::making    ? CardPicker::Listening::making
                                               : state == SoundPreviews::State::playing ? CardPicker::Listening::playing
                                                                                        : CardPicker::Listening::no);
    if (answer != nullptr)
        return;

    const auto* sound = komites::KomitesPresets::find(previews->getSoundId());
    const auto name = sound != nullptr ? sound->label : juce::String();
    say(state == SoundPreviews::State::making    ? "Magenta is playing " + name + " for you. This takes a few seconds, once."
        : state == SoundPreviews::State::playing ? "This is " + name + "."
        : previews->getError().isNotEmpty()      ? previews->getError()
                                                 : juce::String(kAtRest));
}

//==============================================================================
void SoundPicker::ask(const juce::String& question, const juce::String& yes, bool withName, const juce::String& name,
                      std::function<bool(const juce::String&)> onYes)
{
    answer = std::move(onYes);
    yesButton.setButtonText(yes);
    laf.makeMain(yesButton);
    nameField.setText(name, false);
    nameField.setVisible(withName);
    yesButton.setVisible(true);
    noButton.setVisible(true);
    say(question);
    resized();
    if (withName) {
        nameField.grabKeyboardFocus();
        nameField.selectAll();
    }
}

void SoundPicker::endAsking()
{
    answer = nullptr;
    for (auto* part : std::initializer_list<juce::Component*> { &nameField, &yesButton, &noButton })
        part->setVisible(false);
    if (previews != nullptr)
        showListening();
    else
        say({});
    resized();
}

void SoundPicker::save(komites::KomitesPreset sound)
{
    ask("Save it as", "Save", true, {}, [this, sound](const juce::String& name) mutable {
        sound.label = name;
        const auto id = komites::KomitesPresets::save(sound);
        if (id.isEmpty()) {
            say("It could not be saved.");
            return false;
        }
        refresh();
        cards.choose(id);
        if (onChoose)
            onChoose(id);
        if (onListChanged)
            onListChanged();
        return true;
    });
}

void SoundPicker::startRename(const juce::String& id)
{
    const auto* sound = komites::KomitesPresets::find(id);
    if (sound == nullptr || ! sound->own)
        return;
    ask("Call it", "Rename", true, sound->label, [this, id](const juce::String& name) {
        if (! komites::KomitesPresets::rename(id, name))
            return false;
        refresh();
        cards.choose(id);
        if (onListChanged)
            onListChanged();
        return true;
    });
}

void SoundPicker::startRemove(const juce::String& id)
{
    const auto* sound = komites::KomitesPresets::find(id);
    if (sound == nullptr || ! sound->own)
        return;
    ask("Delete " + sound->label + "? Players that use it keep their sound.", "Delete", false, {}, [this, id](const juce::String&) {
        if (previews != nullptr) {
            previews->stop();
            if (const auto* gone = komites::KomitesPresets::find(id))
                SoundPreviews::fileFor(*gone).deleteFile();
        }
        if (! komites::KomitesPresets::remove(id))
            return false;
        refresh();
        if (onListChanged)
            onListChanged();
        return true;
    });
}

void SoundPicker::showOwnMenu(const juce::String& id)
{
    juce::PopupMenu menu;
    juce::Component::SafePointer<SoundPicker> safe(this);
    menu.addItem("Rename...", [safe, id] {
        if (safe != nullptr)
            safe->startRename(id);
    });
    menu.addItem("Delete...", [safe, id] {
        if (safe != nullptr)
            safe->startRemove(id);
    });
    menu.setLookAndFeel(&laf);
    menu.showMenuAsync(juce::PopupMenu::Options().withMousePosition());
}

//==============================================================================
juce::Rectangle<int> SoundPicker::lineBounds() const
{
    return getLocalBounds().removeFromBottom(px(norma::core::size::controlSm));
}

void SoundPicker::resized()
{
    auto area = getLocalBounds();
    auto row = area.removeFromBottom(px(norma::core::size::controlSm));
    area.removeFromBottom(px(space::s8));
    cards.setBounds(area);

    if (answer == nullptr)
        return;
    noButton.setBounds(row.removeFromRight(laf.fittedWidth(noButton)));
    row.removeFromRight(px(space::s8));
    yesButton.setBounds(row.removeFromRight(laf.fittedWidth(yesButton)));
    row.removeFromRight(px(space::s8));
    if (nameField.isVisible())
        nameField.setBounds(row.withTrimmedLeft(px(space::s48 * 1.75f)));
}

void SoundPicker::paint(juce::Graphics& g)
{
    auto row = lineBounds();
    if (answer != nullptr)
        row.setRight(nameField.isVisible() ? nameField.getX() : yesButton.getX());
    g.setFont(laf.makeFont(norma::core::text::label));
    g.setColour(NormaLookAndFeel::colour(answer != nullptr ? laf.theme().text_primary : laf.theme().text_tertiary));
    g.drawText(line, row, juce::Justification::centredLeft, true);
}

void SoundPicker::lookAndFeelChanged()
{
    laf.makeMain(yesButton);
    repaint();
}

//==============================================================================
SoundWindow::SoundWindow(AudioSession& session, NormaLookAndFeel& lookAndFeel, const juce::String& playerName,
                         const juce::String& currentSound)
    : laf(lookAndFeel), picker(&session, lookAndFeel), saveButton("Save " + playerName + "'s sound")
{
    picker.choose(currentSound);
    picker.onAccept = [this] { use(); };
    picker.onChoose = [this](const juce::String&) { useButton.setEnabled(true); };
    addAndMakeVisible(picker);

    useButton.setEnabled(currentSound.isNotEmpty());
    useButton.onClick = [this] { use(); };
    closeButton.onClick = [this] { close(); };
    saveButton.setTooltip("Keeps its words, its part and how it plays under a name of your own, for any song");
    saveButton.onClick = [this] {
        if (onAskForSound)
            picker.save(onAskForSound());
    };
    for (auto* button : { &useButton, &closeButton, &saveButton })
        addAndMakeVisible(*button);

    laf.makeMain(useButton, true);
    setSize(px(space::s48 * 15.0f), px(space::s48 * 11.5f));
}

void SoundWindow::parentHierarchyChanged()
{
    // Typing searches at once.
    juce::Component::SafePointer<SoundWindow> safeThis(this);
    juce::MessageManager::callAsync([safeThis] {
        if (safeThis != nullptr && safeThis->isShowing())
            if (auto* field = safeThis->picker.getCards().getSearchField())
                field->grabKeyboardFocus();
    });
}

void SoundWindow::use()
{
    const auto id = picker.getChosen();
    if (id.isEmpty())
        return;
    if (onUse)
        onUse(id);
    close();
}

void SoundWindow::close()
{
    if (auto* window = findParentComponentOfClass<juce::DialogWindow>())
        window->closeButtonPressed();
}

void SoundWindow::paint(juce::Graphics& g)
{
    g.fillAll(NormaLookAndFeel::colour(laf.theme().surface_chrome));
}

void SoundWindow::resized()
{
    auto area = getLocalBounds().reduced(px(space::s16));
    auto row = area.removeFromBottom(px(norma::core::size::controlMd));
    saveButton.setBounds(row.removeFromLeft(laf.fittedWidth(saveButton)));
    laf.placeButtons(row, { &useButton, &closeButton });
    area.removeFromBottom(px(space::s12));
    picker.setBounds(area);
}

void SoundWindow::lookAndFeelChanged()
{
    laf.makeMain(useButton, true);
    repaint();
}

} // namespace kantus
