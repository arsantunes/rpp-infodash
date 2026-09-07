/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "hardware/epaper_display.h"

#include <Arduino.h>
#if defined(PICO_RP2040)
#include <FreeRTOS.h>
#include <task.h>
#endif
#include <lvgl.h>

#include "config.h"

namespace
{
constexpr uint32_t LVGL_BUFFER_ROWS = 48;
constexpr uint32_t LVGL_BUFFER_SIZE =
    (800 * LVGL_BUFFER_ROWS / 8) + 8; // I1 pixels plus LVGL's palette

alignas(4) uint8_t lvglDrawBuffer[LVGL_BUFFER_SIZE];
lv_display_t *lvglDisplay = nullptr;

#if defined(PICO_RP2040)
TaskHandle_t refreshCaller = nullptr;

// The Arduino-Pico FreeRTOS CORE0 task is 4 KiB. LVGL's grid layout and
// software renderer need more stack, but only while a screen is rendered.
// This task is deleted after each render, preserving heap for HTTP requests.
void renderLvglTask(void *)
{
  lv_refr_now(lvglDisplay);
  xTaskNotifyGive(refreshCaller);
  vTaskDelete(nullptr);
}
#endif

uint32_t tickMilliseconds()
{
  return millis();
}

uint32_t currentTaskStackHeadroom()
{
#if defined(PICO_RP2040)
  return uxTaskGetStackHighWaterMark(nullptr) * sizeof(StackType_t);
#else
  return 0;
#endif
}

void logLvgl(lv_log_level_t level, const char *message)
{
  (void)level;
  Serial.println(message);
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
  myScreen.begin();
  myScreen.setOrientation(7);
  myScreen.clear();

  lv_init();
  lv_log_register_print_cb(logLvgl);
  lv_tick_set_cb(tickMilliseconds);

  lvglDisplay = lv_display_create(SCREEN_WIDTH, SCREEN_HEIGTH);
  lv_display_set_color_format(lvglDisplay, LV_COLOR_FORMAT_I1);
  lv_display_set_buffers(lvglDisplay, lvglDrawBuffer, nullptr,
                         sizeof(lvglDrawBuffer), LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(lvglDisplay, flushToPervasive);

  // lv_refr_now() requires this timer even for explicit e-paper updates.
  // Keep it paused; the Pico main loop does not run lv_timer_handler().
  lv_timer_pause(lv_display_get_refr_timer(lvglDisplay));
  Serial.println("[display] LVGL I1 display initialized");
}

void refreshDisplay()
{
  Serial.printf("[display] render begin; free heap: %d bytes; task stack headroom: %lu bytes\n",
                rp2040.getFreeHeap(), static_cast<unsigned long>(currentTaskStackHeadroom()));
  myScreen.clear();
  lv_obj_invalidate(lv_screen_active());
  Serial.println("[display] LVGL render begins");
#if defined(PICO_RP2040)
  refreshCaller = xTaskGetCurrentTaskHandle();
  constexpr uint16_t LVGL_RENDER_STACK_WORDS = 3072; // 12 KiB
  if (xTaskCreate(renderLvglTask, "LVGL", LVGL_RENDER_STACK_WORDS, nullptr,
                  uxTaskPriorityGet(nullptr), nullptr) != pdPASS)
  {
    Serial.println("[display] ERROR: could not allocate LVGL render task");
    return;
  }
  ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
#else
  lv_refr_now(lvglDisplay);
#endif
  Serial.println("[display] LVGL render complete; panel flush begins");
  Serial.flush();
  myScreen.flush();
  Serial.println("[display] panel flush complete");
}
