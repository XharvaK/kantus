#include "ui/ListEditorModel.h"

#include "engine/ControllerValue.h"

#include "engine/MarkerController.h"
#include "engine/TempoGrid.h"
#include "engine/TempoMapController.h"
#include "ui/NoteNames.h"
#include "ui/tokens/norma_core.hpp"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

// List column widths are multiples of the spacing token, kept near the widths the
// rows used before so titles and common values stay visible.
constexpr int kListColumnUnit = static_cast<int>(norma::core::space::s8);
constexpr int kRegionTrackColumnW = kListColumnUnit * 9;
constexpr int kRegionNameColumnW = kListColumnUnit * 14;
constexpr int kRegionPositionColumnW = kListColumnUnit * 8;
constexpr int kRegionLengthColumnW = kListColumnUnit * 6;
constexpr int kEventPositionColumnW = kListColumnUnit * 7;
constexpr int kEventStatusColumnW = kListColumnUnit * 6;
constexpr int kEventChannelColumnW = kListColumnUnit * 7;
constexpr int kEventNumberColumnW = kListColumnUnit * 7;
constexpr int kEventValueColumnW = kListColumnUnit * 5;
constexpr int kEventLengthColumnW = kListColumnUnit * 6;
constexpr int kMarkerNameColumnW = kListColumnUnit * 10;
constexpr int kMarkerPositionColumnW = kListColumnUnit * 9;
constexpr int kMarkerLengthColumnW = kListColumnUnit * 6;
constexpr int kMarkerTextColumnW = kListColumnUnit * 6;
constexpr int kMarkerKindColumnW = kListColumnUnit * 7;
constexpr int kMapPositionColumnW = kListColumnUnit * 15;
constexpr int kMapValueColumnW = kListColumnUnit * 15;

juce::String formatBeatPart(double inBar)
{
    const double clamped = std::max(0.0, inBar);
    int whole = static_cast<int>(std::floor(clamped));
    int fraction = static_cast<int>(std::lround((clamped - whole) * 100.0));

    if (fraction >= 100) {
        ++whole;
        fraction = 0;
    }

    juce::String text(whole);

    if (fraction > 0)
        text << "." << juce::String(fraction).paddedLeft('0', 2);

    return text;
}

juce::String shortControllerName(int type)
{
    switch (type) {
        case 1: return "Mod Wheel";
        case 7: return "Volume";
        case 10: return "Pan";
        case 11: return "Expression";
        case 64: return "Sustain";
        default:
            if (type >= 0 && type < 128)
                return "CC " + juce::String(type);

            return te::MidiControllerEvent::getControllerTypeName(type);
    }
}

} // namespace

juce::StringArray ListEditorModel::columnTitles(Tab tab, EventLevel level)
{
    switch (tab) {
        case Tab::events:
            if (level == EventLevel::regions)
                return { "Track", "Region", "Position", "Length" };
            return { "Bar", "Kind", "Channel", "Number", "Value", "Length" };
        case Tab::markers:
            return { "Name", "Position", "Length", "Text", "Kind" };
        case Tab::tempo:
            return { "Position", "Tempo" };
        case Tab::signature:
            return { "Position", "Signature" };
    }
    return {};
}

juce::String ListEditorModel::formatBarBeat(const te::Edit& edit, double beat)
{
    // Positions are shown in hundredths of a beat, so snap before choosing the
    // bar; otherwise the last thousandth before a bar line reads as "3.5" in a
    // three-beat bar.
    const double snapped = std::round(std::max(0.0, beat) * 100.0) / 100.0;
    const int bar = tempoGrid::barNumberForBeat(edit.tempoSequence, snapped);
    const double barStart = tempoGrid::barStartBeatForBeat(edit.tempoSequence, snapped);
    const double inBar = snapped - barStart + 1.0;

    return juce::String(bar) + "." + formatBeatPart(inBar);
}

bool ListEditorModel::parseBarBeat(const te::Edit& edit, const juce::String& text, double& beatOut)
{
    auto trimmed = text.trim().replaceCharacter(',', '.');
    if (trimmed.isEmpty())
        return false;

    const auto parts = juce::StringArray::fromTokens(trimmed, ".", "");
    if (parts.isEmpty() || parts.size() > 3)
        return false;

    for (const auto& part : parts)
        if (part.isEmpty() || !part.containsOnly("0123456789"))
            return false;

    const int bar = parts[0].getIntValue();
    const int beatInBar = parts.size() > 1 ? parts[1].getIntValue() : 1;
    const int fraction = parts.size() > 2 ? parts[2].getIntValue() : 0;

    if (bar < 1 || beatInBar < 1 || fraction < 0 || fraction > 99)
        return false;

    const double barStart = tempoGrid::beatForBarNumber(edit.tempoSequence, bar);
    const double nextBarStart = tempoGrid::beatForBarNumber(edit.tempoSequence, bar + 1);
    const int numerator = edit.tempoSequence
                              .getTimeSigAt(te::BeatPosition::fromBeats(barStart))
                              .numerator.get();

    if (beatInBar > std::max(1, numerator))
        return false;

    const double value = barStart + (beatInBar - 1) + fraction / 100.0;

    if (value < barStart - 1.0e-6 || value >= nextBarStart - 1.0e-6)
        return false;

    beatOut = std::max(0.0, value);
    return true;
}

