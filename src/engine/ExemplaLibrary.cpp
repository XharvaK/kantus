#include "engine/ExemplaLibrary.h"
#include "engine/PatchLibrary.h"

#include <algorithm>
#include <cctype>
#include <map>

namespace kantus {

namespace {

juce::String normaliseKey(const juce::String& raw)
{
    return raw.trim().toLowerCase().retainCharacters("abcdefghijklmnopqrstuvwxyz0123456789");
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

bool parseSegmentIntoTrack(const juce::String& key,
                           const juce::String& tag,
                           const juce::String& barText,
                           ExemplaPatternTrack& outTrack,
                           int landing = 0)
{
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

struct ParsedPatternBlock
{
    ExemplaPattern primary;
    std::vector<ExemplaPattern> phraseBars;
    juce::StringArray roles;
};

void splitTrackSegments(const juce::String& rawLine,
                        juce::String& outKey,
                        juce::String& outTag,
                        juce::StringArray& outSegments)
{
    outKey.clear();
    outTag.clear();
    outSegments.clear();

    const int colon = rawLine.indexOfChar(':');
    if (colon <= 0)
        return;

    auto key = rawLine.substring(0, colon).trim();
    auto value = rawLine.substring(colon + 1).trim();
    if (key == "progression" || key == "roles" || ! value.containsChar('|'))
        return;
    if (! value.startsWithChar('|'))
        value = "|" + value;

    const int openBracket = key.indexOfChar('[');
    if (openBracket > 0) {
        const int closeBracket = key.indexOfChar(openBracket + 1, ']');
        if (closeBracket > openBracket + 1)
            outTag = key.substring(openBracket + 1, closeBracket).trim();
        key = key.substring(0, openBracket).trim();
    }

    outKey = key;
    outSegments.addTokens(value, "|", "");
    while (! outSegments.isEmpty() && outSegments[outSegments.size() - 1].trim().isEmpty())
        outSegments.remove(outSegments.size() - 1);
}

bool parsePatternTrackLine(const juce::String& line, ExemplaPatternTrack& outTrack)
{
    juce::String key, tag;
    juce::StringArray segments;
    splitTrackSegments(line, key, tag, segments);
    if (key.isEmpty() || segments.size() < 2)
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

    return parseSegmentIntoTrack(key, tag, segments[1], outTrack, landing);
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

std::vector<ParsedPatternBlock> parsePatternsFromMarkdown(const juce::String& markdown)
{
    std::vector<ParsedPatternBlock> patterns;
    juce::StringArray lines;
    lines.addLines(markdown);

    bool inBlock = false;
    ExemplaPattern current;
    juce::StringArray currentRoles;
    std::vector<juce::String> blockTrackLines;

    auto finishBlock = [&]() {
        inBlock = false;
        const bool isPhrasePart = (current.part == "verse8" || current.part == "chorus8");

        if (isPhrasePart && ! blockTrackLines.empty()) {
            struct RawRow { juce::String key; juce::String tag; juce::StringArray bars; };
            std::vector<RawRow> rows;
            int maxBars = 0;
            for (const auto& tl : blockTrackLines) {
                RawRow row;
                juce::StringArray segs;
                splitTrackSegments(tl, row.key, row.tag, segs);
                if (row.key.isEmpty() || segs.size() < 2)
                    continue;
                for (int bi = 1; bi < segs.size(); ++bi)
                    row.bars.add(segs[bi]);
                maxBars = juce::jmax(maxBars, row.bars.size());
                rows.push_back(std::move(row));
            }

            if (maxBars >= 2) {
                ParsedPatternBlock blk;
                blk.primary = current;
                blk.roles = currentRoles;
                blk.phraseBars.reserve(static_cast<std::size_t>(maxBars));

                for (int bi = 0; bi < maxBars; ++bi) {
                    ExemplaPattern barPat = current;
                    barPat.tracks.clear();
                    for (const auto& row : rows) {
                        if (bi >= row.bars.size())
                            continue;
                        ExemplaPatternTrack trk;
                        if (parseSegmentIntoTrack(row.key, row.tag, row.bars[bi], trk, 0))
                            barPat.tracks.push_back(std::move(trk));
                    }
                    if (! barPat.tracks.empty()) {
                        const auto& front = barPat.tracks.front();
                        barPat.totalSteps = static_cast<int>(front.isSymbolic() ? front.tokens.size()
                                                                                : front.steps.size());
                        blk.phraseBars.push_back(std::move(barPat));
                    }
                }
                if (! blk.phraseBars.empty()) {
                    blk.primary = blk.phraseBars.front();
                    patterns.push_back(std::move(blk));
                }
                return;
            }
        }

        if (! current.tracks.empty()) {
            const auto& front = current.tracks.front();
            current.totalSteps = static_cast<int>(front.isSymbolic() ? front.tokens.size()
                                                                     : front.steps.size());
            ParsedPatternBlock blk;
            blk.primary = std::move(current);
            blk.roles = std::move(currentRoles);
            patterns.push_back(std::move(blk));
        }
    };

    for (const auto& rawLine : lines) {
        auto trimmed = rawLine.trim();

        if (! inBlock) {
            if (trimmed.startsWith("```pattern")) {
                inBlock = true;
                current = ExemplaPattern {};
                currentRoles.clear();
                blockTrackLines.clear();
            }
            continue;
        }

        bool closesAfterLine = false;
        if (trimmed.startsWith("```")) {
            finishBlock();
            continue;
        }
        if (trimmed.endsWith("```")) {
            trimmed = trimmed.dropLastCharacters(3).trim();
            closesAfterLine = true;
        }

        if (! trimmed.isEmpty()) {
            ExemplaPatternTrack track;
            if (parsePatternTrackLine(trimmed, track)) {
                current.tracks.push_back(std::move(track));
                blockTrackLines.push_back(trimmed);
            } else {
                const int colon = trimmed.indexOfChar(':');
                if (colon > 0) {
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
                    } else if (key == "roles") {
                        juce::StringArray segs;
                        segs.addTokens(val, "|", "");
                        for (const auto& seg : segs) {
                            const auto r = seg.trim();
                            if (r.isNotEmpty())
                                currentRoles.add(r);
                        }
                    }
                }
            }
        }

        if (closesAfterLine)
            finishBlock();
    }

    return patterns;
}

void populateV2DefaultsFromGenre(ExemplaCard& card)
{
    const auto g = normaliseKey(card.genre);
    if (g == "jazz" || g == "blues") {
        card.v2.kickLockWeight = 0.25;
        card.v2.snareDuckWeight = 0.20;
        card.v2.voiceLeadingMode = "rootless_viterbi";
    } else if (g == "funk" || g == "metal" || g == "hiphop" || g == "electronic"
               || g == "discodance" || g == "afrobeat" || g == "african") {
        card.v2.kickLockWeight = 0.85;
        card.v2.snareDuckWeight = 0.45;
        if (g == "metal")
            card.v2.parallelPenalty = 0.0;
    } else if (g == "balladsongwriter" || g == "cinematic" || g == "gospel") {
        card.v2.kickLockWeight = 0.50;
        card.v2.snareDuckWeight = 0.30;
        card.v2.parallelPenalty = 0.25;
    } else {
        card.v2.kickLockWeight = 0.65;
        card.v2.snareDuckWeight = 0.35;
    }
}

void parseV2MetaFromCardVar(ExemplaCard& card, const juce::var& cardVar)
{
    populateV2DefaultsFromGenre(card);

    const auto v2Var = cardVar.getProperty("v2", juce::var());
    if (! v2Var.isObject())
        return;

    card.v2.present = true;
    card.v2.trackRole = v2Var.getProperty("track_role", card.v2.trackRole).toString();

    if (auto* tags = v2Var.getProperty("semantic_tags", juce::var()).getArray())
        for (const auto& t : *tags)
            card.v2.semanticTags.add(t.toString());

    auto readFloatArray = [](const juce::var& v, std::vector<double>& dst) {
        if (auto* arr = v.getArray()) {
            dst.clear();
            for (const auto& el : *arr)
                dst.push_back(static_cast<double>(el));
        }
    };

    readFloatArray(v2Var.getProperty("phase_warp_low_bpm", juce::var()), card.v2.phaseWarpLowBpm);
    readFloatArray(v2Var.getProperty("phase_warp_high_bpm", juce::var()), card.v2.phaseWarpHighBpm);
    if (v2Var.hasProperty("phase_warp_low_tempo"))
        card.v2.phaseWarpLowTempo = static_cast<double>(v2Var.getProperty("phase_warp_low_tempo", 100.0));
    if (v2Var.hasProperty("phase_warp_high_tempo"))
        card.v2.phaseWarpHighTempo = static_cast<double>(v2Var.getProperty("phase_warp_high_tempo", 200.0));
    if (v2Var.hasProperty("swing_straighten_slope"))
        card.v2.swingStraightenSlope = static_cast<double>(v2Var.getProperty("swing_straighten_slope", 0.0));
    if (v2Var.hasProperty("kick_lock_weight"))
        card.v2.kickLockWeight = static_cast<double>(v2Var.getProperty("kick_lock_weight", card.v2.kickLockWeight));
    if (v2Var.hasProperty("snare_duck_weight"))
        card.v2.snareDuckWeight = static_cast<double>(v2Var.getProperty("snare_duck_weight", card.v2.snareDuckWeight));
    if (v2Var.hasProperty("bass_clearance_semitones"))
        card.v2.bassClearanceSemitones = static_cast<int>(v2Var.getProperty("bass_clearance_semitones", 4));
    if (v2Var.hasProperty("parallel_penalty"))
        card.v2.parallelPenalty = static_cast<double>(v2Var.getProperty("parallel_penalty", card.v2.parallelPenalty));
    if (v2Var.hasProperty("voice_leading_mode"))
        card.v2.voiceLeadingMode = v2Var.getProperty("voice_leading_mode", card.v2.voiceLeadingMode).toString();
    if (v2Var.hasProperty("is_subdivision_warp"))
        card.v2.isSubdivisionWarp = static_cast<bool>(v2Var.getProperty("is_subdivision_warp", false));
    if (v2Var.hasProperty("pulse_beats"))
        card.v2.pulseBeats = static_cast<double>(v2Var.getProperty("pulse_beats", 1.0));
    if (v2Var.hasProperty("max_snare_jitter_ms"))
        card.v2.maxSnareJitterMs = static_cast<double>(v2Var.getProperty("max_snare_jitter_ms", 10.0));
    if (v2Var.hasProperty("usul"))
        card.v2.usul = v2Var.getProperty("usul", "").toString();

    const auto pocketVar = v2Var.getProperty("pocket_offset_ms", juce::var());
    if (pocketVar.isObject()) {
        card.v2.pocketLowMs = static_cast<double>(pocketVar.getProperty("low", 0.0));
        card.v2.pocketMidMs = static_cast<double>(pocketVar.getProperty("mid", 0.0));
        card.v2.pocketHighMs = static_cast<double>(pocketVar.getProperty("high", 0.0));
    }

    const auto jitterVar = v2Var.getProperty("micro_jitter_std_ms", juce::var());
    if (jitterVar.isObject()) {
        card.v2.jitterLowMs = static_cast<double>(jitterVar.getProperty("low", 4.0));
        card.v2.jitterMidMs = static_cast<double>(jitterVar.getProperty("mid", 3.0));
        card.v2.jitterHighMs = static_cast<double>(jitterVar.getProperty("high", 4.0));
    }
}

void attachPatternBlockToCard(ExemplaCard& card, const ParsedPatternBlock& blk)
{
    const auto& pat = blk.primary;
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
    } else if (pat.part == "verse8" && ! blk.phraseBars.empty()) {
        card.verse8Bars = blk.phraseBars;
        card.verse8Roles = blk.roles;
    } else if (pat.part == "chorus8" && ! blk.phraseBars.empty()) {
        card.chorus8Bars = blk.phraseBars;
        card.chorus8Roles = blk.roles;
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
    // One rule for every resource folder: KANTUS_RESOURCES, then next to the exe and its
    // parents, and the working directory last (PatchLibrary::resourcesRoot).
    const auto sharedRoot = PatchLibrary::resourcesRoot().getChildFile("exempla");
    if (sharedRoot.isDirectory() && sharedRoot.getChildFile("index.json").existsAsFile())
        return sharedRoot;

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

            parseV2MetaFromCardVar(card, cardVar);
            cards.push_back(std::move(card));
        }

        const auto figuresFile = folder.getChildFile("figures.md");
        if (figuresFile.existsAsFile()) {
            const auto blocks = parsePatternsFromMarkdown(figuresFile.loadFileAsString());
            for (const auto& blk : blocks) {
                const auto& pat = blk.primary;
                const bool knownPart = pat.part == "grooveA" || pat.part == "grooveB" || pat.part == "fill1Bar"
                                       || pat.part == "verseCell1" || pat.part == "verseCell2"
                                       || pat.part == "turnaround" || pat.part == "verse8" || pat.part == "chorus8";
                if (! knownPart)
                    continue;

                bool matched = false;
                for (std::size_t i = folderStart; i < cards.size(); ++i) {
                    if (pat.card.isNotEmpty() && cards[i].id == pat.card) {
                        attachPatternBlockToCard(cards[i], blk);
                        matched = true;
                        break;
                    }
                }
                if (! matched) {
                    for (std::size_t i = folderStart; i < cards.size(); ++i) {
                        if (cards[i].style == pat.style) {
                            attachPatternBlockToCard(cards[i], blk);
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
    if (cards.empty() || instrument.isEmpty() || styleQuery.isEmpty())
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
    if (t == "percussion") return "Percussion";
    if (t == "guitar") return "Guitar";
    if (t == "strings") return "Strings";
    if (t == "horns") return "Horns";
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
