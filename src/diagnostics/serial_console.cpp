/*
 * Copyright (C) 2024-2026 Arthur Antunes
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "diagnostics/serial_console.h"

#include <Arduino.h>
#include <cstdio>
#include <ctime>

namespace
{
void formatTime(const tm &timeInfo, char *buffer, size_t bufferSize)
{
  if (timeInfo.tm_year == 0)
  {
    snprintf(buffer, bufferSize, "not set");
    return;
  }

  strftime(buffer, bufferSize, "%Y-%m-%d %H:%M:%S", &timeInfo);
}

void formatClockTime(const tm &timeInfo, char *buffer, size_t bufferSize)
{
  if (timeInfo.tm_year == 0)
  {
    snprintf(buffer, bufferSize, "--:--:--");
    return;
  }

  strftime(buffer, bufferSize, "%H:%M:%S", &timeInfo);
}

void formatUptime(char *buffer, size_t bufferSize)
{
  const uint32_t totalSeconds = millis() / 1000UL;
  const uint32_t hours = totalSeconds / 3600UL;
  const uint32_t minutes = totalSeconds % 3600UL / 60UL;
  const uint32_t seconds = totalSeconds % 60UL;
  snprintf(buffer, bufferSize, "%02lu:%02lu:%02lu",
           static_cast<unsigned long>(hours),
           static_cast<unsigned long>(minutes),
           static_cast<unsigned long>(seconds));
}

const char *refreshStatus(const DashboardRefreshResult &refresh)
{
  if (!refresh.attempted)
  {
    return "not-run";
  }
  return refresh.essentialDataSucceeded() ? "ok" : "failed";
}

void printOperationStatus(const char *label, bool attempted, int status)
{
  if (attempted)
  {
    Serial.printf("%-22s %d\n", label, status);
  }
  else
  {
    Serial.printf("%-22s not requested\n", label);
  }
}

String commuteDuration(const gmaps_resp_t &commute)
{
  if (commute.rows.empty() || commute.rows[0].elements.empty())
  {
    return "unavailable";
  }

  return commute.rows[0].elements[0].duration_in_traffic.text;
}
} // namespace

void SerialConsole::begin()
{
  Serial.begin(115200);
}

void SerialConsole::tick(const DashboardState &state,
                         const DashboardRefreshResult &refresh,
                         const NetworkManager &network)
{
  if (!Serial)
  {
    return;
  }

  if (inputReceived())
  {
    printState(state, refresh, network);
  }

  if (refresh.attempted &&
      (!hasReportedAttempt_ || refresh.attemptedAtMs != lastReportedAttemptMs_))
  {
    printRefreshEvent(refresh);
    lastReportedAttemptMs_ = refresh.attemptedAtMs;
    hasReportedAttempt_ = true;
  }

  const uint32_t now = millis();
  if (now - lastHeartbeatMs_ >= HEARTBEAT_INTERVAL_MS)
  {
    lastHeartbeatMs_ = now;
    printHeartbeat(state, refresh, network);
  }
}

void SerialConsole::info(const char *component, const char *message)
{
  if (Serial)
  {
    Serial.printf("[INFO] [%s] %s\n", component, message);
  }
}

void SerialConsole::warning(const char *component, const char *message)
{
  if (Serial)
  {
    Serial.printf("[WARN] [%s] %s\n", component, message);
  }
}

void SerialConsole::error(const char *component, const char *message)
{
  if (Serial)
  {
    Serial.printf("[ERROR] [%s] %s\n", component, message);
  }
}

bool SerialConsole::inputReceived()
{
  if (Serial.available() == 0)
  {
    return false;
  }

  while (Serial.available() > 0)
  {
    Serial.read();
  }
  return true;
}

void SerialConsole::printHeartbeat(const DashboardState &state,
                                   const DashboardRefreshResult &refresh,
                                   const NetworkManager &network)
{
  char currentTime[12];
  char uptime[16];
  formatClockTime(state.currentTime, currentTime, sizeof(currentTime));
  formatUptime(uptime, sizeof(uptime));

  Serial.printf("[%s] up=%s wifi=%s rssi=%d refresh=%s daily=%s weather=%d sensor=%u\n",
                currentTime,
                uptime,
                network.isConnected() ? "connected" : "disconnected",
                network.rssi(),
                refreshStatus(refresh),
                state.hasCachedDailyContent ? "cached" : "missing",
                refresh.weatherStatus,
                refresh.sensorStatus);
}

void SerialConsole::printRefreshEvent(const DashboardRefreshResult &refresh)
{
  Serial.printf("[%s] [refresh] wifi=%s time=%s weather=%d sensor=%u",
                refresh.essentialDataSucceeded() ? "INFO" : "ERROR",
                refresh.wifiConnected ? "connected" : "disconnected",
                refresh.timeUpdated ? "ok" : "failed",
                refresh.weatherStatus,
                refresh.sensorStatus);

  if (refresh.optionalContentRequested)
  {
    Serial.printf(" quote=%d calendar=%d",
                  refresh.quoteStatus,
                  refresh.calendarStatus);
  }
  Serial.println();
}

void SerialConsole::printState(const DashboardState &state,
                               const DashboardRefreshResult &refresh,
                               const NetworkManager &network)
{
  char uptime[16];
  char currentTime[24];
  char lastSuccessfulUpdate[24];
  formatUptime(uptime, sizeof(uptime));
  formatTime(state.currentTime, currentTime, sizeof(currentTime));
  formatTime(state.lastSuccessfulUpdateTime, lastSuccessfulUpdate,
             sizeof(lastSuccessfulUpdate));

  Serial.println();
  Serial.println("=== Dashboard state ===");
  Serial.printf("%-22s %s\n", "Uptime:", uptime);
  Serial.printf("%-22s %s\n", "Local time:", currentTime);
  Serial.printf("%-22s %s\n", "WiFi:",
                network.isConnected() ? "connected" : "disconnected");
  Serial.printf("%-22s %d dBm\n", "WiFi RSSI:", network.rssi());
  Serial.printf("%-22s %s\n", "IP address:", network.ipAddress().c_str());
  Serial.printf("%-22s %s\n", "Daily content:",
                state.hasCachedDailyContent ? "cached" : "missing");
  Serial.printf("%-22s %s\n", "Last successful:", lastSuccessfulUpdate);

  if (refresh.attempted)
  {
    const uint32_t ageSeconds = (millis() - refresh.attemptedAtMs) / 1000UL;
    Serial.printf("%-22s %lu seconds ago\n", "Last attempt:",
                  static_cast<unsigned long>(ageSeconds));
  }
  else
  {
    Serial.printf("%-22s never\n", "Last attempt:");
  }

  const bool dataRequested = refresh.attempted && refresh.wifiConnected;
  printOperationStatus("Weather status:", dataRequested, refresh.weatherStatus);
  printOperationStatus("Quote status:",
                       dataRequested && refresh.optionalContentRequested,
                       refresh.quoteStatus);
  printOperationStatus("Calendar status:",
                       dataRequested && refresh.optionalContentRequested,
                       refresh.calendarStatus);
  printOperationStatus("Commute 1 status:", dataRequested,
                       refresh.commuteToDestination1Status);
  printOperationStatus("Commute 2 status:", dataRequested,
                       refresh.commuteToDestination2Status);
  printOperationStatus("Sensor status:", dataRequested, refresh.sensorStatus);

  if (refresh.weatherStatus == 200)
  {
    const float outdoorTemperatureF =
        (state.weather.current.temp - 273.15f) * 9.0f / 5.0f + 32.0f;
    Serial.printf("%-22s %.1f F\n", "Outdoor temperature:",
                  outdoorTemperatureF);
    Serial.printf("%-22s %d %%\n", "Outdoor humidity:",
                  state.weather.current.humidity);
  }

  if (dataRequested && refresh.sensorStatus == 0)
  {
    const float indoorTemperatureF =
        state.indoor.ambientTemperature * 9.0f / 5.0f + 32.0f;
    Serial.printf("%-22s %.1f F\n", "Indoor temperature:",
                  indoorTemperatureF);
    Serial.printf("%-22s %.1f %%\n", "Indoor humidity:",
                  state.indoor.ambientHumidity);
    Serial.printf("%-22s %.1f\n", "PM2.5:",
                  state.indoor.massConcentrationPm2p5);
    Serial.printf("%-22s %.1f\n", "VOC index:", state.indoor.vocIndex);
  }

  Serial.printf("%-22s %u\n", "Calendar events:",
                static_cast<unsigned int>(state.calendar.events.size()));
  Serial.printf("%-22s %s\n", "Commute 1:",
                commuteDuration(state.commuteToDestination1).c_str());
  Serial.printf("%-22s %s\n", "Commute 2:",
                commuteDuration(state.commuteToDestination2).c_str());
  Serial.println("=======================");
  Serial.println();
}
