/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * Copyright (C) 2022-2024 Luke Marzen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <cstdint>

enum class WeatherIconId : uint8_t
{
  Unknown,
  ClearDay,
  ClearNight,
  Cloudy,
  Fog,
  Rain,
  Snow,
  Thunderstorm
};

struct DashboardViewData
{
  // Strings are borrowed for updateDashboardView(); LVGL copies their contents.
  const char *location;
  const char *date;
  const char *description;
  int currentTemperatureF;
  WeatherIconId currentIcon;
  int forecastHighF;
  int forecastLowF;
  WeatherIconId forecastIcon;
};

void initDashboardView();
void updateDashboardView(const DashboardViewData &data);
