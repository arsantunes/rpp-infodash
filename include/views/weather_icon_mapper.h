/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * Copyright (C) 2022-2024 Luke Marzen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include "api/api_response.h"
#include "views/weather_conditions.h"

WeatherIconId getCurrentConditionsIcon(const owm_current_t &current, const owm_daily_t &today);
WeatherIconId getForecastIcon(const owm_daily_t &daily);
