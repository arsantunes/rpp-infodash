#pragma once
#include "../clock_stubs/config.h"
constexpr auto WIFI_SSID = "test";
constexpr auto WIFI_PASSWORD = "test";
constexpr float SEN5X_TEMP_OFFSET_FAHRENHEIT = 0;
constexpr int PIN_UPDATE_STATUS = 0;
constexpr int PIN_LED = 1, HIGH = 1, LOW = 0, OUTPUT = 1;
inline void pinMode(int, int) {}
inline void digitalWrite(int, int) {}
