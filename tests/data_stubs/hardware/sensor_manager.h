#pragma once
#include "models/sensor_data.h"
class SensorManager {
public:
  uint16_t status = 0;
  unsigned reads = 0;
  SensorData next{};
  uint16_t readMeasuredValues(SensorData &data) { ++reads; data = next; return status; }
};
