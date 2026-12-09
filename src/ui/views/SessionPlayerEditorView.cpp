#include "ui/views/SessionPlayerEditorView.h"

#include "dsp/StarterInstrumentPlugin.h"
#include "engine/ChordController.h"
#include "engine/DrumGrooveEngine.h"
#include "engine/DrummerGenerator.h"
#include "engine/ExemplaLibrary.h"
#include "engine/PhraseBank.h"
#include "engine/SessionPlayerPatch.h"
#include "engine/UserSettingsStore.h"
#include "ui/NoteNames.h"
#include "ui/TextFit.h"

#include <juce_audio_basics/juce_audio_basics.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <set>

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

/** UX: Feel in a drummer's words. Positive pushes ahead of the beat, negative pulls behind it. */
juce::String feelText(double v)
{
    const int percent = juce::roundToInt(std::abs(v) * 100.0);
    if (percent == 0)
        return "On beat";
    return juce::String(v > 0.0 ? "Push " : "Pull ") + juce::String(percent) + "%";
}

/** K1: Keep Settings when Changing Style, one preference for every player, on by default
    (report 58: auditioning styles should not lose the knobs). Saved in kantus-settings.xml. */
bool keepSettingsOnStyleChangePref()
{
    if (auto prefs = kantus::UserSettingsStore::readChildCopy(kantus::UserSettingsStore::getDefaultFile(), "KOMITES_PREFS"))
        return prefs->getBoolAttribute("keepSettingsOnStyleChange", true);
    return true;
}

void setKeepSettingsOnStyleChangePref(bool keep)
{
    kantus::UserSettingsStore::updateChild(kantus::UserSettingsStore::getDefaultFile(), "KOMITES_PREFS",
                                           [keep](juce::XmlElement& e) { e.setAttribute("keepSettingsOnStyleChange", keep); });
}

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

bool sameValue(const juce::var& a, const juce::var& b)
{
    if (a.isString() || b.isString())
        return a.toString() == b.toString();
    return std::abs(static_cast<double>(a) - static_cast<double>(b)) < 1e-9;
}

void stylePillButton(juce::TextButton& btn, const NormaLookAndFeel& laf, bool active)
{
    const auto& t = laf.theme();
    btn.setToggleState(active, juce::dontSendNotification);
    btn.setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(t.surface_raised));
    btn.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.accent_fill));
    btn.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_secondary));
    btn.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.accent_onFill));
}

struct KitPadGroup {
    const char* label = "";
    juce::uint32 mask = 0u;
};

/** Sixteenth steps in one bar of the clip at its start, from the time signature. */
int drumPreviewStepsPerBar (const te::MidiClip& clip)
{
    const auto start = clip.edit.tempoSequence.toBeats (clip.getPosition().getStart()).inBeats();
    const auto& signature = clip.edit.tempoSequence.getTimeSigAt (te::BeatPosition::fromBeats (juce::jmax (0.0, start)));
    const int numerator = juce::jmax (1, static_cast<int> (signature.numerator.get()));
    const int denominator = juce::jmax (1, static_cast<int> (signature.denominator.get()));
    const double beatsPerBar = static_cast<double> (numerator) * 4.0 / static_cast<double> (denominator);

    return juce::jmax (1, juce::roundToInt (beatsPerBar * 4.0));
}

/** Sixteenth steps the clip covers, at least one. */
int drumPreviewTotalSteps (const te::MidiClip& clip)
{
    return juce::jmax (1, static_cast<int> (std::ceil (clip.getLengthInBeats().inBeats() * 4.0 - 1.0e-6)));
}

/** Preview row for a drum role: kick, snare, hats and ride, toms, cymbals, percussion. */
int drumPreviewRowFor (DrumPiece piece) noexcept
{
    switch (piece) {
        case DrumPiece::kick:      return 0;
        case DrumPiece::snare:
        case DrumPiece::snareGhost:
        case DrumPiece::snareRim:
        case DrumPiece::sideStick:
        case DrumPiece::rim:
        case DrumPiece::clap:      return 1;
        case DrumPiece::hatClosed:
        case DrumPiece::hatPedal:
        case DrumPiece::hatOpen:
        case DrumPiece::ride:
        case DrumPiece::rideBell:  return 2;
        case DrumPiece::tomLow:
        case DrumPiece::tomMid:
        case DrumPiece::tomHigh:   return 3;
        case DrumPiece::crash:
        case DrumPiece::china:     return 4;
        default:                   return 5;
    }
}

constexpr std::array<KitPadGroup, 7> kKitPads {{
    { "Kick",    (1u << 0) },
    { "Snare",   (1u << 1) | (1u << 2) | (1u << 3) | (1u << 18) },
    { "Hi-Hat",  (1u << 4) | (1u << 5) | (1u << 6) },
    { "Ride",    (1u << 10) | (1u << 11) },
    { "Toms",    (1u << 7) | (1u << 8) | (1u << 9) },
    { "Cymbals", (1u << 12) | (1u << 13) },
    { "Perc",    (1u << 14) | (1u << 15) | (1u << 16) | (1u << 17) | (1u << 19) }
}};

// U-02 (R20 DR12): the five pattern groups, in dialog order.
constexpr std::array<const char*, 5> kPatternGroupIds { "kickSnare", "hats", "cymbals", "toms", "percussion" };
constexpr std::array<const char*, 5> kPatternGroupNames { "Kick and Snare", "Hats", "Cymbals", "Toms", "Percussion" };
constexpr std::array<const char*, 5> kPatternRecipeKeys { "pattern.kickSnare", "pattern.hats",
                                                          "pattern.cymbals", "pattern.toms",
                                                          "pattern.percussion" };

/** The numeric seeds of one comma separated recipe key. */
std::vector<int> seedListOf(const juce::var& recipe, const char* key)
{
    std::vector<int> seeds;

    for (const auto& token : juce::StringArray::fromTokens(propertyOf(recipe, key).toString(), ",", "")) {
        const auto trimmed = token.trim();
        if (trimmed.isNotEmpty() && trimmed.containsOnly("0123456789"))
            seeds.push_back(trimmed.getIntValue());
    }

    return seeds;
}

/** The pattern row a drum role belongs to, the same mapping the controller bakes with. */
int patternGroupForRole (DrumPiece piece) noexcept
{
    switch (piece) {
        case DrumPiece::kick:
        case DrumPiece::snare:
        case DrumPiece::snareGhost:
        case DrumPiece::snareRim:
        case DrumPiece::sideStick:
        case DrumPiece::rim:        return 0;
        case DrumPiece::hatClosed:
        case DrumPiece::hatPedal:
        case DrumPiece::hatOpen:    return 1;
        case DrumPiece::ride:
        case DrumPiece::rideBell:
        case DrumPiece::crash:
        case DrumPiece::china:      return 2;
        case DrumPiece::tomLow:
        case DrumPiece::tomMid:
        case DrumPiece::tomHigh:    return 3;
        case DrumPiece::shaker:
        case DrumPiece::tambourine:
        case DrumPiece::clap:       return 4;
        default:                    return -1;
    }
}

} // namespace

//==============================================================================
struct SessionPlayerEditorView::StyleInfo {
    juce::String id;
    juce::String name;
    juce::String description;
    juce::String genre;
    juce::String meter;
    double asymmetry = 0.2;
    double energy = 0.5;
    bool isBuiltin = true;
    bool isPlayed = false;
    juce::StringArray families;
};

struct SessionPlayerEditorView::PresetInfo {
    juce::String id;
    juce::String name;
    juce::String source;
};

struct SessionPlayerEditorView::Control {
    juce::String key;
    juce::String section;
    Kind kind = Kind::slider;
    juce::String label;
    bool noteNames = false;
    bool bottom = false;

    juce::Label nameLabel;
    juce::Label valueLabel;
    std::unique_ptr<juce::Slider> slider;
    std::unique_ptr<juce::ToggleButton> toggle;
    std::unique_ptr<juce::ComboBox> combo;
    std::vector<juce::var> comboValues;

    bool hasNameLabel() const noexcept { return kind != Kind::toggle; }
    bool hasValueLabel() const noexcept { return kind == Kind::slider || kind == Kind::integer; }

    juce::String format(double value) const
    {
        if (kind == Kind::integer) {
            const int note = juce::roundToInt(value);
            return noteNames ? note_names::forMidiNote(note) : juce::String(note);
        }
        // UX: 0 to 1 amounts read as percentages, Feel as push or pull, not "0.35".
        if (key == "feel")
            return feelText(value);
        if (slider != nullptr && slider->getMinimum() == 0.0 && slider->getMaximum() == 1.0)
            return juce::String(juce::roundToInt(value * 100.0)) + "%";
        if (slider != nullptr && slider->getMinimum() == -1.0 && slider->getMaximum() == 1.0)
            return juce::String(value > 0.005 ? "+" : "") + juce::String(juce::roundToInt(value * 100.0)) + "%";
        return juce::String(value, 2);
    }

    juce::var sliderValue() const
    {
        const double value = slider != nullptr ? slider->getValue() : 0.0;
        return kind == Kind::integer ? juce::var(juce::roundToInt(value)) : juce::var(value);
    }
};

//==============================================================================
/** Interactive Complexity x Intensity XY pad with clean corner labels that never hit gridlines. */
class SessionPlayerEditorView::PadComponent final : public juce::Component, public juce::TooltipClient {
public:
    /** UX: the values live in the tooltip and in a chip while dragging, not across the gridlines. */
    juce::String getTooltip() override { return readoutText(); }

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
        const auto& d = laf.daw();
        const bool live = isEnabled();
        const auto bounds = getLocalBounds().toFloat();

        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRoundedRectangle(bounds, norma::core::radius::sm);
        g.setColour(NormaLookAndFeel::colour(t.line_edge));
        g.drawRoundedRectangle(bounds.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::sm, norma::core::border::width);

        const auto plot = plotArea();
        g.setColour(NormaLookAndFeel::colour(t.line_divider).withAlpha(0.45f));
        for (int i = 1; i < 4; ++i) {
            const float fraction = static_cast<float>(i) * 0.25f;
            const float x = plot.getX() + fraction * plot.getWidth();
            const float y = plot.getY() + fraction * plot.getHeight();
            g.drawLine(x, plot.getY(), x, plot.getBottom(), 1.0f);
            g.drawLine(plot.getX(), y, plot.getRight(), y, 1.0f);
        }

        // Each axis word sits on a knockout in the pad colour, so no gridline runs through it.
        g.setFont(laf.makeFont(norma::core::text::meta));
        for (const auto& label : axisLabels()) {
            // A label in the top or bottom row knocks out to the plot edge, so no gridline stub
            // shows between the word and the border.
            auto knockout = label.bounds.expanded(norma::core::space::s2 * 0.5f, 1.0f);
            if (knockout.getY() - plot.getY() <= norma::core::space::s4 + 1.0f)
                knockout.setTop(plot.getY());
            if (plot.getBottom() - knockout.getBottom() <= norma::core::space::s4 + 1.0f)
                knockout.setBottom(plot.getBottom());
            g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
            g.fillRect(knockout);
            g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
            g.drawText(label.text, label.bounds, juce::Justification::centredLeft, false);
        }

        const float puckX = plot.getX() + static_cast<float>(complexity) * plot.getWidth();
        const float puckY = plot.getBottom() - static_cast<float>(intensity) * plot.getHeight();
        const float radius = 6.5f;
        g.setColour(NormaLookAndFeel::colour(d.fxPill).withAlpha(0.32f));
        g.fillEllipse(puckX - radius * 1.7f, puckY - radius * 1.7f, radius * 3.4f, radius * 3.4f);
        g.setColour(NormaLookAndFeel::colour(live ? t.accent_fill : t.text_disabled));
        g.fillEllipse(puckX - radius, puckY - radius, radius * 2.0f, radius * 2.0f);
        g.setColour(NormaLookAndFeel::colour(t.solid_onFill));
        g.drawEllipse(puckX - radius, puckY - radius, radius * 2.0f, radius * 2.0f, norma::core::border::width);

        if (dragging) {
            // The live values while dragging, in a chip at the edge away from the puck.
            const auto font = laf.makeFont(norma::core::text::meta);
            const auto lines = juce::StringArray { "Complexity " + percentText(complexity),
                                                   "Intensity " + percentText(intensity) };
            const float lineHeight = norma::core::text::meta.lineHeight;
            const float pad = norma::core::space::s4;
            const float chipW = juce::jmax(text_fit::widthOf(font, lines[0]), text_fit::widthOf(font, lines[1]))
                                + pad * 2.0f + 1.0f;
            const float chipH = lineHeight * 2.0f + pad * 2.0f;
            const bool puckLow = intensity < 0.5;
            juce::Rectangle<float> chip(plot.getCentreX() - chipW * 0.5f,
                                        puckLow ? plot.getY() + pad : plot.getBottom() - pad - chipH, chipW, chipH);
            chip = chip.constrainedWithin(bounds.reduced(norma::core::border::width));
            g.setColour(NormaLookAndFeel::colour(t.surface_raised));
            g.fillRoundedRectangle(chip, norma::core::radius::sm);
            g.setColour(NormaLookAndFeel::colour(t.line_edge));
            g.drawRoundedRectangle(chip, norma::core::radius::sm, norma::core::border::width);
            g.setFont(font);
            g.setColour(NormaLookAndFeel::colour(t.text_secondary));
            g.drawText(lines[0], chip.reduced(pad).removeFromTop(lineHeight), juce::Justification::centredLeft, false);
            g.drawText(lines[1], chip.reduced(pad).withTrimmedTop(lineHeight).removeFromTop(lineHeight),
                       juce::Justification::centredLeft, false);
        }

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
        dragging = true;
        setFromPosition(event.position);
    }

    void mouseDrag(const juce::MouseEvent& event) override
    {
        if (isEnabled())
            setFromPosition(event.position);
    }

    void mouseUp(const juce::MouseEvent&) override
    {
        dragging = false;
        repaint();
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

    std::vector<AxisLabel> axisLabels() const
    {
        std::vector<AxisLabel> labels;

        const auto plot = plotArea();
        if (plot.getWidth() <= 0.0f || plot.getHeight() <= 0.0f)
            return labels;

        const auto font = laf.makeFont(norma::core::text::meta);
        const float edge = norma::core::space::s4;
        const float gap = norma::core::space::s2;
        const float lineHeight = norma::core::text::meta.lineHeight;

        const juce::String loud("Loud");
        const juce::String soft("Soft");
        const juce::String simple("Simple");
        const juce::String complex("Complex");

        const float loudWidth = text_fit::widthOf(font, loud) + 1.0f;
        const float softWidth = text_fit::widthOf(font, soft) + 1.0f;
        const float simpleWidth = text_fit::widthOf(font, simple) + 1.0f;
        const float complexWidth = text_fit::widthOf(font, complex) + 1.0f;

        const auto addLabel = [&labels, lineHeight](const juce::String& text, float x, float y, float width) {
            labels.push_back({ text, { x, y, width, lineHeight } });
        };

        if (plot.getWidth() >= loudWidth + edge * 2.0f)
            addLabel(loud, plot.getX() + edge, plot.getY() + edge, loudWidth);

        // Keep "Soft" tucked safely in bottom-left just above "Simple", never crossing the 75% gridline.
        if (plot.getHeight() >= lineHeight * 4.0f + edge * 2.0f) {
            const float simpleY = plot.getBottom() - edge - lineHeight;
            // "Soft" sits between the 50% and 75% lines when stacking it on "Simple" would put it
            // across the 75% line.
            const float line75 = plot.getY() + 0.75f * plot.getHeight();
            float softY = simpleY - lineHeight - gap;
            if (softY < line75 + 1.0f && softY + lineHeight > line75 - 1.0f)
                softY = line75 - gap - lineHeight;
            const float cxRight = plot.getX() + edge + juce::jmax(simpleWidth, softWidth);
            if (cxRight + gap <= plot.getRight() - edge - complexWidth) {
                addLabel(soft, plot.getX() + edge, softY, softWidth);
                addLabel(simple, plot.getX() + edge, simpleY, simpleWidth);
                addLabel(complex, plot.getRight() - edge - complexWidth, simpleY, complexWidth);
            }
        } else if (plot.getHeight() >= lineHeight * 2.0f + edge * 2.0f) {
            addLabel(complex, plot.getRight() - edge - complexWidth, plot.getBottom() - edge - lineHeight,
                     complexWidth);
        }

        return labels;
    }

    juce::Rectangle<float> plotArea() const
    {
        return getLocalBounds().toFloat().reduced(norma::core::space::s8);
    }

    void setFromPosition(juce::Point<float> position)
    {
        const auto plot = plotArea();
        complexity = juce::jlimit(0.0, 1.0, static_cast<double>((position.x - plot.getX()) / std::max(1.0f, plot.getWidth())));
        intensity = juce::jlimit(0.0, 1.0, static_cast<double>((plot.getBottom() - position.y) / std::max(1.0f, plot.getHeight())));
        repaint();
    }

    static juce::String percentText(double value)
    {
        return juce::String(juce::roundToInt(value * 100.0)) + "%";
    }

    juce::String readoutText() const
    {
        return "Complexity " + percentText(complexity) + ", Intensity " + percentText(intensity);
    }

    NormaLookAndFeel& laf;
    std::function<void(double, double)> onCommit;
    double complexity = 0.5;
    double intensity = 0.5;
    bool dragging = false;
};

//==============================================================================
/** Compact piano-roll preview of generated events inside the region. */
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
        if (clip == nullptr)
            return;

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
            const int pitch = note->getNoteNumber();
            low = std::min(low, pitch);
            high = std::max(high, pitch);
            shown.push_back({ beat, std::max(0.08, note->getLengthBeats().inBeats()), pitch, note->getVelocity() });
        }

        if (shown.empty())
            return;

        const auto plot = bounds.reduced(norma::core::space::s6);
        const int pitchSpan = std::max(1, high - low);
        const auto noteCol = NormaLookAndFeel::colour(t.accent_fill);

        for (const auto& s : shown) {
            const float nx = plot.getX() + static_cast<float>(s.beat / spanBeats) * plot.getWidth();
            const float nw = std::max(3.0f, static_cast<float>(s.length / spanBeats) * plot.getWidth());
            const float nyFrac = 1.0f - static_cast<float>(s.pitch - low) / static_cast<float>(pitchSpan);
            const float ny = plot.getY() + nyFrac * std::max(4.0f, plot.getHeight() - 4.0f);
            g.setColour(noteCol.withAlpha(0.35f + 0.65f * (static_cast<float>(s.velocity) / 127.0f)));
            g.fillRoundedRectangle(nx, ny, nw, 3.5f, 1.5f);
        }
    }

private:
    std::function<te::MidiClip*()> resolveClipToShow;
    NormaLookAndFeel& laf;
};

//==============================================================================
/** GPU-safe Direct2D 2D scatter map of styles by Rhythmic Asymmetry (X) vs Energy Density (Y). */
class SessionPlayerEditorView::StyleGalaxyComponent final : public juce::Component {
public:
    StyleGalaxyComponent(NormaLookAndFeel& lookAndFeel,
                         std::vector<StyleInfo>& styleList,
                         std::function<void(const juce::String&)> onSelect)
        : laf(lookAndFeel), items(styleList), selectCallback(std::move(onSelect))
    {
        setBufferedToImage(false);
        setWantsKeyboardFocus(true);
    }

    void setSelectedStyleId(const juce::String& styleId)
    {
        if (selectedId != styleId) {
            selectedId = styleId;
            repaint();
        }
    }

    void setGenreFilter(const juce::String& filter)
    {
        if (genreFilter != filter) {
            genreFilter = filter;
            repaint();
        }
    }

    void paint(juce::Graphics& g) override
    {
        const auto& t = laf.theme();
        const auto& d = laf.daw();
        const auto bounds = getLocalBounds().toFloat();

        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRoundedRectangle(bounds, norma::core::radius::sm);
        g.setColour(NormaLookAndFeel::colour(t.line_edge));
        g.drawRoundedRectangle(bounds.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::sm, norma::core::border::width);

        const auto plot = bounds.reduced(norma::core::space::s12, norma::core::space::s12);
        if (plot.getWidth() < 12.0f || plot.getHeight() < 12.0f)
            return;

        // Crosshair axes
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.fillRect(plot.getX(), plot.getCentreY(), plot.getWidth(), norma::core::border::width);
        g.fillRect(plot.getCentreX(), plot.getY(), norma::core::border::width, plot.getHeight());

        g.setFont(laf.makeFont(norma::core::text::meta));
        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.drawText("Asymmetry", plot.withHeight(norma::core::font::lineHeight::xs).withY(plot.getBottom() - norma::core::font::lineHeight::xs),
                   juce::Justification::centredRight, false);
        g.drawText("Energy", plot.withHeight(norma::core::font::lineHeight::xs),
                   juce::Justification::centredLeft, false);

        const StyleInfo* activeItem = nullptr;
        for (const auto& s : items) {
            if (! matchesFilter(s))
                continue;
            const float px = plot.getX() + static_cast<float>(std::clamp(s.asymmetry, 0.05, 0.95)) * plot.getWidth();
            const float py = plot.getBottom() - static_cast<float>(std::clamp(s.energy, 0.05, 0.95)) * plot.getHeight();
            const bool isSelected = (s.id == selectedId);
            if (isSelected)
                activeItem = &s;

            const float r = isSelected ? norma::core::space::s6 : (s.isBuiltin ? norma::core::space::s4 : norma::core::space::s2 * 1.4f);
            g.setColour(NormaLookAndFeel::colour(isSelected ? t.accent_fill : (s.isBuiltin ? t.accent_text : d.track_midi))
                            .withAlpha(isSelected ? 0.95f : 0.72f));
            g.fillEllipse(px - r, py - r, r * 2.0f, r * 2.0f);

            if (isSelected) {
                g.setColour(NormaLookAndFeel::colour(t.line_ring));
                g.drawEllipse(px - r - 2.0f, py - r - 2.0f, (r + 2.0f) * 2.0f, (r + 2.0f) * 2.0f, norma::core::border::width);
            }
        }

        if (activeItem != nullptr) {
            g.setColour(NormaLookAndFeel::colour(t.text_primary));
            g.drawText(activeItem->name, plot.withHeight(norma::core::font::lineHeight::xs),
                       juce::Justification::centredRight, true);
        }
    }

