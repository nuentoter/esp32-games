# Weather Bastard v0.2.1

A foul-mouthed pocket weather station for the IdeaSpark ESP32 1.9-inch TFT.
Real weather, unnecessarily hostile commentary. The weather is the insult
target; the forecast data is kept separate and unaltered.

## Flash

From the esp32-games repo root:

```sh
git pull
cd games/weather-bastard
pio run -e ideaspark_19 -t upload
```

## First boot

1. The display shows the temporary Wi-Fi network WeatherBastard-Setup and its
   randomly generated eight-digit password.
2. Join that network on your phone. It has no internet; choose to stay connected.
3. A captive-portal login may appear automatically. Otherwise enter the full HTTP address shown on the device (normally http://192.168.4.1/). Disable mobile data/VPN temporarily if the phone routes traffic away from this no-internet AP. Never switch to HTTPS. If joining after a reboot, forget the old Wi-Fi network and use the newly displayed password.
4. Enter your 2.4 GHz Wi-Fi network name and password, town or postal code,
   optional country code (US, CA, etc.), and preferred units. For a more precise
   choice, enter both latitude and longitude and a location label. If using town
   or ZIP lookup, the first geocoding match is selected: verify the resolved
   city/state/country on the status screen. Try a postal code or manual
   coordinates if ambiguous.
5. Save and allow the device to reboot. Reconnect your phone to its usual Wi-Fi.
   The device will connect, synchronize a clock for HTTPS and retrieve the
   forecast. This normally takes a few seconds to a minute.

The language defaults to foul-mouthed; choose Sarcastic (no swearing), Foul-mouthed, or Absolutely Unhinged in setup. Existing v0.1 Wi-Fi, location, units and clean-language settings remain compatible. Leave the saved password blank and keep the checked password-retention option to change personality without re-entering it (same SSID only).
No API key, SD card, external sensors or native phone app required.

## Button

- Tap: cycle Now, next three days, next hours 1–3, next hours 4–6, details, daily verdict, connection/data status.
- Hold 0.9–4 seconds and release: request refresh (30-second manual cooldown).
- Hold at least 4 seconds and release: reboot into setup. The setup page can retain your saved password for the same SSID; uncheck the retention option to intentionally use an open network.

The current display is temperature, feels-like, weather code, and a phrase
chosen by conditions: thunder, snow, rain, fog, heat, cold, wind, clouds, clear,
night, or unknown. Details show humidity, wind/gusts, current-interval
precipitation and today's high/low. The forecast shows daily high/low,
maximum precipitation probability and condition for tomorrow and the following
two days. The status screen shows resolved place, local model timestamp and
the last successful fetch time. The next six hourly readings include local time, temperature, weather and precipitation probability (or -- if unavailable). The daily verdict uses today before 18:00 local model time, and tomorrow after 18:00. Gus, an angry animated cloud, changes expression, accessories and weather backdrop with all 11 conditions. The current page rotates dialogue every 40 seconds, including occasional complaints and seasonal lines. The three levels include 330 tested unique weather-conditioned dialogue variants (110 per level), plus separate idle and seasonal lines. Maine-specific winter jokes appear when the location label identifies Maine.

## Network and data

Open-Meteo forecast and geocoding APIs, noncommercial personal use:
https://open-meteo.com/en/docs and https://open-meteo.com/en/docs/geocoding-api.
Current conditions are model estimates, not measurements from a sensor on
the board. Weather warnings are not provided; use official alert sources
for safety-critical decisions.

HTTPS is certificate-validated with a curated bundle of public roots (ISRG,
Google, DigiCert, GlobalSign, Amazon). The device synchronizes time via NTP;
certificate errors fail closed. Root rotation may require firmware updates.
The device requests weather after setup, normally every 15 minutes, and
retries failures after a minute. Network operations run in a separate
FreeRTOS task, leaving the button/display loop responsive. Failed or older than
30 minute cached data is marked STALE; before any successful download the
display shows the error instead of fake readings. In-memory cache is lost on reboot.

Only location or coordinates go to the weather service. Wi-Fi credentials
are stored on-device in NVS namespace weatherbastard (not encrypted against
physical flash access). The setup AP is password protected, local-only, and
shuts down on reboot. The HTTP setup page is not TLS: use it only on the
private AP and don't share its temporary password. Do not erase flash if you
want to keep the other games' saves. No credentials are committed to Git.

## Tests

```sh
g++ -std=c++11 -Wall -Wextra -Werror -Iinclude tests/weather_test.cpp -o /tmp/weather-test
/tmp/weather-test
g++ -std=c++11 -Wall -Wextra -Werror -Iinclude tests/personality_test.cpp -o /tmp/personality-test
/tmp/personality-test
```

The hardware profile matches the existing games: landscape 320×170 ST7789,
BOOT GPIO0, optional GPIO21, backlight GPIO32, 160×85 RGB565 canvas scaled 2x.
v0.1 was tested successfully by the user. CI verifies v0.2 logic, animation bounds and firmware compilation; the enhanced hourly data, mascot, personality setup, refresh and display/button behavior still require a physical board test.

## Setup connection troubleshooting

The screen shows the actual portal address and connected client count. If the page times out, open the displayed IP followed by /health; a plain-text OK verifies HTTP without the full web form. On Linux, from a laptop connected to the setup network, run `curl -v --connect-timeout 5 http://192.168.4.1/health`. Serial monitor at 115200 prints AP startup, client count, free heap and HTTP request events without revealing passwords. If needed, power cycle while in setup; previously saved settings are retained. This update makes the AP IP explicit, adds captive DNS and a health endpoint, and minimizes TFT redraws in setup. Actual phone routing still needs a physical test.
