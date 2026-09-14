/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <ctime>

#include <NTPClient.h>
#include <WiFiUdp.h>

class ClockService
{
public:
  ClockService();

  void begin();
  // Populate local display/scheduling fields once NTP has synchronized.
  bool update(tm &timeInfo);
  time_t utcEpochTime() const;

private:
  WiFiUDP ntpUdp_;
  NTPClient timeClient_;
};
