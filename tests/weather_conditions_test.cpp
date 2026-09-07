/* Copyright (C) 2026 Arthur Antunes; SPDX-License-Identifier: GPL-3.0-or-later */
#include "views/weather_conditions.h"
#include <cstdio>
#include <limits>

int main()
{
  int failures = 0;
  auto check = [&](bool result, const char *name) {
    if (!result) { std::fprintf(stderr, "FAIL: %s\n", name); ++failures; }
  };
  using Icon = WeatherIconId;
  check(classifyWeather(800, true, false, 0, 0, 0) == Icon::ClearDay, "clear day");
  check(classifyWeather(800, false, true, 0, 0, 0) == Icon::ClearNight, "visible moon");
  check(classifyWeather(800, false, false, 0, 0, 0) == Icon::Stars, "moon below horizon");
  check(classifyWeather(802, true, false, 30, 0, 0) == Icon::DayCloudy, "partial cloud");
  check(classifyWeather(804, true, false, 95, 0, 0) == Icon::Cloudy, "overcast");
  check(classifyWeather(501, false, true, 30, 0, 0) == Icon::NightRain, "moonlit rain");
  check(classifyWeather(501, true, false, 61, 0, 0) == Icon::Rain, "cloud threshold");
  check(classifyWeather(501, true, false, 60, 0, 0) == Icon::DayRain, "sun through rain");
  check(classifyWeather(501, true, false, -1, 0, 0) == Icon::Rain, "missing cloud cover");
  check(classifyWeather(501, true, false, 90, 32.2f, 0) == Icon::RainWind, "strong sustained wind");
  check(classifyWeather(601, true, false, 90, 0, 40.2f) == Icon::SnowWind, "strong gust");
  check(classifyWeather(800, true, false, 0, 32.19f, 40.19f) == Icon::ClearDay, "below wind threshold");
  check(classifyWeather(511, true, false, 90, 0, 0) == Icon::RainMix, "freezing rain");
  check(classifyWeather(611, true, false, 90, 0, 0) == Icon::Sleet, "sleet");
  check(classifyWeather(301, true, false, 90, 0, 0) == Icon::Showers, "drizzle");
  check(classifyWeather(231, true, false, 90, 0, 0) == Icon::StormShowers, "storm drizzle");
  check(classifyWeather(711, true, false, 90, 0, 0) == Icon::Smoke, "smoke");
  check(classifyWeather(781, true, false, 90, 0, 0) == Icon::Tornado, "tornado");
  check(classifyWeather(999, true, false, 0, 0, 0) == Icon::Unknown, "unknown ID");
  check(classifyWeather(400, true, false, 0, 0, 0) == Icon::Unknown, "unused weather group");
  check(classifyWeather(299, true, false, 0, 0, 0) == Icon::Thunderstorm, "new ID within known group");
  float missing = std::numeric_limits<float>::quiet_NaN();
  check(classifyWeather(800, true, false, 0, missing, missing) == Icon::ClearDay, "missing wind");
  check(isMoonVisible(150, 100, 200), "moon in ordinary interval");
  check(!isMoonVisible(200, 100, 200), "moonset boundary");
  check(isMoonVisible(50, 200, 100), "moon before early morning set");
  check(isMoonVisible(250, 200, 100), "moon after late rise");
  check(!isMoonVisible(150, 200, 100), "moon below horizon between set and rise");
  check(!isMoonVisible(150, 0, 200), "missing lunar times");
  return failures ? 1 : 0;
}
