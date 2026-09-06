/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * Copyright (C) 2022-2024 Luke Marzen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "display_utils.h"

WeatherIconId getCurrentConditionsIcon(const owm_current_t &current, const owm_daily_t &today)
{
  bool day = current.weather.icon.endsWith("d");
  if (current.weather.icon.length() == 0)
    day = current.sunrise > 0 && current.dt >= current.sunrise && current.dt < current.sunset;
  return classifyWeather(current.weather.id, day,
      isMoonVisible(current.dt, today.moonrise, today.moonset),
      current.clouds, current.wind_speed, current.wind_gust);
}

WeatherIconId getForecastIcon(const owm_daily_t &daily)
{
  return classifyWeather(daily.weather.id, true, false,
                         daily.clouds, daily.wind_speed, daily.wind_gust);
}
