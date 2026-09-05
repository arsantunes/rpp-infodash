/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * Copyright (C) 2022-2024 Luke Marzen
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "renderer.h"

#include <lvgl.h>

#include "weather_icons_font.h"

namespace
{
lv_font_t *currentIconFont = nullptr;
lv_font_t *forecastIconFont = nullptr;

lv_obj_t *locationLabel = nullptr;
lv_obj_t *dateLabel = nullptr;
lv_obj_t *currentIconLabel = nullptr;
lv_obj_t *temperatureLabel = nullptr;
lv_obj_t *descriptionLabel = nullptr;
lv_obj_t *forecastIconLabel = nullptr;
lv_obj_t *forecastTemperatureLabel = nullptr;

void makeTransparent(lv_obj_t *object)
{
  lv_obj_remove_style_all(object);
  lv_obj_set_style_bg_opa(object, LV_OPA_TRANSP, 0);
  lv_obj_set_style_border_width(object, 0, 0);
  lv_obj_set_style_pad_all(object, 0, 0);
}

const char *weatherIconGlyph(WeatherIconId icon)
{
  switch (icon)
  {
  case WeatherIconId::ClearDay:
    return "\xEF\x80\x8D"; // U+F00D, wi-day-sunny
  case WeatherIconId::ClearNight:
    return "\xEF\x80\xAE"; // U+F02E, wi-night-clear
  case WeatherIconId::Cloudy:
    return "\xEF\x80\x93"; // U+F013, wi-cloudy
  case WeatherIconId::Fog:
    return "\xEF\x80\x94"; // U+F014, wi-fog
  case WeatherIconId::Rain:
    return "\xEF\x80\x99"; // U+F019, wi-rain
  case WeatherIconId::Snow:
    return "\xEF\x80\x9B"; // U+F01B, wi-snow
  case WeatherIconId::Thunderstorm:
    return "\xEF\x80\x9E"; // U+F01E, wi-thunderstorm
  case WeatherIconId::Unknown:
  default:
    return "\xEF\x81\xBB"; // U+F07B, wi-na
  }
}

lv_obj_t *createLabel(lv_obj_t *parent, const lv_font_t *font)
{
  lv_obj_t *label = lv_label_create(parent);
  makeTransparent(label);
  lv_obj_set_style_text_color(label, lv_color_black(), 0);
  lv_obj_set_style_text_font(label, font, 0);
  return label;
}
} // namespace

