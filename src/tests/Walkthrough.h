#pragma once

#include <juce_core/juce_core.h>

namespace kantus::tests {

/** Uses the real app window the way a person does, on demand only (never part of --self-test):

      KantusTests.exe --walk <script.json> <output folder>

    The app runs in a throwaway settings folder without a sound card: a simulated audio thread
    plays in real time and the microphone is a WAV file. Every step goes through the window's own
    mouse, keyboard, focus and menu handling. scripts/walk.ps1 starts it on a Windows desktop of
    its own, so no window appears on the screen and nothing takes the focus.

    When the window stands still for 40 seconds ("hang": seconds beside "size" says otherwise), the
    first such time prints where it is.

    The script is { "size": [1440, 900], "steps": [ ... ] } with one action per step:
      { "shot": "name" }            a picture of every open window
      { "list": "name" }            the visible controls with their text and place
      { "state": "name" }           the session as Auris sees it
      { "click": "Text", "nth": 0, "right": false, "double": false, "hold": 0 }
      { "at": [x, y], "to": [x, y], "right": false, "double": false, "ctrl": false, "shift": false }
      { "key": "ctrl + z" }         a key as JUCE describes it
      { "type": "text" }            into the field that has the focus
      { "item": "Menu item" }       in the open menu; opens a submenu too
      { "run": "kantus.command" }   a command by its id
      { "do": "clip.move", "with": { }, "show": false }  a command of the command service, and what it says
      { "mic": "file.wav" }         the microphone hears this from now on, once
      { "cc": [28, 64, 90] }        controller 28 from a MIDI keyboard, with these values
      { "play": [[60, 90, 400, 500], [-64, 127, 0, 0]] }   notes on a MIDI keyboard: pitch, velocity, how
                                    long it is held, and milliseconds until the next; -64 is the pedal
      { "drop": ["file"], "on": [x, y] }   files dropped on the window
      { "save": "name" }            the song into the output folder, without asking where
      { "open": "name" }            a song saved there
      { "sound": true }             whether anything is heard over the next 0.7 s
      { "magenta": true }           a stand-in Magenta that plays back what it hears
      { "magenta": "real" }         the engine itself, from the user's settings; waits until it is ready
      { "sounds": 74 }              what Listen plays for the first so many of Magenta's sounds that
                                    are not in the output folder yet, into it; "only" names some
      { "tape": "name", "for": 8000 }   records what comes out for so long, into the output folder
      { "damaged": 40, "seed": 1, "of": "name" }   opens the song saved under this name so many times,
                                    each time with a few other things broken in its file, and plays it
      { "damagedSettings": 40, "seed": 1 }   starts Kantus again so many times, each time with other
                                    things broken in the files that hold its settings
      { "auris": { } }              one message from Auris, as the bridge sends it
      { "hear": "file.wav", "notes": false }   prints the tempo, bars, key and chords Kantus finds in it
      { "tempos": "folder", "several": false } prints the tempo of every recording in a folder
      { "monkey": 500, "seed": 1 }  so many random clicks, drags, keys, words and commands; each one
                                    is printed before it happens. It keeps away from what reaches
                                    outside the window: files, the web, devices and the real engine
      { "commands": 500, "seed": 1 }   so many random commands as Auris sends them, each undone and
                                    done again; prints those that leave something behind.
                                    "playing": true keeps the song playing instead, with Cycle, jumps
                                    and undo in between, and prints what breaks the sound
      { "recording": 1, "of": 4, "cycle": false }   records for real, runs one command in the middle and
                                    stops, for every fourth command from the first; prints those that end the
                                    recording and fails for those that lose or cut it
      { "ask": "file.txt" }         prints what the ask line offers first for each line of the file
      { "memory": true }            prints how much memory is in use
      { "wait": 500 }               milliseconds
      { "until": "Text", "for": 10000 }   until a control with this text can be used
    Every step may have "note", which is printed. A step that can't be done prints FAIL and the
    walk goes on. Returns the number of failed steps. */
int runWalkthrough(const juce::StringArray& args);

} // namespace kantus::tests
