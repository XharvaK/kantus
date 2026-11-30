#include "tests/DrummerV2aSelfTests.h"

#include "engine/BandContext.h"
#include "engine/DrumMap.h"
#include "engine/DrummerGenerator.h"
#include "engine/GrooveStats.h"
#include "engine/SessionPlayerPatch.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <vector>

namespace kantus::tests {

namespace {

DrummerRequest requestFor (const juce::String& style, int bars)
{
    DrummerRequest r;
    r.style = style;
    r.bars = bars;
    r.beatsPerBar = 4;
    r.bpm = 120.0;
    r.complexity = 0.7;
    r.intensity = 0.5;
    r.ghostAmount = 0.9;
    r.dynamics = 0.6;
    r.feel = 0.0;
    r.humanize = 0.25;
    r.swing = 0.0;
    r.fills = 0.0;
    r.fillComplexity = 0.5;
    r.seed = 4242;
    return r;
}

BandContext contextFor (const DrummerRequest& r)
{
    BandContext c;
    c.regionLengthBeats = static_cast<double> (r.bars * r.beatsPerBar);
    c.regionStartBar = 0;
    c.pocket.bpm = r.bpm;
    c.pocket.beatsPerBar = r.beatsPerBar;
    c.pocket.beatUnit = 1.0;
    c.pocket.swing = r.swing;
    c.pocket.swingSixteenths = r.swingSixteenths;
    c.pocket.feel = r.feel;
    c.pocket.humanize = r.humanize;
    c.pocket.bandSeed = r.seed;
    return c;
}

double meanOf (const std::vector<double>& values)
{
    if (values.empty())
        return 0.0;

    double sum = 0.0;

    for (double value : values)
        sum += value;

    return sum / static_cast<double> (values.size());
}

double sampleSd (const std::vector<double>& values)
{
    if (values.size() < 2)
        return 0.0;

    const double m = meanOf (values);
    double sum = 0.0;

    for (double value : values)
        sum += (value - m) * (value - m);

    return std::sqrt (sum / static_cast<double> (values.size() - 1));
}

std::vector<DrumNote> notesOfPitch (const std::vector<DrumNote>& notes, int pitch)
{
    std::vector<DrumNote> result;

    for (const auto& note : notes)
        if (note.pitch == pitch)
            result.push_back (note);

    return result;
}

bool isHandPitch (int pitch)
{
    switch (DrumMap::generalMidi().pieceFor (pitch))
    {
        case DrumPiece::snare:
        case DrumPiece::snareGhost:
        case DrumPiece::sideStick:
        case DrumPiece::snareRim:
        case DrumPiece::clap:
        case DrumPiece::hatClosed:
        case DrumPiece::hatOpen:
        case DrumPiece::ride:
        case DrumPiece::rideBell:
        case DrumPiece::crash:
        case DrumPiece::china:
        case DrumPiece::tomLow:
        case DrumPiece::tomMid:
        case DrumPiece::tomHigh:
            return true;
        default:
            return false;
    }
}

bool isCrashOrTomPitch (int pitch)
{
    const auto piece = DrumMap::generalMidi().pieceFor (pitch);
    return piece == DrumPiece::crash || piece == DrumPiece::tomLow
           || piece == DrumPiece::tomMid || piece == DrumPiece::tomHigh;
}

bool isHatOrRidePitch (int pitch)
{
    const auto piece = DrumMap::generalMidi().pieceFor (pitch);
    return piece == DrumPiece::hatClosed || piece == DrumPiece::hatOpen
           || piece == DrumPiece::ride || piece == DrumPiece::rideBell;
}

std::vector<DrumNote> notesInBar (const std::vector<DrumNote>& notes, int bar)
{
    std::vector<DrumNote> result;

    for (const auto& note : notes)
        if (note.pitch != 4 && std::floor ((note.startBeats + 1e-9) / 4.0) == static_cast<double> (bar))
            result.push_back (note);

    return result;
}

juce::String articulationPart (const juce::String& articulation, int index)
{
    const auto parts = juce::StringArray::fromTokens (articulation, ".", "");
    return index < parts.size() ? parts[index] : juce::String();
}

// ---------------------------------------------------------------------------
// SFZ key parsing for the disk check. Keys are numbers or note names (C4 = 60).
// ---------------------------------------------------------------------------

int noteNumberFor (const juce::String& text)
{
    const auto trimmed = text.trim();

    if (trimmed.isEmpty())
        return -1;

    if (trimmed.containsOnly ("-0123456789"))
        return trimmed.getIntValue();

    int pitchClass = 0;

    switch (trimmed[0])
    {
        case 'C': pitchClass = 0;  break;
        case 'D': pitchClass = 2;  break;
        case 'E': pitchClass = 4;  break;
        case 'F': pitchClass = 5;  break;
        case 'G': pitchClass = 7;  break;
        case 'A': pitchClass = 9;  break;
        case 'B': pitchClass = 11; break;
        default:  return -1;
    }

    int index = 1;

    if (trimmed.length() > 1 && trimmed[1] == '#')
    {
        ++pitchClass;
        index = 2;
    }
    else if (trimmed.length() > 1 && trimmed[1] == 'b')
    {
        --pitchClass;
        index = 2;
    }

    const int octave = trimmed.substring (index).getIntValue();
    return (octave + 1) * 12 + pitchClass;
}

/** Note number to the samples that group plays (all regions under that key). */
std::map<int, juce::StringArray> parseSfz (const juce::String& text)
{
    std::map<int, juce::StringArray> samplesByNote;
    juce::StringArray lines;
    lines.addLines (text);

    std::vector<int> groupKeys;

    for (auto line : lines)
    {
        line = line.trim();

        if (line.isEmpty() || line.startsWith ("//") || line.startsWith ("#"))
            continue;

        const bool isGroup = line.startsWith ("<group>");
        const bool isRegion = line.startsWith ("<region>");

        if (! isGroup && ! isRegion)
            continue;

        std::vector<int> keys;
        int lokey = -1;
        int hikey = -1;
        juce::String sample;

        for (const auto& token : juce::StringArray::fromTokens (line, " \t", ""))
        {
            if (token.startsWith ("key="))
            {
                const int note = noteNumberFor (token.substring (4));
                if (note >= 0) keys.push_back (note);
            }
            else if (token.startsWith ("lokey="))
                lokey = noteNumberFor (token.substring (6));
            else if (token.startsWith ("hikey="))
                hikey = noteNumberFor (token.substring (6));
            else if (token.startsWith ("sample="))
                sample = token.substring (7);
        }

        if (lokey >= 0 && hikey >= lokey)
            for (int k = lokey; k <= hikey; ++k)
                keys.push_back (k);

        if (isGroup)
        {
            groupKeys = keys;
            continue;
        }

        const auto& active = keys.empty() ? groupKeys : keys;

        for (int note : active)
            samplesByNote[note].add (sample);
    }

    return samplesByNote;
}

bool isSoundChoke (const juce::String& sample)
{
    return sample.containsIgnoreCase ("Choke") || sample.containsIgnoreCase ("Swish")
           || sample.containsIgnoreCase ("StickClick");
}

bool mapMatchesKit (const DrumMap& map, const std::map<int, juce::StringArray>& kit)
{
    for (const auto& entry : map.getEntries())
    {
        if (entry.piece == DrumPiece::other)
            continue;

        const auto found = kit.find (entry.midiNote);

        if (found == kit.end() || found->second.isEmpty())
            return false;

        for (const auto& sample : found->second)
            if (isSoundChoke (sample))
                return false;
    }

    return true;
}

} // namespace

void runDrummerV2aSelfTests (const CheckFn& check)
{
    // 1. Every playing role of the AVL, 808 and Salamander maps exists as a key in the
    //    kit on disk, and no playing role plays a choke, swish or stick click.
    {
        const auto root = juce::File::getSpecialLocation (juce::File::userHomeDirectory)
                              .getChildFile ("Documents")
                              .getChildFile ("Kantus")
                              .getChildFile ("Content")
                              .getChildFile ("Drums");

        if (! root.isDirectory())
        {
            check ("DrummerV2a_AvlAnd808MapsMatchDiskSfzKeys (content missing)", true);
        }
        else
        {
            const auto avlFile = root.getChildFile ("AVLDrumkits")
                                     .getChildFile ("BLACK_PEARL_2023_repack")
                                     .getChildFile ("Black_Pearl_2023_repack.sfz");
            const auto rzFile = root.getChildFile ("AVLDrumkits")
                                    .getChildFile ("RED_ZEPPELIN_2023_repack")
                                    .getChildFile ("Red_Zeppelin_2023_repack.sfz");
            const auto eightFile = root.getChildFile ("TR808_Fischer")
                                       .getChildFile ("sfz-tr808-fischer")
                                       .getChildFile ("TR808.sfz");
            const auto salFile = root.getChildFile ("SalamanderDrumkit").getChildFile ("ALL.sfz");

            bool ok = avlFile.existsAsFile() && eightFile.existsAsFile() && salFile.existsAsFile();

            if (ok)
            {
                const auto avlKit = parseSfz (avlFile.loadFileAsString());
                const auto eightKit = parseSfz (eightFile.loadFileAsString());
                const auto salKit = parseSfz (salFile.loadFileAsString());

                ok = mapMatchesKit (DrumMap::avlDrumkits(), avlKit)
                     && mapMatchesKit (DrumMap::tr808(), eightKit)
                     && mapMatchesKit (DrumMap::salamanderDrumkit(), salKit);

                if (ok && rzFile.existsAsFile())
                    ok = mapMatchesKit (DrumMap::avlDrumkits(), parseSfz (rzFile.loadFileAsString()));
            }

            check ("DrummerV2a_AvlAnd808MapsMatchDiskSfzKeys", ok);
        }
    }

    // 2. The three toms of a heavy fill land on three different notes in 808, AVL and TD-11.
    {
        const auto gm = DrumMap::generalMidi();

        juce::MidiMessageSequence toms;
        const int tomPitches[] = { 43, 47, 50 };

        for (int i = 0; i < 3; ++i)
        {
            toms.addEvent (juce::MidiMessage::noteOn (10, tomPitches[i], static_cast<juce::uint8> (100)), i * 0.2);
            toms.addEvent (juce::MidiMessage::noteOff (10, tomPitches[i]), i * 0.2 + 0.1);
        }

        toms.updateMatchedPairs();

        auto distinctOutputs = [&gm, &toms] (const DrumMap& target, std::size_t expected)
        {
            const auto result = gm.remap (toms, target);
            std::set<int> notes;

            for (const auto& message : result.messages)
                if (message.isNoteOn())
                    notes.insert (message.getNoteNumber());

            return notes.size() == expected && result.droppedNotes == 0;
        };

        // The 808, AVL and TD-11 layouts carry three toms. The Salamander kit on disk has
        // two (loTom 43 and hiTom 45), so the two-tom rule applies there: tomLow on 43,
        // tomMid and tomHigh on 45.
        bool distinct = distinctOutputs (DrumMap::tr808(), 3)
                        && distinctOutputs (DrumMap::avlDrumkits(), 3)
                        && distinctOutputs (DrumMap::rolandTd11(), 3);

        const auto salamanderFile = juce::File::getSpecialLocation (juce::File::userHomeDirectory)
                                        .getChildFile ("Documents")
                                        .getChildFile ("Kantus")
                                        .getChildFile ("Content")
                                        .getChildFile ("Drums")
                                        .getChildFile ("SalamanderDrumkit")
                                        .getChildFile ("ALL.sfz");

        if (salamanderFile.existsAsFile())
            distinct = distinct && distinctOutputs (DrumMap::salamanderDrumkit(), 2);

        check ("DrummerV2a_LowMidHighTomsStayDistinctThroughRemap", distinct);
    }

    // 3. Ghost velocities sit in the soft sample layer and keep the accent gap.
    {
        bool ghostsFound = true;
        bool rangeOk = true;
        bool gapOk = true;
        bool softLayerOk = true;
        juce::String detail;
        const auto avl = DrumMap::avlDrumkits();

        for (const char* style : { "rock", "funk", "pop" })
        {
            auto r = requestFor (style, 8);
            r.intensity = 0.5;
            r.dynamics = 0.6;
            r.fills = 0.0;

            const auto notes = DrummerGenerator::generate (r);
            const auto ghosts = std::vector<DrumNote> ([&notes] {
                std::vector<DrumNote> result;
                for (const auto& note : notes)
                    if (note.pitch == 38 && note.articulation == "ghost")
                        result.push_back (note);
                return result;
            }());

            std::vector<double> accents;

            for (const auto& note : notes)
                if (note.pitch == 38 && note.articulation == "accent")
                    accents.push_back (static_cast<double> (note.velocity));

            ghostsFound = ghostsFound && ! ghosts.empty() && ! accents.empty();

            const double accentMean = meanOf (accents);
            detail += juce::String (style) + " ghosts " + juce::String (static_cast<int> (ghosts.size()))
                      + " accents " + juce::String (static_cast<int> (accents.size()))
                      + " accentMean " + juce::String (accentMean, 1);

            double ghostMin = 999.0;
            double ghostMax = 0.0;

            for (const auto& ghost : ghosts)
            {
                ghostMin = juce::jmin (ghostMin, static_cast<double> (ghost.velocity));
                ghostMax = juce::jmax (ghostMax, static_cast<double> (ghost.velocity));

                if (ghost.velocity < 20 || ghost.velocity > 44)
                    rangeOk = false;

                const double gap = accentMean - static_cast<double> (ghost.velocity);

                if (gap < 55.0 || gap > 85.0)
                    gapOk = false;

                if (avl.velocityCurve().map (ghost.velocity) > 26)
                    softLayerOk = false;
            }

            detail += " v " + juce::String (static_cast<int> (ghostMin)) + ".."
                      + juce::String (static_cast<int> (ghostMax)) + "; ";
        }

        check ("DrummerV2a_GhostVelocitiesHitSoftSampleLayer (" + detail + ")",
               ghostsFound && rangeOk && gapOk && softLayerOk);
    }

    // 4. At least 30 percent of ghosts sit on e or a sixteenths (odd sixteenth index).
    {
        int total = 0;
        int eOrA = 0;

        for (const char* style : { "funk", "rock" })
        {
            auto r = requestFor (style, 16);
            r.fills = 0.0;

            for (const auto& note : DrummerGenerator::generate (r))
            {
                if (note.pitch != 38 || note.articulation != "ghost")
                    continue;

                ++total;

                if ((std::llround (note.startBeats * 4.0) % 2) != 0)
                    ++eOrA;
            }
        }

        check ("DrummerV2a_GhostSlotsIncludeSixteenthEAndA",
               total > 0 && static_cast<double> (eOrA) >= 0.30 * static_cast<double> (total));
    }

    // 5. CC4 follows Roland polarity: open hats send the open value, closes send closed.
    {
        bool ok = true;
        int opens = 0;

        for (std::uint32_t seed = 1; seed <= 4; ++seed)
        {
            auto r = requestFor ("rock", 16);
            r.intensity = 1.0;
            r.fills = 0.0;
            r.seed = seed;

            const auto notes = DrummerGenerator::generate (r);
            const auto cc = notesOfPitch (notes, 4);
            const auto closed = notesOfPitch (notes, 42);

            bool startsClosed = false;

            for (const auto& c : cc)
                if (std::abs (c.startBeats) < 1e-9 && c.velocity >= 90)
                    startsClosed = true;

            ok = ok && startsClosed;

            for (const auto& open : notesOfPitch (notes, 46))
            {
                ++opens;

                bool preceded = false;

                // A-06: the controller goes out five milliseconds before the hat, so the
                // value sits in the 0.02 beat window up to the note.
                for (const auto& c : cc)
                    if (c.startBeats <= open.startBeats + 1e-9
                        && c.startBeats >= open.startBeats - 0.02 && c.velocity <= 20)
                        preceded = true;

                ok = ok && preceded;

                const DrumNote* nextClosed = nullptr;

                for (const auto& c : closed)
                    if (c.startBeats > open.startBeats + 1e-9)
                    {
                        nextClosed = &c;
                        break;
                    }

                if (nextClosed != nullptr)
                {
                    bool closedValue = false;

                    for (const auto& c : cc)
                        if (c.startBeats <= nextClosed->startBeats + 1e-9
                            && c.startBeats >= nextClosed->startBeats - 0.02 && c.velocity >= 90)
                            closedValue = true;

                    ok = ok && closedValue;
                }
            }
        }

        check ("DrummerV2a_Cc4FollowsRolandPolarity", ok && opens >= 5);
    }

    // 6. No note starts at or after the region end, and a region after a fill opens with a crash.
    {
        bool ok = true;

        for (int bars : { 4, 8 })
        {
            for (std::uint32_t seed = 1; seed <= 3; ++seed)
            {
                auto r = requestFor ("rock", bars);
                r.fills = 0.9;
                r.fillComplexity = 0.6;
                r.seed = seed;

                const double end = static_cast<double> (bars * 4);

                for (const auto& note : DrummerGenerator::generate (r))
                    if (note.startBeats >= end - 1e-9)
                        ok = false;

                auto context = contextFor (r);
                context.previousRegionEndedWithFill = true;

                bool crashAtStart = false;
                bool noneAfterEnd = true;

                for (const auto& note : DrummerGenerator::generate (r, context))
                {
                    if (note.articulation == "crash" && note.startBeats <= 0.05)
                        crashAtStart = true;

                    if (note.startBeats >= context.regionLengthBeats - 1e-9)
                        noneAfterEnd = false;
                }

                ok = ok && crashAtStart && noneAfterEnd;
            }
        }

        check ("DrummerV2a_CrashNeverPastRegionEnd", ok);
    }

    // A2-05 (R20 DR7, Owner Q13 a): a three layer SFZ kit. The calibration sends the corpus
    // q10 of the snare to the middle of the lowest layer and its q90 to the middle of the top
    // layer, so a soft ghost plays the soft sample and a backbeat the loud one.
    {
        // 2H-A01: the calibration is a session wide singleton, so put the kit map back exactly
        // as the suite found it before the next test or suite reads the map.
        SessionPlayerPatch::KitCalibrationGuard calibrationGuard("gm");

        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("kantus-kit-calibration-" + juce::Uuid().toString());
        folder.createDirectory();
        const auto sfz = folder.getChildFile("TestKit.sfz");
        const juce::String text =
            "<region> key=38 lovel=1 hivel=40 sample=snare_soft.wav\n"
            "<region> key=38 lovel=41 hivel=90 sample=snare_mid.wav\n"
            "<region> key=38 lovel=91 hivel=127 sample=snare_hard.wav\n"
            "<region> key=36 lovel=1 hivel=60 sample=kick_soft.wav\n"
            "<region> key=36 lovel=61 hivel=127 sample=kick_hard.wav\n"
            "<region> key=42 lovel=1 hivel=64 sample=hat_soft.wav\n"
            "<region> key=42 lovel=65 hivel=127 sample=hat_hard.wav\n";
        sfz.replaceWithText(text);

        const auto layers = SessionPlayerPatch::parseSfzLayers(sfz);
        SessionPlayerPatch::calibrateKitFromSfz("gm", sfz);
        const auto& curves = SessionPlayerPatch::pieceCurvesFor("gm");
        const auto snareCurve = curves[static_cast<std::size_t>(DrumPiece::snare)];

        const auto& stats = GrooveStats::shared();
        const int funk = stats.familyIndex("funk");
        // 2H-A01: the snare calibration reads its soft end from the family's ghost pool and its
        // loud end from the backbeat slots 4 and 12, so the test maps those same corpus values.
        int softQ10 = 127;
        int loudQ90 = 0;

        for (int f = 0; f < stats.numFamilies(); ++f)
        {
            const int ghost = static_cast<int>(std::lround(stats.ghostVelocityQuantile(f, 0.10)));

            if (ghost > 0)
                softQ10 = juce::jmin(softQ10, ghost);

            loudQ90 = juce::jmax(loudQ90,
                                 static_cast<int>(std::lround(stats.quantile(f, GroovePiece::snare, 4, 0.90))),
                                 static_cast<int>(std::lround(stats.quantile(f, GroovePiece::snare, 12, 0.90))));
        }

        const int funkQ90 = funk >= 0 ? static_cast<int>(std::lround(stats.quantile(funk, GroovePiece::snare, 0, 0.90))) : 0;
        juce::ignoreUnused(funkQ90);


        bool layerShape = layers.size() == 7;

        for (const auto& layer : layers)
            layerShape = layerShape && layer.lovel <= layer.hivel;

        const int ghostPlayed = snareCurve.map(softQ10);
        const int backbeatPlayed = snareCurve.map(loudQ90);
        const bool ghostLow = ghostPlayed >= 1 && ghostPlayed <= 40;
        const bool backbeatHigh = backbeatPlayed >= 91 && backbeatPlayed <= 127;

        // A kit with no SFZ keeps the map curve untouched.
        const auto& none = SessionPlayerPatch::pieceCurvesFor("vst3-without-sfz");
        bool empty = true;

        for (const auto& curve : none)
            empty = empty && curve.points.empty();

        folder.deleteRecursively();
        check("DrummerV2a_SfzKitCalibrationPutsGhostsLowAndBackbeatsHigh (q10 " + juce::String(softQ10)
                  + " -> " + juce::String(ghostPlayed) + ", q90 " + juce::String(loudQ90) + " -> "
                  + juce::String(backbeatPlayed) + ")",
              layerShape && funk >= 0 && snareCurve.points.size() >= 3 && ghostLow && backbeatHigh && empty);
    }

    // N6b: the kit calibration keeps the ends of the velocity range apart. On a three layer
    // snare kit, velocity 127 must play above the snare's loud quantile, velocity 1 below its
    // soft quantile, and the curve never goes down.
    {
        SessionPlayerPatch::KitCalibrationGuard calibrationGuard("gm");

        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory)
                                .getChildFile("kantus-kit-ends-" + juce::Uuid().toString());
        folder.createDirectory();
        const auto sfz = folder.getChildFile("TestKit.sfz");
        sfz.replaceWithText(
            "<region> key=38 lovel=1 hivel=40 sample=snare_soft.wav\n"
            "<region> key=38 lovel=41 hivel=90 sample=snare_mid.wav\n"
            "<region> key=38 lovel=91 hivel=127 sample=snare_hard.wav\n"
            "<region> key=36 lovel=1 hivel=60 sample=kick_soft.wav\n"
            "<region> key=36 lovel=61 hivel=127 sample=kick_hard.wav\n"
            "<region> key=42 lovel=1 hivel=64 sample=hat_soft.wav\n"
            "<region> key=42 lovel=65 hivel=127 sample=hat_hard.wav\n");

        SessionPlayerPatch::calibrateKitFromSfz("gm", sfz);
        const auto snareCurve = SessionPlayerPatch::pieceCurvesFor("gm")[static_cast<std::size_t>(DrumPiece::snare)];

        // The corpus quantiles the calibration reads for the snare: the first family with snare
        // hits gives the soft end (ghost pool q10) and the loud end (mean of backbeat slots 4 and 12 q90).
        const auto& stats = GrooveStats::shared();
        int family = -1;

        for (int f = 0; f < stats.numFamilies() && family < 0; ++f)
            if (stats.pieceHitCount(f, GroovePiece::snare, 0) + stats.pieceHitCount(f, GroovePiece::snare, 4)
                + stats.pieceHitCount(f, GroovePiece::snare, 8) + stats.pieceHitCount(f, GroovePiece::snare, 12) > 0)
                family = f;

        int softQ10 = 0;
        int loudQ90 = 0;

        if (family >= 0)
        {
            softQ10 = static_cast<int>(std::lround(stats.ghostVelocityQuantile(family, 0.10)));
            const int backA = static_cast<int>(std::lround(stats.quantile(family, GroovePiece::snare, 4, 0.90)));
            const int backB = static_cast<int>(std::lround(stats.quantile(family, GroovePiece::snare, 12, 0.90)));
            loudQ90 = (backA > 0 && backB > 0) ? (backA + backB) / 2 : juce::jmax(backA, backB);
        }

        bool monotone = true;
        int previous = 0;

        for (int velocity = 1; velocity <= 127; ++velocity)
        {
            const int played = snareCurve.map(velocity);
            monotone = monotone && played >= previous;
            previous = played;
        }

        const int loudPlayed = snareCurve.map(127);
        const int loudQ90Played = snareCurve.map(loudQ90);
        const int softPlayed = snareCurve.map(1);
        const int softQ10Played = snareCurve.map(softQ10);

        // The loud end: above the loud quantile when the corpus has one below 127. The corpus family
        // the calibration reads can saturate at 127, so then the top layer's edge must play at 127.
        const bool loudEndOk = loudQ90 > 1 && loudQ90 < 127 ? loudPlayed > loudQ90Played : loudPlayed == 127;

        folder.deleteRecursively();
        check("DrummerV2a_SfzKitCalibrationKeepsVelocityEndsApart (velocity 1 plays " + juce::String(softPlayed)
                  + ", q10 " + juce::String(softQ10) + " plays " + juce::String(softQ10Played)
                  + "; velocity 127 plays " + juce::String(loudPlayed) + ", q90 " + juce::String(loudQ90)
                  + " plays " + juce::String(loudQ90Played) + "; monotone " + (monotone ? "yes" : "no") + ")",
              family >= 0 && softQ10 > 1 && snareCurve.points.size() >= 3 && softPlayed < softQ10Played
                  && loudEndOk && monotone);
    }

