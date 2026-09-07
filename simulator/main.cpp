/*
 * Copyright (C) 2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <cstdio>
#include <cstring>

#include <lvgl.h>

#include "views/dashboard_view.h"

int main(int argc, char **argv)
{
  if (argc > 2)
  {
    std::fprintf(stderr, "Usage: dashboard_preview [normal|storm|long-text|offline|offline-startup|missing-weather|missing-calendar|empty-calendar|missing-quote|night|wind|unknown]\n");
    return 2;
  }
  const char *scenario = argc > 1 ? argv[1] : "normal";
  DashboardViewData data;
  data.location = "Houston, TX";
  data.date = "Sunday, December 29";
  data.description = "Fog";
  data.currentTemperatureF = 60;
  data.feelsLikeF = 59;
  data.currentIcon = WeatherIconId::Fog;
  data.forecast[0] = {"Mon", 72, 59, WeatherIconId::DayCloudy};
  data.forecast[1] = {"Tue", 79, 59, WeatherIconId::ClearDay};
  data.forecast[2] = {"Wed", 70, 57, WeatherIconId::ClearDay};
  data.forecast[3] = {"Thu", 63, 50, WeatherIconId::Rain};
  data.forecast[4] = {"Fri", 60, 55, WeatherIconId::Cloudy};
  data.sunrise = "7:16";
  data.sunset = "17:31";
  data.windMph = 6;
  data.outdoorHumidity = 82;
  data.commute[0] = "13 mins";
  data.commute[1] = "20 mins";
  data.pm2p5 = 8;
  data.pm10 = 9;
  data.pmDescription = "Good";
  data.vocIndex = 0;
  data.vocDescription = "Good";
  data.indoorTemperatureF = 87;
  data.indoorHumidity = 45.6f;
  data.quote = "Besides, he who is feared, fears also; no one has been able to arouse terror and live in peace of mind.";
  data.quoteAuthor = "- Seneca";
  data.events[0] = {"30 Dec @ 12:00", "BBQ at Roberto"};
  data.events[1] = {"1 Jan @ 12:00", "Party at Nay"};
  data.updatedAt = "20:28:45";
  data.connected = true;
  data.hasCachedContent = true;
  data.weatherAvailable = true;
  data.calendarAvailable = true;

  if (std::strcmp(scenario, "storm") == 0)
  {
    data.description = "Thunderstorms with heavy rain";
    data.currentTemperatureF = 64;
    data.currentIcon = classifyWeather(211, true, false, 30, 10, 15);
    data.windMph = 48;
    data.forecast[0] = {"Mon", 68, 52, WeatherIconId::Rain};
    data.forecast[1].icon = WeatherIconId::Snow;
    data.forecast[2].icon = WeatherIconId::ClearNight;
    data.forecast[3].icon = WeatherIconId::Thunderstorm;
  }
  else if (std::strcmp(scenario, "long-text") == 0)
  {
    data.location = "A very long location name in the greater Chicago metropolitan area";
    data.description = "Overcast with intermittent rain showers and strong gusty winds continuing through the afternoon and evening.";
    data.currentTemperatureF = -12;
    data.feelsLikeF = -25;
    data.currentIcon = WeatherIconId::Snow;
    data.forecast[0] = {"Mon", 105, -15, WeatherIconId::ClearDay};
    data.quote = "You have power over your mind, not outside events. Realize this, and you will find strength. This deliberately extended preview text checks that a long quote wraps and ends with an ellipsis inside its own space while both calendar events remain visible below it.";
    data.quoteAuthor = "A deliberately long attribution for checking the author line";
    data.events[0] = {"30 Dec @ 12:00", "Lunch with the entire family at a restaurant across town"};
    data.events[1] = {"1 Jan @ 12:00", "New Year's gathering with friends and neighbors"};
    data.commute[0] = "1 hour 35 mins";
  }
  else if (std::strcmp(scenario, "offline") == 0)
  {
    data.connected = false;
  }
  else if (std::strcmp(scenario, "offline-startup") == 0)
  {
    data = {};
    data.location = "Houston, TX";
  }
  else if (std::strcmp(scenario, "missing-weather") == 0)
  {
    data.weatherAvailable = false;
    data.currentTemperatureF = data.feelsLikeF = unavailableMeasurement;
    data.description = "";
    data.sunrise = data.sunset = "";
    data.windMph = data.outdoorHumidity = unavailableMeasurement;
    for (auto &day : data.forecast) day = {};
    data.updatedAt = "";
  }
  else if (std::strcmp(scenario, "night") == 0)
  {
    data.currentIcon = classifyWeather(802, false, true, 30, 2, 3);
    data.description = "Partly cloudy night";
    data.forecast[0].icon = classifyWeather(800, false, true, 0, 0, 0);
    data.forecast[1].icon = classifyWeather(800, false, false, 0, 0, 0);
    data.forecast[2].icon = classifyWeather(501, false, true, 30, 2, 3);
    data.forecast[3].icon = classifyWeather(741, false, true, 30, 2, 3);
    data.forecast[4].icon = classifyWeather(611, true, false, 90, 2, 3);
  }
  else if (std::strcmp(scenario, "wind") == 0)
  {
    data.currentIcon = classifyWeather(501, true, false, 90, 33, 42);
    data.description = "Wind-driven rain";
    data.windMph = 74;
    const int ids[] = {800, 802, 601, 781, 751};
    for (int i = 0; i < 5; ++i)
      data.forecast[i].icon = classifyWeather(ids[i], true, false, 90, 33, 42);
  }
  else if (std::strcmp(scenario, "unknown") == 0)
  {
    data.currentIcon = classifyWeather(999, true, false, 0, 0, 0);
    data.description = "";
    data.forecast[0].icon = WeatherIconId::Unknown;
  }
  else if (std::strcmp(scenario, "missing-quote") == 0)
  {
    data.quote = data.quoteAuthor = "";
  }
  else if (std::strcmp(scenario, "empty-calendar") == 0)
  {
    data.events[0] = {};
    data.events[1] = {};
  }
  else if (std::strcmp(scenario, "missing-calendar") == 0)
  {
    data.events[0] = {};
    data.events[1] = {};
    data.calendarAvailable = false;
  }
  else if (std::strcmp(scenario, "normal") != 0)
  {
    std::fprintf(stderr, "Usage: dashboard_preview [normal|storm|long-text|offline|offline-startup|missing-weather|missing-calendar|empty-calendar|missing-quote|night|wind|unknown]\n");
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
