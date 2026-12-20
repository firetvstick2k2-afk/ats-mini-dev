# MiniOS weather layout restored

Date: 2026-12-20

- Reference: `firetvstick2k2-afk/Mini_OS`, branch `dev/first-build-preparation`, `modules/weather/README.md`.
- Restored the approved 320 x 170 composition: black background, blue outer frame (RGB565 `0x001F`), high-contrast white text and locally drawn weather symbols.
- Today page: location and freshness in the header; large current temperature and weather symbol; short condition; humidity, wind, precipitation and pressure in four compact fields at the bottom.
- Forecast page: five compact day cards in one horizontal row, each with weekday, weather symbol, max/min temperature and precipitation probability.
- Removed animated weather redraw; symbols are static local drawings.
- Only `ats-mini/src/weather/WeatherUi.cpp` changed. Weather service, postal-code configuration, menu routing and moon calculation remain unchanged.
- The source README defines the layout but contains no original icon bitmap assets. The symbols are locally drawn approximations, not claimed as pixel-identical original assets.
- No firmware build, GitHub Actions run, flash or hardware test was started. User build/device test remains pending.
- The original moon-calendar UI has not yet been located; no moon UI changes were made.


## Moon calendar restored

- Found the original screen renderer in historical `ats-mini/Draw.cpp` at commit `8fc4067c5e94ff1996d562eed271a3f4627d82d8`.
- Restored the historic 34px gold moon at (54,77), curved illuminated terminator, phase details on the right, and next full/new moon rows along the bottom.
- Ported the appearance into current modular `ats-mini/src/moon/MoonUi.cpp`, preserving current localization and snapshot API.
- Moon calculation engine unchanged, including the next-event-after-today correction.
- No build, Actions run, flash or hardware test performed; user verification pending.
