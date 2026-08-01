#pragma once

#include <cstdint>
#include <WiFi.h>

#include "clock_service.h"
#include "dashboard_state.h"
#include "network_manager.h"
#include "sensor_manager.h"

struct DashboardRefreshResult
{
  bool wifiConnected = false;
  bool timeUpdated = false;
  int weatherStatus = 0;
  bool optionalContentRequested = false;
  int quoteStatus = 0;
  int calendarStatus = 0;
  int commuteToDestination1Status = 0;
  int commuteToDestination2Status = 0;
  uint16_t sensorStatus = 0;

  bool essentialDataSucceeded() const;
};

class DashboardApp
{
public:
  void init();
  void tick();

private:
  static constexpr uint32_t REFRESH_RETRY_INTERVAL_MS = 5UL * 60UL * 1000UL; // 5 minutes

  void initLed();
  void updateDisplay();
  DashboardRefreshResult fetchInfo(bool complete);
  bool refreshRetryDue() const;
  void recordRefreshAttempt();

  WiFiClientSecure client_;
  NetworkManager networkManager_;
  ClockService clockService_;
  SensorManager sensorManager_;
  DashboardState state_;
  DashboardRefreshResult lastRefreshResult_;
  uint32_t lastRefreshAttemptMs_ = 0;
  bool hasAttemptedRefresh_ = false;
};
