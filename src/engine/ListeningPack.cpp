#include "engine/ListeningPack.h"

namespace kantus {

// W1-5 red stub: no songs yet, so the listening pack checks fail until the pack is implemented.

const std::vector<ListeningPack::Song>& ListeningPack::songs()
{
    static const std::vector<Song> none;
    return none;
}

int ListeningPack::totalBars(const Song&)
{
    return 0;
}

std::vector<double> ListeningPack::barStartBeats(const Song&)
{
    return {};
}

juce::StringArray ListeningPack::fallbackLabels(const Song&)
{
    return {};
}

std::unique_ptr<te::Edit> ListeningPack::buildSong(te::Engine&, const Song&, juce::String* error)
{
    if (error != nullptr)
        *error = "not implemented";
    return nullptr;
}

std::vector<ListeningPack::LaneCoverage> ListeningPack::coverage(te::Edit*, const Song&)
{
    return {};
}

int ListeningPack::renderPack(te::Engine&, const juce::File&, const juce::String&, const juce::String&,
                              const std::function<void(const juce::String&)>&)
{
    return 1;
}

} // namespace kantus
