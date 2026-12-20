/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "hardware/network_manager.h"

#include <Arduino.h>

#include "config.h"

// Arduino-Pico 4.3 registers the interface before joining the access point.
// On a failed join its end() skips cleanup because the driver never started.
#if defined(PICO_CYW43_SUPPORTED) && ARDUINO_PICO_MAJOR == 4 && ARDUINO_PICO_MINOR == 3
#include <lwip/dhcp.h>
#include <pico/cyw43_arch.h>
#define CLEANUP_PICO_WIFI
#endif

bool NetworkManager::ensureConnected(bool reconnect)
{
  if (!reconnect && isConnected()) return true;

  disconnect();
  WiFi.mode(WIFI_STA);
  Serial.print("[network] connecting to configured Wi-Fi");
  const uint32_t connectionStartedAt = millis();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (!isConnected() && millis() - connectionStartedAt < 30000UL)
  {
    Serial.print(".");
    delay(500);
  }
  Serial.println();

  if (!isConnected())
  {
    disconnect();
    Serial.println("[network] connection failed");
    return false;
  }

  Serial.println("[network] connected; IP: " + WiFi.localIP().toString());
  return true;
}

void NetworkManager::disconnect()
{
#ifdef CLEANUP_PICO_WIFI
  // Release the DHCP client before the next begin() clears its pointer.
  cyw43_arch_lwip_begin();
  if (auto *iface = CYW43::_netif)
  {
    dhcp_release_and_stop(iface);
    dhcp_cleanup(iface);
  }
  cyw43_arch_lwip_end();
#endif
  WiFi.disconnect();
#ifdef CLEANUP_PICO_WIFI
  // Registering the same interface twice panics in lwIP's netif_add().
  cyw43_arch_lwip_begin();
  if (auto *iface = CYW43::_netif)
  {
    CYW43::_netif = nullptr;
    if (netif_get_by_index(netif_get_index(iface)) == iface)
      netif_remove(iface);
  }
  cyw43_arch_lwip_end();
#endif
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
