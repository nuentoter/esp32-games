# Development handoff

Original gadget: Weather Bastard. Extremely sarcastic, profanity enabled
by default, honest model forecasts. Independent of the games and their saves.

- v0.1: HTTPS weather + city/ZIP geocoding, 66 condition-specific rude phrases,
  clean switch, three-day forecast, units, Wi-Fi setup AP, stale/failure labels.
- v0.2: Gus animated mascot + 11 mood backdrops, 330 weather-conditioned dialogue variants, three profanity levels, six hourly readings, daily verdict, seasonal and idle remarks. Preserves v0.1 config layout and adds saved-password retention.
- v0.2.x: optional more bespoke art, further dialogue, better geocoding disambiguation and accessibility.
- v0.3: optional severe-weather alert feed with clear official attribution
  and no jokes obscuring alert content; more settings and accessibility.
- v0.4: optional phone companion or clock/alarm features if requested.

Physical tests: initial AP setup, correct city resolving, real weather fetch,
units, 30-second manual refresh throttle, loss of Wi-Fi with last report,
4-second setup hold, restart settings persistence. Keep the network task
separate and avoid enabling insecure TLS fallback. API attribution required.
