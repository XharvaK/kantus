#include "engine/ExemplaLibrary.h"

#include <algorithm>
#include <cctype>
#include <map>

namespace kantus {

namespace {

juce::String normaliseKey(const juce::String& raw)
{
    return raw.trim().toLowerCase().retainCharacters("abcdefghijklmnopqrstuvwxyz0123456789");
}

bool containsTurkish(const juce::String& text)
{
    return text.containsIgnoreCase("turkish");
}

std::pair<int, int> parseMeterPair(const juce::String& text)
{
    const auto trimmed = text.trim();
    const int slash = trimmed.indexOfChar('/');
    if (slash <= 0)
        return { 4, 4 };

    const int num = trimmed.substring(0, slash).trim().getIntValue();
    // Handle compound meters like "3/4+2/4" gracefully by using the first meter pair.
    const auto tail = trimmed.substring(slash + 1).trim();
    int den = 0;
    for (int i = 0; i < tail.length(); ++i) {
        if (tail[i] >= '0' && tail[i] <= '9')
            den = den * 10 + (tail[i] - '0');
        else
            break;
    }

    return { juce::jmax(1, num), juce::jmax(1, den) };
}

double stepBeatsForGrid(const juce::String& grid)
{
    const auto g = grid.trim().toLowerCase();
    if (g == "8th")
        return 0.5;
    if (g == "16th-triplet")
        return 1.0 / 6.0;
    return 0.25;
}

bool parsePatternTrackLine(const juce::String& line, ExemplaPatternTrack& outTrack)
{
    const int colon = line.indexOfChar(':');
    if (colon <= 0)
        return false;

    auto key = line.substring(0, colon).trim();
    const auto value = line.substring(colon + 1).trim();

    if (! value.startsWithChar('|') || key == "progression" || key == "roles")
        return false;

    juce::String tag;
    const int openBracket = key.indexOfChar('[');
    if (openBracket > 0) {
        const int closeBracket = key.indexOfChar(openBracket + 1, ']');
        if (closeBracket > openBracket + 1)
            tag = key.substring(openBracket + 1, closeBracket).trim();
        key = key.substring(0, openBracket).trim();
    }

    // Split on '|' and extract bar 1 (and optional trailing landing cell on fill1Bar).
    juce::StringArray segments;
    segments.addTokens(value, "|", "");
    if (segments.size() < 2)
        return false;

    const auto barText = segments[1];
    bool numericOnly = true;
    for (int i = 0; i < barText.length(); ++i) {
        const auto ch = barText[i];
        if (ch == ' ' || ch == '\t' || ch == '\'' || ch == '.')
            continue;
        if (ch >= '1' && ch <= '9')
            continue;
        numericOnly = false;
        break;
    }

    if (key.endsWith("Vel") || numericOnly) {
        std::vector<int> steps;
        steps.reserve(static_cast<std::size_t>(barText.length()));

        for (int i = 0; i < barText.length(); ++i) {
            const auto ch = barText[i];
            if (ch == ' ' || ch == '\t' || ch == '\'')
                continue;
            if (ch == '.') {
                steps.push_back(0);
            } else if (ch >= '1' && ch <= '9') {
                steps.push_back(static_cast<int>(ch - '0'));
            }
        }

        if (steps.empty())
            return false;

        int landing = 0;
        if (segments.size() >= 3) {
            const auto tail = segments[2].trim();
            if (tail.length() >= 1 && tail.length() <= 3 && ! tail.containsChar('\'')) {
                for (int i = 0; i < tail.length(); ++i) {
                    if (tail[i] >= '1' && tail[i] <= '9') {
                        landing = static_cast<int>(tail[i] - '0');
                        break;
                    }
                }
            }
        }

        outTrack.piece = key;
        outTrack.tag = tag;
        outTrack.steps = std::move(steps);
        outTrack.landingLevel = landing;
        return true;
    }

    juce::String cleaned = barText.replaceCharacter('\'', ' ');
    juce::StringArray rawTokens;
    rawTokens.addTokens(cleaned, " \t", "");
    rawTokens.removeEmptyStrings();
    if (rawTokens.isEmpty())
        return false;

    outTrack.piece = key;
    outTrack.tag = tag;
    outTrack.tokens.reserve(static_cast<std::size_t>(rawTokens.size()));
    for (const auto& tok : rawTokens)
        outTrack.tokens.push_back(tok.trim());
    return ! outTrack.tokens.empty();
}

void parseRegisterRange(const juce::String& text, int& outLow, int& outHigh)
{
    const int dots = text.indexOf("..");
    if (dots <= 0)
        return;

    const auto left = text.substring(0, dots).retainCharacters("0123456789");
    const auto right = text.substring(dots + 2).retainCharacters("0123456789");
    if (left.isEmpty() || right.isEmpty())
        return;

    const int lo = left.getIntValue();
    const int hi = right.getIntValue();
    if (lo > 0 && hi >= lo) {
        outLow = lo;
        outHigh = hi;
    }
}

std::vector<ExemplaPattern> parsePatternsFromMarkdown(const juce::String& markdown)
{
    std::vector<ExemplaPattern> patterns;
    juce::StringArray lines;
    lines.addLines(markdown);

    bool inBlock = false;
    ExemplaPattern current;

    for (const auto& rawLine : lines) {
        const auto trimmed = rawLine.trim();

        if (! inBlock) {
            if (trimmed.startsWith("```pattern")) {
                inBlock = true;
                current = ExemplaPattern {};
            }
            continue;
        }

        if (trimmed.startsWith("```")) {
            inBlock = false;
            if (! current.tracks.empty()) {
                const auto& front = current.tracks.front();
                current.totalSteps = static_cast<int>(front.isSymbolic() ? front.tokens.size()
                                                                         : front.steps.size());
                patterns.push_back(std::move(current));
            }
            continue;
        }

        if (trimmed.isEmpty())
            continue;

        ExemplaPatternTrack track;
        if (parsePatternTrackLine(trimmed, track)) {
            current.tracks.push_back(std::move(track));
            continue;
        }

        const int colon = trimmed.indexOfChar(':');
        if (colon <= 0)
            continue;

        const auto key = trimmed.substring(0, colon).trim();
        const auto val = trimmed.substring(colon + 1).trim();

        if (key == "style") current.style = val;
        else if (key == "card") current.card = val;
        else if (key == "genre") current.genre = val;
        else if (key == "part") current.part = val;
        else if (key == "meter") {
            current.meter = val;
            const auto pair = parseMeterPair(val);
            current.meterNumerator = pair.first;
            current.meterDenominator = pair.second;
        } else if (key == "grouping") current.grouping = val;
        else if (key == "grid") {
            current.grid = val;
            current.stepBeats = stepBeatsForGrid(val);
        } else if (key == "register") {
            parseRegisterRange(val, current.registerLow, current.registerHigh);
        }
    }

    return patterns;
}

void attachPatternToCard(ExemplaCard& card, const ExemplaPattern& pat)
{
    if (pat.part == "grooveA") {
        card.grooveA = pat;
        card.hasGrooveA = true;
    } else if (pat.part == "grooveB") {
        card.grooveB = pat;
        card.hasGrooveB = true;
    } else if (pat.part == "fill1Bar") {
        card.fill1Bar = pat;
        card.hasFill1Bar = true;
    } else if (pat.part == "verseCell1") {
        card.verseCell1 = pat;
        card.hasVerseCell1 = true;
        if (pat.registerLow > 0 && pat.registerHigh >= pat.registerLow) {
            card.registerLow = pat.registerLow;
            card.registerHigh = pat.registerHigh;
        }
    } else if (pat.part == "verseCell2") {
        card.verseCell2 = pat;
        card.hasVerseCell2 = true;
    } else if (pat.part == "turnaround") {
        card.turnaround = pat;
        card.hasTurnaround = true;
    }
}

} // namespace

const ExemplaLibrary& ExemplaLibrary::shared()
{
    static const ExemplaLibrary instance = [] {
        ExemplaLibrary lib;
        const auto dir = locateExemplaDirectory();
        if (dir.isDirectory())
            lib.loadFromDirectory(dir);
        return lib;
    }();
    return instance;
}

juce::File ExemplaLibrary::locateExemplaDirectory()
{
    const auto cwdCandidate = juce::File::getCurrentWorkingDirectory().getChildFile("resources/exempla");
    if (cwdCandidate.isDirectory() && cwdCandidate.getChildFile("index.json").existsAsFile())
        return cwdCandidate;

    auto dir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
    while (dir.exists() && ! dir.isRoot()) {
        const auto candidate = dir.getChildFile("resources/exempla");
        if (candidate.isDirectory() && candidate.getChildFile("index.json").existsAsFile())
            return candidate;
        dir = dir.getParentDirectory();
    }

    return {};
}

bool ExemplaLibrary::loadFromDirectory(const juce::File& rootDir)
{
    loaded = false;
    cards.clear();

    const auto indexFile = rootDir.getChildFile("index.json");
    if (! indexFile.existsAsFile())
        return false;

    const auto indexVar = juce::JSON::parse(indexFile);
    const auto* entries = indexVar.getArray();
    if (entries == nullptr)
        return false;

    for (const auto& entry : *entries) {
        if (entry.getProperty("status", "").toString() != "done")
            continue;

        const auto genre = entry.getProperty("genre", "").toString();
        const auto instrument = entry.getProperty("instrument", "").toString();
        const auto relPath = entry.getProperty("path", "").toString();

        if (containsTurkish(genre) || containsTurkish(relPath))
            continue;

        const auto folder = rootDir.getChildFile(relPath);
        const auto playbookFile = folder.getChildFile("playbook.json");
        if (! playbookFile.existsAsFile())
            continue;

        const auto playbookVar = juce::JSON::parse(playbookFile);
        const auto* cardArray = playbookVar.getArray();
        if (cardArray == nullptr)
            continue;

        const std::size_t folderStart = cards.size();
        for (const auto& cardVar : *cardArray) {
            ExemplaCard card;
            card.id = cardVar.getProperty("id", "").toString();
            card.genre = cardVar.getProperty("genre", genre).toString();
            card.instrument = cardVar.getProperty("instrument", instrument).toString();
            card.style = cardVar.getProperty("style", "").toString();
            card.appId = cardVar.getProperty("app_id", "").toString();
            card.feel = cardVar.getProperty("feel", "straight").toString();
            card.swingText = cardVar.getProperty("swing", "").toString();
            card.skeleton = cardVar.getProperty("skeleton", "").toString();
            card.dynamics = cardVar.getProperty("dynamics", "").toString();
            card.sections = cardVar.getProperty("sections", juce::var());

            if (containsTurkish(card.id) || containsTurkish(card.style))
                continue;

            if (auto* aliases = cardVar.getProperty("also_called", juce::var()).getArray())
                for (const auto& alias : *aliases)
                    card.alsoCalled.add(alias.toString());

            if (auto* tempoArr = cardVar.getProperty("tempo_bpm", juce::var()).getArray();
                tempoArr != nullptr && tempoArr->size() >= 2) {
                card.tempoMin = static_cast<int>((*tempoArr)[0]);
                card.tempoMax = static_cast<int>((*tempoArr)[1]);
            }

            if (auto* meterArr = cardVar.getProperty("meters", juce::var()).getArray()) {
                for (const auto& m : *meterArr) {
                    const auto meterStr = m.getProperty("meter", "").toString();
                    if (meterStr.isNotEmpty())
                        card.meters.push_back(parseMeterPair(meterStr));
                }
            }

            cards.push_back(std::move(card));
        }

        const auto figuresFile = folder.getChildFile("figures.md");
        if (figuresFile.existsAsFile()) {
            const auto patterns = parsePatternsFromMarkdown(figuresFile.loadFileAsString());
            for (const auto& pat : patterns) {
                const bool knownPart = pat.part == "grooveA" || pat.part == "grooveB" || pat.part == "fill1Bar"
                                       || pat.part == "verseCell1" || pat.part == "verseCell2"
                                       || pat.part == "turnaround";
                if (! knownPart)
                    continue;

                bool matched = false;
                for (std::size_t i = folderStart; i < cards.size(); ++i) {
                    if (pat.card.isNotEmpty() && cards[i].id == pat.card) {
                        attachPatternToCard(cards[i], pat);
                        matched = true;
                        break;
                    }
                }
                if (! matched) {
                    for (std::size_t i = folderStart; i < cards.size(); ++i) {
                        if (cards[i].style == pat.style) {
                            attachPatternToCard(cards[i], pat);
                            break;
                        }
                    }
                }
            }
        }
    }

    loaded = ! cards.empty();
    return loaded;
}

int ExemplaLibrary::cardCount(const juce::String& instrument) const noexcept
{
    if (instrument.isEmpty())
        return static_cast<int>(cards.size());

    int count = 0;
    for (const auto& card : cards)
        if (card.instrument.equalsIgnoreCase(instrument))
            ++count;
    return count;
}

const ExemplaCard* ExemplaLibrary::findStyle(const juce::String& instrument,
                                             const juce::String& styleQuery,
                                             int meterNumerator,
                                             int meterDenominator) const
{
    if (cards.empty() || instrument.isEmpty() || styleQuery.isEmpty() || containsTurkish(styleQuery))
        return nullptr;

    const auto qTrimmed = styleQuery.trim();
    const auto qNorm = normaliseKey(styleQuery);
    if (qNorm.isEmpty())
        return nullptr;

    auto matchesInst = [&instrument](const ExemplaCard& c) {
        return c.instrument.equalsIgnoreCase(instrument);
    };

    // 1. Exact card id (e.g. "Balkan/Bass/kopanitsa").
    for (const auto& card : cards)
        if (matchesInst(card) && card.id.equalsIgnoreCase(qTrimmed))
            return &card;

    // 2. Normalised style name (e.g. "doomMetal" -> "doommetal" matches "doom-metal").
    for (const auto& card : cards)
        if (matchesInst(card) && normaliseKey(card.style) == qNorm)
            return &card;

    // 3. Normalised also_called aliases.
    for (const auto& card : cards) {
        if (! matchesInst(card))
            continue;
        for (const auto& alias : card.alsoCalled)
            if (normaliseKey(alias) == qNorm)
                return &card;
    }

    // 4. Normalised genre name (e.g. "balkan", "celtic", "nordic", "germanic"), meter-aware.
    const ExemplaCard* firstGenreMatch = nullptr;
    for (const auto& card : cards) {
        if (! matchesInst(card) || normaliseKey(card.genre) != qNorm)
            continue;
        if (firstGenreMatch == nullptr)
            firstGenreMatch = &card;

        if (meterNumerator > 0 && meterDenominator > 0) {
            for (const auto& m : card.meters)
                if (m.first == meterNumerator && m.second == meterDenominator)
                    return &card;
        }
    }

    if (firstGenreMatch != nullptr)
        return firstGenreMatch;

    // 5. Normalised app_id match as final fallback.
    for (const auto& card : cards)
        if (matchesInst(card) && card.appId.isNotEmpty() && normaliseKey(card.appId) == qNorm)
            return &card;

    return nullptr;
}

const ExemplaCard* ExemplaLibrary::findDrumStyle(const juce::String& styleQuery,
                                                 int meterNumerator,
                                                 int meterDenominator) const
{
    return findStyle("Drums", styleQuery, meterNumerator, meterDenominator);
}

bool ExemplaLibrary::hasStyle(const juce::String& instrument, const juce::String& styleQuery) const
{
    return findStyle(instrument, styleQuery) != nullptr;
}

juce::String ExemplaLibrary::instrumentForPlayerType(const juce::String& playerType)
{
    const auto t = playerType.trim().toLowerCase();
    if (t == "drummer") return "Drums";
    if (t == "bass") return "Bass";
    if (t == "keys" || t == "keyboard") return "Keys";
    if (t == "synth") return "Synth";
    return {};
}

bool ExemplaLibrary::hasDrumStyle(const juce::String& styleQuery) const
{
    return findDrumStyle(styleQuery) != nullptr;
}

juce::StringArray ExemplaLibrary::drumGenres() const
{
    juce::StringArray genres;
    for (const auto& card : cards)
        if (card.instrument.equalsIgnoreCase("Drums") && ! genres.contains(card.genre))
            genres.add(card.genre);
    return genres;
}

juce::var ExemplaLibrary::describeCatalog(const juce::String& instrument) const
{
    std::map<juce::String, juce::StringArray> byGenre;
    int total = 0;

    for (const auto& card : cards) {
        if (instrument.isNotEmpty() && ! card.instrument.equalsIgnoreCase(instrument))
            continue;
        ++total;
        byGenre[card.genre].add(card.style);
    }

    juce::Array<juce::var> genreList;
    for (const auto& [genre, styles] : byGenre) {
        auto* gObj = new juce::DynamicObject();
        gObj->setProperty("genre", genre);
        gObj->setProperty("count", styles.size());
        juce::Array<juce::var> styleArr;
        for (const auto& s : styles)
            styleArr.add(s);
        gObj->setProperty("styles", juce::var(styleArr));
        genreList.add(juce::var(gObj));
    }

    auto* root = new juce::DynamicObject();
    root->setProperty("count", total);
    root->setProperty("genres", juce::var(genreList));
    return juce::var(root);
}

} // namespace kantus
