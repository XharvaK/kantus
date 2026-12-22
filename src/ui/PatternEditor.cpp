#include "ui/PatternEditor.h"

#include "engine/AudioSession.h"
#include "engine/ProjectController.h"
#include "engine/TempoGrid.h"
#include "engine/UndoScope.h"
#include "ui/NoteNames.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

constexpr int kPlayheadHz = 30;
/** The region is read again this often, in timer ticks: Undo and Auris change it too. */
constexpr int kTicksPerRefresh = 6;
constexpr double kBeatEpsilon = 1.0e-6;

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

constexpr const char* kNoteNames[] { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };

} // namespace

PatternEditor::PatternEditor(AudioSession& audioSession, NormaLookAndFeel& lookAndFeel, const juce::String& id)
    : session(audioSession), laf(lookAndFeel), clipId(id), grid(lookAndFeel)
{
    setLookAndFeel(&laf);

    const auto setUpLabel = [this](juce::Label& label, const juce::String& text) {
        label.setText(text, juce::dontSendNotification);
        label.setFont(laf.makeFont(norma::core::text::label));
        label.setBorderSize({});
        addAndMakeVisible(label);
    };

    beatBox.setTextWhenNothingSelected("Start from a beat");
    beatBox.setTitle("Start from a beat");
    beatBox.setTooltip("Puts a beat on the grid. Then change what you like.");
    int item = 1;
    for (const auto& beat : PatternKit::beats())
        beatBox.addItem(beat.name, item++);
    beatBox.onChange = [this] {
        const int chosen = beatBox.getSelectedId();
        // The list is a set of starting points, so it goes back to its name.
        beatBox.setSelectedId(0, juce::dontSendNotification);
        if (chosen > 0)
            startBeat(PatternKit::beats()[static_cast<std::size_t>(chosen - 1)].id);
        backToGrid();
    };
    addChildComponent(beatBox);

    setUpLabel(keyLabel, "Key");
    for (int pc = 0; pc < 12; ++pc)
        rootBox.addItem(kNoteNames[pc], pc + 1);
    item = 1;
    for (const auto& scale : PatternKit::scales())
        scaleBox.addItem(scale.name, item++);
    rootBox.setTitle("Key");
    scaleBox.setTitle("Scale");
    scaleBox.setTextWhenNothingSelected("Scale");
    for (auto* box : { &rootBox, &scaleBox }) {
        box->setTooltip("The rows are the notes of this key. The steps stay where they are.");
        box->onChange = [this] {
            setKey({ juce::jmax(0, rootBox.getSelectedId() - 1), juce::jmax(0, scaleBox.getSelectedId() - 1) });
            backToGrid();
        };
        addChildComponent(*box);
    }

    setUpLabel(lengthLabel, "Length");
    for (const int bars : { 1, 2, 4 })
        barsBox.addItem(bars == 1 ? "1 bar" : juce::String(bars) + " bars", bars);
    barsBox.setTitle("Length");
    barsBox.setTooltip("How many bars before the pattern starts again");
    barsBox.onChange = [this] {
        setBars(barsBox.getSelectedId());
        backToGrid();
    };
    addAndMakeVisible(barsBox);

    clearButton.setTooltip("Turn every step off");
    clearButton.onClick = [this] {
        clearSteps();
        backToGrid();
    };
    addAndMakeVisible(clearButton);
    playButton.setTooltip("Play the song from the start of this region (Space)");
    playButton.onClick = [this] {
        playOrStop();
        backToGrid();
    };
    laf.makeMain(playButton);
    addAndMakeVisible(playButton);

    grid.onPatternEdited = [this](const PatternRegion::Pattern& pattern, const juce::String& undoName) { write(pattern, undoName); };
    grid.onHear = [this](int note, int velocity) {
        if (auto* target = track(); target != nullptr && onHear)
            onHear(*target, note, velocity);
    };
    grid.onRowMenu = [this](int row, juce::Point<int> position) {
        makeRowMenu(row).showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea({ position.x, position.y, 1, 1 }));
    };
    grid.nameForNote = [this](int note) {
        // Asking a kit for a name looks at its files, so the answer is kept until the next refresh.
        auto found = names.find(note);
        if (found == names.end())
            found = names.emplace(note, PatternKit::nameOf(track(), note)).first;
        return found->second;
    };
    grid.setStepSelectedCallback([this](int, int) { showStep(); });
    addAndMakeVisible(grid);

    addSlider(loudnessLabel, loudness, "Loudness", "Change Loudness of Step");
    loudness.setRange(1.0, 127.0, 1.0);
    addSlider(lengthOfNoteLabel, noteLength, "Note length", "Change Note Length of Step");
    noteLength.setRange(0.1, 2.0, 0.05);
    noteLength.setTooltip("1 lasts until the next step");
    addSlider(chanceLabel, chance, "Chance", "Change Chance of Step");
    chance.setRange(0.0, 100.0, 1.0);
    chance.setTextValueSuffix("%");
    chance.setTooltip("How often the step plays");
    addSlider(notesLabel, notesInStep, "Repeats", "Change Repeats of Step");
    notesInStep.setRange(1.0, 8.0, 1.0);
    notesInStep.setTooltip("How many times the note plays within the step. More than one makes a roll.");

    wholeRow.setTooltip("The sliders change every step of the row");
    wholeRow.onClick = [this] { showStep(); };
    addAndMakeVisible(wholeRow);

    setUpLabel(hint, {});
    hint.setMinimumHorizontalScale(1.0f);

    notesButton.setTooltip("Makes an ordinary region that you edit in the piano roll");
    notesButton.onClick = [this] {
        // The answer closes this window, so it waits until the click is over.
        juce::MessageManager::callAsync([safe = juce::Component::SafePointer<PatternEditor>(this)] {
            if (safe != nullptr && safe->onTurnIntoNotes)
                safe->onTurnIntoNotes(safe->clipId);
        });
    };
    addAndMakeVisible(notesButton);

    refresh();

    const auto size = StepSequencerView::preferredSize();
    setSize(size.x + 2 * px(norma::core::space::s16),
            size.y + 2 * px(norma::core::space::s16) + 2 * px(norma::core::size::controlMd) + px(norma::core::space::s20 + norma::core::size::controlMd)
                + 3 * px(norma::core::space::s12));
    resized();
    startTimerHz(kPlayheadHz);
}

