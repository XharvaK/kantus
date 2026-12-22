#include "ui/craft/CraftCheck.h"

#include "engine/AudioSession.h"
#include "ui/MainComponent.h"
#include "ui/NormaLookAndFeel.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <set>

namespace kantus::craft {
namespace {

using Logger = std::function<void(const juce::String&)>;

constexpr int kDefaultWidthPx = 1440;
constexpr int kDefaultHeightPx = 900;
constexpr int kMinWidthPx = 1024;
constexpr int kMinHeightPx = 680;

constexpr int kHitTargetMinPx = 24;
constexpr int kShortButtonTextChars = 2;
constexpr double kLargeTextPx = 18.0;
constexpr double kNormalTextContrast = 4.5;
constexpr double kLargeTextContrast = 3.0;
constexpr int kClipTolerancePx = 1;
constexpr int kOverlapTolerancePx = 2;

constexpr int kDiffChannelTolerance = 8;
constexpr double kDefaultDiffThreshold = 0.001;
constexpr float kDimBrightness = 0.35f;

constexpr const char* kFail = "fail";
constexpr const char* kWarn = "warn";

// Keep in step with MainComponent::configureForScreenshotView and $AllViews in scripts/screenshot-matrix.ps1.
const std::vector<juce::String>& allViewNames()
{
    static const std::vector<juce::String> names {
        "arrange", "arrange34", "empty", "tempo", "cycle", "punch", "markers", "comments",
        "automation", "snapshots", "tools", "headers", "takes", "takes-expanded", "takes-menu",
        "region", "region-midi", "chords", "mixer", "eq", "pianoroll", "pianoroll-empty",
        "library", "library-v2", "library-empty", "smart-controls", "lists", "lists-regions", "lists-marker",
        "lists-tempo", "lists-signature", "palette", "ask", "ask-listening", "ask-next", "ask-working", "ask-answer", "ask-deletion", "ask-before", "customize", "controlbar-all",
        "lcd-beatstime", "lcd-beats", "lcd-time", "lcd-custom", "settings", "bounce", "history",
        "focus", "tooltip", "alert", "arrange-default", "input-meter", "composer", "new-tracks",
        "hum-to-band", "hum-fine-tune", "convert-audio", "convert-audio-notes", "studio-filter", "synth-editor", "komites", "komites-all-settings",
        "komites-frozen", "komites-states", "komites-pill", "komites-settings", "komites-jam"
    };
    return names;
}

//==============================================================================
// Component classification

bool isShowingForCheck(const juce::Component& c, const juce::Component& root)
{
    if (c.isShowing())
        return true;

    // The offscreen harness has no peer, so isShowing() is always false there.
    // Without a peer, count a component as showing when it and its parents up to
    // the walked root are visible. The root is never shown in the harness.
    if (c.getTopLevelComponent()->getPeer() != nullptr)
        return false;

    for (const auto* p = &c; p != nullptr && p != &root; p = p->getParentComponent())
        if (! p->isVisible())
            return false;

    return true;
}

bool isInteractive(const juce::Component& c)
{
    if (dynamic_cast<const juce::Button*>(&c) != nullptr
        || dynamic_cast<const juce::Slider*>(&c) != nullptr
        || dynamic_cast<const juce::ComboBox*>(&c) != nullptr
        || dynamic_cast<const juce::TextEditor*>(&c) != nullptr)
        return true;

    if (const auto* label = dynamic_cast<const juce::Label*>(&c))
        return label->isEditable();

    return false;
}

juce::String typeTag(const juce::Component& c)
{
    if (dynamic_cast<const juce::Button*>(&c) != nullptr)
        return "Button";
    if (dynamic_cast<const juce::Slider*>(&c) != nullptr)
        return "Slider";
    if (dynamic_cast<const juce::ComboBox*>(&c) != nullptr)
        return "ComboBox";
    if (dynamic_cast<const juce::TextEditor*>(&c) != nullptr)
        return "TextEditor";
    if (dynamic_cast<const juce::Label*>(&c) != nullptr)
        return "Label";
    return "Component";
}

juce::String visibleText(const juce::Component& c)
{
    if (const auto* button = dynamic_cast<const juce::Button*>(&c))
        return button->getButtonText();
    if (const auto* label = dynamic_cast<const juce::Label*>(&c))
        return label->getText();
    if (const auto* box = dynamic_cast<const juce::ComboBox*>(&c))
        return box->getText();
    if (const auto* editor = dynamic_cast<const juce::TextEditor*>(&c))
        return editor->getText();
    return {};
}

juce::String segmentFor(const juce::Component& c)
{
    if (c.getComponentID().isNotEmpty())
        return c.getComponentID();
    if (c.getName().isNotEmpty())
        return c.getName();
    if (c.getTitle().isNotEmpty())
        return c.getTitle();
    return typeTag(c);
}

juce::String pathFor(const juce::Component& c, const juce::Component& root)
{
    juce::StringArray parts;
    for (const auto* p = &c; p != nullptr && p != &root; p = p->getParentComponent())
        parts.insert(0, segmentFor(*p));
    return parts.joinIntoString("/");
}

juce::Rectangle<int> boundsIn(const juce::Component& root, const juce::Component& c)
{
    if (const auto* parent = c.getParentComponent())
        return root.getLocalArea(parent, c.getBounds());
    return c.getLocalBounds();
}

juce::String sizeText(const juce::Rectangle<int>& r)
{
    return juce::String(r.getWidth()) + " x " + juce::String(r.getHeight());
}

/** The alert fixture embeds one stock juce::AlertWindow. Its message label and OK button use
    the platform look and feel, not Norma, so the colour-id contrast rule and the icon
    tooltip rule do not describe it (plan 22 item 2H-B09). */
bool isInsideStockDialog(const juce::Component& c, const juce::Component& root)
{
    for (const auto* p = &c; p != nullptr && p != &root; p = p->getParentComponent())
        if (dynamic_cast<const juce::AlertWindow*>(p) != nullptr)
            return true;

    return false;
}

//==============================================================================
// Contrast helpers

double linearChannel(float value) noexcept
{
    const double c = value;
    return c <= 0.03928 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}

double relativeLuminance(juce::Colour c) noexcept
{
    return 0.2126 * linearChannel(c.getFloatRed())
           + 0.7152 * linearChannel(c.getFloatGreen())
           + 0.0722 * linearChannel(c.getFloatBlue());
}

// The colour the component fills itself with, taken from the colour id it paints with.
juce::Colour fillOf(const juce::Component& c)
{
    if (dynamic_cast<const juce::Label*>(&c) != nullptr)
        return c.findColour(juce::Label::backgroundColourId);
    if (const auto* button = dynamic_cast<const juce::TextButton*>(&c))
        return c.findColour(button->getToggleState() ? juce::TextButton::buttonOnColourId
                                                     : juce::TextButton::buttonColourId);
    return c.findColour(juce::ResizableWindow::backgroundColourId);
}

// Own fill when it is fully opaque, else the nearest opaque ancestor's fill, else the root fill.
juce::Colour backgroundBehind(const juce::Component& c, const juce::Component& root)
{
    for (const auto* p = &c; p != nullptr; p = p->getParentComponent()) {
        const auto fill = fillOf(*p);
        if (fill.getAlpha() == 255 && (p == &c || p->isOpaque()))
            return fill;
    }

    return fillOf(root).withAlpha(1.0f);
}

//==============================================================================
// Findings

detail::Finding makeFinding(const char* check,
                            const char* severity,
                            const juce::Component& c,
                            const juce::Component& root,
                            const juce::String& message)
{
    detail::Finding finding;
    finding.check = check;
    finding.severity = severity;
    finding.path = pathFor(c, root);
    finding.type = typeTag(c);
    finding.text = visibleText(c);
    finding.bounds = boundsIn(root, c);
    finding.message = message;
    return finding;
}

class TreeWalker {
public:
    TreeWalker(juce::Component& rootComponent, detail::TreeReport& reportToFill)
        : root(rootComponent), report(reportToFill) {}

