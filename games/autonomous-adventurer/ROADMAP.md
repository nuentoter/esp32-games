# Development handoff

Goal: an original pocket-sized fantasy RPG with an autonomous character and
meaningful one-button guardian intervention. Do not develop Pocket Fishing
or Nomad until the user chooses to move to them.

## v0.1 — initial playable core
- [x] Board profile for the confirmed IdeaSpark 1.9-inch TFT.
- [x] Deterministic seeded world and decision/turn model.
- [x] Travel, hunger, recovery, encounters, leveling, treasure and gear.
- [x] Landscape, map and session journal views with tiny procedural pixel art.
- [x] Debounced tap vs hold control and periodic NVS checkpoint.
- [x] 100,000 native deterministic simulation turns tested.
- [ ] ESP32 toolchain build and physical board validation (display offsets,
      inversion, buttons, upload port, power-cycle save restoration).

## v0.2 — meaningful autonomy
- Separate character goals, traits and needs from the player's intent.
- Named settlements and landmarks; meaningful directional map exploration.
- Introduce event decisions with a pause/timeout and one-button selection.
- Add inventory slots, item definitions, weapon and armor modifiers.

## v0.3 — a living world
- Persistent event journal, NPC relationships, quests and item histories.
- Distinct encounters, actual combat choices, camps and resource gathering.
- Original pixel-art sprites and day/night/weather changes.
- Improve exploration pacing, legibility, and memory/flash usage.

## v0.4 — beta
- Versioned/checksummed save serialization and migration tests.
- User-selectable pacing, optional screen dimming, explicit save feedback.
- Stress tests, power cycle tests, real board playtesting.
- Document known quirks and build a release firmware binary.

Design boundaries: no extra electronics, no online dependency in this game,
low RAM use, no copying proprietary game assets, preserve player intervention
without turning the adventure into direct movement control. Off-power
progression is not implemented; real elapsed time cannot be inferred after
complete power loss without a reliable time source.