PatternEditor::~PatternEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void PatternEditor::lookAndFeelChanged()
{
    for (auto* label : { &lengthLabel, &keyLabel, &hint, &loudnessLabel, &lengthOfNoteLabel, &chanceLabel, &notesLabel })
        label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(laf.theme().text_secondary));
    repaint();
}

void PatternEditor::addSlider(juce::Label& label, juce::Slider& slider, const juce::String& name, const juce::String& undoName)
{
    label.setText(name, juce::dontSendNotification);
    label.setFont(laf.makeFont(norma::core::text::label));
    label.setBorderSize({});
    addAndMakeVisible(label);

    slider.setTitle(name);
    slider.setSliderStyle(juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, px(norma::core::space::s48), px(norma::core::size::controlSm));
    // The grid follows the drag, and the song changes once, when the mouse lets go.
    slider.onValueChange = [this, &slider, undoName] {
        const auto next = withSliders(slider);
        if (slider.isMouseButtonDown() && juce::Component::getCurrentlyModalComponent() == nullptr)
            grid.setPattern(next);
        else
            write(next, undoName);
    };
    slider.onDragEnd = [this, &slider, undoName] { write(withSliders(slider), undoName); };
    addAndMakeVisible(slider);
}

//==============================================================================
te::MidiClip* PatternEditor::clip() const
{
    auto* found = dynamic_cast<te::MidiClip*>(te::findClipForID(session.getEdit(), te::EditItemID::fromString(clipId)));
    return found != nullptr && PatternRegion::isPatternClip(*found) ? found : nullptr;
}

