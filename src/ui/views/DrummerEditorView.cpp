#include "ui/views/DrummerEditorView.h"

#include "ui/KantusIcons.h"

#include <cmath>

namespace kantus {
namespace {

struct ControlSpec {
    const char* id;
    const char* label;
    double minimum;
    double maximum;
    double defaultValue;
};

const ControlSpec kControls[] {
    { "complexity", "Complexity", 0.0, 1.0, 0.5 },
    { "intensity", "Intensity", 0.0, 1.0, 0.5 },
    { "ghostAmount", "Ghost Notes", 0.0, 1.0, 0.3 },
    { "dynamics", "Dynamics", 0.0, 1.0, 0.5 },
    { "feel", "Feel", -1.0, 1.0, 0.0 },
    { "humanize", "Humanize", 0.0, 1.0, 0.25 },
    { "swing", "Swing", 0.0, 1.0, 0.0 },
    { "fills", "Fills", 0.0, 1.0, 0.0 },
    { "fillComplexity", "Fill Complexity", 0.0, 1.0, 0.5 }
};

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

} // namespace

struct DrummerEditorView::ControlRow {
    juce::String id;
    juce::Label name;
    juce::Slider slider { juce::Slider::LinearHorizontal, juce::Slider::NoTextBox };
    juce::Label value;
};

DrummerEditorView::DrummerEditorView(te::MidiClip& clipToUse,
                                     NormaLookAndFeel& lookAndFeel,
                                     std::function<void()> onChangedCallback)
    : clip(clipToUse),
      laf(lookAndFeel),
      onChanged(std::move(onChangedCallback))
{
    setSize(px(norma::core::space::s48 * 11.0f), px(norma::core::space::s48 * 10.5f));

    title.setText("Drummer", juce::dontSendNotification);
    title.setFont(laf.makeFont(norma::core::text::title));
    title.setColour(juce::Label::textColourId,
                    NormaLookAndFeel::colour(laf.theme().text_primary));
    addAndMakeVisible(title);

    styleLabel.setText("Style", juce::dontSendNotification);
    styleLabel.setFont(laf.makeFont(norma::core::text::label));
    styleLabel.setColour(juce::Label::textColourId,
                         NormaLookAndFeel::colour(laf.theme().text_secondary));
    addAndMakeVisible(styleLabel);

    const juce::StringArray styles { "rock", "pop", "funk", "jazz", "ballad", "punk", "electronic" };
    for (int i = 0; i < styles.size(); ++i)
        styleBox.addItem(styles[i].substring(0, 1).toUpperCase() + styles[i].substring(1), i + 1);
    styleBox.onChange = [this] {
        push("style", styleBox.getText().toLowerCase());
    };
    addAndMakeVisible(styleBox);

    for (const auto& spec : kControls) {
        auto row = std::make_unique<ControlRow>();
        row->id = spec.id;
        row->name.setText(spec.label, juce::dontSendNotification);
        row->name.setFont(laf.makeFont(norma::core::text::label));
        row->name.setColour(juce::Label::textColourId,
                            NormaLookAndFeel::colour(laf.theme().text_secondary));
        addAndMakeVisible(row->name);

        row->slider.setRange(spec.minimum, spec.maximum, 0.01);
        row->slider.setColour(juce::Slider::trackColourId,
                              NormaLookAndFeel::colour(laf.theme().accent_fill));
        row->slider.setColour(juce::Slider::backgroundColourId,
                              NormaLookAndFeel::colour(laf.theme().surface_sunken));
        row->slider.onValueChange = [this, raw = row.get()] {
            raw->value.setText(juce::String(raw->slider.getValue(), 2), juce::dontSendNotification);

            // Coalesce a drag into one undo step. onDragEnd pushes the final
            // value; keyboard and click changes push here.
            if (! raw->slider.isMouseButtonDown())
                push(raw->id, raw->slider.getValue());
        };
        row->slider.onDragEnd = [this, raw = row.get()] {
            push(raw->id, raw->slider.getValue());
        };
        addAndMakeVisible(row->slider);

        row->value.setFont(laf.makeFont(norma::core::text::meta));
        row->value.setColour(juce::Label::textColourId,
                             NormaLookAndFeel::colour(laf.theme().text_tertiary));
        row->value.setJustificationType(juce::Justification::centredRight);
        addAndMakeVisible(row->value);

        rows.push_back(std::move(row));
    }

    newSeed.onClick = [this] {
        push("seed", static_cast<juce::int64>(juce::Random::getSystemRandom().nextInt64()));
        refreshFromClip();
    };
    addAndMakeVisible(newSeed);

    convert.onClick = [this] {
        PlayerController::convertToMidi(clip);
        if (onChanged)
            onChanged();
        refreshFromClip();
    };
    addAndMakeVisible(convert);

    hint.setText(PlayerController::isPlayerRegion(clip)
                     ? "Notes are baked in the clip. Convert to keep them as plain MIDI."
                     : "This clip is plain MIDI; the player block is gone.",
                 juce::dontSendNotification);
    hint.setFont(laf.makeFont(norma::core::text::meta));
    hint.setColour(juce::Label::textColourId,
                   NormaLookAndFeel::colour(laf.theme().text_tertiary));
    addAndMakeVisible(hint);

    refreshFromClip();
}

int DrummerEditorView::getControlCount() const noexcept
{
    return static_cast<int>(rows.size());
}

void DrummerEditorView::setSeedForTest(juce::uint32 seed)
{
    push("seed", static_cast<juce::int64>(seed));
    refreshFromClip();
}

void DrummerEditorView::push(const juce::String& name, const juce::var& value)
{
    if (!PlayerController::isPlayerRegion(clip))
        return;

    PlayerController::setParameter(clip, name, value);
    if (onChanged)
        onChanged();
    repaint();
}

void DrummerEditorView::refreshFromClip()
{
    const auto settings = PlayerController::getSettings(clip);
    styleBox.setText(settings.request.style.substring(0, 1).toUpperCase()
                         + settings.request.style.substring(1),
                     juce::dontSendNotification);

    for (auto& row : rows) {
        double value = settings.request.complexity;
        if (row->id == "intensity") value = settings.request.intensity;
        else if (row->id == "ghostAmount") value = settings.request.ghostAmount;
        else if (row->id == "dynamics") value = settings.request.dynamics;
        else if (row->id == "feel") value = settings.request.feel;
        else if (row->id == "humanize") value = settings.request.humanize;
        else if (row->id == "swing") value = settings.request.swing;
        else if (row->id == "fills") value = settings.request.fills;
        else if (row->id == "fillComplexity") value = settings.request.fillComplexity;

        row->slider.setValue(value, juce::dontSendNotification);
        row->value.setText(juce::String(value, 2), juce::dontSendNotification);
    }

    repaint();
}

void DrummerEditorView::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    g.fillAll(NormaLookAndFeel::colour(t.surface_chrome));

