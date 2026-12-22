#include "ui/AurisState.h"

#include <cmath>

namespace kantus::auris_words {

namespace {

struct Activity {
    const char* prefix;
    const char* words;
};

// The first match wins, so a narrow name stands before the family it belongs to.
constexpr Activity kActivities[] = {
    { "live.band", "putting a band together" },
    { "live.status", "looking at the players" },
    { "live.", "asking Magenta for a part" },
    { "rehearse.", "rehearsing with Magenta" },
    { "section.", "working on the sections" },
    { "marker.", "working on the sections" },
    { "chord.", "working on the chords" },
    { "compose.", "writing notes" },
    { "midi.", "writing notes" },
    { "tempo.", "setting the tempo" },
    { "library.", "choosing a sound" },
    { "audio.", "working out what you played" },
    { "automation.", "working on the mix" },
    { "mixer.", "working on the mix" },
    { "plugin.", "working on the mix" },
    { "snapshot.", "working on the mix" },
    { "analysis.", "listening to the song" },
    { "transport.", "listening to the song" },
    { "render.", "making an audio file" },
    { "comment.", "reading the comments" },
    { "clip.", "working on the regions" },
    { "region.", "working on the regions" },
    { "track.", "working on the tracks" },
    { "session.", "looking at the song" },
    { "state.", "looking at the song" },
    { "arrange.", "looking at the song" },
    { "ui.", "looking at the screen" },
};

} // namespace

juce::String activityFor(const juce::String& op)
{
    const auto name = op.startsWith("kantus.") ? op.fromFirstOccurrenceOf("kantus.", false, false) : op;

    for (const auto& activity : kActivities)
        if (name.startsWith(activity.prefix))
            return activity.words;

    return {};
}

juce::String promptFor(const AurisState& state)
{
    if (state.asking)
        return "Auris has a question";

    if (state.switchedOff)
        return "Say it in a few words, such as \"tempo 92\". Auris is disconnected.";

    if (! state.connected)
        return "Say it in a few words, such as \"tempo 92\". Auris isn't connected.";

    return state.mayChange ? "Tell Auris what you want to hear, or type a command"
                           : "Ask Auris about the song, or type a command";
}

juce::String progressFor(const AurisState& state)
{
    const int whole = juce::jmax(0, static_cast<int>(std::floor(state.workingSeconds)));
    const auto clock = juce::String(whole / 60) + ":" + juce::String(whole % 60).paddedLeft('0', 2);
    return "Auris is " + (state.activity.isNotEmpty() ? state.activity : juce::String("thinking")) + "  " + clock;
}

juce::String plainText(const juce::String& markdown)
{
    juce::StringArray lines;
    lines.addLines(markdown);
    juce::StringArray plain;
    bool insideCode = false;

    for (auto line : lines) {
        if (line.trimStart().startsWith("```")) {
            insideCode = ! insideCode;
            continue;
        }

        if (! insideCode) {
            line = line.trim();

            while (line.startsWithChar('#') || line.startsWithChar('>'))
                line = line.substring(1).trimStart();

            if (line.startsWith("- ") || line.startsWith("* "))
                line = juce::String::charToString(static_cast<juce::juce_wchar>(0x2022)) + " " + line.substring(2);

            line = line.replace("**", "").replace("__", "").replace("`", "");
        }

        // One empty line between paragraphs is enough on a small card.
        if (line.isEmpty() && (plain.isEmpty() || plain[plain.size() - 1].isEmpty()))
            continue;

        plain.add(line);
    }

    while (! plain.isEmpty() && plain[plain.size() - 1].isEmpty())
        plain.remove(plain.size() - 1);

    return plain.joinIntoString("\n");
}

} // namespace kantus::auris_words
