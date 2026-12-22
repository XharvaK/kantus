# Find a sound

In this order, and stop at the first that fits:

1. **A Magenta player's style in words** (`live.set`), when Magenta plays the part.
2. **A patch:** `library.listPatches`, then `library.loadPatch`. A complete sound: instrument, effects and sends. The regions stay.
3. **A preset** in a plugin: `plugin.listPresets`, then `plugin.loadPreset`.
4. **One to four controls** after that: `plugin.listParams` to read their names as they are now, then `plugin.setParams`. Filter, release, chorus and reverb do most of the work.

Never build a sound from a plugin's empty start preset by setting dozens of parameters.

- A chain of effects that Doc built stays, unless Doc asks for another sound on that track.
- For arpeggios, chords from one finger, or a fixed scale: `plugin.insert` with `kantusArpeggiator`, `kantusChordTrigger` or `kantusMidiTransposer`. They go in front of the instrument by themselves.
- What there is: `Content/INDEX.md` for the patches, `INDEX.md` for the plugins.

## Notes on a new plugin

When Kantus reports new plugins and nothing plays or records, write an `Overview.md` for each one that has none, with `kantus_cap_write_overview`. Read its `PARAMETERS.md` and `PRESETS_INDEX.md`, then say in 15 to 30 lines what it is good for, its best groups of presets, the few controls that matter, and when to take it instead of a sound from Kantus. The other files in its folder are written by Kantus. Leave them alone.