    auto area = getLocalBounds().reduced(px(norma::core::space::s16));
    area.removeFromTop(px(norma::core::space::s32));
    area.removeFromTop(px(norma::core::space::s24));

    auto preview = area.removeFromTop(px(norma::core::space::s48 * 2.2f));
    paintPreview(g, preview);
}

void DrummerEditorView::paintPreview(juce::Graphics& g, juce::Rectangle<int> area)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();
    g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
    g.fillRoundedRectangle(area.toFloat(), norma::core::radius::sm);
    g.setColour(NormaLookAndFeel::colour(t.line_edge));
    g.drawRoundedRectangle(area.toFloat().reduced(norma::core::border::width * 0.5f),
                           norma::core::radius::sm, norma::core::border::width);

    const int bars = juce::jmax(1, PlayerController::getSettings(clip).bars);
    const int steps = bars == 1 ? 16 : 16;
    const auto inner = area.reduced(px(norma::core::space::s8));
    const float stepWidth = static_cast<float>(inner.getWidth()) / static_cast<float>(steps);
    const float rowHeight = static_cast<float>(inner.getHeight()) / 3.0f;

    auto drawRows = [&] {
        for (int row = 0; row < 3; ++row) {
            g.setColour(NormaLookAndFeel::colour(t.line_divider));
            g.fillRect(inner.getX(),
                       inner.getY() + static_cast<int>(rowHeight * static_cast<float>(row + 1)),
                       inner.getWidth(),
                       static_cast<int>(norma::core::border::width));
        }
    };
    drawRows();

    const auto& sequence = clip.getSequence();
    const double beatsPerBar = 4.0;
    const double stepBeats = beatsPerBar / 16.0;

    for (int i = 0; i < sequence.getNumNotes(); ++i) {
        auto* note = sequence.getNote(i);
        if (note == nullptr)
            continue;
        const double beat = note->getStartBeat().inBeats();
        if (beat >= beatsPerBar)
            continue;

        int row = 2;
        const int pitch = note->getNoteNumber();
        if (pitch == 36 || pitch == 35)
            row = 0;
        else if (pitch == 38 || pitch == 40 || pitch == 37)
            row = 1;

        const int step = juce::jlimit(0, steps - 1,
                                      static_cast<int>(beat / stepBeats));
        const float x = static_cast<float>(inner.getX()) + static_cast<float>(step) * stepWidth + stepWidth * 0.5f;
        const float y = static_cast<float>(inner.getY()) + rowHeight * static_cast<float>(row) + rowHeight * 0.5f;
        const float radius = juce::jmax(2.0f, stepWidth * 0.23f);

        g.setColour(NormaLookAndFeel::colour(row == 0 ? d.track_midi : d.track_audio));
        g.fillEllipse(x - radius, y - radius, radius * 2.0f, radius * 2.0f);
    }
}