te::AudioTrack* PatternEditor::track() const
{
    auto* region = clip();
    return region != nullptr ? dynamic_cast<te::AudioTrack*>(region->getTrack()) : nullptr;
}

double PatternEditor::beatsPerBar() const
{
    auto* region = clip();
    if (region == nullptr)
        return 4.0;
    const auto& sequence = region->edit.tempoSequence;
    const int bar = tempoGrid::barNumberForBeat(sequence, region->getStartBeat().inBeats() + kBeatEpsilon);
    return tempoGrid::beatForBarNumber(sequence, bar + 1) - tempoGrid::beatForBarNumber(sequence, bar);
}

bool PatternEditor::refresh()
{
    auto* region = clip();
    const auto pattern = region != nullptr ? PatternRegion::patternOf(*region) : std::nullopt;
    if (! pattern.has_value())
        return false;

    auto* target = track();
    const bool drums = target != nullptr && PatternKit::playsDrums(*target);
    std::map<int, juce::String> next;
    for (const auto& row : pattern->rows)
        if (row.note >= 0)
            next.emplace(row.note, PatternKit::nameOf(target, row.note));

    const bool sameLook = drums == isDrums && next == names && *pattern == grid.getPattern() && isShowing();
    isDrums = drums;
    if (names != next) {
        names = std::move(next);
        grid.repaint();
    }
    grid.setBeatsPerBar(beatsPerBar());
    grid.setPattern(*pattern);

    if (! sameLook) {
        // A row that is not there can't be the chosen one.
        if (pattern->rows[static_cast<std::size_t>(grid.getSelectedRow())].note < 0)
            grid.setSelectedCell(0, 0);
        showTopRow();
        showStep();
        resized();
    }
    return true;
}

void PatternEditor::showTopRow()
{
    const auto& pattern = grid.getPattern();
    beatBox.setVisible(isDrums);
    for (auto* part : std::initializer_list<juce::Component*> { &keyLabel, &rootBox, &scaleBox })
        part->setVisible(! isDrums);

    const auto key = PatternKit::keyOfRows(pattern);
    rootBox.setSelectedId(key.has_value() ? key->rootPc + 1 : 0, juce::dontSendNotification);
    scaleBox.setSelectedId(key.has_value() ? key->scale + 1 : 0, juce::dontSendNotification);

    const int bars = PatternKit::barsOf(pattern, beatsPerBar());
    if (barsBox.indexOfItemId(bars) < 0)
        barsBox.addItem(juce::String(bars) + " bars", bars);
    // More steps than the grid holds: a bar of 5/4 has 20, so four bars don't fit.
    for (int i = 0; i < barsBox.getNumItems(); ++i)
        barsBox.setItemEnabled(barsBox.getItemId(i), barsBox.getItemId(i) * beatsPerBar() * PatternKit::kStepsPerBeat <= PatternRegion::kStepCount);
    barsBox.setSelectedId(bars, juce::dontSendNotification);
}

void PatternEditor::showStep()
{
    const auto& row = grid.getPattern().rows[static_cast<std::size_t>(grid.getSelectedRow())];
    const auto& step = row.steps[static_cast<std::size_t>(grid.getSelectedStep())];
    const bool rowHasSteps = std::any_of(row.steps.begin(), row.steps.end(), [](const auto& s) { return s.enabled; });
    const bool canChange = wholeRow.getToggleState() ? rowHasSteps : step.enabled;

    // The whole row shows what its first note has.
    const auto first = std::find_if(row.steps.begin(), row.steps.end(), [](const auto& s) { return s.enabled; });
    const auto& shown = ! step.enabled && wholeRow.getToggleState() && first != row.steps.end() ? *first : step;

    loudness.setValue(shown.velocity, juce::dontSendNotification);
    noteLength.setValue(shown.gate, juce::dontSendNotification);
    chance.setValue(shown.probability, juce::dontSendNotification);
    notesInStep.setValue(shown.ratchet, juce::dontSendNotification);
    for (auto* slider : { &loudness, &noteLength, &chance, &notesInStep })
        slider->setEnabled(canChange);
    wholeRow.setEnabled(rowHasSteps);

    const auto& rows = grid.getPattern().rows;
    const bool isEmpty = std::none_of(rows.begin(), rows.end(), [](const auto& r) {
        return std::any_of(r.steps.begin(), r.steps.end(), [](const auto& s) { return s.enabled; });
    });
    clearButton.setEnabled(! isEmpty);
    hint.setText(isEmpty ? (isDrums ? "Click or drag to place notes, or start from a beat." : "Click or drag to place notes.") : juce::String(),
                 juce::dontSendNotification);
}