    void mouseDown(const juce::MouseEvent& event) override
    {
        const auto plot = getLocalBounds().toFloat().reduced(norma::core::space::s12, norma::core::space::s12);
        const auto pos = event.position;
        double bestDist = 18.0;
        const StyleInfo* best = nullptr;

        for (const auto& s : items) {
            if (! matchesFilter(s))
                continue;
            const float px = plot.getX() + static_cast<float>(std::clamp(s.asymmetry, 0.05, 0.95)) * plot.getWidth();
            const float py = plot.getBottom() - static_cast<float>(std::clamp(s.energy, 0.05, 0.95)) * plot.getHeight();
            const double dist = std::hypot(static_cast<double>(pos.x - px), static_cast<double>(pos.y - py));
            if (dist < bestDist) {
                bestDist = dist;
                best = &s;
            }
        }

        if (best != nullptr && selectCallback != nullptr) {
            selectedId = best->id;
            repaint();
            selectCallback(best->id);
        }
    }

private:
    bool matchesFilter(const StyleInfo& s) const
    {
        if (genreFilter.isEmpty() || genreFilter == "All Genres")
            return true;
        if (genreFilter == "Built-in")
            return s.isBuiltin;
        if (genreFilter == "Odd Meter")
            return s.meter.endsWith("/8") && (s.meter.startsWith("5/") || s.meter.startsWith("7/") || s.meter.startsWith("9/") || s.meter.startsWith("11/") || s.meter.startsWith("13/"));
        return s.genre.equalsIgnoreCase(genreFilter);
    }

    NormaLookAndFeel& laf;
    std::vector<StyleInfo>& items;
    std::function<void(const juce::String&)> selectCallback;
    juce::String selectedId;
    juce::String genreFilter { "All Genres" };
};

//==============================================================================
/** U-02 (R20 E1, DR12): the Drummer Patterns dialog. One row of 16 clickable cells per
    piece group, cycling off, probable and main, a built-in pattern menu and Use Bar as
    Pattern, which classifies the selected preview bar through the clip's DrumMap. */
class SessionPlayerEditorView::PatternsPanel final : public juce::Component {
public:
    PatternsPanel(NormaLookAndFeel& lookAndFeel,
                  std::function<void(const juce::var&)> onPatterns,
                  std::function<juce::var(int)> onUseBar,
                  std::function<int()> selectedBar,
                  std::function<void()> onCloseCallback)
        : laf(lookAndFeel),
          onChanged(std::move(onPatterns)),
          useBar(std::move(onUseBar)),
          currentBar(std::move(selectedBar)),
          onClose(std::move(onCloseCallback))
    {
        setComponentID("patternsDialog");
        setVisible(false);

        for (std::size_t group = 0; group < kPatternGroupIds.size(); ++group) {
            auto label = std::make_unique<juce::Label>();
            label->setText(kPatternGroupNames[group], juce::dontSendNotification);
            label->setFont(laf.makeFont(norma::core::text::meta));
            label->setJustificationType(juce::Justification::centredLeft);
            label->setComponentID("patternGroup_" + juce::String(kPatternGroupIds[group]));
            addAndMakeVisible(*label);
            groupLabels.push_back(std::move(label));

            for (int cell = 0; cell < kCellCount; ++cell) {
                auto button = std::make_unique<juce::TextButton>(".");
                button->setComponentID("patternCell_" + juce::String(kPatternGroupIds[group])
                                       + "_" + juce::String(cell));
                button->setWantsKeyboardFocus(false);
                button->setTooltip("Cycle off, probable and main");
                button->setConnectedEdges((cell > 0 ? juce::Button::ConnectedOnLeft : 0)
                                          | (cell + 1 < kCellCount ? juce::Button::ConnectedOnRight : 0));
                button->onClick = [this, group, cell] { cycleCell(static_cast<int>(group), cell); };
                addAndMakeVisible(*button);
                cells.push_back(std::move(button));
            }
        }

        presetBox.setComponentID("patternPresetBox");
        for (int i = 0; i < kPresetCount; ++i)
            presetBox.addItem(presets()[static_cast<std::size_t>(i)].name, i + 1);
        presetBox.setTextWhenNothingSelected("Pattern presets...");
        presetBox.onChange = [this] { applyPreset(presetBox.getSelectedId() - 1); };
        addAndMakeVisible(presetBox);

        useBarButton.setButtonText("Use Bar as Pattern");
        useBarButton.setComponentID("patternUseBar");
        useBarButton.setTooltip("Copy the selected preview bar into the pattern");
        useBarButton.onClick = [this] { applyBar(); };
        addAndMakeVisible(useBarButton);

        doneButton.setButtonText("Done");
        doneButton.setComponentID("patternDone");
        doneButton.setTooltip("Close the Patterns dialog");
        doneButton.onClick = [this] {
            if (onClose)
                onClose();
            else
                setVisible(false);
        };
        addAndMakeVisible(doneButton);

        resetPatterns();
    }

    void setPatternsFromRecipe(const juce::var& recipe)
    {
        for (std::size_t group = 0; group < kPatternGroupIds.size(); ++group) {
            auto text = propertyOf(recipe, kPatternRecipeKeys[group]).toString();
            if (text.isEmpty())
                text = juce::String::repeatedString(".", kCellCount);

            text = text.substring(0, kCellCount).paddedRight('.', kCellCount);
            patterns[group] = text;
        }

        syncCells();
    }

    juce::var patternsVar() const
    {
        auto object = makeObject();
        for (std::size_t group = 0; group < kPatternGroupIds.size(); ++group)
            object.getDynamicObject()->setProperty(kPatternGroupIds[group], patterns[group]);
        return object;
    }

    void applyTheme()
    {
        const auto& t = laf.theme();

        presetBox.setColour(juce::ComboBox::textColourId, NormaLookAndFeel::colour(t.text_primary));
        presetBox.setColour(juce::ComboBox::backgroundColourId, NormaLookAndFeel::colour(t.surface_raised));
        presetBox.setColour(juce::ComboBox::outlineColourId, NormaLookAndFeel::colour(t.line_edge));

        for (auto* button : { &useBarButton, &doneButton }) {
            button->setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(t.surface_raised));
            button->setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_primary));
        }

        for (auto& label : groupLabels)
            label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));

        syncCells();
    }

    void paint(juce::Graphics& g) override
    {
        const auto& t = laf.theme();
        const auto bounds = getLocalBounds().toFloat();

        g.setColour(NormaLookAndFeel::colour(t.surface_base));
        g.fillRoundedRectangle(bounds, norma::core::radius::sm);
        g.setColour(NormaLookAndFeel::colour(t.line_edge));
        g.drawRoundedRectangle(bounds.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::sm, norma::core::border::width);

        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.setFont(laf.makeFont(norma::core::text::heading));
        g.drawText("Patterns", getLocalBounds().reduced(px(norma::core::space::s12))
                                 .removeFromTop(px(norma::core::font::lineHeight::md)),
                   juce::Justification::centredLeft, false);
    }

    void resized() override
    {
        auto area = getLocalBounds().reduced(px(norma::core::space::s12));
        area.removeFromTop(px(norma::core::font::lineHeight::md));

        auto header = area.removeFromTop(px(norma::core::size::controlSm));
        doneButton.setBounds(header.removeFromRight(px(norma::core::space::s48 * 1.4f)));
        header.removeFromRight(px(norma::core::space::s8));
        presetBox.setBounds(header.removeFromRight(px(norma::core::space::s48 * 3.6f)));
        area.removeFromTop(px(norma::core::space::s6));

        auto useRow = area.removeFromBottom(px(norma::core::size::controlSm));
        useBarButton.setBounds(useRow.removeFromLeft(px(norma::core::space::s48 * 3.4f)));
        area.removeFromBottom(px(norma::core::space::s6));

        const int rowHeight = std::max(px(norma::core::size::controlSm),
                                       area.getHeight() / static_cast<int>(kPatternGroupIds.size()));
        const int labelWidth = px(norma::core::space::s48 * 2.4f);

        for (std::size_t group = 0; group < kPatternGroupIds.size(); ++group) {
            auto row = area.removeFromTop(rowHeight);
            auto labelArea = row.removeFromLeft(labelWidth);
            groupLabels[group]->setBounds(labelArea);
            row.removeFromLeft(px(norma::core::space::s4));

            const int cellWidth = std::max(2, row.getWidth() / kCellCount);

            for (int cell = 0; cell < kCellCount; ++cell) {
                auto cellArea = (cell + 1 == kCellCount) ? row : row.removeFromLeft(cellWidth);
                cells[static_cast<std::size_t>(group) * kCellCount + static_cast<std::size_t>(cell)]
                    ->setBounds(cellArea.reduced(1, px(norma::core::space::s2)));
            }
        }
    }

