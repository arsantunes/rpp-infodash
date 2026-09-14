/*
 * Copyright (C) 2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "services/dashboard_data_service.h"

#include <Arduino.h>

#include "api/dashboard_api_client.h"
#include "api/api_status.h"
#include "config.h"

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
  result.timeUpdated = clock_.update(state.currentTime);
  result.networkDataRequested = wifiConnected;
  const bool hasClock = result.timeUpdated && state.currentTime.tm_year > 70;
  // If the first quote arrived before clock sync, keep it for the first known day.
  if (hasClock && state.quote.text.length() != 0 && state.lastSuccessfulQuoteTime.tm_year <= 70)
    state.lastSuccessfulQuoteTime = state.currentTime;
  const bool needsQuote = state.quote.text.length() == 0 || (hasClock &&
      (state.lastSuccessfulQuoteTime.tm_year != state.currentTime.tm_year ||
       state.lastSuccessfulQuoteTime.tm_mon != state.currentTime.tm_mon ||
       state.lastSuccessfulQuoteTime.tm_mday != state.currentTime.tm_mday));
  // Remember any observed Wi-Fi loss, even if it reconnects before the end.
  auto recordConnectivity = [&](int status) {
    if (ApiStatus::isWifiError(status) || WiFi.status() != WL_CONNECTED)
      result.wifiConnected = false;
  };
  recordConnectivity(0);
  if (wifiConnected)
  {
    result.weatherStatus = getOWMonecall(client_, state.weather);
    recordConnectivity(result.weatherStatus);
    if (needsQuote)
    {
      result.quoteRequested = true;
      result.quoteStatus = getStoicQuote(client_, state.quote);
      recordConnectivity(result.quoteStatus);
      if (result.quoteStatus == 200 && hasClock)
        state.lastSuccessfulQuoteTime = state.currentTime;
    }
    if (hasClock)
    {
      result.calendarRequested = true;
      result.calendarStatus = getNextEvents(client_, state.calendar, clock_.utcEpochTime());
      recordConnectivity(result.calendarStatus);
      if (result.calendarStatus == 200) state.hasCalendarResponse = true;
    }
    else
    {
      Serial.println("[calendar] skipped: clock is not synchronized");
    }
    result.commuteToDestination1Status =
        getGoogleMapsDistance(client_, GM_HOME, GM_DEST_1, state.commuteToDestination1);
    recordConnectivity(result.commuteToDestination1Status);
    result.commuteToDestination2Status =
        getGoogleMapsDistance(client_, GM_HOME, GM_DEST_2, state.commuteToDestination2);
    recordConnectivity(result.commuteToDestination2Status);
  }

  Serial.printf("[sensor] reading; free heap: %d bytes\n", rp2040.getFreeHeap());
  SensorData readings{};
  result.sensorStatus = sensor_.readMeasuredValues(readings);
  Serial.printf("[sensor] result: %u; free heap: %d bytes\n",
                result.sensorStatus, rp2040.getFreeHeap());
  if (result.sensorStatus == 0)
  {
    state.indoor = readings;
    state.hasIndoorReadings = true;
  }
  recordConnectivity(0);
  if (result.essentialDataSucceeded())
    state.lastSuccessfulUpdateTime = state.currentTime;
  return result;
}
