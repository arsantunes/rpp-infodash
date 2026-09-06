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
constexpr int currentWeatherFontSize = 120, forecastWeatherFontSize = 48, metricWeatherFontSize = 36;
lv_font_t *currentFont, *forecastFont, *metricFont;
struct CurrentConditionsWidgets { lv_obj_t *icon, *temperature, *feelsLike; } currentConditions;
struct HeaderWidgets { lv_obj_t *location, *date; } header;
struct ForecastWidgets { lv_obj_t *day, *icon, *temperature; } forecast[5];
struct MetricWidgets {
  lv_obj_t *sunrise, *sunset, *wind, *outdoorHumidity, *officeOne, *officeTwo;
  lv_obj_t *airQuality, *voc, *indoorTemperature, *indoorHumidity;
} metrics;
struct QuoteCalendarWidgets { lv_obj_t *quote, *author; } quoteCalendar;
struct EventWidgets { lv_obj_t *when, *summary, *icon; } events[2];
lv_obj_t *footer;

// METRIC_GLYPHS_BEGIN
constexpr const char *sunriseGlyph = "\xEF\x81\x91";
constexpr const char *sunsetGlyph = "\xEF\x81\x92";
constexpr const char *windGlyph = "\xEF\x81\x90";
constexpr const char *humidityGlyph = "\xEF\x81\xBA";
constexpr const char *officeGlyph = "\xEF\x82\x8C";
constexpr const char *airQualityGlyph = "\xEF\x81\xA3";
constexpr const char *vocGlyph = "\xEF\x81\xA2";
constexpr const char *indoorTemperatureGlyph = "\xEF\x81\x95";
// METRIC_GLYPHS_END