    void run()
    {
        visitChildren(root);
        reportUnreachableFocus();
    }

private:
    void visitChildren(juce::Component& parent)
    {
        std::vector<juce::Component*> interactive;

        for (int i = 0; i < parent.getNumChildComponents(); ++i) {
            auto* child = parent.getChildComponent(i);
            if (child == nullptr || ! child->isVisible() || ! isShowingForCheck(*child, root))
                continue;

            ++report.checked;
            const bool sized = child->getWidth() > 0 && child->getHeight() > 0;

            if (sized) {
                checkHitTarget(*child);
                checkTextFit(*child);
                checkContrast(*child);
                checkTooltip(*child);
            }

            if (isInteractive(*child)) {
                checkClipped(*child, parent);
                interactive.push_back(child);
                if (sized && child->isEnabled() && child->getWantsKeyboardFocus())
                    focusCandidates.push_back(child);
            }

            visitChildren(*child);
        }

        checkOverlaps(interactive);
    }

    void checkHitTarget(juce::Component& c)
    {
        if (! isInteractive(c) || ! c.isEnabled())
            return;

        const auto bounds = c.getBounds();
        if (bounds.getWidth() >= kHitTargetMinPx && bounds.getHeight() >= kHitTargetMinPx)
            return;

        auto finding = makeFinding("hit-target", kFail, c, root,
                                   "Hit area is " + sizeText(bounds) + " px, below the "
                                       + juce::String(kHitTargetMinPx) + " px minimum.");
        finding.value = std::min(bounds.getWidth(), bounds.getHeight());
        finding.limit = kHitTargetMinPx;
        report.findings.push_back(finding);
    }