//==============================================================================
void PatternEditor::write(const PatternRegion::Pattern& pattern, const juce::String& undoName)
{
    auto* region = clip();
    if (region == nullptr)
        return;

    const auto clean = PatternRegion::normalised(pattern);
    if (const auto stored = PatternRegion::patternOf(*region); stored.has_value() && *stored == clean) {
        grid.setPattern(clean);
        return;
    }

    PatternRegion::write(*region, clean, undoName);
    refresh();
    showTopRow();
    showStep();
    if (onSongChanged)
        onSongChanged();
}

void PatternEditor::backToGrid()
{
    // A list that keeps the keyboard would take the arrow keys and choose something else.
    if (isShowing())
        grid.grabKeyboardFocus();
}

PatternRegion::Pattern PatternEditor::withSliders(const juce::Slider& moved) const
{
    auto pattern = grid.getPattern();
    auto& row = pattern.rows[static_cast<std::size_t>(grid.getSelectedRow())];
    for (int s = 0; s < PatternRegion::kStepCount; ++s) {
        auto& step = row.steps[static_cast<std::size_t>(s)];
        if (! step.enabled || (! wholeRow.getToggleState() && s != grid.getSelectedStep()))
            continue;
        if (&moved == &loudness)
            step.velocity = juce::roundToInt(loudness.getValue());
        else if (&moved == &noteLength)
            step.gate = static_cast<float>(noteLength.getValue());
        else if (&moved == &chance)
            step.probability = juce::roundToInt(chance.getValue());
        else
            step.ratchet = juce::roundToInt(notesInStep.getValue());
    }
    return pattern;
}

void PatternEditor::startBeat(const juce::String& beatId)
{
    auto pattern = grid.getPattern();
    if (! PatternKit::applyBeat(pattern, beatId, track()))
        return;
    for (const auto& beat : PatternKit::beats())
        if (beatId == beat.id)
            write(pattern, juce::String(beat.name) + " Beat");
}

void PatternEditor::setBars(int bars)
{
    auto* region = clip();
    if (region == nullptr || bars < 1)
        return;

    auto pattern = grid.getPattern();
    PatternKit::setBars(pattern, bars, beatsPerBar());
    if (pattern == grid.getPattern())
        return;

    auto& edit = region->edit;
    {
        undo::beginBatchTransaction(edit, "Change Length of Pattern");
        undo::BatchScope batch;
        PatternKit::makeRoom(*region, bars * beatsPerBar());
        PatternRegion::write(*region, pattern, "Change Length of Pattern");
    }
    undo::beginUnnamedTransaction(edit);

    refresh();
    showTopRow();
    showStep();
    if (onSongChanged)
        onSongChanged();
}

void PatternEditor::setKey(const PatternKit::Key& key)
{
    auto pattern = grid.getPattern();
    PatternKit::changeKey(pattern, key);
    write(pattern, "Change Key of Pattern");
}

void PatternEditor::clearSteps()
{
    auto pattern = grid.getPattern();
    PatternKit::clear(pattern);
    write(pattern, "Clear Pattern");
}

