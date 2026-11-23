#include "ui/views/SessionPlayerEditorView.h"

#include "ui/NoteNames.h"
#include "ui/TextFit.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <cmath>

namespace kantus {
namespace {

int px(float value) noexcept
{
    return static_cast<int>(std::lround(value));
}

juce::var makeObject()
{
    return juce::var(new juce::DynamicObject());
}

/** One key object for setParams. Knob pushes carry the keep flag; a style change does not. */
juce::var makeParams(const juce::String& key, const juce::var& value, bool keepSettings)
{
    auto object = makeObject();
    auto* o = object.getDynamicObject();
    o->setProperty(juce::Identifier(key), value);
    if (keepSettings)
        o->setProperty(juce::Identifier("keepSettingsOnStyleChange"), true);
    return object;
}

juce::var propertyOf(const juce::var& object, const juce::String& name)
{
    if (auto* o = object.getDynamicObject())
        return o->getProperty(juce::Identifier(name));
    return {};
}

/** Text values compare as text; numbers compare by value, so 3 and 3.0 match. */
bool sameValue(const juce::var& a, const juce::var& b)
{
    if (a.isString() || b.isString())
        return a.toString() == b.toString();
    return std::abs(static_cast<double>(a) - static_cast<double>(b)) < 1e-9;
}

} // namespace

//==============================================================================
struct SessionPlayerEditorView::StyleInfo {
    juce::String id;
    juce::String name;
    juce::String description;
    juce::StringArray families;
};

struct SessionPlayerEditorView::Control {
    juce::String key;
    Kind kind = Kind::slider;
    juce::String label;
    bool noteNames = false;   // integer values shown as note names
    bool bottom = false;      // lives in the band under the two columns

    juce::Label nameLabel;
    juce::Label valueLabel;
    std::unique_ptr<juce::Slider> slider;
    std::unique_ptr<juce::ToggleButton> toggle;
    std::unique_ptr<juce::ComboBox> combo;
    std::vector<juce::var> comboValues;   // combo item n holds comboValues[n - 1]

    bool hasNameLabel() const noexcept { return kind != Kind::toggle; }
    bool hasValueLabel() const noexcept { return kind == Kind::slider || kind == Kind::integer; }

    juce::String format(double value) const
    {
        if (kind == Kind::integer) {
            const int note = juce::roundToInt(value);
            return noteNames ? note_names::forMidiNote(note)
                             : juce::String(note);
        }
        return juce::String(value, 2);
    }

    juce::var sliderValue() const
    {
        const double value = slider != nullptr ? slider->getValue() : 0.0;
        return kind == Kind::integer ? juce::var(juce::roundToInt(value)) : juce::var(value);
    }
};

//==============================================================================
/** The complexity and intensity pad: x is complexity (left to right), y is intensity (bottom to top). */
class SessionPlayerEditorView::PadComponent final : public juce::Component {
public:
    PadComponent(NormaLookAndFeel& lookAndFeel, std::function<void(double, double)> onCommitCallback)
        : laf(lookAndFeel), onCommit(std::move(onCommitCallback))
    {
        setWantsKeyboardFocus(true);
        setTitle("Complexity and Intensity");
    }

    void setValues(double complexityValue, double intensityValue)
    {
        complexity = juce::jlimit(0.0, 1.0, complexityValue);
        intensity = juce::jlimit(0.0, 1.0, intensityValue);
        repaint();
    }

    /** Test hooks: the visible axis labels must never overlap at any pad size. */
    bool axisLabelsClear() const
    {
        const auto labels = axisLabels();
        for (size_t i = 0; i < labels.size(); ++i)
            for (size_t j = i + 1; j < labels.size(); ++j)
                if (labels[i].bounds.intersects(labels[j].bounds))
                    return false;
        return true;
    }

    int axisLabelCount() const
    {
        return static_cast<int>(axisLabels().size());
    }

    void paint(juce::Graphics& g) override
    {
        const auto& t = laf.theme();
        const bool live = isEnabled();
        const auto bounds = getLocalBounds().toFloat();

        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRoundedRectangle(bounds, norma::core::radius::sm);
        g.setColour(NormaLookAndFeel::colour(t.line_edge));
        g.drawRoundedRectangle(bounds.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::sm, norma::core::border::width);

        const auto plot = plotArea();
        g.setColour(NormaLookAndFeel::colour(t.line_divider).withAlpha(0.5f));
        for (int i = 1; i < 4; ++i) {
            const float fraction = static_cast<float>(i) * 0.25f;
            const float x = plot.getX() + fraction * plot.getWidth();
            const float y = plot.getY() + fraction * plot.getHeight();
            g.drawLine(x, plot.getY(), x, plot.getBottom(), 1.0f);
            g.drawLine(plot.getX(), y, plot.getRight(), y, 1.0f);
        }

        g.setFont(laf.makeFont(norma::core::text::meta));
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        for (const auto& label : axisLabels())
            g.drawText(label.text, label.bounds, juce::Justification::centredLeft, false);

        const float puckX = plot.getX() + static_cast<float>(complexity) * plot.getWidth();
        const float puckY = plot.getBottom() - static_cast<float>(intensity) * plot.getHeight();
        const float radius = 7.0f;
        g.setColour(NormaLookAndFeel::colour(live ? t.accent_fill : t.text_disabled));
        g.fillEllipse(puckX - radius, puckY - radius, radius * 2.0f, radius * 2.0f);

        if (hasKeyboardFocus(false)) {
            g.setColour(NormaLookAndFeel::colour(t.line_ring));
            g.drawRoundedRectangle(bounds.reduced(1.0f), norma::core::radius::sm, 1.5f);
        }
    }