private:
    static constexpr int kCellCount = 16;
    static constexpr int kPresetCount = 4;

    struct Preset {
        const char* name;
        const char* kickSnare;
        const char* hats;
        const char* cymbals;
        const char* toms;
        const char* percussion;
    };

    static const std::array<Preset, kPresetCount>& presets()
    {
        static const std::array<Preset, kPresetCount> list {{
            { "Straight",  "2...2...2...2...", "2.2.2.2.2.2.2.2.", "................", "................", "................" },
            { "Backbeat",  "2...2...2...2...", "2.2.2.2.2.2.2.2.", "2...............", "................", "................" },
            { "Busy Hats", "2...2...2...2...", "2121212121212121", "................", "................", "................" },
            { "Fill Bar",  "2...2...2...2...", "................", "2...............", "2...2...2.2.2.2.", "................" }
        }};
        return list;
    }

    void resetPatterns()
    {
        for (auto& pattern : patterns)
            pattern = juce::String::repeatedString(".", kCellCount);
        syncCells();
    }

    void cycleCell(int group, int cell)
    {
        if (! juce::isPositiveAndBelow(group, static_cast<int>(kPatternGroupIds.size()))
            || ! juce::isPositiveAndBelow(cell, kCellCount))
            return;

        auto& text = patterns[static_cast<std::size_t>(group)];
        const char symbol = text[cell];
        const char next = symbol == '.' ? '1' : (symbol == '1' ? '2' : '.');

        text = text.substring(0, cell) + juce::String::charToString(next) + text.substring(cell + 1);
        syncCells();
        notifyChanged();
    }

    void applyPreset(int index)
    {
        if (! juce::isPositiveAndBelow(index, kPresetCount))
            return;

        const auto& preset = presets()[static_cast<std::size_t>(index)];
        const std::array<const char*, 5> values { preset.kickSnare, preset.hats, preset.cymbals,
                                                  preset.toms, preset.percussion };

        for (std::size_t group = 0; group < values.size(); ++group)
            patterns[group] = juce::String(values[group]).paddedRight('.', kCellCount).substring(0, kCellCount);

        syncCells();
        notifyChanged();
    }

    void applyBar()
    {
        const int bar = currentBar ? currentBar() : 0;
        const auto built = useBar ? useBar(bar) : juce::var();

        if (auto* object = built.getDynamicObject()) {
            for (std::size_t group = 0; group < kPatternGroupIds.size(); ++group) {
                auto text = object->getProperty(juce::Identifier(kPatternGroupIds[group])).toString();
                patterns[group] = text.paddedRight('.', kCellCount).substring(0, kCellCount);
            }

            syncCells();
            notifyChanged();
        }
    }

    void notifyChanged()
    {
        if (onChanged)
            onChanged(patternsVar());
    }

    void syncCells()
    {
        const auto& t = laf.theme();

        for (std::size_t group = 0; group < kPatternGroupIds.size(); ++group)
            for (int cell = 0; cell < kCellCount; ++cell) {
                auto& button = *cells[group * kCellCount + static_cast<std::size_t>(cell)];
                const char symbol = patterns[group][cell];

                button.setButtonText(symbol == '.' ? juce::String(".") : juce::String::charToString(symbol));

                const auto colour = symbol == '2' ? t.accent_text
                                   : symbol == '1' ? t.text_primary
                                                   : t.text_tertiary;
                button.setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(surfaceFor(symbol)));
                button.setColour(juce::TextButton::buttonOnColourId, NormaLookAndFeel::colour(t.accent_fill));
                button.setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(colour));
                button.setColour(juce::TextButton::textColourOnId, NormaLookAndFeel::colour(t.accent_onFill));
            }
    }

    juce::uint32 surfaceFor(char symbol) const
    {
        const auto& t = laf.theme();

        if (symbol == '2')
            return t.accent_fill;
        if (symbol == '1')
            return t.surface_raised;
        return t.surface_sunken;
    }

    NormaLookAndFeel& laf;
    std::function<void(const juce::var&)> onChanged;
    std::function<juce::var(int)> useBar;
    std::function<int()> currentBar;
    std::function<void()> onClose;

    std::array<juce::String, 5> patterns;
    std::vector<std::unique_ptr<juce::Label>> groupLabels;
    std::vector<std::unique_ptr<juce::TextButton>> cells;
    juce::ComboBox presetBox;
    juce::TextButton useBarButton;
    juce::TextButton doneButton;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PatternsPanel)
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
    setLookAndFeel(&laf);
    setWantsKeyboardFocus(true);

    playerDisplayName = propertyOf(PlayerController::describeParams(playerType), "displayName").toString();
    titleFullText = playerDisplayName + ": " + clipToUse.getName();
    title.setText(titleFullText, juce::dontSendNotification);
    title.setFont(laf.makeFont(norma::core::text::heading));
    title.setMinimumHorizontalScale(1.0f);
    addAndMakeVisible(title);

    // U-08 (R20 E8): the default visible why line on the Main tab.
    whyLabel.setComponentID("whyLabel");
    whyLabel.setFont(laf.makeFont(norma::core::text::meta));
    whyLabel.setJustificationType(juce::Justification::centredLeft);
    whyLabel.setText("", juce::dontSendNotification);
    addAndMakeVisible(whyLabel);

    // U-09 (R20 E9): the follow alignment line, also on the Main tab by default.
    followStatusLabel.setComponentID("followStatus");
    followStatusLabel.setFont(laf.makeFont(norma::core::text::meta));
    followStatusLabel.setJustificationType(juce::Justification::centredLeft);
    followStatusLabel.setText("", juce::dontSendNotification);
    addAndMakeVisible(followStatusLabel);

    styleLabel.setText("Style", juce::dontSendNotification);
    styleLabel.setFont(laf.makeFont(norma::core::text::meta));
    addAndMakeVisible(styleLabel);

    const auto styleInfo = PlayerController::describeStyles(playerType);
    const auto styleList = propertyOf(styleInfo, "styles");

    // K3a: the played phrases come first, one style per bank genre, and the sketch styles after.
    juce::StringArray genreFacets;
    {
        const auto played = propertyOf(styleInfo, "played");

        if (auto* list = played.getArray())
        {
            int idx = 0;

            for (const auto& entry : *list)
            {
                const auto genre = propertyOf(entry, "genre").toString();

                if (genre.isEmpty())
                    continue;

                genreFacets.addIfNotAlreadyThere("Played");

                StyleInfo style;
                style.id = PhraseBank::styleId(playerType == "drummer" ? "drums" : playerType, genre);
                style.name = propertyOf(entry, "name").toString();
                style.description = "Played phrases";
                style.genre = "Played";
                style.isBuiltin = false;
                style.isPlayed = true;
                style.asymmetry = 0.14 + 0.12 * static_cast<double>(idx % 5);
                style.energy = 0.25 + 0.14 * static_cast<double>((idx * 3) % 5);
                styles.push_back(std::move(style));
                ++idx;
            }
        }
    }

    if (auto* list = styleList.getArray()) {
        int idx = 0;
        for (const auto& entry : *list) {
            StyleInfo style;
            style.id = propertyOf(entry, "id").toString();
            style.name = propertyOf(entry, "name").toString();
            style.description = propertyOf(entry, "description").toString();
            style.genre = "Built-in";
            style.isBuiltin = true;
            style.asymmetry = 0.14 + 0.12 * static_cast<double>(idx % 5);
            style.energy = 0.25 + 0.14 * static_cast<double>((idx * 3) % 5);
            const auto families = propertyOf(entry, "grooveFamilies");
            if (auto* familyList = families.getArray())
                for (const auto& family : *familyList)
                    style.families.add(family.toString());
            styles.push_back(std::move(style));
            ++idx;
        }
    }

    if (const auto exemplaInst = ExemplaLibrary::instrumentForPlayerType(playerType); exemplaInst.isNotEmpty()) {
        const auto exempla = propertyOf(styleInfo, "exempla");
        if (auto* genres = propertyOf(exempla, "genres").getArray(); genres != nullptr && ! genres->isEmpty()) {
            for (const auto& genreEntry : *genres) {
                const auto genreName = propertyOf(genreEntry, "genre").toString();
                if (genreName.isEmpty())
                    continue;
                // K3a: the sketch facets and their style names say what they are.
                const auto sketchFacet = "Sketch · " + genreName;
                genreFacets.addIfNotAlreadyThere(sketchFacet);

                auto* gStyles = propertyOf(genreEntry, "styles").getArray();
                if (gStyles == nullptr || gStyles->isEmpty())
                    continue;

                for (const auto& s : *gStyles) {
                    const auto styleName = s.toString();
                    if (styleName.isEmpty())
                        continue;

                    StyleInfo si;
                    si.id = genreName + "/" + exemplaInst + "/" + styleName;
                    si.name = sketchFacet + " / " + styleName;
                    si.genre = sketchFacet;
                    si.isBuiltin = false;
                    if (const auto* card = ExemplaLibrary::shared().findStyle(exemplaInst, si.id)) {
                        if (! card->meters.empty())
                            si.meter = juce::String(card->meters.front().first) + "/" + juce::String(card->meters.front().second);
                        double asym = 0.18;
                        if (! card->v2.phaseWarpLowBpm.empty()) {
                            double lo = card->v2.phaseWarpLowBpm.front(), hi = lo;
                            for (double w : card->v2.phaseWarpLowBpm) { lo = std::min(lo, w); hi = std::max(hi, w); }
                            if (hi > 0.0) asym = std::clamp((hi - lo) / hi, 0.05, 0.95);
                        } else if (si.meter == "7/8" || si.meter == "9/8" || si.meter == "5/8" || si.meter == "11/8") {
                            asym = 0.72;
                        }
                        si.asymmetry = asym;
                        const double tempoNorm = std::clamp((static_cast<double>(card->tempoMin + card->tempoMax) * 0.5 - 60.0) / 130.0, 0.0, 1.0);
                        si.energy = std::clamp(0.6 * tempoNorm + 0.4 * (card->v2.present ? card->v2.kickLockWeight : 0.5), 0.08, 0.95);
                    }
                    styles.push_back(std::move(si));
                }
            }
        }
    }

    facetFilterBox.addItem("All Genres", 1);
    facetFilterBox.addItem("Built-in", 2);
    facetFilterBox.addItem("Odd Meter", 3);
    for (int i = 0; i < genreFacets.size(); ++i)
        facetFilterBox.addItem(genreFacets[i], 4 + i);
    facetFilterBox.setSelectedId(1, juce::dontSendNotification);
    facetFilterBox.setWantsKeyboardFocus(true);
    facetFilterBox.setTooltip("Filter styles by genre or meter");
    facetFilterBox.onChange = [this] {
        const auto filterText = facetFilterBox.getText();
        rebuildStyleBoxItems(filterText);
        if (galaxyView != nullptr)
            galaxyView->setGenreFilter(filterText);
    };
    addAndMakeVisible(facetFilterBox);

    rebuildStyleBoxItems("All Genres");
    styleBox.setWantsKeyboardFocus(true);
    styleBox.setTitle("Style");
    styleBox.onChange = [this] {
        if (updatingTopControls)
            return;
        const int index = styleBox.getSelectedId() - 1;
        if (juce::isPositiveAndBelow(index, static_cast<int>(styles.size()))) {
            activeStyleId = styles[static_cast<size_t>(index)].id;
            if (galaxyView != nullptr)
                galaxyView->setSelectedStyleId(activeStyleId);
            pushStyle(activeStyleId);
        }
    };
    addAndMakeVisible(styleBox);

    presetLabel.setText("Preset", juce::dontSendNotification);
    presetLabel.setFont(laf.makeFont(norma::core::text::meta));
    addAndMakeVisible(presetLabel);

    const auto presetVar = PlayerController::describePresets(playerType);
    if (auto* pList = presetVar.getArray()) {
        // U-10 (R20 E10): the picker groups built-in and user presets and shows the source.
        auto addGroup = [this, pList](const char* source, const char* heading) {
            bool headingAdded = false;

            for (const auto& entry : *pList) {
                if (propertyOf(entry, "source").toString() != source)
                    continue;

                if (! headingAdded) {
                    presetBox.addSectionHeading(heading);
                    headingAdded = true;
                }

                PresetInfo pi;
                pi.id = propertyOf(entry, "id").toString();
                pi.name = propertyOf(entry, "name").toString();
                pi.source = source;
                presets.push_back(pi);
                presetBox.addItem(pi.name, static_cast<int>(presets.size()));
            }
        };

        addGroup("builtin", "Built-in Presets");
        addGroup("user", "User Presets");
    }
    presetBox.setComponentID("presetBox");
    presetBox.setTextWhenNothingSelected("Presets...");
    presetBox.setWantsKeyboardFocus(true);
    presetBox.onChange = [this] {
        if (updatingTopControls)
            return;
        const int index = presetBox.getSelectedId() - 1;
        auto* clip = resolveClip();
        if (clip != nullptr && juce::isPositiveAndBelow(index, static_cast<int>(presets.size()))) {
            PlayerController::applyPreset(*clip, presets[static_cast<size_t>(index)].id, nullptr);
            refreshFromClip();
            if (onChanged)
                onChanged();
        }
    };
    addAndMakeVisible(presetBox);

    static constexpr const char* kTabNames[2] { "Main", "Details" };
    for (std::size_t i = 0; i < tabButtons.size(); ++i) {
        auto& btn = tabButtons[i];
        btn.setButtonText(kTabNames[i]);
        btn.setWantsKeyboardFocus(true);
        btn.setConnectedEdges((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                              | (i + 1 < tabButtons.size() ? juce::Button::ConnectedOnRight : 0));
        btn.onClick = [this, i] { setActiveTab(static_cast<int>(i)); };
        addAndMakeVisible(btn);
    }

    topFollowLabel.setText("Follow", juce::dontSendNotification);
    topFollowLabel.setFont(laf.makeFont(norma::core::text::meta));
    addAndMakeVisible(topFollowLabel);

    topFollowBox.setWantsKeyboardFocus(true);
    topFollowBox.setTextWhenNothingSelected("Follow...");
    topFollowBox.setTooltip("Lock rhythm and kick accents to any track in your Edit");
    topFollowBox.onChange = [this] {
        if (updatingTopControls)
            return;
        const int idx = topFollowBox.getSelectedId() - 1;
        if (juce::isPositiveAndBelow(idx, static_cast<int>(topFollowValues.size())))
            applyParams(makeParams("followTrackId", juce::var(topFollowValues[static_cast<std::size_t>(idx)]), true));
    };
    addAndMakeVisible(topFollowBox);

    description.setFont(laf.makeFont(norma::core::text::meta));
    addAndMakeVisible(description);

    if (playerType == "drummer") {
        drummerLabel.setText("Drummer", juce::dontSendNotification);
        drummerLabel.setFont(laf.makeFont(norma::core::text::meta));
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
            if (updatingTopControls)
                return;
            const int index = drummerBox.getSelectedId() - 1;
            if (juce::isPositiveAndBelow(index, static_cast<int>(drummerValues.size())))
                applyParams(makeParams("drummer", juce::var(drummerValues[static_cast<size_t>(index)]), true));
        };
        addAndMakeVisible(drummerBox);
    }

    //==========================================================================
    // Full per-type controls (rendered cleanly on Details tab, also backs tests)
    if (playerType == "drummer") {
        detailsSection = "Feel";
        addControl(Kind::slider, "ghostAmount", "Ghost Notes", 0.0, 1.0, false);
        addControl(Kind::slider, "dynamics", "Dynamics", 0.0, 1.0, false);
        addControl(Kind::slider, "fills", "Fills", 0.0, 1.0, false);
        addControl(Kind::slider, "fillComplexity", "Fill Complexity", 0.0, 1.0, false);
        addControl(Kind::slider, "swing", "Swing", 0.0, 1.0, false);
        addControl(Kind::slider, "feel", "Feel", -1.0, 1.0, false);

        detailsSection = "Performance";
        addControl(Kind::slider, "variation", "Variation", 0.0, 1.0, false);
        addControl(Kind::slider, "hatOpenness", "Hat Openness", 0.0, 1.0, false);
        addControl(Kind::slider, "humanize", "Humanize", 0.0, 1.0, false);

        detailsSection = "Kit";
        auto& percussion = addControl(Kind::combo, "percussion", "Percussion", 0.0, 1.0, false);
        addChoice(percussion, "Off", juce::var("off"));
        addChoice(percussion, "Tambourine", juce::var("tambourine"));
        addChoice(percussion, "Shaker", juce::var("shaker"));
        addChoice(percussion, "Claps", juce::var("claps"));
        addChoice(percussion, "Auto", juce::var("auto"));

        auto& brushMode = addControl(Kind::combo, "brushMode", "Brushes", 0.0, 1.0, false);
        addChoice(brushMode, "Off", juce::var("off"));
        addChoice(brushMode, "Taps", juce::var("taps"));
        addChoice(brushMode, "Sweep", juce::var("sweep"));
        addChoice(brushMode, "Auto", juce::var("auto"));

        // U-03: no snare mode key existed before; the control owns snareMode (auto, center,
        // rimshot, sideStick) and the generator applies it when the style allows.
        auto& snareMode = addControl(Kind::combo, "snareMode", "Snare", 0.0, 1.0, false);
        addChoice(snareMode, "Auto", juce::var("auto"));
        addChoice(snareMode, "Centre", juce::var("center"));
        addChoice(snareMode, "Rimshot", juce::var("rimshot"));
        addChoice(snareMode, "Side Stick", juce::var("sideStick"));

        auto& tomsMode = addControl(Kind::combo, "tomsMode", "Toms", 0.0, 1.0, false);
        addChoice(tomsMode, "On", juce::var("on"));
        addChoice(tomsMode, "Fills Only", juce::var("fillsOnly"));
        addChoice(tomsMode, "Off", juce::var("off"));

        detailsSection = "Tempo and Band";
        // 2H-A11: tempoMode keeps an explicit Auto choice beside the three feel buttons.
        auto& tempoMode = addControl(Kind::combo, "tempoMode", "Tempo Mode", 0.0, 1.0, false);
        addChoice(tempoMode, "Auto", juce::var("auto"));
        addChoice(tempoMode, "Half Time", juce::var("half"));
        addChoice(tempoMode, "1x Normal", juce::var("normal"));
        addChoice(tempoMode, "Double Time", juce::var("double"));

        addControl(Kind::combo, "followTrackId", "Follow", 0.0, 1.0, true);
        // K1: the drummer's Lock. How strongly kick and snare lean toward the followed part;
        // the style's own pattern always stays underneath.
        addControl(Kind::slider, "followStrength", "Follow Lock", 0.0, 1.0, false);
    } else if (playerType == "bass") {
        detailsSection = "Performance";
        addControl(Kind::slider, "melody", "Melody", 0.0, 1.0, false);
        addControl(Kind::slider, "octaves", "Octaves", 0.0, 1.0, false);
        addControl(Kind::slider, "phrasing", "Phrasing", 0.0, 1.0, false);
        addControl(Kind::slider, "slides", "Slides", 0.0, 1.0, false);
        addControl(Kind::slider, "ghostsAndMutes", "Dead Notes and Mutes", 0.0, 1.0, false);
        addControl(Kind::slider, "dynamics", "Dynamics", 0.0, 1.0, false);
        addControl(Kind::slider, "fills", "Turnarounds", 0.0, 1.0, false);
        addControl(Kind::slider, "fillComplexity", "Turnaround Complexity", 0.0, 1.0, false);
        addControl(Kind::slider, "followStrength", "Lock to Kick", 0.0, 1.0, false);

        detailsSection = "Articulation";
        auto& slideMode = addControl(Kind::combo, "slideMode", "Slide Mode", 0.0, 1.0, false);
        addChoice(slideMode, "Pitch Bend", juce::var("pitchBend"));
        addChoice(slideMode, "Studio Bass", juce::var("studioBass"));
        addChoice(slideMode, "Overlap", juce::var("overlap"));
        addControl(Kind::integer, "slideRange", "Slide Range", 0.0, 24.0, false);
        addControl(Kind::toggle, "pickupHits", "Pickup Hits", 0.0, 1.0, false);
        auto& lockMode = addControl(Kind::combo, "lockMode", "Lock Mode", 0.0, 1.0, false);
        addChoice(lockMode, "Auto", juce::var("auto"));
        addChoice(lockMode, "Kick Only", juce::var("kickOnly"));
        addChoice(lockMode, "Snare Space", juce::var("snareSpace"));
        addChoice(lockMode, "Off", juce::var("off"));

        detailsSection = "Feel";
        addControl(Kind::slider, "swing", "Swing", 0.0, 1.0, false);
        addControl(Kind::slider, "feel", "Feel", -1.0, 1.0, false);
        addControl(Kind::slider, "humanize", "Humanize", 0.0, 1.0, false);
        addControl(Kind::integer, "lowestNote", "Lowest Note", 23.0, 36.0, false).noteNames = true;
        addControl(Kind::integer, "highestNote", "Highest Note", 43.0, 64.0, false).noteNames = true;

        detailsSection = "Band";
        addControl(Kind::combo, "followTrackId", "Follow", 0.0, 1.0, true);
        addControl(Kind::toggle, "followChords", "Follow Chords", 0.0, 1.0, true);
        addControl(Kind::toggle, "swingLock", "Swing Lock", 0.0, 1.0, true);
    } else if (playerType == "synth") {
        detailsSection = "Pattern";
        auto& rateCtrl = addControl(Kind::combo, "rate", "Rate", 1.0, 8.0, false);
        addChoice(rateCtrl, "1/4 (1)", juce::var(1));
        addChoice(rateCtrl, "1/8 (2)", juce::var(2));
        addChoice(rateCtrl, "1/16 (4)", juce::var(4));
        addChoice(rateCtrl, "1/32 (8)", juce::var(8));
        addControl(Kind::slider, "gate", "Gate", 0.05, 1.5, false);
        addControl(Kind::slider, "complexity", "Complexity", 0.0, 1.0, false);
        addControl(Kind::integer, "octaveRange", "Octave Range", 1.0, 4.0, false);
        addControl(Kind::integer, "phraseLength", "Phrase Length", 1.0, 8.0, false);
        addControl(Kind::slider, "slideTime", "Slide Time", 0.0, 1.0, false);
        addControl(Kind::toggle, "legato", "Legato", 0.0, 1.0, false);

        detailsSection = "Variation";
        addControl(Kind::slider, "rhythmVariation", "Rhythm Variation", 0.0, 1.0, false);
        addControl(Kind::slider, "octaveVariation", "Octave Variation", 0.0, 1.0, false);
        addControl(Kind::slider, "melodyVariation", "Melody Variation", 0.0, 1.0, false);

        detailsSection = "LFO";
        addControl(Kind::toggle, "lfoEnabled", "LFO", 0.0, 1.0, false);
        auto& lfoShape = addControl(Kind::combo, "lfoShape", "LFO Shape", 0.0, 1.0, false);
        addChoice(lfoShape, "Auto", juce::var("auto"));
        addChoice(lfoShape, "Sine", juce::var("sine"));
        addChoice(lfoShape, "Triangle", juce::var("triangle"));
        addChoice(lfoShape, "Saw", juce::var("saw"));
        addChoice(lfoShape, "Square", juce::var("square"));
        addChoice(lfoShape, "Random", juce::var("random"));

        auto& lfoSync = addControl(Kind::combo, "lfoSync", "LFO Sync", 0.0, 1.0, false);
        addChoice(lfoSync, "Auto", juce::var("auto"));
        addChoice(lfoSync, "Region", juce::var("region"));
        addChoice(lfoSync, "Chord", juce::var("chord"));
        addChoice(lfoSync, "Beats", juce::var("beats"));
        addChoice(lfoSync, "Free", juce::var("free"));
        addChoice(lfoSync, "Random", juce::var("random"));

        addControl(Kind::slider, "lfoRate", "LFO Rate", 0.0, 16.0, false);
        addControl(Kind::integer, "lfoDepth", "LFO Depth", 0.0, 127.0, false);
        addControl(Kind::integer, "lfoController", "LFO CC", 0.0, 127.0, false);

        detailsSection = "Feel";
        addControl(Kind::slider, "intensity", "Intensity", 0.0, 1.0, false);
        addControl(Kind::slider, "humanize", "Humanize", 0.0, 1.0, false);

        detailsSection = "Band";
        addControl(Kind::combo, "followTrackId", "Follow", 0.0, 1.0, true);
        addControl(Kind::toggle, "followChords", "Follow Chords", 0.0, 1.0, true);
        addControl(Kind::toggle, "swingLock", "Swing Lock", 0.0, 1.0, true);
    } else if (playerType == "percussion") {
        detailsSection = "Groove";
        addControl(Kind::slider, "density", "Density", 0.0, 1.0, false);
        addControl(Kind::slider, "intensity", "Intensity", 0.0, 1.0, false);
        addControl(Kind::slider, "dynamics", "Dynamics", 0.0, 1.0, false);
        addControl(Kind::slider, "fills", "Fills", 0.0, 1.0, false);
        addControl(Kind::toggle, "usul", "Usul Accents", 0.0, 1.0, false);
        addControl(Kind::toggle, "duckDrums", "Duck Drummer Fills", 0.0, 1.0, false);
        detailsSection = "Feel";
        addControl(Kind::slider, "swing", "Swing", 0.0, 1.0, false);
        addControl(Kind::slider, "feel", "Feel", -1.0, 1.0, false);
        addControl(Kind::slider, "humanize", "Humanize", 0.0, 1.0, false);
        detailsSection = "Band";
        addControl(Kind::combo, "followTrackId", "Follow", 0.0, 1.0, true);
    } else if (playerType == "guitar") {
        detailsSection = "Technique";
        addControl(Kind::slider, "strumSpeed", "Strum Speed", 0.0, 1.0, false);
        addControl(Kind::slider, "palmMute", "Palm Mute", 0.0, 1.0, false);
        addControl(Kind::integer, "capo", "Capo", 0.0, 7.0, false);
        addControl(Kind::slider, "complexity", "Complexity", 0.0, 1.0, false);
        addControl(Kind::slider, "intensity", "Intensity", 0.0, 1.0, false);
        addControl(Kind::slider, "dynamics", "Dynamics", 0.0, 1.0, false);
        addControl(Kind::slider, "fills", "Fills", 0.0, 1.0, false);
        detailsSection = "Feel";
        addControl(Kind::slider, "swing", "Swing", 0.0, 1.0, false);
        addControl(Kind::slider, "feel", "Feel", -1.0, 1.0, false);
        addControl(Kind::slider, "humanize", "Humanize", 0.0, 1.0, false);
        detailsSection = "Band";
        addControl(Kind::combo, "followTrackId", "Follow", 0.0, 1.0, true);
        addControl(Kind::toggle, "followChords", "Follow Chords", 0.0, 1.0, true);
    } else if (playerType == "strings") {
        detailsSection = "Articulation";
        addControl(Kind::slider, "swell", "Bow Swell", 0.0, 1.0, false);
        addControl(Kind::slider, "pizzicato", "Pizzicato", 0.0, 1.0, false);
        addControl(Kind::slider, "complexity", "Complexity", 0.0, 1.0, false);
        addControl(Kind::slider, "intensity", "Intensity", 0.0, 1.0, false);
        addControl(Kind::slider, "dynamics", "Dynamics", 0.0, 1.0, false);
        detailsSection = "Feel";
        addControl(Kind::slider, "feel", "Feel", -1.0, 1.0, false);
        addControl(Kind::slider, "humanize", "Humanize", 0.0, 1.0, false);
        detailsSection = "Band";
        addControl(Kind::combo, "followTrackId", "Follow", 0.0, 1.0, true);
        addControl(Kind::toggle, "followChords", "Follow Chords", 0.0, 1.0, true);
    } else if (playerType == "horns") {
        detailsSection = "Section";
        addControl(Kind::toggle, "drop2", "Drop-2 Voicing", 0.0, 1.0, false);
        addControl(Kind::toggle, "breathGaps", "Breath Gaps", 0.0, 1.0, false);
        addControl(Kind::toggle, "brassFalls", "Brass Falls", 0.0, 1.0, false);
        addControl(Kind::slider, "intensity", "Intensity", 0.0, 1.0, false);
        addControl(Kind::slider, "dynamics", "Dynamics", 0.0, 1.0, false);
        addControl(Kind::slider, "fills", "Fills", 0.0, 1.0, false);
        detailsSection = "Feel";
        addControl(Kind::slider, "feel", "Feel", -1.0, 1.0, false);
        addControl(Kind::slider, "humanize", "Humanize", 0.0, 1.0, false);
        detailsSection = "Band";
        addControl(Kind::combo, "followTrackId", "Follow", 0.0, 1.0, true);
        addControl(Kind::toggle, "followChords", "Follow Chords", 0.0, 1.0, true);
    } else {
        detailsSection = "Voicing";
        addControl(Kind::slider, "extensions", "Extensions", 0.0, 1.0, false);
        addControl(Kind::slider, "strum", "Strum", -1.0, 1.0, false);
        addControl(Kind::slider, "dynamics", "Dynamics", 0.0, 1.0, false);
        addControl(Kind::slider, "fills", "Fills", 0.0, 1.0, false);
        addControl(Kind::slider, "fillComplexity", "Fill Complexity", 0.0, 1.0, false);
        addControl(Kind::integer, "leftPosition", "Left Hand Position", 36.0, 57.0, false).noteNames = true;
        addControl(Kind::integer, "rightPosition", "Right Hand Position", 55.0, 79.0, false).noteNames = true;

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

        detailsSection = "Hands";
        addControl(Kind::toggle, "leftHand", "Left Hand", 0.0, 1.0, false);
        addControl(Kind::toggle, "rightHand", "Right Hand", 0.0, 1.0, false);

        auto& lhStyle = addControl(Kind::combo, "lhStyle", "Left Hand Style", 0.0, 1.0, false);
        addChoice(lhStyle, "Auto", juce::var("auto"));
        addChoice(lhStyle, "Follow Right Hand", juce::var("followRightHand"));
        addChoice(lhStyle, "Sustain Only", juce::var("sustainOnly"));
        addChoice(lhStyle, "Root Fifth Octave", juce::var("rootFifthOctave"));
        addChoice(lhStyle, "Broken", juce::var("broken"));

        auto& rhMode = addControl(Kind::combo, "rhMode", "Right Hand Mode", 0.0, 1.0, false);
        addChoice(rhMode, "Common Tone", juce::var("commonTone"));
        addChoice(rhMode, "Fixed Inversion", juce::var("fixedInversion"));

        addControl(Kind::slider, "movement", "Movement", 0.0, 1.0, false);

        detailsSection = "Feel";
        addControl(Kind::slider, "swing", "Swing", 0.0, 1.0, false);
        addControl(Kind::slider, "feel", "Feel", -1.0, 1.0, false);
        addControl(Kind::slider, "humanize", "Humanize", 0.0, 1.0, false);

        detailsSection = "Band";
        addControl(Kind::combo, "followTrackId", "Follow", 0.0, 1.0, true);
        addControl(Kind::toggle, "followChords", "Follow Chords", 0.0, 1.0, true);
        addControl(Kind::toggle, "swingLock", "Swing Lock", 0.0, 1.0, true);
    }
    detailsSection = {};

    pad = std::make_unique<PadComponent>(laf, [this](double x, double y) { pushXY(x, y); });
    addChildComponent(*pad);

    // UX wave: the two sliders that replace the pad for every style but the synth basses.
    // They write exactly the recipe values the pad wrote: complexity and intensity, 0 to 1.
    auto setupPairSlider = [this](std::unique_ptr<juce::Slider>& slider, juce::Label& label,
                                  juce::Label& valueLabel, const juce::String& title) {
        slider = std::make_unique<juce::Slider>(juce::Slider::LinearHorizontal, juce::Slider::NoTextBox);
        slider->setRange(0.0, 1.0, 0.01);
        slider->setWantsKeyboardFocus(true);
        slider->setTitle(title);
        auto* rawSlider = slider.get();
        auto* rawValue = &valueLabel;
        rawSlider->onValueChange = [this, rawSlider, rawValue] {
            rawValue->setText(juce::String(juce::roundToInt(rawSlider->getValue() * 100.0)) + "%",
                              juce::dontSendNotification);
            if (! rawSlider->isMouseButtonDown())
                pushSliderPair();
        };
        rawSlider->onDragEnd = [this] { pushSliderPair(); };
        addChildComponent(*slider);

        label.setText(title, juce::dontSendNotification);
        label.setFont(laf.makeFont(norma::core::text::meta));
        label.setMinimumHorizontalScale(1.0f);
        addChildComponent(label);

        valueLabel.setText("50%", juce::dontSendNotification);
        valueLabel.setBorderSize(juce::BorderSize<int>(0));
        valueLabel.setFont(laf.makeFont(norma::core::text::meta));
        valueLabel.setJustificationType(juce::Justification::centredRight);
        valueLabel.setMinimumHorizontalScale(1.0f);
        addChildComponent(valueLabel);
    };
    setupPairSlider(complexitySlider, complexityLabel, complexityValueLabel, "Complexity");
    setupPairSlider(intensitySlider, intensityLabel, intensityValueLabel, "Intensity");


    galaxyView = std::make_unique<StyleGalaxyComponent>(laf, styles, [this](const juce::String& chosenId) {
        activeStyleId = chosenId;
        for (int i = 0; i < static_cast<int>(styles.size()); ++i) {
            if (styles[static_cast<std::size_t>(i)].id == chosenId) {
                styleBox.setSelectedId(i + 1, juce::dontSendNotification);
                break;
            }
        }
        pushStyle(chosenId);
    });
    addChildComponent(*galaxyView);

    galaxyToggle.setComponentID("styleGalaxyToggle");
    galaxyToggle.setWantsKeyboardFocus(true);
    galaxyToggle.setTooltip("Toggle 2D Exempla Style Galaxy");
    // The Galaxy button sits on Details, but the galaxy itself opens on Main: go there to show it.
    galaxyToggle.onClick = [this] {
        if (activeTab != 0) {
            setActiveTab(0);
            toggleStyleGalaxy(true);
            return;
        }
        toggleStyleGalaxy(! galaxyOpen);
    };
    addAndMakeVisible(galaxyToggle);

    preview = std::make_unique<PreviewComponent>([this] { return resolveClip(); }, laf);
    addAndMakeVisible(*preview);

    newSeed.setWantsKeyboardFocus(true);
    newSeed.onClick = [this] { pushSeed(); };
    addChildComponent(newSeed);

    regenerateButton.setComponentID("regenerate");
    regenerateButton.setWantsKeyboardFocus(true);
    regenerateButton.setTooltip("Regenerate the region");
    regenerateButton.onClick = [this] { showRegenerateMenu(); };
    addAndMakeVisible(regenerateButton);

    convert.setWantsKeyboardFocus(true);
    convert.onClick = [this] { convertNow(); };
    addAndMakeVisible(convert);

    if (playerType == "drummer") {
        patternsButton.setWantsKeyboardFocus(true);
        patternsButton.setComponentID("patternsButton");
        patternsButton.onClick = [this] { openPatternsPanel(! patternsOpen); };
        addAndMakeVisible(patternsButton);
    }

    auditionToggle.setWantsKeyboardFocus(true);
    auditionToggle.setComponentID("auditionPlay");
    auditionToggle.setTooltip("Loop the region while you edit");
    auditionToggle.onClick = [this] { toggleAudition(); };
    addAndMakeVisible(auditionToggle);

    extractChordsBtn.setWantsKeyboardFocus(true);
    extractChordsBtn.setComponentID("extractChords");
    extractChordsBtn.setTooltip("Extract chords from followed melodic MIDI track to Chord Track");
    extractChordsBtn.onClick = [this] {
        auto* clip = resolveClip();
        if (clip == nullptr)
            return;

        auto& edit = session.getEdit();
        te::AudioTrack* sourceTrack = nullptr;
        const auto followId = PlayerController::resolvedFollowTrack(*clip);
        if (followId.isValid())
            sourceTrack = te::findAudioTrackForID(edit, followId);

        auto trackHasMelodicMidi = [](const te::AudioTrack* t) {
            if (t == nullptr)
                return false;
            for (auto* c : t->getClips()) {
                if (auto* mc = dynamic_cast<te::MidiClip*>(c))
                    if (!mc->isMuted() && !PlayerController::isDrummerRegion(*mc)
                        && mc->getMidiChannel().getChannelNumber() != 10
                        && mc->getSequence().getNumNotes() > 0)
                        return true;
            }
            return false;
        };

        if (!trackHasMelodicMidi(sourceTrack)) {
            sourceTrack = nullptr;
            for (auto* t : te::getAudioTracks(edit)) {
                if (trackHasMelodicMidi(t)) {
                    sourceTrack = t;
                    break;
                }
            }
        }

        if (sourceTrack == nullptr)
            return;

        const auto pos = clip->getPosition();
        const double startBeat = edit.tempoSequence.toBeats(pos.getStart()).inBeats();
        const double endBeat = edit.tempoSequence.toBeats(pos.getEnd()).inBeats();
        if (ChordController::extractChordsFromTrack(edit, *sourceTrack, startBeat, endBeat) > 0) {
            refreshFromClip();
            if (onChanged)
                onChanged();
        }
    };
    addAndMakeVisible(extractChordsBtn);

    // U-05: the take strip controls.
    takeA.setComponentID("takeA");
    takeB.setComponentID("takeB");
    newTakeButton.setComponentID("newTake");
    takePinButton.setComponentID("takePin");
    newFillButton.setComponentID("newFill");
    takeA.setTooltip("Switch to the first take");
    takeB.setTooltip("Switch to the second take");
    newTakeButton.setTooltip("Add a new take with a fresh seed");
    takePinButton.setTooltip("Keep the active take through new takes");
    newFillButton.setTooltip("Regenerate only the fill bars");

    for (auto* button : { &takeA, &takeB, &newTakeButton, &takePinButton })
        button->setWantsKeyboardFocus(true);
    for (auto* button : { &takeA, &takeB, &newTakeButton, &takePinButton, &newFillButton })
        addChildComponent(button);

    newFillButton.onClick = [this] {
        auto* clip = resolveClip();
        if (clip == nullptr || playerType != "drummer")
            return;
        const int seed = juce::Random::getSystemRandom().nextInt(0x7ffffffe) + 1;
        if (PlayerController::newFill(*clip, seed, nullptr, "New Fill")) {
            refreshFromClip();
            if (onChanged)
                onChanged();
        }
    };

    takeA.onClick = [this] {
        auto* clip = resolveClip();
        if (clip == nullptr)
            return;
        const auto seeds = seedListOf(PlayerController::getRecipe(*clip), "takeSeeds");
        if (! seeds.empty() && PlayerController::setActiveTake(*clip, seeds.front(), nullptr, "Take A")) {
            refreshFromClip();
            if (onChanged)
                onChanged();
        }
    };

    takeB.onClick = [this] {
        auto* clip = resolveClip();
        if (clip == nullptr)
            return;
        const auto seeds = seedListOf(PlayerController::getRecipe(*clip), "takeSeeds");
        if (! seeds.empty()) {
            const int seed = seeds.size() > 1 ? seeds[1] : seeds.front();
            if (PlayerController::setActiveTake(*clip, seed, nullptr, "Take B")) {
                refreshFromClip();
                if (onChanged)
                    onChanged();
            }
        }
    };

    newTakeButton.onClick = [this] {
        auto* clip = resolveClip();
        if (clip != nullptr && PlayerController::newTake(*clip, nullptr, "New Take")) {
            refreshFromClip();
            if (onChanged)
                onChanged();
        }
    };

    takePinButton.onClick = [this] {
        auto* clip = resolveClip();
        if (clip == nullptr)
            return;
        const int seed = activeTakeSeed();
        if (seed > 0 && PlayerController::pinTake(*clip, seed, nullptr, std::nullopt, "Pin Take")) {
            refreshFromClip();
            if (onChanged)
                onChanged();
        }
    };

    for (int i = 0; i < 8; ++i) {
        auto button = std::make_unique<juce::TextButton>();
        button->setWantsKeyboardFocus(false);
        button->setTooltip("Select take " + juce::String(i + 1));
        button->onClick = [this, i] {
            auto* clip = resolveClip();
            if (clip == nullptr)
                return;
            const auto recipe = PlayerController::getRecipe(*clip);
            const auto seeds = seedListOf(recipe, "takeSeeds");
            if (juce::isPositiveAndBelow(i, static_cast<int>(seeds.size()))
                && PlayerController::setActiveTake(*clip, seeds[static_cast<std::size_t>(i)], nullptr,
                                                   "Switch Take")) {
                refreshFromClip();
                if (onChanged)
                    onChanged();
            }
        };
        addAndMakeVisible(*button);
        takeSeedButtons.push_back(std::move(button));
    }

    patternsPanel = std::make_unique<PatternsPanel>(
        laf,
        [this](const juce::var& patterns) { requestPatterns(patterns); },
        [this](int bar) { return buildBarPattern(bar); },
        [this] { return drumPreviewFirstBar; },
        [this] { openPatternsPanel(false); });
    addChildComponent(*patternsPanel);

    buildMainControls();

    setSize(px(norma::core::space::s48 * 20.0f), px(norma::core::space::s48 * 6.5f));
    setActiveTab(0);
    applyThemeColours();
    refreshFromClip();
}

