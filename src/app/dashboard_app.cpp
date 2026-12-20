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

  clockService_.readLocalTime(state_.currentTime);
  const uint32_t nowMs = millis();
  if (refreshPolicy_.shouldRefresh(state_.lastSuccessfulUpdateTime, state_.currentTime,
                                   state_.weather.current.dt > 0,
                                   lastRefreshResult_.essentialDataSucceeded(), nowMs))
  {
    refresh();
  }
  else if (refreshPolicy_.isRetryDue(nowMs))
  {
    retryMissing(nowMs);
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
  const bool connected = networkManager_.ensureConnected(lastRefreshResult_.needsReconnect());
  lastRefreshResult_ = dataService_.refresh(state_, attemptedAtMs, connected);
  updateDisplay();
  digitalWrite(PIN_UPDATE_STATUS, LOW);
}

void DashboardApp::retryMissing(uint32_t nowMs)
{
  const bool needQuote = state_.quote.text.length() == 0;
  const bool needTemperature = !state_.hasIndoorTemperature();
  if (!needQuote && !needTemperature) return;

  // Retry only empty fields. Keep the last full weather update time.
  refreshPolicy_.recordAttempt(nowMs);
  bool changed = needTemperature && dataService_.refreshIndoor(state_, lastRefreshResult_);
  if (needQuote)
  {
    auto &result = lastRefreshResult_;
    const bool wasConnected = result.wifiConnected;
    result.wifiConnected = networkManager_.ensureConnected(result.needsReconnect());
    if (result.wifiConnected && dataService_.refreshQuote(state_, result)) changed = true;
    if (wasConnected != result.wifiConnected) changed = true;
  }
  if (changed) updateDisplay();
}
