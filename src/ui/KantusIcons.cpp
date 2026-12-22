#include "ui/KantusIcons.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

constexpr float kPi = juce::MathConstants<float>::pi;
constexpr float kTwoPi = juce::MathConstants<float>::twoPi;

juce::Rectangle<float> squareInside(juce::Rectangle<float> bounds) noexcept
{
    const float side = std::max(0.0f, std::min(bounds.getWidth(), bounds.getHeight()));
    return juce::Rectangle<float>(bounds.getCentreX() - side * 0.5f,
                                  bounds.getCentreY() - side * 0.5f,
                                  side,
                                  side);
}

juce::Path makeSegmentedPath(juce::Rectangle<float> r,
                             float cornerRadius,
                             VectorIconButton::SegmentPos pos)
{
    const bool roundLeft = (pos == VectorIconButton::SegmentPos::standalone
                            || pos == VectorIconButton::SegmentPos::left);
    const bool roundRight = (pos == VectorIconButton::SegmentPos::standalone
                             || pos == VectorIconButton::SegmentPos::right);
    juce::Path p;
    p.addRoundedRectangle(r.getX(), r.getY(), r.getWidth(), r.getHeight(),
                          cornerRadius, cornerRadius,
                          roundLeft, roundRight,
                          roundLeft, roundRight);
    return p;
}

} // namespace

bool isKantusIconFilled(KantusIcon icon) noexcept
{
    switch (icon) {
        case KantusIcon::rewind:
        case KantusIcon::fastRewind:
        case KantusIcon::fastForward:
        case KantusIcon::stop:
        case KantusIcon::play:
        case KantusIcon::pause:
        case KantusIcon::record:
        case KantusIcon::komitesSpark:
            return true;
        default:
            return false;
    }
}

void drawAurisMark(juce::Graphics& g, juce::Rectangle<float> area, const NormaLookAndFeel& laf, bool lit)
{
    const auto box = squareInside(area);
    const float size = box.getWidth() * 0.62f;

    if (size <= 0.0f)
        return;

    const auto& t = laf.theme();
    const auto& d = laf.daw();
    // The inks stay see-through, so the overlaps mix as print does.
    constexpr float inkAlpha = 0.86f;
    const auto dot = [&](float x, float y, std::uint32_t ink) {
        g.setColour(NormaLookAndFeel::colour(lit ? ink : t.text_disabled).withMultipliedAlpha(inkAlpha));
        g.fillEllipse(box.getX() + x * (box.getWidth() - size), box.getY() + y * (box.getHeight() - size), size, size);
    };

    dot(0.0f, 1.0f, d.track_audio);
    dot(1.0f, 1.0f, d.solo);
    dot(0.5f, 0.0f, d.track_player);
}

