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

- `src/` main application code
- `include/` project headers (configuration, API response types, rendering helpers)
- `simulator/` Windows preview using the shared LVGL renderer
- `pics/` photos

## Build & flash

This is a **PlatformIO** project (see `platformio.ini`).

From VS Code (PlatformIO extension) you can build, upload, and monitor.

## Configuration

Copy the template header and fill in your Wi‑Fi credentials, API keys, and locations:

- Start from: `include/config_template.h`
- Create/update: `include/config.h`

> Tip: Keep secrets out of git. Don’t commit API keys.