    void checkTextFit(juce::Component& c)
    {
        juce::String text;
        juce::Font font { juce::FontOptions() };
        double available = 0.0;

        if (auto* label = dynamic_cast<juce::Label*>(&c)) {
            text = label->getText();
            font = label->getFont();
            available = label->getWidth() - label->getBorderSize().getLeftAndRight();
            // A tall label wraps its text, so every line that fits gives the width again.
            const double lines = std::floor((label->getHeight() - label->getBorderSize().getTopAndBottom())
                                            / std::max(1.0f, font.getHeight()));
            available *= std::max(1.0, lines);
        } else if (auto* button = dynamic_cast<juce::TextButton*>(&c)) {
            text = button->getButtonText();
            font = c.getLookAndFeel().getTextButtonFont(*button, button->getHeight());
            // NormaLookAndFeel::drawButtonText insets the text by space s6 on each side.
            available = button->getWidth() - 2.0 * std::round(norma::core::space::s6);
        } else if (auto* toggle = dynamic_cast<juce::ToggleButton*>(&c)) {
            const auto* laf = dynamic_cast<NormaLookAndFeel*>(&c.getLookAndFeel());
            if (laf == nullptr)
                return;
            // NormaLookAndFeel::drawToggleButton starts the text after the box and a gap.
            text = toggle->getButtonText();
            font = laf->makeFont(norma::core::text::label);
            available = toggle->getWidth() - norma::core::space::s4 - norma::core::size::iconMd
                        - norma::core::space::s8;
        } else if (auto* box = dynamic_cast<juce::ComboBox*>(&c)) {
            text = box->getText();
            font = c.getLookAndFeel().getComboBoxFont(*box);
            // The arrow area takes one button height.
            available = box->getWidth() - box->getHeight();
        } else {
            return;
        }

        if (text.isEmpty())
            return;

        const double needed = juce::GlyphArrangement::getStringWidth(font, text);
        if (needed <= available)
            return;

        auto finding = makeFinding("text-fit", kFail, c, root,
                                   "Text needs " + juce::String(static_cast<int>(std::ceil(needed)))
                                       + " px but has " + juce::String(static_cast<int>(available))
                                       + " px.");
        finding.value = needed;
        finding.limit = available;
        report.findings.push_back(finding);
    }