juce::Path makeKantusIconPath(KantusIcon icon, juce::Rectangle<float> bounds)
{
    juce::Path p;
    const auto box = squareInside(bounds);
    const float x = box.getX();
    const float y = box.getY();
    const float w = box.getWidth();
    const float h = box.getHeight();

    if (w <= 0.0f || h <= 0.0f)
        return p;

    auto pt = [x, y, w, h](float nx, float ny) noexcept -> juce::Point<float> {
        return { x + nx * w, y + ny * h };
    };

    switch (icon) {
        case KantusIcon::library: {
            // Logic-style two-drawer library cabinet
            p.addRoundedRectangle(x + w * 0.14f, y + h * 0.12f, w * 0.72f, h * 0.76f, w * 0.10f);
            p.startNewSubPath(pt(0.14f, 0.50f));
            p.lineTo(pt(0.86f, 0.50f));
            // Top drawer pull
            p.startNewSubPath(pt(0.39f, 0.31f));
            p.lineTo(pt(0.61f, 0.31f));
            // Bottom drawer pull
            p.startNewSubPath(pt(0.39f, 0.69f));
            p.lineTo(pt(0.61f, 0.69f));
            break;
        }

        case KantusIcon::inspector: {
            // Circled 'i' inspector glyph
            p.addEllipse(x + w * 0.10f, y + h * 0.10f, w * 0.80f, h * 0.80f);
            // Dot
            p.startNewSubPath(pt(0.50f, 0.31f));
            p.lineTo(pt(0.50f, 0.33f));
            // Stem + subtle foot
            p.startNewSubPath(pt(0.50f, 0.46f));
            p.lineTo(pt(0.50f, 0.70f));
            break;
        }

        case KantusIcon::mixer: {
            // Three vertical channel faders with staggered caps
            const float cols[3] = { 0.22f, 0.50f, 0.78f };
            const float caps[3] = { 0.66f, 0.34f, 0.54f };
            const float capHalf = 0.09f;
            const float capGap = 0.06f;

            for (int i = 0; i < 3; ++i) {
                const float cx = cols[i];
                const float cy = caps[i];
                p.startNewSubPath(pt(cx, 0.14f));
                p.lineTo(pt(cx, std::max(0.14f, cy - capGap)));
                p.startNewSubPath(pt(cx, std::min(0.86f, cy + capGap)));
                p.lineTo(pt(cx, 0.86f));
                p.startNewSubPath(pt(cx - capHalf, cy));
                p.lineTo(pt(cx + capHalf, cy));
            }
            break;
        }

        case KantusIcon::pianoRoll: {
            // Frame with piano key gutter on left + staggered MIDI note bars
            p.addRoundedRectangle(x + w * 0.10f, y + h * 0.16f, w * 0.80f, h * 0.68f, w * 0.08f);
            p.startNewSubPath(pt(0.32f, 0.16f));
            p.lineTo(pt(0.32f, 0.84f));
            // Mini key ticks
            p.startNewSubPath(pt(0.10f, 0.38f));
            p.lineTo(pt(0.24f, 0.38f));
            p.startNewSubPath(pt(0.10f, 0.62f));
            p.lineTo(pt(0.24f, 0.62f));
            // Staggered MIDI notes
            p.startNewSubPath(pt(0.42f, 0.34f));
            p.lineTo(pt(0.64f, 0.34f));
            p.startNewSubPath(pt(0.56f, 0.52f));
            p.lineTo(pt(0.80f, 0.52f));
            p.startNewSubPath(pt(0.42f, 0.70f));
            p.lineTo(pt(0.60f, 0.70f));
            break;
        }

        case KantusIcon::rewind: {
            // Solid return-to-start bar + left-pointing triangle
            p.addRoundedRectangle(x + w * 0.18f, y + h * 0.20f, w * 0.14f, h * 0.60f, w * 0.04f);
            p.addTriangle(pt(0.82f, 0.20f), pt(0.82f, 0.80f), pt(0.34f, 0.50f));
            break;
        }

        case KantusIcon::fastRewind: {
            // Two left-pointing triangles, Logic's Rewind glyph
            p.addTriangle(pt(0.50f, 0.26f), pt(0.50f, 0.74f), pt(0.14f, 0.50f));
            p.addTriangle(pt(0.86f, 0.26f), pt(0.86f, 0.74f), pt(0.50f, 0.50f));
            break;
        }

        case KantusIcon::fastForward: {
            // Two right-pointing triangles, Logic's Forward glyph
            p.addTriangle(pt(0.14f, 0.26f), pt(0.14f, 0.74f), pt(0.50f, 0.50f));
            p.addTriangle(pt(0.50f, 0.26f), pt(0.50f, 0.74f), pt(0.86f, 0.50f));
            break;
        }

        case KantusIcon::listEditors: {
            // Three bullets with list lines
            for (const float yy : { 0.28f, 0.50f, 0.72f }) {
                p.addEllipse(x + w * 0.14f, y + h * (yy - 0.04f), w * 0.08f, h * 0.08f);
                p.startNewSubPath(pt(0.32f, yy));
                p.lineTo(pt(0.86f, yy));
            }
            break;
        }

        case KantusIcon::stop: {
            // Crisp slightly-rounded transport square
            p.addRoundedRectangle(x + w * 0.22f, y + h * 0.22f, w * 0.56f, h * 0.56f, w * 0.08f);
            break;
        }

        case KantusIcon::play: {
            // Optically centered solid play triangle
            p.addTriangle(pt(0.26f, 0.18f), pt(0.26f, 0.82f), pt(0.82f, 0.50f));
            break;
        }

        case KantusIcon::pause: {
            // Two crisp vertical pause bars
            p.addRoundedRectangle(x + w * 0.22f, y + h * 0.20f, w * 0.20f, h * 0.60f, w * 0.05f);
            p.addRoundedRectangle(x + w * 0.58f, y + h * 0.20f, w * 0.20f, h * 0.60f, w * 0.05f);
            break;
        }

        case KantusIcon::record: {
            // Crisp solid record circle
            p.addEllipse(x + w * 0.20f, y + h * 0.20f, w * 0.60f, h * 0.60f);
            break;
        }

        case KantusIcon::cycle: {
            // Opposing rounded loop arrows (Logic Cycle)
            // Top loop segment going right
            p.startNewSubPath(pt(0.16f, 0.46f));
            p.lineTo(pt(0.16f, 0.34f));
            p.quadraticTo(pt(0.16f, 0.24f), pt(0.26f, 0.24f));
            p.lineTo(pt(0.76f, 0.24f));
            // Top arrowhead pointing right
            p.startNewSubPath(pt(0.65f, 0.13f));
            p.lineTo(pt(0.78f, 0.24f));
            p.lineTo(pt(0.65f, 0.35f));

            // Bottom loop segment going left
            p.startNewSubPath(pt(0.84f, 0.54f));
            p.lineTo(pt(0.84f, 0.66f));
            p.quadraticTo(pt(0.84f, 0.76f), pt(0.74f, 0.76f));
            p.lineTo(pt(0.24f, 0.76f));
            // Bottom arrowhead pointing left
            p.startNewSubPath(pt(0.35f, 0.65f));
            p.lineTo(pt(0.22f, 0.76f));
            p.lineTo(pt(0.35f, 0.87f));
            break;
        }

        case KantusIcon::metronome: {
            // Classic trapezoid metronome housing + tilted pendulum + weight
            p.startNewSubPath(pt(0.22f, 0.86f));
            p.lineTo(pt(0.38f, 0.16f));
            p.lineTo(pt(0.62f, 0.16f));
            p.lineTo(pt(0.78f, 0.86f));
            p.closeSubPath();
            // Horizontal inner base bar
            p.startNewSubPath(pt(0.28f, 0.70f));
            p.lineTo(pt(0.72f, 0.70f));
            // Pendulum arm tilted right
            p.startNewSubPath(pt(0.50f, 0.70f));
            p.lineTo(pt(0.72f, 0.24f));
            // Pendulum weight
            p.addEllipse(x + w * 0.59f, y + h * 0.35f, w * 0.11f, h * 0.11f);
            break;
        }

        case KantusIcon::countIn: {
            // 1-2-3-4 count-in measure: 4 crisp beat stems (downbeat accented) + baseline
            p.startNewSubPath(pt(0.14f, 0.78f));
            p.lineTo(pt(0.86f, 0.78f));
            // Beat 1 (accented tall bar)
            p.startNewSubPath(pt(0.22f, 0.20f));
            p.lineTo(pt(0.22f, 0.68f));
            p.startNewSubPath(pt(0.17f, 0.28f));
            p.lineTo(pt(0.22f, 0.20f));
            // Beats 2, 3, 4 (even pulses)
            p.startNewSubPath(pt(0.42f, 0.38f));
            p.lineTo(pt(0.42f, 0.68f));
            p.startNewSubPath(pt(0.60f, 0.38f));
            p.lineTo(pt(0.60f, 0.68f));
            p.startNewSubPath(pt(0.78f, 0.38f));
            p.lineTo(pt(0.78f, 0.68f));
            break;
        }

        case KantusIcon::lowLatency: {
            // Performance tachometer gauge arc + fast needle
            const float cx = x + w * 0.50f;
            const float cy = y + h * 0.58f;
            const float rad = w * 0.38f;
            p.addCentredArc(cx, cy, rad, rad, 0.0f, -kPi * 0.78f, kPi * 0.78f, true);
            // Center pivot
            p.addEllipse(cx - w * 0.06f, cy - h * 0.06f, w * 0.12f, h * 0.12f);
            // Needle angled into low-latency zone (left-top)
            p.startNewSubPath(cx, cy);
            p.lineTo(pt(0.28f, 0.32f));
            // Tick at 12 o'clock
            p.startNewSubPath(pt(0.50f, 0.20f));
            p.lineTo(pt(0.50f, 0.30f));
            break;
        }

        case KantusIcon::undo: {
            // Curved counter-clockwise undo arrow
            p.startNewSubPath(pt(0.20f, 0.38f));
            p.lineTo(pt(0.60f, 0.38f));
            p.cubicTo(pt(0.84f, 0.38f), pt(0.84f, 0.76f), pt(0.58f, 0.76f));
            p.lineTo(pt(0.32f, 0.76f));
            // Left arrowhead
            p.startNewSubPath(pt(0.34f, 0.22f));
            p.lineTo(pt(0.18f, 0.38f));
            p.lineTo(pt(0.34f, 0.54f));
            break;
        }

        case KantusIcon::redo: {
            // Curved clockwise redo arrow
            p.startNewSubPath(pt(0.80f, 0.38f));
            p.lineTo(pt(0.40f, 0.38f));
            p.cubicTo(pt(0.16f, 0.38f), pt(0.16f, 0.76f), pt(0.42f, 0.76f));
            p.lineTo(pt(0.68f, 0.76f));
            // Right arrowhead
            p.startNewSubPath(pt(0.66f, 0.22f));
            p.lineTo(pt(0.82f, 0.38f));
            p.lineTo(pt(0.66f, 0.54f));
            break;
        }

        case KantusIcon::settings: {
            // 8-tooth precision gear + center hub
            const float cx = x + w * 0.50f;
            const float cy = y + h * 0.50f;
            const float rOuter = w * 0.42f;
            const float rInner = w * 0.30f;
            constexpr int kTeeth = 8;
            for (int i = 0; i < kTeeth; ++i) {
                const float baseA = (static_cast<float>(i) / static_cast<float>(kTeeth)) * kTwoPi;
                const float step = kTwoPi / static_cast<float>(kTeeth);
                const float a0 = baseA - step * 0.16f;
                const float a1 = baseA + step * 0.16f;
                const float a2 = baseA + step * 0.34f;
                const float a3 = baseA + step * 0.66f;

                const juce::Point<float> p0(cx + std::cos(a0) * rOuter, cy + std::sin(a0) * rOuter);
                const juce::Point<float> p1(cx + std::cos(a1) * rOuter, cy + std::sin(a1) * rOuter);
                const juce::Point<float> p2(cx + std::cos(a2) * rInner, cy + std::sin(a2) * rInner);
                const juce::Point<float> p3(cx + std::cos(a3) * rInner, cy + std::sin(a3) * rInner);

                if (i == 0)
                    p.startNewSubPath(p0);
                else
                    p.lineTo(p0);
                p.lineTo(p1);
                p.lineTo(p2);
                p.lineTo(p3);
            }
            p.closeSubPath();
            p.addEllipse(cx - w * 0.14f, cy - h * 0.14f, w * 0.28f, h * 0.28f);
            break;
        }

        case KantusIcon::popOut: {
            // Open window box + external diagonal arrow
            p.startNewSubPath(pt(0.50f, 0.20f));
            p.lineTo(pt(0.20f, 0.20f));
            p.lineTo(pt(0.20f, 0.80f));
            p.lineTo(pt(0.80f, 0.80f));
            p.lineTo(pt(0.80f, 0.50f));
            // Arrow shaft
            p.startNewSubPath(pt(0.46f, 0.54f));
            p.lineTo(pt(0.82f, 0.18f));
            // Arrowhead
            p.startNewSubPath(pt(0.58f, 0.18f));
            p.lineTo(pt(0.82f, 0.18f));
            p.lineTo(pt(0.82f, 0.42f));
            break;
        }

        case KantusIcon::marquee: {
            // Dashed selection frame + center precision crosshair
            // Four corner L-brackets
            p.startNewSubPath(pt(0.14f, 0.34f));
            p.lineTo(pt(0.14f, 0.14f));
            p.lineTo(pt(0.34f, 0.14f));

            p.startNewSubPath(pt(0.66f, 0.14f));
            p.lineTo(pt(0.86f, 0.14f));
            p.lineTo(pt(0.86f, 0.34f));

            p.startNewSubPath(pt(0.86f, 0.66f));
            p.lineTo(pt(0.86f, 0.86f));
            p.lineTo(pt(0.66f, 0.86f));

            p.startNewSubPath(pt(0.34f, 0.86f));
            p.lineTo(pt(0.14f, 0.86f));
            p.lineTo(pt(0.14f, 0.66f));

            // Center crosshair
            p.startNewSubPath(pt(0.50f, 0.34f));
            p.lineTo(pt(0.50f, 0.66f));
            p.startNewSubPath(pt(0.34f, 0.50f));
            p.lineTo(pt(0.66f, 0.50f));
            break;
        }

        case KantusIcon::scissors: {
            // Two finger rings + crossed precision blades
            p.addEllipse(x + w * 0.12f, y + h * 0.16f, w * 0.24f, h * 0.24f);
            p.addEllipse(x + w * 0.12f, y + h * 0.60f, w * 0.24f, h * 0.24f);
            p.startNewSubPath(pt(0.34f, 0.33f));
            p.lineTo(pt(0.86f, 0.72f));
            p.startNewSubPath(pt(0.34f, 0.67f));
            p.lineTo(pt(0.86f, 0.28f));
            break;
        }

        case KantusIcon::pointer: {
            // Classic arrow cursor with a short tail.
            p.startNewSubPath(pt(0.28f, 0.16f));
            p.lineTo(pt(0.28f, 0.78f));
            p.lineTo(pt(0.44f, 0.62f));
            p.lineTo(pt(0.55f, 0.86f));
            p.lineTo(pt(0.66f, 0.80f));
            p.lineTo(pt(0.55f, 0.57f));
            p.lineTo(pt(0.76f, 0.55f));
            p.closeSubPath();
            break;
        }

        case KantusIcon::pencil: {
            // Pencil body with a sharpened tip and an eraser band.
            p.startNewSubPath(pt(0.22f, 0.78f));
            p.lineTo(pt(0.30f, 0.56f));
            p.lineTo(pt(0.68f, 0.18f));
            p.lineTo(pt(0.82f, 0.32f));
            p.lineTo(pt(0.44f, 0.70f));
            p.closeSubPath();
            p.startNewSubPath(pt(0.30f, 0.56f));
            p.lineTo(pt(0.44f, 0.70f));
            p.startNewSubPath(pt(0.62f, 0.24f));
            p.lineTo(pt(0.76f, 0.38f));
            break;
        }

        case KantusIcon::eraser: {
            // Tilted eraser block with a bold base line.
            p.startNewSubPath(pt(0.20f, 0.66f));
            p.lineTo(pt(0.52f, 0.20f));
            p.lineTo(pt(0.80f, 0.36f));
            p.lineTo(pt(0.48f, 0.82f));
            p.closeSubPath();
            p.startNewSubPath(pt(0.34f, 0.58f));
            p.lineTo(pt(0.62f, 0.74f));
            p.startNewSubPath(pt(0.24f, 0.86f));
            p.lineTo(pt(0.86f, 0.86f));
            break;
        }

        case KantusIcon::join: {
            // Two regions meeting at a glue seam.
            p.addRoundedRectangle(x + w * 0.10f, y + h * 0.34f, w * 0.32f, h * 0.32f, w * 0.05f);
            p.addRoundedRectangle(x + w * 0.58f, y + h * 0.34f, w * 0.32f, h * 0.32f, w * 0.05f);
            p.startNewSubPath(pt(0.46f, 0.50f));
            p.lineTo(pt(0.54f, 0.50f));
            p.startNewSubPath(pt(0.50f, 0.40f));
            p.lineTo(pt(0.50f, 0.60f));
            break;
        }

        case KantusIcon::muteTool: {
            // Speaker cone with a mute slash.
            p.startNewSubPath(pt(0.18f, 0.40f));
            p.lineTo(pt(0.34f, 0.40f));
            p.lineTo(pt(0.52f, 0.22f));
            p.lineTo(pt(0.52f, 0.78f));
            p.lineTo(pt(0.34f, 0.60f));
            p.lineTo(pt(0.18f, 0.60f));
            p.closeSubPath();
            p.startNewSubPath(pt(0.64f, 0.34f));
            p.lineTo(pt(0.86f, 0.66f));
            p.startNewSubPath(pt(0.86f, 0.34f));
            p.lineTo(pt(0.64f, 0.66f));
            break;
        }

        case KantusIcon::soloTool: {
            // Headphones: headband plus two ear cups.
            const float cx = x + w * 0.50f;
            const float cy = y + h * 0.58f;
            const float radius = w * 0.30f;
            p.addCentredArc(cx, cy, radius, radius, 0.0f, kPi * 1.08f, kPi * 1.92f, true);
            p.addRoundedRectangle(x + w * 0.14f, y + h * 0.54f, w * 0.16f, h * 0.26f, w * 0.05f);
            p.addRoundedRectangle(x + w * 0.70f, y + h * 0.54f, w * 0.16f, h * 0.26f, w * 0.05f);
            break;
        }

        case KantusIcon::fadeTool: {
            // Opposing fade curves crossing in the middle.
            p.startNewSubPath(pt(0.14f, 0.78f));
            p.cubicTo(pt(0.34f, 0.78f), pt(0.56f, 0.24f), pt(0.86f, 0.24f));
            p.startNewSubPath(pt(0.14f, 0.24f));
            p.cubicTo(pt(0.44f, 0.24f), pt(0.66f, 0.78f), pt(0.86f, 0.78f));
            break;
        }

        case KantusIcon::paperclip: {
            // Two nested rounded loops suggest a clip without text.
            p.startNewSubPath(pt(0.62f, 0.20f));
            p.cubicTo(pt(0.78f, 0.20f), pt(0.84f, 0.34f), pt(0.84f, 0.48f));
            p.cubicTo(pt(0.84f, 0.66f), pt(0.68f, 0.78f), pt(0.50f, 0.78f));
            p.cubicTo(pt(0.32f, 0.78f), pt(0.18f, 0.66f), pt(0.18f, 0.46f));
            p.lineTo(pt(0.18f, 0.32f));
            p.cubicTo(pt(0.18f, 0.22f), pt(0.28f, 0.16f), pt(0.38f, 0.18f));
            p.cubicTo(pt(0.50f, 0.20f), pt(0.56f, 0.30f), pt(0.56f, 0.42f));
            p.lineTo(pt(0.56f, 0.58f));
            p.cubicTo(pt(0.56f, 0.64f), pt(0.50f, 0.68f), pt(0.44f, 0.66f));
            p.cubicTo(pt(0.38f, 0.64f), pt(0.36f, 0.56f), pt(0.36f, 0.48f));
            p.lineTo(pt(0.36f, 0.38f));
            break;
        }

        case KantusIcon::lock: {
            // Padlock body and shackle.
            p.addRoundedRectangle(x + w * 0.24f, y + h * 0.44f, w * 0.52f, h * 0.40f, w * 0.08f);
            p.addCentredArc(x + w * 0.50f, y + h * 0.44f, w * 0.20f, h * 0.20f, 0.0f,
                            kPi * 0.0f, kPi, true);
            p.startNewSubPath(pt(0.50f, 0.58f));
            p.lineTo(pt(0.50f, 0.70f));
            break;
        }

        case KantusIcon::power: {
            // Classic IEC power ring + vertical stem at 12 o'clock
            const float cx = x + w * 0.50f;
            const float cy = y + h * 0.54f;
            const float rad = w * 0.34f;
            p.addCentredArc(cx, cy, rad, rad, 0.0f, kPi * 0.22f, kTwoPi - kPi * 0.22f, true);
            p.startNewSubPath(pt(0.50f, 0.14f));
            p.lineTo(pt(0.50f, 0.50f));
            break;
        }

        case KantusIcon::chevronDown: {
            p.startNewSubPath(pt(0.22f, 0.36f));
            p.lineTo(pt(0.50f, 0.66f));
            p.lineTo(pt(0.78f, 0.36f));
            break;
        }

        case KantusIcon::search: {
            p.addEllipse(x + w * 0.14f, y + h * 0.14f, w * 0.52f, h * 0.52f);
            p.startNewSubPath(pt(0.59f, 0.59f));
            p.lineTo(pt(0.86f, 0.86f));
            break;
        }

        case KantusIcon::plus: {
            p.startNewSubPath(pt(0.50f, 0.18f));
            p.lineTo(pt(0.50f, 0.82f));
            p.startNewSubPath(pt(0.18f, 0.50f));
            p.lineTo(pt(0.82f, 0.50f));
            break;
        }

        case KantusIcon::automation: {
            // Diagonal automation lane curve with two control nodes
            const float rNode = w * 0.10f;
            p.addEllipse(x + w * 0.14f, y + h * 0.66f, rNode * 2.0f, rNode * 2.0f);
            p.addEllipse(x + w * 0.66f, y + h * 0.14f, rNode * 2.0f, rNode * 2.0f);
            p.startNewSubPath(pt(0.31f, 0.69f));
            p.lineTo(pt(0.69f, 0.31f));
            break;
        }

        case KantusIcon::songLanes: {
            // Two section blocks above two track lines.
            p.addRoundedRectangle(x + w * 0.12f, y + h * 0.18f, w * 0.32f, h * 0.24f, w * 0.05f);
            p.addRoundedRectangle(x + w * 0.56f, y + h * 0.18f, w * 0.32f, h * 0.24f, w * 0.05f);
            for (const float yy : { 0.62f, 0.82f }) {
                p.startNewSubPath(pt(0.12f, yy));
                p.lineTo(pt(0.88f, yy));
            }
            break;
        }

        case KantusIcon::microphone: {
            // A capsule in its cradle on a short stand.
            p.addRoundedRectangle(x + w * 0.36f, y + h * 0.10f, w * 0.28f, h * 0.46f, w * 0.14f);
            p.startNewSubPath(pt(0.22f, 0.44f));
            p.cubicTo(pt(0.22f, 0.80f), pt(0.78f, 0.80f), pt(0.78f, 0.44f));
            p.startNewSubPath(pt(0.50f, 0.71f));
            p.lineTo(pt(0.50f, 0.90f));
            p.startNewSubPath(pt(0.34f, 0.90f));
            p.lineTo(pt(0.66f, 0.90f));
            break;
        }

        case KantusIcon::tuner: {
            // Tuning fork: two prongs merging into a stem and a base.
            p.startNewSubPath(pt(0.35f, 0.16f));
            p.lineTo(pt(0.35f, 0.48f));
            p.quadraticTo(pt(0.35f, 0.63f), pt(0.50f, 0.63f));
            p.quadraticTo(pt(0.65f, 0.63f), pt(0.65f, 0.48f));
            p.lineTo(pt(0.65f, 0.16f));
            p.startNewSubPath(pt(0.50f, 0.63f));
            p.lineTo(pt(0.50f, 0.82f));
            p.addEllipse(x + w * 0.42f, y + h * 0.80f, w * 0.16f, h * 0.16f);
            break;
        }

        case KantusIcon::duplicate: {
            // Two offset frames: the selected track and its copy.
            p.addRoundedRectangle(x + w * 0.14f, y + h * 0.14f, w * 0.50f, h * 0.50f,
                                  w * 0.08f, w * 0.08f);
            p.addRoundedRectangle(x + w * 0.34f, y + h * 0.34f, w * 0.52f, h * 0.52f,
                                  w * 0.08f, w * 0.08f);
            break;
        }

        case KantusIcon::komitesSpark: {
            // Four-point studio sparkle for live Magenta RealTime players.
            p.startNewSubPath(pt(0.50f, 0.08f));
            p.quadraticTo(pt(0.56f, 0.44f), pt(0.92f, 0.50f));
            p.quadraticTo(pt(0.56f, 0.56f), pt(0.50f, 0.92f));
            p.quadraticTo(pt(0.44f, 0.56f), pt(0.08f, 0.50f));
            p.quadraticTo(pt(0.44f, 0.44f), pt(0.50f, 0.08f));
            p.closeSubPath();
            break;
        }

        case KantusIcon::audioWaveform: {
            // Five symmetric vertical waveform bars for audio tracks.
            const float xs[5] = { 0.14f, 0.32f, 0.50f, 0.68f, 0.86f };
            const float hs[5] = { 0.22f, 0.50f, 0.78f, 0.44f, 0.24f };
            for (int i = 0; i < 5; ++i) {
                const float half = hs[i] * 0.5f;
                p.startNewSubPath(pt(xs[i], 0.50f - half));
                p.lineTo(pt(xs[i], 0.50f + half));
            }
            break;
        }

        case KantusIcon::people: {
            // Two players side by side: heads and shoulders, the second one half behind.
            p.addEllipse(x + w * 0.24f, y + h * 0.20f, w * 0.26f, h * 0.26f);
            p.startNewSubPath(pt(0.12f, 0.80f));
            p.cubicTo(pt(0.12f, 0.48f), pt(0.62f, 0.48f), pt(0.62f, 0.80f));
            p.startNewSubPath(pt(0.62f, 0.21f));
            p.cubicTo(pt(0.80f, 0.20f), pt(0.80f, 0.46f), pt(0.62f, 0.45f));
            p.startNewSubPath(pt(0.72f, 0.58f));
            p.cubicTo(pt(0.84f, 0.61f), pt(0.88f, 0.70f), pt(0.88f, 0.80f));
            break;
        }

        case KantusIcon::folder: {
            p.startNewSubPath(pt(0.14f, 0.78f));
            p.lineTo(pt(0.14f, 0.24f));
            p.lineTo(pt(0.40f, 0.24f));
            p.lineTo(pt(0.50f, 0.35f));
            p.lineTo(pt(0.86f, 0.35f));
            p.lineTo(pt(0.86f, 0.78f));
            p.closeSubPath();
            break;
        }

        case KantusIcon::busRouting: {
            // Two converging sends merging into a single bus arrow.
            p.startNewSubPath(pt(0.14f, 0.28f));
            p.lineTo(pt(0.38f, 0.28f));
            p.lineTo(pt(0.54f, 0.50f));
            p.startNewSubPath(pt(0.14f, 0.72f));
            p.lineTo(pt(0.38f, 0.72f));
            p.lineTo(pt(0.54f, 0.50f));
            p.lineTo(pt(0.86f, 0.50f));
            p.startNewSubPath(pt(0.71f, 0.33f));
            p.lineTo(pt(0.86f, 0.50f));
            p.lineTo(pt(0.71f, 0.67f));
            break;
        }
    }

    return p;
}

