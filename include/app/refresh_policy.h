/*
 * Copyright (C) 2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <cstdint>
#include <ctime>

class RefreshPolicy
{
public:
  static constexpr uint32_t retryIntervalMs = 5UL * 60UL * 1000UL;

  bool isRetryDue(uint32_t nowMs) const;
  bool shouldRefresh(const tm &lastSuccessfulUpdate, const tm &currentTime,
                     bool hasWeather, uint32_t nowMs) const;
  bool needsDailyContent(const tm &lastSuccessfulUpdate,
                         const tm &currentTime, bool hasCalendar,
                         bool hasQuote) const;
  void recordAttempt(uint32_t nowMs);

private:
  uint32_t lastAttemptMs_ = 0;
  bool hasAttempted_ = false;
};