    void checkContrast(juce::Component& c)
    {
        if (isInsideStockDialog(c, root))
            return;

        juce::Colour foreground;
        juce::Font font { juce::FontOptions() };

        if (auto* label = dynamic_cast<juce::Label*>(&c)) {
            if (label->getText().isEmpty())
                return;
            foreground = label->findColour(juce::Label::textColourId);
            font = label->getFont();
        } else if (auto* button = dynamic_cast<juce::TextButton*>(&c)) {
            // Disabled text is exempt from contrast rules.
            if (button->getButtonText().isEmpty() || ! button->isEnabled())
                return;
            foreground = button->findColour(button->getToggleState() ? juce::TextButton::textColourOnId
                                                                      : juce::TextButton::textColourOffId);
            font = c.getLookAndFeel().getTextButtonFont(*button, button->getHeight());
        } else {
            return;
        }

        const auto background = backgroundBehind(c, root);
        const auto effective = background.overlaidWith(foreground);
        const double ratio = detail::contrastRatio(effective, background);
        const double required = font.getHeight() < kLargeTextPx ? kNormalTextContrast : kLargeTextContrast;
        if (ratio + 1.0e-9 >= required)
            return;

        auto finding = makeFinding("contrast", kFail, c, root,
                                   "Text contrast is " + juce::String(ratio, 2) + ":1, needs "
                                       + juce::String(required, 1) + ":1.");
        finding.value = ratio;
        finding.limit = required;
        report.findings.push_back(finding);
    }

    void checkTooltip(juce::Component& c)
    {
        if (isInsideStockDialog(c, root))
            return;

        auto* button = dynamic_cast<juce::Button*>(&c);
        if (button == nullptr)
            return;
        if (button->getButtonText().trim().length() > kShortButtonTextChars)
            return;
        if (button->getTooltip().isNotEmpty())
            return;

        report.findings.push_back(makeFinding("tooltip", kFail, c, root,
                                              "Icon or letter button has no tooltip."));
    }

    void checkClipped(juce::Component& c, const juce::Component& parent)
    {
        const auto bounds = c.getBounds();
        if (bounds.getWidth() == 0 || bounds.getHeight() == 0) {
            report.findings.push_back(makeFinding("clipped", kFail, c, root,
                                                  "Zero width or height, so the layout has collapsed."));
            return;
        }

        const auto area = parent.getLocalBounds();
        const int overflow = std::max({ -bounds.getX(), -bounds.getY(),
                                        bounds.getRight() - area.getRight(),
                                        bounds.getBottom() - area.getBottom() });
        if (overflow <= kClipTolerancePx)
            return;

        auto finding = makeFinding("clipped", kFail, c, root,
                                   "Sticks out of its parent by " + juce::String(overflow) + " px.");
        finding.value = overflow;
        finding.limit = kClipTolerancePx;
        report.findings.push_back(finding);
    }

    void checkOverlaps(const std::vector<juce::Component*>& siblings)
    {
        for (size_t i = 0; i < siblings.size(); ++i) {
            for (size_t j = i + 1; j < siblings.size(); ++j) {
                const auto overlap = siblings[i]->getBounds().getIntersection(siblings[j]->getBounds());
                if (overlap.getWidth() <= kOverlapTolerancePx || overlap.getHeight() <= kOverlapTolerancePx)
                    continue;

                auto finding = makeFinding("overlap", kWarn, *siblings[i], root,
                                           "Overlaps " + pathFor(*siblings[j], root) + " by "
                                               + sizeText(overlap) + " px.");
                finding.value = std::min(overlap.getWidth(), overlap.getHeight());
                finding.limit = kOverlapTolerancePx;
                report.findings.push_back(finding);
            }
        }
    }