    // 7. Moeller hat contour, mean beat versus e/a hats, and the rebound taper.
    {
        auto r = requestFor ("rock", 4);
        r.fills = 0.0;

        const auto notes = DrummerGenerator::generate (r);
        const auto hats = notesOfPitch (notes, 42);

        std::vector<double> hatVelocities;
        std::vector<double> onBeat;
        std::vector<double> offBeat;

        for (const auto& hat : hats)
        {
            hatVelocities.push_back (static_cast<double> (hat.velocity));
            const auto index = std::llround (hat.startBeats * 4.0);

            if (index % 4 == 0)
                onBeat.push_back (static_cast<double> (hat.velocity));
            else if ((index % 2) != 0)
                offBeat.push_back (static_cast<double> (hat.velocity));
        }

        const bool spread = sampleSd (hatVelocities) >= 16.0;
        const bool contour = meanOf (onBeat) - meanOf (offBeat) >= 15.0;

        // Taper: the same seed at humanize 0 and 1 differs by 6 on each close second hit.
        auto tight = requestFor ("rock", 4);
        tight.fills = 0.0;
        tight.bpm = 150.0;
        tight.humanize = 0.0;
        const auto a = notesOfPitch (DrummerGenerator::generate (tight), 42);
        tight.humanize = 1.0;
        const auto b = notesOfPitch (DrummerGenerator::generate (tight), 42);

        int pairs = 0;
        int tapered = 0;

        if (a.size() == b.size())
        {
            const double msPerBeat = 60000.0 / 150.0;

            for (std::size_t k = 1; k < a.size(); ++k)
            {
                const double gapMs = (a[k].startBeats - a[k - 1].startBeats) * msPerBeat;

                if (gapMs < 120.0)
                {
                    ++pairs;

                    if (a[k].velocity - b[k].velocity >= 6)
                        ++tapered;
                }
            }
        }

        const bool taper = pairs >= 10 && static_cast<double> (tapered) >= 0.70 * static_cast<double> (pairs);

        check ("DrummerV2a_MoellerHatsAndReboundTaper", spread && contour && taper);
    }

