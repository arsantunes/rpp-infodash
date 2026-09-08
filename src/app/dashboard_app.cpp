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
  initDisplay();
  initDashboardView();
  client_.setInsecure();

  refresh();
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
                                   state_.weather.current.dt > 0,
                                   lastRefreshResult_.essentialDataSucceeded(), nowMs))
  {
    refresh();
  }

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
  DashboardViewData view = presenter_.present(state_, lastRefreshResult_);
  Serial.printf("[display] updating widgets; free heap: %d bytes\n", rp2040.getFreeHeap());
  updateDashboardView(view);
  refreshDisplay();
}

void DashboardApp::refresh()
{
  const uint32_t attemptedAtMs = millis();
  refreshPolicy_.recordAttempt(attemptedAtMs);
  digitalWrite(PIN_UPDATE_STATUS, HIGH);
  if (!networkManager_.isConnected()) networkManager_.connect();
  lastRefreshResult_ = dataService_.refresh(state_, attemptedAtMs,
                                            networkManager_.isConnected());
  updateDisplay();
  digitalWrite(PIN_UPDATE_STATUS, LOW);
}
