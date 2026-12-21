# Autonomous Adventurer — version 0.7

Original one-button autonomous fantasy RPG for IdeaSpark ESP32 1.9" with
Android companion. The ESP32 is authoritative; phone adds interaction and
offline expeditions, never a replacement simulation.

## Completed milestones

- v0.1: hardware-validated display, button, seeded world and persistence.
- v0.2: personality, autonomous goals, named locations, equipment and encounters.
- v0.3: Android companion, Bluetooth Classic SPP, single pending Rune Vault.
  User confirmed physical firmware and phone operation.
- v0.4: persistent 16-settlement ledger, NPC relationship and reputation,
  local supply and market prices, companion recruitment, one town quest,
  seasonal weather and temperature, equipment quality/durability/repair,
  acquisition histories and migration.
- v0.5: six expedition types (maze, rune cipher, clockwork lock, tactical
  guardian duel, tension fishing, tempering forge), all offline playable after
  sync and authoritative transcript validation. One shared pending slot.
- v0.6: layered pixel landscape, original terrain sprites, distinct buildings
  and ruins, weather particles, stars, moon, seasonal colors, walking poses,
  visible gear, campfire, world page, improved companion styling and atlas.

## Acceptance and limitations

Native tests: old save migration, 100,000 simulated turns, 100 seeded mazes,
500 new challenge solutions, reject invalid/duplicate claims, bounded town
ledger, quest progression and upgrade/repair. CI compares C++ and Java.
Actual TFT frame pacing/visual polish, Android screen layouts and Bluetooth
integration require physical user playtesting; visual art is procedural,
not yet individually hand-painted. Settlements retain the most recently
visited 16 records, evicting the oldest on overflow. Quests and companions
are currently compact procedural systems, not authored quest chains.
There is only one town quest (separate from the one phone expedition).

## v0.7 — A Life Worth Following

Implemented: 120-day years, stable world and separate successor identity,
evolving personality, ambitions and titles, purchasable/upgradable estate,
named pets and bonds, multi-stage quest chains, retirement and inheritance,
bounded family chronicle, life screen and phone Life tab. Native lifecycle
tests cover V6 migration and eight successions with unchanged world seed,
pending expedition retirement/claim, bounded records, housing and pets.
Physical firmware and Android validation still required. A trained heir
inherits surname and estate; romance/biological families are not simulated.
No real-world offline progression yet.

## v0.8–1.0

Balance and user playtests, accessibility and UI polish, expanded original art,
robust save serialization/checksum, release signing and reproducible APK,
battery and frame-time measurements. No hardware changes required.