    // 8. Never more than two hand pieces in a 15 ms window, and no crash or tom with a
    //    hat or ride within 15 ms.
    {
        bool ok = true;
        const double bpm = 120.0;

        for (const char* style : { "rock", "funk", "pop", "jazz", "ballad" })
        {
            for (std::uint32_t seed = 1; seed <= 10; ++seed)
            {
                auto r = requestFor (style, 4);
                r.fills = 0.7;
                r.fillComplexity = 0.6;
                r.seed = seed;

                const auto notes = DrummerGenerator::generate (r);

                std::vector<double> handMs;
                std::vector<double> sensitiveMs;
                std::vector<double> hatRideMs;

                for (const auto& note : notes)
                {
                    const double ms = note.startBeats * 60000.0 / bpm;

                    if (isHandPitch (note.pitch))
                        handMs.push_back (ms);

                    if (isCrashOrTomPitch (note.pitch))
                        sensitiveMs.push_back (ms);

                    if (isHatOrRidePitch (note.pitch))
                        hatRideMs.push_back (ms);
                }

                for (double ms : handMs)
                {
                    int inWindow = 0;

                    for (double other : handMs)
                        if (other >= ms - 1e-9 && other <= ms + 15.0 + 1e-9)
                            ++inWindow;

                    if (inWindow > 2)
                        ok = false;
                }

                for (double ms : sensitiveMs)
                    for (double other : hatRideMs)
                        if (std::abs (other - ms) <= 15.0)
                            ok = false;
            }
        }

        check ("DrummerV2a_FourLimbsNeverExceeded", ok);
    }

