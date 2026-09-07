/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "hardware/network_manager.h"

#include <Arduino.h>

#include "config.h"

wl_status_t NetworkManager::connect()
{
  wifiRssi_ = 0;
  WiFi.mode(WIFI_STA);
  Serial.print("[network] connecting to configured Wi-Fi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  const uint32_t connectionStartedAt = millis();
  uint8_t connectionStatus = WiFi.status();

  while (connectionStatus != WL_CONNECTED &&
         millis() - connectionStartedAt < 30000UL)
  {
    Serial.print(".");
    delay(500);
    connectionStatus = WiFi.status();
  }
  Serial.println();

  if (connectionStatus != WL_CONNECTED)
  {
    Serial.println("[network] connection failed");
    return WL_CONNECT_FAILED;
  }

  wifiRssi_ = WiFi.RSSI();
  Serial.println("[network] connected; IP: " + WiFi.localIP().toString());
  return WL_CONNECTED;
}

void NetworkManager::disconnect()
{
  WiFi.disconnect();
  WiFi.mode(WIFI_OFF);
  wifiRssi_ = 0;
}

bool NetworkManager::isConnected() const
{
  return WiFi.status() == WL_CONNECTED;
}

int NetworkManager::rssi() const
{
  return isConnected() ? WiFi.RSSI() : 0;
}

String NetworkManager::ipAddress() const
{
  return isConnected() ? WiFi.localIP().toString() : "unavailable";
}
