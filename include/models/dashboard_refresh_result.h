/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <cstdint>

struct DashboardRefreshResult
{
  bool attempted = false;
  uint32_t attemptedAtMs = 0;
  bool wifiConnected = false;
  bool timeUpdated = false;
  int weatherStatus = 0;
  bool optionalContentRequested = false;
  int quoteStatus = 0;
  int calendarStatus = 0;
  int commuteToDestination1Status = 0;
  int commuteToDestination2Status = 0;
  uint16_t sensorStatus = 0;

  bool essentialDataSucceeded() const
  {
    return wifiConnected && timeUpdated && weatherStatus == 200;
  }

  bool dailyContentSucceeded() const
  {
    return optionalContentRequested &&
           (quoteStatus == 200 || calendarStatus == 200);
  }
};
