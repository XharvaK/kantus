#include "tests/ListeningPackSelfTests.h"

#include "engine/ListeningPack.h"
#include "engine/SessionPlayerPatch.h"

#include <juce_core/juce_core.h>

#include <memory>

namespace kantus::tests {

namespace {

/** The self-test suite runs without opening an audio device. */
class ListeningPackHeadlessBehaviour final : public te::EngineBehaviour
{
public:
    bool autoInitialiseDeviceManager() override { return false; }
};

/** Borrows the running application engine, or builds a headless one for the pack. */
class ListeningPackEngine
{
public:
    ListeningPackEngine()
    {
        auto engines = te::Engine::getEngines();

        if (! engines.isEmpty()) {
            borrowed = engines.getFirst();
        } else {
            engine = std::make_unique<te::Engine>(juce::String("KantusListeningPackSelfTest"), nullptr,
                                                  std::make_unique<ListeningPackHeadlessBehaviour>());
        }
    }

    te::Engine& get()
    {
        return borrowed != nullptr ? *borrowed : *engine;
    }

private:
    te::Engine* borrowed = nullptr;
    std::unique_ptr<te::Engine> engine;
};

} // namespace

void runListeningPackSelfTests (const CheckFn& check)
{
    const auto& songs = ListeningPack::songs();

    check("ListeningPack lists the eight songs of spec 38 section 2 (found " + juce::String(songs.size()) + ")",
          songs.size() == 8);

    ListeningPackEngine engineHolder;
    auto& engine = engineHolder.get();

    for (const auto& song : songs) {
        const juce::String songName = "song " + juce::String(song.number) + " " + song.title;
        juce::String error;
        // The checks read notes only, so the lanes build without loading real instruments. That keeps
        // the suite quick where installed SFZ kits are big, and the notes are the same either way.
        auto edit = ListeningPack::buildSong(engine, song, &error, false);

        check("ListeningPack " + songName + " builds headless" + (edit != nullptr ? juce::String() : " (" + error + ")"),
              edit != nullptr);

        for (const auto& lane : ListeningPack::coverage(edit.get(), song)) {
            const juce::String empty = lane.firstEmptyBar > 0
                ? juce::String(lane.firstEmptyBar)
                : juce::String("none");

            check("ListeningPack " + songName + " " + lane.label + " has notes in every bar, first empty bar "
                      + empty + " (" + juce::String(lane.layOutBars) + " bars laid out by the band)",
                  lane.firstEmptyBar == 0);
        }
    }

    // W1-PC3: every player row of ratings.md names the sound its lane loaded. The rows come from
    // synthetic lane results (an SFZ kit, then a built-in preset), so the check needs no content.
    for (const auto& song : songs) {
        const juce::String songName = "song " + juce::String(song.number) + " " + song.title;
        std::vector<PlayerPatchResult> lanes;

        for (std::size_t laneIndex = 0; laneIndex < song.players.size(); ++laneIndex) {
            PlayerPatchResult lane;
            lane.kind = laneIndex % 2 == 0 ? "sfz" : "builtIn";
            lane.name = laneIndex % 2 == 0 ? "Test Kit" : "Test Preset";
            lanes.push_back(lane);
        }

        int playerRows = 0;
        int labelled = 0;
        for (const auto& line : juce::StringArray::fromLines(ListeningPack::playerRatingsRows(song, lanes))) {
            if (! line.startsWith("| ") || line.startsWith("| Player") || line.startsWith("| ---"))
                continue;

            ++playerRows;
            if (line.contains("sound: "))
                ++labelled;
        }

        check("ListeningPack " + songName + " ratings.md names the sound of every player row ("
                  + juce::String(labelled) + " of " + juce::String(playerRows) + ")",
              playerRows == static_cast<int>(song.players.size()) && labelled == playerRows);
    }
}

} // namespace kantus::tests
