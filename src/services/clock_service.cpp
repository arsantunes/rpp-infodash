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

void ClockService::begin()
{
  timeClient_.begin();
}

bool ClockService::update(tm &timeInfo)
{
  timeClient_.update();

  if (!timeClient_.isTimeSet())
  {
    Serial.println("Failed to update time from NTP. " + timeClient_.getFormattedTime());
    return false;
  }

  const time_t localTime = utcEpochTime() + UTC_IN_SECONDS;
  gmtime_r(&localTime, &timeInfo);
  return true;
}

time_t ClockService::utcEpochTime() const
{
  return timeClient_.getEpochTime();
}
