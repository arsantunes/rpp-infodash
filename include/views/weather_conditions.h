/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * Copyright (C) 2022-2024 Luke Marzen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#pragma once
#include <cstdint>

// Semantic IDs only; font glyphs are private to the renderer.
enum class WeatherIconId : uint8_t
{
  DayThunderstorm,
  NightThunderstorm,
  Thunderstorm,
  DayStormShowers,
  NightStormShowers,
  StormShowers,
  DayShowers,
  NightShowers,
  Showers,
  DayRainWind,
  DayRain,
  NightRainWind,
  NightRain,
  RainWind,
  Rain,
  DayRainMix,
  NightRainMix,
  RainMix,
  DaySnowWind,
  DaySnow,
  NightSnowWind,
  NightSnow,
  SnowWind,
  Snow,
  DaySleet,
  NightSleet,
  Sleet,
  DayFog,
  NightFog,
  Fog,
  Smoke,
  DayHaze,
  Dust,
  Sandstorm,
  Volcano,
  CloudyGusts,
  Tornado,
  StrongWind,
  ClearNight,
  Stars,
  ClearDay,
  NightPartlyCloudy,
  DaySunnyOvercast,
  DayCloudyGusts,
  NightCloudyGusts,
  NightCloudy,
  Cloud,
  DayCloudy,
  Cloudy,
  Unknown
};

WeatherIconId classifyWeather(int id, bool day, bool moon, int cloudPercent,
                              float windMps, float gustMps);
bool isMoonVisible(int64_t now, int64_t rise, int64_t set);
