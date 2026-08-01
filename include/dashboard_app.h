#pragma once

#include <WiFi.h>

#include "dashboard_state.h"
#include "sensor_manager.h"

class DashboardApp
{
public:
  void init();
  void tick();

private:
  void initLed();
  void updateDisplay();
  void fetchInfo(bool complete);

  WiFiClientSecure client_;
  SensorManager sensorManager_;
  DashboardState state_;
};
