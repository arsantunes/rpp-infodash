/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <WiFi.h>

class NetworkManager
{
public:
  wl_status_t connect();
  void disconnect();
  bool isConnected() const;
  int rssi() const;
  String ipAddress() const;

private:
  int wifiRssi_ = 0;
};
