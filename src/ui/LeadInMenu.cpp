#include "ui/LeadInMenu.h"

#include "engine/ProjectController.h"

#include <algorithm>
#include <cmath>

namespace kantus {

namespace {

// A part's own item takes it in or out; the ones after it are its lengths, short to long.
constexpr int kIdsPerPart = 20;
constexpr int kBuildUpIds = LeadInMenu::kFirstId;
constexpr int kNoneOffset = kIdsPerPart - 1;
constexpr int kFirstTrackId = 5200, kLastTrackId = 5899;
constexpr int kLouderId = 5900, kSofterId = 5901, kRemoveId = 5902;
constexpr double kSameBeats = 1.0e-3;

int idsOf(LeadInPart part)
{
    return kBuildUpIds + kIdsPerPart * (1 + static_cast<int>(part));
}

/** "2 bars" as a menu writes it: "2 Bars". */
juce::String menuLength(const te::Edit& edit, int markerId, double beats)
{
    auto words = juce::StringArray::fromTokens(LeadIns::lengthInWords(edit, markerId, beats), " ", {});
    for (auto& word : words)
        word = word.substring(0, 1).toUpperCase() + word.substring(1);
    return words.joinIntoString(" ");
}

/** The build up's length when its three parts have the same one, or 0. */
double buildUpBeats(const LeadIn& leadIn)
{
    const double beats = leadIn[LeadInPart::roll];
    return LeadIns::isBuildUp(leadIn) && std::abs(leadIn[LeadInPart::sweep] - beats) < kSameBeats
                   && std::abs(leadIn[LeadInPart::swell] - beats) < kSameBeats
               ? beats
               : 0.0;
}

std::vector<te::AudioTrack*> tracksToChooseFrom(const te::Edit& edit)
{
    std::vector<te::AudioTrack*> tracks;
    for (auto* track : te::getAudioTracks(edit))
        if (! ProjectController::isAuxBusTrack(*track) && static_cast<int>(tracks.size()) <= kLastTrackId - kFirstTrackId)
            tracks.push_back(track);
    return tracks;
}

} // namespace

juce::PopupMenu LeadInMenu::build(const te::Edit& edit, int markerId)
{
    const auto leadIn = LeadIns::get(edit, markerId);
    juce::PopupMenu menu;

    const auto addPart = [&](const juce::String& name, int firstId, double now, bool isIn, LeadInPart lengthsOf) {
        const auto lengths = LeadIns::lengthsFor(edit, markerId, lengthsOf);
        juce::PopupMenu choices;
        bool listed = false;
        for (std::size_t i = 0; i < lengths.size(); ++i) {
            const bool chosen = std::abs(lengths[i] - now) < kSameBeats;
            listed = listed || chosen;
            choices.addItem(firstId + 1 + static_cast<int>(i), menuLength(edit, markerId, lengths[i]), true, chosen);
        }
        // Auris and the ask line can set any length.
        if (now > 0.0 && ! listed)
            choices.addItem(firstId + 1 + static_cast<int>(lengths.size()), menuLength(edit, markerId, now), false, true);
        choices.addSeparator();
        choices.addItem(firstId + kNoneOffset, "None", true, ! isIn);
        menu.addSubMenu(name, choices, true, juce::Image(), isIn, firstId);
    };

    addPart("Build Up", kBuildUpIds, buildUpBeats(leadIn), LeadIns::isBuildUp(leadIn), LeadInPart::roll);
    menu.addSeparator();
    for (const auto part : kLeadInParts)
        addPart(LeadIns::nameOf(part), idsOf(part), leadIn[part], leadIn.has(part), part);
    menu.addSeparator();

    juce::PopupMenu tracks;
    const auto choices = tracksToChooseFrom(edit);
    for (std::size_t i = 0; i < choices.size(); ++i)
        tracks.addItem(kFirstTrackId + static_cast<int>(i), choices[i]->getName(), true,
                       std::find(leadIn.playsThrough.begin(), leadIn.playsThrough.end(), choices[i]->itemID) != leadIn.playsThrough.end());
    menu.addSubMenu("Tracks That Play On", tracks, ! leadIn.isEmpty() && ! choices.empty());

    const bool hasSounds = leadIn.has(LeadInPart::roll) || leadIn.has(LeadInPart::swell);
    menu.addItem(kLouderId, "Louder Roll and Swell", hasSounds && leadIn.levelDb < 12.0);
    menu.addItem(kSofterId, "Softer Roll and Swell", hasSounds && leadIn.levelDb > -24.0);
    menu.addSeparator();
    menu.addItem(kHearId, "Hear It", ! leadIn.isEmpty() && ! edit.getTransport().isRecording());
    menu.addItem(kRemoveId, "Remove Lead-In", ! leadIn.isEmpty());
    return menu;
}

LeadIns::Result LeadInMenu::choose(te::Edit& edit, int markerId, int itemId)
{
    auto leadIn = LeadIns::get(edit, markerId);

    const auto chosen = [&](int firstId, double now, bool isIn, LeadInPart lengthsOf) {
        const auto lengths = LeadIns::lengthsFor(edit, markerId, lengthsOf);
        const int choice = itemId - firstId;
        if (choice == 0)
            return isIn ? 0.0 : LeadIns::usualBeats(edit, markerId, lengthsOf);
        if (choice == kNoneOffset)
            return 0.0;
        return juce::isPositiveAndBelow(choice - 1, static_cast<int>(lengths.size())) ? lengths[static_cast<std::size_t>(choice - 1)] : now;
    };

    if (itemId >= kBuildUpIds && itemId < kBuildUpIds + kIdsPerPart) {
        const double beats = chosen(kBuildUpIds, buildUpBeats(leadIn), LeadIns::isBuildUp(leadIn), LeadInPart::roll);
        for (const auto part : { LeadInPart::roll, LeadInPart::sweep, LeadInPart::swell })
            leadIn[part] = beats;
    }
    for (const auto part : kLeadInParts)
        if (itemId >= idsOf(part) && itemId < idsOf(part) + kIdsPerPart)
            leadIn[part] = chosen(idsOf(part), leadIn[part], leadIn.has(part), part);

    if (itemId >= kFirstTrackId && itemId <= kLastTrackId) {
        const auto tracks = tracksToChooseFrom(edit);
        if (const auto index = static_cast<std::size_t>(itemId - kFirstTrackId); index < tracks.size()) {
            auto& through = leadIn.playsThrough;
            const auto id = tracks[index]->itemID;
            if (const auto there = std::find(through.begin(), through.end(), id); there != through.end())
                through.erase(there);
            else
                through.push_back(id);
        }
    }

    if (itemId == kLouderId || itemId == kSofterId)
        leadIn.levelDb = juce::jlimit(-24.0, 12.0, leadIn.levelDb + (itemId == kLouderId ? LeadIns::kLevelStepDb : -LeadIns::kLevelStepDb));
    if (itemId == kRemoveId)
        leadIn = {};

    return LeadIns::set(edit, markerId, leadIn);
}

double LeadInMenu::hearFrom(const te::Edit& edit, int markerId)
{
    for (const auto& place : LeadIns::places(edit))
        if (place.markerId == markerId)
            return std::max(0.0, place.from() - LeadIns::barBeatsBefore(edit, markerId));
    return -1.0;
}

juce::String LeadInMenu::shortName(const LeadIn& leadIn)
{
    int builds = 0;
    juce::String name;
    for (const auto part : { LeadInPart::roll, LeadInPart::sweep, LeadInPart::swell })
        if (leadIn.has(part)) {
            ++builds;
            name = LeadIns::nameOf(part);
        }
    if (builds > 1)
        return "Build up";
    if (builds == 0)
        name = leadIn.has(LeadInPart::tape) ? LeadIns::nameOf(LeadInPart::tape) : leadIn.has(LeadInPart::stop) ? LeadIns::nameOf(LeadInPart::stop) : juce::String();
    return name.substring(0, 1) + name.substring(1).toLowerCase();
}

} // namespace kantus
