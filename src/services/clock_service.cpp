/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "services/clock_service.h"

#include <Arduino.h>

#include "config.h"

ClockService::ClockService()
    : timeClient_(ntpUdp_, "pool.ntp.org", UTC_IN_SECONDS, 600000)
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

  time_t rawTime = timeClient_.getEpochTime();
  gmtime_r(&rawTime, &timeInfo);
  return true;
}

time_t ClockService::epochTime()
{
  return timeClient_.getEpochTime();
}
