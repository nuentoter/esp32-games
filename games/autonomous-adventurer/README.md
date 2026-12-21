# Autonomous Adventurer — v0.7

A living pocket RPG. An independent adventurer explores a seeded landscape,
forages, fights wildlife, enters ruins, discovers relics, improves equipment and
makes survival decisions. The player is a guardian, not a direct controller.

## Hardware
IdeaSpark ESP32 with 1.9-inch 170x320 ST7789 display, landscape 320x170.
No extra components, PSRAM, SD card, internet, or battery-backed clock required.
SPI MOSI 23, SCLK 18, CS 15, DC 2, RST 4, backlight 32. BOOT (GPIO0)
and the optional rear KEY21 (GPIO21) act as the same control. Do not hold BOOT
while resetting unless entering flash mode. If your revision lacks KEY21,
set EXTRA_BUTTON=-1 in platformio.ini. TFT_INVERT controls display inversion.

## Build and flash on Linux

From the repository root:

    cd games/autonomous-adventurer
    pio run
    pio run -t upload
    pio device monitor

If automatic port detection fails, check pio device list, then e.g.
pio run -t upload --upload-port /dev/ttyUSB0. Close competing serial monitors.
Flashing replaces the current application. Do not erase flash when upgrading
if you want to keep your existing adventure.

## Controls
- Tap: cycle landscape, local map, character, equipment, journal.
- Hold at least 650 ms, then release: cycle guardian advice (free roam,
  rest, food, return home). The current autonomous goal and advice alternate
  in the footer. Needs and personality guide the character during free roam.
- During an encounter: tap to switch between the two choices; hold to confirm.
  If left alone, the selected option resolves automatically after about
  12 seconds. Its initial selection is personality- and condition-dependent.
- The gold outline on the map marks the adventurer's current tile.

## What's new
- Stable generated name, background, cloak color and four personality traits:
  courage, curiosity, caution and greed.
- Needs- and trait-based autonomous goals, plus terrain-aware route choice.
- Coordinate-specific location names, with Hearthhaven as home.
- Wildlife encounters and optional ruin exploration, with risks and rewards.
- Separate weapon and armor progression, charms with passive effects, relics.
  Villages purchase affordable upgrades automatically; relics improve charms.
  Leaf charms aid foraging, bone charms aid combat, Moonstones aid rest.
- Latest 12 event entries persist (five displayed), including day and location
  internally. Ruin count measures entries, not unique places discovered.
- New character/equipment screens, walking poses and campfire sprite.

## Persistence
v0.2 reads and validates the v0.1 state, retains its seed, RNG, location,
statistics and gear (mapped to both weapon and armor), and writes a distinct
state2 key. The original v0.1 key is left intact. The stored state is 256 bytes
on the tested layout. Periodic saves occur approximately once a minute;
sudden power loss can lose recent progress. If the newer state is invalid it
can recover the old v0.1 checkpoint if available. If neither is valid it starts
a new adventure. Progress pauses while power is disconnected.

## Tests
    g++ -std=c++11 -Wall -Wextra -Werror -Iinclude tests/world_test.cpp -o /tmp/adventure-test
    /tmp/adventure-test

See ROADMAP.md for the working development handoff.

## v0.3 companion expansion

A ruin's Enter choice now queues one persistent phone expedition, instead of
immediate ruin loot. The adventurer keeps moving; no additional ruins stack.
Connect an Android phone via Bluetooth Classic to see the full adventure
snapshot, 9x9 map, journal, and guardian commands (including seeking ruins
or towns). Play the generated Rune Vault mini-game offline after syncing,
then reconnect to submit the route and claim rewards.

The ESP32 validates routes and atomically saves a successful claim; stale and
duplicate claims cannot grant duplicate rewards. v0.1/v0.2 saves are migrated
into a separate state3 NVS key. Do not erase flash. The huge_app partition
profile accommodates the Bluetooth library on a 4 MB ESP32; it retains the
standard NVS partition location. The firmware display shows a pending ruin
when one is available.

See [Android companion setup](companion/README.md) and
[Bluetooth protocol](companion/PROTOCOL.md). The APK build is part of GitHub
Actions. This firmware and app require real device validation.

## v0.4–v0.6 combined upgrade

The physical v0.3 firmware/app has been confirmed by the user. This update
adds a 16-record settlement ledger with supplies, reputation, recurring
named NPCs, friendships/rivalries (wary residents) and traveling companions;
one persistent town quest, weather and seasons, gear wear, quality and
repair. Six kinds of ruin expeditions share the same single persistent
slot. Complete the maze, cipher, lock, guardian duel, fishing or forge
challenge on the phone; the ESP32 verifies its action transcript and
awards rewards atomically. All continue to work offline after synchronization.

New procedural pixel art on the device uses the same 160x85 RGB565 canvas,
including terrain-specific structures, seasonal palettes, parallax-like
backgrounds, weather, equipment poses and campfire effects. The phone has
a world tab, a terrain-symbol atlas and styled sections. The graphics still
need physical screen inspection and frame pacing measurements.

Existing v0.1/0.2/0.3 saves are migrated to a separate state6 key. Pending
v0.3 mazes remain mazes with their original ID and seed. Update both firmware
and phone app; a v0.3 app cannot play the new expedition types. Do not erase
flash. See companion/README.md for APK installation details.

## v0.7 — A Life Worth Following

The same world now spans generations. Each character starts in their
late teens or early twenties, and ages one year every 120 simulated days
(30 days per season). Their traits can evolve after victories, setbacks,
discoveries and fulfilled quests; personal ambitions change as completed.
Lifetime titles, birthdays, milestones and previous adventurers appear on
the new ESP32 Life screen and Android Life tab.

A character may purchase a cottage and improve it into a hearth house or
manor after earning sufficient funds and reputation. Home advice and
rescue now use the estate location. Pets (dog, cat or fox) have a name,
bond and food needs, can assist foraging, and settle at home after eight
simulated years. Town quests can run through three sequential stages.
A trained successor inherits the family surname, world seed, home,
settlement records, surviving pet, a share of gold and worn heirloom gear,
but starts at level 1 with their own personality. The six most recent
retired adventurers and sixteen lifetime milestones are retained.

Retirement is autonomous around ages 58–62 (courage-dependent), or can
be suggested from the app at age 50+. The character returns home and
retires there. Five in-game days after retirement, the successor begins
automatically, or the phone can request it earlier. A pending expedition
blocks succession until claimed; it never expires or stacks. The old
adventurer receives its reward. IDs and completed-claim ledger persist
across generations. Lifetime state is saved in state7 (936 bytes).
Existing v0.6 saves migrate without changing their character or expedition;
the age clock starts at migration, since v0.6 had no recorded age.

For current controls and APK setup see companion/README.md. The world
does not advance with power removed. This is a trained heir system,
not a simulated romance/biological family or real-time clock.
