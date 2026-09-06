/* Copyright (C) 2026 Arthur Antunes; SPDX-License-Identifier: GPL-3.0-or-later */
#include "renderer.h"
#include <lvgl.h>
#include <cstdio>
#include <cstring>

namespace {
bool hasText(lv_obj_t *object, const char *text)
{
  if (lv_obj_check_type(object, &lv_label_class) &&
      std::strcmp(lv_label_get_text(object), text) == 0) return true;
  for (uint32_t i = 0; i < lv_obj_get_child_count(object); ++i)
    if (hasText(lv_obj_get_child(object, i), text)) return true;
  return false;
}
uint32_t objectCount(lv_obj_t *object)
{
  uint32_t count = 1;
  for (uint32_t i = 0; i < lv_obj_get_child_count(object); ++i)
    count += objectCount(lv_obj_get_child(object, i));
  return count;
}
}

int main()
{
  lv_init();
  auto *display = lv_display_create(800, 480);
  if (!display) return 1;
  initDashboardView();
  auto *screen = lv_screen_active();
  const uint32_t initialCount = objectCount(screen);
  int failures = 0;
  auto check = [&](bool result, const char *name) {
    if (!result) { std::fprintf(stderr, "FAIL: %s\n", name); ++failures; }
  };
  check(hasText(screen, "Weather unavailable"), "cold-start weather");
  check(hasText(screen, "Calendar unavailable"), "unknown calendar");
  check(hasText(screen, "Quote unavailable"), "missing quote");
  check(hasText(screen, "Not updated  Offline - no data"), "cold-start status");

  DashboardViewData data;
  data.connected = data.weatherAvailable = data.calendarAvailable = data.hasCachedContent = true;
  data.currentTemperatureF = 0; // Zero is a valid measurement.
  data.currentIcon = WeatherIconId::Unknown;
  data.quote = "A quote kept alongside events";
  data.quoteAuthor = "Author";
  data.events[0] = {"Monday", "First event"};
  data.events[1] = {"Tuesday", "Second event"};
  data.updatedAt = "12:00";
  char borrowedLocation[] = "Borrowed location";
  data.location = borrowedLocation;
  updateDashboardView(data);
  borrowedLocation[0] = 'X';
  check(hasText(screen, "Borrowed location"), "labels copy borrowed strings");
  check(hasText(screen, "Unknown weather"), "unknown weather differs from absent data");
  check(hasText(screen, "0\xC2\xB0" "F"), "zero temperature remains available");
  check(hasText(screen, "A quote kept alongside events") && hasText(screen, "Second event"), "quote and both events coexist");
  data.connected = false;
  updateDashboardView(data);
  check(hasText(screen, "Updated 12:00  Offline - cached") && hasText(screen, "First event"), "disconnect keeps cached content");
  data.connected = true;
  data.weatherStale = true;
  updateDashboardView(data);
  check(hasText(screen, "Updated 12:00  Weather cached"), "failed weather refresh while online");
  data.events[0] = {};
  data.events[1] = {};
  updateDashboardView(data);
  check(hasText(screen, "No upcoming events") && !hasText(screen, "First event"), "successful empty calendar clears old events");
  data.calendarAvailable = false;
  data.quote = "";
  updateDashboardView(data);
  check(hasText(screen, "Calendar unavailable") && !hasText(screen, "No upcoming events"), "failed calendar differs from empty");
  check(hasText(screen, "Quote unavailable") && !hasText(screen, "Author"), "missing quote clears attribution");
  for (int i = 0; i < 25; ++i) {
    updateDashboardView(DashboardViewData{});
    updateDashboardView(data);
  }
  check(objectCount(screen) == initialCount, "state changes reuse the widget tree");
  lv_display_delete(display);
  return failures ? 1 : 0;
}
