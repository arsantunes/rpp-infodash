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

  bool update(tm &timeInfo, bool wifiConnected);
  bool readLocalTime(tm &timeInfo) const;
  time_t utcEpochTime() const;

private:
  WiFiUDP ntpUdp_;
  NTPClient timeClient_;
};