SessionPlayerEditorView::~SessionPlayerEditorView()
{
    flushPendingChanges();
    stopAudition(true);
    setLookAndFeel(nullptr);
}

void SessionPlayerEditorView::setOnEditChords(std::function<void()> callback)
{
    onEditChords = std::move(callback);
    editChordsBtn.setEnabled(onEditChords != nullptr && playerType != "drummer");
}

void SessionPlayerEditorView::buildMainControls()
{
    if (playerType == "drummer") {
        for (std::size_t i = 0; i < kitPadButtons.size(); ++i) {
            auto& btn = kitPadButtons[i];
            btn.setButtonText(kKitPads[i].label);
            btn.setWantsKeyboardFocus(true);
            btn.setTooltip("Toggle " + juce::String(kKitPads[i].label) + " hits in this kit");
            btn.onClick = [this, i] {
                const juce::uint32 grp = kKitPads[i].mask;
                const bool wasOn = (currentPieceMask & grp) != 0u;
                const juce::uint32 nextMask = wasOn ? (currentPieceMask & ~grp) : (currentPieceMask | grp);
                currentPieceMask = nextMask;
                applyParams(makeParams("pieceMask", juce::var(static_cast<juce::int64>(nextMask)), true));
            };
            addAndMakeVisible(btn);
        }

        static constexpr const char* kFeelNames[3] { "Half Time", "1x Normal", "Double Time" };
        for (std::size_t i = 0; i < feelTimeButtons.size(); ++i) {
            auto& btn = feelTimeButtons[i];
            btn.setButtonText(kFeelNames[i]);
            btn.setWantsKeyboardFocus(true);
            btn.setConnectedEdges((i > 0 ? juce::Button::ConnectedOnLeft : 0)
                                  | (i + 1 < feelTimeButtons.size() ? juce::Button::ConnectedOnRight : 0));
            btn.onClick = [this, i] {
                // A2-06 (R20 DR11): an explicit choice sets tempoMode, so auto no longer
                // overrides it. The flags stay in step for the older readers.
                static constexpr const char* kModes[3] { "half", "normal", "double" };
                auto params = makeParams("tempoMode", juce::var(kModes[i]), true);
                params.getDynamicObject()->setProperty(juce::Identifier("halfTime"), i == 0);
                params.getDynamicObject()->setProperty(juce::Identifier("doubleTime"), i == 2);
                applyParams(params);
            };
            addAndMakeVisible(btn);
        }

        setupMainKnob(mainKnobs[0], "fills", "Fills", 0.0, 1.0, 0.01);
        setupMainKnob(mainKnobs[1], "ghostAmount", "Ghosts", 0.0, 1.0, 0.01);
        setupMainKnob(mainKnobs[2], "dynamics", "Dynamics", 0.0, 1.0, 0.01);
        setupMainKnob(mainKnobs[3], "feel", "Feel", -1.0, 1.0, 0.01, false, true);
    } else if (playerType == "bass") {
        setupMainKnob(mainKnobs[0], "followStrength", "Lock", 0.0, 1.0, 0.01);
        setupMainKnob(mainKnobs[1], "melody", "Melody", 0.0, 1.0, 0.01);
        setupMainKnob(mainKnobs[2], "octaves", "Octaves", 0.0, 1.0, 0.01);
        setupMainKnob(mainKnobs[3], "phrasing", "Phrasing", 0.0, 1.0, 0.01);

        static constexpr const char* kStrNames[2] { "4-String (E1)", "5-String (B0)" };
        for (int i = 0; i < 2; ++i) {
            auto& btn = bassStringButtons[static_cast<std::size_t>(i)];
            btn.setButtonText(kStrNames[i]);
            btn.setWantsKeyboardFocus(true);
            btn.onClick = [this, lo = (i == 0 ? 28 : 23), hi = 55] {
                auto params = makeParams("lowestNote", juce::var(lo), true);
                params.getDynamicObject()->setProperty(juce::Identifier("highestNote"), hi);
                applyParams(params);
            };
            addAndMakeVisible(btn);
        }

        mainToggleA.setButtonText("Slides On");
        mainToggleA.setClickingTogglesState(true);
        mainToggleA.onClick = [this] {
            applyParams(makeParams("slides", juce::var(mainToggleA.getToggleState() ? 0.45 : 0.0), true));
        };
        addAndMakeVisible(mainToggleA);

        mainToggleB.setButtonText("Follow Chords");
        mainToggleB.setClickingTogglesState(true);
        mainToggleB.onClick = [this] {
            applyParams(makeParams("followChords", juce::var(mainToggleB.getToggleState()), true));
        };
        addAndMakeVisible(mainToggleB);

        editChordsBtn.onClick = [this] {
            if (onEditChords)
                onEditChords();
        };
        addAndMakeVisible(editChordsBtn);
    } else if (playerType == "synth") {
        setupMainKnob(mainKnobs[0], "rate", "Rate", 1.0, 8.0, 1.0, true);
        // SynthPlayerGenerator::normalised only accepts rates 1, 2, 4, 8; map step slider or snap in onValueChange
        if (mainKnobs[0].knob != nullptr) {
            auto snapRate = [](double v) {
                if (v < 1.5) return 1.0;
                if (v < 3.0) return 2.0;
                if (v < 6.0) return 4.0;
                return 8.0;
            };
            mainKnobs[0].knob->setValueFormatter([snapRate](double v) {
                const int r = juce::roundToInt(snapRate(v));
                if (r == 1) return juce::String("1/4");
                if (r == 2) return juce::String("1/8");
                if (r == 4) return juce::String("1/16");
                return juce::String("1/32");
            });
            mainKnobs[0].knob->onValueChange = [this, snapRate] {
                if (updatingTopControls || mainKnobs[0].knob == nullptr)
                    return;
                const int snapped = juce::roundToInt(snapRate(mainKnobs[0].knob->getValue()));
                const juce::String txt = snapped == 1 ? "1/4" : (snapped == 2 ? "1/8" : (snapped == 4 ? "1/16" : "1/32"));
                mainKnobs[0].valueLabel.setText(txt, juce::dontSendNotification);
                requestParams(makeParams("rate", juce::var(snapped), true));
            };
            mainKnobs[0].knob->onDragEnd = [this, snapRate] {
                if (mainKnobs[0].knob != nullptr) {
                    const int snapped = juce::roundToInt(snapRate(mainKnobs[0].knob->getValue()));
                    mainKnobs[0].knob->setValue(static_cast<double>(snapped), juce::dontSendNotification);
                    requestParams(makeParams("rate", juce::var(snapped), true));
                }
                flushPendingChanges();
                dragGestureActive = false;
                dragTransactionOpened = false;
            };
        }
        setupMainKnob(mainKnobs[1], "gate", "Gate", 0.05, 1.5, 0.01);
        setupMainKnob(mainKnobs[2], "octaveRange", "Octaves", 1.0, 4.0, 1.0, true);
        setupMainKnob(mainKnobs[3], "intensity", "Intensity", 0.0, 1.0, 0.01);

        mainToggleA.setButtonText("Follow Chords");
        mainToggleA.setClickingTogglesState(true);
        mainToggleA.onClick = [this] {
            applyParams(makeParams("followChords", juce::var(mainToggleA.getToggleState()), true));
        };
        addAndMakeVisible(mainToggleA);

        mainToggleB.setButtonText("Legato");
        mainToggleB.setClickingTogglesState(true);
        mainToggleB.onClick = [this] {
            applyParams(makeParams("legato", juce::var(mainToggleB.getToggleState()), true));
        };
        addAndMakeVisible(mainToggleB);

        editChordsBtn.onClick = [this] {
            if (onEditChords)
                onEditChords();
        };
        addAndMakeVisible(editChordsBtn);
    } else if (playerType == "percussion") {
        setupMainKnob(mainKnobs[0], "density", "Density", 0.0, 1.0, 0.01);
        setupMainKnob(mainKnobs[1], "fills", "Fills", 0.0, 1.0, 0.01);
        setupMainKnob(mainKnobs[2], "dynamics", "Dynamics", 0.0, 1.0, 0.01);
        setupMainKnob(mainKnobs[3], "feel", "Feel", -1.0, 1.0, 0.01, false, true);

        mainToggleA.setButtonText("Duck Fills");
        mainToggleA.setClickingTogglesState(true);
        mainToggleA.onClick = [this] {
            applyParams(makeParams("duckDrums", juce::var(mainToggleA.getToggleState()), true));
        };
        addAndMakeVisible(mainToggleA);

        mainToggleB.setButtonText("Usul Weights");
        mainToggleB.setClickingTogglesState(true);
        mainToggleB.onClick = [this] {
            applyParams(makeParams("usul", juce::var(mainToggleB.getToggleState()), true));
        };
        addAndMakeVisible(mainToggleB);
    } else if (playerType == "guitar") {
        setupMainKnob(mainKnobs[0], "strumSpeed", "Strum Speed", 0.0, 1.0, 0.01);
        setupMainKnob(mainKnobs[1], "palmMute", "Palm Mute", 0.0, 1.0, 0.01);
        setupMainKnob(mainKnobs[2], "fills", "Fills", 0.0, 1.0, 0.01);
        setupMainKnob(mainKnobs[3], "dynamics", "Dynamics", 0.0, 1.0, 0.01);

        mainToggleA.setButtonText("Follow Chords");
        mainToggleA.setClickingTogglesState(true);
        mainToggleA.onClick = [this] {
            applyParams(makeParams("followChords", juce::var(mainToggleA.getToggleState()), true));
        };
        addAndMakeVisible(mainToggleA);

        mainToggleB.setButtonText("Heavy Mute");
        mainToggleB.setClickingTogglesState(true);
        mainToggleB.onClick = [this] {
            applyParams(makeParams("palmMute", juce::var(mainToggleB.getToggleState() ? 0.85 : 0.15), true));
        };
        addAndMakeVisible(mainToggleB);

        editChordsBtn.onClick = [this] {
            if (onEditChords)
                onEditChords();
        };
        addAndMakeVisible(editChordsBtn);
    } else if (playerType == "strings") {
        setupMainKnob(mainKnobs[0], "swell", "Bow Swell", 0.0, 1.0, 0.01);
        setupMainKnob(mainKnobs[1], "pizzicato", "Pizzicato", 0.0, 1.0, 0.01);
        setupMainKnob(mainKnobs[2], "complexity", "Complexity", 0.0, 1.0, 0.01);
        setupMainKnob(mainKnobs[3], "dynamics", "Dynamics", 0.0, 1.0, 0.01);

        mainToggleA.setButtonText("Follow Chords");
        mainToggleA.setClickingTogglesState(true);
        mainToggleA.onClick = [this] {
            applyParams(makeParams("followChords", juce::var(mainToggleA.getToggleState()), true));
        };
        addAndMakeVisible(mainToggleA);

        mainToggleB.setButtonText("Pizzicato Mode");
        mainToggleB.setClickingTogglesState(true);
        mainToggleB.onClick = [this] {
            applyParams(makeParams("pizzicato", juce::var(mainToggleB.getToggleState() ? 0.90 : 0.0), true));
        };
        addAndMakeVisible(mainToggleB);

        editChordsBtn.onClick = [this] {
            if (onEditChords)
                onEditChords();
        };
        addAndMakeVisible(editChordsBtn);
    } else if (playerType == "horns") {
        setupMainKnob(mainKnobs[0], "fills", "Fills", 0.0, 1.0, 0.01);
        setupMainKnob(mainKnobs[1], "intensity", "Intensity", 0.0, 1.0, 0.01);
        setupMainKnob(mainKnobs[2], "dynamics", "Dynamics", 0.0, 1.0, 0.01);
        setupMainKnob(mainKnobs[3], "feel", "Feel", -1.0, 1.0, 0.01, false, true);

        mainToggleA.setButtonText("Drop-2 Voicing");
        mainToggleA.setClickingTogglesState(true);
        mainToggleA.onClick = [this] {
            applyParams(makeParams("drop2", juce::var(mainToggleA.getToggleState()), true));
        };
        addAndMakeVisible(mainToggleA);

        mainToggleB.setButtonText("Brass Falls");
        mainToggleB.setClickingTogglesState(true);
        mainToggleB.onClick = [this] {
            applyParams(makeParams("brassFalls", juce::var(mainToggleB.getToggleState()), true));
        };
        addAndMakeVisible(mainToggleB);

        editChordsBtn.onClick = [this] {
            if (onEditChords)
                onEditChords();
        };
        addAndMakeVisible(editChordsBtn);
    } else {
        setupMainKnob(mainKnobs[0], "rightVoices", "Voices", 0.0, 5.0, 1.0, true);
        setupMainKnob(mainKnobs[1], "extensions", "Extensions", 0.0, 1.0, 0.01);
        setupMainKnob(mainKnobs[2], "strum", "Strum", -1.0, 1.0, 0.01, false, true);
        setupMainKnob(mainKnobs[3], "dynamics", "Dynamics", 0.0, 1.0, 0.01);

        const std::pair<const char*, const char*> vChoices[] {
            { "Auto", "auto" }, { "Root", "root" }, { "Root + Octave", "rootOctave" },
            { "Root + Fifth", "rootFifth" }, { "Shell", "shell" }, { "Steady Eighths", "steady8ths" }, { "Off", "off" }
        };
        for (int i = 0; i < 7; ++i)
            keysVoicingBox.addItem(vChoices[i].first, i + 1);
        // UX: the combo had no name (report 57). Say what it sets, in the tooltip and to screen readers.
        keysVoicingBox.setTitle("Left Hand Voicing");
        keysVoicingBox.setTooltip("Left Hand Voicing: what the left hand plays under the chords");
        keysVoicingBox.onChange = [this] {
            if (updatingTopControls)
                return;
            static constexpr const char* kIds[7] { "auto", "root", "rootOctave", "rootFifth", "shell", "steady8ths", "off" };
            const int idx = keysVoicingBox.getSelectedId() - 1;
            if (idx >= 0 && idx < 7)
                applyParams(makeParams("leftVoicing", juce::var(kIds[idx]), true));
        };
        addAndMakeVisible(keysVoicingBox);

        mainToggleA.setButtonText("Follow Chords");
        mainToggleA.setClickingTogglesState(true);
        mainToggleA.onClick = [this] {
            applyParams(makeParams("followChords", juce::var(mainToggleA.getToggleState()), true));
        };
        addAndMakeVisible(mainToggleA);

        mainToggleB.setButtonText("Sustain Pedal");
        mainToggleB.setClickingTogglesState(true);
        mainToggleB.onClick = [this] {
            applyParams(makeParams("sustainPedal", juce::var(mainToggleB.getToggleState() ? 1 : 0), true));
        };
        addAndMakeVisible(mainToggleB);

        editChordsBtn.onClick = [this] {
            if (onEditChords)
                onEditChords();
        };
        addAndMakeVisible(editChordsBtn);
    }
}

void SessionPlayerEditorView::setupMainKnob(RotarySlot& slot,
                                            const juce::String& key,
                                            const juce::String& titleText,
                                            double minV,
                                            double maxV,
                                            double stepV,
                                            bool integer,
                                            bool signedVal,
                                            bool ms)
{
    slot.key = key;
    slot.minVal = minV;
    slot.maxVal = maxV;
    slot.step = stepV;
    slot.isInteger = integer;
    slot.isSigned = signedVal;
    slot.isMs = ms;

    slot.titleLabel.setText(titleText, juce::dontSendNotification);
    slot.titleLabel.setFont(laf.makeFont(norma::core::text::meta));
    slot.titleLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(slot.titleLabel);

    slot.valueLabel.setFont(laf.makeFont(norma::core::text::meta, true));
    slot.valueLabel.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(slot.valueLabel);

    auto fmt = [integer, signedVal, key](double v) {
        // 2H-A11: rightVoices 0 is Auto, not a missing voice count.
        if (key == "rightVoices")
            return v < 0.5 ? juce::String("Auto") : juce::String(juce::roundToInt(v));
        if (key == "gate")
            return juce::String(v, 2);
        if (integer)
            return juce::String(juce::roundToInt(v));
        if (key == "feel")
            return feelText(v);
        if (signedVal)
            return (v > 0.005 ? "+" : "") + juce::String(juce::roundToInt(v * 100.0)) + "%";
        return juce::String(juce::roundToInt(v * 100.0)) + "%";
    };

    slot.knob = std::make_unique<KantusKnob>(laf);
    slot.knob->setRange(minV, maxV, stepV);
    slot.knob->setWantsKeyboardFocus(true);
    slot.knob->setValueFormatter(fmt);
    slot.knob->setShowValuePopup(false);
    slot.knob->onDragStart = [this] {
        dragGestureActive = true;
        dragTransactionOpened = false;
    };
    slot.knob->onValueChange = [this, &slot, fmt, integer] {
        if (updatingTopControls || slot.knob == nullptr)
            return;
        slot.valueLabel.setText(fmt(slot.knob->getValue()), juce::dontSendNotification);
        requestParams(makeParams(slot.key, integer ? juce::var(juce::roundToInt(slot.knob->getValue()))
                                                   : juce::var(slot.knob->getValue()), true));
    };
    slot.knob->onDragEnd = [this, &slot, integer] {
        if (slot.knob != nullptr)
            requestParams(makeParams(slot.key, integer ? juce::var(juce::roundToInt(slot.knob->getValue()))
                                                       : juce::var(slot.knob->getValue()), true));
        dragGestureActive = false;
        flushPendingChanges();
        dragTransactionOpened = false;
    };
    addAndMakeVisible(*slot.knob);
}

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
    control->section = detailsSection;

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
    if (playerType != "drummer")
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
        addChoice(control, track->getName(), juce::var(track->itemID.toString()));
    }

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

