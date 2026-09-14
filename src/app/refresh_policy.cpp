/*
 * Copyright (C) 2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "app/refresh_policy.h"
#include "models/clock_time.h"

bool RefreshPolicy::isRetryDue(uint32_t nowMs) const
{
  return !hasAttempted_ || nowMs - lastAttemptMs_ >= retryIntervalMs;
}

bool RefreshPolicy::shouldRefresh(const tm &lastSuccessfulUpdate,
                                  const tm &currentTime, bool hasWeather,
                                  bool lastRefreshSucceeded, uint32_t nowMs) const
{
  if (!isRetryDue(nowMs)) return false;
  if (!hasWeather || !isClockValid(currentTime)) return true;

  const bool isUpdateHour = currentTime.tm_hour >= 6 && currentTime.tm_hour <= 22;
  const bool needsHourlyUpdate = !isSameDate(lastSuccessfulUpdate, currentTime) ||
      lastSuccessfulUpdate.tm_hour != currentTime.tm_hour;
  return isUpdateHour && (!lastRefreshSucceeded || needsHourlyUpdate);
}

void RefreshPolicy::recordAttempt(uint32_t nowMs)
{
  lastAttemptMs_ = nowMs;
  hasAttempted_ = true;
}
