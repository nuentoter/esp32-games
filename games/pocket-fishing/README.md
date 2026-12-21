# Pocket Fishing — v0.1.1

A relaxing original single-button fishing game for the IdeaSpark ESP32 1.9"
170×320 TFT. Cast for fish in six fictional waters, time the hook, manage the
line, and fill a record book. Every landed fish is released automatically.
The collection, coins, gear and game clock persist locally. No network, SD
card, phone or external components needed.

## Run

From the esp32-games repository root:

```sh
git pull
cd games/pocket-fishing
pio run -e ideaspark_19 -t upload
```

The same hardware profile as Autonomous Adventurer is used (ST7789, landscape,
GPIO0 BOOT button, optional GPIO21, backlight GPIO32). Flashing replaces the
running game, but ordinary uploads using the same partition layout leave the
other game's separate NVS namespace intact. Do not erase flash if keeping saves.
If necessary, choose the serial port with `--upload-port /dev/ttyUSB0`.

## Controls

- Tap while idle: cast.
- Tap at BITE!: hook before the 1.8-second window closes. Tapping too early
  reels an empty line in.
- While fighting, hold to reel and release to ease the tension. Alternate;
  sustained high tension breaks the line, and sustained slack loses the fish.
  Read the tension and progress bars. The fish may surge.
- Tap the catch or escape result to return.
- Hold while idle for the tackle menu. Tap cycles options; hold selects.
  Travel to unlocked waters, change unlimited bait, buy upgrades or browse
  records. Each submenu has a back option; hold in the fish journal to return.

## Progression

Cedar Pond and Alder Brook are available immediately. Blackwater Fen,
Stonebend River, Tidal Cove and North Reach unlock at 4, 7, 11 and 16 unique
species respectively. Catch all 32: 28 recognizable fish and four fictional
legendary species. Habitat, bait, day/night and weather influence selection;
some fish are much rarer than others. All species can be caught with starting
gear. Coins buy four rod upgrades and four line upgrades. Fish weights are
fictionalized for gameplay, not a field identification or fishing guide.

The selectable visual direction is **Cozy 16-bit**: hand-authored procedural pixel art, layered mountain silhouettes, pine trees, location-specific structures and shorelines, animated ripples, clouds, rain and fish sprites. The 160×85 RGB565 canvas is doubled to the 320×170 display with crisp nearest-neighbor scaling. The landscape changes by water, day/night, seasons and weather. One real second of
active device time advances the game clock by one simulated minute. Weather
changes on three-hour game intervals; seasons are displayed on a four-day
cycle. The game does not simulate time with the device off. No penalty for
taking a break.

A CRC-checked save uses NVS namespace `pocketfish`, key `state1`. Catches,
escape results, gear purchases and travel/bait changes trigger saves; the
clock saves periodically. Active fishing sessions are not resumed after
power loss. The last committed records remain.

## Host tests

```sh
g++ -std=c++11 -Wall -Wextra -Werror -Iinclude tests/fishing_test.cpp -o /tmp/fishing-test
/tmp/fishing-test
g++ -std=c++11 -Wall -Wextra -Werror -Iinclude tests/art_test.cpp -o /tmp/art-test
/tmp/art-test
```

The tests cover lost fish, deterministic casting, save corruption, habitat
eligibility, gear purchases, 4,000 controlled fights and a fresh-save path
to all 32 species. Firmware CI builds the IdeaSpark binary. Physical display,
button timing and perceived difficulty still need board testing.
