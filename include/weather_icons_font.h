/* Copyright (C) 2026 Arthur Antunes; SPDX-License-Identifier: GPL-3.0-or-later */
#pragma once
#include <lvgl.h>

// LVGL image fonts backed by generated I1 glyphs in flash (120, 48, or 36 px).
lv_font_t *createWeatherIconFont(uint16_t size);