void initDashboardView()
{
  LV_LOG_USER("before TinyTTF");
  currentIconFont = lv_tiny_ttf_create_data_ex(
      weatherIconsTtf, weatherIconsTtfSize, 196, LV_FONT_KERNING_NONE, 1);
  forecastIconFont = lv_tiny_ttf_create_data_ex(
      weatherIconsTtf, weatherIconsTtfSize, 64, LV_FONT_KERNING_NONE, 1);
  LV_LOG_USER("after TinyTTF");
  if (currentIconFont == nullptr || forecastIconFont == nullptr)
  {
    LV_LOG_ERROR("Weather font allocation failed; using '?' for missing icons");
  }

  lv_obj_t *screen = lv_screen_active();
  lv_obj_set_style_bg_color(screen, lv_color_white(), 0);
  lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
  lv_obj_set_style_text_color(screen, lv_color_black(), 0);
  lv_obj_set_style_pad_all(screen, 16, 0);
  lv_obj_set_style_pad_row(screen, 8, 0);
  lv_obj_set_style_pad_column(screen, 16, 0);

  static const int32_t columns[] = {240, LV_GRID_FR(1), 200, LV_GRID_TEMPLATE_LAST};
  static const int32_t rows[] = {56, LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  lv_obj_set_grid_dsc_array(screen, columns, rows);

  lv_obj_t *header = lv_obj_create(screen);
  makeTransparent(header);
  lv_obj_set_size(header, LV_PCT(100), LV_PCT(100));
  lv_obj_set_grid_cell(header, LV_GRID_ALIGN_STRETCH, 0, 3,
                       LV_GRID_ALIGN_STRETCH, 0, 1);
  lv_obj_set_flex_flow(header, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(header, LV_FLEX_ALIGN_SPACE_BETWEEN,
                        LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  locationLabel = createLabel(header, &lv_font_montserrat_20);
  dateLabel = createLabel(header, &lv_font_montserrat_20);
  lv_obj_set_flex_grow(locationLabel, 1);
  lv_obj_set_height(locationLabel, lv_font_montserrat_20.line_height);
  lv_label_set_long_mode(locationLabel, LV_LABEL_LONG_MODE_DOTS);

  currentIconLabel = createLabel(
      screen, currentIconFont != nullptr ? currentIconFont : &lv_font_montserrat_48);
  lv_obj_set_grid_cell(currentIconLabel, LV_GRID_ALIGN_CENTER, 0, 1,
                       LV_GRID_ALIGN_CENTER, 1, 1);

  lv_obj_t *conditions = lv_obj_create(screen);
  makeTransparent(conditions);
  lv_obj_set_size(conditions, LV_PCT(100), LV_PCT(100));
  lv_obj_set_grid_cell(conditions, LV_GRID_ALIGN_STRETCH, 1, 1,
                       LV_GRID_ALIGN_STRETCH, 1, 1);
  lv_obj_set_flex_flow(conditions, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(conditions, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  temperatureLabel = createLabel(conditions, &lv_font_montserrat_48);
  descriptionLabel = createLabel(conditions, &lv_font_montserrat_20);
  lv_obj_set_width(descriptionLabel, LV_PCT(100));
  lv_obj_set_style_max_height(descriptionLabel, 160, 0);
  lv_label_set_long_mode(descriptionLabel, LV_LABEL_LONG_MODE_DOTS);
  lv_obj_set_style_text_align(descriptionLabel, LV_TEXT_ALIGN_CENTER, 0);

  lv_obj_t *forecast = lv_obj_create(screen);
  makeTransparent(forecast);
  lv_obj_set_size(forecast, LV_PCT(100), LV_PCT(100));
  lv_obj_set_grid_cell(forecast, LV_GRID_ALIGN_STRETCH, 2, 1,
                       LV_GRID_ALIGN_STRETCH, 1, 1);
  lv_obj_set_flex_flow(forecast, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(forecast, LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

  lv_obj_t *forecastTitle = createLabel(forecast, &lv_font_montserrat_20);
  lv_label_set_text(forecastTitle, "Tomorrow");
  forecastIconLabel = createLabel(
      forecast, forecastIconFont != nullptr ? forecastIconFont : &lv_font_montserrat_48);
  forecastTemperatureLabel = createLabel(forecast, &lv_font_montserrat_20);

  DashboardViewData placeholder = {
      "Location", "Date", "Waiting for weather", 0, WeatherIconId::Unknown,
      0, 0, WeatherIconId::Unknown};
  updateDashboardView(placeholder);
  LV_LOG_USER("after UI creation");
}

void updateDashboardView(const DashboardViewData &data)
{
  lv_label_set_text(locationLabel, data.location != nullptr ? data.location : "");
  lv_label_set_text(dateLabel, data.date != nullptr ? data.date : "");
  lv_label_set_text(currentIconLabel,
                    currentIconFont != nullptr ? weatherIconGlyph(data.currentIcon) : "?");
  lv_label_set_text_fmt(temperatureLabel, "%d\xC2\xB0" "F", data.currentTemperatureF);
  lv_label_set_text(descriptionLabel, data.description != nullptr ? data.description : "");
  lv_label_set_text(forecastIconLabel,
                    forecastIconFont != nullptr ? weatherIconGlyph(data.forecastIcon) : "?");
  lv_label_set_text_fmt(forecastTemperatureLabel, "H %d\xC2\xB0  L %d\xC2\xB0",
                        data.forecastHighF, data.forecastLowF);
}
