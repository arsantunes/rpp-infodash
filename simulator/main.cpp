/*
 * Copyright (C) 2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <cstdio>
#include <cstring>

#include <lvgl.h>

#include "renderer.h"

int main(int argc, char **argv)
{
  if (argc > 2)
  {
    std::fprintf(stderr, "Usage: dashboard_preview [normal|storm|long-text]\n");
    return 2;
  }
  const char *scenario = argc > 1 ? argv[1] : "normal";
  DashboardViewData data = {
      "Chicago, IL", "Saturday, September 5", "Clear skies",
      76, WeatherIconId::ClearDay, 79, 61, WeatherIconId::Cloudy};

  if (std::strcmp(scenario, "storm") == 0)
  {
    data.description = "Thunderstorms with heavy rain";
    data.currentTemperatureF = 64;
    data.currentIcon = WeatherIconId::Thunderstorm;
    data.forecastHighF = 68;
    data.forecastLowF = 52;
    data.forecastIcon = WeatherIconId::Rain;
  }
  else if (std::strcmp(scenario, "long-text") == 0)
  {
    data.location = "A very long location name in the greater Chicago metropolitan area";
    data.description =
        "Overcast with intermittent rain showers and strong gusty winds continuing "
        "through the afternoon and evening, followed by clearing skies overnight. "
        "Further showers may develop early tomorrow morning, with colder "
        "temperatures and occasional snow continuing into the next afternoon.";
    data.currentTemperatureF = -12;
    data.currentIcon = WeatherIconId::Snow;
    data.forecastHighF = 105;
    data.forecastLowF = -15;
    data.forecastIcon = WeatherIconId::ClearDay;
  }
  else if (std::strcmp(scenario, "normal") != 0)
  {
    std::fprintf(stderr, "Usage: dashboard_preview [normal|storm|long-text]\n");
    return 2;
  }

  std::printf("Dashboard preview: %s (800x480)\n", scenario);
  lv_init();
  lv_display_t *display = lv_windows_create_display(
      L"rpp-infodash preview", 800, 480, 100, true, true);
  if (display == nullptr)
  {
    std::fprintf(stderr, "Could not create the Windows display.\n");
    return 1;
  }

  lv_lock();
  lv_display_set_default(display);
  initDashboardView();
  updateDashboardView(data);
  // The driver allocates its framebuffer on a timer tick. Wait for it, then
  // repaint periodically so this static GDI window also recovers after exposure.
  lv_timer_pause(lv_display_get_refr_timer(display));
  lv_timer_create([](lv_timer_t *) {
    lv_display_t *activeDisplay = lv_display_get_default();
    if (activeDisplay != nullptr && lv_display_get_buf_active(activeDisplay) != nullptr)
    {
      lv_obj_invalidate(lv_display_get_screen_active(activeDisplay));
      lv_refr_now(activeDisplay);
    }
  },
                  200, nullptr);
  lv_unlock();

  // LVGL's Windows driver handles window messages and exits when it is closed.
  while (true)
  {
    uint32_t waitMs = lv_timer_handler();
    if (waitMs == LV_NO_TIMER_READY || waitMs > LV_DEF_REFR_PERIOD)
    {
      waitMs = LV_DEF_REFR_PERIOD;
    }
    lv_sleep_ms(waitMs);
  }
}
