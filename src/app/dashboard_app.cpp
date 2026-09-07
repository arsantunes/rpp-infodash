/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "app/dashboard_app.h"

#include <Arduino.h>
#include "config.h"
#include "hardware/epaper_display.h"
#include "views/dashboard_view.h"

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

  refreshPolicy_.recordAttempt(millis());
  lastRefreshResult_.wifiConnected = wifiStatus == WL_CONNECTED;
  if (wifiStatus == WL_CONNECTED)
  {
    lastRefreshResult_ = dataService_.refresh(state_, RefreshScope::IncludeDailyContent,
                                              millis(), true);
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
  const uint32_t nowMs = millis();
  if (refreshPolicy_.shouldRefresh(state_.lastSuccessfulUpdateTime, state_.currentTime,
                                   state_.weather.current.dt > 0, nowMs))
  {
    refreshPolicy_.recordAttempt(nowMs);

    if (!networkManager_.isConnected())
    {
      networkManager_.connect();
      state_.wifiRssi = networkManager_.rssi();
    }

    if (networkManager_.isConnected())
    {
      digitalWrite(PIN_UPDATE_STATUS, HIGH);
      const RefreshScope scope = refreshPolicy_.needsDailyContent(
          state_.lastSuccessfulUpdateTime, state_.currentTime,
          state_.hasCalendarResponse, state_.quote.text.length() != 0)
          ? RefreshScope::IncludeDailyContent : RefreshScope::Regular;
      refresh(scope);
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

void DashboardApp::updateDisplay()
{
  state_.wifiRssi = networkManager_.rssi();
  DashboardViewData view = presenter_.present(state_, lastRefreshResult_,
                                               networkManager_.isConnected());
  displayedConnected_ = view.connected;
  Serial.printf("[display] updating widgets; free heap: %d bytes\n", rp2040.getFreeHeap());
  updateDashboardView(view);
  refreshDisplay();
}

void DashboardApp::refresh(RefreshScope scope)
{
  lastRefreshResult_ = dataService_.refresh(state_, scope, millis(),
                                            networkManager_.isConnected());
}
