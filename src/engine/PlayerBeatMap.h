#pragma once

#include <tracktion_engine/tracktion_engine.h>

namespace kantus::playerbeats {

namespace te = tracktion;

/**
    Converts between the two beat units of one Edit.

    Kantus keeps Tracktion's engine behaviour where one engine beat is one time signature
    denominator unit, so in 6/8 an engine beat is an eighth note and a bar is six engine
    beats. Clip positions, markers, chords, the ruler and the bar map all use engine beats.

    Session Player code works in quarter beats measured from the edit start, where a 6/8 bar
    is three quarter beats and 7/8 is 3.5. Convert once where player code meets the edit;
    do not pass a quarter beat value to an engine time call.

    All four helpers use the time signature list of the sequence. They are exact across mixed
    meters, and identity when every time signature has a denominator of 4.
*/

/** Engine beat on the edit timeline to quarter beats from the edit start. */
double engineToQuarter (const te::TempoSequence& sequence, double engineBeat);

/** Quarter beats from the edit start back to an engine beat on the edit timeline. */
double quarterToEngine (const te::TempoSequence& sequence, double quarterBeat);

/** Quarter length of the span that starts at engineStart and lasts engineLength engine beats. */
double engineSpanToQuarters (const te::TempoSequence& sequence, double engineStart, double engineLength);

/** Engine length of the span that starts at quarterStart and lasts quarterLength quarter beats. */
double quarterSpanToEngine (const te::TempoSequence& sequence, double quarterStart, double quarterLength);

} // namespace kantus::playerbeats
