# Skill: Komites Live Players

Job: Set up, steer and keep takes from Kantus's Komites players: audio tracks whose part a model plays live, listening to the rest of the song (or to Doc's input while jamming) about a quarter of a second ahead of the beat.

---

## What a Komites player is

- An **audio track** with a role (`bass`, `drums` or `other`) and a style: a preset (such as `bass_slap`, `drums_funk`, `keys_rhodes`, `gtr_funk`, `world_saz`) or a free-text style (`"jazz upright double bass, walking"`).
- It **plays only while live**: its input monitoring (I) is on and the engine is ready. Nothing is generated ahead of time and nothing is stored but takes.
- It **hears** every other track except players and buses, unless its `listensTo` names tracks (or is `["none"]`).
- **Takes** come from passes: with the player armed (R) and the transport recording, every pass (every lap of a cycle) becomes a take. Without R, `live.keepLast` keeps the last pass (the newest complete lap when cycling).
- **Jam**: with the transport stopped, `live.jam` lets players answer Doc's live input; `live.jamKeep` keeps the last N seconds as a "Jam input" track and a take on the player, in one undo step.
- **Section and lap styles:** a player can change style, or fall silent (Tacet), on a section of the arrangement, and play a different style on each lap of a cycle. The change lands on the section's or lap's first beat.
- Up to **two players live at once** when Doc's settings allow two voices; otherwise one plays and the others wait.

## Mode & Guardrails

- **Requires:** `RW` for `live.create`, `live.set`, `live.sectionStyle`, `live.keepLast`, `live.jam`, `live.jamKeep` and `mixer.set`. `live.status` works in `RO`.
- **Read before writing:** run `live.status` first. If the engine is not `ready`, say so plainly (starting, failed, or off) and don't promise sound.
- **Doc's controls are Doc's:** if a player's settings were changed by hand this session, change only what Doc asked for.
- **No writes while recording:** never change a player while `transport.recording` is true, except when Doc asks for it in that moment.

---

## Verified Commands (Live Now)

- **Status:** `live.status` (engine state, frame time, late frames; every player with its track, preset, role and live state).
- **Create:** `live.create` (`preset`, or `role` with an optional `style`; optional `name`). It creates the track only; it never starts the engine.
- **Steer:** `live.set` (`trackId` and any of: `role`, `style`, `styleLevels` 1-12, `follow` 0-3, `styleAmount` 0-4, `variation` 0.6-1.4, `roleStrength` 0-6, `range` 5-100, `tacet`, `tighterStyle`, `mirror` -1 to 1, `mirrorMode` `guided` or `classic`, `coarseStyle` and `fineStyle` -1 to 1, `styleLink`, `cutoff` 0-12, `memory` 0.5-1, `nudge` (three values), `wander`, `listenFirstFrames`, `listensTo`, `lapStyles`: up to four styles played in turn, one per cycle lap; an empty list clears them).
- **Per section:** `live.sectionStyle` (`trackId`, `section` as a marker's name or number from `marker.list`, then `style`, `tacet`, or `clear: true` to drop the section's entry). `live.create` also takes `sections`: a list of `{section, style, tacet}`.
- **Live, arm and record:** `mixer.set` (`trackId`, `monitor` for live, `arm` for takes), `transport.play`, `transport.record`, `transport.stop`.
- **Keep:** `live.keepLast` (`trackId`), `live.jam` (`on`), `live.jamKeep` (`trackId`, `seconds`).
- **Song structure:** `marker.list`, `chord.list`, `cycle.set`, `cycle.toggle`, `state.summary`, `snapshot.save`, `ui.highlight`.

---

## Step-by-Step Procedure

1. **Check the room:** `live.status` and `state.summary`. Note which tracks exist, which players are live, and whether the engine is ready.
2. **Create what's missing:** one `live.create` per part, by preset when one fits, else by role and style. Name it for its part when two players share a role.
3. **Point its ears:** leave `listensTo` empty for the whole song; name tracks when it should follow one part (a bass player following only the drums and the hum). Never point a player at itself.
4. **Shape the feel:** `follow` (how closely it plays off what it hears), `styleAmount` (how firmly it keeps to the style), `variation` (how far each pass strays). Change one or two at a time, by small steps.
   - **By section:** when Doc wants the chorus to lift or the intro to wait, use `live.sectionStyle` on that section rather than changing the player's own style.
   - **Two contrasting takes:** set two `lapStyles`, Cycle over the bars, arm and record two laps: each lap is a take in its own style.
5. **Go live:** `mixer.set` with `monitor: true`. With Cycle on over the section and the transport playing, the player answers each lap.
6. **Keep the good passes:** arm with `mixer.set` `arm: true` and record for a take per pass; or keep the last pass with `live.keepLast`. In a stopped-transport jam, `live.jamKeep` with the seconds Doc wants.
7. **Say what changed** in one or two sentences: the player, the style, what it listens to, and where its takes are.

---

## Done Check

- `live.status` showed the engine state before any promise of sound.
- Every new player has a role and a style that fit the part Doc asked for.
- Players listen to what they should, and to themselves never.
- Takes Doc wanted are on the player track (or the jam's input track is above it).
