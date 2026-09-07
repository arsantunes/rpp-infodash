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
  bool update(tm &timeInfo);
  time_t epochTime();

private:
  WiFiUDP ntpUdp_;
  NTPClient timeClient_;
};