    void mouseDown(const juce::MouseEvent& event) override
    {
        if (!isEnabled())
            return;
        grabKeyboardFocus();
        setFromPosition(event.position);
    }

    void mouseDrag(const juce::MouseEvent& event) override
    {
        if (isEnabled())
            setFromPosition(event.position);
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        if (isEnabled() && onCommit)
            onCommit(complexity, intensity);
    }

    bool keyPressed(const juce::KeyPress& key) override
    {
        if (!isEnabled())
            return false;

        constexpr double step = 0.05;
        double dx = 0.0;
        double dy = 0.0;
        const int code = key.getKeyCode();
        if (code == juce::KeyPress::leftKey) dx = -step;
        else if (code == juce::KeyPress::rightKey) dx = step;
        else if (code == juce::KeyPress::upKey) dy = step;
        else if (code == juce::KeyPress::downKey) dy = -step;
        else return false;

        complexity = juce::jlimit(0.0, 1.0, std::round((complexity + dx) * 100.0) / 100.0);
        intensity = juce::jlimit(0.0, 1.0, std::round((intensity + dy) * 100.0) / 100.0);
        repaint();
        if (onCommit)
            onCommit(complexity, intensity);
        return true;
    }

private:
    struct AxisLabel {
        juce::String text;
        juce::Rectangle<float> bounds;
    };

    /** Axis labels with measured widths, so nothing overlaps on a narrow pad. A narrow pad keeps
        only "Loud" and "Complex" (the labels that name the two axes) and stacks the readouts. */
    std::vector<AxisLabel> axisLabels() const
    {
        std::vector<AxisLabel> labels;

        const auto plot = plotArea();
        if (plot.getWidth() <= 0.0f || plot.getHeight() <= 0.0f)
            return labels;

        const auto font = laf.makeFont(norma::core::text::meta);
        const float edge = norma::core::space::s2;
        const float gap = norma::core::space::s4;
        const float lineHeight = norma::core::text::meta.lineHeight;

        const juce::String loud("Loud");
        const juce::String soft("Soft");
        const juce::String simple("Simple");
        const juce::String complex("Complex");
        const juce::String complexityText("Complexity " + juce::String(complexity, 2));
        const juce::String intensityText("Intensity " + juce::String(intensity, 2));

        const float loudWidth = text_fit::widthOf(font, loud) + 1.0f;
        const float softWidth = text_fit::widthOf(font, soft) + 1.0f;
        const float simpleWidth = text_fit::widthOf(font, simple) + 1.0f;
        const float complexWidth = text_fit::widthOf(font, complex) + 1.0f;
        const float readoutsWidth = juce::jmax(text_fit::widthOf(font, complexityText),
                                               text_fit::widthOf(font, intensityText)) + 1.0f;

        const bool compact = plot.getWidth() < loudWidth + gap + readoutsWidth + edge * 2.0f;

        const auto addLabel = [&labels, lineHeight](const juce::String& text, float x, float y, float width) {
            labels.push_back({ text, { x, y, width, lineHeight } });
        };

        if (plot.getWidth() >= loudWidth + edge * 2.0f)
            addLabel(loud, plot.getX() + edge, plot.getY() + edge, loudWidth);

        if (plot.getWidth() >= readoutsWidth + edge * 2.0f) {
            const float x = plot.getRight() - edge - readoutsWidth;
            const float y = compact ? plot.getY() + edge + lineHeight + edge : plot.getY() + edge;
            addLabel(complexityText, x, y, readoutsWidth);
            addLabel(intensityText, x, y + lineHeight, readoutsWidth);
        }

        if (! compact)
            addLabel(soft, plot.getX() + edge, plot.getY() + plot.getHeight() * 0.75f - lineHeight * 0.5f,
                     softWidth);

        if (plot.getHeight() >= lineHeight * 2.0f + edge * 2.0f) {
            if (! compact)
                addLabel(simple, plot.getX() + edge, plot.getBottom() - edge - lineHeight, simpleWidth);
            addLabel(complex, plot.getRight() - edge - complexWidth, plot.getBottom() - edge - lineHeight,
                     complexWidth);
        }

        return labels;
    }

    juce::Rectangle<float> plotArea() const
    {
        return getLocalBounds().toFloat().reduced(norma::core::space::s12);
    }

    void setFromPosition(juce::Point<float> position)
    {
        const auto plot = plotArea();
        complexity = juce::jlimit(0.0, 1.0, static_cast<double>((position.x - plot.getX()) / plot.getWidth()));
        intensity = juce::jlimit(0.0, 1.0, static_cast<double>((plot.getBottom() - position.y) / plot.getHeight()));
        repaint();
    }

    NormaLookAndFeel& laf;
    std::function<void(double, double)> onCommit;
    double complexity = 0.5;
    double intensity = 0.5;
};

//==============================================================================
/** The first two bars of the region as a small piano roll. */
class SessionPlayerEditorView::PreviewComponent final : public juce::Component {
public:
    PreviewComponent(std::function<te::MidiClip*()> resolver, NormaLookAndFeel& lookAndFeel)
        : resolveClipToShow(std::move(resolver)), laf(lookAndFeel)
    {
        setInterceptsMouseClicks(false, false);
    }