    void reportUnreachableFocus()
    {
        if (focusCandidates.empty())
            return;

        auto traverser = root.createKeyboardFocusTraverser();
        const auto reachable = traverser != nullptr ? traverser->getAllComponents(&root)
                                                    : std::vector<juce::Component*>{};
        for (auto* c : focusCandidates) {
            if (std::find(reachable.begin(), reachable.end(), c) != reachable.end())
                continue;

            report.findings.push_back(makeFinding("focus-reach", kWarn, *c, root,
                                                  "Wants keyboard focus, but Tab never reaches it."));
        }
    }

    juce::Component& root;
    detail::TreeReport& report;
    std::vector<juce::Component*> focusCandidates;
};

//==============================================================================
// Output

struct RunInfo {
    juce::String view;
    int width = 0;
    int height = 0;
    juce::String appearance;
};

juce::String toJsonLine(const juce::var& value)
{
    return juce::JSON::toString(value, true);
}

juce::var findingToVar(const detail::Finding& finding, const RunInfo& run)
{
    auto* object = new juce::DynamicObject();
    juce::var result(object);

    object->setProperty("check", finding.check);
    object->setProperty("severity", finding.severity);
    object->setProperty("view", run.view);
    object->setProperty("width", run.width);
    object->setProperty("height", run.height);
    object->setProperty("appearance", run.appearance);
    object->setProperty("path", finding.path);
    object->setProperty("type", finding.type);
    object->setProperty("text", finding.text);

    juce::Array<juce::var> bounds;
    bounds.add(finding.bounds.getX());
    bounds.add(finding.bounds.getY());
    bounds.add(finding.bounds.getWidth());
    bounds.add(finding.bounds.getHeight());
    object->setProperty("bounds", juce::var(bounds));

    object->setProperty("value", finding.value ? juce::var(*finding.value) : juce::var());
    object->setProperty("limit", finding.limit ? juce::var(*finding.limit) : juce::var());
    object->setProperty("message", finding.message);
    return result;
}

juce::var summaryToVar(const RunInfo& run, int fails, int warns, int checked)
{
    auto* object = new juce::DynamicObject();
    juce::var result(object);

    object->setProperty("summary", true);
    object->setProperty("view", run.view);
    object->setProperty("width", run.width);
    object->setProperty("height", run.height);
    object->setProperty("appearance", run.appearance);
    object->setProperty("fails", fails);
    object->setProperty("warns", warns);
    object->setProperty("checked", checked);
    return result;
}

//==============================================================================
// Options

struct Options {
    enum class Mode { none, list, check, diff };

