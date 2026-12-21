# Autonomous Adventurer — v0.1

A living pocket RPG. An independent adventurer explores a seeded landscape, forages,
fights wildlife, finds treasure, improves gear and makes survival decisions.
The player is a guardian, not a direct controller.

## Hardware
IdeaSpark ESP32 with 1.9-inch 170x320 ST7789 display, landscape 320x170.
No extra components, PSRAM, SD card, internet, or battery-backed clock required.
SPI MOSI 23, SCLK 18, CS 15, DC 2, RST 4, backlight 32. The BOOT button is
GPIO0; the optional rear KEY21 (where fitted) is GPIO21. Either is treated as
the same control. Do not hold BOOT while resetting unless entering flash mode.
If your revision lacks KEY21, set EXTRA_BUTTON=-1 in platformio.ini.
The inversion setting can be changed in platformio.ini if colors look wrong.

## Build and flash on Linux

From the repository root:

    cd games/autonomous-adventurer
    pio run
    pio run -t upload
    pio device monitor

If automatic port detection fails, use e.g. pio run -t upload --upload-port /dev/ttyUSB0
after checking pio device list. Close any competing serial monitor before uploading.
Flashing replaces the current application on the ESP32; back up existing firmware
or data first if you need it. The game uses its own Preferences namespace.

## Controls
- Tap: cycle landscape, local map, recent journal.
- Hold at least 650 ms, then release: cycle Explore, Recover, Supply, Return.
- The selected intent appears at bottom left and is followed autonomously:
  Recover ends at full health, Supply ends at 14+ food, Return travels toward home.
- Map gold outline marks the adventurer's current tile.

## Prototype behavior
A simulation turn occurs every 3 seconds; 12 turns make one in-game day.
Terrain is generated from the seed and signed world coordinates, with the home
village at (0,0). Villages resupply and permit gear upgrades, ruins have more
treasure and danger. Defeat rescues the adventurer at home for half their gold.
The device saves core state approximately once a minute, so sudden power loss
can lose up to a minute of progress. The journal is a rolling session-only
history; it is not yet saved. Progress pauses when power is disconnected.
The display uses a 160x85 RGB565 canvas scaled 2x to avoid a full-size framebuffer.

## Tests
    g++ -std=c++11 -Wall -Wextra -Werror -Iinclude tests/world_test.cpp -o /tmp/adventure-test
    /tmp/adventure-test

See ROADMAP.md for the working development handoff.