    void paint(juce::Graphics& g) override
    {
        const auto& t = laf.theme();
        const auto bounds = getLocalBounds().toFloat();

        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRoundedRectangle(bounds, norma::core::radius::sm);
        g.setColour(NormaLookAndFeel::colour(t.line_edge));
        g.drawRoundedRectangle(bounds.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::sm, norma::core::border::width);

        auto* clip = resolveClipToShow != nullptr ? resolveClipToShow() : nullptr;

        if (clip == nullptr) {
            g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
            g.setFont(laf.makeFont(norma::core::text::meta));
            g.drawText("No region", getLocalBounds(), juce::Justification::centred, true);
            return;
        }

        const double startBeat = clip->edit.tempoSequence.toBeats(clip->getPosition().getStart()).inBeats();
        const auto& signature = clip->edit.tempoSequence.getTimeSigAt(te::BeatPosition::fromBeats(juce::jmax(0.0, startBeat)));
        const int numerator = juce::jmax(1, static_cast<int>(signature.numerator.get()));
        const double spanBeats = 2.0 * static_cast<double>(numerator);

        struct Shown {
            double beat;
            double length;
            int pitch;
            int velocity;
        };
        std::vector<Shown> shown;
        int low = 127;
        int high = 0;

        const auto& sequence = clip->getSequence();
        for (int i = 0; i < sequence.getNumNotes(); ++i) {
            auto* note = sequence.getNote(i);
            if (note == nullptr)
                continue;

            const double beat = note->getStartBeat().inBeats();
            if (beat < 0.0 || beat >= spanBeats)
                continue;

            shown.push_back({ beat, note->getLengthBeats().inBeats(), note->getNoteNumber(), note->getVelocity() });
            low = juce::jmin(low, note->getNoteNumber());
            high = juce::jmax(high, note->getNoteNumber());
        }

        if (shown.empty())
            return;

        const auto inner = getLocalBounds().reduced(px(norma::core::space::s8)).toFloat();
        const int rows = juce::jmax(1, high - low + 3);   // one semitone of margin above and below
        const float rowHeight = inner.getHeight() / static_cast<float>(rows);
        const int top = high + 1;

        for (const auto& note : shown) {
            const float x = inner.getX() + static_cast<float>(note.beat / spanBeats) * inner.getWidth();
            const float width = juce::jmax(2.0f, static_cast<float>(note.length / spanBeats) * inner.getWidth() - 1.0f);
            const float y = inner.getY() + static_cast<float>(top - note.pitch) * rowHeight;
            const float height = juce::jmax(2.0f, rowHeight * 0.8f);
            const float alpha = 0.4f + 0.6f * static_cast<float>(juce::jlimit(0, 127, note.velocity)) / 127.0f;

            g.setColour(NormaLookAndFeel::colour(t.accent_fill).withAlpha(alpha));
            g.fillRoundedRectangle(x, y, width, height, 1.5f);
        }
    }

private:
    std::function<te::MidiClip*()> resolveClipToShow;
    NormaLookAndFeel& laf;
};

//==============================================================================
SessionPlayerEditorView::SessionPlayerEditorView(AudioSession& owningSession,
                                                 te::MidiClip& clipToUse,
                                                 NormaLookAndFeel& lookAndFeel,
                                                 std::function<void()> onChangedCallback)
    : session(owningSession),
      clipId(clipToUse.itemID),
      laf(lookAndFeel),
      onChanged(std::move(onChangedCallback)),
      playerType(PlayerController::playerType(clipToUse)),
      editable(PlayerController::isPlayerRegion(clipToUse))
{
    // setSize runs resized() at once, so it comes after the child components exist.
    playerDisplayName = propertyOf(PlayerController::describeParams(playerType), "displayName").toString();
    title.setText(playerDisplayName + ": " + clipToUse.getName(), juce::dontSendNotification);
    title.setFont(laf.makeFont(norma::core::text::title));
    addAndMakeVisible(title);

    styleLabel.setText("Style", juce::dontSendNotification);
    styleLabel.setFont(laf.makeFont(norma::core::text::label));
    addAndMakeVisible(styleLabel);

    const auto styleInfo = PlayerController::describeStyles(playerType);
    const auto styleList = propertyOf(styleInfo, "styles");
    if (auto* list = styleList.getArray()) {
        for (const auto& entry : *list) {
            StyleInfo style;
            style.id = propertyOf(entry, "id").toString();
            style.name = propertyOf(entry, "name").toString();
            style.description = propertyOf(entry, "description").toString();
            const auto families = propertyOf(entry, "grooveFamilies");
            if (auto* familyList = families.getArray())
                for (const auto& family : *familyList)
                    style.families.add(family.toString());

            styles.push_back(std::move(style));
            styleBox.addItem(styles.back().name, static_cast<int>(styles.size()));
        }
    }
    styleBox.setWantsKeyboardFocus(true);
    styleBox.setTitle("Style");
    styleBox.onChange = [this] {
        const int index = styleBox.getSelectedId() - 1;
        if (juce::isPositiveAndBelow(index, static_cast<int>(styles.size())))
            pushStyle(styles[static_cast<size_t>(index)].id);
    };
    addAndMakeVisible(styleBox);

    description.setFont(laf.makeFont(norma::core::text::meta));
    addAndMakeVisible(description);

    if (playerType == "drummer") {
        drummerLabel.setText("Drummer", juce::dontSendNotification);
        drummerLabel.setFont(laf.makeFont(norma::core::text::label));
        addAndMakeVisible(drummerLabel);

        drummerBox.setWantsKeyboardFocus(true);
        drummerBox.setTitle("Drummer");
        drummerBox.addItem("Auto", 1);
        drummerValues.push_back(0);

        const auto personaList = propertyOf(styleInfo, "personas");
        if (auto* personas = personaList.getArray()) {
            for (const auto& persona : *personas) {
                const int number = static_cast<int>(propertyOf(persona, "drummer"));
                juce::StringArray families;
                const auto familyValues = propertyOf(persona, "families");
                if (auto* familyList = familyValues.getArray())
                    for (const auto& family : *familyList)
                        families.add(family.toString());

                drummerValues.push_back(number);
                drummerBox.addItem("Drummer " + juce::String(number) + " (" + families.joinIntoString(", ") + ")",
                                   static_cast<int>(drummerValues.size()));
            }
        }

        drummerBox.onChange = [this] {
            const int index = drummerBox.getSelectedId() - 1;
            if (juce::isPositiveAndBelow(index, static_cast<int>(drummerValues.size())))
                applyParams(makeParams("drummer", juce::var(drummerValues[static_cast<size_t>(index)]), true));
        };
        addAndMakeVisible(drummerBox);
    }

    //==========================================================================
    // Per type controls, in the order they show in the two columns.
    if (playerType == "drummer") {
        addControl(Kind::slider, "ghostAmount", "Ghost Notes", 0.0, 1.0, false);
        addControl(Kind::slider, "dynamics", "Dynamics", 0.0, 1.0, false);
        addControl(Kind::slider, "fills", "Fills", 0.0, 1.0, false);
        addControl(Kind::slider, "fillComplexity", "Fill Complexity", 0.0, 1.0, false);
        addControl(Kind::slider, "swing", "Swing", 0.0, 1.0, false);
        addControl(Kind::slider, "feel", "Feel", -1.0, 1.0, false);
        addControl(Kind::slider, "humanize", "Humanize", 0.0, 1.0, false);
    } else if (playerType == "bass") {
        addControl(Kind::slider, "melody", "Melody", 0.0, 1.0, false);
        addControl(Kind::slider, "octaves", "Octaves", 0.0, 1.0, false);
        addControl(Kind::slider, "phrasing", "Phrasing", 0.0, 1.0, false);
        addControl(Kind::slider, "slides", "Slides", 0.0, 1.0, false);
        addControl(Kind::slider, "ghostsAndMutes", "Ghosts and Mutes", 0.0, 1.0, false);
        addControl(Kind::slider, "dynamics", "Dynamics", 0.0, 1.0, false);
        addControl(Kind::slider, "fills", "Turnarounds", 0.0, 1.0, false);
        addControl(Kind::slider, "fillComplexity", "Turnaround Complexity", 0.0, 1.0, false);
        addControl(Kind::slider, "followStrength", "Lock to Kick", 0.0, 1.0, false);
        addControl(Kind::slider, "swing", "Swing", 0.0, 1.0, false);
        addControl(Kind::slider, "feel", "Feel", -1.0, 1.0, false);
        addControl(Kind::slider, "humanize", "Humanize", 0.0, 1.0, false);
        addControl(Kind::integer, "lowestNote", "Lowest Note", 23.0, 36.0, false).noteNames = true;
        addControl(Kind::integer, "highestNote", "Highest Note", 43.0, 64.0, false).noteNames = true;
    } else {
        addControl(Kind::slider, "extensions", "Extensions", 0.0, 1.0, false);
        addControl(Kind::slider, "strum", "Strum", -1.0, 1.0, false);
        addControl(Kind::slider, "dynamics", "Dynamics", 0.0, 1.0, false);
        addControl(Kind::slider, "fills", "Fills", 0.0, 1.0, false);
        addControl(Kind::slider, "fillComplexity", "Fill Complexity", 0.0, 1.0, false);
        addControl(Kind::slider, "swing", "Swing", 0.0, 1.0, false);
        addControl(Kind::slider, "feel", "Feel", -1.0, 1.0, false);
        addControl(Kind::slider, "humanize", "Humanize", 0.0, 1.0, false);
        addControl(Kind::integer, "leftPosition", "Left Hand Position", 36.0, 57.0, false).noteNames = true;
        addControl(Kind::integer, "rightPosition", "Right Hand Position", 55.0, 79.0, false).noteNames = true;
        addControl(Kind::toggle, "leftHand", "Left Hand", 0.0, 1.0, false);
        addControl(Kind::toggle, "rightHand", "Right Hand", 0.0, 1.0, false);

        auto& leftVoicing = addControl(Kind::combo, "leftVoicing", "Left Hand Voicing", 0.0, 1.0, false);
        addChoice(leftVoicing, "Auto", juce::var("auto"));
        addChoice(leftVoicing, "Root", juce::var("root"));
        addChoice(leftVoicing, "Root Octave", juce::var("rootOctave"));
        addChoice(leftVoicing, "Root Fifth", juce::var("rootFifth"));
        addChoice(leftVoicing, "Shell", juce::var("shell"));
        addChoice(leftVoicing, "Steady Eighths", juce::var("steady8ths"));
        addChoice(leftVoicing, "Off", juce::var("off"));

        auto& rightVoices = addControl(Kind::combo, "rightVoices", "Right Hand Voices", 0.0, 1.0, false);
        addChoice(rightVoices, "Auto", juce::var(0));
        addChoice(rightVoices, "2", juce::var(2));
        addChoice(rightVoices, "3", juce::var(3));
        addChoice(rightVoices, "4", juce::var(4));
        addChoice(rightVoices, "5", juce::var(5));

        auto& sustainPedal = addControl(Kind::combo, "sustainPedal", "Sustain Pedal", 0.0, 1.0, false);
        addChoice(sustainPedal, "Auto", juce::var(-1));
        addChoice(sustainPedal, "Off", juce::var(0));
        addChoice(sustainPedal, "On", juce::var(1));
    }

    // Bottom band for bass and keys: the follow track, Follow Chords and Swing Lock.
    if (playerType != "drummer") {
        addControl(Kind::combo, "followTrackId", "Follow", 0.0, 1.0, true);
        addControl(Kind::toggle, "followChords", "Follow Chords", 0.0, 1.0, true);
        addControl(Kind::toggle, "swingLock", "Swing Lock", 0.0, 1.0, true);
    }

    newSeed.setWantsKeyboardFocus(true);
    newSeed.setTitle("New Seed");
    newSeed.onClick = [this] { pushSeed(); };
    addAndMakeVisible(newSeed);

    convert.setWantsKeyboardFocus(true);
    convert.setTitle("Convert to MIDI");
    convert.onClick = [this] { convertNow(); };
    addAndMakeVisible(convert);

    hint.setText("Changes regenerate this region and the players that follow it.", juce::dontSendNotification);
    hint.setFont(laf.makeFont(norma::core::text::meta));
    addAndMakeVisible(hint);

    pad = std::make_unique<PadComponent>(laf, [this](double x, double y) { pushXY(x, y); });
    addAndMakeVisible(*pad);

    preview = std::make_unique<PreviewComponent>([this] { return resolveClip(); }, laf);
    addAndMakeVisible(*preview);

    applyThemeColours();
    refreshFromClip();
    setSize(px(norma::core::space::s48 * 20.0f), px(norma::core::space::s48 * 10.0f)); // about 130 px of slider travel per row
}

SessionPlayerEditorView::~SessionPlayerEditorView() = default;

//==============================================================================
SessionPlayerEditorView::Control& SessionPlayerEditorView::addControl(Kind kind, const juce::String& key,
                                                                      const juce::String& label,
                                                                      double minimum, double maximum,
                                                                      bool bottom)
{
    auto control = std::make_unique<Control>();
    auto* raw = control.get();
    control->key = key;
    control->kind = kind;
    control->label = label;
    control->bottom = bottom;

    if (control->hasNameLabel()) {
        control->nameLabel.setText(label, juce::dontSendNotification);
        control->nameLabel.setFont(laf.makeFont(norma::core::text::label));
        addAndMakeVisible(control->nameLabel);
    }

    switch (kind) {
        case Kind::slider:
        case Kind::integer:
            control->slider = std::make_unique<juce::Slider>(juce::Slider::LinearHorizontal, juce::Slider::NoTextBox);
            control->slider->setRange(minimum, maximum, kind == Kind::integer ? 1.0 : 0.01);
            control->slider->setWantsKeyboardFocus(true);
            control->slider->setTitle(label);
            control->slider->onValueChange = [this, raw] {
                raw->valueLabel.setText(raw->format(raw->slider->getValue()), juce::dontSendNotification);

                // A drag is one push, on release. Keyboard and click changes push here.
                if (!raw->slider->isMouseButtonDown())
                    pushControl(*raw, raw->sliderValue());
            };
            control->slider->onDragEnd = [this, raw] { pushControl(*raw, raw->sliderValue()); };
            addAndMakeVisible(*control->slider);

            control->valueLabel.setFont(laf.makeFont(norma::core::text::meta));
            control->valueLabel.setJustificationType(juce::Justification::centredRight);
            addAndMakeVisible(control->valueLabel);
            break;

        case Kind::toggle:
            control->toggle = std::make_unique<juce::ToggleButton>(label);
            control->toggle->setWantsKeyboardFocus(true);
            control->toggle->setTitle(label);
            control->toggle->onClick = [this, raw] { pushControl(*raw, juce::var(raw->toggle->getToggleState())); };
            addAndMakeVisible(*control->toggle);
            break;

        case Kind::combo:
            control->combo = std::make_unique<juce::ComboBox>();
            control->combo->setWantsKeyboardFocus(true);
            control->combo->setTitle(label);
            control->combo->onChange = [this, raw] {
                const int index = raw->combo->getSelectedId() - 1;
                if (juce::isPositiveAndBelow(index, static_cast<int>(raw->comboValues.size())))
                    pushControl(*raw, raw->comboValues[static_cast<size_t>(index)]);
            };
            addAndMakeVisible(*control->combo);
            break;
    }

    controls.push_back(std::move(control));
    return *controls.back();
}

void SessionPlayerEditorView::addChoice(Control& control, const juce::String& label, const juce::var& value)
{
    control.comboValues.push_back(value);
    control.combo->addItem(label, static_cast<int>(control.comboValues.size()));
}

void SessionPlayerEditorView::selectChoice(Control& control, const juce::var& value)
{
    for (size_t i = 0; i < control.comboValues.size(); ++i) {
        if (sameValue(control.comboValues[i], value)) {
            control.combo->setSelectedId(static_cast<int>(i) + 1, juce::dontSendNotification);
            return;
        }
    }
    control.combo->setSelectedId(0, juce::dontSendNotification);
}

void SessionPlayerEditorView::rebuildFollowItems(Control& control, const juce::var& current)
{
    control.combo->clear(juce::dontSendNotification);
    control.comboValues.clear();
    addChoice(control, "Drummer (Auto)", juce::var("auto"));
    addChoice(control, "None", juce::var(""));

    auto* clip = resolveClip();

    if (clip == nullptr) {
        selectChoice(control, juce::var(""));
        return;
    }

    for (auto* track : te::getAudioTracks(clip->edit)) {
        if (track == clip->getTrack())
            continue;

        bool holdsDrummer = false;
        for (auto* clipOnTrack : track->getClips())
            if (auto* midi = dynamic_cast<te::MidiClip*>(clipOnTrack))
                if (PlayerController::isDrummerRegion(*midi)) {
                    holdsDrummer = true;
                    break;
                }

        if (holdsDrummer)
            addChoice(control, track->getName(), juce::var(track->itemID.toString()));
    }

    // A track the recipe names that is not in the list is added by its name.
    const auto currentText = current.toString();
    bool listed = currentText.isEmpty();
    for (const auto& value : control.comboValues)
        listed = listed || sameValue(value, current);

    if (!listed) {
        juce::String name = currentText;
        if (auto* namedTrack = te::findTrackForID(clip->edit, te::EditItemID::fromString(currentText)))
            name = namedTrack->getName();
        addChoice(control, name, current);
    }

    selectChoice(control, current);
}

SessionPlayerEditorView::Control* SessionPlayerEditorView::findControl(const juce::String& key) const
{
    for (const auto& control : controls)
        if (control->key == key)
            return control.get();
    return nullptr;
}

//==============================================================================
te::MidiClip* SessionPlayerEditorView::resolveClip() const
{
    return dynamic_cast<te::MidiClip*>(te::findClipForID(session.getEdit(), clipId));
}

bool SessionPlayerEditorView::hasClip() const
{
    return resolveClip() != nullptr;
}

void SessionPlayerEditorView::applyParams(const juce::var& params)
{
    auto* clip = resolveClip();

    if (!editable || clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return;

    juce::String error;
    PlayerController::setParams(*clip, params, &error);

    if (onChanged)
        onChanged();
    pad->repaint();
    preview->repaint();
    repaint();
}

void SessionPlayerEditorView::pushControl(const Control& control, const juce::var& value)
{
    applyParams(makeParams(control.key, value, true));
}

void SessionPlayerEditorView::pushStyle(const juce::String& styleId)
{
    // A style change omits keepSettingsOnStyleChange, so setParams resets the style keys.
    applyParams(makeParams("style", juce::var(styleId), false));
    refreshFromClip();
}

void SessionPlayerEditorView::pushXY(double complexity, double intensity)
{
    auto params = makeParams("complexity", juce::var(complexity), true);
    params.getDynamicObject()->setProperty(juce::Identifier("intensity"), intensity);
    applyParams(params);
}

void SessionPlayerEditorView::pushSeed()
{
    const auto seed = static_cast<juce::int64>(juce::Random::getSystemRandom().nextInt(0x7ffffffe) + 1);
    applyParams(makeParams("seed", juce::var(seed), true));
}

void SessionPlayerEditorView::convertNow()
{
    auto* clip = resolveClip();

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return;

    PlayerController::convertToMidi(*clip);
    editable = false;
    setControlsEnabled(false);
    hint.setText("This region is plain MIDI now.", juce::dontSendNotification);

    if (onChanged)
        onChanged();
    repaint();
}

void SessionPlayerEditorView::setControlsEnabled(bool enabled)
{
    for (auto& control : controls) {
        if (control->slider != nullptr) control->slider->setEnabled(enabled);
        if (control->toggle != nullptr) control->toggle->setEnabled(enabled);
        if (control->combo != nullptr) control->combo->setEnabled(enabled);
    }

    styleBox.setEnabled(enabled);
    drummerBox.setEnabled(enabled);
    pad->setEnabled(enabled);
    newSeed.setEnabled(enabled);
    convert.setEnabled(enabled);
    repaint();
}

void SessionPlayerEditorView::refreshFromClip()
{
    auto* clip = resolveClip();

    if (clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
    {
        if (clip == nullptr) {
            title.setText(playerDisplayName + ": no region", juce::dontSendNotification);
            setControlsEnabled(false);
            hint.setText("This region is no longer in the project.", juce::dontSendNotification);
            preview->repaint();
            repaint();
        }

        return;
    }

    const auto recipe = PlayerController::getRecipe(*clip);
    const auto style = propertyOf(recipe, "style").toString();

    int styleIndex = -1;
    for (size_t i = 0; i < styles.size(); ++i)
        if (styles[i].id == style)
            styleIndex = static_cast<int>(i);

    styleBox.setSelectedId(styleIndex >= 0 ? styleIndex + 1 : 0, juce::dontSendNotification);

    if (styleIndex >= 0) {
        const auto& info = styles[static_cast<size_t>(styleIndex)];
        if (playerType == "drummer")
            description.setText(info.families.isEmpty()
                                    ? juce::String("Rules engine")
                                    : "Plays real drummers: " + info.families.joinIntoString(", "),
                                juce::dontSendNotification);
        else
            description.setText(info.description, juce::dontSendNotification);
    } else {
        description.setText({}, juce::dontSendNotification);
    }

    if (playerType == "drummer") {
        const int number = static_cast<int>(propertyOf(recipe, "drummer"));
        int item = 1;
        for (size_t i = 0; i < drummerValues.size(); ++i)
            if (drummerValues[i] == number) {
                item = static_cast<int>(i) + 1;
                break;
            }
        drummerBox.setSelectedId(item, juce::dontSendNotification);
    }

    for (auto& control : controls) {
        const auto value = propertyOf(recipe, control->key);

        switch (control->kind) {
            case Kind::slider:
            case Kind::integer:
                control->slider->setValue(static_cast<double>(value), juce::dontSendNotification);
                control->valueLabel.setText(control->format(control->slider->getValue()), juce::dontSendNotification);
                break;

            case Kind::toggle:
                control->toggle->setToggleState(static_cast<bool>(value), juce::dontSendNotification);
                break;

            case Kind::combo:
                if (control->key == "followTrackId")
                    rebuildFollowItems(*control, value);
                else
                    selectChoice(*control, value);
                break;
        }
    }

    pad->setValues(static_cast<double>(propertyOf(recipe, "complexity")),
                   static_cast<double>(propertyOf(recipe, "intensity")));
    preview->repaint();
    repaint();
}

//==============================================================================
void SessionPlayerEditorView::paint(juce::Graphics& g)
{
    g.fillAll(NormaLookAndFeel::colour(laf.theme().surface_chrome));
}

void SessionPlayerEditorView::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();

    if (pad != nullptr)
        pad->repaint();
    if (preview != nullptr)
        preview->repaint();
}

/** Colours set on these labels and sliders override the LookAndFeel, so a theme switch has to set
    them again from the Norma tokens. */
void SessionPlayerEditorView::applyThemeColours()
{
    const auto& t = laf.theme();

    title.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_primary));
    styleLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
    description.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_tertiary));
    drummerLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
    hint.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_tertiary));

    for (auto& control : controls) {
        if (control->hasNameLabel())
            control->nameLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
        if (control->hasValueLabel())
            control->valueLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_tertiary));
        if (control->slider != nullptr) {
            control->slider->setColour(juce::Slider::trackColourId, NormaLookAndFeel::colour(t.accent_fill));
            control->slider->setColour(juce::Slider::backgroundColourId, NormaLookAndFeel::colour(t.surface_sunken));
        }
        if (control->toggle != nullptr)
            control->toggle->setColour(juce::ToggleButton::textColourId, NormaLookAndFeel::colour(t.text_secondary));
    }
}

