#pragma once
#include <Arduino.h>
#include "models/sensor_data.h"

inline struct TestSensor {
  unsigned readyAfterPolls = 1;
  unsigned polls = 0;
  unsigned reads = 0;
  uint16_t readyError = 0;
  uint16_t readError = 0;
  SensorData next{};
} testSensor;

class SensirionI2CSen5x {
public:
  template<typename T> void begin(T &) {}
  void deviceReset() {}
  void setTemperatureOffsetSimple(float) {}
  void startMeasurement() {}
  void stopMeasurement() {}
  uint16_t readDataReady(bool &ready) {
    ready = ++testSensor.polls >= testSensor.readyAfterPolls;
    return testSensor.readyError;
  }
  uint16_t readMeasuredValues(float &pm1, float &pm2p5, float &pm4, float &pm10,
                             float &humidity, float &temperature, float &voc, float &nox) {
    ++testSensor.reads;
    pm1 = testSensor.next.massConcentrationPm1p0;
    pm2p5 = testSensor.next.massConcentrationPm2p5;
    pm4 = testSensor.next.massConcentrationPm4p0;
    pm10 = testSensor.next.massConcentrationPm10p0;
    humidity = testSensor.next.ambientHumidity;
    temperature = testSensor.next.ambientTemperature;
    voc = testSensor.next.vocIndex;
    nox = testSensor.next.noxIndex;
    return testSensor.readError;
  }
};
