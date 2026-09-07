/*
 * Copyright (C) 2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "services/dashboard_data_service.h"

#include <Arduino.h>

#include "api/dashboard_api_client.h"
#include "config.h"

DashboardDataService::DashboardDataService(WiFiClientSecure &client,
                                           ClockService &clock,
                                           SensorManager &sensor)
    : client_(client), clock_(clock), sensor_(sensor)
{
}

DashboardRefreshResult DashboardDataService::refresh(DashboardState &state,
                                                      RefreshScope scope,
                                                      uint32_t attemptedAtMs,
                                                      bool wifiConnected)
{
  DashboardRefreshResult result;
  result.attempted = true;
  result.attemptedAtMs = attemptedAtMs;
  result.wifiConnected = wifiConnected;
  result.timeUpdated = clock_.update(state.currentTime);
  result.weatherStatus = getOWMonecall(client_, state.weather);
  result.optionalContentRequested = scope == RefreshScope::IncludeDailyContent;

  if (result.optionalContentRequested)
  {
    result.quoteStatus = getStoicQuote(client_, state.quote);
    result.calendarStatus = getNextEvents(client_, state.calendar, clock_.epochTime());
    if (result.calendarStatus == 200) state.hasCalendarResponse = true;
    if (result.dailyContentSucceeded()) state.hasCachedDailyContent = true;
  }

  result.commuteToDestination1Status =
      getGoogleMapsDistance(client_, GM_HOME, GM_DEST_1, state.commuteToDestination1);
  result.commuteToDestination2Status =
      getGoogleMapsDistance(client_, GM_HOME, GM_DEST_2, state.commuteToDestination2);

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
  return result;
}