void SessionPlayerEditorView::resized()
{
    const bool drummer = playerType == "drummer";

    auto area = getLocalBounds().reduced(px(norma::core::space::s16));
    title.setBounds(area.removeFromTop(px(norma::core::space::s32)));
    area.removeFromTop(px(norma::core::space::s8));

    // Bottom band, from the bottom up: hint, buttons, then the follow row for bass and keys.
    hint.setBounds(area.removeFromBottom(px(norma::core::space::s24)));
    area.removeFromBottom(px(norma::core::space::s6));

    auto buttons = area.removeFromBottom(px(norma::core::size::controlMd));
    newSeed.setBounds(buttons.removeFromLeft(px(norma::core::space::s48 * 2.0f)));
    buttons.removeFromLeft(px(norma::core::space::s8));
    convert.setBounds(buttons.removeFromLeft(px(norma::core::space::s48 * 2.6f)));
    area.removeFromBottom(px(norma::core::space::s8));

    if (!drummer) {
        auto follow = area.removeFromBottom(px(norma::core::space::s24));
        area.removeFromBottom(px(norma::core::space::s8));

        for (auto& control : controls) {
            if (!control->bottom)
                continue;

            if (control->kind == Kind::combo) {
                control->nameLabel.setBounds(follow.removeFromLeft(px(norma::core::space::s48 * 1.2f)));
                control->combo->setBounds(follow.removeFromLeft(px(norma::core::space::s48 * 4.0f)));
            } else if (control->toggle != nullptr) {
                control->toggle->setBounds(follow.removeFromLeft(px(norma::core::space::s48 * 2.6f)));
            }
            follow.removeFromLeft(px(norma::core::space::s12));
        }
    }

    auto body = area;
    auto left = body.removeFromLeft(px(norma::core::space::s48 * 5.0f));
    body.removeFromLeft(px(norma::core::space::s16));
    auto rightArea = body;

    // Left column: style, description, drummer, then the XY pad and the preview.
    auto styleRow = left.removeFromTop(px(norma::core::space::s24));
    styleLabel.setBounds(styleRow.removeFromLeft(px(norma::core::space::s48 * 1.2f)));
    styleBox.setBounds(styleRow);
    left.removeFromTop(px(norma::core::space::s4));

    description.setBounds(left.removeFromTop(px(norma::core::space::s24)));
    left.removeFromTop(px(norma::core::space::s8));

    if (drummer) {
        auto drummerRow = left.removeFromTop(px(norma::core::space::s24));
        drummerLabel.setBounds(drummerRow.removeFromLeft(px(norma::core::space::s48 * 1.2f)));
        drummerBox.setBounds(drummerRow);
        left.removeFromTop(px(norma::core::space::s8));
    }

    preview->setBounds(left.removeFromBottom(px(norma::core::space::s48 * 1.5f)));
    left.removeFromBottom(px(norma::core::space::s8));

    const int side = juce::jmax(0, juce::jmin(left.getWidth(), left.getHeight(),
                                              px(norma::core::space::s48 * 4.2f)));
    pad->setBounds(left.getX(), left.getY(), side, side);

    // Right area: per type controls in two columns.
    std::vector<Control*> rightControls;
    for (auto& control : controls)
        if (!control->bottom)
            rightControls.push_back(control.get());

    const int columnGap = px(norma::core::space::s16);
    const int columnWidth = (rightArea.getWidth() - columnGap) / 2;
    auto column0 = rightArea.removeFromLeft(columnWidth);
    rightArea.removeFromLeft(columnGap);
    auto column1 = rightArea;

    const int half = (static_cast<int>(rightControls.size()) + 1) / 2;
    for (int i = 0; i < static_cast<int>(rightControls.size()); ++i) {
        auto& column = i < half ? column0 : column1;
        auto* control = rightControls[static_cast<size_t>(i)];

        auto line = column.removeFromTop(px(norma::core::space::s24));
        column.removeFromTop(px(norma::core::space::s4));

        if (control->kind == Kind::toggle) {
            control->toggle->setBounds(line);
            continue;
        }

        control->nameLabel.setBounds(line.removeFromLeft(px(norma::core::space::s48 * 3.2f)));
        if (control->hasValueLabel())
            control->valueLabel.setBounds(line.removeFromRight(px(norma::core::space::s48 * 0.8f)));
        line.removeFromLeft(px(norma::core::space::s4));

        if (control->slider != nullptr)
            control->slider->setBounds(line);
        else if (control->combo != nullptr)
            control->combo->setBounds(line);
    }
}