void PatternEditor::playOrStop()
{
    auto* region = clip();
    if (region == nullptr)
        return;

    auto& transport = session.getEdit().getTransport();
    if (transport.isPlaying()) {
        session.stop();
    } else {
        transport.setPosition(region->getPosition().getStart());
        session.togglePlay();
    }
    timerCallback();
}

juce::PopupMenu PatternEditor::makeRowMenu(int rowIndex)
{
    const auto& row = grid.getPattern().rows[static_cast<std::size_t>(rowIndex)];
    const juce::Component::SafePointer<PatternEditor> safe(this);
    const auto change = [safe, rowIndex](const juce::String& undoName, std::function<void(PatternRegion::Row&)> edit) {
        return [safe, rowIndex, undoName, edit = std::move(edit)] {
            if (safe == nullptr)
                return;
            auto pattern = safe->grid.getPattern();
            edit(pattern.rows[static_cast<std::size_t>(rowIndex)]);
            safe->write(pattern, undoName);
        };
    };

    juce::PopupMenu menu;
    menu.addSectionHeader(PatternKit::nameOf(track(), row.note));

    const auto fill = [&](const char* name, int every, int from) {
        menu.addItem(name, change("Fill Row", [every, from](PatternRegion::Row& r) {
            for (int s = 0; s < r.length; ++s) {
                auto& step = r.steps[static_cast<std::size_t>(s)];
                if (const bool on = s % every == from; on != step.enabled)
                    step = on ? PatternRegion::Step { true, 96 } : PatternRegion::Step {};
            }
        }));
    };
    fill("Fill Every Step", 1, 0);
    fill("Fill Every 2nd Step", 2, 0);
    fill("Fill Every 4th Step", 4, 0);
    const bool hasSteps = std::any_of(row.steps.begin(), row.steps.end(), [](const auto& s) { return s.enabled; });
    menu.addItem("Clear Row", hasSteps, false, change("Clear Row", [](PatternRegion::Row& r) { r.steps.fill({}); }));
    menu.addSeparator();

    if (isDrums) {
        juce::PopupMenu sounds;
        for (int note = 35; note <= 81; ++note) {
            const auto name = PatternKit::nameOf(track(), note);
            const auto& rows = grid.getPattern().rows;
            const bool taken = std::any_of(rows.begin(), rows.end(), [note](const auto& r) { return r.note == note; });
            // The kit names what it has; a bare note name is a sound it doesn't have.
            if (name.isEmpty() || name == note_names::forMidiNote(note))
                continue;
            sounds.addItem(name, ! taken, note == row.note, change("Change Sound of Row", [note](PatternRegion::Row& r) { r.note = note; }));
        }
        menu.addSubMenu("Sound", sounds, sounds.getNumItems() > 0);
    }

    juce::PopupMenu lengths;
    for (const int length : { 3, 4, 5, 6, 7, 8, 12, 16, 24, 32, 48, 64 })
        lengths.addItem(juce::String(length) + " steps", true, row.length == length,
                        change("Change Length of Row", [length](PatternRegion::Row& r) { r.length = length; }));
    menu.addSubMenu("Starts Again After", lengths);

    juce::PopupMenu rates;
    for (const auto& [rate, name] : { std::pair { "1/4", "Quarter Notes" }, std::pair { "1/8", "Eighths" }, std::pair { "1/16", "Sixteenths" },
                                      std::pair { "1/32", "Thirty-Seconds" } })
        rates.addItem(name, true, row.rate == rate,
                      change("Change Speed of Row", [rate = juce::String(rate)](PatternRegion::Row& r) { r.rate = rate; }));
    menu.addSubMenu("Steps Are", rates);
    return menu;
}