    // 9. Shared pocket: no backbeat flam, correlated hat drift, RMS in range.
    {
        bool autocorrOk = true;
        bool rmsOk = true;
        bool flamMeanOk = true;
        bool flamMaxOk = true;
        int shared = 0;

        for (double bpm : { 90.0, 160.0 })
        {
            for (double feel : { 0.8, -0.8 })
            {
                auto r = requestFor ("rock", 16);
                r.bpm = bpm;
                r.humanize = 0.5;
                r.feel = feel;
                r.fills = 0.0;

                const auto notes = DrummerGenerator::generate (r);
                const auto context = contextFor (r);
                const double msPerBeat = 60000.0 / bpm;
                const double feelMs = context.feelOffsetMs();

                std::vector<double> devs;
                std::vector<const DrumNote*> closedHats;

                for (const auto& note : notes)
                    if (note.pitch == 42)
                        closedHats.push_back (&note);

                for (const auto* hat : closedHats)
                {
                    const double grid = std::round (hat->startBeats * 4.0) / 4.0;
                    devs.push_back ((hat->startBeats - grid) * msPerBeat + feelMs);
                }

                const double m = meanOf (devs);
                double num = 0.0;
                double den = 0.0;
                double sumSq = 0.0;

                for (std::size_t i = 0; i < devs.size(); ++i)
                {
                    sumSq += devs[i] * devs[i];
                    den += (devs[i] - m) * (devs[i] - m);

                    if (i + 1 < devs.size())
                        num += (devs[i] - m) * (devs[i + 1] - m);
                }

                const double lag1 = den > 0.0 ? num / den : 0.0;
                const double rms = devs.empty() ? 0.0 : std::sqrt (sumSq / static_cast<double> (devs.size()));

                autocorrOk = autocorrOk && lag1 >= 0.25 && lag1 <= 0.80;
                rmsOk = rmsOk && rms >= 2.0 && rms <= 10.0;

                std::vector<double> flams;

                for (const auto& snare : notes)
                {
                    if (snare.pitch != 38 || snare.articulation != "accent")
                        continue;

                    const double grid = std::round (snare.startBeats * 4.0) / 4.0;

                    for (const auto* hat : closedHats)
                    {
                        if (std::abs (std::round (hat->startBeats * 4.0) / 4.0 - grid) < 1e-6)
                        {
                            const double snareMs = (snare.startBeats - grid) * msPerBeat;
                            const double hatMs = (hat->startBeats - grid) * msPerBeat;
                            flams.push_back (std::abs (snareMs - hatMs));
                            break;
                        }
                    }
                }

                shared += static_cast<int> (flams.size());

                double maxFlam = 0.0;

                for (double flam : flams)
                    maxFlam = std::max (maxFlam, flam);

                flamMeanOk = flamMeanOk && (flams.empty() || meanOf (flams) <= 8.5);
                flamMaxOk = flamMaxOk && maxFlam <= 12.0;
            }
        }

        check ("DrummerV2a_CorrelatedPocketNoBackbeatFlam",
               shared > 0 && autocorrOk && rmsOk && flamMeanOk && flamMaxOk);
    }

