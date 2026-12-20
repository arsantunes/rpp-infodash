/*
 * Copyright (C) 2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <WiFiClientSecure.h>

#include "services/clock_service.h"
#include "models/dashboard_refresh_result.h"
#include "models/dashboard_state.h"
#include "hardware/sensor_manager.h"

class DashboardDataService
{
public:
  DashboardDataService(WiFiClientSecure &client, ClockService &clock,
                       SensorManager &sensor);

  DashboardRefreshResult refresh(DashboardState &state,
                                 uint32_t attemptedAtMs, bool wifiConnected);
  bool refreshQuote(DashboardState &state, DashboardRefreshResult &result);
  bool refreshIndoor(DashboardState &state, DashboardRefreshResult &result);

private:
  WiFiClientSecure &client_;
  ClockService &clock_;
  SensorManager &sensor_;
};
