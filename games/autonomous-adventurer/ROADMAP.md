# Development handoff

Goal: an original pocket-sized fantasy RPG with an autonomous character and
meaningful one-button guardian intervention. Do not develop Pocket Fishing
or Nomad until the user chooses to move to them.

## v0.1 — playable core (hardware verified)
- [x] Confirmed IdeaSpark 1.9-inch TFT profile; user reported successful upload,
      correct orientation and colors, both gestures, autonomous simulation and
      save restoration.
- [x] Seeded world, travel, hunger, recovery, encounters, leveling, treasure.
- [x] Landscape/map/journal, debounce and NVS checkpoint.
- [x] 100,000 native deterministic turns.

## v0.2 — meaningful autonomy
- [x] Stable identity, background, four traits, goals separate from guardian advice.
- [x] Coordinate-specific location names and terrain-aware movement.
- [x] Timed wildlife/ruin decisions and one-button selection.
- [x] Weapon, armor, charm slots and relic rewards.
- [x] Character/equipment screens, animated walking and campfire.
- [x] Persistent rolling journal and v0.1 save migration.
- [x] Native simulation, migration, encounter, inventory, journal tests.
- [ ] Confirm v0.2 ESP32 upload, display, all five views, encounter controls,
      autonomous timeout, old save migration and persistence on physical board.
- [ ] Tune encounter frequency, progression and character behavior from playtest.

## v0.3 — companion and living world
- [x] Android companion source: Bluetooth SPP, snapshot, map, journal and advice.
- [x] One persistent pending ruin, offline rune maze, validated reward claim.
- [x] Native tests for one-slot behavior, stale/duplicate completion, v0.2 migration.
- [ ] Compile ESP32 and APK, verify Bluetooth numeric pairing, live sync and offline claim on hardware.
- [ ] Cross-language maze test via CI (JDK compiler unavailable locally).
- NPC relationships, quests, unique landmark discovery and item histories.
- Richer event chains and combat choices, camps and resource gathering.
- Distinct original sprites, weather and improved terrain composition.
- Scrollable journal and longer character history.
- Improve exploration pacing, legibility, memory and flash usage.

## v0.4 — beta
- Checksummed serialization and recovery tests across firmware versions.
- User-selectable pacing, optional screen dimming, explicit save feedback.
- Stress tests, power cycle tests, real board playtesting.
- Document quirks and publish release firmware.

Design boundaries: no extra electronics, no online dependency, low RAM use,
original artwork, guardian intervention without direct movement control.
Off-power progression is not implemented; real elapsed time cannot be inferred
after complete power loss without a reliable time source.