void SessionPlayerEditorView::rebuildTopFollowItems(const juce::var& current)
{
    topFollowBox.clear(juce::dontSendNotification);
    topFollowValues.clear();

    auto addItem = [&](const juce::String& lbl, const juce::String& id) {
        topFollowValues.push_back(id);
        topFollowBox.addItem(lbl, static_cast<int>(topFollowValues.size()));
    };

    if (playerType != "drummer")
        addItem("Drummer (Auto)", "auto");
    addItem("None", "");

    auto* clip = resolveClip();
    if (clip != nullptr) {
        for (auto* track : te::getAudioTracks(clip->edit)) {
            if (track == clip->getTrack())
                continue;
            addItem(track->getName(), track->itemID.toString());
        }
    }

    const juce::String curStr = current.toString();
    int selectedIdx = -1;
    for (int i = 0; i < static_cast<int>(topFollowValues.size()); ++i) {
        if (topFollowValues[static_cast<std::size_t>(i)] == curStr) {
            selectedIdx = i;
            break;
        }
    }
    if (selectedIdx < 0 && curStr.isNotEmpty() && clip != nullptr) {
        juce::String name = curStr;
        if (auto* namedTrack = te::findTrackForID(clip->edit, te::EditItemID::fromString(curStr)))
            name = namedTrack->getName();
        addItem(name, curStr);
        selectedIdx = static_cast<int>(topFollowValues.size()) - 1;
    }
    topFollowBox.setSelectedId(selectedIdx >= 0 ? selectedIdx + 1 : 1, juce::dontSendNotification);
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

//==============================================================================
std::vector<SessionPlayerEditorView::DrumPreviewCell>
SessionPlayerEditorView::buildDrumPreview (const te::MidiClip& clip)
{
    // A-09 (R20 E7): the kit's own map decides what a note is, so an 808 tom or rim is
    // not drawn as a hat, and the whole region is covered one sixteenth step at a time.
    std::vector<DrumPreviewCell> cells;
    const auto map = PlayerController::drumMapFor (clip);
    const auto& sequence = clip.getSequence();
    const double lengthBeats = juce::jmax (1.0, clip.getLengthInBeats().inBeats());
    const int lastStep = juce::jmax (0, static_cast<int> (std::ceil (lengthBeats * 4.0 - 1.0e-6)) - 1);

    for (int i = 0; i < sequence.getNumNotes(); ++i) {
        auto* note = sequence.getNote(i);
        if (note == nullptr)
            continue;

        const int pitch = note->getNoteNumber();

        if (pitch == 4)                       // hi-hat CC4 controller, not a hit
            continue;

        const double beat = note->getStartBeat().inBeats();
        if (beat < 0.0 || beat >= lengthBeats - 1.0e-9)
            continue;

        const int step = std::clamp (juce::roundToInt (beat * 4.0), 0, lastStep);
        const auto piece = map.pieceFor (pitch);
        const int velocity = note->getVelocity();

        auto cell = std::find_if (cells.begin(), cells.end(), [step, piece] (const DrumPreviewCell& c) {
            return c.step == step && c.piece == piece;
        });

        if (cell == cells.end()) {
            DrumPreviewCell fresh;
            fresh.step = step;
            fresh.piece = piece;
            fresh.velocity = velocity;
            cells.push_back (fresh);
        } else {
            cell->velocity = std::max (cell->velocity, velocity);
        }
    }

    std::sort (cells.begin(), cells.end(), [] (const DrumPreviewCell& a, const DrumPreviewCell& b) {
        if (a.step != b.step)
            return a.step < b.step;
        return static_cast<int> (a.piece) < static_cast<int> (b.piece);
    });

    return cells;
}

std::vector<SessionPlayerEditorView::VoicingPreviewStep>
SessionPlayerEditorView::buildVoicingPreview (const te::MidiClip& clip)
{
    // U-07 (R20 E7): the voicing pane for bass and keys. Every sixteenth step that has notes
    // becomes one entry with its pitch set, top line, hand split and chord symbol.
    std::vector<VoicingPreviewStep> steps;

    if (clip.getSequence().getNumNotes() == 0)
        return steps;

    const auto type = PlayerController::playerType(clip);
    if (type != "bass" && type != "keys" && type != "synth"
        && type != "guitar" && type != "strings" && type != "horns" && type != "percussion")
        return steps;

    const auto recipe = PlayerController::getRecipe(clip);
    const int leftPos = static_cast<int>(std::lround(propertyOf(recipe, "leftPosition").isVoid()
                                                         ? 45.0
                                                         : static_cast<double>(propertyOf(recipe, "leftPosition"))));
    const int rightPos = static_cast<int>(std::lround(propertyOf(recipe, "rightPosition").isVoid()
                                                          ? 64.0
                                                          : static_cast<double>(propertyOf(recipe, "rightPosition"))));
    const int split = (leftPos + rightPos) / 2;
    const auto context = PlayerController::contextFor(clip);
    const double lengthBeats = juce::jmax(1.0, clip.getLengthInBeats().inBeats());

    std::map<int, std::set<int>> byStep;

    for (auto* note : clip.getSequence().getNotes()) {
        const double beat = note->getStartBeat().inBeats();
        if (beat < 0.0 || beat >= lengthBeats - 1.0e-9)
            continue;
        byStep[juce::roundToInt(beat * 4.0)].insert(note->getNoteNumber());
    }

    int previousTop = -1;

    for (const auto& [step, pitches] : byStep) {
        VoicingPreviewStep entry;
        entry.step = step;
        entry.pitches.assign(pitches.begin(), pitches.end());
        entry.topPitch = entry.pitches.back();
        entry.chordSymbol = context.chordAt(static_cast<double>(step) * 0.25 + 0.001).symbol;

        if (type == "keys") {
            for (int pitch : entry.pitches) {
                if (pitch < split)
                    entry.leftPitches.push_back(pitch);
                else
                    entry.rightPitches.push_back(pitch);
            }
        }

        entry.octaveJump = type == "bass" && previousTop > 0
                           && std::abs(entry.topPitch - previousTop) >= 12;
        previousTop = entry.topPitch;
        steps.push_back(std::move(entry));
    }

    return steps;
}

int SessionPlayerEditorView::drumPreviewBarCount() const
{
    auto* clip = resolveClip();
    if (clip == nullptr)
        return 0;

    const int perBar = drumPreviewStepsPerBar (*clip);
    const int total = drumPreviewTotalSteps (*clip);
    return juce::jmax (1, (total + perBar - 1) / perBar);
}

bool SessionPlayerEditorView::scrollDrumPreviewByBar (int deltaBars)
{
    const int lastBar = std::max (0, drumPreviewBarCount() - 1);
    const int next = std::clamp (drumPreviewFirstBar + deltaBars, 0, lastBar);
    const bool moved = next != drumPreviewFirstBar;
    drumPreviewFirstBar = next;

    if (moved)
        repaint (drumStepsBounds);

    return moved;
}

int SessionPlayerEditorView::getDrumPreviewBarCountForTest() const
{
    return drumPreviewBarCount();
}

bool SessionPlayerEditorView::scrollDrumPreviewForTest (int deltaBars)
{
    return scrollDrumPreviewByBar (deltaBars);
}

int SessionPlayerEditorView::patternStripBar() const
{
    auto* clip = resolveClip();
    if (clip == nullptr)
        return -1;

    const int barCount = drumPreviewBarCount();
    if (barCount <= 0)
        return -1;

    // The bar under the playhead when it is inside the region, else the first bar.
    auto& edit = clip->edit;
    const double playheadBeat = edit.tempoSequence.toBeats(edit.getTransport().getPosition()).inBeats();
    const double startBeat = edit.tempoSequence.toBeats(clip->getPosition().getStart()).inBeats();
    const double endBeat = edit.tempoSequence.toBeats(clip->getPosition().getEnd()).inBeats();
    const int stepsPerBar = drumPreviewStepsPerBar(*clip);

    if (playheadBeat >= startBeat && playheadBeat < endBeat) {
        const int bar = static_cast<int>((playheadBeat - startBeat) * 4.0) / juce::jmax(1, stepsPerBar);
        return juce::jlimit(0, barCount - 1, bar);
    }

    return 0;
}

std::array<SessionPlayerEditorView::PatternDotState, 16>
SessionPlayerEditorView::patternDotsForBar(int bar) const
{
    std::array<PatternDotState, 16> dots {};
    dots.fill(PatternDotState::empty);

    auto* clip = resolveClip();
    if (clip == nullptr || bar < 0)
        return dots;

    const int stepsPerBar = juce::jmax(1, drumPreviewStepsPerBar(*clip));
    const int firstStep = bar * stepsPerBar;
    const bool drummer = playerType == "drummer" || playerType == "percussion";

    // The loudest note that starts on each sixteenth of the bar, and whether a note starts there.
    std::array<int, 16> loudest {};
    std::array<bool, 16> starts {};
    loudest.fill(0);
    starts.fill(false);

    const auto drumMap = drummer ? PlayerController::drumMapFor(*clip) : DrumMap::byId("gm");

    auto& notes = clip->getSequence();
    const double lengthBeats = juce::jmax(1.0, clip->getLengthInBeats().inBeats());

    for (int i = 0; i < notes.getNumNotes(); ++i) {
        auto* note = notes.getNote(i);
        if (note == nullptr)
            continue;

        const double beat = note->getStartBeat().inBeats();
        if (beat < 0.0 || beat >= lengthBeats - 1.0e-9)
            continue;

        const int step = juce::roundToInt(beat * 4.0);
        const int local = step - firstStep;
        if (local < 0 || local >= stepsPerBar || local >= 16)
            continue;

        // A drummer's strip shows the kick and the snare only.
        if (drummer) {
            const auto piece = drumMap.pieceFor(note->getNoteNumber());
            if (drumPreviewRowFor(piece) > 1)
                continue;
        }

        starts[static_cast<std::size_t>(local)] = true;
        loudest[static_cast<std::size_t>(local)] =
            juce::jmax(loudest[static_cast<std::size_t>(local)], static_cast<int>(note->getVelocity()));
    }

    // The bar's 70th percentile of the velocities on sixteenths where a note starts.
    std::vector<int> velocities;
    for (const auto v : loudest)
        if (v > 0)
            velocities.push_back(v);

    if (velocities.empty())
        return dots;

    std::sort(velocities.begin(), velocities.end());
    const std::size_t index = static_cast<std::size_t>(
        std::min<double>(static_cast<double>(velocities.size()) - 1.0,
                         0.7 * static_cast<double>(velocities.size() - 1)));
    const int percentile = velocities[index];

    for (int s = 0; s < 16; ++s) {
        const auto i = static_cast<std::size_t>(s);
        if (! starts[i])
            dots[i] = PatternDotState::empty;
        else
            dots[i] = loudest[i] >= percentile ? PatternDotState::bright : PatternDotState::dim;
    }

    return dots;
}

std::array<SessionPlayerEditorView::PatternDotState, 16>
SessionPlayerEditorView::getPatternStripForTest() const
{
    return patternDotsForBar(patternStripBar());
}

int SessionPlayerEditorView::getPatternStripBarForTest() const
{
    return patternStripBar();
}

int SessionPlayerEditorView::patternDotSize(int innerWidth) const
{
    // Sixteen dots and fifteen gaps fill the width, between the s8 and s16 steps.
    const int gap = px(norma::core::space::s4);
    const int fit = (innerWidth - 15 * gap) / 16;
    return juce::jlimit(px(norma::core::space::s8), px(norma::core::space::s16), fit);
}

int SessionPlayerEditorView::patternStripHeightFor(int width) const
{
    const int inner = width - 2 * px(norma::core::space::s8);
    return 2 * px(norma::core::space::s6) + px(norma::core::font::lineHeight::xs)
           + px(norma::core::space::s4) + patternDotSize(inner);
}

void SessionPlayerEditorView::paintPatternStrip(juce::Graphics& g, juce::Rectangle<int> bounds) const
{
    if (bounds.isEmpty())
        return;

    const auto& t = laf.theme();
    auto inner = bounds.reduced(px(norma::core::space::s8), px(norma::core::space::s6));
    if (inner.isEmpty())
        return;

    auto headerRow = inner.removeFromTop(px(norma::core::font::lineHeight::xs));
    g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
    g.setFont(laf.makeFont(norma::core::text::meta));
    g.drawText("PATTERN", headerRow, juce::Justification::centredLeft, false);

    const int bar = patternStripBar();
    if (bar >= 0) {
        const int barCount = juce::jmax(1, drumPreviewBarCount());
        g.drawText("BAR " + juce::String(bar + 1) + "/" + juce::String(barCount),
                   headerRow, juce::Justification::centredRight, false);
    }

    const auto dots = patternDotsForBar(bar);
    const float dotD = static_cast<float>(patternDotSize(inner.getWidth()));
    const float gap = static_cast<float>(px(norma::core::space::s4));
    const float rowW = 16.0f * dotD + 15.0f * gap;
    const float x0 = static_cast<float>(inner.getX())
                     + juce::jmax(0.0f, (static_cast<float>(inner.getWidth()) - rowW) * 0.5f);
    inner.removeFromTop(px(norma::core::space::s4));
    const float y = static_cast<float>(inner.getY());

    for (int s = 0; s < 16; ++s) {
        const float x = x0 + static_cast<float>(s) * (dotD + gap);
        const auto state = dots[static_cast<std::size_t>(s)];

        if (state == PatternDotState::empty) {
            g.setColour(NormaLookAndFeel::colour(t.line_divider));
            g.fillEllipse(x, y, dotD, dotD);
        } else if (state == PatternDotState::dim) {
            // The same hue as a bright dot at lower opacity: a probable accent, not a second colour.
            g.setColour(NormaLookAndFeel::colour(t.accent_fill).withMultipliedAlpha(0.4f));
            g.fillEllipse(x, y, dotD, dotD);
        } else {
            g.setColour(NormaLookAndFeel::colour(t.accent_fill));
            g.fillEllipse(x, y, dotD, dotD);
        }
    }
}

void SessionPlayerEditorView::applyParams(const juce::var& params)
{
    auto* clip = resolveClip();
    if (!editable || clip == nullptr || !PlayerController::isPlayerRegion(*clip))
        return;

    pendingParams = makeObject();
    if (! pendingPatternsDirty)
        stopTimer();

    juce::String error;
    PlayerController::setParams(*clip, params, &error);
    if (error.isEmpty())
        ++regenerationCount;
    refreshFromClip();

    if (onChanged)
        onChanged();
    if (pad != nullptr)
        pad->repaint();
    if (preview != nullptr)
        preview->repaint();
    repaint();
}

void SessionPlayerEditorView::pushControl(const Control& control, const juce::var& value)
{
    requestParams(makeParams(control.key, value, true));
}

void SessionPlayerEditorView::pushStyle(const juce::String& styleId)
{
    const bool keep = keepSettingsForTest >= 0 ? keepSettingsForTest == 1 : keepSettingsOnStyleChangePref();
    applyParams(makeParams("style", juce::var(styleId), keep));
}

void SessionPlayerEditorView::pushXY(double complexity, double intensity)
{
    auto params = makeParams("complexity", juce::var(complexity), true);
    params.getDynamicObject()->setProperty(juce::Identifier("intensity"), intensity);
    requestParams(params);
}

bool SessionPlayerEditorView::styleUsesPad() const
{
    // UX wave: the XY pad is the synth bass control (Pump and Sequenced, and the 808), as Logic
    // keeps it. Every other style reads better as two plain sliders.
    const juce::StringArray padStyles { "pump", "sequenced", "synth808" };

    if (padStyles.contains(activeStyleId))
        return true;

    return activeStyleId.containsIgnoreCase("808");
}

void SessionPlayerEditorView::pushSliderPair()
{
    if (complexitySlider == nullptr || intensitySlider == nullptr)
        return;

    pushXY(complexitySlider->getValue(), intensitySlider->getValue());
}

void SessionPlayerEditorView::syncPadOrSliders(const juce::var& recipe)
{
    const double complexity = propertyOf(recipe, "complexity").isVoid()
                                  ? 0.5
                                  : static_cast<double>(propertyOf(recipe, "complexity"));
    const double intensity = propertyOf(recipe, "intensity").isVoid()
                                 ? 0.5
                                 : static_cast<double>(propertyOf(recipe, "intensity"));

    padVisible = styleUsesPad();
    slidersVisible = ! padVisible;

    if (pad != nullptr)
        pad->setValues(complexity, intensity);

    if (complexitySlider != nullptr)
        complexitySlider->setValue(juce::jlimit(0.0, 1.0, complexity), juce::dontSendNotification);
    if (intensitySlider != nullptr)
        intensitySlider->setValue(juce::jlimit(0.0, 1.0, intensity), juce::dontSendNotification);
}

void SessionPlayerEditorView::pushSeed()
{
    const auto seed = static_cast<juce::int64>(juce::Random::getSystemRandom().nextInt(0x7ffffffe) + 1);
    applyParams(makeParams("seed", juce::var(seed), true));
}

void SessionPlayerEditorView::showRegenerateMenu()
{
    juce::PopupMenu menu;
    const auto items = regenerateMenuItemsForTest();

    for (int i = 0; i < items.size(); ++i)
        menu.addItem(i + 1, items[i]);

    juce::Component::SafePointer<SessionPlayerEditorView> safeThis(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&regenerateButton),
                       [safeThis](int result) {
                           if (safeThis == nullptr || result <= 0)
                               return;
                           const auto texts = safeThis->regenerateMenuItemsForTest();
                           if (result <= texts.size())
                               safeThis->runRegenerateItemForTest(texts[result - 1]);
                       });
}

void SessionPlayerEditorView::runRegionAction(const std::function<bool(te::MidiClip&, juce::String&)>& action)
{
    auto* clip = resolveClip();
    if (!editable || clip == nullptr || !PlayerController::isPlayerRegion(*clip))
        return;

    // A knob change still waiting in the debounce must not land on top of the action afterwards.
    pendingParams = makeObject();
    if (! pendingPatternsDirty)
        stopTimer();

    juce::String error;
    if (action(*clip, error))
        ++regenerationCount;
    refreshFromClip();

    if (onChanged)
        onChanged();
    if (pad != nullptr)
        pad->repaint();
}

void SessionPlayerEditorView::convertNow()
{
    auto* clip = resolveClip();
    if (!editable || clip == nullptr || !PlayerController::isPlayerRegion(*clip))
        return;

    PlayerController::convertToMidi(*clip);
    editable = false;
    setControlsEnabled(false);
    if (onChanged)
        onChanged();
}

//==============================================================================
// U-02 and U-04: the 150 ms message thread debounce and the Patterns dialog.

void SessionPlayerEditorView::requestParams(const juce::var& params)
{
    if (! editable || params.getDynamicObject() == nullptr)
        return;

    if (pendingParams.getDynamicObject() == nullptr)
        pendingParams = makeObject();

    for (const auto& p : params.getDynamicObject()->getProperties())
        pendingParams.getDynamicObject()->setProperty(p.name, p.value);

    pendingSinceMs = juce::Time::getMillisecondCounterHiRes();
    startTimer(20);
}

void SessionPlayerEditorView::requestPatterns(const juce::var& patterns)
{
    if (! editable || patterns.getDynamicObject() == nullptr)
        return;

    if (pendingPatterns.getDynamicObject() == nullptr)
        pendingPatterns = makeObject();

    for (const auto& p : patterns.getDynamicObject()->getProperties())
        pendingPatterns.getDynamicObject()->setProperty(p.name, p.value);

    pendingPatternsDirty = true;
    pendingSinceMs = juce::Time::getMillisecondCounterHiRes();
    startTimer(20);
}

bool SessionPlayerEditorView::isTrackBankLoading() const
{
    auto* clip = resolveClip();
    if (clip == nullptr)
        return false;

    if (auto* track = clip->getAudioTrack()) {
        for (auto* plugin : track->pluginList) {
            if (auto* starter = dynamic_cast<StarterInstrumentPlugin*>(plugin))
                if (starter->isSfzLoadInProgress())
                    return true;
        }
    }
    return false;
}

void SessionPlayerEditorView::timerCallback()
{
    const bool nowLoading = isTrackBankLoading();
    if (nowLoading != bankLoadingShown) {
        bankLoadingShown = nowLoading;
        repaint();
    }

    const bool pending = pendingPatternsDirty
                         || (pendingParams.getDynamicObject() != nullptr
                             && ! pendingParams.getDynamicObject()->getProperties().isEmpty());
    if (pending) {
        if (juce::Time::getMillisecondCounterHiRes() - pendingSinceMs >= 150.0)
            flushPendingChanges();
        return;
    }

    if (! bankLoadingShown)
        stopTimer();
}