//==============================================================================
// Test hooks.

juce::String SessionPlayerEditorView::getPlayerType() const
{
    return playerType;
}

int SessionPlayerEditorView::getStyleCount() const
{
    return static_cast<int>(styles.size());
}

int SessionPlayerEditorView::getControlCount() const
{
    return static_cast<int>(controls.size());
}

int SessionPlayerEditorView::getDrummerChoiceCount() const
{
    return playerType == "drummer" ? drummerBox.getNumItems() : 0;
}

bool SessionPlayerEditorView::isEditable() const
{
    auto* clip = resolveClip();
    return editable && clip != nullptr && PlayerController::isPlayerRegion(*clip);
}

bool SessionPlayerEditorView::setStyleForTest(const juce::String& styleId)
{
    for (size_t i = 0; i < styles.size(); ++i) {
        if (styles[i].id == styleId) {
            styleBox.setSelectedId(static_cast<int>(i) + 1, juce::dontSendNotification);
            pushStyle(styleId);
            return true;
        }
    }
    return false;
}

void SessionPlayerEditorView::setXYForTest(double complexity, double intensity)
{
    const double x = juce::jlimit(0.0, 1.0, complexity);
    const double y = juce::jlimit(0.0, 1.0, intensity);
    pad->setValues(x, y);
    pushXY(x, y);
}

