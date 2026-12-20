/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "services/clock_service.h"

#include <Arduino.h>

#include "config.h"

ClockService::ClockService()
    : timeClient_(ntpUdp_, "pool.ntp.org", 0, 600000)
{
}

bool ClockService::update(tm &timeInfo, bool wifiConnected)
{
  if (wifiConnected)
  {
    // update() opens UDP on demand. Closing it preserves the running clock across reconnects.
    timeClient_.update();
    timeClient_.end();
  }
  return readLocalTime(timeInfo);
}

bool ClockService::readLocalTime(tm &timeInfo) const
{
  if (!timeClient_.isTimeSet()) return false;
  const time_t localTime = utcEpochTime() + UTC_IN_SECONDS;
  return gmtime_r(&localTime, &timeInfo) != nullptr;
}

time_t ClockService::utcEpochTime() const
{
  return timeClient_.getEpochTime();
}