void SessionPlayerEditorView::flushPendingChanges()
{
    if (! bankLoadingShown)
        stopTimer();
    else
        startTimer(120);

    const bool hasPatterns = pendingPatternsDirty;
    auto patterns = pendingPatterns;
    pendingPatterns = makeObject();
    pendingPatternsDirty = false;

    auto params = pendingParams;
    pendingParams = makeObject();

    auto* clip = resolveClip();
    if (! editable || clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return;

    if (hasPatterns) {
        PlayerController::setPattern(*clip, patterns, nullptr);
        ++regenerationCount;
    }

    if (auto* object = params.getDynamicObject(); object != nullptr && ! object->getProperties().isEmpty()) {
        juce::String error;
        const bool beginTx = ! (dragGestureActive && dragTransactionOpened);
        PlayerController::setParams(*clip, params, &error, {}, beginTx);
        if (error.isEmpty()) {
            ++regenerationCount;
            if (dragGestureActive)
                dragTransactionOpened = true;
        }
    }

    refreshFromClip();
    if (onChanged)
        onChanged();
    repaint();
}

void SessionPlayerEditorView::openPatternsPanel(bool open)
{
    patternsOpen = open && editable && playerType == "drummer";

    if (patternsPanel != nullptr) {
        if (patternsOpen) {
            if (auto* clip = resolveClip()) {
                patternsPanel->setPatternsFromRecipe(PlayerController::getRecipe(*clip));
                patternsPanel->applyTheme();
            }
            patternsPanel->setVisible(activeTab == 0);
            patternsPanel->toFront(false);
        } else {
            patternsPanel->setVisible(false);
        }
    }

    repaint();
}

juce::var SessionPlayerEditorView::buildBarPattern(int bar) const
{
    auto object = makeObject();
    auto* clip = resolveClip();

    if (clip == nullptr || playerType != "drummer")
        return object;

    const auto start = clip->edit.tempoSequence.toBeats(clip->getPosition().getStart()).inBeats();
    const auto& signature = clip->edit.tempoSequence.getTimeSigAt(
        te::BeatPosition::fromBeats(juce::jmax(0.0, start)));
    const int numerator = juce::jmax(1, static_cast<int>(signature.numerator.get()));
    const int denominator = juce::jmax(1, static_cast<int>(signature.denominator.get()));
    const double beatsPerBar = static_cast<double>(numerator) * 4.0 / static_cast<double>(denominator);
    const auto map = PlayerController::drumMapFor(*clip);

    std::array<juce::String, 5> strings;
    for (auto& text : strings)
        text = juce::String::repeatedString(".", 16);

    for (auto* note : clip->getSequence().getNotes()) {
        if (note->getNoteNumber() == 4)
            continue;

        const double noteStart = note->getStartBeat().inBeats();
        const int noteBar = static_cast<int>(std::floor(noteStart / beatsPerBar + 1.0e-9));

        if (noteBar != bar)
            continue;

        const double inBar = noteStart - static_cast<double>(bar) * beatsPerBar;
        const int step = juce::jlimit(0, 15, static_cast<int>(std::llround(inBar * 16.0 / beatsPerBar)));
        const int group = patternGroupForRole(map.pieceFor(note->getNoteNumber()));

        if (group >= 0) {
            auto& text = strings[static_cast<std::size_t>(group)];
            text = text.substring(0, step) + "2" + text.substring(step + 1);
        }
    }

    for (std::size_t group = 0; group < kPatternGroupIds.size(); ++group)
        object.getDynamicObject()->setProperty(kPatternGroupIds[group], strings[group]);

    return object;
}

void SessionPlayerEditorView::toggleAudition()
{
    if (auditioning) {
        stopAudition(true);
        return;
    }

    auto* clip = resolveClip();
    if (! editable || clip == nullptr || ! PlayerController::isPlayerRegion(*clip))
        return;

    auto& edit = clip->edit;
    auto& transport = edit.getTransport();
    const auto loop = transport.getLoopRange();

    auditionSavedPlaying = session.isPlaying();
    auditionSavedCycle = session.isCycleEnabled();
    auditionSavedLoopStart = edit.tempoSequence.toBeats(loop.getStart()).inBeats();
    auditionSavedLoopEnd = edit.tempoSequence.toBeats(loop.getEnd()).inBeats();
    auditionSavedPosition = edit.tempoSequence.toBeats(transport.getPosition()).inBeats();

    const double startBeat = edit.tempoSequence.toBeats(clip->getPosition().getStart()).inBeats();
    const double endBeat = edit.tempoSequence.toBeats(clip->getPosition().getEnd()).inBeats();

    session.setCycleRangeBeats(startBeat, endBeat);
    session.setCycleEnabled(true);
    session.setPositionBeats(startBeat);

    if (! session.isPlaying())
        session.togglePlay();

    auditionedEdit = &edit;
    auditioning = true;
    auditionToggle.setButtonText("Stop");
    stylePillButton(auditionToggle, laf, true);
    repaint();
}

void SessionPlayerEditorView::stopAudition(bool restore)
{
    if (! auditioning)
        return;

    const bool sameEdit = (auditionedEdit == &session.getEdit());
    auditionedEdit = nullptr;
    auditioning = false;
    auditionToggle.setButtonText("Play");
    stylePillButton(auditionToggle, laf, false);

    if (! restore || ! sameEdit)
        return;

    if (! auditionSavedPlaying && session.isPlaying())
        session.stop(false);

    session.setCycleEnabled(auditionSavedCycle);
    session.setCycleRangeBeats(auditionSavedLoopStart, auditionSavedLoopEnd);
    session.setPositionBeats(auditionSavedPosition);

    if (auditionSavedPlaying && ! session.isPlaying())
        session.togglePlay();

    repaint();
}

int SessionPlayerEditorView::activeTakeSeed() const
{
    auto* clip = resolveClip();
    if (clip == nullptr)
        return -1;

    return static_cast<int>(propertyOf(PlayerController::getRecipe(*clip), "seed").toString().getIntValue());
}

void SessionPlayerEditorView::syncTakeStrip(const juce::var& recipe)
{
    const auto seeds = seedListOf(recipe, "takeSeeds");
    const auto pins = seedListOf(recipe, "takePins");
    const int active = static_cast<int>(propertyOf(recipe, "seed").toString().getIntValue());

    for (std::size_t i = 0; i < takeSeedButtons.size(); ++i) {
        auto& button = *takeSeedButtons[i];

        if (i >= seeds.size()) {
            button.setComponentID(juce::String());
            button.setVisible(false);
            continue;
        }

        const int seed = seeds[i];
        const bool pinned = std::find(pins.begin(), pins.end(), seed) != pins.end();
        const auto text = juce::String(seed);
        const auto tail = text.length() > 4 ? text.substring(text.length() - 4) : text;

        button.setComponentID("takeSeed_" + text);
        button.setButtonText(tail + (pinned ? "*" : ""));
        stylePillButton(button, laf, seed == active);
        button.setVisible(activeTab == 0);
    }
}

void SessionPlayerEditorView::layoutTakeStrip(juce::Rectangle<int> row)
{
    const int gap = px(norma::core::space::s4);

    // Take A/B and Pin now sit on the Details tab; New Take, New Fill and New Seed are reached
    // through the Regenerate menu and keep zero-size bounds for their component-id tests.

    int visible = 0;
    for (const auto& button : takeSeedButtons)
        if (button->isVisible())
            ++visible;

    if (visible <= 0)
        return;

    const int width = std::max(1, (row.getWidth() - gap * (visible - 1)) / visible);

    for (auto& button : takeSeedButtons) {
        if (! button->isVisible())
            continue;
        button->setBounds(row.removeFromLeft(width));
        row.removeFromLeft(gap);
    }
}

void SessionPlayerEditorView::setControlsEnabled(bool enabled)
{
    if (! enabled && patternsOpen)
        openPatternsPanel(false);
    facetFilterBox.setEnabled(enabled);
    styleBox.setEnabled(enabled);
    presetBox.setEnabled(enabled);
    topFollowBox.setEnabled(enabled);
    if (pad != nullptr)
        pad->setEnabled(enabled);
    if (complexitySlider != nullptr)
        complexitySlider->setEnabled(enabled);
    if (intensitySlider != nullptr)
        intensitySlider->setEnabled(enabled);
    if (galaxyView != nullptr)
        galaxyView->setEnabled(enabled);
    galaxyToggle.setEnabled(enabled);
    drummerBox.setEnabled(enabled);
    newSeed.setEnabled(enabled);
    regenerateButton.setEnabled(enabled);
    convert.setEnabled(enabled);
    auditionToggle.setEnabled(enabled && resolveClip() != nullptr);
    for (auto* button : { &takeA, &takeB, &newTakeButton, &takePinButton, &newFillButton })
        button->setEnabled(enabled);
    for (auto& button : takeSeedButtons)
        button->setEnabled(enabled);
    for (auto& control : controls) {
        if (control->slider != nullptr) control->slider->setEnabled(enabled);
        if (control->toggle != nullptr) control->toggle->setEnabled(enabled);
        if (control->combo != nullptr) control->combo->setEnabled(enabled);
    }
    for (auto& b : kitPadButtons) b.setEnabled(enabled);
    for (auto& b : feelTimeButtons) b.setEnabled(enabled);
    for (auto& b : bassStringButtons) b.setEnabled(enabled);
    mainToggleA.setEnabled(enabled);
    mainToggleB.setEnabled(enabled);
    keysVoicingBox.setEnabled(enabled);
    patternsButton.setEnabled(enabled && playerType == "drummer");
    editChordsBtn.setEnabled(enabled && onEditChords != nullptr && playerType != "drummer");
    for (auto& k : mainKnobs)
        if (k.knob != nullptr)
            k.knob->setEnabled(enabled);
}

void SessionPlayerEditorView::setActiveTab(int tabIndex)
{
    activeTab = (tabIndex == 1) ? 1 : 0;
    if (activeTab != 0)
        patternsOpen = false;
    for (std::size_t i = 0; i < tabButtons.size(); ++i)
        stylePillButton(tabButtons[i], laf, static_cast<int>(i) == activeTab);
    updateComponentVisibility();
    resized();
    repaint();
}

void SessionPlayerEditorView::setViewTabForTest(int tabIndex)
{
    setActiveTab(tabIndex);
}

void SessionPlayerEditorView::rebuildStyleBoxItems(const juce::String& genreFilter)
{
    updatingTopControls = true;
    styleBox.clear(juce::dontSendNotification);
    lastStyleGenreFilter = genreFilter;

    const bool all = genreFilter.isEmpty() || genreFilter == "All Genres";
    const bool onlyBuiltin = genreFilter == "Built-in";
    const bool onlyOddMeter = genreFilter == "Odd Meter";

    std::map<juce::String, juce::PopupMenu> byGenre;
    for (int i = 0; i < static_cast<int>(styles.size()); ++i) {
        const auto& s = styles[static_cast<std::size_t>(i)];
        if (s.isBuiltin) {
            if (all || onlyBuiltin)
                styleBox.addItem(s.name, i + 1);
            continue;
        }
        if (onlyBuiltin)
            continue;
        if (onlyOddMeter) {
            const bool odd = s.meter.endsWith("/8") && (s.meter.startsWith("5/") || s.meter.startsWith("7/")
                                                        || s.meter.startsWith("9/") || s.meter.startsWith("11/")
                                                        || s.meter.startsWith("13/"));
            if (! odd)
                continue;
        } else if (! all && ! s.genre.equalsIgnoreCase(genreFilter)) {
            continue;
        }

        // K3a: the played phrases sit under their own heading, before the Exempla sketches.
        if (s.isPlayed) {
            byGenre["Played"].addItem(i + 1, s.name);
            continue;
        }

        const auto gKey = s.genre.isNotEmpty() ? s.genre : juce::String("Exempla");
        const auto itemLabel = (all || onlyOddMeter) ? s.id.fromLastOccurrenceOf("/", false, false) : s.name;
        if (all || onlyOddMeter)
            byGenre[gKey].addItem(i + 1, itemLabel);
        else
            styleBox.addItem(itemLabel, i + 1);
    }

    // K1: played phrases first, then the sketch library.
    if (const auto played = byGenre.find("Played"); played != byGenre.end() && played->second.getNumItems() > 0) {
        styleBox.addSeparator();
        styleBox.addSectionHeading("Played");
        if (auto* rootMenu = styleBox.getRootMenu())
            rootMenu->addSubMenu("Played (" + juce::String(played->second.getNumItems()) + ")", played->second);
        byGenre.erase(played);
    }

    if (! byGenre.empty()) {
        styleBox.addSeparator();
        styleBox.addSectionHeading("Exempla Library");
        if (auto* rootMenu = styleBox.getRootMenu()) {
            for (const auto& [gName, subMenu] : byGenre)
                if (subMenu.getNumItems() > 0)
                    rootMenu->addSubMenu(gName + " (" + juce::String(subMenu.getNumItems()) + ")", subMenu);
        }
    }

    // K1: the Keep Settings choice sits where styles are chosen, as in Logic's library. Its
    // item has no ID, so picking it runs the action and leaves the selected style alone.
    if (auto* rootMenu = styleBox.getRootMenu()) {
        rootMenu->addSeparator();
        juce::Component::SafePointer<SessionPlayerEditorView> safe(this);
        rootMenu->addItem(juce::PopupMenu::Item("Keep Settings when Changing Style")
                              .setTicked(keepSettingsOnStyleChangePref())
                              .setAction([safe] {
                                  setKeepSettingsOnStyleChangePref(! keepSettingsOnStyleChangePref());
                                  if (safe != nullptr)
                                      safe->rebuildStyleBoxItems(safe->lastStyleGenreFilter);
                              }));

        // W5b: the chord source actions apply to a pitched player; Reset Style Defaults to any player.
        const auto* clip = resolveClip();
        const bool pitched = editable && clip != nullptr && PlayerController::isPlayerRegion(*clip)
                             && playerType != "drummer" && playerType != "percussion";
        const bool ignoring = pitched
                              && static_cast<bool>(propertyOf(PlayerController::getRecipe(*clip), "ignoreTrackChords"));

        rootMenu->addItem(juce::PopupMenu::Item("Copy to Chord Track")
                              .setEnabled(pitched)
                              .setAction([safe] {
                                  if (safe != nullptr)
                                      safe->runRegionAction([](te::MidiClip& region, juce::String& error) {
                                          return PlayerController::copyChordsToChordTrack(region, &error);
                                      });
                              }));
        rootMenu->addItem(juce::PopupMenu::Item("Ignore Track Chords")
                              .setEnabled(pitched)
                              .setTicked(ignoring)
                              .setAction([safe, ignoring] {
                                  if (safe == nullptr)
                                      return;
                                  safe->runRegionAction([ignoring](te::MidiClip& region, juce::String& error) {
                                      return PlayerController::setParams(region,
                                                                         makeParams("ignoreTrackChords", juce::var(! ignoring), false),
                                                                         &error, "Ignore Track Chords");
                                  });
                                  safe->rebuildStyleBoxItems(safe->lastStyleGenreFilter);
                              }));
        rootMenu->addItem(juce::PopupMenu::Item("Reset Style Defaults")
                              .setEnabled(editable && clip != nullptr)
                              .setAction([safe] {
                                  if (safe != nullptr)
                                      safe->runRegionAction([](te::MidiClip& region, juce::String& error) {
                                          return PlayerController::resetStyleDefaults(region, &error);
                                      });
                              }));
    }

    int selIdx = -1;
    for (int i = 0; i < static_cast<int>(styles.size()); ++i)
        if (styles[static_cast<std::size_t>(i)].id == activeStyleId)
            selIdx = i;
    if (selIdx >= 0)
        styleBox.setSelectedId(selIdx + 1, juce::dontSendNotification);
    updatingTopControls = false;
}

void SessionPlayerEditorView::toggleStyleGalaxy(bool open)
{
    galaxyOpen = open;
    stylePillButton(galaxyToggle, laf, galaxyOpen);
    updateComponentVisibility();
    resized();
    repaint();
}

void SessionPlayerEditorView::updateComponentVisibility()
{
    const bool isMain = (activeTab == 0);
    const bool isDetails = (activeTab == 1);

    if (pad != nullptr)
        pad->setVisible(isMain && ! galaxyOpen && padVisible);
    const bool showSliders = isMain && ! galaxyOpen && slidersVisible;
    if (complexitySlider != nullptr) complexitySlider->setVisible(showSliders);
    if (intensitySlider != nullptr) intensitySlider->setVisible(showSliders);
    complexityLabel.setVisible(showSliders);
    intensityLabel.setVisible(showSliders);
    complexityValueLabel.setVisible(showSliders);
    intensityValueLabel.setVisible(showSliders);
    if (galaxyView != nullptr)
        galaxyView->setVisible(isMain && galaxyOpen);
    facetFilterBox.setVisible(isMain && galaxyOpen);
    if (preview != nullptr)
        preview->setVisible(false);
    galaxyToggle.setVisible(isDetails);
    regenerateButton.setVisible(isMain);
    newSeed.setVisible(false);
    newTakeButton.setVisible(false);
    newFillButton.setVisible(false);
    patternsButton.setVisible(isMain && playerType == "drummer");
    drummerLabel.setVisible(isMain && playerType == "drummer");
    drummerBox.setVisible(isMain && playerType == "drummer");
    description.setVisible(false);
    hint.setVisible(false);

    for (auto& b : kitPadButtons) b.setVisible(isMain && playerType == "drummer");
    for (auto& b : feelTimeButtons) b.setVisible(isMain && playerType == "drummer");
    for (auto& b : bassStringButtons) b.setVisible(isMain && playerType == "bass");
    mainToggleA.setVisible(isMain && playerType != "drummer");
    mainToggleB.setVisible(isMain && playerType != "drummer");
    keysVoicingBox.setVisible(isMain && playerType == "keys");
    editChordsBtn.setVisible(isMain && playerType != "drummer" && playerType != "percussion");
    extractChordsBtn.setVisible(isMain && playerType != "drummer" && playerType != "percussion");
    auditionToggle.setVisible(isMain);
    whyLabel.setVisible(isMain);
    followStatusLabel.setVisible(isMain);

    for (auto* button : { &takeA, &takeB, &takePinButton })
        button->setVisible(isDetails);
    for (auto& button : takeSeedButtons)
        button->setVisible(isMain && button->getComponentID().isNotEmpty());

    for (auto& k : mainKnobs) {
        k.titleLabel.setVisible(isMain && k.knob != nullptr);
        k.valueLabel.setVisible(isMain && k.knob != nullptr);
        if (k.knob != nullptr)
            k.knob->setVisible(isMain);
    }

    for (auto& control : controls) {
        control->nameLabel.setVisible(isDetails && control->hasNameLabel());
        control->valueLabel.setVisible(isDetails && control->hasValueLabel());
        if (control->slider != nullptr) control->slider->setVisible(isDetails);
        if (control->toggle != nullptr) control->toggle->setVisible(isDetails);
        if (control->combo != nullptr) control->combo->setVisible(isDetails);
    }

    if (patternsPanel != nullptr) {
        const bool show = patternsOpen && isMain && playerType == "drummer";
        patternsPanel->setVisible(show);
        if (show)
            patternsPanel->toFront(false);
    }
}

void SessionPlayerEditorView::refreshFromClip()
{
    auto* clip = resolveClip();
    editable = clip != nullptr && PlayerController::isPlayerRegion(*clip);
    setControlsEnabled(editable);

    if (!editable || clip == nullptr || !PlayerController::isPlayerRegion(*clip)) {
        stopAudition(true);
        for (auto& button : takeSeedButtons) {
            button->setComponentID(juce::String());
            button->setVisible(false);
        }
        titleFullText = playerDisplayName + " (region missing)";
        whyFullText = {};
        followStatusFullText = "Not following";
        updateTitleText();
        updateWhyText();
        updateFollowStatus();
        repaint();
        return;
    }

    updatingTopControls = true;
    const auto recipe = PlayerController::getRecipe(*clip);
    // UX: "Drummer: Drummer" said the player twice and truncated early; a region named after
    // its player shows only its name.
    titleFullText = clip->getName().startsWithIgnoreCase(playerDisplayName)
                        ? clip->getName()
                        : playerDisplayName + ": " + clip->getName();
    updateTitleText();
    const auto inspected = PlayerController::inspect(*clip);
    whyFullText = propertyOf(PlayerController::explain(*clip, inspected), "text").toString();
    updateWhyText();

    if (! dragGestureActive) {
        followStatusFullText = "Not following";
        if (const auto follow = PlayerController::resolvedFollowTrack(*clip); follow.isValid()) {
            juce::String name = follow.toString();
            if (auto* track = te::findTrackForID(clip->edit, follow))
                name = track->getName();

            const double strength = static_cast<double>(propertyOf(recipe, "followStrength"));
            const auto role = propertyOf(inspected, "followRole").toString();

            // K1: plain words. Say what is followed and how firmly, not a match percentage.
            const bool drummer = playerType == "drummer";
            juce::String what = "its rhythm";
            if (role == "bass line")          what = drummer ? "kick follows its bass line" : "its bass line";
            else if (role == "chord changes") what = drummer ? "kick marks its chord changes" : "its chord changes";
            else if (role == "melody")        what = drummer ? "kick marks its phrase starts" : "its phrase starts";
            else if (role == "drum part")     what = drummer ? "kick and snare lean on its drums" : "its kick and snare";
            else if (role == "audio hits")    what = "its audio hits";
            else if (role == "nothing")       what = "no notes under this region yet";
            followStatusFullText = "Following " + name + ": " + what + ", lock "
                                   + juce::String(juce::roundToInt(strength * 100.0)) + "%";
        }
        updateFollowStatus();
    }

    const auto styleId = propertyOf(recipe, "style").toString();
    int styleIndex = -1;
    for (int i = 0; i < static_cast<int>(styles.size()); ++i)
        if (styles[static_cast<size_t>(i)].id == styleId) {
            styleIndex = i;
            break;
        }
    if (styleIndex < 0) {
        if (const auto exemplaInst = ExemplaLibrary::instrumentForPlayerType(playerType); exemplaInst.isNotEmpty()) {
            if (const auto* card = ExemplaLibrary::shared().findStyle(exemplaInst, styleId)) {
                for (int i = 0; i < static_cast<int>(styles.size()); ++i)
                    if (styles[static_cast<size_t>(i)].id.equalsIgnoreCase(card->id)) {
                        styleIndex = i;
                        break;
                    }
            }
        }
    }
    styleBox.setSelectedId(styleIndex >= 0 ? styleIndex + 1 : 0, juce::dontSendNotification);
    activeStyleId = styleIndex >= 0 ? styles[static_cast<std::size_t>(styleIndex)].id : styleId;
    if (galaxyView != nullptr)
        galaxyView->setSelectedStyleId(activeStyleId);

    const auto presetId = propertyOf(recipe, "presetId").toString();
    int pIdx = -1;
    for (int i = 0; i < static_cast<int>(presets.size()); ++i)
        if (presets[static_cast<std::size_t>(i)].id == presetId) {
            pIdx = i;
            break;
        }
    presetBox.setSelectedId(pIdx >= 0 ? pIdx + 1 : 0, juce::dontSendNotification);

    rebuildTopFollowItems(propertyOf(recipe, "followTrackId"));

    if (playerType == "drummer") {
        const int persona = static_cast<int>(propertyOf(recipe, "drummer"));
        int chosen = 1;
        for (int i = 0; i < static_cast<int>(drummerValues.size()); ++i)
            if (drummerValues[static_cast<size_t>(i)] == persona) {
                chosen = i + 1;
                break;
            }
        drummerBox.setSelectedId(chosen, juce::dontSendNotification);
    }

    const double complexity = static_cast<double>(propertyOf(recipe, "complexity"));
    const double intensity = static_cast<double>(propertyOf(recipe, "intensity"));
    if (pad != nullptr)
        pad->setValues(complexity, intensity);

    const bool wasPad = padVisible;
    syncPadOrSliders(recipe);
    // A style change moved the pair between the pad and the sliders: lay out again. Not while the
    // constructor runs (it calls this before the galaxy and preview exist, and lays out at its end).
    if (wasPad != padVisible && galaxyView != nullptr && preview != nullptr) {
        updateComponentVisibility();
        resized();
    }

    for (auto& control : controls) {
        const auto value = propertyOf(recipe, control->key);
        if (control->key == "followTrackId") {
            rebuildFollowItems(*control, value);
            continue;
        }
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
                selectChoice(*control, value);
                break;
        }
    }

    syncMainControls(recipe);
    syncTakeStrip(recipe);
    layoutTakeStrip(takeStripBounds);

    if (patternsPanel != nullptr && patternsPanel->isVisible())
        patternsPanel->setPatternsFromRecipe(recipe);

    // Chord progression strip summary for Bass and Keys
    if (playerType != "drummer") {
        const auto context = PlayerController::contextFor(*clip);
        juce::StringArray symbols;
        for (const auto& c : context.chords)
            if (c.symbol.isNotEmpty() && symbols.size() < 8)
                symbols.add(c.symbol);
        currentChordSummary = symbols.isEmpty() ? "Chords: C (Global)" : ("Chords: " + symbols.joinIntoString("  |  "));
    }

    {
        auto& currentEdit = session.getEdit();
        bool hasMelodicSource = false;
        for (auto* t : te::getAudioTracks(currentEdit)) {
            if (t == nullptr)
                continue;
            for (auto* c : t->getClips()) {
                if (auto* mc = dynamic_cast<te::MidiClip*>(c)) {
                    if (!mc->isMuted() && !PlayerController::isDrummerRegion(*mc)
                        && mc->getMidiChannel().getChannelNumber() != 10
                        && mc->getSequence().getNumNotes() > 0) {
                        hasMelodicSource = true;
                        break;
                    }
                }
            }
            if (hasMelodicSource)
                break;
        }
        extractChordsBtn.setEnabled(editable && hasMelodicSource);
    }

    updatingTopControls = false;
    bankLoadingShown = isTrackBankLoading();
    if (bankLoadingShown && ! isTimerRunning())
        startTimer(120);
    repaint();
}

