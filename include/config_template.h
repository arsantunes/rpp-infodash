/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "PDLS_EXT3_Basic_Global.h"

// Define variables and constants
inline Screen_EPD_EXT3 myScreen(eScreen_EPD_741_JS_0B, boardRaspberryPiPico_RP2040);
inline uint16_t SCREEN_WIDTH = 800;
inline uint16_t SCREEN_HEIGTH = 480;
inline constexpr uint8_t PIN_UPDATE_STATUS = 0;

// SEN5X sensor calibration
inline constexpr float SEN5X_TEMP_OFFSET_FAHRENHEIT = 0.0f;

// Wifi credentials
inline const char *WIFI_SSID = "your_wifi_ssid";
inline const char *WIFI_PASSWORD = "your_wifi_password";

// Timezone (e.g., UTC-6: -6 * 3600)
inline const int64_t UTC_IN_SECONDS = -6 * 3600;
const String CITY_STRING = "your_city";
inline const String LAT = "your_latitude";
inline const String LON = "your_longitude";

// OpenWeatherMap API, https://openweathermap.org/
inline const String OWM_APIKEY = "your_openweathermap_api_key";
inline const String OWM_ENDPOINT = "api.openweathermap.org";

// Google Maps
inline const String GM_APIKEY = "your_google_maps_api_key";
inline const String GM_ENDPOINT = "maps.googleapis.com";
inline const String GM_HOME = "your_home_address";
inline const String GM_DEST_1 = "your_destination_1";
inline const String GM_DEST_2 = "your_destination_2";

// Google Calendar
inline const String GC_APIKEY = "your_google_calendar_api_key";
inline const String GC_CALENDAR = "your_google_calendar_id";
