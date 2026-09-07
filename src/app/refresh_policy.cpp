/*
 * Copyright (C) 2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "app/refresh_policy.h"

bool RefreshPolicy::isRetryDue(uint32_t nowMs) const
{
  return !hasAttempted_ || nowMs - lastAttemptMs_ >= retryIntervalMs;
}

bool RefreshPolicy::shouldRefresh(const tm &lastSuccessfulUpdate,
                                  const tm &currentTime, bool hasWeather,
                                  uint32_t nowMs) const
{
  if (!isRetryDue(nowMs) || !hasWeather)
  {
    return isRetryDue(nowMs);
  }

  const bool isNewDay = lastSuccessfulUpdate.tm_mday != currentTime.tm_mday;
  const bool isUpdateHour = currentTime.tm_hour >= 6 && currentTime.tm_hour <= 22;
  const bool needsHourlyUpdate = lastSuccessfulUpdate.tm_hour < currentTime.tm_hour;
  return isUpdateHour && (isNewDay || needsHourlyUpdate);
}

bool RefreshPolicy::needsDailyContent(const tm &lastSuccessfulUpdate,
                                      const tm &currentTime, bool hasCalendar,
                                      bool hasQuote) const
{
  return lastSuccessfulUpdate.tm_mday != currentTime.tm_mday ||
         !hasCalendar || !hasQuote;
}

void RefreshPolicy::recordAttempt(uint32_t nowMs)
{
  lastAttemptMs_ = nowMs;
  hasAttempted_ = true;
}
