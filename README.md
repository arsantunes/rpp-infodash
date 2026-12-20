# rpp-infodash

An always-on **e‑ink info dashboard** for **Raspberry Pi Pico W** that shows weather, commute time, calendar events, and a daily Stoic quote.

![Board](pics/board-1.jpg)

## Credits / Inspiration

This project is based on Luke Marzen’s **esp32-weather-epd**:

- https://github.com/lmarzen/esp32-weather-epd

Key differences:

- Uses **Raspberry Pi Pico W (RP2040)** instead of ESP32.
- Uses **Pervasive Displays 7.4″ E‑ink** panel via the **Pervasive Displays EPD Extension Kit Gen 3** board.
  - They are commonly available (and typically in-stock) from **Mouser** or **Digi-Key**.

## Highlights

- Tracks **time to the office** using the **Google Maps Distance Matrix API**.
- Gets a **daily Stoic quote** from an API.
- Gets the **next events** from a shared **Google Calendar**.
- Tracks **weather** (current + forecast) using an API.
- Uses onboard/external **sensors** to read **current temperature** and **air quality**.

## Repo layout

- `src/app/` application coordination and refresh scheduling
- `src/api/` dashboard API requests and response parsing
- `src/hardware/` e-paper display, Wi-Fi, and sensor integration
- `src/diagnostics/` serial console and status reporting
- `src/services/` data collection and time synchronization
- `src/views/` dashboard view, presentation data, and weather icon selection
- `src/views/fonts/` generated weather icon fonts
- `src/main.cpp` firmware entry point
- `include/` headers mirroring the source folders, plus shared data in `models/` and configuration headers at the root
- `simulator/` Windows preview using the shared LVGL renderer
- `tests/` focused host-side tests
- `pics/` photos

## Build & flash

This is a **PlatformIO** project (see `platformio.ini`).

From VS Code (PlatformIO extension) you can build, upload, and monitor.

## Run the simulator

Use the simulator to preview how the dashboard view will look.
On Windows, install Visual Studio's **Desktop development with C++** workload, including CMake tools. From the repository root, run:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\preview.ps1 normal
```

The first build needs internet access to download LVGL.

## Configuration

Copy the template header and fill in your Wi‑Fi credentials, API keys, and locations:

- Start from: `include/config_template.h`
- Create/update: `include/config.h`

> Tip: Keep secrets out of git. Don’t commit API keys.

## Refresh and cached data

- Refreshes at startup and hourly from 06:00 through 22:59. Quotes update daily.
- Retries Wi-Fi, weather, and clock failures every five minutes. Reconnects if all APIs are unreachable.
- Missing weather, time, quotes, or indoor temperatures trigger five-minute retries even overnight.
- Cached data lasts until reboot. Indoor sensors work offline.
- The footer shows Wi-Fi status and the last successful weather update.