//==============================================================================
void PatternEditor::timerCallback()
{
    // While the mouse holds a slider or paints, the grid is ahead of the song.
    const bool isDragging = juce::ModifierKeys::currentModifiers.isAnyMouseButtonDown() && isMouseOver(true);
    if (++ticks % kTicksPerRefresh == 0 && ! isDragging && ! refresh()) {
        stopTimer();
        if (onGone)
            juce::MessageManager::callAsync([gone = onGone] { gone(); });
        return;
    }

    auto* region = clip();
    if (region == nullptr)
        return;

    const auto& transport = region->edit.getTransport();
    const bool isPlaying = transport.isPlaying();
    playButton.setButtonText(isPlaying ? "Stop" : "Play");

    const double beat = region->edit.tempoSequence.toBeats(transport.getPosition()).inBeats() - region->getStartBeat().inBeats();
    grid.setPlayheadBeat(isPlaying && beat >= 0.0 && beat < region->getLengthInBeats().inBeats() ? beat : -1.0);
}

bool PatternEditor::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::spaceKey) {
        playOrStop();
        return true;
    }

    const auto command = juce::ModifierKeys::commandModifier;
    if (key == juce::KeyPress('z', command, 0) || key == juce::KeyPress('z', command | juce::ModifierKeys::shiftModifier, 0)) {
        auto& controller = session.getProjectController();
        const bool worked = key.getModifiers().isShiftDown() ? controller.redo() : controller.undo();
        if (worked) {
            if (! refresh() && onGone)
                juce::MessageManager::callAsync([gone = onGone] { gone(); });
            if (onSongChanged)
                onSongChanged();
        }
        return true;
    }
    return false;
}

void PatternEditor::paint(juce::Graphics& g)
{
    g.fillAll(NormaLookAndFeel::colour(laf.theme().surface_base));
}

void PatternEditor::resized()
{
    const int gap = px(norma::core::space::s12);
    const int small = px(norma::core::space::s8);
    auto area = getLocalBounds().reduced(px(norma::core::space::s16));

    auto top = area.removeFromTop(px(norma::core::size::controlMd));
    area.removeFromTop(gap);
    auto right = top.removeFromRight(top.getWidth() / 3);
    laf.placeButtons(right, { &playButton, &clearButton });

    const auto place = [&](juce::Label* label, juce::Component& box, float width) {
        if (! box.isVisible())
            return;
        if (label != nullptr) {
            label->setBounds(top.removeFromLeft(laf.fittedWidth(*label)));
            top.removeFromLeft(small);
        }
        box.setBounds(top.removeFromLeft(px(width)));
        top.removeFromLeft(small);
    };
    place(nullptr, beatBox, norma::core::space::s48 * 4.0f);
    place(&keyLabel, rootBox, norma::core::space::s48 * 1.5f);
    place(nullptr, scaleBox, norma::core::space::s48 * 3.5f);
    top.removeFromLeft(small);
    place(&lengthLabel, barsBox, norma::core::space::s48 * 2.0f);

    auto bottom = area.removeFromBottom(px(norma::core::size::controlMd));
    area.removeFromBottom(gap);
    laf.placeButtons(bottom, { &notesButton });
    hint.setBounds(bottom.withTrimmedRight(bottom.getRight() - notesButton.getX() + gap));

    auto sliders = area.removeFromBottom(px(norma::core::space::s20 + norma::core::size::controlMd));
    area.removeFromBottom(gap);
    const int toggleWidth = laf.fittedWidth(wholeRow);
    wholeRow.setBounds(sliders.removeFromRight(toggleWidth).removeFromBottom(px(norma::core::size::controlMd)));
    sliders.removeFromRight(gap);
    const std::pair<juce::Label*, juce::Slider*> columns[] { { &loudnessLabel, &loudness },
                                                             { &lengthOfNoteLabel, &noteLength },
                                                             { &chanceLabel, &chance },
                                                             { &notesLabel, &notesInStep } };
    const int width = (sliders.getWidth() - 3 * gap) / 4;
    for (const auto& [label, slider] : columns) {
        auto cell = sliders.removeFromLeft(width);
        sliders.removeFromLeft(gap);
        label->setBounds(cell.removeFromTop(px(norma::core::space::s20)));
        slider->setBounds(cell);
    }

    grid.setBounds(area);
}

} // namespace kantus
