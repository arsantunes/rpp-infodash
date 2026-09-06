/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "dashboard_app.h"

#include <Arduino.h>
#include <Units.h>
#include <cmath>

#include "client_utils.h"
#include "config.h"
#include "display_helper.h"
#include "display_utils.h"
#include "renderer.h"

void DashboardApp::init()
{
  serialConsole_.begin();
  serialConsole_.info("app", "starting dashboard");
  initLed();
  clockService_.begin();
  sensorManager_.initSensor();
  wl_status_t wifiStatus = networkManager_.connect();
  state_.wifiRssi = networkManager_.rssi();
  initDisplay();
  initDashboardView();
  client_.setInsecure();

  recordRefreshAttempt();
  lastRefreshResult_.wifiConnected = wifiStatus == WL_CONNECTED;
  if (wifiStatus == WL_CONNECTED)
  {
    lastRefreshResult_ = fetchInfo(true);
    if (lastRefreshResult_.essentialDataSucceeded())
    {
      state_.lastSuccessfulUpdateTime = state_.currentTime;
    }
  }
  updateDisplay();
  serialConsole_.tick(state_, lastRefreshResult_, networkManager_);
}

void DashboardApp::tick()
{
  digitalWrite(PIN_LED, HIGH);
  delay(500);
  digitalWrite(PIN_LED, LOW);
  delay(500);

  clockService_.update(state_.currentTime);
  bool isNewDay = state_.lastSuccessfulUpdateTime.tm_mday != state_.currentTime.tm_mday;
  bool isUpdateHourWindow = state_.currentTime.tm_hour >= 6 && state_.currentTime.tm_hour <= 22;
  bool needsHourlyUpdate = state_.lastSuccessfulUpdateTime.tm_hour < state_.currentTime.tm_hour || isNewDay;

  if ((state_.weather.current.dt <= 0 || (isUpdateHourWindow && needsHourlyUpdate)) && refreshRetryDue())
  {
    recordRefreshAttempt();

    if (!networkManager_.isConnected())
    {
      networkManager_.connect();
      state_.wifiRssi = networkManager_.rssi();
    }

    if (networkManager_.isConnected())
    {
      digitalWrite(PIN_UPDATE_STATUS, HIGH);
      lastRefreshResult_ = fetchInfo(isNewDay || !state_.hasCalendarResponse || state_.quote.text.length() == 0);
      if (lastRefreshResult_.essentialDataSucceeded())
      {
        state_.lastSuccessfulUpdateTime = state_.currentTime;
      }
    }

    updateDisplay();
  }

  // Refresh once when connectivity changes, retaining the existing content.
  if (networkManager_.isConnected() != displayedConnected_) updateDisplay();

  serialConsole_.tick(state_, lastRefreshResult_, networkManager_);
}

void DashboardApp::initLed()
{
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_UPDATE_STATUS, OUTPUT);
}

