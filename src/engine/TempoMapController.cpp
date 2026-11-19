#include "engine/TempoMapController.h"

#include "engine/TempoGrid.h"

#include <algorithm>
#include <cmath>

// RED stage stub: the public contract exists, the behaviour does not.
// Every mutating command reports notImplemented and the map reports no points,
// so src/tests/TempoSelfTests.cpp fails. The GREEN commit replaces this file.

namespace kantus {

TempoMapController::Result TempoMapController::Result::success(const juce::String& id,
                                                               const juce::String& text,
                                                               bool didMerge,
                                                               int index)
{
    Result r;
    r.ok = true;
    r.commandId = id;
    r.message = text;
    r.merged = didMerge;
    r.pointIndex = index;
    return r;
}

TempoMapController::Result TempoMapController::Result::failure(const juce::String& id,
                                                               const juce::String& code,
                                                               const juce::String& text)
{
    Result r;
    r.ok = false;
    r.commandId = id;
    r.errorCode = code;
    r.message = text;
    return r;
}

TempoMapController::TempoMapController(te::Edit& e) : edit(e)
{
}

bool TempoMapController::isValidBpm(double bpm) noexcept
{
    return std::isfinite(bpm) && bpm >= kMinBpm && bpm <= kMaxBpm;
}

bool TempoMapController::isValidDenominator(int denominator) noexcept
{
    switch (denominator) {
        case 1:
        case 2:
        case 4:
        case 8:
        case 16:
        case 32:
            return true;
        default:
            return false;
    }
}

bool TempoMapController::isValidNumerator(int numerator) noexcept
{
    return numerator >= kMinNumerator && numerator <= kMaxNumerator;
}

double TempoMapController::clampBpm(double bpm) noexcept
{
    if (!std::isfinite(bpm))
        return 120.0;
    return std::clamp(bpm, kMinBpm, kMaxBpm);
}

int TempoMapController::clampNumerator(int numerator) noexcept
{
    return std::clamp(numerator, kMinNumerator, kMaxNumerator);
}

juce::Array<int> TempoMapController::getSupportedDenominators()
{
    return { 1, 2, 4, 8, 16, 32 };
}

std::vector<TempoMapController::TempoPoint> TempoMapController::getTempoPoints() const
{
    return {};
}

std::vector<TempoMapController::SignaturePoint> TempoMapController::getSignaturePoints() const
{
    return {};
}

int TempoMapController::getNumTempoPoints() const
{
    return 0;
}

int TempoMapController::getNumSignaturePoints() const
{
    return 0;
}

double TempoMapController::getBpmAtBeat(double) const
{
    return 0.0;
}

double TempoMapController::getBpmAtTime(te::TimePosition) const
{
    return 0.0;
}

TempoMapController::SignaturePoint TempoMapController::getSignatureAtBeat(double) const
{
    return {};
}

TempoMapController::SignaturePoint TempoMapController::getSignatureAtTime(te::TimePosition) const
{
    return {};
}

int TempoMapController::getBarNumberForBeat(double) const
{
    return 0;
}

double TempoMapController::getBeatForBarNumber(int) const
{
    return -1.0;
}

double TempoMapController::getBarStartBeatForBeat(double) const
{
    return -1.0;
}

int TempoMapController::findTempoIndexAtBeat(double) const
{
    return -1;
}

int TempoMapController::findSignatureIndexAtBeat(double) const
{
    return -1;
}

TempoMapController::Result TempoMapController::setTempoAtBeat(double, double, float)
{
    return Result::failure("kantus.tempo.add", "notImplemented", "Tempo map editing is not implemented yet.");
}

TempoMapController::Result TempoMapController::setTempoAtIndex(int, double, float)
{
    return Result::failure("kantus.tempo.setBpm", "notImplemented", "Tempo map editing is not implemented yet.");
}

TempoMapController::Result TempoMapController::moveTempoPoint(int, double)
{
    return Result::failure("kantus.tempo.move", "notImplemented", "Tempo map editing is not implemented yet.");
}

TempoMapController::Result TempoMapController::removeTempoPoint(int)
{
    return Result::failure("kantus.tempo.remove", "notImplemented", "Tempo map editing is not implemented yet.");
}

TempoMapController::Result TempoMapController::setSignatureAtBeat(double, int, int)
{
    return Result::failure("kantus.timeSignature.add", "notImplemented",
                           "Tempo map editing is not implemented yet.");
}

TempoMapController::Result TempoMapController::setSignatureAtIndex(int, int, int)
{
    return Result::failure("kantus.timeSignature.set", "notImplemented",
                           "Tempo map editing is not implemented yet.");
}

TempoMapController::Result TempoMapController::moveSignaturePoint(int, double)
{
    return Result::failure("kantus.timeSignature.move", "notImplemented",
                           "Tempo map editing is not implemented yet.");
}

TempoMapController::Result TempoMapController::removeSignaturePoint(int)
{
    return Result::failure("kantus.timeSignature.remove", "notImplemented",
                           "Tempo map editing is not implemented yet.");
}

juce::StringArray TempoMapController::getCommandIds()
{
    return { "kantus.tempo.add",
             "kantus.tempo.setBpm",
             "kantus.tempo.move",
             "kantus.tempo.remove",
             "kantus.timeSignature.add",
             "kantus.timeSignature.set",
             "kantus.timeSignature.move",
             "kantus.timeSignature.remove" };
}

juce::var TempoMapController::describeCommands()
{
    auto root = std::make_unique<juce::DynamicObject>();
    root->setProperty("commands", juce::Array<juce::var>());
    return juce::var(root.release());
}

TempoMapController::Result TempoMapController::applyCommand(te::Edit&, const juce::String& commandId,
                                                            const juce::var&)
{
    return Result::failure(commandId, "notImplemented", "Tempo map commands are not implemented yet.");
}

TempoMapController::MusicalSnapshot TempoMapController::captureMusicalPositions() const
{
    return {};
}

void TempoMapController::restoreMusicalPositions(const MusicalSnapshot&)
{
}

int TempoMapController::findTempoIndexAtBeatInternal(double) const
{
    return -1;
}

int TempoMapController::findSignatureIndexAtBeatInternal(double) const
{
    return -1;
}

void TempoMapController::normaliseOrder()
{
}

} // namespace kantus