bool SessionPlayerEditorView::setControlForTest(const juce::String& key, const juce::var& v)
{
    auto* control = findControl(key);
    if (control == nullptr)
        return false;

    switch (control->kind) {
        case Kind::slider:
        case Kind::integer:
            control->slider->setValue(static_cast<double>(v), juce::dontSendNotification);
            control->valueLabel.setText(control->format(control->slider->getValue()), juce::dontSendNotification);
            pushControl(*control, control->sliderValue());
            return true;

        case Kind::toggle:
            control->toggle->setToggleState(static_cast<bool>(v), juce::dontSendNotification);
            pushControl(*control, juce::var(control->toggle->getToggleState()));
            return true;

        case Kind::combo:
            for (size_t i = 0; i < control->comboValues.size(); ++i) {
                if (sameValue(control->comboValues[i], v)) {
                    control->combo->setSelectedId(static_cast<int>(i) + 1, juce::dontSendNotification);
                    pushControl(*control, control->comboValues[i]);
                    return true;
                }
            }
            return false;
    }

    return false;
}

void SessionPlayerEditorView::newSeedForTest()
{
    pushSeed();
}

void SessionPlayerEditorView::convertForTest()
{
    convertNow();
}

bool SessionPlayerEditorView::xyAxisLabelsClearForTest() const
{
    return pad != nullptr && pad->axisLabelsClear();
}

int SessionPlayerEditorView::xyAxisLabelCountForTest() const
{
    return pad != nullptr ? pad->axisLabelCount() : 0;
}

void SessionPlayerEditorView::setPadSideForTest(int side)
{
    if (pad != nullptr)
        pad->setBounds(pad->getX(), pad->getY(), side, side);
}

} // namespace kantus
