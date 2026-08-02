/* Renderer declarations for rpp-infodash.
 *
 * Current work:
 * Copyright (C) 2024-2025 Arthur Antunes
 *
 * Based on original work:
 * Copyright (C) 2022-2024  Luke Marzen
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef __RENDERER_H__
#define __RENDERER_H__

#include <vector>
#include <Arduino.h>
#include <time.h>

#include "api_response.h"
#include "config.h"
#include "display_helper.h"
#include "sensor_manager.h"

typedef enum alignment
{
  LEFT,
  RIGHT,
  CENTER
} alignment_t;

uint16_t getStringWidth(const String &text);
uint16_t getStringHeight(const String &text);
void drawString(int16_t x, int16_t y, const String &text, alignment_t alignment,
                uint16_t color = myColours.black);
uint16_t drawMultiLnString(int16_t x, int16_t y, const String &text,
                       alignment_t alignment, uint16_t max_width,
                       uint16_t max_lines, int16_t line_spacing,
                       uint16_t color = myColours.black);
void drawCurrentConditions(const owm_current_t &current,
                           const owm_daily_t &today,
                           const gmaps_resp_t &gm_d_1,
                           const gmaps_resp_t &gm_d_2,
                           const SensorData &sensorData);
void drawLocationDate(const String &city, const tm &timeInfo);
void drawForecast(const owm_daily_t *daily, tm timeInfo);
void drawDashboard(const stoic_quote_t &quote, const gcal_resp_t &gcResponse,
                   bool hasCachedDailyContent, int wifiRSSI,
                   const tm &timeInfo);

#endif
