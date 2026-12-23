#include "engine/ChordLine.h"

#include "engine/ComposeEngine.h"
#include "engine/TempoGrid.h"

#include <algorithm>
#include <cmath>
#include <regex>

namespace kantus {

namespace {

const juce::String kNoChord { "N.C." };

/** What may follow the root. The chord reader itself takes anything, so "bass" would be a B. */
bool isChordEnding(juce::String text)
{
    if (const int slash = text.indexOfChar('/'); slash >= 0) {
        const auto bass = text.substring(slash + 1);
        if (bass.isEmpty() || bass.length() > 2 || ! juce::String("ABCDEFG").containsChar(bass[0])
            || (bass.length() == 2 && bass[1] != 'b' && bass[1] != '#'))
            return false;
        text = text.substring(0, slash);
    }

    static const juce::StringArray known { "maj", "min", "dim", "aug", "sus", "add", "alt", "omit", "no3", "no5", "mi", "ma", "m", "M",
                                           "o7", "+", "-", "#", "b", "(", ")", juce::String::fromUTF8("\xC2\xB0"),
                                           juce::String::fromUTF8("\xC3\xB8"), juce::String::fromUTF8("\xCE\x94") };
    while (text.isNotEmpty()) {
        if (juce::CharacterFunctions::isDigit(text[0])) {
            text = text.substring(1);
            continue;
        }

        const auto found = std::find_if(known.begin(), known.end(), [&text](const juce::String& part) { return text.startsWith(part); });
        if (found == known.end())
            return false;
        text = text.substring(found->length());
    }

    return true;
}

juce::StringArray wordsOf(const juce::String& text)
{
    auto words = juce::StringArray::fromTokens(text, " ,;\t", {});
    words.trim();
    words.removeEmptyStrings();
    return words;
}

/** The chords of one bar, or of a line without bar lines. "%" holds the one before. */
bool readChords(const juce::String& text, juce::StringArray& chords, const juce::String& before)
{
    bool major = false;

    for (const auto& word : wordsOf(text)) {
        const auto lower = word.toLowerCase();
        auto* last = chords.isEmpty() ? nullptr : &chords.getReference(chords.size() - 1);
        const bool afterRoot = last != nullptr && *last != kNoChord;

        // "A minor 7", "B flat", "C major seventh"
        if (last != nullptr && (lower == "and" || lower == "then"))
            continue;
        if (afterRoot && (lower == "minor" || lower == "min")) {
            *last << "m";
        } else if (afterRoot && (lower == "major" || lower == "maj")) {
            major = true;
            continue;
        } else if (afterRoot && lower == "flat") {
            *last << "b";
        } else if (afterRoot && lower == "sharp") {
            *last << "#";
        } else if (afterRoot && (lower == "seven" || lower == "seventh" || lower.containsOnly("0123456789"))) {
            *last << (major ? "maj" : "") << (lower.startsWith("seven") ? juce::String("7") : lower);
        } else if (word == "%") {
            const auto held = last != nullptr ? *last : before;
            if (held.isEmpty())
                return false;
            chords.add(held);
        } else if (const auto chord = ChordLine::asChord(word); chord.isNotEmpty()) {
            chords.add(chord);
        } else if (word.containsChar('-')) {
            // "C-Am-F-G"
            for (const auto& part : juce::StringArray::fromTokens(word, "-", {})) {
                const auto one = ChordLine::asChord(part);
                if (one.isEmpty())
                    return false;
                chords.add(one);
            }
        } else {
            return false;
        }

        major = false;
    }

    return true;
}

} // namespace

juce::String ChordLine::asChord(const juce::String& wordToRead)
{
    const auto word = wordToRead.trim().trimCharactersAtEnd(".,:");
    if (word.isEmpty())
        return {};
    if (juce::StringArray { "n.c", "nc" }.contains(word.toLowerCase()))
        return kNoChord;
    if (! juce::String("ABCDEFGabcdefg").containsChar(word[0]))
        return {};

    auto chord = word.substring(0, 1).toUpperCase() + word.substring(1);
    if (const int slash = chord.indexOfChar('/'); slash > 0 && slash + 1 < chord.length())
        chord = chord.substring(0, slash + 1) + chord.substring(slash + 1, slash + 2).toUpperCase() + chord.substring(slash + 2);

    const int accidental = chord.length() > 1 && (chord[1] == 'b' || chord[1] == '#') ? 1 : 0;
    return isChordEnding(chord.substring(1 + accidental)) && ComposeEngine::parseChordSymbol(chord).has_value() ? chord : juce::String();
}

std::optional<ChordLine> ChordLine::read(const juce::String& textToRead)
{
    auto text = textToRead.replaceCharacters("\r\n", " |").trim();

    int times = 1;
    static const std::regex repeats("(.*\\S)\\s+(?:x\\s*(\\d+)|(\\d+)\\s*x|(\\d+)\\s+times|(twice))", std::regex::icase);
    std::smatch match;
    if (const auto raw = text.toStdString(); std::regex_match(raw, match, repeats)) {
        text = juce::String(match[1].str());
        times = match[5].matched ? 2 : juce::String(match[2].str() + match[3].str() + match[4].str()).getIntValue();
    }
    if (times < 1 || times > 64)
        return {};

    ChordLine line;

    if (text.containsChar('|')) {
        auto parts = juce::StringArray::fromTokens(text, "|", {});
        while (! parts.isEmpty() && parts[parts.size() - 1].trim().isEmpty())
            parts.remove(parts.size() - 1);
        while (! parts.isEmpty() && parts[0].trim().isEmpty())
            parts.remove(0);

        for (const auto& part : parts) {
            const auto before = line.bars.empty() ? juce::String() : line.bars.back()[line.bars.back().size() - 1];
            juce::StringArray chords;
            if (! readChords(part, chords, before))
                return {};
            if (chords.isEmpty() && before.isEmpty())
                return {};
            if (chords.isEmpty())
                chords.add(before);
            line.bars.push_back(chords);
        }
    } else {
        juce::StringArray chords;
        if (! readChords(text, chords, {}))
            return {};
        for (const auto& chord : chords)
            line.bars.push_back({ chord });
    }

    if (line.bars.empty())
        return {};

    const auto once = line.bars;
    while (--times > 0)
        line.bars.insert(line.bars.end(), once.begin(), once.end());
    return line;
}

int ChordLine::getNumChords() const noexcept
{
    int count = 0;
    for (const auto& bar : bars)
        count += bar.size();
    return count;
}

juce::String ChordLine::toText() const
{
    juce::StringArray texts;
    bool severalInABar = false;
    for (const auto& bar : bars) {
        texts.add(bar.joinIntoString(" "));
        severalInABar = severalInABar || bar.size() > 1;
    }
    return texts.joinIntoString(severalInABar ? " | " : " ");
}

ChordLine ChordLine::filling(int numBars) const
{
    auto filled = *this;
    for (int i = getNumBars(); i < numBars && ! bars.empty(); ++i)
        filled.bars.push_back(bars[static_cast<std::size_t>(i % getNumBars())]);
    return filled;
}

std::vector<ChordController::ChordInfo> ChordLine::layOut(const te::Edit& edit, int firstBar) const
{
    std::vector<ChordController::ChordInfo> chords;

    for (int bar = 0; bar < getNumBars(); ++bar) {
        const auto& names = bars[static_cast<std::size_t>(bar)];
        const double start = tempoGrid::beatForBarNumber(edit.tempoSequence, firstBar + bar);
        const double length = tempoGrid::beatForBarNumber(edit.tempoSequence, firstBar + bar + 1) - start;

        // Whole beats while there are enough of them; the first chord takes what is left over.
        const double even = length / names.size();
        const double share = even >= 1.0 ? std::floor(even + 1.0e-6) : even;
        double beat = start;

        for (int i = 0; i < names.size(); ++i) {
            ChordController::ChordInfo chord;
            chord.name = names[i];
            chord.startBeat = beat;
            chord.lengthBeats = i == 0 ? length - share * (names.size() - 1) : share;
            beat += chord.lengthBeats;

            chords.push_back(chord);
        }
    }

    return chords;
}

bool ChordLine::write(te::Edit& edit, int firstBar, const juce::String& undoName) const
{
    const auto chords = layOut(edit, firstBar);
    return ! chords.empty()
           && ChordController::replaceChordsInRange(edit, chords, chords.front().startBeat,
                                                    chords.back().startBeat + chords.back().lengthBeats, undoName, true);
}

} // namespace kantus