void DrummerEditorView::resized()
{
    auto area = getLocalBounds().reduced(px(norma::core::space::s16));
    title.setBounds(area.removeFromTop(px(norma::core::space::s32)));
    area.removeFromTop(px(norma::core::space::s8));

    auto styleRow = area.removeFromTop(px(norma::core::space::s24));
    styleLabel.setBounds(styleRow.removeFromLeft(px(norma::core::space::s48 * 1.6f)));
    styleBox.setBounds(styleRow.removeFromLeft(px(norma::core::space::s48 * 3.0f)));
    area.removeFromTop(px(norma::core::space::s8));

    // Preview space is painted by paint(); skip it in the layout.
    area.removeFromTop(px(norma::core::space::s48 * 2.2f));
    area.removeFromTop(px(norma::core::space::s8));

    const int rowH = px(norma::core::space::s24);
    const int labelW = px(norma::core::space::s48 * 2.4f);
    const int valueW = px(norma::core::space::s32);

    for (auto& row : rows) {
        auto line = area.removeFromTop(rowH);
        row->name.setBounds(line.removeFromLeft(labelW));
        row->value.setBounds(line.removeFromRight(valueW));
        row->slider.setBounds(line.reduced(px(norma::core::space::s4), 0));
        area.removeFromTop(px(norma::core::space::s2));
    }

    area.removeFromTop(px(norma::core::space::s8));
    auto buttons = area.removeFromTop(px(norma::core::size::controlMd));
    newSeed.setBounds(buttons.removeFromLeft(px(norma::core::space::s48 * 2.0f)));
    buttons.removeFromLeft(px(norma::core::space::s8));
    convert.setBounds(buttons.removeFromLeft(px(norma::core::space::s48 * 2.6f)));

    area.removeFromTop(px(norma::core::space::s6));
    hint.setBounds(area.removeFromTop(px(norma::core::space::s24)));
}

} // namespace kantus