juce::Array<int> ListEditorModel::columnWidths(Tab tab, EventLevel level)
{
    switch (tab) {
        case Tab::events:
            if (level == EventLevel::regions)
                return { kRegionTrackColumnW, kRegionNameColumnW,
                         kRegionPositionColumnW, kRegionLengthColumnW };
            return { kEventPositionColumnW, kEventStatusColumnW, kEventChannelColumnW,
                     kEventNumberColumnW, kEventValueColumnW, kEventLengthColumnW };
        case Tab::markers:
            return { kMarkerNameColumnW, kMarkerPositionColumnW,
                     kMarkerLengthColumnW, kMarkerTextColumnW, kMarkerKindColumnW };
        case Tab::tempo:
        case Tab::signature:
            return { kMapPositionColumnW, kMapValueColumnW };
    }
    return {};
}

juce::String ListEditorModel::formatLength(double beats)
{
    auto text = juce::String(std::max(0.0, beats), 2);

    if (text.containsChar('.'))
        text = text.trimCharactersAtEnd("0").trimCharactersAtEnd(".");

    return text;
}

int ListEditorModel::positionColumnId(Tab tab, EventLevel level)
{
    switch (tab) {
        case Tab::events: return level == EventLevel::regions ? 3 : 1;
        case Tab::markers: return 2;
        case Tab::tempo:
        case Tab::signature: return 1;
    }
    return 0;
}

juce::Array<int> ListEditorModel::editableColumns(ListEditorRow::Kind kind)
{
    switch (kind) {
        case ListEditorRow::Kind::region: return {};
        case ListEditorRow::Kind::note: return { 1, 4, 5, 6 };
        case ListEditorRow::Kind::controller: return { 1, 5 };
        case ListEditorRow::Kind::marker: return { 1, 2, 3 };
        case ListEditorRow::Kind::tempo:
        case ListEditorRow::Kind::signature: return { 1, 2 };
    }
    return {};
}

bool ListEditorModel::isPlainNumber(const juce::String& text)
{
    const auto trimmed = text.trim();
    return trimmed.containsAnyOf("0123456789")
           && trimmed.containsOnly("0123456789.")
           && trimmed.indexOfChar('.') == trimmed.lastIndexOfChar('.');
}

namespace {

int compareCellText(const juce::String& a, const juce::String& b)
{
    const auto x = a.trim();
    const auto y = b.trim();

    if (ListEditorModel::isPlainNumber(x) && ListEditorModel::isPlainNumber(y)) {
        const double dx = x.getDoubleValue();
        const double dy = y.getDoubleValue();
        return dx < dy ? -1 : (dy < dx ? 1 : 0);
    }

    return x.compareNatural(y, false);
}

} // namespace

void ListEditorModel::sortRows(std::vector<ListEditorRow>& rows, Tab tab, EventLevel level,
                               int columnId, bool forwards)
{
    if (columnId <= 0)
        return;

    const bool byPosition = columnId == positionColumnId(tab, level);
    const auto cell = static_cast<std::size_t>(columnId - 1);

    std::stable_sort(rows.begin(), rows.end(), [byPosition, cell, forwards](const ListEditorRow& a,
                                                                          const ListEditorRow& b) {
        int order = 0;

        if (byPosition)
            order = a.startBeat < b.startBeat ? -1 : (b.startBeat < a.startBeat ? 1 : 0);
        else if (cell < a.cells.size())
            order = compareCellText(a.cells[cell], b.cells[cell]);

        return forwards ? order < 0 : order > 0;
    });
}

bool ListEditorModel::isEditedText(const juce::String& originalText, const juce::String& editedText)
{
    return originalText.trim() != editedText.trim();
}

bool ListEditorModel::applyNoteLengthEdit(te::MidiNote& note,
                                          const juce::String& originalText,
                                          const juce::String& editedText,
                                          juce::UndoManager& um)
{
    if (!isEditedText(originalText, editedText))
        return false;

    const double length = juce::jmax(0.001, editedText.trim().getDoubleValue());
    note.setStartAndLength(note.getStartBeat(), te::BeatDuration::fromBeats(length), &um);
    return true;
}

juce::String ListEditorModel::noteName(int midiNote)
{
    return note_names::forMidiNote(midiNote);
}

te::MidiClip* ListEditorModel::findMidiClip(const juce::Array<te::Clip*>& clips)
{
    for (auto* clip : clips)
        if (auto* midi = dynamic_cast<te::MidiClip*>(clip))
            return midi;

    return nullptr;
}

double ListEditorModel::clipLocalBeat(const te::Edit& edit, const te::MidiClip& clip, double timelineBeat)
{
    const auto position = clip.getPosition();
    const double startBeat = edit.tempoSequence.toBeats(position.getStart()).inBeats();
    const double endBeat = edit.tempoSequence.toBeats(position.getEnd()).inBeats();
    const double length = std::max(0.0, endBeat - startBeat);

    return juce::jlimit(0.0, length, timelineBeat - startBeat);
}

