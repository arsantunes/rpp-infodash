/*
 * Copyright (C) 2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "services/dashboard_data_service.h"

#include <Arduino.h>

#include "api/dashboard_api_client.h"
#include "api/api_status.h"
#include "config.h"
#include "models/clock_time.h"

namespace
{
// Remember any observed Wi-Fi loss, even if it reconnects before the end.
void recordConnectivity(DashboardRefreshResult &result, int status = 0)
{
  if (ApiStatus::isWifiError(status) || WiFi.status() != WL_CONNECTED)
    result.wifiConnected = false;
}
}

DashboardDataService::DashboardDataService(WiFiClientSecure &client,
                                           ClockService &clock,
                                           SensorManager &sensor)
    : client_(client), clock_(clock), sensor_(sensor)
{
}

DashboardRefreshResult DashboardDataService::refresh(DashboardState &state,
                                                      uint32_t attemptedAtMs,
                                                      bool wifiConnected)
{
  DashboardRefreshResult result;
  result.attempted = true;
  result.attemptedAtMs = attemptedAtMs;
  result.wifiConnected = wifiConnected;
  result.timeUpdated = clock_.update(state.currentTime, wifiConnected) && isClockValid(state.currentTime);
  result.networkDataRequested = wifiConnected;
  // If the first quote arrived before clock sync, keep it for the first known day.
  if (result.timeUpdated && state.quote.text.length() != 0 && !isClockValid(state.lastSuccessfulQuoteTime))
    state.lastSuccessfulQuoteTime = state.currentTime;
  const bool needsQuote = state.quote.text.length() == 0 || (result.timeUpdated &&
      !isSameDate(state.lastSuccessfulQuoteTime, state.currentTime));
  recordConnectivity(result);
  if (wifiConnected)
  {
    result.weatherStatus = getOWMonecall(client_, state.weather);
    recordConnectivity(result, result.weatherStatus);
    if (needsQuote) refreshQuote(state, result);
    if (result.timeUpdated)
    {
      result.calendarRequested = true;
      result.calendarStatus = getNextEvents(client_, state.calendar, clock_.utcEpochTime());
      recordConnectivity(result, result.calendarStatus);
      if (result.calendarStatus == 200) state.hasCalendarResponse = true;
    }
    else
    {
      Serial.println("[calendar] skipped: clock is not synchronized");
    }
    result.commuteToDestination1Status =
        getGoogleMapsDistance(client_, GM_HOME, GM_DEST_1, state.commuteToDestination1);
    recordConnectivity(result, result.commuteToDestination1Status);
    result.commuteToDestination2Status =
        getGoogleMapsDistance(client_, GM_HOME, GM_DEST_2, state.commuteToDestination2);
    recordConnectivity(result, result.commuteToDestination2Status);
  }

  refreshIndoor(state, result);
  recordConnectivity(result);
  if (result.essentialDataSucceeded())
    state.lastSuccessfulUpdateTime = state.currentTime;
  return result;
}

bool DashboardDataService::refreshQuote(DashboardState &state, DashboardRefreshResult &result)
{
  result.quoteRequested = true;
  result.quoteStatus = getStoicQuote(client_, state.quote);
  recordConnectivity(result, result.quoteStatus);
  if (result.quoteStatus != 200) return false;
  if (result.timeUpdated) state.lastSuccessfulQuoteTime = state.currentTime;
  return true;
}

bool DashboardDataService::refreshIndoor(DashboardState &state, DashboardRefreshResult &result)
{
  SensorData readings{};
  result.sensorStatus = sensor_.readMeasuredValues(readings);
  Serial.printf("[sensor] result: %u; free heap: %d bytes\n",
                result.sensorStatus, rp2040.getFreeHeap());
  if (result.sensorStatus != 0) return false;

  // SEN5x can return a valid air-quality sample with no temperature yet.
  if (!std::isfinite(readings.ambientTemperature) && state.hasIndoorTemperature())
    readings.ambientTemperature = state.indoor.ambientTemperature;
  state.indoor = readings;
  state.hasIndoorReadings = true;
  return state.hasIndoorTemperature();
}