    Mode mode = Mode::none;
    bool allViews = false;
    bool viewGiven = false;
    juce::String view = "arrange";
    std::vector<juce::String> views;
    int width = kDefaultWidthPx;
    int height = kDefaultHeightPx;
    juce::String appearance = "dark";
    juce::String out;
    double threshold = kDefaultDiffThreshold;
    juce::String diffOut;
    juce::StringArray positionals;
};

bool parseOptions(const juce::StringArray& args, Options& options, const Logger& log)
{
    bool sawCheck = false;
    bool sawDiff = false;
    bool sawList = false;

    for (int i = 0; i < args.size(); ++i) {
        const auto arg = args[i];

        if (arg == "--craft-check") {
            sawCheck = true;
            continue;
        }
        if (arg == "--craft-diff") {
            sawDiff = true;
            continue;
        }
        if (arg == "--list") {
            sawList = true;
            continue;
        }
        if (arg == "--all-views") {
            options.allViews = true;
            continue;
        }

        const bool takesValue = arg == "--view" || arg == "--width" || arg == "--height"
                                || arg == "--appearance" || arg == "--out" || arg == "--threshold"
                                || arg == "--diff-out";
        if (! takesValue) {
            if (arg.startsWith("--")) {
                log("Unknown option " + arg + ".");
                return false;
            }
            options.positionals.add(arg);
            continue;
        }

        if (i + 1 >= args.size()) {
            log("Missing value after " + arg + ".");
            return false;
        }
        const auto value = args[++i];

        if (arg == "--view") {
            options.view = value.trim();
            options.viewGiven = true;
        } else if (arg == "--width" || arg == "--height") {
            const int pixels = value.getIntValue();
            if (pixels <= 0) {
                log("Expected a positive number after " + arg + ".");
                return false;
            }
            (arg == "--width" ? options.width : options.height) = pixels;
        } else if (arg == "--appearance") {
            options.appearance = value.trim();
        } else if (arg == "--out") {
            options.out = value;
        } else if (arg == "--threshold") {
            const double ratio = value.getDoubleValue();
            if (ratio < 0.0 || ratio > 1.0) {
                log("Expected a ratio between 0 and 1 after --threshold.");
                return false;
            }
            options.threshold = ratio;
        } else if (arg == "--diff-out") {
            options.diffOut = value;
        }
    }

    if (sawDiff && sawCheck) {
        log("Choose --craft-check or --craft-diff, not both.");
        return false;
    }
    if (sawDiff) {
        options.mode = Options::Mode::diff;
        if (options.allViews || options.viewGiven || options.positionals.size() != 2) {
            log("Usage: --craft-diff BASELINE_DIR CURRENT_DIR [--threshold RATIO] [--diff-out DIR] [--out FILE]");
            return false;
        }
        if (options.out.isEmpty())
            options.out = "craft-diff.jsonl";
        return true;
    }
    if (! sawCheck) {
        log("Use --craft-check or --craft-diff.");
        return false;
    }
    if (! options.positionals.isEmpty()) {
        log("Unexpected argument " + options.positionals[0] + ".");
        return false;
    }
    if (sawList) {
        options.mode = Options::Mode::list;
        return true;
    }

    if (options.allViews && options.viewGiven) {
        log("Choose --view or --all-views, not both.");
        return false;
    }

    options.mode = Options::Mode::check;
    options.width = juce::jmax(kMinWidthPx, options.width);
    options.height = juce::jmax(kMinHeightPx, options.height);
    options.views = options.allViews ? allViewNames() : std::vector<juce::String> { options.view };
    if (options.out.isEmpty())
        options.out = "craft-check.jsonl";
    return true;
}

//==============================================================================
// Craft check run

int runCheckMode(const Options& options, const Logger& log)
{
    const auto appearance = kantus::appearanceFromName(options.appearance);
    const auto outFile = juce::File::getCurrentWorkingDirectory().getChildFile(options.out);

    juce::StringArray lines;
    int totalFails = 0;
    int totalWarns = 0;

    for (const auto& view : options.views) {
        // A fresh session per view, as the screenshot matrix runs one process per shot: panes and
        // other state that one fixture opens in the Edit must not carry over into the next view.
        auto session = std::make_unique<kantus::AudioSession>(false);
        // Same steps as MainComponent::renderToPng on the offscreen path, without writing a PNG.
        auto mainView = std::make_unique<kantus::MainComponent>(*session, appearance);
        mainView->configureForScreenshotView(view);
        mainView->setBounds(0, 0, options.width, options.height);
        mainView->resized();
        {
            juce::Image scratch(juce::Image::ARGB, options.width, options.height, true);
            juce::Graphics g(scratch);
            mainView->paintEntireComponent(g, false);
        }

        const RunInfo run { view, options.width, options.height, kantus::appearanceName(appearance) };
        const auto report = detail::checkComponentTree(*mainView);

        int fails = 0;
        int warns = 0;
        for (const auto& finding : report.findings) {
            lines.add(toJsonLine(findingToVar(finding, run)));
            if (finding.severity == kFail)
                ++fails;
            else
                ++warns;
        }
        lines.add(toJsonLine(summaryToVar(run, fails, warns, report.checked)));

        totalFails += fails;
        totalWarns += warns;
        log(view + ": " + juce::String(fails) + " fails, " + juce::String(warns) + " warns, "
            + juce::String(report.checked) + " components checked");

        mainView.reset();
        session.reset();
    }

    outFile.getParentDirectory().createDirectory();
    if (! outFile.replaceWithText(lines.joinIntoString("\n") + "\n")) {
        log("Could not write " + outFile.getFullPathName());
        return 2;
    }

    log("Craft check: " + juce::String(totalFails) + " fails, " + juce::String(totalWarns)
        + " warns. Wrote " + outFile.getFullPathName());
    return totalFails > 0 ? 1 : 0;
}

//==============================================================================
// Screenshot diff

juce::Colour dimmed(juce::Colour c) noexcept
{
    return juce::Colour::fromFloatRGBA(c.getFloatRed() * kDimBrightness,
                                       c.getFloatGreen() * kDimBrightness,
                                       c.getFloatBlue() * kDimBrightness,
                                       1.0f);
}

// Returns the share of pixels whose largest channel difference is above the tolerance.
// Different sizes count as fully changed. When diffImage is given, fills it with the
// current image at reduced brightness and changed pixels in magenta.
double compareImages(const juce::Image& baseline, const juce::Image& current, juce::Image* diffImage)
{
    const int width = current.getWidth();
    const int height = current.getHeight();
    const juce::Colour magenta = juce::Colour::fromRGB(255, 0, 255);

    if (diffImage != nullptr)
        *diffImage = juce::Image(juce::Image::ARGB, width, height, true);

    if (baseline.getWidth() != width || baseline.getHeight() != height) {
        if (diffImage != nullptr)
            for (int y = 0; y < height; ++y)
                for (int x = 0; x < width; ++x)
                    diffImage->setPixelAt(x, y, magenta);
        return 1.0;
    }

    const long long total = static_cast<long long>(width) * height;
    long long changed = 0;

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const auto a = baseline.getPixelAt(x, y);
            const auto b = current.getPixelAt(x, y);
            const int delta = std::max({ std::abs(a.getRed() - b.getRed()),
                                         std::abs(a.getGreen() - b.getGreen()),
                                         std::abs(a.getBlue() - b.getBlue()) });
            const bool isChanged = delta > kDiffChannelTolerance;
            if (isChanged)
                ++changed;
            if (diffImage != nullptr)
                diffImage->setPixelAt(x, y, isChanged ? magenta : dimmed(b));
        }
    }

