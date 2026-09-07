/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <cstdint>

#include "models/dashboard_refresh_result.h"
#include "models/dashboard_state.h"
#include "hardware/network_manager.h"

class SerialConsole
{
public:
  void begin();
  void tick(const DashboardState &state,
            const DashboardRefreshResult &refresh,
            const NetworkManager &network);

  void info(const char *component, const char *message);
  void warning(const char *component, const char *message);
  void error(const char *component, const char *message);

private:
  static constexpr uint32_t HEARTBEAT_INTERVAL_MS = 1000UL;

  bool inputReceived();
  void printHeartbeat(const DashboardState &state,
                      const DashboardRefreshResult &refresh,
                      const NetworkManager &network);
  void printRefreshEvent(const DashboardRefreshResult &refresh);
  void printState(const DashboardState &state,
                  const DashboardRefreshResult &refresh,
                  const NetworkManager &network);

  uint32_t lastHeartbeatMs_ = 0;
  uint32_t lastReportedAttemptMs_ = 0;
  bool hasReportedAttempt_ = false;
};
