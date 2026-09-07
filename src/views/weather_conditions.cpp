/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * Copyright (C) 2022-2024 Luke Marzen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "views/weather_conditions.h"

bool isMoonVisible(int64_t now, int64_t rise, int64_t set)
{
  if (now <= 0 || rise <= 0 || set <= 0 || rise == set) return false;
  return rise < set ? now >= rise && now < set : now >= rise || now < set;
}

WeatherIconId classifyWeather(int id, bool day, bool moon, int cloudPercent,
                              float windMps, float gustMps)
{
  // Retain the existing cloud and strong-wind thresholds (speeds in m/s).
  bool cloudy = cloudPercent < 0 || cloudPercent > 60;
  bool windy = windMps >= 32.2f || gustMps >= 40.2f;
  switch (id)
  {

  case 200:
  case 201:
  case 202:
  case 210:
  case 211:
  case 212:
  case 221:
    if (!cloudy && day)          {return WeatherIconId::DayThunderstorm;}
    if (!cloudy && !day && moon) {return WeatherIconId::NightThunderstorm;}
    return WeatherIconId::Thunderstorm;
  case 230:
  case 231:
  case 232:
    if (!cloudy && day)          {return WeatherIconId::DayStormShowers;}
    if (!cloudy && !day && moon) {return WeatherIconId::NightStormShowers;}
    return WeatherIconId::StormShowers;

  case 300:
  case 301:
  case 302:
  case 310:
  case 311:
  case 312:
  case 313:
  case 314:
  case 321:
    if (!cloudy && day)          {return WeatherIconId::DayShowers;}
    if (!cloudy && !day && moon) {return WeatherIconId::NightShowers;}
    return WeatherIconId::Showers;

  case 500:
  case 501:
  case 502:
  case 503:
  case 504:
    if (!cloudy && day && windy)          {return WeatherIconId::DayRainWind;}
    if (!cloudy && day)                   {return WeatherIconId::DayRain;}
    if (!cloudy && !day && moon && windy) {return WeatherIconId::NightRainWind;}
    if (!cloudy && !day && moon)          {return WeatherIconId::NightRain;}
    if (windy)                            {return WeatherIconId::RainWind;}
    return WeatherIconId::Rain;
  case 511:
    if (!cloudy && day)          {return WeatherIconId::DayRainMix;}
    if (!cloudy && !day && moon) {return WeatherIconId::NightRainMix;}
    return WeatherIconId::RainMix;
  case 520:
  case 521:
  case 522:
  case 531:
    if (!cloudy && day)          {return WeatherIconId::DayShowers;}
    if (!cloudy && !day && moon) {return WeatherIconId::NightShowers;}
    return WeatherIconId::Showers;

  case 600:
  case 601:
  case 602:
    if (!cloudy && day && windy)          {return WeatherIconId::DaySnowWind;}
    if (!cloudy && day)                   {return WeatherIconId::DaySnow;}
    if (!cloudy && !day && moon && windy) {return WeatherIconId::NightSnowWind;}
    if (!cloudy && !day && moon)          {return WeatherIconId::NightSnow;}
    if (windy)                            {return WeatherIconId::SnowWind;}
    return WeatherIconId::Snow;
  case 611:
  case 612:
  case 613:
    if (!cloudy && day)          {return WeatherIconId::DaySleet;}
    if (!cloudy && !day && moon) {return WeatherIconId::NightSleet;}
    return WeatherIconId::Sleet;
  case 615:
  case 616:
  case 620:
  case 621:
  case 622:
    if (!cloudy && day)          {return WeatherIconId::DayRainMix;}
    if (!cloudy && !day && moon) {return WeatherIconId::NightRainMix;}
    return WeatherIconId::RainMix;

  case 701:
    if (!cloudy && day)          {return WeatherIconId::DayFog;}
    if (!cloudy && !day && moon) {return WeatherIconId::NightFog;}
    return WeatherIconId::Fog;
  case 711:
    return WeatherIconId::Smoke;
  case 721:
    if (day && !cloudy) {return WeatherIconId::DayHaze;}
    return WeatherIconId::Dust;
  case 731:
    return WeatherIconId::Sandstorm;
  case 741:
    if (!cloudy && day)          {return WeatherIconId::DayFog;}
    if (!cloudy && !day && moon) {return WeatherIconId::NightFog;}
    return WeatherIconId::Fog;
  case 751:
    return WeatherIconId::Sandstorm;
  case 761:
    return WeatherIconId::Dust;
  case 762:
    return WeatherIconId::Volcano;
  case 771:
    return WeatherIconId::CloudyGusts;
  case 781:
    return WeatherIconId::Tornado;

  case 800:
    if (windy)         {return WeatherIconId::StrongWind;}
    if (!day && moon)  {return WeatherIconId::ClearNight;}
    if (!day && !moon) {return WeatherIconId::Stars;}
    return WeatherIconId::ClearDay;

  case 801:
    if (windy)         {return WeatherIconId::StrongWind;}
    if (!day && moon)  {return WeatherIconId::NightPartlyCloudy;}
    if (!day && !moon) {return WeatherIconId::Stars;}
    return WeatherIconId::DaySunnyOvercast;
  case 802:
  case 803:
    if (windy && day)           {return WeatherIconId::DayCloudyGusts;}
    if (windy && !day && moon)  {return WeatherIconId::NightCloudyGusts;}
    if (windy && !day && !moon) {return WeatherIconId::CloudyGusts;}
    if (!day && moon)           {return WeatherIconId::NightCloudy;}
    if (!day && !moon)          {return WeatherIconId::Cloud;}
    return WeatherIconId::DayCloudy;
  case 804:
    if (windy) {return WeatherIconId::CloudyGusts;}
    return WeatherIconId::Cloudy;
  default:

    if (id >= 200 && id < 300) {return WeatherIconId::Thunderstorm;}
    if (id >= 300 && id < 400) {return WeatherIconId::Showers;}
    if (id >= 500 && id < 600) {return WeatherIconId::Rain;}
    if (id >= 600 && id < 700) {return WeatherIconId::Snow;}
    if (id >= 700 && id < 800) {return WeatherIconId::Fog;}
    if (id >= 800 && id < 900) {return WeatherIconId::Cloudy;}
    return WeatherIconId::Unknown;
  }
}
