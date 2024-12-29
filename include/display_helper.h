/* Display helper for rpp-infodash.
 *
 * Original work:
 * Copyright (C) 2024-2025 Arthur Antunes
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

#pragma once

#include <stdint.h>
#include <Adafruit_GFX.h>
#include "config.h"

Adafruit_GFX &getDisplay();

void initDisplay();
void drawInvertedBitmap(uint16_t x, uint16_t y, const unsigned char *bitmap, uint16_t width, uint16_t height, uint16_t color);
void setFont(const GFXfont *f, uint8_t s = 1);
void drawText(uint16_t x, uint16_t y, const String &text, uint16_t color = myColours.black);
void drawLine(uint16_t x0, uint16_t y0, uint16_t dx, uint16_t dy, uint16_t colour);
