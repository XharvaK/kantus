#pragma once

#include <tracktion_engine/tracktion_engine.h>

#include <array>
#include <vector>

namespace kantus {

namespace te = tracktion;

/** One row of the right-pane list, independent of the widget that draws it. */
struct ListEditorRow {
    enum class Kind { region, note, controller, marker, tempo, signature };

    Kind kind = Kind::region;
    std::array<juce::String, 6> cells;
    double startBeat = 0.0;
    double endBeat = 0.0;
    int index = -1;
    int markerId = -1;
    te::EditItemID clipId;
    te::MidiNote* note = nullptr;
    te::MidiControllerEvent* controller = nullptr;
};

/** Builds the Event, Marker, Tempo and Signature list rows for one Edit. */
class ListEditorModel final {
public:
    enum class Tab { events = 0, markers = 1, tempo = 2, signature = 3 };
    enum class EventLevel { regions, events };
    enum class EventFilter { all, notes, controllers };

    struct Options {
        Tab tab = Tab::events;
        EventLevel level = EventLevel::regions;
        EventFilter filter = EventFilter::all;
        te::MidiClip* midiClip = nullptr;
    };

    /** Column titles for the current tab and display level. */
    static juce::StringArray columnTitles(Tab tab, EventLevel level);

    /** Column widths for the current tab and display level, one per column title. */
    static juce::Array<int> columnWidths(Tab tab, EventLevel level);

    /** Rows sorted by position. The pointers in note/controller point into the
        edit and stay valid until the sequence is edited; rebuild after edits. */
    static std::vector<ListEditorRow> build(const te::Edit& edit, const Options& options);

    /** Bar and beat, for example "3.2" or "3.2.50" for a fractional beat. */
    static juce::String formatBarBeat(const te::Edit& edit, double beat);

    /** Parses "bar", "bar.beat" or "bar.beat.fraction" into a beat. */
    static bool parseBarBeat(const te::Edit& edit, const juce::String& text, double& beatOut);

    /** Note length in beats, trailing zeros trimmed. */
    static juce::String formatLength(double beats);

    /** One-based id of the Position column for the tab and display level, or 0 when there is none. */
    static int positionColumnId(Tab tab, EventLevel level);

    /** One-based ids of the columns a row kind can edit in place, in Tab order. */
    static juce::Array<int> editableColumns(ListEditorRow::Kind kind);

    /** Sorts rows by one column. Position sorts by beat; numbers sort by value and text sorts naturally.
        Equal rows keep their position order. Only the view changes, never the edit. */
    static void sortRows(std::vector<ListEditorRow>& rows, Tab tab, EventLevel level,
                         int columnId, bool forwards);

    /** True for a plain decimal such as "120", "0.5" or "120.000", with no sign. */
    static bool isPlainNumber(const juce::String& text);

    /** True when a dialog field's text differs from the text it was prefilled with. */
    static bool isEditedText(const juce::String& originalText, const juce::String& editedText);

    /** Writes an edited length to a note. Text that still matches the prefilled text changes nothing.
        Returns true when the note was changed. */
    static bool applyNoteLengthEdit(te::MidiNote& note,
                                    const juce::String& originalText,
                                    const juce::String& editedText,
                                    juce::UndoManager& um);

    /** "C3" style name for a MIDI note number. */
    static juce::String noteName(int midiNote);

    /** The first selected MIDI clip, or nullptr. */
    static te::MidiClip* findMidiClip(const juce::Array<te::Clip*>& clips);

    /** Clip-local beat for a timeline position, clamped into the clip. */
    static double clipLocalBeat(const te::Edit& edit, const te::MidiClip& clip, double timelineBeat);
};

} // namespace kantus
