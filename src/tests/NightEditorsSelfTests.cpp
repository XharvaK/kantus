#include "tests/NightEditorsSelfTests.h"

#include "engine/AudioSession.h"
#include "engine/TempoMapController.h"
#include "ui/NormaLookAndFeel.h"
#include "ui/views/PianoRollComponent.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>
#include <memory>
#include <utility>

namespace kantus::tests {

namespace {

namespace te = tracktion;

constexpr double kBeatEpsilon = 1.0e-4;

bool nearBeat(double a, double b) noexcept
{
    return std::abs(a - b) <= kBeatEpsilon;
}

juce::MouseEvent makeMouseEvent(juce::Component& target, juce::Point<float> pos,
                                juce::ModifierKeys mods, int numberOfClicks = 1)
{
    const auto now = juce::Time::getCurrentTime();
    return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(), pos, mods, 1.0f,
                            0.0f, 0.0f, 0.0f, 0.0f, &target, &target, now, pos, now,
                            numberOfClicks, false);
}

juce::Image renderComponent(juce::Component& component)
{
    juce::Image image(juce::Image::ARGB, std::max(1, component.getWidth()),
                      std::max(1, component.getHeight()), true);
    juce::Graphics g(image);
    component.paintEntireComponent(g, false);
    return image;
}

class RollFixture {
public:
    RollFixture(AudioSession& session, int numerator = 4, int denominator = 4)
        : edit(te::Edit::createSingleTrackEdit(session.getEngine()))
    {
        if (numerator > 0 && denominator > 0
            && (numerator != 4 || denominator != 4)) {
            TempoMapController map(*edit);
            map.setSignatureAtIndex(0, numerator, denominator);
        }
        auto tracks = te::getAudioTracks(*edit);
        track = tracks.isEmpty() ? nullptr : tracks.getFirst();
        if (edit != nullptr)
            edit->getUndoManager().clearUndoHistory();
    }

    te::MidiClip* addClip(double startBeat, double lengthBeats)
    {
        if (track == nullptr)
            return nullptr;
        const auto start = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat));
        const auto end = edit->tempoSequence.toTime(te::BeatPosition::fromBeats(startBeat + lengthBeats));
        clipHolder = track->insertMIDIClip("Night Clip", { start, end }, nullptr);
        clip = clipHolder.get();
        return clip;
    }

    te::MidiNote* addNote(int pitch, double startBeat, double lengthBeats)
    {
        if (clip == nullptr || !clip->hasValidSequence())
            return nullptr;
        return clip->getSequence().addNote(pitch,
                                           te::BeatPosition::fromBeats(startBeat),
                                           te::BeatDuration::fromBeats(lengthBeats),
                                           100, 0, nullptr);
    }

    PianoRollComponent& makeRoll(int width = 900, int height = 520)
    {
        roll = std::make_unique<PianoRollComponent>(*edit, look);
        roll->setSize(width, height);
        roll->setTargetClip(clip);
        return *roll;
    }

    std::unique_ptr<te::Edit> edit;
    te::AudioTrack* track = nullptr;
    juce::ReferenceCountedObjectPtr<te::MidiClip> clipHolder;
    te::MidiClip* clip = nullptr;
    NormaLookAndFeel look;
    std::unique_ptr<PianoRollComponent> roll;
};

} // namespace