    // 10. Fills stay local, vary in shape across seeds, and rise by at least 20 units. N7A2 caps a fill note at
    // base + 8, so a rules fill rises at most 26 units (it was 40); the floor is 20 to leave room for the later passes.
    {
        auto plain = requestFor ("rock", 8);
        plain.fills = 0.0;
        plain.seed = 4242;

        auto filled = plain;
        filled.fills = 0.8;

        const auto withoutFills = DrummerGenerator::generate (plain);
        const auto withFills = DrummerGenerator::generate (filled);

        std::set<int> fillBars;
        std::set<int> crashBars;

        for (const auto& note : withFills)
        {
            const int bar = static_cast<int> (std::floor ((note.startBeats + 1e-9) / 4.0));

            if (note.articulation.startsWith ("fill") || note.articulation == "pedal")
                fillBars.insert (bar);

            if (note.articulation == "crash")
                crashBars.insert (bar);
        }

        bool localOk = true;

        for (int bar = 0; bar < 8; ++bar)
        {
            if (fillBars.count (bar) > 0 || crashBars.count (bar) > 0)
                continue;

            const auto a = notesInBar (withoutFills, bar);
            const auto b = notesInBar (withFills, bar);

            if (DrummerGenerator::notesToCanonicalText (a) != DrummerGenerator::notesToCanonicalText (b))
                localOk = false;
        }

        std::set<juce::String> shapes;
        int descend = 0;
        int fillCount = 0;
        bool spanOk = true;

        for (std::uint32_t seed = 1; seed <= 10; ++seed)
        {
            auto r = filled;
            r.seed = seed;

            const auto notes = DrummerGenerator::generate (r);

            for (int bar = 0; bar < 8; ++bar)
            {
                int lowest = 1000;
                int highest = -1000;
                juce::String shape;

                for (const auto& note : notes)
                {
                    if (! note.articulation.startsWith ("fill")
                        || static_cast<int> (std::floor ((note.startBeats + 1e-9) / 4.0)) != bar)
                        continue;

                    // N7B: a micro setup (one hat or kick note before a section change) is not a fill shape.
                    if (articulationPart (note.articulation, 1) == "micro")
                        continue;

                    shape = articulationPart (note.articulation, 1);
                    lowest = std::min (lowest, note.velocity);
                    highest = std::max (highest, note.velocity);
                }

                if (shape.isEmpty())
                    continue;

                ++fillCount;
                shapes.insert (shape);

                if (shape == "descend")
                    ++descend;

                if (highest - lowest < 20)
                    spanOk = false;
            }
        }

        // N7B4: a phrase fill picks from two shapes (snare build, and kick and snare for rock and punk), so a
        // phrase-only region shows two; the full set of shapes is kept for transitions.
        const bool varied = shapes.size() >= 2
                            && fillCount > 0
                            && static_cast<double> (descend) < 0.40 * static_cast<double> (fillCount);

        check ("DrummerV2a_FillsAreLocalAndVaried (local " + juce::String (localOk ? 1 : 0) + " shapes "
                   + juce::String (static_cast<int> (shapes.size())) + " fills " + juce::String (fillCount)
                   + " descend " + juce::String (descend) + " span " + juce::String (spanOk ? 1 : 0) + ")",
               localOk && varied && spanOk && ! fillBars.empty());
    }

    // 11. The piece mask mutes pieces; a full mask changes nothing.
    {
        auto r = requestFor ("rock", 4);
        r.fills = 0.0;

        const auto all = DrummerGenerator::generate (r);

        r.pieceMask = 0xffffffffu;
        const bool fullMaskSame = DrummerGenerator::notesToCanonicalText (DrummerGenerator::generate (r))
                                  == DrummerGenerator::notesToCanonicalText (all);

        const juce::uint32 hatsOff = ~((1u << static_cast<unsigned int> (DrumPiece::hatClosed))
                                       | (1u << static_cast<unsigned int> (DrumPiece::hatOpen)));
        r.pieceMask = hatsOff;

        const auto masked = DrummerGenerator::generate (r);
        bool noHats = true;

        for (const auto& note : masked)
            if (note.pitch == 42 || note.pitch == 46)
                noHats = false;

        check ("DrummerV2a_PieceMaskMutesPieces", fullMaskSame && noHats && ! masked.empty() && ! all.empty());
    }
}

} // namespace kantus::tests
