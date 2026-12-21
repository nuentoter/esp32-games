# Pocket Fishing development handoff

Goal: a small original relaxing fishing gadget with genuine collection and
skill progression. Maintain a single-button UX, compact saves, no external
hardware and compatibility with the tested IdeaSpark profile. Standalone
firmware: do not couple its save schema or loop to Autonomous Adventurer.

- v0.1: core cast/hook/reel, 32 fish, six waters, time/weather, four baits,
  equipment upgrades, collectible personal records, pixel landscapes, NVS.
- v0.2: water-specific ambience and ecology; stronger visual timing cues;
  seasonal behavior, bait descriptions, improved fish silhouettes and records.
- v0.3: fishing contracts/requests, additional waters and tackle variety;
  unlockable lure collection, special fish encounters.
- v0.4: polish and optional phone companion only if requested; core game stays
  entirely playable offline on the ESP32.

Pending physical checks: rendering on 170×320 ST7789, active-low button
debounce, hold thresholds, readable UI, tension difficulty, record persistence
after reboot. CI is not a substitute for board testing. Preserve independent
save namespace, version future saves and test migrations.