void SessionPlayerEditorView::syncMainControls(const juce::var& recipe)
{
    for (auto& slot : mainKnobs) {
        if (slot.knob == nullptr)
            continue;
        const auto val = propertyOf(recipe, slot.key);
        if (!val.isVoid()) {
            const double num = static_cast<double>(val);
            if (!slot.knob->isMouseButtonDown())
                slot.knob->setValue(num, juce::dontSendNotification);
            if (slot.key == "rightVoices")
                slot.valueLabel.setText(num < 0.5 ? juce::String("Auto")
                                                  : juce::String(juce::roundToInt(num)),
                                        juce::dontSendNotification);
            else if (slot.key == "gate")
                slot.valueLabel.setText(juce::String(num, 2), juce::dontSendNotification);
            else if (slot.isInteger)
                slot.valueLabel.setText(juce::String(juce::roundToInt(num)), juce::dontSendNotification);
            else if (slot.key == "feel")
                slot.valueLabel.setText(feelText(num), juce::dontSendNotification);
            else if (slot.isSigned)
                slot.valueLabel.setText((num > 0.005 ? "+" : "") + juce::String(juce::roundToInt(num * 100.0)) + "%", juce::dontSendNotification);
            else
                slot.valueLabel.setText(juce::String(juce::roundToInt(num * 100.0)) + "%", juce::dontSendNotification);
        }
    }

    if (playerType == "drummer") {
        const auto pm = propertyOf(recipe, "pieceMask");
        currentPieceMask = pm.isVoid() ? 0xffffffffu : static_cast<juce::uint32>(static_cast<juce::int64>(pm));
        for (std::size_t i = 0; i < kitPadButtons.size(); ++i)
            stylePillButton(kitPadButtons[i], laf, (currentPieceMask & kKitPads[i].mask) != 0u);

        const bool half = static_cast<bool>(propertyOf(recipe, "halfTime"));
        const bool dbl = static_cast<bool>(propertyOf(recipe, "doubleTime"));
        // A2-06 (R20 DR11): with tempoMode auto the middle button says what auto chose, and
        // the highlight follows the mode the engine will actually play.
        juce::String mode = "normal";
        double bpm = 120.0;

        if (auto* clip = resolveClip()) {
            const double startBeat = clip->edit.tempoSequence.toBeats(clip->getPosition().getStart()).inBeats();
            bpm = clip->edit.tempoSequence.getTempoAt(te::BeatPosition::fromBeats(juce::jmax(0.0, startBeat)))
                      .getBpm();
        }

        mode = PlayerController::resolvedTempoMode(recipe, propertyOf(recipe, "style").toString(), bpm, half, dbl);
        feelTimeButtons[1].setButtonText(PlayerController::tempoModeLabel(recipe, propertyOf(recipe, "style").toString(),
                                                                          bpm, half, dbl));
        stylePillButton(feelTimeButtons[0], laf, mode == "half");
        stylePillButton(feelTimeButtons[1], laf, mode == "normal");
        stylePillButton(feelTimeButtons[2], laf, mode == "double");
    } else if (playerType == "bass") {
        currentBassLo = static_cast<int>(propertyOf(recipe, "lowestNote"));
        currentBassHi = static_cast<int>(propertyOf(recipe, "highestNote"));
        stylePillButton(bassStringButtons[0], laf, currentBassLo >= 28);
        stylePillButton(bassStringButtons[1], laf, currentBassLo <= 25);

        const bool slidesOn = static_cast<double>(propertyOf(recipe, "slides")) > 0.05;
        const bool folChords = static_cast<bool>(propertyOf(recipe, "followChords"));
        stylePillButton(mainToggleA, laf, slidesOn);
        stylePillButton(mainToggleB, laf, folChords);
    } else if (playerType == "synth") {
        const bool folChords = static_cast<bool>(propertyOf(recipe, "followChords"));
        const bool legatoOn = static_cast<bool>(propertyOf(recipe, "legato"));
        stylePillButton(mainToggleA, laf, folChords);
        stylePillButton(mainToggleB, laf, legatoOn);
    } else if (playerType == "percussion") {
        stylePillButton(mainToggleA, laf, static_cast<bool>(propertyOf(recipe, "duckDrums")));
        stylePillButton(mainToggleB, laf, static_cast<bool>(propertyOf(recipe, "usul")));
    } else if (playerType == "guitar") {
        stylePillButton(mainToggleA, laf, static_cast<bool>(propertyOf(recipe, "followChords")));
        stylePillButton(mainToggleB, laf, static_cast<double>(propertyOf(recipe, "palmMute")) >= 0.5);
    } else if (playerType == "strings") {
        stylePillButton(mainToggleA, laf, static_cast<bool>(propertyOf(recipe, "followChords")));
        stylePillButton(mainToggleB, laf, static_cast<double>(propertyOf(recipe, "pizzicato")) >= 0.5);
    } else if (playerType == "horns") {
        stylePillButton(mainToggleA, laf, static_cast<bool>(propertyOf(recipe, "drop2")));
        stylePillButton(mainToggleB, laf, static_cast<bool>(propertyOf(recipe, "brassFalls")));
    } else {
        currentLeftPos = static_cast<int>(propertyOf(recipe, "leftPosition"));
        currentRightPos = static_cast<int>(propertyOf(recipe, "rightPosition"));
        static constexpr const char* kIds[7] { "auto", "root", "rootOctave", "rootFifth", "shell", "steady8ths", "off" };
        const auto lv = propertyOf(recipe, "leftVoicing").toString();
        int lvIdx = 0;
        for (int i = 0; i < 7; ++i)
            if (lv == kIds[i]) { lvIdx = i; break; }
        keysVoicingBox.setSelectedId(lvIdx + 1, juce::dontSendNotification);

        const bool folChords = static_cast<bool>(propertyOf(recipe, "followChords"));
        const int pedal = static_cast<int>(propertyOf(recipe, "sustainPedal"));
        stylePillButton(mainToggleA, laf, folChords);
        stylePillButton(mainToggleB, laf, pedal != 0);
    }
}

void SessionPlayerEditorView::applyThemeColours()
{
    const auto& t = laf.theme();

    title.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_primary));
    whyLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
    followStatusLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_tertiary));
    styleLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
    presetLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
    topFollowLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
    drummerLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));

    for (auto* box : { &facetFilterBox, &styleBox, &presetBox, &topFollowBox, &drummerBox, &keysVoicingBox }) {
        box->setColour(juce::ComboBox::textColourId, NormaLookAndFeel::colour(t.text_primary));
        box->setColour(juce::ComboBox::backgroundColourId, NormaLookAndFeel::colour(t.surface_raised));
        box->setColour(juce::ComboBox::outlineColourId, NormaLookAndFeel::colour(t.line_edge));
    }

    stylePillButton(galaxyToggle, laf, galaxyOpen);

    for (auto* label : { &complexityLabel, &intensityLabel })
        label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
    for (auto* label : { &complexityValueLabel, &intensityValueLabel })
        label->setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_primary));
    for (auto* slider : { complexitySlider.get(), intensitySlider.get() }) {
        if (slider == nullptr)
            continue;
        slider->setColour(juce::Slider::trackColourId, NormaLookAndFeel::colour(t.accent_fill));
        slider->setColour(juce::Slider::backgroundColourId, NormaLookAndFeel::colour(t.surface_sunken));
        slider->setColour(juce::Slider::thumbColourId, NormaLookAndFeel::colour(t.solid_fill));
    }

    for (auto* btn : { &newSeed, &regenerateButton, &convert, &editChordsBtn, &patternsButton,
                       &takeA, &takeB, &newTakeButton, &takePinButton, &newFillButton }) {
        btn->setColour(juce::TextButton::buttonColourId, NormaLookAndFeel::colour(t.surface_raised));
        btn->setColour(juce::TextButton::textColourOffId, NormaLookAndFeel::colour(t.text_primary));
    }

    for (auto& button : takeSeedButtons)
        stylePillButton(*button, laf, false);

    stylePillButton(auditionToggle, laf, auditioning);

    if (patternsPanel != nullptr)
        patternsPanel->applyTheme();

    for (std::size_t i = 0; i < tabButtons.size(); ++i)
        stylePillButton(tabButtons[i], laf, static_cast<int>(i) == activeTab);

    for (auto& k : mainKnobs) {
        k.titleLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
        k.valueLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_primary));
        if (k.knob != nullptr) {
            k.knob->setColour(juce::Slider::rotarySliderFillColourId, NormaLookAndFeel::colour(t.accent_fill));
            k.knob->setColour(juce::Slider::rotarySliderOutlineColourId, NormaLookAndFeel::colour(t.surface_sunken));
            k.knob->setColour(juce::Slider::thumbColourId, NormaLookAndFeel::colour(t.accent_text));
        }
    }

    for (auto& control : controls) {
        control->nameLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_secondary));
        control->valueLabel.setColour(juce::Label::textColourId, NormaLookAndFeel::colour(t.text_primary));
        if (control->slider != nullptr) {
            control->slider->setColour(juce::Slider::trackColourId, NormaLookAndFeel::colour(t.accent_fill));
            control->slider->setColour(juce::Slider::backgroundColourId, NormaLookAndFeel::colour(t.surface_sunken));
        }
        if (control->toggle != nullptr)
            control->toggle->setColour(juce::ToggleButton::textColourId, NormaLookAndFeel::colour(t.text_primary));
        if (control->combo != nullptr) {
            control->combo->setColour(juce::ComboBox::textColourId, NormaLookAndFeel::colour(t.text_primary));
            control->combo->setColour(juce::ComboBox::backgroundColourId, NormaLookAndFeel::colour(t.surface_raised));
            control->combo->setColour(juce::ComboBox::outlineColourId, NormaLookAndFeel::colour(t.line_edge));
        }
    }

    refreshFromClip();
}

void SessionPlayerEditorView::lookAndFeelChanged()
{
    applyThemeColours();
    repaint();
}

void SessionPlayerEditorView::mouseDown(const juce::MouseEvent& event)
{
    if (activeTab != 0 || !editable || playerType != "keys" || !keysVisualBounds.contains(event.getPosition()))
        return;

    // Interactive 2-Hand Keyboard Visualizer: clicking left half shifts Left Hand position (36..54);
    // clicking right half shifts Right Hand voicing center (55..76).
    const float frac = static_cast<float>(event.x - keysVisualBounds.getX())
                       / static_cast<float>(std::max(1, keysVisualBounds.getWidth()));
    const int midi = std::clamp(36 + juce::roundToInt(frac * 48.0f), 36, 76);
    if (midi < 55)
        applyParams(makeParams("leftPosition", juce::var(std::clamp(midi, 36, 54)), true));
    else
        applyParams(makeParams("rightPosition", juce::var(std::clamp(midi, 55, 76)), true));
}

void SessionPlayerEditorView::mouseWheelMove(const juce::MouseEvent& event,
                                             const juce::MouseWheelDetails& wheel)
{
    // A-09: the groove preview scrolls one bar per wheel step, so every bar is reachable
    // without widening the panel. U-07: the bass and keys voicing pane scrolls the same way.
    const bool overGroove = playerType == "drummer" && drumStepsBounds.contains(event.getPosition());
    const bool overVoicing = playerType != "drummer" && keysVisualBounds.contains(event.getPosition());

    if (overGroove || overVoicing) {
        const int delta = wheel.deltaY > 0.0f ? -1 : (wheel.deltaY < 0.0f ? 1 : 0);

        if (delta != 0 && scrollDrumPreviewByBar(delta))
            return;
    }

    juce::Component::mouseWheelMove(event, wheel);
}

void SessionPlayerEditorView::paint(juce::Graphics& g)
{
    const auto& t = laf.theme();
    const auto& d = laf.daw();
    g.fillAll(NormaLookAndFeel::colour(t.surface_base));

    g.setColour(NormaLookAndFeel::colour(t.line_divider));
    if (!headerBounds.isEmpty())
        g.fillRect(headerBounds.getX(), headerBounds.getBottom() + 2,
                   headerBounds.getWidth(), px(norma::core::border::width));

    if (activeTab != 0) {
        g.setFont(laf.makeFont(norma::core::text::meta));
        for (const auto& [name, bounds] : detailsSectionBounds) {
            g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
            g.drawText(name.toUpperCase(), bounds, juce::Justification::centredLeft, false);
            g.setColour(NormaLookAndFeel::colour(t.line_divider));
            g.fillRect(bounds.getX(), bounds.getBottom() - px(norma::core::border::width),
                       bounds.getWidth(), px(norma::core::border::width));
        }
        return;
    }

    auto paintSunken = [&](juce::Rectangle<int> b) {
        if (b.isEmpty())
            return;
        const auto rf = b.toFloat();
        g.setColour(NormaLookAndFeel::colour(t.surface_sunken));
        g.fillRoundedRectangle(rf, norma::core::radius::sm);
        g.setColour(NormaLookAndFeel::colour(t.line_edge));
        g.drawRoundedRectangle(rf.reduced(norma::core::border::width * 0.5f),
                               norma::core::radius::sm, norma::core::border::width);
    };

    // UX wave: under the Complexity and Intensity sliders, the pattern strip of one bar. A drummer's
    // strip stands in the groove preview's place below instead.
    if (playerType != "drummer" && slidersVisible && activeTab == 0 && ! galaxyOpen
        && ! patternStripBounds.isEmpty()) {
        paintSunken(patternStripBounds);
        paintPatternStrip(g, patternStripBounds);
    }

    if (playerType == "drummer" && !drumStepsBounds.isEmpty()) {
        paintSunken(drumStepsBounds);

        // UX wave: the read-only groove preview is replaced by the pattern strip, which shows
        // kick and snare as 16 dots. The kit pads above it stay.
        paintPatternStrip(g, drumStepsBounds);
    } else if (playerType != "drummer" && !keysVisualBounds.isEmpty()) {
        paintSunken(keysVisualBounds);

        auto* clip = resolveClip();
        const auto steps = clip != nullptr ? buildVoicingPreview(*clip)
                                           : std::vector<VoicingPreviewStep>();
        auto pane = keysVisualBounds.reduced(px(norma::core::space::s8), px(norma::core::space::s4));
        auto header = pane.removeFromTop(px(norma::core::font::lineHeight::xs));
        const int barCount = drumPreviewBarCount();
        drumPreviewFirstBar = std::clamp(drumPreviewFirstBar, 0, std::max(0, barCount - 1));
        const int firstStep = drumPreviewFirstBar * 16;
        const int lastStep = firstStep + 32;

        juce::String previewTitle = playerType == "bass" ? "Bass Voicing"
                                  : playerType == "synth" ? "Synth Pattern"
                                  : playerType == "guitar" ? "Guitar Voicing"
                                  : playerType == "strings" ? "SATB Strings"
                                  : playerType == "horns" ? "Horns Section"
                                  : playerType == "percussion" ? "Percussion Pattern"
                                  : "Two Hand Voicing";
        if (! steps.empty())
            previewTitle += "  " + steps.front().chordSymbol;
        if (barCount > 1)
            previewTitle += "  BAR " + juce::String(drumPreviewFirstBar + 1) + "/" + juce::String(barCount);

        g.setColour(NormaLookAndFeel::colour(t.text_tertiary));
        g.setFont(laf.makeFont(norma::core::text::meta));
        g.drawText(previewTitle, header, juce::Justification::centredLeft, false);

        int lowest = playerType == "bass" ? currentBassLo : 36;
        int highest = playerType == "bass" ? currentBassHi : 84;
        if (! steps.empty()) {
            for (const auto& step : steps) {
                lowest = juce::jmin(lowest, step.pitches.front());
                highest = juce::jmax(highest, step.topPitch);
            }
        }
        const float span = static_cast<float>(std::max(1, highest - lowest + 1));
        const float stepW = static_cast<float>(pane.getWidth()) / 32.0f;
        const int split = (currentLeftPos + currentRightPos) / 2;

        for (int step = 0; step < 32; ++step) {
            if ((step % 4) == 0) {
                g.setColour(NormaLookAndFeel::colour(t.line_divider));
                const float x = static_cast<float>(pane.getX()) + static_cast<float>(step) * stepW;
                g.fillRect(x, static_cast<float>(pane.getY()), norma::core::border::width,
                           static_cast<float>(pane.getHeight()));
            }
        }

        for (const auto& step : steps) {
            if (step.step < firstStep || step.step >= lastStep)
                continue;

            const float x = static_cast<float>(pane.getX())
                            + static_cast<float>(step.step - firstStep) * stepW;

            for (int pitch : step.pitches) {
                const float y = static_cast<float>(pane.getBottom())
                                - (static_cast<float>(pitch - lowest) + 0.5f) / span
                                      * static_cast<float>(pane.getHeight());
                const bool left = playerType == "keys" && pitch < split;
                const bool top = pitch == step.topPitch;

                g.setColour(NormaLookAndFeel::colour(top ? t.accent_text
                                                         : (left ? d.track_midi : t.accent_fill)));
                g.fillRoundedRectangle(x, y - 2.0f, std::max(2.0f, stepW - 1.0f), 4.0f,
                                       norma::core::radius::xs * 0.5f);
            }
        }
    }

    if (!chordStripBounds.isEmpty() && playerType != "drummer") {
        paintSunken(chordStripBounds);
        g.setColour(NormaLookAndFeel::colour(t.text_secondary));
        g.setFont(laf.makeFont(norma::core::text::label));
        g.drawFittedText(currentChordSummary, chordStripBounds.reduced(px(norma::core::space::s8), 0),
                         juce::Justification::centredLeft, 1);
    }

    if (bankLoadingShown && ! bankStatusBounds.isEmpty()) {
        const auto pill = bankStatusBounds.toFloat();
        g.setColour(NormaLookAndFeel::colour(t.surface_raised));
        g.fillRoundedRectangle(pill, norma::core::radius::sm);
        g.setColour(NormaLookAndFeel::colour(t.status_working));
        g.drawRoundedRectangle(pill, norma::core::radius::sm, norma::core::border::width);

        const float dotSide = norma::core::space::s6;
        g.fillEllipse(pill.getX() + norma::core::space::s6,
                      pill.getCentreY() - dotSide * 0.5f,
                      dotSide, dotSide);

        g.setColour(NormaLookAndFeel::colour(t.text_primary));
        g.setFont(laf.makeFont(norma::core::text::meta));
        g.drawFittedText("Loading sample bank...",
                         bankStatusBounds.withTrimmedLeft(px(norma::core::space::s16))
                             .reduced(px(norma::core::space::s4), 0),
                         juce::Justification::centredLeft, 1);
    }
}

void SessionPlayerEditorView::updateTitleText()
{
    const auto font = title.getFont();
    const auto width = static_cast<float>(std::max(0, title.getWidth()
                                                       - title.getBorderSize().getLeftAndRight()));
    const bool cut = text_fit::isCut(titleFullText, font, width);
    title.setText(cut ? text_fit::endEllipsis(titleFullText, font, width) : titleFullText,
                  juce::dontSendNotification);
    title.setTooltip(cut ? titleFullText : juce::String());
}

void SessionPlayerEditorView::updateWhyText()
{
    // U-08: one line, ellipsised to the current width, with the full text as the tooltip.
    const auto font = whyLabel.getFont();
    const auto width = static_cast<float>(std::max(0, whyLabel.getWidth()
                                                       - whyLabel.getBorderSize().getLeftAndRight()));
    const bool cut = whyFullText.isNotEmpty() && text_fit::isCut(whyFullText, font, width);
    whyLabel.setText(cut ? text_fit::endEllipsis(whyFullText, font, width) : whyFullText,
                     juce::dontSendNotification);
    whyLabel.setTooltip(cut ? whyFullText : juce::String());
}