juce::Image createKantusAppIcon(int sizePx)
{
    const int side = std::max(static_cast<int>(norma::core::space::s16), sizePx);
    juce::Image img(juce::Image::ARGB, side, side, true);
    juce::Graphics g(img);

    const auto& t = norma::kantus::dark::theme;
    const auto& d = norma::kantus::dark::daw;

    const float fSide = static_cast<float>(side);
    const auto full = juce::Rectangle<float>(0.0f, 0.0f, fSide, fSide);
    const float inset = std::max(norma::core::border::width, fSide * 0.04f);
    const auto squircle = full.reduced(inset);
    const float cornerRadius = fSide * 0.22f;

    // Flat dark grey tile
    g.setColour(NormaLookAndFeel::colour(t.surface_chrome));
    g.fillRoundedRectangle(squircle, cornerRadius);

    // Crisp outer rim
    const float rimStroke = std::max(norma::core::border::width, fSide * 0.025f);
    g.setColour(NormaLookAndFeel::colour(t.line_edge).withAlpha(0.65f));
    g.drawRoundedRectangle(squircle.reduced(rimStroke * 0.5f), cornerRadius, rimStroke);

    // Geometric "K" + acoustic waveform monogram
    const float stemW = fSide * 0.13f;
    const float barR = fSide * 0.045f;

    // Left primary vertical stem of the K
    const auto stemRect = juce::Rectangle<float>(
        fSide * 0.25f, fSide * 0.22f, stemW, fSide * 0.56f);
    g.setColour(NormaLookAndFeel::colour(t.text_primary));
    g.fillRoundedRectangle(stemRect, barR);

    // The arms of the K are two of the inks, magenta for the AI and cyan for the user, and the
    // yellow dot is time.
    const float armStroke = std::max(norma::core::focus::width, fSide * 0.12f);
    const auto strokeArm = [&](float endY, std::uint32_t ink) {
        juce::Path arm;
        arm.startNewSubPath(fSide * 0.45f, fSide * 0.50f);
        arm.lineTo(fSide * 0.72f, endY);
        g.setColour(NormaLookAndFeel::colour(ink));
        g.strokePath(arm, juce::PathStrokeType(armStroke,
                                               juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
    };
    strokeArm(fSide * 0.76f, d.track_audio);
    strokeArm(fSide * 0.24f, d.track_player);

    const float dotD = fSide * 0.13f;
    g.setColour(NormaLookAndFeel::colour(d.cycle));
    g.fillEllipse(fSide * 0.75f - dotD * 0.5f, fSide * 0.50f - dotD * 0.5f, dotD, dotD);

    return img;
}

//==============================================================================
// VectorIconButton
//==============================================================================

VectorIconButton::VectorIconButton(const juce::String& name,
                                   KantusIcon initialIcon,
                                   const NormaLookAndFeel& lookAndFeel)
    : juce::Button(name),
      laf(lookAndFeel),
      icon(initialIcon),
      activeIcon(initialIcon)
{
    setWantsKeyboardFocus(true);
}

void VectorIconButton::setIcon(KantusIcon newIcon)
{
    if (icon != newIcon) {
        icon = newIcon;
        repaint();
    }
}

void VectorIconButton::setActiveIcon(KantusIcon newActiveIcon)
{
    activeIcon = newActiveIcon;
    hasDistinctActiveIcon = true;
    repaint();
}

void VectorIconButton::clearActiveIcon()
{
    hasDistinctActiveIcon = false;
    repaint();
}

void VectorIconButton::setSegmentPosition(SegmentPos pos)
{
    if (segmentPos != pos) {
        segmentPos = pos;
        repaint();
    }
}

void VectorIconButton::setActiveColors(std::uint32_t bgToken, std::uint32_t fgToken)
{
    activeBgToken = bgToken;
    activeFgToken = fgToken;
    activeBgSource = nullptr;
    activeFgSource = nullptr;
    hasCustomActiveColors = true;
    repaint();
}

void VectorIconButton::setActiveColorSources(ColourSource backgroundSource, ColourSource foregroundSource)
{
    activeBgSource = std::move(backgroundSource);
    activeFgSource = std::move(foregroundSource);
    hasCustomActiveColors = true;
    repaint();
}

std::uint32_t VectorIconButton::activeBackground(const norma::kantus::ThemeColors& theme) const
{
    if (activeBgSource)
        return activeBgSource(laf);

    return hasCustomActiveColors ? activeBgToken : theme.accent_fill;
}

std::uint32_t VectorIconButton::activeForeground(const norma::kantus::ThemeColors& theme) const
{
    if (activeFgSource)
        return activeFgSource(laf);

    return hasCustomActiveColors ? activeFgToken : theme.accent_onFill;
}

void VectorIconButton::setStrokeOnly(bool shouldStrokeOnly)
{
    strokeOnlyOverride = true;
    strokeOnlyValue = shouldStrokeOnly;
    repaint();
}

void VectorIconButton::setLabelText(const juce::String& newText)
{
    if (labelText != newText) {
        labelText = newText;
        repaint();
    }
}

void VectorIconButton::paintButton(juce::Graphics& g,
                                   bool shouldDrawButtonAsHighlighted,
                                   bool shouldDrawButtonAsDown)
{
    const auto& t = laf.theme();
    const bool toggled = getToggleState();
    const bool enabled = isEnabled();

    const float halfBorder = norma::core::border::width * 0.5f;
    auto bounds = getLocalBounds().toFloat();

    // Inset outer edges by half border for crisp 1px rendering; keep joined segment edges flush
    const float trimL = (segmentPos == SegmentPos::standalone || segmentPos == SegmentPos::left) ? halfBorder : 0.0f;
    const float trimR = (segmentPos == SegmentPos::standalone || segmentPos == SegmentPos::right) ? halfBorder : 0.0f;
    bounds = bounds.withTrimmedLeft(trimL).withTrimmedRight(trimR).reduced(0.0f, halfBorder);

    const auto shape = makeSegmentedPath(bounds, norma::core::radius::sm, segmentPos);

    const std::uint32_t bgToken = toggled ? activeBackground(t) : t.surface_raised;
    g.setColour(NormaLookAndFeel::colour(bgToken));
    g.fillPath(shape);

    if (shouldDrawButtonAsDown) {
        g.setColour(NormaLookAndFeel::colour(toggled ? bgToken : t.surface_sunken));
        g.fillPath(shape);
    } else if (shouldDrawButtonAsHighlighted) {
        g.setColour(NormaLookAndFeel::colour(t.state_selected));
        g.fillPath(shape);
    }

    // Border & inner segmented dividers
    // Quiet at rest like every other button: the fill carries the shape, only focus draws a line.
    if (hasKeyboardFocus(true)) {
        g.setColour(NormaLookAndFeel::colour(t.line_ring));
        g.strokePath(shape, juce::PathStrokeType(norma::core::focus::width));
    }

    if (segmentPos == SegmentPos::middle || segmentPos == SegmentPos::right) {
        g.setColour(NormaLookAndFeel::colour(t.line_divider));
        g.fillRect(bounds.getX(), bounds.getY() + norma::core::space::s2,
                   norma::core::border::width,
                   std::max(0.0f, bounds.getHeight() - norma::core::space::s4));
    }

    // Foreground color (icon + optional label)
    const std::uint32_t fgToken = !enabled
                                      ? t.text_disabled
                                      : (toggled
                                             ? activeForeground(t)
                                             : ((shouldDrawButtonAsHighlighted || shouldDrawButtonAsDown)
                                                    ? t.text_primary
                                                    : t.text_secondary));
    g.setColour(NormaLookAndFeel::colour(fgToken));

    const KantusIcon activeGlyph = (toggled && hasDistinctActiveIcon) ? activeIcon : icon;
    const bool renderFilled = strokeOnlyOverride ? !strokeOnlyValue : isKantusIconFilled(activeGlyph);

    const float strokeW = std::max(norma::core::border::width,
                                   norma::core::border::width + norma::core::focus::offset * 0.5f);

    if (labelText.isEmpty()) {
        const float maxDim = std::min(bounds.getWidth(), bounds.getHeight()) - norma::core::space::s8;
        const float iconSide = std::clamp(maxDim, norma::core::space::s8, norma::core::size::iconMd);
        const auto iconRect = juce::Rectangle<float>(bounds.getCentreX() - iconSide * 0.5f,
                                                     bounds.getCentreY() - iconSide * 0.5f,
                                                     iconSide,
                                                     iconSide);
        const auto iconPath = makeKantusIconPath(activeGlyph, iconRect);
        if (renderFilled)
            g.fillPath(iconPath);
        else
            g.strokePath(iconPath, juce::PathStrokeType(strokeW,
                                                        juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::rounded));
    } else {
        const auto font = laf.makeFont(norma::core::text::label);
        const float iconSide = std::min(norma::core::size::iconSm,
                                        std::max(norma::core::space::s8, bounds.getHeight() - norma::core::space::s8));
        const float textW = std::ceil(juce::GlyphArrangement::getStringWidth(font, labelText));
        const float gap = norma::core::space::s4;
        const float availW = std::max(0.0f, bounds.getWidth() - norma::core::space::s8);
        const float totalW = std::min(availW, iconSide + gap + textW);
        const float startX = bounds.getCentreX() - totalW * 0.5f;

        const auto iconRect = juce::Rectangle<float>(startX,
                                                     bounds.getCentreY() - iconSide * 0.5f,
                                                     iconSide,
                                                     iconSide);
        const auto iconPath = makeKantusIconPath(activeGlyph, iconRect);
        if (renderFilled)
            g.fillPath(iconPath);
        else
            g.strokePath(iconPath, juce::PathStrokeType(strokeW,
                                                        juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::rounded));

        const auto textRect = juce::Rectangle<float>(iconRect.getRight() + gap,
                                                     bounds.getY(),
                                                     std::max(0.0f, bounds.getRight() - norma::core::space::s4 - (iconRect.getRight() + gap)),
                                                     bounds.getHeight());
        g.setFont(font);
        g.drawFittedText(labelText, textRect.toNearestInt(), juce::Justification::centredLeft, 1);
    }
}

} // namespace kantus
