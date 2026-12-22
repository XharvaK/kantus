#include "tests/CapabilityDriftSelfTests.h"

#include "engine/CapabilityExporter.h"
#include "engine/CommandService.h"
#include "engine/CommandSheets.h"
#include "engine/McpToolCatalog.h"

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

juce::StringArray knownCommandIds();

/** The words commands start with, such as "live." and "section.", and those they once had. */
const juce::StringArray& commandRoots()
{
    static const juce::StringArray roots = [] {
        juce::StringArray words { "player.", "band.", "theory." };
        for (const auto& id : knownCommandIds()) {
            const auto bare = id.startsWith("kantus.") ? id.substring(7) : id;
            words.addIfNotAlreadyThere(bare.upToFirstOccurrenceOf(".", true, false));
        }
        return words;
    }();
    return roots;
}

/** Dotted names in a span that start with a command namespace. "player.*" is not a name. */
juce::StringArray commandTokensIn(const juce::String& spanText)
{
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
        for (const auto& root : commandRoots())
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

/** Recipe keys the catalog documents for player writes. None remain. */
juce::StringArray knownParamKeys()
{
    return {};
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

/** The sheets Kantus writes from its own command list. */
void checkCommandSheets(const CheckFn& check)
{
    const auto sheets = CommandSheets::build();
    juce::String everything, index;
    juce::StringArray missing, twice, leaked;

    for (const auto& sheet : sheets)
        (sheet.fileName == "INDEX.md" ? index : everything) << sheet.text;

    for (const auto& spec : CommandService::specs()) {
        const auto heading = "## " + spec.id + "\n";
        const auto first = everything.indexOf(heading);

        if (! CommandSheets::isForAuris(spec)) {
            if (first >= 0 || index.contains("`" + spec.id + "`"))
                leaked.add(spec.id);
            continue;
        }

        if (first < 0 || ! index.contains("`" + spec.id + "`"))
            missing.add(spec.id);
        else if (everything.indexOf(first + 1, heading) >= 0)
            twice.add(spec.id);
    }

    check("Command sheets: every command for Auris is on one page and in the index"
              + (missing.isEmpty() && twice.isEmpty() ? juce::String()
                                                      : " (missing " + missing.joinIntoString(", ") + "; twice "
                                                            + twice.joinIntoString(", ") + ")"),
          missing.isEmpty() && twice.isEmpty());
    check("Command sheets: the commands that are not for Auris stay out" + juce::String(leaked.isEmpty() ? "" : " (")
              + leaked.joinIntoString(", ") + (leaked.isEmpty() ? "" : ")"),
          leaked.isEmpty());

    juce::StringArray badFields;
    for (const auto& line : juce::StringArray::fromLines(everything))
        if (line.startsWith("- `") && (line.contains(": anything") || line.endsWith(": ") || line.endsWith("one of ")))
            badFields.add(line);
    check("Command sheets: every field says what goes in it" + juce::String(badFields.isEmpty() ? "" : ": ")
              + badFields.joinIntoString("; "),
          badFields.isEmpty());

    const auto live = std::find_if(sheets.begin(), sheets.end(),
                                   [](const auto& sheet) { return sheet.fileName == "Magenta_Players.md"; });
    check("Command sheets: the Magenta page tells how to write a part and lists the presets",
          live != sheets.end() && live->text.contains("- `trackId` (needed): text")
              && live->text.contains("- `variation`: number from 0.6 to 1.4")
              && live->text.contains("- `sections[].players[].trackId` (needed): text")
              && live->text.contains("- `bass_upright`: ") && ! everything.contains("Komites"));
    check("Command sheets: a place in the song is explained once, in the index",
          index.contains("A place is an object") && everything.contains("`start` (needed): a place")
              && ! everything.contains("`start.tick`"));

    const auto toolOf = [](const char* id) {
        const auto* spec = CommandService::findSpec(id);
        return spec != nullptr ? CommandSheets::toolFor(*spec) : juce::String();
    };
    check("Command sheets: each command names the tool that takes it",
          toolOf("state.summary") == "kantus_read" && toolOf("live.status") == "kantus_read"
              && toolOf("analysis.masking") == "kantus_analyze" && toolOf("ui.screenshot") == "kantus_analyze"
              && toolOf("live.write") == "kantus_act" && toolOf("job.cancel") == "kantus_act"
              && toolOf("ui.highlight") == "kantus_act" && toolOf("transport.play") == "kantus_act");
}

/** Copies follow the sheets Kantus ships, but not once somebody has edited them. */
void checkSheetCopies(const CheckFn& check, const juce::File& shippedFolder)
{
    const auto temp = juce::File::getSpecialLocation(juce::File::tempDirectory)
                          .getChildFile("KantusSheets_" + juce::Uuid().toString());
    const auto source = temp.getChildFile("source");
    const auto root = temp.getChildFile("root");
    const auto put = [](const juce::File& folder, const char* path, const juce::String& text) {
        const auto file = folder.getChildFile(path);
        file.getParentDirectory().createDirectory();
        file.replaceWithText(text);
    };
    const auto copyOf = [&root](const char* path) { return root.getChildFile(path).loadFileAsString().removeCharacters("\r"); };

    put(source, "World/A.md", "a, first\n");
    put(source, "World/B.md", "b, first\n");
    put(source, "World/Skills/C.md", "c, first\n");
    put(source, "World/Skills/D.md", "d, first\n");
    CapabilityExporter::seedAuthoredSheets(root, source);
    const bool copied = copyOf("World/A.md") == "a, first\n" && copyOf("World/Skills/C.md") == "c, first\n";

    put(root, "World/B.md", "b, in the user's words\n");
    put(root, "World/Skills/D.md", "d, in the user's words\n");
    put(source, "World/A.md", "a, second\n");
    put(source, "World/B.md", "b, second\n");
    source.getChildFile("World/Skills/C.md").deleteFile();
    source.getChildFile("World/Skills/D.md").deleteFile();
    CapabilityExporter::seedAuthoredSheets(root, source);
    CapabilityExporter::seedAuthoredSheets(root, source);
    check("Sheet copies: a copy follows its sheet, and goes when the sheet goes",
          copied && copyOf("World/A.md") == "a, second\n" && ! root.getChildFile("World/Skills/C.md").exists());
    check("Sheet copies: a copy somebody edited stays",
          copyOf("World/B.md") == "b, in the user's words\n" && copyOf("World/Skills/D.md") == "d, in the user's words\n");

    // A copy from before Kantus kept the list, known by the text it once shipped.
    const char* const old = "Craft/Groove_And_Pocket.md";
    const auto before = temp.getChildFile("before");
    shippedFolder.getChildFile("earlier_sheets.txt").copyFileTo(source.getChildFile("earlier_sheets.txt"));
    put(before, old, shippedFolder.getChildFile(old).loadFileAsString());
    put(source, old, "a new text\n");
    CapabilityExporter::seedAuthoredSheets(before, source);
    check("Sheet copies: an old copy nobody touched is brought up to date",
          before.getChildFile(old).loadFileAsString().trim() == "a new text");

    // The command pages: only what changed is written, and a page without a group goes.
    CommandSheets::write(root);
    const auto page = root.getChildFile("Commands/Mixer.md");
    const auto stale = root.getChildFile("Commands/Old_Group.md");
    const auto writtenAt = page.getLastModificationTime();
    stale.replaceWithText("gone");
    juce::Thread::sleep(40);
    CommandSheets::write(root);
    check("Sheet copies: the command pages are written once and kept tidy",
          page.existsAsFile() && root.getChildFile("Commands/INDEX.md").existsAsFile() && ! stale.exists()
              && page.getLastModificationTime() == writtenAt);

    temp.deleteRecursively();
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

    checkCommandSheets(check);
    checkSheetCopies(check, folder);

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