void SessionPlayerEditorView::updateFollowStatus()
{
    // U-09: the same one line ellipsis rule as the why line.
    const auto font = followStatusLabel.getFont();
    const auto width = static_cast<float>(std::max(0, followStatusLabel.getWidth()
                                                       - followStatusLabel.getBorderSize().getLeftAndRight()));
    const bool cut = followStatusFullText.isNotEmpty()
                     && text_fit::isCut(followStatusFullText, font, width);
    followStatusLabel.setText(cut ? text_fit::endEllipsis(followStatusFullText, font, width)
                                  : followStatusFullText,
                              juce::dontSendNotification);
    followStatusLabel.setTooltip(cut ? followStatusFullText : juce::String());
}

void SessionPlayerEditorView::resized()
{
    const int margin = px(norma::core::space::s12);
    const int gap6 = px(norma::core::space::s6);
    const int gap8 = px(norma::core::space::s8);
    const int ctrlSm = px(norma::core::size::controlSm);
    const int rowH = px(norma::core::size::row);

    auto area = getLocalBounds().reduced(margin, gap8);

    // Top bar (responsive across narrow, compact, and wide dock widths)
    headerBounds = area.removeFromTop(rowH);
    auto hdr = headerBounds;
    const int availW = getWidth();
    const bool narrowHeader = availW < 820;
    const bool compactHeader = ! narrowHeader && availW < 1060;

    const int convertW = px(norma::core::space::s48 * (narrowHeader ? 1.85f : (compactHeader ? 1.90f : 2.2f)));
    const int seedW = px(norma::core::space::s48 * (narrowHeader ? 1.35f : (compactHeader ? 1.45f : 1.7f)));
    const int tabsW = px(norma::core::space::s48 * (narrowHeader ? 1.90f : (compactHeader ? 2.10f : 2.6f)));
    const int followBoxW = px(norma::core::space::s48 * (narrowHeader ? 2.00f : (compactHeader ? 2.10f : 2.7f)));
    const int presetBoxW = px(norma::core::space::s48 * (narrowHeader ? 1.90f : (compactHeader ? 2.05f : 2.6f)));
    const int metaLabelW = px(norma::core::space::s48 * 1.0f);
    const int hdrGap = narrowHeader ? px(norma::core::space::s4) : gap6;
    const int hdrSectionGap = narrowHeader ? px(norma::core::space::s4) : gap8;

    convert.setBounds(hdr.removeFromRight(convertW).withSizeKeepingCentre(convertW, ctrlSm));
    hdr.removeFromRight(hdrGap);
    regenerateButton.setBounds(hdr.removeFromRight(seedW).withSizeKeepingCentre(seedW, ctrlSm));
    hdr.removeFromRight(hdrGap);

    auto tabArea = hdr.removeFromRight(tabsW).withSizeKeepingCentre(tabsW, ctrlSm);
    tabButtons[0].setBounds(tabArea.removeFromLeft(tabArea.getWidth() / 2));
    tabButtons[1].setBounds(tabArea);
    hdr.removeFromRight(hdrSectionGap);

    topFollowBox.setBounds(hdr.removeFromRight(followBoxW).withSizeKeepingCentre(followBoxW, ctrlSm));
    if (narrowHeader) {
        topFollowLabel.setVisible(false);
        topFollowLabel.setBounds({});
    } else {
        topFollowLabel.setVisible(true);
        hdr.removeFromRight(gap6 / 2);
        topFollowLabel.setBounds(hdr.removeFromRight(metaLabelW));
    }
    hdr.removeFromRight(hdrSectionGap);

    presetBox.setBounds(hdr.removeFromRight(presetBoxW).withSizeKeepingCentre(presetBoxW, ctrlSm));
    if (narrowHeader) {
        presetLabel.setVisible(false);
        presetLabel.setBounds({});
    } else {
        presetLabel.setVisible(true);
        hdr.removeFromRight(gap6 / 2);
        presetLabel.setBounds(hdr.removeFromRight(metaLabelW));
    }
    hdr.removeFromRight(hdrSectionGap);

    const int maxTitleW = px(norma::core::space::s48 * (narrowHeader ? 2.0f : (compactHeader ? 2.4f : 3.0f)));
    const int titleW = std::min(maxTitleW, std::max(56, hdr.getWidth() / 2));
    title.setBounds(hdr.removeFromLeft(titleW));
    updateTitleText();
    hdr.removeFromLeft(hdrGap);
    const int styleLabelW = px(norma::core::space::s48 * (narrowHeader ? 0.68f : 0.85f));
    styleLabel.setBounds(hdr.removeFromLeft(styleLabelW));
    styleBox.setBounds(hdr.withSizeKeepingCentre(std::max(52, hdr.getWidth()), ctrlSm));

    area.removeFromTop(gap8);
    mainBodyBounds = area;
    detailsBodyBounds = area;

    // U-08 / U-09: reserve right pill slot on the status rows for async sample bank loading.
    auto statusRow1 = mainBodyBounds.removeFromTop(px(norma::core::font::lineHeight::xs));
    mainBodyBounds.removeFromTop(px(norma::core::space::s4));
    auto statusRow2 = mainBodyBounds.removeFromTop(px(norma::core::font::lineHeight::xs));
    mainBodyBounds.removeFromTop(px(norma::core::space::s4));

    const int bankPillW = px(norma::core::space::s48 * 3.2f);
    bankStatusBounds = juce::Rectangle<int>(statusRow1.getRight() - bankPillW,
                                            statusRow1.getY(),
                                            bankPillW,
                                            statusRow2.getBottom() - statusRow1.getY())
                           .constrainedWithin(mainBodyBounds.withY(statusRow1.getY())
                                                  .withHeight(statusRow2.getBottom() - statusRow1.getY()));
    whyLabel.setBounds(statusRow1.withTrimmedRight(bankLoadingShown ? (bankPillW + gap8) : 0));
    followStatusLabel.setBounds(statusRow2.withTrimmedRight(bankLoadingShown ? (bankPillW + gap8) : 0));

    // U-05: the take strip spans the bottom of the Main tab.
    takeStripBounds = mainBodyBounds.removeFromBottom(ctrlSm);
    mainBodyBounds.removeFromBottom(gap6);
    layoutTakeStrip(takeStripBounds);
    newSeed.setBounds({});
    newTakeButton.setBounds({});
    newFillButton.setBounds({});

    //==========================================================================
    // Main tab layout
    auto leftPane = mainBodyBounds.removeFromLeft(px(norma::core::space::s48 * 4.2f));
    mainBodyBounds.removeFromLeft(gap8);
    auto rightPane = mainBodyBounds;

    if (playerType == "drummer") {
        auto dRow = leftPane.removeFromBottom(ctrlSm);
        drummerLabel.setBounds(dRow.removeFromLeft(px(norma::core::space::s48 * 1.2f)));
        drummerBox.setBounds(dRow);
        leftPane.removeFromBottom(gap6);
        patternsButton.setBounds(leftPane.removeFromBottom(ctrlSm));
        leftPane.removeFromBottom(gap6);
    }
    const int padSide = std::max(0, std::min(leftPane.getWidth(), leftPane.getHeight()));
    const auto padArea = juce::Rectangle<int>(leftPane.getX(), leftPane.getY(), padSide, padSide);

    // UX wave: the sliders and the pattern strip stand where the pad stood. The pad keeps its
    // square for the synth basses.
    const int labelH = px(norma::core::font::lineHeight::xs);
    auto sliderArea = leftPane;
    patternStripBounds = {};

    if (padVisible) {
        if (pad != nullptr)
            pad->setBounds(padArea);
        if (complexitySlider != nullptr) complexitySlider->setBounds({});
        if (intensitySlider != nullptr) intensitySlider->setBounds({});
        complexityLabel.setBounds({});
        intensityLabel.setBounds({});
        complexityValueLabel.setBounds({});
        intensityValueLabel.setBounds({});
    } else {
        if (pad != nullptr)
            pad->setBounds({});

        // The label column fits the longer title, and the value column fits "100%", in the font the
        // look and feel draws labels with.
        const auto metaFont = laf.getLabelFont(complexityLabel);
        const int titleW = juce::roundToInt(std::ceil(juce::jmax(text_fit::widthOf(metaFont, "Complexity"),
                                                                 text_fit::widthOf(metaFont, "Intensity"))))
                           + complexityLabel.getBorderSize().getLeftAndRight() + px(norma::core::space::s4);
        const int valueW = juce::roundToInt(std::ceil(text_fit::widthOf(metaFont, "100%")))
                           + px(norma::core::space::s4);
        auto pair = [&](std::unique_ptr<juce::Slider>& slider, juce::Label& label,
                        juce::Label& valueLabel) {
            if (slider == nullptr)
                return;
            auto row = sliderArea.removeFromTop(labelH);
            label.setBounds(row.removeFromLeft(titleW));
            valueLabel.setBounds(row.removeFromRight(valueW));
            row.removeFromLeft(px(norma::core::space::s4));
            slider->setBounds(row);
            sliderArea.removeFromTop(gap6);
        };
        pair(complexitySlider, complexityLabel, complexityValueLabel);
        pair(intensitySlider, intensityLabel, intensityValueLabel);
        sliderArea.removeFromTop(gap6);

        const int stripH = patternStripHeightFor(sliderArea.getWidth());
        if (playerType != "drummer" && sliderArea.getHeight() >= stripH)
            patternStripBounds = sliderArea.removeFromTop(stripH);
    }

    auto galaxyArea = leftPane;
    facetFilterBox.setBounds(galaxyArea.removeFromTop(ctrlSm));
    galaxyArea.removeFromTop(gap6);
    if (galaxyView != nullptr)
        galaxyView->setBounds(galaxyArea);

    auto layoutFourKnobs = [&](juce::Rectangle<int> strip) {
        const int cellW = std::max(1, (strip.getWidth() - gap6 * 3) / 4);
        for (int i = 0; i < 4; ++i) {
            auto cell = (i == 3) ? strip : strip.removeFromLeft(cellW);
            if (i < 3)
                strip.removeFromLeft(gap6);
            auto& slot = mainKnobs[static_cast<std::size_t>(i)];
            slot.titleLabel.setBounds(cell.removeFromTop(labelH));
            slot.valueLabel.setBounds(cell.removeFromBottom(labelH));
            if (slot.knob != nullptr)
                slot.knob->setBounds(cell.reduced(2, 0));
        }
    };

    if (playerType == "drummer") {
        auto padsRow = rightPane.removeFromTop(ctrlSm);
        const int padW = std::max(1, (padsRow.getWidth() - gap6 * 6) / 7);
        for (std::size_t i = 0; i < kitPadButtons.size(); ++i) {
            auto c = (i + 1 == kitPadButtons.size()) ? padsRow : padsRow.removeFromLeft(padW);
            kitPadButtons[i].setBounds(c);
            if (i + 1 < kitPadButtons.size())
                padsRow.removeFromLeft(gap6);
        }

        rightPane.removeFromTop(gap6);
        auto feelRow = rightPane.removeFromTop(ctrlSm);
        const int feelW = px(norma::core::space::s48 * 6.0f);
        auto fArea = feelRow.removeFromLeft(feelW);
        for (int i = 0; i < 3; ++i)
            feelTimeButtons[static_cast<std::size_t>(i)].setBounds(i == 2 ? fArea : fArea.removeFromLeft(feelW / 3));

        auditionToggle.setBounds(feelRow.removeFromRight(px(norma::core::space::s48 * 1.7f))
                                     .withSizeKeepingCentre(px(norma::core::space::s48 * 1.7f), ctrlSm));

        rightPane.removeFromTop(gap6);
        auto knobsCol = rightPane.removeFromRight(px(norma::core::space::s48 * 7.2f));
        rightPane.removeFromRight(gap8);
        drumStepsBounds = rightPane.removeFromTop(juce::jmin(rightPane.getHeight(), patternStripHeightFor(rightPane.getWidth())));
        layoutFourKnobs(knobsCol);
    } else {
        auto bottomChordRow = rightPane.removeFromBottom(ctrlSm);
        editChordsBtn.setBounds(bottomChordRow.removeFromRight(px(norma::core::space::s48 * 2.5f)));
        bottomChordRow.removeFromRight(gap6);
        if (playerType != "percussion") {
            extractChordsBtn.setBounds(bottomChordRow.removeFromRight(px(norma::core::space::s48 * 2.5f)));
            bottomChordRow.removeFromRight(gap6);
        } else {
            extractChordsBtn.setBounds({});
        }
        auditionToggle.setBounds(bottomChordRow.removeFromRight(px(norma::core::space::s48 * 1.7f))
                                     .withSizeKeepingCentre(px(norma::core::space::s48 * 1.7f), ctrlSm));
        bottomChordRow.removeFromRight(gap6);
        chordStripBounds = bottomChordRow;
        rightPane.removeFromBottom(gap6);

        auto topCtrlRow = rightPane.removeFromTop(ctrlSm);
        if (playerType == "bass") {
            const int sw = px(norma::core::space::s48 * 2.3f);
            bassStringButtons[0].setBounds(topCtrlRow.removeFromLeft(sw));
            topCtrlRow.removeFromLeft(gap6);
            bassStringButtons[1].setBounds(topCtrlRow.removeFromLeft(sw));
            topCtrlRow.removeFromLeft(gap8);
            mainToggleA.setBounds(topCtrlRow.removeFromLeft(px(norma::core::space::s48 * 2.0f)));
            topCtrlRow.removeFromLeft(gap6);
            mainToggleB.setBounds(topCtrlRow.removeFromLeft(px(norma::core::space::s48 * 2.4f)));
        } else if (playerType != "keys") {
            mainToggleA.setBounds(topCtrlRow.removeFromLeft(px(norma::core::space::s48 * 2.4f)));
            topCtrlRow.removeFromLeft(gap6);
            mainToggleB.setBounds(topCtrlRow.removeFromLeft(px(norma::core::space::s48 * 2.4f)));
        } else {
            keysVoicingBox.setBounds(topCtrlRow.removeFromLeft(px(norma::core::space::s48 * 3.0f)));
            topCtrlRow.removeFromLeft(gap8);
            mainToggleA.setBounds(topCtrlRow.removeFromLeft(px(norma::core::space::s48 * 2.4f)));
            topCtrlRow.removeFromLeft(gap6);
            mainToggleB.setBounds(topCtrlRow.removeFromLeft(px(norma::core::space::s48 * 2.4f)));
        }

        rightPane.removeFromTop(gap6);
        keysVisualBounds = rightPane.removeFromTop(px(norma::core::space::s32 + norma::core::space::s8));
        rightPane.removeFromTop(gap6);
        layoutFourKnobs(rightPane);
    }

    //==========================================================================
    // Details tab layout: section headers over a two column inspector. Every control gets
    // bounds, so every recipe key is reachable at 1024 x 680.
    detailsSectionBounds.clear();

    auto det = detailsBodyBounds;

    // Galaxy and the take A/B/Pin controls moved here from the Main tab.
    auto detailActions = det.removeFromBottom(ctrlSm);
    det.removeFromBottom(gap6);
    const int actionGap = px(norma::core::space::s4);
    galaxyToggle.setBounds(detailActions.removeFromLeft(px(norma::core::space::s48 * 1.8f)));
    detailActions.removeFromLeft(actionGap);
    takeA.setBounds(detailActions.removeFromLeft(px(norma::core::space::s48 * 0.7f)));
    detailActions.removeFromLeft(actionGap);
    takeB.setBounds(detailActions.removeFromLeft(px(norma::core::space::s48 * 0.7f)));
    detailActions.removeFromLeft(actionGap);
    takePinButton.setBounds(detailActions.removeFromLeft(px(norma::core::space::s48 * 1.0f)));

    const int colGap = px(norma::core::space::s16);
    const int colW = std::max(260, (det.getWidth() - colGap) / 2);
    auto col0 = det.removeFromLeft(colW);
    det.removeFromLeft(colGap);
    auto col1 = det;

    const int sectionH = px(norma::core::font::lineHeight::xs);
    const int controlH = px(norma::core::space::s24);
    const int controlGap = px(norma::core::space::s4);

    struct SectionGroup {
        juce::String name;
        std::vector<Control*> items;
    };

    std::vector<SectionGroup> groups;
    int totalControls = 0;

    for (auto& control : controls) {
        const auto name = control->section.isNotEmpty() ? control->section : juce::String("Controls");
        if (groups.empty() || groups.back().name != name)
            groups.push_back({ name, {} });
        groups.back().items.push_back(control.get());
        ++totalControls;
    }

    int placed = 0;
    bool secondColumn = false;

    auto placeGroup = [&](juce::Rectangle<int>& column, const SectionGroup& group) {
        auto header = column.removeFromTop(sectionH);
        detailsSectionBounds.push_back({ group.name, header });
        column.removeFromTop(controlGap);

        for (auto* control : group.items) {
            auto line = column.removeFromTop(controlH);
            column.removeFromTop(controlGap);

            if (control->kind == Kind::toggle) {
                control->toggle->setBounds(line);
                continue;
            }

            control->nameLabel.setBounds(line.removeFromLeft(px(norma::core::space::s48 * 3.5f)));
            if (control->hasValueLabel())
                control->valueLabel.setBounds(line.removeFromRight(px(norma::core::space::s48 * 0.8f)));
            line.removeFromLeft(px(norma::core::space::s4));

            if (control->slider != nullptr)
                control->slider->setBounds(line);
            else if (control->combo != nullptr)
                control->combo->setBounds(line);
        }
    };

    for (const auto& group : groups) {
        const int needed = sectionH + controlGap
                           + static_cast<int>(group.items.size()) * (controlH + controlGap);
        const int heightLeft = (secondColumn ? col1 : col0).getHeight();

        if (! secondColumn && placed > 0
            && (placed >= (totalControls + 1) / 2 || heightLeft < needed))
            secondColumn = true;

        auto& column = secondColumn ? col1 : col0;
        placeGroup(column, group);
        placed += static_cast<int>(group.items.size());
    }

    if (patternsPanel != nullptr)
        patternsPanel->setBounds(area);
}

//==============================================================================
// Test hooks.

juce::String SessionPlayerEditorView::getPlayerType() const { return playerType; }
int SessionPlayerEditorView::getStyleCount() const { return static_cast<int>(styles.size()); }
int SessionPlayerEditorView::getControlCount() const { return static_cast<int>(controls.size()); }

juce::StringArray SessionPlayerEditorView::getControlKeysForTest() const
{
    juce::StringArray keys;

    for (const auto& control : controls)
        keys.add(control->key);

    return keys;
}
int SessionPlayerEditorView::getDrummerChoiceCount() const { return playerType == "drummer" ? drummerBox.getNumItems() : 0; }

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
            pushStyle(styles[i].id);
            return true;
        }
    }

    if (const auto exemplaInst = ExemplaLibrary::instrumentForPlayerType(playerType); exemplaInst.isNotEmpty()) {
        if (const auto* card = ExemplaLibrary::shared().findStyle(exemplaInst, styleId)) {
            for (size_t i = 0; i < styles.size(); ++i) {
                if (styles[i].id.equalsIgnoreCase(card->id)) {
                    styleBox.setSelectedId(static_cast<int>(i) + 1, juce::dontSendNotification);
                    pushStyle(styles[i].id);
                    return true;
                }
            }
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

double SessionPlayerEditorView::mainKnobValueForTest(const juce::String& key) const
{
    for (const auto& slot : mainKnobs)
        if (slot.key == key && slot.knob != nullptr)
            return slot.knob->getValue();

    return -1.0;
}

void SessionPlayerEditorView::newSeedForTest() { pushSeed(); }
void SessionPlayerEditorView::convertForTest() { convertNow(); }

juce::StringArray SessionPlayerEditorView::regenerateMenuItemsForTest() const
{
    juce::StringArray items { "New Seed", "New Take" };

    if (playerType == "drummer")
        items.add("New Fill");

    return items;
}

bool SessionPlayerEditorView::runRegenerateItemForTest(const juce::String& text)
{
    if (text == "New Seed") {
        if (newSeed.onClick != nullptr)
            newSeed.onClick();
        return true;
    }

    if (text == "New Take") {
        if (newTakeButton.onClick != nullptr)
            newTakeButton.onClick();
        return true;
    }

    if (text == "New Fill" && playerType == "drummer") {
        if (newFillButton.onClick != nullptr)
            newFillButton.onClick();
        return true;
    }

    return false;
}
bool SessionPlayerEditorView::xyAxisLabelsClearForTest() const { return pad != nullptr && pad->axisLabelsClear(); }
int SessionPlayerEditorView::xyAxisLabelCountForTest() const { return pad != nullptr ? pad->axisLabelCount() : 0; }
void SessionPlayerEditorView::setPadSideForTest(int side)
{
    if (pad != nullptr)
        pad->setBounds(pad->getX(), pad->getY(), side, side);
}

bool SessionPlayerEditorView::headerFitsBoundsForTest() const
{
    if (headerBounds.isEmpty())
        return false;

    std::vector<juce::Rectangle<int>> visibleBoxes;
    for (const juce::Component* comp : { static_cast<const juce::Component*>(&title),
                                         static_cast<const juce::Component*>(&styleLabel),
                                         static_cast<const juce::Component*>(&styleBox),
                                         static_cast<const juce::Component*>(&presetLabel),
                                         static_cast<const juce::Component*>(&presetBox),
                                         static_cast<const juce::Component*>(&topFollowLabel),
                                         static_cast<const juce::Component*>(&topFollowBox),
                                         static_cast<const juce::Component*>(&tabButtons[0]),
                                         static_cast<const juce::Component*>(&tabButtons[1]),
                                         static_cast<const juce::Component*>(&newSeed),
                                         static_cast<const juce::Component*>(&convert) }) {
        if (! comp->isVisible())
            continue;
        const auto b = comp->getBounds();
        if (b.getWidth() <= 0 || b.getHeight() <= 0)
            return false;
        if (! headerBounds.contains(b))
            return false;
        for (const auto& prev : visibleBoxes)
            if (prev.intersects(b))
                return false;
        visibleBoxes.push_back(b);
    }
    return ! visibleBoxes.empty();
}

bool SessionPlayerEditorView::mainKnobsSuppressValuePopupForTest() const
{
    int checked = 0;
    for (const auto& slot : mainKnobs) {
        if (slot.knob == nullptr)
            continue;
        ++checked;
        if (slot.knob->showsValuePopup())
            return false;
    }
    return checked > 0;
}

} // namespace kantus
