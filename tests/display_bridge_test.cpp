/* Copyright (C) 2026 Arthur Antunes; SPDX-License-Identifier: GPL-3.0-or-later */
#include "hardware/epaper_display.h"
#include "views/dashboard_view.h"
#include "config.h"
#include <lvgl.h>
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <string>
#include <unordered_map>
#include <src/draw/lv_draw_buf_private.h>

namespace {
std::unordered_map<void *, size_t> allocations;
size_t liveBytes = 0, peakBytes = 0, largestBuffer = 0;
lv_draw_buf_malloc_cb_t fontMalloc, imageMalloc;
lv_draw_buf_free_cb_t fontFree, imageFree;
void *track(void *ptr, size_t size) {
  if (ptr) { allocations[ptr] = size; liveBytes += size; peakBytes = (std::max)(peakBytes, liveBytes); }
  largestBuffer = (std::max)(largestBuffer, size);
  return ptr;
}
void untrack(void *ptr) {
  auto it = allocations.find(ptr);
  if (it != allocations.end()) { liveBytes -= it->second; allocations.erase(it); }
}
void *allocateFont(size_t size, lv_color_format_t cf) { return track(fontMalloc(size, cf), size); }
void *allocateImage(size_t size, lv_color_format_t cf) { return track(imageMalloc(size, cf), size); }
void releaseFont(void *ptr) { untrack(ptr); fontFree(ptr); }
void releaseImage(void *ptr) { untrack(ptr); imageFree(ptr); }
}


int main(int argc, char **argv)
{
  int failures = 0;
  auto check = [&](bool result, const char *name) {
    if (!result) { std::fprintf(stderr, "FAIL: %s\n", name); ++failures; }
  };
  initDisplay(); // Compiles and executes the real Pico bridge with fake hardware.
  auto *screen = lv_screen_active();
  lv_obj_set_style_bg_color(screen, lv_color_white(), 0);
  lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
  auto *rect = lv_obj_create(screen);
  lv_obj_remove_style_all(rect);
  lv_obj_set_pos(rect, 13, 43); // Unaligned x and a partial-buffer row boundary.
  lv_obj_set_size(rect, 19, 70);
  lv_obj_set_style_bg_color(rect, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(rect, LV_OPA_COVER, 0);
  refreshDisplay();
  int mismatches = 0;
  for (int y = 0; y < SCREEN_HEIGTH; ++y)
    for (int x = 0; x < SCREEN_WIDTH; ++x)
      if (myScreen.blackPixels[y * SCREEN_WIDTH + x] !=
          (x >= 13 && x < 32 && y >= 43 && y < 113)) ++mismatches;
  check(mismatches == 0, "I1 pixel polarity, coordinates, stride and partial areas");
  check(myScreen.flushes == 1, "one physical flush for the complete screen");
  lv_obj_delete(rect);
  refreshDisplay();
  check(std::count(myScreen.blackPixels.begin(), myScreen.blackPixels.end(), true) == 0,
        "next update erases old pixels");
  check(myScreen.flushes == 2, "one physical flush per subsequent update");
  auto *fontHandlers = lv_draw_buf_get_font_handlers();
  auto *imageHandlers = lv_draw_buf_get_image_handlers();
  fontMalloc = fontHandlers->buf_malloc_cb;
  fontFree = fontHandlers->buf_free_cb;
  imageMalloc = imageHandlers->buf_malloc_cb;
  imageFree = imageHandlers->buf_free_cb;
  fontHandlers->buf_malloc_cb = allocateFont;
  fontHandlers->buf_free_cb = releaseFont;
  imageHandlers->buf_malloc_cb = allocateImage;
  imageHandlers->buf_free_cb = releaseImage;
  initDashboardView();
  DashboardViewData data;
  data.location = "Houston, TX";
  data.weatherAvailable = true;
  data.currentTemperatureF = 60;
  data.currentIcon = WeatherIconId::DayCloudy;
  data.connected = data.calendarAvailable = true;
  data.date = "Sunday, September 6";
  data.description = "Scattered clouds";
  data.sunrise = "07:16";
  data.sunset = "19:31";
  data.windMph = 6;
  data.outdoorHumidity = 82;
  data.commute[0] = "13 mins";
  data.commute[1] = "20 mins";
  data.pm2p5 = 8; data.pm10 = 9; data.pmDescription = "Good";
  data.vocIndex = 0; data.vocDescription = "Clean";
  data.indoorTemperatureF = 75; data.indoorHumidity = 45.6f;
  data.quote = "Besides, he who is feared, fears also; no one has been able to arouse terror and live in peace of mind.";
  data.quoteAuthor = "Seneca";
  data.events[0] = {"7 Sep @12:00", "Lunch with friends"};
  data.events[1] = {"8 Sep @18:00", "Dinner with family"};
  data.updatedAt = "09:00:00";
  for (auto &day : data.forecast) day = {"Mon", 82, 65, WeatherIconId::DayCloudy};
  updateDashboardView(data);
  refreshDisplay();
  check(std::count(myScreen.blackPixels.begin(), myScreen.blackPixels.end(), true) > 1000,
        "shared dashboard produces monochrome pixels");
  check(myScreen.flushes == 3 && myScreen.invalidPoints == 0,
        "dashboard flush stays inside the panel");
  const auto connectedPixels = myScreen.blackPixels;
  auto exportFrame = [&](const char *name) {
    if (argc != 2) return;
    std::ofstream file(std::string(argv[1]) + "/" + name + ".pgm", std::ios::binary);
    file << "P5\n" << SCREEN_WIDTH << " " << SCREEN_HEIGTH << "\n255\n";
    for (bool black : myScreen.blackPixels) file.put(black ? 0 : 255);
    check(bool(file), "preview frame exported");
  };
  exportFrame("connected");
  data.connected = false;
  updateDashboardView(data);
  refreshDisplay();
  int footerChanges = 0, otherChanges = 0;
  for (int y = 0; y < SCREEN_HEIGTH; ++y)
    for (int x = 0; x < SCREEN_WIDTH; ++x)
      if (connectedPixels[y * SCREEN_WIDTH + x] != myScreen.blackPixels[y * SCREEN_WIDTH + x]) {
        if (x >= 760 && y >= 448) ++footerChanges;
        else ++otherChanges;
      }
  check(footerChanges > 0 && otherChanges == 0, "offline state changes only the footer icon pixels");
  exportFrame("disconnected");
  data.connected = true;
  updateDashboardView(data);
  refreshDisplay();
  check(connectedPixels == myScreen.blackPixels, "recovery removes the slash without leftover pixels");
  for (int icon = 0; icon <= static_cast<int>(WeatherIconId::Unknown); ++icon) {
    data.currentIcon = static_cast<WeatherIconId>(icon);
    for (auto &day : data.forecast) day.icon = data.currentIcon;
    updateDashboardView(data);
    refreshDisplay();
    int ink = 0;
    for (int y = 12; y < 232; ++y)
      for (int x = 12; x < 244; ++x) ink += myScreen.blackPixels[y * SCREEN_WIDTH + x];
    check(ink > 50, "every weather variant renders an icon");
  }
  std::printf("Glyph scratch: largest=%zu, peak live=%zu bytes\n", largestBuffer, peakBytes);
  check(largestBuffer <= 8192 && peakBytes <= 8192, "glyph rendering stays within an 8 KiB scratch budget");
  check(liveBytes == 0, "glyph scratch released after rendering");
  lv_display_delete(lv_display_get_default());
  return failures ? 1 : 0;
}
