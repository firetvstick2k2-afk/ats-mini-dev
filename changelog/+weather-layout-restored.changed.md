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
