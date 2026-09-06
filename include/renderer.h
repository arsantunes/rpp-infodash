/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * Copyright (C) 2022-2024 Luke Marzen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once

#include <cstdint>
#include <limits>

#include "weather_conditions.h"

constexpr float unavailableMeasurement = std::numeric_limits<float>::quiet_NaN();

struct ForecastViewData
{
  const char *day = "";
  float highF = unavailableMeasurement;
  float lowF = unavailableMeasurement;
  WeatherIconId icon = WeatherIconId::Unknown;
};

struct CalendarEventViewData
{
  const char *when = "";
  const char *summary = "";
};

struct DashboardViewData
{
  // Strings are borrowed only during updateDashboardView(); LVGL copies them.
  const char *location = "";
  const char *date = "";
  const char *description = "";
  float currentTemperatureF = unavailableMeasurement;
  float feelsLikeF = unavailableMeasurement;
  WeatherIconId currentIcon = WeatherIconId::Unknown;
  ForecastViewData forecast[5];
  const char *sunrise = "";
  const char *sunset = "";
  float windMph = unavailableMeasurement;
  float outdoorHumidity = unavailableMeasurement;
  const char *commute[2] = {"", ""};
  float pm2p5 = unavailableMeasurement;
  float pm10 = unavailableMeasurement;
  const char *pmDescription = "";
  float vocIndex = unavailableMeasurement;
  const char *vocDescription = "";
  float indoorTemperatureF = unavailableMeasurement;
  float indoorHumidity = unavailableMeasurement;
  const char *quote = "";
  const char *quoteAuthor = "";
  CalendarEventViewData events[2];
  const char *updatedAt = "";
  bool weatherAvailable = false;
  bool calendarAvailable = false;
  bool weatherStale = false;
  bool connected = false;
  bool hasCachedContent = false;
};

void initDashboardView();
void updateDashboardView(const DashboardViewData &data);