const char *textOr(const char *text, const char *fallback = "--") { return text && text[0] ? text : fallback; }
void applyPlainStyle(lv_obj_t *object) {
  lv_obj_remove_style_all(object); lv_obj_remove_flag(object, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_text_color(object, lv_color_black(), 0);
}
lv_obj_t *createPanel(lv_obj_t *parent) { auto *object = lv_obj_create(parent); applyPlainStyle(object); return object; }
lv_obj_t *createLabel(lv_obj_t *parent, const lv_font_t *font, const char *text = "") {
  auto *object = lv_label_create(parent); applyPlainStyle(object); lv_obj_set_style_text_font(object, font, 0);
  lv_label_set_text(object, text); lv_label_set_long_mode(object, LV_LABEL_LONG_MODE_DOTS); return object;
}
void placeInGrid(lv_obj_t *object, int column, int row, int rowSpan = 1) {
  lv_obj_set_grid_cell(object, LV_GRID_ALIGN_STRETCH, column, 1, LV_GRID_ALIGN_STRETCH, row, rowSpan);
}
void configureColumn(lv_obj_t *object, int rowGap = 0) {
  lv_obj_set_flex_flow(object, LV_FLEX_FLOW_COLUMN); lv_obj_set_style_pad_row(object, rowGap, 0);
}
lv_obj_t *createTextLine(lv_obj_t *parent, const lv_font_t *font, int height, const char *text = "") {
  auto *object = createLabel(parent, font, text); lv_obj_set_size(object, LV_PCT(100), height); return object;
}

// WEATHER_GLYPH_MAPPINGS_BEGIN
const char *weatherGlyph(WeatherIconId icon)
{
  // Glyph mapping: erikflowers/weather-icons/css/weather-icons.css
  switch (icon) {
  case WeatherIconId::DayThunderstorm: return "\xEF\x80\x90"; case WeatherIconId::NightThunderstorm: return "\xEF\x80\xAD";
  case WeatherIconId::Thunderstorm: return "\xEF\x80\x9E"; case WeatherIconId::DayStormShowers: return "\xEF\x80\x8E";
  case WeatherIconId::NightStormShowers: return "\xEF\x80\xAC"; case WeatherIconId::StormShowers: return "\xEF\x80\x9D";
  case WeatherIconId::DayShowers: return "\xEF\x80\x89"; case WeatherIconId::NightShowers: return "\xEF\x80\xA9";
  case WeatherIconId::Showers: return "\xEF\x80\x9A"; case WeatherIconId::DayRainWind: return "\xEF\x80\x87";
  case WeatherIconId::DayRain: return "\xEF\x80\x88"; case WeatherIconId::NightRainWind: return "\xEF\x80\xA7";
  case WeatherIconId::NightRain: return "\xEF\x80\xA8"; case WeatherIconId::RainWind: return "\xEF\x80\x98";
  case WeatherIconId::Rain: return "\xEF\x80\x99"; case WeatherIconId::DayRainMix: return "\xEF\x80\x86";
  case WeatherIconId::NightRainMix: return "\xEF\x80\xA6"; case WeatherIconId::RainMix: return "\xEF\x80\x97";
  case WeatherIconId::DaySnowWind: return "\xEF\x81\xA5"; case WeatherIconId::DaySnow: return "\xEF\x80\x8A";
  case WeatherIconId::NightSnowWind: return "\xEF\x81\xA7"; case WeatherIconId::NightSnow: return "\xEF\x80\xAA";
  case WeatherIconId::SnowWind: return "\xEF\x81\xA4"; case WeatherIconId::Snow: return "\xEF\x80\x9B";
  case WeatherIconId::DaySleet: return "\xEF\x82\xB2"; case WeatherIconId::NightSleet: return "\xEF\x82\xB4";
  case WeatherIconId::Sleet: return "\xEF\x82\xB5"; case WeatherIconId::DayFog: return "\xEF\x80\x83";
  case WeatherIconId::NightFog: return "\xEF\x81\x8A"; case WeatherIconId::Fog: return "\xEF\x80\x94";
  case WeatherIconId::Smoke: return "\xEF\x81\xA2"; case WeatherIconId::DayHaze: return "\xEF\x82\xB6";
  case WeatherIconId::Dust: return "\xEF\x81\xA3"; case WeatherIconId::Sandstorm: return "\xEF\x82\x82";
  case WeatherIconId::Volcano: return "\xEF\x83\x88"; case WeatherIconId::CloudyGusts: return "\xEF\x80\x91";
  case WeatherIconId::Tornado: return "\xEF\x81\x96"; case WeatherIconId::StrongWind: return "\xEF\x81\x90";
  case WeatherIconId::ClearNight: return "\xEF\x80\xAE"; case WeatherIconId::Stars: return "\xEF\x81\xB7";
  case WeatherIconId::ClearDay: return "\xEF\x80\x8D"; case WeatherIconId::NightPartlyCloudy: return "\xEF\x82\x81";
  case WeatherIconId::DaySunnyOvercast: return "\xEF\x80\x8C"; case WeatherIconId::DayCloudyGusts: return "\xEF\x80\x80";
  case WeatherIconId::NightCloudyGusts: return "\xEF\x80\xA2"; case WeatherIconId::NightCloudy: return "\xEF\x82\x86";
  case WeatherIconId::Cloud: return "\xEF\x81\x81"; case WeatherIconId::DayCloudy: return "\xEF\x80\x82";
  case WeatherIconId::Cloudy: return "\xEF\x80\x93"; case WeatherIconId::Unknown: return "\xEF\x81\xBB";
  default: return "\xEF\x81\xBB";
  }
}
// WEATHER_GLYPH_MAPPINGS_END

void formatNumber(char *buffer, size_t size, float value, int precision = 0) {
  if (std::isfinite(value)) std::snprintf(buffer, size, "%.*f", precision, value); else std::snprintf(buffer, size, "--");
}
void setMeasurement(lv_obj_t *object, float value, const char *suffix, int precision = 0) {
  char buffer[24]; formatNumber(buffer, sizeof(buffer), value, precision);
  lv_label_set_text_fmt(object, "%s%s", buffer, std::isfinite(value) ? suffix : "");
}
void initializeFonts() {
  currentFont = createWeatherIconFont(currentWeatherFontSize); forecastFont = createWeatherIconFont(forecastWeatherFontSize);
  metricFont = createWeatherIconFont(metricWeatherFontSize); if (!currentFont || !forecastFont || !metricFont) LV_LOG_ERROR("Weather font allocation failed");
}
void configureScreen() {
  constexpr int screenPadding = 12, columnGap = 16, rowGap = 4;
  // Two-column dashboard: compact conditions/metrics at left; content at right.
  static const int32_t columns[] = {272, LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static const int32_t rows[] = {52, 160, LV_GRID_FR(1), 18, LV_GRID_TEMPLATE_LAST};
  auto *screen = lv_screen_active(); applyPlainStyle(screen); lv_obj_set_style_bg_color(screen, lv_color_white(), 0);
  lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0); lv_obj_set_style_pad_all(screen, screenPadding, 0);
  lv_obj_set_style_pad_column(screen, columnGap, 0); lv_obj_set_style_pad_row(screen, rowGap, 0); lv_obj_set_grid_dsc_array(screen, columns, rows);
}
void createCurrentConditions() {
  constexpr int iconColumnWidth = 154, readingGap = 4, temperatureHeight = 58, feelsLikeHeight = 42;
  static const int32_t columns[] = {iconColumnWidth, LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST}, rows[] = {LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  auto *conditions = createPanel(lv_screen_active()); placeInGrid(conditions, 0, 0, 2); lv_obj_set_grid_dsc_array(conditions, columns, rows);
  currentConditions.icon = createLabel(conditions, currentFont ? currentFont : &lv_font_montserrat_48);
  lv_obj_set_grid_cell(currentConditions.icon, LV_GRID_ALIGN_CENTER, 0, 1, LV_GRID_ALIGN_CENTER, 0, 1);
  auto *readings = createPanel(conditions); placeInGrid(readings, 1, 0); configureColumn(readings, readingGap);
  lv_obj_set_flex_align(readings, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  currentConditions.temperature = createTextLine(readings, &lv_font_montserrat_48, temperatureHeight);
  currentConditions.feelsLike = createTextLine(readings, &lv_font_montserrat_14, feelsLikeHeight);
}
void createHeader() {
  auto *panel = createPanel(lv_screen_active()); placeInGrid(panel, 1, 0); configureColumn(panel);
  header.location = createTextLine(panel, &lv_font_montserrat_28, 32); header.date = createTextLine(panel, &lv_font_montserrat_14, 18);
  lv_obj_set_style_text_align(header.location, LV_TEXT_ALIGN_RIGHT, 0); lv_obj_set_style_text_align(header.date, LV_TEXT_ALIGN_RIGHT, 0);
}
void createForecast() {
  auto *panel = createPanel(lv_screen_active()); placeInGrid(panel, 1, 1); lv_obj_set_flex_flow(panel, LV_FLEX_FLOW_ROW); lv_obj_set_style_pad_column(panel, 4, 0);
  for (auto &item : forecast) { auto *day = createPanel(panel); lv_obj_set_size(day, 0, LV_PCT(100)); lv_obj_set_flex_grow(day, 1); configureColumn(day, 6);
    item.day = createTextLine(day, &lv_font_montserrat_20, 24); item.icon = createTextLine(day, forecastFont ? forecastFont : &lv_font_montserrat_48, 76);
    lv_obj_set_style_pad_top(item.icon, 4, 0); item.temperature = createTextLine(day, &lv_font_montserrat_12, 18);
    for (auto *object : {item.day, item.icon, item.temperature}) lv_obj_set_style_text_align(object, LV_TEXT_ALIGN_CENTER, 0); }
}
lv_obj_t *createMetric(lv_obj_t *parent, int column, int row, const char *name, const char *glyph) {
  auto *item = createPanel(parent); placeInGrid(item, column, row); lv_obj_set_flex_flow(item, LV_FLEX_FLOW_ROW); lv_obj_set_style_pad_column(item, 4, 0);
  lv_obj_set_flex_align(item, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  auto *icon = createLabel(item, metricFont ? metricFont : &lv_font_montserrat_28, metricFont ? glyph : "?"); lv_obj_set_width(icon, 44);
  auto *value = createPanel(item); lv_obj_set_size(value, 0, LV_PCT(100)); lv_obj_set_flex_grow(value, 1); configureColumn(value, 1);
  createTextLine(value, &lv_font_montserrat_12, 15, name); return createTextLine(value, &lv_font_montserrat_20, 25);
}
void createMetrics() {
  static const int32_t columns[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static const int32_t rows[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  auto *panel = createPanel(lv_screen_active()); placeInGrid(panel, 0, 2, 2); lv_obj_set_grid_dsc_array(panel, columns, rows); lv_obj_set_style_pad_column(panel, 8, 0); lv_obj_set_style_pad_row(panel, 4, 0);
  metrics.sunrise=createMetric(panel,0,0,"Sunrise",sunriseGlyph); metrics.sunset=createMetric(panel,1,0,"Sunset",sunsetGlyph);
  metrics.wind=createMetric(panel,0,1,"Wind",windGlyph); metrics.outdoorHumidity=createMetric(panel,1,1,"Humidity",humidityGlyph);
  metrics.officeOne=createMetric(panel,0,2,"Office #1",officeGlyph); metrics.officeTwo=createMetric(panel,1,2,"Office #2",officeGlyph);
  metrics.airQuality=createMetric(panel,0,3,"Air quality",airQualityGlyph); metrics.voc=createMetric(panel,1,3,"VOC",vocGlyph);
  metrics.indoorTemperature=createMetric(panel,0,4,"Indoor temp",indoorTemperatureGlyph); metrics.indoorHumidity=createMetric(panel,1,4,"Indoor humidity",humidityGlyph);
}
void createQuoteAndCalendar() {
  auto *screen=lv_screen_active();
  // The metrics span the footer row, so carry the column divider through it too.
  auto *divider=createPanel(screen); placeInGrid(divider,1,2,2); lv_obj_set_style_border_side(divider,LV_BORDER_SIDE_LEFT,0); lv_obj_set_style_border_width(divider,1,0); lv_obj_set_style_border_color(divider,lv_color_black(),0); lv_obj_set_style_border_opa(divider,LV_OPA_COVER,0);
  auto *content=createPanel(screen); placeInGrid(content,1,2); lv_obj_set_style_pad_left(content,12,0); configureColumn(content,6);
  quoteCalendar.quote=createTextLine(content,&lv_font_montserrat_20,0); lv_obj_set_flex_grow(quoteCalendar.quote,1); quoteCalendar.author=createTextLine(content,&lv_font_montserrat_12,15); lv_obj_set_style_text_align(quoteCalendar.author,LV_TEXT_ALIGN_RIGHT,0);
  for(auto &event:events) { auto *row=createPanel(content); lv_obj_set_size(row,LV_PCT(100),44); lv_obj_set_flex_flow(row,LV_FLEX_FLOW_ROW); lv_obj_set_style_pad_column(row,8,0); event.icon=createPanel(row); lv_obj_set_size(event.icon,24,24); lv_obj_set_style_border_width(event.icon,2,0); lv_obj_set_style_border_color(event.icon,lv_color_black(),0); auto *calendarHeader=createPanel(event.icon); lv_obj_set_size(calendarHeader,LV_PCT(100),5); lv_obj_set_style_bg_color(calendarHeader,lv_color_black(),0); lv_obj_set_style_bg_opa(calendarHeader,LV_OPA_COVER,0); auto *text=createPanel(row); lv_obj_set_size(text,0,LV_PCT(100)); lv_obj_set_flex_grow(text,1); configureColumn(text); event.when=createTextLine(text,&lv_font_montserrat_12,16); event.summary=createTextLine(text,&lv_font_montserrat_20,25); }
}
void createFooter() { footer=createLabel(lv_screen_active(),&lv_font_montserrat_12); placeInGrid(footer,1,3); lv_obj_set_style_text_align(footer,LV_TEXT_ALIGN_RIGHT,0); }
void setCurrentWeatherGlyph(WeatherIconId icon) {
  const char *glyph=weatherGlyph(icon); lv_label_set_text(currentConditions.icon,currentFont?glyph:"?"); if(!currentFont) return;
  // Weather Icons uses three-byte UTF-8 private-use glyphs. Center their ink, since the font's advance and tall line box include asymmetric whitespace.
  const auto *bytes=reinterpret_cast<const unsigned char *>(glyph); uint32_t codepoint=((bytes[0]&0x0f)<<12)|((bytes[1]&0x3f)<<6)|(bytes[2]&0x3f); lv_font_glyph_dsc_t bounds{};
  if(lv_font_get_glyph_dsc(currentFont,&bounds,codepoint,0)) { lv_obj_set_style_translate_x(currentConditions.icon,(bounds.adv_w-bounds.box_w)/2-bounds.ofs_x,0); lv_obj_set_style_translate_y(currentConditions.icon,currentFont->base_line+bounds.ofs_y+bounds.box_h/2-currentFont->line_height/2,0); }
}
void updateHeader(const DashboardViewData &data) { lv_label_set_text(header.location,textOr(data.location,"Location")); lv_label_set_text(header.date,textOr(data.date,"Waiting for time")); }
void updateCurrentConditions(const DashboardViewData &data) { setCurrentWeatherGlyph(data.weatherAvailable?data.currentIcon:WeatherIconId::Unknown); setMeasurement(currentConditions.temperature,data.weatherAvailable?data.currentTemperatureF:unavailableMeasurement,"\xC2\xB0""F"); char value[24]; formatNumber(value,sizeof(value),data.weatherAvailable?data.feelsLikeF:unavailableMeasurement); lv_label_set_text_fmt(currentConditions.feelsLike,"Feels like %s%s",value,data.weatherAvailable&&std::isfinite(data.feelsLikeF)?"\xC2\xB0""F":""); }
void updateForecast(const DashboardViewData &data) { for(int i=0;i<5;++i) { lv_label_set_text(forecast[i].day,textOr(data.forecast[i].day)); lv_label_set_text(forecast[i].icon,forecastFont?weatherGlyph(data.forecast[i].icon):"?"); char high[24],low[24]; formatNumber(high,sizeof(high),data.forecast[i].highF); formatNumber(low,sizeof(low),data.forecast[i].lowF); lv_label_set_text_fmt(forecast[i].temperature,"%s%s / %s%s",high,std::isfinite(data.forecast[i].highF)?"\xC2\xB0":"",low,std::isfinite(data.forecast[i].lowF)?"\xC2\xB0":""); } }
void updateMetrics(const DashboardViewData &data) { lv_label_set_text(metrics.sunrise,textOr(data.sunrise)); lv_label_set_text(metrics.sunset,textOr(data.sunset)); setMeasurement(metrics.wind,data.windMph," mph"); setMeasurement(metrics.outdoorHumidity,data.outdoorHumidity,"%"); lv_label_set_text(metrics.officeOne,textOr(data.commute[0])); lv_label_set_text(metrics.officeTwo,textOr(data.commute[1])); char value[24],pm[24]; formatNumber(value,sizeof(value),data.pm2p5); formatNumber(pm,sizeof(pm),data.pm10); if(std::isfinite(data.pm2p5)&&std::isfinite(data.pm10)) lv_label_set_text_fmt(metrics.airQuality,"%s-%s %s",value,pm,textOr(data.pmDescription,"")); else lv_label_set_text(metrics.airQuality,"--"); formatNumber(value,sizeof(value),data.vocIndex); lv_label_set_text_fmt(metrics.voc,"%s %s",value,std::isfinite(data.vocIndex)?textOr(data.vocDescription,""):""); setMeasurement(metrics.indoorTemperature,data.indoorTemperatureF,"\xC2\xB0""F"); setMeasurement(metrics.indoorHumidity,data.indoorHumidity,"%",1); }
void updateQuoteAndCalendar(const DashboardViewData &data) { lv_label_set_text(quoteCalendar.quote,textOr(data.quote,"Quote unavailable")); lv_label_set_text(quoteCalendar.author,textOr(data.quote,"")[0]?textOr(data.quoteAuthor,""):""); for(int i=0;i<2;++i) { bool present=data.calendarAvailable&&(textOr(data.events[i].summary,"")[0]||textOr(data.events[i].when,"")[0]); lv_obj_set_style_opa(events[i].icon,static_cast<lv_opa_t>(present?LV_OPA_COVER:LV_OPA_TRANSP),0); lv_label_set_text(events[i].when,present?textOr(data.events[i].when,""):""); const char *empty=data.calendarAvailable?"No upcoming events":"Calendar unavailable"; lv_label_set_text(events[i].summary,present?textOr(data.events[i].summary,"Untitled event"):(i==0?empty:"")); } }
void updateFooter(const DashboardViewData &data) { const char *status=data.connected?(data.weatherStale?"Weather cached":LV_SYMBOL_WIFI):(data.hasCachedContent?"Offline - cached":"Offline - no data"); if(textOr(data.updatedAt,"")[0]) lv_label_set_text_fmt(footer,"Updated %s  %s",data.updatedAt,status); else lv_label_set_text_fmt(footer,"Not updated  %s",status); }
} // namespace

void initDashboardView()
{
  initializeFonts();
  configureScreen();
  createCurrentConditions();
  createHeader();
  createForecast();
  createMetrics();
  createQuoteAndCalendar();
  createFooter();
  updateDashboardView(DashboardViewData{});
}
void updateDashboardView(const DashboardViewData &data) {
  updateHeader(data); updateCurrentConditions(data); updateForecast(data); updateMetrics(data); updateQuoteAndCalendar(data); updateFooter(data);
}
