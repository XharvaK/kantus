#pragma once

// Precompiled header for Kantus's own C++ sources (CMake option KANTUS_PCH, Dev speed A-15).
// Every Kantus file parses these JUCE and Tracktion headers; precompiling them once saves that
// parse in each of the ~270 sources. The JUCE and Tracktion module sources skip it (CMakeLists.txt).
// Only headers Kantus already includes belong here: nothing project-specific, so editing a Kantus
// header never rebuilds the precompiled header.

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_dsp/juce_dsp.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <tracktion_engine/tracktion_engine.h>