    return total == 0 ? 0.0 : static_cast<double>(changed) / static_cast<double>(total);
}

bool writePng(const juce::Image& image, const juce::File& file)
{
    file.getParentDirectory().createDirectory();
    juce::FileOutputStream stream(file);
    if (! stream.openedOk())
        return false;

    stream.setPosition(0);
    stream.truncate();
    juce::PNGImageFormat png;
    return png.writeImageToStream(image, stream);
}

int runDiffMode(const Options& options, const Logger& log)
{
    const auto cwd = juce::File::getCurrentWorkingDirectory();
    const auto baselineDir = cwd.getChildFile(options.positionals[0]);
    const auto currentDir = cwd.getChildFile(options.positionals[1]);
    if (! baselineDir.isDirectory() || ! currentDir.isDirectory()) {
        log("Both arguments must be existing folders.");
        return 2;
    }

    const bool wantDiffImages = options.diffOut.isNotEmpty();
    const auto diffDir = cwd.getChildFile(options.diffOut);
    const auto outFile = cwd.getChildFile(options.out);

    std::set<juce::String> names;
    for (const auto& file : baselineDir.findChildFiles(juce::File::findFiles, false, "*.png"))
        names.insert(file.getFileName());
    for (const auto& file : currentDir.findChildFiles(juce::File::findFiles, false, "*.png"))
        names.insert(file.getFileName());

    juce::StringArray lines;
    for (const auto& name : names) {
        const auto basePath = baselineDir.getChildFile(name);
        const auto curPath = currentDir.getChildFile(name);

        juce::var ratio;
        juce::String status;

        if (! basePath.existsAsFile()) {
            status = "missing-baseline";
        } else if (! curPath.existsAsFile()) {
            status = "missing-current";
        } else {
            const auto baseImage = juce::ImageFileFormat::loadFrom(basePath);
            const auto curImage = juce::ImageFileFormat::loadFrom(curPath);
            const bool loaded = baseImage.isValid() && curImage.isValid();

            juce::Image diffImage;
            const double value = loaded ? compareImages(baseImage, curImage,
                                                        wantDiffImages ? &diffImage : nullptr)
                                        : 1.0;
            ratio = value;
            status = value > options.threshold ? "changed" : "same";

            if (status == "changed" && wantDiffImages) {
                if (! loaded)
                    diffImage = curImage;
                if (curImage.isValid() && ! writePng(diffImage, diffDir.getChildFile(name)))
                    log("Could not write " + diffDir.getChildFile(name).getFullPathName());
            }
        }

        auto* object = new juce::DynamicObject();
        juce::var line(object);
        object->setProperty("check", "screenshot-diff");
        object->setProperty("file", name);
        object->setProperty("ratio", ratio);
        object->setProperty("status", status);
        lines.add(toJsonLine(line));

        if (status != "same")
            log(status + ": " + name);
    }

    outFile.getParentDirectory().createDirectory();
    if (! outFile.replaceWithText(lines.joinIntoString("\n") + "\n")) {
        log("Could not write " + outFile.getFullPathName());
        return 2;
    }

    log("Screenshot diff: " + juce::String(names.size()) + " files. Wrote " + outFile.getFullPathName());
    return 0;
}

} // namespace

