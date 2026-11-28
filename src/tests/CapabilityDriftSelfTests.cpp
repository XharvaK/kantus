#include "tests/CapabilityDriftSelfTests.h"

#include "engine/CommandService.h"
#include "engine/McpToolCatalog.h"
#include "engine/PlayerController.h"

#include <algorithm>
#include <vector>

namespace kantus::tests {

namespace {

constexpr auto kCapabilityFolder = "resources/capabilities";

/** Finds resources/capabilities from the working directory first, then by walking up from the executable. */
juce::File findCapabilityFolder()
{
    const auto fromWorkingDirectory = juce::File::getCurrentWorkingDirectory().getChildFile(kCapabilityFolder);
    if (fromWorkingDirectory.isDirectory())
        return fromWorkingDirectory;

    auto dir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
    while (dir.exists() && ! dir.isRoot()) {
        const auto candidate = dir.getChildFile(kCapabilityFolder);
        if (candidate.isDirectory())
            return candidate;
        dir = dir.getParentDirectory();
    }

    return {};
}

bool isAsciiLetter(juce::juce_wchar c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
bool isAsciiDigit(juce::juce_wchar c) { return c >= '0' && c <= '9'; }
bool isAsciiAlnum(juce::juce_wchar c) { return isAsciiLetter(c) || isAsciiDigit(c); }
bool isNameChar(juce::juce_wchar c) { return isAsciiAlnum(c) || c == '_' || c == '.'; }

/** A plain identifier such as complexity or pushPull. Dotted names are not bare words. */
bool isBareWord(const juce::String& text)
{
    if (text.isEmpty() || ! isAsciiLetter(text[0]))
        return false;

    for (int i = 1; i < text.length(); ++i)
        if (! isAsciiAlnum(text[i]) && text[i] != '_')
            return false;

    return true;
}

struct BacktickSpan {
    juce::String text;
    int after = 0; // index just past the closing backtick
};

std::vector<BacktickSpan> backtickSpans(const juce::String& line)
{
    std::vector<BacktickSpan> spans;
    int open = line.indexOfChar('`');

    while (open >= 0) {
        const int close = line.indexOfChar(open + 1, '`');
        if (close < 0)
            break;

        spans.push_back({ line.substring(open + 1, close), close + 1 });
        open = line.indexOfChar(close + 1, '`');
    }

    return spans;
}

/** Dotted names in a span that start with a command namespace. "player.*" is not a name. */
juce::StringArray commandTokensIn(const juce::String& spanText)
{
    static const char* const roots[] = { "player.", "band.", "chord.", "tempo.", "library." };
    juce::StringArray tokens;
    const int n = spanText.length();
    int i = 0;

    while (i < n) {
        if (! isNameChar(spanText[i])) {
            ++i;
            continue;
        }

        int end = i;
        while (end < n && isNameChar(spanText[end]))
            ++end;

        const auto run = spanText.substring(i, end);
        i = end;

        const auto bare = run.startsWith("kantus.") ? run.substring(7) : run;
        bool namespaced = false;
        for (const auto* root : roots)
            namespaced = namespaced || bare.startsWith(root);

        if (namespaced && ! run.endsWith(".") && ! run.contains(".."))
            tokens.addIfNotAlreadyThere(run);
    }

    return tokens;
}

/** Command ids from the MCP catalog and from every CommandService spec. */
juce::StringArray knownCommandIds()
{
    juce::StringArray ids;

    for (const auto& tool : mcp::toolDefinitions())
        for (const auto& op : tool.ops)
            ids.addIfNotAlreadyThere(op);

    for (const auto& spec : CommandService::specs())
        ids.addIfNotAlreadyThere(spec.id);

    return ids;
}

/** Recipe keys any Session Player type accepts, plus the fields player.jam reads from its request. */
juce::StringArray knownParamKeys()
{
    juce::StringArray keys;

    for (const auto& type : PlayerController::playerTypes()) {
        const auto described = PlayerController::describeParams(type);
        auto* object = described.getDynamicObject();
        auto* list = object != nullptr ? object->getProperty("params").getArray() : nullptr;
        if (list == nullptr)
            continue;

        for (const auto& entry : *list)
            if (auto* entryObject = entry.getDynamicObject())
                keys.addIfNotAlreadyThere(entryObject->getProperty("name").toString());
    }

    for (const auto& spec : CommandService::specs()) {
        if (spec.id != "player.jam")
            continue;

        if (auto* schema = spec.argumentSchema.getDynamicObject())
            if (auto* properties = schema->getProperty("properties").getDynamicObject())
                for (const auto& p : properties->getProperties())
                    keys.addIfNotAlreadyThere(p.name.toString());
    }

    // SessionPlayerJam reads startBeat, which the player.jam schema does not list.
    keys.addIfNotAlreadyThere("startBeat");
    return keys;
}

/** Text of a list item without its marker. Returns the input when it is not a list item. */
juce::String stripListMarker(const juce::String& trimmed)
{
    if (trimmed.startsWith("- ") || trimmed.startsWith("* ") || trimmed.startsWith("+ "))
        return trimmed.substring(2).trimStart();

    int digits = 0;
    while (digits < trimmed.length() && isAsciiDigit(trimmed[digits]))
        ++digits;

    if (digits > 0 && digits + 1 < trimmed.length()
        && (trimmed[digits] == '.' || trimmed[digits] == ')') && trimmed[digits + 1] == ' ')
        return trimmed.substring(digits + 2).trimStart();

    return trimmed;
}

/** Removes backticked spans, so a command name such as plugin.listParams cannot make a label look like a parameter list. */
juce::String withoutBackticks(const juce::String& text)
{
    juce::String out;
    bool inside = false;

    for (int i = 0; i < text.length(); ++i) {
        if (text[i] == '`')
            inside = ! inside;
        else if (! inside)
            out += text.substring(i, i + 1);
    }

    return out;
}

/** The text of a leading bold label such as "**Musical Steering:**", or empty when there is none. */
juce::String boldLabelOf(const juce::String& trimmed)
{
    const auto text = stripListMarker(trimmed);
    if (! text.startsWith("**"))
        return {};

    const int end = text.indexOf(2, "**");
    return end < 0 ? juce::String() : text.substring(2, end);
}

bool mentionsParams(const juce::String& text)
{
    const auto lower = text.toLowerCase();
    return lower.contains("parameters") || lower.contains("params");
}

/** A line that names NEW as a word is a planned command that does not exist yet, so it is skipped. */
bool hasNewWord(const juce::String& line)
{
    int at = line.indexOf("NEW");

    while (at >= 0) {
        const bool startsWord = at == 0 || ! isAsciiAlnum(line[at - 1]);
        const bool endsWord = at + 3 >= line.length() || ! isAsciiAlnum(line[at + 3]);
        if (startsWord && endsWord)
            return true;

        at = line.indexOf(at + 1, "NEW");
    }

    return false;
}

/** Unknown command tokens and unknown parameter names in one capability file, in order of appearance. */
juce::StringArray unknownTokensIn(const juce::String& text,
                                  const juce::StringArray& commands,
                                  const juce::StringArray& paramKeys)
{
    juce::StringArray unknown;
    bool inParamList = false;

    for (const auto& rawLine : juce::StringArray::fromLines(text)) {
        const auto& line = rawLine;
        const auto trimmed = line.trim();

        // Section state: a heading or a bold label opens or closes a parameter list. List items keep it open.
        if (trimmed.startsWithChar('#')) {
            inParamList = mentionsParams(withoutBackticks(trimmed.trimCharactersAtStart("#").trim()));
        } else if (const auto label = boldLabelOf(trimmed); label.isNotEmpty()) {
            inParamList = mentionsParams(withoutBackticks(label));
        } else if (trimmed.isNotEmpty() && stripListMarker(trimmed) == trimmed) {
            inParamList = false;
        }

        if (trimmed.isEmpty() || hasNewWord(line))
            continue;

        const auto spans = backtickSpans(line);

        for (const auto& span : spans)
            for (const auto& token : commandTokensIn(span.text)) {
                const auto bare = token.startsWith("kantus.") ? token.substring(7) : token;
                if (! commands.contains(token) && ! commands.contains(bare))
                    unknown.addIfNotAlreadyThere(token);
            }

        if (inParamList) {
            for (const auto& span : spans)
                if (isBareWord(span.text) && ! paramKeys.contains(span.text))
                    unknown.addIfNotAlreadyThere(span.text);

            for (int at = line.indexOf("name:"); at >= 0; at = line.indexOf(at + 5, "name:")) {
                int start = at + 5;
                while (start < line.length() && line[start] == ' ')
                    ++start;
                if (start < line.length() && line[start] == '`')
                    ++start;

                int end = start;
                while (end < line.length() && isNameChar(line[end]))
                    ++end;

                const auto value = line.substring(start, end);
                if (value.isNotEmpty() && ! paramKeys.contains(value))
                    unknown.addIfNotAlreadyThere(value);
            }
        }

        // Inline lists after player.setParam or player.setParams, such as: `player.setParams` (`complexity`, `intensity`).
        for (const auto& span : spans) {
            if (span.text != "player.setParam" && span.text != "player.setParams")
                continue;

            const auto rest = line.substring(span.after).trimStart();
            if (! rest.startsWithChar('('))
                continue;

            const int close = rest.indexOfChar(')');
            if (close < 0)
                continue;

            for (const auto& inner : backtickSpans(rest.substring(1, close)))
                if (isBareWord(inner.text) && ! paramKeys.contains(inner.text))
                    unknown.addIfNotAlreadyThere(inner.text);
        }
    }

    return unknown;
}

} // namespace

void runCapabilityDriftSelfTests (const CheckFn& check)
{
    const auto folder = findCapabilityFolder();
    if (! folder.isDirectory()) {
        check("Capability drift: resources/capabilities folder not found from the working directory or the executable", false);
        return;
    }

    std::vector<juce::File> files;
    for (const auto& file : folder.findChildFiles(juce::File::findFiles, true, "*.md"))
        files.push_back(file);

    if (files.empty()) {
        check("Capability drift: no .md files under " + folder.getFullPathName(), false);
        return;
    }

    std::sort(files.begin(), files.end(),
              [](const juce::File& a, const juce::File& b) { return a.getFullPathName() < b.getFullPathName(); });

    const auto commands = knownCommandIds();
    const auto paramKeys = knownParamKeys();
    juce::StringArray flagged;

    for (const auto& file : files) {
        const auto relative = file.getRelativePathFrom(folder).replaceCharacter('\\', '/');
        const auto unknown = unknownTokensIn(file.loadFileAsString(), commands, paramKeys);

        if (unknown.isEmpty()) {
            check("Capability drift " + relative + ": no unknown command or parameter tokens", true);
        } else {
            flagged.add(relative);
            check("Capability drift " + relative + ": unknown tokens " + unknown.joinIntoString(", "), false);
        }
    }

    const auto scanned = juce::String(static_cast<int>(files.size()));
    if (flagged.isEmpty())
        check("Capability drift summary: " + scanned + " files scanned, none name an unknown command or parameter", true);
    else
        check("Capability drift summary: " + juce::String(flagged.size()) + " of " + scanned
                  + " files flagged: " + flagged.joinIntoString(", "), false);
}

} // namespace kantus::tests