std::vector<ListEditorRow> ListEditorModel::build(const te::Edit& edit, const Options& options)
{
    std::vector<ListEditorRow> rows;

    switch (options.tab) {
        case Tab::events: {
            if (options.level == EventLevel::regions) {
                for (auto* track : te::getAudioTracks(edit)) {
                    if (track == nullptr)
                        continue;

                    for (auto* clip : track->getClips()) {
                        if (clip == nullptr)
                            continue;

                        const auto position = clip->getPosition();
                        const double start = edit.tempoSequence.toBeats(position.getStart()).inBeats();
                        const double end = edit.tempoSequence.toBeats(position.getEnd()).inBeats();

                        ListEditorRow row;
                        row.kind = ListEditorRow::Kind::region;
                        row.startBeat = start;
                        row.endBeat = end;
                        row.clipId = clip->itemID;
                        auto regionName = clip->getName().trim();
                        if (regionName.isEmpty())
                            regionName = "Region without a name";

                        row.cells = { track->getName(), regionName,
                                      formatBarBeat(edit, start), formatLength(end - start) };
                        rows.push_back(std::move(row));
                    }
                }
            } else if (options.midiClip != nullptr) {
                auto& clip = *options.midiClip;
                const int channel = clip.getSequence().getMidiChannel().getChannelNumber();

                if (options.filter != EventFilter::controllers) {
                    for (auto* note : clip.getSequence().getNotes()) {
                        if (note == nullptr)
                            continue;

                        const double start = edit.tempoSequence
                                                 .toBeats(note->getEditStartTime(clip))
                                                 .inBeats();
                        const double end = edit.tempoSequence
                                               .toBeats(note->getEditEndTime(clip))
                                               .inBeats();
                        const double length = std::max(0.0, end - start);

                        ListEditorRow row;
                        row.kind = ListEditorRow::Kind::note;
                        row.startBeat = start;
                        row.endBeat = end;
                        row.note = note;
                        row.clipId = clip.itemID;
                        row.cells = { formatBarBeat(edit, start), "Note", juce::String(channel),
                                      noteName(note->getNoteNumber()) + " ("
                                          + juce::String(note->getNoteNumber()) + ")",
                                      juce::String(note->getVelocity()), formatLength(length) };
                        rows.push_back(std::move(row));
                    }
                }

                if (options.filter != EventFilter::notes) {
                    for (auto* controller : clip.getSequence().getControllerEvents()) {
                        if (controller == nullptr)
                            continue;

                        const double start = controller->getEditBeats(clip).inBeats();

                        ListEditorRow row;
                        row.kind = ListEditorRow::Kind::controller;
                        row.startBeat = start;
                        row.endBeat = start;
                        row.controller = controller;
                        row.clipId = clip.itemID;
                        row.cells = { formatBarBeat(edit, start),
                                      shortControllerName(controller->getType()),
                                      juce::String(channel),
                                      controller->getType() < 128 ? juce::String(controller->getType()) : juce::String(),
                                      juce::String(controller_value::toShown(*controller)), {} };
                        rows.push_back(std::move(row));
                    }
                }
            }
            break;
        }

        case Tab::markers: {
            for (const auto& marker : MarkerController::getMarkers(edit)) {
                ListEditorRow row;
                row.kind = ListEditorRow::Kind::marker;
                row.startBeat = marker.startBeat;
                row.endBeat = marker.startBeat + marker.lengthBeats;
                row.markerId = marker.markerId;
                const bool flag = marker.kind == MarkerController::Kind::flag;
                row.cells = { marker.name, formatBarBeat(edit, marker.startBeat),
                              flag ? juce::String() : formatLength(marker.lengthBeats), marker.text,
                              flag ? "Marker" : "Section" };
                rows.push_back(std::move(row));
            }
            break;
        }

        case Tab::tempo: {
            TempoMapController map(const_cast<te::Edit&>(edit));

            for (const auto& point : map.getTempoPoints()) {
                ListEditorRow row;
                row.kind = ListEditorRow::Kind::tempo;
                row.startBeat = point.startBeat;
                row.endBeat = point.startBeat;
                row.index = point.index;
                row.cells = { formatBarBeat(edit, point.startBeat),
                              juce::String(point.bpm, 3) + " BPM" };
                rows.push_back(std::move(row));
            }
            break;
        }

        case Tab::signature: {
            TempoMapController map(const_cast<te::Edit&>(edit));

            for (const auto& point : map.getSignaturePoints()) {
                ListEditorRow row;
                row.kind = ListEditorRow::Kind::signature;
                row.startBeat = point.startBeat;
                row.endBeat = point.startBeat;
                row.index = point.index;
                row.cells = { formatBarBeat(edit, point.startBeat),
                              juce::String(point.numerator) + "/" + juce::String(point.denominator) };
                rows.push_back(std::move(row));
            }
            break;
        }
    }

    std::stable_sort(rows.begin(), rows.end(), [](const auto& a, const auto& b) {
        return a.startBeat < b.startBeat;
    });

    return rows;
}

} // namespace kantus