namespace
{
void weatherTime(char *buffer, size_t size, const char *format, int64_t timestamp, int offset)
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

void DashboardApp::updateDisplay()
{
  state_.wifiRssi = networkManager_.rssi();
  DashboardViewData view;
  char date[48] = {}, sunrise[8], sunset[8], days[5][8] = {}, updated[16] = {};
  if (state_.currentTime.tm_year > 70)
    strftime(date, sizeof(date), "%A, %B %d", &state_.currentTime);
  if (state_.lastSuccessfulUpdateTime.tm_year > 70)
    strftime(updated, sizeof(updated), "%H:%M:%S", &state_.lastSuccessfulUpdateTime);
  view.location = CITY_STRING.c_str();
  view.date = date;
  view.updatedAt = updated;
  view.connected = networkManager_.isConnected();
  displayedConnected_ = view.connected;
  view.weatherAvailable = state_.weather.current.dt > 0;
  view.calendarAvailable = state_.hasCalendarResponse;
  view.weatherStale = view.weatherAvailable && lastRefreshResult_.weatherStatus != 200;
  view.hasCachedContent = state_.weather.current.dt > 0 || state_.hasCachedDailyContent;

  const auto &current = state_.weather.current;
  if (current.dt > 0)
  {
    view.description = current.weather.description.c_str();
    view.currentTemperatureF = fahrenheit(current.temp);
    view.feelsLikeF = fahrenheit(current.feels_like);
    view.currentIcon = getCurrentConditionsIcon(current, state_.weather.daily[0]);
    view.windMph = current.wind_speed >= 0 ? current.wind_speed * 2.2369363f : unavailableMeasurement;
    view.outdoorHumidity = current.humidity >= 0 && current.humidity <= 100
        ? current.humidity : unavailableMeasurement;
    weatherTime(sunrise, sizeof(sunrise), "%H:%M", current.sunrise, state_.weather.timezone_offset);
    weatherTime(sunset, sizeof(sunset), "%H:%M", current.sunset, state_.weather.timezone_offset);
    view.sunrise = sunrise;
    view.sunset = sunset;
  }
  for (int i = 0; i < 5; ++i)
  {
    const auto &day = state_.weather.daily[i + 1];
    if (day.dt <= 0) continue;
    weatherTime(days[i], sizeof(days[i]), "%a", day.dt, state_.weather.timezone_offset);
    view.forecast[i] = {days[i], fahrenheit(day.temp.max), fahrenheit(day.temp.min), getForecastIcon(day)};
  }
  view.commute[0] = commuteText(state_.commuteToDestination1);
  view.commute[1] = commuteText(state_.commuteToDestination2);
  if (state_.hasIndoorReadings)
  {
    view.pm2p5 = state_.indoor.massConcentrationPm2p5;
    view.pm10 = state_.indoor.massConcentrationPm10p0;
    view.pmDescription = state_.indoor.pmDescription.c_str();
    view.vocIndex = state_.indoor.vocIndex;
    view.vocDescription = state_.indoor.vocIndexDescription.c_str();
    view.indoorTemperatureF = C_TO_F(state_.indoor.ambientTemperature);
    view.indoorHumidity = state_.indoor.ambientHumidity;
  }
  view.quote = state_.quote.text.c_str();
  view.quoteAuthor = state_.quote.author.c_str();
  for (size_t i = 0; i < 2 && i < state_.calendar.events.size(); ++i)
    view.events[i] = {state_.calendar.events[i].startDateTime.c_str(), state_.calendar.events[i].summary.c_str()};

  Serial.printf("[display] updating widgets; free heap: %d bytes\n", rp2040.getFreeHeap());
  updateDashboardView(view);
  refreshDisplay();
}

DashboardRefreshResult DashboardApp::fetchInfo(bool complete)
{
  DashboardRefreshResult result;
  result.attempted = true;
  result.attemptedAtMs = lastRefreshAttemptMs_;
  result.wifiConnected = networkManager_.isConnected();
  result.timeUpdated = clockService_.update(state_.currentTime);
  result.weatherStatus = getOWMonecall(client_, state_.weather);
  result.optionalContentRequested = complete;
  if (complete)
  {
    result.quoteStatus = getStoicQuote(client_, state_.quote);
    result.calendarStatus = getNextEvents(client_, state_.calendar,
                                          clockService_.epochTime());
    if (result.calendarStatus == 200) state_.hasCalendarResponse = true;
    if (result.dailyContentSucceeded())
    {
      state_.hasCachedDailyContent = true;
    }
  }
  result.commuteToDestination1Status =
      getGoogleMapsDistance(client_, GM_HOME, GM_DEST_1, state_.commuteToDestination1);
  result.commuteToDestination2Status =
      getGoogleMapsDistance(client_, GM_HOME, GM_DEST_2, state_.commuteToDestination2);
  Serial.printf("[sensor] reading; free heap: %d bytes\n", rp2040.getFreeHeap());
  SensorData readings{};
  result.sensorStatus = sensorManager_.readMeasuredValues(readings);
  Serial.printf("[sensor] result: %u; free heap: %d bytes\n", result.sensorStatus, rp2040.getFreeHeap());
  if (result.sensorStatus == 0)
  {
    state_.indoor = readings;
    state_.hasIndoorReadings = true;
  }
  return result;
}

bool DashboardApp::refreshRetryDue() const
{
  return !hasAttemptedRefresh_ ||
         millis() - lastRefreshAttemptMs_ >= REFRESH_RETRY_INTERVAL_MS;
}

void DashboardApp::recordRefreshAttempt()
{
  lastRefreshResult_ = DashboardRefreshResult{};
  lastRefreshAttemptMs_ = millis();
  lastRefreshResult_.attempted = true;
  lastRefreshResult_.attemptedAtMs = lastRefreshAttemptMs_;
  hasAttemptedRefresh_ = true;
}
