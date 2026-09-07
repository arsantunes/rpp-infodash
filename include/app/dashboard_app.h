/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <cstdint>
#include <WiFi.h>

#include "services/clock_service.h"
#include "models/dashboard_refresh_result.h"
#include "models/dashboard_state.h"
#include "hardware/network_manager.h"
#include "hardware/sensor_manager.h"
#include "diagnostics/serial_console.h"
#include "app/refresh_policy.h"
#include "views/dashboard_presenter.h"
#include "services/dashboard_data_service.h"

class DashboardApp
{
public:
  void init();
  void tick();

private:
  void initLed();
  void updateDisplay();
  void refresh(RefreshScope scope);

  WiFiClientSecure client_;
  NetworkManager networkManager_;
  ClockService clockService_;
  SensorManager sensorManager_;
  DashboardDataService dataService_{client_, clockService_, sensorManager_};
  SerialConsole serialConsole_;
  DashboardPresenter presenter_;
  RefreshPolicy refreshPolicy_;
  DashboardState state_;
  DashboardRefreshResult lastRefreshResult_;
  bool displayedConnected_ = false;
};
