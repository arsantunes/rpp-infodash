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

enum class RefreshScope
{
  Regular,
  IncludeDailyContent,
};

class DashboardDataService
{
public:
  DashboardDataService(WiFiClientSecure &client, ClockService &clock,
                       SensorManager &sensor);

  DashboardRefreshResult refresh(DashboardState &state, RefreshScope scope,
                                 uint32_t attemptedAtMs, bool wifiConnected);

private:
  WiFiClientSecure &client_;
  ClockService &clock_;
  SensorManager &sensor_;
};
