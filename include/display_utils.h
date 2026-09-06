/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * Copyright (C) 2022-2024 Luke Marzen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef __DISPLAY_UTILS_H__
#define __DISPLAY_UTILS_H__

#include <vector>
#include <time.h>
#include "api_response.h"
#include "renderer.h"

enum alert_category {
  NOT_FOUND = -1,
  SMOG,
  SMOKE,
  FOG,
  METEOR,
  NUCLEAR,
  BIOHAZARD,
  EARTHQUAKE,
  TSUNAMI,
  FIRE,
  HEAT,
  WINTER,
  LIGHTNING,
  SANDSTORM,
  FLOOD,
  VOLCANO,
  AIR_QUALITY,
  TORNADO,
  SMALL_CRAFT_ADVISORY,
  GALE_WARNING,
  STORM_WARNING,
  HURRICANE_WARNING,
  HURRICANE,
  DUST,
  STRONG_WIND
};

const uint8_t *getCurrentConditionsBitmap196(const owm_current_t &current,
                                             const owm_daily_t   &today);
const uint8_t *getForecastBitmap64(const owm_daily_t &daily);
WeatherIconId getCurrentConditionsIcon(const owm_current_t &current, const owm_daily_t &today);
WeatherIconId getForecastIcon(const owm_daily_t &daily);
const char *getWiFidesc(int rssi);
const uint8_t *getWiFiBitmap16(int rssi);

#endif
