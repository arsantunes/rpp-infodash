/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "display_helper.h"

#include <Arduino.h>
#include <lvgl.h>

#include "config.h"

namespace
{
constexpr uint32_t LVGL_BUFFER_ROWS = 48;
constexpr uint32_t LVGL_BUFFER_SIZE =
    (800 * LVGL_BUFFER_ROWS / 8) + 8; // I1 pixels plus LVGL's palette

alignas(4) uint8_t lvglDrawBuffer[LVGL_BUFFER_SIZE];
lv_display_t *lvglDisplay = nullptr;

void logHeap(const char *stage)
{
  Serial.printf("[display] %-19s free heap: %d bytes\n", stage,
                rp2040.getFreeHeap());
}

uint32_t tickMilliseconds()
{
  return millis();
}

void logLvgl(lv_log_level_t level, const char *message)
{
  (void)level;
  Serial.print(message);
  logHeap("LVGL diagnostic");
}

void flushToPervasive(lv_display_t *display, const lv_area_t *area,
                      uint8_t *pixelMap)
{
  // LVGL prefixes indexed-color buffers with two 32-bit palette entries.
  const uint8_t *pixels = pixelMap + 8;
  const int32_t width = lv_area_get_width(area);
  const int32_t height = lv_area_get_height(area);
  const uint32_t stride = static_cast<uint32_t>((width + 7) / 8);

  // refreshDisplay() clears Pervasive's framebuffer first, so white I1 pixels
  // need no write. In LVGL I1, a cleared bit is black and a set bit is white.
  for (int32_t y = 0; y < height; ++y)
  {
    const uint8_t *row = pixels + (static_cast<uint32_t>(y) * stride);
    for (int32_t x = 0; x < width; ++x)
    {
      const bool isWhite = (row[x / 8] & (0x80u >> (x % 8))) != 0;
      if (!isWhite)
      {
        myScreen.point(area->x1 + x, area->y1 + y, myColours.black);
      }
    }
  }

  lv_display_flush_ready(display);
}
} // namespace

void initDisplay()
{
  logHeap("before Pervasive");
  myScreen.begin();
  myScreen.setOrientation(7);
  myScreen.clear();
  logHeap("after Pervasive");

  lv_init();
  lv_log_register_print_cb(logLvgl);
  lv_tick_set_cb(tickMilliseconds);

  lvglDisplay = lv_display_create(SCREEN_WIDTH, SCREEN_HEIGTH);
  lv_display_set_color_format(lvglDisplay, LV_COLOR_FORMAT_I1);
  lv_display_set_buffers(lvglDisplay, lvglDrawBuffer, nullptr,
                         sizeof(lvglDrawBuffer), LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(lvglDisplay, flushToPervasive);

  // E-paper updates are explicit. No LVGL refresh timer runs in the main loop.
  lv_display_delete_refr_timer(lvglDisplay);
  logHeap("after LVGL");
}

void refreshDisplay()
{
  logHeap("before render");
  myScreen.clear();
  lv_obj_invalidate(lv_screen_active());
  lv_refr_now(lvglDisplay);
  logHeap("after render");
  myScreen.flush();
  logHeap("after e-paper flush");
}
