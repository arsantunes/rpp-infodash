/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * Copyright (C) 2022-2024 Luke Marzen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "renderer.h"
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <lvgl.h>
#include "weather_icons_font.h"

namespace
{
lv_font_t *currentFont, *forecastFont, *metricFont;
lv_obj_t *location, *date, *currentIcon, *temperature, *feelsLike, *description;
lv_obj_t *quote, *author, *footer;
lv_obj_t *metrics[10];
struct ForecastWidgets { lv_obj_t *day, *icon, *temperature; } forecast[5];
struct EventWidgets { lv_obj_t *when, *summary, *icon; } events[2];

const char *textOr(const char *text, const char *fallback = "--")
{
  return text != nullptr && text[0] != '\0' ? text : fallback;
}

void plain(lv_obj_t *object)
{
  lv_obj_remove_style_all(object);
  lv_obj_remove_flag(object, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_text_color(object, lv_color_black(), 0);
}

lv_obj_t *panel(lv_obj_t *parent)
{
  lv_obj_t *object = lv_obj_create(parent);
  plain(object);
  return object;
}

lv_obj_t *label(lv_obj_t *parent, const lv_font_t *font, const char *text = "")
{
  lv_obj_t *object = lv_label_create(parent);
  plain(object);
  lv_obj_set_style_text_font(object, font, 0);
  lv_label_set_text(object, text);
  lv_label_set_long_mode(object, LV_LABEL_LONG_MODE_DOTS);
  return object;
}

void cell(lv_obj_t *object, int col, int row, int rowSpan = 1)
{
  lv_obj_set_grid_cell(object, LV_GRID_ALIGN_STRETCH, col, 1,
                       LV_GRID_ALIGN_STRETCH, row, rowSpan);
}

void column(lv_obj_t *object, int gap = 0)
{
  lv_obj_set_flex_flow(object, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(object, gap, 0);
}

lv_obj_t *line(lv_obj_t *parent, const lv_font_t *font, int height, const char *text = "")
{
  lv_obj_t *object = label(parent, font, text);
  lv_obj_set_size(object, LV_PCT(100), height);
  return object;
}

const char *weatherGlyph(WeatherIconId icon)
{
  // Glyph mapping: erikflowers/weather-icons/css/weather-icons.css
  switch (icon)
  {
  case WeatherIconId::DayThunderstorm: return "\xEF\x80\x90";
  case WeatherIconId::NightThunderstorm: return "\xEF\x80\xAD";
  case WeatherIconId::Thunderstorm: return "\xEF\x80\x9E";
  case WeatherIconId::DayStormShowers: return "\xEF\x80\x8E";
  case WeatherIconId::NightStormShowers: return "\xEF\x80\xAC";
  case WeatherIconId::StormShowers: return "\xEF\x80\x9D";
  case WeatherIconId::DayShowers: return "\xEF\x80\x89";
  case WeatherIconId::NightShowers: return "\xEF\x80\xA9";
  case WeatherIconId::Showers: return "\xEF\x80\x9A";
  case WeatherIconId::DayRainWind: return "\xEF\x80\x87";
  case WeatherIconId::DayRain: return "\xEF\x80\x88";
  case WeatherIconId::NightRainWind: return "\xEF\x80\xA7";
  case WeatherIconId::NightRain: return "\xEF\x80\xA8";
  case WeatherIconId::RainWind: return "\xEF\x80\x98";
  case WeatherIconId::Rain: return "\xEF\x80\x99";
  case WeatherIconId::DayRainMix: return "\xEF\x80\x86";
  case WeatherIconId::NightRainMix: return "\xEF\x80\xA6";
  case WeatherIconId::RainMix: return "\xEF\x80\x97";
  case WeatherIconId::DaySnowWind: return "\xEF\x81\xA5";
  case WeatherIconId::DaySnow: return "\xEF\x80\x8A";
  case WeatherIconId::NightSnowWind: return "\xEF\x81\xA7";
  case WeatherIconId::NightSnow: return "\xEF\x80\xAA";
  case WeatherIconId::SnowWind: return "\xEF\x81\xA4";
  case WeatherIconId::Snow: return "\xEF\x80\x9B";
  case WeatherIconId::DaySleet: return "\xEF\x82\xB2";
  case WeatherIconId::NightSleet: return "\xEF\x82\xB4";
  case WeatherIconId::Sleet: return "\xEF\x82\xB5";
  case WeatherIconId::DayFog: return "\xEF\x80\x83";
  case WeatherIconId::NightFog: return "\xEF\x81\x8A";
  case WeatherIconId::Fog: return "\xEF\x80\x94";
  case WeatherIconId::Smoke: return "\xEF\x81\xA2";
  case WeatherIconId::DayHaze: return "\xEF\x82\xB6";
  case WeatherIconId::Dust: return "\xEF\x81\xA3";
  case WeatherIconId::Sandstorm: return "\xEF\x82\x82";
  case WeatherIconId::Volcano: return "\xEF\x83\x88";
  case WeatherIconId::CloudyGusts: return "\xEF\x80\x91";
  case WeatherIconId::Tornado: return "\xEF\x81\x96";
  case WeatherIconId::StrongWind: return "\xEF\x81\x90";
  case WeatherIconId::ClearNight: return "\xEF\x80\xAE";
  case WeatherIconId::Stars: return "\xEF\x81\xB7";
  case WeatherIconId::ClearDay: return "\xEF\x80\x8D";
  case WeatherIconId::NightPartlyCloudy: return "\xEF\x82\x81";
  case WeatherIconId::DaySunnyOvercast: return "\xEF\x80\x8C";
  case WeatherIconId::DayCloudyGusts: return "\xEF\x80\x80";
  case WeatherIconId::NightCloudyGusts: return "\xEF\x80\xA2";
  case WeatherIconId::NightCloudy: return "\xEF\x82\x86";
  case WeatherIconId::Cloud: return "\xEF\x81\x81";
  case WeatherIconId::DayCloudy: return "\xEF\x80\x82";
  case WeatherIconId::Cloudy: return "\xEF\x80\x93";
  case WeatherIconId::Unknown: return "\xEF\x81\xBB";
  default: return "\xEF\x81\xBB";
  }
}

void number(char *buffer, size_t size, float value, int precision = 0)
{
  if (std::isfinite(value)) std::snprintf(buffer, size, "%.*f", precision, value);
  else std::snprintf(buffer, size, "--");
}

void measurement(lv_obj_t *object, float value, const char *suffix, int precision = 0)
{
  char buffer[24];
  number(buffer, sizeof(buffer), value, precision);
  lv_label_set_text_fmt(object, "%s%s", buffer, std::isfinite(value) ? suffix : "");
}
} // namespace

void initDashboardView()
{
  LV_LOG_USER("before TinyTTF");
  // Sun/moon and wind variants are wider than the basic glyphs. These sizes
  // fit the existing weather cells without scaling or another font asset.
  currentFont = lv_tiny_ttf_create_data_ex(weatherIconsTtf, weatherIconsTtfSize, 160, LV_FONT_KERNING_NONE, 1);
  forecastFont = lv_tiny_ttf_create_data_ex(weatherIconsTtf, weatherIconsTtfSize, 48, LV_FONT_KERNING_NONE, 1);
  metricFont = lv_tiny_ttf_create_data_ex(weatherIconsTtf, weatherIconsTtfSize, 36, LV_FONT_KERNING_NONE, 1);
  LV_LOG_USER("after TinyTTF");
  if (!currentFont || !forecastFont || !metricFont) LV_LOG_ERROR("Weather font allocation failed");

  lv_obj_t *screen = lv_screen_active();
  plain(screen);
  lv_obj_set_style_bg_color(screen, lv_color_white(), 0);
  lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
  lv_obj_set_style_pad_all(screen, 12, 0);
  lv_obj_set_style_pad_column(screen, 16, 0);
  lv_obj_set_style_pad_row(screen, 8, 0);
  static const int32_t cols[] = {360, LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static const int32_t rows[] = {52, 160, LV_GRID_FR(1), 18, LV_GRID_TEMPLATE_LAST};
  lv_obj_set_grid_dsc_array(screen, cols, rows);

  auto *conditions = panel(screen);
  cell(conditions, 0, 0, 2);
  static const int32_t currentCols[] = {232, LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static const int32_t currentRows[] = {LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  lv_obj_set_grid_dsc_array(conditions, currentCols, currentRows);
  currentIcon = label(conditions, currentFont ? currentFont : &lv_font_montserrat_48);
  lv_obj_set_grid_cell(currentIcon, LV_GRID_ALIGN_CENTER, 0, 1, LV_GRID_ALIGN_CENTER, 0, 1);
  auto *readings = panel(conditions);
  cell(readings, 1, 0);
  column(readings, 4);
  lv_obj_set_flex_align(readings, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  temperature = line(readings, &lv_font_montserrat_48, 58);
  feelsLike = line(readings, &lv_font_montserrat_14, 34);
  description = line(readings, &lv_font_montserrat_14, 36);

  auto *header = panel(screen);
  cell(header, 1, 0);
  column(header);
  location = line(header, &lv_font_montserrat_28, 32);
  date = line(header, &lv_font_montserrat_14, 18);
  lv_obj_set_style_text_align(location, LV_TEXT_ALIGN_RIGHT, 0);
  lv_obj_set_style_text_align(date, LV_TEXT_ALIGN_RIGHT, 0);

  auto *forecastPanel = panel(screen);
  cell(forecastPanel, 1, 1);
  lv_obj_set_flex_flow(forecastPanel, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(forecastPanel, 4, 0);
  for (auto &item : forecast)
  {
    auto *day = panel(forecastPanel);
    lv_obj_set_size(day, 0, LV_PCT(100));
    lv_obj_set_flex_grow(day, 1);
    column(day, 6);
    item.day = line(day, &lv_font_montserrat_20, 24);
    item.icon = line(day, forecastFont ? forecastFont : &lv_font_montserrat_48, 76);
    item.temperature = line(day, &lv_font_montserrat_12, 18);
    for (auto *object : {item.day, item.icon, item.temperature})
      lv_obj_set_style_text_align(object, LV_TEXT_ALIGN_CENTER, 0);
  }

  auto *metricPanel = panel(screen);
  cell(metricPanel, 0, 2, 2);
  static const int32_t metricCols[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static const int32_t metricRows[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  lv_obj_set_grid_dsc_array(metricPanel, metricCols, metricRows);
  lv_obj_set_style_pad_column(metricPanel, 8, 0);
  lv_obj_set_style_pad_row(metricPanel, 4, 0);
  const char *names[] = {"Sunrise", "Sunset", "Wind", "Humidity", "Office #1", "Office #2", "Air quality", "VOC", "Indoor temp", "Indoor humidity"};
  const char *glyphs[] = {"\xEF\x81\x91", "\xEF\x81\x92", "\xEF\x81\x90", "\xEF\x81\xBA", "\xEF\x82\x8C", "\xEF\x82\x8C", "\xEF\x81\xA3", "\xEF\x81\xA2", "\xEF\x81\x95", "\xEF\x81\xBA"};
  for (int i = 0; i < 10; ++i)
  {
    auto *item = panel(metricPanel);
    cell(item, i % 2, i / 2);
    lv_obj_set_flex_flow(item, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(item, 4, 0);
    lv_obj_set_flex_align(item, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    auto *icon = label(item, metricFont ? metricFont : &lv_font_montserrat_28, metricFont ? glyphs[i] : "?");
    lv_obj_set_width(icon, 44);
    auto *value = panel(item);
    lv_obj_set_size(value, 0, LV_PCT(100));
    lv_obj_set_flex_grow(value, 1);
    column(value, 1);
    line(value, &lv_font_montserrat_12, 15, names[i]);
    metrics[i] = line(value, &lv_font_montserrat_20, 25);
  }

  auto *content = panel(screen);
  cell(content, 1, 2);
  lv_obj_set_style_border_side(content, LV_BORDER_SIDE_LEFT, 0);
  lv_obj_set_style_border_width(content, 1, 0);
  lv_obj_set_style_border_color(content, lv_color_black(), 0);
  lv_obj_set_style_border_opa(content, LV_OPA_COVER, 0);
  lv_obj_set_style_pad_left(content, 12, 0);
  column(content, 6);
  quote = line(content, &lv_font_montserrat_20, 0);
  lv_obj_set_flex_grow(quote, 1);
  author = line(content, &lv_font_montserrat_12, 15);
  lv_obj_set_style_text_align(author, LV_TEXT_ALIGN_RIGHT, 0);
  for (auto &event : events)
  {
    auto *row = panel(content);
    lv_obj_set_size(row, LV_PCT(100), 44);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(row, 8, 0);
    auto *icon = label(row, &lv_font_montserrat_28, LV_SYMBOL_LIST);
    event.icon = icon;
    lv_obj_set_width(icon, 30);
    auto *text = panel(row);
    lv_obj_set_size(text, 0, LV_PCT(100));
    lv_obj_set_flex_grow(text, 1);
    column(text);
    event.when = line(text, &lv_font_montserrat_12, 16);
    event.summary = line(text, &lv_font_montserrat_20, 25);
  }
  footer = label(screen, &lv_font_montserrat_12);
  cell(footer, 1, 3);
  lv_obj_set_style_text_align(footer, LV_TEXT_ALIGN_RIGHT, 0);
  updateDashboardView(DashboardViewData{});
  LV_LOG_USER("after UI creation");
}

void updateDashboardView(const DashboardViewData &data)
{
  lv_label_set_text(location, textOr(data.location, "Location"));
  lv_label_set_text(date, textOr(data.date, "Waiting for time"));
  const char *glyph = weatherGlyph(data.weatherAvailable ? data.currentIcon : WeatherIconId::Unknown);
  lv_label_set_text(currentIcon, currentFont ? glyph : "?");
  if (currentFont)
  {
    // Weather Icons uses three-byte UTF-8 private-use glyphs. Center their ink,
    // since the font's advance and tall line box include asymmetric whitespace.
    const auto *bytes = reinterpret_cast<const unsigned char *>(glyph);
    uint32_t codepoint = ((bytes[0] & 0x0f) << 12) | ((bytes[1] & 0x3f) << 6) | (bytes[2] & 0x3f);
    lv_font_glyph_dsc_t bounds{};
    if (lv_font_get_glyph_dsc(currentFont, &bounds, codepoint, 0))
    {
      lv_obj_set_style_translate_x(currentIcon, (bounds.adv_w - bounds.box_w) / 2 - bounds.ofs_x, 0);
      lv_obj_set_style_translate_y(currentIcon, currentFont->base_line + bounds.ofs_y + bounds.box_h / 2 - currentFont->line_height / 2, 0);
    }
  }
  measurement(temperature, data.weatherAvailable ? data.currentTemperatureF : unavailableMeasurement, "\xC2\xB0" "F");
  char value[24];
  number(value, sizeof(value), data.weatherAvailable ? data.feelsLikeF : unavailableMeasurement);
  lv_label_set_text_fmt(feelsLike, "Feels like %s%s", value, data.weatherAvailable && std::isfinite(data.feelsLikeF) ? "\xC2\xB0" "F" : "");
  lv_label_set_text(description, data.weatherAvailable
      ? textOr(data.description, data.currentIcon == WeatherIconId::Unknown ? "Unknown weather" : "")
      : "Weather unavailable");
  for (int i = 0; i < 5; ++i)
  {
    lv_label_set_text(forecast[i].day, textOr(data.forecast[i].day));
    lv_label_set_text(forecast[i].icon, forecastFont ? weatherGlyph(data.forecast[i].icon) : "?");
    char high[24], low[24];
    number(high, sizeof(high), data.forecast[i].highF);
    number(low, sizeof(low), data.forecast[i].lowF);
    lv_label_set_text_fmt(forecast[i].temperature, "%s%s / %s%s", high,
        std::isfinite(data.forecast[i].highF) ? "\xC2\xB0" : "", low,
        std::isfinite(data.forecast[i].lowF) ? "\xC2\xB0" : "");
  }
  lv_label_set_text(metrics[0], textOr(data.sunrise));
  lv_label_set_text(metrics[1], textOr(data.sunset));
  measurement(metrics[2], data.windMph, " mph");
  measurement(metrics[3], data.outdoorHumidity, "%");
  for (int i = 0; i < 2; ++i) lv_label_set_text(metrics[4 + i], textOr(data.commute[i]));
  char pm[24];
  number(value, sizeof(value), data.pm2p5);
  number(pm, sizeof(pm), data.pm10);
  if (std::isfinite(data.pm2p5) && std::isfinite(data.pm10))
    lv_label_set_text_fmt(metrics[6], "%s-%s %s", value, pm, textOr(data.pmDescription, ""));
  else lv_label_set_text(metrics[6], "--");
  number(value, sizeof(value), data.vocIndex);
  lv_label_set_text_fmt(metrics[7], "%s %s", value, std::isfinite(data.vocIndex) ? textOr(data.vocDescription, "") : "");
  measurement(metrics[8], data.indoorTemperatureF, "\xC2\xB0" "F");
  measurement(metrics[9], data.indoorHumidity, "%", 1);
  lv_label_set_text(quote, textOr(data.quote, "Quote unavailable"));
  lv_label_set_text(author, textOr(data.quote, "")[0] ? textOr(data.quoteAuthor, "") : "");
  for (int i = 0; i < 2; ++i)
  {
    bool present = data.calendarAvailable &&
        (textOr(data.events[i].summary, "")[0] || textOr(data.events[i].when, "")[0]);
    lv_obj_set_style_opa(events[i].icon, static_cast<lv_opa_t>(present ? LV_OPA_COVER : LV_OPA_TRANSP), 0);
    lv_label_set_text(events[i].when, present ? textOr(data.events[i].when, "") : "");
    const char *empty = data.calendarAvailable ? "No upcoming events" : "Calendar unavailable";
    lv_label_set_text(events[i].summary, present ? textOr(data.events[i].summary, "Untitled event") : (i == 0 ? empty : ""));
  }
  const char *status = data.connected
      ? (data.weatherStale ? "Weather cached" : LV_SYMBOL_WIFI)
      : (data.hasCachedContent ? "Offline - cached" : "Offline - no data");
  if (textOr(data.updatedAt, "")[0])
    lv_label_set_text_fmt(footer, "Updated %s  %s", data.updatedAt, status);
  else lv_label_set_text_fmt(footer, "Not updated  %s", status);
}
