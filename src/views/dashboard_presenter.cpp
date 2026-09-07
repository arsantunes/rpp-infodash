/*
 * Copyright (C) 2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "views/dashboard_presenter.h"

#include <Units.h>
#include <cmath>

#include "config.h"
#include "views/weather_icon_mapper.h"

namespace
{
void formatWeatherTime(char *buffer, size_t size, const char *format,
                       int64_t timestamp, int offset)
{
  buffer[0] = '\0';
  if (timestamp <= 0) return;
  time_t local = static_cast<time_t>(timestamp + offset);
  tm value{};
  if (gmtime_r(&local, &value)) strftime(buffer, size, format, &value);
}

float fahrenheit(float kelvin)
{
  return std::isfinite(kelvin) && kelvin > 0 ? K_TO_F(kelvin) : unavailableMeasurement;
}

const char *commuteText(const gmaps_resp_t &response)
{
  if (response.rows.empty() || response.rows[0].elements.empty()) return "";
  const auto &element = response.rows[0].elements[0];
  if (element.status != "OK") return "";
  return element.duration_in_traffic.text.length() != 0
      ? element.duration_in_traffic.text.c_str() : element.duration.text.c_str();
}
} // namespace

DashboardViewData DashboardPresenter::present(const DashboardState &state,
                                              const DashboardRefreshResult &refresh,
                                              bool connected)
{
  DashboardViewData view;
  if (state.currentTime.tm_year > 70)
    strftime(date_, sizeof(date_), "%A, %B %d", &state.currentTime);
  if (state.lastSuccessfulUpdateTime.tm_year > 70)
    strftime(updatedAt_, sizeof(updatedAt_), "%H:%M:%S", &state.lastSuccessfulUpdateTime);
  view.location = CITY_STRING.c_str();
  view.date = date_;
  view.updatedAt = updatedAt_;
  view.connected = connected;
  view.weatherAvailable = state.weather.current.dt > 0;
  view.calendarAvailable = state.hasCalendarResponse;
  view.weatherStale = view.weatherAvailable && refresh.weatherStatus != 200;
  view.hasCachedContent = view.weatherAvailable || state.hasCachedDailyContent;

  const auto &current = state.weather.current;
  if (view.weatherAvailable)
  {
    view.description = current.weather.description.c_str();
    view.currentTemperatureF = fahrenheit(current.temp);
    view.feelsLikeF = fahrenheit(current.feels_like);
    view.currentIcon = getCurrentConditionsIcon(current, state.weather.daily[0]);
    view.windMph = current.wind_speed >= 0 ? current.wind_speed * 2.2369363f : unavailableMeasurement;
    view.outdoorHumidity = current.humidity >= 0 && current.humidity <= 100
        ? current.humidity : unavailableMeasurement;
    formatWeatherTime(sunrise_, sizeof(sunrise_), "%H:%M", current.sunrise, state.weather.timezone_offset);
    formatWeatherTime(sunset_, sizeof(sunset_), "%H:%M", current.sunset, state.weather.timezone_offset);
    view.sunrise = sunrise_;
    view.sunset = sunset_;
  }
  for (int i = 0; i < 5; ++i)
  {
    const auto &day = state.weather.daily[i + 1];
    if (day.dt <= 0) continue;
    formatWeatherTime(forecastDays_[i], sizeof(forecastDays_[i]), "%a", day.dt,
                      state.weather.timezone_offset);
    view.forecast[i] = {forecastDays_[i], fahrenheit(day.temp.max), fahrenheit(day.temp.min),
                        getForecastIcon(day)};
  }
  view.commute[0] = commuteText(state.commuteToDestination1);
  view.commute[1] = commuteText(state.commuteToDestination2);
  if (state.hasIndoorReadings)
  {
    view.pm2p5 = state.indoor.massConcentrationPm2p5;
    view.pm10 = state.indoor.massConcentrationPm10p0;
    view.pmDescription = state.indoor.pmDescription.c_str();
    view.vocIndex = state.indoor.vocIndex;
    view.vocDescription = state.indoor.vocIndexDescription.c_str();
    view.indoorTemperatureF = C_TO_F(state.indoor.ambientTemperature);
    view.indoorHumidity = state.indoor.ambientHumidity;
  }
  view.quote = state.quote.text.c_str();
  view.quoteAuthor = state.quote.author.c_str();
  for (size_t i = 0; i < 2 && i < state.calendar.events.size(); ++i)
    view.events[i] = {state.calendar.events[i].startDateTime.c_str(),
                      state.calendar.events[i].summary.c_str()};
  return view;
}