void runNightEditorsSelfTests(AudioSession& session,
                       const std::function<void(const juce::String&, bool)>& check)
{
    // U2-02: bar length follows the meter's numerator in engine beats.
    {
        struct Meter {
            int numerator;
            int denominator;
        };
        const Meter meters[] = { { 7, 8 }, { 6, 8 }, { 4, 4 } };
        bool lengthsOk = true;
        for (const auto& meter : meters) {
            RollFixture fx(session, meter.numerator, meter.denominator);
            fx.addClip(0.0, 8.0);
            auto& roll = fx.makeRoll();
            lengthsOk = lengthsOk
                        && nearBeat(roll.getBeatsPerBarForTest(),
                                    static_cast<double>(meter.numerator));
        }
        check("U2-02 piano roll bar length is 7 beats in 7/8, 6 in 6/8 and 4 in 4/4", lengthsOk);
    }
    {
        RollFixture fx(session, 7, 8);
        auto& roll = fx.makeRoll();
        const auto grid = roll.getGridBoundsForTest();
        const juce::Point<float> pos(static_cast<float>(grid.getCentreX()),
                                     static_cast<float>(grid.getCentreY()));
        roll.mouseDoubleClick(makeMouseEvent(roll, pos, {}, 2));
        auto* clip = roll.getTargetClip();
        check("U2-02 a new MIDI region in 7/8 is four bars (28 beats) long",
              clip != nullptr && nearBeat(clip->getLengthInBeats().inBeats(), 28.0));
    }
    {
        RollFixture fx(session, 7, 8);
        fx.addClip(0.0, 7.0);
        auto& roll = fx.makeRoll(1400, 520);
        const auto grid = roll.getGridBoundsForTest();
        const juce::Point<float> pos(roll.getBeatXForTest(14.2),
                                     static_cast<float>(grid.getCentreY()));
        roll.mouseDoubleClick(makeMouseEvent(roll, pos, {}, 2));
        auto* clip = roll.getTargetClip();
        check("U2-02 extending a 7/8 clip lands on the next full bar end",
              clip != nullptr && nearBeat(clip->getLengthInBeats().inBeats(), 21.0));
    }

    // U2-03: grid divisions are note values measured in the meter's beat.
    {
        RollFixture fx(session, 7, 8);
        fx.addClip(0.0, 8.0);
        auto& roll = fx.makeRoll();
        const bool sixteenth = nearBeat(roll.getGridBeatsForTest(), 0.5);
        roll.setGridOptionForTest(1);
        const bool quarter = nearBeat(roll.getGridBeatsForTest(), 2.0);
        roll.setGridOptionForTest(5);
        const bool eighthTriplet = nearBeat(roll.getGridBeatsForTest(), 2.0 / 3.0);
        check("U2-03 in 7/8 1/16 is 0.5 beats, 1/4 is 2 and 1/8T is 2/3",
              sixteenth && quarter && eighthTriplet);
    }
    {
        RollFixture fx(session, 4, 4);
        fx.addClip(0.0, 8.0);
        auto& roll = fx.makeRoll();
        bool ok = nearBeat(roll.getGridBeatsForTest(), 0.25);
        roll.setGridOptionForTest(1);
        ok = ok && nearBeat(roll.getGridBeatsForTest(), 1.0);
        roll.setGridOptionForTest(5);
        ok = ok && nearBeat(roll.getGridBeatsForTest(), 1.0 / 3.0);
        check("U2-03 in 4/4 grid divisions keep their quarter-note values", ok);
    }
    {
        RollFixture fx(session, 7, 8);
        fx.addClip(0.0, 8.0);
        auto* note = fx.addNote(60, 0.0, 1.0);
        auto& roll = fx.makeRoll();
        roll.selectAll();
        roll.keyPressed(juce::KeyPress(juce::KeyPress::rightKey));
        check("U2-03 arrow nudge in 7/8 moves a note by a 1/16 grid step (0.5 beats)",
              note != nullptr && nearBeat(note->getStartBeat().inBeats(), 0.5));
    }

    // U2-04: the editor covers MIDI 0..127 and opens scrolled to the clip notes.
    for (const int pitch : { 21, 96 }) {
        RollFixture fx(session, 4, 4);
        fx.addClip(0.0, 4.0);
        auto* note = fx.addNote(pitch, 0.0, 1.0);
        auto& roll = fx.makeRoll();
        const auto centre = roll.noteCentreForTest(*note);
        const bool inside = roll.getGridBoundsForTest().toFloat().contains(centre);
        roll.mouseDown(makeMouseEvent(roll, centre, {}));
        roll.mouseUp(makeMouseEvent(roll, centre, {}));
        check("U2-04 note at MIDI " + juce::String(pitch)
                  + " is visible and hit-testable after opening",
              inside && roll.isNoteSelectedForTest(*note));
    }
    {
        RollFixture fx(session, 4, 4);
        fx.addClip(0.0, 8.0);
        auto* high = fx.addNote(120, 0.0, 0.5);
        auto* mid = fx.addNote(108, 1.0, 0.5);
        auto* low = fx.addNote(96, 2.0, 0.5);
        auto& roll = fx.makeRoll();
        roll.selectAll();
        const bool pressed = roll.keyPressed(
            juce::KeyPress(juce::KeyPress::upKey, juce::ModifierKeys::shiftModifier, 0));
        check("U2-04 transposing a selection with 120 up by 12 moves every note by 7 and keeps intervals",
              pressed && high != nullptr && mid != nullptr && low != nullptr
                  && high->getNoteNumber() == 127
                  && mid->getNoteNumber() == 115
                  && low->getNoteNumber() == 103);
    }

    // U2-11: ruler and note grid bars come from absolute beats through the tempo map.
    {
        RollFixture baseFx(session, 4, 4);
        baseFx.addClip(0.0, 8.0);
        auto& baseRoll = baseFx.makeRoll();
        const auto baseImage = renderComponent(baseRoll);
        const auto baseRuler = baseRoll.getRulerBoundsForTest();
        const auto baseGrid = baseRoll.getGridBoundsForTest();
        const int rulerY = baseRuler.getY() + 2;
        const int gridY = baseGrid.getCentreY();
        const auto pixelAtBeat = [&baseImage, &baseRoll](double beat, int y) {
            return baseImage.getPixelAt(juce::roundToInt(baseRoll.getBeatXForTest(beat)), y);
        };
        const auto background = pixelAtBeat(1.0, rulerY);
        const auto baselineRulerBar = pixelAtBeat(4.0, rulerY);
        const auto baselineGridBar = pixelAtBeat(4.0, gridY);
        const auto baselineGridBeat = pixelAtBeat(1.0, gridY);

        RollFixture shiftedFx(session, 4, 4);
        shiftedFx.addClip(2.0, 8.0);
        auto& shiftedRoll = shiftedFx.makeRoll();
        const auto shiftedImage = renderComponent(shiftedRoll);
        const auto pixelAtShiftedBeat = [&shiftedImage, &shiftedRoll](double beat, int y) {
            return shiftedImage.getPixelAt(juce::roundToInt(shiftedRoll.getBeatXForTest(beat)), y);
        };

        const bool rulerOk = pixelAtShiftedBeat(0.0, rulerY) == background
                             && pixelAtShiftedBeat(2.0, rulerY) == baselineRulerBar
                             && pixelAtShiftedBeat(2.0, rulerY) != background;
        const bool gridOk = pixelAtShiftedBeat(0.0, gridY) == baselineGridBeat
                            && pixelAtShiftedBeat(2.0, gridY) == baselineGridBar
                            && pixelAtShiftedBeat(0.0, gridY) != baselineGridBar;
        check("U2-11 a 4/4 clip starting at beat 2 draws its first bar line at local beat 2",
              rulerOk);
        check("U2-11 note grid bar emphasis uses the same absolute bar lines",
              gridOk);
    }

    // U2-12: multi-note timing keeps its shape when clamped at beat 0.
    {
        RollFixture fx(session, 4, 4);
        fx.addClip(0.0, 8.0);
        auto* first = fx.addNote(60, 0.0, 1.0);
        auto* second = fx.addNote(60, 0.25, 1.0);
        auto* third = fx.addNote(60, 0.5, 1.0);
        auto& roll = fx.makeRoll();
        roll.selectAll();
        const auto clickPos = juce::Point<float>(roll.getBeatXForTest(1.0),
                                                 roll.noteCentreForTest(*third).y);
        const auto targetPos = juce::Point<float>(roll.getBeatXForTest(0.0), clickPos.y);
        roll.mouseDown(makeMouseEvent(roll, clickPos, {}));
        roll.mouseDrag(makeMouseEvent(roll, targetPos, {}));
        roll.mouseUp(makeMouseEvent(roll, targetPos, {}));
        check("U2-12 notes at 0, 0.25 and 0.5 dragged left by 1 beat keep their spacing",
              first != nullptr && second != nullptr && third != nullptr
                  && nearBeat(first->getStartBeat().inBeats(), 0.0)
                  && nearBeat(second->getStartBeat().inBeats(), 0.25)
                  && nearBeat(third->getStartBeat().inBeats(), 0.5));
    }
    {
        RollFixture fx(session, 4, 4);
        fx.addClip(0.0, 8.0);
        auto* first = fx.addNote(60, 0.0, 1.0);
        auto* second = fx.addNote(60, 0.25, 1.0);
        auto* third = fx.addNote(60, 0.5, 1.0);
        auto& roll = fx.makeRoll();
        roll.selectAll();
        for (int i = 0; i < 4; ++i)
            roll.keyPressed(juce::KeyPress(juce::KeyPress::leftKey));
        check("U2-12 nudging notes at 0, 0.25 and 0.5 left does not collapse them at beat 0",
              first != nullptr && second != nullptr && third != nullptr
                  && nearBeat(first->getStartBeat().inBeats(), 0.0)
                  && nearBeat(second->getStartBeat().inBeats(), 0.25)
                  && nearBeat(third->getStartBeat().inBeats(), 0.5));
    }

    // U2-14: a narrow playhead strip repaint only touches visible notes.
    {
        RollFixture fx(session, 4, 4);
        fx.addClip(0.0, 600.0);
        for (int i = 0; i < 5000; ++i)
            fx.addNote(48 + (i % 24), static_cast<double>(i) * 0.1, 0.05);
        auto& roll = fx.makeRoll(1200, 700);
        auto& transport = fx.edit->getTransport();
        transport.setPosition(fx.edit->tempoSequence.toTime(te::BeatPosition::fromBeats(2.0)));
        roll.runPlaybackTimerTickForTest();
        transport.setPosition(fx.edit->tempoSequence.toTime(te::BeatPosition::fromBeats(2.1)));
        roll.runPlaybackTimerTickForTest();
        const auto strip = roll.getPlayheadRepaintAreaForTest();
        bool painted = false;
        if (!strip.isEmpty()) {
            juce::Image image(juce::Image::ARGB, roll.getWidth(), roll.getHeight(), true);
            juce::Graphics g(image);
            g.reduceClipRegion(strip);
            roll.paintEntireComponent(g, false);
            painted = true;
        }
        const int touched = roll.getLastPaintNoteTouchCountForTest();
        check("U2-14 a playhead strip repaint over a 5000-note clip touches fewer than 200 notes",
              painted && touched > 0 && touched < 200);
    }
}

} // namespace kantus::tests
