/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <cstdint>
#include <WiFi.h>

#include "clock_service.h"
#include "dashboard_refresh_result.h"
#include "dashboard_state.h"
#include "network_manager.h"
#include "sensor_manager.h"
#include "serial_console.h"

class DashboardApp
{
public:
  void init();
  void tick();

private:
  static constexpr uint32_t REFRESH_RETRY_INTERVAL_MS = 5UL * 60UL * 1000UL; // 5 minutes

  void initLed();
  void updateDisplay();
  DashboardRefreshResult fetchInfo(bool complete);
  bool refreshRetryDue() const;
  void recordRefreshAttempt();

  WiFiClientSecure client_;
  NetworkManager networkManager_;
  ClockService clockService_;
  SensorManager sensorManager_;
  SerialConsole serialConsole_;
  DashboardState state_;
  DashboardRefreshResult lastRefreshResult_;
  uint32_t lastRefreshAttemptMs_ = 0;
  bool hasAttemptedRefresh_ = false;
  bool displayedConnected_ = false;
};