juce::StringArray listChecks()
{
    juce::StringArray lines;
    lines.add("hit-target: Enabled buttons, sliders, combo boxes, text editors and editable labels that are narrower or shorter than 24 px (fail).");
    lines.add("text-fit: Label, text button, tick box and combo box text wider than the space it is drawn in (fail).");
    lines.add("contrast: Label and enabled text button text below 4.5:1 against the background it sits on, or below 3:1 for text 18 px or larger (fail).");
    lines.add("tooltip: Buttons whose visible text is empty or two characters or fewer, with no tooltip (fail).");
    lines.add("focus-reach: Enabled interactive components that want keyboard focus but are not reached by Tab (warn).");
    lines.add("clipped: Interactive components with zero width or height, or that stick out of their parent by more than 1 px (fail).");
    lines.add("overlap: Interactive siblings whose bounds overlap by more than 2 px in both directions (warn).");
    lines.add("not-seen: Controls painted inside a component's paint() (track header letters, LCD fields, mixer strip zones, ruler strips), anything in popup menus, and backgrounds painted in paint() (contrast reads colour ids, not pixels). Disabled text is not contrast-checked.");
    return lines;
}

int runCraftCheckCommand(const juce::StringArray& args, const std::function<void(const juce::String&)>& log)
{
    Options options;
    if (! parseOptions(args, options, log))
        return 2;

    switch (options.mode) {
        case Options::Mode::list:
            for (const auto& line : listChecks())
                log(line);
            return 0;
        case Options::Mode::check:
            return runCheckMode(options, log);
        case Options::Mode::diff:
            return runDiffMode(options, log);
        case Options::Mode::none:
            break;
    }

    return 2;
}

namespace detail {

double contrastRatio(juce::Colour a, juce::Colour b) noexcept
{
    const double la = relativeLuminance(a);
    const double lb = relativeLuminance(b);
    return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

TreeReport checkComponentTree(juce::Component& root)
{
    TreeReport report;
    TreeWalker walker(root, report);
    walker.run();
    return report;
}

} // namespace detail

} // namespace kantus::craft
